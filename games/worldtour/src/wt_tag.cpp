// wt_tag.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_tag.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800A581C: moves the whole wrestler (wrestler_translate) so that pos meets point_120 (the pelvis).
// Revenge: wrestler_move_pos_to_pelvis (0x800A7328). No difference found (the difference comes from vec_sub,
// Revenge's vec_sub: point_120 - pos in x, z and y).
void wrestler_move_pos_to_pelvis(Wrestler *w) {
    Vec3 offset;  // sp+24
    vec_sub(&w->pos, &w->point_120, &offset);  // offset = point_120 - pos
    wrestler_translate(w, &offset);
}

// N64 0x800AEE48: state 0x62, walking back to the ring and climbing in: runs its body.
// Revenge: state_70_walk_to_climb (0x800A4F9C). No difference found (the body is state_62_walk_to_climb_body,
// 0x800C20E8).
void state_62_walk_to_climb() {
    state_62_walk_to_climb_body();
}

// N64 0x800B0238: state 0x70, the illegal tag partner going back to the apron: runs its body.
// Revenge: state_7E_illegal_man_return (0x800A5EA8). No difference found (the body is
// state_70_illegal_man_return_body, 0x800C23D0).
void state_70_illegal_man_return() {
    state_70_illegal_man_return_body();
}

// N64 0x800B0260: state 0x71, tagging in: runs its body.
// Revenge: state_7F_tag_received (0x800A5EC4). No difference found (the body is state_71_tag_received_body,
// 0x800DE938).
void state_71_tag_received() {
    state_71_tag_received_body();
}

// N64 0x800B0288: state 0x72, tagging out: runs its body.
// Revenge: state_80_tag_out (0x800A5EE0). No difference found (the body is state_72_tag_out_body, 0x800DEB40).
void state_72_tag_out() {
    state_72_tag_out_body();
}

// N64 0x800B02B0: state 0x73, the apron partner reaching for the tag: runs its body.
// Revenge: state_81_apron_partner_waiting (0x800A5EFC). No difference found (the body is
// state_73_apron_partner_waiting_body, 0x800DE680).
void state_73_apron_partner_waiting() {
    state_73_apron_partner_waiting_body();
}

// N64 0x800D6EA0: places a wrestler for a scripted paired animation against `other`, by its state: sets
// step_vec (x, z) to cover the way to a target in `frames` frames, count_timer = frames and turn_step to
// reach the facing `face` in that time (pair_slide_step then plays it out).
// Revenge: pair_scripted_place (0x800D7E80). Same shape (one switch on the state setting a target directly
// or as base + offset turned by `along`, a facing and a frame count, then the same tail), with fewer states:
// - States here: 0x09, 0x0C / 0x0E, 0x45, 0x49, 0x52, 0x54, 0x55, 0x56, 0x58, 0x6D, 0x6F, 0x72. Nothing for
//   Revenge's 0x18, 0x34, 0x4B, 0x59 (its own), 0x5D, 0x5E, 0x60-0x62 (as such), 0x65, 0x66, 0x73, 0x7C,
//   0x86.
// - 0x45 (strike exchange): 130 by default; the move's next_slot picks 100 / 73.5 / 53.5 (136-144, 1-58,
//   61-71) only with state_flags 0x8, and the base is the other's point_120 only at step 7 or with
//   state_flags 0x8 and a next_slot; otherwise the other's pos.
// - 0x6D is placed like Revenge's 0x7B (corner, 91.92 in 10 frames), not like Revenge's 0x7C.
// - 0x6F (crowd weapon): to +-442 along its side by dir, facing the side's angle; no 0x2000 bit, no 119.
// - 0x72 (tag out): before step 2 along the partner's facing (facing back at it), not its side's angle.
// - 0x56 picks the side's angle with hit_flags 0x800 (Revenge: its FromBehind bit), else the inward angle.
// - Tail: wrestler_move_pos_to_pelvis; target = base + offset turned by `along` (when an offset is used);
//   step_vec = (target - pos) / frames in x and z; turn_step = angle_diff(face, facing) / frames;
//   count_timer = frames.
// The tables at 0x800E6FF0-0x800E706F are laid out as Revenge's 0x800E3C50-0x800E3CCF: 0x800E6FF0 x / z
// per dir (8 bytes each; entry 0 is (230, 230), a ring corner), then s32[4] each: 0x800E7030 the side's
// angle (Revenge's A_SIDE_ANGLES), 0x800E7040 the side's inward angle (A_FACING_QUADRANT_ANGLES; Revenge's
// A_SIDE_IN_ANGLES), 0x800E7050 the corner's outward angle (A_CORNER_OUT_ANGLES), 0x800E7060 the corner's
// inward angle (A_CORNER_IN_ANGLES).
void pair_scripted_place(Wrestler *w, Wrestler *other) {
    // The original never writes the y of these three (sp+40, sp+56, sp+72); point_at_offset and vec_xz_step
    // read x and z only.
    Vec3 target = {0.0f, 0.0f, 0.0f};  // sp+36
    Vec3 offset = {0.0f, 0.0f, 0.0f};  // sp+52
    Vec3 base = {0.0f, 0.0f, 0.0f};    // sp+68
    s32 along = 0;                     // sp+84
    s32 face = 0;                      // sp+88
    s16 use_offset = 1;                // sp+92
    s16 frames = 0;                    // sp+94
    switch (w->state) {
    case state::TurnbucklePerch:  // 0x09
        // At its corner (0x800E6FF0 x / z by dir), 73.54 out along the corner's inward angle, facing out,
        // in 8 frames.
        offset.x = 0.0f;
        offset.z = 73.53910827636719f;  // f32 at 0x800E8FC8
        base.x = mem_f32(A_RING_CORNERS + 8 * (s32)w->dir);
        base.z = mem_f32(A_RING_CORNERS_Z + 8 * (s32)w->dir);
        frames = 8;
        face = mem_s32(A_CORNER_OUT_ANGLES + 4 * (s32)w->dir);   // the corner's outward angle
        along = mem_s32(A_CORNER_IN_ANGLES + 4 * (s32)w->dir);  // the corner's inward angle
        break;
    case state::CatchFlyerAttacker:  // 0x6D (state_6D_catch_flyer_attacker)
        // As 0x09, 91.92 out in 10 frames.
        offset.x = 0.0f;
        offset.z = 91.92388153076172f;  // f32 at 0x800E8FCC
        base.x = mem_f32(A_RING_CORNERS + 8 * (s32)w->dir);
        base.z = mem_f32(A_RING_CORNERS_Z + 8 * (s32)w->dir);
        frames = 10;
        face = mem_s32(A_CORNER_OUT_ANGLES + 4 * (s32)w->dir);   // the corner's outward angle
        along = mem_s32(A_CORNER_IN_ANGLES + 4 * (s32)w->dir);  // the corner's inward angle
        break;
    case state::CatchWhippedRunnerDefender:  // 0x49
        // 80 in front of the other's point_120 along its facing, facing it, in 6 frames.
        offset.x = 0.0f;
        offset.z = 80.0f;
        base.x = other->point_120.x;
        base.z = other->point_120.z;
        frames = 6;
        face = angle_add(other->facing, 2048);
        along = other->facing;
        break;
    case state::CrowdWeaponGrab:  // 0x6F
        // Out to the barrier line +-442 on side dir, staying where it is along the side, facing the side's
        // angle, in 6 frames.
        use_offset = 0;
        frames = 6;
        face = mem_s32(A_SIDE_ANGLES + 4 * (s32)w->dir);  // the side's angle
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        switch (w->dir) {
        case ring_side::Far: target.z = 442.0f; break;
        case ring_side::Right: target.x = 442.0f; break;
        case ring_side::Near: target.z = -442.0f; break;
        case ring_side::Left: target.x = -442.0f; break;
        default: break;
        }
        break;
    case state::StrikeCounterDefender:  // 0x52 (state_52_strike_counter_defender)
        // 100 in front of the other's pos along its facing, facing it, in 6 frames.
        offset.x = 0.0f;
        offset.z = 100.0f;
        base.x = other->pos.x;
        base.z = other->pos.z;
        frames = 6;
        face = angle_add(other->facing, 2048);
        along = other->facing;
        break;
    case state::RopeTaunt:  // 0x58
        // To the line 183 on side dir, staying where it is along the side, facing the side's angle, in 7
        // frames.
        use_offset = 0;
        frames = 7;
        face = mem_s32(A_SIDE_ANGLES + 4 * (s32)w->dir);  // the side's angle
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        switch (w->dir) {
        case ring_side::Far: target.z = 183.0f; break;
        case ring_side::Right: target.x = 183.0f; break;
        case ring_side::Near: target.z = -183.0f; break;
        case ring_side::Left: target.x = -183.0f; break;
        default: break;
        }
        break;
    case state::StrikeExchangeDefender:  // 0x45
        // In front of the other along its facing, facing it, in 6 frames: 130, or by the move's next_slot
        // (move_params +0x17) with state_flags 0x8: 136-144 100, 1-58 73.5, 61-71 53.5. From the other's
        // point_120 at step 7 or with state_flags 0x8 and a next_slot, else from its pos.
        offset.x = 0.0f;
        offset.z = 130.0f;
        if (w->state_step == 7 || ((w->state_flags & 0x8) && w->move_params[0x17] != 0)) {  // ? state_flags 0x8
            if (w->state_flags & 0x8) {
                if (w->move_params[0x17] >= 136 && w->move_params[0x17] < 145)
                    offset.z = 100.0f;
                if (w->move_params[0x17] > 0 && w->move_params[0x17] < 59)
                    offset.z = 73.5f;
                if (w->move_params[0x17] >= 61 && w->move_params[0x17] < 72)
                    offset.z = 53.5f;
            }
            base.x = other->point_120.x;
            base.z = other->point_120.z;
        } else {
            base.x = other->pos.x;
            base.z = other->pos.z;
        }
        frames = 6;
        face = angle_add(other->facing, 2048);
        along = other->facing;
        break;
    case state::KnockedOverTopRope:  // 0x56
        // To the line 174 on side dir, staying where it is along the side, in 6 frames; facing the side's
        // angle with hit_flags 0x800, else its inward angle.
        use_offset = 0;
        frames = 6;
        if (w->hit_flags & hit_flags::FromBehind)  // Revenge tests its FromBehind bit here too
            face = mem_s32(A_SIDE_ANGLES + 4 * (s32)w->dir);  // the side's angle
        else
            face = mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->dir);  // the side's inward angle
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
    case state::DropDown:  // 0x54
        // To the line 173 on side dir, staying where it is along the side, facing the side's angle, in 6
        // frames.
        use_offset = 0;
        frames = 6;
        face = mem_s32(A_SIDE_ANGLES + 4 * (s32)w->dir);  // the side's angle
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        switch (w->dir) {
        case ring_side::Far: target.z = 173.0f; break;
        case ring_side::Right: target.x = 173.0f; break;
        case ring_side::Near: target.z = -173.0f; break;
        case ring_side::Left: target.x = -173.0f; break;
        default: break;
        }
        break;
    case state::ClimbOnto:  // 0x55
        // To the line 335 on side dir, staying where it is along the side, facing the side's inward angle,
        // in 6 frames.
        use_offset = 0;
        frames = 6;
        face = mem_s32(A_SIDE_IN_ANGLES + 4 * (s32)w->dir);  // the side's inward angle
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        switch (w->dir) {
        case ring_side::Far: target.z = 335.0f; break;    // f32 at 0x800E8FD0
        case ring_side::Right: target.x = 335.0f; break;  // f32 at 0x800E8FD4
        case ring_side::Near: target.z = -335.0f; break;  // f32 at 0x800E8FD8
        case ring_side::Left: target.x = -335.0f; break;  // f32 at 0x800E8FDC
        default: break;
        }
        break;
    case state::RopesLockupPushFromRingAttacker:     // 0x0C
    case state::RopesLockupPushFromApronAttacker: {  // 0x0E
        // Across the ropes: stays put but for the d-pad (g_grapple_input, u16 per slot) along side dir, kept
        // within 125 of the middle; facing unchanged; frames = anim_player[4] (frame_count).
        use_offset = 0;
        frames = w->anim_player[4];
        face = w->facing;
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        switch (w->dir) {
        case ring_side::Far:
        case ring_side::Near:
            if ((mem_u16(A_DPAD_WORD + 2 * (s32)w->slot) & btn::DLeft) && (f64)w->point_120.x < -125.0)  // f64 at 0x800E8FE0
                target.x = -125.0f;
            if ((mem_u16(A_DPAD_WORD + 2 * (s32)w->slot) & btn::DRight) && 125.0 < (f64)w->point_120.x)  // f64 at 0x800E8FE8
                target.x = 125.0f;
            break;
        case ring_side::Right:
        case ring_side::Left:
            if ((mem_u16(A_DPAD_WORD + 2 * (s32)w->slot) & btn::DDown) && (f64)w->point_120.z < -125.0)  // f64 at 0x800E8FF0
                target.z = -125.0f;
            if ((mem_u16(A_DPAD_WORD + 2 * (s32)w->slot) & btn::DUp) && 125.0 < (f64)w->point_120.z)  // f64 at 0x800E8FF8
                target.z = 125.0f;
            break;
        default:
            break;
        }
        break;
    }
    case state::TagOut:  // 0x72
        // 80 from the partner's point_120 in 8 frames: before step 2 along its facing, facing back at it;
        // from step 2 at its corner (along the corner's inward angle by its dir, facing the outward one).
        if (w->state_step < 2) {
            offset.x = 0.0f;
            offset.z = 80.0f;
            base.x = other->point_120.x;
            base.z = other->point_120.z;
            frames = 8;
            face = angle_add(other->facing, 2048);
            along = other->facing;
        } else {
            offset.x = 0.0f;
            offset.z = 80.0f;
            base.x = other->point_120.x;
            base.z = other->point_120.z;
            frames = 8;
            face = mem_s32(A_CORNER_OUT_ANGLES + 4 * (s32)other->dir);   // the corner's outward angle
            along = mem_s32(A_CORNER_IN_ANGLES + 4 * (s32)other->dir);  // the corner's inward angle
        }
        break;
    default:
        // States outside the table go straight to the tail with face / along / frames and the stack
        // vectors unset (use_offset 1): the caller's leftovers, which the decomp cannot reproduce.
        WT_UNDECOMPILED("pair_scripted_place: a state with no placement");
    }
    wrestler_move_pos_to_pelvis(w);
    if (use_offset != 0)
        point_at_offset(&base, &offset, along, &target);
    vec_xz_step(&w->pos, &target, frames, &w->step_vec);
    s32 turn = angle_diff(face, w->facing);
    // ? the original's div traps (break) on a zero divisor; frames is 0 only for 0x0C / 0x0E with
    // anim_player[4] 0
    if (frames == 0)
        WT_UNDECOMPILED("pair_scripted_place: zero frames (the original's division traps)");
    w->turn_step = WT_DIV(turn, frames);
    w->count_timer = frames;
}

// N64 0x800DE680: the partner on the apron reaching for the tag at its corner (C-up; tag_team.md).
// Revenge: state_81_apron_partner_waiting_body (0x800D9F04). No tag_reach_flags_update first; step 1 has no
// C-up break-up test (only the end of the animation, then the last frame applied and state 0x27); step 2
// uses mode 1; step 3 sets flags_hi 0x40000 before counting and R sets flags_lo 0x80000; the end is 3020,
// state 0x09 at step 4. Animation ids and masks are this game's.
// Steps:
// - Step 0: 3366 (3367 when the partner has flags_lo 0x10000, lying), mode 2.
// - Step 1: at the end of the animation, the last frame applied and state 0x27.
// - Step 2: 3368, or 3369 when facing 90 degrees or more off the corner's inward angle, mode 1.
// - Step 3: flags_hi 0x40000, count_timer counts up, R (pressed 0x10) sets flags_lo 0x80000 (cancel), and
//   at the end it climbs the turnbuckle (3020, state 0x09 at step 4).
void state_73_apron_partner_waiting_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0: {
        s32 partner_slot = w->partner;
        // the original does not check
        if ((u32)partner_slot >= 4) WT_UNDECOMPILED("state_73_apron_partner_waiting_body: partner slot out of range");
        s16 anim;  // sp+46
        if (g_wrestlers[partner_slot].flags_lo & flags_lo::Down)  // the legal man lying
            anim = 3367;
        else
            anim = 3366;
        wrestler_set_anim(w, anim, 2);
        w->state_step = (s16)(w->state_step + 1);
        break;
    }
    case 1:
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        break;
    case 2: {
        // the corner's inward angle (s32 per dir at 0x800E7060; Revenge's A_CORNER_IN_ANGLES)
        s32 angle_off = abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4 * (s32)w->dir), w->facing));  // sp+40
        s16 anim;  // sp+46
        if (angle_off < 1024)
            anim = 3368;
        else
            anim = 3369;
        wrestler_set_anim(w, anim, 1);
        w->state_step = (s16)(w->state_step + 1);
        break;
    }
    case 3:
        w->flags_hi |= flags_hi::AtCornerPost;  // as Revenge's at-the-corner-post bit
        w->count_timer = (s16)(w->count_timer + 1);
        if (g_cur_pressed & btn::R)
            w->flags_lo |= flags_lo::MoveReversal;  // R: cancels the reach (tag_team.md)
        if (w->anim_frames_left > 0)
            break;
        wrestler_set_anim(w, 3020, 1);
        wrestler_set_state_now(w, state::TurnbucklePerch);  // 0x09
        w->state_step = 4;
        break;
    default:
        break;
    }
}

// N64 0x800DE938: taking the tag (state 0x71): the reach, then tag_in and in through the ropes, or from
// the corner off the top (tag_team.md).
// Revenge: state_7F_tag_received_body (0x800DA158). Step 0 does no placement (no apron_line_pos, no facing
// from the side table) and drops no weapon; step 2 uses mode 1 and drops no weapon; step 3's 3020 uses mode
// 1. Animation ids are this game's.
// Steps:
// - Step 0: the reach 3346 (mode 2).
// - Step 1: at the end of the animation, tag_in, the last frame applied, state 0x27.
// - Step 2 (a tag from the corner): 3370, or 3371 when facing 90 degrees or more off the corner's inward
//   angle (mode 1).
// - Step 3, at the end: tag_in, then the turnbuckle (3020, state 0x09 at step 4, count_timer 0).
void state_71_tag_received_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 3346, 2);
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 1:
        if (w->anim_frames_left > 0)
            break;
        tag_in(w);
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        break;
    case 2: {
        // the corner's inward angle (s32 per dir at 0x800E7060; Revenge's A_CORNER_IN_ANGLES)
        s32 angle_off = abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4 * (s32)w->dir), w->facing));  // sp+40
        s16 anim;  // sp+46
        if (angle_off < 1024)
            anim = 3370;
        else
            anim = 3371;
        wrestler_set_anim(w, anim, 1);
        w->state_step = (s16)(w->state_step + 1);
        break;
    }
    case 3:
        if (w->anim_frames_left > 0)
            break;
        tag_in(w);
        wrestler_set_anim(w, 3020, 1);
        wrestler_set_state_now(w, state::TurnbucklePerch);  // 0x09
        w->state_step = 4;
        w->count_timer = 0;
        break;
    default:
        break;
    }
}

// N64 0x800DEC6C: the tagged-in partner becomes the legal man.
// - flags_lo 0x02 (legal) moves to it from the partner; the per-slot tables g_tag_in_health
//   (A_TAG_IN_HEALTH) and g_tag_time_in (A_TAG_TIME_IN) take its health and 0.
// - flags_lo 0x01 (CPU-controlled) moves to the partner when the two differ in it.
// - Then the opponent is re-picked (slot ^ 2, or its partner when that slot is empty or not legal) and
//   both opponents (when present) now work on this wrestler.
// Revenge: tag_in (0x800DA3D8). The partner gets no flags_hi bit (Revenge: TaggedOut 0x200000; here
// flags_hi is rewritten unchanged); the re-pick flips the opponent's low bit (the same slot ^ 3).
void tag_in(Wrestler *w) {
    s32 partner_slot = w->partner;
    // the original does not check
    if ((u32)partner_slot >= 4) WT_UNDECOMPILED("tag_in: partner slot out of range");
    Wrestler *partner = &g_wrestlers[partner_slot];  // sp+4
    w->flags_lo |= flags_lo::Legal;
    partner->flags_lo &= ~(u32)flags_lo::Legal;
    mem_w16(A_TAG_HEALTH + 2 * (s32)w->slot, (u16)w->health);
    mem_w16(A_TAG_TIMER + 2 * (s32)w->slot, 0);
    if ((w->flags_lo & flags_lo::CpuControlled) != (partner->flags_lo & flags_lo::CpuControlled)) {
        w->flags_lo &= ~(u32)flags_lo::CpuControlled;
        partner->flags_lo |= flags_lo::CpuControlled;
    }
    w->opponent = (s8)(w->slot ^ 2);
    // the original does not check
    if ((u32)(s32)w->opponent >= 4) WT_UNDECOMPILED("tag_in: opponent slot out of range");
    if (g_wrestlers[w->opponent].roster_id == -1)  // empty slot
        w->opponent = (s8)(w->opponent ^ 1);
    else if (!(g_wrestlers[w->opponent].flags_lo & flags_lo::Legal))
        w->opponent = (s8)(w->opponent ^ 1);
    // the original does not check
    if ((u32)(s32)w->opponent >= 4) WT_UNDECOMPILED("tag_in: opponent slot out of range");
    if (g_wrestlers[w->opponent].roster_id != -1)
        g_wrestlers[w->opponent].opponent = w->slot;
    // now the opponent's partner; the original does not check
    if ((u32)(s32)(w->opponent ^ 1) >= 4) WT_UNDECOMPILED("tag_in: opponent's partner slot out of range");
    if (g_wrestlers[w->opponent ^ 1].roster_id != -1)
        g_wrestlers[w->opponent ^ 1].opponent = w->slot;
}

// N64 0x800C23D0: state 0x70's body: a tag partner who may not act walks back to its side; as soon as it may
// act, standing (0x01). down_count is cleared and health / spirit tick each frame.
// Revenge: state_7E_illegal_man_return_body (0x800C1DCC). Differences:
// - Clears down_count (+0x36); spirit_update(w, 1) takes no opponent; the team bit is flags_lo
//   0x20000000; ring / apron / floor are flags_lo 0x4 / 0x8 / 0x10.
// - In the ring: the side is 0 (team) or 2 with no 170 offset; the turn comes before the step, no slide,
//   wrestler_push_apart(w, 0, -1, 2) when the match start flags have 0x02 (fight); the stop is nearest_corner(w,
//   null, 1) == side, dir = the side (not the zone), then 0x54 and weapon_drop.
// - On the floor: the far targets are 497 (Revenge 528); arrival (not flags_lo 0x100, within 10) also drops the
//   weapon; the walk is turn, step, wrestler_push_apart, keep in bounds (no slide).
// Steps:
// - May act: 0x01.
// - down_count = 0; health_regen(w, 1); spirit_update(w, 1).
// - In the ring (flags_lo 0x4): base animation (mode 3); side 0 (flags_lo 0x20000000) or 2; turn toward
//   aim_at_side_point (341), step_vec from walk_speed, translate, push apart (fight on), keep in bounds; at
//   the side: dir = side, 0x54, weapon_drop.
// - On the apron (flags_lo 0x8): dir = ring_zone, 0x54.
// - On the floor (flags_lo 0x10): base animation (mode 3); zone = ring zone of pos; a target by team and zone;
//   within 10 (and not flags_lo 0x100): dir = zone, 0x55, weapon_drop; else turn toward it, step, push apart,
//   keep in bounds.
void state_70_illegal_man_return_body() {
    if (wrestler_may_act(g_cur_wrestler)) {
        wrestler_set_state_now(g_cur_wrestler, state::Standing);  // 0x01
        return;
    }
    g_cur_wrestler->down_count = 0;
    health_regen(g_cur_wrestler, 1);
    spirit_update(g_cur_wrestler, 1);
    if (g_cur_wrestler->flags_lo & flags_lo::InRing) {
        s16 anim = anim_pick(g_cur_wrestler, 0, mem_f32(A_OPP_DISTANCE));
        wrestler_set_anim(g_cur_wrestler, anim, 3);
        s16 side;  // sp+94
        if (g_cur_wrestler->flags_lo & flags_lo::TeamA)  // 64-bit test, hi & 0
            side = ring_side::Far;
        else
            side = ring_side::Near;
        f32 speed = walk_speed(g_cur_wrestler, nullptr, 0);
        s32 angle = aim_at_side_point(g_cur_wrestler, side);
        wrestler_turn_toward(g_cur_wrestler, angle, 341, 0ull);
        vec_from_angle(angle, speed, &g_cur_wrestler->step_vec);
        wrestler_translate(g_cur_wrestler, &g_cur_wrestler->step_vec);
        if (mem_u16(A_MATCH_START_FLAGS) & match_start_flags::FightStarted)
            wrestler_push_apart(g_cur_wrestler, 0, -1, 2);
        keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);  // result not used
        if (nearest_corner(g_cur_wrestler, nullptr, 1) == side) {
            g_cur_wrestler->dir = side;
            wrestler_set_state_now(g_cur_wrestler, state::DropDown);  // 0x54
            weapon_drop(g_cur_wrestler);
        }
        return;
    }
    if (g_cur_wrestler->flags_lo & flags_lo::OnApron) {
        g_cur_wrestler->dir = g_cur_wrestler->ring_zone;
        wrestler_set_state_now(g_cur_wrestler, state::DropDown);  // 0x54
        return;
    }
    if (!(g_cur_wrestler->flags_lo & flags_lo::OnFloor))
        return;
    s16 anim = anim_pick(g_cur_wrestler, 0, mem_f32(A_OPP_DISTANCE));
    wrestler_set_anim(g_cur_wrestler, anim, 3);
    s16 zone = ring_zone_of(&g_cur_wrestler->pos);  // sp+94
    Vec3 target;  // sp+68; y (sp+72) is never written: vec_xz_dist_angle (0x8009FB94) reads +0 and +8 only
    target.y = 0.0f;
    if (g_cur_wrestler->flags_lo & flags_lo::TeamA) {
        switch (zone) {
        case ring_side::Far: target.x = 170.0f; target.z = 310.0f; break;
        case ring_side::Right: target.x = 310.0f; target.z = 170.0f; break;
        case ring_side::Near: target.x = 497.0f; target.z = -310.0f; break;  // x: f32 at 0x800E8910
        case ring_side::Left: target.x = -310.0f; target.z = 497.0f; break;  // z: f32 at 0x800E8914
        default:
            // Unreachable: ring_zone_of (0x800A5D70) returns (angle + 4608) >> 10 & 3. The original would go on
            // with x / z unwritten.
            WT_UNDECOMPILED("state_70_illegal_man_return_body: a floor zone outside 0-3");
        }
    } else {
        switch (zone) {
        case ring_side::Far: target.x = -497.0f; target.z = 310.0f; break;   // x: f32 at 0x800E8918
        case ring_side::Right: target.x = 310.0f; target.z = -497.0f; break;  // z: f32 at 0x800E891C
        case ring_side::Near: target.x = -170.0f; target.z = -310.0f; break;
        case ring_side::Left: target.x = -310.0f; target.z = -170.0f; break;
        default:  // unreachable, as above
            WT_UNDECOMPILED("state_70_illegal_man_return_body: a floor zone outside 0-3");
        }
    }
    struct {
        f32 dx;
        f32 distance;
        f32 dz;
        s32 angle;
    } toward;  // sp+52: vec_xz_dist_angle's out record
    vec_xz_dist_angle(&g_cur_wrestler->point_120, &target, &toward);
    if (!(g_cur_wrestler->flags_lo & flags_lo::Out) && (f64)toward.distance < 10.0) {  // f64 compare
        g_cur_wrestler->dir = zone;
        wrestler_set_state_now(g_cur_wrestler, state::ClimbOnto);  // 0x55
        weapon_drop(g_cur_wrestler);
        return;
    }
    f32 speed = walk_speed(g_cur_wrestler, nullptr, 0);
    wrestler_turn_toward(g_cur_wrestler, toward.angle, 341, 0ull);
    vec_from_angle(toward.angle, speed, &g_cur_wrestler->step_vec);
    wrestler_translate(g_cur_wrestler, &g_cur_wrestler->step_vec);
    wrestler_push_apart(g_cur_wrestler, 0, -1, 2);
    keep_in_bounds_self(g_cur_wrestler, 1.0f, 0, 2);
}

// N64 0x800D7CD4: one step of a scripted pair slide: while count_timer runs, moves the wrestler (and
// `other`, when given) by step_vec and turns it by turn_step; then counts down. Returns 1 once the count
// has run out, else 0.
// Revenge: pair_slide_step (0x800D8D74). No difference found.
s32 pair_slide_step(Wrestler *w, Wrestler *other) {
    if (w->count_timer > 0) {  // lh
        wrestler_translate(w, &w->step_vec);
        if (other)
            wrestler_translate(other, &w->step_vec);
        w->facing = angle_add(w->facing, w->turn_step);
    }
    w->count_timer = (s16)(w->count_timer - 1);
    if (w->count_timer > 0)
        return 0;
    return 1;
}

// N64 0x800DE564: the tag: the legal man (flags_lo Legal 0x2) goes to 0x72 (tagging out), `partner` to 0x71
// (taking the tag).
// Revenge: tag_exchange (0x800D9E1C). Flag bits differ (legal flags_lo 0x2, flags_hi 0x4, the partner's
// flags_lo 0x2000000 here); otherwise no difference found.
// - Both get flags_hi 0x4; the partner gets flags_lo 0x2000000.
// - `from_top` starts both at step 2.
void tag_exchange(Wrestler *w, Wrestler *partner, s16 from_top) {
    s16 next_state;
    if (w->flags_lo & flags_lo::Legal)
        next_state = state::TagOut;  // 0x72
    else
        next_state = state::TagReceived;  // 0x71
    wrestler_set_state(w, next_state);
    w->flags_hi |= flags_hi::Busy;
    if (w->flags_lo & flags_lo::Legal)  // w's flag again
        next_state = state::TagReceived;  // 0x71
    else
        next_state = state::TagOut;  // 0x72
    wrestler_set_state(partner, next_state);
    partner->flags_hi |= flags_hi::Busy;
    partner->flags_lo |= flags_lo::Updated;  // as Revenge's flags_lo Updated
    if (from_top != 0) {
        w->state_step = 2;
        partner->state_step = 2;
    }
}

}  // namespace wt
