// wm_main_pads.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_pads.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x80004628: reads the controllers and runs the Rumble Pak. Does nothing while the SI queue is locked.
// No Mercy: pads_read (0x80005818). No difference found (addresses only; the pad records are RDRAM at 0x80095184).
// - Waits for last frame's read (osRecvMesg on the SI queue 0x80057228, blocking), keeps a copy of the previous
//   OSContPad[4] (0x80057210), fetches the new data (func_8002F788), and copies the requested pad mask 0x800573F9
//   into the read mask 0x800573F8.
// - mode == 1 with no reset pending (s16 0x8003BAD2 == 0): re-queries controller status instead of running rumble.
// - Otherwise (after the reset button: rumble_reset(1) first), per port: a request (0x800573FC) starts the motor on
//   state 0 and counts the state (0x80057404) up; state < 0 re-inits the pak if flagged (0x80057400) and sends the stop
//   command, counting down; past -3 the port goes idle. Then the probe counter 0x8003BAF0 (0-3) probes that port
//   with rumble_probe, at 4 re-queries status and resets to 0.
// - Starts the next read (func_8002F700) and fills the 12-byte pad records at 0x80095184 (+0 held, +2 pressed,
//   +4 released, +6 / +7 stick x / y), zeroed for a port with an error or not in the read mask.
void pads_read(s32 mode) {
    s16 m = (s16)mode;
    if (mem_s8(0x800573FA) == 1)  // s8: 1 while the SI queue is locked (No Mercy's A_SI_BUSY)
        return;
    osRecvMesg(0x80057228, 0, 1);  // the SI message queue (No Mercy's A_SI_MQ)
    u8 prev[4][6];                 // sp+16: last frame's OSContPad[4]
    for (u32 i = 0; i < 4; i++)
        for (u32 b = 0; b < 6; b++)
            prev[i][b] = mem_u8(0x80057210 + 6 * i + b);  // OSContPad[4] (No Mercy's CONT_PADS)
    func_8002F788(0x80057210);     // osContGetReadData
    u8 want = mem_u8(0x800573F9);  // u8: the requested pad mask (No Mercy's PAD_MASK_REQ)
    if (mem_u8(0x800573F8) != want)  // u8: pads read this frame (No Mercy's A_PAD_MASK)
        mem_w8(0x800573F8, want);

    if (m == 1 && mem_s16(0x8003BAD2) == 0) {  // s16: 1 after the reset button (No Mercy's A_PRE_NMI)
        func_8002F660(0x80057228);  // osContStartQuery
        osRecvMesg(0x80057228, 0, 1);
        func_8002F6E0(0x80057248);  // osContGetQuery into OSContStatus[4] (No Mercy's A_CONT_STATUS)
    } else {
        if (mem_s16(0x8003BAD2) != 0)
            rumble_reset(1);
        for (u32 i = 0; i < 4; i++) {
            u32 st = 0x80057404 + i;    // s8[4]: rumble state (No Mercy's A_RUMBLE_STATE)
            u32 ini = 0x80057400 + i;   // s8[4]: re-init before the stop command (No Mercy's A_RUMBLE_INIT)
            u32 pfs = 0x80057258 + 104 * i;  // OSPfs[4], 104 bytes each (No Mercy's PFS)
            if ((mem_u8(0x800573FB) >> i) & 1) {  // u8: ports with a Rumble Pak (No Mercy's A_RUMBLE_MASK)
                if (mem_s8(0x800573FC + i) != 0) {  // s8[4]: rumble requested (No Mercy's A_RUMBLE_REQ)
                    s8 v = mem_s8(st);
                    if (v >= 0) {
                        if (v == 0) {
                            func_800338B0(pfs, 1);  // motor on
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
                    func_800339F4(0x80057228, pfs, (s32)i);
                if (func_800338B0(pfs, 0) == 4)  // motor off; 4 keeps the state as it is
                    continue;
            } else {
                if (mem_s8(st) >= 0)
                    continue;
                if (mem_s8(ini) != 1)
                    continue;
                func_800339F4(0x80057228, pfs, (s32)i);
                func_800338B0(pfs, 0);  // result unused here
            }
            u8 d = (u8)(mem_u8(st) - 1);
            mem_w8(st, d);
            if ((s8)d < -3) {
                mem_w8(ini, 0);
                mem_w8(st, 0);
            }
        }
        s8 n = mem_s8(0x8003BAF0);  // s8: the port probed this frame, 0-3; 4 re-queries (No Mercy's PROBE_COUNT)
        if (n < 4) {
            mem_w8(0x8003BAF0, (u8)(n + 1));
            rumble_probe(n);
        } else {
            func_8002F660(0x80057228);
            osRecvMesg(0x80057228, 0, 1);
            func_8002F6E0(0x80057248);
            mem_w8(0x8003BAF0, 0);
        }
    }

    func_8002F700(0x80057228);  // osContStartReadData
    for (u32 i = 0; i < 4; i++) {
        u32 p = 0x80095184 + 12 * i;  // the pad record (the asm addresses it as 0x80095180 + 4)
        u32 c = 0x80057210 + 6 * i;
        if (mem_u8(c + 4) != 0 || !((mem_u8(0x800573F8) >> i) & 1)) {
            mem_w16(p + 0, 0);
            mem_w16(p + 2, 0);
            mem_w16(p + 4, 0);
            mem_w8(p + 6, 0);
            mem_w8(p + 7, 0);
            continue;
        }
        u16 now = mem_u16(c);
        u16 old = (u16)(prev[i][0] << 8 | prev[i][1]);
        mem_w16(p + 0, now);                         // held
        u16 changed = (u16)(now ^ old);
        mem_w16(p + 2, (u16)(changed & mem_u16(c)));  // pressed: down now, up before
        mem_w16(p + 4, (u16)(changed & old));         // released: up now, down before
        mem_w8(p + 6, mem_u8(c + 2));                 // stick x
        mem_w8(p + 7, mem_u8(c + 3));                 // stick y
    }
}

// N64 0x80004A64: looks for a Rumble Pak on port ch. Clears its bit in 0x800573FB; when the pad is read (bit in
// 0x800573F8), its OSContStatus type (0x80057248 + ch*4) has bit 0x4 and osMotorInit succeeds, sets the bit again,
// sending rumble_stop first when the pak is newly found.
// No Mercy: rumble_probe (0x80005C54). No difference found.
void rumble_probe(s32 a0) {
    s16 ch = (s16)a0;
    u8 had = mem_u8(0x800573FB);  // u8: ports with a Rumble Pak (No Mercy's A_RUMBLE_MASK)
    u32 bit = 1u << (ch & 31);
    mem_w8(0x800573FB, (u8)(had & ~bit));
    if (!(((u32)mem_u8(0x800573F8) >> (ch & 31)) & 1))  // pads read this frame
        return;
    if (!(mem_u16(0x80057248 + (u32)(s32)ch * 4) & 4))  // OSContStatus[ch].type
        return;
    // osMotorInit(SI queue, OSPfs[ch], ch)
    if (func_800339F4(0x80057228, 0x80057258 + (u32)(s32)ch * 104, ch) != 0)
        return;
    if (!(((u32)had >> (ch & 31)) & 1))
        rumble_stop(ch);
    mem_w8(0x800573FB, (u8)(mem_u8(0x800573FB) | bit));
}

// N64 0x80004B44: asks for rumble on port ch: the request byte 0x800573FC[ch] = 1 if it was 0.
// No Mercy: rumble_start (0x80005D34). No difference found.
void rumble_start(s32 a0) {
    s16 ch = (s16)a0;
    if (mem_s8(0x800573FC + (u32)(s32)ch) == 0)  // s8[4]: rumble requested (No Mercy's A_RUMBLE_REQ)
        mem_w8(0x800573FC + (u32)(s32)ch, 1);
}

// N64 0x80004B74: ends a rumble request on port ch: if 0x800573FC[ch] is 1, clears it and sets the state
// 0x80057404[ch] to -1 so pads_read sends the stop commands.
// No Mercy: rumble_stop (0x80005D64). No difference found.
void rumble_stop(s32 a0) {
    s16 ch = (s16)a0;
    if (mem_s8(0x800573FC + (u32)(s32)ch) == 1) {
        mem_w8(0x800573FC + (u32)(s32)ch, 0);
        mem_w8(0x80057404 + (u32)(s32)ch, (u8)-1);  // s8[4]: rumble state (No Mercy's A_RUMBLE_STATE)
    }
}

// N64 0x80004BB4: all four ports: no request, re-init flag = mode, state -1 (so pads_read sends stop commands).
// No Mercy: rumble_reset (0x80005DA4). No difference found.
void rumble_reset(s32 mode) {
    for (u32 i = 0; i < 4; i++) {
        mem_w8(0x800573FC + i, 0);          // request (No Mercy's A_RUMBLE_REQ)
        mem_w8(0x80057400 + i, (u8)mode);   // re-init flag (No Mercy's A_RUMBLE_INIT)
        mem_w8(0x80057404 + i, (u8)-1);     // state (No Mercy's A_RUMBLE_STATE)
    }
}

// N64 0x800049E8: stores the pad-read mask byte (0x800573F9).
// No Mercy: pads_read_mask_set (0x80005BD8).
void pads_read_mask_set(s32 mask) {
    mem_w8(0x800573F9, (u8)mask);  // pad-read mask
}

}  // namespace wm2000
