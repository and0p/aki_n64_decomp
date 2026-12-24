// wt_main_pads.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_pads.cpp; checked against
// the
// machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x8000544C: reads the controllers once per frame and runs the Rumble Pak. Does nothing while the byte
// 0x80047B12 (No Mercy's PADS_LOCKED) is 1.
// No Mercy: pads_read (0x80005818). The previous frame's OSContPad[4] is copied to a global (0x80047958), not the
// stack; the pre-NMI word 0x8002D29C is an s32 (No Mercy: s16); the motor calls are osMotorStart /
// osMotorStop (func_80017878 / func_80017710) instead of __osMotorAccess(pfs, 1 / 0). Otherwise the same.
// - Waits for last frame's read (osRecvMesg on the SI queue 0x80047910, blocking), copies OSContPad[4] (0x80047940)
//   to 0x80047958, fetches the new data (func_80017DF4), copies the requested pad mask (0x80047B11) into the read
//   mask (0x80047B10) when they differ.
// - mode 1 before a reset: re-queries controller status (func_80017F90 / osRecvMesg / func_80018014) instead
//   of running rumble this frame.
// - Otherwise (after the reset button: rumble_reset(1) first, so rumble stays off) per port: with a pak (0x80047B13
//   bit) a request (0x80047B14[i]) starts the motor on state 0 and counts the state (0x80047B1C[i]) up each frame;
//   state < 0 re-inits the pak if its flag (0x80047B18[i]) is 1 and sends the stop command, counting down unless
//   osMotorStop returned 4; past -3 the port goes idle (flag 0, state 0). A port without a pak acts only while
//   stopping with its flag set: re-init, stop command (result unused), count down.
//   Then the probe counter (s8 0x8002D380) 0-3 probes that port (rumble_probe) and counts on; at 4 it re-queries
//   status and resets to 0.
// - Starts the next read (func_80017D30) and fills the pad records (A_PADS): held, pressed (down now, up before),
//   released (up now, down before) and the stick; zeroed for a port with an error byte or not in the read mask.
void pads_read(s32 mode_arg) {
    s16 mode = (s16)mode_arg;
    if (mem_s8(0x80047B12) == 1)  // pads locked (No Mercy PADS_LOCKED)
        return;
    osRecvMesg(0x80047910, 0, 1);  // SI message queue
    // OSContPad[4] (0x80047940, 6 bytes each) -> previous frame's copy (0x80047958), 6 bytes per step.
    for (u32 off = 0; off < 24; off += 6) {
        for (u32 b = 0; b < 6; b++)
            mem_w8(0x80047958 + off + b, mem_u8(0x80047940 + off + b));
    }
    func_80017DF4(0x80047940);  // osContGetReadData (likely) into OSContPad[4]
    u8 want = mem_u8(0x80047B11);  // requested pad mask (No Mercy PAD_MASK_REQ)
    if (want != mem_u8(0x80047B10))  // pad read mask (No Mercy PAD_MASK)
        mem_w8(0x80047B10, want);

    if (mode == 1 && mem_s32(0x8002D29C) == 0) {  // 1 once the reset button was pressed (No Mercy A_PRE_NMI)
        func_80017F90(0x80047910);  // osContStartQuery (likely)
        osRecvMesg(0x80047910, 0, 1);
        func_80018014(0x80047930);  // osContGetQuery (likely) into OSContStatus[4]
    } else {
        if (mem_s32(0x8002D29C) != 0)
            rumble_reset(1);  // No Mercy rumble_reset(1)
        for (s32 i = 0; i < 4; i++) {
            u32 st = 0x80047B1C + (u32)i;    // s8[4] rumble state (No Mercy RUMBLE_STATE)
            u32 ini = 0x80047B18 + (u32)i;   // s8[4] re-init flag (No Mercy RUMBLE_INIT); A_PAD_HELD_BY_ID's base
            u32 pfs = 0x80047970 + 104u * (u32)i;  // OSPfs[4], 104 bytes each
            if ((mem_u8(0x80047B13) >> i) & 1) {  // ports with a Rumble Pak (No Mercy RUMBLE_MASK)
                if (mem_s8(0x80047B14 + (u32)i) != 0) {  // rumble requested (No Mercy RUMBLE_REQ)
                    s8 v = mem_s8(st);
                    if (v >= 0) {
                        if (v == 0) {
                            func_80017878(pfs);  // osMotorStart
                            v = mem_s8(st);
                        }
                        if (v < 0)
                            rumble_stop((s16)i);
                        else
                            mem_w8(st, (u8)(v + 1));
                        continue;
                    }
                }
                if (mem_s8(st) >= 0)
                    continue;
                // Stopping.
                if (mem_s8(ini) == 1)
                    func_80017B60(0x80047910, pfs, i);  // osMotorInit (likely)
                if (func_80017710(pfs) == 4)  // osMotorStop; 4 keeps the state as is
                    continue;
            } else {
                if (mem_s8(st) >= 0)
                    continue;
                if (mem_s8(ini) != 1)
                    continue;
                func_80017B60(0x80047910, pfs, i);  // osMotorInit (likely)
                func_80017710(pfs);  // osMotorStop; result unused here
            }
            mem_w8(st, (u8)(mem_s8(st) - 1));
            if (mem_s8(st) < -3) {
                mem_w8(ini, 0);
                mem_w8(st, 0);
            }
        }
        s8 n = mem_s8(0x8002D380);  // probe counter (No Mercy PROBE_COUNT)
        if (n < 4) {
            mem_w8(0x8002D380, (u8)(s8)(n + 1));
            rumble_probe((s16)n);
        } else {
            func_80017F90(0x80047910);  // osContStartQuery (likely)
            osRecvMesg(0x80047910, 0, 1);
            func_80018014(0x80047930);  // osContGetQuery (likely)
            mem_w8(0x8002D380, 0);
        }
    }

    func_80017D30(0x80047910);  // osContStartReadData (likely)
    for (u32 i = 0; i < 4; i++) {
        u32 pad = A_PADS + 12 * i;
        u32 c = 0x80047940 + 6 * i;     // OSContPad: u16 buttons, s8 stick x, s8 stick y, u8 errno
        u32 prev = 0x80047958 + 6 * i;  // last frame's OSContPad
        if (mem_u8(c + 4) != 0 || !((mem_u8(0x80047B10) >> i) & 1)) {
            mem_w16(pad + 4, 0);
            mem_w16(pad + 6, 0);
            mem_w16(pad + 8, 0);
            mem_w8(pad + 10, 0);
            mem_w8(pad + 11, 0);
            continue;
        }
        u16 now = mem_u16(c);
        u16 old = mem_u16(prev);
        mem_w16(pad + 4, now);                                    // held
        u16 changed = (u16)(old ^ now);
        mem_w16(pad + 6, (u16)(mem_u16(c) & changed));            // pressed
        mem_w16(pad + 8, (u16)(mem_u16(prev) & changed));         // released
        mem_w8(pad + 10, (u8)mem_s8(c + 2));                      // stick x
        mem_w8(pad + 11, (u8)mem_s8(c + 3));                      // stick y
    }
}

// N64 0x800058E8: looks for a Rumble Pak on port ch. Clears its bit in 0x80047B13; when the pad is in the read mask
// (0x80047B10), its OSContStatus type (0x80047930 + ch * 4) has bit 0x4 and osMotorInit (func_80017B60) returns 0,
// sets the bit again, sending rumble_stop first when the pak is newly found.
// No Mercy: rumble_probe (0x80005C54). No difference found.
void rumble_probe(s32 a0) {
    s16 ch = (s16)a0;
    u8 had = mem_u8(0x80047B13);  // ports with a Rumble Pak
    u32 bit = 1u << (ch & 31);
    mem_w8(0x80047B13, (u8)(had & ~bit));
    if (!((mem_u8(0x80047B10) >> (ch & 31)) & 1))  // pad read mask
        return;
    if (!(mem_u16(0x80047930 + (u32)((s32)ch * 4)) & 4))  // OSContStatus[ch].type
        return;
    if (func_80017B60(0x80047910, 0x80047970 + (u32)((s32)ch * 104), ch) != 0)  // osMotorInit (likely)
        return;
    if (!((had >> (ch & 31)) & 1))
        rumble_stop(ch);
    mem_w8(0x80047B13, (u8)(mem_u8(0x80047B13) | bit));
}

// N64 0x800059E4: asks for rumble on port ch (0x80047B14[ch] = 1 if it was 0).
// No Mercy: rumble_start (0x80005D34). No difference found.
void rumble_start(s32 a0) {
    s16 ch = (s16)a0;
    u32 req = 0x80047B14 + (u32)(s32)ch;  // s8[4] rumble requested
    if (mem_s8(req) == 0)
        mem_w8(req, 1);
}

// N64 0x80005A18: stops rumble on port ch: if requested (0x80047B14[ch] == 1), clears the request and sets the
// state 0x80047B1C[ch] to -1 so pads_read sends stop commands.
// No Mercy: rumble_stop (0x80005D64). No difference found.
void rumble_stop(s32 a0) {
    s16 ch = (s16)a0;
    u32 req = 0x80047B14 + (u32)(s32)ch;  // s8[4] rumble requested
    if (mem_s8(req) == 1) {
        mem_w8(req, 0);
        mem_w8(0x80047B1C + (u32)(s32)ch, (u8)-1);  // s8[4] rumble state
    }
}

// N64 0x80005874: sets the requested pad mask (0x80047B11), which pads_read copies into the read mask (0x80047B10).
// Revenge: pads_read_mask_set (0x80004240).
void pads_read_mask_set(s32 value) {
    mem_w8(0x80047B11, (u8)value);  // u8: requested pad mask (No Mercy PAD_MASK_REQ)
}

// N64 0x80005A58: resets all four ports' rumble: no request (0x80047B14[i] = 0), re-init flag = mode
// (0x80047B18[i]), state -1 (0x80047B1C[i]) so pads_read sends stop commands. Unrolled in the original, port by
// port, in this order.
// Revenge: rumble_reset (0x8000440C).
void rumble_reset(s32 mode) {
    for (u32 i = 0; i < 4; i++) {
        mem_w8(0x80047B14 + i, 0);        // s8[4]: rumble requested (No Mercy RUMBLE_REQ)
        mem_w8(0x80047B18 + i, (u8)mode); // s8[4]: re-init flag (No Mercy RUMBLE_INIT); A_PAD_HELD_BY_ID's base
        mem_w8(0x80047B1C + i, (u8)-1);   // s8[4]: rumble state (No Mercy RUMBLE_STATE)
    }
}
}  // namespace wt
