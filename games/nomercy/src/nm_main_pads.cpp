// Main segment 0x80005818-0x80006B3C: controller reading (pads_read and the SI lock), the Rumble Pak driver, a
// Controller Pak link stub, and the bit-packer that writes a wrestler's moveset into its save buffer (the writer
// half of bits_read in nm_model.cpp). Static decomp from the asm, not yet run against a recording.
#include "nm_main_pads.h"
#include "nm_libultra.h"
#include "nm_main_wrestler_data.h"

namespace nm {

namespace {

enum : u32 {
    CONT_PADS = 0x80063350,    // OSContPad[4] (6 bytes: u16 buttons, s8 stick x, s8 stick y, u8 errno, pad)
    SI_MQ = 0x80063368,        // the controller (SI) message queue
    CONT_STATUS = 0x80063388,  // OSContStatus[4] (4 bytes: u16 type, u8 status, u8 errno)
    PFS = 0x80063398,          // OSPfs[4], 104 bytes each (the Rumble Pak handles)
    PAD_MASK = 0x80063538,     // u8: pads read this frame, bit per port (copied from PAD_MASK_REQ)
    PAD_MASK_REQ = 0x80063539, // u8: pads_read_mask_set's mask
    PADS_LOCKED = 0x8006353A,  // s8: 1 while pads_lock holds the SI queue; pads_read then does nothing
    RUMBLE_MASK = 0x8006353B,  // u8: ports with a Rumble Pak found by rumble_probe
    RUMBLE_REQ = 0x8006353C,   // s8[4]: 1 = rumble wanted (rumble_start / rumble_stop)
    RUMBLE_INIT = 0x80063540,  // s8[4]: 1 = re-init the pak before the stop command
    RUMBLE_STATE = 0x80063544, // s8[4]: >0 frames running; <0 stop commands sent (counts down to -4, then 0)
    RUMBLE_OFF = 0x80043612,   // s16: non-zero = rumble disabled (every pads_read resets all ports)
    PROBE_COUNT = 0x80043660,  // s8: 0-3 probes port n this frame; 4 re-queries controller status
    BITS_BYTE = 0x80063550,    // s16: bits_write byte cursor
    BITS_BIT = 0x80063552,     // s16: bits_write bit cursor within the byte (0-7, top bit first)
    PACK_LISTS = 0x800442DC,   // u32[2]: moveset field lists (0x80043670, 0x80043C9C), chosen by *sel < 2
    CAT_WIDTH = 0x800442E4,    // s16[]: bits of list index per move category
    CAT_BOUNDS = 0x800443F8,   // s16[]: category c holds move ids [bounds[c], bounds[c+1])
    CAT_LISTS = 0x80045500,    // u32[]: per category, an s16 list of move ids ending in -1
};

} // namespace

// N64 0x80005818: reads the controllers and runs the Rumble Pak. Does nothing while pads_lock holds the SI queue.
// - Waits for last frame's read (osRecvMesg SI_MQ, block), keeps a copy of the previous OSContPad[4], fetches the
//   new data (func_80034618), and copies PAD_MASK_REQ into PAD_MASK.
// - a0 == 1 with rumble enabled: re-queries controller status instead of running rumble this frame.
// - Otherwise (rumble disabled: rumble_reset(1) first) per port with a pak: a request starts the motor on state 0 and
//   counts the state up each frame; state < 0 (stopping) re-inits if flagged and sends the stop command, counting down;
//   past -3 the decomp goes idle (state 0, init 0). A decomp without a pak acts only while stopping with its init flag
//   set: re-init, stop command, count down; with the flag clear its state stays negative.
//   Then PROBE_COUNT 0-3 probes that port (rumble_probe) and counts on; at 4 it re-queries status and resets to 0.
// - Starts the next read (func_80034590) and fills g_pads (0x8009EDA0): held, pressed (down now, up before),
//   released (up now, down before) and the stick; zeroed for a decomp with an error or not in PAD_MASK.
void pads_read(s32 a0) {
    s16 mode = (s16)a0;
    if (mem_s8(PADS_LOCKED) == 1)
        return;
    osRecvMesg(SI_MQ, 0, 1);
    u8 prev[4][6];
    for (u32 i = 0; i < 4; i++)
        for (u32 b = 0; b < 6; b++)
            prev[i][b] = mem_u8(CONT_PADS + 6 * i + b);
    func_80034618(CONT_PADS);
    u8 want = mem_u8(PAD_MASK_REQ);
    if (mem_u8(PAD_MASK) != want)
        mem_w8(PAD_MASK, want);

    if (mode == 1 && mem_s16(RUMBLE_OFF) == 0) {
        func_800344F0(SI_MQ);
        osRecvMesg(SI_MQ, 0, 1);
        func_80034570(CONT_STATUS);
    } else {
        if (mem_s16(RUMBLE_OFF) != 0)
            rumble_reset(1);
        for (u32 i = 0; i < 4; i++) {
            u32 st = RUMBLE_STATE + i;
            u32 ini = RUMBLE_INIT + i;
            u32 pfs = PFS + 104 * i;
            if ((mem_u8(RUMBLE_MASK) >> i) & 1) {
                if (mem_s8(RUMBLE_REQ + i) != 0) {
                    s8 v = mem_s8(st);
                    if (v >= 0) {
                        if (v == 0) {
                            func_80039890(pfs, 1); // motor on
                            v = mem_s8(st);
                        }
                        if (v < 0)
                            rumble_stop((s16)i);
                        else
                            mem_w8(st, (u8)(v + 1));
                        continue;
                    }
                } else if (mem_s8(st) >= 0) {
                    continue;
                }
                // Stopping.
                if (mem_s8(ini) == 1)
                    func_800399D4(SI_MQ, pfs, (s32)i);
                if (func_80039890(pfs, 0) == 4) // motor off; 4 (a pak error, guess) keeps the state as is
                    continue;
            } else {
                if (mem_s8(st) >= 0)
                    continue;
                if (mem_s8(ini) != 1)
                    continue;
                func_800399D4(SI_MQ, pfs, (s32)i);
                func_80039890(pfs, 0); // result unused here
            }
            u8 d = (u8)(mem_u8(st) - 1);
            mem_w8(st, d);
            if ((s8)d < -3) {
                mem_w8(ini, 0);
                mem_w8(st, 0);
            }
        }
        s8 n = mem_s8(PROBE_COUNT);
        if (n < 4) {
            mem_w8(PROBE_COUNT, (u8)(n + 1));
            rumble_probe(n);
        } else {
            func_800344F0(SI_MQ);
            osRecvMesg(SI_MQ, 0, 1);
            func_80034570(CONT_STATUS);
            mem_w8(PROBE_COUNT, 0);
        }
    }

    func_80034590(SI_MQ);
    for (u32 i = 0; i < 4; i++) {
        Pad *p = &g_pads[i];
        u32 c = CONT_PADS + 6 * i;
        if (mem_u8(c + 4) != 0 || !((mem_u8(PAD_MASK) >> i) & 1)) {
            p->held = 0;
            p->pressed = 0;
            p->released = 0;
            p->stick_x = 0;
            p->stick_y = 0;
            continue;
        }
        u16 now = mem_u16(c);
        u16 old = (u16)(prev[i][0] << 8 | prev[i][1]);
        p->held = now;
        u16 changed = (u16)(now ^ old);
        p->pressed = (u16)(changed & mem_u16(c));
        p->released = (u16)(changed & old);
        p->stick_x = (s8)mem_u8(c + 2);
        p->stick_y = (s8)mem_u8(c + 3);
    }
}

// N64 0x80005BD8: sets the mask of pads to read (byte 0x80063539; pads_read copies it to 0x80063538).
void pads_read_mask_set(s32 mode) { mem_w8(PAD_MASK_REQ, (u8)mode); }

// N64 0x80005BE4: takes the SI queue for other use (waits for the pending read, sets PADS_LOCKED); returns the
// queue's address. Called from 0x8000505C.
u32 pads_lock() {
    osRecvMesg(SI_MQ, 0, 1);
    mem_w8(PADS_LOCKED, 1);
    return SI_MQ;
}

// N64 0x80005C28: gives the SI queue back: starts a controller read and clears PADS_LOCKED.
void pads_unlock() {
    func_80034590(SI_MQ);
    mem_w8(PADS_LOCKED, 0);
}

// N64 0x80005C54: looks for a Rumble Pak on port ch. Clears its RUMBLE_MASK bit; when the pad is read (PAD_MASK) and
// its OSContStatus type (0x80063388 + ch*4) has mask 0x4 set (CONT_JOYPORT, bit 2) and osMotorInit succeeds, sets the bit again, sending rumble_stop first
// when the pak is newly found.
void rumble_probe(s32 a0) {
    s16 ch = (s16)a0;
    u8 had = mem_u8(RUMBLE_MASK);
    u32 bit = 1u << (ch & 31);
    mem_w8(RUMBLE_MASK, (u8)(had & ~bit));
    if (!((mem_u8(PAD_MASK) >> ch) & 1))
        return;
    if (!(mem_u16(CONT_STATUS + (u32)(s32)ch * 4) & 4))
        return;
    if (func_800399D4(SI_MQ, PFS + (u32)(s32)ch * 104, ch) != 0)
        return;
    if (!((had >> ch) & 1))
        rumble_stop(ch);
    mem_w8(RUMBLE_MASK, (u8)(mem_u8(RUMBLE_MASK) | bit));
}

// N64 0x80005D34: asks for rumble on port ch (RUMBLE_REQ = 1 if it was 0). Called from 0x80018410.
void rumble_start(s32 a0) {
    s16 ch = (s16)a0;
    if (mem_s8(RUMBLE_REQ + (u32)(s32)ch) == 0)
        mem_w8(RUMBLE_REQ + (u32)(s32)ch, 1);
}

// N64 0x80005D64: stops rumble on port ch: if requested, clears the request and sets the state to -1 (stopping).
void rumble_stop(s32 a0) {
    s16 ch = (s16)a0;
    if (mem_s8(RUMBLE_REQ + (u32)(s32)ch) == 1) {
        mem_w8(RUMBLE_REQ + (u32)(s32)ch, 0);
        mem_w8(RUMBLE_STATE + (u32)(s32)ch, (u8)-1);
    }
}

// N64 0x80005DA4: all four ports: no request, init flag = mode, state -1 (so pads_read sends stop commands).
void rumble_reset(s32 mode) {
    for (u32 i = 0; i < 4; i++) {
        mem_w8(RUMBLE_REQ + i, 0);
        mem_w8(RUMBLE_INIT + i, (u8)mode);
        mem_w8(RUMBLE_STATE + i, (u8)-1);
    }
}

// N64 0x80005DE8: calls ten libultra Controller Pak functions with all-zero arguments. No caller found in the main
// or overlay disassembly; it looks like a stub that only forces those functions to be linked (a guess).
void pfs_link_stub() {
    func_80039C20(0, 0, 0, 0, 0, 0, 0);
    func_8003A050(0, 0, 0, 0, 0);
    func_8003A6B0(0, 0, 0);
    func_8003A850(0, 0, 0, 0, 0, 0);
    func_8003ACF0(0, 0);
    func_8003AF00(0, 0, 0);
    func_8003AE00(0, 0, 0);
    func_8003B1D0(0);
    func_8003A270(0, 0, 0, 0, 0, 0);
    func_8002F470(0, 0, 0);
}

// N64 0x80005EC0: packs a wrestler for saving: the moveset (moveset_pack, `attrs` doubling as its selector) and the
// attribute record (wrestler_data_from_choices).
void wrestler_pack(u32 moves, u32 moves_out, u32 attrs, u32 attrs_out) {
    moveset_pack(moves, moves_out, attrs);
    wrestler_data_from_choices(attrs, attrs_out);
}

// N64 0x80005EFC: unpacks a saved wrestler: the attribute record first (wrestler_data_to_choices), then the moveset
// (moveset_unpack_entries, given the unpacked attributes as its third argument; it takes only a0-a2).
void wrestler_unpack(u32 moves_in, u32 moves, u32 attrs_in, u32 attrs) {
    wrestler_data_to_choices(attrs_in, attrs);
    moveset_unpack_entries(moves_in, moves, attrs);
}

// N64 0x80005F50: appends the low n bits of `value` to buf, top bit first, at the cursor (byte 0x80063550, bit
// 0x80063552); `go` 0 resets the cursor and returns 0. Returns the bytes used so far (a partial byte counts).
// Bits are OR-ed in, so the buffer must start zeroed. `unused` (a1) is never read.
s32 bits_write(u32 buf, s32 unused, unsigned long long value, s32 n, s32 go) {
    (void)unused;
    if (go == 0) {
        mem_w16(BITS_BYTE, 0);
        mem_w16(BITS_BIT, 0);
        return 0;
    }
    while (n > 0) {
        u16 bit = mem_u16(BITS_BIT);
        s32 left = 8 - (s32)bit; // room in the current byte
        if (n + (s32)(s16)bit < 9) {
            // Fits: shift into place and finish.
            s32 sh = (s32)(s16)left - n;
            u32 p = buf + (u32)(s32)mem_s16(BITS_BYTE);
            u8 b = mem_u8(p);
            mem_w8(p, (u8)((u32)(value << (sh & 63)) | b));
            mem_w16(BITS_BIT, (u16)(mem_u16(BITS_BIT) + n));
            n = 0;
        } else {
            // Fill the rest of the byte with the top bits, then keep only the low n bits.
            n = n - (s32)(s16)left;
            u32 p = buf + (u32)(s32)mem_s16(BITS_BYTE);
            u8 b = mem_u8(p);
            mem_w8(p, (u8)((u32)(value >> (n & 63)) | b));
            mem_w16(BITS_BIT, (u16)(mem_u16(BITS_BIT) + left));
            unsigned long long mask = 0;
            for (s32 i = 0; (s16)i < n; i++)
                mask = (mask << 1) | 1;
            value &= mask;
        }
        s16 cur = mem_s16(BITS_BIT);
        if (cur >= 8) {
            mem_w16(BITS_BIT, (u16)(cur - 8));
            mem_w16(BITS_BYTE, (u16)(mem_u16(BITS_BYTE) + 1));
        }
    }
    if (mem_s16(BITS_BIT) != 0)
        return mem_s16(BITS_BYTE) + 1;
    return mem_s16(BITS_BYTE);
}

// N64 0x800067CC: packs a moveset (`moves`: 6-byte records, s16 move id and three flag bytes) into 184 bytes at out.
// The field list (PACK_LISTS[*sel], *sel read as u16, 2 or more meaning 0) is 10-byte entries {s16 record index,
// s16 category[4]} ending in -1. Per field: the first of its four categories whose id range (CAT_BOUNDS) holds the
// move (none, or move 0: category slot 0 and key 0), the key's index in that category's list (CAT_LISTS; 0 if
// absent), and the flags. Written as 3 flag bits, 2 category-slot bits, then w index bits, w being the widest
// CAT_WIDTH among the field's non-zero categories.
void moveset_pack(u32 moves, u32 out, u32 sel) {
    for (s32 i = 0; (s16)i < 184; i++)
        mem_w8(out + (u32)(s32)(s16)i, 0);
    u16 s = mem_u16(sel);
    if (s >= 2)
        s = 0;
    u32 f = mem_u32(PACK_LISTS + (u32)(s32)(s16)s * 4);
    bits_write(0, 184, 0, 0, 0); // a1 is the clear loop's leftover count
    while (mem_s16(f) != -1) {
        u32 e = moves + (u32)(s32)mem_s16(f) * 6;
        s16 val = mem_s16(e);
        s16 key = val;
        s32 k = 0;
        if (val != 0) {
            for (; (s16)k < 4; k++) {
                s16 c = mem_s16(f + 2 + (u32)(s32)(s16)k * 2);
                if (val < mem_s16(CAT_BOUNDS + (u32)(s32)c * 2))
                    continue;
                if (val < mem_s16(CAT_BOUNDS + 2 + (u32)(s32)c * 2))
                    break;
            }
            if ((s16)k >= 4) {
                key = 0;
                k = 0;
            }
        }
        u32 list = mem_u32(CAT_LISTS + (u32)(s32)mem_s16(f + 2 + (u32)(s32)(s16)k * 2) * 4);
        s32 idx = 0;
        s16 m = mem_s16(list);
        while (m != -1) {
            if (m == key)
                break;
            idx++;
            m = mem_s16(list + (u32)(s32)(s16)idx * 2);
        }
        list = mem_u32(CAT_LISTS + (u32)(s32)mem_s16(f + 2 + (u32)(s32)(s16)k * 2) * 4);
        if (mem_s16(list + (u32)(s32)(s16)idx * 2) == -1)
            idx = 0;

        u32 e2 = moves + (u32)(s32)mem_s16(f) * 6;
        u32 flags = mem_s8(e2 + 2) != 0;
        if (mem_s8(e2 + 3) != 0)
            flags |= 2;
        if (mem_s8(e2 + 4) != 0)
            flags |= 4;
        unsigned long long bits = ((unsigned long long)flags << 2) | (unsigned long long)(long long)(s16)k;

        s32 width = 0;
        for (s32 j = 0; (s16)j < 4; j++) {
            s16 c = mem_s16(f + 2 + (u32)(s32)(s16)j * 2);
            if (c == 0)
                continue;
            s16 wd = mem_s16(CAT_WIDTH + (u32)(s32)c * 2);
            if ((s16)width < wd)
                width = wd;
        }
        s16 w = (s16)width;
        unsigned long long v = (bits << (w & 63)) | (unsigned long long)(long long)(s16)idx;
        bits_write(out, w, v, (s16)(width + 5), 1);
        f += 10;
    }
}

} // namespace nm
