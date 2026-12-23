// Library code Revenge's main segment calls (the band 0x80013260-0x80028B48 inside main: the music library,
// libultra, the gu* matrix builders, the C library helpers; the same code as No Mercy's 0x80026BE0 and up, or an
// older version of it): one prototype each, with its N64 address and No Mercy's stub (games/nomercy/src/nm_libultra.h).
// This is the host boundary: rv_libultra.cpp stops at RV_UNDECOMPILED in each until the host supplies it (controller
// state, file reads from the asset folder, the renderer, audio).
// Written by _local/revenge_main/make_libultra.py from boundary.json.
#pragma once
#include <cmath>
#include "rv_base.h"

namespace revenge {

void func_800137F0(s32 flags, s32 vol);                                          // 0x800137F0 (No Mercy func_800271E8 0x800271E8): same code as No Mercy's; music library: master volume (1 effects, 2 songs?)
u32 func_8001381C(u32 song);                                                     // 0x8001381C (No Mercy func_80027214 0x80027214): music library: start a song, returns its handle (older libmus, 376 bytes against No Mercy's 48; caller 0x8000337C stores the handle)
void audio_voices_set(s32 mask, s32 value);                                      // 0x80013B58 (No Mercy audio_voices_stop 0x8002762C): music library (bulk.toml name)
s32 func_80013C24(s32 flags);                                                    // 0x80013C24 (No Mercy func_800276F8 0x800276F8): near-identical code (older libmus); music library: anything still playing
void func_80013CA4(u32 handle, s16 speed);                                       // 0x80013CA4 (No Mercy func_80027778 0x80027778): near-identical code (older libmus); music library: stop a handle
s32 func_80013D58(u32 handle);                                                   // 0x80013D58 (No Mercy func_8002782C 0x8002782C): near-identical code (older libmus); music library: channels playing a handle
s32 audio_sfx_start(s32 handle, s32 vol);                                        // 0x80013F7C (No Mercy sfx_reverb_set 0x80027A50): music library (bulk.toml name): sets the base reverb (vol: 0-127, not a volume) of each voice playing handle
u32 func_80014064(u32 bank, s16 n);                                              // 0x80014064 (No Mercy func_80027494 0x80027494): music library: start effect n from an effect bank (MusBankStartEffect-shaped: the bank comes first, 0x800482D4 from sfx_start), returns its handle; No Mercy's takes n alone
u32 func_80014140(u32 bank, s16 n, s16 vol, s16 pan, s16 restart, s16 prio);     // 0x80014140 (No Mercy func_80027514 0x80027514): music library: start an effect (MusBankStartEffect2-shaped: the bank first, 0x800482D4 from sfx_start_ex), returns its handle; No Mercy's has no bank argument
inline f32 sqrtf_n64(f32 x) { return std::sqrt(x); }  // 0x8001A480: sqrt.s
void func_8001A490(f32 *m, f32 angle, f32 x, f32 y, f32 z);                      // 0x8001A490 (No Mercy func_80034B50 0x80034B50): same code as No Mercy's; likely guRotateF (calls 0x80038A60)
void mtx_look_at(f32 *m, f32 ex, f32 ey, f32 ez, f32 ax, f32 ay, f32 az, f32 ux, f32 uy, f32 uz); // 0x8001A980 (No Mercy mtx_look_at 0x80035040): guLookAtF-shaped: a view from eye (ex, ey, ez) toward (ax, ay, az) with up (ux, uy, uz)
void mtx_mul_obj(const f32 *a, const f32 *b, f32 *out);                          // 0x8001B310 (No Mercy mtx_mul_obj 0x80038900): guMtxCatF by its code (4x4 product through a stack copy); compiled differently from No Mercy's; guMtxCatF-shaped 4x4 product out = a x b (bulk.toml name; alias-safe, goes through a temporary)
void func_8001B4A0(f32 *x, f32 *y, f32 *z);                                      // 0x8001B4A0 (No Mercy func_80038A60 0x80038A60): guNormalize by its code (sum of squares, sqrt, 1/len times each); compiled differently from No Mercy's; guNormalize by its code
void mtx_mul4(f32 *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);      // 0x8001B550 (No Mercy mtx_ortho 0x80035750): guOrthoF-shaped: an orthographic projection of l..r, b..t, n..f, times scale
void mtx_perspective(f32 *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 znear, f32 zfar, f32 scale); // 0x8001B7D0 (No Mercy mtx_perspective 0x800359D0): guPerspectiveF-shaped; *persp_norm = the RSP perspNorm
void func_8001C5B0(u32 addr, s32 len);                                           // 0x8001C5B0 (No Mercy func_80034310 0x80034310): same code as No Mercy's; osInvalDCache by its code (cache ops 0x15 / 0x11 over the range, 8 KB). The host has no cache
u32 osSetIntMask(u32 mask);                                                      // 0x8001C740 (No Mercy osSetIntMask 0x8002E980)
void osCreateMesgQueue(u32 mq, u32 msgs, s32 count);                             // 0x8001C890 (No Mercy osCreateMesgQueue 0x80036B60)
void osCreateThread(u32 t, s32 id, u32 entry, u32 arg, u32 stack, s32 pri);      // 0x8001C8C0 (No Mercy osCreateThread 0x80037520): sp = stack - 16
s32 osRecvMesg(u32 mq, u32 msg, s32 flag);                                       // 0x8001C990 (No Mercy osRecvMesg 0x80036CD0): msg = the N64 address of the slot, 0 none
s32 osSendMesg(u32 mq, u32 msg, s32 flag);                                       // 0x8001CAC0 (No Mercy osSendMesg 0x80036E00)
void osStartThread(u32 t);                                                       // 0x8001CD20 (No Mercy osStartThread 0x800376E0)
u32 virt_to_phys(u32 addr);                                                      // 0x8001CE80 (No Mercy virt_to_phys 0x80034AE0): osVirtualToPhysical (from_revenge.toml name)
void osViSetMode(u32 mode);                                                      // 0x80020ED0 (No Mercy osViSetMode 0x80038250): the video mode; the host does its own display
void osViSetSpecialFeatures(u32 func);                                           // 0x80020F20 (No Mercy osViSetSpecialFeatures 0x800382A0): gamma / dither / divot flags; the host does its own display
void osViBlack(u8 active);                                                       // 0x80021130 (No Mercy osViBlack 0x800387C0): blanks the screen; the host does its own display
s32 func_80021190(u32 mq);                                                       // 0x80021190 (No Mercy func_800344F0 0x800344F0): same code as No Mercy's; likely osContStartQuery
void func_80021210(u32 status);                                                  // 0x80021210 (No Mercy func_80034570 0x80034570): same code as No Mercy's; likely osContGetQuery (OSContStatus[4])
s32 osEPiStartDma(u32 handle, u32 io_mesg, s32 direction);                       // 0x800219B0 (No Mercy osEPiStartDma 0x8002EDA0)
u32 osCartRomInit();                                                             // 0x80021AA0 (No Mercy osCartRomInit 0x8002EE40): osCartRomInit by its code (older libultra: PI domain 0xB0000000, no 64DD drive), returns the OSPiHandle (wrestler_model_load stores it at 0x8004859C); the symbol index names it osDriveRomInit (a call-graph pairing with No Mercy 0x80026BE0)
void mem_copy(u32 src, u32 dst, u32 len);                                        // 0x80021C40 (No Mercy mem_copy 0x80036710): bcopy (src, dst order)
void mem_zero(u32 dst, u32 len);                                                 // 0x80021F60 (No Mercy mem_zero 0x80036A30): bzero
s32 func_80022FD0(u32 mq);                                                       // 0x80022FD0 (No Mercy func_80034590 0x80034590): same code as No Mercy's; likely osContStartReadData (sets the last SI command to 1)
void func_80023058(u32 pads);                                                    // 0x80023058 (No Mercy func_80034618 0x80034618): same code as No Mercy's; likely osContGetReadData (OSContPad[4])
s32 func_800232A0(u32 pfs, s32 flag);                                            // 0x800232A0 (No Mercy func_80039890 0x80039890): same code as No Mercy's; likely __osMotorAccess (flag 1 osMotorStart, 0 osMotorStop)
s32 func_800233E4(u32 mq, u32 pfs, s32 ch);                                      // 0x800233E4 (No Mercy func_800399D4 0x800399D4): same code as No Mercy's; likely osMotorInit

}  // namespace revenge
