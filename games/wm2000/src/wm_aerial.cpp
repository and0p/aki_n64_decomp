// wm_aerial.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_aerial.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800F4D90: state 0xB9, the attack off the top of the cage: the handler only passes the context
// block (0x801588F0) to its worker (state_B9_cage_top_dive_body, 0x800F9808).
// No Mercy: state_CF_cage_top_attack (0x8013BE70). The body is not here: it is in the worker, which takes
// the context block's address.
void state_B9_cage_top_dive() {
    state_B9_cage_top_dive_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F9808: the worker of state 0xB9 (state_B9_cage_top_dive passes the context block): the dive
// off the top of the cage (generic move 73), pose_flags 0x40 in the air.
// No Mercy: state_CF_cage_top_attack (0x8013BE70).
// - Takes the context block's address (No Mercy's handler itself).
// - Generic moves 73 / 35 (No Mercy 61 / 25), animations 6521-6523.
// - Step 1 clears place_action_flags 0xB8 and sets 0x08 and moves on with wrestler_set_step(w, -1).
// - Step 2 has no scratch_flags-gated translate difference but the hit window bytes are +0x430 / +0x431.
// - The miss has no hit_move_copy and apply_damage takes (w, w, w).
// Steps:
// - Step 0: the leap (generic move 73, 6521).
// - Step 1: at its last frame the drop (step_vec down 8, 6522, place_action_flags 0x08, a hit window open the
//   whole fall).
// - Step 2: the fall (bounds 4.0, the landing test until a hit, scratch_flags 0x01; 3 more a frame) to
//   161.5 (6523, hit window frames 1-2).
// - Step 3: the landing test, the slide (4.0, pose_flags 0x2000), bounds and the events after a hit; a miss
//   at its end costs the move's spirit and hurts w itself (generic move 35), then the settle.
void state_B9_cage_top_dive_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        w->pose_flags |= pose_flags::Airborne;  // in the air
        wrestler_set_generic_move(g_cur_wrestler, 73);  // generic move 73 (No Mercy wrestler_set_generic_move)
        wrestler_set_anim(g_cur_wrestler, 6521, 14);
        g_cur_wrestler->state_step++;
        return;
    case 1:
        w->pose_flags |= pose_flags::Airborne;  // in the air
        if (g_cur_wrestler->anim_frames_left != 1)
            return;
        g_cur_wrestler->step_vec.x = 0.0f;
        g_cur_wrestler->step_vec.z = 0.0f;
        g_cur_wrestler->step_vec.y = -8.0f;
        wrestler_set_anim(g_cur_wrestler, 6522, 9);
        g_cur_wrestler->place_action_flags &= (u16)~place_action_flags::AnyPlace;
        g_cur_wrestler->place_action_flags |= place_action_flags::InRing;  // in the ring
        g_cur_wrestler->anim_player[8] = 0;    // hit window from (No Mercy anim_player[AP_HIT_FROM])
        g_cur_wrestler->anim_player[9] = 255;  // hit window to (No Mercy anim_player[AP_HOLD_FRAME])
        wrestler_set_step(g_cur_wrestler, -1);  // -1: the next step
        return;
    case 2:
        w->pose_flags |= pose_flags::Airborne;  // in the air
        keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        // ? a2 (kind) is not set: special_move_kind gets what keep_in_bounds_self left in a2. Generic
        // move 73 maps to kind 26 there, so the value is not used when move_num is 73.
        if (!(g_cur_wrestler->scratch_flags & 0x1) && (u8)special_move_kind(g_cur_wrestler, g_cur_opponent, 0))
            g_cur_wrestler->scratch_flags |= 0x1;  // hit landed
        wrestler_translate(g_cur_wrestler, &g_cur_wrestler->step_vec);  // translate (No Mercy wrestler_translate)
        g_cur_wrestler->step_vec.y = (f32)((f64)g_cur_wrestler->step_vec.y + -3.0);
        if (!((f64)g_cur_wrestler->pos.y <= 161.5))
            return;
        g_cur_wrestler->pos.y = 161.5f;
        wrestler_set_anim(g_cur_wrestler, 6523, 9);
        g_cur_wrestler->anim_player[8] = 1;  // hit window frames 1-2
        g_cur_wrestler->anim_player[9] = 2;
        g_cur_wrestler->state_step++;
        return;
    case 3:
        // ? a2 (kind) is not set here either (whatever the caller left in a2); see step 2.
        if (!(w->scratch_flags & 0x1) && (u8)special_move_kind(w, g_cur_opponent, 0))
            g_cur_wrestler->scratch_flags |= 0x1;  // hit landed
        g_cur_wrestler->pose_flags |= pose_flags::InMove;
        wrestler_slide(g_cur_wrestler, 4.0f);
        keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->scratch_flags & 0x1) {
            move_event(ctx, 0);
            return;
        }
        if (w->anim_frames_left > 0)
            return;
        wrestler_add_spirit(w, mem_s8(w->move + 0x18));  // the move's spirit cost
        wrestler_set_generic_move(g_cur_wrestler, 35);  // generic move 35 (No Mercy wrestler_set_generic_move)
        apply_damage(g_cur_wrestler, g_cur_wrestler, g_cur_wrestler);  // the miss hurts w itself
        wrestler_settle_pose(g_cur_wrestler);  // settle (No Mercy wrestler_settle_pose)
        return;
    default:
        return;
    }
}

// N64 0x80144C7C: one frame of a dive's flight.
// No Mercy: aerial_step (0x801399B0).
// - No location / ladder-side clearing at take-off.
// - The turn writes pos (x, z) straight from point_120 instead of translating by a shift.
// - The flight steps through step_vec (No Mercy a local) with vec_xz_offset's record (distance in word 1,
//   angle in word 3), and only states 133 / 136 drop by step_vec.y.
// - The joints are read from a 16-byte-stride table at +0x9C indexed directly.
// Steps:
// - With `aim` the aim is taken at the take-off frame (+0x43A).
// - From take-off to landing (+0x43A to +0x43B), with dive_flags 0x40:
//   - first the turn (slide_frames: about point_120 toward lockup_facing),
//   - then the flight (aux_timer: toward dive_target, measured from the move's lead joint or the middle
//     of joints 17 / 9 (lead 20) or 15 / 8 (above 20), a frame's share of the distance).
// - dive_flags 0x10 stays only while the opponent lies (52, step 3) for a dive_flags 0x02 dive.
// - From the +0x430 frame (state 133) or +0x431 (others) on: place_action_flags 0x10 off, pose_flags 0x40 off, and kept
//   in bounds (4.0).
void aerial_step(Wrestler *w, Wrestler *o, s16 aim) {
    if (aim != 0 && w->anim_frame == w->anim_player[18])
        dive_aim(w, o);  // take the aim (No Mercy dive_aim)
    w->pose_flags |= pose_flags::Airborne;  // in the air
    Vec3 point;  // sp+0x10: the unturned point, then the lead point
    if (!(w->anim_frame < w->anim_player[18]) && !(w->anim_player[19] < w->anim_frame) && (w->dive_flags & dive_flags::Steered)) {
        if (w->slide_frames > 0) {
            Vec3 offset;  // sp+0x20
            point.y = w->pos.y;
            vec_sub(&w->pos, &w->point_120, &offset);  // offset = point_120 - pos
            point_at_offset(&w->pos, &offset, angle_diff(0, w->facing), &point);
            vec_sub(&point, &w->pos, &offset);  // offset = pos - point
            s32 turn = WM_DIV(angle_diff(w->lockup_facing, w->facing), (s32)w->slide_frames);
            w->facing = angle_add(w->facing, turn);
            point_at_offset(&w->point_120, &offset, w->facing, &w->pos);  // pos x / z only
            w->slide_frames = (s16)(w->slide_frames - 1);
        }
        if (w->aux_timer > 0) {
            s32 lead_joint = mem_s8(w->move + 13);
            if (lead_joint >= 20) {
                s32 joint_a, joint_b;
                if (lead_joint == 20) {
                    joint_a = 17;
                    joint_b = 9;
                } else {
                    joint_a = 15;
                    joint_b = 8;
                }
                f32 joint_b_x = wf<f32>(w, 0x9C + 16 * joint_b);
                point.x = (f32)((f64)(wf<f32>(w, 0x9C + 16 * joint_a) - joint_b_x) * 0.5 + (f64)joint_b_x);
                f32 joint_b_z = wf<f32>(w, 0xA4 + 16 * joint_b);
                point.z = (f32)((f64)(wf<f32>(w, 0xA4 + 16 * joint_a) - joint_b_z) * 0.5 + (f64)joint_b_z);
            } else {
                point.x = wf<f32>(w, 0x9C + 16 * lead_joint);
                point.z = wf<f32>(w, 0xA4 + 16 * mem_s8(w->move + 13));
            }
            // point.y is not set here (vec_xz_offset reads x / z only).
            f32 to_target[4];  // dx, xz distance, dz, then the angle as an s32
            vec_xz_offset(&point, &w->dive_target, to_target);
            s32 angle;
            std::memcpy(&angle, &to_target[3], 4);  // lw of the angle word
            vec_from_angle(angle, to_target[1] / (f32)w->aux_timer, &w->step_vec);
            wrestler_translate_xz(w, &w->step_vec);  // translate x / z
            if (w->state == state::TurnbuckleDiveMoves263And264 || w->state == state::TurnbuckleDiveMove280)
                w->pos.y = w->pos.y + w->step_vec.y;
            w->aux_timer = (s16)(w->aux_timer - 1);
        }
    }
    u8 ea_flags = w->dive_flags;
    if ((ea_flags & dive_flags::DownedTargetDive) && !(o->state == state::LyingDown && o->state_step == 3))
        w->dive_flags = ea_flags & (u8)~dive_flags::TargetKeptDown;  // dive_flags 0x10 off unless the opponent lies (52, step 3)
    u8 land_from = w->state == state::TurnbuckleDiveMoves263And264 ? w->anim_player[8] : w->anim_player[9];
    if (!(w->anim_frame < land_from)) {
        w->place_action_flags &= (u16)~place_action_flags::OnApron;
        w->pose_flags &= (u16)~pose_flags::Airborne;  // out of the air
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
    }
}

// N64 0x80144FA8: the landing test of w's special / aerial move.
// No Mercy: special_move_kind (0x80139F10).
// - The kind table differs (no 61 / 75; 73 gives 26).
// - The hit test is strike_hit_test(w, kind) (two arguments).
// - The held-opponent test is +0x58 & 0x03 and marks place_action_flags 0x200.
// - No object branch (only -1 misses) and no dive_flags 0x08 on a hit.
// Steps:
// - The hit kind by move (270 7, 268 5, 269 6, 271 / 272 8, 273 / 275 10, 274 11 (a held opponent too:
//   both marked down for the test), 278 9, 281 16, 265 / 266 12, 73 26, else `kind`) and the hit test.
// - A wrestler hit may counter (dive_counter: 0 returned), else the hit lands (dive_land_hit, 1 returned).
s32 special_move_kind(Wrestler *w, Wrestler *o, s16 kind) {
    switch (w->move_num) {
    case 271: case 272: kind = 8; break;
    case 269: kind = 6; break;
    case 270: kind = 7; break;
    case 268: kind = 5; break;
    case 265: case 266: kind = 12; break;
    case 73: kind = 26; break;
    case 273: case 275: kind = 10; break;
    case 274: kind = 11; break;
    case 278: kind = 9; break;
    case 281: kind = 16; break;
    default: break;
    }
    s8 hit_slot;
    if (kind == 11 && (o->hold_flags & hold_flags::InHold)) {
        o->place_action_flags |= place_action_flags::Down;  // down
        if ((u32)o->opponent >= 4) WM_UNDECOMPILED("special_move_kind: opponent slot");  // the original does not check
        g_wrestlers[o->opponent].place_action_flags |= place_action_flags::Down;
        hit_slot = (s8)strike_hit_test(w, 11);
        o->place_action_flags &= (u16)~place_action_flags::Down;
        if ((u32)o->opponent >= 4) WM_UNDECOMPILED("special_move_kind: opponent slot");  // the original does not check
        g_wrestlers[o->opponent].place_action_flags &= (u16)~place_action_flags::Down;
    } else {
        hit_slot = (s8)strike_hit_test(w, kind);
    }
    if (hit_slot == -1)
        return 0;
    if ((u32)hit_slot >= 4) WM_UNDECOMPILED("special_move_kind: hit slot");  // the original does not check
    Wrestler *d = &g_wrestlers[hit_slot];
    if ((u8)dive_counter(d, w))
        return 0;
    dive_land_hit(w, d);
    return 1;
}

// N64 0x801451D8: whether `d` counters w's dive.
// No Mercy: dive_counter (0x8013A1A4).
// - relative_facing takes two arguments; the counter sound is 300; no statistics call.
// - The dodge is state 115 (No Mercy 0x68), not taken in state 141 (No Mercy 0x82).
// - The catch is state 79 (No Mercy 0x4C).
// Steps:
// - Not w's partner.
// - One with w behind it (pose_flags 0x02) not in state 141 with a timed press dodges (115).
// - One blocking (79, under 3 frames in) or with a timed press, unless role_flags 0x01, catches it (79 step
//   3, the two paired).
s32 dive_counter(Wrestler *d, Wrestler *w) {
    relative_facing(w, d);
    if (w->partner == d->slot)
        return 0;
    if (d->pose_flags & pose_flags::FromBehind) {
        if (d->state == state::CarryDefender)
            return 0;
        if (!(u8)timed_press_check(d, 0, 0, 2))
            return 0;
        host_sfx_slot(d->slot, 300);  // the counter sound
        wrestler_set_state_now(d, state::DiveDodge);  // dodge (No Mercy wrestler_set_state_now)
        return 1;
    }
    if (!(d->state == state::Blocking && (s16)d->count_timer < 3) && !(u8)timed_press_check(d, 0, 0, 2))
        return 0;
    if (d->role_flags & role_flags::RingsideAlly)
        return 0;
    host_sfx_slot(d->slot, 300);  // the counter sound
    d->opponent = (s8)w->slot;
    w->pair_other = d->slot;
    w->opponent = d->slot;
    wrestler_set_state_now(d, state::Blocking);  // catch (No Mercy wrestler_set_state_now)
    d->state_step = 3;
    return 1;
}

// N64 0x80145308: w's dive lands on d.
// No Mercy: dive_land_hit (0x8013A2F0).
// - The pin / ground-hold pairs are states 71 / 75 / 77 (attacker) and 72 / 76 / 78.
// - No hit_move_copy: the move is not copied onto d, only w's landed stat is counted (stats_count_landed). No x1.25
//   damage.
// - No ladder check: a downed d (place_action_flags 0x200) gets state 110.
// - Off the apron is place_action_flags 0x10 -> 123; the carry states are 140 / 141.
// - frame_flags 0x01 tests pose_flags 0x01 for the side, and there is no frame_flags 0x10 (draped) case.
// - The knock-down at the end is state 48.
// Steps:
// - On a pin / ground-hold pair state_flags 0x10 breaks it up.
// - Otherwise d is paired with w (and targets w unless partners), drops its weapon, and w's landed stat is counted:
//   - down (place_action_flags 0x200): the hit while down (110);
//   - else strike flags 0x800, hit_flags 0x200000 from behind, 10 spirit off in a taunt (27); off the
//     apron over the ropes (123); 140 gets state_flags 0x04; 141's carrier (140) passes it on; by the frame
//     flags (0x01 hit_flags 0x04, 0x08 hit_flags 0x02) and the aftermath, else knocked down (48).
void dive_land_hit(Wrestler *w, Wrestler *d) {
    w->hits_taken = 0;
    switch (d->state) {
    case state::PinAttacker: case state::GroundHoldAttacker: case state::PinFromMoveAttacker:  // the attacker of a pair
        d->state_flags |= state_flags::BrokenUp;  // broken up
        return;
    case state::PinDefender: case state::GroundHoldDefender: case state::PinFromMoveDefender:  // the defender: its attacker
        if ((u32)d->opponent >= 4) WM_UNDECOMPILED("dive_land_hit: opponent slot");  // the original does not check
        g_wrestlers[d->opponent].state_flags |= state_flags::BrokenUp;  // broken up
        return;
    default:
        break;
    }
    d->pair_other = (s8)w->slot;
    if (w->partner != d->slot)
        d->opponent = (s8)w->slot;
    weapon_release(d);  // drop the weapon (No Mercy weapon_release)
    stats_count_landed(w);  // w's landed stat (No Mercy copies the move onto d here)
    if (d->place_action_flags & place_action_flags::Down) {  // down
        wrestler_set_state_now(d, state::HitWhileDown);  // hit while down (No Mercy wrestler_set_state_now)
        return;
    }
    d->strike_flags = strike_flags::Dive;
    d->hit_flags = 0;
    relative_facing(w, d);
    if (d->pose_flags & pose_flags::FromBehind)
        d->hit_flags |= hit_flags::FromBehind;  // from behind
    if (d->state == state::Taunt)  // taunt
        wrestler_add_spirit(d, -10);
    if (d->place_action_flags & place_action_flags::OnApron) {  // on the apron
        wrestler_set_state_free_now(d, state::KnockedOverTopRope);  // over the ropes (No Mercy wrestler_set_state_free_now)
        return;
    }
    if (d->state == state::CarryAttacker) {
        d->state_flags |= 0x4;
        return;
    }
    if (d->state == state::CarryDefender) {
        for (s16 i = 0; i < 4; i++) {
            if (g_wrestlers[i].state != state::CarryAttacker)
                continue;
            if (d->pose_flags & pose_flags::FromBehind)
                g_wrestlers[i].pose_flags |= pose_flags::FromBehind;
            else
                g_wrestlers[i].pose_flags &= (u16)~pose_flags::FromBehind;
            g_wrestlers[i].state_flags |= 0x10;
            d->opponent = (s8)i;
            d->third_slot = (s8)w->slot;
            return;
        }
        return;
    }
    if (d->frame_flags & frame_flags::CornerSlumped) {
        d->strike_flags &= ~(u32)strike_flags::Dive;
        d->hit_flags |= hit_flags::CornerKnockdown;
        if (d->pose_flags & pose_flags::FaceDown)
            d->hit_flags |= hit_flags::FromBehind;
        else
            d->hit_flags &= ~(u32)hit_flags::FromBehind;
    }
    if (d->frame_flags & frame_flags::HeldUpsideDown) {
        d->strike_flags &= ~(u32)strike_flags::Dive;
        d->hit_flags |= hit_flags::UpsideDownFall;
    }
    if ((u8)move_aftermath_check(w, w, d, 0))
        return;
    wrestler_set_state_free_now(d, state::KnockedDown);  // knocked down (No Mercy wrestler_set_state_free_now)
}

// N64 0x800EF4C4: state 0x0A, perched on the turnbuckle: the handler only passes the context block
// (0x801588F0) to its worker (0x801458C8, state_0A_turnbuckle_perch_body).
// No Mercy: state_0A_turnbuckle_perch (0x8013A9D4). The body is not here: it is in the worker, which takes
// the context block's address.
void state_0A_turnbuckle_perch() {
    state_0A_turnbuckle_perch_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F3A88: state 0x7D, the taunt on the ropes or move 268: the handler only passes the context block
// (0x801588F0) to its worker (0x80145FA0, state_7D_rope_taunt_body).
// No Mercy: state_72_rope_taunt (0x8013B0B4). The body is not here: it is in the worker, which takes the
// context block's address.
void state_7D_rope_taunt() {
    state_7D_rope_taunt_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F3AA8: states 0x7E / 0x7F, the aerial off the ropes / the corner: the handler only passes the context block
// (0x801588F0) to its worker (0x801462B0, state_7E_ropes_aerial_body).
// No Mercy: state_73_ropes_aerial (0x8013B34C). The body is not here: it is in the worker, which takes the
// context block's address.
void state_7E_ropes_aerial() {
    state_7E_ropes_aerial_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F3AC8: states 0x80-0x82, the dive from the apron: the handler only passes the context block
// (0x801588F0) to its worker (0x8014656C, state_80_apron_dive_move271_body).
// No Mercy: state_75_apron_dive (0x8013B538). The body is not here: it is in the worker, which takes the
// context block's address.
void state_80_apron_dive_move271() {
    state_80_apron_dive_move271_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F3B08: states 0x84-0x88, the dive off the turnbuckle: the handler only passes the context
// block (0x801588F0) to its worker (state_84_turnbuckle_dive_moves256_and257_body, 0x80146F78).
// No Mercy: state_79_dive (0x8013C164). The body is not here: it is in the worker, which takes the context
// block's address.
void state_84_turnbuckle_dive_moves256_and257() {
    state_84_turnbuckle_dive_moves256_and257_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x80146F78: the worker of states 0x84-0x88 (state_84_turnbuckle_dive_moves256_and257 passes the
// context block): the dive off the turnbuckle, place_action_flags 0x04 (No Mercy action_flags 0x04) throughout.
// The dive's target slot is kept in a per-slot byte table at 0x80166D70 (No Mercy's w->dive_hit).
// No Mercy: state_79_dive (0x8013C164).
// - Takes the context block's address (No Mercy's handler itself).
// - Step 0 sets the move's animation, the aim and 5924 (No Mercy 12091) both in mode 1, does not clear
//   dive_flags, and falls through into step 1.
// - Step 1 sets mode 3 and counts a stat (stats_slot_count(w, 0)).
// - Step 2 clears the slot's frame bit on entry (not in step 3 while not landed); the held-opponent test
//   is +0x58 & 0x03 and the marker place_action_flags 0x200; no object (>= 100) case; a countered dive
//   (dive_counter) stays in step 2.
// - The push-apart is inline (from +0x431 on), not aerial_push_apart; pos.y is set at the end only for
//   states 0x85 / 0x88.
// - The landed-standing hit is style 1 + stats_count_landed (No Mercy style 4).
// - The hit-while-down is wrestler_set_state_now(d, 110) with no hit_move_copy / ladder x1.25.
// - The side window is 797-1251 (No Mercy 683-1365); the landed stat is counted before the test, pin or not (No Mercy
//   only when the pin starts).
// - The move record flags are at +0x1C (No Mercy +0x20).
// - The non-dive_flags-0x02 end and step 5 inline special_move_land (spirit, generic move 35 hurting w when
//   it lies, the settle).
// - Step 4 has move_event(ctx, 0) (No Mercy 128); no move_table_break.
// - Step 6 is generic move 36 (No Mercy 26) with apply_damage(w, o, w).
// Steps:
// - Step 0: the aim (the move's animation, set for dive_aim to read its flight frames, then 5924 for the turn), then
//   on into step 1.
// - Step 1: the turn to lockup_facing (136 a frame), then the leap: the move's animation (mode 3) and a stat.
// - Step 2: clear the slot's frame bit; the landing test (kind 14 for dive_flags 0x02 dives, with a held
//   opponent and the one it is held with (its own opponent) marked 0x200 for it; 15 for states 0x87 / 0x88;
//   13 for the others with dive_counter first).
// - Steps 2-3: the push-apart (not dive_flags 0x02), the flight (aerial_step), then at its end the landing.
// - Steps 4-6: the slide, bounds; step 4 the events, step 5 the miss, step 6 the crash (generic move 36).
void state_84_turnbuckle_dive_moves256_and257_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    const u32 dive_hit = 0x80166D70 + (s32)g_cur_slot;  // s8[4]: the dive's target slot, by slot
    w->place_action_flags |= place_action_flags::Aerial;  // in the air (No Mercy action_flags 0x04)
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        dive_aim(w, o);  // take the aim (No Mercy dive_aim)
        wrestler_set_anim(w, 5924, 1);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (!(u8)wrestler_turn_toward(w, w->lockup_facing, 136, 0))
            return;
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        stats_slot_count(w, 0);
        w->state_step++;
        return;
    case 2: {
        // the slot's bit off in the frame bits (No Mercy g_frame_bits &= ~A_SLOT_BITS[slot])
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
        if (w->dive_flags & dive_flags::DownedTargetDive) {  // a dive at a downed target
            if (o->hold_flags & hold_flags::InHold) {  // ? held (No Mercy action_flags InHold)
                // mark the opponent and its own opponent down (0x200) for the test
                o->place_action_flags |= place_action_flags::Down;
                if ((u32)o->opponent >= 4) WM_UNDECOMPILED("dive: opponent's opponent slot out of range");  // the original does not check
                g_wrestlers[o->opponent].place_action_flags |= place_action_flags::Down;
                mem_w8(dive_hit, (u8)strike_hit_test(w, 14));  // landing test, kind 14 (No Mercy strike_hit_test)
                o->place_action_flags &= (u16)~place_action_flags::Down;
                g_wrestlers[o->opponent].place_action_flags &= (u16)~place_action_flags::Down;
            } else {
                mem_w8(dive_hit, (u8)strike_hit_test(w, 14));
            }
            if (mem_s8(dive_hit) == -1)
                goto flight;
            w->dive_flags |= dive_flags::Landed;  // landed
            s8 hit_slot = mem_s8(dive_hit);
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("dive: target slot out of range");  // the original does not check
            Wrestler *d = &g_wrestlers[hit_slot];
            if ((d->place_action_flags & place_action_flags::Down) || (d->hold_flags & hold_flags::InHold)) {  // down, or held
                switch (d->state) {
                case state::PinAttacker:  // pin attacker
                case state::GroundHoldAttacker:  // hold
                case state::PinFromMoveAttacker:  // pin attacker (from a move)
                    d->state_flags |= state_flags::BrokenUp;  // broken up
                    w->dive_flags |= dive_flags::BrokeUpPair;     // broke up a pair
                    break;
                case state::PinDefender:  // pin defender
                case state::GroundHoldDefender:  // held
                case state::PinFromMoveDefender:  // pin defender (from a move)
                    if ((u32)d->opponent >= 4) WM_UNDECOMPILED("dive: target's opponent slot out of range");  // the original does not check
                    g_wrestlers[d->opponent].state_flags |= state_flags::BrokenUp;  // broken up
                    w->dive_flags |= dive_flags::BrokeUpPair;                           // broke up a pair
                    break;
                default:
                    d->count_timer = (u16)(d->count_timer + 30);
                    break;
                }
            } else {
                w->dive_flags |= dive_flags::HitStanding;  // hit one standing
                dive_land_hit(w, &g_wrestlers[mem_s8(dive_hit)]);
            }
        } else if ((u32)((u16)w->state - state::TurnbuckleDiveMove279) < 2) {  // 0x87 / 0x88
            s8 hit_slot = (s8)strike_hit_test(w, 15);
            mem_w8(dive_hit, (u8)hit_slot);
            if (hit_slot == -1)
                goto flight;
            w->dive_flags |= dive_flags::Landed;  // landed
            hit_slot = mem_s8(dive_hit);
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("dive: target slot out of range");  // the original does not check
            dive_land_hit(w, &g_wrestlers[hit_slot]);
        } else {
            s8 hit_slot = (s8)strike_hit_test(w, 13);
            mem_w8(dive_hit, (u8)hit_slot);
            if (hit_slot == -1)
                goto flight;
            hit_slot = mem_s8(dive_hit);
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("dive: target slot out of range");  // the original does not check
            if ((u8)dive_counter(&g_wrestlers[hit_slot], w))
                goto flight;  // countered: stays in step 2
            w->dive_flags |= dive_flags::Landed;  // landed
            dive_land_hit(w, &g_wrestlers[mem_s8(dive_hit)]);
        }
        w->state_step++;
    }
        [[fallthrough]];
    case 3: {
    flight:
        if (!(w->dive_flags & dive_flags::DownedTargetDive)) {
            // the push-apart (No Mercy aerial_push_apart(w, 0), inline): from the +0x431 frame on, slide by
            // frames_left / (+0x42C - +0x431) x 8 + 6
            if ((s32)w->anim_player[9] < w->anim_frame) {
                f32 slide_speed = (f32)((f64)((f32)w->anim_frames_left /
                                              (f32)((s32)w->anim_player[4] - (s32)w->anim_player[9])) *
                                            8.0 +
                                        6.0);
                wrestler_slide(w, slide_speed);
                if ((u8)pose_lying(w))
                    w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
            }
        }
        aerial_step(w, o, 0);
        if (w->anim_frames_left > 0)
            return;
        if (w->state == state::TurnbuckleDiveMoves263And264 || w->state == state::TurnbuckleDiveMove280) {  // 0x85 / 0x88 only
            if (w->place_action_flags & (place_action_flags::InRing | place_action_flags::OnApron))  // in the ring or on the apron
                w->pos.y = 90.0f;
            else
                w->pos.y = 0.0f;
        }
        u8 ea_flags = w->dive_flags;
        if (!(ea_flags & dive_flags::DownedTargetDive)) {
            anim_end_apply(w);
            if (w->dive_flags & dive_flags::Landed) {  // landed
                wrestler_set_state_now(w, state::SettleAfterAnimation);  // settle (No Mercy wrestler_set_state_now)
                return;
            }
            // a miss (No Mercy special_move_land, inline)
            wrestler_add_spirit(w, mem_s8(w->move + 24));  // the move's spirit cost
            if ((u8)pose_lying_set_flags(w)) {
                wrestler_set_generic_move(w, 35);  // generic move 35 (No Mercy wrestler_set_generic_move)
                apply_damage(w, w, w);
            }
            wrestler_settle_pose(w);  // settle (No Mercy wrestler_settle_pose)
            return;
        }
        if (!(ea_flags & dive_flags::Landed)) {  // a miss
            wrestler_set_anim(w, move_anim_id(w, 3), 1);
            w->state_step = 5;
            return;
        }
        if (ea_flags & dive_flags::HitStanding) {  // hit one standing
            wrestler_set_anim(w, move_anim_id(w, 1), 1);
            stats_count_landed(w);
            w->state_step = 4;
            return;
        }
        if (ea_flags & dive_flags::TargetKeptDown) {  // set by wait_for_diver: the target gets clear
            Wrestler *d = &g_wrestlers[mem_s8(dive_hit)];  // checked in step 2
            wrestler_set_state_now(d, state::LyingDown);  // down (No Mercy wrestler_set_state_now)
            d = &g_wrestlers[mem_s8(dive_hit)];
            d->state_step = 7;
            d->opponent = g_cur_slot;
            if (!(d->pose_flags & pose_flags::FaceDown) && (mem_u32(w->move + 0x1C) & 0x10)) {  // face up, record flag 0x10
                wrestler_set_anim(w, move_anim_id(w, 2), 1);
                w->state_step = 6;
                return;
            }
            wrestler_set_anim(w, move_anim_id(w, 3), 1);
            w->state_step = 5;
            return;
        }
        if (mem_u32(w->move + 0x1C) & 0x200) {  // record flag 0x200: may go into the pin
            stats_count_landed(w);
            if (!(w->dive_flags & dive_flags::BrokeUpPair)) {  // did not break up a pair
                s8 slot = g_cur_slot;
                Wrestler *d = &g_wrestlers[mem_s8(dive_hit)];  // checked in step 2
                if (slot != d->partner)
                    d->opponent = slot;
                d->pair_other = g_cur_slot;
                s32 facing_diff = abs_i(angle_diff(w->lockup_facing, o->facing));  // No Mercy angle_diff
                if (!(w->dive_flags & dive_flags::ReachCut) && mem_s8(dive_hit) == g_cur_opp_slot &&
                    !(g_wrestlers[mem_s8(dive_hit)].pose_flags & pose_flags::FaceDown) && (u32)(facing_diff - 797) < 455) {
                    // from the side, on the opponent, face up: into the pin pair
                    wrestler_set_anim(w, move_anim_id(w, 1), 1);
                    w->place_action_flags |= place_action_flags::Busy;  // busy (No Mercy action_flags 0x01)
                    w->update_flags |= (update_flags::Updated | update_flags::PairLeader);
                    o->place_action_flags |= place_action_flags::Busy;
                    o->update_flags |= update_flags::Updated;
                    w->pair_slot = (s8)g_cur_opp_slot;
                    wrestler_set_state(w, state::PinAttacker);  // pin attacker (No Mercy wrestler_set_state)
                    wrestler_set_state(o, state::PinDefender);  // pin defender
                    w->state_step = 3;
                    o->state_step = 3;
                    return;
                }
                wrestler_set_state_now(&g_wrestlers[mem_s8(dive_hit)], state::HitWhileDown);  // hit while down
            }
            wrestler_set_anim(w, move_anim_id(w, 4), 1);
            w->state_step = 4;
            return;
        }
        wrestler_set_anim(w, move_anim_id(w, 1), 1);
        stats_count_landed(w);
        if (!(w->dive_flags & dive_flags::BrokeUpPair)) {  // did not break up a pair
            wrestler_set_state_now(&g_wrestlers[mem_s8(dive_hit)], state::HitWhileDown);  // hit while down (checked in step 2)
            s8 slot = g_cur_slot;
            Wrestler *d = &g_wrestlers[mem_s8(dive_hit)];
            if (slot != d->partner)
                d->opponent = slot;
            d->pair_other = g_cur_slot;
        }
        w->state_step = 4;
        return;
    }
    case 4: {
        f32 slide_speed = (f32)((f64)((f32)w->anim_frames_left / (f32)(s32)w->anim_player[4]) * 8.0 + 6.0);
        wrestler_slide(w, slide_speed);
        if ((u8)pose_lying(w))
            w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
        keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 0);
        return;
    }
    case 5: {
        f32 slide_speed = (f32)((f64)((f32)w->anim_frames_left / (f32)(s32)w->anim_player[4]) * 8.0 + 6.0);
        wrestler_slide(w, slide_speed);
        if ((u8)pose_lying(w))
            w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
        keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        w = g_cur_wrestler;
        // the miss (No Mercy special_move_land, inline)
        wrestler_add_spirit(w, mem_s8(w->move + 24));  // the move's spirit cost
        if ((u8)pose_lying_set_flags(w)) {
            wrestler_set_generic_move(w, 35);  // generic move 35 (No Mercy wrestler_set_generic_move)
            apply_damage(w, w, w);
        }
        wrestler_settle_pose(w);  // settle (No Mercy wrestler_settle_pose)
        return;
    }
    case 6: {
        f32 slide_speed = (f32)((f64)((f32)w->anim_frames_left / (f32)(s32)w->anim_player[4]) * 8.0 + 6.0);
        wrestler_slide(w, slide_speed);
        if ((u8)pose_lying(w))
            w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
        keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_set_generic_move(g_cur_wrestler, 36);  // generic move 36 (No Mercy wrestler_set_generic_move)
        apply_damage(g_cur_wrestler, g_cur_opponent, g_cur_wrestler);  // the crash hurts w too
        anim_end_apply(g_cur_wrestler);
        wrestler_settle_pose(g_cur_wrestler);  // settle (No Mercy wrestler_settle_pose)
        return;
    }
    default:
        return;
    }
}

// N64 0x80144658: aims a dive at `o`.
// No Mercy: dive_aim (0x80138F54). dive_flags is set to 0x40 outright (No Mercy keeps 0x08 and adds the ladder
// bit); no ladder cases (no 120 reach, no climb to 90, no dive_aim_target); the states and their minimum
// reach and place_action_flags bits are this game's (below); the aim is taken to the opponent's +0x9C table entry
// (16-byte stride) by the move's +0x10 byte (No Mercy wrestler_joint(o, aim - 1)); 273-275 / 281 clamp to
// the side angle by ring_zone (No Mercy the facing); 256 / 257 / 279 / 261 / 262 / 263 / 264 / 280 always
// clamp (no ladder exception) and the record flag 0x08 is at +0x1C (No Mercy +0x20); 73 clamps within 22
// of the back of the facing and faces about (No Mercy 75: no clamp); dive_target gets x / z only.
// - aux_timer = the flight frames (+0x43B - +0x43A + 1, at least 1), slide_frames 6, dive_flags 0x40.
// - By state the minimum reach and where it ends:
//   - 125 / 128: 0 (place_action_flags 0x20, off 0xB8; dive_flags 0x40 off).
//   - 126 / 131: 100. 127: 50. 129: 100, place_action_flags 0x20 (off 0x10). 130: 100, 0x08 (off 0x10).
//   - 132 / 134 / 135: 50, place_action_flags 0x08 (off 0x10).
//   - 133 / 136: 50, place_action_flags 0x30 (off 0x08), step_vec.y = -90 / aux_timer.
//   - 185: 50, place_action_flags 0x08 (off 0xB8).
// - The aim (vec_xz_offset's angle), clamped by move:
//   - 272: within 512 of the corner past the side (0x8014E610, 480.83 out).
//   - 269 / 278: within 227 of the side's angle (0x8014E600 by dir); 270: of 0x8014E620; faced about.
//   - 273-275 / 281: within 341 of 0x8014E600 by ring_zone.
//   - 256 / 257 / 279 (261 / 262 with dive_flags 0x02): within 455 of 0x8014E620; 263 / 280 (264 with 0x02):
//     within 1251 of 0x8014E610; faced about with the move's flag 0x08.
//   - 73: within 22 of the back of the facing; faced about.
// - The reach: the distance, at most twice the move's +0x02 scaled by the build (0x8014EF80; dive_flags 0x01
//   when cut short), at least the minimum; dive_target (x, z) = point_120 + the reach along the aim.
void dive_aim(Wrestler *w, Wrestler *o) {
    s32 frames = (s32)w->anim_player[19] - (s32)w->anim_player[18] + 1;  // flight to / from frames
    w->aux_timer = (s16)frames;
    if (frames <= 0)
        w->aux_timer = 1;
    f32 min_reach = 0.0f;
    w->slide_frames = 6;
    w->dive_flags = dive_flags::Steered;  // steered
    switch ((s16)((u16)w->state - state::RopeTaunt)) {  // lhu of the state; the table covers 125-185
    case state::TurnbuckleDiveMoves256And257 - state::RopeTaunt:  // 132
    case state::TurnbuckleDiveMoves261And262 - state::RopeTaunt:  // 134
    case state::TurnbuckleDiveMove279 - state::RopeTaunt:         // 135
        min_reach = 50.0f;
        w->place_action_flags = (u16)((w->place_action_flags & (u16)~place_action_flags::OnApron) | place_action_flags::InRing);
        break;
    case state::TurnbuckleDiveMoves263And264 - state::RopeTaunt:  // 133
    case state::TurnbuckleDiveMove280 - state::RopeTaunt:         // 136
        w->step_vec.y = (f32)(-90.0 / (f64)(f32)(s32)w->aux_timer);
        min_reach = 50.0f;
        w->place_action_flags = (u16)((w->place_action_flags & (u16)~place_action_flags::InRing) | (place_action_flags::OnApron | place_action_flags::OnFloor));
        break;
    case state::RopeTaunt - state::RopeTaunt:         // 125: rope taunt
    case state::ApronDiveMove271 - state::RopeTaunt:  // 128
        w->place_action_flags = (u16)((w->place_action_flags & (u16)~place_action_flags::AnyPlace) | place_action_flags::OnFloor);
        w->dive_flags &= (u8)~dive_flags::Steered;
        break;
    case state::ApronDiveMove272 - state::RopeTaunt:  // 129
        min_reach = 100.0f;
        w->place_action_flags = (u16)((w->place_action_flags & (u16)~place_action_flags::OnApron) | place_action_flags::OnFloor);
        break;
    case state::RopesAerial - state::RopeTaunt:          // 126: aerial off the ropes
    case state::RunningFlyingMove - state::RopeTaunt:  // 131
        min_reach = 100.0f;
        break;
    case state::AerialAttackAtDownedOpponent - state::RopeTaunt:  // 127
        min_reach = 50.0f;
        break;
    case state::ApronToRingMove - state::RopeTaunt:  // 130
        min_reach = 100.0f;
        w->place_action_flags = (u16)((w->place_action_flags & (u16)~place_action_flags::OnApron) | place_action_flags::InRing);
        break;
    case state::CageTopDive - state::RopeTaunt:  // 185
        min_reach = 50.0f;
        w->place_action_flags = (u16)((w->place_action_flags & (u16)~place_action_flags::AnyPlace) | place_action_flags::InRing);
        break;
    default:
        break;
    }
    // ? the move's +0x10 byte indexes a 16-byte-stride table at the opponent's +0x9C (the joints; No Mercy
    // wrestler_joint(o, aim - 1)); the original does not check it.
    f32 to_target[4];  // dx, xz distance, dz, then the angle as an s32 (vec_xz_offset's record, sp+0x10)
    vec_xz_offset(&w->point_120, (const Vec3 *)((u8 *)o + 0x9C + 16 * (s32)mem_s8(w->move + 0x10)), to_target);
    s32 aim;
    std::memcpy(&aim, &to_target[3], 4);  // lw of the angle word
    s32 base_angle;
    s32 diff;
    switch (w->move_num) {
    case 272: {
        // the corner past the side (counter-clockwise: the one before)
        s16 side = (w->pose_flags & pose_flags::CounterClockwise) ? (s16)(((u16)w->ring_zone - 1) & 3) : (s16)w->ring_zone;
        Vec3 corner;  // sp+0x20
        vec_from_angle(mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)side), 0x1.e0d526p+8f, &corner);  // 480.83261 (0x43F06A93)  // corner angles
        f32 to_corner[4];  // sp+0x30
        vec_xz_offset(&w->point_120, &corner, to_corner);
        s32 corner_angle;
        std::memcpy(&corner_angle, &to_corner[3], 4);
        diff = angle_diff(corner_angle, aim);  // angle_diff
        if (w->pose_flags & pose_flags::CounterClockwise) {
            if (diff > 0)
                aim = corner_angle;
            else if (diff < -512)
                aim = angle_add(corner_angle, 512);  // angle_add
        } else {
            if (diff < 0)
                aim = corner_angle;
            else if (!(diff < 513))
                aim = angle_add(corner_angle, -512);
        }
        w->lockup_facing = aim;
        break;
    }
    case 269:
    case 278:
        base_angle = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->dir);  // the sides' angles (No Mercy A_SIDE_IN_ANGLES)
        goto clamp_227;
    case 270:
        base_angle = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir);  // the corners' in angles (No Mercy A_CORNER_IN_ANGLES)
    clamp_227:
        diff = angle_diff(base_angle, aim);
        if (!(abs_i(diff) < 228))
            aim = angle_add(base_angle, diff >= 0 ? -227 : 227);
        w->lockup_facing = angle_add(aim, 2048);  // faced about
        break;
    case 273:
    case 274:
    case 275:
    case 281:
        base_angle = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)w->ring_zone);  // the side's angle by ring_zone
        diff = angle_diff(base_angle, aim);
        if (!(abs_i(diff) < 342))
            aim = angle_add(base_angle, diff >= 0 ? -341 : 341);
        w->lockup_facing = aim;
        break;
    case 261:
    case 262:
        w->dive_flags |= dive_flags::DownedTargetDive;  // a dive at a downed target
        [[fallthrough]];
    case 256:
    case 257:
    case 279:
        base_angle = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir);
        diff = angle_diff(base_angle, aim);
        if (!(abs_i(diff) < 456))
            aim = angle_add(base_angle, diff >= 0 ? -455 : 455);
        w->lockup_facing = aim;
        if (mem_u32(w->move + 0x1C) & 0x8)
            w->lockup_facing = angle_add(aim, 2048);
        break;
    case 264:
        w->dive_flags |= dive_flags::DownedTargetDive;  // a dive at a downed target
        [[fallthrough]];
    case 263:
    case 280:
        base_angle = mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)w->dir);  // the corners' out angles (No Mercy A_CORNER_OUT_ANGLES)
        diff = angle_diff(base_angle, aim);
        if (!(abs_i(diff) < 1252))
            aim = angle_add(base_angle, diff >= 0 ? -1251 : 1251);
        w->lockup_facing = aim;
        if (mem_u32(w->move + 0x1C) & 0x8)
            w->lockup_facing = angle_add(aim, 2048);
        break;
    case 73:
        base_angle = angle_add(w->facing, 2048);  // the back of the facing
        diff = angle_diff(base_angle, aim);
        if (!(abs_i(diff) < 23))
            aim = angle_add(base_angle, diff >= 0 ? -22 : 22);
        w->lockup_facing = angle_add(aim, 2048);
        break;
    default:
        break;
    }
    // the reach: twice the move's +0x02 by the build's scale (0x8014EF80, f32 by attrs +0x14)
    f64 doubled_reach = (f64)mem_s16(w->move + 2);
    doubled_reach = doubled_reach + doubled_reach;
    f32 reach = (f32)(doubled_reach * (f64)mem_f32(A_BUILD_SCALES + 4u * (u32)(s32)mem_s8(w->attrs + offsetof(WrestlerAttrs, dive_reach))));
    if (reach <= to_target[1]) {
        to_target[1] = reach;
        w->dive_flags |= dive_flags::ReachCut;  // cut short
    }
    if (to_target[1] <= min_reach)
        to_target[1] = min_reach;
    // vec_from_angle writes x / z over the record's words 0 / 2 (sp+0x10); y (the distance word) is left alone
    Vec3 along_aim;
    along_aim.x = to_target[0];
    along_aim.y = to_target[1];
    along_aim.z = to_target[2];
    vec_from_angle(aim, to_target[1], &along_aim);
    w->dive_target.x = w->point_120.x + along_aim.x;
    w->dive_target.z = w->point_120.z + along_aim.z;
}

// N64 0x801458C8: the worker of state 0x0A (state_0A_turnbuckle_perch passes the context block): up on the
// turnbuckle.
// No Mercy: state_0A_turnbuckle_perch (0x8013A9D4). Takes the context block's address; animations 5917+ /
// 5922-5931 (No Mercy 12084+ / 12089-12098); the climb kind's trait bit is trait PerchJump (No Mercy
// +0x34 0x1000000) and the record flag +0x1C 0x08; the downed test is place_action_flags 0x200 and the escape time the
// +0x42C byte; the tag is tag_try_partner(w, buttons) with L / C-up; no end_flags test; the rules test is
// rules 0x404 or match type 0x20000 with the opponent's place_action_flags 0xB0 and role_flags 0x08; the taunt counts a
// stat (stats_slot_count(w, 0)) and moves meter_flags 0x02 to 0x04 (No Mercy spirit_update); step 4 sets
// place_action_flags 0x44 before the +0x436 frame; step 5 is event 71 (No Mercy 74); the taunt's end is
// apply_damage(w, w, o) (No Mercy hit_move_copy / spirit_exchange), and stats_count_landed counts it.
// - Step 0 (weapon dropped, scratch_flags 0x01):
//   - on the apron the climb onto the turnbuckle (5926, or 5927 to the left when pose_flags 0x04 is clear;
//     5928 / 5929 with pose_flags 0x1000, cleared either way; aux_timer 4 / 5), step 2;
//   - from the ring the move's climb (5917 + climb kind) with the slide, a downed opponent getting the
//     +0x42C frames as escape time, step 1.
// - Steps 1-2: R sets scratch_flags 0x02, the stick_pushed word 0x04.
// - Step 1: the slide; then step 2 (or 5 when scratch_flags 0x01 is clear).
// - Step 2: at its end the facing by climb kind (0x8014E610, or 0x8014E620 from 2), the perch 5925, place_action_flags
//   0x01, step 3.
// - Step 3 (act_flags 0x02, place_action_flags 0x44, pose_flags 0x100), the perch:
//   - 0x04 within 150 frames taunts (move 233, step 6);
//   - L / C-up for an illegal man: the tag, or the way back (apron_partner_start);
//   - it waits only while A / B / C-down is held, up to 150 frames; with none held it goes on at once;
//   - it gets down (5923 / 5922 / 5931 / 5930 by climb kind, step 4) when told to, unable to act with the
//     opponent in the ring, or under the rules with the opponent out of the ring;
//   - otherwise the dive by climb_check (states 132-136), none also getting down.
// - Step 4: the climb down and events. Step 5: event 71.
// - Step 6: the taunt (act_flags 0x08, object_spawn_for_move, R gets down), at its end misc_flags 0x80, the
//   damage, back to the perch.
void state_0A_turnbuckle_perch_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08, loaded once
    tag_reach_flags_update(w);
    switch (w->state_step) {
    case 0: {
        weapon_release(w);  // No Mercy weapon_release(w, 0)
        if (w->place_action_flags & place_action_flags::OnApron) {  // on the apron
            w->scratch_flags |= 0x1;
            s32 climb_kind;
            s32 anim;
            if (w->pose_flags & pose_flags::CounterClockwise) {
                climb_kind = 4;
                anim = (w->pose_flags & pose_flags::RunningClimb) ? 5928 : 5926;
            } else {
                climb_kind = 5;
                anim = (w->pose_flags & pose_flags::RunningClimb) ? 5929 : 5927;
            }
            w->aux_timer = (s16)climb_kind;
            w->pose_flags &= (u16)~pose_flags::RunningClimb;
            wrestler_set_anim(w, (s16)anim, 3);
            w->state_step = 2;
            return;
        }
        w->scratch_flags |= 0x1;
        wrestler_start_move(w, g_cur_slot, w->move_num);  // start the move (No Mercy wrestler_start_move)
        s32 climb_kind = (mem_u32(w->move + 0x1C) & 0x8) ? 0 : 2;
        if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::PerchJump)
            climb_kind |= 1;
        w->aux_timer = (s16)climb_kind;
        wrestler_set_anim(w, climb_kind + 5917, 2);
        if (g_cur_opponent->place_action_flags & place_action_flags::Down)  // down
            g_cur_opponent->escape = (s16)((u16)g_cur_opponent->escape + w->anim_player[4]);  // the animation's frames
        pair_scripted_place(w, nullptr, 0);
        w->state_step++;
    }
        [[fallthrough]];
    case 1:
        if (g_cur_pressed & btn::R)
            w->scratch_flags |= 0x2;  // get down
        if ((s16)g_cur_stick_pushed != 0)
            w->scratch_flags |= 0x4;  // taunt
        if (!(u8)pair_slide_step(w, nullptr))
            return;
        w->state_step = (w->scratch_flags & 0x1) ? (s16)(w->state_step + 1) : 5;
        return;
    case 2: {
        w->act_flags |= act_flags::Climbing;
        if (g_cur_pressed & btn::R)
            w->scratch_flags |= 0x2;
        if ((s16)g_cur_stick_pushed != 0)
            w->scratch_flags |= 0x4;
        if (w->anim_frames_left > 0)
            return;
        s32 climb_kind = w->aux_timer;
        if (climb_kind >= 0) {
            if (climb_kind < 2)
                w->facing = mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)w->dir);  // corner out angles
            else if (climb_kind < 6)
                w->facing = mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir);  // corner in angles
        }
        wrestler_set_anim(w, 5925, 1);  // the perch
        w->count_timer = 0;
        w->place_action_flags |= place_action_flags::Busy;
        w->state_step++;
        return;
    }
    case 3: {
        w->act_flags |= act_flags::Perched;
        w->place_action_flags |= (place_action_flags::Aerial | place_action_flags::AtCornerPost);
        w->pose_flags |= pose_flags::HeadLook;
        if ((u8)match_play_stopped())  // No Mercy match_play_stopped
            w->scratch_flags |= 0x2;
        if (g_cur_pressed & btn::R)
            w->scratch_flags |= 0x2;
        if ((s16)g_cur_stick_pushed != 0)
            w->scratch_flags |= 0x4;
        u16 requests = w->scratch_flags;
        if (!(requests & 0x2)) {
            if ((requests & 0x4) && (s16)w->count_timer < 150) {
                w->scratch_flags = requests & 0xFFFB;
                wrestler_start_move(w, g_cur_slot, 233);  // the taunt move
                wrestler_set_anim(w, move_anim_id(w, 0), 1);
                stats_slot_count(w, 0);
                if (w->meter_flags & meter_flags::Special)
                    w->meter_flags = (u8)((w->meter_flags & (u8)~meter_flags::Special) | meter_flags::FinisherMode);
                w->misc_flags &= (u16)~misc_flags::TauntDone;
                taunt_hold_opponent(ctx);
                w->state_step = 6;
                return;
            }
            if ((g_cur_pressed & (btn::L | btn::CUp)) && !(w->role_flags & role_flags::Legal)) {  // an illegal man
                if ((u8)tag_try_partner(w, g_cur_buttons))  // the tag
                    return;
                if ((u8)apron_partner_start(w))
                    return;
            }
            if (g_cur_buttons & (btn::A | btn::B | btn::CDown)) {
                w->count_timer = (u16)(w->count_timer + 1);
                if ((s16)w->count_timer < 150)
                    return;
            }
        }
        if (!(u8)wrestler_may_act(w) && (g_cur_opponent->place_action_flags & place_action_flags::InRing))
            w->scratch_flags |= 0x2;
        if (((g_match_rules & (match_rules::InRingOnly | match_rules::OverTheTop)) || (g_match_type & match_type::Cage)) &&
            (g_cur_opponent->place_action_flags & (place_action_flags::OnApron | place_action_flags::OnFloor | place_action_flags::CageWall)) &&
            (w->role_flags & role_flags::Legal))
            w->scratch_flags |= 0x2;
        if (w->scratch_flags & 0x2) {
            s16 anim;
            switch (w->aux_timer) {
            case 0: case 1: anim = 5923; break;
            case 2: case 3: anim = 5922; break;
            case 4: anim = 5931; break;
            case 5: anim = 5930; break;
            default:
                // ? out of range the original (beql past the table at 0x80153B98) passes s2 as the caller left
                // it. Only step 0 writes aux_timer here (0-5).
                WM_UNDECOMPILED("state_0A_turnbuckle_perch_body: getting down with an out-of-range aux_timer");
            }
            wrestler_set_anim(w, anim, 1);
            w->state_step++;
            return;
        }
        s32 move_id = climb_check(w, g_cur_opponent);
        if ((s16)move_id == 0) {
            w->scratch_flags |= 0x2;
            return;
        }
        wrestler_start_move(w, g_cur_slot, (s16)move_id);
        s16 new_state;
        switch ((s16)((s16)move_id - 256)) {
        case 0: case 1: new_state = state::TurnbuckleDiveMoves256And257; break;    // 256 / 257
        case 5: case 6: new_state = state::TurnbuckleDiveMoves261And262; break;    // 261 / 262
        case 7: case 8: new_state = state::TurnbuckleDiveMoves263And264; break;    // 263 / 264
        case 23: new_state = state::TurnbuckleDiveMove279; break;                  // 279
        case 24: new_state = state::TurnbuckleDiveMove280; break;                  // 280
        default:
            // ? the original passes s3 as the caller left it (no table entry sets it).
            WM_UNDECOMPILED("state_0A_turnbuckle_perch_body: a dive of no state");
        }
        wrestler_set_state_now(w, new_state);  // No Mercy wrestler_set_state_now
        return;
    }
    case 4:
        w->act_flags |= act_flags::ClimbingDown;
        if (w->anim_frame < w->anim_player[14])
            w->place_action_flags |= (place_action_flags::Aerial | place_action_flags::AtCornerPost);
        move_event(ctx, 0);
        return;
    case 5:
        move_event(ctx, 71);
        return;
    case 6:
        w->act_flags |= act_flags::Taunting;
        w->place_action_flags |= (place_action_flags::Aerial | place_action_flags::AtCornerPost);
        w->count_timer = (u16)(w->count_timer + 1);
        object_spawn_for_move(w, nullptr, 1);
        if (g_cur_pressed & btn::R)
            w->scratch_flags |= 0x2;
        if (w->anim_frames_left > 0)
            return;
        w->misc_flags |= misc_flags::TauntDone;
        apply_damage(w, w, g_cur_opponent);
        wrestler_set_anim(w, 5925, 1);
        stats_count_landed(w);
        w->state_step = 3;
        return;
    default:
        return;
    }
}

// N64 0x80145FA0: the worker of state 0x7D (state_7D_rope_taunt passes the context block): up on the ropes.
// No Mercy: state_72_rope_taunt (0x8013B0B4). Takes the context block's address; attrs +0x34 0x1000 (No
// Mercy +0x38); 5936 / 5937 (No Mercy 12103 / 12104); dive_flags is not cleared; the taunt has no bounds set
// up (step 5 is only event 72, No Mercy 0x4B); step 2 counts a stat; step 3 clears the slot's frame bit
// every frame before the landing test; the push-apart is inline (from +0x431 on, not aerial_push_apart);
// knock-off is wrestlers_knock_off_apron(w, 1, 1024); the end: still in step 3 (missed) the spirit, generic move 35
// hurting w when it lies and the settle (No Mercy special_move_land), else state 51 (No Mercy 48 on a
// landed dive_flags test).
// - Step 0: 5936 with attrs +0x34 0x1000, else anim_pick(ctx, 0, 0); the slide into place.
// - Step 1: the slide; then the springboard (step 2) or 5937 and step 5.
// - Step 2: at its end move 268 and its animation, step 3.
// - Steps 3-4: the landing test (step 3), the push-apart, the flight (aerial_step), knock-off, and the end.
// - Step 5: event 72.
void state_7D_rope_taunt_body(u32 ctx) {
    switch (g_cur_wrestler->state_step) {  // ctx +0x08
    case 0: {
        s16 anim = 5936;
        if (!(mem_u32(g_cur_wrestler->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x1000))
            anim = anim_pick(ctx, 0, 0);
        wrestler_set_anim(g_cur_wrestler, anim, 2);
        pair_scripted_place(g_cur_wrestler, nullptr, 0);
        g_cur_wrestler->state_step++;
    }
        [[fallthrough]];
    case 1: {
        if (!(u8)pair_slide_step(g_cur_wrestler, nullptr))
            return;
        Wrestler *w = g_cur_wrestler;
        if (mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x1000) {
            w->state_step++;
            return;
        }
        wrestler_set_anim(w, 5937, 2);
        g_cur_wrestler->state_step = 5;
        return;
    }
    case 2:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        wrestler_start_move(g_cur_wrestler, g_cur_slot, 268);  // the springboard move
        wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_wrestler, 0), 1);
        stats_slot_count(g_cur_wrestler, 0);
        g_cur_wrestler->state_step++;
        return;
    case 3:
        // the slot's bit off in the frame bits (No Mercy g_frame_bits &= ~A_SLOT_BITS[slot])
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
        // ? a2 (kind) is not set: special_move_kind gets what the caller left in a2. Move 268 maps to kind 5
        // there, so the value is not used.
        if ((u8)special_move_kind(g_cur_wrestler, g_cur_opponent, 0))
            g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 4: {
        Wrestler *w = g_cur_wrestler;
        // the push-apart (inline): from the +0x431 frame on, a push shrinking with the frames left
        s32 sliding = 0;
        f32 scale = 0.0f;  // ? f20, left unset in the original when not sliding (not used then)
        if (w->anim_player[9] < w->anim_frame) {
            f32 share = (f32)w->anim_frames_left / (f32)((s32)w->anim_player[4] - (s32)w->anim_player[9]);
            scale = (f32)((f64)share * 8.0 + 6.0);
            sliding = 1;
        }
        if (sliding) {
            wrestler_slide(w, scale);
            if ((u8)pose_lying(w))
                w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
        }
        aerial_step(g_cur_wrestler, g_cur_opponent, 1);
        wrestlers_knock_off_apron(g_cur_wrestler, place_action_flags::Busy, hit_flags::OffApron);  // knock-off (No Mercy wrestlers_knock_off_apron)
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        w = g_cur_wrestler;
        if (w->state_step == 3) {  // missed (No Mercy special_move_land, inlined)
            wrestler_add_spirit(w, mem_s8(w->move + 24));  // the move's spirit cost
            if ((u8)pose_lying_set_flags(w)) {
                wrestler_set_generic_move(w, 35);  // generic move 35 (No Mercy wrestler_set_generic_move)
                apply_damage(w, w, w);
            }
            wrestler_settle_pose(w);  // settle (No Mercy wrestler_settle_pose)
            return;
        }
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // settle state (No Mercy wrestler_set_state_now)
        return;
    }
    case 5:
        move_event(ctx, 72);
        return;
    default:
        return;
    }
}

// N64 0x801462B0: the worker of states 0x7E / 0x7F (state_7E_ropes_aerial passes the context block): an aerial
// at a downed opponent in the ring, off the ropes (0x7E, move 269) or the corner (0x7F, 270).
// No Mercy: state_73_ropes_aerial (0x8013B34C). Takes the context block's address; dive_flags is not cleared;
// step 0 counts a stat (stats_slot_count(w, 0)); the downed test is place_action_flags 0x200 and the escape time is a
// third of the +0x430 byte (No Mercy half of anim_player[8]); step 2 clears the slot's frame bit every frame
// before the landing test and falls into step 3; apron_aerial_tail is inline: the push-apart (from
// +0x431 on), aerial_step, no knock-off, and at the end (still step 2: missed) the spirit, generic move 35
// when lying and the settle, else state 51.
// - Step 0: the move (269 in state 126, else 270), its animation (mode 3), a stat, the slide into place.
// - Step 1: the slide.
// - Step 2: the landing test (on to step 3); steps 2-3 the push-apart, the flight and the end.
void state_7E_ropes_aerial_body(u32 ctx) {
    switch (g_cur_wrestler->state_step) {  // ctx +0x08
    case 0: {
        wrestler_start_move(g_cur_wrestler, g_cur_slot, g_cur_wrestler->state == state::RopesAerial ? 269 : 270);
        wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_wrestler, 0), 3);
        stats_slot_count(g_cur_wrestler, 0);
        Wrestler *o = g_cur_opponent;  // ctx +0x0C
        if (o->place_action_flags & place_action_flags::Down)  // down
            o->escape = (s16)((u16)o->escape + (u8)(g_cur_wrestler->anim_player[8] / 3));
        pair_scripted_place(g_cur_wrestler, nullptr, 0);
        g_cur_wrestler->state_step++;
        return;
    }
    case 1:
        if (!(u8)pair_slide_step(g_cur_wrestler, nullptr))
            return;
        g_cur_wrestler->state_step++;
        return;
    case 2:
        // the slot's bit off in the frame bits (No Mercy g_frame_bits &= ~A_SLOT_BITS[slot])
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
        // ? a2 (kind) is not set: special_move_kind gets what the caller left in a2. Moves 269 / 270 map to
        // kinds 6 / 7 there, so the value is not used.
        if ((u8)special_move_kind(g_cur_wrestler, g_cur_opponent, 0))
            g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 3: {
        Wrestler *w = g_cur_wrestler;
        // the push-apart (inline): from the +0x431 frame on, a push shrinking with the frames left
        s32 sliding = 0;
        f32 scale = 0.0f;  // ? f20, left unset in the original when not sliding (not used then)
        if (w->anim_player[9] < w->anim_frame) {
            f32 share = (f32)w->anim_frames_left / (f32)((s32)w->anim_player[4] - (s32)w->anim_player[9]);
            scale = (f32)((f64)share * 8.0 + 6.0);
            sliding = 1;
        }
        if (sliding) {
            wrestler_slide(w, scale);
            if ((u8)pose_lying(w))
                w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
        }
        aerial_step(g_cur_wrestler, g_cur_opponent, 1);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        w = g_cur_wrestler;
        if (w->state_step == 2) {  // missed (No Mercy special_move_land, inlined)
            wrestler_add_spirit(w, mem_s8(w->move + 24));  // the move's spirit cost
            if ((u8)pose_lying_set_flags(w)) {
                wrestler_set_generic_move(w, 35);  // generic move 35 (No Mercy wrestler_set_generic_move)
                apply_damage(w, w, w);
            }
            wrestler_settle_pose(w);  // settle (No Mercy wrestler_settle_pose)
            return;
        }
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // settle state (No Mercy wrestler_set_state_now)
        return;
    }
    default:
        return;
    }
}

// N64 0x8014656C: the worker of states 0x80-0x82 (state_80_apron_dive_move271 passes the context block): the dive
// from the apron.
// No Mercy: state_75_apron_dive (0x8013B538), and for 0x82 state_77_apron_to_ring_move (0x8013B704). No dive_flags
// clear and no generic-move state; the frame bit is cleared in step 1 only, before the test; no landed stat.
// - Step 0: starts the move by state (0x80 move 271, 0x81 move 272, 0x82 the move in move_num), its
//   animation (mode 3), counts a stat (stats_slot_count), step 1.
// - Step 1: the slot's frame bit off, the landing test (special_move_kind; step 2 on a hit), on into step 2.
// - Steps 1-2 fly: the inline push-apart (from the +0x431 frame on), aerial_step(w, o, 1) aimed.
// - At the end a miss (still step 1) costs the move's spirit and may hurt w itself; a hit settles (51).
void state_80_apron_dive_move271_body(u32 ctx) {
    (void)ctx;  // the context block at 0x801588F0: slot +0x00, self +0x08, opponent +0x0C
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        // ? any other state leaves a2 (the move) as the caller left it; 0 here
        s16 move_id = 0;
        if (w->state == state::ApronDiveMove272)        // 0x81
            move_id = 272;
        else if (w->state == state::ApronToRingMove)   // 0x82: the move in move_num
            move_id = w->move_num;
        else if (w->state == state::ApronDiveMove271)   // 0x80
            move_id = 271;
        wrestler_start_move(g_cur_wrestler, g_cur_slot, move_id);  // start the move (No Mercy wrestler_start_move)
        wrestler_set_anim(g_cur_wrestler, move_anim_id(g_cur_wrestler, 0), 3);
        stats_slot_count(g_cur_wrestler, 0);
        g_cur_wrestler->state_step++;
        return;
    }
    case 1:
        // the slot's bit off in the frame bits (No Mercy g_frame_bits &= ~A_SLOT_BITS[slot])
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
        // ? a2 (kind) is not set: special_move_kind gets what the caller left in a2. Moves 271 / 272 map
        // to kind 8 there, so the value is not used for them.
        if ((u8)special_move_kind(g_cur_wrestler, g_cur_opponent, 0))
            g_cur_wrestler->state_step++;  // a hit
        [[fallthrough]];
    case 2: {
        w = g_cur_wrestler;
        // the push-apart (No Mercy aerial_push_apart(w, 0), inline): from the +0x431 frame on, slide by
        // frames_left / (+0x42C - +0x431) x 8 + 6
        if ((s32)w->anim_player[9] < w->anim_frame) {
            f32 scale = (f32)((f64)((f32)w->anim_frames_left /
                                    (f32)((s32)w->anim_player[4] - (s32)w->anim_player[9])) *
                                  8.0 +
                              6.0);
            wrestler_slide(w, scale);
            if ((u8)pose_lying(w))
                w->pose_flags |= (pose_flags::InMove | pose_flags::Sliding);
        }
        aerial_step(g_cur_wrestler, g_cur_opponent, 1);
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        anim_end_apply(g_cur_wrestler);
        w = g_cur_wrestler;
        if (w->state_step == 1) {
            // a miss (No Mercy special_move_land, inline)
            wrestler_add_spirit(w, mem_s8(w->move + 24));  // the move's spirit cost
            if ((u8)pose_lying_set_flags(w)) {
                wrestler_set_generic_move(w, 35);  // generic move 35 (No Mercy wrestler_set_generic_move)
                apply_damage(w, w, w);
            }
            wrestler_settle_pose(w);  // settle (No Mercy wrestler_settle_pose)
        } else {
            wrestler_set_state_now(g_cur_wrestler, state::SettleAfterAnimation);  // settle (No Mercy wrestler_set_state_now)
        }
        return;
    }
    default:
        return;
    }
}
}  // namespace wm2000
