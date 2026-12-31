// Grapples: the attempt (state 0x50: the reach, who it catches, what that becomes), the lock-up
// (0x51 attacker / 0x52 defender: the slide into position, walking while locked, the time limit,
// the move input and the defender's reversal roll).
#include "nm_funcs.h"

namespace nm {

namespace {

enum : u32 {
    A_ROPE_ALONG_CW = 0x801469C0,       // u16[4]: the d-pad along the rope by side, clockwise on screen (grapple_walk)
    A_ROPE_ALONG_CCW = 0x801469C8,      // u16[4]: the d-pad along it the other way
    A_LOCKUP_MOVES = 0x801469D0,  // s16[2][2][4]: front lock-up moves by strong, B, direction
    A_LOCKUP_MOVES_REAR = 0x801469F0, // s16[2][2][2]: rear lock-up moves by strong, B, any direction
    A_CORNER_MOVES = 0x80146A00,  // s16[2][2][2]: moves on an opponent slumped in the corner by rear, strong, B
};

inline u32 pair_rec(s32 slot) { return A_GRAPPLE_PAIRS + 24u * (u32)slot; }

// N64 0x800EC7D8: the variant of a move for this defender: move_num + 1-4, the 2-bit entry for the move's
// animation number in the table of the defender's build (0x80090BA0, 720 bytes each, attrs +1).
s32 move_anim_offset(const Wrestler *w, const Wrestler *d, s32 move) {
    s32 anim_num = move ? mem_s16(A_MOVE_RECORD_IDS + 1096u * (u32)w->slot + 2u * (u32)move) : w->move_record_id;
    if (!move)
        move = w->move_num;
    s32 build = mem_s8(d->attrs + offsetof(WrestlerAttrs, move_variant));
    u8 variants = mem_u8(A_BUILD_MOVE_VARIANTS + 720u * (u32)build + (u32)(anim_num / 4));
    return move + ((variants >> (6 - 2 * (anim_num & 3))) & 3) + 1;
}

// N64 0x800ED518: whether the defender reverses this grapple move (record flag 0x01, trait WeightSuperHeavy, not
// from a normal mode against a finisher): reversal_flags 0x02 by chance_roll kind 8. Clears both reversal_flags first.
void reversal_check(Wrestler *d, Wrestler *att) {
    att->reversal_flags = 0;
    d->reversal_flags = 0;
    if ((mem_u32(att->move + 0x20) & 1) && (mem_u32(d->attrs + offsetof(WrestlerAttrs, traits)) & trait::WeightSuperHeavy) && ((d->meter_flags & meter_flags::FinisherMode) || !(att->meter_flags & meter_flags::FinisherMode))) {
        if (chance_roll(d, att, 8))
            d->reversal_flags = reversal_flags::MoveReversal;
    }
}

// N64 0x80128F5C: the defender's reversal of the move just started. Needs its reversal_flags 0x04 (from
// the roll in grapple_defender_input) and the move reversible (record flag 0x01).
// - In the lock-up from behind: 162 (trait WeightSuperHeavy), 85 (strong; the defender's grapple_flags = 4) or 84.
// - Across the ropes: 148 / 152.
// - The front lock-up and an opponent slumped in the corner instead start the move's own
//   reversal (a move number from move_anim_offset) as the defender's move and set its reversal_flags 0x02:
//   it takes over during the move, and 0 is returned.
// - Returns 1 for a reversal at once.
s32 grapple_reversal_start(Wrestler *att, Wrestler *def) {
    if (!(def->reversal_flags & reversal_flags::LockupReversal))
        return 0;
    if (!(mem_u32(att->move + 0x20) & 1))
        return 0;
    u32 flags = att->grapple_flags;
    s32 move = 0;
    if (flags & grapple_flags::Lockup) {
        if (!(flags & grapple_flags::Rear)) {
            def->reversal_flags |= reversal_flags::MoveReversal;
            wrestler_start_move(def, att->slot, move_anim_offset(att, def, 0));
            return 0;
        }
        if (mem_u32(def->attrs + offsetof(WrestlerAttrs, traits)) & trait::WeightSuperHeavy) {
            move = 162;
        } else if (flags & grapple_flags::Strong) {
            def->grapple_flags = grapple_flags::Strong;
            move = 85;
        } else {
            move = 84;
        }
    } else if (flags & grapple_flags::CornerSlumped) {
        def->reversal_flags |= reversal_flags::MoveReversal;
        wrestler_start_move(def, att->slot, move_anim_offset(att, def, 0));
        return 0;
    } else {
        if (flags & grapple_flags::DefenderOnApron)
            move = 148;
        if (flags & grapple_flags::AttackerOnApron)
            move = 152;
    }
    wrestler_start_move(def, def->slot, move);
    stats_count(def, att, hit_stat::Reversal);
    return 1;
}

}  // namespace

// N64 0x800EBB28: w's per-frame slide vector from `from` to `to` over `frames` frames (the whole
// way when 0).
void slide_vector(Wrestler *w, const Vec3 *from, const Vec3 *to, s32 frames) {
    Vec3 step;
    vec_sub(from, to, &step);
    if (frames != 0) {
        f32 n = (f32)frames;
        step.x = step.x / n;
        step.y = step.y / n;
        step.z = step.z / n;
    }
    w->step_vec = step;
}

// N64 0x80128328: the lock-up's time limit: 90 frames against a finisher-mode opponent, 210 for
// a strong (grapple_flags 0x04) lock-up, else 150.
s32 lockup_time_limit(const Wrestler *w, const Wrestler *other) {
    if (other->meter_flags & meter_flags::FinisherMode)
        return 90;
    return (w->grapple_flags & grapple_flags::Strong) ? 210 : 150;
}

// N64 0x8012C974: keep_in_bounds for a pair: w is kept off the walls and `other` (and `other2`) get the same push.
u16 keep_in_bounds_pair(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u32 joints) {
    return keep_in_bounds(w, other, other2, scale, nullptr, nullptr, nullptr, 0, joints, 1);
}

// N64 0x8012C9B0: keep_in_bounds for w with its pair, which gets the same push: `until` is w's animation
// player (the others stop moving with w after its pair_free_frame).
u16 pair_follow(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, u16 mask, u32 joints) {
    return keep_in_bounds(w, other, other2, scale, &w->anim_player, nullptr, nullptr, mask, joints, 1);
}

// N64 0x80127DCC: the attacker's lock-up pose and place, by grapple_flags:
// - 0x800 the lock-up: 11905 the front hold / 11909 the squatting rear hold, at 73.5 / 53.5.
// - 0x100 an opponent slumped in the corner (0x18): 11913 grappling it in the corner / 11917
//   grappling low from behind, at 72.1 / 30 along its facing.
// - 0x200 across the ropes: 11921 (looks like the normal hold), 76 straight in from its apron line.
// - 0x400 from the apron: 11925 (a high hold, left arm out wide).
// - 0x200000 the clash: 11937 (pulling down to waist level).
// Sets the facing to turn to, the slide into place over 6 frames (slide_vector toward the point
// that far from the opponent, the position snapped to the body), and the turn per frame. Starts
// the animation (mode 2) and clears count_timer.
void grapple_anim_attacker(Wrestler *w, Wrestler *other) {
    w->lockup_facing = angle_to(&w->point_120, &other->point_120);
    w->slide_frames = 6;
    Vec3 offset = {0.0f, 0.0f, 0.0f};
    s32 anim = 0;
    u32 flags = w->grapple_flags;
    if (flags & grapple_flags::Lockup) {
        if (flags & grapple_flags::Rear) {
            anim = 11909;
            offset.z = 53.5f;
        } else {
            anim = 11905;
            offset.z = 73.5f;
        }
    }
    if (flags & grapple_flags::CornerSlumped) {
        if (flags & grapple_flags::Rear) {
            anim = 11917;
            w->lockup_facing = other->facing;
            offset.z = 30.0f;
        } else {
            anim = 11913;
            w->lockup_facing = angle_add(other->facing, 2048);
            offset.z = 72.1f;  // 0x42903333
        }
    }
    if (flags & grapple_flags::DefenderOnApron) {
        w->dir = (s16)other->ring_zone;
        other->dir = (s16)other->ring_zone;
        w->lockup_facing = mem_s32(A_SIDE_ANGLES + 4u * (u32)other->ring_zone);
        anim = 11921;
        offset.z = 76.0f;
    }
    if (flags & grapple_flags::AttackerOnApron) {
        w->dir = (s16)w->ring_zone;
        other->dir = (s16)w->ring_zone;
        w->lockup_facing = w->facing;
        anim = 11925;
    }
    if (flags & grapple_flags::Clash)
        anim = 11937;
    if (flags & grapple_flags::AttackerOnApron) {
        w->step_vec.x = 0.0f;
        w->step_vec.y = 0.0f;
        w->step_vec.z = 0.0f;
    } else {
        Vec3 target;
        if (flags & grapple_flags::DefenderOnApron) {
            Vec3 base;
            apron_line_pos(other, &base);
            point_at_offset(&base, &offset, angle_add(w->lockup_facing, 2048), &target);
        } else {
            point_at_offset(&other->point_120, &offset, angle_add(w->lockup_facing, 2048), &target);
        }
        target.y = w->point_120.y;
        slide_vector(w, &w->point_120, &target, w->slide_frames);
        w->pos.x = w->point_120.x;
        w->pos.z = w->point_120.z;
    }
    w->turn_step = NM_DIV(angle_diff(w->lockup_facing, w->facing), w->slide_frames);
    wrestler_set_anim(w, anim, 2);
    w->count_timer = 0;
}

// N64 0x80128014: the defender's lock-up pose from the attacker's grapple_flags:
// - 11906 / 11910: the lock-up (11910 being grappled in a squat from behind).
// - 11914 / 11918: slumped in the corner.
// - 11922: across the ropes, placed on the apron line.
// - 11926: from the apron, slides to 82.5 from the attacker.
// - The attacker's animation + 1 for the clash.
// Faces the attacker (or along it from behind); the position snaps to the body for 0xC80.
void grapple_defender_anim(Wrestler *w, Wrestler *att) {
    w->slide_frames = 6;
    u32 flags = att->grapple_flags;
    s32 anim = g_wrestler_ctx.slot;  // leftover s3: wrestler_tick's slot (unreachable with lock-up flags)
    if (flags & grapple_flags::Lockup) {
        if (flags & grapple_flags::Rear) {
            anim = 11910;
            w->lockup_facing = att->lockup_facing;
        } else {
            anim = 11906;
            w->lockup_facing = angle_add(att->lockup_facing, 2048);
        }
    }
    if (flags & grapple_flags::CornerSlumped) {
        if (flags & grapple_flags::Rear) {
            anim = 11918;
            w->lockup_facing = att->lockup_facing;
        } else {
            anim = 11914;
            w->lockup_facing = angle_add(att->lockup_facing, 2048);
        }
    }
    if (flags & grapple_flags::DefenderOnApron) {
        anim = 11922;
        w->lockup_facing = angle_add(att->lockup_facing, 2048);
        apron_line_pos(w, &w->pos);
    }
    if (flags & grapple_flags::AttackerOnApron) {
        w->lockup_facing = angle_add(att->lockup_facing, 2048);
        Vec3 offset = {0.0f, 0.0f, 82.5f};
        Vec3 target;
        point_at_offset(&att->pos, &offset, angle_add(w->lockup_facing, 2048), &target);
        target.y = w->point_120.y;
        anim = 11926;
        slide_vector(w, &w->point_120, &target, w->slide_frames);
    }
    if (flags & (grapple_flags::Rear | grapple_flags::AttackerOnApron | grapple_flags::Lockup)) {
        w->pos.x = w->point_120.x;
        w->pos.z = w->point_120.z;
    }
    if (flags & grapple_flags::Clash)
        anim = att->anim_id + 1;
    w->turn_step = NM_DIV(angle_diff(w->lockup_facing, w->facing), w->slide_frames);
    wrestler_set_anim(w, anim, 2);
}

// N64 0x801281FC: the attacker's slide into the lock-up.
// - While count_timer is below the slide frames: moves by step_vec, turns by turn_step and (in a
//   lock-up) is kept in bounds with the pair at scale 16.
// - Done: faces lockup_facing and count_timer becomes the time limit. Returns 1 when done.
s32 lockup_slide_in(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (!((s16)w->count_timer < w->slide_frames)) {
        w->facing = w->lockup_facing;
        w->count_timer = (u16)lockup_time_limit(w, ctx->rec_a);
        return 1;
    }
    wrestler_translate(w, &w->step_vec);
    w->facing = angle_add(w->facing, w->turn_step);
    if (w->grapple_flags & grapple_flags::Lockup)
        keep_in_bounds_pair(w, ctx->rec_a, nullptr, 16.0f, 0xFFFFE);
    w->count_timer = (u16)(w->count_timer + 1);
    return 0;
}

// N64 0x801282BC: the defender's slide: past the slide frames it faces lockup_facing (1); else it
// moves by step_vec only from the apron (the attacker's grapple_flags 0x400) and turns by turn_step.
s32 lockup_slide_in_defender(Wrestler *w, const Wrestler *att) {
    if (w->slide_frames < (s16)w->count_timer) {
        w->facing = w->lockup_facing;
        return 1;
    }
    if (att->grapple_flags & grapple_flags::AttackerOnApron)
        wrestler_translate(w, &w->step_vec);
    w->facing = angle_add(w->facing, w->turn_step);
    return 0;
}

// N64 0x8012835C: moving while locked up (state 0x51 step 2).
// - The d-pad held 7 frames (aux_timer) switches walking on (scratch_flags 0x02).
// - In a lock-up (grapple_flags 0x800): a direction within 20 degrees of the facing (or past 160 from
//   it) walks both 2 units along the facing (forward or back); another direction turns both 45
//   units a frame away from it (until the attacker's back is to it), the attacker going round the
//   opponent. The attacker is placed at the pair distance from the opponent first.
// - Across the ropes (0x600): the d-pad along the rope moves both 2 units along it, either way.
// Both kept in bounds at scale 4; in a lock-up wall_dirs keeps the result.
void grapple_walk(WrestlerCtx *ctx, u32 pair) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    if (!(w->scratch_flags & 2)) {
        if (ctx->buttons & btn::DPad) {
            w->aux_timer = (u16)(w->aux_timer + 1);
            if (!((s16)w->aux_timer < 7))
                w->scratch_flags |= 2;
        } else {
            w->aux_timer = 0;
        }
        if (!(w->scratch_flags & 2))
            return;
    }
    u32 flags = w->grapple_flags;
    if (flags & grapple_flags::Lockup) {
        f32 along = 0.0f;
        s32 dir = dpad_dir8(ctx->buttons);
        if (dir != 0) {
            s32 dpad_diff = angle_diff(w->facing, mem_s32(A_DPAD_ANGLES + 4u * (u32)dir));
            if (abs_i(dpad_diff) < 228 || !(abs_i(dpad_diff) < 1821)) {
                along = abs_i(dpad_diff) < 1024 ? 2.0f : -2.0f;
            } else {
                s32 turn = dpad_diff >= 0 ? 45 : -45;
                w->facing = angle_add(w->facing, turn);
                o->facing = angle_add(o->facing, turn);
                mem_w32(pair + 16, (u32)angle_add(mem_s32(pair + 16), turn));
            }
        }
        Vec3 offset = {mem_f32(pair), mem_f32(pair + 4), mem_f32(pair + 8)};
        Vec3 target, step;
        point_at_offset(&o->pos, &offset, mem_s32(pair + 16), &target);
        target.y = w->pos.y;
        vec_sub(&w->pos, &target, &step);
        wrestler_translate(w, &step);
        vec_from_angle(w->facing, along, &step);
        wrestler_translate(w, &step);
        wrestler_translate(o, &step);
        w->wall_dirs = keep_in_bounds_pair(w, o, nullptr, 4.0f, 0xFFFFE);
        return;
    }
    if (!(flags & (grapple_flags::DefenderOnApron | grapple_flags::AttackerOnApron)))
        return;
    u32 zone = (u32)((flags & grapple_flags::DefenderOnApron) ? o->ring_zone : w->ring_zone);
    Vec3 step = {0.0f, 0.0f, 0.0f};
    if (mem_u16(A_ROPE_ALONG_CW + 2 * zone) & ctx->buttons) {
        switch (zone) {
        case ring_side::Far: step.x = 2.0f; break;
        case ring_side::Right: step.z = -2.0f; break;
        case ring_side::Near: step.x = -2.0f; break;
        case ring_side::Left: step.z = 2.0f; break;
        default: break;
        }
    }
    if (mem_u16(A_ROPE_ALONG_CCW + 2 * zone) & ctx->buttons) {
        switch (zone) {
        case ring_side::Far: step.x = -2.0f; break;
        case ring_side::Right: step.z = 2.0f; break;
        case ring_side::Near: step.x = 2.0f; break;
        case ring_side::Left: step.z = -2.0f; break;
        default: break;
        }
    }
    wrestler_translate(w, &step);
    wrestler_translate(o, &step);
    if (flags & grapple_flags::DefenderOnApron)
        keep_in_bounds_pair(o, w, nullptr, 4.0f, 0xFFFFE);
    else
        keep_in_bounds_pair(w, o, nullptr, 4.0f, 0xFFFFE);
}

// N64 0x80128770: the lock-up's clock.
// - A pause (match_play_stopped) or R pressed without A, B or L (pressed2) ends it at once.
// - count_timer counts down; below 0 the lock-up breaks: the break animation by the kind (mode 1)
//   and returns 2. Front 11907 letting go deliberately / rear 11911 struck and knocked away;
//   corner 11915 / rear-low 11919 giving up; ropes 11923 broken with an impact; apron 11927 dazed
//   on the rope, then struck.
// - Else the stick (stick_pushed) in finisher mode sets grapple_flags 0x400000 and returns 1.
// - Else 1 when A, B, L, C-up, C-down or C-right was pressed (not C-left).
s32 grapple_timer(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (match_play_stopped())
        w->count_timer = 0;
    if ((ctx->pressed2 & (btn::A | btn::B | btn::L | btn::R)) == btn::R)
        w->count_timer = 0;
    w->count_timer = (u16)(w->count_timer - 1);
    if ((s16)w->count_timer < 0) {
        u32 flags = w->grapple_flags;
        s32 anim = 0;
        if (flags & grapple_flags::Lockup)
            anim = (flags & grapple_flags::Rear) ? 11911 : 11907;
        if (flags & grapple_flags::CornerSlumped)
            anim = (flags & grapple_flags::Rear) ? 11919 : 11915;
        if (flags & grapple_flags::DefenderOnApron)
            anim = 11923;
        if (flags & grapple_flags::AttackerOnApron)
            anim = 11927;
        wrestler_set_anim(w, anim, 1);
        return 2;
    }
    if (ctx->stick_pushed != 0 && (w->grapple_flags & grapple_flags::FinisherMode)) {
        w->grapple_flags |= grapple_flags::FinisherCalled;
        return 1;
    }
    return (ctx->pressed & (btn::A | btn::B | btn::L | btn::CUp | btn::CDown | btn::CRight)) != 0;
}

// N64 0x8012906C: the defender's reversal roll in the lock-up: with A / B / L / R pressed (always
// for trait WeightSuperHeavy), once (reversal_flags 0x08), not against a finisher-mode attacker unless in finisher
// mode itself: chance_roll kind 1 gives reversal_flags 0x04 (a ringside ally, role_flags 0x01,
// only with the trait).
void grapple_defender_input(Wrestler *d, Wrestler *att, u16 pressed) {
    if (!(d->meter_flags & meter_flags::FinisherMode) && (att->meter_flags & meter_flags::FinisherMode))
        return;
    if (d->reversal_flags & reversal_flags::ReversalTried)
        return;
    if (mem_u32(d->attrs + offsetof(WrestlerAttrs, traits)) & trait::WeightSuperHeavy)
        pressed = btn::A | btn::B | btn::L | btn::R;
    if (!(pressed & (btn::A | btn::B | btn::L | btn::R)))
        return;
    if (chance_roll(d, att, 1)) {
        if (!(d->role_flags & role_flags::RingsideAlly) || (mem_u32(d->attrs + offsetof(WrestlerAttrs, traits)) & trait::WeightSuperHeavy))
            d->reversal_flags |= reversal_flags::LockupReversal;
    }
    d->reversal_flags |= reversal_flags::ReversalTried;
}

// N64 0x8011C5AC: C-down / C-up in the lock-up: aims the whip (whip_direction) and checks the wall
// that way (into zone_info) for the ropes, a ring side, a table or a raised place's edge, starting the
// matching place move (0x0D / 0x0E, 0x0F / 0x10) and returning 1 / 2 for the caller's choice.
// - Not in the cage match.
// - The whip's line (100 along the d-pad's angle) must hit a wall the wrestler does not face (its
//   facing within 135 degrees of the wall's normal).
// - A place wall (+0x28 0x80) picks the move and scratch_flags bit by id:
//   - 0x0D / 0x0E, off to the floor: the ropes 1-4 (0x01, not in the ring under rule 0x400), or the edge of
//     raised place 0x40 / 0x80 / 0x100 / 0x200 (+0x26 0x20 / 0x40 / 0x80 / 0x1000: 0x10 / 0x20 / 0x80 / 0x200).
//   - 0x0F / 0x10, up onto it: the ring from the floor 29-54 (0x02), the announce table 25-27 (0x04), raised
//     place 0x80 166 (0x08), the breakable tables 156-159 (0x40) and 196-199 (0x100; 197 / 199 only once
//     g_tables_intact 0x20 / 0x40 is clear).
s32 lockup_place_move(WrestlerCtx *ctx) {
    if (g_match_type & match_type::Cage)
        return 0;
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    Vec3 whip_line, facing_dir;
    vec_from_angle(mem_s32(A_DIR8_ANGLES + 4u * (u32)whip_direction(ctx)), 100.0f, &whip_line);
    if (!move_hits_segment(w, &whip_line))
        return 0;
    vec_from_angle(w->facing, 1.0f, &facing_dir);
    {
        u32 zone = w->zone_info;
        Vec3 normal = {mem_f32(zone + 24), mem_f32(zone + 28), mem_f32(zone + 32)};
        if (!(-0.707106781 < (f64)vec_cos_angle(&facing_dir, &normal)))
            return 0;
    }
    u32 zone = w->zone_info;
    if (mem_u16(zone + 0x28) & 0x80) {
        s16 id = mem_s16(zone + 0x24);
        u16 zone_flags = mem_u16(zone + 0x26);
        u8 tables = mem_u8(A_TABLES_INTACT);
        s32 place_state = 0, bit = 0;
        if ((u16)(id - 1) < 4 && (!(w->location & location::InRing) || !(g_match_rules & match_rules::OverTheTop))) {
            place_state = 13; bit = 1;
        } else if ((u16)(id - 29) < 26) {
            place_state = 15; bit = 2;
        } else if ((u16)(id - 25) < 3) {
            place_state = 15; bit = 4;
        } else if (zone_flags & 0x20) {
            place_state = 13; bit = 0x10;
        } else if (id == 166) {
            place_state = 15; bit = 8;
        } else if (zone_flags & 0x40) {
            place_state = 13; bit = 0x20;
        } else if ((u16)(id - 156) < 4) {
            place_state = 15; bit = 0x40;
        } else if (zone_flags & 0x80) {
            place_state = 13; bit = 0x80;
        } else if ((u16)(id - 196) < 4 &&
                   ((id == 197 && !(tables & 0x20)) || (id == 199 && !(tables & 0x40)) || id == 0xC4 || id == 0xC6)) {
            place_state = 15; bit = 0x100;
        } else if (zone_flags & 0x1000) {
            place_state = 13; bit = 0x200;
        }
        if (place_state) {
            wrestler_pair_set_state_move(w, place_state, o, place_state + 1);
            w->scratch_flags |= (u16)bit;
            return 1;
        }
    }
    // A doorway to another area (+0x28 0x200) the opponent would be whipped through: the drag (2) when the
    // opponent is a legal man, outside type 0x100000 and rule 0x200000.
    vec_scale(&whip_line, 2.0f, &whip_line);
    if (move_hits_segment(o, &whip_line) && (mem_u16(o->zone_info + 0x28) & 0x200))
        w->zone_info = o->zone_info;
    if (!(mem_u16(w->zone_info + 0x28) & 0x200))
        return 0;
    if (!(o->role_flags & role_flags::Legal) || (g_match_type & match_type::Ladder) || (g_match_rules & match_rules::NoAreaChange))
        return 0;
    return 2;
}

// N64 0x800EDACC: whether a special move may start; attrs +0x3C is the set of specials the wrestler
// has.
// - 94 / 95: bit 0x04, finisher mode, the opponent with action_flags 0x20 and run_flags 0x220 in the same
//   place.
// - 147 / 151 (across the ropes): grapple_flags 0x200 / 0x400, bit 0x80 / 0x100, and a strong grapple
//   started in finisher mode (grapple_flags 0x05 both). The opponent is not read here (lockup_input passes none).
// - 257 / 275: bit 0x200 / 0x800, finisher mode, the opponent not down (action_flags 0x08).
// - 262: bit 0x400, finisher mode, the opponent down.
// - Anything else: no.
s32 move_allowed(const Wrestler *w, const Wrestler *opp, s32 move) {
    u16 specials = mem_u16(w->attrs + offsetof(WrestlerAttrs, has_move_b));
    switch (move) {
    case 94:
    case 95:
        if (!(specials & 4) || !(w->meter_flags & meter_flags::FinisherMode) || !(opp->action_flags & action_flags::Running) || !(opp->run_flags & (run_flags::Whipped | run_flags::RopeReversal)))
            return 0;
        return (w->location & opp->location & (location::InRing | location::OnFloor)) ? 1 : 0;
    case 147:
    case 151: {
        u32 flags = w->grapple_flags;
        if (!(flags & (move == 147 ? grapple_flags::DefenderOnApron : grapple_flags::AttackerOnApron)))
            return 0;
        if (!(specials & (move == 147 ? 0x80 : 0x100)))
            return 0;
        return (flags & (grapple_flags::FinisherMode | grapple_flags::Strong)) == (grapple_flags::FinisherMode | grapple_flags::Strong);
    }
    case 257:
    case 275:
        if (!(specials & (move == 257 ? 0x200 : 0x800)) || !(w->meter_flags & meter_flags::FinisherMode))
            return 0;
        return !(opp->action_flags & action_flags::Down);
    case 262:
        if (!(specials & 0x400) || !(w->meter_flags & meter_flags::FinisherMode))
            return 0;
        return (opp->action_flags & action_flags::Down) ? 1 : 0;
    default:
        return 0;
    }
}

// The finisher (A+B in a strong grapple with finisher mode ready, grapple_flags 0x400000) on an opponent
// slumped in the corner: 128 front, 138 rear (0x80 | (rear ? 0x0A : 0)).
static s32 corner_finisher(u32 flags) { return (flags & grapple_flags::Rear) ? 138 : 128; }

// N64 0x8012888C: the lock-up's move input (state 0x51 step 4): returns 0 with a move started
// (then 0x55 / 0x56), 1 with both states set here, 2 for nothing (back to step 2), 3 for a reversal
// (the defender's roll), 4 for L (the walk round, step 10). By the kind of lock-up (grapple_flags):
// - running into an opponent on the apron (0x240): move 145, and a move with record flags 0x1800
//   from the apron (location 0x02) goes to the pair 0x59 / 0x5A;
// - running into an opponent slumped in the corner (0x140): move 108, rear 130;
// - across the ropes (0x600, one of them on the apron): with finisher mode ready (0x400000) the
//   apron special 147 (defender on the apron, 0x200) or 151 (attacker on the apron) when
//   move_allowed; A / B: 145 / 146 (defender on the apron) or 149 / 150 by strong (0x04), 0x59 / 0x5A
//   as above; C-down: the pair 0x11 / 0x12 (defender on the apron) or 0x13 / 0x14; else as below;
// - an opponent slumped in the corner (0x100, its frame_flags 0x02 / 0x04 from state 0x18): the
//   finisher 128 / 138 when ready (0x400000 and strong); A+B+L+R in a strong grapple started in finisher
//   mode (0x01) in a tag match on the partner (a double team); A+B with 0x01 strong at an opponent
//   without role_flags 0x01 on the opponent's own slot; L from the front flips it into the corner
//   (0x3E / 0x3F: hung upside down); A / B: 0x80146A00 [rear][strong][B] (108 / 113 / 118 / 123
//   front, 130 / 132 / 134 / 136 rear);
// then for every kind:
// - C-down (not across the ropes or from behind, 0x680): lockup_place_move into the whip 0x0B /
//   0x0C or (its result 2) the drag 0xD0 / 0xD1;
// - C-up (not 0x700 / rear): a place move when lockup_place_move returns 1;
// - C-right in a cage match (not rear or at the corner): the cage whip (grapple_flags 0x10000000, 0x0B /
//   0x0C);
// - then the normal standing lock-up (0x800): the finisher 70 / 81 when ready, the double-team
//   finisher, A / B with the d-pad from the tables by strong (0x04), B and direction (rear: any
//   direction), the trait WeightSuperHeavy turning a non-0x2000 move into 159 / 161;
// - finally, from behind, C-up the carry 0x81 / 0x82, C-down the standing hold from behind 0x7F / 0x80.
// No replay runs an apron move with record flags 0x1800 (0x59 / 0x5A), or the partner's finisher from behind or in the
// corner; those are read from the code.
s32 lockup_input(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    u32 flags = w->grapple_flags;
    if ((flags & (grapple_flags::Running | grapple_flags::DefenderOnApron)) == (grapple_flags::Running | grapple_flags::DefenderOnApron)) {
        wrestler_start_move(w, ctx->slot, 145);
        if (grapple_reversal_start(w, o))
            return 3;
        if (!(mem_u32(w->move + 0x20) & 0x1800))
            return 0;
        if (!(w->location & location::OnApron))
            return 0;
        wrestler_pair_set_state_move(w, state::MoveFollowUpWalkAttacker, o, state::MoveFollowUpDefender);
        return 1;
    }
    if ((flags & (grapple_flags::Running | grapple_flags::CornerSlumped)) == (grapple_flags::Running | grapple_flags::CornerSlumped)) {
        wrestler_start_move(w, ctx->slot, (flags & grapple_flags::Rear) ? 130 : 108);
        return grapple_reversal_start(w, o) ? 3 : 0;
    }
    if (flags & (grapple_flags::DefenderOnApron | grapple_flags::AttackerOnApron)) {
        if (flags & grapple_flags::FinisherCalled) {
            s32 special = (flags & grapple_flags::DefenderOnApron) ? 0x93 : 0x97;
            if (move_allowed(w, nullptr, special)) {
                wrestler_start_move(w, ctx->slot, special);
                return 0;
            }
        }
        u16 input = ctx->pressed2;
        if (input & (btn::A | btn::B)) {
            u32 current = w->grapple_flags;
            s32 move;
            if (current & grapple_flags::DefenderOnApron)
                move = (current & grapple_flags::Strong) ? 146 : 145;
            else
                move = (current & grapple_flags::Strong) ? 150 : 149;
            wrestler_start_move(w, ctx->slot, move);
            if (grapple_reversal_start(w, o))
                return 3;
            if (!(mem_u32(w->move + 0x20) & 0x1800))
                return 0;
            if (!(w->location & location::OnApron))
                return 0;
            wrestler_pair_set_state_move(w, state::MoveFollowUpWalkAttacker, o, state::MoveFollowUpDefender);
            return 1;
        }
        if (input & btn::CDown) {
            if (w->grapple_flags & grapple_flags::DefenderOnApron)
                wrestler_pair_set_state_move(w, state::RopesLockupPushFromRingAttacker, o, state::RopesLockupPushFromRingDefender);
            else
                wrestler_pair_set_state_move(w, state::RopesLockupPushFromApronAttacker, o, state::RopesLockupPushFromApronDefender);
            return 1;
        }
    }
    flags = w->grapple_flags;
    if (flags & grapple_flags::CornerSlumped) {
        if ((flags & grapple_flags::FinisherCalled) && (flags & grapple_flags::Strong)) {
            wrestler_start_move(w, ctx->slot, corner_finisher(flags));
            return 0;
        }
        if ((flags & grapple_flags::FinisherMode) && (ctx->pressed2 & (btn::A | btn::B | btn::L | btn::R)) == (btn::A | btn::B | btn::L | btn::R) && (flags & grapple_flags::Strong) && (g_match_type & match_type::Tag) &&
            w->partner != w->slot) {
            wrestler_start_move(w, w->partner, corner_finisher(flags));
            return 0;
        }
        flags = w->grapple_flags;
        if ((flags & grapple_flags::Strong) && (flags & grapple_flags::FinisherMode) && (ctx->pressed2 & (btn::A | btn::B)) == (btn::A | btn::B) && !(o->role_flags & role_flags::RingsideAlly)) {
            wrestler_start_move(w, ctx->slot_a, corner_finisher(flags));
            return 0;
        }
        if ((ctx->pressed2 & btn::L) && !(w->grapple_flags & grapple_flags::Rear)) {
            wrestler_pair_set_state_move(w, state::LockupCornerHangFlipAttacker, o, state::LockupCornerHangFlipDefender);
            return 1;
        }
        u16 input = ctx->pressed2;
        if (input & (btn::A | btn::B)) {
            u32 current = w->grapple_flags;
            u32 is_b = (input & btn::A) ? 0 : 1;
            s32 move = mem_s16(A_CORNER_MOVES + ((current >> 4) & 8) + (current & 4) + 2 * is_b);
            wrestler_start_move(w, ctx->slot, move);
            return grapple_reversal_start(w, o) ? 3 : 0;
        }
    }
    if ((ctx->pressed2 & btn::CDown) && !(w->grapple_flags & (grapple_flags::Rear | grapple_flags::DefenderOnApron | grapple_flags::AttackerOnApron))) {
        if (lockup_place_move(ctx) == 2)
            wrestler_pair_set_state_move(w, state::DragAttacker, o, state::DragDefender);
        else
            wrestler_pair_set_state_move(w, state::IrishWhipAttacker, o, state::IrishWhipRunner);
        return 1;
    }
    if ((ctx->pressed2 & btn::CUp) && !(w->grapple_flags & (grapple_flags::CornerSlumped | grapple_flags::DefenderOnApron | grapple_flags::AttackerOnApron)) && !(w->grapple_flags & grapple_flags::Rear)) {
        if (lockup_place_move(ctx) == 1)
            return 1;
    }
    if ((ctx->pressed2 & btn::CRight) && (g_match_type & match_type::Cage) && !(w->grapple_flags & (grapple_flags::Rear | grapple_flags::CornerSlumped))) {
        w->grapple_flags |= grapple_flags::CageWhip;
        wrestler_pair_set_state_move(w, state::IrishWhipAttacker, o, state::IrishWhipRunner);
        return 1;
    }
    flags = w->grapple_flags;
    if (!(flags & grapple_flags::Lockup))
        goto no_lockup;
    if ((flags & grapple_flags::FinisherCalled) && (flags & grapple_flags::Strong)) {
        wrestler_start_move(w, ctx->slot, (flags & grapple_flags::Rear) ? 81 : 70);
        return 0;
    }
    if (flags & grapple_flags::FinisherMode) {
        if ((ctx->pressed2 & (btn::A | btn::B | btn::L | btn::R)) == (btn::A | btn::B | btn::L | btn::R) && (flags & grapple_flags::Strong) && (g_match_type & match_type::Tag) && w->partner != w->slot) {
            wrestler_start_move(w, w->partner, (flags & grapple_flags::Rear) ? 81 : 70);
            return 0;
        }
        if ((ctx->pressed2 & (btn::A | btn::B)) == (btn::A | btn::B) && (flags & grapple_flags::Strong) && !(o->role_flags & role_flags::RingsideAlly)) {
            wrestler_start_move(w, ctx->slot_a, (flags & grapple_flags::Rear) ? 81 : 70);
            return 0;
        }
    }
    if (!(w->scratch_flags & 8) && (ctx->pressed2 & btn::L))
        return 4;
    if (ctx->pressed2 & (btn::A | btn::B)) {
        s32 move;
        u32 is_b = (ctx->pressed2 & btn::A) ? 0 : 1;
        if (flags & grapple_flags::Rear) {
            u32 any_dir = (ctx->buttons & btn::DPad) ? 1 : 0;
            move = mem_s16(A_LOCKUP_MOVES_REAR + ((flags << 1) & 8) + 4 * is_b + 2 * any_dir);
        } else {
            u32 strong = (flags & grapple_flags::Strong) ? 1 : 0;
            u32 dir;
            if (ctx->buttons & btn::DUp)
                dir = 2;
            else if (ctx->buttons & btn::DDown)
                dir = 3;
            else
                dir = (ctx->buttons & (btn::DLeft | btn::DRight)) ? 1 : 0;
            move = mem_s16(A_LOCKUP_MOVES + 16 * strong + 8 * is_b + 2 * dir);
        }
        wrestler_start_move(w, ctx->slot, move);
        if ((mem_u32(o->attrs + offsetof(WrestlerAttrs, traits)) & trait::WeightSuperHeavy) && !(mem_u32(w->move + 0x20) & 0x2000))
            wrestler_start_move(w, ctx->slot, (w->grapple_flags & grapple_flags::Rear) ? 161 : 159);
        return grapple_reversal_start(w, o) ? 3 : 0;
    }
no_lockup:
    if (!(w->grapple_flags & grapple_flags::Rear))
        return 2;
    if (ctx->pressed2 & btn::CUp) {
        wrestler_pair_set_state_move(w, state::CarryAttacker, o, state::CarryDefender);
        return 1;
    }
    if (ctx->pressed2 & btn::CDown) {
        wrestler_pair_set_state_move(w, state::RearHoldAttacker, o, state::RearHoldDefender);
        return 1;
    }
    return 2;
}

// N64 0x80127214: sets three wrestlers on a double-team: a leads (0x83), b joins (0x84), `victim`
// takes it (0x85). Each attacker's side (grapple_flags 0x8000 / 0x10000) by which way it faces of the
// other; `kind` the move's grapple_flags bit.
void double_team_grapple_start(Wrestler *a, Wrestler *b, Wrestler *victim, u16 kind) {
    if (angle_diff(a->facing, b->facing) >= 0) {
        a->grapple_flags |= grapple_flags::DoubleTeamSide0;
        b->grapple_flags |= grapple_flags::DoubleTeamSide1;
    } else {
        a->grapple_flags |= grapple_flags::DoubleTeamSide1;
        b->grapple_flags |= grapple_flags::DoubleTeamSide0;
    }
    wrestler_set_state_free(a, state::DoubleTeamFirstAttacker);
    wrestler_set_state_free(b, state::DoubleTeamPartner);
    wrestler_set_state_free(victim, state::DoubleTeamVictim);
    a->action_flags |= action_flags::Busy;
    a->update_flags |= (update_flags::Updated | update_flags::PairLeader);
    b->action_flags |= action_flags::Busy;
    b->update_flags |= update_flags::Updated;
    victim->action_flags |= action_flags::Busy;
    victim->update_flags |= update_flags::Updated;
    a->grapple_flags |= (b->grapple_flags & grapple_flags::Strong) | kind;
    a->pair_slot = b->slot;
    a->pair_slot2 = victim->slot;
    a->opponent = victim->slot;
    a->third_slot = b->slot;
    b->opponent = victim->slot;
    b->third_slot = a->slot;
    b->grapple_flags = (b->grapple_flags & (grapple_flags::Rear | grapple_flags::DoubleTeamSide1 | grapple_flags::DoubleTeamSide0)) | (a->grapple_flags & (grapple_flags::DoubleTeamFront | grapple_flags::DoubleTeamBothRear | grapple_flags::DoubleTeamOneRear));
    victim->opponent = a->slot;
    victim->pair_other = a->slot;
    victim->third_slot = b->slot;
}

// N64 0x8012712C: a double-team grapple: when the defender is locked up (state 82, its own
// grapple_flags 0x800, count_timer under 11) in the same place as both, its opponent starts it.
// The kind by which of the two hold with grapple_flags 0x80 (0x1000 neither, 0x4000 one, 0x2000 both).
// 1 when started.
s32 grapple_double_team_check(Wrestler *att, Wrestler *def) {
    if ((def->location & g_wrestlers[def->opponent].location & att->location & (location::InRing | location::OnFloor | location::RaisedPlaces)) && def->state == state::LockupDefender &&
        (def->grapple_flags & grapple_flags::Lockup) && (s16)def->count_timer < 11) {
        Wrestler *lead = &g_wrestlers[def->opponent];
        bool lead_rear = lead->grapple_flags & grapple_flags::Rear, att_rear = att->grapple_flags & grapple_flags::Rear;
        double_team_grapple_start(lead, att, def, lead_rear ? (att_rear ? grapple_flags::DoubleTeamBothRear : grapple_flags::DoubleTeamOneRear) : (att_rear ? grapple_flags::DoubleTeamOneRear : grapple_flags::DoubleTeamFront));
        return 1;
    }
    return 0;
}

// N64 0x801260A4: the double-team grab of a running opponent (action_flags 0x20, no weapon).
// - When w and another wrestler both target it from its place, in the attempt (0x50 step 2), facing
//   it (1537+ apart) and within 180 of w, the one with the longer aux_timer leads.
// - Both get grapple_flags 0x1008 and a side (0x8000 / 0x10000 by their facings), are linked (third_slot),
//   take move 96 (both on the leader's slot) with the side's animation, and go to step 4.
s32 grapple_attempt_double(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    const Wrestler *target = ctx->rec_a;
    if (!(target->action_flags & action_flags::Running) || (target->weapon_flags & weapon_flags::HoldingWeapon))
        return 0;
    s32 own_slot = -1, other_slot = 0, n = 0;
    for (s32 i = 0; i < 4; i++) {
        const Wrestler *candidate = &g_wrestlers[i];
        if (i == target->slot || candidate->opponent != target->slot || !(candidate->location & target->location & (location::InRing | location::OnFloor | location::RaisedPlaces)))
            continue;
        if (candidate->state != state::GrappleAttempt || candidate->state_step != 2)
            continue;
        if (abs_i(angle_diff(target->facing, candidate->facing)) < 1537)
            continue;
        if (!((f64)dist_to(&w->pos, &candidate->pos) < 180.0))
            continue;
        n++;
        if (i == w->slot)
            own_slot = i;
        else
            other_slot = i;
    }
    if (own_slot == -1 || n < 2)
        return 0;
    Wrestler *other = &g_wrestlers[other_slot];
    Wrestler *lead = w, *second = other;
    if ((s16)w->aux_timer < (s16)other->aux_timer) {
        lead = other;
        second = w;
    }
    lead->grapple_flags |= (grapple_flags::Grab | grapple_flags::DoubleTeamFront);
    second->grapple_flags |= (grapple_flags::Grab | grapple_flags::DoubleTeamFront);
    if (angle_diff(lead->facing, second->facing) < 0) {
        lead->grapple_flags |= grapple_flags::DoubleTeamSide1;
        second->grapple_flags |= grapple_flags::DoubleTeamSide0;
    } else {
        lead->grapple_flags |= grapple_flags::DoubleTeamSide0;
        second->grapple_flags |= grapple_flags::DoubleTeamSide1;
    }
    lead->third_slot = second->slot;
    wrestler_start_move(lead, lead->slot, 96);
    wrestler_set_anim(lead, move_anim_id(lead, (lead->grapple_flags & grapple_flags::DoubleTeamSide1) ? 1 : 0), 3);
    lead->state_step = 4;
    second->third_slot = lead->slot;
    wrestler_start_move(second, lead->slot, 96);
    wrestler_set_anim(second, move_anim_id(second, (second->grapple_flags & grapple_flags::DoubleTeamSide1) ? 1 : 0), 3);
    second->state_step = 4;
    return 1;
}

// N64 0x80125F5C: a grapple from the floor at someone in the ring or on a raised place: 1 when the
// wall 80 ahead (move_hits_segment) is the one between them (+0x26 0x10 for the ring; a table's zone ids).
s32 grapple_attempt_from_floor(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (!(w->location & location::OnFloor))
        return 0;
    Vec3 ahead;
    vec_from_angle(w->facing, 80.0f, &ahead);
    if (!move_hits_segment(w, &ahead))
        return 0;
    u16 loc = ctx->rec_a->location;
    u16 id = mem_u16(w->zone_info + 0x24);
    if ((loc & location::InRing) && (mem_u16(w->zone_info + 0x26) & 0x10))
        return 1;
    if ((loc & location::Place40) && (u16)(id - 25) < 3)
        return 1;
    if ((loc & location::Place80) && id == 166)
        return 1;
    if ((loc & location::Place100) && (u16)(id - 156) < 4)
        return 1;
    if ((loc & location::Place200) && (u16)(id - 196) < 4)
        return 1;
    return 0;
}

// N64 0x80126EEC: what the attempt that caught `def` becomes, by where both stand:
// - on a ladder: 180 / 181;
// - from the apron: 127 / 128 (a defender slumped in the corner with its back to the turnbuckle, or one not slumped,
//   from behind);
// - floor to apron: 156 / 157 (grapple_flags 0x20000); floor to the ring: 134 / 135 (0x40000);
// - the cage wall: 205 / 206;
// - else the apron sides mark grapple_flags 0x400 / 0x200, a defender slumped in the corner 0x100 (dir
//   copied), then grapple_flags 0x800 is cleared, and set again unless 0x708 is set:
//   - with 0x708 clear and 0x40 set: the running grapple 160 / 161;
//   - else the lock-up 81 / 82 (the defender's grapple_flags copied without 0x04, its action_flags 0x20
//     cleared).
void grapple_start_pair(Wrestler *att, Wrestler *def) {
    if (def->location & location::OnLadder) {
        wrestler_pair_set_state_move(att, state::LadderPullOffAttacker, def, state::LadderPullOffDefender);
        return;
    }
    if (att->location & location::OnApron) {
        s32 rear_lift = 0;
        if (def->frame_flags & (frame_flags::CornerSlumpRising | frame_flags::CornerSlumpWaiting))
            rear_lift = !(def->pose_flags & pose_flags::FaceDown);
        else if (att->grapple_flags & grapple_flags::Rear)
            rear_lift = 1;
        if (rear_lift) {
            wrestler_pair_set_state_move(att, state::RearHoldAttacker, def, state::RearHoldDefender);
            def->grapple_flags = att->grapple_flags & ~grapple_flags::Strong;
            return;
        }
    }
    if (att->location & location::OnFloor) {
        if (def->location & location::OnApron) {
            att->grapple_flags |= grapple_flags::FloorToApron;
            wrestler_pair_set_state_move(att, state::GrappleFromFloorToApronAttacker, def, state::GrappleFromFloorToApronDefender);
            def->grapple_flags = att->grapple_flags;
            return;
        }
        if (def->location & (location::InRing | location::RaisedPlaces)) {
            att->grapple_flags |= grapple_flags::FloorToRing;
            wrestler_pair_set_state_move(att, state::GrappleFromFloorAttacker, def, state::GrappleFromFloorDefender);
            def->grapple_flags = att->grapple_flags;
            return;
        }
    }
    if ((att->location & location::InRing) && (def->location & location::CageWall)) {
        wrestler_pair_set_state_move(att, state::CageYankAttacker, def, state::CageYankDefender);
        return;
    }
    if (att->location & location::OnApron)
        att->grapple_flags |= grapple_flags::AttackerOnApron;
    if (def->location & location::OnApron)
        att->grapple_flags |= grapple_flags::DefenderOnApron;
    u32 flags = att->grapple_flags;
    if (!(flags & grapple_flags::AttackerOnApron) && (def->frame_flags & (frame_flags::CornerSlumpRising | frame_flags::CornerSlumpWaiting))) {
        att->grapple_flags = flags | grapple_flags::CornerSlumped;
        att->dir = def->dir;
    }
    flags = att->grapple_flags;
    att->grapple_flags = flags & ~grapple_flags::Lockup;
    s32 lockup;
    if (flags & (grapple_flags::Grab | grapple_flags::CornerSlumped | grapple_flags::DefenderOnApron | grapple_flags::AttackerOnApron)) {
        lockup = 1;
    } else {
        att->grapple_flags = (flags & ~grapple_flags::Lockup) | grapple_flags::Lockup;
        lockup = !(flags & grapple_flags::Running);
    }
    if (lockup) {
        wrestler_pair_set_state_move(att, state::LockupAttacker, def, state::LockupDefender);
        def->grapple_flags = att->grapple_flags & ~grapple_flags::Strong;
        def->action_flags &= (u16)~action_flags::Running;
    } else {
        wrestler_pair_set_state_move(att, state::RunningGrappleAttacker, def, state::RunningGrappleDefender);
    }
}

// N64 0x801269DC: what an attempt that reached `def` does. Returns 1 when it started the
// grapple; 0 when nothing came of it, but also after the deflections and the 64 / 65 pair.
// - On 0 the one caller (state_50_grapple_attempt step 4) does not return, so in those three cases the same tick
//   goes on to run the attacker's slide (2.0), bounds and move_event(ctx, 0) with the attacker already in its new
//   state at step 0 (0x6D deflected, 0x5C countered with move 90, 0x40 the yank down). The step is not advanced:
//   the target is only found inside the hit window, where the running attempt's step test cannot pass.
//   move_event does nothing until the reach animation has fewer than 2 frames left.
// - The timed A press (op 4) cannot pass for a defender slumped in the corner (0x18): only 0x32, 0x33 and 0x35
//   record the press (op 1), every route into 0x18 is the wrestler's own set_state_now, and the update that runs
//   again for it clears the "checked this frame" bit (op 0) before a handler that never sets it. So no clash
//   starts on a corner slump.
// - From behind (relative_position 0x08): grapple_flags 0x80.
// - A defender caught taunting (27) loses 10 spirit.
// - No grapple on a lying wrestler, one held without action_flags 0x200, or a guest referee counting or at a
//   hold (stay_flags 0x05); it drops its weapon.
// - A defender on the turnbuckle, climbing to it (0x95 step 3) or diving (121-125, not Busy) is caught (pair 136 / 137)
//   when the attacker is in the ring and not running.
//   act_flags 0x01 (climbing) is tested too, but the climb is Busy throughout and hit kind 0 passes over Busy.
// - A grab (0x08): the move pair 91 / 92, or the three-way 131 / 132 / 133 with a second attacker
//   (0x1000).
// - Not from a grab: the L evade 107 within 4 frames deflects (108 / 109, or 91 / 92 with move 90
//   against a running grapple), as does the timed L press (op 3; always 108 / 109); two attempts meeting (def in
//   0x50 step 4 before frame 3) clash with 0x200000; the timed A press (kind 4) joins with
//   0x200000; a defender in 52 with frame_flags 0x08 in the ring gets 64 / 65; 129 and a
//   locked-up defender refuse; the double team may take over; else grapple_start_pair.
s32 grapple_attempt_resolve(Wrestler *att, Wrestler *def) {
    if (relative_position(att, def) & 8)
        att->grapple_flags |= grapple_flags::Rear;
    if (def->state == state::Taunt)
        wrestler_add_spirit(def, -10);
    u16 def_action_flags = def->action_flags;
    if ((def_action_flags & action_flags::Down) || ((def_action_flags & action_flags::InHold) && !(def_action_flags & action_flags::RearHold)) || (def->stay_flags & stay_flags::OnTheMat))
        return 0;
    weapon_release(def, 0);
    if ((def->act_flags & (act_flags::Climbing | act_flags::Perched | act_flags::ClimbingDown | act_flags::Taunting)) || (def->state == state::ApronPartnerWaiting && def->state_step == 3) ||
        (!(def->action_flags & action_flags::Busy) && (u32)(def->state - state::TurnbuckleDiveMoves256And257) < 5)) {
        if ((att->location & location::InRing) && !(att->grapple_flags & grapple_flags::Running)) {
            att->grapple_flags = (def->act_flags & act_flags::Perched) ? (u32)grapple_flags::CatchInPlace : 0u;
            wrestler_pair_set_state_move(att, state::CatchFlyerAttacker, def, state::CatchFlyerDefender);
            return 1;
        }
        return 0;
    }
    u32 flags = att->grapple_flags;
    if (flags & grapple_flags::Grab) {
        if (flags & grapple_flags::Rear)
            return 0;
        if (!(flags & grapple_flags::DoubleTeamFront)) {
            wrestler_pair_set_state_move(att, state::CatchRunnerAttacker, def, state::CatchRunnerDefender);
            return 1;
        }
        Wrestler *third = &g_wrestlers[att->third_slot];
        if (third->state == state::GrappleAttempt && third->state_step == 4) {
            wrestler_set_state_free(att, state::DoubleTeamFirstAttacker);
            wrestler_set_state_free(third, state::DoubleTeamPartner);
            wrestler_set_state_free(def, state::DoubleTeamVictim);
            att->action_flags |= action_flags::Busy;
            third->action_flags |= action_flags::Busy;
            def->action_flags |= action_flags::Busy;
            att->update_flags |= (update_flags::Updated | update_flags::PairLeader);
            third->update_flags |= update_flags::Updated;
            def->update_flags |= update_flags::Updated;
            att->pair_slot = third->slot;
            att->pair_slot2 = def->slot;
            att->opponent = def->slot;
            third->opponent = def->slot;
            third->third_slot = att->slot;
            def->opponent = att->slot;
            def->pair_other = att->slot;
            def->third_slot = third->slot;
            return 1;
        }
        return 0;
    }
    s32 def_state;
    if (!(def->role_flags & role_flags::RingsideAlly)) {
        if (!(flags & grapple_flags::Rear)) {
            if (def->state == state::GrappleEvade) {
                if (!(att->location & def->location & (location::InRing | location::OnFloor | location::RaisedPlaces)) || (s16)def->count_timer > 4)
                    return 0;
                if (flags & grapple_flags::Running) {
                    wrestler_pair_set_state_move(def, state::CatchRunnerAttacker, att, state::CatchRunnerDefender);
                    wrestler_start_move(def, def->slot, 90);
                    return 0;
                }
                wrestler_pair_set_state_move(def, state::GrappleDeflectAttacker, att, state::GrappleDeflectDefender);
                return 0;
            }
            if (def->state != state::LockupDefender && timed_press_check(def, 0, 0, 3)) {
                wrestler_pair_set_state_move(def, state::GrappleDeflectAttacker, att, state::GrappleDeflectDefender);
                return 0;
            }
        }
        u32 current = att->grapple_flags;
        if (!(current & (grapple_flags::Running | grapple_flags::Rear)) && (att->location & def->location & (location::InRing | location::OnFloor | location::RaisedPlaces))) {
            if (def->state == state::GrappleAttempt && def->state_step == 4 && def->anim_frame < 3) {
                att->grapple_flags = current | grapple_flags::Clash;
                grapple_start_pair(att, def);
                return 1;
            }
            if (timed_press_check(def, 0, 0, 4)) {
                def_state = def->state;
                if (def_state != state::LockupDefender) {
                    att->grapple_flags |= grapple_flags::Clash;
                    grapple_start_pair(att, def);
                    return 1;
                }
                goto checks;
            }
        }
    }
    def_state = def->state;
    if (def_state != state::LockupDefender) {
        // Never true as called (0x80126DB4): the one caller's target comes from hit_candidates kind 0, whose exclude
        // mask (3 or 195 over action_flags) leaves out every Busy wrestler except one in 0x52, and nothing above
        // sets the defender's Busy or changes its state without returning.
        if (def->action_flags & action_flags::Busy)
            return 0;
        def_state = def->state;
    }
checks:
    if (def_state == state::CarryAttacker)
        return 0;
    if (def_state == state::HeldUpsideDown) {
        if ((att->location & def->location & location::InRing) && (def->frame_flags & frame_flags::HeldUpsideDown))
            wrestler_pair_set_state_move(att, state::YankDownAttacker, def, state::YankDownDefender);
        return 0;
    }
    if (def_state == state::LockupDefender && (def->grapple_flags & grapple_flags::Clash))
        return 0;
    if ((att->location & location::OnFloor) && (def->location & location::OnApron) && def->state != state::LockupDefender && !(att->grapple_flags & grapple_flags::Running)) {
        grapple_start_pair(att, def);
        return 1;
    }
    if (!(att->role_flags & role_flags::RingsideAlly) && !(att->grapple_flags & grapple_flags::Running) && grapple_double_team_check(att, def))
        return 1;
    if (def->state == state::LockupDefender)
        return 0;
    grapple_start_pair(att, def);
    return 1;
}

// N64 0x80126384: the wrestler a grapple attempt reaches this frame (-1 none), inside the hit
// window:
// - A grab (grapple_flags 0x08) takes any candidate within 90 and within 227 (about 20 degrees) of
//   straight ahead.
// - A running reach (0x40): the move's joints against the target's joint 1 by the summed radii.
// - Else (skipping one up a ladder past rung 3): a point ahead of the body at the left
//   hand's height (its distance the body to the left hand less half the distance between the hands),
//   against the target's joints 3 and 1 by the joint's radius (x 0.8 for joint 1) plus that half. In the
//   ring a target up on the cage wall below 320 only.
// - Instead of that point, two joints of the right arm against the target's joint 1: within 35 from
//   the apron (0x20), within 45 from the floor at one in the ring or on a raised place (never one
//   on a ladder).
s32 grapple_attempt_target(Wrestler *w) {
    if (w->anim_frame < w->anim_player.hit_start || w->anim_player.hit_end < w->anim_frame)
        return -1;
    s32 candidates[11];
    hit_candidates(w, 0, 0, candidates);
    u32 flags = w->grapple_flags;
    if (flags & grapple_flags::Grab) {
        for (s32 i = 0; candidates[i] != -1; i++) {
            s32 target = candidates[i];
            if (target >= 100)
                continue;
            const Wrestler *o = &g_wrestlers[target];
            if (!((f64)dist_to(&w->point_120, &o->point_120) <= 90.0))
                continue;
            s32 angle = angle_to(&w->point_120, &o->point_120);
            if (abs_i(angle_diff(w->facing, angle)) < 227)
                return target;
        }
        return -1;
    }
    if (flags & grapple_flags::Running) {
        for (s32 i = 0; candidates[i] != -1; i++) {
            s32 target = candidates[i];
            if (target >= 100)
                continue;
            const Wrestler *o = &g_wrestlers[target];
            for (s32 k = 0; k < 3; k++) {
                s32 joint = mem_s8(w->move + 13 + k);
                f32 limit = mem_f32(A_JOINT_RADIUS_1BASED + 112u * (u32)w->slot + 4u * (u32)joint) + mem_f32(A_JOINT_RADIUS + 112u * (u32)target);
                if (dist_to(wrestler_joint(w, joint - 1), &o->point_120) <= limit)
                    return target;
            }
        }
        return -1;
    }
    for (s32 i = 0; candidates[i] != -1; i++) {
        s32 target = candidates[i];
        if (target >= 100)
            continue;
        const Wrestler *o = &g_wrestlers[target];
        const Vec3 *point_a, *point_b;
        f32 reach;
        s32 two_points = 0;
        if ((w->location & location::OnFloor) && (o->location & (location::InRing | location::RaisedPlaces))) {
            if (o->location & location::OnLadder)
                continue;
            point_a = wrestler_joint(w, 16);
            point_b = wrestler_joint(w, 18);
            reach = 45.0f;
            two_points = 1;
        } else {
            if ((o->location & location::OnLadder) && o->ladder_rung >= 4)
                continue;
            if (flags & grapple_flags::FromApron) {
                point_a = wrestler_joint(w, 16);
                point_b = wrestler_joint(w, 17);
                reach = 35.0f;
                two_points = 1;
            }
        }
        if (two_points) {
            if (dist_to(point_a, &o->point_120) <= reach)
                return target;
            if (dist_to(point_b, &o->point_120) <= reach)
                return target;
            continue;
        }
        const Vec3 *right_hand = wrestler_joint(w, 16), *left_hand = wrestler_joint(w, 8);
        f32 half = (f32)((f64)dist_to(right_hand, left_hand) * 0.5);
        f32 ahead = dist_to(left_hand, &w->point_120) - half;
        Vec3 offset = {0.0f, 0.0f, ahead};
        Vec3 reach_point;
        point_at_offset(&w->point_120, &offset, w->facing, &reach_point);
        reach_point.y = left_hand->y;
        f32 dist = dist_to(&reach_point, wrestler_joint(o, 2));
        if (dist <= mem_f32(0x8016B734 + 112u * (u32)target) + half) {
            if (!(w->location & location::InRing) || !(o->location & location::CageWall) || (f64)o->pos.y < 320.0)
                return target;
        }
        dist = dist_to(&reach_point, &o->point_120);
        if ((f64)dist <= (f64)mem_f32(A_JOINT_RADIUS + 112u * (u32)target) * 0.8 + (f64)half) {
            if (!(w->location & location::InRing) || !(o->location & location::CageWall) || (f64)o->pos.y < 320.0)
                return target;
        }
    }
    return -1;
}

// N64 0x80125D44: what the attacker plays when the attempt starts:
// - From the apron: grapple_flags 0x20, on the apron line, 11902 / 11903 (strong).
// - At a running opponent (action_flags 0x20) in the same place:
//   - whipped (its run_flags 0x220): the grab 94 (0x400000), 88 / 92 (strong), 86 / 90 (+ 4 with
//     run_flags 0x40) with grapple_flags 0x08;
//   - facings at least 1821 (about 160 degrees) apart, no weapon: 86 / 88 with 0x08.
// - Else 11901 (tag: a grab from over the crowd barrier) when the attacker is on the floor and the
//   wall 80 ahead stands between it and the opponent (grapple_attempt_from_floor).
// - Else the reach 11892 (11896 in finisher mode) + 1 strong.
void grapple_attempt_start_anim(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    if (w->location & location::OnApron) {
        w->grapple_flags |= grapple_flags::FromApron;
        apron_line_pos(w, &w->pos);
        wrestler_set_anim(w, 0x2E7E | ((w->grapple_flags & grapple_flags::Strong) ? 1 : 0), 2);
        return;
    }
    if ((o->action_flags & action_flags::Running) && (w->location & o->location & (location::InRing | location::OnFloor | location::RaisedPlaces))) {
        if (o->run_flags & (run_flags::Whipped | run_flags::RopeReversal)) {
            w->grapple_flags |= grapple_flags::Grab;
            s32 move;
            if (w->grapple_flags & grapple_flags::FinisherCalled)
                move = 94;
            else if (w->grapple_flags & grapple_flags::Strong)
                move = 0x58 | ((o->run_flags & run_flags::StrongWhip) ? 4 : 0);
            else
                move = (o->run_flags & run_flags::StrongWhip) ? 90 : 86;
            wrestler_start_move(w, w->slot, move);
            wrestler_set_anim(w, move_anim_id(w, 0), 3);
            return;
        }
        if (!(o->weapon_flags & weapon_flags::HoldingWeapon) && abs_i(angle_diff(w->facing, o->facing)) >= 1821) {
            w->grapple_flags |= grapple_flags::Grab;
            wrestler_start_move(w, w->slot, (w->grapple_flags & grapple_flags::Strong) ? 88 : 86);
            wrestler_set_anim(w, move_anim_id(w, 0), 3);
            return;
        }
    }
    if (grapple_attempt_from_floor(ctx)) {
        wrestler_set_anim(w, 11901, 3);
        return;
    }
    s32 anim = (w->grapple_flags & grapple_flags::FinisherMode) ? 11896 : 11892;
    anim += (w->grapple_flags & grapple_flags::Strong) ? 1 : 0;
    wrestler_set_anim(w, anim, 3);
}

// N64 0x80125900: the grapple attempt (state 0x50).
// - Steps 0-2: the input history cleared, grapple_flags from the finisher mode, aux_timer counting.
//   - With pose_flags 0x80 (from state 27): the slide and bounds until the animation ends (on the
//     apron, then 11794: walking along the apron holding the ropes).
//   - Else walking and turning toward the opponent.
//   - The press kind: B becomes the strike 34 (step 1), a hold sets grapple_flags 0x04 (strong) and
//     either way step 3.
// - Step 3: drops the weapon, starts the reach (grapple_attempt_start_anim).
// - Step 4: turns toward the opponent (34 a frame) through the hit window, grapple_attempt_target
//   and grapple_attempt_resolve; off the apron the slide (2) and bounds (not during 11901, the
//   reach over the barrier / wall); a running attempt moves to step 5 after the hit window;
//   move_event.
// - Step 7 (the grapple out of the get-up crouch, 11894; grapple_flags 0x810, + 0x05 in finisher mode)
//   and step 8 (the running grab 0x68 / 0x69 by the side, 11904 or the move's style) start their
//   animations and go to step 4.
void state_50_grapple_attempt(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        input_history_clear(ctx->slot);
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 1:
        w->grapple_flags = 0;
        if (w->meter_flags & meter_flags::FinisherMode)
            w->grapple_flags |= grapple_flags::FinisherMode;
        w->aux_timer = 0;
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 2: {
        w->aux_timer = (u16)(w->aux_timer + 1);
        if (w->pose_flags & pose_flags::FromTaunt) {
            if (w->location & location::OnApron)
                w->pose_flags |= pose_flags::ApronLine;
            wrestler_slide(w, 4.0f);
            keep_in_bounds_self(w, 4.0f, 0, 0xFFFFE);
            if (w->anim_frames_left <= 0) {
                w->pose_flags &= (u16)~pose_flags::FromTaunt;
                if (w->pose_flags & pose_flags::ApronLine) {
                    apron_line_pos(w, &w->pos);
                    wrestler_set_anim(w, 11794, 2);
                    return;
                }
            }
        }
        if (!(w->pose_flags & pose_flags::FromTaunt)) {
            walk_step(ctx, ctx->buttons, 2);
            if (!(w->location & location::OnApron))
                wrestler_turn_toward(w, w->facing_to_opponent, 341, pose_flags::FaceOpponent);
        }
        input_press_kind(ctx->slot, &w->press_kind);
        if (!grapple_attempt_double(ctx) && (w->press_kind & press_kind::Pressed)) {
            if (w->press_kind & press_kind::B) {
                wrestler_set_state_now(w, state::Strike);
                w->state_step = 1;
            } else {
                if (w->press_kind & press_kind::Held)
                    w->grapple_flags |= grapple_flags::Strong;
                wrestler_set_step(w, 3);
            }
        }
        return;
    }
    case 3:
        weapon_release(w, 0);
        grapple_attempt_start_anim(ctx);
        w->state_step = w->state_step + 1;
        return;
    case 4: {
        if (!(w->grapple_flags & (grapple_flags::Grab | grapple_flags::FromApron | grapple_flags::Running)) && !(w->anim_player.hit_end < w->anim_frame))
            wrestler_turn_toward(w, w->facing_to_opponent, 34, 0);
        s32 target = grapple_attempt_target(w);
        // A 0 from grapple_attempt_resolve falls through (bne at 0x80125BB0 is the only exit), also when it has
        // just put w into 0x6D, 0x5C or 0x40: the slide, bounds and move_event below still run on it this tick.
        if (target != -1 && grapple_attempt_resolve(w, &g_wrestlers[target]))
            return;
        if (!(w->location & location::OnApron)) {
            wrestler_slide(w, 2.0f);
            // no bounds while reaching over the barrier / wall (11901)
            if (w->anim_id != 11901)
                keep_in_bounds_self(w, 1.0f, 0, 2);
        }
        if ((w->grapple_flags & grapple_flags::Running) && w->anim_player.hit_end < w->anim_frame)
            w->state_step = w->state_step + 1;
        move_event(ctx, 0);
        return;
    }
    case 5:
        wrestler_slide(w, 2.0f);
        keep_in_bounds_self(w, 1.0f, 0, 2);
        move_event(ctx, 0);
        return;
    case 7:
        w->grapple_flags = (grapple_flags::FromCrouch | grapple_flags::Lockup);
        if (w->meter_flags & meter_flags::FinisherMode)
            w->grapple_flags |= (grapple_flags::FinisherMode | grapple_flags::Strong);
        // 11894: the grapple attempt from a crouch (entered from the get-up)
        wrestler_set_anim(w, 11894, 3);
        w->state_step = 4;
        return;
    case 8: {
        s32 rel = relative_position(w, ctx->rec_a);
        wrestler_start_move(w, ctx->slot, 0x68 | ((rel & 8) ? 1 : 0));
        s32 anim = 11904;
        if ((w->location & ctx->rec_a->location & (location::InRing | location::OnFloor | location::RaisedPlaces)) && !(ctx->rec_a->frame_flags & (frame_flags::CornerSlumped | frame_flags::HeldUpsideDown | frame_flags::DrapedOnRopes)))
            anim = move_anim_id(w, 0);
        wrestler_set_anim(w, anim, 3);
        w->grapple_flags = (grapple_flags::Running | grapple_flags::Lockup);
        w->state_step = 4;
        return;
    }
    default:
        return;
    }
}

// N64 0x80127390: the lock-up's attacker (state 0x51).
// - Step 0 starts the pose (grapple_anim_attacker).
// - Step 1 slides into place, then step 2 (8 for a clash, 4 straight to the move for the
//   running / whipped kinds).
// - Step 2 keeps the pair record (distance 73.5 / 53.5, the pair angle), walks (grapple_walk) and
//   runs the clock (grapple_timer: 1 a press, step 3; 2 the time-out, step 7 with state_flags 0x01).
// - Steps 3-4 read the move (lockup_input): 2 back to step 2; 3 the reversal (state_flags 0x04,
//   the opponent's style animation); 4 the walk round (step 10); 1 both states are
//   already set; 0 a move: a corner-slumped opponent hoisted onto the turnbuckle, seated, and climbed
//   up after (12099; 12101 from the rear hold, grapple_flags 0x80, looks like a heavier lift) first (step 5
//   waits), then step 6 starts the
//   move's animation and state 0x55.
// - Step 7 keeps the pair in bounds until the break animation ends, then 12531 (standing, hit; step 9:
//   move_event 0x200) or the end pose.
// - Step 8 the clash: damage from the generic move 0, 11910 (held in the squatting rear grapple;
//   the defender takes the rear hold, 11909).
// - Steps 10-11 the walk round (11929 from the front; 11933 from behind: backing off warily and
//   re-grappling), then 11905 (the front hold) or 11909 (the squatting rear hold), back to step 2
//   with the sides swapped and a fresh time limit.
void state_51_grapple_attacker(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->pose_flags |= pose_flags::InMove;
    switch (w->state_step) {
    case 0:
        w->reversal_flags &= ~(reversal_flags::ReversalPlayed | reversal_flags::MoveReversal | reversal_flags::LockupReversal | reversal_flags::ReversalTried);
        grapple_anim_attacker(w, ctx->rec_a);
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 1: {
        if (!lockup_slide_in(ctx))
            return;
        u32 flags = w->grapple_flags;
        if (flags & grapple_flags::Clash)
            w->state_step = 8;
        else if ((flags & (grapple_flags::Running | grapple_flags::DefenderOnApron)) == (grapple_flags::Running | grapple_flags::DefenderOnApron) || (flags & (grapple_flags::Running | grapple_flags::CornerSlumped)) == (grapple_flags::Running | grapple_flags::CornerSlumped))
            w->state_step = 4;
        else
            w->state_step = w->state_step + 1;
        return;
    }
    case 2: {
        u32 pair = pair_rec(w->slot);
        if (!(w->scratch_flags & 1)) {
            w->scratch_flags |= 1;
            mem_w32(pair, 0);
            mem_w32(pair + 4, 0);
            mem_wf32(pair + 8, (w->grapple_flags & grapple_flags::Rear) ? 53.5f : 73.5f);
            mem_w32(pair + 16, (u32)angle_add(w->facing, 2048));
            w->aux_timer = 0;
        }
        grapple_walk(ctx, pair);
        s32 timer_result = grapple_timer(ctx);
        if (timer_result == 1) {
            w->state_step = w->state_step + 1;
        } else if (timer_result == 2) {
            w->state_step = 7;
            w->state_flags |= 1;
        }
        return;
    }
    case 3:
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 4: {
        w->state_flags |= 2;
        s32 input_result = lockup_input(ctx);
        if (input_result) {
            if (input_result == 2) {
                w->state_flags &= 0xFFFD;
                w->state_step = w->state_step - 2;
            }
            if (input_result == 3) {
                w->state_flags |= 4;
                wrestler_set_anim(w, move_anim_id(ctx->rec_a, 1), 1);
            }
            if (input_result == 4) {
                w->state_step = 10;
                w->state_flags |= 8;
            }
            return;
        }
        if ((w->grapple_flags & grapple_flags::CornerSlumped) && (mem_u32(w->move + 0x20) & 0x100000)) {
            wrestler_set_anim(w, (w->grapple_flags & grapple_flags::Rear) ? 12101 : 12099, 1);
            w->state_step = w->state_step + 1;
        } else {
            w->state_step = 6;
        }
        return;
    }
    case 5:
        if (w->anim_frames_left != 1)
            return;
        w->state_step = w->state_step + 1;
        return;
    case 6:
        wrestler_set_anim(w, move_anim_id(w, 0), (w->grapple_flags & (grapple_flags::Rear | grapple_flags::CornerSlumped)) ? 1 : 3);
        wrestler_set_state(w, state::MoveAttacker);
        return;
    case 7:
        if (!(w->grapple_flags & (grapple_flags::CornerSlumped | grapple_flags::DefenderOnApron | grapple_flags::AttackerOnApron)))
            pair_follow(w, ctx->rec_a, nullptr, 1.0f, 0, 2);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_unpair(w);
        if (w->grapple_flags & grapple_flags::DefenderOnApron) {
            wrestler_set_anim(w, 12531, 3);
            w->state_step = 9;
        } else {
            wrestler_settle_pose(w);
        }
        return;
    case 8:
        if (w->anim_frames_left <= 0) {
            wrestler_set_generic_move(w, 0);
            hit_move_copy(w, w);
            apply_damage(ctx->rec_a, w);
            anim_end_apply(w);
            wrestler_set_anim(w, 11910, 1);
        }
        return;
    case 9:
        move_event(ctx, 0x200);
        return;
    case 10: {
        wrestler_set_anim(w, 0x2E99 | ((w->grapple_flags & grapple_flags::Rear) ? 4 : 0), 2);
        u16 counter = w->scratch_flags;
        w->state_flags &= 0xFFF5;
        counter &= 0xFFFE;
        if (counter & 4)
            counter = (counter & 0xFFF6) | 8;
        else
            counter = (counter & 0xFFFA) | 4;
        w->scratch_flags = counter;
        w->state_step = w->state_step + 1;
        return;
    }
    case 11:
        pair_follow(w, ctx->rec_a, nullptr, 1.0f, 0, 2);
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        if (w->grapple_flags & grapple_flags::Rear) {
            w->grapple_flags &= ~grapple_flags::Rear;
            wrestler_set_anim(w, 11905, 1);
        } else {
            w->grapple_flags |= grapple_flags::Rear;
            wrestler_set_anim(w, 11909, 1);
        }
        w->count_timer = (u16)lockup_time_limit(w, ctx->rec_a);
        w->state_step = 2;
        return;
    default:
        return;
    }
}

// N64 0x801278C4: the lock-up's defender (state 0x52), following the attacker's steps.
// - Step 0 the pose (grapple_defender_anim).
// - Step 1 the reversal roll (grapple_defender_input), the slide in, then step 2 (8 for a clash).
// - Step 2 the roll, the pair bounds in a lock-up, the attacker's state_flags: 0x01 its break
//   animation + 1 (step 7), 0x08 the walk round (step 9), 0x02 step 4.
// - Step 4 when the attacker has its move (its state_flags 0x02): a reversal (0x04) swaps the pair
//   into 0x55 / 0x56 with the defender leading, else the pull-in 12100 / 12102 (step 5 waits) or
//   step 6: the move's animation (the attacker's style + 1) and state 0x56.
// - Step 7 keeps the pair in bounds through the break, and move_event.
// - Step 8 the clash's end: the defender takes the squatting rear grapple (11909) as the new
//   attacker, sides swapped, time limit 210 / 150.
// - Steps 9-10 the walk round.
void state_52_grapple_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *a = ctx->rec_a;
    w->pose_flags |= pose_flags::InMove;
    switch (w->state_step) {
    case 0:
        w->reversal_flags &= ~(reversal_flags::ReversalPlayed | reversal_flags::MoveReversal | reversal_flags::LockupReversal | reversal_flags::ReversalTried);
        grapple_defender_anim(w, a);
        w->count_timer = 0;
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 1:
        grapple_defender_input(w, a, ctx->pressed);
        w->count_timer = (u16)(w->count_timer + 1);
        if (!lockup_slide_in_defender(w, a))
            return;
        if (a->grapple_flags & grapple_flags::Clash)
            w->state_step = 8;
        else
            w->state_step = w->state_step + 1;
        return;
    case 2: {
        if (a->grapple_flags & grapple_flags::Lockup)
            w->wall_dirs = keep_in_bounds_pair(w, a, nullptr, 4.0f, 0xFFFFE);
        grapple_defender_input(w, a, ctx->pressed);
        w->count_timer = (u16)(w->count_timer + 1);
        if (a->state_flags & 1) {
            wrestler_set_anim(w, a->anim_id + 1, 1);
            w->state_step = 7;
        }
        u16 attacker_flags = a->state_flags;
        if (attacker_flags & 8)
            w->state_step = 9;
        else if (attacker_flags & 2)
            wrestler_set_step(w, 4);
        return;
    }
    case 3:
        w->state_step = w->state_step + 1;
        [[fallthrough]];
    case 4:
        if (a->state == state::LockupAttacker && !(a->state_flags & 2)) {
            w->state_step = w->state_step - 2;
            return;
        }
        if (a->state_flags & 4) {
            wrestler_set_anim(w, move_anim_id(w, 0), 1);
            wrestler_set_state(w, state::MoveAttacker);
            wrestler_set_state(a, state::MoveDefender);
            wrestler_unpair(a);
            w->update_flags |= update_flags::PairLeader;
            w->pair_slot = ctx->slot_a;
            a->pair_other = ctx->slot;
            w->grapple_flags = a->grapple_flags;
            return;
        }
        if ((a->grapple_flags & grapple_flags::CornerSlumped) && (mem_u32(a->move + 0x20) & 0x100000)) {
            wrestler_set_anim(w, 0x2F44 | ((a->grapple_flags & grapple_flags::Rear) ? 2 : 0), 1);
            w->state_step = w->state_step + 1;
        } else {
            w->state_step = 6;
        }
        return;
    case 5:
        if (w->anim_frames_left == 1)
            w->state_step = w->state_step + 1;
        return;
    case 6:
        wrestler_set_anim(w, move_anim_id(a, 1), (a->grapple_flags & (grapple_flags::Rear | grapple_flags::CornerSlumped)) ? 1 : 3);
        wrestler_set_state(w, state::MoveDefender);
        return;
    case 7:
        if (!(a->grapple_flags & (grapple_flags::CornerSlumped | grapple_flags::DefenderOnApron | grapple_flags::AttackerOnApron)))
            pair_follow(w, a, nullptr, 1.0f, 0, 2);
        move_event(ctx, 0);
        return;
    case 8:
        if (w->anim_frames_left <= 0) {
            anim_end_apply(w);
            wrestler_set_anim(w, 11909, 1);
            w->reversal_flags &= ~(reversal_flags::ReversalPlayed | reversal_flags::MoveReversal | reversal_flags::LockupReversal | reversal_flags::ReversalTried);
            a->reversal_flags &= ~(reversal_flags::ReversalPlayed | reversal_flags::MoveReversal | reversal_flags::LockupReversal | reversal_flags::ReversalTried);
            wrestler_pair_set_state_move(w, state::LockupAttacker, a, state::LockupDefender);
            w->state_step = 2;
            a->state_step = 2;
            a->count_timer = 0;
            a->grapple_flags &= (grapple_flags::Strong | grapple_flags::Lockup);
            w->grapple_flags = a->grapple_flags | grapple_flags::Rear;
            w->count_timer = (w->grapple_flags & grapple_flags::Strong) ? 210 : 150;
        }
        return;
    case 9:
        wrestler_set_anim(w, a->anim_id + 1, 3);
        w->state_step = w->state_step + 1;
        return;
    case 10:
        pair_follow(w, a, nullptr, 1.0f, 0, 2);
        if (w->anim_frames_left <= 0) {
            anim_end_apply(w);
            w->count_timer = 0;
            w->reversal_flags &= ~(reversal_flags::ReversalPlayed | reversal_flags::MoveReversal | reversal_flags::LockupReversal | reversal_flags::ReversalTried);
            wrestler_set_anim(w, a->anim_id + 1, 1);
            w->state_step = 2;
        }
        return;
    default:
        return;
    }
}

// N64 0x8012CA7C: keeps a wrestler in bounds the way its state's row of the table 0x8014D70C
// (state, partner's state, third's state, scale, joints, own scale; -1 ends it) says: with the
// partner (or third) in the row's state pair_follow at the row's scale, else keep_in_bounds_self at
// its own scale. Returns what they return, 0 for no row.
u16 state_bounds(Wrestler *w, Wrestler *other, Wrestler *other2, u16 mask) {
    for (u32 row = 0x8014D70C;; row += 20) {
        s16 row_state = mem_s16(row);
        if (row_state == -1)
            return 0;
        if (row_state != w->state)
            continue;
        if (other2 && mem_s16(row + 4) != other2->state)
            other2 = nullptr;
        if (mem_s16(row + 2) != other->state)
            other = nullptr;
        if (!other && !other2)
            return keep_in_bounds_self(w, mem_f32(row + 16), mask, mem_u32(row + 12));
        return pair_follow(w, other, other2, mem_f32(row + 8), mask, mem_u32(row + 12));
    }
}

// N64 0x800ED5AC: the follow-up of a move with record flags 0x1800: on the floor or a raised place the
// attacker starts 287 and the defender its variant (move_anim_offset); elsewhere the
// defender gets the variant and the pair goes to 0x59 / 0x5A. Returns 1 for the latter.
s32 move_follow_up(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (!(mem_u32(w->move + 0x20) & 0x1800))
        return 0;
    Wrestler *o = ctx->rec_a;
    if (w->location & (location::OnFloor | location::RaisedPlaces)) {
        wrestler_start_move(w, ctx->slot, 287);
        wrestler_start_move(o, w->slot, move_anim_offset(w, o, 0));
        s32 mode = (w->grapple_flags & (grapple_flags::Rear | grapple_flags::CornerSlumped)) ? 1 : 3;
        wrestler_set_anim(w, move_anim_id(w, 0), mode);
        wrestler_set_anim(o, move_anim_id(w, 1), mode);
        return 0;
    }
    wrestler_start_move(o, w->slot, move_anim_offset(w, o, 0));
    wrestler_pair_set_state_move(w, state::MoveFollowUpWalkAttacker, o, state::MoveFollowUpDefender);
    return 1;
}

// N64 0x800EE1E4: a move landing on a breakable table at the player's frame 0x15 breaks it.
// - A table is breakable at location 0x40 / 0x100 / 0x200 with its g_tables_intact bit.
// - Breaking: sound, the break animation, the zones swapped.
// - Then anyone standing on a table (0x340) falls.
void move_table_break(Wrestler *w) {
    if (w->anim_player.land_frame == 0 || w->anim_frame != w->anim_player.land_frame)
        return;
    s32 broken = 0;
    if ((w->location & location::Place40) && (mem_u8(A_TABLES_INTACT) & 4)) {
        host_sfx(51);
        host_hud("announce_table_break", 0, 0);
        mem_w8(A_TABLES_INTACT, mem_u8(A_TABLES_INTACT) & ~4);
        arena_zones_swap(2);
        broken = 1;
        mem_w32(A_RESULT_FLAGS, mem_u32(A_RESULT_FLAGS) | result_flags::TableBroken);
    }
    if ((w->location & location::Place100) && (mem_u8(A_TABLES_INTACT) & 8)) {
        host_sfx(51);
        host_hud("props_start", 0, 0);
        mem_w8(A_TABLES_INTACT, mem_u8(A_TABLES_INTACT) & ~8);
        broken++;
        arena_zones_swap(3);
    }
    if ((w->location & location::Place200) && (mem_u8(A_TABLES_INTACT) & 0x10)) {
        host_sfx(51);
        host_hud("props_start", 0, 0);
        mem_w8(A_TABLES_INTACT, mem_u8(A_TABLES_INTACT) & ~0x10);
        broken++;
        arena_zones_swap(4);
    }
    if (broken) {
        for (s32 i = 0; i < 4; i++) {
            Wrestler *other = &g_wrestlers[i];
            if (other->location & (location::Place40 | location::Place100 | location::Place200)) {
                other->location = location::OnFloor;
                other->pose_flags |= pose_flags::FallingThroughTable; // pose_flags (+0x8A) 0x8000: falling through the table
                other->fall_vy = -8.0f;
                other->fall_accel = -4.0f;
            }
        }
    }
}

// N64 0x8014291C: a move with a flying effect sprite (the player's byte 12: 1 object type 32, else 31)
// spawns it at the player's frame byte 13, 20 ahead of joint 2 at the two wrestlers' mean height, flying at
// the other. The original returns 1 when it spawned one, else 0; no caller reads it.
void object_spawn_for_move(Wrestler *w, Wrestler *other, s32 mode) {
    if (mode != 0)
        return;
    if (w->anim_player.object_kind == 0)
        return;
    if (w->anim_frame != w->anim_player.object_frame)
        return;
    s32 slot = object_free_slot();
    if (slot == -1)
        return;
    u32 obj = A_OBJECTS + 180u * (u32)slot;
    w->held_obj = slot;
    s32 type = w->anim_player.object_kind == 1 ? 32 : 31;
    mem_w32(obj, (u32)type);
    mem_w16(obj + 0x20, w->anim_player.object_kind == 1 ? 1 : 2);
    mem_w32(obj + 8, 0xFFFFFFFF);
    mem_w32(obj + 4, (u32)type);
    const Vec3 *joint2 = (const Vec3 *)((const u8 *)w + 324);
    const Vec3 *joint3 = (const Vec3 *)((const u8 *)w + 336), *other_joint3 = (const Vec3 *)((const u8 *)other + 336);
    Vec3 off = {0.0f, 0.0f, 20.0f}, at;
    point_at_offset(joint2, &off, w->facing, &at);
    mem_wf32(obj + 68, at.x);
    mem_wf32(obj + 72, (f32)((f64)(joint3->y + other_joint3->y) * 0.5));
    mem_wf32(obj + 76, at.z);
    f32 segment[9];
    segment_distance(joint3, other_joint3, segment);
    mem_w32(obj + 92, (u32)(s32)segment[7]);
    mem_wf32(obj + 152, (f32)((f64)segment[4] * 0.12121212121212122));
    mem_wf32(obj + 156, (f32)-((f64)segment[4] * 0.01));
    mem_wf32(obj + 160, (f32)((f64)(other_joint3->y - joint3->y) * 0.03333333333333333));
    mem_w32(obj + 164, 0);
    mem_w8(A_OBJ_MODELS + 140u * (u32)slot, 0);
}

// N64 0x80142AE4: the texture stamp of a move: 7 frames after the player's frame byte 13 of a move with
// byte 12 set (the bytes object_spawn_for_move reads), stamps the mark of the
// object it spawned (its slot, (s16)held_obj, lh +0x3E) on the opponent's model: texture_stamp_by_class
// (0x8001A7B0), rendering, so through the host.
void move_texture_stamp(Wrestler *w, Wrestler *other) {
    if (w->anim_player.object_kind != 0 && w->anim_frame == w->anim_player.object_frame + 7)
        host_texture_stamp(other->slot, (s16)w->held_obj);
}

// N64 0x800ECEEC: what a grapple move chains into when it ends.
// - End pose 6 and no follow-up: both go straight back into the rear lock-up (0x51 / 0x52 at
//   step 2, grapple_flags 0x880 plus the strong bit; 11909 the attacker squatting behind, 11910 the
//   defender held in a squat; 1).
// - Record flags 0x1E00: chain into a pin or hold.
// - A follow-up move runs as a second move, the counter 0x64 or the rear states.
// - 0 for a move without a follow-up.
s32 move_chain_check(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    w->reversal_flags &= ~(reversal_flags::ReversalPlayed | reversal_flags::MoveReversal | reversal_flags::LockupReversal);
    o->reversal_flags &= ~(reversal_flags::ReversalPlayed | reversal_flags::MoveReversal | reversal_flags::LockupReversal);
    s16 follow = mem_s16(w->move + 4);
    if (w->anim_player.pose_class == 6 && follow == 0) {
        anim_end_apply(w);
        anim_end_apply(o);
        wrestler_set_state(w, state::LockupAttacker);
        w->state_step = 2;
        w->grapple_flags = (o->grapple_flags & grapple_flags::Strong) | (grapple_flags::Rear | grapple_flags::Lockup);
        w->count_timer = (w->grapple_flags & grapple_flags::Strong) ? 210 : 150;
        wrestler_set_anim(w, 11909, 1);
        wrestler_set_state(o, state::LockupDefender);
        o->state_step = 2;
        o->count_timer = 0;
        o->grapple_flags = 0;
        wrestler_set_anim(o, 11910, 1);
        return 1;
    }
    if (mem_u32(w->move + 0x20) & 0x1E00) {
        // The move ends in a pin (0x4A / 0x4B, record flag 0x200) or a hold (0x48 / 0x49).
        anim_end_height(w);
        anim_end_height(o);
        o->fall_move = (s16)mem_u16(A_MOVE_ANIMS + 1096u * (u32)(s8)w->move_slot + 2u * (u32)(u16)w->move_num);
        if (mem_u32(w->move + 0x20) & 0x200)
            wrestler_pair_set_state_now(w, state::PinFromMoveAttacker, o, state::PinFromMoveDefender);
        else
            wrestler_pair_set_state_now(w, state::GroundHoldAttacker, o, state::GroundHoldDefender);
        stats_count(w, o, hit_stat::Landed);
        return 1;
    }
    if (follow == 0)
        return 0;
    // The follow-up, move +4. 186 / 188 / 190: the attacker lets go and strikes (0x23 step 1);
    // 192 / 194 / 196 / 198: the same with the running strike (0x07 step 1). Step 1 of both plays the follow-up.
    s32 move_id = follow;
    if (move_id == 186 || move_id == 188 || move_id == 190 || move_id == 192 || move_id == 194 || move_id == 196 || move_id == 198) {
        w->pair_slot = -1;
        w->update_flags &= ~update_flags::PairLeader;
        anim_end_apply(w);
        wrestler_set_state_now(w, move_id <= 190 ? state::StrongStrike : state::RunningShoulderBlock);
        w->state_step = 1;
        return 1;
    }
    anim_end_apply(w);
    anim_end_apply(o);
    if ((u32)(move_id - 180) < 24) {
        // A counter: the bit 0x64 / 0x65 reads (183 / 184 0x01, 187..203 0x02..0x200).
        u32 bits = 0;
        if (move_id == 183 || move_id == 184)
            bits = counter_bits::Kick;
        else if (move_id >= 187 && move_id <= 203 && (move_id & 1))
            bits = 1u << ((move_id - 185) / 2);
        w->counter_bits = bits;
        wrestler_pair_set_state_move(w, state::StrikeCounterAttacker, o, state::StrikeCounterDefender);
        return 1;
    }
    if ((u32)(move_id - 108) < 16) {
        wrestler_start_move(w, w->slot, move_id);
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        wrestler_set_anim(o, move_anim_id(w, 1), 1);
        w->grapple_flags |= grapple_flags::CornerSlumped;
        if (reversal_check(o, w), o->reversal_flags & reversal_flags::MoveReversal)
            wrestler_start_move(o, w->slot, move_anim_offset(w, o, 0));
        wrestler_pair_set_state_move(w, state::MoveAttacker, o, state::MoveDefender);
        return 1;
    }
    // 73-76 and 77-80 are sets to pick from at random.
    if ((u32)(move_id - 73) < 4)
        move_id = rand_pool_next() % 4 + 73;
    else if ((u32)(move_id - 77) < 4)
        move_id = rand_pool_next() % 4 + 77;
    wrestler_start_move(w, w->slot, move_id);
    bool reversible = (mem_u32(o->attrs + offsetof(WrestlerAttrs, traits)) & trait::WeightSuperHeavy) != 0;
    if ((u32)(move_id - 73) >= 8) {
        if (reversible) {
            if (!(mem_u32(w->move + 0x20) & 0x2000))
                wrestler_start_move(w, w->slot, 159);
            if (reversal_check(o, w), o->reversal_flags & reversal_flags::MoveReversal) {
                if (w->move_num == 159)
                    wrestler_start_move(o, o->slot, 160);
                else
                    wrestler_start_move(o, w->slot, move_anim_offset(w, o, 0));
            }
            wrestler_set_anim(w, move_anim_id(w, 0), 1);
            wrestler_set_anim(o, move_anim_id(w, 1), 1);
            wrestler_pair_set_state_move(w, state::ChainMoveAttacker, o, state::ChainMoveDefender);
            return 1;
        }
    } else if (reversible) {
        if (!(mem_u32(w->move + 0x20) & 0x2000))
            wrestler_start_move(w, w->slot, 161);
        if (reversal_check(o, w), o->reversal_flags & reversal_flags::MoveReversal) {
            s32 reversal_move = w->move_num == 161 ? 162 : ((w->move_num >= 77) | 0x54);
            wrestler_start_move(o, o->slot, reversal_move);
            wrestler_set_anim(w, move_anim_id(o, 1), 1);
            wrestler_set_anim(o, move_anim_id(o, 0), 1);
            wrestler_pair_set_state_move(o, state::CarryMoveAttacker, w, state::CarryMoveDefender);
            return 1;
        }
    }
    wrestler_set_anim(w, move_anim_id(w, 0), 1);
    wrestler_set_anim(o, move_anim_id(w, 1), 1);
    wrestler_pair_set_state_move(w, state::CarryMoveAttacker, o, state::CarryMoveDefender);
    return 1;
}

// The place bits a move's record sets by the player's end place (byte 6: 1 ring, 2 floor, 3
// apron) while the pair moves across the ropes (grapple_flags 0x600), with pair_follow at scale 6 past
// the player's frame 0x15, else in the ring at scale 4 keeping action_flags. Bounds are free along the
// ropes' side: mask 0x300, or 0xC00 for dir 1 and 3 of the ATTACKER (dir_of): 0x55 passes self, 0x56
// passes rec_a (0x800E9230 reads rec_a's dir).
void move_across_ropes_follow(WrestlerCtx *ctx, const Wrestler *dir_of) {
    Wrestler *w = ctx->self;
    u8 place = w->anim_player.location;
    if (place == 1) {
        w->location = (w->location & (u16)~location::AnyPlace) | location::InRing;
        place = w->anim_player.location;
    }
    if (place == 3)
        w->location = (w->location & (u16)~location::AnyPlace) | location::OnApron;
    if (w->anim_player.location == 2)
        w->location = (w->location & (u16)~location::AnyPlace) | location::OnFloor;
    u16 mask = (dir_of->dir & 1) ? 0xC00 : 0x300;
    if (!(w->anim_frame < w->anim_player.land_frame)) {
        pair_follow(w, ctx->rec_a, nullptr, 6.0f, mask, 0xFFFFE);
    } else {
        u16 saved_action_flags = w->action_flags;
        w->location = (w->location & (u16)~location::AnyPlace) | location::InRing;
        pair_follow(w, ctx->rec_a, nullptr, 4.0f, mask, 0xFFFFE);
        w->action_flags = saved_action_flags;
    }
}

// N64 0x800E8F1C: a grapple move's attacker (state 0x55).
// - The follow-up (move_follow_up) first.
// - Else the bounds (across the ropes by the move's places, else state_bounds).
// - The defender's reversal (its reversal_flags 0x02 at the player's frame 0x10) switches to the
//   opponent's style animation (reversal_flags 0x01).
// - move_table_break, misc_flags 0x400 on the opponent at the last frame of a move with record
//   flag 0x80000 (no aftermath), the thrown object, the texture stamp, then move_event 0x2480
//   (the damage to the opponent, chains, the statistics, the end pose).
void state_55_move_attacker(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    if (move_follow_up(ctx))
        return;
    if (!(w->grapple_flags & grapple_flags::CornerSlumped)) {
        if (w->grapple_flags & (grapple_flags::DefenderOnApron | grapple_flags::AttackerOnApron))
            move_across_ropes_follow(ctx, w);
        else
            state_bounds(w, o, nullptr, 0);
    }
    if (!(o->reversal_flags & reversal_flags::ReversalPlayed) && w->anim_frame == w->anim_player.reversal_frame && (o->reversal_flags & reversal_flags::MoveReversal)) {
        w->reversal_flags |= reversal_flags::ReversalPlayed;
        wrestler_set_anim(w, move_anim_id(o, 1), 1);
        return;
    }
    move_table_break(w);
    if (w->anim_frames_left == 1 && (mem_u32(w->move + 0x20) & 0x80000))
        o->misc_flags |= misc_flags::NoAftermath;
    object_spawn_for_move(w, o, 0);
    move_texture_stamp(w, o);
    move_event(ctx, 0x2480);
}

// N64 0x800E9174: a grapple move's defender (state 0x56).
// - The bounds as the attacker's.
// - When the attacker took the reversal (its reversal_flags 0x01) the defender becomes the attacker:
//   its own style animation, the attacker's grapple_flags, a statistic, and the pair 0x55 / 0x56 the
//   other way round.
// - Else move_table_break and, when the animation ends, the time down (escape_time op 2), the
//   end pose, and the aftermath (bleeding / TKO) unless misc_flags 0x400.
void state_56_move_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *a = ctx->rec_a;
    if (!(a->grapple_flags & grapple_flags::CornerSlumped)) {
        if (a->grapple_flags & (grapple_flags::DefenderOnApron | grapple_flags::AttackerOnApron))
            move_across_ropes_follow(ctx, a);
        else
            state_bounds(w, a, nullptr, 0);
    }
    if (a->reversal_flags & reversal_flags::ReversalPlayed) {
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        w->grapple_flags = a->grapple_flags;
        stats_count(w, a, hit_stat::Reversal);
        wrestler_pair_set_state_move(w, state::MoveAttacker, a, state::MoveDefender);
        return;
    }
    move_table_break(w);
    if (w->anim_frames_left <= 0) {
        w->escape = (s16)escape_time(w, nullptr, 2);
        w->fall_chance = 0;
        anim_end_apply(w);
        wrestler_settle_pose(w);
        if (!(w->misc_flags & misc_flags::NoAftermath))
            move_aftermath_check(a, a, w, 2);
        w->misc_flags &= (u16)~misc_flags::NoAftermath;
    }
}


// ---- the Irish whip ----

// N64 0x8011B168: the whip direction 0-7 (0x8014D238: even the four sides, odd the corners).
// - At an opponent slumped in a corner (grapple_flags 0x100): the corner opposite its dir.
// - Otherwise the d-pad in the input entry's +0x0A word (dpad_dir8 - 1), or with none the side
//   nearest the whipper's back.
// - A choice within 768 of the whipper's facing becomes the side nearest its back (or, for a
//   corner, the corner nearest behind).
s32 whip_direction(WrestlerCtx *ctx) {
    const Wrestler *w = ctx->self;
    s32 whip_dir;
    s32 best_side = 0, best_corner = 0;
    bool searched = false;
    if (w->grapple_flags & grapple_flags::CornerSlumped) {
        whip_dir = 2 * ((ctx->rec_a->dir + 2) & 3) + 1;
    } else {
        searched = true;
        s32 best_diff = 2048;
        for (s32 i = 0; i < 8; i += 2) {
            s32 diff = abs_i(angle_diff(angle_add(w->facing, 2048), mem_s32(A_DIR8_ANGLES + 4u * (u32)i)));
            if (diff < best_diff) {
                best_diff = diff;
                best_side = i;
            }
        }
        best_diff = 2048;
        for (s32 i = 1; i < 8; i += 2) {
            u32 corner_addr = A_RING_CORNERS + 12u * (u32)(i / 2);
            Vec3 corner = {mem_f32(corner_addr), mem_f32(corner_addr + 4), mem_f32(corner_addr + 8)};
            s32 back = angle_add(w->facing, 2048);
            s32 diff = abs_i(angle_diff(back, angle_to(&w->point_120, &corner)));
            if (diff < best_diff) {
                best_diff = diff;
                best_corner = i;
            }
        }
        s32 pad = dpad_dir8(ctx->held2);
        whip_dir = pad ? pad - 1 : best_side;
    }
    if (abs_i(angle_diff(mem_s32(A_DIR8_ANGLES + 4u * (u32)whip_dir), w->facing)) < 768) {
        // At a slumped opponent (grapple_flags 0x100) the searches are skipped (0x8011B1B8 jumps to
        // 0x8011B2B8), so s4 / s6 still hold the caller's values; whip_dir is always odd there, so
        // 0x8011B2F0 returns the caller's s6, which neither caller (state_0B_whip_attacker,
        // lockup_input via lockup_place_move) saves or sets: it comes from further up the state
        // dispatch. The test compares 0x8014D238[whip_dir] = 0x8014D208[dir], the slumped opponent's own
        // facing out of its corner (as state_34 places it), with the whipper's facing, so it needs a
        // whipper facing away from the opponent it holds; the corner grapple (att->dir = def->dir,
        // grapple_flags 0x100) has it facing into the corner, about 2048 off, so play should not reach
        // this. Not settled: whether any corner grapple leaves the whipper turned that far.
        if (!searched)
            NM_UNDECOMPILED("whip_direction: a corner whip in front (the original returns the caller's s6)");
        whip_dir = (whip_dir & 1) ? best_corner : best_side;
    }
    return whip_dir;
}

// N64 0x8011B320: from the whip, the head slam at something behind the whipper instead (1 when it
// found one; then the whipper's animation is set).
// - In the ring, strong (grapple_flags 0x04), toward a corner (odd whip_dir) that is behind the whipper (its
//   facing within 768 of the corner's way into the ring) and nearer than 100: the opponent gets
//   state_flags 0x04, the whipper's dir the corner, 11999 (turning,
//   slamming the head into what is behind, ending facing it).
// - Otherwise a move of 100 along whip_dir against the walls (move_hits_segment) at a wall whose normal
//   is within 135 degrees of the facing:
//   - in a cage match with grapple_flags 0x10000000 the cage slam (the opponent's grab_zone_info,
//     state_flags 0x10, 12823 slamming the head into the wall behind);
//   - a wall with +0x28 0x100 (the ringside barrier, the tables, the ring's sides from the floor, many
//     backstage walls; not the ropes): state_flags 0x08 and 11999.
s32 whip_target(WrestlerCtx *ctx, s32 whip_dir) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    if ((w->location & location::InRing) && (w->grapple_flags & grapple_flags::Strong) && (whip_dir & 1)) {
        s32 corner_index = whip_dir / 2;
        if (abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)corner_index), w->facing)) < 768) {
            u32 corner_addr = A_RING_CORNERS + 12u * (u32)corner_index;
            Vec3 corner = {mem_f32(corner_addr), mem_f32(corner_addr + 4), mem_f32(corner_addr + 8)};
            if ((f64)dist_to(&w->pos, &corner) < 100.0) {
                o->state_flags |= 4;
                w->dir = (s16)corner_index;
                wrestler_set_anim(w, 11999, 2);
                return 1;
            }
        }
    }
    Vec3 move;
    vec_from_angle(mem_s32(A_DIR8_ANGLES + 4u * (u32)whip_dir), 100.0f, &move);
    if (!(u16)move_hits_segment(w, &move))
        return 0;
    Vec3 facing_vec;
    vec_from_angle(w->facing, 1.0f, &facing_vec);
    Vec3 wall_normal = {mem_f32(w->zone_info + 24), mem_f32(w->zone_info + 28), mem_f32(w->zone_info + 32)};
    if (!(-0.707106781 < (f64)vec_cos_angle(&facing_vec, &wall_normal)))
        return 0;
    if ((g_match_type & match_type::Cage) && (w->grapple_flags & grapple_flags::CageWhip)) {
        o->grab_zone_info = w->zone_info;
        o->state_flags |= 0x10;
        wrestler_set_anim(w, 12823, 2);
        return 1;
    }
    if (!(mem_u16(w->zone_info + 0x28) & 0x100))
        return 0;
    o->grab_zone_info = w->zone_info;
    o->state_flags |= 8;
    wrestler_set_anim(w, 11999, 2);
    return 1;
}

// N64 0x8011B524: puts the runner at its point_120 moved (1.43, 0, 27.77) along its facing, and the
// whipper 73.5 in front of it.
void whip_place_runner(WrestlerCtx *ctx) {
    Wrestler *o = ctx->rec_a;
    Vec3 runner_off = {1.43f, 0.0f, 27.77f};
    point_at_offset(&o->point_120, &runner_off, o->facing, &o->pos);
    Vec3 whipper_off = {0.0f, 0.0f, 73.5f};
    point_at_offset(&o->pos, &whipper_off, o->facing, &ctx->self->pos);
}

// N64 0x8011A580: state 0x0B, the Irish whip (the whipper; the opponent runs in 0x0C).
// - Step 0: the whip set-up (grapple_flags 0x1000000 / 0x2000000 when the whipper / the whipped lacks
//   attrs +0x34 0x2000, the latter dropped when the whipper grabbed in finisher mode (grapple_flags 0x01)
//   and the opponent is not in it; the opponent's run_flags 0x21, 0x40 for a strong hold; the distance
//   kept in +0x2D8), animation 11981
//   (starting the whip; 11991 on an opponent slumped in the corner, grapple_flags 0x100), the direction
//   (whip_direction) and target (whip_target: step 4, the head slam into something close beside or behind).
//   - With 0x2000000 the opponent resists and the whipper gives up (11989; 11993 in the corner),
//     step 7.
//   - Else a corner from the ring sets the opponent's run_flags 0x08 (to the corner); the cage
//     whip (grapple_flags 0x10000000) the states 0xC2 / 0xC3; else a turn toward the direction over the
//     animation; the opponent's dir the side.
// - Step 1: turning together (the opponent kept at the stored distance), then the release: 11983
//   the follow-through; 11987 for 0x1000000 (no turn in step 1: the whipper trips the runner, who
//   lands prone in 11988); 11986, finishing the whip, when the runner reverses (reversal_flags 0x04, the
//   runner turning in 11985; step 1 kept).
// - Step 2 the follow-through.
// - Step 3 the reversed whip (the roles swap).
// - Steps 4-6: the slide into place (pair_scripted_place, pair_slide_step) and the follow
//   (pair_follow while the opponent has state_flags 0x18).
// - Step 7 the resisted whip's follow.
void state_0B_whip_attacker(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    auto bounds = [&]() {
        if (!(w->grapple_flags & grapple_flags::CornerSlumped))
            keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
    };
    auto hold_distance = [&](Wrestler *a, Wrestler *b) {
        Vec3 off = {0.0f, 0.0f, w->hold_dist};
        Vec3 at, delta;
        point_at_offset(&b->pos, &off, b->facing, &at);
        at.y = a->pos.y;
        vec_sub(&a->pos, &at, &delta);
        wrestler_translate(a, &delta);
    };
    switch (w->state_step) {
    case 0: {
        w->reversal_flags &= ~reversal_flags::LockupReversal;
        w->pose_flags &= (u16)~pose_flags::FromBehind;
        o->pose_flags &= (u16)~pose_flags::FromBehind;
        if (!(mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::IrishWhip))
            w->grapple_flags |= grapple_flags::WhipTrip;
        if (!(mem_u32(o->attrs + offsetof(WrestlerAttrs, traits)) & trait::IrishWhip))
            w->grapple_flags |= grapple_flags::WhipResisted;
        if ((w->grapple_flags & grapple_flags::FinisherMode) && !(o->meter_flags & meter_flags::FinisherMode))
            w->grapple_flags &= ~grapple_flags::WhipResisted;
        o->run_flags = (run_flags::ToSide | run_flags::Whipped);
        if (w->grapple_flags & grapple_flags::Strong)
            o->run_flags |= run_flags::StrongWhip;
        w->hold_dist = dist_to(&w->pos, &o->pos);
        wrestler_set_anim(w, (w->grapple_flags & grapple_flags::CornerSlumped) ? 11991 : 11981, 2);
        s32 whip_dir = whip_direction(ctx);
        if (whip_target(ctx, whip_dir)) {
            w->state_step = 4;
            return;
        }
        if (w->grapple_flags & grapple_flags::WhipResisted) {
            wrestler_set_anim(w, (w->grapple_flags & grapple_flags::CornerSlumped) ? 11993 : 11989, 2);
            w->state_step = 7;
            return;
        }
        if ((whip_dir & 1) && (w->location & location::InRing)) {
            o->run_flags &= (u16)~run_flags::ToSide;
            o->run_flags |= run_flags::ToCorner;
        } else {
            if ((w->grapple_flags & grapple_flags::CageWhip) && !(o->run_flags & run_flags::ToCorner)) {
                w->dir = (s16)(whip_dir / 2);
                wrestler_pair_set_state_move(w, state::CageWhipAttacker, o, state::CageWhipDefender);
                return;
            }
            s32 turn = angle_diff(mem_s32(A_DIR8_ANGLES + 4u * (u32)whip_dir), angle_add(w->facing, 2048));
            w->turn_step = NM_DIV(turn, (s32)w->anim_player.frame_count);
        }
        o->dir = (s16)(whip_dir / 2);
        w->state_step++;
        return;
    }
    case 1:
        if (!(w->grapple_flags & grapple_flags::WhipTrip)) {
            if (o->run_flags & run_flags::ToCorner) {
                u32 corner_addr = A_RING_CORNERS + 12u * (u32)o->dir;
                Vec3 corner = {mem_f32(corner_addr), mem_f32(corner_addr + 4), mem_f32(corner_addr + 8)};
                s32 turn = angle_diff(angle_to(&o->point_120, &corner), o->facing);
                s32 frames = w->anim_frames_left ? w->anim_frames_left : 1;
                w->turn_step = NM_DIV(turn, frames);
            }
            w->facing = angle_add(w->facing, w->turn_step);
            o->facing = angle_add(o->facing, w->turn_step);
            hold_distance(w, o);
        }
        if (w->anim_frames_left > 0) {
            bounds();
            return;
        }
        if (w->grapple_flags & grapple_flags::CornerSlumped)
            whip_place_runner(ctx);
        if (o->reversal_flags & reversal_flags::LockupReversal) {
            wrestler_set_anim(w, 11986, 0);
            return;
        }
        wrestler_set_anim(w, (w->grapple_flags & grapple_flags::WhipTrip) ? 11987 : 11983, 0);
        w->state_step++;
        bounds();
        return;
    case 2:
        if (!(w->grapple_flags & grapple_flags::CornerSlumped))
            keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        move_event(ctx, 0);
        return;
    case 3:
        if (w->anim_frames_left <= 0) {
            wrestler_set_generic_move(w, 4);
            hit_move_copy(w, w);
            spirit_exchange(w, o, w);
            w->facing = angle_add(w->facing, 2048);
            o->facing = angle_add(o->facing, 2048);
            whip_place_runner(ctx);
            s32 anim = 11983;
            if (o->grapple_flags & grapple_flags::WhipTrip) {
                wrestler_set_generic_move(w, 5);
                anim = 11987;
            }
            wrestler_set_anim(w, anim, 0);
            w->state_step--;
        }
        bounds();
        return;
    case 4:
        w->hold_dist = dist_to(&w->pos, &o->pos);
        pair_scripted_place(w, o);
        w->state_step++;
        [[fallthrough]];
    case 5:
        if (pair_slide_step(w, nullptr))
            w->state_step++;
        o->facing = angle_add(w->facing, 2048);
        hold_distance(o, w);
        [[fallthrough]];
    case 6:
        if (o->state_flags & 0x18)
            pair_follow(w, o, nullptr, 4.0f, 0, 2);
        move_event(ctx, 128);
        return;
    case 7:
        pair_follow(w, o, nullptr, 1.0f, 0, 2);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}


// N64 0x8011AC94: state 0x0C, the whipped wrestler (the whipper is in 0x0B).
// - Step 0: the whipper's animation + 1; slammed into the corner (state_flags 0x04), a wall
//   or object (0x08) or a cage wall (0x10) beside or behind the whipper (whip_target) step 4,
//   a resisted whip (whipper's grapple_flags 0x2000000) step 6, else 1.
// - Step 1: with the whipper's hand released, either the reversed whip (reversal_flags 0x04: animation
//   11985, turning out of the run to whip the whipper, the roles swap into 0x0B / 0x0C at step 3,
//   copying grapple_flags 0x100, run_flags and dir to the new whipper) or the next animation (step 2).
// - Step 2: tripped by the whipper's 11987 (animation 11988, landing prone: kept in bounds, event
//   594) or, the animation over, the run (state 3 at step 2 with step_vec at walk speed along the
//   facing, rebound_count 0).
// - Step 3 the reversed whip's wait.
// - Step 4: the slam into the corner / wall: at the animation's reversal frame (anim_player.reversal_frame) with
//   reversal_flags 0x04 the reversal there (the roles swap at steps 6 / 5; at a cage wall (state_flags
//   0x10) the runner blocks with a foot and slams the whipper's head into the wall (12826) as the
//   whipper is slammed into it (12825), else 12001 / 12002), else step 5.
// - Step 5: the follow (pair_follow while state_flags 0x18), the impact sound on frame 29 (109 after
//   a reversal, scratch_flags 0x01, which never plays: the reversed slam 12002 has 51 frames): 7 into the
//   corner, else the wall's kind, and the events
//   2657 / 2658 (cage) or 2645 / 2646 (strong / weak whip).
// - Step 6: the resisted whip's follow (event 73).
void state_0C_whip_runner(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, o->anim_id + 1, 2);
        if (w->state_flags & 0x1C)
            w->state_step = 4;
        else if (o->grapple_flags & grapple_flags::WhipResisted)
            w->state_step = 6;
        else
            w->state_step++;
        return;
    case 1:
        if (!(o->grapple_flags & grapple_flags::CornerSlumped))
            keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        if (w->anim_frames_left > 0)
            return;
        if (w->reversal_flags & reversal_flags::LockupReversal) {
            wrestler_set_anim(w, 11985, 0);
            wrestler_pair_set_state_move(w, state::IrishWhipAttacker, o, state::IrishWhipRunner);
            w->state_step = 3;
            o->state_step = 3;
            w->grapple_flags = o->grapple_flags & grapple_flags::CornerSlumped;
            o->run_flags = w->run_flags;
            o->dir = w->dir;
        } else {
            wrestler_set_anim(w, o->anim_id + 1, 0);
            w->state_step++;
        }
        return;
    case 2:
        if (w->anim_id == 11988) {
            keep_in_bounds_pair(w, o, nullptr, 4.0f, 0xFFFFE);
            move_event(ctx, 594);
            return;
        }
        if (!(o->grapple_flags & grapple_flags::CornerSlumped))
            keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        if (w->anim_frames_left > 0)
            return;
        vec_from_angle(w->facing, walk_speed(w, 8), &w->step_vec);
        wrestler_set_state_now(w, state::Running);
        w->state_step = 2;
        w->rebound_count = 0;
        return;
    case 3:
        if (!(w->grapple_flags & grapple_flags::CornerSlumped))
            keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, o->anim_id + 1, 0);
        w->state_step--;
        return;
    case 4:
        if (w->anim_frame == w->anim_player.reversal_frame && (w->reversal_flags & reversal_flags::LockupReversal)) {
            wrestler_set_generic_move(w, 4);
            hit_move_copy(w, w);
            spirit_exchange(w, o, w);
            u16 saved_state_flags = w->state_flags;
            wrestler_pair_set_state_move(w, state::IrishWhipAttacker, o, state::IrishWhipRunner);
            w->state_step = 6;
            o->state_step = 5;
            w->grapple_flags = o->grapple_flags;
            o->state_flags = saved_state_flags;
            if (o->state_flags & 0x18)
                o->grab_zone_info = w->grab_zone_info;
            o->scratch_flags |= 1;
            if (o->state_flags & 0x10) {
                wrestler_set_anim(w, 12826, 0);
                wrestler_set_anim(o, 12825, 0);
            } else {
                wrestler_set_anim(w, 12001, 3);
                wrestler_set_anim(o, 12002, 3);
            }
            return;
        }
        [[fallthrough]];
    case 5: {
        if (w->state_flags & 0x18)
            pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        s32 event;
        if (w->state_flags & 0x10) {
            event = (w->scratch_flags & 1) ? 2658 : 2657;
        } else {
            if (w->anim_frame == ((w->scratch_flags & 1) ? 109 : 29))
                host_sfx_slot(w->slot, (w->state_flags & 4) ? 7 : (s16)zone_landing_sound(w->grab_zone_info));
            event = (o->grapple_flags & grapple_flags::Strong) ? 2645 : 2646;
        }
        move_event(ctx, (u32)event);
        return;
    }
    case 6:
        pair_follow(w, o, nullptr, 1.0f, 0, 2);
        move_event(ctx, 73);
        return;
    default:
        return;
    }
}

// N64 0x800E9680: state 0x5F, the attacker (paired with 0x60) of a reversal out of a pick-up or carry
// (by the one who was held: 0x39 / 0x82), or of a follow-up from move_chain_check: 73-80 or its reversal, or
// any other when the opponent lacks trait WeightSuperHeavy (400 lb).
// Unless a follow-up move takes over (move_follow_up): kept in bounds against the opponent, on the
// last frame a move with record flag 0x80000 gives the opponent misc_flags 0x400, the move's objects and
// texture stamp, a breakable table under it broken (move_table_break), and the animation's events (0x2480).
void state_5F_carry_move(WrestlerCtx *ctx) {
    if (move_follow_up(ctx))
        return;
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    state_bounds(w, o, nullptr, 0);
    if (w->anim_frames_left == 1 && (mem_u32(w->move + 0x20) & 0x80000))
        o->misc_flags |= misc_flags::NoAftermath;
    object_spawn_for_move(w, o, 0);
    move_texture_stamp(w, o);
    move_table_break(w);
    move_event(ctx, 0x2480);
}

// N64 0x8012C044: wrestler_push_apart(w, none, scale, 0, slot, 1): pushes w out of every wrestler or
// body it overlaps, except the wrestler in `slot` (the one being carried or held).
s32 wrestler_slide_with(Wrestler *w, s32 slot, f32 scale) { return wrestler_push_apart(w, nullptr, scale, 0, slot, 1); }

// N64 0x8011A2E4: one frame of walking while holding the opponent (`held`, kept `dist` in front).
// - The d-pad moves the holder 1.5 a frame (walk_speed flag 0x20): on the apron (grapple_flags 0x20) only along its
//   side (0x80146590 by ring_zone & 1: x for even sides, z for odd), else in the eight directions
//   (diagonals x 0.707).
// - The 4.0 slide ignoring the held one, which follows by the same x / z; the pair kept in bounds.
// - Off the apron A / B turn the pair by +-34 (both facing the same way) and the holder is put back
//   `dist` behind the held one.
void hold_for_partner_walk(Wrestler *w, Wrestler *held, u16 buttons, f32 dist) {
    Vec3 start = w->pos;
    Vec3 step = {0.0f, 0.0f, 0.0f};
    if (w->grapple_flags & grapple_flags::FromApron) {
        s32 odd = w->ring_zone & 1;
        u16 mask = mem_u16(0x80146590 + 4u * (u32)odd) | mem_u16(0x80146592 + 4u * (u32)odd);
        if (buttons & mask) {
            f32 speed = walk_speed(w, 0x20);
            if (odd)
                step.z = (buttons & btn::DUp) ? speed : -speed;
            else
                step.x = (buttons & btn::DRight) ? speed : -speed;
        }
    } else if (buttons & btn::DPad) {
        f32 speed = walk_speed(w, 0x20);
        if (buttons & btn::DUp)
            step.z = speed;
        if (buttons & btn::DRight)
            step.x = speed;
        if (buttons & btn::DDown)
            step.z = -speed;
        if (buttons & btn::DLeft)
            step.x = -speed;
        if (!(dpad_dir8(buttons) & 1)) {
            step.x = (f32)((f64)step.x * 0.707106781);
            step.z = (f32)((f64)step.z * 0.707106781);
        }
    }
    wrestler_translate(w, &step);
    wrestler_slide_with(w, held->slot, 4.0f);
    Vec3 moved = {w->pos.x - start.x, 0.0f, w->pos.z - start.z};
    wrestler_translate(held, &moved);
    keep_in_bounds_pair(w, held, nullptr, 2.0f, 2);
    if (w->grapple_flags & grapple_flags::FromApron)
        return;
    s32 turn = (buttons & btn::A) ? 34 : 0;
    if (buttons & btn::B)
        turn = -34;
    w->facing = angle_add(w->facing, turn);
    held->facing = w->facing;
    Vec3 offset = {0.0f, 0.0f, dist}, at, back;
    point_at_offset(&held->pos, &offset, angle_add(held->facing, 2048), &at);
    at.y = w->pos.y;
    vec_sub(&w->pos, &at, &back);
    wrestler_translate(w, &back);
}

// N64 0x80119E00: state 0x7F, the hold from behind (paired with 0x80, the one held).
// - Step 0: action_flags 0x01, the grab 12641 (put into the forward hooked position, both arms slung onto
//   the opponent; 12635 from the apron, hooked forward onto the ropes, grapple_flags 0x20; with grapple_flags 0x180
//   the slide into place first).
// - Step 1: when it ends, the hold distance (0x80159240 by slot) and the hooked-forward idle 12643
//   (12637 from the apron).
// - Step 2: off the apron action_flags 0x240; when the opponent is no longer held (0x80), unpaired and on.
//   While it is, the walk (hold_for_partner_walk); R or an interruption lets go (state_flags 0x01);
//   with 0x01 or 0x02 (the opponent broke out) 0x04 and the next step at once.
// - Step 3: the end: 12639 from the apron (back to the idle apron stance, holding the ropes); 12645
//   the release to the fighting pose (state_flags 0x01, the opponent still held), else 12647 breaking
//   from the hold; then the events with action_flags 0x01.
void state_7F_rear_hold(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    u32 hold_at = 0x80159240 + 4u * (u32)ctx->slot;
    switch (w->state_step) {
    case 0:
        w->action_flags |= action_flags::Busy;
        if ((w->grapple_flags & (grapple_flags::Rear | grapple_flags::CornerSlumped)) == (grapple_flags::Rear | grapple_flags::CornerSlumped)) {
            w->scratch_flags |= 0x20;
            pair_scripted_place(w, o);
        }
        wrestler_set_anim(w, (w->grapple_flags & grapple_flags::FromApron) ? 12635 : 12641, 2);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (w->scratch_flags & 0x20)
            pair_slide_step(w, nullptr);
        if (w->anim_frames_left > 0)
            return;
        mem_wf32(hold_at, dist_to(&w->pos, &o->pos));
        wrestler_set_anim(w, (w->grapple_flags & grapple_flags::FromApron) ? 12637 : 12643, 0);
        w->state_step++;
        return;
    case 2:
        if (!(w->grapple_flags & grapple_flags::FromApron))
            w->action_flags |= (action_flags::Holding | action_flags::RearHold);
        if (o->state != state::RearHoldDefender) {
            wrestler_unpair(w);
            w->state_step++;
            return;
        }
        hold_for_partner_walk(w, o, ctx->buttons, mem_f32(hold_at));
        if ((ctx->pressed & btn::R) || match_play_stopped())
            w->state_flags |= 1;
        if (w->state_flags & 3) {
            w->state_flags |= 4;
            wrestler_set_step(w, -1);
        }
        return;
    case 3: {
        s32 anim = 12639;
        if (!(w->grapple_flags & grapple_flags::FromApron)) {
            anim = 12647;
            if (o->state == state::RearHoldDefender)
                anim = (w->state_flags & 1) ? 12645 : 12647;
        }
        wrestler_set_anim(w, anim, 0);
        w->state_step++;
        [[fallthrough]];
    }
    case 4:
        w->action_flags |= action_flags::Busy;
        keep_in_bounds_self(w, 2.0f, 0, 2);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x800E9724: state 0x60, the receiver of 0x5F's move (paired with it):
// kept in bounds against the attacker; on the last frame the end pose, settled, and (unless the move
// gave misc_flags 0x400) the move's aftermath; every frame move_table_break (a breakable table under it).
void state_60_carry_move_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    state_bounds(w, ctx->rec_a, nullptr, 0);
    if (w->anim_frames_left == 1) {
        anim_end_apply(w);
        wrestler_settle_pose(w);
        if (!(w->misc_flags & misc_flags::NoAftermath))
            move_aftermath_check(ctx->rec_a, ctx->rec_a, w, 2);
        w->misc_flags &= (u16)~misc_flags::NoAftermath;
    }
    move_table_break(w);
}

// N64 0x8011A06C: state 0x80, held from behind (paired with 0x7F, the holder).
// - Step 0: from the apron (the holder's grapple_flags 0x20) the slide into place with the holder's
//   animation + 1 (step 1), else 12642 (struggling in the hold) and step 2.
// - Step 2: when that ends, the holder's animation + 1, the escape time (escape_time op 5, 1.5 times
//   against a strong hold) and the mash count reset.
// - Step 3: off the apron action_flags 0x280; when the holder lets go (no longer 0x7F), on. While it holds:
//   its state_flags 0x04 takes the next step at once, else the escape time runs out (recover_tick, faster
//   with mashing) and it breaks out (the holder's state_flags 0x02), or with the control stick pushed the
//   time is put back to 0 and it stays held; kept in bounds off the apron.
// - Step 4: the end: 12640 from the apron (a big dodge to the right); 12646 let go by the holder
//   (its state_flags 0x01, still 0x7F), else 12648 breaking out, a dodging roll to the right; then the events with action_flags 0x01.
void state_80_rear_held(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch (w->state_step) {
    case 0:
        if (!(o->grapple_flags & grapple_flags::FromApron)) {
            wrestler_set_anim(w, 12642, 6);
            w->state_step = 2;
            return;
        }
        pair_scripted_place(w, o);
        wrestler_set_anim(w, o->anim_id + 1, 2);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (pair_slide_step(w, nullptr))
            w->state_step++;
        return;
    case 2: {
        if (w->anim_frames_left > 0)
            return;
        wrestler_set_anim(w, o->anim_id + 1, 0);
        s32 escape_frames = escape_time(w, o, 5);
        w->escape = (s16)escape_frames;
        if (o->grapple_flags & grapple_flags::Strong)
            w->escape = (s16)(escape_frames + (s16)escape_frames / 2);
        mash_count(w, 0, 0);
        w->state_step++;
        return;
    }
    case 3:
        if (!(o->grapple_flags & grapple_flags::FromApron))
            w->action_flags |= (action_flags::Held | action_flags::RearHold);
        if (o->state != state::RearHoldAttacker) {
            w->state_step++;
            return;
        }
        if (o->state_flags & 4) {
            wrestler_set_step(w, -1);
        } else if (recover_tick(w, ctx->pressed)) {
            if (ctx->stick_pushed)
                w->escape = 0;
            else
                o->state_flags |= 2;
        }
        if (!(o->grapple_flags & grapple_flags::FromApron))
            keep_in_bounds_pair(w, o, nullptr, 2.0f, 2);
        return;
    case 4: {
        s32 anim = 12640;
        if (!(o->grapple_flags & grapple_flags::FromApron)) {
            anim = 12648;
            if (o->state == state::RearHoldAttacker && (o->state_flags & 1))
                anim = 12646;
        }
        wrestler_set_anim(w, anim, 0);
        w->state_step++;
        [[fallthrough]];
    }
    case 5:
        w->action_flags |= action_flags::Busy;
        keep_in_bounds_self(w, 2.0f, 0, 2);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}


// N64 0x800E93D8: state 0x5B, catching a runner (whipped, coming head-on, or in a running grapple met by
// the L evade): step 0 the catch (the move after move_num, its animation); step 1 move_table_break and the
// events (0x2480); the pair's bounds every frame.
void state_5B_counter_runner(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        wrestler_start_move(w, ctx->slot, w->move_num + 1);
        wrestler_set_anim(w, move_anim_id(w, 0), 3);
        w->state_step++;
        break;
    case 1:
        move_table_break(w);
        move_event(ctx, 0x2480);
        break;
    default:
        break;
    }
    state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
}

// N64 0x800E9480: state 0x5C, the runner caught: step 0 the catcher's move as the defender (move_anim_id
// 1) and the slide to it (pair_scripted_place); then the slide, move_table_break and the events
// (0x1A00); the pair's bounds every frame.
void state_5C_runner_countered(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, move_anim_id(ctx->rec_a, 1), 2);
        pair_scripted_place(w, ctx->rec_a);
        w->state_step++;
        [[fallthrough]];
    case 1:
        pair_slide_step(w, nullptr);
        move_table_break(w);
        move_event(ctx, 0x1A00);
        break;
    default:
        break;
    }
    state_bounds(ctx->self, ctx->rec_a, nullptr, 0);
}

// N64 0x8012A114: a double-team attacker's place beside the victim (dive_target, around its point_120 along its facing)
// by the move's kind and side, and the 10-frame slide and turn there.
static void double_team_place(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    // face_offset starts as a1 left over from wrestler_update's angle_to(&self->point_120, &rec_a->point_120)
    // (0x800E5D5C): used when no kind bit is set
    s32 face_offset = (s32)(wrestler_n64_addr(o) + 0x120u);
    w->dive_target = {0.0f, 0.0f, 0.0f};
    if (w->grapple_flags & grapple_flags::DoubleTeamFront) {
        w->dive_target.z = (w->grapple_flags & grapple_flags::Grab) ? 100.0f : 80.0f;
        if (w->grapple_flags & grapple_flags::DoubleTeamSide1) {
            face_offset = 1707;
            w->dive_target.x = -50.0f;
        } else {
            face_offset = 2389;
            w->dive_target.x = 50.0f;
        }
    }
    if (w->grapple_flags & grapple_flags::DoubleTeamBothRear) {
        w->dive_target.z = -80.0f;
        if (w->grapple_flags & grapple_flags::DoubleTeamSide1) {
            face_offset = -341;
            w->dive_target.x = 50.0f;
        } else {
            face_offset = 341;
            w->dive_target.x = -50.0f;
        }
    }
    if (w->grapple_flags & grapple_flags::DoubleTeamOneRear) {
        w->dive_target.x = 0.0f;
        if (w->grapple_flags & grapple_flags::Rear) {
            w->dive_target.z = -80.0f;
            face_offset = 0;
        } else {
            w->dive_target.z = 80.0f;
            face_offset = 2048;
        }
    }
    w->saved_facing = angle_add(o->facing, face_offset);
    Vec3 at;
    point_at_offset(&o->point_120, &w->dive_target, o->facing, &at);
    at.y = w->point_120.y;
    slide_vector(w, &w->point_120, &at, 10);
    wrestler_move_pos_to_pelvis(w);
    w->turn_step = angle_diff(w->saved_facing, w->facing) / 10;
    w->aux_timer = 0;
}

// N64 0x8012A308: one frame of that slide, kept in bounds; after 10 frames placed exactly on the victim's start. 1 then.
static s32 double_team_slide(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    if ((s16)w->aux_timer < 10) {
        wrestler_translate(w, &w->step_vec);
        w->facing = angle_add(w->facing, w->turn_step);
        keep_in_bounds_with_point(w, w, ctx->rec_d, 4.0f, &o->dive_target, 0xFFFFE);  // jal 0x8012C9F4
        w->aux_timer = (u16)(w->aux_timer + 1);
        return 0;
    }
    w->facing = w->saved_facing;
    Vec3 at, correction;
    point_at_offset(&o->dive_target, &w->dive_target, o->facing, &at);
    at.y = w->pos.y;
    vec_sub(&w->pos, &at, &correction);
    wrestler_translate(w, &correction);
    return 1;
}

// N64 0x800EA574: the double-team's lead attacker: its place, the move (163 / 164 / 165 by kind, or the next from a
// grapple_flags 0x08 catch), the slide, then the shared bounds and the move's events.
void state_83_double_team_a(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->pose_flags |= pose_flags::InMove;
    if (w->state_step == 0) {
        double_team_place(ctx);
        u32 flags = w->grapple_flags;
        if (flags & grapple_flags::Grab) {
            wrestler_start_move(w, (s8)w->move_slot, w->move_num + 1);
        } else {
            s32 move = 163;
            if (flags & grapple_flags::DoubleTeamBothRear)
                move = 164;
            if (flags & grapple_flags::DoubleTeamOneRear)
                move = 165;
            wrestler_start_move(w, ctx->slot, move);
        }
        flags = w->grapple_flags;
        u32 side = (flags & (grapple_flags::DoubleTeamFront | grapple_flags::DoubleTeamBothRear)) ? (flags & grapple_flags::DoubleTeamSide1) : (flags & grapple_flags::Rear);
        wrestler_set_anim(w, move_anim_id(w, side != 0), 2);
        stats_count(w, ctx->rec_a, hit_stat::Landed);
        w->state_step++;
    }
    if (w->state_step == 1) {
        if (double_team_slide(ctx))
            w->state_step++;
    } else if (w->state_step == 2) {
        state_bounds(w, ctx->rec_a, ctx->rec_d, 0);
        move_table_break(w);
        move_event(ctx, 0);
    }
}

// N64 0x800EA6E4: the double-team's partner: as the lead, with the lead's move; spirit by the move's +7 as it ends.
void state_84_double_team_b(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->pose_flags |= pose_flags::InMove;
    if (w->state_step == 0) {
        double_team_place(ctx);
        u32 flags = w->grapple_flags;
        u32 side = (flags & (grapple_flags::DoubleTeamFront | grapple_flags::DoubleTeamBothRear)) ? (flags & grapple_flags::DoubleTeamSide1) : (flags & grapple_flags::Rear);
        wrestler_set_anim(w, move_anim_id(ctx->rec_d, side != 0), 2);
        stats_count(w, ctx->rec_a, hit_stat::Landed);
        w->state_step++;
    }
    if (w->state_step == 1) {
        if (double_team_slide(ctx))
            w->state_step++;
    } else if (w->state_step == 2) {
        state_bounds(w, ctx->rec_a, ctx->rec_d, 0);
        move_table_break(w);
        if (move_event(ctx, 0))
            wrestler_add_spirit(w, mem_s8(ctx->rec_d->move + 7));
    }
}

// N64 0x800EA814: the double-team's victim: the lead's victim animation, its pose saved for the attackers to place
// from, then the shared bounds and the move's events (0x7A00).
void state_85_double_team_victim(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->pose_flags |= pose_flags::InMove;
    if (w->state_step == 0) {
        wrestler_set_anim(w, move_anim_id(ctx->rec_c, 2), 0);
        wrestler_move_pos_to_pelvis(w);
        w->dive_target = w->pos;
        w->saved_tilt_x = w->tilt_x;
        w->saved_facing = w->facing;
        w->saved_tilt_z = w->tilt_z;
        w->state_step++;
    } else if (w->state_step == 1) {
        state_bounds(w, ctx->rec_c, ctx->rec_d, 0);
        move_table_break(w);
        move_event(ctx, 0x7A00);
    }
}

// N64 0x8011CC08: grabbed and dragged (12041, then held on 12043).
void state_D1_dragged(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        wrestler_set_anim(w, 12041, 2);
        if (w->anim_frames_left < 2)
            w->state_step++;
    } else if (w->state_step == 1) {
        wrestler_set_anim(w, 12043, 1);
    }
}

// N64 0x80133C58: the chain states' slide: 6 frames by step_vec, turning by turn_step. 1 after that.
static s32 floor_grapple_slide(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if ((s16)w->aux_timer >= 6)
        return 1;
    wrestler_translate(w, &w->step_vec);
    w->facing = angle_add(w->facing, w->turn_step);
    w->aux_timer = (u16)(w->aux_timer + 1);
    return 0;
}

// N64 0x80133584: a grapple from the floor at an opponent on the apron, attacker.
void state_9C_floor_to_apron_grapple(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        floor_grapple_anim(ctx);
        w->state_step++;
    }
    if (w->state_step == 1) {
        if (floor_grapple_slide(ctx))
            w->state_step++;
    } else if (w->state_step == 2) {
        move_event(ctx, 0x2080);
    }
}

// N64 0x80133624: its defender, on the apron.
void state_9D_floor_to_apron_grappled(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    w->location |= location::BetweenPlaces;
    if (w->state_step == 0) {
        floor_grapple_anim(ctx);
        w->state_step++;
    }
    if (w->state_step == 1) {
        if (floor_grapple_slide(ctx))
            w->state_step++;
    } else if (w->state_step == 2) {
        move_event(ctx, 0x200);
    }
}

// N64 0x800E9534: a grapple move that chains into another, attacker: as 0x55, with no thrown object or stamp.
void state_5D_chain_move(WrestlerCtx *ctx) {
    if (move_follow_up(ctx))
        return;
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    state_bounds(w, o, nullptr, 0);
    if (!(o->reversal_flags & reversal_flags::ReversalPlayed) && w->anim_frame == w->anim_player.reversal_frame && (o->reversal_flags & reversal_flags::MoveReversal)) {
        w->reversal_flags |= reversal_flags::ReversalPlayed;
        wrestler_set_anim(w, move_anim_id(o, 1), 1);
    }
    move_table_break(w);
    move_event(ctx, 0x2480);
}

// N64 0x800E95E0: its receiver; when the attacker took the reversal it re-pairs the other way round.
void state_5E_chain_move_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    state_bounds(w, o, nullptr, 0);
    if (o->reversal_flags & reversal_flags::ReversalPlayed) {
        wrestler_set_anim(w, move_anim_id(w, 0), 1);
        stats_count(w, o, hit_stat::Reversal);
        wrestler_pair_set_state_move(w, state::ChainMoveAttacker, o, state::ChainMoveDefender);
    }
    move_table_break(w);
    move_event(ctx, 0x1A00);
}

// N64 0x801332F0: a grapple from the floor at an opponent in the ring or up on something, attacker.
void state_86_floor_grapple_attacker(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    if (w->state_step == 0) {
        floor_grapple_anim(ctx);
        w->state_step++;
    }
    if (w->state_step == 1) {
        if (floor_grapple_slide(ctx))
            w->state_step++;
    } else if (w->state_step == 2) {
        if ((o->scratch_flags & 6) || (o->location & location::RaisedPlaces))
            pair_follow(w, o, nullptr, 4.0f, 0, 2);
        else
            state_bounds(w, o, nullptr, 0);
        move_event(ctx, 0);
    }
}

// N64 0x801333E4: the opponent of 0x86, pulled down from above; its move_event bits by the animation.
void state_87_pulled_from_above(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    w->location |= location::BetweenPlaces;
    if (w->state_step == 0) {
        floor_grapple_anim(ctx);
        if (w->scratch_flags & 6)
            w->location = location::OnFloor;
        w->state_step++;
    }
    if (w->state_step == 1) {
        if (floor_grapple_slide(ctx))
            w->state_step++;
    } else if (w->state_step == 2) {
        if (!(w->scratch_flags & 6)) {
            u16 mask = 0;
            if (!(w->scratch_flags & 1) && !(w->location & location::RaisedPlaces))
                mask = (o->ring_zone & 1) ? 3072 : 768;
            state_bounds(w, o, nullptr, mask);
        }
        u32 bits = 512;
        switch (w->anim_id) {
        case 12915: bits = 593; break;
        case 13073: bits = 592; break;
        case 13075: bits = 593; break;
        case 13071: bits = 606; break;
        case 11891: bits = 591; break;
        case 12913: bits = 592; break;
        default: break;
        }
        move_event(ctx, bits);
    }
}

// N64 0x8011BDD8: 0x12 / 0x14, the defender of C-down in a lock-up across the ropes (grabbed over the ropes and walked
// along them by the head): plays the attacker's animation + 1 each step (12009 / 12017 / 12025 / 12033 to start), turned
// by the attacker's state_flags 0x01 (the opposite way to it); rope_push_blocked marks the attacker's flags 0x04.
void state_12_apron_lockup_pushed(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, o->anim_id + 1, 3);
        w->state_step++;
        return;
    case 1:
        if (w->anim_frames_left > 0)
            return;
        w->facing = angle_add(w->facing, (o->state_flags & 1) ? -1024 : 1024);
        wrestler_set_anim(w, o->anim_id + 1, 1);
        w->state_step++;
        return;
    case 2:
        if (o->state_flags & 2) {
            wrestler_set_anim(w, o->anim_id + 1, 3);
            w->state_step++;
        } else if (o->state_flags & 4) {
            wrestler_set_anim(w, o->anim_id + 1, 3);
            w->state_step += 2;
        } else if (rope_push_blocked(w, o)) {
            o->state_flags |= 4;
        }
        return;
    case 3:
        if (w->state == state::RopesLockupPushFromRingDefender) {
            w->location |= location::BetweenPlaces;
            w->pose_flags |= pose_flags::InMove;
            move_event(ctx, 2647);
        } else {
            move_event(ctx, 2648);
        }
        return;
    case 4:
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x801336D4: the animation and placement for the floor-to-up grapples 0x86 / 0x87 / 0x9C / 0x9D.
// - At the apron (grapple_flags 0x20000; 0x4000000 a no-move variant).
// - At someone on a raised place (0x3C0; 0x4000000 from 90, else the opponent's point).
// - Else at the ring's edge (345 attacking, 190 defending).
// - Then a 6-frame slide, lockup_facing the turn's end.
void floor_grapple_anim(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    Vec3 target = {0.0f, 0.0f, 0.0f};
    s32 anim;
    s32 mode = 3;
    bool slide = true;
    if (w->state == state::GrappleFromFloorAttacker || w->state == state::GrappleFromFloorToApronAttacker) {
        if (w->grapple_flags & grapple_flags::FloorToApron) {
            Vec3 offset = {0.0f, 0.0f, -77.0f};
            anim = 11890;
            if (w->grapple_flags & grapple_flags::CounterGrab) {
                offset.z = -50.0f;
            } else {
                wrestler_start_move(w, w->slot, 154);
                anim = move_anim_id(w, 0);
            }
            w->lockup_facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)o->ring_zone);
            point_at_offset(&o->point_120, &offset, w->lockup_facing, &target);
        } else if (o->location & location::RaisedPlaces) {
            if (w->grapple_flags & grapple_flags::CounterGrab) {
                Vec3 offset = {0.0f, 0.0f, 90.0f};
                point_at_offset(&o->point_120, &offset, o->facing, &target);
                w->lockup_facing = angle_add(o->facing, 2048);
                anim = 13070;
                o->scratch_flags |= 4;
            } else {
                target = w->point_120;  // the asm copies from self here (a2 still ctx->self): no slide
                w->lockup_facing = w->facing_to_opponent;
                anim = 13074;
                if (!(w->grapple_flags & grapple_flags::Rear)) {
                    anim = 13072;
                    o->scratch_flags |= 2;
                }
            }
        } else {
            target = o->point_120;
            switch (w->ring_zone) {
            case ring_side::Far: target.z = 345.0f; break;
            case ring_side::Right: target.x = 345.0f; break;
            case ring_side::Near: target.z = -345.0f; break;
            case ring_side::Left: target.x = -345.0f; break;
            default: break;
            }
            w->lockup_facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)w->ring_zone);
            anim = (w->grapple_flags & grapple_flags::Rear) ? 0x3272 : 0x3270;
        }
        target.y = w->point_120.y;
    } else if (o->grapple_flags & grapple_flags::FloorToApron) {
        slide = false;
        w->step_vec = {0.0f, 0.0f, 0.0f};
        w->lockup_facing = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)w->ring_zone);
        if (o->grapple_flags & grapple_flags::CounterGrab) {
            anim = 11891;
            mode = 6;
        } else {
            wrestler_move_pos_to_pelvis(w);
            anim = move_anim_id(o, 1);
            mode = 2;
        }
    } else if (w->location & location::RaisedPlaces) {
        if (o->grapple_flags & grapple_flags::CounterGrab) {
            target = w->point_120;
            w->lockup_facing = w->facing;
        } else {
            Vec3 offset = {0.0f, 0.0f, 125.0f};
            point_at_offset(&o->point_120, &offset, o->lockup_facing, &target);
            target.y = w->point_120.y;
            w->lockup_facing = angle_add(o->lockup_facing, (w->scratch_flags << 10) & 0x800);
        }
        anim = o->anim_id + 1;
    } else {
        target = w->point_120;
        switch (o->ring_zone) {
        case ring_side::Far: target.z = 190.0f; break;
        case ring_side::Right: target.x = 190.0f; break;
        case ring_side::Near: target.z = -190.0f; break;
        case ring_side::Left: target.x = -190.0f; break;
        default: break;
        }
        s32 side_angle = mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)o->ring_zone);
        if (o->grapple_flags & grapple_flags::Rear) {
            anim = 12915;
            w->scratch_flags |= 1;
            w->lockup_facing = side_angle;
        } else {
            anim = 12913;
            w->lockup_facing = angle_add(side_angle, 2048);
        }
    }
    if (slide)
        slide_vector(w, &w->point_120, &target, 6);
    wrestler_set_anim(w, anim, mode);
    w->turn_step = angle_diff(w->lockup_facing, w->facing) / 6;
    w->aux_timer = 0;
}

// N64 0x8011C510: 1 when w, of a pair walking along the ropes, runs into a wrestler other than `o`
// within 1024 of straight ahead, or into a standing ladder (contact 100 and up) at any angle.
s32 rope_push_blocked(Wrestler *w, Wrestler *o) {
    s32 contact_slot = wrestler_probe_contact(w, nullptr, o->slot);
    if (contact_slot == -1)
        return 0;
    if (contact_slot >= 4)
        return 1;
    return abs_i(angle_diff(w->facing, angle_to(&w->point_120, &g_wrestlers[contact_slot].point_120))) < 1024;
}

// N64 0x8011C1C8: the d-pad bits along the ropes of side w->dir toward any other wrestler past 190 on that side.
static u16 rope_push_targets(const Wrestler *w, const Wrestler *o) {
    u16 bits = 0;
    for (s32 i = 0; i < 4; i++) {
        const Wrestler *other = &g_wrestlers[i];
        if (i == w->slot || i == o->slot || other->roster_id == -1
            || !(other->location & (location::InRing | location::OnApron)))
            continue;
        const Vec3 &pos = other->point_120;
        bool past = false;
        switch (w->dir) {
        case ring_side::Far: past = 190.0 < (f64)pos.z; break;
        case ring_side::Right: past = 190.0 < (f64)pos.x; break;
        case ring_side::Near: past = (f64)pos.z < -190.0; break;
        case ring_side::Left: past = (f64)pos.x < -190.0; break;
        default: break;
        }
        if (!past)
            continue;
        switch (w->dir) {
        case ring_side::Far: bits |= pos.x < w->point_120.x ? 0x200 : 0x100; break;
        case ring_side::Right: bits |= w->point_120.z >= pos.z ? 0x400 : 0x800; break;
        case ring_side::Near: bits |= w->point_120.x < pos.x ? 0x100 : 0x200; break;
        case ring_side::Left: bits |= pos.z < w->point_120.z ? 0x400 : 0x800; break;
        default: break;
        }
    }
    return bits;
}

// N64 0x8011C3E4: pushing along the ropes (past 125 from the middle): 0 not pushing out, 1 past the end, 2 with someone there.
static s32 rope_push_end(const Wrestler *w, const Wrestler *o, u16 dpad) {
    bool out = false;
    if (w->dir == ring_side::Far || w->dir == ring_side::Near) {
        if ((dpad & 0x200) && (f64)w->point_120.x < -125.0)
            out = true;
        else if ((dpad & 0x100) && 125.0 < (f64)w->point_120.x)
            out = true;
    } else if (w->dir == ring_side::Right || w->dir == ring_side::Left) {
        if ((dpad & 0x400) && (f64)w->point_120.z < -125.0)
            out = true;
        else if ((dpad & 0x800) && 125.0 < (f64)w->point_120.z)
            out = true;
    }
    if (!out)
        return 0;
    return (dpad & rope_push_targets(w, o)) ? 2 : 1;
}

// N64 0x8011BF68: the d-pad word at `at` limited to the side's two ways; none held: away from anyone there, else toward
// the nearer end of the ropes. It ends as the side's way for the state: 1 when that is the second way.
static s32 rope_push_steer(const Wrestler *w, const Wrestler *o, u32 at) {
    u32 table_offset = 2u * (u32)(s32)w->dir;
    u16 a = mem_u16(0x801465A0 + table_offset), b = mem_u16(0x801465A8 + table_offset);
    u16 mask = a | b;
    mem_w16(at, mem_u16(at) & mask);
    if (!(mem_u16(at) & 0xF00)) {
        u16 targets = rope_push_targets(w, o);
        if (targets == 0 || targets == mask) {
            switch (w->dir) {
            case ring_side::Far: mem_w16(at, w->pos.x < 0.0f ? 512 : 256); break;
            case ring_side::Right: mem_w16(at, 0.0f < w->pos.z ? 2048 : 1024); break;
            case ring_side::Near: mem_w16(at, 0.0f < w->pos.x ? 256 : 512); break;
            case ring_side::Left: mem_w16(at, w->pos.z < 0.0f ? 1024 : 2048); break;
            default: break;
            }
        } else {
            mem_w16(at, (a & targets) ? b : a);
        }
    }
    u16 first = w->state == state::RopesLockupPushFromRingAttacker ? a : b;
    u16 second = w->state == state::RopesLockupPushFromRingAttacker ? b : a;
    if (first & mem_u16(at)) {
        mem_w16(at, first);
        return 0;
    }
    mem_w16(at, second);
    return 1;
}

// N64 0x8011BAC4: C-down in a lock-up across the ropes (0x11 / 0x13): the grab and the start of a walk along them.
// - Step 0, the grab, pair-placed: 0x11, from the ring at someone on the apron: 12008, or 12016 the other way
//   (state_flags 0x01), walking them by the head toward a turnbuckle; 0x13: 12024, or 12032 the other way, to the
//   attacker's right.
// - Then the walk (anim + 2, walk_speed 0x40) till the end of the ropes (anim + 4, or anim + 6 when the other's
//   reversal roll passed, reversal_flags 0x04) or someone there (anim + 6);
//   state_flags 0x02 / 0x04 end it.
void state_11_apron_lockup_c_down(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    u32 at = 0x80159250 + 2u * (u32)ctx->slot;
    switch (w->state_step) {
    case 0: {
        w->dir = (s16)(w->state == state::RopesLockupPushFromRingAttacker ? o->ring_zone : w->ring_zone);
        mem_w16(at, ctx->held2);
        if (rope_push_steer(w, o, at))
            w->state_flags |= 1;
        s32 anim = (w->state != state::RopesLockupPushFromRingAttacker ? 0x10 : 0) | 0x2EE8;
        if (w->state_flags & 1)
            anim += 8;
        wrestler_set_anim(w, anim, 2);
        pair_scripted_place(w, nullptr, mem_u16(at));
        w->state_step++;
        return;
    }
    case 1:
        pair_slide_step(w, o);
        if (w->anim_frames_left > 0)
            return;
        w->facing = angle_add(w->facing, (w->state_flags & 1) ? 1024 : -1024);
        wrestler_set_anim(w, w->anim_id + 2, 1);
        vec_from_angle(mem_s32(A_SIDE_ANGLES + 4u * (u32)dpad_to_side(mem_u16(at))), walk_speed(w, 0x40), &w->step_vec);
        w->state_step++;
        return;
    case 2: {
        wrestler_translate(w, &w->step_vec);
        wrestler_translate(o, &w->step_vec);
        s32 push_end = rope_push_end(w, o, mem_u16(at));
        if (push_end == 1)
            w->state_flags |= 2;
        else if (push_end)
            w->state_flags |= 4;
        if (rope_push_blocked(w, o))
            w->state_flags |= 4;
        if (w->state_flags & 2) {
            if (o->reversal_flags & reversal_flags::LockupReversal) {
                w->state_flags &= 0xFFFD;
                w->state_flags |= 4;
            } else {
                wrestler_set_anim(w, w->anim_id + 2, 3);
                w->state_step++;
                return;
            }
        }
        if (w->state_flags & 4) {
            wrestler_set_anim(w, w->anim_id + 4, 3);
            w->state_step += 2;
        }
        return;
    }
    case 3:
        move_event(ctx, 128);
        return;
    case 4:
        move_event(ctx, 512);
        return;
    default:
        return;
    }
}

// N64 0x80125748: carrying: w walks by the d-pad (diagonals x 0.707), the carried keep with it, B / A turn them.
static void carry_walk(Wrestler *w, Wrestler *carried, u16 buttons) {
    Vec3 start = w->pos, delta = {0.0f, 0.0f, 0.0f};
    if (buttons & btn::DPad) {
        f32 speed = walk_speed(w, 0x10);
        if (buttons & btn::DUp)
            delta.z = speed;
        if (buttons & btn::DRight)
            delta.x = speed;
        if (buttons & btn::DDown)
            delta.z = -speed;
        if (buttons & btn::DLeft)
            delta.x = -speed;
        if (!(dpad_dir8(buttons) & 1)) {
            delta.x = (f32)((f64)delta.x * 0.707106781);
            delta.z = (f32)((f64)delta.z * 0.707106781);
        }
        wrestler_translate(w, &delta);
    }
    wrestler_push_apart(w, nullptr, 4.0f, 0, carried->slot, 1);
    keep_in_bounds_self(w, 1.0f, 0, 2);
    vec_sub(&start, &w->pos, &delta);
    wrestler_translate(carried, &delta);
    keep_in_bounds_pair(carried, w, nullptr, 1.0f, 2);
    s32 turn = (buttons & btn::A) ? 0x22 : 0;
    if (buttons & btn::B)
        turn -= 34;
    w->facing = angle_add(w->facing, turn);
    carried->facing = angle_add(carried->facing, turn);
}

// N64 0x80125190: carrying the opponent on the shoulders.
// - Step 0: lifting them from behind (12651), or on a failed roll too heavy and falling back (12665, step 6).
// - Carrying (12653), with R to drop them off (12655).
// - state_flags 0x10: a third wrestler's dive hits the carried one off (dive_land_hit; the break-up 0x29 never finds
//   the carried one, whose loop 12654 is Busy on every frame and hit kind 20 passes over Busy): off the back
//   and turning to face them (12661), or forward (12663) with pose_flags 0x02 (a dive from behind sets it).
// - 0x04: a third wrestler hits the carrier, and the carried one lands behind (they play 12658; 12657 here,
//   the hitter's apply_damage to w at anim_frames_left 1). A dive copies its move into w's hit_move first; the
//   break-up does not, so there the damage is that of the last move that hit w.
// - 0x02: the reversal.
void state_81_carry(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    u32 carried_at = 0x80159280 + 4u * (u32)ctx->slot;
    switch (w->state_step) {
    case 0:
        mem_w32(carried_at, (u32)ctx->slot_a);
        if (chance_roll(w, o, 10)) {
            w->state_step++;
            wrestler_set_anim(w, 12651, 3);
        } else {
            w->state_step = 6;
            w->state_flags |= 8;
            wrestler_set_anim(w, 12665, 3);
        }
        return;
    case 1:
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        if (w->anim_frames_left <= 0) {
            wrestler_set_anim(w, 12653, 1);
            w->state_flags &= 0xFFEB;
            w->state_step++;
        }
        return;
    case 2: {
        bool let_go = w->state_flags & 1;
        w->action_flags |= (action_flags::Holding | action_flags::BreakUpTarget);
        if (let_go || (ctx->pressed & btn::R) || match_play_stopped()) {
            w->state_flags |= 1;
            wrestler_set_anim(w, 12655, 1);
            w->state_step++;
        } else if (w->state_flags & 0x10) {
            wrestler_set_anim(w, ((w->pose_flags & pose_flags::FromBehind) ? 2 : 0) | 0x3175, 1);
            w->state_step = 4;
        } else if (w->state_flags & 4) {
            wrestler_set_anim(w, 12657, 1);
            w->state_step = 5;
        } else if (w->state_flags & 2) {
            wrestler_set_anim(w, move_anim_id(o, 1), 1);
        } else {
            carry_walk(w, &g_wrestlers[mem_s32(carried_at)], ctx->buttons);
        }
        return;
    }
    case 3:
        state_bounds(w, o, nullptr, 0);
        move_event(ctx, 0);
        return;
    case 4:
        keep_in_bounds_self(w, 2.0f, 0, 2);
        move_event(ctx, 0);
        return;
    case 5:
        state_bounds(w, &g_wrestlers[mem_s32(carried_at)], nullptr, 0);
        if (w->anim_frames_left == 1)
            apply_damage(ctx->rec_c, w);
        move_event(ctx, 512);
        return;
    case 6:
        state_bounds(w, o, nullptr, 0);
        move_event(ctx, 601);
        return;
    default:
        return;
    }
}

// N64 0x801254C4: being lifted onto the shoulders from behind (12652) and carried (12654).
// - Or the carrier fails (their state_flags 0x08) and drops them back down (12666).
// - The carrier's endings: dropped off (12656); hit by a third wrestler, knocked off (12662) or flipped forward
//   (12664, pose_flags 0x02: from behind, as last set); landing behind when the carrier is hit (12658).
// - The escape by recover_tick: a ringside ally makes the carrier let go, anyone else reverses it with move 168;
//   with the control stick pushed it stays up (escape back to 0).
void state_82_carried(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch (w->state_step) {
    case 0:
        if (o->state_flags & 8) {
            w->state_step = 6;
            wrestler_set_anim(w, 12666, 3);
        } else {
            w->state_step++;
            wrestler_set_anim(w, 12652, 3);
        }
        return;
    case 1:
        if (w->anim_frames_left <= 0) {
            wrestler_set_anim(w, 12654, 1);
            w->escape = escape_time(w, o, 6);
            mash_count(w, 0, 0);
            w->state_step++;
        }
        return;
    case 2:
        w->action_flags |= (action_flags::Held | action_flags::BreakUpTarget);
        pair_follow(w, o, nullptr, 4.0f, 0, 0xFFFFE);
        if (o->state_flags & 1) {
            wrestler_set_anim(w, 12656, 1);
            w->state_step++;
        } else if (o->state_flags & 0x10) {
            wrestler_set_anim(w, (w->pose_flags & pose_flags::FromBehind) ? 12664 : 12662, 1);
            w->state_step = 4;
            w->opponent = w->third_slot;
        } else if (o->state_flags & 4) {
            wrestler_set_anim(w, 12658, 1);
            w->state_step = 5;
        } else if (o->state_flags & 2) {
            wrestler_set_anim(w, move_anim_id(w, 0), 1);
            wrestler_pair_set_state_move(w, 95, o, 96);
        } else if (recover_tick(w, ctx->pressed)) {
            if (ctx->stick_pushed) {
                w->escape = 0;
            } else if (w->role_flags & role_flags::RingsideAlly) {
                o->state_flags |= 1;
            } else {
                o->state_flags |= 2;
                wrestler_start_move(w, ctx->slot, 168);
            }
        }
        return;
    case 3:
    case 5:
    case 6:
        state_bounds(w, o, nullptr, 0);
        move_event(ctx, 0);
        return;
    case 4:
        keep_in_bounds_self(w, 2.0f, 0, 2);
        move_event(ctx, 31232);
        return;
    default:
        return;
    }
}

// N64 0x8011C9CC: dragging someone out by the wall: 12040 while the other is slid into place hold_dist in front, facing
// back; then pulling them along (12042), both stepped 9 along the wall's normal for 10 frames, into the next area.
void state_D0_drag(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, 12040, 2);
        w->hold_dist = dist_to(&w->pos, &o->pos);
        pair_scripted_place(w, o);
        w->state_step++;
        [[fallthrough]];
    case 1: {
        if (pair_slide_step(w, nullptr))
            w->state_step++;
        o->facing = angle_add(w->facing, 2048);
        Vec3 offset = {0.0f, 0.0f, w->hold_dist}, at, correction;
        point_at_offset(&w->pos, &offset, w->facing, &at);
        at.y = o->pos.y;
        vec_sub(&o->pos, &at, &correction);
        wrestler_translate(o, &correction);
        return;
    }
    case 2:
        if (w->anim_frames_left < 2) {
            w->step_vec.x = -mem_f32(w->zone_info + 0x18);
            w->step_vec.y = -mem_f32(w->zone_info + 0x1C);
            w->step_vec.z = -mem_f32(w->zone_info + 0x20);
            vec_scale(&w->step_vec, 9.0f, &w->step_vec);
            o->step_vec = w->step_vec;
            w->aux_timer = 10;
            w->state_step++;
        }
        return;
    case 3:
        wrestler_set_anim(w, 12042, 1);
        wrestler_translate(w, &w->step_vec);
        wrestler_translate(o, &w->step_vec);
        w->aux_timer = (u16)(w->aux_timer - 1);
        if (w->aux_timer == 0)
            area_change(w, o);
        return;
    default:
        return;
    }
}

// N64 0x80129B10: where a carrying walk heads, and its angle.
// - Moves without 0x1000: to the side ahead.
// - Moves with 0x1000 walk to a corner: the one ahead, turned by 0x20000, past corners another wrestler blocks
//   (slumped there, whipped, or running with run_flags 0x08).
static s32 move_walk_target(Wrestler *a, Wrestler *b) {
    u32 flags = mem_u32(a->move + 0x20);
    if (!(flags & 0x1000)) {
        s32 side = side_point(&a->pos, a->facing, nullptr);
        a->dir = (s16)((flags & 0x20000) ? (side + 2) & 3 : side);
        return mem_s32(A_SIDE_ANGLES + 4u * (u32)side);
    }
    auto corner = [](s32 i) {
        u32 addr = A_RING_CORNERS + 12u * (u32)i;
        return Vec3{mem_f32(addr), mem_f32(addr + 4), mem_f32(addr + 8)};
    };
    if (a->anim_id == 16847) {
        s32 corner_id = (a->ring_zone - 1) & 3;
        a->state_flags |= 0x40;
        a->dir = (s16)corner_id;
        b->dir = (s16)corner_id;
        Vec3 corner_pos = corner(corner_id);
        return angle_to(&a->point_120, &corner_pos);
    }
    u8 blocked = 0;
    for (s32 i = 0; i < 4; i++) {
        const Wrestler *other = &g_wrestlers[i];
        if (i == a->slot || i == b->slot || other->roster_id == -1)
            continue;
        if (other->state == state::SlumpedInCorner)
            blocked |= (u8)(1 << other->dir);
        if (!(other->location & location::InRing))
            continue;
        if (other->state == state::IrishWhipRunner && (other->run_flags & run_flags::ToCorner))
            blocked |= (u8)(1 << other->dir);
        if ((other->action_flags & action_flags::Running) && (other->run_flags & run_flags::Whipped) && (other->run_flags & run_flags::ToCorner))
            blocked |= (u8)(1 << other->dir);
    }
    s32 best = 2048, corner_id = 0;
    for (s32 i = 0; i < 4; i++) {
        s32 diff = abs_i(angle_diff(mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)i), a->facing));
        if (best >= diff) {
            best = diff;
            corner_id = i;
        }
    }
    if (flags & 0x20000)
        corner_id = (corner_id + 2) & 3;
    if ((blocked >> corner_id) & 1) {
        corner_id = (corner_id + 1) & 3;
        if ((blocked >> corner_id) & 1) {
            corner_id = (corner_id - 2) & 3;
            if ((blocked >> corner_id) & 1)
                corner_id = (corner_id - 1) & 3;
        }
    }
    a->dir = (s16)corner_id;
    b->dir = (s16)corner_id;
    Vec3 corner_pos = corner(corner_id);
    s32 angle = angle_to(&a->point_120, &corner_pos);
    if (flags & 0x20000)
        angle = angle_add(angle, 2048);
    return angle;
}

// N64 0x80129E30: one step of the carrying walk, both moved: at the corner or along the side
// (speed class 8 with 0x10000).
static void move_walk_step(Wrestler *a, Wrestler *b) {
    u32 flags = mem_u32(a->move + 0x20);
    f32 speed = walk_speed(a, (flags & 0x10000) ? 8 : 2);
    s32 angle;
    if (flags & 0x1000) {
        u32 corner = A_RING_CORNERS + 12u * (u32)(s32)a->dir;
        Vec3 corner_pos = {mem_f32(corner), mem_f32(corner + 4), mem_f32(corner + 8)};
        angle = angle_to(&a->point_120, &corner_pos);
    } else {
        angle = mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)a->dir);
    }
    Vec3 step;
    vec_from_angle(angle, speed, &step);
    wrestler_translate(a, &step);
    wrestler_translate(b, &step);
}

// N64 0x80129128: a move's follow-up with a walk, attacker.
// - First it turns to the walk's way while the anim runs with the other held in front; a reversal at the
//   player's frame 0x10 goes to 0x56.
// - Then walking (the next move by the table 0x800A5720), until the corner or a wall sets state_flags 0x01.
// - Then the end anim.
void state_59_move_walk_attacker(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    u32 hold = 0x801592F0 + 24u * (u32)ctx->slot;
    auto hold_vec = [&] { return Vec3{mem_f32(hold), mem_f32(hold + 4), mem_f32(hold + 8)}; };
    auto place_other = [&](s32 angle) {
        Vec3 offset = hold_vec(), at, delta;
        point_at_offset(&w->pos, &offset, angle, &at);
        at.y = o->pos.y;
        vec_sub(&o->pos, &at, &delta);
        wrestler_translate(o, &delta);
    };
    w->action_flags |= action_flags::Busy;
    w->pose_flags |= pose_flags::InMove;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, move_anim_id(w, 0), 2);
        mem_w32(hold, 0);
        mem_w32(hold + 4, 0);
        mem_wf32(hold + 8, dist_to(&w->pos, &o->pos));
        mem_w32(hold + 0x10, (u32)move_walk_target(w, o));
        w->turn_step = NM_DIV(angle_diff(mem_s32(hold + 0x10), w->facing), w->anim_frames_left);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (!(w->state_flags & 0x40)) {
            keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
            w->facing = angle_add(w->facing, w->turn_step);
            o->facing = angle_add(w->facing, 2048);
            place_other(w->facing);
        }
        if (w->anim_frame == w->anim_player.reversal_frame && (o->reversal_flags & reversal_flags::MoveReversal)) {
            wrestler_set_anim(w, move_anim_id(o, 1), 1);
            wrestler_set_state(w, state::MoveDefender);
            w->state_flags |= 8;
            w->pair_other = ctx->slot_a;
        } else if (w->anim_frames_left <= 0) {
            hit_move_copy(w, o);
            apply_damage(w, o);
            s32 slot = (s8)w->move_slot;
            wrestler_start_move(w, slot, mem_u8(A_MOVE_FOLLOWUP + 548u * (u32)slot + (u32)(s32)w->move_num) + 292);
            wrestler_set_anim(w, move_anim_id(w, 0), 3);
            w->state_step++;
        }
        return;
    case 2: {
        f32 segment[9];
        segment_distance(&w->pos, &o->pos, segment);
        mem_w32(hold, 0);
        mem_w32(hold + 4, 0);
        mem_wf32(hold + 8, segment[4]);
        mem_w32(hold + 0x10, (u32)angle_diff((s32)segment[7], w->facing));
        move_walk_step(w, o);
        w->state_step++;
        return;
    }
    case 3: {
        if (w->anim_frames_left <= 0)
            wrestler_restart_anim(w, move_anim_id(w, 0), 0);
        u32 flags = mem_u32(w->move + 0x20);
        if ((flags & 0x1000) && !(w->state_flags & 0x40)) {
            u32 corner = A_RING_CORNERS + 12u * (u32)(s32)w->dir;
            Vec3 corner_pos = {mem_f32(corner), mem_f32(corner + 4), mem_f32(corner + 8)};
            s32 corner_angle = angle_to(&w->point_120, &corner_pos);
            if (flags & 0x20000)
                corner_angle = angle_add(corner_angle, 2048);
            wrestler_turn_toward(w, corner_angle, 22, 0);
            o->facing = angle_add(w->facing, 2048);
            place_other(angle_add(w->facing, mem_s32(hold + 0x10)));
        }
        move_walk_step(w, o);
        if (flags & 0x1000) {
            if (!(flags & 0x40000)) {
                s32 nearest = nearest_corner(&w->point_120, 1);
                if (nearest != ring_corner::None && nearest == w->dir)
                    w->state_flags |= 1;
            }
            if (!(w->state_flags & 0x40))
                keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        } else {
            u16 blocked_dirs = keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
            if (blocked_dirs && (mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)w->dir) & blocked_dirs))
                w->state_flags |= 1;
        }
        if (w->state_flags & 1) {
            w->state_flags |= 2;
            wrestler_set_anim(w, move_anim_id(w, 2), 3);
            w->state_step++;
        }
        return;
    }
    case 4:
        if (w->anim_player.object_kind != 1 && !(w->state_flags & 0x40))
            state_bounds(w, o, nullptr, 0);
        move_event(ctx, 0);
        return;
    default:
        return;
    }
}

// N64 0x801297E0: its receiver: the attacker's animations; state_flags 0x08 from the attacker hands over as a move of
// its own (0x55); the end by 0x02.
void state_5A_move_follow_up_defender(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    Wrestler *o = ctx->rec_a;
    w->action_flags |= action_flags::Busy;
    w->pose_flags |= pose_flags::InMove;
    switch (w->state_step) {
    case 0:
        wrestler_set_anim(w, move_anim_id(o, 1), 2);
        w->state_step++;
        [[fallthrough]];
    case 1:
        if (!(o->state_flags & 0x40))
            keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        if (o->state_flags & 8) {
            wrestler_unpair(o);
            w->update_flags |= update_flags::PairLeader;
            w->pair_slot = ctx->slot_a;
            wrestler_set_anim(w, move_anim_id(w, 0), 1);
            wrestler_set_state(w, state::MoveAttacker);
            return;
        }
        if (w->anim_frames_left <= 0) {
            wrestler_restart_anim(w, move_anim_id(o, 1), 3);
            w->state_step++;
        }
        return;
    case 2: {
        if (w->anim_frames_left <= 0)
            wrestler_restart_anim(w, move_anim_id(o, 1), 0);
        u32 flags = mem_u32(o->move + 0x20);
        if (flags & 0x1000) {
            if (flags & 0x40000) {
                const Vec3 *point = (const Vec3 *)((const u8 *)w + 0x114 + 12 * mem_s8(o->move + 0x10));
                s32 nearest = nearest_corner(point, 1);
                if (nearest != ring_corner::None && nearest == w->dir)
                    o->state_flags |= 1;
            }
            if (!(o->state_flags & 0x40))
                keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
        } else {
            u16 blocked_dirs = keep_in_bounds_pair(w, o, nullptr, 1.0f, 2);
            if (blocked_dirs && (flags & 0x40000) && (mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)o->dir) & blocked_dirs))
                o->state_flags |= 1;
        }
        if (o->state_flags & 2) {
            wrestler_set_anim(w, move_anim_id(o, 3), 3);
            w->state_step++;
        }
        return;
    }
    case 3:
        if (w->anim_player.object_kind != 1 && !(o->state_flags & 0x40))
            state_bounds(w, o, nullptr, 0);
        move_event(ctx, 0x7A00);
        return;
    default:
        return;
    }
}

// N64 0x8012C9F4: keep_in_bounds with a point: (w, other, other2, scale, no until, no pts3, pt, mask 0, joints,
// apply 1). Its one caller is double_team_slide (0x8012A308, jal at 0x8012A374).
u16 keep_in_bounds_with_point(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, Vec3 *pt, u32 joints) {
    return keep_in_bounds(w, other, other2, scale, nullptr, nullptr, pt, 0, joints, 1);
}

}  // namespace nm
