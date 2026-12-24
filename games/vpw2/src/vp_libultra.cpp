// Stubs for the library code in vp_libultra.h: each stops at VP_UNDECOMPILED (the host boundary).
// Written by _local/vpw2_main/make_libultra.py from boundary.json.
#include "vp_libultra.h"

namespace vpw2 {

// 0x80023918.
void func_80023918(s32 flags, s32 vol) {
    VP_UNDECOMPILED("func_80023918: library 0x80023918");
}

// 0x80023944.
u32 func_80023944(u32 song) {
    VP_UNDECOMPILED("func_80023944: library 0x80023944");
    return 0;
}

// 0x80023BC4.
u32 func_80023BC4(s16 n) {
    VP_UNDECOMPILED("func_80023BC4: library 0x80023BC4");
    return 0;
}

// 0x80023C44.
u32 func_80023C44(s16 n, s16 vol, s16 pan, s16 restart, s16 prio) {
    VP_UNDECOMPILED("func_80023C44: library 0x80023C44");
    return 0;
}

// 0x80023D5C.
void audio_voices_stop(s32 mask, s32 value) {
    VP_UNDECOMPILED("audio_voices_stop: library 0x80023D5C");
}

// 0x80023EA8.
void func_80023EA8(u32 handle, s16 speed) {
    VP_UNDECOMPILED("func_80023EA8: library 0x80023EA8");
}

// 0x80023F5C.
s32 func_80023F5C(u32 handle) {
    VP_UNDECOMPILED("func_80023F5C: library 0x80023F5C");
    return 0;
}

// 0x80023FB4.
void func_80023FB4(u32 handle, s16 vol) {
    VP_UNDECOMPILED("func_80023FB4: library 0x80023FB4");
}

// 0x80024180.
s32 sfx_reverb_set(s32 handle, s32 vol) {
    VP_UNDECOMPILED("sfx_reverb_set: library 0x80024180");
    return 0;
}

// 0x80024208.
void func_80024208(u32 pbank, u32 wbank_rom) {
    VP_UNDECOMPILED("func_80024208: library 0x80024208");
}

// 0x800243D0.
void func_800243D0(u32 fxbank) {
    VP_UNDECOMPILED("func_800243D0: library 0x800243D0");
}

// 0x80024468.
void func_80024468(u32 fxbank) {
    VP_UNDECOMPILED("func_80024468: library 0x80024468");
}

// 0x80024480.
void func_80024480(u32 fxbank, u32 pbank) {
    VP_UNDECOMPILED("func_80024480: library 0x80024480");
}

// 0x8002B0B0.
u32 osSetIntMask(u32 mask) {
    VP_UNDECOMPILED("osSetIntMask: library 0x8002B0B0");
    return 0;
}

// 0x8002B4D0.
s32 osEPiStartDma(u32 handle, u32 io_mesg, s32 direction) {
    VP_UNDECOMPILED("osEPiStartDma: library 0x8002B4D0");
    return 0;
}

// 0x8002B5C0.
u32 osCartRomInit() {
    VP_UNDECOMPILED("osCartRomInit: library 0x8002B5C0");
    return 0;
}

// 0x80030250.
void func_80030250(u32 addr, s32 len) {
    VP_UNDECOMPILED("func_80030250: library 0x80030250");
}

// 0x80030430.
s32 func_80030430(u32 mq) {
    VP_UNDECOMPILED("func_80030430: library 0x80030430");
    return 0;
}

// 0x800304B0.
void func_800304B0(u32 status) {
    VP_UNDECOMPILED("func_800304B0: library 0x800304B0");
}

// 0x800304D0.
s32 func_800304D0(u32 mq) {
    VP_UNDECOMPILED("func_800304D0: library 0x800304D0");
    return 0;
}

// 0x80030558.
void func_80030558(u32 pads) {
    VP_UNDECOMPILED("func_80030558: library 0x80030558");
}

// 0x80030A20.
u32 virt_to_phys(u32 addr) {
    VP_UNDECOMPILED("virt_to_phys: library 0x80030A20");
    return 0;
}

// 0x80030A90.
void func_80030A90(f32 *m, f32 angle, f32 x, f32 y, f32 z) {
    VP_UNDECOMPILED("func_80030A90: library 0x80030A90");
}

// 0x80030F80.
void mtx_look_at(f32 *m, f32 ex, f32 ey, f32 ez, f32 ax, f32 ay, f32 az, f32 ux, f32 uy, f32 uz) {
    VP_UNDECOMPILED("mtx_look_at: library 0x80030F80");
}

// 0x80031690.
void mtx_ortho(f32 *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale) {
    VP_UNDECOMPILED("mtx_ortho: library 0x80031690");
}

// 0x80031910.
void mtx_perspective(f32 *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 znear, f32 zfar, f32 scale) {
    VP_UNDECOMPILED("mtx_perspective: library 0x80031910");
}

// 0x80032220.
void mem_copy(u32 src, u32 dst, u32 len) {
    VP_UNDECOMPILED("mem_copy: library 0x80032220");
}

// 0x80032540.
void mem_zero(u32 dst, u32 len) {
    VP_UNDECOMPILED("mem_zero: library 0x80032540");
}

// 0x80032610.
void osCreateMesgQueue(u32 mq, u32 msgs, s32 count) {
    VP_UNDECOMPILED("osCreateMesgQueue: library 0x80032610");
}

// 0x80032780.
s32 osRecvMesg(u32 mq, u32 msg, s32 flag) {
    VP_UNDECOMPILED("osRecvMesg: library 0x80032780");
    return 0;
}

// 0x800328B0.
s32 osSendMesg(u32 mq, u32 msg, s32 flag) {
    VP_UNDECOMPILED("osSendMesg: library 0x800328B0");
    return 0;
}

// 0x80032FD0.
void osCreateThread(u32 t, s32 id, u32 entry, u32 arg, u32 stack, s32 pri) {
    VP_UNDECOMPILED("osCreateThread: library 0x80032FD0");
}

// 0x80033190.
void osStartThread(u32 t) {
    VP_UNDECOMPILED("osStartThread: library 0x80033190");
}

// 0x80033D00.
void osViSetMode(u32 mode) {
    VP_UNDECOMPILED("osViSetMode: library 0x80033D00");
}

// 0x80033D50.
void osViSetSpecialFeatures(u32 func) {
    VP_UNDECOMPILED("osViSetSpecialFeatures: library 0x80033D50");
}

// 0x80034270.
void osViBlack(u8 active) {
    VP_UNDECOMPILED("osViBlack: library 0x80034270");
}

// 0x800343C0.
void mtx_mul_obj(const f32 *a, const f32 *b, f32 *out) {
    VP_UNDECOMPILED("mtx_mul_obj: library 0x800343C0");
}

// 0x80034520.
void func_80034520(f32 *x, f32 *y, f32 *z) {
    VP_UNDECOMPILED("func_80034520: library 0x80034520");
}

// 0x80034690.
s32 func_80034690(u32 pfs, s32 flag) {
    VP_UNDECOMPILED("func_80034690: library 0x80034690");
    return 0;
}

// 0x800347D4.
s32 func_800347D4(u32 mq, u32 pfs, s32 ch) {
    VP_UNDECOMPILED("func_800347D4: library 0x800347D4");
    return 0;
}

}  // namespace vpw2
