// What the library code (wm_libultra.h) and the main segment's host stubs (wm_main_unported.cpp) do in a replay of
// WrestleMania 2000 (src/tools/wm_replay.cpp). No Mercy's replay never reaches its library: its match code was ported
// with host calls in place of the library's (host_rom_read for the animation DMAs, host_sfx for the sound). WM2000's
// port keeps the library calls, so the replay supplies them here:
// - exact on a host, from the library's own machine code (WM2000 addresses): the message queues (osCreateMesgQueue,
//   osSendMesg, osRecvMesg) on their RDRAM records, osEPiStartDma as an immediate ROM copy whose completion message is
//   posted at once, bcopy / bzero, osVirtualToPhysical for KSEG0/KSEG1, the cache operations (none on a host),
//   osSetIntMask (no interrupts);
// - the music library: no audio here; each call is reported to the host hook and returns 0 (no handle, nothing
//   playing), so a value the game stores from it differs from the recording (compared as unknown);
// - everything else stops at WM_UNPORTED, naming the library function: the gu matrix functions (to be ported from
//   their machine code: their float order matters), the controller and rumble calls (the replay takes the pads from
//   the trace; pads_read is outside match_tick), threads, VI and boot.
// A blocking receive on an empty queue, a send to a full one, or one that would wake a waiting thread stops too:
// the replay has no other threads.
#include "wm_replay_host.h"

#include "wm_funcs.h"

namespace wm2000 {

ReplayHost g_replay_host;

namespace {

// OSMesgQueue: mtqueue +0, fullqueue +4, validCount +8, first +12, msgCount +16, msg +20.
constexpr u32 kThreadTail = 0x80048860;  // __osThreadTail (osCreateMesgQueue 0x80031840)
constexpr u32 kPiDevMgrActive = 0x800484D0;  // __osPiDevMgr.active (osEPiStartDma 0x8002A700)

void audio(const char *what, s32 a, s32 b) {
    g_replay_host.audio_calls++;
    if (g_replay_host.audio)
        g_replay_host.audio(what, a, b);
}

}  // namespace

// ---- the music library (0x80022B48 - 0x80023698) ----

void func_80022B48(s32 flags, s32 vol) { audio("master_volume", flags, vol); }
u32 func_80022B74(u32 song) {
    audio("song_start", (s32)song, 0);
    return 0;
}
u32 func_80022DF4(s16 n) {
    audio("effect_start", n, 0);
    return 0;
}
u32 func_80022E74(s16 n, s16 vol, s16 pan, s16 restart, s16 prio) {
    audio("effect_start_ex", n, vol);
    return 0;
}
void audio_voices_set(s32 mask, s32 value) { audio("voices_set", mask, value); }
void func_800230D8(u32 handle, s16 speed) { audio("handle_stop", (s32)handle, speed); }
s32 func_8002318C(u32 handle) {
    audio("handle_playing", (s32)handle, 0);
    return 0;
}
void func_800231E4(u32 handle, s16 vol) { audio("handle_volume", (s32)handle, vol); }
s32 audio_sfx_start(s32 handle, s32 vol) {
    audio("sfx_volume", handle, vol);
    return 0;
}
void func_80023698(u32 fxbank) { audio("effect_bank", (s32)fxbank, 0); }

// ---- libultra ----

u32 osSetIntMask(u32 mask) { return 0; }  // no interrupts on the host; the callers only restore what it returns

s32 osEPiStartDma(u32 handle, u32 io_mesg, s32 direction) {
    if (mem_u32(kPiDevMgrActive) == 0)
        return -1;
    mem_w32(io_mesg + 20, handle);                          // piHandle
    mem_w16(io_mesg + 0, (u16)(direction == 0 ? 15 : 16));  // hdr.type: OS_MESG_TYPE_DMAREAD / DMAWRITE
    if (direction != 0)
        WM_UNPORTED("osEPiStartDma: a write to the cartridge");
    // What the PI manager thread does later: the copy, then the IO message to hdr.retQueue.
    u32 dram = mem_u32(io_mesg + 8), dev = mem_u32(io_mesg + 12), size = mem_u32(io_mesg + 16);
    if (!g_replay_host.rom)
        WM_UNPORTED("osEPiStartDma: no ROM (give the replay --rom)");
    if ((size_t)dev + size > g_replay_host.rom_size)
        WM_UNPORTED("osEPiStartDma: a read past the end of the ROM");
    if ((dram & 0x7FFFFF) + size > RAM_SIZE)
        WM_UNPORTED("osEPiStartDma: a read past the end of RDRAM");
    std::memcpy(g_ram + ram_off(dram), g_replay_host.rom + dev, size);
    g_replay_host.dmas++;
    g_replay_host.dma_bytes += size;
    u32 ret_queue = mem_u32(io_mesg + 4);
    if (ret_queue != 0 && osSendMesg(ret_queue, io_mesg, 0) != 0)
        WM_UNPORTED("osEPiStartDma: the completion queue is full");
    return 0;
}

u32 osCartRomInit() {
    WM_UNPORTED("osCartRomInit: library 0x8002A7F0 (boot)");
    return 0;
}

void func_8002F480(u32 addr, s32 len) {}  // osInvalDCache: the host has no cache

s32 func_8002F660(u32 mq) {
    WM_UNPORTED("osContStartQuery: library 0x8002F660 (the replay takes the pads from the trace)");
    return 0;
}
void func_8002F6E0(u32 status) { WM_UNPORTED("osContGetQuery: library 0x8002F6E0 (the replay takes the pads from the trace)"); }
s32 func_8002F700(u32 mq) {
    WM_UNPORTED("osContStartReadData: library 0x8002F700 (the replay takes the pads from the trace)");
    return 0;
}
void func_8002F788(u32 pads) { WM_UNPORTED("osContGetReadData: library 0x8002F788 (the replay takes the pads from the trace)"); }

u32 virt_to_phys(u32 addr) {
    // 0x8002FC50: KSEG0 / KSEG1 by masking; anything else goes through a TLB probe (0x80032A50).
    if (addr - 0x80000000u <= 0x1FFFFFFFu || addr + 0x60000000u <= 0x1FFFFFFFu)
        return addr & 0x1FFFFFFF;
    WM_UNPORTED("virt_to_phys: a mapped address (TLB probe 0x80032A50)");
    return 0;
}

void func_8002FCC0(f32 *m, f32 angle, f32 x, f32 y, f32 z) { WM_UNPORTED("guRotateF: library 0x8002FCC0 (not ported yet)"); }
void mtx_look_at(f32 *m, f32 ex, f32 ey, f32 ez, f32 ax, f32 ay, f32 az, f32 ux, f32 uy, f32 uz) {
    WM_UNPORTED("guLookAtF: library 0x800301B0 (not ported yet)");
}
void mtx_mul4(f32 *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale) {
    WM_UNPORTED("guOrthoF: library 0x800308C0 (not ported yet)");
}
void mtx_perspective(f32 *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 znear, f32 zfar, f32 scale) {
    WM_UNPORTED("guPerspectiveF: library 0x80030B40 (not ported yet)");
}

void mem_copy(u32 src, u32 dst, u32 len) {  // bcopy: overlapping ranges are handled
    if ((src & 0x7FFFFF) + len > RAM_SIZE || (dst & 0x7FFFFF) + len > RAM_SIZE)
        WM_UNPORTED("bcopy: a range past the end of RDRAM");
    std::memmove(g_ram + ram_off(dst), g_ram + ram_off(src), len);
}

void mem_zero(u32 dst, u32 len) {  // bzero
    if ((dst & 0x7FFFFF) + len > RAM_SIZE)
        WM_UNPORTED("bzero: a range past the end of RDRAM");
    std::memset(g_ram + ram_off(dst), 0, len);
}

void osCreateMesgQueue(u32 mq, u32 msgs, s32 count) {
    mem_w32(mq + 0, kThreadTail);  // mtqueue
    mem_w32(mq + 4, kThreadTail);  // fullqueue
    mem_w32(mq + 8, 0);            // validCount
    mem_w32(mq + 12, 0);           // first
    mem_w32(mq + 16, (u32)count);  // msgCount
    mem_w32(mq + 20, msgs);        // msg
}

s32 osRecvMesg(u32 mq, u32 msg, s32 flag) {
    if (mem_s32(mq + 8) == 0) {
        if (flag == 0)
            return -1;  // OS_MESG_NOBLOCK
        WM_UNPORTED("osRecvMesg: a blocking receive on an empty queue (no other thread to send)");
    }
    s32 first = mem_s32(mq + 12), count = mem_s32(mq + 16);
    if (msg != 0)
        mem_w32(msg, mem_u32(mem_u32(mq + 20) + 4u * (u32)first));
    mem_w32(mq + 12, (u32)WM_REM(first + 1, count));
    mem_w32(mq + 8, (u32)(mem_s32(mq + 8) - 1));
    if (mem_u32(mem_u32(mq + 4)) != 0)  // a thread waiting to send
        WM_UNPORTED("osRecvMesg: would wake a thread blocked on a full queue");
    return 0;
}

s32 osSendMesg(u32 mq, u32 msg, s32 flag) {
    s32 valid = mem_s32(mq + 8), count = mem_s32(mq + 16);
    if (!(valid < count)) {
        if (flag != 1)
            return -1;  // not OS_MESG_BLOCK
        WM_UNPORTED("osSendMesg: a blocking send to a full queue (no other thread to receive)");
    }
    s32 slot = WM_REM(mem_s32(mq + 12) + valid, count);
    mem_w32(mem_u32(mq + 20) + 4u * (u32)slot, msg);
    mem_w32(mq + 8, (u32)(valid + 1));
    if (mem_u32(mem_u32(mq + 0)) != 0)  // a thread waiting to receive
        WM_UNPORTED("osSendMesg: would wake a thread blocked on an empty queue");
    return 0;
}

void osCreateThread(u32 t, s32 id, u32 entry, u32 arg, u32 stack, s32 pri) {
    WM_UNPORTED("osCreateThread: library 0x80032200 (boot)");
}
void osStartThread(u32 t) { WM_UNPORTED("osStartThread: library 0x800323C0 (boot)"); }
void osViSetMode(u32 mode) {}             // the host does its own display
void osViSetSpecialFeatures(u32 func) {}  // the host does its own display
void osViBlack(u8 active) {}              // the host does its own display

void mtx_mul_obj(const f32 *a, const f32 *b, f32 *out) { WM_UNPORTED("guMtxCatF: library 0x800335E0 (not ported yet)"); }
void func_80033740(f32 *x, f32 *y, f32 *z) { WM_UNPORTED("guNormalize: library 0x80033740 (not ported yet)"); }

s32 func_800338B0(u32 pfs, s32 flag) {
    WM_UNPORTED("__osMotorAccess: library 0x800338B0 (rumble; what akiemu's no-pak setup returns is not checked yet)");
    return 0;
}
s32 func_800339F4(u32 mq, u32 pfs, s32 ch) {
    WM_UNPORTED("osMotorInit: library 0x800339F4 (rumble)");
    return 0;
}

// ---- wm_main_unported.cpp ----

// The frame the original would have on its thread's stack: a fixed scratch area (kReplayStackTop) for each size.
u32 cur_frame_sp(u32 frame) { return kReplayStackTop - frame; }

}  // namespace wm2000
