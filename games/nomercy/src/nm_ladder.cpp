// The ladder match: a standing ladder (Object type2 25, flags 0x100) and the states of the wrestlers
// on it. A climber has held_obj (the ladder), ladder_side (0 / 1), ladder_rung (0-5) and location 0x08,
// and is held in the ladder's climber0 / climber1. ladder_pose runs first in every state on the ladder.
#include "nm_funcs.h"

namespace nm {

namespace {

enum : u32 {
    A_RUNG_POINTS = 0x80146A10,  // s8 x, s8 z per rung, relative to the ladder and its tilt
    // A quad record for segment_hit, which reads its wall from RDRAM. The N64 keeps it on the stack.
};

inline u32 obj_addr(s32 obj) { return A_OBJECTS + 180u * (u32)obj; }
inline Vec3 mem_vec(u32 a) { return {mem_f32(a), mem_f32(a + 4), mem_f32(a + 8)}; }
inline void mem_wvec(u32 a, const Vec3 &v) {
    mem_wf32(a, v.x);
    mem_wf32(a + 4, v.y);
    mem_wf32(a + 8, v.z);
}

inline void ladder_let_go(Wrestler *w) {
    w->location &= (u16)~(location::OnLadder | location::LadderTop);
    mem_w32(obj_addr(w->held_obj) + 0x14 + 4u * (u32)w->ladder_side, (u32)-1);
}

inline bool ladder_falling(const Wrestler *w) { return (mem_u16(obj_addr(w->held_obj) + 0x20) & 0x4000) != 0; }

}  // namespace

// N64 0x8012EF94: the unit normal of the plane through three points.
void plane_normal(const Vec3 *a, const Vec3 *b, const Vec3 *c, Vec3 *out) {
    Vec3 edge_ab, edge_bc;
    vec_sub(a, b, &edge_ab);
    vec_sub(b, c, &edge_bc);
    vec_cross(&edge_ab, &edge_bc, out);
    vec_normalize(out);
}

namespace {


// Probe point `probe` of an object's model record, cut to whole units, x negated, stored at `dest`.
void quad_point(u32 model, s32 probe, u32 dest) {
    u32 point = model + 0x2C + 12u * (u32)probe;
    mem_w16(dest, (u16)-(s32)mem_f32(point));
    mem_w16(dest + 2, (u16)(s32)mem_f32(point + 4));
    mem_w16(dest + 4, (u16)(s32)mem_f32(point + 8));
}

}  // namespace

// N64 0x80143B94: an object's contact faces from its probe points (the model record's +0x2C), written
// as wall records at `out` (48 bytes each: 4 s16 points, the normal at +0x18). By probe count:
// - 2, a long thin object: a rectangle 30 wide around the line between the two points, turned along it
//   (its y from the points' heights).
// - 4: one face (points 2 and 3 swapped).
// - 8: two faces, the second's normal the other way.
// - Other counts: nothing.
// Clears 48 + 1 bytes, not the second record: the N64's second mem_zero is at out + 1.
// Named grapple_contact from World Tour by call graph; it is not that.
void object_contact_faces(s32 obj, u32 out) {
    for (u32 k = 0; k < 49; k++)
        mem_w8(out + k, 0);
    u32 model = A_OBJ_MODELS + 140u * (u32)obj;
    s32 n = mem_s8(model + 1);
    Vec3 corner_a, corner_b, corner_c;
    if (n == 2) {
        Vec3 points[2];
        for (s32 k = 0; k < 2; k++) {
            u32 probe = model + 0x2C + 12u * (u32)k;
            points[k].x = (f32)(-(s32)(s16)(s32)mem_f32(probe));  // truncated to s16, then negated (0x80143C3C)
            points[k].y = (f32)(s16)(s32)mem_f32(probe + 4);
            points[k].z = (f32)(s16)(s32)mem_f32(probe + 8);
        }
        Vec3 mid = {(f32)((f64)(points[0].x + points[1].x) * 0.5), 0.0f,
                    (f32)((f64)(points[0].z + points[1].z) * 0.5)};
        s32 along = angle_to(&points[0], &points[1]);
        f32 half = (f32)((f64)dist_to(&points[0], &points[1]) * 0.5);
        Vec3 corners[4] = {{-15.0f, points[0].y, half}, {15.0f, points[0].y, half},
                           {15.0f, points[1].y, -half}, {-15.0f, points[1].y, -half}};
        for (s32 k = 0; k < 4; k++) {
            point_at_offset(&mid, &corners[k], along, &corners[k]);
            mem_w16(out + 6u * (u32)k, (u16)(s32)corners[k].x);
            mem_w16(out + 6u * (u32)k + 2, (u16)(s32)corners[k].y);
            mem_w16(out + 6u * (u32)k + 4, (u16)(s32)corners[k].z);
        }
    } else if (n == 4 || n == 8) {
        for (s32 k = 0; k < 4; k++)
            quad_point(model, k, out + 6u * (u32)k);
        if (n == 4) {
            for (u32 k = 0; k < 6; k += 2) {
                u16 swapped = mem_u16(out + 12 + k);
                mem_w16(out + 12 + k, mem_u16(out + 18 + k));
                mem_w16(out + 18 + k, swapped);
            }
        }
    } else {
        return;
    }
    vec_from_s16_mem(out, &corner_a);
    vec_from_s16_mem(out + 6, &corner_b);
    vec_from_s16_mem(out + 12, &corner_c);
    Vec3 normal;
    plane_normal(&corner_a, &corner_b, &corner_c, &normal);
    mem_wvec(out + 24, normal);
    if (n != 8)
        return;
    u32 second_face = out + 48;
    for (s32 k = 0; k < 4; k++)
        quad_point(model, k + 4, second_face + 6u * (u32)k);
    vec_from_s16_mem(second_face + 6, &corner_a);
    vec_from_s16_mem(second_face, &corner_b);
    vec_from_s16_mem(second_face + 12, &corner_c);
    plane_normal(&corner_a, &corner_b, &corner_c, &normal);
    mem_wvec(second_face + 24, normal);
}

// N64 0x80144098: the loose object (holder -1, lying, not falling) a vertical segment through `point`
// (from 10 below to 90 above) crosses a face of, either way, or one within `radius` of `point` whose
// position is in that height range; -1 none.
s32 object_at_point(const Vec3 *point, f32 radius) {
    Vec3 top = *point, bottom = *point;
    top.y = (f32)((f64)top.y + 90.0);
    bottom.y = (f32)((f64)bottom.y - 10.0);
    for (s32 j = 0; j < 7; j++) {
        u32 object = obj_addr(j);
        if (mem_s32(object + 8) != -1)
            continue;
        u16 flags = mem_u16(object + 0x20);
        if (!(flags & 4) || (flags & 0x4000))
            continue;
        object_contact_faces(j, A_QUAD_SCRATCH);
        if (segment_hit(&top, &bottom, A_QUAD_SCRATCH, nullptr, nullptr, 0))
            return j;
        if (segment_hit(&bottom, &top, A_QUAD_SCRATCH, nullptr, nullptr, 0))
            return j;
        Vec3 pos = mem_vec(object + 0x44);
        if (!(dist_to(point, &pos) < radius))
            continue;
        if (bottom.y < pos.y && pos.y < top.y)
            return j;
    }
    return -1;
}

// N64 0x80141D70: sets a ladder or other object moving, knocked in the direction `dir` (ignored unless
// it falls).
// - `kind`, how hard, gives the chance in 1000 that it topples: 0, 1, 5 never; 2, 3, 4, 11 always;
//   6, 7 1000, or 250 with someone on it; 8, 9, 10 1000, or 500 with someone on it.
// - Otherwise it shakes (flags 0x2000; a position and angles to shake around in +0x28, for 9-18 frames
//   for kind 0, 20-39 for the others); not while falling.
// - Toppling (flags 0x4000, shaking off, velocity and spin cleared): with nobody on it, thrown along
//   `dir` at 5-7 with drag and the spin doubled. It spins 10-24 a frame (x or z by how `dir` lies
//   against its yaw), growing by a sixth; its base at the ring (90) or floor (0) height.
void object_set_motion(s32 obj, s32 kind, const Vec3 *dir) {
    u32 object = obj_addr(obj);
    bool occupied = mem_s32(object + 0x14) != -1 || mem_s32(object + 0x18) != -1;
    s32 chance = 0;
    switch (kind) {
    case 0: case 1: case 5:
        chance = 0;
        break;
    case 2: case 3: case 4: case 11:
        chance = 1000;
        break;
    case 6: case 7:
        chance = occupied ? 250 : 1000;
        break;
    case 8: case 9: case 10:
        chance = occupied ? 500 : 1000;
        break;
    default:
        // A kind outside 0-11 (an unsigned test at 0x80141DCC, so negatives too) skips the jump table
        // and calls chance_check with a3 as it came in: none of the callers passes a fourth argument,
        // so the chance would be whatever the caller left in a3. Not reached: all eleven callers pass
        // 0-11 (constants, or 1 / 2, 4-8 and 10 / 11 picked at 0x8012AEC8, 0x80121364 and 0x80111768).
        NM_UNDECOMPILED("object_set_motion: a kind above 11");
    }
    auto save_base = [&]() {
        for (u32 k = 0; k < 7; k++)
            mem_w32(object + 0x28 + 4 * k, mem_u32(object + 0x44 + 4 * k));
    };
    if (!chance_check(chance)) {
        u16 flags = mem_u16(object + 0x20);
        if (flags & 0x4000)
            return;
        mem_w16(object + 0x20, (u16)(flags | 0x2000));
        s32 shake_frames = kind == 0 ? rand_pool_next() % 10 + 9 : rand_pool_next() % 20 + 20;
        mem_w32(object + 0x24, (u32)shake_frames);
        save_base();
        return;
    }
    mem_w16(object + 0x20, (u16)((mem_u16(object + 0x20) | 0x4000) & 0xDFFF));
    for (u32 k = 0; k < 56; k++)
        mem_w8(object + 0x60 + k, 0);
    s32 spin = rand_pool_next() % 15 + 10;
    if (mem_s32(object + 0x14) == -1 && mem_s32(object + 0x18) == -1) {
        Vec3 velocity = *dir;
        vec_normalize(&velocity);
        spin <<= 1;
        vec_scale(&velocity, (f32)(rand_pool_next() % 3 + 5), &velocity);
        mem_wf32(object + 0x60, velocity.x);
        mem_w32(object + 0x64, 0);
        mem_wf32(object + 0x68, velocity.z);
        mem_wf32(object + 0x7C, (f32)(-((f64)velocity.x * 0.025)));
        mem_wf32(object + 0x84, (f32)(-((f64)velocity.z * 0.025)));
    }
    s32 yaw_diff =
        angle_diff(-angle_add(mem_s32(object + 0x58), mem_s32(object + 0x5C)), vec_xz_angle(dir->x, dir->z));
    s32 abs_diff = abs_i(yaw_diff);
    if (abs_diff >= 285 && abs_diff < 1763)
        mem_w32(object + 0x6C, (u32)(yaw_diff > 0 ? -spin : spin));
    else
        mem_w32(object + 0x70, (u32)(abs_diff < 1025 ? spin : -spin));
    mem_w32(object + 0x88, (u32)(s32)((f64)mem_s32(object + 0x6C) * 0.16666666666666666));
    mem_w32(object + 0x8C, (u32)(s32)((f64)mem_s32(object + 0x70) * 0.16666666666666666));
    save_base();
    mem_wf32(object + 0x2C, 153.0 <= (f64)mem_f32(object + 0x2C) ? 90.0f : 0.0f);
}

// N64 0x80025674 (main segment): starts the ladder's hinge moving (ladder_hinge_update): `fold` nonzero folds the
// legs, 0 opens them, over `frames` frames; the angle 0x80089030 is clamped to 0-9.5 degrees.
void ladder_hinge_start(s32 fold, s32 frames) {
    mem_w8(0x80089037, 1);
    mem_w16(0x80089034, (u16)(fold & 0xFF));
    mem_w8(0x80089036, (u8)frames);
    f32 timer = mem_f32(0x80089030);
    if (9.5f < timer)
        mem_wf32(0x80089030, 9.5f);
    else if (timer < 0.0f)
        mem_wf32(0x80089030, 0.0f);
}

// N64 0x80142190: a ladder's frame (type2 25).
// - Standing and set up: on frame 23 after it was set up it topples unless its owner is still setting
//   it up (0x8D: its legs open, flags 0x8000), either way along its yaw by chance.
// - Shaking (flags 0x2000): in turns of 4 frames, a new random x / z within 1.25 of the base each
//   frame, then the base itself.
// - Toppling (0x4000): moves and spins, against the arena (object_fly), with the x tilt going to 0 or
//   2048 and z to +-1024, pivoting on its base 126 below; once a quarter turn over (flat) it falls
//   loose (flags 0x18, down at 5.25, gravity 1.75, release_pos +0xA8 set 90 above where it is).
void ladder_object_update(s32 obj) {
    u32 object = obj_addr(obj);
    if (mem_s32(object + 4) != 25)
        return;
    u16 flags = mem_u16(object + 0x20);
    if ((flags & 0x100) && !(flags & 0x4000)) {
        s32 set_up_frames = mem_s32(object + 0x1C) + 1;
        mem_w32(object + 0x1C, (u32)set_up_frames);
        if (set_up_frames == 23) {
            if (g_wrestlers[mem_s32(object + 0xC)].state == state::LadderSetUp) {
                ladder_hinge_start(0, 4);
                mem_w16(object + 0x20, (u16)(mem_u16(object + 0x20) | 0x8000));
            } else {
                s32 topple_angle = -angle_add(mem_s32(object + 0x58), mem_s32(object + 0x5C));
                if (chance_check(500))
                    topple_angle = angle_add(topple_angle, 2048);
                Vec3 direction;
                vec_from_angle(topple_angle, 1.0f, &direction);
                object_set_motion(obj, 2, &direction);
            }
        }
    }
    if (mem_u16(object + 0x20) & 0x2000) {
        if (mem_s32(object + 0x24) & 4) {
            mem_wf32(object + 0x44, (f32)((f64)(mem_f32(object + 0x28) + (f32)(rand_pool_next() % 3)) - 1.25));
            mem_wf32(object + 0x4C, (f32)((f64)(mem_f32(object + 0x30) + (f32)(rand_pool_next() % 3)) - 1.25));
        } else {
            mem_wf32(object + 0x44, mem_f32(object + 0x28));
            mem_wf32(object + 0x4C, mem_f32(object + 0x30));
        }
        s32 shake_frames = mem_s32(object + 0x24) - 1;
        mem_w32(object + 0x24, (u32)shake_frames);
        if (shake_frames < 0)
            mem_w16(object + 0x20, (u16)(mem_u16(object + 0x20) & 0xDFFF));
    }
    if (!(mem_u16(object + 0x20) & 0x4000))
        return;
    Vec3 pos = mem_vec(object + 0x44), base = mem_vec(object + 0x28), velocity = mem_vec(object + 0x60),
         accel = mem_vec(object + 0x7C), fly_push;
    vec_add(&pos, &velocity, &pos);
    vec_add(&base, &velocity, &base);
    vec_add(&velocity, &accel, &velocity);
    mem_wvec(object + 0x44, pos);
    mem_wvec(object + 0x28, base);
    mem_wvec(object + 0x60, velocity);
    object_fly(obj, &fly_push);
    vec_add(&pos, &fly_push, &pos);
    vec_add(&base, &fly_push, &base);
    mem_wvec(object + 0x44, pos);
    mem_wvec(object + 0x28, base);
    for (u32 k = 0; k < 3; k++)
        mem_w32(object + 0x50 + 4 * k,
                (u32)angle_add(mem_s32(object + 0x50 + 4 * k), mem_s32(object + 0x6C + 4 * k)));
    for (u32 k = 0; k < 3; k++)
        mem_w32(object + 0x6C + 4 * k,
                (u32)angle_add(mem_s32(object + 0x6C + 4 * k), mem_s32(object + 0x88 + 4 * k)));
    s32 angle_x = mem_s32(object + 0x50);
    if (angle_x >= 0)
        mem_w32(object + 0x50, angle_x < 1024 ? 0u : 2048u);
    if (mem_s32(object + 0x54) >= 1024)
        mem_w32(object + 0x54, 1024);
    if (mem_s32(object + 0x54) < -1023)
        mem_w32(object + 0x54, (u32)-1024);
    Vec3 tip = ladder_point(object, 0.0f, 126.0f);
    vec_add(&base, &tip, &pos);
    mem_wvec(object + 0x44, pos);
    if (mem_s32(object + 0x50) < 0 && (u32)(mem_s32(object + 0x54) + 1023) < 2047)
        return;
    mem_w16(object + 0x20, 24);
    Vec3 previous = pos;
    previous.y = (f32)((f64)previous.y + 90.0);
    mem_wvec(object + 0xA8, previous);
    mem_wf32(object + 0x64, -5.25f);
    mem_wf32(object + 0x80, -1.75f);
}

// N64 0x8012A400: while on a ladder (location 0x08).
// - action_flags 0x01 while it falls.
// - The wrestler at its rung point (0x80146A10, x mirrored on side 1), facing and tilted with the ladder
//   (mirrored on side 1).
// - Returns 1 with the wrestler thrown off (0xBC, from 20 a frame) when the ladder is flying (flags 0x08).
s32 ladder_pose(Wrestler *w) {
    if (!(w->location & location::OnLadder))
        return 0;
    u32 object = obj_addr(w->held_obj);
    if (mem_u16(object + 0x20) & 0x4000)
        w->action_flags |= action_flags::Busy;
    u32 rung_point = A_RUNG_POINTS + 2u * (u32)w->ladder_rung;
    f32 x = (f32)mem_s8(rung_point);
    bool side1 = w->ladder_side == 1;
    if (side1)
        x = -x;
    Vec3 offset = ladder_point(object, x, (f32)mem_s8(rung_point + 1)), base = mem_vec(object + 0x44);
    vec_add(&base, &offset, &w->pos);
    s32 ladder_facing = -angle_add(mem_s32(object + 0x58), mem_s32(object + 0x5C));
    w->facing = ladder_facing;
    if (side1)
        w->facing = angle_add(ladder_facing, 2048);
    s32 ladder_tilt_x = mem_s32(object + 0x54);
    w->tilt_x = side1 ? -ladder_tilt_x : ladder_tilt_x;
    s32 ladder_tilt_z = angle_add(-mem_s32(object + 0x50), -1024);
    w->tilt_z = side1 ? -ladder_tilt_z : ladder_tilt_z;
    if (!(mem_u16(object + 0x20) & 8))
        return 0;
    w->step_vec = {0.0f, -20.0f, 0.0f};
    wrestler_set_state_now(w, state::LadderThrownOff);
    return 1;
}

// N64 0x8012A648: states 0xAE / 0xB1, on the ladder taking input.
// - Each frame the idle by rung, not state: 12971 (idle on the ladder) below rung 5, 12989 (idle near
//   the top) at rung 5.
// - Step 0 clears the hold count, which counts frames with up or down held (0xC00) and clears when
//   neither is.
// - Step 1, not while it falls, after the target switch. Down with C-down or C-up jumps off (0xB6).
// - On the ladder (0xAE): B strikes (0xB9); up climbs (0xAC, 0xAF to the top from rung 4); down with the
//   count at 16+ climbs down (0xAD, or off 0xAB from rung 0 or 1).
// - At the top (0xB1): up with the count at 16+ reaches for the prize (0xBD), down with the count at 16+
//   climbs down (0xB0), A readies a dive (0xB8), B strikes (0xB7), R guards (0x4C step 5).
void state_AE_ladder_control(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->pose_flags |= pose_flags::HeadLook;
    wrestler_set_anim(w, w->ladder_rung == 5 ? 12989 : 12971, 0);
    if (ladder_pose(w))
        return;
    if (w->state_step == 0) {
        w->aux_timer = 0;
        w->state_step++;
        return;
    }
    if (w->state_step != 1)
        return;
    if (ladder_falling(w))
        return;
    if (opponent_switch_nearest(w, ctx->pressed))
        return;
    u16 buttons = ctx->buttons;
    if ((buttons & btn::DDown) && (buttons & (btn::CUp | btn::CDown))) {
        wrestler_set_state_now(w, state::LadderJumpOff);
        return;
    }
    if (buttons & (btn::DUp | btn::DDown))
        w->aux_timer = (u16)(w->aux_timer + 1);
    else
        w->aux_timer = 0;
    bool held_long = (s16)w->aux_timer >= 16;
    if (w->state == state::OnLadderTop) {
        if ((buttons & btn::DUp) && held_long)
            wrestler_set_state_now(w, state::LadderReachForPrize);
        else if ((buttons & btn::DDown) && held_long)
            wrestler_set_state_now(w, state::LadderLeaveTop);
        else if (buttons & btn::A)
            wrestler_set_state_now(w, state::LadderClimbToDive);
        else if (buttons & btn::B)
            wrestler_set_state_now(w, state::LadderTopStrike);
        else if (buttons & btn::R) {
            wrestler_set_state_now(w, state::Blocking);
            w->state_step = 5;
        }
        return;
    }
    if (buttons & btn::B)
        wrestler_set_state_now(w, state::LadderRungStrike);
    else if (buttons & btn::DUp)
        wrestler_set_state_now(w, w->ladder_rung < 4 ? state::LadderClimbUp : state::LadderClimbToTop);
    else if ((buttons & btn::DDown) && held_long)
        wrestler_set_state_now(w, w->ladder_rung < 2 ? state::LadderGetOff : state::LadderClimbDown);
}

// N64 0x8012A888: state 0xAA, getting on the ladder (input_ladder_climb).
// - Step 0: anim_pick's walk, the side taken, rung 0, to 80 out along the side's normal, facing it.
// - Step 1 walks there (action_flags 0x01; the ladder falling meanwhile: off, standing); then 12967, starting
//   the climb onto the bottom rung.
// - Steps 1-2: the bounds push moves the ladder too.
// - Step 2 (location 0x08): ladder_pose, each end of the events up a rung.
void state_AA_ladder_climb(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    auto push_ladder = [&]() {
        Vec3 before = w->pos, moved, ladder_pos = mem_vec(obj_addr(w->held_obj) + 0x44);
        keep_in_bounds_self(ctx->self, 8.0f, 0, 2);
        vec_sub(&before, &w->pos, &moved);
        vec_add(&ladder_pos, &moved, &ladder_pos);
        mem_wvec(obj_addr(w->held_obj) + 0x44, ladder_pos);
    };
    switch (w->state_step) {
    case 0: {
        wrestler_set_anim(w, anim_pick(ctx, 0, 0), 3);
        u32 object = obj_addr(w->held_obj);
        mem_w32(object + 0x14 + 4u * (u32)w->ladder_side, (u32)(s32)w->slot);
        w->ladder_rung = 0;
        object_contact_faces(w->held_obj, A_QUAD_SCRATCH);
        Vec3 normal = mem_vec(A_QUAD_SCRATCH + 48u * (u32)w->ladder_side + 24), offset, target,
             ladder_pos = mem_vec(object + 0x44);
        vec_scale(&normal, 80.0f, &offset);
        vec_add(&ladder_pos, &offset, &target);
        target.y = w->pos.y;
        ground_approach_plan(ctx, &target, 0);
        w->lockup_facing = angle_add(vec_xz_angle(normal.x, normal.z), 2048);
        w->state_step++;
        [[fallthrough]];
    }
    case 1: {
        w->action_flags |= action_flags::Busy;
        s32 done = ground_approach_plan(ctx, nullptr, 1);
        done += wrestler_turn_toward(w, w->lockup_facing, 227, 0);
        if (done == 2) {
            if (ladder_falling(w)) {
                mem_w32(obj_addr(w->held_obj) + 0x14 + 4u * (u32)w->ladder_side, (u32)-1);
                wrestler_set_state_now(w, state::Standing);
                return;
            }
            wrestler_set_anim(w, 12967, 2);
            w->state_step++;
        }
        push_ladder();
        return;
    }
    case 2:
        w->location |= location::OnLadder;
        push_ladder();
        if (ladder_pose(ctx->self))
            return;
        if (move_event(ctx, 0))
            w->ladder_rung++;
        return;
    default:
        return;
    }
}

// N64 0x8012ABD4: state 0xAB, off the ladder at the bottom (12968): at the end on the ring (90) or floor.
void state_AB_ladder_off(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->location &= (u16)~location::OnLadder;
    mem_w32(obj_addr(w->held_obj) + 0x14 + 4u * (u32)w->ladder_side, (u32)-1);
    keep_in_bounds_self(w, 4.0f, 0, 2);
    wrestler_set_anim(w, 12968, 6);
    if (move_event(ctx, 0))
        w->pos.y = (w->location & location::InRing) ? 90.0f : 0.0f;
}

// N64 0x8012AC9C: state 0xAC, a rung up (12969).
void state_AC_ladder_up(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (ladder_pose(w))
        return;
    wrestler_set_anim(w, 12969, 6);
    if (move_event(ctx, 0))
        w->ladder_rung++;
}

// N64 0x8012ACFC: state 0xAD, a rung down (12970).
void state_AD_ladder_down(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (ladder_pose(w))
        return;
    wrestler_set_anim(w, 12970, 6);
    if (move_event(ctx, 0))
        w->ladder_rung--;
}

// N64 0x8012AD5C: state 0xAF, up onto the top (12987, reaching up near the top; location 0x10 at the end).
void state_AF_ladder_top(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (ladder_pose(w))
        return;
    wrestler_set_anim(w, 12987, 6);
    if (move_event(ctx, 0)) {
        w->ladder_rung++;
        w->location |= location::LadderTop;
    }
}

// N64 0x8012ADCC: state 0xB0, down from the top (12988; location 0x10 off at the end).
void state_B0_ladder_top_leave(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (ladder_pose(w))
        return;
    wrestler_set_anim(w, 12988, 6);
    if (move_event(ctx, 0)) {
        w->ladder_rung--;
        w->location &= (u16)~location::LadderTop;
    }
}

// N64 0x8012AE3C: state 0xB2, hit on the ladder.
// - Step 0: the damage unless scratch_flags 0x04; the ladder rocks along the facing (object_set_motion 1,
//   or 2 on scratch_flags 0x02). Falls (0xB3) when scratch_flags 0x01, on chance_roll kind 19, or when
//   just reaching for the prize (came from 0xBD); otherwise holds on (12978, 12995 at the top).
// - Step 1 the events.
void state_B2_ladder_knocked(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (ladder_pose(ctx->self))
        return;
    switch (w->state_step) {
    case 0: {
        if (!(w->scratch_flags & 4))
            apply_damage(ctx->rec_a, w);
        s32 kind = (w->scratch_flags & 2) ? 2 : 1;
        Vec3 direction;
        vec_from_angle(w->facing, 1.0f, &direction);
        object_set_motion(w->held_obj, kind, &direction);
        if ((w->scratch_flags & 1) || chance_roll(w, ctx->rec_a, 19) || w->prev_state == 189) {
            wrestler_set_state_now(w, state::LadderFallOff);
            return;
        }
        wrestler_set_anim(w, w->ladder_rung == 5 ? 12995 : 12978, 6);
        w->state_step++;
        return;
    }
    case 1:
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8012AF68: states 0xB3 / 0xB5, falling off the ladder.
// - Step 0: it rocks (object_set_motion 1), 12979 (0xB3, knocked off) / 12984 (0xB5, pulled off:
//   falling off), off it.
// - Step 1 near the animation's end the next one, falling at 20 a frame.
// - Step 2 down (3 a frame faster) to pelvis height 100 in the ring or 10 on the floor, then the next,
//   on the ground.
// - Step 3 the events (0x25A / 0x25B).
void state_B3_ladder_fall(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        object_set_motion(w->held_obj, 1, nullptr);
        wrestler_set_anim(w, w->state == state::LadderFallOff ? 12979 : 12984, 9);
        ladder_let_go(w);
        w->state_step++;
        return;
    case 1:
        if (w->anim_frames_left != 1)
            return;
        w->step_vec = {0.0f, -20.0f, 0.0f};
        wrestler_set_anim(w, w->anim_id + 1, 9);
        wrestler_set_step(w, 2);
        return;
    case 2: {
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        wrestler_translate(w, &w->step_vec);
        w->step_vec.y = (f32)((f64)w->step_vec.y + -3.0);
        f32 land_height = (w->location & location::InRing) ? 100.0f : 10.0f;
        if (!(w->point_120.y <= land_height))
            return;
        w->pos.y = (f32)((f64)land_height - 10.0);
        wrestler_set_anim(w, w->anim_id + 1, 1);
        wrestler_set_step(w, 3);
        return;
    }
    case 3:
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        move_event(ctx, w->state == state::LadderFallOff ? 0x25A : 0x25B);
        return;
    default:
        return;
    }
}

// N64 0x8012B17C: state 0xB4, pulling a climber off the ladder by a grapple (the climber falls in 0xB5):
// 12982, grabbing them and smashing them down; from the apron 12983, a one-handed pull down.
void state_B4_ladder_pull_off(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->location & location::OnApron)
        wrestler_set_anim(w, 12983, 2);
    else
        wrestler_set_anim(w, 12982, 3);
    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
    move_event(ctx, 0);
}

// N64 0x8012B1EC: state 0xB6, jumping off the ladder (12972, the jump starting; the ladder rocks).
// - Step 1 near its end, down at 20 a frame, 3 faster each (12973 in step 2: in the air, hands out, legs
//   balanced) until joint 13 is at 100 in the ring or 10 on the floor.
// - Step 3 12974 (a small duck, landing) and the events.
void state_B6_ladder_jump(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 12972, 9);
        object_set_motion(ctx->self->held_obj, 1, nullptr);
        ladder_let_go(w);
        w->state_step++;
        return;
    case 1:
        if (w->anim_frames_left != 1)
            return;
        w->step_vec = {0.0f, -20.0f, 0.0f};
        wrestler_set_step(w, 2);
        return;
    case 2: {
        wrestler_set_anim(w, 12973, 9);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        wrestler_translate(w, &w->step_vec);
        w->step_vec.y = (f32)((f64)w->step_vec.y + -3.0);
        f32 land_height = (w->location & location::InRing) ? 100.0f : 10.0f;
        if (!(w->joints[13].y <= land_height))
            return;
        w->pos.y = (f32)((f64)land_height - 10.0);
        wrestler_set_step(w, 3);
        return;
    }
    case 3:
        wrestler_set_anim(w, 12974, 1);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8012B3D8: state 0xB7, a punch across the top (generic move 87, 12992; strike_hit_test kind 26).
// A blocking target counters it (strike_counter_check): the target to 0xBA, this striker to 0xBB.
void state_B7_ladder_strike(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (ladder_pose(ctx->self))
        return;
    switch (w->state_step) {
    case 0:
        wrestler_set_generic_move(w, 87);
        wrestler_set_anim(w, 12992, 6);
        w->state_step++;
        return;
    case 1: {
        s32 target = strike_hit_test(w, 0, 26);
        if (target != -1) {
            w->state_step++;
            strike_land(w, target, strike_flags::Weak);
        }
        move_event(ctx, 0);
        return;
    }
    case 2:
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8012B4B0: state 0xB9, a strike from a rung: by the angle to the opponent, ahead or behind (within
// 170 of either) generic move 86 and 12977, to one side (diff >= 0) 85 / 12976, the other 84 / 12975; kind 25.
void state_B9_ladder_mid_strike(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (ladder_pose(ctx->self))
        return;
    switch (w->state_step) {
    case 0: {
        s32 facing_diff = angle_diff(w->facing, w->facing_to_opponent);
        s32 abs_diff = abs_i(facing_diff);
        s32 variant = (abs_diff < 1878 && abs_diff >= 170) ? (facing_diff >= 0 ? 1 : 0) : 2;
        wrestler_set_generic_move(w, variant | 0x54);
        wrestler_set_anim(w, 12975 + variant, 6);
        w->state_step++;
        return;
    }
    case 1: {
        s32 target = strike_hit_test(w, 0, 25);
        if (target != -1) {
            w->state_step++;
            strike_land(w, target, strike_flags::Weak);
        }
        move_event(ctx, 0);
        return;
    }
    case 2:
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8012B5DC: state 0xBA, blocking a top strike (0xB7) and countering it (strike_counter_check): a shove
// across the top (12993), at the events' end its own strike 0xB7.
void state_BA_ladder_top_shove(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (ladder_pose(w))
        return;
    wrestler_set_anim(w, 12993, 6);
    if (move_event(ctx, 0))
        wrestler_set_state_now(w, state::LadderTopStrike);
}

// N64 0x8012B638: state 0xBB, yanked at the top (12994, events 92).
void state_BB_ladder_top_yank(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (ladder_pose(w))
        return;
    wrestler_set_anim(w, 12994, 6);
    move_event(ctx, 92);
}

// N64 0x8012B680: state 0xB8, climbing to dive off the top.
// - Step 0: back to 0xB1 if another in the match is at this or the prize (0xB8, 0xBD), or no dive is
//   available (climb_check); else the move and 12996, climbing onto the very top.
// - Step 1 near its end, unless the ladder falls (step 2: nothing), the dive (states 0x79-0x7D).
void state_B8_ladder_climb_top(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (ladder_pose(ctx->self))
        return;
    if (w->state_step == 0) {
        for (s32 i = 0; i < 4; i++) {
            const Wrestler *other = &g_wrestlers[i];
            if (other->roster_id != -1 && i != ctx->slot
                && (other->state == state::LadderClimbToDive || other->state == state::LadderReachForPrize)) {
                wrestler_set_state(w, state::OnLadderTop);
                return;
            }
        }
        s32 dive_move = climb_check(w, ctx->rec_a);
        if (!dive_move) {
            wrestler_set_state(w, state::OnLadderTop);
            return;
        }
        w->move_num = (s16)dive_move;
        wrestler_set_anim(w, 12996, 6);
        w->state_step++;
        return;
    }
    if (w->state_step != 1)
        return;
    if (!(w->anim_frames_left < 2))
        return;
    if (ladder_falling(w)) {
        w->state_step = 2;
        return;
    }
    s32 dive_move = climb_check(w, ctx->rec_a);
    wrestler_start_move(w, ctx->slot, dive_move ? dive_move : w->move_num);
    s32 dive_state;
    switch (w->move_num) {
    case 256: case 257: dive_state = state::TurnbuckleDiveMoves256And257; break;
    case 263: case 264: dive_state = state::TurnbuckleDiveMoves263And264; break;
    case 261: case 262: dive_state = state::TurnbuckleDiveMoves261And262; break;
    case 279: dive_state = state::TurnbuckleDiveMove279; break;
    case 280: dive_state = state::TurnbuckleDiveMove280; break;
    default:
        // Another move_num (the table at 0x80150FA8 covers 256-280) passes s1 to wrestler_set_state_now
        // at 0x8012B854 unset: this handler never writes s1 on that path, so the state would be the
        // dispatcher's leftover s1. Not reached: move_num was just set by wrestler_start_move to
        // climb_check's dive or to the one stored at step 0 (also a nonzero climb_check result), and
        // climb_check only returns 256, 257, 261-264, 279 or 280.
        NM_UNDECOMPILED("state_B8: a dive of no state");
    }
    wrestler_set_state_now(w, dive_state);
}

// N64 0x8012B86C: state 0xBC, thrown off a ladder that flew (ladder_pose).
// - Step 0 down (3 a frame faster from 20) to pelvis height 100 in the ring or 10 on the floor, off it.
// - Step 1 the landing by its tilt (13002 + 0-3: flat on the back or front, or to a side), hurt by
//   itself (generic move 81).
// - Step 2 the events (512).
// Was state_BC_ladder_c_up.
void state_BC_ladder_thrown_off(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        wrestler_translate(w, &w->step_vec);
        w->step_vec.y = (f32)((f64)w->step_vec.y + -3.0);
        f32 land_height = (w->location & location::InRing) ? 100.0f : 10.0f;
        if (!(w->point_120.y <= land_height))
            return;
        ladder_let_go(w);
        w->pos.y = (f32)((f64)land_height - 10.0);
        wrestler_set_step(w, 1);
        return;
    }
    case 1: {
        s32 landing;
        if ((s32)absf((f32)angle_diff(0, w->tilt_x)) < 513)
            landing = w->tilt_z > 0 ? 3 : 1;
        else
            landing = w->tilt_x < 1 ? 2 : 0;
        wrestler_set_anim(w, 13002 + landing, 1);
        wrestler_set_generic_move(w, 81);
        hit_move_copy(w, w);
        apply_damage(w, w);
        w->state_step++;
        [[fallthrough]];
    }
    case 2:
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 512);
        return;
    default:
        return;
    }
}

// N64 0x8012BA50: state 0xBD, reaching for the prize.
// - Step 0: back to 0xB1 if another is readying a dive from the top (0xB8).
// - Step 1 the reach up from the top (12997); near its end the mash count, slide_frames = 40 - spirit / 5,
//   and step 3 with the ladder within 30 of the ring's centre (else step 2, 13001, the events: it is not
//   under the prize).
// - Step 3, straining for it (12998), not while the ladder falls: each press of A, B, L or R takes one
//   off; below 0 step 4. Having lost itself (end_flags 0x801), or holding down for 16 frames, back to
//   step 2.
// - Step 4 the big step and reach (12999), not while the ladder falls: back to step 2 if any wrestler has
//   lost (end_flags 0x801); near its end the opponent loses (end_flags 0x800, pair_other this one), off
//   the ladder, the prize in the hand (held_obj 3, weapon_pick_type 8), step 5.
// - Step 5 (13000): the win message 2 frames before the end, at the end it lets the prize go on the ring
//   (90) or floor.
// (The tags of 13000 'fail to grab' and 13001 'big grasp' are swapped: the replay of a won ladder match plays 13000
// after the grab, with the win message.)
void state_BD_ladder_grab_prize(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (ladder_pose(w))
        return;
    switch (w->state_step) {
    case 0:
        for (s32 i = 0; i < 4; i++) {
            const Wrestler *other = &g_wrestlers[i];
            if (other->roster_id != -1 && i != ctx->slot && other->state == state::LadderClimbToDive) {
                wrestler_set_state(w, state::OnLadderTop);
                return;
            }
        }
        w->state_step++;
        [[fallthrough]];
    case 1: {
        wrestler_set_anim(w, 12997, 6);
        if (!(w->anim_frames_left < 2))
            return;
        w->aux_timer = 0;
        w->slide_frames = (s16)(40 - w->spirit / 5);
        u32 object = obj_addr(w->held_obj);
        wrestler_set_step(w, (f64)vec2_len(mem_f32(object + 0x44), mem_f32(object + 0x4C)) < 30.0 ? 3 : 2);
        return;
    }
    case 2:
        wrestler_set_anim(w, 13001, 6);
        move_event(ctx, 0);
        return;
    case 3:
        wrestler_set_anim(w, 12998, 0);
        if (ladder_falling(w))
            return;
        if (w->end_flags & (end_flags::Out | end_flags::LadderLost)) {
            wrestler_set_step(w, 2);
            return;
        }
        if (w->slide_frames < 0) {
            wrestler_set_step(w, 4);
            return;
        }
        if (ctx->pressed & (btn::A | btn::B | btn::L | btn::R))
            w->slide_frames = (s16)(w->slide_frames - 1);
        if (!(ctx->buttons & btn::DDown)) {
            w->aux_timer = 0;
            return;
        }
        w->aux_timer = (u16)(w->aux_timer + 1);
        if ((s16)w->aux_timer >= 16)
            wrestler_set_step(w, 2);
        return;
    case 4: {
        wrestler_set_anim(w, 12999, 6);
        if (ladder_falling(w))
            return;
        for (s32 i = 0; i < 4; i++) {
            const Wrestler *other = &g_wrestlers[i];
            if (other->roster_id != -1 && (other->end_flags & (end_flags::Out | end_flags::LadderLost))) {
                wrestler_set_step(w, 2);
                return;
            }
        }
        if (!(w->anim_frames_left < 2))
            return;
        ctx->rec_a->end_flags |= end_flags::LadderLost;
        ctx->rec_a->pair_other = w->slot;
        ladder_let_go(w);
        object_set_motion(w->held_obj, 1, nullptr);
        w->held_obj = 3;
        weapon_pick_type(w, 8);
        wrestler_set_step(w, 5);
        return;
    }
    case 5:
        wrestler_set_anim(w, 13000, 0);
        if (w->anim_frame == w->anim_player.frame_count - 2)
            host_hud("ladder_message", 0, 0);
        if (move_event(ctx, 0)) {
            weapon_release(w, 1);
            w->pos.y = (w->location & location::InRing) ? 90.0f : 0.0f;
        }
        return;
    default:
        return;
    }
}

// N64 0x80143750: state 0x8D, standing a carried ladder up (12965): near the end it counts as set up
// (flags 0x100), put down in place (weapon_release 2) rocking; 12966 and the events.
void state_8D_ladder_set_up(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
    switch (w->state_step) {
    case 0: {
        wrestler_set_anim(w, 12965, 3);
        if (w->anim_frames_left > 0)
            return;
        u32 object = obj_addr(w->held_obj);
        mem_w16(object + 0x20, (u16)(mem_u16(object + 0x20) | 0x100));
        weapon_release(w, 2);
        object_set_motion(w->held_obj, 0, nullptr);
        wrestler_set_step(w, 1);
        return;
    }
    case 1:
        wrestler_set_anim(w, 12966, 0);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80143840: state 0x8E, putting the held object into the ring from the floor (12461 by its kind; the slide
// to 55 from the wall): at frame 10 it lets go (weapon_release 2). Only this wrestler takes part; "pair" is the
// placement helper it uses.
void state_8E_object_pair_move(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, weapon_anim_family(w, 0) + 12461, 2);
        pair_scripted_place(w, nullptr);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (pair_slide_step(w, nullptr))
            w->state_step++;
        return;
    case 2:
        if (w->anim_frame == 10)
            weapon_release(w, 2);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x80143A34: state 0x91, picking a weapon up off the steps or a wall (11901, by its tag a grab from
// over the crowd barrier; the slide to 55, the animation's strike window one frame wider each way).
// - Step 2, within it, an object at the hand (joint 18, joints[16], within 100) goes in the hand
//   (weapon_pick_type 8, 12466 by its kind), step 3.
// - Steps 2-3 the events.
void state_91_weapon_pickup(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 11901, 2);
        w->anim_player.hit_start--;
        w->anim_player.hit_end++;
        pair_scripted_place(w, nullptr);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (pair_slide_step(w, nullptr))
            w->state_step++;
        return;
    case 2:
        if (!(w->anim_frame < w->anim_player.hit_start) && !(w->anim_player.hit_end < w->anim_frame)) {
            s32 found = object_at_point(&w->joints[16], 100.0f);
            if (found != -1) {
                w->held_obj = found;
                weapon_pick_type(w, 8);
                wrestler_set_anim(w, weapon_anim_family(w, w->weapon_flags) + 12466, 3);  // v1 is weapon_pick_type's leftover: the new weapon_flags
                w->state_step++;
            }
        }
        move_event(ctx, 0);
        return;
    case 3:
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x8012DCC0: opens the arena's walls where something stood.
// - 0-1: the ring steps at the (+x, +z) and (-x, -z) corners, 5-6: two boxes in backstage area 24, when
//   lifted (state_8C_lift_object).
// - 2-4: the breakable tables at 0x40 / 0x100 / 0x200, when a move breaks one (move_table_break); also
//   clears the table's floor-table entry.
// - 0-2 relink a wall list past the removed walls, 3-6 point the wall group at a lone wall out of reach.
void arena_zones_swap(s32 place) {
    switch (place) {
    case 0:
        mem_w32(0x8014762C, 0x801475A0);
        mem_w32(0x8014765C, A_APRON_WALL_POS_X);
        break;
    case 1:
        mem_w32(0x8014774C, 0x801476C0);
        mem_w32(0x8014777C, A_APRON_WALL_NEG_X);
        mem_w32(A_WALLGROUP_APRON_LAST, A_APRON_WALL_NEG_X);
        break;
    case 2:
        mem_w32(0x80147214, 0x80147218);
        mem_w32(A_FLOOR_AREA0_PLACE40_GROUP, 0);
        break;
    case 3:
        mem_w32(A_WALLGROUP_PLACE100, 0x8014B530);
        mem_w32(A_WALLGROUP_PLACE100_LAST, 0x8014B530);
        mem_w32(A_FLOOR_AREA12, 0);
        mem_w32(A_AI_WALLSET_AREA12_PLACE100, 0);
        break;
    case 4:
        mem_w32(A_WALLGROUP_PLACE200, 0x8014C2B8);
        mem_w32(A_WALLGROUP_PLACE200_LAST, 0x8014C2B8);
        mem_w32(A_FLOOR_AREA15, 0);
        break;
    case 5:
        mem_w32(A_WALLGROUP_OBJ5, 0x8014C2B8);
        mem_w32(A_WALLGROUP_OBJ5_LAST, 0x8014C2B8);
        break;
    case 6:
        mem_w32(A_WALLGROUP_OBJ6, 0x8014C2B8);
        mem_w32(A_WALLGROUP_OBJ6_LAST, 0x8014C2B8);
        break;
    default:
        break;
    }
}

// N64 0x8001B1D8 (main segment): hides the three render nodes of one of the two ring steps.
void ring_steps_hide(s32 group) {
    u32 nodes = 0x8007B098 + 660u * (u32)group;
    for (u32 k = 0; k < 3; k++)
        mem_w8(nodes + 220 * k, (u8)(mem_u8(nodes + 220 * k) | 0x80));
}

// N64 0x8001F264 (main segment): the same for a group's five nodes of another table.
void effect_group_show(s32 group) {
    u32 nodes = 0x8007EC78 + 1100u * (u32)group;
    for (u32 k = 0; k < 5; k++)
        mem_w8(nodes + 220 * k, (u8)(mem_u8(nodes + 220 * k) | 0x80));
}

// N64 0x80143378: state 0x8B, dropping the held weapon, of any kind (12390; at frame 3 weapon_release 1).
void state_8B_weapon_drop(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
    wrestler_set_anim(w, 12390, 3);
    if (w->anim_frame == 3)
        weapon_release(w, 1);
    move_event(ctx, 0);
}

// N64 0x801433E8: state 0x8C, lifting something big off the ground: one of the two ring steps (scratch_flags
// 0x06) or of the two boxes in backstage area 24 (0x18; which one in aux_timer), or the object in
// held_obj, a set-up ladder being scratch_flags 0x01 (12962,
// starting to lift it from waist high, else 12379, the pick-up).
// - Steps 0-1 turn to it (227 a frame); near the end it comes up unless someone has it or it falls, a
//   ladder with anyone on it, or ring steps whose place is taken: then 12384 (a grab that fails, then a
//   surprised look), or for the ladder 12964 (grabbing at it and missing), the miss (step 3).
// - Ring steps lifted become object type 19, a box type 11, leaving its intact bit and its walls
//   (arena_zones_swap); a ladder folds its legs (ladder_hinge_start 1, 4).
// - Step 2: 12380 + its kind, or 12963, the events.
void state_8C_lift_object(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    u32 object = A_OBJECTS + 180u * (u32)w->held_obj;
    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
    switch (w->state_step) {
    case 0: {
        u16 counter = w->scratch_flags;
        Vec3 target = {mem_f32(object + 0x44), mem_f32(object + 0x48), mem_f32(object + 0x4C)};
        u32 place_table = 0;
        if (counter & 6) {
            w->aux_timer = (counter & 2) ? 0 : 1;
            place_table = 0x8014E07C;
        } else if (counter & 0x18) {
            w->aux_timer = (counter & 8) ? 0 : 1;
            place_table = 0x8014E094;
        } else if (mem_s32(object + 4) == 25 && (mem_u16(object + 0x20) & 0x100)) {
            w->scratch_flags = counter | 1;
        }
        if (place_table) {
            u32 entry = place_table + 12u * (u32)(s32)(s16)w->aux_timer;
            target = {mem_f32(entry), mem_f32(entry + 4), mem_f32(entry + 8)};
        }
        w->lockup_facing = angle_to(&w->point_120, &target);
        wrestler_set_anim(w, (w->scratch_flags & 1) ? 12962 : 12379, 3);
        [[fallthrough]];
    }
    case 1: {
        wrestler_turn_toward(w, w->lockup_facing, 227, 0);
        if (!(w->anim_frames_left < 2))
            return;
        if (mem_s32(object + 8) != -1 || (mem_u16(object + 0x20) & 0x4000)) {
            wrestler_set_step(w, 3);
            return;
        }
        u16 counter = w->scratch_flags;
        s32 place = (s16)w->aux_timer;
        if (counter & 1) {
            if (mem_s32(object + 0x14) != -1 || mem_s32(object + 0x18) != -1) {
                wrestler_set_step(w, 3);
                return;
            }
        } else if (counter & 6) {
            if (!climb_place_free(place)) {
                wrestler_set_step(w, 3);
                return;
            }
            mem_w8(A_TABLES_INTACT, (u8)(mem_u8(A_TABLES_INTACT) & ((counter & 2) ? 0xFE : 0xFD)));
            mem_w32(object, 19);
            mem_w32(object + 4, 19);
            ring_steps_hide(place);
            arena_zones_swap(place);
        } else if (counter & 0x18) {
            mem_w8(A_TABLES_INTACT, (u8)(mem_u8(A_TABLES_INTACT) & ((counter & 8) ? 0xDF : 0xBF)));
            mem_w32(object, 11);
            mem_w32(object + 4, 11);
            effect_group_show(place);
            arena_zones_swap(place + 5);
        }
        weapon_pick_type(w, 8);
        if (mem_s32(object + 4) == 25) {
            ladder_hinge_start(1, 4);
            mem_w16(object + 0x20, (u16)(mem_u16(object + 0x20) & 0x7FFF));
        }
        wrestler_set_step(w, 2);
        return;
    }
    case 2:
        wrestler_set_anim(w, (w->scratch_flags & 1) ? 12963 : weapon_anim_family(w, 2) + 12380, 3);  // v1 still holds the step (2)
        move_event(ctx, 0);
        return;
    case 3:
        wrestler_set_anim(w, (w->scratch_flags & 1) ? 12964 : 12384, 3);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x801442F8: a wrestler's animation frame that touches the ground (anim_player.ground_frame): its centre,
// waist to head, thighs and upper arms (0x8014E0CC: 1 point_120, 2+ joints) against the faces of loose
// objects, 90 up to 45 down.
// The object of highest priority (0x8014E0B0 by type2) gives the body-contact sound
// (object_sfx kind 4; a step is 3), and that sound marks contact_flags: 47 0x04, 55 0x20, 40 0x08, none 0x10,
// others 0x02.
void objects_wrestler_contact() {
    const u32 faces = A_QUAD_SCRATCH;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)
            continue;
        u8 frame = w->anim_player.ground_frame;
        if (frame == 0 || w->anim_frame != frame)
            continue;
        s32 best_priority = 0, best_obj = 0;
        for (s32 j = 0; j < 7; j++) {
            u32 obj = A_OBJECTS + 180u * (u32)j;
            s32 obj_type = mem_s32(obj + 4);
            if (obj_type == -1 || mem_s32(obj + 8) != -1)
                continue;
            u16 obj_flags = mem_u16(obj + 0x20);
            if (!(obj_flags & 4) || (obj_flags & 0x4000))
                continue;
            object_contact_faces(j, faces);
            bool touching = false;
            for (u32 k = 0; !touching && mem_s8(0x8014E0CC + k) != -1; k++) {
                s32 point_id = mem_s8(0x8014E0CC + k);
                Vec3 top = point_id == 1 ? w->point_120 : w->joints[point_id - 2], bottom = top;
                top.y = (f32)((f64)top.y + 90.0);
                bottom.y = (f32)((f64)bottom.y - 45.0);
                touching = segment_hit(&top, &bottom, faces, nullptr, nullptr, 0) ||
                           segment_hit(&bottom, &top, faces, nullptr, nullptr, 0);
            }
            if (!touching)
                continue;
            s32 priority = mem_u8(0x8014E0B0 + (u32)obj_type);
            if (best_priority < priority) {
                best_priority = priority;
                best_obj = j;
            }
        }
        if (!best_priority)
            continue;
        s32 sfx_id = object_sfx(i, best_obj, 4);
        w->contact_flags |= sfx_id == 47  ? contact_flags::ContactSfx47
                      : sfx_id == 55 ? contact_flags::ContactSfx55
                      : sfx_id == 40 ? contact_flags::ContactSfx40
                      : sfx_id == 0  ? contact_flags::ContactSilent
                                     : contact_flags::ContactSfxOther;
    }
}

// N64 0x800EFB70: hanging on the cage and being hit: 12859, 12860 (dangling and being hit), then hanging tired
// (12862) back in CageHang (0xC6) step 1 with a mash count and an escape.
void state_CA_cage_hang_hit(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 12859, 14);
        w->state_step++;
        return;
    case 1:
        move_event(ctx, 0);
        return;
    case 2:
        wrestler_set_anim(w, 12860, 9);
        w->state_step++;
        return;
    case 3:
        if (w->anim_frames_left <= 0) {
            mash_count(w, 0, 0);
            w->escape = escape_time(w, nullptr, 10);
            wrestler_set_anim(w, 12862, 9);
            wrestler_set_state_now(w, 198);
            w->state_step = 1;
        }
        return;
    default:
        return;
    }
}

// N64 0x800EFC6C: B while running in a cage match at an opponent on the wall: a big jumping hit or grab that lands
// on its feet (12855).
// - Touching it in the animation's window marks scratch_flags 0x01, cage_flags 0x01 and the wall's dir.
// - Past the window the bounds tighten.
void state_CB_run_at_cage_climber(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        wrestler_set_anim(w, 12855, 3);
        w->state_step++;
        return;
    }
    if (w->state_step != 1)
        return;
    wrestler_slide(w, 2.0f);
    if (w->anim_player.hit_end >= w->anim_frame) {
        if (keep_in_bounds_self(w, 4.0f, 0, 2) && !(w->scratch_flags & 1) && w->anim_frame >= w->anim_player.hit_start) {
            if (w->anim_player.hit_end >= w->anim_frame) {
                w->scratch_flags |= 1;
                w->cage_flags |= cage_flags::ShakingClimber;
                w->dir = (s16)(mem_u16(w->zone_info + 0x24) - 1);
            }
        }
    }
    if (w->anim_player.hit_end < w->anim_frame) {
        w->cage_flags &= ~cage_flags::ShakingClimber;
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
    }
    move_event(ctx, 0);
}

// N64 0x800EF0AC: the defender of the cage whip: failing to grab at head height (12828), moved along with the attacker
// (12830, running as if holding something cumbersome), then the attacker's animation + 1 (12832 / 12834) and the
// bounds from frames 14 (with events) or 45.
void state_C3_cage_whip_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 12828, 2);
        w->state_step++;
        return;
    case 1:
        if (w->anim_frames_left == 1) {
            wrestler_set_anim(w, 12830, 0);
            w->state_step++;
        }
        keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        return;
    case 2:
        wrestler_translate(w, &o->step_vec);
        if (o->state_flags & 1) {
            wrestler_set_anim(w, o->anim_id + 1, 2);
            w->state_step++;
            if (o->state_flags & 2)
                w->state_step++;
        }
        keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        return;
    case 3:
        if (w->anim_frame >= 14)
            pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 611);
        return;
    case 4:
        if (w->anim_frame >= 45)
            pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x800EB334: teetering at the edge of a raised place (wall flag +0x28 0x400).
// - Steps 0-3: back to the edge (13044) or facing it (13045, scratch_flags 0x01), then two more
//   animations that end upright (13046-13049).
// - Steps 4-5, from strike_land when hit where there is a way down (+0x28 0x04): the damage and the
//   fall to the floor (13050-13053), off the announce table with the bounds 0x80147B7C.
void state_C1_teeter_at_edge(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    wrestler_slide(w, 4.0f);
    if (w->state_step < 5)
        keep_in_bounds_self(w, 4.0f, 0, 2);
    else if (w->bounds_override)
        keep_in_bounds_self(w, 1.0f, 0, 2);
    else if (w->anim_frame >= 11)
        keep_in_bounds_self(w, 2.0f, 0, 2);
    switch (w->state_step) {
    case 0:
        w->grab_zone_info = w->zone_info;
        wrestler_set_anim(w, (w->scratch_flags & 1) | 0x32F4, 3);
        w->state_step++;
        return;
    case 1:
    case 2:
        if (w->anim_frames_left <= 0) {
            wrestler_set_anim(w, w->anim_id + 2, 3);
            w->state_step++;
        }
        return;
    case 3:
        move_event(ctx, 0);
        return;
    case 4:
        apply_damage(ctx->rec_a, w);
        wrestler_set_anim(w, ((w->hit_flags & hit_flags::EdgeFallWeak) ? 13050 : 13052) + (w->scratch_flags & 1), 3);
        if (w->location & location::Place40)
            w->bounds_override = A_WALLSET_ZNEG690;
        w->action_flags = action_flags::Aerial;
        w->state_step++;
        return;
    case 5:
        move_event(ctx, 512);
        return;
    default:
        return;
    }
}

// N64 0x800EF950: shaking the cage wall at a climber (12856 reaching up for the cage, then 12857), by mashing;
// it never climbs.
// - A 12857 cycle that ends with no press plays 12858 (pushing at head height with both hands) and step 4.
// - More than aux_timer presses set cage_flags 0x01, which may shake the climber loose (turnbuckle_check).
// - Each 6 presses a spirit from an opponent on this wall.
void state_C8_cage_shake(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch (w->state_step) {
    case 0:
        pair_scripted_place(w, nullptr);
        wrestler_set_anim(w, 12856, 2);
        w->aux_timer = (u16)((140 - w->spirit) / 8);
        w->slide_frames = 0;
        w->dir = (s16)(mem_u16(w->zone_info + 0x24) - 1);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (pair_slide_step(w, nullptr))
            w->state_step++;
        return;
    case 2:
        if (w->anim_frames_left == 1) {
            wrestler_set_anim(w, 12857, 1);
            w->state_step++;
        }
        return;
    case 3:
        if (w->anim_frames_left == 1) {
            if (!(w->scratch_flags & 1)) {
                wrestler_set_anim(w, 12858, 3);
                w->state_step++;
                return;
            }
            w->scratch_flags &= 0xFFFE;
        }
        if (ctx->pressed & (btn::A | btn::B | btn::L | btn::R | btn::CRight)) {
            w->scratch_flags |= 1;
            w->slide_frames++;
            if (w->slide_frames % 6 == 0 && (o->location & location::CageWall) && o->ring_zone == w->dir) {
                wrestler_add_spirit(w, 1);
                wrestler_add_spirit(o, -1);
            }
            if ((s16)w->aux_timer < w->slide_frames) {
                w->cage_flags |= cage_flags::ShakingClimber;
                w->slide_frames = 0;
            }
        }
        return;
    case 4:
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x800EED7C: a whip by the back of the head.
// - 12827, turning both round.
// - Then dragging the other forward by the head at speed 9 (12829).
// - Past 149 along the side it ends: 12831, or 12833 (the throw is stopped, hit and knocked down) with the other's
//   reversal_flags 0x04.
void state_C2_cage_whip(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    s32 side_angle = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir);
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 12827, 2);
        w->turn_step = NM_DIV(angle_diff(angle_add(side_angle, 2048), w->facing), (w->anim_player.frame_count - 1));
        w->state_step++;
        return;
    case 1: {
        w->facing = angle_add(w->facing, w->turn_step);
        o->facing = angle_add(o->facing, w->turn_step);
        Vec3 offset = {0.0f, 0.0f, 73.5f};  // lui 0x4293 alone: exactly 73.5
        point_at_offset(&o->pos, &offset, o->facing, &w->pos);
        if (w->anim_frames_left == 1) {
            vec_from_angle(side_angle, 9.0f, &w->step_vec);
            wrestler_set_anim(w, 12829, 0);
            w->state_step++;
        }
        break;
    }
    case 2: {
        wrestler_translate(w, &w->step_vec);
        f32 along = 0.0f;
        if (w->dir == ring_side::Far || w->dir == ring_side::Near)
            along = absf(w->point_120.z);
        else if (w->dir == ring_side::Right || w->dir == ring_side::Left)
            along = absf(w->point_120.x);
        if (149.0 < (f64)along) {
            w->state_flags |= 1;
            s32 anim = 12831;
            if (o->reversal_flags & reversal_flags::LockupReversal) {
                w->state_flags |= 2;
                anim = 12833;
                w->state_step++;
            }
            wrestler_set_anim(w, anim, 6);
            w->state_step++;
        }
        break;
    }
    case 3:
        if (w->anim_frame >= 14)
            pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 0);
        return;
    case 4:
        if (w->anim_frame >= 45)
            pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 612);
        return;
    default:
        return;
    }
    keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
}

// N64 0x8011E128: the floor height under a wrestler walking in, from the arena's ramp triangles (0x8014675C); 0
// without.
f32 arena_ramp_height(s32 slot) {
    const Wrestler *w = &g_wrestlers[slot];
    s32 arena = mem_s32(A_ARENA);
    if (arena >= arena_id::FirstBackstage)
        return 0.0f;
    Vec3 from = w->pos, to = w->pos;
    from.y = (f32)((f64)from.y + 1000.0);
    to.y = (f32)((f64)to.y - 1000.0);
    u32 list = mem_u32(0x8014675C + 4u * (u32)arena);
    for (u32 tri = mem_u32(list); tri; tri = mem_u32(list)) {
        list += 4;
        Vec3 a, b, c;
        vec_from_s16_mem(tri, &a);
        vec_from_s16_mem(tri + 6, &b);
        vec_from_s16_mem(tri + 12, &c);
        Vec3 normal;
        plane_normal(&a, &b, &c, &normal);
        mem_wf32(tri + 24, normal.x);
        mem_wf32(tri + 28, normal.y);
        mem_wf32(tri + 32, normal.z);
        if (segment_hit(&from, &to, tri, nullptr, nullptr, 0)) {
            f32 plane_offset = -(a.x * normal.x) - a.y * normal.y - a.z * normal.z;
            return (-(normal.x * w->pos.x) - normal.z * w->pos.z - plane_offset) / normal.y;
        }
    }
    return 0.0f;
}

}  // namespace nm
