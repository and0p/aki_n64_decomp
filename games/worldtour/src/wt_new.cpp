// wt_new.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_new.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800944F8: animates the timed pop-up message: a node and its shadow at (240, 194), anchors 0.5 / 0.5,
// scale 1.2, by `step`. Returns 1 when the node is already hidden or the pop-up is over (both hidden then),
// else 0.
// Revenge: hud_timed_popup_animate (0x80091748). No difference found (the 1.2 is read from 0x800E6920..0x800E6940).
// - 0-5: both white, alpha 95 + 32 x step.
// - 6-8: both opaque white.
// - 9-17: the shadow tints from white to red (green and blue 525 - 30 x step, low byte).
// - 18-77: the shadow opaque red.
// - 78-80: the shadow opaque white again; 81-89 tints to red again (2685 - 30 x step); 90-119 opaque red.
// - 120-122: both fade (alpha 11055 - 90 x step, low byte), the shadow red.
// - 123 on: both at alpha 0 (the shadow red), both hidden, returns 1.
s32 hud_timed_popup_animate(u32 node, u32 sprite, u32 shadow_node, u32 shadow_sprite, s16 step) {
    // +20: the node's display word pointer (0x80: hidden)
    if (mem_u32(mem_u32(node + 20)) & node_display::Hidden)
        return 1;
    s32 frame = step;
    const f32 half = 0.5f;
    const f32 scale = 1.2f;  // 0x3F99999A, from 0x800E6920 (one copy per branch)
    if (frame < 6) {
        u8 alpha = (u8)(frame * 32 + 95);
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, alpha);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 255, 255, alpha);
    } else if (frame < 9) {
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
    } else if (frame < 18) {
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
        u8 tint = (u8)(525 - frame * 30);  // reloads step after the first call
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, tint, tint, 255);
    } else if (frame < 78) {
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 0, 0, 255);
    } else if (frame < 81) {
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
    } else if (frame < 90) {
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
        u8 tint = (u8)(2685 - frame * 30);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, tint, tint, 255);
    } else if (frame < 120) {
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 0, 0, 255);
    } else if (frame < 123) {
        u8 alpha = (u8)(11055 - frame * 90);
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, alpha);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 0, 0, alpha);
    } else {
        hud_text(node, sprite, 240, 194, half, half, scale, scale, 255, 255, 255, 0);
        hud_text(shadow_node, shadow_sprite, 240, 194, half, half, scale, scale, 255, 0, 0, 0);
        u32 display = mem_u32(node + 20);
        mem_w32(display, mem_u32(display) | node_display::Hidden);
        u32 shadow_display = mem_u32(shadow_node + 20);
        mem_w32(shadow_display, mem_u32(shadow_display) | node_display::Hidden);
        return 1;
    }
    return 0;
}

// N64 0x80095F20: lays out the HUD panels. Each panel has a 12-byte record at 0x800EE350: byte +0 its place
// (0-3), +1..+3 cleared, s16 +8 / +10 its x / y from the s16 tables 0x800E664C / 0x800E6654 by place & 3.
// Each panel's node (0x800EE380, 220 apart; sprites 0x800EE6F8, 40 apart) is drawn there at anchors 0,
// scale 1, opaque white.
// Revenge: hud_layout (0x800948B4). The panel count is a u8 here (lbu 0x800EFE80; a u16 in Revenge), the
// sprites are 40 bytes apart (44 there), and nothing follows the hud_text call: no palette byte set to 20
// and no slots-in-play word cleared.
// - Under 3 panels the places are 1 (record 0) and 3 (record 1); else panel i takes place i.
void hud_layout() {
    u8 count = mem_u8(A_HUD_PANEL_COUNT);  // u8: the number of HUD panels
    if (count < 3) {
        mem_w8(A_PANEL_SLOTS, 1);  // record 0's place
        mem_w8(0x800EE35C, 3);  // record 1's place
    } else {
        for (s32 i = 0; i < count; i++)
            mem_w8(A_PANEL_SLOTS + 12 * i, (u8)i);
    }
    for (s32 i = 0; i < mem_u8(A_HUD_PANEL_COUNT); i++) {  // the count is read again each pass
        u32 rec = A_PANEL_SLOTS + 12 * i;
        u32 place = mem_u8(rec) & panel_flags::Place;
        s16 x = mem_s16(0x800E664C + 2 * place);  // x by place
        s16 y = mem_s16(0x800E6654 + 2 * place);  // y by place
        mem_w16(rec + 8, (u16)x);
        mem_w16(rec + 10, (u16)y);
        mem_w8(rec + 1, 0);
        mem_w8(rec + 2, 0);
        mem_w8(rec + 3, 0);
        hud_text(A_FRAME_NODES + 220 * i, A_FRAME_SPRITES + 40 * i, mem_s16(rec + 8), mem_s16(rec + 10), 0.0f, 0.0f, 1.0f,
                 1.0f, 255, 255, 255, 255);
    }
}

// N64 0x80099D40: builds the result message once (the winner's name(s) and the result line) and loads it as a
// text object. Runs only while 0x800F01BA is negative; stores the margin there first.
// Revenge: results_screen (0x80097EF4). Same shape, with these differences: each winner's and loser's HUD
// quad (0x800EFFB0 + 40 x slot) is reset with hud_quad_bind_texture (texture pair 0x800EFF90 for a winner, 0x800EFF98
// for a loser); the human-loser count reads g_slot_pad; a team win shows both partners when the winner's
// partner slot (winner | 1) holds a wrestler (g_roster_slots > 0), else the winner alone (Revenge: slot 2
// alone in a handicap match); the names come from results_name_text; the decision prefix moves the message
// up 30 only in team matches; the text is loaded with text_create(.., 264).
// - Stores the margin in 0x800F01BA and clears 0x800EFE88.
// - Scans the four slots of g_match_result: bit 1 << i marks the winner (last one kept); otherwise bit
//   0x10 << i a loser (last one kept), counting the losers with a pad.
// - Teams (g_match_type 0x200): an optional prefix (result 0x400), then the winning pair's names joined by
//   0x800E6A18 (with 0x800E6A1C after it under result 0x400), or the winner's name alone; then the result line.
// - Otherwise: the name shown is the winner's, or the loser's when the winner has no pad and exactly one loser
//   has; under result 0x400 a prefix first (0x800E6A3C when the winner is shown, 0x800E6A54 otherwise); then
//   the result line.
// - text_create(the buffer at 0x800F0144, 264) into 0x800F0140, and 0x800F0138 = 0.
void results_screen(s16 margin) {
    if (mem_s16(A_TEXT_B_SHOW) >= 0)  // s16: the result message is made (negative: not yet)
        return;
    mem_w16(A_TEXT_B_SHOW, (u16)margin);
    mem_w16(A_PANELS_ON, 0);  // ? s16 cleared (Revenge clears 0x800F9AFA here, its panels-on word)
    s16 winner = -1;       // s2
    s16 loser = -1;        // sp+48
    s16 human_losers = 0;  // s1
    u32 result = mem_u32(A_MATCH_RESULT);
    for (s32 i = 0; i < 4; i++) {
        if ((1u << i) & result) {
            winner = (s16)i;
            hud_quad_bind_texture(A_RESULT_SLOT_QUADS + 40 * i, A_RESULT_QUAD_TEXTURES);  // the winner's colours
            result = mem_u32(A_MATCH_RESULT);
        } else if ((16u << i) & result) {
            loser = (s16)i;
            if (mem_s32(A_SLOT_PAD + 4 * i) != 0)
                human_losers = (s16)(human_losers + 1);
            hud_quad_bind_texture(A_RESULT_SLOT_QUADS + 40 * i, 0x800EFF98);  // the loser's colours
            result = mem_u32(A_MATCH_RESULT);
        }
    }
    u32 cursor = mem_u32(A_TEXT_B_BUF);  // u32: the message buffer (write cursor)
    if (mem_u16(A_MATCH_TYPE) & match_type::Tag) {  // two teams
        if (result & result_cause::Decision) {  // decision
            cursor = str_copy(cursor, 0x800E6A00);
            mem_w16(0x800F013E, (u16)(mem_s16(0x800F013E) - 30));  // s16: the message's y?
        }
        if (winner >= 0) {
            s16 partner = (s16)(winner | 1);
            if (mem_s32(A_ROSTER_SLOTS + 4 * partner) > 0) {  // the partner slot holds a wrestler
                cursor = results_name_text(cursor, (s16)(winner & 0xFFFE));
                cursor = str_copy(cursor, 0x800E6A18);
                if (mem_u32(A_MATCH_RESULT) & result_cause::Decision)
                    cursor = str_copy(cursor, 0x800E6A1C);
                cursor = results_name_text(cursor, partner);
            } else {
                cursor = results_name_text(cursor, winner);
            }
        }
        if (mem_u32(A_MATCH_RESULT) & result_cause::Decision)
            str_copy(cursor, 0x800E6A38);
        else if (winner < 0)
            str_copy(cursor, 0x800E6A30);
        else if (mem_s32(A_ROSTER_SLOTS + 4 * (winner | 1)) > 0)
            str_copy(cursor, 0x800E6A20);  // "Win"
        else
            str_copy(cursor, 0x800E6A28);
    } else {
        // sp+44: the slot whose name is shown; uninitialised in the original when there is no winner, and
        // read only when there is one.
        s16 shown = 0;
        if (winner >= 0) {
            if (mem_s32(A_SLOT_PAD + 4 * winner) != 0 || human_losers != 1)
                shown = winner;
            else
                shown = loser;
            if (result & result_cause::Decision)  // decision
                cursor = str_copy(cursor, shown == winner ? 0x800E6A3C : 0x800E6A54);
            cursor = results_name_text(cursor, shown);
            result = mem_u32(A_MATCH_RESULT);
        }
        if (result & result_cause::Decision)
            str_copy(cursor, 0x800E6A8C);
        else if (winner < 0)
            str_copy(cursor, 0x800E6A84);
        else if (shown == winner)
            str_copy(cursor, 0x800E6A70);  // "Wins"
        else
            str_copy(cursor, 0x800E6A78);
    }
    mem_w32(A_TEXT_B_TEXT, text_create(mem_u32(A_TEXT_B_BUF), 264));  // the message's text handle
    mem_w16(A_TEXT_B_REC, 0);  // ? s16 cleared
}

// N64 0x8009AD78: frees the match HUD: clears 0x800F01D0, frees and clears the three words at 0x800F02A0,
// then releases the text objects of the 12-byte records at 0x800F02B0 (13 of them, then the first 2 again)
// and at 0x800F0368 (4).
// Revenge: match_hud_free (0x800998EC). The first two steps match; where Revenge frees 35 pause files, World
// Tour releases text objects (text_release on each record's +8 word) in three runs, and the second run
// releases the first two records of the first again.
void match_hud_free() {
    mem_w32(A_PAUSE_NODE_DL, 0);
    for (u32 buffer_at = A_PAUSE_DLS; buffer_at < 0x800F02AC; buffer_at += 4) {  // u32[3]: HUD buffers
        heap_free(mem_u32(buffer_at));
        mem_w32(buffer_at, 0);
    }
    for (u32 rec = A_PAUSE_TEXTS; rec < A_PAUSE_TEXTS_END; rec += 12)  // 13 records: their text objects (+8)
        text_release(mem_u32(rec + 8));
    for (u32 rec = A_PAUSE_TEXTS; rec < 0x800F02C8; rec += 12)  // ? the first 2 records again
        text_release(mem_u32(rec + 8));
    for (u32 rec = A_PAUSE_PLAYER_TEXTS; rec != A_PAUSE_WORD_398; rec += 12)  // 4 records
        text_release(mem_u32(rec + 8));
}

// N64 0x8009E6C4: how long w takes to recover / escape (frames), by kind, from health, spirit and the slot
// tables; never below 0. `o` is read by kinds 1, 3, 5 and 6. flags_lo 0x1000 (special) gives 0, or 60 for
// kind 3 (the original also tests flags_hi & 0: never).
// Revenge: escape_time (0x800B6DEC). Kind 0 is 200 + 3 x last damage - (health + spirit) / 2 - 60 x
// down_count with no 1.5 / 0.65 scaling (Revenge: 180, x 80, scaled by match type and floor / apron flags);
// the parts are s16 throughout; kind 3's tail reads health with lh (lhu in Revenge).
// - Kind 0 (down): 200 + 3 x g_last_damage[slot] - (health + spirit) / 2 - 60 x down_count.
// - Kind 1 (pinned): (o's spirit / 4 + 110) + 3 x g_times_pinned[slot] - (health_eff + spirit / 2); 87 when
//   that is 90 or more and w's spirit is 90 or more.
// - Kind 2: 100 - (spirit / 2 + health / 4).
// - Kinds 3, 5, 6: ((o's spirit / 2 + 300) - (spirit / 4 + health)) / 2.
// - Kind 4: 180 - (spirit / 2 + health / 4); 0 when count-outs are on and fewer than 6 counts are left.
s16 escape_time(Wrestler *w, Wrestler *o, u16 kind) {
    s16 frames;      // sp+30
    s16 parts[3];    // sp+24: the terms, each stored as s16
    switch (kind) {
    case 0:
        if (w->flags_lo & flags_lo::Special) {  // special
            frames = 0;
            break;
        }
        parts[0] = (s16)(mem_s16(A_LAST_HEALTH_CHANGE + 2 * (s32)w->slot) * 3 + 200);
        parts[1] = (s16)((w->health + w->spirit) / 2);
        parts[2] = (s16)(w->down_count * 60);
        frames = (s16)(parts[0] - parts[1] - parts[2]);
        break;
    case 1:
        parts[0] = (s16)(o->spirit / 4 + 110);
        parts[1] = (s16)(mem_s16(A_PINS_TAKEN + 2 * (s32)w->slot) * 3);
        parts[2] = (s16)(wrestler_health_eff(w) + w->spirit / 2);
        frames = (s16)(parts[0] + parts[1] - parts[2]);
        if (frames >= 90 && w->spirit >= 90)
            frames = 87;
        break;
    case 2:
        if (w->flags_lo & flags_lo::Special) {  // special
            frames = 0;
            break;
        }
        frames = (s16)(100 - (w->spirit / 2 + w->health / 4));
        break;
    case 3:
        if (w->flags_lo & flags_lo::Special) {  // special
            frames = 60;
            break;
        }
        parts[0] = (s16)(o->spirit / 2 + 300);
        parts[1] = (s16)(w->spirit / 4 + w->health);
        frames = (s16)((parts[0] - parts[1]) / 2);
        break;
    case 4:
        if (w->flags_lo & flags_lo::Special) {  // special
            frames = 0;
            break;
        }
        frames = (s16)(180 - (w->spirit / 2 + w->health / 4));
        if (mem_s8(A_COUNTOUT_SETTING) != countout::Off && mem_s8(A_COUNTOUT_LEFT) < 6)
            frames = 0;
        break;
    case 5:
    case 6:
        if (w->flags_lo & flags_lo::Special) {  // special
            frames = 0;
            break;
        }
        parts[0] = (s16)(o->spirit / 2 + 300);
        parts[1] = (s16)(w->spirit / 4 + w->health);
        frames = (s16)((parts[0] - parts[1]) / 2);
        break;
    default:
        // ? kinds 7 and up return the uninitialised stack slot sp+30 (clamped at 0).
        WT_UNDECOMPILED("escape_time: kind outside 0-6 returns an unset stack slot");
        frames = 0;  // host fallback if WT_UNDECOMPILED returns: the original's slot value is unknown
        break;
    }
    if (frames < 0)
        frames = 0;
    return frames;
}

// N64 0x8009F93C: out = b - a, componentwise, written x, z, y.
// Revenge: vec_sub (0x800D36B4). No difference found.
void vec_sub(const Vec3 *a, const Vec3 *b, Vec3 *out) {
    out->x = b->x - a->x;
    out->z = b->z - a->z;
    out->y = b->y - a->y;
}

// N64 0x800A1070: poses all four wrestlers' models for this frame and advances their animations.
// Revenge: wrestlers_animate (0x800D43DC). flags_lo 0x400000 is cleared first and set when the animation has
// ended (not in Revenge); the head look target (0x800F0658) comes from head_look_update and is passed
// when it returns non-zero (the whole word; Revenge tests the low byte); a looping animation restarts with
// wrestler_restart_anim (Revenge: anim_id -1, then wrestler_set_anim).
// - A slot whose roster_id is -1 (no wrestler in it) is skipped.
// - Animation ended (anim_frames_left <= 0): flags_lo |= 0x400000; without anim_player byte +5 (+0x35D) the
//   last frame is posed again and nothing advances; with it the animation restarts.
// - model_animate with the slot, anim_id, anim_frame, the position, the look target and the slot's set_anim
//   flags (low byte of the s32 at 0x800F0640).
// - Then, while frames are left: anim_frame + 1, anim_frames_left - 1.
void wrestlers_animate() {
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)  // no wrestler in this slot
            continue;
        w->flags_lo &= ~(u32)flags_lo::AnimEnded;  // the animation ended (flags_hi rewritten unchanged)
        u32 look_addr = 0x800F0658u + 12u * (u32)(s32)i;  // f32 x3 per slot: the head look target
        // head_look_update takes a host Vec3: copy the target in and back out.
        Vec3 look;
        look.x = mem_f32(look_addr + 0);
        look.y = mem_f32(look_addr + 4);
        look.z = mem_f32(look_addr + 8);
        s32 looked = head_look_update((s8)i, &look);
        mem_wf32(look_addr + 0, look.x);
        mem_wf32(look_addr + 4, look.y);
        mem_wf32(look_addr + 8, look.z);
        u32 look_arg = (looked != 0) ? look_addr : 0;  // sp+32
        if (w->anim_frames_left <= 0) {
            w->flags_lo |= flags_lo::AnimEnded;  // the animation ended
            if (w->anim_player[5] == 0) {  // +0x35D: ? no loop / restart
                // 0x800F0640: s32 per slot, the set_anim flags; model_animate reads its low byte (lb)
                model_animate(w->slot, w->anim_id, w->anim_frame, &w->pos, look_arg,
                              mem_s8(A_ANIM_MODE + 4u * (u32)(s32)i + 3));
                continue;
            }
            wrestler_restart_anim(w, w->anim_id, 0);
        }
        model_animate(w->slot, w->anim_id, w->anim_frame, &w->pos, look_arg,
                      mem_s8(A_ANIM_MODE + 4u * (u32)(s32)i + 3));
        if (w->anim_frames_left > 0) {
            w->anim_frame = (s16)(w->anim_frame + 1);
            w->anim_frames_left = (s16)(w->anim_frames_left - 1);
        }
    }
}

// N64 0x800A5860: lists the other wrestlers by xz distance from *point, nearest first. list holds four 12-byte
// entries {s8 slot; f32 distance; s32 angle}; unused entries keep slot -1.
// Revenge: wrestler_dist_list (0x800A7418). The excluding flag is flags_hi 0x200 (0x800 in Revenge).
// - All four slots set to -1.
// - Each record i (0..3): skipped when its roster_id is -1, when i is w's slot, when need_flags is nonzero and
//   the record has none of those flag bits, or when its flags_hi has 0x200; otherwise appended with the
//   distance and angle from *point to its point_120.
// - Then sorted by distance ascending (an exchange sort: entry j swaps with entry i when j's distance < i's).
void wrestler_dist_list(Wrestler *w, const Vec3 *point, void *list, u64 need_flags) {
    struct Entry {
        s8 slot;
        u8 pad[3];
        f32 distance;
        s32 angle;
    };
    Entry *entries = (Entry *)list;
    u32 need_hi = (u32)(need_flags >> 32);  // sp+80
    u32 need_lo = (u32)need_flags;          // sp+84
    for (s16 i = 0; i < 4; i++)
        entries[i].slot = -1;
    s16 count = 0;  // sp+58
    for (s16 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // no wrestler in this slot
            continue;
        if (i == w->slot)  // lb: the slot read signed
            continue;
        if (need_hi != 0 || need_lo != 0) {
            if ((other->flags_hi & need_hi) == 0 && (other->flags_lo & need_lo) == 0)
                continue;
        }
        // flags_hi Airborne (the original also tests flags_lo & 0: never)
        if ((other->flags_hi & flags_hi::Airborne) != 0)
            continue;
        struct {
            f32 dx;
            f32 distance;
            f32 dz;
            s32 angle;
        } dist_angle;  // sp+40: vec_xz_dist_angle's out record
        vec_xz_dist_angle((Vec3 *)point, &other->point_120, &dist_angle);
        entries[count].slot = (s8)i;
        entries[count].distance = dist_angle.distance;
        entries[count].angle = dist_angle.angle;
        count = (s16)(count + 1);
    }
    for (s16 i = 0; i < count - 1; i++) {
        for (s16 j = (s16)(i + 1); j < count; j++) {
            if (entries[j].distance < entries[i].distance) {  // c.lt.s
                Entry swap = entries[i];
                entries[i] = entries[j];
                entries[j] = swap;
            }
        }
    }
}

// N64 0x800A5C08: the side (0..3) a d-pad direction points to.
// Revenge: dpad_to_side_any (0x800A76FC). No difference found.
// - A diagonal (dpad_diagonal_quadrant != -1) maps 0x900 / 0x500 / 0x600 / 0xA00 to 0 / 1 / 2 / 3, and moves
//   on to the next side ((side + 1) & 3) when angle_diff(that side's angle, w's facing) is below -512 or above
//   1536.
// - A straight direction maps 0x800 / 0x100 / 0x400 / 0x200 to 0 / 1 / 2 / 3.
s16 dpad_to_side_any(Wrestler *w, u16 dpad) {
    // ? sp+30 is not set before use: when dpad matches none of the listed values (another button held too)
    // the original reads and returns an uninitialised stack slot. The decomp starts at 0.
    s16 side = 0;
    if (dpad_diagonal_quadrant(dpad) != -1) {
        if (dpad == (btn::DUp | btn::DRight))
            side = 0;
        if (dpad == (btn::DDown | btn::DRight))
            side = 1;
        if (dpad == (btn::DDown | btn::DLeft))
            side = 2;
        if (dpad == (btn::DUp | btn::DLeft))
            side = 3;
        // 0x800E7030: s32[4], the four sides' facing angles
        s32 diff = angle_diff(mem_s32(A_SIDE_ANGLES + 4 * (s32)side), w->facing);
        if (diff < -512 || diff >= 1537)
            side = (s16)((side + 1) & 3);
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
    return side;
}

// N64 0x800A7AD0: camera interest bits for one wrestler, from its state. camera_frame_pair calls it for slots 0
// and 1 and ORs the results.
// Revenge: wrestlers_status_bits (0x800B8278). Not the same code: Revenge loops over the four records and builds
// per-slot fall / legal-man bits; World Tour takes one slot and tests its state.
// - 0x10 in state 0x07 (running attack) with flags_hi 0x40.
// - 0x02 in state 0x37.
// - 0x01 in state 0x42 with flags_lo 0x80000000.
// - 0x04 in state 0x51.
// - Otherwise 0.
u16 wrestler_camera_bits(s16 slot) {
    u16 bits = 0;
    if ((u32)slot >= 4) WT_UNDECOMPILED("wrestler_camera_bits: slot out of range");  // the original does not check
    switch (g_wrestlers[slot].state) {
    case state::RunningShoulderBlock:  // 0x07, running attack
        // The original tests the 64-bit flag pair against 0x00000040'00000000.
        if ((g_wrestlers[slot].flags_hi & flags_hi::RunStrikeCamera) || (g_wrestlers[slot].flags_lo & 0))
            bits |= 0x10;
        break;
    case state::PinFromMoveAttacker:  // 0x37
        bits |= 0x2;
        break;
    case state::MoveAttacker:  // 0x42
        // The original tests the 64-bit flag pair against 0x00000000'80000000.
        if ((g_wrestlers[slot].flags_hi & 0) || (g_wrestlers[slot].flags_lo & 0x80000000u))  // ? flags_lo top bit
            bits |= 0x1;
        break;
    case state::StrikeCounterAttacker:  // 0x51
        bits |= 0x4;
        break;
    }
    return bits;
}

// N64 0x800A86FC: handler of state 0x02: turning round at the end of the apron.
// Revenge: state_02_apron_corner_walk (0x8009E55C). Same two-step shape, but other animations (3362 / 3363 by
// flags_hi 0x20), input_apron_dpad instead of input_apron_dpad, no anim_end_apply, and it sets facing from the next
// quadrant, plays 3335 and goes to state 0x01 by wrestler_set_state (not 0x2B now).
// - Step 0: plays 3362 (flags_hi 0x20) or 3363, then falls into step 1.
// - Step 1: waits for the animation to end; then input_apron_dpad, faces dir (flags_hi 0x20) or dir + 1 (mod 4),
//   plays 3335 and goes back to standing (0x01).
void state_02_apron_corner_walk() {
    s16 anim;
    s16 dir;
    switch (g_cur_wrestler->state_step) {
    case 0:
        // The original tests the 64-bit flag pair against 0x00000020'00000000.
        if ((g_cur_wrestler->flags_hi & flags_hi::CounterClockwise) || (g_cur_wrestler->flags_lo & 0))  // turn direction
            anim = 3362;
        else
            anim = 3363;
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 1:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        input_apron_dpad(g_cur_wrestler, 0, 0, 0);
        dir = g_cur_wrestler->dir;
        if (!(g_cur_wrestler->flags_hi & flags_hi::CounterClockwise) && !(g_cur_wrestler->flags_lo & 0))
            dir = (s16)((dir + 1) & 3);  // the next side
        g_cur_wrestler->facing = mem_s32(A_SIDE_IN_ANGLES + (u32)(s32)dir * 4);
        wrestler_set_anim(g_cur_wrestler, 3335, 1);
        wrestler_set_state(g_cur_wrestler, state::Standing);  // 0x01
        break;
    }
}

// N64 0x800A9858: handler of state 0x07 (running attack): calls its body.
// Revenge: state_07_running_shoulder_block (0x8009F73C). No difference found.
void state_07_running_shoulder_block() {
    state_07_running_shoulder_block_body();
}

// N64 0x800A9940: handler of state 0x09 (turnbuckle): calls its body.
// Revenge: state_0A_turnbuckle_perch (0x8009F80C). No difference found.
void state_09_turnbuckle_perch() {
    state_09_turnbuckle_perch_body();
}

// N64 0x800AA5EC: handler of state 0x15 (corner counter after a whip): calls its body.
// Revenge: state_16_corner_rebound_strike (0x800A0194). No difference found.
void state_15_corner_rebound_strike() {
    state_15_corner_rebound_strike_body();
}

// N64 0x800AB198: handler of state 0x1E (strong strike): calls its body.
// Revenge: state_1F_strong_strike (0x800A1588). No difference found.
void state_1E_strong_strike() {
    state_1E_strong_strike_body();
}

// N64 0x800AB1C0: handler of state 0x1F (strike at a runner): calls its body.
// Revenge: state_20_strike_at_runner (0x800A15A4). No difference found.
void state_1F_strike_at_runner() {
    state_1F_strike_at_runner_body();
}

// N64 0x800AB1E8: handler of state 0x20 (get-up attack): calls its body.
// Revenge: state_21_get_up_attack (0x800A15C0). No difference found.
void state_20_get_up_attack() {
    state_20_get_up_attack_body();
}

// N64 0x800AB210: handler of state 0x21 (weapon swing): calls its body.
// Revenge: state_22_weapon_swing_light (0x800A15DC). No difference found.
void state_21_weapon_swing_light() {
    state_21_weapon_swing_light_body();
}

// N64 0x800AB238: handler of state 0x24 (hit reaction): calls its body.
// Revenge: state_28_knocked_down (0x800A1630). No difference found.
void state_24_knocked_down() {
    state_24_knocked_down_body();
}

// N64 0x800AB7EC: state 0x26, the bleeding aftermath of a landed move: starts the slot's blood, plays a
// fall, then a lying animation, and at its end hands off to wrestler_settle_pose.
// Revenge: state_2A_bleeding_stagger (0x800A1B94). Same steps; animations 3316/3317 (fall) and 3321/3322
// (lying) in place of 4188/4189 and 4193/4194, lying table at 0x800E7202, flag bits from this game.
// - Every frame: bounds (2.0, joints 0xFFFFE).
// - Step 0: flags_hi 0x4, flags_lo 0x40000000, blood_apply for the slot. tko_flags 0x04: fall 3317
//   (mode 3), step 2. tko_flags 0x08: the end pose's lying animation from the table at 0x800E7202 (mode 1),
//   step 1. Else fall 3317 (flags_lo 0x800000, hit from behind) or 3316 (mode 3), step 2.
// - Step 1: 3322 (flags_lo 0x8000) or 3321, mode 6, step + 1.
// - Step 2: at the animation's end, its last frame, then wrestler_settle_pose.
void state_26_bleeding_stagger() {
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);
    Wrestler *w = g_cur_wrestler;
    // The asm reloads g_cur_wrestler after each call; no callee here changes it.
    switch (w->state_step) {
    case 0: {
        w->flags_hi |= flags_hi::Busy;
        w->flags_lo |= flags_lo::Bled;
        blood_apply((s16)g_cur_slot);  // lb: the slot read signed
        s16 anim;
        if (w->tko_flags & tko_flags::FromSlump) {  // aftermath bit: from a slump
            anim = 3317;
        } else if (w->tko_flags & tko_flags::FromLyingPose) {  // aftermath bit: from a lying pose
            // 0x800E7202: s16 table of lying animations by end pose; end_pose read signed (lb).
            wrestler_set_anim(w, mem_s16(A_LYING_ANIMS + 2u * (u32)(s32)w->end_pose), 1);
            w->state_step = (s16)(w->state_step + 1);  // lh + 1, sh: to step 1
            return;
        } else if (w->flags_lo & flags_lo::FromBehind) {  // hit from behind (flags_hi & 0 is also tested)
            anim = 3317;
        } else {
            anim = 3316;
        }
        wrestler_set_anim(w, anim, 3);
        w->state_step = 2;
        return;
    }
    case 1:
        // flags_hi & 0 is also tested.
        wrestler_set_anim(w, (w->flags_lo & flags_lo::FaceDown) ? 3322 : 3321, 6);
        w->state_step = (s16)(w->state_step + 1);  // lh + 1, sh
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

// N64 0x800AD6FC: handler of state 0x3C (get up): only calls its body, state_3C_get_up_body.
// Revenge: state_43_get_up (0x800A3380). No difference found.
void state_3C_get_up() {
    state_3C_get_up_body();
}

// N64 0x800AD74C: handler of state 0x3E (grapple lock-up, attacker): only calls its body,
// state_3E_lockup_attacker_body.
// Revenge: state_45_lockup_attacker (0x800A33B8). No difference found.
void state_3E_lockup_attacker() {
    state_3E_lockup_attacker_body();
}

// N64 0x800AD774: handler of state 0x3F (grapple lock-up, defender): only calls its body,
// state_3F_lockup_defender_body.
// Revenge: state_46_lockup_defender (0x800A33D4). No difference found.
void state_3F_lockup_defender() {
    state_3F_lockup_defender_body();
}

// N64 0x800AD79C: handler of state 0x40 (test of strength, attacker): only calls its body,
// state_40_lockup_struggle_attacker_body.
// Revenge: state_47_lockup_struggle_attacker (0x800A33F0). No difference found.
void state_40_lockup_struggle_attacker() {
    state_40_lockup_struggle_attacker_body();
}

// N64 0x800AD7C4: handler of state 0x41 (test of strength, defender): only calls its body,
// state_41_lockup_struggle_defender_body.
// Revenge: state_48_lockup_struggle_defender (0x800A340C). No difference found.
void state_41_lockup_struggle_defender() {
    state_41_lockup_struggle_defender_body();
}

// N64 0x800AD7EC: handler of state 0x42 (attack move): the attacker's side of a paired move.
// Revenge: state_49_move_attacker (0x800A3428). No object spawn or texture stamp each frame; at the end
// the state is set (set_state_now) before the grapple lead and pair_slot are dropped, not after.
// - Unless its own flags78 has a 0x70 bit, the pair follows the opponent (scale 4.0).
// - Reversal: while the opponent's flags_lo lacks 0x40000, at anim_frame == the anim player's
//   reversal_frame (+0x366) with the opponent's flags_lo 0x80000 set, it sets its own flags_lo 0x40000, takes
//   the opponent's move animation 1, goes to 0x43 receive_move and points pair_other at the opponent.
// - Otherwise: the hit lands at anim_frames_left == 1; at the animation's end move_use_count, and unless
//   move_chain_check keeps it going, the last frame, state 0x27, the grapple lead (flags_lo 0x4000000) and
//   pair_slot are dropped.
void state_42_move_attacker() {
    Wrestler *w = g_cur_wrestler;
    Wrestler *o;
    // The asm reloads g_cur_wrestler / g_cur_opponent after every call; the callees do not change them.
    if ((w->flags78 & (flags78::CornerSlumped | flags78::AcrossRopes)) == 0)
        pair_follow(w, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
    o = g_cur_opponent;
    // Each flag test is on the 64-bit pair; its flags_hi half is 0.
    if (!(o->flags_lo & flags_lo::ReversalPlayed) &&                   // reversal already played
        w->anim_frame == (s32)w->anim_player[14] &&                    // +0x366 reversal_frame (lbu)
        (o->flags_lo & flags_lo::MoveReversal)) {                      // the receiver is reversing
        w->flags_lo |= flags_lo::ReversalPlayed;
        s16 anim = anim_style(g_cur_opponent, 1);
        wrestler_set_anim(w, anim, 1);
        wrestler_set_state(w, state::MoveDefender);  // 0x43
        w->pair_other = g_cur_opp_slot;
        return;
    }
    if (w->anim_frames_left == 1)
        apply_damage(w, w, g_cur_opponent);  // return value unused
    if (w->anim_frames_left > 0)
        return;
    move_use_count(w);
    if (move_chain_check(w, g_cur_opponent) != 0)
        return;
    anim_end_apply(w);
    wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
    w->flags_lo &= ~(u32)flags_lo::PairLeader;  // drop the grapple lead (flags_hi half of the mask is all ones)
    w->pair_slot = -1;
}

// N64 0x800ADA38: handler of state 0x43 (receive move): the defender's side of a paired move.
// Revenge: state_4A_move_defender (0x800A3610). On the reversal it does not copy the opponent's flags78
// nor call move_stat_count; at the end move_aftermath_check runs for every animation (no 0x16B7 / 0x16B9
// exception). An extra test at the top (anim_frame < 10, frames differ, opponent state != 0x42) has an
// empty body.
// - Unless the opponent's flags78 has a 0x70 bit, the pair follows the opponent (scale 4.0).
// - Reversal: when the opponent's flags_lo has 0x40000, it clears the opponent's grapple lead
//   (flags_lo 0x4000000) and pair_slot, takes the lead itself (pair_slot = the opponent), takes its own
//   move animation 0 and goes to 0x42 attack_move.
// - Otherwise at the animation's end: the last frame, wrestler_settle_pose, then
//   move_aftermath_check(opponent, w, 2).
void state_43_move_defender() {
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    // (The original first tests w->anim_frame < 10 && w->anim_frame != o->anim_frame && o->state != 0x42,
    // through g_cur_wrestler2 / g_cur_opponent2, but every branch goes to the same next statement: an
    // empty if body, nothing to translate.)
    if ((o->flags78 & (flags78::CornerSlumped | flags78::AcrossRopes)) == 0)
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
    o = g_cur_opponent;
    // The flag test is on the 64-bit pair; its flags_hi half is 0.
    if (o->flags_lo & flags_lo::ReversalPlayed) {  // the attacker played the reversal
        w = g_cur_wrestler;
        o->flags_lo &= ~(u32)flags_lo::PairLeader;  // drop its grapple lead (flags_hi half of the mask is all ones)
        w->flags_lo |= flags_lo::PairLeader;        // take the lead (flags_hi half of the mask is 0)
        o->pair_slot = -1;
        w->pair_slot = g_cur_opp_slot;
        s16 anim = anim_style(w, 0);
        wrestler_set_anim(w, anim, 1);
        wrestler_set_state(w, state::MoveAttacker);  // 0x42
        return;
    }
    w = g_cur_wrestler;
    if (w->anim_frames_left > 0)
        return;
    anim_end_apply(w);
    wrestler_settle_pose(w);
    move_aftermath_check(g_cur_opponent, g_cur_wrestler, 2);  // return value unused
}

// N64 0x800ADC38: handler of state 0x44 (strike combo): only calls its body,
// state_44_strike_exchange_attacker_body.
// Revenge: state_4B_strike_exchange_attacker (0x800A37A8). No difference found.
void state_44_strike_exchange_attacker() {
    state_44_strike_exchange_attacker_body();
}

// N64 0x800ADC60: handler of state 0x45 (strike combo received): only calls its body,
// state_45_strike_exchange_defender_body.
// Revenge: state_4C_strike_exchange_defender (0x800A37C4). No difference found.
void state_45_strike_exchange_defender() {
    state_45_strike_exchange_defender_body();
}

// N64 0x800ADCD8: handler of state 0x48 (catch runner), the catcher's side: starts the throw from the catch
// slot (move_num - 4), and at the animation's end lands the hit and, unless move_chain_check chains another
// move, settles (state 0x27 now).
// Revenge: state_4F_catch_whipped_runner_attacker (0x800A3818). The move started is move_num - 4 (Revenge
// move_num + 1); after the hit World Tour calls move_use_count where Revenge counts the move
// (move_use_count); at the end the frame is applied and the lead flag cleared and pair_slot dropped before
// wrestler_set_state_now (Revenge sets the state first).
// - Step 0: wrestler_start_move(slot, move_num - 4), its animation 0 (mode 3), next step.
// - Step 1: the pair follows the opponent (scale 2.0); once anim_frames_left <= 0: apply_damage,
//   move_use_count, and unless move_chain_check goes on: apply the frame, clear flags_lo 0x4000000,
//   pair_slot = -1, state 0x27 now.
void state_48_catch_whipped_runner_attacker() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        wrestler_start_move(w, g_cur_slot, (s16)(w->move_num - 4));
        s16 anim = anim_style(w, 0);
        wrestler_set_anim(w, anim, 3);
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 1:
        pair_follow(w, g_cur_opponent, nullptr, 2.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        apply_damage(w, w, g_cur_opponent);
        move_use_count(w);  // the original passes g_cur_wrestler2 (0x800F1670), the same record
        if (move_chain_check(w, g_cur_opponent) != 0)
            return;
        anim_end_apply(w);
        // the 64-bit mask's flags_hi half is all ones
        w->flags_lo &= ~(u32)flags_lo::PairLeader;
        w->pair_slot = -1;
        wrestler_set_state_now(w, state::SettleAfterAnimation);
        return;
    default:
        return;
    }
}

// N64 0x800ADEA8: handler of state 0x49 (caught runner), the runner's side of state 0x48: plays the
// opponent's move animation 1 and stays placed against him until it ends.
// Revenge: state_50_catch_whipped_runner_defender (0x800A3970). No difference found.
// - Step 0: the opponent's move animation 1 (mode 2), pair_scripted_place, next step, and on into step 1.
// - Step 1: pair_slide_step(w, null), the pair follows the opponent (scale 2.0); at the animation's end
//   apply the frame, wrestler_settle_pose, move_aftermath_check(opponent, w, 2).
void state_49_catch_whipped_runner_defender() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s16 anim = anim_style(g_cur_opponent, 1);
        wrestler_set_anim(w, anim, 2);
        pair_scripted_place(w, g_cur_opponent);
        w->state_step = (s16)(w->state_step + 1);
    }
        // fall through
    case 1:
        pair_slide_step(w, nullptr);  // a1 = 0: only w slides
        pair_follow(w, g_cur_opponent, nullptr, 2.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_settle_pose(w);
        move_aftermath_check(g_cur_opponent, w, 2);
        return;
    default:
        return;
    }
}

// N64 0x800AE400: handler of state 0x4C (chained move, attacker): the pair follows the opponent (scale 4.0),
// the hit lands at anim_frames_left == 1, and at the animation's end, unless move_chain_check chains another
// move, the state goes to 0x27 now and the pair is released.
// Revenge: state_53_carry_move_attacker (0x800A3D74). The end runs in another order: the frame is applied,
// then wrestler_set_state_now, then flags_lo 0x4000000 is cleared and pair_slot dropped (Revenge: pair_slot,
// flags, frame, state).
void state_4C_carry_move_attacker() {
    Wrestler *w = g_cur_wrestler;
    pair_follow(w, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
    if (w->anim_frames_left == 1)
        apply_damage(w, w, g_cur_opponent);
    if (w->anim_frames_left > 0)
        return;
    if (move_chain_check(w, g_cur_opponent) != 0)
        return;
    anim_end_apply(w);
    wrestler_set_state_now(w, state::SettleAfterAnimation);
    // the 64-bit mask's flags_hi half is all ones
    w->flags_lo &= ~(u32)flags_lo::PairLeader;
    w->pair_slot = -1;
}

// N64 0x800AE618: handler of state 0x23 (ground attack; also states 0x4E and 0x4F): only calls its body,
// state_23_weapon_ground_attack_body (0x800CDD70).
// Revenge: state_24_weapon_ground_attack (0x800A3ED4). No difference found.
void state_23_weapon_ground_attack() {
    state_23_weapon_ground_attack_body();
}

// N64 0x800AECB8: handler of state 0x54 (through the ropes, C-up): only calls its body,
// state_54_drop_down_body (0x800C14FC).
// Revenge: state_60_drop_down (0x800A4E68). No difference found.
void state_54_drop_down() {
    state_54_drop_down_body();
}

// N64 0x800AED30: handler of state 0x57 (running dive to the outside): only calls its body,
// state_57_running_move_off_the_side_body (0x800BF81C).
// Revenge: state_63_running_move_off_the_side (0x800A4EBC). No difference found.
void state_57_running_move_off_the_side() {
    state_57_running_move_off_the_side_body();
}

// N64 0x800AED58: handler of state 0x58 (rope move from inside the ring): only calls its body,
// state_58_rope_taunt_body (0x800BEB8C).
// Revenge: state_64_rope_taunt (0x800A4ED8). No difference found.
void state_58_rope_taunt() {
    state_58_rope_taunt_body();
}

// N64 0x800AEE70: handler of state 0x63, rolling out of the ring: a 60-frame wait in one animation, then
// the roll animation, then a slide along the ring side's vector until out of bounds, then state 0x54.
// flags_hi 4 is set every frame; flags_lo 0x8000 picks the animation variant and is cleared at the roll.
// Revenge: state_71_roll_out_of_ring (0x800A4FB8). Same steps; the animations are World Tour's
// (3183/3182, 3049/3043), the base animation comes from anim_pick(w, 0, g_opp_dist), the tables
// are at 0x800E741C / 0x800E742C, the slot's facing at 0x800F06EC, and the end state is 0x54.
// - Step 0: 3183 (flags_lo 0x8000) / 3182, mode 1; count_timer at 60; on into step 1.
// - Step 1: count_timer counts down; when it goes below 0: 3049 (0x8000) / 3043, mode 1, clear 0x8000.
// - Step 2: once the animation is over: anim_pick(0, g_opp_dist), mode 1; the ring zone into dir;
//   step_vec x / z from the f32 pair table 0x800E742C by zone; the slot's facing (0x800F06EC + 16 * slot)
//   from the s32 table 0x800E741C by zone; flags_lo 0x1000000.
// - Step 3: turn toward that facing (341 a frame), move by step_vec, and once keep_in_bounds_self(1.0, 0, 2)
//   reports out, state 0x54.
void state_63_roll_out_of_ring() {
    Wrestler *w = g_cur_wrestler;
    w->flags_hi |= flags_hi::Busy;  // set every frame
    w->flags_lo |= 0;
    switch (w->state_step) {
    case 0: {
        // flags_lo FaceDown: the variant bit
        if (w->flags_lo & flags_lo::FaceDown)
            wrestler_set_anim(w, 3183, 1);
        else
            wrestler_set_anim(w, 3182, 1);
        w->count_timer = 60;
        w->state_step = (s16)(w->state_step + 1);
    }
        // fall through
    case 1:
        w->count_timer = (s16)(w->count_timer - 1);
        if (w->count_timer >= 0)
            return;
        if (w->flags_lo & flags_lo::FaceDown)
            wrestler_set_anim(w, 3049, 1);
        else
            wrestler_set_anim(w, 3043, 1);
        w->flags_hi &= 0xFFFFFFFFu;
        w->flags_lo &= ~(u32)flags_lo::FaceDown;  // clear the variant bit
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 2: {
        if (w->anim_frames_left > 0)
            return;
        s16 anim = anim_pick(w, 0, mem_f32(A_OPP_DISTANCE));  // a2: g_opp_dist's word (f32 in an integer register)
        wrestler_set_anim(w, anim, 1);
        w->dir = ring_zone_of(&w->pos);
        // 0x800E742C: f32 pairs (x, z) by ring zone, the roll's slide vector
        w->step_vec.x = mem_f32(0x800E742Cu + 8u * (u32)(s32)w->dir);
        w->step_vec.z = mem_f32(0x800E7430u + 8u * (u32)(s32)w->dir);
        // 0x800E741C: s32 by ring zone, the facing to roll out at; into the slot's 16-byte record word at
        // 0x800F06EC (Revenge's A_SLOT_PLACE_FACING)
        mem_w32(A_SLOT_PLACE_FACING + 16u * (u32)(s32)g_cur_slot, mem_u32(0x800E741Cu + 4u * (u32)(s32)w->dir));
        w->flags_hi |= 0;
        w->flags_lo |= flags_lo::RunAgain;
        w->state_step = (s16)(w->state_step + 1);
        return;
    }
    case 3:
        wrestler_turn_toward(w, mem_s32(A_SLOT_PLACE_FACING + 16u * (u32)(s32)g_cur_slot), 341, 0);
        wrestler_translate(w, &w->step_vec);
        if ((u16)keep_in_bounds_self(w, 1.0f, 0, 2) != 0)
            wrestler_set_state(w, state::DropDown);
        return;
    default:
        return;
    }
}

// N64 0x800AF230: handler of state 0x64 (holding the opponent for the partner): only calls its body,
// state_64_rear_lift_attacker_body (0x800DB5B0).
// Revenge: state_72_rear_lift_attacker (0x800A525C). No difference found.
void state_64_rear_lift_attacker() {
    state_64_rear_lift_attacker_body();
}

// N64 0x800AF2A8: handler of state 0x67 (carried on the opponent's shoulders): only calls its body,
// state_67_carry_defender_body (0x800DCB80).
// Revenge: state_75_carry_defender (0x800A52B0). No difference found.
void state_67_carry_defender() {
    state_67_carry_defender_body();
}

// N64 0x800AF95C: state 0x6A, the wrestler receiving a double-team move: plays part 2 of the leader's (rec_c's)
// move alongside rec_c and rec_d; the move's hit lands on frame 1, and at the end the aftermath check, or
// wrestler_settle_pose when it says no.
// Revenge: state_78_double_team_victim (0x800A572C). No difference found beyond offsets and addresses (the
// slot record table is at 0x800F06E0 here); move_aftermath_check's result is tested as a full word.
// - Step 0: anim_style(rec_c, 2), mode 0; the position snapped onto point_120 (vec_sub +
//   wrestler_translate); position and facing copied into the slot's 16-byte record at 0x800F06E0; step 1.
// - Step 1: pair_follow(rec_c, rec_d, 4.0, 0, 0xFFFFE); with 1 frame left apply_damage(rec_c, rec_c, self);
//   when the animation is over, anim_end_apply, then move_aftermath_check(rec_c, self, 2) and
//   wrestler_settle_pose when it returns 0.
void state_6A_double_team_victim() {
    s16 step = g_cur_wrestler->state_step;
    if (step == 0) {
        s16 anim = anim_style(g_cur_rec_c, 2);
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        Vec3 delta;
        vec_sub(&g_cur_wrestler->pos, &g_cur_wrestler->point_120, &delta);
        wrestler_translate(g_cur_wrestler, &delta);
        Wrestler *w = g_cur_wrestler;
        // The slot's 16-byte record at 0x800F06E0 (Revenge's 0x800F9B18 table): position x, y, z, then the
        // facing (word copies; lb: signed slot).
        u32 rec = A_SLOT_PLACES + ((u32)(s32)g_cur_slot << 4);
        mem_wf32(rec, w->pos.x);
        mem_wf32(rec + 4, w->pos.y);
        mem_wf32(rec + 8, w->pos.z);
        mem_w32(rec + 12, (u32)w->facing);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
    } else if (step == 1) {
        pair_follow(g_cur_wrestler, g_cur_rec_c, g_cur_rec_d, 4.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left == 1)
            apply_damage(g_cur_rec_c, g_cur_rec_c, g_cur_wrestler);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        if (move_aftermath_check(g_cur_rec_c, g_cur_wrestler, 2) != 0)
            return;
        wrestler_settle_pose(g_cur_wrestler);
    }
}

// N64 0x800AFD10: state 0x6C, the striker pulled down from the apron to the floor (pair set up by
// floor_grapple_anim): placed and animated there, slides into place, and at the end of the animation takes the
// generic move that goes with the animation, then the move's end.
// Revenge: state_7A_grapple_from_floor_defender (0x800A5A40). Animations 3383 / 3393 -> move 30, 3385 -> 31,
// 3391 -> 32 (Revenge: 4278 / 4270 / 4276); and here wrestler_set_generic_move and apply_damage run for any
// animation (Revenge skips both when no animation matches), with the move number then left uninitialised.
// - Step 0: floor_grapple_anim(self, opponent, the facing word +12 of this slot's record at 0x800F06E0); step 1,
//   and on into step 1 the same frame.
// - Step 1: scripted_slide_step toward that facing; on its done result, step 2.
// - Step 2: when the animation ends: wrestler_set_generic_move(self, move by animation), apply_damage(self,
//   opponent, self), anim_end_apply and wrestler_settle_pose.
void state_6C_grapple_from_floor_defender() {
    switch (g_cur_wrestler->state_step) {
    case 0:
        // the facing word (+12) of this slot's 16-byte record in the 0x800F06E0 table (lb: signed slot)
        floor_grapple_anim(g_cur_wrestler, g_cur_opponent, A_SLOT_PLACES + ((u32)(s32)g_cur_slot << 4) + 12);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 1:
        if (scripted_slide_step(g_cur_wrestler, mem_s32(A_SLOT_PLACE_FACING + ((u32)(s32)g_cur_slot << 4))) != 0)
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 2: {
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        s16 move;
        switch (g_cur_wrestler->anim_id) {
        case 3383:
        case 3393:
            move = 30;
            break;
        case 3385:
            move = 31;
            break;
        case 3391:
            move = 32;
            break;
        default:
            // ? the original passes its uninitialised stack local (sp+0x26) to wrestler_set_generic_move here.
            WT_UNDECOMPILED("state_6C: animation without a move: the original uses an uninitialised move number");
        }
        wrestler_set_generic_move(g_cur_wrestler, move);
        apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        return;
    }
    default:
        return;
    }
}

// N64 0x800B2628: no count-out under way: shows the count-out HUD, sets the count-out clock to 0:00 and the
// counts left to the ring-out setting's count length.
// Revenge: countout_reset (0x800B9148). No difference found.
void countout_reset() {
    hud_countout_show();
    clock_set(A_COUNTOUT_CLOCK, 0, 0);
    // counts left = g_countout_lengths[g_countout_setting] (lb of both: signed)
    mem_w8(A_COUNTOUT_LEFT, (u8)mem_s8(A_COUNTOUT_COUNTS + (u32)(s32)mem_s8(A_COUNTOUT_SETTING)));
}

// N64 0x800B6010: CPU AI in the ring with the opponent on the floor: the early target checks, then a table
// when a ring-out count is late; with traits 0x300 a dive (mode 47) when the opponent is far enough; else a
// mode from a table.
// Revenge: ai_vs_floor (0x800AA9A0). The early checks are ai_try_switch_target and ai_check_target_tag (no
// corner-climb check); the late-count test is fewer than 5 counts left; the traits word is header +0x1C with
// mask 0x300 (0x100 for the 280 distance); the chances are 200 (class 9) and 50 (class 1).
// - Any early check that acts ends the decision.
// - Ring-out count on with fewer than 5 counts left: table 0x800E765C.
// - Traits 0x300: opponent class 9, perceived opponent escape 61 or more and a 200 chance: mode 47 when the
//   distance is over 280 (traits 0x100) or 490. Then opponent class 1 and a 50 chance: the same test.
// - Otherwise table 0x800E7638.
void ai_vs_floor() {
    if (ai_try_switch_target() != 0)
        return;
    if (ai_check_target_tag() != 0)
        return;
    if (mem_s8(A_COUNTOUT_SETTING) != countout::Off && mem_s8(A_COUNTOUT_LEFT) < 5) {  // ring-out count on, late
        ai_pick_mode_weighted(0x800E765C);
        return;
    }
    // attrs points at the wrestler's header in RDRAM; +0x1C is its traits word.
    if (mem_u32(g_ai_self->attrs + 0x1C) & 0x300) {
        if (g_ai_cur_block->opp_class == 9 && g_ai_cur_block->a28 >= 61 && chance_check(200) != 0) {
            f32 limit;
            if (mem_u32(g_ai_self->attrs + 0x1C) & 0x100)
                limit = 280.0f;
            else
                limit = 490.0f;
            if (limit < g_ai_cur_block->dist_p) {
                ai_set_mode(ai_mode::GoOutsideToOpponent);  // 47: dive
                return;
            }
        }
        if (g_ai_cur_block->opp_class == 1 && chance_check(50) != 0) {
            f32 limit;
            if (mem_u32(g_ai_self->attrs + 0x1C) & 0x100)
                limit = 280.0f;
            else
                limit = 490.0f;
            if (limit < g_ai_cur_block->dist_p) {
                ai_set_mode(ai_mode::GoOutsideToOpponent);  // 47: dive
                return;
            }
        }
    }
    ai_pick_mode_weighted(0x800E7638);
}

// N64 0x800B6238: CPU AI on the apron with the opponent on the floor: the early target checks, else mode 21.
// Revenge: ai_vs_apron_to_floor (0x800AABA0). The early checks are ai_try_switch_target and ai_check_target_tag
// (no corner-climb check).
void ai_vs_apron_to_floor() {
    if (ai_try_switch_target() != 0)
        return;
    if (ai_check_target_tag() != 0)
        return;
    ai_set_mode(ai_mode::HeadForRing);
}

// N64 0x800B6598: CPU AI on the floor (flags_lo 0x10) and not 0x100: climbs back in (mode 21) and returns 1
// when the ring-out count has fewer than 6 counts left, or, with no ring-out count, on a 100 chance; else 0.
// Revenge: ai_maybe_climb_in (0x800AB0E8). With a count on, no chance roll (Revenge: 200 x (6 - left)); with
// none, a 100 chance (Revenge: 20).
s32 ai_maybe_climb_in() {
    // The original tests the 64-bit flags pair with a high-word mask of 0: only flags_lo counts.
    if (!(g_ai_self->flags_lo & flags_lo::OnFloor))
        return 0;
    if (g_ai_self->flags_lo & flags_lo::Out)
        return 0;
    if (mem_s8(A_COUNTOUT_SETTING) == countout::Off) {  // no ring-out count
        if (chance_check(100) != 0) {
            ai_set_mode(ai_mode::HeadForRing);
            return 1;
        }
        return 0;
    }
    if (mem_s8(A_COUNTOUT_LEFT) < 6) {
        ai_set_mode(ai_mode::HeadForRing);
        return 1;
    }
    return 0;
}

// N64 0x800B67A0: CPU AI in a two-team match (match type 0x200, not rule 0x40): presses C-right (block
// pressed = 1, tag) and returns 1 when it and its target (+0x343) stand so that a tag is due; else 0.
// Revenge: ai_check_target_tag (0x800AB2B4). No difference found beyond the masks: flags_lo 8 (apron),
// 4 (ring), 2 (legal), and the target index at +0x343.
// - Self on the apron (8) without 2: target without 2 and on the apron -> press.
// - Then self in the ring (4) with 2: target without 2 and not in the ring -> press.
s32 ai_check_target_tag() {
    if (!(mem_u16(A_MATCH_TYPE) & match_type::Tag))  // two teams
        return 0;
    if (mem_u16(A_MATCH_RULES) & match_rules::NoTag)
        return 0;
    // The original tests each 64-bit flags pair with a high-word mask of 0: only flags_lo counts.
    if (g_ai_self->flags_lo & flags_lo::OnApron) {  // self on the apron
        if (!(g_ai_self->flags_lo & flags_lo::Legal)) {
            s8 target_slot = g_ai_self->opponent;  // +0x343, lb
            if ((u32)target_slot >= 4) WT_UNDECOMPILED("ai_check_target_tag: target slot out of range");  // the original does not check
            u32 target_flags = g_wrestlers[target_slot].flags_lo;
            if (!(target_flags & flags_lo::Legal) && (target_flags & flags_lo::OnApron)) {
                g_ai_cur_block->pressed = btn::CRight;  // 1: tag
                return 1;
            }
        }
    }
    if (!(g_ai_self->flags_lo & flags_lo::InRing))  // self in the ring
        return 0;
    if (!(g_ai_self->flags_lo & flags_lo::Legal))
        return 0;
    s8 target_slot = g_ai_self->opponent;  // +0x343, lb
    if ((u32)target_slot >= 4) WT_UNDECOMPILED("ai_check_target_tag: target slot out of range");  // the original does not check
    u32 target_flags = g_wrestlers[target_slot].flags_lo;
    if (target_flags & flags_lo::Legal)
        return 0;
    if (target_flags & flags_lo::InRing)
        return 0;
    g_ai_cur_block->pressed = btn::CRight;  // 1: tag
    return 1;
}

// N64 0x800B6968: CPU AI against a grappling opponent: a mode from a table by the distance; close in, with a
// chance of skill x 1.3, table 0x800E7730 when the opponent is in state 0x3D with flags78 0x2.
// Revenge: ai_vs_grappler (0x800AB560). No difference found beyond the tables and numbers.
// - Distance over 200: table 0x800E76BC; over 160: 0x800E76E0.
// - Else the chance (skill x 1.3 in f64, truncated), then state 0x3D: flags78 0x2 -> 0x800E7730, else
//   0x800E7718; no chance or another state: 0x800E7718.
void ai_vs_grappler() {
    if (200.0 < (f64)g_ai_cur_block->dist_p) {
        ai_pick_mode_weighted(0x800E76BC);
        return;
    }
    if (160.0 < (f64)g_ai_cur_block->dist_p) {
        ai_pick_mode_weighted(0x800E76E0);
        return;
    }
    // 1.3 is the f64 at 0x800E8558; cvt.w.d with the rounding mode set to truncate.
    if (chance_check((s16)(s32)((f64)g_ai_cur_block->skill * 1.3)) != 0 && g_ai_opp->state == state::GrappleAttempt) {
        if (g_ai_opp->flags78 & flags78::Strong)  // strong grapple
            ai_pick_mode_weighted(0x800E7730);
        else
            ai_pick_mode_weighted(0x800E7718);
        return;
    }
    ai_pick_mode_weighted(0x800E7718);
}

// N64 0x800B7090: CPU AI against a cornered opponent: a running corner attack (mode 35) on a skill chance when
// over 130 away; a taunt (mode 34) with perceived opponent escape 61 or more, perceived opponent health under
// 50 and a 50 chance; else a table by the perceived opponent escape.
// Revenge: ai_vs_cornered (0x800ABD50). The skill-chance branch here sets mode 35 directly when over 130 away
// (Revenge: a table when over 160) and comes first; the taunt thresholds are 61 / 50 (Revenge 91 / 40); the
// last table choice is by escape 31 or more only.
// - Skill chance and distance over 130: mode 35.
// - Escape 61+, health under 50 and a 50 chance: mode 34.
// - Escape 31 or more: table 0x800E7868, else 0x800E7874.
void ai_vs_cornered() {
    // 130.0 is the f64 at 0x800E8588.
    if (chance_check(g_ai_cur_block->skill) != 0 && 130.0 < (f64)g_ai_cur_block->dist_p) {
        ai_set_mode(ai_mode::RunThenMove);
        return;
    }
    if (g_ai_cur_block->a28 >= 61 && g_ai_cur_block->a24 < 50 && chance_check(50) != 0) {
        ai_set_mode(ai_mode::TauntAtOpponent);
        return;
    }
    if (g_ai_cur_block->a28 >= 31)
        ai_pick_mode_weighted(0x800E7868);
    else
        ai_pick_mode_weighted(0x800E7874);
}

// N64 0x800B71A0: CPU AI against an opponent on the turnbuckle: sets block +0x00 to 4, then picks AI mode 39,
// 40, 41 or 42 from the CPU's flags_lo (4 / 8 / 0x10), the corner distance on the opponent's side (block
// corners[opponent dir]), the opponent's state (9, steps 3/4/7) and skill chances. Without any of the three
// flags it sets no mode.
// Revenge: ai_vs_turnbuckle (0x800ABE20). No difference found beyond the masks, the state number and offsets.
// - flags_lo 4 (ring):
//   - Corner distance over 380 -> 39.
//   - Else the opponent in state 9 at step 3, 4 or 7 and a skill chance: corner distance under 200 -> 41,
//     else step 3 -> 42, else 40.
//   - Otherwise a skill chance -> 40, else 39.
// - flags_lo 8 (apron): 40.
// - flags_lo 0x10 (floor): corner distance under 380 -> 40, else 39.
void ai_vs_turnbuckle() {
    g_ai_cur_block->a00 = 4;
    // 64-bit flag tests: the flags_hi half is masked with 0 (never set) throughout.
    if (g_ai_self->flags_lo & flags_lo::InRing) {  // in the ring
        s16 dir = g_ai_opp->dir;
        if ((u32)dir >= 4) WT_UNDECOMPILED("corner index (opponent dir) out of range");  // the original does not check
        // 380.0 is the f64 at 0x800E8590.
        if ((f64)g_ai_cur_block->corners[dir] > 380.0) {
            ai_set_mode(ai_mode::Wander);
            return;
        }
        Wrestler *o = g_ai_opp;
        if (o->state == state::TurnbucklePerch &&
            (o->state_step == 3 || o->state_step == 4 || o->state_step == 7) &&
            chance_check(g_ai_cur_block->skill) != 0) {
            dir = g_ai_opp->dir;
            if ((u32)dir >= 4) WT_UNDECOMPILED("corner index (opponent dir) out of range");  // the original does not check
            if ((f64)g_ai_cur_block->corners[dir] < 200.0)
                ai_set_mode(ai_mode::WalkOutOfCorner);
            else if (g_ai_opp->state_step == 3)
                ai_set_mode(ai_mode::WalkOutOfCornerAlternate);
            else
                ai_set_mode(ai_mode::DodgeDive);
            return;
        }
        if (chance_check(g_ai_cur_block->skill) != 0)
            ai_set_mode(ai_mode::DodgeDive);
        else
            ai_set_mode(ai_mode::Wander);
        return;
    }
    if (g_ai_self->flags_lo & flags_lo::OnApron) {  // on the apron
        ai_set_mode(ai_mode::DodgeDive);
        return;
    }
    if (g_ai_self->flags_lo & flags_lo::OnFloor) {  // on the floor
        s16 dir = g_ai_opp->dir;
        if ((u32)dir >= 4) WT_UNDECOMPILED("corner index (opponent dir) out of range");  // the original does not check
        // 380.0 is the f64 at 0x800E8598.
        if ((f64)g_ai_cur_block->corners[dir] < 380.0)
            ai_set_mode(ai_mode::DodgeDive);
        else
            ai_set_mode(ai_mode::Wander);
    }
}

// N64 0x800B9A94: C-up at the ropes. Returns 1 when it started a state (or a tag), 0 when not.
// Revenge: input_c_up (0x800DEF84). What differs:
// - Places are flags_lo 0x04 ring / 0x08 apron / 0x10 floor.
// - The ring branch drops the weapon first and calls tag_try_partner (one argument).
// - The apron branch takes dir from ring_zone (+0x32) instead of calling ring_zone_of, has no tag-match /
//   illegal-man logic (tag_try_partner, then apron_enter_try) and its "over the ropes" branch is gated by
//   match rule 0x04, not may_leave_ring.
// - The floor branch needs flags_lo 0x100 clear, has no illegal_check and drops the weapon after the state.
// What it does:
// - In the ring (flags_lo 0x04) with C-up pressed and the 8-way direction's bits (table 0x800E708E) in
//   buttons & dpad: dir = dpad_to_side, weapon_drop, a tag (tag_try_partner) or state 0x54.
// - On the apron (flags_lo 0x08): dir = ring_zone. With the side's bit (0x800E7078) in buttons & dpad and
//   C-up: tag_try_partner, else apron_enter_try (1 when either acts). Then with C-up and the side's other bit
//   (0x800E7070) and match rule 0x04 clear: dir = dpad_to_side_any, state 0x54.
// - On the floor (flags_lo 0x10, not 0x100) with C-up: dir = ring_zone_of(point_120); with the side's
//   bit (0x800E7078) in buttons & dpad: state 0x55, weapon_drop.
s32 input_c_up(Wrestler *w, u16 buttons, u16 pressed, u16 dpad) {
    // The original also tests flags_hi & 0 (never set) with each flags_lo test.
    if ((w->flags_lo & flags_lo::InRing) && (pressed & btn::CUp)) {  // in the ring
        u16 toward = (u16)(buttons & dpad);  // sp+38
        s16 direction = (s16)dpad_dir8(dpad);
        // 0x800E708E: u16 per 8-way direction, the d-pad bits that count as toward the ropes.
        if (mem_u16(A_DPAD_BUTTONS + (u32)((s32)direction * 2)) & toward) {
            w->dir = (s16)dpad_to_side(toward);
            weapon_drop(w);
            if (!tag_try_partner(w))
                wrestler_set_state_now(w, state::DropDown);  // 0x54
            return 1;
        }
    }
    if (w->flags_lo & flags_lo::OnApron) {  // on the apron
        w->dir = w->ring_zone;
        // 0x800E7078: u16 per side, the d-pad bits toward the ring (Revenge's 0x800E3CD8).
        if ((mem_u16(A_SIDE_IN_DPAD + (u32)((s32)w->dir * 2)) & (u16)(buttons & dpad)) && (pressed & btn::CUp)) {
            if (tag_try_partner(w))
                return 1;
            if (apron_enter_try(w))
                return 1;
        }
        if (pressed & btn::CUp) {
            // 0x800E7070: u16 per side, the d-pad bits away from the ring (Revenge's 0x800E3CD0).
            if (mem_u16(A_SIDE_DPAD + (u32)((s32)w->dir * 2)) & (u16)(buttons & dpad)) {
                if (!(mem_u16(A_MATCH_RULES) & match_rules::InRingOnly)) {
                    w->dir = dpad_to_side_any(w, dpad);
                    wrestler_set_state_now(w, state::DropDown);  // 0x54
                    return 1;
                }
            }
        }
    }
    if (!(w->flags_lo & flags_lo::OnFloor))  // on the floor
        return 0;
    if (w->flags_lo & flags_lo::Out)
        return 0;
    if (!(pressed & btn::CUp))
        return 0;
    w->dir = ring_zone_of(&w->point_120);
    if (!(mem_u16(A_SIDE_IN_DPAD + (u32)((s32)w->dir * 2)) & (u16)(buttons & dpad)))
        return 0;
    wrestler_set_state_now(w, state::ClimbOnto);  // 0x55
    weapon_drop(w);
    return 1;
}

// N64 0x800BA694: a strike at the opponent across the ropes from the apron: the state by the d-pad or by
// where the opponent is. `rec` is the RDRAM record 0x800F0720 (its +12: the angle toward the opponent).
// Revenge: apron_strike_start (0x800DFC8C). Numbers only: states 0x1A / 0x1B / 0x1C, places flags_lo
// 0x04 / 0x10 / 0x08, the turn bit flags_hi 0x20, tables 0x800E7078 / 0x800E7070.
// - The side's bit in 0x800E7078 in buttons: state 0x1A; its bit in 0x800E7070: state 0x1B.
// - Else the opponent in the ring: 0x1A; on the floor: 0x1B; on the apron: flags_hi 0x20 cleared, set
//   when angle_diff(facing, the angle toward the opponent) is not positive, and state 0x1C.
void apron_strike_start(Wrestler *w, Wrestler *o, u16 buttons, u32 rec) {
    // 0x800E7078 / 0x800E7070: u16 per side (ring_zone), the d-pad bits toward / away from the ring.
    if (mem_u16(A_SIDE_IN_DPAD + (u32)((s32)w->ring_zone * 2)) & buttons) {
        wrestler_set_state_now(w, state::ApronStrikeIntoRing);  // 0x1A
        return;
    }
    if (mem_u16(A_SIDE_DPAD + (u32)((s32)w->ring_zone * 2)) & buttons) {
        wrestler_set_state_now(w, state::ApronStrikeDownToFloor);  // 0x1B
        return;
    }
    // The original also tests flags_hi & 0 (never set) with each flags_lo test.
    if (o->flags_lo & flags_lo::InRing) {  // opponent in the ring
        wrestler_set_state_now(w, state::ApronStrikeIntoRing);  // 0x1A
        return;
    }
    if (o->flags_lo & flags_lo::OnFloor) {  // opponent on the floor
        wrestler_set_state_now(w, state::ApronStrikeDownToFloor);  // 0x1B
        return;
    }
    if (!(o->flags_lo & flags_lo::OnApron))  // opponent on the apron
        return;
    w->flags_hi &= ~(u32)flags_hi::CounterClockwise;  // the original also ands flags_lo with -1
    s32 turn = angle_diff(w->facing, mem_s32(rec + 12));  // sp+28
    if (turn <= 0)
        w->flags_hi |= flags_hi::CounterClockwise;  // the original also ors 0 into flags_lo
    wrestler_set_state_now(w, state::ApronStrikeAlongApron);  // 0x1C
}

// N64 0x800BAA0C: the ground grapple on a lying opponent within reach. Returns 1 when it starts.
// Revenge: cover_try (0x800E0420). What differs: no match-rule / in-ring gate and no flags_lo 0x03 test;
// the opponent must have flags_lo 0x10000 (instead of Revenge's down bit) and not flags_hi 0x04; the reach
// is body + 90.0 (Revenge 100.0) and is tested first; the wrestler's header trait 0x2 forbids it; the
// pair's flags and links are set here (Revenge's wrestler_pair_set_state_move): states 0x33 / 0x34.
// - The opponent has flags_lo 0x10000 (? lying) and `distance` < lying_body_dist + 90.0.
// - Not o->flags_hi 0x04; both share flags_lo 0x04 (ring) or 0x10 (floor); not header trait 0x2.
// - w: flags_hi 0x01000000 off, flags_hi 0x04 and flags_lo 0x06000000 on; o: flags_hi 0x04 and
//   flags_lo 0x02000000 on; states 0x33 / 0x34; the pair links; ground_side 0.
s32 input_stir(Wrestler *w, Wrestler *o, f32 distance) {
    if (!(o->flags_lo & flags_lo::Down))  // (the flags_hi half is 0)
        return 0;
    f32 body_dist = lying_body_dist(&o->pos, &w->point_120, o->facing);
    if (!((f64)distance < (f64)body_dist + 90.0))  // 0x800E8618 = f64 90.0
        return 0;
    if (o->flags_hi & flags_hi::Busy)  // (the flags_lo half is 0)
        return 0;
    u32 shared_flags = w->flags_lo & o->flags_lo;
    if (!(shared_flags & flags_lo::InRing) && !(shared_flags & flags_lo::OnFloor))  // a place both share: ring or floor (the flags_hi half is 0)
        return 0;
    // attrs holds the N64 address of the move-set header; its traits word at +0x1C
    if (mem_u32(w->attrs + 0x1C) & 0x2)
        return 0;
    w->flags_hi &= ~(u32)flags_hi::FromCrouch;  // the original also ands flags_lo with -1
    w->flags_hi |= flags_hi::Busy;
    w->flags_lo |= (flags_lo::Updated | flags_lo::PairLeader);
    o->flags_hi |= flags_hi::Busy;
    o->flags_lo |= flags_lo::Updated;
    wrestler_set_state(w, state::GroundGrappleAttacker);  // 0x33
    wrestler_set_state(o, state::GroundGrappleDefender);  // 0x34
    w->pair_slot = o->slot;
    o->opponent = w->slot;
    o->pair_other = w->slot;
    w->ground_side = 0;
    return 1;
}

// N64 0x800BB410: body of state_3B_crouch_after_get_up (the handler only calls it): getting up from the ground, with
// the chance to grab the downed opponent or start a running ground attack on the way up.
// Revenge: state_42_crouch_after_get_up_body (0x800E09DC). What differs:
// - wrestler_push_apart(w, 0, -1, 2) where Revenge slides; keep_in_bounds_self joints 2; animation 3054.
// - The grab is a call to input_stir (A held, or L held with ground_side |= 0x10) and C-down runs
//   cover_try; each success sets flags_hi 0x01000000.
// - The "input" test reads g_cur_far (state 0x16); the end state is 0x27.
// What it does:
// - Every frame: wrestler_push_apart(w, 0, -1, 2) and keep_in_bounds_self(2.0, 0, 2).
// - Step 0: the get-up animation (mode 6), step 1.
// - Step 1: on the last frame the animation's end, animation 3054 at mode 1, step 3.
// - Step 2: get_up_anim (result unused), step 3, and on into step 3.
// - Step 3: unless the match is decided: A held and input_stir, or L held and input_stir
//   (ground_side |= 0x10), or C-down held and cover_try: flags_hi 0x01000000, done.
//   Else with g_cur_far state 0x16 at step 2. Else (and when the match is decided) stance_turn_anim toward
//   the opponent and step 4.
// - Step 4: the turn; at the end of the animation its end and state 0x27.
void state_3B_crouch_after_get_up_body() {
    wrestler_push_apart(g_cur_wrestler, 0, -1, 2);
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 2);
    switch ((u16)g_cur_wrestler->state_step) {  // lhu
    case 0:
        wrestler_set_anim(g_cur_wrestler, get_up_anim(g_cur_wrestler), 6);
        g_cur_wrestler->state_step++;
        break;
    case 1:
        if (g_cur_wrestler->anim_frames_left != 1)
            break;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_anim(g_cur_wrestler, 3054, 1);
        g_cur_wrestler->state_step = 3;
        break;
    case 2:
        get_up_anim(g_cur_wrestler);
        g_cur_wrestler->state_step++;
        // fall through
    case 3:
        if (!(mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver)) {  // winner decided
            if ((g_cur_buttons & btn::A)
                && input_stir(g_cur_wrestler, g_cur_opponent, mem_f32(A_OPP_DISTANCE))) {
                g_cur_wrestler->flags_hi |= flags_hi::FromCrouch;  // the original also ors 0 into flags_lo
                return;
            }
            if ((g_cur_buttons & btn::L)
                && input_stir(g_cur_wrestler, g_cur_opponent, mem_f32(A_OPP_DISTANCE))) {
                g_cur_wrestler->flags_hi |= flags_hi::FromCrouch;  // the original also ors 0 into flags_lo
                g_cur_wrestler->ground_side = (u8)(g_cur_wrestler->ground_side | 0x10);
                return;
            }
            if ((g_cur_buttons & btn::CDown)
                && cover_try(g_cur_wrestler, g_cur_opponent, mem_f32(A_OPP_DISTANCE))) {
                g_cur_wrestler->flags_hi |= flags_hi::FromCrouch;  // the original also ors 0 into flags_lo
                return;
            }
            if (g_cur_far != 0) {
                wrestler_set_state_now(g_cur_wrestler, state::Taunt);  // 0x16
                g_cur_wrestler->state_step = 2;
                return;
            }
        }
        // 0x800F072C: s32 (symbol "b"), the angle toward the opponent (Revenge's A_FACING_TO_OPPONENT).
        stance_turn_anim(g_cur_wrestler, mem_s32(A_FACING_TO_OPPONENT));
        g_cur_wrestler->state_step++;
        break;
    case 4:
        g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        break;
    default:
        break;
    }
}

// N64 0x800BB7D8: body of state_3C_get_up: up from the ground, with a getup attack, a grapple or a turn
// toward the opponent, while counting how long A / B are held (s16 per slot at 0x800F06C0 / 0x800F06C8)
// and gathering the directions held with them (g_grapple_input).
// Revenge: state_43_get_up_body (0x800E0D60). What differs:
// - wrestler_push_apart(w, 0, -1, 2) where Revenge slides; keep_in_bounds_self joints 2.
// - flags_hi 0x00200000 is the A-strike bit and flags_hi 0x80 the one cleared at the end; animations 3054 / 3055.
// - Step 1's fall-back sets flags_lo 0x01000000 (rerun); no opponent_switch_nearest.
// - The turn sets flags_lo 0x10000000 on arrival; the input test reads g_cur_far (state 0x16).
// - L gives animation 3055 without a flags_lo test; A or B with R both give state 0x20 (no grapple-attempt
//   branch, no step 7).
// - The end's A-held branch picks by header trait 0x2 (not flags_lo).
// What it does:
// - Every frame: wrestler_push_apart(w, 0, -1, 2) and keep_in_bounds_self(2.0, 0, 2).
// - Step 0: the get-up animation (mode 6), the three per-slot counters cleared, flags_hi 0x00200000 off,
//   count_timer 150, step 1, and on into step 1.
// - Step 1: at the end of the animation its end; unless the match is decided, with R held and
//   (wrestler_may_act or flags_lo 0x10) animation 3054 and step 2; else step 3 with flags_lo 0x01000000.
// - Step 2: the turn toward the opponent (113 per frame).
//   - With g_cur_far: state 0x16 (step 2), return.
//   - L held: animation 3055, step 5, return.
//   - count_timer counts down; without R step 3.
//   - With R: when the time is out, or (not wrestler_may_act and flags_lo 0x04): step 3, return; else A or
//     B held: state 0x20, return.
// - Step 3: stance_turn_anim toward the opponent, step 4.
// - Step 4: the turn; at the end of the animation step 6.
// - Step 5: at the end of the animation step 6.
// - After the steps (not after the ones that return): the held counters and directions.
// - Then at step 6: flags_hi 0x80 off, the animation's end, and when the wrestler may act (or flags_lo
//   0x10): A counted: with header trait 0x2 flags_hi 0x00200000, the B count takes the A count and state
//   0x1D, else state 0x3D; B counted: state 0x1D; each at step 1. Otherwise state 0x27.
void state_3C_get_up_body() {
    wrestler_push_apart(g_cur_wrestler, 0, -1, 2);
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 2);
    switch ((u16)g_cur_wrestler->state_step) {  // lhu
    case 0:
        wrestler_set_anim(g_cur_wrestler, get_up_anim(g_cur_wrestler), 6);
        // s16 per slot at 0x800F06C0 / 0x800F06C8: frames A / B held (Revenge's 0x800FADBE / 0x800F9B70)
        mem_w16(A_HELD_FRAMES_A + (u32)((s32)g_cur_slot * 2), 0);
        mem_w16(A_STRIKE_HOLD_FRAMES + (u32)((s32)g_cur_slot * 2), 0);
        mem_w16(A_DPAD_WORD + (u32)((s32)g_cur_slot * 2), 0);  // directions held with them
        g_cur_wrestler->flags_hi &= ~(u32)flags_hi::StrikeFromA;  // the original also ands flags_lo with -1
        g_cur_wrestler->count_timer = 150;
        g_cur_wrestler->state_step++;
        // fall through
    case 1:
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        anim_end_apply(g_cur_wrestler);
        if (!(mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver) && (g_cur_buttons & btn::R)  // winner decided
            && (wrestler_may_act(g_cur_wrestler) || (g_cur_wrestler->flags_lo & flags_lo::OnFloor))) {  // on the floor
            wrestler_set_anim(g_cur_wrestler, 3054, 1);
            g_cur_wrestler->state_step++;
            break;
        }
        g_cur_wrestler->state_step = 3;
        g_cur_wrestler->flags_lo |= flags_lo::RunAgain;  // run the state again this frame (the flags_hi half is 0)
        break;
    case 2:
        // 0x800F072C: s32 (symbol "b"), the angle toward the opponent; flags_lo 0x10000000 on arrival.
        wrestler_turn_toward(g_cur_wrestler, mem_s32(A_FACING_TO_OPPONENT), 113, (u64)flags_lo::FaceOpponent);
        if (g_cur_far != 0) {
            wrestler_set_state_now(g_cur_wrestler, state::Taunt);  // 0x16
            g_cur_wrestler->state_step = 2;
            return;
        }
        if (g_cur_buttons & btn::L) {
            wrestler_set_anim(g_cur_wrestler, 3055, 1);
            g_cur_wrestler->state_step = 5;
            return;
        }
        g_cur_wrestler->count_timer = (s16)(g_cur_wrestler->count_timer - 1);
        if (!(g_cur_buttons & btn::R)) {
            g_cur_wrestler->state_step++;
            break;
        }
        if (g_cur_wrestler->count_timer < 0
            || (!wrestler_may_act(g_cur_wrestler) && (g_cur_wrestler->flags_lo & flags_lo::InRing))) {  // in the ring
            g_cur_wrestler->state_step++;
            return;
        }
        if (g_cur_buttons & (btn::A | btn::B)) {
            wrestler_set_state_now(g_cur_wrestler, state::GetUpAttack);  // 0x20
            return;
        }
        break;
    case 3:
        stance_turn_anim(g_cur_wrestler, mem_s32(A_FACING_TO_OPPONENT));
        g_cur_wrestler->state_step++;
        break;
    case 4:
        g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);
        if (g_cur_wrestler->anim_frames_left <= 0)
            g_cur_wrestler->state_step = 6;
        break;
    case 5:
        if (g_cur_wrestler->anim_frames_left <= 0)
            g_cur_wrestler->state_step = 6;
        break;
    default:
        break;
    }

    // The held counters: frames A / B are held (s16 per slot), and the directions (0xF00) held while
    // either runs.
    if (g_cur_buttons & btn::A) {
        u32 held_a_at = A_HELD_FRAMES_A + (u32)((s32)g_cur_slot * 2);
        mem_w16(held_a_at, (u16)(mem_s16(held_a_at) + 1));
    } else {
        mem_w16(A_HELD_FRAMES_A + (u32)((s32)g_cur_slot * 2), 0);
    }
    if (g_cur_buttons & btn::B) {
        u32 held_b_at = A_STRIKE_HOLD_FRAMES + (u32)((s32)g_cur_slot * 2);
        mem_w16(held_b_at, (u16)(mem_s16(held_b_at) + 1));
    } else {
        mem_w16(A_STRIKE_HOLD_FRAMES + (u32)((s32)g_cur_slot * 2), 0);
    }
    if (mem_s16(A_STRIKE_HOLD_FRAMES + (u32)((s32)g_cur_slot * 2)) | mem_s16(A_HELD_FRAMES_A + (u32)((s32)g_cur_slot * 2))) {
        u32 dirs_at = A_DPAD_WORD + (u32)((s32)g_cur_slot * 2);
        mem_w16(dirs_at, (u16)(mem_u16(dirs_at) | (g_cur_buttons & btn::DPad)));
    } else {
        mem_w16(A_DPAD_WORD + (u32)((s32)g_cur_slot * 2), 0);
    }

    if (g_cur_wrestler->state_step != 6)
        return;
    g_cur_wrestler->flags_hi &= ~(u32)flags_hi::FromTaunt;  // the original also ands flags_lo with -1
    anim_end_apply(g_cur_wrestler);
    if (wrestler_may_act(g_cur_wrestler) || (g_cur_wrestler->flags_lo & flags_lo::OnFloor)) {  // on the floor
        if (mem_s16(A_HELD_FRAMES_A + (u32)((s32)g_cur_slot * 2)) != 0) {
            // attrs holds the N64 address of the move-set header; its traits word at +0x1C
            if (mem_u32(g_cur_wrestler->attrs + 0x1C) & 0x2) {
                g_cur_wrestler->flags_hi |= flags_hi::StrikeFromA;  // the original also ors 0 into flags_lo
                mem_w16(A_STRIKE_HOLD_FRAMES + (u32)((s32)g_cur_slot * 2),
                        (u16)mem_s16(A_HELD_FRAMES_A + (u32)((s32)g_cur_slot * 2)));
                wrestler_set_state_now(g_cur_wrestler, state::Strike);  // 0x1D
                g_cur_wrestler->state_step = 1;
                return;
            }
            wrestler_set_state_now(g_cur_wrestler, state::GrappleAttempt);  // 0x3D
            g_cur_wrestler->state_step = 1;
            return;
        }
        if (mem_s16(A_STRIKE_HOLD_FRAMES + (u32)((s32)g_cur_slot * 2)) != 0) {
            wrestler_set_state_now(g_cur_wrestler, state::Strike);  // 0x1D
            g_cur_wrestler->state_step = 1;
            return;
        }
    }
    wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
}

// N64 0x800BD244: one frame of a dive's flight: between anim_player +0x10 and +0x11 the wrestler moves
// toward the dive target over the frames left; the lying-target bit is dropped once the opponent is not
// 0x28 step 3; from anim_player +9 on it is kept in bounds.
// Revenge: aerial_step (0x800DB348). Numbers only: flags_hi 0x200 (in flight), flags_lo 0x08 cleared at the
// end, the window bytes anim_player +0x10 / +0x11, the point base +0x4C + 16 * move_params +0x0B, the
// tables 0x800F1980 / 0x800F1988, states 0x5E / 0x61 and 0x28; the slot is read with lb.
// - flags_hi 0x200 set.
// - In the flight window: the xz line from w's point by move_params +0x0B to the slot's target is split
//   over the frames left into step_vec; w moves by it; in 0x5E / 0x61 also y by step_vec.y; the frames
//   left count down.
// - flags_ea 0x02: unless the opponent is in 0x28 at step 3, bit 0x10 is cleared.
// - From anim_player +9: flags_hi 0x200 and flags_lo 0x08 cleared, keep_in_bounds_self(4.0, 0, 0xFFFFE).
void aerial_step(Wrestler *w, Wrestler *o) {
    w->flags_hi |= flags_hi::Airborne;  // the original also ors 0 into flags_lo
    s8 slot = w->slot;  // sp+63
    if (!(w->anim_frame < (s32)w->anim_player[0x10]) && !((s32)w->anim_player[0x11] < w->anim_frame)) {
        struct {
            f32 dx;
            f32 distance;
            f32 dz;
            s32 angle;
        } toward;  // sp+40: vec_xz_dist_angle's out record
        s32 point = (s32)(s8)w->move_params[0x0B];  // lb +0x383
        // f32 x / y / z per slot at 0x800F1988, 16 bytes a slot: the dive target (copied to a host Vec3).
        u32 target_at = A_DIVE_TARGET + (u32)((s32)slot * 16);
        Vec3 target;
        target.x = mem_f32(target_at + 0);
        target.y = mem_f32(target_at + 4);
        target.z = mem_f32(target_at + 8);
        vec_xz_dist_angle(&wf<Vec3>(w, (u32)(0x4C + 16 * point)), &target, &toward);
        // s16 per slot at 0x800F1980: the dive's flight frames left (Revenge's A_DIVE_TIMER)
        f32 step = toward.distance / (f32)(s32)mem_s16(A_DIVE_TIMER + (u32)((s32)slot * 2));  // sp+56
        vec_from_angle(toward.angle, step, &w->step_vec);
        wrestler_translate(w, &w->step_vec);
        if (w->state == state::TurnbuckleDiveMoves263And264 || w->state == state::TurnbuckleDiveMove280)  // 0x5E / 0x61
            w->pos.y = w->pos.y + w->step_vec.y;
        u32 timer_at = A_DIVE_TIMER + (u32)((s32)slot * 2);
        mem_w16(timer_at, (u16)(mem_s16(timer_at) - 1));
    }
    if (w->flags_ea & flags_ea::DownedTargetDive) {  // dive onto a lying target
        if (o->state != state::LyingDown || o->state_step != 3)  // not 0x28 at step 3
            w->flags_ea = (u8)(w->flags_ea & ~flags_ea::TargetKeptDown);
    }
    if (!(w->anim_frame < (s32)w->anim_player[ap::HitEnd])) {
        w->flags_hi &= ~(u32)flags_hi::Airborne;
        w->flags_lo &= ~(u32)flags_lo::OnApron;
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
    }
}

// N64 0x800BDC60: the body of the turnbuckle state (state_09_turnbuckle_perch): climbing the corner, waiting on the
// top, and the dive, the move from the top (slot 149) or the climb down.
// Revenge: state_0A_turnbuckle_perch_body (0x800DBB80). What differs:
// - No tag_reach_flags_update or weapon_release: step 1 clears flags_lo 0x80000 instead.
// - The climb-down request is flags_lo 0x80000 (R, the winner decided, the opponent's position) and the
//   climb flag is state_flags 0x1, not a state_counter.
// - The input byte is g_cur_far, tested with A / B / C-down held.
// - The climb check is flags_lo 0x1000 or the header traits 0x4000 (not can_climb_turnbuckle).
// - The dive move is dive_pick (moves 166-171 / 181 / 182, climb kind from header bytes 17-22).
// - A debug shortcut (g_debug_flags 1 with Z) sets the climb kind 0.
// - The C-up tag try is tag_try_partner then apron_enter_try, gated on A / B / C-down held and the timer.
// - Step 4 has no move-193 hold on the opponent, step 5 has no recover call (it ends in 0x27 itself),
//   steps 6 and 7 differ in what they call.
// What it does:
// - Step 0: on the apron (flags_lo 0x8) flags_lo 0x4000; else w is moved to 73.54 from its corner
//   (0x800E6FF0 by dir) along the line from the corner. Then step 1.
// - Step 1: flags_lo 0x80000 cleared. On the apron: state_flags 0x1, climb kind 4 (flags_hi 0x20) or 5,
//   animation 3356 / 3358 or 3357 / 3359 (by flags_lo 0x4000), mode 3, step 3. Else, with flags_lo 0x1000 or
//   header traits 0x4000: state_flags 0x1, the dive move (dive_pick, kept per slot at 0x800F19D0) gives the
//   climb kind from the header; animation 3012 + kind (mode 2); an opponent in 0x28 gains anim_player +4 of
//   escape. Else animation 3016 (mode 2). pair_scripted_place alone, step 2.
// - Step 2: R pressed sets flags_lo 0x80000; at the end of the slide step 3 (climbing) or 6.
// - Step 3: R the same; at the end of the animation the facing from the corner tables by kind, animation
//   3020 (mode 1), count_timer 0, step 4.
// - Step 4 (on the top): flags_hi 0x40410. The winner decided sets flags_lo 0x80000 and skips the input.
//   Else R sets 0x80000; with g_cur_far and A / B / C-down held inside 150 frames: move 149, step 7. C-up
//   with A / B / C-down held inside 150 frames and no flags_lo 0x2: tag_try_partner / apron_enter_try. Holding
//   A / B / C-down without 0x80000 counts up to 150. Then 0x80000 when w may not act and the opponent is in
//   the ring, or with the ring-out count off and the opponent on the floor. With 0x80000: the climb-down
//   animation by kind (mode 1), step 5. Else the dive: dive_pick again (168 after 169 stays 169),
//   wrestler_start_move, and the dive state 0x5D-0x61 by move.
// - Step 5: flags_hi 0x10 before busy_start (anim_player +0x0C); at the end of the animation the last frame,
//   state 0x27.
// - Step 6 (could not climb): at the end of the animation generic move 38 on itself (wrestler_set_generic_move 38,
//   self-hit), the last frame, state 0x27.
// - Step 7 (move 149 from the top): flags_hi 0x40010, count_timer up, R sets 0x80000; at the end of the
//   animation the hit on the opponent, animation 3020, step 4.
void state_09_turnbuckle_perch_body() {
    Wrestler *w;
    switch (g_cur_wrestler->state_step) {  // lhu, unsigned < 8
    case 0:
        w = g_cur_wrestler;
        if (w->flags_lo & flags_lo::OnApron) {  // on the apron
            w->flags_lo |= 0x4000;  // ? picks the second climb animation in step 1
        } else {
            Vec3 corner;  // sp+56; the original leaves y (sp+60) unwritten, vec_xz_dist_angle reads x and z
            // f32 x / z pairs per dir at 0x800E6FF0: the ring corner points
            corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)g_cur_wrestler->dir);
            corner.y = 0.0f;
            corner.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)(s32)g_cur_wrestler->dir);
            struct {
                f32 dx;
                f32 distance;
                f32 dz;
                s32 angle;
            } corner_line;  // sp+40: vec_xz_dist_angle's out record
            vec_xz_dist_angle(&corner, &g_cur_wrestler->point_120, &corner_line);
            // f64 73.53910526280188 at 0x800E87A0
            f32 shift = (f32)(73.53910526280188 - (f64)corner_line.distance);
            vec_from_angle(corner_line.angle, shift, &g_cur_wrestler->step_vec);
            wrestler_translate(g_cur_wrestler, &g_cur_wrestler->step_vec);
        }
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 1: {
        g_cur_wrestler->flags_lo &= 0xFFF7FFFFu;  // the climb-down request cleared
        w = g_cur_wrestler;
        if (w->flags_lo & flags_lo::OnApron) {  // from the apron
            w->state_flags = (u16)(w->state_flags | 0x1);  // climbing
            s16 anim;  // sp+74
            if (g_cur_wrestler->flags_hi & flags_hi::CounterClockwise) {
                mem_w16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2), 4);
                anim = (g_cur_wrestler->flags_lo & 0x4000) ? 3358 : 3356;
            } else {
                mem_w16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2), 5);
                anim = (g_cur_wrestler->flags_lo & 0x4000) ? 3359 : 3357;
            }
            wrestler_set_anim(g_cur_wrestler, anim, 3);
            g_cur_wrestler->state_step = 3;
            return;
        }
        // flags_lo Special or the header's traits bit 0x4000 (the attribute record, RDRAM)
        if ((w->flags_lo & flags_lo::Special) || (mem_u32(w->attrs + 28) & 0x4000)) {
            g_cur_wrestler->state_flags = (u16)(g_cur_wrestler->state_flags | 0x1);  // climbing
            s16 move = dive_pick(g_cur_wrestler, g_cur_opponent);
            // s16 per slot at 0x800F19D0: the dive move picked when the climb started
            mem_w16(0x800F19D0u + (u32)((s32)g_cur_slot * 2), (u16)move);
            s16 picked = mem_s16(0x800F19D0u + (u32)((s32)g_cur_slot * 2));
            switch (picked) {  // (picked - 166) unsigned < 17
            case 166: mem_w16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2), (u16)(s16)mem_s8(g_cur_wrestler->attrs + 17)); break;
            case 167: mem_w16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2), (u16)(s16)mem_s8(g_cur_wrestler->attrs + 18)); break;
            case 168: mem_w16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2), (u16)(s16)mem_s8(g_cur_wrestler->attrs + 19)); break;
            case 169: mem_w16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2), (u16)(s16)mem_s8(g_cur_wrestler->attrs + 20)); break;
            case 170: mem_w16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2), (u16)(s16)mem_s8(g_cur_wrestler->attrs + 21)); break;
            case 171: mem_w16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2), (u16)(s16)mem_s8(g_cur_wrestler->attrs + 22)); break;
            case 181: case 182: mem_w16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2), 2); break;
            default: break;  // the kind stays as it was
            }
            // Debug shortcut: g_debug_flags bit 0 with Z held climbs with kind 0.
            if ((mem_u16(A_DEBUG_FLAGS) & debug_flags::Shortcuts) && (g_cur_buttons & btn::Z))
                mem_w16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2), 0);
            wrestler_set_anim(g_cur_wrestler,
                              (s16)(mem_s16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2)) + 3012), 2);
            Wrestler *o = g_cur_opponent;
            if (o->state == state::LyingDown)  // 0x28 down: the opponent gets the climb's escape bonus
                o->escape = (s16)(o->escape + g_cur_wrestler->anim_player[4]);  // lh +0x16 += lbu +0x35C
        } else {
            wrestler_set_anim(g_cur_wrestler, 3016, 2);  // the pose for those who cannot climb
        }
        pair_scripted_place(g_cur_wrestler, nullptr);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
    }
        [[fallthrough]];
    case 2:
        if (g_cur_pressed & btn::R)
            g_cur_wrestler->flags_lo |= 0x80000;  // climb down
        if (pair_slide_step(g_cur_wrestler, nullptr) == 0)
            return;
        w = g_cur_wrestler;
        if (w->state_flags & 0x1)
            w->state_step = (s16)(w->state_step + 1);
        else
            g_cur_wrestler->state_step = 6;
        return;
    case 3: {
        if (g_cur_pressed & btn::R)
            g_cur_wrestler->flags_lo |= 0x80000;  // climb down
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        u16 kind = mem_u16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2));
        switch (kind) {  // unsigned < 6
        case 0: case 1:
            // s32 per dir at 0x800E7050: the corner's outward angle
            g_cur_wrestler->facing = mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)g_cur_wrestler->dir);
            break;
        case 2: case 3: case 4: case 5:
            // s32 per dir at 0x800E7060: the corner's inward angle
            g_cur_wrestler->facing = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)g_cur_wrestler->dir);
            break;
        default:
            break;
        }
        wrestler_set_anim(g_cur_wrestler, 3020, 1);  // standing on the top
        g_cur_wrestler->count_timer = 0;
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 4: {
        g_cur_wrestler->flags_hi |= (flags_hi::Aerial | flags_hi::HeadLook | flags_hi::AtCornerPost);  // on the turnbuckle
        if (mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver) {  // the winner is decided
            g_cur_wrestler->flags_lo |= 0x80000;  // climb down
        } else {
            if (g_cur_pressed & btn::R)
                g_cur_wrestler->flags_lo |= 0x80000;  // climb down
            if (g_cur_far != 0 && (g_cur_buttons & (btn::A | btn::B | btn::CDown)) &&
                g_cur_wrestler->count_timer < 150) {
                // The move from the top (slot 149)
                wrestler_start_move(g_cur_wrestler, g_cur_slot, 149);
                s16 anim = anim_style(g_cur_wrestler, 0);
                wrestler_set_anim(g_cur_wrestler, anim, 1);
                g_cur_wrestler->state_step = 7;
                return;
            }
            if ((g_cur_pressed & btn::CUp) && (g_cur_buttons & (btn::A | btn::B | btn::CDown)) &&
                g_cur_wrestler->count_timer < 150 && !(g_cur_wrestler->flags_lo & flags_lo::Legal)) {
                if (tag_try_partner(g_cur_wrestler) != 0)
                    return;
                if (apron_enter_try(g_cur_wrestler) != 0)
                    return;
            }
            if ((g_cur_buttons & (btn::A | btn::B | btn::CDown)) && !(g_cur_wrestler->flags_lo & 0x80000)) {
                g_cur_wrestler->count_timer = (s16)(g_cur_wrestler->count_timer + 1);
                if (g_cur_wrestler->count_timer < 150)
                    return;
            }
        }
        // w may not act and the opponent is in the ring: climb down
        if (!wrestler_may_act(g_cur_wrestler) && (g_cur_opponent->flags_lo & flags_lo::InRing))
            g_cur_wrestler->flags_lo |= 0x80000;
        // the in-ring-only rule with the opponent on the floor: climb down
        if ((mem_u16(A_MATCH_RULES) & match_rules::InRingOnly) && (g_cur_opponent->flags_lo & flags_lo::OnFloor))
            g_cur_wrestler->flags_lo |= 0x80000;
        if (g_cur_wrestler->flags_lo & 0x80000) {
            // Climb down: the animation by the climb kind.
            u16 kind = mem_u16(A_CLIMB_KIND + (u32)((s32)g_cur_slot * 2));
            s16 anim;  // sp+74
            switch (kind) {  // unsigned < 6
            case 0: case 1: anim = 3018; break;
            case 2: case 3: anim = 3017; break;
            case 4: anim = 3361; break;
            case 5: anim = 3360; break;
            default:
                // ? any other kind passes the stack slot sp+74 unwritten in this call.
                WT_UNDECOMPILED("climb-down animation from an unwritten stack slot (kind not 0-5)");
            }
            wrestler_set_anim(g_cur_wrestler, anim, 1);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
            return;
        }
        // The dive: the move picked again; 168 picked after 169 at the climb stays 169.
        s16 climb_move = mem_s16(0x800F19D0u + (u32)((s32)g_cur_slot * 2));  // sp+76
        s16 move = dive_pick(g_cur_wrestler, g_cur_opponent);                 // sp+78
        if (move != climb_move && move == 168 && climb_move == 169)
            move = 169;
        wrestler_start_move(g_cur_wrestler, g_cur_slot, move);
        s16 dive_state;  // sp+72
        switch (move) {  // (move - 166) unsigned < 17
        case 166: case 167: dive_state = state::TurnbuckleDiveMoves256And257; break;  // 0x5D
        case 170: case 171: dive_state = state::TurnbuckleDiveMoves263And264; break;  // 0x5E
        case 168: case 169: dive_state = state::TurnbuckleDiveMoves261And262; break;  // 0x5F
        case 181: dive_state = state::TurnbuckleDiveMove279; break;                   // 0x60
        case 182: dive_state = state::TurnbuckleDiveMove280; break;                   // 0x61
        default:
            // ? any other move passes the stack slot sp+72 unwritten in this call.
            WT_UNDECOMPILED("dive state from an unwritten stack slot (move not in the table)");
        }
        wrestler_set_state_now(g_cur_wrestler, dive_state);
        return;
    }
    case 5:
        // Before AnimPlayer.busy_start (+0x0C, lbu +0x364): flags_hi Aerial.
        if (g_cur_wrestler->anim_frame < (s32)g_cur_wrestler->anim_player[ap::BusyStart])
            g_cur_wrestler->flags_hi |= flags_hi::Aerial;
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    case 6:
        // Could not climb: generic move 38 on itself.
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(g_cur_wrestler, 38);
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    case 7:
        g_cur_wrestler->flags_hi |= (flags_hi::Aerial | flags_hi::AtCornerPost);
        g_cur_wrestler->count_timer = (s16)(g_cur_wrestler->count_timer + 1);
        if (g_cur_pressed & btn::R)
            g_cur_wrestler->flags_lo |= 0x80000;  // climb down
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_opponent);
        wrestler_set_anim(g_cur_wrestler, 3020, 1);
        g_cur_wrestler->state_step = 4;
        return;
    default:
        return;
    }
}

// N64 0x800BEB8C: the body of state 0x58: a slide into place, then, with header traits 0x8000, move slot 175
// off the apron with its hit test and flight; without it animation 2999 and generic move 14 on itself.
// Revenge: state_64_rope_taunt_body (0x800DC798). The trait is the header's traits word (+0x1C) bit 0x8000,
// not attribute word +60 0x40000; the other pose is anim_pick(0, g_opp_dist); no frame-bit clear;
// the location bits are flags_lo 0x4 off, 0x10 on; the hit test is special_move_kind(w); steps 3-4 set flags_hi
// 0x200 and call wrestlers_knock_off_apron; a miss ends in dive_crash.
// - Step 0: animation 2998 with traits 0x8000, else anim_pick(w, 0, g_opp_dist); mode 2;
//   pair_scripted_place alone; step 1, falling through.
// - Step 1: at the end of the slide: with traits 0x8000 step 2; else animation 2999 (mode 2), step 5.
// - Step 2: at the end of the animation move slot 175, its animation 0 (mode 1), move_stat_count, step 3.
// - Step 3: from anim_player +8 flags_lo 0x4 off, 0x10 on; special_move_kind: step 4. Falls through.
// - Steps 3-4: flags_hi 0x200, wrestlers_knock_off_apron; from anim_player +9 flags_hi 0x200 off and
//   keep_in_bounds_self(4.0, 0, 0xFFFFE). At the end of the animation the last frame; still at step 3
//   (missed) dive_crash, else state 0x27.
// - Step 5: at the end of the animation generic move 14 (wrestler_set_generic_move), self-hit, last frame, 0x27.
void state_58_rope_taunt_body() {
    switch (g_cur_wrestler->state_step) {  // lhu, unsigned < 6
    case 0: {
        s16 anim;  // sp+46
        if (mem_u32(g_cur_wrestler->attrs + 28) & 0x8000)  // the header's traits (RDRAM)
            anim = 2998;
        else
            anim = anim_pick(g_cur_wrestler, 0, mem_f32(A_OPP_DISTANCE));
        wrestler_set_anim(g_cur_wrestler, anim, 2);
        pair_scripted_place(g_cur_wrestler, nullptr);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
    }
        [[fallthrough]];
    case 1:
        if (pair_slide_step(g_cur_wrestler, nullptr) == 0)
            return;
        if (mem_u32(g_cur_wrestler->attrs + 28) & 0x8000) {
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
            return;
        }
        wrestler_set_anim(g_cur_wrestler, 2999, 2);
        g_cur_wrestler->state_step = 5;
        return;
    case 2: {
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_start_move(g_cur_wrestler, g_cur_slot, 175);
        s16 anim = anim_style(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        move_stat_count(g_cur_wrestler, nullptr, 0);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 3:
        // From anim_player +8 (lbu +0x360): out of the ring to the floor.
        if (!(g_cur_wrestler->anim_frame < (s32)g_cur_wrestler->anim_player[ap::HitStart])) {
            g_cur_wrestler->flags_lo &= ~(u32)flags_lo::InRing;
            g_cur_wrestler->flags_lo |= flags_lo::OnFloor;
        }
        if (special_move_kind(g_cur_wrestler) != 0)
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 4:
        g_cur_wrestler->flags_hi |= flags_hi::Airborne;  // in flight
        wrestlers_knock_off_apron(g_cur_wrestler, (u64)flags_hi::Busy << 32, hit_flags::OffApron);
        // From anim_player +9 (lbu +0x361): flags_hi Airborne off, kept in bounds.
        if (!(g_cur_wrestler->anim_frame < (s32)g_cur_wrestler->anim_player[ap::HitEnd])) {
            g_cur_wrestler->flags_hi &= ~(u32)flags_hi::Airborne;
            keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        }
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        if (g_cur_wrestler->state_step == 3)  // missed
            dive_crash(g_cur_wrestler);
        else
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    case 5:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(g_cur_wrestler, 14);
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    default:
        return;
    }
}

// N64 0x800BEFE0: the body of state 0x59: a dive from the apron to the floor with move slot 176.
// Revenge: state_67_apron_dive_move271_body (0x800DCD64). No frame-bit clear; the location bits are flags_lo
// 0x8 off, 0x10 on; the hit test is special_move_kind(w); a miss ends in dive_crash (Revenge inlines the same
// steps); settle is 0x27 here.
// - Step 0: move slot 176, its animation (mode 3), move_stat_count, step 1.
// - Step 1: from anim_player +8 off the apron (flags_lo 0x8) onto the floor (0x10); special_move_kind: step 2.
// - Steps 1-2: flags_hi 0x200, cleared from anim_player +9 on with keep_in_bounds_self(4.0, 0, 0xFFFFE). At
//   the end of the animation the last frame; still in step 1 (missed) dive_crash, else state 0x27.
void state_59_apron_dive_move271_body() {
    switch (g_cur_wrestler->state_step) {  // lh, compared with 0, 1, 2
    case 0: {
        wrestler_start_move(g_cur_wrestler, g_cur_slot, 176);
        s16 anim = anim_style(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        move_stat_count(g_cur_wrestler, nullptr, 0);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
    }
        [[fallthrough]];
    case 1:
        // From anim_player +8 (lbu +0x360): off the apron onto the floor.
        if (!(g_cur_wrestler->anim_frame < (s32)g_cur_wrestler->anim_player[ap::HitStart])) {
            g_cur_wrestler->flags_lo &= ~(u32)flags_lo::OnApron;
            g_cur_wrestler->flags_lo |= flags_lo::OnFloor;
        }
        if (special_move_kind(g_cur_wrestler) != 0)
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 2:
        g_cur_wrestler->flags_hi |= flags_hi::Airborne;  // in flight
        // From anim_player +9 (lbu +0x361): flags_hi Airborne off, kept in bounds.
        if (!(g_cur_wrestler->anim_frame < (s32)g_cur_wrestler->anim_player[ap::HitEnd])) {
            g_cur_wrestler->flags_hi &= ~(u32)flags_hi::Airborne;
            keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        }
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        if (g_cur_wrestler->state_step == 1)  // missed
            dive_crash(g_cur_wrestler);
        else
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    default:
        return;
    }
}

// N64 0x800BF268: the body of state 0x5A: a dive from the apron with move slot 177, aimed at the opponent.
// Revenge: state_68_apron_dive_move272_body (0x800DCFBC). No frame-bit clear; the hit test is
// special_move_kind(w); the flight is aerial_step (Revenge's aerial_step); a miss ends in dive_crash; settle
// is 0x27 here.
// - Step 0: move slot 177, its animation (mode 3), move_stat_count, facing = dive_aim toward the opponent,
//   step 1; done.
// - Step 1: special_move_kind: step 2.
// - Steps 1-2: aerial_step. At the end of the animation the last frame; still in step 1 (missed)
//   dive_crash, else state 0x27.
void state_5A_apron_dive_move272_body() {
    switch (g_cur_wrestler->state_step) {  // lh, compared with 0, 1, 2
    case 0: {
        wrestler_start_move(g_cur_wrestler, g_cur_slot, 177);
        s16 anim = anim_style(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        move_stat_count(g_cur_wrestler, nullptr, 0);
        s32 facing = dive_aim(g_cur_wrestler, g_cur_opponent);
        g_cur_wrestler->facing = facing;
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 1:
        if (special_move_kind(g_cur_wrestler) != 0)
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 2:
        aerial_step(g_cur_wrestler, g_cur_opponent);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        if (g_cur_wrestler->state_step == 1)  // missed
            dive_crash(g_cur_wrestler);
        else
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    default:
        return;
    }
}

// N64 0x800BF43C: the body of state 0x5C: a corner run that ends in move slot 180, a dive at the opponent.
// Revenge: state_6A_running_flying_move_body (0x800DD188). corner_run_step takes only w; no frame-bit clear;
// the hit test is special_move_kind(w); the flight is aerial_step; a miss ends in dive_crash; settle is 0x27.
// - Step 0: corner_run_step each frame; once it returns non-zero: move slot 180, its animation (mode 1),
//   move_stat_count, dive_aim toward the opponent (result not used), step 1; done.
// - Step 1: special_move_kind: step 2.
// - Steps 1-2: aerial_step. At the end of the animation the last frame; still in step 1 (missed)
//   dive_crash, else state 0x27.
void state_5C_running_flying_move_body() {
    switch (g_cur_wrestler->state_step) {  // lh, compared with 0, 1, 2
    case 0:
        if (corner_run_step(g_cur_wrestler) != 0) {
            wrestler_start_move(g_cur_wrestler, g_cur_slot, 180);
            s16 anim = anim_style(g_cur_wrestler, 0);
            wrestler_set_anim(g_cur_wrestler, anim, 1);
            move_stat_count(g_cur_wrestler, nullptr, 0);
            dive_aim(g_cur_wrestler, g_cur_opponent);  // result not used (state 0x5A stores it in facing)
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        }
        return;
    case 1:
        if (special_move_kind(g_cur_wrestler) != 0)
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 2:
        aerial_step(g_cur_wrestler, g_cur_opponent);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        if (g_cur_wrestler->state_step == 1)  // missed
            dive_crash(g_cur_wrestler);
        else
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    default:
        return;
    }
}

// N64 0x800BF81C: body of state 0x57 (state_57_running_move_off_the_side): a running dive over the ropes onto
// the floor (move slot 172 / 173), or slot 174 instead.
// Revenge: state_63_running_move_off_the_side_body (0x800DD6B4). What differs:
// - The move is picked by the facing against the four side angles (0x800E7030, within 170 of one: not 172),
//   then g_input_far and the header trait 0x08000000 (174, else 173), not by flags86 / the input byte /
//   attrs +0x3C; no frame-bit clear.
// - The location switch is flags_lo 0x4 -> 0x10 with no switch back; the hit test is special_move_kind.
// - The knock-off call is wrestlers_knock_off_apron (flags_hi 0x4 skip, hit bits 0x100000).
// - A miss ends in dive_crash, a hit in 0x27 after anim_end_apply; step 4 has no stat counts.
// What it does:
// - Step 0: the first side (0-3) whose angle is within 170 of the facing; none: slot 172. Else with
//   g_input_far and the header trait 0x08000000: slot 174, its animation 0 (mode 1), step 4, done; else 173.
//   Slot 172 / 173: its animation 0 (mode 1), move_stat_count, the next step.
// - Step 1: at the animation's end, its animation 1 (mode 1), the next step.
// - Step 2: from hit_start on, flags_lo 0x4 (ring) -> 0x10 (floor); a hit by special_move_kind goes on to 3.
// - Steps 2 and 3: flags_hi 0x200 set, wrestlers_knock_off_apron; from hit_end on, flags_hi 0x200 cleared and, with
//   the anim location 2, keep_in_bounds_self (4.0, joints 0xFFFFE). At the animation's end,
//   anim_end_apply, then still in step 2 (a miss) dive_crash, else state 0x27.
// - Step 4: at the animation's end, the move's hit on the opponent, anim_end_apply, state 0x27.
void state_57_running_move_off_the_side_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {  // the original's jump table takes steps 0-4 (lhu, unsigned compare)
    case 0: {
        s16 side;
        s16 move;
        for (side = 0; side < 4; side++) {
            // 0x800E7030: s32 angle per side
            s32 gap = abs_i(angle_diff(w->facing, mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)side)));
            if (gap < 171)
                break;
        }
        if (side == 4) {
            move = 172;  // facing none of the sides
        } else if (g_cur_far != 0 && (mem_u32(w->attrs + 0x1C) & 0x08000000)) {  // header traits (+0x1C)
            wrestler_start_move(w, g_cur_slot, 174);
            wrestler_set_anim(w, anim_style(w, 0), 1);
            w->state_step = 4;
            return;
        } else {
            move = 173;
        }
        wrestler_start_move(w, g_cur_slot, move);
        wrestler_set_anim(w, anim_style(w, 0), 1);
        move_stat_count(w, nullptr, 0);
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
        // AnimPlayer.hit_start (+0x360, lbu).
        if (!(w->anim_frame < (s32)w->anim_player[ap::HitStart])) {
            // Out of the ring onto the floor; the original also ands flags_hi with -1.
            w->flags_lo &= ~(u32)flags_lo::InRing;
            w->flags_lo |= flags_lo::OnFloor;
        }
        if (special_move_kind(w))
            w->state_step++;
        [[fallthrough]];
    case 3:
        w->flags_hi |= flags_hi::Airborne;  // the original also ors 0 into flags_lo
        // Skip flags_hi Busy (a2 = 4, a3 = 0), hit bits OffApron.
        wrestlers_knock_off_apron(w, (u64)flags_hi::Busy << 32, hit_flags::OffApron);
        // AnimPlayer.hit_end (+0x361, lbu).
        if (!(w->anim_frame < (s32)w->anim_player[ap::HitEnd])) {
            w->flags_hi &= ~(u32)flags_hi::Airborne;  // the original also ands flags_lo with -1
            // anim_player[6] (+0x35E, lbu): the animation's location; 2 = floor
            if (w->anim_player[6] == 2)
                keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        }
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->state_step == 2)
            dive_crash(w);  // missed
        else
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        return;
    case 4:
        if (w->anim_frames_left > 0)
            return;
        apply_damage(w, w, g_cur_opponent);
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        return;
    default:
        return;
    }
}

// N64 0x800C0E10: whether the ropes of the side the d-pad `dpad` points at are within reach: on success
// dir = that side and it returns 1, else 0 (dir untouched).
// Revenge: knockdown_dir_from_zone (0x800C2634). The near-facing test is hit_flags bit 0x800 (Revenge 0x1000);
// the side angles are at 0x800E7030; it returns s32. No other difference found.
// - A diagonal (dpad_diagonal_quadrant not -1): 0x900 / 0x500 / 0x600 / 0xA00 give sides 0-3, moved on to
//   the next side when |angle_diff(the side's angle, facing)| is 513..1535. Otherwise the straight
//   0x800 / 0x100 / 0x400 / 0x200 give sides 0-3.
// - With hit_flags 0x800 the side must be within 226 of the facing; without it, at least 1821 from it.
s32 knockdown_dir_from_zone(Wrestler *w, u16 dpad) {
    // ? The side is a stack local the original never initialises: a d-pad value matching none of the listed
    // ones uses whatever the stack held. The decomp starts at 0.
    s16 side = 0;
    if (dpad_diagonal_quadrant(dpad) != -1) {
        if (dpad == (btn::DUp | btn::DRight))
            side = 0;
        if (dpad == (btn::DDown | btn::DRight))
            side = 1;
        if (dpad == (btn::DDown | btn::DLeft))
            side = 2;
        if (dpad == (btn::DUp | btn::DLeft))
            side = 3;
        // 0x800E7030: s32 angle per side
        s32 gap = abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)side), w->facing));
        if (gap >= 513 && gap < 1536)
            side = (s16)((side + 1) & 3);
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
    s32 gap = abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)side), w->facing));
    if (((w->hit_flags & hit_flags::FromBehind) && gap < 227) || (!(w->hit_flags & hit_flags::FromBehind) && !(gap < 1821))) {
        w->dir = side;
        return 1;
    }
    return 0;
}

// N64 0x800C1A68: body of state 0x55 (state_55_climb_onto): in through the ropes, from the floor onto the apron
// and on into the ring while C-up is held, or from the apron into the ring.
// Revenge: state_61_climb_onto_body (0x800C129C). Six steps, not four:
// - Step 0 always sets the ring bit first (flags_lo 0x10 -> 0x4), then tests the apron bit 0x8; from the apron
//   the animation is 3337 / 3338 / 3339 / 3343 by the header traits 0x400 / 0x800 / 0x1000 / 0x2000 (any of
//   0x3C00 and health_eff >= 128), else 3336, then step 5. From the floor: flags_lo 0x8, no weapon release,
//   anim_pick 1, pair_scripted_place.
// - Step 1: flags_hi 0x4, pair_slide_step, then 3027 (no weapon test).
// - Step 2 pushes apart and keeps in bounds (mask 0xC00 / 0x300 by dir bit 0) and goes on by C-up and
//   wrestler_may_act (anim_id + 2, step 3) or drops the ring bit (anim_id + 1, step 4).
// - Steps 3-5 push apart / keep in bounds, then state 0x27 at the animation's end.
// In order:
// - Step 0: flags_lo 0x10 cleared, 0x4 set. On the apron (flags_lo 0x8): the animation above (mode 2), step 5,
//   done. Otherwise flags_lo 0x8, anim_pick(1) (mode 0), pair_scripted_place, on into step 1.
// - Step 1: flags_hi 0x4; when pair_slide_step is done, 3027 (mode 2) and the next step.
// - Step 2: wrestler_push_apart / keep_in_bounds_self 6.0; at the animation's end, C-up held and wrestler_may_act:
//   anim_id + 2 and step 3; else flags_lo 0x4 cleared, anim_id + 1 and step 4 (mode 0).
// - Steps 3, 4, 5: wrestler_push_apart / keep_in_bounds_self 6.0; at the animation's end, anim_end_apply and
//   state 0x27.
void state_55_climb_onto_body() {
    Wrestler *w = g_cur_wrestler;
    u16 mask;  // the push / bounds mask: 0xC00 with dir bit 0, else 0x300
    switch (w->state_step) {  // the original's jump table takes steps 0-5 (lhu, unsigned compare)
    case 0: {
        // Into the ring: flags_lo OnFloor cleared, InRing set; the original also ands flags_hi with -1.
        w->flags_lo &= ~(u32)flags_lo::OnFloor;
        w->flags_lo |= flags_lo::InRing;
        if ((w->flags_hi & 0) || (w->flags_lo & flags_lo::OnApron)) {  // on the apron
            s16 anim;
            if ((mem_u32(w->attrs + 0x1C) & 0x3C00) && !(wrestler_health_eff(w) < 128)) {  // header traits (+0x1C)
                // ? anim is a stack local not set when none of the four bits below is set (cannot happen: one
                // of 0x3C00 is set); 0 here. The last bit set wins.
                anim = 0;
                if (mem_u32(w->attrs + 0x1C) & 0x400)
                    anim = 3337;
                if (mem_u32(w->attrs + 0x1C) & 0x800)
                    anim = 3338;
                if (mem_u32(w->attrs + 0x1C) & 0x1000)
                    anim = 3339;
                if (mem_u32(w->attrs + 0x1C) & 0x2000)
                    anim = 3343;
            } else {
                anim = 3336;
            }
            wrestler_set_anim(w, anim, 2);
            w->state_step = 5;
            return;
        }
        w->flags_lo |= flags_lo::OnApron;  // onto the apron
        wrestler_set_anim(w, anim_pick(w, 1, mem_f32(A_OPP_DISTANCE)), 0);
        pair_scripted_place(w, nullptr);
        w->state_step++;
    }
        [[fallthrough]];
    case 1:
        w->flags_hi |= flags_hi::Busy;  // the original also ors 0 into flags_lo
        // (The original also computes the 0xC00 / 0x300 mask into a stack local here and never reads it.)
        if (pair_slide_step(w, nullptr) != 0) {
            wrestler_set_anim(w, 3027, 2);
            w->state_step++;
        }
        return;
    case 2: {
        mask = (w->dir & 1) ? 3072 : 768;
        wrestler_push_apart(w, mask, -1, 2);
        keep_in_bounds_self(w, 6.0f, mask, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        s16 anim_step;
        if ((g_cur_buttons & btn::CUp) && wrestler_may_act(w)) {
            anim_step = 2;  // on into the ring
            w->state_step++;
        } else {
            // Stays on the apron: flags_lo InRing cleared; the original also ands flags_hi with -1.
            w->flags_lo &= ~(u32)flags_lo::InRing;
            anim_step = 1;
            w->state_step = 4;
        }
        wrestler_set_anim(w, (s16)(w->anim_id + anim_step), 0);
        return;
    }
    case 3:
    case 4:
    case 5:
        // Three identical copies in the original.
        mask = (w->dir & 1) ? 3072 : 768;
        wrestler_push_apart(w, mask, -1, 2);
        keep_in_bounds_self(w, 6.0f, mask, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        return;
    default:
        return;
    }
}

// N64 0x800C20E8: body of state 0x62 (walking to the ropes to climb through): flags_hi |= 0x4 each frame.
// Revenge: state_70_walk_to_climb_body (0x800C16BC). The dir is angle_dir8_back of the position angle (Revenge
// angle_dir8_back); weapon_drop; walk_step takes g_opp_dist; the end state is 0x55. No other difference found.
// - Step 0: dir = angle_dir8_back(vec_xz_angle(x, z)), weapon_drop, the next step.
// - Step 1: turns toward the angle at 0x800F072C (341 a frame, flags_lo 0x10000000 on arrival) and walks the
//   dir8's d-pad (0x800E7090); when walk_step reports done, dir = the ring zone of point_120 and state 0x55.
void state_62_walk_to_climb_body() {
    Wrestler *w = g_cur_wrestler;
    w->flags_hi |= flags_hi::Busy;  // the original also ors 0 into flags_lo
    switch (w->state_step) {
    case 0:
        w->dir = angle_dir8_back(vec_xz_angle(w->pos.x, w->pos.z));
        weapon_drop(w);
        w->state_step++;
        return;
    case 1: {
        // 0x800F072C: s32, the facing toward the opponent (Revenge's A_FACING_TO_OPPONENT). The u64 flags word
        // on the stack is 0 / 0x10000000.
        wrestler_turn_toward(w, mem_s32(A_FACING_TO_OPPONENT), 341, (u64)flags_lo::FaceOpponent);
        // 0x800E7090: u16 d-pad per dir8.
        u32 done = walk_step(w, g_cur_opponent, mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)w->dir), 0,
                             mem_f32(A_OPP_DISTANCE));
        if (!(u16)done)
            return;
        w->dir = ring_zone_of(&w->point_120);
        wrestler_set_state_now(w, state::ClimbOnto);  // 0x55 (state_55_climb_onto)
        return;
    }
    default:
        return;
    }
}

// N64 0x800C3C6C: the attacker's grapple-lock pose and place, by its own flags78: the facing to turn to
// (s32 per slot at 0x800F19F0), the frames to turn over (s16 per slot at 0x800F1A10), the animation (mode 2)
// and the turn per frame; count_timer cleared.
// Revenge: grapple_anim_attacker (0x800CD990). The flag bits and animations are 0x80 (2936, 73.5), 0x8 (2940,
// 53.5), 0x10 (2944, 72.1), 0x20 (2948, 76.0), 0x40 (2952), 0x10000 (2957, 80.0, 10 frames), 0x40000 (2934);
// with 0x20 (the defender on the apron) the slide is anchored on the defender's pos, not its point_120.
// - The facing starts as the angle from w's point_120 to o's, the offset as (0, distance, dz) from
//   vec_xz_dist_angle, 6 frames.
// - 0x80 the front hold; 0x8 the rear; 0x10 the corner (o's facing turned half round); 0x20 the defender on the
//   apron (the side angle at 0x800E7030 by o's ring_zone); 0x40 the attacker on the apron (own facing,
//   step_vec x / z cleared, no slide); 0x10000 the test of strength; 0x40000 mutual (animation only).
// - Without 0x40: slides to the offset from the anchor at the facing turned half round, then moves the
//   position by pos - point_120.
void grapple_anim_attacker(Wrestler *w, Wrestler *o) {
    s8 slot = w->slot;
    struct {
        Vec3 off;   // dx, distance, dz (sp+60): used as the offset (x cleared, z replaced by the flags)
        s32 angle;  // sp+72
    } rec;  // vec_xz_dist_angle's out record
    vec_xz_dist_angle(&w->point_120, &o->point_120, &rec);
    u32 facing_at = A_LOCKUP_ATT_FACING + 4u * (u32)(s32)slot;  // s32 per slot: the attacker's lock facing
    u32 frames_at = A_LOCKUP_ATT_TURN_FRAMES + 2u * (u32)(s32)slot;  // s16 per slot: the attacker's turn frames
    mem_w32(facing_at, (u32)rec.angle);
    rec.off.x = 0.0f;
    mem_w16(frames_at, 6);
    // ? anim is a stack local the original leaves unset when no flag below is set; 0 here.
    s16 anim = 0;
    if (w->flags78 & flags78::Lockup) {  // the front hold
        anim = 2936;
        rec.off.z = 73.5f;
    }
    if (w->flags78 & flags78::Rear) {  // the rear
        anim = 2940;
        rec.off.z = 53.5f;
    }
    if (w->flags78 & flags78::CornerSlumped) {  // in the corner: the opponent's facing turned half round
        anim = 2944;
        mem_w32(facing_at, (u32)angle_add(o->facing, 2048));
        rec.off.z = 72.1f;  // 0x800E8920
    }
    if (w->flags78 & flags78::DefenderOnApron) {  // the defender on the apron: the side's angle (0x800E7030) by its ring_zone
        anim = 2948;
        mem_w32(facing_at, mem_u32(A_SIDE_ANGLES + 4u * (u32)(s32)o->ring_zone));
        rec.off.z = 76.0f;
    }
    if (w->flags78 & flags78::AttackerOnApron) {  // the attacker on the apron: keeps its facing, no slide
        anim = 2952;
        mem_w32(facing_at, (u32)w->facing);
        w->step_vec.x = 0.0f;
        w->step_vec.z = 0.0f;
    }
    if (w->flags78 & flags78::LockupStruggle) {  // the test of strength
        anim = 2957;
        rec.off.z = 80.0f;
        mem_w16(frames_at, 10);
    }
    if (w->flags78 & flags78::Clash)  // mutual
        anim = 2934;
    if (!(w->flags78 & flags78::AttackerOnApron)) {
        Vec3 *anchor = (w->flags78 & flags78::DefenderOnApron) ? &o->pos : &o->point_120;
        Vec3 target;  // sp+44
        point_at_offset(anchor, &rec.off, angle_add(mem_s32(facing_at), 2048), &target);
        wrestler_slide_to(w, &target, mem_s16(frames_at));
        // The position moved by pos - point_120 (into the same stack record).
        vec_sub(&w->pos, &w->point_120, &rec.off);
        wrestler_translate(w, &rec.off);
    }
    s32 turn = angle_diff(mem_s32(facing_at), w->facing);
    w->turn_step = WT_DIV(turn, (s32)mem_s16(frames_at));  // the original traps on 0 (and on INT_MIN / -1)
    wrestler_set_anim(w, anim, 2);
    w->count_timer = 0;
}

// N64 0x800C5F84: body of state 0x3E (the attacker's side of the grapple lock), by state_step.
// Revenge: state_45_lockup_attacker_body (0x800CF3A0). Ten steps, not twelve:
// - Step 1 is grapple_lock_attacker (Revenge inlines the turn / slide).
// - Step 2's grapple_timer has no result 3 (no step 10/11).
// - Step 4 calls grapple_choose_move, and with no move needs flags78 0x10 and 0x2 and move 0x200000 for 2967.
// - Step 7 follows the pair unless flags78 0x70, plays 3276 with 0x20, and clears flags_lo 0x04000000 and
//   pair_slot only on the settle path (after wrestler_settle_pose).
// - Step 8 (the clash) turns the attacker into the defender (state 0x3F step 2, count_timer 0,
//   flags78 &= 0x40082, 2941).
// By step:
// - 0: clears flags_lo 0x003C0000, grapple_anim_attacker, on into 1.
// - 1: grapple_lock_attacker; done: the next step.
// - 2: grapple_timer with the slot's g_grapple_input address: 1 sets state_flags 0x2 and the next step;
//   2 sets 0x1 and step 7.
// - 3 / 4: grapple_choose_move with the slot's g_grapple_input: 2 back to 2 clearing state_flags 0x2; 3 sets
//   0x4 and plays the opponent's move animation 1; 0: with flags78 0x10 and 0x2 and move 0x200000, 2967 and
//   step 5; else step 6 with flags_lo 0x1000000 (rerun).
// - 5: on to 6 at the animation's last frame.
// - 6: the move animation 0 (mode 1 with flags78 0x18, else 3), state 0x42.
// - 7: follows the pair (unless flags78 0x70); at the animation's end anim_end_apply, then with
//   flags78 0x20 3276 and step 9, else wrestler_settle_pose, flags_lo 0x04000000 cleared, pair_slot -1.
// - 8: at the animation's end the move's stamp (0) and hit (on itself), flags_lo 0x003C0000 cleared,
//   state 0x3F, step 2, count_timer 0, flags78 &= 0x40082, 2941.
// - 9: at the animation's end, anim_end_apply and wrestler_settle_pose.
void state_3E_lockup_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {  // the original's jump table takes steps 0-9 (lhu, unsigned compare)
    case 0:
        // flags_lo ReversalState cleared (Revenge clears its 0x07800000 here); the original also ands flags_hi
        // with -1.
        w->flags_lo &= ~(u32)flags_lo::ReversalState;
        grapple_anim_attacker(w, g_cur_opponent);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (grapple_lock_attacker(w, g_cur_opponent) != 0)
            w->state_step++;
        return;
    case 2: {
        // 0x800F06D0 (g_grapple_input): u16 per slot, passed by address.
        s16 result = (s16)grapple_timer(w, g_cur_buttons, g_cur_pressed, g_cur_far,
                                          A_DPAD_WORD + 2u * (u32)(s32)g_cur_slot);
        if (result == 0)
            return;
        if (result == 1) {
            w->state_flags |= 0x2;
            w->state_step++;
        } else if (result == 2) {
            w->state_flags |= 0x1;
            w->state_step = 7;
        }
        return;
    }
    case 3:
        w->state_step++;
        [[fallthrough]];
    case 4: {
        s16 result = (s16)grapple_choose_move(w, g_cur_opponent, mem_u16(A_DPAD_WORD + 2u * (u32)(s32)g_cur_slot));
        if (result != 0) {
            if (result == 2) {
                w->state_flags &= 0xFFFD;
                w->state_step -= 2;
            }
            if (result == 3) {
                w->state_flags |= 0x4;
                wrestler_set_anim(w, anim_style(g_cur_opponent, 1), 1);
            }
            return;
        }
        u32 lock_flags = w->flags78;
        if ((lock_flags & flags78::CornerSlumped) && (lock_flags & flags78::Strong) &&
            (w->move & move_flags::CornerLeadIn)) {
            wrestler_set_anim(w, 2967, 1);
            w->state_step++;
        } else {
            w->state_step = 6;
            w->flags_lo |= flags_lo::RunAgain;  // rerun the new state now; the original also ors 0 into flags_hi
        }
        return;
    }
    case 5:
        if (w->anim_frames_left == 1)
            w->state_step++;
        return;
    case 6:
        if (w->flags78 & (flags78::Rear | flags78::CornerSlumped))
            wrestler_set_anim(w, anim_style(w, 0), 1);
        else
            wrestler_set_anim(w, anim_style(w, 0), 3);
        wrestler_set_state(w, state::MoveAttacker);  // 0x42
        return;
    case 7:
        if (!(w->flags78 & (flags78::CornerSlumped | flags78::AcrossRopes)))
            pair_follow(w, g_cur_opponent, nullptr, 1.0f, 0, 2);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->flags78 & flags78::DefenderOnApron) {
            wrestler_set_anim(w, 3276, 2);
            w->state_step = 9;
            return;
        }
        wrestler_settle_pose(w);
        w->flags_lo &= ~(u32)flags_lo::PairLeader;  // the original also ands flags_hi with -1
        w->pair_slot = -1;
        return;
    case 8:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(w, 0);
        apply_damage(w, g_cur_opponent, w);
        anim_end_apply(w);
        w->flags_lo &= ~(u32)flags_lo::ReversalState;  // the original also ands flags_hi with -1
        wrestler_set_state(w, state::LockupDefender);  // 0x3F
        w->state_step = 2;
        w->count_timer = 0;
        w->flags78 &= (flags78::Clash | flags78::Lockup | flags78::Strong);
        wrestler_set_anim(w, 2941, 1);
        return;
    case 9:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_settle_pose(w);
        return;
    default:
        return;
    }
}

// N64 0x800C6668: body of state 0x3F (grappled: the defender's side of the lock-up), by state_step; follows
// the attacker's (state 0x3E) state_flags.
// Revenge: state_46_lockup_defender_body (0x800CFA50).
// - Step 1's lock is the call grapple_lock_defender (Revenge inlines it).
// - Step 2 has no 0x8 -> step 9 branch (and there are no steps 9/10).
// - The move branch of step 4 does not copy the attacker's flags78; the corner case tests flags78 0x10 and 0x2
//   and move 0x200000 and plays 2968.
// - Step 8 differs: w takes the lead of the pair, goes to state 0x3E itself (no wrestler_pair_set_state_move)
//   with the attacker's flags78 & 0x82 | 8, the struggle frames 90 / 60 and animation 2940.
// By step:
// - 0: clears flags_lo 0x3C0000, grapple_defender_anim, count_timer 0, on to 1.
// - 1: the reversal input, count_timer + 1; on to 2 when grapple_lock_defender says the lock is done.
// - 2: the reversal input, count_timer + 1; attacker's state_flags 0x1: its animation + 1 and step 7; 0x2: on
//   to 3.
// - 3/4: back to 2 while the attacker is in state 0x3E without state_flags 0x2; 0x4: the move (w to 0x42, the
//   attacker to 0x43, the pair swapped: the reversal); the attacker's flags78 0x10 and 0x2 with move 0x200000:
//   2968, on to 5; else step 6 with flags_lo 0x1000000 (rerun the new state now).
// - 5: on to 6 at the animation's last frame.
// - 6: the attacker's move animation, state 0x43.
// - 7: follows the pair (unless the attacker's flags78 0x70); at the end state 0x27 now.
// - 8: at the end w leads the pair, clears flags_lo 0x3C0000, state 0x3E at step 2, the struggle frames, 2940.
void state_3F_lockup_defender_body() {
    switch (g_cur_wrestler->state_step) {  // (lhu: a negative step takes the default)
    case 0:
        // ? The original also ANDs flags_hi with 0xFFFFFFFF and stores it back.
        g_cur_wrestler->flags_lo &= ~(u32)flags_lo::ReversalState;
        grapple_defender_anim(g_cur_wrestler, g_cur_opponent);
        g_cur_wrestler->count_timer = 0;
        g_cur_wrestler->state_step++;
        // fall through
    case 1:
        grapple_defender_input(g_cur_wrestler, g_cur_opponent, g_cur_pressed);
        g_cur_wrestler->count_timer++;
        if (grapple_lock_defender(g_cur_wrestler, g_cur_opponent) != 0)
            g_cur_wrestler->state_step++;
        break;
    case 2:
        grapple_defender_input(g_cur_wrestler, g_cur_opponent, g_cur_pressed);
        g_cur_wrestler->count_timer++;
        if (g_cur_opponent->state_flags & 0x1) {  // the attacker's clash
            wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_opponent->anim_id + 1), 1);
            g_cur_wrestler->state_step = 7;
        }
        if (g_cur_opponent->state_flags & 0x2)
            g_cur_wrestler->state_step++;
        // (an empty if in the original: anim_frame < 10, anim_frame != the attacker's, the attacker's state
        // != 0x3E; it only reads)
        break;
    case 3:
        g_cur_wrestler->state_step++;
        // fall through
    case 4:
        if (g_cur_opponent->state == state::LockupAttacker && !(g_cur_opponent->state_flags & 0x2)) {  // 0x3E
            g_cur_wrestler->state_step -= 2;
            break;
        }
        if (g_cur_opponent->state_flags & 0x4) {
            s16 anim = anim_style(g_cur_wrestler, 0);
            wrestler_set_anim(g_cur_wrestler, anim, 1);
            wrestler_set_state(g_cur_wrestler, state::MoveAttacker);  // 0x42
            wrestler_set_state(g_cur_opponent, state::MoveDefender);  // 0x43
            // ? The original also ORs flags_hi with 0 and ANDs the opponent's with 0xFFFFFFFF.
            g_cur_wrestler->flags_lo |= flags_lo::PairLeader;             // the pair's leader
            g_cur_opponent->flags_lo &= ~(u32)flags_lo::PairLeader;
            g_cur_wrestler->pair_slot = g_cur_opp_slot;
            g_cur_opponent->pair_slot = -1;
            g_cur_opponent->pair_other = g_cur_slot;
            break;
        }
        if ((g_cur_opponent->flags78 & flags78::CornerSlumped) && (g_cur_opponent->flags78 & flags78::Strong) &&
            (g_cur_opponent->move & move_flags::CornerLeadIn)) {
            wrestler_set_anim(g_cur_wrestler, 2968, 1);
            g_cur_wrestler->state_step++;
        } else {
            g_cur_wrestler->state_step = 6;
            // ? The original also ORs flags_hi with 0.
            g_cur_wrestler->flags_lo |= flags_lo::RunAgain;  // rerun the new state now
        }
        break;
    case 5:
        if (g_cur_wrestler->anim_frames_left == 1)
            g_cur_wrestler->state_step++;
        break;
    case 6:
        if (g_cur_opponent->flags78 & (flags78::Rear | flags78::CornerSlumped)) {
            s16 anim = anim_style(g_cur_opponent, 1);
            wrestler_set_anim(g_cur_wrestler, anim, 1);
        } else {
            s16 anim = anim_style(g_cur_opponent, 1);
            wrestler_set_anim(g_cur_wrestler, anim, 3);
        }
        wrestler_set_state(g_cur_wrestler, state::MoveDefender);  // 0x43
        break;
    case 7:
        if (!(g_cur_opponent->flags78 & (flags78::CornerSlumped | flags78::AcrossRopes)))
            pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 1.0f, 0, 2);
        if (g_cur_wrestler->anim_frames_left <= 0) {
            anim_end_apply(g_cur_wrestler);
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        }
        break;
    case 8:
        if (g_cur_wrestler->anim_frames_left <= 0) {
            // ? The original also ORs flags_hi with 0 and ANDs the opponent's with 0xFFFFFFFF.
            g_cur_wrestler->flags_lo |= flags_lo::PairLeader;   // the pair's leader
            g_cur_opponent->flags_lo &= ~(u32)flags_lo::PairLeader;
            g_cur_wrestler->pair_slot = g_cur_opp_slot;
            g_cur_opponent->pair_slot = -1;
            g_cur_opponent->pair_other = g_cur_slot;
            anim_end_apply(g_cur_wrestler);
            // ? The original also ANDs flags_hi with 0xFFFFFFFF.
            g_cur_wrestler->flags_lo &= ~(u32)flags_lo::ReversalState;
            wrestler_set_state(g_cur_wrestler, state::LockupAttacker);  // 0x3E
            g_cur_wrestler->state_step = 2;
            g_cur_wrestler->flags78 = (g_cur_opponent->flags78 & (flags78::Lockup | flags78::Strong)) | flags78::Rear;
            if (g_cur_wrestler->flags78 & flags78::Strong)  // the strong lock-up
                g_cur_wrestler->count_timer = 90;
            else
                g_cur_wrestler->count_timer = 60;
            wrestler_set_anim(g_cur_wrestler, 2940, 1);
        }
        break;
    default:
        break;
    }
}

// N64 0x800C7A18: body of state 0x40 (test of strength, the attacker's side), by state_step. Every frame:
// flags_hi 0x4 and kept in bounds against the opponent (4.0).
// Revenge: state_47_lockup_struggle_attacker_body (0x800D0804).
// - Step 0 counts stats with move_stat_count(w, o, 58) (Revenge move_stat_count(w, 61)).
// - Step 1 is the call grapple_lock_attacker (Revenge inlines the turn and the struggle frames).
// - The traits bit is read as a 32-bit word at attrs+0x1C.
// - The winner's move is slot 82 started with move_use_count + wrestler_start_move (Revenge move_use_count +
//   wrestler_start_move, 132), and the winner's state is 0x4C; animations 2959 / 2961 / 2962.
// By step:
// - 0: grapple_anim_attacker, move_stat_count(58), on to 1.
// - 1: on to 2 when grapple_lock_attacker says the lock is done.
// - 2: at the end 2959, the mash count reset, 30 frames, on to 3.
// - 3: counts presses; past the 30 frames state_flags 0x1. At the animation's end: with 0x1 set
//   (state_flags 0x2), unless the lower-spirit one's header traits bit 0 is set, 0x4 (and 0x8 when w is it):
//   then 2962 (0x8) / 2961 and on to 4, else step 5; without 0x1 the animation restarts.
// - 4: counts presses; on to 5 at the end.
// - 5: w's count against the opponent's: lower, state_flags 0x10 and the opponent's move 82 (w plays its
//   receiving animation); else w's move 82, its animation and state 0x4C now.
void state_40_lockup_struggle_attacker_body() {
    // ? The original also ORs flags_lo with 0.
    g_cur_wrestler->flags_hi |= flags_hi::Busy;
    keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 4.0f, 0xFFFFE);
    switch (g_cur_wrestler->state_step) {  // (lhu: a negative step takes the default)
    case 0:
        grapple_anim_attacker(g_cur_wrestler, g_cur_opponent);
        move_stat_count(g_cur_wrestler, g_cur_opponent, 58);  // 58 = no category
        g_cur_wrestler->state_step++;
        // fall through
    case 1:
        if (grapple_lock_attacker(g_cur_wrestler, g_cur_opponent) != 0)
            g_cur_wrestler->state_step++;
        break;
    case 2:
        if (g_cur_wrestler->anim_frames_left <= 0) {
            wrestler_set_anim(g_cur_wrestler, 2959, 1);
            mash_count(g_cur_wrestler, 0, 0);
            g_cur_wrestler->count_timer = 30;
            g_cur_wrestler->state_step++;
        }
        break;
    case 3: {
        mash_count(g_cur_wrestler, g_cur_pressed, 2);
        g_cur_wrestler->count_timer--;
        if (g_cur_wrestler->count_timer < 0)
            g_cur_wrestler->state_flags |= 0x1;
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        if (!(g_cur_wrestler->state_flags & 0x1)) {
            wrestler_restart_anim(g_cur_wrestler, g_cur_wrestler->anim_id, 1);
            break;
        }
        g_cur_wrestler->state_flags |= 0x2;
        Wrestler *weaker;  // the one with less spirit (the opponent on a tie)
        if (g_cur_wrestler->spirit < g_cur_opponent->spirit)
            weaker = g_cur_wrestler;
        else
            weaker = g_cur_opponent;
        if (!(mem_u32(weaker->attrs + 0x1C) & 0x1)) {  // header traits bit 0 clear
            g_cur_wrestler->state_flags |= 0x4;
            if (weaker == g_cur_wrestler)
                g_cur_wrestler->state_flags |= 0x8;
        }
        if (g_cur_wrestler->state_flags & 0x4) {
            s16 anim;
            if (g_cur_wrestler->state_flags & 0x8)
                anim = 2962;
            else
                anim = 2961;
            wrestler_set_anim(g_cur_wrestler, anim, 1);
            g_cur_wrestler->state_step++;
        } else {
            g_cur_wrestler->state_step = 5;
        }
        break;
    }
    case 4:
        mash_count(g_cur_wrestler, g_cur_pressed, 2);
        if (g_cur_wrestler->anim_frames_left <= 0)
            g_cur_wrestler->state_step++;
        break;
    case 5: {
        s16 own_count = (s16)mash_count(g_cur_wrestler, 0, 3);
        if (own_count >= mash_count(g_cur_opponent, 0, 3)) {  // (the opponent's count compared as the full s32)
            move_use_count(g_cur_wrestler);
            wrestler_start_move(g_cur_wrestler, g_cur_slot, 82);
            s16 anim = anim_style(g_cur_wrestler, 0);
            wrestler_set_anim(g_cur_wrestler, anim, 1);
            wrestler_set_state_now(g_cur_wrestler, state::CarryMoveAttacker);  // 0x4C
        } else {
            g_cur_wrestler->state_flags |= 0x10;  // lost: the defender (state 0x41) takes the move
            move_use_count(g_cur_opponent);
            wrestler_start_move(g_cur_opponent, g_cur_opp_slot, 82);
            s16 anim = anim_style(g_cur_opponent, 1);
            wrestler_set_anim(g_cur_wrestler, anim, 1);
        }
        break;
    }
    default:
        break;
    }
}

// N64 0x800C7F8C: body of state 0x41 (test of strength, the defender's side), by state_step; follows the
// attacker's (state 0x40) state_flags. Every frame: flags_hi 0x4 and kept in bounds against the opponent (4.0).
// Revenge: state_48_lockup_struggle_defender_body (0x800D0C68). No stats call in step 0; step 1 is the call
// grapple_lock_defender (Revenge inlines the turn); animations 2960 / 2961 / 2962; states 0x4C / 0x4D.
// - 0: grapple_defender_anim, count_timer 0, on to 1.
// - 1: count_timer + 1; on to 2 when grapple_lock_defender says the lock is done.
// - 2: at the end 2960, the mash count reset, on to 3.
// - 3: counts presses; the attacker's state_flags 0x2: with 0x4, 2961 (0x8) / 2962 and on to 4, else step 5;
//   without 0x2 the animation restarts at its end.
// - 4: counts presses; on to 5 at the end.
// - 5: the attacker's state_flags 0x10 (w won): w's move animation, w to 0x4C and the attacker to 0x4D, the
//   pair swapped; else the attacker's move animation and state 0x4D now.
void state_41_lockup_struggle_defender_body() {
    // ? The original also ORs flags_lo with 0.
    g_cur_wrestler->flags_hi |= flags_hi::Busy;
    keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 4.0f, 0xFFFFE);
    switch (g_cur_wrestler->state_step) {  // (lhu: a negative step takes the default)
    case 0:
        grapple_defender_anim(g_cur_wrestler, g_cur_opponent);
        g_cur_wrestler->count_timer = 0;
        g_cur_wrestler->state_step++;
        // fall through
    case 1:
        g_cur_wrestler->count_timer++;
        if (grapple_lock_defender(g_cur_wrestler, g_cur_opponent) != 0)
            g_cur_wrestler->state_step++;
        break;
    case 2:
        if (g_cur_wrestler->anim_frames_left <= 0) {
            wrestler_set_anim(g_cur_wrestler, 2960, 1);
            mash_count(g_cur_wrestler, 0, 0);
            g_cur_wrestler->state_step++;
        }
        break;
    case 3:
        mash_count(g_cur_wrestler, g_cur_pressed, 2);
        if (g_cur_opponent->state_flags & 0x2) {
            if (g_cur_opponent->state_flags & 0x4) {
                s16 anim;
                if (g_cur_opponent->state_flags & 0x8)  // w is the weaker one
                    anim = 2961;
                else
                    anim = 2962;
                wrestler_set_anim(g_cur_wrestler, anim, 1);
                g_cur_wrestler->state_step++;
            } else {
                g_cur_wrestler->state_step = 5;
            }
            break;
        }
        if (g_cur_wrestler->anim_frames_left <= 0)
            wrestler_restart_anim(g_cur_wrestler, g_cur_wrestler->anim_id, 1);
        break;
    case 4:
        mash_count(g_cur_wrestler, g_cur_pressed, 2);
        if (g_cur_wrestler->anim_frames_left <= 0)
            g_cur_wrestler->state_step++;
        break;
    case 5:
        if (g_cur_opponent->state_flags & 0x10) {  // the attacker lost the push: w takes the move
            s16 anim = anim_style(g_cur_wrestler, 0);
            wrestler_set_anim(g_cur_wrestler, anim, 1);
            wrestler_set_state(g_cur_wrestler, state::CarryMoveAttacker);  // 0x4C
            wrestler_set_state(g_cur_opponent, state::CarryMoveDefender);  // 0x4D
            // ? The original also ORs flags_hi with 0 and ANDs the opponent's with 0xFFFFFFFF.
            g_cur_wrestler->flags_lo |= flags_lo::PairLeader;   // the pair's leader
            g_cur_opponent->flags_lo &= ~(u32)flags_lo::PairLeader;
            g_cur_wrestler->pair_slot = g_cur_opp_slot;
            g_cur_opponent->pair_slot = -1;
            g_cur_opponent->pair_other = g_cur_slot;
        } else {
            s16 anim = anim_style(g_cur_opponent, 1);
            wrestler_set_anim(g_cur_wrestler, anim, 1);
            wrestler_set_state_now(g_cur_wrestler, state::CarryMoveDefender);  // 0x4D
        }
        break;
    default:
        break;
    }
}

// N64 0x800C8BC4: the defender's side of a walking move (the attacker carries or walks the defender): sets
// flags_hi 0x4 every frame, takes the opponent's move animation and keeps the pair in bounds until the
// opponent's state_flags say the move hits, then plays the hit and the aftermath.
// Revenge: state_4E_move_follow_up_defender_body (0x800D1724).
// - No move_link_param save / restore.
// - The bounds call is (4.0, 0xFFFFE) and is unconditional in step 1; step 1 moves on at the animation's last
//   frame (Revenge restarts the animation at the end).
// - The reversal takes animation mode 6 and does not set the pair_other.
// - Step 2's restart is mode 1 and its corner test is nearest_corner(w, null, 1) under move 0x2000 / 0x80000,
//   with a scale 4.0 / 8.0 for the walls.
// - Step 3 follows always (joints 0xFFFFE) and ends with wrestler_settle_pose.
// In order:
// - Step 0: animation anim_style(opponent, 1) (mode 2), on to 1.
// - Step 1: keep_in_bounds_pair(4.0); opponent state_flags 0x8: the opponent's flags_lo loses 0x4000000, this
//   wrestler's gains it, the pair link moves to this wrestler, its own move animation (mode 6), state 0x42.
//   Otherwise on to 2 at the animation's last frame.
// - Step 2: restart the opponent's move animation (mode 1) at its end; opponent move 0x2000: with 0x80000, the
//   opponent's state_flags 0x1 when nearest_corner gives this wrestler's dir, then the bounds; otherwise the
//   walls keep_in_bounds_pair hits (4.0 with move 0x80000, else 8.0), against the opponent's dir mask (u16 per
//   dir at 0x800E7070) under 0x80000. Opponent state_flags 0x2: animation anim_style(opponent, 3)
//   (mode 3), step 3.
// - Step 3: pair_follow (4.0); apply_damage on the last frame; at the end anim_end_apply,
//   wrestler_settle_pose and move_aftermath_check(opponent, self, 2).
void state_47_move_follow_up_defender_body() {
    // ? The original also ORs flags_lo with 0.
    g_cur_wrestler->flags_hi |= flags_hi::Busy;
    switch (g_cur_wrestler->state_step) {
    case 0: {
        s16 anim = anim_style(g_cur_opponent, 1);
        wrestler_set_anim(g_cur_wrestler, anim, 2);
        g_cur_wrestler->state_step++;
    }
        // fall through
    case 1:
        keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 4.0f, 0xFFFFE);
        if (g_cur_opponent->state_flags & 0x8) {
            // The move passes to this wrestler: the flag and the pair link change hands.
            // ? The original also ANDs the opponent's flags_hi with 0xFFFFFFFF and ORs this one's with 0.
            g_cur_opponent->flags_lo &= ~(u32)flags_lo::PairLeader;  // the pair's leader
            g_cur_wrestler->flags_lo |= flags_lo::PairLeader;
            g_cur_opponent->pair_slot = -1;
            g_cur_wrestler->pair_slot = g_cur_opp_slot;
            s16 anim = anim_style(g_cur_wrestler, 0);
            wrestler_set_anim(g_cur_wrestler, anim, 6);
            wrestler_set_state(g_cur_wrestler, state::MoveAttacker);  // 0x42
            break;
        }
        if (g_cur_wrestler->anim_frames_left == 1)
            g_cur_wrestler->state_step++;
        break;
    case 2:
        if (g_cur_wrestler->anim_frames_left <= 0) {
            s16 anim = anim_style(g_cur_opponent, 1);
            wrestler_restart_anim(g_cur_wrestler, anim, 1);
        }
        if (g_cur_opponent->move & move_flags::WalkToCorner) {
            if (g_cur_opponent->move & move_flags::DefenderArrives) {
                s16 corner = nearest_corner(g_cur_wrestler, nullptr, 1);
                if (corner != -1 && corner == g_cur_wrestler->dir)
                    g_cur_opponent->state_flags |= 0x1;
            }
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 4.0f, 0xFFFFE);
        } else {
            f32 scale;
            if (g_cur_opponent->move & move_flags::DefenderArrives)
                scale = 4.0f;
            else
                scale = 8.0f;
            u16 walls_hit = (u16)keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, scale, 0xFFFFE);
            if (walls_hit != 0 && (g_cur_opponent->move & move_flags::DefenderArrives) &&
                (mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)g_cur_opponent->dir) & walls_hit))  // d-pad mask per dir (u16)
                g_cur_opponent->state_flags |= 0x1;
        }
        if (g_cur_opponent->state_flags & 0x2) {
            s16 anim = anim_style(g_cur_opponent, 3);
            wrestler_set_anim(g_cur_wrestler, anim, 3);
            g_cur_wrestler->state_step++;
        }
        break;
    case 3:
        pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left == 1)
            apply_damage(g_cur_opponent, g_cur_opponent, g_cur_wrestler);
        if (g_cur_wrestler->anim_frames_left <= 0) {
            anim_end_apply(g_cur_wrestler);
            wrestler_settle_pose(g_cur_wrestler);
            move_aftermath_check(g_cur_opponent, g_cur_wrestler, 2);
        }
        break;
    default:
        break;
    }
}

// N64 0x800CA318: fills out[0..3] with the slots a strike or grab of `kind` can reach (-1 for none): every other
// filled slot that is in the kind's state, or whose flags_hi has none of the kind's exclude bits, flags_lo none of
// its exclude bits, and the flags have one of its require bits. Kind 0 (grapples) skips the tag partner in a
// two-team match. Then the opponent, when listed, is swapped to out[0].
// Revenge: hit_candidates (0x800C357C). Kinds run 0..16 (Revenge 0..21, with other numbers per mask set); the
// masks are this game's; kind 0's partner skip only applies when g_match_type has 0x200 (two teams); there is no
// kind with require bits in flags_hi (Revenge's 20).
// - Kind 0 by flags78: 0x4 (catch runner): exclude hi 0x80C / lo 0x8 (apron), require lo 0x4000 (running);
//   0x2000 (apron reach): exclude 0x80C / 0x18 (apron, floor), require any lo; else exclude 0x80C /
//   (flags_lo 0x4 in ring ? 0x10 floor : 0), require any lo, or state 0x3F.
// - Kinds 5, 6, 7, 10 by anim_frame against the bytes +0x360 / +0x361: inside [+0x360, +0x361) as kind 1;
//   at +0x361 as kind 2; otherwise none (returns with out all -1).
void hit_candidates(Wrestler *w, s16 kind, s8 *out) {
    for (s8 i = 0; i < 4; i++)
        out[i] = -1;
    u32 need_hi;     // sp+0
    u32 need_lo;     // sp+4
    u32 excl_hi;     // sp+8
    u32 excl_lo;     // sp+12
    s16 want_state;  // sp+18
    switch (kind) {  // jump table 0x800E8A5C
    case 0:
        if (w->flags78 & flags78::Grab) {  // catch runner
            excl_hi = 0x80C;  // InHold | 0x8 (unnamed) | Busy
            excl_lo = flags_lo::OnApron;
            need_hi = 0;
            need_lo = flags_lo::Running;
            want_state = -1;
        } else if (w->flags78 & flags78::FromApron) {  // apron reach
            excl_hi = 0x80C;
            excl_lo = (flags_lo::OnApron | flags_lo::OnFloor);
            need_hi = 0;
            need_lo = 0xFFFFFFFFu;
            want_state = -1;
        } else {
            // The original also tests flags_hi & 0 (never set).
            if (w->flags_lo & flags_lo::InRing) {  // in the ring
                excl_hi = 0x80C;
                excl_lo = flags_lo::OnFloor;
                need_hi = 0;
                need_lo = 0xFFFFFFFFu;
                want_state = state::LockupDefender;  // 0x3F
            } else {
                excl_hi = 0x80C;
                excl_lo = 0;
                need_hi = 0;
                need_lo = 0xFFFFFFFFu;
                want_state = state::LockupDefender;  // 0x3F
            }
        }
        break;
    case 1:
    case 3:
    case 8:
    case 11:
        excl_hi = (flags_hi::Aerial | flags_hi::Busy);
        excl_lo = flags_lo::Down;  // lying
        need_hi = 0;
        need_lo = 0xFFFFFFFFu;
        want_state = -1;
        break;
    case 2:
    case 4:
    case 9:
    case 12:
        excl_hi = (flags_hi::Aerial | flags_hi::Busy);
        excl_lo = 0;
        need_hi = 0;
        need_lo = flags_lo::Down;  // lying
        want_state = -1;
        break;
    case 5:
    case 6:
    case 7:
    case 10:
        // +0x360 / +0x361: AnimPlayer.hit_start / hit_end (lbu), the strike's hit window.
        if (!(w->anim_frame < (s32)w->anim_player[ap::HitStart]) && w->anim_frame < (s32)w->anim_player[ap::HitEnd]) {
            excl_hi = (flags_hi::Aerial | flags_hi::Busy);
            excl_lo = flags_lo::Down;  // lying
            need_hi = 0;
            need_lo = 0xFFFFFFFFu;
            want_state = -1;
        } else if (w->anim_frame == (s32)w->anim_player[ap::HitEnd]) {
            excl_hi = (flags_hi::Aerial | flags_hi::Busy);
            excl_lo = 0;
            need_hi = 0;
            need_lo = flags_lo::Down;  // lying
            want_state = -1;
        } else {
            return;
        }
        break;
    case 13:
        excl_hi = (flags_hi::Aerial | flags_hi::Busy);
        excl_lo = 0;
        need_hi = 0;
        need_lo = 0xFFFFFFFFu;
        want_state = state::CarryDefender;  // 0x67
        break;
    case 14:
        excl_hi = (flags_hi::Aerial | flags_hi::Busy);
        excl_lo = (flags_lo::OnApron | flags_lo::OnFloor);
        need_hi = 0;
        need_lo = 0xFFFFFFFFu;
        want_state = -1;
        break;
    case 15:
        excl_hi = (flags_hi::Aerial | flags_hi::Busy);
        excl_lo = (flags_lo::InRing | flags_lo::OnFloor);
        need_hi = 0;
        need_lo = 0xFFFFFFFFu;
        want_state = -1;
        break;
    case 16:
        excl_hi = (flags_hi::Aerial | flags_hi::Busy);
        excl_lo = (flags_lo::InRing | flags_lo::OnApron);
        need_hi = 0;
        need_lo = 0xFFFFFFFFu;
        want_state = -1;
        break;
    default:
        // ? kind outside 0..16: the original goes on with the masks and the state (stack slots) unset.
        WT_UNDECOMPILED("hit_candidates: kind outside 0..16 leaves the masks unset");
    }
    s8 n = 0;  // sp+22
    for (s8 j = 0; j < 4; j++) {  // sp+23
        if (j == w->slot)
            continue;
        Wrestler *other = &g_wrestlers[j];
        if (other->roster_id == -1)  // no wrestler in this slot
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
        // Grapples skip the tag partner in a two-team match (g_match_type 0x200, lhu).
        if (kind == 0 && (mem_u16(A_MATCH_TYPE) & match_type::Tag) && j == w->partner)
            continue;
        out[n] = j;
        n++;
    }
    // The opponent to the front. At most three slots are listed (never w's own), so out[3] stops the scan.
    s8 i = 0;  // sp+23 again
    if (out[i] == -1)
        return;
    do {
        if (out[i] == w->opponent) {
            if (i != 0) {
                s8 first = out[0];  // sp+21
                out[0] = out[i];
                out[i] = first;
            }
            return;
        }
        i++;
    } while (out[i] != -1);
}

// N64 0x800CA83C: a runner's or diver's collision with the others: every other filled slot on the apron (flags_lo
// 0x8) with none of the `skip_flags` bits (high word against flags_hi, low word against flags_lo) and within 66 of
// w (x/z, the point at +0x5C) gets `hit_bits | 0x04000000` as its hit flags and is put into state 0x56 (knocked
// over the top rope).
// Revenge: wrestlers_knock_off_apron (0x800C38FC). The hit flags are written before the state is set (Revenge
// sets the state first), and the victim's pair_other is not set to w here.
void wrestlers_knock_off_apron(Wrestler *w, u64 skip_flags, u32 hit_bits) {
    u32 skip_hi = (u32)(skip_flags >> 32);  // a2 (sp+40)
    u32 skip_lo = (u32)skip_flags;          // a3 (sp+44)
    for (s16 i = 0; i < 4; i = (s16)(i + 1)) {  // sp+30
        if (i == w->slot)  // lh against lb
            continue;
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // no wrestler in this slot
            continue;
        // The original also tests flags_hi & 0 (never set).
        if (!(other->flags_lo & flags_lo::OnApron))  // on the apron
            continue;
        if (other->flags_hi & skip_hi)
            continue;
        if (other->flags_lo & skip_lo)
            continue;
        if (xz_within(&w->point_120, &other->point_120, 66.0f, nullptr)) {
            other->hit_flags = hit_bits | hit_flags::NoDamage;  // (Revenge's NoDamage is 0x80000000)
            wrestler_set_state_free(other, state::KnockedOverTopRope);  // 0x56
        }
    }
}

// N64 0x800CC6D8: body of state 7 (running attack): picks the move, plays it, tests the hit, keeps the runner
// in bounds and ends the state with the animation.
// Revenge: state_07_running_shoulder_block_body (0x800C4C60).
// - Only steps 0-2 (Revenge 0-4, with a step that takes the move from next_slot).
// - Step 0 sets the move and falls through instead of returning; the move goes to the record's own slot (+0x00).
// - The camera-flag test does not need both wrestlers legal.
// - Ends with wrestler_push_apart, strike_keep_in_bounds and state 0x27 at the end of the animation (Revenge's
//   slide / bounds / wrestler_to_recover).
// In order:
// - Step 0: move 128 when the opponent runs (flags_lo 0x4000) with flags86 0x20 and 0x8, or is in state 0x13;
//   else 125 with flags86 0x4, 126 without. Its animation (mode 1), move_stat_count. When no slot has flags_hi
//   0x40, flags_hi 0x40 for a runner sharing a place with the opponent (ring with ring / apron, or floor with
//   floor) within 200 and less than 114 off its facing. Step 1.
// - Step 1: ai_learn_strike_reach, strike_hit_test(1): a hit goes to step 2 and strike_land with 16 (move 128)
//   or 8.
// - Step 2 (and after 1): wrestler_push_apart, strike_keep_in_bounds; at the animation's end state 0x27 at once.
void state_07_running_shoulder_block_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        Wrestler *o = g_cur_opponent;
        s16 move;  // sp+68
        bool corner_move = false;
        // The original also tests flags_hi & 0 (never set).
        if (o->flags_lo & flags_lo::Running) {  // running
            u16 run_flags = o->flags86;  // lhu, read once
            if ((run_flags & flags86::Whipped) && (run_flags & flags86::ToCorner))
                corner_move = true;
        }
        if (corner_move || o->state == state::SlumpedInCorner)  // 0x13
            move = 128;
        else if (w->flags86 & flags86::AtOpponent)  // lhu
            move = 125;
        else
            move = 126;
        wrestler_start_move(w, w->slot, move);  // the slot from the record (lb +0x00), not g_cur_slot
        s16 anim = anim_style(w, 0);
        wrestler_set_anim(w, anim, 1);
        move_stat_count(w, nullptr, 0);
        s16 i;  // sp+66
        for (i = 0; i < 4; i = (s16)(i + 1)) {
            Wrestler *other = &g_wrestlers[i];
            if (other->roster_id == -1)  // no wrestler in this slot
                continue;
            if (other->flags_hi & flags_hi::RunStrikeCamera)  // the original also tests flags_lo & 0
                break;
        }
        if (i == 4) {
            bool same_place = false;
            // The original also tests flags_hi & 0 in each of these (never set).
            if ((w->flags_lo & flags_lo::InRing) && (o->flags_lo & (flags_lo::InRing | flags_lo::OnApron)))  // w in the ring, o in the ring or on the apron
                same_place = true;
            else if ((w->flags_lo & flags_lo::OnFloor) && (o->flags_lo & flags_lo::OnFloor))  // both on the floor
                same_place = true;
            if (same_place) {
                struct {
                    f32 dx;
                    f32 distance;
                    f32 dz;
                    s32 angle;  // sp+52: the angle from the runner to the opponent
                } toward;       // sp+40
                if (xz_within(&w->point_120, &o->point_120, 200.0f, &toward)) {
                    s32 angle_gap = abs_i(angle_diff(w->facing, toward.angle));  // sp+60
                    if (angle_gap < 114)
                        w->flags_hi |= flags_hi::RunStrikeCamera;  // the original also ORs 0 into flags_lo
                }
            }
        }
        w->state_step++;
    }
        [[fallthrough]];
    case 1: {
        ai_learn_strike_reach(w);
        s8 target = (s8)strike_hit_test(w, 1);  // sp+71
        if (target != -1) {
            w->state_step++;
            u32 hit_bits = (w->move_num == 128) ? (u32)hit_flags::RunningAtWhippedOrSlumped : (u32)hit_flags::ShoulderBlock;  // sp+56
            if ((u32)(s32)target >= 4) WT_UNDECOMPILED("strike target slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[target], hit_bits);
        }
    }
        [[fallthrough]];
    case 2:
        wrestler_push_apart(w, 0, -1, 1);
        strike_keep_in_bounds(w);
        if (w->anim_frames_left <= 0) {
            anim_end_apply(w);
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        }
        return;
    default:
        return;
    }
}

// N64 0x800CCB44: body of states 0x1A, 0x1B and 0x1C (apron strikes): the move by state, its animation, the hit
// test, and the end of the state with the animation.
// Revenge: state_1B_apron_strike_into_ring_body (0x800C5190).
// - No move_stat_count; animation mode 0 (Revenge 2); no frame-bit clear.
// - Ends with wrestler_push_apart, keep_in_bounds_self(2.0, 0, 14) and state 0x27 at the animation's end
//   (Revenge's slide / bounds / wrestler_to_recover).
// Move, hit kind and hit bits by state as below.
// - Step 0: move 130 (state 0x1A), 131 (0x1B), 133 / 132 (0x1C, with / without flags_hi 0x20); its animation
//   (mode 0); step 1.
// - Step 1: strike_hit_test with 14 / 16 / 15 (states 0x1A / 0x1B / 0x1C); a hit goes to step 2 and strike_land
//   with 32 / 64 / 128.
// - Step 2 (and after 1): wrestler_push_apart, keep_in_bounds_self(2.0, 0, 14); at the animation's end
//   state 0x27 at once.
void state_1A_apron_strike_into_ring_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s16 move;  // sp+52
        switch (w->state) {
        case state::ApronStrikeIntoRing:  // 0x1A
            move = 130;
            break;
        case state::ApronStrikeDownToFloor:  // 0x1B
            move = 131;
            break;
        case state::ApronStrikeAlongApron:  // 0x1C
            // The original also tests flags_lo & 0 (never set).
            move = (w->flags_hi & flags_hi::CounterClockwise) ? 133 : 132;
            break;
        default:
            // ? The original passes the stack slot sp+52 unset for any other state.
            WT_UNDECOMPILED("state_1A_apron_strike_into_ring_body: move for a state other than 0x1A-0x1C (sp+52 not set)");
        }
        wrestler_start_move(w, g_cur_slot, move);
        s16 anim = anim_style(w, 0);
        wrestler_set_anim(w, anim, 0);
        w->state_step++;
    }
        [[fallthrough]];
    case 1: {
        s16 kind;  // sp+50
        switch (w->state) {
        case state::ApronStrikeIntoRing:
            kind = 14;
            break;
        case state::ApronStrikeDownToFloor:
            kind = 16;
            break;
        case state::ApronStrikeAlongApron:
            kind = 15;
            break;
        default:
            // ? The original passes the stack slot sp+50 unset for any other state.
            WT_UNDECOMPILED("state_1A_apron_strike_into_ring_body: hit kind for a state other than 0x1A-0x1C (sp+50 not set)");
        }
        s8 target = (s8)strike_hit_test(w, kind);  // sp+55
        if (target != -1) {
            w->state_step++;
            u32 hit_bits;  // sp+44
            switch (w->state) {
            case state::ApronStrikeIntoRing:
                hit_bits = hit_flags::ApronIntoRing;
                break;
            case state::ApronStrikeDownToFloor:
                hit_bits = hit_flags::ApronToFloor;
                break;
            case state::ApronStrikeAlongApron:
                hit_bits = hit_flags::ApronAlong;
                break;
            default:
                // ? The original passes the stack slot sp+44 unset for any other state.
                WT_UNDECOMPILED("state_1A_apron_strike_into_ring_body: hit bits for a state other than 0x1A-0x1C (sp+44 not set)");
            }
            if ((u32)(s32)target >= 4) WT_UNDECOMPILED("strike target slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[target], hit_bits);
        }
    }
        [[fallthrough]];
    case 2:
        wrestler_push_apart(w, 0, -1, 1);
        keep_in_bounds_self(w, 2.0f, 0, 14);
        if (w->anim_frames_left <= 0) {
            anim_end_apply(w);
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        }
        return;
    default:
        return;
    }
}

// N64 0x800CD3D4: body of state 0x1E (strong strike): the move, its animation, the hit test, and the end of the
// state with the animation.
// Revenge: state_1F_strong_strike_body (0x800C5A28). What differs:
// - Moves 5 / 123 (+1 with a d-pad direction in g_grapple_input) instead of 5/6 and 157/159.
// - The steps are a jump table on the step read with lhu; no frame-bit clear.
// - Ends with wrestler_push_apart, strike_keep_in_bounds and state 0x27 when one animation frame is left
//   (== 1, not <= 0) instead of Revenge's slide / bounds / wrestler_to_recover.
// - Step 0: move 5 with flags_hi 0x200000, else 123; +1 when g_grapple_input[slot] has a d-pad bit (0xF00).
//   Then step 2 and flags_lo 0x1000000 (rerun the new state now); returns.
// - Step 1: the move from move_params byte 0x17 (next_slot, +0x38F); on to step 2.
// - Step 2: the animation (mode 3), move_stat_count, step 3.
// - Step 3: ai_learn_strike_reach, strike_hit_test(1): a hit goes to step 4 and strike_land with 2.
// - Step 4 (and after 3): wrestler_push_apart, strike_keep_in_bounds; with one animation frame left, state 0x27
//   at once.
void state_1E_strong_strike_body() {
    Wrestler *w = g_cur_wrestler;
    switch ((u16)w->state_step) {  // lhu, jump table 0x800E8C18 for 0..4
    case 0: {
        s16 move;  // sp+36
        // The original also tests flags_lo & 0 (never set).
        if (w->flags_hi & flags_hi::StrikeFromA)
            move = 5;
        else
            move = 123;
        // g_grapple_input: u16 per slot (lhu), the slot read with lb.
        if (mem_u16(A_DPAD_WORD + 2 * (s32)g_cur_slot) & btn::DPad)  // a d-pad direction
            move = (s16)(move + 1);
        wrestler_start_move(w, g_cur_slot, move);
        w->state_step = 2;
        w->flags_lo |= flags_lo::RunAgain;  // rerun the new state now (the original also writes flags_hi back unchanged)
        return;
    }
    case 1:
        wrestler_start_move(w, g_cur_slot, (s16)w->move_params[0x17]);  // +0x38F next_slot, lbu
        w->state_step++;
        [[fallthrough]];
    case 2: {
        s16 anim = anim_style(w, 0);
        wrestler_set_anim(w, anim, 3);
        move_stat_count(w, nullptr, 0);
        w->state_step++;
    }
        [[fallthrough]];
    case 3: {
        ai_learn_strike_reach(w);
        s8 target = (s8)strike_hit_test(w, 1);  // sp+39
        if (target != -1) {
            w->state_step++;
            if ((u32)(s32)target >= 4) WT_UNDECOMPILED("strike target slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[target], hit_flags::Strong);
        }
    }
        [[fallthrough]];
    case 4:
        wrestler_push_apart(w, 0, -1, 1);
        strike_keep_in_bounds(w);
        if (w->anim_frames_left == 1) {
            anim_end_apply(w);
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        }
        return;
    default:
        return;
    }
}

// N64 0x800CD688: body of state 0x1F (strike at a runner): the move, its animation, the hit test, and the end of
// the state with the animation.
// Revenge: state_20_strike_at_runner_body (0x800C5D48). Moves 4 / 122 (Revenge 4 / 172);
// ai_learn_strike_reach runs once, in step 0 (Revenge each frame of step 1); no frame-bit clear; ends with
// wrestler_push_apart, strike_keep_in_bounds and state 0x27 at the animation's end (Revenge's slide / bounds /
// wrestler_to_recover).
// - Step 0: move 4 with flags_hi 0x200000, else 122, for the record's own slot (+0x00); the animation (mode 3),
//   move_stat_count, ai_learn_strike_reach, step 1.
// - Step 1: strike_hit_test(1): a hit goes to step 2 and strike_land with 4.
// - Step 2 (and after 1): wrestler_push_apart, strike_keep_in_bounds; at the animation's end state 0x27 at once.
void state_1F_strike_at_runner_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        // The original also tests flags_lo & 0 (never set).
        s16 move = (w->flags_hi & flags_hi::StrikeFromA) ? 4 : 122;  // sp+44
        wrestler_start_move(w, w->slot, move);  // the slot from the record (lb +0x00), not g_cur_slot
        s16 anim = anim_style(w, 0);
        wrestler_set_anim(w, anim, 3);
        move_stat_count(w, nullptr, 0);
        ai_learn_strike_reach(w);
        w->state_step++;
    }
        [[fallthrough]];
    case 1: {
        s8 target = (s8)strike_hit_test(w, 1);  // sp+47
        if (target != -1) {
            w->state_step++;
            if ((u32)(s32)target >= 4) WT_UNDECOMPILED("strike target slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[target], hit_flags::AtRunner);
        }
    }
        [[fallthrough]];
    case 2:
        wrestler_push_apart(w, 0, -1, 1);
        strike_keep_in_bounds(w);
        if (w->anim_frames_left <= 0) {
            anim_end_apply(w);
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        }
        return;
    default:
        return;
    }
}

// N64 0x800CDBB0: body of state 0x20 (get-up attack): move 157, its animation, the hit test, and the end of the
// state with the animation.
// Revenge: state_21_get_up_attack_body (0x800C61D8). Move 157 (Revenge 180); no frame-bit clear; ends with
// wrestler_push_apart, strike_keep_in_bounds and state 0x27 at the animation's end (Revenge's slide / bounds /
// wrestler_to_recover).
// - Step 0: move 157, the animation (mode 3), move_stat_count, step 1.
// - Step 1: strike_hit_test(1) (no ai_learn_strike_reach): a hit goes to step 2 and strike_land with 256.
// - Step 2 (and after 1): wrestler_push_apart, strike_keep_in_bounds; at the animation's end state 0x27 at once.
void state_20_get_up_attack_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        wrestler_start_move(w, g_cur_slot, 157);
        s16 anim = anim_style(w, 0);
        wrestler_set_anim(w, anim, 3);
        move_stat_count(w, nullptr, 0);
        w->state_step++;
    }
        [[fallthrough]];
    case 1: {
        s8 target = (s8)strike_hit_test(w, 1);  // sp+47
        if (target != -1) {
            w->state_step++;
            if ((u32)(s32)target >= 4) WT_UNDECOMPILED("strike target slot out of range");  // the original does not check
            strike_land(w, &g_wrestlers[target], hit_flags::GetupAttack);
        }
    }
        [[fallthrough]];
    case 2:
        wrestler_push_apart(w, 0, -1, 1);
        strike_keep_in_bounds(w);
        if (w->anim_frames_left <= 0) {
            anim_end_apply(w);
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        }
        return;
    default:
        return;
    }
}

// N64 0x800CDD70: body of state 0x23 (ground attack, also run for state 0x4F): the strike at a downed opponent,
// and the AI's reach learning for the two ground-strike moves.
// Revenge: state_24_weapon_ground_attack_body (0x800C6418). What differs:
// - Animations 3259 / 3251 and moves 154-156 (Revenge 4113 / 4105, 175-177); in state 0x23 no move_stat_count.
// - On a hit the move ends (move_use_count, outside state 0x23; Revenge counts its use), and a target in a pin
//   or hold (states 0x31-0x38 but 0x33 / 0x34) has state_flags 0x10 set (on itself, or on its opponent for the
//   defender's states) instead of going to state 0x50.
// - No frame-bit clear; step 2 is strike_keep_in_bounds and state 0x27 at the animation's end (no contact
//   slide, no wrestler_to_recover).
// - Step 0, in state 0x23: animation 3259 (flags_hi 0x4000) or 3251 (mode 3), texture stamp 25 / 22, next step.
// - Step 0, other states: sets moves 154 and 155 in turn with their animations so ai_learn_strike_reach sees
//   both, then the move proper (156 in state 0x4F, else 155 with the opponent's flags_lo 0x8000 face down, else
//   154), its animation and move_stat_count, next step. Returns.
// - Step 1: strike_hit_test (kind 4 in state 0x23, else 2); a hit ends the move (not in 0x23), handles the
//   target by its state (above, else pair_other / opponent to this slot and state 0x50 at once), clears
//   hits_taken and goes to step 2 in the same frame.
// - Step 2 (and after 1): strike_keep_in_bounds; at the animation's end state 0x27 at once.
void state_23_weapon_ground_attack_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        if (w->state == state::WeaponGroundAttack) {  // 0x23 ground_attack
            s16 anim;   // sp+42
            s16 stamp;  // sp+44
            // flags_hi OneHandedWeapon; the original also tests flags_lo & 0 (never set).
            if (w->flags_hi & flags_hi::OneHandedWeapon) {
                anim = 3259;
                stamp = 25;
            } else {
                anim = 3251;
                stamp = 22;
            }
            wrestler_set_anim(w, anim, 3);
            wrestler_set_generic_move(w, stamp);
        } else {
            // Moves 154 and 155 are set once each so the AI learns both reaches.
            wrestler_start_move(w, g_cur_slot, 154);
            s16 anim = anim_style(w, 0);
            wrestler_set_anim(w, anim, 3);
            ai_learn_strike_reach(w);
            wrestler_start_move(w, g_cur_slot, 155);
            anim = anim_style(w, 0);
            wrestler_set_anim(w, anim, 3);
            ai_learn_strike_reach(w);
            s16 move;  // sp+44
            if (w->state == state::RunningGroundAttack) {  // 0x4F
                move = 156;
            } else {
                // The original also tests the opponent's flags_hi & 0 (never set).
                if (g_cur_opponent->flags_lo & flags_lo::FaceDown)
                    move = 155;
                else
                    move = 154;
            }
            wrestler_start_move(w, g_cur_slot, move);
            anim = anim_style(w, 0);
            wrestler_set_anim(w, anim, 3);
            move_stat_count(w, nullptr, 0);
        }
        w->state_step++;
        return;
    }
    case 1: {
        s16 kind = (w->state == state::WeaponGroundAttack) ? 4 : 2;  // sp+40
        s8 target = (s8)strike_hit_test(w, kind);  // sp+47
        if (target != -1) {
            if (w->state != state::WeaponGroundAttack)
                move_use_count(w);
            if ((u32)(s32)target >= 4) WT_UNDECOMPILED("strike target slot out of range");  // the original does not check
            Wrestler *struck = &g_wrestlers[target];
            switch (struck->state) {  // state - 0x31, jump table 0x800E8C48
            case state::PinAttacker:          // 0x31
            case state::GroundHoldAttacker:   // 0x35
            case state::PinFromMoveAttacker:  // 0x37
                struck->state_flags |= state_flags::BrokenUp;  // as strike_land sets on a pin / hold it breaks up
                break;
            case state::PinDefender:          // 0x32
            case state::GroundHoldDefender:   // 0x36
            case state::PinFromMoveDefender:  // 0x38
                // The defender's opponent (the pinning / holding wrestler), lb +0x343.
                if ((u32)(s32)struck->opponent >= 4) WT_UNDECOMPILED("opponent slot out of range");  // the original does not check
                g_wrestlers[struck->opponent].state_flags |= state_flags::BrokenUp;
                break;
            default:  // also 0x33 / 0x34
                struck->pair_other = g_cur_slot;
                struck->opponent = g_cur_slot;
                wrestler_set_state_now(struck, state::HitWhileDown);  // 0x50
                break;
            }
            w->hits_taken = 0;  // +0x39
            w->state_step++;
        }
    }
        [[fallthrough]];
    case 2:
        strike_keep_in_bounds(w);
        if (w->anim_frames_left <= 0) {
            anim_end_apply(w);
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        }
        return;
    default:
        return;
    }
}

// N64 0x800CE280: body of the weapon swing (states 0x21 / 0x22): a swing whose hit goes through strike_land
// with hit bits 0x200, then the settle (0x27) at the end of the animation.
// Revenge: state_22_weapon_swing_light_body (0x800C6868). What differs:
// - The animations are 3255 (flags_hi 0x4000) or 3247, plus 1 in 0x22 (Revenge 4109 / 4101).
// - The stamps by animation are 3247 -> 20, 3248 -> 21, 3255 -> 23, 3256 -> 24 through
//   wrestler_set_generic_move; no move_stat_count.
// - Step 2 is wrestler_push_apart (w, 0, -1, 1), strike_keep_in_bounds and, at the end of the animation,
//   anim_end_apply and state 0x27 (Revenge: wrestler_slide 2.0, the bounds by state inline,
//   wrestler_to_recover).
// - Step 0: the animation (mode 3), its texture stamp, next step.
// - Step 1: on a hit (strike_hit_test kind 3) next step, then strike_land(w, target, 0x200); step 2 runs in
//   the same frame either way.
// - Step 2: pushes apart, stays in bounds; at the end the frame and state 0x27.
void state_21_weapon_swing_light_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s16 anim;
        // The flag pair is tested as one 64-bit mask; its flags_lo half is 0.
        if (w->flags_hi & flags_hi::OneHandedWeapon)
            anim = 3255;
        else
            anim = 3247;
        if (g_cur_wrestler->state == state::WeaponSwingHard)  // 0x22
            anim = (s16)(anim + 1);
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        // The stack slot is left uninitialised when anim_id is none of the four, but wrestler_set_anim stores
        // its a1 at +0x08 before any branch (0x800A0E84), so anim_id is one of them; the default is unreachable.
        s16 stamp = 0;
        switch (g_cur_wrestler->anim_id) {
        case 3247: stamp = 20; break;
        case 3248: stamp = 21; break;
        case 3255: stamp = 23; break;
        case 3256: stamp = 24; break;
        default: break;
        }
        wrestler_set_generic_move(g_cur_wrestler, stamp);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 1: {
        s8 target = (s8)strike_hit_test(g_cur_wrestler, 3);
        if (target != -1) {
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
            if ((u32)target >= 4) WT_UNDECOMPILED("strike_hit_test slot out of range");  // the original does not check
            strike_land(g_cur_wrestler, &g_wrestlers[target], 0x200);  // hit bits 0x200: weapon swing
        }
    }
        [[fallthrough]];
    case 2:
        wrestler_push_apart(g_cur_wrestler, 0, -1, 1);  // return value not used
        strike_keep_in_bounds(g_cur_wrestler);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    default:
        return;
    }
}

// N64 0x800CEEB8: the cover from standing (state 0x2F): walks to one of four spots round the downed opponent
// and covers it; ends in the pin (state 0x31).
// Revenge: state_36_cover_from_standing_body (0x800C9B5C). What differs:
// - The side comes from cover_side_pick (with the angle at 0x800F072C) instead of being worked out inline.
// - The animations are 3056 (flags_hi 0x1000000) / 3181, 3095 + 2 dir face down, 3111 + 10 dir, and
//   3151 / 3161 for sides 1 / 3 when the attribute record's traits (+0x1C) have 0x200000 / 0x400000
//   (Revenge 3898 / 4025, 3939, 3955, 3995 / 4005 from +0x3C 0x04000000 / 0x08000000).
// - Face down is flags_lo 0x8000.
// - The per-slot globals are 0x800F1BA0 (facing to turn to) and 0x800F0730 (walk plan).
// - ground_approach_step's result is kept as s16, not s8.
// - Step 0: 3056 or 3181 (mode 3), step 1.
// - Step 1: dir = cover_side_pick; the spot (x, z) and the turn by side: 0 (0, -130) 0; 1 (-100, -25) 1024;
//   2 (0, 150) 2048; 3 (100, -25) -1024; the facing to turn to is angle_add(turn, opponent facing); face down
//   negates the spot and adds half a turn. The walk plan to the spot; step 2 in the same frame.
// - Step 2: bounds, walks and turns (113 a frame); both done and the animation over: face down 3095 + 2 dir
//   (mode 0), the opponent's state_flags 0x01, step 3; else step 4 with the rerun bit.
// - Step 3: at the end the rerun bit, step 4.
// - Step 4: the opponent's state_flags 0x02; the cover animation (mode 0), step 5.
// - Step 5: bounds; at the end the opponent's state_flags 0x04 and state 0x31.
void state_2F_cover_from_standing_body() {
    Wrestler *w = g_cur_wrestler;
    switch ((u16)w->state_step) {
    case 0: {
        s16 anim;
        // The flag pair is tested as one 64-bit mask; its flags_lo half is 0.
        if (w->flags_hi & flags_hi::FromCrouch)
            anim = 3056;
        else
            anim = 3181;
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 1: {
        // 0x800F072C: an s32 angle (symbol "b"; Revenge's A_FACING_TO_OPPONENT).
        g_cur_wrestler->dir = cover_side_pick(g_cur_opponent, mem_s32(A_FACING_TO_OPPONENT));
        // ? offset.y (sp+68) is never written (stack contents); point_at_offset reads x and z only.
        Vec3 offset = {0.0f, 0.0f, 0.0f};
        s32 turn = 0;
        switch (g_cur_wrestler->dir) {
        case 0:
            offset.x = 0.0f;
            offset.z = -130.0f;
            turn = 0;
            break;
        case 1:
            offset.x = -100.0f;
            offset.z = -25.0f;
            turn = 1024;
            break;
        case 2:
            offset.x = 0.0f;
            offset.z = 150.0f;
            turn = 2048;
            break;
        case 3:
            offset.x = 100.0f;
            offset.z = -25.0f;
            turn = -1024;
            break;
        default:
            // ? unreachable (cover_side_pick returns 0-3); the original leaves the offset and turn uninitialised.
            break;
        }
        // 0x800F1BA0: s32 per slot, the facing to turn to (Revenge's 0x800EB560).
        mem_w32(0x800F1BA0u + 4u * (u32)(s32)g_cur_slot, (u32)angle_add(turn, g_cur_opponent->facing));
        // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
        if (g_cur_opponent->flags_lo & flags_lo::FaceDown) {  // lying face down
            offset.x = -offset.x;
            offset.z = -offset.z;
            mem_w32(0x800F1BA0u + 4u * (u32)(s32)g_cur_slot,
                    (u32)angle_add(mem_s32(0x800F1BA0u + 4u * (u32)(s32)g_cur_slot), 2048));
        }
        // ? target.y (sp+52) is not written here (point_at_offset writes x and z only).
        Vec3 target = {0.0f, 0.0f, 0.0f};
        point_at_offset(&g_cur_opponent->pos, &offset, g_cur_opponent->facing, &target);
        // The walk plan: 48 bytes per slot at 0x800F0730 (Revenge's 0x800FACF8).
        ground_approach_plan(g_cur_opponent, g_cur_wrestler, &target, A_APPROACH_PTS + 48u * (u32)(s32)g_cur_slot);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
    }
        [[fallthrough]];
    case 2: {
        keep_in_bounds_pair_c(g_cur_wrestler, g_cur_opponent, 4.0f, A_APPROACH_PTS + 48u * (u32)(s32)g_cur_slot, 0xFFFFE);
        s16 done = (s16)ground_approach_step(g_cur_wrestler, A_APPROACH_PTS + 48u * (u32)(s32)g_cur_slot);
        s8 turned = (s8)wrestler_turn_toward(g_cur_wrestler, mem_s32(0x800F1BA0u + 4u * (u32)(s32)g_cur_slot), 113, 0);
        done = (s16)(done + turned);
        if (done != 2)
            return;
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
        if (g_cur_opponent->flags_lo & flags_lo::FaceDown) {  // lying face down
            s16 anim = (s16)(g_cur_wrestler->dir * 2 + 3095);
            wrestler_set_anim(g_cur_wrestler, anim, 0);
            g_cur_opponent->state_flags |= 0x1;  // the one covered follows
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
            return;
        }
        g_cur_wrestler->state_step = 4;
        g_cur_wrestler->flags_lo |= flags_lo::RunAgain;  // rerun the new step now (64-bit or: hi 0, lo 0x1000000)
        return;
    }
    case 3:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        g_cur_wrestler->flags_lo |= flags_lo::RunAgain;  // rerun the new step now (64-bit or: hi 0, lo 0x1000000)
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 4: {
        g_cur_opponent->state_flags |= 0x2;
        s16 anim = (s16)(g_cur_wrestler->dir * 10 + 3111);
        // attrs: the N64 address of the wrestler's attribute record (WrestlerHeader); traits is its +0x1C.
        if (g_cur_wrestler->dir == 1) {
            if (mem_u32(g_cur_wrestler->attrs + 0x1C) & 0x200000)
                anim = 3151;
        } else if (g_cur_wrestler->dir == 3) {
            if (mem_u32(g_cur_wrestler->attrs + 0x1C) & 0x400000)
                anim = 3161;
        }
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 5:
        keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 4.0f, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        g_cur_opponent->state_flags |= 0x4;
        wrestler_set_state_now(g_cur_wrestler, state::PinAttacker);  // 0x31
        return;
    default:
        return;
    }
}

// N64 0x800CF584: the one covered (state 0x30): follows the coverer's animations and goes into the pin
// (state 0x32).
// Revenge: state_37_pin_start_defender_body (0x800CA114). What differs: there is no lying_anim_settle step,
// so the steps are one lower; flags_hi 0x4 (Revenge's Busy 0x10) is set in step 0 only, not in the
// animation-end step; that step calls pose_lying_set_flags (result unused; Revenge pose_lying_set_flags) and
// anim_end_apply, then steps on before setting the rerun bit; step 2 compares the two
// wrestlers' anim_player frame_count bytes and does nothing with the result.
// - Step 0: flags_hi 0x4. Own state_flags 0x02: step 2 with the rerun bit; 0x01: the opponent's animation + 1
//   (mode 6), step 1.
// - Step 1: at the end pose_lying_set_flags, the frame, step 2 with the rerun bit.
// - Step 2: state_flags 0x02: the opponent's animation + 1, mode 1 (with 0x01) or 6, step 3.
// - Step 3: state_flags 0x04: state 0x32.
void state_30_pin_start_defender_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        w->flags_hi |= flags_hi::Busy;  // (64-bit or: hi 0x4, lo 0)
        if (g_cur_wrestler->state_flags & 0x2) {
            g_cur_wrestler->state_step = 2;
            g_cur_wrestler->flags_lo |= flags_lo::RunAgain;  // rerun the new step now (64-bit or: hi 0, lo 0x1000000)
            return;
        }
        if (g_cur_wrestler->state_flags & 0x1) {
            wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_opponent->anim_id + 1), 6);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        }
        return;
    case 1:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        pose_lying_set_flags(g_cur_wrestler);  // return value not used
        anim_end_apply(g_cur_wrestler);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        g_cur_wrestler->flags_lo |= flags_lo::RunAgain;  // rerun the new step now (64-bit or: hi 0, lo 0x1000000)
        return;
    case 2:
        if (!(g_cur_wrestler->state_flags & 0x2))
            return;
        if (g_cur_wrestler->state_flags & 0x1)
            wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_opponent->anim_id + 1), 1);
        else
            wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_opponent->anim_id + 1), 6);
        // ? The original compares the opponent's and its own anim_player[4] (+0x35C, frame_count, lbu) and
        // branches to the next instruction either way: an empty if. No effect.
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 3:
        if (g_cur_wrestler->state_flags & 0x4)
            wrestler_set_state_now(g_cur_wrestler, state::PinDefender);  // 0x32
        return;
    default:
        return;
    }
}

// N64 0x800CF860: the pin (state 0x31, and the pins that moves start): holds the opponent down until an
// outcome, then the end animation and the settle (0x27).
// Revenge: state_38_pin_attacker_body (0x800CA2FC). What differs:
// - flags_hi 0x800 (Revenge Holding 0x2000).
// - A move pin starts move 190 + followup_190 with wrestler_start_move and anim_style (Revenge 239 +,
//   wrestler_start_move / anim_style).
// - The opponent "out" test is flags_lo 0x100 without 0x200; the debug Z (g_debug_flags 1 and Z pressed) sets
//   state_flags 0x10.
// - With no outcome yet (0x1E) the match decided (g_match_flags 0x40) or R pressed each set 0x01 (Revenge
//   calls match_can_interrupt); the animation's end is skipped only by 0x10 (Revenge 0x13).
// - Step 2 clears flags_lo 0x4000000 before pair_slot and settles in 0x27.
// - Step 3 has no slide and no 7140 half turn, and its animations are 3123 / 3173 for dir 1 / 3.
// - Step 0: flags_hi 0x800. From the cover (state 0x31): the animation + 2 (mode 0); else move 190 +
//   followup_190 in the move slot, its animation 0 (mode 1); step 1.
// - Step 1: flags_hi 0x800, bounds; the outcome bits in state_flags; once the animation is over (or 0x10)
//   and any of 0x1F: state_flags 0x20, offset 6 (0x10), 4 (0x08) or 2; the animation + offset (from the
//   cover) or the move animation `offset` (mode 6), step 2.
// - Step 2: follows the opponent; at the end unpair, the frame, state 0x27.
// - Step 3: at the end the frame, dir 1 / 3 (angle_diff of the facings below 0 / not), 3123 / 3173
//   (mode 1), back to step 1 with the rerun bit.
void state_31_pin_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        w->flags_hi |= flags_hi::InHold;  // (64-bit or: hi 0x800, lo 0)
        if (g_cur_wrestler->state == state::PinAttacker) {  // 0x31: from the cover
            wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_wrestler->anim_id + 2), 0);
        } else {
            // move_slot (+0x370) and followup_190 (move_params[0x1B], +0x393) are read with lb.
            wrestler_start_move(g_cur_wrestler, g_cur_wrestler->move_slot,
                              (s16)((s8)g_cur_wrestler->move_params[0x1B] + 190));
            s16 anim = anim_style(g_cur_wrestler, 0);
            wrestler_set_anim(g_cur_wrestler, anim, 1);
        }
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 1: {
        w->flags_hi |= flags_hi::InHold;  // (64-bit or: hi 0x800, lo 0)
        keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 4.0f, 0xFFFFE);
        // The flag pair is tested as 64-bit masks; their flags_hi halves are 0.
        if ((g_cur_opponent->flags_lo & flags_lo::Out) && !(g_cur_opponent->flags_lo & flags_lo::OutSettled))  // the opponent out
            g_cur_wrestler->state_flags |= state_flags::Defeated;
        if ((mem_u16(A_DEBUG_FLAGS) & debug_flags::Shortcuts) && (g_cur_pressed & btn::Z))  // debug: Z ends the pin
            g_cur_wrestler->state_flags |= state_flags::BrokenUp;
        // no outcome yet
        if (!(g_cur_wrestler->state_flags & (state_flags::Escaped | state_flags::RopeBreak | state_flags::Defeated |
                                             state_flags::BrokenUp))) {
            if (mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver)  // winner decided
                g_cur_wrestler->state_flags |= state_flags::LetGo;
            if (g_cur_pressed & btn::R)  // let go
                g_cur_wrestler->state_flags |= state_flags::LetGo;
        }
        if (g_cur_wrestler->anim_frames_left > 0 && !(g_cur_wrestler->state_flags & state_flags::BrokenUp))
            return;
        if (!(g_cur_wrestler->state_flags & state_flags::Outcome))
            return;
        g_cur_wrestler->state_flags |= state_flags::Ending;
        s16 anim;
        if (g_cur_wrestler->state_flags & state_flags::BrokenUp)
            anim = 6;
        else if (g_cur_wrestler->state_flags & state_flags::Defeated)
            anim = 4;
        else
            anim = 2;
        if (g_cur_wrestler->state == state::PinAttacker)  // 0x31: from the cover
            anim = (s16)(g_cur_wrestler->anim_id + anim);
        else
            anim = anim_style(g_cur_wrestler, anim);
        wrestler_set_anim(g_cur_wrestler, anim, 6);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 2:
        pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 2.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        g_cur_wrestler->flags_lo &= (u32)~flags_lo::PairLeader;  // (the asm also ands flags_hi with -1)
        g_cur_wrestler->pair_slot = -1;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    case 3: {
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        s32 diff = angle_diff(g_cur_opponent->facing, g_cur_wrestler->facing);
        if (diff < 0)
            g_cur_wrestler->dir = 1;
        else
            g_cur_wrestler->dir = 3;
        s16 anim = 0;
        switch (g_cur_wrestler->dir) {
        case 1: anim = 3123; break;
        case 3: anim = 3173; break;
        default:
            // ? unreachable (dir was just set to 1 or 3); the original passes its uninitialised stack slot.
            break;
        }
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        g_cur_wrestler->state_step = 1;
        g_cur_wrestler->flags_lo |= flags_lo::RunAgain;  // rerun the new step now (64-bit or: hi 0, lo 0x1000000)
        return;
    }
    default:
        return;
    }
}

// N64 0x800D1DF0: the ground hold (state 0x35): holds the opponent until an outcome, then the end
// animation; after it spirit, and the settle by pose or state 0x27.
// Revenge: state_3C_ground_hold_attacker_body (0x800CBE28). What differs:
// - flags_hi 0x800 (Revenge 0x2000).
// - Move 190 + followup_190 with wrestler_start_move / anim_style (Revenge 239 +, wrestler_start_move /
//   anim_style).
// - state_flags 0x100 follows g_cur_far (0x800F16B1; Revenge's byte 0x800FAF78).
// - The bounds are skipped by move 0x800000 (Revenge 0x400000).
// - The opponent out (flags_lo 0x100 without 0x200) sets state_flags 0x08 and the debug Z sets 0x10 (Revenge
//   has neither, and its 0x08 clears 0x10 instead).
// - With no outcome (0x21E) the match decided or R pressed each set 0x01; the animation's end is skipped only
//   by 0x10; the end animation offset 4 is for 0x208; "from the cover" is state 0x31.
// - Step 2 clears flags_lo 0x4000000 before pair_slot and uses wrestler_settle_pose (Revenge
//   wrestler_settle_pose).
// - Step 0: flags_hi 0x800; move 190 + followup_190, its animation 0 (mode 1), step 1.
// - Step 1: flags_hi 0x800; the stick bit, bounds, the outcome bits; once the animation is over (or 0x10)
//   and any of 0x21F: state_flags 0x20, offset 6 (0x10), 4 (0x208) or 2; the animation + offset (state 0x31)
//   or the move animation `offset` (mode 0), step 2.
// - Step 2: follows the opponent; at the end unpair, the frame, spirit + 3 when the effective health is
//   below 49, then wrestler_settle_pose (move 0x02) or state 0x27.
void state_35_ground_hold_attacker_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        w->flags_hi |= flags_hi::InHold;  // (64-bit or: hi 0x800, lo 0)
        // move_slot (+0x370) and followup_190 (move_params[0x1B], +0x393) are read with lb.
        wrestler_start_move(g_cur_wrestler, g_cur_wrestler->move_slot,
                          (s16)((s8)g_cur_wrestler->move_params[0x1B] + 190));
        s16 anim = anim_style(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 1: {
        w->flags_hi |= flags_hi::InHold;  // (64-bit or: hi 0x800, lo 0)
        if (g_cur_far != 0)  // the stick pushed
            g_cur_wrestler->state_flags |= state_flags::StickPushed;
        else
            g_cur_wrestler->state_flags &= (u16)~state_flags::StickPushed;
        if (!(g_cur_wrestler->move & move_flags::NoHoldBounds))
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 4.0f, 0xFFFFE);
        // The flag pair is tested as 64-bit masks; their flags_hi halves are 0.
        if ((g_cur_opponent->flags_lo & flags_lo::Out) && !(g_cur_opponent->flags_lo & flags_lo::OutSettled))  // the opponent out
            g_cur_wrestler->state_flags |= state_flags::Defeated;
        if ((mem_u16(A_DEBUG_FLAGS) & debug_flags::Shortcuts) && (g_cur_pressed & btn::Z))  // debug: Z ends the hold
            g_cur_wrestler->state_flags |= state_flags::BrokenUp;
        // no outcome yet
        if (!(g_cur_wrestler->state_flags & (state_flags::Escaped | state_flags::RopeBreak | state_flags::Defeated |
                                             state_flags::BrokenUp | state_flags::HeldPowersUp))) {
            if (mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver)  // winner decided
                g_cur_wrestler->state_flags |= state_flags::LetGo;
            if (g_cur_pressed & btn::R)  // let go
                g_cur_wrestler->state_flags |= state_flags::LetGo;
        }
        if (g_cur_wrestler->anim_frames_left > 0 && !(g_cur_wrestler->state_flags & state_flags::BrokenUp))
            return;
        if (!(g_cur_wrestler->state_flags & state_flags::HoldOutcome))
            return;
        g_cur_wrestler->state_flags |= state_flags::Ending;
        s16 anim;
        if (g_cur_wrestler->state_flags & state_flags::BrokenUp)
            anim = 6;
        else if (g_cur_wrestler->state_flags & (state_flags::Defeated | state_flags::HeldPowersUp))
            anim = 4;
        else
            anim = 2;
        if (g_cur_wrestler->state == state::PinAttacker)  // 0x31 (as Revenge's test of its pin state)
            anim = (s16)(g_cur_wrestler->anim_id + anim);
        else
            anim = anim_style(g_cur_wrestler, anim);
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 2:
        pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 2.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        g_cur_wrestler->flags_lo &= (u32)~flags_lo::PairLeader;  // (the asm also ands flags_hi with -1)
        g_cur_wrestler->pair_slot = -1;
        anim_end_apply(g_cur_wrestler);
        if (wrestler_health_eff(g_cur_wrestler) < 49)
            wrestler_add_spirit(g_cur_wrestler, 3);
        if (g_cur_wrestler->move & move_flags::AttackerStaysDown)
            wrestler_settle_pose(g_cur_wrestler);
        else
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    default:
        return;
    }
}

// N64 0x800D3560: the Irish whip, attacker (body of state 0x0A's handler): the grab and the choice of the
// one of eight directions to send the runner (corners even, sides odd), the turn and release, the reversal
// by the runner, the heavyweight (trait 0x80) refusal, then the settle into state 0x27.
// Revenge: state_0B_irish_whip_attacker_body (0x800BCA10). Same steps; here the traits are the header's +0x1C
// bit 0x80 (into flags78 0x200000 / 0x400000), there is no strong-whip flags86 variant, the count is
// move_stat_count(w, 0, 58), the direction table is read one entry on (g_dir8_angles[dir + 1]); a reversal
// at step 1 turns the attacker into the runner (state 0x0B step 3, taking the runner's flags86 / dir) instead
// of playing an animation in the step; step 1 has no move_use_count; the settles of steps 2 and 5 call
// move_use_count first (step 2 only without flags_lo 0x100000), and clear flags_lo before pair_slot.
// - Step 0: clears flags_lo 0x100000 (the reversal bit); flags78 0x200000 / 0x400000 from w's / the
//   opponent's header trait 0x80, both cleared when w has flags78 0x01 and the opponent lacks flags_lo
//   0x1000; the opponent's flags86 = 34; the distance (f32 per slot at 0x800F1C10); anim 2975 (2991 with
//   flags78 0x10), mode 2. The direction: with flags78 0x10 the opponent's side + 2 (odd); else the d-pad's
//   eight-way direction - 1, or with none the even direction nearest the facing turned 180; within 768 of
//   the facing it becomes the nearest even (or, when odd, side) direction. move_stat_count; whip_target
//   can take over. With flags78 0x400000 anim 2983 (2993 with 0x10) and step 6; else an odd direction with
//   flags_lo 0x04 sets the opponent's flags86 0x08 (clears 0x02), or turn_step = the turn to the direction /
//   the animation's frame count; the opponent's dir = direction / 2; next step.
// - Step 1: unless flags78 0x200000: with the opponent's flags86 0x08, turn_step toward its side over the
//   frames left; both turn by turn_step; w is put at the distance in front of the opponent. At the
//   animation's end: flags78 0x10 places the runner; the opponent's flags_lo 0x100000 (the runner reversed)
//   → anim 2980 and w becomes the runner (state 0x0B, step 3); else anim 2977 (2981 with flags78 0x200000),
//   next step. keep_in_bounds_pair unless flags78 0x10.
// - Step 2: keep_in_bounds_pair unless flags78 0x10; at the animation's end the settle (move_use_count
//   first unless flags_lo 0x100000).
// - Step 3: at the animation's end: move 4 stamped and hit, both turn 180, the runner placed, anim 2981
//   (move 5 first, with the opponent's flags78 0x200000) or 2977; back to step 2. keep_in_bounds_pair unless
//   flags78 0x10.
// - Step 4: the distance again, then step 5.
// - Step 5: count_timer counts down; while 0 or more: w moved by step_vec and turned by turn_step, the
//   opponent faces the other way and is put at the distance in front of w. pair_follow unless the
//   opponent's state_flags 0x04; at the animation's end move_use_count and the settle.
// - Step 6: pair_follow; at the animation's end move 6 stamped and hit on itself, and the settle.
// - The settle: the last frame applied, state 0x27 now, flags_lo 0x4000000 cleared, pair_slot -1.
void state_0A_irish_whip_attacker_body() {
    switch ((u16)g_cur_wrestler->state_step) {  // lhu
    case 0: {
        // The original ANDs the 64-bit flags_hi:flags_lo pair, so flags_hi is rewritten unchanged.
        // the reversal bit (step 1 tests the opponent's)
        g_cur_wrestler->flags_lo &= ~(u32)flags_lo::LockupReversal;
        // +0x1C of the record at attrs: the header's traits word; 0x80 the heavyweight trait.
        if (mem_u32(g_cur_wrestler->attrs + 0x1C) & 0x80)
            g_cur_wrestler->flags78 |= flags78::WhipTrip;  // w is a heavyweight
        if (mem_u32(g_cur_opponent->attrs + 0x1C) & 0x80)
            g_cur_wrestler->flags78 |= flags78::WhipResisted;  // the opponent is a heavyweight
        if ((g_cur_wrestler->flags78 & flags78::FinisherMode) && !(g_cur_opponent->flags_lo & flags_lo::Special)) {
            g_cur_wrestler->flags78 &= ~(u32)flags78::WhipTrip;
            g_cur_wrestler->flags78 &= ~(u32)flags78::WhipResisted;
        }
        g_cur_opponent->flags86 = flags86::ToSide | flags86::Whipped;  // 0x22
        f32 dist = vec_xz_dist_angle(&g_cur_wrestler->pos, &g_cur_opponent->pos, nullptr);
        mem_wf32(0x800F1C10u + 4u * (u32)(s32)g_cur_slot, dist);  // f32 per slot: the whip distance
        s16 anim = (g_cur_wrestler->flags78 & flags78::CornerSlumped) ? 2991 : 2975;
        wrestler_set_anim(g_cur_wrestler, anim, 2);
        s16 dir;              // sp+102
        s16 best_even = -1;   // sp+100: ? a stack slot the original leaves unset until a direction is nearer than 2048
        s16 best_odd = -1;    // sp+98: ? likewise
        if (g_cur_wrestler->flags78 & flags78::CornerSlumped) {
            dir = (s16)(((((s32)g_cur_opponent->dir + 2) & 3) << 1) + 1);
        } else {
            s32 best_gap = 2048;  // sp+80
            // A_DIR8_ANGLES: s32 per d-pad direction 1-8 (entry 0 unused), so direction i is entry i + 1.
            for (s16 i = 0; i < 8; i = (s16)(i + 2)) {
                s32 back_angle = angle_add(g_cur_wrestler->facing, 2048);
                s32 gap = abs_i(angle_diff(back_angle, mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)i)));
                if (gap < best_gap) {
                    best_gap = gap;
                    best_even = i;
                }
            }
            best_gap = 2048;
            for (s16 i = 1; i < 8; i = (s16)(i + 2)) {
                s32 back_angle = angle_add(g_cur_wrestler->facing, 2048);
                s32 side_angle = aim_at_side_point(g_cur_wrestler, (s16)(i / 2));
                s32 gap = abs_i(angle_diff(back_angle, side_angle));
                if (gap < best_gap) {
                    best_gap = gap;
                    best_odd = i;
                }
            }
            dir = (s16)dpad_dir8(mem_u16(A_DPAD_WORD + 2u * (u32)(s32)g_cur_slot));
            if (dir != 0) {
                dir = (s16)(dir - 1);
            } else {
                if (best_even < 0) WT_UNDECOMPILED("no even direction under 2048 away: sp+100 unset");
                dir = best_even;
            }
        }
        s32 gap = abs_i(angle_diff(mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)dir), g_cur_wrestler->facing));
        if (gap < 768) {
            s16 pick = (dir & 1) ? best_odd : best_even;
            // ? with flags78 0x10 both slots are never written in this function (stack garbage).
            if (pick < 0) WT_UNDECOMPILED("direction within 768 of the facing: sp+98 / sp+100 unset");
            dir = pick;
        }
        move_stat_count(g_cur_wrestler, nullptr, 58);
        if (whip_target(g_cur_wrestler, g_cur_opponent, dir) != 0)
            return;
        if (g_cur_wrestler->flags78 & flags78::WhipResisted) {  // the opponent is a heavyweight: the whip fails
            s16 fail_anim = (g_cur_wrestler->flags78 & flags78::CornerSlumped) ? 2993 : 2983;
            wrestler_set_anim(g_cur_wrestler, fail_anim, 2);
            g_cur_wrestler->state_step = 6;
            return;
        }
        // The flags_lo test is on the 64-bit pair (the flags_hi half is masked with 0).
        if ((dir & 1) && (g_cur_wrestler->flags_lo & flags_lo::InRing)) {
            g_cur_opponent->flags86 &= (u16)~flags86::ToSide;
            g_cur_opponent->flags86 |= flags86::ToCorner;
        } else {
            s32 dir_angle = mem_s32(A_DIR8_ANGLES + 4u * (u32)(s32)dir);  // sp+76
            s32 back_angle = angle_add(g_cur_wrestler->facing, 2048);
            s32 turn = angle_diff(dir_angle, back_angle);
            s32 frames = g_cur_wrestler->anim_player[4];  // lbu +0x35C: AnimPlayer.frame_count
            if (frames == 0) WT_UNDECOMPILED("anim_player frame_count is 0: the original traps (break)");
            g_cur_wrestler->turn_step = WT_DIV(turn, frames);
        }
        g_cur_opponent->dir = (s16)(dir / 2);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 1: {
        if (!(g_cur_wrestler->flags78 & flags78::WhipTrip)) {
            if (g_cur_opponent->flags86 & flags86::ToCorner) {
                s32 side_angle = aim_at_side_point(g_cur_opponent, g_cur_opponent->dir);  // sp+76
                s32 turn = angle_diff(side_angle, g_cur_opponent->facing);                // sp+84
                s16 frames = g_cur_wrestler->anim_frames_left;                            // sp+94
                if (frames == 0)
                    frames = 1;
                g_cur_wrestler->turn_step = WT_DIV(turn, (s32)frames);
            }
            g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);
            g_cur_opponent->facing = angle_add(g_cur_opponent->facing, g_cur_wrestler->turn_step);
            // offset (0, -, distance): y is not written (point_at_offset reads x and z only).
            Vec3 offset;
            offset.x = 0.0f;
            offset.y = 0.0f;
            offset.z = mem_f32(0x800F1C10u + 4u * (u32)(s32)g_cur_slot);
            point_at_offset(&g_cur_opponent->pos, &offset, g_cur_opponent->facing, &g_cur_wrestler->pos);
        }
        if (g_cur_wrestler->anim_frames_left <= 0) {
            if (g_cur_wrestler->flags78 & flags78::CornerSlumped)
                whip_place_runner(g_cur_wrestler, g_cur_opponent);
            // The test is on the opponent's 64-bit flags pair (the flags_hi half is masked with 0).
            if (g_cur_opponent->flags_lo & flags_lo::LockupReversal) {
                // The runner reversed the whip: w becomes the runner.
                wrestler_set_anim(g_cur_wrestler, 2980, 0);
                g_cur_wrestler->flags86 = g_cur_opponent->flags86;
                g_cur_wrestler->dir = g_cur_opponent->dir;
                g_cur_wrestler->pair_other = g_cur_opp_slot;
                wrestler_set_state(g_cur_wrestler, state::IrishWhipRunner);  // 0x0B
                g_cur_wrestler->state_step = 3;
                return;
            }
            s16 anim = (g_cur_wrestler->flags78 & flags78::WhipTrip) ? 2981 : 2977;
            wrestler_set_anim(g_cur_wrestler, anim, 0);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        }
        if (!(g_cur_wrestler->flags78 & flags78::CornerSlumped))
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 1.0f, 2);
        return;
    }
    case 2:
        if (!(g_cur_wrestler->flags78 & flags78::CornerSlumped))
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 1.0f, 2);
        if (g_cur_wrestler->anim_frames_left <= 0) {
            // The test is on the 64-bit flags pair (the flags_hi half is masked with 0).
            if (!(g_cur_wrestler->flags_lo & flags_lo::LockupReversal))
                move_use_count(g_cur_wrestler);
            anim_end_apply(g_cur_wrestler);
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
            g_cur_wrestler->flags_lo &= (u32)~flags_lo::PairLeader;  // 64-bit AND in the original; flags_hi rewritten unchanged
            g_cur_wrestler->pair_slot = -1;
        }
        return;
    case 3: {
        if (g_cur_wrestler->anim_frames_left <= 0) {
            wrestler_set_generic_move(g_cur_wrestler, 4);
            apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_opponent);
            g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, 2048);
            g_cur_opponent->facing = angle_add(g_cur_opponent->facing, 2048);
            whip_place_runner(g_cur_wrestler, g_cur_opponent);
            s16 anim;  // sp+92
            if (g_cur_opponent->flags78 & flags78::WhipTrip) {
                anim = 2981;
                wrestler_set_generic_move(g_cur_wrestler, 5);
            } else {
                anim = 2977;
            }
            wrestler_set_anim(g_cur_wrestler, anim, 0);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step - 1);
        }
        if (!(g_cur_wrestler->flags78 & flags78::CornerSlumped))
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 1.0f, 2);
        return;
    }
    case 4: {
        f32 dist = vec_xz_dist_angle(&g_cur_wrestler->pos, &g_cur_opponent->pos, nullptr);
        mem_wf32(0x800F1C10u + 4u * (u32)(s32)g_cur_slot, dist);  // the whip distance
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
    }
        // fall through
    case 5: {
        g_cur_wrestler->count_timer = (s16)(g_cur_wrestler->count_timer - 1);
        if (g_cur_wrestler->count_timer >= 0) {
            wrestler_translate(g_cur_wrestler, &g_cur_wrestler->step_vec);
            g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);
            g_cur_opponent->facing = angle_add(g_cur_wrestler->facing, 2048);
            // offset (0, -, distance): y is not written (point_at_offset reads x and z only).
            Vec3 offset;
            offset.x = 0.0f;
            offset.y = 0.0f;
            offset.z = mem_f32(0x800F1C10u + 4u * (u32)(s32)g_cur_slot);
            point_at_offset(&g_cur_wrestler->pos, &offset, g_cur_wrestler->facing, &g_cur_opponent->pos);
        }
        if (!(g_cur_opponent->state_flags & 0x4)) {
            u16 mask = (g_cur_wrestler->dir & 1) ? 3072 : 768;  // sp+90, reloaded with lhu
            pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 2.0f, mask, 0xFFFFE);
        }
        if (g_cur_wrestler->anim_frames_left <= 0) {
            move_use_count(g_cur_wrestler);
            anim_end_apply(g_cur_wrestler);
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
            g_cur_wrestler->flags_lo &= (u32)~flags_lo::PairLeader;  // 64-bit AND in the original; flags_hi rewritten unchanged
            g_cur_wrestler->pair_slot = -1;
        }
        return;
    }
    case 6:
        pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 1.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left <= 0) {
            wrestler_set_generic_move(g_cur_wrestler, 6);
            apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_wrestler);
            anim_end_apply(g_cur_wrestler);
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
            g_cur_wrestler->flags_lo &= (u32)~flags_lo::PairLeader;  // 64-bit AND in the original; flags_hi rewritten unchanged
            g_cur_wrestler->pair_slot = -1;
        }
        return;
    default:
        return;
    }
}

// N64 0x800D4514: the Irish whip, runner (body of state 0x0B's handler): the run out, the rebound and the
// return (into the run state, or the hit), the reversal that turns the runner into the attacker, and the
// hit at the ropes or in the corner by state_flags.
// Revenge: state_0C_irish_whip_runner_body (0x800BD45C). Same steps; the reversal at step 1 changes only the
// runner (wrestler_set_state(w, 0x0A), step 3, the pair_slot links moved and flags_lo 0x4000000 handed over)
// where Revenge sets both records with wrestler_pair_set_state_move and copies flags86 / dir to the opponent
// (here the attacker's step 1 takes them itself).
// - Step 0, state_flags & 0xF: anim 2986 (bit 0x1), 2988 (bit 0x2, also flags_lo &= ~0x10, |= 0x04) or 2990,
//   step 4. Else the opponent's flags78 0x400000 (heavyweight): anim 2984 / 2994 (opponent flags78 0x10),
//   step 5; else anim 2976 / 2992, step 1. Mode 2.
// - Step 1: keep_in_bounds_pair unless the opponent has flags78 0x10. At the animation's end: flags_lo
//   0x100000 reverses (anim 2979, w takes flags_lo 0x4000000 and the opponent's pair link, flags78 = the
//   opponent's & 0x10, state 0x0A at step 3); else anim 2978 / 2982 (opponent flags78 0x200000), step 2.
// - Step 2: keep_in_bounds_pair as in step 1; at the end clears flags_lo 0x80000 and, after anim 2982, takes
//   the hit (stamp 5); otherwise zeroes the slot's u16 at 0x800F06D8, sets the run vector and changes to state
//   3 at step 2.
// - Step 3: keep_in_bounds_pair unless w has flags78 0x10; at the end anim 2978 / 2982 (w's flags78
//   0x200000), back to step 2.
// - Step 4: pair_follow (unless state_flags 0x4); at the end the hit: stamp 7 / 8 / 9 / 9 by state_flags bit
//   0x1 / 0x2 / 0x4 / 0x8, apply_damage, the pose, move_aftermath_check.
// - Step 5: pair_follow; at the end state 0x27.
void state_0B_irish_whip_runner_body() {
    switch ((u16)g_cur_wrestler->state_step) {  // lhu
    case 0: {
        s16 anim;  // sp+54
        if (g_cur_wrestler->state_flags & 0xF) {
            if (g_cur_wrestler->state_flags & 0x1) {
                anim = 2986;
            } else if (g_cur_wrestler->state_flags & 0x2) {
                // Two 64-bit read-modify-writes of flags_hi:flags_lo in the original (flags_hi unchanged).
                g_cur_wrestler->flags_lo &= ~(u32)flags_lo::OnFloor;
                g_cur_wrestler->flags_lo |= flags_lo::InRing;
                anim = 2988;
            } else {
                anim = 2990;
            }
            g_cur_wrestler->state_step = 4;
        } else {
            if (g_cur_opponent->flags78 & flags78::WhipResisted) {  // the runner is a heavyweight: the whip fails
                anim = (g_cur_opponent->flags78 & flags78::CornerSlumped) ? 2994 : 2984;
                wrestler_set_anim(g_cur_wrestler, anim, 2);
                g_cur_wrestler->state_step = 5;
                return;
            }
            anim = (g_cur_opponent->flags78 & flags78::CornerSlumped) ? 2992 : 2976;
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        }
        wrestler_set_anim(g_cur_wrestler, anim, 2);
        return;
    }
    case 1:
        if (!(g_cur_opponent->flags78 & flags78::CornerSlumped))
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 1.0f, 2);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        // The test is on the 64-bit flags pair (the flags_hi half is masked with 0).
        if (g_cur_wrestler->flags_lo & flags_lo::LockupReversal) {
            // The runner reverses the whip and becomes the attacker.
            wrestler_set_anim(g_cur_wrestler, 2979, 0);
            g_cur_opponent->flags_lo &= (u32)~flags_lo::PairLeader;  // 64-bit AND in the original; flags_hi rewritten unchanged
            g_cur_wrestler->flags_lo |= flags_lo::PairLeader;     // 64-bit OR in the original; flags_hi rewritten unchanged
            g_cur_opponent->pair_slot = -1;
            g_cur_wrestler->pair_slot = g_cur_opp_slot;
            g_cur_wrestler->flags78 = g_cur_opponent->flags78 & flags78::CornerSlumped;
            wrestler_set_state(g_cur_wrestler, state::IrishWhipAttacker);  // 0x0A
            g_cur_wrestler->state_step = 3;
            return;
        }
        {
            s16 anim = (g_cur_opponent->flags78 & flags78::WhipTrip) ? 2982 : 2978;
            wrestler_set_anim(g_cur_wrestler, anim, 0);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        }
        return;
    case 2:
        if (!(g_cur_opponent->flags78 & flags78::CornerSlumped))
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 1.0f, 2);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        g_cur_wrestler->flags_lo &= ~(u32)flags_lo::MoveReversal;  // 64-bit AND in the original; flags_hi rewritten unchanged
        if (g_cur_wrestler->anim_id == 2982) {
            wrestler_set_generic_move(g_cur_wrestler, 5);
            apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_opponent);
            anim_end_apply(g_cur_wrestler);
            wrestler_settle_pose(g_cur_wrestler);
        } else {
            // u16 per slot at 0x800F06D8 (Revenge's rebound count, A_REBOUND_COUNT there).
            mem_w16(A_REBOUND_COUNT + 2u * (u32)(s32)g_cur_slot, 0);
            f32 speed = walk_speed(g_cur_wrestler, nullptr, 2);
            vec_from_angle(g_cur_wrestler->facing, speed, &g_cur_wrestler->step_vec);
            wrestler_set_state_now(g_cur_wrestler, state::Running);  // 3
            g_cur_wrestler->state_step = 2;
        }
        return;
    case 3:
        // Reads the wrestler's own flags78 here (steps 1-2 read the opponent's).
        if (!(g_cur_wrestler->flags78 & flags78::CornerSlumped))
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 1.0f, 2);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        {
            s16 anim = (g_cur_wrestler->flags78 & flags78::WhipTrip) ? 2982 : 2978;
            wrestler_set_anim(g_cur_wrestler, anim, 0);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step - 1);
        }
        return;
    case 4: {
        if (!(g_cur_wrestler->state_flags & 0x4)) {
            u16 mask = (g_cur_wrestler->dir & 1) ? 3072 : 768;  // sp+50, reloaded with lhu
            pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 2.0f, mask, 0xFFFFE);
        }
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        // ? the stamp is a stack slot (sp+52) set only for a set bit 0x1-0x8; with none set the original
        // passes whatever the slot held. Step 4 is entered only with one of them set (step 0).
        s16 stamp = -1;
        if (g_cur_wrestler->state_flags & 0x1)
            stamp = 7;
        if (g_cur_wrestler->state_flags & 0x2)
            stamp = 8;
        if (g_cur_wrestler->state_flags & 0x4)
            stamp = 9;
        if (g_cur_wrestler->state_flags & 0x8)
            stamp = 9;
        if (stamp < 0) WT_UNDECOMPILED("no state_flags bit 0x1-0x8 at the hit: sp+52 unset");
        wrestler_set_generic_move(g_cur_wrestler, stamp);
        apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        move_aftermath_check(g_cur_wrestler, g_cur_wrestler, 2);
        return;
    }
    case 5:
        pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 1.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    default:
        return;
    }
}

// N64 0x800D4D4C: the whipper's choice of where to send the runner, for side / corner `dir` (the runner's
// direction; dir / 2 indexes the corner angles at 0x800E7060 or g_facing_quadrant_angles). Needs flags78 0x2.
// Revenge: whip_target (0x800BD980). What differs:
// - No match-rule check on the rope path, no move_stat_count / move_use_count.
// - Animations 2989 / 2985 / 2987 / 2989.
// - The floor's second pass has no split on z 528 (397 out on each side, target 457; the left side keeps -380
//   as Revenge's does).
// - The frame count is a local.
// The cases:
// - flags_lo 0x4 (in the ring), odd dir (into a corner): facing within 768 of the corner angle and point_120 past
//   +-150 on both axes in that corner; target +-190 on both axes, anim 2989, o->state_flags |= 4.
// - flags_lo 0x4, even dir (off the ropes): facing within 1536 of the side angle and point_120 past 130 toward
//   that side; target 190 on that axis, anim 2985, o->state_flags |= 1.
// - flags_lo 0x10 (on the floor), even dir: facing within 1536 of the side angle; point_120 280-380 out on that
//   side and within 230 along it: target 320 out, anim 2987, o->state_flags |= 2. Otherwise past 397 on that side
//   (-380 on side 3): target 457 out, anim 2989, o->state_flags |= 8.
// - Returns 1 when a throw is set up: the animation (mode 2), a 15-frame step from the position to a target,
//   both dir fields set to dir / 2, the turn per frame toward the side / corner angle, count_timer 15, step 4.
s32 whip_target(Wrestler *w, Wrestler *o, s16 dir) {
    if (!(w->flags78 & flags78::Strong))
        return 0;
    s16 ok = 0;
    s16 anim;
    s16 frames;
    s32 aim;  // the side / corner angle the turn aims at
    // ? the original's target is 4 words on the stack (x, y, z and, on the even-dir paths, a copy of the facing);
    // the corner path leaves y and the fourth word unset. vec_xz_step reads x and z only.
    Vec3 target = {};
    // The flags word pair is tested as one u64 (flags_hi & 0, flags_lo & 0x4).
    if (w->flags_lo & flags_lo::InRing) {
        if (dir & 1) {
            // Into a corner: facing within 768 of the corner's angle (s32 per corner at 0x800E7060, Revenge's
            // A_CORNER_IN_ANGLES).
            if (abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)(dir / 2)), w->facing)) < 768) {
                switch (dir / 2) {
                case 0:
                    if (150.0 < (f64)w->point_120.x && 150.0 < (f64)w->point_120.z) {
                        ok = 1;
                        target.x = 190.0f;
                        target.z = 190.0f;
                    }
                    break;
                case 1:
                    if (150.0 < (f64)w->point_120.x && (f64)w->point_120.z < -150.0) {
                        ok = 1;
                        target.x = 190.0f;
                        target.z = -190.0f;
                    }
                    break;
                case 2:
                    if ((f64)w->point_120.x < -150.0 && (f64)w->point_120.z < -150.0) {
                        ok = 1;
                        target.x = -190.0f;
                        target.z = -190.0f;
                    }
                    break;
                case 3:
                    if ((f64)w->point_120.x < -150.0 && 150.0 < (f64)w->point_120.z) {
                        ok = 1;
                        target.x = -190.0f;
                        target.z = 190.0f;
                    }
                    break;
                default:
                    break;
                }
                if (ok) {
                    o->state_flags |= 0x4;  // the runner goes into a corner
                    anim = 2989;
                    frames = 15;
                    aim = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)(dir / 2));
                }
            }
        } else {
            // Off the ropes: facing within 1536 of the side's angle.
            if (abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)(dir / 2)), w->facing)) < 1536) {
                target = w->pos;  // (the original also copies the facing into the word after it)
                switch (dir / 2) {
                case 0:
                    if (130.0 < (f64)w->point_120.z) {
                        ok = 1;
                        target.z = 190.0f;
                    }
                    break;
                case 1:
                    if (130.0 < (f64)w->point_120.x) {
                        ok = 1;
                        target.x = 190.0f;
                    }
                    break;
                case 2:
                    if ((f64)w->point_120.z < -130.0) {
                        ok = 1;
                        target.z = -190.0f;
                    }
                    break;
                case 3:
                    if ((f64)w->point_120.x < -130.0) {
                        ok = 1;
                        target.x = -190.0f;
                    }
                    break;
                default:
                    break;
                }
                if (ok) {
                    o->state_flags |= 0x1;  // the runner goes off the ropes
                    anim = 2985;
                    frames = 15;
                    aim = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)(dir / 2));
                }
            }
        }
    } else if (w->flags_lo & flags_lo::OnFloor) {  // (u64 test again: flags_hi & 0)
        if (!(dir & 1) &&
            abs_i(angle_diff(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)(dir / 2)), w->facing)) < 1536) {
            target = w->pos;  // (the original also copies the facing into the word after it)
            switch (dir / 2) {
            case 0: {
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
            case 1: {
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
            case 2: {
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
            case 3: {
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
                o->state_flags |= 0x2;
                anim = 2987;
                frames = 15;
                aim = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)(dir / 2));
            } else {
                // Further out on the floor: past 397 on that side; target 457.
                switch (dir / 2) {
                case 0:
                    if (397.0 < (f64)w->point_120.z) {
                        ok = 1;
                        target.z = 457.0f;
                    }
                    break;
                case 1:
                    if (397.0 < (f64)w->point_120.x) {
                        ok = 1;
                        target.x = 457.0f;
                    }
                    break;
                case 2:
                    if ((f64)w->point_120.z < -397.0) {
                        ok = 1;
                        target.z = -457.0f;
                    }
                    break;
                case 3:
                    // ? -380 here where the other sides use 397 (f64 constant at 0x800E8E88), as in Revenge
                    if ((f64)w->point_120.x < -380.0) {
                        ok = 1;
                        target.x = -457.0f;
                    }
                    break;
                default:
                    break;
                }
                if (ok) {
                    o->state_flags |= 0x8;
                    anim = 2989;
                    frames = 15;
                    aim = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)(dir / 2));
                }
            }
        }
    }
    if (!ok)
        return 0;
    wrestler_set_anim(w, anim, 2);
    vec_xz_step(&w->pos, &target, frames, &w->step_vec);
    s16 half_dir = (s16)(dir / 2);
    o->dir = half_dir;
    w->dir = half_dir;
    w->turn_step = WT_DIV(angle_diff(aim, w->facing), frames);
    w->count_timer = frames;
    w->state_step = 4;
    return 1;
}

// N64 0x800D7DC0: match start: resets the four weapon objects (32 bytes each at g_weapons): the type, holder and
// third bytes to -1, the fourth byte to 0, the position floats (+4, +0xC, +8) to 0.0 and the words +0x10, +0x18,
// +0x14, +0x1C to 0.
// Revenge: objects_match_init (0x800E1AD8). The records are 32 bytes (48 there); +4 / +0xC / +8 are stored as
// floats (swc1 of 0.0), the rest as words, in the same order.
void objects_match_init() {
    for (s16 i = 0; i < 4; i++) {
        u32 rec = A_OBJECTS + 32u * (u32)(s32)i;
        mem_w8(rec + 0, 0xFF);
        mem_w8(rec + 1, 0xFF);
        mem_w8(rec + 2, 0xFF);
        mem_w8(rec + 3, 0);
        mem_wf32(rec + 0x04, 0.0f);
        mem_wf32(rec + 0x0C, 0.0f);
        mem_wf32(rec + 0x08, 0.0f);
        mem_w32(rec + 0x10, 0);
        mem_w32(rec + 0x18, 0);
        mem_w32(rec + 0x14, 0);
        mem_w32(rec + 0x1C, 0);
    }
}

// N64 0x800D8AB0: the body of state 0x44, the strike combo (the attacker's side).
// Revenge: state_4B_strike_exchange_attacker_body (0x800AC3A0). What differs:
// - Moves 187-189 (236-238 there); 9 hits with flags78 0x1 (10 there).
// - Step 3 has no buffered-input check; the settle is anim_end_apply + state 0x27 before the flags /
//   pair_slot clear.
// - Step 4 first faces the opponent (0x800F072C), has no placement (pair_scripted_place /
//   move_pos_to_pelvis) and plays with mode 3.
// - Step 5 has no slide, ends the move (move_use_count) when not countered, and on a counter plays the
//   opponent's animation 1 with mode 3 or 2 by its move_params[0x17]; at the end of a hit with more to come
//   it goes to step 4 with a buffered input, else 2, and clears state_flags 0x1.
// - Step 6 has no pair_slide_step.
// Kept in bounds with the opponent (2.0, joints 0xFFFFE) every frame. Per-slot s16 tables in RDRAM:
// 0x800F1CB0 the meter, 0x800F1CB8 the hits left, 0x800F1CC0 / 0x800F1CC8, 0x800F1CD0 / 0x800F1CD8,
// 0x800F1CE0 / 0x800F1CE8 the two animations of moves 187 / 188 / 189; g_grapple_input[slot] is the combo
// input word.
// - Step 0: set moves 187, 188, 189 in turn and keep each one's animations 0 and 1; play 187's first (mode 3);
//   the hits left are 9 with flags78 0x01, else 6 (the meter / 10 is stored first and overwritten); clear the
//   input word; step 1.
// - Step 1: at one frame left, step 2.
// - Step 2: play 188's first animation (mode 3); on into step 3.
// - Step 3: read the input (step 4 when given); at the end of the animation, the meter, the last frame, the
//   settle state (0x27), clear flags_lo 0x4000000 and pair_slot, the opponent to step 3.
// - Step 4: face the opponent; strike_combo_next_move picks the next move; with flags78 0x20000 (a finishing move)
//   189's first animation, one hit less, step 6 and the opponent step 7; else the move's animation 0 restarted,
//   one hit less, input cleared, step 5 and the opponent to step 4 with state_flags 0x02 cleared.
// - Step 5: at the hit frame (anim_player[ap::HitEnd]) tell the opponent (state_flags 0x04); if he countered (0x02) and
//   this was the last hit without flags78 0x100000, his countering animation; else end the move. From 4 frames
//   before the end read the input (state_flags 0x01). At the end, with hits left, the opponent still in state
//   0x45 and no flags78 0x100000, step 4 (input buffered) or 2, run again this frame; else the meter, the last
//   frame, settle (0x27), clear flags_lo 0x4000000 and pair_slot.
// - Step 6: at the end the meter, the move's animation 0 (mode 1) and state 0x4A.
void state_44_strike_exchange_attacker_body() {
    keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 2.0f, 0x000FFFFE);
    Wrestler *w = g_cur_wrestler;
    // The step is read with lhu and checked unsigned against 7.
    switch ((u16)w->state_step) {
    case 0: {
        wrestler_start_move(g_cur_wrestler, g_cur_slot, 187);
        s16 anim = anim_style(g_cur_wrestler, 0);
        mem_w16(0x800F1CC0u + (u32)((s32)g_cur_slot * 2), (u16)anim);  // move 187, animation 0
        anim = anim_style(g_cur_wrestler, 1);
        mem_w16(A_COMBO_OPEN_DEF_ANIM + (u32)((s32)g_cur_slot * 2), (u16)anim);  // move 187, animation 1
        wrestler_start_move(g_cur_wrestler, g_cur_slot, 188);
        anim = anim_style(g_cur_wrestler, 0);
        mem_w16(0x800F1CD0u + (u32)((s32)g_cur_slot * 2), (u16)anim);  // move 188, animation 0
        anim = anim_style(g_cur_wrestler, 1);
        mem_w16(A_COMBO_STRIKE_DEF_ANIM + (u32)((s32)g_cur_slot * 2), (u16)anim);  // move 188, animation 1
        wrestler_start_move(g_cur_wrestler, g_cur_slot, 189);
        anim = anim_style(g_cur_wrestler, 0);
        mem_w16(0x800F1CE0u + (u32)((s32)g_cur_slot * 2), (u16)anim);  // move 189, animation 0
        anim = anim_style(g_cur_wrestler, 1);
        mem_w16(A_COMBO_FINISH_DEF_ANIM + (u32)((s32)g_cur_slot * 2), (u16)anim);  // move 189, animation 1
        wrestler_set_anim(g_cur_wrestler, mem_s16(0x800F1CC0u + (u32)((s32)g_cur_slot * 2)), 3);
        // The hits left (0x800F1CB8): first the meter (0x800F1CB0) / 10, then overwritten by 9 or 6.
        u32 slot_offset = (u32)((s32)g_cur_slot * 2);
        mem_w16(A_COMBO_HITS_LEFT + slot_offset, (u16)(mem_s16(A_COMBO_METER + slot_offset) / 10));
        if (g_cur_wrestler->flags78 & flags78::FinisherMode)  // SPECIAL at the attempt
            mem_w16(A_COMBO_HITS_LEFT + (u32)((s32)g_cur_slot * 2), 9);
        else
            mem_w16(A_COMBO_HITS_LEFT + (u32)((s32)g_cur_slot * 2), 6);
        mem_w16(A_DPAD_WORD + (u32)((s32)g_cur_slot * 2), 0);  // the combo input word
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 1:
        if (g_cur_wrestler->anim_frames_left == 1)
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 2:
        wrestler_set_anim(g_cur_wrestler, mem_s16(0x800F1CD0u + (u32)((s32)g_cur_slot * 2)), 3);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 3:
        if (strike_combo_input(g_cur_wrestler, g_cur_buttons, g_cur_pressed, g_cur_far,
                               A_DPAD_WORD + (u32)((s32)g_cur_slot * 2)) != 0)
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        strike_combo_meter(g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        // 64-bit flag clear: flags_hi ANDed with -1 (unchanged), flags_lo PairLeader cleared.
        g_cur_wrestler->flags_lo &= (u32)~flags_lo::PairLeader;
        g_cur_wrestler->pair_slot = -1;
        g_cur_opponent->state_step = 3;
        return;
    case 4:
        // 0x800F072C: an s32 angle (Revenge's A_FACING_TO_OPPONENT): face the opponent.
        g_cur_wrestler->facing = mem_s32(A_FACING_TO_OPPONENT);
        strike_combo_next_move(g_cur_wrestler, g_cur_opponent, mem_u16(A_DPAD_WORD + (u32)((s32)g_cur_slot * 2)),
                            mem_s16(A_COMBO_HITS_LEFT + (u32)((s32)g_cur_slot * 2)));
        if (g_cur_wrestler->flags78 & flags78::ExchangeFinish) {  // a finishing move
            wrestler_set_anim(g_cur_wrestler, mem_s16(0x800F1CE0u + (u32)((s32)g_cur_slot * 2)), 3);
            u32 hits_at = A_COMBO_HITS_LEFT + (u32)((s32)g_cur_slot * 2);
            mem_w16(hits_at, (u16)(mem_s16(hits_at) - 1));
            g_cur_wrestler->state_step = 6;
            g_cur_opponent->state_step = 7;
            return;
        }
        {
            s16 anim = anim_style(g_cur_wrestler, 0);
            wrestler_restart_anim(g_cur_wrestler, anim, 3);
        }
        {
            u32 hits_at = A_COMBO_HITS_LEFT + (u32)((s32)g_cur_slot * 2);
            mem_w16(hits_at, (u16)(mem_s16(hits_at) - 1));
        }
        mem_w16(A_DPAD_WORD + (u32)((s32)g_cur_slot * 2), 0);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        g_cur_opponent->state_step = 4;
        g_cur_opponent->state_flags &= 0xFFFD;
        return;
    case 5:
        w = g_cur_wrestler;
        if (w->anim_frame == w->anim_player[ap::HitEnd]) {  // +0x361, lbu: the hit frame
            g_cur_opponent->state_flags |= 0x4;  // the hit lands this frame
            if (g_cur_opponent->state_flags & 0x2) {  // the opponent countered
                if (mem_s16(A_COMBO_HITS_LEFT + (u32)((s32)g_cur_slot * 2)) == 0 &&
                    !(g_cur_wrestler->flags78 & flags78::ExchangeLastBlow)) {
                    s32 anim_mode;
                    // The opponent's move_params[0x17] (+0x38F, next_slot, lbu).
                    if (g_cur_opponent->move_params[0x17] == 0)
                        anim_mode = 2;
                    else
                        anim_mode = 3;
                    s16 anim = anim_style(g_cur_opponent, 1);
                    wrestler_set_anim(g_cur_wrestler, anim, anim_mode);
                }
            } else {
                move_use_count(g_cur_wrestler);
            }
        }
        w = g_cur_wrestler;
        if (!(w->anim_frame < (s32)w->anim_player[4] - 4)) {  // +0x35C frame_count, lbu
            if (strike_combo_input(g_cur_wrestler, g_cur_buttons, g_cur_pressed, g_cur_far,
                                   A_DPAD_WORD + (u32)((s32)g_cur_slot * 2)) != 0)
                g_cur_wrestler->state_flags |= 0x1;  // input buffered
        }
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        if (mem_s16(A_COMBO_HITS_LEFT + (u32)((s32)g_cur_slot * 2)) != 0 &&
            g_cur_opponent->state == state::StrikeExchangeDefender &&  // 0x45
            !(g_cur_wrestler->flags78 & flags78::ExchangeLastBlow)) {
            // Another hit: step 4 with a buffered input, else 2; run again this frame (64-bit or: flags_hi | 0).
            if (g_cur_wrestler->state_flags & 0x1)
                g_cur_wrestler->state_step = 4;
            else
                g_cur_wrestler->state_step = 2;
            g_cur_wrestler->state_flags &= 0xFFFE;
            g_cur_wrestler->flags_lo |= flags_lo::RunAgain;  // rerun the new state now
            return;
        }
        strike_combo_meter(g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        // 64-bit flag clear: flags_hi ANDed with -1 (unchanged), flags_lo PairLeader cleared.
        g_cur_wrestler->flags_lo &= (u32)~flags_lo::PairLeader;
        g_cur_wrestler->pair_slot = -1;
        return;
    case 6:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        strike_combo_meter(g_cur_wrestler);
        {
            s16 anim = anim_style(g_cur_wrestler, 0);
            wrestler_set_anim(g_cur_wrestler, anim, 1);
        }
        wrestler_set_state(g_cur_wrestler, state::ChainMoveAttacker);  // 0x4A
        return;
    default:
        return;
    }
}

// N64 0x800D941C: body of state 0x45, receiving the strike combo (the defender's side). Kept in bounds with
// the opponent (2.0, joints 0xFFFFE) every frame. The animations come from the attacker's per-slot entries
// at 0x800F1CC8 / 0x800F1CD8 / 0x800F1CE8 (s16 per slot, by g_cur_opp_slot).
// Revenge: state_4C_strike_exchange_defender_body (0x800ACC48). What differs:
// - Step 4: strike_combo_counter takes only the pressed buttons; a counter with hits left (or the attacker's
//   flags78 0x100000) plays the move's animation 0 (mode 0) and takes the hit; a counter on the last hit
//   sets state_flags 0x08 and plays the move's animation 0 in mode 2; both go to step 5 (no move statistics
//   or use counts, no move_params byte 0x17 test).
// - Step 5 is pair_scripted_place and falls into step 6; step 6 slides (pair_slide_step) and, when the slide
//   ends with a counter on the last hit, sets the carry-move pair (0x4C / 0x4D); otherwise clears
//   state_flags 0x02 and, at the end of the animation, either goes back to step 2 (hits left, attacker still
//   in 0x44, no flags78 0x100000) or ends with the last frame and wrestler_settle_pose.
// - Step 7 plays the 0x800F1CE8 animation in mode 2 and calls pair_scripted_place; step 8 also slides
//   (pair_slide_step) every frame.
// - Step 0: 0x800F1CC8's animation (mode 3), next step.
// - Step 1: at the end 0x800F1CD8's animation (mode 3), next step.
// - Step 2: replays 0x800F1CD8's animation at its end.
// - Step 3: the last frame and wrestler_settle_pose.
// - Step 4: replays as step 2; strike_combo_counter; when the attacker's hit lands (state_flags 0x04,
//   cleared): countered (0x02) as above; not countered: the hit, and when move_aftermath_check takes over,
//   clear flags_lo 0x800000 and stop, else the attacker's move animation 1, next step. Then flags_lo
//   0x1000000 (run the state again this frame).
// - Steps 5-6 as above.
// - Step 7: clears flags_lo 0x3C0000, 0x800F1CE8's animation (mode 2), pair_scripted_place, next step.
// - Step 8: strike_combo_reversal, the slide; at the end the attacker's move animation 1 (mode 1) and
//   state 0x4B.
void state_45_strike_exchange_defender_body() {
    keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 2.0f, 0x000FFFFE);
    // lhu state_step, below 9 unsigned (jump table 0x800E901C).
    switch ((u16)g_cur_wrestler->state_step) {
    case 0:
        // 0x800F1CC8: s16 per slot, the combo's opening animation for the receiver (Revenge 0x800EB430).
        wrestler_set_anim(g_cur_wrestler, mem_s16(A_COMBO_OPEN_DEF_ANIM + 2u * (u32)(s32)g_cur_opp_slot), 3);
        g_cur_wrestler->state_step++;
        break;
    case 1:
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        // 0x800F1CD8: s16 per slot, the receiver's per-hit animation (Revenge 0x800EB440).
        wrestler_set_anim(g_cur_wrestler, mem_s16(A_COMBO_STRIKE_DEF_ANIM + 2u * (u32)(s32)g_cur_opp_slot), 3);
        g_cur_wrestler->state_step++;
        break;
    case 2:
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        wrestler_restart_anim(g_cur_wrestler, mem_s16(A_COMBO_STRIKE_DEF_ANIM + 2u * (u32)(s32)g_cur_opp_slot), 3);
        break;
    case 3:
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        break;
    case 4:
        if (g_cur_wrestler->anim_frames_left <= 0)
            wrestler_restart_anim(g_cur_wrestler, mem_s16(A_COMBO_STRIKE_DEF_ANIM + 2u * (u32)(s32)g_cur_opp_slot), 3);
        strike_combo_counter(g_cur_opponent, g_cur_wrestler, g_cur_pressed);
        if (!(g_cur_wrestler->state_flags & 0x4))  // the attacker's hit has not landed yet
            break;
        g_cur_wrestler->state_flags &= 0xFFFB;
        if (g_cur_wrestler->state_flags & 0x2) {  // countered
            // 0x800F1CB8: s16 per slot, the combo hits left (Revenge 0x800EB420).
            if (mem_s16(A_COMBO_HITS_LEFT + 2u * (u32)(s32)g_cur_opp_slot) != 0 ||
                (g_cur_opponent->flags78 & flags78::ExchangeLastBlow)) {
                s16 anim = anim_style(g_cur_wrestler, 0);
                wrestler_restart_anim(g_cur_wrestler, anim, 0);
                apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_opponent);
            } else {
                g_cur_wrestler->state_flags |= 0x8;  // countered the last hit: carry move after the slide
                s16 anim = anim_style(g_cur_wrestler, 0);
                wrestler_restart_anim(g_cur_wrestler, anim, 2);
            }
            g_cur_wrestler->state_step++;
        } else {
            apply_damage(g_cur_opponent, g_cur_opponent, g_cur_wrestler);
            if (move_aftermath_check(g_cur_opponent, g_cur_wrestler, 0) != 0) {
                // 64-bit clear: the flags_hi half of the mask is all ones.
                g_cur_wrestler->flags_lo &= (u32)~flags_lo::FromBehind;
                return;
            }
            s16 anim = anim_style(g_cur_opponent, 1);
            wrestler_restart_anim(g_cur_wrestler, anim, 0);
            g_cur_wrestler->state_step++;
        }
        // 64-bit or: the flags_hi half is 0.
        g_cur_wrestler->flags_lo |= flags_lo::RunAgain;  // rerun the state this frame
        break;
    case 5:
        pair_scripted_place(g_cur_wrestler, g_cur_opponent);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 6:
        if (pair_slide_step(g_cur_wrestler, nullptr) != 0) {
            if ((g_cur_wrestler->state_flags & 0x2) &&
                mem_s16(A_COMBO_HITS_LEFT + 2u * (u32)(s32)g_cur_opp_slot) == 0 &&
                !(g_cur_opponent->flags78 & flags78::ExchangeLastBlow)) {
                // Countered the last hit: the pair goes into the carry move.
                wrestler_set_state(g_cur_wrestler, state::CarryMoveAttacker);  // 0x4C
                wrestler_set_state(g_cur_opponent, state::CarryMoveDefender);  // 0x4D
                // 64-bit or / clear: the other half of each mask leaves flags_hi as it is.
                g_cur_wrestler->flags_lo |= flags_lo::PairLeader;
                g_cur_opponent->flags_lo &= (u32)~flags_lo::PairLeader;
                g_cur_wrestler->pair_slot = g_cur_opp_slot;
                g_cur_opponent->pair_slot = -1;
                g_cur_opponent->pair_other = g_cur_slot;
                return;
            }
            g_cur_wrestler->state_flags &= 0xFFFD;
        }
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        if (mem_s16(A_COMBO_HITS_LEFT + 2u * (u32)(s32)g_cur_opp_slot) != 0 &&
            g_cur_opponent->state == state::StrikeExchangeAttacker &&  // 0x44
            !(g_cur_opponent->flags78 & flags78::ExchangeLastBlow)) {
            // Another hit coming: back to step 2, run again this frame.
            wrestler_set_anim(g_cur_wrestler, mem_s16(A_COMBO_STRIKE_DEF_ANIM + 2u * (u32)(s32)g_cur_opp_slot), 3);
            g_cur_wrestler->state_step = 2;
            g_cur_wrestler->flags_lo |= flags_lo::RunAgain;  // rerun the state this frame (64-bit or, flags_hi | 0)
            break;
        }
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        break;
    case 7:
        // 64-bit clear: the flags_hi half of the mask is all ones.
        g_cur_wrestler->flags_lo &= (u32)~flags_lo::ReversalState;
        // 0x800F1CE8: s16 per slot, the receiver's finishing animation (Revenge 0x800EB450).
        wrestler_set_anim(g_cur_wrestler, mem_s16(A_COMBO_FINISH_DEF_ANIM + 2u * (u32)(s32)g_cur_opp_slot), 2);
        pair_scripted_place(g_cur_wrestler, g_cur_opponent);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 8:
        strike_combo_reversal(g_cur_opponent, g_cur_wrestler, g_cur_pressed);
        pair_slide_step(g_cur_wrestler, nullptr);  // result not used
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        {
            s16 anim = anim_style(g_cur_opponent, 1);
            wrestler_set_anim(g_cur_wrestler, anim, 1);
        }
        wrestler_set_state(g_cur_wrestler, state::ChainMoveDefender);  // 0x4B
        break;
    default:
        break;
    }
}

// N64 0x800D9F68: the receiver's counter during a strike combo.
// - Needs: the two frames before the attacker's hit frame (anim_player[ap::HitEnd]) and a move with flag 0x01.
// - Debug (g_debug_flags bit 0): Z held on the receiver's pad (indexed by its slot) counts as R pressed.
// - Then R pressed, and a 250 chance against an attacker with flags78 0x01.
// - Sets the receiver's state_flags 0x02 and the counter move, in the attacker's slot: the attacker's
//   move_num + 1 while hits are left (0x800F1CB8) or with his flags78 0x100000, else move_anim_offset - 2.
// Revenge: strike_combo_counter (0x800AD454). What differs: three parameters (no held buttons); no test of
// the receiver's flags_lo; the debug Z press; the chance test is on the attacker's flags78 0x01 (Revenge's
// flags78 FinisherMode) and the last-blow bit is flags78 0x100000.
void strike_combo_counter(Wrestler *att, Wrestler *def, u16 pressed) {
    s32 hit_frame = att->anim_player[ap::HitEnd];  // +0x361, lbu
    if (att->anim_frame < hit_frame - 2)
        return;
    if (!(att->anim_frame < hit_frame))
        return;
    if (!(att->move & move_flags::Reversible))
        return;
    // Debug: Z held on the receiver's pad (g_pads[slot].held, the slot used as the pad index) presses R.
    if ((mem_u16(A_DEBUG_FLAGS) & debug_flags::Shortcuts) && (mem_u16(A_PADS + 12u * (u32)(s32)def->slot + 4) & btn::Z))
        pressed = btn::R;
    if (!(pressed & btn::R))
        return;
    if (att->flags78 & flags78::FinisherMode) {  // SPECIAL at the attempt
        if (chance_check(250) == 0)
            return;
    }
    def->state_flags |= 0x2;
    // 0x800F1CB8: s16 per slot, the combo hits left (Revenge 0x800EB420).
    if (mem_s16(A_COMBO_HITS_LEFT + 2u * (u32)(s32)att->slot) != 0 || (att->flags78 & flags78::ExchangeLastBlow)) {
        wrestler_start_move(def, att->slot, (s16)(att->move_num + 1));
        return;
    }
    s16 variant = move_anim_offset(att, def);
    wrestler_start_move(def, att->slot, (s16)(variant - 2));
}

// N64 0x800DA118: the receiver's reversal of the combo's last move.
// - Needs a move with flag 0x01, and not an attacker with flags_lo 0x1000 against a receiver without it.
// - Debug (g_debug_flags bit 0): Z held on the receiver's pad sets flags_lo 0x80000 and the reversal move,
//   without the other tests (they still run after it).
// - Once only (flags_lo 0x200000) and A / B / L / R pressed: chance_roll(kind 1) passing sets flags_lo
//   0x80000 and the reversal move in the attacker's slot; flags_lo 0x200000 is set after any try.
// Revenge: strike_combo_reversal (0x800AD574). What differs: no move 0x3A / 0x3C test and no test of the
// receiver's flags_lo noncombatant bits; the debug Z path; chance_roll gets no opponent (0); the reversal
// move is move_anim_offset itself.
void strike_combo_reversal(Wrestler *att, Wrestler *def, u16 pressed) {
    if (!(att->move & move_flags::Reversible))
        return;
    // 64-bit tests: the flags_hi halves are masked with 0.
    if (!(def->flags_lo & flags_lo::Special) && (att->flags_lo & flags_lo::Special))  // only the attacker SPECIAL
        return;
    if ((mem_u16(A_DEBUG_FLAGS) & debug_flags::Shortcuts) && (mem_u16(A_PADS + 12u * (u32)(s32)def->slot + 4) & btn::Z)) {
        def->flags_lo |= flags_lo::MoveReversal;  // (64-bit or: flags_hi | 0)
        s16 variant = move_anim_offset(att, def);
        wrestler_start_move(def, att->slot, variant);
    }
    if (def->flags_lo & flags_lo::ReversalTried)
        return;
    if (!(pressed & (btn::A | btn::B | btn::L | btn::R)))  // 0xC030
        return;
    if (chance_roll(def, nullptr, 1) != 0) {
        def->flags_lo |= flags_lo::MoveReversal;  // (64-bit or: flags_hi | 0)
        s16 variant = move_anim_offset(att, def);
        wrestler_start_move(def, att->slot, variant);
    }
    def->flags_lo |= flags_lo::ReversalTried;  // (64-bit or: flags_hi | 0)
}

// N64 0x800DA300: sets the slot's combo meter (s16 per slot at 0x800F1CB0) to 10 x its combo hits left
// (0x800F1CB8), at least 30.
// Revenge: strike_combo_meter (0x800AD6D0). No difference found.
void strike_combo_meter(Wrestler *w) {
    // 0x800F1CB8: combo hits left (Revenge 0x800EB420); 0x800F1CB0: the 30-200 meter (Revenge 0x800F9B78).
    s16 hits = mem_s16(A_COMBO_HITS_LEFT + 2u * (u32)(s32)w->slot);
    mem_w16(A_COMBO_METER + 2u * (u32)(s32)w->slot, (u16)(hits * 10));
    if (mem_s16(A_COMBO_METER + 2u * (u32)(s32)w->slot) < 30)
        mem_w16(A_COMBO_METER + 2u * (u32)(s32)w->slot, 30);
}

// N64 0x800DB5B0: body of state 0x64 (hold for partner): holds the opponent for the partner to hit.
// - Step 0 (every frame of it): flags_hi 0x04, animation 3374 (flags78 0x2000) or 3394 (mode 0). At its end
//   stores the distance to the opponent for this slot (0x800F1D10), animation 3376 or 3396 (mode 0), next
//   step.
// - Step 1: flags_hi 0x800. If the opponent left state 0x65: drops flags_lo 0x4000000, pair_slot -1, next
//   step. Else hold_for_partner_walk; a press of R or a decided match sets state_flags 0x01; with
//   state_flags 0x03 set: state_flags 0x04, flags_lo 0x1000000, next step.
// - Step 2: animation 3378 (flags78 0x2000), else 3398 (opponent in 0x65 and state_flags 0x01) or 3400,
//   mode 0, next step; step 3 runs in the same frame.
// - Step 3: flags_hi 0x04, keeps in the ring; at the animation's end the last frame, state 0x27 at once,
//   drops flags_lo 0x4000000 and pair_slot -1.
// Revenge: state_72_rear_lift_attacker_body (0x800C86C8). What differs:
// - Revenge's steps 0 and 1 are one step here (the first animation is set again every frame of step 0,
//   mode 0 not 2).
// - flags_hi 0x800 is set in step 1 whatever flags78.
// - The decided-match test reads g_match_flags 0x40 directly.
// - At the end the state is set before the unpairing, and the settle state is 0x27.
void state_64_rear_lift_attacker_body() {
    // lh state_step, compared with 0-3.
    switch (g_cur_wrestler->state_step) {
    case 0: {
        g_cur_wrestler->flags_hi |= flags_hi::Busy;  // 64-bit or, flags_lo | 0
        s16 anim = (g_cur_wrestler->flags78 & flags78::FromApron) ? 3374 : 3394;
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        // 0x800F1D10: f32 per slot, the hold distance (Revenge 0x800EB540).
        f32 dist = vec_xz_dist_angle(&g_cur_wrestler->pos, &g_cur_opponent->pos, nullptr);
        mem_wf32(0x800F1D10u + 4u * (u32)(s32)g_cur_slot, dist);
        anim = (g_cur_wrestler->flags78 & flags78::FromApron) ? 3376 : 3396;
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        g_cur_wrestler->state_step++;
        break;
    }
    case 1:
        g_cur_wrestler->flags_hi |= flags_hi::InHold;  // 64-bit or, flags_lo | 0
        if (g_cur_opponent->state != state::RearLiftDefender) {  // 0x65
            // 64-bit clear: the flags_hi half of the mask is all ones.
            g_cur_wrestler->flags_lo &= (u32)~flags_lo::PairLeader;  // drop pair leader
            g_cur_wrestler->pair_slot = -1;
            g_cur_wrestler->state_step++;
            return;
        }
        // The distance is passed as raw bits in a3 (lw).
        hold_for_partner_walk(g_cur_wrestler, g_cur_opponent, g_cur_buttons,
                              mem_f32(0x800F1D10u + 4u * (u32)(s32)g_cur_slot));
        if ((g_cur_pressed & btn::R) || (mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver))  // R, or the winner decided
            g_cur_wrestler->state_flags |= 0x1;
        if (g_cur_wrestler->state_flags & 0x3) {
            g_cur_wrestler->state_flags |= 0x4;
            g_cur_wrestler->flags_lo |= flags_lo::RunAgain;  // rerun the state this frame (64-bit or, flags_hi | 0)
            g_cur_wrestler->state_step++;
        }
        break;
    case 2: {
        s16 anim;
        if (g_cur_wrestler->flags78 & flags78::FromApron)
            anim = 3378;
        else if (g_cur_opponent->state == state::RearLiftDefender)  // 0x65
            anim = (g_cur_wrestler->state_flags & 0x1) ? 3398 : 3400;
        else
            anim = 3400;
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        g_cur_wrestler->state_step++;
    }
        [[fallthrough]];
    case 3:
        g_cur_wrestler->flags_hi |= flags_hi::Busy;  // 64-bit or, flags_lo | 0
        keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 2);
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        g_cur_wrestler->flags_lo &= (u32)~flags_lo::PairLeader;  // drop pair leader (64-bit clear, flags_hi & -1)
        g_cur_wrestler->pair_slot = -1;
        break;
    default:
        break;
    }
}

// N64 0x800DC4E0: the carrier of the carry pair (state 0x66): picks the opponent up, walks with it
// (carry_walk) and puts it down, drops it, or ends in one of the endings the carried wrestler signals
// through the carrier's state_flags.
// - Step 0: the carried slot (0x800F1D20[slot]) = the opponent's slot; chance_roll(12) passes: 3404, next
//   step; fails: state_flags 0x08, 3418, step 6 (mode 3).
// - Step 1: follows the opponent; at the end 3406 (mode 1), next step.
// - Step 2: flags_hi 0x800, carry_walk with the opponent. R pressed or the match decided: state_flags 0x01,
//   3408, next step. Else by state_flags: 0x10: 3416 / 3414 (flags_lo 0x800000 set / clear), step 4; 0x04:
//   3410, step 5; 0x02: the opponent's move animation 1 (all mode 1).
// - Steps 3 / 4: follow / stay in bounds; at the end the last frame, state 0x27 at once, unpair.
// - Step 5: follows the carried record; at the end apply_damage(rec_c, rec_c, self), the last frame,
//   wrestler_settle_pose, unpair.
// - Step 6: follows the opponent; at the end wrestler_set_generic_move(37), apply_damage(self, opponent, self),
//   the last frame, wrestler_settle_pose, unpair.
// Revenge: state_74_carry_attacker_body (0x800C9014). What differs:
// - Chance kind 12 (11).
// - Step 1 does not clear state_flags 0x14.
// - Step 2 always walks first (carry_walk with the opponent, not the carried record) and has no
//   state_flags 0x01 test before the R press; the decided-match test reads g_match_flags 0x40.
// - The unpairing comes after the state change in steps 3 / 4.
void state_66_carry_attacker_body() {
    // lhu state_step, below 7 unsigned (jump table 0x800E9080).
    switch ((u16)g_cur_wrestler->state_step) {
    case 0: {
        // 0x800F1D20: s8 per slot, the slot of the wrestler being carried (Revenge 0x800EB550).
        mem_w8(0x800F1D20u + (u32)(s32)g_cur_slot, (u8)g_cur_opp_slot);
        s16 anim;
        if (chance_roll(g_cur_wrestler, g_cur_opponent, 12) != 0) {
            anim = 3404;
            g_cur_wrestler->state_step++;
        } else {
            g_cur_wrestler->state_flags |= 0x8;  // the lift failed
            anim = 3418;
            g_cur_wrestler->state_step = 6;
        }
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        break;
    }
    case 1:
        pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 4.0f, 0, 0x000FFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        wrestler_set_anim(g_cur_wrestler, 3406, 1);
        g_cur_wrestler->state_step++;
        break;
    case 2:
        g_cur_wrestler->flags_hi |= flags_hi::InHold;  // 64-bit or, flags_lo | 0
        carry_walk(g_cur_wrestler, g_cur_opponent, g_cur_buttons);
        if ((g_cur_pressed & btn::R) || (mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver)) {  // R, or the winner decided
            g_cur_wrestler->state_flags |= 0x1;
            wrestler_set_anim(g_cur_wrestler, 3408, 1);  // put down
            g_cur_wrestler->state_step++;
            return;
        }
        if (g_cur_wrestler->state_flags & 0x10) {
            // 64-bit test: the flags_hi half is masked with 0.
            s16 anim = (g_cur_wrestler->flags_lo & flags_lo::FromBehind) ? 3416 : 3414;
            wrestler_set_anim(g_cur_wrestler, anim, 1);
            g_cur_wrestler->state_step = 4;
            return;
        }
        if (g_cur_wrestler->state_flags & 0x4) {
            wrestler_set_anim(g_cur_wrestler, 3410, 1);
            g_cur_wrestler->state_step = 5;
            return;
        }
        if (g_cur_wrestler->state_flags & 0x2) {
            s16 anim = anim_style(g_cur_opponent, 1);
            wrestler_set_anim(g_cur_wrestler, anim, 1);
            return;
        }
        break;
    case 3:
        pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 4.0f, 0, 0x000FFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        g_cur_wrestler->flags_lo &= (u32)~flags_lo::PairLeader;  // drop pair leader (64-bit clear, flags_hi & -1)
        g_cur_wrestler->pair_slot = -1;
        break;
    case 4:
        keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 2);
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        g_cur_wrestler->flags_lo &= (u32)~flags_lo::PairLeader;  // drop pair leader (64-bit clear, flags_hi & -1)
        g_cur_wrestler->pair_slot = -1;
        break;
    case 5: {
        s32 carried = mem_s8(0x800F1D20u + (u32)(s32)g_cur_slot);
        // The original does not check the carried slot.
        if ((u32)carried >= 4) WT_UNDECOMPILED("state_66_carry_attacker_body: carried slot out of range");
        pair_follow(g_cur_wrestler, &g_wrestlers[carried], nullptr, 4.0f, 0, 0x000FFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        apply_damage(g_cur_rec_c, g_cur_rec_c, g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        g_cur_wrestler->flags_lo &= (u32)~flags_lo::PairLeader;  // drop pair leader (64-bit clear, flags_hi & -1)
        g_cur_wrestler->pair_slot = -1;
        break;
    }
    case 6:
        pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 4.0f, 0, 0x000FFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        wrestler_set_generic_move(g_cur_wrestler, 37);  // generic move 37
        apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        g_cur_wrestler->flags_lo &= (u32)~flags_lo::PairLeader;  // drop pair leader (64-bit clear, flags_hi & -1)
        g_cur_wrestler->pair_slot = -1;
        break;
    default:
        break;
    }
}

// N64 0x800DCB80: the body of state 0x67, the one being carried: follows the carrier, mashes to get
// free, and reacts to what the carrier signals through its state_flags.
// Revenge: state_75_carry_defender_body (0x800C94CC). What differs:
// - Animations 3405-3419 (Revenge's 4289-4305); the escape time comes from escape_time(kind 6).
// - Step 2 sets flags_hi 0x800 (not Revenge's Held bit) and nothing in flags_lo; the carrier's 0x10 picks
//   3417 by own flags_lo 0x800000; the 0x02 swap to states 0x4C / 0x4D counts no move statistics.
// - When the mashing succeeds, g_cur_far (not Revenge's 0x800FAF78 byte) only clears escape, and there is
//   no Noncombatant branch: always the carrier's state_flags 0x02 and the move in slot 114 (Revenge: 143).
// - Step 4 ends with wrestler_settle_pose; steps 3 / 5 / 6 end in state 0x27.
// - Step 0: the carrier's state_flags 0x08 (escaped at the pick-up): 3419, step 6; else 3405, step 1 (mode 3).
// - Step 1: at the end 3407 (mode 1), escape = escape_time(6), mash_count(self, 0, 0), step 2.
// - Step 2: flags_hi 0x800, follows the carrier. By the carrier's state_flags: 0x01: 3409, step 3; 0x10:
//   3417 / 3415 (own flags_lo 0x800000), step 4; 0x04: 3411, step 5; 0x02: the move animation 0, states
//   0x4C / 0x4D the other way round (self takes the carrier); otherwise recover_tick: free with g_cur_far
//   set clears escape; else the carrier's state_flags 0x02 and the move in slot 114.
// - Step 4: stays in bounds; at the end opponent = slot_d, apply_damage(rec_c, rec_c, self), the frame,
//   wrestler_settle_pose, move_aftermath_check(rec_c, self, 2).
// - Steps 3 / 5 / 6: follow the carrier; at the end the frame and state 0x27.
void state_67_carry_defender_body() {
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    switch ((u16)w->state_step) {  // lhu: a negative step is out of the table
    case 0: {
        s16 anim;
        if (o->state_flags & 0x8) {  // the carrier: escaped at the pick-up
            anim = 3419;
            w->state_step = 6;
        } else {
            anim = 3405;
            w->state_step++;
        }
        wrestler_set_anim(w, anim, 3);
        return;
    }
    case 1:
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, 3407, 1);
        w->escape = escape_time(w, o, 6);
        mash_count(w, 0, 0);
        w->state_step++;
        return;
    case 2: {
        w->flags_hi |= flags_hi::InHold;  // held (pins and holds set it on both: the partner may come in to save)
        // (the 64-bit OR leaves flags_lo as is)
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        if (o->state_flags & 0x1) {
            wrestler_set_anim(w, 3409, 1);
            w->state_step++;
            return;
        }
        if (o->state_flags & 0x10) {
            s16 anim;
            if (w->flags_lo & flags_lo::FromBehind)  // (Revenge's FromBehind test sits here)
                anim = 3417;
            else
                anim = 3415;
            wrestler_set_anim(w, anim, 1);
            w->state_step = 4;
            return;
        }
        if (o->state_flags & 0x4) {
            wrestler_set_anim(w, 3411, 1);
            w->state_step = 5;
            return;
        }
        if (o->state_flags & 0x2) {
            s16 anim = anim_style(w, 0);
            wrestler_set_anim(w, anim, 1);
            wrestler_set_state(w, state::CarryMoveAttacker);  // 0x4C
            wrestler_set_state(g_cur_opponent, state::CarryMoveDefender);  // 0x4D
            w->flags_lo |= flags_lo::PairLeader;  // the one that drives the pair
            // (the 64-bit AND keeps the opponent's flags_hi as is)
            g_cur_opponent->flags_lo &= (u32)~flags_lo::PairLeader;  // not the pair leader
            w->pair_slot = g_cur_opp_slot;
            g_cur_opponent->pair_slot = -1;
            g_cur_opponent->pair_other = g_cur_slot;
            g_cur_opponent->opponent = g_cur_slot;
            return;
        }
        if (recover_tick(w, g_cur_pressed) == 0)
            return;
        if (g_cur_far != 0) {  // ? g_input_far (0x800F16B1) where Revenge reads its 0x800FAF78 byte
            w->escape = 0;
            return;
        }
        o->state_flags |= 0x2;  // tell the carrier: escaped
        wrestler_start_move(w, g_cur_slot, 114);
        return;
    }
    case 3:
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        return;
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
    case 5:
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        return;
    case 6:
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        return;
    default:
        return;
    }
}

// N64 0x800DD368: tag, the illegal man: whether it should go back to the apron. Returns 1 when
// flags_hi 0x20000 (out of place too long) is set after setting flags_hi 0x10000 (out of place).
// Revenge: stand_flags_update (0x800D8F44). What differs:
// - Only 0x10000 is cleared when allowed (Revenge clears two bits).
// - The turnbuckle test is state 9 at step 4 or later.
// - The team's two zones are the s16 pair at 0x800E7AD0 + 4 when slot bit 1 is set (the second team),
//   else + 0.
// - A wrestler that may act (wrestler_may_act): flags_hi 0x10000 cleared, returns 0.
// - State 9 (turnbuckle) at step 4 or later: flags_hi |= 0x10000, returns flags_hi 0x20000.
// - On the apron (flags_lo 0x08) in one of the team's two zones: flags_hi 0x10000 cleared, returns 0;
//   in another zone: flags_hi |= 0x10000, returns flags_hi 0x20000.
// - Otherwise flags_hi |= 0x10000, returns flags_hi 0x20000.
s32 stand_flags_update(Wrestler *w) {
    if (wrestler_may_act(w)) {
        w->flags_hi &= (u32)~flags_hi::OutOfPlace;  // no longer out of place
        return 0;
    }
    if (w->state == state::TurnbucklePerch && w->state_step >= 4) {
        w->flags_hi |= flags_hi::OutOfPlace;
        return (w->flags_hi & flags_hi::OutOfPlaceTooLong) ? 1 : 0;
    }
    if (w->flags_lo & flags_lo::OnApron) {
        s16 team = (w->slot & 2) ? 1 : 0;
        u32 zones = 0x800E7AD0 + (u32)(team * 4);  // s16[2][2]: each team's two apron zones
        if (mem_s16(zones) == w->ring_zone || mem_s16(zones + 2) == w->ring_zone) {
            w->flags_hi &= (u32)~flags_hi::OutOfPlace;
            return 0;
        }
        w->flags_hi |= flags_hi::OutOfPlace;
        return (w->flags_hi & flags_hi::OutOfPlaceTooLong) ? 1 : 0;
    }
    w->flags_hi |= flags_hi::OutOfPlace;
    return (w->flags_hi & flags_hi::OutOfPlaceTooLong) ? 1 : 0;
}

// N64 0x800DDF9C: C-up: tries a tag between w and its partner (+0x344); on success calls tag_exchange and
// returns 1. Only in a team match (g_match_type 0x200) without rule 0x40 (no tagging needed), and when
// the partner is another slot.
// Revenge: tag_try_partner (0x800D9944). Another structure:
// - World Tour tests the partner's state (1, or 0x73 reaching early / late, or the turnbuckle at step 4),
//   on_own_corner, the facing quarter (0 for team B, 2 for team A) and nearest_corner instead of
//   Revenge's frame_flags2 bits and button tables.
// - It takes no buttons; the reach test is tag_reach(zone, w, partner).
// - There is a third path for w itself on the turnbuckle.
// - A: w in the ring (flags_lo 4) and legal (flags_lo 2), the partner standing (1) or reaching (0x73)
//   before step 2, the partner on its own corner, w's +0x34 equal to the partner's ring_zone and
//   tag_reach(w's +0x34, w, partner): tag_exchange(w, partner, 0).
// - B: the same w, the partner on the turnbuckle (9) at step 4 or reaching (0x73) from step 2, facing
//   its corner (dir 0 for team A, flags_lo TeamA; 2 for team B) and nearest_corner(w, 0, 3) that dir:
//   tag_exchange(w, partner, 1).
// - C: w on the turnbuckle and not legal, the partner standing in the ring, w facing its corner and
//   nearest_corner(partner, 0, 3) that dir: tag_exchange(w, partner, 1).
// - D: otherwise w on the apron and not legal, the partner standing in the ring, w on its own corner
//   and tag_reach(w's ring_zone, w, partner): tag_exchange(w, partner, 0).
s32 tag_try_partner(Wrestler *w) {
    if (!(mem_u16(A_MATCH_TYPE) & match_type::Tag))  // two teams
        return 0;
    if (mem_u16(A_MATCH_RULES) & match_rules::NoTag)  // no tagging needed
        return 0;
    if (w->partner == w->slot)
        return 0;
    if ((u32)(s32)w->partner >= 4)
        WT_UNDECOMPILED("partner slot out of range");  // the original does not check
    Wrestler *partner = &g_wrestlers[w->partner];

    // A: the partner standing (or reaching early) at its corner.
    if ((w->flags_lo & flags_lo::InRing) && (w->flags_lo & flags_lo::Legal)) {
        if (partner->state == state::Standing ||
            (partner->state == state::ApronPartnerWaiting && partner->state_step < 2)) {
            // ? w's +0x34 (dir, 0..3 in types.h) compared with the partner's ring_zone (+0x32)
            if (on_own_corner(partner) && w->dir == partner->ring_zone && tag_reach(w->dir, w, partner)) {
                tag_exchange(w, partner, 0);
                return 1;
            }
        }
    }
    // B: the partner on the turnbuckle or reaching from it.
    if ((w->flags_lo & flags_lo::InRing) && (w->flags_lo & flags_lo::Legal)) {
        if ((partner->state == state::TurnbucklePerch && partner->state_step == 4) ||
            (partner->state == state::ApronPartnerWaiting && partner->state_step >= 2)) {
            // team A's corner is FarRight, team B's NearLeft
            if (((w->flags_lo & flags_lo::TeamA) && partner->dir == ring_corner::FarRight) ||
                (!(w->flags_lo & flags_lo::TeamA) && partner->dir == ring_corner::NearLeft)) {
                if (nearest_corner(w, nullptr, 3) == partner->dir) {
                    tag_exchange(w, partner, 1);
                    return 1;
                }
            }
        }
    }
    if (w->state == state::TurnbucklePerch && !(w->flags_lo & flags_lo::Legal)) {
        // C: w on the turnbuckle, not legal.
        if (partner->state == state::Standing && (partner->flags_lo & flags_lo::InRing)) {
            if (((w->flags_lo & flags_lo::TeamA) && w->dir == ring_corner::FarRight) ||
                (!(w->flags_lo & flags_lo::TeamA) && w->dir == ring_corner::NearLeft)) {
                if (nearest_corner(partner, nullptr, 3) == w->dir) {
                    tag_exchange(w, partner, 1);
                    return 1;
                }
            }
        }
        return 0;
    }
    // D: w on the apron, not legal.
    if (!(w->flags_lo & flags_lo::OnApron))
        return 0;
    if (w->flags_lo & flags_lo::Legal)
        return 0;
    if (partner->state != state::Standing)
        return 0;
    if (!(partner->flags_lo & flags_lo::InRing))
        return 0;
    if (!on_own_corner(w))
        return 0;
    if (!tag_reach(w->ring_zone, w, partner))
        return 0;
    tag_exchange(w, partner, 0);
    return 1;
}

// N64 0x800DEB40: the body of state 0x72 (tagging out): the leaving man is placed beside its partner
// (+0x344), slides, and settles when the animation ends.
// Revenge: state_80_tag_out_body (0x800DA2D8). Animation 3347 (Revenge's 4234); no weapon release; the
// end state is 0x27.
// - Steps 0 / 2: animation 3347 (mode 2), pair_scripted_place with the partner, next step.
// - Steps 1 / 3: pair_slide_step alone; at the end of the animation the last frame is applied and the
//   wrestler settles (0x27).
void state_72_tag_out_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
    case 2: {
        wrestler_set_anim(w, 3347, 2);
        s8 partner = w->partner;  // lb +0x344
        if ((u32)(s32)partner >= 4)
            WT_UNDECOMPILED("partner slot out of range");  // the original does not check
        pair_scripted_place(w, &g_wrestlers[partner]);
        w->state_step++;
        return;
    }
    case 1:
    case 3:
        pair_slide_step(w, nullptr);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        return;
    default:
        return;
    }
}

// N64 0x800DF298: a weighted pick of the CPU's next mode.
// Revenge: ai_pick_mode_weighted (0x800ADA38). Sets the mode through ai_set_mode (Revenge inlines it),
// then ORs the entry's flags into the AI flags.
// - The table in RDRAM: 6-byte entries (s16 threshold, s16 mode, u16 AI flags), ended by threshold -1.
// - Walks to the first entry whose threshold is not below a rand_pool_next roll (or the -1 entry).
void ai_pick_mode_weighted(u32 table) {
    s16 roll = rand_pool_next();
    if (mem_s16(table) != -1) {
        do {
            if (!(mem_s16(table) < roll))
                break;
            table += 6;
        } while (mem_s16(table) != -1);
    }
    ai_set_mode(mem_s16(table + 2));
    g_ai_cur_block->flags |= mem_u16(table + 4);
}

// N64 0x800DF4A8: the ring quarter of a wrestler from the signs of its point_120 x and z: x > 0 and
// z > 0: 0; x > 0 only: 1; neither: 2; z > 0 only: 3 (the comparisons are 0 < value, so 0 and NaN count
// as not above).
// Revenge: ring_quadrant (0x800ADAE4). No difference found (the result is an s16 here).
s16 ring_quadrant(Wrestler *w) {
    s16 quarter;
    if (0.0f < w->point_120.x) {
        if (0.0f < w->point_120.z)
            quarter = 0;
        else
            quarter = 1;
    } else {
        if (0.0f < w->point_120.z)
            quarter = 3;
        else
            quarter = 2;
    }
    return quarter;
}

// N64 0x800DF9E8: AI mode 0: ai_choose_mode.
// Revenge: ai_mode_0_think (0x800AE1B8). No difference found (Revenge's callee is ai_choose_mode).
void ai_mode_0_think() {
    ai_choose_mode();
}

// N64 0x800DFBC0: AI mode 2: a grapple attempt by A that hands over to mode 1 (engage) at its step 1.
// Revenge: ai_mode_2_grapple_approach (0x800AE37C). The modes are set through ai_set_mode (Revenge
// inlines it); the states are 1, 0x27 and 0x3D.
// - Step 0: holds A, step 1.
// - Step 1: standing (1) or settling (0x27): mode 1 at step 1; in the grapple attempt (0x3D): holds A;
//   anything else: mode 0.
void ai_mode_2_grapple_approach() {
    switch (g_ai_cur_block->step) {
    case 0:
        g_ai_cur_block->held = btn::A;
        g_ai_cur_block->step++;
        return;
    case 1:
        switch (g_ai_self->state) {
        case state::Standing:
        case state::SettleAfterAnimation:  // 0x27
            ai_set_mode(ai_mode::EngageNearbyOpponent);
            g_ai_cur_block->step = 1;
            return;
        case state::GrappleAttempt:  // 0x3D
            g_ai_cur_block->held = btn::A;
            return;
        default:
            ai_set_mode(ai_mode::Think);
            return;
        }
    default:
        return;
    }
}

// N64 0x800E007C: AI mode 5: holds C-down while the opponent has flags_lo 0x10000 (lying for the pin),
// else mode 0.
// Revenge: ai_mode_5_pin (0x800AE75C). Another body: no steps; Revenge holds L for one frame, then mode 0.
void ai_mode_5_pin() {
    if (g_ai_opp->flags_lo & flags_lo::Down)  // the opponent lying (ai.md: the pin)
        g_ai_cur_block->held = btn::CDown;
    else
        ai_set_mode(ai_mode::Think);
}

// N64 0x800E00E0: AI mode 6: holds B through a strike, with the d-pad (0x0F00) added by the learned
// hit frames or on a roll.
// Revenge: ai_mode_6_strong_strike (0x800AE7C8). The states are 0x1D (hold B) and 0x1E (wait); the
// learned frames are g_strike_learn's first two records (s16 +0x04 and +0x0C, 64 bytes per slot); the
// d-pad is ORed into the held word; mode 0 through ai_set_mode.
// - Step 0: holds B, step 1.
// - Step 1, in the strike (0x1D): holds B.
//   - With AI flag 0x02: record 1's hit frame below record 0's: the d-pad added; equal: on a 50% roll the
//     d-pad added; otherwise nothing more.
//   - Without the flag: on a 50% roll the d-pad added.
// - Step 1, in the strong strike (0x1E): waits.
// - Step 1, anything else: mode 0.
void ai_mode_6_strong_strike() {
    switch (g_ai_cur_block->step) {
    case 0:
        g_ai_cur_block->held = btn::B;
        g_ai_cur_block->step++;
        return;
    case 1:
        switch (g_ai_self->state) {
        case state::Strike: {  // 0x1D
            g_ai_cur_block->held = btn::B;
            if (g_ai_cur_block->flags & ai_flags::UseLearntTiming) {
                s8 slot = g_ai_self->slot;
                u32 learned = A_AI_MOVE_REACH + (u32)((s32)slot << 6);
                if (mem_s16(learned + 0xC) < mem_s16(learned + 0x4)) {
                    g_ai_cur_block->held |= btn::DPad;
                } else if (mem_s16(learned + 0xC) == mem_s16(learned + 0x4)) {
                    if (chance_check(500))
                        g_ai_cur_block->held |= btn::DPad;
                }
            } else {
                if (chance_check(500))
                    g_ai_cur_block->held |= btn::DPad;
            }
            return;
        }
        case state::StrongStrike:  // 0x1E: wait
            return;
        default:
            ai_set_mode(ai_mode::Think);
            return;
        }
    default:
        return;
    }
}

// N64 0x800E08A8: AI mode 8, after a whip: C-down plus a random d-pad direction for one frame, then waits
// while the CPU whips, settles or locks up; standing, waits while the opponent runs from the whip, then on
// the opponent's class 5 rolls for mode 43 (30%) or mode 9; any other case mode 0.
// Revenge: ai_mode_8_whip_follow_up (0x800AED24). What differs:
// - World Tour has an extra first step (holds and presses C-down + a random d-pad direction from the table
//   0x800E7090).
// - The wait states are 10 (whip attacker), 39 (settle) and also 62 (lockup attacker).
// - The final roll is rand_pool_next() < 300 with no on-the-floor test.
// - The modes are set through ai_set_mode.
// - Step 0: d-pad bits of entry (rand_pool_next() % 8) of 0x800E7090, | C-down, held and pressed; step 1.
// - Step 1: own state 10, 39 or 62: wait. Standing (1): the opponent in 11 (whip runner) waits; the
//   opponent's class 5: step 2; else mode 0. Any other own state: mode 0.
// - Step 2: a roll below 300: mode 43, else mode 9.
void ai_mode_8_whip_follow_up() {
    switch (g_ai_cur_block->step) {
    case 0: {
        s16 roll = rand_pool_next();
        // 0x800E7090: u16[8] d-pad bits per dir8 (signed % 8: the original also handles a negative roll).
        g_ai_cur_block->held = (u16)(mem_u16(A_DIR8_BUTTONS + (u32)((s32)(roll % 8) * 2)) | btn::CDown);
        g_ai_cur_block->pressed = g_ai_cur_block->held;
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        break;
    }
    case 1:
        switch (g_ai_self->state) {
        case state::Standing:  // 1
            if (g_ai_opp->state != state::IrishWhipRunner) {  // 11: wait while the opponent runs
                if (g_ai_cur_block->opp_class == 5)
                    g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
                else
                    ai_set_mode(ai_mode::Think);
            }
            break;
        case state::IrishWhipAttacker:     // 10
        case state::SettleAfterAnimation:  // 39
        case state::LockupAttacker:        // 62
            break;
        default:
            ai_set_mode(ai_mode::Think);
            break;
        }
        break;
    case 2: {
        s16 roll = rand_pool_next();
        if (roll < 300)
            ai_set_mode(ai_mode::StrikeWhenOpponentFacesAway);  // 43
        else
            ai_set_mode(ai_mode::CatchRunner);  // 9
        break;
    }
    }
}

// N64 0x800E0E28: AI mode 10: holds R for one frame, then waits while the CPU picks the opponent up
// (state 45), then mode 0.
// Revenge: ai_mode_10_pickup (0x800AF1B8). No difference found beyond the numbers (state 45); mode 0 is set
// through ai_set_mode.
void ai_mode_10_pickup() {
    switch (g_ai_cur_block->step) {
    case 0:
        g_ai_cur_block->held = btn::R;  // 16
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        break;
    case 1:
        if (g_ai_self->state != state::PickUpDownedOpponentAttacker)  // 45: wait while picking up
            ai_set_mode(ai_mode::Think);
        break;
    }
}

// N64 0x800E0EDC: AI mode 11: holds L (evade), then a roll for another evade-type mode.
// Revenge: ai_mode_11_counter_l (0x800AF23C). No difference found beyond the numbers (states 1, 39 and the
// wait state 83; the distance 130.0 is an f64 constant at 0x800E92D8); the modes are set through
// ai_set_mode.
// - Step 0: holds L (0x20); step 1.
// - Step 1: in state 83 (grapple evade): wait. In state 1 or 39: within 130 of the opponent, on a skill
//   roll and with the opponent's class 10, a roll below 500 picks mode 11, below 750 mode 28, else mode 29.
//   A failed test, or any other state: mode 0.
void ai_mode_11_counter_l() {
    switch (g_ai_cur_block->step) {
    case 0:
        g_ai_cur_block->held = btn::L;  // 32
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        break;
    case 1:
        switch (g_ai_self->state) {
        case state::Standing:              // 1
        case state::SettleAfterAnimation:  // 39
            if ((f64)g_ai_cur_block->dist_p < 130.0 &&  // f64 constant 0x800E92D8
                chance_check(g_ai_cur_block->skill) && g_ai_cur_block->opp_class == 10) {
                s16 roll = rand_pool_next();
                if (roll < 500)
                    ai_set_mode(ai_mode::PressLButton);  // 11 (this mode again)
                else if (roll < 750)
                    ai_set_mode(ai_mode::GrappleEvade);  // 28
                else
                    ai_set_mode(ai_mode::WaitThenGrapple);  // 29
                return;
            }
            ai_set_mode(ai_mode::Think);
            break;
        case state::GrappleEvade:  // 83: wait
            break;
        default:
            ai_set_mode(ai_mode::Think);
            break;
        }
        break;
    }
}

// N64 0x800E122C: AI mode 13: holds A into a ground grapple or hold (states 51 / 53); on the floor presses R
// (break) while the ring-out count left is under 4; any other state: mode 0.
// Revenge: ai_mode_13_grapple (0x800AF52C).
// - Step 0 always holds A (no A+B on low perceived spirit).
// - Step 1 presses R with only two tests, on the floor (flags_lo 0x10) and g_countout_left < 4 (Revenge also
//   tests a match rule bit and the count-out option, with < 3).
// - Mode 0 is set through ai_set_mode.
void ai_mode_13_grapple() {
    switch (g_ai_cur_block->step) {
    case 0:
        g_ai_cur_block->held = btn::A;  // 0x8000
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        break;
    case 1:
        switch (g_ai_self->state) {
        case state::GroundGrappleAttacker:  // 51
        case state::GroundHoldAttacker:     // 53
            // flags_hi & 0 / flags_lo & 0x10: the 64-bit flag pair tested as two words; 0x10 = on the floor.
            if (((g_ai_self->flags_hi & 0u) != 0 || (g_ai_self->flags_lo & flags_lo::OnFloor) != 0) &&
                mem_s8(A_COUNTOUT_LEFT) < 4)
                g_ai_cur_block->pressed = btn::R;  // 16
            break;
        default:
            ai_set_mode(ai_mode::Think);
            break;
        }
        break;
    }
}

// N64 0x800E19F4: AI mode 15: holds C-down toward an opponent slumped in a corner (state 19), then grapples
// (mode 2).
// Revenge: ai_mode_15_run_at_cornered (0x800AFDAC). No difference found beyond the numbers (state 19); the
// modes are set through ai_set_mode.
// - Step 0: the opponent in 19: holds C-down; else mode 0. Either way step + 1 (so mode 0 is left at step 1).
// - Step 1: goes on to step 2 once the CPU's class is not 2.
// - Step 2: the opponent still in 19: with the CPU's class 1, mode 2; the opponent out of 19: mode 0.
void ai_mode_15_run_at_cornered() {
    switch (g_ai_cur_block->step) {
    case 0:
        if (g_ai_opp->state == state::SlumpedInCorner)  // 19
            g_ai_cur_block->held = btn::CDown;  // 4
        else
            ai_set_mode(ai_mode::Think);
        // The mode-0 path falls through here too: the original leaves mode 0 with step 1.
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        break;
    case 1:
        if (g_ai_cur_block->self_class != 2)
            g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        break;
    case 2:
        if (g_ai_opp->state == state::SlumpedInCorner) {  // 19
            if (g_ai_cur_block->self_class == 1)
                ai_set_mode(ai_mode::GrappleApproach);  // 2
        } else {
            ai_set_mode(ai_mode::Think);
        }
        break;
    }
}

// N64 0x800E1DF4: AI mode 18: reflex: a roll on skill x a rate from the CPU's perceived health presses
// A+B+L+R (mash out of pins, holds and knockdowns); then, unless the CPU's class is 4, 8 or 14, mode 0
// (re-run this frame).
// Revenge: ai_mode_18_ground_hold (0x800B0090).
// - The rate is computed inline (Revenge calls ai_struggle_rate): 0.9 with perceived health (+0x16) >= 129,
//   1.0 with >= 65, else 1.2, then halved in f64.
// - The roll and the press come first and happen every frame, before the class test (Revenge tests the class
//   first).
// - The class test leaves through ai_set_mode_now, not a plain mode 0.
void ai_mode_18_ground_hold() {
    f32 rate;
    if (g_ai_cur_block->a16 >= 129)
        rate = 0.9f;  // f32 constant 0x800E9318
    else if (g_ai_cur_block->a16 >= 65)
        rate = 1.0f;
    else
        rate = 1.2f;  // f32 constant 0x800E931C
    rate = (f32)((f64)rate * 0.5);  // f64 0x3FE00000_00000000
    // cvt.w.s with the rounding mode set to truncate; the s32 goes to chance_check's s16 parameter.
    if (chance_check((s16)(s32)((f32)g_ai_cur_block->skill * rate)))
        g_ai_cur_block->pressed = btn::A | btn::B | btn::L | btn::R;  // 0xC030
    switch (g_ai_cur_block->self_class) {
    case 4:
    case 8:
    case 14:
        break;
    default:
        ai_set_mode_now(ai_mode::Think);
        break;
    }
}

// N64 0x800E213C: AI mode 20: steers at the opponent for 0-15 frames while the CPU's class is 1.
// Revenge: ai_mode_20_walk_to_opponent_timed (0x800B0360).
// - Tests the CPU's class 1 (block +0x14) where Revenge tests the standing state; no ring-zone test and no
//   mode 21.
// - The d-pad comes from ai_steer, or from ai_steer_axis on the floor (flags_lo 0x10), not from a dir8 table.
// - The reach test is xz_within on point_120.
// - Step 0 (class 1, else mode 0): clears the held buttons, the timer (+0x0E) = rand_pool_next() & 15; step 1.
// - Step 1 (class 1, else mode 0): within 100 of the opponent: mode 0, but the code goes on (step 0 then).
//   Holds the steering d-pad, counts the timer down; below 0: mode 0.
void ai_mode_20_walk_to_opponent_timed() {
    switch (g_ai_cur_block->step) {
    case 0:
        if (g_ai_cur_block->self_class == 1) {
            g_ai_cur_block->held = 0;
            s16 roll = rand_pool_next();
            g_ai_cur_block->a0e = (s16)(roll & 0xF);
            g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        } else {
            ai_set_mode(ai_mode::Think);
        }
        break;
    case 1:
        if (g_ai_cur_block->self_class == 1) {
            if (xz_within(&g_ai_self->point_120, &g_ai_opp->point_120, 100.0f, nullptr))
                ai_set_mode(ai_mode::Think);
            // (no return: the original goes on to steer and count down after setting mode 0)
            // flags_hi & 0 / flags_lo & 0x10: the 64-bit flag pair tested as two words; 0x10 = on the floor.
            if ((g_ai_self->flags_hi & 0u) != 0 || (g_ai_self->flags_lo & flags_lo::OnFloor) != 0)
                g_ai_cur_block->held = ai_steer_axis();
            else
                g_ai_cur_block->held = ai_steer();
            g_ai_cur_block->a0e = (s16)(g_ai_cur_block->a0e - 1);
            if (g_ai_cur_block->a0e < 0)
                ai_set_mode(ai_mode::Think);
        } else {
            ai_set_mode(ai_mode::Think);
        }
        break;
    }
}

// N64 0x800E25D4: AI mode 23: the CPU off the floor and the opponent on the floor: presses A and steers at
// the opponent (a dive to the floor); otherwise mode 0.
// Revenge: ai_mode_23_dive_to_floor (0x800B0830). No steps and no state test. Every frame:
// - The CPU on the floor (flags_lo 0x10) or the opponent not on the floor gives mode 0.
// - Else A is pressed and the d-pad comes from ai_steer (Revenge: a dir8 table, a class-1 test, a wait on its
//   state 0x64 and a second step).
void ai_mode_23_dive_to_floor() {
    // flags_hi & 0 / flags_lo & 0x10: the 64-bit flag pairs tested as two words; 0x10 = on the floor.
    if ((g_ai_self->flags_hi & 0u) != 0 || (g_ai_self->flags_lo & flags_lo::OnFloor) != 0 ||
        !((g_ai_opp->flags_hi & 0u) != 0 || (g_ai_opp->flags_lo & flags_lo::OnFloor) != 0)) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    g_ai_cur_block->pressed = btn::A;  // 0x8000
    g_ai_cur_block->held = ai_steer();
}

// N64 0x800E2674: AI mode 24: pushes the stick to 80 (the taunt input) for one frame, then mode 0.
// Revenge: ai_mode_24_taunt (0x800B09A4). No difference found; mode 0 is set through ai_set_mode.
void ai_mode_24_taunt() {
    g_ai_cur_block->stick[0] = 80;
    ai_set_mode(ai_mode::Think);
}

// N64 0x800E26AC: AI mode 25: while the CPU's class is 1, steers at the opponent (by axis on the floor)
// until within 200, then mode 0; any other class: mode 0.
// Revenge: ai_mode_25_walk_to_opponent (0x800B09E8).
// - Tests the CPU's class 1 (block +0x14) where Revenge tests the standing state; no ring-zone test and no
//   mode 21.
// - The d-pad comes from ai_steer / ai_steer_axis (on the floor, flags_lo 0x10), not a dir8 table.
// - The distance is 200.0 (Revenge 160); no second mode-0 test on the opponent's state.
void ai_mode_25_walk_to_opponent() {
    if (g_ai_cur_block->self_class == 1) {
        // flags_hi & 0 / flags_lo & 0x10: the 64-bit flag pair tested as two words; 0x10 = on the floor.
        if ((g_ai_self->flags_hi & 0u) != 0 || (g_ai_self->flags_lo & flags_lo::OnFloor) != 0)
            g_ai_cur_block->held = ai_steer_axis();
        else
            g_ai_cur_block->held = ai_steer();
        if ((f64)g_ai_cur_block->dist_p < 200.0)  // f64 0x40690000_00000000 (inline)
            ai_set_mode(ai_mode::Think);
    } else {
        ai_set_mode(ai_mode::Think);
    }
}

// N64 0x800E2790: AI mode 26: a run at the opponent: C-down held to start the run, then, running within 200
// of the opponent, the whole d-pad pressed to stop in reach; the d-pad stays pressed while the run lasts.
// Revenge: ai_mode_26_run (0x800B0B74). Same steps; the stop distance is 200 (Revenge 130); a running CPU
// further away waits without a mode change, as in Revenge; mode 0 through ai_set_mode.
// - Step 0: hold C-down; step 1.
// - Step 1: running (3): under 200 (dist_p), the whole d-pad pressed, step 2; rebound (4): step 2; else mode 0.
// - Step 2: running or rebound (3, 4): the whole d-pad pressed; else mode 0.
void ai_mode_26_run() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        g_ai_cur_block->held = btn::CDown;  // C-down: run
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::Running) {  // 3: run
            if ((f64)g_ai_cur_block->dist_p < 200.0) {  // f64 0x4069000000000000, built in registers
                g_ai_cur_block->pressed = btn::DPad;  // the whole d-pad: stop
                g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
            }
            return;
        }
        if (own_state == state::RunningRopeRebound) {  // 4: rebound
            g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
            return;
        }
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
        return;
    }
    if (step != 2)
        return;
    s16 own_state = g_ai_self->state;
    if (own_state == state::Running || own_state == state::RunningRopeRebound) {  // 3 run, 4 rebound
        g_ai_cur_block->pressed = btn::DPad;  // the whole d-pad
        return;
    }
    ai_set_mode(ai_mode::Think);  // mode 0 (think)
}

// N64 0x800E2D4C: AI mode 28: waits out the counter wait (ai_evade_timer), then holds L (evade) and waits
// while the CPU is in state 0x53 (evade).
// Revenge: ai_mode_28_evade_grapple (0x800B0FD4). No difference found beyond the numbers (state 0x53) and
// mode 0 through ai_set_mode; the wait comes from ai_evade_timer (Revenge's ai_evade_timer).
// - Step 0: the wait (block +0x0E) from ai_evade_timer; step 1.
// - Step 1: count it down; at 0 or below, hold L and go to step 2.
// - Step 2: wait while in state 0x53; then mode 0.
void ai_mode_28_evade_grapple() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        s16 wait = ai_evade_timer();
        g_ai_cur_block->a0e = wait;
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        g_ai_cur_block->a0e = (s16)(g_ai_cur_block->a0e - 1);
        if (g_ai_cur_block->a0e <= 0) {
            g_ai_cur_block->held = btn::L;  // L: evade
            g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        }
        return;
    }
    if (step != 2)
        return;
    if (g_ai_self->state != state::GrappleEvade)  // 0x53 evade
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
}

// N64 0x800E2F68: AI mode 29: waits out the counter wait (ai_evade_timer), then holds A (grapple first) and
// goes to mode 1 at its step 1.
// Revenge: ai_mode_29_wait_then_grapple (0x800B113C). Same steps; the wait is a call to ai_evade_timer
// (Revenge inlines the test); mode 1 is set through ai_set_mode, then the step is set to 1.
// - Step 0: the wait (block +0x0E) from ai_evade_timer; step 1.
// - Step 1: count it down; at 0 or below, hold A, mode 1, step 1.
void ai_mode_29_wait_then_grapple() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        s16 wait = ai_evade_timer();
        g_ai_cur_block->a0e = wait;
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step != 1)
        return;
    g_ai_cur_block->a0e = (s16)(g_ai_cur_block->a0e - 1);
    if (g_ai_cur_block->a0e <= 0) {
        g_ai_cur_block->held = btn::A;  // A: grapple
        ai_set_mode(ai_mode::EngageNearbyOpponent);  // mode 1 (engage)
        g_ai_cur_block->step = 1;  // entered at its step 1
    }
}

// N64 0x800E3310: AI mode 31: holds R (block); in step 1 keeps holding it and, on a skill roll (against an
// opponent of class 6 only once its anim_frame is past its anim player byte +0x361), goes to step 2, which
// waits while the CPU is in state 0x39 (block), then mode 0.
// Revenge: ai_mode_31_hold_block (0x800B1440). Different plan:
// - Revenge holds R while the CPU blocks and the opponent's state and animation last, then mode 0.
// - Here step 1 holds R until a skill roll passes (gated on the opponent's anim frame when its class is 6)
//   and step 2 waits out the block state; mode 0 through ai_set_mode.
// - Step 0: hold R; step 1.
// - Step 1: hold R; class 6: past anim player byte 9 and a skill roll: step 2; other class: a skill roll: step 2.
// - Step 2: wait while in state 0x39 (block); then mode 0.
void ai_mode_31_hold_block() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        g_ai_cur_block->held = btn::R;  // R: block
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        g_ai_cur_block->held = btn::R;  // R: block
        if (g_ai_cur_block->opp_class == 6) {
            // +0x361: AnimPlayer.hit_end (u8) against anim_frame (s16).
            if ((s32)g_ai_opp->anim_player[ap::HitEnd] < (s32)g_ai_opp->anim_frame && chance_check(g_ai_cur_block->skill))
                g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        } else {
            if (chance_check(g_ai_cur_block->skill))
                g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        }
        return;
    }
    if (step != 2)
        return;
    if (g_ai_self->state != state::Blocking)  // 0x39 block
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
}

// N64 0x800E34A8: AI mode 32: a timed block: waits out ai_block_timer's frames, then holds R and waits while
// the CPU is in state 0x39 (block); with no wait it goes straight to mode 31.
// Revenge: ai_mode_32_block_dive (0x800B1530). Same steps; the block state is 0x39; mode changes through
// ai_set_mode, and the zero test re-reads the stored wait.
// - Step 0: the wait (block +0x0E) from ai_block_timer; 0: mode 31; else step 1.
// - Step 1: count it down; at 0 or below, hold R and go to step 2.
// - Step 2: wait while in state 0x39; then mode 0.
void ai_mode_32_block_dive() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        g_ai_cur_block->a0e = ai_block_timer();
        if (g_ai_cur_block->a0e == 0) {
            ai_set_mode(ai_mode::HoldBlock);  // mode 31 (block)
            return;
        }
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        g_ai_cur_block->a0e = (s16)(g_ai_cur_block->a0e - 1);
        if (g_ai_cur_block->a0e <= 0) {
            g_ai_cur_block->held = btn::R;  // R: block
            g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        }
        return;
    }
    if (step != 2)
        return;
    if (g_ai_self->state != state::Blocking)  // 0x39 block
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
}

// N64 0x800E3608: the wait for AI mode 32: against an opponent of class 6, its anim player byte +0x360 minus
// its anim_frame (as s16), or 0 when a roll at 80% of the skill fails; 0 for any other class; never below 0.
// Revenge: ai_block_timer (0x800B1634).
// - Only class 6 counts (Revenge 6, 23, 17).
// - The roll is skill x 0.8 (truncated) instead of the skill; no "- 1".
// - The class is tested before the subtraction, which is made first.
s16 ai_block_timer() {
    s16 wait;  // sp+0x1E
    if (g_ai_cur_block->opp_class == 6) {
        // +0x360: AnimPlayer.hit_start (u8) minus anim_frame (s16), kept to 16 bits.
        wait = (s16)((s32)g_ai_opp->anim_player[ap::HitStart] - (s32)g_ai_opp->anim_frame);
        // f64 0.8 at 0x800E9340; cvt.w.d with the rounding mode set to toward zero.
        if (!chance_check((s16)(s32)((f64)g_ai_cur_block->skill * 0.8)))
            wait = 0;
    } else {
        wait = 0;
    }
    if (wait < 0)
        wait = 0;
    return wait;
}

// N64 0x800E36EC: AI mode 33: walk to a downed opponent: the d-pad toward it (ai_steer, or ai_steer_axis when
// the CPU is on the floor) held until within reach (the opponent's lying_body_dist + 85 when its class is 8,
// else 125), the opponent's state changes, or the CPU's class is not 1.
// Revenge: ai_mode_33_approach_downed (0x800B16D0).
// - Step 0 has no switch to mode 21 for a CPU in another zone: flags_lo 0x10 picks ai_steer_axis over
//   ai_steer (Revenge: the dir8 table).
// - The last test is the CPU's class (not 1) instead of its state (standing); mode 0 through ai_set_mode.
// - Step 0: the d-pad (block +0x0A); step 1.
// - Step 1: hold it; under the reach (dist), mode 0; then, independently, mode 0 when the opponent's state
//   changed since the mode started, and mode 0 when the CPU's class is not 1.
void ai_mode_33_approach_downed() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        // The original loads flags_hi but tests it against a 0 mask (never set); flags_lo 0x10: on the floor.
        if ((g_ai_self->flags_hi & 0) != 0 || (g_ai_self->flags_lo & flags_lo::OnFloor) != 0)
            g_ai_cur_block->a0a = ai_steer_axis();  // the d-pad from the x and z differences
        else
            g_ai_cur_block->a0a = ai_steer();  // the d-pad toward the opponent (dir8)
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step != 1)
        return;
    g_ai_cur_block->held = g_ai_cur_block->a0a;
    f32 reach;  // sp+0x24
    if (g_ai_cur_block->opp_class == 8) {
        Wrestler *o = g_ai_opp;
        f32 body_dist = lying_body_dist(&o->pos, &g_ai_self->point_120, o->facing);
        reach = (f32)((f64)body_dist + 85.0);  // f64 at 0x800E9348
    } else {
        reach = 125.0f;
    }
    if (g_ai_cur_block->dist < reach)
        ai_set_mode(ai_mode::Think);  // mode 0 (think); the tests below still run
    if (g_ai_cur_block->opp_state_at_mode != g_ai_opp->state)
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
    if (g_ai_cur_block->self_class != 1)  // not standing
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
}

// N64 0x800E38C0: AI mode 34: a taunt: the stick's first axis (block s8 +0x0C) to 80, held while the CPU is
// in state 0x16 (taunt) and the opponent's state is unchanged.
// Revenge: ai_mode_34_taunt_hold (0x800B18E0). Same steps; the taunt state is 0x16; mode 0 through ai_set_mode.
// - Step 0: stick to 80; step 1.
// - Step 1: mode 0 when the opponent's state changed since the mode started, and (independently) when the
//   CPU is not in state 0x16.
void ai_mode_34_taunt_hold() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        g_ai_cur_block->stick[0] = 80;
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step != 1)
        return;
    if (g_ai_cur_block->opp_state_at_mode != g_ai_opp->state)
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
    if (g_ai_self->state != state::Taunt)  // 0x16 taunt
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
}

// N64 0x800E3C64: AI mode 36: step 0 holds C-up (0x08); step 1 goes to mode 0 once the CPU leaves state 0x2B
// (flip a downed opponent over).
// Revenge: ai_mode_36_c_left (0x800B1BB8). C-up instead of C-left; the state is 0x2B; mode 0 through
// ai_set_mode.
void ai_mode_36_flip_over() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        g_ai_cur_block->held = btn::CUp;  // C-up
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step != 1)
        return;
    if (g_ai_self->state != state::FlipDownedOpponentAttacker)  // 0x2B (state_2B_flip_downed_opponent_attacker)
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
}

// N64 0x800E45B4: AI mode 39: wander: a random d-pad direction held for 8-15 frames, then a new one, while the
// CPU's class is 1 and the opponent's state is unchanged.
// Revenge: ai_mode_39_wait_long (0x800B2354). Different:
// - Revenge waits 150 frames without input; here a random d-pad (dir8 table 0x800E7090) is held and, when
//   the 8-15 frame wait runs out, step 0 picks a new one (the mode does not end).
// - The class / opponent-state test runs only while the wait lasts; mode 0 through ai_set_mode.
// - Step 0: a random d-pad into block +0x0A and held; the wait (+0x0E) (rand & 7) + 8; step 1.
// - Step 1: hold the d-pad; count down; below 0: back to step 0; else mode 0 when the class is not 1 or the
//   opponent's state changed.
void ai_mode_39_wander() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        s16 roll = rand_pool_next();
        g_ai_cur_block->a0a = mem_u16(A_DIR8_BUTTONS + 2u * (u32)(roll & 7));  // u16 d-pad per dir8
        g_ai_cur_block->held = g_ai_cur_block->a0a;
        g_ai_cur_block->a0e = (s16)((rand_pool_next() & 0x7) + 8);
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step != 1)
        return;
    g_ai_cur_block->held = g_ai_cur_block->a0a;
    g_ai_cur_block->a0e = (s16)(g_ai_cur_block->a0e - 1);
    if (g_ai_cur_block->a0e < 0) {
        g_ai_cur_block->step = 0;  // a new direction next frame
        return;
    }
    if (g_ai_cur_block->self_class != 1 || g_ai_cur_block->opp_state_at_mode != g_ai_opp->state)
        ai_set_mode(ai_mode::Think);  // mode 0 (think)
}

// N64 0x800E4758: AI mode 40: run toward the opponent's corner (follow a climber).
// Revenge: ai_mode_40_dodge_dive (0x800B242C). Step 1 has no "not running: go to step 2" test (it only needs
// block +0x00 = 4); the d-pad table is 0x800E7090; the mode change is a call to ai_set_mode.
// - Step 0: hold C-down (0x04) and the d-pad pointing from the opponent to the CPU (dir8 table 0x800E7090).
// - Step 1: only when the block's +0x00 is 4. When the corner distance (+0x40 indexed by the opponent's dir) is
//   over 380, or the opponent's situation class is not 17, press the whole d-pad (0x0F00) and go to step 2.
// - Step 2: running (state 3), press the whole d-pad; in state 4 (run rebound), wait; otherwise mode 0.
void ai_mode_40_dodge_dive() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        s16 dir = dir8_to(&g_ai_opp->point_120, &g_ai_self->point_120);
        // 0x800E7090: u16 d-pad bits per dir8 (Revenge's A_DIR8_BUTTONS); | 0x04 (C-down).
        g_ai_cur_block->held = (u16)(mem_u16(A_DIR8_BUTTONS + (u32)((s32)dir * 2)) | btn::CDown);
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        AiBlock *block = g_ai_cur_block;
        if (block->a00 != 4)
            return;
        s16 dir = g_ai_opp->dir;
        if ((u32)dir >= 4) WT_UNDECOMPILED("ai_mode_40_dodge_dive: opponent dir indexes past the block's four f32 at +0x40");  // the original does not check
        if (!(380.0 < (f64)block->corners[(s32)dir])) {  // +0x40
            if (block->opp_class == 17)
                return;
        }
        g_ai_cur_block->pressed = btn::DPad;  // 0x0F00: the whole d-pad
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step != 2)
        return;
    s16 self_state = g_ai_self->state;
    if (self_state == state::Running) {  // 3
        g_ai_cur_block->pressed = btn::DPad;  // 0x0F00: the whole d-pad
        return;
    }
    if (self_state == state::RunningRopeRebound)  // 4
        return;
    ai_set_mode(ai_mode::Think);  // mode 0
}

// N64 0x800E4938: AI mode 41: at a turnbuckle (block +0x00 = 4), hold the d-pad toward the opponent's side while
// standing; with the opponent on the turnbuckle (state 9) at step 3, 4 or 7 and its corner within 160, go to
// mode 1 (grapple it off); otherwise back to mode 0.
// Revenge: ai_mode_41_move_from_corner (0x800B25B4). Opponent's turnbuckle state is 9 here (0x0A there); the
// d-pad table is 0x800E7080; the mode changes are calls to ai_set_mode. No other difference found.
// - Step 0: with block +0x00 = 4, block +0x0A = the d-pad for the opponent's dir; hold block +0x0A; step 1.
// - Step 1: hold block +0x0A. Not standing (state 1): mode 0. Block +0x00 not 4: nothing more. Opponent in
//   state 9, step 3 / 4 / 7: corner distance under 160 -> mode 1, else wait. Opponent anywhere else: mode 0.
void ai_mode_41_move_from_corner() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        if (g_ai_cur_block->a00 == 4) {
            // 0x800E7080: u16 d-pad per side (4 entries), indexed by the opponent's dir (Revenge's A_CORNER_DPAD).
            g_ai_cur_block->a0a = mem_u16(A_CORNER_DPAD + (u32)((s32)g_ai_opp->dir * 2));
        }
        AiBlock *block = g_ai_cur_block;
        block->held = block->a0a;
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step != 1)
        return;
    AiBlock *block = g_ai_cur_block;
    block->held = block->a0a;
    if (g_ai_self->state != state::Standing) {  // 1
        ai_set_mode(ai_mode::Think);  // mode 0
        return;
    }
    if (g_ai_cur_block->a00 != 4)
        return;
    Wrestler *o = g_ai_opp;
    if (o->state == state::TurnbucklePerch  // 9
        && (o->state_step == 3 || o->state_step == 4 || o->state_step == 7)) {
        s16 dir = g_ai_opp->dir;
        if ((u32)dir >= 4) WT_UNDECOMPILED("ai_mode_41_move_from_corner: opponent dir indexes past the block's four f32 at +0x40");  // the original does not check
        if ((f64)g_ai_cur_block->corners[(s32)dir] < 160.0)  // +0x40
            ai_set_mode(ai_mode::EngageNearbyOpponent);  // mode 1
        return;
    }
    ai_set_mode(ai_mode::Think);  // mode 0
}

// N64 0x800E4B3C: AI mode 42: at a turnbuckle (block +0x00 = 4), hold the d-pad toward the opponent's side with
// C-down while running, then press the whole d-pad (0x0F00) to stop at the corner.
// Revenge: ai_mode_42_move_from_corner_run (0x800B2740). Opponent's turnbuckle state is 9 here (0x0A there); the
// d-pad table is 0x800E7080; the mode changes are calls to ai_set_mode. No other difference found.
// - Step 0: with block +0x00 = 4, hold the d-pad for the opponent's dir (u16 table 0x800E7080) | 0x04; step 1.
// - Step 1: running (state 3) with block +0x00 = 4: opponent in state 9 at step 3 / 4 / 7: press 0x0F00 and go
//   to step 2 only when its corner is within 160; opponent anywhere else: press 0x0F00 and go to step 2. State 4:
//   nothing. Any other state: mode 0. Then the step 2 code runs as well.
// - Step 2: running: press 0x0F00; state 4: nothing; else mode 0.
void ai_mode_42_move_from_corner_run() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        if (g_ai_cur_block->a00 == 4) {
            // 0x800E7080: u16 d-pad per side (4 entries), indexed by the opponent's dir; | 0x04 (C-down).
            g_ai_cur_block->held = (u16)(mem_u16(A_CORNER_DPAD + (u32)((s32)g_ai_opp->dir * 2)) | btn::CDown);
        }
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        s16 self_state = g_ai_self->state;
        if (self_state == state::Running) {  // 3
            if (g_ai_cur_block->a00 == 4) {
                Wrestler *o = g_ai_opp;
                if (o->state == state::TurnbucklePerch  // 9
                    && (o->state_step == 3 || o->state_step == 4 || o->state_step == 7)) {
                    s16 dir = g_ai_opp->dir;
                    if ((u32)dir >= 4) WT_UNDECOMPILED("ai_mode_42_move_from_corner_run: opponent dir indexes past the block's four f32 at +0x40");  // the original does not check
                    if ((f64)g_ai_cur_block->corners[(s32)dir] < 160.0) {  // +0x40
                        g_ai_cur_block->pressed = btn::DPad;  // 0x0F00
                        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
                    }
                } else {
                    g_ai_cur_block->pressed = btn::DPad;  // 0x0F00
                    g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
                }
            }
        } else if (self_state != state::RunningRopeRebound) {  // neither 3 nor 4
            ai_set_mode(ai_mode::Think);  // mode 0; the step 2 code below runs as well
        }
    } else if (step != 2) {
        return;
    }
    // Step 2, and the end of step 1.
    s16 self_state = g_ai_self->state;
    if (self_state == state::Running) {  // 3
        g_ai_cur_block->pressed = btn::DPad;  // 0x0F00
        return;
    }
    if (self_state == state::RunningRopeRebound)  // 4
        return;
    ai_set_mode(ai_mode::Think);  // mode 0
}

// N64 0x800E5154: AI mode 45 (tag): walk toward the partner and tag in.
// Revenge: ai_mode_45_tag (0x800B2BDC). The partner's apron bit is flags_lo 0x08; the partner's tag-waiting state
// is 0x73 (0x81 there); the d-pad table is 0x800E7090; the mode changes are calls to ai_set_mode.
// - Hold the d-pad toward the partner (slot ^ 1; dir8 table 0x800E7090).
// - Partner's flags_lo 0x08 (on the apron) clear: mode 0.
// - Partner in state 1 or 0x73: within 80, press 0x08 (C-up: the tag); then stay while the CPU stands (state 1),
//   otherwise mode 0. Partner in any other state: mode 0.
void ai_mode_45_tag() {
    s8 partner = (s8)(g_ai_self->slot ^ 1);
    if ((u32)partner >= 4) WT_UNDECOMPILED("ai_mode_45_tag: partner slot out of range");  // the original does not check
    s16 dir = dir8_to(&g_ai_self->point_120, &g_wrestlers[partner].point_120);
    // 0x800E7090: u16 d-pad bits per dir8 (Revenge's A_DIR8_BUTTONS).
    g_ai_cur_block->held = mem_u16(A_DIR8_BUTTONS + (u32)((s32)dir * 2));
    // 64-bit flag test of the partner: the flags_hi half is masked with 0 (never set); flags_lo 0x08 is the
    // apron bit (Revenge's flags_lo::OnApron).
    if ((g_wrestlers[partner].flags_hi & 0) == 0 && (g_wrestlers[partner].flags_lo & flags_lo::OnApron) == 0) {
        ai_set_mode(ai_mode::Think);  // mode 0
        return;
    }
    s16 partner_state = g_wrestlers[partner].state;
    if (partner_state != state::Standing && partner_state != state::ApronPartnerWaiting) {  // 1, 0x73
        ai_set_mode(ai_mode::Think);  // mode 0
        return;
    }
    f32 distance = vec_xz_dist_angle(&g_ai_self->point_120, &g_wrestlers[partner].point_120, nullptr);
    if ((f64)distance < 80.0)
        g_ai_cur_block->pressed = btn::CUp;  // 0x08 (C-up: the tag)
    if (g_ai_self->state != state::Standing)  // 1
        ai_set_mode(ai_mode::Think);  // mode 0
}

// N64 0x8009007C: one run of the match: set-up, the frame loop, and the tear-down. Each frame reads the pads,
// runs the opening white fade-out, the closing white fade-in (match flag 0x80) and match_tick while not paused,
// then the pause menu, the end timer, the pause button, match_draw and the music.
// Revenge: match_run (0x80090030). Same frame loop, with these differences:
// - Set-up is rumble_reset(0), pads_read_mask_set(15), match_load_movesets, match_setup, pause_menu_init,
//   sfx_master_volume_set(byte 0x8006201B), with no gfx_sync_reset.
// - sched_frame_count (which returns the word at 0x8003CCF4, unused) is called at the start and end of every frame.
// - The end timer at 1 only sets match flag 0x80 (no audio_voices_set); the restart flag is a s16.
// - The pause test checks the pads of slots 3..1 (g_slot_pad) and then pad 0 unconditionally; only Start
//   (not B) unpauses, and the unpause test is also gated by the opening fade / match ending / 0x800EFE86.
// - The music is music_update(track, fade) every frame from the start: the track is picked once 0x800EFE86
//   is clear (byte 0x80062019, +14 when slot 3 is filled, and music_volume_set(byte 0x8006201A)), and becomes 9
//   with fade 8 while 0x800EFE84 is set.
// - Tear-down calls crowd_sound_stop_last(0) three times and no audio_voices_set / gfx_sync_reset.
// - Set-up: rumble_reset(0), pads_read_mask_set(15), match_load_movesets, match_setup, pause_menu_init,
//   sfx_master_volume_set(s8 at 0x8006201B).
// - Not paused: the opening fade (fade_out_step) until it returns 0; once match flag 0x80 is set, the fade to
//   white (fade_in_step) ends the loop when it returns 0; match_tick unless the loop is ending.
// - pause_menu_update(pause pad): 2 and above clear the pause pad; above 2 starts the 60-frame end timer, and 3
//   also sets the restart flag.
// - The end timer counts down to 1 and then, every frame, sets match flag 0x80.
// - With no end timer, the opening fade over, the match not ending and 0x800EFE86 clear: with no pause pad, the
//   pad of slot 3, 2 or 1 pressing Start pauses (the lowest such slot wins), then pad 0 pressing Start makes it
//   1; with a pause pad, that pad pressing Start unpauses.
// - match_draw(pause result); then the music; sched_frame_count.
// - Tear-down: an end timer still set clears g_match_result; rumble_reset(1), pads_read(0),
//   crowd_sound_stop_last(0) x3, match_hud_free, match_free.
void match_run() {
    s16 opening_fade = 1;  // sp+74: the opening fade-out still runs
    s16 music_track = 0;   // s5
    s16 music_on = 0;      // sp+68: the track has been picked
    s16 music_fade = 30;   // sp+64
    s16 pause = pause_result::Running;  // s7: pause_menu_update's result
    s16 pause_pad = 0;     // s0: 1-4, the pad that paused
    s32 done = 0;          // fp: the closing fade is over: leave the loop
    s16 end_timer = 0;     // s4
    rumble_reset(0);
    pads_read_mask_set(15);
    match_load_movesets();
    match_setup();
    pause_menu_init();
    sfx_master_volume_set(mem_s8(0x8006201B));
    do {
        sched_frame_count();  // its result (the word at 0x8003CCF4) is stored to the stack and never read
        pads_read(0);
        if (pause == pause_result::Running) {
            if (opening_fade != 0)
                opening_fade = (s16)fade_out_step(255, 255, 255);
            // g_match_flags Ended: leave the match loop
            if ((mem_u8(A_MATCH_FLAGS) & match_flags::Ended) && fade_in_step(255, 255, 255) == 0)
                done = 1;
            if (done == 0)
                match_tick();
        }
        pause = pause_menu_update(pause_pad);
        if (pause >= pause_result::Resume) {
            pause_pad = 0;
            if (pause != pause_result::Resume) {
                end_timer = 60;  // set (in a delay slot) before the 3 test
                if (pause == pause_result::Restart)
                    mem_w16(A_MATCH_RESTART, 1);  // g_match_restart (s16): match_main runs the match again
            }
        }
        if (end_timer != 0) {
            if (end_timer < 2)
                mem_w8(A_MATCH_FLAGS, (u8)(mem_u8(A_MATCH_FLAGS) | match_flags::Ended));  // leave the match loop
            else
                end_timer = (s16)(end_timer - 1);
        } else if (opening_fade == 0 && !(mem_u8(A_MATCH_FLAGS) & match_flags::Ended) &&
                   mem_s16(A_PLAY_LOCK) == 0) {  // 0x800EFE86: s16, set: no pausing (Revenge's A_PLAY_LOCK here)
            if (pause_pad == 0) {
                // Slots 3, 2, 1 (not 0): g_slot_pad is pad index + 1; the pad's pressed buttons are at +6 of its
                // 12-byte g_pads record. The pressed word is read before the slot's pad is tested for 0 (for 0
                // it reads 6 bytes before g_pads).
                for (u32 slot = 3; slot > 0; slot--) {
                    u32 pad = mem_u32(A_SLOT_PAD + 4 * slot);
                    if ((mem_u16(A_PADS + pad * 12 - 6) & btn::Start) && pad != 0)
                        pause_pad = (s16)pad;
                }
                // Then pad 0 itself, whatever slot it drives.
                if (mem_u16(A_PADS + 6) & btn::Start)
                    pause_pad = 1;
            } else if (mem_u16(A_PADS + (u32)(s32)pause_pad * 12 - 6) & btn::Start) {
                pause_pad = 0;  // the pausing pad pressed Start again
            }
        }
        match_draw(pause);
        if (music_on != 0) {
            // 0x800EFE84: s16 (Revenge's A_RESULT_SHOWN in this place)
            if (mem_s16(A_RESULT_SHOWN) != 0) {
                music_track = 9;
                music_fade = 8;
            }
        } else if (mem_s16(A_PLAY_LOCK) == 0) {
            music_on = 1;
            music_track = mem_u8(0x80062019);  // the match's music track
            if (mem_s32(A_ROSTER_SLOTS + 0xC) != -1)  // slot 3 filled
                music_track = (s16)(music_track + 14);
            music_volume_set(mem_s8(0x8006201A));
        }
        music_update(music_track, music_fade);
        sched_frame_count();
    } while (done == 0);
    if (end_timer != 0)
        mem_w32(A_MATCH_RESULT, 0);
    rumble_reset(1);
    pads_read(0);
    crowd_sound_stop_last(0);
    crowd_sound_stop_last(0);
    crowd_sound_stop_last(0);
    match_hud_free();
    match_free();
}

// N64 0x80092D4C: animates a pop-up message: a node and its shadow, drawn at (240, y), anchors 0.5 / -0.2, by
// `step`. Returns 1 when the node is hidden (nothing drawn) or the pop-up is over, else 0. With HUD panel count
// 2 and `long_hold` clear it also sets the camera request.
// Revenge: hud_popup_animate (0x80090A38). Same steps, with these differences:
// - Only the node's hidden bit is tested on entry (not the shadow's).
// - Steps 0-5 draw the node only and touch no display bit; the scale after step 5 is 1.5 x 1.5 (not 2.0 x 1.5).
// - The shadow is tinted: steps 6-8 white opaque, 9-17 (255, c, c, 255) with c = 525 - 30 x step, from 18 on
//   red (255, 0, 0) at the node's alpha pattern (255 in the hold, then the fade, then 0).
// - The display bits are set (both hidden) only when over, never cleared.
// - The panel count is a u8 at 0x800EFE80; the step-0 camera request is 282 | 0x40 (read back and ORed).
// - 0-5: the node at scale 3.0 - 0.33 x step (f64), white at alpha 95 + 32 x step.
// - 6-8: both opaque white.
// - 9-17: the node opaque white, the shadow (255, c, c) opaque, c = 525 - 30 x step.
// - From 18 the hold: to 23 (long_hold clear) or 53 (set) the node opaque white, the shadow opaque red; the next
//   three frames both at alpha 2415 - 90 x step (5115 - 90 x step); later both at alpha 0 and over: both nodes
//   hidden.
// - Panel count 2, long_hold clear: the camera request 0 when over, else 282 (| 0x40 at step 0).
s32 hud_popup_animate(u32 node, u32 sprite, u32 shadow_node, u32 shadow_sprite, f32 y, s16 step, s16 long_hold) {
    s32 over = 1;  // sp+84
    // +20: the node's display word pointer
    if (mem_u32(mem_u32(node + 20)) & node_display::Hidden)
        return over;
    over = 0;
    if (step < 6) {
        // 0x800E6870: f64 0.33; 3.0 built inline; 0x800E6868: f32 -0.2
        f32 scale = (f32)(3.0 - (f64)(s32)step * 0.33);
        hud_text(node, sprite, 240, (s16)(s32)y, 0.5f, -0.2f, scale, scale, 255, 255, 255, (u8)(step * 32 + 95));
    } else if (step < 9) {
        s16 top = (s16)(s32)y;
        hud_text(node, sprite, 240, top, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 240, top, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, 255);
    } else if (step < 18) {
        s16 top = (s16)(s32)y;
        hud_text(node, sprite, 240, top, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, 255);
        u8 tint = (u8)(525 - 30 * step);
        hud_text(shadow_node, shadow_sprite, 240, top, 0.5f, -0.2f, 1.5f, 1.5f, 255, tint, tint, 255);
    } else {
        s16 top = (s16)(s32)y;
        if (long_hold == 0) {
            if (step < 24) {
                hud_text(node, sprite, 240, top, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, 255);
                hud_text(shadow_node, shadow_sprite, 240, top, 0.5f, -0.2f, 1.5f, 1.5f, 255, 0, 0, 255);
            } else if (step < 27) {
                u8 alpha = (u8)(2415 - 90 * step);
                hud_text(node, sprite, 240, top, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, alpha);
                hud_text(shadow_node, shadow_sprite, 240, top, 0.5f, -0.2f, 1.5f, 1.5f, 255, 0, 0, alpha);
            } else {
                hud_text(node, sprite, 240, top, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, 0);
                hud_text(shadow_node, shadow_sprite, 240, top, 0.5f, -0.2f, 1.5f, 1.5f, 255, 0, 0, 0);
                over = 1;
            }
        } else {
            if (step < 54) {
                hud_text(node, sprite, 240, top, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, 255);
                hud_text(shadow_node, shadow_sprite, 240, top, 0.5f, -0.2f, 1.5f, 1.5f, 255, 0, 0, 255);
            } else if (step < 57) {
                u8 alpha = (u8)(5115 - 90 * step);
                hud_text(node, sprite, 240, top, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, alpha);
                hud_text(shadow_node, shadow_sprite, 240, top, 0.5f, -0.2f, 1.5f, 1.5f, 255, 0, 0, alpha);
            } else {
                hud_text(node, sprite, 240, top, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, 0);
                hud_text(shadow_node, shadow_sprite, 240, top, 0.5f, -0.2f, 1.5f, 1.5f, 255, 0, 0, 0);
                over = 1;
            }
        }
        if (over) {
            u32 display = mem_u32(node + 20);
            mem_w32(display, mem_u32(display) | node_display::Hidden);
            u32 shadow_display = mem_u32(shadow_node + 20);
            mem_w32(shadow_display, mem_u32(shadow_display) | node_display::Hidden);
        }
    }
    // 0x800EFE80: u8, the HUD panel count (Revenge's A_HUD_PANEL_COUNT); 0x800F054C: s16, the camera request
    if (mem_u8(A_HUD_PANEL_COUNT) == 2 && long_hold == 0) {
        if (over == 0) {
            mem_w16(A_CAM_REQUEST, 282);
            if (step == 0)
                mem_w16(A_CAM_REQUEST, (u16)(mem_s16(A_CAM_REQUEST) | cam_request::Cut));
        } else {
            mem_w16(A_CAM_REQUEST, 0);
        }
    }
    return over;
}

// N64 0x80094B78: puts up two node pairs (0x800EDA28 / 0x800EDBE0, 220 bytes apart) at (240, 100), anchors and
// scale 0.5, both shown but drawn at alpha 0: the node white with sprites from 0x800EDD98, the shadow red with
// sprites from 0x800EDE10 (40 bytes apart); then clears 0x800EDE88. (The intro banner start, despite the name.)
// Revenge: hud_intro_banner_start (0x80091CB4). Sprite records are 40 bytes apart (44 in Revenge); otherwise no
// difference found.
void hud_intro_banner_start() {
    for (u32 i = 0; i < 2; i++) {
        u32 node = A_INTRO_BANNER_NODES + 220 * i;
        u32 shadow_node = A_INTRO_BANNER_SHADOW_NODES + 220 * i;
        u32 display = mem_u32(node + 20);  // node +0x14: its display word pointer
        mem_w32(display, mem_u32(display) & ~(u32)node_display::Hidden);
        u32 shadow_display = mem_u32(shadow_node + 20);
        mem_w32(shadow_display, mem_u32(shadow_display) & ~(u32)node_display::Hidden);
        hud_text(node, A_INTRO_BANNER_SPRITES + 40 * i, 240, 100, 0.5f, 0.5f, 0.5f, 0.5f, 255, 255, 255, 0);
        hud_text(shadow_node, A_INTRO_BANNER_SHADOW_SPRITES + 40 * i, 240, 100, 0.5f, 0.5f, 0.5f, 0.5f, 255, 0, 0, 0);
    }
    mem_w16(A_INTRO_BANNER_STEP, 0);  // s16, cleared with the pairs (Revenge's A_INTRO_BANNER_STEP)
}

// N64 0x80098360: starts HUD message `kind` (0 rope break, 1 near fall; 2 and up do nothing).
// Revenge: hud_message_show (0x80096E34). Sprite records 40 bytes apart (44 in Revenge), both sprite indexes
// re-read the kept kind, and the node and its shadow are shown (hidden bit cleared) after drawing.
// - Keeps the kind (0x800ED230).
// - When the message node 0x800ECFD0 is hidden: clears its step (0x800ED232) and draws it (sprites 0x800ED190)
//   at (240, 10), anchors 0.5 / 0, scale 1, white at alpha 15, and its shadow 0x800ED0B0 (sprites 0x800ED1E0)
//   in (0, 87, 255) at alpha 0; then shows both.
void hud_message_show(s16 kind) {
    if (kind >= 2)
        return;
    mem_w16(A_HUD_MSG_KIND, (u16)kind);  // the message kind (Revenge's A_HUD_MSG_KIND)
    // 0x800ECFE4: node 0x800ECFD0 +0x14, its display word pointer
    if (!(mem_u32(mem_u32(A_HUD_MSG_NODE_DISP)) & node_display::Hidden))
        return;
    mem_w16(A_HUD_MSG_STEP, 0);  // the message step
    hud_text(A_HUD_MSG_NODE, A_HUD_MSG_SPRITES + 40 * (s32)mem_s16(A_HUD_MSG_KIND), 240, 10, 0.5f, 0.0f, 1.0f, 1.0f, 255, 255, 255,
             15);
    hud_text(A_HUD_MSG_SHADOW_NODE, A_HUD_MSG_SHADOW_SPRITES + 40 * (s32)mem_s16(A_HUD_MSG_KIND), 240, 10, 0.5f, 0.0f, 1.0f, 1.0f, 0, 87, 255, 0);
    u32 display = mem_u32(A_HUD_MSG_NODE_DISP);
    mem_w32(display, mem_u32(display) & ~(u32)node_display::Hidden);
    u32 shadow_display = mem_u32(A_HUD_MSG_SHADOW_NODE_DISP);  // shadow 0x800ED0B0 +0x14
    mem_w32(shadow_display, mem_u32(shadow_display) & ~(u32)node_display::Hidden);
}

// N64 0x80098B74: does nothing (called where Revenge turns the HUD count display off).
// Revenge: hud_count_reset (0x80097BB4). Empty here: Revenge clears the count display kind and sets its timer.
void hud_cue_stub() {
}

// N64 0x8009DEE8: sets a match clock (s16 minutes, s16 seconds, s16 ticks, in RDRAM) to minutes:seconds and
// 0 ticks.
// Revenge: clock_set (0x800DA8B4). No difference found.
void clock_set(u32 clock, s16 minutes, s16 seconds) {
    mem_w16(clock + 0, (u16)minutes);
    mem_w16(clock + 2, (u16)seconds);
    mem_w16(clock + 4, 0);
}

// N64 0x8009FB1C: out.x / out.z = (to - from) per frame: the x / z difference, divided by `frames` when it is
// not 0; out.y is not written.
// Revenge: vec_xz_step (0x800D3838). No difference found.
void vec_xz_step(const Vec3 *from, const Vec3 *to, s16 frames, Vec3 *out) {
    out->x = to->x - from->x;
    out->z = to->z - from->z;
    if (frames != 0) {
        out->x = out->x / (f32)(s32)frames;
        out->z = out->z / (f32)(s32)frames;
    }
}

// N64 0x8009FB94: the x / z distance from `from` to `to`, returned; when `out` is not null it gets the record
// {dx, distance, dz, angle (s32, 4096 a turn)}.
// Revenge: vec_xz_dist_angle (0x800D3890). The distance and angle come from vec_to_polar(dx, dz, &distance,
// &angle) (vec2_len and vec_xz_angle) instead of an inline sqrt and atan2 x 4096 / 2pi.
f32 vec_xz_dist_angle(Vec3 *from, Vec3 *to, void *out) {
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;
    } record;  // sp+24
    record.dx = to->x - from->x;
    record.dz = to->z - from->z;
    vec_to_polar(record.dx, record.dz, &record.distance, &record.angle);
    if (out != nullptr)
        std::memcpy(out, &record, 16);  // copied word by word
    return record.distance;
}

// N64 0x8009FE04: whether `to` is within `radius` of `from` in x / z (distance <= radius); `out` gets
// vec_xz_dist_angle's record when not null.
// Revenge: dist_between (0x800D9DD4) is not the same function (it takes two wrestlers, uses their point_120 and
// a fixed 100 with a strict <); no generic counterpart found.
s32 xz_within(Vec3 *from, Vec3 *to, f32 radius, void *out) {
    if (vec_xz_dist_angle(from, to, out) <= radius)
        return 1;
    return 0;
}

// N64 0x800A0220: the three blend weights for a parameter t (used by the path follower ground_approach_step):
// out[0] = (1 - t)^2 / 2, out[1] = (1 - t) * t + 1/2, out[2] = t^2 / 2 (quadratic B-spline weights, despite the
// name). Mostly f64: only t*t is squared in f32 before widening. The constants 1.0 and 0.5 are built inline
// as f64 (the asm notes' "1.875" / "1.75" are the high halves read as f32).
// Revenge: quadratic_bspline_weights (0x800D4028). No difference found ((1 - t) is computed twice for out[0],
// the same value).
void quadratic_bspline_weights(f32 t, f32 *out) {
    out[0] = (f32)((1.0 - (f64)t) * (1.0 - (f64)t) * 0.5);
    out[1] = (f32)((1.0 - (f64)t) * (f64)t + 0.5);
    out[2] = (f32)((f64)(t * t) * 0.5);
}

// N64 0x800A08D4: the spirit meter's timers, by op `op`, with three s16 per-slot timers: g_spirit_drift_timer
// (the drift toward 50, 120 frames), g_special_timer (flags_lo 0x1000, SPECIAL, 900) and
// g_spirit_empty_timer (flags_lo 0x800, SPIRIT_EMPTY, 300). Returns 0, or for op 4 the SPECIAL timer.
// Revenge: spirit_update (0x800BF700).
// - Three timers here (Revenge has four: its finisher mode has no match here) and no opponent argument.
// - Op 0 sets the timers in another order (drift, special, empty).
// - Op 1 sets SPECIAL at spirit 100 and SPIRIT_EMPTY at spirit 0 (Revenge does neither here), does not reset
//   the other timers and has no "on the floor against a standing opponent" drain.
// - Op 2: a timer running out sets spirit to 50 for both modes, reloads its own timer and the drift timer
//   (Revenge reloads the other timers before counting and sets 70 for its special).
// - Op 3 touches only SPECIAL.
// Ops here:
// - 0: drift 120, special 900, empty 300.
// - 1 (not while flags_lo 0x1800, SPECIAL or SPIRIT_EMPTY): spirit 100 or more sets SPECIAL; spirit 0 or less
//   sets SPIRIT_EMPTY; otherwise every 120 frames the spirit moves toward 50: down 1 from above 50, up 3 below
//   31, up 2 from 31 to 49.
// - 2: SPECIAL counts its timer down; at 0 the bit is cleared, spirit = 50, timers special 900 and drift 120.
//   Then SPIRIT_EMPTY the same way (empty 300, drift 120).
// - 3: a hit while SPECIAL takes 60 off its timer.
// - 4: returns the SPECIAL timer.
s16 spirit_update(Wrestler *w, s16 op) {
    s8 slot = w->slot;  // sp+7
    // Switch on (s16)op, unsigned below 5 (jump table 0x800E7E80).
    switch ((u32)(s32)op) {
    case 0:
        mem_w16(A_SPIRIT_DRIFT_TIMER + 2 * (s32)slot, 120);
        mem_w16(A_SPECIAL_TIMER + 2 * (s32)slot, 900);
        mem_w16(A_SPIRIT_EMPTY_TIMER + 2 * (s32)slot, 300);
        return 0;
    case 1:
        // flags_hi is tested with mask 0 (the flags are one 64-bit word): only flags_lo counts.
        if (w->flags_lo & flags_lo::SpiritMode)  // SPECIAL | SPIRIT_EMPTY
            return 0;
        if (w->spirit >= 100) {
            w->flags_lo |= flags_lo::Special;  // (flags_hi is rewritten unchanged)
            return 0;
        }
        if (w->spirit <= 0) {
            w->flags_lo |= flags_lo::SpiritEmpty;  // (flags_hi is rewritten unchanged)
            return 0;
        }
        mem_w16(A_SPIRIT_DRIFT_TIMER + 2 * (s32)slot,
                (u16)(mem_s16(A_SPIRIT_DRIFT_TIMER + 2 * (s32)slot) - 1));
        if (mem_s16(A_SPIRIT_DRIFT_TIMER + 2 * (s32)slot) > 0)
            return 0;
        mem_w16(A_SPIRIT_DRIFT_TIMER + 2 * (s32)slot, 120);
        if (w->spirit >= 51)
            w->spirit = (s16)(w->spirit - 1);
        else if (w->spirit == 50)
            return 0;
        else if (w->spirit < 31)
            w->spirit = (s16)(w->spirit + 3);
        else
            w->spirit = (s16)(w->spirit + 2);  // ? 49 + 2 overshoots 50 (then drifts back down)
        return 0;
    case 2:
        if (w->flags_lo & flags_lo::Special) {
            mem_w16(A_SPECIAL_TIMER + 2 * (s32)slot, (u16)(mem_s16(A_SPECIAL_TIMER + 2 * (s32)slot) - 1));
            if (mem_s16(A_SPECIAL_TIMER + 2 * (s32)slot) <= 0) {
                w->flags_lo &= ~(u32)(flags_lo::Special | flags_lo::SpecialPosed);  // -12289 (flags_hi & -1: unchanged)
                w->spirit = 50;
                mem_w16(A_SPECIAL_TIMER + 2 * (s32)slot, 900);
                mem_w16(A_SPIRIT_DRIFT_TIMER + 2 * (s32)slot, 120);
            }
        }
        if (w->flags_lo & flags_lo::SpiritEmpty) {
            mem_w16(A_SPIRIT_EMPTY_TIMER + 2 * (s32)slot,
                    (u16)(mem_s16(A_SPIRIT_EMPTY_TIMER + 2 * (s32)slot) - 1));
            if (mem_s16(A_SPIRIT_EMPTY_TIMER + 2 * (s32)slot) <= 0) {
                w->flags_lo &= ~(u32)flags_lo::SpiritEmpty;  // -2049 (flags_hi & -1: unchanged)
                w->spirit = 50;
                mem_w16(A_SPIRIT_EMPTY_TIMER + 2 * (s32)slot, 300);
                mem_w16(A_SPIRIT_DRIFT_TIMER + 2 * (s32)slot, 120);
            }
        }
        return 0;
    case 3:
        if (w->flags_lo & flags_lo::Special)
            mem_w16(A_SPECIAL_TIMER + 2 * (s32)slot, (u16)(mem_s16(A_SPECIAL_TIMER + 2 * (s32)slot) - 60));
        return 0;
    case 4:
        return mem_s16(A_SPECIAL_TIMER + 2 * (s32)slot);
    default:
        // ? The original returns without setting v0 (whatever the caller left there); the decomp returns 0.
        return 0;
    }
}

// N64 0x800A0E30: forgets the current animation (anim_id = -1), so the next wrestler_set_anim starts its
// animation even when it is the same one.
// Revenge: wrestler_anim_invalidate (0x800D4270). No difference found.
void wrestler_anim_invalidate(Wrestler *w) {
    w->anim_id = -1;
}

// N64 0x800A1C98: this frame's animation side effects: end_pose from the animation player's pose class
// (+0x35F), the facing turned by the player's yaw delta (+0x358, s32), then the location change
// (anim_end_height).
// Revenge: anim_end_apply (0x800D4AD0). No difference found.
void anim_end_apply(Wrestler *w) {
    w->end_pose = w->anim_player[7];  // +0x35F: AnimPlayer.pose_class
    // lw of anim_player +0..3 (AnimPlayer.yaw_delta; a byte array kept in N64 order): big-endian word.
    u32 yaw_delta = (u32)w->anim_player[0] << 24 | (u32)w->anim_player[1] << 16 |
                    (u32)w->anim_player[2] << 8 | w->anim_player[3];
    w->facing = angle_add(w->facing, (s32)yaw_delta);
    anim_end_height(w);
}

// N64 0x800A1D00: applies the location the animation player asks for (+0x35E, AnimPlayer.location): clears
// flags_lo 0x1C and sets one of its bits with the matching height (pos.y). (flags_hi is read, ANDed with -1 and
// written back unchanged each time: the flags are handled as one 64-bit word.)
// Revenge: anim_end_height (0x800D4B10). Other masks (0x1C / 0x04 / 0x10 / 0x08 here); case 2 writes the flags
// before pos.y (Revenge writes pos.y first; no effect on the result).
// - 1: flags_lo 0x04 (in the ring), pos.y 90.
// - 2: flags_lo 0x10 (on the floor), pos.y 0.
// - 3: flags_lo 0x08 (on the apron?), pos.y 90.
// - Anything else: nothing.
void anim_end_height(Wrestler *w) {
    switch (w->anim_player[6]) {  // +0x35E, lbu
    case 1:
        w->flags_lo &= ~(u32)flags_lo::AnyPlace;  // -29: the location bits
        w->flags_lo |= flags_lo::InRing;
        w->pos.y = 90.0f;
        break;
    case 2:
        w->flags_lo &= ~(u32)flags_lo::AnyPlace;
        w->flags_lo |= flags_lo::OnFloor;
        w->pos.y = 0.0f;
        break;
    case 3:
        w->flags_lo &= ~(u32)flags_lo::AnyPlace;
        w->flags_lo |= flags_lo::OnApron;
        w->pos.y = 90.0f;
        break;
    default:
        break;
    }
}

// N64 0x800A1EEC: the base animation id of kind `kind` for w: 0 walk, 1 idle, 2 block, 3..8 block-hit
// variants, picked by the stance style (the wrestler header's traits bits 0x04..0x20), the weapon flags, the
// injured body region and, for kinds 0 and 1, the distance `dist` (compared with 350 / 355 as f64).
// Revenge: anim_pick (0x800D4D44).
// - Four styles (traits bits 0x04..0x20 of the header at attrs +0x1C, not seven of attrs +0x3C); kinds 0..8
//   only (no 9..12).
// - No flags_lo 0x01 test before the injury check; the injury threshold is 26 (Revenge 25).
// - The injured rows, block rows and walk/idle rows are all in one table (g_base_anims).
// - Far walk/idle ids 2928 / 2929 and the anim_id kept is 0xB71; weapon ids 3254 / 3246 and 3253 / 3245 by
//   flags_hi 0x2000 / 0x4000.
// Here:
// - The style (sp+30) is the highest of traits bits 0x04 / 0x08 / 0x10 / 0x20 that is set: 0 .. 3.
// - Kinds 2..8: the style's entry of g_base_anims +0x20 .. +0x50 (8 bytes apart).
// - Kind 0: flags_hi 0x2000 (weapon) gives 3254 (flags_hi 0x4000) or 3246; a condition below 26 of the slot's
//   g_injury_region gives that region's entry of g_base_anims +0x10; dist below 350 gives the style's entry of
//   g_base_anims; above 355, or anim_id 0xB71, gives 2928; else the style's entry of g_base_anims.
// - Kind 1: the same with 3253 / 3245, g_base_anims +0x18, the style's entry of g_base_anims +0x08 and 2929.
s16 anim_pick(Wrestler *w, s16 kind, f32 dist) {
    // ? The original leaves the style (sp+30) uninitialised when none of the traits bits 0x04..0x20 is set
    // (bit 0x04 sets it to 0); the decomp starts it at 0.
    s16 style = 0;
    // WrestlerHeader.traits (+0x1C of the header at attrs, an RDRAM address).
    if (mem_u32(w->attrs + 0x1C) & 0x4)
        style = 0;
    if (mem_u32(w->attrs + 0x1C) & 0x8)
        style = 1;
    if (mem_u32(w->attrs + 0x1C) & 0x10)
        style = 2;
    if (mem_u32(w->attrs + 0x1C) & 0x20)
        style = 3;

    s16 region;     // sp+26
    s16 condition;  // sp+28
    // Jump table 0x800E7F18 on kind read with lhu (u16), unsigned below 9.
    switch ((u16)kind) {
    case 2:
        return mem_s16(A_BASE_ANIMS + 0x20 + 2 * (s32)style);
    case 3:
        return mem_s16(A_BASE_ANIMS + 0x28 + 2 * (s32)style);
    case 4:
        return mem_s16(A_BASE_ANIMS + 0x30 + 2 * (s32)style);
    case 5:
        return mem_s16(A_BASE_ANIMS + 0x38 + 2 * (s32)style);
    case 6:
        return mem_s16(A_BASE_ANIMS + 0x40 + 2 * (s32)style);
    case 7:
        return mem_s16(A_BASE_ANIMS + 0x48 + 2 * (s32)style);
    case 8:
        return mem_s16(A_BASE_ANIMS + 0x50 + 2 * (s32)style);
    case 0:
        // flags_hi / flags_lo as one 64-bit word; the flags_lo masks are 0.
        if (w->flags_hi & flags_hi::HoldingWeapon) {
            if (w->flags_hi & flags_hi::OneHandedWeapon)
                return 3254;
            return 3246;
            // (unreachable in the original: a branch on to kind 1's code)
        }
        region = (s16)mem_s8(A_WEAKEST_REGION + (s32)w->slot);
        condition = wrestler_region_condition(w, region);
        if (condition < 26)
            return mem_s16(A_BASE_ANIMS + 0x10 + 2 * (s32)region);  // injured walk
        if ((f64)dist < 350.0)
            return mem_s16(A_BASE_ANIMS + 2 * (s32)style);
        if (355.0 < (f64)dist)
            return 2928;
        if (w->anim_id == 0xB71)
            return 2928;
        return mem_s16(A_BASE_ANIMS + 2 * (s32)style);
    case 1:
        if (w->flags_hi & flags_hi::HoldingWeapon) {
            if (w->flags_hi & flags_hi::OneHandedWeapon)
                return 3253;
            return 3245;
            // (unreachable in the original: a branch on to the function's end)
        }
        region = (s16)mem_s8(A_WEAKEST_REGION + (s32)w->slot);
        condition = wrestler_region_condition(w, region);
        if (condition < 26)
            return mem_s16(A_BASE_ANIMS + 0x18 + 2 * (s32)region);  // injured idle
        if ((f64)dist < 350.0)
            return mem_s16(A_BASE_ANIMS + 0x08 + 2 * (s32)style);
        if (355.0 < (f64)dist)
            return 2929;
        if (w->anim_id == 0xB71)
            return 2929;
        return mem_s16(A_BASE_ANIMS + 0x08 + 2 * (s32)style);
    default:
        // ? Kinds 9 and up: the original returns without setting v0 (whatever was left there); the decomp
        // returns 0.
        return 0;
    }
}

// N64 0x800A2400: the animation id of part `part` of w's current move: the move's first animation index
// (s16 g_move_anim_first by move_num) plus part, looked up in w's move set's animation list
// (g_moveset_anims + 8, 0x4D0 bytes a set, the set being move_slot), plus 3458 (0xD82).
// Revenge: anim_style (0x800D5438). The index table is s16 here (u16 there), the list entry is read as s16
// (u16 there), the sets are 0x4D0 bytes at 0x800F1F68 (1536 at 0x8007C5B8) and the offset is 3458 (4363).
s16 anim_style(Wrestler *w, s16 part) {
    s16 index = (s16)(mem_s16(A_MOVE_ANIM_FIRST + 2 * (s32)w->move_num) + part);  // sp+4
    s8 moveset = w->move_slot;  // lb at +0x370
    s16 anim = (s16)(mem_s16(A_MOVE_ANIMS + 8 + 0x4D0 * (s32)moveset + 2 * (s32)index) + 3458);  // sp+6
    return anim;
}

// N64 0x800A28D4: the angle from w's point_120 to the fixed point for ring side `side` (f32 x, z pairs at
// 0x800E6FF0, 8 bytes an entry; the middle of that side's ropes), from vec_xz_angle.
// Revenge: aim_at_side_point (0x800D6610). The table is 0x800E6FF0 with z at +4 of each entry (Revenge's
// table at 0x800E3C50 is read through two names).
s32 aim_at_side_point(Wrestler *w, s16 side) {
    f32 dx = mem_f32(A_RING_CORNERS + 8 * (s32)side) - w->point_120.x;  // sp+28; side point x
    f32 dz = mem_f32(A_RING_CORNERS_Z + 8 * (s32)side) - w->point_120.z;  // sp+24; side point z
    return vec_xz_angle(dx, dz);
}

// N64 0x800A365C: one step of the current slot's ground approach.
// - t (per slot, f32 at 0x800F0690) is held at 1.0 at most.
// - The weights of t (quadratic_bspline_weights) blend the plan's three points (16 bytes apart; x at +0, z at
//   +8) into w's pos.x / pos.z.
// - Returns 1 when t has reached 1.0, else adds the slot's step (0x800F06A0) to t and returns 0.
// Revenge: ground_approach_step (0x800D732C). Other addresses (t 0x800F0690, step 0x800F06A0); the weights
// come from quadratic_bspline_weights (Revenge's quadratic_bspline_weights); the slot is re-read for each access.
s32 ground_approach_step(Wrestler *w, u32 plan) {
    f32 weights[3];  // sp+28
    if (1.0 <= (f64)mem_f32(A_APPROACH_T + 4 * (s32)g_cur_slot))
        mem_wf32(A_APPROACH_T + 4 * (s32)g_cur_slot, 1.0f);
    quadratic_bspline_weights(mem_f32(A_APPROACH_T + 4 * (s32)g_cur_slot), weights);
    w->pos.x = weights[2] * mem_f32(plan + 32) +
               (weights[0] * mem_f32(plan + 0) + weights[1] * mem_f32(plan + 16));
    w->pos.z = weights[2] * mem_f32(plan + 40) +
               (weights[0] * mem_f32(plan + 8) + weights[1] * mem_f32(plan + 24));
    if (1.0 <= (f64)mem_f32(A_APPROACH_T + 4 * (s32)g_cur_slot))
        return 1;
    u32 t_addr = A_APPROACH_T + 4 * (s32)g_cur_slot;  // approach t of the slot
    mem_wf32(t_addr, mem_f32(t_addr) + mem_f32(A_APPROACH_DT + 4 * (s32)g_cur_slot));  // + the slot's step
    return 0;
}

// N64 0x800A5658: the xz distance and angle from a's point_120 to b's point_120; stores the angle in *angle and
// the distance in *distance, each only when its pointer is non-null.
// Revenge: wrestler_dist_angle (0x800A712C). No difference found.
void wrestler_dist_angle(Wrestler *a, Wrestler *b, s32 *angle, f32 *distance) {
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;
    } offset;  // sp+24: vec_xz_dist_angle's out record
    vec_xz_dist_angle(&a->point_120, &b->point_120, &offset);
    if (angle != nullptr)
        *angle = offset.angle;  // sp+36
    if (distance != nullptr)
        *distance = offset.distance;  // sp+28
}

// N64 0x800A57D8: sets up a slide of w's point_120 to *target over `frames` frames: vec_xz_step writes the
// per-frame step into step_vec (+0x32C).
// Revenge: wrestler_slide_to (0x800A72FC). No difference found.
void wrestler_slide_to(Wrestler *w, Vec3 *target, s16 frames) {
    vec_xz_step(&w->point_120, target, frames, &w->step_vec);
}

// N64 0x800A63F8: sets w's current move: move_slot (+0x370) = slot and move_num (+0x372) = move, then unpacks
// the move's 24-byte record from the move sets (A_MOVESET_MOVES + 8 + move_slot * 5336 + move * 24) into
// move_params (+0x378) and move (+0x398).
// Revenge: wrestler_start_move (0x800A7C40). The records are the per-slot move-set file at 0x800F32A0 (5336 bytes
// per slot, records from +8); there is no favourite-move flag (Revenge sets flags_hi 0x40000000 from the move's
// flag 0x8000 for moves below 239): the function ends after the unpack.
void wrestler_start_move(Wrestler *w, s8 slot, s16 move) {
    w->move_slot = slot;  // sb +0x370
    w->move_num = move;   // sh +0x372
    // move_slot is read back with lb; the move from the argument (lh).
    move_record_unpack(w->move_params,
                       A_MOVESETS + (u32)((s32)w->move_slot * 5336 + (s32)move * 24) + 8u);
}

// N64 0x800A6514: unpacks a 24-byte packed move record (RDRAM at rec, six words W0-W5) into the move parameter
// bytes at params (w->move_params, N64 byte order: the two halfwords big-endian) and the word at params + 32
// (w->move).
// Revenge: move_record_unpack (0x800A7D64). Three damage fields are 4 bits wide here: +16 is (W3 >> 28) & 0xF
// (& 7 there), +17 is W4 & 0xF (& 7), +18 is (W4 >> 4) & 0xF ((W4 >> 3) & 7); the flags word at +32 is
// (W4 >> 8) & 0xFFFFFF (W4 >> 6 there). Every other field and the sign extensions are the same.
// - The 6-bit fields at +5, +6, +28, +29, +22 are sign-extended in that order (bit 0x20 copies into 0xC0).
void move_record_unpack(u8 *params, u32 rec) {
    u32 halfword;
    halfword = mem_u32(rec + 0) & 0x7FF;  // sh +0: move_id
    params[0] = (u8)(halfword >> 8);
    params[1] = (u8)halfword;
    halfword = (mem_u32(rec + 20) >> 5) & 0xFFF;  // sh +2: end_value
    params[2] = (u8)(halfword >> 8);
    params[3] = (u8)halfword;
    params[4] = (u8)((mem_u32(rec + 0) >> 11) & 0x3F);   // power
    params[5] = (u8)((mem_u32(rec + 0) >> 17) & 0x3F);   // spirit_atk
    params[6] = (u8)((mem_u32(rec + 0) >> 23) & 0x3F);   // spirit_def
    params[7] = (u8)(mem_u32(rec + 4) & 0x7);            // f07
    params[8] = (u8)((mem_u32(rec + 4) >> 3) & 0x7);     // f08
    params[9] = (u8)((mem_u32(rec + 4) >> 6) & 0x7);     // atk_part
    params[10] = (u8)((mem_u32(rec + 4) >> 9) & 0x7);    // target_region
    params[11] = (u8)(mem_u32(rec + 8) & 0x1F);          // hit_joint
    params[12] = (u8)((mem_u32(rec + 8) >> 5) & 0x1F);   // hit_joint2
    params[13] = (u8)((mem_u32(rec + 8) >> 10) & 0x1F);  // hit_joint3
    params[14] = (u8)(mem_u32(rec + 20) & 0x1F);         // aim_joint
    params[15] = (u8)((mem_u32(rec + 12) >> 22) & 0x7);  // hit_reaction
    params[16] = (u8)((mem_u32(rec + 12) >> 28) & 0xF);  // dmg_head
    params[17] = (u8)(mem_u32(rec + 16) & 0xF);          // dmg_body
    params[18] = (u8)((mem_u32(rec + 16) >> 4) & 0xF);   // dmg_arms
    params[19] = (u8)((mem_u32(rec + 4) >> 28) & 0xF);   // dmg_legs
    params[20] = (u8)((mem_u32(rec + 4) >> 12) & 0xF);   // dmg_region4
    params[21] = (u8)((mem_u32(rec + 12) >> 25) & 0x7);  // reaction_variant
    params[22] = (u8)((mem_u32(rec + 12) >> 16) & 0x3F); // dive_value
    params[23] = (u8)(mem_u32(rec + 12) & 0xFF);         // next_slot
    params[24] = (u8)((mem_u32(rec + 8) >> 20) & 0x3F);  // f18
    params[25] = (u8)((mem_u32(rec + 8) >> 15) & 0x1F);  // f19
    params[26] = (u8)((mem_u32(rec + 12) >> 8) & 0xFF);  // dive_pct
    params[27] = (u8)((mem_u32(rec + 8) >> 26) & 0x3F);  // followup_190
    params[28] = (u8)((mem_u32(rec + 4) >> 16) & 0x3F);  // meter_atk
    params[29] = (u8)((mem_u32(rec + 4) >> 22) & 0x3F);  // meter_def
    // sw +32: past move_params, the Wrestler's `move` word (host order, a named field)
    u32 move_word = (mem_u32(rec + 16) >> 8) & 0xFFFFFF;
    std::memcpy(params + 32, &move_word, 4);
    // Each test reads the byte with lb; the bit tested is the same for u8.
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

// N64 0x800A9ED0: state 0x12: running on the floor into a ring post. Plays animation 3314 (mode 3); at its end
// the generic move 10 is set, its hit lands on the wrestler with the opponent as attacker, the last frame is
// applied, the wrestler goes neutral by pose and the move's aftermath is checked with the opponent as attacker.
// Revenge: state_13_run_knockout_fall (0x8009FC0C). Animation 3314 (4199 there); no move statistics are counted
// for the opponent (Revenge's move_stat_count(opponent, 82) and move_use_count(opponent)).
void state_12_run_knockout_fall() {
    wrestler_set_anim(g_cur_wrestler, 3314, 3);
    if (g_cur_wrestler->anim_frames_left > 0)
        return;
    wrestler_set_generic_move(g_cur_wrestler, 10);  // generic move 10
    apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);  // result unused
    anim_end_apply(g_cur_wrestler);
    wrestler_settle_pose(g_cur_wrestler);
    move_aftermath_check(g_cur_opponent, g_cur_wrestler, 2);  // result unused
}

// N64 0x800AA3F8: state 0x14: a crash into the corner. The wrestler is put on the corner spot for its dir,
// plays animation 3008 and turns toward the side's angle; at the end of the animation the generic move 12 hits
// the wrestler itself, it faces the side's second angle and goes to 0x27 at once.
// Revenge: state_15_turning_in_corner (0x800A0044). The tables are 0x800E7010 (f32 x, z per dir), 0x800E7050
// and 0x800E7060 (s32 per dir); animation 3008 (3842 there); on arriving it counts statistics 37, ends the
// move (move_use_count) and counts 38, where Revenge counts 77 and calls move_use_count.
// - Every frame: keep_in_bounds_self(2.0, 0, 2).
// - Step 0: pos.x / pos.z from the corner spot for dir, animation 3008 (mode 0), turn toward the s32 at
//   0x800E7050 + 4 x dir by 341; when there: move_stat_count(w, NULL, 37), move_use_count,
//   move_stat_count(w, NULL, 38), step 1.
// - Step 1: at the end of the animation: generic move 12, apply_damage(w, w, w), facing from the s32 at
//   0x800E7060 + 4 x dir, state 0x27 now.
void state_14_turning_in_corner() {
    keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 2);
    s16 step = g_cur_wrestler->state_step;
    if (step == 0) {
        // 0x800E7010: corner positions (f32 x, z per dir, 8 bytes each); dir is not checked by the original.
        g_cur_wrestler->pos.x = mem_f32(A_CORNER_SPOTS + 8u * (u32)(s32)g_cur_wrestler->dir);
        g_cur_wrestler->pos.z = mem_f32(A_CORNER_SPOTS_Z + 8u * (u32)(s32)g_cur_wrestler->dir);
        wrestler_set_anim(g_cur_wrestler, 3008, 0);
        // s32 per dir at 0x800E7050 (Revenge's 0x800E3CB0 table)
        if (wrestler_turn_toward(g_cur_wrestler, mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)g_cur_wrestler->dir), 341, 0)
            != 0) {
            move_stat_count(g_cur_wrestler, nullptr, 37);
            move_use_count(g_cur_wrestler);
            move_stat_count(g_cur_wrestler, nullptr, 38);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        }
    } else if (step == 1) {
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(g_cur_wrestler, 12);  // generic move 12
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_wrestler);  // result unused
        // s32 per dir at 0x800E7060 (Revenge's 0x800E3CC0 table)
        g_cur_wrestler->facing = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)g_cur_wrestler->dir);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
    }
}

// N64 0x800AAAB8: state 0x17: the SPECIAL activation pose. Marks SPECIAL as shown (flags_lo 0x2000), drops a held
// weapon and plays animation 3421 (mode 3), or 3422 (mode 2) on the apron; the pose can be cut short by run, R,
// strike, grapple, L or C-up input, else at its end the wrestler goes to 0x27.
// Revenge: state_18_corner_taunt (0x800A0FFC). Not the same function: Revenge's state plays scripted move 192
// with pair_scripted_place / pair_slide_step; this one is decompiled from the asm alone.
// - Step 0: flags_lo |= 0x2000, weapon_drop, animation by flags_lo 0x8 (apron), step 1.
// - Step 1: input_run, input_r, input_strike, input_grapple, input_l, input_cup_opponent in turn, stopping at
//   the first that takes over; otherwise keep_in_bounds_self(4.0, 0, 2) and, at the end of the animation, the
//   last frame is applied and the state goes to 0x27 now.
void state_17_special_pose() {
    s16 step = g_cur_wrestler->state_step;
    if (step == 0) {
        g_cur_wrestler->flags_lo |= flags_lo::SpecialPosed;  // the 64-bit or (flags_hi | 0)
        weapon_drop(g_cur_wrestler);
        // The 64-bit test of 0x8 (flags_hi & 0): on the apron
        if (g_cur_wrestler->flags_lo & flags_lo::OnApron)
            wrestler_set_anim(g_cur_wrestler, 3422, 2);
        else
            wrestler_set_anim(g_cur_wrestler, 3421, 3);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
    } else if (step == 1) {
        // g_opp_dist's word goes in a3 (f32 in an integer register).
        if (input_run(g_cur_wrestler, g_cur_opponent, g_cur_buttons, mem_f32(A_OPP_DISTANCE)) != 0)
            return;
        if (input_r(g_cur_wrestler, g_cur_opponent, g_cur_buttons, mem_f32(A_OPP_DISTANCE)) != 0)
            return;
        if (input_strike(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL) != 0)
            return;
        if (input_grapple(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL) != 0)
            return;
        if (input_l(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL) != 0)
            return;
        if (input_cup_opponent(g_cur_wrestler, g_cur_opponent, g_cur_buttons, A_OPP_REL) != 0)
            return;
        keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 2);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
    }
}

// N64 0x800AAD54: state 0x18: L against a runner. Starts move 145 of the wrestler's own slot; inside the move's
// frame window, a running opponent (flags_lo 0x4000) whose point_120 is within 90 of the wrestler's and whose
// facing differs from the angle toward it by more than 256 is tripped: it goes to state 0x19 with flags_lo
// 0x2000000 and pair_other = this slot, and the wrestler gains the move's spirit. At the end of the animation
// (steps 1 and 2) the last frame is applied and the state goes to 0x27.
// Revenge: state_19_ducking_runner (0x800A110C). The same role, other code:
// - the move is set with wrestler_start_move(slot, 145) and its animation 0 (Revenge picks 3660-3662 by a
//   header byte or a roll);
// - the window is anim_player[ap::HitStart]..[9] as there;
// - the runner test is flags_lo 0x4000 alone (no state 3 / 4 checks);
// - the distance and angle come from xz_within on the two point_120s (not the context globals);
// - the angle test is abs > 256 (Revenge: abs - 256 >= 1537 unsigned);
// - no flags86 bit, no move counts;
// - the state ends by the animation end with anim_end_apply + state 0x27 (Revenge: wrestler_to_recover every
//   frame).
// - Step 0: wrestler_start_move(g_cur_slot, 145), animation anim_style(w, 0) (mode 3), step 1.
// - Step 1: the trip test above (step 2 on a trip); then the end-of-animation check.
// - Step 2: the end-of-animation check.
void state_18_ducking_runner() {
    s16 step = g_cur_wrestler->state_step;
    if (step == 0) {
        wrestler_start_move(g_cur_wrestler, g_cur_slot, 145);
        s16 anim = anim_style(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    if (step == 1) {
        Wrestler *w = g_cur_wrestler;
        // The move's window: anim_player +8 .. +9 (lbu, signed compare against the s16 frame)
        // The 64-bit test of 0x4000 (flags_hi & 0): the opponent is running
        if (!(w->anim_frame < (s32)w->anim_player[ap::HitStart]) && !((s32)w->anim_player[ap::HitEnd] < w->anim_frame) &&
            (g_cur_opponent->flags_lo & flags_lo::Running)) {
            struct {
                f32 dx;
                f32 distance;
                f32 dz;
                s32 angle;
            } rel;  // sp+44: vec_xz_dist_angle's out record, through xz_within
            if (xz_within(&g_cur_wrestler->point_120, &g_cur_opponent->point_120, 90.0f, &rel) != 0) {
                s32 diff = angle_diff(g_cur_opponent->facing, rel.angle);
                s32 abs_diff = abs_i(diff);
                // The original tests abs_diff > 256, then (when not) abs_diff > 1792, which cannot hold then.
                if (abs_diff >= 257 || abs_diff >= 1793) {
                    wrestler_set_state(g_cur_opponent, state::RunnerHopOver);  // 0x19: tripped
                    g_cur_opponent->flags_lo |= flags_lo::Updated;  // the 64-bit or (flags_hi | 0)
                    g_cur_opponent->pair_other = g_cur_slot;  // sb +0x341
                    wrestler_add_spirit(g_cur_wrestler, (s8)g_cur_wrestler->move_params[5]);  // +0x37D spirit_atk, lb
                    g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
                }
            }
        }
    } else if (step != 2) {
        return;
    }
    if (g_cur_wrestler->anim_frames_left > 0)
        return;
    anim_end_apply(g_cur_wrestler);
    wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
}

// N64 0x800ACE04: handler of state 0x30 (being covered); only calls its body, state_30_pin_start_defender_body
// (0x800CF584).
// Revenge: state_37_pin_start_defender (0x800A2D6C). No difference found.
void state_30_pin_start_defender() {
    state_30_pin_start_defender_body();
}

// N64 0x800AE000: state 0x4A: the attacker of the move that ends a strike combo, with the mid-move reversal swap.
// - The pair follows the opponent (scale 4.0, joints 0xFFFFE) every frame.
// - While the opponent's flags_lo lacks 0x40000, at anim_frame == anim_player[14] (reversal_frame) with the
//   opponent's flags_lo 0x80000 set: own flags_lo |= 0x40000 and the opponent's move animation 1 (mode 1).
// - The hit lands at anim_frames_left == 1 (apply_damage(w, w, opponent)).
// - At the animation's end: move_use_count; unless move_chain_check goes on, the last frame is applied, state
//   0x27 now, then flags_lo 0x4000000 (the grapple lead) is cleared and pair_slot = -1.
// Revenge: state_51_chain_move_attacker (0x800A3A74). The reversal frame is anim_player[14] (Revenge [16]); the
// bits are 0x40000 / 0x80000 / 0x4000000 here; the move animation comes from anim_style; the end calls
// move_use_count (Revenge move_use_count), and the lead bit and pair_slot are cleared after the state change
// (before it in Revenge).
void state_4A_chain_move_attacker() {
    pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
    // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
    if (!(g_cur_opponent->flags_lo & flags_lo::ReversalPlayed) &&
        g_cur_wrestler->anim_frame == (s32)g_cur_wrestler->anim_player[14] &&  // +0x366, lbu
        (g_cur_opponent->flags_lo & flags_lo::MoveReversal)) {
        g_cur_wrestler->flags_lo |= flags_lo::ReversalPlayed;  // flags_hi | 0: the reversal is played
        s16 anim = anim_style(g_cur_opponent, 1);
        wrestler_set_anim(g_cur_wrestler, anim, 1);
    }
    if (g_cur_wrestler->anim_frames_left == 1)
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_opponent);  // result unused
    if (g_cur_wrestler->anim_frames_left > 0)
        return;
    move_use_count(g_cur_wrestler);
    if (move_chain_check(g_cur_wrestler, g_cur_opponent) != 0)
        return;
    anim_end_apply(g_cur_wrestler);
    wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
    g_cur_wrestler->flags_lo &= ~flags_lo::PairLeader;  // drop the grapple lead (flags_hi & 0xFFFFFFFF)
    g_cur_wrestler->pair_slot = -1;  // sb +0x352
}

// N64 0x800AE1FC: state 0x4B: the receiver of the combo-ending move; swaps to 0x4A when the attacker is reversed.
// - (unreachable in effect: a test of g_cur_wrestler2's anim_frame < 10, != g_cur_opponent2's anim_frame and
//   g_cur_opponent2's state != 0x4A guards nothing; both ways go on to the code below.)
// - The pair follows the opponent (scale 4.0, joints 0xFFFFE) every frame.
// - When the opponent's flags_lo has 0x40000 (reversed), the two swap: this wrestler takes its move animation 0
//   (mode 1), goes to 0x4A, the opponent to 0x4B; own flags_lo |= 0x4000000 (the lead), the opponent's cleared;
//   pair_slot = g_cur_opp_slot, the opponent's pair_slot -1 and pair_other = this slot.
// - At the animation's end: last frame applied, neutral by pose, move_aftermath_check(opponent, w, 2).
// Revenge: state_52_chain_move_defender (0x800A3BFC). The bits are 0x40000 / 0x4000000 here; the animation comes
// from anim_style; the end runs wrestler_settle_pose (Revenge wrestler_settle_pose); the empty test
// at the start is not in Revenge.
void state_4B_chain_move_defender() {
    // The original reads g_cur_wrestler2 (0x800F1670) / g_cur_opponent2 (0x800F1674) here and branches on
    // anim_frame < 10, the two anim_frames differing and the opponent's state != 74, to the same place either way.
    pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
    // The 64-bit test of 0x40000 (flags_hi & 0): the attacker was reversed
    if (g_cur_opponent->flags_lo & flags_lo::ReversalPlayed) {
        s16 anim = anim_style(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        wrestler_set_state(g_cur_wrestler, state::ChainMoveAttacker);  // 0x4A
        wrestler_set_state(g_cur_opponent, state::ChainMoveDefender);  // 0x4B
        g_cur_wrestler->flags_lo |= flags_lo::PairLeader;  // the grapple lead (flags_hi | 0)
        g_cur_opponent->flags_lo &= ~flags_lo::PairLeader;  // flags_hi & 0xFFFFFFFF
        g_cur_wrestler->pair_slot = g_cur_opp_slot;  // sb +0x352
        g_cur_opponent->pair_slot = -1;
        g_cur_opponent->pair_other = g_cur_slot;  // sb +0x341
    }
    if (g_cur_wrestler->anim_frames_left > 0)
        return;
    anim_end_apply(g_cur_wrestler);
    wrestler_settle_pose(g_cur_wrestler);
    move_aftermath_check(g_cur_opponent, g_cur_wrestler, 2);  // result unused
}

// N64 0x800AE524: state 0x4D: the receiver of a chained move: follows the opponent and, when the animation ends,
// applies the last frame, goes neutral by pose and checks the move's aftermath with the opponent as attacker.
// Revenge: state_54_carry_move_defender (0x800A3E54). The end runs wrestler_settle_pose (Revenge
// wrestler_settle_pose); an empty test at the start is not in Revenge.
void state_4D_carry_move_defender() {
    // The original reads g_cur_wrestler2 (0x800F1670) / g_cur_opponent2 (0x800F1674) here and branches on
    // anim_frame < 10, the two anim_frames differing and the opponent's state != 76, to the same place either way.
    pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
    if (g_cur_wrestler->anim_frames_left > 0)
        return;
    anim_end_apply(g_cur_wrestler);
    wrestler_settle_pose(g_cur_wrestler);
    move_aftermath_check(g_cur_opponent, g_cur_wrestler, 2);  // result unused
}

// N64 0x800AE640: state 0x50, knocked down by a dive (the receiver): plays 3184 (3185 face down), takes the
// hit of rec_c's move, and at the end of the animation goes down (0x28) at step 1 with the time down
// lowered by 15, then runs the move's aftermath.
// Revenge: state_57_hit_while_down (0x800A3EF0). What differs:
// - flags_lo 0x10000 (lying) is set every frame, before the step switch;
// - two steps (0, 1), not three: no lying_anim_settle step first;
// - animations 3184 / 3185 (face down: flags_lo 0x8000), mode 6;
// - at the end, the time down (escape) is lowered before state_step is set to 1.
// - Step 0: the animation, apply_damage(rec_c, rec_c, self), step 1.
// - Step 1: kept in bounds (4.0); at the end of the animation its last frame, down (0x28) now, escape - 15,
//   step 1, move_aftermath_check(rec_c, self, 1).
void state_50_hit_while_down() {
    Wrestler *w = g_cur_wrestler;
    w->flags_lo |= flags_lo::Down;  // lying (a 64-bit OR with flags_hi unchanged in the original)
    switch (w->state_step) {
    case 0: {
        // The original also tests flags_hi & 0 (always clear): a 64-bit flag test split by the compiler.
        s16 anim;
        if ((w->flags_hi & 0) != 0 || (w->flags_lo & flags_lo::FaceDown) != 0)  // face down
            anim = 3185;
        else
            anim = 3184;
        wrestler_set_anim(w, anim, 6);
        apply_damage(g_cur_rec_c, g_cur_rec_c, w);
        w->state_step = (s16)(w->state_step + 1);
        break;
    }
    case 1:
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::LyingDown);  // 0x28
        w->escape = (s16)(w->escape - 15);  // lh / addiu / sh
        w->state_step = 1;
        move_aftermath_check(g_cur_rec_c, w, 1);
        break;
    }
}

// N64 0x800AEB30: state 0x52, the striker whose strike was caught: plays the receiving part (animation 1)
// of the blocker's counter move, placed against the blocker, following it; at the end of the animation the
// neutral state by pose and the move's aftermath.
// Revenge: state_5B_weapon_take_away_defender (0x800A4660) is not the same function (it hard-codes the
// weapon take-away animations by counter_bits); this is Revenge's state_59_strike_counter_defender
// (0x800A4274), from which it differs:
// - no move number copied from the opponent and no flagged-move path (Revenge's step 2), so the aftermath
//   is not gated on the move numbers matching;
// - step 0 ends the frame (Revenge falls through into step 1);
// - the end is anim_end_apply + wrestler_settle_pose.
// - Step 0: the opponent's move animation 1 in mode 2, pair_scripted_place against the opponent, step 1.
// - Step 1: pair_slide_step, pair_follow (4.0, 0, 0xFFFFE); at the end of the animation its last frame,
//   the neutral state by pose and move_aftermath_check(opponent, self, 2).
void state_52_strike_counter_defender() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s16 anim = anim_style(g_cur_opponent, 1);
        wrestler_set_anim(w, anim, 2);
        pair_scripted_place(w, g_cur_opponent);
        w->state_step = (s16)(w->state_step + 1);
        break;
    }
    case 1:
        pair_slide_step(w, nullptr);
        pair_follow(w, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        wrestler_settle_pose(w);
        move_aftermath_check(g_cur_opponent, w, 2);
        break;
    }
}

// N64 0x800AED80: handler of state 0x59 (a dive from the apron to the floor, move slot 176): only calls its
// body, state_59_apron_dive_move271_body (0x800BEFE0).
// Revenge: state_67_apron_dive_move271 (0x800A4F10). No difference found.
void state_59_apron_dive_move271() {
    state_59_apron_dive_move271_body();
}

// N64 0x800AEDA8: handler of state 0x5A (an apron move with slot 177, for wrestlers with header trait
// 0x20000): only calls its body, state_5A_apron_dive_move272_body (0x800BF268).
// Revenge: state_68_apron_dive_move272 (0x800A4F2C). No difference found.
void state_5A_apron_dive_move272() {
    state_5A_apron_dive_move272_body();
}

// N64 0x800AEDF8: handler of state 0x5C (a corner run ending in move slot 180, for wrestlers with header
// trait 0x80000): only calls its body, state_5C_running_flying_move_body (0x800BF43C).
// Revenge: state_6A_running_flying_move (0x800A4F64). No difference found.
void state_5C_running_flying_move() {
    state_5C_running_flying_move_body();
}

// N64 0x800AF2D0: state 0x68, a double-team move's leading attacker: placed by the victim, its own move
// (slot 107-111 by the double-team kind), the slide in, then the move with both pair partners, then
// unpaired into the settle state 0x27.
// Revenge: state_76_double_team_first_attacker (0x800A52CC). What differs:
// - the move slot is 107 / 108 (flags78 0x100, both in front; 108 with flags78 0x2), 109 / 110 (0x200,
//   both behind; 110 with 0x2) or 111 (0x400, one of each), the last bit set winning; Revenge moves
//   138 / 139 / 140;
// - the animation part is flags78 0x800 for kinds 0x300 and flags78 0x8 for kind 0x400 (Revenge 0x4000 /
//   0x40);
// - no move_stat_count / move_use_count;
// - the slot place table is 0x800F06E0 (16 bytes per slot);
// - at the end the flag cleared is flags_lo 0x04000000, before pair_slot / pair_slot2 are set to -1.
// - Step 0: double_team_place into this slot's record; the move; its animation part in mode 2; on into step 1.
// - Step 1: double_team_slide toward the opponent's record; done: step 2.
// - Step 2: pair_follow with the two pair partners (4.0, 0, 0xFFFFE); at the end of the animation flags_lo
//   0x04000000 off, pair_slot / pair_slot2 -1, the last frame, state 0x27 now.
void state_68_double_team_first_attacker() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        // this slot's 16-byte place record at 0x800F06E0 (Revenge's 0x800F9B18 table); slot read with lb
        double_team_place(w, g_cur_opponent, A_SLOT_PLACES + 16u * (u32)(s32)g_cur_slot);
        // the move slot (s16 local at sp+54): the last matching kind bit wins
        s16 move = 0;
        bool move_set = false;
        if (w->flags78 & flags78::DoubleTeamFront) {  // both in front
            if (w->flags78 & flags78::Strong)
                move = 108;
            else
                move = 107;
            move_set = true;
        }
        if (w->flags78 & flags78::DoubleTeamBothRear) {  // both behind
            if (w->flags78 & flags78::Strong)
                move = 110;
            else
                move = 109;
            move_set = true;
        }
        if (w->flags78 & flags78::DoubleTeamOneRear) {  // one in front, one behind
            move = 111;
            move_set = true;
        }
        // ? With none of the three bits the original passes its uninitialised stack local (sp+54).
        if (!move_set) WT_UNDECOMPILED("state_68_double_team_first_attacker: move slot from an uninitialised local (no flags78 0x100/0x200/0x400)");
        wrestler_start_move(w, g_cur_slot, move);
        // the animation part (s16 local at sp+52)
        s16 part = 0;
        bool part_set = false;
        if (w->flags78 & (flags78::DoubleTeamFront | flags78::DoubleTeamBothRear)) {
            if (w->flags78 & flags78::DoubleTeamSide1)
                part = 1;
            else
                part = 0;
            part_set = true;
        }
        if (w->flags78 & flags78::DoubleTeamOneRear) {
            if (w->flags78 & flags78::Rear)
                part = 1;
            else
                part = 0;
            part_set = true;
        }
        // ? With neither 0x300 nor 0x400 (flags78 re-read after wrestler_start_move) the original passes its
        // uninitialised stack local (sp+52).
        if (!part_set) WT_UNDECOMPILED("state_68_double_team_first_attacker: animation part from an uninitialised local (no flags78 0x300/0x400)");
        s16 anim = anim_style(w, part);
        wrestler_set_anim(w, anim, 2);
        w->state_step = (s16)(w->state_step + 1);
    }
        [[fallthrough]];
    case 1:
        if (double_team_slide(w, g_cur_opponent, g_cur_rec_d, A_SLOT_PLACES + 16u * (u32)(s32)g_cur_slot,
                              A_SLOT_PLACES + 16u * (u32)(s32)g_cur_opp_slot) != 0)
            w->state_step = (s16)(w->state_step + 1);
        break;
    case 2: {
        s32 first_slot = w->pair_slot;    // lb
        s32 second_slot = w->pair_slot2;  // lb
        // The original does not check the pair slots.
        if ((u32)first_slot >= 4) WT_UNDECOMPILED("state_68_double_team_first_attacker: pair_slot out of range");
        if ((u32)second_slot >= 4) WT_UNDECOMPILED("state_68_double_team_first_attacker: pair_slot2 out of range");
        pair_follow(w, &g_wrestlers[first_slot], &g_wrestlers[second_slot], 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            break;
        w->flags_lo &= ~flags_lo::PairLeader;  // the double-team pair leader bit off; flags_hi & -1 unchanged
        w->pair_slot = -1;
        w->pair_slot2 = -1;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        break;
    }
    }
}

// N64 0x800AF6B0: state 0x69, a double-team move's helping attacker: placed by the victim, the other part
// of the leader's (rec_d's) move, the slide in, then the move alongside the opponent and rec_d, with
// rec_d's move's spirit gain on the last frame, then the settle state 0x27.
// Revenge: state_77_double_team_partner (0x800A553C). What differs:
// - the animation part is flags78 0x800 for kinds 0x300 and flags78 0x8 for kind 0x400 (Revenge 0x4000 /
//   0x40), read from rec_d's move with anim_style;
// - no move_stat_count / move_use_count;
// - the slot place table is 0x800F06E0 (16 bytes per slot).
// - Step 0: double_team_place into this slot's record; the animation part from rec_d's move, mode 2; on
//   into step 1.
// - Step 1: double_team_slide toward the opponent's record; done: step 2.
// - Step 2: pair_follow(opponent, rec_d, 4.0, 0, 0xFFFFE); on frame 1 left, spirit by rec_d's move
//   spirit_atk; at the end of the animation the last frame and state 0x27 now.
void state_69_double_team_partner() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        // this slot's 16-byte place record at 0x800F06E0 (Revenge's 0x800F9B18 table); slot read with lb
        double_team_place(w, g_cur_opponent, A_SLOT_PLACES + 16u * (u32)(s32)g_cur_slot);
        // the animation part (s16 local at sp+54)
        s16 part = 0;
        bool part_set = false;
        if (w->flags78 & (flags78::DoubleTeamFront | flags78::DoubleTeamBothRear)) {
            if (w->flags78 & flags78::DoubleTeamSide1)
                part = 1;
            else
                part = 0;
            part_set = true;
        }
        if (w->flags78 & flags78::DoubleTeamOneRear) {
            if (w->flags78 & flags78::Rear)
                part = 1;
            else
                part = 0;
            part_set = true;
        }
        // ? With neither 0x300 nor 0x400 the original passes its uninitialised stack local (sp+54).
        if (!part_set) WT_UNDECOMPILED("state_69_double_team_partner: animation part from an uninitialised local (no flags78 0x300/0x400)");
        s16 anim = anim_style(g_cur_rec_d, part);
        wrestler_set_anim(w, anim, 2);
        w->state_step = (s16)(w->state_step + 1);
    }
        [[fallthrough]];
    case 1:
        if (double_team_slide(w, g_cur_opponent, g_cur_rec_d, A_SLOT_PLACES + 16u * (u32)(s32)g_cur_slot,
                              A_SLOT_PLACES + 16u * (u32)(s32)g_cur_opp_slot) != 0)
            w->state_step = (s16)(w->state_step + 1);
        break;
    case 2:
        pair_follow(w, g_cur_opponent, g_cur_rec_d, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left == 1) {
            // rec_d +0x37D (move_params[5], MoveParams.spirit_atk), read with lb
            wrestler_add_spirit(w, (s8)g_cur_rec_d->move_params[5]);
        }
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        break;
    }
}

// N64 0x800AFB54: state 0x6B, the blocker side of a strike caught from the floor (slot 131): the scripted
// pull's placement and animation, the slide to the record's facing, then the move kept in bounds from frame
// 44, unpaired into the settle state 0x27 at its end.
// Revenge: state_79_grapple_from_floor_attacker (0x800A58BC). What differs:
// - the placement is floor_grapple_anim with the facing word of this slot's 0x800F06E0 record (+12);
// - no move_stat_count / move_use_count, and no hit applied at the end;
// - the flag cleared at the end is flags_lo 0x04000000.
// - Step 0: floor_grapple_anim; on into step 1.
// - Step 1: scripted_slide_step toward the record's facing; done: step 2.
// - Step 2: from anim frame 44 keep_in_bounds_self (2.0, 0, 0xFFFFE); at the end of the animation flags_lo
//   0x04000000 off, pair_slot -1, the last frame, state 0x27 now.
void state_6B_grapple_from_floor_attacker() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        // the facing word (+12) of this slot's 16-byte record at 0x800F06E0; slot read with lb
        floor_grapple_anim(w, g_cur_opponent, A_SLOT_PLACE_FACING + 16u * (u32)(s32)g_cur_slot);
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 1:
        if (scripted_slide_step(w, mem_s32(A_SLOT_PLACE_FACING + 16u * (u32)(s32)g_cur_slot)) != 0)
            w->state_step = (s16)(w->state_step + 1);
        break;
    case 2:
        if (w->anim_frame >= 44)
            keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            break;
        w->flags_lo &= ~flags_lo::PairLeader;  // the pair leader bit off; flags_hi & -1 unchanged
        w->pair_slot = -1;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        break;
    }
}

// N64 0x800B0328: handler of state 0x75 (an eliminated wrestler in the ring leaves through the ropes): only
// calls its body, state_75_eliminated_leave_ring_body (0x800C227C).
void state_75_eliminated_leave_ring() {
    state_75_eliminated_leave_ring_body();
}

// N64 0x800B0350: state 0x76, eliminated in an elimination tag match: staggers (3314), lies down, rises
// into 3319 and 3325, and lies down again for good.
// - Every frame: kept in bounds (2.0, 0, 0xFFFFE); flags_hi 0x4 (? busy) and flags_lo 0x10000 (lying).
// - Step 0: 3314 in mode 3; step 1.
// - Step 1: at the end of the animation its last frame, pose_lying_set_flags (result unused), step 2, flags_lo
//   0x1000000 (rerun the new state now).
// - Step 2: flags_hi 0x4; the lying animation of the end pose (table 0x800E7202), mode 1; step 3.
// - Step 3: 3319 in mode 6; step 4.
// - Step 4: at the end of the animation 3325 in mode 6; step 5.
// - Step 5: as step 1 (to step 6).
// - Step 6: as step 2 (to step 7).
// - Step 7: nothing more.
void state_76_eliminated_collapse() {
    Wrestler *w = g_cur_wrestler;
    keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
    w->flags_hi |= flags_hi::Busy;
    w->flags_lo |= flags_lo::Down;  // lying
    switch ((u16)w->state_step) {  // read with lhu; jump table 0x800E8468
    case 0:
        wrestler_set_anim(w, 3314, 3);
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 1:
    case 5:
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        pose_lying_set_flags(w);  // ? result unused
        w->state_step = (s16)(w->state_step + 1);
        w->flags_lo |= flags_lo::RunAgain;  // rerun the new state now (flags_hi unchanged)
        break;
    case 2:
    case 6:
        w->flags_hi |= flags_hi::Busy;  // (flags_lo | 0)
        // the lying animations by end pose (s16 table at 0x800E7202, Revenge's A_LYING_ANIMS); pose read with lb
        wrestler_set_anim(w, mem_s16(A_LYING_ANIMS + 2u * (u32)(s32)w->end_pose), 1);
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 3:
        wrestler_set_anim(w, 3319, 6);
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 4:
        if (w->anim_frames_left > 0)
            break;
        wrestler_set_anim(w, 3325, 6);
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 7:
        break;
    }
}

// N64 0x800B06A0: state 0x77, a pose picked by the d-pad: step 0 puts the wrestler at the ring centre facing +Z
// and plays animation 3226 (3227 with any d-pad direction held); step 1, at the animation's end, stands.
// Revenge: state_91_unused_test_pose (0x800A6B2C). One alternative animation (any d-pad, 3227) instead of one
// per direction; animation numbers are this game's.
void state_77_unused_test_pose() {
    switch (g_cur_wrestler->state_step) {  // lh
    case 0: {
        g_cur_wrestler->pos.x = 0.0f;
        g_cur_wrestler->pos.z = 0.0f;
        g_cur_wrestler->facing = 0;
        s16 anim = 3226;
        if (g_cur_buttons & btn::DPad)
            anim = 3227;
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        g_cur_wrestler->state_step++;
        return;
    }
    case 1:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_state_now(g_cur_wrestler, state::Standing);
        return;
    default:
        return;
    }
}

// N64 0x800B6D9C: CPU AI against a dazed opponent or one about to rise (situation classes 9 and 13).
// Revenge: ai_vs_dazed (0x800AB96C), not the paired ai_decide_grapple_or_finish (Revenge's handler for a downed
// opponent, class 8). No flags_lo SPECIAL / finisher tests, no corner climb, no evade roll; the taunt chance
// comes from the perceived opponent escape, not the per-slot health change; the near choice is a table pick.
// - Perceived opponent escape (a28) 91 or more and own perceived health (a16) under 120: on a chance of
//   (a28 / 30) * 30 + 30, mode 34 (taunt).
// - Farther than 130: mode 33 (walk over).
// - Opponent class 13 (about to rise): mode 19 (wait and watch).
// - Otherwise a table pick: 0x800E77D0 with skill 100 or more, else 0x800E77E8.
void ai_vs_dazed() {
    if (g_ai_cur_block->a28 >= 91 && g_ai_cur_block->a16 < 120) {
        s16 chance = (s16)((g_ai_cur_block->a28 / 30) * 30 + 30);
        if (chance_check(chance)) {
            ai_set_mode(ai_mode::TauntAtOpponent);  // 34
            return;
        }
    }
    if (130.0 < (f64)g_ai_cur_block->dist) {  // the f64 at 0x800E8570
        ai_set_mode(ai_mode::WalkToDownedOpponent);  // 33
        return;
    }
    if (g_ai_cur_block->opp_class == 13) {
        ai_set_mode(ai_mode::WaitAndWatch);  // 19
        return;
    }
    if (g_ai_cur_block->skill < 100)
        ai_pick_mode_weighted(0x800E77E8u);
    else
        ai_pick_mode_weighted(0x800E77D0u);
}

// N64 0x800B9664: walking along the apron. `mode` 0 zeroes this slot's hold counter; `mode` 1, on the apron
// (flags_lo 0x8) with a d-pad direction along the side (dpad_vs_zone) in both `buttons` and `dpad`, counts
// the frames it is held and from the 13th on, when no other wrestler walks the same stretch, starts the
// apron walk (state 0x02). Returns 1 when it did.
// Revenge: input_apron_dpad (0x800DECAC). No difference found beyond offsets and masks (on the apron is flags_lo
// 0x8, walking toward is flags_hi 0x20, the counter at 0x800F1978).
// - No d-pad side or no button: the counter is zeroed.
// - apron_walk_allowed (Revenge's may_act_b) must pass before the count.
// - dir: ring_zone, or ring_zone - 1 & 3 going toward (side 1); flags_hi 0x20 set going toward, cleared
//   otherwise.
s32 input_apron_dpad(Wrestler *w, u16 buttons, u16 dpad, s16 mode) {
    s8 slot = w->slot;  // lb
    // 0x800F1978: s16 per slot, the frames the apron walk has been held (Revenge 0x800F98D0).
    switch (mode) {
    case 0:
        mem_w16(0x800F1978u + (u32)((s32)slot * 2), 0);
        return 0;
    case 1: {
        // The original also tests flags_hi & 0 (never set).
        if (!(w->flags_lo & flags_lo::OnApron))
            return 0;
        s16 side = (s16)dpad_vs_zone(w, dpad);
        if (side == 0 || (buttons & dpad) == 0) {
            mem_w16(0x800F1978u + (u32)((s32)slot * 2), 0);
            return 0;
        }
        if (apron_walk_allowed(w, dpad) == 0)
            return 0;
        u32 counter_addr = 0x800F1978u + (u32)((s32)slot * 2);
        mem_w16(counter_addr, (u16)(mem_s16(counter_addr) + 1));
        if (mem_s16(0x800F1978u + (u32)((s32)slot * 2)) < 13)
            return 0;
        s16 dir = w->ring_zone;  // lh
        if (side == 1)  // toward
            dir = (s16)((dir - 1) & 3);
        s16 i;
        for (i = 0; i < 4; i = (s16)(i + 1)) {
            if (g_wrestlers[i].roster_id != -1 && g_wrestlers[i].state == state::ApronCornerWalk &&
                g_wrestlers[i].dir == dir)
                break;  // someone already walks that stretch
        }
        if (i != 4)
            return 0;
        w->flags_hi &= ~flags_hi::CounterClockwise;  // walking toward; the original also ands flags_lo with -1
        if (side == 1)
            w->flags_hi |= flags_hi::CounterClockwise;  // the original also ors 0 into flags_lo
        w->dir = dir;
        wrestler_set_state_now(w, state::ApronCornerWalk);  // 0x02
        return 1;
    }
    default:
        return 0;
    }
}

// N64 0x800BD508: the hit test of the apron / dive states 0x57-0x5C: the strike kind by state; a hit that the
// target does not counter (dive_counter) lands (dive_land_hit) and returns 1, else 0.
// Revenge: special_move_kind (0x800DB4FC). The kind comes from the state, not the move number (state 0x57 10,
// 0x58 5, 0x59 / 0x5A 6, 0x5B 8 for move 178 else 9, 0x5C 7); no kind-11 case marking the opponent and its
// opponent; the hit test is made for g_cur_wrestler2, not `w`; returns s32.
s32 special_move_kind(Wrestler *w) {
    s16 kind;
    switch (w->state) {  // lh, state - 0x57 unsigned < 6, jump table 0x800E8744
    case state::RunningMoveOffTheSide:  // 0x57
        kind = 10;
        break;
    case state::RopeTaunt:  // 0x58
        kind = 5;
        break;
    case state::ApronDiveMove271:  // 0x59
    case state::ApronDiveMove272:  // 0x5A
        kind = 6;
        break;
    case state::ApronToRingMove:  // 0x5B
        if (w->move_num == 178)
            kind = 8;
        else
            kind = 9;
        break;
    case state::RunningFlyingMove:  // 0x5C
        kind = 7;
        break;
    default:
        // ? the original goes on with the kind's stack slot unset (whatever it held).
        WT_UNDECOMPILED("strike kind unset: state not 0x57-0x5C");
    }
    // The original tests g_cur_wrestler2 (0x800F1670), the host's g_cur_wrestler, not `w`.
    s8 target = (s8)strike_hit_test(g_cur_wrestler, kind);
    if (target == -1)
        return 0;
    if ((u32)target >= 4) WT_UNDECOMPILED("hit slot out of range");  // the original does not check
    if (dive_counter(&g_wrestlers[target], w) != 0)
        return 0;
    dive_land_hit(w, &g_wrestlers[target]);
    return 1;
}

// N64 0x800C515C: one frame of a 6-frame scripted slide: while count_timer is under 6, moves by step_vec, turns
// by turn_step and counts, returning 0; after that sets the facing to `facing` and returns 1.
// Revenge: scripted_slide_step (0x800CE6E4). No difference found.
s32 scripted_slide_step(Wrestler *w, s32 facing) {
    if (w->count_timer >= 6) {
        w->facing = facing;
        return 1;
    }
    wrestler_translate(w, &w->step_vec);
    w->facing = angle_add(w->facing, w->turn_step);
    w->count_timer++;
    return 0;
}

// N64 0x800CD894: the CPU learns a strike's reach, on the move's hit frame (anim_player[ap::HitStart]).
// - The x/z distance from the striker's position to its striking joint (move_params hit_joint) plus 15 goes
//   into the slot's record for the strike kind (g_strike_learn, 0x800F1870), as does the frame.
// - Later strikes average with what is there, and the record counts them.
// Revenge: ai_learn_strike_reach (0x800C5FBC).
// - Move numbers are this game's (5 / 123 -> 0, 6 / 124 -> 1, 125 -> 2, 126 -> 3, 128 -> 4, 154 -> 5,
//   155 -> 6, 4 / 122 -> 7).
// - Another move does not return early but goes on with the kind unset.
// - The joint points are indexed from +0x4C (joint 1 = +0x5C), Revenge's from +0x5C.
// - The records: 0x800F1870 + slot * 64 + kind * 8: f32 reach, s16 frame (+4), s16 count (+6).
void ai_learn_strike_reach(Wrestler *w) {
    if (w->anim_frame != (s32)w->anim_player[ap::HitStart])  // lh against lbu +0x360
        return;
    s8 slot = w->slot;  // lb
    s16 kind;
    switch (w->move_num) {  // lh +0x372
    case 5: case 123: kind = 0; break;
    case 6: case 124: kind = 1; break;
    case 125: kind = 2; break;
    case 126: kind = 3; break;
    case 128: kind = 4; break;
    case 154: kind = 5; break;
    case 155: kind = 6; break;
    case 4: case 122: kind = 7; break;
    default:
        // ? the original does not return: it goes on with the kind's stack slot unset (whatever it held).
        WT_UNDECOMPILED("strike kind unset: move not a learnt strike");
    }
    s32 joint = (s32)(s8)w->move_params[0x0B];  // hit_joint, lb +0x383
    // The wrestler's joint points from +0x4C, 16 bytes apart (joint 1 is +0x5C point_120). A signed offset
    // (lb, sll 4, addu, addiu 76): not wf, whose u32 offset would wrap on a 64-bit host.
    f32 distance = vec_xz_dist_angle(&w->pos, (Vec3 *)((u8 *)w + (0x4C + 16 * joint)), nullptr);
    f32 reach = (f32)((f64)distance + 15.0);
    u32 rec = A_AI_MOVE_REACH + (u32)((s32)slot * 64) + (u32)((s32)kind * 8);
    if (mem_s16(rec + 6) == 0) {
        mem_wf32(rec, reach);
        mem_w16(rec + 4, (u16)w->anim_player[ap::HitStart]);
    } else {
        f32 sum = mem_f32(rec) + reach;
        mem_wf32(rec, (f32)((f64)sum / 2.0));
        s32 frame = (s32)mem_s16(rec + 4) + (s32)w->anim_player[ap::HitStart];
        mem_w16(rec + 4, (u16)(frame / 2));  // bgez / addiu 1 / sra 1: rounds toward zero
    }
    mem_w16(rec + 6, (u16)(mem_s16(rec + 6) + 1));
}

// N64 0x800D1B80: ground grapple: sets w's move and, in some cases, the opponent's.
// - w's move from its ground_side bits (158, +1 with bit 0x02, +4 without bit 0x01), and counts it.
// - With ground_side bit 0x08 or the opponent's state_flags 0x10, the opponent takes its own set's move 160
//   (same bit offsets) and the result is 1, else 0.
// Revenge: ground_grapple_start (0x800CBC4C).
// - Moves 158 / 159 / 162 / 163 (Revenge 196-202).
// - Always w's own move set (no bit-0x10 switch to the opponent's set).
// - The opponent's move is 160-based from its own set, not move_num + 1 of w's.
// - move_stat_count is passed the opponent.
s32 ground_grapple_start(Wrestler *w, Wrestler *o) {
    s16 move = 158;
    if (w->ground_side & 0x2)
        move++;
    if (!(w->ground_side & 0x1))
        move += 4;
    wrestler_start_move(w, w->slot, move);
    move_stat_count(w, o, 0);
    if (!(w->ground_side & 0x8) && !(o->state_flags & 0x10))
        return 0;
    move = 160;
    if (w->ground_side & 0x2)
        move++;
    if (!(w->ground_side & 0x1))
        move += 4;
    wrestler_start_move(o, o->slot, move);
    return 1;
}

// N64 0x800D60BC: the runner's side of a whip from a context move (g_cur_wrestler against g_cur_opponent): it
// plays the animation after the attacker's (opponent anim_id + 1), steered by the attacker's state_flags, then
// takes the hit and settles into state 0x27.
// Revenge: state_0E_ropes_lockup_push_from_ring_defender_body (0x800BE908). No difference found beyond the
// numbers: step 2's 0x4 branch sets step 4 outright (Revenge adds 2 to the step, the same value).
// - Step 0: anim o->anim_id + 1, mode 3, step 1.
// - Step 1, at the animation's end: facing turned by 0x400 (-0x400 with the opponent's state_flags 0x1), anim
//   o->anim_id + 1, mode 1, step 2.
// - Step 2: opponent state_flags 0x2: anim o->anim_id + 1 (mode 3), step 3; 0x4: the same, step 4; otherwise
//   whip_push_check sets the opponent's state_flags 0x4 when it passes.
// - Step 3, at the end: wrestler_set_generic_move 39 (state 0x0D) / 40, apply_damage, anim_end_apply,
//   wrestler_settle_pose, move_aftermath_check.
// - Step 4, at the end: anim_end_apply, state 0x27.
// The original reads g_cur_wrestler2 / g_cur_opponent2 (0x800F1670 / 0x800F1674), the host's g_cur_wrestler /
// g_cur_opponent.
void state_0D_ropes_lockup_push_from_ring_defender_body() {
    switch ((u16)g_cur_wrestler->state_step) {  // lhu, unsigned < 5, jump table 0x800E8EB0
    case 0:
        wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_opponent->anim_id + 1), 3);
        g_cur_wrestler->state_step++;
        break;
    case 1: {
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        s32 turn;
        if (g_cur_opponent->state_flags & 0x1)
            turn = -1024;
        else
            turn = 1024;
        g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, turn);
        wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_opponent->anim_id + 1), 1);
        g_cur_wrestler->state_step++;
        break;
    }
    case 2:
        if (g_cur_opponent->state_flags & 0x2) {
            wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_opponent->anim_id + 1), 3);
            g_cur_wrestler->state_step++;
        } else if (g_cur_opponent->state_flags & 0x4) {
            wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_opponent->anim_id + 1), 3);
            g_cur_wrestler->state_step = 4;
        } else if (whip_push_check(g_cur_wrestler, g_cur_opponent) != 0) {
            g_cur_opponent->state_flags |= 0x4;
        }
        break;
    case 3: {
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        s16 move;
        if (g_cur_wrestler->state == state::RopesLockupPushFromRingDefender)  // 0x0D
            move = 39;
        else
            move = 40;
        wrestler_set_generic_move(g_cur_wrestler, move);
        apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        move_aftermath_check(g_cur_wrestler, g_cur_wrestler, 2);
        break;
    }
    case 4:
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        break;
    default:
        break;
    }
}

// N64 0x800D9C10: reads the strike combo's next input.
// - Returns 0 once the winner is decided (g_match_flags 0x40).
// - With flags78 0x1 (SPECIAL) and `far` set: sets flags78 0x80000 (the special finish), returns 1.
// - Else with A or B pressed: stores the pressed A/B bits with the held d-pad in the per-slot input word at
//   `input_at` (an N64 address) and returns 1; else 0.
// Revenge: strike_combo_input (0x800AD218). The "match decided" test reads g_match_flags 0x40 directly (Revenge
// calls match_can_interrupt).
s32 strike_combo_input(Wrestler *w, u16 held, u16 pressed, s8 far, u32 input_at) {
    if (mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver)  // winner decided
        return 0;
    if ((w->flags78 & flags78::FinisherMode) && far != 0) {  // SPECIAL
        w->flags78 |= flags78::FinisherCalled;  // the special finish called
        return 1;
    }
    if ((pressed & (btn::A | btn::B)) == 0)
        return 0;
    mem_w16(input_at, (u16)((pressed & (btn::A | btn::B)) | (held & btn::DPad)));
    return 1;
}

// N64 0x800D9CAC: picks the strike combo's next move from the stored input word and sets it, then counts it
// (move_stat_count).
// Revenge: strike_combo_next_move (0x800AD2C4).
// - The A+B special is the opponent set's move 183 (Revenge 60).
// - The B branch keeps no per-slot copy of the move (Revenge's 0x800EB458) and tests the move's flag 0x100000
//   (Revenge 0x80000), setting flags78 0x100000.
// - The A branch passes the opponent to move_stat_count.
// - flags78 0x1 (SPECIAL) and 0x80000 (the finish called): flags78 0x20000, the own set's move 58.
// - SPECIAL with A+B: flags78 0x20000, the opponent set's move 183.
// - A: flags78 0x20000; Up 23, else Down 28, else 18; the own set.
// - B: 33, Up 38, Down 43, Left 48, Right 53 (the last tested wins), set; a move with flag 0x100000 sets flags78
//   0x100000 and stays; else on the last hit (hits_left 1) 2 is added and the move set again.
void strike_combo_next_move(Wrestler *w, Wrestler *o, u16 input, s16 hits_left) {
    if ((w->flags78 & flags78::FinisherMode) && (w->flags78 & flags78::FinisherCalled)) {
        w->flags78 |= flags78::ExchangeFinish;
        wrestler_start_move(w, w->slot, 58);
        move_stat_count(w, nullptr, 0);  // the original passes 0
        return;
    }
    if ((w->flags78 & flags78::FinisherMode) && (input & (btn::A | btn::B)) == (btn::A | btn::B)) {
        w->flags78 |= flags78::ExchangeFinish;
        wrestler_start_move(w, o->slot, 183);
        move_stat_count(w, nullptr, 0);  // the original passes 0
        return;
    }
    if (input & btn::A) {
        w->flags78 |= flags78::ExchangeFinish;
        s16 move;
        if (input & btn::DUp)
            move = 23;
        else if (input & btn::DDown)
            move = 28;
        else
            move = 18;
        wrestler_start_move(w, w->slot, move);
        move_stat_count(w, o, 0);
        return;
    }
    s16 move = 33;
    if (input & btn::DUp)
        move = 38;
    if (input & btn::DDown)
        move = 43;
    if (input & btn::DLeft)
        move = 48;
    if (input & btn::DRight)
        move = 53;
    wrestler_start_move(w, w->slot, move);
    if (w->move & move_flags::ExchangeLastBlow) {
        w->flags78 |= flags78::ExchangeLastBlow;
    } else {
        if (hits_left == 1)
            move += 2;
        wrestler_start_move(w, w->slot, move);
    }
    move_stat_count(w, nullptr, 0);  // the original passes 0
}

// N64 0x800E0710: the dir8 (0-7) the CPU runs toward relative to its opponent.
// Revenge: ai_evade_direction (0x800AEBF0). No difference found.
// - An even dir 2i for the first ring side i (side angles, s32 table 0x800E7030) whose angle is within 170 of
//   the angle to the opponent (block +0x38).
// - Else an odd dir 2i + 1 for the first corner i (f32 x / z pairs at 0x800E6FF0) whose angle from the CPU's
//   point_120 is within 170 of it.
// - -1 when none is.
s16 ai_evade_direction() {
    for (s16 i = 0; i < 4; i++) {
        // the ring sides' angles, s32 table at 0x800E7030 (Revenge's A_SIDE_ANGLES)
        if (abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)i), g_ai_cur_block->angle)) < 170)
            return (s16)(i * 2);
    }
    for (s16 i = 0; i < 4; i++) {
        Vec3 corner;  // sp+56
        corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)i);  // the ring corners, (x, z) f32 pairs (Revenge's A_RING_CORNERS)
        corner.y = 0.0f;  // ? the original leaves y (sp+60) unwritten; vec_xz_dist_angle reads only x and z
        corner.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)i);
        struct {
            f32 dx;
            f32 distance;
            f32 dz;
            s32 angle;
        } toward;  // sp+40: vec_xz_dist_angle's out record (angle at sp+52)
        vec_xz_dist_angle(&g_ai_self->point_120, &corner, &toward);
        if (abs_i(angle_diff(toward.angle, g_ai_cur_block->angle)) < 170)
            return (s16)(i * 2 + 1);
    }
    return -1;
}

// N64 0x800903D8: a scripted two-model cut-scene (the attract / intro sequence on the match engine, not the match
// loop).
// - Overview: it loads the match with wrestlers 259 and 1 in slots 0 and 1, then plays nine scenes of two models
//   running fixed animations at fixed places, with camera presets, a white fade-out at the start, a black fade
//   between scenes 2 and 4 and a fade to white at the end or when any pad holds a button. Then frees the match.
// - Set-up: pads_read_mask_set(15); slots 0/1 get roster 259 / 1 (costumes 0 / 1), slots 2/3 empty; match_setup; camera
//   preset 19 (0x800F054C); 0x8004B89C and 0x80032B60 cleared; crowd sounds 187 and 189.
// - Each frame: pads_read(1); any pad holding a button (see the `?` below) marks the skip; a skip while no black fade
//   runs and the scene is not ending starts the ending (crowd_sound_stop_last(0) twice, sounds 188 / 190 before scene 4).
// - The opening fade from white (fade_out_step(255, 255, 255)) until it returns 0 or the ending starts; the fade from
//   black (fade_out_step(0, 0, 0)) started by scene 4; the ending fade to white (fade_in_step(255, 255, 255)) ends the
//   loop when it returns 0.
// - The scene (jump table 0x800E67E0): 0 and 1 loop two animations for 151 / 121 frames; 2 drops model 1 from y 590
//   to the mat and fades to black, then jumps to scene 4 (3 is never reached: it and 9 and above start the ending);
//   4-8 load two other wrestlers and play one animation each; scene 8 starts the ending 32 frames before its end.
// - music_update(0, 1), match_draw(0); after the loop 0x80032B60 = 1 and match_free.
void scripted_cutscene_run() {
    // Two local records the models are animated at: x, y, z then the facing (model_animate reads +12).
    struct ModelPlace {
        Vec3 pos;
        s32 facing;
    };
    // Scene 0 sets every field before the first use; zeroed here only so the host never reads garbage.
    ModelPlace place0 = {};  // sp+116 (model 0)
    ModelPlace place1 = {};  // sp+132 (model 1)
    u32 frame = 0;           // s0: frames into the scene (compared unsigned)
    s32 ending = 0;          // s7: the fade to white has started
    s16 fade_from_white = 1; // sp+160: the opening fade-out still runs
    s16 fade_from_black = 0; // sp+158: the fade out of black (scene 4) still runs
    s16 black = 0;           // sp+156: the screen is (fading) black: no skip
    s16 skip = 0;            // sp+150: a pad has held a button
    s16 done = 0;            // sp+152: the fade to white is over
    s16 scene = 0;           // s1
    s16 frame0 = 0;          // sp+112: model 0's animation frame
    s16 frame1 = 0;          // sp+114: model 1's animation frame
    // s2 / s3: the animations of models 0 and 1 in scenes 4-8. The original loads them from stack slots never
    // written before (sp+110 / sp+108); every scene that reads them sets them on its first frame.
    s16 anim1 = 0;
    s16 anim0 = 0;
    pads_read_mask_set(15);
    mem_w32(A_ROSTER_SLOTS + 0, 259);  // slot 0: group 1, roster index 2
    mem_w32(A_SLOT_BANK_IN, 0);            // slot 0's costume (s32 per slot after g_roster_slots)
    mem_w32(A_ROSTER_SLOTS + 4, 1);    // slot 1: group 0, roster index 0
    mem_w32(0x8006183C, 1);            // slot 1's costume
    mem_w32(A_ROSTER_SLOTS + 8, (u32)-1);   // slot 2 empty
    mem_w32(A_ROSTER_SLOTS + 12, (u32)-1);  // slot 3 empty
    match_setup();
    mem_w16(A_CAM_REQUEST, 19);  // camera request (s16; camera_update): preset 19
    mem_w16(0x8004B89C, 0);   // ? s16, set to 1 when scene 2 ends
    mem_w16(0x80032B60, 0);   // ? s16, set to 1 when the cut-scene is over
    host_sfx(187);  // crowd_sfx_play
    host_sfx(189);  // crowd_sfx_play
    do {
        pads_read(1);
        // ? The original ORs the four pads' held words (g_pads[n] +4) as booleans and masks the 0/1 result with
        // 0xF03F (the buttons other than the d-pad), so any held button, d-pad included, counts.
        s32 any_held = (mem_u16(A_PADS + 0x04) != 0 || mem_u16(A_PADS + 0x10) != 0 ||
                        mem_u16(A_PADS + 0x1C) != 0 || mem_u16(A_PADS + 0x28) != 0);
        if (any_held & 0xF03F)
            skip = 1;
        if (skip != 0 && black == 0 && ending == 0) {
            ending = 1;
            crowd_sound_stop_last(0);
            crowd_sound_stop_last(0);
            if (scene < 4) {
                host_sfx(188);  // crowd_sfx_play
                host_sfx(190);  // crowd_sfx_play
            }
        }
        if (fade_from_white != 0 && ending == 0)
            fade_from_white = (s16)fade_out_step(255, 255, 255);
        if (fade_from_black != 0) {
            s32 fading = fade_out_step(0, 0, 0);
            fade_from_black = (s16)fading;
            black = (s16)fading;
        }
        if (ending != 0 && fade_in_step(255, 255, 255) == 0)
            done = 1;
        switch ((u32)(s32)scene) {
        case 0:
            mem_w16(A_CAM_REQUEST, 5);  // camera preset 5
            place0.pos.x = 0.0f;
            place0.pos.y = 90.0f;
            place0.pos.z = 0.0f;
            place0.facing = 512;
            place1.facing = 2560;
            place1.pos.y = 0.0f;
            place1.pos.x = 340.0f;
            place1.pos.z = 200.0f;
            model_animate(0, 5495, frame0, &place0.pos, 0, 0);
            frame0 = (s16)(frame0 + 1);
            if (!(frame0 < anim_frame_count(5495)))
                frame0 = 0;
            model_animate(1, 5438, frame1, &place1.pos, 0, 0);
            frame1 = (s16)(frame1 + 1);
            if (!(frame1 < anim_frame_count(5438)))
                frame1 = 0;
            if (!(frame < 150)) {
                scene = (s16)(scene + 1);
                frame = 0;
            }
            break;
        case 1:
            if (frame == 1)
                mem_w16(A_CAM_REQUEST, 6);  // camera preset 6
            model_animate(0, 2901, frame0, &place0.pos, 0, 0);
            frame0 = (s16)(frame0 + 1);
            if (!(frame0 < anim_frame_count(2901)))
                frame0 = 0;
            model_animate(1, 5438, frame1, &place1.pos, 0, 0);
            frame1 = (s16)(frame1 + 1);
            if (!(frame1 < anim_frame_count(5438)))
                frame1 = 0;
            if (!(frame < 120)) {
                scene = (s16)(scene + 1);
                frame = 0;
            }
            break;
        case 2:
            if (frame == 1) {
                gfx_sync_reset();
                mem_w16(A_CAM_REQUEST, 138);  // camera preset 138
                model_reload(1, 258, 0, 0, 0, 0, 0);  // slot 1 becomes roster 258
                model_reload_textures(1, 0);  // model_load_textures(1, 0)
                model_reload_textures(1, 1);  // model_load_textures(1, 1)
                weapon_model_set(0, 1, 0, 0);  // weapon object 0: ? type 0, held by slot 1
                place0.pos.y = 90.0f;
                place0.facing = 0;
                place1.pos.x = 0.0f;
                place1.pos.z = 0.0f;
                place1.facing = 2048;
                frame1 = 0;
                place0.pos.x = -150.0f;
                place0.pos.z = -200.0f;
                place1.pos.y = 590.0f;  // f32 at 0x800E6804
            }
            model_animate(0, 2901, frame0, &place0.pos, 0, 0);
            frame0 = (s16)(frame0 + 1);
            if (!(frame0 < anim_frame_count(2901)))
                frame0 = 0;
            // Model 1 drops 7 a frame onto the mat (y 90), and its animation runs only once it is there.
            place1.pos.y = place1.pos.y - 7.0f;
            if ((f64)place1.pos.y < 90.0)  // f64 at 0x800E6808
                place1.pos.y = 90.0f;
            model_animate(1, 5496, frame1, &place1.pos, 0, 0);
            if (90.0 == (f64)place1.pos.y)  // f64 at 0x800E6810
                frame1 = (s16)(frame1 + 1);
            if (!(frame < 105) && ending == 0) {
                black = 1;
                if (fade_in_step(0, 0, 0) == 0) {  // the fade to black is over
                    scene = 4;
                    frame = 0;
                    weapon_model_set(0, -1, -1, 0);  // weapon object 0 put away
                    mem_w16(0x8004B89C, 1);  // ? s16
                }
            }
            break;
        case 4:
            if (frame == 1) {
                anim0 = 5162;
                anim1 = 3182;
                fade_from_black = 1;
                gfx_sync_reset();
                mem_w16(A_CAM_REQUEST, 147);  // camera preset 147
                if (ending == 0) {
                    host_sfx(188);  // crowd_sfx_play
                    host_sfx(190);  // crowd_sfx_play
                }
                model_reload(0, 1, 1, 0, 0, 0, 0);  // slot 0 becomes roster 1, costume 1
                model_reload_textures(0, 0);
                model_reload_textures(0, 1);
                model_reload(1, 257, 0, 0, 0, 0, 0);  // slot 1 becomes roster 257
                model_reload_textures(1, 0);
                model_reload_textures(1, 1);
                place0.pos.x = 0.0f;
                place0.pos.y = 90.0f;
                place0.facing = 2048;
                place1.pos.x = 0.0f;
                place1.facing = 2348;
                frame0 = 0;
                frame1 = 0;
                place1.pos.y = 90.0f;
                place0.pos.z = 40.0f;
                place1.pos.z = -40.0f;
            }
            if (frame0 == 27) {  // model 1 switches to its second animation
                anim1 = 3184;
                frame1 = 0;
            }
            model_animate(0, anim0, frame0, &place0.pos, 0, 0);
            frame0 = (s16)(frame0 + 1);
            model_animate(1, anim1, frame1, &place1.pos, 0, 0);
            frame1 = (s16)(frame1 + 1);
            if (!(frame1 < anim_frame_count(anim1)) && anim1 == 3182)  // only the first animation loops
                frame1 = 0;
            if (!(frame0 < anim_frame_count(anim0))) {
                scene = (s16)(scene + 1);
                frame = 0;
            }
            break;
        case 5:
            if (frame == 1) {
                anim0 = 3976;
                anim1 = 3977;
                gfx_sync_reset();
                mem_w16(A_CAM_REQUEST, 136);  // camera preset 136
                model_reload(0, 269, 0, 0, 0, 0, 0);  // slot 0 becomes roster 269
                model_reload_textures(0, 0);
                model_reload_textures(0, 1);
                model_reload(1, 3, 0, 0, 0, 0, 0);  // slot 1 becomes roster 3
                model_reload_textures(1, 0);
                model_reload_textures(1, 1);
                place0.facing = 2048;
                place1.facing = 0;
                frame0 = 0;
                frame1 = 0;
                place0.pos.x = 100.0f;
                place1.pos.x = 100.0f;
                place0.pos.z = 40.0f;
                place1.pos.z = -40.0f;
            }
            model_animate(0, anim0, frame0, &place0.pos, 0, 0);
            frame0 = (s16)(frame0 + 1);
            model_animate(1, anim1, frame1, &place1.pos, 0, 0);
            frame1 = (s16)(frame1 + 1);
            if (!(frame0 < anim_frame_count(anim0))) {
                scene = (s16)(scene + 1);
                frame = 0;
            }
            break;
        case 6:
            if (frame == 1) {
                anim0 = 3922;
                anim1 = 3923;
                gfx_sync_reset();
                mem_w16(A_CAM_REQUEST, 135);  // camera preset 135
                model_reload(0, 6, 0, 0, 0, 0, 0);  // slot 0 becomes roster 6
                model_reload_textures(0, 0);
                model_reload_textures(0, 1);
                model_reload(1, 267, 0, 0, 0, 0, 0);  // slot 1 becomes roster 267
                model_reload_textures(1, 0);
                model_reload_textures(1, 1);
                place0.pos.x = 0.0f;
                place1.pos.x = 0.0f;
                frame0 = 0;
                frame1 = 0;
            }
            model_animate(0, anim0, frame0, &place0.pos, 0, 0);
            frame0 = (s16)(frame0 + 1);
            model_animate(1, anim1, frame1, &place1.pos, 0, 0);
            frame1 = (s16)(frame1 + 1);
            if (!(frame0 < anim_frame_count(anim0))) {
                scene = (s16)(scene + 1);
                frame = 0;
            }
            break;
        case 7:
            if (frame == 1) {
                anim0 = 4120;
                anim1 = 4121;
                gfx_sync_reset();
                mem_w16(A_CAM_REQUEST, 137);  // camera preset 137
                model_reload(0, 258, 0, 0, 0, 0, 0);  // slot 0 becomes roster 258
                model_reload_textures(0, 0);
                model_reload_textures(0, 1);
                model_reload(1, 4, 0, 0, 0, 0, 0);  // slot 1 becomes roster 4
                model_reload_textures(1, 0);
                model_reload_textures(1, 1);
                place0.pos.z = 0.0f;
                place0.facing = 2048;
                place1.facing = 2048;
                frame0 = 0;
                frame1 = 0;
                place0.pos.x = -100.0f;
                place1.pos.x = -100.0f;
                place1.pos.z = -53.5f;
            }
            model_animate(0, anim0, frame0, &place0.pos, 0, 0);
            frame0 = (s16)(frame0 + 1);
            model_animate(1, anim1, frame1, &place1.pos, 0, 0);
            frame1 = (s16)(frame1 + 1);
            if (!(frame0 < anim_frame_count(anim0))) {
                scene = (s16)(scene + 1);
                frame = 0;
            }
            break;
        case 8:
            if (frame == 1) {
                anim0 = 5497;
                anim1 = 5498;
                gfx_sync_reset();
                mem_w16(A_CAM_REQUEST, 142);  // camera preset 142
                model_reload(0, 259, 0, 0, 0, 0, 0);  // slot 0 becomes roster 259
                model_reload_textures(0, 0);
                model_reload_textures(0, 1);
                model_reload(1, 7, 0, 0, 0, 0, 0);  // slot 1 becomes roster 7
                model_reload_textures(1, 0);
                model_reload_textures(1, 1);
                place0.facing = 2048;
                place1.facing = 0;
                frame0 = 0;
                frame1 = 0;
                place0.pos.x = 100.0f;
                place0.pos.z = 40.0f;
                place1.pos.x = 100.0f;
                place1.pos.z = -40.0f;
            }
            model_animate(0, anim0, frame0, &place0.pos, 0, 0);
            frame0 = (s16)(frame0 + 1);
            model_animate(1, anim1, frame1, &place1.pos, 0, 0);
            frame1 = (s16)(frame1 + 1);
            if (!(frame0 < anim_frame_count(anim0) - 32))  // the fade to white starts 32 frames before the end
                ending = 1;
            if (!(frame0 < anim_frame_count(anim0))) {
                scene = (s16)(scene + 1);
                frame = 0;
            }
            break;
        default:  // 3 (never reached: scene 2 jumps to 4) and 9 and above
            ending = 1;
            break;
        }
        frame++;
        music_update(0, 1);
        match_draw(0);
    } while (done == 0);
    mem_w16(0x80032B60, 1);  // ? s16: the cut-scene is over
    match_free();
}

// N64 0x80091100: builds the arena's scene nodes, stores the node count and builds the crowd (arena_crowd_build).
// Revenge: arena_build (0x8000E920). Not decompiled in games/revenge/src (no counterpart C++); decompiled from the asm alone.
// - Overview: the root (0x800E9938) with the ring display list of the arena when it has one, an extra floor piece
//   (mesh 991, textures 993 / 992, at y 500) when exactly 2 wrestlers are in the match, then per side (turned 0,
//   90, 180, 270 degrees) three ring pieces (meshes and textures from per-arena tables), a node drawing the 2-part
//   list at 0x800EB168 and a barrier (mesh 985) with the arena's texture.
// - g_arena = arena, or 0 when it is 4 or more (not checked for negative values).
// - The ring list: scenery_object(0x800EB0A0, 0x800E62C4, palettes per arena at 0x800E6348, 5) when that table
//   entry is set; the 2-part list scenery_object(0x800EB170, 0x800E6358, palettes per arena at 0x800E6360, 2).
// - 0x800EB812 = 0 with exactly 2 wrestlers, else 1.
// - The root node (type 6), bound to the ring list (entry 2) when there is one, next node 1, turned 180 degrees.
// - With 2 wrestlers (0x800EB812 clear): node 1 is the root's child and the floor piece; the sides start at node 2.
// - Per side: the rotation; 3 nodes (type 3) at y from the u8 table 0x800E6284 with meshes / textures from tables
//   picked by the byte 0x800E6288[arena], each multiplied by the side's rotation; a node (type 0) bound to the
//   2-part list, linked (+4 the next node, +8 the node after it), its matrix the side's rotation; a node (type 5)
//   with mesh 985 and the textures of the arena's palette table entry +2.
// - 0x800EB810 = the low byte of the node counter, sign-extended, + 1; node_tree_update(root); arena_crowd_build.
void arena_build(s16 wrestler_count, s16 arena) {
    mem_w16(A_ARENA, (u16)arena);
    if (!(mem_s16(A_ARENA) < 4))
        mem_w16(A_ARENA, arena_id::Wcw);
    // 0x800E6348: u32[4] per arena, the palette list of the ring's 5 parts (0: no ring list)
    if (mem_u32(A_RING_PALETTE_LISTS + 4 * (s32)mem_s16(A_ARENA)) != 0)
        mem_w32(A_RING_LIST, scenery_object(A_RING_LIST_PARTS, 0x800E62C4,  // the ring list and its 5 parts
                                           mem_u32(A_RING_PALETTE_LISTS + 4 * (s32)mem_s16(A_ARENA)), 5));
    mem_w32(A_SIDE_LIST, scenery_object(A_SIDE_LIST_PARTS, 0x800E6358,  // a 2-part list and its parts
                                       mem_u32(0x800E6360 + 4 * (s32)mem_s16(A_ARENA)), 2));
    if (wrestler_count == 2)
        mem_w16(A_ARENA_LOW_DETAIL, 0);  // s16: 0 with 2 wrestlers (floor piece, full crowd), else 1
    else
        mem_w16(A_ARENA_LOW_DETAIL, 1);
    // The arena root node (0x800E9938, 220-byte nodes) and its part record (0x800EAD00, 40 bytes each).
    node_sprite_init(A_ARENA_NODES, A_ARENA_PARTS, 6, 0.0f, 0.0f, 0.0f);
    if (mem_u32(A_RING_PALETTE_LISTS + 4 * (s32)mem_s16(A_ARENA)) != 0) {
        node_bind_model(A_ARENA_NODES, A_RING_LIST_PARTS, mem_u32(A_RING_LIST), 2);
        draw_list_add_unique(A_ARENA_NODES);
    }
    mem_w32(0x800E9940, 0x800E9A14);  // root +8: the next node (node 1)
    {
        // mtx_rotate_y takes a host matrix: the root's local matrix (+0x1C) is copied out and back.
        f32 mtx[16];
        for (u32 k = 0; k < 16; k++)
            mtx[k] = mem_f32(0x800E9954 + 4 * k);
        mtx_rotate_y(mtx, 180.0f);
        for (u32 k = 0; k < 16; k++)
            mem_wf32(0x800E9954 + 4 * k, mtx[k]);
    }
    s32 node_index = 1;  // sp+132: the next node / part index
    if (mem_s16(A_ARENA_LOW_DETAIL) == 0) {
        mem_w32(0x800E9940, 0x800E9AF0);  // root +8: node 2
        mem_w32(0x800E993C, 0x800E9A14);  // root +4: node 1 (its child)
        node_sprite_init(0x800E9A14, 0x800EAD28, 0, 0.0f, 500.0f, 0.0f);
        node_setup_part(0x800E9A14, 0x800EAD28, 991, 0, 0, 0);
        texture_load_bind(0x800EAD28, 993, 992);
        mem_wf32(mem_u32(0x800E9A28) + 36, 3500.0f);  // node 1's display record (+0x14): +36 (f32 at 0x800E6820)
        mem_w32(mem_u32(0x800E9A28), 0);  // shown
        node_index = 2;
    }
    u32 node = A_ARENA_NODES + (u32)node_index * 220;  // s4
    u32 part = A_ARENA_PARTS + (u32)node_index * 40;   // s1
    u32 after_next = node + 440;              // sp+92: the node two after `node`
    u32 tex_row = 0x800E62AC;                 // sp+116: s16[4][3], the ring pieces' second texture per side
    for (s32 side = 0; side != 4; side++) {   // sp+140
        f32 side_rotation[16];  // sp+152
        mtx_rotate_y(side_rotation, (f32)((f64)side * 90.0));  // f64 90.0 at 0x800E6828
        for (u32 j = 0; j != 3; j++) {
            node_sprite_init(node, part, 3, 0.0f, (f32)mem_u8(0x800E6284 + j), 0.0f);  // u8[3]: y of the 3 pieces
            if (mem_u8(0x800E6288 + (s32)mem_s16(A_ARENA)) == 0) {  // u8[4] per arena: which mesh / texture set
                node_setup_part(node, part, mem_s16(0x800E628C + 2 * j), 0, 0, node + 220);
                texture_load_bind(part, mem_s16(0x800E629C + 2 * j), mem_s16(tex_row + 2 * j));
            } else {
                node_setup_part(node, part, mem_s16(0x800E6294 + 2 * j), 0, 0, node + 220);
                texture_load_bind(part, mem_s16(0x800E62A4 + 2 * j), mem_s16(tex_row + 2 * j));
            }
            // node matrix (+0x1C) = side_rotation x node matrix; mtx_mul_obj takes host matrices: copied out and back.
            f32 mtx[16];
            for (u32 k = 0; k < 16; k++)
                mtx[k] = mem_f32(node + 28 + 4 * k);
            mtx_mul_obj(side_rotation, mtx, mtx);
            for (u32 k = 0; k < 16; k++)
                mem_wf32(node + 28 + 4 * k, mtx[k]);
            node_index++;
            after_next += 220;
            part += 40;
            node += 220;
        }
        node_sprite_init(node, part, 0, 0.0f, 0.0f, 0.0f);
        node_bind_model(node, A_SIDE_LIST_PARTS, mem_u32(A_SIDE_LIST), 0);
        draw_list_add_unique(node);
        mem_w32(node + 0, 0);
        mem_w32(node + 4, node + 220);   // the barrier node
        mem_w32(node + 8, after_next);   // the next side's first node
        // mem_copy(side_rotation, node + 0x1C, 64): the node's matrix becomes the side's rotation.
        for (u32 k = 0; k < 16; k++)
            mem_wf32(node + 28 + 4 * k, side_rotation[k]);
        node_index++;
        after_next += 220;
        part += 40;
        node += 220;
        node_sprite_init(node, part, 5, 0.0f, 0.0f, 0.0f);
        node_setup_part(node, part, 985, node - 220, 0, 0);
        u16 palette = mem_u16(mem_u32(0x800E6360 + 4 * (s32)mem_s16(A_ARENA)) + 2);  // the 2-part list's 2nd palette
        texture_load_bind(part, (s16)(palette + 1), (s16)palette);
        mem_w32(mem_u32(node + 20), 0);  // display record (+0x14) word 0: shown
        tex_row += 6;
        node_index++;
        after_next += 220;
        part += 40;
        node += 220;
    }
    // ? The count is the counter's low byte (lb of the s32) plus 1: one more than the nodes built (22 or 23 for
    // 21 or 22), so arena_free also frees the node after the last one.
    mem_w16(A_ARENA_NODE_COUNT, (u16)(s16)((s8)node_index + 1));
    node_tree_update(A_ARENA_NODES);
    arena_crowd_build();
}

// N64 0x800916B4: sets up the crowd nodes' first display list (crowd_frame_swap).
// Revenge: arena_objects_init (0x8000EDC4). Not decompiled in games/revenge/src; decompiled from the asm alone.
void crowd_anim_step() {
    crowd_frame_swap();
}

// N64 0x800916D4: frees the arena: the scene nodes' buffers (0x800EB810 nodes), the ring list (when the arena has
// one), the 2-part list and the crowd lists.
// Revenge: crowd_fx_free (0x8000EDE0). Not decompiled in games/revenge/src; decompiled from the asm alone.
void arena_free() {
    for (s32 i = 0; i < mem_s16(A_ARENA_NODE_COUNT); i++)  // the count is reread every pass
        node_buffers_free(A_ARENA_NODES + (u32)i * 220, A_ARENA_PARTS + (u32)i * 40);
    if (mem_u32(A_RING_PALETTE_LISTS + 4 * (s32)mem_s16(A_ARENA)) != 0) {  // the arena has a ring list
        scenery_object_free(A_RING_LIST_PARTS, mem_u32(A_RING_LIST), 5);
        mem_w32(A_RING_LIST, 0);
    }
    scenery_object_free(A_SIDE_LIST_PARTS, mem_u32(A_SIDE_LIST), 2);
    mem_w32(A_SIDE_LIST, 0);
    crowd_lists_free();
}

// N64 0x800917B0: builds the crowd: two display lists of the same parts with two palette sets (the crowd's two
// animation frames) and a crowd root node (0x800E9410) with 4 child nodes drawing the first list, turned 90, 180,
// 270 and 360 degrees. With 0x800EB812 set (not 2 wrestlers) the lists are a 3-part set instead of the arena's own
// count (0x800E6370).
void arena_crowd_build() {
    if (mem_s16(A_ARENA_LOW_DETAIL) == 0) {
        // 0x800E6370 s8[4]: part count per arena; 0x800E6374 u32[4]: meshes; 0x800E6384 / 0x800E6394 u32[4]: palettes
        mem_w32(A_CROWD_LIST_A, scenery_object(A_CROWD_LIST_A_PARTS, mem_u32(0x800E6374 + 4 * (s32)mem_s16(A_ARENA)),
                                           mem_u32(0x800E6384 + 4 * (s32)mem_s16(A_ARENA)),
                                           mem_s8(A_CROWD_PART_COUNTS + (s32)mem_s16(A_ARENA))));
        mem_w32(A_CROWD_LIST_B, scenery_object(A_CROWD_LIST_B_PARTS, mem_u32(0x800E6374 + 4 * (s32)mem_s16(A_ARENA)),
                                           mem_u32(0x800E6394 + 4 * (s32)mem_s16(A_ARENA)),
                                           mem_s8(A_CROWD_PART_COUNTS + (s32)mem_s16(A_ARENA))));
    } else {
        // 0x800E63A4 u32[4]: meshes; 0x800E63B4 / 0x800E63C4 u32[4]: palettes (3 parts)
        mem_w32(A_CROWD_LIST_A, scenery_object(A_CROWD_LIST_A_PARTS, mem_u32(0x800E63A4 + 4 * (s32)mem_s16(A_ARENA)),
                                           mem_u32(0x800E63B4 + 4 * (s32)mem_s16(A_ARENA)), 3));
        mem_w32(A_CROWD_LIST_B, scenery_object(A_CROWD_LIST_B_PARTS, mem_u32(0x800E63A4 + 4 * (s32)mem_s16(A_ARENA)),
                                           mem_u32(0x800E63C4 + 4 * (s32)mem_s16(A_ARENA)), 3));
    }
    node_init(0x800E9410, 0, 0.0f, 0.0f, 0.0f);  // the crowd root
    mem_w32(0x800E9414, A_CROWD_NODES);  // root +4: the first crowd node
    u32 node = A_CROWD_NODES;  // 4 nodes of 220 bytes
    for (s32 i = 1; i != 5; i++) {
        node_init(node, 0, 0.0f, 0.0f, 0.0f);
        node_bind_model(node, A_CROWD_LIST_A_PARTS, mem_u32(A_CROWD_LIST_A), 0);
        draw_list_add_unique(node);
        mem_wf32(mem_u32(node + 20) + 36, 3000.0f);  // display record (+0x14) +36 (f32 at 0x800E6830)
        mem_w32(node + 0, 0x800E9410);  // +0: the parent
        mem_w32(node + 8, node + 220);  // +8: the next node
        // mtx_rotate_y takes a host matrix: the node's local matrix (+0x1C) is copied out and back.
        f32 mtx[16];
        for (u32 k = 0; k < 16; k++)
            mtx[k] = mem_f32(node + 28 + 4 * k);
        mtx_rotate_y(mtx, (f32)((f64)i * 90.0));  // f64 90.0 at 0x800E6838
        for (u32 k = 0; k < 16; k++)
            mem_wf32(node + 28 + 4 * k, mtx[k]);
        node += 220;
    }
    mem_w32(node - 220 + 8, 0);  // the last node has no next
    node_tree_update(0x800E9410);
}

// N64 0x80091A34: points the 4 crowd nodes (0x800E94EC) at the first crowd list when the toggle 0x800E63D4 is set,
// else at the second, then flips the toggle: the crowd's two-frame animation.
void crowd_frame_swap() {
    u32 list;
    if (mem_u32(0x800E63D4) != 0)  // u32 toggle
        list = mem_u32(A_CROWD_LIST_A);
    else
        list = mem_u32(A_CROWD_LIST_B);
    for (u32 node = A_CROWD_NODES; node != 0x800E985C; node += 220)
        node_set_model(node, list);
    mem_w32(0x800E63D4, mem_u32(0x800E63D4) ^ 1);
}

// N64 0x80091ABC: frees the two crowd lists and their parts (the arena's part count from 0x800E6370, or 3 when
// 0x800EB812 is set) and clears their pointers.
void crowd_lists_free() {
    if (mem_s16(A_ARENA_LOW_DETAIL) == 0) {
        scenery_object_free(A_CROWD_LIST_A_PARTS, mem_u32(A_CROWD_LIST_A), mem_s8(A_CROWD_PART_COUNTS + (s32)mem_s16(A_ARENA)));
        scenery_object_free(A_CROWD_LIST_B_PARTS, mem_u32(A_CROWD_LIST_B), mem_s8(A_CROWD_PART_COUNTS + (s32)mem_s16(A_ARENA)));
    } else {
        scenery_object_free(A_CROWD_LIST_A_PARTS, mem_u32(A_CROWD_LIST_A), 3);
        scenery_object_free(A_CROWD_LIST_B_PARTS, mem_u32(A_CROWD_LIST_B), 3);
    }
    mem_w32(A_CROWD_LIST_A, 0);
    mem_w32(A_CROWD_LIST_B, 0);
}

// N64 0x80091B80: builds the weapon models: four display lists (two of 2 parts from the meshes at 0x800E6400, two
// of 3 parts from 0x800E640C / 0x800E641C), then the 4 weapon nodes (0x800EB820, 220 bytes) bound to the first
// list and hidden, and their 92-byte records (0x800EBD40) cleared: no holder, no type, position 0. These are the
// lists weapon_models_free frees and weapon_model_set uses.
void weapon_models_build() {
    mem_w32(A_OBJ_TYPE0_LIST, scenery_object(A_OBJ_TYPE0_PARTS, 0x800E6400, 0x800E6404, 2));
    mem_w32(A_OBJ_TYPE1_LIST, scenery_object(A_OBJ_TYPE1_PARTS, 0x800E6400, 0x800E6408, 2));
    mem_w32(A_OBJ_TYPE2_LIST, scenery_object(A_OBJ_TYPE2_PARTS, 0x800E640C, 0x800E6414, 3));
    mem_w32(A_OBJ_TYPE3_LIST, scenery_object(A_OBJ_TYPE3_PARTS, 0x800E641C, 0x800E6424, 3));
    u32 node = A_OBJ_NODES;
    for (u32 model = A_OBJ_MODELS; model != A_HUD_CLOCK_NODES; model += 92) {
        node_init(node, 3, 0.0f, 0.0f, 0.0f);
        node_bind_model_ex(node, A_OBJ_TYPE0_PARTS, mem_u32(A_OBJ_TYPE0_LIST), 0);
        draw_list_add_unique(node);
        u32 display = mem_u32(node + 20);  // display record (+0x14)
        mem_w32(display, mem_u32(display) | node_display::Hidden);
        mem_w8(model + 0, 0);
        mem_w8(model + 3, 0xFF);  // s8 -1: the type weapon_model_set compares with
        mem_w8(model + 2, 0xFF);  // s8 -1
        mem_w32(model + 16, 0);
        mem_w32(model + 20, 0);
        mem_w32(model + 24, 0);
        mem_wf32(model + 4, 0.0f);
        mem_wf32(model + 8, 0.0f);
        mem_wf32(model + 12, 0.0f);
        node += 220;
    }
}

// N64 0x80091D14: frees the four weapon display lists and their parts (built by weapon_models_build) and clears
// their pointers.
void weapon_models_free() {
    scenery_object_free(A_OBJ_TYPE0_PARTS, mem_u32(A_OBJ_TYPE0_LIST), 2);
    mem_w32(A_OBJ_TYPE0_LIST, 0);
    scenery_object_free(A_OBJ_TYPE1_PARTS, mem_u32(A_OBJ_TYPE1_LIST), 2);
    mem_w32(A_OBJ_TYPE1_LIST, 0);
    scenery_object_free(A_OBJ_TYPE2_PARTS, mem_u32(A_OBJ_TYPE2_LIST), 3);
    mem_w32(A_OBJ_TYPE2_LIST, 0);
    scenery_object_free(A_OBJ_TYPE3_PARTS, mem_u32(A_OBJ_TYPE3_LIST), 3);
    mem_w32(A_OBJ_TYPE3_LIST, 0);
}

// N64 0x80091DA8: sets weapon object `weapon`'s model by its type (0-3; anything else hides it) and attaches it to
// the holder's hand node or leaves it on the floor at its last world position (or at `pose`).
// - The model record is 0x800EBD40 + 92 x weapon (s8 +1 probe count, s8 +2 holder, s8 +3 type, f32 +4/+8/+12
//   position, s32 +16/+20/+24 rotation and +28 yaw in 4096ths of a turn, f32 +32/+36/+40 world position from
//   weapons_draw); its render node 0x800EB820 + 220 x weapon (+0 the parent node, +20 the display record).
// - `pose` is an RDRAM record (f32 x, y, z, s32 three angles) or 0.
// - A new type: shows the node, binds the type's model (node_bind_model_ex with the list 0x800EBB98 / 0x800EBBF0 /
//   0x800EBC48 / 0x800EBCC8 and the word before it) and sets the probe count (2, 2, 4, 4); another type: count 0,
//   node hidden, type -1. The type is stored.
// - A new holder >= 0: parent = the holder's model node 17 (A_MODEL_NODES + 23 x 220 x holder + 17 x 220), angles 0.
//   A new holder < 0 (dropped): no parent, the angles from the old holder's joints (joint 0 +0x78 as the yaw, joint
//   17's rotation, degrees x 4096 / 360 in f64), the position from the world position with x negated. The holder is
//   stored.
// - The same holder, both -1, a model, and `pose` given: the position (x negated) and angles from `pose`.
// - Holder >= 0 and anything changed: the in-hand offset by type: (-20, -5, 30) for 0 and 1, (10, -5, 40) for 2
//   and 3.
void weapon_model_set(s16 weapon, s16 holder, s16 type, u32 pose) {
    u32 model = A_OBJ_MODELS + 92 * (s32)weapon;  // the weapon's model record
    s32 changed = 0;
    if (type != mem_s8(model + 3)) {
        u32 node = A_OBJ_NODES + 220 * (s32)weapon;  // the weapon's render node
        u32 display = mem_u32(node + 20);
        mem_w32(display, mem_u32(display) & ~(u32)node_display::Hidden);  // shown
        switch (type) {
        case 0:
            node_bind_model_ex(node, A_OBJ_TYPE0_PARTS, mem_u32(A_OBJ_TYPE0_LIST), 0);
            mem_w8(model + 1, 2);  // probe points
            break;
        case 1:
            node_bind_model_ex(node, A_OBJ_TYPE1_PARTS, mem_u32(A_OBJ_TYPE1_LIST), 0);
            mem_w8(model + 1, 2);
            break;
        case 2:
            node_bind_model_ex(node, A_OBJ_TYPE2_PARTS, mem_u32(A_OBJ_TYPE2_LIST), 0);
            mem_w8(model + 1, 4);
            break;
        case 3:
            node_bind_model_ex(node, A_OBJ_TYPE3_PARTS, mem_u32(A_OBJ_TYPE3_LIST), 0);
            mem_w8(model + 1, 4);
            break;
        default:
            mem_w8(model + 1, 0);
            display = mem_u32(node + 20);
            mem_w32(display, mem_u32(display) | node_display::Hidden);
            type = -1;
            break;
        }
        mem_w8(model + 3, (u8)type);
        changed = 1;
    }
    s8 old_holder = mem_s8(model + 2);
    if (holder != old_holder) {
        u32 node = A_OBJ_NODES + 220 * (s32)weapon;
        if (holder >= 0) {
            // Parent: the holder's model node 17 (the hand).
            mem_w32(node + 0, A_MODEL_NODES + 5060 * (s32)holder + 3740);
            mem_w32(model + 28, 0);
            mem_w32(model + 16, 0);
            mem_w32(model + 20, 0);
            mem_w32(model + 24, 0);
            changed = 1;
        } else {
            mem_w32(node + 0, 0);  // no parent
            // The old holder's joint records (0x7C each, 23 per slot).
            u32 joints = A_MODEL_JOINTS + 2852 * (s32)mem_s8(model + 2);
            // ? joint 0 +0x78 is taken as the yaw; joint 17 +0/+4/+8 is the hand's rotation (degrees).
            mem_w32(model + 28, (u32)(s32)((f64)mem_f32(joints + 120) * 4096.0 / 360.0));
            mem_w32(model + 16, (u32)(s32)((f64)mem_f32(joints + 2108) * 4096.0 / 360.0));
            mem_wf32(model + 8, mem_f32(model + 36));
            mem_wf32(model + 12, mem_f32(model + 40));
            mem_w32(model + 20, (u32)(s32)((f64)mem_f32(joints + 2112) * 4096.0 / 360.0));
            mem_wf32(model + 4, -mem_f32(model + 32));
            mem_w32(model + 24, (u32)(s32)((f64)mem_f32(joints + 2116) * 4096.0 / 360.0));
        }
        mem_w8(model + 2, (u8)holder);
    } else if (old_holder == -1 && mem_s8(model + 3) != -1 && pose != 0) {
        mem_wf32(model + 4, -mem_f32(pose + 0));
        mem_wf32(model + 8, mem_f32(pose + 4));
        mem_wf32(model + 12, mem_f32(pose + 8));
        mem_w32(model + 16, mem_u32(pose + 12));
        mem_w32(model + 20, mem_u32(pose + 16));
        mem_w32(model + 24, mem_u32(pose + 20));
    }
    if (holder < 0)
        return;
    if (changed == 0)
        return;
    // The offset in the hand, by type.
    switch (mem_s8(model + 3)) {
    case 0:
        mem_wf32(model + 4, -20.0f);
        mem_wf32(model + 8, -5.0f);
        mem_wf32(model + 12, 30.0f);
        break;
    case 1:
        mem_wf32(model + 4, -20.0f);
        mem_wf32(model + 8, -5.0f);
        mem_wf32(model + 12, 30.0f);
        break;
    case 2:
        mem_wf32(model + 4, 10.0f);
        mem_wf32(model + 8, -5.0f);
        mem_wf32(model + 12, 40.0f);
        break;
    case 3:
        mem_wf32(model + 4, 10.0f);
        mem_wf32(model + 8, -5.0f);
        mem_wf32(model + 12, 40.0f);
        break;
    }
}

// N64 0x800921D0: places the four weapon objects in use (model records 0x800EBD40, 92 bytes; render nodes
// 0x800EB820, 220 bytes) and sets each node's byte +24 (? the lighting zone the node is drawn with).
// - Skips a record whose type (s8 +3) is -1.
// - Local matrix (node +28) = rotate_xyz(+16, +20, +24) x rotate_y(+28), the s32 angles x 360 / 4096 (f64
//   0.087890625), translated to (+4, +8, +12); node_tree_update; the world origin of the node's world matrix
//   (node +92) goes to +32/+36/+40.
// - With a type, each probe point k < count (s8 +1) at (x, 0, z) from the s8 tables 0x800E63E0 / 0x800E63F0 [type x 4
//   + k] is transformed into +44 + 12k.
// - Held (s8 +2 >= 0): byte +24 copied from the holder's model node 17. On the floor, from the last point transformed
//   (the last probe, or the origin): at height >= 90 within |x|, |z| < 230 (the ring) 4; at height >= 90 within the
//   apron square (point_in_ring_area, |x|, |z| < 280) 5 if the table word 0x80058810 by quadrant ((x + z < 0) x 2 |
//   (x - z < 0)) is not 0, else 1; elsewhere the table word itself (its low byte).
void weapons_draw() {
    for (s32 i = 0; i < 4; i++) {
        u32 model = A_OBJ_MODELS + 92 * i;  // the weapon's model record
        if (mem_s8(model + 3) == -1)
            continue;
        u32 node = A_OBJ_NODES + 220 * i;  // its render node
        s16 holder = mem_s8(model + 2);
        f32 rotation[16];  // sp+200
        f32 yaw[16];       // sp+264
        // 0x800E6850: f64 0.087890625 (360 / 4096)
        mtx_rotate_joint(rotation, (f32)((f64)mem_s32(model + 16) * 0.087890625),
                       (f32)((f64)mem_s32(model + 20) * 0.087890625), (f32)((f64)mem_s32(model + 24) * 0.087890625));
        mtx_rotate_y(yaw, (f32)((f64)mem_s32(model + 28) * 0.087890625));
        // The original multiplies straight into node + 28 and sets the translation there; the host builds the
        // matrix in a local and copies it in.
        f32 local[16];
        mtx_mul(rotation, yaw, local);
        mtx_set_translation(local, mem_f32(model + 4), mem_f32(model + 8), mem_f32(model + 12));
        for (u32 k = 0; k < 16; k++)
            mem_wf32(node + 28 + 4 * k, local[k]);
        node_tree_update(node);
        u32 point = model + 32;  // the last point transformed (s4)
        mtx_mul_point(node + 92, 0.0f, 0.0f, 0.0f, model + 32, model + 36, model + 40);
        if (mem_s8(model + 3) != -1) {
            for (s32 k = 0; k < mem_s8(model + 1); k++) {
                s32 probe = mem_s8(model + 3) * 4 + k;
                point = model + 44 + 12 * k;
                // s8 probe x / z per type (4 each) at 0x800E63E0 / 0x800E63F0
                mtx_mul_point(node + 92, (f32)mem_s8(0x800E63E0 + probe), 0.0f, (f32)mem_s8(0x800E63F0 + probe),
                              point, point + 4, point + 8);
            }
        }
        if (mem_s8(model + 2) >= 0) {
            // The holder's model node 17, byte +24.
            mem_w8(node + 24, mem_u8(A_MODEL_NODES + 5060 * (s32)holder + 3764));
            continue;
        }
        f32 x = mem_f32(point + 0);
        f32 y = mem_f32(point + 4);
        f32 z = mem_f32(point + 8);
        // 0x800E6848: f64 90.0 (the mat height)
        // |x| and |z| are the inline abs.s (not a call to absf).
        if (90.0 <= (f64)y && (x < 0.0f ? -x : x) < 230.0f && (z < 0.0f ? -z : z) < 230.0f) {
            mem_w8(node + 24, 4);  // in the ring
        } else if (90.0 <= (f64)y && point_in_ring_area(x, z) != 0) {
            s32 quadrant = ((f64)(x + z) < 0.0 ? 1 : 0) << 1 | ((f64)(x - z) < 0.0 ? 1 : 0);
            if (ring_side_draw_mode(quadrant) != 0)
                mem_w8(node + 24, 5);
            else
                mem_w8(node + 24, 1);
        } else {
            s32 quadrant = ((f64)(x + z) < 0.0 ? 1 : 0) << 1 | ((f64)(x - z) < 0.0 ? 1 : 0);
            mem_w8(node + 24, (u8)ring_side_draw_mode(quadrant));
        }
    }
}

// N64 0x800925E0: sets up a HUD image node: node_init (kind 5 at the origin), an empty image list
// (hud_image_build with no image), node_tree_update, hidden (display record flag 0x80) at depth -3000 (display
// record +36, f32 0x800E6860).
void hud_node_init(u32 node) {
    node_init(node, 5, 0.0f, 0.0f, 0.0f);
    hud_image_build(node, 0, 0.0f, 0.0f);
    node_tree_update(node);
    u32 display = mem_u32(node + 20);
    mem_w32(display, mem_u32(display) | node_display::Hidden);
    mem_wf32(mem_u32(node + 20) + 36, -3000.0f);
}

// N64 0x80092660: writes a HUD sprite's per-frame list (+16): s16 +8 / +10 = 1, render mode, a shade-only combiner,
// then a branch to the fixed quad list (+20) when there is one, else G_ENDDL.
void hud_rect_dl(u32 sprite) {
    u32 list = mem_u32(sprite + 16);
    mem_w16(sprite + 8, 1);
    mem_w16(sprite + 10, 1);
    mem_w32(list + 0, 0xB900031D);  // G_SETOTHERMODE_L (F3D) render mode 0x0F0A4000
    mem_w32(list + 4, 0x0F0A4000);
    mem_w32(list + 8, 0xFCFFFFFF);  // G_SETCOMBINE (shade colour)
    mem_w32(list + 12, 0xFFFE793C);
    if (mem_u32(sprite + 20) != 0) {
        mem_w32(list + 16, 0x06010000);  // G_DL, no push: branch to the fixed list
        mem_w32(list + 20, mem_u32(sprite + 20) + 0x80000000u);
    } else {
        mem_w32(list + 16, 0xB8000000);  // G_ENDDL (F3D)
        mem_w32(list + 20, 0);
    }
}

// N64 0x8009290C: rewrites a 16-entry palette (u16 RGBA5551 at `tlut`) as IA16 entries 0xFF00 | v, v being one
// channel of the colour as 8 bits (red for channel 0, green for 1, blue otherwise; (c & 0xF8) + 7, or 0).
void tlut_channel_to_ia16(u32 tlut, u8 channel) {
    for (s32 i = 0; i < 16; i++) {
        u32 entry = tlut + 2 * i;
        s32 value;
        if (channel == 0)
            value = (mem_u16(entry) >> 8) & 0xF8;  // red
        else if (channel == 1)
            value = (mem_u16(entry) >> 3) & 0xF8;  // green
        else
            value = (mem_u16(entry) << 2) & 0xF8;  // blue
        u16 level = (u16)value;
        if (value > 0)
            level = (u16)(value + 7);
        mem_w16(entry, (u16)(level | 0xFF00));
    }
}

// N64 0x80093D18: one frame of a two-part result pop-up: `node` / `sprite` drawn white, `shadow_node` /
// `shadow_sprite` in (111, 0, 31), anchors 0.5 / -0.2 (f32 0x800E68D8..), scale 1.5, by `step`. Returns 1 when the
// node is hidden (nothing drawn) or the pop-up is over (both hidden then), else 0.
// - 0-7: the two slide in from the sides at y 90: x = 35 x step - 36 and 516 - 35 x step.
// - 8-12: x = 240 -/+ the u8 table 0x800E6658[step] (the bounce), y 90.
// - 13-14: both at (240, 90).
// - 15-16: they part: (282 - 3 x step, 132 - 3 x step) and (212 + 2 x step, 48 + 3 x step).
// - 17-20: the node at (237, 88), the shadow at (243, 92), both white.
// - 21-29: the shadow fades from white to (591 - 16 x step, 885 - 30 x step, 780 - 25 x step).
// - 30-53: the shadow in (111, 0, 31).
// - 54-56: both at alpha 5115 - 90 x step (low byte).
// - 57 on: both at alpha 0, both hidden, returns 1.
s32 hud_popup_slide_animate(u32 node, u32 sprite, u32 shadow_node, u32 shadow_sprite, s16 step) {
    s32 over = 1;  // sp+76
    // +20: the node's display word pointer
    if (mem_u32(mem_u32(node + 20)) & node_display::Hidden)
        return over;
    over = 0;
    if (step < 8) {
        s32 slide = step * 35;
        hud_text(node, sprite, (s16)(slide - 36), 90, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, (s16)(516 - slide), 90, 0.5f, -0.2f, 1.5f, 1.5f, 111, 0, 31, 255);
    } else if (step < 13) {
        // u8 bounce offsets by step (0x800E6658, read from step 8)
        hud_text(node, sprite, (s16)(240 - mem_u8(0x800E6658 + step)), 90, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255,
                 255);
        hud_text(shadow_node, shadow_sprite, (s16)(mem_u8(0x800E6658 + step) + 240), 90, 0.5f, -0.2f, 1.5f, 1.5f,
                 111, 0, 31, 255);
    } else if (step < 15) {
        hud_text(node, sprite, 240, 90, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 240, 90, 0.5f, -0.2f, 1.5f, 1.5f, 111, 0, 31, 255);
    } else if (step < 17) {
        s32 offset = step * 3;
        hud_text(node, sprite, (s16)(282 - offset), (s16)(132 - offset), 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, (s16)(step * 2 + 212), (s16)(offset + 48), 0.5f, -0.2f, 1.5f, 1.5f, 111,
                 0, 31, 255);
    } else if (step < 21) {
        hud_text(node, sprite, 237, 88, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 243, 92, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, 255);
    } else if (step < 30) {
        hud_text(node, sprite, 237, 88, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 243, 92, 0.5f, -0.2f, 1.5f, 1.5f, (u8)(591 - step * 16),
                 (u8)(885 - step * 30), (u8)(780 - step * 25), 255);
    } else if (step < 54) {
        hud_text(node, sprite, 237, 88, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, 255);
        hud_text(shadow_node, shadow_sprite, 243, 92, 0.5f, -0.2f, 1.5f, 1.5f, 111, 0, 31, 255);
    } else if (step < 57) {
        u8 alpha = (u8)(5115 - step * 90);
        hud_text(node, sprite, 237, 88, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, alpha);
        hud_text(shadow_node, shadow_sprite, 243, 92, 0.5f, -0.2f, 1.5f, 1.5f, 111, 0, 31, alpha);
    } else {
        hud_text(node, sprite, 237, 88, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255, 255, 0);
        hud_text(shadow_node, shadow_sprite, 243, 92, 0.5f, -0.2f, 1.5f, 1.5f, 111, 0, 31, 0);
        u32 display = mem_u32(node + 20);
        mem_w32(display, mem_u32(display) | node_display::Hidden);
        u32 shadow_display = mem_u32(shadow_node + 20);
        mem_w32(shadow_display, mem_u32(shadow_display) | node_display::Hidden);
        over = 1;
    }
    return over;
}

// N64 0x800952EC: builds every HUD node, sprite and texture for the match, then lays out the panels.
// - The panel count (u8 0x800EFE80) = `wrestler_count`; texts_init (heap buffers and files 1, 2 ... for the
//   HUD text); s16 0x800EFE84 = 0, 0x800EFE86 = 1, 0x800EFE88 = 0.
// - Five image nodes 0x800EBEB0 (220 apart) by hud_node_init; eleven texture pairs 0x800EC300 (8 apart) from files
//   633.. with palette 632.
// - Pin count: three sprite pairs 0x800EC518 / 0x800EC590 (files 649.. / 645.., palettes 648 / 644) and nodes
//   0x800EC438, 0x800EC358.
// - Count-out digits: two digits of ten sprite pairs 0x800EC980 / 0x800ECCA0 (400 apart per digit; files 662.. /
//   652..) and nodes 0x800EC7C8 / 0x800EC610 (220 apart).
// - Messages: two sprite pairs 0x800ED190 / 0x800ED1E0 (file table 0x800E65FC + 1 / itself, palettes 629 / 628,
//   channel 2), nodes 0x800ED0B0, 0x800ECFD0.
// - Result message: seven sprite pairs 0x800ED3F8 / 0x800ED510 (file tables 0x800E652C / 0x800E651C), nodes
//   0x800ED318, 0x800ED238; kind 0x800ED628 = -1, timer 0x800ED62A = 0.
// - Second pop-up: seven sprite pairs 0x800ED7F0 / 0x800ED908 (file table 0x800E654C, textured only where the entry
//   is >= 0), nodes 0x800ED710, 0x800ED630; index 0x800EDA20 = -1.
// - Banner: three sprite pairs 0x800EDD98 / 0x800EDE10 (file table 0x800E6600), nodes 0x800EDBE0, 0x800EDCBC,
//   0x800EDA28, 0x800EDB04; its counter 0x800EDE88 = -1.
// - 21 texture pairs 0x800EE200 (files 672.., palette 693); four sprites 0x800EE2A8 with nodes 0x800EDE90 and bytes
//   0x800EE348 = -1.
// - Texture pairs 0x800EE6F0 (631 / 630), 0x800EEB08 (2872 / 2871), 0x800EEB10 (2874 / 2873); five at 0x800EEFC8
//   from the s16 table 0x800E6630 (file + 1 / file); eight at 0x800EF810 (files 619.., palette 627).
// - Per wrestler panel i (0-3): sprite 0x800EE6F8 bound to 0x800EE6F0, node 0x800EE380; sprite 0x800EF400, nodes
//   0x800EF090 and 0x800EE798; sprites 0x800EEB18 (bound to 0x800EEB08) and 0x800EEBB8 (bound to 0x800EEB10);
//   sprite 0x800EEFF0, node 0x800EEC58, and when the slot holds a wrestler the sprite is bound to the pair
//   0x800EEFC8 + 8 x its g_slot_pad; sprite 0x800EF850, node 0x800EF4A0; byte 0x800EF8F0 + i = -1; node 0x800EF8F8
//   initialised (kind 5) only; word 0x800EFC68 + 4i = 0. Sprites 40 apart, nodes 220 apart.
// - hud_layout.
void hud_init(u8 wrestler_count) {
    mem_w8(A_HUD_PANEL_COUNT, wrestler_count);  // u8: the HUD panel count
    texts_init();
    mem_w16(A_RESULT_SHOWN, 0);
    mem_w16(A_PLAY_LOCK, 1);
    mem_w16(A_PANELS_ON, 0);  // s16: panels on (set when the banner ends)
    for (u32 node = A_HUD_CLOCK_NODES; node < 0x800EC2FC; node += 220)
        hud_node_init(node);
    for (s32 i = 0; i < 11; i++)
        tex_pal_load(A_DIGIT_GLYPHS + 8 * i, (s16)(633 + i), 632);
    // The pin count.
    for (s32 i = 0; i < 3; i++) {
        hud_sprite_alloc(A_HUD_PIN_SPRITES + 40 * i);
        hud_sprite_set_texture(A_HUD_PIN_SPRITES + 40 * i, (s16)(649 + i), 648, 0);
        hud_sprite_alloc(A_HUD_PIN_SHADOW_SPRITES + 40 * i);
        hud_sprite_set_texture(A_HUD_PIN_SHADOW_SPRITES + 40 * i, (s16)(645 + i), 644, 0);
    }
    hud_node_build(A_HUD_PIN_SHADOW_NODE);
    hud_node_build(A_HUD_PIN_NODE);
    // The count-out digits (tens, ones).
    u32 shadow_node = A_CO_SHADOW_NODES;
    u32 sprites = A_CO_SPRITES;
    u32 shadow_sprites = A_CO_SHADOW_SPRITES;
    for (u32 node = A_CO_NODES; node < A_CO_SHADOW_NODES; node += 220) {
        for (s32 i = 0; i < 10; i++) {
            hud_sprite_alloc(sprites + 40 * i);
            hud_sprite_set_texture(sprites + 40 * i, (s16)(662 + i), 648, 0);
            hud_sprite_alloc(shadow_sprites + 40 * i);
            hud_sprite_set_texture(shadow_sprites + 40 * i, (s16)(652 + i), 644, 0);
        }
        hud_node_build(shadow_node);
        hud_node_build(node);
        sprites += 400;
        shadow_sprites += 400;
        shadow_node += 220;
    }
    // The rope break / near fall messages: s16 file numbers at 0x800E65FC (2).
    for (s32 i = 0; i < 2; i++) {
        hud_sprite_alloc(A_HUD_MSG_SPRITES + 40 * i);
        hud_sprite_alloc(A_HUD_MSG_SHADOW_SPRITES + 40 * i);
        hud_sprite_set_texture(A_HUD_MSG_SPRITES + 40 * i, (s16)(mem_s16(0x800E65FC + 2 * i) + 1), 629, 2);
        hud_sprite_set_texture(A_HUD_MSG_SHADOW_SPRITES + 40 * i, mem_s16(0x800E65FC + 2 * i), 628, 2);
    }
    hud_node_build(A_HUD_MSG_SHADOW_NODE);
    hud_node_build(A_HUD_MSG_NODE);
    // The result message: s16 file numbers at 0x800E652C / 0x800E651C (7 each).
    for (s32 i = 0; i < 7; i++) {
        hud_sprite_alloc(A_RESULT_MSG_SPRITES + 40 * i);
        hud_sprite_set_texture(A_RESULT_MSG_SPRITES + 40 * i, mem_s16(0x800E652C + 2 * i), 648, 0);
        hud_sprite_alloc(A_RESULT_MSG_SHADOW_SPRITES + 40 * i);
        hud_sprite_set_texture(A_RESULT_MSG_SHADOW_SPRITES + 40 * i, mem_s16(0x800E651C + 2 * i), 644, 0);
    }
    hud_node_build(A_RESULT_MSG_SHADOW_NODE);
    hud_node_build(A_RESULT_MSG_NODE);
    mem_w16(A_RESULT_MSG_KIND, result_msg::None);  // s16: the result message kind
    mem_w16(A_RESULT_MSG_DELAY, 0);       // s16: its delay
    // The second pop-up: s16 file numbers at 0x800E654C (7; negative: no texture).
    for (s32 i = 0; i < 7; i++) {
        hud_sprite_alloc(A_CLOCK_EVENT_SPRITES + 40 * i);
        hud_sprite_alloc(A_CLOCK_EVENT_LAYER_SPRITES + 40 * i);
        s16 file = mem_s16(0x800E654C + 2 * i);
        if (file >= 0) {
            hud_sprite_set_texture(A_CLOCK_EVENT_SPRITES + 40 * i, (s16)(file + 1), 648, 0);
            hud_sprite_set_texture(A_CLOCK_EVENT_LAYER_SPRITES + 40 * i, mem_s16(0x800E654C + 2 * i), 644, 0);
        }
    }
    hud_node_build(A_CLOCK_EVENT_LAYER_NODE);
    hud_node_build(A_CLOCK_EVENT_NODE);
    mem_w16(A_CLOCK_EVENT, 0xFFFF);  // s16: the second pop-up's index, -1 none
    // The match-start banner: s16 file numbers at 0x800E6600 (3).
    for (s32 i = 0; i < 3; i++) {
        hud_sprite_alloc(A_INTRO_BANNER_SPRITES + 40 * i);
        hud_sprite_set_texture(A_INTRO_BANNER_SPRITES + 40 * i, (s16)(mem_s16(0x800E6600 + 2 * i) + 1), 648, 0);
        hud_sprite_alloc(A_INTRO_BANNER_SHADOW_SPRITES + 40 * i);
        hud_sprite_set_texture(A_INTRO_BANNER_SHADOW_SPRITES + 40 * i, mem_s16(0x800E6600 + 2 * i), 644, 0);
    }
    hud_node_build(A_INTRO_BANNER_SHADOW_NODES);
    hud_node_build(A_INTRO_BANNER_SHADOW_NODE_1);
    hud_node_build(A_INTRO_BANNER_NODES);
    hud_node_build(A_INTRO_BANNER_NODE_1);
    mem_w16(A_INTRO_BANNER_STEP, 0xFFFF);  // s16: the banner's frame counter, -1 off
    for (s32 i = 0; i < 21; i++)
        tex_pal_load(A_HITS_LEFT_PAIRS + 8 * i, (s16)(672 + i), 693);
    for (s32 i = 0; i < 4; i++) {
        hud_sprite_alloc(A_HITS_LEFT_SPRITES + 40 * i);
        hud_node_build(A_HITS_LEFT_NODES + 220 * i);
        mem_w8(A_HITS_LEFT_SHOWN + i, 0xFF);  // s8 per panel: -1
    }
    tex_pal_load(A_FRAME_PAIR, 631, 630);
    tex_pal_load(A_BADGE_SPECIAL_PAIR, 2872, 2871);
    tex_pal_load(A_BADGE_EMPTY_PAIR, 2874, 2873);
    for (u32 i = 0; i < 5; i++) {
        s16 file = mem_s16(0x800E6630 + 2 * i);  // s16 palette file numbers (the texture is the next file)
        tex_pal_load(A_MARK_PAIRS + 8 * i, (s16)(file + 1), file);
    }
    for (s32 i = 0; i < 8; i++)
        tex_pal_load(A_HUD_PAIRS_EF810 + 8 * i, (s16)(619 + i), 627);
    // The four wrestler panels.
    for (s32 i = 0; i < 4; i++) {
        hud_sprite_alloc(A_FRAME_SPRITES + 40 * i);
        node_set_xy(A_FRAME_SPRITES + 40 * i, A_FRAME_PAIR);
        hud_node_build(A_FRAME_NODES + 220 * i);
        hud_sprite_alloc(A_BAR_SPRITES + 40 * i);
        hud_node_build(A_BAR_NODES + 220 * i);
        hud_node_build(A_BADGE_NODES + 220 * i);
        hud_sprite_alloc(A_BADGE_SPECIAL_SPRITES + 40 * i);
        node_set_xy(A_BADGE_SPECIAL_SPRITES + 40 * i, A_BADGE_SPECIAL_PAIR);
        hud_sprite_alloc(A_BADGE_EMPTY_SPRITES + 40 * i);
        node_set_xy(A_BADGE_EMPTY_SPRITES + 40 * i, A_BADGE_EMPTY_PAIR);
        hud_sprite_alloc(A_MARK_SPRITES + 40 * i);
        hud_node_build(A_MARK_NODES + 220 * i);
        if (mem_s32(A_ROSTER_SLOTS + 4 * i) > 0)  // the slot holds a wrestler: its controller's pair
            node_set_xy(A_MARK_SPRITES + 40 * i, A_MARK_PAIRS + 8 * mem_s32(A_SLOT_PAD + 4 * i));
        hud_sprite_alloc(A_HUD_SPRITES_EF850 + 40 * i);
        hud_node_build(0x800EF4A0 + 220 * i);
        mem_w8(0x800EF8F0 + i, 0xFF);  // s8 per panel: -1
        node_init(A_SLOT_TEXT_NODES + 220 * i, 5, 0.0f, 0.0f, 0.0f);
        mem_w32(A_SLOT_TEXTS + 4 * i, 0);  // u32 per panel: cleared
    }
    hud_layout();
}

// N64 0x80095AF4: the HUD's per-frame draw.
// - Unless `paused`: the messages (only with two panels, u8 0x800EFE80), the pin count / count-out / pop-ups
//   (hud_counts_tick) and the match-start banner (hud_banner_play).
// - Then the main panels (hud_panels_draw) when u8 0x80061FEE is 0 and the panels are on (s16 0x800EFE88), else
//   hud_panels_hide.
void hud_draw_all(s16 paused) {
    if (paused == 0) {
        if (mem_u8(A_HUD_PANEL_COUNT) == 2)  // the HUD panel count
            hud_message_banner_tick();
        hud_counts_tick();
        hud_banner_play();
    }
    // u8 0x80061FEE: ? an option that turns the panels off; s16 0x800EFE88: panels on
    if (mem_u8(A_OPT_HUD_OFF) == 0 && mem_s16(A_PANELS_ON) != 0)
        hud_panels_draw();
    else
        hud_panels_hide();
}

// Static helper (no N64 address of its own; static here): the compiler's inline f64 -> u32 conversion as
// hud_panels_draw has it (cvt.w.d with the rounding mode set to toward zero). A value the s32 conversion rejects is
// converted less 2^31 with the top bit set, or gives 0xFFFFFFFF if that fails too; a negative result gives
// 0xFFFFFFFF. The f64 twin of hud_panel_f32_to_u32 (wt_hud_draw.cpp).
static u32 hud_main_f64_to_u32(f64 v) {
    if (!(v > -2147483649.0 && v < 2147483648.0)) {  // cvt.w.d raised invalid / overflow
        f64 less = v - 2147483648.0;
        if (!(less > -2147483649.0 && less < 2147483648.0))
            return 0xFFFFFFFFu;
        return (u32)(s32)less | 0x80000000u;
    }
    s32 r = (s32)v;
    if (r < 0)
        return 0xFFFFFFFFu;
    return (u32)r;
}

// Static helper (no N64 address of its own; Revenge's panels_bar_channel): one colour channel of the spirit bar,
// sqrt((f32)((f64)(f32)level / divisor)) * 255.0f converted to u32 and kept to its low byte (cvt.s.w, cvt.d.s,
// div.d, cvt.s.d, sqrt.s, mul.s). The divisor is a division here (Revenge multiplies by its reciprocal).
static u32 hud_main_bar_channel(s32 level, f64 divisor) {
    f32 root = sqrtf_n64((f32)((f64)(f32)level / divisor));  // sqrt.s inline
    return hud_panel_f32_to_u32(root * 255.0f) & 0xFF;
}

// Static helper (no N64 address of its own; Revenge's panels_mark_blend): moves a channel toward `target` while
// the rise / fall marker runs: channel * (1.0 - fade) in double plus target * fade in single, low byte kept.
static u32 hud_main_blend(u32 channel, f32 fade, f32 target) {
    f32 toward = target * fade;
    f64 keep = 1.0 - (f64)fade;
    return hud_main_f64_to_u32((f64)channel * keep + (f64)toward) & 0xFF;
}

// N64 0x800960A0: draws the wrestler panels each frame, for each of the u8 0x800EFE80 panels (records 0x800EE350,
// 12 bytes: +0 flags (bits 0-1 the place, 0x40 rising, 0x80 falling), +1 blink counter, +2 bounce phase, +3 marker
// frames left, +4 s16 spirit shown, +6 s16 SPECIAL frames left, +8 / +10 s16 x / y).
// Revenge: hud_panels_draw (0x80094A9C) (a missed pairing). What differs:
// - No palette step, no spirit copy (0x80075468), no half colour for a slot out of play, no apron-walk marker and
//   no frame counter.
// - The bar colour divides by 40.0 / 60.0 (Revenge multiplies by 0.025 / 0.0166...).
// - Only spirit 100 shows the badge (the SPECIAL badge, at the record's x + 42, y + 7); any other spirit hides
//   it. The empty-badge branch of Revenge is still in the code but unreachable (see below).
// - The bar is at the record's (x + 43, y + 3), length spirit / 2.0f + bounce in f32.
// - A hidden frame (node 0x800EEC58) is drawn itself (0.75 x 0.5) at x from s16 0x800E6644 by place, y - 3, and
//   shown with node 0x800EE380 and the bar; Revenge draws its marker node there instead.
// - The hits-left panel: one digit table (0x800EE200) for every place, bound into the sprite with node_set_xy;
//   a count of 0 shows digit 0 (only a negative count hides it); drawn at 2.0 x 2.0, anchors (0, 0.5), x from
//   s16 0x800E6608 by place, y + 6.
// The steps, per slot:
// - The spirit (hud_spirit_value -> +4, SPECIAL frames -> +6); on a change, the rise (0x40) or fall (0x80)
//   marker for 6 frames.
// - Bar colour: under 40, (0, sqrt(v / 40), sqrt((40 - v) / 40)) x 255; else (sqrt((v - 40) / 60),
//   sqrt((100 - v) / 60), 0) x 255; while a marker runs, blended toward (255, 223, 191) rising or (64, 64, 127)
//   falling by frames left / 6, and the frames left count down (the marker bits cleared at 0).
// - Bounce: period (100 - v) * 0.5 + 3 (5 at 100); offset 0-10 rising over 15 % of it, falling over 85 %; the
//   phase advances while no marker runs.
// - Badge (node 0x800EE798, sprites 0x800EEB18): at spirit 100, shown and drawn scaled by the bounce; the bar's
//   bounce is then 10; under 150 SPECIAL frames it blinks (period from the u8 table 0x800E665C by frames / 60).
// - Bar (node 0x800EF090, sprites 0x800EF400).
// - Frame (node 0x800EEC58, sprites 0x800EEFF0), when hidden.
// - Hits-left panel (node 0x800EDE90, sprites 0x800EE2A8), on a change of strike_combo_hits_left (kept as an s8
//   at 0x800EE348 + slot).
void hud_panels_draw() {
    // 0x800EFE80: u8, the HUD panel count
    for (s32 slot = 0; slot < (s32)mem_u8(A_HUD_PANEL_COUNT); slot++) {
        u32 rec = A_PANEL_SLOTS + 12 * slot;
        u32 node_off = 220 * slot;   // nodes are 220 bytes apart
        u32 sprite_off = 40 * slot;  // sprites are 40 bytes apart (44 in Revenge)

        // The spirit and its rise / fall marker.
        s16 spirit_before = mem_s16(rec + 4);
        u32 red, green, blue = 0;
        if (hud_spirit_value((s8)slot, rec + 4, rec + 6) != 0) {
            s16 spirit_now = mem_s16(rec + 4);
            if (spirit_before != spirit_now) {
                if (spirit_before < spirit_now)
                    mem_w8(rec, (u8)(mem_u8(rec) | panel_flags::SpiritRising));
                else
                    mem_w8(rec, (u8)(mem_u8(rec) | panel_flags::SpiritFalling));
                mem_w8(rec + 3, 6);
            }
        }

        // Bar colour.
        s32 spirit = mem_s16(rec + 4);
        if (spirit < 40) {
            red = 0;
            green = hud_main_bar_channel(spirit, 40.0);
            blue = hud_main_bar_channel(40 - spirit, 40.0);
        } else {
            red = hud_main_bar_channel(spirit - 40, 60.0);
            green = hud_main_bar_channel(100 - spirit, 60.0);
        }
        u8 flags = mem_u8(rec);
        if (flags & panel_flags::SpiritMarker) {
            u8 frames_left = mem_u8(rec + 3);
            f32 fade = (f32)((f64)(f32)frames_left / 6.0);
            if (flags & panel_flags::SpiritRising) {
                red = hud_main_blend(red, fade, 255.0f);
                green = hud_main_blend(green, fade, 223.0f);
                blue = hud_main_blend(blue, fade, 191.0f);
            } else {
                red = hud_main_blend(red, fade, 64.0f);
                green = hud_main_blend(green, fade, 64.0f);
                blue = hud_main_blend(blue, fade, 127.0f);
            }
            mem_w8(rec + 3, (u8)(frames_left - 1));
            if ((u8)(frames_left - 1) == 0)
                mem_w8(rec, (u8)(mem_u8(rec) & (u8)~panel_flags::SpiritMarker));  // the marker is over
        }

        // Bounce.
        spirit = mem_s16(rec + 4);
        u8 marking = mem_u8(rec) & panel_flags::SpiritMarker;
        s32 period = 5;
        if (spirit < 100)
            period = (s16)(s32)((f64)(100 - spirit) * 0.5 + 3.0);  // trunc.w.d
        u8 phase = mem_u8(rec + 2);
        f64 period_double = (f64)period;
        f64 rise = period_double * 0.15;  // f64 0x800E6958
        s32 bounce;
        if ((f64)phase <= rise)
            bounce = (s16)(s32)((f64)((s32)phase * 10) / rise);
        else
            bounce = (s16)(s32)((f64)((period - (s32)phase) * 10) / (period_double * 0.85));  // f64 0x800E6960
        if (marking == 0) {
            mem_w8(rec + 2, (u8)(phase + 1));
            if (period < (s32)(u8)(phase + 1))
                mem_w8(rec + 2, 0);
        }

        // Badge: the SPECIAL badge at spirit 100, else hidden. +0x14 of a node: its display word pointer.
        u32 badge = A_BADGE_NODES + node_off;
        if (mem_s16(rec + 4) == 100) {
            u32 display = mem_u32(badge + 20);
            mem_w32(display, mem_u32(display) & ~(u32)node_display::Hidden);
            // (unreachable in the original: the spirit is tested for 100 again, and its else branch draws the empty
            //  badge, sprites 0x800EEBB8, at x + 43, y, anchors 0.47 / 0, scale (1.1 - bounce x 0.02,
            //  bounce x 0.02 + 0.7), and sets the bounce to 0 - Revenge's spirit-0 badge.)
            f64 grow = (f64)bounce;
            // 0x800E6968: f32 0.47 (0x3EF0A3D7); 0x800E6970 0.03, 0x800E6978 1.2, 0x800E6980 0.015, 0x800E6988 0.6
            hud_text(badge, A_BADGE_SPECIAL_SPRITES + sprite_off, (s16)(mem_s16(rec + 8) + 42), (s16)(mem_s16(rec + 10) + 7), 0.47f,
                     0.5f, (f32)(grow * 0.03 + 1.2), (f32)(grow * 0.015 + 0.6), 255, 255, 255, 255);
            bounce = 10;
            if (mem_s16(rec + 6) < 150) {  // SPECIAL running out: blink
                if (mem_u8(rec + 1) == 0) {
                    display = mem_u32(badge + 20);
                    mem_w32(display, mem_u32(display) | node_display::Hidden);
                }
                u8 blink = mem_u8(rec + 1);
                s32 seconds_left = (s32)mem_s16(rec + 6) / 60;
                mem_w8(rec + 1, (u8)(blink + 1));
                // 0x800E665C: u8 blink period by SPECIAL seconds left (1, 3, 3, ...)
                if ((s32)mem_u8(0x800E665C + (u32)seconds_left) < (s32)(u8)(blink + 1))
                    mem_w8(rec + 1, 0);
            }
        } else {
            u32 display = mem_u32(badge + 20);
            mem_w32(display, mem_u32(display) | node_display::Hidden);
        }

        // Spirit bar.
        {
            f32 length = (f32)(s32)mem_s16(rec + 4) / 2.0f + (f32)bounce;
            hud_text(A_BAR_NODES + node_off, A_BAR_SPRITES + sprite_off, (s16)(mem_s16(rec + 8) + 43),
                     (s16)(mem_s16(rec + 10) + 3), 0.5f, 0.0f, length, 4.0f, (u8)red, (u8)green, (u8)blue, 255);
        }

        // The frame, when hidden: drawn, then shown with node 0x800EE380 and the bar.
        u32 frame = A_MARK_NODES + node_off;
        if (mem_u32(mem_u32(frame + 20)) & node_display::Hidden) {
            // 0x800E6644: s16 frame x by place (142, 142, 316, 316)
            hud_text(frame, A_MARK_SPRITES + sprite_off, mem_s16(0x800E6644 + 2 * (mem_u8(rec) & panel_flags::Place)),
                     (s16)(mem_s16(rec + 10) - 3), 0.0f, 0.0f, 0.75f, 0.5f, 255, 255, 255, 255);
            u32 display = mem_u32(frame + 20);
            mem_w32(display, mem_u32(display) & ~(u32)node_display::Hidden);
            display = mem_u32(A_FRAME_NODES + node_off + 20);  // ? a node shown with the frame (Revenge's marker?)
            mem_w32(display, mem_u32(display) & ~(u32)node_display::Hidden);
            display = mem_u32(A_BAR_NODES + node_off + 20);  // the bar
            mem_w32(display, mem_u32(display) & ~(u32)node_display::Hidden);
        }

        // The hits-left panel.
        if (strike_combo_hits_left((s16)slot) != (s32)mem_s8(A_HITS_LEFT_SHOWN + slot)) {
            u32 hits_node = A_HITS_LEFT_NODES + node_off;
            s32 hits = strike_combo_hits_left((s16)slot);
            mem_w8(A_HITS_LEFT_SHOWN + slot, (u8)hits);  // the count shown
            if (hits < 0) {
                u32 display = mem_u32(hits_node + 20);
                mem_w32(display, mem_u32(display) | node_display::Hidden);
            } else {
                u32 sprite = A_HITS_LEFT_SPRITES + sprite_off;
                node_set_xy(sprite, A_HITS_LEFT_PAIRS + 8 * (u32)hits);  // 0x800EE200: the digit images, 8 bytes each
                if (mem_u32(mem_u32(hits_node + 20)) & node_display::Hidden) {
                    // 0x800E6608: s16 x by place (142, 142, 308, 308)
                    hud_text(hits_node, sprite, mem_s16(0x800E6608 + 2 * (mem_u8(rec) & panel_flags::Place)), (s16)(mem_s16(rec + 10) + 6),
                             0.0f, 0.5f, 2.0f, 2.0f, 255, 255, 255, 255);
                    u32 display = mem_u32(hits_node + 20);
                    mem_w32(display, mem_u32(display) & ~(u32)node_display::Hidden);
                }
            }
        }
    }
}

// N64 0x80097040: hides every panel's nodes: for each of the u8 0x800EFE80 panels, sets the hidden bit (0x80) in
// the display word of its badge (0x800EE798), node 0x800EE380, bar (0x800EF090), frame (0x800EEC58) and
// hits-left panel (0x800EDE90), nodes 220 bytes apart. (It counts nothing, despite the name.)
// Revenge: hud_panels_hide (0x80095BF0) (a missed pairing). The hits-left count shown (0x800EE348) is not cleared.
void hud_panels_hide() {
    for (s32 i = 0; i < (s32)mem_u8(A_HUD_PANEL_COUNT); i++) {
        u32 node_off = 220 * i;
        // +0x14 of a node: its display word pointer
        u32 display = mem_u32(A_BADGE_NODES + node_off + 20);  // badge
        mem_w32(display, mem_u32(display) | node_display::Hidden);
        display = mem_u32(A_FRAME_NODES + node_off + 20);
        mem_w32(display, mem_u32(display) | node_display::Hidden);
        display = mem_u32(A_BAR_NODES + node_off + 20);  // bar
        mem_w32(display, mem_u32(display) | node_display::Hidden);
        display = mem_u32(A_MARK_NODES + node_off + 20);  // frame
        mem_w32(display, mem_u32(display) | node_display::Hidden);
        display = mem_u32(A_HITS_LEFT_NODES + node_off + 20);  // hits-left panel
        mem_w32(display, mem_u32(display) | node_display::Hidden);
    }
}

// N64 0x800970FC: draws the match clock (up to 60 minutes) as five glyphs, rebuilding those that changed, and runs
// the clock's timed-event list. Nothing while the result is shown (s16 0x800EFE84).
// Revenge: hud_clock_draw (0x80095CB0) (a missed pairing). No match_hud_hidden test; a re-shown clock calls
// hud_intro_banner_start (Revenge's hud_intro_banner_start) every time, not only at 0:00.
// - Timed events: list set u8 0x80061FE0, cursor s16 0x800E6668; per set, u32 pointers to the event bytes
//   (0x800E6588), the minute bytes (0x800E65B8) and the second bytes (0x800E65E8). When the event at the cursor is
//   >= 0 and its minute and second equal the clock: the event into s16 0x800EDA20 (-1 when the s16 sound table
//   0x800E655C has a negative entry for it), its step 0x800EDA22 cleared, and the cursor advanced.
// - Minutes over 60 show as 60:00.
// - When the first glyph node (0x800EBEB0) is hidden: forgets the five drawn glyphs (0x800EFE90, -1), shows the
//   five nodes and calls hud_intro_banner_start.
// - Glyphs: minute tens, minute units, ':' (10), second tens, second units; each that changed is rebuilt
//   (hud_image_build, images 0x800EC300, 8 bytes each) at x = u16 table 0x800E6508[i], y = 208.
void hud_clock_draw(s16 seconds, s16 minutes) {
    if (mem_s16(A_RESULT_SHOWN) != 0)  // the result is shown
        return;
    s32 minute = minutes;
    s32 second = seconds;
    u32 event_set = mem_u8(0x80061FE0);
    s16 cursor = mem_s16(0x800E6668);
    u32 event_at = mem_u32(0x800E6588 + 4 * event_set) + (u32)(s32)cursor;
    s8 event = mem_s8(event_at);
    if (event >= 0 && mem_s8(mem_u32(0x800E65B8 + 4 * event_set) + (u32)(s32)cursor) == minute &&
        mem_s8(mem_u32(0x800E65E8 + 4 * event_set) + (u32)(s32)cursor) == second) {
        mem_w16(A_CLOCK_EVENT, (u16)(s16)event);  // the timed pop-up showing
        mem_w16(A_CLOCK_EVENT_STEP, 0);                // its step
        s8 reloaded = mem_s8(event_at);        // reloaded by the original
        if (mem_s16(A_CLOCK_EVENT_SOUNDS + 2 * (s32)reloaded) < 0)  // its sound
            mem_w16(A_CLOCK_EVENT, 0xFFFF);
        mem_w16(0x800E6668, (u16)(s16)(cursor + 1));
    }
    if (minute >= 61) {
        minute = 60;
        second = 0;
    }
    // 0x800EBEB0: the five glyph nodes, 220 bytes apart (+0x14: the display word pointer); 0x800EFE90: s8[5], the
    // glyphs drawn
    if (mem_u32(mem_u32(A_HUD_CLOCK_NODES + 20)) & node_display::Hidden) {
        for (u32 i = 0; i < 5; i++) {  // unrolled in the original
            mem_w8(0x800EFE90 + i, 0xFF);
            u32 display = mem_u32(A_HUD_CLOCK_NODES + 220 * i + 20);
            mem_w32(display, mem_u32(display) & ~(u32)node_display::Hidden);
        }
        hud_intro_banner_start();
    }
    s8 glyph[5];
    glyph[0] = (s8)WT_DIV(WT_REM(minute, 100), 10);
    glyph[1] = (s8)WT_REM(minute, 10);
    glyph[2] = 10;  // ':'
    glyph[3] = (s8)WT_DIV(WT_REM(second, 100), 10);
    glyph[4] = (s8)WT_REM(second, 10);
    for (u32 i = 0; i < 5; i++) {
        if (mem_s8(0x800EFE90 + i) != glyph[i]) {
            mem_w8(0x800EFE90 + i, (u8)glyph[i]);
            hud_image_build(A_HUD_CLOCK_NODES + 220 * i, A_DIGIT_GLYPHS + (u32)((s32)mem_s8(0x800EFE90 + i) * 8),
                            (f32)(s32)mem_u16(0x800E6508 + 2 * i), 208.0f);
        }
    }
}

// N64 0x80098354: does nothing; opponent_switch_nearest calls it with the wrestler's slot and its new opponent
// (+0x343) after switching targets. Neither argument is read.
// Revenge: nullsub_3 (0x80096E2C) (a missed pairing). Two arguments here (one there).
void opponent_switch_hook(s8 slot, s8 target) {
    (void)slot;
    (void)target;
}

// N64 0x800984C4: one frame of the HUD message banner (started by hud_message_show).
// Revenge: the banner half of hud_count_message_tick (0x80096FE8). What differs:
// - The step is not tested for -1 and the nodes are not shown here (a hidden node stops it); no match_hud_hidden
//   test.
// - Scale 1.5 x 1.5 (2.0 x 1.5); sprites 40 bytes apart (44).
// - Steps 15-23 tint the shadow opaque instead of fading it (see below).
// Draws the message node 0x800ECFD0 (sprites 0x800ED190) and its shadow 0x800ED0B0 (sprites 0x800ED1E0), 40-byte
// sprites by the kind s16 0x800ED230, y 130, anchors (0.5, -0.2), scale 1.5 x 1.5, by the step s16 0x800ED232.
// - Nothing while the message node is hidden; otherwise the step counts up.
// - Steps 0-11: slide the node in alone.
// - Steps 12-14: fade the shadow in (white, alpha 60 step - 625).
// - Steps 15-23: tint the shadow (705 - 30 step, 555 - 20 step, 255) opaque.
// - Steps 24-41: the shadow (0, 87, 255) opaque.
// - Steps 42-62: the shadow fades out by step 50 (alpha 1515 - 30 step, 0 from 51) and is drawn before the node,
//   which fades at 759 - 12 step.
// - From 63: both are hidden.
void hud_message_banner_tick() {
    u32 display = mem_u32(A_HUD_MSG_NODE_DISP);  // node 0x800ECFD0 +0x14: its display word pointer
    u32 display_flags = mem_u32(display);
    if (display_flags & node_display::Hidden)  // no message up
        return;
    s16 step = mem_s16(A_HUD_MSG_STEP);
    // 0x800E69CC .. 0x800E69F0: f32 -0.2 (0xBE4CCCCD), one copy per call
    if (step < 12) {
        hud_text(A_HUD_MSG_NODE, A_HUD_MSG_SPRITES + 40 * (s32)mem_s16(A_HUD_MSG_KIND), (s16)(540 - 25 * step), 130, 0.5f, -0.2f,
                 1.5f, 1.5f, 255, 255, 255, 255);
    } else if (step < 15) {
        hud_text(A_HUD_MSG_NODE, A_HUD_MSG_SPRITES + 40 * (s32)mem_s16(A_HUD_MSG_KIND), 240, 130, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255,
                 255, 255);
        s32 step_now = mem_s16(A_HUD_MSG_STEP);
        hud_text(A_HUD_MSG_SHADOW_NODE, A_HUD_MSG_SHADOW_SPRITES + 40 * (s32)mem_s16(A_HUD_MSG_KIND), 240, 130, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255,
                 255, (u8)(step_now * 60 - 625));
    } else if (step < 24) {
        hud_text(A_HUD_MSG_NODE, A_HUD_MSG_SPRITES + 40 * (s32)mem_s16(A_HUD_MSG_KIND), 240, 130, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255,
                 255, 255);
        s32 step_now = mem_s16(A_HUD_MSG_STEP);
        hud_text(A_HUD_MSG_SHADOW_NODE, A_HUD_MSG_SHADOW_SPRITES + 40 * (s32)mem_s16(A_HUD_MSG_KIND), 240, 130, 0.5f, -0.2f, 1.5f, 1.5f,
                 (u8)(705 - step_now * 30), (u8)(555 - step_now * 20), 255, 255);
    } else if (step < 42) {
        hud_text(A_HUD_MSG_NODE, A_HUD_MSG_SPRITES + 40 * (s32)mem_s16(A_HUD_MSG_KIND), 240, 130, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255,
                 255, 255);
        hud_text(A_HUD_MSG_SHADOW_NODE, A_HUD_MSG_SHADOW_SPRITES + 40 * (s32)mem_s16(A_HUD_MSG_KIND), 240, 130, 0.5f, -0.2f, 1.5f, 1.5f, 0, 87, 255,
                 255);
    } else if (step < 63) {
        if (step < 51)
            hud_text(A_HUD_MSG_SHADOW_NODE, A_HUD_MSG_SHADOW_SPRITES + 40 * (s32)mem_s16(A_HUD_MSG_KIND), 240, 130, 0.5f, -0.2f, 1.5f, 1.5f, 0, 87,
                     255, (u8)(1515 - step * 30));
        else
            hud_text(A_HUD_MSG_SHADOW_NODE, A_HUD_MSG_SHADOW_SPRITES + 40 * (s32)mem_s16(A_HUD_MSG_KIND), 240, 130, 0.5f, -0.2f, 1.5f, 1.5f, 0, 87,
                     255, 0);
        s32 step_now = mem_s16(A_HUD_MSG_STEP);
        hud_text(A_HUD_MSG_NODE, A_HUD_MSG_SPRITES + 40 * (s32)mem_s16(A_HUD_MSG_KIND), 240, 130, 0.5f, -0.2f, 1.5f, 1.5f, 255, 255,
                 255, (u8)(759 - step_now * 12));
    } else {
        mem_w32(display, display_flags | node_display::Hidden);  // over: both hidden
        u32 shadow_display = mem_u32(A_HUD_MSG_SHADOW_NODE_DISP);  // shadow 0x800ED0B0 +0x14
        mem_w32(shadow_display, mem_u32(shadow_display) | node_display::Hidden);
    }
    mem_w16(A_HUD_MSG_STEP, (u16)(mem_s16(A_HUD_MSG_STEP) + 1));
}

// N64 0x80098ACC: does nothing with its cue number (bell 3 / 5 / 7 / 11, rope break 8, near fall 2, pin count
// 1, count-out 6, hold 4 ...).
// Revenge: hud_count_show_n (0x8009786C) (a missed pairing, by the same cue numbers as Revenge's count display
// kinds). Empty here: World Tour has no count display caption.
void hud_count_show_n(s32 cue) {
    (void)cue;
}

// N64 0x80098AD4: the rope break: hud_count_show_n(8), HUD message 0 and sound 70.
// Revenge: hud_submission_message (0x8009791C) (a missed pairing). The count display (kind 8) is the empty
// hud_count_show_n here; the sound is 70 (78 in Revenge).
void hud_submission_message() {
    hud_count_show_n(8);
    hud_message_show(hud_msg::RopeBreak);
    host_sfx(70);  // sfx_play
}

// N64 0x80098B04: the near fall: hud_count_show_n(2), HUD message 1 and sound 76.
// Revenge: hud_near_fall_message (0x800979CC) (a missed pairing). The count display (kind 2) is the empty
// hud_count_show_n here, and sound 76 is added (Revenge plays none).
void hud_near_fall_message() {
    hud_count_show_n(2);
    hud_message_show(hud_msg::NearFall);
    host_sfx(76);  // sfx_play
}

// N64 0x80098B34: hud_count_show_n(1). No callers found.
// Revenge: hud_count_show_1 (0x80097A74) (a missed pairing): the pin count's count display, empty here.
void hud_count_show_1() {
    hud_count_show_n(1);
}

// N64 0x80098B54: hud_count_show_n(6). No callers found.
// Revenge: hud_count_show_6 (0x80097B14) (a missed pairing): the count-out's count display, empty here.
void hud_count_show_6() {
    hud_count_show_n(6);
}

// N64 0x80098E40: writes a translucent black filled rectangle into the display list at *dl and advances it:
// G_SETPRIMCOLOR (0, 0, 0, 128), G_SETOTHERMODE_L render mode 0x00504240, G_SETCOMBINE primitive colour,
// G_FILLRECT from (x0, y0) to (x1, y1) (each coordinate masked to 10 bits, x 4), G_RDPPIPESYNC.
void hud_quad_dl(u32 *dl, s16 x0, s16 y0, s16 x1, s16 y1) {
    u32 cur = *dl;
    mem_w32(cur + 0, 0xFA000000);  // G_SETPRIMCOLOR
    mem_w32(cur + 4, 128);         // r 0, g 0, b 0, a 128
    cur += 8;
    mem_w32(cur + 4, 0x00504240);  // render mode
    mem_w32(cur + 0, 0xB900031D);  // G_SETOTHERMODE_L (F3D)
    cur += 8;
    mem_w32(cur + 0, 0xFCFFFFFF);  // G_SETCOMBINE: primitive colour
    mem_w32(cur + 4, 0xFFFDF6FB);
    cur += 8;
    // G_FILLRECT: lower-right in the first word, upper-left in the second (10.2 fixed point)
    u32 word0 = 0xF6000000 | ((u32)(x1 & 0x3FF) << 14) | ((u32)(y1 & 0x3FF) << 2);
    u32 word1 = ((u32)(x0 & 0x3FF) << 14) | ((u32)(y0 & 0x3FF) << 2);
    mem_w32(cur + 4, word1);
    mem_w32(cur + 0, word0);
    cur += 8;
    mem_w32(cur + 0, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(cur + 4, 0);
    *dl = cur + 8;
}

// N64 0x80098F04: allocates a HUD sprite node like hud_sprite_alloc, but leaves its per-frame list empty.
// - Like hud_sprite_alloc: kind bytes 1 / 2 / 4, 64-byte vertex buffer +12, 64-byte fixed quad list +20,
//   512-byte per-frame list +16.
// - The fixed list differs only in its first TLUT mode, G_TT_IA16 instead of G_TT_RGBA16: G_TT_IA16 (0xC000),
//   G_VTX 4 vertices from +12, G_TRI2 (0,1,2) (2,1,3), G_RDPPIPESYNC, G_TT_RGBA16, G_ENDDL.
// - Instead of building the per-frame list with hud_rect_dl, it sets the s16 width and height at +8 / +10 to 1
//   and leaves the per-frame list as a lone G_ENDDL.
void hud_sprite_alloc_b(u32 sprite) {
    sprite_init(sprite);
    mem_w8(sprite + 0, 1);
    mem_w8(sprite + 2, 4);
    mem_w8(sprite + 1, 2);
    mem_w32(sprite + 12, heap_alloc(64));   // vertices (4 x 16 bytes)
    mem_w32(sprite + 20, heap_alloc(64));   // fixed quad list
    mem_w32(sprite + 16, heap_alloc(512));  // per-frame list
    u32 cmd = mem_u32(sprite + 20);
    mem_w32(cmd + 4, 0xC000);      // G_SETOTHERMODE_H G_MDSFT_TEXTLUT: G_TT_IA16
    mem_w32(cmd + 0, 0xBA000E02);
    u32 vtx_cmd = cmd + 8;
    mem_w32(vtx_cmd, 0x0400103F);  // G_VTX 4 vertices to slot 0
    cmd = vtx_cmd + 8;
    mem_w32(vtx_cmd + 4, virt_to_phys(mem_u32(sprite + 12)));
    mem_w32(cmd + 0, 0xB1000204);  // G_TRI2 (0,1,2) (2,1,3)
    mem_w32(cmd + 4, 0x00040206);
    mem_w32(cmd + 8, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(cmd + 12, 0);
    mem_w32(cmd + 20, 0x8000);     // G_SETOTHERMODE_H G_TT_RGBA16
    mem_w32(cmd + 16, 0xBA000E02);
    mem_w32(cmd + 24, 0xB8000000);  // G_ENDDL
    mem_w32(cmd + 28, 0);
    u32 frame_list = mem_u32(sprite + 16);
    mem_w16(sprite + 8, 1);   // width
    mem_w16(sprite + 10, 1);  // height
    mem_w32(frame_list + 4, 0);
    mem_w32(frame_list + 0, 0xB8000000);  // G_ENDDL: the per-frame list is empty
}

// N64 0x80099018: binds a texture to a HUD quad node: copies the two words at `texture_pair` (texture and
// palette buffers, as tex_pal_load fills them) to the node's +24 / +28, calls texture_load_bind(quad, 0, 0),
// clears +24 / +28 again, then writes the start of its per-frame list (+16): G_SETOTHERMODE_L render mode
// 0x00504240 and G_SETCOMBINE 0xFC121824 / 0xFF33FFFF.
void hud_quad_bind_texture(u32 quad, u32 texture_pair) {
    mem_w32(quad + 24, mem_u32(texture_pair + 0));
    mem_w32(quad + 28, mem_u32(texture_pair + 4));
    texture_load_bind(quad, 0, 0);
    u32 cmd = mem_u32(quad + 16);
    mem_w32(quad + 24, 0);
    mem_w32(quad + 28, 0);
    mem_w32(cmd + 0, 0xB900031D);  // G_SETOTHERMODE_L (F3D)
    mem_w32(cmd + 4, 0x00504240);  // render mode
    mem_w32(cmd + 8, 0xFC121824);  // G_SETCOMBINE
    mem_w32(cmd + 12, 0xFF33FFFF);
}

// N64 0x80099094: writes a HUD sprite's four vertices (vtx_set_xy) for `sprite` (s16 width / height at +8 / +10,
// its vertices at +12) placed at (x, y) by the anchors and scales, coloured r, g, b, a. The same computation as
// hud_text (0x80092AE4) without its node argument.
// - left / top: (f32)x - scaled width x anchor_x, (f32)y - scaled height x anchor_y, in f32;
// - right / bottom: (f64)x + scaled width x (1.0 - anchor_x), the same for y, in f64;
// - texture coordinates 32 and 32 x (size - 1) - 1;
// - vertices: (left, top), (left, bottom), (right, top), (right, bottom).
void hud_sprite_place(u32 sprite, s16 x, s16 y, f32 anchor_x, f32 anchor_y, f32 scale_x, f32 scale_y, u8 r, u8 g, u8 b,
                 u8 a) {
    s16 width = mem_s16(sprite + 8);
    f32 scaled_width = (f32)width * scale_x;
    s16 height = mem_s16(sprite + 10);
    s16 left = (s16)(s32)((f32)x - scaled_width * anchor_x);                       // sp+74
    s16 right = (s16)(s32)((f64)x + (f64)scaled_width * (1.0 - (f64)anchor_x));    // sp+72
    s16 s_far = (s16)((width - 1) << 5);                                             // sp+66
    s16 t_far = (s16)((height - 1) << 5);                                            // sp+64
    f32 scaled_height = (f32)height * scale_y;
    s16 top = (s16)(s32)((f32)y - scaled_height * anchor_y);                        // sp+70
    s16 bottom = (s16)(s32)((f64)y + (f64)scaled_height * (1.0 - (f64)anchor_y));  // sp+68
    u32 verts = mem_u32(sprite + 12);
    vtx_set_xy(verts, left, top, 32, 32, r, g, b, a);
    verts += 16;
    s32 t_last = (s16)(t_far - 1);  // sp+60
    vtx_set_xy(verts, left, bottom, 32, t_last, r, g, b, a);
    verts += 16;
    s32 s_last = (s16)(s_far - 1);  // sp+56
    vtx_set_xy(verts, right, top, s_last, 32, r, g, b, a);
    verts += 16;
    vtx_set_xy(verts, right, bottom, s_last, t_last, r, g, b, a);
}

// N64 0x800992F0: builds the name plates of the 4 slots.
// - No page shown (s16 0x800F0130 = -1).
// - Each slot's page at 0x800F00A0 + 36 x slot holds three 12-byte text records (+0 s16 -1 hidden, +2 s16 1,
//   +4 / +6 x / y from the s16 tables 0x800E6698 / 0x800E66A0, +8 text).
// - A filled slot (g_roster_slots > 0) gets its name text in the third record (roster_name_text(roster, costume
//   0x80061838[slot]) loaded with text_create kind 264) and no text in the first two.
// - An empty slot gets no text in any.
void hud_names_init() {
    mem_w16(A_BANNER_NAME, (u16)banner_name::None);  // the page shown: none
    for (s32 slot = 0; slot < 4; slot++) {
        u32 page = A_BANNER_PAGES + 36 * slot;
        for (s32 i = 0; i < 3; i++) {
            u32 rec = page + 12 * i;
            s16 x = mem_s16(0x800E6698 + 2 * i);  // s16[3] line x
            s16 y = mem_s16(0x800E66A0 + 2 * i);  // s16[3] line y
            mem_w16(rec + 0, (u16)text_palette::Hidden);
            mem_w16(rec + 2, 1);
            mem_w16(rec + 4, (u16)x);
            mem_w16(rec + 6, (u16)y);
        }
        s32 roster = mem_s32(A_ROSTER_SLOTS + 4 * slot);
        if (roster > 0) {
            mem_w32(page + 8, 0);
            mem_w32(page + 20, 0);
            // u32[4] at 0x80061838: the costume per slot
            u32 name = roster_name_text(roster, mem_u32(A_SLOT_BANK_IN + 4 * slot));
            mem_w32(page + 32, text_create(name, 264));
        } else {
            for (s32 i = 0; i < 3; i++)
                mem_w32(page + 12 * i + 8, 0);
        }
    }
}

// N64 0x8009943C: releases the text of every name plate record (4 pages of 3 records at 0x800F00A0, text at
// +8) that has one. The pointers are not cleared.
void hud_names_free() {
    for (u32 page = A_BANNER_PAGES; page != A_BANNER_NAME; page += 36) {
        for (s32 i = 0; i < 3; i++) {
            u32 text = mem_u32(page + 12 * i + 8);
            if (text != 0)
                text_release(text);
        }
    }
}

// N64 0x800996CC: shows name plate page `page` (s16 0x800F0130): when it changes, the old page's three records
// are hidden (+0 = -1) if one was shown, the new page is stored and its age (s16 0x800F0132) restarts at 0.
void hud_names_show(s16 page) {
    s16 shown = mem_s16(A_BANNER_NAME);
    if (page == shown)
        return;
    if (shown >= 0) {
        u32 rec = A_BANNER_PAGES + 36 * shown;
        for (s32 i = 0; i < 3; i++)
            mem_w16(rec + 12 * i, (u16)text_palette::Hidden);
    }
    mem_w16(A_BANNER_NAME, (u16)page);
    mem_w16(A_BANNER_AGE, 0);  // the page's age
}

// N64 0x80099734: sets up the results screen's text records and sprites.
// - Record 0x800F0138: hidden, +2 1, at (240, 140), no text, 64-byte string buffer 0x800F0144 (emptied).
// - Record 0x800F0148: hidden, +2 1, at (240, 45), no text, 64-byte string buffer 0x800F0154 (emptied).
// - Six records 0x800F0158 + 12 i: hidden, +2 1, at the s16 tables 0x800E6670 / 0x800E667C, no text, each with
//   a 64-byte string buffer in 0x800F01A0[i] (emptied).
// - s16 0x800F01BA = -1, s16 0x800F01B8 = 1.
// - Four quad sprites 0x800EFFB0 + 40 i (hud_sprite_alloc_b); four texture pairs 0x800EFF90 + 8 i loaded from
//   the texture files in s16 0x800E6690[i] with palette file 1003; two more sprites 0x800F0050 and 0x800F0078.
void results_text_init() {
    mem_w16(A_TEXT_B_REC + 2, 1);
    mem_w16(A_TEXT_B_REC + 4, 240);
    mem_w16(A_TEXT_B_REC + 6, 140);
    mem_w16(A_TEXT_B_REC + 0, (u16)text_palette::Hidden);
    mem_w32(A_TEXT_B_REC + 8, 0);        // no text
    u32 buffer = heap_alloc(64);
    mem_w32(A_TEXT_B_BUF, buffer);
    mem_w8(buffer, 0);
    mem_w16(0x800F0148 + 2, 1);
    mem_w16(0x800F0148 + 4, 240);
    mem_w16(0x800F0148 + 6, 45);
    mem_w16(0x800F0148 + 0, (u16)text_palette::Hidden);
    mem_w32(0x800F0148 + 8, 0);
    buffer = heap_alloc(64);
    mem_w32(A_TEXT_C_BUF, buffer);
    mem_w8(buffer, 0);
    for (s32 i = 0; i < 6; i++) {
        u32 rec = A_RESULT_LINES + 12 * i;
        s16 x = mem_s16(0x800E6670 + 2 * i);  // s16[6] x
        s16 y = mem_s16(0x800E667C + 2 * i);  // s16[6] y
        mem_w16(rec + 2, 1);
        mem_w16(rec + 0, (u16)text_palette::Hidden);
        mem_w32(rec + 8, 0);
        mem_w16(rec + 4, (u16)x);
        mem_w16(rec + 6, (u16)y);
        buffer = heap_alloc(64);
        mem_w32(A_RESULT_LINE_BUFS + 4 * i, buffer);
        mem_w8(buffer, 0);
    }
    mem_w16(A_TEXT_B_SHOW, (u16)-1);
    mem_w16(0x800F01B8, 1);
    for (u32 sprite = A_RESULT_SLOT_QUADS; sprite < A_RESULT_HEADER_QUAD_L; sprite += 40)
        hud_sprite_alloc_b(sprite);
    for (s32 i = 0; i < 4; i++)
        tex_pal_load(A_RESULT_QUAD_TEXTURES + 8 * i, mem_s16(0x800E6690 + 2 * i), 1003);
    hud_sprite_alloc_b(A_RESULT_HEADER_QUAD_L);
    hud_sprite_alloc_b(A_RESULT_HEADER_QUAD_R);
}

// N64 0x800998EC: frees what results_text_init set up: each text record's text (when it has one) and string
// buffer (0x800F0138 / 0x800F0144, 0x800F0148 / 0x800F0154, six records 0x800F0158 with buffers 0x800F01A0),
// the four quad sprites 0x800EFFB0 (sprite_free), the four texture pairs 0x800EFF90 (ptr_pair_free) and the
// sprites 0x800F0050 and 0x800F0078. No pointer is cleared.
void hud_buffers_free() {
    u32 text = mem_u32(A_TEXT_B_TEXT);
    if (text != 0)
        text_release(text);
    heap_free(mem_u32(A_TEXT_B_BUF));
    text = mem_u32(0x800F0150);
    if (text != 0)
        text_release(text);
    heap_free(mem_u32(A_TEXT_C_BUF));
    for (s32 i = 0; i < 6; i++) {
        text = mem_u32(A_RESULT_LINES + 12 * i + 8);
        if (text != 0)
            text_release(text);
        heap_free(mem_u32(A_RESULT_LINE_BUFS + 4 * i));
    }
    for (u32 sprite = A_RESULT_SLOT_QUADS; sprite < A_RESULT_HEADER_QUAD_L; sprite += 40)
        sprite_free(sprite);
    for (u32 pair = A_RESULT_QUAD_TEXTURES; pair != A_RESULT_SLOT_QUADS; pair += 8)
        ptr_pair_free(pair);
    sprite_free(A_RESULT_HEADER_QUAD_L);
    sprite_free(A_RESULT_HEADER_QUAD_R);
}

// N64 0x80099A04: draws the results text record 0x800F0138 (hud_text_dl) into the display list at *dl while
// the s16 at 0x800F01BA is >= 0.
void results_text_draw(u32 *dl) {
    if (mem_s16(A_TEXT_B_SHOW) < 0)
        return;
    u32 cur = *dl;
    hud_text_dl(&cur, A_TEXT_B_REC);
    *dl = cur;
}

// N64 0x80099A50: writes the name of the wrestler in `slot` at `cursor` in a results text buffer and returns the
// new end of the text. The name is looked up from the slot's roster word (g_roster_slots) and the u32 beside it at
// 0x80061838, and copied by str_copy_marked (which drops the <...> / {...} markup).
u32 results_name_text(u32 cursor, s16 slot) {
    // The slot is not checked (both tables are in RDRAM).
    u32 name = roster_name_text_b(mem_u32(A_ROSTER_SLOTS + 4 * (s32)slot),
                             mem_u32(A_SLOT_BANK_IN + 4 * (s32)slot));  // ? u32[4] after g_roster_slots
    return str_copy_marked(cursor, name);
}

// N64 0x80099AA4: lays out the results screen: resets the two header quads (0x800F0050 / 0x800F0078) and places them
// either side of the centre (x 240) by the wider of the two header texts, then places the quad of each of the four
// result lines whose record (12 bytes at 0x800F0158) is in use, left or right of centre by its text's width.
// - Header half-width: the larger s16 +0x10 (width) of the text records at 0x800F0190 / 0x800F019C, halved, + 5.
// - Header quads at x 240 - half and 240 + half, y the s16 0x800F019A, scale 1 x 1.5.
// - Per line i (record 0x800F0158 + 12 i, first s16 0 = shown): its x (+4) left of 240 becomes 240 - (half + 14)
//   with +2 = 2, otherwise 240 + (half + 14) with +2 = 0; its quad (0x800EFFB0 + 40 i) is placed at x -/+ (text
//   width + 12), y = text height / 2 + line y (+6) + 2, scale 1 x 0.7.
void results_screen_layout() {
    hud_quad_bind_texture(A_RESULT_HEADER_QUAD_L, 0x800EFFA0);
    hud_quad_bind_texture(A_RESULT_HEADER_QUAD_R, 0x800EFFA8);
    s16 half = mem_s16(mem_u32(0x800F0190) + 16);  // left header text's width
    s16 right_width = mem_s16(mem_u32(0x800F019C) + 16);
    if (half < right_width)
        half = right_width;
    half = (s16)(half / 2 + 5);
    hud_sprite_place(A_RESULT_HEADER_QUAD_L, (s16)(240 - half), mem_s16(0x800F019A), 0.5f, 0.5f, 1.0f, 1.5f, 255, 255, 255, 255);
    hud_sprite_place(A_RESULT_HEADER_QUAD_R, (s16)(half + 240), mem_s16(0x800F019A), 0.5f, 0.5f, 1.0f, 1.5f, 255, 255, 255, 255);
    half = (s16)(half + 14);
    for (s32 i = 0; i < 4; i++) {
        u32 line = A_RESULT_LINES + 12 * (u32)i;
        if (mem_s16(line) != text_palette::Normal)
            continue;
        u32 quad = A_RESULT_SLOT_QUADS + 40 * (u32)i;
        if (mem_s16(line + 4) < 240) {
            mem_w16(line + 4, (u16)(240 - half));
            mem_w16(line + 2, 2);
        } else {
            mem_w16(line + 4, (u16)(half + 240));
            mem_w16(line + 2, 0);
        }
        u32 text = mem_u32(line + 8);
        s16 line_y = mem_s16(line + 6);
        s16 x = mem_s16(line + 4);
        s16 offset = (s16)(mem_s16(text + 16) + 12);  // text width + 12
        s16 y = (s16)(mem_s16(text + 14) / 2 + line_y + 2);  // text height / 2 (signed, toward zero)
        if (x < 240)
            x = (s16)(x - offset);
        else
            x = (s16)(x + offset);
        hud_sprite_place(quad, x, y, 0.5f, 0.5f, 1.0f, 0.7f /* f32 0x800E6A90 */, 255, 255, 255, 255);
    }
}

// N64 0x8009A3D0: writes the pause menu's backdrop into the display list at *dl, then steps the backdrop.
// - The backdrop: a translucent primitive colour and three filled rectangles whose size follows the open step,
//   s8 0x800E672C, through the s8 table 0x800E6724.
// - `opening` 1: opens it a step (capped at 6, returns 1 once fully open).
// - Otherwise: closes a step (floored at 0, returns 1 once shut).
// - Returns 0 while moving.
s32 pause_menu_backdrop(u32 *dl, s16 opening) {
    u32 cur = *dl;
    s8 step = mem_s8(0x800E672C);  // backdrop open step
    u32 size_at = 0x800E6724 + (s32)step;  // s8 table of rectangle sizes by step (index not checked)
    mem_w32(cur + 4, 0x00008080);  // G_SETPRIMCOLOR 0, 0, 0x80, 0x80
    mem_w32(cur + 0, 0xFA000000);
    mem_w32(cur + 8, 0xB900031D);  // G_SETOTHERMODE_L (F3D) render mode
    mem_w32(cur + 12, 0x00504240);
    mem_w32(cur + 16, 0xFCFFFFFF);  // G_SETCOMBINE
    mem_w32(cur + 20, 0xFFFDF6FB);
    // G_FILLRECT: the band, height by the table value.
    mem_w32(cur + 24, 0xF6550000u | ((u32)(mem_s8(size_at) + 120) & 0x3FF) << 2);
    mem_w32(cur + 28, 0x00230000u | ((u32)(120 - mem_s8(size_at)) & 0x3FF) << 2);
    // G_FILLRECT: x 240 -/+ 3 x the table value.
    mem_w32(cur + 32, 0xF6000000u | ((u32)(mem_s8(size_at) * 3 + 240) & 0x3FF) << 14 | 0x320);
    mem_w32(cur + 36, ((u32)(240 - mem_s8(size_at) * 3) & 0x3FF) << 14 | 0x2D8);
    // G_FILLRECT: x 240 -/+ 2 x the table value.
    mem_w32(cur + 40, 0xF6000000u | ((u32)(mem_s8(size_at) * 2 + 240) & 0x3FF) << 14 | 0xE8);
    mem_w32(cur + 44, ((u32)(240 - mem_s8(size_at) * 2) & 0x3FF) << 14 | 0xA0);
    mem_w32(cur + 48, 0xE7000000);  // G_RDPPIPESYNC
    mem_w32(cur + 52, 0);
    *dl = cur + 56;
    if (opening == 1) {
        step = (s8)(step + 1);
        mem_w8(0x800E672C, (u8)step);
        if (step < 7)
            return 0;
        mem_w8(0x800E672C, 6);
        return 1;
    }
    step = (s8)(step - 1);
    mem_w8(0x800E672C, (u8)step);
    if (step >= 0)
        return 0;
    mem_w8(0x800E672C, 0);
    return 1;
}

// N64 0x8009A590: sets which pause-menu texts are shown and, for `mode` 1, writes them into the display list at *dl.
// Always returns 1.
// - Hides all 13 item texts (12-byte records at 0x800F02B0, first s16 = -1) and the 2 at 0x800F0350.
// - Confirm box closed (s16 0x800F039A == 0): the row -> text list (s16 0x800F03A8) is 0, 1, 2 and 4 (byte
//   0x80061FEE clear) or 5; each of rows 0-4 with a text shows it with palette 0 (row open, s8 0x800F03A0[row] >= 0)
//   or 5 (closed) - row 4's text (s16 0x800F03B0) is not set here; the cursor row's text (s16 0x800F039C) gets
//   palette 1, and the text 0x800F0350 + 12 x (s16 0x800F03B8[cursor]) is shown.
// - Confirm box open: text 8 (cursor row 1) or 9 is shown; texts 11 / 12 get palettes 1 / 0 (confirm 1) or 0 / 1;
//   the text 0x800F0350 + 12 x (s16 0x800F03B8[0]) is shown.
// - mode 1: hud_text_dl for the 13 item texts, the 2 at 0x800F0350 and the 4 at 0x800F0368.
s32 pause_menu_sprites(u32 *dl, s16 mode) {
    for (u32 item = A_PAUSE_TEXTS; item < A_PAUSE_TEXTS_END; item += 12)
        mem_w16(item, (u16)text_palette::Hidden);
    for (u32 item = A_PAUSE_BUTTON_HELP; item < A_PAUSE_PLAYER_TEXTS; item += 12)
        mem_w16(item, (u16)text_palette::Hidden);
    s16 confirm = mem_s16(A_PAUSE_CONFIRM);  // confirm box
    if (confirm == pause_confirm::Menu) {
        mem_w16(A_PAUSE_ROW_TEXT, 0);  // row -> item text
        mem_w16(0x800F03AA, 1);
        mem_w16(0x800F03AC, 2);
        if (mem_u8(A_OPT_HUD_OFF) == 0)  // ? an option byte (toggled by pause row 3)
            mem_w16(0x800F03AE, 4);
        else
            mem_w16(0x800F03AE, 5);
        for (s32 row = 0; row < 5; row++) {  // five rows (unrolled in the asm); row 4's text 0x800F03B0 is not written here
            s16 text = mem_s16(A_PAUSE_ROW_TEXT + 2 * (u32)row);
            if (text < 0)
                continue;
            if (mem_s8(A_PAUSE_ROW_OFF + (u32)row) >= 0)  // row open
                mem_w16(A_PAUSE_TEXTS + 12 * (s32)text, text_palette::Normal);
            else
                mem_w16(A_PAUSE_TEXTS + 12 * (s32)text, text_palette::Greyed);
        }
        s16 cursor = mem_s16(A_PAUSE_CURSOR);  // cursor row
        mem_w16(A_PAUSE_TEXTS + 12 * (s32)mem_s16(A_PAUSE_ROW_TEXT + 2 * (s32)cursor), text_palette::Highlight);
        mem_w16(A_PAUSE_BUTTON_HELP + 12 * (s32)mem_s16(A_PAUSE_ROW_HINT + 2 * (s32)cursor), text_palette::Normal);
    } else {
        if (mem_s16(A_PAUSE_CURSOR) == pause_row::Restart)
            mem_w16(0x800F0310, text_palette::Normal);  // item text 8
        else
            mem_w16(0x800F031C, text_palette::Normal);  // item text 9
        if (confirm != pause_confirm::Accept) {
            mem_w16(0x800F0334, text_palette::Normal);     // item text 11
            mem_w16(0x800F0340, text_palette::Highlight);  // item text 12
        } else {
            mem_w16(0x800F0334, text_palette::Highlight);
            mem_w16(0x800F0340, text_palette::Normal);
        }
        mem_w16(A_PAUSE_BUTTON_HELP + 12 * (s32)mem_s16(A_PAUSE_ROW_HINT), text_palette::Normal);
    }
    if (mode == 1) {
        for (u32 item = A_PAUSE_TEXTS; item < A_PAUSE_TEXTS_END; item += 12)
            hud_text_dl(dl, item);
        for (u32 item = A_PAUSE_BUTTON_HELP; item < A_PAUSE_PLAYER_TEXTS; item += 12)
            hud_text_dl(dl, item);
        for (u32 item = A_PAUSE_PLAYER_TEXTS; item != A_PAUSE_WORD_398; item += 12)
            hud_text_dl(dl, item);
    }
    return 1;
}

// N64 0x8009BAB0: the camera focus point of `slot`: the world position at +0x54 of its joint 1 record
// (g_model_joints, 0x7C each, 23 per slot), with x negated, written as three f32 to `out`.
void camera_slot_point_get(u32 out, s32 slot) {
    u32 joint = A_MODEL_JOINTS + 2852 * (u32)slot + 124;  // joint 1 (slot not checked)
    mem_wf32(out + 0, -mem_f32(joint + 84));
    mem_wf32(out + 4, mem_f32(joint + 88));
    mem_wf32(out + 8, mem_f32(joint + 92));
}

// shadow_node_place's and camera_smooth's abs.s (sign bit cleared). Static helper with no N64 address of its own
// (the same as wt_camera_frame.cpp's abs_s, which is static there).
static f32 fabs_s(f32 value) {
    u32 bits;
    std::memcpy(&bits, &value, 4);
    bits &= 0x7FFFFFFFu;
    std::memcpy(&value, &bits, 4);
    return value;
}

// N64 0x8009BB00: places the shadow-pass byte of `slot`'s render nodes 1-19 (`nodes`, 0xDC each) from its joints 1-19
// (world position at +0x54, x negated) by shadow_node_place, then copies node 5's, 8's and 15's to the extra nodes
// 20, 21 and 22.
void shadow_nodes_update(u32 nodes, s32 slot) {
    u32 joints = A_MODEL_JOINTS + 2852 * (u32)slot;  // slot not checked
    for (u32 i = 1; i < 20; i++) {
        u32 joint = joints + 124 * i;
        shadow_node_place(nodes + 220 * i, -mem_f32(joint + 84), mem_f32(joint + 88), mem_f32(joint + 92));
    }
    mem_w8(nodes + 4424, mem_u8(nodes + 1124));  // node 20 +0x18 = node 5 +0x18
    mem_w8(nodes + 4644, mem_u8(nodes + 1784));  // node 21 = node 8
    mem_w8(nodes + 4864, mem_u8(nodes + 3324));  // node 22 = node 15
}

// N64 0x8009BBC8: sets the byte +0x18 of render node `node` from the joint position (x, y, z) it is drawn at.
// - 4 inside the 224 square, or at y >= 90 inside the 230 square.
// - Otherwise a value from the u32 table 0x80058810 by the diagonal quadrant of (x, z) (bit 1: x + z < 0,
//   bit 0: x - z < 0).
// - At y >= 90 inside the 280 square (point_in_ring_area) that table value only picks 1 (zero) or 5 (nonzero).
void shadow_node_place(u32 node, f32 x, f32 y, f32 z) {
    f32 abs_x = fabs_s(x);
    if (abs_x < 224.0f && fabs_s(z) < 224.0f) {
        mem_w8(node + 24, 4);
        return;
    }
    if (90.0 <= (f64)y && abs_x < 230.0f && fabs_s(z) < 230.0f) {  // 90.0: f64 0x800E6C30
        mem_w8(node + 24, 4);
        return;
    }
    if (90.0 <= (f64)y && point_in_ring_area(x, z) != 0) {
        s32 quadrant = ((f64)(x + z) < 0.0 ? 1 : 0) << 1 | ((f64)(x - z) < 0.0 ? 1 : 0);
        if (ring_side_draw_mode(quadrant) == 0)
            mem_w8(node + 24, 1);
        else
            mem_w8(node + 24, 5);
        return;
    }
    s32 quadrant = ((f64)(x + z) < 0.0 ? 1 : 0) << 1 | ((f64)(x - z) < 0.0 ? 1 : 0);
    mem_w8(node + 24, (u8)ring_side_draw_mode(quadrant));
}

// N64 0x8009BEBC: eases the f32 at `cur` a tenth of the way toward the f32 at `goal`; when the step would be under 0.1
// it snaps to the goal.
void camera_smooth(u32 goal, u32 cur) {
    f32 cur_value = mem_f32(cur);
    f32 goal_value = mem_f32(goal);
    f32 step = (cur_value - goal_value) / 10.0f;
    if (0.1 <= (f64)fabs_s(step))  // f64 0x800E6C38
        mem_wf32(cur, cur_value - step);
    else
        mem_wf32(cur, goal_value);
}

// N64 0x8009BF0C: wraps an angle into [0, 2 pi]: subtracts 2 pi (f64 0x800E6C40) while it is above, adds it while
// the angle is below 0, each step in f64 and rounded back to f32.
f32 angle_wrap_f(f32 angle) {
    const f64 period = 6.283185307179586;  // 0x800E6C40
    while (period < (f64)angle)
        angle = (f32)((f64)angle - period);
    while (angle < 0.0f)
        angle = (f32)((f64)angle + period);
    return angle;
}

// N64 0x8009BF80: the match camera with three or more wrestlers: frames every present slot's focus point
// (0x800F03E8, 20 bytes each).
// - The x / z bounds and the mean y of the present slots' focus points.
// - Centre x = (max x + min x) / 2, centre z = -(max z + min z) / 2; the span is the larger of |dz| and 1.3 |dx|,
//   / 100. A span of 9 or more frames the whole ring: centre (0, 0), y 150, span 14.
// - The pull (0x800F0550) eases a tenth toward the span. Eye goal: centre x, 40 pull + 300, centre z + 400 +
//   100 pull; taken (with the look-at x and z) only when it is 80 or more from the current eye in x / z. Look-at
//   y goal: mean y - 10 pull, taken when 40 or more from the current one.
// - The six values (0x800F0554..) ease toward their goals (0x800F056C..) and go to camera_set.
void camera_target() {
    // ? The original keeps the bounds in registers loaded from never-written stack slots (sp+48..60); they are
    // set by the first present slot, so they are only read uninitialised when no slot is present. 0 here.
    f32 max_z = 0.0f;  // f20
    f32 max_x = 0.0f;  // f18
    f32 min_z = 0.0f;  // f16
    f32 min_x = 0.0f;  // f14
    f32 sum_y = 0.0f;
    s32 first = 1;
    s16 n = 0;
    for (s32 i = 0; i < 4; i++) {
        if (mem_s32(A_ROSTER_SLOTS + 4 * (u32)i) < 0)
            continue;
        n++;
        u32 point = A_SLOT_POINTS + 20 * (u32)i;  // the slot's focus point (camera_slot_point_get)
        f32 x = mem_f32(point + 0);
        f32 z = mem_f32(point + 8);
        if (first == 1) {
            first = 0;
            min_x = x;
            min_z = z;
            max_x = x;
            max_z = z;
        } else {
            if (x < min_x)
                min_x = x;
            if (z < min_z)
                min_z = z;
            if (max_x < x)
                max_x = x;
            if (max_z < z)
                max_z = z;
        }
        sum_y += mem_f32(point + 4);
    }
    f32 center_x = (max_x + min_x) / 2.0f;      // sp+80
    f32 center_z = -(max_z + min_z) / 2.0f;     // sp+72
    f32 mean_y = sum_y / (f32)(s32)n;           // ? no slot present: 0 / 0
    f32 width = (f32)((f64)fabs_s(max_x - min_x) * 1.3);  // f64 0x800E6C48
    f32 depth = fabs_s(max_z - min_z);
    f32 span;
    if (depth < width)
        span = width;
    else
        span = depth;
    span = span / 100.0f;
    if (9.0 <= (f64)span) {
        center_z = 0.0f;
        mean_y = 150.0f;
        center_x = 0.0f;
        span = 14.0f;
    }
    f32 pull = mem_f32(A_CAM_PULL);  // camera pull level
    mem_wf32(A_CAM_PULL, pull - (pull - span) / 10.0f);
    pull = mem_f32(A_CAM_PULL);
    f32 eye_y = 40.0f * pull + 300.0f;  // sp+88
    f32 eye_z = (400.0f + center_z) + 100.0f * pull;
    f32 dx = mem_f32(A_CAM_CUR) - center_x;  // current eye x
    f32 dz = mem_f32((A_CAM_CUR + 0x8)) - eye_z;     // current eye z
    if (80.0f <= sqrtf_n64(dx * dx + dz * dz)) {  // sqrt.s inline
        mem_wf32(A_CAM_GOAL, center_x);  // eye goal
        mem_wf32((A_CAM_GOAL + 0x4), eye_y);
        mem_wf32((A_CAM_GOAL + 0x8), eye_z);
        mem_wf32((A_CAM_GOAL + 0xC), center_x);  // look-at goal x, z
        mem_wf32((A_CAM_GOAL + 0x14), center_z);
    }
    f32 look_y = mean_y - 10.0f * pull;
    if (40.0f <= fabs_s(mem_f32((A_CAM_CUR + 0x10)) - look_y))
        mem_wf32((A_CAM_GOAL + 0x10), look_y);
    camera_smooth(A_CAM_GOAL, A_CAM_CUR);
    camera_smooth((A_CAM_GOAL + 0x4), (A_CAM_CUR + 0x4));
    camera_smooth((A_CAM_GOAL + 0x8), (A_CAM_CUR + 0x8));
    camera_smooth((A_CAM_GOAL + 0xC), (A_CAM_CUR + 0xC));
    camera_smooth((A_CAM_GOAL + 0x10), (A_CAM_CUR + 0x10));
    camera_smooth((A_CAM_GOAL + 0x14), (A_CAM_CUR + 0x14));
    camera_set(mem_f32(A_CAM_CUR), mem_f32((A_CAM_CUR + 0x4)), mem_f32((A_CAM_CUR + 0x8)), mem_f32((A_CAM_CUR + 0xC)),
               mem_f32((A_CAM_CUR + 0x10)), mem_f32((A_CAM_CUR + 0x14)));
}

// N64 0x8009D474: the manual (free) camera, run by camera_update while s16 0x800E6794 is 0: player 1's stick
// (dead zone -5..5 on each axis) pans the orbit centre along the view while C-left is held, otherwise it turns the
// orbit (x) and raises / lowers the eye (y, not below 120). The d-pad steps two u8 values (0x800E6784 up / down,
// 0x800E6780 right / left, each held in 0..255). The eye orbits the centre at the radius 0x800E67C8; the result
// goes to camera_set.
// - Dead zone on stick x / y (pad 0's s8 +0xA / +0xB).
// - C-left held: centre x -= (x cos + y sin) / 10, centre z -= (y cos - x sin) / 10 (sin / cos of the yaw).
// - Otherwise: yaw -= x / 2000; eye height += y / 10, back to 120 when below 120 (compared in f64).
// - D-pad up / down, right / left: the two u8 steps.
// - Eye offset = (sin yaw, cos yaw) x radius, stored to 0x800E67A4 / 0x800E67AC; camera_set(eye = centre +
//   offset at the eye height, look-at = centre + look offset at the look height).
void camera_manual() {
    constexpr u32 STEP_LR = A_MATCH_LIGHT_SCALE;   // u8: ? stepped by d-pad right (+1) / left (-1); not read here
    constexpr u32 STEP_UD = A_MATCH_LIGHT_AMBIENT;   // u8: ? stepped by d-pad up (+1) / down (-1); not read here
    constexpr u32 EYE_OFF_X = 0x800E67A4; // f32: eye x offset from the centre (sin yaw x radius)
    constexpr u32 EYE_Y = 0x800E67A8;     // f32: eye height (300 at start)
    constexpr u32 EYE_OFF_Z = 0x800E67AC; // f32: eye z offset from the centre (cos yaw x radius)
    constexpr u32 LOOK_OFF_X = 0x800E67B0;// f32: look-at x offset from the centre
    constexpr u32 LOOK_Y = 0x800E67B4;    // f32: look-at height (180 at start)
    constexpr u32 LOOK_OFF_Z = 0x800E67B8;// f32: look-at z offset from the centre
    constexpr u32 CENTRE_X = 0x800E67BC;  // f32: orbit centre x
    constexpr u32 CENTRE_Z = 0x800E67C4;  // f32: orbit centre z
    constexpr u32 RADIUS = 0x800E67C8;    // f32: orbit radius (380 at start)
    constexpr u32 YAW = 0x800E67CC;       // f32: orbit angle (radians)

    s8 stick_x = mem_s8(A_PADS + 0xA);  // pad 0's stick x
    if (stick_x >= -5 && stick_x < 6)
        stick_x = 0;
    s8 stick_y = mem_s8(A_PADS + 0xB);  // pad 0's stick y
    if (stick_y >= -5 && stick_y < 6)
        stick_y = 0;
    u16 held = mem_u16(A_PADS + 4);  // pad 0's held buttons

    if (held & btn::CLeft) {
        // Pan the centre in the view's frame.
        f32 sine = sinf_n64(mem_f32(YAW));  // sp+44
        f32 cosine = cosf_n64(mem_f32(YAW));
        f32 x = (f32)(s32)stick_x;  // sp+36
        f32 y = (f32)(s32)stick_y;  // sp+32
        mem_wf32(CENTRE_X, mem_f32(CENTRE_X) - (x * cosine + y * sine) / 10.0f);
        sine = sinf_n64(mem_f32(YAW));
        cosine = cosf_n64(mem_f32(YAW));
        mem_wf32(CENTRE_Z, mem_f32(CENTRE_Z) - (y * cosine - x * sine) / 10.0f);
        held = mem_u16(A_PADS + 4);  // re-read (the same value)
    } else {
        // Orbit and raise / lower the eye.
        mem_wf32(YAW, mem_f32(YAW) - (f32)(s32)stick_x / 2000.0f);
        mem_wf32(EYE_Y, mem_f32(EYE_Y) + (f32)(s32)stick_y / 10.0f);
        if ((f64)mem_f32(EYE_Y) < 120.0)  // f64 120.0 built inline (the asm note's "3.46875" is its high half)
            mem_wf32(EYE_Y, 120.0f);
    }

    if (held & btn::DUp) {
        if (mem_u8(STEP_UD) < 255)
            mem_w8(STEP_UD, (u8)(mem_u8(STEP_UD) + 1));
    }
    if (held & btn::DDown) {
        if (mem_u8(STEP_UD) > 0)
            mem_w8(STEP_UD, (u8)(mem_u8(STEP_UD) - 1));
    }
    if (held & btn::DRight) {
        if (mem_u8(STEP_LR) < 255)
            mem_w8(STEP_LR, (u8)(mem_u8(STEP_LR) + 1));
    }
    if (held & btn::DLeft) {
        if (mem_u8(STEP_LR) > 0)
            mem_w8(STEP_LR, (u8)(mem_u8(STEP_LR) - 1));
    }

    mem_wf32(EYE_OFF_X, sinf_n64(mem_f32(YAW)) * mem_f32(RADIUS));
    f32 eye_off_z = cosf_n64(mem_f32(YAW)) * mem_f32(RADIUS);
    mem_wf32(EYE_OFF_Z, eye_off_z);
    camera_set(mem_f32(CENTRE_X) + mem_f32(EYE_OFF_X),   // eye x
               mem_f32(EYE_Y),                           // eye y
               mem_f32(CENTRE_Z) + eye_off_z,            // eye z
               mem_f32(CENTRE_X) + mem_f32(LOOK_OFF_X),  // look-at x
               mem_f32(LOOK_Y),                          // look-at y
               mem_f32(CENTRE_Z) + mem_f32(LOOK_OFF_Z)); // look-at z
}

// N64 0x8009D750: the close-up camera on one wrestler: `request` bits 8-10 are the slot + 1, bits 0-5 the shot
// (20-35), 0x40 forces a new shot, 0x80 snaps instead of easing. The eye orbits the slot's camera point
// (0x800F03E8 + 20 * slot; z negated) at a distance and height from two s16 tables indexed by the shot.
// - yaw = angle_wrap_f(atan2f(cur eye x - cur look x, cur eye z - cur look z)): the current camera's angle.
// - New shot (preset differs from the last one, 0x800E67D0, or bit 0x40): remember it; the shot (0x800E67D4) is the
//   preset, 26 becomes a random 20-25, and 20 / 23 become 26 one time in five. The orbit angle (0x800F0594) is
//   the current yaw for shots 31 / 32, otherwise a random quarter turn (0 / 90 / 180 / 270 degrees) minus the
//   model's yaw (degrees, joint 0's f32 +0x78 of the slot's g_model_joints block), in radians.
// - Shots 31 / 32: look 20 higher, the angle turns 1.5 degrees a frame; 34: look 40 higher, angle 30 degrees
//   minus the model's yaw; 33 / 35: minus the model's yaw. (Not stored back until below.)
// - No snap: store the angle, and the yaw moves half the way to it (the difference taken the short way round).
//   Snap: the yaw is the angle.
// - Goal eye = look point + (sin, cos) x distance at the table height; goal look-at = the point (+ lift); the
//   current camera eases toward the goal (camera_smooth) or, with snap, takes it; camera_set.
void camera_preset(s16 request) {
    constexpr u32 POINTS = A_SLOT_POINTS;        // f32 x, y, z: each slot's camera point, 20 bytes a slot
    constexpr u32 CUR = A_CAM_CUR;           // f32[6]: current eye x, y, z, look-at x, y, z
    constexpr u32 GOAL = A_CAM_GOAL;          // f32[6]: goal eye x, y, z, look-at x, y, z
    constexpr u32 ANGLE = 0x800F0594;         // f32: the close-up's orbit angle (radians)
    constexpr u32 LAST_PRESET = 0x800E67D0;   // s32: the last requested shot (request & 0x3F)
    constexpr u32 SHOT = 0x800E67D4;          // s32: the shot in use
    constexpr u32 DISTANCES = 0x800E6718;     // s16 per shot: eye distance from the point
    constexpr u32 HEIGHTS = A_PAUSE_SAVED_VOLUME;       // s16 per shot: eye height

    s16 slot = (s16)((request >> 8) - 1);  // sp+32 (stored as a word)
    u32 point = POINTS + (u32)(20 * (s32)slot);
    f32 look_x = mem_f32(point);        // sp+68
    f32 look_y = mem_f32(point + 4);    // sp+64
    f32 look_z = -mem_f32(point + 8);   // sp+60
    f32 yaw = angle_wrap_f(atan2f_n64(mem_f32(CUR) - mem_f32(CUR + 12), mem_f32(CUR + 8) - mem_f32(CUR + 20)));  // sp+88
    // The model's yaw in degrees: joint 0's f32 +0x78 of the slot's model block (2852 bytes a slot).
    u32 model_yaw = A_MODEL_JOINTS + (u32)(2852 * (s32)slot) + 0x78;

    s8 preset = (s8)(request & cam_request::Preset);
    if (preset != mem_s32(LAST_PRESET) || (request & cam_request::Cut) != 0) {
        mem_w32(LAST_PRESET, (u32)(s32)preset);
        mem_w32(SHOT, (u32)(s32)preset);
        if (preset == 26)
            mem_w32(SHOT, (u32)((s32)rng_main() % 6 + 20));  // a random shot 20-25
        if (mem_s32(SHOT) == 20 || mem_s32(SHOT) == 23) {
            if ((s32)rng_main() % 5 == 0)
                mem_w32(SHOT, 26);
        }
        f32 angle = yaw;
        if (mem_s32(SHOT) != 31 && mem_s32(SHOT) != 32) {
            s32 quarter = (s32)rng_main() % 4;  // C remainder (negative for a negative value)
            angle = angle_wrap_f(
                (f32)((f64)((f32)(90 * quarter) - mem_f32(model_yaw)) * 0.017453292519943295));  // 0x800E6CE0
        }
        mem_wf32(ANGLE, angle);
    }

    s32 shot = mem_s32(SHOT);
    f32 distance = (f32)(s32)mem_s16(DISTANCES + 2 * (u32)shot);  // sp+84
    f32 height = (f32)(s32)mem_s16(HEIGHTS + 2 * (u32)shot);      // sp+76
    f32 angle = mem_f32(ANGLE);
    switch (shot) {
    case 31:
    case 32:
        look_y = look_y + 20.0f;
        angle = angle_wrap_f((f32)((f64)angle + 0.026179938779914945));  // 0x800E6D00: 1.5 degrees
        break;
    case 34:
        look_y = look_y + 40.0f;
        angle = angle_wrap_f((f32)(((f64)(-mem_f32(model_yaw)) + 30.0) * 0.017453292519943295));  // 0x800E6D08
        break;
    case 33:
        angle = angle_wrap_f((f32)((f64)(-mem_f32(model_yaw)) * 0.017453292519943295));  // 0x800E6D10
        break;
    case 35:
        angle = angle_wrap_f((f32)((f64)(-mem_f32(model_yaw)) * 0.017453292519943295));  // 0x800E6D18
        break;
    default:
        break;
    }

    u32 snap = (u32)(s32)request & cam_request::Snap;  // sp+32 (reuses the slot's slot)
    if (snap == 0) {
        f32 turn = angle - yaw;
        mem_wf32(ANGLE, angle);
        if (3.141592653589793 < (f64)turn)            // 0x800E6D20
            turn = (f32)((f64)turn - 6.283185307179586);  // 0x800E6D28
        else if ((f64)turn < -3.141592653589793)      // 0x800E6D30
            turn = (f32)((f64)turn + 6.283185307179586);  // 0x800E6D38
        yaw = (f32)((f64)yaw + (f64)turn * 0.5);  // 0.5 built inline (the asm note's "1.75" is its high half)
    } else {
        yaw = angle;
        mem_wf32(ANGLE, angle);
    }

    f32 eye_x = sinf_n64(yaw) * distance + look_x;  // sp+80
    f32 eye_z = cosf_n64(yaw) * distance + look_z;
    mem_wf32(GOAL, eye_x);
    mem_wf32(GOAL + 8, eye_z);
    mem_wf32(GOAL + 20, look_z);
    mem_wf32(GOAL + 4, height);
    mem_wf32(GOAL + 12, look_x);
    mem_wf32(GOAL + 16, look_y);
    if (snap == 0) {
        camera_smooth(GOAL, CUR);
        camera_smooth(GOAL + 4, CUR + 4);
        camera_smooth(GOAL + 8, CUR + 8);
        camera_smooth(GOAL + 12, CUR + 12);
        camera_smooth(GOAL + 16, CUR + 16);
        camera_smooth(GOAL + 20, CUR + 20);
    } else {
        mem_wf32(CUR, mem_f32(GOAL));
        mem_wf32(CUR + 4, mem_f32(GOAL + 4));
        mem_wf32(CUR + 8, mem_f32(GOAL + 8));
        mem_wf32(CUR + 12, mem_f32(GOAL + 12));
        mem_wf32(CUR + 16, mem_f32(GOAL + 16));
        mem_wf32(CUR + 20, mem_f32(GOAL + 20));
    }
    camera_set(mem_f32(CUR), mem_f32(CUR + 4), mem_f32(CUR + 8), mem_f32(CUR + 12), mem_f32(CUR + 16),
               mem_f32(CUR + 20));
}

// N64 0x8009F780: radians to a 12-bit angle (4096 a turn): radians / pi x 2048 in f64, truncated toward zero
// (the asm sets the FPU to round-to-zero for the cvt.w.d). pi is the f64 at 0x800E7E58; 2048.0 is built inline.
// (Revenge's float_to_angle (0x800D35F4) is the same conversion with one multiply by 4096 / 2pi: a missed pairing,
// but the rounding differs.)
s32 float_to_angle(f32 radians) {
    return (s32)((f64)radians / 3.141592653589793 * 2048.0);
}

// N64 0x8009F7E8: a 12-bit angle to one of 8 directions: (angle + 6400) / 512 (C division, truncating), & 7, as
// s16. 6400 = 4096 + 2048 + 256: the direction opposite the angle.
// (Revenge's angle_dir8_back (0x800D3614), which adds 2048 and calls angle_dir8 (+ 4352): a missed pairing.)
s16 angle_dir8_back(s32 angle) {
    angle = angle + 6400;
    angle = angle / 512;
    angle = angle & 7;
    return (s16)angle;
}

// N64 0x8009F828: the eight-way direction (0-7) from `from` to `to`: vec_xz_dist_angle's angle plus 4352 (0x1100),
// / 512 (truncating), & 7, as s16 (the angle is written back into the record first).
// (Revenge's dir8_to (0x800D3650): a missed pairing; the result is s16 here, s32 there.)
s16 dir8_to(Vec3 *from, Vec3 *to) {
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;
    } toward;  // sp+24: vec_xz_dist_angle's out record
    vec_xz_dist_angle(from, to, &toward);
    toward.angle = toward.angle + 4352;
    return (s16)((toward.angle / 512) & 7);
}

// N64 0x8009FA2C: the length (vec2_len) and 12-bit angle (vec_xz_angle) of the vector (x, z), into *distance and
// *angle.
// (Revenge's vec_to_polar (0x800D3744), which inlines both: a missed pairing.)
void vec_to_polar(f32 x, f32 z, f32 *distance, s32 *angle) {
    *distance = vec2_len(x, z);
    *angle = vec_xz_angle(x, z);
}

// N64 0x8009FC64: the distance in the x / y plane (not x / z, despite the name) from `from` to `to`, returned;
// when `out` is not null it gets the record {dx, dy, distance, angle (s32, 4096 a turn)}. All of from / to is
// read before `out` is written.
// (Revenge's vec_xy_dist_angle (0x800D39C4), which inlines sqrt and atan2: a missed pairing.)
f32 vec_xy_dist_angle(Vec3 *from, Vec3 *to, void *out) {
    struct {
        f32 dx;
        f32 dy;
        f32 distance;
        s32 angle;
    } record;  // sp+24
    record.dx = to->x - from->x;
    record.dy = to->y - from->y;
    vec_to_polar(record.dx, record.dy, &record.distance, &record.angle);
    if (out != nullptr)
        std::memcpy(out, &record, 16);  // copied word by word
    return record.distance;
}

// N64 0x8009FD34: the distance in the y / z plane from `from` to `to`, returned; when `out` is not null it gets the
// record {distance, dy, dz, angle (of (dy, dz), 4096 a turn)}. All of from / to is read before `out` is written,
// so `out` may be `to`.
// (Revenge's vec_yz_dist_angle (0x800D3A74): a missed pairing.)
f32 vec_yz_dist_angle(Vec3 *from, Vec3 *to, void *out) {
    struct {
        f32 distance;
        f32 dy;
        f32 dz;
        s32 angle;
    } record;  // sp+24
    record.dz = to->z - from->z;
    record.dy = to->y - from->y;
    vec_to_polar(record.dy, record.dz, &record.distance, &record.angle);
    if (out != nullptr)
        std::memcpy(out, &record, 16);  // copied word by word
    return record.distance;
}

// N64 0x8009FE78: whether `to` is within `radius` of `from` in the x / y plane (vec_xy_dist_angle <= radius);
// `out` gets vec_xy_dist_angle's record when not null. The x / y twin of xz_within (0x8009FE04).
s32 point_in_reach_xy(Vec3 *from, Vec3 *to, f32 radius, void *out) {
    if (vec_xy_dist_angle(from, to, out) <= radius)
        return 1;
    return 0;
}

// N64 0x800A1998: for each of the four wrestlers, copies joints 1-19 of its model block (A_MODEL_JOINTS, 2852 bytes
// a slot, 124 a joint; two points per joint) into the record. Each point is written x, z, y.
// - The first point (+0x54) goes to +0x4C + 16 * joint (joint 1 lands on point_120, 2-19 on joints[]).
// - The second (+0x6C) goes to +0x1BC + 16 * joint (joints_b[joint - 1]).
// (Revenge's wrestler_joints_update (0x800D49A0), with Revenge's record offsets: a missed pairing.)
void wrestler_joints_update() {
    for (s16 i = 0; i < 4; i++) {
        for (s16 j = 1; j < 20; j++) {
            u32 joint = A_MODEL_JOINTS + (u32)(2852 * (s32)i) + (u32)(124 * (s32)j);
            Wrestler *w = &g_wrestlers[i];
            wf<f32>(w, 0x4C + 16 * j) = mem_f32(joint + 0x54);   // x
            wf<f32>(w, 0x54 + 16 * j) = mem_f32(joint + 0x5C);   // z
            wf<f32>(w, 0x50 + 16 * j) = mem_f32(joint + 0x58);   // y
            wf<f32>(w, 0x1BC + 16 * j) = mem_f32(joint + 0x6C);  // x
            wf<f32>(w, 0x1C4 + 16 * j) = mem_f32(joint + 0x74);  // z
            wf<f32>(w, 0x1C0 + 16 * j) = mem_f32(joint + 0x70);  // y
        }
    }
}

// N64 0x800A2830: classifies d-pad bits against the two u16 direction tables of w's ring zone (+0x32):
// - 0 when `buttons` has none of either table's bits;
// - 1 when it has a bit of the first table (0x800E6FD4);
// - else 2 (a bit of the second table, 0x800E6FDC, only).
s32 dpad_vs_zone(Wrestler *w, u16 buttons) {
    s16 zone = w->ring_zone;  // lh +0x32
    // 0x800E6FD4 / 0x800E6FDC: u16 tables indexed by the ring zone (not range-checked by the original)
    if (((mem_u16(0x800E6FDC + 2u * (u32)(s32)zone) | mem_u16(0x800E6FD4 + 2u * (u32)(s32)zone)) & buttons) == 0)
        return 0;
    if ((mem_u16(0x800E6FD4 + 2u * (u32)(s32)zone) & buttons) != 0)
        return 1;
    return 2;
}

// N64 0x800A3E8C: one tick of the time down (recover_tick). When it runs out: with `hold` set the time down
// (+0x16 escape) is zeroed and 0 returned; without it, 1 is returned. 0 while it has not run out.
// (Revenge's recover_tick_ground ends the same way, after an extra chance roll.)
s32 recover_tick_zero(Wrestler *w, u16 pressed, s8 hold) {
    if (recover_tick(w, pressed) != 0) {
        if (hold != 0) {
            w->escape = 0;  // sh +0x16
            return 0;
        }
        return 1;
    }
    return 0;
}

// N64 0x800A4170: pushes w out of every other wrestler that overlaps it, and returns the slot of the first one
// that does (-1 if none). The others come from wrestler_dist_list around w's point_120 (only wrestlers with one
// of w's own flags_lo bits 0x1C, if w has any), nearest first.
// - mask 0 means 0xF00 (both axes); mask & 0x300 keeps the x push, mask & 0xC00 the z push.
// - A lying wrestler (flags_lo 0x10000) overlaps when the distance is at most lying_body_dist (its body
//   ellipse along its facing) + 50, by that much; any other when the distance is at most 66, by 66 - distance.
//   An overlap of exactly -1 (the "none" marker) counts as no overlap.
// - mode 2: pushed straight away from the other wrestler (the list angle + 0x800) by a quarter of the overlap;
//   mode 1: straight back from w's own facing by half the overlap; other modes: not moved.
s8 wrestler_push_apart(Wrestler *w, u16 mask, s8 exclude, s16 mode) {
    struct Entry {  // wrestler_dist_list's 12-byte entry
        s8 slot;
        u8 pad[3];
        f32 distance;
        s32 angle;
    };
    Entry list[4];  // sp+48
    Vec3 step;      // sp+96
    f32 overlap;    // sp+116
    f32 divisor = 0.0f;  // sp+120 (only read in modes 1 and 2, which set it)
    s8 first_slot;  // sp+127
    step.y = 0.0f;  // ? sp+100 is never written by the original (vec_from_angle sets x and z only;
                    // wrestler_translate reads only x and z)
    if (mask == 0)
        mask = btn::DPad;  // both axes
    // need_flags: w's flags (hi, lo) & (0, 0x1C), passed as a 64-bit value
    wrestler_dist_list(w, &w->point_120, list, (u64)(w->flags_lo & flags_lo::AnyPlace));
    first_slot = -1;
    for (s16 i = 0; i < 4; i++) {
        if (list[i].slot == -1)
            continue;
        if (list[i].slot == exclude)
            continue;
        overlap = -1.0f;
        // the slot comes from wrestler_dist_list, always 0..3 here
        Wrestler *other = &g_wrestlers[list[i].slot];
        // lying (flags_lo 0x10000; the original also tests flags_hi & 0: never)
        if ((other->flags_lo & flags_lo::Down) != 0) {
            f32 body_dist = lying_body_dist(&other->pos, &w->point_120, other->facing);  // sp+112
            if ((f64)list[i].distance <= (f64)body_dist + 50.0)
                overlap = (f32)(((f64)body_dist + 50.0) - (f64)list[i].distance);
        } else {
            // 0x800E7F90 / 0x800E7F98: f64 66.0
            if ((f64)list[i].distance <= 66.0)
                overlap = (f32)(66.0 - (f64)list[i].distance);
        }
        if ((f64)overlap == -1.0)
            continue;
        if (mode == 2) {
            s32 angle = angle_add(list[i].angle, 2048);
            vec_from_angle(angle, overlap, &step);
            divisor = 4.0f;
        }
        if (mode == 1) {
            s32 angle = angle_add(w->facing, 2048);
            vec_from_angle(angle, overlap, &step);
            divisor = 2.0f;
        }
        if (mode == 2 || mode == 1) {
            if ((mask & (btn::DLeft | btn::DRight)) != 0)  // d-pad left / right: the x axis
                step.x = step.x / divisor;
            else
                step.x = 0.0f;
            if ((mask & (btn::DUp | btn::DDown)) != 0)  // d-pad up / down: the z axis
                step.z = step.z / divisor;
            else
                step.z = 0.0f;
            wrestler_translate(w, &step);
        }
        if (first_slot == -1)
            first_slot = list[i].slot;
    }
    return first_slot;
}

// N64 0x800A47CC: keep_in_bounds for w against one other wrestler with a mask: (w, other, no second other,
// scale, no animation player, no three points, no point, mask, joints, apply 1). Returns keep_in_bounds's result.
u32 keep_in_bounds_pair_mask(Wrestler *w, Wrestler *other, f32 scale, u16 mask, u32 joints) {
    return keep_in_bounds(w, other, nullptr, scale, nullptr, 0, 0, mask, joints, 1);
}

// N64 0x800A52D8: which ring corner (0..3) a point is near, -1 if none.
// - The point is `point` (or w's point_120 when null).
// - The corners are the x/z pairs at 0x800E6FF0 (8 bytes apart).
// - The radius depends on `kind`: 0: 43.840622, 1: 56.568542, 2: 73.539108, 3: 70.710678 (f32 at
//   0x800E7FA0..0x800E7FAC).
s16 nearest_corner(Wrestler *w, Vec3 *point, s16 kind) {
    // ? the radius (sp+72) is not set when kind is not 0..3: the original then reads an uninitialised stack
    // slot. The decomp starts at 0.
    f32 radius = 0.0f;
    switch (kind) {
    case 0:
        radius = mem_f32(0x800E7FA0);  // 43.84062194824219
        break;
    case 1:
        radius = mem_f32(0x800E7FA4);  // 56.56854248046875
        break;
    case 2:
        radius = mem_f32(0x800E7FA8);  // 73.53910827636719
        break;
    case 3:
        radius = mem_f32(0x800E7FAC);  // 70.71067810058594
        break;
    }
    // sp+56: the original copies 16 bytes (x, y, z and the word after them); only x and z are used.
    Vec3 target;
    if (point == nullptr)
        target = w->point_120;  // +0x5C..+0x68 (the fourth word, +0x68, is not used)
    else
        target = *point;
    for (s16 i = 0; i < 4; i++) {
        Vec3 corner;  // sp+40
        corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)(s32)i);  // corner i x
        corner.y = 0.0f;  // ? sp+44 is never written by the original; xz_within reads only x and z
        corner.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)(s32)i);  // corner i z
        if (xz_within(&corner, &target, radius, nullptr))
            return i;
    }
    return -1;
}

// N64 0x800A61E0: C-right switches the opponent w focuses on (+0x343) to the nearest other wrestler that is not
// the current one (nor, in a two-team match, w's partner slot ^ 1), with opponent_switch_hook. Returns 1 when
// it switched, else 0. `held` is not read.
s32 opponent_switch_nearest(Wrestler *w, u16 held, u16 pressed) {
    (void)held;
    struct Entry {  // wrestler_dist_list's 12-byte entry
        s8 slot;
        u8 pad[3];
        f32 distance;
        s32 angle;
    };
    Entry list[4];  // sp+36
    if ((pressed & btn::CRight) == 0)
        return 0;
    wrestler_dist_list(w, &w->point_120, list, 0);
    if ((mem_u16(A_MATCH_TYPE) & match_type::Tag) != 0) {  // two teams: drop the partner (slot ^ 1)
        for (s16 i = 0; i < 4; i++) {
            if (list[i].slot != -1 && list[i].slot == (w->slot ^ 1))
                list[i].slot = -1;
        }
    }
    for (s16 i = 0; i < 4; i++) {
        if (list[i].slot != -1 && list[i].slot == w->opponent)  // lb +0x343
            list[i].slot = -1;
    }
    for (s16 i = 0; i < 4; i++) {
        if (list[i].slot != -1) {
            w->opponent = list[i].slot;  // sb +0x343
            opponent_switch_hook(w->slot, w->opponent);
            return 1;
        }
    }
    return 0;
}

// N64 0x800A6F54: when w's move statistics category (+0x374) is tracked (not 58), counts one more in word 1 of
// that category in g_move_stats[w's slot], unless that word is -1 (not tracked).
void move_use_count(Wrestler *w) {
    if (w->stat_category == 58)  // none
        return;
    u32 counter = A_MOVE_STATS + 464u * (u32)(s32)w->slot + 8u * (u32)(s32)w->stat_category + 4;
    if (mem_u32(counter) != 0xFFFFFFFFu)  // sltiu -1: unsigned below 0xFFFFFFFF
        mem_w32(counter, mem_u32(counter) + 1);
}

// N64 0x800A7018: puts the receiver def in the move statistics category of att's strike (att's move_num +0x372).
// - The category: slots 118-121 -> 33, 123/124 -> 34, 125/126/128 -> 35, anything else (122, 127, other moves)
//   -> 58 (none); stored in def's stat_category (+0x374).
// - For a tracked category, word 0 of it in g_move_stats[def's slot] counts one more unless it is -1.
// (Despite the name, no damage is applied here.)
void strike_stat_count(Wrestler *att, Wrestler *def) {
    s16 category;  // sp+6
    switch (att->move_num) {  // jump table 0x800E8214
    case 118:
    case 119:
    case 120:
    case 121:
        category = 33;
        break;
    case 123:
    case 124:
        category = 34;
        break;
    case 125:
    case 126:
    case 128:
        category = 35;
        break;
    default:  // 122, 127 and everything outside 118..128
        category = 58;
        break;
    }
    def->stat_category = category;  // sh +0x374
    if (category == 58)
        return;
    u32 counter = A_MOVE_STATS + 464u * (u32)(s32)def->slot + 8u * (u32)(s32)category;
    if (mem_u32(counter) != 0xFFFFFFFFu)  // sltiu -1
        mem_w32(counter, mem_u32(counter) + 1);
}

// N64 0x800A7158: as move_use_count (word 1 of w's tracked category counts one more unless -1), then the
// total of word 1 of categories 33, 34 and 35 (g_move_stats[slot] +0x10C / +0x114 / +0x11C) goes to word 0 of
// category 36 (+0x120). Nothing when the category is 58 (none).
void move_use_count_strike_total(Wrestler *w) {
    if (w->stat_category == 58)  // none
        return;
    u32 counter = A_MOVE_STATS + 464u * (u32)(s32)w->slot + 8u * (u32)(s32)w->stat_category + 4;
    if (mem_u32(counter) != 0xFFFFFFFFu)  // sltiu -1
        mem_w32(counter, mem_u32(counter) + 1);
    u32 row = A_MOVE_STATS + 464u * (u32)(s32)w->slot;
    // sp+0: a 64-bit total (high word 0), clamped to 0xFFFFFFFF; the clamp never changes the value
    u64 total = (u64)(mem_u32(row + 0x11C) + (mem_u32(row + 0x10C) + mem_u32(row + 0x114)));
    if ((u32)(total >> 32) != 0 || (u32)total >= 0xFFFFFFFFu)
        total = 0xFFFFFFFFu;
    mem_w32(row + 0x120, (u32)total);
}

// N64 0x800A7300: what follows a move between att and def when it ends. Both lose flags_lo 0x1C0000 first.
// Returns 1 when a follow-up state was set, 0 when nothing follows.
// - att's pose class 5 (anim player +0x35F) with no next_slot: both take their animation's frame; att goes to
//   0x3E (step 2, flags78 = def's flags78 & 0x82 | 8, timer 90 with 0x2, else 60, animation 2940), def to 0x3F
//   (step 2, timer 0, flags78 0, animation 2941).
// - Else att's move flags 0x3C00: both take their animation's location, def's move_link = att's end_value; with
//   0x400 the pin pair 0x37 / 0x38, else the hold pair 0x35 / 0x36.
// - Else a next_slot (move_params +0x17) of 123 / 124: att takes its animation's frame and goes to 0x1E step 1.
// - Else next_slot 136..144: both take their animation's frame, att's counter_bits from the slot (0, 2, 1, 3,
//   4, 8, 16, 32, 64), 0x51 / 0x52.
// - Else any other next_slot: both take their animation's frame, att sets that move and both play its
//   animations (parts 0 and 1), 0x4C / 0x4D.
s32 move_chain_check(Wrestler *w, Wrestler *o) {
    // flags (hi, lo) &= (0xFFFFFFFF, 0xFFE3FFFF): flags_lo 0x1C0000 cleared (flags_hi written back unchanged)
    w->flags_lo &= (u32)~(flags_lo::ReversalPlayed | flags_lo::MoveReversal | flags_lo::LockupReversal);
    o->flags_lo &= (u32)~(flags_lo::ReversalPlayed | flags_lo::MoveReversal | flags_lo::LockupReversal);
    u8 next_slot = w->move_params[0x17];  // +0x38F next_slot, lbu (the original reloads it at each use)
    if (w->anim_player[7] == 5 && next_slot == 0) {  // +0x35F AnimPlayer.pose_class, lbu
        anim_end_apply(w);
        anim_end_apply(o);
        wrestler_set_state(w, state::LockupAttacker);  // 0x3E
        w->state_step = 2;
        w->flags78 = (o->flags78 & (flags78::Lockup | flags78::Strong)) | flags78::Rear;
        if ((w->flags78 & flags78::Strong) != 0)
            w->count_timer = 90;
        else
            w->count_timer = 60;
        wrestler_set_anim(w, 2940, 1);
        wrestler_set_state(o, state::LockupDefender);  // 0x3F
        o->state_step = 2;
        o->count_timer = 0;
        o->flags78 = 0;
        wrestler_set_anim(o, 2941, 1);
        return 1;
    }
    if ((w->move & move_flags::ChainToGround) != 0) {
        anim_end_height(w);
        anim_end_height(o);
        // +0x37A: MoveParams.end_value (move_params +2, N64-order bytes), read with lh
        o->move_link = (s16)(u16)(w->move_params[2] << 8 | w->move_params[3]);
        if ((w->move & move_flags::IntoPin) != 0) {
            wrestler_set_state_now(w, state::PinFromMoveAttacker);  // 0x37
            wrestler_set_state_now(o, state::PinFromMoveDefender);  // 0x38
        } else {
            wrestler_set_state_now(w, state::GroundHoldAttacker);  // 0x35
            wrestler_set_state_now(o, state::GroundHoldDefender);  // 0x36
        }
        return 1;
    }
    if (next_slot == 0)
        return 0;
    if (next_slot == 124 || next_slot == 123) {
        anim_end_apply(w);
        wrestler_set_state_now(w, state::StrongStrike);  // 0x1E
        w->state_step = 1;
        return 1;
    }
    anim_end_apply(w);
    anim_end_apply(o);
    next_slot = w->move_params[0x17];  // reloaded after the calls, as the original does (lbu +0x38F)
    if (next_slot >= 136 && next_slot < 145) {
        u16 counter_mask;  // sp+38
        switch (next_slot) {  // jump table 0x800E8240 (every value 136..144 has a case)
        case 136: counter_mask = 0; break;
        case 137: counter_mask = 2; break;
        case 138: counter_mask = 1; break;
        case 139: counter_mask = 3; break;
        case 140: counter_mask = 4; break;
        case 141: counter_mask = 8; break;
        case 142: counter_mask = 16; break;
        case 143: counter_mask = 32; break;
        default:  counter_mask = 64; break;  // 144
        }
        w->counter_bits = counter_mask;  // sh +0x30
        wrestler_set_state_now(w, state::StrikeCounterAttacker);   // 0x51
        wrestler_set_state_now(o, state::StrikeCounterDefender);  // 0x52 (state_52_strike_counter_defender)
        return 1;
    }
    wrestler_start_move(w, w->slot, (s16)next_slot);
    s16 anim = anim_style(w, 0);
    wrestler_set_anim(w, anim, 1);
    anim = anim_style(w, 1);
    wrestler_set_anim(o, anim, 1);
    wrestler_set_state_now(w, state::CarryMoveAttacker);  // 0x4C (state_4C_carry_move_attacker)
    wrestler_set_state_now(o, state::CarryMoveDefender);  // 0x4D (state_4D_carry_move_defender)
    return 1;
}

// N64 0x800A7750: the counter move for att's current move, in def's move set: att's move_num + 1..4, the variant
// being 2 bits per global move id (att's move_params move_id) in def's move-set file 3 (g_moveset_x60). With
// g_debug_flags bit 0 and Z held on def's controller, the d-pad picks it (up 1, right 2, down 3, left 4).
// - variant = ((g_moveset_x60[def->slot][move_id / 4] >> 2 * (move_id & 3)) & 3) + 1 (the byte read with lbu).
// - Debug: the held word of def's controller (g_slot_pad holds pad index + 1, so 0x80047B18 + 12 x it is
//   g_pads[pad].held); the d-pad tests run in the order up, right, down, left, each overriding the last.
// - Returns att->move_num + variant.
s16 move_anim_offset(Wrestler *att, Wrestler *def) {
    // move_params +0 (+0x378): move_id, s16 read with lh (the record is in N64 byte order).
    s16 move_id = (s16)(att->move_params[0] << 8 | att->move_params[1]);
    u8 variant_bits = mem_u8(A_SLOT_MOVE_VARIANTS + (u32)((s32)def->slot * 0x60 + (s32)move_id / 4));  // signed divide (rounds to 0)
    s16 move_id_reloaded = (s16)(att->move_params[0] << 8 | att->move_params[1]);  // reloaded
    s8 variant = (s8)((((s32)variant_bits >> (((s32)move_id_reloaded & 3) << 1)) & 3) + 1);
    if (mem_u16(A_DEBUG_FLAGS) & debug_flags::Shortcuts) {
        // The held word of def's controller: g_pads[g_slot_pad[slot] - 1].held (0x80047B18 + 12 x pad).
        // g_slot_pad is read with lw; slot not checked (RDRAM table).
        if (mem_u16(A_PAD_HELD_BY_ID + 12u * (u32)mem_s32(A_SLOT_PAD + 4u * (u32)(s32)def->slot)) & btn::Z) {
            if (mem_u16(A_PAD_HELD_BY_ID + 12u * (u32)mem_s32(A_SLOT_PAD + 4u * (u32)(s32)def->slot)) & btn::DUp)
                variant = 1;
            if (mem_u16(A_PAD_HELD_BY_ID + 12u * (u32)mem_s32(A_SLOT_PAD + 4u * (u32)(s32)def->slot)) & btn::DRight)
                variant = 2;
            if (mem_u16(A_PAD_HELD_BY_ID + 12u * (u32)mem_s32(A_SLOT_PAD + 4u * (u32)(s32)def->slot)) & btn::DDown)
                variant = 3;
            if (mem_u16(A_PAD_HELD_BY_ID + 12u * (u32)mem_s32(A_SLOT_PAD + 4u * (u32)(s32)def->slot)) & btn::DLeft)
                variant = 4;
        }
    }
    s16 result = (s16)(att->move_num + variant);  // sh to the stack, then lh into v0
    return result;
}

// N64 0x800AEDD0: state 0x5B, the slingshot from the apron: the whole state is state_5B_apron_to_ring_move_body.
void state_5B_apron_to_ring_move() {
    state_5B_apron_to_ring_move_body();
}

// N64 0x800B0168: state 0x6E, being pulled off the turnbuckle (the pair of 0x6D): plays animation 1 of the
// puller's move (mode 3); at the end of it the pose settles, the wrestler goes neutral by its pose and
// move_aftermath_check(puller, self, 2) runs.
void state_6E_catch_flyer_defender() {
    s16 anim = anim_style(g_cur_opponent, 1);
    wrestler_set_anim(g_cur_wrestler, anim, 3);
    if (g_cur_wrestler->anim_frames_left > 0)
        return;
    anim_end_apply(g_cur_wrestler);
    wrestler_settle_pose(g_cur_wrestler);
    move_aftermath_check(g_cur_opponent, g_cur_wrestler, 2);  // result not used
}

// N64 0x800B02D8: state 0x00, the match intro: the whole state is state_00_pre_bell_body.
void state_00_pre_bell() {
    state_00_pre_bell_body();
}

// N64 0x800B118C: the bit mask of the wrestlers still in the match.
// - Bit 1 << i for each slot with a roster entry (g_roster_slots[i] != -1), not out (flags_lo 0x100) and legal
//   (flags_lo 0x2).
// - 0x10 more when one of them has flags_hi 0x800.
u16 match_alive_mask() {
    u16 mask = 0;
    u16 bit = 1;
    for (s16 i = 0; i < 4; i++) {
        if (mem_s32(A_ROSTER_SLOTS + 4u * (u32)(s32)i) != -1) {
            Wrestler *w = &g_wrestlers[i];
            // The flag tests are 64-bit ands over flags_hi:flags_lo with a zero high mask.
            if (!(w->flags_lo & flags_lo::Out) && (w->flags_lo & flags_lo::Legal)) {  // not out, legal
                mask = (u16)(mask | bit);
                if (w->flags_hi & flags_hi::InHold)  // in a pin or hold (the low half of the 64-bit mask is 0)
                    mask = (u16)(mask | 0x10);
            }
        }
        bit = (u16)(bit << 1);
    }
    return mask;
}

// N64 0x800B1FFC: the tag partner (idx ^ 1) of an eliminated wrestler takes over: it becomes legal (flags_lo
// 0x2), and when exactly one of the two is CPU-controlled (flags_lo 0x1) both CPU flags flip, so the human
// controls the partner.
void tag_partner_takes_over(s8 idx) {
    s8 partner = (s8)(idx ^ 1);
    if ((u32)(s32)idx >= 4)
        WT_UNDECOMPILED("tag_partner_takes_over: slot out of range");  // the original does not check
    g_wrestlers[partner].flags_lo |= flags_lo::Legal;  // 64-bit or, high word kept
    // 64-bit xor of the two flag words, masked with 0:1.
    if (((g_wrestlers[partner].flags_lo & flags_lo::CpuControlled) ^ (g_wrestlers[idx].flags_lo & flags_lo::CpuControlled)) != 0) {
        g_wrestlers[idx].flags_lo ^= flags_lo::CpuControlled;
        g_wrestlers[partner].flags_lo ^= flags_lo::CpuControlled;
    }
}

// N64 0x800B28BC: the match clock, once per frame: ticks it at 30 per second and draws it.
// - With no time limit (g_time_limit_setting 0) it goes back to 0:00 at 60 minutes.
// - With one, reaching g_time_limit_minutes[setting] ends the match with reason 0x4000 (time limit) and returns
//   match_result's result.
// - Otherwise returns 0.
s32 match_clock_tick() {
    clock_tick(A_MATCH_CLOCK, 30);
    if (mem_s8(A_TIME_LIMIT_SETTING) == time_limit::None) {
        if (mem_s16(A_MATCH_CLOCK + 0) == 60)  // minutes
            clock_set(A_MATCH_CLOCK, 0, 0);
        hud_clock_draw(mem_s16(A_MATCH_CLOCK + 2), mem_s16(A_MATCH_CLOCK + 0));  // seconds, minutes
        return 0;
    }
    hud_clock_draw(mem_s16(A_MATCH_CLOCK + 2), mem_s16(A_MATCH_CLOCK + 0));
    // g_time_limit_minutes (s8, lb) indexed by the setting (lb, not checked).
    if (mem_s8(A_TIME_LIMIT_MINUTES + (u32)(s32)mem_s8(A_TIME_LIMIT_SETTING)) == mem_s16(A_MATCH_CLOCK + 0))
        return match_result(result_cause::TimeUp);  // v0 left from match_result
    return 0;
}

// N64 0x800B29A0: ends the fall of every wrestler whose flags (flags_hi:flags_lo, a 64-bit mask passed as two
// words) meet hi_mask:lo_mask: clears those bits, records the result with its pair_other as the winner, and
// returns 1 when one of them ended the match (wrestler_out_ends_match), else 0.
// - Result: 0x8000 for lo_mask 0x40 (TKO), 0x1000 for lo_mask 0x20 (submission), both only with hi_mask 0.
// - Per wrestler i (0-3) with a bit set: winners {pair_other, -1}, losers {i, -1, -1}; wrestler_out_ends_match(i)
//   true: match_record_fall(winners, losers, result | 0x100000) and the count goes up; else without 0x100000.
s32 match_check_finish_flags(u32 hi_mask, u32 lo_mask) {
    // ? the result word is left uninitialised in the original for other masks (callers pass only 0:0x40 and
    // 0:0x20); 0 here.
    u32 result = 0;
    s16 ended = 0;
    if (hi_mask == 0 && lo_mask == flags_lo::Tko)
        result = result_cause::Tko;
    if (hi_mask == 0 && lo_mask == flags_lo::Submitted)
        result = result_cause::Submission;
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if ((w->flags_hi & hi_mask) == 0 && (w->flags_lo & lo_mask) == 0)
            continue;
        w->flags_lo &= ~lo_mask;
        w->flags_hi &= ~hi_mask;
        s8 winners[2];
        s8 losers[3];
        winners[0] = w->pair_other;  // lb +0x341
        winners[1] = -1;
        losers[0] = (s8)i;
        losers[1] = -1;
        losers[2] = -1;
        if (wrestler_out_ends_match(losers[0]) != 0) {
            match_record_fall(winners, losers, result | result_cause::MatchOver);
            ended = (s16)(ended + 1);
        } else {
            match_record_fall(winners, losers, result);
        }
    }
    if (ended != 0)
        return 1;
    return 0;
}

// N64 0x800B31F8: marks wrestler idx out (flags_lo 0x100) and returns whether the match is over:
// - one-on-one (g_match_type 0x100): yes;
// - two teams (0x200): with elimination tag (g_match_rules 0x80) yes when the partner (idx ^ 1) is absent
//   (roster_id -1) or out too, else the partner takes over (tag_partner_takes_over) and no; without it yes;
// - otherwise: yes when fewer than 2 wrestlers are present (roster_id != -1) and not out.
s32 wrestler_out_ends_match(s8 idx) {
    if ((u32)(s32)idx >= 4)
        WT_UNDECOMPILED("wrestler_out_ends_match: slot out of range");  // the original does not check
    g_wrestlers[idx].flags_lo |= flags_lo::Out;  // 64-bit or, high word kept
    if (mem_u16(A_MATCH_TYPE) & match_type::Singles)
        return 1;
    if (mem_u16(A_MATCH_TYPE) & match_type::Tag) {
        if (!(mem_u16(A_MATCH_RULES) & match_rules::EliminationTag))
            return 1;
        s8 partner = (s8)(idx ^ 1);
        Wrestler *teammate = &g_wrestlers[partner];
        if (teammate->roster_id == -1 || (teammate->flags_lo & flags_lo::Out))  // absent or out (64-bit test, high mask 0)
            return 1;
        tag_partner_takes_over(idx);
        return 0;
    }
    s16 remaining = 0;
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (!(w->flags_lo & flags_lo::Out) && w->roster_id != -1)  // not out, present
            remaining = (s16)(remaining + 1);
    }
    if (remaining < 2)
        return 1;
    return 0;
}

// N64 0x800B4DD8: an empty hook called by match_record_fall: tests g_match_result bits 0x1000, 0x2000, 0x4000,
// 0x8000, 0x10000, 0x20000, 0x40000, 0x80000, 0x400, 0x800, 0x100, 0x200, 0x1, 0x2, 0x4, 0x8, 0x10, 0x20, 0x40,
// 0x80, 0x100000 in that order, each with an empty body (the code for each result was left out of the build).
void result_hook_stub() {
}

// N64 0x800B4FE0: match start flags (u16 at 0x800F16C2): sets the per-slot intro turns and the bell.
// - Bits 0x04 / 0x08 / 0x10 / 0x20 are set per slot (0-3) elsewhere as each wrestler's intro ends; this sets
//   the per-slot bits 0x40 / 0x80 / 0x100 / 0x200 from them and bit 0x01 (the bell: fight) once every slot
//   that takes part is through.
// - One-on-one waits on slots 0 and 1.
// - Two teams wait on all four (slot 3's 0x20 is set at once when g_roster_slots[3] is empty).
// - Everyone for themselves waits on all four.
// - The flag word is re-read before every test; each set is a read-modify-write of the u16.
void match_phase_flags() {
    using namespace match_start_flags;
    if (mem_u16(A_MATCH_TYPE) & match_type::Singles) {
        if (!(mem_u16(A_MATCH_START_FLAGS) & Slot1IntroDone))
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | Slot1IntroTurn);
        u16 flags = mem_u16(A_MATCH_START_FLAGS);
        if (!(flags & Slot0IntroDone) && (flags & Slot1IntroDone))
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | Slot0IntroTurn);
        if ((mem_u16(A_MATCH_START_FLAGS) & (Slot0IntroDone | Slot1IntroDone)) == (Slot0IntroDone | Slot1IntroDone))
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | BellRung);  // both through: the bell
    }
    if (mem_u16(A_MATCH_TYPE) & match_type::Tag) {
        if (mem_s32(A_ROSTER_SLOTS + 0xC) == -1)  // slot 3 empty: count it as through
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | Slot3IntroDone);
        if (!(mem_u16(A_MATCH_START_FLAGS) & Slot2IntroDone))
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | Slot2IntroTurn);
        u16 flags = mem_u16(A_MATCH_START_FLAGS);
        if (!(flags & Slot3IntroDone) && (flags & Slot2IntroDone))
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | Slot3IntroTurn);
        flags = mem_u16(A_MATCH_START_FLAGS);
        if (!(flags & Slot0IntroDone) && (flags & (Slot2IntroDone | Slot3IntroDone)) == (Slot2IntroDone | Slot3IntroDone))
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | Slot0IntroTurn);
        flags = mem_u16(A_MATCH_START_FLAGS);
        if (!(flags & Slot1IntroDone) &&
            (flags & (Slot0IntroDone | Slot2IntroDone | Slot3IntroDone)) == (Slot0IntroDone | Slot2IntroDone | Slot3IntroDone))
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | Slot1IntroTurn);
        if ((mem_u16(A_MATCH_START_FLAGS) & IntrosDone) == IntrosDone)
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | BellRung);  // all four through: the bell
    }
    if (mem_u16(A_MATCH_TYPE) & match_type::Elimination) {  // everyone for themselves
        if (!(mem_u16(A_MATCH_START_FLAGS) & Slot3IntroDone))
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | Slot3IntroTurn);
        u16 flags = mem_u16(A_MATCH_START_FLAGS);
        if (!(flags & Slot2IntroDone) && (flags & Slot3IntroDone))
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | Slot2IntroTurn);
        flags = mem_u16(A_MATCH_START_FLAGS);
        if (!(flags & Slot1IntroDone) && (flags & (Slot2IntroDone | Slot3IntroDone)) == (Slot2IntroDone | Slot3IntroDone))
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | Slot1IntroTurn);
        flags = mem_u16(A_MATCH_START_FLAGS);
        if (!(flags & Slot0IntroDone) &&
            (flags & (Slot1IntroDone | Slot2IntroDone | Slot3IntroDone)) == (Slot1IntroDone | Slot2IntroDone | Slot3IntroDone))
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | Slot0IntroTurn);
        if ((mem_u16(A_MATCH_START_FLAGS) & IntrosDone) == IntrosDone)
            mem_w16(A_MATCH_START_FLAGS, mem_u16(A_MATCH_START_FLAGS) | BellRung);  // all four through: the bell
    }
}

// N64 0x800B5304: called once the match is decided: lists the winners and losers and returns the wrestler to
// follow.
// - Winners: g_match_result & the u16 bits at 0x800E745C[slot]; losers: the bits at 0x800E7464[slot].
// - With no winner or more than two: -1.
// - Else the first winner, unless that winner is CPU-controlled (flags_lo 0x1) and the first loser is not,
//   then the first loser.
// - In a two-team match the first winner's partner (slot ^ 1) gets flags_lo 0x80.
s8 match_events() {
    s16 i;
    s16 losers_count;
    s16 winners_count;
    // The original keeps winners as s8[2] at sp+20 and the result at sp+23, with no bound on the store: a
    // third or fourth winner would land in sp+22 / sp+23 (the result, written before it is read). Sized 4
    // here so the same stores stay in the array.
    s8 losers[4];   // sp+16; the original initialises 3 entries
    s8 winners[4];  // sp+20; the original initialises 2 entries
    s8 result;      // sp+23

    winners_count = 0;
    winners[0] = -1;
    winners[1] = -1;
    for (i = 0; i < 4; i++) {
        if (mem_u16(A_WIN_BITS + i * 2) & mem_u32(A_MATCH_RESULT))  // per-slot winner bit
            winners[winners_count++] = (s8)i;
    }
    losers_count = 0;
    losers[0] = -1;
    losers[1] = -1;
    losers[2] = -1;
    for (i = 0; i < 4; i++) {
        if (mem_u16(A_LOSE_BITS + i * 2) & mem_u32(A_MATCH_RESULT))  // per-slot loser bit
            losers[losers_count++] = (s8)i;
    }
    (void)losers_count;

    switch (winners_count) {
    case 0:
        return -1;
    case 1:
    case 2:
        break;
    default:
        return -1;
    }
    result = winners[0];
    // 64-bit flag test: the flags_hi half is masked with 0.
    if (g_wrestlers[winners[0]].flags_lo & flags_lo::CpuControlled) {  // the winner is CPU-controlled
        // The original does not check that there is a loser (losers[0] may be -1).
        if ((u32)losers[0] >= 4) WT_UNDECOMPILED("losers[0] out of range (unchecked in the original)");
        if (!(g_wrestlers[losers[0]].flags_lo & flags_lo::CpuControlled))  // the loser is human: follow the loser
            result = losers[0];
    }
    if (mem_u16(A_MATCH_TYPE) & match_type::Tag) {  // two teams: mark the winner's partner
        // 64-bit OR of 0x80 into flags_hi:flags_lo (flags_hi rewritten unchanged).
        g_wrestlers[winners[0] ^ 1].flags_lo |= flags_lo::WonFall;
    }
    return result;
}

// N64 0x800B5590: sets up the CPU AI block of `slot`: the slot's difficulty (g_cpu_level, reset to 1 when
// outside 0-2), flags 0, a00 0, mode 0, and skill = g_ai_skill_by_level[level] + (rand_pool_next() % 60 - 30),
// at least 0.
void ai_state_init(s8 slot) {
    s16 adjust;
    // The original does not check the slot.
    if ((u32)slot >= 4) WT_UNDECOMPILED("slot out of range (unchecked in the original)");
    s16 level = mem_s16(A_CPU_LEVEL + slot * 2);
    if (level < 0 || level >= 3)
        mem_w16(A_CPU_LEVEL + slot * 2, cpu_level::Normal);
    g_ai_blocks[slot].flags = 0;
    g_ai_blocks[slot].level = mem_s16(A_CPU_LEVEL + slot * 2);
    g_ai_blocks[slot].a00 = 0;
    g_ai_blocks[slot].mode = 0;
    g_ai_blocks[slot].skill = mem_s16(A_AI_SKILL_BY_LEVEL + g_ai_blocks[slot].level * 2);
    adjust = (s16)(rand_pool_next() % 60 - 30);  // -30 .. +29 (div; remainder of a signed value)
    g_ai_blocks[slot].skill = (s16)(g_ai_blocks[slot].skill + adjust);
    if (g_ai_blocks[slot].skill < 0)
        g_ai_blocks[slot].skill = 0;
}

// N64 0x800B5A8C: AI mode 0's decision, by the CPU's situation class (block self_class): standing (1) runs
// the decision for each where-flag set in the block's flags word (several can run in one call); getting up
// (15) mode 38; grappling (16) mode 14; whipped runner (19) mode 46.
// - flags 0x1110000 and 0x20000: ai_decide_in_ring (each, so both bits run it twice); 0x40000 ai_vs_floor;
//   0x200000 ai_vs_apron_to_floor; 0x80000 ai_decide_apron_vs_ring; 0x400000 ai_decide_floor_vs_ring; 0x800000
//   ai_decide_floor_vs_apron.
void ai_choose_mode() {
    switch (g_ai_cur_block->self_class) {
    case 1:  // standing
        if (g_ai_cur_block->flags & ai_flags::SamePlace)  // both in the same place
            ai_decide_in_ring();
        if (g_ai_cur_block->flags & ai_flags::RingVsApron)
            ai_decide_in_ring();
        if (g_ai_cur_block->flags & ai_flags::RingVsFloor)  // self in the ring, opponent on the floor
            ai_vs_floor();
        if (g_ai_cur_block->flags & ai_flags::ApronVsFloor)  // self on the apron, opponent on the floor
            ai_vs_apron_to_floor();
        if (g_ai_cur_block->flags & ai_flags::ApronVsRing)  // self on the apron, opponent in the ring
            ai_decide_apron_vs_ring();
        if (g_ai_cur_block->flags & ai_flags::FloorVsRing)  // self on the floor, opponent in the ring
            ai_decide_floor_vs_ring();
        if (g_ai_cur_block->flags & ai_flags::FloorVsApron)  // self on the floor, opponent on the apron
            ai_decide_floor_vs_apron();
        break;
    case 15:
        ai_set_mode(ai_mode::GetUp);  // 38
        break;
    case 16:
        ai_set_mode(ai_mode::LockupChooseAction);  // 14
        break;
    case 19:
        ai_set_mode(ai_mode::WaitOutWhip);  // 46
        break;
    }
}

// N64 0x800B5C48: the CPU's decision standing near its opponent: the floor / 4-way / tag target checks,
// tag-match handling, a corner chase, then by perceived distance and the opponent's class.
// - ai_maybe_climb_in, ai_try_switch_target, ai_check_target_tag: done when one acts.
// - flags_lo 0x8 (? on the apron as the illegal partner) in a two-team match without rule 0x40 and without
//   flags_lo 0x2: mode 44 (and the code goes on).
// - ai_wants_tag_out: mode 45, done.
// - flags_lo 0x8: on a 200 roll, mode 21 on an 800 roll else 22, done.
// - Opponent class 17: ai_vs_turnbuckle.
// - Perceived distance over 200: mode 26 over 250 on a 250 roll, else 25.
// - Opponent class 1: on a 500 roll table 0x800E760C; else under 130 table 0x800E75A4, under 160 table
//   0x800E75D4, else 0x800E7568.
// - Otherwise by ai_read_opponent's class (6 .. 15): a handler or table 0x800E7568; others table 0x800E762C.
void ai_decide_in_ring() {
    if (ai_maybe_climb_in() != 0)
        return;
    if (ai_try_switch_target() != 0)
        return;
    if (ai_check_target_tag() != 0)
        return;
    // 64-bit flag tests below: the flags_hi half is masked with 0.
    if ((g_ai_self->flags_lo & flags_lo::OnApron) && (mem_u16(A_MATCH_TYPE) & match_type::Tag) &&
        !(mem_u16(A_MATCH_RULES) & match_rules::NoTag)) {
        if (!(g_ai_self->flags_lo & flags_lo::Legal))
            ai_set_mode(ai_mode::WalkTowardCorner);  // 44; no return: the checks below still run
    }
    if (ai_wants_tag_out(g_ai_self) != 0) {
        ai_set_mode(ai_mode::WalkToPartnerAndTag);  // 45
        return;
    }
    if ((g_ai_self->flags_lo & flags_lo::OnApron) && chance_check(200) != 0) {
        if (chance_check(800) != 0)
            ai_set_mode(ai_mode::HeadForRing);  // 21
        else
            ai_set_mode(ai_mode::DropOffApron);  // 22
        return;
    }
    if (g_ai_cur_block->opp_class == 17) {
        ai_vs_turnbuckle();
        return;
    }
    if (200.0 < (f64)g_ai_cur_block->dist_p) {
        if (250.0 < (f64)g_ai_cur_block->dist_p && chance_check(250) != 0)
            ai_set_mode(ai_mode::Run);  // 26
        else
            ai_set_mode(ai_mode::HeadForOpponent);  // 25
        return;
    }
    if (g_ai_cur_block->opp_class == 1) {
        if (chance_check(500) != 0)
            ai_pick_mode_weighted(0x800E760C);
        else if ((f64)g_ai_cur_block->dist_p < 130.0)
            ai_pick_mode_weighted(0x800E75A4);
        else if ((f64)g_ai_cur_block->dist_p < 160.0)
            ai_pick_mode_weighted(0x800E75D4);
        else
            ai_pick_mode_weighted(0x800E7568);
        return;
    }
    // Jump table 0x800E8520 over class - 6.
    switch (ai_read_opponent()) {
    case 6:
        ai_vs_attacker();
        break;
    case 7:
    case 15:
        ai_pick_mode_weighted(0x800E7568);
        break;
    case 8:
        ai_decide_grapple_or_finish();
        break;
    case 9:
    case 13:
        ai_vs_dazed();
        break;
    case 10:
        ai_vs_grappler();
        break;
    case 11:
        ai_decide_mid();
        break;
    case 12:
        ai_decide_close();
        break;
    case 14:
        ai_vs_cornered();
        break;
    default:
        ai_pick_mode_weighted(0x800E762C);
        break;
    }
}

// N64 0x800B6290: the CPU on the apron with its opponent in the ring.
// - The 4-way and tag target checks first.
// - In a two-team match without rule 0x40 and without flags_lo 0x2: mode 21 (climb in) while the partner's
//   flags_hi has 0x800, else table 0x800E7674.
// - Any other match: mode 21.
void ai_decide_apron_vs_ring() {
    if (ai_try_switch_target() != 0)
        return;
    if (ai_check_target_tag() != 0)
        return;
    // 64-bit flag tests: the flags_hi / partner_flags[1] halves are masked with 0.
    if ((mem_u16(A_MATCH_TYPE) & match_type::Tag) && !(mem_u16(A_MATCH_RULES) & match_rules::NoTag) &&
        !(g_ai_self->flags_lo & flags_lo::Legal)) {
        if (g_ai_self->partner_flags[0] & flags_hi::InHold)  // the partner's flags_hi
            ai_set_mode(ai_mode::HeadForRing);  // 21
        else
            ai_pick_mode_weighted(0x800E7674);
        return;
    }
    ai_set_mode(ai_mode::HeadForRing);  // 21
}

// N64 0x800B6388: the CPU on the floor with its opponent in the ring: the floor / 4-way / tag target checks,
// then ai_vs_turnbuckle against an opponent of class 17, else table 0x800E768C.
void ai_decide_floor_vs_ring() {
    if (ai_maybe_climb_in() != 0)
        return;
    if (ai_try_switch_target() != 0)
        return;
    if (ai_check_target_tag() != 0)
        return;
    if (g_ai_cur_block->opp_class == 17) {
        ai_vs_turnbuckle();
        return;
    }
    ai_pick_mode_weighted(0x800E768C);
}

// N64 0x800B6428: the CPU on the floor with its opponent on the apron: the floor / 4-way / tag target
// checks, then table 0x800E76A4.
void ai_decide_floor_vs_apron() {
    if (ai_maybe_climb_in() != 0)
        return;
    if (ai_try_switch_target() != 0)
        return;
    if (ai_check_target_tag() != 0)
        return;
    ai_pick_mode_weighted(0x800E76A4);
}

// N64 0x800B649C: the opponent's class as the CPU reads it: the block's opp_class, except that when a roll
// on the CPU's skill fails, a striker (6) is read as grappling (10) and the reverse, and classes 7 / 18 as
// 10 or 6 on a 500 roll.
s16 ai_read_opponent() {
    s16 opp_class = g_ai_cur_block->opp_class;
    if (chance_check(g_ai_cur_block->skill) == 0) {
        switch (g_ai_cur_block->opp_class) {
        case 10:
            opp_class = 6;
            break;
        case 6:
            opp_class = 10;
            break;
        case 7:
        case 18:
            if (chance_check(500) != 0)
                opp_class = 10;
            else
                opp_class = 6;
            break;
        }
    }
    return opp_class;
}

// N64 0x800B665C: everyone-for-themselves matches (match type 0x400): presses C-right (switch target) and
// returns 1 when:
// - the opponent is farther than 230 (perceived), or,
// - unless the CPU has flags_lo 0x100 or 0xC, the opponent has flags_lo 0x100.
// Else 0.
s32 ai_try_switch_target() {
    if (mem_u16(A_MATCH_TYPE) & match_type::Elimination) {
        // 64-bit flag tests: the flags_hi halves are masked with 0.
        if ((g_ai_self->flags_lo & flags_lo::Out) || (g_ai_self->flags_lo & (flags_lo::InRing | flags_lo::OnApron))) {
            if (230.0 < (f64)g_ai_cur_block->dist_p) {
                g_ai_cur_block->pressed = btn::CRight;  // 1: switch target
                return 1;
            }
        } else {
            if (230.0 < (f64)g_ai_cur_block->dist_p) {
                g_ai_cur_block->pressed = btn::CRight;  // 1: switch target
                return 1;
            }
            s8 opponent_slot = g_ai_self->opponent;
            // The original does not check the opponent index.
            if ((u32)opponent_slot >= 4) WT_UNDECOMPILED("g_ai_self->opponent out of range (unchecked in the original)");
            if (g_wrestlers[opponent_slot].flags_lo & flags_lo::Out) {  // the opponent is out (eliminated)
                g_ai_cur_block->pressed = btn::CRight;  // 1: switch target
                return 1;
            }
        }
    }
    return 0;
}

// N64 0x800B6AD0: CPU AI against a striking opponent: farther than 190 a pick from the table at 0x800E775C;
// otherwise a block, the timed block (mode 32) on a chance of 300 when its perceived health is under 200,
// else the plain block (mode 31).
// - dist_p > 190.0 (f64): ai_pick_mode_weighted(0x800E775C).
// - chance_check(300) and a16 < 200: mode 32. Else mode 31.
void ai_vs_attacker() {
    if (190.0 < (f64)g_ai_cur_block->dist_p) {  // f64 at 0x800E8560
        ai_pick_mode_weighted(0x800E775Cu);
        return;
    }
    if (chance_check(300) && g_ai_cur_block->a16 < 200) {  // own perceived health
        ai_set_mode(ai_mode::BlockDive);  // 32
        return;
    }
    ai_set_mode(ai_mode::HoldBlock);  // 31
}

// N64 0x800B6B78: CPU AI against a downed opponent: taunt, pin, walk over, or a table pick.
// - Perceived opponent escape (a28) 91 or more and own perceived health (a16) under 120: on a chance of
//   (g_last_damage[opponent] / 10) * 50, mode 34 (taunt).
// - Not SPECIAL (flags_lo 0x1000), perceived opponent health (a24) under 25, a28 91 or more, on a chance
//   of 150: mode 5 (pin).
// - Farther than the opponent's lying_body_dist + 90: mode 33 (walk over).
// - a28 91 or more, on a chance of 50: mode 36.
// - Otherwise a table pick: 0x800E7788 with skill 100 or more, else 0x800E77AC.
void ai_decide_grapple_or_finish() {
    if (g_ai_cur_block->a28 >= 91 && g_ai_cur_block->a16 < 120) {
        // s16 per slot: the damage of the last hit the opponent took (lb slot, not checked)
        s16 chance = (s16)((mem_s16(A_LAST_HEALTH_CHANGE + (u32)((s32)g_ai_opp->slot * 2)) / 10) * 50);
        if (chance_check(chance)) {
            ai_set_mode(ai_mode::TauntAtOpponent);  // 34
            return;
        }
    }
    // 64-bit flag test: the flags_hi half is masked with 0.
    if (!(g_ai_self->flags_lo & flags_lo::Special)  // SPECIAL
        && g_ai_cur_block->a24 < 25      // perceived opponent health
        && g_ai_cur_block->a28 >= 91     // perceived opponent escape
        && chance_check(150)) {
        ai_set_mode(ai_mode::PinDownedOpponent);  // 5
        return;
    }
    f32 reach = (f32)((f64)lying_body_dist(&g_ai_opp->pos, &g_ai_self->point_120, g_ai_opp->facing)
                      + 90.0);  // f64 at 0x800E8568
    if (reach < g_ai_cur_block->dist) {  // c.lt.s
        ai_set_mode(ai_mode::WalkToDownedOpponent);  // 33
        return;
    }
    if (g_ai_cur_block->a28 >= 91 && chance_check(50)) {
        ai_set_mode(ai_mode::FlipDownedOpponent);  // 36
        return;
    }
    if (g_ai_cur_block->skill < 100)
        ai_pick_mode_weighted(0x800E77ACu);
    else
        ai_pick_mode_weighted(0x800E7788u);
}

// N64 0x800B6FFC: CPU AI against an opponent in situation class 12.
// - Farther than 130: mode 33 (walk over).
// - Then (without returning) a table pick that replaces it: 0x800E7838 with skill 100 or more, else
//   0x800E7850.
void ai_decide_close() {
    if (130.0 < (f64)g_ai_cur_block->dist_p)  // f64 at 0x800E8580
        ai_set_mode(ai_mode::WalkToDownedOpponent);  // 33; the original goes on to the pick below
    if (g_ai_cur_block->skill < 100)
        ai_pick_mode_weighted(0x800E7850u);
    else
        ai_pick_mode_weighted(0x800E7838u);
}

// N64 0x800B8DD0: running: how far the runner's pelvis (point_120) is out along its facing quadrant (dir 0:
// z, 1: x, 2: -z, 3: -x).
// - `kind` 0: 1 when that is in [130, 180) (near the ropes), else 0.
// - Other kinds: at 180 or more, the wrestler is moved back to 180 on that axis (wrestler_translate) and 1 is
//   returned, else 0.
s32 run_corner_stop(Wrestler *w, s16 kind) {
    f32 distance_out;  // sp+52
    switch (w->dir) {
    case 0: distance_out = w->point_120.z; break;
    case 1: distance_out = w->point_120.x; break;
    case 2: distance_out = -w->point_120.z; break;
    case 3: distance_out = -w->point_120.x; break;
    default:
        distance_out = 0.0f;  // ? the original leaves the local unset for a dir outside 0-3
        break;
    }
    if (kind == 0) {
        // f64 130.0 at 0x800E85A8, 180.0 at 0x800E85B0
        if (130.0 <= (f64)distance_out && (f64)distance_out < 180.0)
            return 1;
        return 0;
    }
    if (!(180.0 <= (f64)distance_out))  // f64 at 0x800E85B8
        return 0;
    Vec3 step;  // sp+36
    step.x = 0.0f;
    step.y = 0.0f;  // the original leaves y (sp+40) unwritten; wrestler_translate reads only x and z
    step.z = 0.0f;
    switch (w->dir) {
    case 0: step.z = (f32)(180.0 - (f64)distance_out); break;  // f64 180.0 at 0x800E85C0
    case 1: step.x = (f32)(180.0 - (f64)distance_out); break;  // 0x800E85C8
    case 2: step.z = (f32)((f64)distance_out - 180.0); break;  // 0x800E85D0
    case 3: step.x = (f32)((f64)distance_out - 180.0); break;  // 0x800E85D8
    default: break;
    }
    wrestler_translate(w, &step);
    return 1;
}

// N64 0x800B9E44: the cover from the get-up (state_3B_crouch_after_get_up_body, C-down): with both in the ring
// and the opponent lying within its lying_body_dist + 90 of `distance`, and not busy, starts the cover pair
// (0x2F / 0x30). Returns 1 when it did.
// - Both have flags_lo 0x04 (ring).
// - `distance` < lying_body_dist(&o->pos, &w->point_120, o->facing) + 90.0 (f64).
// - o has flags_lo 0x10000 (? lying) and not flags_hi 0x04 (? busy).
// - w: flags_hi 0x01000000 off, flags_hi 0x04 and flags_lo 0x06000000 on; o: flags_hi 0x04 and flags_lo
//   0x02000000 on; states 0x2F / 0x30; w->pair_slot, o->pair_other and o->opponent link the pair.
s32 cover_try(Wrestler *w, Wrestler *o, f32 distance) {
    // 64-bit flag tests throughout: the other half is masked with 0.
    if (!(w->flags_lo & o->flags_lo & flags_lo::InRing))  // both in the ring
        return 0;
    f32 body_dist = lying_body_dist(&o->pos, &w->point_120, o->facing);
    if (!((f64)distance < (f64)body_dist + 90.0))  // f64 at 0x800E8600
        return 0;
    if (!(o->flags_lo & flags_lo::Down))  // lying
        return 0;
    if (o->flags_hi & flags_hi::Busy)  // busy
        return 0;
    w->flags_hi &= ~(u32)flags_hi::FromCrouch;  // the original also ands flags_lo with -1
    w->flags_hi |= flags_hi::Busy;
    w->flags_lo |= (flags_lo::Updated | flags_lo::PairLeader);
    o->flags_hi |= flags_hi::Busy;
    o->flags_lo |= flags_lo::Updated;
    wrestler_set_state(w, state::CoverFromStanding);  // 0x2F
    wrestler_set_state(o, state::PinStartDefender);   // 0x30
    w->pair_slot = o->slot;
    o->pair_other = w->slot;
    o->opponent = w->slot;
    return 1;
}

// N64 0x800BA448: B held from standing (1 when it acted). `toward` is the RDRAM record of the opponent at
// 0x800F0720 (distance at +4).
// Revenge: input_b (0x800DF99C). Here:
// - The ground attack needs only the reach, lying_body_dist + 90 from the opponent's point_120 (Revenge
//   + 100, then dazed_turn_target and a facing within 341).
// - No break-up of a pin or hold (Revenge's 0x25).
// - The bit B clears (a strike started with A) is flags_hi 0x200000 (Revenge 0x1000000).
// - Always: flags_hi 0x80 cleared.
// - B held: flags_hi 0x200000 cleared. In the ring or on the floor (flags_lo 0x14): an opponent lying
//   (flags_lo 0x10000) within its lying_body_dist + 90 and sharing the ring (0x04) or the floor (0x10):
//   the weapon ground attack 0x23 with flags_hi 0x2000 (? weapon held), else the bare-handed one 0x4E.
//   Otherwise the strike 0x1D, with flags_hi 0x80 set when w was in state 0x16 / 0x17 (taunting).
// - On the apron (flags_lo 0x08): apron_strike_start.
s32 input_strike(Wrestler *w, Wrestler *o, u16 held, u32 toward) {
    w->flags_hi &= ~(u32)flags_hi::FromTaunt;  // the original also ands flags_lo with -1
    if (!(held & btn::B))
        return 0;
    w->flags_hi &= ~(u32)flags_hi::StrikeFromA;  // the original also ands flags_lo with -1
    // 64-bit flag tests throughout: the other half is masked with 0.
    if (w->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)) {  // in the ring or on the floor
        if (o->flags_lo & flags_lo::Down) {  // lying
            // from the opponent's point_120 here (not its pos)
            f32 body_dist = lying_body_dist(&o->point_120, &w->point_120, o->facing);
            if ((f64)mem_f32(toward + 4) < (f64)body_dist + 90.0) {  // f64 at 0x800E8610
                u32 shared = w->flags_lo & o->flags_lo;
                if ((shared & flags_lo::InRing) || (shared & flags_lo::OnFloor)) {  // both in the ring or both on the floor
                    if (w->flags_hi & flags_hi::HoldingWeapon)  // holding a weapon
                        wrestler_set_state_now(w, state::WeaponGroundAttack);  // 0x23
                    else
                        wrestler_set_state_now(w, state::BareHandedGroundAttack);  // 0x4E
                    return 1;
                }
            }
        }
        if (w->state == state::Taunt || w->state == state::SpecialPose)  // 0x16 / 0x17
            w->flags_hi |= flags_hi::FromTaunt;  // struck out of a taunt; the original also ors 0 into flags_lo
        wrestler_set_state_now(w, state::Strike);  // 0x1D
        return 1;
    }
    if (w->flags_lo & flags_lo::OnApron) {  // on the apron
        apron_strike_start(w, o, held, toward);
        return 1;
    }
    return 0;
}

// N64 0x800BA850: A held from standing (1 when it acted). `toward` is the RDRAM record of the opponent at
// 0x800F0720 (distance at +4).
// Revenge: input_a (0x800DFDD4). Here:
// - The weapon is dropped before input_stir (Revenge releases it after input_stir succeeds, and again
//   before the grapple).
// - The strike instead of a grapple is by the move-set header's trait 0x2 (Revenge: flags_lo 0x9).
// - No reach from the floor into the ring, and on the apron apron_strike_start picks the strike
//   (Revenge picks 0x1B-0x1D here by zone and by where the opponent is).
// - Always: flags_hi 0x80 cleared.
// - A held: flags_hi 0x200000 cleared, the weapon dropped; input_stir at the distance.
// - flags_hi 0x80 set when w was in state 0x16 / 0x17 (taunting).
// - Header trait 0x2 (the wrestler does not grapple): flags_hi 0x200000 set, then apron_strike_start on
//   the apron (flags_lo 0x08), else the strike 0x1D. Otherwise the grapple attempt 0x3D.
s32 input_grapple(Wrestler *w, Wrestler *o, u16 held, u32 toward) {
    w->flags_hi &= ~(u32)flags_hi::FromTaunt;  // the original also ands flags_lo with -1
    if (!(held & btn::A))
        return 0;
    w->flags_hi &= ~(u32)flags_hi::StrikeFromA;  // the original also ands flags_lo with -1
    weapon_drop(w);
    if (input_stir(w, o, mem_f32(toward + 4)))  // the f32 distance, passed in a2
        return 1;
    if (w->state == state::Taunt || w->state == state::SpecialPose)  // 0x16 / 0x17
        w->flags_hi |= flags_hi::FromTaunt;  // the original also ors 0 into flags_lo
    // attrs holds the N64 address of the move-set header; its traits word at +0x1C
    if (mem_u32(w->attrs + 0x1C) & 0x2) {
        w->flags_hi |= flags_hi::StrikeFromA;  // A taken as a strike; the original also ors 0 into flags_lo
        if (w->flags_lo & flags_lo::OnApron) {  // on the apron (the flags_hi half is masked with 0)
            apron_strike_start(w, o, held, toward);
            return 1;
        }
        wrestler_set_state_now(w, state::Strike);  // 0x1D
        return 1;
    }
    wrestler_set_state_now(w, state::GrappleAttempt);  // 0x3D
    return 1;
}

// N64 0x800BC2C4: body of state 0x53 (state_53_grapple_evade only calls it), the L evade.
// - Every frame: keep_in_bounds_self(1.0, 0, 2).
// - Step 0: animation 2963 (mode 3), count_timer 0, step 1.
// - Step 1: count_timer up, then as step 2.
// - Step 2: on the last frame (anim_frames_left 1) the animation's end and state 0x27.
// - Step 3: animation 2964 (mode 3), step 4.
// - Step 4: on the last frame the animation's end and state 0x27.
void state_53_grapple_evade_body() {
    keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);  // result unused
    switch ((u16)g_cur_wrestler->state_step) {  // lhu, unsigned < 5
    case 0:
        wrestler_set_anim(g_cur_wrestler, 2963, 3);
        g_cur_wrestler->count_timer = 0;
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        break;
    case 1:
        g_cur_wrestler->count_timer = (s16)(g_cur_wrestler->count_timer + 1);
        [[fallthrough]];
    case 2:
        if (g_cur_wrestler->anim_frames_left == 1) {
            anim_end_apply(g_cur_wrestler);
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        }
        break;
    case 3:
        wrestler_set_anim(g_cur_wrestler, 2964, 3);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        break;
    case 4:
        if (g_cur_wrestler->anim_frames_left == 1) {
            anim_end_apply(g_cur_wrestler);
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        }
        break;
    default:
        break;
    }
}

// N64 0x800BC460: 1 when a wrestler whose opponent is w is diving at it from the top rope: state 0x5D-0x5F,
// flags_ea 0x2 set, step 2 or 3, flags_ea 0x1 clear; that diver's flags_ea gets 0x10. Else 0.
// Revenge: wait_for_diver (0x800DA8D0). The same scan; the dive states are 0x6B-0x6D there.
// - Slots 0-3 in order; an empty slot (roster_id -1) is skipped; the first match ends the scan.
s32 wait_for_diver(Wrestler *w) {
    for (s16 i = 0; i < 4; i++) {
        Wrestler *d = &g_wrestlers[i];
        if (d->roster_id == -1)  // empty slot
            continue;
        if (d->opponent != w->slot)
            continue;
        if (d->state != state::TurnbuckleDiveMoves256And257 &&     // 0x5D
            d->state != state::TurnbuckleDiveMoves263And264 &&     // 0x5E
            d->state != state::TurnbuckleDiveMoves261And262)       // 0x5F
            continue;
        if (!(d->flags_ea & flags_ea::DownedTargetDive))  // a dive at a lying target
            continue;
        if (d->state_step != 2 && d->state_step != 3)
            continue;
        if (d->flags_ea & flags_ea::ReachCut)
            continue;
        d->flags_ea = (u8)(d->flags_ea | flags_ea::TargetKeptDown);  // the target waits for it
        return 1;
    }
    return 0;
}

// N64 0x800BC63C: the top-rope dive move slot for diving at `target`.
// - target carried (state 0x67) before its step 3: 182 on the floor (flags_lo 0x10), else 181.
// - target in the ring (flags_lo 0x04): standing 166; lying (0x10000): 167, except when not flags_lo 0x8000
//   and w's header trait 0x2000000, with |angle_diff(the angle toward the opponent, target facing)| in
//   797..1251: 169 when w is SPECIAL (flags_lo 0x1000), else 168.
// - target on the apron (flags_lo 0x08): 170.
// - target on the floor (flags_lo 0x10): lying 171, else 170.
// - Otherwise the original returns with v0 unset (see the comment there).
s16 dive_pick(Wrestler *w, Wrestler *target) {
    // 64-bit flag tests throughout: the flags_hi half is masked with 0.
    if (target->state == state::CarryDefender && target->state_step < 3) {  // 0x67
        if (target->flags_lo & flags_lo::OnFloor)  // on the floor
            return 182;
        return 181;
    }
    if (target->flags_lo & flags_lo::InRing) {  // in the ring
        if (!(target->flags_lo & flags_lo::Down))  // standing
            return 166;
        // attrs holds the N64 address of the move-set header; its traits word at +0x1C
        if ((target->flags_lo & flags_lo::FaceDown) || !(mem_u32(w->attrs + 0x1C) & 0x2000000))
            return 167;
        // 0x800F072C: s32 (symbol "b"), the angle toward the opponent (Revenge's A_FACING_TO_OPPONENT).
        s32 apart = abs_i(angle_diff(mem_s32(A_FACING_TO_OPPONENT), target->facing));  // sp+36
        if (apart >= 797 && apart < 1252) {
            if (w->flags_lo & flags_lo::Special)  // SPECIAL
                return 169;
            return 168;
        }
        return 167;
    }
    if (target->flags_lo & flags_lo::OnApron)  // on the apron
        return 170;
    if (target->flags_lo & flags_lo::OnFloor) {  // on the floor
        if (target->flags_lo & flags_lo::Down)  // lying
            return 171;
        return 170;
    }
    // ? the original returns here without setting v0 (the caller's leftover value comes back); 0 stands in
    // for it.
    return 0;
}

// N64 0x800BD484: a dive that missed: generic move 35 (the crash) is stamped on the wrestler being
// updated and hits it (attacker and defender both itself); when `w` is lying it gets its move's
// dive_value as spirit; then it goes to the neutral state for its pose.
void dive_crash(Wrestler *w) {
    // The stamp and the hit use the context's wrestler (g_cur_wrestler2), not the argument.
    wrestler_set_generic_move(g_cur_wrestler, 35);
    apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_wrestler);
    if (pose_lying_set_flags(w) != 0)
        wrestler_add_spirit(w, (s16)(s8)w->move_params[0x16]);  // dive_value (lb)
    wrestler_settle_pose(w);
}

// N64 0x800BF618: the body of state 0x5B: a dive from the apron into the ring with move slot 178, or 179
// when the opponent is lying.
// - Step 0: move slot 179 if the opponent has flags_lo 0x10000 (lying), else 178; its animation (mode 3),
//   move_stat_count, dive_aim toward the opponent (result not used), step 1; done.
// - Step 1: special_move_kind: step 2.
// - Steps 1-2: aerial_step. At the end of the animation the last frame; still in step 1 (missed)
//   dive_crash, else state 0x27.
// (Same shape as state_5A_apron_dive_move272_body, which stores dive_aim's result in facing; this one does not.)
void state_5B_apron_to_ring_move_body() {
    switch (g_cur_wrestler->state_step) {  // lh, compared with 0, 1, 2
    case 0: {
        s16 move;
        // The original tests the 64-bit flags pair against 0x10000 (flags_hi mask 0).
        if (g_cur_opponent->flags_lo & flags_lo::Down)  // opponent lying
            move = 179;
        else
            move = 178;
        wrestler_start_move(g_cur_wrestler, g_cur_slot, move);
        s16 anim = anim_style(g_cur_wrestler, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        move_stat_count(g_cur_wrestler, nullptr, 0);
        dive_aim(g_cur_wrestler, g_cur_opponent);  // result not used
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 1:
        if (special_move_kind(g_cur_wrestler) != 0)
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 2:
        aerial_step(g_cur_wrestler, g_cur_opponent);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        if (g_cur_wrestler->state_step == 1)  // missed
            dive_crash(g_cur_wrestler);
        else
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    default:
        return;
    }
}

// N64 0x800C227C: the body of state 0x75: an eliminated wrestler walks out of the ring: flags_hi 4 every
// frame; step 0 takes the ring side of its body point into dir; then each frame it turns toward that
// side's angle and walks the side's d-pad direction until walk_step says it is done, then state 0x54.
// - Every frame: flags_hi |= 4 (the original ORs the 64-bit pair with 0x4'00000000; flags_lo is stored
//   back unchanged).
// - Step 0: dir = ring_zone_of(&point_120); step 1.
// - Step 1: wrestler_turn_toward(the s32 angle at 0x800E7030[dir], 341); walk_step with the u16 d-pad at
//   0x800E7070[dir], flag 0, g_opp_dist; non-zero (low 16 bits): state 0x54.
void state_75_eliminated_leave_ring_body() {
    g_cur_wrestler->flags_hi |= flags_hi::Busy;  // busy
    switch (g_cur_wrestler->state_step) {  // lh, compared with 0, 1
    case 0:
        // ring_zone_of's result is stored at +0x34 (dir), not +0x32 (ring_zone)
        g_cur_wrestler->dir = ring_zone_of(&g_cur_wrestler->point_120);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 1:
        // s32 per side at 0x800E7030: the side's angle (out of the ring)
        wrestler_turn_toward(g_cur_wrestler, mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)g_cur_wrestler->dir), 341, 0);
        // u16 per side at 0x800E7070: the d-pad direction toward that side (lhu)
        if ((u16)walk_step(g_cur_wrestler, g_cur_opponent, mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)g_cur_wrestler->dir),
                           0, mem_f32(A_OPP_DISTANCE)) != 0)  // andi 0xFFFF
            wrestler_set_state_now(g_cur_wrestler, state::DropDown);  // 0x54
        return;
    default:
        return;
    }
}

// N64 0x800C3228: starts a grapple pair once the attacker's grab connected: sets the lock-up context bits
// in att->flags78, puts the pair in its states and links them (flags_hi 4 both, flags_lo 0x06000000 on the
// attacker and 0x02000000 on the defender, att->pair_slot / att->opponent = def, def->opponent /
// def->pair_other = att).
// - Attacker on the apron (flags_lo 8) from behind (flags78 8): 0x64 / 0x65 (pulled from the apron from
//   behind); the defender gets att->flags78 without 2 (STRONG); done.
// - Attacker on the floor (flags_lo 0x10): defender on the apron (flags_lo 8) flags78 0x4000, defender in
//   the ring (flags_lo 4) flags78 0x8000. Either: 0x6B / 0x6C; the defender gets att->flags78; done.
// - Test of strength (flags78 0x10000): 0x40 / 0x41; done (the defender's flags78 untouched).
// - Defender slumped in the corner (0x13 step 3): flags78 0x10 (CORNER), att->dir = def->dir.
// - Attacker on the apron: flags78 0x40 and STRONG cleared; defender on the apron: 0x20 and STRONG cleared.
// - None of 0x10074: flags78 0x80 (HOLD, the plain lock-up).
// - 0x3E / 0x3F; the defender gets att->flags78 without STRONG.
void grapple_lock(Wrestler *att, Wrestler *def) {
    // Each flags_lo test below is the original's 64-bit test with a flags_hi mask of 0.
    if ((att->flags_lo & flags_lo::OnApron) && (att->flags78 & flags78::Rear)) {  // on the apron, from behind
        wrestler_set_state_free(att, state::RearLiftAttacker);  // 0x64
        wrestler_set_state_free(def, state::RearLiftDefender);  // 0x65
        att->flags_hi |= flags_hi::Busy;
        att->flags_lo |= (flags_lo::Updated | flags_lo::PairLeader);  // pair leader | updated this frame
        def->flags_hi |= flags_hi::Busy;
        def->flags_lo |= flags_lo::Updated;  // updated this frame
        att->pair_slot = def->slot;
        att->opponent = def->slot;
        def->opponent = att->slot;
        def->pair_other = att->slot;
        def->flags78 = att->flags78 & ~(u32)flags78::Strong;  // without STRONG
        return;
    }
    if ((att->flags_lo & flags_lo::OnFloor) && (def->flags_lo & flags_lo::OnApron))  // floor attacker, apron defender
        att->flags78 |= flags78::FloorToApron;
    if ((att->flags_lo & flags_lo::OnFloor) && (def->flags_lo & flags_lo::InRing))  // floor attacker, defender in the ring
        att->flags78 |= flags78::FloorToRing;
    if (att->flags78 & (flags78::FloorToApron | flags78::FloorToRing)) {
        wrestler_set_state_free(att, state::GrappleFromFloorAttacker);  // 0x6B
        wrestler_set_state_free(def, state::GrappleFromFloorDefender);  // 0x6C
        att->flags_hi |= flags_hi::Busy;
        att->flags_lo |= (flags_lo::Updated | flags_lo::PairLeader);
        def->flags_hi |= flags_hi::Busy;
        def->flags_lo |= flags_lo::Updated;
        att->pair_slot = def->slot;
        att->opponent = def->slot;
        def->opponent = att->slot;
        def->pair_other = att->slot;
        def->flags78 = att->flags78;
        return;
    }
    if (att->flags78 & flags78::LockupStruggle) {  // test of strength
        wrestler_set_state_free(att, state::LockupStruggleAttacker);  // 0x40
        wrestler_set_state_free(def, state::LockupStruggleDefender);  // 0x41
        att->flags_hi |= flags_hi::Busy;
        att->flags_lo |= (flags_lo::Updated | flags_lo::PairLeader);
        def->flags_hi |= flags_hi::Busy;
        def->flags_lo |= flags_lo::Updated;
        att->pair_slot = def->slot;
        att->opponent = def->slot;
        def->opponent = att->slot;
        def->pair_other = att->slot;
        return;
    }
    if (def->state == state::SlumpedInCorner && def->state_step == 3) {  // 0x13 slumped in the corner
        att->flags78 |= flags78::CornerSlumped;
        att->dir = def->dir;
    }
    if (att->flags_lo & flags_lo::OnApron) {  // attacker on the apron
        att->flags78 |= flags78::AttackerOnApron;
        att->flags78 &= ~(u32)flags78::Strong;    // not STRONG
    }
    if (def->flags_lo & flags_lo::OnApron) {  // defender on the apron
        att->flags78 |= flags78::DefenderOnApron;
        att->flags78 &= ~(u32)flags78::Strong;    // not STRONG
    }
    if (!(att->flags78 & (flags78::LockupStruggle | flags78::AttackerOnApron | flags78::DefenderOnApron |
                          flags78::CornerSlumped | flags78::Grab)))  // none of test of strength, corner, across the ropes, runner grab
        att->flags78 |= flags78::Lockup;  // the plain lock-up
    wrestler_set_state_free(att, state::LockupAttacker);  // 0x3E
    wrestler_set_state_free(def, state::LockupDefender);  // 0x3F
    att->flags_hi |= flags_hi::Busy;
    att->flags_lo |= (flags_lo::Updated | flags_lo::PairLeader);
    def->flags_hi |= flags_hi::Busy;
    def->flags_lo |= flags_lo::Updated;
    att->pair_slot = def->slot;
    att->opponent = def->slot;
    def->opponent = att->slot;
    def->pair_other = att->slot;
    def->flags78 = att->flags78 & ~(u32)flags78::Strong;  // without STRONG
}

// N64 0x800C3798: a double team: when `def` is already held in a plain lock-up by its opponent (the
// leader), `att` joins in. Returns 1 when started, else 0.
// - The leader is g_wrestlers[def->opponent]. All three in the ring (flags_lo 4), or all three on the
//   floor (0x10); def in 0x3F with flags78 0x80 (HOLD); att not on the apron (flags_lo 8); def->count_timer
//   under 11.
// - The kind by who is behind (flags78 8): leader and att both 0x200, one of them 0x400, neither 0x100;
//   double_team_start(leader, att, def, kind).
s32 double_team_check(Wrestler *att, Wrestler *def) {
    s8 lead_slot = def->opponent;
    // the original does not check the slot
    if ((u32)(s32)lead_slot >= 4) WT_UNDECOMPILED("double_team_check: opponent slot out of range");
    Wrestler *lead = &g_wrestlers[lead_slot];
    // The original ANDs the three 64-bit flags pairs and tests flags_lo 4 / 0x10 (flags_hi mask 0).
    u32 shared = lead->flags_lo & att->flags_lo & def->flags_lo;
    if (!(shared & flags_lo::InRing) && !(shared & flags_lo::OnFloor))  // in the ring / on the floor
        return 0;
    if (def->state != state::LockupDefender)  // 0x3F
        return 0;
    if (!(def->flags78 & flags78::Lockup))  // the plain lock-up
        return 0;
    if (att->flags_lo & flags_lo::OnApron)  // on the apron (64-bit test, flags_hi mask 0)
        return 0;
    if (!(def->count_timer < 11))
        return 0;
    if (lead->flags78 & flags78::Rear) {  // leader from behind
        if (att->flags78 & flags78::Rear)
            double_team_start(lead, att, def, flags78::DoubleTeamBothRear);  // both behind
        else
            double_team_start(lead, att, def, flags78::DoubleTeamOneRear);  // one of each
    } else {
        if (att->flags78 & flags78::Rear)
            double_team_start(lead, att, def, flags78::DoubleTeamOneRear);  // one of each
        else
            double_team_start(lead, att, def, flags78::DoubleTeamFront);  // both in front
    }
    return 1;
}

// N64 0x800C399C: puts three wrestlers in a double team: `a` leads (0x68), `b` helps (0x69), `victim` takes
// it (0x6A). Each attacker's side (flags78 0x800 / 0x1000) by the facings; `kind` the flags78 kind bit.
// - a's facing minus b's below 0: a 0x800, b 0x1000; else a 0x1000, b 0x800.
// - If a's header lacks trait 0x01 and b's has it, b leads: a becomes b, and b becomes
//   g_wrestlers[victim->opponent] (the old a, as double_team_check calls it).
// - States 0x68 / 0x69 / 0x6A; flags_hi 4 on all three, flags_lo 0x06000000 on a, 0x02000000 on b and the
//   victim.
// - a->flags78 |= (b->flags78 & 2 STRONG) | kind; a->pair_slot = b, pair_slot2 = victim, opponent =
//   victim, slot_d = b; b->opponent = victim, slot_d = a; b->flags78 keeps 0x1808 (sides and rear) and
//   takes a's 0x700 (kind); victim->opponent = a, pair_other = a, slot_d = b.
void double_team_start(Wrestler *a, Wrestler *b, Wrestler *victim, u16 kind) {
    s32 facing_diff = angle_diff(a->facing, b->facing);
    if (facing_diff < 0) {
        a->flags78 |= flags78::DoubleTeamSide1;
        b->flags78 |= flags78::DoubleTeamSide0;
    } else {
        a->flags78 |= flags78::DoubleTeamSide0;
        b->flags78 |= flags78::DoubleTeamSide1;
    }
    // attrs is the N64 address of the move-set header; its traits word at +0x1C
    if (!(mem_u32(a->attrs + 0x1C) & 0x1) && (mem_u32(b->attrs + 0x1C) & 0x1)) {
        a = b;
        s8 old_leader_slot = victim->opponent;
        // the original does not check the slot
        if ((u32)(s32)old_leader_slot >= 4) WT_UNDECOMPILED("double_team_start: opponent slot out of range");
        b = &g_wrestlers[old_leader_slot];
    }
    wrestler_set_state_free(a, state::DoubleTeamFirstAttacker);  // 0x68
    wrestler_set_state_free(b, state::DoubleTeamPartner);        // 0x69
    wrestler_set_state_free(victim, state::DoubleTeamVictim);    // 0x6A
    a->flags_hi |= flags_hi::Busy;
    a->flags_lo |= (flags_lo::Updated | flags_lo::PairLeader);  // pair leader | updated this frame
    b->flags_hi |= flags_hi::Busy;
    b->flags_lo |= flags_lo::Updated;
    victim->flags_hi |= flags_hi::Busy;
    victim->flags_lo |= flags_lo::Updated;
    a->flags78 |= (b->flags78 & flags78::Strong) | kind;  // STRONG from the helper, and the kind
    a->pair_slot = b->slot;
    a->pair_slot2 = victim->slot;
    a->opponent = victim->slot;
    a->slot_d = b->slot;
    b->opponent = victim->slot;
    b->slot_d = a->slot;
    b->flags78 &= (flags78::DoubleTeamSide1 | flags78::DoubleTeamSide0 | flags78::Rear);  // keeps the sides and rear
    b->flags78 |= a->flags78 & (flags78::DoubleTeamFront | flags78::DoubleTeamBothRear |
                                flags78::DoubleTeamOneRear);  // the kind
    victim->opponent = a->slot;
    victim->pair_other = a->slot;
    victim->slot_d = b->slot;
}

// N64 0x800C4054: the attacker's side of the lock-up, one frame. Returns 1 when the lock is done, else 0.
// - While count_timer is under the lock frames (s16 per slot at 0x800F1A10): slide by step_vec, turn by
//   turn_step, with HOLD (flags78 0x80) kept in bounds against the defender (4.0, joints 0xFFFFE);
//   count_timer + 1; 0.
// - Then: facing = the lock-up facing (s32 per slot at 0x800F19F0). The mutual lock-up (flags78 0x40000)
//   jumps to step 7; else the input window goes into count_timer: 30 if the defender has flags_lo 0x1000
//   (? SPECIAL), else 90 STRONG / 60, and 60 with flags78 0x60 (an apron lock-up); 1.
s32 grapple_lock_attacker(Wrestler *w, Wrestler *def) {
    // s16 per slot at 0x800F1A10: the attacker's lock frames
    if (!(w->count_timer < mem_s16(A_LOCKUP_ATT_TURN_FRAMES + 2u * (u32)(s32)w->slot))) {
        // s32 per slot at 0x800F19F0: the attacker's lock-up facing
        w->facing = mem_s32(A_LOCKUP_ATT_FACING + 4u * (u32)(s32)w->slot);
        if (w->flags78 & flags78::Clash) {  // mutual lock-up
            w->state_step = 7;
        } else if (def->flags_lo & flags_lo::Special) {  // SPECIAL (64-bit test, flags_hi mask 0)
            w->count_timer = 30;
        } else {
            if (w->flags78 & flags78::Strong)  // STRONG
                w->count_timer = 90;
            else
                w->count_timer = 60;
            if (w->flags78 & flags78::AcrossRopes)  // either one on the apron
                w->count_timer = 60;
        }
        return 1;
    }
    wrestler_translate(w, &w->step_vec);
    w->facing = angle_add(w->facing, w->turn_step);
    if (w->flags78 & flags78::Lockup)  // the plain lock-up
        keep_in_bounds_pair(w, def, 4.0f, 0xFFFFE);
    w->count_timer = (s16)(w->count_timer + 1);
    return 0;
}

// N64 0x800C45E8: the defender's side of the lock-up, one frame. Returns 1 when the lock is done, else 0.
// - Once count_timer is past the defender's turn frames (s16 per slot at 0x800F1A18): facing = the
//   defender's facing to reach (s32 per slot at 0x800F1A00); with the attacker's mutual lock-up (flags78
//   0x40000) step 7; 1.
// - Else: slides by step_vec only when the attacker is on the apron (att flags78 0x40); turns by
//   turn_step; 0. count_timer is not counted here.
s32 grapple_lock_defender(Wrestler *w, Wrestler *att) {
    // s16 per slot at 0x800F1A18: the defender's turn frames (grapple_defender_anim)
    if (mem_s16(A_LOCKUP_DEF_TURN_FRAMES + 2u * (u32)(s32)w->slot) < w->count_timer) {
        // s32 per slot at 0x800F1A00: the defender's facing to reach
        w->facing = mem_s32(A_LOCKUP_DEF_FACING + 4u * (u32)(s32)w->slot);
        if (att->flags78 & flags78::Clash)  // mutual lock-up
            w->state_step = 7;
        return 1;
    }
    if (att->flags78 & flags78::AttackerOnApron)  // the attacker on the apron: the defender slides
        wrestler_translate(w, &w->step_vec);
    w->facing = angle_add(w->facing, w->turn_step);
    return 0;
}

// N64 0x800C4CC8: the place and animation for the grapple between floor and apron / ring (states
// 0x6B / 0x6C): the facing to reach is written to `facing_out` (an N64 address: the facing word +12 of the
// 16-byte per-slot record at 0x800F06E0), then a 6-frame slide (mode 3), or for the one taken from the
// apron no slide (mode 2); the turn per frame over 6; count_timer cleared.
// - In 0x6B (the attacker on the floor), with flags78 0x4000 (defender on the apron): the facing is the
//   inward angle of the opponent's ring_zone (g_facing_quadrant_angles), the target -77 along it from the
//   opponent's pos; 3392 with flags78 0x800000, else 3382.
// - In 0x6B, else (defender in the ring, 0x8000): the target is the opponent's point_120 moved to the
//   ring's edge on w's side (345); the facing the inward angle of w's ring_zone; 3390 from behind
//   (flags78 8), else 3384.
// - Else (0x6C, the defender), taken from the apron (the attacker's flags78 0x4000): step_vec x and z
//   cleared, the facing the inward angle of its own ring_zone, 3393 with the attacker's 0x800000, else
//   3383, no slide.
// - Else (0x6C): its own point_120 moved to the edge on the attacker's side (190); from behind (the
//   attacker's flags78 8) the inward angle of the attacker's ring_zone and 3391, else that turned half
//   round and 3385.
void floor_grapple_anim(Wrestler *w, Wrestler *o, u32 facing_out) {
    // sp+36: the slide target; its y (sp+40) is never set by the original (wrestler_slide_to uses x and z).
    Vec3 target = {0.0f, 0.0f, 0.0f};
    s16 anim;
    if (w->state == state::GrappleFromFloorAttacker) {  // 0x6B
        if (w->flags78 & flags78::FloorToApron) {  // defender on the apron
            // sp+52: the offset; its y (sp+56) is not set by the original (point_at_offset reads x and z).
            Vec3 offset = {0.0f, 0.0f, -77.0f};
            mem_w32(facing_out, mem_u32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)o->ring_zone));
            point_at_offset(&o->pos, &offset, mem_s32(facing_out), &target);
            if (w->flags78 & flags78::CounterGrab)  // started by a strike counter
                anim = 3392;
            else
                anim = 3382;
        } else {
            target.x = o->point_120.x;
            target.z = o->point_120.z;
            switch (w->ring_zone) {  // lh, compared with 0-3
            case 0: target.z = 345.0f; break;   // f32 at 0x800E8924
            case 1: target.x = 345.0f; break;   // f32 at 0x800E8928
            case 2: target.z = -345.0f; break;  // f32 at 0x800E892C
            case 3: target.x = -345.0f; break;  // f32 at 0x800E8930
            default: break;
            }
            mem_w32(facing_out, mem_u32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->ring_zone));
            if (w->flags78 & flags78::Rear)  // from behind
                anim = 3390;
            else
                anim = 3384;
        }
        wrestler_slide_to(w, &target, 6);
        wrestler_set_anim(w, anim, 3);
    } else if (o->flags78 & flags78::FloorToApron) {  // taken from the apron: no slide
        w->step_vec.x = 0.0f;
        w->step_vec.z = 0.0f;
        mem_w32(facing_out, mem_u32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->ring_zone));
        if (o->flags78 & flags78::CounterGrab)  // started by a strike counter
            anim = 3393;
        else
            anim = 3383;
        wrestler_set_anim(w, anim, 2);
    } else {
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        switch (o->ring_zone) {  // lh, compared with 0-3
        case 0: target.z = 190.0f; break;
        case 1: target.x = 190.0f; break;
        case 2: target.z = -190.0f; break;
        case 3: target.x = -190.0f; break;
        default: break;
        }
        if (o->flags78 & flags78::Rear) {  // from behind
            mem_w32(facing_out, mem_u32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)o->ring_zone));
            anim = 3391;
        } else {
            mem_w32(facing_out, (u32)angle_add(mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)o->ring_zone), 2048));
            anim = 3385;
        }
        wrestler_slide_to(w, &target, 6);
        wrestler_set_anim(w, anim, 3);
    }
    w->turn_step = angle_diff(mem_s32(facing_out), w->facing) / 6;
    w->count_timer = 0;
}

// N64 0x800C6DFC: turns the grapple input `buttons` (g_grapple_input: A/B/C-down/L/R ORed with the held d-pad)
// into a move or a pair state for `att` against `def`, by att's grapple context (flags78). Returns 1 when a pair
// state was set, 3 when grapple_check_reversal gave def the move, 0 when a move was set, 2 when no input applied.
// - Rear (flags78 0x8) with R: pair states 0x66 / 0x67; with L: 0x64 / 0x65.
// - flags78 0x60 (the apron / ropes grapples): A or B -> move 105 (0x20) or 106, the stats, the reversal check;
//   C-down -> pair states 12 / 13 (0x20) or 14 / 15.
// - Corner (0x10) with A or B: strong (0x2) 93 (d-up) / 98 (d-down) / 88, weak 83; the stats, the reversal check.
// - C-down with none of 0x60 / 0x8: Irish whip, pair states 10 / 11.
// - No hold (0x80): 2.
// - Special ready (0x1 | 0x2 | 0x80000): special 69 (rear) / 58, stats without def.
// - 0x1 with A and B together: move 184 (rear) / 183 from def's move set, stats without def.
// - Header trait bit 0 with strong, not rear, and B: pair states 0x44 / 0x45.
// - Otherwise A or B picks the slot from g_grapple_slots (rear: [strong][no A][any d-pad] from +0x18; front:
//   [strong][no A][d-up 1 / d-down 2 / 0]); the stats, the reversal check; a move with flags 0x3000 goes to the
//   pair states 0x46 / 0x47 in the ring (flags_lo 0x4), else becomes that slot + 5.
s32 grapple_choose_move(Wrestler *att, Wrestler *def, u16 buttons) {
    s16 move;  // sp+30
    if ((att->flags78 & flags78::Rear) && (buttons & btn::R)) {  // rear (GrappleCtx REAR), R
        // The original ORs the 64-bit pair flags_hi:flags_lo with 0x2000000 (flags_hi unchanged).
        def->flags_lo |= flags_lo::Updated;  // UPDATED: def does not run again this frame
        wrestler_set_state(att, state::CarryAttacker);  // 0x66
        wrestler_set_state(def, state::CarryDefender);  // 0x67
        return 1;
    }
    if ((att->flags78 & flags78::Rear) && (buttons & btn::L)) {  // rear, L
        def->flags_lo |= flags_lo::Updated;  // UPDATED
        wrestler_set_state(att, state::RearLiftAttacker);  // 0x64 (World Tour handler state_64_rear_lift_attacker)
        wrestler_set_state(def, state::RearLiftDefender);  // 0x65 (state_65_rear_lift_defender)
        return 1;
    }
    if (att->flags78 & flags78::AcrossRopes) {  // DEF_ON_APRON | ATK_ON_APRON
        if (buttons & (btn::A | btn::B)) {
            if (att->flags78 & flags78::DefenderOnApron)  // DEF_ON_APRON
                move = 105;
            else
                move = 106;
            wrestler_start_move(att, att->slot, move);
            move_stat_count(att, def, 0);
            if (grapple_check_reversal(att, def))
                return 3;
            return 0;
        }
        if (buttons & btn::CDown) {
            if (att->flags78 & flags78::DefenderOnApron) {  // DEF_ON_APRON
                def->flags_lo |= flags_lo::Updated;  // UPDATED
                wrestler_set_state(att, state::RopesLockupPushFromRingAttacker);  // 0x0C
                wrestler_set_state(def, state::RopesLockupPushFromRingDefender);  // 0x0D
            } else {
                def->flags_lo |= flags_lo::Updated;  // UPDATED
                wrestler_set_state(att, state::RopesLockupPushFromApronAttacker);  // 0x0E
                wrestler_set_state(def, state::RopesLockupPushFromApronDefender);  // 0x0F
            }
            return 1;
        }
    }
    if ((att->flags78 & flags78::CornerSlumped) && (buttons & (btn::A | btn::B))) {  // CORNER
        if (att->flags78 & flags78::Strong) {  // STRONG
            if (buttons & btn::DUp)
                move = 93;
            else if (buttons & btn::DDown)
                move = 98;
            else
                move = 88;
        } else {
            move = 83;
        }
        wrestler_start_move(att, att->slot, move);
        move_stat_count(att, def, 0);
        if (grapple_check_reversal(att, def))
            return 3;
        return 0;
    }
    if ((buttons & btn::CDown) && !(att->flags78 & flags78::AcrossRopes) && !(att->flags78 & flags78::Rear)) {
        wrestler_set_state(att, state::IrishWhipAttacker);  // 0x0A
        wrestler_set_state(def, state::IrishWhipRunner);    // 0x0B
        def->flags_lo |= flags_lo::Updated;  // UPDATED (after the states here)
        return 1;
    }
    if (!(att->flags78 & flags78::Lockup))  // HOLD: needed for any of what follows
        return 2;
    u32 grapple_flags = att->flags78;  // one load for the three tests
    if ((grapple_flags & flags78::FinisherMode) && (grapple_flags & flags78::Strong) &&
        (grapple_flags & flags78::FinisherCalled)) {  // SPECIAL_READY, STRONG, SPECIAL_ALLOWED
        if (att->flags78 & flags78::Rear)  // rear
            move = 69;
        else
            move = 58;
        wrestler_start_move(att, att->slot, move);
        move_stat_count(att, nullptr, 0);
        return 0;
    }
    if ((att->flags78 & flags78::FinisherMode) && (buttons & (btn::A | btn::B)) == (btn::A | btn::B)) {  // SPECIAL_READY, A + B
        if (att->flags78 & flags78::Rear)  // rear
            move = 184;
        else
            move = 183;
        wrestler_start_move(att, def->slot, move);  // lb 0(def): from def's move set
        move_stat_count(att, nullptr, 0);
        return 0;
    }
    if (mem_u32(att->attrs + 0x1C) & 0x1) {  // header traits bit 0
        u32 hold_flags = att->flags78;  // one load for both tests
        if ((hold_flags & flags78::Strong) && !(hold_flags & flags78::Rear) && (buttons & btn::B)) {  // strong, front, B
            def->flags_lo |= flags_lo::Updated;  // UPDATED
            wrestler_set_state(att, state::StrikeExchangeAttacker);  // 0x44 (World Tour handler state_44_strike_exchange_attacker)
            wrestler_set_state(def, state::StrikeExchangeDefender);  // 0x45 (state_45_strike_exchange_defender)
            return 1;
        }
    }
    if (!(buttons & (btn::A | btn::B)))
        return 2;
    if (att->flags78 & flags78::Rear) {  // rear: s16 [2][2][2] at g_grapple_slots + 0x18
        s16 strong = (att->flags78 & flags78::Strong) ? 1 : 0;  // sp+28
        s16 without_a = (buttons & btn::A) ? 0 : 1;  // sp+26
        s16 dpad = (buttons & btn::DPad) ? 1 : 0;   // sp+24
        move = mem_s16(A_GRAPPLE_SLOTS + 0x18 + (u32)(strong * 8) + (u32)(without_a * 4) + (u32)(dpad * 2));
    } else {  // front: s16 [2][2][3] at g_grapple_slots
        s16 strong = (att->flags78 & flags78::Strong) ? 1 : 0;  // sp+28
        s16 without_a = (buttons & btn::A) ? 0 : 1;  // sp+26
        s16 column;                                  // sp+24
        if (buttons & btn::DUp)
            column = 1;
        else if (buttons & btn::DDown)
            column = 2;
        else
            column = 0;
        move = mem_s16(A_GRAPPLE_SLOTS + (u32)(strong * 12) + (u32)(without_a * 6) + (u32)(column * 2));
    }
    wrestler_start_move(att, att->slot, move);
    move_stat_count(att, def, 0);
    if (grapple_check_reversal(att, def))
        return 3;
    if (att->move & move_flags::NeedsWalk) {  // not possible in this ring location as it is
        // The original tests the 64-bit flags_hi:flags_lo against 4 (flags_hi & 0 is never set).
        if (att->flags_lo & flags_lo::InRing) {  // LOC_RING
            wrestler_set_state_now(att, state::MoveFollowUpWalkAttacker);  // 0x46
            wrestler_set_state_now(def, state::MoveFollowUpDefender);      // 0x47
            def->flags_lo |= flags_lo::Updated;  // UPDATED
            return 1;
        }
        move = (s16)(move + 5);
        wrestler_start_move(att, att->slot, move);
    }
    return 0;
}

// N64 0x800C7680: after att set a grapple move on def: when def can reverse (flags_lo 0x100000) and att's move
// is reversible (move flags bit 0), def gets a move. Returns 1 when def took a move of its own move set, 0
// otherwise (also after the move_anim_offset case).
// - Hold (flags78 0x80), rear (0x8): def's move 71 (strong, def's flags78 then set to 2) or 70; returns 1.
// - Hold, front; or corner (0x10): def gets flags_lo 0x80000 (REVERSING) and the move move_anim_offset(att, def)
//   from att's move set; returns 0.
// - Otherwise def's move 185 (flags78 0x20) or 186 (0x40); returns 1.
s32 grapple_check_reversal(Wrestler *att, Wrestler *def) {
    // ? Left unset in the original when neither flags78 0x20 nor 0x40 is set on the last path (it then reads
    // the stack slot move_stat_count last used for its category, i.e. att->stat_category); the only caller,
    // grapple_choose_move, reaches that path only with 0x20 or 0x40 set, so 0 here is never used.
    s16 move = 0;  // sp+38
    // The original tests the 64-bit flags_hi:flags_lo against 0x100000 (flags_hi & 0 is never set).
    if (!(def->flags_lo & flags_lo::LockupReversal))  // CAN_REVERSE
        return 0;
    if (!(att->move & move_flags::Reversible))  // reversible
        return 0;
    if (att->flags78 & flags78::Lockup) {  // HOLD
        if (att->flags78 & flags78::Rear) {  // REAR
            if (att->flags78 & flags78::Strong) {  // STRONG
                move = 71;
                def->flags78 = flags78::Strong;
            } else {
                move = 70;
            }
        } else {
            def->flags_lo |= flags_lo::MoveReversal;  // REVERSING (the original ORs the 64-bit pair; flags_hi unchanged)
            s16 variant = move_anim_offset(att, def);
            wrestler_start_move(def, att->slot, variant);  // from att's move set
            return 0;
        }
    } else if (att->flags78 & flags78::CornerSlumped) {  // CORNER
        def->flags_lo |= flags_lo::MoveReversal;  // REVERSING
        s16 variant = move_anim_offset(att, def);
        wrestler_start_move(def, att->slot, variant);  // from att's move set
        return 0;
    } else {
        if (att->flags78 & flags78::DefenderOnApron)  // DEF_ON_APRON
            move = 185;
        if (att->flags78 & flags78::AttackerOnApron)  // ATK_ON_APRON
            move = 186;
    }
    wrestler_start_move(def, def->slot, move);
    return 1;
}

// N64 0x800C95E0: resets wrestler `slot`'s 8 entries of g_strike_learn (64 bytes per wrestler, 8 per entry):
// reach 150.0, hit frame 15, count 0.
void ai_learn_reset(s8 slot) {
    for (s16 i = 0; i < 8; i++) {
        u32 entry = A_AI_MOVE_REACH + (u32)((s32)slot << 6) + (u32)((s32)i << 3);
        mem_wf32(entry, 150.0f);   // f32 reach
        mem_w16(entry + 0x4, 15);  // s16 hit frame
        mem_w16(entry + 0x6, 0);   // s16 count
    }
}

// N64 0x800C9680: fills g_joint_radii[slot][1..19] for w: half the larger of the joint's x and z extents in
// g_model_joints (the differences of the f32s at +0x30 / +0x3C and +0x38 / +0x44 of its 0x7C-byte record),
// halved in f64, then scaled by the per-joint f32 factor at 0x800E7958.
void joint_radii_init(Wrestler *w) {
    s8 slot = w->slot;  // sp+39
    for (s16 i = 1; i < 20; i++) {
        u32 joint = A_MODEL_JOINTS + (u32)((s32)slot * 2852) + (u32)((s32)i * 124);
        f32 width = absf(mem_f32(joint + 0x30) - mem_f32(joint + 0x3C));  // sp+32
        f32 depth = absf(mem_f32(joint + 0x38) - mem_f32(joint + 0x44));  // sp+28
        u32 radius = A_JOINT_RADIUS + (u32)((s32)slot * 92) + (u32)((s32)i * 4);
        if (depth < width)
            mem_wf32(radius, (f32)((f64)width / 2.0));
        else
            mem_wf32(radius, (f32)((f64)depth / 2.0));
        // f32 per joint at 0x800E7958 (indexed by the joint, 1-19)
        mem_wf32(radius, mem_f32(radius) * mem_f32(0x800E7958u + (u32)((s32)i * 4)));
    }
}

// N64 0x800CB694: a strike by `att` caught by `blocker`'s block in time: when the block began no more than the
// window at 0x800E7950[header byte 0x18] frames ago (count_timer), both are paired and go to the strike
// counter states. Returns 1 when caught, else 0.
// - blocker hit from behind (flags_lo 0x800000): 0. counter_bits cleared. Two teams and att is blocker's
//   partner: 0.
// - att must be in state 7, 0x1B, 0x1E, or 0x1D without header trait bit 1.
// - The window index is header byte 0x18; for att's moves 120 / 121 (without att's trait bit 1) byte 0x19 and
//   counter_bits 0x1 (a far strike). counter_bits gets the bit of att's move: 123 4, 124 8, 125 0x10,
//   126 0x20, 128 0x40, 131 0x80, 5 0x100, 6 0x200.
// - Window: count_timer above it fails; exactly 3 needs chance_check(500).
// - The counter sound 279, move_use_count_strike_total; chance_roll(blocker, -, 11) won sets counter_bits 0x2 and, with
//   none of 0x17C, adds 1 to blocker's g_move_stats word at +0x124 unless it is -1.
// - Both get flags_hi 0x4 and UPDATED (blocker also 0x4000000), are paired, and go to 0x6B / 0x6C (slot 131,
//   blocker's flags78 = 0x804000) or 0x51 / 0x52.
s32 block_counter(Wrestler *blocker, Wrestler *att) {
    // The original tests the 64-bit flags_hi:flags_lo against 0x800000 (flags_hi & 0 is never set).
    if (blocker->flags_lo & flags_lo::FromBehind)  // BACK_HIT: att is behind the blocker
        return 0;
    blocker->counter_bits = 0;
    if ((mem_u16(A_MATCH_TYPE) & match_type::Tag) && blocker->partner == att->slot)  // two teams: partners
        return 0;
    switch (att->state) {
    case state::RunningShoulderBlock:    // 0x07
    case state::ApronStrikeDownToFloor:  // 0x1B
    case state::StrongStrike:            // 0x1E
        break;
    case state::Strike:  // 0x1D
        if (mem_u32(att->attrs + 0x1C) & 0x2)  // att's header traits bit 1
            return 0;
        break;
    default:
        return 0;
    }
    s16 move = att->move_num;                // sp+44
    s8 window = mem_s8(blocker->attrs + 0x18);  // sp+47: blocker's header byte 0x18
    if (!(mem_u32(att->attrs + 0x1C) & 0x2)) {  // att's header traits bit 1
        switch (move) {
        case 120:
        case 121:
            window = mem_s8(blocker->attrs + 0x19);  // blocker's header byte 0x19
            blocker->counter_bits |= counter_bits::Kick;  // a far strike
            break;
        default:
            break;
        }
    }
    u16 move_bit;  // sp+42
    switch (move) {
    case 5: move_bit = counter_bits::StrongStrike5; break;
    case 6: move_bit = counter_bits::StrongStrike6; break;
    case 123: move_bit = counter_bits::StrongStrike123; break;
    case 124: move_bit = counter_bits::StrongStrike124; break;
    case 125: move_bit = counter_bits::RunningStrike125; break;
    case 126: move_bit = counter_bits::RunningStrike126; break;
    case 128: move_bit = counter_bits::RunningStrike128; break;
    case 131: move_bit = counter_bits::ApronStrike131; break;
    default: move_bit = 0; break;
    }
    blocker->counter_bits |= move_bit;
    // s16 per header byte 0x18 / 0x19 at 0x800E7950: the block's counter window (frames)
    if (mem_s16(A_COUNTER_WINDOWS + 2u * (u32)(s32)window) < blocker->count_timer)
        return 0;
    if (blocker->count_timer == 3 && !chance_check(500))  // the last frame: 50 %
        return 0;
    host_sfx_slot(blocker->slot, 279);  // the counter sound
    move_use_count_strike_total(blocker);
    if (chance_roll(blocker, nullptr, 11)) {
        blocker->counter_bits |= counter_bits::CounterRollWon;  // counter roll won
        if (!(blocker->counter_bits & counter_bits::StrikeBack)) {
            // g_move_stats[slot] (464 bytes per wrestler) +0x124: word 1 of category 36; -1 = not tracked
            u32 stat = A_MOVE_STATS + (u32)((s32)blocker->slot * 464) + 0x124;
            if (mem_u32(stat) < 0xFFFFFFFFu)
                mem_w32(stat, mem_u32(stat) + 1);
        }
    }
    // The original ORs the 64-bit pairs: blocker 0x4:06000000, att 0x4:02000000.
    blocker->flags_hi |= flags_hi::Busy;
    blocker->flags_lo |= (flags_lo::Updated | flags_lo::PairLeader);  // UPDATED | pair leader
    att->flags_hi |= flags_hi::Busy;
    att->flags_lo |= flags_lo::Updated;  // UPDATED
    blocker->pair_slot = att->slot;
    blocker->opponent = att->slot;
    att->opponent = blocker->slot;
    att->pair_other = blocker->slot;
    if (blocker->counter_bits & counter_bits::ApronStrike131) {  // slot 131
        wrestler_set_state(blocker, state::GrappleFromFloorAttacker);  // 0x6B (World Tour handler state_6B_grapple_from_floor_attacker)
        wrestler_set_state(att, state::GrappleFromFloorDefender);      // 0x6C (state_6C_grapple_from_floor_defender)
        blocker->flags78 = (flags78::CounterGrab | flags78::FloorToApron);
    } else {
        wrestler_set_state(blocker, state::StrikeCounterAttacker);  // 0x51 (state_51_strike_counter_attacker)
        wrestler_set_state(att, state::StrikeCounterDefender);     // 0x52 (state_52_strike_counter_defender)
    }
    return 1;
}

// N64 0x800CBB88: sets w's side flags toward o (it does not turn).
// - Clears flags_hi 0x20 and flags_lo 0x800000 (BACK_HIT).
// - Sets BACK_HIT when the angle from w's facing to the line from w's joint 1 to o's is 1024 (90 degrees)
//   or more.
// - Sets flags_hi 0x20 when that angle is negative.
void hit_side_check(Wrestler *w, Wrestler *o) {
    // The original ANDs the 64-bit pair with ~0x20:~0x800000.
    w->flags_hi &= ~(u32)flags_hi::CounterClockwise;
    w->flags_lo &= ~(u32)flags_lo::FromBehind;  // BACK_HIT
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;  // sp+48: the angle from w to o
    } toward;       // sp+36: vec_xz_dist_angle's out record
    vec_xz_dist_angle(&w->point_120, &o->point_120, &toward);
    s32 apart = abs_i(angle_diff(w->facing, toward.angle));  // sp+52
    if (apart >= 1024)
        w->flags_lo |= flags_lo::FromBehind;  // BACK_HIT (the original ORs the 64-bit pair; flags_hi unchanged)
    apart = angle_diff(w->facing, toward.angle);
    if (apart < 0)
        w->flags_hi |= flags_hi::CounterClockwise;  // the original also ORs 0 into flags_lo
}

// N64 0x800CC204: keeps a striking wrestler inside its area, by state; outside the strike's window (anim_frame
// past the anim player's hit_end byte) with the wider scale 4.0 and joints 0xFFFFE, else 2.0 with joints 14.
// - flags_lo 0x10 (LOC_FLOOR): g_cur_wrestler with 2.0, joints 0xFFFFE.
// - States 7, 0x1E-0x20, 0x23, 0x4E, 0x4F: 4.0 / 0xFFFFE past hit_end, else 2.0 / 14.
// - State 0x15: 2.0 / 14 past hit_end only.
// - States 0x1D, 0x21, 0x22: g_cur_wrestler with 2.0 / 14.
void strike_keep_in_bounds(Wrestler *w) {
    // The original tests the 64-bit flags_hi:flags_lo against 0x10 (flags_hi & 0 is never set).
    if (w->flags_lo & flags_lo::OnFloor) {  // LOC_FLOOR
        keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0xFFFFE);  // g_cur_wrestler2, not w
        return;
    }
    switch (w->state) {
    case state::RunningShoulderBlock:              // 0x07
    case state::StrongStrike:                      // 0x1E
    case state::StrikeAtRunner:    // 0x1F
    case state::GetUpAttack:                       // 0x20
    case state::WeaponGroundAttack:                // 0x23
    case state::BareHandedGroundAttack:            // 0x4E
    case state::RunningGroundAttack:               // 0x4F
        if ((s32)w->anim_player[ap::HitEnd] < (s32)w->anim_frame)  // AnimPlayer.hit_end (lbu) < anim_frame (lh)
            keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        else
            keep_in_bounds_self(w, 2.0f, 0, 14);
        break;
    case state::CornerReboundStrike:  // 0x15
        if ((s32)w->anim_player[ap::HitEnd] < (s32)w->anim_frame)  // AnimPlayer.hit_end
            keep_in_bounds_self(w, 2.0f, 0, 14);
        break;
    case state::Strike:            // 0x1D
    case state::WeaponSwingLight:  // 0x21
    case state::WeaponSwingHard:   // 0x22
        keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 14);  // g_cur_wrestler2, not w
        break;
    default:
        break;
    }
}

// N64 0x800CE4FC: body of state 0x24, the reaction to a hit: picks the reaction animation from the hit flags
// (+0x28) and the attacker's move (g_cur_rec_c, the record of pair_other), then slides into the ropes or the
// corner when pushed into them, and settles at the animation's end.
// - Step 0: unless hit_flags 0x4000000, apply_damage(attacker, attacker, w).
// - With hit_flags 0x400 (a dive), by the attacker's move_num: 166/170/175-178/180 set 0x8000 and 0x1000000
//   (attacker's move flags 0x80, animation 3312) or 0x800000 (3303); 167-169/171/179 set 0x804000 (3286);
//   172/173 set 0x1008000 (3312); 174/181/182 nothing. Then to the end of the step.
// - Otherwise, the animation by the hit_flags bits, in this order (later ones win):
//   - 0x2000: the attacker's move_params[15] (0-5: 3276 3278 3280 3282 3323 3284).
//   - 0x4000: 3286 / 3288 / 3290 by 0x800000 / 0x1000000 / 0x2000000.
//   - 0x8000: 3297 / 3299 / 3301 by the same bits, + 6 under 192 effective health.
//   - 0x10000: move_params[21] + 3309. 0x20000: 3006. 0x40000: 3004.
// - Then with 0x480000: the side's facing (g_facing_quadrant_angles by ring_zone), 3380 with 0x80000, 3389
//   and count_timer = escape_time with 0x400000, mode 2.
// - Then with 0x300000: state 0x56 at once.
// - End of step 0: + 1 with 0x800 when no 0x4F0000 bit; unless 0x480000, the animation in mode 3; next step.
// - Step 1, unless 0x60000: kept in bounds (2.0, joints 0xFFFFE). Pushed off a side while in the ring
//   (flags_lo 0x4):
//   - with 0x4000 under frame 11, 0x8000 under 5 or 0x10000 under 5 and ropes ahead: state 0x56 at once;
//   - with 0x4000 and a corner ahead (nearest_corner) within 768 of the facing: dir = it, flags_hi
//     0x100000, state 0x13 at once.
// - Step 1, at the animation's end: its last frame, wrestler_settle_pose.
void state_24_knocked_down_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {  // lh
    case 0: {
        // ? sp+46 (the animation) is not set on every path (a dive with move 174/181/182 or outside 166-182,
        // or no animation bit); the original then plays whatever the stack held. 0 stands in for it.
        s16 anim = 0;
        if (!(g_cur_wrestler->hit_flags & hit_flags::NoDamage))  // no damage
            apply_damage(g_cur_rec_c, g_cur_rec_c, g_cur_wrestler);
        if (g_cur_wrestler->hit_flags & hit_flags::Dive) {  // hit by a dive
            // lh move_num - 166, below 17 unsigned (jump table 0x800E8C68).
            switch (g_cur_rec_c->move_num) {
            case 166: case 170: case 175: case 176: case 177: case 178: case 180:
                g_cur_wrestler->hit_flags |= hit_flags::KnockedDown;
                if (g_cur_rec_c->move & move_flags::DiveReaction2) {  // the attacker's move flags (+0x398) 0x80
                    g_cur_wrestler->hit_flags |= hit_flags::Reaction2;
                    anim = 3312;
                } else {
                    g_cur_wrestler->hit_flags |= hit_flags::Reaction01;
                    anim = 3303;
                }
                break;
            case 167: case 168: case 169: case 171: case 179:
                g_cur_wrestler->hit_flags |= (hit_flags::Reaction01 | hit_flags::KnockedBack);
                anim = 3286;
                break;
            case 172: case 173:
                g_cur_wrestler->hit_flags |= (hit_flags::Reaction2 | hit_flags::KnockedDown);
                anim = 3312;
                break;
            default:  // 174, 181, 182 and the rest: nothing
                break;
            }
        } else {
            if (g_cur_wrestler->hit_flags & hit_flags::MoveReaction) {
                // The attacker's move_params[15] (+0x387, lbu); below 6 (jump table 0x800E8CAC).
                switch (g_cur_rec_c->move_params[0x0F]) {
                case 0: anim = 3276; break;
                case 1: anim = 3278; break;
                case 2: anim = 3280; break;
                case 3: anim = 3282; break;
                case 4: anim = 3323; break;
                case 5: anim = 3284; break;
                default: break;
                }
            }
            if (g_cur_wrestler->hit_flags & hit_flags::KnockedBack) {
                if (g_cur_wrestler->hit_flags & hit_flags::Reaction01)
                    anim = 3286;
                if (g_cur_wrestler->hit_flags & hit_flags::Reaction2)
                    anim = 3288;
                if (g_cur_wrestler->hit_flags & hit_flags::Reaction3)
                    anim = 3290;
            }
            if (g_cur_wrestler->hit_flags & hit_flags::KnockedDown) {
                if (g_cur_wrestler->hit_flags & hit_flags::Reaction01)
                    anim = 3297;
                if (g_cur_wrestler->hit_flags & hit_flags::Reaction2)
                    anim = 3299;
                if (g_cur_wrestler->hit_flags & hit_flags::Reaction3)
                    anim = 3301;
                if (wrestler_health_eff(g_cur_wrestler) < 192)  // hurt: the weaker version
                    anim = (s16)(anim + 6);
            }
            if (g_cur_wrestler->hit_flags & hit_flags::RunningStrikeFront)
                anim = (s16)((s8)g_cur_rec_c->move_params[0x15] + 3309);  // +0x38D, lb
            if (g_cur_wrestler->hit_flags & hit_flags::CornerRunHit)
                anim = 3006;
            if (g_cur_wrestler->hit_flags & hit_flags::CornerKnockdown)
                anim = 3004;
            if (g_cur_wrestler->hit_flags & 0x480000) {
                // Face the side's inward angle (ring_zone, lh).
                g_cur_wrestler->facing =
                    mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)g_cur_wrestler->ring_zone);
                if (g_cur_wrestler->hit_flags & hit_flags::ApronFall)
                    anim = 3380;
                if (g_cur_wrestler->hit_flags & 0x400000) {
                    anim = 3389;
                    g_cur_wrestler->count_timer = escape_time(g_cur_wrestler, nullptr, 0);  // sh +0x14
                }
                wrestler_set_anim(g_cur_wrestler, anim, 2);
            }
            if (g_cur_wrestler->hit_flags & (hit_flags::OffApron | hit_flags::OffApronByRunner)) {
                wrestler_set_state_now(g_cur_wrestler, state::KnockedOverTopRope);  // 0x56
                return;
            }
        }
        if (!(g_cur_wrestler->hit_flags & 0x4F0000) && (g_cur_wrestler->hit_flags & hit_flags::FromBehind))  // from behind
            anim = (s16)(anim + 1);
        if (!(g_cur_wrestler->hit_flags & 0x480000))
            wrestler_set_anim(g_cur_wrestler, anim, 3);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 1:
        if (!(g_cur_wrestler->hit_flags & (hit_flags::CornerRunHit | hit_flags::CornerKnockdown))) {
            u16 sides = (u16)keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 0x000FFFFE);  // sh, read back lhu
            if (sides != 0) {
                // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
                if (g_cur_wrestler->flags_lo & flags_lo::InRing) {  // in the ring
                    if (g_cur_wrestler->hit_flags & (hit_flags::KnockedBack | hit_flags::KnockedDown |
                                                     hit_flags::RunningStrikeFront)) {
                        bool early = false;
                        if ((g_cur_wrestler->hit_flags & hit_flags::KnockedBack) && g_cur_wrestler->anim_frame < 11)
                            early = true;
                        else if ((g_cur_wrestler->hit_flags & hit_flags::KnockedDown) && g_cur_wrestler->anim_frame < 5)
                            early = true;
                        else if ((g_cur_wrestler->hit_flags & hit_flags::RunningStrikeFront) && g_cur_wrestler->anim_frame < 5)
                            early = true;
                        if (early && knockdown_dir_from_zone(g_cur_wrestler, sides) != 0) {
                            wrestler_set_state_now(g_cur_wrestler, state::KnockedOverTopRope);  // 0x56
                            return;
                        }
                    }
                    if (g_cur_wrestler->hit_flags & hit_flags::KnockedBack) {
                        s16 corner = nearest_corner(g_cur_wrestler, nullptr, 0);  // sp+44
                        if (corner != -1) {
                            // 0x800E7060: s32 per corner, the corner's direction.
                            s32 facing_diff = angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)corner),
                                                         g_cur_wrestler->facing);
                            s32 apart = abs_i(facing_diff);  // sp+36
                            if (apart < 768) {
                                g_cur_wrestler->dir = corner;
                                g_cur_wrestler->flags_hi |= flags_hi::HitIntoCorner;  // the original also ORs 0 into flags_lo
                                wrestler_set_state_now(g_cur_wrestler, state::SlumpedInCorner);  // 0x13
                                return;
                            }
                        }
                    }
                }
            }
        }
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        return;
    default:
        return;
    }
}

// N64 0x800D31C0: one frame of a hold's turn: `w` and `o` (the two in the hold) are pushed together toward
// the side w is nearest, and with d-pad right / left both turn about o. The speed is weighted by the two
// wrestlers' header byte 0x0F (strength?): ratio = max(1, w's - o's + 1) / 2 + 1; the push is ratio * 0.8,
// the turn ratio * 9 (1/4096 turns).
// - Side by the larger of |pos.x| and |pos.z| (x wins ties): x < 0 side 3, else 1; z < 0 side 2, else 0.
//   Side 0: +z, 1: +x, 2: -z, 3: -x.
// - Both wrestlers translated by the push.
// - Turn: + with d-pad right (0x100), - with d-pad left (0x200, wins). When turning: both facings + turn,
//   w's x / z put at its offset from o turned by the angle.
void ground_hold_crawl(Wrestler *w, Wrestler *o, u16 held) {
    // The header byte +0x0F of each wrestler's attrs record (lb).
    f32 ratio = (f32)((s32)mem_s8(w->attrs + 0x0F) - (s32)mem_s8(o->attrs + 0x0F) + 1);  // sp+52
    if ((f64)ratio <= 1.0)
        ratio = 1.0f;
    ratio = (f32)((f64)ratio / 2.0 + 1.0);
    f32 speed = (f32)((f64)ratio * 0.8);  // f64 0.8 at 0x800E8D38; sp+56
    // cvt.w.s with the rounding mode set to toward zero, as a C cast.
    s32 turn_full = (s32)(ratio * 9.0f);  // sp+60
    s16 side;                             // sp+70
    f32 abs_x = absf(w->pos.x);
    if (absf(w->pos.z) <= abs_x) {
        if (w->pos.x < 0.0f)
            side = 3;
        else
            side = 1;
    } else {
        if (w->pos.z < 0.0f)
            side = 2;
        else
            side = 0;
    }
    // sp+72: the push (x, y, z), then vec_xz_dist_angle's 16-byte record {dx, distance, dz, angle} and the
    // turned point. ? y (sp+76) is never set before wrestler_translate, which reads only x and z.
    struct {
        Vec3 v;
        s32 angle;  // sp+84
    } step;
    step.v.z = 0.0f;
    step.v.x = 0.0f;
    switch (side) {
    case 0: step.v.z = speed; break;
    case 1: step.v.x = speed; break;
    case 2: step.v.z = -speed; break;
    case 3: step.v.x = -speed; break;
    }
    wrestler_translate(w, &step.v);
    wrestler_translate(o, &step.v);
    s32 turn = 0;  // sp+64
    if (held & btn::DRight)  // d-pad right
        turn = turn_full;
    if (held & btn::DLeft)  // d-pad left
        turn = -turn_full;
    if (turn != 0) {
        w->facing = angle_add(w->facing, turn);
        o->facing = angle_add(o->facing, turn);
        // w's offset from o (radius 0: only the record is wanted; the result is not used).
        xz_within(&o->pos, &w->pos, 0.0f, &step);
        point_at_offset(&o->pos, &step.v, turn, &step.v);
        w->pos.x = step.v.x;
        w->pos.z = step.v.z;
    }
}

// N64 0x800D8028: every frame, for each of the four weapon objects (32 bytes at g_weapons): weapon_model_set
// with its index, byte +2 (the holder), byte +1 and its record from +4.
void weapons_update_models() {
    for (s16 i = 0; i < 4; i++) {
        u32 rec = A_OBJECTS + (u32)((s32)i << 5);
        weapon_model_set(i, mem_s8(rec + 2), mem_s8(rec + 1), rec + 4);
    }
}

// N64 0x800D8094: when w holds a weapon (flags_hi 0x2000), drops it.
// - Clears flags_hi 0x6000.
// - Frees the weapon from its holder (byte +2 = -1) and updates its model.
// - Copies the 28-byte hand record of that weapon (0x800EBD40 + weapon * 92 + 4) into the weapon from +4.
// - Sets its byte +3 bit 0x1 (falling).
void weapon_drop(Wrestler *w) {
    // The flag pair is tested as one 64-bit mask; its flags_lo half is 0.
    if (!(w->flags_hi & flags_hi::HoldingWeapon))  // holding a weapon
        return;
    w->flags_hi &= (u32)~(flags_hi::HoldingWeapon | flags_hi::OneHandedWeapon);  // flags_lo ANDed with -1, unchanged
    // 0x800F1CA0: s8 per slot, the weapon each wrestler holds (g_weapon_held).
    s8 weapon = mem_s8(A_HELD_OBJECT + (u32)(s32)w->slot);  // sp+31
    mem_w8(A_OBJECTS + (u32)((s32)weapon << 5) + 2, (u8)-1);  // no holder
    {
        u32 rec = A_OBJECTS + (u32)((s32)weapon << 5);
        weapon_model_set(weapon, mem_s8(rec + 2), mem_s8(rec + 1), rec + 4);
    }
    // 0x800EBD40: 92-byte records per weapon; 7 words from +4 copied to the weapon's +4.
    u32 from = A_OBJ_MODELS + (u32)((s32)weapon * 92) + 4;
    u32 to = A_OBJECTS + (u32)((s32)weapon << 5) + 4;
    for (u32 k = 0; k < 28; k += 4)
        mem_w32(to + k, mem_u32(from + k));
    u32 rec = A_OBJECTS + (u32)((s32)weapon << 5);
    mem_w8(rec + 3, (u8)(mem_u8(rec + 3) | object_flags::Falling));  // lbu: falling
}

// N64 0x800D8980: a free weapon slot (byte +0 of the record is -1), the first one, but only when more weapon
// slots are free than 4 minus the number of wrestlers in the match (roster_id != -1); else -1.
s8 weapon_alloc() {
    s16 wrestler_count = 0;  // sp+6
    for (s16 i = 0; i < 4; i++) {  // sp+0
        if (g_wrestlers[i].roster_id != -1)
            wrestler_count = (s16)(wrestler_count + 1);
    }
    s16 free_count = 0;   // sp+4
    s16 first_free = -1;  // sp+2
    for (s16 i = 0; i < 4; i++) {
        if (mem_s8(A_OBJECTS + (u32)((s32)i << 5)) == -1) {  // lb +0
            free_count = (s16)(free_count + 1);
            if (first_free == -1)
                first_free = i;
        }
    }
    if (4 - wrestler_count < free_count)
        return (s8)first_free;  // lb of the halfword's low byte
    return -1;
}

// N64 0x800DA380: for the HUD: the strike combo hits left (0x800F1CB8[slot]) of the wrestler in `slot` when
// its header traits (attrs +0x1C) have bit 0 and it is in state 0x44 (the strike combo); else -1.
s32 strike_combo_hits_left(s16 slot) {
    if ((u32)slot >= 4) WT_UNDECOMPILED("slot out of range");  // the original does not check
    if (!(mem_u32(g_wrestlers[slot].attrs + 0x1C) & 0x1))  // header traits bit 0
        return -1;
    if (g_wrestlers[slot].state != state::StrikeExchangeAttacker)  // 0x44
        return -1;
    return mem_s16(A_COMBO_HITS_LEFT + (u32)((s32)slot * 2));  // the combo's hits left
}

// N64 0x800DBA6C: body of state 0x65, lifted from behind (the defender of the 0x64 / 0x65 pair; the lifter
// 0x64 is g_cur_opponent).
// - Step 0: with the lifter's flags78 0x2000: 3375 (mode 2), slide over 4 frames to 73 in front of the
//   lifter (turned by its facing), turn_step = a quarter of the facing difference, the pose moved onto
//   point_120, count_timer 0, next step and on into it. Without it: 3395 (mode 0), step 2.
// - Step 1: flags_hi 0x4; 4 frames: step_vec and turn_step applied, count_timer + 1; then next step.
// - Step 2: flags_hi 0x4; at the animation's end 3377 (lifter flags78 0x2000) or 3397 (mode 0), escape =
//   escape_time kind 5 (1.5 times with the lifter's flags78 0x2), mash_count reset, next step.
// - Step 3: flags_hi 0x800; lifter no longer in 0x64: next step. Else its state_flags 0x4: flags_lo
//   0x1000000 and next step; else recover_tick breaks out (escape 0 with g_cur_far, else the lifter's
//   state_flags 0x2). Without the lifter's flags78 0x2000 kept in bounds against it.
// - Step 4: 3379 (lifter flags78 0x2000), else 3399 (lifter in 0x64 with state_flags 0x1) / 3401, mode 0,
//   next step and on into step 5.
// - Step 5: flags_hi 0x4, kept in bounds; at the animation's end its last frame and state 0x27.
void state_65_rear_lift_defender_body() {
    switch ((u16)g_cur_wrestler->state_step) {  // lhu, below 6 (jump table 0x800E9058)
    case 0:
        if (g_cur_opponent->flags78 & flags78::FromApron) {  // the lift started from the apron
            wrestler_set_anim(g_cur_wrestler, 3375, 2);
            // ? The offset's y (sp+48) and the target's y (sp+32) are never set: point_at_offset and
            // wrestler_slide_to read only x and z.
            Vec3 offset;  // sp+44
            offset.x = 0.0f;
            offset.z = 73.0f;
            Vec3 target;  // sp+28
            point_at_offset(&g_cur_opponent->pos, &offset, g_cur_opponent->facing, &target);
            wrestler_slide_to(g_cur_wrestler, &target, 4);
            g_cur_wrestler->turn_step = angle_diff(g_cur_opponent->facing, g_cur_wrestler->facing) / 4;
            vec_sub(&g_cur_wrestler->pos, &g_cur_wrestler->point_120, &offset);  // point_120 - pos
            wrestler_translate(g_cur_wrestler, &offset);
            g_cur_wrestler->count_timer = 0;  // +0x14: the frames of the slide
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        } else {
            wrestler_set_anim(g_cur_wrestler, 3395, 0);
            g_cur_wrestler->state_step = 2;
            return;
        }
        [[fallthrough]];
    case 1:
        g_cur_wrestler->flags_hi |= flags_hi::Busy;  // the original also ORs 0 into flags_lo
        if (g_cur_wrestler->count_timer >= 4) {
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
            return;
        }
        wrestler_translate(g_cur_wrestler, &g_cur_wrestler->step_vec);
        g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);
        g_cur_wrestler->count_timer = (s16)(g_cur_wrestler->count_timer + 1);
        return;
    case 2: {
        g_cur_wrestler->flags_hi |= flags_hi::Busy;  // the original also ORs 0 into flags_lo
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        s16 anim;  // sp+62
        if (g_cur_opponent->flags78 & flags78::FromApron)
            anim = 3377;
        else
            anim = 3397;
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        g_cur_wrestler->escape = escape_time(g_cur_wrestler, g_cur_opponent, 5);
        if (g_cur_opponent->flags78 & flags78::Strong) {  // a strong grapple
            Wrestler *w = g_cur_wrestler;
            w->escape = (s16)(w->escape + w->escape / 2);
        }
        mash_count(g_cur_wrestler, 0, 0);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 3:
        g_cur_wrestler->flags_hi |= flags_hi::InHold;  // the original also ORs 0 into flags_lo
        if (g_cur_opponent->state != state::RearLiftAttacker) {  // 0x64: the lifter let go
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
            return;
        }
        if (g_cur_opponent->state_flags & 0x4) {  // lhu
            g_cur_wrestler->flags_lo |= flags_lo::RunAgain;  // rerun the new state now
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        } else if (recover_tick(g_cur_wrestler, g_cur_pressed) != 0) {
            if (g_cur_far != 0)
                g_cur_wrestler->escape = 0;
            else
                g_cur_opponent->state_flags |= 0x2;  // broke out
        }
        if (!(g_cur_opponent->flags78 & flags78::FromApron))
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 2.0f, 2);
        return;
    case 4: {
        s16 anim;  // sp+62
        if (g_cur_opponent->flags78 & flags78::FromApron)
            anim = 3379;
        else if (g_cur_opponent->state != state::RearLiftAttacker)  // 0x64
            anim = 3401;
        else if (g_cur_opponent->state_flags & 0x1)  // lhu
            anim = 3399;
        else
            anim = 3401;
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    }
    case 5:
        g_cur_wrestler->flags_hi |= flags_hi::Busy;  // the original also ORs 0 into flags_lo
        keep_in_bounds_self(g_cur_wrestler, 2.0f, 0, 2);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        return;
    default:
        return;
    }
}

// N64 0x800DD5E8: the time spent out of place: while flags_hi 0x10000 (OutOfPlace, an illegal tag man out
// of his zone; not lying), the slot's counter (0x800F1D40[slot]) goes up and from 211 sets flags_hi 0x20000;
// otherwise flags_hi 0x20000 is cleared and the counter reset.
void lying_timer(Wrestler *w) {
    // The flag pair is tested as one 64-bit mask; its flags_lo half is 0.
    if (w->flags_hi & flags_hi::OutOfPlace) {
        // 0x800F1D40: s16 per slot, frames out of place.
        u32 counter_addr = 0x800F1D40u + (u32)((s32)w->slot * 2);
        mem_w16(counter_addr, (u16)(mem_s16(counter_addr) + 1));
        if (mem_s16(0x800F1D40u + (u32)((s32)w->slot * 2)) >= 211)
            w->flags_hi |= flags_hi::OutOfPlaceTooLong;  // the original also ORs 0 into flags_lo
        return;
    }
    w->flags_hi &= ~(u32)flags_hi::OutOfPlaceTooLong;  // flags_lo ANDed with -1 (unchanged)
    mem_w16(0x800F1D40u + (u32)((s32)w->slot * 2), 0);
}

// N64 0x800DD74C: at the match start, g_tag_in_health[i] = each wrestler's health.
void tag_in_health_init() {
    for (s16 i = 0; i < 4; i++)
        mem_w16(A_TAG_HEALTH + (u32)((s32)i * 2), (u16)g_wrestlers[i].health);
}

// N64 0x800DD970: C-up on the apron (or from the turnbuckle): the partner climbs in (state 0x55) when
// wrestler_may_act lets it, and on a save (tag match, tagging required, not legal, its partner's flags_hi
// 0x800) re-targets the opponent tied up with its partner; otherwise, standing at its own corner, it reaches
// for the tag (0x73); from any other state, facing its own corner (dir 0 for team A, 2 for team B), straight
// to 0x73 step 2. Returns 1 when it changed state, 0 when not.
// - Standing (0x01) and wrestler_may_act: state 0x55 now; then, tag match (match type 0x200) without rule 0x40,
//   not LEGAL (flags_lo 2), partner_flags[0] (the partner's flags_hi) 0x800, the partner (slot ^ 1) present:
//   partner in 0x31 / 0x35 / 0x37 / 0x64 / 0x66: opponent = slot ^ 2, or else slot ^ 3, whichever is present
//   and not LEGAL; partner in 0x32 / 0x36 / 0x38 / 0x65 / 0x67: the same with LEGAL. Returns 1.
// - Standing and not allowed: on_own_corner -> state 0x73 now, 1; else 0.
// - Not standing: tag match, not LEGAL, facing its corner -> state 0x73 now with state_step 2, 1; else 0.
s32 apron_enter_try(Wrestler *w) {
    s8 other;  // sp+39
    if (w->state == state::Standing) {  // 0x01
        if (wrestler_may_act(w)) {
            wrestler_set_state_now(w, state::ClimbOnto);  // 0x55: climb in
            // flags_hi & 0 / flags_lo & 2: the 64-bit flag pair tested as two words; flags_lo 2 = LEGAL.
            // partner_flags[0] & 0x800 / partner_flags[1] & 0: the partner's flags pair; flags_hi 0x800 = pinning /
            // holding (the save, tag_team.md).
            if ((mem_u16(A_MATCH_TYPE) & match_type::Tag) && !(mem_u16(A_MATCH_RULES) & match_rules::NoTag) &&  // two teams; tagging needed
                !((w->flags_hi & 0u) != 0 || (w->flags_lo & flags_lo::Legal) != 0) &&
                ((w->partner_flags[0] & flags_hi::InHold) != 0 || (w->partner_flags[1] & 0u) != 0)) {
                other = (s8)(w->slot ^ 1);  // the tag partner
                if ((u32)(s32)other >= 4) WT_UNDECOMPILED("apron_enter_try: partner slot out of range");  // not checked
                if (g_wrestlers[other].roster_id != -1) {
                    switch (g_wrestlers[other].state) {
                    case 49:   // 0x31 pin, attacker
                    case 53:   // 0x35 ground hold, attacker
                    case 55:   // 0x37 pin from a move, attacker
                    case 100:  // 0x64 rear lift, attacker
                    case 102:  // 0x66 carry, attacker
                        // the partner is on top: an opponent present and not LEGAL
                        other = (s8)(w->slot ^ 2);
                        if ((u32)(s32)other >= 4) WT_UNDECOMPILED("apron_enter_try: opponent slot out of range");  // not checked
                        if (g_wrestlers[other].roster_id != -1 &&
                            !((g_wrestlers[other].flags_hi & 0u) != 0 || (g_wrestlers[other].flags_lo & flags_lo::Legal) != 0)) {
                            w->opponent = other;
                            break;
                        }
                        other = (s8)(other ^ 1);
                        if ((u32)(s32)other >= 4) WT_UNDECOMPILED("apron_enter_try: opponent slot out of range");  // not checked
                        if (g_wrestlers[other].roster_id != -1 &&
                            !((g_wrestlers[other].flags_hi & 0u) != 0 || (g_wrestlers[other].flags_lo & flags_lo::Legal) != 0)) {
                            w->opponent = other;
                            break;
                        }
                        break;
                    case 50:   // 0x32 pin, defender
                    case 54:   // 0x36 ground hold, defender
                    case 56:   // 0x38 pin from a move, defender
                    case 101:  // 0x65 rear lift, defender
                    case 103:  // 0x67 carry, defender
                        // the partner is underneath: an opponent present and LEGAL
                        other = (s8)(w->slot ^ 2);
                        if ((u32)(s32)other >= 4) WT_UNDECOMPILED("apron_enter_try: opponent slot out of range");  // not checked
                        if (g_wrestlers[other].roster_id != -1 &&
                            ((g_wrestlers[other].flags_hi & 0u) != 0 || (g_wrestlers[other].flags_lo & flags_lo::Legal) != 0)) {
                            w->opponent = other;
                            break;
                        }
                        other = (s8)(other ^ 1);
                        if ((u32)(s32)other >= 4) WT_UNDECOMPILED("apron_enter_try: opponent slot out of range");  // not checked
                        if (g_wrestlers[other].roster_id != -1 &&
                            ((g_wrestlers[other].flags_hi & 0u) != 0 || (g_wrestlers[other].flags_lo & flags_lo::Legal) != 0)) {
                            w->opponent = other;
                            break;
                        }
                        break;
                    default:
                        break;
                    }
                }
            }
            return 1;
        }
        if (on_own_corner(w)) {
            wrestler_set_state_now(w, state::ApronPartnerWaiting);  // 0x73: reach for the tag
            return 1;
        }
        return 0;
    }
    // flags_lo Legal and TeamA (each tested with flags_hi & 0 as the 64-bit pair).
    if ((mem_u16(A_MATCH_TYPE) & match_type::Tag) && !((w->flags_hi & 0u) != 0 || (w->flags_lo & flags_lo::Legal) != 0)) {
        if ((((w->flags_hi & 0u) != 0 || (w->flags_lo & flags_lo::TeamA) != 0) && w->dir == 0) ||
            (!((w->flags_hi & 0u) != 0 || (w->flags_lo & flags_lo::TeamA) != 0) && w->dir == 2)) {
            wrestler_set_state_now(w, state::ApronPartnerWaiting);  // 0x73
            w->state_step = 2;
            return 1;
        }
        return 0;
    }
    return 0;
}

// N64 0x800DDE78: whether the wrestler (flags_lo 0x8, on the apron) stands at its team's corner: joint 1 (pelvis)
// x and z both above 20 for team A (flags_lo 0x20000000), both below -20 for team B. Returns 1 or 0.
s32 on_own_corner(Wrestler *w) {
    // flags_hi & 0 / flags_lo & OnApron: the 64-bit flag pair tested as two words.
    if (!((w->flags_hi & 0u) != 0 || (w->flags_lo & flags_lo::OnApron) != 0))
        return 0;
    if ((w->flags_hi & 0u) != 0 || (w->flags_lo & flags_lo::TeamA) != 0) {  // team A
        // f64 20.0 (0x4034000000000000, built in registers); the f32 widened (cvt.d.s)
        if (20.0 < (f64)w->point_120.x && 20.0 < (f64)w->point_120.z)
            return 1;
        return 0;
    }
    // f64 -20.0 (0xC034000000000000, built in registers)
    if ((f64)w->point_120.x < -20.0 && (f64)w->point_120.z < -20.0)
        return 1;
    return 0;
}

// N64 0x800DF244: ai_set_mode, then flags_lo 0x1000000 (rerun the new state now) on the CPU's own wrestler, so
// the mode's input is acted on this frame.
// (Revenge's ai_set_mode_now (0x800AD98C): a missed pairing; there ai_set_mode is inlined and the bit is
// 0x10000000.)
void ai_set_mode_now(s16 mode) {
    ai_set_mode(mode);
    // A 64-bit OR of (flags_hi, flags_lo) with (0, 0x1000000): flags_hi is written back unchanged.
    g_ai_self->flags_lo = g_ai_self->flags_lo | flags_lo::RunAgain;  // rerun the new state now
    g_ai_self->flags_hi = g_ai_self->flags_hi;
}

// N64 0x800E2E80: the counter wait for AI modes 28 / 29.
// - Opponent in state 0x3D (grapple attempt): the frames until its anim player byte +0x360
//   (anim_player[ap::HitStart]) less one, or 0 when a chance_check of skill x 0.8 fails.
// - Any other opponent state: 0.
// - Never below 0.
// (Revenge's ai_evade_timer (0x800B10B8): a missed pairing. Differences:
// - the roll is skill x 0.8 (f64, truncated) where Revenge rolls the plain skill, and it is made after the
//   frames are worked out;
// - anim_frame is read with lh (Revenge reads it u16).)
s16 ai_evade_timer() {
    s16 wait;  // sp+30
    if (g_ai_opp->state == state::GrappleAttempt) {  // 0x3D
        // anim_player[ap::HitStart] (+0x360, lbu): the start of the attack window; anim_frame read with lh
        wait = (s16)((s32)g_ai_opp->anim_player[ap::HitStart] - (s32)g_ai_opp->anim_frame - 1);
        // f64 0.8 at 0x800E9338; the product is truncated toward zero (cvt.w.d under round-to-zero)
        if (chance_check((s16)(s32)((f64)g_ai_cur_block->skill * 0.8)) == 0)
            wait = 0;
    } else {
        wait = 0;
    }
    if (wait < 0)
        wait = 0;
    return wait;
}

// N64 0x800E5330: AI mode 46: while the CPU whips (state 0x0A) it goes on to mode 8 (whip follow-up) at step 1;
// in state 0x0B it waits; any other state: mode 0.
void ai_mode_46_whip_wait() {
    s16 own_state = g_ai_self->state;
    if (own_state == state::IrishWhipAttacker) {  // 0x0A
        ai_set_mode(ai_mode::WhipFollowUp);  // 8
        g_ai_cur_block->step = 1;
        return;
    }
    if (own_state == state::IrishWhipRunner)  // 0x0B: wait
        return;
    ai_set_mode(ai_mode::Think);  // mode 0
}

// N64 0x800E53BC: AI mode 47: a run with A held, ending in a running move off the side (state 0x57) or, after
// the rope rebound, a running R / L+R move or a taunt.
// - Step 0: hold C-down (run); step 1.
// - Step 1: running (0x03): hold A; in state 0x57: step 2; rebound (0x04): step 3; else mode 0.
// - Step 2: state 0x57: wait; else mode 0.
// - Step 3: running (0x03): hold and press L + R (0x30); rebound (0x04) or taunt (0x16): wait; 0x06 or 0x27:
//   stick[0] = 80; else mode 0.
void ai_mode_47_go_outside() {
    s16 step = g_ai_cur_block->step;
    if (step == 0) {
        g_ai_cur_block->held = btn::CDown;  // 4: run
        g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        return;
    }
    if (step == 1) {
        s16 own_state = g_ai_self->state;
        if (own_state == state::Running) {  // 3
            g_ai_cur_block->held = btn::A;  // 0x8000
        } else if (own_state == state::RunningMoveOffTheSide) {  // 0x57 (87)
            g_ai_cur_block->step = (s16)(g_ai_cur_block->step + 1);
        } else if (own_state == state::RunningRopeRebound) {  // 4
            g_ai_cur_block->step = 3;
        } else {
            ai_set_mode(ai_mode::Think);  // mode 0
        }
        return;
    }
    if (step == 2) {
        if (g_ai_self->state != state::RunningMoveOffTheSide)  // 0x57 (87)
            ai_set_mode(ai_mode::Think);  // mode 0
        return;
    }
    if (step != 3)
        return;
    // jump table 0x800E9360 on state - 3
    switch (g_ai_self->state) {
    case 3:  // running
        g_ai_cur_block->held = btn::L | btn::R;     // 48
        g_ai_cur_block->pressed = btn::L | btn::R;  // 48
        break;
    case 4:   // rope rebound
    case 22:  // 0x16 taunt
        break;
    case 6:   // 0x06 running R-button move
    case 39:  // 0x27 settle after an animation
        g_ai_cur_block->stick[0] = 80;  // sb +0x0C
        break;
    default:
        ai_set_mode(ai_mode::Think);  // mode 0
        break;
    }
}

// N64 0x800E55E8: the d-pad bits pointing from the CPU to its opponent: dir8_to between the two joint-1
// points, through the u16 table at 0x800E7090 (8 entries).
u16 ai_steer() {
    s16 dir = dir8_to(&g_ai_self->point_120, &g_ai_opp->point_120);  // sp+30
    return mem_u16(A_DIR8_BUTTONS + (u32)((s32)dir * 2));  // d-pad bits per eight-way direction
}

// N64 0x800E5644: on the floor: the d-pad bits toward the opponent by axis: left / right when the x difference
// (opponent - self, joint 1) is over 12 in size, down / up when the z difference is.
u16 ai_steer_axis() {
    u16 buttons = 0;  // sp+30
    f32 delta;        // sp+24
    delta = g_ai_opp->point_120.x - g_ai_self->point_120.x;
    if (12.0 < (f64)absf(delta)) {  // f64 0x4028000000000000, built in registers
        if (delta < 0.0f)
            buttons = (u16)(buttons | btn::DLeft);   // 0x200
        else
            buttons = (u16)(buttons | btn::DRight);  // 0x100
    }
    delta = g_ai_opp->point_120.z - g_ai_self->point_120.z;
    if (12.0 < (f64)absf(delta)) {
        if (delta < 0.0f)
            buttons = (u16)(buttons | btn::DDown);  // 0x400
        else
            buttons = (u16)(buttons | btn::DUp);    // 0x800
    }
    return buttons;
}

// N64 0x800E57A0: state 0x00 (match start), the body: the entrance pose (move slot 146) until the bell, then
// standing, or the apron for the illegal tag partner.
// - Every frame: flags_hi 0x400000 (the AI skips its mode).
// - Step 0: wrestler_anim_invalidate; step 1, and on into step 1 the same frame.
// - Step 1: move slot 146 (entrance pose) and its animation (mode 3); step 2.
// - Step 2: keep_in_bounds_self (8.0, joints 0xFFFFE); flags_hi 0x8000 -> model_alt_look_apply(slot); flags_lo
//   0x40000000 (bleeding) -> blood_apply(slot). At the bell (0x800F16C2 bit 0x1): joint_radii_init, then the
//   illegal partner (slot 1 or 3, tag match needing tags) goes to state 0x70; anyone else takes the base stand
//   animation and state 0x01. Before the bell: state 0x74 when this slot's bit in the table at 0x800E7BC0 is set
//   in 0x800F16C2 and its bit in 0x800E7BB8 is not.
void state_00_pre_bell_body() {
    // A 64-bit OR of (flags_hi, flags_lo) with (0x400000, 0): flags_lo is written back unchanged.
    g_cur_wrestler->flags_lo = g_cur_wrestler->flags_lo | 0u;
    g_cur_wrestler->flags_hi = g_cur_wrestler->flags_hi | flags_hi::InIntro;  // the AI skips its mode
    s16 step = g_cur_wrestler->state_step;
    if (step == 0) {
        wrestler_anim_invalidate(g_cur_wrestler);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        // falls into step 1
    } else if (step != 1) {
        if (step != 2)
            return;
        keep_in_bounds_self(g_cur_wrestler, 8.0f, 0, 0xFFFFE);
        // flags_hi & AltLook / flags_lo & 0: the 64-bit flag pair tested as two words; the alternate look
        if ((g_cur_wrestler->flags_hi & flags_hi::AltLook) != 0 || (g_cur_wrestler->flags_lo & 0u) != 0)
            model_alt_look_apply(g_cur_slot);
        // flags_hi & 0 / flags_lo & Bled: bleeding
        if ((g_cur_wrestler->flags_hi & 0u) != 0 || (g_cur_wrestler->flags_lo & flags_lo::Bled) != 0)
            blood_apply(g_cur_slot);
        if (mem_u16(A_MATCH_START_FLAGS) & match_start_flags::BellRung) {  // match start flags: the bell
            joint_radii_init(g_cur_wrestler);
            if ((mem_u16(A_MATCH_TYPE) & match_type::Tag) && !(mem_u16(A_MATCH_RULES) & match_rules::NoTag) &&  // two teams; tagging needed
                (g_cur_slot == 1 || g_cur_slot == 3)) {
                wrestler_set_state(g_cur_wrestler, state::IllegalManReturn);  // 0x70: to the apron
                return;
            }
            s16 anim = anim_pick(g_cur_wrestler, 1, mem_f32(A_OPP_DISTANCE));
            wrestler_set_anim(g_cur_wrestler, anim, 3);
            wrestler_set_state(g_cur_wrestler, state::Standing);  // 0x01
            return;
        }
        // per-slot intro bits (u16 tables at 0x800E7BB8 and 0x800E7BC0, indexed by slot)
        if (!(mem_u16(A_INTRO_DONE_BITS + (u32)((s32)g_cur_slot * 2)) & mem_u16(A_MATCH_START_FLAGS)) &&
            (mem_u16(0x800E7BC0 + (u32)((s32)g_cur_slot * 2)) & mem_u16(A_MATCH_START_FLAGS))) {
            wrestler_set_state(g_cur_wrestler, state::IntroPose);  // 0x74: the intro pose state
        }
        return;
    }
    // step 1
    wrestler_start_move(g_cur_wrestler, g_cur_slot, 146);  // entrance pose
    s16 anim = anim_style(g_cur_wrestler, 0);
    wrestler_set_anim(g_cur_wrestler, anim, 3);
    g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
}

// N64 0x800E5AB0: state 0x74 (the intro pose), the body: the camera on this wrestler, move slot 147 with an intro
// text page, back to the slot-146 pose, then this slot's intro-done bit and state 0x00 step 1. Start (any pad)
// skips every intro; A or B skips this one.
// - Every frame: flags_hi 0x400000 (the AI skips its mode). For each of the 4 pads: pressed Start -> 0x800F16C2
//   |= 0x3C, count_timer 15, step 3; else pressed A or B -> count_timer 15, step 3. Then keep_in_bounds_self (8.0,
//   joints 0xFFFFE).
// - Step 0: count_timer 0; step 1.
// - Step 1: camera request 0x800F054C = table 0x800E7BB0[slot] | 0x21; after 31 frames: hud_names_show(slot),
//   move slot 147 and its animation (mode 3), the animation noted in 0x800F1D50[slot], count_timer 0, step 2.
// - Step 2: camera request = table | 0x22; after 91 frames, once the animation has changed from the one noted:
//   hud_names_show(-1), count_timer 0, step 3; otherwise, the animation run out (anim_frames_left <= 0): move
//   slot 146 and its animation again.
// - Step 3: camera request = table | 0x21; after 16 frames: 0x800F16C2 |= table 0x800E7BB8[slot] (intro done),
//   hud_names_show(-1), state 0x00 with state_step 1.
void state_74_intro_pose_body() {
    // A 64-bit OR of (flags_hi, flags_lo) with (0x400000, 0): flags_lo is written back unchanged.
    g_cur_wrestler->flags_lo = g_cur_wrestler->flags_lo | 0u;
    g_cur_wrestler->flags_hi = g_cur_wrestler->flags_hi | flags_hi::InIntro;  // the AI skips its mode
    for (s16 i = 0; i < 4; i++) {  // sp+46
        if (mem_u16(A_PADS + (u32)((s32)i * 12) + 6) & btn::Start) {  // pressed
            mem_w16(A_MATCH_START_FLAGS, (u16)(mem_u16(A_MATCH_START_FLAGS) | match_start_flags::IntrosDone));  // all intros done
            g_cur_wrestler->count_timer = 15;
            g_cur_wrestler->state_step = 3;
        } else if (mem_u16(A_PADS + (u32)((s32)i * 12) + 6) & (btn::A | btn::B)) {  // 0xC000 pressed
            g_cur_wrestler->count_timer = 15;
            g_cur_wrestler->state_step = 3;
        }
    }
    keep_in_bounds_self(g_cur_wrestler, 8.0f, 0, 0xFFFFE);
    s16 step = g_cur_wrestler->state_step;
    if (step == 0) {
        g_cur_wrestler->count_timer = 0;
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    if (step == 1) {
        // camera request (camera_update) from the per-slot s16 table at 0x800E7BB0 (read with lh)
        mem_w16(A_CAM_REQUEST, (u16)(mem_s16(A_CAM_REQUEST_SLOT_HI + (u32)((s32)g_cur_slot * 2)) | 0x21));
        g_cur_wrestler->count_timer = (s16)(g_cur_wrestler->count_timer + 1);
        if (g_cur_wrestler->count_timer >= 31) {
            hud_names_show(g_cur_slot);
            wrestler_start_move(g_cur_wrestler, g_cur_slot, 147);  // intro move
            s16 anim = anim_style(g_cur_wrestler, 0);
            wrestler_set_anim(g_cur_wrestler, anim, 3);
            mem_w16(0x800F1D50 + (u32)((s32)g_cur_slot * 2), (u16)g_cur_wrestler->anim_id);  // s16[4]: the intro animation
            g_cur_wrestler->count_timer = 0;
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        }
        return;
    }
    if (step == 2) {
        mem_w16(A_CAM_REQUEST, (u16)(mem_s16(A_CAM_REQUEST_SLOT_HI + (u32)((s32)g_cur_slot * 2)) | 0x22));  // camera request
        g_cur_wrestler->count_timer = (s16)(g_cur_wrestler->count_timer + 1);
        if (g_cur_wrestler->count_timer >= 91 &&
            mem_s16(0x800F1D50 + (u32)((s32)g_cur_slot * 2)) != g_cur_wrestler->anim_id) {
            hud_names_show(-1);
            g_cur_wrestler->count_timer = 0;
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
            return;
        }
        if (g_cur_wrestler->anim_frames_left <= 0) {
            wrestler_start_move(g_cur_wrestler, g_cur_slot, 146);  // back to the entrance pose
            s16 anim = anim_style(g_cur_wrestler, 0);
            wrestler_set_anim(g_cur_wrestler, anim, 3);
        }
        return;
    }
    if (step == 3) {
        g_cur_wrestler->count_timer = (s16)(g_cur_wrestler->count_timer + 1);
        mem_w16(A_CAM_REQUEST, (u16)(mem_s16(A_CAM_REQUEST_SLOT_HI + (u32)((s32)g_cur_slot * 2)) | 0x21));  // camera request
        if (g_cur_wrestler->count_timer >= 16) {
            // match start flags: this slot's intro-done bit (u16 table at 0x800E7BB8)
            mem_w16(A_MATCH_START_FLAGS, (u16)(mem_u16(A_MATCH_START_FLAGS) | mem_u16(A_INTRO_DONE_BITS + (u32)((s32)g_cur_slot * 2))));
            hud_names_show(-1);
            wrestler_set_state(g_cur_wrestler, state::PreBell);  // 0x00
            g_cur_wrestler->state_step = 1;
        }
    }
}

}  // namespace wt
