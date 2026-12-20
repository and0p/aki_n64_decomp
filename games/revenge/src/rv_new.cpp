// rv_new.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_new.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x80090030: one run of the match: set-up, the frame loop, and the tear-down. Each frame reads the pads,
// runs the opening white fade-out, the closing white fade-in (match flag 0x800FADCF & 0x80) and match_tick while
// not paused, then the pause menu, the end timer, the pause button, match_draw and the music.
// - Set-up: rumble_reset(0), pads_read_mask_set(15), match_load (the match globals: rng seed, flags, roster),
//   match_setup, pause_menu_init, nullsub_1(byte 0x8007E831), gfx_sync_reset.
// - Not paused: the opening fade (fade_out_step) until it returns 0; once the match flag 0x80 is set, the fade to
//   white (fade_in_step) ends the loop when it returns 0; match_tick unless the loop is ending.
// - pause_menu_update(pause pad): 2 resumes; any result above 2 starts the 60-frame end timer (3 also sets the
//   restart flag 0x800F99B0); 2 and above clear the pause pad.
// - The end timer counts down to 1 and then, every frame, sets match flag 0x80 and audio_voices_set(1, 60).
// - With no end timer: no pause pad, the opening fade over, the match not ending and 0x800F9A9C clear: the last of
//   pads 0-3 with Start (0x1000) pressed pauses; a pause pad pressing B or Start (0x5000) unpauses.
// - match_draw(pause result); then the music: the first frame with 0x800F9A9C clear takes the track from byte
//   0x8007E84C; from then on music_update(track, fade, byte 0x8007E830) each frame. Once the result is shown,
//   0x8006E440 is cleared while the HUD is hidden, the track becomes 0 (end timer running) or 15 / 0 (HUD hidden /
//   shown) and the fade 8 (from 30).
// - Tear-down: an end timer still set clears the result cause; rumble_reset(1), pads_read(0), crowd_loop_stop(0),
//   audio_voices_set(1, 1), gfx_sync_reset twice, match_hud_free, match_free.
void match_run() {
    s16 opening_fade = 1;   // the opening fade-out still runs
    s32 music_track = 0;
    s32 music_on = 0;       // the track has been picked
    s32 music_fade = 30;
    s16 pause = 0;          // pause_menu_update's result (0: running)
    s16 pause_pad = 0;      // 1-4: the pad that paused
    s32 done = 0;           // the closing fade is over: leave the loop
    s16 end_timer = 0;
    rumble_reset(0);
    pads_read_mask_set(15);
    match_load();
    match_setup();
    pause_menu_init();
    nullsub_1(mem_s8(0x8007E831));
    gfx_sync_reset();
    do {
        pads_read(0);
        if (pause == pause_result::Running) {
            if (opening_fade != 0)
                opening_fade = (s16)fade_out_step(255, 255, 255);
            // 0x800FADCF: the match flags byte (0x80: the match is ending)
            if ((mem_u8(0x800FADCF) & match_flags1::Ended) && fade_in_step(255, 255, 255) == 0)
                done = 1;
            if (done == 0)
                match_tick();
        }
        pause = pause_menu_update(pause_pad);
        if (pause >= pause_result::Resume) {
            if (pause != pause_result::Resume) {
                // Any result above 2 starts the end timer (set in a delay slot, before the 3 test).
                end_timer = 60;
                if (pause == pause_result::Restart)
                    mem_w32(A_MATCH_RESTART, 1);  // the restart flag (match_main runs the match again)
            }
            pause_pad = 0;
        }
        if (end_timer != 0) {
            if (end_timer < 2) {
                // The timer stops at 1: every frame from here the match flag 0x80 and the voices.
                mem_w8(0x800FADCF, (u8)(mem_u8(0x800FADCF) | match_flags1::Ended));
                audio_voices_set(1, 60);
            } else {
                end_timer = (s16)(end_timer - 1);
            }
        } else if (pause_pad == 0) {
            // 0x800F9A9C: s16, set: no pausing (No Mercy's A_PLAY_LOCK in this place)
            if (opening_fade == 0 && !(mem_u8(0x800FADCF) & match_flags1::Ended) && mem_s16(A_PLAY_LOCK) == 0) {
                for (u32 i = 0; i < 4; i++) {
                    // 0x8006E17E: pad i's newly pressed buttons (12-byte pad records)
                    if (mem_u16(A_PAD_PRESSED + 12 * i) & btn::Start)
                        pause_pad = (s16)(i + 1);
                }
            }
        } else if (mem_u16(A_PAD_PRESSED + 12u * (u32)(s32)(pause_pad - 1)) & (btn::B | btn::Start)) {  // B or Start: unpause
            pause_pad = 0;
        }
        match_draw(pause);
        if (music_on != 0) {
            if (mem_s16(A_RESULT_SHOWN) != 0) {
                // 0x8006E440: s16, cleared once the result is shown with the HUD hidden
                if (mem_s16(0x8006E440) != 0 && (u8)match_hud_hidden() != 0)
                    mem_w16(0x8006E440, 0);
                if (end_timer != 0)
                    music_track = 0;
                else if ((u8)match_hud_hidden() != 0)
                    music_track = 15;
                else
                    music_track = 0;
                music_fade = 8;
            }
            // 0x8007E830: s8, music enabled (track 0 when clear)
            music_update(music_track, music_fade, mem_s8(0x8007E830));
        } else if (mem_s16(A_PLAY_LOCK) == 0) {
            music_on = 1;
            music_track = mem_u8(0x8007E84C);  // the match's music track
        }
    } while (done == 0);
    if (end_timer != 0)
        mem_w32(A_RESULT_CAUSE, 0);
    rumble_reset(1);
    pads_read(0);
    crowd_loop_stop(0);
    audio_voices_set(1, 1);
    gfx_sync_reset();
    gfx_sync_reset();
    match_hud_free();
    match_free();
}

// N64 0x80090A38: animates a pop-up message (the pin count, the result message): a node and its shadow, drawn at
// (240, y), anchors 0.5 / -0.2, by `step`. Returns 1 when both nodes are hidden (nothing drawn) or the pop-up is
// over, else 0. With two HUD panels and `long_hold` clear it also sets the camera request.
// - 0-5: both shrink from scale 3.0 by 0.33 a frame (in f64), alpha 95 + 32 x step; the node is hidden and the
//   shadow shown.
// - 6-8: both at scale 2.0 / 1.5, opaque white.
// - 9-17: the node opaque white, the shadow fading (alpha ~(30 x (step - 9))).
// - From 18 the hold: to 23 (long_hold clear) or 53 (long_hold set) the node opaque, the shadow at alpha 0; the
//   next three frames the node fades (~(90 x (step - start))); later both at alpha 0, the node hidden, returns 1.
// - 6 on: the node shown (hidden when over), the shadow hidden.
// - Two panels, long_hold clear: the camera request 0 when over, else 282 (346 at step 0).
s32 hud_popup_animate(u32 node, u32 sprite, u32 shadow_node, u32 shadow_sprite, f32 y, s16 step, s32 long_hold) {
    s32 over = 1;
    // +20: the node's display word pointer (0x80: hidden)
    if ((mem_u32(mem_u32(node + 20)) & 0x80) && (mem_u32(mem_u32(shadow_node + 20)) & 0x80))
        return over;
    s32 frame = step;
    over = 0;
    if (frame < 6) {
        s16 top = (s16)(s32)y;
        f32 scale = (f32)(3.0 - (f64)frame * 0.33);  // double 0x800E4020 3.0, 0x800E4018 0.33
        u8 alpha = (u8)(frame * 32 + 95);
        hud_text(node, sprite, 240, top, 0.5f, -0.2f, scale, scale, 255, 255, 255, alpha);
        hud_text(shadow_node, shadow_sprite, 240, top, 0.5f, -0.2f, scale, scale, 255, 255, 255, alpha);
        u32 display = mem_u32(node + 20);
        mem_w32(display, mem_u32(display) | 0x80);
        u32 shadow_display = mem_u32(shadow_node + 20);
        mem_w32(shadow_display, mem_u32(shadow_display) & ~0x80u);
    } else {
        if (frame < 9) {
            s16 top = (s16)(s32)y;
            hud_text(node, sprite, 240, top, 0.5f, -0.2f, 2.0f, 1.5f, 255, 255, 255, 255);
            hud_text(shadow_node, shadow_sprite, 240, top, 0.5f, -0.2f, 2.0f, 1.5f, 255, 255, 255, 255);
        } else if (frame < 18) {
            s16 top = (s16)(s32)y;
            hud_text(node, sprite, 240, top, 0.5f, -0.2f, 2.0f, 1.5f, 255, 255, 255, 255);
            hud_text(shadow_node, shadow_sprite, 240, top, 0.5f, -0.2f, 2.0f, 1.5f, 255, 255, 255,
                     (u8)~(30 * (frame - 9)));
        } else {
            // The hold ends at 24 (long_hold clear) or 54 (long_hold set); then three frames of fade.
            s32 hold_end = (s16)long_hold == 0 ? 24 : 54;
            s16 top = (s16)(s32)y;
            if (frame < hold_end) {
                hud_text(node, sprite, 240, top, 0.5f, -0.2f, 2.0f, 1.5f, 255, 255, 255, 255);
                hud_text(shadow_node, shadow_sprite, 240, top, 0.5f, -0.2f, 2.0f, 1.5f, 255, 255, 255, 0);
            } else if (frame < hold_end + 3) {
                hud_text(node, sprite, 240, top, 0.5f, -0.2f, 2.0f, 1.5f, 255, 255, 255,
                         (u8)~(90 * (frame - hold_end)));
                hud_text(shadow_node, shadow_sprite, 240, top, 0.5f, -0.2f, 2.0f, 1.5f, 255, 255, 255, 0);
            } else {
                over = 1;
                hud_text(node, sprite, 240, top, 0.5f, -0.2f, 2.0f, 1.5f, 255, 255, 255, 0);
                hud_text(shadow_node, shadow_sprite, 240, top, 0.5f, -0.2f, 2.0f, 1.5f, 255, 255, 255, 0);
            }
        }
        u32 display = mem_u32(node + 20);
        if (over)
            mem_w32(display, mem_u32(display) | 0x80);
        else
            mem_w32(display, mem_u32(display) & ~0x80u);
        u32 shadow_display = mem_u32(shadow_node + 20);
        mem_w32(shadow_display, mem_u32(shadow_display) | 0x80);
    }
    if (mem_u16(A_HUD_PANEL_COUNT) == 2 && (s16)long_hold == 0) {
        if (over) {
            mem_w16(A_CAM_REQUEST, 0);
        } else {
            mem_w16(A_CAM_REQUEST, 282);
            if (step == 0)
                mem_w16(A_CAM_REQUEST, 346);
        }
    }
    return over;
}

// N64 0x80091748: animates the second pop-up message: a node and its shadow at (240, 194), anchors 0.5 / 0.5,
// scale 1.2, by `step`. Returns 1 when the node is hidden or the pop-up is over (both hidden then), else 0.
// - 0-5: both white, alpha 95 + 32 x step.
// - 6-8: both opaque white.
// - 9-17: the shadow tints from white to red (green and blue ~(30 x (step - 9))).
// - 18-77: the shadow opaque red.
// - 78-80: the shadow opaque white again; 81-89 tints to red again; 90-119 opaque red.
// - 120-122: both fade (alpha ~(90 x (step - 120))), the shadow red.
// - 123 on: both at alpha 0 (the shadow red), both hidden, returns 1.
s32 hud_timed_popup_animate(u32 node, u32 sprite, u32 shadow_node, u32 shadow_sprite, s16 step) {
    // +20: the node's display word pointer (0x80: hidden)
    if (mem_u32(mem_u32(node + 20)) & 0x80)
        return 1;
    s32 frame = step;
    const f32 half = 0.5f;
    const f32 scale = 1.2f;  // 0x3F99999A
    if (frame < 6) {
        u8 alpha = (u8)(frame * 32 + 95);
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, alpha);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 255, 255, alpha);
    } else if (frame < 9) {
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
    } else if (frame < 18) {
        u8 tint = (u8)~(30 * (frame - 9));
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, tint, tint, 255);
    } else if (frame < 78) {
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 0, 0, 255);
    } else if (frame < 81) {
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
    } else if (frame < 90) {
        u8 tint = (u8)~(30 * (frame - 81));
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, tint, tint, 255);
    } else if (frame < 120) {
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 0, 0, 255);
    } else if (frame < 123) {
        u8 alpha = (u8)~(90 * (frame - 120));
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, alpha);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 0, 0, alpha);
    } else {
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 0);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 0, 0, 0);
        u32 display = mem_u32(node + 20);
        mem_w32(display, mem_u32(display) | 0x80);
        u32 shadow_display = mem_u32(shadow_node + 20);
        mem_w32(shadow_display, mem_u32(shadow_display) | 0x80);
        return 1;
    }
    return 0;
}

// N64 0x80091CB4: puts up two node pairs (0x800E9450 / 0x800E9608, 220 bytes apart) at (240, 100), anchors and
// scale 0.5, both shown but drawn at alpha 0: the node white with sprites from 0x800E97C0, the shadow red with
// sprites from 0x800E9818 (44 bytes apart); then clears 0x800E9870.
void hud_intro_banner_start() {
    for (u32 i = 0; i < 2; i++) {
        u32 node = A_INTRO_BANNER_NODES + 220 * i;
        u32 shadow = A_INTRO_BANNER_SHADOW_NODES + 220 * i;
        u32 display = mem_u32(0x800E9464 + 220 * i);  // node +0x14: its display word pointer
        mem_w32(display, mem_u32(display) & ~0x80u);
        u32 shadow_display = mem_u32(0x800E961C + 220 * i);  // shadow +0x14
        mem_w32(shadow_display, mem_u32(shadow_display) & ~0x80u);
        hud_text(node, A_INTRO_BANNER_SPRITES + 44 * i, 240, 100, 0.5f, 0.5f, 0.5f, 0.5f, 255, 255, 255, 0);
        hud_text(shadow, A_INTRO_BANNER_SHADOW_SPRITES + 44 * i, 240, 100, 0.5f, 0.5f, 0.5f, 0.5f, 255, 0, 0, 0);
    }
    mem_w16(A_INTRO_BANNER_STEP, 0);  // s16, cleared with the pairs (read elsewhere)
}

// N64 0x800948B4: lays out the HUD panels. Each panel has a 12-byte record at 0x800E9D40: byte +0 its place
// (0-3), +1..+3 cleared, s16 +8 / +10 its x / y from the tables 0x800E2C4C / 0x800E2C54 by place & 3. Each
// panel's badge-like node (0x800E9D70, 220 apart; sprites 0x800EA1B0, 44 apart) is drawn there at anchors 0,
// scale 1, opaque white, and its A_PALETTE_NOW byte set to 20; then A_HUD_SLOTS_IN_PLAY is cleared.
// - Under 3 panels the places are 1 (record 0) and 3 (record 1); else panel i takes place i.
void hud_layout() {
    u16 count = mem_u16(A_HUD_PANEL_COUNT);
    if (count < 3) {
        mem_w8(A_PANEL_SLOTS, 1);
        mem_w8(0x800E9D4C, 3);
    } else if (count != 0) {
        for (u32 i = 0; i < mem_u16(A_HUD_PANEL_COUNT); i++)
            mem_w8(A_PANEL_SLOTS + 12 * i, (u8)i);
    }
    for (u32 i = 0; i < mem_u16(A_HUD_PANEL_COUNT); i++) {
        u32 rec = A_PANEL_SLOTS + 12 * i;
        mem_w8(rec + 1, 0);
        mem_w8(rec + 2, 0);
        mem_w8(rec + 3, 0);
        mem_w16(rec + 8, mem_u16(0x800E2C4C + 2 * (mem_u8(rec) & 3)));  // x by place
        u16 top = mem_u16(0x800E2C54 + 2 * (mem_u8(rec) & 3));           // y by place
        mem_w16(rec + 10, top);
        hud_text(A_FRAME_NODES + 220 * i, A_FRAME_SPRITES + 44 * i, mem_s16(rec + 8), (s16)top, 0.0f, 0.0f, 1.0f, 1.0f, 255,
                 255, 255, 255);
        mem_w8(A_PALETTE_NOW + i, 20);
    }
    mem_w16(A_HUD_SLOTS_IN_PLAY, 0);
}

// N64 0x80096E34: starts message `kind` (0 or 1; 2 and up do nothing).
// - Keeps the kind (0x800E8D98).
// - When the message node 0x800E8B28 is hidden: clears its step (0x800E8D9A) and draws it (sprites 0x800E8CE8,
//   44 apart) at (240, 10), anchors 0.5 / 0, scale 1, white at alpha 15, and its shadow 0x800E8C08 (sprites
//   0x800E8D40) in (0, 87, 255) at alpha 0.
// - The nodes are not shown here.
void hud_message_show(s16 kind) {
    if (kind >= 2)
        return;
    mem_w16(A_HUD_MSG_KIND, (u16)kind);
    if (!(mem_u32(mem_u32(A_HUD_MSG_NODE_DISP)) & 0x80))  // node 0x800E8B28 +0x14: its display word pointer
        return;
    mem_w16(A_HUD_MSG_STEP, 0);
    hud_text(A_HUD_MSG_NODE, A_HUD_MSG_SPRITES + 44 * (s32)kind, 240, 10, 0.5f, 0.0f, 1.0f, 1.0f, 255, 255, 255, 15);
    hud_text(A_HUD_MSG_SHADOW_NODE, A_HUD_MSG_SHADOW_SPRITES + 44 * (s32)mem_s16(A_HUD_MSG_KIND), 240, 10, 0.5f, 0.0f, 1.0f, 1.0f, 0, 87, 255,
             0);
}

// N64 0x80096F64: loads the count display's current entry: for kind 0x800F99B4 and entry 0x800F9A9E, half of
// (entry byte +1 + 92) as s8 into 0x800F9AF8, the entry's byte from the kind's second list into 0x800F99B5, and
// 0x800F9AA0 = 80 (half under 5) or 111.
void hud_count_update() {
    s32 kind = mem_s8(A_HUD_CAPTION_KIND);
    s32 entry = mem_s8(A_HUD_CAPTION_STEP);
    u32 sequence = mem_u32(A_HUD_CAPTION_SEQS + 4 * (u32)kind);  // the kind's 2-byte entries
    u32 timers = mem_u32(A_HUD_CAPTION_FRAMES + 4 * (u32)kind);  // the kind's 1-byte entries
    s32 half = (s8)(mem_u8(sequence + 2 * (u32)entry + 1) + 92) / 2;  // signed, truncating
    mem_w8(A_HUD_CAPTION_GLYPH, (u8)half);
    mem_w8(A_HUD_CAPTION_TIMER, mem_u8(timers + (u32)entry));
    mem_w16(A_HUD_CAPTION_Y, half < 5 ? 80 : 111);
}

// N64 0x8009786C: starts count display kind `requested_kind` (as a byte) at entry 0.
// - With the count display option 0x800F9AA2 on: the kind, entry 0 and its values as hud_count_update loads
//   them, and 0x800E7942 cleared.
// - With the option off: hud_count_reset.
void hud_count_show_n(s32 requested_kind) {
    if (mem_s16(A_HUD_CAPTIONS_ON) == 0) {  // s16: the count display option (toggled in the pause menu)
        hud_count_reset();
        return;
    }
    s32 kind = (s8)requested_kind;
    u32 sequence = mem_u32(A_HUD_CAPTION_SEQS + 4 * (u32)kind);
    mem_w8(A_HUD_CAPTION_KIND, (u8)requested_kind);
    mem_w8(A_HUD_CAPTION_STEP, 0);
    u32 timers = mem_u32(A_HUD_CAPTION_FRAMES + 4 * (u32)kind);
    s32 half = (s8)(mem_u8(sequence + 1) + 92) / 2;
    mem_w8(A_HUD_CAPTION_GLYPH, (u8)half);
    mem_w8(A_HUD_CAPTION_TIMER, mem_u8(timers));
    mem_w16(A_HUD_CAPTION_Y, half < 5 ? 80 : 111);
    mem_w16(A_HUD_CAPTION_FLAGS, 0);
}

// N64 0x8009791C: the count display for pins and holds: hud_count_show_n(8) written out (kind 8 at entry 0 when
// the option 0x800F9AA2 is on, else hud_count_reset); then message 0 (hud_message_show) and sound 78.
void hud_submission_message() {
    if (mem_s16(A_HUD_CAPTIONS_ON) == 0) {
        hud_count_reset();
    } else {
        u32 sequence = mem_u32(0x800E2D14);  // 0x800E2CF4 + 4 x 8
        mem_w8(A_HUD_CAPTION_KIND, hud_caption::RopeBreak);
        mem_w8(A_HUD_CAPTION_STEP, 0);
        u32 timers = mem_u32(0x800E2D78);  // 0x800E2D58 + 4 x 8
        s32 half = (s8)(mem_u8(sequence + 1) + 92) / 2;
        mem_w8(A_HUD_CAPTION_GLYPH, (u8)half);
        mem_w8(A_HUD_CAPTION_TIMER, mem_u8(timers));
        mem_w16(A_HUD_CAPTION_Y, half < 5 ? 80 : 111);
        mem_w16(A_HUD_CAPTION_FLAGS, 0);
    }
    hud_message_show(0);
    host_sfx(78);  // sfx_play(78), result unused
}

// N64 0x800979CC: the count display from referee_count_tick: hud_count_show_n(2) written out (kind 2 at entry 0
// when the option 0x800F9AA2 is on, else hud_count_reset); then message 1 (hud_message_show).
void hud_near_fall_message() {
    if (mem_s16(A_HUD_CAPTIONS_ON) == 0) {
        hud_count_reset();
    } else {
        u32 sequence = mem_u32(0x800E2CFC);  // 0x800E2CF4 + 4 x 2
        mem_w8(A_HUD_CAPTION_KIND, hud_caption::NearFall);
        mem_w8(A_HUD_CAPTION_STEP, 0);
        u32 timers = mem_u32(0x800E2D60);  // 0x800E2D58 + 4 x 2
        s32 half = (s8)(mem_u8(sequence + 1) + 92) / 2;
        mem_w8(A_HUD_CAPTION_GLYPH, (u8)half);
        mem_w8(A_HUD_CAPTION_TIMER, mem_u8(timers));
        mem_w16(A_HUD_CAPTION_Y, half < 5 ? 80 : 111);
        mem_w16(A_HUD_CAPTION_FLAGS, 0);
    }
    hud_message_show(1);
}

// N64 0x80097A74: starts count display kind 1 (the pin count): hud_count_show_n(1) with the kind built in.
// - With the count display on (0x800F9AA2): records kind 1, clears 0x800F9A9E, takes the half-width from
//   byte +1 of the kind's sprite record (0x800E2CF8) and the start byte from the kind's second record
//   (0x800E2D5C), and picks the x 80 / 111 by the half-width.
// - With the display off: hud_count_reset.
void hud_count_show_1() {
    if (mem_s16(A_HUD_CAPTIONS_ON) == 0) {  // 0x800F9AA2: s16, the HUD count display is on
        hud_count_reset();
        return;
    }
    u32 sprite = mem_u32(0x800E2CF8);  // 0x800E2CF4[1]: the kind's sprite record (u32 table)
    mem_w8(A_HUD_CAPTION_KIND, hud_caption::PinCount);  // the count display's kind
    mem_w8(A_HUD_CAPTION_STEP, 0);
    u32 second = mem_u32(0x800E2D5C);  // 0x800E2D58[1]: the kind's second record (u32 table)
    // (byte +1 of the sprite record + 92) as an s8, halved toward zero (sra with the sign bit added).
    s32 half = (s32)(s8)(u8)(mem_u8(sprite + 1) + 92) / 2;
    mem_w8(A_HUD_CAPTION_GLYPH, (u8)half);
    mem_w8(A_HUD_CAPTION_TIMER, mem_u8(second + 0));
    mem_w16(A_HUD_CAPTION_Y, (u16)(half < 5 ? 80 : 111));
    mem_w16(A_HUD_CAPTION_FLAGS, 0);
}

// N64 0x80097B14: starts count display kind 6 (the count-out): hud_count_show_n(6) with the kind built in.
// As hud_count_show_1 with kind 6: the records at 0x800E2D0C / 0x800E2D70.
void hud_count_show_6() {
    if (mem_s16(A_HUD_CAPTIONS_ON) == 0) {  // 0x800F9AA2: s16, the HUD count display is on
        hud_count_reset();
        return;
    }
    u32 sprite = mem_u32(0x800E2D0C);  // 0x800E2CF4[6]: the kind's sprite record (u32 table)
    mem_w8(A_HUD_CAPTION_KIND, hud_caption::CountOut);  // the count display's kind
    mem_w8(A_HUD_CAPTION_STEP, 0);
    u32 second = mem_u32(0x800E2D70);  // 0x800E2D58[6]: the kind's second record (u32 table)
    // (byte +1 of the sprite record + 92) as an s8, halved toward zero (sra with the sign bit added).
    s32 half = (s32)(s8)(u8)(mem_u8(sprite + 1) + 92) / 2;
    mem_w8(A_HUD_CAPTION_GLYPH, (u8)half);
    mem_w8(A_HUD_CAPTION_TIMER, mem_u8(second + 0));
    mem_w16(A_HUD_CAPTION_Y, (u16)(half < 5 ? 80 : 111));
    mem_w16(A_HUD_CAPTION_FLAGS, 0);
}

// N64 0x80097BB4: turns the HUD count display off: when a kind is showing (0x800F99B4, read as s8),
// clears the kind and sets 0x800F99B5 to 120.
void hud_count_reset() {
    if (mem_s8(A_HUD_CAPTION_KIND) != hud_caption::None) {  // the count display's kind (hud_count_show_n)
        mem_w8(A_HUD_CAPTION_KIND, hud_caption::None);
        mem_w8(A_HUD_CAPTION_TIMER, 120);
    }
}

// N64 0x80097EF4: builds the result message once (the winner's name(s) and the result line) and makes it
// a text object. Runs only while 0x800EB1BE is negative; stores the argument there first.
// - Stores the argument in 0x800EB1BE and clears 0x800F9AFA.
// - Scans the four slots of the cause word (A_RESULT_CAUSE): bit 1 << i marks the winner (last one kept);
//   bit 0x10 << i a loser (last one kept), counting the losers with a pad in (A_SLOT_PAD_IN).
// - Team matches (high half of g_match_type 0x0200): an optional prefix (cause 0x400), then the winning
//   pair's names (slots winner & ~1 and winner | 1, joined by 0x800E40F8, with 0x800E4100 between under
//   cause 0x400), or slot 2's name alone when the winner is slot 2 and 0x8007E8D0 is 2.
// - Otherwise: the name shown is the winner's, or the loser's when the winner has no pad in and exactly
//   one loser has; under cause 0x400 a prefix first (0x800E40E0 for the winner, 0x800E4120 otherwise).
// - The result line: 0x800E411C under cause 0x400; else by winner / no winner / whose name is shown.
// - text_create(the buffer at 0x800EB1B8, 0x8008) into 0x800EB1B4, and 0x800EB1AC = 0.
void results_screen(s16 health_gap) {
    if (mem_s16(A_TEXT_B_SHOW) >= 0)  // 0x800EB1BE: s16, the result message is made (negative: not yet)
        return;
    s32 winner = -1;   // s3
    s32 loser = -1;    // t0
    s32 human_losers = 0;  // a3
    u32 cause = mem_u32(A_RESULT_CAUSE);
    mem_w16(A_TEXT_B_SHOW, (u16)health_gap);
    mem_w16(A_PANELS_ON, 0);
    for (u32 i = 0; i < 4; i++) {
        if (cause & (1u << i)) {
            winner = (s32)i;
        } else if (cause & (16u << i)) {
            loser = (s32)i;
            if (mem_u32(A_SLOT_PAD_IN + 4 * i) != 0)
                human_losers++;
        }
    }
    u32 cursor = mem_u32(A_TEXT_B_BUF);  // 0x800EB1B8: u32, the message buffer (write cursor)
    s32 shown = 0;  // s2: the slot whose name is shown (singles); set only where read
    u32 line;       // the result line's string
    if (g_match_type & match_type::Tag) {  // teams (lhu: the high half of the match type)
        if (mem_u32(A_RESULT_CAUSE) & result_cause::Decision) {
            cursor = str_copy(cursor, 0x800E40E0);
            mem_w16(A_TEXT_B_Y, (u16)(mem_u16(A_TEXT_B_Y) - 30));  // 0x800EB1B2: s16, the message's x?
        }
        if ((s16)winner >= 0) {
            if ((s16)winner == 2 && mem_u32(A_MATCH_KIND) == match_kind::Handicap) {
                // Slot 2 wins alone: its name only.
                s16 roster = roster_name_id(2);
                u32 name = attire_short_name(roster, mem_u32(0x8007E938));  // 0x8007E930[2]: slot 2's attire
                cursor = str_copy(cursor, name);
            } else {
                s16 first = (s16)(winner & -2);
                s16 roster = roster_name_id(first);
                // 0x8007E930: u32[4], each slot's attire
                u32 name = attire_short_name(roster, mem_u32(A_SLOT_BANK_IN + 4 * (s32)first));
                cursor = str_copy(str_copy(cursor, name), 0x800E40F8);
                if (mem_u32(A_RESULT_CAUSE) & result_cause::Decision)
                    cursor = str_copy(cursor, 0x800E4100);
                s16 second = (s16)(winner | 1);
                roster = roster_name_id(second);
                name = attire_short_name(roster, mem_u32(A_SLOT_BANK_IN + 4 * (s32)second));
                cursor = str_copy(cursor, name);
            }
        }
        if (mem_u32(A_RESULT_CAUSE) & result_cause::Decision)
            line = 0x800E411C;
        else if ((s16)winner < 0)
            line = 0x800E4114;
        else if ((s16)winner == 2 && mem_u32(A_MATCH_KIND) == match_kind::Handicap)
            line = 0x800E4104;
        else
            line = 0x800E410C;
    } else {
        s16 winner_slot = (s16)winner;
        if (winner_slot >= 0) {
            bool pad_in = mem_u32(A_SLOT_PAD_IN + 4 * (s32)winner_slot) != 0;
            shown = (pad_in || (s16)human_losers != 1) ? winner : loser;
            if (mem_u32(A_RESULT_CAUSE) & result_cause::Decision)
                cursor = str_copy(cursor, (s16)shown == winner_slot ? 0x800E40E0 : 0x800E4120);
            s16 shown_slot = (s16)shown;
            s16 roster = roster_name_id(shown_slot);
            // 0x8007E930: u32[4], each slot's attire
            u32 name = attire_short_name(roster, mem_u32(A_SLOT_BANK_IN + 4 * (s32)shown_slot));
            cursor = str_copy(cursor, name);
        }
        if (mem_u32(A_RESULT_CAUSE) & result_cause::Decision)
            line = 0x800E411C;
        else if ((s16)winner < 0)
            line = 0x800E4148;
        else if ((s16)shown == (s16)winner)
            line = 0x800E4104;
        else
            line = 0x800E413C;
    }
    str_copy(cursor, line);
    mem_w32(A_TEXT_B_TEXT, text_create(mem_u32(A_TEXT_B_BUF), 0x8008));  // 0x800EB1B4: the message's text handle
    mem_w16(A_TEXT_B_REC, 0);  // 0x800EB1AC: s16, the message's age?
}

// N64 0x800998EC: frees the match HUD's files: clears 0x800EB1D0, then frees and clears the three words at
// 0x800EB29C and the first 35 words of A_PAUSE_FILES.
void match_hud_free() {
    mem_w32(A_PAUSE_NODE_DL, 0);
    for (u32 i = 0; i < 3; i++) {
        heap_free(mem_u32(A_PAUSE_DLS + 4 * i));  // 0x800EB29C: u32[3], HUD file buffers
        mem_w32(A_PAUSE_DLS + 4 * i, 0);
    }
    for (u32 i = 0; i < 35; i++) {
        heap_free(mem_u32(A_PAUSE_FILES + 4 * i));
        mem_w32(A_PAUSE_FILES + 4 * i, 0);
    }
}

// N64 0x8009DC18: handler of state 0x00 (the match-start pose).
// - Step 0: clears the animation and plays 4225 (flags_lo 0x80, on the apron) or anim_pick kind 1, then
//   applies wrestler_alt_look_apply (flags_hi 0x40000) and blood (flags_hi 0x4) to the wrestler's slot.
// - Step 1: waits for the bell (0x800FADCE 0x01), then calls wrestler_bbox and goes to stand.
void state_00_pre_bell() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        wrestler_anim_invalidate(w);
        w = g_cur_wrestler;
        // The original tests the 64-bit flag pair against 0x00000000'00000080.
        s32 anim;
        if ((w->flags_hi & 0) || (w->flags_lo & flags_lo::OnApron)) {
            anim = 4225;
        } else {
            // ? anim_pick moves a2 into f20 (mtc1): its third argument is an f32. The asm passes
            // f32 400.0 (0x43C80000) in a2; with the s32 declaration the raw bits are passed here.
            anim = anim_pick(w, 1, (s32)0x43C80000);
        }
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        w = g_cur_wrestler;
        // The original tests the 64-bit flag pair against 0x00040000'00000000.
        if ((w->flags_hi & flags_hi::AltLook) || (w->flags_lo & 0)) {
            wrestler_alt_look_apply((s16)(s8)w->slot);  // lb: the slot read as a signed byte
            w = g_cur_wrestler;
        }
        // The original tests the 64-bit flag pair against 0x00000004'00000000.
        if ((w->flags_hi & flags_hi::Bled) || (w->flags_lo & 0))
            blood_apply((s16)(s8)w->slot);  // lb: the slot read as a signed byte
        w = g_cur_wrestler;
        w->state_step = (s16)(w->state_step + 1);
        break;
    }
    case 1:
        if (mem_u8(A_MATCH_FLAGS) & match_flags0::BellRung) {  // 0x800FADCE: match flags byte 0; 0x01 the bell
            wrestler_bbox(w);
            wrestler_set_state(g_cur_wrestler, state::Standing);
        }
        break;
    }
}

// N64 0x8009E55C: handler of state 0x02 (climbing in or out at the apron?).
// - Step 0: plays 4251 (flags_hi 0x80) or 4252.
// - Step 1 (and step 0 after it): waits for the animation to end, then input_apron_dpad, applies the last frame
//   and goes straight to 0x2B (settle).
void state_02_apron_corner_walk() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        // The original tests the 64-bit flag pair against 0x00000080'00000000.
        wrestler_set_anim(g_cur_wrestler, ((w->flags_hi & flags_hi::CounterClockwise) || (w->flags_lo & 0)) ? 4251 : 4252, 0);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 1:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        input_apron_dpad(g_cur_wrestler, 0, 0, 0);
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        break;
    }
}

// N64 0x8009F73C: handler of state 0x07 (running attack): calls its body.
void state_07_running_shoulder_block() {
    state_07_running_shoulder_block_body();
}

// N64 0x8009F758: handler of state 0x08 (running attack with a weapon): calls its body.
void state_08_running_weapon_strike() {
    state_08_running_weapon_strike_body();
}

// N64 0x8009F80C: handler of state 0x0A (turnbuckle): calls its body (World Tour's state_0A_turnbuckle_perch_body).
void state_0A_turnbuckle_perch() {
    state_0A_turnbuckle_perch_body();
}

// N64 0x8009FC0C: state 0x13: plays animation 4199; when it ends, the opponent's move (82) is counted,
// the hit lands on the opponent and the aftermath of the move is checked with the opponent as attacker.
// - Every frame: wrestler_set_anim(4199, mode 3).
// - While frames are left: nothing more.
// - At the end: move_stat_count(opponent, 82), move_use_count(opponent), wrestler_set_generic_move(self, 10),
//   apply_damage(self, opponent, self), anim_end_apply, wrestler_settle_pose(self),
//   move_aftermath_check(opponent, self, 2).
void state_13_run_knockout_fall() {
    wrestler_set_anim(g_cur_wrestler, 4199, 3);
    if (g_cur_wrestler->anim_frames_left > 0)
        return;
    move_stat_count(g_cur_opponent, 82);
    move_use_count(g_cur_opponent);
    wrestler_set_generic_move(g_cur_wrestler, 10);
    apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);
    anim_end_apply(g_cur_wrestler);
    wrestler_settle_pose(g_cur_wrestler);
    move_aftermath_check(g_cur_opponent, g_cur_wrestler, 2);
}

// N64 0x800A0044: state 0x15 (referee countout by name): placed at a spot by the wrestler's side (dir),
// turned to an angle for that side, then an animation; at its end the hit is applied to itself and it
// settles (0x2B) facing another angle for the side.
// - Every frame: keep_in_bounds_self(2.0, 0, 2).
// - Step 0: pos.x / pos.z from the f32 pair at 0x800E3C70 + 8 x dir, animation 3842 (mode 0); turns
//   toward the s32 at 0x800E3CB0 + 4 x dir by 341; when there: move_stat_count(self, 77), move_use_count,
//   step 1.
// - Step 1: at the end of the animation: wrestler_set_generic_move(12), apply_damage(self, self, self),
//   facing from the s32 at 0x800E3CC0 + 4 x dir, state 0x2B now.
void state_15_turning_in_corner() {
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 2);
    Wrestler *w = g_cur_wrestler;
    s16 step = w->state_step;
    if (step == 0) {
        // f32 pairs per side (x, z) at 0x800E3C70; dir is not checked by the original.
        w->pos.x = mem_f32(A_CORNER_SPOTS + 8u * (u32)(s32)w->dir);
        w->pos.z = mem_f32(A_CORNER_SPOTS_Z + 8u * (u32)(s32)w->dir);
        wrestler_set_anim(w, 3842, 0);
        // s32 per side at 0x800E3CB0 (No Mercy's A_CORNER_OUT_ANGLES, rv_aerial.cpp).
        if ((u8)wrestler_turn_toward(g_cur_wrestler, mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)g_cur_wrestler->dir),
                                     341, 0)) {
            move_stat_count(g_cur_wrestler, 77);
            move_use_count(g_cur_wrestler);
            g_cur_wrestler->state_step = (s16)((u16)g_cur_wrestler->state_step + 1);
        }
    } else if (step == 1) {
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(w, 12);
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_wrestler);
        // s32 per side at 0x800E3CC0 (No Mercy's A_CORNER_IN_ANGLES, rv_aerial.cpp).
        g_cur_wrestler->facing = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)g_cur_wrestler->dir);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
    }
}

// N64 0x800A0194: state 0x16: calls its body, state_16_corner_rebound_strike_body (0x800C4A2C).
void state_16_corner_rebound_strike() {
    state_16_corner_rebound_strike_body();
}

// N64 0x800A0FFC: state 0x18 (counter b by name): a scripted move (192) played with the wrestler's own
// slot, slid along its step vector, then back to recovery.
// - Every frame: flags_hi 0x10 set.
// - Step 0: wrestler_start_move(slot, 192), flags_lo 0x200000 cleared, the move's animation 0 (mode 2),
//   pair_scripted_place with no other, move_stat_count(self, 0), move_use_count, step 1; then step 1 at once.
// - Step 1: pair_slide_step with no other (result unused), wrestler_to_recover.
void state_18_corner_taunt() {
    Wrestler *w = g_cur_wrestler;
    w->flags_hi |= flags_hi::Busy;  // the 64-bit or of 0x10_00000000: flags_lo | 0
    s16 step = w->state_step;
    if (step == 0) {
        wrestler_start_move(w, (s8)w->slot, 192);  // lb slot
        g_cur_wrestler->flags_lo &= (u32)~flags_lo::FaceDown;
        s16 anim = anim_style(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 2);
        pair_scripted_place(g_cur_wrestler, nullptr);
        move_stat_count(g_cur_wrestler, 0);
        move_use_count(g_cur_wrestler);
        g_cur_wrestler->state_step = (s16)((u16)g_cur_wrestler->state_step + 1);
    } else if (step != 1) {
        return;
    }
    pair_slide_step(g_cur_wrestler, nullptr);
    wrestler_to_recover(g_cur_wrestler);
}

// N64 0x800A110C: state 0x19 (trip a runner by name): picks a trip animation by a header byte of the
// wrestler (attrs +15) or a 1-in-500 roll, kept per slot at 0x800EB400; in the animation's hit window,
// trips a running opponent (flags_lo 0x100000) that is close (< 90.0) and not facing it, into 0x1A.
// - Step 0: kind = header byte +15 (s8), 0 when it is 2; at 3 or more, kind = 1 when chance_check(500)
//   fails, else 0. kind is stored at 0x800EB400 + 2 x slot; animation 3660 / 3661 / 3662 for kind 0 / 1 /
//   2 (mode 3), move_stat_count(self, 76), step 1. Kind 2 cannot come out of this code.
// - Step 1: outside the frame window anim_player[8] .. [9]: recover. Otherwise, when the opponent runs
//   (flags_lo 0x100000), its state is not 4 (run rebound) nor 3 (run) at step 2, the distance
//   (0x800F9B0C) is below 90.0 and abs(angle_diff(opponent facing, 0x800F9B14)) - 256 is 1537 or more
//   (unsigned): with kind 2 the opponent's flags86 0x200 is set; the opponent's pair_other = this slot,
//   spirit by move_params +5, opponent to 0x1A (tripped) with flags_lo 0x20000000, move_use_count, step 2.
//   Recover in every case.
// - Step 2: recover.
void state_19_ducking_runner() {
    Wrestler *w = g_cur_wrestler;
    s16 step = w->state_step;
    if (step == 0) {
        // The wrestler's 64-byte header (attrs), byte +15.
        s32 header_kind = (s32)mem_s8(w->attrs + 15);
        s32 kind = header_kind & -(s32)(header_kind != 2);
        if ((s16)kind >= 3)
            kind = (u8)chance_check(500) == 0 ? 1 : 0;
        // s16 per slot at 0x800EB400: the trip kind (read again in step 1); the slot is not checked.
        mem_w16(0x800EB400u + 2u * (u32)(s32)(s8)g_cur_slot, (u16)kind);
        s16 anim;
        switch ((s16)kind) {
        case 0: anim = 3660; break;
        case 1: anim = 3661; break;
        case 2: anim = 3662; break;
        default:
            // ? A negative header byte leaves s0 (the animation) unset in the original.
            RV_UNDECOMPILED("trip kind out of range: s0 uninitialized");
        }
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        move_stat_count(g_cur_wrestler, 76);
        g_cur_wrestler->state_step = (s16)((u16)g_cur_wrestler->state_step + 1);
        return;
    }
    if (step == 1) {
        if (w->anim_frame < w->anim_player[8])  // +0x370
            goto recover;
        if (w->anim_player[9] < w->anim_frame)  // +0x371
            goto recover;
        {
            Wrestler *o = g_cur_opponent;
            if (!(o->flags_lo & flags_lo::Running))  // the 64-bit test 0x00100000 (flags_hi & 0)
                goto recover;
            if (o->state == state::RunningRopeRebound)
                goto recover;
            if (o->state == state::Running && o->state_step == 2)
                goto recover;
            // 0x800F9B0C: f32, the distance to the opponent; compared as f64.
            if (!((f64)mem_f32(A_OPP_DISTANCE) < 90.0))
                goto recover;
            // 0x800F9B14: s32, the facing toward the opponent (No Mercy's ctx->facing_to_opponent).
            if ((u32)(abs_i(angle_diff(o->facing, mem_s32(A_FACING_TO_OPPONENT))) - 256) < 1537u)
                goto recover;
            if (mem_s16(0x800EB400u + 2u * (u32)(s32)(s8)g_cur_slot) == 2)
                g_cur_opponent->flags86 |= flags86::DuckKind2;
            g_cur_opponent->pair_other = (s8)g_cur_slot;
            wrestler_add_spirit(g_cur_wrestler, (s8)g_cur_wrestler->move_params[5]);  // +0x391, lb
            wrestler_set_state(g_cur_opponent, state::RunnerHopOver);
            g_cur_opponent->flags_lo |= flags_lo::Updated;  // the 64-bit or of 0x20000000 (flags_hi | 0)
            move_use_count(g_cur_wrestler);
            g_cur_wrestler->state_step = (s16)((u16)g_cur_wrestler->state_step + 1);
        }
        goto recover;
    }
    if (step == 2)
        goto recover;
    return;
recover:
    wrestler_to_recover(g_cur_wrestler);
}

// N64 0x800A13DC: state 0x1A (tripped): falls (base animation 10 with flags86 0x200, else 3697), running
// along by run_step; when the animation ends it goes to running (3) now, at step 2.
// - Step 0: flags86 0x200: anim_pick(10, 0) (mode 1); else animation 3697 (mode 2). flags86 |=
//   0x1A0, step 1; then step 1 at once.
// - Step 1: run_step(self, opponent, buttons, 1). At the end of the animation: flags86 &= 0xFCFF when the
//   slot's s16 at 0x800F9D08 is 0 or less, and the slot's s16 at 0x800FADC6 zeroed; flags86 &= 0xFC7F
//   when it is above 0. The slot's s16 at 0x800F9D08 up one, state 3 (run) now, step 2, flags_lo
//   0x01000000 cleared.
void state_1A_runner_hop_over() {
    Wrestler *w = g_cur_wrestler;
    s16 step = w->state_step;
    if (step == 0) {
        if (w->flags86 & flags86::DuckKind2)
            wrestler_set_anim(g_cur_wrestler, anim_pick(w, 10, 0), 1);
        else
            wrestler_set_anim(w, 3697, 2);
        g_cur_wrestler->flags86 |= (flags86::Whipped | flags86::AfterHop | flags86::Hopping);
        g_cur_wrestler->state_step = (s16)((u16)g_cur_wrestler->state_step + 1);
    } else if (step != 1) {
        return;
    }
    run_step(g_cur_wrestler, g_cur_opponent, g_cur_buttons, 1);
    w = g_cur_wrestler;
    if (w->anim_frames_left > 0)
        return;
    u16 old_flags86 = w->flags86;
    s32 slot = (s32)(s8)g_cur_slot;
    w->flags86 = old_flags86 & (u16)~(flags86::Hopping | flags86::DuckKind2);
    // s16 per slot at 0x800F9D08 (zeroed by the down state, rv_down.cpp); the slot is not checked.
    if (mem_s16(A_TRIP_COUNT + 2u * (u32)slot) > 0)
        w->flags86 = old_flags86 & (u16)~(flags86::AfterHop | flags86::Hopping | flags86::DuckKind2);
    else
        mem_w16(A_REBOUND_COUNT + 2u * (u32)slot, 0);  // ? s16 per slot at 0x800FADC6
    slot = (s32)(s8)g_cur_slot;
    mem_w16(A_TRIP_COUNT + 2u * (u32)slot, (u16)(mem_u16(A_TRIP_COUNT + 2u * (u32)slot) + 1));
    wrestler_set_state_now(g_cur_wrestler, state::Running);
    g_cur_wrestler->state_step = 2;
    g_cur_wrestler->flags_lo &= (u32)~flags_lo::MoveReversal;  // the 64-bit and of ~0x01000000 (flags_hi & -1)
}

// N64 0x800A1588: state 0x1F (strong strike by name): calls its body, state_1F_strong_strike_body
// (0x800C5A28).
void state_1F_strong_strike() {
    state_1F_strong_strike_body();
}

// N64 0x800A15A4: state 0x20 (strike a runner by name): calls its body, state_20_strike_at_runner_body
// (0x800C5D48).
void state_20_strike_at_runner() {
    state_20_strike_at_runner_body();
}

// N64 0x800A15C0: state 0x21 (getup attack by name): calls its body, state_21_get_up_attack_body
// (0x800C61D8).
void state_21_get_up_attack() {
    state_21_get_up_attack_body();
}

// N64 0x800A15DC: states 0x22 and 0x23: calls their body, state_22_weapon_swing_light_body (0x800C6868).
void state_22_weapon_swing_light() {
    state_22_weapon_swing_light_body();
}

// N64 0x800A15F8: handler of states 0x25 and 0x26; only calls its body, state_25_break_up_pin_or_hold_body.
void state_25_break_up_pin_or_hold() {
    state_25_break_up_pin_or_hold_body();
}

// N64 0x800A1614: handler of state 0x27; only calls its body, state_27_strike_at_opponent_slumped_in_corner_body.
void state_27_strike_at_opponent_slumped_in_corner() {
    state_27_strike_at_opponent_slumped_in_corner_body();
}

// N64 0x800A1630: handler of state 0x28; only calls its body, state_28_knocked_down_body.
void state_28_knocked_down() {
    state_28_knocked_down_body();
}

// N64 0x800A1B94: state 0x2A, the bleeding aftermath of a landed move (move_aftermath_check picks 0x2A
// over 0x29 when its bleed roll hit): starts the slot's blood, plays a fall, then a lying animation, and
// at its end hands off to wrestler_settle_pose.
// - Every frame: bounds (2.0, joints 0xFFFFE).
// - Step 0: flags_hi 0x14, blood_apply for the slot. +0x35 bit 0x04: fall 4189 (mode 3), step 2. +0x35
//   bit 0x08: the end pose's lying animation from the table at 0x800E3262 (mode 1), step 1. Else fall
//   4189 (flags_lo 0x08000000, hit from behind) or 4188 (mode 3), step 2.
// - Step 1: 4194 (flags_lo 0x200000) or 4193, mode 6, step 2.
// - Step 2: at the animation's end, its last frame, then wrestler_settle_pose.
void state_2A_bleeding_stagger() {
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);
    Wrestler *w = g_cur_wrestler;
    // The asm reloads g_cur_wrestler after each call; no callee here changes it.
    switch (w->state_step) {
    case 0: {
        w->flags_hi |= (flags_hi::Bled | flags_hi::Busy);  // flags_lo | 0
        blood_apply((s16)(s8)g_cur_slot);  // lb: the slot read signed
        u8 aftermath = w->tko_flags;  // the aftermath bits move_aftermath_check sets
        s32 anim;
        if (aftermath & tko_flags::FromSlump) {
            anim = 4189;
        } else if (aftermath & tko_flags::FromLyingPose) {
            // 0x800E3262: s16 table of lying animations by end pose; end_pose read signed (lb).
            wrestler_set_anim(w, mem_s16(A_LYING_ANIMS + 2u * (u32)(s32)(s8)w->end_pose), 1);
            w->state_step = (s16)(w->state_step + 1);  // lhu + 1, sh: to step 1
            return;
        } else if (w->flags_lo & flags_lo::FromBehind) {  // hit from behind (flags_hi & 0 is also tested)
            anim = 4189;
        } else {
            anim = 4188;
        }
        wrestler_set_anim(w, anim, 3);
        w->state_step = 2;
        return;
    }
    case 1:
        // flags_hi & 0 is also tested.
        wrestler_set_anim(w, (w->flags_lo & flags_lo::FaceDown) ? 4194 : 4193, 6);
        w->state_step = (s16)(w->state_step + 1);  // lhu + 1, sh
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_settle_pose(g_cur_wrestler);
        return;
    default:
        return;
    }
}

// N64 0x800A2CA8: handler of state 0x30; only calls state_30_flip_downed_opponent_attacker_body (0x800C8188, the body
// named after its No Mercy match).
void state_30_flip_downed_opponent_attacker() {
    state_30_flip_downed_opponent_attacker_body();
}

// N64 0x800A2D6C: handler of state 0x37; only calls its body, state_37_pin_start_defender_body.
void state_37_pin_start_defender() {
    state_37_pin_start_defender_body();
}

// N64 0x800A3380: handler of state 0x43; only calls state_43_get_up_body (0x800E0D60, named after its
// World Tour match).
void state_43_get_up() {
    state_43_get_up_body();
}

// N64 0x800A33B8: handler of state 0x45; only calls its body, state_45_lockup_attacker_body.
void state_45_lockup_attacker() {
    state_45_lockup_attacker_body();
}

// N64 0x800A33D4: handler of state 0x46; only calls its body, state_46_lockup_defender_body.
void state_46_lockup_defender() {
    state_46_lockup_defender_body();
}

// N64 0x800A33F0: handler of state 0x47; only calls its body, state_47_lockup_struggle_attacker_body.
void state_47_lockup_struggle_attacker() {
    state_47_lockup_struggle_attacker_body();
}

// N64 0x800A340C: handler of state 0x48: only calls its body.
void state_48_lockup_struggle_defender() {
    state_48_lockup_struggle_defender_body();
}

// N64 0x800A3428: handler of state 0x49 (attack move): the attacker's side of a paired move.
// - Unless its own flags78 has a 0x380 bit, the pair follows the opponent (scale 4.0).
// - Reversal: while the opponent's flags_lo lacks 0x800000, at anim_frame == anim_player[16] with the
//   opponent's flags_lo 0x1000000 set, it sets its own flags_lo 0x800000, takes the opponent's move
//   animation 1, goes to 0x4A receive_move and points pair_other at the opponent.
// - Otherwise: the hit lands at anim_frames_left == 1, objects and the hit sound are handled every frame,
//   and at the animation's end the move is counted and, unless move_chain_check keeps it going, the pair is
//   released and the state goes to 0x2B.
void state_49_move_attacker() {
    Wrestler *w = g_cur_wrestler;
    Wrestler *o;
    // The asm reloads g_cur_wrestler / g_cur_opponent after every call; the callees do not change them.
    if ((w->flags78 & (flags78::CornerSlumped | flags78::AcrossRopes)) == 0)
        pair_follow(w, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
    o = g_cur_opponent;
    // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
    if (!(o->flags_lo & flags_lo::ReversalPlayed) && w->anim_frame == (s32)w->anim_player[16] &&  // +0x378
        (o->flags_lo & flags_lo::MoveReversal)) {
        w->flags_lo |= flags_lo::ReversalPlayed;
        s16 anim = anim_style(o, 1);  // the opponent's record (a0 still holds it)
        wrestler_set_anim(w, anim, 1);
        wrestler_set_state(w, state::MoveDefender);
        w->pair_other = (s8)g_cur_opp_slot;
        return;
    }
    w = g_cur_wrestler;
    if (w->anim_frames_left == 1)
        apply_damage(w, w, g_cur_opponent);
    object_spawn_for_move(w, g_cur_opponent, 0);
    move_texture_stamp(w, g_cur_opponent);
    if (w->anim_frames_left > 0)
        return;
    move_use_count(w);
    if (move_chain_check(w, g_cur_opponent) != 0)
        return;
    w->pair_slot = -1;
    w->flags_lo &= (u32)~flags_lo::PairLeader;  // drop the grapple lead (flags_hi half of the mask is all ones)
    anim_end_apply(w);
    wrestler_set_state_now(w, state::SettleAfterAnimation);
}

// N64 0x800A3610: handler of state 0x4A (receive move): the defender's side of a paired move.
// - Unless the opponent's flags78 has a 0x380 bit, the pair follows the opponent (scale 4.0).
// - Reversal: when the opponent's flags_lo has 0x800000, it clears the opponent's grapple lead and
//   pair_slot, takes the lead itself (flags_lo 0x40000000, pair_slot = the opponent), copies the
//   opponent's flags78, takes its own move animation 0, goes to 0x49 attack_move and calls
//   move_stat_count(w, 0).
// - Otherwise at the animation's end: anim_end_apply, wrestler_settle_pose, then, unless anim_id is
//   0x16B7 or 0x16B9, move_aftermath_check(opponent, w, 2).
void state_4A_move_defender() {
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    if ((o->flags78 & (flags78::CornerSlumped | flags78::AcrossRopes)) == 0)
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
    o = g_cur_opponent;
    // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
    if (o->flags_lo & flags_lo::ReversalPlayed) {
        w = g_cur_wrestler;
        o->flags_lo &= (u32)~flags_lo::PairLeader;  // flags_hi half of the mask is all ones
        w->flags_lo |= flags_lo::PairLeader;  // flags_hi half of the mask is 0
        o->pair_slot = -1;
        w->pair_slot = (s8)g_cur_opp_slot;
        w->flags78 = o->flags78;
        s16 anim = anim_style(w, 0);
        wrestler_set_anim(w, anim, 1);
        wrestler_set_state(w, state::MoveAttacker);
        move_stat_count(w, 0);
        return;
    }
    w = g_cur_wrestler;
    if (w->anim_frames_left > 0)
        return;
    anim_end_apply(w);
    wrestler_settle_pose(w);
    w = g_cur_wrestler;
    if (w->anim_id != 0x16B7 && w->anim_id != 0x16B9)
        move_aftermath_check(g_cur_opponent, w, 2);
}

// N64 0x800A37A8: handler of state 0x4B (strike combo): only calls its body.
void state_4B_strike_exchange_attacker() {
    state_4B_strike_exchange_attacker_body();
}

// N64 0x800A37C4: handler of state 0x4C (strike combo received): only calls its body.
void state_4C_strike_exchange_defender() {
    state_4C_strike_exchange_defender_body();
}

// N64 0x800A3818: handler of state 0x4F (catch runner): the catcher's side of a move on a running
// opponent.
// - Step 0: starts move move_num + 1 for this slot, sets its animation 0 (mode 3), next step.
// - Step 1: the pair follows the opponent (scale 2.0); at the animation's end the hit lands, the move is
//   counted and, unless move_chain_check keeps it going, pair_slot is cleared, the state goes to 0x2B now,
//   the frame is applied and the grapple lead dropped.
void state_4F_catch_whipped_runner_attacker() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        wrestler_start_move(w, (s8)g_cur_slot, (s16)(w->move_num + 1));
        w = g_cur_wrestler;
        s16 anim = anim_style(w, 0);
        wrestler_set_anim(w, anim, 3);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 1:
        pair_follow(w, g_cur_opponent, nullptr, 2.0f, 0, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        apply_damage(w, w, g_cur_opponent);
        move_use_count(w);
        if (move_chain_check(w, g_cur_opponent) != 0)
            return;
        w->pair_slot = -1;
        wrestler_set_state_now(w, state::SettleAfterAnimation);
        anim_end_apply(w);
        w->flags_lo &= (u32)~flags_lo::PairLeader;  // drop the grapple lead (flags_hi half of the mask is all ones)
        return;
    default:
        return;
    }
}

// N64 0x800A3970: handler of state 0x50 (caught runner): the runner's side of state 0x4F.
// - Step 0: takes the opponent's move animation 1 (mode 2), places the pair with pair_scripted_place,
//   next step, and runs step 1 in the same frame.
// - Step 1: pair_slide_step(w, null), the pair follows the opponent (scale 2.0); at the animation's end
//   anim_end_apply, wrestler_settle_pose, move_aftermath_check(opponent, w, 2).
void state_50_catch_whipped_runner_defender() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s16 anim = anim_style(g_cur_opponent, 1);
        w = g_cur_wrestler;
        wrestler_set_anim(w, anim, 2);
        pair_scripted_place(w, g_cur_opponent);
        w->state_step = (s16)(w->state_step + 1);
    }
        // fall through
    case 1:
        w = g_cur_wrestler;
        pair_slide_step(w, nullptr);  // a1 = 0: only w slides (the callee null-checks a1)
        pair_follow(w, g_cur_opponent, nullptr, 2.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_settle_pose(w);
        move_aftermath_check(g_cur_opponent, g_cur_wrestler, 2);
        return;
    default:
        return;
    }
}

// N64 0x800A3A74: handler of state 0x51 (combo move): the attacker's side of a combo move.
// - The pair follows the opponent (scale 4.0) every frame.
// - While the opponent's flags_lo lacks 0x800000, at anim_frame == anim_player[16] with the opponent's
//   flags_lo 0x1000000 set, it sets its own flags_lo 0x800000 and takes the opponent's move animation 1
//   (no state change here: state_52 on the other side reacts to the bit).
// - The hit lands at anim_frames_left == 1; at the animation's end the move is counted and, unless
//   move_chain_check keeps it going, the pair is released and the state goes to 0x2B.
void state_51_chain_move_attacker() {
    Wrestler *w = g_cur_wrestler;
    pair_follow(w, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
    Wrestler *o = g_cur_opponent;
    w = g_cur_wrestler;
    // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
    if (!(o->flags_lo & flags_lo::ReversalPlayed) && w->anim_frame == (s32)w->anim_player[16] &&  // +0x378
        (o->flags_lo & flags_lo::MoveReversal)) {
        w->flags_lo |= flags_lo::ReversalPlayed;
        s16 anim = anim_style(o, 1);  // the opponent's record (a0 still holds it)
        wrestler_set_anim(w, anim, 1);
    }
    w = g_cur_wrestler;
    if (w->anim_frames_left == 1)
        apply_damage(w, w, g_cur_opponent);
    if (w->anim_frames_left > 0)
        return;
    move_use_count(w);
    if (move_chain_check(w, g_cur_opponent) != 0)
        return;
    w->pair_slot = -1;
    w->flags_lo &= (u32)~flags_lo::PairLeader;  // drop the grapple lead (flags_hi half of the mask is all ones)
    anim_end_apply(w);
    wrestler_set_state_now(w, state::SettleAfterAnimation);
}

// N64 0x800A3BFC: handler of state 0x52 (combo received): the defender's side of a combo move.
// - The pair follows the opponent (scale 4.0) every frame.
// - When the opponent's flags_lo has 0x800000 (it reversed), the two swap: this wrestler takes its move
//   animation 0, goes to 0x51 combo_move with the grapple lead and pair_slot = the opponent; the opponent
//   goes to 0x52, loses the lead, pair_slot -1, pair_other = this slot.
// - At the animation's end: anim_end_apply, wrestler_settle_pose, move_aftermath_check(opponent, w, 2).
void state_52_chain_move_defender() {
    Wrestler *w = g_cur_wrestler;
    pair_follow(w, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
    // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
    if (g_cur_opponent->flags_lo & flags_lo::ReversalPlayed) {
        w = g_cur_wrestler;
        s16 anim = anim_style(w, 0);
        wrestler_set_anim(w, anim, 1);
        wrestler_set_state(w, state::ChainMoveAttacker);
        wrestler_set_state(g_cur_opponent, state::ChainMoveDefender);
        w = g_cur_wrestler;
        Wrestler *o = g_cur_opponent;
        w->flags_lo |= flags_lo::PairLeader;  // flags_hi half of the mask is 0
        o->flags_lo &= (u32)~flags_lo::PairLeader;  // flags_hi half of the mask is all ones
        w->pair_slot = (s8)g_cur_opp_slot;
        o->pair_slot = -1;
        o->pair_other = (s8)g_cur_slot;
    }
    w = g_cur_wrestler;
    if (w->anim_frames_left > 0)
        return;
    anim_end_apply(w);
    wrestler_settle_pose(w);
    move_aftermath_check(g_cur_opponent, g_cur_wrestler, 2);
}

// N64 0x800A3D74: handler of state 0x53 (floor grapple attacker): the pair follows the opponent (scale
// 4.0), the hit lands at anim_frames_left == 1, and at the animation's end, unless move_chain_check keeps
// it going, the pair is released and the state goes to 0x2B. No move_use_count here.
void state_53_carry_move_attacker() {
    Wrestler *w = g_cur_wrestler;
    pair_follow(w, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
    w = g_cur_wrestler;
    if (w->anim_frames_left == 1)
        apply_damage(w, w, g_cur_opponent);
    if (w->anim_frames_left > 0)
        return;
    if (move_chain_check(w, g_cur_opponent) != 0)
        return;
    w->pair_slot = -1;
    w->flags_lo &= (u32)~flags_lo::PairLeader;  // drop the grapple lead (flags_hi half of the mask is all ones)
    anim_end_apply(w);
    wrestler_set_state_now(w, state::SettleAfterAnimation);
}

// N64 0x800A3E54: chain-move receiver (state 0x54): follows the opponent and, when the animation ends,
// applies the last frame, runs wrestler_settle_pose and the move's aftermath with the opponent as attacker.
void state_54_carry_move_defender()
{
    pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
    if (g_cur_wrestler->anim_frames_left > 0) return;
    anim_end_apply(g_cur_wrestler);
    wrestler_settle_pose(g_cur_wrestler);
    move_aftermath_check(g_cur_opponent, g_cur_wrestler, 2);
}

// N64 0x800A3ED4: handler of states 0x24, 0x55 and 0x56: runs state_24_weapon_ground_attack_body.
void state_24_weapon_ground_attack()
{
    state_24_weapon_ground_attack_body();
}

// N64 0x800A3EF0: dive knockdown, receiver side (state 0x57).
// - step 0: settle the lying animation, next step.
// - step 1: play 4039 (flags_lo 0x200000 set) or 4038 in mode 6, apply the hit of rec_c's move, next step.
// - step 2: keep in bounds; when the animation ends, apply the last frame, go down (0x2C) at step 1 with
//   escape lowered by 15, and run the move's aftermath with rec_c as attacker.
void state_57_hit_while_down()
{
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        lying_anim_settle(w);
        g_cur_wrestler->state_step++;
        break;
    case 1: {
        // The original tests flags_hi & 0 (always clear) as well, a 64-bit flag test the compiler split.
        s32 anim = 4039;
        if ((w->flags_hi & 0) == 0 && (w->flags_lo & flags_lo::FaceDown) == 0) anim = 4038;
        wrestler_set_anim(g_cur_wrestler, anim, 6);
        apply_damage(g_cur_rec_c, g_cur_rec_c, g_cur_wrestler);
        g_cur_wrestler->state_step++;
        break;
    }
    case 2:
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0) break;
        anim_end_apply(w);
        wrestler_set_state_now(g_cur_wrestler, state::LyingDown);
        w = g_cur_wrestler;
        w->state_step = 1;
        w->escape = (s16)((u16)w->escape - 15);  // lhu / addiu / sh in the original
        move_aftermath_check(g_cur_rec_c, w, 1);
        break;
    }
}

// N64 0x800A442C: state 0x5A, the counter that takes the opponent's weapon: follows the opponent while
// playing an animation picked by counter_bits, takes the weapon when the first animation ends, then a
// second animation; at its end stamps move 26, applies the hit to the opponent and settles (0x2B).
// - step 0: play 4123 / 4104 / 4127 / 4112 by counter_bits (the last matching bit wins) in mode 2, place
//   the pair, move_stat_count with 0x27 (counter_bits & 0x6000) or 0x26, count the move use, next step,
//   and fall into step 1 this frame.
// - step 1: slide step; when the animation ends, take the opponent's weapon and play 4125 / 4119 / 4129 /
//   4121 by counter_bits in mode 0, next step.
// - step 2: when the animation ends, wrestler_set_generic_move(26), apply the hit, apply the last frame, settle
//   (0x2B), clear pair_slot to -1 and flags_lo 0x40000000 (grapple lead).
void state_5A_weapon_take_away_attacker()
{
    pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
    Wrestler *w = g_cur_wrestler;
    u16 bits = w->counter_bits;  // read once here, used for both animation choices
    // The original keeps the animation in s1 and leaves it as the caller had it when none of the bits
    // below is set. The only caller chain (wrestler_tick 0x800BC41C -> wrestler_update -> g_state_handlers)
    // enters with s1 = 0x10000000, which the sll/sra to s16 turns into 0, so 0 is exact.
    s32 anim = 0;
    switch (w->state_step) {
    case 0:
        if (bits & (counter_bits::WeaponSwing20 | counter_bits::WeaponStrike41)) anim = 4123;
        if (bits & counter_bits::WeaponSwing21) anim = 4104;
        if (bits & (counter_bits::WeaponSwing23 | counter_bits::WeaponStrike42)) anim = 4127;
        if (bits & counter_bits::WeaponSwing24) anim = 4112;
        wrestler_set_anim(w, (s16)anim, 2);
        pair_scripted_place(g_cur_wrestler, g_cur_opponent);
        move_stat_count(g_cur_wrestler, (g_cur_wrestler->counter_bits & counter_bits::RunningWeaponStrike) ? 0x27 : 0x26);
        move_use_count(g_cur_wrestler);
        g_cur_wrestler->state_step++;
        w = g_cur_wrestler;
        [[fallthrough]];  // the original continues into step 1 this frame
    case 1:
        pair_slide_step(w, nullptr);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0) break;
        object_hand_over(w, g_cur_opponent);
        if (bits & (counter_bits::WeaponSwing20 | counter_bits::WeaponStrike41)) anim = 4125;
        if (bits & counter_bits::WeaponSwing21) anim = 4119;
        if (bits & (counter_bits::WeaponSwing23 | counter_bits::WeaponStrike42)) anim = 4129;
        if (bits & counter_bits::WeaponSwing24) anim = 4121;
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 0);
        g_cur_wrestler->state_step++;
        break;
    case 2:
        if (w->anim_frames_left > 0) break;
        wrestler_set_generic_move(w, 26);
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_opponent);
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        w = g_cur_wrestler;
        w->pair_slot = -1;
        w->flags_hi &= 0xFFFFFFFF;  // as the original (a 64-bit mask split in two)
        w->flags_lo &= (u32)~flags_lo::PairLeader;  // clear 0x40000000, grapple lead
        break;
    }
}

// N64 0x800A4660: state 0x5B, the struck side of state 0x5A's counter: follows the opponent while playing
// an animation picked by the opponent's counter_bits, then a second one, then applies the last frame and
// runs wrestler_settle_pose.
// - step 0: pick 4122 / 4103 / 4126 / 4111 by the opponent's counter_bits (the last matching bit wins),
//   move the position to the pelvis, play it in mode 2, next step.
// - step 1: when the animation ends, play 4124 / 4118 / 4128 / 4120 the same way in mode 0, next step.
// - step 2: when the animation ends, apply the last frame and run wrestler_settle_pose.
void state_5B_weapon_take_away_defender()
{
    pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
    Wrestler *w = g_cur_wrestler;
    u16 bits = g_cur_opponent->counter_bits;
    // The original keeps the animation in s0 and leaves it as the caller had it when none of the bits
    // below is set. The only caller chain (wrestler_tick 0x800BC41C -> wrestler_update -> g_state_handlers)
    // enters with s0 = 0, so 0 is exact.
    s32 anim = 0;
    switch (w->state_step) {
    case 0:
        if (bits & (counter_bits::WeaponSwing20 | counter_bits::WeaponStrike41)) anim = 4122;
        if (bits & counter_bits::WeaponSwing21) anim = 4103;
        if (bits & (counter_bits::WeaponSwing23 | counter_bits::WeaponStrike42)) anim = 4126;
        if (bits & counter_bits::WeaponSwing24) anim = 4111;
        wrestler_move_pos_to_pelvis(w);
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 2);
        g_cur_wrestler->state_step++;
        break;
    case 1:
        if (w->anim_frames_left > 0) break;
        if (bits & (counter_bits::WeaponSwing20 | counter_bits::WeaponStrike41)) anim = 4124;
        if (bits & counter_bits::WeaponSwing21) anim = 4118;
        if (bits & (counter_bits::WeaponSwing23 | counter_bits::WeaponStrike42)) anim = 4128;
        if (bits & counter_bits::WeaponSwing24) anim = 4120;
        wrestler_set_anim(w, (s16)anim, 0);
        g_cur_wrestler->state_step++;
        break;
    case 2:
        if (w->anim_frames_left > 0) break;
        anim_end_apply(w);
        wrestler_settle_pose(g_cur_wrestler);
        break;
    }
}

// N64 0x800A4E68: handler of state 0x60 (climbing): runs state_60_drop_down_body.
void state_60_drop_down()
{
    state_60_drop_down_body();
}

// N64 0x800A4EBC: handler of state 0x63 (dive to the outside): runs state_63_running_move_off_the_side_body.
void state_63_running_move_off_the_side()
{
    state_63_running_move_off_the_side_body();
}

// N64 0x800A4ED8: handler of state 0x64: runs state_64_rope_taunt_body.
void state_64_rope_taunt()
{
    state_64_rope_taunt_body();
}

// N64 0x800A4EF4: handler of states 0x65 and 0x66: runs state_65_apron_move_body.
void state_65_apron_move()
{
    state_65_apron_move_body();
}

// N64 0x800A4F10: handler of state 0x67: runs state_67_apron_dive_move271_body.
void state_67_apron_dive_move271()
{
    state_67_apron_dive_move271_body();
}

// N64 0x800A4F2C: handler of state 0x68 (running on the apron + A): only calls its body,
// state_68_apron_dive_move272_body (0x800DCFBC).
void state_68_apron_dive_move272() {
    state_68_apron_dive_move272_body();
}

// N64 0x800A4F48: handler of state 0x69: only calls its body, state_69_apron_to_ring_move_body (0x800DD370).
void state_69_apron_to_ring_move() {
    state_69_apron_to_ring_move_body();
}

// N64 0x800A4F64: handler of state 0x6A: only calls its body, state_6A_running_flying_move_body (0x800DD188).
void state_6A_running_flying_move() {
    state_6A_running_flying_move_body();
}

// N64 0x800A4FB8: state 0x71, rolling out of the ring: a 60-frame wait in one animation, then the roll
// animation, then a slide out along the ring side's vector until out of bounds, then state 0x60.
// flags_hi 0x10 is set every frame; flags_lo 0x200000 picks the animation variant and is cleared at the roll.
// - Step 0: 4037 (flags_lo 0x200000) / 4036, mode 1; the timer (+0x16) at 60; on into step 1.
// - Step 1: the timer counts down; when it goes below 0: 3891 (0x200000) / 3885, mode 1, clear 0x200000.
// - Step 2: once the animation is over: anim_pick(0, word 0x800F9B0C), mode 1; the ring zone into
//   dir; step_vec x / z from the f32 pair table 0x800E3248 by zone; the slot's facing (0x800F9B18 record
//   +12) from the s32 table 0x800E3238 by zone; flags_lo 0x10000000.
// - Step 3: turn toward that facing (341 a frame), move by step_vec, and once keep_in_bounds_self(1.0, 0, 2)
//   reports out, state 0x60.
void state_71_roll_out_of_ring() {
    Wrestler *w = g_cur_wrestler;
    w->flags_hi |= flags_hi::Busy;
    w->flags_lo |= 0;
    switch (w->state_step) {
    case 0: {
        s32 anim = (w->flags_lo & flags_lo::FaceDown) ? 4037 : 4036;
        wrestler_set_anim(w, anim, 1);
        w = g_cur_wrestler;
        w->count_timer = 60;
        w->state_step = (s16)(w->state_step + 1);
    }
    // fall through
    case 1: {
        w = g_cur_wrestler;
        w->count_timer = (u16)(w->count_timer - 1);
        if ((s16)w->count_timer >= 0)
            return;
        s32 anim = (w->flags_lo & flags_lo::FaceDown) ? 3891 : 3885;
        wrestler_set_anim(w, anim, 1);
        w = g_cur_wrestler;
        s16 step = w->state_step;
        w->flags_hi &= 0xFFFFFFFFu;
        w->flags_lo &= (u32)~flags_lo::FaceDown;
        w->state_step = (s16)(step + 1);
        return;
    }
    case 2: {
        if (w->anim_frames_left > 0)
            return;
        // 0x800F9B0C: its word passed as anim_pick's third argument (as in rv_down.cpp).
        s16 anim = anim_pick(w, 0, (s32)mem_u32(A_OPP_DISTANCE));
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        s32 zone = ring_zone_of(&g_cur_wrestler->pos);
        w = g_cur_wrestler;
        w->dir = (s16)zone;
        // 0x800E3248: f32 pairs (x, z) by ring zone, the roll's slide vector
        w->step_vec.x = mem_f32(0x800E3248u + 8u * (u32)(s32)w->dir);
        w->step_vec.z = mem_f32(0x800E324Cu + 8u * (u32)(s32)w->dir);
        // 0x800E3238: s32 by ring zone, the facing to roll out at; into the slot's record at 0x800F9B18 (+12)
        mem_w32(A_SLOT_PLACE_FACING + 16u * (u32)(s32)(s8)g_cur_slot, mem_u32(0x800E3238u + 4u * (u32)(s32)w->dir));
        s16 step = w->state_step;
        w->flags_hi |= 0;
        w->flags_lo |= flags_lo::RunAgain;
        w->state_step = (s16)(step + 1);
        return;
    }
    case 3:
        wrestler_turn_toward(w, mem_s32(A_SLOT_PLACE_FACING + 16u * (u32)(s32)(s8)g_cur_slot), 341, 0);
        wrestler_translate(g_cur_wrestler, &g_cur_wrestler->step_vec);
        if ((u16)keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2) != 0)
            wrestler_set_state(g_cur_wrestler, state::DropDown);
        return;
    default:
        return;
    }
}

// N64 0x800A525C: handler of state 0x72 (holding for the partner): only calls its body,
// state_72_rear_lift_attacker_body (0x800C86C8).
void state_72_rear_lift_attacker() {
    state_72_rear_lift_attacker_body();
}

// N64 0x800A52B0: handler of state 0x75 (carried): only calls its body, state_75_carry_defender_body
// (0x800C94CC).
void state_75_carry_defender() {
    state_75_carry_defender_body();
}

// N64 0x800A52CC: state 0x76, a double-team move's attacker: placed by the victim, its own move, then the
// slide in and the move with both partners (pair_slot / pair_slot2), then unpaired into state 0x2B.
// - Step 0: double_team_place into the slot's 0x800F9B18 record; the move 138 / 139 / 140 by flags78 0x800 /
//   0x1000 / 0x2000 (the last bit set wins); the move animation part by flags78 (0x1800: bit 0x4000; 0x2000:
//   bit 0x40), mode 2; move_stat_count(65), move_use_count; on into step 1.
// - Step 1: double_team_slide toward the opponent's record; done: step 2.
// - Step 2: pair_follow with the two pair records (4.0, 0, 0xFFFFE); when the animation is over: pair_slot
//   -1, flags_lo 0x40000000 cleared, pair_slot2 -1, anim_end_apply, state 0x2B now.
void state_76_double_team_first_attacker() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        double_team_place(w, g_cur_opponent, A_SLOT_PLACES + 16u * (u32)(s32)(s8)g_cur_slot);
        w = g_cur_wrestler;
        u32 team_flags = w->flags78;
        s32 move = 0;
        bool move_set = false;
        if (team_flags & flags78::DoubleTeamFront) { move = 138; move_set = true; }
        if (team_flags & flags78::DoubleTeamBothRear) { move = 139; move_set = true; }
        if (team_flags & flags78::DoubleTeamOneRear) { move = 140; move_set = true; }
        // ? With none of the three bits the original passes the caller's s0.
        if (!move_set) RV_UNDECOMPILED("state_76_double_team_first_attacker: move from the caller's s0 (no flags78 0x800/0x1000/0x2000)");
        wrestler_start_move(w, (s8)g_cur_slot, (s16)move);
        w = g_cur_wrestler;
        team_flags = w->flags78;
        s32 anim_part = 0;
        bool part_set = false;
        if (team_flags & (flags78::DoubleTeamFront | flags78::DoubleTeamBothRear)) { anim_part = (team_flags >> 14) & 1; part_set = true; }
        if (team_flags & flags78::DoubleTeamOneRear) { anim_part = (team_flags >> 6) & 1; part_set = true; }
        // ? With neither 0x1800 nor 0x2000 the original passes the caller's s1.
        if (!part_set) RV_UNDECOMPILED("state_76_double_team_first_attacker: animation part from the caller's s1");
        s16 anim = anim_style(w, (s16)anim_part);
        wrestler_set_anim(g_cur_wrestler, anim, 2);
        move_stat_count(g_cur_wrestler, 65);
        move_use_count(g_cur_wrestler);
        w = g_cur_wrestler;
        w->state_step = (s16)(w->state_step + 1);
    }
    // fall through
    case 1: {
        u8 done = double_team_slide(g_cur_wrestler, g_cur_opponent, g_cur_rec_d,
                                    A_SLOT_PLACES + 16u * (u32)(s32)(s8)g_cur_slot,
                                    A_SLOT_PLACES + 16u * (u32)(s32)(s8)g_cur_opp_slot);
        if (done != 0) {
            w = g_cur_wrestler;
            w->state_step = (s16)(w->state_step + 1);
        }
        return;
    }
    case 2: {
        s32 first_slot = w->pair_slot;
        s32 second_slot = w->pair_slot2;
        // The original does not check the pair slots.
        if ((u32)first_slot >= 4) RV_UNDECOMPILED("state_76_double_team_first_attacker: pair_slot out of range");
        if ((u32)second_slot >= 4) RV_UNDECOMPILED("state_76_double_team_first_attacker: pair_slot2 out of range");
        pair_follow(w, &g_wrestlers[first_slot], &g_wrestlers[second_slot], 4.0f, 0, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        w->pair_slot = -1;
        w->flags_hi &= 0xFFFFFFFFu;
        w->flags_lo &= (u32)~flags_lo::PairLeader;
        g_cur_wrestler->pair_slot2 = -1;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        return;
    }
    default:
        return;
    }
}

// N64 0x800A553C: state 0x77, a double-team move's partner: placed by the victim, the animation of the
// partner record's (g_cur_rec_d) move, the slide in, then the move alongside the opponent and rec_d, with
// rec_d's spirit gain on the last frame, then state 0x2B.
// - Step 0: double_team_place; the move animation part by flags78 (0x1800: bit 0x4000; 0x2000: bit 0x40)
//   from g_cur_rec_d's move, mode 2; move_stat_count(65), move_use_count; on into step 1.
// - Step 1: double_team_slide toward the opponent's record; done: step 2.
// - Step 2: pair_follow(opponent, rec_d, 4.0, 0, 0xFFFFE); on the last frame (1) the spirit from rec_d's
//   byte +0x391; when the animation is over, anim_end_apply and state 0x2B now.
void state_77_double_team_partner() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        double_team_place(w, g_cur_opponent, A_SLOT_PLACES + 16u * (u32)(s32)(s8)g_cur_slot);
        u32 team_flags = g_cur_wrestler->flags78;
        s32 anim_part = 0;
        bool part_set = false;
        if (team_flags & (flags78::DoubleTeamFront | flags78::DoubleTeamBothRear)) { anim_part = (team_flags >> 14) & 1; part_set = true; }
        if (team_flags & flags78::DoubleTeamOneRear) { anim_part = (team_flags >> 6) & 1; part_set = true; }
        // ? With neither 0x1800 nor 0x2000 the original passes the caller's s0.
        if (!part_set) RV_UNDECOMPILED("state_77_double_team_partner: animation part from the caller's s0");
        s16 anim = anim_style(g_cur_rec_d, (s16)anim_part);
        wrestler_set_anim(g_cur_wrestler, anim, 2);
        move_stat_count(g_cur_wrestler, 65);
        move_use_count(g_cur_wrestler);
        w = g_cur_wrestler;
        w->state_step = (s16)(w->state_step + 1);
    }
    // fall through
    case 1: {
        u8 done = double_team_slide(g_cur_wrestler, g_cur_opponent, g_cur_rec_d,
                                    A_SLOT_PLACES + 16u * (u32)(s32)(s8)g_cur_slot,
                                    A_SLOT_PLACES + 16u * (u32)(s32)(s8)g_cur_opp_slot);
        if (done != 0) {
            w = g_cur_wrestler;
            w->state_step = (s16)(w->state_step + 1);
        }
        return;
    }
    case 2:
        pair_follow(w, g_cur_opponent, g_cur_rec_d, 4.0f, 0, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left == 1) {
            // rec_d +0x391: s8 in its move parameters, the spirit the move gives
            wrestler_add_spirit(w, (s8)g_cur_rec_d->move_params[5]);
            w = g_cur_wrestler;
        }
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        return;
    default:
        return;
    }
}

// N64 0x800A572C: state 0x78: plays part 2 of rec_c's move alongside rec_c and rec_d; the move's hit lands
// on rec_c on the last frame, and at the end the aftermath check, or wrestler_settle_pose when it says no.
// - Step 0: anim_style(rec_c, 2), mode 0; the position snapped onto point_120 (vec_sub +
//   wrestler_translate); position and facing copied into the slot's 0x800F9B18 record; step 1.
// - Step 1: pair_follow(rec_c, rec_d, 4.0, 0, 0xFFFFE); on frame 1 apply_damage(rec_c, rec_c, w); when the
//   animation is over, anim_end_apply, then move_aftermath_check(rec_c, w, 2), wrestler_settle_pose if 0.
void state_78_double_team_victim() {
    Wrestler *w = g_cur_wrestler;
    s16 step = w->state_step;
    if (step == 0) {
        s16 anim = anim_style(g_cur_rec_c, 2);
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        w = g_cur_wrestler;
        Vec3 delta;
        vec_sub(&w->pos, &w->point_120, &delta);
        wrestler_translate(g_cur_wrestler, &delta);
        w = g_cur_wrestler;
        // The slot's 16-byte record at 0x800F9B18: position x, y, z, then the facing (word copies).
        u32 rec = A_SLOT_PLACES + 16u * (u32)(s32)(s8)g_cur_slot;
        mem_wf32(rec, w->pos.x);
        mem_wf32(rec + 4, w->pos.y);
        mem_wf32(rec + 8, w->pos.z);
        mem_w32(rec + 12, (u32)w->facing);
        w = g_cur_wrestler;
        w->state_step = (s16)(w->state_step + 1);
    } else if (step == 1) {
        pair_follow(w, g_cur_rec_c, g_cur_rec_d, 4.0f, 0, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left == step)
            apply_damage(g_cur_rec_c, g_cur_rec_c, w);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if ((u8)move_aftermath_check(g_cur_rec_c, g_cur_wrestler, 2) == 0)
            wrestler_settle_pose(g_cur_wrestler);
    }
}

// N64 0x800A58BC: state 0x79, caught striking on the apron: the floor-grapple placement and animation, the
// slide, then the move kept in bounds from frame 44, the hit on the opponent at the end, unpaired into 0x2B.
// - Step 0: floor_grapple_anim with the slot's facing word (0x800F9B18 record +12); move_stat_count(84),
//   move_use_count; on into step 1.
// - Step 1: scripted_slide_step to that facing; done: step 2.
// - Step 2: from anim frame 44 keep_in_bounds_self(2.0, 0, 0xFFFFE); when the animation is over,
//   apply_damage(w, w, opponent), pair_slot -1, flags_lo 0x40000000 cleared, anim_end_apply,
//   state 0x2B now.
void state_79_grapple_from_floor_attacker() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        floor_grapple_anim(w, g_cur_opponent, A_SLOT_PLACE_FACING + 16u * (u32)(s32)(s8)g_cur_slot);
        move_stat_count(g_cur_wrestler, 84);
        move_use_count(g_cur_wrestler);
        w = g_cur_wrestler;
        w->state_step = (s16)(w->state_step + 1);
        // fall through
    case 1:
        if ((u8)scripted_slide_step(g_cur_wrestler, mem_s32(A_SLOT_PLACE_FACING + 16u * (u32)(s32)(s8)g_cur_slot)) != 0) {
            w = g_cur_wrestler;
            w->state_step = (s16)(w->state_step + 1);
        }
        return;
    case 2:
        if (w->anim_frame >= 44)
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        apply_damage(w, w, g_cur_opponent);
        w = g_cur_wrestler;
        w->pair_slot = -1;
        w->flags_hi &= 0xFFFFFFFFu;
        w->flags_lo &= (u32)~flags_lo::PairLeader;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        return;
    default:
        return;
    }
}

// N64 0x800A5A40: state 0x7A, the defender of the floor-to-ring grapple (pair 0x79 / 0x7A from grapple_start_pair):
// placed and animated by floor_grapple_anim, slides there over 6 frames, and at the end of the animation takes
// the move's hit by the animation it played, then the move's end.
// - Step 0: floor_grapple_anim(self, opponent, the facing word +12 of this slot's 16-byte record at 0x800F9B18).
// - Step 1: scripted_slide_step toward that facing; on its done result, step 2.
// - Step 2: when the animation ends: anims 4276 / 4270 / 4278 give moves 32 / 31 / 30, which stamp the move's
//   texture and apply its hit (apply_damage(self, opponent, self)); then apply_anim_frame and wrestler_settle_pose.
void state_7A_grapple_from_floor_defender() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        // the facing word of this slot's record in the 0x800F9B18 table (16 bytes per slot; lb: signed slot)
        floor_grapple_anim(w, g_cur_opponent, A_SLOT_PLACE_FACING + ((u32)(s32)(s8)g_cur_slot << 4));
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        if ((u8)scripted_slide_step(g_cur_wrestler, mem_s32(A_SLOT_PLACE_FACING + ((u32)(s32)(s8)g_cur_slot << 4))) != 0)
            g_cur_wrestler->state_step++;
        return;
    case 2: {
        if (w->anim_frames_left > 0)
            return;
        s32 move = 0;
        s16 anim = w->anim_id;
        if (anim == 4276)
            move = 32;
        else if (anim < 4277) {
            if (anim == 4270)
                move = 31;
        } else if (anim == 4278) {
            move = 30;
        }
        if (move != 0) {
            wrestler_set_generic_move(g_cur_wrestler, move);
            apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);
        }
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        return;
    }
    default:
        return;
    }
}

// N64 0x800A5BA4: state 0x7B, the catcher of the caught-flying pair (0x7B / 0x7C): copies the opponent's side
// (dir), picks move 120 when the opponent's facing is within 1024 of that side's angle, else move 121 with
// flags78 0x40 (from behind); plays the move's animation 0 sliding into place; the hit lands on the last frame
// but one, and at the end, unless move_chain_check carries on, it unlinks and settles.
// - Step 0: dir from the opponent; angle_diff(opponent facing, s32 at 0x800E3CC0 + 4 x dir); wrestler_start_move,
//   the move's animation 0 (mode 2), move_stat_count(self, 0), move_use_count, pair_scripted_place(self, null).
// - Step 1: pair_slide_step(self, null); at anim_frames_left 1 apply_damage(self, self, opponent); at the end,
//   move_chain_check(self, opponent); if 0: pair_slot -1, flags_lo 0x40000000 cleared, apply_anim_frame, 0x2B.
void state_7B_catch_flyer_attacker() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        Wrestler *o = g_cur_opponent;
        s16 dir = (s16)o->dir;
        w->dir = dir;
        // s32 per side at 0x800E3CC0 (No Mercy's A_CORNER_IN_ANGLES, rv_aerial.cpp); dir not checked by the original
        s32 diff = angle_diff(o->facing, mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)dir));
        s16 move;
        if (abs_i(diff) < 1024) {
            move = 120;
        } else {
            move = 121;
            g_cur_wrestler->flags78 |= flags78::Rear;  // from behind
        }
        wrestler_start_move(g_cur_wrestler, (s8)g_cur_slot, move);
        wrestler_set_anim(g_cur_wrestler, (s16)anim_style(g_cur_wrestler, 0), 2);
        move_stat_count(g_cur_wrestler, 0);
        move_use_count(g_cur_wrestler);
        pair_scripted_place(g_cur_wrestler, nullptr);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    }
    case 1:
        pair_slide_step(g_cur_wrestler, nullptr);
        w = g_cur_wrestler;
        if (w->anim_frames_left == 1) {
            apply_damage(w, w, g_cur_opponent);
            w = g_cur_wrestler;
        }
        if (w->anim_frames_left > 0)
            return;
        if ((u8)move_chain_check(w, g_cur_opponent) != 0)
            return;
        w = g_cur_wrestler;
        w->pair_slot = -1;
        w->flags_hi &= 0xFFFFFFFF;  // ? a 64-bit mask's high word: a no-op load/and/store
        w->flags_lo &= (u32)~flags_lo::PairLeader;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        return;
    default:
        return;
    }
}

// N64 0x800A627C: state 0x87, the attacker of the floor-to-apron grapple (pair 0x87 / 0x88 from
// grapple_start_pair; not an elimination state): placed and animated by floor_grapple_anim, slides over 6
// frames, and at the end of the animation applies the move's hit, unlinks and settles.
// - Step 0: floor_grapple_anim(self, opponent, the facing word of this slot's 0x800F9B18 record);
//   move_stat_count(self, 84), move_use_count.
// - Step 1: scripted_slide_step toward that facing; on its done result, step 2.
// - Step 2: at the end of the animation apply_damage(self, self, opponent), pair_slot -1, flags_lo
//   0x40000000 cleared, apply_anim_frame, 0x2B.
void state_87_grapple_from_floor_to_apron_attacker() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        // the facing word of this slot's record in the 0x800F9B18 table (16 bytes per slot; lb: signed slot)
        floor_grapple_anim(w, g_cur_opponent, A_SLOT_PLACE_FACING + ((u32)(s32)(s8)g_cur_slot << 4));
        move_stat_count(g_cur_wrestler, 84);
        move_use_count(g_cur_wrestler);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        if ((u8)scripted_slide_step(g_cur_wrestler, mem_s32(A_SLOT_PLACE_FACING + ((u32)(s32)(s8)g_cur_slot << 4))) != 0)
            g_cur_wrestler->state_step++;
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        apply_damage(w, w, g_cur_opponent);
        w = g_cur_wrestler;
        w->pair_slot = -1;
        w->flags_hi &= 0xFFFFFFFF;  // ? a 64-bit mask's high word: a no-op load/and/store
        w->flags_lo &= (u32)~flags_lo::PairLeader;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        return;
    default:
        return;
    }
}

// N64 0x800A63D8: state 0x88, the defender of the floor-to-apron grapple (pair 0x87 / 0x88; not an elimination
// state): placed and animated by floor_grapple_anim, slides over 6 frames, and at the end of the animation the
// move's end (apply_anim_frame, wrestler_settle_pose).
void state_88_grapple_from_floor_to_apron_defender() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        // the facing word of this slot's record in the 0x800F9B18 table (16 bytes per slot; lb: signed slot)
        floor_grapple_anim(w, g_cur_opponent, A_SLOT_PLACE_FACING + ((u32)(s32)(s8)g_cur_slot << 4));
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        if ((u8)scripted_slide_step(g_cur_wrestler, mem_s32(A_SLOT_PLACE_FACING + ((u32)(s32)(s8)g_cur_slot << 4))) != 0)
            g_cur_wrestler->state_step++;
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_settle_pose(g_cur_wrestler);
        return;
    default:
        return;
    }
}

// N64 0x800A67B0: state 0x8B, the attacker of the apron grapple pair 0x8B / 0x8C: calls its body.
void state_8B_running_grapple_attacker() {
    state_8B_running_grapple_attacker_body();
}

// N64 0x800A67CC: state 0x8C, the defender of the apron grapple pair 0x8B / 0x8C: calls its body.
void state_8C_running_grapple_defender() {
    state_8C_running_grapple_defender_body();
}

// N64 0x800A67E8: state 0x8D, off-screen weapon fetch: the wrestler is hidden, runs, and comes back in.
// - He runs (animation 3694) for 30 frames, during which a press of A, B, L or R (pressed 0xC030, standard
//   N64 bits) once rolls chance_roll 3 for a weapon.
// - Then he is turned to face in (dir 2, x 0, facing from 0x800E3C98), handed the weapon (weapon_pick_type 2)
//   if the roll won, and runs back in, shown again below z 1250 and running (state 3) below z 1210.
// - Every frame: flags_hi 0x10 (busy).
// - Step 0: count_timer 0, model hidden, move_stat_count(opponent, 85), move_use_count(opponent).
// - Step 1: anim 3694 (mode 1), move by step_vec; the first press (state_counter 0x01 clear) rolls chance_roll
//   (self, null, 3): a win sets state_counter 0x02; the press sets 0x01. count_timer 30: a won roll whose
//   weapon_pick_type(self, 2) returns 0 loses 0x02; then dir 2, pos.x 0, facing from 0x800E3C98, step_vec from
//   walk_speed(self, null, 2) along the facing; step 2.
// - Step 2: the base animation 10 (mode 1), move by step_vec; z below 1250: model shown; z below 1210: with
//   0x02, flags86 0x24 cleared and 0x03 set; state 3 (run) at step 2, flags_lo 0x01000000 cleared.
void state_8D_fetch_weapon_off_screen() {
    Wrestler *w = g_cur_wrestler;
    w->flags_hi |= flags_hi::Busy;
    w->flags_lo |= 0;  // ? a 64-bit or's low word: a no-op load/or/store
    switch (w->state_step) {
    case 0:
        w->count_timer = 0;
        wrestler_model_visible((s8)w->slot, 0);
        move_stat_count(g_cur_opponent, 85);
        move_use_count(g_cur_opponent);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        wrestler_set_anim(g_cur_wrestler, 3694, 1);
        wrestler_translate(g_cur_wrestler, &g_cur_wrestler->step_vec);
        w = g_cur_wrestler;
        // state_counter is used as flags here: 0x01 the press is spent, 0x02 the weapon roll won
        if (!(w->state_counter & 1) && (g_cur_pressed & (btn::A | btn::B | btn::L | btn::R))) {
            if ((u8)chance_roll(w, nullptr, 3) != 0)
                g_cur_wrestler->state_counter |= 2;
            g_cur_wrestler->state_counter |= 1;
            w = g_cur_wrestler;
        }
        w->count_timer++;
        if ((s16)w->count_timer < 30)
            return;
        if (w->state_counter & 2) {
            if ((u8)weapon_pick_type(w, 2) == 0)
                g_cur_wrestler->state_counter &= 0xFFFD;
        }
        w = g_cur_wrestler;
        w->dir = ring_side::Near;
        w->pos.x = 0.0f;  // stored as the word 0
        w->facing = mem_s32(0x800E3C98);  // ? s32 angle constant at 0x800E3C98 (8 bytes before the side angles at 0x800E3CA0)
        {
            f32 speed = walk_speed(w, nullptr, 2);
            vec_from_angle(g_cur_wrestler->facing, speed, &g_cur_wrestler->step_vec);
        }
        g_cur_wrestler->state_step++;
        return;
    case 2:
        wrestler_set_anim(g_cur_wrestler, (s16)anim_pick(w, 10, 0), 1);
        wrestler_translate(g_cur_wrestler, &g_cur_wrestler->step_vec);
        w = g_cur_wrestler;
        if ((f64)w->pos.z < 1250.0)
            wrestler_model_visible((s8)w->slot, 1);
        w = g_cur_wrestler;
        if (!((f64)w->pos.z < 1210.0))
            return;
        if (w->state_counter & 2)
            w->flags86 = (u16)((w->flags86 & (u16)~(flags86::AtOpponent | flags86::Whipped)) |
                               (flags86::Directed | flags86::ToSide));
        wrestler_set_state_now(g_cur_wrestler, state::Running);
        w = g_cur_wrestler;
        w->state_step = 2;
        w->flags_hi &= 0xFFFFFFFF;  // ? a 64-bit mask's high word: a no-op load/and/store
        w->flags_lo &= (u32)~flags_lo::MoveReversal;
        return;
    default:
        return;
    }
}

// N64 0x800A6AD8: state 0x8E, the get-up end of the stay-down pair: calls its body.
void state_8E_side_roll_get_up() {
    state_8E_side_roll_get_up_body();
}

// N64 0x800A6B2C: state 0x91, a pose chosen by the d-pad held (most likely the pre-match pose, set from outside
// the match overlay).
// - Step 0: pos.x, pos.z and the facing zeroed; animation 6223, or 4932 (left 0x200), 4933 (right 0x100),
//   4191 (up 0x800), 4192 (down 0x400), the last of these held winning.
// - Step 1: at the animation's end, stand.
void state_91_unused_test_pose() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        u16 buttons = g_cur_buttons;
        s32 anim = 6223;
        w->pos.x = 0.0f;  // stored as the word 0
        w->pos.z = 0.0f;  // stored as the word 0
        w->facing = 0;
        if (buttons & btn::DLeft)
            anim = 4932;
        if (buttons & btn::DRight)
            anim = 4933;
        if (buttons & btn::DUp)
            anim = 4191;
        if (buttons & btn::DDown)
            anim = 4192;
        wrestler_set_anim(w, anim, 0);
        g_cur_wrestler->state_step++;
        return;
    }
    case 1:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_state_now(w, state::Standing);
        return;
    default:
        return;
    }
}

// N64 0x800A6E44: puts `w` in `state_w` and `o` in `state_o` at once as a linked pair.
// - Both get step, counter and state_flags 0, flags_hi 0x108 cleared and 0x10 set, flags_lo 0x10000000 cleared,
//   input_apron_dpad(.., 0, 0, 0), pair_slot / pair_slot2 -1 and flags_lo 0x40000000 cleared.
// - pair_link_clear_others then unlinks any wrestler whose pair_slot / pair_slot2 named either of them.
// - Then the link: w flags_lo 0x60000000, o 0x20000000 (both flags_hi 0x10); w->pair_slot = o,
//   w->pair_other -1, the two opponents each other, o->pair_other = w.
void wrestler_pair_set_state_move(Wrestler *w, s32 state_w, Wrestler *o, s32 state_o) {
    w->state = (s16)state_w;
    w->state_step = 0;
    w->state_counter = 0;
    w->state_flags = 0;
    w->flags_hi = (w->flags_hi & (u32)~(flags_hi::PushingDazed | flags_hi::RunStrikeCamera)) | flags_hi::Busy;
    w->flags_lo = (w->flags_lo & (u32)~flags_lo::RunAgain) | 0;
    input_apron_dpad(w, 0, 0, 0);
    w->pair_slot = -1;
    w->pair_slot2 = -1;
    w->flags_hi &= 0xFFFFFFFF;  // ? a 64-bit mask's high word: a no-op load/and/store
    w->flags_lo &= (u32)~flags_lo::PairLeader;

    o->state = (s16)state_o;
    o->state_step = 0;
    o->state_counter = 0;
    o->state_flags = 0;
    o->flags_hi = (o->flags_hi & (u32)~(flags_hi::PushingDazed | flags_hi::RunStrikeCamera)) | flags_hi::Busy;
    o->flags_lo = (o->flags_lo & (u32)~flags_lo::RunAgain) | 0;
    input_apron_dpad(o, 0, 0, 0);
    o->pair_slot = -1;
    o->pair_slot2 = -1;
    o->flags_hi &= 0xFFFFFFFF;  // ? a 64-bit mask's high word: a no-op load/and/store
    o->flags_lo &= (u32)~flags_lo::PairLeader;

    pair_link_clear_others(w);
    pair_link_clear_others(o);

    w->flags_hi |= flags_hi::Busy;
    w->flags_lo |= (flags_lo::Updated | flags_lo::PairLeader);
    o->flags_hi |= flags_hi::Busy;
    o->flags_lo |= flags_lo::Updated;
    w->pair_slot = (s8)o->slot;
    w->pair_other = -1;
    w->opponent = (s8)o->slot;
    o->opponent = (s8)w->slot;
    o->pair_other = (s8)w->slot;
}

// N64 0x800A712C: the xz distance and angle from a's point_120 to b's point_120; stores the angle in *angle and
// the distance in *distance, each only when its pointer is non-null.
void wrestler_dist_angle(Wrestler *a, Wrestler *b, s32 *angle, f32 *distance) {
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;
    } offset;  // sp+16: vec_xz_dist_angle's out record
    vec_xz_dist_angle(&a->point_120, &b->point_120, &offset);
    if (angle != nullptr)
        *angle = offset.angle;  // sp+28
    if (distance != nullptr)
        *distance = offset.distance;  // sp+20
}

// N64 0x800A7188: on the last frame of the animation (anim_frames_left == 1), applies that frame and puts the
// wrestler into state 0x2B (recover) directly; returns 1 then, 0 otherwise.
// - state 0x2B, state_step / state_counter / state_flags cleared.
// - flags_hi: 0x108 cleared, 0x10 set; flags_lo: 0x10000000 cleared.
// - input_apron_dpad(w, 0, 0, 0), then flags_lo 0x10000000 set again.
s32 wrestler_to_recover(Wrestler *w) {
    if (w->anim_frames_left != 1)
        return 0;
    anim_end_apply(w);
    w->state = state::SettleAfterAnimation;
    w->state_step = 0;
    w->state_counter = 0;
    w->state_flags = 0;  // +0x360 (sh)
    w->flags_hi = (w->flags_hi & (u32)~(flags_hi::PushingDazed | flags_hi::RunStrikeCamera)) | flags_hi::Busy;
    w->flags_lo = (w->flags_lo & (u32)~flags_lo::RunAgain) | 0u;
    input_apron_dpad(w, 0, 0, 0);  // return value not used
    w->flags_hi = w->flags_hi | 0u;
    w->flags_lo = w->flags_lo | flags_lo::RunAgain;
    return 1;
}

// N64 0x800A72FC: sets up a slide of w's point_120 to *target over `frames` frames: vec_xz_step writes the
// per-frame step into step_vec.
void wrestler_slide_to(Wrestler *w, Vec3 *target, s16 frames) {
    vec_xz_step(&w->point_120, target, frames, &w->step_vec);
}

// N64 0x800A7418: lists the other wrestlers by xz distance from *point, nearest first. list holds four 12-byte
// entries {s8 slot; f32 distance; s32 angle}; unused entries keep slot -1.
// - All four slots set to -1.
// - Each record i (0..3): skipped when its s16 +0x02 is -1, when i is w's slot, when need_flags is nonzero and
//   the record has none of those flag bits, or when its flags_hi has 0x800; otherwise appended with the distance
//   and angle from *point to its point_120.
// - Then sorted by distance ascending (an exchange sort: entry j swaps with entry i when j's distance < i's).
void wrestler_dist_list(Wrestler *w, const Vec3 *point, void *list, u64 need_flags) {
    struct Entry {
        s8 slot;
        u8 pad[3];
        f32 distance;
        s32 angle;
    };
    Entry *entries = (Entry *)list;
    u32 need_hi = (u32)(need_flags >> 32);  // sp+96
    u32 need_lo = (u32)need_flags;          // sp+100
    for (s16 i = 0; i < 4; i++)
        entries[i].slot = -1;
    s16 count = 0;
    for (s16 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // ? the record is not in the match
            continue;
        if (i == (s8)w->slot)  // lb: the slot read signed
            continue;
        if (need_hi != 0 || need_lo != 0) {
            if ((other->flags_hi & need_hi) == 0 && (other->flags_lo & need_lo) == 0)
                continue;
        }
        if ((other->flags_hi & flags_hi::Airborne) != 0 || (other->flags_lo & 0) != 0)
            continue;
        struct {
            f32 dx;
            f32 distance;
            f32 dz;
            s32 angle;
        } offset;  // sp+16: vec_xz_dist_angle's out record
        vec_xz_dist_angle((Vec3 *)point, &other->point_120, &offset);
        Entry *entry = &entries[count];
        entry->slot = (s8)i;
        entry->distance = offset.distance;
        entry->angle = offset.angle;
        count++;
    }
    for (s16 i = 0; i < count - 1; i++) {
        for (s16 j = i + 1; j < count; j++) {
            if (entries[j].distance < entries[i].distance) {  // c.lt.s
                Entry swap = entries[i];
                entries[i] = entries[j];
                entries[j] = swap;
            }
        }
    }
}

// N64 0x800A76FC: the side (0..3) a d-pad direction points to.
// - A diagonal (dpad_diagonal_quadrant != -1) maps 0x900 / 0x500 / 0x600 / 0xA00 to 0 / 1 / 2 / 3, and moves
//   on to the next side ((side + 1) & 3) unless angle_diff(that side's angle, w's facing) is within [-512, 1536].
// - A straight direction maps 0x800 / 0x100 / 0x400 / 0x200 to 0 / 1 / 2 / 3.
s16 dpad_to_side_any(Wrestler *w, u16 dpad) {
    // ? s1 is not set before use: when dpad matches none of the listed values the original returns the
    // caller's s1 (only cleared on 0x900 / 0x800). The decomp starts at 0.
    s32 side = ring_side::Far;
    if ((s16)dpad_diagonal_quadrant(dpad) != ring_corner::None) {
        if (dpad == (btn::DUp | btn::DRight))
            side = ring_side::Far;
        if (dpad == (btn::DDown | btn::DRight))
            side = ring_side::Right;
        if (dpad == (btn::DDown | btn::DLeft))
            side = ring_side::Near;
        if (dpad == (btn::DUp | btn::DLeft))
            side = ring_side::Left;
        // 0x800E3C90: the four sides' facing angles (s32)
        s32 diff = angle_diff(mem_s32(A_SIDE_ANGLES + (u32)((s32)(s16)side * 4)), w->facing);
        if ((u32)(diff + 512) >= 2049u)
            side = (side + 1) & 3;
    } else {
        if (dpad == btn::DUp)
            side = ring_side::Far;
        if (dpad == btn::DRight)
            side = ring_side::Right;
        if (dpad == btn::DDown)
            side = ring_side::Near;
        if (dpad == btn::DLeft)
            side = ring_side::Left;
    }
    return (s16)side;
}

// N64 0x800A7C40: sets w's current move: move_slot (+0x384) and move_num, unpacks the move's 24-byte
// record (0x80075478 + move_slot * 6704 + move * 24) into move_params / move, and for moves below 239 sets
// flags_hi 0x40000000 from the move's flag 0x8000 (clears it otherwise).
void wrestler_start_move(Wrestler *w, s8 slot, s16 move) {
    w->move_slot = slot;  // sb / lb
    s32 moveset = w->move_slot;
    w->move_num = move;
    // 0x80075478: the move records, 6704 bytes per moveset slot, 24 per move
    move_record_unpack(w->move_params, A_MOVESETS + (u32)(moveset * 6704) + (u32)((s32)move * 24));
    if (move < 239) {
        if (w->move & 0x8000)
            w->flags_hi = w->flags_hi | flags_hi::FavouriteMove;  // flags_lo | 0
        else
            w->flags_hi = w->flags_hi & (u32)~flags_hi::FavouriteMove;  // flags_lo & 0xFFFFFFFF
    }
}

// N64 0x800A7D64: unpacks a 24-byte packed move record (RDRAM at rec, six words) into the move parameter bytes
// at params (w->move_params, N64 byte order) and the word at params + 32 (w->move).
// - The 6-bit fields at +5, +6, +22, +28, +29 are sign-extended (bit 0x20 copies into 0xC0).
void move_record_unpack(u8 *params, u32 rec) {
    u32 half;
    half = mem_u32(rec + 0) & 0x7FF;  // sh +0
    params[0] = (u8)(half >> 8);
    params[1] = (u8)half;
    half = (mem_u32(rec + 20) >> 5) & 0xFFF;  // sh +2
    params[2] = (u8)(half >> 8);
    params[3] = (u8)half;
    params[4] = (u8)((mem_u32(rec + 0) >> 11) & 0x3F);
    params[5] = (u8)((mem_u32(rec + 0) >> 17) & 0x3F);
    params[6] = (u8)((mem_u32(rec + 0) >> 23) & 0x3F);
    params[7] = (u8)(mem_u32(rec + 4) & 0x7);
    params[8] = (u8)((mem_u32(rec + 4) >> 3) & 0x7);
    params[9] = (u8)((mem_u32(rec + 4) >> 6) & 0x7);
    params[10] = (u8)((mem_u32(rec + 4) >> 9) & 0x7);
    params[11] = (u8)(mem_u32(rec + 8) & 0x1F);
    params[12] = (u8)((mem_u32(rec + 8) >> 5) & 0x1F);
    params[13] = (u8)((mem_u32(rec + 8) >> 10) & 0x1F);
    params[14] = (u8)(mem_u32(rec + 20) & 0x1F);
    params[15] = (u8)((mem_u32(rec + 12) >> 22) & 0x7);
    params[16] = (u8)((mem_u32(rec + 12) >> 28) & 0x7);
    params[17] = (u8)(mem_u32(rec + 16) & 0x7);
    params[18] = (u8)((mem_u32(rec + 16) >> 3) & 0x7);
    params[19] = (u8)(mem_u32(rec + 4) >> 28);
    params[20] = (u8)((mem_u32(rec + 4) >> 12) & 0xF);
    params[21] = (u8)((mem_u32(rec + 12) >> 25) & 0x7);
    params[22] = (u8)(mem_u16(rec + 12) & 0x3F);  // lhu: the word's upper half
    params[23] = (u8)mem_u32(rec + 12);
    params[24] = (u8)((mem_u32(rec + 8) >> 20) & 0x3F);
    params[25] = (u8)((mem_u32(rec + 8) >> 15) & 0x1F);
    params[26] = (u8)(mem_u32(rec + 12) >> 8);
    params[27] = (u8)(mem_u32(rec + 8) >> 26);
    params[28] = (u8)(mem_u16(rec + 4) & 0x3F);  // lhu: the word's upper half
    params[29] = (u8)((mem_u32(rec + 4) >> 22) & 0x3F);
    // sw +32: past move_params, the Wrestler's `move` word (host order, a named field)
    u32 move_word = mem_u32(rec + 16) >> 6;
    std::memcpy(params + 32, &move_word, 4);
    if (params[5] & 0x20)
        params[5] = (u8)(params[5] | 0xC0);
    if (params[6] & 0x20)
        params[6] = (u8)(params[6] | 0xC0);
    if (params[28] & 0x20)
        params[28] = (u8)(params[28] | 0xC0);
    if (params[29] & 0x20)
        params[29] = (u8)(params[29] | 0xC0);
    if (params[22] & 0x20)
        params[22] = (u8)(params[22] | 0xC0);
}

// N64 0x800A837C: counts a use of the current move: the u32 at 0x8007F0E4 + (slot * 87 + stat_category) * 8 goes
// up by one, saturating at 0xFFFFFFFF; nothing when stat_category is 87.
void move_use_count(Wrestler *w) {
    s32 category = w->stat_category;
    if (category == 87)
        return;
    s32 slot = (s8)w->slot;  // lb
    // 0x8007F0E4: per-wrestler move-use counters, 87 entries of 8 bytes per wrestler
    u32 counter_addr = 0x8007F0E4u + (u32)((slot * 87 + category) * 8);
    u32 uses = mem_u32(counter_addr);
    if (uses < 0xFFFFFFFFu)
        mem_w32(counter_addr, uses + 1);
}

// N64 0x800A8D14: the move slot to use for a reversal of w's current move: w's move_num plus 1..3, from the 2-bit
// entry for w's move id (move_params +0) in other's 400-byte table at 0x80064AE0 (index: the s8 at +32 of the
// record other->attrs points to).
s16 move_anim_offset(Wrestler *w, Wrestler *other) {
    s32 table_index = mem_s8(other->attrs + 32);  // attrs holds an N64 pointer
    // 0x80064AE0: 400 bytes per entry, four 2-bit fields per byte
    u32 table = A_BUILD_MOVE_VARIANTS + (u32)(table_index * 400);
    s32 move_id = (s16)(u16)(w->move_params[0] << 8 | w->move_params[1]);  // lh +0x38C
    s32 variant_bits = mem_u8(table + (u32)(move_id / 4)) >> ((move_id & 3) * 2);  // division rounds toward zero
    return (s16)((u16)w->move_num + (u32)((variant_bits & 3) + 1));  // lhu move_num
}

// N64 0x800A9128: for the taunt state: when flags_hi has 0x08000000, copies point_120's x and z into pos and puts
// pos on the apron line of the ring side ring_zone names (0: z 265, 1: x 265, 2: z -265, 3: x -265), returning 1;
// returns 0 otherwise.
u8 apron_line_snap(Wrestler *w) {
    if ((w->flags_hi & flags_hi::ApronLine) == 0 && (w->flags_lo & 0) == 0)
        return 0;
    f32 x = w->point_120.x;
    f32 z = w->point_120.z;
    w->pos.x = x;
    w->pos.z = z;
    switch (w->ring_zone) {
    case ring_side::Far:
        w->pos.z = 265.0f;  // 0x43848000
        break;
    case ring_side::Right:
        w->pos.x = 265.0f;
        break;
    case ring_side::Near:
        w->pos.z = -265.0f;  // 0xC3848000
        break;
    case ring_side::Left:
        w->pos.x = -265.0f;
        break;
    default:
        break;
    }
    return 1;
}

// N64 0x800A93C0: true when the match is over: the byte 0x800FADCF has bit 0x40, or any wrestler present
// (s16 +0x02 not -1) is in state 143 or has flags_lo 0x10.
// - The four records are walked in slot order; the first that matches returns 1.
u8 match_can_interrupt() {
    if (mem_u8(0x800FADCF) & match_flags1::MatchOver)  // ? match-end bit (the byte before A_RUNIN_FLAGS)
        return 1;
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)  // slot not in the match
            continue;
        if (w->state == state::RunIn)
            return 1;
        // The original tests the 64-bit flags pair with a high-word mask of 0: only flags_lo counts.
        if (w->flags_lo & flags_lo::NextEntrantPending)
            return 1;
    }
    return 0;
}

// N64 0x800A9488: while the opponent is in state 44 or 45, adds the wrestler's byte +0x36C to the
// opponent's escape counter (+0x18).
void taunt_hold_opponent(Wrestler *w, Wrestler *o) {
    // lhu of the state, minus 44, unsigned compare below 2.
    if ((u32)((u32)(u16)o->state - (u32)state::LyingDown) < 2u)
        o->escape = (s16)((u16)o->escape + w->anim_player[4]);  // lhu / sh
}

// N64 0x800AA9A0: CPU AI with the opponent on the floor: the early checks (ai_try_switch_target,
// ai_check_target_tag, ai_try_corner_climb), then mode 46 by the opponent's class, the perceived opponent escape
// and the distance, else a mode from a table.
// - Any early check that acts ends the decision.
// - Count-outs on (option byte 0x8007EF2C) with fewer than 4 counts left (0x800FACE8): table 0x800E3400.
// - With attrs +0x3C bits 0x1800: opponent class 9, perceived opponent escape 61 or more and a 400 chance:
//   mode 46 when the distance is over 280 (attrs +0x3C 0x800) or 490. Then opponent class 1 and a 200 chance:
//   the same distance test for mode 46.
// - Otherwise table 0x800E33DC.
void ai_vs_floor() {
    if (ai_try_switch_target())
        return;
    if (ai_check_target_tag())
        return;
    if (ai_try_corner_climb())
        return;
    // Count-out option on and the count-out count (counts left) under 4.
    if (mem_s8(A_COUNTOUT_OPTION) != countout::Off && mem_s8(A_COUNTOUT_LEFT) < 4) {
        ai_pick_mode_weighted(0x800E3400);
        return;
    }
    // The original tests the attrs 64-bit flags pair (+0x38 / +0x3C) with a high-word mask of 0.
    if (mem_u32(g_ai_self->attrs + 0x3C) & 0x1800) {
        AiBlock *b = g_ai_cur_block;
        if (b->opp_class == 9 && b->a28 >= 61 && chance_check(400)) {
            f32 limit;
            if (mem_u32(g_ai_self->attrs + 0x3C) & 0x800)
                limit = 280.0f;
            else
                limit = 490.0f;
            if (limit < g_ai_cur_block->dist_p) {
                ai_set_mode(ai_mode::GoOutsideToOpponent);
                return;
            }
        }
        if (g_ai_cur_block->opp_class == 1 && chance_check(200)) {
            f32 limit;
            if (mem_u32(g_ai_self->attrs + 0x3C) & 0x800)
                limit = 280.0f;
            else
                limit = 490.0f;
            if (limit < g_ai_cur_block->dist_p) {
                ai_set_mode(ai_mode::GoOutsideToOpponent);
                return;
            }
        }
    }
    ai_pick_mode_weighted(0x800E33DC);
}

// N64 0x800AABA0: CPU AI going from the apron to the floor: the early checks (ai_try_switch_target,
// ai_check_target_tag, ai_try_corner_climb), else mode 21.
void ai_vs_apron_to_floor() {
    if (ai_try_switch_target())
        return;
    if (ai_check_target_tag())
        return;
    if (ai_try_corner_climb())
        return;
    ai_set_mode(ai_mode::HeadForRing);
}

// N64 0x800AB0E8: CPU AI on the floor (flags_lo 0x100, not 0x8000): with a chance of 200 x (6 - counts
// left) when count-outs are on (none at 6 or more left), or 20 when they are off, switches to mode 21 and
// returns 1; else 0.
u8 ai_maybe_climb_in() {
    Wrestler *self = g_ai_self;
    // The original tests the 64-bit flags pair with a high-word mask of 0: only flags_lo counts.
    if (!(self->flags_lo & flags_lo::OnFloor))  // not on the floor
        return 0;
    if (self->flags_lo & flags_lo::Out)
        return 0;
    s16 chance = 20;
    if (mem_s8(A_COUNTOUT_OPTION) != countout::Off) {  // count-out option on
        s32 left = mem_s8(A_COUNTOUT_LEFT);  // count-out counts left
        if (left >= 6)
            return 0;
        chance = (s16)((6 - left) * 200);
    }
    if (!chance_check(chance))
        return 0;
    ai_set_mode(ai_mode::HeadForRing);
    return 1;
}

// N64 0x800AB2B4: CPU AI in a tag match (match type bit 0x02000000, not rule 0x00400000): presses
// (block +0x08 = 1) and returns 1 when it and its target (+0x353) stand on different sides of the
// 0x200 bit with the 0x80 (apron) / 0x40 (ring) bit set as below; else 0.
// - Self on the apron (0x80) without 0x200: target without 0x200 and on the apron -> act.
// - Then self in the ring (0x40) with 0x200: target without 0x200 and not in the ring -> act.
u8 ai_check_target_tag() {
    // lhu of the upper halves of g_match_type (0x8007E280) and g_match_rules (0x8007F0A0).
    if (!((u16)(g_match_type >> 16) & (u16)(match_type::Tag >> 16)))
        return 0;
    if ((u16)(g_match_rules >> 16) & (u16)(match_rules::NoTag >> 16))
        return 0;
    Wrestler *self = g_ai_self;
    // The original tests each 64-bit flags pair with a high-word mask of 0: only flags_lo counts.
    if (self->flags_lo & flags_lo::OnApron) {
        if (!(self->flags_lo & flags_lo::Legal)) {
            s8 target_slot = self->opponent;  // +0x353, lb
            if ((u32)target_slot >= 4) RV_UNDECOMPILED("ai_check_target_tag: target slot out of range");  // the original does not check
            Wrestler *target = &g_wrestlers[target_slot];
            if (!(target->flags_lo & flags_lo::Legal) && (target->flags_lo & flags_lo::OnApron)) {
                g_ai_cur_block->pressed = btn::CRight;  // tag
                return 1;
            }
        }
        self = g_ai_self;
    }
    if (!(self->flags_lo & flags_lo::InRing))
        return 0;
    if (!(self->flags_lo & flags_lo::Legal))
        return 0;
    s8 target_slot = self->opponent;  // +0x353, lb
    if ((u32)target_slot >= 4) RV_UNDECOMPILED("ai_check_target_tag: target slot out of range");  // the original does not check
    Wrestler *target = &g_wrestlers[target_slot];
    if (target->flags_lo & flags_lo::Legal)
        return 0;
    if (target->flags_lo & flags_lo::InRing)
        return 0;
    g_ai_cur_block->pressed = btn::CRight;  // tag
    return 1;
}

// N64 0x800AB560: CPU AI against a grappling opponent: a mode from a table by the distance; close in,
// with a chance of skill x 1.3, table 0x800E351C when the opponent is in state 68 with flags78 0x2.
// - Distance over 200: table 0x800E34A8; over 160: 0x800E34CC.
// - Else the chance (s16)(skill x 1.3, f64, truncated), then state 68 and flags78 0x2: 0x800E351C;
//   otherwise 0x800E3504.
void ai_vs_grappler() {
    AiBlock *b = g_ai_cur_block;
    f64 distance = (f64)b->dist_p;
    u32 table;
    if (200.0 < distance) {
        table = 0x800E34A8;
    } else if (160.0 < distance) {
        table = 0x800E34CC;
    } else {
        s16 chance = (s16)(s32)((f64)(s32)b->skill * 1.3);
        if (chance_check(chance) && g_ai_opp->state == state::GrappleAttempt && (g_ai_opp->flags78 & flags78::Strong))
            table = 0x800E351C;
        else
            table = 0x800E3504;
    }
    ai_pick_mode_weighted(table);
}

// N64 0x800AB780: CPU AI decision between a finisher and a grapple pick.
// - flags_lo 0x40000: mode 34.
// - Perceived opponent escape 81 or more: chance 40 x (the opponent slot's s16 at 0x800FAF50 / 3 + 1);
//   on success mode 34.
// - ai_pick_favourite; then mode 33 when +0x58 (body distance + 90) is under +0x3C (true distance).
// - flags_lo 0x80000: mode 13 when the perceived opponent spirit is under 10 and a 500 chance hits, else 10.
// - ai_decide_hurt, ai_pick_favourite, ai_try_corner_climb; last a table by a skill chance (0x800E3574 on
//   success, 0x800E3594 otherwise).
void ai_decide_grapple_or_finish() {
    // The original tests each 64-bit flags pair with a high-word mask of 0: only flags_lo counts.
    if (g_ai_self->flags_lo & flags_lo::Special) {
        ai_set_mode(ai_mode::TauntAtOpponent);
        return;
    }
    if (g_ai_cur_block->a28 >= 81) {  // perceived opponent escape
        // s16 per slot at 0x800FAF50 (No Mercy's finisher_heat), read lhu, by the opponent's slot (lb).
        s16 heat = (s16)mem_u16(A_LAST_HEALTH_CHANGE + (u32)((s32)(s8)g_ai_opp->slot * 2));
        s16 third = (s16)(heat / 3);
        if (chance_check((s16)((third + 1) * 40))) {
            ai_set_mode(ai_mode::TauntAtOpponent);
            return;
        }
    }
    if (ai_pick_favourite())
        return;
    AiBlock *b = g_ai_cur_block;
    if (b->body_dist < b->dist) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    if (g_ai_self->flags_lo & flags_lo::FinisherMode) {
        if (b->a26 < 10 && chance_check(500))  // perceived opponent spirit
            ai_set_mode(ai_mode::Grapple);
        else
            ai_set_mode(ai_mode::PickUpDownedOpponent);
        return;
    }
    if (ai_decide_hurt())
        return;
    if (ai_pick_favourite())
        return;
    if (ai_try_corner_climb())
        return;
    u32 table;
    if (chance_check(g_ai_cur_block->skill))
        table = 0x800E3574;
    else
        table = 0x800E3594;
    ai_pick_mode_weighted(table);
}

// N64 0x800ABC40: CPU AI at middle range: over 100 away, with a skill chance, mode 7; under 130 away, a
// mode from table 0x800E35E0; else mode 33.
void ai_decide_mid() {
    AiBlock *b = g_ai_cur_block;
    if (100.0 < (f64)b->dist_p) {
        if (chance_check(b->skill)) {
            ai_set_mode(ai_mode::EvadeAndCounter);
            return;
        }
    }
    if ((f64)g_ai_cur_block->dist_p < 130.0) {
        ai_pick_mode_weighted(0x800E35E0);
        return;
    }
    ai_set_mode(ai_mode::WalkToDownedOpponent);
}

// N64 0x800ABD50: CPU AI against a cornered opponent: mode 34 with perceived opponent escape 91 or more,
// perceived opponent health under 40 and a 50 chance; else a mode from a table.
// - Over 160 away: 0x800E3634 when a skill chance hits, else 0x800E3640.
// - Closer: 0x800E361C when the perceived opponent escape is under 31, else 0x800E3610.
void ai_vs_cornered() {
    AiBlock *b = g_ai_cur_block;
    if (b->a28 >= 91 && b->a24 < 40 && chance_check(50)) {
        ai_set_mode(ai_mode::TauntAtOpponent);
        return;
    }
    b = g_ai_cur_block;
    u32 table;
    if (160.0 < (f64)b->dist_p) {
        if (chance_check(b->skill))
            table = 0x800E3634;
        else
            table = 0x800E3640;
    } else {
        if (b->a28 < 31)
            table = 0x800E361C;
        else
            table = 0x800E3610;
    }
    ai_pick_mode_weighted(table);
}

// N64 0x800ABE20: AI against an opponent near a turnbuckle: sets block +0x00 to 4, then picks AI mode 39, 40,
// 41 or 42 from the CPU's flags_lo (0x40 / 0x80 / 0x100), the corner distance on the opponent's side
// (block corners[opponent dir]), the opponent's state (10, steps 3/4/7) and skill chances. Without any of the
// three flags it sets no mode.
// - flags_lo 0x40:
//   - Corner distance over 380 -> 39.
//   - Else the opponent in state 10 at step 3, 4 or 7 and a skill chance: corner distance under 200 -> 41,
//     else step 3 -> 42, else 40.
//   - Otherwise a skill chance -> 40, else 39.
// - flags_lo 0x80: 40.
// - flags_lo 0x100: corner distance under 380 -> 40, else 39.
void ai_vs_turnbuckle() {
    AiBlock *block = g_ai_cur_block;
    Wrestler *self = g_ai_self;
    s16 mode;
    block->a00 = 4;
    // 64-bit flag tests: the flags_hi half is masked with 0 (never set) throughout.
    if (self->flags_lo & flags_lo::InRing) {
        Wrestler *o = g_ai_opp;
        if ((u32)o->dir >= 4) RV_UNDECOMPILED("corner index (opponent dir) out of range");  // the original does not check
        f32 corner;
        corner = block->corners[o->dir];  // +0x48, indexed by the opponent's dir
        if ((f64)corner > 380.0) {
            mode = ai_mode::LongWait;
        } else if (o->state == state::TurnbucklePerch && ((u32)((u16)o->state_step) - 3 < 2 || o->state_step == 7) &&
                   chance_check(block->skill) != 0) {
            o = g_ai_opp;
            if ((u32)o->dir >= 4) RV_UNDECOMPILED("corner index (opponent dir) out of range");  // the original does not check
            corner = g_ai_cur_block->corners[o->dir];
            if ((f64)corner < 200.0)
                mode = ai_mode::WalkOutOfCorner;
            else if (o->state_step == 3)
                mode = ai_mode::WalkOutOfCornerAlternate;
            else
                mode = ai_mode::DodgeDive;
        } else {
            if (chance_check(g_ai_cur_block->skill) != 0)
                mode = ai_mode::DodgeDive;
            else
                mode = ai_mode::LongWait;
        }
    } else if (self->flags_lo & flags_lo::OnApron) {
        mode = ai_mode::DodgeDive;
    } else if (self->flags_lo & flags_lo::OnFloor) {
        Wrestler *o = g_ai_opp;
        if ((u32)o->dir >= 4) RV_UNDECOMPILED("corner index (opponent dir) out of range");  // the original does not check
        f32 corner;
        corner = block->corners[o->dir];
        if ((f64)corner < 380.0)
            mode = ai_mode::DodgeDive;
        else
            mode = ai_mode::LongWait;
    } else {
        return;
    }
    ai_set_mode(mode);
}

// N64 0x800AC0B4: AI when block +0x24 (health, by the symbol notes) is under 40: rolls to go to AI mode 5.
// Returns 1 when it set the mode, else 0.
// - With block +0x28 under 91: a chance of 100 x the match minutes; when it fails and the opponent's per-slot
//   s16 at 0x800FAF50 is under 15, returns 0.
// - The chance: 40 x that per-slot value + 20 x the match minutes, x 1.5 (f64, truncated) with flags_hi
//   0x40000000; passing it sets mode 5.
u8 ai_decide_hurt() {
    AiBlock *block = g_ai_cur_block;
    if (block->a24 >= 40)
        return 0;
    if (block->a28 < 91) {
        s16 minutes = mem_s16(A_MATCH_MINUTES);  // lh of the match clock's minutes
        if (chance_check((s16)(minutes * 100)) == 0) {
            // s16 per slot at 0x800FAF50 (No Mercy's finisher_heat); the slot is read with lb and not checked.
            if (mem_s16(A_LAST_HEALTH_CHANGE + (u32)((s32)(s8)g_ai_opp->slot * 2)) < 15)
                return 0;
        }
    }
    s16 heat = mem_s16(A_LAST_HEALTH_CHANGE + (u32)((s32)(s8)g_ai_opp->slot * 2));
    s16 minutes = mem_s16(A_MATCH_MINUTES);
    s32 chance = heat * 40 + minutes * 20;
    // 64-bit flag test: the flags_lo half is masked with 0 (never set).
    if (g_ai_self->flags_hi & flags_hi::FavouriteMove)
        chance = (s32)((f64)(s16)chance * 1.5);  // f64 at 0x800E4E78, trunc.w.d
    if (chance_check((s16)chance) == 0)
        return 0;
    ai_set_mode(ai_mode::PinDownedOpponent);
    return 1;
}

// N64 0x800AC208: AI: with a skill chance, picks one of the wrestler's two favourite moves (header +0x24 with
// block +0x24 at 65 or more, else header +0x26, each at a 500 chance; the header word less 1) and, when that move
// is one it knows, sets its AI mode. Returns 1 when it set a mode, else 0.
// - Block +0x58 below +0x3C: move 213 -> mode 47, 177 -> 56, 227 -> 48.
// - Otherwise: 175 -> 54, 176 -> 55, 177 -> 56, 196 -> 57, 198 -> 58, 200 -> 59, 202 -> 60, 213 -> 47, 227 -> 48.
u8 ai_pick_favourite() {
    if (chance_check(g_ai_cur_block->skill) == 0)
        return 0;
    s32 favourite = -1;
    if (g_ai_cur_block->a24 >= 65) {
        if (chance_check(500) != 0)
            favourite = mem_u16(g_ai_self->attrs + 0x24) - 1;  // attrs holds an N64 address: header u16 +0x24
    } else {
        if (chance_check(500) != 0)
            favourite = mem_u16(g_ai_self->attrs + 0x26) - 1;  // header u16 +0x26
    }
    s16 mode;
    AiBlock *block = g_ai_cur_block;
    if (block->body_dist < block->dist) {
        s16 move = (s16)favourite;
        if (move == 213)
            mode = ai_mode::RunToCornerAndClimb;
        else if (move < 214) {
            if (move != 177)
                return 0;
            mode = ai_mode::BackOffAndRunAtDownedOpponent;
        } else {
            if (move != 227)
                return 0;
            mode = ai_mode::WalkToEdgeAndDive;
        }
    } else {
        s16 index = (s16)(favourite - 175);
        if ((u32)(s32)index >= 53)
            return 0;
        // jump table 0x800E4E80
        switch (index) {
        case 0: mode = ai_mode::CLeftAtDownedOpponentVariant1; break;   // move 175
        case 1: mode = ai_mode::CLeftAtDownedOpponentVariant2; break;   // 176
        case 2: mode = ai_mode::BackOffAndRunAtDownedOpponent; break;   // 177
        case 21: mode = ai_mode::GroundGrappleFaceUp; break;            // 196
        case 23: mode = ai_mode::GroundGrappleFaceDown; break;          // 198
        case 25: mode = ai_mode::GroundGrappleFaceUpAlternate; break;   // 200
        case 27: mode = ai_mode::GroundGrappleFaceDownAlternate; break; // 202
        case 38: mode = ai_mode::RunToCornerAndClimb; break;            // 213
        case 52: mode = ai_mode::WalkToEdgeAndDive; break;              // 227
        default: return 0;
        }
    }
    ai_set_mode(mode);
    return 1;
}

// N64 0x800AC3A0: the body of state 0x4B, the strike combo (the attacker's side). Kept in bounds with the
// opponent (2.0, joints 0xFFFFE) every frame. Per-slot tables in RDRAM: 0x800EB420 the hits left, 0x800EB428 ..
// 0x800EB450 the two animations of moves 236 / 237 / 238, 0x800FAF8E the combo input word, 0x800F9B78 the meter.
// - Step 0: set moves 236, 237, 238 in turn and keep each one's animations 0 and 1; play 236's first; the hits
//   left are 10 with flags78 0x01 (SPECIAL), else 6 (the meter / 10 is stored first and overwritten); clear the
//   input word; step 1.
// - Step 1: at one frame left, step 2.
// - Step 2: play 237's first animation; on into step 3.
// - Step 3: with state_flags 0x01 (a buffered input) clear it and go to step 4; else read the input (step 4 when
//   given); at the end of the animation, clear pair_slot and flags_lo 0x40000000, the opponent to step 3, the
//   meter, the last frame and the settle state (43).
// - Step 4: strike_combo_next_move picks the next move; when it set flags78 0x80000 (a finishing move), placed
//   against the opponent, 238's first animation, one hit less, step 6 and the opponent step 7; else on the pelvis,
//   the move's animation 0, one hit less, input cleared, step 5 and the opponent to step 4 with state_flags 0x02
//   cleared.
// - Step 5: up to the hit frame (anim_player[9]) slide in front of the opponent (130 ahead of him, facing him);
//   at the hit frame tell the opponent (state_flags 0x04); if he did not counter (0x02 clear) count the move's
//   use, else on the last hit without flags78 0x400000 the opponent's countering animation; from 4 frames before
//   the end read the input (state_flags 0x01); at the end, with hits left, the opponent still in state 76 and no
//   flags78 0x400000, back to step 2 this frame; else the meter, the last frame, settle (43).
// - Step 6: slide with the pair; at the end the meter, the move's animation 0 and state 81.
void state_4B_strike_exchange_attacker_body() {
    keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 2.0f, 0x000FFFFE);
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s32 slot;
        wrestler_start_move(g_cur_wrestler, (s8)g_cur_slot, 236);
        s16 anim = anim_style(g_cur_wrestler, 0);
        mem_w16(0x800EB428u + (u32)((s32)(s8)g_cur_slot * 2), (u16)anim);
        anim = anim_style(g_cur_wrestler, 1);
        mem_w16(A_COMBO_OPEN_DEF_ANIM + (u32)((s32)(s8)g_cur_slot * 2), (u16)anim);
        wrestler_start_move(g_cur_wrestler, (s8)g_cur_slot, 237);
        anim = anim_style(g_cur_wrestler, 0);
        mem_w16(0x800EB438u + (u32)((s32)(s8)g_cur_slot * 2), (u16)anim);
        anim = anim_style(g_cur_wrestler, 1);
        mem_w16(A_COMBO_STRIKE_DEF_ANIM + (u32)((s32)(s8)g_cur_slot * 2), (u16)anim);
        wrestler_start_move(g_cur_wrestler, (s8)g_cur_slot, 238);
        anim = anim_style(g_cur_wrestler, 0);
        mem_w16(0x800EB448u + (u32)((s32)(s8)g_cur_slot * 2), (u16)anim);
        anim = anim_style(g_cur_wrestler, 1);
        slot = (s8)g_cur_slot;
        mem_w16(A_COMBO_FINISH_DEF_ANIM + (u32)(slot * 2), (u16)anim);
        wrestler_set_anim(g_cur_wrestler, mem_s16(0x800EB428u + (u32)(slot * 2)), 3);
        slot = (s8)g_cur_slot;
        // The hits left: first the meter (0x800F9B78, s16 per slot) / 10, then overwritten by 10 or 6.
        u32 hits_at = A_COMBO_HITS_LEFT + (u32)(slot * 2);
        mem_w16(hits_at, (u16)((s16)mem_u16(A_COMBO_METER + (u32)(slot * 2)) / 10));
        mem_w16(hits_at, (g_cur_wrestler->flags78 & flags78::FinisherMode) ? 10 : 6);  // flags78 0x01: SPECIAL
        mem_w16(A_DPAD_WORD + (u32)((s32)(s8)g_cur_slot * 2), 0);  // the combo input word
        g_cur_wrestler->state_step++;
        return;
    }
    case 1:
        if (w->anim_frames_left == 1)
            w->state_step++;
        return;
    case 2:
        wrestler_set_anim(w, mem_s16(0x800EB438u + (u32)((s32)(s8)g_cur_slot * 2)), 3);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 3: {
        w = g_cur_wrestler;
        u16 bits = w->state_flags;
        if (bits & 0x1) {
            w->state_flags = bits & 0xFFFE;
            w->state_step++;
            return;
        }
        // 0x800FAF78: an s8 input byte (No Mercy's ctx->in_byte?).
        if (strike_combo_input(w, g_cur_buttons, g_cur_pressed, mem_s8(A_CUR_IN_BYTE),
                               A_DPAD_WORD + (u32)((s32)(s8)g_cur_slot * 2)) != 0)
            g_cur_wrestler->state_step++;
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        w->pair_slot = -1;
        // 64-bit flag clear: the flags_hi half is ANDed with -1 (unchanged).
        w->flags_lo &= (u32)~flags_lo::PairLeader;
        g_cur_opponent->state_step = 3;
        strike_combo_meter(g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        return;
    }
    case 4: {
        s32 slot = (s8)g_cur_slot;
        strike_combo_next_move(w, g_cur_opponent, mem_u16(A_DPAD_WORD + (u32)(slot * 2)),
                            mem_s16(A_COMBO_HITS_LEFT + (u32)(slot * 2)));
        w = g_cur_wrestler;
        if (w->flags78 & flags78::ExchangeFinish) {
            pair_scripted_place(w, g_cur_opponent);
            wrestler_set_anim(g_cur_wrestler, mem_s16(0x800EB448u + (u32)((s32)(s8)g_cur_slot * 2)), 2);
            u32 hits_at = A_COMBO_HITS_LEFT + (u32)((s32)(s8)g_cur_slot * 2);
            mem_w16(hits_at, (u16)(mem_u16(hits_at) - 1));
            g_cur_wrestler->state_step = 6;
            g_cur_opponent->state_step = 7;
            return;
        }
        wrestler_move_pos_to_pelvis(w);
        wrestler_restart_anim(g_cur_wrestler, (s16)anim_style(g_cur_wrestler, 0), 2);
        slot = (s8)g_cur_slot;
        u32 hits_at = A_COMBO_HITS_LEFT + (u32)(slot * 2);
        mem_w16(hits_at, (u16)(mem_u16(hits_at) - 1));
        mem_w16(A_DPAD_WORD + (u32)(slot * 2), 0);
        g_cur_wrestler->state_step++;
        Wrestler *o = g_cur_opponent;
        o->state_step = 4;
        o->state_flags &= 0xFFFD;
        return;
    }
    case 5: {
        s16 frame = w->anim_frame;
        s32 hit_frame = w->anim_player[9];  // +0x371, lbu
        if (!(hit_frame < frame)) {
            // Slide to 130 in front of the opponent by the hit frame, turning to face him.
            Vec3 offset;
            Vec3 target = {};  // y is never set by the original (point_at_offset writes x and z only)
            Wrestler *o = g_cur_opponent;
            offset.x = 0.0f;
            offset.z = 130.0f;
            offset.y = 0.0f;  // ? not set by the original (sp+28 is left as it was); point_at_offset reads x and z only
            s16 frames = (s16)(hit_frame - frame + 1);
            point_at_offset(&o->point_120, &offset, o->facing, &target);
            vec_xz_step(&g_cur_wrestler->pos, &target, frames, &g_cur_wrestler->step_vec);
            wrestler_translate(g_cur_wrestler, &g_cur_wrestler->step_vec);
            s32 facing_him = angle_add(g_cur_opponent->facing, 2048);
            s32 turn = angle_diff(facing_him, g_cur_wrestler->facing);
            g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, RV_DIV(turn, frames));
        }
        w = g_cur_wrestler;
        if (w->anim_frame == w->anim_player[9]) {
            Wrestler *o = g_cur_opponent;
            o->state_flags |= 0x4;  // the hit lands this frame
            if (o->state_flags & 0x2) {  // the opponent countered
                if (mem_s16(A_COMBO_HITS_LEFT + (u32)((s32)(s8)g_cur_slot * 2)) == 0 && !(w->flags78 & flags78::ExchangeLastBlow)) {
                    // ? reads the opponent's move_params byte 0x17 (+0x3A3), where state 0x4C reads its own
                    if (o->move_params[0x17] != 0) {
                        wrestler_move_pos_to_pelvis(w);
                        wrestler_set_anim(g_cur_wrestler, (s16)anim_style(g_cur_opponent, 1), 2);
                    } else {
                        wrestler_set_anim(g_cur_wrestler, (s16)anim_style(o, 1), 1);
                    }
                }
            } else {
                move_use_count(w);
            }
        }
        w = g_cur_wrestler;
        if (!(w->anim_frame < (s32)w->anim_player[4] - 4)) {  // +0x36C, lbu
            if (strike_combo_input(w, g_cur_buttons, g_cur_pressed, mem_s8(A_CUR_IN_BYTE),
                                   A_DPAD_WORD + (u32)((s32)(s8)g_cur_slot * 2)) != 0)
                g_cur_wrestler->state_flags |= 0x1;  // input buffered for step 3
        }
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        if (mem_s16(A_COMBO_HITS_LEFT + (u32)((s32)(s8)g_cur_slot * 2)) != 0 && g_cur_opponent->state == state::StrikeExchangeDefender &&
            !(w->flags78 & flags78::ExchangeLastBlow)) {
            // Another hit: step 2, run again this frame (64-bit or: flags_hi | 0).
            w->state_step = 2;
            w->flags_lo |= flags_lo::RunAgain;
            return;
        }
        strike_combo_meter(g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);
        w = g_cur_wrestler;
        w->pair_slot = -1;
        w->flags_lo &= (u32)~flags_lo::PairLeader;  // 64-bit clear: flags_hi ANDed with -1
        return;
    }
    case 6:
        pair_slide_step(w, nullptr);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        strike_combo_meter(w);
        wrestler_set_anim(g_cur_wrestler, (s16)anim_style(g_cur_wrestler, 0), 1);
        wrestler_set_state(g_cur_wrestler, state::ChainMoveAttacker);
        return;
    default:
        return;
    }
}

// N64 0x800ACC48: the body of state 0x4C, receiving the strike combo (the defender's side). Kept in bounds with
// the opponent (2.0, joints 0xFFFFE) every frame. The animations come from the attacker's per-slot table entries
// (0x800EB430 / 0x800EB440 / 0x800EB450, by g_cur_opp_slot).
// - Step 0: the attacker's 236 animation 1; step 1.
// - Step 1: at its end 237's animation 1; step 2.
// - Step 2: replay 237's animation 1 at its end (waits for the attacker to move it on).
// - Step 3: the last frame and wrestler_settle_pose.
// - Step 4: replay as step 2; strike_combo_counter reads a counter; when the attacker's hit lands
//   (state_flags 0x04, cleared): countered (0x02) on the attacker's last hit without his flags78 0x400000 ->
//   the move's animation 0 (placed against him with move_params byte 0x17), step 6; countered otherwise -> the
//   move's animation 0 and apply_damage, step 5; either way move_stat_count(43) and move_use_count. Not
//   countered: the hit; when move_aftermath_check takes over, clear flags_lo 0x08000000 and stop; else the
//   attacker's animation 1, step 5. Then state_flags 0x02 cleared and the state runs again this frame.
// - Step 5: at the end of the animation, with hits left and the attacker still in state 75 without flags78
//   0x400000: 237's animation 1, step 2, run again; else the last frame and wrestler_settle_pose.
// - Step 6: (with move_params byte 0x17, after the slide) states 83 / 84 for the pair, flags_lo 0x40000000
//   moved to self, pair_slot / pair_other set.
// - Step 7: clear flags_lo 0x07800000, 238's animation 1; step 8.
// - Step 8: strike_combo_reversal; at the end the attacker's move animation 1 and state 82.
void state_4C_strike_exchange_defender_body() {
    keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 2.0f, 0x000FFFFE);
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, mem_s16(A_COMBO_OPEN_DEF_ANIM + (u32)((s32)(s8)g_cur_opp_slot * 2)), 3);
        g_cur_wrestler->state_step++;
        return;
    case 1:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, mem_s16(A_COMBO_STRIKE_DEF_ANIM + (u32)((s32)(s8)g_cur_opp_slot * 2)), 3);
        g_cur_wrestler->state_step++;
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        wrestler_restart_anim(w, mem_s16(A_COMBO_STRIKE_DEF_ANIM + (u32)((s32)(s8)g_cur_opp_slot * 2)), 3);
        return;
    case 3:
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        return;
    case 4: {
        if (w->anim_frames_left <= 0)
            wrestler_restart_anim(w, mem_s16(A_COMBO_STRIKE_DEF_ANIM + (u32)((s32)(s8)g_cur_opp_slot * 2)), 3);
        strike_combo_counter(g_cur_opponent, g_cur_wrestler, g_cur_buttons, g_cur_pressed);
        w = g_cur_wrestler;
        u16 bits = w->state_flags;
        if (!(bits & 0x4))  // the attacker's hit has not landed yet
            return;
        w->state_flags = bits & 0xFFFB;
        if (bits & 0x2) {  // countered
            if (mem_s16(A_COMBO_HITS_LEFT + (u32)((s32)(s8)g_cur_opp_slot * 2)) == 0 &&
                !(g_cur_opponent->flags78 & flags78::ExchangeLastBlow)) {
                if (w->move_params[0x17] != 0) {  // +0x3A3
                    wrestler_restart_anim(w, (s16)anim_style(w, 0), 2);
                    pair_scripted_place(g_cur_wrestler, g_cur_opponent);
                } else {
                    wrestler_restart_anim(w, (s16)anim_style(w, 0), 1);
                }
                g_cur_wrestler->state_step = 6;
            } else {
                wrestler_restart_anim(g_cur_wrestler, (s16)anim_style(g_cur_wrestler, 0), 1);
                apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_opponent);
                g_cur_wrestler->state_step++;
            }
            move_stat_count(g_cur_wrestler, 43);
            move_use_count(g_cur_wrestler);
        } else {
            apply_damage(g_cur_opponent, g_cur_opponent, w);
            if ((u8)move_aftermath_check(g_cur_opponent, g_cur_wrestler, 0) != 0) {
                g_cur_wrestler->flags_lo &= (u32)~flags_lo::FromBehind;  // 64-bit clear: flags_hi ANDed with -1
                return;
            }
            wrestler_restart_anim(g_cur_wrestler, (s16)anim_style(g_cur_opponent, 1), 1);
            g_cur_wrestler->state_step++;
        }
        w = g_cur_wrestler;
        w->state_flags &= 0xFFFD;
        w->flags_lo |= flags_lo::RunAgain;  // run the state again this frame (64-bit or: flags_hi | 0)
        return;
    }
    case 5: {
        if (w->anim_frames_left > 0)
            return;
        u32 slot_offset = (u32)((s32)(s8)g_cur_opp_slot * 2);
        if (mem_s16(A_COMBO_HITS_LEFT + slot_offset) != 0 && g_cur_opponent->state == state::StrikeExchangeAttacker &&
            !(g_cur_opponent->flags78 & flags78::ExchangeLastBlow)) {
            // Another hit coming: back to step 2, run again this frame.
            wrestler_set_anim(w, mem_s16(A_COMBO_STRIKE_DEF_ANIM + slot_offset), 3);
            w = g_cur_wrestler;
            w->state_step = 2;
            w->flags_lo |= flags_lo::RunAgain;
            return;
        }
        anim_end_apply(w);
        wrestler_settle_pose(g_cur_wrestler);
        return;
    }
    case 6: {
        if (w->move_params[0x17] != 0) {  // +0x3A3
            if ((u8)pair_slide_step(w, nullptr) == 0)
                return;
            w = g_cur_wrestler;
        }
        wrestler_set_state(w, state::CarryMoveAttacker);
        wrestler_set_state(g_cur_opponent, state::CarryMoveDefender);
        w = g_cur_wrestler;
        Wrestler *o = g_cur_opponent;
        w->flags_lo |= flags_lo::PairLeader;  // 64-bit or: flags_hi | 0
        u8 opp_slot = g_cur_opp_slot;
        o->flags_lo &= (u32)~flags_lo::PairLeader;  // 64-bit clear: flags_hi ANDed with -1
        w->pair_slot = (s8)opp_slot;
        g_cur_opponent->pair_slot = -1;
        g_cur_opponent->pair_other = (s8)g_cur_slot;
        return;
    }
    case 7:
        w->flags_lo &= (u32)~flags_lo::ReversalState;  // 64-bit clear: flags_hi ANDed with -1
        wrestler_set_anim(w, mem_s16(A_COMBO_FINISH_DEF_ANIM + (u32)((s32)(s8)g_cur_opp_slot * 2)), 3);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 8:
        strike_combo_reversal(g_cur_opponent, g_cur_wrestler, g_cur_pressed);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_anim(g_cur_wrestler, (s16)anim_style(g_cur_opponent, 1), 1);
        wrestler_set_state(g_cur_wrestler, state::ChainMoveDefender);
        return;
    default:
        return;
    }
}

// N64 0x800AD218: reads the strike combo's next input.
// - Returns 0 once the match is decided.
// - With flags78 0x01 (SPECIAL) and the input byte set: sets flags78 0x200000 (the special finish), returns 1.
// - Else with A or B pressed (0xC000): stores the pressed A/B bits with the held d-pad (0x0F00) in the per-slot
//   input word at `input_word_at` (an N64 address) and returns 1; else 0.
u8 strike_combo_input(Wrestler *w, u16 buttons, u16 pressed, s8 in_byte, u32 input_word_at) {
    if (match_can_interrupt() != 0)
        return 0;
    u32 flags = w->flags78;
    if ((flags & flags78::FinisherMode) & (u32)((u8)in_byte != 0)) {
        w->flags78 = flags | flags78::FinisherCalled;
        return 1;
    }
    u16 attack_buttons = pressed & (btn::A | btn::B);
    if (attack_buttons == 0)
        return 0;
    mem_w16(input_word_at, (u16)(attack_buttons | (buttons & btn::DPad)));
    return 1;
}

// N64 0x800AD2C4: picks the strike combo's next move from the stored input word and sets it (with
// move_stat_count(w, 0) after).
// - flags78 0x200001 both (SPECIAL with the finish input): flags78 0x80000, the own slot's move 58.
// - SPECIAL with A+B: flags78 0x80000, the opponent slot's move 60.
// - A: flags78 0x80000; Up (0x800) 23, else Down (0x400) 28, else 18; the own slot.
// - B: 33, Up 38, Down 43, 0x200 48, 0x100 53 (the last tested wins); kept at 0x800EB458 per slot and set; a
//   move with flag 0x80000 sets flags78 0x400000 and stays; else on the last hit (hits_left 1) 2 is added and the
//   move set again.
void strike_combo_next_move(Wrestler *w, Wrestler *o, u16 input, s16 hits_left) {
    u32 flags = w->flags78;
    if ((flags & (flags78::FinisherCalled | flags78::FinisherMode)) == (flags78::FinisherCalled | flags78::FinisherMode)) {
        w->flags78 = flags | flags78::ExchangeFinish;
        wrestler_start_move(w, (s8)w->slot, 58);
        move_stat_count(w, 0);
        return;
    }
    if ((flags & flags78::FinisherMode) && (input & (btn::A | btn::B)) == (btn::A | btn::B)) {
        w->flags78 = flags | flags78::ExchangeFinish;
        wrestler_start_move(w, (s8)o->slot, 60);
        move_stat_count(w, 0);
        return;
    }
    s32 move;
    if (input & btn::A) {  // A: the finishing grapple
        w->flags78 |= flags78::ExchangeFinish;
        if (input & btn::DUp)
            move = 23;
        else if (input & btn::DDown)
            move = 28;
        else
            move = 18;
    } else {  // B: the next hit
        move = 33;
        if (input & btn::DUp)
            move = 38;
        if (input & btn::DDown)
            move = 43;
        if (input & btn::DLeft)
            move = 48;
        if (input & btn::DRight)
            move = 53;
        mem_w16(0x800EB458u + (u32)((s32)(s8)w->slot * 2), (u16)move);
        wrestler_start_move(w, (s8)w->slot, (s16)move);
        if (w->move & 0x80000) {
            w->flags78 |= flags78::ExchangeLastBlow;
            move_stat_count(w, 0);
            return;
        }
        if (hits_left == 1)
            move += 2;
    }
    wrestler_start_move(w, (s8)w->slot, (s16)move);
    move_stat_count(w, 0);
}

// N64 0x800AD454: the defender's counter during a strike combo.
// - Needs: the two frames before the attacker's hit frame (anim_player[9]), a move with flag 0x01, the defender
//   free (flags_lo 0x09 clear) pressing 0x10, and a 250 chance against a SPECIAL attacker.
// - Then sets state_flags 0x02 and the counter move, both in the attacker's slot: the attacker's move_num + 1
//   while hits are left or with his flags78 0x400000, else move_anim_offset - 2.
void strike_combo_counter(Wrestler *att, Wrestler *def, u16 buttons, u16 pressed) {
    (void)buttons;  // passed, not read
    s32 hit_frame = att->anim_player[9];  // +0x371, lbu
    s16 frame = att->anim_frame;
    if (frame < hit_frame - 2)
        return;
    if (!(frame < hit_frame))
        return;
    if (!(att->move & 0x1))
        return;
    // 64-bit flag test: the flags_hi half is masked with 0.
    if (def->flags_lo & flags_lo::Noncombatant)
        return;
    if (!(pressed & btn::R))
        return;
    if (att->flags78 & flags78::FinisherMode) {  // SPECIAL
        if (chance_check(250) == 0)
            return;
    }
    def->state_flags |= 0x2;
    if (mem_s16(A_COMBO_HITS_LEFT + (u32)((s32)(s8)att->slot * 2)) != 0 || (att->flags78 & flags78::ExchangeLastBlow)) {
        wrestler_start_move(def, (s8)att->slot, (s16)(att->move_num + 1));
        return;
    }
    s16 anim_offset = move_anim_offset(att, def);
    wrestler_start_move(def, (s8)att->slot, (s16)(anim_offset - 2));
}

// N64 0x800AD574: the defender's reversal of the combo's last move.
// - Needs: not moves 58 / 60, a move with flag 0x01, the defender free (flags_lo 0x09 clear), not a SPECIAL
//   attacker against a defender without SPECIAL (flags_lo 0x80000), once only (flags_lo 0x04000000), and
//   A / B / 0x30 pressed.
// - chance_roll(kind 1) passing sets flags_lo 0x01000000 and the reversal move in the attacker's slot.
// - flags_lo 0x04000000 is set after any try.
void strike_combo_reversal(Wrestler *att, Wrestler *def, u16 pressed) {
    s16 move = att->move_num;
    if (!((move != 0x3A) & (move != 0x3C)))
        return;
    if (!(att->move & 0x1))
        return;
    // 64-bit flag tests: the flags_hi halves are masked with 0.
    if (def->flags_lo & flags_lo::Noncombatant)
        return;
    if ((att->flags_lo & flags_lo::FinisherMode) && !(def->flags_lo & flags_lo::FinisherMode))
        return;
    if (def->flags_lo & flags_lo::ReversalTried)
        return;
    if (!(pressed & (btn::A | btn::B | btn::L | btn::R)))
        return;
    if ((u8)chance_roll(def, att, 1) != 0) {
        def->flags_lo |= flags_lo::MoveReversal;
        wrestler_start_move(def, (s8)att->slot, move_anim_offset(att, def));
    }
    def->flags_lo |= flags_lo::ReversalTried;
}

// N64 0x800AD6D0: sets the slot's combo meter (s16 per slot at 0x800F9B78) to 10 x its hits left
// (0x800EB420), at least 30.
void strike_combo_meter(Wrestler *w) {
    s32 slot = (s8)w->slot;
    s16 hits = mem_s16(A_COMBO_HITS_LEFT + (u32)(slot * 2));
    mem_w16(A_COMBO_METER + (u32)(slot * 2), (u16)(hits * 10));
    u32 meter_at = A_COMBO_METER + (u32)((s32)(s8)w->slot * 2);
    if (mem_s16(meter_at) < 30)
        mem_w16(meter_at, 30);
}

// N64 0x800AD98C: ai_set_mode, then the rerun bit (flags_lo 0x10000000) on the CPU's own wrestler: the mode,
// step 0, the opponent's state noted (+0x2E), AI flags 0x07 cleared.
void ai_set_mode_now(s16 mode) {
    AiBlock *b = g_ai_cur_block;
    b->mode = mode;
    b->step = 0;
    b->opp_state_at_mode = g_ai_opp->state;
    b->flags &= ~(u32)ai_flags::ModeBits;
    Wrestler *self = g_ai_self;
    // A 64-bit OR of (flags_hi, flags_lo) with (0, 0x10000000): flags_hi is written back unchanged.
    self->flags_hi = self->flags_hi | 0u;
    self->flags_lo = self->flags_lo | flags_lo::RunAgain;  // rerun the state this frame
}

// N64 0x800ADA38: a weighted pick of the CPU's next mode.
// - The table in RDRAM: 6-byte entries (s16 threshold, u16 mode, u16 AI flags), ended by threshold -1.
// - Walks to the first entry whose threshold is not below a rand_pool_next roll (or the -1 entry).
// - Sets that entry's mode (step 0, the opponent's state noted, flags 0x07 cleared) with the entry's flags ORed
//   into the AI flags.
void ai_pick_mode_weighted(u32 table) {
    s16 roll = rand_pool_next();
    u32 entry = table;
    if (mem_s16(entry) != -1) {
        while (mem_s16(entry) < roll) {
            entry += 6;
            if (mem_s16(entry) == -1)
                break;
        }
    }
    AiBlock *b = g_ai_cur_block;  // the mode set inline
    b->mode = (s16)mem_u16(entry + 2);
    b->step = 0;
    b->opp_state_at_mode = g_ai_opp->state;
    b->flags &= ~(u32)ai_flags::ModeBits;
    b->flags |= (u32)mem_u16(entry + 4);
}

// N64 0x800ADAE4: the ring quarter of a wrestler from the signs of its point_120 x and z: x > 0 and z > 0: 0;
// x > 0 only: 1; neither: 2; z > 0 only: 3 (the comparisons are 0 < value, so 0 and NaN count as not above).
s32 ring_quadrant(const Wrestler *w) {
    if (0.0f < w->point_120.x) {
        if (0.0f < w->point_120.z)
            return ring_corner::FarRight;
        return ring_corner::NearRight;
    }
    if (0.0f < w->point_120.z)
        return ring_corner::FarLeft;
    return ring_corner::NearLeft;
}

// N64 0x800AE1B8: AI mode 0, think: the CPU's mode-0 choice (ai_choose_mode).
void ai_mode_0_think() {
    ai_choose_mode();
}

// N64 0x800AE37C: AI mode 2: a grapple attempt by A that hands over to mode 1 (engage) at its step 1.
// - Step 0: holds A (0x8000), step 1.
// - Step 1: standing (1) or in state 43 (0x2B settle): mode 1 at step 1 (the mode set inline with step 0,
//   then the step written 1); in the grapple attempt (68, 0x44): holds A; anything else: mode 0.
void ai_mode_2_grapple_approach() {
    AiBlock *b = g_ai_cur_block;
    s16 step = b->step;
    if (step == 0) {
        b->held = btn::A;  // A
        b->step = (s16)(b->step + 1);
        return;
    }
    if (step != 1)
        return;
    s16 self_state = g_ai_self->state;
    if (self_state == state::SettleAfterAnimation || self_state == state::Standing) {  // settle / standing
        b = g_ai_cur_block;  // mode 1 (engage) set inline, entered at its step 1
        b->mode = ai_mode::EngageNearbyOpponent;
        b->step = 0;
        s16 opp_state = g_ai_opp->state;
        b->step = 1;
        b->opp_state_at_mode = opp_state;
        b->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    if (self_state == state::GrappleAttempt) {  // 0x44 grapple attempt
        b->held = btn::A;  // A
        return;
    }
    b = g_ai_cur_block;  // mode 0 (think) set inline
    b->mode = ai_mode::Think;
    b->step = 0;
    b->opp_state_at_mode = g_ai_opp->state;
    b->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800AE75C: AI mode 5: holds L (0x20) for one frame, then mode 0.
void ai_mode_5_pin() {
    AiBlock *b = g_ai_cur_block;
    s16 step = b->step;
    if (step == 0) {
        b->held = btn::L;  // L
        b->step = (s16)(b->step + 1);
        return;
    }
    if (step != 1)
        return;
    b->mode = ai_mode::Think;  // think, set inline
    b->step = 0;
    b->flags &= ~(u32)ai_flags::ModeBits;
    b->opp_state_at_mode = g_ai_opp->state;
}

// N64 0x800AE7C8: AI mode 6: holds B (0x4000) through a strike, with the d-pad (0x0F00) added on a roll.
// - Step 0: holds B, step 1.
// - Step 1, in the strike (30, 0x1E): holds B.
//   - With AI flag 0x02: when the per-slot s16 at 0x800FABF4 is below the one at 0x800FABEC (64 bytes per slot)
//     holds 0x4F00 instead; when they differ otherwise, nothing more.
//   - Without the flag or when they are equal: on a 50% roll the d-pad (0x0F00) is added.
// - Step 1, in the strong strike (31, 0x1F): waits.
// - Step 1, anything else: mode 0.
void ai_mode_6_strong_strike() {
    AiBlock *b = g_ai_cur_block;
    s16 step = b->step;
    if (step == 0) {
        b->held = btn::B;  // B
        b->step = (s16)(b->step + 1);
        return;
    }
    if (step != 1)
        return;
    Wrestler *self = g_ai_self;
    s16 self_state = self->state;
    if (self_state == state::Strike) {  // 0x1E strike
        u32 flags = b->flags;
        b->held = btn::B;  // B
        if (flags & ai_flags::UseLearntTiming) {
            s8 slot = (s8)self->slot;
            // Per-slot 64-byte records at 0x800FABE8 (unknown): s16 +0x04 and +0x0C.
            s16 first = mem_s16(0x800FABECu + (u32)(slot * 64));
            s16 second = mem_s16(0x800FABF4u + (u32)(slot * 64));
            if (second < first) {
                b->held = btn::B | btn::DPad;  // B and the whole d-pad
                return;
            }
            if (first != second)
                return;
        }
        if (chance_check(500)) {
            b = g_ai_cur_block;
            b->held = (u16)(b->held | btn::DPad);  // the whole d-pad
        }
        return;
    }
    if (self_state == state::StrongStrike)  // 0x1F strong strike: wait
        return;
    b = g_ai_cur_block;  // mode 0 (think) set inline
    b->mode = ai_mode::Think;
    b->step = 0;
    b->opp_state_at_mode = g_ai_opp->state;
    b->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800AEBF0: the dir8 (0-7) the CPU runs toward its opponent.
// - An even dir 2i for the first ring side i (side angles, s32 table 0x800E3C90) whose angle is within 170 of
//   the angle to the opponent (block +0x44).
// - Else an odd dir 2i + 1 for the first corner i (f32 x / z pairs at 0x800E3C50) whose angle from the CPU's
//   point_120 is within 170 of it.
// - -1 when none is.
s16 ai_evade_direction() {
    for (s16 i = 0; i < 4; i++) {
        s32 to_opp = g_ai_cur_block->angle;  // +0x44: the angle to the opponent
        if (abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)i), to_opp)) < 170)
            return (s16)(i * 2);
    }
    for (s16 i = 0; i < 4; i++) {
        Vec3 corner;  // sp+16
        corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)i);  // the ring corners, (x, z) f32 pairs
        corner.y = 0.0f;  // ? the original leaves y (sp+20) unwritten; vec_xz_dist_angle reads only x and z
        corner.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)i);
        struct {
            f32 dx;
            f32 distance;
            f32 dz;
            s32 angle;
        } toward;  // sp+32: vec_xz_dist_angle's out record
        vec_xz_dist_angle(&g_ai_self->point_120, &corner, &toward);
        s32 to_opp = g_ai_cur_block->angle;
        if (abs_i(angle_diff(toward.angle, to_opp)) < 170)
            return (s16)(i * 2 + 1);
    }
    return -1;
}

// N64 0x800AED24: AI mode 8, after a whip: waits while the CPU whips (11) or settles (43); standing, waits
// while the opponent runs from the whip (12), then on the opponent's class 5 goes on (else mode 0); at step 1,
// off the floor (flags_lo 0x100 clear) a 30% roll picks mode 43 (strike facing), else mode 9 (meet runner).
// - Step 0: own state 11 (0x0B whip attacker) or 43 (0x2B settle): wait. Standing (1): the opponent in 12
//   (0x0C whip runner) waits; the opponent's class 5: step 1; else mode 0. Any other own state: mode 0.
// - Step 1: on the floor (flags_lo 0x100; the flags_hi half of the 64-bit mask is 0): mode 0; else
//   chance_check(300): mode 43, else mode 9.
void ai_mode_8_whip_follow_up() {
    AiBlock *b = g_ai_cur_block;
    s16 step = b->step;
    if (step == 0) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::IrishWhipAttacker || self_state == state::SettleAfterAnimation)  // whip attacker / settle: wait
            return;
        if (self_state == state::Standing) {  // standing
            Wrestler *o = g_ai_opp;
            if (o->state == state::IrishWhipRunner)  // 0x0C whip runner: wait
                return;
            if (b->opp_class == 5) {
                b->step = (s16)(step + 1);
                return;
            }
            b->mode = ai_mode::Think;  // think, set inline
            b->step = 0;
            b->opp_state_at_mode = o->state;
            b->flags &= ~(u32)ai_flags::ModeBits;
            return;
        }
        b = g_ai_cur_block;  // mode 0 (think) set inline
        b->mode = ai_mode::Think;
        b->step = 0;
        b->opp_state_at_mode = g_ai_opp->state;
        b->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    if (step != 1)
        return;
    Wrestler *self = g_ai_self;
    if ((self->flags_hi & 0u) != 0 || (self->flags_lo & flags_lo::OnFloor) != 0) {  // on the floor
        b->mode = ai_mode::Think;  // think, set inline
        b->step = 0;
        b->flags &= ~(u32)ai_flags::ModeBits;
        b->opp_state_at_mode = g_ai_opp->state;
        return;
    }
    s16 next_mode;
    if (chance_check(300))
        next_mode = ai_mode::StrikeWhenOpponentFacesAway;  // strike facing
    else
        next_mode = ai_mode::CatchRunner;  // meet runner
    b = g_ai_cur_block;  // the mode set inline
    b->mode = next_mode;
    b->step = 0;
    b->opp_state_at_mode = g_ai_opp->state;
    b->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800AF1B8: AI mode 10: holds R (0x10) for one frame, then waits while the CPU picks up (50, 0x32
// pickup attacker), then mode 0.
void ai_mode_10_pickup() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        block->held = btn::R;  // R
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    if (g_ai_self->state == state::PickUpDownedOpponentAttacker)  // 0x32 pickup attacker: wait
        return;
    block->mode = ai_mode::Think;  // think, set inline
    block->step = 0;
    block->flags &= ~(u32)ai_flags::ModeBits;
    block->opp_state_at_mode = g_ai_opp->state;
}

// N64 0x800AF23C: AI mode 11: L (counter), then a roll for another counter.
// - Step 0: holds L (0x20) and goes to step 1.
// - Step 1: waits while the CPU is in state 0x5F (95). In state 0x2B (43) or 1 (stand), within 130 of the
//   opponent, on a skill roll and with the opponent in class 10, a roll of 0..999 picks mode 11 again
//   (below 500), mode 28 (below 750) or mode 29. Any other state or a failed test: mode 0.
void ai_mode_11_counter_l() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        block->held = btn::L;  // L
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    s16 self_state = g_ai_self->state;
    if (self_state != state::SettleAfterAnimation && self_state != state::Standing) {  // neither 0x2B nor 1 (stand)
        if (self_state == state::GrappleEvade)  // 0x5F: wait
            return;
    } else if ((f64)g_ai_cur_block->dist_p < 130.0 &&  // f64 constant 0x800E5200
               chance_check(g_ai_cur_block->skill) && g_ai_cur_block->opp_class == 10) {
        s16 roll = rand_pool_next();
        s16 next_mode;
        if (roll < 500)
            next_mode = ai_mode::PressLButton;  // mode 11 (this mode, from step 0)
        else if (roll < 750)
            next_mode = ai_mode::GrappleEvade;  // mode 28 (counter_evade)
        else
            next_mode = ai_mode::WaitThenGrapple;  // mode 29
        block = g_ai_cur_block;
        block->mode = next_mode;
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    block = g_ai_cur_block;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800AF52C: AI mode 13: presses A (or A+B), then R while in state 0x3A / 0x3C under the tests below.
// - Step 0: holds A+B (0xC000) when the opponent's perceived spirit (+0x26) is below 10 and the CPU has
//   flags_lo 0x80000, else A (0x8000); step 1.
// - Step 1, while the CPU is in state 0x3A (58) or 0x3C (60): with flags_lo 0x100, rule bit 0x01000000 clear,
//   count-outs on (option byte 0x8007EF2C) and the count-out count (s8 0x800FACE8) below 3, presses R (0x10).
// - Step 1 in any other state: mode 0.
void ai_mode_13_grapple() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        // The original tests a 64-bit flags pair with a high-word mask of 0: only flags_lo counts.
        if (block->a26 < 10 && (g_ai_self->flags_lo & flags_lo::FinisherMode))
            block->held = btn::A | btn::B;  // A+B
        else
            g_ai_cur_block->held = btn::A;  // A
        block = g_ai_cur_block;
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    Wrestler *self = g_ai_self;
    if (self->state != state::GroundGrappleAttacker && self->state != state::GroundHoldAttacker) {  // neither 0x3A nor 0x3C
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    // The original tests a 64-bit flags pair with a high-word mask of 0: only flags_lo counts.
    if (!(self->flags_lo & flags_lo::OnFloor))
        return;
    if ((u16)(g_match_rules >> 16) & (match_rules::FallsCountAnywhere >> 16))  // lhu of g_match_rules' top halfword: 0x01000000 of the word
        return;
    if (mem_s8(A_COUNTOUT_OPTION) == countout::Off)  // the count-out option (0: off)
        return;
    if (mem_s8(A_COUNTOUT_LEFT) >= 3)  // the count-out count left
        return;
    block->pressed = btn::R;  // R
}

// N64 0x800AFDAC: AI mode 15: C-down toward an opponent slumped in a corner (state 0x14), then mode 2.
// - Step 0: holds C-down (0x4) when the opponent is in state 0x14 (20), else mode 0 (and step 1: see below);
//   then step + 1.
// - Step 1: goes on to step 2 once the CPU's class is not 2.
// - Step 2: with the opponent still in 0x14 and the CPU's class 1, mode 2; the opponent out of 0x14: mode 0.
void ai_mode_15_run_at_cornered() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 1) {
        if (block->self_class == 2)
            return;
        block->step = (s16)(step + 1);
        return;
    }
    if (step == 0) {
        Wrestler *o = g_ai_opp;
        if (o->state == state::SlumpedInCorner) {  // 0x14
            block->held = btn::CDown;  // C-down
        } else {
            block->mode = ai_mode::Think;  // mode 0 (think)
            block->step = 0;
            block->opp_state_at_mode = o->state;
            block->flags &= ~(u32)ai_flags::ModeBits;
        }
        // ? The mode-0 path falls through here too: the original leaves mode 0 with step 1.
        block = g_ai_cur_block;
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 2)
        return;
    Wrestler *o = g_ai_opp;
    if (o->state != state::SlumpedInCorner) {  // 0x14
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = o->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    if (block->self_class != 1)
        return;
    block->mode = ai_mode::GrappleApproach;  // mode 2
    block->step = 0;
    block->opp_state_at_mode = o->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B0090: AI mode 18: while the CPU's class is 4, 8 or 14, a roll on skill x the reflex rate
// (ai_struggle_rate) presses A+B+L+R (0xC030); any other class: mode 0.
void ai_mode_18_ground_hold() {
    s16 self_class = g_ai_cur_block->self_class;
    if (self_class != 8 && self_class != 4 && self_class != 14) {
        AiBlock *block = g_ai_cur_block;
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    f32 rate = ai_struggle_rate(g_ai_cur_block);
    if (chance_check((s16)(s32)((f32)g_ai_cur_block->skill * rate)))
        g_ai_cur_block->pressed = btn::A | btn::B | btn::L | btn::R;  // A+B+L+R
}

// N64 0x800B0360: AI mode 20: walking at the opponent for a short while.
// - Step 0 (standing, else mode 0): clears the held buttons, the timer (block u16 +0x0E) rand & 15; step 1.
// - Step 1 (standing, else mode 0): within 100 of the opponent (point_in_reach): mode 0, but the step goes on.
//   With flags_lo 0x100 and the CPU's ring zone not the opponent's: mode 21. Else holds the d-pad toward the
//   opponent (dir8 table 0x800E3CF0) and counts the timer down; below 0: mode 0.
void ai_mode_20_walk_to_opponent_timed() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        if (g_ai_self->state != state::Standing) {  // not standing
            block->mode = ai_mode::Think;  // mode 0 (think)
            block->step = 0;
            block->opp_state_at_mode = g_ai_opp->state;
            block->flags &= ~(u32)ai_flags::ModeBits;
            return;
        }
        block->held = 0;
        s16 roll = rand_pool_next();
        block = g_ai_cur_block;
        block->a0e = (u16)(roll & 0xF);
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    if (g_ai_self->state != state::Standing) {  // not standing
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    if (point_in_reach(&g_ai_self->point_120, &g_ai_opp->point_120, 100.0f, nullptr)) {
        block = g_ai_cur_block;
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        // ? No return here: the original goes on to the zone test and the walk below.
    }
    // The original tests a 64-bit flags pair with a high-word mask of 0: only flags_lo counts.
    if (g_ai_self->flags_lo & flags_lo::OnFloor) {
        block = g_ai_cur_block;
        if (block->self_zone != block->opp_zone) {
            block->mode = ai_mode::HeadForRing;  // mode 21 (apron)
            block->step = 0;
            block->opp_state_at_mode = g_ai_opp->state;
            block->flags &= ~(u32)ai_flags::ModeBits;
            return;
        }
    }
    s32 dir = dir8_to(&g_ai_self->point_120, &g_ai_opp->point_120);
    block = g_ai_cur_block;
    // 0x800E3CF0: u16 d-pad per dir8 (No Mercy's dir8_buttons).
    block->held = mem_u16(A_DIR8_BUTTONS + (u32)((s32)(s16)dir * 2));
    block->a0e = (u16)(block->a0e - 1);
    if ((s16)block->a0e >= 0)
        return;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B0830: AI mode 23: d-pad toward the opponent with A, until the CPU is in state 0x64.
// - Step 0: holds the d-pad toward the opponent (dir8 table 0x800E3CF0) and presses A (0x8000); once the CPU
//   is in state 0x64 (100), step 1. Until then it keeps on only with class 1, its own flags_lo 0x40 and the
//   opponent's flags_lo 0x100; otherwise mode 0.
// - Step 1: waits out state 0x64, then mode 0.
void ai_mode_23_dive_to_floor() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        s32 dir = dir8_to(&g_ai_self->point_120, &g_ai_opp->point_120);
        // 0x800E3CF0: u16 d-pad per dir8 (No Mercy's dir8_buttons).
        u16 dpad = mem_u16(A_DIR8_BUTTONS + (u32)((s32)(s16)dir * 2));
        block = g_ai_cur_block;
        Wrestler *self = g_ai_self;
        block->held = dpad;
        block->pressed = btn::A;  // A
        if (self->state == state::RopeTaunt) {  // 0x64
            block->step = (s16)(block->step + 1);
            return;
        }
        if (block->self_class == 1) {
            // The original tests 64-bit flags pairs with a high-word mask of 0: only flags_lo counts.
            if ((self->flags_lo & flags_lo::InRing) && (g_ai_opp->flags_lo & flags_lo::OnFloor))
                return;
            block = g_ai_cur_block;
        }
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    if (step != 1)
        return;
    if (g_ai_self->state == state::RopeTaunt)  // 0x64: wait
        return;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B09A4: AI mode 24: pushes the stick to 80 (the special / taunt input) for one frame, then mode 0.
void ai_mode_24_taunt() {
    g_ai_cur_block->stick[0] = 80;
    AiBlock *block = g_ai_cur_block;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B09E8: AI mode 25: walking toward the opponent while standing (else mode 0).
// - With flags_lo 0x100 and the CPU's ring zone not the opponent's: mode 21.
// - Else holds the d-pad toward the opponent (dir8 table 0x800E3CF0); within 160: mode 0; and mode 0 again
//   when the opponent's state is not the one kept when the mode started.
void ai_mode_25_walk_to_opponent() {
    Wrestler *self = g_ai_self;
    if (self->state != state::Standing) {  // not standing
        AiBlock *block = g_ai_cur_block;
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    // The original tests a 64-bit flags pair with a high-word mask of 0: only flags_lo counts.
    if (self->flags_lo & flags_lo::OnFloor) {
        AiBlock *block = g_ai_cur_block;
        if (block->self_zone != block->opp_zone) {
            block->mode = ai_mode::HeadForRing;  // mode 21 (apron)
            block->step = 0;
            block->opp_state_at_mode = g_ai_opp->state;
            block->flags &= ~(u32)ai_flags::ModeBits;
            return;
        }
    }
    s32 dir = dir8_to(&g_ai_self->point_120, &g_ai_opp->point_120);
    AiBlock *block = g_ai_cur_block;
    // 0x800E3CF0: u16 d-pad per dir8 (No Mercy's dir8_buttons).
    block->held = mem_u16(A_DIR8_BUTTONS + (u32)((s32)(s16)dir * 2));
    if ((f64)block->dist_p < 160.0) {  // f64 constant 0x800E5240
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
    }
    block = g_ai_cur_block;
    Wrestler *o = g_ai_opp;
    if (block->opp_state_at_mode == o->state)
        return;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = o->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B0B74: AI mode 26: a run (C-down), pressing the whole d-pad once close.
// - Step 0: holds C-down (0x4); step 1.
// - Step 1: in state 3, within 130 of the opponent, presses the whole d-pad (0x0F00) and goes to step 2;
//   in state 4 goes to step 2 at once; any other state: mode 0.
// - Step 2: presses the whole d-pad while the CPU is in state 3 or 4, else mode 0.
void ai_mode_26_run() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 1) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Running) {
            if (!((f64)block->dist_p < 130.0))  // f64 constant 0x800E5248
                return;
            block->pressed = btn::DPad;  // the whole d-pad
            block->step = (s16)(block->step + 1);
            return;
        }
        if (self_state == state::RunningRopeRebound) {
            block->step = (s16)(step + 1);
            return;
        }
    } else if (step == 0) {
        block->held = btn::CDown;  // C-down
        block->step = (s16)(block->step + 1);
        return;
    } else if (step == 2) {
        s16 self_state = g_ai_self->state;
        if (self_state < state::HitByRunner && self_state >= state::Running) {  // 3 or 4
            block->pressed = btn::DPad;  // the whole d-pad
            return;
        }
    } else {
        return;
    }
    block = g_ai_cur_block;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B0FD4: AI mode 28: waits out a timer, then holds L (0x20).
// - Step 0: sets the timer (block u16 +0x0E) to ai_evade_timer's result; step 1.
// - Step 1: counts it down and, at 0 or below, holds L (0x20) and goes to step 2.
// - Step 2: waits while the CPU is in state 0x5F (95), then mode 0.
void ai_mode_28_evade_grapple() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 1) {
        block->a0e = (u16)(block->a0e - 1);
        if ((s16)block->a0e > 0)
            return;
        block->held = btn::L;  // L
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step == 0) {
        s16 wait = ai_evade_timer();
        block = g_ai_cur_block;
        block->a0e = (u16)wait;
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 2)
        return;
    if (g_ai_self->state == state::GrappleEvade)  // 0x5F: wait
        return;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B10B8: the counter wait for AI mode 28: when the opponent is in state 0x44 (grapple attempt) and a
// skill roll passes, the frames left in the opponent's animation (anim player byte +0x370 minus anim_frame,
// minus 1), not below 0; otherwise 0.
s16 ai_evade_timer() {
    s32 wait = 0;
    if (g_ai_opp->state != state::GrappleAttempt)  // 0x44 grapple attempt
        return (s16)wait;
    if (!chance_check(g_ai_cur_block->skill))
        return (s16)wait;
    Wrestler *o = g_ai_opp;
    s32 frames_left = (s32)o->anim_player[8] - (s32)(u16)o->anim_frame - 1;  // +0x370 (u8) - anim_frame (read u16) - 1
    wait = ((s16)frames_left >= 0) ? frames_left : 0;  // the sign mask is taken from the low 16 bits
    return (s16)wait;
}

// N64 0x800B113C: AI mode 29: waits out the counter wait, then grapples (A) through mode 1.
// - Step 0: sets the timer (block u16 +0x0E) to the counter wait (the same test as ai_evade_timer, inlined).
// - Step 1: counts it down and, at 0 or below, holds A (0x8000) and goes to mode 1 (engage) at its step 1.
void ai_mode_29_wait_then_grapple() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        s32 wait = 0;
        if (g_ai_opp->state == state::GrappleAttempt && chance_check(block->skill)) {  // 0x44 grapple attempt
            Wrestler *o = g_ai_opp;
            s32 frames_left = (s32)o->anim_player[8] - (s32)(u16)o->anim_frame - 1;  // +0x370 (u8) - anim_frame - 1
            wait = ((s16)frames_left >= 0) ? frames_left : 0;
        }
        block = g_ai_cur_block;
        block->a0e = (u16)wait;
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    block->a0e = (u16)(block->a0e - 1);
    if ((s16)block->a0e > 0)
        return;
    block->held = btn::A;  // A
    block->mode = ai_mode::EngageNearbyOpponent;  // mode 1 (engage) set inline, entered at its step 1
    block->step = 0;
    s16 opp_state = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
    block->step = 1;
    block->opp_state_at_mode = opp_state;
}

// N64 0x800B1440: AI mode 31: holds R (block) while the opponent's attack plays out.
// - Step 0: holds R (0x10).
// - Step 1: while the CPU is in state 0x40 or 0x41 (block / block hit), keeps holding R until the opponent
//   leaves the state it had when the mode started or its animation is within 3 frames of the anim player
//   byte +0x36C; then (or when the CPU is in any other state) mode 0.
void ai_mode_31_hold_block() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        block->held = btn::R;  // R
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    s16 self_state = g_ai_self->state;
    if (self_state < state::CrouchAfterGetUp && self_state >= state::Blocking) {  // 0x40 block, 0x41 block hit
        Wrestler *o = g_ai_opp;
        if (block->opp_state_at_mode == o->state) {
            if (!((s32)o->anim_player[4] - 3 < (s32)o->anim_frame)) {  // +0x36C (u8)
                block->held = btn::R;  // R
                return;
            }
        }
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = o->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    block = g_ai_cur_block;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B1530: AI mode 32: waits out a timer, then holds R (0x10) and waits out the block.
// - Step 0: sets the timer (block u16 +0x0E) to ai_block_timer's result; with no wait it goes straight to
//   mode 31 (block).
// - Step 1: counts the timer down and, at 0 or below, holds R (0x10) and goes to step 2.
// - Step 2: waits while the CPU is in state 0x40 (block), then mode 0.
void ai_mode_32_block_dive() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 1) {
        block->a0e = (u16)(block->a0e - 1);
        if ((s16)block->a0e > 0)
            return;
        block->held = btn::R;  // R
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step == 0) {
        s16 wait = ai_block_timer();
        block = g_ai_cur_block;
        block->a0e = (u16)wait;
        if (wait == 0) {
            block->mode = ai_mode::HoldBlock;  // mode 31 (block)
            block->step = 0;
            block->flags &= ~(u32)ai_flags::ModeBits;
            block->opp_state_at_mode = g_ai_opp->state;
            return;
        }
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 2)
        return;
    if (g_ai_self->state == state::Blocking)  // 0x40 block
        return;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->flags &= ~(u32)ai_flags::ModeBits;
    block->opp_state_at_mode = g_ai_opp->state;
}

// N64 0x800B1634: the block wait for AI mode 32: when the opponent's situation class is 6, 23 or 17 and a
// skill roll passes, the frames left in the opponent's animation (anim player byte +0x370 minus anim_frame,
// minus 1), not below 0; otherwise 0.
s16 ai_block_timer() {
    AiBlock *block = g_ai_cur_block;
    s16 opp_class = block->opp_class;
    s32 wait = 0;
    if (!(opp_class == 6 || opp_class == 23) && opp_class != 17)
        return (s16)wait;
    if (!chance_check(block->skill))
        return (s16)wait;
    Wrestler *o = g_ai_opp;
    s32 frames_left = (s32)o->anim_player[8] - (s32)(u16)o->anim_frame - 1;  // +0x370 (u8) - anim_frame (read u16) - 1
    wait = ((s16)frames_left >= 0) ? frames_left : 0;  // the sign mask is taken from the low 16 bits
    return (s16)wait;
}

// N64 0x800B16D0: AI mode 33: walk at the opponent until close.
// - Step 0: when the CPU has flags_lo 0x100 and its ring zone differs from the opponent's, mode 21 (apron);
//   otherwise keep the d-pad toward the opponent (dir8 table 0x800E3CF0) in the block's u16 +0x0A, step 1.
// - Step 1: hold that d-pad. The reach is the opponent's lying_body_dist + 85 when its situation class is 8,
//   else 125; under the reach (block f32 +0x3C), mode 0. Then, independently, mode 0 when the opponent's
//   state changed since the mode started, and mode 0 when the CPU is not standing.
void ai_mode_33_approach_downed() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        Wrestler *self = g_ai_self;
        u32 hi_bits = self->flags_hi & 0;  // ? the mask on flags_hi is 0: never set
        u32 lo_bits = self->flags_lo & flags_lo::OnFloor;
        if (hi_bits != 0 || lo_bits != 0) {
            if (block->self_zone != block->opp_zone) {
                block->mode = ai_mode::HeadForRing;  // mode 21 (apron)
                block->step = 0;
                block->flags &= ~(u32)ai_flags::ModeBits;
                block->opp_state_at_mode = g_ai_opp->state;
                return;
            }
        }
        s32 dir = dir8_to(&g_ai_self->point_120, &g_ai_opp->point_120);
        block = g_ai_cur_block;
        // 0x800E3CF0: u16 d-pad per dir8 (No Mercy's dir8_buttons).
        block->a0a = mem_u16(A_DIR8_BUTTONS + (u32)((s32)(s16)dir * 2));
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    block->held = block->a0a;
    f32 reach;
    if (block->opp_class == 8) {
        Wrestler *o = g_ai_opp;
        f32 body_dist = lying_body_dist(&o->pos, &g_ai_self->point_120, o->facing);
        reach = (f32)((f64)body_dist + 85.0);
    } else {
        reach = 125.0f;
    }
    block = g_ai_cur_block;
    if (block->dist < reach) {
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->flags &= ~(u32)ai_flags::ModeBits;
        block->opp_state_at_mode = g_ai_opp->state;
    }
    block = g_ai_cur_block;
    Wrestler *o = g_ai_opp;
    if (block->opp_state_at_mode != o->state) {
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = o->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
    }
    if (g_ai_self->state == state::Standing)  // standing
        return;
    block = g_ai_cur_block;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B18E0: AI mode 34: a taunt (stick to 80), held while the CPU stays in state 0x17.
// - Step 0: pushes the stick's first axis (block s8 +0x0C) to 80.
// - Step 1: goes to mode 0 when the opponent's state changed since the mode started, and (independently)
//   when the CPU is not in state 0x17 (taunt).
void ai_mode_34_taunt_hold() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        block->stick[0] = 80;
        block = g_ai_cur_block;
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    Wrestler *o = g_ai_opp;
    if (block->opp_state_at_mode != o->state) {
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = o->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
    }
    if (g_ai_self->state == state::Taunt)  // 0x17 taunt
        return;
    block = g_ai_cur_block;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->opp_state_at_mode = g_ai_opp->state;
    block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B1BB8: AI mode 36: step 0 holds C-left (0x02); step 1 goes to mode 0 once the CPU leaves state 0x30
// (FlipDownedOpponentAttacker: steps to the downed opponent's side and turns it over).
void ai_mode_36_c_left() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        block->held = btn::CLeft;  // C-left
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    if (g_ai_self->state == state::FlipDownedOpponentAttacker)  // 0x30: turning the downed opponent over
        return;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->flags &= ~(u32)ai_flags::ModeBits;
    block->opp_state_at_mode = g_ai_opp->state;
}

// N64 0x800B2354: AI mode 39: a long wait, up to 150 frames.
// - Step 0: sets a 150-frame timer (block u16 +0x0E).
// - Step 1: goes to mode 0 when the CPU's situation class is not 1 or the opponent's state changed since the
//   mode started, then (independently) counts the timer down and goes to mode 0 when it drops below 0.
void ai_mode_39_wait_long() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        block->a0e = 150;
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 1)
        return;
    if (block->self_class != 1 || block->opp_state_at_mode != g_ai_opp->state) {
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->flags &= ~(u32)ai_flags::ModeBits;
        block->opp_state_at_mode = g_ai_opp->state;
    }
    block = g_ai_cur_block;
    block->a0e = (u16)(block->a0e - 1);
    if ((s16)block->a0e >= 0)
        return;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->flags &= ~(u32)ai_flags::ModeBits;
    block->opp_state_at_mode = g_ai_opp->state;
}

// N64 0x800B242C: AI mode 40: run away from the opponent.
// - Step 0: hold C-down (0x04) and the d-pad pointing from the opponent to the CPU (dir8 table 0x800E3CF0).
// - Step 1: only when the block's +0x00 is 4. Not running (state 3): step 2. Running: when the block's f32 at
//   +0x48 indexed by the opponent's dir is over 380, or the opponent's situation class is not 17, press the
//   whole d-pad (0x0F00) and go to step 2.
// - Step 2: running, press the whole d-pad; in state 4 (run rebound), wait; otherwise mode 0.
void ai_mode_40_dodge_dive() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 1) {
        if (block->a00 != 4)
            return;
        if (g_ai_self->state != state::Running) {  // not running
            block->step = (s16)(step + 1);
            return;
        }
        s16 dir = g_ai_opp->dir;
        if ((u32)dir >= 4) RV_UNDECOMPILED("ai_mode_40_dodge_dive: opponent dir indexes past the block's four f32 at +0x48");  // the original does not check
        f32 corner_dist;
        corner_dist = block->corners[(s32)dir];  // +0x48
        if (!(380.0 < (f64)corner_dist)) {
            if (block->opp_class == 17)
                return;
        }
        block->pressed = btn::DPad;  // the whole d-pad
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step == 0) {
        s32 away_dir = dir8_to(&g_ai_opp->point_120, &g_ai_self->point_120);
        block = g_ai_cur_block;
        // 0x800E3CF0: u16 d-pad per dir8 (No Mercy's dir8_buttons).
        block->held = (u16)(mem_u16(A_DIR8_BUTTONS + (u32)((s32)(s16)away_dir * 2)) | btn::CDown);  // and C-down
        block->step = (s16)(block->step + 1);
        return;
    }
    if (step != 2)
        return;
    s16 self_state = g_ai_self->state;
    if (self_state == state::Running) {  // run
        block->pressed = btn::DPad;  // the whole d-pad
        return;
    }
    if (self_state == state::RunningRopeRebound)  // run rebound
        return;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->flags &= ~(u32)ai_flags::ModeBits;
    block->opp_state_at_mode = g_ai_opp->state;
}

// N64 0x800B25B4: AI mode 41: at a turnbuckle (block +0x00 = 4), holds the d-pad toward the opponent's side
// (u16 table 0x800E3CE0 by the opponent's dir) while standing, and with the opponent in state 10 at step 3, 4
// or 7 and the corner on its side within 160, goes to AI mode 1; otherwise back to mode 0.
// - Step 0: with block +0x00 = 4, block +0x0A = the d-pad for the opponent's dir; holds block +0x0A; step 1.
// - Step 1: holds block +0x0A. Not standing (state 1): mode 0. Block +0x00 not 4: nothing more. Opponent in
//   state 10, step 3 / 4 / 7: corner distance (block corners[opponent dir]) under 160 -> mode 1, else wait.
//   Opponent anywhere else: mode 0.
void ai_mode_41_move_from_corner() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        if (block->a00 == 4) {
            // 0x800E3CE0: u16 d-pad per side (4 entries), indexed by the opponent's dir.
            block->a0a = mem_u16(A_CORNER_DPAD + (u32)((s32)g_ai_opp->dir * 2));
        }
        AiBlock *cur_block = g_ai_cur_block;
        u16 next_step = (u16)cur_block->step + 1;
        cur_block->held = cur_block->a0a;
        cur_block->step = (s16)next_step;
        return;
    }
    if (step != 1)
        return;
    block->held = block->a0a;
    if (g_ai_self->state != step) {  // not standing (state 1): mode 0
        Wrestler *o = g_ai_opp;
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->flags &= ~(u32)ai_flags::ModeBits;
        block->opp_state_at_mode = o->state;
        return;
    }
    if (block->a00 != 4)
        return;
    Wrestler *o = g_ai_opp;
    if (o->state == state::TurnbucklePerch && ((u32)((u16)o->state_step) - 3 < 2 || o->state_step == 7)) {
        if ((u32)o->dir >= 4) RV_UNDECOMPILED("corner index (opponent dir) out of range");  // the original does not check
        f32 corner_dist;
        corner_dist = block->corners[o->dir];  // +0x48, indexed by the opponent's dir
        if (!((f64)corner_dist < 160.0))
            return;
        block->mode = ai_mode::EngageNearbyOpponent;  // mode 1
        block->step = 0;
        block->opp_state_at_mode = o->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    AiBlock *cur_block = g_ai_cur_block;
    o = g_ai_opp;
    cur_block->mode = ai_mode::Think;  // mode 0 (think)
    cur_block->step = 0;
    cur_block->opp_state_at_mode = o->state;
    cur_block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B2740: AI mode 42: at a turnbuckle (block +0x00 = 4), holds the d-pad toward the opponent's side with
// C-down (| 0x04) while walking, then presses the four d-pad bits (0x0F00) once running.
// - Step 0: with block +0x00 = 4, holds the d-pad for the opponent's dir (u16 table 0x800E3CE0) | 0x04; step 1.
// - Step 1: walking (state 3): with block +0x00 = 4 and the opponent in state 10 at step 3 / 4 / 7, presses 0x0F00
//   and goes to step 2 only when the corner on its side is within 160; with the opponent anywhere else, presses
//   0x0F00 and goes to step 2. Running (state 4): nothing. Any other state: mode 0. Then the step 2 tail runs.
// - Step 2 (and the tail of step 1): walking: presses 0x0F00; running: nothing; else mode 0.
void ai_mode_42_move_from_corner_run() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        if (block->a00 == 4) {
            // 0x800E3CE0: u16 d-pad per side (4 entries), indexed by the opponent's dir; | 0x04 (C-down).
            block->held = mem_u16(A_CORNER_DPAD + (u32)((s32)g_ai_opp->dir * 2)) | btn::CDown;
        }
        AiBlock *cur_block = g_ai_cur_block;
        cur_block->step = (s16)((u16)cur_block->step + 1);
        return;
    }
    if (step == 1) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Running) {  // walking
            if (block->a00 == 4) {
                Wrestler *o = g_ai_opp;
                if (o->state == state::TurnbucklePerch && ((u32)((u16)o->state_step) - 3 < 2 || o->state_step == 7)) {
                    if ((u32)o->dir >= 4) RV_UNDECOMPILED("corner index (opponent dir) out of range");  // the original does not check
                    f32 corner_dist;
                    corner_dist = block->corners[o->dir];  // +0x48, indexed by the opponent's dir
                    if ((f64)corner_dist < 160.0) {
                        block->pressed = btn::DPad;
                        block->step = (s16)((u16)block->step + 1);
                    }
                } else {
                    AiBlock *cur_block = g_ai_cur_block;
                    cur_block->pressed = btn::DPad;
                    cur_block->step = (s16)((u16)cur_block->step + 1);
                }
            }
        } else if (self_state != state::RunningRopeRebound) {  // neither walking nor running: mode 0, then the tail below runs as well
            AiBlock *cur_block = g_ai_cur_block;
            Wrestler *o = g_ai_opp;
            cur_block->mode = ai_mode::Think;  // mode 0 (think)
            cur_block->step = 0;
            cur_block->opp_state_at_mode = o->state;
            cur_block->flags &= ~(u32)ai_flags::ModeBits;
        }
    } else if (step != 2) {
        return;
    }
    // Step 2, and the end of step 1.
    s16 self_state = g_ai_self->state;
    if (self_state == state::Running) {  // walking
        g_ai_cur_block->pressed = btn::DPad;
        return;
    }
    if (self_state == state::RunningRopeRebound)  // running
        return;
    AiBlock *cur_block = g_ai_cur_block;
    Wrestler *o = g_ai_opp;
    cur_block->mode = ai_mode::Think;  // mode 0 (think)
    cur_block->step = 0;
    cur_block->opp_state_at_mode = o->state;
    cur_block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B2BDC: AI mode 45 (tag): walks toward the partner and tags in.
// - Holds the d-pad toward the partner (slot ^ 1; dir8 table 0x800E3CF0) while the partner's flags_lo 0x80
//   is set; otherwise mode 0.
// - With the partner in state 1 or 0x81 and within 80, presses 0x08 (C-up: the tag).
// - Stays while the CPU stands (state 1); otherwise mode 0.
void ai_mode_45_tag() {
    Wrestler *self = g_ai_self;
    u8 partner_byte = (u8)(self->slot ^ 1);
    s32 partner_slot = (s8)partner_byte;
    if ((u32)partner_slot >= 4) RV_UNDECOMPILED("partner slot out of range");  // the original does not check
    s32 dir = dir8_to(&self->point_120, &g_wrestlers[partner_slot].point_120);
    AiBlock *block = g_ai_cur_block;
    // 0x800E3CF0: u16 d-pad per dir8 (No Mercy's dir8_buttons).
    block->held = mem_u16(A_DIR8_BUTTONS + (u32)((s32)(s16)dir * 2));
    // 64-bit flag test of the partner: the flags_hi half is masked with 0 (never set).
    if ((g_wrestlers[partner_slot].flags_hi & 0) == 0 && (g_wrestlers[partner_slot].flags_lo & flags_lo::OnApron) == 0) {
        Wrestler *o = g_ai_opp;
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->flags &= ~(u32)ai_flags::ModeBits;
        block->opp_state_at_mode = o->state;
        return;
    }
    s16 partner_state = g_wrestlers[partner_slot].state;
    if (partner_state == state::Standing || partner_state == state::ApronPartnerWaiting) {
        f32 distance = vec_xz_dist_angle(&g_ai_self->point_120, &g_wrestlers[partner_slot].point_120, nullptr);
        if ((f64)distance < 80.0)
            g_ai_cur_block->pressed = btn::CUp;  // 0x08 (C-up)
        if (g_ai_self->state == state::Standing)
            return;
    }
    AiBlock *cur_block = g_ai_cur_block;
    Wrestler *o = g_ai_opp;
    cur_block->mode = ai_mode::Think;  // mode 0 (think)
    cur_block->step = 0;
    cur_block->opp_state_at_mode = o->state;
    cur_block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B2D9C: AI mode 46: holds C-down (0x04) to start a run, then A while running, and ends on state 4 / 99.
// - Step 0: holds 0x04; step 1.
// - Step 1: state 3: holds A (0x8000). State 4: step 3. State 99: step 2. Anything else: mode 0.
// - Step 2: stays while in state 99, else mode 0.
// - Step 3 (by the CPU's state): 3: holds and presses R (0x10); 4 and 23 (0x17): nothing; 6 and 43 (0x2B): stick
//   x = 80; anything else: mode 0.
void ai_mode_46_go_outside() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        block->held = btn::CDown;  // 0x04 (C-down)
        block->step = (s16)((u16)block->step + 1);
        return;
    }
    if (step == 1) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::RunningRopeRebound) {
            block->step = 3;
            return;
        }
        if (self_state == state::Running) {
            block->held = btn::A;  // A
            return;
        }
        if (self_state == state::RunningMoveOffTheSide) {
            block->step = (s16)(step + 1);
            return;
        }
    } else if (step == 2) {
        if (g_ai_self->state == state::RunningMoveOffTheSide)
            return;
        Wrestler *o = g_ai_opp;
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->flags &= ~(u32)ai_flags::ModeBits;
        block->opp_state_at_mode = o->state;
        return;
    } else if (step == 3) {
        // Jump table 0x800E52B8 on (s16)(state - 3), 41 entries.
        u32 table_index = (u32)(s32)(s16)((u16)g_ai_self->state - 3);
        if (table_index < 41) {
            switch (table_index) {
            case 0:  // state 3
                g_ai_cur_block->held = btn::R;  // 0x10 (R)
                g_ai_cur_block->pressed = btn::R;
                return;
            case 1:   // state 4
            case 20:  // state 23
                return;
            case 3:   // state 6
            case 40:  // state 43
                g_ai_cur_block->stick[0] = 80;
                return;
            default:
                break;
            }
        }
    } else {
        return;
    }
    AiBlock *cur_block = g_ai_cur_block;
    Wrestler *o = g_ai_opp;
    cur_block->mode = ai_mode::Think;  // mode 0 (think)
    cur_block->step = 0;
    cur_block->opp_state_at_mode = o->state;
    cur_block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B2F40: AI mode 47: with flags_lo 0x40 and a chance of 15 x block +0x28, runs (d-pad for the opponent's
// ring quarter, u16 table 0x800E3CE0, | C-down 0x04), climbs to the turnbuckle (state 10) holding C-down, and
// from the top acts on the opponent's state.
// - Step 0: the flag and the chance: block +0x0A = that d-pad | 0x04, held = it, step 1; else mode 0.
// - Step 1 (by the CPU's state): 10: step 2. 3, 137, 138: holds block +0x0A. 4: step 4. Else mode 0.
// - Step 2: in state 10 holds 0x04 and at state step 4 goes to step 3; else mode 0.
// - Step 3: in state 10: the opponent in state 44 / 45: with block +0x28 at 31 or more and chance_check(200),
//   holds 0x04 and stick x = 80. Opponent elsewhere: when chance_check(500) fails, holds 0x04 and presses R (0x10).
//   Not in state 10: mode 0.
// - Step 4: state 3: presses 0x0F00; state 4: nothing; else mode 0.
void ai_mode_47_run_to_corner_and_climb() {
    s16 step = g_ai_cur_block->step;
    // Jump table 0x800E5360 on the step, 5 entries.
    switch ((u32)(s32)step) {
    case 0: {
        Wrestler *self = g_ai_self;
        // 64-bit flag test: the flags_hi half is masked with 0 (never set).
        if ((self->flags_hi & 0) != 0 || (self->flags_lo & flags_lo::InRing) != 0) {
            if (chance_check((s16)(g_ai_cur_block->a28 * 15))) {
                AiBlock *block = g_ai_cur_block;
                // 0x800E3CE0: u16 d-pad per quarter (4 entries), indexed by the opponent's ring quarter.
                u16 dpad = mem_u16(A_CORNER_DPAD + (u32)((s32)block->opp_quarter * 2));
                block->step = (s16)((u16)block->step + 1);
                dpad |= btn::CDown;  // | 0x04 (C-down)
                block->a0a = dpad;
                block->held = dpad;
                return;
            }
        }
        break;
    }
    case 1: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::TurnbucklePerch) {
            AiBlock *block = g_ai_cur_block;
            block->step = (s16)((u16)block->step + 1);
            return;
        }
        if (self_state == state::RunningRopeRebound) {
            g_ai_cur_block->step = 4;
            return;
        }
        if (self_state == state::Running || self_state == state::LeapOverDownedOpponent || self_state == state::RunningLeapOverDownedOpponent) {
            AiBlock *block = g_ai_cur_block;
            block->held = block->a0a;
            return;
        }
        break;
    }
    case 2: {
        Wrestler *self = g_ai_self;
        if (self->state != state::TurnbucklePerch)
            break;
        AiBlock *block = g_ai_cur_block;
        block->held = btn::CDown;  // 0x04 (C-down)
        if (self->state_step == 4)
            block->step = (s16)((u16)block->step + 1);
        return;
    }
    case 3: {
        if (g_ai_self->state != state::TurnbucklePerch)
            break;
        s16 opp_state = g_ai_opp->state;
        if (opp_state < state::OffBalance && opp_state >= state::LyingDown) {
            if (g_ai_cur_block->a28 < 31)
                return;
            if (chance_check(200)) {
                AiBlock *block = g_ai_cur_block;
                block->held = btn::CDown;  // 0x04 (C-down)
                block->stick[0] = 80;
            }
            return;
        }
        if (!chance_check(500)) {
            AiBlock *block = g_ai_cur_block;
            block->held = btn::CDown;  // 0x04 (C-down)
            block->pressed = btn::R;  // 0x10 (R)
        }
        return;
    }
    case 4: {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Running) {
            g_ai_cur_block->pressed = btn::DPad;
            return;
        }
        if (self_state == state::RunningRopeRebound)
            return;
        break;
    }
    default:
        return;
    }
    AiBlock *cur_block = g_ai_cur_block;
    Wrestler *o = g_ai_opp;
    cur_block->mode = ai_mode::Think;  // mode 0 (think)
    cur_block->step = 0;
    cur_block->opp_state_at_mode = o->state;
    cur_block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B36A8: AI mode 49: holds C-down (0x04) to walk, holds B (0x4000) once walking at state step 2 within
// 150 of the opponent, then presses the four d-pad bits (0x0F00) while walking.
// - Step 0: holds 0x04; step 1.
// - Step 1: state 3: at state step 2 and block distance under 150, holds 0x4000 and step 2. State 4: step 2.
//   Anything else: mode 0.
// - Step 2 (by the CPU's state): 3: presses 0x0F00; 4, 6, 7, 38 (0x26): nothing; anything else: mode 0.
void ai_mode_49_running_strike() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        u16 next_step = (u16)block->step + 1;
        block->held = btn::CDown;  // 0x04 (C-down)
        block->step = (s16)next_step;
        return;
    }
    if (step == 1) {
        Wrestler *self = g_ai_self;
        s16 self_state = self->state;
        if (self_state == state::Running) {
            if (self->state_step != 2)
                return;
            if ((f64)block->dist_p < 150.0) {
                u16 next_step = (u16)block->step + 1;
                block->held = btn::B;  // B
                block->step = (s16)next_step;
            }
            return;
        }
        if (self_state == state::RunningRopeRebound) {
            block->step = (s16)(step + 1);
            return;
        }
    } else if (step == 2) {
        // Jump table 0x800E53A0 on (s16)(state - 3), 36 entries.
        u32 table_index = (u32)(s32)(s16)((u16)g_ai_self->state - 3);
        if (table_index < 36) {
            switch (table_index) {
            case 0:  // state 3
                g_ai_cur_block->pressed = btn::DPad;
                return;
            case 1:   // state 4
            case 3:   // state 6
            case 4:   // state 7
            case 35:  // state 38
                return;
            default:
                break;
            }
        }
    } else {
        return;
    }
    AiBlock *cur_block = g_ai_cur_block;
    Wrestler *o = g_ai_opp;
    cur_block->mode = ai_mode::Think;  // mode 0 (think)
    cur_block->step = 0;
    cur_block->opp_state_at_mode = o->state;
    cur_block->flags &= ~(u32)ai_flags::ModeBits;
}

// N64 0x800B37F8: AI mode 50: waits a delay, then presses A or B (500 chance) once; stays while in state 0x5D.
// - Step 0: the delay base / spread: 15 / 7 when the opponent has flags_lo 0x80000; else from the tables at
//   0x800E377C / 0x800E3788 (u16) by the CPU's header byte +0x18 / 3, replaced by 15 / 5 on chance_check(100).
//   Timer (block u16 +0x0E) = base + rand % (2 x spread) - spread; step 1.
// - Step 1: counts the timer down; below 0 presses A (0x8000) on chance_check(500), else B (0x4000); step 2.
// - Step 2: stays while in state 93 (0x5D), else mode 0.
void ai_mode_50_kick_catch() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        u16 base = 15;
        u16 spread;
        Wrestler *o = g_ai_opp;
        // 64-bit flag test: the flags_hi half is masked with 0 (never set).
        if ((o->flags_hi & 0) != 0 || (o->flags_lo & flags_lo::FinisherMode) != 0) {
            spread = 7;
        } else {
            // The wrestler's 64-byte header (attrs holds its N64 address), byte +0x18 (s8), / 3 (truncated).
            s32 kind = (s8)(mem_s8(g_ai_self->attrs + 0x18) / 3);
            base = mem_u16(0x800E377Cu + (u32)(kind * 2));    // u16 delay base per kind
            spread = mem_u16(0x800E3788u + (u32)(kind * 2));  // u16 delay spread per kind
            if (chance_check(100)) {
                base = 15;
                spread = 5;
            }
        }
        s32 roll = (s16)rand_pool_next();
        s32 range = (s32)(s16)spread * 2;
        // The original's div traps (break 7) on a zero range, as RV_REM does. The spread table 0x800E3788 is
        // {10, 15, 15, 15, 15, 0}: zero only for kind 5 (header byte 15..17), or past the table. The -1 / INT_MIN
        // trap cannot fire (range is even, roll is an s16).
        s32 jitter = RV_REM(roll, range);
        AiBlock *cur_block = g_ai_cur_block;
        cur_block->step = (s16)((u16)cur_block->step + 1);
        cur_block->a0e = (u16)(base + jitter - spread);
        return;
    }
    if (step == 1) {
        block->a0e = (u16)(block->a0e - 1);
        if ((s16)block->a0e >= 0)
            return;
        if (chance_check(500))
            g_ai_cur_block->pressed = btn::A;  // A
        else
            g_ai_cur_block->pressed = btn::B;  // B
        AiBlock *cur_block = g_ai_cur_block;
        cur_block->step = (s16)((u16)cur_block->step + 1);
        return;
    }
    if (step != 2)
        return;
    if (g_ai_self->state == state::CaughtLegHolder)  // 0x5D
        return;
    Wrestler *o = g_ai_opp;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->flags &= ~(u32)ai_flags::ModeBits;
    block->opp_state_at_mode = o->state;
}

// N64 0x800B3A08: AI mode 51: picks A (0x8000) or B (0x4000) on chance_check(500) into block +0x0A, then holds it
// while in state 94 (0x5E); any other state: mode 0.
void ai_mode_51_leg_caught() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    if (step == 0) {
        if (chance_check(500))
            g_ai_cur_block->a0a = btn::A;  // A
        else
            g_ai_cur_block->a0a = btn::B;  // B
        AiBlock *cur_block = g_ai_cur_block;
        cur_block->step = (s16)((u16)cur_block->step + 1);
        return;
    }
    if (step != 1)
        return;
    if (g_ai_self->state == state::CaughtLegHeld) {  // 0x5E
        block->held = block->a0a;
        return;
    }
    Wrestler *o = g_ai_opp;
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->flags &= ~(u32)ai_flags::ModeBits;
    block->opp_state_at_mode = o->state;
}

// N64 0x800B3AD8: the reflex press factor by the CPU's perceived own health (block +0x16): 0.45 at 129 or more,
// 0.55 from 65 to 128, 0.65 below 65.
f32 ai_struggle_rate(AiBlock *block) {
    s16 health = block->a16;
    if (health >= 129)
        return 0.45f;  // 0x3EE66666
    if (health < 65)
        return 0.65f;  // 0x3F266666
    return 0.55f;      // 0x3F0CCCCD
}

// N64 0x800B3B24: AI mode 52: holds Down (0x0400) every frame; when the CPU's point_120 z (+0x74) is under 330,
// first drops to mode 0 (the hold is still written).
void ai_mode_52_walk_down() {
    if ((f64)g_ai_self->point_120.z < 330.0) {
        AiBlock *block = g_ai_cur_block;
        Wrestler *o = g_ai_opp;
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = o->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
    }
    g_ai_cur_block->held = btn::DDown;  // Down
}

// N64 0x800B3B90: AI mode 53: walks along the floor (d-pad held) toward a corner by the CPU's own ring
// zone, comparing its point_120 x or z with +-330; slot 2 heads the other way from the others. Reaching
// quarter 2 (slot 2) or 0 (other slots) from the right zone ends the mode (mode 0).
// - Slot 2: zone 0 D-down (x < -330) or D-left; zone 1 D-left (z < -330) or D-down; zone 2 D-left and
//   zone 3 D-down, ending the mode in quarter 2.
// - Other slots: zone 0 D-right and zone 1 D-up, ending the mode in quarter 0; zone 2 D-up (x > 330) or
//   D-right; zone 3 D-right (z > 330) or D-up.
void ai_mode_53_walk_to_centre() {
    Wrestler *w = g_ai_self;
    AiBlock *block = g_ai_cur_block;
    u16 dpad;
    bool end_mode = false;
    s16 zone = block->self_zone;
    if ((s8)w->slot == 2) {  // lb
        if (zone == ring_side::Far) {
            dpad = ((f64)w->point_120.x < -330.0) ? btn::DDown : btn::DLeft;  // D-down : D-left
        } else if (zone == ring_side::Right) {
            dpad = ((f64)w->point_120.z < -330.0) ? btn::DLeft : btn::DDown;  // D-left : D-down
        } else if (zone == ring_side::Near) {
            dpad = btn::DLeft;  // D-left
            end_mode = (block->self_quarter == ring_corner::NearLeft);
        } else if (zone == ring_side::Left) {
            dpad = btn::DDown;  // D-down
            end_mode = (block->self_quarter == ring_corner::NearLeft);
        } else {
            // ? the original stores a2 as it came in from ai_update's call (never set here).
            RV_UNDECOMPILED("ai_mode_53_walk_to_centre: own zone outside 0-3 stores an unset register");
        }
    } else {
        if (zone == ring_side::Far) {
            dpad = btn::DRight;  // D-right
            end_mode = (block->self_quarter == ring_corner::FarRight);
        } else if (zone == ring_side::Right) {
            dpad = btn::DUp;  // D-up
            end_mode = (block->self_quarter == ring_corner::FarRight);
        } else if (zone == ring_side::Near) {
            dpad = (330.0 < (f64)w->point_120.x) ? btn::DUp : btn::DRight;  // D-up : D-right
        } else if (zone == ring_side::Left) {
            dpad = (330.0 < (f64)w->point_120.z) ? btn::DRight : btn::DUp;  // D-right : D-up
        } else {
            // ? the original stores a2 as it came in from ai_update's call (never set here).
            RV_UNDECOMPILED("ai_mode_53_walk_to_centre: own zone outside 0-3 stores an unset register");
        }
    }
    if (end_mode) {
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->flags &= ~(u32)ai_flags::ModeBits;
        block->opp_state_at_mode = g_ai_opp->state;
    }
    g_ai_cur_block->held = dpad;  // held even on the frame the mode ends
}

// N64 0x800B3D5C: AI modes 54 and 55: by the opponent's flags_lo 0x200000 (mode 54: set, mode 55: clear)
// holds C-left (0x0002) and waits for its own state 48, then presses B (0x4000) in state 1; otherwise skips
// to the wait. Leaves the mode (mode 0) when the state is not the one expected.
// - Step 0: mode 54 with the opponent's flags_lo 0x200000, or mode 55 without it: held 0x0002, step 1;
//   otherwise step 2.
// - Step 1: own state 48 → step 2; otherwise mode 0.
// - Step 2: own state 43 or 48 waits; state 1 holds 0x4000, step 3; any other mode 0.
// - Step 3: own state 85 waits; otherwise mode 0.
void ai_mode_54_c_left_then_strike() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    switch (step) {
    case 0: {
        bool face_down = (g_ai_opp->flags_lo & flags_lo::FaceDown) != 0;
        bool hold_c_left = (block->mode == ai_mode::CLeftAtDownedOpponentVariant1) ? face_down : !face_down;
        if (!hold_c_left) {
            block->step = 2;
            return;
        }
        block->held = btn::CLeft;  // C-left
        block->step = (s16)(block->step + 1);
        return;
    }
    case 1:
        if (g_ai_self->state != state::FlipDownedOpponentAttacker)
            break;  // mode 0
        block->step = (s16)(step + 1);
        return;
    case 2: {
        s16 own_state = g_ai_self->state;
        if (own_state == state::SettleAfterAnimation || own_state == state::FlipDownedOpponentAttacker)
            return;
        if (own_state == state::Standing) {
            block->held = btn::B;  // B
            block->step = (s16)(block->step + 1);
            return;
        }
        block = g_ai_cur_block;
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    case 3:
        if (g_ai_self->state == state::BareHandedGroundAttack)
            return;
        break;  // mode 0
    default:
        return;
    }
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->flags &= ~(u32)ai_flags::ModeBits;
    block->opp_state_at_mode = g_ai_opp->state;
}

// N64 0x800B4264: AI modes 57 to 60: by the opponent's flags_lo 0x200000 (modes 57 / 59: clear, 58 / 60:
// set) hands over to mode 13; otherwise holds C-left (0x0002), waits for its own state 48, holds A (0x8000)
// through states 43 / 48 and waits out states 58 / 60. Leaves the mode (mode 0) when the state is not the
// one expected.
// - Step 0: modes 57 / 59 with the flag clear, or 58 / 60 with it set: mode 13, step 0. Otherwise (and in
//   any other mode) held 0x0002 (the other modes skip that) and the next step.
// - Step 1: own state 48 → step 2; otherwise mode 0.
// - Step 2: own state 43 or 48 holds 0x8000; 58 or 60 → step 3; any other mode 0.
// - Step 3: own state 58 or 60 waits; otherwise mode 0.
void ai_mode_57_c_left_or_ground_hold() {
    AiBlock *block = g_ai_cur_block;
    s16 step = block->step;
    switch (step) {
    case 0: {
        s16 mode = block->mode;
        if (mode == ai_mode::GroundGrappleFaceUp || mode == ai_mode::GroundGrappleFaceUpAlternate ||
            mode == ai_mode::GroundGrappleFaceDown || mode == ai_mode::GroundGrappleFaceDownAlternate) {
            bool face_down = (g_ai_opp->flags_lo & flags_lo::FaceDown) != 0;
            bool hand_over = (mode == ai_mode::GroundGrappleFaceUp || mode == ai_mode::GroundGrappleFaceUpAlternate)
                                 ? !face_down
                                 : face_down;
            if (hand_over) {
                block = g_ai_cur_block;
                block->mode = ai_mode::Grapple;  // mode 13
                block->step = 0;
                block->opp_state_at_mode = g_ai_opp->state;
                block->flags &= ~(u32)ai_flags::ModeBits;
                return;
            }
            g_ai_cur_block->held = btn::CLeft;  // C-left
        }
        block = g_ai_cur_block;
        block->step = (s16)(block->step + 1);
        return;
    }
    case 1:
        if (g_ai_self->state != state::FlipDownedOpponentAttacker)
            break;  // mode 0
        block->step = (s16)(step + 1);
        return;
    case 2: {
        s16 own_state = g_ai_self->state;
        if (own_state == state::FlipDownedOpponentAttacker || own_state == state::SettleAfterAnimation) {
            g_ai_cur_block->held = btn::A;  // A
            return;
        }
        if (own_state == state::GroundGrappleAttacker || own_state == state::GroundHoldAttacker) {
            block = g_ai_cur_block;
            block->step = (s16)(block->step + 1);
            return;
        }
        block = g_ai_cur_block;
        block->mode = ai_mode::Think;  // mode 0 (think)
        block->step = 0;
        block->opp_state_at_mode = g_ai_opp->state;
        block->flags &= ~(u32)ai_flags::ModeBits;
        return;
    }
    case 3: {
        s16 own_state = g_ai_self->state;
        if (own_state == state::GroundGrappleAttacker || own_state == state::GroundHoldAttacker)
            return;
        break;  // mode 0
    }
    default:
        return;
    }
    block->mode = ai_mode::Think;  // mode 0 (think)
    block->step = 0;
    block->flags &= ~(u32)ai_flags::ModeBits;
    block->opp_state_at_mode = g_ai_opp->state;
}

// N64 0x800B6DEC: how long w takes to recover (frames), by kind, from health, spirit and the slot tables;
// never below 0. `o` is read by kinds 1, 3, 5 and 6.
// - Kind 0 (down): 0 with flags_lo 0x80000; else 180 + 3 x heat (0x800FAF50) - (health + spirit) / 2 -
//   80 x the +0x40 word; x 1.5 in match type 0x02000000 with flags_lo 0x100; x 0.65 with flags_lo 0x80.
// - Kind 1: (o's spirit / 4 + 110) + 3 x w's pins taken (0x800FADD2), as u16 halves, - (health_eff + spirit
//   / 2); 87 when that is 90 or more and w's spirit is 90 or more.
// - Kind 2: 0 with flags_lo 0x80000; else 100 - (spirit / 2 + health / 4).
// - Kind 3: 60 with flags_lo 0x80000; else the shared tail.
// - Kind 4: 0 with flags_lo 0x80000; else 180 - (spirit / 2 + health / 4), 0 unless count-outs are on and
//   the count-out count (0x800FACE8) is 6 or more.
// - Kinds 5 and 6: 0 with flags_lo 0x80000; else the shared tail.
// - Shared tail: ((o's spirit / 2 + 300) - (health + w's spirit / 4)) / 2.
s16 escape_time(Wrestler *w, Wrestler *o, s32 kind) {
    s32 frames;  // a3
    switch ((s16)kind) {
    case 0: {
        if (w->flags_lo & flags_lo::FinisherMode)
            return 0;
        // s16 per slot at 0x800FAF50 (No Mercy's finisher_heat); the slot (lb) is not checked
        s32 base = mem_s16(A_LAST_HEALTH_CHANGE + 2u * (u32)(s32)(s8)w->slot) * 3 + 180;
        s32 vitality = ((s32)w->health + (s32)w->spirit) / 2;
        s32 down_penalty = (s32)w->down_count * 80;
        s32 value = base - vitality - down_penalty;  // a2
        frames = value;
        if (((u16)(g_match_type >> 16) & (match_type::Tag >> 16)) && (w->flags_lo & flags_lo::OnFloor))  // lhu: 0x02000000 of the word
            frames = (s32)((f64)(s32)(s16)value * 1.5);
        if (w->flags_lo & flags_lo::OnApron)
            frames = (s32)((f64)(s32)(s16)frames * 0.65);
        break;
    }
    case 1: {
        u16 opp_part = (u16)(o->spirit / 4 + 110);  // stored with sh, read back with lhu
        // u16 per slot at 0x800FADD2: pins taken; the slot (lb) is not checked
        u16 pins_part = (u16)(mem_s16(A_PINS_TAKEN + 2u * (u32)(s32)(s8)w->slot) * 3);
        s32 health_eff = wrestler_health_eff(w);
        s32 own_part = health_eff + w->spirit / 2;
        frames = (s32)opp_part + (s32)pins_part - own_part;
        if ((s16)frames < 90)
            break;
        if (w->spirit >= 90)
            frames = 87;
        break;
    }
    case 2:
        if (w->flags_lo & flags_lo::FinisherMode)
            return 0;
        frames = 100 - (w->spirit / 2 + w->health / 4);
        break;
    case 3:
        if (w->flags_lo & flags_lo::FinisherMode)
            return 60;
        goto shared_tail;
    case 4: {
        if (w->flags_lo & flags_lo::FinisherMode)
            return 0;
        frames = 180 - (w->spirit / 2 + w->health / 4);
        if (mem_s8(A_COUNTOUT_OPTION) != countout::Off)  // the count-out option (index into 0x800E3978)
            frames = (mem_s8(A_COUNTOUT_LEFT) < 6) ? 0 : frames;  // the count-out count
        break;
    }
    case 5:
    case 6:
        if (w->flags_lo & flags_lo::FinisherMode)
            return 0;
        goto shared_tail;
    default:
        // ? kinds outside 0-6 (sltiu: negative too) return the a3 the caller left (a fourth argument no
        // caller passes).
        RV_UNDECOMPILED("escape_time: kind outside 0-6 returns an unset register");
    }
    goto done;
shared_tail: {
        s16 opp_part = (s16)(o->spirit / 2 + 300);              // sh at sp+16
        s16 own_part = (s16)((s32)(u16)w->health + w->spirit / 4);  // lhu health + spirit / 4, sh at sp+18
        s32 diff = (s32)opp_part - (s32)own_part;
        frames = (s32)((u32)(diff + (s32)((u32)diff >> 31)) >> 1);  // srl: the low 16 bits are kept
    }
done:
    return ((s16)frames >= 0) ? (s16)frames : 0;
}

// N64 0x800B8278: a bit mask of who the camera follows, over the loaded wrestlers (+0x02 not -1).
// - Bit (64 << slot) for each with flags_lo 0x8000.
// - Bit (1 << slot) for each with flags_lo 0x200 (and not flags_lo 0x8000).
// - 0x10 when any such flags_lo 0x200 wrestler has flags_hi 0x6000, 0x20 when any has flags_lo 0x100.
u16 wrestlers_status_bits() {
    u32 mask = 0;      // a2
    u32 in_bit = 1;    // t1
    u32 out_bit = 64;  // t0
    for (s16 i = 0; i < 4; i++, out_bit <<= 1) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1) {  // the slot is not loaded
            in_bit <<= 1;
            continue;
        }
        if (w->flags_lo & flags_lo::Out) {
            mask |= out_bit;
            in_bit <<= 1;
            continue;
        }
        if (!(w->flags_lo & flags_lo::Legal)) {
            in_bit <<= 1;
            continue;
        }
        mask |= in_bit;
        if (w->flags_hi & flags_hi::InHold)
            mask |= 0x10;
        if (g_wrestlers[i].flags_lo & flags_lo::OnFloor)
            mask |= 0x20;
        in_bit <<= 1;
    }
    return (u16)mask;
}

// N64 0x800B9148: no count-out under way: shows the count-out HUD, sets the count-out clock to 0:00 and the
// counts left (0x800FACE8) to the count-out option's start value (s8 table at 0x800E3978).
void countout_reset() {
    hud_countout_show();
    clock_set(A_COUNTOUT_CLOCK, 0, 0);  // the count-out clock (three s16 words)
    mem_w8(A_COUNTOUT_LEFT, mem_u8(A_COUNTOUT_COUNTS + (s32)mem_s8(A_COUNTOUT_OPTION)));  // counts left = the option's start
}

// N64 0x800B955C: for each slot with any of flags_hi `mask_hi` / flags_lo `mask_lo`: clears them and records
// a fall with that slot as the loser and its pair_other as the winner.
// - The code (with mask_hi 0): 0x8000 for flags_lo 0x2000, 0x1000 for 0x1000, 0x10000 for 0x800.
// - Code 0x10000 (battle royal elimination): while entrants remain the fall is recorded (code 0x10000) with
//   sound 2; otherwise returns match_result's answer.
// - Other codes: when wrestler_out_ends_match says the slot's side is out, the fall is recorded with 0x100000
//   added, match_end_start is called and 1 returned; else the fall is recorded and the scan goes on.
// - Returns 0 when the scan ends.
u8 match_end(s32 mask_hi, s32 mask_lo) {
    u32 code = 0;        // s3
    bool code_set = false;
    if (mask_hi == 0) {
        if (mask_lo == flags_lo::Tko) { code = result_cause::Tko; code_set = true; }
        if (mask_lo == flags_lo::Submitted) { code = result_cause::Submission; code_set = true; }
        if (mask_lo == flags_lo::OverTheTop) { code = result_cause::CountOut; code_set = true; }
    }
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        u32 bits_hi = w->flags_hi, bits_lo = w->flags_lo;
        if (!(bits_hi & (u32)mask_hi) && !(bits_lo & (u32)mask_lo))
            continue;
        u8 winner = (u8)w->pair_other;  // lbu
        w->flags_hi = bits_hi & ~(u32)mask_hi;
        w->flags_lo = bits_lo & ~(u32)mask_lo;
        if (!code_set)
            // ? s3 is the caller's register when the masks are not one of the three pairs above.
            RV_UNDECOMPILED("match_end: unset code (s3) for these masks");
        // ? sp+16 / sp+24: only the bytes below are written; the rest are stale stack in the original.
        s8 winners[8] = {0};
        s8 losers[8] = {0};
        winners[0] = (s8)winner;
        winners[1] = -1;
        losers[0] = (s8)i;
        losers[1] = -1;
        losers[2] = -1;
        if (code == result_cause::CountOut) {
            if (mem_s16(A_ENTRANT_NEXT) < mem_s16(A_ENTRANT_COUNT)) {  // battle royal: entrants still to come
                match_record_fall(winners, losers, result_cause::CountOut, 1);
                host_sfx_slot(0, 2);
                continue;
            }
            return (u8)(s8)match_result(result_cause::CountOut);  // sign-extended byte in v0
        }
        if (wrestler_out_ends_match((s8)i)) {
            match_record_fall(winners, losers, code | result_cause::MatchOver, 1);
            match_end_start(winners[0], losers[0], (s32)code);
            return 1;
        }
        match_record_fall(winners, losers, code, 1);
    }
    return 0;
}

// N64 0x800BA6A8: battle royal (match type 0x04000000, read as the high halfword's 0x400): gives slot `slot`
// the next entrant from the list at 0x8007FBC0 (index 0x800EB478 of 0x800EB474, waiting 0x800EB476) in its
// +0x48 word and returns 1; otherwise (no battle royal or none left) clears +0x48 and returns 0.
u8 br_next_entrant(s8 slot) {
    if (((u16)(g_match_type >> 16) & (match_type::Elimination >> 16))) {  // lhu: 0x04000000 of the word
        s16 next = mem_s16(A_ENTRANT_NEXT);   // index of the next entrant
        if (next < mem_s16(A_ENTRANT_COUNT)) {  // entrants in all
            u16 waiting = mem_u16(A_ENTRANTS_WAITING);  // entrants still waiting
            mem_w16(A_ENTRANT_NEXT, (u16)(next + 1));
            u16 entrant = mem_u16(0x8007FBC0u + 2u * (u32)(s32)next);  // u16 list of entrants
            // The original does not check the slot.
            if ((u32)(s32)slot >= 4) RV_UNDECOMPILED("slot out of range");
            wf<u16>(&g_wrestlers[slot], 0x48) = entrant;
            mem_w16(A_ENTRANTS_WAITING, (u16)(waiting - 1));
            return 1;
        }
    }
    // The original does not check the slot.
    if ((u32)(s32)slot >= 4) RV_UNDECOMPILED("slot out of range");
    wf<u16>(&g_wrestlers[slot], 0x48) = 0;
    return 0;
}

// N64 0x800BCA10: the Irish whip, attacker (body of state 0x0B's handler): the grab and the choice of the
// side to send the runner to, the turn and release, then the reversal, the short-arm / return paths.
// - Step 0: clears flags_lo 0x2000000; flags78 0x800000 / 0x1000000 from w's / the opponent's attribute
//   bit 0x400 (+0x3C word of the record at attrs), both cleared with flags78 0x01 unless the opponent has
//   flags_lo 0x80000; the opponent's flags86 34 (98 with flags78 0x02); the distance (0x800EB480 per slot);
//   anim 3801 (3817 with flags78 0x80), mode 2. The direction: with flags78 0x80 the opponent's side + 2
//   (odd); else the d-pad's eight-way direction (0x800FAF8E per slot) - 1, or with none the even direction
//   nearest the facing turned 180; within 768 of the facing it becomes the nearest even (or, when odd, side)
//   direction. whip_target can take over. Then generic move 75; with flags78 0x1000000 anim 3809
//   (3819 with 0x80) and step 6; else an odd direction with flags_lo 0x40 sets the opponent's flags86 0x08
//   (clears 0x02), or turn_step = the turn to the direction / anim_player byte 4; the opponent's dir =
//   direction / 2; next step.
// - Step 1: unless flags78 0x800000: with the opponent's flags86 0x08, turn_step toward its side over the
//   frames left; both turn by turn_step; w is put at the distance in front of the opponent. At the
//   animation's end: flags78 0x80 places the runner; the opponent's flags_lo 0x2000000 → anim 3806 (stays
//   in the step); else anim 3803 (3807 with flags78 0x800000), counted, next step. keep_in_bounds_pair
//   unless flags78 0x80.
// - Step 2: keep_in_bounds_pair unless flags78 0x80; at the animation's end the settle.
// - Step 3: at the animation's end: generic move 4 hit, both turn 180, the runner placed, anim 3807 (move
//   5 first, with the opponent's flags78 0x800000) or 3803; back to step 2. keep_in_bounds_pair unless
//   flags78 0x80.
// - Step 4: the distance again, then step 5.
// - Step 5: count_timer counts down; while 0 or more: w moved by step_vec and turned by turn_step, the
//   opponent faces the other way and is put at the distance in front of w. pair_follow unless the
//   opponent's state_flags 0x04; at the animation's end the settle.
// - Step 6: pair_follow; at the animation's end generic move 6 on itself and the settle.
// - The settle: the last frame applied, state 43 now, pair_slot -1, flags_lo 0x40000000 cleared.
void state_0B_irish_whip_attacker_body() {
    switch (g_cur_wrestler->state_step) {
    case 0: {
        Wrestler *w = g_cur_wrestler;
        w->flags_lo &= ~(u32)flags_lo::LockupReversal;
        if (mem_u32(w->attrs + 0x3C) & 0x400)
            w->flags78 |= flags78::WhipTrip;
        if (mem_u32(g_cur_opponent->attrs + 0x3C) & 0x400)
            g_cur_wrestler->flags78 |= flags78::WhipResisted;
        w = g_cur_wrestler;
        u32 own_flags78 = w->flags78;
        if ((own_flags78 & flags78::FinisherMode) && !(g_cur_opponent->flags_lo & flags_lo::FinisherMode))
            w->flags78 = own_flags78 & ~(u32)flags78::WhipTrip & ~(u32)flags78::WhipResisted;
        g_cur_opponent->flags86 = flags86::Whipped | flags86::ToSide;
        if (g_cur_wrestler->flags78 & flags78::Strong)
            g_cur_opponent->flags86 = flags86::StrongWhip | flags86::Whipped | flags86::ToSide;
        f32 dist = vec_xz_dist_angle(&g_cur_wrestler->pos, &g_cur_opponent->pos, nullptr);
        mem_wf32(0x800EB480u + 4u * (u32)(s32)(s8)g_cur_slot, dist);  // f32 per slot: the whip distance
        w = g_cur_wrestler;
        wrestler_set_anim(w, (w->flags78 & flags78::CornerSlumped) ? 3817 : 3801, 2);
        s32 dir;            // s1
        s32 best_even = -1; // s3: ? the caller's register until a direction is under 2048 away
        s32 best_odd = -1;  // s4: ? likewise
        if (g_cur_wrestler->flags78 & flags78::CornerSlumped) {
            dir = (((s32)g_cur_opponent->dir + 2) & 3) << 1 | 1;
        } else {
            s32 best_gap = 2048;  // s2
            // 0x800E3D00: s32 angle per eight-way direction.
            for (s16 i = 0; i < 8; i += 2) {
                s32 back_angle = angle_add(g_cur_wrestler->facing, 2048);
                s32 gap = abs_i(angle_diff(back_angle, mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)i)));
                if (gap < best_gap) {
                    best_gap = gap;
                    best_even = i;
                }
            }
            best_gap = 2048;
            for (s16 i = 1; i < 8; i += 2) {
                s32 back_angle = angle_add(g_cur_wrestler->facing, 2048);
                s32 side_angle = aim_at_side_point(g_cur_wrestler, (s16)(i / 2));
                s32 gap = abs_i(angle_diff(back_angle, side_angle));
                if (gap < best_gap) {
                    best_gap = gap;
                    best_odd = i;
                }
            }
            // 0x800FAF8E: u16 per slot, the d-pad word.
            s16 dpad = dpad_dir8(mem_u16(A_DPAD_WORD + 2u * (u32)(s32)(s8)g_cur_slot));
            dir = dpad - 1;
            if (dpad == 0) {
                if (best_even < 0) RV_UNDECOMPILED("no even direction under 2048 away: s3 unset");
                dir = best_even;
            }
        }
        s32 gap = abs_i(angle_diff(mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)(s16)dir), g_cur_wrestler->facing));
        if (gap < 768) {
            s32 pick = (dir & 1) ? best_odd : best_even;
            // ? with flags78 0x80 both are the caller's s3 / s4 (never set in this function).
            if (pick < 0) RV_UNDECOMPILED("direction within 768 of the facing: s3 / s4 unset");
            dir = pick;
        }
        if ((u8)whip_target(g_cur_wrestler, g_cur_opponent, (s16)dir))
            return;
        move_stat_count(g_cur_wrestler, 75);
        w = g_cur_wrestler;
        u32 flags = w->flags78;
        if (flags & flags78::WhipResisted) {
            wrestler_set_anim(w, (flags & flags78::CornerSlumped) ? 3819 : 3809, 2);  // (0xEEB | 0xEE1) : 0xEE1
            g_cur_wrestler->state_step = 6;
            return;
        }
        if ((dir & 1) && (w->flags_lo & flags_lo::InRing)) {
            g_cur_opponent->flags86 = (u16)((g_cur_opponent->flags86 & (u16)~flags86::ToSide) | flags86::ToCorner);
        } else {
            s32 target = mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)(s16)dir);
            s32 back_angle = angle_add(g_cur_wrestler->facing, 2048);
            s32 turn = angle_diff(target, back_angle);
            w = g_cur_wrestler;
            s32 frames = w->anim_player[4];  // lbu +0x36C
            // anim_player byte 4 of 0: the original traps (break 7), as RV_DIV does.
            w->turn_step = RV_DIV(turn, frames);
        }
        g_cur_opponent->dir = (s16)((s16)dir / 2);
        g_cur_wrestler->state_step++;
        return;
    }
    case 1: {
        if (!(g_cur_wrestler->flags78 & flags78::WhipTrip)) {
            Wrestler *o = g_cur_opponent;
            if (o->flags86 & flags86::ToCorner) {
                s32 side_angle = aim_at_side_point(o, o->dir);
                s32 turn = angle_diff(side_angle, g_cur_opponent->facing);
                Wrestler *w = g_cur_wrestler;
                s16 frames = w->anim_frames_left;
                if (frames == 0)
                    frames = 1;
                w->turn_step = RV_DIV(turn, (s32)frames);
            }
            g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);
            g_cur_opponent->facing = angle_add(g_cur_opponent->facing, g_cur_wrestler->turn_step);
            // offset (0, -, distance): y is not written (point_at_offset reads x and z only).
            Vec3 offset;
            offset.x = 0.0f;
            offset.y = 0.0f;
            offset.z = mem_f32(0x800EB480u + 4u * (u32)(s32)(s8)g_cur_slot);
            point_at_offset(&g_cur_opponent->pos, &offset, g_cur_opponent->facing, &g_cur_wrestler->pos);
        }
        Wrestler *w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            goto bounds;
        if (w->flags78 & flags78::CornerSlumped)
            whip_place_runner(w, g_cur_opponent);
        if (g_cur_opponent->flags_lo & flags_lo::LockupReversal) {  // reversed
            wrestler_set_anim(g_cur_wrestler, 3806, 0);
            return;
        }
        w = g_cur_wrestler;
        wrestler_set_anim(w, ((w->flags78 >> 23) & 1) ? 3807 : 3803, 0);  // (0xEDF | 0xEDB) : 0xEDB
        move_use_count(g_cur_wrestler);
        g_cur_wrestler->state_step++;
        goto bounds;
    }
    case 2: {
        Wrestler *w = g_cur_wrestler;
        if (!(w->flags78 & flags78::CornerSlumped))
            keep_in_bounds_pair(w, g_cur_opponent, 1.0f, 2);
        if (g_cur_wrestler->anim_frames_left <= 0)
            goto settle;
        return;
    }
    case 3: {
        if (g_cur_wrestler->anim_frames_left > 0)
            goto bounds;
        wrestler_set_generic_move(g_cur_wrestler, 4);
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_opponent);
        g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, 2048);
        g_cur_opponent->facing = angle_add(g_cur_opponent->facing, 2048);
        whip_place_runner(g_cur_wrestler, g_cur_opponent);
        s32 anim = 3807;
        if (g_cur_opponent->flags78 & flags78::WhipTrip)
            wrestler_set_generic_move(g_cur_wrestler, 5);
        else
            anim = 3803;
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        g_cur_wrestler->state_step--;
        goto bounds;
    }
    case 4: {
        f32 dist = vec_xz_dist_angle(&g_cur_wrestler->pos, &g_cur_opponent->pos, nullptr);
        mem_wf32(0x800EB480u + 4u * (u32)(s32)(s8)g_cur_slot, dist);  // the whip distance
        g_cur_wrestler->state_step++;
    }
        // fall through
    case 5: {
        Wrestler *w = g_cur_wrestler;
        w->count_timer = (u16)(w->count_timer - 1);
        if ((s16)w->count_timer >= 0) {
            wrestler_translate(w, &w->step_vec);
            s32 facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);
            g_cur_wrestler->facing = facing;
            g_cur_opponent->facing = angle_add(facing, 2048);
            // offset (0, -, distance): y is not written (point_at_offset reads x and z only).
            Vec3 offset;
            offset.x = 0.0f;
            offset.y = 0.0f;
            offset.z = mem_f32(0x800EB480u + 4u * (u32)(s32)(s8)g_cur_slot);
            point_at_offset(&g_cur_wrestler->pos, &offset, g_cur_wrestler->facing, &g_cur_opponent->pos);
        }
        if (!(g_cur_opponent->state_flags & 0x4)) {
            u16 mask = (g_cur_wrestler->dir & 1) ? 3072 : 768;  // lhu +0x3E
            pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 2.0f, mask, 0xFFFFE);
        }
        if (g_cur_wrestler->anim_frames_left <= 0)
            goto settle;
        return;
    }
    case 6:
        pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 1.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(g_cur_wrestler, 6);
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_wrestler);
        goto settle;
    default:
        return;
    }
bounds:
    if (!(g_cur_wrestler->flags78 & flags78::CornerSlumped))
        keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 1.0f, 2);
    return;
settle:
    anim_end_apply(g_cur_wrestler);
    wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x2B settle
    g_cur_wrestler->pair_slot = -1;
    g_cur_wrestler->flags_lo &= ~(u32)flags_lo::PairLeader;
}

// N64 0x800BD45C: the whipped runner's side of an Irish whip (step by step on g_cur_wrestler against
// g_cur_opponent).
// - Overview: step 0 picks the run animation (a set state_flags bit 0x1-0x8 goes straight to the hit at step 4,
//   opponent flags78 0x1000000 to step 5); steps 1-3 run and rebound until the run ends in state 3 (run), a
//   reversal (flags_lo 0x2000000: the pair swaps into states 0x0B / 0x0C) or a hit (anim 3808); step 4 takes
//   the attacker's hit, step 5 settles into state 0x2B.
// - Step 0, state_flags & 0xF: anim 3812 (bit 0x1), 3814 (bit 0x2, also flags_lo &= ~0x100, |= 0x40) or 3816,
//   mode 2, step 4. Else opponent flags78 0x1000000: anim 3810 / 3820 (opponent flags78 0x80), step 5; else anim
//   3802 / 3818, step 1.
// - Steps 1-2: keep_in_bounds_pair unless the opponent has flags78 0x80.
// - Step 1, at the animation's end: reverses (flags_lo 0x2000000: anim 3805,
//   wrestler_pair_set_state_move(w, 0x0B, o, 0x0C), both to step 3, w->flags78 = o's & 0x80, the opponent takes
//   w's flags86 and dir) or plays 3804 / 3808 (opponent flags78 0x800000) and goes on to step 2.
// - Step 2, at the animation's end: clears flags_lo 0x1000000 and, after anim 3808, takes the hit (stamp 5);
//   otherwise it zeroes the slot's rebound count, sets the run vector and changes to state 3 at step 2.
// - Step 3: keep_in_bounds_pair unless w has flags78 0x80; at the end anim 3804 / 3808 (w's flags78 0x800000),
//   back to step 2.
// - Step 4: pair_follow (unless state_flags 0x4), at the end the hit: stamp 7 / 8 / 9 / 9 by state_flags bit 0x1 /
//   0x2 / 0x4 / 0x8, apply_damage, move_aftermath_check.
// - Step 5: pair_follow, at the end state 0x2B.
void state_0C_irish_whip_runner_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s32 anim;
        u16 state_bits = w->state_flags;
        if (state_bits & 0xF) {
            if (state_bits & 0x1) {
                anim = 3812;
            } else if (!(state_bits & 0x2)) {
                anim = 3816;
            } else {
                w->flags_lo = (w->flags_lo & ~(u32)flags_lo::OnFloor) | flags_lo::InRing;
                anim = 3814;
            }
            g_cur_wrestler->state_step = 4;
        } else {
            u32 opp_flags = g_cur_opponent->flags78;
            if (opp_flags & flags78::WhipResisted) {
                anim = (opp_flags & flags78::CornerSlumped) ? 3820 : 3810;
                wrestler_set_anim(w, anim, 2);
                g_cur_wrestler->state_step = 5;
                break;
            }
            anim = (opp_flags & flags78::CornerSlumped) ? 3818 : 3802;
            w->state_step = (s16)(w->state_step + 1);
        }
        wrestler_set_anim(g_cur_wrestler, anim, 2);
        break;
    }
    case 1:
        if (!(g_cur_opponent->flags78 & flags78::CornerSlumped))
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 1.0f, 2);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            break;
        if (w->flags_lo & flags_lo::LockupReversal) {
            // The runner reverses the whip: the pair swaps roles.
            wrestler_set_anim(w, 3805, 0);
            wrestler_pair_set_state_move(g_cur_wrestler, state::IrishWhipAttacker, g_cur_opponent, state::IrishWhipRunner);  // 0x0B whip_attacker / 0x0C whip_runner
            {
                Wrestler *self = g_cur_wrestler;
                Wrestler *o = g_cur_opponent;
                self->state_step = 3;
                o->state_step = 3;
                u32 opp_flags = o->flags78;
                u16 run_flags = self->flags86;
                self->flags78 = opp_flags & flags78::CornerSlumped;
                o->flags86 = run_flags;
                o->dir = self->dir;
            }
        } else {
            wrestler_set_anim(w, (g_cur_opponent->flags78 & flags78::WhipTrip) ? 3808 : 3804, 0);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        }
        break;
    case 2:
        if (!(g_cur_opponent->flags78 & flags78::CornerSlumped))
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 1.0f, 2);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            break;
        {
            s16 anim = w->anim_id;
            w->flags_lo &= ~(u32)flags_lo::MoveReversal;
            if (anim == 3808) {
                wrestler_set_generic_move(w, 5);
                apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_opponent);
                anim_end_apply(g_cur_wrestler);
                wrestler_settle_pose(g_cur_wrestler);
            } else {
                // The slot's rebound count (s16 per slot at 0x800FADC6), by the signed slot byte.
                mem_w16(A_REBOUND_COUNT + 2u * (u32)(s32)(s8)g_cur_slot, 0);
                f32 speed = walk_speed(w, nullptr, 2);
                vec_from_angle(g_cur_wrestler->facing, speed, &g_cur_wrestler->step_vec);
                wrestler_set_state_now(g_cur_wrestler, state::Running);  // run
                g_cur_wrestler->state_step = 2;
            }
        }
        break;
    case 3:
        // Reads the wrestler's own flags78 here (steps 1-2 read the opponent's).
        if (!(w->flags78 & flags78::CornerSlumped)) {
            keep_in_bounds_pair(w, g_cur_opponent, 1.0f, 2);
            w = g_cur_wrestler;
        }
        if (w->anim_frames_left > 0)
            break;
        wrestler_set_anim(w, (w->flags78 & flags78::WhipTrip) ? 3808 : 3804, 0);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step - 1);
        break;
    case 4: {
        if (!(w->state_flags & 0x4)) {
            pair_follow(w, g_cur_opponent, nullptr, 2.0f, (u16)((w->dir & 1) ? 3072 : 768), 0xFFFFE);
            w = g_cur_wrestler;
        }
        if (w->anim_frames_left > 0)
            break;
        u16 state_bits = w->state_flags;
        // ? the original keeps the stamp in s0 and sets it only for a set bit 0x1-0x8; with none set it passes
        // whatever s0 held on entry (the caller's register). Step 4 is entered only with one of them set.
        s32 stamp = 0;
        if (state_bits & 0x1)
            stamp = 7;
        if (state_bits & 0x2)
            stamp = 8;
        if (state_bits & 0x4)
            stamp = 9;
        if (state_bits & 0x8)
            stamp = 9;
        wrestler_set_generic_move(w, (s16)stamp);
        apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        move_aftermath_check(g_cur_wrestler, g_cur_wrestler, 2);
        break;
    }
    case 5:
        pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 1.0f, 0, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x2B settle
        break;
    default:
        break;
    }
}

// N64 0x800BD980: the whipper's choice of where to send the runner, for side / corner `dir` (the runner's
// direction, halved to index the side angles 0x800E3CA0 and corner angles 0x800E3CC0). Needs flags78 0x2.
// Returns 1 when a throw is set up: the animation (mode 2), a 15-frame step from the position to a target, both
// dir fields set to dir / 2, the turn per frame toward the side / corner angle, count_timer 15, step 4.
// - flags_lo 0x40 and an odd dir (into a corner): facing within 768 of the corner angle and point_120 past
//   +-150 on both axes in that corner; target +-190 on both axes, anim 3815, o->state_flags |= 4,
//   move_stat_count(w, 83).
// - flags_lo 0x40, even dir (off the ropes), not with match rule 0x04000000: facing within 1536 of the side angle
//   and point_120 past 130 toward that side; target 190 on that axis, anim 3811, o->state_flags |= 1,
//   move_stat_count(w, 80).
// - flags_lo 0x100, even dir (on the floor): facing within 1536 of the side angle; point_120 280-380 out on that
//   side and within 230 along it: target 320 out, anim 3813, o->state_flags |= 2 (no move_stat_count). Otherwise,
//   z past 528: side 0 z past 1150 (target z 1208), side 1 x past 74 (134), side 3 x below -74 (-134); z up to
//   528: side 0 z past 428 with |x| past 174 (z 488), side 1 x past 428 (488), side 2 z below -428 (-488), side 3 x
//   below -380 (-488); anim 3815, o->state_flags |= 8, move_stat_count(w, 81).
// - move_stat_count is followed by move_use_count(w).
u8 whip_target(Wrestler *w, Wrestler *o, s16 dir) {
    if (!(w->flags78 & flags78::Strong))
        return 0;
    s32 ok = 0;
    s32 anim;
    s32 aim;  // the side / corner angle the turn aims at
    // ? the original's target is 4 words on the stack (x, y, z and, on the even-dir paths, a copy of the facing);
    // the corner path leaves y and the fourth word unset. vec_xz_step reads x and z only.
    Vec3 target;
    s32 side = dir / 2;  // (dir + sign) >> 1: rounds toward zero
    if (w->flags_lo & flags_lo::InRing) {
        if (dir & 1) {
            // Into a corner: facing within 768 of the corner's angle (s32 per corner at 0x800E3CC0).
            if (abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)side), w->facing)) >= 768)
                return 0;
            switch (side) {
            case ring_corner::FarRight:
                if (150.0 < (f64)w->point_120.x && 150.0 < (f64)w->point_120.z) {
                    ok = 1;
                    target.x = 190.0f;
                    target.z = 190.0f;
                }
                break;
            case ring_corner::NearRight:
                if (150.0 < (f64)w->point_120.x && (f64)w->point_120.z < -150.0) {
                    ok = 1;
                    target.x = 190.0f;
                    target.z = -190.0f;
                }
                break;
            case ring_corner::NearLeft:
                if ((f64)w->point_120.x < -150.0 && (f64)w->point_120.z < -150.0) {
                    ok = 1;
                    target.x = -190.0f;
                    target.z = -190.0f;
                }
                break;
            case ring_corner::FarLeft:
                if ((f64)w->point_120.x < -150.0 && 150.0 < (f64)w->point_120.z) {
                    ok = 1;
                    target.x = -190.0f;
                    target.z = 190.0f;
                }
                break;
            default:
                break;
            }
            if (!ok)
                return 0;
            anim = 3815;
            o->state_flags |= 0x4;
            aim = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)(dir / 2));
            move_stat_count(w, 83);
            move_use_count(w);
        } else {
            // lhu of g_match_rules' top halfword, bit 0x400 (0x04000000 of the word).
            if ((u16)(g_match_rules >> 16) & (match_rules::OverTheTop >> 16))
                return 0;
            // Facing within 1536 of the side's angle (s32 per side at 0x800E3CA0).
            if (abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)side), w->facing)) >= 1536)
                return 0;
            target = w->pos;  // (the original also copies the facing into the word after it)
            switch (side) {
            case ring_side::Far:
                if (130.0 < (f64)w->point_120.z) {
                    ok = 1;
                    target.z = 190.0f;
                }
                break;
            case ring_side::Right:
                if (130.0 < (f64)w->point_120.x) {
                    ok = 1;
                    target.x = 190.0f;
                }
                break;
            case ring_side::Near:
                if ((f64)w->point_120.z < -130.0) {
                    ok = 1;
                    target.z = -190.0f;
                }
                break;
            case ring_side::Left:
                if ((f64)w->point_120.x < -130.0) {
                    ok = 1;
                    target.x = -190.0f;
                }
                break;
            default:
                break;
            }
            if (!ok)
                return 0;
            anim = 3811;
            o->state_flags |= 0x1;
            aim = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)(dir / 2));
            move_stat_count(w, 80);
            move_use_count(w);
        }
    } else {
        if (!(w->flags_lo & flags_lo::OnFloor))
            return 0;
        if (dir & 1)
            return 0;
        if (abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)side), w->facing)) >= 1536)
            return 0;
        target = w->pos;  // (the original also copies the facing into the word after it)
        switch (side) {
        case ring_side::Far: {
            f64 z = (f64)w->point_120.z;
            if (-380.0 < z && z < -280.0) {
                f64 x = (f64)w->point_120.x;
                if (-230.0 < x && x < 230.0) {
                    ok = 1;
                    target.z = -320.0f;
                }
            }
            break;
        }
        case ring_side::Right: {
            f64 x = (f64)w->point_120.x;
            if (-380.0 < x && x < -280.0) {
                f64 z = (f64)w->point_120.z;
                if (-230.0 < z && z < 230.0) {
                    ok = 1;
                    target.x = -320.0f;
                }
            }
            break;
        }
        case ring_side::Near: {
            f64 z = (f64)w->point_120.z;
            if (z < 380.0 && 280.0 < z) {
                f64 x = (f64)w->point_120.x;
                if (-230.0 < x && x < 230.0) {
                    ok = 1;
                    target.z = 320.0f;
                }
            }
            break;
        }
        case ring_side::Left: {
            f64 x = (f64)w->point_120.x;
            if (x < 380.0 && 280.0 < x) {
                f64 z = (f64)w->point_120.z;
                if (-230.0 < z && z < 230.0) {
                    ok = 1;
                    target.x = 320.0f;
                }
            }
            break;
        }
        default:
            break;
        }
        if (ok) {
            anim = 3813;
            o->state_flags |= 0x2;
            aim = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)(dir / 2));
        } else {
            f64 z = (f64)w->point_120.z;
            s32 floor_side = dir / 2;
            if (528.0 < z) {
                switch (floor_side) {
                case ring_side::Far:
                    if (1150.0 < z) {
                        ok = 1;
                        target.z = 1208.0f;
                    }
                    break;
                case ring_side::Right:
                    if (74.0 < (f64)w->point_120.x) {
                        ok = 1;
                        target.x = 134.0f;
                    }
                    break;
                case ring_side::Left:
                    if ((f64)w->point_120.x < -74.0) {
                        ok = 1;
                        target.x = -134.0f;
                    }
                    break;
                default:  // 2 and negative: nothing
                    break;
                }
            } else {
                switch (floor_side) {
                case ring_side::Far:
                    if (428.0 < z) {
                        f64 x = (f64)w->point_120.x;
                        if (x < -174.0 || 174.0 < x) {
                            ok = 1;
                            target.z = 488.0f;
                        }
                    }
                    break;
                case ring_side::Right:
                    if (428.0 < (f64)w->point_120.x) {
                        ok = 1;
                        target.x = 488.0f;
                    }
                    break;
                case ring_side::Near:
                    if (z < -428.0) {
                        ok = 1;
                        target.z = -488.0f;
                    }
                    break;
                case ring_side::Left:
                    // ? -380 here where the other sides use 428 (constant 0x800E5820)
                    if ((f64)w->point_120.x < -380.0) {
                        ok = 1;
                        target.x = -488.0f;
                    }
                    break;
                default:
                    break;
                }
            }
            if (!ok)
                return 0;
            anim = 3815;
            o->state_flags |= 0x8;
            aim = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)(dir / 2));
            move_stat_count(w, 81);
            move_use_count(w);
        }
    }
    wrestler_set_anim(w, (s16)anim, 2);
    vec_xz_step(&w->pos, &target, 15, &w->step_vec);
    s16 half_dir = (s16)(dir / 2);
    o->dir = half_dir;
    w->dir = half_dir;
    // The original divides by a register (s4, 15 on every path) with IDO's checks, so it is RV_DIV here; it
    // cannot trap.
    w->turn_step = RV_DIV(angle_diff(aim, w->facing), 15);
    w->count_timer = 15;
    w->state_step = 4;
    return 1;
}

// N64 0x800BE908: the runner's side of a whip from a context move (g_cur_wrestler against g_cur_opponent): it
// plays the animation after the attacker's (opponent anim_id + 1), steered by the attacker's state_flags, then
// takes the hit and settles into state 0x2B.
// - Step 0: anim o->anim_id + 1, mode 3, step 1.
// - Step 1, at the animation's end: facing turned by 0x400 (-0x400 with the opponent's state_flags 0x1), anim
//   o->anim_id + 1, mode 1, step 2.
// - Step 2: opponent state_flags 0x2: anim o->anim_id + 1 (mode 3), step 3; 0x4: the same, step 4; otherwise
//   whip_push_check sets the opponent's state_flags 0x4 when it passes.
// - Step 3, at the end: stamp 39 (state 0x0E) / 40, apply_damage, move_aftermath_check.
// - Step 4, at the end: state 0x2B.
void state_0E_ropes_lockup_push_from_ring_defender_body() {
    switch (g_cur_wrestler->state_step) {
    case 0:
        wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_opponent->anim_id + 1), 3);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        break;
    case 1: {
        Wrestler *w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            break;
        // 0x400, or -0x400 when the attacker's state_flags has 0x1: (-(bit) & -1024) | 0x400.
        s32 turn = (s32)((-(s32)(g_cur_opponent->state_flags & 0x1) & -1024) | 0x400);
        s32 facing = angle_add(w->facing, turn);
        g_cur_wrestler->facing = facing;
        wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_opponent->anim_id + 1), 1);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        break;
    }
    case 2: {
        Wrestler *o = g_cur_opponent;
        u16 opp_state_flags = o->state_flags;
        if (opp_state_flags & 0x2) {
            wrestler_set_anim(g_cur_wrestler, (s16)(o->anim_id + 1), 3);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        } else if (opp_state_flags & 0x4) {
            wrestler_set_anim(g_cur_wrestler, (s16)(o->anim_id + 1), 3);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 2);
        } else if ((u8)whip_push_check(g_cur_wrestler, o) != 0) {
            g_cur_opponent->state_flags |= 0x4;
        }
        break;
    }
    case 3: {
        Wrestler *w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            break;
        wrestler_set_generic_move(w, (w->state == state::RopesLockupPushFromRingDefender) ? 39 : 40);  // 0x0E apron_lockup_pushed
        apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        move_aftermath_check(g_cur_wrestler, g_cur_wrestler, 2);
        break;
    }
    case 4: {
        Wrestler *w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x2B settle
        break;
    }
    default:
        break;
    }
}

// N64 0x800BF254: clears the slot's s16 countdown at 0x800EB4B8 (the one hit_flash_tick runs), by the
// signed slot byte.
void hit_flash_clear(s8 slot) {
    mem_w16(A_HIT_FLASH_TIMER + 2u * (u32)(s32)slot, 0);
}

// N64 0x800BF26C: clears flags_hi 0x10000000 and counts the slot's s16 at 0x800EB4B8 down by one; while it stays
// at 0 or above the bit is set again, and once it goes below 0 it is held at 0.
void hit_flash_tick(Wrestler *w) {
    w->flags_hi &= ~(u32)flags_hi::HitFlash;
    u32 timer_addr = A_HIT_FLASH_TIMER + 2u * (u32)(s32)(s8)w->slot;  // s16 per slot
    u16 left = (u16)(mem_u16(timer_addr) - 1);
    mem_w16(timer_addr, left);
    if ((s16)left < 0)
        mem_w16(A_HIT_FLASH_TIMER + 2u * (u32)(s32)(s8)w->slot, 0);
    else
        w->flags_hi |= flags_hi::HitFlash;
}

// N64 0x800BF700: the spirit meter's timers, by op `op`, with four s16 per-slot timers: 0x800EB498 (the spirit
// drift, 120 frames), 0x800EB4A0 (flags_lo 0x20000, 300), 0x800EB4A8 (flags_lo 0x40000, 600) and 0x800EB4B0
// (flags_lo 0x80000, 600). Returns 0, or for op 4 the 0x800EB4B0 timer.
// - 0: all four reset.
// - 1 (not with flags_lo 0xE0000): the other three reset; every 120 frames the spirit moves: with flags_lo 0x100
//   against an opponent without it, down 8 (to 1 at least); otherwise toward 50: down 1 from above 50, up 3 below
//   31, up 2 from 31 to 49.
// - 2: each of flags_lo 0x40000 / 0x80000 / 0x20000 resets the other two timers and counts its own down; at 0
//   the spirit is set to 70 / 50 / 50 and the bit cleared.
// - 3: flags_lo 0x40000 / 0x80000 take 60 off their own timer.
s16 spirit_update(Wrestler *w, Wrestler *o, s16 op) {
    u32 slot_offset = 2u * (u32)(s32)(s8)w->slot;  // the timers are s16 per slot
    u32 drift_timer = 0x800EB498u + slot_offset;
    u32 empty_timer = 0x800EB4A0u + slot_offset;
    u32 special_timer = 0x800EB4A8u + slot_offset;
    u32 finisher_timer = 0x800EB4B0u + slot_offset;
    switch (op) {
    case 0:
        mem_w16(drift_timer, 120);
        mem_w16(empty_timer, 300);
        mem_w16(special_timer, 600);
        mem_w16(finisher_timer, 600);
        return 0;
    case 1: {
        if (w->flags_lo & flags_lo::SpiritMode)
            return 0;
        mem_w16(empty_timer, 300);
        mem_w16(special_timer, 600);
        mem_w16(finisher_timer, 600);
        u16 left = (u16)(mem_u16(drift_timer) - 1);
        mem_w16(drift_timer, left);
        if ((s16)left > 0)
            return 0;
        mem_w16(drift_timer, 120);
        if ((w->flags_lo & flags_lo::OnFloor) && !(o->flags_lo & flags_lo::OnFloor)) {
            w->spirit = (s16)(w->spirit - 8);
            if (w->spirit > 0)
                return 0;
            w->spirit = 1;
            return 0;
        }
        s16 spirit = w->spirit;
        if (spirit >= 51)
            w->spirit = (s16)(spirit - 1);
        else if (spirit == 50)
            return 0;
        else if (spirit < 31)
            w->spirit = (s16)(spirit + 3);
        else
            w->spirit = (s16)(spirit + 2);  // ? 49 + 2 overshoots 50 (then drifts back down)
        return 0;
    }
    case 2: {
        if (w->flags_lo & flags_lo::Special) {
            mem_w16(empty_timer, 300);
            mem_w16(finisher_timer, 600);
            u16 left = (u16)(mem_u16(special_timer) - 1);
            mem_w16(special_timer, left);
            if ((s16)left <= 0) {
                w->spirit = 70;
                w->flags_lo &= ~(u32)flags_lo::Special;
            }
        }
        if (w->flags_lo & flags_lo::FinisherMode) {
            mem_w16(empty_timer, 300);
            mem_w16(special_timer, 600);
            u16 left = (u16)(mem_u16(finisher_timer) - 1);
            mem_w16(finisher_timer, left);
            if ((s16)left <= 0) {
                w->spirit = 50;
                w->flags_lo &= ~(u32)flags_lo::FinisherMode;
            }
        }
        if (w->flags_lo & flags_lo::SpiritEmpty) {
            mem_w16(special_timer, 600);
            mem_w16(finisher_timer, 600);
            u16 left = (u16)(mem_u16(empty_timer) - 1);
            mem_w16(empty_timer, left);
            if ((s16)left <= 0) {
                w->spirit = 50;
                w->flags_lo &= ~(u32)flags_lo::SpiritEmpty;
            }
        }
        return 0;
    }
    case 3:
        if (w->flags_lo & flags_lo::Special)
            mem_w16(special_timer, (u16)(mem_u16(special_timer) - 60));
        if (w->flags_lo & flags_lo::FinisherMode)
            mem_w16(finisher_timer, (u16)(mem_u16(finisher_timer) - 60));
        return 0;
    case 4:
        return mem_s16(finisher_timer);
    default:
        return 0;
    }
}

// N64 0x800BFC90: 1 while the wrestler in `slot` has flags_lo 0x40000 (the 0x800EB4A8 spirit timer's bit; read by
// the HUD panels), else 0.
u8 is_special(s8 slot) {
    // The original does not check the slot.
    if ((u32)(s32)slot >= 4) RV_UNDECOMPILED("is_special: slot out of range");
    return (g_wrestlers[slot].flags_lo & flags_lo::Special) ? 1 : 0;
}

// N64 0x800C0004: from match_tick, brings wrestlers in.
// - Match type 0x01000000 with rule 0x02000000 (the upper halfwords' 0x100 / 0x200): a run-in into slot 2 or 3
//   (chance_check(500) tries 2 first, otherwise 3 first); once one succeeds, nothing else this frame.
// - Match type 0x04000000 (battle royal): each wrestler with flags_lo 0x10 that stands (state 1) or is down
//   (0x2C) loses the bit and goes into state 0x8F (run_in), which brings the next entrant in.
void run_in_check() {
    // lhu of the upper halves of g_match_type (0x8007E280) and g_match_rules (0x8007F0A0).
    if (((u16)(g_match_type >> 16) & (match_type::Singles >> 16)) && ((u16)(g_match_rules >> 16) & (match_rules::RunIns >> 16))) {
        if (chance_check(500) != 0) {
            if ((u8)run_in_try(2) != 0)
                return;
            if ((u8)run_in_try(3) != 0)
                return;
        } else {
            if ((u8)run_in_try(3) != 0)
                return;
            if ((u8)run_in_try(2) != 0)
                return;
        }
    }
    if (!((u16)(g_match_type >> 16) & (match_type::Elimination >> 16)))
        return;
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (!(w->flags_lo & flags_lo::NextEntrantPending))
            continue;
        if (w->state == state::Standing || w->state == state::LyingDown) {  // stand / down
            w->flags_lo &= ~(u32)flags_lo::NextEntrantPending;
            wrestler_set_state_now(w, state::RunIn);  // 0x8F run_in
        }
    }
}

// N64 0x800C0354: body of state 0x8F (run-in): a wrestler who joins the match mid-way. Sets flags_hi 0x10, claims
// the slot's run-in bit (u16 table 0x800E3AB4) in A_RUNIN_FLAGS (returns if another run-in bit is set), asks for a
// camera, then steps through loading the wrestler's files, placing it outside the ring and walking / dropping it in.
// - Every frame: flags_hi |= 0x10; A_RUNIN_FLAGS & (bit ^ 0xF) set: return; else A_RUNIN_FLAGS |= bit; camera
//   request 292 below step 5, else the slot's camera (u16 table 0x800E3970) | 0x21.
// - Step 0: waits for the animation to end.
// - Steps 1-3: hide the model, then file_read the move-set files (header, moves, animations) of the roster word
//   at +0x48, the base file id kept in 0x800EB4C0, as match_load_movesets does for the starting four.
// - Step 4: waits until wrestler_model_set_name (the model is loaded?) returns 0.
// - Step 5: shows the model (battle royal: wrestler_reset with +0x48 again), clears flags_lo 0x1C0, places the
//   wrestler (+0x02 == 1: flags_lo 0x40, y 1496, step 8 with anim 4317; else flags_lo 0x100, z 1144, a walk at
//   1.25 x walk speed), becomes its partner's partner, gets spirit 100 / flags_lo 0x80024 in singles, weapon_pick_type 6.
// - Step 6: walks along step_vec; at the ring (wrestler_slide) anim base 11 and the next step; with rules 0x400
//   or no slide, keep_in_bounds_self, then flags_lo 0xC0 and anim 3709.
// - Step 8: drops 10 a frame on +0x50 to 90, then anim 4318 and the next step.
// - Steps 7 and 9: at the animation's end clears its run-in bit and settles (0x2B).
// - Steps 6 and 8 call wrestler_bbox on their fifth frame (count_timer).
void state_8F_run_in_body() {
    Wrestler *w = g_cur_wrestler;
    s32 slot = (s8)g_cur_slot;
    w->flags_hi |= flags_hi::Busy;
    // 0x800E3AB4: u16 run-in bit per slot.
    u16 runin_bit = mem_u16(0x800E3AB4u + 2u * (u32)slot);
    u16 active_runins = mem_u16(A_RUNIN_FLAGS);
    if (active_runins & (runin_bit ^ runin_flags::RunningIn))
        return;
    mem_w16(A_RUNIN_FLAGS, (u16)(active_runins | runin_bit));
    u16 camera;
    if (w->state_step < 5)
        camera = 292;
    else
        camera = (u16)(mem_u16(A_CAM_REQUEST_SLOT_HI + 2u * (u32)slot) | 0x21);  // 0x800E3970: u16 camera per slot
    mem_w16(A_CAM_REQUEST, camera);
    w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        if (g_cur_wrestler->anim_frames_left <= 0)
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 1: {
        wrestler_model_visible((s8)g_cur_slot, 0);
        u16 roster_word = (u16)g_cur_wrestler->ally_id;  // lhu: the run-in's roster word
        // 0x80038A64: u32 pointers to u16 file-id lists, by roster bits 8-11; the low byte is 1-based.
        u32 file_list = mem_u32(A_ROSTER_FILE_LISTS + (((u32)roster_word & 0xF00) >> 6));
        u16 base_file = mem_u16(file_list + (u32)((s32)((u32)roster_word & 0xFF) - 1) * 2u);
        mem_w16(0x800EB4C0u, base_file);  // 0x800EB4C0: u16, the run-in's base file id
        u32 header_info[4];  // sp+16
        file_read(header_info, base_file, A_ATTRS + 64u * (u32)(s32)(s8)g_cur_slot);
        break;
    }
    case 2: {
        u32 moves_info[4];  // sp+32
        file_read(moves_info, (u16)(mem_u16(0x800EB4C0u) + 1),
                  A_MOVESETS + 6704u * (u32)(s32)(s8)g_cur_slot);
        break;
    }
    case 3: {
        u32 anims_info[4];  // sp+48
        file_read(anims_info, (u16)(mem_u16(0x800EB4C0u) + 2),
                  A_MOVE_ANIMS + 1536u * (u32)(s32)(s8)g_cur_slot);
        break;
    }
    case 4:
        if ((u16)wrestler_model_set_name((s8)g_cur_slot, g_cur_wrestler->ally_id) != 0)
            return;
        break;
    case 5: {
        wrestler_model_visible((s8)g_cur_slot, 1);
        if (g_match_type & match_type::Elimination)  // lhu of the upper half: battle royal
            wrestler_reset((s8)g_cur_slot, g_cur_wrestler->ally_id, 1);
        w = g_cur_wrestler;
        w->flags_lo &= ~flags_lo::AnyPlace;
        if (w->roster_id == 1) {
            w->facing = 2048;
            w->pos.x = 0.0f;
            w->pos.z = 0.0f;
            w->flags_lo |= flags_lo::InRing;
            w->pos.y = 1496.0f;
        } else {
            w->facing = 2048;
            w->pos.x = 0.0f;
            w->pos.y = 0.0f;
            w->flags_lo |= flags_lo::OnFloor;
            w->pos.z = 1144.0f;
        }
        s32 partner = w->partner;
        if ((u32)partner >= 4) RV_UNDECOMPILED("state_8F_run_in_body: partner slot out of range");  // the original does not check
        g_wrestlers[partner].partner = (s8)g_cur_slot;  // lbu of the slot, stored as a byte
        if ((u16)(g_match_type >> 16) & (match_type::Singles >> 16)) {  // lhu of the upper half: singles
            w = g_cur_wrestler;
            w->spirit = 100;
            w->flags_lo |= flags_lo::FinisherMode;
            w->flags_lo |= flags_lo::FreshRunIn;
            w->flags_lo |= flags_lo::CpuControlled;
        }
        weapon_pick_type(g_cur_wrestler, 6);
        w = g_cur_wrestler;
        if (w->roster_id == 1) {
            wrestler_set_anim(w, 4317, 0);
            g_cur_wrestler->state_step = 8;
        } else {
            wrestler_set_anim(w, anim_pick(w, 10, 0), 0);
            f32 speed = walk_speed(g_cur_wrestler, nullptr, 2);
            // 0x800E58C8: f64 1.25
            speed = (f32)((f64)speed * 1.25);
            w = g_cur_wrestler;
            vec_from_angle(w->facing, speed, &w->step_vec);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        }
        g_cur_wrestler->count_timer = 0;  // used as a frame counter here
        return;
    }
    case 6:
    case 8: {
        w = g_cur_wrestler;
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer == 5)
            wrestler_bbox(w);
        if (w->state_step == 6) {
            w = g_cur_wrestler;
            wrestler_translate(w, &w->step_vec);
            if (!(g_match_rules & match_rules::OverTheTop) &&  // lhu of the upper half
                (s8)wrestler_slide(g_cur_wrestler, 4.0f) != -1) {
                w = g_cur_wrestler;
                wrestler_set_anim(w, anim_pick(w, 11, 0), 3);
                break;
            }
            if (keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE) == 0)
                return;
            w = g_cur_wrestler;
            w->flags_lo = (w->flags_lo & ~flags_lo::OnFloor) | (flags_lo::InRing | flags_lo::OnApron);
            wrestler_set_anim(w, 3709, 3);
            break;
        }
        // Step 8: drops 10 a frame (+0x50, f64 arithmetic: 0x800E58D0 10.0, 0x800E58D8 90.0).
        w = g_cur_wrestler;
        f32 y = (f32)((f64)w->pos.y - 10.0);
        w->pos.y = y;
        if (!((f64)y < 90.0))
            return;
        w->pos.y = 90.0f;
        wrestler_set_anim(w, 4318, 0);
        break;
    }
    case 7:
    case 9:
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        mem_w16(A_RUNIN_FLAGS, (u16)(mem_u16(A_RUNIN_FLAGS) & ~mem_u16(0x800E3AB4u + 2u * (u32)(s32)(s8)g_cur_slot)));
        anim_end_apply(w);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x2B: settle
        return;
    default:
        return;
    }
    g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
}

// N64 0x800C129C: body of the rope state World Tour calls state_55_ropes_b (Revenge 0x61): bouncing off / leaning
// on the ropes. Step 0 picks an animation, step 1 slides the pair into place, step 2 plays the rebound, step 3
// recovers.
// - Step 0 with flags_lo 0x80: flags_lo 0x80 -> 0x40, anim by the attribute record's flag pair at +0x38 (lo word
//   0x4000: 4228; none of 0x1E000 or effective health < 128: 4226; else 4227 / 4229 / 4230 by 0x2000 / 0x8000 /
//   0x10000, the last set winning), mode 2, step 3.
// - Step 0 otherwise: flags_lo 0x100 -> 0x80, weapon_release unless illegal_check, anim base 1 (the bits of
//   0x800F9B0C), pair_scripted_place, then on into step 1.
// - Step 1: flags_hi |= 0x10; when pair_slide_step is done: flags_hi 0x10000 and illegal_check: anim 4132, step 3;
//   else anim 3866 and the next step.
// - Step 2: ropes_step_through 6.0; at the animation's end, anim_id + 1 (or, holding 0x8 and illegal_check,
//   flags_lo 0x80 -> 0x40 and anim_id + 14 / + 2 by the attribute lo bit 0x4000), and the next step.
// - Step 3: ropes_step_through 6.0, then wrestler_to_recover.
void state_61_climb_onto_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        if ((w->flags_hi & 0) || (w->flags_lo & flags_lo::OnApron)) {
            u32 attrs = w->attrs;  // N64 address of the wrestler's attribute record
            w->flags_lo = (w->flags_lo & ~flags_lo::OnApron) | flags_lo::InRing;
            s16 anim;
            if ((mem_u32(attrs + 0x38) & 0) || (mem_u32(attrs + 0x3C) & 0x4000)) {
                anim = 4228;
            } else if (!(mem_u32(attrs + 0x38) & 0) && !(mem_u32(attrs + 0x3C) & 0x1E000)) {
                anim = 4226;
            } else if (wrestler_health_eff(w) < 128) {
                anim = 4226;
            } else {
                // ? s0 is not set before these tests; one of the three bits is always set here (0x1E000 without
                // 0x4000), unless the record changed during wrestler_health_eff. The decomp starts at 0.
                anim = 0;
                attrs = g_cur_wrestler->attrs;
                if ((mem_u32(attrs + 0x38) & 0) || (mem_u32(attrs + 0x3C) & 0x2000))
                    anim = 4227;
                attrs = g_cur_wrestler->attrs;
                if ((mem_u32(attrs + 0x38) & 0) || (mem_u32(attrs + 0x3C) & 0x8000))
                    anim = 4229;
                attrs = g_cur_wrestler->attrs;
                if ((mem_u32(attrs + 0x38) & 0) || (mem_u32(attrs + 0x3C) & 0x10000))
                    anim = 4230;
            }
            wrestler_set_anim(g_cur_wrestler, anim, 2);
            g_cur_wrestler->state_step = 3;
            return;
        }
        w->flags_lo = (w->flags_lo & ~flags_lo::OnFloor) | flags_lo::OnApron;
        if (!illegal_check(w))
            weapon_release(g_cur_wrestler);
        // The word at 0x800F9B0C (an f32) is loaded with lw and passed in a2, as in rv_down.cpp.
        wrestler_set_anim(g_cur_wrestler, anim_pick(g_cur_wrestler, 1, (s32)mem_u32(A_OPP_DISTANCE)), 0);
        pair_scripted_place(g_cur_wrestler, nullptr);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
    }
        // fall through
    case 1:
        w = g_cur_wrestler;
        w->flags_hi |= flags_hi::Busy;
        if (!(u8)pair_slide_step(w, nullptr))
            return;
        w = g_cur_wrestler;
        if (((w->flags_hi & flags_hi::HoldingWeapon) || (w->flags_lo & 0)) && illegal_check(w)) {
            wrestler_set_anim(g_cur_wrestler, 4132, 2);
            g_cur_wrestler->state_step = 3;
            return;
        }
        wrestler_set_anim(g_cur_wrestler, 3866, 2);
        break;
    case 2: {
        ropes_step_through(w, 6.0f);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        s16 anim_step = 1;
        if (g_cur_buttons & btn::CUp) {
            if (illegal_check(w)) {
                w = g_cur_wrestler;
                u32 attrs = w->attrs;
                w->flags_lo = (w->flags_lo & ~flags_lo::OnApron) | flags_lo::InRing;
                anim_step = 14;
                if (!(mem_u32(attrs + 0x38) & 0) && !(mem_u32(attrs + 0x3C) & 0x4000))
                    anim_step = 2;
            }
            w = g_cur_wrestler;
        }
        wrestler_set_anim(w, (s16)(u16)((u16)w->anim_id + anim_step), 0);  // lhu anim_id + s0, sign-extended
        break;
    }
    case 3:
        ropes_step_through(w, 6.0f);
        wrestler_to_recover(g_cur_wrestler);
        return;
    default:
        return;
    }
    g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
}

// N64 0x800C16BC: body of state 0x62 (over the ropes): flags_hi |= 0x10 each frame.
// - Step 0: faces dir to the dir8 behind the wrestler's position angle (angle_dir8_back of vec_xz_angle(x, z)),
//   clears its weapon flags and moves on.
// - Step 1: turns toward the angle at 0x800F9B14 (341 a frame, flags 0x1'00000000 on arrival) and walks the
//   dir8's d-pad (0x800E3CF0); when walk_step reports done, dir = the ring zone of point_120 and state 0x61.
void state_70_walk_to_climb_body() {
    Wrestler *w = g_cur_wrestler;
    w->flags_hi |= flags_hi::Busy;
    switch (w->state_step) {
    case 0:
        w->dir = angle_dir8_back(vec_xz_angle(w->pos.x, w->pos.z));
        weapon_release(g_cur_wrestler);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 1: {
        // 0x800F9B14: s32, the facing toward the opponent (No Mercy's ctx->facing_to_opponent).
        wrestler_turn_toward(w, mem_s32(A_FACING_TO_OPPONENT), 341, 0x100000000ull);
        w = g_cur_wrestler;
        // 0x800E3CF0: u16 d-pad per dir8. The fifth argument is the word at 0x800F9B0C (an f32), copied with
        // lwc1 / swc1 to the stack.
        u32 done = walk_step(w, g_cur_opponent, mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)w->dir), 0,
                             (s32)mem_u32(A_OPP_DISTANCE));
        if (!(u16)done)
            return;
        w = g_cur_wrestler;
        w->dir = (s16)ring_zone_of(&w->point_120);
        wrestler_set_state_now(w, state::ClimbOnto);  // 0x61
        return;
    }
    default:
        return;
    }
}

// N64 0x800C17D8: body of state 0x82 (leaving after a fall): flags_hi |= 0x10 each frame.
// - Step 0: sets dir to the ring zone of point_120.
// - Step 1: turns toward that side's angle (0x800E3C90, 341 a frame) and walks its d-pad (0x800E3CD0); when
//   walk_step reports done, state 0x60.
void state_82_leave_after_fall_body() {
    Wrestler *w = g_cur_wrestler;
    w->flags_hi |= flags_hi::Busy;
    switch (w->state_step) {
    case 0: {
        s32 zone = ring_zone_of(&w->point_120);
        w = g_cur_wrestler;
        w->dir = (s16)zone;
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 1: {
        // 0x800E3C90: s32 angle per side.
        wrestler_turn_toward(w, mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir), 341, 0);
        w = g_cur_wrestler;
        // 0x800E3CD0: u16 d-pad per ring zone (toward that side).
        u32 done = walk_step(w, g_cur_opponent, mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)w->dir), 0,
                             (s32)mem_u32(A_OPP_DISTANCE));
        if (!(u16)done)
            return;
        wrestler_set_state_now(g_cur_wrestler, state::DropDown);  // 0x60
        return;
    }
    default:
        return;
    }
}

// N64 0x800C18D4: body of state 0x90 (an illegal man leaving).
// - Step 0: sets dir to the ring zone of point_120, turned for slot 2 (zone 0 -> 3, 1 -> 2) and the other slots
//   (zone 2 -> 1, 3 -> 0).
// - Step 1: turns toward that side's angle (0x800E3C90, 341 a frame) and walks its d-pad (0x800E3CD0); when
//   walk_step's result has a bit of that d-pad, state 0x60.
void state_90_illegal_man_leave_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s32 zone = ring_zone_of(&w->point_120);
        if ((s8)g_cur_slot == 2) {
            if ((s16)zone == 0)
                zone = 3;
            else if ((s16)zone == 1)
                zone = 2;
        } else {
            if ((s16)zone == 2)
                zone = 1;
            else if ((s16)zone == 3)
                zone = 0;
        }
        w = g_cur_wrestler;
        w->dir = (s16)zone;
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 1: {
        // 0x800E3C90: s32 angle per side.
        wrestler_turn_toward(w, mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir), 341, 0);
        w = g_cur_wrestler;
        // 0x800E3CD0: u16 d-pad per ring zone (toward that side).
        u32 walked = walk_step(w, g_cur_opponent, mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)w->dir), 0,
                               (s32)mem_u32(A_OPP_DISTANCE));
        w = g_cur_wrestler;
        if (!(mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)w->dir) & walked))
            return;
        wrestler_set_state_now(w, state::DropDown);  // 0x60
        return;
    }
    default:
        return;
    }
}

// N64 0x800C2368: body of state 0x86 (an intro pose / climbing pose): step 0 picks the pose, step 1 turns into it,
// step 2 plays it out and settles.
// - Step 0, flags_lo 0x40: flags86 0x8000: pair_scripted_place, flags_lo 0x40 -> 0x80, anim 3710; else turn_step
//   = angle_diff(turn_step, facing) / 6, count_timer 0, flags_lo 0x40 -> 0x180, anim 3708.
// - Step 0 otherwise: flags86 0x8000: pair_scripted_place, flags_lo 0x100 -> 0x80, anim 3713; else as above with
//   flags_lo 0x100 -> 0xC0 and anim 3709. All with mode 3, then on into step 1.
// - Step 1: flags_hi |= 0x10; flags86 0x8000: the next step when pair_slide_step is done; else facing +=
//   turn_step for six frames (count_timer), then the next step.
// - Step 2: ropes_step_through 2.0; at the animation's end anim_end_apply and settle (0x2B).
void state_86_run_off_or_onto_edge_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s32 anim;
        if ((w->flags_hi & 0) || (w->flags_lo & flags_lo::InRing)) {
            if (w->flags86 & flags86::RunToApron) {
                pair_scripted_place(w, nullptr);
                w = g_cur_wrestler;
                anim = 3710;
                w->flags_lo = (w->flags_lo & ~flags_lo::InRing) | flags_lo::OnApron;
            } else {
                s32 diff = angle_diff(w->turn_step, w->facing);
                w = g_cur_wrestler;
                anim = 3708;
                w->count_timer = 0;  // used as a frame counter here
                w->flags_lo = (w->flags_lo & ~flags_lo::InRing) | (flags_lo::OnApron | flags_lo::OnFloor);
                w->turn_step = diff / 6;  // mult by 0x2AAAAAAB: signed division, truncated
            }
        } else {
            if (w->flags86 & flags86::RunToApron) {
                pair_scripted_place(w, nullptr);
                w = g_cur_wrestler;
                anim = 3713;
                w->flags_lo = (w->flags_lo & ~flags_lo::OnFloor) | flags_lo::OnApron;
            } else {
                s32 diff = angle_diff(w->turn_step, w->facing);
                w = g_cur_wrestler;
                anim = 3709;
                w->count_timer = 0;  // used as a frame counter here
                w->flags_lo = (w->flags_lo & ~flags_lo::OnFloor) | (flags_lo::InRing | flags_lo::OnApron);
                w->turn_step = diff / 6;  // mult by 0x2AAAAAAB: signed division, truncated
            }
        }
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
    }
        // fall through
    case 1:
        w = g_cur_wrestler;
        w->flags_hi |= flags_hi::Busy;
        if (w->flags86 & flags86::RunToApron) {
            if (!(u8)pair_slide_step(w, nullptr))
                return;
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
            return;
        }
        {
            s32 facing = angle_add(w->facing, w->turn_step);
            w = g_cur_wrestler;
            w->facing = facing;
            w->count_timer = (u16)(w->count_timer + 1);
            if ((s16)w->count_timer < 6)
                return;
            w->state_step = (s16)(w->state_step + 1);
        }
        return;
    case 2:
        ropes_step_through(w, 2.0f);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x2B: settle
        return;
    default:
        return;
    }
}

// N64 0x800C2634: whether the d-pad `dpad` points at ropes the wrestler can use.
// - The side (0..3) comes as in dpad_to_side_any: a diagonal 0x900 / 0x500 / 0x600 / 0xA00, moved on to the next
//   side when |angle_diff(that side's angle, facing)| is 513..1535; a straight 0x800 / 0x100 / 0x400 / 0x200.
// - With hit_flags bit 0x1000 the side must be within 226 of the facing, without it at least 1821 from it.
// - On success dir = the side and it returns 1; else 0 (dir untouched).
u8 knockdown_dir_from_zone(Wrestler *w, u16 dpad) {
    // ? s1 is not set before use: when dpad matches none of the listed values the original uses the caller's s1
    // (only cleared on 0x900 / 0x800). The decomp starts at 0. Reachable: keep_in_bounds can tag the side bits
    // with 0x2000 (0x800D31FC), and run_step passes those bits on (its caller s1 is the wrestler pointer, so the
    // original would index 0x800E3C90 and store dir from the pointer's low half). Not reproduced.
    s32 side = 0;
    if ((s16)dpad_diagonal_quadrant(dpad) != -1) {
        if (dpad == (btn::DUp | btn::DRight))
            side = 0;
        if (dpad == (btn::DDown | btn::DRight))
            side = 1;
        if (dpad == (btn::DDown | btn::DLeft))
            side = 2;
        if (dpad == (btn::DUp | btn::DLeft))
            side = 3;
        // 0x800E3C90: s32 angle per side.
        s32 gap = abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + (u32)((s32)(s16)side * 4)), w->facing));
        if ((u32)(gap - 513) < 1023u)
            side = (side + 1) & 3;
    } else {
        if (dpad == btn::DUp)
            side = 0;
        if (dpad == btn::DRight)
            side = 1;
        if (dpad == btn::DDown)
            side = 2;
        if (dpad == btn::DLeft)
            side = 3;
    }
    s32 gap = abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + (u32)((s32)(s16)side * 4)), w->facing));
    u32 need_near_facing = (w->hit_flags >> 12) & 1;
    if (need_near_facing & (u32)(gap < 227)) {
        w->dir = (s16)side;
        return 1;
    }
    if ((need_near_facing ^ 1) & (u32)!(gap < 1821)) {
        w->dir = (s16)side;
        return 1;
    }
    return 0;
}

// N64 0x800C2830: 1 when the wrestler has flags_lo 0x3 (a run-in or ringside ally), else 1 only when the match
// rules' upper half has neither 0x400 nor 0x4.
u8 may_leave_ring(Wrestler *w) {
    if ((w->flags_hi & 0) || (w->flags_lo & flags_lo::Spare))
        return 1;
    return (u8)((g_match_rules & (match_rules::InRingOnly | match_rules::OverTheTop)) == 0);  // lhu of the upper half of g_match_rules
}

// N64 0x800C2B20: resets the slot's eight 8-byte damage popup records (64 bytes per slot from 0x800FABE8):
// f32 150.0 at +0, s16 15 at +4, s16 0 at +6.
void ai_strike_reach_reset(s8 slot) {
    u32 slot_offset = (u32)((s32)slot << 6);
    for (s16 i = 0; i < 8; i++) {
        u32 rec = A_AI_MOVE_REACH + slot_offset + (u32)((s32)i * 8);
        mem_wf32(rec, 150.0f);
        mem_w16(rec + 4, 15);
        mem_w16(rec + 6, 0);
    }
}

// N64 0x800C357C: fills out[0..3] with the slots a strike of `kind` can target (-1 for none): each other slot
// with a wrestler (+0x02 != -1) that is in the kind's state, or whose flags_hi has none of the kind's exclude
// bits, flags_lo none of its exclude bits, and the flags have one of its require bits; kind 0 skips the partner.
// Then the opponent, when listed, is swapped to out[0].
// - Kind 0 by flags78: 0x4: exclude hi 0x6030 / lo 0x80, require lo 0x100000; 0x10: exclude 0x30 / 0x180,
//   require any lo; else exclude 0x30 / (flags_lo 0x40 ? 0x100 : 0), require any lo, or state 70.
// - Kinds 5, 8, 9, 12 by anim_frame against the bytes +0x370 / +0x371: inside [+0x370, +0x371) as kind 1;
//   at +0x371 as kind 2; otherwise none (returns with out all -1).
// - Kind 20: exclude hi 0x04000050, require hi 0x6000.
void hit_candidates(Wrestler *w, s16 kind, s8 *out) {
    for (s8 i = 0; i < 4; i++)
        out[i] = -1;
    u32 excl_hi, excl_lo, need_hi, need_lo;
    s16 want_state;
    switch (kind) {
    case 0:
        if (w->flags78 & flags78::Grab) {
            excl_hi = 0x6030;
            excl_lo = flags_lo::OnApron;
            need_hi = 0;
            need_lo = flags_lo::Running;
            want_state = -1;
        } else if (w->flags78 & flags78::FromApron) {
            excl_hi = 0x30;
            excl_lo = flags_lo::OnApron | flags_lo::OnFloor;
            need_hi = 0;
            need_lo = 0xFFFFFFFFu;
            want_state = -1;
        } else {
            excl_hi = 0x30;
            if ((w->flags_hi & 0) || (w->flags_lo & flags_lo::InRing))
                excl_lo = flags_lo::OnFloor;
            else
                excl_lo = 0;
            need_hi = 0;
            need_lo = 0xFFFFFFFFu;
            want_state = state::LockupDefender;
        }
        break;
    case 1:
    case 3:
    case 10:
    case 13:
    case 21:
        excl_hi = flags_hi::Busy | flags_hi::Aerial;
        excl_lo = flags_lo::Down;
        need_hi = 0;
        need_lo = 0xFFFFFFFFu;
        want_state = -1;
        break;
    case 2:
    case 4:
    case 6:
    case 7:
    case 11:
    case 14:
        excl_hi = flags_hi::Busy | flags_hi::Aerial;
        excl_lo = 0;
        need_hi = 0;
        need_lo = flags_lo::Down;
        want_state = -1;
        break;
    case 5:
    case 8:
    case 9:
    case 12: {
        s16 frame = w->anim_frame;
        // +0x370 / +0x371: u8 bytes inside anim_player (the strike's active frame window?).
        if (!(frame < (s32)w->anim_player[8]) && frame < (s32)w->anim_player[9]) {
            excl_hi = flags_hi::Busy | flags_hi::Aerial;
            excl_lo = flags_lo::Down;
            need_hi = 0;
            need_lo = 0xFFFFFFFFu;
            want_state = -1;
        } else {
            if (frame != (s32)w->anim_player[9])
                return;
            excl_hi = flags_hi::Busy | flags_hi::Aerial;
            excl_lo = 0;
            need_hi = 0;
            need_lo = flags_lo::Down;
            want_state = -1;
        }
        break;
    }
    case 15:
    case 16:
        excl_hi = flags_hi::Busy | flags_hi::Aerial;
        excl_lo = 0;
        need_hi = 0;
        need_lo = 0xFFFFFFFFu;
        want_state = state::CarryDefender;
        break;
    case 17:
        excl_hi = flags_hi::Busy | flags_hi::Aerial;
        excl_lo = flags_lo::Down | flags_lo::OnApron | flags_lo::OnFloor;
        need_hi = 0;
        need_lo = 0xFFFFFFFFu;
        want_state = -1;
        break;
    case 18:
        excl_hi = flags_hi::Busy | flags_hi::Aerial;
        excl_lo = flags_lo::InRing | flags_lo::OnFloor;
        need_hi = 0;
        need_lo = 0xFFFFFFFFu;
        want_state = -1;
        break;
    case 19:
        excl_hi = flags_hi::Busy | flags_hi::Aerial;
        excl_lo = flags_lo::Down | flags_lo::InRing | flags_lo::OnApron;
        need_hi = 0;
        need_lo = 0xFFFFFFFFu;
        want_state = -1;
        break;
    case 20:
        excl_hi = flags_hi::RearLift | flags_hi::Aerial | flags_hi::Busy;
        excl_lo = 0;
        need_hi = flags_hi::InHold;
        need_lo = 0;
        want_state = -1;
        break;
    default:
        // ? kind outside 0..21: the original goes on with the mask registers (t0-t3) and the state (v1) unset.
        RV_UNDECOMPILED("hit_candidates: kind outside 0..21 leaves the masks unset");
    }
    s8 n = 0;
    for (s8 j = 0; j < 4; j++) {
        if (j == (s8)w->slot)
            continue;
        Wrestler *other = &g_wrestlers[j];
        if (other->roster_id == -1)  // no wrestler in this slot (the roster word)
            continue;
        if (other->state != want_state) {
            u32 other_hi = other->flags_hi;
            u32 other_lo = other->flags_lo;
            if (other_hi & excl_hi)
                continue;
            if (other_lo & excl_lo)
                continue;
            if (!(other_hi & need_hi) && !(other_lo & need_lo))
                continue;
        }
        if (kind == 0 && j == w->partner)
            continue;
        out[n] = j;
        n++;
    }
    if (out[0] == -1)
        return;
    // The opponent to the front. At most three slots are listed (never w's own), so out[3] stops the scan.
    s8 i = 0;
    while (true) {
        s8 *entry = &out[i];
        if (*entry == w->opponent) {
            if (i != 0) {
                s8 first = out[0];
                out[0] = *entry;
                *entry = first;
            }
            return;
        }
        i++;
        if (out[i] == -1)
            return;
    }
}

// N64 0x800C38FC: a running wrestler's collision with the others: every other filled slot that is standing in the
// ring (flags_lo 0x80) and has none of the `skip_mask` bits (high word against flags_hi, low word against flags_lo)
// and whose point is within 66 of `w`'s is put into state 98 (0x62) with `hit_bits | 0x80000000` as its hit flags
// and `w` as its pair_other.
void wrestlers_knock_off_apron(Wrestler *w, u64 skip_mask, u32 hit_bits) {
    u32 skip_hi = (u32)(skip_mask >> 32);  // a2
    u32 skip_lo = (u32)skip_mask;          // a3
    u32 new_hit_flags = hit_bits | hit_flags::NoDamage;  // the fifth argument (sp+16 of the caller)
    for (s16 i = 0; i < 4; i = (s16)(i + 1)) {
        if (i == (s8)w->slot)
            continue;
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // no wrestler in this slot (the roster word)
            continue;
        // The original also tests flags_hi & 0 (never set).
        if (!(other->flags_lo & flags_lo::OnApron))
            continue;
        if ((other->flags_hi & skip_hi) || (other->flags_lo & skip_lo))
            continue;
        if (point_in_reach(&w->point_120, &other->point_120, 66.0f, nullptr)) {
            wrestler_set_state_free(other, state::KnockedOverTopRope);  // 0x62
            other->hit_flags = new_hit_flags;
            other->pair_other = (s8)w->slot;  // lbu / sb
        }
    }
}

// N64 0x800C41F0: a strike caught by `o` (the striker) turns into a counter by `w`, from the caught-strike record
// (+0x3A, counter_bits). Returns 1 when a counter started, 0 when not. Sound 300 on every counter.
// - `w`'s partner slot (+0x355) is `o`'s: no counter.
// - With flags_lo 0x8000000 (set by wrestler_from_behind_flags: `o` is more than 1024 off `w`'s facing): not in state 64;
//   `o` in state 7, 28, 31, or 30 without flags_lo 0x9: sound 300 and state 92 (0x5C) for `w`.
// - Otherwise counter_bits is cleared; `o` in state 7, 8, 28, 31, 34, 35, or 30 without flags_lo 0x9: bit 0x1
//   when `o` is not in flags_lo 0x9 and its move is 149 / 150; one bit by `o`'s move (5 -> 0x80, 6 -> 0x100,
//   20 -> 0x200, 21 -> 0x400, 23 -> 0x800, 24 -> 0x1000, 41 -> 0x2000, 42 -> 0x4000, 157 -> 0x2, 159 -> 0x4,
//   161 -> 0x8, 163 -> 0x10, 165 -> 0x20, 182 -> 0x40); sound 300; then the pair states: any of 0x7E00 ->
//   90 / 91, 0x40 -> 121 / 122 (and flags78 = 0x02010000), 0x1 -> 93 / 94, else 88 / 89.
s32 strike_counter_check(Wrestler *w, Wrestler *o) {
    if (w->partner == (s8)o->slot)
        return 0;
    // The original also tests flags_hi & 0 (never set).
    if (w->flags_lo & flags_lo::FromBehind) {
        if (w->state == state::Blocking)  // 0x40
            return 0;
        switch (o->state) {
        case state::RunningShoulderBlock:
        case state::ApronStrikeDownToFloor:
        case state::StrongStrike:
            break;
        case state::Strike:
            if (o->flags_lo & flags_lo::Noncombatant)  // the original also tests flags_hi & 0
                return 0;
            break;
        default:
            return 0;
        }
        host_sfx_slot((s8)w->slot, 300);
        wrestler_set_state_now(w, state::DiveDodge);  // 0x5C
        return 1;
    }
    w->counter_bits = 0;
    switch (o->state) {
    case state::Strike:
        if (o->flags_lo & flags_lo::Noncombatant)  // the original also tests flags_hi & 0
            return 0;
        break;
    case state::RunningShoulderBlock:
    case state::RunningWeaponStrike:
    case state::ApronStrikeDownToFloor:
    case state::StrongStrike:
    case state::WeaponSwingLight:
    case state::WeaponSwingHard:
        break;
    default:
        return 0;
    }
    // lhu move_num, - 149, unsigned < 2: the move is 149 or 150.
    if (!(o->flags_lo & flags_lo::Noncombatant) && (u32)((u16)o->move_num) - 149u < 2u)
        w->counter_bits |= counter_bits::Kick;
    u16 move_bit;
    switch (o->move_num) {
    case 5: move_bit = counter_bits::StrongStrike5; break;
    case 6: move_bit = counter_bits::StrongStrike6; break;
    case 20: move_bit = counter_bits::WeaponSwing20; break;
    case 21: move_bit = counter_bits::WeaponSwing21; break;
    case 23: move_bit = counter_bits::WeaponSwing23; break;
    case 24: move_bit = counter_bits::WeaponSwing24; break;
    case 41: move_bit = counter_bits::WeaponStrike41; break;
    case 42: move_bit = counter_bits::WeaponStrike42; break;
    case 157: move_bit = counter_bits::StrongStrike157; break;
    case 159: move_bit = counter_bits::StrongStrike159; break;
    case 161: move_bit = counter_bits::RunningStrike161; break;
    case 163: move_bit = counter_bits::RunningStrike163; break;
    case 165: move_bit = counter_bits::RunningStrike165; break;
    case 182: move_bit = counter_bits::ApronStrike182; break;
    default: move_bit = 0; break;
    }
    w->counter_bits |= move_bit;
    host_sfx_slot((s8)w->slot, 300);
    u16 counters = w->counter_bits;
    if (counters & counter_bits::WeaponSwing) {
        wrestler_pair_set_state_move(w, state::WeaponTakeAwayAttacker, o, state::WeaponTakeAwayDefender);  // 0x5A / 0x5B
    } else if (counters & counter_bits::ApronStrike182) {
        wrestler_pair_set_state_move(w, state::GrappleFromFloorAttacker, o, state::GrappleFromFloorDefender);  // 0x79 / 0x7A
        w->flags78 = flags78::CounterGrab | flags78::FloorToApron;
    } else if (counters & counter_bits::Kick) {
        wrestler_pair_set_state_move(w, state::CaughtLegHolder, o, state::CaughtLegHeld);  // 0x5D / 0x5E
    } else {
        wrestler_pair_set_state_move(w, state::StrikeCounterAttacker, o, state::StrikeCounterDefender);  // 0x58 / 0x59
    }
    return 1;
}

// N64 0x800C4548: sets `w`'s side flags toward `o` (it does not turn): flags_lo 0x8000000 while the angle from
// `w`'s facing to the line toward `o` is 1024 or more, flags_hi 0x80 while that angle
// is negative. Both are cleared first.
void wrestler_from_behind_flags(Wrestler *w, Wrestler *o) {
    w->flags_hi &= ~flags_hi::CounterClockwise;
    w->flags_lo &= ~flags_lo::FromBehind;
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;  // sp+28: the angle from `w` to `o`
    } toward;       // sp+16: vec_xz_dist_angle's out record
    vec_xz_dist_angle(&w->point_120, &o->point_120, &toward);
    if (!(abs_i(angle_diff(w->facing, toward.angle)) < 1024))
        w->flags_lo |= flags_lo::FromBehind;  // the original also ORs 0 into flags_hi
    if (angle_diff(w->facing, toward.angle) < 0)
        w->flags_hi |= flags_hi::CounterClockwise;  // the original also ORs 0 into flags_lo
}

// N64 0x800C4C60: body of state 7 (running attack): picks the move, plays it, tests the hit and keeps the runner
// in bounds.
// - Step 0: the move: 165 when the opponent is in flags_lo 0x100000 with both bits 0x28 of flags86 (read as the
//   word at +0x28, mask 0x280000) or in state 20; else 161 with flags86 0x4, 163 without. Then step 2 and
//   flags_lo 0x10000000.
// - Step 1: the move from move_params byte 0x17 (+0x3A3), facing from 0x800F9B14; on to step 2.
// - Step 2: the move's animation (mode 1), move_stat_count; when no slot has flags_hi 0x100, flags_hi 0x100 for a
//   runner sharing a place with the opponent (flags_lo 0x40 with the opponent's 0xC0, or both 0x100, and both
//   0x200) within 200 and less than 114 off its facing. On to step 3.
// - Step 3: the slot's frame bit cleared, ai_learn_strike_reach, strike_hit_test(1): a hit goes to step 4 and
//   strike_land with 16 (move 165) or 8.
// - Steps 3 and 4: slide 2.0, the bounds by state, wrestler_to_recover.
void state_07_running_shoulder_block_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        Wrestler *o = g_cur_opponent;
        s32 move_id;
        // The original also tests flags_hi & 0 (never set).
        u32 flags86_word = (u32)o->flags86 << 16 | wf<u16>(o, 0x2A);  // lw +0x28: flags86 and the halfword after it
        if ((o->flags_lo & flags_lo::Running) && (flags86_word & 0x280000) == 0x280000) {
            move_id = 165;
        } else if (o->state == state::SlumpedInCorner) {
            move_id = 165;
        } else {
            move_id = (w->flags86 & flags86::AtOpponent) ? 161 : 163;
        }
        wrestler_start_move(w, (s8)g_cur_slot, (s16)move_id);
        w->state_step = 2;
        w->flags_lo |= flags_lo::RunAgain;
        return;
    }
    case 1:
        wrestler_start_move(w, (s8)g_cur_slot, (s16)w->move_params[0x17]);  // +0x3A3, lbu
        // 0x800F9B14: s32, the facing toward the opponent (No Mercy's ctx->facing_to_opponent).
        w->facing = mem_s32(A_FACING_TO_OPPONENT);
        w->state_step++;
        [[fallthrough]];
    case 2: {
        wrestler_set_anim(w, anim_style(w, 0), 1);
        move_stat_count(w, 0);
        s16 i;
        for (i = 0; i < 4; i = (s16)(i + 1)) {
            Wrestler *other = &g_wrestlers[i];
            if (other->roster_id == -1)  // no wrestler in this slot
                continue;
            if (other->flags_hi & flags_hi::RunStrikeCamera)  // the original also tests flags_lo & 0
                break;
        }
        if (i == 4) {
            Wrestler *o = g_cur_opponent;
            bool same_place = false;
            // The original also tests flags_hi & 0 in each of these (never set).
            if ((w->flags_lo & flags_lo::InRing) && (o->flags_lo & (flags_lo::InRing | flags_lo::OnApron)))
                same_place = true;
            else if ((w->flags_lo & flags_lo::OnFloor) && (o->flags_lo & flags_lo::OnFloor))
                same_place = true;
            if (same_place && ((w->flags_lo & o->flags_lo) & flags_lo::Legal)) {
                struct {
                    Vec3 offset;
                    s32 angle;  // sp+28: the angle from the runner to the opponent
                } toward;       // sp+16
                if (point_in_reach(&w->point_120, &o->point_120, 200.0f, &toward)) {
                    if (abs_i(angle_diff(w->facing, toward.angle)) < 114)
                        w->flags_hi |= flags_hi::RunStrikeCamera;  // the original also ORs 0 into flags_lo
                }
            }
        }
        w->state_step++;
    }
        [[fallthrough]];
    case 3: {
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit.
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)(s8)g_cur_slot));
        ai_learn_strike_reach(w);
        s8 target = (s8)strike_hit_test(w, 1);
        if (target != -1) {
            w->state_step++;
            u32 hit_bits = (w->move_num == 165) ? hit_flags::RunningAtWhippedOrSlumped : hit_flags::ShoulderBlock;
            if ((u32)target >= 4) RV_UNDECOMPILED("strike target slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[target], hit_bits);
        }
    }
        [[fallthrough]];
    case 4:
        wrestler_slide(w, 2.0f);
        if (w->flags_lo & flags_lo::OnFloor) {  // on the floor (the original also tests flags_hi & 0)
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                // anim_player[9] (+0x371, lbu): the end of the active window.
                if ((s32)w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight: case state::WeaponSwingHard:
            case state::StrikeAtOpponentSlumpedInCorner:
                keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if ((s32)w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        wrestler_to_recover(w);
        return;
    default:
        return;
    }
}

// N64 0x800C5190: body of state 27 (0x1B, apron strike), with cases for states 28 and 29 too: the move by state, its
// animation, the hit test and the bounds.
// - Step 0: move 181 (state 27), 182 (28), 184 / 183 (29, with / without flags_hi 0x80); animation mode 2,
//   move_stat_count, step 1.
// - Step 1: the slot's frame bit cleared; strike_hit_test with 17 / 19 / 18 (states 27 / 28 / 29); a hit goes to
//   step 2 and strike_land with 32 / 64 / 128.
// - Steps 1 and 2: slide 2.0, bounds (2.0, joints 14), wrestler_to_recover.
void state_1B_apron_strike_into_ring_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s16 move;
        switch (w->state) {
        case state::ApronStrikeIntoRing: move = 181; break;
        case state::ApronStrikeDownToFloor: move = 182; break;
        case state::ApronStrikeAlongApron:
            // The original also tests flags_lo & 0 (never set).
            move = (w->flags_hi & flags_hi::CounterClockwise) ? 184 : 183;
            break;
        default:
            // ? The original passes whatever a2 holds on entry (its caller's value) for any other state.
            RV_UNDECOMPILED("apron strike move for a state other than 27-29 (a2 not set)");
        }
        wrestler_start_move(w, (s8)g_cur_slot, move);
        wrestler_set_anim(w, anim_style(w, 0), 2);
        move_stat_count(w, 0);
        w->state_step++;
    }
        [[fallthrough]];
    case 1: {
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit.
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)(s8)g_cur_slot));
        s16 kind;
        switch (w->state) {
        case state::ApronStrikeIntoRing: kind = 17; break;
        case state::ApronStrikeDownToFloor: kind = 19; break;
        case state::ApronStrikeAlongApron: kind = 18; break;
        default:
            // ? The original passes whatever s0 holds (its caller's value) for any other state.
            RV_UNDECOMPILED("apron strike hit kind for a state other than 27-29 (s0 not set)");
        }
        s8 target = (s8)strike_hit_test(w, kind);
        if (target != -1) {
            w->state_step++;
            u32 hit_bits;
            switch (w->state) {
            case state::ApronStrikeIntoRing: hit_bits = hit_flags::ApronIntoRing; break;
            case state::ApronStrikeDownToFloor: hit_bits = hit_flags::ApronToFloor; break;
            case state::ApronStrikeAlongApron: hit_bits = hit_flags::ApronAlong; break;
            default:
                // ? The original passes whatever s1 holds (its caller's value) for any other state.
                RV_UNDECOMPILED("apron strike hit bits for a state other than 27-29 (s1 not set)");
            }
            if ((u32)target >= 4) RV_UNDECOMPILED("strike target slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[target], hit_bits);
        }
    }
        [[fallthrough]];
    case 2:
        wrestler_slide(w, 2.0f);
        keep_in_bounds_self(w, 2.0f, 0, 14);
        wrestler_to_recover(w);
        return;
    default:
        return;
    }
}

// N64 0x800C5A28: body of state 31 (0x1F, strong strike): the move, its animation, the hit test and the bounds.
// - Step 0: the move: with flags_hi 0x1000000, 6 (a d-pad direction held, 0x800FAF8E & 0xF00) or 5; without,
//   159 or 157 the same way. Then step 2 and flags_lo 0x10000000.
// - Step 1: the move from move_params byte 0x17 (+0x3A3); on to step 2.
// - Step 2: the animation (mode 3), move_stat_count, step 3.
// - Step 3: the slot's frame bit cleared, ai_learn_strike_reach, strike_hit_test(1): a hit goes to step 4 and
//   strike_land with 2.
// - Steps 3 and 4: slide 2.0, the bounds by state, wrestler_to_recover.
void state_1F_strong_strike_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        // 0x800FAF8E: u16 per slot, the d-pad word (No Mercy's 0x80159250); the slot read with lb.
        u16 dpad = (u16)(mem_u16(A_DPAD_WORD + 2 * (s32)(s8)g_cur_slot) & btn::DPad);
        s16 move;
        // The original also tests flags_lo & 0 (never set).
        if (w->flags_hi & flags_hi::StrikeFromA)
            move = dpad ? 6 : 5;
        else
            move = dpad ? 159 : 157;
        wrestler_start_move(w, (s8)g_cur_slot, move);
        w->state_step = 2;
        w->flags_lo |= flags_lo::RunAgain;
        return;
    }
    case 1:
        wrestler_start_move(w, (s8)g_cur_slot, (s16)w->move_params[0x17]);  // +0x3A3, lbu
        w->state_step++;
        [[fallthrough]];
    case 2:
        wrestler_set_anim(w, anim_style(w, 0), 3);
        move_stat_count(w, 0);
        w->state_step++;
        [[fallthrough]];
    case 3: {
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit.
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)(s8)g_cur_slot));
        ai_learn_strike_reach(w);
        s8 target = (s8)strike_hit_test(w, 1);
        if (target != -1) {
            w->state_step++;
            if ((u32)target >= 4) RV_UNDECOMPILED("strike target slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[target], hit_flags::Strong);
        }
    }
        [[fallthrough]];
    case 4:
        wrestler_slide(w, 2.0f);
        if (w->flags_lo & flags_lo::OnFloor) {  // on the floor (the original also tests flags_hi & 0)
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                // anim_player[9] (+0x371, lbu): the end of the active window.
                if ((s32)w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight: case state::WeaponSwingHard:
            case state::StrikeAtOpponentSlumpedInCorner:
                keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if ((s32)w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        wrestler_to_recover(w);
        return;
    default:
        return;
    }
}

// N64 0x800C5D48: body of state 32 (0x20, strike at a runner): the move, its animation, the hit test and the
// bounds.
// - Step 0: move 4 with flags_hi 0x1000000, else 172, for the wrestler's own slot (+0x00); the animation (mode
//   3), move_stat_count, step 1.
// - Step 1: the slot's frame bit cleared, ai_learn_strike_reach, strike_hit_test(1): a hit goes to step 2 and
//   strike_land with 4.
// - Steps 1 and 2: slide 2.0, the bounds by state, wrestler_to_recover.
void state_20_strike_at_runner_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        // The original also tests flags_lo & 0 (never set).
        s16 move = (w->flags_hi & flags_hi::StrikeFromA) ? 4 : 172;
        wrestler_start_move(w, (s8)w->slot, move);  // the slot from the record (lb +0x00), not g_cur_slot
        wrestler_set_anim(w, anim_style(w, 0), 3);
        move_stat_count(w, 0);
        w->state_step++;
    }
        [[fallthrough]];
    case 1: {
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit.
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)(s8)g_cur_slot));
        ai_learn_strike_reach(w);
        s8 target = (s8)strike_hit_test(w, 1);
        if (target != -1) {
            w->state_step++;
            if ((u32)target >= 4) RV_UNDECOMPILED("strike target slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[target], hit_flags::AtRunner);
        }
    }
        [[fallthrough]];
    case 2:
        wrestler_slide(w, 2.0f);
        if (w->flags_lo & flags_lo::OnFloor) {  // on the floor (the original also tests flags_hi & 0)
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                // anim_player[9] (+0x371, lbu): the end of the active window.
                if ((s32)w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight: case state::WeaponSwingHard:
            case state::StrikeAtOpponentSlumpedInCorner:
                keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if ((s32)w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        wrestler_to_recover(w);
        return;
    default:
        return;
    }
}

// N64 0x800C5FBC: the CPU learns a strike's reach: on the move's hit frame (anim_player[8], +0x370), the distance
// from the striker's position to its striking point (move_params byte 0x0B, +0x397: the point index; -1 the
// position) plus 15 goes into the slot's reach record for the strike kind, as does the frame; later strikes
// average with what is there, and the record counts them.
// - Kind by move: 5 / 157 -> 0, 6 / 159 -> 1, 161 -> 2, 163 -> 3, 165 -> 4, 175 -> 5, 176 -> 6, 4 / 172 -> 7;
//   any other move: nothing.
// - The records: 0x800FABE8 + slot * 64 + kind * 8: f32 reach, s16 frame (+4), u16 count (+6).
void ai_learn_strike_reach(Wrestler *w) {
    if (w->anim_frame != (s32)w->anim_player[8])  // lbu +0x370
        return;
    u8 slot = w->slot;
    s16 kind;
    switch (w->move_num) {
    case 5: case 157: kind = 0; break;
    case 6: case 159: kind = 1; break;
    case 161: kind = 2; break;
    case 163: kind = 3; break;
    case 165: kind = 4; break;
    case 175: kind = 5; break;
    case 176: kind = 6; break;
    case 4: case 172: kind = 7; break;
    default: return;
    }
    s32 joint = (s32)(s8)w->move_params[0x0B];  // +0x397, lb
    // The wrestler's points from +0x4C, 16 bytes apart (index 0 is +0x5C, -1 the position).
    // A signed offset (lb, sll, addiu, addu): not wf, whose u32 offset would wrap on a 64-bit host.
    f32 distance = vec_xz_dist_angle(&w->pos, (Vec3 *)((u8 *)w + (0x5C + 16 * joint)), nullptr);
    f32 reach = (f32)((f64)distance + 15.0);  // 0x800E60A8
    // 0x800FABE8: per-slot 64-byte records of eight 8-byte strike-reach entries (the CPU's learnt reach).
    u32 rec = A_AI_MOVE_REACH + (u32)((s32)(s8)slot * 64) + (u32)(kind * 8);
    if (mem_s16(rec + 6) == 0) {
        mem_wf32(rec, reach);
        mem_w16(rec + 4, (u16)w->anim_player[8]);
    } else {
        f32 sum = mem_f32(rec) + reach;
        mem_wf32(rec, (f32)((f64)sum * 0.5));  // 0x800E60B0
        s32 frame = (s32)mem_s16(rec + 4) + (s32)w->anim_player[8];
        mem_w16(rec + 4, (u16)(frame / 2));  // srl 31 / addu / sra 1: rounds toward zero
    }
    mem_w16(rec + 6, (u16)(mem_u16(rec + 6) + 1));
}

// N64 0x800C61D8: body of state 33 (0x21, getup attack): move 180, its animation, the hit test and the bounds.
// - Step 0: move 180, the animation (mode 3), move_stat_count, step 1.
// - Step 1: the slot's frame bit cleared, strike_hit_test(1) (no ai_learn_strike_reach): a hit goes to step 2
//   and strike_land with 256.
// - Steps 1 and 2: slide 2.0, the bounds by state, wrestler_to_recover.
void state_21_get_up_attack_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        wrestler_start_move(w, (s8)g_cur_slot, 180);
        wrestler_set_anim(w, anim_style(w, 0), 3);
        move_stat_count(w, 0);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit.
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)(s8)g_cur_slot));
        s8 target = (s8)strike_hit_test(w, 1);
        if (target != -1) {
            w->state_step++;
            if ((u32)target >= 4) RV_UNDECOMPILED("strike target slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[target], hit_flags::GetupAttack);
        }
    }
        [[fallthrough]];
    case 2:
        wrestler_slide(w, 2.0f);
        if (w->flags_lo & flags_lo::OnFloor) {  // on the floor (the original also tests flags_hi & 0)
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            switch (w->state) {
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                // anim_player[9] (+0x371, lbu): the end of the active window.
                if ((s32)w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight: case state::WeaponSwingHard:
            case state::StrikeAtOpponentSlumpedInCorner:
                keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if ((s32)w->anim_player[9] < w->anim_frame)
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        wrestler_to_recover(w);
        return;
    default:
        return;
    }
}

// N64 0x800C6418: body of state 0x24 (ground attack): the strike at a downed opponent, and the AI's
// reach learning for the two ground-strike moves.
// - Step 0, in state 0x24: animation 4113 (flags_hi 0x20000) or 4105, texture stamp 25 / 22,
//   move_stat_count(w, 73), next step.
// - Step 0, other states: sets moves 175 and 176 in turn with their animations so ai_learn_strike_reach
//   sees both, then the move proper (177 in state 0x56, else 176 with the opponent's flags_lo 0x200000,
//   else 175) and its animation, move_stat_count(w, 0), next step.
// - Step 1: clears this slot's frame bit (0x800FABD8), tests the hit (kind 4 in state 0x24, else 2); a hit
//   counts the move, points the target's pair_other / opponent at this slot, puts it in state 0x57 at once,
//   clears hits_taken and goes to step 2 in the same frame.
// - Step 2 (and after step 1): a touched wrestler without flags_lo 0x400000 is slid against (2.0), then
//   the ring bounds by state, then wrestler_to_recover.
void state_24_weapon_ground_attack_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        if (w->state == state::WeaponGroundAttack) {  // 0x24 ground_attack
            s32 anim;
            s32 stamp;
            // The flag pair is tested as one 64-bit mask; its flags_lo half is 0.
            if (w->flags_hi & flags_hi::OneHandedWeapon) {
                anim = 4113;
                stamp = 25;
            } else {
                anim = 4105;
                stamp = 22;
            }
            wrestler_set_anim(g_cur_wrestler, anim, 3);
            wrestler_set_generic_move(g_cur_wrestler, stamp);
            move_stat_count(g_cur_wrestler, 73);
        } else {
            // Moves 175 and 176 are set once each so the AI learns both reaches.
            wrestler_start_move(w, (s8)g_cur_slot, 175);
            s16 anim = anim_style(g_cur_wrestler, 0);
            wrestler_set_anim(g_cur_wrestler, anim, 3);
            ai_learn_strike_reach(g_cur_wrestler);
            wrestler_start_move(g_cur_wrestler, (s8)g_cur_slot, 176);
            anim = anim_style(g_cur_wrestler, 0);
            wrestler_set_anim(g_cur_wrestler, anim, 3);
            ai_learn_strike_reach(g_cur_wrestler);
            s16 move;
            if (g_cur_wrestler->state == state::RunningGroundAttack) {  // 0x56
                move = 177;
            } else {
                // The opponent's flag pair is tested as one 64-bit mask; its flags_hi half is 0.
                if (g_cur_opponent->flags_lo & flags_lo::FaceDown)
                    move = 176;
                else
                    move = 175;
            }
            wrestler_start_move(g_cur_wrestler, (s8)g_cur_slot, move);
            anim = anim_style(g_cur_wrestler, 0);
            wrestler_set_anim(g_cur_wrestler, anim, 3);
            move_stat_count(g_cur_wrestler, 0);
        }
        w = g_cur_wrestler;
        w->state_step = (s16)((u16)w->state_step + 1);
        return;
    }
    case 1: {
        // 0x800FABD8: the frame bits; 0x800E3F20: u32 per slot, this slot's bit.
        u32 slot_bit = mem_u32(A_SLOT_BITS + 4u * (u32)(s32)(s8)g_cur_slot);
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~slot_bit);
        s8 target = (s8)strike_hit_test(w, w->state == state::WeaponGroundAttack ? 4 : 2);  // 0x24 ground_attack
        if (target != -1) {
            move_use_count(g_cur_wrestler);
            if ((u32)target >= 4) RV_UNDECOMPILED("strike_hit_test slot out of range");  // the original does not check
            g_wrestlers[target].pair_other = (s8)g_cur_slot;
            g_wrestlers[target].opponent = (s8)g_cur_slot;
            wrestler_set_state_now(&g_wrestlers[target], state::HitWhileDown);  // 0x57
            g_cur_wrestler->hits_taken = 0;
            w = g_cur_wrestler;
            w->state_step = (s16)((u16)w->state_step + 1);
        }
    }
        // fall through
    case 2: {
        s8 touched = wrestler_probe_contact(g_cur_wrestler, nullptr, -1);
        if (touched != -1) {
            if ((u32)touched >= 4)
                RV_UNDECOMPILED("wrestler_probe_contact slot out of range");  // the original does not check
            // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
            if (!(g_wrestlers[touched].flags_lo & flags_lo::Down))
                wrestler_slide_with(g_cur_wrestler, -1, 2.0f);  // ? the slot passed is -1, not touched
        }
        w = g_cur_wrestler;
        // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
        if (w->flags_lo & flags_lo::OnFloor) {
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            // lhu state - 7, sign-extended, below 80 unsigned: states 7-86 (jump table 0x800E61F8).
            switch (w->state) {
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // +0x371, lbu
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight: case state::WeaponSwingHard:
            case state::StrikeAtOpponentSlumpedInCorner:
                keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)  // +0x371, lbu
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        wrestler_to_recover(g_cur_wrestler);
        return;
    }
    default:
        return;
    }
}

// N64 0x800C6868: body of state 0x22 (and 0x23): a strike whose hit goes through strike_land with hit
// bits 0x200.
// - Step 0: animation 4109 (flags_hi 0x20000) or 4101, plus 1 in state 0x23; the texture stamp by the
//   animation now set (4101 -> 20, 4102 -> 21, 4109 -> 23, 4110 -> 24); move_stat_count with 72 in state
//   0x23, else 71; next step.
// - Step 1: on a hit (kind 3) next step, then strike_land(w, target, 0x200); step 2 runs in the same frame.
// - Step 2: slides 2.0, the ring bounds by state, then wrestler_to_recover.
void state_22_weapon_swing_light_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s32 anim;
        // The flag pair is tested as one 64-bit mask; its flags_lo half is 0.
        if (w->flags_hi & flags_hi::OneHandedWeapon)
            anim = 4109;
        else
            anim = 4101;
        s32 move = 71;
        if (g_cur_wrestler->state == state::WeaponSwingHard) {  // 0x23
            anim += 1;
            move = 72;
        }
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 3);
        // s0 would be left as the caller's value when anim_id is none of the four, but wrestler_set_anim
        // always stores its a1 at +0x08 (0x800D42B8), so anim_id is one of them; the default is unreachable.
        s32 stamp = 0;
        switch (g_cur_wrestler->anim_id) {
        case 4101: stamp = 20; break;
        case 4102: stamp = 21; break;
        case 4109: stamp = 23; break;
        case 4110: stamp = 24; break;
        default: break;
        }
        wrestler_set_generic_move(g_cur_wrestler, (s16)stamp);
        move_stat_count(g_cur_wrestler, move);
        w = g_cur_wrestler;
        w->state_step = (s16)((u16)w->state_step + 1);
        return;
    }
    case 1: {
        s8 target = (s8)strike_hit_test(w, 3);
        if (target != -1) {
            w = g_cur_wrestler;
            if ((u32)target >= 4) RV_UNDECOMPILED("strike_hit_test slot out of range");  // the original does not check
            w->state_step = (s16)((u16)w->state_step + 1);  // in the call's delay slot: before the call
            strike_land(w, &g_wrestlers[target], hit_flags::WeaponSwing);
        }
    }
        // fall through
    case 2: {
        wrestler_slide(g_cur_wrestler, 2.0f);
        w = g_cur_wrestler;
        // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
        if (w->flags_lo & flags_lo::OnFloor) {
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            // lhu state - 7, sign-extended, below 80 unsigned: states 7-86 (jump table 0x800E6338).
            switch (w->state) {
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // +0x371, lbu
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight: case state::WeaponSwingHard:
            case state::StrikeAtOpponentSlumpedInCorner:
                keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)  // +0x371, lbu
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        wrestler_to_recover(g_cur_wrestler);
        return;
    }
    default:
        return;
    }
}

// N64 0x800C6B1C: body of state 0x08 (running weapon attack): the swing, whose hit goes through
// strike_land with hit bits 0x400.
// - Step 0: animation 4137 (flags_hi 0x20000) or 4141 (mode 1), texture stamp 42 / 41,
//   move_stat_count(w, 74), next step; step 1 runs in the same frame.
// - Step 1: on a hit (kind 3) next step, then strike_land(w, target, 0x400); step 2 runs in the same frame.
// - Step 2: slides 2.0, the ring bounds by state, then wrestler_to_recover.
void state_08_running_weapon_strike_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s32 anim;
        s32 stamp;
        // The flag pair is tested as one 64-bit mask; its flags_lo half is 0.
        if (w->flags_hi & flags_hi::OneHandedWeapon) {
            anim = 4137;
            stamp = 42;
        } else {
            anim = 4141;
            stamp = 41;
        }
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        wrestler_set_generic_move(g_cur_wrestler, stamp);
        move_stat_count(g_cur_wrestler, 74);
        w = g_cur_wrestler;
        w->state_step = (s16)((u16)w->state_step + 1);
    }
        // fall through
    case 1: {
        s8 target = (s8)strike_hit_test(g_cur_wrestler, 3);
        if (target != -1) {
            w = g_cur_wrestler;
            if ((u32)target >= 4) RV_UNDECOMPILED("strike_hit_test slot out of range");  // the original does not check
            w->state_step = (s16)((u16)w->state_step + 1);  // in the call's delay slot: before the call
            strike_land(w, &g_wrestlers[target], hit_flags::RunningWeapon);
        }
    }
        // fall through
    case 2: {
        wrestler_slide(g_cur_wrestler, 2.0f);
        w = g_cur_wrestler;
        // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
        if (w->flags_lo & flags_lo::OnFloor) {
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            // lhu state - 7, sign-extended, below 80 unsigned: states 7-86 (jump table 0x800E6478).
            switch (w->state) {
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // +0x371, lbu
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight: case state::WeaponSwingHard:
            case state::StrikeAtOpponentSlumpedInCorner:
                keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)  // +0x371, lbu
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        wrestler_to_recover(g_cur_wrestler);
        return;
    }
    default:
        return;
    }
}

// N64 0x800C6D54: body of state 0x25 (and 0x26) (break up): the strike that breaks up a pin or hold.
// - Step 0: weapon_release, move 186 in state 0x26 else 185 with its animation, move_stat_count(w, 0),
//   next step.
// - Step 1: clears this slot's frame bit (0x800FABD8) and tests the hit (kind 20). On a hit: counts the
//   move; a target with flags_hi 0x2000 gets state_flags 0x04 and pair_other = this wrestler when in
//   state 0x74, else state_flags 0x10; any other target's opponent gets state_flags 0x10. Then
//   hits_taken is cleared and the step goes to 2 in the same frame.
// - Step 2: the ring bounds by state, then wrestler_to_recover.
void state_25_break_up_pin_or_hold_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        weapon_release(w);
        s16 move = g_cur_wrestler->state == state::RunningBreakUpPinOrHold ? 186 : 185;  // 0x26
        wrestler_start_move(g_cur_wrestler, (s8)g_cur_slot, move);
        s16 anim = anim_style(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        move_stat_count(g_cur_wrestler, 0);
        w = g_cur_wrestler;
        w->state_step = (s16)((u16)w->state_step + 1);
        return;
    }
    case 1: {
        // 0x800FABD8: the frame bits; 0x800E3F20: u32 per slot, this slot's bit.
        u32 slot_bit = mem_u32(A_SLOT_BITS + 4u * (u32)(s32)(s8)g_cur_slot);
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~slot_bit);
        s8 target_slot = (s8)strike_hit_test(w, 20);
        if (target_slot != -1) {
            move_use_count(g_cur_wrestler);
            if ((u32)target_slot >= 4)
                RV_UNDECOMPILED("strike_hit_test slot out of range");  // the original does not check
            Wrestler *target = &g_wrestlers[target_slot];
            // The flag pair is tested as one 64-bit mask; its flags_lo half is 0.
            if (target->flags_hi & flags_hi::Holding) {
                if (target->state == state::CarryAttacker) {  // 0x74 carry
                    target->state_flags = (u16)(target->state_flags | 0x4);
                    target->pair_other = (s8)g_cur_wrestler->slot;
                } else {
                    target->state_flags = (u16)(target->state_flags | state_flags::BrokenUp);
                }
            } else {
                s8 holder = target->opponent;  // lb
                if ((u32)holder >= 4) RV_UNDECOMPILED("opponent slot out of range");  // the original does not check
                g_wrestlers[holder].state_flags = (u16)(g_wrestlers[holder].state_flags | state_flags::BrokenUp);
            }
            g_cur_wrestler->hits_taken = 0;
            w = g_cur_wrestler;
            w->state_step = (s16)((u16)w->state_step + 1);
        }
    }
        // fall through
    case 2: {
        w = g_cur_wrestler;
        // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
        if (w->flags_lo & flags_lo::OnFloor) {
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            // lhu state - 7, sign-extended, below 80 unsigned: states 7-86 (jump table 0x800E65B8).
            switch (w->state) {
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // +0x371, lbu
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight: case state::WeaponSwingHard:
            case state::StrikeAtOpponentSlumpedInCorner:
                keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)  // +0x371, lbu
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        wrestler_to_recover(g_cur_wrestler);
        return;
    }
    default:
        return;
    }
}

// N64 0x800C707C: body of state 0x27: the special strike strike_corner_slump_check leads to, whose hit goes
// through strike_land with hit bits 0x4000.
// - Step 0: move 152 when this slot's d-pad word (0x800FAF8E) has a 0xF00 bit, else 151, with its
//   animation, move_stat_count(w, 0), next step; step 1 runs in the same frame.
// - Step 1: clears this slot's frame bit (0x800FABD8); on a hit (kind 21) next step, then
//   strike_land(w, target, 0x4000); step 2 runs in the same frame.
// - Step 2: slides 2.0, the ring bounds by state, then wrestler_to_recover.
void state_27_strike_at_opponent_slumped_in_corner_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s8 slot = (s8)g_cur_slot;
        // 0x800FAF8E: u16 per slot, the d-pad word.
        s16 move = (mem_u16(A_DPAD_WORD + 2u * (u32)(s32)slot) & btn::DPad) ? 152 : 151;
        wrestler_start_move(w, slot, move);
        s16 anim = anim_style(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        move_stat_count(g_cur_wrestler, 0);
        w = g_cur_wrestler;
        w->state_step = (s16)((u16)w->state_step + 1);
    }
        // fall through
    case 1: {
        // 0x800FABD8: the frame bits; 0x800E3F20: u32 per slot, this slot's bit.
        u32 slot_bit = mem_u32(A_SLOT_BITS + 4u * (u32)(s32)(s8)g_cur_slot);
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~slot_bit);
        s8 target = (s8)strike_hit_test(g_cur_wrestler, 21);
        if (target != -1) {
            w = g_cur_wrestler;
            if ((u32)target >= 4) RV_UNDECOMPILED("strike_hit_test slot out of range");  // the original does not check
            w->state_step = (s16)((u16)w->state_step + 1);  // in the call's delay slot: before the call
            strike_land(w, &g_wrestlers[target], hit_flags::AtCornerSlump);
        }
    }
        // fall through
    case 2: {
        wrestler_slide(g_cur_wrestler, 2.0f);
        w = g_cur_wrestler;
        // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
        if (w->flags_lo & flags_lo::OnFloor) {
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        } else {
            // lhu state - 7, sign-extended, below 80 unsigned: states 7-86 (jump table 0x800E66F8).
            switch (w->state) {
            case state::RunningShoulderBlock: case state::StrongStrike: case state::StrikeAtRunner:
            case state::GetUpAttack: case state::WeaponGroundAttack: case state::BreakUpPinOrHold:
            case state::RunningBreakUpPinOrHold: case state::BareHandedGroundAttack: case state::RunningGroundAttack:
                if (w->anim_player[9] < w->anim_frame)  // +0x371, lbu
                    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
                else
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            case state::RunningWeaponStrike: case state::Strike: case state::WeaponSwingLight: case state::WeaponSwingHard:
            case state::StrikeAtOpponentSlumpedInCorner:
                keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 14);
                break;
            case state::CornerReboundStrike:
                if (w->anim_player[9] < w->anim_frame)  // +0x371, lbu
                    keep_in_bounds_self(w, 2.0f, 0, 14);
                break;
            default:
                break;
            }
        }
        wrestler_to_recover(g_cur_wrestler);
        return;
    }
    default:
        return;
    }
}

// N64 0x800C72DC: body of state 0x28: the reaction to a hit, picking the reaction animation from the hit
// flags (+0x30) and the attacker's move (g_cur_rec_c).
// - Step 0: unless hit_flags bit 31, apply_damage(attacker, attacker, w).
// - With hit_flags 0x800: by the attacker's move_num: 209/210/216/221/222/224-226/228/231-234 set 0x20000
//   and 0x20000000 (attacker's move flags 0x40, animation 4184) or 0x10000000 (4169); 213-215/217/227 set
//   0x90010000 and go to state 0x2F at once; 218/219 set 0x20020000 (4184); then + 1 with 0x1000, mode 3.
// - Otherwise the animation by the attacker's move_params[15] with 0x8000 (0-5: 4142 4144 4146 4148 4195
//   4150), strike_reaction_anim with 0x20000, move_params[21] + 4205 with 0x80000 (strike_reaction_anim
//   when it is 0), move_params[21] + 4181 with 0x40000, 3840 with 0x100000, 3838 with 0x200000, 3843 or
//   (chance_roll kind 18) 3838 with 0x4000000, 4182 with 0x8000000.
// - With 0x2400000: the side's facing (0x800E3CA0), 4274 with count_timer = escape_time when
//   0x2000000, else 4267, apron_line_pos, mode 2. With 0x1800000: state 0x62 at once. Otherwise + 1 with
//   0x1000 when no 0xE7E0000 bit; 3843 in mode 0, others mode 3.
// - Step 1: unless 0x4000000: slides 4.0 and keeps in the ring; touching ropes (flags_lo 0x40, hit
//   0x80E0000, anim_frame under 5, knockdown_dir_from_zone) goes to state 0x62 at once. At the animation's end:
//   anim_end_apply, wrestler_settle_pose.
void state_28_knocked_down_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        // ? s0 (the animation) is not set on every path (the 0x800 branch with an unlisted move, the
        // other branch with no animation bit): the original then uses the caller's s0; 0 stands in for it.
        s32 anim = 0;
        // ? a1 is never set before the strike_reaction_anim calls: the original passes what apply_damage
        // (or this function's caller) left in it, used as the fallback when no reaction bit is set;
        // 0 stands in for it. After the first call a1 holds the animation it picked.
        s32 stale_a1 = 0;
        if ((s32)w->hit_flags >= 0)
            apply_damage(g_cur_rec_c, g_cur_rec_c, w);
        w = g_cur_wrestler;
        u32 hit_bits = w->hit_flags;
        if (hit_bits & hit_flags::Dive) {
            // lhu move_num - 209, sign-extended, below 26 unsigned (jump table 0x800E6838).
            switch (g_cur_rec_c->move_num) {
            case 209: case 210: case 216: case 221: case 222: case 224: case 225: case 226:
            case 228: case 231: case 232: case 233: case 234: {
                u32 flags = w->hit_flags | hit_flags::KnockedDown;
                w->hit_flags = flags;
                if (g_cur_rec_c->move & 0x40) {  // +0x3AC
                    w->hit_flags = flags | hit_flags::Reaction2;
                    anim = 4184;
                } else {
                    w->hit_flags = flags | hit_flags::Reaction01;
                    anim = 4169;
                }
                break;
            }
            case 213: case 214: case 215: case 217: case 227:
                w->hit_flags |= hit_flags::NoDamage | hit_flags::Reaction01 | hit_flags::KnockedBack;
                wrestler_set_state_now(w, state::KnockedBack);  // 0x2F knocked_back
                return;
            case 218: case 219:
                anim = 4184;
                w->hit_flags |= hit_flags::Reaction2 | hit_flags::KnockedDown;
                break;
            default:
                break;
            }
            w = g_cur_wrestler;
            if (w->hit_flags & hit_flags::FromBehind)
                anim += 1;
            wrestler_set_anim(w, (s16)anim, 3);
            w = g_cur_wrestler;
            w->state_step = (s16)((u16)w->state_step + 1);
            return;
        }
        if (hit_bits & hit_flags::MoveReaction) {
            // move_params[15] (+0x39B), lb; below 6 unsigned (jump table 0x800E68A0).
            switch ((s8)g_cur_rec_c->move_params[15]) {
            case 0: anim = 4142; break;
            case 1: anim = 4144; break;
            case 2: anim = 4146; break;
            case 3: anim = 4148; break;
            case 4: anim = 4195; break;
            case 5: anim = 4150; break;
            default: break;
            }
        }
        w = g_cur_wrestler;
        if (w->hit_flags & hit_flags::KnockedDown) {
            anim = strike_reaction_anim(w, stale_a1);
            // a1 is the callee's working animation: the returned value, or unchanged when it returned a1.
            if (anim != (s16)stale_a1)
                stale_a1 = anim;
            w = g_cur_wrestler;
        }
        if (w->hit_flags & hit_flags::StrongStrikeFall) {
            s8 style = (s8)g_cur_rec_c->move_params[21];  // +0x3A1, lb
            anim = style + 4205;
            if (style == 0)
                anim = strike_reaction_anim(w, stale_a1);
        }
        w = g_cur_wrestler;
        hit_bits = w->hit_flags;
        if (hit_bits & hit_flags::RunningStrikeFront)
            anim = (s8)g_cur_rec_c->move_params[21] + 4181;  // +0x3A1, lbu then sign-extended
        if (hit_bits & hit_flags::CornerRunHit)
            anim = 3840;
        if (hit_bits & hit_flags::CornerKnockdown)
            anim = 3838;
        if (hit_bits & hit_flags::CornerStrike) {
            anim = 3843;
            if ((u8)chance_roll(w, nullptr, 18) != 0)
                anim = 3838;
        }
        w = g_cur_wrestler;
        hit_bits = w->hit_flags;
        if (hit_bits & hit_flags::RunningWeaponFront)
            anim = 4182;
        if (hit_bits & 0x2400000) {
            // The side's facing: s32 per side at 0x800E3CA0, by ring_zone (lh).
            w->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->ring_zone);
            if (w->hit_flags & 0x2000000) {
                s16 escape_timer = escape_time(w, nullptr, 0);
                g_cur_wrestler->count_timer = (u16)escape_timer;  // sh
                anim = 4274;
            } else {
                anim = 4267;
            }
            apron_line_pos(g_cur_wrestler);
            wrestler_set_anim(g_cur_wrestler, (s16)anim, 2);
            w = g_cur_wrestler;
            w->state_step = (s16)((u16)w->state_step + 1);
            return;
        }
        if (hit_bits & (hit_flags::OffApron | hit_flags::OffApronByRunner)) {
            wrestler_set_state_now(w, state::KnockedOverTopRope);  // 0x62 over_ropes
            return;
        }
        if (!(hit_bits & 0x0E7E0000) && (hit_bits & hit_flags::FromBehind))
            anim += 1;
        if ((s16)anim == 3843)
            wrestler_set_anim(g_cur_wrestler, 3843, 0);
        else
            wrestler_set_anim(g_cur_wrestler, (s16)anim, 3);
        w = g_cur_wrestler;
        w->state_step = (s16)((u16)w->state_step + 1);
        return;
    }
    case 1: {
        if (!(w->hit_flags & hit_flags::CornerStrike)) {
            wrestler_slide(w, 4.0f);
            w = g_cur_wrestler;
            if (!(w->hit_flags & hit_flags::CornerStrike)) {
                u16 bounds_hit = (u16)keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
                if (bounds_hit != 0) {
                    w = g_cur_wrestler;
                    // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
                    if ((w->flags_lo & flags_lo::InRing) &&
                        (w->hit_flags & (hit_flags::RunningWeaponFront | hit_flags::StrongStrikeFall |
                                         hit_flags::RunningStrikeFront | hit_flags::KnockedDown)) &&
                        w->anim_frame < 5 &&
                        knockdown_dir_from_zone(w, bounds_hit) != 0) {
                        wrestler_set_state_now(g_cur_wrestler, state::KnockedOverTopRope);  // 0x62 over_ropes
                        return;
                    }
                }
            }
        }
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_settle_pose(g_cur_wrestler);
        return;
    }
    default:
        return;
    }
}

// N64 0x800C7870: for state 0x1D: true when the opponent's frame_flags bit 0x01 is set, both wrestlers'
// flags_lo have 0x40, and `distance` is under 180.0 (the compare is done in f64); leads to state 0x27.
u8 strike_corner_slump_check(Wrestler *w, Wrestler *o, f32 distance) {
    if (!(o->frame_flags & frame_flags::CornerSlumped))
        return 0;
    // The two flag pairs are ANDed, then tested as one 64-bit mask whose flags_hi half is 0.
    if (!((w->flags_lo & o->flags_lo) & flags_lo::InRing))
        return 0;
    // 0x800E68D0: f64 180.0.
    if ((f64)distance < mem_f64(0x800E68D0))
        return 1;
    return 0;
}

// N64 0x800C86C8: body of state 0x72 (hold for partner): holds the opponent for the partner to hit.
// - Step 0: flags_hi 0x10, animation 4261 (flags78 0x10) or 4279 in mode 2, next step.
// - Step 1: at the animation's end, stores the distance to the opponent for this slot (0x800EB540),
//   animation 4263 (flags78 0x10) or 4281 in mode 0, next step.
// - Step 2: without flags78 0x10, flags_hi 0x04002000. If the opponent left state 0x73: pair_slot -1,
//   drops flags_lo 0x40000000, next step. Else hold_for_partner_walk; a new press of 0x10 or a decided
//   match sets state_flags 0x01; with state_flags 0x03 set: state_flags 0x04, flags_lo 0x10000000, next step.
// - Step 3: animation 4265 (flags78 0x10), else 4283 (opponent in 0x73 and state_flags 0x01) or 4285,
//   mode 0, next step; step 4 runs in the same frame.
// - Step 4: flags_hi 0x10, keeps in the ring; at the animation's end pair_slot -1, drops flags_lo
//   0x40000000, anim_end_apply and state 0x2B at once.
void state_72_rear_lift_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    // lh state_step, below 5 unsigned (jump table 0x800E6910).
    switch (w->state_step) {
    case 0: {
        w = g_cur_wrestler;
        // The flag pair is ORed as one 64-bit mask; its flags_lo half is 0.
        w->flags_hi |= flags_hi::Busy;
        s32 anim = ((w->flags78 & flags78::FromApron) == 0 ? 0x10B7 : 0) | 0x10A5;  // 4279 or 4261
        wrestler_set_anim(w, anim, 2);
        w = g_cur_wrestler;
        w->state_step = (s16)((u16)w->state_step + 1);
        return;
    }
    case 1: {
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        f32 dist = vec_xz_dist_angle(&w->pos, &g_cur_opponent->pos, nullptr);
        // 0x800EB540: f32 per slot, the hold distance.
        mem_wf32(0x800EB540u + 4u * (u32)(s32)(s8)g_cur_slot, dist);
        w = g_cur_wrestler;
        s32 anim = (w->flags78 & flags78::FromApron) ? 4263 : 4281;
        wrestler_set_anim(w, anim, 0);
        w = g_cur_wrestler;
        w->state_step = (s16)((u16)w->state_step + 1);
        return;
    }
    case 2: {
        w = g_cur_wrestler;
        // The flag pair is ORed as one 64-bit mask; its flags_lo half is 0.
        if (!(w->flags78 & flags78::FromApron))
            w->flags_hi |= flags_hi::RearLift | flags_hi::Holding;
        Wrestler *o = g_cur_opponent;
        if (o->state != state::RearLiftDefender) {  // 0x73
            w = g_cur_wrestler;
            w->pair_slot = -1;
            w->flags_lo &= ~flags_lo::PairLeader;  // the flags_hi half of the mask is all ones
            w->state_step = (s16)((u16)w->state_step + 1);
            return;
        }
        // The distance is passed as raw bits in a3 (lw).
        hold_for_partner_walk(g_cur_wrestler, o, g_cur_buttons,
                              mem_f32(0x800EB540u + 4u * (u32)(s32)(s8)g_cur_slot));
        if ((g_cur_pressed & btn::R) || match_can_interrupt() != 0) {
            w = g_cur_wrestler;
            w->state_flags = (u16)(w->state_flags | 0x1);
        }
        w = g_cur_wrestler;
        u16 flags = w->state_flags;
        if ((flags & 0x3) == 0)
            return;
        w->state_flags = (u16)(flags | 0x4);
        // The flag pair is ORed as one 64-bit mask; its flags_hi half is 0.
        w->flags_lo |= flags_lo::RunAgain;
        w->state_step = (s16)((u16)w->state_step + 1);
        return;
    }
    case 3: {
        w = g_cur_wrestler;
        s32 anim = 4265;
        if (!(w->flags78 & flags78::FromApron)) {
            anim = 4285;
            if (g_cur_opponent->state == state::RearLiftDefender && (w->state_flags & 0x1))  // 0x73
                anim = 4283;
        }
        wrestler_set_anim(w, anim, 0);
        w = g_cur_wrestler;
        w->state_step = (s16)((u16)w->state_step + 1);
    }
        // fall through
    case 4: {
        w = g_cur_wrestler;
        // The flag pair is ORed as one 64-bit mask; its flags_lo half is 0.
        w->flags_hi |= flags_hi::Busy;
        keep_in_bounds_self(w, 2.0f, 0, 2);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        w->pair_slot = -1;
        w->flags_lo &= ~flags_lo::PairLeader;  // the flags_hi half of the mask is all ones
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x2B settle
        return;
    }
    default:
        return;
    }
}

// N64 0x800C9014: the carrier of the carry pair (state 0x74 carry; World Tour's state 0x66): picks the
// opponent up, walks with it (carry_walk) and puts it down, drops it, or ends in one of the opponent-driven
// endings the carried wrestler signals through the carrier's state_flags.
// - Step 0: the carried slot (0x800EB550[slot]) = the opponent's slot; chance_roll(11) passes: 4288, step 1;
//   fails: 4304, step 6, state_flags 0x08 (the carried one escapes) (mode 3).
// - Step 1: follows the opponent; at the end 4290 (mode 1), state_flags 0x04 / 0x10 cleared, step 2.
// - Step 2: flags_hi 0x2000. state_flags 0x01, Z (pressed 0x10) or the match decided: state_flags 0x01, 4292,
//   step 3. Else by state_flags: 0x10: 4302 / 4298 (flags_lo 0x08000000 set / clear), step 4; 0x04: 4294,
//   step 5; 0x02: the opponent's move animation 1; otherwise carry_walk with the carried record.
// - Steps 3 / 4: follow / stay in bounds; at the end state 0x2B and unpair.
// - Step 5: follows the carried record; at the end apply_damage(rec_c, rec_c, self), the frame, wrestler_settle_pose,
//   unpair.
// - Step 6: follows the opponent; at the end move 37 (wrestler_set_generic_move), apply_damage(self, opponent, self),
//   the frame, wrestler_settle_pose, unpair.
void state_74_carry_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    switch (w->state_step) {
    case 0: {
        // 0x800EB550: s8 per slot, the slot of the wrestler being carried.
        mem_w8(0x800EB550 + (s32)(s8)g_cur_slot, g_cur_opp_slot);
        s32 anim;
        if (chance_roll(w, o, 11) != 0) {
            w->state_step++;
            anim = 4288;
        } else {
            anim = 4304;
            w->state_step = 6;
            w->state_flags |= 0x8;
        }
        wrestler_set_anim(w, anim, 3);
        return;
    }
    case 1:
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, 4290, 1);
        w->state_flags &= 0xFFEB;
        w->state_step++;
        return;
    case 2: {
        w->flags_hi |= flags_hi::Holding;
        w->flags_lo |= 0;
        if ((w->state_flags & 0x1) || (g_cur_pressed & btn::R) || match_can_interrupt() != 0) {
            w->state_flags |= 0x1;
            wrestler_set_anim(w, 4292, 1);
            w->state_step++;
            return;
        }
        u16 flags = w->state_flags;
        if (flags & 0x10) {
            s32 anim = (w->flags_lo & flags_lo::FromBehind) ? 4302 : 4298;
            wrestler_set_anim(w, anim, 1);
            w->state_step = 4;
            return;
        }
        if (flags & 0x4) {
            wrestler_set_anim(w, 4294, 1);
            w->state_step = 5;
            return;
        }
        if (flags & 0x2) {
            wrestler_set_anim(w, anim_style(o, 1), 1);
            return;
        }
        s32 carried = mem_s8(0x800EB550 + (s32)(s8)g_cur_slot);
        // The original does not check the carried slot.
        if ((u32)carried >= 4) RV_UNDECOMPILED("state_74_carry_attacker_body: carried slot out of range");
        carry_walk(w, &g_wrestlers[carried], g_cur_buttons);
        return;
    }
    case 3:
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        break;
    case 4:
        keep_in_bounds_self(w, 2.0f, 0, 2);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        break;
    case 5: {
        s32 carried = mem_s8(0x800EB550 + (s32)(s8)g_cur_slot);
        // The original does not check the carried slot.
        if ((u32)carried >= 4) RV_UNDECOMPILED("state_74_carry_attacker_body: carried slot out of range");
        pair_follow(w, &g_wrestlers[carried], nullptr, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        apply_damage(g_cur_rec_c, g_cur_rec_c, w);
        anim_end_apply(w);
        wrestler_settle_pose(w);
        break;
    }
    case 6:
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(w, 37);
        apply_damage(w, o, w);
        anim_end_apply(w);
        wrestler_settle_pose(w);
        break;
    default:
        return;
    }
    // Unpair.
    w->pair_slot = -1;
    w->flags_hi &= 0xFFFFFFFFu;
    w->flags_lo &= ~flags_lo::PairLeader;
}

// N64 0x800C94CC: the one being carried (state 0x75 carry_carried; World Tour's state 0x67): follows the
// carrier, mashes to get free, and signals the carrier through the carrier's state_flags.
// - Step 0: the carrier's state_flags 0x08 (escaped at the pick-up): 4305, step 6; else 4289, step 1 (mode 3).
// - Step 1: at the end 4291 (mode 1), escape = escape_time(6), mash_count(self, 0, 0), step 2.
// - Step 2: flags_hi 0x4000, follows the carrier. By the carrier's state_flags: 0x01: 4293, step 3; 0x10:
//   4303 / 4299 (own flags_lo 0x08000000), step 4; 0x04: 4295, step 5; 0x02: the move animation 0, the pair
//   0x53 / 0x54 the other way round (self takes the carrier); otherwise recover_tick: free with 0x800FAF78
//   set clears escape; else flags_lo 0x09 sets the carrier's state_flags 0x01, otherwise its 0x02 and move 143.
// - Step 4: stays in bounds; at the end opponent = slot_d, apply_damage(rec_c, rec_c, self), the frame,
//   wrestler_settle_pose, move_aftermath_check(rec_c, self, 2).
// - Steps 3 / 5 / 6: follow the carrier; at the end state 0x2B.
void state_75_carry_defender_body() {
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    switch (w->state_step) {
    case 0: {
        s32 anim;
        if (o->state_flags & 0x8) {
            anim = 4305;
            w->state_step = 6;
        } else {
            anim = 4289;
            w->state_step++;
        }
        wrestler_set_anim(w, anim, 3);
        return;
    }
    case 1:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, 4291, 1);
        w->escape = escape_time(w, o, 6);
        mash_count(w, 0, 0);
        w->state_step++;
        return;
    case 2: {
        w->flags_hi |= flags_hi::Held;
        w->flags_lo |= 0;
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        u16 flags = o->state_flags;
        if (flags & 0x1) {
            wrestler_set_anim(w, 4293, 1);
            w->state_step++;
            return;
        }
        if (flags & 0x10) {
            s32 anim = (w->flags_lo & flags_lo::FromBehind) ? 4303 : 4299;
            wrestler_set_anim(w, anim, 1);
            w->state_step = 4;
            return;
        }
        if (flags & 0x4) {
            wrestler_set_anim(w, 4295, 1);
            w->state_step = 5;
            return;
        }
        if (flags & 0x2) {
            wrestler_set_anim(w, anim_style(w, 0), 1);
            wrestler_set_state(w, state::CarryMoveAttacker);  // 0x53
            wrestler_set_state(o, state::CarryMoveDefender);  // 0x54
            w->flags_hi |= 0;
            w->flags_lo |= flags_lo::PairLeader;
            o->flags_hi &= 0xFFFFFFFFu;
            o->flags_lo &= ~flags_lo::PairLeader;
            w->pair_slot = (s8)g_cur_opp_slot;
            o->pair_slot = -1;
            o->pair_other = (s8)g_cur_slot;
            o->opponent = (s8)g_cur_slot;
            move_stat_count(w, 0);
            move_use_count(w);
            return;
        }
        if (recover_tick(w, g_cur_pressed) == 0)
            return;
        // 0x800FAF78: an s8 input byte (No Mercy's ctx->in_byte?)
        if (mem_s8(A_CUR_IN_BYTE) != 0) {
            w->escape = 0;
            return;
        }
        if (w->flags_lo & flags_lo::Noncombatant) {
            o->state_flags |= 0x1;
            return;
        }
        o->state_flags |= 0x2;
        wrestler_start_move(w, (s8)g_cur_slot, 143);
        return;
    }
    case 4:
        keep_in_bounds_self(w, 2.0f, 0, 2);
        if (w->anim_frames_left > 0)
            return;
        w->opponent = w->slot_d;
        apply_damage(g_cur_rec_c, g_cur_rec_c, w);
        anim_end_apply(w);
        wrestler_settle_pose(w);
        move_aftermath_check(g_cur_rec_c, w, 2);
        return;
    case 3:
    case 5:
    case 6:
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        return;
    default:
        return;
    }
}

// N64 0x800C9970: the R counter (state 0x34, its handler only calls this): 3844 (mode 2) placed against the
// opponent (pair_scripted_place), then slides each frame; when wrestler_to_recover ends it (state 0x2B),
// unpairs.
void state_34_corner_pull_down_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 3844, 2);
        pair_scripted_place(w, g_cur_opponent);
        w->state_step++;
        [[fallthrough]];
    case 1:
        pair_slide_step(w, nullptr);
        if (wrestler_to_recover(w) != 0) {  // tested as a byte (sll 24)
            w->pair_slot = -1;
            w->flags_hi &= 0xFFFFFFFFu;
            w->flags_lo &= ~flags_lo::PairLeader;
        }
        return;
    default:
        return;
    }
}

// N64 0x800C9A34: the one hit by the R counter (state 0x35, its handler only calls this): moves its position
// to the pelvis, 3845 (mode 2); on the last frame (anim_frames_left 1) the frame and wrestler_settle_pose.
void state_35_corner_pull_down_defender_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        wrestler_move_pos_to_pelvis(w);
        wrestler_set_anim(w, 3845, 2);
        w->state_step++;
        return;
    case 1:
        if (w->anim_frames_left != 1)
            return;
        anim_end_apply(w);
        wrestler_settle_pose(w);
        return;
    default:
        return;
    }
}

// N64 0x800C9B5C: the cover (state 0x36 cover_from_standing; World Tour's 0x2F): walks to one of four spots
// round the downed opponent and covers it; ends in the pin (state 0x38).
// - Step 0: 3898 (flags_hi 0x02000000) or 4025 (mode 3), step 1.
// - Step 1: the side the opponent is seen from (angle_diff of its facing and 0x800F9B14): head (|d| < 512)
//   0, the sides 1 / 3 (d < 0 / >= 0), feet (|d| >= 1537) 2; face down (opponent flags_lo 0x00200000) turns it
//   half round. dir = side. The spot (x, z) and the facing to turn to (angle_add(turn, opponent facing), per
//   slot at 0x800EB560): 0 (0, -130) turn 0; 1 (-100, -25) 1024; 2 (0, 150) 2048; 3 (100, -25) -1024; face
//   down negates the spot and adds half a turn. The walk plan (ground_approach_plan) to it; step 2.
// - Step 2: walks and turns (113 a frame); both done and the animation over: face down 3939 + 2 dir (mode 0),
//   the opponent's state_flags 0x01, step 3; else flags_lo 0x10000000, step 4.
// - Step 3: at the end flags_lo 0x10000000, step 4.
// - Step 4: the opponent's state_flags 0x02; 3955 + 10 dir, or 3995 / 4005 for sides 1 / 3 when the attributes
//   word +0x3C has 0x04000000 / 0x08000000 (mode 0), step 5.
// - Step 5: stays in bounds; at the end the opponent's state_flags 0x04 and state 0x38.
void state_36_cover_from_standing_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s32 anim = (w->flags_hi & flags_hi::FromCrouch) ? 3898 : 4025;
        wrestler_set_anim(w, (s16)anim, 3);
        w->state_step++;
        return;
    }
    case 1: {
        Wrestler *o = g_cur_opponent;
        // 0x800F9B14: s32, the facing toward the opponent (No Mercy's ctx->facing_to_opponent).
        s32 diff = angle_diff(o->facing, mem_s32(A_FACING_TO_OPPONENT));
        s32 side = 2;
        if (abs_i(diff) < 1537) {
            side = 0;
            if (abs_i(diff) >= 512)
                side = ((~diff >> 31) & 3) | 1;  // 3 when diff >= 0, 1 when below
        }
        if (o->flags_lo & flags_lo::FaceDown)  // lying face down
            side = (side + 2) & 3;
        w->dir = (s16)side;
        // offset.y is never written (sp+28 stays as the stack left it); point_at_offset reads x and z only.
        Vec3 offset = {0.0f, 0.0f, 0.0f};
        s32 turn = 0;
        switch (side) {
        case 0:
            turn = 0;
            offset.x = 0.0f;
            offset.z = -130.0f;
            break;
        case 1:
            turn = 1024;
            offset.x = -100.0f;
            offset.z = -25.0f;
            break;
        case 2:
            turn = 2048;
            offset.x = 0.0f;
            offset.z = 150.0f;
            break;
        case 3:
            turn = -1024;
            offset.x = 100.0f;
            offset.z = -25.0f;
            break;
        default:
            // ? unreachable (side is 0-3); the original leaves s1 and the offset as they were.
            break;
        }
        // 0x800EB560: s32 per slot, the facing to turn to (cf. 0x800EB520 in state_32_pick_up_downed_opponent_attacker_body).
        u32 face_addr = 0x800EB560 + 4 * (s32)(s8)g_cur_slot;
        mem_w32(face_addr, (u32)angle_add(turn, g_cur_opponent->facing));
        if (g_cur_opponent->flags_lo & flags_lo::FaceDown) {
            offset.x = -offset.x;
            offset.z = -offset.z;
            mem_w32(0x800EB560 + 4 * (s32)(s8)g_cur_slot, (u32)angle_add(mem_s32(face_addr), 2048));
        }
        // target.y is not written here (point_at_offset writes x and z only).
        Vec3 target = {0.0f, 0.0f, 0.0f};
        point_at_offset(&g_cur_opponent->pos, &offset, g_cur_opponent->facing, &target);
        // The walk plan: 48 bytes per slot at 0x800FACF8 (No Mercy's approach_pts).
        ground_approach_plan(g_cur_opponent, w, &target, A_APPROACH_PTS + 48 * (s32)(s8)g_cur_slot);
        w->state_step++;
    }
        [[fallthrough]];
    case 2: {
        Wrestler *o = g_cur_opponent;
        keep_in_bounds_pair_c(w, o, 4.0f, A_APPROACH_PTS + 48 * (s32)(s8)g_cur_slot, 0xFFFFE);
        s32 done = (s8)ground_approach_step(w, A_APPROACH_PTS + 48 * (s32)(s8)g_cur_slot);
        done += (s8)wrestler_turn_toward(w, mem_s32(0x800EB560 + 4 * (s32)(s8)g_cur_slot), 113, 0);
        if ((s16)done != 2)
            return;
        if (w->anim_frames_left > 0)
            return;
        if (g_cur_opponent->flags_lo & flags_lo::FaceDown) {
            wrestler_set_anim(w, (s16)(w->dir * 2 + 3939), 0);
            g_cur_opponent->state_flags |= 0x1;
            w->state_step++;
            return;
        }
        w->state_step = 4;
        w->flags_hi |= 0;
        w->flags_lo |= flags_lo::RunAgain;
        return;
    }
    case 3:
        if (w->anim_frames_left > 0)
            return;
        w->state_step++;
        w->flags_hi |= 0;
        w->flags_lo |= flags_lo::RunAgain;
        return;
    case 4: {
        g_cur_opponent->state_flags |= 0x2;
        s16 side = w->dir;
        s32 anim = side * 10 + 3955;
        if (side == 1) {
            // attrs: the N64 address of the wrestler's attribute record; its 64-bit flags at +0x38 / +0x3C.
            if (mem_u32(w->attrs + 0x3C) & 0x04000000)
                anim = 3995;
        } else if (side == 3) {
            if (mem_u32(w->attrs + 0x3C) & 0x08000000)
                anim = 4005;
        }
        wrestler_set_anim(w, (s16)anim, 0);
        w->state_step++;
        return;
    }
    case 5:
        keep_in_bounds_pair(w, g_cur_opponent, 4.0f, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        g_cur_opponent->state_flags |= 0x4;
        wrestler_set_state_now(w, state::PinAttacker);  // 0x38 pin_attacker
        return;
    default:
        return;
    }
}

// N64 0x800CA114: the one taken in the ground grapple (state 0x37, its handler only calls this).
// - Step 0: lying_anim_settle, step 1.
// - Step 1: flags_hi 0x10; the attacker's state_flags (its own +0x360 here: self) 0x02: flags_lo 0x10000000,
//   step 3; 0x01: the opponent's animation + 1 (mode 6), step 2.
// - Step 2: flags_hi 0x10; at the end pose_lying_set_flags, the frame, flags_lo 0x10000000, step 3.
// - Step 3: state_flags 0x02: the opponent's animation + 1, mode 1 (with 0x01) or 6, step 4.
// - Step 4: state_flags 0x04: state 0x39.
void state_37_pin_start_defender_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        lying_anim_settle(w);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        w->flags_hi |= flags_hi::Busy;
        w->flags_lo |= 0;
        u16 flags = w->state_flags;
        if (flags & 0x2) {
            w->state_step = 3;
            w->flags_hi |= 0;
            w->flags_lo |= flags_lo::RunAgain;
            return;
        }
        if (!(flags & 0x1))
            return;
        wrestler_set_anim(w, (s16)(g_cur_opponent->anim_id + 1), 6);
        w->state_step++;
        return;
    }
    case 2:
        w->flags_hi |= flags_hi::Busy;
        w->flags_lo |= 0;
        if (w->anim_frames_left > 0)
            return;
        pose_lying_set_flags(w);  // return value not used
        anim_end_apply(w);
        w->state_step++;
        w->flags_hi |= 0;
        w->flags_lo |= flags_lo::RunAgain;
        return;
    case 3: {
        u16 flags = w->state_flags;
        if (!(flags & 0x2))
            return;
        s32 mode = (flags & 0x1) ? 1 : 6;
        wrestler_set_anim(w, (s16)(g_cur_opponent->anim_id + 1), mode);
        w->state_step++;
        return;
    }
    case 4:
        if (w->state_flags & 0x4)
            wrestler_set_state_now(w, state::PinDefender);  // 0x39 pin_defender
        return;
    default:
        return;
    }
}

// N64 0x800CA2FC: the pin (state 0x38 pin_attacker; World Tour's 0x31), its handler only calls this.
// - Step 0: flags_hi 0x2000. From the cover (state 0x38 entered as 56): the animation + 2 (mode 0); else move
//   239 + move_params[27] of the move set, its animation 0 (mode 1); step 1.
// - Step 1: flags_hi 0x2000, stays in bounds. The opponent with flags_lo 0x8000 and not 0x10000: state_flags
//   0x08. No end flag yet (0x1F) and Z (pressed 0x10) or the match decided: state_flags 0x01, the opponent's
//   0x40. Once the animation is over or 0x13 is set, and any of 0x1F: state_flags 0x20, offset 6 (0x10), 4
//   (0x08) or 2; the animation + offset (from the cover) or the move animation `offset` (mode 6), step 2.
// - Step 2: follows the opponent; at the end unpair, the frame, state 0x2B.
// - Step 3: slides by the difference of the opponent's and own +0x7C points; at the end the frame, 7140 turns
//   half round, dir 3 / 1 (angle_diff of the facings >= 0 / below), 4017 / 3967 (mode 1), flags_lo 0x10000000,
//   back to step 1.
void state_38_pin_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        w->flags_hi |= flags_hi::Holding;
        w->flags_lo |= 0;
        if (w->state == state::PinAttacker) {  // 0x38
            wrestler_set_anim(w, (s16)(w->anim_id + 2), 0);
        } else {
            // The set is move_slot (+0x384, read with lb).
            wrestler_start_move(w, w->move_slot, (s16)((s8)w->move_params[27] + 239));
            wrestler_set_anim(g_cur_wrestler, anim_style(g_cur_wrestler, 0), 1);
        }
        g_cur_wrestler->state_step++;
        return;
    case 1: {
        w->flags_hi |= flags_hi::Holding;
        w->flags_lo |= 0;
        keep_in_bounds_pair(w, g_cur_opponent, 4.0f, 0xFFFFE);
        Wrestler *o = g_cur_opponent;
        if ((o->flags_lo & flags_lo::Out) && !(o->flags_lo & flags_lo::OutSettled))
            w->state_flags |= state_flags::Defeated;
        if (!(w->state_flags & state_flags::Outcome)) {
            if ((g_cur_pressed & btn::R) || match_can_interrupt() != 0) {
                w->state_flags |= state_flags::LetGo;
                g_cur_opponent->state_flags |= state_flags::Released;
            }
        }
        if (w->anim_frames_left > 0 &&
            !(w->state_flags & (state_flags::LetGo | state_flags::Escaped | state_flags::BrokenUp)))
            return;
        u16 flags = w->state_flags;
        if (!(flags & state_flags::Outcome))
            return;
        flags |= state_flags::Ending;
        w->state_flags = flags;
        s32 offset;
        if (flags & state_flags::BrokenUp)
            offset = 6;
        else if (flags & state_flags::Defeated)
            offset = 4;
        else
            offset = 2;
        s32 anim;
        if (w->state == state::PinAttacker)  // 0x38: from the cover
            anim = offset + (u16)w->anim_id;
        else
            anim = anim_style(w, (s16)offset);
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 6);
        g_cur_wrestler->state_step++;
        return;
    }
    case 2:
        pair_follow(w, g_cur_opponent, nullptr, 2.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        w->pair_slot = -1;
        w->flags_hi &= 0xFFFFFFFFu;
        w->flags_lo &= ~flags_lo::PairLeader;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        return;
    case 3: {
        Vec3 step;
        // +0x7C: joints[0] (Vec4), taken as a Vec3.
        vec_sub(&wf<Vec3>(w, 0x7C), &wf<Vec3>(g_cur_opponent, 0x7C), &step);
        wrestler_translate(w, &step);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->anim_id == 7140)
            w->facing = angle_add(w->facing, 2048);
        if (angle_diff(g_cur_opponent->facing, w->facing) < 0)
            w->dir = 1;
        else
            w->dir = 3;
        s32 anim;
        if (w->dir == 1) {
            anim = 3967;
        } else if (w->dir == 3) {
            anim = 4017;
        } else {
            // ? unreachable (dir was just set to 1 or 3); the original passes s0 as the caller left it.
            RV_UNDECOMPILED("state_38_pin_attacker_body: dir other than 1 / 3");
        }
        wrestler_set_anim(w, (s16)anim, 1);
        w->state_step = 1;
        w->flags_hi |= 0;
        w->flags_lo |= flags_lo::RunAgain;
        return;
    }
    default:
        return;
    }
}

// N64 0x800CBC4C: chooses the ground grapple move from w's ground_side bits and sets it.
// - The move: 196 / 198 (bit 0x01, bit 0x02 clear / set) or 200 / 202 (bit 0x01 clear).
// - The move set: the opponent's slot when bit 0x10 is set and the opponent has no flags_lo 0x09, else w's own.
// - With bit 0x08, or the opponent's state_flags 0x10, the opponent takes move_num + 1 of the same set and the
//   result is 1; else 0.
u8 ground_grapple_start(Wrestler *w, Wrestler *o) {
    u8 side_bits = w->ground_side;
    s32 move_id;
    if (side_bits & 0x1)
        move_id = (side_bits & 0x2) ? 0xC6 : 0xC4;
    else
        move_id = (side_bits & 0x2) ? 0xCA : 0xC8;
    s8 move_set;
    if ((w->ground_side & 0x10) && !(o->flags_lo & flags_lo::Noncombatant))
        move_set = (s8)o->slot;
    else
        move_set = (s8)w->slot;
    wrestler_start_move(w, move_set, (s16)move_id);
    move_stat_count(w, 0);
    if (!(w->ground_side & 0x8) && !(o->state_flags & 0x10))
        return 0;
    wrestler_start_move(o, move_set, (s16)(w->move_num + 1));
    return 1;
}

// N64 0x800CBE28: the ground hold (state 0x3C; World Tour's state_35_hold_attacker), its handler only calls
// this.
// - Step 0: flags_hi 0x2000; move 239 + move_params[27] of the move set, its animation 0 (mode 1), step 1.
// - Step 1: flags_hi 0x2000; state_flags 0x100 follows the byte 0x800FAF78; stays in bounds unless the move
//   has 0x00400000. No end flag (0x21F) and Z (pressed 0x10) or the match decided: state_flags 0x01. 0x08
//   clears 0x10. Once the animation is over, or 0x10 is set without 0x08, and any of 0x21F: state_flags 0x20,
//   offset 6 (0x10), 4 (0x208) or 2; the animation + offset (state 56) or the move animation `offset`
//   (mode 0), step 2.
// - Step 2: follows the opponent; at the end unpair, the frame, spirit + 3 when the effective health is below
//   49, then wrestler_settle_pose (move 0x02) or state 0x2B.
void state_3C_ground_hold_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        w->flags_hi |= flags_hi::Holding;
        w->flags_lo |= 0;
        // The set is move_slot (+0x384, read with lb).
        wrestler_start_move(w, w->move_slot, (s16)((s8)w->move_params[27] + 239));
        wrestler_set_anim(g_cur_wrestler, anim_style(g_cur_wrestler, 0), 1);
        g_cur_wrestler->state_step++;
        return;
    case 1: {
        w->flags_hi |= flags_hi::Holding;
        w->flags_lo |= 0;
        // 0x800FAF78: an s8 input byte (No Mercy's ctx->in_byte?)
        if (mem_s8(A_CUR_IN_BYTE) != 0)
            w->state_flags |= state_flags::StickPushed;
        else
            w->state_flags &= (u16)~state_flags::StickPushed;
        if (!(w->move & 0x00400000))
            keep_in_bounds_pair(w, g_cur_opponent, 4.0f, 0xFFFFE);
        if (!(w->state_flags & state_flags::HoldOutcome)) {
            if ((g_cur_pressed & btn::R) || match_can_interrupt() != 0)
                w->state_flags |= state_flags::LetGo;
        }
        u16 flags = w->state_flags;
        if (flags & state_flags::Defeated)
            w->state_flags = flags & (u16)~state_flags::BrokenUp;
        if (w->anim_frames_left > 0) {
            // The original reads the word at +0x360 (lw: state_flags and the pair_slot bytes) and masks it
            // with 0x00180000, which keeps only state_flags 0x18.
            if ((w->state_flags & (state_flags::Defeated | state_flags::BrokenUp)) != state_flags::BrokenUp)
                return;
        }
        flags = w->state_flags;
        if (!(flags & state_flags::HoldOutcome))
            return;
        flags |= state_flags::Ending;
        w->state_flags = flags;
        s32 offset;
        if (flags & state_flags::BrokenUp)
            offset = 6;
        else if (flags & (state_flags::HeldPowersUp | state_flags::Defeated))
            offset = 4;
        else
            offset = 2;
        s32 anim;
        if (w->state == state::PinAttacker)  // ? 0x38 pin_attacker: the "from the cover" test of state_38_pin_attacker_body
            anim = offset + (u16)w->anim_id;
        else
            anim = anim_style(w, (s16)offset);
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 0);
        g_cur_wrestler->state_step++;
        return;
    }
    case 2:
        pair_follow(w, g_cur_opponent, nullptr, 2.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        w->pair_slot = -1;
        w->flags_hi &= 0xFFFFFFFFu;
        w->flags_lo &= ~flags_lo::PairLeader;
        anim_end_apply(w);
        if (wrestler_health_eff(w) < 49)
            wrestler_add_spirit(w, 3);
        if (w->move & 0x2)
            wrestler_settle_pose(w);
        else
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        return;
    default:
        return;
    }
}

// N64 0x800CD990: the attacker's lock-up pose and place, by its own flags78: the facing to turn to
// (s32 per slot at 0x800EB600), the frames to turn over (s16 per slot at 0x800EB620), the animation
// (mode 2) and the turn per frame; count_timer cleared. The defender's side is grapple_defender_anim
// (0x800CDC04), which reads this facing.
// - The facing starts as the angle from w's point_120 to o's, the offset from o's point_120 as
//   (0, distance, dz) from vec_xz_dist_angle, 6 frames.
// - flags78 0x400 the front lock-up (3722, 73.5), 0x40 the rear hold (3726, 53.5), 0x80 the corner
//   (3730, 72.1, o's facing turned half round), 0x100 the defender on the apron (3734, 76.0, the side
//   angle at 0x800E3C90 by o's ring_zone), 0x200 the attacker on the apron (3738, own facing, no slide:
//   step_vec x / z cleared), 0x40000 strong vs strong (3764, 80.0, 10 frames), 0x100000 the clash (3720).
// - Without 0x200: slides to the offset from o's point_120 at the facing turned half round, then moves
//   the position by pos - point_120.
void grapple_anim_attacker(Wrestler *w, Wrestler *o) {
    s8 slot = (s8)w->slot;
    struct {
        Vec3 off;   // dx, distance, dz: used as the offset (x cleared, z replaced by the flags)
        s32 angle;  // sp+28
    } rec;  // sp+16: vec_xz_dist_angle's out record
    vec_xz_dist_angle(&w->point_120, &o->point_120, &rec);
    u32 facing_at = A_LOCKUP_ATT_FACING + 4u * (u32)(s32)slot;  // s32 per slot: the attacker's lock-up facing
    u32 frames_at = A_LOCKUP_ATT_TURN_FRAMES + 2u * (u32)(s32)slot;  // s16 per slot: the attacker's turn frames
    mem_w32(facing_at, (u32)rec.angle);
    rec.off.x = 0.0f;  // stored as integer zero
    mem_w16(frames_at, 6);
    // ? The original keeps the animation in s2 and leaves it as the caller had it when no flag below
    // is set; 0 here.
    s32 anim = 0;
    if (w->flags78 & flags78::Lockup) {  // the front lock-up
        rec.off.z = 73.5f;
        anim = 3722;
    }
    if (w->flags78 & flags78::Rear) {  // the rear hold
        rec.off.z = 53.5f;
        anim = 3726;
    }
    if (w->flags78 & flags78::CornerSlumped) {  // in the corner: facing the opponent's facing turned half round
        mem_w32(facing_at, (u32)angle_add(o->facing, 2048));
        rec.off.z = 72.1f;  // 0x42903333
        anim = 3730;
    }
    if (w->flags78 & flags78::DefenderOnApron) {  // the defender on the apron: the side's angle by its ring_zone
        mem_w32(facing_at, mem_u32(A_SIDE_ANGLES + 4u * (u32)(s32)o->ring_zone));  // the side angles
        rec.off.z = 76.0f;
        anim = 3734;
    }
    if (w->flags78 & flags78::AttackerOnApron) {  // the attacker on the apron: keeps its facing, no slide
        mem_w32(facing_at, (u32)w->facing);
        anim = 3738;
        w->step_vec.x = 0.0f;  // stored as integer zero
        w->step_vec.z = 0.0f;
    }
    if (w->flags78 & flags78::LockupStruggle) {  // strong vs strong
        rec.off.z = 80.0f;
        anim = 3764;
        mem_w16(frames_at, 10);
    }
    u32 flags = w->flags78;
    if (flags & flags78::Clash)  // the clash
        anim = 3720;
    if (!(flags & flags78::AttackerOnApron)) {
        Vec3 target;  // sp+32
        point_at_offset(&o->point_120, &rec.off, angle_add(mem_s32(facing_at), 2048), &target);
        wrestler_slide_to(w, &target, mem_s16(frames_at));
        // The position moved by pos - point_120 (into the same stack record)
        vec_sub(&w->pos, &w->point_120, &rec.off);
        wrestler_translate(w, &rec.off);
    }
    s32 turn = angle_diff(mem_s32(facing_at), w->facing);
    w->turn_step = RV_DIV(turn, (s32)mem_s16(frames_at));  // the original traps on 0
    wrestler_set_anim(w, (s16)anim, 2);
    w->count_timer = 0;
}

// N64 0x800CDEE4: the frames of the lock-up struggle: 30 against an opponent with flags_lo 0x80000;
// else 60, 90 with w's flags78 0x2, 60 again with flags78 0x300.
s32 grapple_struggle_frames(Wrestler *w, Wrestler *o) {
    // ? The original also masks o->flags_hi with 0 (a 64-bit test of flags_hi:flags_lo); always false.
    if (o->flags_lo & flags_lo::FinisherMode)
        return 30;
    s32 frames = 60;
    if (w->flags78 & flags78::Strong)
        frames = 90;
    if (w->flags78 & flags78::AcrossRopes)
        frames = 60;
    return frames;
}

// N64 0x800CE6E4: one frame of a 6-frame scripted slide: while count_timer is under 6, moves by
// step_vec, turns by turn_step and counts, returning 0; after that sets the facing to `facing` and
// returns 1.
s32 scripted_slide_step(Wrestler *w, s32 facing) {
    if ((s16)w->count_timer >= 6) {
        w->facing = facing;
        return 1;
    }
    wrestler_translate(w, &w->step_vec);
    w->facing = angle_add(w->facing, w->turn_step);
    w->count_timer++;
    return 0;
}

// N64 0x800CF3A0: body of state 0x45 (grapple, the attacker's side of the lock-up), by state_step.
// - 0: clears flags_lo 0x07800000, grapple_anim_attacker, on to 1.
// - 1: the turn and slide into the lock-up for the frames at 0x800EB620; then the facing at 0x800EB600
//   and, for the clash (flags78 0x100000), on to 8; else the struggle frames, on to 2.
// - 2: grapple_timer with the d-pad word of the slot: 1 sets state_flags 0x2 and on to 3, 2 sets 0x1
//   and step 7, 3 sets 0x8 and step 10.
// - 3/4: the move input (lockup_input): 2 back to 2 clearing state_flags 0x2; 3 sets 0x4 and plays the
//   opponent's move animation; 0 with flags78 0x80 and move 0x100000 plays 3777 (on to 5), else step 6
//   with flags_lo 0x10000000.
// - 5: on to 6 at the animation's last frame.
// - 6: the move animation (mode 1 with flags78 0xC0, else 3), state 0x49 (attack move).
// - 7: follows the pair (unless flags78 0x380); at the animation's end clears pair_slot and flags_lo
//   0x40000000, then 4142 and step 9 with flags78 0x100, else wrestler_settle_pose.
// - 8: at the end, the move's stamp and hit, then 3727.
// - 9: at the end, wrestler_settle_pose.
// - 10: 3744, clears state_flags 0x8, on to 11.
// - 11: follows the pair; at the end flags78 0x40, the struggle frames, 3726, back to 2.
void state_45_lockup_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        // ? The original also ANDs flags_hi with 0xFFFFFFFF and stores it back.
        w->flags_lo &= ~flags_lo::ReversalState;
        grapple_anim_attacker(w, g_cur_opponent);
        w->state_step++;
        // fall through
    case 1: {
        Wrestler *o = g_cur_opponent;
        s8 slot = (s8)w->slot;
        s32 done;
        if ((s16)w->count_timer < mem_s16(A_LOCKUP_ATT_TURN_FRAMES + 2u * (u32)(s32)slot)) {  // the turn frames
            wrestler_translate(w, &w->step_vec);
            w->facing = angle_add(w->facing, w->turn_step);
            if (w->flags78 & flags78::Lockup)  // the front lock-up: kept in bounds against the opponent
                keep_in_bounds_pair(w, o, 4.0f, 0xFFFFE);
            w->count_timer++;
            done = 0;
        } else {
            w->facing = mem_s32(A_LOCKUP_ATT_FACING + 4u * (u32)(s32)slot);  // the lock-up facing
            if (w->flags78 & flags78::Clash)  // the clash
                w->state_step = 7;      // (8 after the increment below)
            else
                w->count_timer = (u16)grapple_struggle_frames(w, o);
            done = 1;
        }
        if (done)
            w->state_step++;
        break;
    }
    case 2: {
        // 0x800FAF78: the s8 input byte; 0x800FAF8E: the d-pad word, u16 per slot
        s16 timer_result = grapple_timer(w, g_cur_buttons, g_cur_pressed, mem_s8(A_CUR_IN_BYTE),
                                         A_DPAD_WORD + 2u * (u32)(s32)(s8)g_cur_slot);
        if (timer_result == 0)
            break;
        if (timer_result == 2) {
            w->state_step = 7;
            w->state_flags |= 0x1;
        } else if (timer_result < 3) {
            if (timer_result == 1) {
                w->state_flags |= 0x2;
                w->state_step++;
            }
        } else if (timer_result == 3) {
            w->state_step = 10;
            w->state_flags |= 0x8;
        }
        break;
    }
    case 3:
        w->state_step++;
        // fall through
    case 4: {
        s16 input_result = lockup_input(w, g_cur_opponent, mem_u16(A_DPAD_WORD + 2u * (u32)(s32)(s8)g_cur_slot));
        if (input_result != 0) {
            if (input_result == 2) {
                w->state_flags &= 0xFFFD;
                w->state_step -= 2;
            }
            if (input_result == 3) {
                w->state_flags |= 0x4;
                s16 anim = anim_style(g_cur_opponent, 1);
                wrestler_set_anim(w, anim, 1);
            }
            break;
        }
        if ((w->flags78 & flags78::CornerSlumped) && (w->move & 0x100000)) {
            // ? The original loads the 64-bit word at attrs+0x38, masks it with 0x10 and drops the result.
            (void)(mem_u32(w->attrs + 0x3C) & 0x10);
            wrestler_set_anim(w, 3777, 1);
            w->state_step++;
        } else {
            w->state_step = 6;
            // ? The original also ORs flags_hi with 0.
            w->flags_lo |= flags_lo::RunAgain;
        }
        break;
    }
    case 5:
        if (w->anim_frames_left == 1)
            w->state_step++;
        break;
    case 6:
        if (w->flags78 & (flags78::CornerSlumped | flags78::Rear)) {
            s16 anim = anim_style(w, 0);
            wrestler_set_anim(w, anim, 1);
        } else {
            s16 anim = anim_style(w, 0);
            wrestler_set_anim(w, anim, 3);
        }
        wrestler_set_state(w, state::MoveAttacker);  // attack move (0x49)
        break;
    case 7:
        if (!(w->flags78 & (flags78::CornerSlumped | flags78::AcrossRopes)))
            pair_follow(w, g_cur_opponent, nullptr, 1.0f, 0, 2);
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        w->pair_slot = -1;
        // ? The original also ANDs flags_hi with 0xFFFFFFFF.
        w->flags_lo &= ~flags_lo::PairLeader;
        if (w->flags78 & flags78::DefenderOnApron) {
            wrestler_set_anim(w, 4142, 3);
            w->state_step = 9;
        } else {
            wrestler_settle_pose(w);
        }
        break;
    case 8:
        if (w->anim_frames_left > 0)
            break;
        wrestler_set_generic_move(w, 0);
        apply_damage(w, g_cur_opponent, w);
        anim_end_apply(w);
        wrestler_set_anim(w, 3727, 1);
        break;
    case 9:
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        wrestler_settle_pose(w);
        break;
    case 10:
        wrestler_set_anim(w, 3744, 3);
        w->state_flags &= 0xFFF7;
        w->state_step++;
        break;
    case 11:
        pair_follow(w, g_cur_opponent, nullptr, 1.0f, 0, 2);
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        w->flags78 |= flags78::Rear;
        // grapple_struggle_frames inlined in the original (with the flags78 just set)
        w->count_timer = (u16)grapple_struggle_frames(w, g_cur_opponent);
        wrestler_set_anim(w, 3726, 1);
        w->state_step = 2;
        break;
    default:
        break;
    }
}

// N64 0x800CFA50: body of state 0x46 (grappled, the defender's side of the lock-up), by state_step;
// follows the attacker's state_flags.
// - 0: clears flags_lo 0x07800000, grapple_defender_anim, count_timer 0, on to 1.
// - 1: the reversal input; the turn (and, with the attacker's flags78 0x200, the slide) for the frames at
//   0x800EB628; then the facing at 0x800EB610, step 7 (+1) for the clash, on to 2.
// - 2: the reversal input; attacker's state_flags 0x1: its animation + 1 and step 7; 0x2: on to 3;
//   0x8: step 9.
// - 3/4: back to 2 while the attacker is in state 0x45 without state_flags 0x2; 0x4: the move (w to state
//   0x49, the attacker to 0x4A, the pair swapped: the reversal); the attacker's flags78 0x80 with move
//   0x100000: 3778, on to 5; else step 6 with flags_lo 0x10000000.
// - 5: on to 6 at the animation's last frame.
// - 6: the attacker's move animation, state 0x4A.
// - 7: follows the pair (unless the attacker's flags78 0x380); at the end state 0x2B now.
// - 8: at the end 3726, both clear flags_lo 0x07800000, wrestler_pair_set_state_move 0x45 / 0x46 (the roles
//   swapped), both at step 2, the struggle frames 90 / 60.
// - 9: 3745, on to 10.
// - 10: follows the pair; at the end 3727, back to 2.
void state_46_lockup_defender_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        // ? The original also ANDs flags_hi with 0xFFFFFFFF and stores it back.
        w->flags_lo &= ~flags_lo::ReversalState;
        grapple_defender_anim(w, g_cur_opponent);
        w->count_timer = 0;
        w->state_step++;
        // fall through
    case 1: {
        grapple_defender_input(w, g_cur_opponent, g_cur_pressed);
        Wrestler *o = g_cur_opponent;
        s8 slot = (s8)w->slot;
        w->count_timer++;
        s32 done;
        if (mem_s16(A_LOCKUP_DEF_TURN_FRAMES + 2u * (u32)(s32)slot) < (s16)w->count_timer) {  // the turn frames
            w->facing = mem_s32(A_LOCKUP_DEF_FACING + 4u * (u32)(s32)slot);  // the facing to reach
            if (o->flags78 & flags78::Clash)  // the clash
                w->state_step = 7;      // (8 after the increment below)
            done = 1;
        } else {
            if (o->flags78 & flags78::AttackerOnApron)  // the attacker on the apron: the slide
                wrestler_translate(w, &w->step_vec);
            w->facing = angle_add(w->facing, w->turn_step);
            done = 0;
        }
        if (done)
            w->state_step++;
        break;
    }
    case 2: {
        grapple_defender_input(w, g_cur_opponent, g_cur_pressed);
        Wrestler *o = g_cur_opponent;
        w->count_timer++;
        if (o->state_flags & 0x1) {
            wrestler_set_anim(w, (s16)(o->anim_id + 1), 1);
            w->state_step = 7;
        }
        if (g_cur_opponent->state_flags & 0x2)
            w->state_step++;
        if (g_cur_opponent->state_flags & 0x8)
            w->state_step = 9;
        break;
    }
    case 3:
        w->state_step++;
        // fall through
    case 4: {
        Wrestler *o = g_cur_opponent;
        if (o->state == state::LockupAttacker && !(o->state_flags & 0x2)) {  // the attacker still in grapple (0x45)
            w->state_step -= 2;
            break;
        }
        if (o->state_flags & 0x4) {
            s16 anim = anim_style(w, 0);
            wrestler_set_anim(w, anim, 1);
            wrestler_set_state(w, state::MoveAttacker);               // attack move (0x49)
            wrestler_set_state(g_cur_opponent, state::MoveDefender);  // receive move (0x4A)
            // ? The original also ORs flags_hi with 0 and ANDs the opponent's with 0xFFFFFFFF.
            w->flags_lo |= flags_lo::PairLeader;
            g_cur_opponent->flags_lo &= ~flags_lo::PairLeader;
            w->pair_slot = (s8)g_cur_opp_slot;
            g_cur_opponent->pair_slot = -1;
            g_cur_opponent->pair_other = (s8)g_cur_slot;
            w->flags78 = g_cur_opponent->flags78;
            break;
        }
        if ((o->flags78 & flags78::CornerSlumped) && (o->move & 0x100000)) {
            // ? The original loads the 64-bit word at the attacker's attrs+0x38, masks it with 0x10 and
            // drops the result.
            (void)(mem_u32(o->attrs + 0x3C) & 0x10);
            wrestler_set_anim(w, 3778, 1);
            w->state_step++;
        } else {
            w->state_step = 6;
            // ? The original also ORs flags_hi with 0.
            w->flags_lo |= flags_lo::RunAgain;
        }
        break;
    }
    case 5:
        if (w->anim_frames_left == 1)
            w->state_step++;
        break;
    case 6: {
        Wrestler *o = g_cur_opponent;
        if (o->flags78 & (flags78::CornerSlumped | flags78::Rear)) {
            s16 anim = anim_style(o, 1);
            wrestler_set_anim(w, anim, 1);
        } else {
            s16 anim = anim_style(o, 1);
            wrestler_set_anim(w, anim, 3);
        }
        wrestler_set_state(w, state::MoveDefender);  // receive move (0x4A)
        break;
    }
    case 7:
        if (!(g_cur_opponent->flags78 & (flags78::CornerSlumped | flags78::AcrossRopes)))
            pair_follow(w, g_cur_opponent, nullptr, 1.0f, 0, 2);
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // settle (0x2B)
        break;
    case 8: {
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        wrestler_set_anim(w, 3726, 1);
        Wrestler *o = g_cur_opponent;
        // ? The original also ANDs both flags_hi words with 0xFFFFFFFF.
        w->flags_lo &= ~flags_lo::ReversalState;
        o->flags_lo &= ~flags_lo::ReversalState;
        wrestler_pair_set_state_move(w, state::LockupAttacker, o, state::LockupDefender);  // w to grapple (0x45), the opponent to grappled (0x46)
        w = g_cur_wrestler;
        o = g_cur_opponent;
        w->state_step = 2;
        o->state_step = 2;
        o->count_timer = 0;
        u32 kept = o->flags78 & (flags78::Lockup | flags78::Strong);
        o->flags78 = kept;
        w->flags78 = kept | flags78::Rear;
        // grapple_struggle_frames' tail, inlined
        if (w->flags78 & flags78::Strong)
            w->count_timer = 90;
        else
            w->count_timer = 60;
        break;
    }
    case 9:
        wrestler_set_anim(w, 3745, 3);
        w->state_step++;
        break;
    case 10:
        pair_follow(w, g_cur_opponent, nullptr, 1.0f, 0, 2);
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        w->count_timer = 0;
        // ? The original also ANDs flags_hi with 0xFFFFFFFF.
        w->flags_lo &= ~flags_lo::ReversalState;
        wrestler_set_anim(w, 3727, 1);
        w->state_step = 2;
        break;
    default:
        break;
    }
}

// N64 0x800D0804: body of state 0x47 (the attacker's side of a test-of-strength push: spirit decides),
// by state_step. Every frame: flags_hi 0x10 and kept in bounds against the opponent (4.0).
// - 0: grapple_anim_attacker, move_stat_count(61), on to 1.
// - 1: the turn and slide for the frames at 0x800EB620; then the facing at 0x800EB600; the clash gives
//   step 7 (+1), else the struggle frames; on to 2.
// - 2: at the end 3766, the mash count reset, 30 frames, on to 3.
// - 3: counts presses; past the 30 frames state_flags 0x1. At the animation's end: with 0x1 set
//   (state_flags 0x2), unless the weaker one's (lower spirit) attrs word bit 0 is set, 0x4 (and 0x8
//   when w is the weaker): then 3769 (0x8) / 3768 and on to 4, else step 5; without 0x1 the animation
//   restarts.
// - 4: counts presses; on to 5 at the end.
// - 5: w's count against the opponent's: lower, state_flags 0x10, the opponent's move 132 and its
//   animation; else w's move 132, its animation and state 0x53 now.
void state_47_lockup_struggle_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    // ? The original also ORs flags_lo with 0.
    w->flags_hi |= flags_hi::Busy;
    keep_in_bounds_pair(w, g_cur_opponent, 4.0f, 0xFFFFE);
    w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        grapple_anim_attacker(w, g_cur_opponent);
        move_stat_count(w, 61);
        w->state_step++;
        // fall through
    case 1: {
        Wrestler *o = g_cur_opponent;
        s8 slot = (s8)w->slot;
        s32 done;
        if ((s16)w->count_timer < mem_s16(A_LOCKUP_ATT_TURN_FRAMES + 2u * (u32)(s32)slot)) {  // the turn frames
            wrestler_translate(w, &w->step_vec);
            w->facing = angle_add(w->facing, w->turn_step);
            if (w->flags78 & flags78::Lockup)
                keep_in_bounds_pair(w, o, 4.0f, 0xFFFFE);
            w->count_timer++;
            done = 0;
        } else {
            w->facing = mem_s32(A_LOCKUP_ATT_FACING + 4u * (u32)(s32)slot);  // the lock-up facing
            if (w->flags78 & flags78::Clash)
                w->state_step = 7;  // (8 after the increment below)
            else
                w->count_timer = (u16)grapple_struggle_frames(w, o);
            done = 1;
        }
        if (done)
            w->state_step++;
        break;
    }
    case 2:
        if (w->anim_frames_left > 0)
            break;
        wrestler_set_anim(w, 3766, 1);
        mash_count(w, 0, 0);
        w->count_timer = 30;
        w->state_step++;
        break;
    case 3: {
        mash_count(w, g_cur_pressed, 2);
        w->count_timer--;
        if ((s16)w->count_timer < 0)
            w->state_flags |= 0x1;
        if (w->anim_frames_left > 0)
            break;
        u16 flags = w->state_flags;
        if (!(flags & 0x1)) {
            wrestler_restart_anim(w, w->anim_id, 1);
            break;
        }
        w->state_flags = flags | 0x2;
        Wrestler *o = g_cur_opponent;
        Wrestler *weaker = o;
        if (w->spirit < o->spirit)
            weaker = w;
        // The 64-bit attrs word at +0x38 masked with 1 (the high word is masked with 0)
        if (!(mem_u32(weaker->attrs + 0x3C) & 0x1)) {
            w->state_flags = flags | 0x6;
            if (weaker == w)
                w->state_flags = flags | 0xE;
        }
        if (w->state_flags & 0x4) {
            wrestler_set_anim(w, (w->state_flags & 0x8) ? 3769 : 3768, 1);
            w->state_step++;
        } else {
            w->state_step = 5;
        }
        break;
    }
    case 4:
        mash_count(w, g_cur_pressed, 2);
        if (w->anim_frames_left > 0)
            break;
        w->state_step++;
        break;
    case 5: {
        s16 mine = (s16)mash_count(w, 0, 3);
        s16 theirs = (s16)mash_count(g_cur_opponent, 0, 3);
        if (mine < theirs) {
            w->state_flags |= 0x10;
            move_use_count(g_cur_opponent);
            wrestler_start_move(g_cur_opponent, (s8)g_cur_opp_slot, 132);
            s16 anim = anim_style(g_cur_opponent, 1);
            wrestler_set_anim(g_cur_wrestler, anim, 1);
        } else {
            move_use_count(w);
            wrestler_start_move(w, (s8)g_cur_slot, 132);
            s16 anim = anim_style(w, 0);
            wrestler_set_anim(w, anim, 1);
            wrestler_set_state_now(w, state::CarryMoveAttacker);  // floor grapple attacker (0x53)
        }
        break;
    }
    default:
        break;
    }
}

// N64 0x800D0C68: body of state 0x48 (the defender's side of state 0x47's push), by state_step; follows
// the attacker's state_flags. Every frame: flags_hi 0x10 and kept in bounds against the opponent (4.0).
// - 0: grapple_defender_anim, move_stat_count(61), count_timer 0, on to 1.
// - 1: the turn (and the slide with the attacker's flags78 0x200) for the frames at 0x800EB628; then the
//   facing at 0x800EB610, step 7 (+1) for the clash, on to 2.
// - 2: at the end 3767, the mash count reset, on to 3.
// - 3: counts presses; the attacker's state_flags 0x2: with 0x4, 3769 (no 0x8) / 3768 and on to 4, else
//   step 5; without 0x2 the animation restarts at its end.
// - 4: counts presses; on to 5 at the end.
// - 5: the attacker's state_flags 0x10 (w won): w's move animation, w to 0x53 and the attacker to 0x54,
//   the pair swapped; else the attacker's move animation and state 0x54 now.
void state_48_lockup_struggle_defender_body() {
    Wrestler *w = g_cur_wrestler;
    // ? The original also ORs flags_lo with 0.
    w->flags_hi |= flags_hi::Busy;
    keep_in_bounds_pair(w, g_cur_opponent, 4.0f, 0xFFFFE);
    w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        grapple_defender_anim(w, g_cur_opponent);
        move_stat_count(w, 61);
        w->count_timer = 0;
        w->state_step++;
        // fall through
    case 1: {
        Wrestler *o = g_cur_opponent;
        s8 slot = (s8)w->slot;
        w->count_timer++;
        s32 done;
        if (mem_s16(A_LOCKUP_DEF_TURN_FRAMES + 2u * (u32)(s32)slot) < (s16)w->count_timer) {  // the turn frames
            w->facing = mem_s32(A_LOCKUP_DEF_FACING + 4u * (u32)(s32)slot);  // the facing to reach
            if (o->flags78 & flags78::Clash)
                w->state_step = 7;  // (8 after the increment below)
            done = 1;
        } else {
            if (o->flags78 & flags78::AttackerOnApron)
                wrestler_translate(w, &w->step_vec);
            w->facing = angle_add(w->facing, w->turn_step);
            done = 0;
        }
        if (done)
            w->state_step++;
        break;
    }
    case 2:
        if (w->anim_frames_left > 0)
            break;
        wrestler_set_anim(w, 3767, 1);
        mash_count(w, 0, 0);
        w->state_step++;
        break;
    case 3: {
        mash_count(w, g_cur_pressed, 2);
        u16 attacker_flags = g_cur_opponent->state_flags;
        if (attacker_flags & 0x2) {
            if (attacker_flags & 0x4) {
                wrestler_set_anim(w, (attacker_flags & 0x8) ? 3768 : 3769, 1);
                w->state_step++;
            } else {
                w->state_step = 5;
            }
            break;
        }
        if (w->anim_frames_left > 0)
            break;
        wrestler_restart_anim(w, w->anim_id, 1);
        break;
    }
    case 4:
        mash_count(w, g_cur_pressed, 2);
        if (w->anim_frames_left > 0)
            break;
        w->state_step++;
        break;
    case 5: {
        Wrestler *o = g_cur_opponent;
        if (o->state_flags & 0x10) {  // the attacker lost the push: w takes the move
            s16 anim = anim_style(w, 0);
            wrestler_set_anim(w, anim, 1);
            wrestler_set_state(w, state::CarryMoveAttacker);               // floor grapple attacker (0x53)
            wrestler_set_state(g_cur_opponent, state::CarryMoveDefender);  // chain received (0x54)
            // ? The original also ORs flags_hi with 0 and ANDs the opponent's with 0xFFFFFFFF.
            w->flags_lo |= flags_lo::PairLeader;
            g_cur_opponent->flags_lo &= (u32)~flags_lo::PairLeader;
            w->pair_slot = (s8)g_cur_opp_slot;
            g_cur_opponent->pair_slot = -1;
            g_cur_opponent->pair_other = (s8)g_cur_slot;
        } else {
            s16 anim = anim_style(o, 1);
            wrestler_set_anim(g_cur_wrestler, anim, 1);
            wrestler_set_state_now(g_cur_wrestler, state::CarryMoveDefender);  // chain received (0x54)
        }
        break;
    }
    default:
        break;
    }
}

// N64 0x800D1724: the defender's side of a walking move (the attacker carries or walks the defender): sets
// flags_hi 0x10 every frame, takes the opponent's move animation and keeps the pair in bounds until the
// opponent's state_flags say the move hits, then plays the hit and the aftermath.
// - Step 0: animation anim_style(opponent, 1) (mode 2); +0x46 = the opponent's move byte +0x3A4 (s8).
// - Step 1: keep_in_bounds_pair(1.0, 2) unless the opponent's state_flags has 0x40; opponent state_flags 0x8:
//   the opponent's flags_lo loses 0x40000000, this wrestler's gains it, the pair link moves to this wrestler
//   (opponent +0x362 = -1, own +0x362 = g_cur_opp_slot), animation anim_style(self, 0) (mode 1) and
//   state 73. Otherwise, at the animation's end, restart anim_style(opponent, 1) (mode 3), step 2.
// - Step 2: restart the opponent's move animation (mode 0) at its end; the bounds check: opponent move 0x1000
//   uses nearest_corner (corner post in reach of the body point the opponent's move byte +0x39A picks,
//   0x40000 only) and flags the opponent's state_flags 0x1 when it is this wrestler's dir; otherwise the walls
//   keep_in_bounds_pair hits, with move 0x40000, against the opponent's dir mask (u16 per dir at 0x800E3CD0).
//   Opponent state_flags 0x2: animation anim_style(opponent, 3) (mode 3), step 3.
// - Step 3: pair_follow (4.0, joints 2) unless byte +0x374 is 1; apply_damage on the last frame; at the end
//   anim_end_apply, wrestler_settle_pose and move_aftermath_check(opponent, self, 2) with +0x46 kept.
void state_4E_move_follow_up_defender_body() {
    Wrestler *w = g_cur_wrestler;
    Wrestler *o;
    w->flags_hi |= flags_hi::Busy;  // the 64-bit flags |= 0x10_00000000
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(g_cur_wrestler, (s16)anim_style(g_cur_opponent, 1), 2);
        g_cur_wrestler->move_link_param = (s16)(s8)g_cur_opponent->move_params[0x18];  // opponent +0x3A4, lbu then sign-extended
        g_cur_wrestler->state_step++;
        // fall through
    case 1:
        o = g_cur_opponent;
        if ((o->state_flags & 0x40) == 0)
            keep_in_bounds_pair(g_cur_wrestler, o, 1.0f, 2);
        o = g_cur_opponent;
        if ((o->state_flags & 0x8) != 0) {
            // The move passes to this wrestler: the flag and the pair link change hands.
            o->flags_lo &= (u32)~flags_lo::PairLeader;  // flags_hi &= 0xFFFFFFFF (no change)
            g_cur_wrestler->flags_lo |= flags_lo::PairLeader;
            o->pair_slot = -1;  // +0x362
            g_cur_wrestler->pair_slot = (s8)g_cur_opp_slot;
            wrestler_set_anim(g_cur_wrestler, (s16)anim_style(g_cur_wrestler, 0), 1);
            wrestler_set_state(g_cur_wrestler, state::MoveAttacker);  // 0x49
            return;
        }
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_restart_anim(g_cur_wrestler, (s16)anim_style(o, 1), 3);
        g_cur_wrestler->state_step++;
        return;
    case 2: {
        if (w->anim_frames_left <= 0)
            wrestler_restart_anim(g_cur_wrestler, (s16)anim_style(g_cur_opponent, 1), 0);
        o = g_cur_opponent;
        u32 move = o->move;  // +0x3AC
        if ((move & 0x1000) != 0) {
            if ((move & 0x40000) != 0) {
                // ? the body point index is the opponent's signed move byte +0x39A, not range-checked by the
                // original; points are 16 bytes apart from +0x5C (1 is point_120)
                s8 point = (s8)o->move_params[0x0E];
                Wrestler *self = g_cur_wrestler;
                s16 corner = (s16)nearest_corner(self, (const Vec3 *)((u8 *)self + 0x5C + 16 * (s32)point), 1);
                if (corner != ring_corner::None && corner == g_cur_wrestler->dir)
                    g_cur_opponent->state_flags |= 0x1;
                o = g_cur_opponent;
            }
            if ((o->state_flags & 0x40) == 0)
                keep_in_bounds_pair(g_cur_wrestler, o, 1.0f, 2);
            o = g_cur_opponent;
        } else {
            u32 hit = keep_in_bounds_pair(g_cur_wrestler, o, 1.0f, 2);
            if ((hit & 0xFFFF) != 0) {
                o = g_cur_opponent;
                // the walls hit, against the opponent's dir mask (u16 per dir at 0x800E3CD0)
                if ((o->move & 0x40000) != 0 && (mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)o->dir) & hit) != 0)
                    o->state_flags |= 0x1;
            } else {
                o = g_cur_opponent;
            }
        }
        if ((o->state_flags & 0x2) == 0)
            return;
        wrestler_set_anim(g_cur_wrestler, (s16)anim_style(o, 3), 3);
        g_cur_wrestler->state_step++;
        return;
    }
    case 3: {
        if (w->anim_player[0x374 - 0x368] != 1)  // byte +0x374
            pair_follow(w, g_cur_opponent, nullptr, 4.0f, 0, 2);
        if (g_cur_wrestler->anim_frames_left == 1)
            apply_damage(g_cur_opponent, g_cur_opponent, g_cur_wrestler);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        u16 kept = (u16)g_cur_wrestler->move_link_param;  // +0x46 survives move_aftermath_check
        move_aftermath_check(g_cur_opponent, g_cur_wrestler, 2);
        wf<u16>(g_cur_wrestler, 0x46) = kept;
        return;
    }
    default:
        return;
    }
}

// N64 0x800D1F50: the attacker's grapple of a wrestler on the apron: move 0x58 (0x59 with flags78 0x40), its
// animation, the turn into place over the per-slot frame count, then the move and its hit; when the move
// ends without move_chain_check, the pair link and flags_lo 0x40000000 are cleared and the state is 43 at once.
// - Step 0: grapple_anim_attacker, wrestler_start_move, animation anim_style(self, 0) (mode 2),
//   move_stat_count(self, 0).
// - Step 1: until count_timer reaches the s16 per slot at 0x800EB620: step by step_vec, turn by turn_step,
//   keep_in_bounds_pair(4.0, 0xFFFFE) with flags78 0x400, count_timer + 1. Then the facing becomes the s32 per
//   slot at 0x800EB600 and either step 7 (flags78 0x100000; the step increment then makes it 8) or count_timer
//   = grapple_struggle_frames; step + 1.
// - Step 2: pair_follow; apply_damage on the last frame; at the end the release unless move_chain_check.
void state_8B_running_grapple_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        grapple_anim_attacker(w, g_cur_opponent);
        Wrestler *self = g_cur_wrestler;
        wrestler_start_move(self, (s8)g_cur_slot, (s16)((self->flags78 & flags78::Rear) != 0 ? 0x59 : 0x58));
        wrestler_set_anim(g_cur_wrestler, (s16)anim_style(g_cur_wrestler, 0), 2);
        move_stat_count(g_cur_wrestler, 0);
        g_cur_wrestler->state_step++;
    }
        // fall through
    case 1: {
        Wrestler *self = g_cur_wrestler;
        s8 slot = (s8)self->slot;
        Wrestler *o = g_cur_opponent;
        s32 advance;
        if ((s16)self->count_timer < mem_s16(A_LOCKUP_ATT_TURN_FRAMES + 2u * (u32)(s32)slot)) {  // turn frames per slot
            wrestler_translate(self, &self->step_vec);
            self->facing = angle_add(self->facing, self->turn_step);
            if ((self->flags78 & flags78::Lockup) != 0)
                keep_in_bounds_pair(self, o, 4.0f, 0xFFFFE);
            self->count_timer++;
            advance = 0;
        } else {
            self->facing = mem_s32(A_LOCKUP_ATT_FACING + 4u * (u32)(s32)slot);  // the lock-up facing per slot
            if ((self->flags78 & flags78::Clash) != 0)
                self->state_step = 7;  // ? then incremented below: the step becomes 8
            else
                self->count_timer = (u16)grapple_struggle_frames(self, o);
            advance = 1;
        }
        if (advance != 0)
            g_cur_wrestler->state_step++;
        return;
    }
    case 2:
        pair_follow(w, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left == 1)
            apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_opponent);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        if ((u8)move_chain_check(g_cur_wrestler, g_cur_opponent) != 0)
            return;
        g_cur_wrestler->pair_slot = -1;  // +0x362
        g_cur_wrestler->flags_lo &= (u32)~flags_lo::PairLeader;  // flags_hi &= 0xFFFFFFFF (no change)
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x2B
        return;
    default:
        return;
    }
}

// N64 0x800D21E0: the defender's side of the apron grapple (state_8B_running_grapple_attacker_body): the opponent's move
// animation, the turn into place, then the attacker's move to its end and the aftermath.
// - Step 0: grapple_defender_anim, count_timer = 0, animation anim_style(opponent, 1) (mode 2).
// - Step 1: count_timer + 1; past the s16 per slot at 0x800EB628 the facing becomes the s32 per slot at
//   0x800EB610 and the step goes on (to 8 when the opponent's flags78 has 0x100000: set to 7, then + 1);
//   before that it steps by step_vec (opponent flags78 0x200 only) and turns by turn_step.
// - Step 2: pair_follow; at the end anim_end_apply, wrestler_settle_pose, move_aftermath_check(opponent,
//   self, 2).
void state_8C_running_grapple_defender_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        grapple_defender_anim(w, g_cur_opponent);
        g_cur_wrestler->count_timer = 0;
        wrestler_set_anim(g_cur_wrestler, (s16)anim_style(g_cur_opponent, 1), 2);
        g_cur_wrestler->state_step++;
        // fall through
    case 1: {
        Wrestler *self = g_cur_wrestler;
        Wrestler *o = g_cur_opponent;
        u16 frames = (u16)(self->count_timer + 1);
        s8 slot = (s8)self->slot;
        self->count_timer = frames;
        s32 advance;
        if (mem_s16(A_LOCKUP_DEF_TURN_FRAMES + 2u * (u32)(s32)slot) < (s16)frames) {  // turn frames per slot
            self->facing = mem_s32(A_LOCKUP_DEF_FACING + 4u * (u32)(s32)slot);  // the defender's facing per slot
            if ((o->flags78 & flags78::Clash) != 0)
                self->state_step = 7;  // ? then incremented below: the step becomes 8
            advance = 1;
        } else {
            if ((o->flags78 & flags78::AttackerOnApron) != 0)
                wrestler_translate(self, &self->step_vec);
            self->facing = angle_add(self->facing, self->turn_step);
            advance = 0;
        }
        if (advance != 0)
            g_cur_wrestler->state_step++;
        return;
    }
    case 2:
        pair_follow(w, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        move_aftermath_check(g_cur_opponent, g_cur_wrestler, 2);
        return;
    default:
        return;
    }
}

// N64 0x800D2638: wrestler_push_apart(w, speed, turn, -1, 1): pushes w out of the wrestlers it overlaps with
// the given direction mask and divisor, mode 1; returns the nearest overlapped slot or -1.
s8 wrestler_move_step_b(Wrestler *w, u16 turn, f32 speed) {
    return (s8)wrestler_push_apart(w, speed, (s32)turn, -1, 1);
}

// N64 0x800D33C4: the ring corner (0-3) whose post is within a reach of a point, or -1.
// - The reach is picked by `size`: 0 43.84, 1 56.57, 2 73.54, 3 98.99.
// - The point is `point`, or the wrestler's point_120 when it is null.
// - The corners are the (x, z) pairs at 0x800E3C50 (8 bytes each); the test is point_in_reach (x / z).
s32 nearest_corner(Wrestler *w, const Vec3 *point, s16 size) {
    f32 reach;  // f20
    switch (size) {
    case 0: reach = 43.84062194824219f; break;  // 0x422F5CCC
    case 1: reach = 56.56854248046875f; break;  // 0x42624630
    case 2: reach = 73.53910827636719f; break;  // 0x42931406
    case 3: reach = 98.99494934082031f; break;  // 0x42C5FD6A
    default:
        // the original leaves f20 as the caller's value for any other size; unreachable: every caller
        // (all nine jal sites in the overlay) passes a constant 0..3
        RV_UNDECOMPILED("nearest_corner: size outside 0..3 uses the caller's f20 as the reach");
    }
    Vec3 at;  // sp+16 (the original copies 16 bytes: the Vec3 and the word after it, which point_in_reach does not read)
    if (point == nullptr)
        at = w->point_120;
    else
        at = *point;
    for (s16 i = 0; i < 4; i++) {
        Vec3 corner;  // sp+32
        corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)i);
        corner.y = 0.0f;  // ? the original leaves y (sp+36) unwritten; point_in_reach reads only x and z
        corner.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)(s32)i);
        if ((u8)point_in_reach(&corner, &at, reach, nullptr) != 0)
            return i;
    }
    return -1;
}

// N64 0x800D3650: the eight-way direction (0-7) from one point to another: vec_xz_dist_angle's angle (4096 a
// turn) plus 0x1100, divided by 512 (truncating), & 7.
s32 dir8_to(Vec3 *from, Vec3 *to) {
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;
    } toward;  // sp+16: vec_xz_dist_angle's out record
    vec_xz_dist_angle(from, to, &toward);
    return ((toward.angle + 4352) / 512) & 7;
}

// N64 0x800D36B4: out = b - a, componentwise, written x, z, y.
void vec_sub(const Vec3 *a, const Vec3 *b, Vec3 *out) {
    out->x = b->x - a->x;
    out->z = b->z - a->z;
    out->y = b->y - a->y;
}

// N64 0x800D3744: the length and angle (4096 a turn, truncated) of the x / z vector (x, z).
void vec_to_polar(f32 x, f32 z, f32 *length, s32 *angle) {
    *length = sqrtf_n64(x * x + z * z);
    *angle = (s32)((f64)atan2f_n64(x, z) * 651.8986469044033);  // 0x800E6B88: 4096 / 2pi
}

// N64 0x800D3838: out.x / out.z = (to - from) per frame: the x / z difference, divided by `frames` when it is
// not 0; out.y is not written.
void vec_xz_step(const Vec3 *from, const Vec3 *to, s16 frames, Vec3 *out) {
    out->x = to->x - from->x;
    out->z = to->z - from->z;
    if (frames != 0) {
        f32 n = (f32)(s32)frames;
        f32 x = out->x / n;
        f32 z = out->z / n;
        out->x = x;
        out->z = z;
    }
}

// N64 0x800D3890: the x / z distance from `from` to `to`, returned; when `out` is not null it gets the record
// {dx, distance, dz, angle (s32, 4096 a turn, truncated)}.
f32 vec_xz_dist_angle(Vec3 *from, Vec3 *to, void *out) {
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;
    } record;  // sp+16
    f32 dx = to->x - from->x;
    record.dx = dx;
    f32 dz = to->z - from->z;
    record.dz = dz;
    record.distance = sqrtf_n64(dx * dx + dz * dz);
    record.angle = (s32)((f64)atan2f_n64(dx, dz) * 651.8986469044033);  // 0x800E6B98: 4096 / 2pi
    if (out != nullptr)
        std::memcpy(out, &record, 16);
    return record.distance;
}

// N64 0x800D3940: the 12-bit x/z angle from `from` to `to`. The distance is computed too (sqrtf) but only
// kept in a stack record that is never read; the angle is what is left in v0.
// - dx = to.x - from.x, dz = to.z - from.z; distance = sqrt(dx*dx + dz*dz) (f32).
// - angle = atan2(dx, dz) in radians, times 4096 / (2*pi) in f64, truncated toward zero.
s32 angle_to(const Vec3 *from, const Vec3 *to) {
    f32 dx = to->x - from->x;
    f32 dz = to->z - from->z;
    f32 dx_squared = dx * dx;
    f32 distance = sqrtf_n64(dx_squared + dz * dz);
    (void)distance;  // stored at sp+20 with dx / dz / angle; the record is not used
    f32 radians = atan2f_n64(dx, dz);  // atan2 (No Mercy's atan2f_n64)
    return (s32)((f64)radians * 651.8986469044033);  // f64 at 0x800E6BA0
}

// N64 0x800D39C4: distance and 12-bit angle in the x/y plane from `from` to `to`. Returns the distance;
// when `out` is not null, writes the 16-byte record {dx, dy, distance, angle} there.
// - dx = to.x - from.x, dy = to.y - from.y; distance = sqrt(dx*dx + dy*dy) (f32).
// - angle = atan2(dx, dy) times 4096 / (2*pi) in f64, truncated.
f32 vec_xy_dist_angle(Vec3 *from, Vec3 *to, void *out) {
    struct {
        f32 dx;
        f32 dy;
        f32 distance;
        s32 angle;
    } rec;  // sp+16
    f32 dx = to->x - from->x;
    rec.dx = dx;
    f32 dy = to->y - from->y;
    f32 dx_squared = dx * dx;
    rec.dy = dy;
    rec.distance = sqrtf_n64(dx_squared + dy * dy);
    f32 radians = atan2f_n64(dx, dy);  // atan2 (No Mercy's atan2f_n64)
    rec.angle = (s32)((f64)radians * 651.8986469044033);  // f64 at 0x800E6BA8
    if (out)
        std::memcpy(out, &rec, 16);  // four word copies
    return rec.distance;
}

// N64 0x800D3A74: distance and 12-bit angle in the y/z plane from `from` to `to`. Returns the distance;
// when `out` is not null, writes the 16-byte record {distance, dy, dz, angle} there (all of `from` / `to`
// is read before `out` is written, so `out` may be `to`).
// - dz = to.z - from.z, dy = to.y - from.y; distance = sqrt(dy*dy + dz*dz) (f32).
// - angle = atan2(dy, dz) times 4096 / (2*pi) in f64, truncated.
f32 vec_yz_dist_angle(Vec3 *from, Vec3 *to, void *out) {
    struct {
        f32 distance;
        f32 dy;
        f32 dz;
        s32 angle;
    } rec;  // sp+16
    f32 dz = to->z - from->z;
    rec.dz = dz;
    f32 dy = to->y - from->y;
    f32 dz_squared = dz * dz;
    rec.dy = dy;
    f32 dy_squared = dy * dy;
    rec.distance = sqrtf_n64(dy_squared + dz_squared);
    f32 radians = atan2f_n64(dy, dz);  // atan2 (No Mercy's atan2f_n64)
    rec.angle = (s32)((f64)radians * 651.8986469044033);  // f64 at 0x800E6BB0
    if (out)
        std::memcpy(out, &rec, 16);  // four word copies
    return rec.distance;
}

// N64 0x800D3B24: whether `to` is within `reach` of `from` in the x/z plane (distance <= reach; 0 for a
// NaN distance). When `out` is not null, writes the 16-byte record {dx, distance, dz, angle} there (the
// same record as vec_xz_dist_angle's).
// - dx = to.x - from.x, dz = to.z - from.z; distance = sqrt(dx*dx + dz*dz) (f32).
// - angle = atan2(dx, dz) times 4096 / (2*pi) in f64, truncated.
u8 point_in_reach(const Vec3 *from, const Vec3 *to, f32 reach, void *out) {
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;
    } rec;  // sp+16
    f32 dx = to->x - from->x;
    rec.dx = dx;
    f32 dz = to->z - from->z;
    f32 dx_squared = dx * dx;
    rec.dz = dz;
    rec.distance = sqrtf_n64(dx_squared + dz * dz);
    f32 radians = atan2f_n64(dx, dz);  // atan2 (No Mercy's atan2f_n64)
    rec.angle = (s32)((f64)radians * 651.8986469044033);  // f64 at 0x800E6BB8
    if (out)
        std::memcpy(out, &rec, 16);  // four word copies
    return rec.distance <= reach ? 1 : 0;  // c.le.s
}

// N64 0x800D3BF8: whether `to` is within `reach` of `from` in the x/y plane (distance <= reach; 0 for a
// NaN distance). When `out` is not null, writes the 16-byte record {dx, dy, distance, angle} there (the
// same record as vec_xy_dist_angle's).
// - dx = to.x - from.x, dy = to.y - from.y; distance = sqrt(dx*dx + dy*dy) (f32).
// - angle = atan2(dx, dy) times 4096 / (2*pi) in f64, truncated.
u8 point_in_reach_xy(const Vec3 *from, const Vec3 *to, f32 reach, void *out) {
    struct {
        f32 dx;
        f32 dy;
        f32 distance;
        s32 angle;
    } rec;  // sp+16
    f32 dx = to->x - from->x;
    rec.dx = dx;
    f32 dy = to->y - from->y;
    f32 dx_squared = dx * dx;
    rec.dy = dy;
    rec.distance = sqrtf_n64(dx_squared + dy * dy);
    f32 radians = atan2f_n64(dx, dy);  // atan2 (No Mercy's atan2f_n64)
    rec.angle = (s32)((f64)radians * 651.8986469044033);  // f64 at 0x800E6BC0
    if (out)
        std::memcpy(out, &rec, 16);  // four word copies
    return rec.distance <= reach ? 1 : 0;  // c.le.s
}

// N64 0x800D4028: the three blend weights for a parameter t (used by ground_approach_step):
// out[0] = (1 - t)^2 / 2, out[1] = (1 - t) * t + 1/2, out[2] = t^2 / 2 (quadratic B-spline weights,
// despite the name). Mostly f64: only t*t is squared in f32 before widening.
void quadratic_bspline_weights(f32 t, f32 *out) {
    f64 t_double = (f64)t;
    f64 rest = 1.0 - t_double;         // f64 at 0x800E6C00
    f64 rest_squared = rest * rest;
    f32 t_squared = t * t;             // mul.s
    f64 middle = rest * t_double;
    f64 last = (f64)t_squared * 0.5;   // f64 at 0x800E6C08
    rest_squared = rest_squared * 0.5;
    middle = middle + 0.5;
    out[0] = (f32)rest_squared;
    out[1] = (f32)middle;
    out[2] = (f32)last;
}

// N64 0x800D4270: forgets the current animation (anim_id = -1), so the next wrestler_set_anim starts its
// animation even when it is the same one.
void wrestler_anim_invalidate(Wrestler *w) {
    w->anim_id = -1;
}

// N64 0x800D43DC: poses all four wrestlers' models for this frame and advances their animations (the
// name, from World Tour's match, does not describe it).
// - A slot whose +0x02 is -1 (no wrestler in it) is skipped.
// - The head-look lean (s32 x3 per slot at 0x800EB688) is updated by head_look_update; model_animate gets
//   its N64 address when head_look_update returns non-zero (low byte), else 0.
// - Animation ended (anim_frames_left <= 0): without anim_player byte +0x36D, the last frame is posed again
//   and nothing advances; with it, the animation restarts (anim_id -1, then wrestler_set_anim with the
//   same id, mode 0).
// - model_animate with the slot, anim_id, anim_frame, the position, the lean and the slot's posing mode
//   (the low byte of the s32 at 0x800EB6B8, No Mercy's g_anim_mode, read as s8).
// - Then, while frames are left: anim_frame + 1, anim_frames_left - 1.
void wrestlers_animate() {
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)  // no wrestler in this slot
            continue;
        u32 lean_addr = 0x800EB688u + 12u * (u32)(s32)i;  // f32 x3 per slot: the head-look lean
        // head_look_update takes a host Vec3: copy the lean in and back out.
        Vec3 lean;
        lean.x = mem_f32(lean_addr + 0);
        lean.y = mem_f32(lean_addr + 4);
        lean.z = mem_f32(lean_addr + 8);
        s32 looked = head_look_update((s8)i, &lean);
        mem_wf32(lean_addr + 0, lean.x);
        mem_wf32(lean_addr + 4, lean.y);
        mem_wf32(lean_addr + 8, lean.z);
        u32 lean_arg = ((u8)looked != 0) ? lean_addr : 0;  // the low byte tested (sll 24)
        if (w->anim_frames_left <= 0) {
            if (w->anim_player[5] == 0) {  // +0x36D: ? no loop / restart
                model_animate((s8)w->slot, w->anim_id, w->anim_frame, &w->pos, (s32)lean_arg,
                              mem_s8(A_ANIM_MODE + 4u * (u32)(s32)i + 3));  // posing mode, low byte
                continue;
            }
            s16 anim = w->anim_id;
            w->anim_id = -1;
            wrestler_set_anim(w, anim, 0);
        }
        model_animate((s8)w->slot, w->anim_id, w->anim_frame, &w->pos, (s32)lean_arg,
                      mem_s8(A_ANIM_MODE + 4u * (u32)(s32)i + 3));  // posing mode, low byte
        if (w->anim_frames_left > 0) {
            w->anim_frame = (s16)(w->anim_frame + 1);
            w->anim_frames_left = (s16)(w->anim_frames_left - 1);
        }
    }
}

// N64 0x800D4AD0: this frame's animation side effects: end_pose from the animation player (+0x36F), the
// facing turned by the player's yaw delta (+0x368, s32), then the location change
// (anim_end_height).
void anim_end_apply(Wrestler *w) {
    w->end_pose = w->anim_player[7];  // +0x36F
    // lw of anim_player +0..3 (a byte array kept in N64 order): big-endian word.
    u32 turn = (u32)w->anim_player[0] << 24 | (u32)w->anim_player[1] << 16 |
               (u32)w->anim_player[2] << 8 | w->anim_player[3];
    w->facing = angle_add(w->facing, (s32)turn);
    anim_end_height(w);
}

// N64 0x800D4B10: applies the location the animation player asks for (+0x36E): clears flags_lo 0x1C0 and
// sets one of its bits with the matching height (pos.y).
// - 1: flags_lo 0x40, pos.y 90.
// - 2: flags_lo 0x100, pos.y 0.
// - 3: flags_lo 0x80, pos.y 90.
// - Anything else: nothing. (flags_hi is read, ANDed with -1, ORed with 0 and written back unchanged:
//   the flags are handled as one 64-bit word.)
void anim_end_height(Wrestler *w) {
    switch (w->anim_player[6]) {  // +0x36E
    case 1:
        w->flags_lo = (w->flags_lo & ~(u32)flags_lo::AnyPlace) | flags_lo::InRing;
        w->pos.y = 90.0f;
        break;
    case 2:
        w->pos.y = 0.0f;
        w->flags_lo = (w->flags_lo & ~(u32)flags_lo::AnyPlace) | flags_lo::OnFloor;
        break;
    case 3:
        w->flags_lo = (w->flags_lo & ~(u32)flags_lo::AnyPlace) | flags_lo::OnApron;
        w->pos.y = 90.0f;
        break;
    default:
        break;
    }
}

// N64 0x800D4BFC: sets the location bits of flags_lo (mask 0x1C0) from the byte at +0x36E: 1 gives
// 0x40, 2 gives 0x100, 3 gives 0x80; any other value leaves the flags alone.
void anim_end_location(Wrestler *w) {
    switch (w->anim_player[6]) {  // ? byte +0x36E (inside anim_player), read as a u8
    case 1:
        w->flags_lo = (w->flags_lo & ~(u32)flags_lo::AnyPlace) | flags_lo::InRing;
        break;
    case 2:
        w->flags_lo = (w->flags_lo & ~(u32)flags_lo::AnyPlace) | flags_lo::OnFloor;
        break;
    case 3:
        w->flags_lo = (w->flags_lo & ~(u32)flags_lo::AnyPlace) | flags_lo::OnApron;
        break;
    default:
        break;
    }
    // The asm also rewrites flags_hi unchanged (the high half of the 64-bit and / or).
}

// N64 0x800D4D44: the base (idle / walk / run ...) animation id of kind `kind` for w, picked by the
// wrestler's attrs record flags (the body-type variant), the flag words and, for kinds 0 and 1, the
// ring region and the value `value_bits` (an f32 passed in a2, compared with 350 / 355). Returns 0 for a kind
// outside 0..12.
// - The variant (s1) is the highest of the attrs record's flags (+0x3C) 0x04 .. 0x100 that is set: 0 .. 6.
// - Kinds 2..8: the variant's entry of the s16 tables 0x800E3EA0 .. 0x800E3F00 (16 bytes apart).
// - Kinds 0 / 1: flags_hi 0x10000 gives 4108 / 4107 (flags_hi 0x20000) or 4100 / 4099; else, without
//   flags_lo 0x01, a region condition below 25 for the slot's byte at 0x800FADB9 gives that byte's entry
//   of 0x800E3F10 / 0x800E3F18; value_bits of 350..355 (or anim_id 0xE73) gives 3698 / 3699; else the variant's
//   entry of 0x800E3E70 / 0x800E3E80.
// - Kind 12: the variant's entry of 0x800E3E80.
// - Kinds 9 / 10 / 11: flags_lo 0x80 gives 4241 / 4239 / 4243 (flags_hi 0x80) or 4242 / 4240 / 4244;
//   flags_hi 0x10000 gives 4134 / 4135 / 4136 (flags_hi 0x20000) or 4138 / 4139 / 4140; else kind 9 gives
//   3714 for variant 6 or 3695; kind 10 gives 3694 with attrs 0x100 and flags86 0x20, else the variant's
//   entry of 0x800E3E90; kind 11 gives 3715 (attrs 0x100), 3701 (attrs 0x200 or flags_lo 0x08) or 3696.
s16 anim_pick(Wrestler *w, s32 kind, s32 value_bits) {
    f32 value;
    std::memcpy(&value, &value_bits, 4);  // a2 is moved to f20 with mtc1: an f32 passed in an integer register
    // ? The asm leaves s1 holding the caller's value when none of the attrs bits 0x04..0x100 is set
    // (bit 0x04 sets it to 0); the decomp starts it at 0.
    s16 variant = 0;
    // The attrs record's 64-bit flags at +0x38 / +0x3C: only the low word is tested (high masks are 0).
    if (mem_u32(w->attrs + 0x3C) & 0x4)
        variant = 0;
    if (mem_u32(w->attrs + 0x3C) & 0x8)
        variant = 1;
    if (mem_u32(w->attrs + 0x3C) & 0x10)
        variant = 2;
    if (mem_u32(w->attrs + 0x3C) & 0x20)
        variant = 3;
    if (mem_u32(w->attrs + 0x3C) & 0x40)
        variant = 4;
    if (mem_u32(w->attrs + 0x3C) & 0x80)
        variant = 5;
    if (mem_u32(w->attrs + 0x3C) & 0x100)
        variant = 6;

    // Jump table 0x800E6CC8 on (s16)kind, unsigned below 13.
    switch ((u32)(s32)(s16)kind) {
    case 2:
        return mem_s16(0x800E3EA0 + 2 * (s32)variant);
    case 3:
        return mem_s16(0x800E3EB0 + 2 * (s32)variant);
    case 4:
        return mem_s16(0x800E3EC0 + 2 * (s32)variant);
    case 5:
        return mem_s16(0x800E3ED0 + 2 * (s32)variant);
    case 6:
        return mem_s16(0x800E3EE0 + 2 * (s32)variant);
    case 7:
        return mem_s16(0x800E3EF0 + 2 * (s32)variant);
    case 8:
        return mem_s16(0x800E3F00 + 2 * (s32)variant);
    case 0: {
        if (w->flags_hi & flags_hi::HoldingWeapon)
            return (w->flags_hi & flags_hi::OneHandedWeapon) ? 4108 : 4100;
        if (!(w->flags_lo & flags_lo::RingsideAlly)) {
            s8 region = mem_s8(A_WEAKEST_REGION + (u32)(s32)(s8)w->slot);  // ? a byte per slot at 0x800FADB9
            if ((s16)wrestler_region_condition(w, region) < 25)
                return mem_s16(0x800E3F10 + 2 * (s32)region);
            f64 value_double = (f64)value;
            if (!(value_double < 350.0)) {
                if (355.0 < value_double)
                    return 3698;
                if (w->anim_id == 0xE73)
                    return 3698;
            }
        }
        return mem_s16(0x800E3E70 + 2 * (s32)variant);
    }
    case 1: {
        if (w->flags_hi & flags_hi::HoldingWeapon)
            return (w->flags_hi & flags_hi::OneHandedWeapon) ? 4107 : 4099;
        if (!(w->flags_lo & flags_lo::RingsideAlly)) {
            s8 region = mem_s8(A_WEAKEST_REGION + (u32)(s32)(s8)w->slot);  // ? a byte per slot at 0x800FADB9
            if ((s16)wrestler_region_condition(w, region) < 25)
                return mem_s16(0x800E3F18 + 2 * (s32)region);
            f64 value_double = (f64)value;
            if (!(value_double < 350.0)) {
                if (355.0 < value_double)
                    return 3699;
                if (w->anim_id == 0xE73)
                    return 3699;
            }
        }
        return mem_s16(0x800E3E80 + 2 * (s32)variant);
    }
    case 12:
        return mem_s16(0x800E3E80 + 2 * (s32)variant);
    case 9:
        if (w->flags_lo & flags_lo::OnApron)
            return (w->flags_hi & flags_hi::CounterClockwise) ? 4241 : 4242;
        if (w->flags_hi & flags_hi::HoldingWeapon)
            return (w->flags_hi & flags_hi::OneHandedWeapon) ? 4134 : 4138;
        return (variant == 6) ? 3714 : 3695;
    case 10:
        if (w->flags_lo & flags_lo::OnApron)
            return (w->flags_hi & flags_hi::CounterClockwise) ? 4239 : 4240;
        if (w->flags_hi & flags_hi::HoldingWeapon)
            return (w->flags_hi & flags_hi::OneHandedWeapon) ? 4135 : 4139;
        if ((mem_u32(w->attrs + 0x3C) & 0x100) && (w->flags86 & flags86::Whipped))
            return 3694;
        return mem_s16(0x800E3E90 + 2 * (s32)variant);
    case 11:
        if (w->flags_lo & flags_lo::OnApron)
            return (w->flags_hi & flags_hi::CounterClockwise) ? 4243 : 4244;
        if (w->flags_hi & flags_hi::HoldingWeapon)
            return (w->flags_hi & flags_hi::OneHandedWeapon) ? 4136 : 4140;
        if (mem_u32(w->attrs + 0x3C) & 0x100)
            return 3715;
        if (mem_u32(w->attrs + 0x3C) & 0x200)
            return 3701;
        if (w->flags_lo & flags_lo::NonWrestler)
            return 3701;
        return 3696;
    default:
        return 0;
    }
}

// N64 0x800D5438: the animation id of part `part` of w's current move: the move's base index (u16 table
// 0x80030570 by move_num) plus part, looked up in w's move set (1536 bytes a set at 0x8007C5B8, the set
// being move_slot), plus 4363.
s16 anim_style(Wrestler *w, s32 part) {
    u16 base = mem_u16(0x80030570 + 2 * (s32)w->move_num);
    s8 set = w->move_slot;  // lb at +0x384
    u32 entry = A_MOVE_ANIMS + 1536 * (s32)set + 2 * (s32)(s16)(base + part);
    return (s16)(mem_u16(entry) + 4363);
}

// N64 0x800D5B74: records the match result and sets up the end replay: winner / loser bytes
// 0x800F97D0 / 0x800F97D1, replay countdown 0x800F97D4 = 9999 (endless), slow-motion steps 0x800F97E0 =
// 3, frame bits 0x800FABD8 |= 0x100; then by `cause`:
// - 0x2000: frame bits |= 0x900; with g_match_type's top halfword 0x200 (tag), 0x800F97D6 = -180 and
//   the start frame 0x800F97D8 = 0x800F97D2 + the winner's anim_frames_left + 3; else 0x800F97D6 = -135
//   and the start = 0x800F97D2 - 60.
// - 0x1000: frame bits |= 0x500, 0x800F97D6 = -105, the start = 0x800F97D2 + the winner's
//   anim_frames_left + 3.
// - 0x8000: frame bits |= 0x300, 0x800F97D6 = -105, the start = 0x800F97D2 - 90.
// Then the start is wrapped into 0..599 and copied to the end frame 0x800F97DC.
void match_end_start(s8 winner, s8 loser, s32 cause) {
    u32 bits = mem_u32(A_FRAME_BITS);
    mem_w16(A_REPLAY_COUNTDOWN, 9999);
    mem_w8(A_REPLAY_SLOT, (u8)winner);
    mem_w8(A_REPLAY_OPPONENT, (u8)loser);
    mem_w16(A_REPLAY_SLOW_STEPS, 3);
    mem_w32(A_FRAME_BITS, bits | frame_bits::EndReplay);
    if ((u32)cause == result_cause::Pinfall) {
        mem_w32(A_FRAME_BITS, bits | (frame_bits::EndReplay | frame_bits::EndPin));
        // lhu of the upper half of g_match_type (0x8007E280).
        if ((u16)(g_match_type >> 16) & (u16)(match_type::Tag >> 16)) {
            if ((u32)(s32)winner >= 4)
                RV_UNDECOMPILED("winner slot out of range");  // the original does not check
            u16 frames = (u16)g_wrestlers[winner].anim_frames_left;  // lhu
            mem_w16(A_REPLAY_BACK, (u16)-180);
            mem_w16(A_REPLAY_START, (u16)(mem_u16(A_REPLAY_POS) + frames + 3));
        } else {
            mem_w16(A_REPLAY_BACK, (u16)-135);
            mem_w16(A_REPLAY_START, (u16)(mem_u16(A_REPLAY_POS) - 60));
        }
    } else if ((u32)cause == result_cause::Submission) {
        if ((u32)(s32)winner >= 4)
            RV_UNDECOMPILED("winner slot out of range");  // the original does not check
        u16 frames = (u16)g_wrestlers[winner].anim_frames_left;  // lhu
        mem_w32(A_FRAME_BITS, bits | (frame_bits::EndReplay | frame_bits::EndSubmission));
        mem_w16(A_REPLAY_BACK, (u16)-105);
        mem_w16(A_REPLAY_START, (u16)(mem_u16(A_REPLAY_POS) + frames + 3));
    } else if ((u32)cause == result_cause::Tko) {
        mem_w32(A_FRAME_BITS, bits | (frame_bits::EndReplay | frame_bits::EndTko));
        mem_w16(A_REPLAY_BACK, (u16)-105);
        mem_w16(A_REPLAY_START, (u16)(mem_u16(A_REPLAY_POS) - 90));
    }
    s16 start = mem_s16(A_REPLAY_START);
    if (start >= 600)
        mem_w16(A_REPLAY_START, (u16)(start - 600));
    start = mem_s16(A_REPLAY_START);
    if (start < 0)
        mem_w16(A_REPLAY_START, (u16)(start + 600));
    mem_w16(A_REPLAY_END, mem_u16(A_REPLAY_START));
}

// N64 0x800D6610: the angle from w's point_120 to side point `side` of the f32 (x, z) table at
// 0x800E3C50 (8 bytes an entry), from vec_xz_angle.
s32 aim_at_side_point(Wrestler *w, s16 side) {
    f32 dx = mem_f32(A_RING_CORNERS + 8 * (s32)side) - w->point_120.x;
    f32 dz = mem_f32(A_RING_CORNERS_Z + 8 * (s32)side) - w->point_120.z;
    return vec_xz_angle(dx, dz);
}

// N64 0x800D732C: one step of the current slot's ground approach: t (per slot, f32 at 0x800F97F0) is
// held at 1.0 at most, the Hermite weights of t blend the plan's three points (16 bytes apart; x at
// +0, z at +8) into w's pos.x / pos.z. Returns 1 when t has reached 1.0, else adds the slot's step
// (0x800F9800) to t and returns 0.
u8 ground_approach_step(Wrestler *w, u32 plan) {
    f32 weights[3];
    u32 t_addr = A_APPROACH_T + 4 * (s32)(s8)g_cur_slot;
    if (1.0 <= (f64)mem_f32(t_addr))
        mem_wf32(t_addr, 1.0f);
    quadratic_bspline_weights(mem_f32(A_APPROACH_T + 4 * (s32)(s8)g_cur_slot), weights);
    w->pos.x = weights[0] * mem_f32(plan + 0) + weights[1] * mem_f32(plan + 16) +
               weights[2] * mem_f32(plan + 32);
    w->pos.z = weights[0] * mem_f32(plan + 8) + weights[1] * mem_f32(plan + 24) +
               weights[2] * mem_f32(plan + 40);
    u32 slot_offset = 4 * (s32)(s8)g_cur_slot;
    f32 t = mem_f32(A_APPROACH_T + slot_offset);
    if (1.0 <= (f64)t)
        return 1;
    mem_wf32(A_APPROACH_T + slot_offset, t + mem_f32(A_APPROACH_DT + slot_offset));
    return 0;
}

// N64 0x800D78F4: as recover_tick (escape -= 1, once more when mash_count counts a press), and returns
// 1 when escape has gone below 0; with `clamp` set it instead sets escape to 0 and returns 0.
u8 recover_tick_clamped(Wrestler *w, u16 pressed, s8 clamp) {
    w->escape = (s16)((u16)w->escape - 1);
    if ((s16)mash_count(w, pressed, 1) == 1)
        w->escape = (s16)((u16)w->escape - 1);
    if (w->escape >= 0)
        return 0;
    if (clamp != 0) {
        w->escape = 0;
        return 0;
    }
    return 1;
}

// N64 0x800D8F44: whether an illegal tag wrestler should be sent out of the ring. Returns 1 when
// flags_hi 0x100000 (the special-timer overrun bit) is set after setting flags_hi 0x80000 (the timer
// running).
// - A wrestler that may act (wrestler_may_act): flags_hi 0x280000 cleared, returns 0.
// - State 10 at step 4 or later: flags_hi |= 0x80000, returns flags_hi 0x100000.
// - flags_lo 0x80 and ring_zone one of the two s16 at 0x800E3FA0 + (slot & 2) x 2: flags_hi 0x280000
//   cleared, returns 0.
// - Otherwise flags_hi |= 0x80000, returns flags_hi 0x100000.
u8 stand_flags_update(Wrestler *w) {
    if (wrestler_may_act(w)) {
        w->flags_hi &= (u32)~(flags_hi::OutOfPlace | flags_hi::TaggedOut);
        return 0;
    }
    if (w->state == state::TurnbucklePerch && w->state_step >= 4) {
        w->flags_hi |= flags_hi::OutOfPlace;
        return (w->flags_hi & flags_hi::OutOfPlaceTooLong) ? 1 : 0;
    }
    if (w->flags_lo & flags_lo::OnApron) {
        u32 zones_addr = 0x800E3FA0 + (((u32)w->slot << 1) & 0x4);  // the team's two zones
        if (w->ring_zone == mem_s16(zones_addr) || w->ring_zone == mem_s16(zones_addr + 2)) {
            w->flags_hi &= (u32)~(flags_hi::OutOfPlace | flags_hi::TaggedOut);
            return 0;
        }
    }
    w->flags_hi |= flags_hi::OutOfPlace;
    return (w->flags_hi & flags_hi::OutOfPlaceTooLong) ? 1 : 0;
}

// N64 0x800D90E8: while flags_hi 0x80000 is set, counts the slot's frames (u16 at 0x800F9840 + 2 x
// slot) and sets flags_hi 0x100000 once the count passes the limit for the mode byte 0x8007FC2C (s16
// table 0x800E3FA8); otherwise clears flags_hi 0x100000 and the count.
void idle_timer(Wrestler *w) {
    const u32 kCount = 0x800F9840;  // s16[4]: frames counted per slot
    if (w->flags_hi & flags_hi::OutOfPlace) {
        u32 count_addr = kCount + 2 * (s32)(s8)w->slot;
        mem_w16(count_addr, (u16)(mem_u16(count_addr) + 1));
        s8 mode = mem_s8(0x8007FC2C);  // ? the byte that picks the limit
        if (mem_s16(0x800E3FA8 + 2 * (s32)mode) < mem_s16(kCount + 2 * (s32)(s8)w->slot))
            w->flags_hi |= flags_hi::OutOfPlaceTooLong;
    } else {
        w->flags_hi &= (u32)~flags_hi::OutOfPlaceTooLong;
        mem_w16(kCount + 2 * (s32)(s8)w->slot, 0);
    }
}

// N64 0x800D9944: tries a tag between w and its partner (+0x355); on success calls tag_exchange and
// returns 1. Only in a tag match (g_match_type's top halfword 0x200) without g_match_rules' top
// halfword 0x40, and when the partner is another slot.
// - w with flags_lo 0x40 and 0x200: the partner "at the post" (flags_lo 0x40, state 10 and dir 0 / 2 by
//   flags_hi 0x02; or flags_lo 0x80 and point_120 x and z both beyond +20 / -20 by flags_hi 0x02) and
//   within reach (dist_between): with frame_flags2 0x01 and a button of the u16 at 0x800E3CD0 by the
//   partner's ring_zone held, tag_exchange(w, partner, 0); with frame_flags2 0x02 and all buttons of the
//   u16 at 0x800E3CE0 by w's flags_hi 0x02 held, tag_exchange(w, partner, 1).
// - Otherwise, w without flags_lo 0x200: w itself at the post (same test on w), within reach, the
//   partner in state 1 with flags_lo 0x40: tag_exchange(w, partner, 1) when w is in state 10, else
//   tag_exchange(w, partner, 0) when w has flags_lo 0x80.
u8 tag_try_partner(Wrestler *w, u16 buttons) {
    // lhu of the upper halves of g_match_type (0x8007E280) and g_match_rules (0x8007F0A0).
    if (!((u16)(g_match_type >> 16) & (u16)(match_type::Tag >> 16)))
        return 0;
    if ((u16)(g_match_rules >> 16) & (u16)(match_rules::NoTag >> 16))
        return 0;
    s8 partner_slot = w->partner;
    if (partner_slot == (s8)w->slot)
        return 0;
    if ((u32)(s32)partner_slot >= 4)
        RV_UNDECOMPILED("partner slot out of range");  // the original does not check
    Wrestler *partner = &g_wrestlers[partner_slot];

    if ((w->flags_lo & flags_lo::InRing) && (w->flags_lo & flags_lo::Legal)) {
        // The partner at the post.
        s32 at_post = 0;
        u8 decided = 0;
        if ((partner->flags_lo & flags_lo::InRing) && partner->state == state::TurnbucklePerch) {
            s16 side = (partner->flags_hi & flags_hi::TeamA) ? (s32)ring_corner::FarRight : (s32)ring_corner::NearLeft;
            if (side == partner->dir) {
                at_post = 1;
                decided = 1;
            }
        }
        if (!decided) {
            if (!(partner->flags_lo & flags_lo::OnApron))
                at_post = 0;
            else if (partner->flags_hi & flags_hi::TeamA)
                at_post = (20.0 < (f64)partner->point_120.x) && (20.0 < (f64)partner->point_120.z);
            else
                at_post = ((f64)partner->point_120.x < -20.0) && ((f64)partner->point_120.z < -20.0);
        }
        if (at_post && dist_between(w, partner)) {
            if ((partner->frame_flags2 & frame_flags2::TagReachSide) &&
                (mem_u16(A_SIDE_DPAD + 2 * (s32)partner->ring_zone) & buttons)) {
                tag_exchange(w, partner, 0);
                return 1;
            }
            if (partner->frame_flags2 & frame_flags2::TagReachCorner) {
                s16 side = (w->flags_hi & flags_hi::TeamA) ? (s32)ring_corner::FarRight : (s32)ring_corner::NearLeft;
                u16 need = mem_u16(A_CORNER_DPAD + 2 * (s32)side);
                if ((need & buttons) == need) {
                    tag_exchange(w, partner, 1);
                    return 1;
                }
            }
        }
    }

    if (w->flags_lo & flags_lo::Legal)
        return 0;
    // w itself at the post.
    s32 at_post = 0;
    u8 decided = 0;
    if ((w->flags_lo & flags_lo::InRing) && w->state == state::TurnbucklePerch) {
        s16 side = (w->flags_hi & flags_hi::TeamA) ? (s32)ring_corner::FarRight : (s32)ring_corner::NearLeft;
        if (side == w->dir) {
            at_post = 1;
            decided = 1;
        }
    }
    if (!decided) {
        if (!(w->flags_lo & flags_lo::OnApron))
            at_post = 0;
        else if (w->flags_hi & flags_hi::TeamA)
            at_post = (20.0 < (f64)w->point_120.x) && (20.0 < (f64)w->point_120.z);
        else
            at_post = ((f64)w->point_120.x < -20.0) && ((f64)w->point_120.z < -20.0);
    }
    if (!at_post)
        return 0;
    if (!dist_between(w, partner))
        return 0;
    if (partner->state != state::Standing)
        return 0;
    if (!(partner->flags_lo & flags_lo::InRing))
        return 0;
    if (w->state == state::TurnbucklePerch) {
        tag_exchange(w, partner, 1);
        return 1;
    }
    if (w->flags_lo & flags_lo::OnApron) {
        tag_exchange(w, partner, 0);
        return 1;
    }
    return 0;
}

// N64 0x800D9DD4: whether `b`'s point_120 is under 100 from `a`'s in x / z (tag_try_partner's reach check).
u8 dist_between(Wrestler *a, Wrestler *b) {
    f32 distance = vec_xz_dist_angle(&a->point_120, &b->point_120, nullptr);
    return (f64)distance < 100.0 ? 1 : 0;
}

// N64 0x800DA2D8: the body of state_80_tag_out: the leaving partner is placed beside its partner (+0x355),
// slides, and settles when the animation ends.
// - Steps 0 / 2: animation 4234 (mode 2), pair_scripted_place with the partner, weapon flags cleared, next step.
// - Steps 1 / 3: pair_slide_step alone; at the end of the animation the last frame is applied and the
//   wrestler settles (0x2B).
void state_80_tag_out_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
    case 2: {
        wrestler_set_anim(w, 4234, 2);
        s8 partner = w->partner;  // lb +0x355
        if ((u32)partner >= 4) RV_UNDECOMPILED("partner slot out of range");  // the original does not check
        pair_scripted_place(w, &g_wrestlers[partner]);
        weapon_release(w);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 1:
    case 3:
        pair_slide_step(w, nullptr);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        return;
    default:
        return;
    }
}

// N64 0x800DA778: for C-up at the ropes (input_c_up): when the partner (+0x355) is someone else and
// is in one half of a pin / hold pair, points w's opponent (+0x353) at the wrestler to break up.
// - Partner in 0x38 / 0x3C / 0x3E / 0x72 / 0x74 (the holder's states): the partner of the partner's opponent.
// - Partner in 0x39 / 0x3D / 0x3F / 0x73 / 0x75 (the held one's): the partner's opponent.
void partner_in_move(Wrestler *w) {
    s8 partner_slot = w->partner;  // lb +0x355
    if ((s8)w->slot == partner_slot)
        return;
    if ((u32)partner_slot >= 4) RV_UNDECOMPILED("partner slot out of range");  // the original does not check
    Wrestler *partner = &g_wrestlers[partner_slot];
    switch ((s16)((u16)partner->state - state::PinAttacker)) {  // lhu, then (s16)(state - 0x38); unsigned < 62
    case 0: case 4: case 6: case 58: case 60: {  // 0x38, 0x3C, 0x3E, 0x72, 0x74
        s8 holder_opponent = partner->opponent;  // lb +0x353
        if ((u32)holder_opponent >= 4) RV_UNDECOMPILED("opponent slot out of range");  // the original does not check
        w->opponent = (s8)(u8)g_wrestlers[holder_opponent].partner;  // lbu +0x355
        return;
    }
    case 1: case 5: case 7: case 59: case 61:  // 0x39, 0x3D, 0x3F, 0x73, 0x75
        w->opponent = (s8)(u8)partner->opponent;  // lbu +0x353
        return;
    default:
        return;
    }
}

// N64 0x800DA8B4: sets a match clock (s16 minutes, s16 seconds, s16 ticks, in RDRAM) to minutes:seconds
// and 0 ticks.
void clock_set(u32 clock, s32 minutes, s32 seconds) {
    mem_w16(clock + 0, (u16)minutes);
    mem_w16(clock + 2, (u16)seconds);
    mem_w16(clock + 4, 0);
}

// N64 0x800DACB4: the move number of a top-rope dive for turnbuckle_dive_move: 210 when move_allowed(w, 0, 210)
// is true, else 209.
s16 dive_move_standard(Wrestler *w) {
    if (move_allowed(w, nullptr, 210))  // tested as a byte
        return 210;
    return 209;
}

// N64 0x800DB348: one frame of a dive's flight: between anim_player +0x12 and +0x13 the wrestler moves
// toward the dive target over the frames left; a lying-target flag is dropped once the opponent is not
// 0x2C step 3; from anim_player +9 on it is kept in bounds.
// - flags_hi 0x800 set (in flight).
// - In the flight window: the xz line from w's point by move_params +0x0B (16 bytes a point from +0x5C)
//   to the slot's target (f32 x / z at 0x800F9890, 16 bytes a slot) is split over the frames left (s16
//   at 0x800F9888 per slot) into step_vec; w moves by it; in 0x6C / 0x6F also y by step_vec.y; the
//   frames left count down.
// - flags_ea 0x02 (onto a lying target): unless the opponent is in 0x2C at step 3, bit 0x10 is cleared.
// - From anim_player +9: flags_hi 0x800 and flags_lo 0x80 cleared, keep_in_bounds_self(4.0, 0, 0xFFFFE).
void aerial_step(Wrestler *w, Wrestler *o) {
    u8 slot = w->slot;  // lbu
    w->flags_hi |= flags_hi::Airborne;
    w->flags_lo |= 0;
    s32 frame = w->anim_frame;
    if (!(frame < (s32)w->anim_player[0x12]) && !((s32)w->anim_player[0x13] < frame)) {
        struct {
            f32 dx;
            f32 distance;
            f32 dz;
            s32 angle;
        } toward;  // sp+16: vec_xz_dist_angle's out record
        s32 point = (s32)(s8)w->move_params[0x0B];  // lb +0x397
        // The slot's dive target in RDRAM (No Mercy's dive_target): copied to a host Vec3 for the call.
        u32 target_at = A_DIVE_TARGET + (u32)((s32)(s8)slot * 16);
        Vec3 target;
        target.x = mem_f32(target_at + 0);
        target.y = mem_f32(target_at + 4);
        target.z = mem_f32(target_at + 8);
        vec_xz_dist_angle(&wf<Vec3>(w, (u32)(0x5C + 16 * point)), &target, &toward);
        // s16 per slot at 0x800F9888: the dive's flight frames left (No Mercy's aux_timer)
        u32 timer_at = A_DIVE_TIMER + (u32)((s32)(s8)slot * 2);
        f32 step = toward.distance / (f32)(s32)mem_s16(timer_at);
        vec_from_angle(toward.angle, step, &w->step_vec);
        wrestler_translate(w, &w->step_vec);
        if (w->state == state::TurnbuckleDiveMoves263And264 || w->state == state::TurnbuckleDiveMove280)  // 0x6C / 0x6F: dropping out of the ring
            w->pos.y = w->pos.y + w->step_vec.y;
        mem_w16(timer_at, (u16)(mem_u16(timer_at) - 1));
    }
    u8 dive_flags = w->flags_ea;
    if (dive_flags & flags_ea::DownedTargetDive) {
        if (o->state != state::LyingDown || o->state_step != 3)  // not 0x2C down at step 3
            w->flags_ea = (u8)(dive_flags & (u8)~flags_ea::TargetKeptDown);
    }
    if (!(w->anim_frame < (s32)w->anim_player[9])) {
        w->flags_hi &= ~(u32)flags_hi::Airborne;
        w->flags_lo &= ~(u32)flags_lo::OnApron;
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
    }
}

// N64 0x800DB4FC: the hit test of an apron / dive move: by move number the strike kind; kind 11 against
// an opponent with flags_hi 0x6000 marks the opponent and the opponent's opponent (flags_lo 0x400000)
// for the test. A hit that `d` does not counter (dive_counter) lands (dive_land_hit) and returns 1.
// - Kind by move_num: 218 / 219 12; 221 5; 222 6; 223 7; 224 / 225 8; 226 / 228 10; 227 11; 231 9; 234 16.
// - Other moves leave the kind in the caller's v1: not decompiled.
u8 special_move_kind(Wrestler *w, Wrestler *o) {
    s16 kind;
    switch ((s16)((u16)w->move_num - 218)) {  // lhu, (s16)(move_num - 218), unsigned < 17
    case 0: case 1: kind = 12; break;    // 218, 219
    case 3: kind = 5; break;             // 221
    case 4: kind = 6; break;             // 222
    case 5: kind = 7; break;             // 223
    case 6: case 7: kind = 8; break;     // 224, 225
    case 8: case 10: kind = 10; break;   // 226, 228
    case 9: kind = 11; break;            // 227
    case 13: kind = 9; break;            // 231
    case 16: kind = 16; break;           // 234
    default:
        // ? the original leaves v1 as the caller had it (no case sets it): the kind is unknown.
        RV_UNDECOMPILED("strike kind from the caller's v1 (move_num not in the table)");
    }
    s32 hit;
    if (kind == 11 && ((o->flags_hi & flags_hi::InHold) || (o->flags_lo & 0))) {
        o->flags_hi |= 0;
        o->flags_lo |= flags_lo::Down;
        s8 their_opponent = o->opponent;  // lb +0x353
        if ((u32)their_opponent >= 4) RV_UNDECOMPILED("opponent slot out of range");  // the original does not check
        g_wrestlers[their_opponent].flags_hi |= 0;
        g_wrestlers[their_opponent].flags_lo |= flags_lo::Down;
        hit = strike_hit_test(w, 11);
        o->flags_hi &= 0xFFFFFFFFu;
        o->flags_lo &= (u32)~flags_lo::Down;
        their_opponent = o->opponent;  // read again
        if ((u32)their_opponent >= 4) RV_UNDECOMPILED("opponent slot out of range");  // the original does not check
        g_wrestlers[their_opponent].flags_hi &= 0xFFFFFFFFu;
        g_wrestlers[their_opponent].flags_lo &= (u32)~flags_lo::Down;
    } else {
        hit = strike_hit_test(w, kind);
    }
    s8 target = (s8)hit;
    if (target == -1)
        return 0;
    if ((u32)target >= 4) RV_UNDECOMPILED("hit slot out of range");  // the original does not check
    Wrestler *d = &g_wrestlers[target];
    if ((u8)dive_counter(d, w) != 0)
        return 0;
    dive_land_hit(w, d);
    return 1;
}

// N64 0x800DBB80: the body of the turnbuckle state (state_0A_turnbuckle_perch): climbing the corner, standing on
// it, and the dive or the climb down.
// - Every frame first: tag_reach_flags_update.
// - Step 0: on the apron (flags_lo 0x80) flags_lo 0x100000; else w is moved to 73.54 from its corner
//   (0x800E3C50 by dir) along the line from the corner. Then step 1.
// - Step 1: weapon flags cleared. On the apron: state_counter 0x01; the climb kind (s16 per slot at
//   0x800F9860) 4 (flags_hi 0x80) or 5, animation 4245 / 4247 or 4246 / 4248 (by flags_lo 0x100000), mode 3,
//   step 3. Else, when can_climb_turnbuckle: state_counter 0x01, the dive move (turnbuckle_dive_move, kept at
//   0x800F9868 per slot) gives the climb kind from the attribute record (+17..+23) or 2; animation
//   3851 + kind (mode 2); an opponent in 0x2C gains anim_player +4 of escape. Else animation 3855 (mode 2).
//   pair_scripted_place alone, step 2.
// - Step 2: B (0x10) pressed sets state_counter 0x02, the input byte (0x800FAF78) 0x04; at the end of the
//   slide step 3 (climbing) or 6.
// - Step 3: the same input bits; at the end of the animation the facing from the corner tables by kind,
//   animation 3859 (mode 1), count_timer 0, flags_hi 0x10, step 4.
// - Step 4 (on the top): flags_hi 0x401040; the match over / B / input byte set bits 0x02 / 0x04. With 0x04
//   inside 150 frames: move 193 with taunt_hold_opponent on flags_lo 0x40000, step 7. With 0x28
//   pressed off the apron (flags_lo 0x200): tag_try_partner / illegal_man_leave. Holding 0xC004 counts up to 150.
//   Then 0x02 when w may not act and the opponent has flags_lo 0x40, or under rules 0x404 with the
//   opponent off the ring (flags_lo 0x180) and w on the apron-side (flags_lo 0x200). With 0x02: the climb
//   down animation by kind (mode 1), step 5. Else the dive: turnbuckle_dive_move again (214 after 215 stays 215),
//   wrestler_start_move, and the dive state 0x6B-0x6F by move.
// - Step 5: flags_hi 0x40 before anim_player +0x0E; wrestler_to_recover.
// - Step 6: at the end of the animation wrestler_set_generic_move(38), self-hit, settle (0x2B).
// - Step 7 (the move from the top): count_timer up, flags_hi 0x400040, object_spawn_for_move(w, 0, 1), B sets
//   0x02; at the end of the animation the hit on the opponent, animation 3859, move_use_count, step 4.
void state_0A_turnbuckle_perch_body() {
    tag_reach_flags_update(g_cur_wrestler);
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        if ((w->flags_hi & 0) || (w->flags_lo & flags_lo::OnApron)) {
            w->flags_hi |= 0;
            w->flags_lo |= flags_lo::Running;
        } else {
            Vec3 corner;  // sp+16; the original leaves y (sp+20) unwritten, vec_xz_dist_angle reads x and z
            corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)w->dir);  // the corner's x / z by dir
            corner.y = 0.0f;
            corner.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)(s32)w->dir);
            struct {
                f32 dx;
                f32 distance;
                f32 dz;
                s32 angle;
            } seg;  // sp+32: vec_xz_dist_angle's out record
            vec_xz_dist_angle(&corner, &w->point_120, &seg);
            f32 length = (f32)(73.53910526280188 - (f64)seg.distance);
            vec_from_angle(seg.angle, length, &g_cur_wrestler->step_vec);
            wrestler_translate(g_cur_wrestler, &g_cur_wrestler->step_vec);
        }
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 1: {
        weapon_release(g_cur_wrestler);
        w = g_cur_wrestler;
        s32 slot = (s32)(s8)g_cur_slot;
        // s16 per slot at 0x800F9860: the climb kind (picks the climb and climb-down animations)
        u32 kind_at = 0x800F9860u + (u32)(slot * 2);
        if ((w->flags_hi & 0) || (w->flags_lo & flags_lo::OnApron)) {  // from the apron
            w->state_counter |= 0x1;
            s32 anim;
            if ((w->flags_hi & flags_hi::CounterClockwise) || (w->flags_lo & 0)) {
                mem_w16(kind_at, 4);
                anim = ((w->flags_hi & 0) || (w->flags_lo & flags_lo::Running)) ? 4247 : 4245;
            } else {
                mem_w16(kind_at, 5);
                anim = ((w->flags_hi & 0) || (w->flags_lo & flags_lo::Running)) ? 4248 : 4246;
            }
            wrestler_set_anim(g_cur_wrestler, (s16)anim, 3);
            g_cur_wrestler->state_step = 3;
            return;
        }
        if (can_climb_turnbuckle(w, g_cur_opponent)) {
            w = g_cur_wrestler;
            w->state_counter |= 0x1;
            s16 move = turnbuckle_dive_move(w, g_cur_opponent);
            slot = (s32)(s8)g_cur_slot;
            // s16 per slot at 0x800F9868: the dive move chosen when the climb started
            mem_w16(0x800F9868u + (u32)(slot * 2), (u16)move);
            kind_at = 0x800F9860u + (u32)(slot * 2);
            u32 attrs = g_cur_wrestler->attrs;  // the attribute record (RDRAM)
            switch ((s16)(move - 209)) {  // unsigned < 25
            case 0: mem_w16(kind_at, (u16)(s16)mem_s8(attrs + 17)); break;   // 209
            case 1: mem_w16(kind_at, (u16)(s16)mem_s8(attrs + 23)); break;   // 210
            case 4: mem_w16(kind_at, (u16)(s16)mem_s8(attrs + 18)); break;   // 213
            case 5: mem_w16(kind_at, (u16)(s16)mem_s8(attrs + 19)); break;   // 214
            case 6: mem_w16(kind_at, (u16)(s16)mem_s8(attrs + 20)); break;   // 215
            case 7: mem_w16(kind_at, (u16)(s16)mem_s8(attrs + 21)); break;   // 216
            case 8: mem_w16(kind_at, (u16)(s16)mem_s8(attrs + 22)); break;   // 217
            case 23: case 24: mem_w16(kind_at, 2); break;                    // 232, 233
            default: break;  // the kind stays as it was
            }
            slot = (s32)(s8)g_cur_slot;
            wrestler_set_anim(g_cur_wrestler, (s16)(mem_u16(0x800F9860u + (u32)(slot * 2)) + 3851), 2);
            Wrestler *o = g_cur_opponent;
            if (o->state == state::LyingDown)  // 0x2C down: the opponent gets the climb's escape bonus
                o->escape = (s16)((u16)o->escape + g_cur_wrestler->anim_player[4]);  // lhu +0x18 += lbu +0x36C
        } else {
            wrestler_set_anim(g_cur_wrestler, 3855, 2);
        }
        pair_scripted_place(g_cur_wrestler, nullptr);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
    }
        [[fallthrough]];
    case 2:
        if (g_cur_pressed & btn::R)
            g_cur_wrestler->state_counter |= 0x2;
        if (mem_s8(A_CUR_IN_BYTE) != 0)  // 0x800FAF78: an s8 input byte (No Mercy's ctx->in_byte?)
            g_cur_wrestler->state_counter |= 0x4;
        if (!(u8)pair_slide_step(g_cur_wrestler, nullptr))
            return;
        w = g_cur_wrestler;
        if (w->state_counter & 0x1)
            w->state_step = (s16)(w->state_step + 1);
        else
            w->state_step = 6;
        return;
    case 3: {
        if (g_cur_pressed & btn::R)
            g_cur_wrestler->state_counter |= 0x2;
        if (mem_s8(A_CUR_IN_BYTE) != 0)
            g_cur_wrestler->state_counter |= 0x4;
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        s16 kind = mem_s16(0x800F9860u + (u32)((s32)(s8)g_cur_slot * 2));
        if (kind >= 0) {
            if (kind < 2)
                w->facing = mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)w->dir);  // the corner's outward angle
            else if (kind < 6)
                w->facing = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir);  // the corner's inward angle
        }
        wrestler_set_anim(g_cur_wrestler, 3859, 1);
        w = g_cur_wrestler;
        w->count_timer = 0;
        w->flags_hi |= flags_hi::Busy;
        w->flags_lo |= 0;
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 4: {
        w = g_cur_wrestler;
        w->flags_hi |= (flags_hi::AtCornerPost | flags_hi::HeadLook | flags_hi::Aerial);
        w->flags_lo |= 0;
        if (match_can_interrupt())
            g_cur_wrestler->state_counter |= 0x2;
        if (g_cur_pressed & btn::R)
            g_cur_wrestler->state_counter |= 0x2;
        if (mem_s8(A_CUR_IN_BYTE) != 0)
            g_cur_wrestler->state_counter |= 0x4;
        w = g_cur_wrestler;
        u16 latched_input = w->state_counter;
        if (!(latched_input & 0x2)) {
            if ((latched_input & 0x4) && (s16)w->count_timer < 150) {
                // The move from the top (193)
                w->state_counter = (u16)(latched_input & 0xFFFB);
                wrestler_start_move(w, (s8)g_cur_slot, 193);
                s16 anim = anim_style(g_cur_wrestler, 0);
                wrestler_set_anim(g_cur_wrestler, anim, 1);
                move_stat_count(g_cur_wrestler, 0);
                w = g_cur_wrestler;
                if ((w->flags_hi & 0) || (w->flags_lo & flags_lo::Special)) {
                    w->flags_hi = (w->flags_hi & 0xFFFFFFFFu) | 0;
                    w->flags_lo = (w->flags_lo & (u32)~flags_lo::Special) | flags_lo::FinisherMode;
                    taunt_hold_opponent(w, g_cur_opponent);
                }
                g_cur_wrestler->state_step = 7;
                return;
            }
            if (g_cur_pressed & (btn::L | btn::CUp)) {
                w = g_cur_wrestler;
                if (!((w->flags_hi & 0) || (w->flags_lo & flags_lo::Legal))) {
                    if (tag_try_partner(w, g_cur_buttons))
                        return;
                    if ((u8)illegal_man_leave(g_cur_wrestler))
                        return;
                }
            }
            if (g_cur_buttons & (btn::A | btn::B | btn::CDown)) {
                w = g_cur_wrestler;
                w->count_timer = (u16)(w->count_timer + 1);
                if ((s16)w->count_timer < 150)
                    return;
            }
        }
        if (!wrestler_may_act(g_cur_wrestler)) {
            Wrestler *o = g_cur_opponent;
            if ((o->flags_hi & 0) || (o->flags_lo & flags_lo::InRing))
                g_cur_wrestler->state_counter |= 0x2;
        }
        // lhu of g_match_rules' top halfword (0x8007F0A0), bits 0x404.
        if ((u16)(g_match_rules >> 16) & (u16)((match_rules::InRingOnly | match_rules::OverTheTop) >> 16)) {
            Wrestler *o = g_cur_opponent;
            if ((o->flags_hi & 0) || (o->flags_lo & (flags_lo::OnApron | flags_lo::OnFloor))) {
                w = g_cur_wrestler;
                if ((w->flags_hi & 0) || (w->flags_lo & flags_lo::Legal))
                    w->state_counter |= 0x2;
            }
        }
        w = g_cur_wrestler;
        if (w->state_counter & 0x2) {
            // Climb down: the animation by the climb kind.
            s16 kind = mem_s16(0x800F9860u + (u32)((s32)(s8)g_cur_slot * 2));
            s32 anim;
            switch (kind) {  // unsigned < 6
            case 0: case 1: anim = 3857; break;
            case 2: case 3: anim = 3856; break;
            case 4: anim = 4250; break;
            case 5: anim = 4249; break;
            default:
                // ? any other kind passes s0 as the caller left it (s0 is set only in step 1).
                RV_UNDECOMPILED("climb-down animation from the caller's s0 (kind not 0-5)");
            }
            wrestler_set_anim(g_cur_wrestler, (s16)anim, 1);
            w = g_cur_wrestler;
            w->state_step = (s16)(w->state_step + 1);
            return;
        }
        // The dive: the move picked again; 214 picked after 215 at the climb stays 215.
        s16 climb_move = (s16)mem_u16(0x800F9868u + (u32)((s32)(s8)g_cur_slot * 2));
        s16 move = turnbuckle_dive_move(g_cur_wrestler, g_cur_opponent);
        if (move != climb_move && move == 0xD6 && climb_move == 0xD7)
            move = 215;
        wrestler_start_move(g_cur_wrestler, (s8)g_cur_slot, move);
        s32 dive_state;
        switch ((s16)(move - 209)) {  // unsigned < 25
        case 0: case 1: case 4: dive_state = state::TurnbuckleDiveMoves256And257; break;  // 209, 210, 213: 0x6B dive
        case 5: case 6: dive_state = state::TurnbuckleDiveMoves261And262; break;          // 214, 215: 0x6D
        case 7: case 8: dive_state = state::TurnbuckleDiveMoves263And264; break;          // 216, 217: 0x6C
        case 23: dive_state = state::TurnbuckleDiveMove279; break;                        // 232: 0x6E
        case 24: dive_state = state::TurnbuckleDiveMove280; break;                        // 233: 0x6F
        default:
            // ? any other move passes s2 as the caller left it (s2 is never set here).
            RV_UNDECOMPILED("dive state from the caller's s2 (move not in the table)");
        }
        wrestler_set_state_now(g_cur_wrestler, (s16)dive_state);
        return;
    }
    case 5:
        w = g_cur_wrestler;
        if (w->anim_frame < (s32)w->anim_player[0x0E]) {
            w->flags_hi |= flags_hi::Aerial;
            w->flags_lo |= 0;
        }
        wrestler_to_recover(g_cur_wrestler);
        return;
    case 6:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(g_cur_wrestler, 38);
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x2B settle
        return;
    case 7:
        w = g_cur_wrestler;
        w->flags_hi |= (flags_hi::AtCornerPost | flags_hi::Aerial);
        w->flags_lo |= 0;
        w->count_timer = (u16)(w->count_timer + 1);
        object_spawn_for_move(w, nullptr, 1);
        if (g_cur_pressed & btn::R)
            g_cur_wrestler->state_counter |= 0x2;
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_opponent);
        wrestler_set_anim(g_cur_wrestler, 3859, 1);
        move_use_count(g_cur_wrestler);
        g_cur_wrestler->state_step = 4;
        return;
    default:
        return;
    }
}

// N64 0x800DC798: the body of state_64_rope_taunt: a slide into place, then, when the attribute word +60 has 0x40000,
// move 221 off the apron with its hit test and flight; without it animation 3833 and a self-hit.
// - Step 0: animation 3832 when the attribute word +60 has 0x40000, else anim_pick(0, word at
//   0x800F9B0C); mode 2; pair_scripted_place alone; step 1, falling through.
// - Step 1: at the end of the slide: with attribute 0x40000 step 2; else animation 3833 (mode 2), step 5.
// - Step 2: at the end of the animation move 221, its animation 0 (mode 1), move_stat_count(w, 0), step 3.
// - Step 3: the slot's frame bit cleared (0x800FABD8 &= ~0x800E3F20[slot]); from anim_player +8 flags_lo
//   0x40 off, 0x100 on; special_move_kind on the opponent: step 4. Falls through.
// - Steps 3-4: flags_hi 0x800, wrestlers_knock_off_apron; from anim_player +9 flags_hi 0x800 off and
//   keep_in_bounds_self(4.0, 0, 0xFFFFE). At the end of the animation the last frame; still at step 3
//   (missed): wrestler_set_generic_move(35), self-hit, spirit by move_params +0x16 when lying, wrestler_settle_pose;
//   at step 4: settle (0x2B).
// - Step 5: at the end of the animation wrestler_set_generic_move(14), self-hit, last frame, settle (0x2B).
void state_64_rope_taunt_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {  // unsigned < 6
    case 0: {
        u32 attrs = g_cur_wrestler->attrs;  // the attribute record (RDRAM)
        s32 anim = 3832;
        if (!((mem_u32(attrs + 56) & 0) || (mem_u32(attrs + 60) & 0x40000)))
            anim = anim_pick(g_cur_wrestler, 0, (s32)mem_u32(A_OPP_DISTANCE));  // 0x800F9B0C: its word (as in rv_down.cpp)
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 2);
        pair_scripted_place(g_cur_wrestler, nullptr);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
    }
        [[fallthrough]];
    case 1: {
        if (!(u8)pair_slide_step(g_cur_wrestler, nullptr))
            return;
        w = g_cur_wrestler;
        u32 attrs = w->attrs;
        if ((mem_u32(attrs + 56) & 0) || (mem_u32(attrs + 60) & 0x40000)) {
            w->state_step = (s16)(w->state_step + 1);
            return;
        }
        wrestler_set_anim(w, 3833, 2);
        g_cur_wrestler->state_step = 5;
        return;
    }
    case 2: {
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_start_move(g_cur_wrestler, (s8)g_cur_slot, 221);
        s16 anim = anim_style(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        move_stat_count(g_cur_wrestler, 0);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 3:
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit.
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)(s32)(s8)g_cur_slot));
        w = g_cur_wrestler;
        if (!(w->anim_frame < (s32)w->anim_player[8])) {
            w->flags_hi = (w->flags_hi & 0xFFFFFFFFu) | 0;
            w->flags_lo = (w->flags_lo & ~(u32)flags_lo::InRing) | flags_lo::OnFloor;  // off the apron, to the floor
        }
        if (special_move_kind(g_cur_wrestler, g_cur_opponent))
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 4:
        w = g_cur_wrestler;
        w->flags_hi |= flags_hi::Airborne;
        w->flags_lo |= 0;
        wrestlers_knock_off_apron(w, 0x0000001000000000ull, hit_flags::OffApron);
        w = g_cur_wrestler;
        if (!(w->anim_frame < (s32)w->anim_player[9])) {
            w->flags_hi &= ~(u32)flags_hi::Airborne;
            w->flags_lo &= 0xFFFFFFFFu;
            keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
            w = g_cur_wrestler;
        }
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        w = g_cur_wrestler;
        if (w->state_step == 3) {  // missed
            wrestler_set_generic_move(w, 35);
            apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_wrestler);
            if (pose_lying_set_flags(w))
                wrestler_add_spirit(w, (s8)w->move_params[0x16]);  // lb +0x3A2
            wrestler_settle_pose(w);
            return;
        }
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        return;
    case 5:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(g_cur_wrestler, 14);
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x2B settle
        return;
    default:
        return;
    }
}

// N64 0x800DCB54: the body of state_65_apron_move (and 0x66): a dive off the apron: move 222 (state 0x65) or 223,
// aimed with dive_aim, a slide into place, the hit test each frame, the flight, then the landing.
// - Step 0: wrestler_start_move(222 in 0x65, else 223), its animation 0 (mode 3), move_stat_count(w, 0),
//   dive_aim on the opponent, pair_scripted_place alone, step 1.
// - Step 1: at the end of the slide step 2.
// - Step 2: the slot's frame bit cleared; special_move_kind on the opponent: step 3. Falls through.
// - Steps 2-3: aerial_step; at the end of the animation the last frame; still at step 2 (missed):
//   wrestler_set_generic_move(35), self-hit, spirit by move_params +0x16 when lying, wrestler_settle_pose; at step 3:
//   settle (0x2B).
void state_65_apron_move_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s16 move = (w->state == state::ApronMove) ? 222 : 223;  // (state != 0x65 ? -1 : 0) & 0xDF | 0xDE
        wrestler_start_move(w, (s8)g_cur_slot, move);
        s16 anim = anim_style(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        move_stat_count(g_cur_wrestler, 0);
        dive_aim(g_cur_wrestler, g_cur_opponent);
        pair_scripted_place(g_cur_wrestler, nullptr);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 1:
        if (!(u8)pair_slide_step(w, nullptr))
            return;
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 2:
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit.
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)(s32)(s8)g_cur_slot));
        if (special_move_kind(w, g_cur_opponent))
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 3:
        aerial_step(g_cur_wrestler, g_cur_opponent);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        w = g_cur_wrestler;
        if (w->state_step == 2) {  // missed
            wrestler_set_generic_move(w, 35);
            apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_wrestler);
            if (pose_lying_set_flags(w))
                wrestler_add_spirit(w, (s8)w->move_params[0x16]);  // lb +0x3A2
            wrestler_settle_pose(w);
            return;
        }
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        return;
    default:
        return;
    }
}

// N64 0x800DCD64: body of state 0x67 (state_67_apron_dive_move271): an attack from the apron down to the floor with move 224.
// - Step 0: move 224, its animation (mode 3), move_stat_count, step 1.
// - Step 1: clears this slot's frame bit; from anim_player[8] on, the location moves from the apron (flags_lo
//   0x80) to the floor (0x100); a hit by special_move_kind goes to step 2.
// - Steps 1 and 2: flags_hi 0x800 set, cleared again from anim_player[9] on together with the bounds (4.0,
//   joints 0xFFFFE). At the animation's end: still in step 1 (a miss) the move lands on the wrestler himself
//   (wrestler_set_generic_move 35, apply_damage, spirit when lying, wrestler_settle_pose); otherwise state 43 (0x2B).
void state_67_apron_dive_move271_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        wrestler_start_move(w, (s8)g_cur_slot, 224);
        wrestler_set_anim(w, anim_style(w, 0), 3);
        move_stat_count(w, 0);
        w->state_step++;
        [[fallthrough]];
    case 1:
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit.
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)(s8)g_cur_slot));
        // anim_player[8] (+0x370, lbu): the start of the active window.
        if (!(w->anim_frame < (s32)w->anim_player[8])) {
            // Off the apron (0x80) onto the floor (0x100); the original also ands flags_hi with -1 and ors 0.
            w->flags_lo = (w->flags_lo & ~(u32)flags_lo::OnApron) | flags_lo::OnFloor;
        }
        if (special_move_kind(w, g_cur_opponent))
            w->state_step++;
        [[fallthrough]];
    case 2:
        w->flags_hi |= flags_hi::Airborne;  // the original also ors 0 into flags_lo
        // anim_player[9] (+0x371, lbu): the end of the active window.
        if (!(w->anim_frame < (s32)w->anim_player[9])) {
            w->flags_hi &= ~(u32)flags_hi::Airborne;  // the original also ands flags_lo with -1
            keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        }
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->state_step == 1) {
            // Missed: the move's crash lands on the wrestler himself.
            wrestler_set_generic_move(w, 35);
            apply_damage(w, w, w);
            if (pose_lying_set_flags(w))
                wrestler_add_spirit(w, (s8)w->move_params[0x16]);  // +0x3A2, lb
            wrestler_settle_pose(w);
        } else {
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        }
        return;
    default:
        return;
    }
}

// N64 0x800DCFBC: body of state 0x68 (state_68_apron_dive_move272): a running attack from the apron with move 225.
// - Step 0: move 225, its animation (mode 3), move_stat_count, facing = dive_aim toward the opponent, step 1; done.
// - Step 1: clears this slot's frame bit; a hit by special_move_kind goes to step 2.
// - Steps 1 and 2: aerial_step. At the animation's end: still in step 1 (a miss) the move lands on the
//   wrestler himself (wrestler_set_generic_move 35, apply_damage, spirit when lying, wrestler_settle_pose); otherwise
//   state 43 (0x2B).
void state_68_apron_dive_move272_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        wrestler_start_move(w, (s8)g_cur_slot, 225);
        wrestler_set_anim(w, anim_style(w, 0), 3);
        move_stat_count(w, 0);
        w->facing = dive_aim(w, g_cur_opponent);
        w->state_step++;
        return;
    case 1:
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit.
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)(s8)g_cur_slot));
        if (special_move_kind(w, g_cur_opponent))
            w->state_step++;
        [[fallthrough]];
    case 2:
        aerial_step(w, g_cur_opponent);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->state_step == 1) {
            // Missed: the move's crash lands on the wrestler himself.
            wrestler_set_generic_move(w, 35);
            apply_damage(w, w, w);
            if (pose_lying_set_flags(w))
                wrestler_add_spirit(w, (s8)w->move_params[0x16]);  // +0x3A2, lb
            wrestler_settle_pose(w);
        } else {
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        }
        return;
    default:
        return;
    }
}

// N64 0x800DD188: body of state 0x6A (state_6A_running_flying_move): a corner run that ends in move 231.
// - Step 0: corner_run_step each frame; once it returns non-zero: move 231, its animation (mode 1),
//   move_stat_count, dive_aim toward the opponent (result not used), step 1; done.
// - Step 1: clears this slot's frame bit; a hit by special_move_kind goes to step 2.
// - Steps 1 and 2: aerial_step. At the animation's end: still in step 1 (a miss) the move lands on the
//   wrestler himself (wrestler_set_generic_move 35, apply_damage, spirit when lying, wrestler_settle_pose); otherwise
//   state 43 (0x2B).
void state_6A_running_flying_move_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        if (corner_run_step(w, g_cur_opponent)) {
            wrestler_start_move(w, (s8)g_cur_slot, 231);
            wrestler_set_anim(w, anim_style(w, 0), 1);
            move_stat_count(w, 0);
            dive_aim(w, g_cur_opponent);  // result not used here (state 0x68 stores it in facing)
            w->state_step++;
        }
        return;
    case 1:
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit.
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)(s8)g_cur_slot));
        if (special_move_kind(w, g_cur_opponent))
            w->state_step++;
        [[fallthrough]];
    case 2:
        aerial_step(w, g_cur_opponent);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->state_step == 1) {
            // Missed: the move's crash lands on the wrestler himself.
            wrestler_set_generic_move(w, 35);
            apply_damage(w, w, w);
            if (pose_lying_set_flags(w))
                wrestler_add_spirit(w, (s8)w->move_params[0x16]);  // +0x3A2, lb
            wrestler_settle_pose(w);
        } else {
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        }
        return;
    default:
        return;
    }
}

// N64 0x800DD370: body of state 0x69 (state_69_apron_to_ring_move): an attack from the apron whose move goes
// by what the opponent is doing.
// - Step 0: the move: with the opponent's flags_hi 0x6000, by the opponent's state: 0x38 / 0x39 -> 227;
//   0x3C-0x3F -> 226 when the move of the wrestler the opponent is tied to (the opponent's own with flags_hi
//   0x2000, else its +0x353 slot's) has flag 0x800000, else 227; 0x72 / 0x73 -> 226; 0x75 -> 234 while its
//   step is below 3 and its flags_lo has 0x40, else 226; others 226. Without flags_hi 0x6000:
//   move_allowed(w, o, 228) non-zero -> 228, else 227 with the opponent's flags_lo 0x400000, else 226.
//   Then the move, its animation (mode 3), move_stat_count, dive_aim (result not used), step 1; done.
// - Step 1: clears this slot's frame bit; a hit by special_move_kind goes to step 2.
// - Steps 1 and 2: aerial_step. At the animation's end: still in step 1 (a miss) the move lands on the
//   wrestler himself (wrestler_set_generic_move 35, apply_damage, spirit when lying, wrestler_settle_pose); otherwise
//   state 43 (0x2B).
void state_69_apron_to_ring_move_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        Wrestler *o = g_cur_opponent;
        s16 move;
        // The original also tests flags_lo & 0 (never set).
        if (o->flags_hi & flags_hi::InHold) {
            move = 226;
            switch ((s16)(o->state - state::PinAttacker)) {  // the original switches on (s16)(state - 0x38), unsigned < 62
            case 0:   // 0x38 pin_attacker
            case 1:   // 0x39 pin_defender
                move = 227;
                break;
            case 4:   // 0x3C hold
            case 5:   // 0x3D held
            case 6:   // 0x3E pin_attacker
            case 7: { // 0x3F pin_defender
                u32 their_move;
                // The original also tests flags_lo & 0 (never set).
                if (o->flags_hi & flags_hi::Holding) {
                    their_move = o->move;
                } else {
                    if ((u32)(s32)o->opponent >= 4) RV_UNDECOMPILED("opponent slot out of range");  // the original does not check
                    their_move = g_wrestlers[o->opponent].move;
                }
                // As the original computes it: (-(flag clear) & 0xE3) | 0xE2, i.e. 227 when clear, 226 when set.
                move = (s16)((((their_move & 0x800000) == 0) ? 0xE3 : 0) | 0xE2);
                break;
            }
            case 58:  // 0x72 hold_for_partner
            case 59:  // 0x73 carried_escape
                move = 226;
                break;
            case 61:  // 0x75 carry_carried
                // The original also tests flags_hi & 0 (never set).
                if (o->state_step < 3 && (o->flags_lo & flags_lo::InRing))
                    move = 234;
                break;
            default:
                break;
            }
        } else if (move_allowed(w, o, 228)) {
            move = 228;
        } else {
            // The original also tests flags_hi & 0 (never set).
            move = (g_cur_opponent->flags_lo & flags_lo::Down) ? 227 : 226;
        }
        wrestler_start_move(w, (s8)g_cur_slot, move);
        wrestler_set_anim(w, anim_style(w, 0), 3);
        move_stat_count(w, 0);
        dive_aim(w, g_cur_opponent);  // result not used here
        w->state_step++;
        return;
    }
    case 1:
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit.
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)(s8)g_cur_slot));
        if (special_move_kind(w, g_cur_opponent))
            w->state_step++;
        [[fallthrough]];
    case 2:
        aerial_step(w, g_cur_opponent);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->state_step == 1) {
            // Missed: the move's crash lands on the wrestler himself.
            wrestler_set_generic_move(w, 35);
            apply_damage(w, w, w);
            if (pose_lying_set_flags(w))
                wrestler_add_spirit(w, (s8)w->move_params[0x16]);  // +0x3A2, lb
            wrestler_settle_pose(w);
        } else {
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        }
        return;
    default:
        return;
    }
}

// N64 0x800DD6B4: body of state 0x63 (state_63_running_move_off_the_side): a dive from the ring to the floor (moves 218 /
// 219), or move 220 instead.
// - Step 0: with flags86 bit 0, the input byte 0x800FAF78 non-zero, the header trait (attrs +0x3C) 0x80000000
//   and flags86 bit 3 clear: move 220, its animation (mode 1), step 4; done. Otherwise move 218 (no flags86
//   bit 0) or 219, its animation (mode 1), move_stat_count, step 1.
// - Step 1: at the animation's end, the move's second animation (mode 1), step 2.
// - Step 2: clears this slot's frame bit; from anim_player[8] on, flags_lo 0x40 (in the ring) -> 0x100 (floor);
//   a hit by special_move_kind goes to step 3; while anim_player[6] is not 2, flags_lo back to 0x40.
// - Steps 2 and 3: flags_hi 0x800 set, wrestlers_knock_off_apron (skip flags_hi 0x10, hit bits 0x800000); from
//   anim_player[9] on, flags_hi 0x800 cleared and, with anim_player[6] 2, the bounds (4.0, joints 0xFFFFE).
//   At the animation's end: still in step 2 (a miss) the move lands on the wrestler himself
//   (wrestler_set_generic_move 35, apply_damage, spirit when lying, wrestler_settle_pose); otherwise state 43 (0x2B).
// - Step 4: at the animation's end, apply_damage(w, w, o), the last frame, state 43, move_stat_count,
//   move_use_count.
void state_63_running_move_off_the_side_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {  // the original's jump table takes steps 0-4 (unsigned compare)
    case 0: {
        s16 move;
        u16 dive_flags = w->flags86;  // +0x28, lhu
        if (!(dive_flags & flags86::Directed)) {
            move = 218;
        } else if (mem_s8(A_CUR_IN_BYTE) == 0) {  // 0x800FAF78: an s8 input byte (No Mercy's ctx->in_byte?)
            move = 219;
        } else if (!(mem_u32(w->attrs + 0x3C) & 0x80000000u)) {
            // attrs holds an N64 address: the header's 64-bit traits at +0x38 (high word tested with 0, never set).
            move = 219;
        } else if (dive_flags & flags86::ToCorner) {
            move = 219;
        } else {
            wrestler_start_move(w, (s8)g_cur_slot, 220);
            wrestler_set_anim(w, anim_style(w, 0), 1);
            w->state_step = 4;
            return;
        }
        wrestler_start_move(w, (s8)g_cur_slot, move);
        wrestler_set_anim(w, anim_style(w, 0), 1);
        move_stat_count(w, 0);
        w->state_step++;
        return;
    }
    case 1:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, anim_style(w, 1), 1);
        w->state_step++;
        return;
    case 2:
        // 0x800FABD8: the frame bits (No Mercy's g_frame_bits); 0x800E3F20: u32 per slot, the slot's bit.
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)(s8)g_cur_slot));
        // anim_player[8] (+0x370, lbu): the start of the active window.
        if (!(w->anim_frame < (s32)w->anim_player[8])) {
            // Out of the ring (0x40) onto the floor (0x100); the original also ands flags_hi with -1 and ors 0.
            w->flags_lo = (w->flags_lo & ~(u32)flags_lo::InRing) | flags_lo::OnFloor;
        }
        if (special_move_kind(w, g_cur_opponent))
            w->state_step++;
        // anim_player[6] (+0x36E, lbu): ? 2 once the dive has left the ring.
        if (w->anim_player[6] != 2) {
            // Back in the ring; the original also ands flags_hi with -1 and ors 0.
            w->flags_lo = (w->flags_lo & ~(u32)flags_lo::OnFloor) | flags_lo::InRing;
        }
        [[fallthrough]];
    case 3:
        w->flags_hi |= flags_hi::Airborne;  // the original also ors 0 into flags_lo
        // a1 is not set by the original (the u64 goes in a2 / a3); the fifth argument is 0x800000.
        wrestlers_knock_off_apron(w, 0x0000001000000000ull, hit_flags::OffApron);
        // anim_player[9] (+0x371, lbu): the end of the active window.
        if (!(w->anim_frame < (s32)w->anim_player[9])) {
            w->flags_hi &= ~(u32)flags_hi::Airborne;  // the original also ands flags_lo with -1
            if (w->anim_player[6] == 2)
                keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        }
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->state_step == 2) {
            // Missed: the move's crash lands on the wrestler himself.
            wrestler_set_generic_move(w, 35);
            apply_damage(w, w, w);
            if (pose_lying_set_flags(w))
                wrestler_add_spirit(w, (s8)w->move_params[0x16]);  // +0x3A2, lb
            wrestler_settle_pose(w);
        } else {
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        }
        return;
    case 4:
        if (w->anim_frames_left > 0)
            return;
        apply_damage(w, w, g_cur_opponent);
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x2B settle
        move_stat_count(w, 0);
        move_use_count(w);
        return;
    default:
        return;
    }
}

// N64 0x800DECAC: walking along the apron.
// - `mode` 0: zeroes this slot's hold counter (0x800F98D0) and returns 0.
// - `mode` 1, on the apron (flags_lo 0x80), with the d-pad toward or away along the side (side_input_check)
//   held in `buttons` and may_act_b: counts the hold; from the 13th frame on, when no other wrestler is in
//   state 2 with the same dir, the dir (ring_zone, or ring_zone - 1 & 3 going toward) and flags_hi 0x80 (set
//   going toward, cleared going away) are set and the wrestler goes to state 2; returns 1.
// - No d-pad side or no button: the counter is zeroed.
// - Otherwise 0.
s32 input_apron_dpad(Wrestler *w, s32 buttons, s32 dpad, s32 mode) {
    u8 slot = w->slot;  // lbu
    // 0x800F98D0: s16 per slot, the frames the walk has been held.
    u32 hold_counter = 0x800F98D0u + 2u * (u32)(s32)(s8)slot;
    s16 call_mode = (s16)mode;
    if (call_mode == 0) {
        mem_w16(hold_counter, 0);
        return 0;
    }
    if (call_mode != 1)
        return 0;
    // The original also tests flags_hi & 0 (never set).
    if (!(w->flags_lo & flags_lo::OnApron))  // on the apron
        return 0;
    s32 side = side_input_check(w, (u16)dpad);
    if ((s16)side == 0 || (u16)(buttons & dpad) == 0) {
        mem_w16(hold_counter, 0);
        return 0;
    }
    if (!may_act_b(w, (u16)dpad))
        return 0;
    u16 held = (u16)(mem_u16(hold_counter) + 1);
    mem_w16(hold_counter, held);
    if ((s16)held < 13)
        return 0;
    u16 dir = (u16)w->ring_zone;  // lhu
    if ((s16)side == call_mode)  // 1: toward
        dir = (u16)((dir - 1) & 3);
    s16 i;
    for (i = 0; i < 4; i = (s16)(i + 1)) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // no wrestler in this slot (the roster word)
            continue;
        if (other->state != state::ApronCornerWalk)
            continue;
        if (other->dir == (s16)dir)
            break;
    }
    if (i != 4)  // someone is already walking that stretch
        return 0;
    w->flags_hi &= ~(u32)flags_hi::CounterClockwise;  // the original also ands flags_lo with -1
    if ((s16)side == 1)
        w->flags_hi |= flags_hi::CounterClockwise;  // the original also ors 0 into flags_lo
    w->dir = (s16)dir;
    wrestler_set_state_now(w, state::ApronCornerWalk);  // 0x02 (state_02_apron_corner_walk, the apron walk)
    return 1;
}

// N64 0x800DEEE8: whether input_apron_dpad may start: 1 when wrestler_may_act; otherwise 1 unless `dpad` holds the
// direction for the wrestler's side: slot bit 0x02 set, zone 0 -> 0x200, zone 1 -> 0x400; slot bit 0x02 clear,
// zone 2 -> 0x100, zone 3 -> 0x800 (any other zone: 1).
u8 may_act_b(Wrestler *w, u16 dpad) {
    if (wrestler_may_act(w))
        return 1;
    u16 mask = 0;
    if (w->slot & 0x2) {
        if (w->ring_zone == ring_side::Far)
            mask = btn::DLeft;
        else if (w->ring_zone == ring_side::Right)
            mask = btn::DDown;
    } else {
        if (w->ring_zone == ring_side::Near)
            mask = btn::DRight;
        else if (w->ring_zone == ring_side::Left)
            mask = btn::DUp;
    }
    return (mask & dpad) == 0 ? 1 : 0;
}

// N64 0x800DEF84: C-up at the ropes. Returns 1 when it started a state (or a tag), 0 when not.
// - In the ring (flags_lo 0x40) with pressed 0x08 and the 8-way d-pad direction's bit (table 0x800E3CEE)
//   in buttons & dpad: dir = dpad_to_side; a tag (tag_try_partner) or state 96 (0x60 climb).
// - On the apron (flags_lo 0x80): dir = ring_zone_of(point_120). With pressed 0x08 and the side's bit
//   (table 0x800E3CD8) in buttons & dpad: in a tag match a tag (tag_try_partner), else partner_in_move when
//   illegal_check, else illegal_man_leave (1 if it acts); then illegal_check -> state 97 (0x61 drop_down).
//   Otherwise, with the side's other bit (table 0x800E3CD0) and may_leave_ring: dir =
//   dpad_to_side_any, state 96.
// - On the floor (flags_lo 0x100) with pressed 0x08: dir = ring_zone_of(point_120); with the side's bit
//   (0x800E3CD8) in buttons & dpad and illegal_check: state 97.
u8 input_c_up(Wrestler *w, u16 buttons, u16 pressed, u16 dpad) {
    // The original also tests flags_hi & 0 (never set) with each flags_lo test.
    if ((w->flags_lo & flags_lo::InRing) && (pressed & btn::CUp)) {
        u16 toward = (u16)(buttons & dpad);
        s16 direction = dpad_dir8(dpad);
        // 0x800E3CEE: u16 per 8-way direction, the d-pad bits that count as C-up toward the ropes.
        if (mem_u16(A_DPAD_BUTTONS + (u32)((s32)direction * 2)) & toward) {
            w->dir = (s16)dpad_to_side(toward);
            if (tag_try_partner(w, buttons))
                return 1;
            wrestler_set_state_now(w, state::DropDown);  // 0x60 climb
            return 1;
        }
    }
    if (w->flags_lo & flags_lo::OnApron) {  // on the apron
        s32 zone = ring_zone_of(&w->point_120);
        w->dir = (s16)zone;
        if (pressed & btn::CUp) {
            // 0x800E3CD8: u16 per side, the d-pad bit away from the ring.
            if (mem_u16(A_SIDE_IN_DPAD + (u32)((s32)(s16)zone * 2)) & (u16)(buttons & dpad)) {
                if ((u16)(g_match_type >> 16) & (u16)(match_type::Tag >> 16)) {  // tag match (lhu: the high half of the match type)
                    if (tag_try_partner(w, buttons))
                        return 1;
                    if (illegal_check(w)) {
                        partner_in_move(w);
                    } else if ((u8)illegal_man_leave(w)) {
                        return 1;
                    }
                }
                if (illegal_check(w)) {
                    wrestler_set_state_now(w, state::ClimbOnto);  // 0x61 drop_down
                    return 1;
                }
            }
            // 0x800E3CD0: u16 per side, the d-pad bit toward the ring.
            if (mem_u16(A_SIDE_DPAD + (u32)((s32)w->dir * 2)) & (u16)(buttons & dpad)) {
                if (may_leave_ring(w)) {
                    w->dir = dpad_to_side_any(w, dpad);
                    wrestler_set_state_now(w, state::DropDown);  // 0x60 climb
                    return 1;
                }
            }
        }
    }
    if (!(w->flags_lo & flags_lo::OnFloor))  // on the floor
        return 0;
    if (!(pressed & btn::CUp))
        return 0;
    s32 zone = ring_zone_of(&w->point_120);
    w->dir = (s16)zone;
    if (!(mem_u16(A_SIDE_IN_DPAD + (u32)((s32)(s16)zone * 2)) & (u16)(buttons & dpad)))
        return 0;
    if (illegal_check(w)) {
        wrestler_set_state_now(w, state::ClimbOnto);  // 0x61 drop_down
        return 1;
    }
    return 0;
}

// N64 0x800DF924: whether the wrestler may climb the turnbuckle: 1 in special mode (flags_lo 0x80000), with the
// header trait 0x20000 (attrs +0x3C), or when the opponent is in state 117 (0x75 carry_carried); else 0.
u8 can_climb_turnbuckle(Wrestler *w, Wrestler *o) {
    u8 may = 0;
    // The original also tests flags_hi & 0 (never set).
    if (w->flags_lo & flags_lo::FinisherMode)
        may = 1;
    // attrs holds an N64 address: the header's 64-bit traits at +0x38 (high word tested with 0, never set).
    if (mem_u32(w->attrs + 0x3C) & 0x20000)
        may = 1;
    else if (o->state == state::CarryDefender)  // 0x75 carry_carried
        may = 1;
    return may;
}

// N64 0x800DFC8C: a strike at the opponent across the ropes: the apron strike state by the d-pad or by where
// the opponent is. `rec` is the RDRAM record 0x800F9B08 (its +12: the facing toward the opponent).
// - The side's away bit (0x800E3CD8) in buttons: state 27 (0x1B apron_strike); its toward bit (0x800E3CD0):
//   state 28.
// - Else the opponent in the ring (flags_lo 0x40): 27; on the floor (0x100): 28; on the apron (0x80):
//   flags_hi 0x80 set when angle_diff(facing, the facing toward the opponent) is not positive, cleared
//   otherwise, and state 29. Otherwise nothing.
void apron_strike_start(Wrestler *w, Wrestler *o, u16 buttons, u32 rec) {
    s32 side_offset = (s32)w->ring_zone * 2;  // lh
    // 0x800E3CD8 / 0x800E3CD0: u16 per side, the d-pad bits away from / toward the ring.
    if (mem_u16(A_SIDE_IN_DPAD + (u32)side_offset) & buttons) {
        wrestler_set_state_now(w, state::ApronStrikeIntoRing);  // 0x1B apron_strike
        return;
    }
    if (mem_u16(A_SIDE_DPAD + (u32)side_offset) & buttons) {
        wrestler_set_state_now(w, state::ApronStrikeDownToFloor);  // 0x1C
        return;
    }
    // The original also tests flags_hi & 0 (never set) with each flags_lo test.
    if (o->flags_lo & flags_lo::InRing) {
        wrestler_set_state_now(w, state::ApronStrikeIntoRing);  // 0x1B apron_strike
        return;
    }
    if (o->flags_lo & flags_lo::OnFloor) {
        wrestler_set_state_now(w, state::ApronStrikeDownToFloor);  // 0x1C
        return;
    }
    if (!(o->flags_lo & flags_lo::OnApron))
        return;
    w->flags_hi &= ~(u32)flags_hi::CounterClockwise;  // the original also ands flags_lo with -1
    if (angle_diff(w->facing, mem_s32(rec + 12)) <= 0)
        w->flags_hi |= flags_hi::CounterClockwise;  // the original also ors 0 into flags_lo
    wrestler_set_state_now(w, state::ApronStrikeAlongApron);  // 0x1D
}

// N64 0x800E0420: the ground grapple on a downed opponent (World Tour's cover_try).
// - Allowed with rule bit 0x01000000 (upper halfword 0x100) or with flags_lo 0x40 (in the ring); not with
//   flags_lo 0x03.
// - Both wrestlers must share a place bit of 0x140, the opponent must be down (flags_lo 0x400000) without
//   flags_hi 0x10, and `distance` must be below the distance to the opponent's body plus 100.
// - Then flags_hi 0x02000000 is cleared and the pair goes to states 0x36 / 0x37. Returns 1 when it starts.
u8 cover_try(Wrestler *w, Wrestler *o, f32 distance) {
    // lhu of g_match_rules' upper halfword, bit 0x100.
    if (!((u16)(g_match_rules >> 16) & (u16)(match_rules::FallsCountAnywhere >> 16)) && !(w->flags_lo & flags_lo::InRing))  // (the flags_hi half is 0)
        return 0;
    if (w->flags_lo & flags_lo::Spare)  // (the flags_hi half is 0)
        return 0;
    if (!(w->flags_lo & o->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)))  // a place both share (the flags_hi half is 0)
        return 0;
    if (!(o->flags_lo & flags_lo::Down))  // the opponent is down
        return 0;
    if (o->flags_hi & flags_hi::Busy)
        return 0;
    f32 body = lying_body_dist(&o->pos, &w->point_120, o->facing);
    if (!((f64)distance < (f64)body + 100.0))  // 0x800E76D0 = 100.0
        return 0;
    w->flags_hi &= (u32)~flags_hi::FromCrouch;
    wrestler_pair_set_state_move(w, state::CoverFromStanding, o, state::PinStartDefender);  // cover_from_standing / ground_grappled (0x36 / 0x37)
    return 1;
}

// N64 0x800E0590: C-Left (buttons bit 0x02) next to a downed opponent: flips the opponent over.
// - The opponent must be down (flags_lo 0x400000) without flags_hi 0x10.
// - Both must share flags_lo 0x40 or 0x100.
// - The distance in the record at `opp_rec` (+4, f32) must be below the distance to the opponent's body
//   plus 100.
// - Then weapon_release and the pair goes to states 0x30 / 0x31. Returns 1 when it starts.
// No Mercy: input_c_left_held (0x8013EE00). There the flip (0x36 / 0x37, reach by
// running_ground_attack_check 100) is one case of C-left: before it the guest referee's calls and the
// weapon use, after it the spin of a dazed opponent (Revenge does that in input_l), the place-on-top at a
// slumped one, the guest referee's fouls and count, and a taunt.
u8 input_flip_opponent(Wrestler *w, Wrestler *o, u16 buttons, u32 opp_rec) {
    if (!(buttons & btn::CLeft))
        return 0;
    if (!(o->flags_lo & flags_lo::Down))  // the opponent is down (the flags_hi half is 0)
        return 0;
    if (o->flags_hi & flags_hi::Busy)
        return 0;
    u32 shared_flags = w->flags_lo & o->flags_lo;  // (the flags_hi halves of the masks are 0)
    if (!(shared_flags & flags_lo::InRing) && !(shared_flags & flags_lo::OnFloor))
        return 0;
    f32 distance = mem_f32(opp_rec + 4);
    f32 body = lying_body_dist(&o->pos, &w->point_120, o->facing);
    if (!((f64)distance < (f64)body + 100.0))  // 0x800E76D8 = 100.0
        return 0;
    weapon_release(w);
    wrestler_pair_set_state_move(w, state::FlipDownedOpponentAttacker, o, state::FlipDownedOpponentDefender);  // cover_from_standing / flipped (0x30 / 0x31)
    return 1;
}

// N64 0x800E0780: with button bit 0x2000 in `buttons` and SPECIAL on (flags_lo 0x80000), ends SPECIAL
// and sets the spirit back to 50.
void spirit_reset_special(Wrestler *w, u16 buttons) {
    if (!(buttons & btn::Z))
        return;
    if (!(w->flags_lo & flags_lo::FinisherMode))  // (the flags_hi half is 0)
        return;
    w->flags_lo &= (u32)~flags_lo::FinisherMode;
    w->spirit = 50;
}

// N64 0x800E09DC: body of state_42_stance (the handler only calls it): getting up from the ground, with
// the chance to grab the downed opponent on the way up.
// - Every frame: wrestler_slide 4.0 and keep_in_bounds_self 2.0.
// - Step 0: the get-up animation (get_up_anim, mode 6), step 1.
// - Step 1: on the last frame the animation's end, animation 3896 at mode 1, step 3.
// - Step 2: get_up_anim (result unused), step 3, and on into step 3.
// - Step 3: unless the match is decided, with button 0x8000 held: the ground grapple (states 0x3A /
//   0x3B) on a downed opponent within reach (flags_lo 0x09 needs a direction 0xF00 too); with
//   0xC000 held and flags_lo 0x80000 ground_side 16. Else with the input byte (0x800FAF78) state 0x17
//   at step 2. Else (and when the match is decided) stance_turn_anim toward the opponent and step 4.
// - Step 4: the turn of stance_turn_anim; at the end of the animation its end and state 0x2B.
void state_42_crouch_after_get_up_body() {
    wrestler_slide(g_cur_wrestler, 4.0f);
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);
    switch (g_cur_wrestler->state_step) {
    case 0:
        wrestler_set_anim(g_cur_wrestler, get_up_anim(g_cur_wrestler), 6);
        g_cur_wrestler->state_step++;
        break;
    case 1:
        if (g_cur_wrestler->anim_frames_left != 1)
            break;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_anim(g_cur_wrestler, 3896, 1);
        g_cur_wrestler->state_step = 3;
        break;
    case 2:
        get_up_anim(g_cur_wrestler);
        g_cur_wrestler->state_step++;
        // fall through
    case 3:
        if (!match_can_interrupt()) {
            u16 buttons = g_cur_buttons;
            if (buttons & btn::A) {
                Wrestler *o = g_cur_opponent;
                Wrestler *w = g_cur_wrestler;
                // 0x800F9B0C: f32, the distance to the opponent (+4 of the record at 0x800F9B08).
                f32 distance = mem_f32(A_OPP_DISTANCE);
                u8 grabbed = 0;
                if (!(o->flags_hi & flags_hi::Busy) && (o->flags_lo & flags_lo::Down)) {  // the opponent is down
                    f32 body = lying_body_dist(&o->pos, &w->point_120, o->facing);
                    if ((f64)distance < (f64)body + 100.0  // 0x800E76F8 = 100.0
                        && (w->flags_lo & o->flags_lo & (flags_lo::InRing | flags_lo::OnFloor))  // a place both share
                        && (!(w->flags_lo & flags_lo::Noncombatant) || (buttons & btn::DPad))) {
                        w->flags_hi &= (u32)~flags_hi::FromCrouch;
                        wrestler_pair_set_state_move(w, state::GroundGrappleAttacker, o, state::GroundGrappleDefender);  // ground_grapple_approach / ground_grappled (0x3A / 0x3B)
                        w->ground_side = 0;
                        if ((buttons & (btn::A | btn::B)) == (btn::A | btn::B) && (w->flags_lo & flags_lo::FinisherMode))
                            w->ground_side = 16;
                        grabbed = 1;
                    }
                }
                if (grabbed) {
                    g_cur_wrestler->flags_hi |= flags_hi::FromCrouch;
                    break;
                }
            }
            // 0x800FAF78: an s8 input byte (No Mercy's ctx->in_byte).
            if (mem_s8(A_CUR_IN_BYTE) != 0) {
                wrestler_set_state_now(g_cur_wrestler, state::Taunt);  // taunt (0x17)
                g_cur_wrestler->state_step = 2;
                break;
            }
        }
        // 0x800F9B14: s32, the facing toward the opponent.
        // ? The original leaves a2 (the fallback animation) unset for this call; 0 stands in for it.
        stance_turn_anim(g_cur_wrestler, mem_s32(A_FACING_TO_OPPONENT), 0);
        g_cur_wrestler->state_step++;
        break;
    case 4:
        g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // settle (0x2B)
        break;
    default:
        break;
    }
}

// N64 0x800E0D60: body of the get-up state (World Tour's state_43_get_up_body): up from the ground,
// with a getup attack, a grapple or a turn toward the opponent, while counting how long buttons
// 0x8000 / 0x4000 are held (per-slot s16 at 0x800FADBE / 0x800F9B70) and gathering the directions
// held with them (0x800FAF8E).
// - Every frame: wrestler_slide 4.0 and keep_in_bounds_self 2.0.
// - Step 0: the get-up animation (mode 6), the three per-slot counters cleared, count_timer 150,
//   flags_hi 0x01000000 off, step 1, and on into step 1.
// - Step 1: at the end of the animation its end; unless the match is decided, with button 0x10 and
//   (wrestler_may_act or flags_lo 0x100) animation 3896 and step 2; else step 3 with flags_lo
//   0x10000000 (run again).
// - Step 2: opponent_switch_nearest and the turn toward the opponent (113 per frame, flags_hi 0x01 on arrival).
//   - With the input byte: state 0x17 (step 2).
//   - Button 0x20 without flags_lo 0x01: animation 3897, step 5.
//   - count_timer counts down; without button 0x10 step 3.
//   - With it: when the time is out or (not wrestler_may_act and flags_lo 0x40) step 3; else button 0x8000
//     gives state 0x21 (flags_lo 0x09) or 0x44 (step 7), button 0x4000 state 0x21.
// - Step 3: stance_turn_anim toward the opponent, step 4.
// - Step 4: the turn; at the end of the animation step 6.
// - Step 5: at the end of the animation step 6.
// - After the steps (not after the ones that return): the held counters and directions.
// - Then at step 6: flags_hi 0x200 off, the animation's end, and when the wrestler may act (or flags_lo 0x100)
//   state 0x1E (0x8000 held with flags_lo 0x09: flags_hi 0x01000000 and the 0x4000 count takes the 0x8000
//   count; or 0x4000 held) or 0x44 (0x8000 held) at step 1; otherwise state 0x2B.
void state_43_get_up_body() {
    wrestler_slide(g_cur_wrestler, 4.0f);
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);
    Wrestler *w;
    switch (g_cur_wrestler->state_step) {
    case 0: {
        wrestler_set_anim(g_cur_wrestler, get_up_anim(g_cur_wrestler), 6);
        u32 slot_offset = 2u * (u32)(s32)(s8)g_cur_slot;
        mem_w16(A_HELD_FRAMES_A + slot_offset, 0);  // frames 0x8000 held
        mem_w16(A_STRIKE_HOLD_FRAMES + slot_offset, 0);  // frames 0x4000 held
        mem_w16(A_DPAD_WORD + slot_offset, 0);  // directions held with them
        w = g_cur_wrestler;
        w->count_timer = 150;
        w->flags_hi &= (u32)~flags_hi::StrikeFromA;
        w->state_step++;
    }
        // fall through
    case 1:
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        anim_end_apply(g_cur_wrestler);
        if (!match_can_interrupt() && (g_cur_buttons & btn::R)
            && (wrestler_may_act(g_cur_wrestler) || (g_cur_wrestler->flags_lo & flags_lo::OnFloor))) {
            wrestler_set_anim(g_cur_wrestler, 3896, 1);
            g_cur_wrestler->state_step++;
            break;
        }
        w = g_cur_wrestler;
        w->state_step = 3;
        w->flags_lo |= flags_lo::RunAgain;  // run the state again this frame (the flags_hi half is 0)
        break;
    case 2:
        opponent_switch_nearest(g_cur_wrestler, g_cur_pressed);
        // 0x800F9B14: s32, the facing toward the opponent.
        wrestler_turn_toward(g_cur_wrestler, mem_s32(A_FACING_TO_OPPONENT), 113, 0x100000000ull);
        // 0x800FAF78: an s8 input byte (No Mercy's ctx->in_byte).
        if (mem_s8(A_CUR_IN_BYTE) != 0) {
            wrestler_set_state_now(g_cur_wrestler, state::Taunt);  // taunt (0x17)
            g_cur_wrestler->state_step = 2;
            return;
        }
        if ((g_cur_buttons & btn::L) && !(g_cur_wrestler->flags_lo & flags_lo::RingsideAlly)) {
            wrestler_set_anim(g_cur_wrestler, 3897, 1);
            g_cur_wrestler->state_step = 5;
            return;
        }
        w = g_cur_wrestler;
        w->count_timer = (u16)(w->count_timer - 1);
        if (!(g_cur_buttons & btn::R)) {
            w->state_step++;
            break;
        }
        if ((s16)w->count_timer < 0
            || (!wrestler_may_act(w) && (g_cur_wrestler->flags_lo & flags_lo::InRing))) {
            g_cur_wrestler->state_step++;
            return;
        }
        if (g_cur_buttons & btn::A) {
            w = g_cur_wrestler;
            if (w->flags_lo & flags_lo::Noncombatant) {
                wrestler_set_state_now(w, state::GetUpAttack);  // getup_attack (0x21)
                return;
            }
            wrestler_set_state_now(w, state::GrappleAttempt);  // grapple_attempt (0x44)
            g_cur_wrestler->state_step = 7;
            return;
        }
        if (g_cur_buttons & btn::B) {
            wrestler_set_state_now(g_cur_wrestler, state::GetUpAttack);  // getup_attack (0x21)
            return;
        }
        break;
    case 3:
        // ? The original leaves a2 (the fallback animation) unset for this call; 0 stands in for it.
        stance_turn_anim(g_cur_wrestler, mem_s32(A_FACING_TO_OPPONENT), 0);
        g_cur_wrestler->state_step++;
        break;
    case 4:
        g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);
        w = g_cur_wrestler;
        if (w->anim_frames_left <= 0)
            w->state_step = 6;
        break;
    case 5:
        w = g_cur_wrestler;
        if (w->anim_frames_left <= 0)
            w->state_step = 6;
        break;
    default:
        break;
    }

    // The held counters: frames 0x8000 / 0x4000 are held (s16 per slot), and the directions (0xF00)
    // held while either runs.
    u32 slot_offset = 2u * (u32)(s32)(s8)g_cur_slot;
    if (g_cur_buttons & btn::A)
        mem_w16(A_HELD_FRAMES_A + slot_offset, (u16)(mem_u16(A_HELD_FRAMES_A + slot_offset) + 1));
    else
        mem_w16(A_HELD_FRAMES_A + slot_offset, 0);
    slot_offset = 2u * (u32)(s32)(s8)g_cur_slot;
    if (g_cur_buttons & btn::B)
        mem_w16(A_STRIKE_HOLD_FRAMES + slot_offset, (u16)(mem_u16(A_STRIKE_HOLD_FRAMES + slot_offset) + 1));
    else
        mem_w16(A_STRIKE_HOLD_FRAMES + slot_offset, 0);
    slot_offset = 2u * (u32)(s32)(s8)g_cur_slot;
    if (mem_u16(A_HELD_FRAMES_A + slot_offset) | mem_u16(A_STRIKE_HOLD_FRAMES + slot_offset))
        mem_w16(A_DPAD_WORD + slot_offset,
                (u16)(mem_u16(A_DPAD_WORD + slot_offset) | (g_cur_buttons & btn::DPad)));
    else
        mem_w16(A_DPAD_WORD + slot_offset, 0);

    w = g_cur_wrestler;
    if (w->state_step != 6)
        return;
    w->flags_hi &= ~(u32)flags_hi::FromTaunt;
    anim_end_apply(w);
    if (wrestler_may_act(g_cur_wrestler) || (g_cur_wrestler->flags_lo & flags_lo::OnFloor)) {
        slot_offset = 2u * (u32)(s32)(s8)g_cur_slot;
        s32 new_state;
        if (mem_s16(A_HELD_FRAMES_A + slot_offset) != 0) {
            w = g_cur_wrestler;
            if (w->flags_lo & flags_lo::Noncombatant) {
                w->flags_hi |= flags_hi::StrikeFromA;
                mem_w16(A_STRIKE_HOLD_FRAMES + slot_offset, mem_u16(A_HELD_FRAMES_A + slot_offset));
                new_state = state::Strike;  // strike (0x1E)
            } else {
                new_state = state::GrappleAttempt;  // grapple_attempt (0x44)
            }
        } else if (mem_s16(A_STRIKE_HOLD_FRAMES + slot_offset) != 0) {
            w = g_cur_wrestler;
            new_state = state::Strike;  // strike (0x1E)
        } else {
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // settle (0x2B)
            return;
        }
        wrestler_set_state_now(w, new_state);
        g_cur_wrestler->state_step = 1;
        return;
    }
    wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // settle (0x2B)
}

// N64 0x800E1634: body of state_8E_side_roll_get_up (the handler only calls it): a roll along the
// ground before getting up.
// - Step 0: without a direction (buttons 0x300) one is chosen from the side the opponent is on
//   (angle_diff of the facing and 0x800F9B14; flipped by flags_lo 0x200000) and written into
//   g_cur_buttons; the roll animation (3869 / 3871, or 3870 / 3872 with flags_lo 0x200000) at mode 6,
//   step 1.
// - Step 1: keep_in_bounds_self; at the end of the animation, without flags_lo 0x200000 the facing
//   turns by 2048; the animation's end; the next roll animation (3873 after 3869-3870, 3874 after
//   3871-3872) at mode 1 and a step of 4.5 along the facing -1024 / +1024 into step_vec; step 2.
// - Step 2: the move by step_vec, keep_in_bounds_self; at the end of the animation flags_lo 0x200000
//   and state 0x43.
void state_8E_side_roll_get_up_body() {
    Wrestler *w = g_cur_wrestler;
    s32 anim;
    s32 angle;
    switch (w->state_step) {
    case 0: {
        if (!(g_cur_buttons & (btn::DLeft | btn::DRight))) {
            s32 side = angle_diff(w->facing, mem_s32(A_FACING_TO_OPPONENT));  // 0x800F9B14: facing toward the opponent
            u8 dir_100;  // 1: direction bit 0x100, 0: 0x200
            if (g_cur_wrestler->flags_lo & flags_lo::FaceDown)  // (the flags_hi half is 0)
                dir_100 = side >= 0;
            else
                dir_100 = side < 0;
            if (dir_100)
                g_cur_buttons = g_cur_buttons | btn::DRight;
            else
                g_cur_buttons = g_cur_buttons | btn::DLeft;
        }
        if (g_cur_wrestler->flags_lo & flags_lo::FaceDown)
            anim = (g_cur_buttons & btn::DLeft) ? 3870 : 3872;
        else
            anim = (g_cur_buttons & btn::DLeft) ? 3869 : 3871;
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 6);
        g_cur_wrestler->state_step++;
        break;
    }
    case 1:
        keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            break;
        if (!(w->flags_lo & flags_lo::FaceDown))  // (the flags_hi half is 0)
            g_cur_wrestler->facing = angle_add(w->facing, 2048);
        anim_end_apply(g_cur_wrestler);
        w = g_cur_wrestler;
        if (w->anim_id >= 3869 && w->anim_id < 3871) {
            anim = 3873;
            angle = angle_add(w->facing, -1024);
        } else if (w->anim_id >= 3871 && w->anim_id < 3873) {
            anim = 3874;
            angle = angle_add(w->facing, 1024);
        } else {
            // ? Any other animation leaves s0 / s1 (the animation and the angle) as the caller left
            // them: the original sets an animation from an unset register.
            RV_UNDECOMPILED("state_8E_side_roll_get_up_body: step 1 with an animation outside 3869-3872");
        }
        wrestler_set_anim(g_cur_wrestler, (s16)anim, 1);
        vec_from_angle(angle, 4.5f, &g_cur_wrestler->step_vec);
        g_cur_wrestler->state_step++;
        break;
    case 2:
        wrestler_translate(w, &w->step_vec);
        keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            break;
        w->flags_lo |= flags_lo::FaceDown;  // (the flags_hi half is 0)
        wrestler_set_state_now(w, state::GetUp);  // get_up (0x43)
        break;
    default:
        break;
    }
}

// N64 0x800E1920: gives a wrestler a weapon.
// - With `flags` bit 0x04 only when the wrestler's attribute record allows it (its 64-bit flags at +0x38: high
//   word bits 0xC0).
// - Picks a free weapon object (object_free_slot; none: returns 0), sets flags_hi 0x10000 (holding) and the
//   slot's object index (s8 per slot at 0x800F99A0).
// - The type: with bit 0x04 4 (attribute bit 0x40) or 6; else 0 for roster 1795 (+0x02), else a random 3-10.
//   Types below 6 set flags_hi 0x20000.
// - The object's holder is the wrestler's slot; with `flags` bit 0x02 its second type byte copies the first.
// - Returns 1.
s32 weapon_pick_type(Wrestler *w, s32 flags) {
    // w->attrs holds the N64 address of the wrestler's attribute record.
    if ((flags & 0x4) && !(mem_u32(w->attrs + 0x38) & 0xC0))  // (the low word's mask is 0)
        return 0;
    s8 obj = object_free_slot();
    if (obj == -1)
        return 0;
    w->flags_hi |= flags_hi::HoldingWeapon;  // holding a weapon
    // s8 per slot at 0x800F99A0: the weapon object each slot holds.
    mem_w8(A_HELD_OBJECT + (u32)(s32)(s8)w->slot, (u8)obj);
    s32 type;
    if (flags & 0x4) {
        type = (mem_u32(w->attrs + 0x38) & 0x40) ? 4 : 6;
    } else if (w->roster_id == 1795) {  // +0x02: the roster id
        type = 0;
    } else {
        s16 roll = rand_pool_next();
        type = (s32)roll % 8 + 3;
    }
    // The weapon objects: 48 bytes each at 0x800F98E0 (+0 type, +1 type, +2 holder slot, +3 flags).
    u32 rec = A_OBJECTS + 48u * (u32)(s32)obj;
    mem_w8(rec + 0, (u8)type);
    if ((s8)type < 6)
        w->flags_hi |= flags_hi::OneHandedWeapon;
    mem_w8(rec + 2, w->slot);
    if (flags & 0x2)
        mem_w8(rec + 1, mem_u8(rec + 0));
    return 1;
}

// N64 0x800E1AD8: resets the four weapon objects (48 bytes each at 0x800F98E0): the type bytes and the
// holder to -1, the flags byte to 0, the seven words from +4 (position and angles) to 0.
void objects_match_init() {
    for (s16 i = 0; i < 4; i++) {
        u32 rec = A_OBJECTS + 48u * (u32)(s32)i;
        mem_w8(rec + 0, 0xFF);
        mem_w8(rec + 1, 0xFF);
        mem_w8(rec + 2, 0xFF);
        mem_w8(rec + 3, 0);
        mem_w32(rec + 0x04, 0);
        mem_w32(rec + 0x0C, 0);
        mem_w32(rec + 0x08, 0);
        mem_w32(rec + 0x10, 0);
        mem_w32(rec + 0x18, 0);
        mem_w32(rec + 0x14, 0);
        mem_w32(rec + 0x1C, 0);
    }
}

// N64 0x800E2090: `taker` takes the weapon `from` holds (the weapon steal): the object index moves to
// the taker's slot (0x800F99A0), the object's holder becomes the taker, and flags_hi 0x30000 moves
// from `from` to `taker`.
void object_hand_over(Wrestler *taker, Wrestler *from) {
    u8 obj = mem_u8(A_HELD_OBJECT + (u32)(s32)(s8)from->slot);
    mem_w8(A_HELD_OBJECT + (u32)(s32)(s8)taker->slot, obj);
    mem_w8(A_OBJECTS + 48u * (u32)(s32)(s8)obj + 2, taker->slot);  // the holder
    taker->flags_hi |= from->flags_hi & (flags_hi::HoldingWeapon | flags_hi::OneHandedWeapon);  // (the flags_lo half of the mask is 0)
    from->flags_hi &= (u32)~(flags_hi::HoldingWeapon | flags_hi::OneHandedWeapon);
}

// N64 0x800E212C: drops the weapon the wrestler holds (flags_hi 0x10000), at the start of most input actions.
// - flags_hi 0x30000 off, the object's holder to -1.
// - object_model_update with no holder.
// - The object's flags byte gets 0x01 (0x09 with flags_lo 0x40, in the ring).
void weapon_release(Wrestler *w) {
    if (!(w->flags_hi & flags_hi::HoldingWeapon))  // (the flags_lo half of the mask is 0)
        return;
    w->flags_hi &= (u32)~(flags_hi::HoldingWeapon | flags_hi::OneHandedWeapon);
    s8 obj = mem_s8(A_HELD_OBJECT + (u32)(s32)(s8)w->slot);
    u32 rec = A_OBJECTS + 48u * (u32)(s32)obj;
    s8 type = mem_s8(rec + 1);
    mem_w8(rec + 2, 0xFF);  // no holder
    // The original passes the object's own words (+4: position and four angles) as the record
    // object_model_update reads and writes; the decomp copies them through a host temporary.
    struct { Vec3 pos; s32 angle[4]; } pose;
    pose.pos.x = mem_f32(rec + 0x04);
    pose.pos.y = mem_f32(rec + 0x08);
    pose.pos.z = mem_f32(rec + 0x0C);
    for (s32 k = 0; k < 4; k++)
        pose.angle[k] = mem_s32(rec + 0x10 + 4u * (u32)k);
    object_model_update(obj, -1, type, &pose);
    mem_wf32(rec + 0x04, pose.pos.x);
    mem_wf32(rec + 0x08, pose.pos.y);
    mem_wf32(rec + 0x0C, pose.pos.z);
    for (s32 k = 0; k < 4; k++)
        mem_w32(rec + 0x10 + 4u * (u32)k, (u32)pose.angle[k]);
    u8 object_flags = mem_u8(rec + 3);
    mem_w8(rec + 3, (u8)(object_flags | 0x1));
    if (w->flags_lo & flags_lo::InRing)  // (the flags_hi half of the mask is 0)
        mem_w8(rec + 3, (u8)(object_flags | 0x9));
}

// N64 0x800E2768: On the frame (byte +0x375) + 7 of the current animation, when byte +0x374 is set, repaints
// the other wrestler's texture masks (wrestler_masks_paint_colour) with the colour picked by w's object index
// (0x800F99A0[w->slot]). Despite the name, no sound is played: wrestler_masks_paint_colour only calls tex_paint_mask.
void move_texture_stamp(Wrestler *w, Wrestler *other)
{
    if (w->anim_player[12] == 0) return;
    if (w->anim_frame != (s32)w->anim_player[13] + 7) return;
    // 0x800F99A0: per-slot object (weapon) index byte, read signed; the original does not check w->slot.
    s8 object = mem_s8(A_HELD_OBJECT + (u32)(s32)(s8)w->slot);
    wrestler_masks_paint_colour((s8)other->slot, object);
}

}  // namespace revenge
