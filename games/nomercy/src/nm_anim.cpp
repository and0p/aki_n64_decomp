// Animation bookkeeping on the wrestler record: starting an animation (the file 703 record copied
// into the animation player), the per-frame advance and posing, and the head-look lean.
#include "nm_funcs.h"

namespace nm {

namespace {

// The animation tables (pointers at 0x8006A220, the index built from the animation files' first 4 bytes,
// and 0x8006A224, file 703's records), indexed from
// the first generic animation, 11737.
u32 anim_index(s32 anim) { return mem_u32(0x8006A220) + 4 * (u32)(anim - 11737); }
u32 anim_record(s32 anim) { return mem_u32(A_ANIM_RECORDS) + 36 * (u32)(anim - 11737); }

}  // namespace

// N64 0x80011A54
s32 anim_frame_count(s32 anim) { return mem_s16(anim_index((s16)anim) + 2); }

// N64 0x80011AC0
s32 anim_pose_class(s32 anim) { return mem_u16(anim_index((s16)anim)) >> 10; }

// N64 0x80011BD8: copies the animation's record into an animation player (Wrestler +0x2E8).
void anim_player_set(AnimPlayer *player, s16 anim) {
    if (anim < 11737)
        return;
    player->yaw_delta = (s32)(4u * (mem_u16(anim_index(anim)) & 0x3FF));
    u32 rec = anim_record(anim);
    player->frame_count = (u8)anim_frame_count(anim);
    player->pose_class = (u8)anim_pose_class(anim);
    player->loops = mem_u8(rec + 1) >> 7;
    player->location = mem_u8(rec) & 0xF;
    player->hit_start = mem_u8(rec + 3);
    player->hit_end = mem_u8(rec + 4);
    player->ground_frame = mem_u8(rec + 18);
    player->_unk0B = mem_u8(rec + 19);
    player->object_kind = mem_u8(rec + 5);
    player->object_frame = mem_u8(rec + 6);
    player->busy_start = mem_u8(rec + 7);
    player->busy_end = mem_u8(rec + 8);
    player->reversal_frame = mem_u8(rec + 9);
    player->pair_free_frame = mem_u8(rec + 10);
    player->flight_start = mem_u8(rec + 11);
    player->flight_end = mem_u8(rec + 12);
    player->settled_frame = mem_u8(rec + 17);
    player->land_frame = mem_u8(rec + 16);
    player->_unused16 = mem_u8(rec + 2);
    player->camera_event = mem_u8(rec) >> 4;
    player->camera_switch_frame = mem_u8(rec + 13);
    player->camera_event_late = mem_u8(rec + 14);
    player->replay_frame = mem_u8(rec + 15);
}

// N64 0x8012F83C
void wrestler_anim_invalidate(Wrestler *w) { w->anim_id = -1; }

// N64 0x8012F848: starts animation `anim` (a no-op when it is already playing): the player from
// its index word (0x8006A220) and its file 703 record, frame 0, and the posing mode for model_animate.
void wrestler_set_anim(Wrestler *w, s32 anim, s32 mode) {
    s16 *last = &g_last_anim[w->slot];
    *last = w->anim_id;
    w->anim_id = (s16)anim;
    if ((s16)anim == *last)
        return;
    *last = (s16)anim;
    AnimPlayer *player = &w->anim_player;
    anim_player_set(player, w->anim_id);
    if (player->hit_start == 0)
        player->hit_start = 1;
    if (player->hit_start == 255)
        player->hit_start = player->frame_count;
    if (player->hit_end == 0)
        player->hit_end = 1;
    if (player->hit_end == 255)
        player->hit_end = player->frame_count;
    if (player->flight_end == 255)
        player->flight_end = player->frame_count;
    if (player->reversal_frame == 0)
        player->reversal_frame = 1;
    if (player->settled_frame == 0)
        player->settled_frame = 1;
    if (player->replay_frame == 0)
        player->replay_frame = player->frame_count;
    w->anim_frame = 0;
    w->anim_frames_left = player->frame_count;
    g_anim_mode[w->slot] = mode;
}

// N64 0x8012F980: plays the animation from its start even when it is the current one.
void wrestler_restart_anim(Wrestler *w, s32 anim, s32 mode) {
    wrestler_anim_invalidate(w);
    wrestler_set_anim(w, anim, mode);
}

// N64 0x8012F9CC: poses the model for the current frame. model_animate gets a copy of the
// position (with the facing), moves it when it anchors a new animation's root, and the copy is
// stored back. On a ladder (location 0x08) the body's tilts go with it.
void model_pose_in_place(Wrestler *w, Vec3 *lean, s32 mode) {
    Vec3 pos = w->pos;
    s32 facing = w->facing;
    s32 tilt_x = 0, tilt_z = 0;
    if (w->location & location::OnLadder) {
        tilt_x = w->tilt_x;
        tilt_z = w->tilt_z;
    }
    model_animate(w->slot, w->anim_id, w->anim_frame, &pos, facing, lean, (s8)mode, tilt_x, tilt_z);
    w->pos = pos;
}

// N64 0x8012FBD0: the head-look lean (`lean`, degrees) of a wrestler toward its opponent.
// - y follows the angle to it (8 degrees a frame, at most 67.5), only on the apron (location 0x02), a
//   ladder (0x08) or in 12092, squatting up on the corner ready to pounce.
// - x follows its height (4 a frame, at most 30).
// - Returns 0 (and a zeroed lean) without pose_flags 0x100 (HeadLook), which standing sets each frame, as do some steps
//   of other states (the block, the corner perch, the approach to a downed opponent, the ladder).
s32 head_look_update(s32 slot, Vec3 *lean) {
    Wrestler *w = &g_wrestlers[slot];
    if (!(w->pose_flags & pose_flags::HeadLook)) {
        lean->x = 0.0f;
        lean->y = 0.0f;
        lean->z = 0.0f;
        return 0;
    }
    f32 seg[9];
    segment_distance(&w->joints[3], &g_wrestlers[w->opponent].joints[3], seg);
    f32 want = (f32)((f64)angle_diff((s32)seg[7], w->facing) * 0.087890625);
    f32 step = want;
    if (8.0 < (f64)step)
        step = 8.0f;
    if ((f64)step < -8.0)
        step = -8.0f;
    lean->y = lean->y + step;
    if (absf(want) < absf(lean->y))
        lean->y = want;
    if (67.5 < (f64)lean->y)
        lean->y = 67.5f;
    if ((f64)lean->y < -67.5)
        lean->y = -67.5f;
    if (!(w->location & (location::OnApron | location::OnLadder)) && w->anim_id != 12092)
        lean->y = 0.0f;
    s32 pitch = vec_xz_angle((f32)((f64)seg[4] * 1.25), seg[1]);
    want = (f32)-((f64)angle_diff(pitch, 1024) * 0.087890625);
    step = want;
    if (4.0 < (f64)step)
        step = 4.0f;
    if ((f64)step < -4.0)
        step = -4.0f;
    lean->x = lean->x + step;
    if (absf(want) < absf(lean->x))
        lean->x = want;
    if (30.0 < (f64)lean->x)
        lean->x = 30.0f;
    if ((f64)lean->x < -30.0)
        lean->x = -30.0f;
    return 1;
}

// N64 0x8012FA78: each wrestler's lean, the restart of a looping animation that ran out, the
// posing, then the frame advance.
void wrestlers_animate() {
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)
            continue;
        Vec3 *lean = &g_head_look[i];
        Vec3 *pose_lean = head_look_update(i, lean) ? lean : nullptr;
        if (w->anim_frames_left <= 0) {
            if (!w->anim_player.loops) {
                model_pose_in_place(w, pose_lean, g_anim_mode[i]);
                continue;
            }
            wrestler_restart_anim(w, w->anim_id, 0);
        }
        model_pose_in_place(w, pose_lean, g_anim_mode[i]);
        if (w->anim_frames_left > 0) {
            w->anim_frame = w->anim_frame + 1;
            w->anim_frames_left = w->anim_frames_left - 1;
        }
    }
}

}  // namespace nm
