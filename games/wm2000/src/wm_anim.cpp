// wm_anim.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_anim.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x8013B738: sets anim_id to -1 so the next wrestler_set_anim restarts the animation.
// No Mercy: wrestler_anim_invalidate (0x8012F83C). No difference found.
void wrestler_anim_invalidate(Wrestler *w) {
    w->anim_id = -1;
}

// N64 0x8013B744: starts animation `anim` on w (nothing more when it is already the slot's last one): the
// player from anim_player_set, its defaults, frame 0, and the posing mode for wrestlers_animate.
// No Mercy: wrestler_set_anim (0x8012F848). No difference found (the player is at +0x428, the tables at
// 0x80158B70 / 0x80158BA8).
// - The slot's last animation (0x80158B70, s16 per slot) takes the old anim_id, anim_id the new one; equal:
//   done.
// - Otherwise the table takes the new one, anim_player_set, and the player's 0 / 255 bytes become 1 or its
//   frame count; anim_frame 0, anim_frames_left the frame count, the mode to 0x80158BA8 (s32 per slot).
void wrestler_set_anim(Wrestler *w, s32 anim, s32 mode) {
    u32 last_anim_addr = 0x80158B70u + 2u * (u32)(s32)w->slot;  // the slot's last animation (No Mercy g_last_anim)
    mem_w16(last_anim_addr, (u16)w->anim_id);
    w->anim_id = (s16)anim;
    if ((s16)anim == mem_s16(last_anim_addr))
        return;
    mem_w16(last_anim_addr, (u16)anim);
    u8 *player = &w->anim_player[0];  // the anim player (No Mercy anim_player)
    anim_player_set(player, w->anim_id);
    if (player[8] == 0)
        player[8] = 1;
    if (player[8] == 255)
        player[8] = player[4];
    if (player[9] == 0)
        player[9] = 1;
    if (player[9] == 255)
        player[9] = player[4];
    if (player[0x13] == 255)
        player[0x13] = player[4];
    if (player[0x10] == 0)
        player[0x10] = 1;
    if (player[0x14] == 0)
        player[0x14] = 1;
    if (player[0x1A] == 0)
        player[0x1A] = player[4];
    w->anim_frame = 0;
    w->anim_frames_left = player[4];
    mem_w32(A_ANIM_MODE + 4u * (u32)(s32)w->slot, (u32)mode);  // the posing mode (No Mercy g_anim_mode)
}

// N64 0x8013B8A4: per frame, for each present wrestler: the head-look lean, the restart of a looping
// animation that ran out, the posing (model_animate), then anim_frame / anim_frames_left by one.
// No Mercy: wrestlers_animate (0x8012FA78). What differs:
// - model_animate is called directly with &w->pos (it reads the facing at pos + 0xC) and six arguments,
//   where No Mercy poses a copy of the position with the ladder tilts (model_pose_in_place).
// - The restart is written inline (anim_id -1, then wrestler_set_anim, mode 0).
// The steps:
// - Skipped when +0x02 (No Mercy's roster_id) is -1.
// - head_look_update(slot, the slot's lean at 0x80158B78 + 12 x slot): the lean goes to model_animate only
//   when it returns non-zero (low byte).
// - Ran out (anim_frames_left <= 0): a non-looping animation (player +5 clear) is posed and nothing more; a
//   looping one restarts.
// - Posed with the mode's low byte (0x80158BA8 + 4 x slot, byte 3); frames left: the frame advances.
void wrestlers_animate() {
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)  // not present (No Mercy roster_id)
            continue;
        u32 lean = 0x80158B78u + 12u * (u32)(s32)i;  // the slot's head-look lean (Vec3, No Mercy g_head_look)
        s32 pose_lean = (u8)head_look_update((s8)i, lean) ? (s32)lean : 0;
        u32 mode_addr = A_ANIM_MODE + 4u * (u32)(s32)i;  // the posing mode (s32; its low byte is read)
        if (w->anim_frames_left <= 0) {
            if (w->anim_player[5] == 0) {  // the anim player's loop byte (No Mercy anim_player[AP_LOOP])
                model_animate(w->slot, w->anim_id, w->anim_frame, &w->pos, pose_lean, mem_s8(mode_addr + 3));
                continue;
            }
            s16 anim = w->anim_id;
            w->anim_id = -1;  // wrestler_anim_invalidate, inlined
            wrestler_set_anim(w, anim, 0);
        }
        model_animate(w->slot, w->anim_id, w->anim_frame, &w->pos, pose_lean, mem_s8(mode_addr + 3));
        if (w->anim_frames_left > 0) {
            w->anim_frame = (s16)(w->anim_frame + 1);
            w->anim_frames_left = (s16)(w->anim_frames_left - 1);
        }
    }
}

// N64 0x8013BADC: the head-look lean (lean, an RDRAM Vec3 of degrees: 0x80158B78 + 12 x slot) of a wrestler with
// pose_flags 0x100 (HeadLook: set by standing, blocking and some steps of other states) toward its opponent, from
// joints[3] (+0xEC) of both.
// No Mercy: head_look_update (0x8012FBD0). What differs:
// - Uses joints[3] (+0xEC) and vec_xz_offset (distance returned, angle an s32 in the record) instead of
//   segment_distance.
// - The y lean is zeroed when +0x40 has 0x28 (No Mercy: kept only on the apron / ladder) unless in
//   animation 5925.
// - The x lean steps toward an angle vec_yz_offset works out from (0, opponent's joint y, own joint z +
//   distance) with no angle_diff, negation or 1.25 scale.
// The steps:
// - Without pose_flags 0x100: the lean is zeroed and it returns 0.
// - y: the angle to the opponent against the facing, 8 a frame, no further than that angle, +-67.5.
// - x: 4 a frame toward the pitch, +-30. Returns 1.
s32 head_look_update(s32 slot, u32 lean) {
    s8 slot_index = (s8)slot;
    Wrestler *w = &g_wrestlers[slot_index];
    if (!(w->pose_flags & pose_flags::HeadLook)) {
        mem_wf32(lean + 0, 0.0f);
        mem_wf32(lean + 4, 0.0f);
        mem_wf32(lean + 8, 0.0f);
        return 0;
    }
    f32 record[4];  // dx, distance, dz, angle (an s32 in the fourth word)
    if ((u32)w->opponent >= 4) WM_UNDECOMPILED("head_look_update: opponent slot");  // the original does not check
    f32 distance = vec_xz_offset((Vec3 *)&w->joints[3], (Vec3 *)&g_wrestlers[w->opponent].joints[3], record);
    s32 angle;
    std::memcpy(&angle, &record[3], 4);
    f32 yaw_to_opponent = (f32)((f64)angle_diff(angle, w->facing) * 0.087890625);
    f32 step = yaw_to_opponent;
    if (8.0 < (f64)yaw_to_opponent)
        step = 8.0f;
    if ((f64)yaw_to_opponent < -8.0)
        step = -8.0f;
    mem_wf32(lean + 4, mem_f32(lean + 4) + step);
    if (absf(yaw_to_opponent) < absf(mem_f32(lean + 4)))
        mem_wf32(lean + 4, yaw_to_opponent);
    if (67.5 < (f64)mem_f32(lean + 4))
        mem_wf32(lean + 4, 67.5f);
    if ((f64)mem_f32(lean + 4) < -67.5)
        mem_wf32(lean + 4, -67.5f);
    if ((w->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor)) && w->anim_id != 5925)
        mem_w32(lean + 4, 0);

    // The original builds the target in the same stack record vec_yz_offset writes (a1 == a2); it reads the
    // target before writing, so a separate target is the same.
    Vec3 target;
    target.x = 0.0f;
    if ((u32)w->opponent >= 4) WM_UNDECOMPILED("head_look_update: opponent slot");  // the original does not check
    target.y = g_wrestlers[w->opponent].joints[3].y;
    target.z = w->joints[3].z + distance;
    vec_yz_offset((Vec3 *)&w->joints[3], &target, record);
    std::memcpy(&angle, &record[3], 4);
    f32 lean_x = mem_f32(lean + 0);
    step = (f32)((f64)angle * 0.087890625 - (f64)lean_x);
    if (4.0 < (f64)step)
        step = 4.0f;
    if ((f64)step < -4.0)
        step = -4.0f;
    lean_x = lean_x + step;
    mem_wf32(lean + 0, lean_x);
    if (30.0 < (f64)lean_x)
        mem_wf32(lean + 0, 30.0f);
    if ((f64)mem_f32(lean + 0) < -30.0)
        mem_wf32(lean + 0, -30.0f);
    return 1;
}

// N64 0x80010F58: copies animation `anim`'s records into an animation player (Wrestler +0x428): from the index file
// *0x8005B420 (4 bytes per animation from 5641: +0 u16 low 10 bits x 4 the turn word, high 6 bits the end pose; +2
// the frame count's low byte) and the 36-byte record file *0x8005B424. Animations below 5641 leave it alone.
// The player's bytes keep the N64 order; byte 0-3 is a word.
// No Mercy: anim_player_set (0x80011BD8). The first animation number is 5641 (No Mercy's 11737) and the frame count
// / end pose / turn are read inline from the index file (No Mercy's anim_index / anim_frame_count / anim_pose_class);
// the byte map from the record is the same.
void anim_player_set(u8 *player, s16 anim) {
    if (anim < 5641)
        return;
    u32 ioff = 4u * (u32)(s32)anim;
    // 0x8005B420: the animation index file (4 bytes per animation; 0xFFFFA7DC = -4 x 5641)
    u32 entry = mem_u32(0x8005B420) + ioff;
    u32 turn = (u32)(mem_u16(entry - 22564) & 0x3FF) << 2;
    player[0] = (u8)(turn >> 24);
    player[1] = (u8)(turn >> 16);
    player[2] = (u8)(turn >> 8);
    player[3] = (u8)turn;
    player[4] = (u8)mem_u16(entry - 22562);  // the frame count
    u32 recs = mem_u32(0x8005B424);  // the animation record file (No Mercy A_ANIM_RECORDS)
    player[7] = (u8)(mem_u16(ioff + mem_u32(0x8005B420) - 22564) >> 10);  // the end pose
    u32 rec = recs + 36u * (u32)(s32)anim + 0xFFFCE6BCu;  // 0xFFFCE6BC = -36 x 5641
    player[5] = (u8)(mem_u8(rec + 1) >> 7);
    player[6] = (u8)(mem_u8(rec) & 0xF);
    player[8] = mem_u8(rec + 3);
    player[9] = mem_u8(rec + 4);
    player[10] = mem_u8(rec + 18);
    player[11] = mem_u8(rec + 19);
    player[12] = mem_u8(rec + 5);
    player[13] = mem_u8(rec + 6);
    player[14] = mem_u8(rec + 7);
    player[15] = mem_u8(rec + 8);
    player[16] = mem_u8(rec + 9);
    player[17] = mem_u8(rec + 10);
    player[18] = mem_u8(rec + 11);
    player[19] = mem_u8(rec + 12);
    player[20] = mem_u8(rec + 17);
    player[21] = mem_u8(rec + 16);
    player[22] = mem_u8(rec + 2);
    player[23] = (u8)(mem_u8(rec) >> 4);
    player[24] = mem_u8(rec + 13);
    player[25] = mem_u8(rec + 14);
    player[26] = mem_u8(rec + 15);
}

// N64 0x8013B87C: sets the animation anew: anim_id -1 first, so wrestler_set_anim does not treat `anim` as
// the one already playing.
// No Mercy: wrestler_restart_anim (0x8012F980).
void wrestler_restart_anim(Wrestler *w, s32 anim, s32 mode) {
    w->anim_id = -1;
    wrestler_set_anim(w, (s16)anim, mode);
}
}  // namespace wm2000
