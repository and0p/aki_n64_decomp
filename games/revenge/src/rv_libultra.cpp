// Stubs for the library code in rv_libultra.h: each stops at RV_UNDECOMPILED (the host boundary).
// Written by _local/revenge_main/make_libultra.py from boundary.json.
#include "rv_libultra.h"

namespace revenge {

// 0x800137F0.
void func_800137F0(s32 flags, s32 vol) {
    RV_UNDECOMPILED("func_800137F0: library 0x800137F0");
}

// 0x8001381C.
u32 func_8001381C(u32 song) {
    RV_UNDECOMPILED("func_8001381C: library 0x8001381C");
    return 0;
}

// 0x80013B58.
void audio_voices_set(s32 mask, s32 value) {
    RV_UNDECOMPILED("audio_voices_set: library 0x80013B58");
}

// 0x80013C24.
s32 func_80013C24(s32 flags) {
    RV_UNDECOMPILED("func_80013C24: library 0x80013C24");
    return 0;
}

// 0x80013CA4.
void func_80013CA4(u32 handle, s16 speed) {
    RV_UNDECOMPILED("func_80013CA4: library 0x80013CA4");
}

// 0x80013D58.
s32 func_80013D58(u32 handle) {
    RV_UNDECOMPILED("func_80013D58: library 0x80013D58");
    return 0;
}

// 0x80013F7C.
s32 audio_sfx_start(s32 handle, s32 vol) {
    RV_UNDECOMPILED("audio_sfx_start: library 0x80013F7C");
    return 0;
}

// 0x80014064.
u32 func_80014064(u32 bank, s16 n) {
    RV_UNDECOMPILED("func_80014064: library 0x80014064");
    return 0;
}

// 0x80014140.
u32 func_80014140(u32 bank, s16 n, s16 vol, s16 pan, s16 restart, s16 prio) {
    RV_UNDECOMPILED("func_80014140: library 0x80014140");
    return 0;
}

// 0x8001A490.
void func_8001A490(f32 *m, f32 angle, f32 x, f32 y, f32 z) {
    RV_UNDECOMPILED("func_8001A490: library 0x8001A490");
}

// 0x8001A980.
void mtx_look_at(f32 *m, f32 ex, f32 ey, f32 ez, f32 ax, f32 ay, f32 az, f32 ux, f32 uy, f32 uz) {
    RV_UNDECOMPILED("mtx_look_at: library 0x8001A980");
}

// 0x8001B310.
void mtx_mul_obj(const f32 *a, const f32 *b, f32 *out) {
    RV_UNDECOMPILED("mtx_mul_obj: library 0x8001B310");
}

// 0x8001B4A0.
void func_8001B4A0(f32 *x, f32 *y, f32 *z) {
    RV_UNDECOMPILED("func_8001B4A0: library 0x8001B4A0");
}

// 0x8001B550.
void mtx_mul4(f32 *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale) {
    RV_UNDECOMPILED("mtx_mul4: library 0x8001B550");
}

// 0x8001B7D0.
void mtx_perspective(f32 *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 znear, f32 zfar, f32 scale) {
    RV_UNDECOMPILED("mtx_perspective: library 0x8001B7D0");
}

// 0x8001C5B0.
void func_8001C5B0(u32 addr, s32 len) {
    RV_UNDECOMPILED("func_8001C5B0: library 0x8001C5B0");
}

// 0x8001C740.
u32 osSetIntMask(u32 mask) {
    RV_UNDECOMPILED("osSetIntMask: library 0x8001C740");
    return 0;
}

// 0x8001C890.
void osCreateMesgQueue(u32 mq, u32 msgs, s32 count) {
    RV_UNDECOMPILED("osCreateMesgQueue: library 0x8001C890");
}

// 0x8001C8C0.
void osCreateThread(u32 t, s32 id, u32 entry, u32 arg, u32 stack, s32 pri) {
    RV_UNDECOMPILED("osCreateThread: library 0x8001C8C0");
}

// 0x8001C990.
s32 osRecvMesg(u32 mq, u32 msg, s32 flag) {
    RV_UNDECOMPILED("osRecvMesg: library 0x8001C990");
    return 0;
}

// 0x8001CAC0.
s32 osSendMesg(u32 mq, u32 msg, s32 flag) {
    RV_UNDECOMPILED("osSendMesg: library 0x8001CAC0");
    return 0;
}

// 0x8001CD20.
void osStartThread(u32 t) {
    RV_UNDECOMPILED("osStartThread: library 0x8001CD20");
}

// 0x8001CE80.
u32 virt_to_phys(u32 addr) {
    RV_UNDECOMPILED("virt_to_phys: library 0x8001CE80");
    return 0;
}

// 0x80020ED0.
void osViSetMode(u32 mode) {
    RV_UNDECOMPILED("osViSetMode: library 0x80020ED0");
}

// 0x80020F20.
void osViSetSpecialFeatures(u32 func) {
    RV_UNDECOMPILED("osViSetSpecialFeatures: library 0x80020F20");
}

// 0x80021130.
void osViBlack(u8 active) {
    RV_UNDECOMPILED("osViBlack: library 0x80021130");
}

// 0x80021190.
s32 func_80021190(u32 mq) {
    RV_UNDECOMPILED("func_80021190: library 0x80021190");
    return 0;
}

// 0x80021210.
void func_80021210(u32 status) {
    RV_UNDECOMPILED("func_80021210: library 0x80021210");
}

// 0x800219B0.
s32 osEPiStartDma(u32 handle, u32 io_mesg, s32 direction) {
    RV_UNDECOMPILED("osEPiStartDma: library 0x800219B0");
    return 0;
}

// 0x80021AA0.
u32 osCartRomInit() {
    RV_UNDECOMPILED("osCartRomInit: library 0x80021AA0");
    return 0;
}

// 0x80021C40.
void mem_copy(u32 src, u32 dst, u32 len) {
    RV_UNDECOMPILED("mem_copy: library 0x80021C40");
}

// 0x80021F60.
void mem_zero(u32 dst, u32 len) {
    RV_UNDECOMPILED("mem_zero: library 0x80021F60");
}

// 0x80022FD0.
s32 func_80022FD0(u32 mq) {
    RV_UNDECOMPILED("func_80022FD0: library 0x80022FD0");
    return 0;
}

// 0x80023058.
void func_80023058(u32 pads) {
    RV_UNDECOMPILED("func_80023058: library 0x80023058");
}

// 0x800232A0.
s32 func_800232A0(u32 pfs, s32 flag) {
    RV_UNDECOMPILED("func_800232A0: library 0x800232A0");
    return 0;
}

// 0x800233E4.
s32 func_800233E4(u32 mq, u32 pfs, s32 ch) {
    RV_UNDECOMPILED("func_800233E4: library 0x800233E4");
    return 0;
}

}  // namespace revenge
