// wt_grapple.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_grapple.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800A30F8: carrying: w walks by the d-pad (diagonals x 0.707106781), the carried wrestler is moved
// by the same step, A / B turn both.
// Revenge: carry_walk (0x800D6E78). The push-apart is wrestler_push_apart(w, 0, carried's slot byte, 2) here, not
// wrestler_slide_with(w, slot, 4.0); wrestler_translate is a real call here (inlined in Revenge). Otherwise
// the same steps.
// - d-pad held (0xF00): step = walk_speed(w, 0, 3) on the held directions; not a pure axis: both x
//   0.707106781 (f64); w moved by the step
// - w pushed off the others except the carried, kept in bounds (1.0, 0, 2)
// - the carried moved by what w actually moved, then kept in bounds (1.0, 2), w getting the same push
// - A (0x8000) turns +34, B (0x4000) turns -34, both wrestlers
void carry_walk(Wrestler *w, Wrestler *carried, u16 buttons) {
    Vec3 start = w->pos;
    s32 start_facing = w->facing;  // copied with pos (sp+0x24); never read
    (void)start_facing;
    Vec3 delta;  // the asm writes only x and z; wrestler_translate reads only x and z
    delta.y = 0.0f;
    if (buttons & btn::DPad) {  // any d-pad direction
        delta.x = 0.0f;
        delta.z = 0.0f;
        f32 speed = walk_speed(w, nullptr, 3);
        if (buttons & btn::DUp)  // up
            delta.z = speed;
        if (buttons & btn::DRight)  // right
            delta.x = speed;
        if (buttons & btn::DDown)  // down
            delta.z = -speed;
        if (buttons & btn::DLeft)  // left
            delta.x = -speed;
        if (!(dpad_dir8(buttons) & 1)) {  // diagonal
            delta.x = (f32)((f64)delta.x * 0.707106781);  // f64 0x3FE6A09E6665983E at 0x800E7F70
            delta.z = (f32)((f64)delta.z * 0.707106781);  // the same f64 again at 0x800E7F78
        }
        wrestler_translate(w, &delta);
    }
    wrestler_push_apart(w, 0, carried->slot, 2);  // result unused
    keep_in_bounds_self(w, 1.0f, 0, 2);
    delta.x = w->pos.x - start.x;
    delta.z = w->pos.z - start.z;
    wrestler_translate(carried, &delta);
    keep_in_bounds_pair(carried, w, 1.0f, 2);
    s32 turn = 0;
    if (buttons & btn::A)  // A
        turn += 34;
    if (buttons & btn::B)  // B
        turn -= 34;
    w->facing = angle_add(w->facing, turn);
    carried->facing = angle_add(carried->facing, turn);
}

// N64 0x800A9968: Handler of state 0x0A (Irish whip, attacker): a wrapper that runs the body,
// state_0A_irish_whip_attacker_body (0x800D3560).
// Revenge: state_0B_irish_whip_attacker (0x8009F828). No difference found.
void state_0A_irish_whip_attacker() {
    state_0A_irish_whip_attacker_body();
}

// N64 0x800A9990: Handler of state 0x0B (Irish whip, runner): a wrapper that runs the body,
// state_0B_irish_whip_runner_body (0x800D4514).
// Revenge: state_0C_irish_whip_runner (0x8009F844). No difference found.
void state_0B_irish_whip_runner() {
    state_0B_irish_whip_runner_body();
}

// N64 0x800A9A08: Handler of state 0x0E: a wrapper that runs
// state_0C_ropes_lockup_push_from_ring_attacker_body (0x800D5AF0), the same body state 0x0C runs.
// Revenge: state_0F_ropes_lockup_push_from_apron_attacker (0x8009F898). No difference found.
void state_0E_ropes_lockup_push_from_apron_attacker() {
    state_0C_ropes_lockup_push_from_ring_attacker_body();
}

// N64 0x800A9A30: Handler of state 0x0F: a wrapper that runs
// state_0D_ropes_lockup_push_from_ring_defender_body (0x800D60BC), the same body state 0x0D runs.
// Revenge: state_10_ropes_lockup_push_from_apron_defender (0x8009F8B4). No difference found.
void state_0F_ropes_lockup_push_from_apron_defender() {
    state_0D_ropes_lockup_push_from_ring_defender_body();
}

// N64 0x800AD724: Handler of state 0x3D (grapple attempt): a wrapper that runs the body,
// state_3D_grapple_attempt_body (0x800C56DC).
// Revenge: state_44_grapple_attempt (0x800A339C). No difference found.
void state_3D_grapple_attempt() {
    state_3D_grapple_attempt_body();
}

// N64 0x800ADC88: Handler of state 0x46 (move that walks the receiver elsewhere first, attacker): a wrapper
// that runs the body, state_46_move_follow_up_walk_attacker_body (0x800C83F4).
// Revenge: state_4D_move_follow_up_walk_attacker (0x800A37E0). No difference found.
void state_46_move_follow_up_walk_attacker() {
    state_46_move_follow_up_walk_attacker_body();
}

// N64 0x800ADCB0: Handler of state 0x47 (move walk, defender): a wrapper that runs the body,
// state_47_move_follow_up_defender_body (0x800C8BC4).
// Revenge: state_4E_move_follow_up_defender (0x800A37FC). No difference found.
void state_47_move_follow_up_defender() {
    state_47_move_follow_up_defender_body();
}

// N64 0x800AF258: Handler of state 0x65 (held from behind, defender): a wrapper that runs the body,
// state_65_rear_hold_defender_body (0x800DBA6C).
// Revenge: state_73_rear_hold_defender (0x800A5278). No difference found.
void state_65_rear_hold_defender() {
    state_65_rear_hold_defender_body();
}

// N64 0x800AF280: Handler of state 0x66 (carry, attacker): a wrapper that runs the body,
// state_66_carry_attacker_body (0x800DC4E0).
// Revenge: state_74_carry_attacker (0x800A5294). No difference found.
void state_66_carry_attacker() {
    state_66_carry_attacker_body();
}

// N64 0x800C2A00: what a grab that reached `def` becomes. Returns 1 when the pair is set, 0 when not.
// Revenge: grapple_attempt_resolve (0x800CCE50). What differs:
// - No defender test on a hold (Revenge's flags_hi InHold / RearHold): only "lying" (flags_lo 0x10000).
// - The turnbuckle / apron-partner / dive-state catch is not gated by a noncombatant attacker test and
//   its states are set by two wrestler_set_state calls and linked here (pair_slot, opponent, pair_other,
//   flags_hi 4, flags_lo 0x02000000 / 0x06000000); the attacker must be in the ring (flags_lo 4); the
//   dive states are 0x5D-0x61 without flags_hi 4; there is no CatchInPlace context.
// - The runner catch (grapple_flags 4) links the pair the same way (0x48 / 0x49).
// - The evade is state 0x53 at step 1 (count_timer < 3: attacker step 5, defender step 3), and a dazed
//   defender (0x29) with state_flags 4 who wins chance_roll(def, -, 15) with count_timer < 3 dodges
//   into 0x53 step 3 instead of Revenge's timed R press (the dodge is skipped when either one is on
//   the apron, flags_lo 8; a defender in 0x53 step 1 always ends a grab from the front, parried only when both
//   are in the ring or both on the floor).
// - The mutual grab (grapple_flags 0x40000) is a defender in 0x3D step 2 with A held under 3 frames
//   (0x800F06C0[slot]), or a dazed defender (0x29) with state_flags 1 who wins chance_roll 15 with
//   count_timer < 3, instead of the timed A press; it goes through grapple_lock.
// - The test of strength (grapple_flags 0x10000) has no attrs strength test and is reached for noncombatants
//   too; double_team_check likewise; there is no clash-in-0x3F test.
// - Floor attacker (flags_lo 0x10) on an apron defender (flags_lo 8) not already held (0x3F).
// The steps, in order:
// - From behind (relative_facing bit 8): grapple_flags 8. A taunting defender (0x16) loses 10 spirit.
// - No grab on a lying defender (flags_lo 0x10000); the defender drops its weapon.
// - A defender on the turnbuckle (0x09 steps 4, 5, 7), the apron partner in 0x73 step 3, or a diver in
//   0x5D-0x61 (not flags_hi 4): pulled down, 0x6D / 0x6E, if the attacker is in the ring.
// - grapple_flags 4 (runner catch): 0x48 / 0x49 unless from behind.
// - Not from behind: the evade / dodge, then the mutual grab.
// - A defender not held (0x3F) with flags_hi 4: none. A defender carrying (0x66): none.
// - Floor to apron; test of strength; double team; a defender already held: none; else grapple_lock.
s32 grapple_attempt_resolve(Wrestler *att, Wrestler *def) {
    if (relative_facing(att, def) & 8)  // def seen from behind
        att->grapple_flags |= grapple_flags::Rear;
    if (def->state == state::Taunt)     // 0x16 taunting
        wrestler_add_spirit(def, -10);
    if (def->flags_lo & flags_lo::Down)  // lying down
        return 0;
    weapon_drop(def);
    bool caught = false;
    if (def->state == state::TurnbucklePerch) {  // 0x09 on the turnbuckle
        s16 step = def->state_step;
        if (step == 4 || step == 5 || step == 7)
            caught = true;
    }
    if (!caught && def->state == state::ApronPartnerWaiting && def->state_step == 3)  // 0x73 apron partner
        caught = true;
    // 0x5D-0x61 turnbuckle dives
    if (!caught && !(def->flags_hi & flags_hi::Busy) && def->state >= 93 && def->state < 98)
        caught = true;
    if (caught) {
        if (!(att->flags_lo & flags_lo::InRing))  // attacker not in the ring
            return 0;
        wrestler_set_state(att, state::CatchFlyerAttacker);  // 0x6D: pulling down
        wrestler_set_state(def, state::CatchFlyerDefender);    // 0x6E: pulled down
        // Link the pair: Busy both, PairLeader and Updated on the attacker, Updated on the defender.
        att->flags_hi |= flags_hi::Busy;
        att->flags_lo |= (flags_lo::Updated | flags_lo::PairLeader);
        def->flags_hi |= flags_hi::Busy;
        def->flags_lo |= flags_lo::Updated;
        att->pair_slot = def->slot;
        att->opponent = def->slot;
        def->opponent = att->slot;
        def->pair_other = att->slot;
        return 1;
    }
    if (att->grapple_flags & grapple_flags::Grab) {  // runner catch
        if (att->grapple_flags & grapple_flags::Rear)  // from behind
            return 0;
        wrestler_set_state(att, state::CatchWhippedRunnerAttacker);  // 0x48
        wrestler_set_state(def, state::CatchWhippedRunnerDefender);  // 0x49
        att->flags_hi |= flags_hi::Busy;
        att->flags_lo |= (flags_lo::Updated | flags_lo::PairLeader);
        def->flags_hi |= flags_hi::Busy;
        def->flags_lo |= flags_lo::Updated;
        att->pair_slot = def->slot;
        att->opponent = def->slot;
        def->opponent = att->slot;
        def->pair_other = att->slot;
        return 1;
    }
    if (!(att->grapple_flags & grapple_flags::Rear)) {  // not from behind
        if (def->state == state::GrappleEvade && def->state_step == 1) {  // 0x53 dodging, first step: parried
            // both in the ring or both on the floor
            if ((att->flags_lo & def->flags_lo & flags_lo::InRing) || (att->flags_lo & def->flags_lo & flags_lo::OnFloor)) {
                if (def->count_timer < 3) {
                    att->state_step = 5;
                    def->state_step = 3;
                }
            }
            return 0;
        }
        // Neither on the apron: a dazed defender may dodge.
        if (!((att->flags_lo | def->flags_lo) & flags_lo::OnApron)) {
            if (def->state == state::Dazed && (def->state_flags & 4) && chance_roll(def, nullptr, 15) &&
                def->count_timer < 3) {
                att->state_step = 5;
                wrestler_set_state_now(def, state::GrappleEvade);  // 0x53
                def->state_step = 3;
                return 0;
            }
        }
    }
    if (!(att->grapple_flags & grapple_flags::Rear)) {  // not from behind
        // both in the ring or both on the floor: the mutual grab
        if ((att->flags_lo & def->flags_lo & flags_lo::InRing) || (att->flags_lo & def->flags_lo & flags_lo::OnFloor)) {
            bool mutual = false;
            if (def->state == state::GrappleAttempt && def->state_step == 2 &&  // 0x3D reaching
                // 0x800F06C0: s16 per slot, the frames A has been held in the attempt.
                mem_s16(A_HELD_FRAMES_A + 2u * (u32)(s32)def->slot) < 3)
                mutual = true;
            else if (def->state == state::Dazed && (def->state_flags & 1) && chance_roll(def, nullptr, 15) &&
                     def->count_timer < 3)
                mutual = true;
            if (mutual) {
                att->grapple_flags |= grapple_flags::Clash;  // mutual lock-up
                grapple_lock(att, def);
                return 1;
            }
        }
    }
    if (def->state != state::LockupDefender) {  // 0x3F not already held
        if (def->flags_hi & flags_hi::Busy)
            return 0;
    }
    if (def->state == state::CarryAttacker)  // 0x66 carrying
        return 0;
    // Attacker on the floor, defender on the apron, not already held.
    if ((att->flags_lo & flags_lo::OnFloor) && (def->flags_lo & flags_lo::OnApron) && def->state != state::LockupDefender) {
        grapple_lock(att, def);
        return 1;
    }
    // Test of strength: the defender reaching too (0x3D step 4), neither a runner catch nor from behind,
    // both in the ring, inside the defender's active window (anim_player[ap::HitStart] - 2 .. anim_player[ap::HitEnd]),
    // both
    // with health 151 or more.
    if (def->state == state::GrappleAttempt && def->state_step == 4 && !(att->grapple_flags & (grapple_flags::Grab | grapple_flags::Rear)) &&
        !(def->grapple_flags & grapple_flags::Grab) && (att->flags_lo & def->flags_lo & flags_lo::InRing) &&
        !(def->anim_frame < (s32)def->anim_player[ap::HitStart] - 2) && !((s32)def->anim_player[ap::HitEnd] < def->anim_frame) &&
        att->health >= 151 && def->health >= 151) {
        att->grapple_flags |= grapple_flags::LockupStruggle;  // test of strength
        grapple_lock(att, def);
        return 1;
    }
    if (double_team_check(att, def))
        return 1;
    if (def->state == state::LockupDefender)  // 0x3F already held
        return 0;
    grapple_lock(att, def);
    return 1;
}

// N64 0x800C421C: the defender's lock-up pose and place, by the attacker's grapple_flags.
// Sets:
// - the facing to turn to (s32 per slot at 0x800F1A00): the attacker's lock-up facing (s32 per slot at
//   0x800F19F0) turned half round, or as it is from behind;
// - the frames to turn over (s16 per slot at 0x800F1A18);
// - the animation (mode 2) and the turn per frame.
// Revenge: grapple_defender_anim (0x800CDC04). What differs:
// - The animations are 2937 (0x80), 2941 (8 rear), 2945 (0x10), 2949 (0x20), 2953 (0x40, the attacker
//   on the apron: slid to 82.5 in front of it), 2958 (0x10000 test of strength, 10 frames), 2935
//   (0x40000 mutual lock-up).
// - No apron_line_pos call for the defender on the apron (0x20).
// - The position goes onto point_120 with grapple_flags 0x100C8 (0x80, 0x40, 8, 0x10000).
void grapple_defender_anim(Wrestler *w, Wrestler *att) {
    s16 slot = w->slot;
    s16 att_slot = att->slot;
    u32 frames_at = A_LOCKUP_DEF_TURN_FRAMES + 2u * (u32)(s32)slot;          // s16 per slot: the defender's turn frames
    u32 facing_at = A_LOCKUP_DEF_FACING + 4u * (u32)(s32)slot;          // s32 per slot: the defender's facing to reach
    u32 att_facing_at = A_LOCKUP_ATT_FACING + 4u * (u32)(s32)att_slot;  // s32 per slot: the attacker's lock-up facing
    // ? The original's animation local (sp+90) is not set when no flag below is; 0 here.
    s16 anim = 0;
    mem_w16(frames_at, 6);
    if (att->grapple_flags & grapple_flags::Lockup) {  // the plain lock-up
        anim = 2937;
        mem_w32(facing_at, (u32)angle_add(mem_s32(att_facing_at), 2048));
    }
    if (att->grapple_flags & grapple_flags::Rear) {  // from behind: facing the same way as the attacker
        anim = 2941;
        mem_w32(facing_at, mem_u32(att_facing_at));
    }
    if (att->grapple_flags & grapple_flags::CornerSlumped) {  // the corner
        anim = 2945;
        mem_w32(facing_at, (u32)angle_add(mem_s32(att_facing_at), 2048));
    }
    if (att->grapple_flags & grapple_flags::DefenderOnApron) {  // the defender on the apron
        anim = 2949;
        mem_w32(facing_at, (u32)angle_add(mem_s32(att_facing_at), 2048));
    }
    if (att->grapple_flags & grapple_flags::AttackerOnApron) {  // the attacker on the apron: slide to 82.5 in front of it
        anim = 2953;
        mem_w32(facing_at, (u32)angle_add(mem_s32(att_facing_at), 2048));
        Vec3 offset = {0.0f, 0.0f, 82.5f};  // y (sp+76) left unset by the original; point_at_offset reads x and z
        // x and z written by point_at_offset; y unset in the original, unread (vec_xz_step)
        Vec3 target = {0.0f, 0.0f, 0.0f};
        point_at_offset(&att->pos, &offset, angle_add(mem_s32(facing_at), 2048), &target);
        wrestler_slide_to(w, &target, mem_s16(frames_at));
    }
    if (att->grapple_flags & grapple_flags::LockupStruggle) {  // test of strength
        anim = 2958;
        mem_w32(facing_at, (u32)angle_add(mem_s32(att_facing_at), 2048));
        mem_w16(frames_at, 10);
    }
    if (att->grapple_flags & (grapple_flags::Rear | grapple_flags::AttackerOnApron | grapple_flags::Lockup | grapple_flags::LockupStruggle)) {
        // The position onto point_120 (x and z).
        Vec3 delta;
        vec_sub(&w->pos, &w->point_120, &delta);
        wrestler_translate(w, &delta);
    }
    if (att->grapple_flags & grapple_flags::Clash)  // mutual lock-up
        anim = 2935;
    wrestler_set_anim(w, anim, 2);
    s32 turn = angle_diff(mem_s32(facing_at), w->facing);
    w->turn_step = WT_DIV(turn, (s32)mem_s16(frames_at));
}

// N64 0x800C4964: a double-team attacker's place by the receiver `o`, by the kind (grapple_flags 0x100 / 0x200 /
// 0x400) and side (0x800): the offset and the facing go into `place` (an N64 address: the 16-byte
// per-slot record at 0x800F06E0, Vec3 offset then the s32 facing), then a 10-frame slide there from the
// receiver's point_120 along its facing, the position snapped onto point_120 and the turn per frame.
// Revenge: double_team_place (0x800CE124). The kind bits are 0x100 / 0x200 / 0x400 (Revenge 0x800 /
// 0x1000 / 0x2000), the side bit 0x800 (Revenge 0x4000), from behind 8; count_timer is cleared after
// turn_step is stored. Otherwise no difference found.
// By kind:
// - 0x100 both in front: z 80, x -50 (0x800, facing +1707) / 50 (+2389).
// - 0x200 both behind: z -80, x 50 (0x800, facing -341) / -50 (+341).
// - 0x400 one behind: x 0, z -80 (grapple_flags 8, facing +0) / 80 (+2048).
void double_team_place(Wrestler *w, Wrestler *o, u32 place) {
    // ? The original's facing offset local (sp+44) is not set when no kind bit is; 0 here.
    s32 facing_offset = 0;
    if (w->grapple_flags & grapple_flags::DoubleTeamFront) {  // both in front
        mem_wf32(place + 8, 80.0f);
        if (w->grapple_flags & grapple_flags::DoubleTeamSide1) {
            mem_wf32(place, -50.0f);
            facing_offset = 1707;
        } else {
            mem_wf32(place, 50.0f);
            facing_offset = 2389;
        }
    }
    if (w->grapple_flags & grapple_flags::DoubleTeamBothRear) {  // both behind
        mem_wf32(place + 8, -80.0f);
        if (w->grapple_flags & grapple_flags::DoubleTeamSide1) {
            mem_wf32(place, 50.0f);
            facing_offset = -341;
        } else {
            mem_wf32(place, -50.0f);
            facing_offset = 341;
        }
    }
    if (w->grapple_flags & grapple_flags::DoubleTeamOneRear) {  // one in front, one behind
        mem_wf32(place, 0.0f);
        if (w->grapple_flags & grapple_flags::Rear) {  // from behind
            mem_wf32(place + 8, -80.0f);
            facing_offset = 0;
        } else {
            mem_wf32(place + 8, 80.0f);
            facing_offset = 2048;
        }
    }
    mem_w32(place + 12, (u32)angle_add(o->facing, facing_offset));
    // The record's offset, read by point_at_offset (x and z; its y +4 is not written here).
    Vec3 offset = {mem_f32(place), mem_f32(place + 4), mem_f32(place + 8)};
    // sp+28: x and z written by point_at_offset; y unread by wrestler_slide_to (vec_xz_step)
    Vec3 target = {0.0f, 0.0f, 0.0f};
    point_at_offset(&o->point_120, &offset, o->facing, &target);
    wrestler_slide_to(w, &target, 10);
    vec_sub(&w->pos, &w->point_120, &target);  // reused: the snap onto point_120
    wrestler_translate(w, &target);
    w->turn_step = angle_diff(mem_s32(place + 12), w->facing) / 10;
    w->count_timer = 0;
}

// N64 0x800C56DC: the grapple attempt (body of state_3D_grapple_attempt), by step.
// Revenge: state_44_grapple_attempt_body (0x800CEC10). What differs:
// - Steps 0-1: the cleared history is 0x800F06C0 (the A-hold count) and A_DPAD_WORD; grapple_flags is 1
//   (SPECIAL_READY) from flags_lo 0x1000; on the apron (flags_lo 8) straight to step 3 (no strong grab).
// - Step 2: no taunt slide: flags_hi 0x80 is only cleared when the animation has ended; without it the
//   wrestler walks (walk_step, A_OPP_DISTANCE) and turns (341, flags_lo 0x10000000 on arrival); then the held
//   d-pad, and A held counts up to 8 (then grapple_flags 2, strong); the step moves on without flags_lo bits.
// - Step 3: no weapon release; grapple_attempt_start_anim; falls through into step 4.
// - Step 4: turn 22 unless grapple_flags 0x2004 or past anim_player[ap::HitEnd]; grapple_attempt_target /
//   grapple_attempt_resolve; off the apron keep_in_bounds_self (not during 2956) then
//   wrestler_push_apart(w, 0, -1, 1) instead of the slide; at anim_frames_left 1 apply the frame and go to
//   0x27 now.
// - Step 5 plays 2965 (parried); step 6 at the animation's end applies generic move 1
//   (wrestler_set_generic_move, apply_damage), the anim frame and wrestler_settle_pose. No steps 7 / 8.
void state_3D_grapple_attempt_body() {
    switch ((u16)g_cur_wrestler->state_step) {
    case 0: {
        u32 slot_offset = 2u * (u32)(s32)g_cur_slot;
        mem_w16(A_HELD_FRAMES_A + slot_offset, 0);  // s16 per slot: frames A held
        mem_w16(A_DPAD_WORD + 2u * (u32)(s32)g_cur_slot, 0);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    }
    case 1:
        g_cur_wrestler->grapple_flags = 0;
        if (g_cur_wrestler->flags_lo & flags_lo::Special)
            g_cur_wrestler->grapple_flags |= grapple_flags::FinisherMode;
        if (g_cur_wrestler->flags_lo & flags_lo::OnApron) {  // on the apron: no strong grab
            g_cur_wrestler->state_step = 3;
            return;
        }
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 2: {
        // FromTaunt is cleared once the animation has run out.
        if ((g_cur_wrestler->flags_hi & flags_hi::FromTaunt) && g_cur_wrestler->anim_frames_left <= 0)
            g_cur_wrestler->flags_hi &= ~(u32)flags_hi::FromTaunt;
        if (!(g_cur_wrestler->flags_hi & flags_hi::FromTaunt)) {
            walk_step(g_cur_wrestler, g_cur_opponent, g_cur_buttons, 0, mem_f32(A_OPP_DISTANCE));
            // 0x800F072C: s32, the angle toward the opponent (Revenge's A_FACING_TO_OPPONENT).
            wrestler_turn_toward(g_cur_wrestler, mem_s32(A_FACING_TO_OPPONENT), 341, 0x10000000ull);
        }
        u32 input_at = A_DPAD_WORD + 2u * (u32)(s32)g_cur_slot;
        mem_w16(input_at, (u16)(mem_u16(input_at) | (g_cur_buttons & btn::DPad)));  // held d-pad
        if (g_cur_buttons & btn::A) {  // A held
            u32 held_at = A_HELD_FRAMES_A + 2u * (u32)(s32)g_cur_slot;
            mem_w16(held_at, (u16)(mem_s16(held_at) + 1));
            if (mem_s16(A_HELD_FRAMES_A + 2u * (u32)(s32)g_cur_slot) < 8)
                return;
            g_cur_wrestler->grapple_flags |= grapple_flags::Strong;
        }
        g_cur_wrestler->state_step++;
        return;
    }
    case 3:
        grapple_attempt_start_anim(g_cur_wrestler, g_cur_opponent, mem_u16(A_DPAD_WORD + 2u * (u32)(s32)g_cur_slot),
                           mem_s32(A_FACING_TO_OPPONENT));
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 4: {
        // anim_player[ap::HitEnd] (+0x361, lbu): the last frame of the active window.
        // not from the apron, not a runner catch
        if (!(g_cur_wrestler->grapple_flags & (grapple_flags::Grab | grapple_flags::FromApron)) &&
            !((s32)g_cur_wrestler->anim_player[ap::HitEnd] < g_cur_wrestler->anim_frame))
            wrestler_turn_toward(g_cur_wrestler, mem_s32(A_FACING_TO_OPPONENT), 22, 0);
        s8 target_slot = grapple_attempt_target(g_cur_wrestler);
        if (target_slot != -1) {
            // The original does not check the slot.
            if ((u32)(s32)target_slot >= 4) WT_UNDECOMPILED("grapple target slot out of range");
            if (grapple_attempt_resolve(g_cur_wrestler, &g_wrestlers[target_slot]))
                return;
        }
        if (!(g_cur_wrestler->flags_lo & flags_lo::OnApron)) {  // not on the apron
            if (g_cur_wrestler->anim_id != 2956)  // the reach from the floor into the ring
                keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
            wrestler_push_apart(g_cur_wrestler, 0, -1, 1);
        }
        if (g_cur_wrestler->anim_frames_left == 1) {
            anim_end_apply(g_cur_wrestler);
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        }
        return;
    }
    case 5:  // parried
        wrestler_set_anim(g_cur_wrestler, 2965, 3);
        g_cur_wrestler->state_step++;
        return;
    case 6:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(g_cur_wrestler, 1);
        apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        return;
    default:
        return;
    }
}

// N64 0x800C5C7C: what the attacker plays when a grapple attempt starts. `input` is the slot's
// A_DPAD_WORD word (d-pad bits), `angle` the angle toward the opponent (the s32 at 0x800F072C).
// Revenge: grapple_attempt_start_anim (0x800CF1B8). What differs:
// - The apron (flags_lo 8) sets grapple_flags 0x2000 and plays 3365 (mode 2), no apron_line_pos, no strong.
// - The runner catch tests flags_lo 0x4000 and run_flags 0x120, both in the ring or both on the floor
//   (flags_lo 0x14); grapple_flags 4; move 78, +1 with a d-pad direction held, +2 strong (grapple_flags 2);
//   move_anim_id(w, 0) in mode 3, then move_stat_count(w, -, 0).
// - The reach in from the floor is inline: attacker on the floor (0x10), opponent in the ring (4),
//   |angle_diff(angle, facing)| < 1024 and the pelvis within -320 < x, z < 320 (f64): 2956.
// - Else 2933 strong / 2932 weak (no SPECIAL variants).
void grapple_attempt_start_anim(Wrestler *w, Wrestler *o, u16 input, s32 angle) {
    if (w->flags_lo & flags_lo::OnApron) {  // on the apron
        w->grapple_flags |= grapple_flags::FromApron;
        wrestler_set_anim(w, 3365, 2);
        return;
    }
    // At a running opponent (flags_lo 0x4000), whipped or having reversed a whip at the ropes (run_flags 0x120),
    // both in the ring (4) or both on the floor (0x10): catch the runner.
    if ((o->flags_lo & flags_lo::Running) && (o->run_flags & (run_flags::Whipped | run_flags::RopeReversal)) &&
        (w->flags_lo & o->flags_lo & (flags_lo::InRing | flags_lo::OnFloor))) {
        w->grapple_flags |= grapple_flags::Grab;  // catch the runner
        s16 move = 78;
        if (input & btn::DPad)
            move++;
        if (w->grapple_flags & grapple_flags::Strong)
            move += 2;
        wrestler_start_move(w, w->slot, move);
        s16 anim = move_anim_id(w, 0);
        wrestler_set_anim(w, anim, 3);
        move_stat_count(w, nullptr, 0);
        return;
    }
    // On the floor (0x10) at an opponent in the ring (4), facing within 90 degrees of it, near the ring.
    if ((w->flags_lo & flags_lo::OnFloor) && (o->flags_lo & flags_lo::InRing)) {
        s32 gap = abs_i(angle_diff(angle, w->facing));
        if (gap < 1024) {
            f64 x = (f64)w->point_120.x;
            if (-320.0 < x && x < 320.0) {
                f64 z = (f64)w->point_120.z;
                if (-320.0 < z && z < 320.0) {
                    wrestler_set_anim(w, 2956, 3);
                    return;
                }
            }
        }
    }
    s16 anim;
    if (w->grapple_flags & grapple_flags::Strong)
        anim = 2933;
    else
        anim = 2932;
    wrestler_set_anim(w, anim, 3);
}

// N64 0x800C78B0: the defender's single reversal try in the lock-up: the first A / B / L / R press sets
// flags_lo 0x200000 (tried) and, if chance_roll(d, -, 1) wins, 0x100000 (can reverse).
// Revenge: grapple_defender_input (0x800D0700). What differs:
// - Only the SPECIAL test (flags_lo 0x1000: not when only the attacker has it); no noncombatant test.
// - Debug: with g_debug_flags bit 0 and Z held on the pad of the defender's slot (g_pads[slot].held, the
//   slot used as the pad index), the reversal is granted before the press test.
// - chance_roll gets no opponent (a1 0).
void grapple_defender_input(Wrestler *d, Wrestler *att, u16 pressed) {
    if (!(d->flags_lo & flags_lo::Special) && (att->flags_lo & flags_lo::Special))  // only the attacker SPECIAL
        return;
    if ((mem_u16(A_DEBUG_FLAGS) & debug_flags::Shortcuts) && (mem_u16(A_PADS + 12u * (u32)(s32)d->slot + 4) & btn::Z))
        d->flags_lo |= flags_lo::LockupReversal;  // can reverse
    if (d->flags_lo & flags_lo::ReversalTried)  // already tried
        return;
    if (!(pressed & (btn::A | btn::B | btn::L | btn::R)))
        return;
    if (chance_roll(d, nullptr, 1))
        d->flags_lo |= flags_lo::LockupReversal;  // can reverse
    d->flags_lo |= flags_lo::ReversalTried;
}

// N64 0x800D5AF0: the across-the-ropes push attacker (states 0x0C / 0x0E): the grab, a walk along the ropes
// pushing the opponent, then the hit at their end (the FAQ: the head rammed into the turnbuckle) or the stop.
// Revenge: state_0D_ropes_lockup_push_from_ring_attacker_body (0x800BE4E0). What differs:
// - The anims are 3423 (state 0x0C) / 3439, + 8 with state_flags 0x01.
// - Step 0 also calls move_stat_count(w, NULL, 58) after pair_scripted_place.
// - Step 2 has no reversal test: state_flags 0x02 always plays anim + 2 (mode 3) and goes to step 3;
//   0x04 plays anim + 4 and sets the step to 4.
// - Step 3 only counts the use (move_use_count; the category was set at step 0, Revenge sets 83 here) and goes
//   to 0x27 now.
// - Both end steps clear flags_lo 0x4000000 (64-bit flag pair) and then pair_slot.
// Steps:
// - Step 0: dir = the opponent's ring_zone (state 0x0C) or w's own; rope_push_steer sets state_flags 0x01;
//   the grab animation (mode 2), pair_scripted_place with no other, move_stat_count 58; next step.
// - Step 1: pair_slide_step with the opponent; at the animation's end: a quarter turn (+1024 with
//   state_flags 0x01, else -1024), anim + 2 (mode 1), step_vec along the side of the d-pad word; next.
// - Step 2: both moved by step_vec; rope_push_end 1 sets state_flags 0x02, any other nonzero 0x04;
//   rope_push_blocked sets 0x04; 0x02: anim + 2 (mode 3) and step 3; else 0x04: anim + 4 (mode 3), step 4.
// - Step 3 at the animation's end: end the move, apply the frame, 0x27 now; step 4: apply the frame and
//   the neutral state by pose; both then clear flags_lo 0x4000000 and pair_slot.
void state_0C_ropes_lockup_push_from_ring_attacker_body() {
    switch ((u16)g_cur_wrestler->state_step) {  // read with lhu
    case 0: {
        if (g_cur_wrestler->state == state::RopesLockupPushFromRingAttacker)  // 0x0C
            g_cur_wrestler->dir = g_cur_opponent->ring_zone;
        else
            g_cur_wrestler->dir = g_cur_wrestler->ring_zone;
        // A_DPAD_WORD (0x800F06D0): u16 per slot, the d-pad word (Revenge's A_DPAD_WORD); slot read with lb.
        u32 dpad_word_at = A_DPAD_WORD + 2u * (u32)(s32)g_cur_slot;
        if (rope_push_steer(g_cur_wrestler, g_cur_opponent, dpad_word_at) != 0)
            g_cur_wrestler->state_flags |= 1;
        s16 anim;
        if (g_cur_wrestler->state == state::RopesLockupPushFromRingAttacker)  // 0x0C
            anim = 3423;
        else
            anim = 3439;
        if (g_cur_wrestler->state_flags & 1)
            anim = (s16)(anim + 8);
        wrestler_set_anim(g_cur_wrestler, anim, 2);
        pair_scripted_place(g_cur_wrestler, nullptr);
        move_stat_count(g_cur_wrestler, nullptr, 58);  // 58: category by state, 9 for 0x0C / 0x0E
        g_cur_wrestler->state_step++;
        break;
    }
    case 1: {
        pair_slide_step(g_cur_wrestler, g_cur_opponent);
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        s32 turn;
        if (g_cur_wrestler->state_flags & 1)
            turn = 1024;
        else
            turn = -1024;
        g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, turn);
        wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_wrestler->anim_id + 2), 1);
        u32 dpad_word_at = A_DPAD_WORD + 2u * (u32)(s32)g_cur_slot;  // the d-pad word
        s16 side = (s16)dpad_to_side(mem_u16(dpad_word_at));
        f32 speed = walk_speed(g_cur_wrestler, nullptr, 5);
        // 0x800E7030: s32 angle per side (Revenge's A_SIDE_ANGLES); not in wt_globals.h.
        vec_from_angle(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)side), speed, &g_cur_wrestler->step_vec);
        g_cur_wrestler->state_step++;
        break;
    }
    case 2: {
        wrestler_translate(g_cur_wrestler, &g_cur_wrestler->step_vec);
        wrestler_translate(g_cur_opponent, &g_cur_wrestler->step_vec);
        u32 dpad_word_at = A_DPAD_WORD + 2u * (u32)(s32)g_cur_slot;  // the d-pad word
        s16 push_end = (s16)rope_push_end(g_cur_wrestler, g_cur_opponent, mem_u16(dpad_word_at));
        if (push_end != 0) {
            if (push_end == 1)
                g_cur_wrestler->state_flags |= 2;
            else
                g_cur_wrestler->state_flags |= 4;
        }
        if (rope_push_blocked(g_cur_wrestler, g_cur_opponent) != 0)
            g_cur_wrestler->state_flags |= 4;
        if (g_cur_wrestler->state_flags & 2) {
            wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_wrestler->anim_id + 2), 3);
            g_cur_wrestler->state_step++;
            return;
        }
        if (g_cur_wrestler->state_flags & 4) {
            wrestler_set_anim(g_cur_wrestler, (s16)(g_cur_wrestler->anim_id + 4), 3);
            g_cur_wrestler->state_step = 4;
            return;
        }
        break;
    }
    case 3:
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        move_use_count(g_cur_wrestler);
        anim_end_apply(g_cur_wrestler);
        wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
        // The original ANDs the 64-bit flags pair with ~0x4000000 (flags_hi is stored back unchanged).
        g_cur_wrestler->flags_lo &= ~(u32)flags_lo::PairLeader;
        g_cur_wrestler->pair_slot = -1;
        break;
    case 4:
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);
        // The original ANDs the 64-bit flags pair with ~0x4000000 (flags_hi is stored back unchanged).
        g_cur_wrestler->flags_lo &= ~(u32)flags_lo::PairLeader;
        g_cur_wrestler->pair_slot = -1;
        break;
    default:
        break;
    }
}

// N64 0x800D6418: limits the d-pad word at `dpad_at` (an N64 address: u16 per slot in A_DPAD_WORD) to
// the two ways along side w->dir; with none of those held: away from anyone else on that side, else toward
// the nearer end of the ropes. Returns 1 when the word does not hold the side's way for the state (the first table in
// state 0x0C, the second otherwise), else 0.
// Revenge: rope_push_steer (0x800BEB14). No difference found (tables at 0x800E7AB0 / 0x800E7AB8; the mask
// is a u16 local here).
// - Mask the word with the side's two ways (tables 0x800E7AB0 / 0x800E7AB8 by w->dir).
// - None held: rope_push_targets; none or both: by w's x / z on the side, else the way without anyone.
// - Return: state 0x0C tests the 0x800E7AB0 way, any other state the 0x800E7AB8 way.
s32 rope_push_steer(Wrestler *w, Wrestler *o, u32 dpad_at) {
    // 0x800E7AB0 / 0x800E7AB8: u16 per side, the d-pad bit of the first / second way along it.
    u16 mask = (u16)(mem_u16(0x800E7AB0 + 2u * (u32)(s32)w->dir) | mem_u16(0x800E7AB8 + 2u * (u32)(s32)w->dir));
    mem_w16(dpad_at, (u16)(mem_u16(dpad_at) & mask));
    if (!(mem_u16(dpad_at) & btn::DPad)) {
        u16 targets = rope_push_targets(w, o);
        if (targets == 0 || targets == mask) {
            switch (w->dir) {
            case ring_side::Far:
                mem_w16(dpad_at, w->pos.x < 0.0f ? btn::DLeft : btn::DRight);
                break;
            case ring_side::Right:
                mem_w16(dpad_at, 0.0f < w->pos.z ? btn::DUp : btn::DDown);
                break;
            case ring_side::Near:
                mem_w16(dpad_at, 0.0f < w->pos.x ? btn::DRight : btn::DLeft);
                break;
            case ring_side::Left:
                mem_w16(dpad_at, w->pos.z < 0.0f ? btn::DDown : btn::DUp);
                break;
            default:
                break;
            }
        } else if (mem_u16(0x800E7AB0 + 2u * (u32)(s32)w->dir) & targets) {
            mem_w16(dpad_at, mem_u16(0x800E7AB8 + 2u * (u32)(s32)w->dir));
        } else {
            mem_w16(dpad_at, mem_u16(0x800E7AB0 + 2u * (u32)(s32)w->dir));
        }
    }
    if (w->state == state::RopesLockupPushFromRingAttacker) {  // 0x0C
        if (mem_u16(0x800E7AB0 + 2u * (u32)(s32)w->dir) & mem_u16(dpad_at))
            return 0;
        return 1;
    }
    if (mem_u16(0x800E7AB8 + 2u * (u32)(s32)w->dir) & mem_u16(dpad_at))
        return 0;
    return 1;
}

// N64 0x800D6760: the d-pad bits along the ropes of side w->dir toward each other wrestler (not w, not
// `o`, in play, flags_lo 0x4 or 0x8) past 190 out on that side.
// Revenge: rope_push_targets (0x800BED3C). No difference found but the flag mask (0xC here).
u16 rope_push_targets(Wrestler *w, Wrestler *o) {
    u16 bits = 0;
    for (s16 i = 0; i < 4; i++) {
        s16 past = 0;
        if (i == w->slot || i == o->slot)  // slots read with lb
            continue;
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // no wrestler in this slot
            continue;
        // The original tests the 64-bit flags pair against 0xC (flags_hi mask 0): in the ring or on the apron.
        if (!(other->flags_lo & (flags_lo::InRing | flags_lo::OnApron)))
            continue;
        switch (w->dir) {
        case ring_side::Far:
            if (190.0 < (f64)other->point_120.z)
                past++;
            break;
        case ring_side::Right:
            if (190.0 < (f64)other->point_120.x)
                past++;
            break;
        case ring_side::Near:
            if ((f64)other->point_120.z < -190.0)
                past++;
            break;
        case ring_side::Left:
            if ((f64)other->point_120.x < -190.0)
                past++;
            break;
        default:
            break;
        }
        if (past == 0)
            continue;
        switch (w->dir) {
        case ring_side::Far:
            bits |= other->point_120.x < w->point_120.x ? btn::DLeft : btn::DRight;
            break;
        case ring_side::Right:
            bits |= w->point_120.z < other->point_120.z ? btn::DUp : btn::DDown;
            break;
        case ring_side::Near:
            bits |= w->point_120.x < other->point_120.x ? btn::DRight : btn::DLeft;
            break;
        case ring_side::Left:
            bits |= other->point_120.z < w->point_120.z ? btn::DDown : btn::DUp;
            break;
        default:
            break;
        }
    }
    return bits;
}

// N64 0x800D6BD8: pushing along the ropes past 125 from the middle: 0 not pushing out, 1 past the end,
// 2 with someone (rope_push_targets) there.
// Revenge: rope_push_end (0x800BF018). No difference found.
s32 rope_push_end(Wrestler *w, Wrestler *o, u16 dpad) {
    s16 past_end = 0;
    switch (w->dir) {
    case ring_side::Far:
    case ring_side::Near:
        if ((dpad & btn::DLeft) && (f64)w->point_120.x < -125.0)
            past_end = 1;
        else if ((dpad & btn::DRight) && 125.0 < (f64)w->point_120.x)
            past_end = 1;
        break;
    case ring_side::Right:
    case ring_side::Left:
        if ((dpad & btn::DDown) && (f64)w->point_120.z < -125.0)
            past_end = 1;
        else if ((dpad & btn::DUp) && 125.0 < (f64)w->point_120.z)
            past_end = 1;
        break;
    default:
        break;
    }
    if (past_end == 0)
        return 0;
    u16 targets = rope_push_targets(w, o);
    if (targets & dpad)
        return 2;
    return 1;
}

// N64 0x800DC0B4: one frame of walking while holding `held` (kept `dist` in front).
// Revenge: hold_for_partner_walk (0x800C8D84). What differs:
// - The apron test is grapple_flags 0x2000, and on the apron the function ends early: the step moves both
//   records (only when a side way is held), then wrestler_push_apart and keep_in_bounds_pair, no follow of the
//   held one by the holder's x / z change.
// - The slide is wrestler_push_apart(w, 0, held->slot, 2) (Revenge's wrestler_slide_with(w, slot, 4.0)).
// - Off the apron the order is the same as Revenge's: step, wrestler_push_apart, the held one follows by the
//   holder's x / z change, keep_in_bounds_pair, turn by A / B, holder put `dist` behind the held one.
// In order:
// - On the apron (grapple_flags 0x2000): with one of the side's two ways (0x800E7AC0 by ring_zone & 1) held,
//   both moved at walk speed along x (even) or z (odd); wrestler_push_apart; keep_in_bounds_pair; done.
// - Else the d-pad moves the holder at walk speed in the eight directions (diagonals x sqrt(0.5));
//   wrestler_push_apart; the held one follows by the same x / z; keep_in_bounds_pair.
// - A / B turn the pair by +-34 (the context globals' facings) and g_cur_wrestler is put `dist` behind
//   g_cur_opponent by point_at_offset.
void hold_for_partner_walk(Wrestler *w, Wrestler *held, u16 buttons, f32 dist) {
    // The original leaves the step's y (+4) unset on the stack; wrestler_translate reads only x and z.
    Vec3 step = {0.0f, 0.0f, 0.0f};
    if (w->grapple_flags & grapple_flags::FromApron) {  // on the apron
        s16 odd = (s16)(w->ring_zone & 1);
        // 0x800E7AC0: u16[2] per side parity, the side's two d-pad ways.
        u32 ways_at = 0x800E7AC0 + 4u * (u32)(s32)odd;
        if ((mem_u16(ways_at + 2) | mem_u16(ways_at)) & buttons) {
            f32 speed = walk_speed(w, nullptr, 4);
            if (odd != 0) {
                step.x = 0.0f;
                if (buttons & btn::DUp)
                    step.z = speed;
                else
                    step.z = -speed;
            } else {
                step.z = 0.0f;
                if (buttons & btn::DRight)
                    step.x = speed;
                else
                    step.x = -speed;
            }
            wrestler_translate(w, &step);
            wrestler_translate(held, &step);
        }
        wrestler_push_apart(w, 0, held->slot, 2);
        keep_in_bounds_pair(w, held, 2.0f, 2);
        return;
    }
    // The original copies 16 bytes from +0x3C (pos and facing) to the stack; only x and z are read.
    Vec3 start = w->pos;
    if (buttons & btn::DPad) {
        step.x = 0.0f;
        step.z = 0.0f;
        f32 speed = walk_speed(w, nullptr, 4);
        if (buttons & btn::DUp)
            step.z = speed;
        if (buttons & btn::DRight)
            step.x = speed;
        if (buttons & btn::DDown)
            step.z = -speed;
        if (buttons & btn::DLeft)
            step.x = -speed;
        if (!(dpad_dir8(buttons) & 1)) {  // a diagonal
            step.x = (f32)((f64)step.x * 0.707106781);  // 0x800E9070
            step.z = (f32)((f64)step.z * 0.707106781);  // 0x800E9078
        }
        wrestler_translate(w, &step);
    }
    wrestler_push_apart(w, 0, held->slot, 2);
    step.x = w->pos.x - start.x;
    step.z = w->pos.z - start.z;
    wrestler_translate(held, &step);
    keep_in_bounds_pair(w, held, 2.0f, 2);
    s32 turn = 0;
    if (buttons & btn::A)
        turn = 34;
    if (buttons & btn::B)
        turn = -34;
    g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, turn);
    g_cur_opponent->facing = g_cur_wrestler->facing;
    Vec3 offset = {0.0f, 0.0f, dist};  // y left unset by the original (not read)
    s32 angle = angle_add(g_cur_opponent->facing, 2048);
    point_at_offset(&g_cur_opponent->pos, &offset, angle, &g_cur_wrestler->pos);
}

// N64 0x800A4760: keep_in_bounds for w with `other`, which gets the same push: no second wrestler, no animation
// player, no points, mask 0, the given joints, apply 1. Returns keep_in_bounds's result.
// Revenge: keep_in_bounds_pair (0x800D2BAC). No difference found (the scale comes in a2 and goes to keep_in_bounds
// in a3; the joints word is the fourth argument).
u32 keep_in_bounds_pair(Wrestler *w, Wrestler *other, f32 scale, u32 joints) {
    return keep_in_bounds(w, other, nullptr, scale, nullptr, 0, 0, 0, joints, 1);
}

// N64 0x800A483C: keep_in_bounds for w with its pair, which gets the same push, stopping on w's animation player
// (+0x358): all arguments passed through, no points, apply 1. Returns keep_in_bounds's result.
// Revenge: pair_follow (0x800D2BEC). No difference found (the mask is read back from its argument slot as a
// halfword, lhu).
u32 pair_follow(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u16 mask, u32 joints) {
    return keep_in_bounds(w, other, other2, scale, w->anim_player, 0, 0, mask, joints, 1);
}

// N64 0x800A48B4: keep_in_bounds with a point: (w, other, other2, scale, no animation player, no three points,
// the N64 point `point_at` (x and z pushed too), mask 0, joints, apply 1). Returns keep_in_bounds's result.
// Revenge: keep_in_bounds_with_point (0x800D2C2C). No difference found. The fifth argument is keep_in_bounds's
// point_at (stack slot 24), not a mask: the mask passed is 0.
u32 keep_in_bounds_with_point(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u32 point_at, u32 joints) {
    return keep_in_bounds(w, other, other2, scale, nullptr, 0, point_at, 0, joints, 1);
}

// N64 0x800A649C: selects generic move `move` for w: move_slot = w's own slot byte, move_num = move, and unpacks
// the move's 24-byte record from the generic move file (A_GENERIC_MOVES + 8) into move_params (+0x378).
// Revenge: wrestler_set_generic_move (0x800A7D1C). The table is file 221, loaded at 0x800F8608, records from its
// first byte (Revenge 0x8007BD78); move_slot is stored before move_num. Otherwise no difference found.
void wrestler_set_generic_move(Wrestler *w, s16 move) {
    w->move_slot = w->slot;  // lb +0x00, sb +0x370
    w->move_num = move;
    // 24-byte generic move records at 0x800F8608, indexed by the s16 move.
    move_record_unpack(w->move_params, A_GENERIC_MOVES + 8u + (u32)((s32)move * 24));
}

// N64 0x800A99B8: Handler of state 0x0C: a wrapper that runs
// state_0C_ropes_lockup_push_from_ring_attacker_body (0x800D5AF0), the same body state 0x0E runs.
// Revenge: state_0D_ropes_lockup_push_from_ring_attacker (0x8009F860). No difference found.
void state_0C_ropes_lockup_push_from_ring_attacker() {
    state_0C_ropes_lockup_push_from_ring_attacker_body();
}

// N64 0x800A99E0: Handler of state 0x0D: a wrapper that runs
// state_0D_ropes_lockup_push_from_ring_defender_body (0x800D60BC), the same body state 0x0F runs.
// Revenge: state_0E_ropes_lockup_push_from_ring_defender (0x8009F87C). No difference found.
void state_0D_ropes_lockup_push_from_ring_defender() {
    state_0D_ropes_lockup_push_from_ring_defender_body();
}

// N64 0x800AAFC0: Handler of state 0x19: a run with animation 2927, the runner going over the wrestler
// ducking in state 0x18 (its only setter); run_flags 0xE0 while it plays, then back to running (state 3) at step 2.
// - Step 0: animation 2927 (mode 1), run_flags |= 0xE0, the slot's rebound count (0x800F06D8) and count_timer
//   zeroed; on to step 1.
// - Step 1 (and step 0's frame): count_timer + 1, a run step with the held buttons; at the animation's end
//   run_flags 0x80 cleared, state 3 (running) at once with state_step 2, flags_lo 0x80000 cleared.
// Revenge: state_1A_runner_hop_over (0x800A13DC).
void state_19_runner_hop_over() {
    switch (g_cur_wrestler->state_step) {
    case 0:
        wrestler_set_anim(g_cur_wrestler, 2927, 1);
        g_cur_wrestler->run_flags |= (run_flags::Whipped | run_flags::AfterHop | run_flags::Hopping);
        // s16 per slot at 0x800F06D8: the rope rebound count (Revenge's A_REBOUND_COUNT)
        mem_w16(A_REBOUND_COUNT + 2u * (u32)(s32)g_cur_slot, 0);
        g_cur_wrestler->count_timer = 0;
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        g_cur_wrestler->count_timer++;
        run_step(g_cur_wrestler, g_cur_buttons, 1);
        if (g_cur_wrestler->anim_frames_left <= 0) {
            g_cur_wrestler->run_flags &= ~run_flags::Hopping;
            wrestler_set_state_now(g_cur_wrestler, state::Running);  // 3
            g_cur_wrestler->state_step = 2;
            // A 64-bit and of flags_hi:flags_lo with 0xFFFFFFFF:FFF7FFFF; both words are stored back.
            g_cur_wrestler->flags_lo &= ~(u32)flags_lo::MoveReversal;  // here the run's stop request
        }
        break;
    default:
        break;
    }
}

// N64 0x800C4BC4: one frame of the double-team slide (states 0x68 / 0x69).
// Revenge: double_team_slide (0x800CE2C8). No difference found (here keep_in_bounds_with_point is the point
// variant).
// - For 10 frames (count_timer): w slides by step_vec and turns by turn_step, kept in bounds with the
//   victim's point. Returns 0.
// - After that: the facing and position are set from the 16-byte placement record `rec` (offset x, y, z
//   and facing; per slot at 0x800F06E0) around `victim_rec` (the victim's record there), turned by o's
//   facing. Returns 1 (placed).
s32 double_team_slide(Wrestler *w, Wrestler *o, Wrestler *other2, u32 rec, u32 victim_rec) {
    if (w->count_timer >= 10) {
        w->facing = mem_s32(rec + 0xC);
        // The two points live in RDRAM (0x800F06E0 table): copied to host temporaries for point_at_offset,
        // which reads only their x and z and writes x and z of w->pos.
        Vec3 origin = {mem_f32(victim_rec), mem_f32(victim_rec + 4), mem_f32(victim_rec + 8)};
        Vec3 offset = {mem_f32(rec), mem_f32(rec + 4), mem_f32(rec + 8)};
        point_at_offset(&origin, &offset, o->facing, &w->pos);
        return 1;
    }
    wrestler_translate(w, &w->step_vec);
    w->facing = angle_add(w->facing, w->turn_step);
    keep_in_bounds_with_point(w, o, other2, 4.0f, victim_rec, 0xFFFFE);
    w->count_timer++;
    return 0;
}

// N64 0x800C83F4: a move that walks the receiver somewhere (the body of state 0x46's handler).
// - The move's animation while the receiver is held at the per-slot record's offset, then the walk (toward
//   a corner with move flags 0x2000, else along the side w faces) carrying the receiver, then part 2.
// - The held one's place relative to w is the 16-byte per-slot record at 0x800F06E0 (Vec3 offset, s32
//   angle).
// Revenge: state_4D_move_follow_up_walk_attacker_body (0x800D1014). What differs:
// - flags_hi |= 4 each frame (Revenge flags_hi::Busy); four steps (0-3), no step that recomputes the record.
// - Step 1 has no state_flags 0x40 test; keep_in_bounds_pair (4.0, 0xFFFFE), and point_at_offset writes the
//   receiver's x / z straight (no delta translate); the reversal is the receiver's flags_lo 0x80000 at
//   anim_player[14], anim mode 6, state 0x43; the follow-up is wrestler_start_move(move_slot, followup_190 + 190)
//   with 1 frame left, and the animation is not changed there.
// - The walk does not turn w: both are moved by the same step (walk_speed, kind 2 with move 0x20000, else 0) along
//   aim_at_corner's angle (move 0x2000) or the side's angle (0x800E7030 by dir).
// - Arrival: with 0x2000 nearest_corner(w, 0, 1) == dir (unless move 0x80000); else a wall of 0x800E7070[dir]
//   in keep_in_bounds_pair's result (scale 8.0 with move 0x80000, no wall test then); the end calls
//   move_use_count.
// - The last step ends in state 0x27 after anim_end_apply, flags_lo 0x4000000 cleared, pair_slot -1.
// Steps:
// - Step 0: the move's anim 0 (mode 2); the record: x 0, z the distance to o, angle move_walk_target; turn_step
//   = the angle's difference from facing / anim_frames_left; on to step 1 at once.
// - Step 1: kept in bounds, turned, o put at the record's offset and turned to face w; a reversal to state 0x43,
//   else with 1 frame left the follow-up move, step 2.
// - Step 2: the walk (restarting anim 0 at its end) until state_flags 0x01; then state_flags 0x02, anim 2 (mode
//   3), move_use_count, step 3.
// - Step 3: the pair followed (4.0, 0, 0xFFFFE); at the anim's end state 0x27.
void state_46_move_follow_up_walk_attacker_body() {
    // 16 bytes per slot at 0x800F06E0: the held one's offset from w (x, y, z) and the walk's angle (+12)
    u32 rec = A_SLOT_PLACES + 16u * (u32)(s32)g_cur_slot;
    // A 64-bit or of flags_hi:flags_lo with 4:0.
    g_cur_wrestler->flags_hi |= flags_hi::Busy;
    switch (g_cur_wrestler->state_step) {
    case 0: {
        Wrestler *w = g_cur_wrestler;
        Wrestler *o = g_cur_opponent;
        wrestler_set_anim(w, move_anim_id(w, 0), 2);
        mem_wf32(rec, 0.0f);
        mem_wf32(rec + 8, vec_xz_dist_angle(&w->pos, &o->pos, nullptr));
        mem_w32(rec + 12, (u32)move_walk_target(w, o));
        s32 turn = angle_diff(mem_s32(rec + 12), w->facing);
        // ? div traps on the N64 when anim_frames_left is 0 (break 7); not checked here.
        w->turn_step = WT_DIV(turn, (s32)w->anim_frames_left);
        w->state_step++;
    }
        [[fallthrough]];
    case 1: {
        Wrestler *w = g_cur_wrestler;
        Wrestler *o = g_cur_opponent;
        keep_in_bounds_pair(w, o, 4.0f, 0xFFFFE);
        w->facing = angle_add(w->facing, w->turn_step);
        // The record is in RDRAM: copied to a host temporary; point_at_offset reads its x / z and writes o's
        // pos x / z.
        Vec3 offset = {mem_f32(rec), mem_f32(rec + 4), mem_f32(rec + 8)};
        point_at_offset(&w->pos, &offset, w->facing, &o->pos);
        o->facing = angle_add(w->facing, 2048);
        // A 64-bit test of o's flags_hi:flags_lo with 0:0x80000.
        // reversed, at the reversal frame
        if (w->anim_frame == (s16)w->anim_player[14] && (o->flags_lo & flags_lo::MoveReversal)) {
            wrestler_set_anim(w, move_anim_id(o, 1), 6);
            wrestler_set_state(w, state::MoveDefender);  // 0x43 receive move
            w->state_flags |= 8;
            w->pair_other = g_cur_opp_slot;
            return;
        }
        if (w->anim_frames_left == 1) {
            // The follow-up move: the set is move_slot (+0x370, lb), the number followup_190 (+0x393, lb) + 190.
            wrestler_start_move(w, w->move_slot, (s16)((s8)w->move_params[0x1B] + 190));
            w->state_step++;
        }
        break;
    }
    case 2: {
        Wrestler *w = g_cur_wrestler;
        Wrestler *o = g_cur_opponent;
        if (w->anim_frames_left <= 0)
            wrestler_restart_anim(w, move_anim_id(w, 0), 1);
        s16 speed_kind;  // sp+78
        if (w->move & move_flags::WalkAtRunSpeed)
            speed_kind = 2;
        else
            speed_kind = 0;
        Vec3 step;  // sp+48: walk_speed's out, then the step
        f32 speed = walk_speed(w, &step, speed_kind);  // sp+68
        if (w->move & move_flags::WalkToCorner) {  // to a corner
            s32 angle = aim_at_corner(w, w->dir);
            vec_from_angle(angle, speed, &step);
        } else {
            // s32 per side at 0x800E7030: the side's angle (Revenge's A_SIDE_ANGLES)
            vec_from_angle(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir), speed, &step);
        }
        wrestler_translate(w, &step);
        wrestler_translate(o, &step);
        if (w->move & move_flags::WalkToCorner) {
            if (!(w->move & move_flags::DefenderArrives)) {
                s16 corner = nearest_corner(w, nullptr, 1);  // sp+76
                if (corner != ring_corner::None && corner == w->dir)
                    w->state_flags |= 1;  // arrived
            }
            keep_in_bounds_pair(w, o, 4.0f, 0xFFFFE);
        } else {
            f32 scale;  // sp+64
            if (w->move & move_flags::DefenderArrives)
                scale = 8.0f;
            else
                scale = 4.0f;
            u16 blocked = (u16)keep_in_bounds_pair(w, o, scale, 0xFFFFE);  // sp+74 (sh / lhu)
            // u16 per side at 0x800E7070: the d-pad bit of the wall ahead (Revenge's A_SIDE_DPAD)
            if (blocked != 0 && !(w->move & move_flags::DefenderArrives) &&
                (mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)w->dir) & blocked))
                w->state_flags |= 1;  // arrived
        }
        if (w->state_flags & 1) {
            w->state_flags |= 2;
            wrestler_set_anim(w, move_anim_id(w, 2), 3);
            move_use_count(w);
            w->state_step++;
        }
        break;
    }
    case 3: {
        Wrestler *w = g_cur_wrestler;
        pair_follow(w, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left <= 0) {
            anim_end_apply(w);
            wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
            // A 64-bit and of flags_hi:flags_lo with 0xFFFFFFFF:FBFFFFFF; both words are stored back.
            w->flags_lo &= ~(u32)flags_lo::PairLeader;
            w->pair_slot = -1;
        }
        break;
    }
    default:
        break;
    }
}

// N64 0x800C9110: where the walk of state 0x46 heads, and its angle; sets the dir of w (and, to a corner, of o).
// Revenge: move_walk_target (0x800D1B5C). What differs:
// - The first test (corner or side) reads g_cur_wrestler's move (g_cur_wrestler2), not w's; the rest reads w.
// - The corner flag is 0x2000 (Revenge 0x1000), the turn-round flag 0x40000 (Revenge 0x20000).
// - The blocked set is a u8; the blocking states are 0x13 (slumped in the corner) and, in the ring (flags_lo 4),
//   0x0B (whip runner) with run_flags 0x08, or running (flags_lo 0x4000) with run_flags 0x20 and 0x08.
// - The corner angles are 0x800E7050, the side angles 0x800E7030.
// By move:
// - Without 0x2000: the side ahead (side_point's result), turned round with 0x40000 for w's dir only; returns the
//   side's angle, unturned.
// - With 0x2000 a corner: the one whose angle is nearest the facing, turned round with 0x40000, past corners
//   another wrestler blocks; both dirs set; returns aim_at_corner's angle, turned round with 0x40000.
s32 move_walk_target(Wrestler *w, Wrestler *o) {
    if (!(g_cur_wrestler->move & move_flags::WalkToCorner)) {
        Vec3 point;  // sp+40: side_point's out point (not read here)
        s16 side = side_point(&w->pos, w->facing, &point);  // sp+68
        if (w->move & move_flags::WalkTurnedRound)
            w->dir = (s16)((side + 2) & 3);
        else
            w->dir = side;
        // s32 per side at 0x800E7030: the side's angle
        return mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)side);
    }
    u8 blocked = 0;  // sp+71
    for (s16 i = 0; i < 4; i++) {  // i at sp+66
        if (i == w->slot || i == o->slot)
            continue;
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // no wrestler in this slot
            continue;
        if (other->state == state::SlumpedInCorner)  // 0x13
            blocked = (u8)(blocked | (1u << ((u32)(s32)other->dir & 31)));
        // A 64-bit test of flags_hi:flags_lo with 0:4.
        if (!(other->flags_lo & flags_lo::InRing))
            continue;
        if (other->state == state::IrishWhipRunner && (other->run_flags & run_flags::ToCorner))  // 0x0B, to the corner
            blocked = (u8)(blocked | (1u << ((u32)(s32)other->dir & 31)));
        // A 64-bit test of flags_hi:flags_lo with 0:0x4000.
        if (!(other->flags_lo & flags_lo::Running))
            continue;
        if ((other->run_flags & run_flags::Whipped) && (other->run_flags & run_flags::ToCorner))  // whipped, to the corner
            blocked = (u8)(blocked | (1u << ((u32)(s32)other->dir & 31)));
    }
    s32 best_diff = 2048;  // sp+56
    // ? The original leaves the corner (sp+68) unset before the loop; abs(angle_diff) <= 2048 sets it on the
    // first pass.
    s16 corner = 0;
    for (s16 i = 0; i < 4; i++) {
        // s32 per corner at 0x800E7050: the corner's angle
        s32 diff = abs_i(angle_diff(mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)i), w->facing));  // sp+60
        if (!(best_diff < diff)) {
            best_diff = diff;
            corner = i;
        }
    }
    if (w->move & move_flags::WalkTurnedRound)
        corner = (s16)((corner + 2) & 3);
    if (blocked & (1u << ((u32)(s32)corner & 31))) {
        corner = (s16)((corner + 1) & 3);
        if (blocked & (1u << ((u32)(s32)corner & 31))) {
            corner = (s16)((corner - 2) & 3);
            if (blocked & (1u << ((u32)(s32)corner & 31)))
                corner = (s16)((corner - 1) & 3);
        }
    }
    w->dir = corner;
    o->dir = corner;
    s32 angle = aim_at_corner(w, corner);  // sp+60
    if (w->move & move_flags::WalkTurnedRound)
        angle = angle_add(angle, 2048);
    return angle;
}

// N64 0x800D5A58: puts the runner `o` at its point_120 moved (1.43, -, 27.77) along its facing, and the
// whipper `w` 73.5 in front of the runner.
// Revenge: whip_place_runner (0x800BE450). No difference found.
void whip_place_runner(Wrestler *w, Wrestler *o) {
    // The original leaves each offset's y (+4) unset on the stack; point_at_offset reads only x and z.
    Vec3 runner_off = {1.43f, 0.0f, 27.77f};
    point_at_offset(&o->point_120, &runner_off, o->facing, &o->pos);
    Vec3 whipper_off = {0.0f, 0.0f, 73.5f};
    point_at_offset(&o->pos, &whipper_off, o->facing, &w->pos);
}

// N64 0x800D6DC4: 1 when w touches a wrestler other than `o` within 1024 of straight ahead; otherwise 0. Nobody is
// moved: wrestler_push_apart in mode 0 only reports the first wrestler touched.
// Revenge: rope_push_blocked (0x800BF150). Calls wrestler_push_apart itself (mask 0, mode 0), where Revenge goes
// through wrestler_probe_contact with no step; otherwise no difference found.
s32 rope_push_blocked(Wrestler *w, Wrestler *o) {
    s8 contact_slot = wrestler_push_apart(w, 0, o->slot, 0);
    if (contact_slot == -1)
        return 0;
    // The original does not check the slot.
    if ((u32)contact_slot >= 4) WT_UNDECOMPILED("rope_push_blocked: contact slot out of range");
    s32 dist_angle[4];  // dx, distance, dz (f32 bits), the angle (s32)
    vec_xz_dist_angle(&w->point_120, &g_wrestlers[contact_slot].point_120, dist_angle);
    s32 off_ahead = abs_i(angle_diff(w->facing, dist_angle[3]));
    if (off_ahead < 1024)
        return 1;
    return 0;
}

// N64 0x800A47CC: keep_in_bounds for w against one other wrestler with a mask: (w, other, no second other,
// scale, no animation player, no three points, no point, mask, joints, apply 1). Returns keep_in_bounds's result.
u32 keep_in_bounds_pair_mask(Wrestler *w, Wrestler *other, f32 scale, u16 mask, u32 joints) {
    return keep_in_bounds(w, other, nullptr, scale, nullptr, 0, 0, mask, joints, 1);
}

// N64 0x800A7300: what follows a move between att and def when it ends. Both lose flags_lo 0x1C0000 first.
// Returns 1 when a follow-up state was set, 0 when nothing follows.
// - att's pose class 5 (anim player +0x35F) with no next_slot: both take their animation's frame; att goes to
//   0x3E (step 2, grapple_flags = def's grapple_flags & 0x82 | 8, timer 90 with 0x2, else 60, animation 2940), def to
//   0x3F (step 2, timer 0, grapple_flags 0, animation 2941).
// - Else att's move flags 0x3C00: both take their animation's location, def's fall_move = att's end_value; with
//   0x400 the pin pair 0x37 / 0x38, else the hold pair 0x35 / 0x36.
// - Else a next_slot (move_params +0x17) of 123 / 124: att takes its animation's frame and goes to 0x1E step 1.
// - Else next_slot 136..144: both take their animation's frame, att's counter_bits from the slot (0, 2, 1, 3,
//   4, 8, 16, 32, 64), 0x51 / 0x52.
// - Else any other next_slot: both take their animation's frame, att sets that move and both play its
//   animations (parts 0 and 1), 0x4C / 0x4D.
// Revenge: move_chain_check (0x800A83DC).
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
        w->grapple_flags = (o->grapple_flags & (grapple_flags::Lockup | grapple_flags::Strong)) | grapple_flags::Rear;
        if ((w->grapple_flags & grapple_flags::Strong) != 0)
            w->count_timer = 90;
        else
            w->count_timer = 60;
        wrestler_set_anim(w, 2940, 1);
        wrestler_set_state(o, state::LockupDefender);  // 0x3F
        o->state_step = 2;
        o->count_timer = 0;
        o->grapple_flags = 0;
        wrestler_set_anim(o, 2941, 1);
        return 1;
    }
    if ((w->move & move_flags::ChainToGround) != 0) {
        anim_end_height(w);
        anim_end_height(o);
        // +0x37A: MoveParams.end_value (move_params +2, N64-order bytes), read with lh
        o->fall_move = (s16)(u16)(w->move_params[2] << 8 | w->move_params[3]);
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
    s16 anim = move_anim_id(w, 0);
    wrestler_set_anim(w, anim, 1);
    anim = move_anim_id(w, 1);
    wrestler_set_anim(o, anim, 1);
    wrestler_set_state_now(w, state::CarryMoveAttacker);  // 0x4C (state_4C_carry_move_attacker)
    wrestler_set_state_now(o, state::CarryMoveDefender);  // 0x4D (state_4D_carry_move_defender)
    return 1;
}

// N64 0x800A7750: the counter move for att's current move, in def's move set: att's move_num + 1..4, the variant
// being 2 bits per global move id (att's move_params move_id) in def's move-set file 3 (A_SLOT_MOVE_VARIANTS). With
// g_debug_flags bit 0 and Z held on def's controller, the d-pad picks it (up 1, right 2, down 3, left 4).
// - variant = ((A_SLOT_MOVE_VARIANTS[def->slot][move_id / 4] >> 2 * (move_id & 3)) & 3) + 1 (the byte read with lbu).
// - Debug: the held word of def's controller (g_slot_pad holds pad index + 1, so 0x80047B18 + 12 x it is
//   g_pads[pad].held); the d-pad tests run in the order up, right, down, left, each overriding the last.
// - Returns att->move_num + variant.
// Revenge: move_anim_offset (0x800A8D14).
s16 move_anim_offset(Wrestler *att, Wrestler *def) {
    // move_params +0 (+0x378): move_id, s16 read with lh (the record is in N64 byte order).
    s16 move_id = (s16)(att->move_params[0] << 8 | att->move_params[1]);
    // signed divide (rounds to 0)
    u8 variant_bits = mem_u8(A_SLOT_MOVE_VARIANTS + (u32)((s32)def->slot * 0x60 + (s32)move_id / 4));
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
// - Unless its own grapple_flags has a 0x70 bit, the pair follows the opponent (scale 4.0).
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
    if ((w->grapple_flags & (grapple_flags::CornerSlumped | grapple_flags::AcrossRopes)) == 0)
        pair_follow(w, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
    o = g_cur_opponent;
    // Each flag test is on the 64-bit pair; its flags_hi half is 0.
    if (!(o->flags_lo & flags_lo::ReversalPlayed) &&                   // reversal already played
        w->anim_frame == (s32)w->anim_player[14] &&                    // +0x366 reversal_frame (lbu)
        (o->flags_lo & flags_lo::MoveReversal)) {                      // the receiver is reversing
        w->flags_lo |= flags_lo::ReversalPlayed;
        s16 anim = move_anim_id(g_cur_opponent, 1);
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
// Revenge: state_4A_move_defender (0x800A3610). On the reversal it does not copy the opponent's grapple_flags
// nor call move_stat_count; at the end move_aftermath_check runs for every animation (no 0x16B7 / 0x16B9
// exception). An extra test at the top (anim_frame < 10, frames differ, opponent state 0x42) has an
// empty body.
// - Unless the opponent's grapple_flags has a 0x70 bit, the pair follows the opponent (scale 4.0).
// - Reversal: when the opponent's flags_lo has 0x40000, it clears the opponent's grapple lead
//   (flags_lo 0x4000000) and pair_slot, takes the lead itself (pair_slot = the opponent), takes its own
//   move animation 0 and goes to 0x42 attack_move.
// - Otherwise at the animation's end: the last frame, wrestler_settle_pose, then
//   move_aftermath_check(opponent, w, 2).
void state_43_move_defender() {
    Wrestler *w = g_cur_wrestler;
    Wrestler *o = g_cur_opponent;
    // (The original first tests w->anim_frame < 10 && w->anim_frame != o->anim_frame && o->state == 0x42,
    // through g_cur_wrestler2 / g_cur_opponent2, but every branch goes to the same next statement: an
    // empty if body, nothing to translate.)
    if ((o->grapple_flags & (grapple_flags::CornerSlumped | grapple_flags::AcrossRopes)) == 0)
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
    o = g_cur_opponent;
    // The flag test is on the 64-bit pair; its flags_hi half is 0.
    if (o->flags_lo & flags_lo::ReversalPlayed) {  // the attacker played the reversal
        w = g_cur_wrestler;
        o->flags_lo &= ~(u32)flags_lo::PairLeader;  // drop its grapple lead (flags_hi half of the mask is all ones)
        w->flags_lo |= flags_lo::PairLeader;        // take the lead (flags_hi half of the mask is 0)
        o->pair_slot = -1;
        w->pair_slot = g_cur_opp_slot;
        s16 anim = move_anim_id(w, 0);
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
// move_num + 1); at the end the frame is applied, the lead flag cleared and pair_slot dropped, then
// wrestler_set_state_now (Revenge: pair_slot, state, frame, flag).
// - Step 0: wrestler_start_move(slot, move_num - 4), its animation 0 (mode 3), next step.
// - Step 1: the pair follows the opponent (scale 2.0); once anim_frames_left <= 0: apply_damage,
//   move_use_count, and unless move_chain_check goes on: apply the frame, clear flags_lo 0x4000000,
//   pair_slot = -1, state 0x27 now.
void state_48_catch_whipped_runner_attacker() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        wrestler_start_move(w, g_cur_slot, (s16)(w->move_num - 4));
        s16 anim = move_anim_id(w, 0);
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
        s16 anim = move_anim_id(g_cur_opponent, 1);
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

// N64 0x800AE000: state 0x4A: the attacker of the move that ends a strike combo, with the mid-move reversal swap.
// - The pair follows the opponent (scale 4.0, joints 0xFFFFE) every frame.
// - While the opponent's flags_lo lacks 0x40000, at anim_frame == anim_player[14] (reversal_frame) with the
//   opponent's flags_lo 0x80000 set: own flags_lo |= 0x40000 and the opponent's move animation 1 (mode 1).
// - The hit lands at anim_frames_left == 1 (apply_damage(w, w, opponent)).
// - At the animation's end: move_use_count; unless move_chain_check goes on, the last frame is applied, state
//   0x27 now, then flags_lo 0x4000000 (the grapple lead) is cleared and pair_slot = -1.
// Revenge: state_51_chain_move_attacker (0x800A3A74). The reversal frame is anim_player[14] (Revenge [16]); the
// bits are 0x40000 / 0x80000 / 0x4000000 here; the lead bit and pair_slot are cleared after the state change
// (before it in Revenge).
void state_4A_chain_move_attacker() {
    pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
    // The flag pair is tested as one 64-bit mask; its flags_hi half is 0.
    if (!(g_cur_opponent->flags_lo & flags_lo::ReversalPlayed) &&
        g_cur_wrestler->anim_frame == (s32)g_cur_wrestler->anim_player[14] &&  // +0x366, lbu
        (g_cur_opponent->flags_lo & flags_lo::MoveReversal)) {
        g_cur_wrestler->flags_lo |= flags_lo::ReversalPlayed;  // flags_hi | 0: the reversal is played
        s16 anim = move_anim_id(g_cur_opponent, 1);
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
//   g_cur_opponent2's state == 0x4A guards nothing; both ways go on to the code below.)
// - The pair follows the opponent (scale 4.0, joints 0xFFFFE) every frame.
// - When the opponent's flags_lo has 0x40000 (reversed), the two swap: this wrestler takes its move animation 0
//   (mode 1), goes to 0x4A, the opponent to 0x4B; own flags_lo |= 0x4000000 (the lead), the opponent's cleared;
//   pair_slot = g_cur_opp_slot, the opponent's pair_slot -1 and pair_other = this slot.
// - At the animation's end: last frame applied, neutral by pose, move_aftermath_check(opponent, w, 2).
// Revenge: state_52_chain_move_defender (0x800A3BFC). The bits are 0x40000 / 0x4000000 here; the empty
// test at the start is not in Revenge.
void state_4B_chain_move_defender() {
    // The original reads g_cur_wrestler2 (0x800F1670) / g_cur_opponent2 (0x800F1674) here and branches on
    // anim_frame < 10, the two anim_frames differing and the opponent's state == 74, to the same place either way.
    pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
    // The 64-bit test of 0x40000 (flags_hi & 0): the attacker was reversed
    if (g_cur_opponent->flags_lo & flags_lo::ReversalPlayed) {
        s16 anim = move_anim_id(g_cur_wrestler, 0);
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

// N64 0x800AE524: state 0x4D: the receiver of a chained move: follows the opponent and, when the animation ends,
// applies the last frame, goes neutral by pose and checks the move's aftermath with the opponent as attacker.
// Revenge: state_54_carry_move_defender (0x800A3E54). The empty test at the start is not in Revenge;
// otherwise no difference found.
void state_4D_carry_move_defender() {
    // The original reads g_cur_wrestler2 (0x800F1670) / g_cur_opponent2 (0x800F1674) here and branches on
    // anim_frame < 10, the two anim_frames differing and the opponent's state == 76, to the same place either way.
    pair_follow(g_cur_wrestler, g_cur_opponent, nullptr, 4.0f, 0, 0xFFFFE);
    if (g_cur_wrestler->anim_frames_left > 0)
        return;
    anim_end_apply(g_cur_wrestler);
    wrestler_settle_pose(g_cur_wrestler);
    move_aftermath_check(g_cur_opponent, g_cur_wrestler, 2);  // result unused
}

// N64 0x800AF230: handler of state 0x64 (holding the opponent for the partner): only calls its body,
// state_64_rear_hold_attacker_body (0x800DB5B0).
// Revenge: state_72_rear_hold_attacker (0x800A525C). No difference found.
void state_64_rear_hold_attacker() {
    state_64_rear_hold_attacker_body();
}

// N64 0x800AF2A8: handler of state 0x67 (carried on the opponent's shoulders): only calls its body,
// state_67_carry_defender_body (0x800DCB80).
// Revenge: state_75_carry_defender (0x800A52B0). No difference found.
void state_67_carry_defender() {
    state_67_carry_defender_body();
}

// N64 0x800AF2D0: state 0x68, a double-team move's leading attacker: placed by the victim, its own move
// (slot 107-111 by the double-team kind), the slide in, then the move with both pair partners, then
// unpaired into the settle state 0x27.
// Revenge: state_76_double_team_first_attacker (0x800A52CC). What differs:
// - the move slot is 107 / 108 (grapple_flags 0x100, both in front; 108 with grapple_flags 0x2), 109 / 110 (0x200,
//   both behind; 110 with 0x2) or 111 (0x400, one of each), the last bit set winning; Revenge moves
//   138 / 139 / 140;
// - the animation part is grapple_flags 0x800 for kinds 0x300 and grapple_flags 0x8 for kind 0x400 (Revenge 0x4000 /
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
        if (w->grapple_flags & grapple_flags::DoubleTeamFront) {  // both in front
            if (w->grapple_flags & grapple_flags::Strong)
                move = 108;
            else
                move = 107;
            move_set = true;
        }
        if (w->grapple_flags & grapple_flags::DoubleTeamBothRear) {  // both behind
            if (w->grapple_flags & grapple_flags::Strong)
                move = 110;
            else
                move = 109;
            move_set = true;
        }
        if (w->grapple_flags & grapple_flags::DoubleTeamOneRear) {  // one in front, one behind
            move = 111;
            move_set = true;
        }
        // ? With none of the three bits the original passes its uninitialised stack local (sp+54).
        if (!move_set) WT_UNDECOMPILED("state_68_double_team_first_attacker: move slot from an uninitialised local (no grapple_flags 0x100/0x200/0x400)");
        wrestler_start_move(w, g_cur_slot, move);
        // the animation part (s16 local at sp+52)
        s16 part = 0;
        bool part_set = false;
        if (w->grapple_flags & (grapple_flags::DoubleTeamFront | grapple_flags::DoubleTeamBothRear)) {
            if (w->grapple_flags & grapple_flags::DoubleTeamSide1)
                part = 1;
            else
                part = 0;
            part_set = true;
        }
        if (w->grapple_flags & grapple_flags::DoubleTeamOneRear) {
            if (w->grapple_flags & grapple_flags::Rear)
                part = 1;
            else
                part = 0;
            part_set = true;
        }
        // ? With neither 0x300 nor 0x400 (grapple_flags re-read after wrestler_start_move) the original passes its
        // uninitialised stack local (sp+52).
        if (!part_set) WT_UNDECOMPILED("state_68_double_team_first_attacker: animation part from an uninitialised local (no grapple_flags 0x300/0x400)");
        s16 anim = move_anim_id(w, part);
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
// - the animation part is grapple_flags 0x800 for kinds 0x300 and grapple_flags 0x8 for kind 0x400 (Revenge 0x4000 /
//   0x40), read from rec_d's move with move_anim_id;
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
        if (w->grapple_flags & (grapple_flags::DoubleTeamFront | grapple_flags::DoubleTeamBothRear)) {
            if (w->grapple_flags & grapple_flags::DoubleTeamSide1)
                part = 1;
            else
                part = 0;
            part_set = true;
        }
        if (w->grapple_flags & grapple_flags::DoubleTeamOneRear) {
            if (w->grapple_flags & grapple_flags::Rear)
                part = 1;
            else
                part = 0;
            part_set = true;
        }
        // ? With neither 0x300 nor 0x400 the original passes its uninitialised stack local (sp+54).
        if (!part_set) WT_UNDECOMPILED("state_69_double_team_partner: animation part from an uninitialised local (no grapple_flags 0x300/0x400)");
        s16 anim = move_anim_id(g_cur_rec_d, part);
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

// N64 0x800AF95C: state 0x6A, the wrestler receiving a double-team move: plays part 2 of the leader's (rec_c's)
// move alongside rec_c and rec_d; the move's hit lands on frame 1, and at the end the aftermath check, or
// wrestler_settle_pose when it says no.
// Revenge: state_78_double_team_victim (0x800A572C). No difference found beyond offsets and addresses (the
// slot record table is at 0x800F06E0 here); move_aftermath_check's result is tested as a full word.
// - Step 0: move_anim_id(rec_c, 2), mode 0; the position snapped onto point_120 (vec_sub +
//   wrestler_translate); position and facing copied into the slot's 16-byte record at 0x800F06E0; step 1.
// - Step 1: pair_follow(rec_c, rec_d, 4.0, 0, 0xFFFFE); with 1 frame left apply_damage(rec_c, rec_c, self);
//   when the animation is over, anim_end_apply, then move_aftermath_check(rec_c, self, 2) and
//   wrestler_settle_pose when it returns 0.
void state_6A_double_team_victim() {
    s16 step = g_cur_wrestler->state_step;
    if (step == 0) {
        s16 anim = move_anim_id(g_cur_rec_c, 2);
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

// N64 0x800AFB54: state 0x6B, the wrestler on the floor grappling one on the apron or in the ring
// (grapple_lock), or catching an apron strike (slot 131, block_counter): the scripted pull's placement and
// animation, the slide to the record's facing, then the move kept in bounds from frame 44, unpaired into the
// settle state 0x27 at its end.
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

// N64 0x800AFD10: state 0x6C, the one grabbed from the floor while on the apron or in the ring (pair set up by
// grapple_lock, or by block_counter for a caught apron strike): placed and animated by floor_grapple_anim, slides
// into place, and at the end of the animation takes the generic move that goes with it, then the move's end.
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

// N64 0x800C3228: starts a grapple pair once the attacker's grab connected: sets the lock-up context bits
// in att->grapple_flags, puts the pair in its states and links them (flags_hi 4 both, flags_lo 0x06000000 on the
// attacker and 0x02000000 on the defender, att->pair_slot / att->opponent = def, def->opponent /
// def->pair_other = att).
// - Attacker on the apron (flags_lo 8) from behind (grapple_flags 8): 0x64 / 0x65 (pulled from the apron from
//   behind); the defender gets att->grapple_flags without 2 (STRONG); done.
// - Attacker on the floor (flags_lo 0x10): defender on the apron (flags_lo 8) grapple_flags 0x4000, defender in
//   the ring (flags_lo 4) grapple_flags 0x8000. Either: 0x6B / 0x6C; the defender gets att->grapple_flags; done.
// - Test of strength (grapple_flags 0x10000): 0x40 / 0x41; done (the defender's grapple_flags untouched).
// - Defender slumped in the corner (0x13 step 3): grapple_flags 0x10 (CORNER), att->dir = def->dir.
// - Attacker on the apron: grapple_flags 0x40 and STRONG cleared; defender on the apron: 0x20 and STRONG cleared.
// - None of 0x10074: grapple_flags 0x80 (HOLD, the plain lock-up).
// - 0x3E / 0x3F; the defender gets att->grapple_flags without STRONG.
// Revenge: grapple_start_pair (0x800CD3F8).
void grapple_lock(Wrestler *att, Wrestler *def) {
    // Each flags_lo test below is the original's 64-bit test with a flags_hi mask of 0.
    if ((att->flags_lo & flags_lo::OnApron) && (att->grapple_flags & grapple_flags::Rear)) {  // on the apron, from behind
        wrestler_set_state_free(att, state::RearHoldAttacker);  // 0x64
        wrestler_set_state_free(def, state::RearHoldDefender);  // 0x65
        att->flags_hi |= flags_hi::Busy;
        att->flags_lo |= (flags_lo::Updated | flags_lo::PairLeader);  // pair leader | updated this frame
        def->flags_hi |= flags_hi::Busy;
        def->flags_lo |= flags_lo::Updated;  // updated this frame
        att->pair_slot = def->slot;
        att->opponent = def->slot;
        def->opponent = att->slot;
        def->pair_other = att->slot;
        def->grapple_flags = att->grapple_flags & ~(u32)grapple_flags::Strong;  // without STRONG
        return;
    }
    if ((att->flags_lo & flags_lo::OnFloor) && (def->flags_lo & flags_lo::OnApron))  // floor attacker, apron defender
        att->grapple_flags |= grapple_flags::FloorToApron;
    // floor attacker, defender in the ring
    if ((att->flags_lo & flags_lo::OnFloor) && (def->flags_lo & flags_lo::InRing))
        att->grapple_flags |= grapple_flags::FloorToRing;
    if (att->grapple_flags & (grapple_flags::FloorToApron | grapple_flags::FloorToRing)) {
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
        def->grapple_flags = att->grapple_flags;
        return;
    }
    if (att->grapple_flags & grapple_flags::LockupStruggle) {  // test of strength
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
        att->grapple_flags |= grapple_flags::CornerSlumped;
        att->dir = def->dir;
    }
    if (att->flags_lo & flags_lo::OnApron) {  // attacker on the apron
        att->grapple_flags |= grapple_flags::AttackerOnApron;
        att->grapple_flags &= ~(u32)grapple_flags::Strong;    // not STRONG
    }
    if (def->flags_lo & flags_lo::OnApron) {  // defender on the apron
        att->grapple_flags |= grapple_flags::DefenderOnApron;
        att->grapple_flags &= ~(u32)grapple_flags::Strong;    // not STRONG
    }
    if (!(att->grapple_flags & (grapple_flags::LockupStruggle | grapple_flags::AttackerOnApron | grapple_flags::DefenderOnApron |
                          // none of test of strength, corner, across the ropes, runner grab
                          grapple_flags::CornerSlumped | grapple_flags::Grab)))
        att->grapple_flags |= grapple_flags::Lockup;  // the plain lock-up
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
    def->grapple_flags = att->grapple_flags & ~(u32)grapple_flags::Strong;  // without STRONG
}

// N64 0x800C3798: a double team: when `def` is already held in a plain lock-up by its opponent (the
// leader), `att` joins in. Returns 1 when started, else 0.
// - The leader is g_wrestlers[def->opponent]. All three in the ring (flags_lo 4), or all three on the
//   floor (0x10); def in 0x3F with grapple_flags 0x80 (HOLD); att not on the apron (flags_lo 8); def->count_timer
//   under 11.
// - The kind by who is behind (grapple_flags 8): leader and att both 0x200, one of them 0x400, neither 0x100;
//   double_team_start(leader, att, def, kind).
// Revenge: grapple_double_team_check (0x800CD6C4).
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
    if (!(def->grapple_flags & grapple_flags::Lockup))  // the plain lock-up
        return 0;
    if (att->flags_lo & flags_lo::OnApron)  // on the apron (64-bit test, flags_hi mask 0)
        return 0;
    if (!(def->count_timer < 11))
        return 0;
    if (lead->grapple_flags & grapple_flags::Rear) {  // leader from behind
        if (att->grapple_flags & grapple_flags::Rear)
            double_team_start(lead, att, def, grapple_flags::DoubleTeamBothRear);  // both behind
        else
            double_team_start(lead, att, def, grapple_flags::DoubleTeamOneRear);  // one of each
    } else {
        if (att->grapple_flags & grapple_flags::Rear)
            double_team_start(lead, att, def, grapple_flags::DoubleTeamOneRear);  // one of each
        else
            double_team_start(lead, att, def, grapple_flags::DoubleTeamFront);  // both in front
    }
    return 1;
}

// N64 0x800C399C: puts three wrestlers in a double team: `a` leads (0x68), `b` helps (0x69), `victim` takes
// it (0x6A). Each attacker's side (grapple_flags 0x800 / 0x1000) by the facings; `kind` the grapple_flags kind bit.
// - a's facing minus b's below 0: a 0x800, b 0x1000; else a 0x1000, b 0x800.
// - If a's header lacks trait 0x01 and b's has it, b leads: a becomes b, and b becomes
//   g_wrestlers[victim->opponent] (the old a, as double_team_check calls it).
// - States 0x68 / 0x69 / 0x6A; flags_hi 4 on all three, flags_lo 0x06000000 on a, 0x02000000 on b and the
//   victim.
// - a->grapple_flags |= (b->grapple_flags & 2 STRONG) | kind; a->pair_slot = b, pair_slot2 = victim, opponent =
//   victim, third_slot = b; b->opponent = victim, third_slot = a; b->grapple_flags keeps 0x1808 (sides and rear) and
//   takes a's 0x700 (kind); victim->opponent = a, pair_other = a, third_slot = b.
// Revenge: double_team_grapple_start (0x800CD80C).
void double_team_start(Wrestler *a, Wrestler *b, Wrestler *victim, u16 kind) {
    s32 facing_diff = angle_diff(a->facing, b->facing);
    if (facing_diff < 0) {
        a->grapple_flags |= grapple_flags::DoubleTeamSide1;
        b->grapple_flags |= grapple_flags::DoubleTeamSide0;
    } else {
        a->grapple_flags |= grapple_flags::DoubleTeamSide0;
        b->grapple_flags |= grapple_flags::DoubleTeamSide1;
    }
    // attrs is the N64 address of the move-set header; its traits word at +0x1C
    if (!(mem_u32(a->attrs + offsetof(WrestlerAttrs, traits)) & 0x1) && (mem_u32(b->attrs + offsetof(WrestlerAttrs, traits)) & 0x1)) {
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
    a->grapple_flags |= (b->grapple_flags & grapple_flags::Strong) | kind;  // STRONG from the helper, and the kind
    a->pair_slot = b->slot;
    a->pair_slot2 = victim->slot;
    a->opponent = victim->slot;
    a->third_slot = b->slot;
    b->opponent = victim->slot;
    b->third_slot = a->slot;
    b->grapple_flags &= (grapple_flags::DoubleTeamSide1 | grapple_flags::DoubleTeamSide0 | grapple_flags::Rear);  // keeps the sides and rear
    b->grapple_flags |= a->grapple_flags & (grapple_flags::DoubleTeamFront | grapple_flags::DoubleTeamBothRear |
                                grapple_flags::DoubleTeamOneRear);  // the kind
    victim->opponent = a->slot;
    victim->pair_other = a->slot;
    victim->third_slot = b->slot;
}

// N64 0x800C3C6C: the attacker's grapple-lock pose and place, by its own grapple_flags: the facing to turn to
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
//   position by point_120 - pos (onto point_120).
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
    if (w->grapple_flags & grapple_flags::Lockup) {  // the front hold
        anim = 2936;
        rec.off.z = 73.5f;
    }
    if (w->grapple_flags & grapple_flags::Rear) {  // the rear
        anim = 2940;
        rec.off.z = 53.5f;
    }
    if (w->grapple_flags & grapple_flags::CornerSlumped) {  // in the corner: the opponent's facing turned half round
        anim = 2944;
        mem_w32(facing_at, (u32)angle_add(o->facing, 2048));
        rec.off.z = 72.1f;  // 0x800E8920
    }
    // the defender on the apron: the side's angle (0x800E7030) by its ring_zone
    if (w->grapple_flags & grapple_flags::DefenderOnApron) {
        anim = 2948;
        mem_w32(facing_at, mem_u32(A_SIDE_ANGLES + 4u * (u32)(s32)o->ring_zone));
        rec.off.z = 76.0f;
    }
    if (w->grapple_flags & grapple_flags::AttackerOnApron) {  // the attacker on the apron: keeps its facing, no slide
        anim = 2952;
        mem_w32(facing_at, (u32)w->facing);
        w->step_vec.x = 0.0f;
        w->step_vec.z = 0.0f;
    }
    if (w->grapple_flags & grapple_flags::LockupStruggle) {  // the test of strength
        anim = 2957;
        rec.off.z = 80.0f;
        mem_w16(frames_at, 10);
    }
    if (w->grapple_flags & grapple_flags::Clash)  // mutual
        anim = 2934;
    if (!(w->grapple_flags & grapple_flags::AttackerOnApron)) {
        Vec3 *anchor = (w->grapple_flags & grapple_flags::DefenderOnApron) ? &o->pos : &o->point_120;
        Vec3 target;  // sp+44
        point_at_offset(anchor, &rec.off, angle_add(mem_s32(facing_at), 2048), &target);
        wrestler_slide_to(w, &target, mem_s16(frames_at));
        // The position moved by point_120 - pos (vec_sub is b - a; into the same stack record).
        vec_sub(&w->pos, &w->point_120, &rec.off);
        wrestler_translate(w, &rec.off);
    }
    s32 turn = angle_diff(mem_s32(facing_at), w->facing);
    w->turn_step = WT_DIV(turn, (s32)mem_s16(frames_at));  // the original traps on 0 (and on INT_MIN / -1)
    wrestler_set_anim(w, anim, 2);
    w->count_timer = 0;
}

// N64 0x800C4054: the attacker's side of the lock-up, one frame. Returns 1 when the lock is done, else 0.
// - While count_timer is under the lock frames (s16 per slot at 0x800F1A10): slide by step_vec, turn by
//   turn_step, in a plain lock-up (grapple_flags 0x80) kept in bounds against the defender (4.0, joints 0xFFFFE);
//   count_timer + 1; 0.
// - Then: facing = the lock-up facing (s32 per slot at 0x800F19F0). The mutual lock-up (grapple_flags 0x40000)
//   jumps to step 7; else the input window goes into count_timer: 30 if the defender has flags_lo 0x1000
//   (SPECIAL), else 90 STRONG / 60, and 60 with grapple_flags 0x60 (an apron lock-up); 1.
s32 grapple_lock_attacker(Wrestler *w, Wrestler *def) {
    // s16 per slot at 0x800F1A10: the attacker's lock frames
    if (!(w->count_timer < mem_s16(A_LOCKUP_ATT_TURN_FRAMES + 2u * (u32)(s32)w->slot))) {
        // s32 per slot at 0x800F19F0: the attacker's lock-up facing
        w->facing = mem_s32(A_LOCKUP_ATT_FACING + 4u * (u32)(s32)w->slot);
        if (w->grapple_flags & grapple_flags::Clash) {  // mutual lock-up
            w->state_step = 7;
        } else if (def->flags_lo & flags_lo::Special) {  // SPECIAL (64-bit test, flags_hi mask 0)
            w->count_timer = 30;
        } else {
            if (w->grapple_flags & grapple_flags::Strong)  // STRONG
                w->count_timer = 90;
            else
                w->count_timer = 60;
            if (w->grapple_flags & grapple_flags::AcrossRopes)  // either one on the apron
                w->count_timer = 60;
        }
        return 1;
    }
    wrestler_translate(w, &w->step_vec);
    w->facing = angle_add(w->facing, w->turn_step);
    if (w->grapple_flags & grapple_flags::Lockup)  // the plain lock-up
        keep_in_bounds_pair(w, def, 4.0f, 0xFFFFE);
    w->count_timer = (s16)(w->count_timer + 1);
    return 0;
}

// N64 0x800C45E8: the defender's side of the lock-up, one frame. Returns 1 when the lock is done, else 0.
// - Once count_timer is past the defender's turn frames (s16 per slot at 0x800F1A18): facing = the
//   defender's facing to reach (s32 per slot at 0x800F1A00); with the attacker's mutual lock-up (grapple_flags
//   0x40000) step 7; 1.
// - Else: slides by step_vec only when the attacker is on the apron (att grapple_flags 0x40); turns by
//   turn_step; 0. count_timer is not counted here.
s32 grapple_lock_defender(Wrestler *w, Wrestler *att) {
    // s16 per slot at 0x800F1A18: the defender's turn frames (grapple_defender_anim)
    if (mem_s16(A_LOCKUP_DEF_TURN_FRAMES + 2u * (u32)(s32)w->slot) < w->count_timer) {
        // s32 per slot at 0x800F1A00: the defender's facing to reach
        w->facing = mem_s32(A_LOCKUP_DEF_FACING + 4u * (u32)(s32)w->slot);
        if (att->grapple_flags & grapple_flags::Clash)  // mutual lock-up
            w->state_step = 7;
        return 1;
    }
    if (att->grapple_flags & grapple_flags::AttackerOnApron)  // the attacker on the apron: the defender slides
        wrestler_translate(w, &w->step_vec);
    w->facing = angle_add(w->facing, w->turn_step);
    return 0;
}

// N64 0x800C4CC8: the place and animation for the grapple between floor and apron / ring (states
// 0x6B / 0x6C): the facing to reach is written to `facing_out` (an N64 address: the facing word +12 of the
// 16-byte per-slot record at 0x800F06E0), then a 6-frame slide (mode 3), or for the one taken from the
// apron no slide (mode 2); the turn per frame over 6; count_timer cleared.
// - In 0x6B (the attacker on the floor), with grapple_flags 0x4000 (defender on the apron): the facing is the
//   inward angle of the opponent's ring_zone (A_SIDE_IN_ANGLES), the target -77 along it from the
//   opponent's pos; 3392 with grapple_flags 0x800000, else 3382.
// - In 0x6B, else (defender in the ring, 0x8000): the target is the opponent's point_120 moved to the
//   ring's edge on w's side (345); the facing the inward angle of w's ring_zone; 3390 from behind
//   (grapple_flags 8), else 3384.
// - Else (0x6C, the defender), taken from the apron (the attacker's grapple_flags 0x4000): step_vec x and z
//   cleared, the facing the inward angle of its own ring_zone, 3393 with the attacker's 0x800000, else
//   3383, no slide.
// - Else (0x6C): its own point_120 moved to the edge on the attacker's side (190); from behind (the
//   attacker's grapple_flags 8) the inward angle of the attacker's ring_zone and 3391, else that turned half
//   round and 3385.
// Revenge: floor_grapple_anim (0x800CE388).
void floor_grapple_anim(Wrestler *w, Wrestler *o, u32 facing_out) {
    // sp+36: the slide target; its y (sp+40) is never set by the original (wrestler_slide_to uses x and z).
    Vec3 target = {0.0f, 0.0f, 0.0f};
    s16 anim;
    if (w->state == state::GrappleFromFloorAttacker) {  // 0x6B
        if (w->grapple_flags & grapple_flags::FloorToApron) {  // defender on the apron
            // sp+52: the offset; its y (sp+56) is not set by the original (point_at_offset reads x and z).
            Vec3 offset = {0.0f, 0.0f, -77.0f};
            mem_w32(facing_out, mem_u32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)o->ring_zone));
            point_at_offset(&o->pos, &offset, mem_s32(facing_out), &target);
            if (w->grapple_flags & grapple_flags::CounterGrab)  // started by a strike counter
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
            if (w->grapple_flags & grapple_flags::Rear)  // from behind
                anim = 3390;
            else
                anim = 3384;
        }
        wrestler_slide_to(w, &target, 6);
        wrestler_set_anim(w, anim, 3);
    } else if (o->grapple_flags & grapple_flags::FloorToApron) {  // taken from the apron: no slide
        w->step_vec.x = 0.0f;
        w->step_vec.z = 0.0f;
        mem_w32(facing_out, mem_u32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->ring_zone));
        if (o->grapple_flags & grapple_flags::CounterGrab)  // started by a strike counter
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
        if (o->grapple_flags & grapple_flags::Rear) {  // from behind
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

// N64 0x800C5F84: body of state 0x3E (the attacker's side of the grapple lock), by state_step.
// Revenge: state_45_lockup_attacker_body (0x800CF3A0). Ten steps, not twelve:
// - Step 1 is grapple_lock_attacker (Revenge inlines the turn / slide).
// - Step 2's grapple_timer has no result 3 (no step 10/11).
// - Step 4 calls grapple_choose_move, and once a move is set needs grapple_flags 0x10 and 0x2 and move 0x200000 for
//   2967.
// - Step 7 follows the pair unless grapple_flags 0x70, plays 3276 with 0x20, and clears flags_lo 0x04000000 and
//   pair_slot only on the settle path (after wrestler_settle_pose).
// - Step 8 (the clash) turns the attacker into the defender (state 0x3F step 2, count_timer 0,
//   grapple_flags &= 0x40082, 2941).
// By step:
// - 0: clears flags_lo 0x003C0000, grapple_anim_attacker, on into 1.
// - 1: grapple_lock_attacker; done: the next step.
// - 2: grapple_timer with the slot's A_DPAD_WORD address: 1 sets state_flags 0x2 and the next step;
//   2 sets 0x1 and step 7.
// - 3 / 4: grapple_choose_move with the slot's A_DPAD_WORD: 2 back to 2 clearing state_flags 0x2; 3 sets
//   0x4 and plays the opponent's move animation 1; 0: with grapple_flags 0x10 and 0x2 and move 0x200000, 2967 and
//   step 5; else step 6 with flags_lo 0x1000000 (rerun).
// - 5: on to 6 at the animation's last frame.
// - 6: the move animation 0 (mode 1 with grapple_flags 0x18, else 3), state 0x42.
// - 7: follows the pair (unless grapple_flags 0x70); at the animation's end anim_end_apply, then with
//   grapple_flags 0x20 3276 and step 9, else wrestler_settle_pose, flags_lo 0x04000000 cleared, pair_slot -1.
// - 8: at the animation's end the move's stamp (0) and hit (on itself), flags_lo 0x003C0000 cleared,
//   state 0x3F, step 2, count_timer 0, grapple_flags &= 0x40082, 2941.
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
        // 0x800F06D0 (A_DPAD_WORD): u16 per slot, passed by address.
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
                wrestler_set_anim(w, move_anim_id(g_cur_opponent, 1), 1);
            }
            return;
        }
        u32 lock_flags = w->grapple_flags;
        if ((lock_flags & grapple_flags::CornerSlumped) && (lock_flags & grapple_flags::Strong) &&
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
        if (w->grapple_flags & (grapple_flags::Rear | grapple_flags::CornerSlumped))
            wrestler_set_anim(w, move_anim_id(w, 0), 1);
        else
            wrestler_set_anim(w, move_anim_id(w, 0), 3);
        wrestler_set_state(w, state::MoveAttacker);  // 0x42
        return;
    case 7:
        if (!(w->grapple_flags & (grapple_flags::CornerSlumped | grapple_flags::AcrossRopes)))
            pair_follow(w, g_cur_opponent, nullptr, 1.0f, 0, 2);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->grapple_flags & grapple_flags::DefenderOnApron) {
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
        w->grapple_flags &= (grapple_flags::Clash | grapple_flags::Lockup | grapple_flags::Strong);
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
// - The move branch of step 4 does not copy the attacker's grapple_flags; the corner case tests grapple_flags 0x10 and
//   0x2 and move 0x200000 and plays 2968.
// - Step 8 differs: w takes the lead of the pair, goes to state 0x3E itself (no wrestler_pair_set_state_move)
//   with the attacker's grapple_flags & 0x82 | 8, the struggle frames 90 / 60 and animation 2940.
// By step:
// - 0: clears flags_lo 0x3C0000, grapple_defender_anim, count_timer 0, on to 1.
// - 1: the reversal input, count_timer + 1; on to 2 when grapple_lock_defender says the lock is done.
// - 2: the reversal input, count_timer + 1; attacker's state_flags 0x1: its animation + 1 and step 7; 0x2: on
//   to 3.
// - 3/4: back to 2 while the attacker is in state 0x3E without state_flags 0x2; 0x4: the move (w to 0x42, the
//   attacker to 0x43, the pair swapped: the reversal); the attacker's grapple_flags 0x10 and 0x2 with move 0x200000:
//   2968, on to 5; else step 6 with flags_lo 0x1000000 (rerun the new state now).
// - 5: on to 6 at the animation's last frame.
// - 6: the attacker's move animation, state 0x43.
// - 7: follows the pair (unless the attacker's grapple_flags 0x70); at the end state 0x27 now.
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
        if (g_cur_opponent->state_flags & 0x1) {  // the attacker's input window ran out: the break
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
            s16 anim = move_anim_id(g_cur_wrestler, 0);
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
        if ((g_cur_opponent->grapple_flags & grapple_flags::CornerSlumped) && (g_cur_opponent->grapple_flags & grapple_flags::Strong) &&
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
        if (g_cur_opponent->grapple_flags & (grapple_flags::Rear | grapple_flags::CornerSlumped)) {
            s16 anim = move_anim_id(g_cur_opponent, 1);
            wrestler_set_anim(g_cur_wrestler, anim, 1);
        } else {
            s16 anim = move_anim_id(g_cur_opponent, 1);
            wrestler_set_anim(g_cur_wrestler, anim, 3);
        }
        wrestler_set_state(g_cur_wrestler, state::MoveDefender);  // 0x43
        break;
    case 7:
        if (!(g_cur_opponent->grapple_flags & (grapple_flags::CornerSlumped | grapple_flags::AcrossRopes)))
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
            g_cur_wrestler->grapple_flags = (g_cur_opponent->grapple_flags & (grapple_flags::Lockup | grapple_flags::Strong)) | grapple_flags::Rear;
            if (g_cur_wrestler->grapple_flags & grapple_flags::Strong)  // the strong lock-up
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

// N64 0x800C6DFC: turns the grapple input `buttons` (A_DPAD_WORD: A/B/C-down/L/R ORed with the held d-pad)
// into a move or a pair state for `att` against `def`, by att's grapple context (grapple_flags). Returns 1 when a pair
// state was set, 3 when grapple_check_reversal gave def the move, 0 when a move was set, 2 when no input applied.
// - Rear (grapple_flags 0x8) with R: pair states 0x66 / 0x67; with L: 0x64 / 0x65.
// - grapple_flags 0x60 (the apron / ropes grapples): A or B -> move 105 (0x20) or 106, the stats, the reversal check;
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
// Revenge: lockup_input (0x800D00FC).
s32 grapple_choose_move(Wrestler *att, Wrestler *def, u16 buttons) {
    s16 move;  // sp+30
    if ((att->grapple_flags & grapple_flags::Rear) && (buttons & btn::R)) {  // rear (GrappleCtx REAR), R
        // The original ORs the 64-bit pair flags_hi:flags_lo with 0x2000000 (flags_hi unchanged).
        def->flags_lo |= flags_lo::Updated;  // UPDATED: def does not run again this frame
        wrestler_set_state(att, state::CarryAttacker);  // 0x66
        wrestler_set_state(def, state::CarryDefender);  // 0x67
        return 1;
    }
    if ((att->grapple_flags & grapple_flags::Rear) && (buttons & btn::L)) {  // rear, L
        def->flags_lo |= flags_lo::Updated;  // UPDATED
        wrestler_set_state(att, state::RearHoldAttacker);  // 0x64 (World Tour handler state_64_rear_hold_attacker)
        wrestler_set_state(def, state::RearHoldDefender);  // 0x65 (state_65_rear_hold_defender)
        return 1;
    }
    if (att->grapple_flags & grapple_flags::AcrossRopes) {  // DEF_ON_APRON | ATK_ON_APRON
        if (buttons & (btn::A | btn::B)) {
            if (att->grapple_flags & grapple_flags::DefenderOnApron)  // DEF_ON_APRON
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
            if (att->grapple_flags & grapple_flags::DefenderOnApron) {  // DEF_ON_APRON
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
    if ((att->grapple_flags & grapple_flags::CornerSlumped) && (buttons & (btn::A | btn::B))) {  // CORNER
        if (att->grapple_flags & grapple_flags::Strong) {  // STRONG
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
    if ((buttons & btn::CDown) && !(att->grapple_flags & grapple_flags::AcrossRopes) && !(att->grapple_flags & grapple_flags::Rear)) {
        wrestler_set_state(att, state::IrishWhipAttacker);  // 0x0A
        wrestler_set_state(def, state::IrishWhipRunner);    // 0x0B
        def->flags_lo |= flags_lo::Updated;  // UPDATED (after the states here)
        return 1;
    }
    if (!(att->grapple_flags & grapple_flags::Lockup))  // HOLD: needed for any of what follows
        return 2;
    u32 grapple_flags = att->grapple_flags;  // one load for the three tests
    if ((grapple_flags & grapple_flags::FinisherMode) && (grapple_flags & grapple_flags::Strong) &&
        (grapple_flags & grapple_flags::FinisherCalled)) {  // SPECIAL_READY, STRONG, SPECIAL_ALLOWED
        if (att->grapple_flags & grapple_flags::Rear)  // rear
            move = 69;
        else
            move = 58;
        wrestler_start_move(att, att->slot, move);
        move_stat_count(att, nullptr, 0);
        return 0;
    }
    // SPECIAL_READY, A + B
    if ((att->grapple_flags & grapple_flags::FinisherMode) && (buttons & (btn::A | btn::B)) == (btn::A | btn::B)) {
        if (att->grapple_flags & grapple_flags::Rear)  // rear
            move = 184;
        else
            move = 183;
        wrestler_start_move(att, def->slot, move);  // lb 0(def): from def's move set
        move_stat_count(att, nullptr, 0);
        return 0;
    }
    if (mem_u32(att->attrs + offsetof(WrestlerAttrs, traits)) & 0x1) {  // header traits bit 0
        u32 hold_flags = att->grapple_flags;  // one load for both tests
        // strong, front, B
        if ((hold_flags & grapple_flags::Strong) && !(hold_flags & grapple_flags::Rear) && (buttons & btn::B)) {
            def->flags_lo |= flags_lo::Updated;  // UPDATED
            // 0x44 (World Tour handler state_44_strike_exchange_attacker)
            wrestler_set_state(att, state::StrikeExchangeAttacker);
            wrestler_set_state(def, state::StrikeExchangeDefender);  // 0x45 (state_45_strike_exchange_defender)
            return 1;
        }
    }
    if (!(buttons & (btn::A | btn::B)))
        return 2;
    if (att->grapple_flags & grapple_flags::Rear) {  // rear: s16 [2][2][2] at g_grapple_slots + 0x18
        s16 strong = (att->grapple_flags & grapple_flags::Strong) ? 1 : 0;  // sp+28
        s16 without_a = (buttons & btn::A) ? 0 : 1;  // sp+26
        s16 dpad = (buttons & btn::DPad) ? 1 : 0;   // sp+24
        move = mem_s16(A_GRAPPLE_SLOTS + 0x18 + (u32)(strong * 8) + (u32)(without_a * 4) + (u32)(dpad * 2));
    } else {  // front: s16 [2][2][3] at g_grapple_slots
        s16 strong = (att->grapple_flags & grapple_flags::Strong) ? 1 : 0;  // sp+28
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
// - Hold (grapple_flags 0x80), rear (0x8): def's move 71 (strong, def's grapple_flags then set to 2) or 70; returns 1.
// - Hold, front; or corner (0x10): def gets flags_lo 0x80000 (REVERSING) and the move move_anim_offset(att, def)
//   from att's move set; returns 0.
// - Otherwise def's move 185 (grapple_flags 0x20) or 186 (0x40); returns 1.
// Revenge: grapple_reversal_start (0x800D05E4).
s32 grapple_check_reversal(Wrestler *att, Wrestler *def) {
    // ? Left unset in the original when neither grapple_flags 0x20 nor 0x40 is set on the last path (it then reads
    // the stack slot move_stat_count last used for its category, i.e. att->stat_category); the only caller,
    // grapple_choose_move, reaches that path only with 0x20 or 0x40 set, so 0 here is never used.
    s16 move = 0;  // sp+38
    // The original tests the 64-bit flags_hi:flags_lo against 0x100000 (flags_hi & 0 is never set).
    if (!(def->flags_lo & flags_lo::LockupReversal))  // CAN_REVERSE
        return 0;
    if (!(att->move & move_flags::Reversible))  // reversible
        return 0;
    if (att->grapple_flags & grapple_flags::Lockup) {  // HOLD
        if (att->grapple_flags & grapple_flags::Rear) {  // REAR
            if (att->grapple_flags & grapple_flags::Strong) {  // STRONG
                move = 71;
                def->grapple_flags = grapple_flags::Strong;
            } else {
                move = 70;
            }
        } else {
            // REVERSING (the original ORs the 64-bit pair; flags_hi unchanged)
            def->flags_lo |= flags_lo::MoveReversal;
            s16 variant = move_anim_offset(att, def);
            wrestler_start_move(def, att->slot, variant);  // from att's move set
            return 0;
        }
    } else if (att->grapple_flags & grapple_flags::CornerSlumped) {  // CORNER
        def->flags_lo |= flags_lo::MoveReversal;  // REVERSING
        s16 variant = move_anim_offset(att, def);
        wrestler_start_move(def, att->slot, variant);  // from att's move set
        return 0;
    } else {
        if (att->grapple_flags & grapple_flags::DefenderOnApron)  // DEF_ON_APRON
            move = 185;
        if (att->grapple_flags & grapple_flags::AttackerOnApron)  // ATK_ON_APRON
            move = 186;
    }
    wrestler_start_move(def, def->slot, move);
    return 1;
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
        move_stat_count(g_cur_wrestler, g_cur_opponent, 58);  // 58 = by state: category 18 for both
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
        if (!(mem_u32(weaker->attrs + offsetof(WrestlerAttrs, traits)) & 0x1)) {  // header traits bit 0 clear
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
            s16 anim = move_anim_id(g_cur_wrestler, 0);
            wrestler_set_anim(g_cur_wrestler, anim, 1);
            wrestler_set_state_now(g_cur_wrestler, state::CarryMoveAttacker);  // 0x4C
        } else {
            g_cur_wrestler->state_flags |= 0x10;  // lost: the defender (state 0x41) takes the move
            move_use_count(g_cur_opponent);
            wrestler_start_move(g_cur_opponent, g_cur_opp_slot, 82);
            s16 anim = move_anim_id(g_cur_opponent, 1);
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
                if (g_cur_opponent->state_flags & 0x8)  // the attacker is the weaker one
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
            s16 anim = move_anim_id(g_cur_wrestler, 0);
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
            s16 anim = move_anim_id(g_cur_opponent, 1);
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
// - No fall_move_param save / restore.
// - The bounds call is (4.0, 0xFFFFE) and is unconditional in step 1; step 1 moves on at the animation's last
//   frame (Revenge restarts the animation at the end).
// - The reversal takes animation mode 6 (Revenge 1).
// - Step 2's restart is mode 1 and its corner test is nearest_corner(w, null, 1) under move 0x2000 / 0x80000,
//   with a scale 4.0 / 8.0 for the walls.
// - Step 3 follows always (joints 0xFFFFE) and ends with wrestler_settle_pose.
// In order:
// - Step 0: animation move_anim_id(opponent, 1) (mode 2), on to 1.
// - Step 1: keep_in_bounds_pair(4.0); opponent state_flags 0x8: the opponent's flags_lo loses 0x4000000, this
//   wrestler's gains it, the pair link moves to this wrestler, its own move animation (mode 6), state 0x42.
//   Otherwise on to 2 at the animation's last frame.
// - Step 2: restart the opponent's move animation (mode 1) at its end; opponent move 0x2000: with 0x80000, the
//   opponent's state_flags 0x1 when nearest_corner gives this wrestler's dir, then the bounds; otherwise the
//   walls keep_in_bounds_pair hits (4.0 with move 0x80000, else 8.0), against the opponent's dir mask (u16 per
//   dir at 0x800E7070) under 0x80000. Opponent state_flags 0x2: animation move_anim_id(opponent, 3)
//   (mode 3), step 3.
// - Step 3: pair_follow (4.0); apply_damage on the last frame; at the end anim_end_apply,
//   wrestler_settle_pose and move_aftermath_check(opponent, self, 2).
void state_47_move_follow_up_defender_body() {
    // ? The original also ORs flags_lo with 0.
    g_cur_wrestler->flags_hi |= flags_hi::Busy;
    switch (g_cur_wrestler->state_step) {
    case 0: {
        s16 anim = move_anim_id(g_cur_opponent, 1);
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
            s16 anim = move_anim_id(g_cur_wrestler, 0);
            wrestler_set_anim(g_cur_wrestler, anim, 6);
            wrestler_set_state(g_cur_wrestler, state::MoveAttacker);  // 0x42
            break;
        }
        if (g_cur_wrestler->anim_frames_left == 1)
            g_cur_wrestler->state_step++;
        break;
    case 2:
        if (g_cur_wrestler->anim_frames_left <= 0) {
            s16 anim = move_anim_id(g_cur_opponent, 1);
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
            s16 anim = move_anim_id(g_cur_opponent, 3);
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

// N64 0x800D3560: the Irish whip, attacker (body of state 0x0A's handler): the grab and the choice of the
// one of eight directions to send the runner (sides even, corners odd), the turn and release, the reversal
// by the runner, the heavyweight (trait 0x80) refusal, then the settle into state 0x27.
// Revenge: state_0B_irish_whip_attacker_body (0x800BCA10). Same steps; here the traits are the header's +0x1C
// bit 0x80 (into grapple_flags 0x200000 / 0x400000), there is no strong-whip run_flags variant, the count is
// move_stat_count(w, 0, 58), the direction table is A_DIR8_ANGLES[dir], as there; a reversal
// at step 1 turns the attacker into the runner (state 0x0B step 3, taking the runner's run_flags / dir) instead
// of playing an animation in the step; step 1 has no move_use_count; the settles of steps 2 and 5 call
// move_use_count first (step 2 only without flags_lo 0x100000), and clear flags_lo before pair_slot.
// - Step 0: clears flags_lo 0x100000 (the reversal bit); grapple_flags 0x200000 / 0x400000 from w's / the
//   opponent's header trait 0x80, both cleared when w has grapple_flags 0x01 and the opponent lacks flags_lo
//   0x1000; the opponent's run_flags = 34; the distance (f32 per slot at 0x800F1C10); anim 2975 (2991 with
//   grapple_flags 0x10), mode 2. The direction: with grapple_flags 0x10 the opponent's corner + 2 (odd); else the
//   d-pad's eight-way direction - 1, or with none the even direction nearest the facing turned 180; within 768 of
//   the facing it becomes the nearest side (even) or, when odd, corner to its back. move_stat_count; whip_target
//   can take over. With grapple_flags 0x400000 anim 2983 (2993 with 0x10) and step 6; else an odd direction with
//   flags_lo 0x04 sets the opponent's run_flags 0x08 (clears 0x02), or turn_step = the turn to the direction /
//   the animation's frame count; the opponent's dir = direction / 2; next step.
// - Step 1: unless grapple_flags 0x200000: with the opponent's run_flags 0x08, turn_step toward its corner over the
//   frames left; both turn by turn_step; w is put at the distance in front of the opponent. At the
//   animation's end: grapple_flags 0x10 places the runner; the opponent's flags_lo 0x100000 (the runner reversed)
//   → anim 2980 and w becomes the runner (state 0x0B, step 3); else anim 2977 (2981 with grapple_flags 0x200000),
//   next step. keep_in_bounds_pair unless grapple_flags 0x10.
// - Step 2: keep_in_bounds_pair unless grapple_flags 0x10; at the animation's end the settle (move_use_count
//   first unless flags_lo 0x100000).
// - Step 3: at the animation's end: move 4 stamped and hit, both turn 180, the runner placed, anim 2981
//   (move 5 first, with the opponent's grapple_flags 0x200000) or 2977; back to step 2. keep_in_bounds_pair unless
//   grapple_flags 0x10.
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
        if (mem_u32(g_cur_wrestler->attrs + offsetof(WrestlerAttrs, traits)) & 0x80)
            g_cur_wrestler->grapple_flags |= grapple_flags::WhipTrip;  // w is a heavyweight
        if (mem_u32(g_cur_opponent->attrs + offsetof(WrestlerAttrs, traits)) & 0x80)
            g_cur_wrestler->grapple_flags |= grapple_flags::WhipResisted;  // the opponent is a heavyweight
        if ((g_cur_wrestler->grapple_flags & grapple_flags::FinisherMode) && !(g_cur_opponent->flags_lo & flags_lo::Special)) {
            g_cur_wrestler->grapple_flags &= ~(u32)grapple_flags::WhipTrip;
            g_cur_wrestler->grapple_flags &= ~(u32)grapple_flags::WhipResisted;
        }
        g_cur_opponent->run_flags = run_flags::ToSide | run_flags::Whipped;  // 0x22
        f32 dist = vec_xz_dist_angle(&g_cur_wrestler->pos, &g_cur_opponent->pos, nullptr);
        mem_wf32(0x800F1C10u + 4u * (u32)(s32)g_cur_slot, dist);  // f32 per slot: the whip distance
        s16 anim = (g_cur_wrestler->grapple_flags & grapple_flags::CornerSlumped) ? 2991 : 2975;
        wrestler_set_anim(g_cur_wrestler, anim, 2);
        s16 dir;              // sp+102
        s16 best_even = -1;   // sp+100: ? a stack slot the original leaves unset until a direction is nearer than 2048
        s16 best_odd = -1;    // sp+98: ? likewise
        if (g_cur_wrestler->grapple_flags & grapple_flags::CornerSlumped) {
            dir = (s16)(((((s32)g_cur_opponent->dir + 2) & 3) << 1) + 1);
        } else {
            s32 best_gap = 2048;  // sp+80
            // A_DIR8_ANGLES: s32 per direction 0-7 (dpad_dir8 - 1).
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
                s32 side_angle = aim_at_corner(g_cur_wrestler, (s16)(i / 2));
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
            // ? with grapple_flags 0x10 both slots are never written in this function (stack garbage).
            if (pick < 0) WT_UNDECOMPILED("direction within 768 of the facing: sp+98 / sp+100 unset");
            dir = pick;
        }
        move_stat_count(g_cur_wrestler, nullptr, 58);
        if (whip_target(g_cur_wrestler, g_cur_opponent, dir) != 0)
            return;
        if (g_cur_wrestler->grapple_flags & grapple_flags::WhipResisted) {  // the opponent is a heavyweight: the whip fails
            s16 fail_anim = (g_cur_wrestler->grapple_flags & grapple_flags::CornerSlumped) ? 2993 : 2983;
            wrestler_set_anim(g_cur_wrestler, fail_anim, 2);
            g_cur_wrestler->state_step = 6;
            return;
        }
        // The flags_lo test is on the 64-bit pair (the flags_hi half is masked with 0).
        if ((dir & 1) && (g_cur_wrestler->flags_lo & flags_lo::InRing)) {
            g_cur_opponent->run_flags &= (u16)~run_flags::ToSide;
            g_cur_opponent->run_flags |= run_flags::ToCorner;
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
        if (!(g_cur_wrestler->grapple_flags & grapple_flags::WhipTrip)) {
            if (g_cur_opponent->run_flags & run_flags::ToCorner) {
                s32 side_angle = aim_at_corner(g_cur_opponent, g_cur_opponent->dir);  // sp+76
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
            if (g_cur_wrestler->grapple_flags & grapple_flags::CornerSlumped)
                whip_place_runner(g_cur_wrestler, g_cur_opponent);
            // The test is on the opponent's 64-bit flags pair (the flags_hi half is masked with 0).
            if (g_cur_opponent->flags_lo & flags_lo::LockupReversal) {
                // The runner reversed the whip: w becomes the runner.
                wrestler_set_anim(g_cur_wrestler, 2980, 0);
                g_cur_wrestler->run_flags = g_cur_opponent->run_flags;
                g_cur_wrestler->dir = g_cur_opponent->dir;
                g_cur_wrestler->pair_other = g_cur_opp_slot;
                wrestler_set_state(g_cur_wrestler, state::IrishWhipRunner);  // 0x0B
                g_cur_wrestler->state_step = 3;
                return;
            }
            s16 anim = (g_cur_wrestler->grapple_flags & grapple_flags::WhipTrip) ? 2981 : 2977;
            wrestler_set_anim(g_cur_wrestler, anim, 0);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        }
        if (!(g_cur_wrestler->grapple_flags & grapple_flags::CornerSlumped))
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 1.0f, 2);
        return;
    }
    case 2:
        if (!(g_cur_wrestler->grapple_flags & grapple_flags::CornerSlumped))
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 1.0f, 2);
        if (g_cur_wrestler->anim_frames_left <= 0) {
            // The test is on the 64-bit flags pair (the flags_hi half is masked with 0).
            if (!(g_cur_wrestler->flags_lo & flags_lo::LockupReversal))
                move_use_count(g_cur_wrestler);
            anim_end_apply(g_cur_wrestler);
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // 0x27
            // 64-bit AND in the original; flags_hi rewritten unchanged
            g_cur_wrestler->flags_lo &= (u32)~flags_lo::PairLeader;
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
            if (g_cur_opponent->grapple_flags & grapple_flags::WhipTrip) {
                anim = 2981;
                wrestler_set_generic_move(g_cur_wrestler, 5);
            } else {
                anim = 2977;
            }
            wrestler_set_anim(g_cur_wrestler, anim, 0);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step - 1);
        }
        if (!(g_cur_wrestler->grapple_flags & grapple_flags::CornerSlumped))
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
            // 64-bit AND in the original; flags_hi rewritten unchanged
            g_cur_wrestler->flags_lo &= (u32)~flags_lo::PairLeader;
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
            // 64-bit AND in the original; flags_hi rewritten unchanged
            g_cur_wrestler->flags_lo &= (u32)~flags_lo::PairLeader;
            g_cur_wrestler->pair_slot = -1;
        }
        return;
    default:
        return;
    }
}

// N64 0x800D4514: the Irish whip, runner (body of state 0x0B's handler): the swing and the
// release into the run state, the reversal that turns the runner into the attacker, and the
// hit at the ropes or in the corner by state_flags.
// Revenge: state_0C_irish_whip_runner_body (0x800BD45C). Same steps; the reversal at step 1 changes only the
// runner (wrestler_set_state(w, 0x0A), step 3, the pair_slot links moved and flags_lo 0x4000000 handed over)
// where Revenge sets both records with wrestler_pair_set_state_move and copies run_flags / dir to the opponent
// (here the attacker's step 1 takes them itself).
// - Step 0, state_flags & 0xF: anim 2986 (bit 0x1), 2988 (bit 0x2, also flags_lo &= ~0x10, |= 0x04) or 2990,
//   step 4. Else the opponent's grapple_flags 0x400000 (heavyweight): anim 2984 / 2994 (opponent grapple_flags 0x10),
//   step 5; else anim 2976 / 2992, step 1. Mode 2.
// - Step 1: keep_in_bounds_pair unless the opponent has grapple_flags 0x10. At the animation's end: flags_lo
//   0x100000 reverses (anim 2979, w takes flags_lo 0x4000000 and the opponent's pair link, grapple_flags = the
//   opponent's & 0x10, state 0x0A at step 3); else anim 2978 / 2982 (opponent grapple_flags 0x200000), step 2.
// - Step 2: keep_in_bounds_pair as in step 1; at the end clears flags_lo 0x80000 and, after anim 2982,
//   settles, with move 5 landed on the opponent (the whipper, passed as both attacker and defender); otherwise
//   zeroes the slot's u16 at 0x800F06D8, sets the run vector and changes to state 3 at step 2.
// - Step 3: keep_in_bounds_pair unless w has grapple_flags 0x10; at the end anim 2978 / 2982 (w's grapple_flags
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
            if (g_cur_opponent->grapple_flags & grapple_flags::WhipResisted) {  // the runner is a heavyweight: the whip fails
                anim = (g_cur_opponent->grapple_flags & grapple_flags::CornerSlumped) ? 2994 : 2984;
                wrestler_set_anim(g_cur_wrestler, anim, 2);
                g_cur_wrestler->state_step = 5;
                return;
            }
            anim = (g_cur_opponent->grapple_flags & grapple_flags::CornerSlumped) ? 2992 : 2976;
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        }
        wrestler_set_anim(g_cur_wrestler, anim, 2);
        return;
    }
    case 1:
        if (!(g_cur_opponent->grapple_flags & grapple_flags::CornerSlumped))
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 1.0f, 2);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        // The test is on the 64-bit flags pair (the flags_hi half is masked with 0).
        if (g_cur_wrestler->flags_lo & flags_lo::LockupReversal) {
            // The runner reverses the whip and becomes the attacker.
            wrestler_set_anim(g_cur_wrestler, 2979, 0);
            // 64-bit AND in the original; flags_hi rewritten unchanged
            g_cur_opponent->flags_lo &= (u32)~flags_lo::PairLeader;
            // 64-bit OR in the original; flags_hi rewritten unchanged
            g_cur_wrestler->flags_lo |= flags_lo::PairLeader;
            g_cur_opponent->pair_slot = -1;
            g_cur_wrestler->pair_slot = g_cur_opp_slot;
            g_cur_wrestler->grapple_flags = g_cur_opponent->grapple_flags & grapple_flags::CornerSlumped;
            wrestler_set_state(g_cur_wrestler, state::IrishWhipAttacker);  // 0x0A
            g_cur_wrestler->state_step = 3;
            return;
        }
        {
            s16 anim = (g_cur_opponent->grapple_flags & grapple_flags::WhipTrip) ? 2982 : 2978;
            wrestler_set_anim(g_cur_wrestler, anim, 0);
            g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        }
        return;
    case 2:
        if (!(g_cur_opponent->grapple_flags & grapple_flags::CornerSlumped))
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 1.0f, 2);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        // 64-bit AND in the original; flags_hi rewritten unchanged
        g_cur_wrestler->flags_lo &= ~(u32)flags_lo::MoveReversal;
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
        // Reads the wrestler's own grapple_flags here (steps 1-2 read the opponent's).
        if (!(g_cur_wrestler->grapple_flags & grapple_flags::CornerSlumped))
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 1.0f, 2);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        {
            s16 anim = (g_cur_wrestler->grapple_flags & grapple_flags::WhipTrip) ? 2982 : 2978;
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
// direction; dir / 2 indexes the corner angles at 0x800E7060 or A_SIDE_IN_ANGLES). Needs grapple_flags 0x2.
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
// - flags_lo 0x10 (on the floor), even dir: facing within 1536 of the side angle; point_120 280-380 out on the
//   opposite side of the ring, within 230 along it (his back to the ring edge): target 320 out there, anim 2987,
//   o->state_flags |= 2. Otherwise (his back to the barrier) past 397 on dir's own side
//   (-380 on side 3): target 457 out, anim 2989, o->state_flags |= 8.
// - Returns 1 when a throw is set up: the animation (mode 2), a 15-frame step from the position to a target,
//   both dir fields set to dir / 2, the turn per frame toward the side / corner angle, count_timer 15, step 4.
s32 whip_target(Wrestler *w, Wrestler *o, s16 dir) {
    if (!(w->grapple_flags & grapple_flags::Strong))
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

// N64 0x800D60BC: states 0x0D / 0x0F, the defender pushed along the ropes from a lock-up across them
// (g_cur_wrestler against g_cur_opponent): it plays the animation after the attacker's (opponent anim_id + 1),
// steered by the attacker's state_flags, then
// takes the hit (step 3) or, without a hit, settles into state 0x27 (step 4).
// Revenge: state_0E_ropes_lockup_push_from_ring_defender_body (0x800BE908). No difference found beyond the
// numbers: step 2's 0x4 branch sets step 4 outright (Revenge adds 2 to the step, the same value).
// - Step 0: anim o->anim_id + 1, mode 3, step 1.
// - Step 1, at the animation's end: facing turned by 0x400 (-0x400 with the opponent's state_flags 0x1), anim
//   o->anim_id + 1, mode 1, step 2.
// - Step 2: opponent state_flags 0x2: anim o->anim_id + 1 (mode 3), step 3; 0x4: the same, step 4; otherwise
//   rope_push_blocked sets the opponent's state_flags 0x4 when it passes.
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
        } else if (rope_push_blocked(g_cur_wrestler, g_cur_opponent) != 0) {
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

// N64 0x800DB5B0: body of state 0x64 (hold for partner): holds the opponent for the partner to hit.
// - Step 0 (every frame of it): flags_hi 0x04, animation 3374 (grapple_flags 0x2000) or 3394 (mode 0). At its end
//   stores the distance to the opponent for this slot (0x800F1D10), animation 3376 or 3396 (mode 0), next
//   step.
// - Step 1: flags_hi 0x800. If the opponent left state 0x65: drops flags_lo 0x4000000, pair_slot -1, next
//   step. Else hold_for_partner_walk; a press of R or a decided match sets state_flags 0x01; with
//   state_flags 0x03 set: state_flags 0x04, flags_lo 0x1000000, next step.
// - Step 2: animation 3378 (grapple_flags 0x2000), else 3398 (opponent in 0x65 and state_flags 0x01) or 3400,
//   mode 0, next step; step 3 runs in the same frame.
// - Step 3: flags_hi 0x04, keeps in the ring; at the animation's end the last frame, state 0x27 at once,
//   drops flags_lo 0x4000000 and pair_slot -1.
// Revenge: state_72_rear_hold_attacker_body (0x800C86C8). What differs:
// - Revenge's steps 0 and 1 are one step here (the first animation is set again every frame of step 0,
//   mode 0 not 2).
// - flags_hi 0x800 is set in step 1 whatever grapple_flags.
// - The decided-match test reads g_match_flags 0x40 directly.
// - At the end the state is set before the unpairing, and the settle state is 0x27.
void state_64_rear_hold_attacker_body() {
    // lh state_step, compared with 0-3.
    switch (g_cur_wrestler->state_step) {
    case 0: {
        g_cur_wrestler->flags_hi |= flags_hi::Busy;  // 64-bit or, flags_lo | 0
        s16 anim = (g_cur_wrestler->grapple_flags & grapple_flags::FromApron) ? 3374 : 3394;
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        if (g_cur_wrestler->anim_frames_left > 0)
            break;
        // 0x800F1D10: f32 per slot, the hold distance (Revenge 0x800EB540).
        f32 dist = vec_xz_dist_angle(&g_cur_wrestler->pos, &g_cur_opponent->pos, nullptr);
        mem_wf32(0x800F1D10u + 4u * (u32)(s32)g_cur_slot, dist);
        anim = (g_cur_wrestler->grapple_flags & grapple_flags::FromApron) ? 3376 : 3396;
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        g_cur_wrestler->state_step++;
        break;
    }
    case 1:
        g_cur_wrestler->flags_hi |= flags_hi::InHold;  // 64-bit or, flags_lo | 0
        if (g_cur_opponent->state != state::RearHoldDefender) {  // 0x65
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
        if (g_cur_wrestler->grapple_flags & grapple_flags::FromApron)
            anim = 3378;
        else if (g_cur_opponent->state == state::RearHoldDefender)  // 0x65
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

// N64 0x800DBA6C: body of state 0x65, held from behind (the defender of the 0x64 / 0x65 pair; the holder
// 0x64 is g_cur_opponent).
// - Step 0: with the holder's grapple_flags 0x2000: 3375 (mode 2), slide over 4 frames to 73 in front of the
//   holder (turned by its facing), turn_step = a quarter of the facing difference, the pose moved onto
//   point_120, count_timer 0, next step and on into it. Without it: 3395 (mode 0), step 2.
// - Step 1: flags_hi 0x4; 4 frames: step_vec and turn_step applied, count_timer + 1; then next step.
// - Step 2: flags_hi 0x4; at the animation's end 3377 (holder grapple_flags 0x2000) or 3397 (mode 0), escape =
//   escape_time kind 5 (1.5 times with the holder's grapple_flags 0x2), mash_count reset, next step.
// - Step 3: flags_hi 0x800; holder no longer in 0x64: next step. Else its state_flags 0x4: flags_lo
//   0x1000000 and next step; else recover_tick breaks out (escape 0 with g_cur_far, else the holder's
//   state_flags 0x2). Without the holder's grapple_flags 0x2000 kept in bounds against it.
// - Step 4: 3379 (holder grapple_flags 0x2000), else 3399 (holder in 0x64 with state_flags 0x1) / 3401, mode 0,
//   next step and on into step 5.
// - Step 5: flags_hi 0x4, kept in bounds; at the animation's end its last frame and state 0x27.
// Revenge: state_73_rear_hold_defender_body (0x800C8A10).
void state_65_rear_hold_defender_body() {
    switch ((u16)g_cur_wrestler->state_step) {  // lhu, below 6 (jump table 0x800E9058)
    case 0:
        if (g_cur_opponent->grapple_flags & grapple_flags::FromApron) {  // the hold started from the apron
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
        if (g_cur_opponent->grapple_flags & grapple_flags::FromApron)
            anim = 3377;
        else
            anim = 3397;
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        g_cur_wrestler->escape = escape_time(g_cur_wrestler, g_cur_opponent, 5);
        if (g_cur_opponent->grapple_flags & grapple_flags::Strong) {  // a strong grapple
            Wrestler *w = g_cur_wrestler;
            w->escape = (s16)(w->escape + w->escape / 2);
        }
        mash_count(g_cur_wrestler, 0, 0);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 3:
        g_cur_wrestler->flags_hi |= flags_hi::InHold;  // the original also ORs 0 into flags_lo
        if (g_cur_opponent->state != state::RearHoldAttacker) {  // 0x64: the holder let go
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
        if (!(g_cur_opponent->grapple_flags & grapple_flags::FromApron))
            keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 2.0f, 2);
        return;
    case 4: {
        s16 anim;  // sp+62
        if (g_cur_opponent->grapple_flags & grapple_flags::FromApron)
            anim = 3379;
        else if (g_cur_opponent->state != state::RearHoldAttacker)  // 0x64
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

// N64 0x800DC4E0: the carrier of the carry pair (state 0x66): picks the opponent up, walks with it
// (carry_walk) and puts it down, drops it, or ends in one of the endings signalled in its state_flags:
// 0x02 by the carried one (reversal), 0x04 by a strike or dive that hits the carrier, 0x10 by a dive
// on the carried one.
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
            s16 anim = move_anim_id(g_cur_opponent, 1);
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
// - Animations 3405-3419 (Revenge's 4289-4305).
// - Step 2 sets flags_hi 0x800 (Revenge 0x4000, its Held bit); the 0x02 swap to states 0x4C / 0x4D counts no
//   move statistics.
// - When the mashing succeeds without g_cur_far (Revenge's stick byte 0x800FAF78) there is no Noncombatant
//   branch: always the carrier's state_flags 0x02 and the move in slot 114 (Revenge: 143).
// - Steps 3 / 5 / 6 end in state 0x27 (Revenge 0x2B).
// - Step 0: the carrier's state_flags 0x08 (escaped at the pick-up): 3419, step 6; else 3405, step 1 (mode 3).
// - Step 1: at the end 3407 (mode 1), escape = escape_time(6), mash_count(self, 0, 0), step 2.
// - Step 2: flags_hi 0x800, follows the carrier. By the carrier's state_flags: 0x01: 3409, step 3; 0x10:
//   3417 / 3415 (own flags_lo 0x800000), step 4; 0x04: 3411, step 5; 0x02: the move animation 0, states
//   0x4C / 0x4D the other way round (self takes the carrier); otherwise recover_tick: free with g_cur_far
//   set clears escape; else the carrier's state_flags 0x02 and the move in slot 114.
// - Step 4: stays in bounds; at the end opponent = third_slot, apply_damage(rec_c, rec_c, self), the frame,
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
            s16 anim = move_anim_id(w, 0);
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
        if (g_cur_far != 0) {  // g_input_far (0x800F16B1), Revenge's stick byte 0x800FAF78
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
        w->opponent = w->third_slot;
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

// N64 0x800A57D8: sets up a slide of w's point_120 to *target over `frames` frames: vec_xz_step writes the
// per-frame step into step_vec (+0x32C).
// Revenge: wrestler_slide_to (0x800A72FC). No difference found.
void wrestler_slide_to(Wrestler *w, Vec3 *target, s16 frames) {
    vec_xz_step(&w->point_120, target, frames, &w->step_vec);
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
    params[7] = (u8)(mem_u32(rec + 4) & 0x7);            // bleed_class
    params[8] = (u8)((mem_u32(rec + 4) >> 3) & 0x7);     // tko_class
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

// N64 0x800A6808: sets the statistic categories of the move just used for both sides (w->stat_category and,
// when `other` is given, other->stat_category; 58 = none) and counts each one in g_move_stats (u32 per
// slot x 58 categories x 2 words, word 0; not counted at 0xFFFFFFFF, the "not tracked" value).
// Revenge: move_stat_count (0x800A7F6C). World Tour's:
// - also takes the other wrestler, and keeps two categories (self, other);
// - category 58 picks one by w's state (10 / 12 / 14: 9; 64: 18 for both), any other nonzero category is
//   taken as w's, and only 0 maps move_num through the tables below;
// - has other values and numbers throughout, and header traits bits 0x1 / 0x2 in place of Revenge's attrs
//   bit and flags_lo test.
// - category 58: w's state 10 / 12 / 14 -> 9; state 64 -> 18 for both.
// - category != 0 (and != 58): w's category is `category`.
// - category 0: header traits bit 0x1: moves 33, 35, 38, 40, 43, 45, 48, 50, 53, 55 -> 8; without it 33 / 38 / 43
//   -> 11 / other 25. Traits bit 0x2: 0-3 -> 1, 4 -> 2, 5-6 -> 3, 118-121 -> 0; without it 0-3 -> 10 / other 24,
//   118-119 -> 0, 120-121 -> 1. Then by move_num through three jump tables (see the switch).
// - Store and count w's category, then (other non-null) other's.
void move_stat_count(Wrestler *w, Wrestler *other, s16 category) {
    s16 cat_self = 58;   // sp+6: none
    s16 cat_other = 58;  // sp+4: none
    if (category == 58) {
        switch (w->state) {
        case 10:  // 0x0A
        case 12:  // 0x0C
        case 14:  // 0x0E
            cat_self = 9;
            break;
        case 64:  // 0x40
            cat_self = 18;
            cat_other = 18;
            break;
        default:
            break;
        }
    } else if (category != 0) {
        cat_self = category;
    } else {
        // attrs: N64 address of w's move-set header; traits word at +0x1C.
        if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x1) {
            switch (w->move_num) {  // jump table 0x800E7FB0, (move_num - 33) < 23 unsigned
            case 33: case 35: case 38: case 40: case 43: case 45: case 48: case 50: case 53: case 55:
                cat_self = 8;
                break;
            default:
                break;
            }
        } else {
            switch (w->move_num) {
            case 33: case 38: case 43:
                cat_self = 11;
                cat_other = 25;
                break;
            default:
                break;
            }
        }
        if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & 0x2) {
            switch (w->move_num) {  // 0-6 by jump table 0x800E800C (negative: none)
            case 118: case 119: case 120: case 121:
                cat_self = 0;
                break;
            case 0: case 1: case 2: case 3:
                cat_self = 1;
                break;
            case 4:
                cat_self = 2;
                break;
            case 5: case 6:
                cat_self = 3;
                break;
            default:
                break;
            }
        } else {
            switch (w->move_num) {
            case 0: case 1: case 2: case 3:
                cat_self = 10;
                cat_other = 24;
                break;
            case 118: case 119:
                cat_self = 0;
                break;
            case 120: case 121:
                cat_self = 1;
                break;
            default:
                break;
            }
        }
        // Three jump tables: 0x800E81C0 (move_num 8-28), 0x800E80A4 (58-128), 0x800E8028 (154-184); every
        // other move_num keeps the category set above.
        switch (w->move_num) {
        case 8: case 13:
            cat_self = 10;
            cat_other = 24;
            break;
        case 18: case 23: case 28:
            cat_self = 11;
            cat_other = 25;
            break;
        case 58:
            cat_self = 12;
            break;
        case 61: case 62: case 63: case 64:
            cat_self = 13;
            cat_other = 26;
            break;
        case 65: case 66: case 67: case 68:
            cat_self = 14;
            cat_other = 27;
            break;
        case 69:
            cat_self = 15;
            break;
        case 78: case 79:
            cat_self = 16;
            break;
        case 80: case 81:
            cat_self = 17;
            break;
        case 83:
            cat_self = 19;
            cat_other = 28;
            break;
        case 88: case 93: case 98:
            cat_self = 20;
            cat_other = 29;
            break;
        case 103: case 104:
            cat_self = 21;
            break;
        case 105:
            cat_self = 22;
            cat_other = 39;
            break;
        case 106:
            cat_self = 23;
            cat_other = 40;
            break;
        case 122:
            cat_self = 2;
            break;
        case 123: case 124:
            cat_self = 3;
            break;
        case 125:
            cat_self = 4;
            break;
        case 126:
            cat_self = 5;
            break;
        case 128:
            cat_self = 6;
            break;
        case 154: case 155:
            cat_self = 43;
            break;
        case 156:
            cat_self = 44;
            break;
        case 157:
            cat_self = 7;
            break;
        case 158: case 159:
            cat_self = 41;
            cat_other = 31;
            break;
        case 162: case 163:
            cat_self = 42;
            cat_other = 32;
            break;
        case 166: case 167: case 168: case 169: case 170: case 171:
        case 181: case 182:
            cat_self = 45;
            break;
        case 172: case 173:
            cat_self = 46;
            break;
        case 175:
            cat_self = 47;
            break;
        case 176:
            cat_self = 49;
            break;
        case 177:
            cat_self = 48;
            break;
        case 178: case 179:
            cat_self = 50;
            break;
        case 180:
            cat_self = 51;
            break;
        case 183:
            cat_self = 12;
            break;
        case 184:
            cat_self = 15;
            break;
        default:
            break;
        }
    }
    w->stat_category = cat_self;
    if (cat_self != 58) {
        // g_move_stats[slot][category][0]: 464 bytes per slot, 8 per category; slot read with lb, not checked.
        u32 counter_addr = A_MOVE_STATS + 464u * (u32)(s32)w->slot + 8u * (u32)(s32)cat_self;
        if (mem_u32(counter_addr) < 0xFFFFFFFFu)
            mem_w32(counter_addr, mem_u32(counter_addr) + 1);
    }
    if (other == nullptr)
        return;
    other->stat_category = cat_other;
    if (cat_other != 58) {
        u32 counter_addr = A_MOVE_STATS + 464u * (u32)(s32)other->slot + 8u * (u32)(s32)cat_other;
        if (mem_u32(counter_addr) < 0xFFFFFFFFu)
            mem_w32(counter_addr, mem_u32(counter_addr) + 1);
    }
}

// N64 0x800A6F54: when w's move statistics category (+0x374) is tracked (not 58), counts one more in word 1 of
// that category in g_move_stats[w's slot], unless that word is -1 (not tracked).
// Revenge: move_use_count (0x800A837C).
void move_use_count(Wrestler *w) {
    if (w->stat_category == 58)  // none
        return;
    u32 counter = A_MOVE_STATS + 464u * (u32)(s32)w->slot + 8u * (u32)(s32)w->stat_category + 4;
    if (mem_u32(counter) != 0xFFFFFFFFu)  // sltiu -1: unsigned below 0xFFFFFFFF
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

// N64 0x800D8AB0: the body of state 0x44, the strike combo (the attacker's side).
// Revenge: state_4B_strike_exchange_attacker_body (0x800AC3A0). What differs:
// - Moves 187-189 (236-238 there); 9 hits with grapple_flags 0x1 (10 there).
// - Step 3 has no buffered-input check; the settle is anim_end_apply + state 0x27 before the flags /
//   pair_slot clear.
// - Step 4 first faces the opponent (0x800F072C), has no placement (pair_scripted_place /
//   move_pos_to_pelvis) and plays with mode 3.
// - Step 5 has no slide, and on a counter of the last hit plays the
//   opponent's animation 1 with mode 3 or 2 by its move_params[0x17]; at the end of a hit with more to come
//   it goes to step 4 with a buffered input, else 2, and clears state_flags 0x1.
// - Step 6 has no pair_slide_step.
// Kept in bounds with the opponent (2.0, joints 0xFFFFE) every frame. Per-slot s16 tables in RDRAM:
// 0x800F1CB0 the meter, 0x800F1CB8 the hits left, 0x800F1CC0 / 0x800F1CC8, 0x800F1CD0 / 0x800F1CD8,
// 0x800F1CE0 / 0x800F1CE8 the two animations of moves 187 / 188 / 189; A_DPAD_WORD[slot] is the combo
// input word.
// - Step 0: set moves 187, 188, 189 in turn and keep each one's animations 0 and 1; play 187's first (mode 3);
//   the hits left are 9 with grapple_flags 0x01, else 6 (the meter / 10 is stored first and overwritten); clear the
//   input word; step 1.
// - Step 1: at one frame left, step 2.
// - Step 2: play 188's first animation (mode 3); on into step 3.
// - Step 3: read the input (step 4 when given); at the end of the animation, the meter, the last frame, the
//   settle state (0x27), clear flags_lo 0x4000000 and pair_slot, the opponent to step 3.
// - Step 4: face the opponent; strike_combo_next_move picks the next move; with grapple_flags 0x20000 (a finishing
//   move) 189's first animation, one hit less, step 6 and the opponent step 7; else the move's animation 0 restarted,
//   one hit less, input cleared, step 5 and the opponent to step 4 with state_flags 0x02 cleared.
// - Step 5: at the hit frame (anim_player[ap::HitEnd]) tell the opponent (state_flags 0x04); if he countered (0x02) and
//   this was the last hit without grapple_flags 0x100000, his countering animation; not countered: move_use_count.
//   From 4 frames before the end read the input (state_flags 0x01). At the end,
//   with hits left, the opponent still in state
//   0x45 and no grapple_flags 0x100000, step 4 (input buffered) or 2, run again this frame; else the meter, the last
//   frame, settle (0x27), clear flags_lo 0x4000000 and pair_slot.
// - Step 6: at the end the meter, the move's animation 0 (mode 1) and state 0x4A.
void state_44_strike_exchange_attacker_body() {
    keep_in_bounds_pair(g_cur_wrestler, g_cur_opponent, 2.0f, 0x000FFFFE);
    Wrestler *w = g_cur_wrestler;
    // The step is read with lhu and checked unsigned against 7.
    switch ((u16)w->state_step) {
    case 0: {
        wrestler_start_move(g_cur_wrestler, g_cur_slot, 187);
        s16 anim = move_anim_id(g_cur_wrestler, 0);
        mem_w16(0x800F1CC0u + (u32)((s32)g_cur_slot * 2), (u16)anim);  // move 187, animation 0
        anim = move_anim_id(g_cur_wrestler, 1);
        mem_w16(A_COMBO_OPEN_DEF_ANIM + (u32)((s32)g_cur_slot * 2), (u16)anim);  // move 187, animation 1
        wrestler_start_move(g_cur_wrestler, g_cur_slot, 188);
        anim = move_anim_id(g_cur_wrestler, 0);
        mem_w16(0x800F1CD0u + (u32)((s32)g_cur_slot * 2), (u16)anim);  // move 188, animation 0
        anim = move_anim_id(g_cur_wrestler, 1);
        mem_w16(A_COMBO_STRIKE_DEF_ANIM + (u32)((s32)g_cur_slot * 2), (u16)anim);  // move 188, animation 1
        wrestler_start_move(g_cur_wrestler, g_cur_slot, 189);
        anim = move_anim_id(g_cur_wrestler, 0);
        mem_w16(0x800F1CE0u + (u32)((s32)g_cur_slot * 2), (u16)anim);  // move 189, animation 0
        anim = move_anim_id(g_cur_wrestler, 1);
        mem_w16(A_COMBO_FINISH_DEF_ANIM + (u32)((s32)g_cur_slot * 2), (u16)anim);  // move 189, animation 1
        wrestler_set_anim(g_cur_wrestler, mem_s16(0x800F1CC0u + (u32)((s32)g_cur_slot * 2)), 3);
        // The hits left (0x800F1CB8): first the meter (0x800F1CB0) / 10, then overwritten by 9 or 6.
        u32 slot_offset = (u32)((s32)g_cur_slot * 2);
        mem_w16(A_COMBO_HITS_LEFT + slot_offset, (u16)(mem_s16(A_COMBO_METER + slot_offset) / 10));
        if (g_cur_wrestler->grapple_flags & grapple_flags::FinisherMode)  // SPECIAL at the attempt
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
        if (g_cur_wrestler->grapple_flags & grapple_flags::ExchangeFinish) {  // a finishing move
            wrestler_set_anim(g_cur_wrestler, mem_s16(0x800F1CE0u + (u32)((s32)g_cur_slot * 2)), 3);
            u32 hits_at = A_COMBO_HITS_LEFT + (u32)((s32)g_cur_slot * 2);
            mem_w16(hits_at, (u16)(mem_s16(hits_at) - 1));
            g_cur_wrestler->state_step = 6;
            g_cur_opponent->state_step = 7;
            return;
        }
        {
            s16 anim = move_anim_id(g_cur_wrestler, 0);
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
                    !(g_cur_wrestler->grapple_flags & grapple_flags::ExchangeLastBlow)) {
                    s32 anim_mode;
                    // The opponent's move_params[0x17] (+0x38F, next_slot, lbu).
                    if (g_cur_opponent->move_params[0x17] == 0)
                        anim_mode = 2;
                    else
                        anim_mode = 3;
                    s16 anim = move_anim_id(g_cur_opponent, 1);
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
            !(g_cur_wrestler->grapple_flags & grapple_flags::ExchangeLastBlow)) {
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
            s16 anim = move_anim_id(g_cur_wrestler, 0);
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
//   grapple_flags 0x100000) plays the move's animation 0 (mode 0) and takes the hit; a counter on the last hit
//   sets state_flags 0x08 and plays the move's animation 0 in mode 2; both go to step 5 (no move statistics
//   or use counts, no move_params byte 0x17 test).
// - Step 5 is pair_scripted_place and falls into step 6; step 6 slides (pair_slide_step) and, when the slide
//   ends with a counter on the last hit, sets the carry-move pair (0x4C / 0x4D); otherwise clears
//   state_flags 0x02 and, at the end of the animation, either goes back to step 2 (hits left, attacker still
//   in 0x44, no grapple_flags 0x100000) or ends with the last frame and wrestler_settle_pose.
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
                (g_cur_opponent->grapple_flags & grapple_flags::ExchangeLastBlow)) {
                s16 anim = move_anim_id(g_cur_wrestler, 0);
                wrestler_restart_anim(g_cur_wrestler, anim, 0);
                apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_opponent);
            } else {
                g_cur_wrestler->state_flags |= 0x8;  // countered the last hit: carry move after the slide
                s16 anim = move_anim_id(g_cur_wrestler, 0);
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
            s16 anim = move_anim_id(g_cur_opponent, 1);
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
                !(g_cur_opponent->grapple_flags & grapple_flags::ExchangeLastBlow)) {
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
            !(g_cur_opponent->grapple_flags & grapple_flags::ExchangeLastBlow)) {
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
            s16 anim = move_anim_id(g_cur_opponent, 1);
            wrestler_set_anim(g_cur_wrestler, anim, 1);
        }
        wrestler_set_state(g_cur_wrestler, state::ChainMoveDefender);  // 0x4B
        break;
    default:
        break;
    }
}

// N64 0x800D9C10: reads the strike combo's next input.
// - Returns 0 once the winner is decided (g_match_flags 0x40).
// - With grapple_flags 0x1 (SPECIAL) and `far` set: sets grapple_flags 0x80000 (the special finish), returns 1.
// - Else with A or B pressed: stores the pressed A/B bits with the held d-pad in the per-slot input word at
//   `input_at` (an N64 address) and returns 1; else 0.
// Revenge: strike_combo_input (0x800AD218). The "match decided" test reads g_match_flags 0x40 directly (Revenge
// calls match_play_stopped).
s32 strike_combo_input(Wrestler *w, u16 held, u16 pressed, s8 far, u32 input_at) {
    if (mem_u8(A_MATCH_FLAGS) & match_flags::MatchOver)  // winner decided
        return 0;
    if ((w->grapple_flags & grapple_flags::FinisherMode) && far != 0) {  // SPECIAL
        w->grapple_flags |= grapple_flags::FinisherCalled;  // the special finish called
        return 1;
    }
    if ((pressed & (btn::A | btn::B)) == 0)
        return 0;
    mem_w16(input_at, (u16)((pressed & (btn::A | btn::B)) | (held & btn::DPad)));
    return 1;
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

// N64 0x800DA380: for the HUD: the strike combo hits left (0x800F1CB8[slot]) of the wrestler in `slot` when
// its header traits (attrs +0x1C) have bit 0 and it is in state 0x44 (the strike combo); else -1.
// Revenge: hud_combo_hits_left (0x800AD730).
s32 strike_combo_hits_left(s16 slot) {
    if ((u32)slot >= 4) WT_UNDECOMPILED("slot out of range");  // the original does not check
    if (!(mem_u32(g_wrestlers[slot].attrs + offsetof(WrestlerAttrs, traits)) & 0x1))  // header traits bit 0
        return -1;
    if (g_wrestlers[slot].state != state::StrikeExchangeAttacker)  // 0x44
        return -1;
    return mem_s16(A_COMBO_HITS_LEFT + (u32)((s32)slot * 2));  // the combo's hits left
}

}  // namespace wt
