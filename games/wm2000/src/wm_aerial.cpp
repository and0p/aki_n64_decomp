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
// off the top of the cage (generic move 73), flags8a 0x40 in the air.
// No Mercy: state_CF_cage_top_attack (0x8013BE70).
// - Takes the context block's address (No Mercy's handler itself).
// - Generic moves 73 / 35 (No Mercy 61 / 25), animations 6521-6523.
// - Step 1 clears flags40 0xB8 and sets 0x08 and moves on with wrestler_set_step(w, -1).
// - Step 2 has no state_counter-gated translate difference but the hit window bytes are +0x430 / +0x431.
// - The miss has no hit_move_copy and apply_damage takes (w, w, w).
// Steps:
// - Step 0: the leap (generic move 73, 6521).
// - Step 1: at its last frame the drop (step_vec down 8, 6522, flags40 0x08, a hit window open the
//   whole fall).
// - Step 2: the fall (bounds 4.0, the landing test until a hit, state_counter 0x01; 3 more a frame) to
//   161.5 (6523, hit window frames 1-2).
// - Step 3: the landing test, the slide (4.0, flags8a 0x2000), bounds and the events after a hit; a miss
//   at its end costs the move's spirit and hurts w itself (generic move 35), then the settle.
void state_B9_cage_top_dive_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        w->flags8a |= flags8a::Airborne;  // in the air
        wrestler_set_generic_move(g_cur_wrestler, 73);  // generic move 73 (No Mercy wrestler_set_generic_move)
        wrestler_set_anim(g_cur_wrestler, 6521, 14);
        g_cur_wrestler->state_step++;
        return;
    case 1:
        w->flags8a |= flags8a::Airborne;  // in the air
        if (g_cur_wrestler->anim_frames_left != 1)
            return;
        g_cur_wrestler->step_vec.x = 0.0f;
        g_cur_wrestler->step_vec.z = 0.0f;
        g_cur_wrestler->step_vec.y = -8.0f;
        wrestler_set_anim(g_cur_wrestler, 6522, 9);
        g_cur_wrestler->flags40 &= (u16)~flags40::AnyPlace;
        g_cur_wrestler->flags40 |= flags40::InRing;  // in the ring
        g_cur_wrestler->anim_player[8] = 0;    // hit window from (No Mercy anim_player[AP_HIT_FROM])
        g_cur_wrestler->anim_player[9] = 255;  // hit window to (No Mercy anim_player[AP_HOLD_FRAME])
        wrestler_set_step(g_cur_wrestler, -1);  // -1: the next step
        return;
    case 2:
        w->flags8a |= flags8a::Airborne;  // in the air
        keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        // ? a2 (kind) is not set: special_move_kind gets what keep_in_bounds_self left in a2. Generic
        // move 73 maps to kind 26 there, so the value is not used when move_num is 73.
        if (!(g_cur_wrestler->state_counter & 0x1) && (u8)special_move_kind(g_cur_wrestler, g_cur_opponent, 0))
            g_cur_wrestler->state_counter |= 0x1;  // hit landed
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
        if (!(w->state_counter & 0x1) && (u8)special_move_kind(w, g_cur_opponent, 0))
            g_cur_wrestler->state_counter |= 0x1;  // hit landed
        g_cur_wrestler->flags8a |= flags8a::InMove;
        wrestler_slide(g_cur_wrestler, 4.0f);
        keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        w = g_cur_wrestler;
        if (w->state_counter & 0x1) {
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
//   angle in word 3), and only states 133 / 136 climb by step_vec.y.
// - The joints are read from a 16-byte-stride table at +0x9C indexed directly.
// Steps:
// - With `aim` the aim is taken at the take-off frame (+0x43A).
// - From take-off to landing (+0x43A to +0x43B), with flags_ea 0x40:
//   - first the turn (slide_frames: about point_120 toward lockup_facing),
//   - then the flight (aux_timer: toward dive_target, measured from the move's lead joint or the middle
//     of joints 17 / 9 (lead 20) or 15 / 8 (above 20), a frame's share of the distance).
// - flags_ea 0x10 stays only while the opponent lies (52, step 3) for a flags_ea 0x02 dive.
// - From the +0x430 frame (state 133) or +0x431 (others) on: flags40 0x10 off, flags8a 0x40 off, and kept
//   in bounds (4.0).
void aerial_step(Wrestler *w, Wrestler *o, s16 aim) {
    if (aim != 0 && w->anim_frame == w->anim_player[18])
        dive_aim(w, o);  // take the aim (No Mercy dive_aim)
    w->flags8a |= flags8a::Airborne;  // in the air
    Vec3 point;  // sp+0x10: the unturned point, then the lead point
    if (!(w->anim_frame < w->anim_player[18]) && !(w->anim_player[19] < w->anim_frame) && (w->flags_ea & flags_ea::Steered)) {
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
    u8 ea_flags = w->flags_ea;
    if ((ea_flags & flags_ea::DownedTargetDive) && !(o->state == state::LyingDown && o->state_step == 3))
        w->flags_ea = ea_flags & (u8)~flags_ea::TargetKeptDown;  // flags_ea 0x10 off unless the opponent lies (52, step 3)
    u8 land_from = w->state == state::TurnbuckleDiveMoves263And264 ? w->anim_player[8] : w->anim_player[9];
    if (!(w->anim_frame < land_from)) {
        w->flags40 &= (u16)~flags40::OnApron;
        w->flags8a &= (u16)~flags8a::Airborne;  // out of the air
        keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
    }
}

// N64 0x80144FA8: the landing test of w's special / aerial move.
// No Mercy: special_move_kind (0x80139F10).
// - The kind table differs (no 61 / 75; 73 gives 26; 267 keeps `kind`).
// - The hit test is strike_hit_test(w, kind) (two arguments).
// - The held-opponent test is +0x58 & 0x03 and marks flags40 0x200.
// - No object branch (only -1 misses) and no flags_ea 0x08 on a hit.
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
    if (kind == 11 && (o->flags_58 & flags_58::InHold)) {
        o->flags40 |= flags40::Down;  // down
        if ((u32)o->opponent >= 4) WM_UNDECOMPILED("special_move_kind: opponent slot");  // the original does not check
        g_wrestlers[o->opponent].flags40 |= flags40::Down;
        hit_slot = (s8)strike_hit_test(w, 11);
        o->flags40 &= (u16)~flags40::Down;
        if ((u32)o->opponent >= 4) WM_UNDECOMPILED("special_move_kind: opponent slot");  // the original does not check
        g_wrestlers[o->opponent].flags40 &= (u16)~flags40::Down;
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
// - One with w behind it (flags8a 0x02) not in state 141 with a timed press dodges (115).
// - One blocking (79, under 3 frames in) or with a timed press, unless flags_e9 0x01, catches it (79 step
//   3, the two paired).
s32 dive_counter(Wrestler *d, Wrestler *w) {
    relative_facing(w, d);
    if (w->partner == d->slot)
        return 0;
    if (d->flags8a & flags8a::FromBehind) {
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
    if (d->flags_e9 & flags_e9::RingsideAlly)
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
// - Grapple pairs are states 71 / 75 / 77 (attacker) and 72 / 76 / 78.
// - hit_move_copy (stats_count_landed) takes w only and there is no x1.25 damage.
// - No ladder check: a downed d (flags40 0x200) gets state 110.
// - Off the apron is flags40 0x10 -> 123; the carry states are 140 / 141.
// - frame_flags 0x01 tests flags8a 0x01 for the side, and there is no frame_flags 0x10 (draped) case.
// - The stagger is state 48.
// Steps:
// - On a grapple pair state_flags 0x10 breaks it up.
// - Otherwise d is paired with w (and targets w unless partners), drops its weapon and takes the move:
//   - down (flags40 0x200): the hit while down (110);
//   - else strike flags 0x800, hit_flags 0x200000 from behind, 10 spirit off in a taunt (27); off the
//     apron over the ropes (123); 140 gets state_flags 0x04; 141's carrier (140) passes it on; by the frame
//     flags (0x01 hit_flags 0x04, 0x08 hit_flags 0x02) and the aftermath, else the stagger (48).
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
    stats_count_landed(w);  // the move onto the defender (No Mercy hit_move_copy)
    if (d->flags40 & flags40::Down) {  // down
        wrestler_set_state_now(d, state::HitWhileDown);  // hit while down (No Mercy wrestler_set_state_now)
        return;
    }
    d->strike_flags = strike_flags::Dive;
    d->hit_flags = 0;
    relative_facing(w, d);
    if (d->flags8a & flags8a::FromBehind)
        d->hit_flags |= hit_flags::FromBehind;  // from behind
    if (d->state == state::Taunt)  // taunt
        wrestler_add_spirit(d, -10);
    if (d->flags40 & flags40::OnApron) {  // on the apron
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
            if (d->flags8a & flags8a::FromBehind)
                g_wrestlers[i].flags8a |= flags8a::FromBehind;
            else
                g_wrestlers[i].flags8a &= (u16)~flags8a::FromBehind;
            g_wrestlers[i].state_flags |= 0x10;
            d->opponent = (s8)i;
            d->slot_d = (s8)w->slot;
            return;
        }
        return;
    }
    if (d->frame_flags & frame_flags::CornerSlumped) {
        d->strike_flags &= ~(u32)strike_flags::Dive;
        d->hit_flags |= hit_flags::CornerKnockdown;
        if (d->flags8a & flags8a::FaceDown)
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
    wrestler_set_state_free_now(d, state::KnockedDown);  // the stagger (No Mercy wrestler_set_state_free_now)
}

// N64 0x800EF4C4: state 0x0A, perched on the turnbuckle: the handler only passes the context block
// (0x801588F0) to its worker (0x801458C8, still state_0A_turnbuckle_perch_body in the symbols).
// No Mercy: state_0A_turnbuckle_perch (0x8013A9D4). The body is not here: it is in the worker, which takes
// the context block's address.
void state_0A_turnbuckle_perch() {
    state_0A_turnbuckle_perch_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F3A88: state 0x7D, the taunt on the ropes: the handler only passes the context block
// (0x801588F0) to its worker (0x80145FA0, still state_7D_rope_taunt_body in the symbols).
// No Mercy: state_72_rope_taunt (0x8013B0B4). The body is not here: it is in the worker, which takes the
// context block's address.
void state_7D_rope_taunt() {
    state_7D_rope_taunt_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F3AA8: states 0x7E / 0x7F, the move from the apron: the handler only passes the context block
// (0x801588F0) to its worker (0x801462B0, still state_7E_apron_move_body in the symbols).
// No Mercy: state_73_apron_move (0x8013B34C). The body is not here: it is in the worker, which takes the
// context block's address.
void state_7E_apron_move() {
    state_7E_apron_move_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F3AC8: states 0x80-0x82, the dive from the apron: the handler only passes the context block
// (0x801588F0) to its worker (0x8014656C, still state_80_apron_dive_move271_body in the symbols).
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
// context block): the dive off the turnbuckle, flags40 0x04 (No Mercy flags80 0x04) throughout.
// The dive's target slot is kept in a per-slot byte table at 0x80166D70 (No Mercy's w->dive_hit).
// No Mercy: state_79_dive (0x8013C164).
// - Takes the context block's address (No Mercy's handler itself).
// - Step 0 sets the move's animation, the aim and 5924 (No Mercy 12091) both in mode 1, does not clear
//   flags_ea, and falls through into step 1.
// - Step 1 sets mode 3 and counts a stat (stats_slot_count(w, 0)).
// - Step 2 clears the slot's frame bit on entry (not in step 3 while not landed); the held-opponent test
//   is +0x58 & 0x03 and the marker flags40 0x200; no object (>= 100) case; a countered dive
//   (dive_counter) stays in step 2.
// - The height is inline (the slide from +0x431 on), not aerial_height; pos.y is set at the end only for
//   states 0x85 / 0x88.
// - The landed-standing hit is style 1 + stats_count_landed (No Mercy style 4).
// - The hit-while-down is wrestler_set_state_now(d, 110) with no hit_move_copy / ladder x1.25.
// - The side window is 797-1251 (No Mercy 683-1365) with no stats_count.
// - The move record flags are at +0x1C (No Mercy +0x20).
// - The non-flags_ea-0x02 end and step 5 inline special_move_land (spirit, generic move 35 hurting w when
//   it lies, the settle).
// - Step 4 has move_event(ctx, 0) (No Mercy 128); no move_table_break.
// - Step 6 is generic move 36 (No Mercy 26) with apply_damage(w, o, w).
// Steps:
// - Step 0: the leap (the move's animation, the aim, 5924), then on into step 1.
// - Step 1: the turn to lockup_facing (136 a frame), then the move's animation (mode 3) and a stat.
// - Step 2: clear the slot's frame bit; the landing test (kind 14 for flags_ea 0x02 dives, with a held
//   opponent and its partner marked 0x200 for it; 15 for states 0x87 / 0x88; 13 for the others with
//   dive_counter first).
// - Steps 2-3: the height (not flags_ea 0x02), the flight (aerial_step), then at its end the landing.
// - Steps 4-6: the slide, bounds; step 4 the events, step 5 the miss, step 6 the crash (generic move 36).
void state_84_turnbuckle_dive_moves256_and257_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    Wrestler *o = g_cur_opponent;  // ctx +0x0C
    const u32 dive_hit = 0x80166D70 + (s32)g_cur_slot;  // s8[4]: the dive's target slot, by slot
    w->flags40 |= flags40::Aerial;  // in the air (No Mercy flags80 0x04)
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, anim_style(w, 0), 1);
        dive_aim(w, o);  // take the aim (No Mercy dive_aim)
        wrestler_set_anim(w, 5924, 1);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (!(u8)wrestler_turn_toward(w, w->lockup_facing, 136, 0))
            return;
        wrestler_set_anim(w, anim_style(w, 0), 3);
        stats_slot_count(w, 0);
        w->state_step++;
        return;
    case 2: {
        // the slot's bit off in the frame bits (No Mercy g_frame_bits &= ~A_SLOT_BITS[slot])
        mem_w32(A_FRAME_BITS, mem_u32(A_FRAME_BITS) & ~mem_u32(A_SLOT_BITS + 4 * (s32)g_cur_slot));
        if (w->flags_ea & flags_ea::DownedTargetDive) {  // a dive at a downed target
            if (o->flags_58 & flags_58::InHold) {  // ? held (No Mercy flags80 InHold)
                // mark the opponent and its own opponent down (0x200) for the test
                o->flags40 |= flags40::Down;
                if ((u32)o->opponent >= 4) WM_UNDECOMPILED("dive: opponent's opponent slot out of range");  // the original does not check
                g_wrestlers[o->opponent].flags40 |= flags40::Down;
                mem_w8(dive_hit, (u8)strike_hit_test(w, 14));  // landing test, kind 14 (No Mercy strike_hit_test)
                o->flags40 &= (u16)~flags40::Down;
                g_wrestlers[o->opponent].flags40 &= (u16)~flags40::Down;
            } else {
                mem_w8(dive_hit, (u8)strike_hit_test(w, 14));
            }
            if (mem_s8(dive_hit) == -1)
                goto flight;
            w->flags_ea |= flags_ea::Landed;  // landed
            s8 hit_slot = mem_s8(dive_hit);
            if ((u32)hit_slot >= 4) WM_UNDECOMPILED("dive: target slot out of range");  // the original does not check
            Wrestler *d = &g_wrestlers[hit_slot];
            if ((d->flags40 & flags40::Down) || (d->flags_58 & flags_58::InHold)) {  // down, or held
                switch (d->state) {
                case state::PinAttacker:  // pin attacker
                case state::GroundHoldAttacker:  // hold
                case state::PinFromMoveAttacker:  // pin attacker (from a move)
                    d->state_flags |= state_flags::BrokenUp;  // broken up
                    w->flags_ea |= flags_ea::BrokeUpPair;     // broke up a pair
                    break;
                case state::PinDefender:  // pin defender
                case state::GroundHoldDefender:  // held
                case state::PinFromMoveDefender:  // pin defender (from a move)
                    if ((u32)d->opponent >= 4) WM_UNDECOMPILED("dive: target's opponent slot out of range");  // the original does not check
                    g_wrestlers[d->opponent].state_flags |= state_flags::BrokenUp;  // broken up
                    w->flags_ea |= flags_ea::BrokeUpPair;                           // broke up a pair
                    break;
                default:
                    d->count_timer = (u16)(d->count_timer + 30);
                    break;
                }
            } else {
                w->flags_ea |= flags_ea::HitStanding;  // hit one standing
                dive_land_hit(w, &g_wrestlers[mem_s8(dive_hit)]);
            }
        } else if ((u32)((u16)w->state - state::TurnbuckleDiveMove279) < 2) {  // 0x87 / 0x88
            s8 hit_slot = (s8)strike_hit_test(w, 15);
            mem_w8(dive_hit, (u8)hit_slot);
            if (hit_slot == -1)
                goto flight;
            w->flags_ea |= flags_ea::Landed;  // landed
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
            w->flags_ea |= flags_ea::Landed;  // landed
            dive_land_hit(w, &g_wrestlers[mem_s8(dive_hit)]);
        }
        w->state_step++;
    }
        [[fallthrough]];
    case 3: {
    flight:
        if (!(w->flags_ea & flags_ea::DownedTargetDive)) {
            // the height (No Mercy aerial_height(w, 0), inline): from the +0x431 frame on, slide by
            // frames_left / (+0x42C - +0x431) x 8 + 6
            if ((s32)w->anim_player[9] < w->anim_frame) {
                f32 slide_speed = (f32)((f64)((f32)w->anim_frames_left /
                                              (f32)((s32)w->anim_player[4] - (s32)w->anim_player[9])) *
                                            8.0 +
                                        6.0);
                wrestler_slide(w, slide_speed);
                if ((u8)pose_lying(w))
                    w->flags8a |= (flags8a::InMove | flags8a::Sliding);
            }
        }
        aerial_step(w, o, 0);
        if (w->anim_frames_left > 0)
            return;
        if (w->state == state::TurnbuckleDiveMoves263And264 || w->state == state::TurnbuckleDiveMove280) {  // 0x85 / 0x88 only
            if (w->flags40 & (flags40::InRing | flags40::OnApron))  // in the ring or on the apron
                w->pos.y = 90.0f;
            else
                w->pos.y = 0.0f;
        }
        u8 ea_flags = w->flags_ea;
        if (!(ea_flags & flags_ea::DownedTargetDive)) {
            anim_end_apply(w);
            if (w->flags_ea & flags_ea::Landed) {  // landed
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
        if (!(ea_flags & flags_ea::Landed)) {  // a miss
            wrestler_set_anim(w, anim_style(w, 3), 1);
            w->state_step = 5;
            return;
        }
        if (ea_flags & flags_ea::HitStanding) {  // hit one standing
            wrestler_set_anim(w, anim_style(w, 1), 1);
            stats_count_landed(w);
            w->state_step = 4;
            return;
        }
        if (ea_flags & flags_ea::TargetKeptDown) {  // ? the target kept down (No Mercy TargetKeptDown); nothing here sets it
            Wrestler *d = &g_wrestlers[mem_s8(dive_hit)];  // checked in step 2
            wrestler_set_state_now(d, state::LyingDown);  // down (No Mercy wrestler_set_state_now)
            d = &g_wrestlers[mem_s8(dive_hit)];
            d->state_step = 7;
            d->opponent = g_cur_slot;
            if (!(d->flags8a & flags8a::FaceDown) && (mem_u32(w->move + 0x1C) & 0x10)) {  // face up, record flag 0x10
                wrestler_set_anim(w, anim_style(w, 2), 1);
                w->state_step = 6;
                return;
            }
            wrestler_set_anim(w, anim_style(w, 3), 1);
            w->state_step = 5;
            return;
        }
        if (mem_u32(w->move + 0x1C) & 0x200) {  // record flag 0x200: may go into the pin
            stats_count_landed(w);
            if (!(w->flags_ea & flags_ea::BrokeUpPair)) {  // did not break up a pair
                s8 slot = g_cur_slot;
                Wrestler *d = &g_wrestlers[mem_s8(dive_hit)];  // checked in step 2
                if (slot != d->partner)
                    d->opponent = slot;
                d->pair_other = g_cur_slot;
                s32 facing_diff = abs_i(angle_diff(w->lockup_facing, o->facing));  // No Mercy angle_diff
                if (!(w->flags_ea & flags_ea::ReachCut) && mem_s8(dive_hit) == g_cur_opp_slot &&
                    !(g_wrestlers[mem_s8(dive_hit)].flags8a & flags8a::FaceDown) && (u32)(facing_diff - 797) < 455) {
                    // from the side, on the opponent, face up: into the pin pair
                    wrestler_set_anim(w, anim_style(w, 1), 1);
                    w->flags40 |= flags40::Busy;  // busy (No Mercy flags80 0x01)
                    w->flags88 |= (flags88::Updated | flags88::PairLeader);
                    o->flags40 |= flags40::Busy;
                    o->flags88 |= flags88::Updated;
                    w->pair_slot = (s8)g_cur_opp_slot;
                    wrestler_set_state(w, state::PinAttacker);  // pin attacker (No Mercy wrestler_set_state)
                    wrestler_set_state(o, state::PinDefender);  // pin defender
                    w->state_step = 3;
                    o->state_step = 3;
                    return;
                }
                wrestler_set_state_now(&g_wrestlers[mem_s8(dive_hit)], state::HitWhileDown);  // hit while down
            }
            wrestler_set_anim(w, anim_style(w, 4), 1);
            w->state_step = 4;
            return;
        }
        wrestler_set_anim(w, anim_style(w, 1), 1);
        stats_count_landed(w);
        if (!(w->flags_ea & flags_ea::BrokeUpPair)) {  // did not break up a pair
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
            w->flags8a |= (flags8a::InMove | flags8a::Sliding);
        keep_in_bounds_self(g_cur_wrestler, 4.0f, 0, 0xFFFFE);
        move_event(ctx, 0);
        return;
    }
    case 5: {
        f32 slide_speed = (f32)((f64)((f32)w->anim_frames_left / (f32)(s32)w->anim_player[4]) * 8.0 + 6.0);
        wrestler_slide(w, slide_speed);
        if ((u8)pose_lying(w))
            w->flags8a |= (flags8a::InMove | flags8a::Sliding);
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
            w->flags8a |= (flags8a::InMove | flags8a::Sliding);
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

}  // namespace wm2000
