// Stubs for the library code in wm_libultra.h: each stops at WM_UNDECOMPILED (the host boundary).
// Written by _local/wm2000_main/make_libultra.py from boundary.json.
#include "wm_libultra.h"

namespace wm2000 {

// 0x80022B48.
void func_80022B48(s32 flags, s32 vol) {
    WM_UNDECOMPILED("func_80022B48: library 0x80022B48");
}

// 0x80022B74.
u32 func_80022B74(u32 song) {
    WM_UNDECOMPILED("func_80022B74: library 0x80022B74");
    return 0;
}

// 0x80022DF4.
u32 func_80022DF4(s16 n) {
    WM_UNDECOMPILED("func_80022DF4: library 0x80022DF4");
    return 0;
}

// 0x80022E74.
u32 func_80022E74(s16 n, s16 vol, s16 pan, s16 restart, s16 prio) {
    WM_UNDECOMPILED("func_80022E74: library 0x80022E74");
    return 0;
}

// 0x80022F8C.
void audio_voices_set(s32 mask, s32 value) {
    WM_UNDECOMPILED("audio_voices_set: library 0x80022F8C");
}

// 0x800230D8.
void func_800230D8(u32 handle, s16 speed) {
    WM_UNDECOMPILED("func_800230D8: library 0x800230D8");
}

// 0x8002318C.
s32 func_8002318C(u32 handle) {
    WM_UNDECOMPILED("func_8002318C: library 0x8002318C");
    return 0;
}

// 0x800231E4.
void func_800231E4(u32 handle, s16 vol) {
    WM_UNDECOMPILED("func_800231E4: library 0x800231E4");
}

// 0x800233B0.
s32 audio_sfx_start(s32 handle, s32 vol) {
    WM_UNDECOMPILED("audio_sfx_start: library 0x800233B0");
    return 0;
}

// 0x80023698.
void func_80023698(u32 fxbank) {
    WM_UNDECOMPILED("func_80023698: library 0x80023698");
}

// 0x8002A2E0.
u32 osSetIntMask(u32 mask) {
    WM_UNDECOMPILED("osSetIntMask: library 0x8002A2E0");
    return 0;
}

// 0x8002A700.
s32 osEPiStartDma(u32 handle, u32 io_mesg, s32 direction) {
    WM_UNDECOMPILED("osEPiStartDma: library 0x8002A700");
    return 0;
}

// 0x8002A7F0.
u32 osCartRomInit() {
    WM_UNDECOMPILED("osCartRomInit: library 0x8002A7F0");
    return 0;
}

// 0x8002F480.
void func_8002F480(u32 addr, s32 len) {
    WM_UNDECOMPILED("func_8002F480: library 0x8002F480");
}

// 0x8002F660.
s32 func_8002F660(u32 mq) {
    WM_UNDECOMPILED("func_8002F660: library 0x8002F660");
    return 0;
}

// 0x8002F6E0.
void func_8002F6E0(u32 status) {
    WM_UNDECOMPILED("func_8002F6E0: library 0x8002F6E0");
}

// 0x8002F700.
s32 func_8002F700(u32 mq) {
    WM_UNDECOMPILED("func_8002F700: library 0x8002F700");
    return 0;
}

// 0x8002F788.
void func_8002F788(u32 pads) {
    WM_UNDECOMPILED("func_8002F788: library 0x8002F788");
}

// 0x8002FC50.
u32 virt_to_phys(u32 addr) {
    WM_UNDECOMPILED("virt_to_phys: library 0x8002FC50");
    return 0;
}

// 0x8002FCC0.
void func_8002FCC0(f32 *m, f32 angle, f32 x, f32 y, f32 z) {
    WM_UNDECOMPILED("func_8002FCC0: library 0x8002FCC0");
}

// 0x800301B0.
void mtx_look_at(f32 *m, f32 ex, f32 ey, f32 ez, f32 ax, f32 ay, f32 az, f32 ux, f32 uy, f32 uz) {
    WM_UNDECOMPILED("mtx_look_at: library 0x800301B0");
}

// 0x800308C0.
void mtx_mul4(f32 *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale) {
    WM_UNDECOMPILED("mtx_mul4: library 0x800308C0");
}

// 0x80030B40.
void mtx_perspective(f32 *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 znear, f32 zfar, f32 scale) {
    WM_UNDECOMPILED("mtx_perspective: library 0x80030B40");
}

// 0x80031450.
void mem_copy(u32 src, u32 dst, u32 len) {
    WM_UNDECOMPILED("mem_copy: library 0x80031450");
}

// 0x80031770.
void mem_zero(u32 dst, u32 len) {
    WM_UNDECOMPILED("mem_zero: library 0x80031770");
}

// 0x80031840.
void osCreateMesgQueue(u32 mq, u32 msgs, s32 count) {
    WM_UNDECOMPILED("osCreateMesgQueue: library 0x80031840");
}

// 0x800319B0.
s32 osRecvMesg(u32 mq, u32 msg, s32 flag) {
    WM_UNDECOMPILED("osRecvMesg: library 0x800319B0");
    return 0;
}

// 0x80031AE0.
s32 osSendMesg(u32 mq, u32 msg, s32 flag) {
    WM_UNDECOMPILED("osSendMesg: library 0x80031AE0");
    return 0;
}

// 0x80032200.
void osCreateThread(u32 t, s32 id, u32 entry, u32 arg, u32 stack, s32 pri) {
    WM_UNDECOMPILED("osCreateThread: library 0x80032200");
}

// 0x800323C0.
void osStartThread(u32 t) {
    WM_UNDECOMPILED("osStartThread: library 0x800323C0");
}

// 0x80032F30.
void osViSetMode(u32 mode) {
    WM_UNDECOMPILED("osViSetMode: library 0x80032F30");
}

// 0x80032F80.
void osViSetSpecialFeatures(u32 func) {
    WM_UNDECOMPILED("osViSetSpecialFeatures: library 0x80032F80");
}

// 0x800334A0.
void osViBlack(u8 active) {
    WM_UNDECOMPILED("osViBlack: library 0x800334A0");
}

// 0x800335E0.
void mtx_mul_obj(const f32 *a, const f32 *b, f32 *out) {
    WM_UNDECOMPILED("mtx_mul_obj: library 0x800335E0");
}

// 0x80033740.
void func_80033740(f32 *x, f32 *y, f32 *z) {
    WM_UNDECOMPILED("func_80033740: library 0x80033740");
}

// 0x800338B0.
s32 func_800338B0(u32 pfs, s32 flag) {
    WM_UNDECOMPILED("func_800338B0: library 0x800338B0");
    return 0;
}

// 0x800339F4.
s32 func_800339F4(u32 mq, u32 pfs, s32 ch) {
    WM_UNDECOMPILED("func_800339F4: library 0x800339F4");
    return 0;
}

}  // namespace wm2000
