// Library code Virtual Pro Wrestling 2's main segment calls (0x80023310 and up: libultra, the music library,
// the C library helpers; the same code as No Mercy's 0x80026BE0 and up): one prototype each, with its N64
// address and No Mercy's stub (games/nomercy/src/nm_libultra.h). This is the host boundary: vp_libultra.cpp stops at
// VP_UNDECOMPILED in each until the host supplies it (controller state, file reads from the asset folder, the
// renderer, audio).
// Written by _local/vpw2_main/make_libultra.py from boundary.json.
#pragma once
#include <cmath>
#include <cstdint>
#include "vp_base.h"

namespace vpw2 {

// 64-bit integers, which vp_base.h does not define: the main segment's __ll_to_f (0x80039520) is written
// inline as (f32)(s64)x.
typedef uint64_t u64;
typedef int64_t s64;

void func_80023918(s32 flags, s32 vol);                                          // 0x80023918 (No Mercy func_800271E8 0x800271E8): same code as No Mercy's; music library: master volume (1 effects, 2 songs?)
u32 func_80023944(u32 song);                                                     // 0x80023944 (No Mercy func_80027214 0x80027214): same code as No Mercy's; music library: start a song, returns its handle
u32 func_80023BC4(s16 n);                                                        // 0x80023BC4 (No Mercy func_80027494 0x80027494): same code as No Mercy's; music library: start effect n, returns its handle
u32 func_80023C44(s16 n, s16 vol, s16 pan, s16 restart, s16 prio);               // 0x80023C44 (No Mercy func_80027514 0x80027514): same code as No Mercy's; music library: start an effect (5 args), returns its handle
void audio_voices_stop(s32 mask, s32 value);                                      // 0x80023D5C (No Mercy audio_voices_stop 0x8002762C): music library (bulk.toml name)
void func_80023EA8(u32 handle, s16 speed);                                       // 0x80023EA8 (No Mercy func_80027778 0x80027778): same code as No Mercy's; music library: stop a handle
s32 func_80023F5C(u32 handle);                                                   // 0x80023F5C (No Mercy func_8002782C 0x8002782C): same code as No Mercy's; music library: channels playing a handle
void func_80023FB4(u32 handle, s16 vol);                                         // 0x80023FB4 (No Mercy func_80027884 0x80027884): same code as No Mercy's; music library: sets a handle's volume (128 the default); the original returns the number of channels
s32 sfx_reverb_set(s32 handle, s32 vol);                                        // 0x80024180 (No Mercy sfx_reverb_set 0x80027A50): music library (bulk.toml name): sets the base reverb (vol: 0-127, not a volume) of each voice playing handle
void func_80024208(u32 pbank, u32 wbank_rom);                                    // 0x80024208 (No Mercy func_80027AD8 0x80027AD8): same code as No Mercy's; music library: pointer bank init
void func_800243D0(u32 fxbank);                                                  // 0x800243D0 (No Mercy func_80027CA0 0x80027CA0): same code as No Mercy's; music library: effect bank init
void func_80024468(u32 fxbank);                                                  // 0x80024468 (No Mercy func_80027D38 0x80027D38): same code as No Mercy's; music library: effect bank select
void func_80024480(u32 fxbank, u32 pbank);                                       // 0x80024480 (No Mercy func_80027D50 0x80027D50): same code as No Mercy's; music library: the pointer bank of an effect bank
u32 osSetIntMask(u32 mask);                                                      // 0x8002B0B0 (No Mercy osSetIntMask 0x8002E980)
s32 osEPiStartDma(u32 handle, u32 io_mesg, s32 direction);                       // 0x8002B4D0 (No Mercy osEPiStartDma 0x8002EDA0)
u32 osCartRomInit();                                                             // 0x8002B5C0 (No Mercy osCartRomInit 0x8002EE40)
void func_80030250(u32 addr, s32 len);                                           // 0x80030250 (No Mercy func_80034310 0x80034310): same code as No Mercy's; osInvalDCache by its code (cache ops 0x15 / 0x11 over the range, 8 KB). The host has no cache
s32 func_80030430(u32 mq);                                                       // 0x80030430 (No Mercy func_800344F0 0x800344F0): same code as No Mercy's; likely osContStartQuery
void func_800304B0(u32 status);                                                  // 0x800304B0 (No Mercy func_80034570 0x80034570): same code as No Mercy's; likely osContGetQuery (OSContStatus[4])
s32 func_800304D0(u32 mq);                                                       // 0x800304D0 (No Mercy func_80034590 0x80034590): same code as No Mercy's; likely osContStartReadData (sets the last SI command to 1)
void func_80030558(u32 pads);                                                    // 0x80030558 (No Mercy func_80034618 0x80034618): same code as No Mercy's; likely osContGetReadData (OSContPad[4])
u32 virt_to_phys(u32 addr);                                                      // 0x80030A20 (No Mercy virt_to_phys 0x80034AE0): osVirtualToPhysical (from_revenge.toml name)
inline f32 sqrtf_n64(f32 x) { return std::sqrt(x); }  // 0x80030A80: sqrt.s
void func_80030A90(f32 *m, f32 angle, f32 x, f32 y, f32 z);                      // 0x80030A90 (No Mercy func_80034B50 0x80034B50): same code as No Mercy's; guAlignF by its code: turns the model's -z axis to (x, y, z), rolled by angle in degrees; identity when x = z = 0
void mtx_look_at(f32 *m, f32 ex, f32 ey, f32 ez, f32 ax, f32 ay, f32 az, f32 ux, f32 uy, f32 uz); // 0x80030F80 (No Mercy mtx_look_at 0x80035040): guLookAtF-shaped: a view from eye (ex, ey, ez) toward (ax, ay, az) with up (ux, uy, uz)
void mtx_ortho(f32 *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);      // 0x80031690 (No Mercy mtx_ortho 0x80035750): guOrthoF-shaped: an orthographic projection of l..r, b..t, n..f, times scale
void mtx_perspective(f32 *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 znear, f32 zfar, f32 scale); // 0x80031910 (No Mercy mtx_perspective 0x800359D0): guPerspectiveF-shaped; *persp_norm = the RSP perspNorm
void mem_copy(u32 src, u32 dst, u32 len);                                        // 0x80032220 (No Mercy mem_copy 0x80036710): bcopy (src, dst order)
void mem_zero(u32 dst, u32 len);                                                 // 0x80032540 (No Mercy mem_zero 0x80036A30): bzero
void osCreateMesgQueue(u32 mq, u32 msgs, s32 count);                             // 0x80032610 (No Mercy osCreateMesgQueue 0x80036B60)
s32 osRecvMesg(u32 mq, u32 msg, s32 flag);                                       // 0x80032780 (No Mercy osRecvMesg 0x80036CD0): msg = the N64 address of the slot, 0 none
s32 osSendMesg(u32 mq, u32 msg, s32 flag);                                       // 0x800328B0 (No Mercy osSendMesg 0x80036E00)
void osCreateThread(u32 t, s32 id, u32 entry, u32 arg, u32 stack, s32 pri);      // 0x80032FD0 (No Mercy osCreateThread 0x80037520): sp = stack - 16
void osStartThread(u32 t);                                                       // 0x80033190 (No Mercy osStartThread 0x800376E0)
void osViSetMode(u32 mode);                                                      // 0x80033D00 (No Mercy osViSetMode 0x80038250): the video mode; the host does its own display
void osViSetSpecialFeatures(u32 func);                                           // 0x80033D50 (No Mercy osViSetSpecialFeatures 0x800382A0): gamma / dither / divot flags; the host does its own display
void osViBlack(u8 active);                                                       // 0x80034270 (No Mercy osViBlack 0x800387C0): blanks the screen; the host does its own display
void mtx_mul_obj(const f32 *a, const f32 *b, f32 *out);                          // 0x800343C0 (No Mercy mtx_mul_obj 0x80038900): guMtxCatF-shaped 4x4 product out = a x b (bulk.toml name; alias-safe, goes through a temporary)
void func_80034520(f32 *x, f32 *y, f32 *z);                                      // 0x80034520 (No Mercy func_80038A60 0x80038A60): same code as No Mercy's; guNormalize by its code
s32 func_80034690(u32 pfs, s32 flag);                                            // 0x80034690 (No Mercy func_80039890 0x80039890): same code as No Mercy's; likely __osMotorAccess (flag 1 osMotorStart, 0 osMotorStop)
s32 func_800347D4(u32 mq, u32 pfs, s32 ch);                                      // 0x800347D4 (No Mercy func_800399D4 0x800399D4): same code as No Mercy's; likely osMotorInit

}  // namespace vpw2
