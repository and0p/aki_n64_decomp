// wm_tag.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_tag.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800F42F0: state 0x97, taking the tag: the handler only passes the context block (0x801588F0) to its
// worker (0x80143D9C, named state_97_tag_received_body in the symbols).
// No Mercy: state_93_tag_received (0x8013874C). No Mercy's table points at the worker itself, which takes the
// context record; here a 0x20-byte handler passes the context block's address.
void state_97_tag_received() {
    state_97_tag_received_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4330: state 0x99, the partner waiting on the apron: the handler only passes the context block
// (0x801588F0) to its worker (0x80143BD4, named state_99_apron_partner_waiting_body in the symbols).
// No Mercy: state_95_apron_partner (0x80138588). No Mercy's table points at the worker itself, which takes the
// context record; here a 0x20-byte handler passes the context block's address.
void state_99_apron_partner_waiting() {
    state_99_apron_partner_waiting_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4B90: state 0xA9, a wrestler running in mid-match: the handler only passes the context block
// (0x801588F0) to its worker state_A9_run_in_body (0x8012B3CC).
// No Mercy: state_A3_run_in (0x8011D848). No Mercy's table points at the worker itself, which takes the context
// record; here a 0x20-byte handler passes the context block's address.
void state_A9_run_in() {
    state_A9_run_in_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F56E0: moves the whole wrestler (wrestler_translate_xz, wrestler_translate) by point_120 - pos, so that pos
// meets point_120 in x and z.
// No Mercy: wrestler_move_pos_to_pelvis (0x800EBBB4). The y of the difference is not cleared (No Mercy sets it
// to 0), but wrestler_translate_xz adds only x and z, so the result is the same.
void wrestler_move_pos_to_pelvis(Wrestler *w) {
    Vec3 delta;
    vec_sub(&w->pos, &w->point_120, &delta);  // delta = point_120 - pos (x, y, z)
    wrestler_translate_xz(w, &delta);
}

// N64 0x8011DA18: running toward the side ahead (or the one before it, dir - 1, by the opponent's facing), 6 frames
// of turning and stepping, then the run proper (state 3) at step 2.
// No Mercy: state_A5_run_to_side (0x8010FD74). Takes the context block (0x801588F0) and reads self / rec_a
// from it; walk_speed is (w, none, 2) for No Mercy's (w, 8). Otherwise no difference found.
// - Step 0: run_flags = 3; dir = the side ahead (side_point), one back ((dir - 1) & 3) when the opponent's
//   facing minus that side's angle is below 682 (signed, so not only when it faces that side);
//   step_vec at walk speed toward the side; turn_step a sixth of the turn; aux_timer 6.
// - Steps 0-1: turn and step, kept in bounds; when aux_timer runs out, face the side and run.
void state_BA_run_to_side_point_body(u32 ctx) {
    (void)ctx;
    g_cur_wrestler->place_action_flags |= place_action_flags::Running;  // running (No Mercy action_flags Running)
    s16 step = g_cur_wrestler->state_step;
    if (step == 0) {
        g_cur_wrestler->run_flags = run_flags::Directed | run_flags::ToSide;
        g_cur_wrestler->dir = (s16)side_point(&g_cur_wrestler->point_120, g_cur_wrestler->facing, nullptr);
        if (angle_diff(g_cur_opponent->facing, mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)g_cur_wrestler->dir)) < 682)  // angle_diff
            g_cur_wrestler->dir = (s16)(((u16)g_cur_wrestler->dir - 1) & 3);
        f32 speed = walk_speed(g_cur_wrestler, nullptr, 2);
        vec_from_angle(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)g_cur_wrestler->dir), speed, &g_cur_wrestler->step_vec);
        g_cur_wrestler->turn_step =
            angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)g_cur_wrestler->dir), g_cur_wrestler->facing) / 6;
        g_cur_wrestler->aux_timer = 6;
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
    } else if (step != 1) {
        return;
    }
    g_cur_wrestler->run_flags |= run_flags::StartupTurn;
    g_cur_wrestler->facing = angle_add(g_cur_wrestler->facing, g_cur_wrestler->turn_step);  // angle_add
    wrestler_translate_xz(g_cur_wrestler, &g_cur_wrestler->step_vec);  // wrestler_translate
    keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
    g_cur_wrestler->aux_timer = (s16)(g_cur_wrestler->aux_timer - 1);
    if (g_cur_wrestler->aux_timer <= 0) {
        g_cur_wrestler->facing = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)g_cur_wrestler->dir);
        wrestler_set_state_now(g_cur_wrestler, state::Running);
        g_cur_wrestler->state_step = 2;
        g_cur_wrestler->reversal_flags &= 0xFD;
        g_cur_wrestler->rebounds_left = 3;
    }
}

// N64 0x8012B3CC: a wrestler running in mid-match (the worker of state 0xA9), one at a time (A_RUNIN_FLAGS,
// bit per slot from 0x8014E2F4; 0x200 once it is at step 5).
// No Mercy: state_A3_run_in (0x8011D848). Shorter:
// - 13 steps (No Mercy 17), no wait before the count, a match-over stop only at step 4.
// - The camera request unconditional (0x8014E190 | 0x21 from step 11, 292 from step 5).
// - The clock is s16 minutes / seconds / frames at 0x80158A70.
// - Step 4 can call the run-in off (state 0) when g_match_type 0x100 and the match is over
//   (0x8016ED2A bit 0x40).
// - The walk in drops 3 a frame onto the floor and slides in under the ropes (5724) once z < 340 (or turns,
//   anim_pick 6, when it bumps someone on any frame at floor level before that; not under rule 0x400).
// - No name-text load, no size change, no backstage doors.
// The steps:
// - Steps 0-1: the 10-second title count (hud_entrance_title).
// - Step 2: waits for the animation to end. Step 3: the theme (music_select); step 4: 3 seconds.
// - Steps 5-9: the wrestler's data loaded (record stride 244, from +0x63); step 7 falls into step 8.
// - Step 10: placed at the entrance (0x8014E2FC by 0x800B1014), made the partner's partner, the run set.
// - Step 11: the walk in. Step 12: the events; the run-in bits cleared.
void state_A9_run_in_body(u32 ctx) {
    const u32 clock = 0x80158A70;  // s16 minutes, seconds, frames (clock_init / clock_tick)
    g_cur_wrestler->place_action_flags |= place_action_flags::Busy;  // busy (No Mercy action_flags Busy)
    u16 my_bit = mem_u16(0x8014E2F4 + 2u * (u32)(s32)g_cur_slot);  // this slot's run-in bit (No Mercy 0x801465C8)
    u16 runin = mem_u16(A_RUNIN_FLAGS);
    if (runin & (my_bit ^ runin_flags::RunningIn))  // someone else is running in
        return;
    runin |= my_bit;
    mem_w16(A_RUNIN_FLAGS, runin);
    if (g_cur_wrestler->state_step >= 5)
        mem_w16(A_RUNIN_FLAGS, (u16)(runin | runin_flags::Arrived));
    s16 step = g_cur_wrestler->state_step;
    if (step >= 11)
        mem_w16(A_CAM_REQUEST, (u16)(mem_u16(A_CAM_REQUEST_SLOT_HI + 2u * (u32)(s32)g_cur_slot) | 0x21));  // per-slot camera bits
    else if (step >= 5)
        mem_w16(A_CAM_REQUEST, 292);
    Wrestler *w = g_cur_wrestler;
    switch ((u16)g_cur_wrestler->state_step) {
    case 0:
        hud_entrance_title(10);
        clock_init(clock, 0, 0);
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 1:
        if (!(s8)clock_tick(clock, 30))
            return;
        hud_entrance_title((s16)(10 - mem_u16(clock + 2)));
        if (mem_s16(clock + 2) == 10)
            w->state_step = (s16)(w->state_step + 1);
        return;
    case 2:
        if (w->anim_frames_left > 0)
            return;
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 3: {
        s16 wrestler_id = (g_match_type & match_type::Singles) ? w->roster_id : w->ally_id;  // lhu, then sign-extended
        if ((s16)music_select(wrestler_id)) {
            clock_init(clock, 0, 0);
            w->state_step = (s16)(w->state_step + 1);
        } else {
            w->state_step = 5;
        }
        return;
    }
    case 4:
        if ((g_match_type & match_type::Singles) && (mem_u8((A_MATCH_FLAGS + 0x1)) & match_flags1::MatchOver)) {
            // The run-in called off: back to state 0 with its bits cleared.
            u16 bit = mem_u16(0x8014E2F4 + 2u * (u32)(s32)g_cur_slot);
            w->roster_id = -1;
            mem_w16(A_RUNIN_FLAGS, (u16)(mem_u16(A_RUNIN_FLAGS) & ~bit & (u16)~runin_flags::Arrived));
            w->entrant_flags = 0;
            wrestler_set_state_now(w, state::PreBell);
            return;
        }
        if (!(s8)clock_tick(clock, 30))
            return;
        if (mem_s16(clock + 2) == 3)
            w->state_step = (s16)(w->state_step + 1);
        return;
    case 5:
        if (g_match_type & match_type::Singles) {
            w->state_step = 10;
            return;
        }
        wrestler_model_visible(g_cur_slot, 0);
        slot_load_b(g_cur_slot, A_ROSTER_RECORD_DATA + 244u * (u32)w->team_member);
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 6:
        moveset_unpack(g_cur_slot, A_ROSTER_RECORDS + 244u * (u32)w->team_member,
                       A_ATTRS + 60u * (u32)(s32)g_cur_slot);  // 0x8008DC34: the roster records
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 7:
        wrestler_reset(g_cur_slot, w->ally_id, 1);
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];  // the original runs straight on into step 8's code
    case 8:
        if ((s8)move_metrics_measure(g_cur_slot))  // No Mercy move_metrics_measure
            w->state_step = (s16)(w->state_step + 1);
        return;
    case 9:
        if ((s16)wrestler_model_set_costume(g_cur_slot, w->ally_id, mem_u8(0x8009E8F0 + (u32)w->team_member)) != 0)  // No Mercy wrestler_model_set_costume
            return;
        w->state_step = (s16)(w->state_step + 1);
        return;
    case 10: {
        hud_entrance_reset();
        wrestler_model_visible(g_cur_slot, 1);
        w->place_action_flags &= (u16)~place_action_flags::AnyPlace;
        w->place_action_flags |= place_action_flags::OnFloor;
        u32 entrance = 0x8014E2FC + 8u * (u32)mem_u8(A_MATCH_ARENA);  // per arena: z, y of the entrance
        w->pos.x = 0.0f;
        w->pos.z = mem_f32(entrance);
        w->pos.y = mem_f32(entrance + 4);
        w->facing = 2048;
        s8 partner = w->partner;
        if ((u32)partner >= 4)  // the original does not check the slot
            WM_UNDECOMPILED("run-in partner slot outside 0..3");
        g_wrestlers[partner].partner = g_cur_slot;
        if (g_match_type & match_type::Singles) {
            w->spirit = 100;
            w->meter_flags |= meter_flags::FinisherMode;
            w->entrant_flags |= entrant_flags::FreshRunIn;
            w->role_flags |= role_flags::CpuControlled;
        }
        wrestler_set_anim(w, anim_pick(ctx, 5, 0), 0);
        f32 speed = walk_speed(w, nullptr, 2);
        vec_from_angle(w->facing, (f32)((f64)speed * 1.25), &w->step_vec);
        w->state_step = (s16)(w->state_step + 1);
        w->count_timer = 0;
        return;
    }
    case 11:
        w->count_timer = (u16)(w->count_timer + 1);
        if ((s16)w->count_timer == 5)
            wrestler_bbox(w);
        wrestler_translate_xz(w, &w->step_vec);  // wrestler_translate
        if ((f64)w->pos.z < 1830.0) {
            w->pos.y = (f32)((f64)w->pos.y - 3.0);
            if ((f64)w->pos.y < 0.0) {
                w->pos.y = 0.0f;
                if (!(g_match_rules & match_rules::OverTheTop) && wrestler_slide(w, 4.0f) != -1) {
                    wrestler_set_anim(w, anim_pick(ctx, 6, 0), 3);
                    w->state_step = (s16)(w->state_step + 1);
                    return;
                }
            }
        }
        if ((f64)w->pos.z < 340.0) {
            // Under the ropes into the ring.
            w->place_action_flags &= (u16)~place_action_flags::OnFloor;
            w->place_action_flags |= (place_action_flags::InRing | place_action_flags::OnApron);
            wrestler_set_anim(w, 5724, 3);
            w->state_step = (s16)(w->state_step + 1);
        }
        return;
    case 12:
        if ((s8)move_event(ctx, 0)) {
            music_select(-1);
            u16 bit = mem_u16(0x8014E2F4 + 2u * (u32)(s32)g_cur_slot);
            mem_w16(A_RUNIN_FLAGS, (u16)(mem_u16(A_RUNIN_FLAGS) & ~bit & (u16)~runin_flags::Arrived));
            if (g_match_type & match_type::Elimination)
                w->entrant_flags |= entrant_flags::EliminationEntry;
        }
        return;
    default:
        return;
    }
}

// N64 0x80138A58: wrestler_push_apart(w, scale, no mask, no exclusion, mode 2); the scale passes through in a1.
// No Mercy: wrestler_slide_b (0x8012C0A0). No `other` argument (this game's wrestler_push_apart has none);
// otherwise no difference found.
s8 wrestler_slide_b(Wrestler *w, f32 scale) {
    return wrestler_push_apart(w, scale, 0, -1, 2);
}

// N64 0x80140570: places a wrestler for a scripted paired animation against `other`, by its state: works out a
// target (directly, or as `offset` from `base` along an angle), a facing and a frame count, then sets step_vec
// (vec_xz_step), count_timer and turn_step for pair_slide_step. dpad steers states 0x11 / 0x13.
// No Mercy: pair_scripted_place (0x80134420). Built differently: one switch on state - 10 whose cases fill
// base / offset / target, face, along and frames, and one shared tail (wrestler_move_pos_to_pelvis, point_at_offset
// unless the case set the target itself, the slide, count_timer, turn_step); No Mercy's place_from_zone is
// written out per case (a fixed coordinate along the ring side `dir`, keeping point_120's other one). The
// corners are an x / z table (0x8014E5B0, 8 bytes each). The state set differs (29 states here).
// - 0x0A, 0x93, 0x7F, 0x1C: off a corner (73.54, 91.92, 70.71, 73.54), 8 / 10 / 7 / 8 frames.
// - 0x94: just inside / outside the catcher's corner (other->grapple_flags 0x80), 6 frames.
// - 0x95, 0x7D, 0x7E, 0x7B, 0x79, 0x7A, 0x9E, 0x9F, 0xAB: to a line along side `dir` (0x79 with place_action_flags
//   0x80 through cage_drop_down_target).
// - 0x11 / 0x13: stays put but for the d-pad, kept within 125 of the side's middle; frames from +0x42C.
// - 0x67, 0x70, 0x71, 0x5A, 0x5B, 0x8B, 0x3D, 0x3F, 0x43, 0x75, 0xAE, 0x98: off the other wrestler.
// - 0x74: on the spot, turning toward the other.
void pair_scripted_place(Wrestler *w, Wrestler *other, s32 dpad) {
    const u32 corner_xz = A_RING_CORNERS;        // f32 x, z per corner (No Mercy A_RING_CORNERS, Vec3 there)
    const u32 side_back_angles = A_SIDE_IN_ANGLES; // s32 per side: used as No Mercy's A_SIDE_IN_ANGLES
    const u32 corner_out_angles = A_CORNER_OUT_ANGLES; // s32 per corner: used as No Mercy's A_CORNER_OUT_ANGLES
    const u32 corner_in_angles = A_CORNER_IN_ANGLES;  // s32 per corner: used as No Mercy's A_CORNER_IN_ANGLES
    Vec3 base, offset, target;
    // The y words of the three are never written in the original (stack); point_at_offset and
    // vec_xz_step read only x / z.
    base.y = 0.0f;
    offset.y = 0.0f;
    target.y = 0.0f;
    s32 face = 0, along = 0, frames = 0;  // s2, s4, s3
    s32 use_offset = 1;                   // s5: 0 when the case set target itself
    s16 dir = w->dir;
    switch ((s16)((u16)w->state - 10)) {
    case state::TurnbucklePerch - 10:  // 73.54 off its corner, 8 frames
        offset.x = 0.0f;
        offset.z = 73.5391083f;
        base.x = mem_f32(corner_xz + 8u * (u32)(s32)dir);
        base.z = mem_f32(corner_xz + 4 + 8u * (u32)(s32)dir);
        frames = 8;
        face = mem_s32(corner_out_angles + 4u * (u32)(s32)w->dir);
        along = mem_s32(corner_in_angles + 4u * (u32)(s32)w->dir);
        break;
    case state::CatchFlyerAttacker - 10:  // 91.92 off its corner, 10 frames
        offset.x = 0.0f;
        offset.z = 91.9238815f;
        base.x = mem_f32(corner_xz + 8u * (u32)(s32)dir);
        base.z = mem_f32(corner_xz + 4 + 8u * (u32)(s32)dir);
        frames = 10;
        face = mem_s32(corner_out_angles + 4u * (u32)(s32)w->dir);
        along = mem_s32(corner_in_angles + 4u * (u32)(s32)w->dir);
        break;
    case state::CatchFlyerDefender - 10: {  // just inside (229.15) or outside (230.85) the corner, 6 frames
        use_offset = 0;
        frames = 6;
        f32 dist;
        if (other->grapple_flags & grapple_flags::Rear) {
            face = mem_s32(corner_out_angles + 4u * (u32)(s32)w->dir);
            dist = 229.149994f;
        } else {
            face = mem_s32(corner_in_angles + 4u * (u32)(s32)w->dir);
            dist = 230.850006f;
        }
        switch (w->dir) {
        case ring_corner::FarRight: target.x = dist; target.z = dist; break;
        case ring_corner::NearRight: target.x = dist; target.z = -dist; break;
        case ring_corner::NearLeft: target.x = -dist; target.z = -dist; break;
        case ring_corner::FarLeft: target.x = -dist; target.z = dist; break;
        default:
            // ? the original goes on to the slide with target x / z never written (stack contents)
            WM_UNDECOMPILED("state 0x94 with dir outside 0..3: target uninitialized in the original");
        }
        break;
    }
    case state::CatchWhippedRunnerDefender - 10:  // 80 ahead of the other, facing it, 6 frames
        offset.x = 0.0f;
        offset.z = 80.0f;
        base.x = other->point_120.x;
        base.z = other->point_120.z;
        frames = 6;
        face = angle_add(other->facing, 2048);  // angle_add
        along = other->facing;
        break;
    case state::CrowdWeaponGrab - 10: {  // to the line 473 out (or 85 along with dir bit 0x2000), 6 frames
        s16 side = (s16)((u16)w->dir & 0xDFFF);
        face = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)side);
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        use_offset = 0;
        frames = 6;
        if ((u16)w->dir & 0x2000) {
            side = (s16)((u16)w->dir & 0xDFFF);
            if (side == ring_side::Right)
                target.x = 85.0f;
            else if (side == ring_side::Left)
                target.x = -85.0f;
        } else {
            side = (s16)((u16)w->dir & 0xDFFF);
            switch (side) {
            case ring_side::Far: target.z = 473.0f; break;
            case ring_side::Right: target.x = 473.0f; break;
            case ring_side::Near: target.z = -473.0f; break;
            case ring_side::Left: target.x = -473.0f; break;
            default: break;
            }
        }
        break;
    }
    case state::StrikeCounterDefender - 10:  // 100 ahead of the other's pos, facing it, 6 frames
        offset.x = 0.0f;
        offset.z = 100.0f;
        base.x = other->pos.x;
        base.z = other->pos.z;
        frames = 6;
        face = angle_add(other->facing, 2048);
        along = other->facing;
        break;
    case state::RopeTaunt - 10:  // to the line 183 out along side dir, 7 frames
        face = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir);
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        use_offset = 0;
        frames = 7;
        switch (w->dir) {
        case ring_side::Far: target.z = 183.0f; break;
        case ring_side::Right: target.x = 183.0f; break;
        case ring_side::Near: target.z = -183.0f; break;
        case ring_side::Left: target.x = -183.0f; break;
        default: break;
        }
        break;
    case state::RopesAerial - 10:  // to the line 180 out along side dir, 7 frames
        face = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir);
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        use_offset = 0;
        frames = 7;
        switch (w->dir) {
        case ring_side::Far: target.z = 180.0f; break;
        case ring_side::Right: target.x = 180.0f; break;
        case ring_side::Near: target.z = -180.0f; break;
        case ring_side::Left: target.x = -180.0f; break;
        default: break;
        }
        break;
    case state::AerialAttackAtDownedOpponent - 10:  // 70.71 off its corner, 7 frames
        offset.x = 0.0f;
        offset.z = 70.7106781f;
        base.x = mem_f32(corner_xz + 8u * (u32)(s32)dir);
        base.z = mem_f32(corner_xz + 4 + 8u * (u32)(s32)dir);
        frames = 7;
        face = mem_s32(corner_out_angles + 4u * (u32)(s32)w->dir);
        along = mem_s32(corner_in_angles + 4u * (u32)(s32)w->dir);
        break;
    case state::StrikeExchangeAttacker - 10:  // 130 ahead of the other, 6 frames
        offset.x = 0.0f;
        offset.z = 130.0f;
        base.x = other->point_120.x;
        base.z = other->point_120.z;
        frames = 6;
        face = angle_add(other->facing, 2048);
        along = other->facing;
        break;
    case state::StrikeExchangeDefender - 10: {  // ahead of the other by the move's +0x04: 100 (180-203), 73.5 (1-72), 53.5 (73-85)
        offset.x = 0.0f;
        bool offset_known = false;
        if ((u32)(mem_u16(w->move + 4) - 180) < 24) {
            offset.z = 100.0f;
            offset_known = true;
        }
        if ((u32)(mem_u16(w->move + 4) - 1) < 72) {
            offset.z = 73.5f;
            offset_known = true;
        }
        if ((u32)(mem_u16(w->move + 4) - 73) < 13) {
            offset.z = 53.5f;
            offset_known = true;
        }
        if (!offset_known)  // ? the original leaves offset.z as whatever the stack held
            WM_UNDECOMPILED("state 0x5B with move +0x04 outside 1..85 / 180..203: offset uninitialized in the original");
        base.x = other->point_120.x;
        base.z = other->point_120.z;
        frames = 6;
        face = angle_add(other->facing, 2048);
        along = other->facing;
        break;
    }
    case state::KnockedOverTopRope - 10:  // to the line 174 out along side dir, facing in or (hit_flags 0x200000) out
        use_offset = 0;
        frames = 6;
        if (w->hit_flags & hit_flags::FromBehind)
            face = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir);
        else
            face = mem_s32(side_back_angles + 4u * (u32)(s32)w->dir);
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        switch (w->dir) {
        case ring_side::Far: target.z = 174.0f; break;
        case ring_side::Right: target.x = 174.0f; break;
        case ring_side::Near: target.z = -174.0f; break;
        case ring_side::Left: target.x = -174.0f; break;
        default: break;
        }
        break;
    case state::DropDown - 10:  // to the line 173 out along side dir, or cage_drop_down_target with place_action_flags 0x80
        face = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir);
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        use_offset = 0;
        if (w->place_action_flags & place_action_flags::CageWall) {
            frames = 6;
            cage_drop_down_target(w, other, &target);
            break;
        }
        frames = 6;
        switch (w->dir) {
        case ring_side::Far: target.z = 173.0f; break;
        case ring_side::Right: target.x = 173.0f; break;
        case ring_side::Near: target.z = -173.0f; break;
        case ring_side::Left: target.x = -173.0f; break;
        default: break;
        }
        break;
    case state::ClimbOnto - 10:  // to the line 335 out along side dir, facing back in, 6 frames
        face = mem_s32(side_back_angles + 4u * (u32)(s32)w->dir);
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        use_offset = 0;
        frames = 6;
        switch (w->dir) {
        case ring_side::Far: target.z = 335.0f; break;
        case ring_side::Right: target.x = 335.0f; break;
        case ring_side::Near: target.z = -335.0f; break;
        case ring_side::Left: target.x = -335.0f; break;
        default: break;
        }
        break;
    case state::RopesLockupPushFromRingAttacker - 10:
    case state::RopesLockupPushFromApronAttacker - 10:  // stays put but for the d-pad, within 125 of the side's middle
        target.x = w->point_120.x;
        frames = w->anim_player[4];  // lbu (No Mercy anim_player[4])
        face = w->facing;
        target.z = w->point_120.z;
        use_offset = 0;
        switch (w->dir) {
        case ring_side::Far:
        case ring_side::Near:
            if ((dpad & btn::DLeft) && (f64)w->point_120.x < -125.0)
                target.x = -125.0f;
            if ((dpad & btn::DRight) && 125.0 < (f64)w->point_120.x)
                target.x = 125.0f;
            break;
        case ring_side::Right:
        case ring_side::Left:
            if ((dpad & btn::DDown) && (f64)w->point_120.z < -125.0)
                target.z = -125.0f;
            if ((dpad & btn::DUp) && 125.0 < (f64)w->point_120.z)
                target.z = 125.0f;
            break;
        default:
            break;
        }
        break;
    case state::TagOut - 10:  // 80 from the partner, by its side (before step 2) or its corner, 8 frames
        offset.x = 0.0f;
        if (w->state_step < 2) {
            offset.z = 80.0f;
            base.x = other->point_120.x;
            base.z = other->point_120.z;
            face = angle_add(mem_s32(side_back_angles + 4u * (u32)(s32)other->ring_zone), 2048);
            frames = 8;
            along = mem_s32(side_back_angles + 4u * (u32)(s32)other->ring_zone);
        } else {
            offset.z = 80.0f;
            base.x = other->point_120.x;
            base.z = other->point_120.z;
            frames = 8;
            face = mem_s32(corner_out_angles + 4u * (u32)(s32)other->dir);
            along = mem_s32(corner_in_angles + 4u * (u32)(s32)other->dir);
        }
        break;
    case state::WeaponTakeAwayAttacker - 10:  // 100 ahead of the other, 6 frames
        offset.x = 0.0f;
        offset.z = 100.0f;
        base.x = other->point_120.x;
        base.z = other->point_120.z;
        frames = 6;
        face = angle_add(other->facing, 2048);
        along = other->facing;
        break;
    case state::RearHoldDefender - 10:  // 73 ahead of the other's pos, facing as it does, 6 frames
        offset.x = 0.0f;
        offset.z = 73.0f;
        base.x = other->pos.x;
        base.z = other->pos.z;
        face = other->facing;
        frames = 6;
        along = face;
        break;
    case state::ThroughRopesOutOfRing - 10:  // to the line 150 out along side dir, 6 frames
        face = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir);
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        use_offset = 0;
        frames = 6;
        switch (w->dir) {
        case ring_side::Far: target.z = 150.0f; break;
        case ring_side::Right: target.x = 150.0f; break;
        case ring_side::Near: target.z = -150.0f; break;
        case ring_side::Left: target.x = -150.0f; break;
        default: break;
        }
        break;
    case state::ThroughRopesIntoRing - 10:  // to the line 335 on the far side of side dir, 6 frames
        face = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir);
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        use_offset = 0;
        frames = 6;
        switch (w->dir) {
        case ring_side::Far: target.z = -335.0f; break;
        case ring_side::Right: target.x = -335.0f; break;
        case ring_side::Near: target.z = 335.0f; break;
        case ring_side::Left: target.x = 335.0f; break;
        default: break;
        }
        break;
    case state::CornerTaunt - 10:  // 73.54 off its corner, facing in when the move has 0x18, 8 frames
        offset.x = 0.0f;
        offset.z = 73.5391083f;
        base.x = mem_f32(corner_xz + 8u * (u32)(s32)dir);
        base.z = mem_f32(corner_xz + 4 + 8u * (u32)(s32)dir);
        along = mem_s32(corner_in_angles + 4u * (u32)(s32)w->dir);
        frames = 8;
        if (mem_u32(w->move + 0x1C) & 0x18)
            face = along;
        else
            face = mem_s32(corner_out_angles + 4u * (u32)(s32)w->dir);
        break;
    case state::CornerPullDownAttacker - 10:
    case state::CornerPlaceOnTopAttacker - 10:  // 40 from the other's pos, on the side it faces (behind it with pose_flags 0x01), 12 frames
        offset.x = 0.0f;
        offset.z = 40.0f;
        base.x = other->pos.x;
        base.z = other->pos.z;
        frames = 12;
        if (other->pose_flags & pose_flags::FaceDown) {
            along = angle_add(other->facing, 2048);
            face = other->facing;
        } else {
            along = other->facing;
            face = angle_add(along, 2048);
        }
        break;
    case state::YankDownAttacker - 10:  // 40 ahead of the other's pos, facing it, 12 frames
        offset.x = 0.0f;
        offset.z = 40.0f;
        base.x = other->pos.x;
        base.z = other->pos.z;
        along = other->facing;
        frames = 12;
        face = angle_add(along, 2048);
        break;
    case state::CaughtLegHolder - 10:  // on the spot, turning toward the other, 6 frames
        target.x = w->point_120.x;
        use_offset = 0;
        frames = 6;
        target.z = w->point_120.z;
        face = angle_to(&w->point_120, &other->point_120);
        break;
    case state::CaughtLegHeld - 10:  // 100 from the other's pos toward w, facing it, 6 frames
        offset.x = 0.0f;
        offset.z = 100.0f;
        base.x = other->pos.x;
        base.z = other->pos.z;
        frames = 6;
        along = angle_to(&other->pos, &w->point_120);
        face = angle_add(along, 2048);
        break;
    case state::CageShake - 10:  // to the line 170 out along side dir, 8 frames
        face = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir);
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        use_offset = 0;
        frames = 8;
        switch (w->dir) {
        case ring_side::Far: target.z = 170.0f; break;
        case ring_side::Right: target.x = 170.0f; break;
        case ring_side::Near: target.z = -170.0f; break;
        case ring_side::Left: target.x = -170.0f; break;
        default: break;
        }
        break;
    case state::CageYankAttacker - 10:  // 50 behind the other, facing as it does, 12 frames
        offset.x = 0.0f;
        offset.z = 50.0f;
        base.x = other->point_120.x;
        base.z = other->point_120.z;
        face = other->facing;
        frames = 12;
        along = angle_add(face, 2048);
        break;
    default:
        // ? every other state (and every state outside 0x0A..0xAE) goes to the shared tail with s2-s4 and the
        // stack records as the caller left them.
        WM_UNDECOMPILED("pair_scripted_place for a state without a placement: registers uninitialized in the original");
    }
    wrestler_move_pos_to_pelvis(w);
    if (use_offset)
        point_at_offset(&base, &offset, along, &target);
    vec_xz_step(&w->pos, &target, (s16)frames, &w->step_vec);  // step_vec = (target - pos) / frames, x / z
    s32 turn = angle_diff(face, w->facing);                     // angle_diff
    w->count_timer = (u16)frames;
    w->turn_step = WM_DIV(turn, (s16)frames);  // ? frames 0 (0x11 / 0x13 with +0x42C clear) traps (break) in the original
}

// N64 0x8014156C: one step of the slide pair_scripted_place set up: while count_timer runs, move the wrestler
// (and `other`, when given) by step_vec and turn by turn_step; then count down. 1 once the count has run out.
// No Mercy: pair_slide_step (0x801356A4). No difference found.
s32 pair_slide_step(Wrestler *w, Wrestler *other) {
    if ((s16)w->count_timer > 0) {
        wrestler_translate_xz(w, &w->step_vec);  // wrestler_translate
        if (other)
            wrestler_translate_xz(other, &w->step_vec);
        w->facing = angle_add(w->facing, w->turn_step);  // angle_add
    }
    w->count_timer = (u16)(w->count_timer - 1);
    return (s16)w->count_timer < 1 ? 1 : 0;
}

// N64 0x801435B0: puts the illegal man of a tag match, on his apron or perched on his corner, into state 0x99.
// - Standing (state 1), in a tag match (g_match_type 0x200) without rule 0x40: when apron_side_ok says he is
//   in his own corner.
// - Otherwise (the turnbuckle perch), in a tag match: not the legal man (role_flags 0x08), on his team's corner
//   (dir 0 for role_flags 0x10, else 2), at step 2.
// No Mercy: apron_partner_start (0x801380F8). No difference found.
s32 apron_partner_start(Wrestler *w) {
    if (w->state == state::Standing) {
        if (!(g_match_type & match_type::Tag))
            return 0;
        if (g_match_rules & match_rules::NoTag)
            return 0;
        if (!(s8)apron_side_ok(w))
            return 0;
        wrestler_set_state_now(w, state::ApronPartnerWaiting);
        return 1;
    }
    if (!(g_match_type & match_type::Tag))
        return 0;
    if (w->role_flags & role_flags::Legal)
        return 0;
    if (w->role_flags & role_flags::TeamA) {
        if (w->dir != ring_corner::FarRight)
            return 0;
    } else if (w->dir != ring_corner::NearLeft) {
        return 0;
    }
    wrestler_set_state_now(w, state::ApronPartnerWaiting);
    w->state_step = 2;
    return 1;
}

// N64 0x8014369C: whether a wrestler is where a tag can be made from: in the ring perched on its own
// team's corner (state 10, dir 0 for team role_flags 0x10, else 2), or on the apron in its own team's
// quarter (team 0x10: +0xAC x and +0xB4 z both above 20.0; the other: both below -20.0).
// No Mercy: apron_side_ok (0x801381E0). The team bit is role_flags 0x10 and the position read is +0xAC / +0xB4
// (point_120.x / .z in types.h), where No Mercy reads pos.x / pos.z.
s32 apron_side_ok(Wrestler *w) {
    s32 own_dir = (w->role_flags & role_flags::TeamA) ? ring_corner::FarRight : ring_corner::NearLeft;
    if ((w->place_action_flags & place_action_flags::InRing) && w->state == state::TurnbucklePerch && w->dir == own_dir)  // in the ring, perched on a turnbuckle
        return 1;
    if (!(w->place_action_flags & place_action_flags::OnApron))  // not on the apron
        return 0;
    if (w->role_flags & role_flags::TeamA)
        return (f64)w->point_120.x > 20.0 && (f64)w->point_120.z > 20.0;
    return (f64)w->point_120.x < -20.0 && (f64)w->point_120.z < -20.0;
}

// N64 0x80143BD4: the partner on the apron (worker taking the context block's address):
// tag_reach_flags_update every frame.
// No Mercy: state_95_apron_partner (0x80138588). Takes the context block's address. Animations 6593 / 6594
// (partner place_action_flags 0x200), 6595 / 6596, 5925; the partner test is its +0x40 word 0x200 (No Mercy
// action_flags 0x08); C-up with partner_hold_flags 0x03 and not 0x20 goes to state 1 through wrestler_set_state_now;
// step 3 sets place_action_flags 0x40 and the end goes to state 10 through wrestler_set_state_now.
// - Step 0: 6593 (6594 when its partner has +0x40 bit 0x200), mode 2.
// - Step 1: C-up while its partner is in a hold (partner_hold_flags 0x03) without 0x20 goes to state 1,
//   else move_event.
// - Step 2: 6595 (6596 when facing 1024 or more off its corner's angle, table 0x8014E620 by dir), mode 1.
// - Step 3: place_action_flags 0x40, count_timer up, R sets reversal_flags 0x02; at the end 5925 (mode 1), state 10
//   at step 3.
void state_99_apron_partner_waiting_body(u32 ctx) {
    tag_reach_flags_update(g_cur_wrestler);  // ctx +0x08
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s32 partner = w->partner;
        if ((u32)partner >= 4) WM_UNDECOMPILED("state_99_apron_partner_waiting_body: partner slot out of range");  // the original does not check
        // ? the partner's +0x40 word (place_action_flags) bit 0x200; No Mercy tests action_flags 0x08 (down) here
        wrestler_set_anim(w, (g_wrestlers[partner].place_action_flags & place_action_flags::Down) ? 6594 : 6593, 2);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 1:
        if (g_cur_pressed & btn::CUp) {
            u8 partner_hold = w->partner_hold_flags;
            if (partner_hold & hold_flags::InHold) {  // the partner is in a hold
                if (!(partner_hold & hold_flags::NoPartnerSave)) {
                    wrestler_set_state_now(w, state::Standing);  // back to standing on the apron
                    return;
                }
            }
        }
        move_event(ctx, 0);
        return;
    case 2: {
        s32 angle_off = abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir), w->facing));  // corner-in angles (No Mercy A_CORNER_IN_ANGLES); angle_diff: No Mercy angle_diff
        wrestler_set_anim(g_cur_wrestler, (angle_off < 1024) ? 6595 : 6596, 1);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 3:
        w->place_action_flags |= place_action_flags::AtCornerPost;
        g_cur_wrestler->count_timer = (u16)(g_cur_wrestler->count_timer + 1);
        if (g_cur_pressed & btn::R)
            g_cur_wrestler->reversal_flags |= 0x2;
        w = g_cur_wrestler;
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, 5925, 1);
        wrestler_set_state_now(g_cur_wrestler, state::TurnbucklePerch);
        g_cur_wrestler->state_step = 3;
        return;
    default:
        return;
    }
}

// N64 0x80143D9C: taking the tag (worker taking the context block's address).
// No Mercy: state_93_tag_received (0x8013874C). Takes the context block's address. Facing table 0x8014E600
// by ring_zone, corner table 0x8014E620 by dir; animations 6597, 6600 / 6601, 5925; the weapon drop is
// weapon_release(w) with one argument; the end goes to state 10 through wrestler_set_state_now.
// - Step 0: placed on the apron line (apron_line_pos into pos), facing in from its side, 6597 (mode 2),
//   weapon_release.
// - Step 1: move_event, then tag_in when it returns non-zero (low byte).
// - Step 2 (a tag from the corner): 6600, or 6601 when facing 1024 or more off its corner's angle (mode 2),
//   weapon_release.
// - Step 3, at the end: tag_in, 5925 (mode 2), state 10 at step 3, count_timer 0.
void state_97_tag_received_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        apron_line_pos(w, &w->pos);
        g_cur_wrestler->facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)(s32)g_cur_wrestler->ring_zone);  // facing in (No Mercy A_SIDE_IN_ANGLES)
        wrestler_set_anim(g_cur_wrestler, 6597, 2);
        weapon_release(g_cur_wrestler);  // No Mercy weapon_release(w, 0)
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 1:
        if ((u8)move_event(ctx, 0))
            tag_in(g_cur_wrestler);
        return;
    case 2: {
        s32 angle_off = abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)(s32)w->dir), w->facing));  // corner-in angles; angle_diff: No Mercy angle_diff
        wrestler_set_anim(g_cur_wrestler, (angle_off < 1024) ? 6600 : 6601, 2);
        weapon_release(g_cur_wrestler);  // No Mercy weapon_release(w, 0)
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    }
    case 3:
        if (w->anim_frames_left > 0)
            return;
        tag_in(w);
        wrestler_set_anim(g_cur_wrestler, 5925, 2);
        wrestler_set_state_now(g_cur_wrestler, state::TurnbucklePerch);
        g_cur_wrestler->state_step = 3;
        g_cur_wrestler->count_timer = 0;
        return;
    default:
        return;
    }
}

// N64 0x80143FE4: the tagged-in partner becomes the legal man.
// No Mercy: tag_in (0x80138994). No difference found beyond the masks (legal role_flags 0x08, the bit it clears
// 0x04, tag_place_flags 0x04) and offsets; the slot is read unsigned (lbu) and the second opponent pick is
// written as slot ^ 3.
// - role_flags 0x08 moves to it from the partner (who gets tag_place_flags 0x04); tag_state = 0, tag_health =
//   health.
// - role_flags 0x04 moves to the partner when the two differ.
// - The opponent is re-picked (slot ^ 2, or slot ^ 3 when that one is empty or not legal) and that
//   opponent and its partner (opponent ^ 1) now face this wrestler, when in play.
void tag_in(Wrestler *w) {
    w->role_flags |= role_flags::Legal;  // legal
    s32 partner_slot = w->partner;
    if ((u32)partner_slot >= 4) WM_UNDECOMPILED("tag_in: partner slot out of range");  // the original does not check
    Wrestler *partner = &g_wrestlers[partner_slot];
    partner->role_flags &= (u8)~role_flags::Legal;
    partner->tag_place_flags |= tag_place_flags::TaggedOut;  // tagged out
    w->tag_state = 0;
    w->tag_health = w->health;
    u8 flags = w->role_flags;
    if ((flags & role_flags::CpuControlled) != (partner->role_flags & role_flags::CpuControlled)) {
        w->role_flags = flags & (u8)~role_flags::CpuControlled;
        partner->role_flags |= role_flags::CpuControlled;
    }
    u8 slot = (u8)w->slot;
    w->opponent = (s8)(slot ^ 2);
    s32 opponent_slot = (s8)(slot ^ 2);
    if ((u32)opponent_slot >= 4) WM_UNDECOMPILED("tag_in: opponent slot out of range");  // the original does not check
    if (g_wrestlers[opponent_slot].roster_id == -1 || !(g_wrestlers[opponent_slot].role_flags & role_flags::Legal))  // No Mercy roster_id: empty slot; not legal
        w->opponent = (s8)(slot ^ 3);
    opponent_slot = w->opponent;
    if ((u32)opponent_slot >= 4) WM_UNDECOMPILED("tag_in: opponent slot out of range");  // the original does not check
    if (g_wrestlers[opponent_slot].roster_id != -1)
        g_wrestlers[opponent_slot].opponent = (s8)(u8)w->slot;
    s32 opp_partner = (s8)((u8)w->opponent ^ 1);
    if ((u32)opp_partner >= 4) WM_UNDECOMPILED("tag_in: opponent partner slot out of range");  // the original does not check
    if (g_wrestlers[opp_partner].roster_id != -1)
        g_wrestlers[opp_partner].opponent = (s8)(u8)w->slot;
}

// N64 0x80144248: whether the tag rules let the wrestler be in the ring now (1) or not (0); illegal_check's
// tag case, also read by ai_tag_help_check.
// No Mercy: tag_may_be_in_ring (0x80138BE0). No difference found beyond the masks (legal role_flags 0x08, partner
// hold 0x03, its 0x20).
// - The legal man may.
// - With the partner in a hold (partner_hold_flags 0x03) it may unless that hold has 0x20.
// - Else wrestler_may_act (low byte), then may_stay_inside (low byte).
s32 tag_may_be_in_ring(Wrestler *w) {
    if (w->role_flags & role_flags::Legal)  // legal
        return 1;
    u8 partner_hold = w->partner_hold_flags;
    if (partner_hold & hold_flags::InHold)  // the partner is in a hold
        return (partner_hold & hold_flags::NoPartnerSave) ? 0 : 1;
    if ((u8)wrestler_may_act(w))
        return 1;
    if ((u8)may_stay_inside(w))
        return 1;
    return 0;
}

// N64 0x801442C4: whether an illegal man may stay in the ring.
// No Mercy: may_stay_inside (0x80138C54). No difference found beyond the masks (match type 0x200, rule
// 0x40, legal 0x08, partner hold 0x03, end_flags 0x01, in the ring 0x08, tag_place_flags 0x04 / 0x02).
// - Always outside tag rules, for the legal man, or while its partner is in a hold (partner_hold_flags 0x03).
// - Otherwise only while some wrestler in play (not out, not legal, in the ring) has tag_place_flags 0x04 and
//   not 0x02.
s32 may_stay_inside(Wrestler *w) {
    if (!(g_match_type & match_type::Tag))  // not a tag match
        return 1;
    if (g_match_rules & match_rules::NoTag)  // no tag rule
        return 1;
    if (w->role_flags & role_flags::Legal)  // legal
        return 1;
    if (w->partner_hold_flags & hold_flags::InHold)  // the partner is in a hold
        return 1;
    for (s16 k = 0; k < 4; k++) {
        Wrestler *other = &g_wrestlers[k];
        if (other->roster_id == -1)  // No Mercy roster_id: empty slot
            continue;
        if (other->end_flags & end_flags::Out)  // out
            continue;
        if (other->role_flags & role_flags::Legal)  // legal
            continue;
        if (!(other->place_action_flags & place_action_flags::InRing))  // not in the ring
            continue;
        u8 idle = other->tag_place_flags;
        if ((idle & tag_place_flags::TaggedOut) && !(idle & tag_place_flags::OutOfPlaceTooLong))
            return 1;
    }
    return 0;
}

// N64 0x800EF228: state 0x02, the apron corner walk: on the apron (place_action_flags 0x10) sliding round the corner,
// 5685 with pose_flags 0x04 (the other way round) or 5686, mode 0; off the apron 6490 with pose_flags 0x04 or 6491,
// mode 14, for 3 spirit. Then the animation's events (move_event); on the cage wall (place_action_flags 0x80) ring_zone
// follows dir every frame and, on an event, the wrestler faces dir's side angle.
// No Mercy: state_02_apron_corner_walk (0x8010E550). No Mercy has only the apron path (11795 / 11796, mode
// 0) and runs move_event only at step 1. Here:
// - step 0 falls into step 1;
// - an off-apron path (6490 / 6491, mode 14, wrestler_add_spirit -3) is added;
// - with place_action_flags 0x80 ring_zone = dir and, when move_event fires, facing = A_SIDE_ANGLES[dir].
// - Step 0: the animation by place_action_flags 0x10 and pose_flags 0x04; step 1; falls into step 1.
// - Step 1: place_action_flags 0x80: ring_zone = dir; move_event 0; when it returns non-zero (low byte) and location
//   0x80: facing = the side's angle.
void state_02_apron_corner_walk() {
    Wrestler *w = g_cur_wrestler;
    s16 step = w->state_step;
    if (step == 0) {
        if (w->place_action_flags & place_action_flags::OnApron) {  // on the apron
            wrestler_set_anim(w, (w->pose_flags & pose_flags::CounterClockwise) ? 5685 : 5686, 0);
        } else {
            wrestler_set_anim(w, (w->pose_flags & pose_flags::CounterClockwise) ? 6490 : 6491, 14);
            wrestler_add_spirit(w, -3);
        }
        w->state_step = (s16)(w->state_step + 1);
    } else if (step != 1) {
        return;
    }
    if (w->place_action_flags & place_action_flags::CageWall)  // on the cage wall
        w->ring_zone = w->dir;  // lhu / sh: the halfword copied
    if (!(s8)move_event(A_CUR_SLOT, 0))  // the context block at 0x801588F0
        return;
    if (w->place_action_flags & place_action_flags::CageWall)
        w->facing = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir);
}

// N64 0x800F3B28: state 0x89, walking back to the ring to climb in: the handler only passes the context block
// (0x801588F0) to its worker (0x8012C5B8, named state_89_walk_to_climb_body in the symbols).
// No Mercy: state_7E_walk_to_climb (0x8011F2D0). No Mercy's table points at the worker itself, which takes the
// context record; here a 0x20-byte handler passes the context block's address.
void state_89_walk_to_climb() {
    state_89_walk_to_climb_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F42D0: state 0x96, the illegal man walking back to its corner: the handler only passes the context
// block (0x801588F0) to its worker (0x8012CBF8, named state_96_illegal_man_return_body in the symbols).
// No Mercy: state_92_illegal_return (0x8011F8D8). No Mercy's table points at the worker itself, which takes the
// context record; here a 0x20-byte handler passes the context block's address.
void state_96_illegal_man_return() {
    state_96_illegal_man_return_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4310: state 0x98, tagging out: the handler only passes the context block (0x801588F0) to its
// worker (0x80143F00, in this file: steps 0 / 2 set 6598 mode 2 and pair_scripted_place with the partner,
// as No Mercy's state_94_tag_out).
// No Mercy: state_94_tag_out (0x801388B0). No Mercy's table points at the worker itself, which takes the
// context record; here a 0x20-byte handler passes the context block's address.
void state_98_tag_out() {
    state_98_tag_out_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4350: state 0x9A, leaving the ring after a lost fall: the handler only passes the context block
// (0x801588F0) to its worker (0x8012C6A4, in this file: dir = ring_zone_of, then turn toward the side and
// walk_step with the side's d-pad, as No Mercy's state_96_leave_after_fall).
// No Mercy: state_96_leave_after_fall (0x8011F3A4). No Mercy's table points at the worker itself, which takes
// the context record; here a 0x20-byte handler passes the context block's address.
void state_9A_leave_after_fall() {
    state_9A_leave_after_fall_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800F4BB0: state 0xAA, a ringside ally or run-in who may not stay walking out: it passes the context block
// (0x801588F0) to its worker (0x8012C774, in this file: the side by ring_zone_of and the slot, as No Mercy's
// state_A4_illegal_leave).
// No Mercy: state_A4_illegal_leave (0x8011F470). No Mercy's table points at the worker itself, which takes the
// context record; here a 0x20-byte handler passes the context block's address.
void state_AA_illegal_man_leave() {
    state_AA_illegal_man_leave_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x8012C5B8: walking back to the ring to climb in, facing its opponent (the worker of state 0x89); takes
// the context block (0x801588F0).
// No Mercy: state_7E_walk_to_climb (0x8011F2D0). walk_step gets flags 0 (No Mercy 2) and a fourth argument
// (the context block's word +0x30); before climbing (state 0x7A) dir is set to ring_zone_of(point_120).
// - Every frame: place_action_flags 0x01 (No Mercy's action_flags Busy).
// - Step 0: drops any weapon (weapon_release); dir = the 8-way direction back toward the ring centre from pos;
//   step 1.
// - Step 1: turns toward the opponent (ctx +0x38, 341, 0x200); walk_step with dir's d-pad (0x8014E670); when
//   it arrives: dir = the ring zone of point_120, state 0x7A (climb_onto).
void state_89_walk_to_climb_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    w->place_action_flags |= place_action_flags::Busy;  // busy (No Mercy action_flags Busy)
    s16 step = w->state_step;
    if (step == 0) {
        weapon_release(w);  // No Mercy weapon_release(w, 0)
        w->dir = (s16)angle_dir8_back(vec_xz_angle(w->pos.x, w->pos.z));
        w->state_step = (s16)(w->state_step + 1);
    } else if (step == 1) {
        wrestler_turn_toward(w, mem_s32(ctx + 0x38), 341, 512);  // ctx +0x38: the angle to the opponent
        // ? the original also passes a3 = the context block's word +0x30 (the distance to the opponent);
        // walk_step never reads a3
        if ((u16)walk_step(ctx, mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)w->dir), 0)) {  // d-pad by dir8
            w->dir = (s16)ring_zone_of(&w->point_120);
            wrestler_set_state_now(w, state::ClimbOnto);
        }
    }
}

// N64 0x8012CBF8: the illegal man walking back to its corner (the worker of state 0x96); takes the context
// block (0x801588F0). As soon as it may act it goes back to state 1.
// No Mercy: state_92_illegal_return (0x8011F8D8).
// - Adds health_regen(w, 1) and spirit_update(w, opponent, 1) each frame.
// - In the ring the walk heads along step_vec's own angle (anim_pick by it), the keep_in_bounds result is
//   ignored, the corner test is nearest_corner(w, none, 3) with no wall-zone test, and dir = the ring zone
//   before the drop (0x79).
// - On the apron dir = ring_zone before the drop.
// - On the floor (place_action_flags 0x20 only) the side is ring_zone_of(pos), the targets use 170 / 528 (No Mercy
//   180 / 530), there are no path segments, the climb (0x7A) sets dir = the side, and the walk is
//   turn_toward + step_vec + anim_pick with no wall stop.
// The steps:
// - may act (low byte): state 1.
// - down_count = 0; health_regen(w, 1); spirit_update(w, opponent, 1).
// - In the ring (place_action_flags 0x08): toward the team's corner (angle_to_corner 0 for role_flags 0x10, else 2),
//   aimed 170 off it (the sign by team and whether point_120 is in ring zone 0 or 3), at walk speed; anim_pick by
//   the step's angle (mode 3); turns toward the corner; slide 2.0, kept in bounds; at that corner
//   (nearest_corner 3): dir = the zone, state 0x79 (drop_down), weapon dropped.
// - On the apron (place_action_flags 0x10): dir = ring_zone, state 0x79.
// - On the floor (place_action_flags 0x20): toward a point by ring_zone_of(pos) and team; within 10.0 (and not
//   end_flags 0x01): dir = the side, state 0x7A (climb_onto); else turn toward it and step at walk speed.
void state_96_illegal_man_return_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    if ((s8)wrestler_may_act(w)) {
        wrestler_set_state_now(w, state::Standing);
        return;
    }
    w->down_count = 0;
    health_regen(w, 1);
    spirit_update(w, g_cur_opponent, 1);  // ctx +0x0C: the opponent's record (mode 1 reads its +0x40)
    u16 location = w->place_action_flags;
    if (location & place_action_flags::InRing) {  // in the ring
        s16 zone = (s16)ring_zone_of(&w->point_120);
        s16 corner;
        s32 aim_offset;
        bool in_zone_0_or_3 = zone == ring_side::Far || zone == ring_side::Left;
        if (w->role_flags & role_flags::TeamA) {  // team
            corner = ring_corner::FarRight;
            aim_offset = in_zone_0_or_3 ? -170 : 170;
        } else {
            corner = ring_corner::NearLeft;
            aim_offset = in_zone_0_or_3 ? 170 : -170;
        }
        s32 heading = angle_add(angle_to_corner(w, corner), aim_offset);  // angle_add(angle to the corner, aim)
        f32 speed = walk_speed(w, nullptr, 0);
        vec_from_angle(heading, speed, &w->step_vec);
        s32 step_angle = vec_xz_angle(w->step_vec.x, w->step_vec.z);
        wrestler_translate_xz(w, &w->step_vec);  // wrestler_translate
        wrestler_set_anim(w, anim_pick(ctx, 0, step_angle), 3);
        wrestler_turn_toward(w, angle_to_corner(w, corner), 341, 0);
        wrestler_slide_b(w, 2.0f);
        keep_in_bounds_self(w, 1.0f, 0, 2);  // the result is not used
        if ((s16)nearest_corner(w, nullptr, 3) != corner)  // the corner it is at
            return;
        w->dir = zone;
        wrestler_set_state_now(w, state::DropDown);
        weapon_release(w);  // No Mercy weapon_release(w, 0)
        return;
    }
    if (location & place_action_flags::OnApron) {  // on the apron
        w->dir = w->ring_zone;  // lhu / sh
        wrestler_set_state_now(w, state::DropDown);
        return;
    }
    if (!(location & place_action_flags::OnFloor))
        return;
    s32 side = ring_zone_of(&w->pos);
    Vec3 target;
    target.y = 0.0f;  // ? the original never writes y (sp+20); vec_xz_offset reads only x and z
    if (w->role_flags & role_flags::TeamA) {  // team
        switch ((s16)side) {
        case ring_side::Far: target.x = 170.0f; target.z = 310.0f; break;
        case ring_side::Right: target.x = 310.0f; target.z = 170.0f; break;
        case ring_side::Near: target.x = 528.0f; target.z = -310.0f; break;
        case ring_side::Left: target.x = -310.0f; target.z = 528.0f; break;
        default:
            // ? not reached: ring_zone_of masks with & 3. On another value the original goes on with x (sp+16)
            // and z (sp+24) unwritten this frame: stale stack the decomp cannot reproduce.
            WM_UNDECOMPILED("state_96_illegal_man_return_body: a floor side outside 0-3");
            target.x = 0.0f;
            target.z = 0.0f;
            break;
        }
    } else {
        switch ((s16)side) {
        case ring_side::Far: target.x = -528.0f; target.z = 310.0f; break;
        case ring_side::Right: target.x = 310.0f; target.z = -528.0f; break;
        case ring_side::Near: target.x = -170.0f; target.z = -310.0f; break;
        case ring_side::Left: target.x = -310.0f; target.z = -170.0f; break;
        default:
            // ? not reached (see above).
            WM_UNDECOMPILED("state_96_illegal_man_return_body: a floor side outside 0-3");
            target.x = 0.0f;
            target.z = 0.0f;
            break;
        }
    }
    f32 to_target[4];  // dx, xz distance, dz, then the angle as an s32
    vec_xz_offset(&w->point_120, &target, to_target);
    if (!(w->end_flags & end_flags::Out) && (f64)to_target[1] < 10.0) {
        w->dir = (s16)side;
        wrestler_set_state_now(w, state::ClimbOnto);
        return;
    }
    s32 angle;
    std::memcpy(&angle, &to_target[3], 4);  // lw sp+44: the angle word
    f32 speed = walk_speed(w, nullptr, 0);
    wrestler_turn_toward(w, angle, 341, 0);
    vec_from_angle(angle, speed, &w->step_vec);
    s32 step_angle = vec_xz_angle(w->step_vec.x, w->step_vec.z);
    wrestler_translate_xz(w, &w->step_vec);  // wrestler_translate
    wrestler_set_anim(w, anim_pick(ctx, 0, step_angle), 3);
    wrestler_slide_b(w, 2.0f);
    keep_in_bounds_self(w, 1.0f, 0, 2);
}

// N64 0x800F4DB0: state 0xBA, running to the side: the handler only passes the context block (0x801588F0) to
// its worker, state_BA_run_to_side_point_body (0x8011DA18).
void state_BA_run_to_side_point() {
    state_BA_run_to_side_point_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x8012C6A4: the worker of state 0x9A (leave after a fall), given the context block (0x801588F0).
// - Always: place_action_flags 0x01.
// - Step 0: takes dir from ring_zone_of(point_120).
// - Step 1: turns toward that side's angle (341 a frame) and walks with that side's d-pad bits, and drops down
//   (state 0x79) once walk_step returns any wall bit (the bounds stopped him).
// No Mercy: state_96_leave_after_fall (0x8011F3A4).
void state_9A_leave_after_fall_body(u32 ctx) {
    g_cur_wrestler->place_action_flags |= place_action_flags::Busy;  // ctx +0x08
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        g_cur_wrestler->dir = (s16)ring_zone_of(&w->point_120);
        g_cur_wrestler->state_step++;
        return;
    case 1:
        wrestler_turn_toward(w, mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir), 341, 0);
        // 0x8014E630: the side d-pad bits by ring zone (u16). The asm also loads ctx +0x30 into a3; walk_step
        // does not read it.
        if ((u16)walk_step(ctx, mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)g_cur_wrestler->dir), 0))
            wrestler_set_state_now(g_cur_wrestler, state::DropDown);
        return;
    default:
        return;
    }
}

// N64 0x8012C774: the worker of state 0xAA (a ringside ally or run-in who may not stay leaves the ring), given the
// context block (0x801588F0).
// - Step 0: takes the zone from ring_zone_of(point_120) and maps it by the slot into dir (slot 2: zone 0 -> 3,
//   1 -> 2; other slots: 2 -> 1, 3 -> 0; anything else kept).
// - Step 1: turns toward that side's angle (341 a frame), walks with that side's d-pad bits, and drops down
//   (state 0x79) once the walk's result has them.
// No Mercy: state_A4_illegal_leave (0x8011F470).
void state_AA_illegal_man_leave_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0: {
        s32 zone = ring_zone_of(&w->point_120);
        s32 side = zone;
        if (g_cur_slot == 2) {  // ctx +0x00
            if ((s16)zone == ring_side::Far)
                side = ring_side::Left;
            else if ((s16)zone == ring_side::Right)
                side = ring_side::Near;
        } else {
            if ((s16)zone == ring_side::Near)
                side = ring_side::Right;
            else if ((s16)zone == ring_side::Left)
                side = ring_side::Far;
        }
        g_cur_wrestler->dir = (s16)side;
        g_cur_wrestler->state_step++;
        return;
    }
    case 1: {
        wrestler_turn_toward(w, mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)w->dir), 341, 0);
        // 0x8014E630: the side d-pad bits by ring zone (u16). The asm also loads ctx +0x30 into a3; walk_step
        // does not read it.
        u32 moved = walk_step(ctx, mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)g_cur_wrestler->dir), 0);
        w = g_cur_wrestler;
        if (mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)w->dir) & moved)
            wrestler_set_state_now(w, state::DropDown);
        return;
    }
    default:
        return;
    }
}

// N64 0x80143778: the tag (1 when made). Only in tag matches (g_match_type 0x200) without rule 0x40, with a
// partner. `buttons` is the held word (the callers pass g_cur_buttons).
// No Mercy: tag_try_partner (0x801382BC). Takes (w, buttons) instead of the context record; apron_side_ok is
// inlined (twice) and dist_between is dist_between (reach 100, No Mercy 130); the legal bit is role_flags 0x08
// and the team bit 0x10 (No Mercy 0x10 / 0x20); the partner's in-ring standing test is state 1 with location
// 0x08.
// - The legal man in the ring tags a partner on its own apron quarter (or perched on its own corner) within
//   reach: when the partner holds its hand out (tag_place_flags 0x08) and the d-pad held points at the partner's
//   side (0x8014E630 by ring_zone), or (tag_place_flags 0x10) the d-pad holds both bits toward the own corner
//   (0x8014E640, then from step 2).
// - Otherwise (not the legal man) a wrestler on its own apron quarter within reach of the partner tags it when
//   the partner stands (1) in the ring: from step 2 when perched on the corner (state 10), else from the apron.
s32 tag_try_partner(Wrestler *w, u16 buttons) {
    if (!(g_match_type & match_type::Tag))  // tag match
        return 0;
    if (g_match_rules & match_rules::NoTag)  // tags off
        return 0;
    if (w->partner == w->slot)
        return 0;
    if ((u32)w->partner >= 4) WM_UNDECOMPILED("tag_try_partner: partner slot");  // the original does not check
    Wrestler *partner = &g_wrestlers[w->partner];
    if ((w->place_action_flags & place_action_flags::InRing) && (w->role_flags & role_flags::Legal)) {  // in the ring, the legal man
        // the partner where a tag can be made from (No Mercy apron_side_ok, inlined)
        s32 side_ok;
        if ((partner->place_action_flags & place_action_flags::InRing) && partner->state == state::TurnbucklePerch &&
            partner->dir == ((partner->role_flags & role_flags::TeamA) ? ring_corner::FarRight : ring_corner::NearLeft)) {  // perched on its own corner
            side_ok = 1;
        } else if (!(partner->place_action_flags & place_action_flags::OnApron)) {  // not on the apron
            side_ok = 0;
        } else if (partner->role_flags & role_flags::TeamA) {
            side_ok = (20.0 < (f64)partner->point_120.x) && (20.0 < (f64)partner->point_120.z);
        } else {
            side_ok = ((f64)partner->point_120.x < -20.0) && ((f64)partner->point_120.z < -20.0);
        }
        if (side_ok && (u8)dist_between(w, partner)) {
            if ((partner->tag_place_flags & tag_place_flags::TagReachSide) &&
                (mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)partner->ring_zone) & buttons)) {  // d-pad bits by side
                tag_exchange(w, partner, 0);
                return 1;
            }
            if (partner->tag_place_flags & tag_place_flags::TagReachCorner) {
                // the corner's d-pad pair (0x8014E640: team 0x10 first, the other team at +4)
                u16 corner_dpad = mem_u16(A_CORNER_DPAD + ((w->role_flags & role_flags::TeamA) ? 0u : 4u));
                if ((corner_dpad & buttons) == corner_dpad) {
                    tag_exchange(w, partner, 1);
                    return 1;
                }
            }
        }
    }
    if (w->role_flags & role_flags::Legal)  // the legal man never tags from outside
        return 0;
    // w where a tag can be made from (No Mercy apron_side_ok, inlined)
    s32 side_ok;
    if ((w->place_action_flags & place_action_flags::InRing) && w->state == state::TurnbucklePerch &&
        w->dir == ((w->role_flags & role_flags::TeamA) ? ring_corner::FarRight : ring_corner::NearLeft)) {
        side_ok = 1;
    } else if (!(w->place_action_flags & place_action_flags::OnApron)) {
        side_ok = 0;
    } else if (w->role_flags & role_flags::TeamA) {
        side_ok = (20.0 < (f64)w->point_120.x) && (20.0 < (f64)w->point_120.z);
    } else {
        side_ok = ((f64)w->point_120.x < -20.0) && ((f64)w->point_120.z < -20.0);
    }
    if (!side_ok)
        return 0;
    if (!(u8)dist_between(w, partner))
        return 0;
    if (partner->state != state::Standing)  // stand
        return 0;
    if (!(partner->place_action_flags & place_action_flags::InRing))  // in the ring
        return 0;
    if (w->state == state::TurnbucklePerch) {  // turnbuckle perch
        tag_exchange(w, partner, 1);
        return 1;
    }
    if (!(w->place_action_flags & place_action_flags::OnApron))  // on the apron
        return 0;
    tag_exchange(w, partner, 0);
    return 1;
}

// N64 0x80143AE4: the two wrestlers' point_120 within 100 of each other (the tag's reach).
// No Mercy: dist_between (0x801384A0). The reach is 100 (No Mercy 130); the distance comes from
// vec_xz_offset with no record (No Mercy dist_to).
s32 dist_between(Wrestler *a, Wrestler *b) {
    return (f64)vec_xz_offset(&a->point_120, &b->point_120, nullptr) < 100.0 ? 1 : 0;
}

// N64 0x80143B2C: the tag: the legal man (role_flags 0x08) goes to 152 (tagging out), the other to 151 (taking
// the tag), both place_action_flags 0x01, b's update_flags 0x02; `at_step2` starts both at step 2.
// No Mercy: tag_exchange (0x801384E4). States 152 / 151 (No Mercy 0x94 / 0x93), the legal bit 0x08 (No Mercy
// 0x10), the busy bit in place_action_flags (+0x40) 0x01 (No Mercy action_flags 0x01); a's role_flags is read again
// after the first state change.
void tag_exchange(Wrestler *a, Wrestler *b, s16 at_step2) {
    wrestler_set_state(a, (a->role_flags & role_flags::Legal) ? state::TagOut : state::TagReceived);  // tag out / tag received (No Mercy wrestler_set_state)
    a->place_action_flags |= place_action_flags::Busy;
    wrestler_set_state(b, (a->role_flags & role_flags::Legal) ? state::TagReceived : state::TagOut);
    b->place_action_flags |= place_action_flags::Busy;
    b->update_flags |= update_flags::Updated;
    if (at_step2 != 0) {
        a->state_step = 2;
        b->state_step = 2;
    }
}

// N64 0x80143F00: the worker of state 0x98 (state_98_tag_out passes the context block): tagging out.
// No Mercy: state_94_tag_out (0x801388B0). Takes the context block's address; 6598 (No Mercy 12924);
// weapon_release takes only the wrestler (No Mercy: and 0). Both games pass pair_scripted_place a third 0.
// - Step 0 or 2: 6598 (mode 2) placed against the partner (pair_scripted_place), the weapon dropped, the next
//   step.
// - Steps 1 and 3: the slide (pair_slide_step, its result dropped) and the events.
void state_98_tag_out_body(u32 ctx) {
    switch (g_cur_wrestler->state_step) {  // ctx +0x08
    case 0:
    case 2:
        wrestler_set_anim(g_cur_wrestler, 6598, 2);
        if ((u32)g_cur_wrestler->partner >= 4) WM_UNDECOMPILED("state_98_tag_out_body: partner slot");  // the original does not check
        pair_scripted_place(g_cur_wrestler, &g_wrestlers[g_cur_wrestler->partner], 0);
        weapon_release(g_cur_wrestler);  // No Mercy weapon_release(w, 0)
        g_cur_wrestler->state_step++;
        return;
    case 1:
    case 3:
        pair_slide_step(g_cur_wrestler, nullptr);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x801443E4: re-picks w's opponent from its partner's pair: with the partner as the attacker of a pin,
// hold or carry (states 71, 75, 77, 138, 140) the opponent is the partner's opponent's partner; as the
// defender (72, 76, 78, 139, 141) the partner's opponent. Otherwise (or with no partner) nothing changes.
// No Mercy: partner_in_move (0x80138D40).
void partner_in_move(Wrestler *w) {
    if (w->slot == w->partner)
        return;
    if ((u32)w->partner >= 4) WM_UNDECOMPILED("partner_in_move: partner slot");  // the original does not check
    Wrestler *partner = &g_wrestlers[w->partner];
    switch ((s16)((u16)partner->state - state::PinAttacker)) {  // lhu of the state; the table covers 71-141
    case state::PinAttacker - state::PinAttacker:          // 71: pin attacker
    case state::GroundHoldAttacker - state::PinAttacker:   // 75: hold
    case state::PinFromMoveAttacker - state::PinAttacker:  // 77: pin attacker
    case state::RearHoldAttacker - state::PinAttacker:     // 138: hold from behind
    case state::CarryAttacker - state::PinAttacker:        // 140: carry
        if ((u32)partner->opponent >= 4) WM_UNDECOMPILED("partner_in_move: opponent slot");  // the original does not check
        w->opponent = g_wrestlers[partner->opponent].partner;
        return;
    case state::PinDefender - state::PinAttacker:          // 72: pin defender
    case state::GroundHoldDefender - state::PinAttacker:   // 76: held
    case state::PinFromMoveDefender - state::PinAttacker:  // 78: pin defender
    case state::RearHoldDefender - state::PinAttacker:     // 139: held from behind
    case state::CarryDefender - state::PinAttacker:        // 141: carried
        w->opponent = partner->opponent;
        return;
    default:
        return;
    }
}

// N64 0x8014A858: C-up pressed: the tag (tag_try_partner with the buttons held); 1 when made.
// Resembles No Mercy's input_tag (0x8013F5D4), which the group does not pair.
// No Mercy: input_tag (0x8013F5D4).
s32 input_tag(u32 ctx) {
    (void)ctx;  // the context block at 0x801588F0: self +0x08, buttons +0x1C, pressed +0x1E
    if (!(g_cur_pressed & btn::CUp))  // C-up
        return 0;
    return (u8)tag_try_partner(g_cur_wrestler, g_cur_buttons) ? 1 : 0;
}
}  // namespace wm2000
