#!/usr/bin/env python3
"""A small R4300 interpreter: runs one of No Mercy's original functions on an 8 MB RDRAM image.

    from mips_exec import Cpu
    cpu = Cpu(ram)                       # bytearray(8 MB), N64 byte order (a trace's image)
    ret = cpu.call(0x800E5EB8, [0x80159080])   # a0..a3, then the stack; returns v0 (and cpu.f0)

What it runs: the integer and FPU instruction set the game uses (32- and 64-bit integer ops,
branch-likely, delay slots, single / double / word FPU ops with FR=0 register pairs, the
unaligned loads and stores). What it does not: interrupts, TLB, caches, the RSP / RDP / PI / SI
hardware. A load or store outside RDRAM raises Hardware, and so does a COP0 access; functions that
reach the hardware (DMA, audio, the OS) are stubbed by address (Cpu.stubs: {addr: fn(cpu) -> v0}),
so the caller sees them return at once.

Floats: each single-precision op is computed in double and rounded to f32 (exact for + - * / sqrt);
conversions to integers use the FCR31 rounding mode (nearest-even by default).
"""
import math
import struct

RAM_SIZE = 8 << 20
RETURN = 0x8000_0BAD & ~3  # a return address no code lives at: the call is over when pc reaches it
MASK32, MASK64 = 0xFFFFFFFF, 0xFFFFFFFFFFFFFFFF


class Hardware(Exception):
    """The function touched something outside RDRAM (or COP0): it cannot run here."""


class Budget(Exception):
    """Too many instructions (a loop waiting on hardware, or a bad argument)."""


def s32(v):
    v &= MASK32
    return v - (1 << 32) if v & 0x80000000 else v


def sx32(v):
    """32-bit result, sign-extended to 64 bits (the register's value)."""
    return s32(v) & MASK64


def s64(v):
    v &= MASK64
    return v - (1 << 64) if v >> 63 else v


def f32_of(bits):
    return struct.unpack(">f", struct.pack(">I", bits & MASK32))[0]


def bits_of_f32(x):
    try:
        return struct.unpack(">I", struct.pack(">f", x))[0]
    except OverflowError:
        return 0x7F800000 if x > 0 else 0xFF800000


def f64_of(bits):
    return struct.unpack(">d", struct.pack(">Q", bits & MASK64))[0]


def bits_of_f64(x):
    return struct.unpack(">Q", struct.pack(">d", x))[0]


class Cpu:
    def __init__(self, ram, stubs=None, budget=5_000_000):
        assert len(ram) == RAM_SIZE
        self.ram = ram
        self.stubs = dict(stubs or {})
        self.budget = budget
        self.r = [0] * 32
        self.f = [0] * 32  # raw 32-bit words; a double is the pair (even = low word, odd = high)
        self.hi = self.lo = 0
        self.fcr31 = 0
        self.cond = False
        self.steps = 0
        self.calls = []  # (callee) every jal / jalr taken, in order

    # ---- memory ----
    def phys(self, a, n):
        a &= MASK32
        if 0x80000000 <= a < 0xC0000000:
            p = a & 0x1FFFFFFF
            if p + n <= RAM_SIZE:
                return p
        raise Hardware("access to 0x%08X at pc 0x%08X" % (a, self.pc))

    def ld(self, a, n):
        p = self.phys(a, n)
        return int.from_bytes(self.ram[p:p + n], "big")

    def st(self, a, n, v):
        p = self.phys(a, n)
        self.ram[p:p + n] = (v & ((1 << (8 * n)) - 1)).to_bytes(n, "big")

    def u32(self, a):
        return self.ld(a, 4)

    # ---- FPU registers ----
    def fs(self, i):
        return f32_of(self.f[i])

    def set_fs(self, i, x):
        self.f[i] = bits_of_f32(x)

    def fd_(self, i):
        return f64_of(self.f[i & ~1] | self.f[i | 1] << 32)

    def set_fd(self, i, x):
        b = bits_of_f64(x)
        self.f[i & ~1], self.f[i | 1] = b & MASK32, b >> 32

    def fl(self, i):  # a 64-bit integer in a pair
        return self.f[i & ~1] | self.f[i | 1] << 32

    def round_int(self, x, mode=None):
        if math.isnan(x) or math.isinf(x):
            return None
        mode = self.fcr31 & 3 if mode is None else mode
        if mode == 0:
            return round(x)  # nearest, ties to even
        if mode == 1:
            return math.trunc(x)
        if mode == 2:
            return math.ceil(x)
        return math.floor(x)

    # ---- calls ----
    def call(self, addr, args=(), fargs=None, sp=None):
        """Runs the function at addr with integer args (a0-a3, then the stack) and returns v0.
        fargs: {12: x, 14: y} single-precision arguments in f12 / f14."""
        self.r = [0] * 32
        self.r[29] = (sp if sp is not None else 0x805FFF00) & MASK64  # 0x80400000-0x80600000 is all zero in the traces
        self.r[29] = sx32(self.r[29])
        sp_ = self.r[29] & MASK32
        for i, v in enumerate(args):
            if i < 4:
                self.r[4 + i] = sx32(v)
            else:
                self.st(sp_ + 4 * i, 4, v)
        for reg, x in (fargs or {}).items():
            self.set_fs(reg, x)
        self.r[31] = sx32(RETURN)
        self.run(addr)
        return s32(self.r[2])

    def run(self, addr):
        self.pc = addr & MASK32
        self.next_pc = (self.pc + 4) & MASK32
        while self.pc != RETURN:
            if self.pc in self.stubs:
                self.r[2] = sx32(self.stubs[self.pc](self) or 0)
                self.pc, self.next_pc = self.r[31] & MASK32, (self.r[31] + 4) & MASK32
                continue
            self.steps += 1
            if self.steps > self.budget:
                raise Budget("over %d instructions, at pc 0x%08X" % (self.budget, self.pc))
            self.step()

    def branch(self, taken, target, likely=False):
        """Called while executing a branch at self.pc: sets up the delay slot."""
        if taken:
            self.next_pc = target & MASK32
            self.delay = True
        elif likely:
            self.next_pc = (self.pc + 8) & MASK32  # skip the delay slot
            self.skip = True

    # ---- one instruction (and its delay slot, for a branch) ----
    def step(self):
        pc = self.pc
        w = self.u32(pc)
        self.delay = False
        self.skip = False
        seq = self.next_pc
        self.next_pc = (seq + 4) & MASK32
        jumped_to = self.exec(w, pc)
        if self.skip:  # branch-likely not taken: the delay slot is nullified
            self.pc = (pc + 8) & MASK32
            self.next_pc = (pc + 12) & MASK32
            return
        if self.delay or jumped_to is not None:
            target = self.next_pc if jumped_to is None else jumped_to
            # run the delay slot
            self.pc = seq
            self.next_pc = (seq + 4) & MASK32
            ds = self.u32(seq)
            self.delay = False
            if self.exec(ds, seq) is not None or self.delay:
                raise Hardware("a jump in a delay slot at 0x%08X" % seq)
            self.pc = target & MASK32
            self.next_pc = (self.pc + 4) & MASK32
        else:
            self.pc = seq
            self.next_pc = (seq + 4) & MASK32

    def exec(self, w, pc):
        """Executes one instruction. Returns a jump target for j / jal / jr / jalr (taken after the
        delay slot), sets self.delay / self.next_pc for a taken branch, None otherwise."""
        r = self.r
        op = w >> 26
        rs, rt, rd, sa, fn = (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31, (w >> 6) & 31, w & 63
        imm = w & 0xFFFF
        simm = imm - 0x10000 if imm & 0x8000 else imm

        def setr(i, v):
            if i:
                r[i] = v & MASK64

        if op == 0:  # SPECIAL
            if fn == 0x00:
                setr(rd, sx32(r[rt] << sa))
            elif fn == 0x02:
                setr(rd, sx32((r[rt] & MASK32) >> sa))
            elif fn == 0x03:
                setr(rd, sx32(s32(r[rt]) >> sa))
            elif fn == 0x04:
                setr(rd, sx32(r[rt] << (r[rs] & 31)))
            elif fn == 0x06:
                setr(rd, sx32((r[rt] & MASK32) >> (r[rs] & 31)))
            elif fn == 0x07:
                setr(rd, sx32(s32(r[rt]) >> (r[rs] & 31)))
            elif fn == 0x08:  # jr
                return r[rs] & MASK32
            elif fn == 0x09:  # jalr
                t = r[rs] & MASK32
                setr(rd, sx32(pc + 8))
                self.calls.append(t)
                return t
            elif fn in (0x0C, 0x0D):
                raise Hardware("syscall / break at 0x%08X" % pc)
            elif fn == 0x0F:  # sync
                pass
            elif fn == 0x10:
                setr(rd, self.hi)
            elif fn == 0x11:
                self.hi = r[rs]
            elif fn == 0x12:
                setr(rd, self.lo)
            elif fn == 0x13:
                self.lo = r[rs]
            elif fn == 0x14:
                setr(rd, r[rt] << (r[rs] & 63))
            elif fn == 0x16:
                setr(rd, (r[rt] & MASK64) >> (r[rs] & 63))
            elif fn == 0x17:
                setr(rd, s64(r[rt]) >> (r[rs] & 63))
            elif fn == 0x18:  # mult
                p = s32(r[rs]) * s32(r[rt])
                self.lo, self.hi = sx32(p), sx32(p >> 32)
            elif fn == 0x19:  # multu
                p = (r[rs] & MASK32) * (r[rt] & MASK32)
                self.lo, self.hi = sx32(p), sx32(p >> 32)
            elif fn == 0x1A:  # div
                a, b = s32(r[rs]), s32(r[rt])
                if b:
                    q = abs(a) // abs(b) * (1 if (a < 0) == (b < 0) else -1)
                    self.lo, self.hi = sx32(q), sx32(a - q * b)
                else:
                    self.lo, self.hi = sx32(-1 if a >= 0 else 1), sx32(a)
            elif fn == 0x1B:  # divu
                a, b = r[rs] & MASK32, r[rt] & MASK32
                if b:
                    self.lo, self.hi = sx32(a // b), sx32(a % b)
                else:
                    self.lo, self.hi = sx32(MASK32), sx32(a)
            elif fn == 0x1C:  # dmult
                p = s64(r[rs]) * s64(r[rt])
                self.lo, self.hi = p & MASK64, (p >> 64) & MASK64
            elif fn == 0x1D:
                p = (r[rs] & MASK64) * (r[rt] & MASK64)
                self.lo, self.hi = p & MASK64, (p >> 64) & MASK64
            elif fn == 0x1E:  # ddiv
                a, b = s64(r[rs]), s64(r[rt])
                if b:
                    q = abs(a) // abs(b) * (1 if (a < 0) == (b < 0) else -1)
                    self.lo, self.hi = q & MASK64, (a - q * b) & MASK64
            elif fn == 0x1F:
                a, b = r[rs] & MASK64, r[rt] & MASK64
                if b:
                    self.lo, self.hi = a // b, a % b
            elif fn in (0x20, 0x21):
                setr(rd, sx32(r[rs] + r[rt]))
            elif fn in (0x22, 0x23):
                setr(rd, sx32(r[rs] - r[rt]))
            elif fn == 0x24:
                setr(rd, r[rs] & r[rt])
            elif fn == 0x25:
                setr(rd, r[rs] | r[rt])
            elif fn == 0x26:
                setr(rd, r[rs] ^ r[rt])
            elif fn == 0x27:
                setr(rd, ~(r[rs] | r[rt]))
            elif fn == 0x2A:
                setr(rd, int(s64(r[rs]) < s64(r[rt])))
            elif fn == 0x2B:
                setr(rd, int((r[rs] & MASK64) < (r[rt] & MASK64)))
            elif fn in (0x2C, 0x2D):
                setr(rd, r[rs] + r[rt])
            elif fn in (0x2E, 0x2F):
                setr(rd, r[rs] - r[rt])
            elif fn in (0x30, 0x31, 0x32, 0x33, 0x34, 0x36):  # traps: never taken in this code
                pass
            elif fn == 0x38:
                setr(rd, r[rt] << sa)
            elif fn == 0x3A:
                setr(rd, (r[rt] & MASK64) >> sa)
            elif fn == 0x3B:
                setr(rd, s64(r[rt]) >> sa)
            elif fn == 0x3C:
                setr(rd, r[rt] << (sa + 32))
            elif fn == 0x3E:
                setr(rd, (r[rt] & MASK64) >> (sa + 32))
            elif fn == 0x3F:
                setr(rd, s64(r[rt]) >> (sa + 32))
            else:
                raise Hardware("SPECIAL function 0x%02X at 0x%08X" % (fn, pc))
            return None
        if op == 1:  # REGIMM
            v = s64(r[rs])
            target = pc + 4 + (simm << 2)
            if rt in (0x10, 0x11, 0x12, 0x13):  # bltzal / bgezal (+likely)
                setr(31, sx32(pc + 8))
            cond = v < 0 if rt in (0x00, 0x02, 0x10, 0x12) else v >= 0
            if rt in (0x10, 0x11, 0x12, 0x13) and cond:
                self.calls.append(target & MASK32)
            self.branch(cond, target, likely=rt in (0x02, 0x03, 0x12, 0x13))
            return None
        if op in (2, 3):  # j / jal
            t = (pc & 0xF0000000) | ((w & 0x3FFFFFF) << 2)
            if op == 3:
                setr(31, sx32(pc + 8))
                self.calls.append(t)
            return t
        if op in (4, 5, 20, 21):  # beq / bne (+likely)
            eq = (r[rs] & MASK64) == (r[rt] & MASK64)
            self.branch(eq if op in (4, 20) else not eq, pc + 4 + (simm << 2), likely=op >= 20)
            return None
        if op in (6, 7, 22, 23):  # blez / bgtz (+likely)
            v = s64(r[rs])
            self.branch(v <= 0 if op in (6, 22) else v > 0, pc + 4 + (simm << 2), likely=op >= 20)
            return None
        if op in (8, 9):
            setr(rt, sx32(r[rs] + simm))
        elif op == 10:
            setr(rt, int(s64(r[rs]) < simm))
        elif op == 11:
            setr(rt, int((r[rs] & MASK64) < (simm & MASK64)))
        elif op == 12:
            setr(rt, r[rs] & imm)
        elif op == 13:
            setr(rt, r[rs] | imm)
        elif op == 14:
            setr(rt, r[rs] ^ imm)
        elif op == 15:
            setr(rt, sx32(imm << 16))
        elif op in (24, 25):  # daddi / daddiu
            setr(rt, r[rs] + simm)
        elif op == 16:
            raise Hardware("COP0 at 0x%08X" % pc)
        elif op == 17:
            return self.cop1(w, pc, rs, rt, rd, sa, fn, simm)
        elif op == 47:  # cache
            pass
        else:
            a = (r[rs] + simm) & MASK32
            if op == 32:
                v = self.ld(a, 1)
                setr(rt, (v - 0x100 if v & 0x80 else v))
            elif op == 36:
                setr(rt, self.ld(a, 1))
            elif op == 33:
                v = self.ld(a, 2)
                setr(rt, (v - 0x10000 if v & 0x8000 else v))
            elif op == 37:
                setr(rt, self.ld(a, 2))
            elif op == 35:
                setr(rt, sx32(self.ld(a, 4)))
            elif op == 39:
                setr(rt, self.ld(a, 4))
            elif op == 55:
                setr(rt, self.ld(a, 8))
            elif op == 40:
                self.st(a, 1, r[rt])
            elif op == 41:
                self.st(a, 2, r[rt])
            elif op == 43:
                self.st(a, 4, r[rt])
            elif op == 63:
                self.st(a, 8, r[rt])
            elif op == 49:
                self.f[rt] = self.ld(a, 4)
            elif op == 57:
                self.st(a, 4, self.f[rt])
            elif op == 53:
                v = self.ld(a, 8)
                self.f[rt & ~1], self.f[rt | 1] = v & MASK32, v >> 32
            elif op == 61:
                self.st(a, 8, self.f[rt & ~1] | self.f[rt | 1] << 32)
            elif op in (34, 38, 42, 46):  # lwl / lwr / swl / swr
                base = a & ~3
                k = a & 3
                word = self.ld(base, 4)
                reg = r[rt] & MASK32
                if op == 34:
                    v = ((word << (8 * k)) & MASK32) | (reg & ((1 << (8 * k)) - 1))
                    setr(rt, sx32(v))
                elif op == 38:
                    sh = 8 * (3 - k)
                    keep = (reg >> (8 * (k + 1)) << (8 * (k + 1))) & MASK32 if k < 3 else 0
                    v = keep | (word >> sh)
                    setr(rt, sx32(v))
                elif op == 42:
                    m = MASK32 >> (8 * k)
                    self.st(base, 4, (word & ~m & MASK32) | (reg >> (8 * k)))
                else:
                    sh = 8 * (3 - k)
                    m = (MASK32 << sh) & MASK32
                    self.st(base, 4, (word & ~m & MASK32) | ((reg << sh) & MASK32))
            else:
                raise Hardware("opcode 0x%02X at 0x%08X" % (op, pc))
        return None

    def cop1(self, w, pc, rs, rt, rd, sa, fn, simm):
        r = self.r
        ft, fs, fd = rt, rd, sa
        if rs == 0:  # mfc1
            if rt:
                r[rt] = sx32(self.f[fs])
            return None
        if rs == 1:  # dmfc1
            if rt:
                r[rt] = self.fl(fs)
            return None
        if rs == 2:  # cfc1
            if rt:
                r[rt] = sx32(self.fcr31 | (0x800000 if self.cond else 0)) if fs == 31 else 0
            return None
        if rs == 4:
            self.f[fs] = r[rt] & MASK32
            return None
        if rs == 5:
            self.f[fs & ~1], self.f[fs | 1] = r[rt] & MASK32, (r[rt] >> 32) & MASK32
            return None
        if rs == 6:  # ctc1
            if fs == 31:
                self.fcr31 = r[rt] & MASK32
                self.cond = bool(self.fcr31 & 0x800000)
            return None
        if rs == 8:  # bc1f / bc1t (+likely)
            want = bool(rt & 1)
            self.branch(self.cond == want, pc + 4 + (simm << 2), likely=bool(rt & 2))
            return None
        if rs in (16, 17, 20, 21):  # S, D, W, L
            single, double, word, long_ = rs == 16, rs == 17, rs == 20, rs == 21
            if word:
                x = float(s32(self.f[fs]))
            elif long_:
                x = float(s64(self.fl(fs)))
            elif single:
                x = self.fs(fs)
            else:
                x = self.fd_(fs)
            y = self.fs(ft) if single else self.fd_(ft) if double else 0.0
            put = self.set_fs if single else self.set_fd
            if fn == 0 and not (word or long_):
                put(fd, x + y)
            elif fn == 1 and not (word or long_):
                put(fd, x - y)
            elif fn == 2 and not (word or long_):
                put(fd, x * y)
            elif fn == 3 and not (word or long_):
                if y == 0.0:
                    put(fd, math.copysign(math.inf, x) * math.copysign(1.0, y) if x else math.nan)
                else:
                    put(fd, x / y)
            elif fn == 4:
                put(fd, math.sqrt(x) if x >= 0 else math.nan)
            elif fn == 5:
                put(fd, abs(x))
            elif fn == 6:
                if single:
                    self.f[fd] = self.f[fs]
                else:
                    self.f[fd & ~1], self.f[fd | 1] = self.f[fs & ~1], self.f[fs | 1]
            elif fn == 7:
                put(fd, -x)
            elif fn in (0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x24, 0x25):
                mode = {0x08: 0, 0x09: 1, 0x0A: 2, 0x0B: 3, 0x0C: 0, 0x0D: 1, 0x0E: 2, 0x0F: 3}.get(fn)
                v = self.round_int(x, mode)
                if fn in (0x08, 0x09, 0x0A, 0x0B, 0x25):
                    v = 0x7FFFFFFFFFFFFFFF if v is None else v
                    self.f[fd & ~1], self.f[fd | 1] = v & MASK32, (v >> 32) & MASK32
                else:
                    if v is None or not -(1 << 31) <= v < (1 << 31):
                        v = 0x7FFFFFFF
                    self.f[fd] = v & MASK32
            elif fn == 0x20:  # cvt.s
                self.set_fs(fd, x)
            elif fn == 0x21:  # cvt.d
                self.set_fd(fd, x)
            elif fn >= 0x30:  # c.cond
                unordered = math.isnan(x) or math.isnan(y)
                c = fn & 15
                res = False
                if unordered:
                    res = bool(c & 1)
                else:
                    res = bool((c & 2 and x == y) or (c & 4 and x < y))
                self.cond = res
                self.fcr31 = (self.fcr31 | 0x800000) if res else (self.fcr31 & ~0x800000)
            else:
                raise Hardware("COP1 fmt %d function 0x%02X at 0x%08X" % (rs, fn, pc))
            return None
        raise Hardware("COP1 rs %d at 0x%08X" % (rs, pc))


# ---- stubs: the OS and the hardware ----------------------------------------------------------------

class NeedRom(Exception):
    """A DMA from the cartridge (the animation stream) and no ROM was given."""


# libultra pieces without a symbol in libultra.toml, found under anim_stream_fetch
EXTRA_OS = {0x80034310: "osInvalDCache", 0x8002F3D4: "__osPiGetAccess"}


def default_stubs(syms, rom=None):
    """{addr: fn(cpu)}: every libultra function returns 0 at once, except osEPiStartDma, which copies
    the OSIoMesg's ROM range into RDRAM (from `rom`, the big-endian .z64 bytes, or NeedRom), and
    osCartRomInit, which hands back a dummy handle. The port's host hooks stand for the same calls."""
    stubs = {}
    names = {a: s["name"] for a, s in syms.items() if s.get("_file") == "libultra.toml"}
    names.update(EXTRA_OS)
    for a, n in names.items():
        stubs[a] = lambda cpu: 0
        if n == "osCartRomInit":
            stubs[a] = lambda cpu: 0x80000400

    def pi_dma(cpu):
        mesg = cpu.r[5] & MASK32
        dram, dev, size = cpu.u32(mesg + 0x08), cpu.u32(mesg + 0x0C), cpu.u32(mesg + 0x10)
        if rom is None:
            raise NeedRom("ROM 0x%X, %d bytes" % (dev, size))
        p = cpu.phys(dram, size)
        cpu.ram[p:p + size] = rom[dev:dev + size]
        return 0

    for a, n in names.items():
        if n == "osEPiStartDma":
            stubs[a] = pi_dma
    return stubs
