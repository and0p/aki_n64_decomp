// wt_hud_panels.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_hud_panels.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x80095B80: frees the HUD's memory, in this order:
// - node_free_buffers: the five nodes at 0x800EBEB0 (220 apart).
// - ptr_pair_free: the 11 pairs at 0x800EC300.
// - sprite_free (40-byte sprites): 3 + 3 (0x800EC518, 0x800EC590); 2 x (10 + 10) (0x800EC980, 0x800ECCA0, 400
//   apart); 2 + 2 (0x800ED190, 0x800ED1E0); 7 + 7 (0x800ED3F8, 0x800ED510); 7 + 7 (0x800ED7F0, 0x800ED908);
//   3 + 3 (0x800EDD98, 0x800EDE10: the banner's sprites).
// - ptr_pair_free: 21 pairs at 0x800EE200; sprite_free x 4 at 0x800EE2A8; pairs 0x800EE6F0, 0x800EEB08,
//   0x800EEB10; 5 at 0x800EEFC8; 8 at 0x800EF810.
// - For each of 4 slots: sprite_free at 0x800EE6F8, 0x800EF400, 0x800EEB18, 0x800EEBB8, 0x800EEFF0, 0x800EF850
//   (+ 40 slot); when the word 0x800EFC68[slot] is set, node_free_buffers on node 0x800EF8F8 + 220 slot and
//   text_release on that word.
// - Then texts_free.
// Revenge: hud_free_nodes (0x80094424). What differs:
// - Sprites are 40 bytes (Revenge 44) and freed by sprite_free.
// - The first loop frees five nodes as Revenge does, but there is no caption node, no heap blocks and no 19
//   caption pairs.
// - Other counts and tables throughout (7 + 7 twice, 3 + 3 banner sprites, 21 / 5 / 8 pairs).
// - Six sprites a slot, plus a per-slot name node and text released when set.
// - Ends with texts_free.
void hud_free_nodes() {
    for (u32 i = 0; i < 5; i++)
        node_free_buffers(A_HUD_CLOCK_NODES + 220 * i);
    for (u32 i = 0; i < 11; i++)
        ptr_pair_free(A_DIGIT_GLYPHS + 8 * i);
    for (u32 i = 0; i < 3; i++) {
        sprite_free(A_HUD_PIN_SPRITES + 40 * i);
        sprite_free(A_HUD_PIN_SHADOW_SPRITES + 40 * i);
    }
    for (u32 k = 0; k < 2; k++) {
        for (u32 i = 0; i < 10; i++) {
            sprite_free(A_CO_SPRITES + 400 * k + 40 * i);
            sprite_free(A_CO_SHADOW_SPRITES + 400 * k + 40 * i);
        }
    }
    for (u32 i = 0; i < 2; i++) {
        sprite_free(A_HUD_MSG_SPRITES + 40 * i);
        sprite_free(A_HUD_MSG_SHADOW_SPRITES + 40 * i);
    }
    for (u32 i = 0; i < 7; i++) {
        sprite_free(A_RESULT_MSG_SPRITES + 40 * i);
        sprite_free(A_RESULT_MSG_SHADOW_SPRITES + 40 * i);
    }
    for (u32 i = 0; i < 7; i++) {
        sprite_free(A_CLOCK_EVENT_SPRITES + 40 * i);
        sprite_free(A_CLOCK_EVENT_LAYER_SPRITES + 40 * i);
    }
    for (u32 i = 0; i < 3; i++) {
        sprite_free(A_INTRO_BANNER_SPRITES + 40 * i);
        sprite_free(A_INTRO_BANNER_SHADOW_SPRITES + 40 * i);
    }
    for (u32 i = 0; i < 21; i++)
        ptr_pair_free(A_HITS_LEFT_PAIRS + 8 * i);
    for (u32 i = 0; i < 4; i++)
        sprite_free(A_HITS_LEFT_SPRITES + 40 * i);
    ptr_pair_free(A_FRAME_PAIR);
    ptr_pair_free(A_BADGE_SPECIAL_PAIR);
    ptr_pair_free(A_BADGE_EMPTY_PAIR);
    for (u32 i = 0; i < 5; i++)
        ptr_pair_free(A_MARK_PAIRS + 8 * i);
    for (u32 i = 0; i < 8; i++)
        ptr_pair_free(A_HUD_PAIRS_EF810 + 8 * i);
    for (u32 i = 0; i < 4; i++) {
        sprite_free(A_FRAME_SPRITES + 40 * i);
        sprite_free(A_BAR_SPRITES + 40 * i);
        sprite_free(A_BADGE_SPECIAL_SPRITES + 40 * i);
        sprite_free(A_BADGE_EMPTY_SPRITES + 40 * i);
        sprite_free(A_MARK_SPRITES + 40 * i);
        sprite_free(A_HUD_SPRITES_EF850 + 40 * i);
        // u32[4] at 0x800EFC68: a loaded text per slot (text_release frees it).
        if (mem_u32(A_SLOT_TEXTS + 4 * i) != 0) {
            node_free_buffers(A_SLOT_TEXT_NODES + 220 * i);
            text_release(mem_u32(A_SLOT_TEXTS + 4 * i));
        }
    }
    texts_free();
}

}  // namespace wt
