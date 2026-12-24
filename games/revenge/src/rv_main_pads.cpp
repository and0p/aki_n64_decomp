// rv_main_pads.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_pads.cpp; checked against
// the machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

namespace revenge {

// N64 0x80003E78: reads the controllers and runs the Rumble Pak. Does nothing while the byte 0x800484F2 (No Mercy
// PADS_LOCKED) is 1.
// No Mercy: pads_read (0x80005818). Same flow; the previous OSContPad[4] copy is kept in RDRAM at 0x80048338 (No
// Mercy: on the stack), and the pre-NMI flag 0x8002EEC0 (1 once the reset
// button is pressed, set by the graphics thread) is a word (No Mercy: s16).
// - Waits for last frame's read (osRecvMesg on the SI queue 0x800482F0, block), copies OSContPad[4] (0x80048320,
//   6 bytes each) to 0x80048338, fetches the new data (func_80023058), and copies the wanted pad mask 0x800484F1
//   into the pad mask 0x800484F0 when they differ.
// - mode 1 before a reset: re-queries controller status (func_80021190, osRecvMesg, func_80021210 into
//   OSContStatus[4] at 0x80048310) instead of running rumble this frame.
// - Otherwise (reset pressed: rumble_reset(1) first) runs each port's rumble state (0x800484FC[i], init flag
//   0x800484F8[i], request 0x800484F4[i], pak mask 0x800484F3, OSPfs 0x80048350 + 104 * i), then probes one port
//   (probe counter 0x80030560, 0-3) or at 4 re-queries status and resets the counter.
// - Starts the next read (func_80022FD0) and fills the 12-byte pad records at 0x8006E178 (A_PADS): held +4,
//   pressed +6, released +8, stick +10 / +11; zeroed for a port with an error or not in the pad mask.
void pads_read(s32 mode) {
    if (mem_s8(0x800484F2) == 1)  // pads locked (No Mercy PADS_LOCKED)
        return;
    osRecvMesg(0x800482F0, 0, 1);  // SI message queue
    for (u32 i = 0; i < 4; i++) {
        // previous OSContPad (0x80048338) = current (0x80048320): lwl/lwr word + halfword
        mem_w32(0x80048338 + 6 * i, mem_u32(0x80048320 + 6 * i));
        mem_w16(0x80048338 + 6 * i + 4, (u16)mem_s16(0x80048320 + 6 * i + 4));
    }
    func_80023058(0x80048320);  // osContGetReadData into OSContPad[4]
    u8 want = mem_u8(0x800484F1);  // wanted pad mask (No Mercy PAD_MASK_REQ)
    if (mem_u8(0x800484F0) != want)
        mem_w8(0x800484F0, want);  // pad mask (No Mercy PAD_MASK)

    bool rumble_run = true;
    if ((s16)mode == 1) {
        if (mem_u32(0x8002EEC0) == 0) {  // pre-NMI flag (word): 1 = reset pressed
            func_80021190(0x800482F0);  // osContStartQuery
            osRecvMesg(0x800482F0, 0, 1);
            func_80021210(0x80048310);  // osContGetQuery into OSContStatus[4]
            rumble_run = false;
        } else {
            rumble_reset(1);
        }
    } else if (mem_u32(0x8002EEC0) != 0) {
        rumble_reset(1);
    }

    if (rumble_run) {
        for (u32 i = 0; i < 4; i++) {
            u32 st = 0x800484FC + i;    // rumble state (No Mercy RUMBLE_STATE)
            u32 ini = 0x800484F8 + i;   // init flag (No Mercy RUMBLE_INIT)
            u32 pfs = 0x80048350 + 104 * i;  // OSPfs per port (No Mercy PFS)
            bool count_down;
            if ((mem_u8(0x800484F3) >> i) & 1) {  // pak present mask (No Mercy RUMBLE_MASK)
                if (mem_s8(0x800484F4 + i) != 0) {  // request (No Mercy RUMBLE_REQ)
                    s8 v = mem_s8(st);
                    if (v >= 0) {
                        if (v == 0) {
                            func_800232A0(pfs, 1);  // motor on
                            v = mem_s8(st);
                        }
                        if (v < 0)
                            rumble_stop((s32)(s16)i);
                        else
                            mem_w8(st, (u8)(v + 1));
                        continue;
                    }
                } else if (mem_s8(st) >= 0) {
                    continue;
                }
                // Stopping.
                if (mem_s8(ini) == 1)
                    func_800233E4(0x800482F0, pfs, (s32)i);  // osMotorInit
                if (func_800232A0(pfs, 0) == 4)  // motor off; 4 keeps the state as is
                    continue;
                count_down = true;
            } else {
                if (mem_s8(st) >= 0)
                    continue;
                if (mem_s8(ini) != 1)
                    continue;
                func_800233E4(0x800482F0, pfs, (s32)i);  // osMotorInit
                func_800232A0(pfs, 0);  // motor off, result unused here
                count_down = true;
            }
            if (count_down) {
                u8 d = (u8)(mem_u8(st) - 1);
                mem_w8(st, d);
                if ((s8)d < -3) {
                    mem_w8(ini, 0);
                    mem_w8(st, 0);
                }
            }
        }
        s8 n = mem_s8(0x80030560);  // probe counter (No Mercy PROBE_COUNT)
        if (n < 4) {
            mem_w8(0x80030560, (u8)(n + 1));
            rumble_probe((s32)n);
        } else {
            func_80021190(0x800482F0);  // osContStartQuery
            osRecvMesg(0x800482F0, 0, 1);
            func_80021210(0x80048310);  // osContGetQuery
            mem_w8(0x80030560, 0);
        }
    }

    func_80022FD0(0x800482F0);  // osContStartReadData
    for (u32 i = 0; i < 4; i++) {
        u32 pad = A_PADS + 12 * i;
        u32 cur = 0x80048320 + 6 * i;   // OSContPad now
        u32 prev = 0x80048338 + 6 * i;  // OSContPad last frame
        if (mem_u8(cur + 4) != 0 || !((mem_u8(0x800484F0) >> i) & 1)) {
            mem_w16(pad + 4, 0);
            mem_w16(pad + 6, 0);
            mem_w16(pad + 8, 0);
            mem_w8(pad + 10, 0);
            mem_w8(pad + 11, 0);
            continue;
        }
        u16 now = mem_u16(cur);
        u16 old = mem_u16(prev);
        mem_w16(pad + 4, now);  // held
        u16 changed = (u16)(now ^ old);
        mem_w16(pad + 6, (u16)(changed & mem_u16(cur)));   // pressed
        mem_w16(pad + 8, (u16)(changed & mem_u16(prev)));  // released
        mem_w8(pad + 10, mem_u8(cur + 2));  // stick x
        mem_w8(pad + 11, mem_u8(cur + 3));  // stick y
    }
}

// N64 0x800042BC: looks for a Rumble Pak on port ch. Clears its bit in 0x800484F3; when the pad is in the pad mask
// (0x800484F0), its OSContStatus type (0x80048310 + ch*4) has bit 0x4 and osMotorInit (func_800233E4) returns 0,
// sets the bit again, sending rumble_stop first when the pak is newly found.
// No Mercy: rumble_probe (0x80005C54). No difference found.
void rumble_probe(s32 a0) {
    s16 ch = (s16)a0;
    u8 had = mem_u8(0x800484F3);  // pak present mask (No Mercy RUMBLE_MASK)
    u32 bit = 1u << (ch & 31);
    mem_w8(0x800484F3, (u8)(had & ~bit));
    if (!(((s32)mem_u8(0x800484F0) >> (ch & 31)) & 1))  // pad mask
        return;
    if (!(mem_u16(0x80048310 + (u32)(s32)ch * 4) & 4))  // OSContStatus.type
        return;
    if (func_800233E4(0x800482F0, 0x80048350 + (u32)(s32)ch * 104, (s32)ch) != 0)  // osMotorInit
        return;
    if (!(((s32)had >> (ch & 31)) & 1))
        rumble_stop((s32)ch);
    mem_w8(0x800484F3, (u8)(mem_u8(0x800484F3) | bit));
}

// N64 0x8000439C: asks for rumble on port ch (request byte 0x800484F4[ch] = 1 if it was 0).
// No Mercy: rumble_start (0x80005D34). No difference found.
void rumble_start(s32 a0) {
    s16 ch = (s16)a0;
    if (mem_s8(0x800484F4 + (u32)(s32)ch) == 0)  // request (No Mercy RUMBLE_REQ)
        mem_w8(0x800484F4 + (u32)(s32)ch, 1);
}

// N64 0x800043CC: stops rumble on port ch: if requested (0x800484F4[ch] == 1), clears the request and sets the
// state 0x800484FC[ch] to -1 (stopping).
// No Mercy: rumble_stop (0x80005D64). No difference found.
void rumble_stop(s32 a0) {
    s16 ch = (s16)a0;
    if (mem_s8(0x800484F4 + (u32)(s32)ch) == 1) {
        mem_w8(0x800484F4 + (u32)(s32)ch, 0);
        mem_w8(0x800484FC + (u32)(s32)ch, (u8)-1);  // rumble state
    }
}

// N64 0x8000440C: all four ports: no request (0x800484F4), init flag (0x800484F8) = mode, state (0x800484FC) -1 so
// pads_read sends stop commands.
// No Mercy: rumble_reset (0x80005DA4). No difference found.
void rumble_reset(s32 mode) {
    for (u32 i = 0; i < 4; i++) {
        mem_w8(0x800484F4 + i, 0);
        mem_w8(0x800484F8 + i, (u8)mode);
        mem_w8(0x800484FC + i, (u8)-1);
    }
}

// N64 0x80004240: sets the wanted pad mask (byte 0x800484F1) that pads_read copies to the active mask 0x800484F0.
// No Mercy: pads_read_mask_set (0x80005BD8).
void pads_read_mask_set(s32 value) {
    mem_w8(0x800484F1, (u8)value);  // wanted pad mask (No Mercy PAD_MASK_REQ)
}

}  // namespace revenge
