// vp_aerial.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_aerial.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x80149894: aims a dive at `o`.
// - The flight lasts from the animation player's +0x12 to +0x13 frame (aux_timer, at least 1), with 6 turn
//   frames (slide_frames); dive_flags becomes 0x40.
// - By state, the minimum reach and where it ends (place_action_flags bits 0x08 / 0x10 / 0x20 / 0x40):
//   0x7B / 0x7E 0x20 (no turn 0x40); 0x7C / 0x81 100; 0x7D 60; 0x7F 100 and 0x20; 0x80 100 and 0x40 or
//   0x08 by scratch_flags 0x02; 0x82 / 0x84 / 0x85 60 into the ring (0x08); 0x83 / 0x86 60 and down 90
//   (0x30); 0xAE 60 and 0x20.
// - The aim is the line from point_120 to the opponent's joint by the record's aim byte, clamped by move:
//   - 272: within 512 of the corner past the side (0x80153C30, 480.83 out).
//   - 269 / 278: within 227 of the side's angle (0x80153C20, 0 when w has place_action_flags 0x40); 270: within
//     227 of 0x80153C40; for all three lockup_facing turned about.
//   - 273-275 / 281: within 341 of the facing.
//   - 256 / 257 / 279 (and 261 / 262 with dive_flags 0x02): within 455 of 0x80153C40 unless the opponent
//     has place_action_flags 0x40.
//   - 263 / 280 (264 with 0x02): within 1251 of 0x80153C30.
//   - 87: within 682 of 0x80153C10.
//   - lockup_facing takes the aim (turned about with record flag 0x08 for the turnbuckle dives).
// - The reach is the distance, at most twice the record's +0x02 scaled by the build (0x80154520;
//   dive_flags 0x01 when cut short) and at least the minimum; dive_target x / z = point_120 + the reach
//   along the aim.
// - Then a landing past z 230 is re-picked for two groups:
//   - 256 / 257 / 261 / 262 / 279 at an opponent with place_action_flags 0x40: 0x40 within 140 of the middle x, else
//     the floor (0x20) and down 90;
//   - 263 / 264 / 280 in arena kind 4 (0x800B5D14): 0x40 and level (step_vec.y 0) within 140, else unchanged.
// No Mercy: dive_aim (0x80138F54).
// - No ladder (No Mercy's dive_flags 0x80 / location 0x08 paths and the dive_aim_target table landing are gone;
//   dive_flags is set to 0x40 outright, not keeping 0x08).
// - State 0x80 (No Mercy 0x77) picks bit 0x40 or 0x08 by scratch_flags 0x02 and writes 7 / 1 to +0x2CE.
// - The into-the-ring states take 60 with no step_vec.y, the onto-the-floor ones always 60 and
//   -90 / frames.
// - 269 / 278 clamp about 0 when w has place_action_flags 0x40; the 256 group's clamp is skipped by the opponent's
//   place_action_flags 0x40, not w's ladder flag.
// - The turn-about record flag is at +0x1C (No Mercy +0x20).
// - Move 87 clamps within 682 of 0x80153C10 (No Mercy 75 takes the aim unclamped).
// - dive_target.y is not written; the end re-pick by z > 230 / |x| < 140 is new.
void dive_aim(Wrestler *w, Wrestler *o) {
    s32 frames = (s32)w->anim_player[0x13] - (s32)w->anim_player[0x12] + 1;
    w->aux_timer = (u16)frames;
    if (frames <= 0)
        w->aux_timer = 1;
    w->slide_frames = 6;
    w->dive_flags = dive_flags::Steered;
    f32 min_reach = 0.0f;
    switch (w->state) {
    case state::RopeTaunt: case state::ApronDiveMove271:  // 0x7B / 0x7E (No Mercy 0x72 / 0x75): onto the floor, no turn
        w->place_action_flags = (u16)((w->place_action_flags & (u16)~place_action_flags::AnyPlace) | place_action_flags::OnFloor);
        w->dive_flags &= (u8)~dive_flags::Steered;
        break;
    case state::RopesAerial: case state::RunningFlyingMove:  // 0x7C / 0x81
        min_reach = 100.0f;
        break;
    case state::AerialAttackAtDownedOpponent:  // 0x7D
        min_reach = 60.0f;
        break;
    case state::ApronDiveMove272:  // 0x7F: off the apron to the floor
        min_reach = 100.0f;
        w->place_action_flags = (u16)((w->place_action_flags & (u16)~place_action_flags::OnApron) | place_action_flags::OnFloor);
        break;
    case state::ApronToRingMove: {  // 0x80
        u16 placeless = (u16)(w->place_action_flags & (u16)~place_action_flags::AnyPlace);
        w->place_action_flags = placeless;
        // ? +0x58 (types.h: scratch_flags) tested as a flag bit; +0x2CE is anim_player[6] by its place,
        // written with 7 / 1 here.
        if (w->scratch_flags & 2) {
            w->place_action_flags = (u16)(placeless | place_action_flags::RaisedPlace);
            w->anim_player[6] = 7;
        } else {
            w->place_action_flags = (u16)(placeless | place_action_flags::InRing);
            w->anim_player[6] = 1;
        }
        min_reach = 100.0f;
        break;
    }
    case state::TurnbuckleDiveMoves256And257: case state::TurnbuckleDiveMoves261And262:
    case state::TurnbuckleDiveMove279:  // 0x82 / 0x84 / 0x85: turnbuckle dives into the ring
        min_reach = 60.0f;
        w->place_action_flags = (u16)((w->place_action_flags & (u16)~place_action_flags::OnApron) | place_action_flags::InRing);
        break;
    case state::TurnbuckleDiveMoves263And264: case state::TurnbuckleDiveMove280: {  // 0x83 / 0x86: turnbuckle dives out to the floor, down 90 over the flight
        f64 drop_step = -90.0 / (f64)(f32)(s16)w->aux_timer;
        min_reach = 60.0f;
        w->place_action_flags = (u16)((w->place_action_flags & (u16)~place_action_flags::InRing) | (place_action_flags::OnApron | place_action_flags::OnFloor));
        w->step_vec.y = (f32)drop_step;
        break;
    }
    case state::ApronDiveGenericMove87:  // 0xAE (No Mercy 0xC0)
        min_reach = 60.0f;
        w->place_action_flags = (u16)((w->place_action_flags & (u16)~place_action_flags::AnyPlace) | place_action_flags::OnFloor);
        break;
    default:
        break;
    }
    // The line to the opponent's joint by the record's aim byte: joints are 16 bytes apart from
    // +0xC8 (point_120), so joint k is at +0xB8 + 16k.
    struct { f32 dx, dist, dz; s32 angle; } seg;
    line_xz(&w->point_120, (const Vec3 *)((u8 *)o + 0xB8 + 16 * (s32)mem_s8(w->move + 0x10)), &seg);
    // Clamps the aim to within max_diff - 1 of base.
    auto clamp_to = [&](s32 base, s32 max_diff) {
        s32 off = angle_diff(base, seg.angle);  // angle_diff
        if (abs_i(off) >= max_diff)
            seg.angle = angle_add(base, off >= 0 ? -(max_diff - 1) : (max_diff - 1));
    };
    switch (w->move_num) {
    case 272: {
        s32 side = (w->pose_flags & pose_flags::CounterClockwise) ? ((w->ring_zone - 1) & 3) : w->ring_zone;
        Vec3 corner_pos;
        vec_from_angle(mem_s32(A_CORNER_OUT_ANGLES + 4 * side), 480.832611f, &corner_pos);  // the corner past the side
        struct { f32 dx, dist, dz; s32 angle; } corner_seg;
        line_xz(&w->point_120, &corner_pos, &corner_seg);
        s32 off = angle_diff(corner_seg.angle, seg.angle);  // angle_diff
        if (w->pose_flags & pose_flags::CounterClockwise) {
            if (off > 0)
                seg.angle = corner_seg.angle;
            else if (off < -512)
                seg.angle = angle_add(corner_seg.angle, 512);
        } else {
            if (off < 0)
                seg.angle = corner_seg.angle;
            else if (off >= 513)
                seg.angle = angle_add(corner_seg.angle, -512);
        }
        w->lockup_facing = seg.angle;
        break;
    }
    case 269: case 278: {
        s32 base = 0;
        if (!(w->place_action_flags & place_action_flags::RaisedPlace))
            base = mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->dir);  // the side's angle
        clamp_to(base, 228);
        w->lockup_facing = angle_add(seg.angle, 2048);
        break;
    }
    case 270:
        clamp_to(mem_s32(A_CORNER_IN_ANGLES + 4 * (s32)w->dir), 228);
        w->lockup_facing = angle_add(seg.angle, 2048);
        break;
    case 273: case 274: case 275: case 281:
        clamp_to(w->facing, 342);
        w->lockup_facing = seg.angle;
        break;
    case 261: case 262:
        w->dive_flags |= dive_flags::DownedTargetDive;
        [[fallthrough]];
    case 256: case 257: case 279:
        if (!(o->place_action_flags & place_action_flags::RaisedPlace))
            clamp_to(mem_s32(A_CORNER_IN_ANGLES + 4 * (s32)w->dir), 456);
        w->lockup_facing = seg.angle;
        if (mem_u32(w->move + 0x1C) & 8)
            w->lockup_facing = angle_add(seg.angle, 2048);
        break;
    case 264:
        w->dive_flags |= dive_flags::DownedTargetDive;
        [[fallthrough]];
    case 263: case 280:
        clamp_to(mem_s32(A_CORNER_OUT_ANGLES + 4 * (s32)w->dir), 1252);
        w->lockup_facing = seg.angle;
        if (mem_u32(w->move + 0x1C) & 8)
            w->lockup_facing = angle_add(seg.angle, 2048);
        break;
    case 87:
        clamp_to(mem_s32(A_SIDE_ANGLES + 4 * (s32)w->dir), 683);
        w->lockup_facing = seg.angle;
        break;
    default:
        break;
    }
    f64 base_reach = (f64)mem_s16(w->move + 2);
    // the build's reach scale
    f32 reach = (f32)((base_reach + base_reach) * (f64)mem_f32(A_BUILD_SCALES + 4 * (s32)mem_s8(w->attrs + offsetof(WrestlerAttrs, dive_reach))));
    if (reach <= seg.dist) {
        seg.dist = reach;
        w->dive_flags |= dive_flags::ReachCut;
    }
    if (seg.dist <= min_reach)
        seg.dist = min_reach;
    Vec3 aim_step;
    vec_from_angle(seg.angle, seg.dist, &aim_step);
    w->dive_target.x = w->point_120.x + aim_step.x;
    w->dive_target.z = w->point_120.z + aim_step.z;
    switch ((s16)w->move_num - 256) {
    case 0: case 1: case 5: case 6: case 23:  // 256 / 257 / 261 / 262 / 279: into the ring
        if (!(o->place_action_flags & place_action_flags::RaisedPlace))
            return;
        if (!(230.0 < (f64)w->dive_target.z))
            return;
        w->place_action_flags &= (u16)~place_action_flags::AnyPlace;
        if ((f64)absf(w->dive_target.x) < 140.0) {
            w->place_action_flags |= place_action_flags::RaisedPlace;
        } else {
            f64 drop_step = -90.0 / (f64)(f32)(s16)w->aux_timer;
            w->place_action_flags |= place_action_flags::OnFloor;
            w->step_vec.y = (f32)drop_step;
        }
        return;
    case 7: case 8: case 24:  // 263 / 264 / 280: out to the floor
        // ? 0x800B5D14: a byte global, 4 here lets the dive land on the 0x40 place (not known).
        if (mem_u8(A_ARENA_KIND_B5D14) != arena_kind::RaisedPlaceAtFar)
            return;
        if (!(230.0 < (f64)w->dive_target.z))
            return;
        if (!((f64)absf(w->dive_target.x) < 140.0))
            return;
        w->step_vec.y = 0.0f;
        w->place_action_flags = (u16)((w->place_action_flags & (u16)~place_action_flags::AnyPlace) | place_action_flags::RaisedPlace);
        return;
    default:
        return;
    }
}

// N64 0x8014A3DC: the landing test of w's special / aerial move.
// - The hit kind by move: 270 7, 268 5, 269 6, 271 / 272 8, 273 / 275 10, 274 11 (with the opponent's
//   +0x72 bits 0x03, both it and its opponent marked place_action_flags 0x200 for the test), 278 9, 281 16,
//   265 / 266 12, 87 25, else `kind`; then strike_hit_test.
// - A wrestler hit may counter (dive_counter: 0 returned), else the hit lands (dive_land_hit, 1
//   returned).
// No Mercy: special_move_kind (0x80139F10).
// - No 61 (31) case; 87 gives 25 where No Mercy's 75 gives 28.
// - The kind-11 test is on the opponent's byte +0x72 bits 0x03 (No Mercy action_flags 0xC0) and marks
//   place_action_flags 0x200 (No Mercy action_flags 0x08).
// - strike_hit_test takes (w, kind) with no object argument; there is no object branch (No Mercy
//   knocks an object for a result of 100 and up).
// - dive_flags 0x08 is not set on a landed hit.
s32 special_move_kind(Wrestler *w, Wrestler *o, s32 kind) {
    switch (w->move_num) {
    case 270: kind = 7; break;
    case 268: kind = 5; break;
    case 269: kind = 6; break;
    case 265: case 266: kind = 12; break;
    case 87: kind = 25; break;
    case 271: case 272: kind = 8; break;
    case 273: case 275: kind = 10; break;
    case 274: kind = 11; break;
    case 278: kind = 9; break;
    case 281: kind = 16; break;
    default: break;
    }
    s32 hit_slot;
    if (kind == 11 && (o->hold_flags & hold_flags::InHold)) {
        o->place_action_flags |= place_action_flags::Down;
        if ((u32)o->opponent >= 4) VP_UNDECOMPILED("special_move_kind: opponent slot out of range");  // the original does not check
        g_wrestlers[o->opponent].place_action_flags |= place_action_flags::Down;
        hit_slot = strike_hit_test(w, 11);
        o->place_action_flags &= (u16)~place_action_flags::Down;
        if ((u32)o->opponent >= 4) VP_UNDECOMPILED("special_move_kind: opponent slot out of range");  // the original does not check
        g_wrestlers[o->opponent].place_action_flags &= (u16)~place_action_flags::Down;
    } else {
        hit_slot = strike_hit_test(w, kind);
    }
    if (hit_slot == -1)
        return 0;
    if ((u32)hit_slot >= 4) VP_UNDECOMPILED("special_move_kind: hit slot out of range");  // the original does not check
    Wrestler *d = &g_wrestlers[hit_slot];
    if (dive_counter(d, w))
        return 0;
    dive_land_hit(w, d);
    return 1;
}

// N64 0x8014A740: w's dive lands on d.
// - On a pin / hold pair (0x47 / 0x4B / 0x4D / 0x60 the attacker, 0x48 / 0x4C / 0x4E / 0x61 the
//   defender's attacker) state_flags 0x10 breaks it up.
// - Otherwise d is paired with w (and targets w unless partners) and drops its weapon.
// - With place_action_flags 0x200 it takes the hit lying (0x6C).
// - Else strike flags 0x800 (hit_flags 0x800000 with w behind it), 10 spirit off in a taunt (0x1B), then:
//   - on the apron (place_action_flags 0x10): 0x79;
//   - a carrier (0x8A): state_flags 0x04;
//   - one being carried (0x8B) passes it to its carrier (state_flags 0x10, pose_flags 0x02 as its own);
//   - else by the frame flags (0x01 knocked down 0x04, 0x08 0x02) or the aftermath, else 0x30.
// No Mercy: dive_land_hit (0x8013A2F0).
// - The pair states are four of each (No Mercy three).
// - No hit_move_copy and no x1.25 damage for dive_flags 0x80; no ladder branch (No Mercy location 0x08,
//   LadderHit).
// - The facing bit is hit_flags 0x800000 (No Mercy 0x2000000); relative_facing takes two arguments.
// - The weapon drop is weapon_release(d) (No Mercy weapon_release(d, 0)).
// - No frame_flags 0x10 over-the-top branch.
// - The lying test is place_action_flags 0x200 (No Mercy action_flags 0x08) and the apron test place_action_flags 0x10
//   (No Mercy location 0x02).
void dive_land_hit(Wrestler *w, Wrestler *d) {
    w->hits_taken = 0;
    switch (d->state) {
    case state::PinAttacker: case state::GroundHoldAttacker: case state::PinFromMoveAttacker:
    case state::MountAttacker:  // 0x47 / 0x4B / 0x4D / 0x60: pin / hold attacker
        d->state_flags |= state_flags::BrokenUp;
        return;
    case state::PinDefender: case state::GroundHoldDefender: case state::PinFromMoveDefender:
    case state::MountDefender:  // 0x48 / 0x4C / 0x4E / 0x61: pin / hold defender
        if ((u32)d->opponent >= 4) VP_UNDECOMPILED("dive_land_hit: opponent slot out of range");  // the original does not check
        g_wrestlers[d->opponent].state_flags |= state_flags::BrokenUp;
        return;
    default:
        break;
    }
    d->pair_other = w->slot;
    if (w->partner != d->slot)
        d->opponent = w->slot;
    weapon_release(d);  // drops its weapon
    if (d->place_action_flags & place_action_flags::Down) {
        wrestler_set_state_now(d, state::HitWhileDown);  // 0x6C (No Mercy's HitWhileDown here)
        return;
    }
    d->strike_flags = strike_flags::Dive;
    d->hit_flags = 0;
    relative_facing(w, d);
    if (d->pose_flags & pose_flags::FromBehind)
        d->hit_flags |= hit_flags::FromBehind;
    if (d->state == state::Taunt)  // 0x1B taunt
        wrestler_add_spirit(d, -10);
    if (d->place_action_flags & place_action_flags::OnApron) {  // on the apron
        wrestler_set_state_free_now(d, state::KnockedOverTopRope);  // 0x79 (No Mercy's KnockedOverTopRope here)
        return;
    }
    if (d->state == state::CarryAttacker) {  // 0x8A (No Mercy's CarryAttacker here)
        d->state_flags |= 4;
        return;
    }
    if (d->state == state::CarryDefender) {  // 0x8B (No Mercy's CarryDefender here): the carrier lets go
        for (s32 i = 0; i < 4; i++) {
            Wrestler *carrier = &g_wrestlers[i];
            if (carrier->state != state::CarryAttacker)
                continue;
            if (d->pose_flags & pose_flags::FromBehind)
                carrier->pose_flags |= pose_flags::FromBehind;
            else
                carrier->pose_flags &= (u16)~pose_flags::FromBehind;
            carrier->state_flags |= 0x10;
            d->opponent = i;
            d->third_slot = w->slot;
            return;
        }
        return;
    }
    if (d->frame_flags & frame_flags::CornerSlumped) {
        d->strike_flags &= (u32)~strike_flags::Dive;
        d->hit_flags |= hit_flags::CornerKnockdown;
        if (d->pose_flags & pose_flags::FaceDown)
            d->hit_flags |= hit_flags::FromBehind;
        else
            d->hit_flags &= (u32)~hit_flags::FromBehind;
    }
    if (d->frame_flags & frame_flags::HeldUpsideDown) {
        d->strike_flags &= (u32)~strike_flags::Dive;
        d->hit_flags |= hit_flags::UpsideDownFall;
    }
    if (move_aftermath_check(w, w, d, 0))
        return;
    wrestler_set_state_free_now(d, state::KnockedDown);  // 0x30 (No Mercy's KnockedDown here)
}

// N64 0x8014ACEC: state 0x0A, up on the turnbuckle.
// - Step 0 (weapon dropped, scratch_flags 0x01):
//   - from the apron (place_action_flags 0x10): the climb onto the turnbuckle (7394, or 7395 when pose_flags 0x04 is
//     clear; 7396 / 7397 with pose_flags 0x1000, cleared either way; aux_timer 4 / 5), step 2;
//   - from the ring: the move's climb (7376 + k, the climb kind k from record flag 0x08 and trait attrs
//     +0x30 0x1000000; an opponent with place_action_flags 0x200 gets the animation's anim_player[4] of escape time)
//     with the slide (pair_scripted_place), step 1.
// - Steps 1-2: R sets scratch_flags 0x02 (get down), the control stick pushed (stick_pushed) 0x04 (taunt).
// - Step 1: the slide.
// - Step 2: at its end the facing by k (0x80153C30, or 0x80153C40 from 2), the perch 7387 (place_action_flags
//   0x01), step 3.
// - Step 3 (act_flags 0x02, place_action_flags 0x84, pose_flags 0x100), the perch:
//   - 0x04 while count_timer is below 150 taunts (move 233, step 6);
//   - it waits only while A / B / C-down is held, count_timer counting those frames (and the taunt's)
//     up to 150; with none held it goes on at once;
//   - a tag or the illegal man's way back with 0x28;
//   - it gets down (0x02, by k 7382 / 7381 / 7399 / 7398, step 4) when told to, unable to act or on
//     end_flags 0x01 with the opponent in the ring, or, legal (role_flags 0x08), under rule 0x404 with
//     the opponent at place_action_flags 0x30;
//   - otherwise the dive by climb_check (states 0x82-0x86), none also getting down.
// - Step 4: the climb down and events.
// - Step 5: the events (74).
// - Step 6: the taunt (act_flags 0x08, R gets down; object_spawn_for_move in mode 1 does nothing); at its
//   end misc_flags 0x80,
//   apply_damage, back to the perch.
// No Mercy: state_0A_turnbuckle_perch (0x8013A9D4).
// - The weapon drop is weapon_release(w) (No Mercy weapon_release(w, 0)).
// - The opponent's escape time is added on place_action_flags 0x200 (No Mercy action_flags 0x08).
// - pair_scripted_place takes three arguments (w, 0, 0).
// - The tag / leave test skips on role_flags 0x08 (No Mercy 0x10).
// - The rules test is g_match_rules 0x404 alone (No Mercy rules 0x400 or match type 0x10000) with the
//   opponent's place_action_flags 0x30 and role_flags 0x08 (No Mercy location 0x406, role_flags 0x14).
// - Step 6 sets act_flags / place_action_flags / count_timer before object_spawn_for_move (No Mercy after), and at
//   its end calls apply_damage(w, w, o) once where No Mercy calls hit_move_copy(w, w) and
//   spirit_exchange(w, o, w).
// - The get-down animation of an out-of-range aux_timer is a stale register.
void state_0A_turnbuckle_perch(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    tag_reach_flags_update(w);
    switch (w->state_step) {
    case 0:
        weapon_release(w);  // drops its weapon
        if (w->place_action_flags & place_action_flags::OnApron) {  // on the apron: climb the turnbuckle from there
            w->scratch_flags |= 1;
            s32 anim, climb_kind;
            if (w->pose_flags & pose_flags::CounterClockwise) {
                climb_kind = 4;
                anim = (w->pose_flags & pose_flags::RunningClimb) ? 7396 : 7394;
            } else {
                climb_kind = 5;
                anim = (w->pose_flags & pose_flags::RunningClimb) ? 7397 : 7395;
            }
            w->aux_timer = (u16)climb_kind;
            w->pose_flags &= (u16)~pose_flags::RunningClimb;
            wrestler_set_anim(w, anim, 3);
            w->state_step = 2;
            return;
        }
        {
            w->scratch_flags |= 1;
            wrestler_start_move(w, ctx->slot, w->move_num);
            s32 climb_kind = ((mem_u32(w->move + 0x1C) & 8) == 0) * 2 + (mem_u8(w->attrs + offsetof(WrestlerAttrs, traits)) & (trait::PerchJump >> 24));  // the top byte of the word
            w->aux_timer = (u16)climb_kind;
            wrestler_set_anim(w, climb_kind | 0x1CD0, 2);  // 7376 + climb_kind: the climb from the ring
            Wrestler *o = ctx->rec_a;
            if (o->place_action_flags & place_action_flags::Down)
                o->escape = (s16)(o->escape + w->anim_player[4]);
            pair_scripted_place(w, nullptr, 0);
            w->state_step++;
        }
        [[fallthrough]];
    case 1:
        if (ctx->pressed & btn::R)
            w->scratch_flags |= 2;
        if (ctx->stick_pushed)
            w->scratch_flags |= 4;
        if (!pair_slide_step(w, nullptr))
            return;
        w->state_step = (w->scratch_flags & 1) ? (s16)(w->state_step + 1) : (s16)5;
        return;
    case 2: {
        w->act_flags |= act_flags::Climbing;
        if (ctx->pressed & btn::R)
            w->scratch_flags |= 2;
        if (ctx->stick_pushed)
            w->scratch_flags |= 4;
        if (w->anim_frames_left > 0)
            return;
        s32 climb_kind = (s16)w->aux_timer;
        if (climb_kind >= 0) {
            if (climb_kind < 2)
                w->facing = mem_s32(A_CORNER_OUT_ANGLES + 4 * (s32)w->dir);
            else if (climb_kind < 6)
                w->facing = mem_s32(A_CORNER_IN_ANGLES + 4 * (s32)w->dir);
        }
        wrestler_set_anim(w, 7387, 1);  // the perch
        w->count_timer = 0;
        w->place_action_flags |= place_action_flags::Busy;
        w->state_step++;
        return;
    }
    case 3: {
        w->act_flags |= act_flags::Perched;
        w->place_action_flags |= (place_action_flags::Aerial | place_action_flags::AtCornerPost);
        w->pose_flags |= pose_flags::HeadLook;
        if (match_play_stopped())  // No Mercy's match_play_stopped
            w->scratch_flags |= 2;
        if (ctx->pressed & btn::R)
            w->scratch_flags |= 2;
        if (ctx->stick_pushed)
            w->scratch_flags |= 4;
        u16 requests = w->scratch_flags;
        if (!(requests & 2)) {
            if ((requests & 4) && (s16)w->count_timer < 150) {  // the taunt up top
                w->scratch_flags = (u16)(requests & 0xFFFB);
                wrestler_start_move(w, ctx->slot, 233);
                wrestler_set_anim(w, move_anim_id(w, 0), 1);
                spirit_update(w, 5);
                w->misc_flags &= (u16)~misc_flags::TauntDone;
                taunt_hold_opponent(ctx);
                w->state_step = 6;
                return;
            }
            if ((ctx->pressed & (btn::L | btn::CUp)) && !(w->role_flags & role_flags::Legal)) {
                if (tag_try_partner(ctx))
                    return;
                if (apron_partner_start(w))
                    return;
            }
            if (ctx->buttons & (btn::A | btn::B | btn::CDown)) {
                w->count_timer = (u16)(w->count_timer + 1);
                if ((s16)w->count_timer < 150)
                    return;
            }
        }
        if (!wrestler_may_act(w) && (ctx->rec_a->place_action_flags & place_action_flags::InRing))
            w->scratch_flags |= 2;
        if ((ctx->self->end_flags & end_flags::Out) && (ctx->rec_a->place_action_flags & place_action_flags::InRing))
            w->scratch_flags |= 2;
        if ((g_match_rules & (match_rules::InRingOnly | match_rules::OverTheTop)) &&
            (ctx->rec_a->place_action_flags & (place_action_flags::OnApron | place_action_flags::OnFloor)) && (w->role_flags & role_flags::Legal))
            w->scratch_flags |= 2;
        if (w->scratch_flags & 2) {  // getting down
            s32 anim;
            switch ((u32)(s32)(s16)w->aux_timer) {
            case 0: case 1: anim = 7382; break;
            case 2: case 3: anim = 7381; break;
            case 4: anim = 7399; break;
            case 5: anim = 7398; break;
            default:
                // ? the original passes s1 unset (the caller's value) for any other aux_timer.
                VP_UNDECOMPILED("state_0A: getting down with an out-of-range aux_timer");
            }
            wrestler_set_anim(w, anim, 1);
            w->state_step++;
            return;
        }
        s32 dive_move = climb_check(w, ctx->rec_a);
        if (!dive_move) {
            w->scratch_flags |= 2;
            return;
        }
        wrestler_start_move(w, ctx->slot, dive_move);
        s32 dive_state;
        switch ((u32)(dive_move - 256)) {
        case 0: case 1: dive_state = state::TurnbuckleDiveMoves256And257; break;  // 256 / 257: 0x82
        case 5: case 6: dive_state = state::TurnbuckleDiveMoves261And262; break;  // 261 / 262: 0x84
        case 7: case 8: dive_state = state::TurnbuckleDiveMoves263And264; break;  // 263 / 264: 0x83
        case 23: dive_state = state::TurnbuckleDiveMove279; break;                // 279: 0x85
        case 24: dive_state = state::TurnbuckleDiveMove280; break;                // 280: 0x86
        default:
            // ? the original passes s3 unset (the caller's value) for any other move.
            VP_UNDECOMPILED("state_0A: a dive of no state");
        }
        wrestler_set_state_now(w, dive_state);
        return;
    }
    case 4:
        w->act_flags |= act_flags::ClimbingDown;
        if (w->anim_frame < w->anim_player[14])
            w->place_action_flags |= (place_action_flags::Aerial | place_action_flags::AtCornerPost);
        move_event(ctx, 0);
        return;
    case 5:
        move_event(ctx, 74);
        return;
    case 6:
        w->count_timer = (u16)(w->count_timer + 1);
        w->act_flags |= act_flags::Taunting;
        w->place_action_flags |= (place_action_flags::Aerial | place_action_flags::AtCornerPost);
        object_spawn_for_move(w, nullptr, 1);
        if (ctx->pressed & btn::R)
            w->scratch_flags |= 2;
        if (w->anim_frames_left > 0)
            return;
        w->misc_flags |= misc_flags::TauntDone;
        apply_damage(w, w, ctx->rec_a);  // No Mercy: hit_move_copy(w, w) and spirit_exchange(w, o, w)
        wrestler_set_anim(w, 7387, 1);  // back to the perch
        w->state_step = 3;
        return;
    default:
        return;
    }
}

// N64 0x8014C54C: states 0x82-0x86, the dive off the turnbuckle, place_action_flags 0x04 throughout.
// - Step 0: the aim (the move's animation, set for dive_aim to read its flight frames and replaced at
//   once by 7386, which plays through the turn), falling straight into step 1.
// - Step 1: the turn to lockup_facing (136 a frame), then the move's animation (mode 3): the leap.
// - Step 2 clears this slot's frame bits and runs the landing test:
//   - dive_flags 0x02 dives: kind 14 (a held opponent, +0x72 bits 0-1, marked place_action_flags 0x200 with its
//     opponent for it); on a wrestler marked 0x200 or held, dive_flags 0x08 and either breaks a pin /
//     ground hold pair up (0x20) or adds 30 to its count_timer; on one standing 0x0C and dive_land_hit.
//   - 0x85 / 0x86: kind 15 with dive_land_hit.
//   - The others: kind 13, with dive_counter first (a countered dive stays in step 2).
// - Steps 2-3: the push-apart (not dive_flags 0x02) and the flight (aerial_step). At its end 0x83 / 0x86 set
//   pos.y (90 with place_action_flags 0x58, else 0). Then:
//   - dive_flags 0x02 dives: a miss style 3, step 5; a 0x04 hit style 1, step 4; with 0x10 (wait_for_diver)
//     the target goes to 0x34 step 7 and is not hit: step 6 (style 2) with move flag 0x10 when it faces
//     up, else step 5 (style 3);
//     move flag 0x200 moves that land from the side (683-1365 off the opponent's facing, not dive_flags
//     0x01, on the opponent, face up) go into the pin pair (0x47 / 0x48 step 3), else 0x6C on the
//     target, step 4.
//   - Others: anim_end_apply, then the settle (0x33, with a hit) or the move's spirit and the
//     self-damage.
// - Steps 4-6: the push-apart and bounds.
//   - Step 4: the events (0x80).
//   - Step 5: at the end the move's spirit and, landing lying, the self-damage (generic move 35).
//   - Step 6: at the end w takes generic move 36 itself (the opponent as attacker), then the settle.
// No Mercy: state_79_dive (0x8013C164).
// - Step 0 does not clear dive_flags or pick the animation mode by the ladder (location 8): both
//   animations are mode 1, the second 7386 (No Mercy 12091), and step 0 falls into step 1 the same frame
//   (No Mercy returns).
// - Step 1's animation is mode 3 (No Mercy 1).
// - The frame-bit clear is in step 2 only and unconditional (No Mercy in steps 2-3 unless dive_flags 0x08).
// - strike_hit_test and stats_count take no object / defender argument. No object hit (t >= 100) branch.
// - A countered kind-13 dive does not advance the step.
// - No move_table_break in steps 4-6; the push-apart is inlined (No Mercy's aerial_push_apart).
// - The end-of-flight pos.y is set only in 0x83 / 0x86, with place_action_flags 0x58 (No Mercy every state,
//   location 0x43).
// - The 0x04 hit plays style 1 (No Mercy 4).
// - The target of a move flag 0x200 dive that makes no pin, or of a plain hit, gets state 0x6C only, and
//   not with dive_flags 0x20 (No Mercy copies the hit move, x1.25 from a ladder, then HitWhileDown).
// - No x1.25 ladder damage anywhere; the self-damage is generic move 35 / 36 through apply_damage (No
//   Mercy 25 / 26 with hit_move_copy + apply_damage).
void state_82_dive(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    w->place_action_flags |= place_action_flags::Aerial;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        dive_aim(w, o);
        wrestler_set_anim(w, 7386, 1);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (!wrestler_turn_toward(w, w->lockup_facing, 136, 0))
            return;
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        w->state_step++;
        return;
    case 2: {
        // 0x80174EF4: the frame bits (No Mercy's g_frame_bits); 0x801543BC: the per-slot bits
        // (No Mercy's A_SLOT_BITS)
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot));
        if (w->dive_flags & dive_flags::DownedTargetDive) {
            if (o->hold_flags & hold_flags::InHold) {  // the opponent is held (No Mercy's action_flags 0xC0)
                o->place_action_flags |= place_action_flags::Down;
                // the original does not check the slot
                if ((u32)o->opponent >= 4) VP_UNDECOMPILED("o->opponent out of range");
                g_wrestlers[o->opponent].place_action_flags |= place_action_flags::Down;
                w->dive_hit = strike_hit_test(w, 14);
                o->place_action_flags &= (u16)~place_action_flags::Down;
                if ((u32)o->opponent >= 4) VP_UNDECOMPILED("o->opponent out of range");
                g_wrestlers[o->opponent].place_action_flags &= (u16)~place_action_flags::Down;
            } else {
                w->dive_hit = strike_hit_test(w, 14);
            }
            s32 hit_slot = w->dive_hit;
            if (hit_slot == -1)
                goto flight;
            // the original does not check the slot
            if ((u32)hit_slot >= 4) VP_UNDECOMPILED("dive_hit out of range");
            Wrestler *d = &g_wrestlers[hit_slot];
            u8 ea_flags = w->dive_flags;
            w->dive_flags = ea_flags | dive_flags::Landed;
            if ((d->place_action_flags & place_action_flags::Down) || (d->hold_flags & hold_flags::InHold)) {
                switch ((s16)(d->state - state::PinAttacker)) {
                case 0: case 4: case 6: case 25:  // states 0x47, 0x4B, 0x4D, 0x60 (the attacker side)
                    d->state_flags |= state_flags::BrokenUp;
                    w->dive_flags |= dive_flags::BrokeUpPair;
                    break;
                case 1: case 5: case 7: case 26:  // states 0x48, 0x4C, 0x4E, 0x61 (the defender side)
                    // the original does not check the slot
                    if ((u32)d->opponent >= 4) VP_UNDECOMPILED("d->opponent out of range");
                    g_wrestlers[d->opponent].state_flags |= state_flags::BrokenUp;
                    w->dive_flags |= dive_flags::BrokeUpPair;
                    break;
                default:
                    d->count_timer = (u16)(d->count_timer + 30);
                    break;
                }
            } else {
                w->dive_flags = ea_flags | (dive_flags::HitStanding | dive_flags::Landed);
                dive_land_hit(w, d);
            }
        } else if ((u32)((u16)w->state - state::TurnbuckleDiveMove279) < 2) {  // 0x85 / 0x86
            s32 hit_slot = strike_hit_test(w, 15);
            w->dive_hit = hit_slot;
            if (hit_slot == -1)
                goto flight;
            // the original does not check the slot
            if ((u32)w->dive_hit >= 4) VP_UNDECOMPILED("dive_hit out of range");
            Wrestler *d = &g_wrestlers[w->dive_hit];
            w->dive_flags |= dive_flags::Landed;
            dive_land_hit(w, d);
        } else {
            s32 hit_slot = strike_hit_test(w, 13);
            w->dive_hit = hit_slot;
            if (hit_slot == -1)
                goto flight;
            // the original does not check the slot
            if ((u32)hit_slot >= 4) VP_UNDECOMPILED("dive_hit out of range");
            if (dive_counter(&g_wrestlers[hit_slot], w))
                goto flight;  // countered: the step is not advanced
            if ((u32)w->dive_hit >= 4) VP_UNDECOMPILED("dive_hit out of range");
            Wrestler *d = &g_wrestlers[w->dive_hit];
            w->dive_flags |= dive_flags::Landed;
            dive_land_hit(w, d);
        }
        w->state_step++;
        goto flight;
    }
    case 3:
    flight: {
        if (!(w->dive_flags & dive_flags::DownedTargetDive)) {
            // the push-apart past the hold frame (No Mercy's aerial_push_apart(w, 0), inlined)
            s32 past_hold = 0;
            f32 scale;
            if ((s32)w->anim_player[9] < w->anim_frame) {
                scale = (f32)((f64)((f32)w->anim_frames_left /
                                    (f32)((s32)w->anim_player[4] - (s32)w->anim_player[9])) * 8.0 + 6.0);
                past_hold = 1;
            }
            if (past_hold) {
                wrestler_slide(w, scale);
                if (pose_lying(w))
                    w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
            }
        }
        aerial_step(w, o, 0);
        if (w->anim_frames_left > 0)
            return;
        if (w->state == state::TurnbuckleDiveMoves263And264 || w->state == state::TurnbuckleDiveMove280) {
            if (w->place_action_flags & (place_action_flags::InRing | place_action_flags::OnApron | place_action_flags::RaisedPlace))
                w->pos.y = 90.0f;
            else
                w->pos.y = 0.0f;
        }
        u8 ea_flags = w->dive_flags;
        if (!(ea_flags & dive_flags::DownedTargetDive)) {
            anim_end_apply(w);
            if (w->dive_flags & dive_flags::Landed) {
                stats_count(w, 0);
                wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x33 settle
                return;
            }
            // the move's spirit (record +0x18), and a landing lying down hurts w itself
            wrestler_add_spirit(w, mem_s8(w->move + 0x18));
            if (pose_lying_set_flags(w)) {
                wrestler_set_generic_move(w, 35);
                apply_damage(w, w, w);
            }
            wrestler_settle_pose(w);
            return;
        }
        if (!(ea_flags & dive_flags::Landed)) {  // missed
            wrestler_set_anim(w, move_anim_id(w, 3), 1);
            w->state_step = 5;
            return;
        }
        // the original does not check the slot
        if ((u32)w->dive_hit >= 4) VP_UNDECOMPILED("dive_hit out of range");
        Wrestler *d = &g_wrestlers[w->dive_hit];
        if (ea_flags & dive_flags::HitStanding) {
            wrestler_set_anim(w, move_anim_id(w, 1), 1);
            w->state_step = 4;
            return;
        }
        if (ea_flags & dive_flags::TargetKeptDown) {
            wrestler_set_state_now(d, state::LyingDown);  // 0x34 (No Mercy's LyingDown)
            d->state_step = 7;
            d->opponent = ctx->slot;
            if (!(d->pose_flags & pose_flags::FaceDown) && (mem_u32(w->move + 0x1C) & 0x10)) {
                wrestler_set_anim(w, move_anim_id(w, 2), 1);
                w->state_step = 6;
                return;
            }
            wrestler_set_anim(w, move_anim_id(w, 3), 1);
            w->state_step = 5;
            return;
        }
        if (mem_u32(w->move + 0x1C) & 0x200) {
            if (!(ea_flags & dive_flags::BrokeUpPair)) {
                if (ctx->slot != d->partner)
                    d->opponent = ctx->slot;
                d->pair_other = ctx->slot;
                s32 facing_off = abs_i(angle_diff(w->lockup_facing, o->facing));  // angle_diff
                if (!(w->dive_flags & dive_flags::ReachCut) && w->dive_hit == ctx->slot_a && !(d->pose_flags & pose_flags::FaceDown) &&
                    (u32)(facing_off - 683) < 683) {
                    // from the side onto the opponent, face up: into the pin pair
                    wrestler_set_anim(w, move_anim_id(w, 1), 1);
                    w->place_action_flags |= place_action_flags::Busy;
                    w->update_flags |= (update_flags::Updated | update_flags::PairLeader);
                    o->place_action_flags |= place_action_flags::Busy;
                    o->update_flags |= update_flags::Updated;
                    w->pair_slot = ctx->slot_a;
                    stats_count(w, 0);
                    wrestler_set_state(w, state::PinAttacker);  // 0x47 (No Mercy's PinAttacker)
                    wrestler_set_state(o, state::PinDefender);  // 0x48 (No Mercy's PinDefender)
                    w->state_step = 3;
                    o->state_step = 3;
                    return;
                }
                wrestler_set_state_now(d, state::HitWhileDown);  // 0x6C (No Mercy's HitWhileDown)
            }
            wrestler_set_anim(w, move_anim_id(w, 4), 1);
            w->state_step = 4;
            return;
        }
        wrestler_set_anim(w, move_anim_id(w, 1), 1);
        if (!(w->dive_flags & dive_flags::BrokeUpPair)) {
            wrestler_set_state_now(d, state::HitWhileDown);  // 0x6C (No Mercy's HitWhileDown)
            if (ctx->slot != d->partner)
                d->opponent = ctx->slot;
            d->pair_other = ctx->slot;
        }
        w->state_step = 4;
        return;
    }
    case 4: {
        f32 scale = (f32)((f64)((f32)w->anim_frames_left / (f32)w->anim_player[4]) * 8.0 + 6.0);
        wrestler_slide(w, scale);
        if (pose_lying(w))
            w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 128);
        return;
    }
    case 5: {
        f32 scale = (f32)((f64)((f32)w->anim_frames_left / (f32)w->anim_player[4]) * 8.0 + 6.0);
        wrestler_slide(w, scale);
        if (pose_lying(w))
            w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_add_spirit(w, mem_s8(w->move + 0x18));
        if (pose_lying_set_flags(w)) {
            wrestler_set_generic_move(w, 35);
            apply_damage(w, w, w);
        }
        wrestler_settle_pose(w);
        return;
    }
    case 6: {
        f32 scale = (f32)((f64)((f32)w->anim_frames_left / (f32)w->anim_player[4]) * 8.0 + 6.0);
        wrestler_slide(w, scale);
        if (pose_lying(w))
            w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(w, 36);
        apply_damage(w, o, w);
        anim_end_apply(w);
        wrestler_settle_pose(w);
        return;
    }
    default:
        return;
    }
}

// N64 0x8014A0B0: one frame of a dive's flight.
// - With `aim` the aim is taken at the take-off frame (animation player +0x12).
// - Every frame pose_flags 0x40 (in the air).
// - From take-off to landing (+0x12 to +0x13), with dive_flags 0x40:
//   - first the turn (slide_frames: pos turned about point_120 toward lockup_facing, written straight
//     into pos x / z);
//   - then the flight (aux_timer: step_vec x / z set toward dive_target, measured from the move's lead
//     joint, or for lead byte 20 the middle of joints 17 and 9, above 20 of 15 and 8,
//     a frame's share of the distance, and w moved by
//     it; 0x82-0x86 with place_action_flags 0x20 also climb or drop by step_vec.y).
// - dive_flags 0x10 stays only while the opponent lies (0x34, step 3) for a dive_flags 0x02 dive.
// - From the animation player's +0x08 frame (0x83) or +0x09 (others) on: off the apron (place_action_flags 0x10) and
//   the air (pose_flags 0x40), and kept in bounds (4.0).
// No Mercy: aerial_step (0x801399B0).
// - No location 0x18 clear and no ladder-side free in the flight window.
// - The turn writes the turned point into pos (x / z) with point_at_offset instead of
//   wrestler_translate by a difference.
// - The flight vector is written to w->step_vec (x / z), not a local, and the lead point's y is not
//   zeroed.
// - The climb is states 0x82-0x86 and needs place_action_flags 0x20 (No Mercy 0x79-0x7D, no flag test).
// - The opponent test is 0x34 step 3 (No Mercy 0x31).
// - The +0x08 frame is state 0x83's (No Mercy 0x7A).
// - The end clears place_action_flags 0x10 (No Mercy location 0x02).
void aerial_step(Wrestler *w, Wrestler *o, s32 aim) {
    if (aim && w->anim_frame == (s32)w->anim_player[0x12])
        dive_aim(w, o);
    w->pose_flags |= pose_flags::Airborne;
    if (!(w->anim_frame < (s32)w->anim_player[0x12]) && !((s32)w->anim_player[0x13] < w->anim_frame) &&
        (w->dive_flags & dive_flags::Steered)) {
        // the turned point and the lead point share a stack slot (sp+0x10, `point`) in the original; seg
        // shares rel's (sp+0x20)
        Vec3 point;
        if (w->slide_frames > 0) {
            // the turn: pos turned about point_120 by the rest of the way to lockup_facing
            Vec3 rel;
            point.y = w->pos.y;  // stored before the calls; point_at_offset writes only x and z
            vec_sub(&w->pos, &w->point_120, &rel);
            point_at_offset(&w->pos, &rel, angle_diff(0, w->facing), &point);  // angle_diff
            vec_sub(&point, &w->pos, &rel);
            w->facing = angle_add(w->facing, VP_DIV(angle_diff(w->lockup_facing, w->facing), (s32)w->slide_frames));
            point_at_offset(&w->point_120, &rel, w->facing, &w->pos);  // pos x / z only
            w->slide_frames = (s16)(w->slide_frames - 1);
        }
        if ((s16)w->aux_timer > 0) {
            // the lead point: the move's joint (record +0x0D), or the middle of joints 17 / 9 (20) or
            // 15 / 8 (21 and up); joint k is at +0xB8 + 16k (joint 1 is point_120)
            s32 lead_joint = mem_s8(w->move + 13);
            if (lead_joint >= 20) {
                s32 a, b;
                if (lead_joint == 20) {
                    a = 17;
                    b = 9;
                } else {
                    a = 15;
                    b = 8;
                }
                const Vec3 *joint_a_pos = (const Vec3 *)((u8 *)w + 0xB8 + 16 * a);
                const Vec3 *joint_b_pos = (const Vec3 *)((u8 *)w + 0xB8 + 16 * b);
                point.x = (f32)((f64)(joint_a_pos->x - joint_b_pos->x) * 0.5 + (f64)joint_b_pos->x);
                point.z = (f32)((f64)(joint_a_pos->z - joint_b_pos->z) * 0.5 + (f64)joint_b_pos->z);
            } else {
                point.x = ((const Vec3 *)((u8 *)w + 0xB8 + 16 * lead_joint))->x;
                point.z = ((const Vec3 *)((u8 *)w + 0xB8 + 16 * (s32)mem_s8(w->move + 13)))->z;
            }
            // ? point.y is left as the turn wrote it this frame (pos.y), or unset; line_xz reads
            // only x and z
            struct { f32 dx, dist, dz; s32 angle; } seg;
            line_xz(&point, &w->dive_target, &seg);
            vec_from_angle(seg.angle, seg.dist / (f32)(s16)w->aux_timer, &w->step_vec);  // x / z only
            wrestler_translate(w, &w->step_vec);
            if (w->state < state::TurnbuckleDiveMove280 + 1 && !(w->state < state::TurnbuckleDiveMoves256And257) &&
                (w->place_action_flags & place_action_flags::OnFloor))  // 0x82-0x86
                w->pos.y = w->pos.y + w->step_vec.y;
            w->aux_timer = (u16)(w->aux_timer - 1);
        }
    }
    // the asm compares the opponent's state and state_step as one word with 0x00340003
    if ((w->dive_flags & dive_flags::DownedTargetDive) && !(o->state == state::LyingDown && o->state_step == 3))
        w->dive_flags &= (u8)~dive_flags::TargetKeptDown;
    // 0x83: the +0x08 frame
    u8 grounded_frame = w->state == state::TurnbuckleDiveMoves263And264 ? w->anim_player[8] : w->anim_player[9];
    if (!(w->anim_frame < (s32)grounded_frame)) {
        w->place_action_flags &= (u16)~place_action_flags::OnApron;  // off the apron
        w->pose_flags &= (u16)~pose_flags::Airborne;  // out of the air
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
    }
}

// N64 0x8014A600: whether `d` counters w's dive.
// - Not w's partner.
// - One with w behind it (pose_flags 0x02), not being carried (0x8B), with a timed press dodges (0x71).
// - One blocking (0x4F, under 3 frames in) or with a timed press, unless role_flags 0x01, catches it
//   (0x4F step 3, the two paired).
// - The counter sound (300) and statistics either way.
// No Mercy: dive_counter (0x8013A1A4).
// - relative_facing takes two arguments (No Mercy three); stats_count takes (d, 1) with no second
//   wrestler.
// - The sound is 300 (No Mercy 21).
// - The states are 0x8B / 0x71 / 0x4F (No Mercy CarryDefender 0x82 / DiveDodge 0x68 / Blocking 0x4C).
s32 dive_counter(Wrestler *d, Wrestler *w) {
    relative_facing(w, d);
    if (w->partner == d->slot)
        return 0;
    if (d->pose_flags & pose_flags::FromBehind) {
        if (d->state == state::CarryDefender)  // 0x8B
            return 0;
        if (!timed_press_check(d, 0, 0, 2))
            return 0;
        host_sfx_slot(d->slot, 300);  // the counter sound
        stats_count(d, 1);
        wrestler_set_state_now(d, state::DiveDodge);  // 0x71 dive dodge
        return 1;
    }
    if (!(d->state == state::Blocking && (s16)d->count_timer < 3) && !timed_press_check(d, 0, 0, 2))  // 0x4F blocking
        return 0;
    if (d->role_flags & role_flags::RingsideAlly)
        return 0;
    host_sfx_slot(d->slot, 300);  // the counter sound
    stats_count(d, 1);
    d->opponent = w->slot;
    w->pair_other = d->slot;
    w->opponent = d->slot;
    wrestler_set_state_now(d, state::Blocking);  // 0x4F blocking
    d->state_step = 3;
    return 1;
}

// N64 0x8014B37C: up on the ropes.
// - With attrs +0x34 0x1000 (7455): on to a springboard aerial (move 268).
// - Else anim_pick(ctx, 0, 0) while sliding into place, then 7456 and step 5, where only
//   move_event(ctx, 0x4B) runs.
// - The aerial (steps 3-4): the frame bits cleared, the landing test, the push-apart, the flight
//   (aerial_step, aimed), the run-collide check; at the end the settle (0x33) after a hit, else the
//   move's spirit, the self-damage of a lying landing and the settle pose.
// No Mercy: state_72_rope_taunt (0x8013B0B4).
// - dive_flags is not cleared in step 0; the attrs word is +0x34 (No Mercy +0x38); pair_scripted_place
//   takes a third argument (0).
// - Step 1 without the bit sets no wall_push_dirs / bounds_override (no dist_to_ring_point) and step 5 has
//   no wrestler_move_step_b / keep_in_bounds_self, only the move_event.
// - The frame bits are cleared every frame of step 3 (until a hit), before the landing test, so on the
//   landing frame too (No Mercy after the test, unless dive_flags 0x08); a hit is counted
//   (stats_count(w, 0)) without a dive_flags 0x08 test.
// - The end tests state_step 3 (no hit: the landing) instead of dive_flags 0x08, and a hit settles with
//   0x33 (No Mercy 48).
// - aerial_push_apart and special_move_land are inlined (the self-damage is generic move 35 through
//   apply_damage, No Mercy 25 with hit_move_copy / apply_damage).
// - The run-collide check is wrestlers_knock_off_apron(w, 1, 0x400).
void state_7B_rope_taunt(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x1000) ? 7455 : anim_pick(ctx, 0, 0), 2);
        pair_scripted_place(w, nullptr, 0);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (!pair_slide_step(w, nullptr))
            return;
        if (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x1000) {
            w->state_step++;
            return;
        }
        wrestler_set_anim(w, 7456, 2);
        w->state_step = 5;
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        wrestler_start_move(w, ctx->slot, 268);
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        w->state_step++;
        return;
    case 3:
        // 0x80174EF4: the frame bits (No Mercy's g_frame_bits); 0x801543BC: the per-slot bits
        // (No Mercy's A_SLOT_BITS)
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot));
        // ? the original leaves a2 (the kind) as the caller had it; move 268 sets the kind (5)
        if (special_move_kind(w, ctx->rec_a, 0)) {
            stats_count(w, 0);
            w->state_step++;
        }
        [[fallthrough]];
    case 4: {
        // the push-apart past the hold frame (No Mercy's aerial_push_apart(w, 0), inlined)
        s32 past_hold = 0;
        f32 scale;
        if ((s32)w->anim_player[9] < w->anim_frame) {
            scale = (f32)((f64)((f32)w->anim_frames_left /
                                (f32)((s32)w->anim_player[4] - (s32)w->anim_player[9])) * 8.0 + 6.0);
            past_hold = 1;
        }
        if (past_hold) {
            wrestler_slide(w, scale);
            if (pose_lying(w))
                w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
        }
        aerial_step(w, ctx->rec_a, 1);
        wrestlers_knock_off_apron(w, 1, 0x400);  // the run-collide check (No Mercy's wrestlers_knock_off_apron(w, 0x400))
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->state_step == 3) {
            // no hit: the move's spirit (record +0x18), and a landing lying down hurts w itself
            // (No Mercy's special_move_land, inlined)
            wrestler_add_spirit(w, mem_s8(w->move + 0x18));
            if (pose_lying_set_flags(w)) {
                wrestler_set_generic_move(w, 35);
                apply_damage(w, w, w);
            }
            wrestler_settle_pose(w);
        } else {
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x33 settle
        }
        return;
    }
    case 5:
        move_event(ctx, 0x4B);
        return;
    default:
        return;
    }
}

// N64 0x8014B670: 0x7C / 0x7D: an aerial at a lying opponent in the same place, off the ropes (0x7C, move
// 269; in the ring or on the 0x40 place) or off the corner (0x7D, move 270; in the ring).
// - Step 0: a lying target (place_action_flags 0x200) gets a third of the move's +0x08 frame as escape; with
//   place_action_flags 0x40 the animation's end place (anim_player[6]) becomes 7.
// - Step 1 slides into place.
// - Step 2 clears the frame bits and tests the landing (step 3 on a hit).
// - Steps 2-3: the push-apart and the flight (aerial_step, aimed); at the end the settle (0x33) after a hit,
//   else the move's spirit, the self-damage of a lying landing and the settle pose.
// No Mercy: state_73_ropes_aerial (0x8013B34C).
// - dive_flags is not cleared in step 0.
// - The lying test is place_action_flags 0x200 (No Mercy action_flags 0x08) and the escape is the +0x08 frame / 3 (No
//   Mercy >> 1); the place_action_flags 0x40 end place 7 is new.
// - pair_scripted_place takes a third argument (0).
// - The frame bits are cleared every frame of step 2 (until a hit), before the landing test, so on the
//   landing frame too (No Mercy after the test, unless dive_flags 0x08); a hit is counted without
//   a dive_flags 0x08 test.
// - The end tests state_step 2 (no hit) instead of dive_flags 0x08, and a hit settles with 0x33 (No
//   Mercy 48).
// - apron_aerial_tail, aerial_push_apart and special_move_land are inlined (the self-damage is generic
//   move 35 through apply_damage).
void state_7C_ropes_aerial(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0: {
        wrestler_start_move(w, ctx->slot, w->state == state::RopesAerial ? 269 : 270);  // 0x7C
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        Wrestler *o = ctx->rec_a;
        if (o->place_action_flags & place_action_flags::Down)  // lying
            o->escape = (s16)(o->escape + (u8)(w->anim_player[8] / 3));
        pair_scripted_place(w, nullptr, 0);
        if (w->place_action_flags & place_action_flags::RaisedPlace)
            w->anim_player[6] = 7;  // the animation's end place
        w->state_step++;
        return;
    }
    case 1:
        if (pair_slide_step(w, nullptr))
            w->state_step++;
        return;
    case 2:
        // 0x80174EF4: the frame bits (No Mercy's g_frame_bits); 0x801543BC: the per-slot bits
        // (No Mercy's A_SLOT_BITS)
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot));
        // ? the original leaves a2 (the kind) as the caller had it; moves 269 / 270 set the kind
        if (special_move_kind(w, ctx->rec_a, 0)) {
            stats_count(w, 0);
            w->state_step++;
        }
        [[fallthrough]];
    case 3: {
        // the push-apart past the hold frame (No Mercy's aerial_push_apart(w, 0), inlined)
        s32 past_hold = 0;
        f32 scale;
        if ((s32)w->anim_player[9] < w->anim_frame) {
            scale = (f32)((f64)((f32)w->anim_frames_left /
                                (f32)((s32)w->anim_player[4] - (s32)w->anim_player[9])) * 8.0 + 6.0);
            past_hold = 1;
        }
        if (past_hold) {
            wrestler_slide(w, scale);
            if (pose_lying(w))
                w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
        }
        aerial_step(w, ctx->rec_a, 1);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->state_step == 2) {
            // no hit: the move's spirit (record +0x18), and a landing lying down hurts w itself
            // (No Mercy's special_move_land, inlined)
            wrestler_add_spirit(w, mem_s8(w->move + 0x18));
            if (pose_lying_set_flags(w)) {
                wrestler_set_generic_move(w, 35);
                apply_damage(w, w, w);
            }
            wrestler_settle_pose(w);
        } else {
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x33 settle
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x8014B928: states 0x7E / 0x7F / 0xAE, a dive from the apron or a raised place onto the floor.
// - Step 0: 0xAE generic move 87 (8257); 0x7E 271, 0x7F 272 (the move's animation).
// - Step 1 clears the frame bits and tests the landing (step 2 on a hit, counted).
// - Steps 1-2: the push-apart and the flight (aerial_step, aimed); at the end the settle (0x33) after a hit,
//   else the move's spirit, the self-damage of a lying landing and the settle pose.
// No Mercy: state_75_apron_dive (0x8013B538).
// - dive_flags is not cleared in step 0.
// - The generic state is 0xAE with move 87 / animation 8257 (No Mercy 0xC0, 75 / 13069).
// - The frame bits are cleared every frame of step 1 (until a hit), before the landing test, so on the
//   landing frame too (No Mercy after the test, unless dive_flags 0x08); a hit is counted without
//   a dive_flags 0x08 test.
// - The end tests state_step 1 (no hit) instead of dive_flags 0x08, and a hit settles with 0x33 (No
//   Mercy SettleAfterAnimation 48).
// - aerial_push_apart and special_move_land are inlined (the self-damage is generic move 35 through
//   apply_damage).
void state_7E_apron_dive(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        if (w->state == state::ApronDiveGenericMove87) {  // 0xAE
            wrestler_set_generic_move(w, 87);
            wrestler_set_anim(w, 8257, 3);
        } else {
            // ? a state other than 0x7E / 0x7F would pass whatever a2 held; only 0x7E / 0x7F / 0xAE
            // reach this handler
            wrestler_start_move(w, ctx->slot, w->state == state::ApronDiveMove271 ? 271 : 272);  // 0x7E / 0x7F
            wrestler_set_anim(w, move_anim_id(w, 0), 3);
        }
        w->state_step++;
        return;
    case 1:
        // 0x80174EF4: the frame bits (No Mercy's g_frame_bits); 0x801543BC: the per-slot bits
        // (No Mercy's A_SLOT_BITS)
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot));
        // ? the original leaves a2 (the kind) as the caller had it; moves 271 / 272 / 87 set the kind
        if (special_move_kind(w, ctx->rec_a, 0)) {
            stats_count(w, 0);
            w->state_step++;
        }
        [[fallthrough]];
    case 2: {
        // the push-apart past the hold frame (No Mercy's aerial_push_apart(w, 0), inlined)
        s32 past_hold = 0;
        f32 scale;
        if ((s32)w->anim_player[9] < w->anim_frame) {
            scale = (f32)((f64)((f32)w->anim_frames_left /
                                (f32)((s32)w->anim_player[4] - (s32)w->anim_player[9])) * 8.0 + 6.0);
            past_hold = 1;
        }
        if (past_hold) {
            wrestler_slide(w, scale);
            if (pose_lying(w))
                w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
        }
        aerial_step(w, ctx->rec_a, 1);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->state_step == 1) {
            // no hit: the move's spirit (record +0x18), and a landing lying down hurts w itself
            // (No Mercy's special_move_land, inlined)
            wrestler_add_spirit(w, mem_s8(w->move + 0x18));
            if (pose_lying_set_flags(w)) {
                wrestler_set_generic_move(w, 35);
                apply_damage(w, w, w);
            }
            wrestler_settle_pose(w);
        } else {
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x33 settle
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x8014BB98: state 0x80, an aerial in the style of state_7B's.
// - Step 0: starts w's move (move_num) from ctx->slot, plays move_anim_id(w, 0) and slides into place
//   (pair_scripted_place).
// - Step 1: waits for the slide.
// - Step 2: clears w's slot bit in the frame bits and, on a hit (special_move_kind), counts it and goes
//   to step 3.
// - Steps 2-3: the push-apart past the hold frame (wrestler_slide), the flight (aerial_step, aimed). At
//   the end of the animation a landing without a hit (still step 2) gives the move's spirit, hurts w
//   if it lands lying (generic move 35) and settles the pose; after a hit the settle state 0x33.
void state_80_apron_to_ring_move(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        wrestler_start_move(w, ctx->slot, w->move_num);
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        pair_scripted_place(w, nullptr, 0);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (pair_slide_step(w, nullptr))
            w->state_step++;
        return;
    case 2:
        // 0x80174EF4: the frame bits (No Mercy's g_frame_bits); 0x801543BC: the per-slot bits
        // (No Mercy's A_SLOT_BITS)
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4u * (u32)ctx->slot));
        // the original leaves a2 (the kind) as the caller had it; the moves apron_grapple_start gives
        // (273 / 274 / 275 / 281) all set the kind
        if (special_move_kind(w, ctx->rec_a, 0)) {
            stats_count(w, 0);
            w->state_step++;
        }
        [[fallthrough]];
    case 3: {
        // the push-apart past the hold frame (No Mercy's aerial_push_apart(w, 0), inlined)
        s32 slide = 0;
        f32 scale;
        if ((s32)w->anim_player[9] < w->anim_frame) {
            scale = (f32)((f64)((f32)w->anim_frames_left /
                                (f32)((s32)w->anim_player[4] - (s32)w->anim_player[9])) * 8.0 + 6.0);
            slide = 1;
        }
        if (slide) {
            wrestler_slide(w, scale);
            if (pose_lying(w))
                w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
        }
        aerial_step(w, ctx->rec_a, 1);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->state_step == 2) {
            // no hit: the move's spirit (record +0x18), and a landing lying down hurts w itself
            wrestler_add_spirit(w, mem_s8(w->move + 0x18));
            if (pose_lying_set_flags(w)) {
                wrestler_set_generic_move(w, 35);
                apply_damage(w, w, w);
            }
            wrestler_settle_pose(w);
        } else {
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x33 settle
        }
        return;
    }
    default:
        return;
    }
}
}  // namespace vpw2
