// Bodies for nm_libultra.h. The host replaces the N64 OS, the music library and the hardware: a call stops at
// NM_UNDECOMPILED (naming the function and its address) unless it is a no-op on a host (the cache operations and the
// video settings, which only affect the N64 display). Not tagged `// N64`: none of these is decompiled.
#include "nm_libultra.h"

namespace nm {

// 0x80026BE0.
void osDriveRomInit() {
    NM_UNDECOMPILED("osDriveRomInit: libultra 0x80026BE0");
}

// 0x80026F60: music library init (a musConfig-like record; libmus).
void func_80026F60(const u32 *cfg) {
    NM_UNDECOMPILED("func_80026F60: libultra 0x80026F60");
}

// 0x800271E8: music library: master volume (1 effects, 2 songs?).
void func_800271E8(s32 flags, s32 vol) {
    NM_UNDECOMPILED("func_800271E8: libultra 0x800271E8");
}

// 0x80027214: music library: start a song, returns its handle.
u32 func_80027214(u32 song) {
    NM_UNDECOMPILED("func_80027214: libultra 0x80027214");
    return 0;
}

// 0x80027494: music library: start effect n, returns its handle.
u32 func_80027494(s16 n) {
    NM_UNDECOMPILED("func_80027494: libultra 0x80027494");
    return 0;
}

// 0x80027514: music library: start an effect (5 args), returns its handle.
u32 func_80027514(s16 n, s16 vol, s16 pan, s16 restart, s16 prio) {
    NM_UNDECOMPILED("func_80027514: libultra 0x80027514");
    return 0;
}

// 0x8002762C: music library (bulk.toml name). Sound is the host's: empty, as the old nm_main_undecompiled stub was.
void audio_voices_stop(s32 mask, s32 fade) {}

// 0x800276F8: music library: anything still playing.
s32 func_800276F8(s32 flags) {
    NM_UNDECOMPILED("func_800276F8: libultra 0x800276F8");
    return 0;
}

// 0x80027778: music library: stop a handle.
void func_80027778(u32 handle, s16 speed) {
    NM_UNDECOMPILED("func_80027778: libultra 0x80027778");
}

// 0x8002782C: music library: channels playing a handle.
s32 func_8002782C(u32 handle) {
    NM_UNDECOMPILED("func_8002782C: libultra 0x8002782C");
    return 0;
}

// 0x80027884: music library: sets a handle's volume (128 the default); the original returns the number of channels.
void func_80027884(u32 handle, s16 vol) {
    NM_UNDECOMPILED("func_80027884: libultra 0x80027884");
}

// 0x80027A50: music library (bulk.toml name): the original sets the base reverb (reverb: 0-127, not a volume) of each
// voice playing handle and returns how many. Sound is the host's: does nothing and returns 0, as the old
// nm_main_undecompiled stub did.
s32 sfx_reverb_set(s32 handle, s32 reverb) {
    return 0;
}

// 0x80027AD8: music library: pointer bank init.
void func_80027AD8(u32 pbank, u32 wbank_rom) {
    NM_UNDECOMPILED("func_80027AD8: libultra 0x80027AD8");
}

// 0x80027CA0: music library: effect bank init.
void func_80027CA0(u32 fxbank) {
    NM_UNDECOMPILED("func_80027CA0: libultra 0x80027CA0");
}

// 0x80027D38: music library: effect bank select.
void func_80027D38(u32 fxbank) {
    NM_UNDECOMPILED("func_80027D38: libultra 0x80027D38");
}

// 0x80027D50: music library: the pointer bank of an effect bank.
void func_80027D50(u32 fxbank, u32 pbank) {
    NM_UNDECOMPILED("func_80027D50: libultra 0x80027D50");
}

// 0x80029CC4: music library: stores v at 0x80052E70.
void func_80029CC4(s32 v) {
    NM_UNDECOMPILED("func_80029CC4: libultra 0x80029CC4");
}

// 0x8002E980.
u32 osSetIntMask(u32 mask) {
    NM_UNDECOMPILED("osSetIntMask: libultra 0x8002E980");
    return 0;
}

// 0x8002EA20.
void osCreatePiManager(s32 pri, u32 mq, u32 msgs, s32 count) {
    NM_UNDECOMPILED("osCreatePiManager: libultra 0x8002EA20");
}

// 0x8002EDA0.
s32 osEPiStartDma(u32 handle, u32 io_mesg, s32 direction) {
    NM_UNDECOMPILED("osEPiStartDma: libultra 0x8002EDA0");
    return 0;
}

// 0x8002EE40.
u32 osCartRomInit() {
    NM_UNDECOMPILED("osCartRomInit: libultra 0x8002EE40");
    return 0;
}

// 0x8002F470: a 3-argument call (Controller Pak code).
s32 func_8002F470(u32 a0, u32 a1, s32 a2) {
    NM_UNDECOMPILED("func_8002F470: libultra 0x8002F470");
    return 0;
}

// 0x8002FED0.
u32 osFlashInit() {
    NM_UNDECOMPILED("osFlashInit: libultra 0x8002FED0");
    return 0;
}

// 0x800300E0.
s32 osFlashAllErase() {
    NM_UNDECOMPILED("osFlashAllErase: libultra 0x800300E0");
    return 0;
}

// 0x80030220.
s32 osFlashSectorErase(u32 page) {
    NM_UNDECOMPILED("osFlashSectorErase: libultra 0x80030220");
    return 0;
}

// 0x80030370.
s32 osFlashWriteBuffer(u32 mb, s32 pri, u32 dram, u32 mq) {
    NM_UNDECOMPILED("osFlashWriteBuffer: libultra 0x80030370");
    return 0;
}

// 0x80030410.
s32 osFlashWriteArray(u32 page) {
    NM_UNDECOMPILED("osFlashWriteArray: libultra 0x80030410");
    return 0;
}

// 0x80030560.
s32 osFlashReadArray(u32 mb, s32 pri, u32 page, u32 dram, u32 count, u32 mq) {
    NM_UNDECOMPILED("osFlashReadArray: libultra 0x80030560");
    return 0;
}

// 0x80030730.
void osAiSetFrequency(u32 freq) {
    NM_UNDECOMPILED("osAiSetFrequency: libultra 0x80030730");
}

// 0x80034310: osInvalDCache by its code (cache ops 0x15 / 0x11 over the range, 8 KB). The host has no cache: nothing to do.
void func_80034310(u32 addr, s32 len) {}

// 0x800343C0: osInvalICache by its code (cache ops 0x10 / 0x00, 16 KB). The host has no cache: nothing to do.
void func_800343C0(u32 addr, s32 len) {}

// 0x80034440: osWritebackDCache by its code (cache ops 0x19 / 0x01). The host has no cache: nothing to do.
void func_80034440(u32 addr, s32 len) {}

// 0x800344C0: osWritebackDCacheAll by its code (cache op 0x01 over 8 KB, hand asm). The host has no cache: nothing to do.
void func_800344C0() {}

// 0x800344F0: likely osContStartQuery.
s32 func_800344F0(u32 mq) {
    NM_UNDECOMPILED("func_800344F0: libultra 0x800344F0");
    return 0;
}

// 0x80034570: likely osContGetQuery (OSContStatus[4]).
void func_80034570(u32 status) {
    NM_UNDECOMPILED("func_80034570: libultra 0x80034570");
}

// 0x80034590: likely osContStartReadData (sets the last SI command to 1).
s32 func_80034590(u32 mq) {
    NM_UNDECOMPILED("func_80034590: libultra 0x80034590");
    return 0;
}

// 0x80034618: likely osContGetReadData (OSContPad[4]).
void func_80034618(u32 pads) {
    NM_UNDECOMPILED("func_80034618: libultra 0x80034618");
}

// 0x80034770.
s32 osContInit(u32 mq, u32 bitpattern, u32 status) {
    NM_UNDECOMPILED("osContInit: libultra 0x80034770");
    return 0;
}

// 0x80034A80: likely osContSetCh (clamps to 4, last command 0xFE).
s32 func_80034A80(u8 ch) {
    NM_UNDECOMPILED("func_80034A80: libultra 0x80034A80");
    return 0;
}

// 0x80034AE0: osVirtualToPhysical (from_revenge.toml name).
u32 virt_to_phys(u32 addr) {
    NM_UNDECOMPILED("virt_to_phys: libultra 0x80034AE0");
    return 0;
}

// 0x80034B50: guAlignF by its code: turns the model's -z axis to (x, y, z), rolled by angle in degrees; identity when x
// = z = 0.
void func_80034B50(f32 *m, f32 angle, f32 x, f32 y, f32 z) {
    NM_UNDECOMPILED("func_80034B50: libultra 0x80034B50");
}

// 0x80035040: guLookAtF-shaped: a view from eye (ex, ey, ez) toward (ax, ay, az) with up (ux, uy, uz).
void mtx_look_at(f32 *m, f32 ex, f32 ey, f32 ez, f32 ax, f32 ay, f32 az, f32 ux, f32 uy, f32 uz) {
    NM_UNDECOMPILED("mtx_look_at: libultra 0x80035040");
}

// 0x80035750: guOrthoF-shaped: an orthographic projection of l..r, b..t, n..f, times scale.
void mtx_ortho(f32 *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale) {
    NM_UNDECOMPILED("mtx_ortho: libultra 0x80035750");
}

// 0x800359D0: guPerspectiveF-shaped; *persp_norm = the RSP perspNorm.
void mtx_perspective(f32 *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 znear, f32 zfar, f32 scale) {
    NM_UNDECOMPILED("mtx_perspective: libultra 0x800359D0");
}

// 0x80035D50: from World Tour's name; seven floats (likely guPositionF: r, p, h, scale, x, y, z).
void mtx_rotate_xyz(f32 *m, f32 a, f32 b, f32 c, f32 s, f32 x, f32 y, f32 z) {
    NM_UNDECOMPILED("mtx_rotate_xyz: libultra 0x80035D50");
}

// 0x80036600: bcmp: 0 when the two ranges are equal.
s32 func_80036600(u32 a, u32 b, s32 len) {
    NM_UNDECOMPILED("func_80036600: libultra 0x80036600");
    return 0;
}

// 0x80036710: bcopy (src, dst order).
void mem_copy(u32 src, u32 dst, u32 len) {
    NM_UNDECOMPILED("mem_copy: libultra 0x80036710");
}

// 0x80036A30: bzero.
void mem_zero(u32 dst, u32 len) {
    NM_UNDECOMPILED("mem_zero: libultra 0x80036A30");
}

// 0x80036AD0: sprintf (through _Printf; NUL-terminates).
s32 func_80036AD0(char *buf, u32 fmt, ...) {
    NM_UNDECOMPILED("func_80036AD0: libultra 0x80036AD0");
    return 0;
}

// 0x80036B60.
void osCreateMesgQueue(u32 mq, u32 msgs, s32 count) {
    NM_UNDECOMPILED("osCreateMesgQueue: libultra 0x80036B60");
}

// 0x80036CD0: msg = the N64 address of the slot, 0 none.
s32 osRecvMesg(u32 mq, u32 msg, s32 flag) {
    NM_UNDECOMPILED("osRecvMesg: libultra 0x80036CD0");
    return 0;
}

// 0x80036E00.
s32 osSendMesg(u32 mq, u32 msg, s32 flag) {
    NM_UNDECOMPILED("osSendMesg: libultra 0x80036E00");
    return 0;
}

// 0x80036F30.
void osSetEventMesg(u32 event, u32 mq, u32 msg) {
    NM_UNDECOMPILED("osSetEventMesg: libultra 0x80036F30");
}

// 0x80036FE0.
void osSpTaskLoad(u32 task) {
    NM_UNDECOMPILED("osSpTaskLoad: libultra 0x80036FE0");
}

// 0x800371EC.
void osSpTaskStartGo(u32 task) {
    NM_UNDECOMPILED("osSpTaskStartGo: libultra 0x800371EC");
}

// 0x80037220.
void osSpTaskYield() {
    NM_UNDECOMPILED("osSpTaskYield: libultra 0x80037220");
}

// 0x80037240.
u32 osSpTaskYielded(u32 task) {
    NM_UNDECOMPILED("osSpTaskYielded: libultra 0x80037240");
    return 0;
}

// 0x80037520: sp = stack - 16.
void osCreateThread(u32 t, s32 id, u32 entry, u32 arg, u32 stack, s32 pri) {
    NM_UNDECOMPILED("osCreateThread: libultra 0x80037520");
}

// 0x80037610.
void osSetThreadPri(u32 t, s32 pri) {
    NM_UNDECOMPILED("osSetThreadPri: libultra 0x80037610");
}

// 0x800376E0.
void osStartThread(u32 t) {
    NM_UNDECOMPILED("osStartThread: libultra 0x800376E0");
}

// 0x80037E30.
u32 osViGetCurrentFramebuffer() {
    NM_UNDECOMPILED("osViGetCurrentFramebuffer: libultra 0x80037E30");
    return 0;
}

// 0x80037E70.
u32 osViGetNextFramebuffer() {
    NM_UNDECOMPILED("osViGetNextFramebuffer: libultra 0x80037E70");
    return 0;
}

// 0x80037EB0.
void osCreateViManager(s32 pri) {
    NM_UNDECOMPILED("osCreateViManager: libultra 0x80037EB0");
}

// 0x800381F0.
void osViSetEvent(u32 mq, u32 msg, u32 retrace) {
    NM_UNDECOMPILED("osViSetEvent: libultra 0x800381F0");
}

// 0x80038250: the video mode; the host does its own display: nothing to do.
void osViSetMode(u32 mode) {}

// 0x800382A0: gamma / dither / divot flags; the host does its own display: nothing to do.
void osViSetSpecialFeatures(u32 func) {}

// 0x80038410: the host does its own display: nothing to do.
void osViSetYScale(f32 scale) {}

// 0x80038460.
void osViSwapBuffer(u32 fb) {
    NM_UNDECOMPILED("osViSwapBuffer: libultra 0x80038460");
}

// 0x800387C0: blanks the screen; the host does its own display: nothing to do.
void osViBlack(u8 active) {}

// 0x80038880: guMtxF2L by its code (float matrix to fixed-point Mtx).
void func_80038880(u32 mf, u32 m) {
    NM_UNDECOMPILED("func_80038880: libultra 0x80038880");
}

// 0x80038900: guMtxCatF-shaped 4x4 product out = a x b (bulk.toml name; alias-safe, goes through a temporary).
void mtx_mul_obj(const f32 *a, const f32 *b, f32 *out) {
    NM_UNDECOMPILED("mtx_mul_obj: libultra 0x80038900");
}

// 0x80038A60: guNormalize by its code.
void func_80038A60(f32 *x, f32 *y, f32 *z) {
    NM_UNDECOMPILED("func_80038A60: libultra 0x80038A60");
}

// 0x80038BD0: likely osGbpakInit (Transfer Pak).
s32 func_80038BD0(u32 mq, u32 pfs, s32 channel) {
    NM_UNDECOMPILED("func_80038BD0: libultra 0x80038BD0");
    return 0;
}

// 0x80038DD0: likely osGbpakGetStatus.
s32 func_80038DD0(u32 pfs, u32 status) {
    NM_UNDECOMPILED("func_80038DD0: libultra 0x80038DD0");
    return 0;
}

// 0x80038EF0: likely osGbpakPower.
s32 func_80038EF0(u32 pfs, s32 flag) {
    NM_UNDECOMPILED("func_80038EF0: libultra 0x80038EF0");
    return 0;
}

// 0x80039010: likely osGbpakReadWrite.
s32 func_80039010(u32 pfs, u16 flag, u16 address, u32 buffer, u16 size) {
    NM_UNDECOMPILED("func_80039010: libultra 0x80039010");
    return 0;
}

// 0x800391F0: likely osGbpakReadId.
s32 func_800391F0(u32 pfs, u32 id, u32 status) {
    NM_UNDECOMPILED("func_800391F0: libultra 0x800391F0");
    return 0;
}

// 0x80039430: likely osGbpakCheckConnector.
s32 func_80039430(u32 pfs, u32 status) {
    NM_UNDECOMPILED("func_80039430: libultra 0x80039430");
    return 0;
}

// 0x80039890: likely __osMotorAccess (flag 1 osMotorStart, 0 osMotorStop).
s32 func_80039890(u32 pfs, s32 flag) {
    NM_UNDECOMPILED("func_80039890: libultra 0x80039890");
    return 0;
}

// 0x800399D4: likely osMotorInit.
s32 func_800399D4(u32 mq, u32 pfs, s32 ch) {
    NM_UNDECOMPILED("func_800399D4: libultra 0x800399D4");
    return 0;
}

// 0x80039C20: likely osPfsAllocateFile.
s32 func_80039C20(u32 pfs, u16 company, u32 game, u32 name, u32 ext, s32 len, u32 file_no) {
    NM_UNDECOMPILED("func_80039C20: libultra 0x80039C20");
    return 0;
}

// 0x8003A050: likely osPfsDeleteFile.
s32 func_8003A050(u32 pfs, u16 company, u32 game, u32 name, u32 ext) {
    NM_UNDECOMPILED("func_8003A050: libultra 0x8003A050");
    return 0;
}

// 0x8003A270: likely osPfsReadWriteFile.
s32 func_8003A270(u32 pfs, s32 file_no, s32 flag, s32 offset, s32 size, u32 buf) {
    NM_UNDECOMPILED("func_8003A270: libultra 0x8003A270");
    return 0;
}

// 0x8003A6B0: likely osPfsFileState.
s32 func_8003A6B0(u32 pfs, s32 file_no, u32 state) {
    NM_UNDECOMPILED("func_8003A6B0: libultra 0x8003A6B0");
    return 0;
}

// 0x8003A850: likely osPfsFindFile.
s32 func_8003A850(u32 pfs, u16 company, u32 game, u32 name, u32 ext, u32 file_no) {
    NM_UNDECOMPILED("func_8003A850: libultra 0x8003A850");
    return 0;
}

// 0x8003ACF0: likely osPfsFreeBlocks.
s32 func_8003ACF0(u32 pfs, u32 bytes) {
    NM_UNDECOMPILED("func_8003ACF0: libultra 0x8003ACF0");
    return 0;
}

// 0x8003AE00: a Controller Pak call (3 args).
s32 func_8003AE00(u32 a0, u32 a1, s32 a2) {
    NM_UNDECOMPILED("func_8003AE00: libultra 0x8003AE00");
    return 0;
}

// 0x8003AF00: a Controller Pak call (3 args).
s32 func_8003AF00(u32 a0, u32 a1, s32 a2) {
    NM_UNDECOMPILED("func_8003AF00: libultra 0x8003AF00");
    return 0;
}

// 0x8003B1D0: a Controller Pak call (1 arg).
s32 func_8003B1D0(u32 pfs) {
    NM_UNDECOMPILED("func_8003B1D0: libultra 0x8003B1D0");
    return 0;
}

// 0x8003C3A0: calls 0x8003E310(0) (pre-NMI tail; a guess).
void func_8003C3A0() {
    NM_UNDECOMPILED("func_8003C3A0: libultra 0x8003C3A0");
}

// 0x8003C478.
void osInitialize() {
    NM_UNDECOMPILED("osInitialize: libultra 0x8003C478");
}

}  // namespace nm
