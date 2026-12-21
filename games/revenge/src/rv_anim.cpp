// rv_anim.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_anim.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800D427C: starts animation `anim` (a no-op when it is already playing): the player from
// anim_player_set, frame 0, and the posing mode for model_animate.
// No Mercy: wrestler_set_anim (0x8012F848). No difference found (last animation s16 per slot at
// 0x800EB680, mode s32 per slot at 0x800EB6B8; the slot read as s8).
void wrestler_set_anim(Wrestler *w, s32 anim, s32 mode) {
    u32 last_at = 0x800EB680 + 2 * (s8)w->slot;  // No Mercy's g_last_anim
    mem_w16(last_at, (u16)w->anim_id);
    w->anim_id = (s16)anim;
    if ((s16)anim == mem_s16(last_at))
        return;
    mem_w16(last_at, (u16)anim);
    u8 *player = w->anim_player;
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
    mem_w32(A_ANIM_MODE + 4 * (s8)w->slot, (u32)mode);  // No Mercy's g_anim_mode
}

// N64 0x800D4604: the head-look lean (`lean`, degrees) of a wrestler with flags_hi 0x1000 toward its
// opponent, from the joint at +0xAC of both.
// No Mercy: head_look_update (0x8012FBD0). The joint is the 16-byte entry at +0xAC.
// - Differs: y is zeroed in the ring or on the floor (flags_lo 0x140) unless in animation 3859 (No Mercy:
//   unless on the apron / a ladder or in 12092).
// - Differs: x aims at the y/z angle to (0, the opponent's joint y, own joint z + the xz distance) by
//   vec_yz_dist_angle, and moves by the clamped difference (4 a frame) with no overshoot check.
// - Without flags_hi 0x1000: no lean, returns 0.
// - y: the angle to the opponent against the facing (0.0879 degrees a unit), 8 a frame, not past the
//   target, +-67.5.
// - x: toward the pitch, 4 a frame, +-30. Returns 1.
s32 head_look_update(s8 slot, Vec3 *lean) {
    // The original does not check the slot.
    if ((u32)slot >= 4) RV_UNDECOMPILED("head_look_update: slot out of range");
    Wrestler *w = &g_wrestlers[slot];
    if (!(w->flags_hi & flags_hi::HeadLook)) {  // No Mercy's flags8a HeadLook
        lean->x = 0.0f;
        lean->y = 0.0f;
        lean->z = 0.0f;
        return 0;
    }
    s8 opp_slot = w->opponent;
    // The original does not check the opponent slot.
    if ((u32)opp_slot >= 4) RV_UNDECOMPILED("head_look_update: opponent slot out of range");
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;
    } toward;  // vec_xz_dist_angle's out record (sp+0x10; the angle at +0x0C)
    f32 distance = vec_xz_dist_angle(&wf<Vec3>(w, 0xAC), &wf<Vec3>(&g_wrestlers[opp_slot], 0xAC), &toward);
    f32 target = (f32)((f64)angle_diff(toward.angle, w->facing) * 0.087890625);
    f32 step = target;
    if (8.0 < (f64)target)
        step = 8.0f;
    if ((f64)target < -8.0)
        step = -8.0f;
    lean->y = lean->y + step;
    f32 magnitude = absf(lean->y);
    if (absf(target) < magnitude)
        lean->y = target;
    if (67.5 < (f64)lean->y)
        lean->y = 67.5f;
    if ((f64)lean->y < -67.5)
        lean->y = -67.5f;
    if ((w->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)) && w->anim_id != 3859)  // in the ring or on the floor
        lean->y = 0.0f;

    // The pitch: from the own joint to (0, the opponent's joint y, own joint z + the xz distance); the
    // same record is passed as the target and the out record (sp+0x10).
    struct {
        f32 x;
        f32 y;
        f32 z;
        s32 angle;
    } pitch;
    pitch.x = 0.0f;
    pitch.y = g_wrestlers[opp_slot].joints[3].y;
    pitch.z = w->joints[3].z + distance;
    vec_yz_dist_angle(&wf<Vec3>(w, 0xAC), (Vec3 *)&pitch, &pitch);
    f32 delta = (f32)((f64)pitch.angle * 0.087890625 - (f64)lean->x);
    if (4.0 < (f64)delta)
        delta = 4.0f;
    if ((f64)delta < -4.0)
        delta = -4.0f;
    lean->x = lean->x + delta;
    if (30.0 < (f64)lean->x)
        lean->x = 30.0f;
    if ((f64)lean->x < -30.0)
        lean->x = -30.0f;
    return 1;
}

// N64 0x800D43B4: plays the animation from its start even when it is the current one (anim_id set to
// -1 first, so wrestler_set_anim sees a change).
// No Mercy: wrestler_restart_anim (0x8012F980). The invalidation is the store of -1 to anim_id inline
// (No Mercy calls wrestler_anim_invalidate); the animation id is passed as s16.
void wrestler_restart_anim(Wrestler *w, s16 anim, s32 mode) {
    w->anim_id = -1;
    wrestler_set_anim(w, anim, mode);
}

// N64 0x800086A4: copies animation `anim`'s record into an animation player (the bytes keep the N64 order; bytes 0-3
// are a word). Animations below 3641 are ignored. Index pair at 0x8006A2B0 + 4 * (anim - 3641): word 0 = (u16 +0 &
// 0x3FF) * 4, byte 4 = u16 +2 (frame count), byte 7 = u16 +0 >> 10; the 36-byte record at the table A_ANIM_RECORDS
// points to, entry anim - 3641, gives the rest.
// No Mercy: anim_player_set (0x80011BD8). First animation 3641 (No Mercy 11737); index table and record table read
// directly at Revenge's addresses. Byte layout the same.
void anim_player_set(u8 *player, s16 anim) {
    if (anim < 3641)
        return;
    u32 idx = 0x8006A2B0 + 4u * (u32)(anim - 3641);  // u16[2] per animation: turn / pose class, frame count
    u32 records = mem_u32(A_ANIM_RECORDS);
    u32 turn = 4u * (mem_u16(idx) & 0x3FF);
    player[0] = (u8)(turn >> 24);
    player[1] = (u8)(turn >> 16);
    player[2] = (u8)(turn >> 8);
    player[3] = (u8)turn;
    player[4] = (u8)mem_u16(idx + 2);
    player[7] = (u8)(mem_u16(idx) >> 10);
    u32 rec = records + 36u * (u32)(s32)anim + 0xFFFDFFFCu;  // = records + 36 * (anim - 3641)
    player[5] = mem_u8(rec + 1) >> 7;
    player[6] = mem_u8(rec) & 0xF;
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
    player[23] = mem_u8(rec) >> 4;
    player[24] = mem_u8(rec + 13);
    player[25] = mem_u8(rec + 14);
    player[26] = mem_u8(rec + 15);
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
}  // namespace revenge
