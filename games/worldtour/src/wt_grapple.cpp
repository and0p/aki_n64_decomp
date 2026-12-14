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
// - the carried moved by what w actually moved, kept in bounds against w (1.0, 2)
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

// N64 0x800AF258: Handler of state 0x65 (held / carried, defender): a wrapper that runs the body,
// state_65_rear_lift_defender_body (0x800DBA6C).
// Revenge: state_73_rear_lift_defender (0x800A5278). No difference found.
void state_65_rear_lift_defender() {
    state_65_rear_lift_defender_body();
}

// N64 0x800AF280: Handler of state 0x66 (carry, attacker): a wrapper that runs the body,
// state_66_carry_attacker_body (0x800DC4E0).
// Revenge: state_74_carry_attacker (0x800A5294). No difference found.
void state_66_carry_attacker() {
    state_66_carry_attacker_body();
}

// N64 0x800C2A00: what a grab that reached `def` becomes. Returns 1 when the pair is set, 0 when not.
// Revenge: grapple_attempt_resolve (0x800CCE50). What differs:
// - No defender test on a hold (Revenge's flags_hi InHold / RearLift): only "lying" (flags_lo 0x10000).
// - The turnbuckle / apron-partner / dive-state catch is not gated by a noncombatant attacker test and
//   its states are set by two wrestler_set_state calls and linked here (pair_slot, opponent, pair_other,
//   flags_hi 4, flags_lo 0x02000000 / 0x06000000); the attacker must be in the ring (flags_lo 4); the
//   dive states are 0x5D-0x61 without flags_hi 4; there is no CatchInPlace context.
// - The runner catch (flags78 4) links the pair the same way (0x48 / 0x49).
// - The evade is state 0x53 at step 1 (count_timer < 3: attacker step 5, defender step 3), and a dazed
//   defender (0x29) with state_flags 4 who wins chance_roll(def, -, 15) with count_timer < 3 dodges
//   into 0x53 step 3 instead of Revenge's timed R press (both tests are skipped when either one is on
//   the apron, flags_lo 8).
// - The mutual grab (flags78 0x40000) is a defender in 0x3D step 2 with A held under 3 frames
//   (0x800F06C0[slot]), or a dazed defender (0x29) with state_flags 1 who wins chance_roll 15 with
//   count_timer < 3, instead of the timed A press; it goes through grapple_lock.
// - The test of strength (flags78 0x10000) has no attrs strength test and is reached for noncombatants
//   too; double_team_check likewise; there is no clash-in-0x3F test.
// - Floor attacker (flags_lo 0x10) on an apron defender (flags_lo 8) not already held (0x3F).
// The steps, in order:
// - From behind (relative_facing bit 8): flags78 8. A taunting defender (0x16) loses 10 spirit.
// - No grab on a lying defender (flags_lo 0x10000); the defender drops its weapon.
// - A defender on the turnbuckle (0x09 steps 4, 5, 7), the apron partner in 0x73 step 3, or a diver in
//   0x5D-0x61 (not flags_hi 4): pulled down, 0x6D / 0x6E, if the attacker is in the ring.
// - flags78 4 (runner catch): 0x48 / 0x49 unless from behind.
// - Not from behind: the evade / dodge, then the mutual grab.
// - A defender not held (0x3F) with flags_hi 4: none. A defender carrying (0x66): none.
// - Floor to apron; test of strength; double team; a defender already held: none; else grapple_lock.
s32 grapple_attempt_resolve(Wrestler *att, Wrestler *def) {
    if (relative_facing(att, def) & 8)  // def seen from behind
        att->flags78 |= flags78::Rear;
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
    if (!caught && !(def->flags_hi & flags_hi::Busy) && def->state >= 93 && def->state < 98)  // 0x5D-0x61 turnbuckle dives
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
    if (att->flags78 & flags78::Grab) {  // runner catch
        if (att->flags78 & flags78::Rear)  // from behind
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
    if (!(att->flags78 & flags78::Rear)) {  // not from behind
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
    if (!(att->flags78 & flags78::Rear)) {  // not from behind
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
                att->flags78 |= flags78::Clash;  // mutual lock-up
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
    // both in the ring, inside the defender's active window (anim_player[ap::HitStart] - 2 .. anim_player[ap::HitEnd]), both
    // with health 151 or more.
    if (def->state == state::GrappleAttempt && def->state_step == 4 && !(att->flags78 & (flags78::Grab | flags78::Rear)) &&
        !(def->flags78 & flags78::Grab) && (att->flags_lo & def->flags_lo & flags_lo::InRing) &&
        !(def->anim_frame < (s32)def->anim_player[ap::HitStart] - 2) && !((s32)def->anim_player[ap::HitEnd] < def->anim_frame) &&
        att->health >= 151 && def->health >= 151) {
        att->flags78 |= flags78::LockupStruggle;  // test of strength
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

// N64 0x800C421C: the defender's lock-up pose and place, by the attacker's flags78.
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
// - The position goes onto point_120 with flags78 0x100C8 (0x80, 0x40, 8, 0x10000).
void grapple_defender_anim(Wrestler *w, Wrestler *att) {
    s16 slot = w->slot;
    s16 att_slot = att->slot;
    u32 frames_at = A_LOCKUP_DEF_TURN_FRAMES + 2u * (u32)(s32)slot;          // s16 per slot: the defender's turn frames
    u32 facing_at = A_LOCKUP_DEF_FACING + 4u * (u32)(s32)slot;          // s32 per slot: the defender's facing to reach
    u32 att_facing_at = A_LOCKUP_ATT_FACING + 4u * (u32)(s32)att_slot;  // s32 per slot: the attacker's lock-up facing
    // ? The original's animation local (sp+90) is not set when no flag below is; 0 here.
    s16 anim = 0;
    mem_w16(frames_at, 6);
    if (att->flags78 & flags78::Lockup) {  // the plain lock-up
        anim = 2937;
        mem_w32(facing_at, (u32)angle_add(mem_s32(att_facing_at), 2048));
    }
    if (att->flags78 & flags78::Rear) {  // from behind: facing the same way as the attacker
        anim = 2941;
        mem_w32(facing_at, mem_u32(att_facing_at));
    }
    if (att->flags78 & flags78::CornerSlumped) {  // the corner
        anim = 2945;
        mem_w32(facing_at, (u32)angle_add(mem_s32(att_facing_at), 2048));
    }
    if (att->flags78 & flags78::DefenderOnApron) {  // the defender on the apron
        anim = 2949;
        mem_w32(facing_at, (u32)angle_add(mem_s32(att_facing_at), 2048));
    }
    if (att->flags78 & flags78::AttackerOnApron) {  // the attacker on the apron: slide to 82.5 in front of it
        anim = 2953;
        mem_w32(facing_at, (u32)angle_add(mem_s32(att_facing_at), 2048));
        Vec3 offset = {0.0f, 0.0f, 82.5f};  // y (sp+76) left unset by the original; point_at_offset reads x and z
        Vec3 target = {0.0f, 0.0f, 0.0f};   // x and z written by point_at_offset; y unset in the original, unread (vec_xz_step)
        point_at_offset(&att->pos, &offset, angle_add(mem_s32(facing_at), 2048), &target);
        wrestler_slide_to(w, &target, mem_s16(frames_at));
    }
    if (att->flags78 & flags78::LockupStruggle) {  // test of strength
        anim = 2958;
        mem_w32(facing_at, (u32)angle_add(mem_s32(att_facing_at), 2048));
        mem_w16(frames_at, 10);
    }
    if (att->flags78 & (flags78::Rear | flags78::AttackerOnApron | flags78::Lockup | flags78::LockupStruggle)) {
        // The position onto point_120 (x and z).
        Vec3 delta;
        vec_sub(&w->pos, &w->point_120, &delta);
        wrestler_translate(w, &delta);
    }
    if (att->flags78 & flags78::Clash)  // mutual lock-up
        anim = 2935;
    wrestler_set_anim(w, anim, 2);
    s32 turn = angle_diff(mem_s32(facing_at), w->facing);
    w->turn_step = WT_DIV(turn, (s32)mem_s16(frames_at));
}

// N64 0x800C4964: a double-team attacker's place by the receiver `o`, by the kind (flags78 0x100 / 0x200 /
// 0x400) and side (0x800): the offset and the facing go into `place` (an N64 address: the 16-byte
// per-slot record at 0x800F06E0, Vec3 offset then the s32 facing), then a 10-frame slide there from the
// receiver's point_120 along its facing, the position snapped onto point_120 and the turn per frame.
// Revenge: double_team_place (0x800CE124). The kind bits are 0x100 / 0x200 / 0x400 (Revenge 0x800 /
// 0x1000 / 0x2000), the side bit 0x800 (Revenge 0x4000), from behind 8; count_timer is cleared after
// turn_step is stored. Otherwise no difference found.
// By kind:
// - 0x100 both in front: z 80, x -50 (0x800, facing +1707) / 50 (+2389).
// - 0x200 both behind: z -80, x 50 (0x800, facing -341) / -50 (+341).
// - 0x400 one behind: x 0, z -80 (flags78 8, facing +0) / 80 (+2048).
void double_team_place(Wrestler *w, Wrestler *o, u32 place) {
    // ? The original's facing offset local (sp+44) is not set when no kind bit is; 0 here.
    s32 facing_offset = 0;
    if (w->flags78 & flags78::DoubleTeamFront) {  // both in front
        mem_wf32(place + 8, 80.0f);
        if (w->flags78 & flags78::DoubleTeamSide1) {
            mem_wf32(place, -50.0f);
            facing_offset = 1707;
        } else {
            mem_wf32(place, 50.0f);
            facing_offset = 2389;
        }
    }
    if (w->flags78 & flags78::DoubleTeamBothRear) {  // both behind
        mem_wf32(place + 8, -80.0f);
        if (w->flags78 & flags78::DoubleTeamSide1) {
            mem_wf32(place, 50.0f);
            facing_offset = -341;
        } else {
            mem_wf32(place, -50.0f);
            facing_offset = 341;
        }
    }
    if (w->flags78 & flags78::DoubleTeamOneRear) {  // one in front, one behind
        mem_wf32(place, 0.0f);
        if (w->flags78 & flags78::Rear) {  // from behind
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
    Vec3 target = {0.0f, 0.0f, 0.0f};  // sp+28: x and z written by point_at_offset; y unread by wrestler_slide_to (vec_xz_step)
    point_at_offset(&o->point_120, &offset, o->facing, &target);
    wrestler_slide_to(w, &target, 10);
    vec_sub(&w->pos, &w->point_120, &target);  // reused: the snap onto point_120
    wrestler_translate(w, &target);
    w->turn_step = angle_diff(mem_s32(place + 12), w->facing) / 10;
    w->count_timer = 0;
}

// N64 0x800C56DC: the grapple attempt (body of state_3D_grapple_attempt), by step.
// Revenge: state_44_grapple_attempt_body (0x800CEC10). What differs:
// - Steps 0-1: the cleared history is 0x800F06C0 (the A-hold count) and g_grapple_input; flags78 is 1
//   (SPECIAL_READY) from flags_lo 0x1000; on the apron (flags_lo 8) straight to step 3 (no strong grab).
// - Step 2: no taunt slide: flags_hi 0x80 is only cleared when the animation has ended; without it the
//   wrestler walks (walk_step, g_opp_dist) and turns (341, flags_lo 0x10000000 on arrival); then the held
//   d-pad, and A held counts up to 8 (then flags78 2, strong); the step moves on without flags_lo bits.
// - Step 3: no weapon release; grapple_attempt_start_anim; falls through into step 4.
// - Step 4: turn 22 unless flags78 0x2004 or past anim_player[ap::HitEnd]; grapple_attempt_target /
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
        g_cur_wrestler->flags78 = 0;
        if (g_cur_wrestler->flags_lo & flags_lo::Special)
            g_cur_wrestler->flags78 |= flags78::FinisherMode;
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
            g_cur_wrestler->flags78 |= flags78::Strong;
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
        if (!(g_cur_wrestler->flags78 & (flags78::Grab | flags78::FromApron)) &&  // not from the apron, not a runner catch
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
// g_grapple_input word (d-pad bits), `angle` the angle toward the opponent (the s32 at 0x800F072C).
// Revenge: grapple_attempt_start_anim (0x800CF1B8). What differs:
// - The apron (flags_lo 8) sets flags78 0x2000 and plays 3365 (mode 2), no apron_line_pos, no strong.
// - The runner catch tests flags_lo 0x4000 and flags86 0x120, both in the ring or both on the floor
//   (flags_lo 0x14); flags78 4; move 78, +1 with a d-pad direction held, +2 strong (flags78 2);
//   anim_style(w, 0) in mode 3, then move_stat_count(w, -, 0).
// - The reach in from the floor is inline: attacker on the floor (0x10), opponent in the ring (4),
//   |angle_diff(angle, facing)| < 1024 and the pelvis within -320 < x, z < 320 (f64): 2956.
// - Else 2933 strong / 2932 weak (no SPECIAL variants).
void grapple_attempt_start_anim(Wrestler *w, Wrestler *o, u16 input, s32 angle) {
    if (w->flags_lo & flags_lo::OnApron) {  // on the apron
        w->flags78 |= flags78::FromApron;
        wrestler_set_anim(w, 3365, 2);
        return;
    }
    // At a running opponent (flags_lo 0x4000) off the ropes or whipped (flags86 0x120), both in the
    // ring (4) or both on the floor (0x10): catch the runner.
    if ((o->flags_lo & flags_lo::Running) && (o->flags86 & (flags86::Whipped | flags86::RopeReversal)) &&
        (w->flags_lo & o->flags_lo & (flags_lo::InRing | flags_lo::OnFloor))) {
        w->flags78 |= flags78::Grab;  // catch the runner
        s16 move = 78;
        if (input & btn::DPad)
            move++;
        if (w->flags78 & flags78::Strong)
            move += 2;
        wrestler_start_move(w, w->slot, move);
        s16 anim = anim_style(w, 0);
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
    if (w->flags78 & flags78::Strong)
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

// N64 0x800D5AF0: the whip-context attacker (states 0x0C / 0x0D): the grab, a walk along the ropes
// pushing the opponent, then the throw or the stop.
// Revenge: state_0D_ropes_lockup_push_from_ring_attacker_body (0x800BE4E0). What differs:
// - The anims are 3423 (state 0x0C) / 3439, + 8 with state_flags 0x01.
// - Step 0 also calls move_stat_count(w, NULL, 58) after pair_scripted_place.
// - Step 2 has no reversal test: state_flags 0x02 always plays anim + 2 (mode 3) and goes to step 3;
//   0x04 plays anim + 4 and sets the step to 4.
// - Step 3 calls move_use_count (no generic move 83 / use count) and goes to 0x27 now.
// - Both end steps clear flags_lo 0x4000000 (64-bit flag pair) and then pair_slot.
// Steps:
// - Step 0: dir = the opponent's ring_zone (state 0x0C) or w's own; whip_ctx_steer sets state_flags 0x01;
//   the grab animation (mode 2), pair_scripted_place with no other, move_stat_count 58; next step.
// - Step 1: pair_slide_step with the opponent; at the animation's end: a quarter turn (+1024 with
//   state_flags 0x01, else -1024), anim + 2 (mode 1), step_vec along the side of the d-pad word; next.
// - Step 2: both moved by step_vec; whip_ctx_dpad 1 sets state_flags 0x02, any other nonzero 0x04;
//   whip_push_check sets 0x04; 0x02: anim + 2 (mode 3) and step 3; else 0x04: anim + 4 (mode 3), step 4.
// - Step 3 at the animation's end: end the move, apply the frame, 0x27 now; step 4: apply the frame and
//   the neutral state by pose; both then clear flags_lo 0x4000000 and pair_slot.
void state_0C_ropes_lockup_push_from_ring_attacker_body() {
    switch ((u16)g_cur_wrestler->state_step) {  // read with lhu
    case 0: {
        if (g_cur_wrestler->state == state::RopesLockupPushFromRingAttacker)  // 0x0C
            g_cur_wrestler->dir = g_cur_opponent->ring_zone;
        else
            g_cur_wrestler->dir = g_cur_wrestler->ring_zone;
        // g_grapple_input (0x800F06D0): u16 per slot, the d-pad word (Revenge's A_DPAD_WORD); slot read with lb.
        u32 dpad_word_at = A_DPAD_WORD + 2u * (u32)(s32)g_cur_slot;
        if (whip_ctx_steer(g_cur_wrestler, g_cur_opponent, dpad_word_at) != 0)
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
        move_stat_count(g_cur_wrestler, nullptr, 58);  // 58 = no statistics category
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
        s16 push_end = (s16)whip_ctx_dpad(g_cur_wrestler, g_cur_opponent, mem_u16(dpad_word_at));
        if (push_end != 0) {
            if (push_end == 1)
                g_cur_wrestler->state_flags |= 2;
            else
                g_cur_wrestler->state_flags |= 4;
        }
        if (whip_push_check(g_cur_wrestler, g_cur_opponent) != 0)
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

// N64 0x800D6418: limits the d-pad word at `dpad_at` (an N64 address: u16 per slot in g_grapple_input) to
// the two ways along side w->dir; with none of those held: away from anyone else on that side, else toward
// the middle. Returns 1 when the word does not hold the side's way for the state (the first table in
// state 0x0C, the second otherwise), else 0.
// Revenge: whip_ctx_steer (0x800BEB14). No difference found (tables at 0x800E7AB0 / 0x800E7AB8; the mask
// is a u16 local here).
// - Mask the word with the side's two ways (tables 0x800E7AB0 / 0x800E7AB8 by w->dir).
// - None held: whip_ctx_targets; none or both: by w's x / z on the side, else the way without anyone.
// - Return: state 0x0C tests the 0x800E7AB0 way, any other state the 0x800E7AB8 way.
s32 whip_ctx_steer(Wrestler *w, Wrestler *o, u32 dpad_at) {
    // 0x800E7AB0 / 0x800E7AB8: u16 per side, the d-pad bit of the first / second way along it.
    u16 mask = (u16)(mem_u16(0x800E7AB0 + 2u * (u32)(s32)w->dir) | mem_u16(0x800E7AB8 + 2u * (u32)(s32)w->dir));
    mem_w16(dpad_at, (u16)(mem_u16(dpad_at) & mask));
    if (!(mem_u16(dpad_at) & btn::DPad)) {
        u16 targets = whip_ctx_targets(w, o);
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
// Revenge: whip_ctx_targets (0x800BED3C). No difference found but the flag mask (0xC here).
u16 whip_ctx_targets(Wrestler *w, Wrestler *o) {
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
// 2 with someone (whip_ctx_targets) there.
// Revenge: whip_ctx_dpad (0x800BF018). No difference found.
s32 whip_ctx_dpad(Wrestler *w, Wrestler *o, u16 dpad) {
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
    u16 targets = whip_ctx_targets(w, o);
    if (targets & dpad)
        return 2;
    return 1;
}

// N64 0x800DC0B4: one frame of walking while holding `held` (kept `dist` in front).
// Revenge: hold_for_partner_walk (0x800C8D84). What differs:
// - The apron test is flags78 0x2000, and on the apron the function ends early: the step moves both
//   records (only when a side way is held), then wrestler_push_apart and keep_in_bounds_pair, no follow of the
//   held one by the holder's x / z change.
// - The slide is wrestler_push_apart(w, 0, held->slot, 2) (Revenge's wrestler_slide_with(w, slot, 4.0)).
// - Off the apron the order is the same as Revenge's: step, wrestler_push_apart, the held one follows by the
//   holder's x / z change, keep_in_bounds_pair, turn by A / B, holder put `dist` behind the held one.
// In order:
// - On the apron (flags78 0x2000): with one of the side's two ways (0x800E7AC0 by ring_zone & 1) held,
//   both moved at walk speed along x (even) or z (odd); wrestler_push_apart; keep_in_bounds_pair; done.
// - Else the d-pad moves the holder at walk speed in the eight directions (diagonals x sqrt(0.5));
//   wrestler_push_apart; the held one follows by the same x / z; keep_in_bounds_pair.
// - A / B turn the pair by +-34 (the context globals' facings) and g_cur_wrestler is put `dist` behind
//   g_cur_opponent by point_at_offset.
void hold_for_partner_walk(Wrestler *w, Wrestler *held, u16 buttons, f32 dist) {
    // The original leaves the step's y (+4) unset on the stack; wrestler_translate reads only x and z.
    Vec3 step = {0.0f, 0.0f, 0.0f};
    if (w->flags78 & flags78::FromApron) {  // on the apron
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
            step.x = (f32)((f64)step.x * 0.7071067811865476);  // 0x800E9070
            step.z = (f32)((f64)step.z * 0.7071067811865476);  // 0x800E9078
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

// N64 0x800A4760: keep_in_bounds for w against `other` alone: no second wrestler, no animation player, no
// points, mask 0, the given joints, apply 1. Returns keep_in_bounds's result.
// Revenge: keep_in_bounds_pair (0x800D2BAC). No difference found (the scale comes in a2 and goes to keep_in_bounds
// in a3; the joints word is the fourth argument).
u32 keep_in_bounds_pair(Wrestler *w, Wrestler *other, f32 scale, u32 joints) {
    return keep_in_bounds(w, other, nullptr, scale, nullptr, 0, 0, 0, joints, 1);
}

// N64 0x800A483C: keep_in_bounds for a wrestler following its pair, stopping on w's animation player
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
// the move's 24-byte record from the generic move file (A_GLOBAL_MOVES + 8) into move_params (+0x378).
// Revenge: wrestler_set_generic_move (0x800A7D1C). The table is file 221 loaded at 0x800F8600 with its records
// from +8 (Revenge 0x8007BD78); move_slot is stored before move_num. Otherwise no difference found.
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

// N64 0x800AAFC0: Handler of state 0x19: a run with animation 2927 (the hurdle over a downed wrestler, by the
// docs); flags86 0xE0 while it plays, then back to running (state 3) at step 2.
// - Step 0: animation 2927 (mode 1), flags86 |= 0xE0, the slot's rebound count (0x800F06D8) and count_timer
//   zeroed; on to step 1.
// - Step 1 (and step 0's frame): count_timer + 1, a run step with the held buttons; at the animation's end
//   flags86 0x80 cleared, state 3 (running) at once with state_step 2, flags_lo 0x80000 cleared.
void state_19_runner_hop_over() {
    switch (g_cur_wrestler->state_step) {
    case 0:
        wrestler_set_anim(g_cur_wrestler, 2927, 1);
        g_cur_wrestler->flags86 |= (flags86::Whipped | flags86::AfterHop | flags86::Hopping);
        // s16 per slot at 0x800F06D8: the rope rebound count (Revenge's A_REBOUND_COUNT)
        mem_w16(A_REBOUND_COUNT + 2u * (u32)(s32)g_cur_slot, 0);
        g_cur_wrestler->count_timer = 0;
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        g_cur_wrestler->count_timer++;
        run_step(g_cur_wrestler, g_cur_buttons, 1);
        if (g_cur_wrestler->anim_frames_left <= 0) {
            g_cur_wrestler->flags86 &= ~flags86::Hopping;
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
//   aim_at_side_point's angle (move 0x2000) or the side's angle (0x800E7030 by dir).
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
        wrestler_set_anim(w, anim_style(w, 0), 2);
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
        if (w->anim_frame == (s16)w->anim_player[14] && (o->flags_lo & flags_lo::MoveReversal)) {  // reversed, at the reversal frame
            wrestler_set_anim(w, anim_style(o, 1), 6);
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
            wrestler_restart_anim(w, anim_style(w, 0), 1);
        s16 speed_kind;  // sp+78
        if (w->move & move_flags::WalkAtRunSpeed)
            speed_kind = 2;
        else
            speed_kind = 0;
        Vec3 step;  // sp+48: walk_speed's out, then the step
        f32 speed = walk_speed(w, &step, speed_kind);  // sp+68
        if (w->move & move_flags::WalkToCorner) {  // to a corner
            s32 angle = aim_at_side_point(w, w->dir);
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
            wrestler_set_anim(w, anim_style(w, 2), 3);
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
//   0x0B (whip runner) with flags86 0x08, or running (flags_lo 0x4000) with flags86 0x20 and 0x08.
// - The corner angles are 0x800E7050, the side angles 0x800E7030.
// By move:
// - Without 0x2000: the side ahead (side_point's result), turned round with 0x40000 for w's dir only; returns the
//   side's angle, unturned.
// - With 0x2000 a corner: the one whose angle is nearest the facing, turned round with 0x40000, past corners
//   another wrestler blocks; both dirs set; returns aim_at_side_point's angle, turned round with 0x40000.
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
        if (other->state == state::IrishWhipRunner && (other->flags86 & flags86::ToCorner))  // 0x0B, to the corner
            blocked = (u8)(blocked | (1u << ((u32)(s32)other->dir & 31)));
        // A 64-bit test of flags_hi:flags_lo with 0:0x4000.
        if (!(other->flags_lo & flags_lo::Running))
            continue;
        if ((other->flags86 & flags86::Whipped) && (other->flags86 & flags86::ToCorner))  // whipped, to the corner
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
    s32 angle = aim_at_side_point(w, corner);  // sp+60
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

// N64 0x800D6DC4: 1 when w, pushed apart from the others (not `o`), touches a wrestler within 1024 of
// straight ahead; otherwise 0.
// Revenge: whip_push_check (0x800BF150). Calls wrestler_push_apart (Revenge's wrestler_probe_contact) with mask 0 and
// mode 0; otherwise no difference found.
s32 whip_push_check(Wrestler *w, Wrestler *o) {
    s8 contact_slot = wrestler_push_apart(w, 0, o->slot, 0);
    if (contact_slot == -1)
        return 0;
    // The original does not check the slot.
    if ((u32)contact_slot >= 4) WT_UNDECOMPILED("whip_push_check: contact slot out of range");
    s32 dist_angle[4];  // dx, distance, dz (f32 bits), the angle (s32)
    vec_xz_dist_angle(&w->point_120, &g_wrestlers[contact_slot].point_120, dist_angle);
    s32 off_ahead = abs_i(angle_diff(w->facing, dist_angle[3]));
    if (off_ahead < 1024)
        return 1;
    return 0;
}

}  // namespace wt
