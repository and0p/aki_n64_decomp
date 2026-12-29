// The match's loose objects (weapons, ladders, the debris of spawned moves): the seven 180-byte
// records at 0x8016AE10 (Object) and, in the main segment, each one's model record (140 bytes at
// 0x800A9C70) that carries a held object's place in its holder's hand.
#include "nm_funcs.h"
#include "nm_main_object_fx.h"

namespace nm {

namespace {

enum : u32 {
    A_OBJ_NODES = 0x80084630,    // the objects' render nodes, 220 bytes each
    A_OBJ_PROBES = 0x800528F0,   // u8 per type: the object's collision probe count
    A_OBJ_DEBRIS = 0x80088268,   // s8 per object: which of the 8 kinds (type 32)
    A_OBJ_FX_KIND = 0x80052CE4,  // u8 per pick: the effect sprite's kind (type 32)
};

// The model record (A_OBJ_MODELS + 140 * obj): +0 u8 cleared on a new type; +1 u8 the probe count;
// +2 s8 the holder it was last posed for (-1 loose); +3 s8 the type it was last posed as (-1 none);
// +4 Vec3 the place relative to the holder's hand (x stored negated against the object's own pos);
// +0x10 / +0x14 / +0x18 / +0x1C s32 the angles (x, y, z, yaw) in 4096ths of a turn; +0x20 Vec3 the
// holder's hand point, which a release copies to +4.
inline u32 orec(s32 obj) { return A_OBJ_MODELS + 140u * (u32)obj; }

// What a new type shows. A model (types below 31, node_bind_model_ex) is left to the host renderer. An effect
// sprite is started here (object_fx_start, 0x800250D4 / 0x80025148): its countdown is what ends the object. Type 31 is
// kind 6; type 32 takes one of 8 at random (rng_main; the last pick is kept while the HUD is hidden).
void object_bind_model(s32 obj, s32 type) {
    if (type == 31)
        object_fx_start((s16)obj, 6);
    if (type != 32)
        return;
    if (mem_s8(A_HUD_HIDDEN) == 0) {
        s32 r = (s32)rng_main();
        mem_w8(A_OBJ_DEBRIS + (u32)obj, (u8)(r % 8));
    }
    object_fx_start((s16)obj, mem_u8(A_OBJ_FX_KIND + (u32)(s32)mem_s8(A_OBJ_DEBRIS + (u32)obj)));
}

}  // namespace

// N64 0x80024F84 (main segment): poses object `obj` for holder `holder` (-1 loose) as type `type`
// (-1 or 33+ none).
// - A new type takes the probe count by type (0x800528F0) and binds the model (left to the renderer) or, for
//   types 31 / 32, starts the effect sprite (32: one of 8 kinds with rng_main unless 0x800A98C0 is set).
// - A new holder clears the angles.
// - A release (holder -1) takes the angles from the old holder's model (yaw and joint 17's rotation,
//   scaled to 4096ths) and the place from the hand point, and hands both back in `io` (x negated).
// - Loose before and now (holder -1) with a real type, even one just given, the record takes the place
//   and angles from `io`.
// - With a holder and a new type or holder, the hand offset by type:
//   below 11 and 26-28 / 30 (-20, -5, 30); 11-24 (10, -5, 40) but 22 (5, -5, 45); 29 (-20, -5, -10);
//   25 and 31+ none.
void object_model_update(s32 obj, s32 holder, s32 type, ObjectPose *io) {
    u32 model = orec(obj);
    s16 pose_type = (s16)type, pose_holder = (s16)holder;
    bool changed = false;
    if (pose_type != mem_s8(model + 3)) {
        if ((u16)pose_type < 33) {
            mem_w8(model + 1, mem_u8(A_OBJ_PROBES + (u32)(s32)pose_type));
            object_bind_model(obj, pose_type);
        } else {
            pose_type = -1;
            mem_w8(model + 1, 0);
        }
        changed = true;
        mem_w8(model + 0, 0);
        mem_w8(model + 3, (u8)pose_type);
    }
    s8 prev_holder = mem_s8(model + 2);
    if (pose_holder != prev_holder) {
        if (pose_holder >= 0) {
            // The render node hangs under the holder's hand node (joint 17 of its tree).
            mem_w32(A_OBJ_NODES + 220u * (u32)obj, 0x80092B5C + 6160u * (u32)(s32)pose_holder);
            mem_w32(model + 0x1C, 0);
            mem_w32(model + 0x10, 0);
            mem_w32(model + 0x14, 0);
            mem_w32(model + 0x18, 0);
            changed = true;
        } else {
            mem_w32(A_OBJ_NODES + 220u * (u32)obj, 0);
            const ModelBlock &holder_model = g_models[prev_holder];
            const Vec3 &hand_rot = holder_model.joint[16].rot;  // joint 17, the hand
            const f64 turn_scale = 11.377777777777778;
            mem_w32(model + 0x1C, (u32)(s32)((f64)holder_model.yaw * turn_scale));
            mem_w32(model + 0x10, (u32)(s32)((f64)hand_rot.x * turn_scale));
            mem_w32(model + 0x14, (u32)(s32)((f64)hand_rot.y * turn_scale));
            mem_w32(model + 0x18, (u32)(s32)((f64)hand_rot.z * turn_scale));
            mem_w32(model + 0x04, mem_u32(model + 0x20));
            mem_w32(model + 0x0C, mem_u32(model + 0x28));
            mem_w32(model + 0x08, mem_u32(model + 0x24));
            if (io) {
                io->pos.x = -mem_f32(model + 0x04);
                io->pos.y = mem_f32(model + 0x08);
                io->pos.z = mem_f32(model + 0x0C);
                io->angle[0] = mem_s32(model + 0x10);
                io->angle[1] = mem_s32(model + 0x14);
                io->angle[2] = mem_s32(model + 0x18);
                io->angle[3] = mem_s32(model + 0x1C);
            }
        }
        mem_w8(model + 2, (u8)pose_holder);
    } else if (prev_holder == -1 && mem_s8(model + 3) != -1 && io) {
        mem_wf32(model + 0x04, -io->pos.x);
        mem_wf32(model + 0x08, io->pos.y);
        mem_wf32(model + 0x0C, io->pos.z);
        mem_w32(model + 0x10, (u32)io->angle[0]);
        mem_w32(model + 0x14, (u32)io->angle[1]);
        mem_w32(model + 0x18, (u32)io->angle[2]);
        mem_w32(model + 0x1C, (u32)io->angle[3]);
    }
    if (pose_holder < 0 || !changed)
        return;
    s32 held_type = mem_s8(model + 3);
    f32 x, y, z;
    if (held_type < 11 || (held_type >= 26 && held_type < 31 && held_type != 29)) {
        x = -20.0f; y = -5.0f; z = 30.0f;
    } else if (held_type == 22) {
        x = 5.0f; y = -5.0f; z = 45.0f;
    } else if (held_type == 29) {
        x = -20.0f; y = -5.0f; z = -10.0f;
    } else if (held_type < 26 && held_type != 25) {
        x = 10.0f; y = -5.0f; z = 40.0f;
    } else {
        x = y = z = 0.0f;
    }
    mem_wf32(model + 0x04, x);
    mem_wf32(model + 0x08, y);
    mem_wf32(model + 0x0C, z);
}

// N64 0x80140000: object_model_update for the object as it stands (its holder and type2), with its
// position and the four angles (+0x50-0x5C) read and written back.
void object_pose_in_place(s32 obj) {
    u32 object = A_OBJECTS + 180u * (u32)obj;
    ObjectPose pose;
    pose.pos.x = mem_f32(object + 0x44);
    pose.pos.y = mem_f32(object + 0x48);
    pose.pos.z = mem_f32(object + 0x4C);
    for (s32 k = 0; k < 4; k++)
        pose.angle[k] = mem_s32(object + 0x50 + 4u * (u32)k);
    object_model_update(obj, mem_s16(object + 0xA), mem_s16(object + 0x6), &pose);
    mem_wf32(object + 0x44, pose.pos.x);
    mem_wf32(object + 0x48, pose.pos.y);
    mem_wf32(object + 0x4C, pose.pos.z);
    for (s32 k = 0; k < 4; k++)
        mem_w32(object + 0x50 + 4u * (u32)k, (u32)pose.angle[k]);
}

// N64 0x801400C4: empties an object record (zeroes, with type, type2, holder, owner, last_hit and the
// two ladder climbers -1).
void object_clear(s32 obj) {
    u32 object = A_OBJECTS + 180u * (u32)obj;
    for (u32 k = 0; k < 180; k += 4)
        mem_w32(object + k, 0);
    for (u32 k = 0; k < 28; k += 4)
        mem_w32(object + k, (u32)-1);
}

// N64 0x80141880: lets go of the held object (weapon_flags 0x01).
// - how 4 removes it (object_clear).
// - Otherwise it comes loose (holder and last_hit -1) where the hand has it (object_pose_in_place), with
//   point_120 (in the ring put at +-200 when 225 or more out) kept in release_pos for object_fly's wall
//   test, and starts flying (flags 0x08, velocity +0x60 and its change
//   +0x7C cleared, +0x1C 0), then by how:
// - how 0, dropped (0x10): up 16-22, fall 1.75 a frame, a spin of -5..4 x 11.38.
// - how 1, tossed aside (0x20): 3.0 along facing + 910, up -5.25, fall 1.75.
// - how 2, set down (0x440): down 10; a standing ladder (flags 0x100) upright (-1024, 0), else the
//   x and z angles turned a quarter turn toward 0 or a half turn.
// - how 3, thrown (0x80): 30 along facing, up 5, fall 1.75, a spin of -10..9 x 11.38; from the floor
//   at an opponent in the ring 65% as far and up 17-21; then a drag of 1/75 of the velocity.
void weapon_release(Wrestler *w, s32 how) {
    if (!(w->weapon_flags & weapon_flags::HoldingWeapon))
        return;
    if (how == 4) {
        w->weapon_flags = 0;
        object_clear(w->held_obj);
        return;
    }
    w->weapon_flags = 0;
    u32 object = A_OBJECTS + 180u * (u32)w->held_obj;
    mem_w32(object + 0x08, (u32)-1);
    mem_w32(object + 0x10, (u32)-1);
    mem_wf32(object + 0xA8, w->point_120.x);
    mem_wf32(object + 0xAC, w->point_120.y);
    mem_wf32(object + 0xB0, w->point_120.z);
    if (w->location & location::InRing) {
        if (225.0 <= (f64)mem_f32(object + 0xA8))
            mem_wf32(object + 0xA8, 200.0f);
        if ((f64)mem_f32(object + 0xA8) <= -225.0)
            mem_wf32(object + 0xA8, -200.0f);
        if (225.0 <= (f64)mem_f32(object + 0xB0))
            mem_wf32(object + 0xB0, 200.0f);
        if ((f64)mem_f32(object + 0xB0) <= -225.0)
            mem_wf32(object + 0xB0, -200.0f);
    }
    object_pose_in_place(w->held_obj);
    mem_w32(object + 0x1C, 0);
    mem_w16(object + 0x20, (u16)(mem_u16(object + 0x20) | 8));
    for (u32 k = 0; k < 28; k += 4) {
        mem_w32(object + 0x60 + k, 0);
        mem_w32(object + 0x7C + k, 0);
    }
    switch (how) {
    case 0: {
        mem_w16(object + 0x20, (u16)(mem_u16(object + 0x20) | 0x10));
        s32 roll = rand_pool_next();
        mem_wf32(object + 0x80, -1.75f);
        mem_wf32(object + 0x64, (f32)((f64)(roll % 7) + 16.0));
        roll = rand_pool_next();
        mem_w32(object + 0x78, (u32)(s32)((f64)(roll % 10 - 5) * 11.377777777777778));
        return;
    }
    case 1: {
        mem_w16(object + 0x20, (u16)(mem_u16(object + 0x20) | 0x20));
        Vec3 vel;
        vec_from_angle(angle_add(w->facing, 910), 3.0f, &vel);
        mem_wf32(object + 0x60, vel.x);
        mem_wf32(object + 0x64, vel.y);
        mem_wf32(object + 0x68, vel.z);
        mem_wf32(object + 0x64, -5.25f);
        mem_wf32(object + 0x80, -1.75f);
        return;
    }
    case 2: {
        mem_w16(object + 0x20, (u16)(mem_u16(object + 0x20) | 0x440));
        mem_wf32(object + 0x64, -10.0f);
        if (mem_u16(object + 0x20) & 0x100) {
            mem_w32(object + 0x50, (u32)-1024);
            mem_w32(object + 0x54, 0);
            return;
        }
        s32 angle = mem_s32(object + 0x50);
        angle_approach(&angle, abs_i(angle) >= 1024 ? 2048 : 0, 1024);
        mem_w32(object + 0x50, (u32)angle);
        angle = mem_s32(object + 0x58);
        angle_approach(&angle, abs_i(angle) >= 1024 ? 2048 : 0, 1024);
        mem_w32(object + 0x58, (u32)angle);
        return;
    }
    case 3: {
        mem_w16(object + 0x20, (u16)(mem_u16(object + 0x20) | 0x80));
        Vec3 vel;
        vec_from_angle(w->facing, 30.0f, &vel);
        mem_wf32(object + 0x60, vel.x);
        mem_wf32(object + 0x64, vel.y);
        mem_wf32(object + 0x68, vel.z);
        mem_wf32(object + 0x64, 5.0f);
        mem_wf32(object + 0x80, -1.75f);
        s32 roll = rand_pool_next();
        mem_w32(object + 0x78, (u32)(s32)((f64)(roll % 20 - 10) * 11.377777777777778));
        if ((w->location & location::OnFloor) && (g_wrestlers[w->opponent].location & location::InRing)) {
            roll = rand_pool_next();
            f32 vx = (f32)((f64)mem_f32(object + 0x60) * 0.65);
            f32 vz = (f32)((f64)mem_f32(object + 0x68) * 0.65);
            f32 vy = (f32)((f64)(roll % 5) + 17.0);
            mem_wf32(object + 0x60, vx);
            mem_wf32(object + 0x68, vz);
            mem_wf32(object + 0x64, vy);
        }
        mem_wf32(object + 0x7C, (f32)-((f64)mem_f32(object + 0x60) * 0.013333333333333334));
        mem_wf32(object + 0x84, (f32)-((f64)mem_f32(object + 0x68) * 0.013333333333333334));
        return;
    }
    default:
        return;
    }
}

// N64 0x8014391C: state 0x8F, throwing the held weapon: kept in bounds (4.0).
// - Step 0: the throw 12515 + the weapon's family.
// - Step 1: lets go at frame 14 (weapon_release 3), with the events.
void state_8F_weapon_throw(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, weapon_anim_family(w, 0) + 12515, 3);
        w->state_step++;
        return;
    case 1:
        if (w->anim_frame == 14)
            weapon_release(w, 3);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}



// N64 0x80142730: where a held or thrown object strikes from: of its probe points (the model
// record's +0x2C, x negated) the nearest to and farthest from w's point_120 (in xz) give the middle
// (x, z) and the lowest probe the y. Returns half the distance between those two (the reach).
f32 weapon_mid_point(const Wrestler *w, s32 obj, Vec3 *out) {
    u32 model = orec(obj);
    f32 near_dist = 1000.0f, far_dist = 0.0f, low = 1000.0f;
    Vec3 near_point = {0.0f, 0.0f, 0.0f}, far_point = {0.0f, 0.0f, 0.0f};
    for (s32 k = 0; k < mem_s8(model + 1); k++) {
        u32 probe = model + 0x2C + 12u * (u32)k;
        Vec3 point = {-mem_f32(probe), mem_f32(probe + 4), mem_f32(probe + 8)};
        f32 dist = dist_to(&w->point_120, &point);
        if (dist < near_dist) {
            near_dist = dist;
            near_point = point;
        }
        if (far_dist < dist) {
            far_dist = dist;
            far_point = point;
        }
        if (point.y < low)
            low = point.y;
    }
    out->x = (f32)((f64)(near_point.x + far_point.x) * 0.5);
    out->y = low;
    out->z = (f32)((f64)(near_point.z + far_point.z) * 0.5);
    return (f32)((f64)dist_to(&near_point, &far_point) * 0.5);
}

// N64 0x80141508: a thrown object's hit (strike_hit_test kind 24 from its owner), once per target
// (last_hit).
// - A wrestler takes the object's move (hit_by the owner, move 5 x type2 + 111 from the generic moves
//   at 0x800A6040, its reaction by the height above the target's feet: over 140 none, over 70 2,
//   else 3) and the strike (strike_land 0x100000).
//   - One catching it (state 0x90) holds it (1 returned: holder and owner, flags 0, weapon_flags by type
//     from 0x8014DF80) unless the reaction is 3 (it drops: flags 0x80 off, 0x20 on).
//   - Others make the hit sound.
// - Another object is knocked along (object_set_motion 9) and the thrown one drops (0x10: a tenth of
//   its speed, drag 0.2 of it, up 10-16 with gravity 1.75, from where it is).
s32 object_hit_check(s32 obj) {
    u32 object = A_OBJECTS + 180u * (u32)obj;
    Wrestler *owner = &g_wrestlers[mem_s32(object + 0xC)];
    s32 target = strike_hit_test(owner, obj, 24);
    if (target == -1)
        return 0;
    if (target == mem_s32(object + 0x10))
        return 0;
    mem_w32(object + 0x10, (u32)target);
    if (target >= 100) {
        object_sfx(0, obj, 1);
        u32 target_pos = A_OBJECTS + 180u * (u32)(target - 100) + 0x44;
        Vec3 from = {mem_f32(object + 0x44), mem_f32(object + 0x48), mem_f32(object + 0x4C)};
        Vec3 to = {mem_f32(target_pos), mem_f32(target_pos + 4), mem_f32(target_pos + 8)}, dir;
        vec_from_angle(angle_to(&from, &to), 1.0f, &dir);
        object_set_motion(target - 100, 9, &dir);
        mem_w16(object + 0x20, (u16)((mem_u16(object + 0x20) & 0xFF7F) | 0x10));
        mem_wf32(object + 0xA8, from.x);
        mem_wf32(object + 0xAC, from.y);
        mem_wf32(object + 0xB0, from.z);
        f32 vx = (f32)((f64)mem_f32(object + 0x60) * 0.1), vz = (f32)((f64)mem_f32(object + 0x68) * 0.1);
        mem_wf32(object + 0x60, vx);
        mem_wf32(object + 0x68, vz);
        mem_wf32(object + 0x7C, (f32)(-((f64)vx * 0.2)));
        mem_wf32(object + 0x84, (f32)(-((f64)vz * 0.2)));
        mem_wf32(object + 0x64, (f32)((f64)(rand_pool_next() % 7) + 10.0));
        mem_wf32(object + 0x80, -1.75f);
        return 0;
    }
    Wrestler *d = &g_wrestlers[target];
    d->hit_move_repeat = 0;
    d->hit_by = (u8)mem_s32(object + 0xC);
    d->hit_move_num = (s16)(5 * mem_s32(object + 4) + 111);
    d->hit_move_anim = 0;
    d->hit_move_record_id = 0;
    d->hit_move = move_record_at(A_GENERIC_MOVES + 36u * (u32)(s32)d->hit_move_num);
    f64 dy = (f64)(mem_f32(object + 0x48) - d->pos.y);
    d->hit_move.reaction = (u8)(140.0 < dy ? 0 : (70.0 < dy ? 2 : 3));
    strike_land(owner, target, strike_flags::ThrownObject);
    if (d->state != state::HitHoldingBigWeapon) {
        object_sfx(target, obj, 1);
        return 0;
    }
    if ((s8)d->hit_move.reaction == 3) {
        mem_w16(object + 0x20, (u16)((mem_u16(object + 0x20) & 0xFF7F) | 0x20));
        return 0;
    }
    mem_w32(object + 0x08, (u32)target);
    mem_w32(object + 0x0C, (u32)target);
    mem_w16(object + 0x20, 0);
    d->held_obj = obj;
    d->weapon_flags |= mem_u8(A_OBJECT_TYPE_FLAGS + (u32)mem_s32(object + 4));
    return 1;
}

// N64 0x80140FD4: one frame of an object's motion against the arena.
// - Its probe points (the model record's +0x2C, x negated, the count at +1) and its position, each
//   moved by the velocity (+0x60), are pushed out of the walls of the floor area under it
//   (arena_area_lookup from release_pos, where it came loose, when tossed or dropped, flags 0x30, else
//   from pos).
// - For each point up to three passes, each taking the first wall in the area's groups that the
//   segment from there to the point crosses (segment_hit kind 1, 3 for a ladder, whose areas map
//   0x80147BB4-0x80147BE4 to 0x80147BF4-0x80147C24); the push carries to the points after it.
//   A wall with +0x26 0x01 is ground.
// - *out gets the position's move.
// - Lying (0x04, not a ladder) with no ground under it, it falls (flags 0x08).
// - Flying onto the ground, the first touch (0x400 not yet set) slows it to a third, bounces it up
//   |vy| / 5 (10 for a ladder) with gravity 1.75 and a landing sound.
// - A second touch sets 0x800 and drops it (vy -10), with the sound unless 0x800 was set or both
//   0x100 and 0x40 are.
void object_fly(s32 obj, Vec3 *out) {
    u32 object = A_OBJECTS + 180u * (u32)obj;
    u32 model = orec(obj);
    s32 n = mem_s8(model + 1);
    Vec3 points[16];
    Vec3 vel = {mem_f32(object + 0x60), mem_f32(object + 0x64), mem_f32(object + 0x68)};
    for (s32 k = 0; k < n; k++) {
        u32 probe = model + 0x2C + 12u * (u32)k;
        Vec3 point = {-mem_f32(probe), mem_f32(probe + 4), mem_f32(probe + 8)};
        vec_add(&point, &vel, &points[k]);
    }
    Vec3 pos = {mem_f32(object + 0x44), mem_f32(object + 0x48), mem_f32(object + 0x4C)};
    vec_add(&pos, &vel, &points[n]);
    Vec3 base;
    if (mem_u16(object + 0x20) & 0x30)
        base = {mem_f32(object + 0xA8), mem_f32(object + 0xAC), mem_f32(object + 0xB0)};
    else
        base = pos;
    u32 area;
    arena_area_lookup(base.x, base.z, &area);
    s32 ground = 0;
    s32 kind = 1;
    if (mem_s32(object + 4) == 25) {
        kind = 3;
        if (area == 0x80147BB4) area = 0x80147BF4;
        if (area == 0x80147BC4) area = 0x80147C04;
        if (area == 0x80147BD4) area = 0x80147C14;
        if (area == 0x80147BE4) area = 0x80147C24;
    }
    if (area) {
        for (s32 k = 0; k <= n; k++) {
            Vec3 cur = points[k];
            u32 hits[3];
            for (s32 pass = 0; pass < 3; pass++) {
                hits[pass] = 0;
                for (u32 entry = area; mem_u32(entry) && !hits[pass]; entry += 4) {
                    u32 group = mem_u32(entry);
                    for (u32 wall = mem_u32(group);; wall = mem_u32(wall + 0x2C)) {
                        Vec3 push;
                        if (segment_hit(&base, &cur, wall, &push, nullptr, kind)) {
                            hits[pass] = wall;
                            vec_add(&cur, &push, &cur);
                            break;
                        }
                        if (wall == mem_u32(group + 4))
                            break;
                    }
                }
                if (!hits[pass])
                    break;
                ground += mem_u16(hits[pass] + 0x26) & 1;
            }
            if (hits[0]) {
                Vec3 shift;
                vec_sub(&points[k], &cur, &shift);
                for (s32 i = k; i <= n; i++)
                    vec_add(&points[i], &shift, &points[i]);
            }
        }
    }
    vec_sub(&pos, &points[n], out);
    u16 flags = mem_u16(object + 0x20);
    if (mem_s32(object + 4) != 25 && (flags & 4)) {
        if (!ground)
            mem_w16(object + 0x20, 8);
        return;
    }
    if (!ground)
        return;
    if (flags & 0x400) {
        if (!(flags & 0x800) && (flags & 0x140) != 0x140)
            object_sfx(mem_s32(object + 0xC), obj, 2);
        mem_w16(object + 0x20, (u16)(mem_u16(object + 0x20) | 0x800));
        mem_wf32(object + 0x64, -10.0f);
        return;
    }
    mem_wf32(object + 0x60, (f32)((f64)mem_f32(object + 0x60) * 0.3333333333333333));
    mem_wf32(object + 0x68, (f32)((f64)mem_f32(object + 0x68) * 0.3333333333333333));
    mem_w16(object + 0x20, (u16)(flags | 0x400));
    f32 divisor = mem_s32(object + 4) == 25 ? 10.0f : 5.0f;
    mem_wf32(object + 0x64, absf(mem_f32(object + 0x64) / divisor));
    mem_wf32(object + 0x80, -1.75f);
    object_sfx(mem_s32(object + 0xC), obj, 2);
}

// N64 0x80140A84: every object's frame.
// - Lying (flags 0x04): no sideways velocity or drag, and object_fly (to fall off an edge), but not a
//   ladder.
// - Flying (0x08): a throw (0x80, not yet landed) first tests its hits (object_hit_check; a hit ends
//   its frame); then object_fly, the move, the velocity's change, the spin (+0x5C by +0x78, which
//   changes by +0x94); a velocity not above its change, or under 1.5, stops sideways.
//   - Landed (0x400) and down again (0x800): a set-down (0x100) lies at 216 above 153 or else 126
//     (flags 0x2104); spinning down (0x200) slows the sideways velocity and spin by 1 / (5 - n) for
//     5 frames, then lies (0x04, falling); else the x / z angles (+0x50 / +0x58) settle 113 a frame
//     toward flat (0 or a half turn), the one nearer 0 first unless it is flat, then 0x200 once both are
//     within 11.
//   - A landed object frees the ladder sides (a ladder that is not standing also folds its legs,
//     ladder_hinge_start).
//   - Below -20 it is gone (object_clear).
// - Thrown by a move (0x03, object_spawn_for_move): moved
//   along +0x5C by +0x98 (up +0xA0), each then changed by +0x9C / +0xA4
//   and kept at 1 or more.
// - Then the ladder rules.
void objects_update() {
    for (s32 j = 0; j < 7; j++) {
        u32 object = A_OBJECTS + 180u * (u32)j;
        u16 flags = mem_u16(object + 0x20);
        if (flags & 4) {
            mem_w32(object + 0x60, 0);
            mem_w32(object + 0x68, 0);
            mem_w32(object + 0x7C, 0);
            mem_w32(object + 0x84, 0);
            if (mem_s32(object + 4) != 25) {
                Vec3 move;
                object_fly(j, &move);
            }
            ladder_object_update(j);
            continue;
        }
        if (flags & 8) {
            if ((flags & 0x80) && !(flags & 0x400) && object_hit_check(j))
                continue;
            Vec3 move;
            object_fly(j, &move);
            Vec3 pos = {mem_f32(object + 0x44), mem_f32(object + 0x48), mem_f32(object + 0x4C)};
            vec_add(&pos, &move, &pos);
            mem_wf32(object + 0x44, pos.x);
            mem_wf32(object + 0x48, pos.y);
            mem_wf32(object + 0x4C, pos.z);
            Vec3 vel = {mem_f32(object + 0x60), mem_f32(object + 0x64), mem_f32(object + 0x68)};
            Vec3 accel = {mem_f32(object + 0x7C), mem_f32(object + 0x80), mem_f32(object + 0x84)};
            vec_add(&vel, &accel, &vel);
            mem_wf32(object + 0x60, vel.x);
            mem_wf32(object + 0x64, vel.y);
            mem_wf32(object + 0x68, vel.z);
            mem_w32(object + 0x5C, (u32)angle_add(mem_s32(object + 0x5C), mem_s32(object + 0x78)));
            mem_w32(object + 0x78, (u32)(mem_s32(object + 0x78) + mem_s32(object + 0x94)));
            f32 speed = vec2_len(mem_f32(object + 0x60), mem_f32(object + 0x68));
            f32 accel_len = vec2_len(mem_f32(object + 0x7C), mem_f32(object + 0x84));
            if (speed <= accel_len || (f64)speed < 1.5) {
                mem_w32(object + 0x60, 0);
                mem_w32(object + 0x68, 0);
                mem_w32(object + 0x7C, 0);
                mem_w32(object + 0x84, 0);
            }
            flags = mem_u16(object + 0x20);
            if (flags & 0x400) {
                if (!(flags & 0x800)) {
                    // the first bounce: nothing to settle yet
                } else if (flags & 0x100) {
                    mem_w16(object + 0x20, 0x2104);
                    mem_w32(object + 0x1C, 0);
                    mem_wf32(object + 0x48, 153.0 <= (f64)mem_f32(object + 0x48) ? 216.0f : 126.0f);
                } else if (flags & 0x200) {
                    s32 spin_frame = mem_s32(object + 0x1C);
                    if (spin_frame < 5) {
                        f32 divisor = (f32)(5 - spin_frame);
                        f32 vx = mem_f32(object + 0x60), vz = mem_f32(object + 0x68);
                        f32 spin = (f32)mem_s32(object + 0x78);
                        spin = spin - spin / divisor;
                        mem_w32(object + 0x78, (u32)(s32)spin);
                        mem_wf32(object + 0x60, vx - vx / divisor);
                        mem_wf32(object + 0x68, vz - vz / divisor);
                    } else {
                        mem_w16(object + 0x20, 4);
                        mem_w32(object + 0x60, 0);
                        mem_w32(object + 0x68, 0);
                        mem_w32(object + 0x7C, 0);
                        mem_w32(object + 0x84, 0);
                        mem_wf32(object + 0x64, -5.25f);
                        mem_wf32(object + 0x80, -1.75f);
                    }
                    mem_w32(object + 0x1C, (u32)(mem_s32(object + 0x1C) + 1));
                } else {
                    s32 angle_x = mem_s32(object + 0x50), angle_z = mem_s32(object + 0x58);
                    s32 dx = abs_i(angle_diff(0, angle_x)), dz = abs_i(angle_diff(0, angle_z));
                    bool use_x = dz < dx ? !(dz != 0 && dz != 0x800) : (dx != 0 && dx != 0x800);
                    if (use_x) {
                        angle_approach(&angle_x, dx < 1024 ? 0 : 2048, 113);
                        mem_w32(object + 0x50, (u32)angle_x);
                    } else {
                        angle_approach(&angle_z, dz < 1024 ? 0 : 2048, 113);
                        mem_w32(object + 0x58, (u32)angle_z);
                    }
                    angle_x = mem_s32(object + 0x50);
                    angle_z = mem_s32(object + 0x58);
                    bool flat_x = abs_i(angle_diff(angle_x, 0)) < 11 || abs_i(angle_diff(angle_x, 2048)) < 11;
                    bool flat_z = abs_i(angle_diff(angle_z, 0)) < 11 || abs_i(angle_diff(angle_z, 2048)) < 11;
                    if (flat_x && flat_z)
                        mem_w16(object + 0x20, (u16)(mem_u16(object + 0x20) | 0x200));
                }
                mem_w32(object + 0x14, (u32)-1);
                mem_w32(object + 0x18, (u32)-1);
                if (mem_s32(object + 4) == 25 && !(mem_u16(object + 0x20) & 0x100)) {
                    ladder_hinge_start(1, 1);
                    mem_w16(object + 0x20, (u16)(mem_u16(object + 0x20) & 0x7FFF));
                }
            }
            if ((f64)mem_f32(object + 0x48) < -20.0)
                object_clear(j);
        }
        if (mem_u16(object + 0x20) & 3) {
            Vec3 move, pos = {mem_f32(object + 0x44), mem_f32(object + 0x48), mem_f32(object + 0x4C)};
            vec_from_angle(mem_s32(object + 0x5C), mem_f32(object + 0x98), &move);
            move.y = mem_f32(object + 0xA0);
            vec_add(&pos, &move, &pos);
            mem_wf32(object + 0x44, pos.x);
            mem_wf32(object + 0x48, pos.y);
            mem_wf32(object + 0x4C, pos.z);
            f32 grown = mem_f32(object + 0x98) + mem_f32(object + 0x9C);
            mem_wf32(object + 0x98, (f64)grown <= 1.0 ? 1.0f : grown);
            grown = mem_f32(object + 0xA0) + mem_f32(object + 0xA4);
            mem_wf32(object + 0xA0, (f64)grown <= 1.0 ? 1.0f : grown);
        }
        ladder_object_update(j);
    }
}

// N64 0x801409B8: the first free object slot of 0-5 (type -1), or -1. Slots 4 and 5 are kept for
// the two ring steps while they are in place (g_tables_intact 0x01 / 0x02; in arena 24 two boxes, 0x20 / 0x40).
s32 object_free_slot() {
    s32 arena = mem_s32(A_ARENA);
    u8 tables = mem_u8(A_TABLES_INTACT);
    for (s32 j = 0; j < 6; j++) {
        if (mem_s32(A_OBJECTS + 180u * (u32)j) != -1)
            continue;
        if (arena < arena_id::FirstBackstage) {
            if ((j == 4 && (tables & 1)) || (j == 5 && (tables & 2)))
                continue;
        } else if (arena == arena_id::Area24) {
            if ((j == 4 && (tables & 0x20)) || (j == 5 && (tables & 0x40)))
                continue;
        }
        return j;
    }
    return -1;
}

// N64 0x80025C48 (main segment): whether weapon type `type` is allowed: one of the 12 types the
// options can switch off (0x80052D18) whose bit in 0x8009FDEA is set is not.
s32 weapon_type_allowed(s32 type) {
    u16 disabled = mem_u16(0x8009FDEA);
    for (s32 i = 0; i < 12; i++)
        if (type == mem_u8(0x80052D18 + (u32)i))
            return (disabled & (1u << i)) ? 0 : 1;
    return 1;
}

// N64 0x80140694: the object a grab gives the wrestler (states 0x8A, 0x8C, 0x91, 0xBD).
// - how 0x08 hands it the object it already has (holder and owner its slot, flags 0, ladder sides
//   free).
// - Else the type:
//   - with 0x04 (no caller passes it) the wrestler's own type (0x8014E05B by attrs +8; none, 0 returned,
//     without one);
//   - a signature weapon (attrs +9, less 1) on an 80% roll;
//   - otherwise a random one of the crowd types (g_crowd_weapon_types, 0x8014E064, -1 ended) that are
//     allowed (weapon_type_allowed; 14 and 22 not in type 0x100000).
// - It goes into a free slot (object_free_slot; 0 returned without one) at joint 17 (joints[15], the hand), held by the
//   wrestler (held_obj), type2 too with 0x02. weapon_flags takes the type's bits (0x8014DF80).
s32 weapon_pick_type(Wrestler *w, s32 how) {
    if (how & 8) {
        u32 object = A_OBJECTS + 180u * (u32)w->held_obj;
        mem_w32(object + 0x08, (u32)(s32)w->slot);
        mem_w32(object + 0x0C, (u32)(s32)w->slot);
        mem_w16(object + 0x20, 0);
        mem_w32(object + 0x14, (u32)-1);
        mem_w32(object + 0x18, (u32)-1);
        w->weapon_flags |= mem_u8(A_OBJECT_TYPE_FLAGS + (u32)mem_s32(object + 4));
        return 1;
    }
    s32 type;
    if (how & 4) {
        s8 own_type = mem_s8(w->attrs + offsetof(WrestlerAttrs, own_weapon));
        if (own_type == 0)
            return 0;
        type = mem_s8(0x8014E05B + (u32)(s32)own_type);
    } else if (mem_s8(w->attrs + offsetof(WrestlerAttrs, signature_weapon)) != 0 && chance_check(800)) {
        type = mem_s8(w->attrs + offsetof(WrestlerAttrs, signature_weapon)) - 1;
    } else {
        s8 choices[32];
        s32 n = 0;
        for (s32 i = 0;; i++) {
            s32 crowd_type = mem_s8(A_CROWD_WEAPON_TYPES + (u32)i);
            if (crowd_type == -1)
                break;
            if (!weapon_type_allowed(crowd_type))
                continue;
            if ((crowd_type == 14 || crowd_type == 22) && (g_match_type & match_type::Ladder))
                continue;
            choices[n++] = (s8)crowd_type;
        }
        s32 roll = rand_pool_next();
        type = choices[NM_REM(roll, n)];
    }
    s32 slot = object_free_slot();
    if (slot == -1)
        return 0;
    w->held_obj = slot;
    u32 object = A_OBJECTS + 180u * (u32)slot;
    mem_w32(object + 0x00, (u32)type);
    mem_w32(object + 0x08, (u32)(s32)w->slot);
    mem_w32(object + 0x0C, (u32)(s32)w->slot);
    mem_wf32(object + 0x44, w->joints[15].x);
    mem_wf32(object + 0x48, w->joints[15].y);
    mem_wf32(object + 0x4C, w->joints[15].z);
    w->weapon_flags |= mem_u8(A_OBJECT_TYPE_FLAGS + (u32)type);
    if (how & 2)
        mem_w32(object + 0x04, (u32)type);
    return 1;
}

// N64 0x8014310C: state 0x8A, taking a weapon from the crowd (over the barrier), or at a backstage wall.
// - Step 0: a ladder (family 3) is put down first; the stand set's 1 and the slide to 55 from the
//   wall over 8 frames (pair_scripted_place).
// - Step 1 (action_flags 0x01): the slide, then step 2.
// - Step 2: with wall flags +0x26 0x08 or zone ids 174-187, 367-379 or 147, the grab over the crowd
//   barrier 12374 (scratch_flags 0x01), else 13062; two frames from its end any held object is
//   dropped for good; at the end, with a weapon trait (attrs +6) and the chance it gives (kind 9), the weapon
//   (weapon_pick_type 1), then step 3.
// - Step 3: with the weapon (its type2 set from its type) 12376 / 13063 + its family 0-3 (family 3,
//   the ladder: 12379 pick up weapon / 13066, the empty-handed anim), without 12375 / 13066;
//   the events.
void state_8A_crowd_weapon_grab(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        if ((w->weapon_flags & weapon_flags::HoldingWeapon) && weapon_anim_family(w, 0) == 3)
            weapon_release(w, 0);
        wrestler_set_anim(w, anim_pick(ctx, 1, 0), 2);
        pair_scripted_place(w, nullptr);
        w->state_step++;
        [[fallthrough]];
    case 1:
        w->action_flags |= action_flags::Busy;
        if (pair_slide_step(w, nullptr))
            wrestler_set_step(w, 2);
        return;
    case 2: {
        u32 zone = w->grab_zone_info;
        u16 zone_id = mem_u16(zone + 36);
        s32 anim;
        if ((mem_u16(zone + 38) & 8) || (u32)(zone_id - 174) < 14 || (u32)(zone_id - 367) < 13
            || (s16)zone_id == 147) {
            anim = 12374;
            w->scratch_flags |= 1;
        } else {
            anim = 13062;
        }
        wrestler_set_anim(w, anim, 2);
        if (w->anim_frames_left == 2)
            weapon_release(w, 4);
        if (w->anim_frames_left > 0)
            return;
        if (mem_s8(w->attrs + offsetof(WrestlerAttrs, weapon_luck)) != 0 && chance_roll(w, nullptr, 9))
            weapon_pick_type(w, 1);
        wrestler_set_step(w, 3);
        return;
    }
    case 3: {
        s32 anim;
        if (w->weapon_flags & weapon_flags::HoldingWeapon) {
            u32 object = A_OBJECTS + 180u * (u32)w->held_obj;
            mem_w32(object + 4, mem_u32(object));
            // v1 still holds the type word just copied to +4
            anim = ((w->scratch_flags & 1) ? 12376 : 13063) + weapon_anim_family(w, (s32)mem_u32(object));
        } else {
            anim = (w->scratch_flags & 1) ? 12375 : 13066;
        }
        wrestler_set_anim(w, anim, 1);
        move_event(ctx, 0);
        return;
    }
    default:
        return;
    }
}



// N64 0x8014012C: clears the objects and places a match's own.
// - In ladder matches in a ring: the prize above it (object 3: 22 the belt in a title match, else 14) and the
//   ladder (object 6, type 25).
// - Backstage areas 20-23: the props at random spots.
// Renamed from ai_mode_14_grapple (World Tour's name by call graph; it is not that).
void objects_match_init(s32 pose) {
    for (s32 i = 0; i < 7; i++) {
        object_clear(i);
        if (pose)
            object_pose_in_place(i);
    }
    s32 arena = mem_s32(A_ARENA);
    const u32 objs = A_OBJECTS;
    if ((g_match_type & match_type::Ladder) && arena < arena_id::FirstBackstage) {
        u32 slot3 = objs + 3 * 180;
        f32 y;
        if (g_match_type & match_type::TitleMatch) {
            y = 500.0f;
            mem_w32(slot3, 22);
            mem_w32(slot3 + 4, 22);
            mem_w32(slot3 + 0x54, 2048);
            mem_w32(slot3 + 0x50, 0);
            mem_w32(slot3 + 0x58, 1024);
        } else {
            y = 520.0f;
            mem_w32(slot3, 14);
            mem_w32(slot3 + 4, 14);
            mem_w32(slot3 + 0x50, (u32)-1024);
            mem_w32(slot3 + 0x54, 0);
            mem_w32(slot3 + 0x58, 0);
        }
        mem_wf32(slot3 + 0x48, y);
        mem_w16(slot3 + 0x20, 40);
        mem_w32(slot3 + 0x1C, 10000);
        mem_wf32(slot3 + 0x44, 0.0f);
        mem_wf32(slot3 + 0x4C, 0.0f);
        u32 ladder = objs + 6 * 180;
        mem_w32(ladder, 25);
        mem_w32(ladder + 4, 25);
        mem_w16(ladder + 0x20, 0x8104);
        mem_w32(ladder + 0x50, (u32)-1024);
        mem_w32(ladder + 0x58, 1012);
        mem_w32(ladder + 0x1C, 10000);
        mem_wf32(ladder + 0x44, 0.0f);
        mem_w32(ladder + 0x54, 0);
        mem_w32(ladder + 0x5C, 1024);
        mem_wf32(ladder + 0x48, 126.0f);
        mem_wf32(ladder + 0x4C, 450.0f);
        ladder_hinge_start(0, 1);
        return;
    }
    u32 area = (u32)(arena - 20);
    if (area >= 4)
        return;
    u32 chances = mem_u32(0x8014DFEC + 4 * area);
    s32 n = mem_s8(0x8014DFFC + area);
    s32 spots = mem_s8(0x8014E000 + area);
    s32 kinds[16], at[16];
    for (s32 i = 0; i < n; i++) {
        for (;;) {
            s32 roll = rand_pool_next();
            s32 sum = 0;
            u32 entry = chances;
            bool dup = false, placed = false;
            while (sum < 1000) {
                sum += mem_s16(entry);
                s32 kind = mem_s16(entry + 2);
                entry += 4;
                if (roll < sum) {
                    for (s32 k = 0; k < i; k++)
                        if (kinds[k] == kind)
                            dup = true;
                    if (!dup) {
                        kinds[i] = kind;
                        placed = true;
                    }
                    break;
                }
            }
            if (!dup) {
                (void)placed;
                break;
            }
        }
    }
    for (s32 i = 0; i < n; i++) {
        if (n == spots) {
            at[i] = i;
            continue;
        }
        s32 spot = NM_REM(rand_pool_next(), spots);
        bool dup = false;
        for (s32 k = 0; k < i; k++)
            if (at[k] == spot)
                dup = true;
        if (dup)
            i--;
        else
            at[i] = spot;
    }
    u32 places = mem_u32(0x8014E04C + 4 * area);
    for (s32 i = 0; i < n; i++) {
        u32 object = objs + 180u * (u32)i;
        u32 place = places + 6u * (u32)at[i];
        mem_w32(object, (u32)kinds[i]);
        mem_w16(object + 0x20, 4);
        mem_w32(object + 0x1C, 10000);
        mem_w32(object + 4, (u32)kinds[i]);
        mem_wf32(object + 0x44, (f32)mem_s16(place));
        mem_wf32(object + 0x48, (f32)mem_s16(place + 2));
        mem_w32(object + 0x50, 0);
        mem_w32(object + 0x54, 0);
        mem_w32(object + 0x58, 0);
        mem_wf32(object + 0x4C, (f32)mem_s16(place + 4));
        s32 roll = rand_pool_next();
        mem_w32(object + 0x5C, (u32)(roll % 4096 - 2048));
        mem_w32(object + 0x60, 0);
        mem_w32(object + 0x68, 0);
        mem_w32(object + 0x7C, 0);
        mem_w32(object + 0x84, 0);
        mem_wf32(object + 0x64, -5.25f);
        mem_wf32(object + 0x80, -1.75f);
        if (kinds[i] == 24) {
            mem_wf32(object + 0x48, (f32)((f64)mem_f32(object + 0x48) + 20.0));
            mem_w32(object + 0x58, 1024);
        }
        if (kinds[i] == 18) {
            mem_wf32(object + 0x48, (f32)((f64)mem_f32(object + 0x48) + 50.0));
            mem_w32(object + 0x50, (u32)-1024);
        }
    }
}

}  // namespace nm
