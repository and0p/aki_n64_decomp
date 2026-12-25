// vp_anim.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_anim.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x80140D18: animates each wrestler in play (+0x18 not -1).
// No Mercy: wrestlers_animate (0x8012FA78).
// - The restart is inlined as anim_id = -1 then wrestler_set_anim(old anim_id, 0) (No Mercy calls
//   wrestler_restart_anim).
// - The posing call is model_animate with the wrestler's fields as arguments (No Mercy
//   model_pose_in_place(w, lean, mode)).
// Per wrestler, in order:
// - The head look: head_look_update into 0x8015DD08 + 12 x slot, passed on only when it returns non-zero.
// - The restart of a looping animation that ran out.
// - The posing: model_animate with the slot, animation, frame, position, the look and the animation
//   mode byte.
// - The frame advance.
void wrestlers_animate() {
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)  // not in play (No Mercy's roster_id)
            continue;
        u32 lean = 0x8015DD08 + 12u * (u32)i;  // the head look vector (No Mercy's g_head_look)
        s32 look = head_look_update(i, lean) ? (s32)lean : 0;
        u32 mode_byte = A_ANIM_MODE + 4u * (u32)i + 3;  // the low byte of No Mercy's g_anim_mode[i], read at each call
        if (w->anim_frames_left <= 0) {
            if (w->anim_player[5] == 0) {  // not a looping animation
                model_animate(w->slot, w->anim_id, w->anim_frame, &w->pos, look, mem_s8(mode_byte));
                continue;
            }
            s32 anim = w->anim_id;
            w->anim_id = -1;
            wrestler_set_anim(w, anim, 0);
        }
        model_animate(w->slot, w->anim_id, w->anim_frame, &w->pos, look, mem_s8(mode_byte));
        if (w->anim_frames_left > 0) {
            w->anim_frame = (s16)(w->anim_frame + 1);
            w->anim_frames_left = (s16)(w->anim_frames_left - 1);
        }
    }
}

// N64 0x80140BC0: starts animation `anim` on w (a no-op when it is already the slot's last one): the
// old id and then the new one in the per-slot table 0x8015DD00, the player (anim_player_set), its
// defaults, frame 0, the length, and the mode in the per-slot table 0x8015DD38.
// No Mercy: wrestler_set_anim (0x8012F848). No difference found (the tables are this game's).
void wrestler_set_anim(Wrestler *w, s32 anim, s32 mode) {
    u32 last_anim = 0x8015DD00 + 2u * (u32)(s32)w->slot;  // No Mercy's g_last_anim
    mem_w16(last_anim, (u16)w->anim_id);
    w->anim_id = (s16)anim;
    if ((s16)anim == mem_s16(0x8015DD00 + 2u * (u32)(s32)w->slot))
        return;
    mem_w16(last_anim, (u16)anim);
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
    mem_w32(A_ANIM_MODE + 4u * (u32)(s32)w->slot, (u32)mode);  // No Mercy's g_anim_mode
}

// N64 0x80140ED8: the head-look lean (`lean`, the N64 address of x, y, z degrees) of a wrestler with
// pose_flags 0x100 (HeadLook) toward its opponent, from the joint at +0x108 of each.
// No Mercy: head_look_update (0x8012FBD0).
// - The y hold is inverted: held at 0 when place_action_flags has 0x68 (No Mercy: unless location 0x0A); the
//   exception is 7387 (No Mercy 12092).
// - x is aimed by line_yz's angle (the y-z line to (0, opponent's joint y, own joint z + distance)) and
//   moves by the clamped difference with no |want| test (No Mercy: vec_xz_angle of (out[4] * 1.25,
//   out[1]), angle_diff from 1024, negated, then the |want| < |x| snap).
// - Without pose_flags 0x100: the lean is zeroed and it returns 0. Standing sets it each frame, as do some steps of
//   other states (the block, the turnbuckle perch, the approach to a downed opponent).
// - y follows the angle to the opponent against the facing (0.0879 degrees a unit, at most 8 a frame,
//   +-67.5); held at 0 with place_action_flags 0x08 / 0x20 / 0x40 unless in 7387.
// - x moves toward the pitch to the opponent's joint height (line_yz over the distance; at most 4 a
//   frame, +-30).
// - Returns 1.
s32 head_look_update(s32 slot, u32 lean) {
    if ((u32)slot >= 4) VP_UNDECOMPILED("slot out of range");  // the original does not check
    Wrestler *w = &g_wrestlers[slot];
    if (!(w->pose_flags & pose_flags::HeadLook)) {
        mem_wf32(lean + 0, 0.0f);
        mem_wf32(lean + 4, 0.0f);
        mem_wf32(lean + 8, 0.0f);
        return 0;
    }
    struct { f32 a, b, c; s32 angle; } segment;
    s32 opp_slot = w->opponent;
    if ((u32)opp_slot >= 4) VP_UNDECOMPILED("opponent slot out of range");  // the original does not check
    const Vec3 *own = (const Vec3 *)((u8 *)w + 0x108);  // the head-look joint (No Mercy's joints[3])
    const Vec3 *their = (const Vec3 *)((u8 *)&g_wrestlers[opp_slot] + 0x108);
    f32 dist = line_xz(own, their, &segment);  // segment_distance
    s32 turn = angle_diff(segment.angle, w->facing);  // angle_diff
    f32 want = (f32)((f64)turn * 0.087890625);
    f32 step = want;
    if (8.0 < (f64)want)
        step = 8.0f;
    if ((f64)want < -8.0)
        step = -8.0f;
    mem_wf32(lean + 4, mem_f32(lean + 4) + step);
    f32 lean_y = absf(mem_f32(lean + 4));
    if (absf(want) < lean_y)
        mem_wf32(lean + 4, want);
    if (67.5 < (f64)mem_f32(lean + 4))
        mem_wf32(lean + 4, 67.5f);
    if ((f64)mem_f32(lean + 4) < -67.5)
        mem_wf32(lean + 4, -67.5f);
    if ((w->place_action_flags & (place_action_flags::InRing | place_action_flags::OnFloor | place_action_flags::RaisedPlace)) && w->anim_id != 7387)
        mem_wf32(lean + 4, 0.0f);
    // The pitch: the y-z line from the own joint to (0, the opponent's joint y, own joint z + distance).
    // The same buffer is passed in and out (line_yz reads y and z before it writes).
    struct { f32 x, y, z; s32 angle; } pitch;
    pitch.x = 0.0f;
    pitch.y = their->y;
    pitch.z = own->z + dist;
    line_yz(own, (const Vec3 *)&pitch, &pitch);
    f32 lean_x = mem_f32(lean + 0);
    f32 pitch_step = (f32)((f64)pitch.angle * 0.087890625 - (f64)lean_x);
    if (4.0 < (f64)pitch_step)
        pitch_step = 4.0f;
    if ((f64)pitch_step < -4.0)
        pitch_step = -4.0f;
    mem_wf32(lean + 0, lean_x + pitch_step);
    if (30.0 < (f64)mem_f32(lean + 0))
        mem_wf32(lean + 0, 30.0f);
    if ((f64)mem_f32(lean + 0) < -30.0)
        mem_wf32(lean + 0, -30.0f);
    return 1;
}

// N64 0x80140BB4: forgets the playing animation (anim_id -1), so the next wrestler_set_anim starts
// even the same animation over.
// No Mercy: wrestler_anim_invalidate (0x8012F83C). No difference found.
void wrestler_anim_invalidate(Wrestler *w) { w->anim_id = -1; }

// N64 0x8001178C: copies animation `anim`'s entries into an animation player (Wrestler +0x2C8): from its 4-byte
// index entry (table pointer 0x800707C0, indexed by anim - 6800) the turn word (low 10 bits x 4), the frame count
// and the pose class, then the bytes of its 36-byte record (table pointer 0x800707C4, same index). Animations below
// 6800 leave the player alone. The player's bytes keep the N64 order; bytes 0-3 are a word (sw).
// No Mercy: anim_player_set (0x80011BD8). The first animation is 6800 (No Mercy 11737) and the table pointers are
// this game's; the frame count and pose class are read inline (No Mercy calls anim_frame_count / anim_pose_class,
// which read the same halfwords). Otherwise no difference found.
void anim_player_set(u8 *p, s16 anim) {
    if (anim < 6800)
        return;
    u32 index = mem_u32(0x800707C0) + 4u * (u32)(s32)anim - 27200;  // index entry (- 4 x 6800)
    u32 turn = 4u * (u32)(mem_u16(index) & 0x3FF);
    p[0] = (u8)(turn >> 24);
    p[1] = (u8)(turn >> 16);
    p[2] = (u8)(turn >> 8);
    p[3] = (u8)turn;
    u32 rec = mem_u32(0x800707C4) + 36u * (u32)(s32)anim + 0xFFFC43C0u;  // record (- 36 x 6800)
    p[4] = (u8)mem_u16(index + 2);  // the frame count's low byte
    index = mem_u32(0x800707C0) + 4u * (u32)(s32)anim - 27200;  // (the asm reloads the table pointer)
    p[7] = (u8)(mem_u16(index) >> 10);  // the pose class
    p[5] = mem_u8(rec + 1) >> 7;
    p[6] = mem_u8(rec) & 0xF;
    p[8] = mem_u8(rec + 3);
    p[9] = mem_u8(rec + 4);
    p[10] = mem_u8(rec + 18);
    p[11] = mem_u8(rec + 19);
    p[12] = mem_u8(rec + 5);
    p[13] = mem_u8(rec + 6);
    p[14] = mem_u8(rec + 7);
    p[15] = mem_u8(rec + 8);
    p[16] = mem_u8(rec + 9);
    p[17] = mem_u8(rec + 10);
    p[18] = mem_u8(rec + 11);
    p[19] = mem_u8(rec + 12);
    p[20] = mem_u8(rec + 17);
    p[21] = mem_u8(rec + 16);
    p[22] = mem_u8(rec + 2);
    p[23] = mem_u8(rec) >> 4;
    p[24] = mem_u8(rec + 13);
    p[25] = mem_u8(rec + 14);
    p[26] = mem_u8(rec + 15);
}

// N64 0x80140CF8: plays an animation from its start even when it is the current one: anim_id = -1,
// then wrestler_set_anim.
void wrestler_restart_anim(Wrestler *w, s32 anim, s32 mode) {
    w->anim_id = -1;
    wrestler_set_anim(w, anim, mode);
}
}  // namespace vpw2
