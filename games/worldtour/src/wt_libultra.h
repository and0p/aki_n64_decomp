// Library code World Tour's main segment calls (0x800112D0-0x80027060, a band inside the main segment with game
// code on both sides: libultra, libaudio's sequence and sound players, the C compiler's helpers): one prototype
// each, with its N64 address and No Mercy's stub (games/nomercy/src/nm_libultra.h) where it has one. This is the host
// boundary: wt_libultra.cpp stops at WT_UNDECOMPILED in each until the host supplies it (controller state, file reads
// from the asset folder, the renderer, audio).
// Written by _local/wt_main/make_libultra.py from _local/wt_main/boundary.json.
#pragma once
#include <cmath>
#include "wt_base.h"

namespace wt {

void osCreateThread(u32 t, s32 id, u32 entry, u32 arg, u32 stack, s32 pri);      // 0x80011560 (No Mercy osCreateThread 0x80037520): sp = stack - 16
void osStartThread(u32 t);                                                       // 0x800116B0 (No Mercy osStartThread 0x800376E0)
u32 osDriveRomInit();                                                            // 0x80011990 (No Mercy osDriveRomInit 0x80026BE0): returns the cartridge OSPiHandle * (wrestler_model_load stores it at 0x80047BD0)
void osCreateMesgQueue(u32 mq, u32 msgs, s32 count);                             // 0x80011AE0 (No Mercy osCreateMesgQueue 0x80036B60)
s32 osSendMesg(u32 mq, u32 msg, s32 flag);                                       // 0x80011C20 (No Mercy osSendMesg 0x80036E00)
void func_80011D70(u32 addr, s32 len);                                           // 0x80011D70 (No Mercy func_80034310 0x80034310): identified by its callers and code; osInvalDCache by its code (cache ops 0x15 / 0x11 over the range, 8 KB). The host has no cache
s32 osEPiStartDma(u32 handle, u32 io_mesg, s32 direction);                       // 0x80011E20 (No Mercy osEPiStartDma 0x8002EDA0)
s32 osRecvMesg(u32 mq, u32 msg, s32 flag);                                       // 0x80011F00 (No Mercy osRecvMesg 0x80036CD0): msg = the N64 address of the slot, 0 none
void mem_zero(u32 dst, u32 len);                                                 // 0x800120C0 (No Mercy mem_zero 0x80036A30): bzero
void osViSetMode(u32 mode);                                                      // 0x80012500 (No Mercy osViSetMode 0x80038250): the video mode; the host does its own display
void osViBlack(u8 active);                                                       // 0x80012570 (No Mercy osViBlack 0x800387C0): blanks the screen; the host does its own display
u32 osSetIntMask(u32 mask);                                                      // 0x800126C0 (No Mercy osSetIntMask 0x8002E980)
void mem_copy(u32 src, u32 dst, u32 len);                                        // 0x80012CA0 (No Mercy mem_copy 0x80036710): bcopy (src, dst order)
void osViSetSpecialFeatures(u32 func);                                           // 0x80012FB0 (No Mercy osViSetSpecialFeatures 0x800382A0): gamma / dither / divot flags; the host does its own display
void mtx_mul_obj(const f32 *a, const f32 *b, f32 *out);                          // 0x800139F0 (No Mercy mtx_mul_obj 0x80038900): guMtxCatF-shaped 4x4 product out = a x b (bulk.toml name; alias-safe, goes through a temporary)
void func_80013B60(f32 *x, f32 *y, f32 *z);                                      // 0x80013B60 (No Mercy func_80038A60 0x80038A60): identified by its callers and code; guNormalize by its code
inline f32 sqrtf_n64(f32 x) { return std::sqrt(x); }  // 0x80013BF0: sqrt.s
u32 virt_to_phys(u32 addr);                                                      // 0x80013C00 (No Mercy virt_to_phys 0x80034AE0): osVirtualToPhysical (from_revenge.toml name)
void func_80015A3C(u32 seq, u32 data);                                           // 0x80015A3C: alCSeqNew (libaudio): a compressed sequence at data
void func_80015FA0(u32 seqp, u32 seq);                                           // 0x80015FA0: alCSPSetSeq (libaudio): posts AL_SEQP_SEQ_EVT (13)
void func_80015FE0(u32 seqp);                                                    // 0x80015FE0: alCSPPlay (libaudio): posts AL_SEQP_PLAY_EVT (15)
s32 func_80016010(u32 seqp);                                                     // 0x80016010: alCSPGetState (libaudio): seqp->state (+0x2C; 1 playing)
void func_80016020(u32 seqp);                                                    // 0x80016020: alCSPStop (libaudio): posts AL_SEQP_STOPPING_EVT (17)
void func_80016050(u32 seqp, s16 vol);                                           // 0x80016050: alCSPSetVol (libaudio): posts AL_SEQP_VOL_EVT (10)
void func_800167A0(u32 sndp, s16 id);                                            // 0x800167A0: alSndpSetSound (libaudio): the sound the next calls act on
void func_800167E0(u32 sndp);                                                    // 0x800167E0: alSndpStop (libaudio): posts AL_SNDP_STOP_EVT (1)
s16 func_80016880(u32 sndp, u32 sound);                                          // 0x80016880: alSndpAllocate (libaudio): a sound id for an ALSound, -1 none free
void func_80016920(u32 sndp, s16 id, u8 priority);                               // 0x80016920: alSndpSetPriority (libaudio): stores it, no event
void func_80016950(u32 sndp, u8 mix);                                            // 0x80016950: alSndpSetFXMix (libaudio): posts AL_SNDP_FX_EVT (8)
void func_800169B0(u32 sndp, f32 pitch);                                         // 0x800169B0: alSndpSetPitch (libaudio): posts AL_SNDP_PITCH_EVT (4); the f32 comes in a1
void func_80016A10(u32 sndp, u8 pan);                                            // 0x80016A10: alSndpSetPan (libaudio): posts AL_SNDP_PAN_EVT (2)
void func_80016A70(u32 sndp, s16 vol);                                           // 0x80016A70: alSndpSetVol (libaudio): posts AL_SNDP_VOL_EVT (3)
void func_80016AD0(u32 sndp);                                                    // 0x80016AD0: alSndpPlay (libaudio): posts AL_SNDP_PLAY_EVT (0) unless the sound is already playing
s32 func_80017710(u32 pfs);                                                      // 0x80017710 (No Mercy func_80039890 0x80039890): osMotorStop (this libultra has it as a function; No Mercy's is __osMotorAccess(pfs, 0), func_80039890)
s32 func_80017878(u32 pfs);                                                      // 0x80017878 (No Mercy func_80039890 0x80039890): osMotorStart (this libultra has it as a function; No Mercy's is __osMotorAccess(pfs, 1), func_80039890)
s32 func_80017B60(u32 mq, u32 pfs, s32 ch);                                      // 0x80017B60 (No Mercy func_800399D4 0x800399D4): identified by its callers and code; likely osMotorInit
s32 func_80017D30(u32 mq);                                                       // 0x80017D30 (No Mercy func_80034590 0x80034590): identified by its callers and code; likely osContStartReadData (sets the last SI command to 1)
void func_80017DF4(u32 pads);                                                    // 0x80017DF4 (No Mercy func_80034618 0x80034618): identified by its callers and code; likely osContGetReadData (OSContPad[4])
s32 func_80017F90(u32 mq);                                                       // 0x80017F90 (No Mercy func_800344F0 0x800344F0): identified by its callers and code; likely osContStartQuery
void func_80018014(u32 status);                                                  // 0x80018014 (No Mercy func_80034570 0x80034570): identified by its callers and code; likely osContGetQuery (OSContStatus[4])
void mtx_perspective(f32 *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 znear, f32 zfar, f32 scale); // 0x8001BD90 (No Mercy mtx_perspective 0x800359D0): guPerspectiveF-shaped; *persp_norm = the RSP perspNorm
void mtx_lookat(f32 *m, f32 ex, f32 ey, f32 ez, f32 ax, f32 ay, f32 az, f32 ux, f32 uy, f32 uz); // 0x8001C020 (No Mercy mtx_look_at 0x80035040): guLookAtF-shaped: a view from eye (ex, ey, ez) toward (ax, ay, az) with up (ux, uy, uz)
void mtx_ortho(f32 *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);     // 0x8001C7B0 (No Mercy mtx_ortho 0x80035750): guOrthoF-shaped: an orthographic projection of l..r, b..t, n..f, times scale

}  // namespace wt
