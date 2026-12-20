// rv_unsorted.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_unsorted.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// No N64 address of its own: the original inlines this twice (match_hud_init: the five-node loop at 0x80092368
// and the single node 0x800E77C0). Sets up a HUD glyph node:
// node_init (kind 5 at the origin), hud_image_build with no image at (0, 0), node_tree_update (No Mercy's
// node_tree_update), then hides it (display record flag 0x80) at depth -3000 (0xC53B8000; the asm note's -2992 is
// a misreading).
static void hud_init_glyph_node(u32 node) {
    node_init(node, 5, 0.0f, 0.0f, 0.0f);
    hud_image_build(node, 0, 0.0f, 0.0f);
    node_tree_update(node);
    u32 rec = mem_u32(node + 20);
    mem_w32(rec, mem_u32(rec) | 0x80);
    mem_wf32(mem_u32(node + 20) + 36, -3000.0f);
}

// No N64 address of its own: the original inlines this five times (match_hud_init), as No Mercy's hud_init does
// node_set_xy. Binds a HUD sprite to an (image, palette) pointer pair: copies the pair into the sprite's +24 /
// +28, texture_load_bind(sprite, 0, 0), then clears +24 / +28 again.
static void hud_init_bind_pair(u32 sprite, u32 pair) {
    mem_w32(sprite + 24, mem_u32(pair));
    mem_w32(sprite + 28, mem_u32(pair + 4));
    texture_load_bind(sprite, 0, 0);
    mem_w32(sprite + 24, 0);
    mem_w32(sprite + 28, 0);
}

// N64 0x800922C0: builds the match HUD (Revenge's equivalent of No Mercy's hud_init, the inverse of
// hud_free_nodes): resets the HUD counters, loads the HUD textures and palettes, allocates the sprites and builds
// the render nodes, then lays the panels out (hud_layout).
// The original inlines hud_node_build (0x800905A4) at 20 sites and hud_sprite_set_texture (0x800906D8) at 13
// sites (the sprite's hud_sprite_alloc sometimes sits between, after the words are written), with the same
// constants (matrix, depth -5000, +32 = 100; render mode 0x00504240, combiner 0xFC121824 / 0xFF33FFFF);
// the decomp calls them.
// - Panel count 0x800EB0AA from the u16 table 0x800E2D84 by match kind (0x8007E8D0); A_RESULT_SHOWN, 0x800F9AFA,
//   the pin count and the count-out count cleared, 0x800F9A9C = 1.
// - The five clock glyph nodes (0x800E7950, 220 apart) and the 11 digit glyph pairs (0x800E7DA0: files 552-562,
//   palette 551).
// - The count display option 0x800F9AA2 = 1 with fewer than 3 panels and byte 0x8007EF2E clear, else 0; the count
//   display bytes / halves cleared, 0x800F9AA0 = 111.
// - The glyph node at 0x800E77C0; 0x800E7942 = 128; the heap block 0x800E77D0 freed and cleared; three 2560-byte
//   blocks at 0x800E789C; 0x800E7940 = 0; 19 pairs at 0x800E78A8 (files 677 + 2k, palettes 676 + 2k), each
//   palette greyed when A_TLUT_GREYSCALE is 1.
// - Pin count digits (0x800E7FB8: files 568-570 / 567) and shadows (0x800E8040: 564-566 / 563); nodes 0x800E7ED8 /
//   0x800E7DF8.
// - Count-out digits, twice (440 apart): 0x800E8438 (581-590 / 567) and shadows 0x800E87A8 (571-580 / 563); nodes
//   0x800E8280 / 0x800E80C8 (+220); the count-out count and step = -1.
// - Message sprites 0x800E8CE8 / 0x800E8D40 (table 0x800E2BEC, channel 2); nodes 0x800E8C08 / 0x800E8B28;
//   0x800E8D98 = 0, 0x800E8D9A = -1.
// - Seven pairs 0x800E8F60 / 0x800E9098 from the s16 tables 0x800E2B54 / 0x800E2B44 (match type high half 0x400)
//   or 0x800E2B34 / 0x800E2B24; nodes 0x800E8E80 / 0x800E8DA0; the result message delay 0, kind -1.
// - Pop-up sprites 0x800E9398 / 0x800E93F0 (table 0x800E2B74, skipped when negative); nodes 0x800E92B8 /
//   0x800E91D8; 0x800E9448 = -1.
// - Banner sprites 0x800E97C0 / 0x800E9818 (table 0x800E2BF0); nodes 0x800E9608, 0x800E96E4, 0x800E9450,
//   0x800E952C; the banner counter 0x800E9870 = -1.
// - 20 pairs 0x800E9BE8 (files 591-610 / 611); per slot the hits-left sprite 0x800E9C88 + 44i, node 0x800E9878 +
//   220i, byte 0x800E9D38[i] = -1.
// - Panel pairs 0x800EA0E0[4] cleared; templates 0x800EA100 / 0x800EA108 (638 / 639, 628); 20 palettes 0x800EA110
//   (file 0, palettes from the s16 table 0x800E2C14); 0x800EA5D8 (641 / 640), 0x800EA5E0 (643 / 642); two pairs
//   0x800EA748 from the u16 table 0x800E2C08 (file v + 1, palette v).
// - Sprite 0x800EAC58 bound to 0x800EA750 on node 0x800EAB78, drawn once at (64, 24), scale 2 x 1, white.
// - Per slot i: sprite 0x800EA1B0 + 44i, its pair 0x800EA0E0 + 8i loaded (files 638 / 629 unless the slot's
//   0x8007E8B0[i] > 0, then 632 + a byte from 0x800E2C3C / 0x800E2C44 at A_SLOT_PAD_IN[i], palette by match
//   type); nodes 0x800E9D70, 0x800EAC88, A_BADGE_NODES, 0x800EA758 (+220i); sprites 0x800EAFF8, 0x800EA5E8 (bound
//   to 0x800EA5D8), 0x800EA698 (bound to 0x800EA5E0), 0x800EAAC8 (bound to 0x800EA748 when 0x8007E8B0[i] > 0).
// - hud_layout.
void match_hud_init() {
    // u16 table 0x800E2D84 by match kind 0x8007E8D0 (s32; No Mercy A_MATCH_KIND): the number of HUD panels.
    u16 panels = mem_u16(0x800E2D84 + (mem_u32(A_MATCH_KIND) << 1));
    mem_w16(A_RESULT_SHOWN, 0);
    mem_w16(A_PANELS_ON, 0);  // s16: the panels may be drawn (set when the banner ends)
    mem_w16(A_HUD_PIN_COUNT, 0);
    mem_w16(A_CO_COUNT, 0);
    mem_w16(A_PLAY_LOCK, 1);  // s16: no pausing while set (cleared when the banner ends)
    mem_w16(A_HUD_PANEL_COUNT, panels);

    // The clock glyph nodes.
    for (u32 i = 0; i < 5; i++)
        hud_init_glyph_node(A_HUD_CLOCK_NODES + 220 * i);
    // The digit glyph pairs: files 552-562, palette 551.
    for (u32 i = 0; i < 11; i++)
        tex_pair_load(A_DIGIT_GLYPHS + 8 * i, (s16)(552 + i), 551);

    // The count display option (0x800F9AA2, s16): on with fewer than 3 panels and byte 0x8007EF2E clear.
    if (mem_u16(A_HUD_PANEL_COUNT) < 3 && mem_u8(A_OPT_CAPTIONS_OFF) == 0)
        mem_w16(A_HUD_CAPTIONS_ON, 1);
    else
        mem_w16(A_HUD_CAPTIONS_ON, 0);
    mem_w8(A_HUD_CAPTION_TIMER, 0);
    mem_w8(A_HUD_CAPTION_STEP, 0);
    mem_w16(A_HUD_CAPTION_SLIDE, 0);
    mem_w16(A_HUD_CAPTION_Y, 111);
    mem_w8(A_HUD_CAPTION_KIND, hud_caption::None);  // the count display's kind
    mem_w8(A_HUD_CAPTION_GLYPH, 0);

    hud_init_glyph_node(A_HUD_CAPTION_NODE);
    u32 old_block = mem_u32(A_HUD_CAPTION_NODE_DL);  // ? word inside the node at 0x800E77C0, freed as a heap block
    mem_w16(A_HUD_CAPTION_FLAGS, hud_caption_flags::Parked);
    heap_free(old_block);
    mem_w32(A_HUD_CAPTION_NODE_DL, 0);
    for (u32 i = 0; i < 3; i++)
        mem_w32(A_HUD_CAPTION_BUFS + 4 * i, heap_alloc(2560));
    mem_w16(A_HUD_CAPTION_BUF_INDEX, 0);
    // 19 pairs: files 677 + 2k, palettes 676 + 2k; the palette greyed when palettes load grey.
    for (u32 i = 0; i < 19; i++) {
        tex_pair_load(A_HUD_CAPTION_GLYPHS + 8 * i, (s16)(677 + 2 * i), (s16)(676 + 2 * i));
        if (mem_u16(A_TLUT_GREYSCALE) == 1)
            tlut_greyscale(mem_u32(0x800E78AC + 8 * i), 16);
    }

    // Pin count digits 1-3 and their shadows.
    for (u32 i = 0; i < 3; i++) {
        u32 sprite = A_HUD_PIN_SPRITES + 44 * i;
        hud_sprite_alloc(sprite, 2);
        hud_sprite_set_texture(sprite, (s16)(568 + i), 567, 0);
        u32 shadow = A_HUD_PIN_SHADOW_SPRITES + 44 * i;
        hud_sprite_alloc(shadow, 2);
        hud_sprite_set_texture(shadow, (s16)(564 + i), 563, 0);
    }
    hud_node_build(A_HUD_PIN_SHADOW_NODE);
    hud_node_build(A_HUD_PIN_NODE);

    // Count-out digits 0-9, twice (tens and ones, 440 bytes apart), and their shadows.
    for (u32 place = 0; place < 2; place++) {
        for (u32 j = 0; j < 10; j++) {
            u32 sprite = A_CO_SPRITES + 440 * place + 44 * j;
            hud_sprite_alloc(sprite, 2);
            hud_sprite_set_texture(sprite, (s16)(581 + j), 567, 0);
            u32 shadow = A_CO_SHADOW_SPRITES + 440 * place + 44 * j;
            hud_sprite_alloc(shadow, 2);
            hud_sprite_set_texture(shadow, (s16)(571 + j), 563, 0);
        }
        hud_node_build(A_CO_SHADOW_NODES + 220 * place);
        hud_node_build(A_CO_NODES + 220 * place);
    }
    mem_w16(A_CO_COUNT, 0xFFFF);
    mem_w16(A_CO_STEP, 0xFFFF);

    // Message sprites from the u16 table 0x800E2BEC (file v + 1 / palette 550, shadow file v / palette 549).
    for (u32 i = 0; i < 2; i++) {
        u32 sprite = A_HUD_MSG_SPRITES + 44 * i;
        hud_sprite_alloc(sprite, 2);
        u32 shadow = A_HUD_MSG_SHADOW_SPRITES + 44 * i;
        hud_sprite_alloc(shadow, 2);
        hud_sprite_set_texture(sprite, (s16)(mem_u16(0x800E2BEC + 2 * i) + 1), 550, 2);
        hud_sprite_set_texture(shadow, mem_s16(0x800E2BEC + 2 * i), 549, 2);
    }
    hud_node_build(A_HUD_MSG_SHADOW_NODE);
    hud_node_build(A_HUD_MSG_NODE);
    mem_w16(A_HUD_MSG_KIND, 0);       // the message kind
    mem_w16(A_HUD_MSG_STEP, 0xFFFF);  // the message step

    // Seven sprite pairs; the tables depend on the match type's high-half bit 0x400 (lhu of g_match_type).
    for (u32 i = 0; i < 7; i++) {
        u32 sprite = A_RESULT_MSG_SPRITES + 44 * i;
        hud_sprite_alloc(sprite, 2);
        u32 shadow = A_RESULT_MSG_SHADOW_SPRITES + 44 * i;
        hud_sprite_alloc(shadow, 2);
        if ((u16)(g_match_type >> 16) & (match_type::Elimination >> 16)) {
            hud_sprite_set_texture(sprite, mem_s16(0x800E2B54 + 2 * i), 567, 0);
            hud_sprite_set_texture(shadow, mem_s16(0x800E2B44 + 2 * i), 563, 0);
        } else {
            hud_sprite_set_texture(sprite, mem_s16(0x800E2B34 + 2 * i), 567, 0);
            hud_sprite_set_texture(shadow, mem_s16(0x800E2B24 + 2 * i), 563, 0);
        }
    }
    hud_node_build(A_RESULT_MSG_SHADOW_NODE);
    hud_node_build(A_RESULT_MSG_NODE);
    mem_w16(A_RESULT_MSG_DELAY, 0);
    mem_w16(A_RESULT_MSG_KIND, result_msg::None);

    // Pop-up sprites from the s16 table 0x800E2B74; a negative entry leaves the pair without a texture.
    for (u32 i = 0; i < 2; i++) {
        u32 sprite = A_CLOCK_EVENT_SPRITES + 44 * i;
        hud_sprite_alloc(sprite, 2);
        u32 shadow = A_CLOCK_EVENT_LAYER_SPRITES + 44 * i;
        hud_sprite_alloc(shadow, 2);
        s16 file = mem_s16(0x800E2B74 + 2 * i);
        if (file >= 0) {
            hud_sprite_set_texture(sprite, (s16)(file + 1), 567, 0);
            hud_sprite_set_texture(shadow, mem_s16(0x800E2B74 + 2 * i), 563, 0);
        }
    }
    hud_node_build(A_CLOCK_EVENT_LAYER_NODE);
    hud_node_build(A_CLOCK_EVENT_NODE);
    mem_w16(A_CLOCK_EVENT, 0xFFFF);  // the second pop-up: none

    // The banner's sprites from the u16 table 0x800E2BF0.
    for (u32 i = 0; i < 2; i++) {
        u32 sprite = A_INTRO_BANNER_SPRITES + 44 * i;
        hud_sprite_alloc(sprite, 2);
        hud_sprite_set_texture(sprite, (s16)(mem_u16(0x800E2BF0 + 2 * i) + 1), 567, 0);
        u32 shadow = A_INTRO_BANNER_SHADOW_SPRITES + 44 * i;
        hud_sprite_alloc(shadow, 2);
        hud_sprite_set_texture(shadow, mem_s16(0x800E2BF0 + 2 * i), 563, 0);
    }
    hud_node_build(A_INTRO_BANNER_SHADOW_NODES);
    hud_node_build(A_INTRO_BANNER_SHADOW_NODES + 220);
    hud_node_build(A_INTRO_BANNER_NODES);
    hud_node_build(A_INTRO_BANNER_NODES + 220);
    mem_w16(A_INTRO_BANNER_STEP, 0xFFFF);  // the banner's frame counter: none

    // 20 pairs: files 591-610, palette 611 (the hits-left digits).
    for (u32 i = 0; i < 20; i++)
        tex_pair_load(A_HITS_LEFT_PAIRS + 8 * i, (s16)(591 + i), 611);
    // Per slot: the hits-left sprite and node; the count shown = -1.
    for (u32 i = 0; i < 4; i++) {
        hud_sprite_alloc(A_HITS_LEFT_SPRITES + 44 * i, 1);
        hud_node_build(A_HITS_LEFT_NODES + 220 * i);
        mem_w8(A_HITS_LEFT_SHOWN + i, 0xFF);
    }

    // The four panel pairs cleared, then the shared textures.
    for (u32 k = 0; k < 32; k += 8) {
        mem_w32(A_PANEL_PAIRS + k, 0);
        mem_w32(A_PANEL_PAIRS_PALETTE + k, 0);
    }
    tex_pair_load(A_PANEL_TEMPLATES, 638, 628);
    tex_pair_load(0x800EA108, 639, 628);
    // 20 palettes (no image), palettes from the s16 table 0x800E2C14.
    for (u32 i = 0; i < 20; i++) {
        mem_w32(A_PALETTES + 8 * i, 0);
        tex_pair_load(A_PALETTES + 8 * i, 0, mem_s16(0x800E2C14 + 2 * i));
    }
    tex_pair_load(A_BADGE_SPECIAL_PAIR, 641, 640);
    tex_pair_load(A_BADGE_EMPTY_PAIR, 643, 642);
    // Two pairs from the u16 table 0x800E2C08: file v + 1, palette v.
    for (u32 i = 0; i < 2; i++) {
        u16 palette = mem_u16(0x800E2C08 + 2 * i);
        tex_pair_load(A_HUD_ICON_PAIRS + 8 * i, (s16)(palette + 1), (s16)palette);
    }

    // One sprite bound to the second of those pairs, drawn once at (64, 24), scale 2 x 1, white.
    hud_sprite_alloc(A_BLINK_SPRITE, 1);
    hud_node_build(0x800EAB78);
    hud_init_bind_pair(A_BLINK_SPRITE, 0x800EA750);
    hud_text(0x800EAB78, A_BLINK_SPRITE, 64, 24, 0.0f, 0.0f, 2.0f, 1.0f, 255, 255, 255, 255);

    for (u32 i = 0; i < 4; i++) {
        hud_sprite_alloc(A_FRAME_SPRITES + 44 * i, 1);
        // The slot's panel pair: files 638 / 629 for an empty slot (0x8007E8B0[i], s32; No Mercy A_SLOT_ROSTER_IN),
        // else 632 + a byte from 0x800E2C3C / 0x800E2C44 indexed by the slot's controller (A_SLOT_PAD_IN[i]).
        u32 pair = A_PANEL_PAIRS + 8 * i;
        s16 file, palette;
        if (mem_s32(A_SLOT_ROSTER_IN + 4 * i) > 0) {
            u16 type_high = (u16)(g_match_type >> 16);  // lhu: the high half of the match type
            if (type_high & (match_type::Singles >> 16)) {
                if (i == 0) {
                    file = (s16)((s8)mem_u8(mem_u32(A_SLOT_PAD_IN) + 0x800E2C3C) + 632);
                    palette = 612;
                } else {
                    file = (s16)((s8)mem_u8(mem_u32(A_SLOT_PAD_IN + 4 * i) + 0x800E2C44) + 632);
                    palette = 616;
                }
            } else if (type_high & (match_type::Elimination >> 16)) {
                u32 pad = mem_u32(A_SLOT_PAD_IN + 4 * i);
                if (i < 2)
                    file = (s16)((s8)mem_u8(pad + 0x800E2C3C) + 632);
                else
                    file = (s16)((s8)mem_u8(pad + 0x800E2C44) + 632);
                palette = mem_s16(0x800E2C14 + (pad << 2));
            } else if (i < 2) {
                file = (s16)((s8)mem_u8(mem_u32(A_SLOT_PAD_IN + 4 * i) + 0x800E2C3C) + 632);
                palette = 613;
            } else {
                file = (s16)((s8)mem_u8(mem_u32(A_SLOT_PAD_IN + 4 * i) + 0x800E2C44) + 632);
                palette = 617;
            }
        } else {
            file = 638;
            palette = 629;
        }
        tex_pair_load(pair, file, palette);
        hud_init_bind_pair(A_FRAME_SPRITES + 44 * i, pair);
        hud_node_build(A_FRAME_NODES + 220 * i);
        hud_sprite_alloc(A_BAR_SPRITES + 44 * i, 1);
        hud_node_build(A_BAR_NODES + 220 * i);
        hud_node_build(A_BADGE_NODES + 220 * i);
        hud_sprite_alloc(A_BADGE_SPECIAL_SPRITES + 44 * i, 0);
        hud_init_bind_pair(A_BADGE_SPECIAL_SPRITES + 44 * i, A_BADGE_SPECIAL_PAIR);
        hud_sprite_alloc(A_BADGE_EMPTY_SPRITES + 44 * i, 0);
        hud_init_bind_pair(A_BADGE_EMPTY_SPRITES + 44 * i, A_BADGE_EMPTY_PAIR);
        hud_sprite_alloc(A_MARK_SPRITES + 44 * i, 1);
        hud_node_build(A_MARK_NODES + 220 * i);
        if (mem_s32(A_SLOT_ROSTER_IN + 4 * i) > 0)
            hud_init_bind_pair(A_MARK_SPRITES + 44 * i, A_HUD_ICON_PAIRS);
    }
    hud_layout();
}

// N64 0x80096E2C: does nothing (jr ra). opponent_switch_nearest calls it with the wrestler's slot in a0 after
// switching targets; the argument is not read.
void nullsub_3(s32 slot) {
    (void)slot;
}

// N64 0x80096FE8: per-frame update of two HUD items: the count display (node 0x800E77C0, the
// hud_count_show_n / hud_count_update sequence) and the message banner (node 0x800E8B28 with its second
// node 0x800E8C08, started by hud_message_show).
// - Count display, skipped when 0x800E7942 has 0x80 and its slide 0x800F99B8 is at or below 0:
//   - The entry timer (s8 0x800F99B5) counts down; when it reaches 0 the next entry (0x800F9A9E + 1, back to 0 at a
//     -1 terminator) of the kind's s16 list (0x800E2CF4 by kind 0x800F99B4) is loaded: an entry 0 ends the
//     display (hud_count_reset); otherwise its image (entry + 92) / 2 into 0x800F9AF8, its duration from the
//     kind's byte list (0x800E2D58) and y 80 (image under 5) or 111 into 0x800F9AA0.
//   - The node is hidden (display word bit 0x80) while match_hud_hidden says so, else shown.
//   - With a kind showing, the slide (0x800F99B8) closes half the gap to 128 each frame (128 when within 2);
//     with none, it drops by 20, and under 20 it is cleared, 0x800E7942 set to 128 and the node hidden.
//   - The node's +0x10 word takes frame 0x800E7940 of the three-entry table 0x800E789C (the frame steps 0-2),
//     and hud_image_build places image 0x800E78A8 + 8 x image at (480 - slide, y).
// - Banner, while its step 0x800E8D9A is not negative: both nodes shown, then by step: slides in from
//   x 540 - 25 step (steps 0-11), holds at 240 (12-14), fades the second node (15-23, alpha ~(30 (step - 15))),
//   switches the second node to (0, 87, 255) alpha 0 (24-41), fades the first (42-62, alpha ~(12 (step - 42))),
//   and hides both from 63. Sprites by kind 0x800E8D98 (0x800E8CE8 / 0x800E8D40, 44 apart), y 130, anchors
//   (0.5, -0.2), scales (2.0, 1.5).
// - Then both nodes are hidden while match_hud_hidden says so; otherwise the step ends (-1) once the first
//   node is hidden, or advances.
void hud_count_message_tick() {
    if (!(mem_u16(A_HUD_CAPTION_FLAGS) & hud_caption_flags::Parked) || mem_s16(A_HUD_CAPTION_SLIDE) > 0) {
        // The count display's entry timer (s8 0x800F99B5).
        s32 timer = mem_s8(A_HUD_CAPTION_TIMER);
        if (timer > 0) {
            mem_w8(A_HUD_CAPTION_TIMER, (u8)(timer - 1));
            if ((u8)(timer - 1) == 0) {
                s32 kind = mem_s8(A_HUD_CAPTION_KIND);  // the count display's kind
                u32 list = A_HUD_CAPTION_SEQS + 4u * (u32)kind;  // u32 per kind: its s16 entries
                u8 next_index = (u8)(mem_u8(A_HUD_CAPTION_STEP) + 1);  // the entry index
                s16 next_value = mem_s16(mem_u32(list) + 2u * (u32)(s32)(s8)next_index);
                mem_w8(A_HUD_CAPTION_STEP, next_index);
                if (next_value == -1)
                    mem_w8(A_HUD_CAPTION_STEP, 0);
                s32 entry_index = mem_s8(A_HUD_CAPTION_STEP);
                s16 entry_value = mem_s16(mem_u32(list) + 2u * (u32)entry_index);
                if (entry_value != 0) {
                    s32 image = (s8)(entry_value + 92) / 2;  // signed, truncating
                    u32 durations = mem_u32(A_HUD_CAPTION_FRAMES + 4u * (u32)kind);  // u32 per kind: its duration bytes
                    mem_w8(A_HUD_CAPTION_GLYPH, (u8)image);
                    mem_w8(A_HUD_CAPTION_TIMER, mem_u8(durations + (u32)entry_index));
                    if (image < 5)
                        mem_w16(A_HUD_CAPTION_Y, 80);  // y
                    else
                        mem_w16(A_HUD_CAPTION_Y, 111);
                } else {
                    hud_count_reset();
                }
            }
        }
        if ((u8)match_hud_hidden() != 0) {
            u32 display = mem_u32(0x800E77D4);  // node 0x800E77C0 +0x14: its display word
            mem_w32(display, mem_u32(display) | 0x80);
        } else {
            u32 display = mem_u32(0x800E77D4);
            mem_w32(display, mem_u32(display) & 0xFFFFFF7Fu);
        }
        if (mem_s8(A_HUD_CAPTION_KIND) != hud_caption::None) {
            s32 slide = mem_s16(A_HUD_CAPTION_SLIDE);
            s32 gap = 128 - slide;
            if (gap < 2)
                mem_w16(A_HUD_CAPTION_SLIDE, 128);
            else
                mem_w16(A_HUD_CAPTION_SLIDE, (u16)(slide + gap / 2));
        } else {
            s32 slide = mem_s16(A_HUD_CAPTION_SLIDE);
            if (slide >= 20) {
                mem_w16(A_HUD_CAPTION_SLIDE, (u16)(slide - 20));
            } else {
                u32 display = mem_u32(0x800E77D4);
                u32 display_flags = mem_u32(display);
                mem_w16(A_HUD_CAPTION_SLIDE, 0);
                mem_w16(A_HUD_CAPTION_FLAGS, hud_caption_flags::Parked);
                mem_w32(display, display_flags | 0x80);
            }
        }
        s32 image = mem_s8(A_HUD_CAPTION_GLYPH);
        u16 frame = mem_u16(A_HUD_CAPTION_BUF_INDEX);  // 0-2
        s32 y = mem_s16(A_HUD_CAPTION_Y);
        u16 frame_next = (u16)(frame + 1);
        u32 frame_dl = mem_u32(A_HUD_CAPTION_BUFS + 4u * (u32)(s32)(s16)frame);  // u32[3]
        f32 x = (f32)(480 - (s32)mem_s16(A_HUD_CAPTION_SLIDE));
        mem_w16(A_HUD_CAPTION_BUF_INDEX, frame_next);
        mem_w32(A_HUD_CAPTION_NODE_DL, frame_dl);  // node 0x800E77C0 +0x10
        mem_w16(A_HUD_CAPTION_BUF_INDEX, (u16)((s16)frame_next % 3));
        hud_image_build(A_HUD_CAPTION_NODE, A_HUD_CAPTION_GLYPHS + 8u * (u32)image, x, (f32)y);
    }
    s16 step = mem_s16(A_HUD_MSG_STEP);  // the banner's step
    if (step < 0)
        return;
    {
        u32 display = mem_u32(A_HUD_MSG_NODE_DISP);  // node 0x800E8B28 +0x14
        mem_w32(display, mem_u32(display) & 0xFFFFFF7Fu);
        display = mem_u32(0x800E8C1C);  // node 0x800E8C08 +0x14
        mem_w32(display, mem_u32(display) & 0xFFFFFF7Fu);
    }
    // f32 constants: 0.5 (0x3F000000), -0.2 (0xBE4CCCCD), 2.0, 1.5.
    if (step < 12) {
        s32 kind = mem_s16(A_HUD_MSG_KIND);
        hud_text(A_HUD_MSG_NODE, A_HUD_MSG_SPRITES + 44u * (u32)kind, (s16)(540 - 25 * step), 130, 0.5f, -0.2f, 2.0f, 1.5f,
                 255, 255, 255, 255);
        kind = mem_s16(A_HUD_MSG_KIND);
        s32 step_now = mem_s16(A_HUD_MSG_STEP);
        hud_text(A_HUD_MSG_SHADOW_NODE, A_HUD_MSG_SHADOW_SPRITES + 44u * (u32)kind, (s16)(540 - 25 * step_now), 130, 0.5f, -0.2f, 2.0f,
                 1.5f, 255, 255, 255, 255);
    } else if (step < 15) {
        hud_text(A_HUD_MSG_NODE, A_HUD_MSG_SPRITES + 44u * (u32)(s32)mem_s16(A_HUD_MSG_KIND), 240, 130, 0.5f, -0.2f, 2.0f, 1.5f,
                 255, 255, 255, 255);
        hud_text(A_HUD_MSG_SHADOW_NODE, A_HUD_MSG_SHADOW_SPRITES + 44u * (u32)(s32)mem_s16(A_HUD_MSG_KIND), 240, 130, 0.5f, -0.2f, 2.0f, 1.5f,
                 255, 255, 255, 255);
    } else if (step < 24) {
        hud_text(A_HUD_MSG_NODE, A_HUD_MSG_SPRITES + 44u * (u32)(s32)mem_s16(A_HUD_MSG_KIND), 240, 130, 0.5f, -0.2f, 2.0f, 1.5f,
                 255, 255, 255, 255);
        s32 kind = mem_s16(A_HUD_MSG_KIND);
        s32 step_now = mem_s16(A_HUD_MSG_STEP);
        u8 alpha = (u8)~((step_now - 15) * 30);
        hud_text(A_HUD_MSG_SHADOW_NODE, A_HUD_MSG_SHADOW_SPRITES + 44u * (u32)kind, 240, 130, 0.5f, -0.2f, 2.0f, 1.5f, 255, 255, 255, alpha);
    } else if (step < 42) {
        hud_text(A_HUD_MSG_NODE, A_HUD_MSG_SPRITES + 44u * (u32)(s32)mem_s16(A_HUD_MSG_KIND), 240, 130, 0.5f, -0.2f, 2.0f, 1.5f,
                 255, 255, 255, 255);
        hud_text(A_HUD_MSG_SHADOW_NODE, A_HUD_MSG_SHADOW_SPRITES + 44u * (u32)(s32)mem_s16(A_HUD_MSG_KIND), 240, 130, 0.5f, -0.2f, 2.0f, 1.5f,
                 0, 87, 255, 0);
    } else if (step < 63) {
        u8 alpha = (u8)~((step - 42) * 12);
        hud_text(A_HUD_MSG_NODE, A_HUD_MSG_SPRITES + 44u * (u32)(s32)mem_s16(A_HUD_MSG_KIND), 240, 130, 0.5f, -0.2f, 2.0f, 1.5f,
                 255, 255, 255, alpha);
        hud_text(A_HUD_MSG_SHADOW_NODE, A_HUD_MSG_SHADOW_SPRITES + 44u * (u32)(s32)mem_s16(A_HUD_MSG_KIND), 240, 130, 0.5f, -0.2f, 2.0f, 1.5f,
                 0, 87, 255, 0);
    } else {
        u32 display = mem_u32(A_HUD_MSG_NODE_DISP);
        mem_w32(display, mem_u32(display) | 0x80);
        display = mem_u32(0x800E8C1C);
        mem_w32(display, mem_u32(display) | 0x80);
    }
    if ((u8)match_hud_hidden() != 0) {
        u32 display = mem_u32(A_HUD_MSG_NODE_DISP);
        mem_w32(display, mem_u32(display) | 0x80);
        display = mem_u32(0x800E8C1C);
        mem_w32(display, mem_u32(display) | 0x80);
    } else {
        u16 step_next;
        if (mem_u32(mem_u32(A_HUD_MSG_NODE_DISP)) & 0x80)
            step_next = 0xFFFF;  // -1: the banner is over
        else
            step_next = (u16)(mem_u16(A_HUD_MSG_STEP) + 1);
        mem_w16(A_HUD_MSG_STEP, step_next);
    }
}

// N64 0x80097E34: sets the name banner to wrestler `slot`'s name in attire `attire`.
// - The same slot as the one up (s16 0x800EB1A8) again: the age is set to 1 (when the slot word is not negative).
// - A different slot: 0x800EB19C = -1 and the age (A_BANNER_AGE) 0; then
//   - when a text is still made (0x800EB1A4) it is released and the slot word set to 4, so the name is made on a
//     later call;
//   - otherwise the slot is kept and the text made: text_create(attire_get(roster_name_id(slot), attire), 0x8008).
void banner_text_set(s16 slot, s16 attire) {
    s16 shown = mem_s16(A_BANNER_NAME);  // the slot whose name is up
    if (shown == slot) {
        if (shown >= 0)
            mem_w16(A_BANNER_AGE, 1);
        return;
    }
    u32 text = mem_u32(A_BANNER_TEXT);  // the banner's text object
    mem_w16(A_BANNER_REC, 0xFFFF);
    mem_w16(A_BANNER_AGE, 0);
    if (text != 0) {
        mem_w16(A_BANNER_NAME, banner_name::Released);
        text_release(text);
        mem_w32(A_BANNER_TEXT, 0);
    } else {
        mem_w16(A_BANNER_NAME, (u16)slot);
        s16 roster = roster_name_id(slot);
        u32 name = attire_get((s16)roster, attire);
        mem_w32(A_BANNER_TEXT, text_create(name, 0x8008));
    }
}

// N64 0x80098D54: appends the pause menu's sprites at *dl (mode 1 only; any other mode appends nothing). Each
// sprite is dl_sprite with a file of A_PAUSE_FILES and its palette file, at the place from the u16 tables
// 0x800E2EAC (x) and 0x800E2EF4 (y), entry j.
// - List start: render mode 0x0F0A7008, combine 0xFCFFFFFF / 0xFFFCF279, G_TF_POINT, G_TP_NONE.
// - Main menu (A_PAUSE_CONFIRM 0):
//   - file 12 at entry 6; file 14 at 8 (palette file 1 with match type 0x1000 and a pad in play,
//     0x800EB2B2 > 0); file 13 at 7;
//   - HUD row: file 18 at 12 (HUD on) or 17 at 11;
//   - row 4: with type 0x100, file 16 at 10 (0x800F9AA2 on) or 15 at 9, else 15 at 9 with palette file 1;
//   - row 5: unless type 0x200, file 20 at 14 (replays on) or 19 at 13, else 19 at 13 with palette file 1;
//   - the cursor row's item (u16 table 0x800E2F30 by cursor, as pause_menu_item) and the cursor (file 11, 16 left
//     of the item from 0x800E2F3C).
// - Confirm box: files 27 at 21 and 28 at 22; file 25 at 19 (cursor 1) or 26 at 20; the cursor (file 11) 16 left
//   of entry 21 (confirm 1) or 22; file 23 at 17.
// - Then files 32 / 30 / 34 with palettes 31 / 29 / 33 at entries 26 / 28 / 24; files 21 at 15 and 22 at 16;
//   file 6 at entry 0 with palette file 716 + player (0x800EB2B6); the player's number (file 721 + player) at its
//   place in 0x800E290C / 0x800E2954 with the same palette.
// - List end: G_TP_PERSP, G_TF_BILERP.
void pause_menu_sprites(u32 *dl, s16 mode) {
    if (mode != 1)
        return;
    u32 cmd = *dl;
    mem_w32(cmd + 0, 0xE200001C);  // G_SETOTHERMODE_L (render mode)
    mem_w32(cmd + 4, 0x0F0A7008);
    mem_w32(cmd + 8, 0xFCFFFFFF);  // G_SETCOMBINE
    mem_w32(cmd + 12, 0xFFFCF279);
    mem_w32(cmd + 16, 0xE3001201);  // G_SETOTHERMODE_H G_TF_POINT
    mem_w32(cmd + 20, 0);
    mem_w32(cmd + 24, 0xE3000C00);  // G_SETOTHERMODE_H G_TP_NONE
    mem_w32(cmd + 28, 0);
    *dl = cmd + 32;
    // The item places: u16 x at 0x800E2EAC + 2 j, u16 y at 0x800E2EF4 + 2 j.
    u16 type_hi = (u16)(g_match_type >> 16);  // lhu of g_match_type's upper half (re-read each time; it cannot change)
    if (mem_s16(A_PAUSE_CONFIRM) == pause_confirm::Menu) {
        dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x30), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2EB8),
                  (f32)(s32)mem_u16(0x800E2F00));
        if ((type_hi & (match_type::Championship >> 16)) && mem_s16(A_PAUSE_PRESENT) > 0)  // pads in play
            dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x38), mem_u32(A_PAUSE_FILES + 0x4), (f32)(s32)mem_u16(0x800E2EBC),
                      (f32)(s32)mem_u16(0x800E2F04));
        else
            dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x38), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2EBC),
                      (f32)(s32)mem_u16(0x800E2F04));
        dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x34), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2EBA),
                  (f32)(s32)mem_u16(0x800E2F02));
        if (mem_u8(A_OPT_HUD_OFF) == 0)
            dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x48), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2EC4),
                      (f32)(s32)mem_u16(0x800E2F0C));
        else
            dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x44), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2EC2),
                      (f32)(s32)mem_u16(0x800E2F0A));
        if (type_hi & (match_type::Singles >> 16)) {
            if (mem_s16(A_HUD_CAPTIONS_ON) != 0)  // the count display option
                dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x40), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2EC0),
                          (f32)(s32)mem_u16(0x800E2F08));
            else
                dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x3C), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2EBE),
                          (f32)(s32)mem_u16(0x800E2F06));
        } else {
            dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x3C), mem_u32(A_PAUSE_FILES + 0x4), (f32)(s32)mem_u16(0x800E2EBE),
                      (f32)(s32)mem_u16(0x800E2F06));
        }
        if (!(type_hi & (match_type::Tag >> 16))) {
            if (mem_u8(A_OPT_REPLAY_OFF) == 0)
                dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x50), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2EC8),
                          (f32)(s32)mem_u16(0x800E2F10));
            else
                dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x4C), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2EC6),
                          (f32)(s32)mem_u16(0x800E2F0E));
        } else {
            dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x4C), mem_u32(A_PAUSE_FILES + 0x4), (f32)(s32)mem_u16(0x800E2EC6),
                      (f32)(s32)mem_u16(0x800E2F0E));
        }
        // The cursor row's item: s16 file id per row (0x800E2F30); places by file id (0x800E290C x / 0x800E2954 y)
        // and files by id (0x800EA790 = A_PAUSE_FILES - 4 x 714), as pause_menu_item.
        s32 item = mem_s16(0x800E2F30 + 2u * (u32)(s32)mem_s16(A_PAUSE_CURSOR));
        f32 item_y = (f32)(s32)mem_u16(A_PAUSE_ITEM_Y + 2u * (u32)item);
        f32 item_x = (f32)(s32)mem_u16(A_PAUSE_ITEM_X + 2u * (u32)item);
        dl_sprite(dl, mem_u32(A_PAUSE_FILES_BY_ID + 4u * (u32)item), mem_u32(A_PAUSE_FILES), item_x, item_y);
        // The cursor: 16 left of the place of the row's id in 0x800E2F3C.
        s32 cursor_item = mem_s16(0x800E2F3C + 2u * (u32)(s32)mem_s16(A_PAUSE_CURSOR));
        s32 cursor_x = (s32)mem_u16(A_PAUSE_ITEM_X + 2u * (u32)cursor_item) - 16;
        dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x2C), mem_u32(A_PAUSE_FILES), (f32)cursor_x,
                  (f32)(s32)mem_u16(A_PAUSE_ITEM_Y + 2u * (u32)cursor_item));
    } else {
        dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x6C), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2ED6),
                  (f32)(s32)mem_u16(0x800E2F1E));
        dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x70), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2ED8),
                  (f32)(s32)mem_u16(0x800E2F20));
        if (mem_s16(A_PAUSE_CURSOR) == mode)  // mode is 1 here (the asm compares with the argument's register)
            dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x64), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2ED2),
                      (f32)(s32)mem_u16(0x800E2F1A));
        else
            dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x68), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2ED4),
                      (f32)(s32)mem_u16(0x800E2F1C));
        if (mem_s16(A_PAUSE_CONFIRM) == pause_confirm::Accept) {
            s32 cursor_x = (s32)mem_u16(0x800E2ED6) - 16;
            dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x2C), mem_u32(A_PAUSE_FILES), (f32)cursor_x,
                      (f32)(s32)mem_u16(0x800E2F1E));
        } else {
            s32 cursor_x = (s32)mem_u16(0x800E2ED8) - 16;
            dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x2C), mem_u32(A_PAUSE_FILES), (f32)cursor_x,
                      (f32)(s32)mem_u16(0x800E2F20));
        }
        dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x5C), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2ECE),
                  (f32)(s32)mem_u16(0x800E2F16));
    }
    dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x80), mem_u32(A_PAUSE_FILES + 0x7C), (f32)(s32)mem_u16(0x800E2EE0),
              (f32)(s32)mem_u16(0x800E2F28));
    dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x88), mem_u32(A_PAUSE_FILES + 0x84), (f32)(s32)mem_u16(0x800E2EE4),
              (f32)(s32)mem_u16(0x800E2F2C));
    dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x78), mem_u32(A_PAUSE_FILES + 0x74), (f32)(s32)mem_u16(0x800E2EDC),
              (f32)(s32)mem_u16(0x800E2F24));
    dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x54), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2ECA),
              (f32)(s32)mem_u16(0x800E2F12));
    dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x58), mem_u32(A_PAUSE_FILES), (f32)(s32)mem_u16(0x800E2ECC),
              (f32)(s32)mem_u16(0x800E2F14));
    // The pausing player (0x800EB2B6, 0-3): palette file 716 + player.
    {
        u16 player = mem_u16(A_PAUSE_PLAYER);
        s32 palette = (s16)(player + 716);
        dl_sprite(dl, mem_u32(A_PAUSE_FILES + 0x18), mem_u32(A_PAUSE_FILES_BY_ID + 4u * (u32)palette),
                  (f32)(s32)mem_u16(0x800E2EAC), (f32)(s32)mem_u16(0x800E2EF4));
    }
    {
        u16 player = mem_u16(A_PAUSE_PLAYER);
        s32 number_id = (s16)(player + 721);  // the player's number sprite
        s32 palette = (s16)(player + 716);
        f32 y = (f32)(s32)mem_u16(A_PAUSE_ITEM_Y + 2u * (u32)number_id);
        f32 x = (f32)(s32)mem_u16(A_PAUSE_ITEM_X + 2u * (u32)number_id);
        dl_sprite(dl, mem_u32(A_PAUSE_FILES_BY_ID + 4u * (u32)number_id), mem_u32(A_PAUSE_FILES_BY_ID + 4u * (u32)palette), x, y);
    }
    cmd = *dl;
    mem_w32(cmd + 0, 0xE3000C00);  // G_SETOTHERMODE_H G_TP_PERSP
    mem_w32(cmd + 4, 0x00080000);
    mem_w32(cmd + 8, 0xE3001201);  // G_SETOTHERMODE_H G_TF_BILERP
    mem_w32(cmd + 12, 0x00002000);
    *dl = cmd + 16;
}

// N64 0x8009A714: sets the camera block: eye 0x800EB37C (x, y, -z) and look-at A_CAM_VIEW_TARGET (x, y, -z), both
// z negated (No Mercy's camera_set; Revenge's camera_update writes the same block inline).
void camera_set(f32 eye_x, f32 eye_y, f32 eye_z, f32 target_x, f32 target_y, f32 target_z) {
    mem_wf32(A_CAM_VIEW_BLOCK, eye_x);
    mem_wf32(0x800EB380, eye_y);
    mem_wf32(A_CAM_VIEW_TARGET, target_x);  // sw of the raw bits from a3
    mem_wf32(0x800EB384, -eye_z);
    mem_wf32(A_CAM_VIEW_TARGET + 4, target_y);
    mem_wf32(A_CAM_VIEW_TARGET + 8, -target_z);
}

// N64 0x800A700C: unlinks w from every wrestler in the match: each record (s16 +0x02 not -1) whose pair_slot or
// pair_slot2 is w's slot gets it set to -1 and flags_lo bit 0x40000000 cleared (flags_hi is ANDed with all ones).
void pair_link_clear_others(Wrestler *w) {
    for (s16 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // ? the record is not in the match
            continue;
        if (other->pair_slot == (s8)w->slot) {
            u32 high_word = other->flags_hi;
            u32 low_word = other->flags_lo;
            other->pair_slot = -1;
            other->flags_hi = high_word & 0xFFFFFFFFu;
            other->flags_lo = low_word & (u32)~flags_lo::PairLeader;
        }
        if (other->pair_slot2 == (s8)w->slot) {
            u32 high_word = other->flags_hi;
            u32 low_word = other->flags_lo;
            other->pair_slot2 = -1;
            other->flags_hi = high_word & 0xFFFFFFFFu;
            other->flags_lo = low_word & (u32)~flags_lo::PairLeader;
        }
    }
}

// N64 0x800A7B38: switches w's target on button bit 0x0001: the nearest other wrestler (wrestler_dist_list from
// point_120, no flag filter) that is neither w's partner (+0x355) nor its current opponent (+0x353) becomes the
// opponent; returns 1 when it switched, else 0.
u8 opponent_switch_nearest(Wrestler *w, u16 pressed) {
    if (!(pressed & btn::CRight))
        return 0;
    struct {
        s8 slot;
        u8 pad[3];
        f32 distance;
        s32 angle;
    } nearest[4];  // sp+24: wrestler_dist_list's entries, 12 bytes each
    // The 64-bit filter (sp+16 / sp+20) is 0; a3 is skipped by the u64's alignment.
    wrestler_dist_list(w, &w->point_120, nearest, 0);
    for (s16 i = 0; i < 4; i++) {
        if (nearest[i].slot == w->partner)
            nearest[i].slot = -1;
        if (nearest[i].slot == w->opponent)
            nearest[i].slot = -1;
    }
    for (s16 i = 0; i < 4; i++) {
        s8 slot = nearest[i].slot;
        if (slot != -1) {
            w->opponent = slot;
            nullsub_3((s8)w->slot);
            return 1;
        }
    }
    return 0;
}

// N64 0x800A7F6C: sets w's stat category (+0x388) for the move just used and counts it: `move` (as s16) when
// nonzero, else from move_num; category 87 means none and is not counted. The count is the u32 at
// 0x8007F0E0 + 8 x (slot x 87 + category), saturating at 0xFFFFFFFF.
// - From move_num (default 87): with the attribute bit (word +0x3C of w's attrs record, bit 1), moves 33, 35, 38,
//   40, 43, 45, 48, 50, 53, 55 are 9; without it, 33 / 38 / 43 are 11 and 35 / 40 / 45 are 27.
// - With flags_lo 0x9: moves 0-3 are 1, 4 is 3, 5-6 are 4, 147-150 are 0. Without: 0-3 are 10, 4-7 are 26,
//   147-148 are 0, 149-150 are 1.
// - Then moves 8-234 by table; slot-dependent ones (196 / 198: 46 or 47, 200 / 202: 48 or 49) compare the byte
//   at +0x384 with w's slot.
void move_stat_count(Wrestler *w, s32 move) {
    s32 category = 87;  // none
    if ((s16)move != 0) {
        category = move;
    } else {
        // attrs: N64 address of w's attribute record; the 64-bit word at +56 is tested (hi & 0) / (lo & 1).
        if (mem_u32(w->attrs + 60) & 1) {
            switch (w->move_num) {  // (s16)(move_num - 33) < 23 unsigned
            case 33: case 35: case 38: case 40: case 43: case 45: case 48: case 50: case 53: case 55:
                category = 9;
                break;
            default:
                break;
            }
        } else {
            switch (w->move_num) {  // (s16)(move_num - 33) < 13 unsigned
            case 33: case 38: case 43:
                category = 11;
                break;
            case 35: case 40: case 45:
                category = 27;
                break;
            default:
                break;
            }
        }
        s32 move_num = w->move_num;
        if ((w->flags_hi & 0) != 0 || (w->flags_lo & flags_lo::Noncombatant) != 0) {
            if (move_num < 7) {
                if (move_num >= 5)
                    category = 4;
                else if (move_num < 0)
                    ;
                else if (move_num < 4)
                    category = 1;
                else
                    category = 3;  // 4 (the original sets 1, then 3)
            } else if (move_num < 151) {
                if (move_num >= 147)
                    category = 0;  // a2 &= -(move_num < 147)
            }
        } else {
            if (move_num < 8) {
                if (move_num >= 4)
                    category = 26;
                else if (move_num >= 0)
                    category = 10;
            } else if (move_num >= 147) {
                if (move_num < 149)
                    category = 0;
                else if (move_num < 151)
                    category = 1;
            }
        }
        switch (w->move_num) {  // (s16)(move_num - 8) < 227 unsigned: the jump table 0x800E4798
        case 181: case 182: case 183: case 184:
            category = 1;
            break;
        case 151: case 152:
            category = 2;
            break;
        case 172:
            category = 3;
            break;
        case 157: case 159:
            category = 4;
            break;
        case 161:
            category = 5;
            break;
        case 163:
            category = 6;
            break;
        case 165:
            category = 7;
            break;
        case 180:
            category = 8;
            break;
        case 8: case 13:
            category = 10;
            break;
        case 18: case 23: case 28:
            category = 11;
            break;
        case 58: case 60:
            category = 12;
            break;
        case 61: case 62:
            category = 13;
            break;
        case 63: case 64:
            category = 14;
            break;
        case 65: case 67:
            category = 15;
            break;
        case 70: case 74:
            category = 16;
            break;
        case 78: case 82:
            category = 17;
            break;
        case 86:
            category = 18;
            break;
        case 90: case 95:
            category = 20;
            break;
        case 100: case 105:
            category = 21;
            break;
        case 110:
            category = 22;
            break;
        case 124: case 128:
            category = 23;
            break;
        case 125: case 129:
            category = 24;
            break;
        case 126: case 130:
            category = 25;
            break;
        case 9: case 10: case 11: case 12: case 14: case 15: case 16: case 17:
            category = 26;
            break;
        case 19: case 20: case 21: case 22: case 24: case 25: case 26: case 27: case 29: case 30: case 31: case 32:
        case 34: case 36: case 37: case 39: case 41: case 42: case 44: case 46: case 47:
            category = 27;
            break;
        case 68:
            category = 28;
            break;
        case 69:
            category = 29;
            break;
        case 91: case 92: case 93: case 94: case 96: case 97: case 98: case 99:
            category = 30;
            break;
        case 101: case 102: case 103: case 104: case 106: case 107: case 108: case 109:
            category = 31;
            break;
        case 127: case 131:
            category = 32;
            break;
        case 153:
            category = 33;
            break;
        case 154:
            category = 34;
            break;
        case 158: case 160:
            category = 35;
            break;
        case 162: case 164:
            category = 36;
            break;
        case 166:
            category = 37;
            break;
        case 173:
            category = 40;
            break;
        case 197: case 199:
            category = 41;
            break;
        case 201: case 203:
            category = 42;
            break;
        case 175: case 176:
            category = 44;
            break;
        case 177:
            category = 45;
            break;
        case 196: case 198:
            // move_slot (lb +0x384) against w's slot (lb): 47 when they differ.
            category = (w->move_slot != (s8)w->slot) ? 47 : 46;
            break;
        case 200: case 202:
            category = (w->move_slot != (s8)w->slot) ? 49 : 48;
            break;
        case 209: case 213: case 216: case 217:
            category = 50;
            break;
        case 210:
            category = 51;
            break;
        case 214:
            category = 52;
            break;
        case 215:
            category = 53;
            break;
        case 218: case 219:
            category = 54;
            break;
        case 221: case 222: case 223:
            category = 55;
            break;
        case 224:
            category = 56;
            break;
        case 225:
            category = 57;
            break;
        case 226: case 227:
            category = 58;
            break;
        case 228:
            category = 59;
            break;
        case 231:
            category = 60;
            break;
        case 189: case 191: case 192: case 193: case 194: case 220:
            category = 62;
            break;
        case 190:
            category = 63;
            break;
        case 232: case 233: case 234:
            category = 66;
            break;
        case 143:
            category = 67;
            break;
        case 120: case 121:
            category = 68;
            break;
        case 174:
            category = 69;
            break;
        case 185: case 186:
            category = 70;
            break;
        default:  // the other entries of 8-234 and everything outside keep the category
            break;
        }
    }
    w->stat_category = (s16)category;
    s16 counted = (s16)category;
    if (counted == 87)
        return;
    // u32 per slot (87 categories, 8-byte entries; only the first word is counted here).
    u32 counter = A_MOVE_STATS + 8u * (u32)((s32)(s8)w->slot * 87 + counted);
    u32 count = mem_u32(counter);
    if (count < 0xFFFFFFFFu)
        mem_w32(counter, count + 1);
}

// N64 0x800A83DC: the end of a move's animation: decides the follow-up for the attacker w and the defender o
// from the end pose, the move's flags and the move's follow-up byte (+0x3A3), puts both into the follow-up
// states and returns 1; returns 0 when there is none (follow-up byte 0 and no other case).
// - Both: flags_lo 0x03800000 cleared (the asm ands the 64-bit pair; the high word with -1).
// - End pose (+0x36F) 5 and no follow-up byte: frame applied to both; w to state 69 (0x45), step 2,
//   flags78 = 0x440 | the defender's flags78 bit 0x02, +0x16 = 90 with that bit else 60, animation 3726;
//   o to state 70 (0x46), step 2, +0x16 = 0, flags78 = 0, animation 3727.
// - Move flags 0x1E00: location applied to both; o +0x44 = the move's u16 at +0x38E, o +0x46 = its s8 at
//   +0x3A4; with 0x200 states 62 / 63, else 60 / 61, both rerun this frame.
// - Follow-up byte 0x9F / 0x9D: unlinked (pair_slot -1, flags_lo 0x40000000 off), frame applied, state 31
//   step 1, rerun. 0xA1 / 0xA3: the same with state 7.
// - Otherwise frame applied to both, then by the byte: 153-166 sets counter_bits (+0x3A) to a bit and
//   states 88 / 89; 90-105 makes it w's move, both animations from it, flags78 0x80, states 73 / 74;
//   anything else makes it w's move, both animations, states 83 / 84. All rerun this frame.
u8 move_chain_check(Wrestler *w, Wrestler *o) {
    // 64-bit and of each pair with 0xFFFFFFFF_FC7FFFFF: only flags_lo changes.
    w->flags_lo &= (u32)~(flags_lo::ReversalPlayed | flags_lo::MoveReversal | flags_lo::LockupReversal);
    o->flags_lo &= (u32)~(flags_lo::ReversalPlayed | flags_lo::MoveReversal | flags_lo::LockupReversal);
    if (w->anim_player[7] == 5 && w->move_params[0x17] == 0) {  // +0x36F end pose 5, +0x3A3 no follow-up
        anim_end_apply(w);
        anim_end_apply(o);
        wrestler_set_state(w, state::LockupAttacker);  // inlined in the original
        w->state_step = 2;
        w->flags78 = (o->flags78 & flags78::Strong) | (flags78::Rear | flags78::Lockup);
        w->count_timer = (w->flags78 & flags78::Strong) ? 90 : 60;  // +0x16, sh
        wrestler_set_anim(w, 3726, 1);
        wrestler_set_state(o, state::LockupDefender);  // inlined in the original
        o->state_step = 2;
        o->count_timer = 0;
        o->flags78 = 0;
        wrestler_set_anim(o, 3727, 1);
        return 1;
    }
    if (w->move & 0x1E00) {
        anim_end_height(w);
        anim_end_height(o);
        // the move's u16 at +0x38E (lhu; move_params holds N64-order bytes)
        wf<u16>(o, 0x44) = (u16)(w->move_params[2] << 8 | w->move_params[3]);
        o->move_link_param = (s16)(s8)w->move_params[0x18];  // +0x3A4, lbu then sign-extended
        if (w->move & 0x200) {
            wrestler_set_state_now(w, state::PinFromMoveAttacker);  // inlined in the original
            wrestler_set_state_now(o, state::PinFromMoveDefender);
        } else {
            wrestler_set_state_now(w, state::GroundHoldAttacker);  // inlined in the original
            wrestler_set_state_now(o, state::GroundHoldDefender);
        }
        return 1;
    }
    u8 follow_up = w->move_params[0x17];  // +0x3A3, lbu
    if (follow_up == 0)
        return 0;
    if (follow_up == 0x9F || follow_up == 0x9D) {
        w->pair_slot = -1;
        w->flags_lo &= (u32)~flags_lo::PairLeader;  // grapple lead off (high word and -1)
        anim_end_apply(w);
        wrestler_set_state(w, state::StrongStrike);  // inlined in the original
        w->state_step = 1;
        w->flags_lo |= flags_lo::RunAgain;  // rerun this frame
        return 1;
    }
    if (follow_up == 0xA1 || follow_up == 0xA3) {
        w->pair_slot = -1;
        w->flags_lo &= (u32)~flags_lo::PairLeader;  // grapple lead off (high word and -1)
        anim_end_apply(w);
        wrestler_set_state(w, state::RunningShoulderBlock);  // inlined in the original
        w->state_step = 1;
        w->flags_lo |= flags_lo::RunAgain;  // rerun this frame
        return 1;
    }
    anim_end_apply(w);
    anim_end_apply(o);
    s32 follow_move = w->move_params[0x17];  // reread, lbu
    if ((u8)(follow_move + 103) < 14) {  // 153 .. 166
        u16 counter_bit = 0;
        switch (follow_move - 153) {  // jump table 0x800E4B28
            case 0: counter_bit = 0; break;
            case 2: case 3: counter_bit = counter_bits::Kick; break;
            case 5: counter_bit = counter_bits::StrongStrike157; break;
            case 7: counter_bit = counter_bits::StrongStrike159; break;
            case 9: counter_bit = counter_bits::RunningStrike161; break;
            case 11: counter_bit = counter_bits::RunningStrike163; break;
            case 13: counter_bit = counter_bits::RunningStrike165; break;
            default:
                // ? 154, 157, 159, 161, 163, 165: the original leaves s2 unset and stores the caller's s2
                // into +0x3A. No caller up to wrestlers_update_all (0x800BBA00) touches s2 (state handler via
                // wrestler_update's jalr, wrestler_tick), and there s2 is a loop counter: 0 / 1 while ticking
                // the flags_lo 0x40000000 wrestler and its two pair_slot entries (0, 0, 1), then 2 for the
                // later passes if that pass ticked anyone, else 4. Needs that value from wrestlers_update_all.
                RV_UNDECOMPILED("follow-up 154/157/159/161/163/165: counter_bits from an unset register");
        }
        w->counter_bits = counter_bit;  // +0x3A, sh
        wrestler_set_state_now(w, state::StrikeCounterAttacker);  // inlined in the original
        wrestler_set_state_now(o, state::StrikeCounterDefender);
        return 1;
    }
    if ((u32)(follow_move - 90) < 16) {  // 90 .. 105
        wrestler_start_move(w, (s8)w->slot, (s16)follow_move);  // inlined in the original
        wrestler_set_anim(w, anim_style(w, 0), 1);
        wrestler_set_anim(o, anim_style(w, 1), 1);
        w->flags78 |= flags78::CornerSlumped;
        wrestler_set_state_now(w, state::MoveAttacker);  // inlined in the original
        wrestler_set_state_now(o, state::MoveDefender);
        return 1;
    }
    wrestler_start_move(w, (s8)w->slot, (s16)follow_move);  // inlined in the original
    wrestler_set_anim(w, anim_style(w, 0), 1);
    wrestler_set_anim(o, anim_style(w, 1), 1);
    wrestler_set_state_now(w, state::CarryMoveAttacker);  // inlined in the original
    wrestler_set_state_now(o, state::CarryMoveDefender);
    return 1;
}

// N64 0x800A8D8C: puts a wrestler down after a move: with +0x36E 5, state 20 (0x14) at step 2; otherwise
// copies the end pose (+0x36F) to end_pose and picks the down state by it, rerun this frame.
// - Pose 0 / 1: the current wrestler's flags_hi 0x800000 set, state 43 (0x2B).
// - Pose 2: state 46 (0x2E); 3: state 45 (0x2D); 4 / 5: state 1; 6 and above 32 (or negative): nothing.
// - Pose 7-32: lying; odd clears flags_lo 0x200000 (face down), even sets it; state 44 (0x2C).
void wrestler_settle_pose(Wrestler *w) {
    if (w->anim_player[6] == 5) {  // +0x36E
        wrestler_set_state(w, state::SlumpedInCorner);  // inlined in the original
        w->state_step = 2;
        return;
    }
    u8 pose = w->anim_player[7];  // +0x36F: the end pose
    w->end_pose = pose;
    s32 signed_pose = (s8)pose;
    if ((u32)signed_pose >= 33)
        return;
    switch (signed_pose) {  // jump table 0x800E4B60
        case 0:
        case 1:
            g_cur_wrestler->flags_hi |= flags_hi::SettleGetUp;  // read through 0x800FAF5C
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // inlined in the original
            break;
        case 2:
            wrestler_set_state_now(w, state::OffBalance);
            break;
        case 3:
            wrestler_set_state_now(w, state::Dazed);
            break;
        case 4:
        case 5:
            wrestler_set_state_now(w, state::Standing);
            break;
        case 6:
            break;
        default:  // 7 .. 32
            if (signed_pose & 1)
                w->flags_lo &= (u32)~flags_lo::FaceDown;  // face down off (high word and -1)
            else
                w->flags_lo |= flags_lo::FaceDown;  // face down
            wrestler_set_state_now(w, state::LyingDown);
            break;
    }
}

// N64 0x800A94B4: whether w can use the special move `kind` now: by kind, a trait bit in w's header
// (attrs +0x38 high word) and flag tests on w (and o for 86 / 87 / 228). Returns 1 or 0.
// - 110 / 119: flags78 0x80, trait 0x4000, flags78 & 3 == 3.
// - 126 / 130: flags78 0x300 (any), trait 0x8000, flags78 & 3 == 3.
// - 86 / 87: trait 0x1000, w flags_lo 0x80000, o flags_lo 0x100000, o flags86 0x420 (any), then w and o
//   sharing a flags_lo bit of 0x140.
// - 88 / 89: trait 0x2000, w flags_lo 0x80000.
// - 228: trait 0x80000, w flags_lo 0x80000, o not flags_lo 0x400000.
// - 210: trait 0x40000, w flags_lo 0x80000.
// - Others: 0.
u8 move_allowed(Wrestler *w, Wrestler *o, s16 kind) {
    // attrs is an N64 pointer to the wrestler's header; the trait words are the 64-bit pair at +0x38.
    // Every test below masks the low word (+0x3C) with 0.
    switch (kind) {
        case 110:
        case 119:
            if (!(w->flags78 & flags78::CornerSlumped))
                return 0;
            if (!(mem_u32(w->attrs + 0x38) & 0x4000))
                return 0;
            return (w->flags78 & (flags78::FinisherMode | flags78::Strong)) == (flags78::FinisherMode | flags78::Strong) ? 1 : 0;
        case 126:
        case 130:
            if (!(w->flags78 & flags78::AcrossRopes))
                return 0;
            if (!(mem_u32(w->attrs + 0x38) & 0x8000))
                return 0;
            return (w->flags78 & (flags78::FinisherMode | flags78::Strong)) == (flags78::FinisherMode | flags78::Strong) ? 1 : 0;
        case 86:
        case 87:
            if (!(mem_u32(w->attrs + 0x38) & 0x1000))
                return 0;
            if (!(w->flags_lo & flags_lo::FinisherMode))
                return 0;
            if (!(o->flags_lo & flags_lo::Running))
                return 0;
            if (!(o->flags86 & (flags86::Whipped | flags86::RopeReversal)))  // +0x28, lhu
                return 0;
            // 64-bit and of both pairs with 0x00000000_00000140
            return (w->flags_lo & o->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)) ? 1 : 0;
        case 88:
        case 89:
            if (!(mem_u32(w->attrs + 0x38) & 0x2000))
                return 0;
            return (w->flags_lo & flags_lo::FinisherMode) ? 1 : 0;
        case 228:
            if (!(mem_u32(w->attrs + 0x38) & 0x80000))
                return 0;
            if (!(w->flags_lo & flags_lo::FinisherMode))
                return 0;
            return (o->flags_lo & flags_lo::Down) ? 0 : 1;
        case 210:
            if (!(mem_u32(w->attrs + 0x38) & 0x40000))
                return 0;
            return (w->flags_lo & flags_lo::FinisherMode) ? 1 : 0;
        default:
            return 0;
    }
}

// The wrestler record an N64 pointer in RDRAM points at (one of g_wrestlers). A helper of this file
// (no N64 address of its own); the original reads through the pointer directly.
static Wrestler *wrestler_from_ptr(u32 ptr) {
    u32 index = (ptr - A_WRESTLERS) / 944u;
    if (index >= 4)
        RV_UNDECOMPILED("pointer outside the wrestler records (the original does not check)");
    return &g_wrestlers[index];
}

// N64 0x800AA290: the CPU's decision while standing (block flags 0x1110000 / 0x20000, ai_update): climb in,
// the special checks, the tag-match cases, then by the opponent's class and the distance.
// - ai_maybe_climb_in, ai_try_switch_target, ai_check_target_tag: done when one acts.
// - Self flags_lo 0x80 in a tag match (type 0x200, not rule 0x40) and not flags_lo 0x200: mode 44.
// - ai_wants_tag_out: mode 45.
// - Self flags_lo 0x80 and a 200 roll: mode 21 on an 800 roll, else 22.
// - Opponent class 17: ai_vs_turnbuckle; 14: ai_vs_cornered; 23 with a skill roll: mode 61.
// - Tag match, not flags_lo 0x200, partner_flags[0] 0x6000: with 0x2000, the opponent without flags_hi
//   0x4000 gives mode 7, else the CPU targets the opponent's partner (19 if that is the opponent, else 7);
//   with 0x4000 only, the opponent with flags_hi 0x2000 gives mode 3 within 90 (+0x3C) else 49, else the
//   CPU targets the opponent's partner (19 if that is the opponent, else 49).
// - ai_try_approach: done when it acts.
// - Within 170: by the opponent's class (6 .. 13) a decision function or a skill roll; else mode 19 /
//   the table 0x800E3378 / mode 27.
// - Farther: skill roll with the opponent in state 7: ai_vs_attacker (no return); then mode 19 / 25 with
//   the opponent flags_hi 0x10, else rolls by the CPU's build (header +0x18) for mode 30 or 7, else the
//   table 0x800E339C.
void ai_decide_in_ring() {
    if (ai_maybe_climb_in())
        return;
    if (ai_try_switch_target())
        return;
    if (ai_check_target_tag())
        return;
    Wrestler *self = g_ai_self;
    // The 64-bit flag tests mask the high word with 0: only flags_lo counts.
    if (self->flags_lo & flags_lo::OnApron) {
        // g_match_type / g_match_rules are read as their upper halfwords (lhu)
        if (((u16)(g_match_type >> 16) & (match_type::Tag >> 16)) && !((u16)(g_match_rules >> 16) & (match_rules::NoTag >> 16)) &&
            !(self->flags_lo & flags_lo::Legal)) {
            ai_set_mode(ai_mode::WalkRandomlyByZone);
            return;
        }
    }
    if ((u8)ai_wants_tag_out(g_ai_self)) {
        ai_set_mode(ai_mode::WalkToPartnerAndTag);
        return;
    }
    if ((g_ai_self->flags_lo & flags_lo::OnApron) && chance_check(200)) {
        if (chance_check(800))
            ai_set_mode(ai_mode::HeadForRing);
        else
            ai_set_mode(ai_mode::DropOffApron);
        return;
    }
    AiBlock *block = g_ai_cur_block;
    s16 opp_class = block->opp_class;
    if (opp_class == 17) {
        ai_vs_turnbuckle();
        return;
    }
    if (opp_class == 14) {
        ai_vs_cornered();
        return;
    }
    if (opp_class == 23 && chance_check(block->skill)) {
        ai_set_mode(ai_mode::CircleThenBlock);
        return;
    }
    if (((u16)(g_match_type >> 16) & (match_type::Tag >> 16)) && !((u16)(g_match_rules >> 16) & (match_rules::NoTag >> 16))) {
        self = g_ai_self;
        if (!(self->flags_lo & flags_lo::Legal) && (self->partner_flags[0] & flags_hi::InHold)) {
            if (self->partner_flags[0] & flags_hi::Holding) {
                Wrestler *opp = g_ai_opp;
                if (!(opp->flags_hi & flags_hi::Held)) {
                    ai_set_mode(ai_mode::EvadeAndCounter);
                    return;
                }
                self->opponent = opp->partner;
                if (g_ai_self->opponent == (s8)g_ai_opp->slot) {
                    ai_set_mode(ai_mode::WaitAndWatch);
                    return;
                }
                ai_set_mode(ai_mode::EvadeAndCounter);
                return;
            }
            Wrestler *opp = g_ai_opp;
            if (opp->flags_hi & flags_hi::Holding) {
                if ((f64)g_ai_cur_block->dist < 90.0) {
                    ai_set_mode(ai_mode::StrikeThenReact);
                    return;
                }
                ai_set_mode(ai_mode::RunInDirection);
                return;
            }
            self->opponent = opp->partner;
            if (g_ai_self->opponent == (s8)g_ai_opp->slot) {
                ai_set_mode(ai_mode::WaitAndWatch);
                return;
            }
            ai_set_mode(ai_mode::RunInDirection);
            return;
        }
    }
    if (ai_try_approach())
        return;
    block = g_ai_cur_block;
    if ((f64)block->dist_p < 170.0) {
        switch ((s16)((u16)block->opp_class - 6)) {  // jump table 0x800E4D78 (unsigned index < 8)
            case 2:  // class 8
                ai_decide_grapple_or_finish();
                return;
            case 3:  // class 9
            case 7:  // class 13
                ai_vs_dazed();
                return;
            case 5:  // class 11
                ai_decide_mid();
                return;
            case 6:  // class 12
                ai_decide_close();
                return;
            case 0:  // class 6
            case 4: {  // class 10
                block = g_ai_cur_block;
                s16 chance = block->skill;  // lhu, used as s16
                if (block->opp_class == 10) {
                    if (g_ai_opp->flags78 & flags78::Strong)
                        chance = (s16)(s32)(f64)(s32)chance;  // cvt.d.w then trunc.w.d
                    else
                        chance = (s16)(s32)((f64)(s32)chance * 0.5);
                }
                if (chance_check(chance)) {
                    if (g_ai_cur_block->opp_class == 10)
                        ai_vs_grappler();
                    else
                        ai_vs_attacker();
                    return;
                }
                if (chance_check(g_ai_cur_block->skill)) {
                    ai_pick_mode_weighted(0x800E3378);
                    return;
                }
                ai_set_mode(ai_mode::WalkTowardOpponent);
                return;
            }
            default:  // class 7, or outside 6 .. 13
                if (g_ai_opp->flags_hi & flags_hi::Busy) {
                    ai_set_mode(ai_mode::WaitAndWatch);
                    return;
                }
                if (chance_check((s16)(g_ai_cur_block->skill / 2))) {  // signed halving, toward zero
                    ai_pick_mode_weighted(0x800E3378);
                    return;
                }
                ai_set_mode(ai_mode::WalkTowardOpponent);
                return;
        }
    }
    if (chance_check(block->skill) && g_ai_opp->state == state::RunningShoulderBlock)
        ai_vs_attacker();  // the original goes on afterwards
    if (g_ai_opp->flags_hi & flags_hi::Busy) {
        if (chance_check(300))
            ai_set_mode(ai_mode::WaitAndWatch);
        else
            ai_set_mode(ai_mode::HeadForOpponent);
        return;
    }
    if (chance_check(100)) {
        s8 build = mem_s8(g_ai_self->attrs + 24);  // header byte +0x18, a size class
        s8 build_third = (s8)(build / 3);
        // 0x800E33CC: s16 chance per build third
        if (chance_check(mem_s16(0x800E33CC + 2 * (s32)build_third))) {
            ai_set_mode(ai_mode::RunAtOpponent);
            return;
        }
    }
    if (chance_check(g_ai_cur_block->skill) && chance_check(250)) {
        s8 build = mem_s8(g_ai_self->attrs + 24);
        s8 build_third = (s8)(build / 3);
        // 0x800E33D4: s16 chance per build third
        if (chance_check(mem_s16(0x800E33D4 + 2 * (s32)build_third))) {
            ai_set_mode(ai_mode::EvadeAndCounter);
            return;
        }
    }
    ai_pick_mode_weighted(0x800E339C);
}

// N64 0x800AABF8: the CPU's decision for block flag 0x80000 (ai_update): the special checks, a tag partner
// in trouble, then by the distance and the opponent's class.
// - ai_try_switch_target, ai_check_target_tag: done when one acts.
// - Tag match (type 0x200, not rule 0x40), not flags_lo 0x200, partner_flags[0] 0x6000: with the fourth
//   record's +0x02 at -1, partner_flags[0] 0x4000 and the partner (0x800FAF80) below 64 health: mode 21;
//   otherwise the partner or the partner's opponent (0x800FADDC) below 64: mode 21.
// - Within 160: by the opponent's class: 2 / 6 / 10 a skill roll for mode 4 else 19; 8 / 9 the tag table
//   0x800E3418 in a tag match, else ai_try_corner_climb, then mode 48 on a 500 roll with trait 0x2000000, else
//   21; others the table 0x800E3430.
// - Farther: the tag table in a tag match; else ai_try_corner_climb; without trait 0x2000000 or at 300 or more
//   mode 21; classes 6 and 8 .. 12 roll 500 for 48 else 21; others mode 21 with the opponent flags_hi
//   0x10, else the 500 roll.
void ai_decide_apron_vs_ring() {
    if (ai_try_switch_target())
        return;
    if (ai_check_target_tag())
        return;
    if (((u16)(g_match_type >> 16) & (match_type::Tag >> 16)) && !((u16)(g_match_rules >> 16) & (match_rules::NoTag >> 16))) {
        Wrestler *self = g_ai_self;
        if (!(self->flags_lo & flags_lo::Legal) && (self->partner_flags[0] & flags_hi::InHold)) {
            // 0x800FAF80: the partner's record, 0x800FADDC: the partner's opponent's (N64 pointers, ai_update)
            if (g_wrestlers[3].roster_id == -1) {  // 0x800FA822, lh
                if (self->partner_flags[0] & flags_hi::Held) {
                    if (wrestler_from_ptr(mem_u32(A_AI_PARTNER))->health < 64) {
                        ai_set_mode(ai_mode::HeadForRing);
                        return;
                    }
                }
            } else {
                if (wrestler_from_ptr(mem_u32(A_AI_PARTNER))->health < 64) {
                    ai_set_mode(ai_mode::HeadForRing);
                    return;
                }
                if (wrestler_from_ptr(mem_u32(A_AI_PARTNER_OPP))->health < 64) {
                    ai_set_mode(ai_mode::HeadForRing);
                    return;
                }
            }
        }
    }
    AiBlock *block = g_ai_cur_block;
    s16 mode;
    if ((f64)block->dist_p < 160.0) {
        switch ((s16)((u16)block->opp_class - 2)) {  // jump table 0x800E4DA8 (unsigned index < 9)
            case 0:  // class 2
            case 4:  // class 6
            case 8:  // class 10
                mode = chance_check(g_ai_cur_block->skill) ? ai_mode::ShortBlockHold : ai_mode::WaitAndWatch;
                break;
            case 6:  // class 8
            case 7:  // class 9
                if (((u16)(g_match_type >> 16) & (match_type::Tag >> 16)) && !((u16)(g_match_rules >> 16) & (match_rules::NoTag >> 16)) &&
                    !(g_ai_self->flags_lo & flags_lo::Legal)) {
                    ai_pick_mode_weighted(0x800E3418);
                    return;
                }
                if (ai_try_corner_climb())
                    return;
                if (!(mem_u32(g_ai_self->attrs + 0x3C) & 0x2000000)) {  // trait low word (high masked with 0)
                    mode = ai_mode::HeadForRing;
                    break;
                }
                mode = chance_check(500) ? ai_mode::WalkToEdgeAndDive : ai_mode::HeadForRing;
                break;
            default:
                ai_pick_mode_weighted(0x800E3430);
                return;
        }
        ai_set_mode(mode);
        return;
    }
    if (((u16)(g_match_type >> 16) & (match_type::Tag >> 16)) && !((u16)(g_match_rules >> 16) & (match_rules::NoTag >> 16)) &&
        !(g_ai_self->flags_lo & flags_lo::Legal)) {
        ai_pick_mode_weighted(0x800E3418);
        return;
    }
    if (ai_try_corner_climb())
        return;
    if (!(mem_u32(g_ai_self->attrs + 0x3C) & 0x2000000)) {  // trait low word (high masked with 0)
        ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    block = g_ai_cur_block;
    if (!((f64)block->dist_p < 300.0)) {
        ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    s16 opp_class = block->opp_class;
    if (opp_class == 6 || (opp_class >= 8 && opp_class < 13)) {
        mode = chance_check(500) ? ai_mode::WalkToEdgeAndDive : ai_mode::HeadForRing;
    } else if (g_ai_opp->flags_hi & flags_hi::Busy) {
        mode = ai_mode::HeadForRing;
    } else {
        mode = chance_check(500) ? ai_mode::WalkToEdgeAndDive : ai_mode::HeadForRing;
    }
    ai_set_mode(mode);
}

// N64 0x800AAFF4: the CPU's decision for block flags 0x400000 / 0x800000 (ai_update): climb in, the special
// checks, a skill roll for mode 61 against an opponent of class 17 / 23, then a mode table by whether
// both are in the same ring zone and the distance.
// - Different zones (+0x1E / +0x2C): table 0x800E3480.
// - Same zone: farther than 160 table 0x800E3448, else 0x800E3468.
void ai_decide_floor_vs_ring() {
    if (ai_maybe_climb_in())
        return;
    if (ai_try_switch_target())
        return;
    if (ai_check_target_tag())
        return;
    AiBlock *block = g_ai_cur_block;
    s16 opp_class = block->opp_class;
    if (opp_class == 0x11 || opp_class == 0x17) {
        if (chance_check(block->skill)) {
            ai_set_mode(ai_mode::CircleThenBlock);
            return;
        }
        block = g_ai_cur_block;
    }
    if (block->self_zone != block->opp_zone) {
        ai_pick_mode_weighted(0x800E3480);
        return;
    }
    if (160.0 < (f64)block->dist_p)
        ai_pick_mode_weighted(0x800E3448);
    else
        ai_pick_mode_weighted(0x800E3468);
}

// N64 0x800AB1B0: CPU AI: with a 200 chance, decides whether to press (block pressed = 1).
// - Singles (match type 0x100): press unless the opponent has flags_lo 0x200.
// - Other matches: press when either the CPU or its opponent has flags_lo 0x8000, or the opponent is
//   farther than 180.
// - Returns 1 when it pressed.
u8 ai_try_switch_target() {
    if (!chance_check(200))
        return 0;
    if ((u16)(g_match_type >> 16) & (match_type::Singles >> 16)) {  // lhu of the high half: singles
        // flags_hi & 0 / flags_lo & 0x200: the 64-bit flag pair tested as two words.
        if (g_ai_opp->flags_lo & flags_lo::Legal)
            return 0;
    } else {
        // flags_hi & 0 / flags_lo & 0x8000, self then opponent.
        if (!(g_ai_self->flags_lo & flags_lo::Out) && !(g_ai_opp->flags_lo & flags_lo::Out)) {
            if (!(180.0 < (f64)g_ai_cur_block->dist_p))
                return 0;
        }
    }
    g_ai_cur_block->pressed = btn::CRight;
    return 1;
}

// N64 0x800AB43C: CPU AI: may switch to mode 47.
// - Not with flags_lo 0x100.
// - A per-attribute-class pair of s16 tables (class = header byte +24 / 3) gives a threshold the block's
//   a28 must exceed (0x800E34A0) and a chance (0x800E3498).
// - Then flags_lo 0x80000 or header trait bit 0x20000 (+0x3C) sets the mode at once; otherwise it takes a
//   further 100 chance.
// - Returns 1 when it set the mode.
u8 ai_try_corner_climb() {
    Wrestler *self = g_ai_self;
    // flags_hi & 0 / flags_lo & 0x100.
    if (self->flags_lo & flags_lo::OnFloor)
        return 0;
    // The class: the attrs header's byte +24 (s8), divided by 3 (signed, toward zero), as s8; the tables
    // are indexed by it unchecked (s16 each).
    s8 build_class = (s8)((s32)(s8)mem_u8(self->attrs + 24) / 3);
    u32 offset = (u32)((s32)build_class * 2);
    if (!(mem_s16(0x800E34A0u + offset) < g_ai_cur_block->a28))
        return 0;
    if (!chance_check(mem_s16(0x800E3498u + offset)))
        return 0;
    self = g_ai_self;
    // flags_hi & 0 / flags_lo & 0x80000; then the header's trait words (+0x38 masked with 0, +0x3C & 0x20000).
    if (!(self->flags_lo & flags_lo::FinisherMode) && !(mem_u32(self->attrs + 0x3C) & 0x20000)) {
        if (!chance_check(100))
            return 0;
    }
    ai_set_mode(ai_mode::RunToCornerAndClimb);  // ai_mode_47_run_to_corner_and_climb
    return 1;
}

// N64 0x800AB64C: CPU AI: reacts to an attacking opponent.
// - Farther than 200 from the opponent: picks a mode from the list at 0x800E3548.
// - Otherwise blocks: chance = skill * 0.3 + 3 * a18, x1.15 when the opponent is in state 31, x1.2 in
//   state 7; on that chance mode 32 (timed block) if a16 < 210, else mode 31 (block).
void ai_vs_attacker() {
    AiBlock *block = g_ai_cur_block;
    if (200.0 < (f64)block->dist_p) {
        ai_pick_mode_weighted(0x800E3548u);
        return;
    }
    s32 chance = (s32)((f64)block->skill * 0.3) + block->a18 * 3;  // trunc.w.d
    s16 opp_state = g_ai_opp->state;
    if (opp_state == state::StrongStrike)
        chance = (s32)((f64)(s16)chance * 1.15);
    if (opp_state == state::RunningShoulderBlock)
        chance = (s32)((f64)(s16)chance * 1.2);
    s16 mode = ai_mode::HoldBlock;  // block
    if (chance_check((s16)chance)) {
        if (g_ai_cur_block->a16 < 210)
            mode = ai_mode::BlockDive;  // timed block
    }
    ai_set_mode(mode);
}

// N64 0x800AB96C: CPU AI: chooses the next mode.
// - flags_lo 0x40000: mode 34 (taunt hold). Otherwise, without flags_lo 0x80000 and with a28 >= 121, mode
//   34 on a chance of 40 * (the opponent's per-slot s16 at 0x800FAF50 / 3 + 1).
// - ai_try_corner_climb may set mode 47 and end here.
// - Farther than 200: on a skill chance and the class chance (0x800E35D8), mode 7 (evade).
// - Opponent class 13: mode 39 (wander). dist > 130: mode 33.
// - flags_lo 0x80000: mode 2. Otherwise, failing a skill chance, a pick from the list at 0x800E35B4;
//   passing it, mode 2 on 750 (a24 < 40) or 500, else mode 6 on 500, else mode 3 on 500, else mode 1.
void ai_vs_dazed() {
    u32 self_flags = g_ai_self->flags_lo;  // flags_hi is read and masked with 0 for both tests
    bool taunt = false;
    if (self_flags & flags_lo::Special) {
        taunt = true;
    } else if (!(self_flags & flags_lo::FinisherMode) && !(g_ai_cur_block->a28 < 121)) {
        // s16 per slot at 0x800FAF50 (the last health change, by p2 decomps); the slot is not checked.
        s16 last_change = (s16)mem_u16(A_LAST_HEALTH_CHANGE + (u32)((s32)(s8)g_ai_opp->slot * 2));
        s16 third = (s16)(last_change / 3);
        s32 factor = (s32)third + 1;
        if (chance_check((s16)((factor * 5) << 3)))
            taunt = true;
    }
    if (taunt) {
        ai_set_mode(ai_mode::TauntAtOpponent);  // taunt hold
        return;
    }
    if (ai_try_corner_climb())
        return;
    AiBlock *block = g_ai_cur_block;
    if (200.0 < (f64)block->dist_p) {
        if (chance_check(block->skill)) {
            s8 build_class = (s8)((s32)(s8)mem_u8(g_ai_self->attrs + 24) / 3);
            if (chance_check(mem_s16(0x800E35D8u + (u32)((s32)build_class * 2)))) {
                ai_set_mode(ai_mode::EvadeAndCounter);  // evade
                return;
            }
        }
    }
    block = g_ai_cur_block;
    if (block->opp_class == 13) {
        ai_set_mode(ai_mode::LongWait);  // wander
        return;
    }
    if (130.0 < (f64)block->dist) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);  // ai_mode_33_approach_downed
        return;
    }
    // flags_hi & 0 / flags_lo & 0x80000.
    if (!(g_ai_self->flags_lo & flags_lo::FinisherMode)) {
        if (!chance_check(block->skill)) {
            ai_pick_mode_weighted(0x800E35B4u);
            return;
        }
        s32 chance = 500;
        if (g_ai_cur_block->a24 < 40)
            chance = 750;
        if (!chance_check(chance)) {
            if (chance_check(500)) {
                ai_set_mode(ai_mode::Strike);  // strong strike
                return;
            }
            if (chance_check(500)) {
                ai_set_mode(ai_mode::StrikeThenReact);  // strike, then react
                return;
            }
            ai_set_mode(ai_mode::EngageNearbyOpponent);  // engage
            return;
        }
    }
    ai_set_mode(ai_mode::GrappleApproach);  // ai_mode_2_grapple_approach
}

// N64 0x800ABFF8: CPU AI: farther than 200 from the opponent, sets mode 25, or beyond 250 mode 26 on the
// class chance (0x800E3658, header byte +24 / 3). Returns 1 when it set a mode, 0 when close.
u8 ai_try_approach() {
    f64 distance = (f64)g_ai_cur_block->dist_p;
    if (!(200.0 < distance))
        return 0;
    s16 mode = ai_mode::HeadForOpponent;  // ai_mode_25_walk_to_opponent
    if (250.0 < distance) {
        // ? 0x800E3658 is 8 bytes before g_ai_modes (0x800E3660); a class above 3 reads into that table.
        s8 build_class = (s8)((s32)(s8)mem_u8(g_ai_self->attrs + 24) / 3);
        if (chance_check(mem_s16(0x800E3658u + (u32)((s32)build_class * 2))))
            mode = ai_mode::Run;  // ai_mode_26_run
    }
    ai_set_mode(mode);
    return 1;
}

// N64 0x800ADFB8: CPU AI, in state 1 only.
// - Far (dist > 200) from a target other than +0x355: retargets +0x353 to +0x355.
// - With flags_lo 0x01: the stick x goes to 80 when the partner's record (0x800FAF80) is in state 23, or
//   it or the partner's opponent's record (0x800FADDC) has flags_hi 0x10000000.
// - With flags_lo 0x100: point z >= 528 starts mode 52; otherwise mode 53 when slot 2 is in zone < 2 or
//   another slot in zone >= 2.
// - A mode set here is written straight into the block (mode, step 0, flags &= ~7, the opponent's
//   state), not through ai_set_mode.
void ai_decide_ring_simple() {
    Wrestler *self = g_ai_self;
    if (self->state != state::Standing)
        return;
    s8 partner_slot = self->partner;
    if (self->opponent != partner_slot) {
        if (200.0 < (f64)g_ai_cur_block->dist)
            self->opponent = partner_slot;
    }
    self = g_ai_self;
    // flags_hi & 0 / flags_lo & 0x01.
    if (self->flags_lo & flags_lo::RingsideAlly) {
        // 0x800FAF80 / 0x800FADDC hold N64 pointers to records in A_WRESTLERS (No Mercy's A_AI_PARTNER /
        // A_AI_PARTNER_OPP); the host reads the matching g_wrestlers entry. The original does not check them.
        u32 partner_index = (mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 944u;
        if (partner_index >= 4) RV_UNDECOMPILED("A_AI_PARTNER is not a wrestler record");
        Wrestler *partner_rec = &g_wrestlers[partner_index];
        if (partner_rec->state == state::Taunt)
            g_ai_cur_block->stick[0] = 80;
        // flags_hi & 0x10000000 / flags_lo & 0, the partner then the partner's opponent.
        bool push = (partner_rec->flags_hi & flags_hi::HitFlash) != 0;
        if (!push) {
            u32 partner_opp_index = (mem_u32(A_AI_PARTNER_OPP) - A_WRESTLERS) / 944u;
            if (partner_opp_index >= 4) RV_UNDECOMPILED("A_AI_PARTNER_OPP is not a wrestler record");
            push = (g_wrestlers[partner_opp_index].flags_hi & flags_hi::HitFlash) != 0;
        }
        if (push)
            g_ai_cur_block->stick[0] = 80;
    }
    self = g_ai_self;
    // flags_hi & 0 / flags_lo & 0x100.
    if (!(self->flags_lo & flags_lo::OnFloor))
        return;
    AiBlock *block = g_ai_cur_block;
    if (528.0 <= (f64)self->point_120.z) {
        block->mode = ai_mode::WalkDownTheRing;  // ai_mode_52_walk_down
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;  // lhu / sh
        block->flags &= (u32)~ai_flags::ModeBits;
        return;
    }
    if ((s8)self->slot == 2) {
        if (!(block->self_zone < 2))
            return;
    } else {
        if (block->self_zone < 2)
            return;
    }
    block->mode = ai_mode::WalkToRingCentre;  // ai_mode_53_walk_to_centre
    block->step = 0;
    block->flags &= (u32)~ai_flags::ModeBits;
    block->opp_state_at_mode = g_ai_opp->state;
}

// N64 0x800B5DC4: measures the wrestler's point (point_120) along its side `dir` (0: +z, 1: +x, 2: -z,
// 3: -x).
// - Mode 0: returns whether it is in [130, 180).
// - Otherwise: at 180 or beyond, moves the wrestler back to 180 along that axis (wrestler_translate) and
//   returns 1; else 0.
u8 run_corner_stop(Wrestler *w, s16 mode) {
    f32 along;
    switch (w->dir) {
    case ring_side::Far: along = w->point_120.z; break;
    case ring_side::Right: along = w->point_120.x; break;
    case ring_side::Near: along = -w->point_120.z; break;
    case ring_side::Left: along = -w->point_120.x; break;
    default:
        // ? the original leaves f4 unset for a dir outside 0..3 and goes on with whatever it holds.
        RV_UNDECOMPILED("dir outside 0..3: f4 left unset");
    }
    if (mode == 0) {
        f64 distance = (f64)along;
        if (!(130.0 <= distance))
            return 0;
        return distance < 180.0 ? 1 : 0;
    }
    f64 distance = (f64)along;
    if (!(180.0 <= distance))
        return 0;
    // ? the step's y (sp+20) is not written; wrestler_translate reads only x and z.
    Vec3 step;
    step.x = 0.0f;
    step.y = 0.0f;
    step.z = 0.0f;
    switch (w->dir) {
    case ring_side::Far: step.z = (f32)(180.0 - distance); break;
    case ring_side::Right: step.x = (f32)(180.0 - distance); break;
    case ring_side::Near: step.z = (f32)(distance - 180.0); break;
    case ring_side::Left: step.x = (f32)(distance - 180.0); break;
    default: break;
    }
    wrestler_translate(w, &step);
    return 1;
}

// N64 0x800B61EC: whether the wrestler starts a ring-edge action with these buttons (8 / 4) and stick
// angle; clears flags86 bit 0x8000 first and refuses with flags86 0x28.
// - flags_lo 0x40 (on the apron?): button 8 with flags86 0x01 and the point 185..200 out along its side
//   (dir) sets flags86 0x8000, clears the weapon flags and returns 1. Else button 4, may_leave_ring
//   and the opponent at flags_lo 0x180: 1 when the side point of `angle` lies 80..95 from the point.
// - flags_lo 0x100: button 8, with illegal_check or a tag match (0x200), flags86 0x01 without 0x10, on the
//   side opposite its ring zone (= dir), 280..335 out and within 230 along: flags86 0x8000 as above.
// - Then button 4 with illegal_check: within 230 across and 280..335 out of a side (0: +z, 1: +x, 2: -z,
//   3: -x, later tests win), with `angle` within 682 of that side's inward angle (0x800E3CA0): dir = side,
//   returns 1.
u8 run_exit_check(Wrestler *w, Wrestler *o, u16 buttons, s32 angle) {
    u16 old_flags = w->flags86;
    w->flags86 = old_flags & (u16)~flags86::RunToApron;
    if (old_flags & (flags86::Whipped | flags86::ToCorner))
        return 0;
    f32 along;  // f20
    // flags_hi & 0 / flags_lo & 0x40.
    if (w->flags_lo & flags_lo::InRing) {
        if ((buttons & btn::CUp) && (old_flags & flags86::Directed)) {
            s16 facing_side = w->dir;
            switch (facing_side) {
            case ring_side::Far: case ring_side::Near: along = w->point_120.z; break;
            case ring_side::Right: case ring_side::Left: along = w->point_120.x; break;
            default: break;  // along is not read below for these
            }
            bool at_edge = false;
            if (facing_side >= 0) {
                if (facing_side < 2) {
                    f64 along_dist = (f64)along;
                    if (185.0 <= along_dist)
                        at_edge = along_dist <= 200.0;
                } else if (facing_side < 4) {
                    f64 along_dist = (f64)along;
                    if (along_dist <= -185.0)
                        at_edge = -200.0 <= along_dist;
                }
            }
            if (at_edge) {
                w->flags86 = w->flags86 | flags86::RunToApron;
                weapon_release(w);
                return 1;
            }
        }
        if (!(buttons & btn::CDown))
            return 0;
        if (!may_leave_ring(w))
            return 0;
        // flags_hi & 0 / flags_lo & 0x180 of the second argument.
        if (!(o->flags_lo & (flags_lo::OnApron | flags_lo::OnFloor)))
            return 0;
        Vec3 point;
        side_point(&w->point_120, angle, &point);
        f32 distance = vec_xz_dist_angle(&w->point_120, &point, nullptr);
        f64 dist = (f64)distance;
        if (!(80.0 <= dist))
            return 0;
        if (!(dist <= 95.0))
            return 0;
        return 1;
    }
    // flags_hi & 0 / flags_lo & 0x100.
    if (!(w->flags_lo & flags_lo::OnFloor))
        return 0;
    if (buttons & btn::CUp) {
        if (illegal_check(w) || ((u16)(g_match_type >> 16) & (match_type::Tag >> 16))) {  // tag (lhu of the high half)
            u16 cur_flags = w->flags86;
            if ((cur_flags & flags86::Directed) && !(cur_flags & flags86::OutsideDiagonal)) {
                s32 side = (ring_zone_of(&w->point_120) + 2) & 3;
                if (side == w->dir) {
                    switch (side) {
                    case ring_side::Far: case ring_side::Near: along = absf(w->point_120.z); break;
                    case ring_side::Right: case ring_side::Left: along = absf(w->point_120.x); break;
                    }
                    f64 out_dist = (f64)along;
                    if (out_dist < 335.0 && 280.0 < out_dist) {
                        switch (w->dir) {
                        case ring_side::Far: case ring_side::Near: along = absf(w->point_120.x); break;
                        case ring_side::Right: case ring_side::Left: along = absf(w->point_120.z); break;
                        default: break;  // not reached: dir equals side here
                        }
                        if ((f64)along < 230.0) {
                            w->flags86 = w->flags86 | flags86::RunToApron;
                            weapon_release(w);
                            return 1;
                        }
                    }
                }
            }
        }
    }
    if (!(buttons & btn::CDown))
        return 0;
    if (!illegal_check(w))
        return 0;
    s32 side = ring_side::None;
    f64 x = (f64)w->point_120.x;
    if (-230.0 < x && x < 230.0) {
        f64 z = (f64)w->point_120.z;
        if (z < 335.0 && 280.0 < z)
            side = ring_side::Far;
        z = (f64)w->point_120.z;
        if (-335.0 < z && z < -280.0)
            side = ring_side::Near;
    }
    f64 z = (f64)w->point_120.z;
    if (-230.0 < z && z < 230.0) {
        x = (f64)w->point_120.x;
        if (x < 335.0 && 280.0 < x)
            side = ring_side::Right;
        x = (f64)w->point_120.x;
        if (-335.0 < x && x < -280.0)
            side = ring_side::Left;
    }
    s16 side_index = (s16)side;
    if (side_index == ring_side::None)
        return 0;
    // the side's inward angle (s32 per side at 0x800E3CA0)
    if (abs_i(angle_diff(angle, mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)side_index))) < 682) {
        w->dir = (s16)side;
        return 1;
    }
    return 0;
}

// N64 0x800B7A30: match init.
// - Seeds the match RNG (10), clears some match bytes, copies the roster words (0x8007E8B0) to A_SLOT_ROSTER.
// - Reads the global moves (file 294 to 0x8007BD78) and the four reversal tables (295-298 to 0x80064AE0 + 400
//   per slot), loads the move sets, clears every wrestler's flags_hi / flags_lo.
// - In singles (0x100): fills the empty slots (match_fill_empty_slots) and loads the move sets again.
// - Copies A_SLOT_PAD_IN to the u16s at 0x800FAF96.
void match_load() {
    u32 globals_info[4];  // sp+16 .. sp+80: file_read's info blocks
    u32 reversal_info[4][4];
    rng_seed_match(10);
    u32 roster0 = mem_u32(A_SLOT_ROSTER_IN);  // the match roster words (moves.md)
    u32 roster1 = mem_u32(0x8007E8B4u);
    u32 roster2 = mem_u32(0x8007E8B8u);
    u32 roster3 = mem_u32(0x8007E8BCu);
    mem_w16(0x800FAF8Cu, 0);  // ? unnamed match globals
    mem_w8(0x800FADCFu, 0);
    mem_w8(A_MATCH_FLAGS, 0);
    mem_w8(A_MATCH_PHASE, match_phase::Setup);
    mem_w16(A_SLOT_ROSTER, (u16)roster0);
    mem_w16(A_SLOT_ROSTER + 2, (u16)roster1);
    mem_w16(A_SLOT_ROSTER + 4, (u16)roster2);
    mem_w16(A_SLOT_ROSTER + 6, (u16)roster3);
    file_read(globals_info, 294, A_GENERIC_MOVES);         // global moves
    file_read(reversal_info[0], 295, A_BUILD_MOVE_VARIANTS);     // reversal table, slot 0
    file_read(reversal_info[1], 296, 0x80064C70u);     // slot 1
    file_read(reversal_info[2], 297, 0x80064E00u);     // slot 2
    file_read(reversal_info[3], 298, 0x80064F90u);     // slot 3
    match_load_movesets();
    u16 type_bits = (u16)(g_match_type >> 16);  // lhu, read before the flag words are cleared
    for (s32 i = 0; i < 4; i++) {
        g_wrestlers[i].flags_hi = 0;
        g_wrestlers[i].flags_lo = 0;
    }
    if (type_bits & (match_type::Singles >> 16)) {  // singles
        match_fill_empty_slots();
        match_load_movesets();
    }
    // the u32 per slot at A_SLOT_PAD_IN, kept as u16 at 0x800FAF96
    u32 pad0 = mem_u32(A_SLOT_PAD_IN);
    u32 pad1 = mem_u32(A_SLOT_PAD_IN + 4);
    u32 pad2 = mem_u32(A_SLOT_PAD_IN + 8);
    u32 pad3 = mem_u32(A_SLOT_PAD_IN + 12);
    mem_w16(A_SLOT_PAD, (u16)pad0);
    mem_w16(0x800FAF98u, (u16)pad1);
    mem_w16(0x800FAF9Au, (u16)pad2);
    mem_w16(0x800FAF9Cu, (u16)pad3);
}

// N64 0x800BA578: marks the slot's wrestler out (flags_lo 0x8000) and says whether that ends things.
// - 1 in singles or tag (0x300).
// - 0 outside a battle royal (0x400) or while the s16 at 0x800EB478 is below the one at 0x800EB474.
// - Otherwise 1 when fewer than two wrestlers are left without flags_lo 0x8000.
u8 wrestler_out_ends_match(s8 slot) {
    if ((u32)(s32)slot >= 4) RV_UNDECOMPILED("slot outside 0..3");  // the original does not check
    Wrestler *w = &g_wrestlers[slot];
    u16 type_bits = (u16)(g_match_type >> 16);  // lhu
    // flags_hi | 0 / flags_lo | 0x8000.
    w->flags_lo |= flags_lo::Out;
    if (type_bits & ((match_type::Singles | match_type::Tag) >> 16))
        return 1;
    if (!(type_bits & (match_type::Elimination >> 16)))
        return 0;
    // ? two match s16s, unnamed
    if (mem_s16(A_ENTRANT_NEXT) < mem_s16(A_ENTRANT_COUNT))
        return 0;
    s16 left = 0;
    for (s16 i = 0; i < 4; i++) {
        // flags_hi & 0 / flags_lo & 0x8000.
        if (!(g_wrestlers[i].flags_lo & flags_lo::Out))
            left++;
    }
    return left < 2 ? 1 : 0;
}

// N64 0x800BA770: resets a wrestler for a match or a run-in (No Mercy's wrestler_reset, by the callers and what it
// writes, not paired): spirit 50, slot, roster word, cleared ids; health and the five body-part bytes from the slot's
// condition record (0x8007E288, 8 bytes per slot) or, for a run-in, 255 / 50; the attribute block pointer; per-slot
// timers; regeneration, spirit, damage popups, AI, stats; anim 3641; two attribute bits into flags_lo; clears the
// slot's 87 move-use pairs.
// - Common: spirit 50, slot, +0x02 roster word, hits_taken / escape / pair_other / slot_d 0, pair_slot / pair_slot2
//   / +0x354 -1, frame_flags 0, pos.y 90.
// - Not a run-in: state / step 0, health_max / health = cond[0], +0x34C..+0x350 = cond[1], cond[4], cond[2], cond[3],
//   cond[5]; the slot's byte at 0x800FADB9 = cond[7].
// - Run-in: health_max / health 255, +0x34C..+0x350 50, 0x800FADB9[slot] 0, flags_hi &= 0x2, flags_lo &= 0x204.
// - attrs = 0x800705A0 + 64 x slot; u16 per slot: 0x800FADD2, 0x800F9B80, 0x800F9B68, 0x800FADC6 = 0, 0x800F9B78 = 30.
// - health_regen(w, 0), spirit_update(w, 0, 0), ai_strike_reach_reset, ai_state_init, tag_health_save (copies
//   health to 0x800F9848), hit_flash_clear, wrestler_restart_anim(w, 3641, 0).
// - attrs +0x38 (64-bit word) bit 0x200_00000000: flags_lo |= 0x1; bit 0x2 of its low word: flags_lo |= 0x8.
// - Zeroes 87 pairs of words at 0x8007F0E0 + 696 x slot.
void wrestler_reset(s8 slot, s16 roster_id, s16 run_in) {
    if ((u32)slot >= 4) RV_UNDECOMPILED("slot out of range");  // the original does not check
    Wrestler *w = &g_wrestlers[slot];
    w->spirit = 50;
    w->slot = (u8)slot;
    w->roster_id = roster_id;  // the roster word
    w->hits_taken = 0;
    w->escape = 0;
    w->pair_other = 0;
    w->slot_d = 0;
    w->pair_slot = -1;
    w->pair_slot2 = -1;
    w->runner_slot = -1;
    w->frame_flags = 0;
    w->pos.y = 90.0f;
    if (run_in == 0) {
        // 0x8007E288 + 8 x slot: the slot's condition record (No Mercy's A_SLOT_CONDITION): health, body parts, ...
        u32 cond = A_SLOT_CONDITION + 8u * (u32)(s32)slot;
        w->state = state::PreBell;
        w->state_step = 0;
        w->health_max = (s16)mem_u8(cond);
        w->health = (s16)mem_u8(cond);
        wf<u8>(w, 0x34C) = mem_u8(cond + 1);
        wf<u8>(w, 0x34D) = mem_u8(cond + 4);
        wf<u8>(w, 0x34E) = mem_u8(cond + 2);
        wf<u8>(w, 0x34F) = mem_u8(cond + 3);
        wf<u8>(w, 0x350) = mem_u8(cond + 5);
        mem_w8(A_WEAKEST_REGION + (u32)(s32)slot, mem_u8(cond + 7));  // 0x800FADB9: u8 per slot (No Mercy's weakest_region?)
    } else {
        w->health_max = 255;
        w->health = 255;
        wf<u8>(w, 0x34C) = 50;
        wf<u8>(w, 0x34D) = 50;
        wf<u8>(w, 0x34E) = 50;
        wf<u8>(w, 0x34F) = 50;
        wf<u8>(w, 0x350) = 50;
        mem_w8(A_WEAKEST_REGION + (u32)(s32)slot, 0);
        w->flags_hi &= flags_hi::TeamA;
        w->flags_lo &= (flags_lo::CpuControlled | flags_lo::Legal);
    }
    w->attrs = A_ATTRS + 64u * (u32)(s32)slot;  // the slot's 64-byte attribute block
    u32 slot_offset = 2u * (u32)(s32)slot;
    mem_w16(A_PINS_TAKEN + slot_offset, 0);  // u16 per slot
    mem_w16(A_PIN_KICKOUTS + slot_offset, 0);  // u16 per slot
    mem_w16(A_TKO_KNOCKDOWNS + slot_offset, 0);  // u16 per slot
    mem_w16(A_REBOUND_COUNT + slot_offset, 0);  // u16 per slot
    mem_w16(A_COMBO_METER + slot_offset, 30);  // u16 per slot
    health_regen(w, 0);
    spirit_update(w, nullptr, 0);  // a1 = 0
    ai_strike_reach_reset(slot);
    ai_state_init(slot);
    tag_health_save(slot);
    hit_flash_clear(slot);
    wrestler_restart_anim(w, 3641, 0);
    // attrs +0x38 / +0x3C: a 64-bit bit word; the asm tests both halves (the low-half mask is 0 here).
    if ((mem_u32(w->attrs + 0x38) & 0x200) || (mem_u32(w->attrs + 0x3C) & 0))
        w->flags_lo |= flags_lo::RingsideAlly;
    if ((mem_u32(w->attrs + 0x38) & 0) || (mem_u32(w->attrs + 0x3C) & 0x2))
        w->flags_lo |= flags_lo::NonWrestler;
    // 0x8007F0E0 + 696 x slot: 87 pairs of words per slot (No Mercy's stats / move-use counts?), zeroed.
    u32 base = A_MOVE_STATS + 696u * (u32)(s32)slot;
    for (s16 i = 0; i < 87; i++) {
        mem_w32(base + 8u * (u32)i, 0);
        mem_w32(base + 8u * (u32)i + 4, 0);
    }
}

// N64 0x800BFCF0: fills empty slots 2 and 3 (roster word -1 in A_SLOT_ROSTER) with a random pick from a five-entry
// roster table (slot 2: s16[5] at 0x8007060E, slot 3: s16[5] at 0x800705CE).
// - Skips slot 0's pick (and, for slot 3, slots 1's and 2's) and, when match type bit 0x1000 and the word at
//   0x80038AA8 are set, the previous pick kept at 0x8007E240 / 0x8007E244.
// - Sets flags_lo 0x22 on the filled wrestler and keeps the pick (0 becomes 1).
// - The search starts at rand_pool_next() % 5 and steps (wrapping 5 -> 0) until a pick passes or it is back at the
//   start, then takes the entry it is on.
void match_fill_empty_slots() {
    // ---- slot 2 ----
    if (mem_s16(A_SLOT_ROSTER + 4) == -1) {
        s16 roll = rand_pool_next();
        s32 i = (s32)roll % 5;  // signed, truncating (mult by 0x66666667)
        s16 start = (s16)i;
        s16 roster0 = mem_s16(A_SLOT_ROSTER);
        u16 type_bits = (u16)(g_match_type >> 16);  // lhu of the upper half
        u32 no_repeat = mem_u32(A_ENTRANT_COUNT_IN);  // word at 0x80038AA8: the "no repeat" switch?
        u32 table = 0x8007060Eu;  // s16[5]: slot 2's candidate roster words
        for (;;) {
            s16 pick = mem_s16(table + 2u * (u32)(s32)(s16)i);
            if (pick != roster0) {
                if (!(type_bits & (match_type::Championship >> 16)) || no_repeat == 0)
                    break;
                if ((s32)pick != mem_s32(0x8007E240u))  // 0x8007E240: s32, slot 2's previous pick
                    break;
            }
            s32 next = i + 1;
            i = next & -(s32)((s16)next < 5);
            if ((s16)i == start)
                break;
        }
        u16 roster = mem_u16(table + 2u * (u32)(s32)(s16)i);
        g_wrestlers[2].flags_lo |= (flags_lo::RunIn | flags_lo::FreshRunIn);
        mem_w16(A_SLOT_ROSTER + 4, roster);
        if (roster == 0)
            mem_w16(A_SLOT_ROSTER + 4, 1);
        mem_w32(0x8007E240u, (u32)(s32)mem_s16(A_SLOT_ROSTER + 4));
    }
    // ---- slot 3 ----
    if (mem_s16(A_SLOT_ROSTER + 6) == -1) {
        s16 roll = rand_pool_next();
        s32 i = (s32)roll % 5;
        s16 start = (s16)i;
        s16 roster1 = mem_s16(A_SLOT_ROSTER + 2);
        u16 type_bits = (u16)(g_match_type >> 16);
        u32 no_repeat = mem_u32(A_ENTRANT_COUNT_IN);
        u32 table = 0x800705CEu;  // s16[5]: slot 3's candidate roster words
        for (;;) {
            s16 pick = mem_s16(table + 2u * (u32)(s32)(s16)i);
            if (pick != roster1 && pick != mem_s16(A_SLOT_ROSTER + 4)) {
                if (!(type_bits & (match_type::Championship >> 16)) || no_repeat == 0)
                    break;
                if ((s32)pick != mem_s32(0x8007E244u))  // 0x8007E244: s32, slot 3's previous pick
                    break;
            }
            s32 next = i + 1;
            i = next & -(s32)((s16)next < 5);
            if ((s16)i == start)
                break;
        }
        u16 roster = mem_u16(table + 2u * (u32)(s32)(s16)i);
        g_wrestlers[3].flags_lo |= (flags_lo::RunIn | flags_lo::FreshRunIn);
        mem_w16(A_SLOT_ROSTER + 6, roster);
        if (roster == 0)
            mem_w16(A_SLOT_ROSTER + 6, 1);
        mem_w32(0x8007E244u, (u32)(s32)mem_s16(A_SLOT_ROSTER + 6));
    }
}

// N64 0x800C2870: whether the wrestler counts as "in the match" for the current match type (1) or not (0).
// - Match type bit 0x400: flags_lo 0x200.
// - Bit 0x100: counts the present wrestlers (+0x02 != -1) with flags_lo 0x200 and 0x100, or 0x2 and 0x20. With
//   flags_lo 0x1: 1 when partner_flags[0] & 0x6000 or the count is not 0. With flags_lo 0x2: 1 when flags_lo 0x20,
//   or partner_flags[0] & 0x6000, or the count. Otherwise flags_lo 0x200.
// - Bit 0x200: 1 with flags_lo 0x200, or 0x100 out of state 3 (run); else idle_check.
// - Otherwise 0.
u8 illegal_check(Wrestler *w) {
    u16 type_bits = (u16)(g_match_type >> 16);  // lhu of the upper half
    if (type_bits & (match_type::Elimination >> 16))
        return (w->flags_lo & flags_lo::Legal) ? 1 : 0;
    if (type_bits & (match_type::Singles >> 16)) {
        s32 count = 0;
        for (s16 i = 0; i < 4; i++) {
            Wrestler *other = &g_wrestlers[i];
            if (other->roster_id == -1)  // empty slot
                continue;
            u32 other_flags = other->flags_lo;
            if (other_flags & flags_lo::Legal) {
                if (other_flags & flags_lo::OnFloor)
                    count++;
            } else if (other_flags & flags_lo::RunIn) {
                if (other_flags & flags_lo::FreshRunIn)
                    count++;
            }
        }
        if (w->flags_lo & flags_lo::RingsideAlly) {
            s32 partner_bit = (w->partner_flags[0] & flags_hi::InHold) ? 1 : 0;
            if (partner_bit | ((u16)count != 0))
                return 1;
        }
        if (!(w->flags_lo & flags_lo::RunIn))
            return (w->flags_lo & flags_lo::Legal) ? 1 : 0;
        if (w->flags_lo & flags_lo::FreshRunIn)
            return 1;
        s32 partner_bit = (w->partner_flags[0] & flags_hi::InHold) ? 1 : 0;
        if (partner_bit | ((u16)count != 0))
            return 1;
        return (w->flags_lo & flags_lo::Legal) ? 1 : 0;
    }
    if (!(type_bits & (match_type::Tag >> 16)))
        return 0;
    if (w->flags_lo & flags_lo::Legal)
        return 1;
    if (w->flags_lo & flags_lo::OnFloor) {
        if (w->state != state::Running)  // run
            return 1;
    }
    if ((u8)idle_check(w) != 0)
        return 1;
    return 0;
}

// N64 0x800C2B8C: refreshes a wrestler's 19 joint radii (f32 at 0x800FADE0 + 92 x slot, entries 1-19): half the
// larger of the joint's x and z extents (model block 0x80070C40 + 2852 x slot, 124-byte joint records, +0x30 - +0x3C
// and +0x38 - +0x44), scaled by the f32 table at 0x800E3AC0.
void wrestler_bbox(Wrestler *w) {
    s32 slot = (s8)w->slot;
    u32 radii = A_JOINT_RADIUS + 92u * (u32)slot;  // f32[23] per slot
    for (s16 j = 1; j < 20; j++) {
        u32 joint = A_MODELS + 2852u * (u32)slot + 124u * (u32)(s32)j;
        f32 extent_x = absf(mem_f32(joint + 0x30) - mem_f32(joint + 0x3C));
        f32 extent_z = absf(mem_f32(joint + 0x38) - mem_f32(joint + 0x44));
        f64 larger;
        if (extent_z < extent_x)  // c.lt.s
            larger = (f64)extent_x;
        else
            larger = (f64)extent_z;
        mem_wf32(radii + 4u * (u32)(s32)j, (f32)(larger * 0.5));  // f64 0.5 at 0x800E5920
        f32 scaled = mem_f32(radii + 4u * (u32)(s32)j) * mem_f32(0x800E3AC0u + 4u * (u32)(s32)j);
        mem_wf32(radii + 4u * (u32)(s32)j, scaled);
    }
}

// N64 0x800C3A78: applies a strike hit from w to defender d with hit bits `hit_bits` and picks d's reaction:
// blocks, counters and the hit-reaction state 0x28 (with reaction bits in hit_flags) or 0x2F (knocked back).
// - d with flags_hi 0x6000 and not 0x04000000: nothing.
// - w->hits_taken = 0; d->pair_other = w's slot; d->opponent = w's slot unless w's partner is d; d->hit_flags =
//   hit_bits; weapon_release(d); relative_facing(w, d); w's +0x39B (0-5) adds hit_flags 0x1/0x2/0x4 << 28.
// - By d's state:
//   - 0x14 (corner slump) with frame_flags 0x1: hit_flags 0x2000.
//   - 0x17 (taunt): spirit -10.
//   - 0x2D-0x2F: timed_press_check(d, 0, 0, 2) and strike_counter_check: done.
//   - 0x40 (block): unless flags_lo 0x9, count_timer < 3 and strike_counter_check: done; else unless hit_flags
//     0x600 or flags_lo 0x08000000: state 0x41 (block hit), done.
//   - 0x41: unless flags_lo 0x9, hit_flags 0x600 or flags_lo 0x08000000: done.
// - move_use_count(w).
// - d with flags_lo 0x80: picks a reaction bit (0x400000 / 0x800000 / 0x1000000) from hit_flags and chance_check,
//   then state 0x28.
// - Else move_aftermath_check(w, d, 0) ends it; d's hits_taken + 1 (to 4 at most); hits_taken_decay(d, 0); derived
//   hit_flags bits; then state 0x28, or a weighted random pick (tables at 0x800E3B14 .. 0x800E3BFC by hit_flags,
//   flags_lo 0x100000, state and d's effective health band from 0x800E3B1C) of a reaction: 0x8000, knocked back
//   (0x10000, state 0x2F), 0x20000 / 0x80000, or none, then state 0x28.
void strike_land(Wrestler *w, Wrestler *d, u32 hit_bits) {
    if ((d->flags_hi & flags_hi::InHold) || (d->flags_lo & 0)) {
        if (!(d->flags_hi & flags_hi::RearLift) && !(d->flags_lo & 0))
            return;
    }
    w->hits_taken = 0;
    d->pair_other = (s8)w->slot;
    if (w->partner != (s8)d->slot)
        d->opponent = (s8)w->slot;
    d->hit_flags = hit_bits;
    weapon_release(d);
    relative_facing(w, d);
    switch ((u32)(s32)(s8)w->move_params[15]) {  // move_params[0xF]: the strike's height class?
    case 0:
    case 1:
        d->hit_flags |= hit_flags::Reaction01;
        break;
    case 2:
    case 5:
        d->hit_flags |= hit_flags::Reaction2;
        break;
    case 3:
    case 4:
        d->hit_flags |= hit_flags::Reaction3;
        break;
    default:
        break;
    }
    switch ((u32)(s32)(s16)(d->state - state::SlumpedInCorner)) {
    case state::SlumpedInCorner - state::SlumpedInCorner:  // 0x14: corner slump
        if (d->frame_flags & frame_flags::CornerSlumped)
            d->hit_flags |= hit_flags::CornerSlumped;
        break;
    case state::Taunt - state::SlumpedInCorner:  // 0x17: taunt
        wrestler_add_spirit(d, -10);
        break;
    case state::Dazed - state::SlumpedInCorner:  // 0x2D: dazed
    case state::OffBalance - state::SlumpedInCorner:  // 0x2E: off balance
    case state::KnockedBack - state::SlumpedInCorner:  // 0x2F: knocked back
        if (timed_press_check(d, 0, 0, 2)) {
            if ((u8)strike_counter_check(d, w) != 0)
                return;
        }
        break;
    case state::Blocking - state::SlumpedInCorner:  // 0x40: block
        if ((d->flags_hi & 0) || (d->flags_lo & flags_lo::Noncombatant))
            break;
        if ((s16)d->count_timer < 3) {  // lh
            if ((u8)strike_counter_check(d, w) != 0)
                return;
        }
        if (d->hit_flags & (hit_flags::WeaponSwing | hit_flags::RunningWeapon))
            break;
        if ((d->flags_hi & 0) || (d->flags_lo & flags_lo::FromBehind))
            break;
        wrestler_set_state_now(d, state::BlockHit);  // 0x41: block hit
        return;
    case state::BlockHit - state::SlumpedInCorner: {  // 0x41: block hit
        u32 defender_flags = d->flags_lo;
        if (defender_flags & flags_lo::Noncombatant)
            break;
        if (d->hit_flags & (hit_flags::WeaponSwing | hit_flags::RunningWeapon))
            break;
        if (!(defender_flags & flags_lo::FromBehind))
            return;
        break;
    }
    default:
        break;
    }
    move_use_count(w);
    if ((d->flags_hi & 0) || (d->flags_lo & flags_lo::OnApron)) {
        u32 reaction = 0;
        if (d->hit_flags & hit_flags::Weak)
            reaction = chance_check(700) ? hit_flags::ApronFall : hit_flags::OffApron;
        if (d->hit_flags & (hit_flags::ApronIntoRing | hit_flags::ApronToFloor | hit_flags::ApronAlong))
            reaction = chance_check(800) ? hit_flags::ApronFall : hit_flags::OffApron;
        u32 hit_now = d->hit_flags;
        if (hit_now & (hit_flags::Strong | hit_flags::AtRunner | hit_flags::WeaponSwing | hit_flags::RunningWeapon))
            reaction = hit_flags::OffApron;
        if (hit_now & (hit_flags::ShoulderBlock | hit_flags::RunningAtWhippedOrSlumped))
            reaction = hit_flags::OffApronByRunner;
        if (hit_now & hit_flags::GetupAttack)
            reaction = hit_flags::OffApron;
        if (reaction == 0)
            reaction = hit_flags::OffApron;
        d->hit_flags = hit_now | reaction;
        wrestler_set_state_free_now(d, state::KnockedDown);  // 0x28
        return;
    }
    if ((u8)move_aftermath_check(w, d, 0) != 0)
        return;
    d->hits_taken = (u8)(d->hits_taken + 1);
    if (!((s8)d->hits_taken < 5))
        d->hits_taken = 4;
    hits_taken_decay(d, 0);
    u32 hit_now = d->hit_flags;
    if ((hit_now & (hit_flags::CornerSlumped | hit_flags::RunningAtWhippedOrSlumped)) == (hit_flags::CornerSlumped | hit_flags::RunningAtWhippedOrSlumped)) {
        d->hit_flags |= hit_flags::CornerRunHit;
        hit_now = d->hit_flags;
    }
    if ((hit_now & (hit_flags::FromBehind | hit_flags::ShoulderBlock)) == hit_flags::ShoulderBlock)
        d->hit_flags = hit_now | hit_flags::RunningStrikeFront;
    hit_now = d->hit_flags;
    if (hit_now & hit_flags::AtCornerSlump) {
        if (d->frame_flags & frame_flags::CornerSlumped)
            d->hit_flags = hit_now | hit_flags::CornerStrike;
        else
            d->hit_flags = (hit_now & (u32)~hit_flags::AtCornerSlump) | hit_flags::Weak;
    }
    hit_now = d->hit_flags;
    if ((hit_now & (hit_flags::FromBehind | hit_flags::CornerSlumped | hit_flags::RunningWeapon)) == hit_flags::RunningWeapon) {
        d->hit_flags |= hit_flags::RunningWeaponFront;
        hit_now = d->hit_flags;
    }
    if (hit_now & (hit_flags::CornerStrike | hit_flags::CornerRunHit)) {
        wrestler_set_state_free_now(d, state::KnockedDown);  // 0x28
        return;
    }
    if (hit_now & hit_flags::CornerSlumped) {
        d->hit_flags = hit_now | hit_flags::CornerKnockdown;
        wrestler_set_state_free_now(d, state::KnockedDown);
        return;
    }
    if (hit_now & (hit_flags::RunningWeaponFront | hit_flags::RunningStrikeFront)) {
        wrestler_set_state_free_now(d, state::KnockedDown);
        return;
    }
    if (hit_now & (hit_flags::RunningWeapon | hit_flags::GetupAttack | hit_flags::ShoulderBlock | hit_flags::RunningAtWhippedOrSlumped)) {
        if ((hit_now & hit_flags::GetupAttack) && w->anim_id == 6533)
            d->hit_flags = hit_now | hit_flags::MoveReaction;
        else
            d->hit_flags = d->hit_flags | hit_flags::KnockedDown;
        wrestler_set_state_free_now(d, state::KnockedDown);
        return;
    }
    // d's effective health band: the first of the s16 thresholds at 0x800E3B1C it is not below (4: none).
    s16 health = wrestler_health_eff(d);
    s16 band = 0;
    while (health < mem_s16(0x800E3B1Cu + 2u * (u32)(s32)band)) {
        band = (s16)(band + 1);
        if (!(band < 4))
            break;
    }
    // The weight table (s16 weights for reaction 0, 1, 2, ...): picked by hit_flags, flags_lo 0x100000 and state.
    u32 table_hit = d->hit_flags;
    u32 table;
    if (table_hit & hit_flags::ApronToFloor) {
        table = 0x800E3BFCu + 4u * (u32)(s32)band;
    } else if ((d->flags_hi & 0) || (d->flags_lo & flags_lo::Running)) {
        if (table_hit & (hit_flags::Strong | hit_flags::WeaponSwing))
            table = 0x800E3B8Cu + 4u * (u32)(s32)band;
        else if (table_hit & hit_flags::AtRunner)
            table = 0x800E3B9Cu;
        else if (table_hit & hit_flags::Weak)
            table = 0x800E3B7Cu + 4u * (u32)(s32)band;
        else
            table = 0x800E3BA0u;
    } else if (d->state == state::OffBalance) {  // 0x2E: off balance
        if (table_hit & (hit_flags::Strong | hit_flags::WeaponSwing))
            table = 0x800E3BB4u + 4u * (u32)(s32)band;
        else if (table_hit & hit_flags::AtRunner)
            table = 0x800E3BC4u;
        else if (table_hit & hit_flags::Weak)
            table = 0x800E3BA4u + 4u * (u32)(s32)band;
        else
            table = 0x800E3BC8u;
    } else if (d->state == state::Dazed) {  // 0x2D: dazed
        if (table_hit & (hit_flags::Strong | hit_flags::WeaponSwing))
            table = 0x800E3BE4u + 4u * (u32)(s32)band;
        else if (table_hit & hit_flags::AtRunner)
            table = 0x800E3BF4u;
        else if (table_hit & hit_flags::Weak)
            table = 0x800E3BCCu + 6u * (u32)(s32)band;  // ? stride 6 here, 4 elsewhere
        else
            table = 0x800E3BF8u;
    } else {
        if (table_hit & (hit_flags::Strong | hit_flags::WeaponSwing))
            table = 0x800E3B64u + 4u * (u32)(s32)band;
        else if (table_hit & hit_flags::AtRunner)
            table = 0x800E3B74u;
        else if (table_hit & hit_flags::Weak)
            table = 0x800E3B14u + 4u * (u32)(s32)band + 16u * (u32)(s32)(s8)d->hits_taken;  // lb: by hits taken too
        else
            table = 0x800E3B78u;
    }
    // Weighted pick: walk the weights (up to 4), subtracting each from the roll while the weight is below it.
    s32 roll = rand_pool_next();
    s32 k = 0;
    for (;;) {
        s16 weight = mem_s16(table + 2u * (u32)(s32)(s16)k);
        if (!(weight < (s16)roll))
            break;
        k = k + 1;
        roll = roll - weight;
        if (!((s16)k < 4))
            break;
    }
    hit_now = d->hit_flags;
    if (hit_now & (hit_flags::Strong | hit_flags::AtRunner | hit_flags::WeaponSwing))
        k = k + 1;
    s16 pick = (s16)k;
    if (pick == 1) {
        d->hit_flags = hit_now | hit_flags::KnockedBack;
        wrestler_set_state_free_now(d, state::KnockedBack);  // 0x2F: knocked back
        return;
    }
    if (pick < 2) {
        if (pick == 0)
            d->hit_flags = hit_now | hit_flags::MoveReaction;
        wrestler_set_state_free_now(d, state::KnockedDown);  // 0x28
        return;
    }
    if (pick == 2) {
        if ((hit_now & (hit_flags::FromBehind | hit_flags::Strong)) != hit_flags::Strong)
            d->hit_flags = hit_now | hit_flags::KnockedDown;
        else
            d->hit_flags = hit_now | hit_flags::StrongStrikeFall;
    }
    wrestler_set_state_free_now(d, state::KnockedDown);  // 0x28
}

// N64 0x800CEAE0: whether the midpoint (x/z) of two of w's joint points (+0xEC and +0x16C) touches
// target: within target's joint radius 3 + 10 of target's point +0x8C, or within 0.8 x radius 1 + 10 of
// target->point_120.
u8 grapple_hand_reach(Wrestler *w, Wrestler *target) {
    Vec3 mid;  // sp+16
    f32 joint7_x = w->joints[7].x;
    mid.x = (f32)((f64)(w->joints[15].x - joint7_x) * 0.5 + (f64)joint7_x);  // f64 0.5 at 0x800E6A10
    f32 joint7_z = w->joints[7].z;
    mid.z = (f32)((f64)(w->joints[15].z - joint7_z) * 0.5 + (f64)joint7_z);
    mid.y = 0.0f;  // ? the original leaves sp+20 unset; point_in_reach reads x and z only
    u32 radii = A_JOINT_RADIUS + 92u * (u32)(s32)(s8)target->slot;  // target's joint radii (wrestler_bbox)
    f32 reach = (f32)((f64)mem_f32(radii + 0xC) + 10.0);  // f64 10.0 at 0x800E6A18
    if (point_in_reach(&mid, (const Vec3 *)&wf<f32>(target, 0x8C), reach, nullptr))
        return 1;
    reach = (f32)((f64)mem_f32(radii + 0x4) * 0.8 + 10.0);  // f64 0.8 at 0x800E6A20
    return point_in_reach(&mid, &target->point_120, reach, nullptr) != 0 ? 1 : 0;
}

// N64 0x800D00FC: the grapple-input step of a holding wrestler w against o: by w's
// hold flags (flags78) and the d-pad / button bits `dpad`, sets a move (wrestler_start_move) or a pair state.
// Returns 0 (move set or nothing), 1 (pair state set), 2 (no input taken), 3 (grapple_reversal_start turned it into a
// reversal).
// - flags78 0x40: dpad 0x8 -> pair states 116 / 117; 0x20 -> 114 / 115.
// - flags78 0x300: with 0x200000 a move 126 / 130 (by 0x100); dpad 0xC000 a move 124/125 or 128/129 (by 0x100 and
//   0x2), then the reversal check, then (move bits 0x1800 and flags_lo 0x80) pair states 77 / 78; dpad 0x4 pair
//   states 13 / 14 or 15 / 16.
// - flags78 0x80: with 0x200000 move 110; dpad 0xC000 a move 90 / 95 / 100 / 105, then the reversal check.
// - dpad 0x4 without flags78 0x300 / 0x40: pair states 11 / 12.
// - flags78 0x400: 0x200003 -> moves 58 / 65; 0x1 with both 0xC000 bits on an o without flags_lo 0x9 -> moves 60 /
//   67 (slot argument o's); attrs +0x3C bit 0x1 with flags78 & 0x42 == 2 and dpad 0x4000 -> pair states 75 / 76;
//   else dpad 0xC000 a move from the u16 tables at 0x800E3C38 (flags78 0x40) or 0x800E3C20, then move bits 0x1800
//   with flags_lo 0x40 -> reversal check, else pair states 77 / 78; move bits 0x1800 without -> that move + 5.
s16 lockup_input(Wrestler *w, Wrestler *o, u16 dpad) {
    if (w->flags78 & flags78::Rear) {
        if (dpad & btn::CUp) {
            wrestler_pair_set_state_move(w, state::CarryAttacker, o, state::CarryDefender);
            return 1;
        }
        if (dpad & btn::L) {
            wrestler_pair_set_state_move(w, state::RearLiftAttacker, o, state::RearLiftDefender);
            return 1;
        }
    }
    u32 hold_flags = w->flags78;
    if (hold_flags & flags78::AcrossRopes) {
        if (hold_flags & flags78::FinisherCalled) {
            s16 move = (hold_flags & flags78::DefenderOnApron) ? 126 : 130;
            wrestler_start_move(w, (s8)w->slot, move);
            return 0;
        }
        if (dpad & (btn::A | btn::B)) {
            s16 move;
            if (hold_flags & flags78::DefenderOnApron)
                move = (s16)(((hold_flags & flags78::Strong) ? 0x7D : 0) | 0x7C);
            else
                move = (s16)(((hold_flags & flags78::Strong) ? 0x81 : 0) | 0x80);
            wrestler_start_move(w, (s8)w->slot, move);
            move_stat_count(w, 0);
            if (grapple_reversal_start(w, o))
                return 3;
            if (!(w->move & 0x1800))
                return 0;
            if ((w->flags_hi & 0) || (w->flags_lo & flags_lo::OnApron)) {
                wrestler_pair_set_state_move(w, state::MoveFollowUpWalkAttacker, o, state::MoveFollowUpDefender);
                return 1;
            }
            return 0;
        }
        if (dpad & btn::CDown) {
            if (hold_flags & flags78::DefenderOnApron)
                wrestler_pair_set_state_move(w, state::RopesLockupPushFromRingAttacker, o,
                                             state::RopesLockupPushFromRingDefender);
            else
                wrestler_pair_set_state_move(w, state::RopesLockupPushFromApronAttacker, o,
                                             state::RopesLockupPushFromApronDefender);
            return 1;
        }
        hold_flags = w->flags78;
    }
    if (hold_flags & flags78::CornerSlumped) {
        if (hold_flags & flags78::FinisherCalled) {
            wrestler_start_move(w, (s8)w->slot, 110);
            move_stat_count(w, 0);
            return 0;
        }
        if (dpad & (btn::A | btn::B)) {
            s16 move;
            if (hold_flags & flags78::Strong)
                move = (dpad & btn::A) ? 100 : 105;
            else
                move = (dpad & btn::A) ? 90 : 95;  // (-(no 0x8000) & 0x5F) | 0x5A
            wrestler_start_move(w, (s8)w->slot, move);
            move_stat_count(w, 0);
            return grapple_reversal_start(w, o) ? 3 : 0;
        }
    }
    if (dpad & btn::CDown) {
        u32 whip_flags = w->flags78;
        if (!(whip_flags & flags78::AcrossRopes) && !(whip_flags & flags78::Rear)) {
            wrestler_pair_set_state_move(w, state::IrishWhipAttacker, o, state::IrishWhipRunner);
            return 1;
        }
    }
    u32 lockup_flags = w->flags78;
    if (!(lockup_flags & flags78::Lockup))
        return 2;
    if ((lockup_flags & (flags78::FinisherCalled | flags78::Strong | flags78::FinisherMode)) == (flags78::FinisherCalled | flags78::Strong | flags78::FinisherMode)) {
        s16 move = (lockup_flags & flags78::Rear) ? 65 : 58;
        wrestler_start_move(w, (s8)w->slot, move);
        move_stat_count(w, 0);
        return 0;
    }
    if ((lockup_flags & flags78::FinisherMode) && (dpad & (btn::A | btn::B)) == (btn::A | btn::B) && !((o->flags_hi & 0) || (o->flags_lo & flags_lo::Noncombatant))) {
        s16 move = (lockup_flags & flags78::Rear) ? 67 : 60;
        wrestler_start_move(w, (s8)o->slot, move);  // lb 0(o): o's slot
        move_stat_count(w, 0);
        return 0;
    }
    // attrs +0x38 / +0x3C: a 64-bit bit word; bit 0x1 of the low half.
    if ((mem_u32(w->attrs + 0x38) & 0) || (mem_u32(w->attrs + 0x3C) & 0x1)) {
        if ((w->flags78 & (flags78::Rear | flags78::Strong)) == flags78::Strong && (dpad & btn::B)) {
            wrestler_pair_set_state_move(w, state::StrikeExchangeAttacker, o, state::StrikeExchangeDefender);
            return 1;
        }
    }
    if (!(dpad & (btn::A | btn::B)))
        return 2;
    u32 table_flags = w->flags78;
    u32 entry;
    if (table_flags & flags78::Rear) {
        // u16 [2][2][2] at 0x800E3C38: by flags78 0x2, no 0x8000, any of 0xF00.
        entry = 0x800E3C38u + ((table_flags << 2) & 0x8) + ((dpad & btn::A) == 0 ? 4u : 0u) + ((dpad & btn::DPad) != 0 ? 2u : 0u);
    } else {
        // u16 [2][2][3] at 0x800E3C20: by flags78 0x2, no 0x8000, then 0x800 -> 1, else dpad bit 0x400 -> 2, else 0.
        u32 row = (table_flags >> 1) & 0x1;
        u32 without_a = (dpad & btn::A) == 0 ? 1u : 0u;
        u32 column = (dpad & btn::DUp) ? 1u : (((u32)dpad >> 9) & 0x2);
        entry = 0x800E3C20u + row * 12u + without_a * 6u + column * 2u;
    }
    u16 move = mem_u16(entry);
    wrestler_start_move(w, (s8)w->slot, (s16)move);
    if (w->move & 0x1800) {
        if ((w->flags_hi & 0) || (w->flags_lo & flags_lo::InRing)) {
            move_stat_count(w, 0);
            if (grapple_reversal_start(w, o))
                return 3;
            wrestler_pair_set_state_move(w, state::MoveFollowUpWalkAttacker, o, state::MoveFollowUpDefender);
            return 1;
        }
        wrestler_start_move(w, (s8)w->slot, (s16)(move + 5));
    }
    move_stat_count(w, 0);
    if (grapple_reversal_start(w, o))
        return 3;
    return 0;
}

// N64 0x800D05E4: the reversal check after w set a grapple move on o: when o has flags_lo 0x02000000 and
// w's move has bit 0x1, o takes the move over.
// - flags78 0x400 with 0x40: o's move 68, or 69 with flags78 0x2 (o's flags78 then set to 2).
// - flags78 0x400 without 0x40, or 0x80: o gets flags_lo 0x01000000 and a move from
//   move_anim_offset(w, o) in w's slot, return 0.
// - Else 127 (0x100) / 131 (0x200) / w->stat_category (neither).
// - The taken-over move is started with move_stat_count(o, 0) and returns 1.
u8 grapple_reversal_start(Wrestler *w, Wrestler *o) {
    u32 o_hi = o->flags_hi;
    u32 o_lo = o->flags_lo;
    if (!((o_hi & 0) || (o_lo & flags_lo::LockupReversal)))
        return 0;
    if (!(w->move & 0x1))
        return 0;
    u32 hold_flags = w->flags78;
    s16 move = 0;
    bool take_over;
    if (hold_flags & flags78::Lockup) {
        if (hold_flags & flags78::Rear) {
            if (hold_flags & flags78::Strong) {
                move = 69;
                o->flags78 = flags78::Strong;
            } else {
                move = 68;
            }
            take_over = true;
        } else {
            take_over = false;
        }
    } else if (hold_flags & flags78::CornerSlumped) {
        take_over = false;
    } else {
        // With neither 0x100 nor 0x200 the original passes whatever a2 holds on entry (not an argument). Its only
        // caller, lockup_input, always calls move_stat_count(w, 0) just before; that is a leaf whose last a2 is the
        // value it stores (sh) to w->stat_category (+0x388), and nothing in between touches a2 or that field.
        move = w->stat_category;
        if (hold_flags & flags78::DefenderOnApron)
            move = 127;
        if (hold_flags & flags78::AttackerOnApron)
            move = 131;
        take_over = true;
    }
    if (!take_over) {
        o->flags_hi = o_hi | 0;
        o->flags_lo = o_lo | flags_lo::MoveReversal;
        s16 reversal_move = move_anim_offset(w, o);
        wrestler_start_move(o, (s8)w->slot, reversal_move);
        return 0;
    }
    wrestler_start_move(o, (s8)o->slot, move);
    move_stat_count(o, 0);
    return 1;
}

// N64 0x800D24C8: whether w, on the floor, can reach o in the ring along `angle`: w must be on the
// floor (flags_lo 0x100), o in the ring (flags_lo 0x40), w's facing within 1024 of angle, and w's
// point_120 inside -320 < x < 320 and -320 < z < 320 (f64 compares). 1 if so, else 0.
u8 floor_reach_into_ring(Wrestler *w, Wrestler *o, s32 angle) {
    if (!(w->flags_lo & flags_lo::OnFloor))  // on the floor (flags_hi & 0 is tested too)
        return 0;
    if (!(o->flags_lo & flags_lo::InRing))  // in the ring
        return 0;
    if (abs_i(angle_diff(angle, w->facing)) >= 1024)
        return 0;
    f64 x = (f64)w->point_120.x;
    if (!(-320.0 < x))
        return 0;
    if (!(x < 320.0))
        return 0;
    f64 z = (f64)w->point_120.z;
    if (!(-320.0 < z))
        return 0;
    if (z < 320.0)
        return 1;
    return 0;
}

// N64 0x800D3CCC: how a and b face each other. The angle from a to b (from the xz offset of their
// point_120, atan2f_n64 scaled by 4096 / 2pi) against a's facing gives bit 1 (within 1024) or 2;
// the opposite angle against b's facing gives bit 4 (within 1024) or 8.
// - The xz distance is computed (sqrtf) and stored in a stack record with dx, dz and the angle, but
//   only the angle is read back.
u16 relative_position(Wrestler *a, Wrestler *b) {
    f32 dx = b->point_120.x - a->point_120.x;
    f32 dz = b->point_120.z - a->point_120.z;
    f32 dist = sqrtf_n64(dx * dx + dz * dz);  // stored at sp+36, never read
    (void)dist;
    s32 angle = (s32)((f64)atan2f_n64(dx, dz) * 651.8986469044033);  // trunc.w.d
    u16 bits = 0;
    // a's facing against the angle to b, wrapped into -2048..2048
    s32 diff = a->facing - angle;
    s32 magnitude = diff < 0 ? -diff : diff;
    if (!(magnitude < 2049)) {
        if (diff >= 0)
            diff -= 4096;
        else
            diff += 4096;
    }
    magnitude = diff < 0 ? -diff : diff;
    if (magnitude < 1025)
        bits |= 0x1;
    else
        bits |= 0x2;
    // the opposite angle (angle + 2048 as a signed 12-bit value) against b's facing
    s32 back_angle = angle + 2048;
    s32 back_wrapped = back_angle & 0xFFF;
    if (back_angle & 0x800)
        back_wrapped |= -4096;
    diff = b->facing - back_wrapped;
    magnitude = diff < 0 ? -diff : diff;
    if (!(magnitude < 2049)) {
        if (diff >= 0)
            diff -= 4096;
        else
            diff += 4096;
    }
    magnitude = diff < 0 ? -diff : diff;
    if (magnitude < 1025)
        bits |= 0x4;
    else
        bits |= 0x8;
    return (u16)(bits & 0xFFFF);
}

// N64 0x800D9234: remembers the slot's health in the per-slot s16 table at 0x800F9848 (the health the
// wrestler had when tagged in, No Mercy's tag_health; rv_ai.cpp reads it).
void tag_health_save(s8 slot) {
    if ((u32)(s32)slot >= 4)
        RV_UNDECOMPILED("slot out of range");  // the original does not check the slot
    // ? the original leaves the health (lhu, u16) in v0 on return
    mem_w16(A_TAG_HEALTH + 2u * (u32)(s32)slot, (u16)g_wrestlers[slot].health);
}

// N64 0x800DA9C0: the animation w plays against o, chosen by where o is and what o is doing
// (209-217, 232 / 233; otherwise dive_move_standard's 209 / 210).
// - o in state 117 at step 0-2: 233 if o is on the floor, else 232.
// - o in the ring (flags_lo 0x40):
//   - o flags_lo 0x400000: 213 unless w's header trait word +0x3C has 0x40000000; then 215 if w's
//     flags_lo 0x80000 (SPECIAL), else 214.
//   - o flags_hi 0x6000 and o's state 56 / 57: 213; states 60-63: 213 unless the move (o's own when
//     o's flags_hi 0x2000, else o's opponent's) has 0x800000.
//   - otherwise dive_move_standard(w).
// - Else: o on the apron (0x80): 216; o not on the floor (0x100): 209; o flags_hi 0x6000: states
//   56 / 57 217, states 60-63 217 or (move 0x800000) 216, other states 216; else 217 if o's flags_lo
//   0x400000, else 216.
s16 turnbuckle_dive_move(Wrestler *w, Wrestler *o) {
    if (o->state == state::CarryDefender && o->state_step < 3)
        return (o->flags_lo & flags_lo::OnFloor) ? 233 : 232;  // (flags_hi & 0 is tested too)
    if (o->flags_lo & flags_lo::InRing) {  // o in the ring
        if (o->flags_lo & flags_lo::Down) {
            // w's 64-byte header (N64 pointer): trait words at +0x38 / +0x3C (+0x38 & 0 is tested too)
            if (!(mem_u32(w->attrs + 0x3C) & 0x40000000))
                return 213;
            return (w->flags_lo & flags_lo::FinisherMode) ? 215 : 214;
        }
        if (o->flags_hi & flags_hi::InHold) {
            s16 index = (s16)(o->state - state::PinAttacker);  // jump table 0x800E7120, 60 entries
            if ((u32)(s32)index < 60) {
                switch (index) {
                case state::PinAttacker - state::PinAttacker:
                case state::PinDefender - state::PinAttacker:  // states 56, 57
                    return 213;
                case state::GroundHoldAttacker - state::PinAttacker:
                case state::GroundHoldDefender - state::PinAttacker:
                case state::PinFromMoveAttacker - state::PinAttacker:
                case state::PinFromMoveDefender - state::PinAttacker: {  // states 60-63
                    u32 move;
                    if (o->flags_hi & flags_hi::Holding) {
                        move = o->move;
                    } else {
                        if ((u32)(s32)o->opponent >= 4)
                            RV_UNDECOMPILED("opponent out of range");  // the original does not check it
                        move = g_wrestlers[o->opponent].move;
                    }
                    if (!(move & 0x800000))
                        return 213;
                    break;
                }
                default:
                    break;
                }
            }
        }
        return dive_move_standard(w);
    }
    if (o->flags_lo & flags_lo::OnApron)  // o on the apron
        return 216;
    if (!(o->flags_lo & flags_lo::OnFloor))  // o not on the floor
        return 209;
    if (o->flags_hi & flags_hi::InHold) {
        s16 index = (s16)(o->state - state::PinAttacker);  // jump table 0x800E7210, 60 entries
        if ((u32)(s32)index >= 60)
            return 216;
        switch (index) {
        case state::PinAttacker - state::PinAttacker:
        case state::PinDefender - state::PinAttacker:  // states 56, 57
            return 217;
        case state::GroundHoldAttacker - state::PinAttacker:
        case state::GroundHoldDefender - state::PinAttacker:
        case state::PinFromMoveAttacker - state::PinAttacker:
        case state::PinFromMoveDefender - state::PinAttacker: {  // states 60-63
            u32 move;
            if (o->flags_hi & flags_hi::Holding) {
                move = o->move;
            } else {
                if ((u32)(s32)o->opponent >= 4)
                    RV_UNDECOMPILED("opponent out of range");  // the original does not check it
                move = g_wrestlers[o->opponent].move;
            }
            return (move & 0x800000) ? 216 : 217;
        }
        default:
            return 216;
        }
    }
    return (o->flags_lo & flags_lo::Down) ? 217 : 216;
}

// N64 0x800DFDD4: with button 0x8000 pressed, starts w's action against o from the hit record at rec
// (N64 address: +4 f32 distance, +12 s32 angle). Returns 1 when it handled the press, 0 without the
// button.
// - Clears flags_hi 0x200; without buttons 0x8000 returns 0. Clears flags_hi 0x1000000.
// - input_stir (pick o up) succeeds: weapon_release, 1.
// - In state 23: flags_hi |= 0x200.
// - Without flags_lo 0x9: state 68, 1.
// - weapon_release; grapple_floor_reach: state 68 at step 4, 1.
// - flags_hi |= 0x1000000. Not on the apron: state 30. On the apron: by ring_zone, the button tables
//   at 0x800E3CD8 (state 27) / 0x800E3CD0 (state 28); else o in the ring 27, o on the floor 28; else o
//   on the apron: flags_hi 0x80 set when w's facing is not past the record's angle, state 29;
//   otherwise 1 with no new state.
// No Mercy: input_a (0x8013E798). There:
// - The cage-top dive (0xCF) and the weapon drop (0x8B) come first, and input_stir runs before the A
//   test (it reads the buttons itself).
// - No strike for a wrestler who cannot grapple, no reach from the floor and no apron strikes here.
// (Until 2026-12-20 an old call-graph match paired No Mercy's input_a with taunt_stir_check, 0x800A7828.)
u8 input_a(Wrestler *w, Wrestler *o, u16 buttons, u32 rec) {
    w->flags_hi &= (u32)~flags_hi::FromTaunt;
    if (!(buttons & btn::A))
        return 0;
    w->flags_hi &= (u32)~flags_hi::StrikeFromA;
    if (input_stir(w, o, buttons, mem_f32(rec + 4))) {
        weapon_release(w);
        return 1;
    }
    if (w->state == state::Taunt)
        w->flags_hi |= flags_hi::FromTaunt;
    if (!(w->flags_lo & flags_lo::Noncombatant)) {  // (flags_hi & 0 is tested too)
        wrestler_set_state_now(w, state::GrappleAttempt);
        return 1;
    }
    weapon_release(w);
    if (grapple_floor_reach(w, o, rec)) {
        wrestler_set_state_now(w, state::GrappleAttempt);
        w->state_step = 4;
        return 1;
    }
    w->flags_hi |= flags_hi::StrikeFromA;
    if (!(w->flags_lo & flags_lo::OnApron)) {  // not on the apron
        wrestler_set_state_now(w, state::Strike);
        return 1;
    }
    s32 new_state;
    // u16 tables of button masks indexed by ring_zone (s16, not checked)
    u32 zone_offset = 2u * (u32)(s32)w->ring_zone;
    if (mem_u16(A_SIDE_IN_DPAD + zone_offset) & buttons) {
        new_state = state::ApronStrikeIntoRing;
    } else if (mem_u16(A_SIDE_DPAD + zone_offset) & buttons) {
        new_state = state::ApronStrikeDownToFloor;
    } else if (o->flags_lo & flags_lo::InRing) {  // o in the ring
        new_state = state::ApronStrikeIntoRing;
    } else if (o->flags_lo & flags_lo::OnFloor) {  // o on the floor
        new_state = state::ApronStrikeDownToFloor;
    } else if (!(o->flags_lo & flags_lo::OnApron)) {  // o not on the apron
        return 1;
    } else {
        w->flags_hi &= (u32)~flags_hi::CounterClockwise;
        if (angle_diff(w->facing, mem_s32(rec + 12)) <= 0)
            w->flags_hi |= flags_hi::CounterClockwise;
        new_state = state::ApronStrikeAlongApron;
    }
    wrestler_set_state_now(w, new_state);
    return 1;
}

// N64 0x800E0088: w picks o up off the mat. Returns 1 when it did, otherwise 0.
// - Needs: o not in flags_hi 0x10, o lying (flags_lo 0x400000), `dist` under lying_body_dist + 100,
//   both in the ring or both on the floor (flags_lo 0x140 in common), and, when w has flags_lo 0x9,
//   one of buttons 0xF00.
// - Then wrestler_pair_set_state_move(w 58, o 59), ground_side 0 (16 with buttons 0xC000 both and w's
//   flags_lo 0x80000), 1.
u8 input_stir(Wrestler *w, Wrestler *o, u16 buttons, f32 dist) {
    if (o->flags_hi & flags_hi::Busy)  // (flags_lo & 0 is tested too)
        return 0;
    if (!(o->flags_lo & flags_lo::Down))
        return 0;
    f32 body_reach = lying_body_dist(&o->pos, &w->point_120, o->facing);
    if (!((f64)dist < (f64)body_reach + 100.0))
        return 0;
    if (!((w->flags_lo & o->flags_lo) & (flags_lo::InRing | flags_lo::OnFloor)))
        return 0;
    if ((w->flags_lo & flags_lo::Noncombatant) && !(buttons & btn::DPad))
        return 0;
    w->flags_hi &= (u32)~flags_hi::FromCrouch;
    wrestler_pair_set_state_move(w, state::GroundGrappleAttacker, o, state::GroundGrappleDefender);
    w->ground_side = 0;
    if ((buttons & (btn::A | btn::B)) == (btn::A | btn::B) && (w->flags_lo & flags_lo::FinisherMode))
        w->ground_side = 16;
    return 1;
}

// N64 0x800E1B9C: moves the four weapon objects (48-byte records at 0x800F98E0) each frame.
// - Flag byte +3 zero: skipped.
// - Bit 1: falls 10 (y, +8); below 0 (90 with bit 8) the object is removed (+0 / +1 / +2 = -1, +3 = 0).
// - Bits 6 (re-read): flies: vec_from_angle(+0x1C angle, +0x20 speed) added to x / z; speed += +0x24
//   (floored at 1.0); y += +0x28; +0x28 += +0x2C (floored at 1.0).
void objects_update() {
    for (s16 i = 0; i < 4; i++) {
        u32 obj = A_OBJECTS + 48u * (u32)(s32)i;
        u8 flags = mem_u8(obj + 3);
        if (flags == 0)
            continue;
        if (flags & 0x1) {  // falling
            f32 y = (f32)((f64)mem_f32(obj + 8) - 10.0);
            mem_wf32(obj + 8, y);
            f32 floor = 0.0f;
            if (mem_u8(obj + 3) & 0x8)
                floor = 90.0f;
            if (y < floor) {
                mem_w8(obj + 0, 0xFF);
                mem_w8(obj + 1, 0xFF);
                mem_w8(obj + 2, 0xFF);
                mem_w8(obj + 3, 0);
            }
        }
        if (!(mem_u8(obj + 3) & 0x6))
            continue;
        Vec3 step;  // sp+16; y not read
        vec_from_angle(mem_s32(obj + 0x1C), mem_f32(obj + 0x20), &step);
        f32 x = mem_f32(obj + 4) + step.x;
        mem_wf32(obj + 4, x);
        f32 z = mem_f32(obj + 0xC) + step.z;
        f32 speed = mem_f32(obj + 0x20) + mem_f32(obj + 0x24);
        f32 y = mem_f32(obj + 8) + mem_f32(obj + 0x28);
        mem_wf32(obj + 0xC, z);
        mem_wf32(obj + 0x20, speed);
        mem_wf32(obj + 8, y);
        if ((f64)speed <= 1.0)
            mem_wf32(obj + 0x20, 1.0f);
        f32 climb = mem_f32(obj + 0x28) + mem_f32(obj + 0x2C);
        mem_wf32(obj + 0x28, climb);
        if ((f64)climb <= 1.0)
            mem_wf32(obj + 0x28, 1.0f);
    }
}

// N64 0x800E1E08: poses the four weapon objects' models.
// - A thrown object (type +1 of 11 or 12) whose model record (0x8007E010, 92 bytes each) byte 0 is 1 is
//   removed first (+0 / +1 / +2 = -1, +3 = 0).
// - Then object_model_update(i, +2, +1, the object's position and angles at +4).
void objects_cleanup() {
    for (s16 i = 0; i < 4; i++) {
        u32 obj = A_OBJECTS + 48u * (u32)(s32)i;
        if ((u32)(mem_u8(obj + 1) - 11) < 2) {
            // byte 0 of the object's model record (No Mercy A_OBJ_MODELS)
            if (mem_u8(A_OBJ_MODELS + 92u * (u32)(s32)i) == 1) {
                mem_w8(obj + 0, 0xFF);
                mem_w8(obj + 1, 0xFF);
                mem_w8(obj + 2, 0xFF);
                mem_w8(obj + 3, 0);
            }
        }
        // the original passes obj + 4 (N64 address) as io: x / y / z f32 at +4 / +8 / +0xC, four s32
        // angles at +0x10 .. +0x1C; object_model_update reads and writes all seven words, so the decomp
        // copies them through a host temporary and back.
        struct {
            Vec3 pos;
            s32 angle[4];
        } pose;
        pose.pos.x = mem_f32(obj + 4);
        pose.pos.y = mem_f32(obj + 8);
        pose.pos.z = mem_f32(obj + 0xC);
        for (s32 k = 0; k < 4; k++)
            pose.angle[k] = mem_s32(obj + 0x10 + 4u * (u32)k);
        object_model_update(i, mem_s8(obj + 2), mem_s8(obj + 1), &pose);
        mem_wf32(obj + 4, pose.pos.x);
        mem_wf32(obj + 8, pose.pos.y);
        mem_wf32(obj + 0xC, pose.pos.z);
        for (s32 k = 0; k < 4; k++)
            mem_w32(obj + 0x10 + 4u * (u32)k, (u32)pose.angle[k]);
    }
}

// N64 0x800E1F1C: packs the four weapon objects into 12-byte replay records at rec (N64 address):
// +0 the object's +2, +1 its +1, +2 / +4 / +6 x / y / z * 10 (s16), +8 .. +11 the four angles / 16 (s8).
// The replay player (rv_frame.cpp) unpacks the same layout.
void replay_record_objects(u32 rec) {
    for (s16 i = 0; i < 4; i++) {
        u32 obj = A_OBJECTS + 48u * (u32)(s32)i;
        u32 out = rec + 12u * (u32)(s32)i;
        mem_w8(out + 0, mem_u8(obj + 2));
        mem_w8(out + 1, mem_u8(obj + 1));
        mem_w16(out + 2, (u16)(s32)((f64)mem_f32(obj + 4) * 10.0));    // trunc.w.d
        mem_w16(out + 4, (u16)(s32)((f64)mem_f32(obj + 8) * 10.0));
        mem_w16(out + 6, (u16)(s32)((f64)mem_f32(obj + 0xC) * 10.0));
        mem_w8(out + 8, (u8)(s32)((f64)mem_s32(obj + 0x10) * 0.0625));  // cvt.d.w, trunc.w.d
        mem_w8(out + 9, (u8)(s32)((f64)mem_s32(obj + 0x14) * 0.0625));
        mem_w8(out + 10, (u8)(s32)((f64)mem_s32(obj + 0x18) * 0.0625));
        mem_w8(out + 11, (u8)(s32)((f64)mem_s32(obj + 0x1C) * 0.0625));
    }
}

}  // namespace revenge
