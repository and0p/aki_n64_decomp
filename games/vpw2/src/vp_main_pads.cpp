// vp_main_pads.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_pads.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// N64 0x80004628: reads the controllers and runs the Rumble Paks. Does nothing while 0x800571DA is 1 (the SI queue
// is held, No Mercy's PADS_LOCKED).
// No Mercy: pads_read (0x80005818). No difference found (identical machine code; addresses differ).
// - Waits for last frame's read (osRecvMesg on the SI queue, blocking), keeps a copy of the previous OSContPad[4],
//   fetches the new data (func_80030558) and copies the requested pad mask 0x800571D9 into 0x800571D8.
// - a0 == 1 with rumble enabled (s16 0x8003C8B2 == 0): re-queries the controller status and skips the rumble work.
// - Otherwise (rumble disabled: rumble_reset(1) first), per port with a pak: a request starts the motor on state 0
//   and counts the state up; a negative state (stopping) re-inits the pak if flagged and sends the stop command,
//   counting down; below -3 the decomp goes idle (state 0, init 0). A decomp without a pak acts only while stopping
//   with its init flag set. Then the probe counter 0x8003C8D0 0-3 probes that port (rumble_probe) and counts on; at
//   4 it re-queries the status and resets to 0.
// - Starts the next read (func_800304D0) and fills the pads at A_PADS: held, pressed (down now, up before),
//   released (up now, down before) and the stick; zeroed for a decomp with an error or not in the pad mask.
void pads_read(s32 a0) {
    s16 mode = (s16)a0;
    if (mem_s8(0x800571DA) == 1)  // s8: 1 while the SI queue is held (No Mercy PADS_LOCKED)
        return;
    osRecvMesg(0x80057008, 0, 1);  // OSMesgQueue: the controller (SI) queue (No Mercy SI_MQ)
    u8 prev[4][6];  // sp+16: last frame's OSContPad[4]
    for (u32 i = 0; i < 4; i++)
        for (u32 b = 0; b < 6; b++)
            prev[i][b] = mem_u8(0x80056FF0 + 6 * i + b);  // OSContPad[4] (No Mercy CONT_PADS)
    func_80030558(0x80056FF0);  // osContGetReadData
    u8 want = mem_u8(0x800571D9);  // u8: the requested pad mask (No Mercy PAD_MASK_REQ)
    if (mem_u8(0x800571D8) != want)  // u8: pads read this frame (No Mercy PAD_MASK)
        mem_w8(0x800571D8, want);

    if (mode == 1 && mem_s16(0x8003C8B2) == 0) {  // s16: non-zero = rumble disabled (No Mercy RUMBLE_OFF)
        func_80030430(0x80057008);   // osContStartQuery
        osRecvMesg(0x80057008, 0, 1);
        func_800304B0(0x80057028);   // osContGetQuery into OSContStatus[4] (No Mercy CONT_STATUS)
    } else {
        if (mem_s16(0x8003C8B2) != 0)
            rumble_reset(1);
        for (u32 i = 0; i < 4; i++) {
            u32 st = 0x800571E4 + i;   // s8[4]: rumble state (No Mercy RUMBLE_STATE)
            u32 ini = 0x800571E0 + i;  // s8[4]: re-init the pak before the stop command (No Mercy RUMBLE_INIT)
            u32 pfs = 0x80057038 + 104 * i;  // OSPfs[4], 104 bytes each (No Mercy PFS)
            if ((mem_u8(0x800571DB) >> i) & 1) {  // u8: ports with a Rumble Pak (No Mercy RUMBLE_MASK)
                if (mem_s8(0x800571DC + i) != 0) {  // s8[4]: rumble wanted (No Mercy RUMBLE_REQ)
                    s8 v = mem_s8(st);
                    if (v >= 0) {
                        if (v == 0) {
                            func_80034690(pfs, 1);  // motor on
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
                    func_800347D4(0x80057008, pfs, (s32)i);  // osMotorInit
                if (func_80034690(pfs, 0) == 4)  // motor off; 4 keeps the state as it is
                    continue;
            } else {
                if (mem_s8(st) >= 0)
                    continue;
                if (mem_s8(ini) != 1)
                    continue;
                func_800347D4(0x80057008, pfs, (s32)i);
                func_80034690(pfs, 0);  // result unused here
            }
            u8 d = (u8)(mem_u8(st) - 1);
            mem_w8(st, d);
            if ((s8)d < -3) {
                mem_w8(ini, 0);
                mem_w8(st, 0);
            }
        }
        s8 n = mem_s8(0x8003C8D0);  // s8: the decomp to probe this frame, 4 = re-query (No Mercy PROBE_COUNT)
        if (n < 4) {
            mem_w8(0x8003C8D0, (u8)(n + 1));
            rumble_probe(n);
        } else {
            func_80030430(0x80057008);
            osRecvMesg(0x80057008, 0, 1);
            func_800304B0(0x80057028);
            mem_w8(0x8003C8D0, 0);
        }
    }

    func_800304D0(0x80057008);  // osContStartReadData
    for (u32 i = 0; i < 4; i++) {
        u32 p = A_PADS + 12 * i;
        u32 c = 0x80056FF0 + 6 * i;
        if (mem_u8(c + 4) != 0 || !((mem_u8(0x800571D8) >> i) & 1)) {  // errno, or not in the pad mask
            mem_w16(p + 4, 0);
            mem_w16(p + 6, 0);
            mem_w16(p + 8, 0);
            mem_w8(p + 10, 0);
            mem_w8(p + 11, 0);
            continue;
        }
        u16 now = mem_u16(c);
        u16 old = (u16)(prev[i][0] << 8 | prev[i][1]);
        mem_w16(p + 4, now);                            // held
        u16 changed = (u16)(now ^ old);
        mem_w16(p + 6, (u16)(changed & mem_u16(c)));    // pressed
        mem_w16(p + 8, (u16)(changed & old));           // released
        mem_w8(p + 10, mem_u8(c + 2));                  // stick x
        mem_w8(p + 11, mem_u8(c + 3));                  // stick y
    }
}

// N64 0x80004A64: looks for a Rumble Pak on port ch. Clears its bit in 0x800571DB; when the pad is read (bit in
// 0x800571D8), its OSContStatus type (0x80057028 + 4 ch) has 0x4 set and osMotorInit succeeds, sets the bit again,
// sending rumble_stop first when the pak is newly found.
// No Mercy: rumble_probe (0x80005C54). No difference found (identical machine code; addresses differ).
void rumble_probe(s32 a0) {
    s16 ch = (s16)a0;
    u8 had = mem_u8(0x800571DB);  // u8: ports with a Rumble Pak (No Mercy RUMBLE_MASK)
    u32 bit = 1u << (ch & 31);
    mem_w8(0x800571DB, (u8)(had & ~bit));
    if (!((mem_u8(0x800571D8) >> ch) & 1))  // u8: pads read this frame (No Mercy PAD_MASK)
        return;
    if (!(mem_u16(0x80057028 + (u32)(s32)ch * 4) & 4))  // OSContStatus[ch].type & CONT_JOYPORT
        return;
    if (func_800347D4(0x80057008, 0x80057038 + (u32)(s32)ch * 104, ch) != 0)  // osMotorInit(SI queue, OSPfs[ch], ch)
        return;
    if (!((had >> ch) & 1))
        rumble_stop(ch);
    mem_w8(0x800571DB, (u8)(mem_u8(0x800571DB) | bit));
}

// N64 0x80004B44: asks for rumble on port ch (0x800571DC[ch] = 1 if it was 0).
// No Mercy: rumble_start (0x80005D34). No difference found (identical machine code; addresses differ).
void rumble_start(s32 a0) {
    s16 ch = (s16)a0;
    if (mem_s8(0x800571DC + (u32)(s32)ch) == 0)  // s8[4]: rumble wanted (No Mercy RUMBLE_REQ)
        mem_w8(0x800571DC + (u32)(s32)ch, 1);
}

// N64 0x80004B74: stops rumble on port ch: if requested, clears the request and sets the state to -1 (stopping).
// No Mercy: rumble_stop (0x80005D64). No difference found (identical machine code; addresses differ).
void rumble_stop(s32 a0) {
    s16 ch = (s16)a0;
    if (mem_s8(0x800571DC + (u32)(s32)ch) == 1) {  // s8[4]: rumble wanted (No Mercy RUMBLE_REQ)
        mem_w8(0x800571DC + (u32)(s32)ch, 0);
        mem_w8(0x800571E4 + (u32)(s32)ch, (u8)-1);  // s8[4]: rumble state (No Mercy RUMBLE_STATE)
    }
}

// N64 0x80004BB4: all four ports: no request, init flag = mode, state -1 (so pads_read sends stop commands).
// No Mercy: rumble_reset (0x80005DA4). No difference found (identical machine code; addresses differ).
void rumble_reset(s32 mode) {
    for (u32 i = 0; i < 4; i++) {
        mem_w8(0x800571DC + i, 0);          // s8[4]: rumble wanted (No Mercy RUMBLE_REQ)
        mem_w8(0x800571E0 + i, (u8)mode);   // s8[4]: re-init flag (No Mercy RUMBLE_INIT)
        mem_w8(0x800571E4 + i, (u8)-1);     // s8[4]: rumble state (No Mercy RUMBLE_STATE)
    }
}

// N64 0x800049E8: sets the requested pad mask byte 0x800571D9 (the pad poll copies it to 0x800571D8).
void pads_read_mask_set(s32 mode) {
    mem_w8(0x800571D9, (u8)mode);  // u8: the requested pad mask (No Mercy PAD_MASK_REQ)
}

}  // namespace vpw2
