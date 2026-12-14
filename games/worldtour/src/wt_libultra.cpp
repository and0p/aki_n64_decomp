// Stubs for the library code in wt_libultra.h: each stops at WT_UNDECOMPILED (the host boundary).
// Written by _local/wt_main/make_libultra.py from _local/wt_main/boundary.json.
#include "wt_libultra.h"

namespace wt {

// 0x80011560.
void osCreateThread(u32 t, s32 id, u32 entry, u32 arg, u32 stack, s32 pri) {
    WT_UNDECOMPILED("osCreateThread: library 0x80011560");
}

// 0x800116B0.
void osStartThread(u32 t) {
    WT_UNDECOMPILED("osStartThread: library 0x800116B0");
}

// 0x80011990.
u32 osDriveRomInit() {
    WT_UNDECOMPILED("osDriveRomInit: library 0x80011990");
    return 0;
}

// 0x80011AE0.
void osCreateMesgQueue(u32 mq, u32 msgs, s32 count) {
    WT_UNDECOMPILED("osCreateMesgQueue: library 0x80011AE0");
}

// 0x80011C20.
s32 osSendMesg(u32 mq, u32 msg, s32 flag) {
    WT_UNDECOMPILED("osSendMesg: library 0x80011C20");
    return 0;
}

// 0x80011D70.
void func_80011D70(u32 addr, s32 len) {
    WT_UNDECOMPILED("func_80011D70: library 0x80011D70");
}

// 0x80011E20.
s32 osEPiStartDma(u32 handle, u32 io_mesg, s32 direction) {
    WT_UNDECOMPILED("osEPiStartDma: library 0x80011E20");
    return 0;
}

// 0x80011F00.
s32 osRecvMesg(u32 mq, u32 msg, s32 flag) {
    WT_UNDECOMPILED("osRecvMesg: library 0x80011F00");
    return 0;
}

// 0x800120C0.
void mem_zero(u32 dst, u32 len) {
    WT_UNDECOMPILED("mem_zero: library 0x800120C0");
}

// 0x80012500.
void osViSetMode(u32 mode) {
    WT_UNDECOMPILED("osViSetMode: library 0x80012500");
}

// 0x80012570.
void osViBlack(u8 active) {
    WT_UNDECOMPILED("osViBlack: library 0x80012570");
}

// 0x800126C0.
u32 osSetIntMask(u32 mask) {
    WT_UNDECOMPILED("osSetIntMask: library 0x800126C0");
    return 0;
}

// 0x80012CA0.
void mem_copy(u32 src, u32 dst, u32 len) {
    WT_UNDECOMPILED("mem_copy: library 0x80012CA0");
}

// 0x80012FB0.
void osViSetSpecialFeatures(u32 func) {
    WT_UNDECOMPILED("osViSetSpecialFeatures: library 0x80012FB0");
}

// 0x800139F0.
void mtx_mul_obj(const f32 *a, const f32 *b, f32 *out) {
    WT_UNDECOMPILED("mtx_mul_obj: library 0x800139F0");
}

// 0x80013B60.
void func_80013B60(f32 *x, f32 *y, f32 *z) {
    WT_UNDECOMPILED("func_80013B60: library 0x80013B60");
}

// 0x80013C00.
u32 virt_to_phys(u32 addr) {
    WT_UNDECOMPILED("virt_to_phys: library 0x80013C00");
    return 0;
}

// 0x80015A3C.
void func_80015A3C(u32 seq, u32 data) {
    WT_UNDECOMPILED("func_80015A3C: library 0x80015A3C");
}

// 0x80015FA0.
void func_80015FA0(u32 seqp, u32 seq) {
    WT_UNDECOMPILED("func_80015FA0: library 0x80015FA0");
}

// 0x80015FE0.
void func_80015FE0(u32 seqp) {
    WT_UNDECOMPILED("func_80015FE0: library 0x80015FE0");
}

// 0x80016010.
s32 func_80016010(u32 seqp) {
    WT_UNDECOMPILED("func_80016010: library 0x80016010");
    return 0;
}

// 0x80016020.
void func_80016020(u32 seqp) {
    WT_UNDECOMPILED("func_80016020: library 0x80016020");
}

// 0x80016050.
void func_80016050(u32 seqp, s16 vol) {
    WT_UNDECOMPILED("func_80016050: library 0x80016050");
}

// 0x800167A0.
void func_800167A0(u32 sndp, s16 id) {
    WT_UNDECOMPILED("func_800167A0: library 0x800167A0");
}

// 0x800167E0.
void func_800167E0(u32 sndp) {
    WT_UNDECOMPILED("func_800167E0: library 0x800167E0");
}

// 0x80016880.
s16 func_80016880(u32 sndp, u32 sound) {
    WT_UNDECOMPILED("func_80016880: library 0x80016880");
    return 0;
}

// 0x80016920.
void func_80016920(u32 sndp, s16 id, u8 priority) {
    WT_UNDECOMPILED("func_80016920: library 0x80016920");
}

// 0x80016950.
void func_80016950(u32 sndp, u8 mix) {
    WT_UNDECOMPILED("func_80016950: library 0x80016950");
}

// 0x800169B0.
void func_800169B0(u32 sndp, f32 pitch) {
    WT_UNDECOMPILED("func_800169B0: library 0x800169B0");
}

// 0x80016A10.
void func_80016A10(u32 sndp, u8 pan) {
    WT_UNDECOMPILED("func_80016A10: library 0x80016A10");
}

// 0x80016A70.
void func_80016A70(u32 sndp, s16 vol) {
    WT_UNDECOMPILED("func_80016A70: library 0x80016A70");
}

// 0x80016AD0.
void func_80016AD0(u32 sndp) {
    WT_UNDECOMPILED("func_80016AD0: library 0x80016AD0");
}

// 0x80017710.
s32 func_80017710(u32 pfs) {
    WT_UNDECOMPILED("func_80017710: library 0x80017710");
    return 0;
}

// 0x80017878.
s32 func_80017878(u32 pfs) {
    WT_UNDECOMPILED("func_80017878: library 0x80017878");
    return 0;
}

// 0x80017B60.
s32 func_80017B60(u32 mq, u32 pfs, s32 ch) {
    WT_UNDECOMPILED("func_80017B60: library 0x80017B60");
    return 0;
}

// 0x80017D30.
s32 func_80017D30(u32 mq) {
    WT_UNDECOMPILED("func_80017D30: library 0x80017D30");
    return 0;
}

// 0x80017DF4.
void func_80017DF4(u32 pads) {
    WT_UNDECOMPILED("func_80017DF4: library 0x80017DF4");
}

// 0x80017F90.
s32 func_80017F90(u32 mq) {
    WT_UNDECOMPILED("func_80017F90: library 0x80017F90");
    return 0;
}

// 0x80018014.
void func_80018014(u32 status) {
    WT_UNDECOMPILED("func_80018014: library 0x80018014");
}

// 0x8001BD90.
void mtx_perspective(f32 *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 znear, f32 zfar, f32 scale) {
    WT_UNDECOMPILED("mtx_perspective: library 0x8001BD90");
}

// 0x8001C020.
void mtx_lookat(f32 *m, f32 ex, f32 ey, f32 ez, f32 ax, f32 ay, f32 az, f32 ux, f32 uy, f32 uz) {
    WT_UNDECOMPILED("mtx_lookat: library 0x8001C020");
}

// 0x8001C7B0.
void mtx_ortho(f32 *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale) {
    WT_UNDECOMPILED("mtx_ortho: library 0x8001C7B0");
}

}  // namespace wt
