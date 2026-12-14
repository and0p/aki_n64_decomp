// Declarations for nm_ovlc_01.cpp: the start of ovl_c (the menus, 0x80106760-0x801079B4): the three entry stubs
// ovl_a calls, the build of the 43 menu screens' item records, and the per-item draw (placement matrix, render mode
// and the item-kind dispatch to the widget drawers). Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void ovlc_setup();                                                              // 0x80106760
void ovlc_teardown();                                                           // 0x8010677C
s32 ovlc_frame();                                                               // 0x80106798
void menu_screens_build();                                                      // 0x801067B4 (+ fragment 0x8010684C)
void menu_item_draw_kind(u32 *dl, u32 item, s32 arg2, s32 arg3);                // 0x80106B14
void dl_env_color_by_pad(u32 unused, s32 kind);                                 // 0x801073EC
void menu_item_draw(u32 item, u32 xf, u32 flags, s32 arg3, s32 arg4);           // 0x80107498
void menu_item_set_depth(u32 item, s32 add);                                    // 0x8010791C
s32 menu_item_index_offset(u32 item, s32 index);                                // 0x80107968

// Not decompiled yet (main segment or another file):
void ovlc_80108B10();                                   // 0x80108B10: ovl_c set-up (nm_ovlc_02: menu_ovl_init)
void ovlc_80108BB0();                                   // 0x80108BB0: ovl_c teardown (nm_ovlc_02: menu_ovl_free)
s32 ovlc_80108C54();                                    // 0x80108C54: ovl_c's per-frame tick; nonzero = done
s32 ovlc_801091F0();                                    // 0x801091F0: the game mode byte 0x800A9578 (s8)
// The item-kind drawers called by menu_item_draw_kind (dl = its local list pointer, item = the 136-byte record,
// param = the kind word's low byte where the callee reads a2).
void ovlc_8011C8C0(u32 *dl, u32 item, u32 tmpl_word4, u32 tex);              // 0x8011C8C0: plain textured item
void ovlc_8011DCC4(u32 *dl, u32 item, s32 arg2, s32 arg3);                   // 0x8011DCC4: kind 0x30
void ovlc_8011E624(u32 *dl, u32 item);                                       // 0x8011E624: kind 0x0C
void ovlc_8011E9C0(u32 *dl, u32 item);                                       // 0x8011E9C0: kind 0x81
void ovlc_8011ED80(u32 *dl, u32 item, u32 word98);                           // 0x8011ED80: kind 0x08
void ovlc_8011F304(u32 *dl, u32 item);                                       // 0x8011F304: kind 0x09
void ovlc_8011F60C(u32 *dl, u32 item, s32 param);                            // 0x8011F60C: kind 0x32
void ovlc_8011FA20(u32 *dl, u32 item);                                       // 0x8011FA20: kind 0x21
void ovlc_8011FADC(u32 *dl, u32 item);                                       // 0x8011FADC: kind 0x24 (reads dl only)
void ovlc_8011FD1C(u32 *dl, u32 item);                                       // 0x8011FD1C: kind 0x73
void ovlc_80120288(u32 *dl, u32 item);                                       // 0x80120288: kind 0x74
void ovlc_80120530(u32 *dl, u32 item);                                       // 0x80120530: kind 0x75
void ovlc_80120918(u32 *dl, u32 item);                                       // 0x80120918: kind 0x79
void ovlc_80120C00(u32 *dl, u32 item);                                       // 0x80120C00: kind 0x7B
void ovlc_80120D18(u32 *dl, u32 item);                                       // 0x80120D18: kind 0x83
void ovlc_80121080(u32 *dl, u32 item);                                       // 0x80121080: kind 0x31
void ovlc_801210C4(u32 *dl, u32 item);                                       // 0x801210C4: kind 0x33
void ovlc_801211D4(u32 *dl, u32 item);                                       // 0x801211D4: kind 0x34
void ovlc_801212D8(u32 *dl, u32 item);                                       // 0x801212D8: kind 0x7C
void ovlc_80121BA0(u32 *dl, u32 item);                                       // 0x80121BA0: kind 0x7D
void ovlc_80122410(u32 *dl, u32 item);                                       // 0x80122410: kind 0x64
void ovlc_80122ABC(u32 *dl, u32 item, u32 tmpl_word4, s32 text_key, s32 tflags, s32 word84);  // 0x80122ABC: text
void ovlc_80122E08(u32 *dl, u32 item, s32 param);                            // 0x80122E08: kind 0x06
void ovlc_801232A4(u32 *dl, u32 item, s32 param);                            // 0x801232A4: kind 0x87
void ovlc_80123588(u32 *dl, u32 item, s32 param);                            // 0x80123588: kind 0x85
void ovlc_8012412C(u32 *dl, u32 item, s32 param);                            // 0x8012412C: kind 0x86
void ovlc_80124690(u32 *dl, u32 item);                                       // 0x80124690: kind 0x62, empty (jr ra)
void ovlc_80124698(u32 *dl, u32 item, s32 param);                            // 0x80124698: kind 0x65
void ovlc_80124E50(u32 *dl, u32 item);                                       // 0x80124E50: kind 0x13
void ovlc_801252B0(u32 *dl, u32 item);                                       // 0x801252B0: kind 0x10
void ovlc_80125864(u32 *dl, u32 item);                                       // 0x80125864: kind 0x14
void ovlc_80125DF4(u32 *dl, u32 item);                                       // 0x80125DF4: kind 0x15
void ovlc_80126624(u32 *dl, u32 item);                                       // 0x80126624: kind 0x12
void ovlc_80126904(u32 *dl, u32 item);                                       // 0x80126904: kind 0x11
void ovlc_80127DCC(u32 *dl, u32 item);                                       // 0x80127DCC: kind 0x51
void ovlc_80128384(u32 *dl, u32 item);                                       // 0x80128384: kind 0x88
void ovlc_80128A3C(u32 *dl, u32 item, s32 param);                            // 0x80128A3C: kind 0x55
void ovlc_80128D2C(u32 *dl, u32 item, s32 param);                            // 0x80128D2C: kind 0x57
void ovlc_80129E08(u32 *dl, u32 item, s32 param);                            // 0x80129E08: kinds 0x58-0x5B
void ovlc_8012A648(u32 *dl, u32 item);                                       // 0x8012A648: kind 0x5C
void ovlc_8012AAF8(u32 *dl, u32 item);                                       // 0x8012AAF8: kind 0x07
void ovlc_8012AFB0(u32 *dl, u32 item);                                       // 0x8012AFB0: kind 0x6A
void ovlc_8012B4F0(u32 *dl, u32 item);                                       // 0x8012B4F0: kind 0x68
void ovlc_8012CD2C(u32 *dl, u32 item);                                       // 0x8012CD2C: kinds 0x69 / 0x6C
void ovlc_8012CED4(u32 *dl, u32 item);                                       // 0x8012CED4: kind 0x6D (reads dl only)
void ovlc_8012CEE0(u32 *dl, u32 item);                                       // 0x8012CEE0: kind 0x6B, empty (jr ra)
void ovlc_8012CEE8(u32 *dl);                                                 // 0x8012CEE8: kind 0x0B (reads dl only)

}  // namespace nm
