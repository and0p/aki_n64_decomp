// Declarations for nm_ovlc_11.cpp: ovl_c (the menus) 0x8011290C-0x80113A30: cached menu strings (the pool buffers of
// text_buf_get keyed by value and a kind number: team names, "N(M)" counts, ordinals, title lineages, profile lines,
// championship names, the time-limit tag), a right-aligned number formatter, the 6-line menu text pages and year grid
// at 0x80156770, and the three menu backdrop nodes. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void ovlc_empty_8011290C();                                             // 0x8011290C (IDA nullsub_15)
u32 team_name_format(u32 out, u32 name_a, u32 name_b);                  // 0x80112920
u32 team_name_text(u32 name_a, u32 name_b);                             // 0x8011298C
u32 with_name_format(u32 out, u32 name);                                // 0x80112A0C
u32 with_name_text(u32 name);                                           // 0x80112A4C
u32 and_name_format(u32 out, u32 name);                                 // 0x80112ABC
u32 and_name_text(u32 name);                                            // 0x80112AFC
u32 count_pair_format(u32 out, u32 v);                                  // 0x80112B60
u32 count_pair_text(u32 v);                                             // 0x80112BD0
u32 text_index_string(s32 n);                                           // 0x80112C34
u32 profile_line_format(u32 out, u32 rec, s32 with_first);              // 0x80112C6C
u32 profile_line_text(u32 rec, s32 with_first);                         // 0x80112DD8
u32 title_lineage_format(u32 out, s32 n);                               // 0x80112EB4
u32 title_lineage_text(s32 n);                                          // 0x80112F1C
u32 letter_number_format(u32 out, s32 v);                               // 0x80112FA0
u32 letter_number_text(s32 v);                                          // 0x80112FF4
u32 entry_order_format(u32 out, u32 v);                                 // 0x80113064
u32 entry_order_text(u32 v);                                            // 0x801130B8
u32 ordinal_format(u32 out, u32 v);                                     // 0x80113124
u32 ordinal_text(u32 v);                                                // 0x801131CC
u32 match_kind_title_format(u32 out, u32 v);                            // 0x80113238
u32 match_kind_string(u32 v);                                           // 0x80113314
u32 time_limit_tag_format(u32 out);                                     // 0x80113394
u32 time_limit_tag_text();                                              // 0x801133F4
u32 wrestler_code_name_copy(u32 out, u32 code);                         // 0x8011345C
u32 two_char_text(u32 p);                                               // 0x801134C8
s32 text_string_width(u32 str);                                         // 0x80113540
u32 ovlc_80155660_get();                                                // 0x80113568
s32 ovlc_zero_80113574();                                               // 0x80113574
s32 ovlc_zero_8011357C();                                               // 0x8011357C
u32 menu_lines_buf();                                                   // 0x80113584
u32 number_right_align(u32 out, s32 value, s32 sign, s32 count, s32 width); // 0x80113590
u32 year_grid_build(u32 unused, s32 n);                                 // 0x80113644
u32 menu_lines_build(s32 page, s32 n);                                  // 0x80113700
u32 menu_lines_for(u32 c, s32 n);                                       // 0x80113814
u32 menu_backdrop_nodes_create(u32 parent, u32 next);                   // 0x8011388C

// Not decompiled yet (main segment or another file): none. Every callee is decompiled: str_copy / string_get
// (nm_strings), text_buf_get / text_put_gap / text_measure (nm_main_text), number_format / text_extent
// (nm_main_text_objects), text_id_string / text_id_copy (nm_ovla_04), res_acquire (nm_ovla_05), node_init /
// node_attach_display / draw_list_add_unique (nm_main_boot).

} // namespace nm
