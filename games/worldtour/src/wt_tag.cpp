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
//   Revenge's 0x18, 0x34, 0x4B, 0x5A, 0x5D, 0x5E, 0x65, 0x66, 0x73, 0x7C, 0x86.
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
        // Across the ropes: stays put but for the d-pad (A_DPAD_WORD, u16 per slot) along side dir, kept
        // within 125 of the middle; facing unchanged; frames = anim_player[4] (frame_count).
        use_offset = 0;
        frames = w->anim_player[4];
        face = w->facing;
        target.x = w->point_120.x;
        target.z = w->point_120.z;
        switch (w->dir) {
        case ring_side::Far:
        case ring_side::Near:
            // f64 at 0x800E8FE0
            if ((mem_u16(A_DPAD_WORD + 2 * (s32)w->slot) & btn::DLeft) && (f64)w->point_120.x < -125.0)
                target.x = -125.0f;
            // f64 at 0x800E8FE8
            if ((mem_u16(A_DPAD_WORD + 2 * (s32)w->slot) & btn::DRight) && 125.0 < (f64)w->point_120.x)
                target.x = 125.0f;
            break;
        case ring_side::Right:
        case ring_side::Left:
            // f64 at 0x800E8FF0
            if ((mem_u16(A_DPAD_WORD + 2 * (s32)w->slot) & btn::DDown) && (f64)w->point_120.z < -125.0)
                target.z = -125.0f;
            // f64 at 0x800E8FF8
            if ((mem_u16(A_DPAD_WORD + 2 * (s32)w->slot) & btn::DUp) && 125.0 < (f64)w->point_120.z)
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
//   at the end it is back on its turnbuckle perch (3020, state 0x09 at step 4). Steps 2 / 3 start from there.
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

// N64 0x800DE938: taking the tag (state 0x71): the reach, then tag_in and settling (0x27), or from the corner
// tag_in and back on the perch (tag_team.md). No code here brings him into the ring; only the animation's own end
// location (anim_end_apply) could.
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
// - flags_lo 0x02 (legal) moves to it from the partner; the per-slot tables A_TAG_HEALTH
//   (A_TAG_IN_HEALTH) and A_TAG_TIMER (A_TAG_TIME_IN) take its health and 0.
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
// - spirit_update(w, 1) takes no opponent; the team bit is flags_lo
//   0x20000000; ring / apron / floor are flags_lo 0x4 / 0x8 / 0x10.
// - In the ring: the side is 0 (team) or 2 with no 170 offset; the turn comes before the step; the push
//   (Revenge's wrestler_slide_b) only when the match start flags have 0x02 (fight); the stop is nearest_corner(w,
//   null, 1) == side, dir = the side (not the zone), then 0x54 and weapon_drop.
// - On the floor: the far targets are 497 (Revenge 528); arrival (not flags_lo 0x100, within 10) also drops the
//   weapon; the walk is the same (Revenge's wrestler_slide_b is this wrestler_push_apart call).
// Steps:
// - May act: 0x01.
// - down_count = 0; health_regen(w, 1); spirit_update(w, 1).
// - In the ring (flags_lo 0x4): base animation (mode 3); side 0 (flags_lo 0x20000000) or 2; turn toward
//   that tag corner (aim_at_corner: A_RING_CORNERS, 341),
//   step_vec from walk_speed, translate, push apart (fight on), keep in bounds; within
//   56.57 of the corner: dir = side, 0x54, weapon_drop.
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
        s32 angle = aim_at_corner(g_cur_wrestler, side);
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

// N64 0x800DE564: the tag: the legal man (flags_lo Legal 0x2) goes to 0x72 (tagging out), the other to 0x71
// (taking the tag); w may be either one.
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

// N64 0x800A86FC: handler of state 0x02: turning round at the end of the apron.
// Revenge: state_02_apron_corner_walk (0x8009E55C). Same two-step shape, but other animations (3362 / 3363 by
// flags_hi 0x20), no anim_end_apply, and it sets facing from the next
// quadrant, plays 3335 and goes to state 0x01 by wrestler_set_state (not 0x2B now).
// - Step 0: plays 3362 (flags_hi 0x20) or 3363, then falls into step 1.
// - Step 1: waits for the animation to end; then input_apron_dpad, faces dir (flags_hi 0x20) or dir + 1 (mod 4),
//   plays 3335 and goes back to standing (0x01).
void state_02_apron_corner_walk() {
    s16 anim;
    s16 dir;
    switch (g_cur_wrestler->state_step) {
    case 0:
        // The original tests the 64-bit flag pair against 0x00000020'00000000.
        // turn direction
        if ((g_cur_wrestler->flags_hi & flags_hi::CounterClockwise) || (g_cur_wrestler->flags_lo & 0))
            anim = 3362;
        else
            anim = 3363;
        wrestler_set_anim(g_cur_wrestler, anim, 0);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        [[fallthrough]];
    case 1:
        if (g_cur_wrestler->anim_frames_left > 0)
            return;
        input_apron_dpad(g_cur_wrestler, 0, 0, 0);
        dir = g_cur_wrestler->dir;
        if (!(g_cur_wrestler->flags_hi & flags_hi::CounterClockwise) && !(g_cur_wrestler->flags_lo & 0))
            dir = (s16)((dir + 1) & 3);  // the next side
        g_cur_wrestler->facing = mem_s32(A_SIDE_IN_ANGLES + (u32)(s32)dir * 4);
        wrestler_set_anim(g_cur_wrestler, 3335, 1);
        wrestler_set_state(g_cur_wrestler, state::Standing);  // 0x01
        break;
    }
}

// N64 0x800C20E8: body of state 0x62 (walking to the ropes to climb through): flags_hi |= 0x4 each frame.
// Revenge: state_70_walk_to_climb_body (0x800C16BC). The dir is angle_dir8_back of the position angle, as
// in Revenge; weapon_drop (Revenge weapon_release); walk_step takes A_OPP_DISTANCE; the end state is 0x55.
// No other difference found.
// - Step 0: dir = angle_dir8_back(vec_xz_angle(x, z)), weapon_drop, the next step.
// - Step 1: turns toward the angle at 0x800F072C (341 a frame, flags_lo 0x10000000 on arrival) and walks the
//   dir8's d-pad (0x800E7090); when walk_step reports done, dir = the ring zone of point_120 and state 0x55.
void state_62_walk_to_climb_body() {
    Wrestler *w = g_cur_wrestler;
    w->flags_hi |= flags_hi::Busy;  // the original also ors 0 into flags_lo
    switch (w->state_step) {
    case 0:
        w->dir = angle_dir8_back(vec_xz_angle(w->pos.x, w->pos.z));
        weapon_drop(w);
        w->state_step++;
        return;
    case 1: {
        // 0x800F072C: s32, the facing toward the opponent (Revenge's A_FACING_TO_OPPONENT). The u64 flags word
        // on the stack is 0 / 0x10000000.
        wrestler_turn_toward(w, mem_s32(A_FACING_TO_OPPONENT), 341, (u64)flags_lo::FaceOpponent);
        // 0x800E7090: u16 d-pad per dir8.
        u32 done = walk_step(w, g_cur_opponent, mem_u16(A_DIR8_BUTTONS + 2u * (u32)(s32)w->dir), 0,
                             mem_f32(A_OPP_DISTANCE));
        if (!(u16)done)
            return;
        w->dir = ring_zone_of(&w->point_120);
        wrestler_set_state_now(w, state::ClimbOnto);  // 0x55 (state_55_climb_onto)
        return;
    }
    default:
        return;
    }
}

// N64 0x800C227C: the body of state 0x75: an eliminated wrestler walks out of the ring: flags_hi 4 every
// frame; step 0 takes the ring side of its body point into dir; then each frame it turns toward that
// side's angle and walks the side's d-pad direction until walk_step says it is done, then state 0x54.
// - Every frame: flags_hi |= 4 (the original ORs the 64-bit pair with 0x4'00000000; flags_lo is stored
//   back unchanged).
// - Step 0: dir = ring_zone_of(&point_120); step 1.
// - Step 1: wrestler_turn_toward(the s32 angle at 0x800E7030[dir], 341); walk_step with the u16 d-pad at
//   0x800E7070[dir], flag 0, A_OPP_DISTANCE; non-zero (low 16 bits): state 0x54.
// Revenge: state_82_leave_after_fall_body (0x800C17D8).
void state_75_eliminated_leave_ring_body() {
    g_cur_wrestler->flags_hi |= flags_hi::Busy;  // busy
    switch (g_cur_wrestler->state_step) {  // lh, compared with 0, 1
    case 0:
        // ring_zone_of's result is stored at +0x34 (dir), not +0x32 (ring_zone)
        g_cur_wrestler->dir = ring_zone_of(&g_cur_wrestler->point_120);
        g_cur_wrestler->state_step = (s16)(g_cur_wrestler->state_step + 1);
        return;
    case 1:
        // s32 per side at 0x800E7030: the side's angle (out of the ring)
        wrestler_turn_toward(g_cur_wrestler, mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)g_cur_wrestler->dir), 341, 0);
        // u16 per side at 0x800E7070: the d-pad direction toward that side (lhu)
        if ((u16)walk_step(g_cur_wrestler, g_cur_opponent, mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)g_cur_wrestler->dir),
                           0, mem_f32(A_OPP_DISTANCE)) != 0)  // andi 0xFFFF
            wrestler_set_state_now(g_cur_wrestler, state::DropDown);  // 0x54
        return;
    default:
        return;
    }
}

// N64 0x800DD74C: at the match start, A_TAG_HEALTH[i] = each wrestler's health.
// Revenge: tag_health_save (0x800D9234). Medium confidence.
void tag_in_health_init() {
    for (s16 i = 0; i < 4; i++)
        mem_w16(A_TAG_HEALTH + (u32)((s32)i * 2), (u16)g_wrestlers[i].health);
}

// N64 0x800DDF9C: C-up: tries a tag between w and its partner (+0x344); on success calls tag_exchange and
// returns 1. Only in a team match (g_match_type 0x200) without rule 0x40 (no tagging needed), and when
// the partner is another slot.
// Revenge: tag_try_partner (0x800D9944). Another structure:
// - World Tour tests the partner's state (1, or 0x73 reaching early / late, or the turnbuckle at step 4),
//   on_own_corner, the corner in dir (0 for team A, 2 for team B) and nearest_corner instead of
//   Revenge's frame_flags2 bits and button tables.
// - It takes no buttons; the reach test is tag_reach(zone, w, partner).
// - There is a third path for w itself on the turnbuckle.
// - A: w in the ring (flags_lo 4) and legal (flags_lo 2), the partner standing (1) or reaching (0x73)
//   before step 2, the partner on its own corner, w's +0x34 equal to the partner's ring_zone and
//   tag_reach(w's +0x34, w, partner): tag_exchange(w, partner, 0).
// - B: the same w, the partner on the turnbuckle (9) at step 4 or reaching (0x73) from step 2, facing
//   its corner (dir 0 for team A, flags_lo TeamA; 2 for team B) and nearest_corner(w, 0, 3) that dir:
//   tag_exchange(w, partner, 1).
// - C: w on the turnbuckle and not legal, the partner standing in the ring, w facing its corner and
//   nearest_corner(partner, 0, 3) that dir: tag_exchange(w, partner, 1).
// - D: otherwise w on the apron and not legal, the partner standing in the ring, w on its own corner
//   and tag_reach(w's ring_zone, w, partner): tag_exchange(w, partner, 0).
s32 tag_try_partner(Wrestler *w) {
    if (!(mem_u16(A_MATCH_TYPE) & match_type::Tag))  // two teams
        return 0;
    if (mem_u16(A_MATCH_RULES) & match_rules::NoTag)  // no tagging needed
        return 0;
    if (w->partner == w->slot)
        return 0;
    if ((u32)(s32)w->partner >= 4)
        WT_UNDECOMPILED("partner slot out of range");  // the original does not check
    Wrestler *partner = &g_wrestlers[w->partner];

    // A: the partner standing (or reaching early) at its corner.
    if ((w->flags_lo & flags_lo::InRing) && (w->flags_lo & flags_lo::Legal)) {
        if (partner->state == state::Standing ||
            (partner->state == state::ApronPartnerWaiting && partner->state_step < 2)) {
            // ? w's +0x34 (dir, 0..3 in types.h) compared with the partner's ring_zone (+0x32)
            if (on_own_corner(partner) && w->dir == partner->ring_zone && tag_reach(w->dir, w, partner)) {
                tag_exchange(w, partner, 0);
                return 1;
            }
        }
    }
    // B: the partner on the turnbuckle or reaching from it.
    if ((w->flags_lo & flags_lo::InRing) && (w->flags_lo & flags_lo::Legal)) {
        if ((partner->state == state::TurnbucklePerch && partner->state_step == 4) ||
            (partner->state == state::ApronPartnerWaiting && partner->state_step >= 2)) {
            // team A's corner is FarRight, team B's NearLeft
            if (((w->flags_lo & flags_lo::TeamA) && partner->dir == ring_corner::FarRight) ||
                (!(w->flags_lo & flags_lo::TeamA) && partner->dir == ring_corner::NearLeft)) {
                if (nearest_corner(w, nullptr, 3) == partner->dir) {
                    tag_exchange(w, partner, 1);
                    return 1;
                }
            }
        }
    }
    if (w->state == state::TurnbucklePerch && !(w->flags_lo & flags_lo::Legal)) {
        // C: w on the turnbuckle, not legal.
        if (partner->state == state::Standing && (partner->flags_lo & flags_lo::InRing)) {
            if (((w->flags_lo & flags_lo::TeamA) && w->dir == ring_corner::FarRight) ||
                (!(w->flags_lo & flags_lo::TeamA) && w->dir == ring_corner::NearLeft)) {
                if (nearest_corner(partner, nullptr, 3) == w->dir) {
                    tag_exchange(w, partner, 1);
                    return 1;
                }
            }
        }
        return 0;
    }
    // D: w on the apron, not legal.
    if (!(w->flags_lo & flags_lo::OnApron))
        return 0;
    if (w->flags_lo & flags_lo::Legal)
        return 0;
    if (partner->state != state::Standing)
        return 0;
    if (!(partner->flags_lo & flags_lo::InRing))
        return 0;
    if (!on_own_corner(w))
        return 0;
    if (!tag_reach(w->ring_zone, w, partner))
        return 0;
    tag_exchange(w, partner, 0);
    return 1;
}

// N64 0x800DEB40: the body of state 0x72 (tagging out): the leaving man is placed beside its partner
// (+0x344), slides, and settles when the animation ends.
// Revenge: state_80_tag_out_body (0x800DA2D8). Animation 3347 (Revenge's 4234); no weapon release; the
// end state is 0x27.
// - Steps 0 / 2: animation 3347 (mode 2), pair_scripted_place with the partner, next step.
// - Steps 1 / 3: pair_slide_step alone; at the end of the animation the last frame is applied and the
//   wrestler settles (0x27).
void state_72_tag_out_body() {
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
    case 2: {
        wrestler_set_anim(w, 3347, 2);
        s8 partner = w->partner;  // lb +0x344
        if ((u32)(s32)partner >= 4)
            WT_UNDECOMPILED("partner slot out of range");  // the original does not check
        pair_scripted_place(w, &g_wrestlers[partner]);
        w->state_step++;
        return;
    }
    case 1:
    case 3:
        pair_slide_step(w, nullptr);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        return;
    default:
        return;
    }
}

// N64 0x800B0328: handler of state 0x75 (an eliminated wrestler in the ring leaves through the ropes): only
// calls its body, state_75_eliminated_leave_ring_body (0x800C227C).
// Revenge: state_82_leave_after_fall (0x800A5F18).
void state_75_eliminated_leave_ring() {
    state_75_eliminated_leave_ring_body();
}

// N64 0x800B0350: state 0x76, eliminated in an elimination tag match: staggers (3314), lies down, rises
// into 3319 and 3325, and lies down again for good.
// - Every frame: kept in bounds (2.0, 0, 0xFFFFE); flags_hi 0x4 (? busy) and flags_lo 0x10000 (lying).
// - Step 0: 3314 in mode 3; step 1.
// - Step 1: at the end of the animation its last frame, pose_lying_set_flags (result unused), step 2, flags_lo
//   0x1000000 (rerun the new state now).
// - Step 2: flags_hi 0x4; the lying animation of the end pose (table 0x800E7202), mode 1; step 3.
// - Step 3: 3319 in mode 6; step 4.
// - Step 4: at the end of the animation 3325 in mode 6; step 5.
// - Step 5: as step 1 (to step 6).
// - Step 6: as step 2 (to step 7).
// - Step 7: nothing more.
void state_76_eliminated_collapse() {
    Wrestler *w = g_cur_wrestler;
    keep_in_bounds_self(w, 2.0f, 0, 0xFFFFE);
    w->flags_hi |= flags_hi::Busy;
    w->flags_lo |= flags_lo::Down;  // lying
    switch ((u16)w->state_step) {  // read with lhu; jump table 0x800E8468
    case 0:
        wrestler_set_anim(w, 3314, 3);
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 1:
    case 5:
        if (w->anim_frames_left > 0)
            break;
        anim_end_apply(w);
        pose_lying_set_flags(w);  // ? result unused
        w->state_step = (s16)(w->state_step + 1);
        w->flags_lo |= flags_lo::RunAgain;  // rerun the new state now (flags_hi unchanged)
        break;
    case 2:
    case 6:
        w->flags_hi |= flags_hi::Busy;  // (flags_lo | 0)
        // the lying animations by end pose (s16 table at 0x800E7202, Revenge's A_LYING_ANIMS); pose read with lb
        wrestler_set_anim(w, mem_s16(A_LYING_ANIMS + 2u * (u32)(s32)w->end_pose), 1);
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 3:
        wrestler_set_anim(w, 3319, 6);
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 4:
        if (w->anim_frames_left > 0)
            break;
        wrestler_set_anim(w, 3325, 6);
        w->state_step = (s16)(w->state_step + 1);
        break;
    case 7:
        break;
    }
}

// N64 0x800DD970: C-up on the apron (or from the turnbuckle): the partner climbs in (state 0x55) when
// wrestler_may_act lets it, and on a save (tag match, tagging required, not legal, its partner's flags_hi
// 0x800) re-targets: the illegal opponent when the partner holds, the legal one when it is held; otherwise,
// standing at its own corner, it reaches
// for the tag (0x73); from any other state, facing its own corner (dir 0 for team A, 2 for team B), straight
// to 0x73 step 2. Returns 1 when it changed state, 0 when not.
// - Standing (0x01) and wrestler_may_act: state 0x55 now; then, tag match (match type 0x200) without rule 0x40,
//   not LEGAL (flags_lo 2), partner_flags[0] (the partner's flags_hi) 0x800, the partner (slot ^ 1) present:
//   partner in 0x31 / 0x35 / 0x37 / 0x64 / 0x66: opponent = slot ^ 2, or else slot ^ 3, whichever is present
//   and not LEGAL; partner in 0x32 / 0x36 / 0x38 / 0x65 / 0x67: the same with LEGAL. Returns 1.
// - Standing and not allowed: on_own_corner -> state 0x73 now, 1; else 0.
// - Not standing: tag match, not LEGAL, facing its corner -> state 0x73 now with state_step 2, 1; else 0.
// Revenge: apron_partner_start (0x800D9568). Medium confidence.
s32 apron_enter_try(Wrestler *w) {
    s8 other;  // sp+39
    if (w->state == state::Standing) {  // 0x01
        if (wrestler_may_act(w)) {
            wrestler_set_state_now(w, state::ClimbOnto);  // 0x55: climb in
            // flags_hi & 0 / flags_lo & 2: the 64-bit flag pair tested as two words; flags_lo 2 = LEGAL.
            // partner_flags[0] & 0x800 / partner_flags[1] & 0: the partner's flags pair; flags_hi 0x800 = pinning /
            // holding (the save, tag_team.md).
            // two teams; tagging needed
            if ((mem_u16(A_MATCH_TYPE) & match_type::Tag) && !(mem_u16(A_MATCH_RULES) & match_rules::NoTag) &&
                !((w->flags_hi & 0u) != 0 || (w->flags_lo & flags_lo::Legal) != 0) &&
                ((w->partner_flags[0] & flags_hi::InHold) != 0 || (w->partner_flags[1] & 0u) != 0)) {
                other = (s8)(w->slot ^ 1);  // the tag partner
                if ((u32)(s32)other >= 4) WT_UNDECOMPILED("apron_enter_try: partner slot out of range");  // not checked
                if (g_wrestlers[other].roster_id != -1) {
                    switch (g_wrestlers[other].state) {
                    case 49:   // 0x31 pin, attacker
                    case 53:   // 0x35 ground hold, attacker
                    case 55:   // 0x37 pin from a move, attacker
                    case 100:  // 0x64 rear hold, attacker
                    case 102:  // 0x66 carry, attacker
                        // the partner is on top: an opponent present and not LEGAL
                        other = (s8)(w->slot ^ 2);
                        // not checked
                        if ((u32)(s32)other >= 4) WT_UNDECOMPILED("apron_enter_try: opponent slot out of range");
                        if (g_wrestlers[other].roster_id != -1 &&
                            !((g_wrestlers[other].flags_hi & 0u) != 0 || (g_wrestlers[other].flags_lo & flags_lo::Legal) != 0)) {
                            w->opponent = other;
                            break;
                        }
                        other = (s8)(other ^ 1);
                        // not checked
                        if ((u32)(s32)other >= 4) WT_UNDECOMPILED("apron_enter_try: opponent slot out of range");
                        if (g_wrestlers[other].roster_id != -1 &&
                            !((g_wrestlers[other].flags_hi & 0u) != 0 || (g_wrestlers[other].flags_lo & flags_lo::Legal) != 0)) {
                            w->opponent = other;
                            break;
                        }
                        break;
                    case 50:   // 0x32 pin, defender
                    case 54:   // 0x36 ground hold, defender
                    case 56:   // 0x38 pin from a move, defender
                    case 101:  // 0x65 rear hold, defender
                    case 103:  // 0x67 carry, defender
                        // the partner is underneath: an opponent present and LEGAL
                        other = (s8)(w->slot ^ 2);
                        // not checked
                        if ((u32)(s32)other >= 4) WT_UNDECOMPILED("apron_enter_try: opponent slot out of range");
                        if (g_wrestlers[other].roster_id != -1 &&
                            ((g_wrestlers[other].flags_hi & 0u) != 0 || (g_wrestlers[other].flags_lo & flags_lo::Legal) != 0)) {
                            w->opponent = other;
                            break;
                        }
                        other = (s8)(other ^ 1);
                        // not checked
                        if ((u32)(s32)other >= 4) WT_UNDECOMPILED("apron_enter_try: opponent slot out of range");
                        if (g_wrestlers[other].roster_id != -1 &&
                            ((g_wrestlers[other].flags_hi & 0u) != 0 || (g_wrestlers[other].flags_lo & flags_lo::Legal) != 0)) {
                            w->opponent = other;
                            break;
                        }
                        break;
                    default:
                        break;
                    }
                }
            }
            return 1;
        }
        if (on_own_corner(w)) {
            wrestler_set_state_now(w, state::ApronPartnerWaiting);  // 0x73: reach for the tag
            return 1;
        }
        return 0;
    }
    // flags_lo Legal and TeamA (each tested with flags_hi & 0 as the 64-bit pair).
    if ((mem_u16(A_MATCH_TYPE) & match_type::Tag) && !((w->flags_hi & 0u) != 0 || (w->flags_lo & flags_lo::Legal) != 0)) {
        if ((((w->flags_hi & 0u) != 0 || (w->flags_lo & flags_lo::TeamA) != 0) && w->dir == 0) ||
            (!((w->flags_hi & 0u) != 0 || (w->flags_lo & flags_lo::TeamA) != 0) && w->dir == 2)) {
            wrestler_set_state_now(w, state::ApronPartnerWaiting);  // 0x73
            w->state_step = 2;
            return 1;
        }
        return 0;
    }
    return 0;
}

// N64 0x800DDE78: whether the wrestler (flags_lo 0x8, on the apron) stands at its team's corner: joint 1 (pelvis)
// x and z both above 20 for team A (flags_lo 0x20000000), both below -20 for team B. Returns 1 or 0.
// Revenge: apron_side_ok (0x800D9814).
s32 on_own_corner(Wrestler *w) {
    // flags_hi & 0 / flags_lo & OnApron: the 64-bit flag pair tested as two words.
    if (!((w->flags_hi & 0u) != 0 || (w->flags_lo & flags_lo::OnApron) != 0))
        return 0;
    if ((w->flags_hi & 0u) != 0 || (w->flags_lo & flags_lo::TeamA) != 0) {  // team A
        // f64 20.0 (0x4034000000000000, built in registers); the f32 widened (cvt.d.s)
        if (20.0 < (f64)w->point_120.x && 20.0 < (f64)w->point_120.z)
            return 1;
        return 0;
    }
    // f64 -20.0 (0xC034000000000000, built in registers)
    if ((f64)w->point_120.x < -20.0 && (f64)w->point_120.z < -20.0)
        return 1;
    return 0;
}

// N64 0x800DE418: is wrestler w close enough to its partner to tag? Takes the joint-1 (pelvis) distances
// on the two ground axes, swapped by side (sides 0/2: x then z; sides 1/3: z then x), and is true when
// the first is under 90 and the second under 80.
// Revenge: wrestler_bbox (0x800C2B8C). Not the same function (that one refreshes joint radii); no counterpart
// decompiled from.
s32 tag_reach(s16 side, Wrestler *w, Wrestler *partner) {
    f32 first;   // sp+44
    f32 second;  // sp+40
    // ? A side other than 0-3 leaves both locals uninitialised in the original (stack garbage
    // decides the result); zeroed here, which makes such a call return 1.
    first = 0.0f;
    second = 0.0f;
    switch (side) {
        case ring_side::Far:
        case ring_side::Near:
            first = absf(w->point_120.x - partner->point_120.x);
            second = absf(w->point_120.z - partner->point_120.z);
            break;
        case ring_side::Right:
        case ring_side::Left:
            first = absf(w->point_120.z - partner->point_120.z);
            second = absf(w->point_120.x - partner->point_120.x);
            break;
    }
    if ((f64)first < 90.0 && (f64)second < 80.0)  // f64 90.0 at 0x800E90E0, f64 80.0 inline
        return 1;
    return 0;
}

}  // namespace wt
