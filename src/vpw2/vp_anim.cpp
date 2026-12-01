// vp_anim.cpp: see README.md. Ported by difference from src/nomercy/nm_anim.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x80140D18: for each wrestler in play (+0x18 not -1): the head look (head_look_update into
// 0x8015DD08 + 12 x slot, passed on only when it returns non-zero), the restart of a looping
// animation that ran out, the posing (func_80011CFC with the slot, animation, frame, position, the
// look and the animation mode byte), then the frame advance.
// No Mercy: wrestlers_ground_contact (0x8012FA78). The restart is inlined as anim_id = -1 then
// wrestler_set_anim(old anim_id, 0) (No Mercy calls wrestler_restart_anim); the posing call is
// func_80011CFC with the wrestler's fields as arguments (No Mercy model_pose_in_place(w, lean, mode)).
void wrestlers_ground_contact() {
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (wf<s16>(w, 0x18) == -1)  // not in play (No Mercy's roster_id)
            continue;
        u32 lean = 0x8015DD08 + 12u * (u32)i;  // the head look vector (No Mercy's g_head_look)
        s32 use = head_look_update(i, lean) ? (s32)lean : 0;
        u32 mode = 0x8015DD38 + 4u * (u32)i + 3;  // the low byte of No Mercy's g_anim_mode[i], read at each call
        if (w->anim_frames_left <= 0) {
            if (w->anim_player[5] == 0) {  // not a looping animation
                func_80011CFC(w->slot, w->anim_id, w->anim_frame, &w->pos, use, mem_s8(mode));
                continue;
            }
            s32 anim = w->anim_id;
            w->anim_id = -1;
            wrestler_set_anim(w, anim, 0);
        }
        func_80011CFC(w->slot, w->anim_id, w->anim_frame, &w->pos, use, mem_s8(mode));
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
    u32 last = 0x8015DD00 + 2u * (u32)(s32)w->slot;  // No Mercy's g_last_anim
    mem_w16(last, (u16)w->anim_id);
    w->anim_id = (s16)anim;
    if ((s16)anim == mem_s16(0x8015DD00 + 2u * (u32)(s32)w->slot))
        return;
    mem_w16(last, (u16)anim);
    u8 *p = w->anim_player;
    anim_player_set(p, w->anim_id);
    if (p[8] == 0)
        p[8] = 1;
    if (p[8] == 255)
        p[8] = p[4];
    if (p[9] == 0)
        p[9] = 1;
    if (p[9] == 255)
        p[9] = p[4];
    if (p[0x13] == 255)
        p[0x13] = p[4];
    if (p[0x10] == 0)
        p[0x10] = 1;
    if (p[0x14] == 0)
        p[0x14] = 1;
    if (p[0x1A] == 0)
        p[0x1A] = p[4];
    w->anim_frame = 0;
    w->anim_frames_left = p[4];
    mem_w32(0x8015DD38 + 4u * (u32)(s32)w->slot, (u32)mode);  // No Mercy's g_anim_mode
}

// N64 0x80140ED8: the head-look lean (`lean`, the N64 address of x, y, z degrees) of a standing
// wrestler (flags8a 0x100) toward its opponent, from the joint at +0x108 of each: y follows the
// angle to it against the facing (0.0879 degrees a unit, at most 8 a frame, +-67.5; held at 0 with
// flags5c 0x08 / 0x20 / 0x40 unless in 7387), x moves toward the pitch to the opponent's joint height
// (func_8013FA64 over the distance; at most 4 a frame, +-30). Returns 1; without flags8a 0x100 the
// lean is zeroed and it returns 0.
// No Mercy: head_look_update (0x8012FBD0). The y hold is inverted: held at 0 when flags5c has 0x68
// (No Mercy: unless location 0x0A), the exception is 7387 (No Mercy 12092); x is aimed by
// func_8013FA64's angle (the y-z line to (0, opponent's joint y, own joint z + distance)) and moves by
// the clamped difference with no |want| test (No Mercy: vec_xz_angle of (out[4] * 1.25, out[1]),
// angle_diff from 1024, negated, then the |want| < |x| snap).
s32 head_look_update(s32 slot, u32 lean) {
    if ((u32)slot >= 4) VP_UNPORTED("slot out of range");  // the original does not check
    Wrestler *w = &g_wrestlers[slot];
    if (!(w->flags8a & 0x100)) {
        mem_wf32(lean + 0, 0.0f);
        mem_wf32(lean + 4, 0.0f);
        mem_wf32(lean + 8, 0.0f);
        return 0;
    }
    struct { f32 a, b, c; s32 angle; } seg;
    s32 opp = w->opponent;
    if ((u32)opp >= 4) VP_UNPORTED("opponent slot out of range");  // the original does not check
    const Vec3 *own = (const Vec3 *)((u8 *)w + 0x108);  // the head-look joint (No Mercy's joints[3])
    const Vec3 *their = (const Vec3 *)((u8 *)&g_wrestlers[opp] + 0x108);
    f32 dist = func_8013F880(own, their, &seg);  // segment_distance
    s32 d = func_8013F67C(seg.angle, w->facing);  // angle_diff
    f32 want = (f32)((f64)d * 0.087890625);
    f32 step = want;
    if (8.0 < (f64)want)
        step = 8.0f;
    if ((f64)want < -8.0)
        step = -8.0f;
    mem_wf32(lean + 4, mem_f32(lean + 4) + step);
    f32 cur = absf(mem_f32(lean + 4));
    if (absf(want) < cur)
        mem_wf32(lean + 4, want);
    if (67.5 < (f64)mem_f32(lean + 4))
        mem_wf32(lean + 4, 67.5f);
    if ((f64)mem_f32(lean + 4) < -67.5)
        mem_wf32(lean + 4, -67.5f);
    if ((w->flags5c & 0x68) && w->anim_id != 7387)
        mem_wf32(lean + 4, 0.0f);
    // The pitch: the y-z line from the own joint to (0, the opponent's joint y, own joint z + distance).
    // The same buffer is passed in and out (func_8013FA64 reads y and z before it writes).
    struct { f32 x, y, z; s32 angle; } tmp;
    tmp.x = 0.0f;
    tmp.y = their->y;
    tmp.z = own->z + dist;
    func_8013FA64(own, (const Vec3 *)&tmp, &tmp);
    f32 lx = mem_f32(lean + 0);
    f32 st = (f32)((f64)tmp.angle * 0.087890625 - (f64)lx);
    if (4.0 < (f64)st)
        st = 4.0f;
    if ((f64)st < -4.0)
        st = -4.0f;
    mem_wf32(lean + 0, lx + st);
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

}  // namespace vpw2
