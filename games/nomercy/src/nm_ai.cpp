// The CPU opponent: its per-frame update (ai_update), perception, the situation classes and the
// mode bookkeeping. The modes themselves (g_ai_modes, 145 entries) and the deciders are not
// decompiled yet: ai_mode_run names the mode it would run. Read from the code and asm (2026-11-03),
// not trace-checked. See games/nomercy/docs/ai.md.
#include "nm_funcs.h"
#include <cstdio>
#include <cstring>

namespace nm {

namespace {

// The AI block (g_ai_blocks 0x801596C0, struct AiBlock per slot).
enum : u32 {
    AI_MODE = offsetof(AiBlock, mode),  // s32: the mode (index into g_ai_modes)
    AI_STEP = offsetof(AiBlock, step),  // s32: the mode's step
    AI_SUB_STEP = offsetof(AiBlock, sub_step),  // s32: the step within a step; zeroed with AI_STEP
    AI_HELD = offsetof(AiBlock, held),  // u16: buttons held this frame (copied into the slot's input)
    AI_PRESSED = offsetof(AiBlock, pressed),  // u16: buttons pressed this frame
    AI_STICK_X = offsetof(AiBlock, stick_x),  // s8: the control stick
    AI_STICK_Y = offsetof(AiBlock, stick_y),  // s8
    AI_LEVEL = offsetof(AiBlock, level),  // s32: CPU level
    AI_MODE_TIMER = offsetof(AiBlock, mode_timer),  // s32: a mode's own timer
    AI_SKILL = offsetof(AiBlock, skill),  // s32: skill 10-990 (ai_perceive's accuracy)
    AI_SIT_SELF = offsetof(AiBlock, sit_self),  // s32: its own situation (ai_situation)
    AI_REGIONS = offsetof(AiBlock, regions),  // f32[5]: its own body regions, perceived
    AI_HEALTH = offsetof(AiBlock, health),  // s16: its own health, perceived
    AI_SPIRIT = offsetof(AiBlock, spirit),  // s16: its own spirit, perceived
    AI_QUAD_SELF = offsetof(AiBlock, quad_self),  // s16: its own ring quarter (ring_quadrant)
    AI_ZONE_SELF = offsetof(AiBlock, zone_self),  // s16: its own ring zone (ring_zone_of)
    AI_LAST_STATE = offsetof(AiBlock, last_state),  // s16: its own state last seen by ai_choose_mode's focus count
    AI_SIT_OPP = offsetof(AiBlock, sit_opp),  // s32: the opponent's situation
    AI_OPP_HEALTH = offsetof(AiBlock, opp_health),  // s16: the opponent's health, perceived
    AI_OPP_SPIRIT = offsetof(AiBlock, opp_spirit),  // s16: the opponent's spirit, perceived
    AI_OPP_DOWN = offsetof(AiBlock, opp_down),  // s16: how long the opponent will stay down, perceived
    AI_QUAD_OPP = offsetof(AiBlock, quad_opp),  // s16: the opponent's ring quarter
    AI_ZONE_OPP = offsetof(AiBlock, zone_opp),  // s16: the opponent's ring zone
    AI_OPP_STATE = offsetof(AiBlock, opp_state),  // s16: the opponent's state when the mode was set
    AI_FOCUS_COUNT = offsetof(AiBlock, focus_count),  // s16: hurt states left before a following wrestler re-focuses (0-7)
    AI_APRON_TIME = offsetof(AiBlock, apron_time),  // s32: frames the legal man has been on the apron
    AI_RUN_TIME = offsetof(AiBlock, run_time),  // s16: frames running without a target
    AI_DIST_P = offsetof(AiBlock, dist_p),  // f32: the distance to the opponent, perceived
    AI_ANGLE = offsetof(AiBlock, angle),  // s32: the angle to the opponent (point_120 to point_120)
    AI_DIST = offsetof(AiBlock, dist),  // f32: the distance to the opponent
    AI_CORNERS = offsetof(AiBlock, corners),  // f32[4]: distances to the four ring corners
    AI_BODY_DIST = offsetof(AiBlock, body_dist),  // f32: the distance to the opponent's body (as if lying) + 90
    AI_FLAGS = offsetof(AiBlock, flags),  // u8: mode flags (AiBlock.flags has the bits)
    AI_WHERE = offsetof(AiBlock, where),  // u16: the where-class, both wrestlers' places (bits below; 0x1E00 kept)
    AI_MOVESET = offsetof(AiBlock, moveset),  // u32: the slot's move set (g_movesets 0x800AA090 + 19728 x slot)
    AI_REACHES = offsetof(AiBlock, reaches),  // u32: the slot's 136-byte block at 0x8016B350
    AI_HEIGHT_DIFF = offsetof(AiBlock, height_diff),  // f32: |self.point_120.y - opponent.point_120.y|, perceived
    AI_TARGET_BITS = offsetof(AiBlock, target_bits),  // u16: how its finisher is done (ai_finisher_class)
    AI_MODE_VALUE = offsetof(AiBlock, mode_value),  // s32: a mode's own number (a side, a d-pad mask, walking round a wall)
    AI_MODE_DIST = offsetof(AiBlock, mode_dist),  // f32: a mode's own float (a move's reach, a frame count)
    AI_TAG_SPOT = offsetof(AiBlock, tag_spot),  // Vec3: where to walk to for the tag (mode 118)
};

enum : u32 {
    A_AI_WRESTLERS = 0x8016B8EC,   // Wrestler *: g_wrestlers
    A_AI_TABLES_B = 0x801452AC,    // the list used unless trait +39 is 2
    A_AI_STUCK_MODE = 0x801452C4,  // s16[4]: the mode the stuck-mode watchdog last saw
    A_AI_STUCK_TIME = 0x801452CC,  // s16[4]: frames it has been running
};

// The ten personality bytes of the attribute record copied each frame (trait levels the
// deciders index chance arrays with; ai.md "Personality traits").
struct TraitCopy {
    u32 attr_off;
    u32 global;
};
const TraitCopy kTraits[10] = {
    {25, 0x80159624}, {26, 0x80159510}, {30, A_AI_TRAIT_30}, {31, A_AI_TRAIT_31}, {34, 0x80159980},
    {35, A_AI_TRAIT_35}, {36, A_AI_TRAIT_36}, {37, 0x8016B93C}, {38, A_AI_TRAIT_38}, {39, A_AI_TRAIT_39},
};

Wrestler *g_ai_self;
Wrestler *g_ai_opp;
u32 g_ai_blk;  // N64 address of the CPU's AI block

u32 blk(u32 off) { return g_ai_blk + off; }

}  // namespace

namespace {
// ---- forward declarations (functions defined further down) ----
void ai_set_mode_b(s32 mode);
void ai_try_running_attack(s32 kind);
u16 ai_dir8_to_target();
s32 ai_chance_by_opp_health();
s32 ai_faced_by(const Wrestler *a, const Wrestler *b);
void ai_decide_engage_chance();
s32 ai_trait_s16(u32 off, s32 trait);
f32 ai_trait_f32(u32 off, s32 trait);
bool ai_losing_boost();
void ai_decide_close();
void ai_decide_opponent_focused();
void ai_decide_far();
void ai_decide_far_b();
void ai_decide_close_b();
s32 ai_decide_at_distance();
s32 ai_try_corner_climb();
s32 ai_list_pick_c(s32 slot);
s32 ai_list_pick_d(s32 slot);
s32 ai_finisher_check();
s32 ai_decide_finisher();
void ai_decide_move_list();
s32 ai_decide_vs_down_b();
void ai_decide_vs_opponent_down();
s32 ai_list_pick_a(s32 slot);
s32 ai_list_pick_b(s32 slot);
s32 ai_try_pick_up();
void ai_decide_vs_lying_b();
s32 ai_decide_vs_lying_c();
void ai_decide_vs_lying();
s32 ai_focus_switch_check();
s32 ai_tag_help_check();
s32 ai_tag_reach_check();
s32 ai_tag_reach();
s32 ai_tag_extra();
s32 ai_decide_tag();
s32 ai_wants_tag_out(const Wrestler *w);
s32 ai_vs_runner_armed();
s32 ai_decide_vs_carried();
void ai_decide_wait_or_engage();
void ai_decide_in_ring_main();
s32 ai_trait_flag2();
s32 ai_apron_walk();
void ai_decide_apron_side();
void ai_decide_apron_vs_ring();
void ai_decide_apron_vs_apron();
s32 ai_decide_apron_jump();
void ai_decide_apron_vs_floor();
s32 ai_decide_floor_timeout();
s32 ai_decide_floor_b();
void ai_decide_floor();
s32 ai_list_filter(s32 count, s32 *fav, s32 *rest, u32 list);
s32 ai_decide_ring_edge(s32 kind);
s32 ai_list_pick_floor(s32 slot, u32 count_at, u32 list, s32 fav_chance, s32 climb_move);
s32 ai_list_pick_floor_a(s32 slot);
s32 ai_list_pick_floor_b(s32 slot);
void ai_decide_ring_vs_floor();
void ai_decide_floor_vs_ring();
s32 ai_decide_change_area();
s32 zone_is_turnbuckle_a(const Wrestler *w);
s32 zone_is_turnbuckle_b(const Wrestler *w);
void ai_decide_vs_cage_wall();
void ai_decide_cage_wall_vs_ring();
void ai_decide_both_cage_wall();
void ai_decide_both_raised();
void ai_decide_self_raised();
void ai_decide_opponent_raised();
s32 ai_ladder_climbers();
void ai_think();
void ai_decide_backstage();
void ai_set_mode_arg(s32 mode, s16 arg);
s32 ai_third_party_active();
f32 ai_side_distance(s32 side, const Vec3 *p);
s32 ai_side_target(s32 *out);
s32 ai_line_up(s32 *out);
s32 ai_try_ground_move(s32 kind);
s32 ai_try_run_at_dazed_opponent();
s32 ai_try_line_up_on_lying_opponent();
s32 ai_finisher_kind();
s32 ai_decide_vs_down_far(s32 slot);
s32 ai_decide_vs_down_near(s32 slot);
s32 ai_tag_position(u16 loc, s32 quad, s32 zone);
s32 ai_partner_busy();
s32 ai_partner_distance();
s32 ai_meet_runner_mode(s32 kind);
s32 ai_run_strike_dir();
s32 ai_block_timer();
s32 nearest_segment_along(const Wrestler *w, const Vec3 *move, f32 *dist, s32 *seg);
s32 ai_arena_target();
void ai_others_dirs(s32 out[2]);
s32 ai_advantage(s32 kind);
s32 ai_chance_by_advantage();
s32 ai_lockup_free_dir();
s32 ai_lockup_dir_move();
s32 ai_lockup_ropes();
s32 ai_lockup_finisher();
s32 ai_lockup_rear_hold_check();
s32 ai_lockup_carry_check();
s32 ai_lockup_special();
void ai_mode_22_strike();
s32 ai_evade_timer();
void ai_mode_42_evade_grapple();
void ai_mode_55_wait_long();
void ai_mode_105_running();
// ---- end of forward declarations ----
}  // namespace

namespace {

}  // namespace

// N64 0x800FD6DC: the CPU's noisy reading of a value: the error e = value x (1 - skill / 1000),
// at most value x cap; the result value + e x r / 1000 - e / 2 for a random r (rand_pool_next),
// not below 0. A skill-1000 CPU reads exactly. Doubles where the original converts.
f32 ai_perceive(f32 value, f32 cap) {
    f32 error = value * (f32)(1.0 - (f64)mem_s32(blk(AI_SKILL)) * 0.001);
    f32 max_error = value * cap;
    if (max_error < error)
        error = max_error;
    s32 roll = rand_pool_next();
    f64 error_double = (f64)error;
    f32 result = (f32)((f64)value + error_double * 0.001 * (f64)roll - error_double * 0.5);
    if ((f64)result < 0.0)
        result = 0.0f;
    return result;
}

// N64 0x800FD128: which quarter of the ring a wrestler's point_120 is in: x > 0: 0 (z > 0) or 1;
// x <= 0: 3 (z > 0) or 2.
s32 ring_quadrant(const Wrestler *w) {
    if (w->point_120.x > 0.0f)
        return w->point_120.z <= 0.0f ? ring_corner::NearRight : ring_corner::FarRight;
    return w->point_120.z > 0.0f ? ring_corner::FarLeft : ring_corner::NearLeft;
}

// N64 0x800FCEB4: sets the CPU's mode: step and timer 0, the opponent's state noted, mode flags
// 0x03 cleared and 0x01 set.
void ai_set_mode(s32 mode) {
    mem_w32(blk(AI_MODE), (u32)mode);
    mem_w32(blk(AI_STEP), 0);
    mem_w32(blk(AI_SUB_STEP), 0);
    mem_w8(blk(AI_FLAGS), mem_u8(blk(AI_FLAGS)) & 0xFC);
    mem_w16(blk(AI_OPP_STATE), (u16)g_ai_opp->state);
    mem_w8(blk(AI_FLAGS), mem_u8(blk(AI_FLAGS)) | 1);
}

// N64 0x800FCF74: ai_set_mode when the mode differs.
void ai_set_mode_if_new(s32 mode) {
    if (mem_s32(blk(AI_MODE)) != mode)
        ai_set_mode(mode);
}

// N64 0x800F0DA4: the slot's last ten modes: a new non-zero mode is pushed in front.
void ai_mode_history_push(s32 slot) {
    u32 history = A_AI_MODE_HISTORY + 20u * (u32)slot;
    s32 mode = mem_s32(blk(AI_MODE));
    if (mode == ai_mode::Think || mode == mem_s16(history))
        return;
    for (s32 i = 9; i > 0; i--)
        mem_w16(history + 2u * (u32)i, mem_u16(history + 2u * (u32)(i - 1)));
    mem_w16(history, (u16)mode);
}

// N64 0x800F0D04: the time the CPU has spent on the floor (location 0x04) and not out of the fall,
// as minutes / seconds / frames bytes; cleared otherwise.
void ai_floor_timer(s32 slot) {
    u32 timer = A_AI_FLOOR_TIME + 3u * (u32)slot;
    if (!(g_ai_self->location & location::OnFloor) || (g_ai_self->end_flags & end_flags::Out)) {
        mem_w8(timer, 0);
        mem_w8(timer + 1, 0);
        mem_w8(timer + 2, 0);
        return;
    }
    mem_w8(timer + 2, (u8)(mem_u8(timer + 2) + 1));
    if (mem_s8(timer + 2) >= 30) {
        mem_w8(timer + 2, 0);
        mem_w8(timer + 1, (u8)(mem_u8(timer + 1) + 1));
    }
    if (mem_s8(timer + 1) >= 60) {
        mem_w8(timer + 1, 0);
        mem_w8(timer, (u8)(mem_u8(timer) + 1));
    }
}

// N64 0x800F0E78: how often `value` is among the first n (at most 16) entries of the slot's state
// history (0x8016B5A0); with mode 1 the count's sign bit (always 0), other modes 0.
s32 ai_history_count(s32 slot, s16 value, s32 n, s32 mode) {
    if (n >= 17)
        n = 16;
    s32 count = 0;
    for (s32 i = 0; i < n; i++)
        count += g_state_history[slot][i] == value;
    if (mode == 0)
        return count;
    return mode == 1 ? (s32)((u32)count >> 31) : 0;
}

// N64 0x800FD040: while the CPU has no mode, a weighted pick from a list of (threshold, mode,
// flags) u16 triples ended by -1: the first entry whose threshold reaches a random 0-999, or the
// terminator's mode; the entry's flags byte goes into mode flags 0x03.
void ai_pick_mode_weighted_idle(u32 table) {
    if (mem_s32(blk(AI_MODE)) != ai_mode::Think)
        return;
    s32 roll = rand_pool_next();
    while (mem_s16(table) != -1 && mem_s16(table) < roll)
        table += 6;
    ai_set_mode(mem_s16(table + 2));
    mem_w8(blk(AI_FLAGS), (u8)((mem_u8(blk(AI_FLAGS)) & 0xFC) | mem_u8(table + 5)));
}

// N64 0x800FD188: the CPU's perceived values, then its where-class and mode flags.
// - Perceived (ai_perceive, with the cap): own health (0.1) and spirit (0.1), the opponent's health
//   (0.3) and spirit (0.2), the distance (0.2) and height difference (0.1), its own five regions
//   (0.1), and how long the opponent will stay down (its escape counter, 0.3, in states 0x18 / 0x31
//   / 0x32 / 0x34; 60 in the TKO check 0x2E; else 0).
// - The where-class (AI block +0x82, bits 0x1E00 kept):
//   - self in the ring: 0x01 opponent in the ring, 0x2000 on the cage wall (0x400), 0x02 on the
//     apron, else 0x04;
//   - self on the apron: 0x08 / 0x10 / 0x20 (ring / apron / else);
//   - on the floor: 0x40 / 0x80 (ring / apron);
//   - on the cage wall: 0x4000 / 0x8000 (ring / wall);
//   - any other pairing 0x100.
// - Mode flags: 0x10 when both have trait attrs +0x34 0x2000 (or only this one in finisher mode),
//   0x20 for an illegal man in a tag match, 0x40 under over-the-top elimination (type 0x4000 with
//   rule 0x400).
void ai_update_perception() {
    Wrestler *self = g_ai_self;
    Wrestler *o = g_ai_opp;
    mem_w16(blk(AI_HEALTH), (u16)(s32)ai_perceive((f32)self->health, 0.1f));
    mem_w16(blk(AI_OPP_HEALTH), (u16)(s32)ai_perceive((f32)o->health, 0.3f));
    mem_w16(blk(AI_SPIRIT), (u16)(s32)ai_perceive((f32)self->spirit, 0.1f));
    mem_w16(blk(AI_OPP_SPIRIT), (u16)(s32)ai_perceive((f32)o->spirit, 0.2f));
    mem_wf32(blk(AI_DIST_P), ai_perceive(mem_f32(blk(AI_DIST)), 0.2f));
    mem_wf32(blk(AI_HEIGHT_DIFF), ai_perceive(mem_f32(blk(AI_HEIGHT_DIFF)), 0.1f));
    for (s32 k = 0; k < 5; k++)
        mem_wf32(blk(AI_REGIONS) + 4u * (u32)k, ai_perceive(self->region[k], 0.1f));
    switch (o->state) {
    case state::SlumpedInCorner:
    case state::LyingDown:
    case state::Dazed:
    case state::HeldUpsideDown:
        mem_w16(blk(AI_OPP_DOWN), (u16)(s32)ai_perceive((f32)o->escape, 0.3f));
        break;
    case state::TechnicalKnockoutStagger:
        mem_w16(blk(AI_OPP_DOWN), 60);
        break;
    default:
        mem_w16(blk(AI_OPP_DOWN), 0);
        break;
    }
    mem_w16(blk(AI_WHERE), mem_u16(blk(AI_WHERE)) & 0x1E00);
    u16 self_loc = self->location, opp_loc = o->location;
    u16 where = 0x100;
    if (self_loc & location::InRing) {
        if (opp_loc & location::InRing)
            where = 0x01;
        else if (opp_loc & location::CageWall)
            where = 0x2000;
        else
            where = (opp_loc & location::OnApron) ? 0x02 : 0x04;
    } else if (self_loc & location::OnApron) {
        if (opp_loc & location::InRing)
            where = 0x08;
        else
            where = (opp_loc & location::OnApron) ? 0x10 : 0x20;
    } else if (self_loc & location::OnFloor) {
        if (opp_loc & location::InRing)
            where = 0x40;
        else if (opp_loc & location::OnApron)
            where = 0x80;
    } else if (self_loc & location::CageWall) {
        if (opp_loc & location::InRing)
            where = 0x4000;
        else if (opp_loc & location::CageWall)
            where = 0x8000;
    }
    mem_w8(blk(AI_FLAGS), mem_u8(blk(AI_FLAGS)) & ~0x10);
    mem_w16(blk(AI_WHERE), mem_u16(blk(AI_WHERE)) | where);
    u8 trait_flag = 0;
    if (mem_u32(self->attrs + offsetof(WrestlerAttrs, traits)) & trait::IrishWhip) {
        trait_flag = (u8)((self->meter_flags << 2) & 0x10);
        if (mem_u32(o->attrs + offsetof(WrestlerAttrs, traits)) & trait::IrishWhip)
            trait_flag = 0x10;
    }
    mem_w8(blk(AI_FLAGS), mem_u8(blk(AI_FLAGS)) | trait_flag);
    mem_w8(blk(AI_FLAGS), mem_u8(blk(AI_FLAGS)) & ~0x20);
    if ((g_match_type & match_type::Tag) && !(g_match_rules & match_rules::NoTag) && !(self->role_flags & role_flags::Legal))
        mem_w8(blk(AI_FLAGS), mem_u8(blk(AI_FLAGS)) | 0x20);
    mem_w8(blk(AI_FLAGS), mem_u8(blk(AI_FLAGS)) & ~0x40);
    if ((g_match_type & match_type::Elimination) && (g_match_rules & match_rules::OverTheTop))
        mem_w8(blk(AI_FLAGS), mem_u8(blk(AI_FLAGS)) | 0x40);
}

// N64 0x800FCBB0: a wrestler's situation class for the CPU (ai.toml AiSituation) from its state,
// step and flags; state 0x30 keeps `prev`, other unlisted states give 0. misc_flags 0x20 makes it 22
// and 0x40 23 (checked last). `self` is the CPU (a strike or grapple attempt by itself reads as
// its own action from the first step).
s32 ai_situation(const Wrestler *w, const Wrestler *self, s32 prev) {
    s32 sit = (w->state == state::SettleAfterAnimation) ? prev : 0;
    switch (w->state) {
    case state::Standing: case state::ApronCornerWalk: case state::CarryAttacker:
        sit = 1;
        break;
    case state::Running: case state::RunnerHopOver:
        if (!(w->run_flags & run_flags::Whipped))
            sit = 2;
        else if (w->slot == self->slot || !(w->run_flags & run_flags::ToCorner))
            sit = 3;
        else
            sit = (w->run_flags & run_flags::StrongWhip) ? 31 : 30;
        break;
    case state::RunningRopeRebound:
        sit = (w->run_flags & run_flags::Whipped) ? 3 : 4;
        break;
    case state::RunningRButtonMove:
        sit = 5;
        break;
    case state::RunningShoulderBlock: case state::RunningWeaponStrike: case state::CornerReboundStrike: case state::ApronStrikeIntoRing: case state::ApronStrikeDownToFloor: case state::ApronStrikeAlongApron: case state::StrongStrike: case state::StrikeAtRunner:
    case state::GetUpAttack: case state::WeaponSwingLight: case state::WeaponSwingHard: case state::BreakUpPinOrHold: case state::RunningBreakUpPinOrHold: case state::StrikeAtOpponentSlumpedInCorner: case state::StrikeAtOpponentHeldUpsideDown: case state::LadderTopStrike:
        sit = 8;
        break;
    case state::ApronDodge: case state::Blocking: case state::BlockHit: case state::GrappleEvade:
        sit = 14;
        break;
    case state::TurnbucklePerch:
        if (w->act_flags & (act_flags::Climbing | act_flags::Perched | act_flags::Taunting))
            sit = 25;
        break;
    case state::IrishWhipAttacker: sit = 28; break;
    case state::IrishWhipRunner: sit = 29; break;
    case state::RopesLockupPushFromRingAttacker: case state::RopesLockupPushFromApronAttacker: sit = 32; break;
    case state::RopesLockupPushFromRingDefender: case state::RopesLockupPushFromApronDefender: sit = 33; break;
    case state::RunIntoWall: case state::RunKnockoutFall: case state::KnockedDown: sit = 46; break;
    case state::SlumpedInCorner: case state::HeldUpsideDown: sit = 20; break;
    case state::Taunt: case state::CornerTaunt: sit = 43; break;
    case state::DuckingRunner: sit = 58; break;
    case state::Strike:
        if (w->slot == self->slot || w->state_step >= 2)
            sit = 8;
        break;
    case state::WeaponGroundAttack: case state::BareHandedGroundAttack: sit = 9; break;
    case state::TechnicalKnockoutStagger: case state::PinDefender: case state::GroundGrappleDefender: case state::GroundHoldDefender: case state::PinFromMoveDefender: case 0x53: case 0x54: sit = 7; break;
    case state::LyingDown:
        // Lying: steps 0-3 (the fall and the count) 15, steps 4-6 19, later steps 0.
        if (w->state_step < 4)
            sit = 15;
        else if ((u32)(w->state_step - 4) < 3)
            sit = 19;
        break;
    case state::Dazed: sit = 16; break;
    case state::OffBalance: case state::GrappleDeflectDefender: sit = 18; break;
    case state::KnockedBack: sit = 17; break;
    case state::FlipDownedOpponentAttacker: sit = 53; break;
    case state::PickUpDownedOpponentAttacker: sit = 54; break;
    case state::CornerPlaceOnTopAttacker: sit = 21; break;
    case state::CoverFromStanding: case state::PinAttacker: case state::PinFromMoveAttacker: sit = 56; break;
    case state::GroundGrappleAttacker: case state::GroundHoldAttacker: sit = 57; break;
    case state::CrouchAfterGetUp: sit = 47; break;
    case state::GetUp: sit = 24; break;
    case state::GrappleAttempt:
        if (w->slot == self->slot) {
            sit = 11;
        } else {
            switch (w->state_step) {
            case 0: case 1: case 2: case 3: sit = 1; break;  // grapple-attempt steps, not states
            case 4: case 7: case 8: sit = 11; break;
            case 5: sit = 17; break;
            default: break;
            }
        }
        break;
    case state::LockupAttacker: sit = 13; break;
    case state::LockupDefender:
        if (w->state_step == 2)
            sit = 6;
        break;
    case state::MoveAttacker: case state::ChainMoveAttacker: case state::CarryMoveAttacker: sit = 44; break;
    case state::MoveDefender: case state::ChainMoveDefender: case state::CarryMoveDefender: sit = 45; break;
    case state::MoveFollowUpDefender: case state::CatchRunnerDefender: sit = 12; break;
    case state::RunningGroundAttack: sit = 10; break;
    case state::HitWhileDown: sit = 15; break;
    case state::CaughtLegHolder: sit = 34; break;
    case state::CaughtLegHeld: sit = 35; break;
    case state::DropDown: case state::RunOffEdge: sit = 49; break;
    case state::ClimbOnto: case state::RunOntoRaisedPlace: sit = 48; break;
    case state::KnockedOverTopRope:
        if ((mem_u8(blk(AI_FLAGS)) & 0x40) && (w->location & location::OnApron))
            sit = 41;
        break;
    case state::RunningMoveOffTheSide: case state::RopeTaunt: case state::ApronDiveMove271: case state::ApronDiveMove272: case state::ApronToRingMove: case state::RunningFlyingMove: sit = 26; break;
    case state::RopesAerial: case state::AerialAttackAtDownedOpponent: sit = 27; break;
    case state::TurnbuckleDiveMoves256And257: case state::TurnbuckleDiveMoves263And264: case state::TurnbuckleDiveMoves261And262: case state::TurnbuckleDiveMove279: case state::TurnbuckleDiveMove280: sit = 25; break;
    case state::RearHoldAttacker: sit = 39; break;
    case state::RearHoldDefender: sit = 40; break;
    case state::CarryDefender: sit = 38; break;
    case state::CrowdWeaponGrab: sit = 50; break;
    case state::SpinDazedOpponentAttacker: sit = 51; break;
    case state::LeapOverDownedOpponent: case state::RunningLeapOverDownedOpponent: sit = 42; break;
    case state::RunIn: sit = 52; break;
    case state::RunToSidePoint: sit = 55; break;
    case state::CageTopClimbOver: sit = 60; break;
    case state::CageHang: sit = 59; break;
    case state::CageShake: sit = 61; break;
    default:
        break;
    }
    if (w->misc_flags & misc_flags::KnockdownCue)
        sit = 22;
    if (w->misc_flags & misc_flags::CornerStumble)
        return 23;
    return sit;
}

// ---- the choice (mode 0) ----

namespace {

// The CPU's own copy of its point_120 and its opponent's (ai_update stores them).
Vec3 ai_self_point() {
    return {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT + 4), mem_f32(A_AI_SELF_POINT + 8)};
}
Vec3 ai_opp_point() {
    return {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT + 4), mem_f32(A_AI_OPP_POINT + 8)};
}

// Whether some other wrestler in play in a multi-wrestler line-up (role_flags 0x02) is also marked
// entrant_flags 0x02: the loop ai_choose_mode runs twice; 1 when none is.
bool ai_no_other_marked() {
    for (s32 i = 0; i < 4; i++) {
        const Wrestler *o = &g_wrestlers[i];
        if (i == g_ai_self->slot || o->roster_id == -1 || !(o->role_flags & role_flags::RunIn))
            continue;
        if (o->entrant_flags & entrant_flags::FreshRunIn)
            return false;
    }
    return true;
}

// The skill a chance roll against a wrestler uses: the full skill when the opponent is down (its
// situation 15, 16 or 19), else half.
s32 ai_skill_vs_down() {
    s32 sit = mem_s32(blk(AI_SIT_OPP));
    s32 skill = mem_s32(blk(AI_SKILL));
    return (sit >= 15 && (sit < 17 || sit == 19)) ? skill : skill / 2;
}

// The slot of the CPU's teammate for the double-team checks: in a one-on-one match (type 0x1000) slot ^ 2,
// in tag (0x2000) the partner; slot 0 otherwise.
s32 ai_teammate_slot() {
    s32 mate_slot = 0;
    if (g_match_type & match_type::Singles)
        mate_slot = (s16)(g_ai_self->slot ^ 2);
    if (g_match_type & match_type::Tag)
        mate_slot = g_wrestlers[g_ai_self->partner].slot;
    return mate_slot;
}

}  // namespace

void ai_press_focus_switch();
void ai_pick_mode_weighted(u32 table);

namespace {

// The CPU holding a weapon fights with it by trait +38: 3 always, 2 only with both outside
// (where-class 0x100).
bool ai_armed_style() {
    if (!(g_ai_self->weapon_flags & weapon_flags::HoldingWeapon))
        return false;
    s8 style = mem_s8(kTraits[8].global);
    return style == 3 || (style == 2 && (mem_u16(blk(AI_WHERE)) & 0x100));
}

// The skill roll against an opponent attempting something (situation 8 striking or 11 grappling): a
// grapple attempt scales it by 1.2 when running or strong (grapple_flags 0x44), else 0.8. On success the
// close-quarters deciders: ai_decide_close for a grapple, ai_decide_opponent_focused for a strike.
bool ai_counter_roll() {
    s32 chance = mem_s32(blk(AI_SKILL));
    if (mem_s32(blk(AI_SIT_OPP)) == 11)
        chance = (s32)((f64)chance * ((g_ai_opp->grapple_flags & (grapple_flags::Strong | grapple_flags::Running)) ? 1.2 : 0.8));
    if (!chance_check(chance))
        return false;
    if (mem_s32(blk(AI_SIT_OPP)) == 11)
        ai_decide_close();
    else
        ai_decide_opponent_focused();
    return true;
}

}  // namespace

// N64 0x800F1EA4: the shared standing decision.
// - Near (perceived distance under 170), armed (trait +38, ai_armed_style):
//   - a busy opponent (in an action or hold, action_flags 0x01): mode 32;
//   - a skill roll: the opponent down (15) 48 when its body is nearer than it (+0x7C < +0x68) else
//     22, otherwise 70% mode 9 else 6;
//   - failing that a second roll 41 else 32.
// - Near, unarmed, by the opponent's situation:
//   - running (2): nothing;
//   - striking / grappling (8 / 11): the counter roll, else a skill roll for the list 0x801452F4 or
//     mode 41;
//   - down (15) ai_decide_vs_opponent_down; lying (16, 19, 22, 23) ai_decide_vs_lying; 17 ai_decide_far;
//     18 ai_decide_far_b; 24 ai_decide_close_b; 45 mode 32;
//   - anything else: the opponent on the apron the list 0x80145330, busy (action_flags 0x01) 32, else
//     ai_decide_engage_chance.
// - Far, the opponent busy (action_flags 0x01): a skill roll 48 else 32.
// - Far, armed: down (15) 48, a skill roll 10, else the list 0x80145318.
// - Far, unarmed, a skill roll by situation:
//   - 2: nothing; 8 / 11: the counter roll;
//   - 15 / 16 / 19: SPECIAL (meter_flags 0x02) 50, else in the ring ai_decide_vs_down_b or 48 (then on
//     to the last roll below);
//   - 17 / 22 / 23 ai_decide_far; 18 _far_b; 24 _close_b;
//   - otherwise the apron list 0x80145330 when the opponent is on the apron.
// - Last: a skill roll, the trait +37 chance (0x80145354) and 10% try a running attack
//   (ai_try_running_attack(1)); else the list 0x80145348 in a meter mode (meter_flags 0x06) or
//   0x80145318.
void ai_decide_standing() {
    const Wrestler *o = g_ai_opp;
    s32 skill = mem_s32(blk(AI_SKILL));
    if ((f64)mem_f32(blk(AI_DIST_P)) < 170.0) {
        if (ai_armed_style()) {
            if (o->action_flags & action_flags::Busy) {
                ai_set_mode(ai_mode::WaitAndWatch);
                return;
            }
            if (chance_check(skill)) {
                if (mem_s32(blk(AI_SIT_OPP)) == 15)
                    ai_set_mode(mem_f32(blk(AI_BODY_DIST)) < mem_f32(blk(AI_DIST)) ? ai_mode::WalkToDownedOpponent : ai_mode::StrikeDownedOpponent);
                else
                    ai_set_mode(chance_check(700) ? ai_mode::StrikeThenFollowUp : ai_mode::Strike);
                return;
            }
            ai_set_mode(chance_check(mem_s32(blk(AI_SKILL))) ? ai_mode::WalkTowardOpponent : ai_mode::WaitAndWatch);
            return;
        }
        switch (mem_s32(blk(AI_SIT_OPP))) {
        case 2:
            return;
        case 8:
        case 11:
            if (ai_counter_roll())
                return;
            if (chance_check(mem_s32(blk(AI_SKILL))))
                ai_pick_mode_weighted(0x801452F4);
            else
                ai_set_mode(ai_mode::WalkTowardOpponent);
            return;
        case 15: ai_decide_vs_opponent_down(); return;
        case 16: case 19: case 22: case 23: ai_decide_vs_lying(); return;
        case 17: ai_decide_far(); return;
        case 18: ai_decide_far_b(); return;
        case 24: ai_decide_close_b(); return;
        case 45: ai_set_mode(ai_mode::WaitAndWatch); return;
        default:
            if (mem_u16(blk(AI_WHERE)) & 2)
                ai_pick_mode_weighted(0x80145330);
            else if (o->action_flags & action_flags::Busy)
                ai_set_mode(ai_mode::WaitAndWatch);
            else
                ai_decide_engage_chance();
            return;
        }
    }
    if (o->action_flags & action_flags::Busy) {
        ai_set_mode(chance_check(skill) ? ai_mode::WalkToDownedOpponent : ai_mode::WaitAndWatch);
        return;
    }
    if (ai_armed_style()) {
        if (mem_s32(blk(AI_SIT_OPP)) == 15) {
            ai_set_mode(ai_mode::WalkToDownedOpponent);
            return;
        }
        if (chance_check(mem_s32(blk(AI_SKILL))))
            ai_set_mode(ai_mode::RunAndStrike);
        else
            ai_pick_mode_weighted(0x80145318);
        return;
    }
    if (chance_check(mem_s32(blk(AI_SKILL)))) {
        switch (mem_s32(blk(AI_SIT_OPP))) {
        case 2:
            return;
        case 8:
        case 11:
            if (ai_counter_roll())
                return;
            if (mem_u16(blk(AI_WHERE)) & 2) {
                ai_pick_mode_weighted(0x80145330);
                return;
            }
            break;
        case 15: case 16: case 19:
            if (g_ai_self->meter_flags & meter_flags::Special) {
                ai_set_mode(ai_mode::TauntForFinisherMode);
                return;
            }
            if ((g_ai_self->location & location::InRing) && ai_decide_vs_down_b())
                return;
            ai_set_mode(ai_mode::WalkToDownedOpponent);
            break;
        case 17: case 22: case 23: ai_decide_far(); return;
        case 18: ai_decide_far_b(); return;
        case 24: ai_decide_close_b(); return;
        default:
            if (mem_u16(blk(AI_WHERE)) & 2) {
                ai_pick_mode_weighted(0x80145330);
                return;
            }
            break;
        }
    }
    if (chance_check(mem_s32(blk(AI_SKILL))) &&
        chance_check(mem_s16(0x80145354 + 2u * (u32)(s32)mem_s8(kTraits[7].global))) && chance_check(100)) {
        ai_try_running_attack(1);
        return;
    }
    ai_pick_mode_weighted((g_ai_self->meter_flags & (meter_flags::Special | meter_flags::FinisherMode)) ? 0x80145348 : 0x80145318);
}


// N64 0x800F0E0C: 1 when `mode` is among the first n (at most 10) of the CPU's last ten modes
// (0x8014521C, ai_mode_history_push). Renamed 2026-11-03 from ai_move_listed: the list holds modes.
s32 ai_mode_recent(s32 mode, s32 n) {
    if (n >= 11)
        n = 10;
    u32 history = A_AI_MODE_HISTORY + 20u * (u32)g_ai_self->slot;
    for (s32 i = 0; i < n; i++)
        if (mem_s16(history + 2u * (u32)i) == mode)
            return 1;
    return 0;
}

// N64 0x800F1740: the decision with both in the ring (where-class 0x01), or the opponent on the apron
// (0x02). In order:
// - The tag deciders (ai_decide_tag; the tag-out wish: mode 61).
// - With the opponent on the apron: over-the-top rules and more than 170 away: mode 10; otherwise
//   (not under rule 0x400) a 20% roll, then the chance by trait +38 (0x801452E0) to go out after it
//   (mode 36, unless 33 / 34 ran in the last ten modes), else more than 170 away mode 10.
// - By the opponent's situation: diving (25 / 26) ai_decide_wait_or_engage; in the corner (20) or
//   whipped into it (30) ai_decide_in_ring_main; carried (38) ai_decide_vs_carried when it acts; held
//   from behind (40): beyond 170 ai_try_running_attack(1), within 130 the chance by trait +37
//   (0x801452D4) for mode 9 else 1, between them 48.
// - The opponent on the apron and the CPU in finisher mode: beyond 130 mode 48, else 2.
// - A runner (ai_vs_runner_armed).
// - Helping a strong grapple attempt (0x50, grapple_flags 0x04; not both in finisher mode):
//   - in types 0x1000 (slot ^ 2) and 0x2000 (the partner) the teammate's, in the ring: on the same
//     opponent within 160 mode 1; on another, the teammate within 160, by a skill roll C-right;
//   - in others that of any wrestler not out: the same, but with the one it is on within 160 and
//     sharing a place with the CPU.
// - In a cage match (type 0x10000), with the opponent down and its own spirit 71+, a time-down
//   threshold by the opponent's health (0x801452EC by health / 50, at most 5) below its perceived
//   time down: mode 127 (unless 19 ran in the last five).
// - Then ai_decide_at_distance, against a finisher-mode opponent ai_decide_change_area, and
//   ai_decide_standing.
void ai_decide_in_ring() {
    Wrestler *self = g_ai_self;
    if (ai_decide_tag())
        return;
    if (ai_wants_tag_out(self)) {
        ai_set_mode(ai_mode::WalkToPartnerAndTag);
        return;
    }
    f64 dist = (f64)mem_f32(blk(AI_DIST_P));
    if (mem_u16(blk(AI_WHERE)) & 2) {
        if ((mem_u8(blk(AI_FLAGS)) & 0x40) && dist > 170.0) {
            ai_set_mode(ai_mode::RunAndStrike);
            return;
        }
        if (!(g_match_rules & match_rules::OverTheTop) && chance_check(200)) {
            if (chance_check(mem_s16(0x801452E0 + 2u * (u32)(s32)mem_s8(kTraits[8].global))) && !ai_mode_recent(ai_mode::HeadForRing, 10) &&
                !ai_mode_recent(ai_mode::HeadForRingAlternate, 10)) {
                ai_set_mode(ai_mode::LeaveRingThroughRopes);
                return;
            }
            if (dist > 170.0) {
                ai_set_mode(ai_mode::RunAndStrike);
                return;
            }
        }
    }
    s32 opp_sit = mem_s32(blk(AI_SIT_OPP));
    if ((u32)(opp_sit - 25) < 2) {
        ai_decide_wait_or_engage();
        return;
    }
    if (opp_sit == 20 || opp_sit == 30) {
        ai_decide_in_ring_main();
        return;
    }
    if (opp_sit == 38 && ai_decide_vs_carried())
        return;
    dist = (f64)mem_f32(blk(AI_DIST_P));
    if (mem_s32(blk(AI_SIT_OPP)) == 40) {
        if (dist > 170.0) {
            ai_try_running_attack(1);
            return;
        }
        if (dist < 130.0) {
            ai_set_mode(chance_check(mem_s16(0x801452D4 + 2u * (u32)(s32)mem_s8(kTraits[7].global))) ? ai_mode::StrikeThenFollowUp : ai_mode::EngageNearbyOpponent);
            return;
        }
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    if ((mem_u16(blk(AI_WHERE)) & 2) && (self->meter_flags & meter_flags::FinisherMode)) {
        ai_set_mode(dist > 130.0 ? ai_mode::WalkToDownedOpponent : ai_mode::GrappleApproach);
        return;
    }
    if (ai_vs_runner_armed())
        return;
    Vec3 self_point = ai_self_point();
    bool done_help = false;
    if (g_match_type & (match_type::Singles | match_type::Tag)) {
        const Wrestler *mate = &g_wrestlers[ai_teammate_slot()];
        if (mate->roster_id != -1 && (mate->location & location::InRing) && mate->state == state::GrappleAttempt && !(mate->meter_flags & self->meter_flags & meter_flags::FinisherMode) &&
            (mate->grapple_flags & grapple_flags::Strong)) {
            if (self->opponent == mate->opponent) {
                Vec3 opp_point = ai_opp_point();
                if ((f64)dist_to(&self_point, &opp_point) < 160.0) {
                    ai_set_mode(ai_mode::EngageNearbyOpponent);
                    return;
                }
            } else if ((f64)dist_to(&self_point, &mate->point_120) < 160.0 && chance_check(ai_skill_vs_down())) {
                ai_press_focus_switch();
                return;
            }
        }
        done_help = true;
    }
    for (s32 i = 0; i < 4 && !done_help; i++) {
        const Wrestler *other = &g_wrestlers[i];
        if ((other->meter_flags & self->meter_flags & meter_flags::FinisherMode) || other->roster_id == -1 || other->slot == self->slot || (other->end_flags & end_flags::Out) ||
            other->state != state::GrappleAttempt || !(other->grapple_flags & grapple_flags::Strong))
            continue;
        if (other->opponent == self->opponent) {
            if (!(self->location & g_ai_opp->location & location::AnyPlace))
                continue;
            Vec3 opp_point = ai_opp_point();
            if ((f64)dist_to(&self_point, &opp_point) < 160.0) {
                ai_set_mode(ai_mode::EngageNearbyOpponent);
                return;
            }
            continue;
        }
        const Wrestler *target = &g_wrestlers[other->opponent];
        if ((f64)dist_to(&self_point, &target->point_120) >= 160.0 || !(self->location & target->location & location::AnyPlace))
            continue;
        if (chance_check(ai_skill_vs_down())) {
            ai_press_focus_switch();
            return;
        }
    }
    if (g_match_type & match_type::Cage) {
        s32 cage_opp_sit = mem_s32(blk(AI_SIT_OPP));
        if (cage_opp_sit >= 15 && (cage_opp_sit < 17 || cage_opp_sit == 19) && mem_s16(blk(AI_SPIRIT)) >= 71) {
            s32 health_band = (s16)(mem_s16(blk(AI_OPP_HEALTH)) / 50);
            if (health_band >= 6)
                health_band = 5;
            if (mem_s8(0x801452EC + (u32)health_band) < mem_s16(blk(AI_OPP_DOWN)) && !ai_mode_recent(ai_mode::WalkToDownedOpponentAndPickUp, 5)) {
                ai_set_mode(ai_mode::WalkToEdgeAndClimbOutVariant1);
                return;
            }
        }
    }
    if (ai_decide_at_distance())
        return;
    if ((g_ai_opp->meter_flags & meter_flags::FinisherMode) && ai_decide_change_area())
        return;
    ai_decide_standing();
}

// N64 0x800F559C: presses C-right (AI block +0x0E = 1: switch the focused opponent,
// opponent_switch_nearest) in three states: standing (0x01), perched on the corner (0x0A with
// act_flags 0x02), or crouched after getting up (0x4F step 2). The press at the perch does nothing:
// opponent_switch_nearest is called only by state_01_stand, state_4F_get_up step 2,
// state_AE_ladder_control and match_init_wrestlers (the area change). Renamed 2026-11-03 from
// ai_can_act. (The original leaves v0 at 0, 1 or 2 from its compares, 1 after the press; no caller
// reads it.)
void ai_press_focus_switch() {
    const Wrestler *self = g_ai_self;
    bool can_press = (self->state == state::Standing) || (self->state == state::TurnbucklePerch && (self->act_flags & act_flags::Perched)) || (self->state == state::GetUp && self->state_step == 2);
    if (can_press)
        mem_w16(blk(AI_PRESSED), btn::CRight);
}

// N64 0x800FCB5C: 1 when exactly two wrestlers are out of the fall (end_flags 0x01) and the CPU is
// not one of them.
s32 ai_one_fall_left() {
    s32 out_count = 0;
    for (s32 i = 0; i < 4; i++)
        out_count += g_wrestlers[i].end_flags & end_flags::Out;
    return (!(g_ai_self->end_flags & end_flags::Out) && out_count == 2) ? 1 : 0;
}

// N64 0x80142CB4: the loose objects (g_objects 0-6 in use, flags 0x04 without 0x4000) as (index,
// distance from p) pairs, nearest first; out has room for 8, unused entries keep index -1.
void objects_near(const Vec3 *p, s32 idx[8], f32 dist[8]) {
    for (s32 i = 0; i < 8; i++)
        idx[i] = -1;
    s32 n = 0;
    for (s32 i = 0; i < 7; i++) {
        u32 object = A_OBJECTS + 180u * (u32)i;
        if (mem_s32(object + 4) == -1)
            continue;
        u16 flags = mem_u16(object + 0x20);
        if (!(flags & 4) || (flags & 0x4000))
            continue;
        Vec3 pos = {mem_f32(object + 0x44), mem_f32(object + 0x48), mem_f32(object + 0x4C)};
        idx[n] = i;
        dist[n] = dist_to(p, &pos);
        n++;
    }
    for (s32 i = 0; i < n - 1; i++) {
        for (s32 j = i + 1; j < n; j++) {
            if (dist[j] < dist[i]) {
                s32 swap_idx = idx[j];
                f32 swap_dist = dist[j];
                idx[j] = idx[i];
                dist[j] = dist[i];
                idx[i] = swap_idx;
                dist[i] = swap_dist;
            }
        }
    }
}

// N64 0x800FCAFC: 1 when the nearest loose object (objects_near from the CPU's pos) lies within 100
// and is not object 6.
s32 ai_objects_near() {
    s32 idx[8];
    f32 dist[8];
    objects_near(&g_ai_self->pos, idx, dist);
    if (idx[0] == -1 || !((f64)dist[0] < 100.0))
        return 0;
    return idx[0] != 6 ? 1 : 0;
}

// N64 0x800FCFA4: a weighted pick: (threshold, mode, flags) u16 triples, the last threshold 1000 (a
// -1 would also end the list); the first whose threshold reaches a random 0-999 sets the mode, its
// flags byte into mode flags 0x03.
void ai_pick_mode_weighted(u32 table) {
    s32 roll = rand_pool_next();
    while (mem_s16(table) != -1 && mem_s16(table) < roll)
        table += 6;
    ai_set_mode(mem_s16(table + 2));
    mem_w8(blk(AI_FLAGS), (u8)((mem_u8(blk(AI_FLAGS)) & 0xFC) | mem_u8(table + 5)));
}

// N64 0x800FD828: the decision for a wrestler that follows another (role_flags 0x01; a run-in ally):
// standing, it takes its partner as its opponent when its own opponent is more than 200 away; on the
// floor (location 0x04) it walks down to the ring (mode 71) when its point is 530 or more down
// the z axis, else to its team corner (72) when its ring zone is below 2 (slot 2) or 2 and above (others).
void ai_decide_ring_simple() {
    Wrestler *self = g_ai_self;
    if (self->state != state::Standing)
        return;
    if ((self->role_flags & role_flags::RingsideAlly) && self->opponent != self->partner && (f64)mem_f32(blk(AI_DIST)) > 200.0) {
        self->opponent = self->partner;
        return;
    }
    if (!(self->location & location::OnFloor))
        return;
    if ((f64)mem_f32(A_AI_SELF_POINT + 8) >= 530.0) {
        ai_set_mode(ai_mode::WalkDownTheRing);
        return;
    }
    s16 zone = mem_s16(blk(AI_ZONE_SELF));
    if (self->slot == 2 ? zone < 2 : zone >= 2)
        ai_set_mode(ai_mode::WalkToTeamCorner);
}

// N64 0x800F0EF0: the CPU's choice (mode 0). In order:
// 1. For a following wrestler (role_flags 0x01) when no other line-up wrestler is marked: in a hurt
//    state (0x15, 0x16, 0x2D, 0x47, 0x49, 0x4B, 0x56, 0x5A, 0x5C, 0x5E, 0x60, 0x63) each new one
//    counts the +0x5E counter down; below 0 it sets focus flag 0x04 and re-rolls 0-7. With focus 0x08
//    it keeps on while its opponent is within 300 and shares a place with it, else both focus bits
//    clear and it stops; with 0x04 it looks for a wrestler working on it (slot ^ 1's opposite, then
//    | 2) within 120: already its opponent → focus 0x08; else C-right (ai_press_focus_switch). Then
//    ring arenas: ai_decide_ring_simple and stop; elsewhere C-right when its opponent is its partner.
// 2. For a run-in wrestler (role_flags 0x02) no longer fresh (entrant_flags 0x02 clear), with no other marked: only
//    the last part of 1 (ring arenas: ai_decide_ring_simple and stop; elsewhere C-right when its opponent is
//    its partner).
// 3. Not standing (situation 1 / 43): running 151+ frames without a target presses (+0x0E
//    0x0F00: all four d-pad bits); on a ladder (location 0x08) mode 136 (138 at the top, 0x10).
// 4. Standing: +0x8016B718[slot] = 1 when the opponent looks weak (health < 30, spirit < 50) and the
//    per-slot word 0x8016B580 is set, else 0. In the partner's hold (partner_action_flags 0x80) in state
//    0x81 it presses R and stops; in 0x81 otherwise it skips the deciders. Then by the where-class:
//    0x01 / 0x02 ai_decide_in_ring, 0x04 _ring_vs_floor, 0x20 _apron_vs_floor, 0x08 _apron_vs_ring,
//    0x40 / 0x80 _floor_vs_ring, 0x10 _apron_vs_apron, 0x2000 _vs_cage_wall, 0x4000
//    _cage_wall_vs_ring, 0x8000 _both_cage_wall (backstage arenas: ai_decide_backstage); the raised
//    places (location 0x3C0) for either; ai_think in type 0x100000; mode 144 in elimination when two
//    are out and its opponent is one of them. In ring arenas where-class 0x100: ai_decide_floor.
// 5. Unless rule 0x2000 (DQ), with the opponent down, dazed, staggered or in the corner (situation
//    15-20) and an object near: C-left held and pressed (pick it up).
void ai_choose_mode() {
    Wrestler *self = g_ai_self;
    Wrestler *o = g_ai_opp;
    if ((self->role_flags & role_flags::RingsideAlly) && ai_no_other_marked()) {
        switch (self->state) {
        case state::RunIntoWall: case state::RunKnockoutFall: case state::KnockedDown: case state::GroundGrappleDefender: case state::GroundHoldDefender: case state::PinFromMoveDefender:
        case state::MoveDefender: case state::MoveFollowUpDefender: case state::CatchRunnerDefender: case state::ChainMoveDefender: case state::CarryMoveDefender: case state::HitWhileDown:
            if (!(mem_u8(blk(AI_FLAGS)) & 4) && mem_s16(blk(AI_LAST_STATE)) != self->state) {
                mem_w16(blk(AI_LAST_STATE), (u16)self->state);
                s16 left = (s16)(mem_s16(blk(AI_FOCUS_COUNT)) - 1);
                mem_w16(blk(AI_FOCUS_COUNT), (u16)left);
                if (left < 0) {
                    mem_w8(blk(AI_FLAGS), mem_u8(blk(AI_FLAGS)) | 4);
                    s32 roll = rand_pool_next();
                    mem_w16(blk(AI_FOCUS_COUNT), (u16)(roll % 8));
                }
            }
            break;
        default:
            mem_w16(blk(AI_LAST_STATE), (u16)self->state);
            break;
        }
        u8 mode_flags = mem_u8(blk(AI_FLAGS));
        if (mode_flags & 8) {
            Vec3 self_point = ai_self_point(), opp_point = ai_opp_point();
            if ((f64)dist_to(&self_point, &opp_point) > 300.0 || !(self->location & o->location & location::AnyPlace)) {
                mem_w8(blk(AI_FLAGS), mem_u8(blk(AI_FLAGS)) & 0xF3);
                return;
            }
        } else {
            if (mode_flags & 4) {
                Vec3 self_point = ai_self_point();
                s32 candidate = !(self->slot & 1);
                bool done = false;
                for (s32 pass = 0; pass < 2 && !done; pass++) {
                    if (pass == 1)
                        candidate |= 2;
                    const Wrestler *other = &g_wrestlers[candidate];
                    if (other->opponent != self->slot || (f64)dist_to(&self_point, &other->point_120) >= 120.0)
                        continue;
                    if (self->opponent != candidate)
                        ai_press_focus_switch();
                    else
                        mem_w8(blk(AI_FLAGS), mem_u8(blk(AI_FLAGS)) | 8);
                    done = true;
                }
                if (done)
                    return;
            }
            if (mem_s32(A_ARENA) < arena_id::FirstBackstage) {
                ai_decide_ring_simple();
                return;
            }
            if (self->opponent == self->partner)
                ai_press_focus_switch();
        }
    }
    if ((self->role_flags & role_flags::RunIn) && !(self->entrant_flags & entrant_flags::FreshRunIn) && ai_no_other_marked()) {
        if (mem_s32(A_ARENA) < arena_id::FirstBackstage) {
            ai_decide_ring_simple();
            return;
        }
        if (self->opponent == self->partner)
            ai_press_focus_switch();
    }
    s32 self_sit = mem_s32(blk(AI_SIT_SELF));
    if (self_sit != 1 && self_sit != 43) {
        if (self->state >= state::Running && self->state < state::RunnerBump && mem_s16(blk(AI_RUN_TIME)) >= 151)
            mem_w16(blk(AI_PRESSED), btn::DPad);
        if (self->location & location::OnLadder)
            ai_set_mode((self->location & location::LadderTop) ? ai_mode::OnLadderAgainstOpponent : ai_mode::StrikeFromBehind);
    } else {
        u32 weak = A_AI_FINISH_PLAN + (u32)self->slot;
        if (mem_s16(blk(AI_OPP_HEALTH)) < 30 && mem_s16(blk(AI_OPP_SPIRIT)) < 50 &&
            mem_s32(A_AI_FINISHER + 4u * (u32)self->slot) != 0)
            mem_w8(weak, 1);
        else
            mem_w8(weak, 0);
        bool deciders = true;
        if (self->partner_action_flags & action_flags::Held) {
            if (self->state == state::CarryAttacker) {
                mem_w16(blk(AI_PRESSED), btn::R);
                return;
            }
        } else if (self->state == state::CarryAttacker) {
            deciders = false;
        }
        if (deciders) {
            if (mem_s32(A_ARENA) >= arena_id::FirstBackstage) {
                ai_decide_backstage();
            } else {
                u16 where = mem_u16(blk(AI_WHERE));
                if (where & 0x01) ai_decide_in_ring();
                if (mem_u16(blk(AI_WHERE)) & 0x02) ai_decide_in_ring();
                if (mem_u16(blk(AI_WHERE)) & 0x04) ai_decide_ring_vs_floor();
                if (mem_u16(blk(AI_WHERE)) & 0x20) ai_decide_apron_vs_floor();
                if (mem_u16(blk(AI_WHERE)) & 0x08) ai_decide_apron_vs_ring();
                if (mem_u16(blk(AI_WHERE)) & 0x40) ai_decide_floor_vs_ring();
                if (mem_u16(blk(AI_WHERE)) & 0x80) ai_decide_floor_vs_ring();
                if (mem_u16(blk(AI_WHERE)) & 0x10) ai_decide_apron_vs_apron();
                if (mem_u16(blk(AI_WHERE)) & 0x2000) ai_decide_vs_cage_wall();
                if (mem_u16(blk(AI_WHERE)) & 0x4000) ai_decide_cage_wall_vs_ring();
                if (mem_u16(blk(AI_WHERE)) & 0x8000) ai_decide_both_cage_wall();
            }
            if (self->location & location::RaisedPlaces) {
                if (o->location & location::RaisedPlaces)
                    ai_decide_both_raised();
                else
                    ai_decide_self_raised();
            } else if (o->location & location::RaisedPlaces) {
                ai_decide_opponent_raised();
            }
            if (g_match_type & match_type::Ladder)
                ai_think();
            if ((g_match_type & match_type::Elimination) && ai_one_fall_left() && (o->end_flags & end_flags::Out))
                ai_set_mode(ai_mode::ChaseLastWrestler);
        }
        if (mem_s32(A_ARENA) < arena_id::FirstBackstage && (mem_u16(blk(AI_WHERE)) & 0x100))
            ai_decide_floor();
    }
    if (!(g_match_rules & match_rules::Dq)) {
        s32 opp_sit = mem_s32(blk(AI_SIT_OPP));
        if (opp_sit >= 15 && opp_sit < 21 && ai_objects_near()) {
            mem_w16(blk(AI_PRESSED), btn::CLeft);
            mem_w16(blk(AI_HELD), btn::CLeft);
        }
    }
}

// N64 0x800FD970: mode 0: the choice every frame until a mode is set.
void ai_mode_0_think() { ai_choose_mode(); }

// N64 0x801028F0: mode 32, waiting and watching.
// - Step 0: a wait of 8-35 frames (rand % 28 + 8), step 1.
// - Step 1 (each frame): back to mode 0 when the CPU is no longer standing, the wait runs out, it
//   may not act (tag rules), or the opponent's state has changed since the mode began.
// - While the opponent stands or taunts (0x01, 0x1B, 0x1C) or is in the TKO check (0x2E) it just
//   waits.
// - While it runs or is whipped (0x03, 0x04, 0x0C), 5% of the time in singles / tag matches with the
//   teammate in the ring: mode 143 (the double team) when the teammate works on the same opponent,
//   else by a skill roll C-right to switch to the teammate's opponent.
// - Otherwise, more than 170 away (perceived) in the ring or both outside (where-class 0x101): a 20%
//   roll (0 for a weapon holder with trait +38 == 3 when the opponent is down, 15) to start a
//   running attack (ai_try_running_attack(1)).
void ai_mode_32_wait() {
    s32 step = mem_s32(blk(AI_STEP));
    if (step == 0) {
        s32 roll = rand_pool_next();
        mem_w32(blk(AI_STEP), (u32)(step + 1));
        mem_w32(blk(AI_MODE_TIMER), (u32)(roll % 28 + 8));
        return;
    }
    if (step != 1)
        return;
    if (mem_s32(blk(AI_SIT_SELF)) != 1) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    s32 timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
    mem_w32(blk(AI_MODE_TIMER), (u32)timer);
    if (timer <= 0 || !wrestler_may_act(g_ai_self) || mem_s16(blk(AI_OPP_STATE)) != g_ai_opp->state) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    u16 noted_state = mem_u16(blk(AI_OPP_STATE));
    switch (noted_state) {
    case 0x01: case 0x1B: case 0x1C: case 0x2E:
        return;
    case 0x03: case 0x04: case 0x0C:
        if (chance_check(50) && (g_match_type & (match_type::Singles | match_type::Tag))) {
            const Wrestler *mate = &g_wrestlers[ai_teammate_slot()];
            if (mate->roster_id != -1 && (mate->location & location::InRing) && !(mate->meter_flags & g_ai_self->meter_flags & meter_flags::FinisherMode)) {
                if (g_ai_self->opponent == mate->opponent) {
                    ai_set_mode(ai_mode::TagAssist);
                    return;
                }
                if (chance_check(ai_skill_vs_down())) {
                    ai_press_focus_switch();
                    return;
                }
            }
        }
        break;
    default:
        break;
    }
    if ((f64)mem_f32(blk(AI_DIST_P)) > 170.0 && (mem_u16(blk(AI_WHERE)) & 0x101)) {
        s32 chance = 200;
        if ((g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && mem_s8(kTraits[8].global) == 3)
            chance = (mem_s32(blk(AI_SIT_OPP)) != 15) ? 200 : 0;
        if (chance_check(chance))
            ai_try_running_attack(1);
    }
}

// ---- the modes ----

namespace {

enum : u32 {
    AI_PENDING = offsetof(AiBlock, pending),  // u16: the buttons a mode will press next (or hold)
    A_TAUNT_MOVES = 0x80145F18,      // s16[4]: the taunts by stick direction (227, 231, 229, 228)
    A_STRIKE_LISTS = 0x80145C74,     // the CPU's strike lists by kind (8-byte entries: s32 move, u16 buttons, s8 list index)
};


// The record flags of move `m` in the CPU's move set (AI block +0x88).
u32 ai_move_flags(s32 m) { return mem_u32(mem_u32(blk(AI_MOVESET)) + 36u * (u32)m + 0x20); }

// The d-pad bits for direction d (0-7).
u16 dir8_buttons(s32 d) { return mem_u16(A_DIR8_BUTTONS + 2u * (u32)(d & 7)); }

}  // namespace

// N64 0x8012E1CC: the direction 0-7 nearest an angle.
s32 angle_dir8(s32 angle) { return ((angle + 4352) / 512) & 7; }

// N64 0x8012E1E4: the direction 0-7 from a to b.
s32 dir8_to(const Vec3 *a, const Vec3 *b) { return angle_dir8(angle_to(a, b)); }

// N64 0x80107584: how hard the CPU mashes out of a struggle: 0.75 at perceived health under 65, 0.65
// under 129, 0.55 above, plus (spirit x 16 / 100 - 8) x 0.01.
f32 ai_struggle_rate(u32 block) {
    s16 health = mem_s16(block + AI_HEALTH);
    f32 base = (health >= 129) ? 0.55f : ((health < 65) ? 0.75f : 0.65f);
    s32 spirit_bonus = 16 * mem_s16(blk(AI_SPIRIT)) / 100 - 8;
    return (f32)((f64)base + (f64)spirit_bonus * 0.01);
}

// N64 0x8010A084: pushes the stick for a taunt: 40% of the time the first of the taunts 227 / 231 /
// 229 / 228 whose record has flag 0x8000 (a favourite), else a random one; stick up, down, right or
// left (+0x12 / +0x13 = 0 / 80). Renamed 2026-11-03 from ai_mode_11_evade (it is mode 49's taunt).
void ai_stick_taunt() {
    s32 pick = -1;
    if (chance_check(400)) {
        for (s32 i = 0; i < 4; i++) {
            if (ai_move_flags(mem_s16(A_TAUNT_MOVES + 2u * (u32)i)) & 0x8000) {
                pick = i;
                break;
            }
        }
    }
    if (pick == -1)
        pick = rand_pool_next() % 4;
    switch (pick) {
    case 0: mem_w8(blk(AI_STICK_X), 0); mem_w8(blk(AI_STICK_Y), 80); break;
    case 1: mem_w8(blk(AI_STICK_X), 0); mem_w8(blk(AI_STICK_Y), (u8)-80); break;
    case 2: mem_w8(blk(AI_STICK_X), 80); mem_w8(blk(AI_STICK_Y), 0); break;
    case 3: mem_w8(blk(AI_STICK_X), (u8)-80); mem_w8(blk(AI_STICK_Y), 0); break;
    default: break;
    }
}

// N64 0x800FE7C8: picks an entry from the CPU's move list of `kind` and returns its buttons.
// - The lists (0x80145C74): kind 0 the strikes 172-175, 1 three entries, 2 two, 3 four, 4-6 two,
//   7 one.
// - With the weak-opponent flag (0x8016B718[slot]): the entry of the planned move
//   (0x8016B580[slot]).
// - Else with flags bit 0x01: a 30% roll for the first whose record has flag 0x8000.
// - Failing either of those lookups: a random entry. With neither the flag nor bit 0x01: entry 0.
// - Flags bit 0x02 instead takes the entry whose list slot (+6) has the lowest count in the
//   0x8016B350 block (ties 50 / 50).
// - `out_index` gets the entry's list slot.
u16 ai_pick_strike_move(s32 flags, s32 kind, s32 *out_index) {
    static const u32 kList[8] = {0x80145C74, 0x80145C94, 0x80145CAC, 0x80145CBC,
                                 0x80145CDC, 0x80145CEC, 0x80145CFC, 0x80145D0C};
    static const s32 kCount[8] = {4, 3, 2, 4, 2, 2, 2, 1};
    s32 list_kind = (kind >= 1 && kind <= 7) ? kind : 0;
    u32 list = kList[list_kind];
    s32 n = kCount[list_kind];
    s32 slot = g_ai_self->slot;
    s32 pick = 0;
    bool weak = mem_u8(A_AI_FINISH_PLAN + (u32)slot) != 0;
    if (weak || (flags & 1)) {
        pick = -1;
        if (weak) {
            s32 want = mem_s32(A_AI_FINISHER + 4u * (u32)slot);
            for (s32 i = 0; i < n; i++) {
                if (mem_s32(list + 8u * (u32)i) == want) {
                    pick = i;
                    break;
                }
            }
        } else if (chance_check(300)) {
            for (s32 i = 0; i < n; i++) {
                if (ai_move_flags(mem_s32(list + 8u * (u32)i)) & 0x8000) {
                    pick = i;
                    break;
                }
            }
        }
        if (pick == -1)
            pick = NM_REM(rand_pool_next(), n);
    }
    if (flags & 2) {
        pick = 0;
        u32 counts = mem_u32(blk(AI_REACHES));
        for (s32 i = 1; i < n; i++) {
            s8 list_slot = mem_s8(list + 8u * (u32)i + 6);
            if (list_slot == -1)
                continue;
            s16 count = mem_s16(counts + 8u * (u32)list_slot + 4);
            s16 best = mem_s16(counts + 8u * (u32)mem_s8(list + 8u * (u32)pick + 6) + 4);
            if (count < best)
                pick = i;
            if (count == mem_s16(counts + 8u * (u32)mem_s8(list + 8u * (u32)pick + 6) + 4) && chance_check(500))
                pick = i;
        }
    }
    if (out_index)
        *out_index = mem_s8(list + 8u * (u32)pick + 6);
    return mem_u16(list + 8u * (u32)pick + 4);
}

namespace {

// The direction to head in (modes 41 / 45): straight there (`dir`), but more than 100 from the
// ring centre with the direction pointing outward (within 768 of the centre-to-self angle), two
// steps to one side or the other at random; returns whether it turned.
bool ai_avoid_outward(s32 *dir) {
    Vec3 self_point = ai_self_point();
    if ((f64)vec2_len(self_point.x, self_point.z) <= 100.0)
        return false;
    s32 outward = angle_dir8(vec_xz_angle(self_point.x, self_point.z));
    if (abs_i(angle_diff(mem_s32(A_DIR8_ANGLES + 4u * (u32)outward), mem_s32(A_DIR8_ANGLES + 4u * (u32)*dir))) >= 768)
        return false;
    *dir = (*dir + (chance_check(500) ? 2 : -2)) & 7;
    return true;
}

// The chance to try a running attack from a distance: 40% / 20% (by mode), none for a weapon holder with
// trait +38 == 3 when the opponent is down (15).
s32 ai_running_attack_chance(s32 base) {
    if ((g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && mem_s8(kTraits[8].global) == 3)
        return (mem_s32(blk(AI_SIT_OPP)) != 15) ? base : 0;
    return base;
}

}  // namespace

// N64 0x80104024: mode 41, walking up to the opponent.
// - Step 0: the direction to it; away from the centre and pointing outward, two steps aside for
//   5-36 frames; otherwise 40% straight, 60% a direction 2-6 steps round, for 7-38 frames (the
//   d-pad in +0x10).
// - Step 1: holds that d-pad; back to mode 0 when the time is up or the opponent's state changed;
//   while it stands, taunts or is in the TKO check it just walks; otherwise more than 170 away in
//   the ring or both outside, a 40% roll to start a running attack.
void ai_mode_41_approach() {
    s32 step = mem_s32(blk(AI_STEP));
    if (step == 0) {
        Vec3 self_point = ai_self_point(), opp_point = ai_opp_point();
        s32 dir = dir8_to(&self_point, &opp_point);
        s32 frames;
        if (ai_avoid_outward(&dir)) {
            mem_w16(blk(AI_PENDING), dir8_buttons(dir));
            frames = (rand_pool_next() & 0x1F) + 5;
        } else {
            s32 offset = 0;
            if (rand_pool_next() >= 400)
                offset = rand_pool_next() % 5 + 2;
            mem_w16(blk(AI_PENDING), dir8_buttons(dir + offset));
            frames = (rand_pool_next() & 0x1F) + 7;
        }
        mem_w32(blk(AI_MODE_TIMER), (u32)frames);
        mem_w32(blk(AI_STEP), (u32)(step + 1));
        return;
    }
    if (step != 1)
        return;
    s32 timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
    mem_w16(blk(AI_HELD), mem_u16(blk(AI_PENDING)));
    mem_w32(blk(AI_MODE_TIMER), (u32)timer);
    s16 noted = mem_s16(blk(AI_OPP_STATE));
    if (timer <= 0 || noted != g_ai_opp->state) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    if (noted == 1 || noted == 27 || noted == 28 || noted == 46)
        return;
    if ((f64)mem_f32(blk(AI_DIST_P)) > 170.0 && (mem_u16(blk(AI_WHERE)) & 0x101) &&
        chance_check(ai_running_attack_chance(400)))
        ai_try_running_attack(1);
}

// N64 0x80104648: mode 45, backing off: the direction away from the opponent (turned aside like
// mode 41's when it points outward), held for 15-30 frames while standing; then mode 0.
void ai_mode_45_back_off() {
    s32 step = mem_s32(blk(AI_STEP));
    if (step == 0) {
        Vec3 self_point = ai_self_point(), opp_point = ai_opp_point();
        s32 dir = dir8_to(&opp_point, &self_point);
        ai_avoid_outward(&dir);
        u16 buttons = dir8_buttons(dir);
        mem_w16(blk(AI_PENDING), buttons);
        mem_w16(blk(AI_HELD), buttons);
        mem_w32(blk(AI_MODE_TIMER), (u32)((rand_pool_next() & 0xF) + 15));
        mem_w32(blk(AI_STEP), (u32)(step + 1));
        return;
    }
    if (step != 1)
        return;
    s32 timer = mem_s32(blk(AI_MODE_TIMER));
    if (mem_s32(blk(AI_SIT_SELF)) == 1) {
        mem_w32(blk(AI_MODE_TIMER), (u32)(timer - 1));
        if (timer > 0) {
            mem_w16(blk(AI_HELD), mem_u16(blk(AI_PENDING)));
            return;
        }
    }
    ai_set_mode(ai_mode::Think);
}

// N64 0x80105134: mode 53, struggling while dazed, knocked back or off balance (its own situation
// 16-18).
// - A roll on skill x the struggle rate (x 1.2 at levels 5-6 against a role_flags 0x08 opponent 41+
//   healthier).
// - Then a skill x 1.15 roll picks the button by what the opponent does: grappling (11) A or L
//   50 / 50, striking (8) or diving (25 / 26) R, else B; failing that B.
// - Any other own situation ends the mode.
// - The button is pressed and held unless it is outside the ring (where-class 0xE0FE) with its time
//   down (dazed, 16) or animation (17 / 18) under 3 frames.
void ai_mode_53_react_dazed() {
    f32 rate = ai_struggle_rate(g_ai_blk);
    s32 level = mem_s32(blk(AI_LEVEL));
    if (level <= cpu_level::Level6 && level >= cpu_level::Level5 && (g_ai_opp->role_flags & role_flags::CpuControlled) &&
        mem_s16(blk(AI_OPP_HEALTH)) - mem_s16(blk(AI_HEALTH)) >= 41)
        rate = (f32)((f64)rate * 1.2);
    if (!chance_check((s32)((f32)mem_s32(blk(AI_SKILL)) * rate)))
        return;
    u16 button = btn::B;
    if (chance_check((s32)((f64)mem_s32(blk(AI_SKILL)) * 1.15))) {
        s32 opp_situation = mem_s32(blk(AI_SIT_OPP));
        if (opp_situation == 11)
            button = chance_check(500) ? btn::A : btn::L;
        else if (opp_situation == 8 || opp_situation == 25 || opp_situation == 26)
            button = btn::R;
    }
    mem_w16(blk(AI_PENDING), button);
    s32 own_situation = mem_s32(blk(AI_SIT_SELF));
    if (own_situation < 16 || own_situation >= 19) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    if (mem_u16(blk(AI_WHERE)) & 0xE0FE) {
        s32 frames_left = (own_situation == 16) ? g_ai_self->escape : g_ai_self->anim_frames_left;
        if (frames_left < 3)
            return;
    }
    mem_w16(blk(AI_PRESSED), mem_u16(blk(AI_PENDING)));
    mem_w16(blk(AI_HELD), mem_u16(blk(AI_PENDING)));
}

// N64 0x800FE508: mode 6, a strike.
// - Step 0: B in where-class 0xE0FE (different places, or both on the apron or cage wall); otherwise
//   armed B, or R under the DQ rule, and unarmed the strike
//   move list (kind 0; 4 / 5 against an opponent slumped in the corner, 5 when it hangs upside down,
//   frame_flags 0x08).
// - Step 1: its own strike (8) moves on to step 2, else mode 0; then (the same frame) step 2.
// - Step 2, once standing again:
//   - an opponent knocked back or off balance (17 / 18) more than 170 away (where-class 0x103) and a
//     skill roll: ai_try_running_attack(1);
//   - within 160 a skill roll and 25% strike again (step 0);
//   - unarmed a skill roll against a striker (8) presses R, a grappler (11) A or L, and against a
//     standing or blocking opponent (1 / 14) goes to mode 1; else 0.
void ai_mode_6_strike() {
    s32 step = mem_s32(blk(AI_STEP));
    if (step == 0) {
        u16 button;
        if (mem_u16(blk(AI_WHERE)) & 0xE0FE)
            button = btn::B;
        else if (!(g_ai_self->weapon_flags & weapon_flags::HoldingWeapon))
            button = ai_pick_strike_move(1, mem_s32(blk(AI_SIT_OPP)) == 20 ? ((g_ai_opp->frame_flags & frame_flags::HeldUpsideDown) ? 5 : 4) : 0, nullptr);
        else
            button = (g_match_rules & match_rules::Dq) ? btn::R : btn::B;
        mem_w16(blk(AI_HELD), button);
        mem_w32(blk(AI_STEP), (u32)(step + 1));
        return;
    }
    if (step == 1) {
        if (mem_s32(blk(AI_SIT_SELF)) == 8)
            mem_w32(blk(AI_STEP), 2);
        else
            ai_set_mode(ai_mode::Think);
    } else if (step != 2) {
        return;
    }
    if (mem_s32(blk(AI_SIT_SELF)) != 1)
        return;
    s32 opp_situation = mem_s32(blk(AI_SIT_OPP));
    if (opp_situation < 19 && opp_situation >= 17 && (mem_u16(blk(AI_WHERE)) & 0x103) && (f64)mem_f32(blk(AI_DIST_P)) > 170.0 &&
        chance_check(mem_s32(blk(AI_SKILL)))) {
        ai_try_running_attack(1);
        return;
    }
    s32 next = ai_mode::Think;
    if ((f64)mem_f32(blk(AI_DIST_P)) < 160.0) {
        if (chance_check(mem_s32(blk(AI_SKILL))) && chance_check(250)) {
            mem_w32(blk(AI_STEP), 0);
            return;
        }
        if (!(g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && chance_check(mem_s32(blk(AI_SKILL)))) {
            s32 opp_situation_now = mem_s32(blk(AI_SIT_OPP));
            if (opp_situation_now == 8)
                mem_w16(blk(AI_HELD), btn::R);
            else if (opp_situation_now == 11)
                mem_w16(blk(AI_HELD), chance_check(500) ? btn::A : btn::L);
            else
                next = (opp_situation_now == 1 || opp_situation_now == 14) ? ai_mode::EngageNearbyOpponent : ai_mode::Think;
        }
    }
    ai_set_mode(next);
}

// N64 0x80104CDC: modes 49 / 50, a taunt.
// - Step 0: the timer cleared.
//   - Mode 49 (not in a meter mode, meter_flags 0x06, nor with trait +39 == 2) pushes the stick for a
//     taunt (ai_stick_taunt).
//   - Mode 50 needs SPECIAL (meter_flags 0x02) and pushes the stick up (+0x13 = 80): the taunt into
//     finisher mode.
// - Step 1: mode 50 gives up after 60 frames; back to mode 0 when the opponent's state changed or the
//   CPU is no longer taunting (situation 43).
void ai_mode_49_taunt() {
    s32 step = mem_s32(blk(AI_STEP));
    s32 mode = mem_s32(blk(AI_MODE));
    if (step == 0) {
        mem_w32(blk(AI_MODE_TIMER), 0);
        if (mode == ai_mode::Taunt && ((g_ai_self->meter_flags & (meter_flags::Special | meter_flags::FinisherMode)) || mem_s8(kTraits[9].global) == 2)) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (mem_s32(blk(AI_MODE)) == ai_mode::TauntForFinisherMode) {
            if (!(g_ai_self->meter_flags & meter_flags::Special)) {
                ai_set_mode(ai_mode::Think);
                return;
            }
            mem_w8(blk(AI_STICK_Y), 80);
        } else {
            ai_stick_taunt();
        }
        mem_w32(blk(AI_STEP), (u32)(mem_s32(blk(AI_STEP)) + 1));
        return;
    }
    if (step != 1)
        return;
    if (mode == ai_mode::TauntForFinisherMode) {
        s32 timer = mem_s32(blk(AI_MODE_TIMER)) + 1;
        mem_w32(blk(AI_MODE_TIMER), (u32)timer);
        if (timer >= 61)
            ai_set_mode(ai_mode::Think);
    }
    if (mem_s16(blk(AI_OPP_STATE)) != g_ai_opp->state)
        ai_set_mode(ai_mode::Think);
    if (mem_s32(blk(AI_SIT_SELF)) != 43)
        ai_set_mode(ai_mode::Think);
}

// N64 0x800FFB98: mode 15, the CPU's decision after it whips the opponent (or after mode 114).
// - Step 0: standing, against an opponent rebounding (3) step 1, running (29) wait; whipping (own 28)
//   wait; else mode 0.
// - Step 1: on the floor mode 0. Both in the ring:
//   - a runner the partner can reach (ai_partner_distance) mode 16;
//   - in singles or under over-the-top rules, with a runner trait (LeapRunner and the two after it) and
//     mode 114 not among the last five, a side more than 260 long and level 2+: 45% (singles: 15%,
//     or 45% with attrs +0x18 == 2) mode 114;
//   - with attrs +0x38 0x80000 and a side target: mode 90 at 20% (40% with move 278 a favourite, 100%
//     when it is the planned move).
// - Then a running opponent (run_flags 0x20): in the ring the mode for meeting it (ai_meet_runner_mode, by run_flags
//   0x40), else 0.
void ai_mode_15_after_whip() {
    s32 step = mem_s32(blk(AI_STEP));
    if (step == 0) {
        s32 own_situation = mem_s32(blk(AI_SIT_SELF));
        if (own_situation != 1) {
            if (own_situation != 28)
                ai_set_mode(ai_mode::Think);
            return;
        }
        s32 opp_situation = mem_s32(blk(AI_SIT_OPP));
        if (opp_situation == 29)
            return;
        if (opp_situation != 3) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        mem_w32(blk(AI_STEP), 1);
        return;
    }
    if (step != 1)
        return;
    Wrestler *self = g_ai_self;
    if (self->location & location::OnFloor) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    if (mem_u16(blk(AI_WHERE)) & 1) {
        if ((g_ai_opp->run_flags & run_flags::Whipped) && ai_partner_distance()) {
            ai_set_mode(ai_mode::CatchRunnerVariant1);
            return;
        }
        if (((g_match_type & match_type::Singles) || (mem_u8(blk(AI_FLAGS)) & 0x40)) && (mem_u32(self->attrs + offsetof(WrestlerAttrs, traits)) & (trait::LeapRunner | trait::DropUnderRunner | trait::LeapOrDropRunner)) &&
            !ai_mode_recent(ai_mode::LButtonAgainstRunner, 5)) {
            Vec3 self_point = ai_self_point(), opp_point = ai_opp_point();
            s32 dir = dir8_to(&self_point, &opp_point);
            if ((f64)ai_side_distance(dir / 2, &self_point) > 260.0 && mem_s32(blk(AI_LEVEL)) >= cpu_level::Normal) {
                s32 chance = 450;
                if (!(mem_u8(blk(AI_FLAGS)) & 0x40))
                    chance = (mem_u8(self->attrs + offsetof(WrestlerAttrs, ai_type)) == 2) ? 450 : 150;
                if (chance_check(chance)) {
                    ai_set_mode(ai_mode::LButtonAgainstRunner);
                    return;
                }
            }
        }
        if ((mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x80000) && (s8)ai_side_target(nullptr)) {
            s32 chance;
            if (mem_u8(A_AI_FINISH_PLAN + (u32)self->slot) && mem_s32(A_AI_FINISHER + 4u * (u32)self->slot) == 278)
                chance = 1000;
            else
                chance = (ai_move_flags(278) & 0x8000) ? 400 : 200;
            if (chance_check(chance)) {
                ai_set_mode(ai_mode::PickTargetAndRun);
                return;
            }
        }
    }
    u16 opp_run_flags = g_ai_opp->run_flags;
    if (opp_run_flags & run_flags::Whipped)
        ai_set_mode((mem_u16(blk(AI_WHERE)) & 1) ? ai_meet_runner_mode((opp_run_flags & run_flags::StrongWhip) ? 1 : 0) : ai_mode::Think);
}

// N64 0x80105354: mode 54, getting up (own situation 24).
// - Step 0, by the get-up's step:
//   - In the crouch (state_step 2), with the opponent 160 or more away: in a tag match the
//     opponent's partner in the ring within 130 (or in elimination / triple threat anyone else within
//     160), R and C-right;
//     else step 1.
//   - In the crouch, closer, in the ring or both outside: R (the crouch) and, facing the opponent
//     within 170, a skill roll by what it does: standing (1) B / A by the get-up strike's chance (800
//     if move 217 is a favourite, else 500) then mode 0; striking (8) L too (the roll) and step 1;
//     grappling (11) B, blocking (14) A, then mode 0; down (15), in a hold, or in a strike state
//     (action_flags 0x07) step 1. Failing the roll a random 0-449 as standing, 450-899 adds L, 900+
//     releases R; step 1.
//   - Earlier steps of the get-up: a skill roll within 160 holds R.
//   - Not in situation 24 any more: mode 0.
// - Step 1: standing, a skill roll against a striker R (again), against a grappler mode 42 or 43;
//   else mode 0 (still getting up: wait).
void ai_mode_54_get_up() {
    Wrestler *self = g_ai_self;
    s32 step = mem_s32(blk(AI_STEP));
    if (step == 0) {
        s32 getup_step = self->state_step;
        if (getup_step == 2) {
            if ((f64)mem_f32(blk(AI_DIST_P)) >= 160.0) {
                Vec3 self_point = ai_self_point();
                const Wrestler *opp_partner = &g_wrestlers[g_ai_opp->partner];
                bool help = false;
                if ((g_match_type & match_type::Tag) && (self->location & opp_partner->location & location::InRing) &&
                    (f64)dist_to(&self_point, &opp_partner->point_120) < 130.0)
                    help = true;
                if (!help && (g_match_type & (match_type::Elimination | match_type::TripleThreat))) {
                    for (s32 i = 0; i < 4 && !help; i++) {
                        const Wrestler *other = &g_wrestlers[i];
                        if (other->roster_id == -1 || other->slot == self->slot || other->slot == g_ai_opp->slot)
                            continue;
                        help = (f64)dist_to(&self_point, &other->point_120) < 160.0;
                    }
                }
                if (help) {
                    mem_w16(blk(AI_HELD), btn::R);
                    ai_press_focus_switch();
                } else {
                    mem_w32(blk(AI_STEP), (u32)(mem_s32(blk(AI_STEP)) + 1));
                }
                return;
            }
            if (mem_u16(blk(AI_WHERE)) & 0x101) {
                mem_w16(blk(AI_HELD), btn::R);
                if (abs_i(angle_diff(self->facing, mem_s32(blk(AI_ANGLE)))) >= 170)
                    return;
                s32 strike_chance = (ai_move_flags(217) & 0x8000) ? 800 : 500;
                auto press_mode0 = [&](u16 button) {
                    mem_w16(blk(AI_HELD), mem_u16(blk(AI_HELD)) | button);
                    ai_set_mode(ai_mode::Think);
                };
                if (chance_check(mem_s32(blk(AI_SKILL)))) {
                    switch (mem_s32(blk(AI_SIT_OPP))) {
                    case 1:
                        press_mode0(chance_check(strike_chance) ? btn::B : btn::A);
                        return;
                    case 8:
                        mem_w16(blk(AI_HELD), mem_u16(blk(AI_HELD)) | btn::L);
                        mem_w32(blk(AI_STEP), (u32)(mem_s32(blk(AI_STEP)) + 1));
                        break;
                    case 11: press_mode0(btn::B); return;
                    case 14: press_mode0(btn::A); return;
                    case 15:
                        mem_w32(blk(AI_STEP), (u32)(mem_s32(blk(AI_STEP)) + 1));
                        break;
                    default:
                        if ((g_ai_opp->action_flags & action_flags::InHold) || (g_ai_opp->action_flags & 7))
                            mem_w32(blk(AI_STEP), (u32)(mem_s32(blk(AI_STEP)) + 1));
                        break;
                    }
                } else {
                    s32 roll = rand_pool_next();
                    if (roll < 450) {
                        press_mode0(chance_check(strike_chance) ? btn::B : btn::A);
                        return;
                    }
                    if (roll < 900)
                        mem_w16(blk(AI_HELD), mem_u16(blk(AI_HELD)) | btn::L);
                    else
                        mem_w16(blk(AI_HELD), 0);
                    mem_w32(blk(AI_STEP), (u32)(mem_s32(blk(AI_STEP)) + 1));
                }
            }
        } else if (getup_step >= 2) {
            mem_w32(blk(AI_STEP), 1);
        } else if (chance_check(mem_s32(blk(AI_SKILL))) && (f64)mem_f32(blk(AI_DIST_P)) < 160.0) {
            mem_w16(blk(AI_HELD), btn::R);
        }
        if (mem_s32(blk(AI_SIT_SELF)) != 24)
            ai_set_mode(ai_mode::Think);
        return;
    }
    if (step != 1)
        return;
    s32 own_situation = mem_s32(blk(AI_SIT_SELF));
    if (own_situation != 1) {
        if (own_situation != 24)
            ai_set_mode(ai_mode::Think);
        return;
    }
    if (!chance_check(mem_s32(blk(AI_SKILL)))) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    s32 opp_situation = mem_s32(blk(AI_SIT_OPP));
    if (opp_situation == 8) {
        mem_w16(blk(AI_HELD), btn::R);
        return;
    }
    ai_set_mode(opp_situation == 11 ? (chance_check(500) ? ai_mode::WaitThenGrapple : ai_mode::GrappleEvade) : ai_mode::Think);
}

// N64 0x80105AD0: mode 59, a strike at a runner coming at the CPU: standing, when the facings differ by
// more than 90 degrees and the opponent is within the reach of the CPU's list block (+0x50 plus
// +0x54 x 10) presses B (step 1); the opponent no longer running or rebounding (situations 2 / 3)
// ends it; step 1 lasts while its strike (8) does.
void ai_mode_59_strike_facing() {
    s32 step = mem_s32(blk(AI_STEP));
    if (step != 0) {
        if (step == 1 && mem_s32(blk(AI_SIT_SELF)) != 8)
            ai_set_mode(ai_mode::Think);
        return;
    }
    if (mem_s32(blk(AI_SIT_SELF)) != 1) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    if (abs_i(angle_diff(g_ai_self->facing, g_ai_opp->facing)) >= 1025) {
        u32 lists = mem_u32(blk(AI_REACHES));
        f32 reach = (f32)((f64)mem_f32(lists + 0x50) + (f64)mem_s16(lists + 0x54) * 10.0);
        if (mem_f32(blk(AI_DIST_P)) < reach) {
            mem_w16(blk(AI_HELD), btn::B);
            mem_w32(blk(AI_STEP), (u32)(mem_s32(blk(AI_STEP)) + 1));
        }
    }
    if ((u32)(mem_s32(blk(AI_SIT_OPP)) - 2) >= 2)
        ai_set_mode(ai_mode::Think);
}

// N64 0x800FD98C: mode 1, the grapple attempt: A, then standing within 160 a skill roll against a
// striker (8) the block (mode 46), a grappler (11) 75% the L counter (21) else 43; anything else (and
// out of reach) mode 0; while its own grapple attempt (11) runs it waits.
void ai_mode_1_engage() {
    s32 step = mem_s32(blk(AI_STEP));
    if (step == 0) {
        mem_w16(blk(AI_HELD), btn::A);
        mem_w32(blk(AI_STEP), (u32)(step + 1));
        return;
    }
    if (step != 1)
        return;
    s32 own_situation = mem_s32(blk(AI_SIT_SELF));
    s32 next = ai_mode::Think;
    if (own_situation == 1) {
        if ((f64)mem_f32(blk(AI_DIST_P)) < 160.0 && chance_check(mem_s32(blk(AI_SKILL)))) {
            s32 opp_situation = mem_s32(blk(AI_SIT_OPP));
            if (opp_situation == 8)
                next = ai_mode::HoldBlock;
            else if (opp_situation == 11)
                next = chance_check(750) ? ai_mode::PressLButton : ai_mode::WaitThenGrapple;
        }
    } else if (own_situation == 11) {
        return;
    }
    ai_set_mode(next);
}

// N64 0x800FEC98: mode 9, a strike and a follow-up.
// - Step 0: B.
// - Step 1, while striking (8), the next input:
//   - B from the floor at an opponent on the apron (where 0x80);
//   - else armed: B (R under the DQ rule) into +0x0C, at once overwritten by the stale +0x10 (the
//     original's slip: the armed input is lost);
//   - else a move from the strike list (ai_pick_strike_move kind 1; flags 1 with the weak-opponent
//     plan, 2 with mode flag 0x02, else 1), held.
// - Step 2: while striking in state 0x22 it keeps holding; standing again, against an opponent
//   knocked back or off balance (17 / 18) more than 170 away a 50% roll to try a running attack; mode 0
//   otherwise.
void ai_mode_9_strike_follow() {
    s32 step = mem_s32(blk(AI_STEP));
    if (step == 0) {
        mem_w16(blk(AI_HELD), btn::B);
        mem_w32(blk(AI_STEP), (u32)(step + 1));
        return;
    }
    if (step == 1) {
        if (mem_s32(blk(AI_SIT_SELF)) != 8) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (mem_u16(blk(AI_WHERE)) & 0x80) {
            mem_w16(blk(AI_PENDING), btn::B);
        } else if (!mem_u8(A_AI_FINISH_PLAN + (u32)g_ai_self->slot) && (g_ai_self->weapon_flags & weapon_flags::HoldingWeapon)) {
            mem_w16(blk(AI_HELD), (g_match_rules & match_rules::Dq) ? btn::R : btn::B);
            mem_w32(blk(AI_STEP), (u32)(mem_s32(blk(AI_STEP)) + 1));
            mem_w16(blk(AI_HELD), mem_u16(blk(AI_PENDING)));
            return;
        } else {
            s32 pick_flags = mem_u8(A_AI_FINISH_PLAN + (u32)g_ai_self->slot) ? 1 : ((mem_u8(blk(AI_FLAGS)) & 2) ? 2 : 1);
            mem_w16(blk(AI_PENDING), ai_pick_strike_move(pick_flags, 1, nullptr));
        }
        mem_w16(blk(AI_HELD), mem_u16(blk(AI_PENDING)));
        mem_w32(blk(AI_STEP), (u32)(mem_s32(blk(AI_STEP)) + 1));
        return;
    }
    if (step != 2)
        return;
    s32 own_situation = mem_s32(blk(AI_SIT_SELF));
    if (own_situation == 8) {
        if (g_ai_self->state == state::Strike)
            mem_w16(blk(AI_HELD), mem_u16(blk(AI_PENDING)));
        return;
    }
    if (own_situation != 1) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    s32 opp_situation = mem_s32(blk(AI_SIT_OPP));
    if (opp_situation >= 19 || opp_situation < 17) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    if ((f64)mem_f32(blk(AI_DIST_P)) > 170.0 && chance_check(500))
        ai_try_running_attack(1);
}

namespace {

// The CPU's chance roll on skill x a rate, forced to 1000 for a losing CPU at levels 5-6 against a
// role_flags 0x08 opponent 41+ healthier.
bool ai_mash_roll(f32 rate) {
    s32 chance = (s32)((f32)mem_s32(blk(AI_SKILL)) * rate);
    s32 level = mem_s32(blk(AI_LEVEL));
    if (level <= cpu_level::Level6 && level >= cpu_level::Level5 && (g_ai_opp->role_flags & role_flags::CpuControlled) && mem_s16(blk(AI_OPP_HEALTH)) - mem_s16(blk(AI_HEALTH)) >= 41)
        chance = 1000;
    return chance_check(chance) != 0;
}

// The running counters of modes 3 and 10 near an opponent in a move: a skill roll, then 20% R
// (the counter), 40% L, 40% (and a failed roll) mode 119 (stop the run).
void ai_run_counter() {
    if (!chance_check(mem_s32(blk(AI_SKILL)))) {
        ai_set_mode(ai_mode::StopRun);
        return;
    }
    s32 roll = rand_pool_next();
    if (roll < 200)
        mem_w16(blk(AI_HELD), btn::R);
    else if (roll < 600)
        mem_w16(blk(AI_HELD), btn::L);
    else
        ai_set_mode(ai_mode::StopRun);
}

}  // namespace

// N64 0x8010257C: mode 30, being whipped (own situation 3): a roll on skill x the struggle rate,
// then 90%: B or A 50 / 50 (the reversal); when the whip is over, running in the ring (2) modes 107 /
// 108 50 / 50, else 0.
void ai_mode_30_whip_reverse() {
    f32 rate = ai_struggle_rate(g_ai_blk);
    if (chance_check((s32)((f32)mem_s32(blk(AI_SKILL)) * rate)) && chance_check(900))
        mem_w16(blk(AI_PRESSED), chance_check(500) ? btn::B : btn::A);
    s32 own_situation = mem_s32(blk(AI_SIT_SELF));
    if (own_situation == 3)
        return;
    s32 next = ai_mode::Think;
    if (own_situation == 2 && (g_ai_self->location & location::InRing))
        next = chance_check(500) ? ai_mode::RunWithMoveVariant3 : ai_mode::RunWithMoveVariant4;
    ai_set_mode(next);
}

// N64 0x80102404: mode 29, struggling in a lock-up (own situation 6): a roll presses A+B+L+R (0xC030)
// on the product of:
// - the trait +36 rate (0x80145ECC), raised under 128 perceived health (x 1.15, level 3+ x 1.2) and
//   more under 65 (x 1.25, level 3+ x 1.3);
// - x 1.2 for a losing CPU at levels 5-6;
// - x the trait +37 rate (0x80145EB8), x skill.
// Mode 0 once out of the lock-up.
void ai_mode_29_grappled_struggle() {
    s16 health = mem_s16(blk(AI_HEALTH));
    f32 rate = mem_f32(0x80145ECC + 4u * (u32)(s32)mem_s8(kTraits[6].global));
    if (health < 128) {
        f64 scale;
        if (health < 65)
            scale = (mem_s32(blk(AI_LEVEL)) >= cpu_level::Hard) ? 1.3 : 1.25;
        else
            scale = (mem_s32(blk(AI_LEVEL)) >= cpu_level::Hard) ? 1.2 : 1.15;
        rate = (f32)((f64)rate * scale);
    }
    s32 level = mem_s32(blk(AI_LEVEL));
    if (level <= cpu_level::Level6 && level >= cpu_level::Level5 && (g_ai_opp->role_flags & role_flags::CpuControlled) && mem_s16(blk(AI_OPP_HEALTH)) - mem_s16(blk(AI_HEALTH)) >= 41)
        rate = (f32)((f64)rate * 1.2);
    f32 trait37_rate = mem_f32(0x80145EB8 + 4u * (u32)(s32)mem_s8(kTraits[7].global));
    if (chance_check((s32)((f32)mem_s32(blk(AI_SKILL)) * (rate * trait37_rate))))
        mem_w16(blk(AI_PRESSED), btn::A | btn::B | btn::L | btn::R);
    if (mem_s32(blk(AI_SIT_SELF)) != 6)
        ai_set_mode(ai_mode::Think);
}

// N64 0x80102660: mode 31, held (in a hold, a pin, the corner, the TKO check ...).
// - Step 0, in the ground hold (0x49): the d-pad toward the ropes, away from the holder along its ring
//   zone's axis (zones 0 / 2: right if the holder is to the left, else left; 1 / 3: up / down).
// - Step 1 while held (situations 7, 15, 20, 38, 40, 59, 60; 61 hanging on the cage while the holder
//   is on the wall: against a holder in 0xC6 only below 51 spirit, never against 0xC7):
//   - in 0x49 it crawls while the holder is against the ropes of the CPU's side (0x8014D218 by zone);
//   - and mashes A+B+L+R on skill x the struggle rate (1000 for a losing CPU, see ai_mash_roll).
// - Anything else: mode 0.
void ai_mode_31_ground_hold() {
    Wrestler *self = g_ai_self;
    s32 step = mem_s32(blk(AI_STEP));
    if (step == 0) {
        if (self->state == state::GroundHoldDefender) {
            s16 zone = mem_s16(blk(AI_ZONE_SELF));
            Vec3 self_point = ai_self_point(), opp_point = ai_opp_point();
            if (zone == 0 || zone == 2)
                mem_w16(blk(AI_PENDING), opp_point.x < self_point.x ? btn::DRight : btn::DLeft);
            else if (zone == 1 || zone == 3)
                mem_w16(blk(AI_PENDING), opp_point.z < self_point.z ? btn::DUp : btn::DDown);
        }
        mem_w32(blk(AI_STEP), (u32)(mem_s32(blk(AI_STEP)) + 1));
        return;
    }
    if (step != 1)
        return;
    switch (mem_s32(blk(AI_SIT_SELF))) {
    case 7: case 15: case 20: case 38: case 40: case 59: case 60:
        break;
    case 61:
        if (!(g_ai_opp->location & location::CageWall)) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (g_ai_opp->state == state::CageHang) {
            if (mem_s16(blk(AI_SPIRIT)) >= 51) {
                ai_set_mode(ai_mode::Think);
                return;
            }
        } else if (g_ai_opp->state == state::CageFallOff) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        break;
    default:
        ai_set_mode(ai_mode::Think);
        return;
    }
    if (self->state == state::GroundHoldDefender && (mem_u16(A_SIDE_DPAD + 2u * (u32)mem_s16(blk(AI_ZONE_SELF))) & g_ai_opp->wall_dirs))
        mem_w16(blk(AI_HELD), mem_u16(blk(AI_PENDING)));
    if (ai_mash_roll(ai_struggle_rate(g_ai_blk)))
        mem_w16(blk(AI_PRESSED), btn::A | btn::B | btn::L | btn::R);
}

// N64 0x800FDCD8: mode 3, a run and a running attack.
// - Step 0: not against a down opponent (15) and in the ring or both outside: C-down (run).
// - Step 1: rebounding (4) mode 119; running (2, 5) or its own grapple attempt (11) stays. At the
//   run's step 2:
//   - within 170 a skill roll against a striker or grappler (8 / 11) presses L (the evade);
//   - within 160 of an opponent in a move (action_flags 0x03) or down (15) the running counter
//     (ai_run_counter), else A (the running grapple).
// - Anything else: mode 0.
void ai_mode_3_run_in_and_counter() {
    s32 step = mem_s32(blk(AI_STEP));
    if (step == 0) {
        if (mem_s32(blk(AI_SIT_OPP)) == 15 || !(mem_u16(blk(AI_WHERE)) & 0x101)) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        mem_w16(blk(AI_HELD), btn::CDown);
        mem_w32(blk(AI_STEP), (u32)(step + 1));
        return;
    }
    if (step != 1)
        return;
    s32 own_situation = mem_s32(blk(AI_SIT_SELF));
    if (own_situation == 4) {
        ai_set_mode(ai_mode::StopRun);
        return;
    }
    if (own_situation == 5 || own_situation == 11)
        return;
    if (own_situation != 2) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    if (g_ai_self->state_step != 2)
        return;
    if ((f64)mem_f32(blk(AI_DIST_P)) < 170.0 && chance_check(mem_s32(blk(AI_SKILL)))) {
        s32 opp_situation = mem_s32(blk(AI_SIT_OPP));
        if (opp_situation == 8 || opp_situation == 11) {
            mem_w16(blk(AI_HELD), btn::L);
            return;
        }
    }
    if ((f64)mem_f32(blk(AI_DIST)) < 160.0) {
        if ((g_ai_opp->action_flags & 3) || mem_s32(blk(AI_SIT_OPP)) == 15)
            ai_run_counter();
        else
            mem_w16(blk(AI_HELD), btn::A);
    }
}

// N64 0x800FEE64: mode 10, a run with a planned attack.
// - Step 0: C-down, and the follow-up in +0x10 with its reach in +0xA0:
//   - from the floor at an opponent on the apron (where 0x80) B (175);
//   - armed (no weak-opponent plan) B, or R under the DQ rule (the list block's +0x70);
//   - else the evade direction (ai_run_strike_dir) picks a running move (list 3, the d-pad added for
//     its entries 5 / 6) or, with none, list 2 (flags 1 with the plan or mode flag 0x01, else 2), the
//     reach from the list block entry.
// - Step 1: rebounding (4) mode 119; 5 / 8 stay; anything else but running (2) mode 0. Running, at
//   the run's step 2:
//   - within 170 a skill roll against a striker or grappler: armed all four d-pad bits pressed
//     (0x0F00), else L;
//   - within the reach + 20 of an opponent in a move (action_flags 0x05) the running counter, else the
//     prepared input.
void ai_mode_10_run_and_strike() {
    s32 step = mem_s32(blk(AI_STEP));
    Wrestler *self = g_ai_self;
    if (step == 0) {
        mem_wf32(blk(AI_MODE_DIST), 0.0f);
        mem_w16(blk(AI_HELD), btn::CDown);
        bool weak = mem_u8(A_AI_FINISH_PLAN + (u32)self->slot) != 0;
        if (mem_u16(blk(AI_WHERE)) & 0x80) {
            mem_w16(blk(AI_PENDING), btn::B);
            mem_wf32(blk(AI_MODE_DIST), 175.0f);
        } else if (!weak && (self->weapon_flags & weapon_flags::HoldingWeapon)) {
            mem_w16(blk(AI_PENDING), (g_match_rules & match_rules::Dq) ? btn::R : btn::B);
            mem_w32(blk(AI_MODE_DIST), mem_u32(mem_u32(blk(AI_REACHES)) + 0x70));
        } else {
            s32 dir = ai_run_strike_dir();
            s32 pick_flags = (weak || (mem_u8(blk(AI_FLAGS)) & 1)) ? 1 : 2;
            s32 entry = 0;
            if (dir == -1) {
                mem_w16(blk(AI_PENDING), ai_pick_strike_move(pick_flags, 2, &entry));
            } else {
                mem_w16(blk(AI_PENDING), ai_pick_strike_move(pick_flags, 3, &entry));
                if ((u32)(entry - 5) < 2)
                    mem_w16(blk(AI_HELD), mem_u16(blk(AI_HELD)) | dir8_buttons(dir));
            }
            mem_wf32(blk(AI_MODE_DIST), mem_f32(mem_u32(blk(AI_REACHES)) + 8u * (u32)entry));
        }
        mem_w32(blk(AI_STEP), (u32)(mem_s32(blk(AI_STEP)) + 1));
        return;
    }
    if (step != 1)
        return;
    s32 own_situation = mem_s32(blk(AI_SIT_SELF));
    if (own_situation == 4) {
        ai_set_mode(ai_mode::StopRun);
        return;
    }
    if (own_situation == 5 || own_situation == 8)
        return;
    if (own_situation != 2) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    if (self->state_step != 2)
        return;
    s32 opp_situation = mem_s32(blk(AI_SIT_OPP));
    if ((f64)mem_f32(blk(AI_DIST_P)) < 170.0 && chance_check(mem_s32(blk(AI_SKILL))) && (opp_situation == 8 || opp_situation == 11)) {
        if (self->weapon_flags & weapon_flags::HoldingWeapon)
            mem_w16(blk(AI_PRESSED), btn::DPad);
        else
            mem_w16(blk(AI_HELD), btn::L);
        return;
    }
    if ((f64)mem_f32(blk(AI_DIST)) < (f64)mem_f32(blk(AI_MODE_DIST)) + 20.0) {
        if (g_ai_opp->action_flags & (action_flags::Busy | action_flags::Aerial))
            ai_run_counter();
        else
            mem_w16(blk(AI_HELD), mem_u16(blk(AI_PENDING)));
    }
}

namespace {

enum : u32 {
    AI_RETURN_MODE = offsetof(AiBlock, return_mode),  // s16: the mode to come back to after a detour (modes 94 / 100)
    AI_JOINTS = offsetof(AiBlock, joints),  // u8[6]: the opponent's joints a block watches (mode 47)
    AI_JOINT_COUNT = offsetof(AiBlock, joint_count),  // s16: how many
};


}  // namespace

// N64 0x80104860: mode 47, blocking a strike or a dive.
// - Step 0: against a striker (8) or a diver (25, or 26 in one of the six (state, step) pairs at
//   0x80145ED8; others wait) a block timer (ai_block_timer) and the joints the opponent's move hits
//   with (its record bytes +0x0D-+0x0F; 20 stands for joints 9 and 17); else mode 0.
// - Step 1 (from the same frame): the timer counts down.
//   - At 0 against a striker R (the block).
//   - Against a diver, while every watched joint is still more than 50 above the CPU's joint 5
//     (joints[3], +0x154) the timer waits, else R.
//   - Anything else mode 0.
// - Step 2: mode 0 when no longer blocking (14).
void ai_mode_47_block_dive() {
    s32 step = mem_s32(blk(AI_STEP));
    const Wrestler *o = g_ai_opp;
    if (step == 0) {
        s32 opp_situation = mem_s32(blk(AI_SIT_OPP));
        if (opp_situation == 26) {
            bool found = false;
            for (s32 i = 0; i < 6 && !found; i++)
                found = o->state == mem_s16(0x80145ED8 + 4u * (u32)i) && o->state_step == mem_s16(0x80145EDA + 4u * (u32)i);
            if (!found)
                return;
        } else if (opp_situation != 25 && opp_situation != 8) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        mem_w32(blk(AI_MODE_TIMER), (u32)ai_block_timer());
        mem_w16(blk(AI_JOINT_COUNT), 0);
        for (s32 i = 0; i < 3; i++) {
            u8 joint = mem_u8(o->move + 0x0D + (u32)i);
            s16 n = mem_s16(blk(AI_JOINT_COUNT));
            if (joint == 20) {
                mem_w8(blk(AI_JOINTS) + (u32)n, 9);
                n = (s16)(n + 1);
                mem_w16(blk(AI_JOINT_COUNT), (u16)n);
                mem_w8(blk(AI_JOINTS) + (u32)n, 17);
            } else {
                mem_w8(blk(AI_JOINTS) + (u32)n, joint);
            }
            mem_w16(blk(AI_JOINT_COUNT), (u16)(mem_s16(blk(AI_JOINT_COUNT)) + 1));
        }
        mem_w32(blk(AI_STEP), (u32)(mem_s32(blk(AI_STEP)) + 1));
        step = 1;
    }
    if (step == 1) {
        s32 opp_situation = mem_s32(blk(AI_SIT_OPP));
        s32 timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
        mem_w32(blk(AI_MODE_TIMER), (u32)timer);
        if (opp_situation == 8) {
            if (timer <= 0) {
                mem_w16(blk(AI_HELD), btn::R);
                mem_w32(blk(AI_STEP), (u32)(mem_s32(blk(AI_STEP)) + 1));
            }
            return;
        }
        if (opp_situation != 25 && opp_situation != 26) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (timer > 0)
            return;
        s16 n = mem_s16(blk(AI_JOINT_COUNT));
        s32 above = 0;
        for (s32 i = 0; i < n; i++) {
            s8 joint = mem_s8(blk(AI_JOINTS) + (u32)i);
            // The record's joint numbers address Wrestler +0x114 + 12 x joint (joint 1 is point_120); y at +4.
            f32 joint_y;
            std::memcpy(&joint_y, (const u8 *)o + 0x118 + 12 * joint, 4);
            if ((f64)(f32)(joint_y - g_ai_self->joints[3].y) > 50.0)
                above++;
        }
        if (above == n) {
            mem_w32(blk(AI_MODE_TIMER), (u32)(mem_s32(blk(AI_MODE_TIMER)) + 1));
        } else {
            mem_w16(blk(AI_HELD), btn::R);
            mem_w32(blk(AI_STEP), (u32)(mem_s32(blk(AI_STEP)) + 1));
        }
        return;
    }
    if (step == 2 && mem_s32(blk(AI_SIT_SELF)) != 14)
        ai_set_mode(ai_mode::Think);
}

// N64 0x800FDA7C: mode 2, a grapple with a detour.
// - Step 0, against a dazed opponent (16): in the ring in finisher mode, the opponent facing the CPU
//   goes on to step 1; turned away, with the special trait (attrs +0x3C 0x01 without 0x02): mode 100
//   (coming back to this mode); otherwise, the CPU on the apron with the opponent turned away, mode 0.
// - Step 0, against an opponent slumped in the corner (20): not in finisher mode a 15% roll (no
//   weak-opponent plan) for mode 94; in finisher mode mode 94 when its corner special suits the
//   opponent's side (attrs +0x3C 0x600000: 0x200000 face down, pose_flags 0x01, or 0x400000 face up).
// - Otherwise step 1: A.
// - Step 2: the attempt (0x50) holds A; standing again: mode 1 (at step 1); anything else mode 0.
void ai_mode_2_grapple_approach() {
    s32 step = mem_s32(blk(AI_STEP));
    Wrestler *self = g_ai_self;
    if (step == 1) {
        mem_w16(blk(AI_RETURN_MODE), 0);
        mem_w16(blk(AI_HELD), btn::A);
        mem_w32(blk(AI_STEP), 2);
        return;
    }
    if (step == 2) {
        if (self->state == state::Standing) {
            ai_set_mode(ai_mode::EngageNearbyOpponent);
            mem_w32(blk(AI_STEP), 1);
        } else if (self->state == state::GrappleAttempt) {
            mem_w16(blk(AI_HELD), btn::A);
        } else {
            ai_set_mode(ai_mode::Think);
        }
        return;
    }
    if (step != 0)
        return;
    auto detour = [&](s32 mode) {
        mem_w16(blk(AI_RETURN_MODE), (u16)mem_s32(blk(AI_MODE)));
        ai_set_mode(mode);
    };
    s32 opp_situation = mem_s32(blk(AI_SIT_OPP));
    if (opp_situation == 16) {
        bool tried = false;
        if ((mem_u16(blk(AI_WHERE)) & 0x101) && (self->meter_flags & meter_flags::FinisherMode)) {
            if (ai_faced_by(self, g_ai_opp)) {
                mem_w32(blk(AI_STEP), (u32)(step + 1));
                return;
            }
            u16 special = mem_u16(self->attrs + offsetof(WrestlerAttrs, has_move_b));
            if (!(special & 2) && (special & 1)) {
                detour(100);
                return;
            }
            tried = true;
        }
        (void)tried;
        if (!(mem_u16(blk(AI_WHERE)) & 8) || ai_faced_by(self, g_ai_opp)) {
            mem_w32(blk(AI_STEP), (u32)(step + 1));
            return;
        }
        ai_set_mode(ai_mode::Think);
        return;
    }
    if (opp_situation == 20) {
        if (!(self->meter_flags & meter_flags::FinisherMode)) {
            if (!mem_u8(A_AI_FINISH_PLAN + (u32)self->slot) && chance_check(150)) {
                detour(94);
                return;
            }
        } else {
            u32 corner_special = mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x600000;
            if (corner_special == ((g_ai_opp->pose_flags & pose_flags::FaceDown) ? 0x200000u : 0x400000u)) {
                detour(94);
                return;
            }
        }
    }
    mem_w32(blk(AI_STEP), (u32)(step + 1));
}

// N64 0x80104BB8: mode 48, walking up to a downed opponent: the direction (ai_dir8_to_target), held
// until within reach (its body's distance + 75 when down, 15; else 120), or the opponent's state
// changes, or the CPU stops standing: then mode 0.
void ai_mode_48_approach_downed() {
    s32 step = mem_s32(blk(AI_STEP));
    if (step == 0) {
        mem_w16(blk(AI_PENDING), ai_dir8_to_target());
        mem_w32(blk(AI_STEP), (u32)(step + 1));
        return;
    }
    if (step != 1)
        return;
    f64 reach = 120.0;
    if (mem_s32(blk(AI_SIT_OPP)) == 15) {
        Body body;
        lying_body_axis(g_ai_opp, &body);
        Vec3 self_point = ai_self_point();
        reach = (f64)(f32)((f64)body_radius_toward(&body, &self_point) + 75.0);
    }
    if ((f64)mem_f32(blk(AI_DIST)) < reach)
        ai_set_mode(ai_mode::Think);
    if (mem_s16(blk(AI_OPP_STATE)) != g_ai_opp->state)
        ai_set_mode(ai_mode::Think);
    if (g_ai_self->state != state::Standing)
        ai_set_mode(ai_mode::Think);
    mem_w16(blk(AI_HELD), mem_u16(blk(AI_PENDING)));
}

// N64 0x80103F4C: mode 40, a run: C-down (on the floor toward the opponent's zone side when the zones
// differ, 0x8014D218); while running (2) within 180 the d-pad is pressed (0x0F00: stops the
// run) and mode 119; a rebound (4) mode 119; anything else mode 0.
void ai_mode_40_run() {
    s32 step = mem_s32(blk(AI_STEP));
    if (step == 0) {
        mem_w16(blk(AI_HELD), btn::CDown);
        if (mem_u16(blk(AI_WHERE)) & 0x100) {
            s16 opp_zone = mem_s16(blk(AI_ZONE_OPP));
            if (mem_s16(blk(AI_ZONE_SELF)) != opp_zone)
                mem_w16(blk(AI_HELD), (u16)(mem_u16(A_SIDE_DPAD + 2u * (u32)opp_zone) | btn::CDown));
        }
        mem_w32(blk(AI_STEP), (u32)(step + 1));
        return;
    }
    if (step != 1)
        return;
    s32 own_situation = mem_s32(blk(AI_SIT_SELF));
    if (own_situation != 2) {
        ai_set_mode(own_situation == 4 ? ai_mode::StopRun : ai_mode::Think);
        return;
    }
    if ((f64)mem_f32(blk(AI_DIST_P)) < 180.0) {
        mem_w16(blk(AI_PRESSED), btn::DPad);
        ai_set_mode(ai_mode::StopRun);
    }
}

// N64 0x8010B8B0: mode 119, stopping a run: the d-pad pressed each frame while running (2); a rebound
// (4) keeps the mode; anything else mode 0.
void ai_mode_119_stop_run() {
    s32 own_situation = mem_s32(blk(AI_SIT_SELF));
    if (own_situation == 2)
        mem_w16(blk(AI_PRESSED), btn::DPad);
    else if (own_situation != 4)
        ai_set_mode(ai_mode::Think);
}

// N64 0x8012E198: the direction 0-7 opposite an angle.
s32 angle_dir8_back(s32 angle) { return angle_dir8(angle + 2048); }

// N64 0x80101774: the CPU's lock-up move list (pairs of s16 move, u16 buttons) and its length, by
// the lock-up:
// - In the corner (grapple_flags 0x100): front 0x80145E20 / strong 0x80145E28, rear 0x80145E30 /
//   0x80145E38 (two each).
// - Front: weak 0x80145D9C (8), strong 0x80145DCC (8) or 0x80145DEC (9, with attrs +0x34 0x02).
// - Rear: 0x80145DBC / strong 0x80145E10 (4).
// Renamed 2026-11-03 from ai_lockup_wait_time.
s32 ai_lockup_move_list(u32 *list) {
    u32 lockup_flags = g_ai_self->grapple_flags;
    bool rear = (lockup_flags & grapple_flags::Rear) != 0, strong = (lockup_flags & grapple_flags::Strong) != 0;
    s32 n;
    if (lockup_flags & grapple_flags::CornerSlumped) {
        *list = rear ? (strong ? 0x80145E38 : 0x80145E30) : (strong ? 0x80145E28 : 0x80145E20);
        n = 2;
    } else if (!rear) {
        if (!strong) {
            *list = 0x80145D9C;
            n = 8;
        } else if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleHybrid) {
            *list = 0x80145DEC;
            n = 9;
        } else {
            *list = 0x80145DCC;
            n = 8;
        }
    } else {
        *list = strong ? 0x80145E10 : 0x80145DBC;
        n = 4;
    }
    return n;
}

// N64 0x80101590: mode 26, the lock-up move. Step 0 (still in the lock-up, 13): the planned move's
// buttons with the weak-opponent plan, else 30% the first favourite (record flag 0x8000), else a
// random entry of the list (ai_lockup_move_list) into +0x10. Step 1: pressed and held while the
// lock-up lasts; then mode 0.
void ai_mode_26_lockup_press_move() {
    s32 step = mem_s32(blk(AI_STEP));
    if (step == 1) {
        if (mem_s32(blk(AI_SIT_SELF)) == 13) {
            mem_w16(blk(AI_PRESSED), mem_u16(blk(AI_PENDING)));
            mem_w16(blk(AI_HELD), mem_u16(blk(AI_PENDING)));
            return;
        }
        ai_set_mode(ai_mode::Think);
        return;
    }
    if (step == 2) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    if (step != 0)
        return;
    u32 list = 0;
    s32 n = ai_lockup_move_list(&list);
    if (mem_s32(blk(AI_SIT_SELF)) != 13) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    s32 slot = g_ai_self->slot;
    s32 pick = -1;
    if (mem_u8(A_AI_FINISH_PLAN + (u32)slot)) {
        for (s32 i = 0; i < n; i++)
            if (mem_s16(list + 4u * (u32)i) == mem_s32(A_AI_FINISHER + 4u * (u32)slot)) {
                pick = i;
                break;
            }
    } else if (chance_check(300)) {
        for (s32 i = 0; i < n; i++)
            if (ai_move_flags(mem_s16(list + 4u * (u32)i)) & 0x8000) {
                pick = i;
                break;
            }
    }
    if (pick == -1)
        pick = NM_REM(rand_pool_next(), n);  // n is never 0 (the original traps a division by 0)
    mem_w16(blk(AI_PENDING), mem_u16(list + 4u * (u32)pick + 2));
    mem_w32(blk(AI_STEP), 1);
}

// N64 0x80102C4C: modes 33 / 34, back into the ring from outside (33: onto the apron and through the
// ropes with C-up; 34: from the apron up the corner, C-down).
// - An illegal man in tag (mode flag 0x20) not allowed into the ring (illegal_man_may_be_in_ring) stops on the
//   apron (mode 0), or turns 34 into 33.
// - Step 0: standing (blocking 14 waits; anything else mode 0), not out of the fall: armed it drops
//   the weapon with R unless trait +38 is 3; step 1.
// - Step 1: every 32 frames the d-pad toward the ring centre (angle_dir8_back of its position).
//   - 34 adds C-down and goes to step 2.
//   - 33 presses C-up and holds the d-pad while standing, giving up (mode 0) on the floor against an
//     opponent working on it that dives (25 / 26), is within 170 and on the apron striking (state
//     0x20), or strikes / grapples (8 / 11) nearby.
//   - Climbing (48): 35% another C-up for a legal man in 33, else step 3.
// - Step 2 (34 running): at the run's step 2 within 170 a skill roll against a striker or grappler
//   presses L, else the d-pad + C-down; a rebound (4) mode 119; 5 waits; climbing (48 / 49) step 3.
// - Step 3 (climbing): within 160 of a striker / grappler a skill roll for step 4 (defend) else step 5.
// - Step 4: R (on the apron, or against a striker), L against a grappler.
// - Step 5: waits while climbing; mode 0 after.
void ai_mode_33_apron() {
    Wrestler *self = g_ai_self;
    s32 mode = mem_s32(blk(AI_MODE));
    if ((mem_u8(blk(AI_FLAGS)) & 0x20) && !illegal_man_may_be_in_ring(self->slot)) {
        if (self->location & location::OnApron) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (mode == ai_mode::HeadForRingAlternate) {
            ai_set_mode(ai_mode::HeadForRing);
            return;
        }
    }
    s32 own_situation = mem_s32(blk(AI_SIT_SELF));
    switch (mem_s32(blk(AI_STEP))) {
    case 0:
        if (own_situation != 1) {
            if (own_situation != 14)
                ai_set_mode(ai_mode::Think);
            return;
        }
        if (self->end_flags & end_flags::Out) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        mem_w32(blk(AI_MODE_TIMER), 0);
        if ((self->weapon_flags & weapon_flags::HoldingWeapon) && !(self->weapon_flags & weapon_flags::Ladder) && mem_s8(kTraits[8].global) != 3) {
            mem_w16(blk(AI_HELD), btn::R);
            return;
        }
        mem_w32(blk(AI_STEP), (u32)(mem_s32(blk(AI_STEP)) + 1));
        return;
    case 1: {
        s32 timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
        mem_w32(blk(AI_MODE_TIMER), (u32)timer);
        if (timer <= 0) {
            if (mode < ai_mode::DropOffApron && mode >= ai_mode::HeadForRing)
                mem_w16(blk(AI_PENDING), dir8_buttons(angle_dir8_back(vec_xz_angle(self->pos.x, self->pos.z))));
            if (mem_s32(blk(AI_MODE)) == ai_mode::HeadForRingAlternate) {
                mem_w16(blk(AI_HELD), (u16)(mem_u16(blk(AI_PENDING)) | btn::CDown));
                mem_w32(blk(AI_STEP), (u32)(mem_s32(blk(AI_STEP)) + 1));
                return;
            }
            mem_w32(blk(AI_MODE_TIMER), 32);
        }
        own_situation = mem_s32(blk(AI_SIT_SELF));
        if (own_situation == 1) {
            mem_w16(blk(AI_PRESSED), btn::CUp);
            mem_w16(blk(AI_HELD), mem_u16(blk(AI_PENDING)));
            if ((self->location & location::OnFloor) && g_ai_opp->opponent == self->slot) {
                s32 opp_situation = mem_s32(blk(AI_SIT_OPP));
                if ((u32)(opp_situation - 25) < 2) {
                    ai_set_mode(ai_mode::Think);
                    return;
                }
                if ((f64)mem_f32(blk(AI_DIST_P)) < 170.0) {
                    if (g_ai_opp->state == state::ApronStrikeDownToFloor || ((mem_u16(blk(AI_WHERE)) & 0x101) && (opp_situation == 11 || opp_situation == 8))) {
                        ai_set_mode(ai_mode::Think);
                        return;
                    }
                }
            }
        } else if (own_situation == 48) {
            if (mem_s32(blk(AI_MODE)) == ai_mode::HeadForRing && (self->role_flags & role_flags::Legal) && chance_check(350))
                mem_w16(blk(AI_PRESSED), btn::CUp);
            else
                mem_w32(blk(AI_STEP), 3);
        } else {
            ai_set_mode(ai_mode::Think);
        }
        return;
    }
    case 2:
        switch (own_situation) {
        case 2: {
            s32 opp_situation = mem_s32(blk(AI_SIT_OPP));
            if (self->state_step == 2 && (f64)mem_f32(blk(AI_DIST_P)) < 170.0 && chance_check(mem_s32(blk(AI_SKILL))) &&
                (opp_situation == 8 || opp_situation == 11))
                mem_w16(blk(AI_HELD), btn::L);
            else
                mem_w16(blk(AI_HELD), (u16)(mem_u16(blk(AI_PENDING)) | btn::CDown));
            return;
        }
        case 4: ai_set_mode(ai_mode::StopRun); return;
        case 5: return;
        case 48: case 49:
            mem_w32(blk(AI_STEP), (u32)(mem_s32(blk(AI_STEP)) + 1));
            return;
        default: ai_set_mode(ai_mode::Think); return;
        }
    case 3:
        if (own_situation != 48) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if ((f64)mem_f32(blk(AI_DIST_P)) < 160.0 && (mem_s32(blk(AI_SIT_OPP)) == 11 || mem_s32(blk(AI_SIT_OPP)) == 8))
            mem_w32(blk(AI_STEP), chance_check(mem_s32(blk(AI_SKILL))) ? 4 : 5);
        return;
    case 4:
        if (own_situation != 48) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (self->location & location::OnApron) {
            mem_w16(blk(AI_HELD), btn::R);
            return;
        }
        if (mem_s32(blk(AI_SIT_OPP)) == 11)
            mem_w16(blk(AI_HELD), btn::L);
        if (mem_s32(blk(AI_SIT_OPP)) == 8)
            mem_w16(blk(AI_HELD), btn::R);
        return;
    case 5:
        if (own_situation != 48)
            ai_set_mode(ai_mode::Think);
        return;
    default:
        return;
    }
}

namespace {

enum : u32 {
    AI_STICK_PENDING = offsetof(AiBlock, stick_pending),  // s8: the stick y a mode will push (mode 25: 80 for a special)
};

}  // namespace

// N64 0x801009B0: mode 25, the lock-up choice (written from the pseudocode, then checked branch by
// branch against the asm, 2026-11-03).
// - Step 0: a wait of base +- spread frames (by size class attrs +0x15 / 3: 0x80145D84 / 0x80145D90;
//   15 +- 7 against a finisher-mode opponent; 10% 15 +- 5).
// - Step 1 (still locked up, 13): when the wait is over (with the weak-opponent plan
//   ai_lockup_special comes first, and nothing below runs if it acts):
//   - Not a strong grapple started in finisher mode (grapple_flags 0x05 both):
//     - 10% L outside the rope / corner kinds (step 3, the side switch);
//     - in the corner from the front L by the favourites of moves 178 / 179 / 204 (30%, else 10%)
//       then mode 0;
//     - across the ropes C-down (30%, strong 15%) or A;
//     - in the corner from behind mode 26, from the front with mode flag 0x10 a 5% C-down (not
//       strong) else 26;
//     - from the front with mode flag 0x10: backstage 80% toward an arena target (ai_arena_target),
//       the ropes (ai_lockup_ropes), the corner finisher direction (ai_lockup_finisher: mode 117),
//       7.5% a free direction, in a cage 50% C-right, 25% a direction move;
//     - then (front) strong with attrs +0x34 0x02 70% B, else mode 26;
//     - from behind the rear hold check (mode 111), the carry check (112), else 26.
//   - A strong grapple started in finisher mode:
//     - with both or neither of the front / rear specials (attrs +0x3C 0x01 / 0x02) 20% L (step 3);
//     - else by kind the special (stick pending 80) when its bit is set (corner front 0x20 / rear
//       0x40, apron defender 0x80, apron attacker 0x100, open: front 0x01 / rear 0x02), A otherwise
//       on the apron, A+B (the finisher input) 10% at an opponent below 10 spirit, attrs +0x34 0x02
//       70% B, else 26.
// - Step 2: pushes the pending stick and presses / holds the pending buttons while locked up (during
//   its push across the ropes, 32, it waits).
// - Steps 3 / 4: wait out the side switch (state_step 10 and back).
void ai_mode_25_lockup_choose() {
    Wrestler *self = g_ai_self;
    s32 step = mem_s32(blk(AI_STEP));
    auto next_step = [&]() { mem_w32(blk(AI_STEP), (u32)(mem_s32(blk(AI_STEP)) + 1)); };
    auto pend = [&](u16 buttons) {
        mem_w16(blk(AI_PENDING), buttons);
        next_step();
    };
    auto special = [&]() {
        mem_w8(blk(AI_STICK_PENDING), 80);
        next_step();
    };
    auto press_l = [&]() {
        mem_w16(blk(AI_PRESSED), btn::L);
        mem_w16(blk(AI_HELD), btn::L);
        mem_w32(blk(AI_STEP), 3);
    };
    switch (step) {
    case 0: {
        mem_w8(blk(AI_STICK_PENDING), 0);
        mem_w16(blk(AI_PENDING), 0);
        s32 base = 15, spread;
        if (g_ai_opp->meter_flags & meter_flags::FinisherMode) {
            spread = 7;
        } else {
            s32 size_class = mem_s8(self->attrs + offsetof(WrestlerAttrs, weight_class)) / 3;
            base = mem_s16(0x80145D84 + 2u * (u32)size_class);
            spread = mem_s16(0x80145D90 + 2u * (u32)size_class);
            if (chance_check(100)) {
                base = 15;
                spread = 5;
            }
        }
        s32 roll = rand_pool_next();
        next_step();
        mem_w32(blk(AI_MODE_TIMER), (u32)(base + NM_REM(roll, 2 * spread) - spread));
        return;
    }
    case 1: {
        if (mem_s32(blk(AI_SIT_SELF)) != 13) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        s32 timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
        mem_w32(blk(AI_MODE_TIMER), (u32)timer);
        if (timer >= 0 || (mem_u8(A_AI_FINISH_PLAN + (u32)self->slot) && ai_lockup_special()))
            return;
        u32 flags = self->grapple_flags;
        u16 specials = mem_u16(self->attrs + offsetof(WrestlerAttrs, has_move_b));
        auto low_spirit_ab = [&]() { return chance_check(mem_s16(blk(AI_OPP_SPIRIT)) < 10 ? 100 : 0) != 0; };
        if ((flags & (grapple_flags::FinisherMode | grapple_flags::Strong)) != (grapple_flags::FinisherMode | grapple_flags::Strong)) {
            if (chance_check(100) && !(self->grapple_flags & (grapple_flags::CornerSlumped | grapple_flags::DefenderOnApron | grapple_flags::AttackerOnApron))) {
                press_l();
                return;
            }
            if ((self->grapple_flags & (grapple_flags::Rear | grapple_flags::CornerSlumped)) == grapple_flags::CornerSlumped) {
                s32 chance = ((ai_move_flags(178) | ai_move_flags(179) | ai_move_flags(204)) & 0x8000) ? 300 : 100;
                if (chance_check(chance)) {
                    mem_w16(blk(AI_PRESSED), btn::L);
                    mem_w16(blk(AI_HELD), btn::L);
                    ai_set_mode(ai_mode::Think);
                    return;
                }
            }
            flags = self->grapple_flags;
            if (flags & (grapple_flags::DefenderOnApron | grapple_flags::AttackerOnApron)) {
                if (chance_check((flags & grapple_flags::Strong) ? 150 : 300))
                    pend(btn::CDown);
                else
                    pend(btn::A);
                return;
            }
            if (flags & grapple_flags::CornerSlumped) {
                if (!(flags & grapple_flags::Rear) && (mem_u8(blk(AI_FLAGS)) & 0x10) && chance_check((flags & grapple_flags::Strong) ? 0 : 50)) {
                    pend(btn::CDown);
                    return;
                }
                ai_set_mode(ai_mode::LockupPressMove);
                return;
            }
            if (!(flags & grapple_flags::Rear)) {
                if (mem_u8(blk(AI_FLAGS)) & 0x10) {
                    if (mem_s32(A_ARENA) >= arena_id::FirstBackstage && chance_check(800)) {
                        pend((u16)(dir8_buttons(ai_arena_target()) | btn::CDown));
                        return;
                    }
                    if (ai_lockup_ropes())
                        return;
                    bool free_try = !(self->grapple_flags & grapple_flags::Strong);
                    if (!free_try) {
                        s32 finisher_dir = ai_lockup_finisher();
                        if (finisher_dir != -1) {
                            mem_w16(blk(AI_PENDING), (u16)(mem_u16(A_CORNER_DPAD + 2u * (u32)finisher_dir) | btn::CDown));
                            ai_set_mode(ai_mode::LockupReact);
                            return;
                        }
                        free_try = !(self->grapple_flags & grapple_flags::Strong);
                    }
                    if (free_try && chance_check(75)) {
                        pend((u16)(dir8_buttons(ai_lockup_free_dir()) | btn::CDown));
                        return;
                    }
                    if ((g_match_type & match_type::Cage) && chance_check(500)) {
                        pend(btn::CRight);
                        return;
                    }
                    if (chance_check(250)) {
                        pend((u16)(mem_u16(A_SIDE_DPAD + 2u * (u32)ai_lockup_dir_move()) | btn::CDown));
                        return;
                    }
                }
                u32 flags_now = self->grapple_flags;
                if (!(flags_now & grapple_flags::Rear)) {
                    if ((flags_now & grapple_flags::Strong) && (mem_u32(self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleHybrid) && chance_check(700))
                        pend(btn::B);
                    else
                        ai_set_mode(ai_mode::LockupPressMove);
                    return;
                }
            }
            if (ai_lockup_rear_hold_check())
                ai_set_mode(ai_mode::LockupRearHold);
            else
                ai_set_mode(ai_lockup_carry_check() ? ai_mode::LockupCarry : ai_mode::LockupPressMove);
            return;
        }
        bool ruled_out = ((!(specials & 1) || !(specials & 2)) && (mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x30000));
        if (!ruled_out && chance_check(200) && !(self->grapple_flags & (grapple_flags::CornerSlumped | grapple_flags::DefenderOnApron | grapple_flags::AttackerOnApron))) {
            press_l();
            return;
        }
        u32 flags_now = self->grapple_flags;
        if (flags_now & grapple_flags::CornerSlumped) {
            if (low_spirit_ab()) {
                pend(btn::A | btn::B);
                return;
            }
            if (specials & ((self->grapple_flags & grapple_flags::Rear) ? 0x40 : 0x20))
                special();
            else
                ai_set_mode(ai_mode::LockupPressMove);
            return;
        }
        if (flags_now & grapple_flags::DefenderOnApron) {
            if (specials & 0x80)
                special();
            else
                pend(btn::A);
            return;
        }
        if (flags_now & grapple_flags::AttackerOnApron) {
            if (specials & 0x100)
                special();
            else
                pend(btn::A);
            return;
        }
        if (!(mem_u32(self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleHybrid) || (flags_now & grapple_flags::Rear) || !chance_check(700)) {
            if (low_spirit_ab()) {
                pend(btn::A | btn::B);
                return;
            }
            if (specials & ((self->grapple_flags & grapple_flags::Rear) ? 2 : 1))
                special();
            else
                ai_set_mode(ai_mode::LockupPressMove);
            return;
        }
        pend(btn::B);
        return;
    }
    case 2: {
        s32 own_sit = mem_s32(blk(AI_SIT_SELF));
        if (own_sit == 13) {
            mem_w8(blk(AI_STICK_Y), mem_u8(blk(AI_STICK_PENDING)));
            mem_w16(blk(AI_PRESSED), mem_u16(blk(AI_PENDING)));
            mem_w16(blk(AI_HELD), mem_u16(blk(AI_PENDING)));
        } else if (own_sit != 32) {
            ai_set_mode(ai_mode::Think);
        }
        return;
    }
    case 3:
        if (mem_s32(blk(AI_SIT_SELF)) != 13) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (self->state_step >= 10)
            next_step();
        return;
    case 4:
        if (mem_s32(blk(AI_SIT_SELF)) != 13) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (self->state_step < 10)
            mem_w32(blk(AI_STEP), 0);
        return;
    default:
        return;
    }
}

// N64 0x80103AA8: mode 39, walking to the opponent (round a wall), taking the ring steps on the way.
// - Step 0 (standing): when a wall lies between it and the opponent (nearest_segment_along) a
//   detour: toward the centre along x and along z (300 units), keeping the axis with the longer free
//   run, for r & 0x1D frames; else the direction to the target (ai_dir8_to_target) for r & 0x16
//   frames.
// - Step 1 (standing, while the time lasts):
//   - within 180 (no detour) or the opponent's state changing ends it;
//   - on the floor walking straight into a wall ends it;
//   - in a zone of the ring steps (46-48, 51-53) or of the two boxes in backstage area 24 (188-195), not
//     under the DQ rule, it heads for the zone's centre and presses C-left (lift them, 0x8C);
//   - the d-pad is held, both on the floor toward the opponent's zone side;
//   - a detour, or backstage / on a raised place, adds C-up.
void ai_mode_39_walk_to_opponent() {
    Wrestler *self = g_ai_self;
    s32 step = mem_s32(blk(AI_STEP));
    if (step == 0) {
        if (mem_s32(blk(AI_SIT_SELF)) != 1) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        mem_w16(blk(AI_HELD), 0);
        Vec3 probe = {g_ai_opp->pos.x - self->pos.x, 0.0f, g_ai_opp->pos.z - self->pos.z};
        f32 dx = 0.0f, dz = 0.0f;
        s32 segment = 0;
        if (nearest_segment_along(self, &probe, &dx, &segment)) {
            mem_w16(blk(AI_PENDING), 0);
            probe.z = 0.0f;
            if (self->pos.x < 0.0f) {
                probe.x = 300.0f;
                mem_w16(blk(AI_PENDING), btn::DRight);
            } else {
                probe.x = -300.0f;
                mem_w16(blk(AI_PENDING), btn::DLeft);
            }
            if (!nearest_segment_along(self, &probe, &dx, &segment))
                dx = 300.0f;
            probe.x = 0.0f;
            if (self->pos.z < 0.0f) {
                probe.z = 300.0f;
                mem_w16(blk(AI_PENDING), mem_u16(blk(AI_PENDING)) | btn::DUp);
            } else {
                probe.z = -300.0f;
                mem_w16(blk(AI_PENDING), mem_u16(blk(AI_PENDING)) | btn::DDown);
            }
            if (!nearest_segment_along(self, &probe, &dz, &segment))
                dz = 300.0f;
            mem_w16(blk(AI_PENDING), mem_u16(blk(AI_PENDING)) & (dz < dx ? btn::DLeft | btn::DRight : btn::DUp | btn::DDown));
            mem_w32(blk(AI_MODE_TIMER), (u32)(rand_pool_next() & 0x1D));
            mem_w32(blk(AI_MODE_VALUE), 1);
        } else {
            mem_w16(blk(AI_PENDING), ai_dir8_to_target());
            mem_w32(blk(AI_MODE_TIMER), (u32)(rand_pool_next() & 0x16));
            mem_w32(blk(AI_MODE_VALUE), 0);
        }
        mem_w32(blk(AI_STEP), (u32)(mem_s32(blk(AI_STEP)) + 1));
        return;
    }
    if (step != 1)
        return;
    s32 timer = 0;
    if (mem_s32(blk(AI_SIT_SELF)) == 1) {
        timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
        mem_w32(blk(AI_MODE_TIMER), (u32)timer);
    }
    if (mem_s32(blk(AI_SIT_SELF)) != 1 || timer <= 0) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    if ((f64)mem_f32(blk(AI_DIST_P)) < 180.0 && !mem_s32(blk(AI_MODE_VALUE)))
        ai_set_mode(ai_mode::Think);
    if (mem_s16(blk(AI_OPP_STATE)) != g_ai_opp->state)
        ai_set_mode(ai_mode::Think);
    if ((self->location & location::OnFloor) && !mem_s32(blk(AI_MODE_VALUE)) && self->wall_dirs) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    if (!(g_match_rules & match_rules::Dq) && self->zone_info) {
        u16 zone_id = mem_u16(self->zone_info + 0x24);
        if ((u32)(zone_id - 46) < 3 || (u32)(zone_id - 51) < 3 || (u32)(zone_id - 188) < 8) {
            Vec3 here = {self->pos.x, 0.0f, self->pos.z};
            Vec3 centre = {(f32)(mem_s16(self->zone_info) + mem_s16(self->zone_info + 6)) * 0.5f, 0.0f,
                           (f32)(mem_s16(self->zone_info + 4) + mem_s16(self->zone_info + 10)) * 0.5f};
            mem_w16(blk(AI_PENDING), dir8_buttons(dir8_to(&here, &centre)));
            mem_w16(blk(AI_PRESSED), mem_u16(blk(AI_PRESSED)) | btn::CLeft);
        }
    }
    mem_w16(blk(AI_HELD), mem_u16(blk(AI_PENDING)));
    if (mem_u16(blk(AI_WHERE)) & 0x100) {
        if (!mem_s32(blk(AI_MODE_VALUE))) {
            s16 opp_zone = mem_s16(blk(AI_ZONE_OPP));
            if (mem_s16(blk(AI_ZONE_SELF)) != opp_zone)
                mem_w16(blk(AI_HELD), mem_u16(A_SIDE_DPAD + 2u * (u32)opp_zone));
        }
    }
    if (!mem_s32(blk(AI_MODE_VALUE)))
        return;
    if (mem_s32(A_ARENA) >= arena_id::FirstBackstage || (self->location & location::Place40))
        mem_w16(blk(AI_PRESSED), mem_u16(blk(AI_PRESSED)) | btn::CUp);
}

namespace {

// N64 0x800FCEFC: ai_set_mode, but mode flag 0x02 instead of 0x01 (ai_try_running_attack's second kind).
void ai_set_mode_b(s32 mode) {
    mem_w32(blk(AI_MODE), (u32)mode);
    mem_w32(blk(AI_STEP), 0);
    mem_w32(blk(AI_SUB_STEP), 0);
    mem_w8(blk(AI_FLAGS), mem_u8(blk(AI_FLAGS)) & 0xFC);
    mem_w16(blk(AI_OPP_STATE), (u16)g_ai_opp->state);
    mem_w8(blk(AI_FLAGS), mem_u8(blk(AI_FLAGS)) | 2);
}

// N64 0x800F2968: the CPU runs at the opponent: for a strike (mode 10) or the running grapple (mode 3).
// - In the ring (or both outside), unarmed, with the running-grapple trait (attrs +0x38 0x1800000), by
//   its favourites (any of the four moves at 0x801453B4: 80%; of the two at 0x801453BC: 20%; both:
//   50%; neither: trait +34's 0x801453C0) the run with a planned attack (mode 10; kind bit 0x02 sets
//   it with mode flag 0x02), else the run that ends in A, the running grapple (3).
// - Armed, outside, or without the trait: mode 10.
void ai_try_running_attack(s32 kind) {
    if (!(mem_u16(blk(AI_WHERE)) & 0x101) || (g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) || !(mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x1800000)) {
        ai_set_mode(ai_mode::RunAndStrike);
        return;
    }
    s32 favourites = 0;
    for (s32 i = 0; i < 4; i++)
        if (ai_move_flags(mem_s16(0x801453B4 + 2u * (u32)i)) & 0x8000) {
            favourites = 1;
            break;
        }
    for (s32 i = 0; i < 2; i++)
        if (ai_move_flags(mem_s16(0x801453BC + 2u * (u32)i)) & 0x8000) {
            favourites += 2;
            break;
        }
    s32 chance = (favourites == 1) ? 800 : (favourites == 2) ? 200 : (favourites == 3) ? 500 : mem_s16(0x801453C0 + 2u * (u32)(s32)mem_s8(kTraits[4].global));
    if (!chance_check(chance)) {
        ai_set_mode(ai_mode::RunInAndCounter);
        return;
    }
    if (kind & 2)
        ai_set_mode_b(ai_mode::RunAndStrike);
    else
        ai_set_mode(ai_mode::RunAndStrike);
}

// N64 0x800FD934: the d-pad bits toward the opponent (the CPU's point copies).
u16 ai_dir8_to_target() {
    Vec3 self_point = ai_self_point(), opp_point = ai_opp_point();
    return dir8_buttons(dir8_to(&self_point, &opp_point));
}

// N64 0x800F28E0: a roll on the opponent's perceived health (clamped 100-250) x 0.004 x 100 x 10:
// 40-100% (more likely against a healthier opponent).
s32 ai_chance_by_opp_health() {
    s32 health = mem_s16(blk(AI_OPP_HEALTH));
    if (health >= 251)
        health = 250;
    if (health < 100)
        health = 100;
    f32 percent = (f32)((f64)((f32)health * 0.004f) * 100.0);
    return chance_check((s32)(percent * 10.0f)) ? 1 : 0;
}

// N64 0x800FD694: 1 when b faces a (b's facing within 90 degrees of the direction from b toward a:
// |angle_diff(angle a -> b, b's facing)| >= 1024). Renamed 2026-11-03 from ai_angle_off_facing.
s32 ai_faced_by(const Wrestler *a, const Wrestler *b) {
    return abs_i(angle_diff(angle_to(&a->point_120, &b->point_120), b->facing)) >= 1024 ? 1 : 0;
}

// N64 0x800F25D4: the standing engage roll.
// - Chance A = skill x the trait +37 rate (0x801453A0) x 1.2, x 1.75 in finisher mode, x 1.5 with
//   SPECIAL, x 1.25 against an opponent on the apron under the over-the-top rules, x 1.15 / x 1.3 on
//   the floor with trait +38 2 / 3, x 1.5 when the opponent is not facing it.
// - Chance B = trait +34's 0x80145394 (+50 against an opponent on the apron).
// - An opponent in a hold forces A 100 and B 1000.
// - Passing A then B: a strike (6 if ai_chance_by_opp_health, else 9).
// - A only: the grapple modes (1 if the health roll, else 2).
// - Failing A: in a meter mode 48 on another A roll else 39, otherwise 41 / 32 on skill.
// - Under over-the-top rules with the opponent on the apron only A then B (6 / 9) or 1, else nothing.
void ai_decide_engage_chance() {
    u8 ee_flags = g_ai_self->meter_flags;
    s32 chance_a = (s16)(s32)((f64)((f32)mem_s32(blk(AI_SKILL)) * mem_f32(0x801453A0 + 4u * (u32)(s32)mem_s8(kTraits[7].global))) * 1.2);
    if (ee_flags & meter_flags::FinisherMode)
        chance_a = (s32)((f64)chance_a * 1.75);
    if (ee_flags & meter_flags::Special)
        chance_a = (s32)((f64)chance_a * 1.5);
    if ((mem_u16(blk(AI_WHERE)) & 2) && (mem_u8(blk(AI_FLAGS)) & 0x40))
        chance_a = (s32)((f64)chance_a * 1.25);
    if (g_ai_self->location & location::OnFloor) {
        if (mem_s8(kTraits[8].global) == 2)
            chance_a = (s32)((f64)chance_a * 1.15);
        if (mem_s8(kTraits[8].global) == 3)
            chance_a = (s32)((f64)chance_a * 1.3);
    }
    if (!ai_faced_by(g_ai_self, g_ai_opp))
        chance_a = (s32)((f64)chance_a * 1.5);
    s32 chance_b = mem_s16(0x80145394 + 2u * (u32)(s32)mem_s8(kTraits[4].global));
    if (mem_u16(blk(AI_WHERE)) & 2)
        chance_b += 50;
    if (g_ai_opp->action_flags & action_flags::InHold) {
        chance_a = 100;
        chance_b = 1000;
    }
    bool apron_rule = (mem_u8(blk(AI_FLAGS)) & 0x40) && (mem_u16(blk(AI_WHERE)) & 2);
    if (!apron_rule) {
        s32 mode;
        if (chance_check(chance_a)) {
            if (chance_check(chance_b))
                mode = ai_chance_by_opp_health() ? ai_mode::Strike : ai_mode::StrikeThenFollowUp;
            else
                mode = ai_chance_by_opp_health() ? ai_mode::EngageNearbyOpponent : ai_mode::GrappleApproach;
        } else if (g_ai_self->meter_flags & (meter_flags::Special | meter_flags::FinisherMode)) {
            mode = chance_check(chance_a) ? ai_mode::WalkToDownedOpponent : ai_mode::WalkToOpponentRoundWalls;
        } else {
            mode = chance_check(mem_s32(blk(AI_SKILL))) ? ai_mode::WalkTowardOpponent : ai_mode::WaitAndWatch;
        }
        ai_set_mode(mode);
        return;
    }
    if (chance_check(chance_a))
        ai_set_mode(chance_check(chance_b) ? (ai_chance_by_opp_health() ? ai_mode::Strike : ai_mode::StrikeThenFollowUp) : ai_mode::EngageNearbyOpponent);
}

}  // namespace

namespace {

// The AI's trait tables (offsets from g_ai_mode_tables, 0x80145298) by a trait level.
s32 ai_trait_s16(u32 off, s32 trait) { return mem_s16(A_AI_MODE_TABLES + off + 2u * (u32)(s32)mem_s8(kTraits[trait].global)); }
f32 ai_trait_f32(u32 off, s32 trait) { return mem_f32(A_AI_MODE_TABLES + off + 4u * (u32)(s32)mem_s8(kTraits[trait].global)); }

// The "losing CPU" condition of several deciders: levels 5-6 against a role_flags 0x08 opponent 41+
// healthier (perceived).
bool ai_losing_boost() {
    s32 lvl = mem_s32(blk(AI_LEVEL));
    return lvl <= cpu_level::Level6 && lvl >= cpu_level::Level5 && (g_ai_opp->role_flags & role_flags::CpuControlled) && mem_s16(blk(AI_OPP_HEALTH)) - mem_s16(blk(AI_HEALTH)) >= 41;
}

// N64 0x800F6D30: close quarters when the opponent is working on the CPU (its opponent is the
// CPU).
// - A running opponent (grapple_flags 0x40) within 170 on a skill roll: by the trait +36 x +37 chance
//   (tables +944 / +924) the counter mode 42, else 21.
// - Otherwise by the perceived distance:
//   - beyond 200 30% ai_try_running_attack(2), else the list +744;
//   - 175-200 the trait chance picks list +820, else +776;
//   - within 175 the losing CPU list +904, else a roll on (skill + own spirit) x 1.2 x the trait +37
//     rate x the trait +36 value: list +884, else +864.
void ai_decide_close() {
    if (g_ai_opp->opponent != g_ai_self->slot)
        return;
    s32 trait_chance = (s32)((f32)ai_trait_s16(944, 6) * ai_trait_f32(924, 7));
    if ((g_ai_opp->grapple_flags & grapple_flags::Running) && chance_check(mem_s32(blk(AI_SKILL))) && (f64)mem_f32(blk(AI_DIST_P)) < 170.0) {
        ai_set_mode(chance_check(trait_chance) ? ai_mode::GrappleEvade : ai_mode::PressLButton);
        return;
    }
    f64 dist = (f64)mem_f32(blk(AI_DIST_P));
    u32 list;
    if (dist > 200.0) {
        if (chance_check(300)) {
            ai_try_running_attack(2);
            return;
        }
        list = 744;
    } else if (dist > 175.0) {
        list = chance_check(trait_chance) ? 820 : 776;
    } else if (ai_losing_boost()) {
        list = 904;
    } else {
        s32 chance = (s32)((f64)(mem_s32(blk(AI_SKILL)) + mem_s16(blk(AI_SPIRIT))) * 1.2 * (f64)ai_trait_f32(924, 7)) *
                     ai_trait_s16(944, 6);
        list = chance_check(chance) ? 884 : 864;
    }
    ai_pick_mode_weighted(A_AI_MODE_TABLES + list);
}

// N64 0x800F6FA4: when the opponent works on the CPU.
// - Against a running shoulder block (state 0x07) the trait +35 chance (+1028; x 1.3 below 100
//   health, else x 1.15): block (47), else 46.
// - Beyond 200: the trait +35 x +37 chance (+1036 / +1008) the list +976, else 20%
//   ai_try_running_attack(2), else +952.
// - Closer: 101+ healthier (not level 6) a 60% wait (32); then a roll on (skill + own spirit) x 1.2 x
//   the trait +37 rate (x 1.2 against 35 / 38, x 1.35 against 39; 1000 for a losing CPU): the trait
//   +35 chance (0x8014569C against an armed opponent, else +1036) to block (47), else 46.
void ai_decide_opponent_focused() {
    const Wrestler *o = g_ai_opp;
    if (o->opponent != g_ai_self->slot)
        return;
    if (o->state == state::RunningShoulderBlock) {
        f64 scale = (mem_s16(blk(AI_OPP_HEALTH)) < 100) ? 1.3 : 1.15;
        ai_set_mode(chance_check((s32)((f64)ai_trait_s16(1028, 5) * scale)) ? ai_mode::BlockDive : ai_mode::HoldBlock);
        return;
    }
    if ((f64)mem_f32(blk(AI_DIST_P)) > 200.0) {
        if (chance_check((s32)((f32)ai_trait_s16(1036, 5) * ai_trait_f32(1008, 7))))
            ai_pick_mode_weighted(A_AI_MODE_TABLES + 976);
        else if (chance_check(200))
            ai_try_running_attack(2);
        else
            ai_pick_mode_weighted(A_AI_MODE_TABLES + 952);
        return;
    }
    if (mem_s32(blk(AI_LEVEL)) != cpu_level::Level6 && mem_s16(blk(AI_HEALTH)) - mem_s16(blk(AI_OPP_HEALTH)) >= 101 && chance_check(600)) {
        ai_set_mode(ai_mode::WaitAndWatch);
        return;
    }
    s32 chance = (s32)((f64)(mem_s32(blk(AI_SKILL)) + mem_s16(blk(AI_SPIRIT))) * 1.2 * (f64)ai_trait_f32(1008, 7));
    if (o->state == state::WeaponSwingLight || o->state == state::StrongStrike)
        chance = (s32)((f64)chance * 1.2);
    else if (o->state == state::WeaponSwingHard)
        chance = (s32)((f64)chance * 1.35);
    if (ai_losing_boost())
        chance = 1000;
    if (!chance_check(chance))
        return;
    s32 block_chance = (o->weapon_flags & weapon_flags::HoldingWeapon) ? mem_s16(0x8014569C + 2u * (u32)(s32)mem_s8(kTraits[5].global)) : ai_trait_s16(1036, 5);
    ai_set_mode(chance_check(block_chance) ? ai_mode::BlockDive : ai_mode::HoldBlock);
}

// N64 0x800F7318: with SPECIAL the taunt (50); beyond 170 a skill roll for a running attack, else walk
// up (48); 160-170 walk up; closer the trait +34 chance (x 10, +1068) picks list +1044, else +1056.
void ai_decide_far() {
    if (g_ai_self->meter_flags & meter_flags::Special) {
        ai_set_mode(ai_mode::TauntForFinisherMode);
        return;
    }
    f64 dist = (f64)mem_f32(blk(AI_DIST_P));
    if (dist > 170.0) {
        if (chance_check(mem_s32(blk(AI_SKILL))))
            ai_try_running_attack(1);
        else
            ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    if (dist >= 160.0) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    ai_pick_mode_weighted(A_AI_MODE_TABLES + (chance_check(10 * ai_trait_s16(1068, 4)) ? 1044u : 1056u));
}

}  // namespace

namespace {

// N64 0x800F7400: ai_decide_far with a skill roll first (failing it: walk up, 48): with SPECIAL the
// taunt (50); beyond 170 a skill roll for a running attack, else 48; 160-170 48; closer the trait +34
// chance (x 10, +1104) picks list +1080, else +1092.
void ai_decide_far_b() {
    if (g_ai_self->meter_flags & meter_flags::Special) {
        ai_set_mode(ai_mode::TauntForFinisherMode);
        return;
    }
    if (!chance_check(mem_s32(blk(AI_SKILL)))) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    f64 dist = (f64)mem_f32(blk(AI_DIST_P));
    if (dist > 170.0) {
        if (chance_check(mem_s32(blk(AI_SKILL))))
            ai_try_running_attack(1);
        else
            ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    if (dist > 160.0) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    ai_pick_mode_weighted(A_AI_MODE_TABLES + (chance_check(10 * ai_trait_s16(1104, 4)) ? 1080u : 1092u));
}

// N64 0x800F7508: with SPECIAL the taunt (50); else a skill roll for list +1136 within 160, +1116
// beyond (nothing when it fails).
void ai_decide_close_b() {
    if (g_ai_self->meter_flags & meter_flags::Special) {
        ai_set_mode(ai_mode::TauntForFinisherMode);
        return;
    }
    u32 list = ((f64)mem_f32(blk(AI_DIST_P)) <= 160.0) ? 1136u : 1116u;
    if (chance_check(mem_s32(blk(AI_SKILL))))
        ai_pick_mode_weighted(A_AI_MODE_TABLES + list);
}

// N64 0x800F7DB0: the far decision (1 when it chose, only beyond 200).
// - Beyond 250 the trait +39 chance (0x801457B0) to taunt (49).
// - An opponent down (15, 16, 19), or the CPU in SPECIAL or finisher mode: the size-class chance (0x801457A8 by
//   attrs +0x15 / 3) to run at it (40), else walk up (48).
// - In a tag match after the first minute, both legal and in the ring, the opponent's partner on the
//   apron and the opponent in its own corner's quarter: a skill roll and the size chance + 450: 75%
//   ai_try_running_attack(1), else run (40).
// - Then ai_decide_vs_down_b; against a finisher-mode opponent walk up (41); beyond 250 in the ring
//   the size chance / 5 to run (40); else the list 0x80145794.
s32 ai_decide_at_distance() {
    f64 dist = (f64)mem_f32(blk(AI_DIST_P));
    if (!(dist > 200.0))
        return 0;
    if (dist > 250.0 && chance_check(mem_s16(0x801457B0 + 2u * (u32)(s32)mem_s8(kTraits[9].global)))) {
        ai_set_mode(ai_mode::Taunt);
        return 1;
    }
    s32 size = mem_s16(0x801457A8 + 2u * (u32)(mem_s8(g_ai_self->attrs + offsetof(WrestlerAttrs, weight_class)) / 3));
    s32 opp_sit = mem_s32(blk(AI_SIT_OPP));
    if ((u32)(opp_sit - 15) < 2 || opp_sit == 19 || (g_ai_self->meter_flags & (meter_flags::Special | meter_flags::FinisherMode))) {
        ai_set_mode(chance_check(size) ? ai_mode::Run : ai_mode::WalkToDownedOpponent);
        return 1;
    }
    const Wrestler *opp = g_ai_opp;
    const Wrestler *opp_partner = &g_wrestlers[opp->partner];
    if (g_match_clock[0] > 0 && (g_match_type & match_type::Tag) && !(g_match_rules & match_rules::NoTag) && (mem_u16(blk(AI_WHERE)) & 1) &&
        (opp_partner->location & location::OnApron) && (g_ai_self->role_flags & role_flags::Legal) && (opp->role_flags & role_flags::Legal) &&
        mem_s16(blk(AI_QUAD_OPP)) == ((opp->slot & 2) ? ring_corner::FarRight : ring_corner::NearLeft) && chance_check(mem_s32(blk(AI_SKILL))) &&
        chance_check(size + 450)) {
        if (chance_check(750))
            ai_try_running_attack(1);
        else
            ai_set_mode(ai_mode::Run);
        return 1;
    }
    if (ai_decide_vs_down_b())
        return 1;
    if (opp->meter_flags & meter_flags::FinisherMode) {
        ai_set_mode(ai_mode::WalkTowardOpponent);
        return 1;
    }
    if ((f64)mem_f32(blk(AI_DIST_P)) > 250.0 && (mem_u16(blk(AI_WHERE)) & 1) && chance_check((s16)(size / 5))) {
        ai_set_mode(ai_mode::Run);
        return 1;
    }
    ai_pick_mode_weighted(0x80145794);
    return 1;
}

}  // namespace

namespace {


// N64 0x800F87A8: a move on a downed opponent (1 when it chose).
// - A skill roll.
// - Then by the opponent's health (perceived; under 100 the traits +31 / +26, else +30 / +25, for
//   down 15 / dazed or lying 16 / 19) a roll of 50 per mille (500 with that trait at 2).
// - Then in finisher mode with the turnbuckle dive for it (has-move bits attrs +0x3C: 0x400, move 262,
//   down; 0x200, move 257, dazed / lying) a corner climb (ai_try_corner_climb, mode 65), else a move from the lists (ai_list_pick_c / _d).
s32 ai_decide_vs_down_b() {
    if (!chance_check(mem_s32(blk(AI_SKILL))))
        return 0;
    s32 opp_sit = mem_s32(blk(AI_SIT_OPP));
    if (opp_sit != 15 && opp_sit != 16 && opp_sit != 19)
        return 0;
    s32 trait;
    if (mem_s16(blk(AI_OPP_HEALTH)) < 100)
        trait = (opp_sit == 15) ? 3 : 1;  // +31 / +26
    else
        trait = (opp_sit == 15) ? 2 : 0;  // +30 / +25
    if (!chance_check(mem_s8(kTraits[trait].global) == 2 ? 500 : 50))
        return 0;
    u16 specials = mem_u16(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_b));
    if (opp_sit == 15) {
        if ((g_ai_self->meter_flags & meter_flags::FinisherMode) && (specials & 0x400) && ai_try_corner_climb())
            return 1;
        return ai_list_pick_c(g_ai_self->slot) ? 1 : 0;
    }
    if ((g_ai_self->meter_flags & meter_flags::FinisherMode) && (specials & 0x200) && ai_try_corner_climb())
        return 1;
    return ai_list_pick_d(g_ai_self->slot) ? 1 : 0;
}

// N64 0x800F89D0: against a downed opponent (15).
// - With the grapple finisher (70 / 81) as the current move (misc_flags 0x04, outside type 0x100000)
//   ai_finisher_check first.
// - Not in finisher mode: an opponent staying down (perceived time down 61+) or in the TKO check
//   (0x2E): the trait +39 chance (0x80145814; halved with the weak-opponent plan) to taunt (49; in
//   a one-on-one match with both in the ring 5% mode 113).
// - Against the TKO check (not in finisher mode, outside type 0x100000) the trait +37 chance
//   (0x80145808) for mode 55.
// - Then in the ring with the plan ai_decide_finisher; with SPECIAL the taunt (50); else the move
//   list (ai_decide_move_list).
void ai_decide_vs_opponent_down() {
    Wrestler *self = g_ai_self;
    if ((self->misc_flags & misc_flags::GrappleFinisher) && !(g_match_type & match_type::Ladder) && ai_finisher_check())
        return;
    bool tko_roll = (self->meter_flags & meter_flags::FinisherMode) != 0;
    if (!tko_roll && (mem_s16(blk(AI_OPP_DOWN)) >= 61 || g_ai_opp->state == state::TechnicalKnockoutStagger)) {
        s32 chance = mem_s16(0x80145814 + 2u * (u32)(s32)mem_s8(kTraits[9].global));
        if (mem_u8(A_AI_FINISH_PLAN + (u32)self->slot))
            chance = (s16)chance / 2;
        if (chance_check(chance)) {
            if ((g_match_type & match_type::Singles) && (mem_u16(blk(AI_WHERE)) & 1) && chance_check(50))
                ai_set_mode(ai_mode::SpecialMove);
            else
                ai_set_mode(ai_mode::Taunt);
            return;
        }
        tko_roll = true;
    }
    if (tko_roll && g_ai_opp->state == state::TechnicalKnockoutStagger && !(g_match_type & match_type::Ladder) && !(self->meter_flags & meter_flags::FinisherMode) &&
        chance_check(mem_s16(0x80145808 + 2u * (u32)(s32)mem_s8(kTraits[7].global)))) {
        ai_set_mode(ai_mode::LongWait);
        return;
    }
    if ((mem_u16(blk(AI_WHERE)) & 1) && mem_u8(A_AI_FINISH_PLAN + (u32)self->slot) && ai_decide_finisher())
        return;
    if (self->meter_flags & meter_flags::Special)
        ai_set_mode(ai_mode::TauntForFinisherMode);
    else
        ai_decide_move_list();
}

}  // namespace

namespace {


// N64 0x800F9E40: against a lying or dazed opponent (16, 19, 22, 23).
// - In the ring with the finish plan ai_decide_vs_lying_c first.
// - With SPECIAL the taunt (50).
// - Not in finisher mode with the opponent staying down (perceived 81+ frames) the trait +39 chance
//   (0x8014585C) to taunt (49; in singles with both in the ring 5% mode 113).
// - Otherwise lying (19) more than 130 away walk up (48), else ai_decide_vs_lying_b.
void ai_decide_vs_lying() {
    Wrestler *self = g_ai_self;
    if ((mem_u16(blk(AI_WHERE)) & 1) && mem_u8(A_AI_FINISH_PLAN + (u32)self->slot) && ai_decide_vs_lying_c())
        return;
    if (self->meter_flags & meter_flags::Special) {
        ai_set_mode(ai_mode::TauntForFinisherMode);
        return;
    }
    if (!(self->meter_flags & meter_flags::FinisherMode) && mem_s16(blk(AI_OPP_DOWN)) >= 81 &&
        chance_check(mem_s16(0x8014585C + 2u * (u32)(s32)mem_s8(kTraits[9].global)))) {
        if ((g_match_type & match_type::Singles) && (mem_u16(blk(AI_WHERE)) & 1) && chance_check(50))
            ai_set_mode(ai_mode::SpecialMove);
        else
            ai_set_mode(ai_mode::Taunt);
        return;
    }
    if (mem_s32(blk(AI_SIT_OPP)) == 19 && (f64)mem_f32(blk(AI_DIST)) > 130.0)
        ai_set_mode(ai_mode::WalkToDownedOpponent);
    else
        ai_decide_vs_lying_b();
}

// N64 0x800F8F48: a move on a downed opponent from the CPU's lists, after a skill roll.
// - Which list: 40% the trait +30 (health 100+) or +31 (below) level, else a random 0-3; on the floor
//   list 2 is re-rolled to 0, 1 or 3.
// - In finisher mode:
//   - against an opponent below 10 spirit with list 1 and under 90 frames of the mode left: 10% mode
//     23, 30% list b;
//   - with 150+ frames left or no finisher (ai_finisher_check): with 301+ frames, list 2 and the
//     turnbuckle dive 262 (has-move bit attrs +0x3C 0x400) a 20% roll (45% with 262 a favourite) for
//     mode 65; a pick-up (ai_try_pick_up).
// - Then (and outside finisher mode) unless ai_finisher_check: list 0-3 = ai_list_pick_a / _b / _c /
//   ai_try_pick_up.
void ai_decide_move_list() {
    Wrestler *self = g_ai_self;
    if (!chance_check(mem_s32(blk(AI_SKILL))))
        return;
    s32 list;
    if (mem_s16(blk(AI_OPP_HEALTH)) >= 100)
        list = chance_check(400) ? mem_s8(kTraits[2].global) : rand_pool_next() % 4;
    if (mem_s16(blk(AI_OPP_HEALTH)) < 100)
        list = chance_check(400) ? mem_s8(kTraits[3].global) : rand_pool_next() % 4;
    if ((self->location & location::OnFloor) && list == down_list::ListC) {
        s32 reroll = rand_pool_next() % 3;
        if (reroll == 1) list = down_list::ListB; else if (reroll == 2) list = down_list::PickUp; else if (reroll == 0) list = down_list::ListA;
    }
    bool lists = true;
    if (self->meter_flags & meter_flags::FinisherMode) {
        bool skip = mem_s16(blk(AI_OPP_SPIRIT)) >= 10 || list != down_list::ListB || self->spirit_timer >= 90;
        if (!skip) {
            if (chance_check(100)) {
                ai_set_mode(ai_mode::GrappleUnlessPickUpMove);
                return;
            }
            if (chance_check(300) && ai_list_pick_b(self->slot))
                return;
        }
        if (self->spirit_timer < 150 && ai_finisher_check())
            return;
        if (self->spirit_timer >= 301 && list == down_list::ListC && (mem_u16(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x400) &&
            chance_check((ai_move_flags(262) & 0x8000) ? 450 : 200)) {
            ai_set_mode(ai_mode::RunToCornerAndClimb);
            return;
        }
        if (ai_try_pick_up())
            return;
    }
    if (!lists || ai_finisher_check())
        return;
    switch (list) {
    case down_list::ListA: ai_list_pick_a(self->slot); break;
    case down_list::ListB: ai_list_pick_b(self->slot); break;
    case down_list::ListC: ai_list_pick_c(self->slot); break;
    case down_list::PickUp: ai_try_pick_up(); break;
    default: break;
    }
}

}  // namespace

namespace {


// N64 0x800F4B30: the tag deciders in order (1 when one acted): ai_focus_switch_check,
// ai_tag_help_check, ai_tag_reach_check then ai_tag_reach, and in type 0x8000 ai_tag_extra.
s32 ai_decide_tag() {
    if (ai_focus_switch_check() || ai_tag_help_check())
        return 1;
    if (ai_tag_reach_check() && ai_tag_reach())
        return 1;
    if (!(g_match_type & match_type::TripleThreat))
        return 0;
    return ai_tag_extra() ? 1 : 0;
}

// N64 0x800FB4C0: whether the legal man w (the CPU, in the ring, tag rules) wants to tag out, with
// its partner ready on the apron (tag_place_flags 0x18).
// - A 30% roll when it has lost 51+ health since it came in (tag_health), or after 2,700 frames (90
//   seconds) in with the partner on the apron.
// - Only below 90 perceived spirit, not (50%) while the opponent is down, and with the partner in
//   its team's own quarter of the ring (ring_quadrant: 2 / 3 for slots 0 / 1, 0 / 1 for slots 2 / 3).
s32 ai_wants_tag_out(const Wrestler *w) {
    const Wrestler *partner = &g_wrestlers[g_ai_self->partner];
    if (!(w->location & location::InRing) || !(w->role_flags & role_flags::Legal) || !(g_match_type & match_type::Tag) || (g_match_rules & match_rules::NoTag))
        return 0;
    if (!(partner->tag_place_flags & (tag_place_flags::TagReachSide | tag_place_flags::TagReachCorner)))
        return 0;
    s32 want = 0;
    if (abs_i(g_ai_self->tag_health - w->health) >= 51)
        want = chance_check(300) ? 1 : 0;
    else if (g_ai_self->tag_state >= 2701 && partner->roster_id != -1 && (partner->location & location::OnApron) && chance_check(300))
        want = 1;
    if (mem_s16(blk(AI_SPIRIT)) >= 90)
        return 0;
    s32 opp_sit = mem_s32(blk(AI_SIT_OPP));
    if (opp_sit >= 15 && (opp_sit < 17 || opp_sit == 19) && chance_check(500))
        return 0;
    s32 quadrant = ring_quadrant(partner);
    bool own_quarter = (partner->slot & 2) ? !(quadrant & 2) : (quadrant & 2) != 0;
    return own_quarter ? want : 0;
}

// N64 0x800F2B04: against an armed opponent running (2) at the CPU (its facing within 170 of the
// direction to the CPU): a skill roll for mode 95, else the list 0x801453CC; 1 when it acted.
s32 ai_vs_runner_armed() {
    if (!(g_ai_opp->weapon_flags & weapon_flags::HoldingWeapon) || mem_s32(blk(AI_SIT_OPP)) != 2)
        return 0;
    Vec3 self_point = ai_self_point(), opp_point = ai_opp_point();
    if (abs_i(angle_diff(angle_to(&opp_point, &self_point), g_ai_opp->facing)) >= 170)
        return 0;
    if (chance_check(mem_s32(blk(AI_SKILL))))
        ai_set_mode(ai_mode::ReplyToRunner);
    else
        ai_pick_mode_weighted(0x801453CC);
    return 1;
}

// N64 0x800F7AAC: against an opponent being carried (38, state 0x82), 1 when it acted.
// - In the ring, outside the over-the-top rules, with the rope-move trait (attrs +0x38 0x400000) 50%
//   mode 67.
// - Else, the opponent within the list block's reach (+0x58) + 50 of the corner of its quarter, mode
//   66 with the corner trait for the opponent's place (0x100000 in the ring, 0x200000 on the floor).
s32 ai_decide_vs_carried() {
    u32 traits = mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a));
    if ((mem_u16(blk(AI_WHERE)) & 1) && !(g_match_rules & match_rules::OverTheTop) && (traits & 0x400000) && chance_check(500)) {
        ai_set_mode(ai_mode::RunAtCarriedOpponent);
        return 1;
    }
    u32 corner_addr = A_RING_CORNERS + 12u * (u32)mem_s16(blk(AI_QUAD_OPP));
    Vec3 corner = {mem_f32(corner_addr), mem_f32(corner_addr + 4), mem_f32(corner_addr + 8)};
    Vec3 opp_point = ai_opp_point();
    if (!((f64)dist_to(&opp_point, &corner) < (f64)mem_f32(mem_u32(blk(AI_REACHES)) + 0x58) + 50.0))
        return 0;
    traits = mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a));
    if (((g_ai_opp->location & location::InRing) && (traits & 0x100000)) || ((g_ai_opp->location & location::OnFloor) && (traits & 0x200000))) {
        ai_set_mode(ai_mode::RunToCornerAndClimbAlternate);
        return 1;
    }
    return 0;
}

}  // namespace

namespace {

// N64 0x800F7BFC: against a diving opponent (25 / 26) working on the CPU.
// - A failed skill roll waits (55).
// - More than 380 away the trait +39 chance (0x80145784) to taunt (49), else 55.
// - Closer:
//   - on the apron 56;
//   - a following wrestler (role_flags 0x01) a skill roll to back off (45), else 86;
//   - against a perched opponent (0x0A) in the ring: within 200 of the corner it perches on, 57; at
//     its step 3, 58;
//   - else (and for a perched opponent not in the air, act_flags 0x0B) the trait +35 chance
//     (0x8014578C) to block (47), else 86.
void ai_decide_wait_or_engage() {
    const Wrestler *o = g_ai_opp;
    Wrestler *self = g_ai_self;
    if (o->opponent != self->slot)
        return;
    s32 mode = ai_mode::LongWait;
    if (chance_check(mem_s32(blk(AI_SKILL)))) {
        if ((f64)mem_f32(blk(AI_DIST_P)) > 380.0) {
            mode = chance_check(mem_s16(0x80145784 + 2u * (u32)(s32)mem_s8(kTraits[9].global))) ? ai_mode::Taunt : ai_mode::LongWait;
        } else {
            bool in_air = true;
            if (o->state == state::TurnbucklePerch)
                in_air = (o->act_flags & (act_flags::Climbing | act_flags::Perched | act_flags::Taunting)) != 0;
            if (self->location & location::OnApron) {
                mode = ai_mode::DodgeDive;
            } else if (self->role_flags & role_flags::RingsideAlly) {
                mode = chance_check(mem_s32(blk(AI_SKILL))) ? ai_mode::BackAway : ai_mode::CircleThenBlock;
            } else {
                bool done = false;
                if (o->state == state::TurnbucklePerch && (self->location & location::InRing)) {
                    if ((f64)mem_f32(blk(AI_CORNERS) + 4u * (u32)o->dir) < 200.0) {
                        mode = ai_mode::WalkToPerchedOpponent;
                        done = true;
                    } else if (o->state_step == 3) {
                        mode = ai_mode::RunToPerchedOpponent;
                        done = true;
                    }
                }
                if (!done) {
                    mode = ai_mode::CircleThenBlock;
                    if (in_air && chance_check(mem_s16(0x8014578C + 2u * (u32)(s32)mem_s8(kTraits[5].global))))
                        mode = ai_mode::BlockDive;
                }
            }
        }
    }
    ai_set_mode(mode);
}

// N64 0x800F75A8: against an opponent in the corner (20) or rebounding (30).
// - With SPECIAL at a cornered opponent the taunt (50).
// - With the weak-opponent plan, by the plan's target bits (AI block +0x84):
//   - 0x2000 (a corner move; not at an opponent hung upside down, frame_flags 0x08; with 0x08 only in
//     finisher mode): 0x400 mode 51; 0x100: beyond 170 run (40), beyond 130 walk up (48), else the
//     grapple (1 or, with 0x4000, 2) when the opponent lies the way 0x10 wants (face down with it,
//     face up without), else the special 94;
//   - without 0x2000 (and 0x08 only in finisher mode): 40 / 48 by distance, else 20.
// - Otherwise:
//   - armed with trait +38 == 3: beyond 170 a skill roll for list 0x80145734 else 39, within 160
//     list 0x8014571C, between 39;
//   - against one whipped into the corner (30) the trait +37 chance (0x80145764) for 39, else list 0x80145734;
//   - not in finisher mode (or at a hanging opponent): a staying-down opponent (91+) below 40 health
//     with the trait +39 chance (0x8014577C) taunt (49); beyond 170 a skill roll picks list
//     0x80145734 or 0x80145740; beyond 130 48; at a hanging opponent the trait +37 time (0x80145758)
//     at least its time down picks list 0x8014571C, else 9; otherwise by the same time and the trait
//     +34 chance (0x80145770) list 0x8014571C / 0x80145728, or 9 / 2;
//   - in finisher mode: 40 / 48 by distance, else with a corner special (attrs +0x3C 0x600000) 2,
//     else 30% 20 (otherwise 2).
void ai_decide_in_ring_main() {
    Wrestler *self = g_ai_self;
    const Wrestler *o = g_ai_opp;
    if (mem_s32(blk(AI_SIT_OPP)) == 20 && (self->meter_flags & meter_flags::Special)) {
        ai_set_mode(ai_mode::TauntForFinisherMode);
        return;
    }
    f64 dist = (f64)mem_f32(blk(AI_DIST));
    if (mem_u8(A_AI_FINISH_PLAN + (u32)self->slot)) {
        u16 targets = mem_u16(blk(AI_TARGET_BITS));
        if (targets & 0x2000) {
            if (!(o->frame_flags & frame_flags::HeldUpsideDown) && (!(targets & 8) || (self->meter_flags & meter_flags::FinisherMode))) {
                if (targets & 0x400) {
                    ai_set_mode(ai_mode::RunThenMove);
                    return;
                }
                if (mem_u16(blk(AI_TARGET_BITS)) & 0x100) {
                    dist = (f64)mem_f32(blk(AI_DIST));
                    if (dist > 170.0) {
                        ai_set_mode(ai_mode::Run);
                        return;
                    }
                    if (dist > 130.0) {
                        ai_set_mode(ai_mode::WalkToDownedOpponent);
                        return;
                    }
                    bool face_down = (o->pose_flags & pose_flags::FaceDown) != 0;
                    if (((targets & 0x10) != 0) == face_down) {
                        ai_set_mode((targets & 0x4000) ? ai_mode::GrappleApproach : ai_mode::EngageNearbyOpponent);
                        return;
                    }
                    ai_set_mode(ai_mode::CornerSetUp);
                    return;
                }
            }
        } else if (!(targets & 8) || (self->meter_flags & meter_flags::FinisherMode)) {
            dist = (f64)mem_f32(blk(AI_DIST));
            ai_set_mode(dist > 170.0 ? ai_mode::Run : dist > 130.0 ? ai_mode::WalkToDownedOpponent : ai_mode::PickUpDownedOpponent);
            return;
        }
    }
    if ((self->weapon_flags & weapon_flags::HoldingWeapon) && mem_s8(kTraits[8].global) == 3) {
        dist = (f64)mem_f32(blk(AI_DIST));
        if (dist > 170.0) {
            if (chance_check(mem_s32(blk(AI_SKILL))))
                ai_pick_mode_weighted(0x80145734);
            else
                ai_set_mode(ai_mode::WalkToOpponentRoundWalls);
        } else if (dist < 160.0) {
            ai_pick_mode_weighted(0x8014571C);
        } else {
            ai_set_mode(ai_mode::WalkToOpponentRoundWalls);
        }
        return;
    }
    if (mem_s32(blk(AI_SIT_OPP)) == 30) {
        if (chance_check(mem_s16(0x80145764 + 2u * (u32)(s32)mem_s8(kTraits[7].global))))
            ai_set_mode(ai_mode::WalkToOpponentRoundWalls);
        else
            ai_pick_mode_weighted(0x80145734);
        return;
    }
    if (!(self->meter_flags & meter_flags::FinisherMode) || (o->frame_flags & frame_flags::HeldUpsideDown)) {
        if (mem_s16(blk(AI_OPP_DOWN)) >= 91 && mem_s16(blk(AI_OPP_HEALTH)) < 40 &&
            chance_check(mem_s16(0x8014577C + 2u * (u32)(s32)mem_s8(kTraits[9].global)))) {
            ai_set_mode(ai_mode::Taunt);
            return;
        }
        dist = (f64)mem_f32(blk(AI_DIST));
        if (dist > 170.0) {
            ai_pick_mode_weighted(chance_check(mem_s32(blk(AI_SKILL))) ? 0x80145734 : 0x80145740);
            return;
        }
        if (dist > 130.0) {
            ai_set_mode(ai_mode::WalkToDownedOpponent);
            return;
        }
        s32 trait_time = mem_s16(0x80145758 + 2u * (u32)(s32)mem_s8(kTraits[7].global));
        s32 time_down = mem_s16(blk(AI_OPP_DOWN));
        if (o->frame_flags & frame_flags::HeldUpsideDown) {
            if (trait_time >= time_down)
                ai_pick_mode_weighted(0x8014571C);
            else
                ai_set_mode(ai_mode::StrikeThenFollowUp);
            return;
        }
        s32 chance = mem_s16(0x80145770 + 2u * (u32)(s32)mem_s8(kTraits[4].global));
        if (trait_time >= time_down) {
            ai_pick_mode_weighted(chance_check(chance) ? 0x8014571C : 0x80145728);
            return;
        }
        ai_set_mode(chance_check(chance) ? ai_mode::StrikeThenFollowUp : ai_mode::GrappleApproach);
        return;
    }
    dist = (f64)mem_f32(blk(AI_DIST));
    if (dist > 170.0) {
        ai_set_mode(ai_mode::Run);
        return;
    }
    if (dist > 130.0) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    if ((mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x600000) || !chance_check(300))
        ai_set_mode(ai_mode::GrappleApproach);
    else
        ai_set_mode(ai_mode::PickUpDownedOpponent);
}

}  // namespace

namespace {

}  // namespace

// N64 0x80138B14: whether the wrestler in a slot, as an illegal man, may be in the ring (1) in a tag match with
// tag rules: not the legal man, with a partner; while its partner's hold flags (partner_action_flags
// 0xC0) are set only without 0x400, else when it may act (wrestler_may_act) or may stay inside.
s32 illegal_man_may_be_in_ring(s32 slot) {
    const Wrestler *w = &g_wrestlers[slot];
    if (!(g_match_type & match_type::Tag) || (g_match_rules & match_rules::NoTag) || (w->role_flags & role_flags::Legal) || w->partner == w->slot)
        return 0;
    if (w->partner_action_flags & action_flags::InHold)
        return (w->partner_action_flags & action_flags::NoPartnerSave) ? 0 : 1;
    if (wrestler_may_act(w))
        return 1;
    return may_stay_inside(w) ? 1 : 0;
}

namespace {


// N64 0x800F64AC: 1 when the trait picked by the opponent's situation and perceived health is 2:
// against a downed opponent (15) +31 below 100 health, +30 otherwise; else +26 / +25.
s32 ai_trait_flag2() {
    s32 trait;
    if (mem_s32(blk(AI_SIT_OPP)) == 15)
        trait = mem_s16(blk(AI_OPP_HEALTH)) < 100 ? 3 : 2;
    else
        trait = mem_s16(blk(AI_OPP_HEALTH)) < 100 ? 1 : 0;
    return mem_s8(kTraits[trait].global) == 2 ? 1 : 0;
}

// N64 0x800FBEB4: 1 when the CPU (not allowed into the ring by illegal_man_may_be_in_ring) stands in the
// wrong team's half of the ring sides (ring_zone 0-1 for slots 2 / 3, 2-3 for slots 0 / 1) away
// from its own corner (perceived quadrant +0x40 not 0 / not 2): it should walk back along the apron
// (mode 60).
s32 ai_apron_walk() {
    const Wrestler *self = g_ai_self;
    if (illegal_man_may_be_in_ring(self->slot))
        return 0;
    s32 zone = self->ring_zone;
    if (zone < 0)
        return 0;
    if (zone < 2)
        return (self->slot & 2) ? (mem_s16(blk(AI_QUAD_SELF)) != ring_corner::FarRight ? 1 : 0) : 0;
    if (zone < 4)
        return (self->slot & 2) ? 0 : (mem_s16(blk(AI_QUAD_SELF)) != ring_corner::NearLeft ? 1 : 0);
    return 0;
}

// N64 0x800F6524 (renamed from ai_go_to_partner): mode 65 (the C-down corner mode) when the
// opponent is near the corner of its own quarter; 1 when it set it.
// - From the floor: mode 0, returns 0.
// - Not while the CPU is legal with the opponent on the floor late in a count-out (under 4 counts left).
// - Not with the opponent's point beyond z 530.
// - In tag matches not while the partner is in states 66, 68, 70, 72 or 74.
// - The opponent must be within the list block's reach (+0x58) + 50 of that corner and have stayed
//   down 61+ frames (else a 10% roll).
s32 ai_try_corner_climb() {
    const Wrestler *self = g_ai_self;
    if (self->location & location::OnFloor) {
        ai_set_mode(ai_mode::Think);
        return 0;
    }
    if ((self->role_flags & role_flags::Legal) && (g_ai_opp->location & location::OnFloor) && (mem_u8(A_COUNTOUT) & countout_flags::Enabled) &&
        mem_s32(A_COUNTOUT_LEFT) < 4)
        return 0;
    if ((f64)mem_f32(A_AI_OPP_POINT + 8) > 530.0)
        return 0;
    if (g_match_type & match_type::Tag) {
        s32 partner_state = g_wrestlers[self->partner].state;
        if (partner_state >= 66 && partner_state <= 74 && !(partner_state & 1))
            return 0;
    }
    u32 corner_addr = A_RING_CORNERS + 12u * (u32)mem_s16(blk(AI_QUAD_OPP));
    Vec3 corner = {mem_f32(corner_addr), mem_f32(corner_addr + 4), mem_f32(corner_addr + 8)};
    Vec3 opp_point = ai_opp_point();
    if (!((f64)dist_to(&opp_point, &corner) < (f64)mem_f32(mem_u32(blk(AI_REACHES)) + 0x58) + 50.0))
        return 0;
    if (mem_s16(blk(AI_OPP_DOWN)) < 61 && !chance_check(100))
        return 0;
    ai_set_mode(ai_mode::RunToCornerAndClimb);
    return 1;
}

// N64 0x800F3D70: the CPU on the apron with the walk flag (AI flags 0x20).
// - Allowed into the ring (illegal_man_may_be_in_ring): by the opponent's place (its partner's while the
//   opponent is legal): in the ring 33 (enter) from the apron; on the floor 35 in the same zone,
//   else 33.
// - Otherwise a skill roll first looks for another wrestler in state 3 within 160 whose facing is
//   within 284 of the direction: 80% (40% for the partner) mode 7.
// - Then the apron walk (60).
// - Against an opponent down, dazed or lying (15, 16, 19) or beyond 250: the trait +39 chance
//   (0x80145498) to taunt (49), else the list 0x80145484.
// - Within 160 with a skill roll: an opponent targeting the CPU in situation 8 / 11 the trait +35 /
//   +36 chance (0x801454A8 / 0x801454A0) for 7.
// - An opponent not on the apron (action_flags 0x01) within 130: the trait +37 chance (0x801454B0), then
//   the trait +34 chance (0x801454BC) for 6 (not with action_flags 0x04), else 1 (not with 0x02).
void ai_decide_apron_side() {
    Wrestler *self = g_ai_self;
    const Wrestler *o = g_ai_opp;
    if (illegal_man_may_be_in_ring(self->slot)) {
        const Wrestler *target = (o->role_flags & role_flags::Legal) ? &g_wrestlers[o->partner] : o;
        if (target->location & location::InRing) {
            if (self->location & location::OnApron)
                ai_set_mode(ai_mode::HeadForRing);
        } else if (target->location & location::OnFloor) {
            ai_set_mode(mem_s16(blk(AI_ZONE_SELF)) == ring_zone_of(&target->point_120) ? ai_mode::DropOffApron : ai_mode::HeadForRing);
        }
        return;
    }
    if (chance_check(mem_s32(blk(AI_SKILL)))) {
        for (s32 i = 0; i < 4; i++) {
            const Wrestler *other = &g_wrestlers[i];
            if (other->slot == self->slot || other->state != state::Running)
                continue;
            Vec3 self_point = ai_self_point();
            f32 segment[9];
            segment_distance(&other->point_120, &self_point, segment);
            if (!((f64)segment[4] < 160.0))
                continue;
            if (abs_i(angle_diff((s32)segment[7], other->facing)) >= 284)
                continue;
            if (chance_check(other->slot == g_wrestlers[self->partner].slot ? 400 : 800)) {
                ai_set_mode(ai_mode::ShortBlockHold);
                return;
            }
        }
    }
    if (ai_apron_walk()) {
        ai_set_mode(ai_mode::WalkRandomlyByZone);
        return;
    }
    s32 opp_situation = mem_s32(blk(AI_SIT_OPP));
    f64 dist = (f64)mem_f32(blk(AI_DIST_P));
    if ((u32)(opp_situation - 15) < 2 || opp_situation == 19 || dist > 250.0) {
        // ai_history_count with mode 1 is always 0, so a passed roll always taunts.
        if (chance_check(mem_s16(0x80145498 + 2u * (u32)(s32)mem_s8(kTraits[9].global))) &&
            !ai_history_count(o->slot, 27, 16, 1))
            ai_set_mode(ai_mode::Taunt);
        else
            ai_pick_mode_weighted(0x80145484);
        return;
    }
    if (!(dist < 160.0) || !chance_check(mem_s32(blk(AI_SKILL))))
        return;
    if (o->opponent == self->slot) {
        if (opp_situation == 8 && chance_check(mem_s16(0x801454A8 + 2u * (u32)(s32)mem_s8(kTraits[5].global)))) {
            ai_set_mode(ai_mode::ShortBlockHold);
            return;
        }
        if (opp_situation == 11 && chance_check(mem_s16(0x801454A0 + 2u * (u32)(s32)mem_s8(kTraits[6].global)))) {
            ai_set_mode(ai_mode::ShortBlockHold);
            return;
        }
    }
    if ((o->action_flags & action_flags::Busy) || !((f64)mem_f32(blk(AI_DIST)) < 130.0) ||
        !chance_check(mem_s16(0x801454B0 + 2u * (u32)(s32)mem_s8(kTraits[7].global))))
        return;
    if (chance_check(mem_s16(0x801454BC + 2u * (u32)(s32)mem_s8(kTraits[4].global)))) {
        if (!(o->action_flags & action_flags::Aerial))
            ai_set_mode(ai_mode::Strike);
    } else if (!(o->action_flags & 2)) {
        ai_set_mode(ai_mode::EngageNearbyOpponent);
    }
}
// N64 0x800F356C: the CPU on the apron, its opponent in the ring (+0x82 0x08).
// - Over-the-top rules send a legal man in (33); the tag deciders, the ropes (38) and the walk flag
//   (ai_decide_apron_side) come first.
// - Then by the opponent's situation:
//   - targeted while it runs or attacks (2, 8, 11): a skill roll for 33 (45%) or 7;
//   - against a down opponent (15, 16, 19) staying down 61+ frames: the trait +39 chance
//     (0x8014547C) to taunt (49);
//   - against 17 / 18 within 160: the list 0x8014543C;
//   - 25 / 26: ai_decide_wait_or_engage;
//   - else armed (trait +38 at 2 / 3) 20% round the floor (35), beyond 200 the +39 taunt.
// - A keenness from ai_trait_flag2 and the distance (200-800) then rolls for a springboard or
//   top-rope move: the move-set bits in attrs +0x38 / +0x3C pair a climb (ai_try_corner_climb:
//   0x40 / 0x20 / 0x2000000 / 0x4000000) with mode 67 (0x40000 / 0x20000 / 0x8000000); within 160
//   the trait +37 chance (0x80145470) picks list 0x8014543C (chance 10 x spirit) or 0x80145450.
// - Otherwise back in: armed 50% 35, a legal man 33, in singles 33 when a fresh run-in (role_flags and
//   entrant_flags 0x02) is there.
void ai_decide_apron_vs_ring() {
    Wrestler *self = g_ai_self;
    const Wrestler *o = g_ai_opp;
    if ((g_match_rules & match_rules::OverTheTop) && (self->role_flags & role_flags::Legal)) {
        ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    if (ai_focus_switch_check() || ai_tag_help_check())
        return;
    s32 opp_situation = mem_s32(blk(AI_SIT_OPP));
    if (opp_situation == 38 && ai_decide_vs_carried())
        return;
    if (ai_tag_reach_check() && ai_tag_reach())
        return;
    if ((g_match_type & match_type::TripleThreat) && ai_tag_extra())
        return;
    if (mem_u8(blk(AI_FLAGS)) & 0x20) {
        ai_decide_apron_side();
        return;
    }
    s32 taunt_chance = mem_s16(0x8014547C + 2u * (u32)(s32)mem_s8(kTraits[9].global));
    bool armed = (u32)((u8)mem_s8(kTraits[8].global) - 2) < 2;  // trait +38 at 2 or 3
    s32 keen = 0;
    bool trait_flag2 = ai_trait_flag2() != 0;
    switch (opp_situation) {
    case 2: case 8: case 11:
        if (o->opponent == self->slot && chance_check(mem_s32(blk(AI_SKILL)))) {
            ai_set_mode(chance_check(450) ? ai_mode::HeadForRing : ai_mode::ShortBlockHold);
            return;
        }
        break;
    case 15: case 16: case 19:
        keen = trait_flag2 ? 800 : 300;
        if (chance_check(mem_s32(blk(AI_SKILL))) && mem_s16(blk(AI_OPP_DOWN)) >= 61 && chance_check(taunt_chance) &&
            !(self->meter_flags & meter_flags::FinisherMode)) {
            ai_set_mode(ai_mode::Taunt);
            return;
        }
        break;
    case 17: case 18:
        if (chance_check(mem_s32(blk(AI_SKILL))) && (f64)mem_f32(blk(AI_DIST_P)) < 160.0) {
            ai_pick_mode_weighted(0x8014543C);
            return;
        }
        break;
    case 25: case 26:
        ai_decide_wait_or_engage();
        return;
    default:
        if (armed && chance_check(200) && !ai_mode_recent(ai_mode::HeadForRing, 10) && !ai_mode_recent(ai_mode::HeadForRingAlternate, 10)) {
            ai_set_mode(ai_mode::DropOffApron);
            return;
        }
        if ((f64)mem_f32(blk(AI_DIST_P)) <= 200.0) {
            keen = trait_flag2 ? 400 : 200;
        } else {
            if (chance_check(taunt_chance) && !ai_mode_recent(ai_mode::Taunt, 5)) {
                ai_set_mode(ai_mode::Taunt);
                return;
            }
            keen = trait_flag2 ? 600 : 300;
        }
        break;
    }
    if (chance_check(mem_s32(blk(AI_SKILL)))) {
        if (opp_situation == 15) {
            if (self->meter_flags & meter_flags::FinisherMode) {
                if (chance_check(keen) && (mem_u16(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x400) && ai_try_corner_climb())
                    return;
                if (self->role_flags & role_flags::Legal) {
                    ai_set_mode(ai_mode::HeadForRing);
                    return;
                }
            }
            if (chance_check(mem_s32(blk(AI_SKILL))) && chance_check(keen)) {
                u32 move_bits = mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_a));
                if ((move_bits & 0x40040) == 0x40040) {
                    if (!chance_check(500)) {
                        ai_set_mode(ai_mode::RunAtCarriedOpponent);
                        return;
                    }
                    if (ai_try_corner_climb())
                        return;
                } else {
                    if ((move_bits & 0x40) && ai_try_corner_climb())
                        return;
                    if (mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x40000) {
                        ai_set_mode(ai_mode::RunAtCarriedOpponent);
                        return;
                    }
                }
            }
            if (self->role_flags & role_flags::Legal) {
                ai_set_mode(ai_mode::HeadForRing);
                return;
            }
        } else {
            if (self->meter_flags & meter_flags::FinisherMode) {
                if (chance_check(keen)) {
                    if ((mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0xA000000) == 0xA000000) {
                        if (!chance_check(500)) {
                            ai_set_mode(ai_mode::RunAtCarriedOpponent);
                            return;
                        }
                        if (ai_try_corner_climb())
                            return;
                    } else {
                        if ((mem_u16(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x200) && ai_try_corner_climb())
                            return;
                        if (mem_u16(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x800) {
                            ai_set_mode(ai_mode::RunAtCarriedOpponent);
                            return;
                        }
                    }
                }
                if (opp_situation == 16) {
                    if (mem_u16(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x100) {
                        ai_set_mode(ai_mode::GrappleApproach);
                        return;
                    }
                } else if (self->role_flags & role_flags::Legal) {
                    ai_set_mode(ai_mode::HeadForRing);
                    return;
                }
            }
            if (chance_check(mem_s32(blk(AI_SKILL))) && chance_check(keen)) {
                u32 move_bits = mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_a));
                if ((move_bits & 0x20020) == 0x20020) {
                    if (!chance_check(500)) {
                        ai_set_mode(ai_mode::RunAtCarriedOpponent);
                        return;
                    }
                    if (ai_try_corner_climb())
                        return;
                } else {
                    if ((move_bits & 0x20) && ai_try_corner_climb())
                        return;
                    if (mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x20000) {
                        ai_set_mode(ai_mode::RunAtCarriedOpponent);
                        return;
                    }
                }
            }
            if ((f64)mem_f32(blk(AI_DIST_P)) < 160.0 &&
                chance_check(mem_s16(0x80145470 + 2u * (u32)(s32)mem_s8(kTraits[7].global)))) {
                ai_pick_mode_weighted(chance_check(10 * mem_s16(blk(AI_SPIRIT))) ? 0x8014543C : 0x80145450);
                return;
            }
        }
    }
    // Back into the ring.
    if (chance_check(mem_s32(blk(AI_SKILL))) && armed && chance_check(500) && !ai_mode_recent(ai_mode::HeadForRing, 10) &&
        !ai_mode_recent(ai_mode::HeadForRingAlternate, 10)) {
        ai_set_mode(ai_mode::DropOffApron);
        return;
    }
    if (self->role_flags & role_flags::Legal)
        ai_set_mode(ai_mode::HeadForRing);
    if (g_match_type & match_type::Singles) {
        for (s32 i = 0; i < 4; i++) {
            const Wrestler *other = &g_wrestlers[i];
            if (other->roster_id != -1 && (other->role_flags & role_flags::RunIn) && (other->entrant_flags & entrant_flags::FreshRunIn)) {
                ai_set_mode(ai_mode::HeadForRing);
                return;
            }
        }
    }
}

// N64 0x800F473C: both on the apron (+0x82 0x10).
// - Over-the-top rules send a legal man in (33); then the tag deciders.
// - On different sides of the ring (ring_zone): the trait +38 chance (0x80145548) to go round the
//   floor (35, unless 33 / 34 in the last 10 modes), else a legal man enters (33).
// - 170+ away: the same 35, else 15% mode 56, else 33 (unless 35 / 36 recently).
// - Closer: 30% mode 6; on the apron with the walk flag the walk (60); 30% the 35 / 33 choice; 15% 56.
void ai_decide_apron_vs_apron() {
    Wrestler *self = g_ai_self;
    if ((g_match_rules & match_rules::OverTheTop) && (self->role_flags & role_flags::Legal)) {
        ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    if (ai_decide_tag())
        return;
    s32 drop_chance = mem_s16(0x80145548 + 2u * (u32)(s32)mem_s8(kTraits[8].global));
    if (self->ring_zone != g_ai_opp->ring_zone) {
        if (chance_check(drop_chance) && !ai_mode_recent(ai_mode::HeadForRing, 10) && !ai_mode_recent(ai_mode::HeadForRingAlternate, 10))
            ai_set_mode(ai_mode::DropOffApron);
        else if (self->role_flags & role_flags::Legal)
            ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    if ((f64)mem_f32(blk(AI_DIST_P)) >= 170.0) {
        if (chance_check(drop_chance) && !ai_mode_recent(ai_mode::HeadForRing, 10) && !ai_mode_recent(ai_mode::HeadForRingAlternate, 10))
            ai_set_mode(ai_mode::DropOffApron);
        else if (chance_check(150))
            ai_set_mode(ai_mode::DodgeDive);
        else if (!ai_mode_recent(ai_mode::DropOffApron, 10) && !ai_mode_recent(ai_mode::LeaveRingThroughRopes, 10))
            ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    if (chance_check(300)) {
        ai_set_mode(ai_mode::Strike);
        return;
    }
    if ((self->location & location::OnApron) && (mem_u8(blk(AI_FLAGS)) & 0x20) && ai_apron_walk()) {
        ai_set_mode(ai_mode::WalkRandomlyByZone);
        return;
    }
    if (chance_check(300)) {
        if (chance_check(drop_chance) && !ai_mode_recent(ai_mode::HeadForRing, 10) && !ai_mode_recent(ai_mode::HeadForRingAlternate, 10)) {
            ai_set_mode(ai_mode::DropOffApron);
            return;
        }
        if (!ai_mode_recent(ai_mode::DropOffApron, 10) && !ai_mode_recent(ai_mode::LeaveRingThroughRopes, 10)) {
            ai_set_mode(ai_mode::HeadForRing);
            return;
        }
    }
    if (chance_check(150))
        ai_set_mode(ai_mode::DodgeDive);
}

}  // namespace

namespace {

// N64 0x800F6798: from the apron at an opponent on the floor below the same ring side (1 when it
// set a mode).
// - Not as the legal man under 4 counts from a count-out, nor with the opponent beyond z 530.
// - The gap is the difference of the two points along the side: x on even zones, the second
//   component (y, the height, as written: likely meant z) on odd ones.
// - Against a down / dazed / lying opponent (15, 16, 19): beyond 300, with the opponent down longer
//   than a tenth of the gap and the long-dive move bit (attrs +0x38 0x10000), mode 88; else only
//   when it stays down longer than a fifth of the gap.
// - Otherwise beyond 300 mode 88 with that bit.
// - Mode 87 (the near dive, bit 0x8000) needs the opponent within 215 of the ring's centre line on
//   x or on the second component.
s32 ai_decide_apron_jump() {
    const Wrestler *self = g_ai_self;
    if ((self->role_flags & role_flags::Legal) && (mem_u8(A_COUNTOUT) & countout_flags::Enabled) && mem_s32(A_COUNTOUT_LEFT) < 4)
        return 0;
    if ((f64)mem_f32(A_AI_OPP_POINT + 8) > 530.0)
        return 0;
    s16 zone = mem_s16(blk(AI_ZONE_SELF));
    if (zone != mem_s16(blk(AI_ZONE_OPP)))
        return 0;
    u32 axis_offset = (zone & 1) ? 4u : 0u;
    f32 gap = absf(mem_f32(A_AI_SELF_POINT + axis_offset) - mem_f32(A_AI_OPP_POINT + axis_offset));
    auto move_bits = [&]() { return mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)); };
    auto near_line = [&]() {
        return (f64)absf(mem_f32(A_AI_OPP_POINT)) < 215.0 || (f64)absf(mem_f32(A_AI_OPP_POINT + 4)) < 215.0;
    };
    s32 opp_situation = mem_s32(blk(AI_SIT_OPP));
    if (opp_situation >= 15 && (opp_situation < 17 || opp_situation == 19)) {
        s32 down = mem_s16(blk(AI_OPP_DOWN));
        if ((f64)gap > 300.0) {
            if ((f64)gap * 0.1 < (f64)down && (move_bits() & 0x10000)) {
                ai_set_mode(ai_mode::RunningAttack);
                return 1;
            }
        } else if ((f64)gap < 150.0 && (move_bits() & 0x8000) && near_line()) {
            ai_set_mode(ai_mode::WalkToOpponentZoneAxis);
            return 1;
        }
        if (!((f64)gap * 0.2 < (f64)down))
            return 0;
    } else if ((f64)gap > 300.0) {
        if (move_bits() & 0x10000) {
            ai_set_mode(ai_mode::RunningAttack);
            return 1;
        }
    } else if ((f64)gap < 150.0) {
        if (!(move_bits() & 0x8000))
            return 0;
        if (near_line()) {
            ai_set_mode(ai_mode::WalkToOpponentZoneAxis);
            return 1;
        }
    }
    if ((move_bits() & 0x8000) && near_line()) {
        ai_set_mode(ai_mode::WalkToOpponentZoneAxis);
        return 1;
    }
    return 0;
}

// N64 0x800F312C: the CPU on the apron, its opponent on the floor (+0x82 0x20).
// - Over-the-top rules send a legal man in (33); then ai_decide_tag.
// - With the walk flag and a non-legal opponent, allowed into the ring: 35.
// - The ropes (38); the apron walk (60); the legal man late in a count-out (under 5 counts, outside
//   type 0x4000) goes in (33).
// - Then a skill roll (failing: LABEL_52 below).
// - On a different ring side: the trait +38 chance (0x80145428, +150 under rule 0x4000) for 35,
//   else a legal man (or one allowed into the ring) 33.
// - On the same side a dive chance (0x8014541C by +38; +200 / +300 with ai_trait_flag2; halved
//   against a standing opponent, and the 35 chance too for 17 / 18): 50% the apron dive
//   (ai_decide_apron_jump), else the climb (ai_try_corner_climb) with move bit 0x100 (0x80 against
//   an opponent not down). A lying opponent (19) may first draw the trait +39 taunt
//   (0x80145434, 49, not in finisher mode). Failing those the 35 chance.
// - LABEL_52: mode 104 after a recent 35 / 36, else a legal man 33.
void ai_decide_apron_vs_floor() {
    Wrestler *self = g_ai_self;
    if ((g_match_rules & match_rules::OverTheTop) && (self->role_flags & role_flags::Legal)) {
        ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    if (ai_decide_tag())
        return;
    if ((mem_u8(blk(AI_FLAGS)) & 0x20) && !(g_ai_opp->role_flags & role_flags::Legal) && illegal_man_may_be_in_ring(self->slot)) {
        ai_set_mode(ai_mode::DropOffApron);
        return;
    }
    if (mem_s32(blk(AI_SIT_OPP)) == 38 && ai_decide_vs_carried())
        return;
    if ((mem_u8(blk(AI_FLAGS)) & 0x20) && ai_apron_walk()) {
        ai_set_mode(ai_mode::WalkRandomlyByZone);
        return;
    }
    if (!(g_match_type & match_type::Elimination) && (self->role_flags & role_flags::Legal) && (mem_u8(A_COUNTOUT) & countout_flags::Enabled) &&
        mem_s32(A_COUNTOUT_LEFT) < 5) {
        ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    bool trait_flag2 = ai_trait_flag2() != 0;
    s32 trait_38 = mem_s8(kTraits[8].global);
    s32 round_chance = mem_s16(0x80145428 + 2u * (u32)trait_38);
    if (g_match_rules & match_rules::FallsCountAnywhere)
        round_chance += 150;
    s32 dive_chance = mem_s16(0x8014541C + 2u * (u32)trait_38);
    bool back = true;  // LABEL_52
    if (chance_check(mem_s32(blk(AI_SKILL)))) {
        if (mem_s16(blk(AI_ZONE_SELF)) != mem_s16(blk(AI_ZONE_OPP))) {
            if (chance_check(round_chance) && !ai_mode_recent(ai_mode::HeadForRing, 10) && !ai_mode_recent(ai_mode::HeadForRingAlternate, 10)) {
                ai_set_mode(ai_mode::DropOffApron);
                return;
            }
            if ((self->role_flags & role_flags::Legal) || ((mem_u8(blk(AI_FLAGS)) & 0x20) && illegal_man_may_be_in_ring(self->slot))) {
                ai_set_mode(ai_mode::HeadForRing);
                return;
            }
        } else {
            u32 climb_bit = 128;
            s32 opp_situation = mem_s32(blk(AI_SIT_OPP));
            switch (opp_situation) {
            case 15:
                if (trait_flag2)
                    dive_chance += 200;
                climb_bit = 256;
                break;
            case 16: case 19:
                if (opp_situation == 19 && chance_check(mem_s16(0x80145434 + 2u * (u32)(s32)mem_s8(kTraits[9].global))) &&
                    !(self->meter_flags & meter_flags::FinisherMode)) {
                    ai_set_mode(ai_mode::Taunt);
                    return;
                }
                if (trait_flag2)
                    dive_chance += 300;
                break;
            case 17: case 18:
                if (trait_flag2)
                    dive_chance += 200;
                dive_chance /= 2;
                round_chance /= 2;
                break;
            default:
                if (trait_flag2)
                    dive_chance += 200;
                dive_chance /= 2;
                break;
            }
            if (chance_check(dive_chance)) {
                if (chance_check(500)) {
                    if (ai_decide_apron_jump())
                        return;
                } else if ((mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_a)) & climb_bit) && ai_try_corner_climb()) {
                    return;
                }
            }
            if (chance_check(round_chance) && !ai_mode_recent(ai_mode::HeadForRing, 10) && !ai_mode_recent(ai_mode::HeadForRingAlternate, 10)) {
                ai_set_mode(ai_mode::DropOffApron);
                return;
            }
        }
    }
    (void)back;
    if (ai_mode_recent(ai_mode::DropOffApron, 10) || ai_mode_recent(ai_mode::LeaveRingThroughRopes, 10))
        ai_set_mode(ai_mode::CircleBriefly);
    else if (self->role_flags & role_flags::Legal)
        ai_set_mode(ai_mode::HeadForRing);
}

// N64 0x800F6154: the legal man on the floor (not finished, end_flags 0x01) in a ring arena (g_arena
// below 10) heads back in (1 when it set a mode) by the count-out setting (0x800A9462).
// - 10 or 20 counts: once the counts left come within 5 of the trait +38 margin (0x8014526C /
//   0x80145278 by +38, less 1): under 3 counts 34 at once, else a chance of 1000 / margin: with its
//   own point beyond z 530 34, else 50% 33 or 34.
// - Off: after its time on the floor (A_AI_FLOOR_TIME) passes the trait +38 limit less 9 seconds
//   (0x80145554, under rule 0x4000 0x80145564: 15 / 20 / 30 / 45 seconds, or 30 / 45 / 60 / 90) a
//   chance of 500 + 50 per second over: 33 at 50% (always with the where-class 0x100), else 34; not
//   then with the where-class 0x100 in finisher mode.
s32 ai_decide_floor_timeout() {
    const Wrestler *self = g_ai_self;
    if (!(self->role_flags & role_flags::Legal) || mem_s32(A_ARENA) >= arena_id::FirstBackstage || !(self->location & location::OnFloor) || (self->end_flags & end_flags::Out))
        return 0;
    s32 countout_option = mem_s8(A_COUNTOUT_OPTION);
    s32 mode;
    if (countout_option == countout::Ten || countout_option == countout::Twenty) {
        u32 margin_table = (countout_option == countout::Ten) ? A_AI_COUNTOUT_MARGIN_10 : A_AI_COUNTOUT_MARGIN_20;
        s32 counts_left = mem_s32(A_COUNTOUT_LEFT);
        s32 margin = counts_left - (mem_s16(margin_table + 2u * (u32)(s32)mem_s8(kTraits[8].global)) - 1);
        if (margin >= 5)
            return 0;
        if (margin <= 0)
            margin = 1;
        if (counts_left < 3) {
            mode = ai_mode::HeadForRingAlternate;
        } else {
            if (!chance_check(NM_DIV(1000, margin)))
                return 0;
            if ((f64)mem_f32(A_AI_SELF_POINT + 8) > 530.0)
                mode = ai_mode::HeadForRingAlternate;
            else
                mode = chance_check(500) ? ai_mode::HeadForRing : ai_mode::HeadForRingAlternate;
        }
    } else if (countout_option == 0) {
        bool floor_class = (mem_u16(blk(AI_WHERE)) & 0x100) != 0;
        if (floor_class && (self->meter_flags & meter_flags::FinisherMode))
            return 0;
        u32 limit = ((g_match_rules & match_rules::FallsCountAnywhere) ? 0x80145564u : 0x80145554u) + 3u * (u32)(s32)mem_s8(kTraits[8].global);
        u32 floor_time = A_AI_FLOOR_TIME + 3u * (u32)self->slot;
        s32 over = (mem_s8(floor_time + 1) - mem_s8(limit + 1)) + 60 * (mem_s8(floor_time) - mem_s8(limit));
        if (over < -9 || !chance_check(50 * over + 500))
            return 0;
        mode = chance_check(floor_class ? 1000 : 500) ? ai_mode::HeadForRing : ai_mode::HeadForRingAlternate;
    } else {
        return 0;
    }
    ai_set_mode(mode);
    return 1;
}

// N64 0x800F812C: both on the floor (1 when it chose; nothing on a failed skill roll).
// - On the same side beyond 250: unarmed (weapon_flags 0x01) half the weapon chance (trait +38 at
//   0x801457CC times the size factor 0x801457F8 by attrs +6) for 101, else half the +39 chance
//   (0x801457F0) for 38; then half the +38 chance (0x801457D8) to enter (50% 33 / 34), the +38
//   chance (0x801457E4) to run (40), else the list 0x801457B8.
// - On different sides beyond 200: both out of the fall (end_flags 0x01) and on opposite sides
//   (zone ^ 2) 41; else the same with full chances.
s32 ai_decide_floor_b() {
    const Wrestler *self = g_ai_self;
    if (!chance_check(mem_s32(blk(AI_SKILL))))
        return 0;
    s32 trait_38 = mem_s8(kTraits[8].global), trait_39 = mem_s8(kTraits[9].global);
    s16 zone_self = mem_s16(blk(AI_ZONE_SELF)), zone_opp = mem_s16(blk(AI_ZONE_OPP));
    f64 dist = (f64)mem_f32(blk(AI_DIST_P));
    auto weapon_chance = [&]() {
        return (s16)(s32)((f32)mem_s16(0x801457CC + 2u * (u32)trait_38) *
                          mem_f32(0x801457F8 + 4u * (u32)(s32)mem_s8(self->attrs + offsetof(WrestlerAttrs, weapon_luck))));
    };
    s32 mode;
    if (zone_self == zone_opp) {
        if (!(dist > 250.0))
            return 0;
        if (!(self->weapon_flags & weapon_flags::HoldingWeapon)) {
            if (chance_check(weapon_chance() / 2)) {
                ai_set_mode(ai_mode::FetchCrowdWeapon);
                return 1;
            }
            if (!(self->weapon_flags & weapon_flags::HoldingWeapon) && chance_check(mem_s16(0x801457F0 + 2u * (u32)trait_39) / 2)) {
                ai_set_mode(ai_mode::TauntUnlessMeterMode);
                return 1;
            }
        }
        if (chance_check(mem_s16(0x801457D8 + 2u * (u32)trait_38) / 2))
            mode = chance_check(500) ? ai_mode::HeadForRing : ai_mode::HeadForRingAlternate;
        else if (chance_check(mem_s16(0x801457E4 + 2u * (u32)trait_38)))
            mode = ai_mode::Run;
        else
            mode = -1;
    } else {
        if (!(dist > 200.0))
            return 0;
        if ((self->end_flags & g_ai_opp->end_flags & end_flags::Out) && (s16)(zone_self ^ 2) == zone_opp) {
            ai_set_mode(ai_mode::WalkTowardOpponent);
            return 1;
        }
        if (!(self->weapon_flags & weapon_flags::HoldingWeapon)) {
            if (chance_check(weapon_chance())) {
                ai_set_mode(ai_mode::FetchCrowdWeapon);
                return 1;
            }
            if (!(self->weapon_flags & weapon_flags::HoldingWeapon) && chance_check(mem_s16(0x801457F0 + 2u * (u32)trait_39))) {
                ai_set_mode(ai_mode::TauntUnlessMeterMode);
                return 1;
            }
        }
        if (chance_check(mem_s16(0x801457D8 + 2u * (u32)trait_38)))
            mode = chance_check(500) ? ai_mode::HeadForRing : ai_mode::HeadForRingAlternate;
        else if (chance_check(mem_s16(0x801457E4 + 2u * (u32)trait_38)))
            mode = ai_mode::Run;
        else
            mode = -1;
    }
    if (mode < 0)
        ai_pick_mode_weighted(0x801457B8);
    else
        ai_set_mode(mode);
    return 1;
}

// N64 0x800F49C8: the default where-class (+0x82 0x100: both on the floor, or anything else).
// - The tag reach and extra checks first.
// - Carrying the opponent (state 0x81, CarryAttacker): beyond 130 of its own corner, hold the d-pad
//   toward it.
// - Otherwise the floor time-out (ai_decide_floor_timeout), the tag partner and help checks, an
//   armed runner, against a finisher-mode opponent ai_decide_change_area, both on the floor
//   (ai_decide_floor_b), else the standing tree.
void ai_decide_floor() {
    if (ai_tag_reach_check() && ai_tag_reach())
        return;
    if ((g_match_type & match_type::TripleThreat) && ai_tag_extra())
        return;
    if (g_ai_self->state == state::CarryAttacker) {
        s32 quad = mem_s16(blk(AI_QUAD_SELF));
        if ((f64)mem_f32(blk(AI_CORNERS) + 4u * (u32)quad) > 130.0) {
            Vec3 self_point = ai_self_point();
            u32 corner_addr = A_RING_CORNERS + 12u * (u32)quad;
            Vec3 corner = {mem_f32(corner_addr), mem_f32(corner_addr + 4), mem_f32(corner_addr + 8)};
            mem_w16(blk(AI_HELD), dir8_buttons(dir8_to(&self_point, &corner)));
        }
        return;
    }
    if (ai_decide_floor_timeout() || ai_focus_switch_check() || ai_tag_help_check() || ai_vs_runner_armed())
        return;
    if ((g_ai_opp->meter_flags & meter_flags::FinisherMode) && ai_decide_change_area())
        return;
    if (ai_decide_floor_b())
        return;
    ai_decide_standing();
}

}  // namespace

namespace {

// N64 0x800FAFDC: splits a slot's move list (count entries of (s16 move, u8 favourite)) into the
// favourites (that byte 0x01, into fav) and the rest (into rest); returns how many are favourites.
s32 ai_list_filter(s32 count, s32 *fav, s32 *rest, u32 list) {
    s32 n = 0;
    for (s32 i = 0; i < count; i++, list += 4) {
        if (mem_u8(list + 2) & 1) {
            *fav++ = mem_s16(list);
            n++;
        } else {
            *rest++ = mem_s16(list);
        }
    }
    return n;
}

// N64 0x800F6B20: a dive from the ring at the opponent on the floor near the ring (1 when it set a
// mode).
// - Kind 1 mode 62 (move bit attrs +0x38 0x200), kind 0 63 (0x400), kind 2 64 (0x800).
// - Not as the legal man under 4 counts from a count-out; the opponent within 230 of the centre
//   line on x or z and short of z 530.
// - Kinds 0 / 1 want the opponent down 31+ frames (or in situation 1), and against a downed one (15)
//   the move set's entry (+0x2588 / +0x2564) without bit 0x2000000.
s32 ai_decide_ring_edge(s32 kind) {
    const Wrestler *self = g_ai_self;
    if ((self->role_flags & role_flags::Legal) && (mem_u8(A_COUNTOUT) & countout_flags::Enabled) && mem_s32(A_COUNTOUT_LEFT) < 4)
        return 0;
    if (!((f64)absf(mem_f32(A_AI_OPP_POINT)) < 230.0) && !((f64)absf(mem_f32(A_AI_OPP_POINT + 8)) < 230.0))
        return 0;
    if (!((f64)mem_f32(A_AI_OPP_POINT + 8) < 530.0))
        return 0;
    u32 move_bits = mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_a));
    s32 opp_situation = mem_s32(blk(AI_SIT_OPP));
    s32 mode;
    if (kind == 2) {
        if (!(move_bits & 0x800))
            return 0;
        mode = ai_mode::WalkToEdgeAndDiveAlternate;
    } else if (kind == 0 || kind == 1) {
        if (mem_s16(blk(AI_OPP_DOWN)) < 31 && opp_situation != 1)
            return 0;
        if (!(move_bits & (kind ? 0x200u : 0x400u)))
            return 0;
        if (opp_situation == 15 && (mem_u32(mem_u32(blk(AI_MOVESET)) + (kind ? 0x2564u : 0x2588u)) & 0x2000000))
            return 0;
        mode = kind ? ai_mode::GoOutsideToOpponent : ai_mode::WalkToEdgeAndDive;
    } else {
        return 0;
    }
    ai_set_mode(mode);
    return 1;
}

// The two floor move lists' picker (ai_list_pick_floor_a / _b): with the opponent on the floor, a
// chance (`fav_chance`) for a random favourite, else (or when it fails to act) a random other entry:
// 265 ai_decide_ring_edge(1), 266 ai_decide_ring_edge(0), 268 mode 37, `climb_move` ai_try_corner_climb.
s32 ai_list_pick_floor(s32 slot, u32 count_at, u32 list, s32 fav_chance, s32 climb_move) {
    if (!(g_ai_opp->location & location::OnFloor))
        return 0;
    s32 count = mem_s16(count_at);
    if (count == 0)
        return 0;
    s32 fav[4], rest[4];
    s32 fav_count = ai_list_filter(count, fav, rest, list);
    s32 rest_count = count - fav_count;
    (void)slot;
    auto act = [&](s32 move) -> s32 {
        if (move == 265)
            return ai_decide_ring_edge(1);
        if (move == 266)
            return ai_decide_ring_edge(0);
        if (move == 268) {
            ai_set_mode(ai_mode::DiveAtOpponentOnFloor);
            return 1;
        }
        if (move == climb_move)
            return ai_try_corner_climb();
        return 0;
    };
    if (fav_count != 0 && chance_check(fav_chance)) {
        if (act(fav[NM_REM(rand_pool_next(), fav_count)]))
            return 1;
    }
    if (rest_count <= 0)
        return 0;
    return act(rest[NM_REM(rand_pool_next(), rest_count)]) ? 1 : 0;
}

// N64 0x800FABB4: the slot's fifth CPU list (count 0x801594E8 + 12 x slot, entries 0x8016B300 + 16 x
// slot: 264, 265, 266, 268) at a 40% favourite chance; 264 is the corner climb. See ai_list_pick_floor.
s32 ai_list_pick_floor_a(s32 slot) {
    return ai_list_pick_floor(slot, A_AI_LIST_FLOOR_A_COUNT + 12u * (u32)slot, A_AI_LIST_FLOOR_A + 16u * (u32)slot, 400, 264);
}

// N64 0x800FADC8: the sixth CPU list (count 0x801594EA + 12 x slot, entries 0x80159680 + 16 x slot)
// at 50%; 263 is the corner climb. See ai_list_pick_floor.
s32 ai_list_pick_floor_b(s32 slot) {
    return ai_list_pick_floor(slot, A_AI_LIST_FLOOR_B_COUNT + 12u * (u32)slot, A_AI_LIST_FLOOR_B + 16u * (u32)slot, 500, 263);
}

// N64 0x800F2BBC: the CPU in the ring, its opponent on the floor (+0x82 0x04).
// - After ai_decide_tag: neither legal (a tag partner pair outside), with the partner's hold flags
//   (partner_action_flags 0xC0) 50% 41 or 32, else 36.
// - In a tag match with all three others on the floor (and 33 / 34 not recent) 36.
// - A go-out chance (trait +38 at 0x80145400, +150 under rule 0x4000) and a dive chance
//   (0x801453F4), both x1.5 in finisher mode and x0.5 against a finisher-mode opponent.
// - The ropes (38).
// - After a skill roll by the opponent's situation:
//   - 11 targeting the CPU within 160: the trait +36 chance (0x8014540C) for 44 (else no chances);
//   - down (15): the dive chance (+200 with ai_trait_flag2) for list floor_a;
//   - dazed / lying (16, 19; +300): list floor_b;
//   - 17 / 18: both halved;
//   - else the dive halved.
//   Then the dive chance for 30% ai_decide_ring_edge(2) or list floor_b; the go-out chance (zeroed
//   when the count-out is down to its trait +38 margin) for 36 (unless 33 / 34 recent).
// - Otherwise the trait +39 chance (0x80145414) to taunt (49, not with SPECIAL), else the list
//   0x801453E0.
void ai_decide_ring_vs_floor() {
    Wrestler *self = g_ai_self;
    const Wrestler *o = g_ai_opp;
    if (ai_decide_tag())
        return;
    if (!(self->role_flags & role_flags::Legal) && !(o->role_flags & role_flags::Legal)) {
        if (self->partner_action_flags & action_flags::InHold)
            ai_set_mode(chance_check(500) ? ai_mode::WalkTowardOpponent : ai_mode::WaitAndWatch);
        else
            ai_set_mode(ai_mode::LeaveRingThroughRopes);
        return;
    }
    if (g_match_type & match_type::Tag) {
        s32 others_on_floor = 0;
        for (s32 i = 0; i < 4; i++)
            if (i != self->slot && (g_wrestlers[i].location & location::OnFloor))
                others_on_floor++;
        if (others_on_floor == 3 && !ai_mode_recent(ai_mode::HeadForRing, 10) && !ai_mode_recent(ai_mode::HeadForRingAlternate, 10)) {
            ai_set_mode(ai_mode::LeaveRingThroughRopes);
            return;
        }
    }
    s32 trait_38 = mem_s8(kTraits[8].global);
    s32 go_out_chance = mem_s16(0x80145400 + 2u * (u32)trait_38);
    if (g_match_rules & match_rules::FallsCountAnywhere)
        go_out_chance += 150;
    s32 dive_chance = mem_s16(0x801453F4 + 2u * (u32)trait_38);
    if (self->meter_flags & meter_flags::FinisherMode) {
        go_out_chance = (s32)((f64)go_out_chance * 1.5);
        dive_chance = (s32)((f64)dive_chance * 1.5);
    }
    if (o->meter_flags & meter_flags::FinisherMode) {
        go_out_chance = (s32)((f64)go_out_chance * 0.5);
        dive_chance = (s32)((f64)dive_chance * 0.5);
    }
    s32 opp_situation = mem_s32(blk(AI_SIT_OPP));
    if (opp_situation == 38 && ai_decide_vs_carried())
        return;
    if (ai_history_count(self->slot, 13, 10, 1) && !(o->meter_flags & meter_flags::FinisherMode)) {  // mode 1: always 0
        ai_set_mode(ai_mode::LeaveRingThroughRopes);
        return;
    }
    bool trait_flag2 = ai_trait_flag2() != 0;
    if (chance_check(mem_s32(blk(AI_SKILL)))) {
        switch (opp_situation) {
        case 11:
            dive_chance = 0;
            go_out_chance = 0;
            if (o->opponent == self->slot && (f64)mem_f32(blk(AI_DIST_P)) < 160.0 &&
                chance_check(mem_s16(0x8014540C + 2u * (u32)(s32)mem_s8(kTraits[6].global)))) {
                ai_set_mode(ai_mode::RunAwayFromOpponent);
                return;
            }
            break;
        case 15:
            if (trait_flag2)
                dive_chance += 200;
            if (chance_check(dive_chance) && ai_list_pick_floor_a(self->slot))
                return;
            break;
        case 16: case 19:
            if (trait_flag2)
                dive_chance += 300;
            if (chance_check(dive_chance) && ai_list_pick_floor_b(self->slot))
                return;
            break;
        case 17: case 18:
            if (trait_flag2)
                dive_chance += 200;
            dive_chance /= 2;
            go_out_chance /= 2;
            break;
        default:
            if (trait_flag2)
                dive_chance += 200;
            dive_chance /= 2;
            break;
        }
        if (chance_check(dive_chance) && ((chance_check(300) && ai_decide_ring_edge(2)) || ai_list_pick_floor_b(self->slot)))
            return;
        s32 countout_option = mem_s8(A_COUNTOUT_OPTION);
        if (countout_option == countout::Ten || countout_option == countout::Twenty) {
            s32 margin = mem_s16((countout_option == countout::Ten ? A_AI_COUNTOUT_MARGIN_10 : A_AI_COUNTOUT_MARGIN_20) + 2u * (u32)trait_38);
            if (!(mem_s32(A_COUNTOUT_LEFT) - margin > 0))
                go_out_chance = 0;
        }
        if (chance_check(go_out_chance) && !ai_mode_recent(ai_mode::HeadForRing, 10) && !ai_mode_recent(ai_mode::HeadForRingAlternate, 10)) {
            ai_set_mode(ai_mode::LeaveRingThroughRopes);
            return;
        }
    }
    if (chance_check(mem_s16(0x80145414 + 2u * (u32)(s32)mem_s8(kTraits[9].global))) && !(self->meter_flags & meter_flags::Special))
        ai_set_mode(ai_mode::Taunt);
    else
        ai_pick_mode_weighted(0x801453E0);
}

}  // namespace

namespace {

// N64 0x800F4164: the CPU on the floor, its opponent in the ring (+0x82 0x40) or on the apron (0x80).
// - The floor time-out and the tag deciders first; a CPU with role_flags 0x01 against an opponent with
//   role_flags / entrant_flags 0x02 goes in (34); against 25 / 26 ai_decide_wait_or_engage. (Two history
//   checks with mode 1 are always 0.)
// - A failed skill roll picks list 0x801454C8.
// - The legal man armed with trait +38 at 3 enters at an opponent in the ring (34), and with SPECIAL
//   50% 33 / 34.
// - Within 160: unless the opponent is down (15) or busy (action_flags 0x03), the trait +38 chance
//   (0x8014550C) grapples an opponent in the ring (1, unarmed) or on the apron (the trait +34 chance
//   0x80145524 for 9 against 16, else 6; failing it 1). Else by its situation the +38 chance
//   (0x80145500): twice it against 15 / 16 / 19, half against others, for 50% 33 / 34; an opponent
//   attacking the CPU (8) the trait +37 chance (0x80145518) for 46, else 47; else list 0x801454E8.
// - Beyond 160: an opponent idle on the apron of the same side beyond 220 the +37 chance for 10;
//   unarmed and not finished, the weapon chance (0x801454F4 by +38 times 0x80145538 by attrs +6;
//   with the walk flag only when allowed into the ring) for 101; the +38 chance for 50% 33 / 34;
//   unarmed the +39 chance (0x80145530) for 38; else list 0x801454C8.
void ai_decide_floor_vs_ring() {
    Wrestler *self = g_ai_self;
    const Wrestler *o = g_ai_opp;
    auto enter = []() { ai_set_mode(chance_check(500) ? ai_mode::HeadForRing : ai_mode::HeadForRingAlternate); };
    if (ai_decide_floor_timeout() || ai_decide_tag())
        return;
    if ((self->role_flags & role_flags::RingsideAlly) && (o->role_flags & role_flags::RunIn) && (o->entrant_flags & entrant_flags::FreshRunIn)) {
        ai_set_mode(ai_mode::HeadForRingAlternate);
        return;
    }
    s32 opp_situation = mem_s32(blk(AI_SIT_OPP));
    if ((u32)(opp_situation - 25) < 2) {
        ai_decide_wait_or_engage();
        return;
    }
    if (ai_history_count(self->slot, 15, 10, 1)) {
        enter();
        return;
    }
    if (ai_history_count(o->slot, 111, 16, 1) || ai_history_count(o->slot, 155, 16, 1)) {
        s32 roll = rand_pool_next();
        if (roll < 400) {
            ai_set_mode(roll < 200 ? ai_mode::HeadForRing : ai_mode::HeadForRingAlternate);
            return;
        }
    }
    if (!chance_check(mem_s32(blk(AI_SKILL)))) {
        ai_pick_mode_weighted(0x801454C8);
        return;
    }
    s32 trait_38 = mem_s8(kTraits[8].global);
    if (self->role_flags & role_flags::Legal) {
        if ((self->weapon_flags & weapon_flags::HoldingWeapon) && trait_38 == 3 && (o->location & location::InRing)) {
            ai_set_mode(ai_mode::HeadForRingAlternate);
            return;
        }
        if (self->meter_flags & meter_flags::Special) {
            enter();
            return;
        }
    }
    f64 dist = (f64)mem_f32(blk(AI_DIST_P));
    if (dist < 160.0) {
        if (opp_situation != 15 && !(o->action_flags & 3) && chance_check(mem_s16(0x8014550C + 2u * (u32)trait_38))) {
            if (!(o->location & location::InRing)) {
                if (!(o->location & location::OnApron))
                    return;
                if (chance_check(mem_s16(0x80145524 + 2u * (u32)(s32)mem_s8(kTraits[4].global)))) {
                    ai_set_mode(opp_situation == 16 ? ai_mode::StrikeThenFollowUp : ai_mode::Strike);
                    return;
                }
            }
            if (!(self->weapon_flags & weapon_flags::HoldingWeapon))
                ai_set_mode(ai_mode::EngageNearbyOpponent);
            return;
        }
        s32 enter_chance = mem_s16(0x80145500 + 2u * (u32)trait_38);
        if (opp_situation == 15 || opp_situation == 16 || opp_situation == 19) {
            if (chance_check(2 * enter_chance)) {
                enter();
                return;
            }
        } else if (opp_situation == 8) {
            if (o->opponent == self->slot) {
                ai_set_mode(chance_check(mem_s16(0x80145518 + 2u * (u32)(s32)mem_s8(kTraits[7].global))) ? ai_mode::HoldBlock : ai_mode::BlockDive);
                return;
            }
        } else if (chance_check(enter_chance / 2)) {
            enter();
            return;
        }
        ai_pick_mode_weighted(0x801454E8);
        return;
    }
    if (!(o->action_flags & (action_flags::Busy | action_flags::Aerial)) && (o->location & location::OnApron) && mem_s16(blk(AI_ZONE_SELF)) == mem_s16(blk(AI_ZONE_OPP)) &&
        dist > 220.0 && chance_check(mem_s16(0x80145518 + 2u * (u32)(s32)mem_s8(kTraits[7].global)))) {
        ai_set_mode(ai_mode::RunAndStrike);
        return;
    }
    if (!(self->weapon_flags & weapon_flags::HoldingWeapon)) {
        s32 weapon_chance = (s16)(s32)((f32)mem_s16(0x801454F4 + 2u * (u32)trait_38) *
                                       mem_f32(0x80145538 + 4u * (u32)(s32)mem_s8(self->attrs + offsetof(WrestlerAttrs, weapon_luck))));
        if (self->end_flags & end_flags::Out)
            weapon_chance = 0;
        if ((mem_u8(blk(AI_FLAGS)) & 0x20) && !illegal_man_may_be_in_ring(self->slot))
            weapon_chance = 0;
        if (chance_check(weapon_chance)) {
            ai_set_mode(ai_mode::FetchCrowdWeapon);
            return;
        }
    }
    if (chance_check(mem_s16(0x80145500 + 2u * (u32)trait_38))) {
        enter();
        return;
    }
    if (!(self->weapon_flags & weapon_flags::HoldingWeapon) && chance_check(mem_s16(0x80145530 + 2u * (u32)(s32)mem_s8(kTraits[9].global)))) {
        ai_set_mode(ai_mode::TauntUnlessMeterMode);
        return;
    }
    ai_pick_mode_weighted(0x801454C8);
}

}  // namespace

namespace {

// N64 0x800F2428: against a finisher-mode opponent, after a skill roll (1 when it set a mode).
// - Both on the floor (where-class 0x100) on different ring sides beyond 200: unarmed the weapon
//   chance (0x8014536C by trait +38 times 0x80145384 by attrs +6) for 101; the +38 chance
//   (0x80145378, not after 35 / 36 in the last 5 modes) for 50% 33 / 34.
// - Then not legal nor role_flags 0x02 (e9 & 0x03 clear): the trait +37 chance (0x80145360) for 25%
//   41, else 45.
s32 ai_decide_change_area() {
    const Wrestler *self = g_ai_self;
    if (!chance_check(mem_s32(blk(AI_SKILL))))
        return 0;
    s32 trait_38 = mem_s8(kTraits[8].global);
    if ((mem_u16(blk(AI_WHERE)) & 0x100) && mem_s16(blk(AI_ZONE_SELF)) != mem_s16(blk(AI_ZONE_OPP)) &&
        (f64)mem_f32(blk(AI_DIST_P)) > 200.0) {
        if (!(self->weapon_flags & weapon_flags::HoldingWeapon) &&
            chance_check((s16)(s32)((f32)mem_s16(0x8014536C + 2u * (u32)trait_38) *
                                    mem_f32(0x80145384 + 4u * (u32)(s32)mem_s8(self->attrs + offsetof(WrestlerAttrs, weapon_luck)))))) {
            ai_set_mode(ai_mode::FetchCrowdWeapon);
            return 1;
        }
        if (chance_check(mem_s16(0x80145378 + 2u * (u32)trait_38)) && !ai_mode_recent(ai_mode::DropOffApron, 5) && !ai_mode_recent(ai_mode::LeaveRingThroughRopes, 5)) {
            ai_set_mode(chance_check(500) ? ai_mode::HeadForRing : ai_mode::HeadForRingAlternate);
            return 1;
        }
    }
    if (!(self->role_flags & (role_flags::RingsideAlly | role_flags::RunIn)) && chance_check(mem_s16(0x80145360 + 2u * (u32)(s32)mem_s8(kTraits[7].global)))) {
        ai_set_mode(chance_check(250) ? ai_mode::WalkTowardOpponent : ai_mode::BackAway);
        return 1;
    }
    return 0;
}

}  // namespace

namespace {

// N64 0x800FBE54: 1 when the wrestler's current wall zone (zone_info) has flags +0x26 0x800 and
// +0x28 0x08 (read by the cage deciders as "at a corner of the cage").
s32 zone_is_turnbuckle_a(const Wrestler *w) {
    u32 zone = w->zone_info;
    return zone && (mem_u16(zone + 0x26) & 0x800) && (mem_u16(zone + 0x28) & 8) ? 1 : 0;
}

// N64 0x800FBE84: the same with +0x26 0x400 and +0x28 0x04.
s32 zone_is_turnbuckle_b(const Wrestler *w) {
    u32 zone = w->zone_info;
    return zone && (mem_u16(zone + 0x26) & 0x400) && (mem_u16(zone + 0x28) & 4) ? 1 : 0;
}

// N64 0x800FB64C: the CPU below an opponent up on the cage wall (+0x82 0x2000).
// - The opponent's cage states: 196 (0xC4) climbing, 198 (0xC6) hanging, 204 (0xCC) idle on the
//   wall, 207 (0xCF) its top attack.
// - SPECIAL at a hanging opponent: 50.
// - Beyond 200: a skill roll (else walk up, 48) for 121 in finisher mode at an opponent not
//   climbing, else 50% 10 / 122.
// - Closer, after a skill roll:
//   - beyond 160: 48;
//   - with the trait +35 chance (0x80145984) and its share by +37 (x 0x8014598C) at a top attack:
//     131, else list 0x80145958;
//   - at a climber: 123;
//   - within 180 of its height: at an idle opponent the +35 chance for 47 (the share) or 7; in
//     finisher mode 128 (unless 33 recently); the trait +34 chance (0x8014596C) for 1; within 130
//     the inverse chance for 6; with 51+ spirit 128.
// - Then the trait +37 chance (0x80145978, +500 in finisher mode; always at a hanging opponent) for
//   128 with 51+ spirit (unless 33 recently), else 123.
void ai_decide_vs_cage_wall() {
    const Wrestler *self = g_ai_self;
    const Wrestler *o = g_ai_opp;
    if ((self->meter_flags & meter_flags::Special) && o->state == state::CageHang) {
        ai_set_mode(ai_mode::TauntForFinisherMode);
        return;
    }
    if ((f64)mem_f32(blk(AI_DIST_P)) > 200.0) {
        s32 mode = ai_mode::WalkToDownedOpponent;
        if (chance_check(mem_s32(blk(AI_SKILL)))) {
            if ((self->meter_flags & meter_flags::FinisherMode) && o->state != state::CageTopClimbOver)
                mode = ai_mode::CageClimbFromRun;
            else
                mode = chance_check(500) ? ai_mode::RunAndStrike : ai_mode::CageClimbFromRunAlternate;
        }
        ai_set_mode(mode);
        return;
    }
    if (!chance_check(mem_s32(blk(AI_SKILL))))
        return;
    if (!((f64)mem_f32(blk(AI_DIST_P)) < 160.0)) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    s32 trait_34 = mem_s8(kTraits[4].global);
    s32 trait35_chance = mem_s16(0x80145984 + 2u * (u32)(s32)mem_s8(kTraits[5].global));
    s32 share = (s32)((f32)trait35_chance * mem_f32(0x8014598C + 4u * (u32)(s32)mem_s8(kTraits[7].global)));
    if (o->state == state::CageTopDive && chance_check(trait35_chance)) {
        if (chance_check((s16)share))
            ai_set_mode(ai_mode::BlockWhenLevel);
        else
            ai_pick_mode_weighted(0x80145958);
        return;
    }
    if (o->state == state::CageTopClimbOver) {
        ai_set_mode(ai_mode::WalkToEdgeThenCRight);
        return;
    }
    if ((f64)mem_f32(blk(AI_HEIGHT_DIFF)) < 180.0) {
        if (o->state == state::CageWallStrike && chance_check((s16)trait35_chance)) {
            ai_set_mode(chance_check((s16)share) ? ai_mode::BlockDive : ai_mode::ShortBlockHold);
            return;
        }
        if ((self->meter_flags & meter_flags::FinisherMode) && !ai_mode_recent(ai_mode::HeadForRing, 5)) {
            ai_set_mode(ai_mode::WalkToEdgeAndClimbOutVariant2);
            return;
        }
        if (chance_check(mem_s16(0x8014596C + 2u * (u32)trait_34))) {
            ai_set_mode(ai_mode::EngageNearbyOpponent);
            return;
        }
        if ((f64)mem_f32(blk(AI_DIST_P)) < 130.0 &&
            chance_check((s16)(1000 - mem_u16(0x8014596C + 2u * (u32)trait_34)))) {
            ai_set_mode(ai_mode::Strike);
            return;
        }
        if (mem_s16(blk(AI_SPIRIT)) >= 51) {
            ai_set_mode(ai_mode::WalkToEdgeAndClimbOutVariant2);
            return;
        }
    }
    u32 trait37_chance = mem_u16(0x80145978 + 2u * (u32)(s32)mem_s8(kTraits[7].global));
    if (self->meter_flags & meter_flags::FinisherMode)
        trait37_chance += 500;
    if (o->state != state::CageHang && (o->state == state::CageTopClimbOver || !chance_check((s16)trait37_chance))) {
        ai_set_mode(ai_mode::WalkToEdgeThenCRight);
        return;
    }
    ai_set_mode(mem_s16(blk(AI_SPIRIT)) >= 51 && !ai_mode_recent(ai_mode::HeadForRing, 5) ? ai_mode::WalkToEdgeAndClimbOutVariant2 : ai_mode::WalkToEdgeThenCRight);
}

// N64 0x800FBA08: the CPU up on the cage wall, its opponent in the ring (+0x82 0x4000).
// - At a corner of the cage (zone_is_turnbuckle_a): 129.
// - A failed skill roll or 160+ away: 124 (go on along the wall).
// - Within 180 of the opponent's height and 130 away, an opponent not down (outside 15-20) nor busy
//   (action_flags 0x05): the trait +37 chance (0x801459A0) times the +34 factor (0x801459AC) for 132.
// - Beyond 130: 124.
// - At an opponent starting to climb (state 200) with the CPU below 10 spirit: a skill roll holds A
//   (0x8000) with no mode change.
// - Otherwise 124.
void ai_decide_cage_wall_vs_ring() {
    s32 mode = ai_mode::WalkInDirectionVariant1;
    if (zone_is_turnbuckle_a(g_ai_self)) {
        mode = ai_mode::WalkToEdgeAndClimbOutVariant3;
    } else if (chance_check(mem_s32(blk(AI_SKILL))) && (f64)mem_f32(blk(AI_DIST_P)) < 160.0) {
        f64 dist = (f64)mem_f32(blk(AI_DIST_P));
        s32 opp_situation = mem_s32(blk(AI_SIT_OPP));
        if ((f64)mem_f32(blk(AI_HEIGHT_DIFF)) < 180.0 && dist < 130.0 && (opp_situation >= 21 || opp_situation < 15) && !(g_ai_opp->action_flags & (action_flags::Busy | action_flags::Aerial)) &&
            chance_check((s16)(s32)((f32)mem_s16(0x801459A0 + 2u * (u32)(s32)mem_s8(kTraits[7].global)) *
                                    mem_f32(0x801459AC + 4u * (u32)(s32)mem_s8(kTraits[4].global))))) {
            mode = ai_mode::StrikeFromCageWall;
        } else if ((f64)mem_f32(blk(AI_DIST_P)) < 130.0 && g_ai_opp->state == state::CageShake && mem_s16(blk(AI_SPIRIT)) < 10 &&
                   chance_check(mem_s32(blk(AI_SKILL)))) {
            mem_w16(blk(AI_HELD), btn::A);
            return;
        }
    }
    ai_set_mode(mode);
}

// N64 0x800FBBC0: both up on the cage wall (+0x82 0x8000).
// - After a skill roll (failing: the default below):
// - Within 130 of an opponent striking from the wall (204): the trait +35 chance (0x801459CC) for 7.
// - A climb-off chance from +37 (0x801459C0) times the +34 factor (0x801459D4), +300 at a climber (196);
//   at a hanging opponent (198) +300 with the CPU's own perceived spirit (+0x3E) 51+, -150 below 20.
// - On the same ring side with that chance within 250: within 140 and 180 of its height 132; its own
//   spirit outside 20-80: within 180 of its height 126, else 124 below the opponent or 125.
// - On another side, below a non-climbing opponent: 130 at the other cage corner kind
//   (zone_is_turnbuckle_b), else 125.
// - Default: 129 at a cage corner, else 124.
void ai_decide_both_cage_wall() {
    const Wrestler *self = g_ai_self;
    const Wrestler *o = g_ai_opp;
    s32 mode = -1;
    if (chance_check(mem_s32(blk(AI_SKILL)))) {
        if ((f64)mem_f32(blk(AI_DIST_P)) < 130.0 && o->state == state::CageWallStrike &&
            chance_check(mem_s16(0x801459CC + 2u * (u32)(s32)mem_s8(kTraits[5].global)))) {
            ai_set_mode(ai_mode::ShortBlockHold);
            return;
        }
        s32 base = (s32)((f32)mem_s16(0x801459C0 + 2u * (u32)(s32)mem_s8(kTraits[7].global)) *
                         mem_f32(0x801459D4 + 4u * (u32)(s32)mem_s8(kTraits[4].global)));
        s32 chance = base;
        if (o->state == state::CageTopClimbOver) {
            chance = base + 300;
        } else if (o->state == state::CageHang) {
            s32 spirit = mem_s16(blk(AI_SPIRIT));
            if (spirit >= 51)
                chance = base + 300;
            if (spirit < 20)
                chance -= 150;
        }
        if (self->ring_zone == o->ring_zone) {
            f64 dist = (f64)mem_f32(blk(AI_DIST_P));
            if (chance_check((s16)chance) && dist < 250.0) {
                if (dist < 140.0 && (f64)mem_f32(blk(AI_HEIGHT_DIFF)) < 180.0) {
                    mode = ai_mode::StrikeFromCageWall;
                } else if ((u32)(mem_u16(blk(AI_SPIRIT)) - 20) >= 61) {
                    if (!((f64)mem_f32(blk(AI_HEIGHT_DIFF)) > 180.0))
                        mode = ai_mode::WalkInDirectionVariant3;
                    else
                        mode = self->point_120.y < o->point_120.y ? ai_mode::WalkInDirectionVariant1 : ai_mode::WalkInDirectionVariant2;
                }
            }
        } else if (o->state != state::CageTopClimbOver && self->point_120.y < o->point_120.y) {
            mode = zone_is_turnbuckle_b(self) ? ai_mode::CUpWithDpadDown : ai_mode::WalkInDirectionVariant2;
        }
    }
    if (mode < 0)
        mode = zone_is_turnbuckle_a(self) ? ai_mode::WalkToEdgeAndClimbOutVariant3 : ai_mode::WalkInDirectionVariant1;
    ai_set_mode(mode);
}

}  // namespace

namespace {

// N64 0x800FC5F4: both on a raised place (location 0x3C0, e.g. the announce table). In finisher mode
// within 130 the grapple (2), else walk up (48); otherwise an armed runner, against a finisher-mode
// opponent ai_decide_change_area, else the standing tree.
void ai_decide_both_raised() {
    if (g_ai_self->meter_flags & meter_flags::FinisherMode) {
        ai_set_mode((f64)mem_f32(blk(AI_DIST_P)) <= 130.0 ? ai_mode::GrappleApproach : ai_mode::WalkToDownedOpponent);
        return;
    }
    if (ai_vs_runner_armed())
        return;
    if ((g_ai_opp->meter_flags & meter_flags::FinisherMode) && ai_decide_change_area())
        return;
    ai_decide_standing();
}

// N64 0x800FC6A8: only the CPU on a raised place. As ai_decide_both_raised with mode 58 for the
// approach in finisher mode.
void ai_decide_self_raised() {
    if (g_ai_self->meter_flags & meter_flags::FinisherMode) {
        ai_set_mode((f64)mem_f32(blk(AI_DIST_P)) <= 130.0 ? ai_mode::GrappleApproach : ai_mode::RunToPerchedOpponent);
        return;
    }
    if (ai_vs_runner_armed())
        return;
    if ((g_ai_opp->meter_flags & meter_flags::FinisherMode) && ai_decide_change_area())
        return;
    ai_decide_standing();
}

// N64 0x800FC75C: only the opponent on a raised place. The same as ai_decide_self_raised.
void ai_decide_opponent_raised() {
    if (g_ai_self->meter_flags & meter_flags::FinisherMode) {
        ai_set_mode((f64)mem_f32(blk(AI_DIST_P)) <= 130.0 ? ai_mode::GrappleApproach : ai_mode::RunToPerchedOpponent);
        return;
    }
    if (ai_vs_runner_armed())
        return;
    if ((g_ai_opp->meter_flags & meter_flags::FinisherMode) && ai_decide_change_area())
        return;
    ai_decide_standing();
}

// N64 0x800FCA9C: 1 when any wrestler in use (slot >= 0) is on a ladder in the ring (location 0x08
// with 0x01).
s32 ai_ladder_climbers() {
    s32 mask = 0;
    for (s32 i = 0; i < 4; i++) {
        const Wrestler *w = &g_wrestlers[i];
        if (w->slot >= 0 && (w->location & location::OnLadder) && (w->location & location::InRing))
            mask |= 1 << i;
    }
    return mask > 0 ? 1 : 0;
}

// N64 0x800FC810: the ladder match's extra decision (g_match_type 0x100000, after the where-class
// deciders). The ladder is g_objects[6] (0x8016B248: holder +0x08, flags +0x20, pos +0x44).
// - Against an opponent down, dazed or lying (15, 16, 19) or in situation 24: a chance of
//   10 x 0x80145A00 by the opponent's perceived health / 50 (at most 5), not after 19 in the last 5
//   modes:
//   - Holding the ladder in the ring: 134.
//   - With the ladder loose, standing under the prize (within 30 of the centre line, flags 0x100): 135 once
//     the opponent has been down 60+ frames.
//   - Elsewhere, in another ring zone with the CPU out of the ring: 50% 33 / 34; else 133.
// - Otherwise against an opponent on a ladder in the ring: from the ring 139, from the apron 33,
//   else 34.
// - With someone on a ladder in the ring: ai_press_focus_switch.
void ai_think() {
    const Wrestler *self = g_ai_self;
    const u32 ladder = A_OBJECT6;  // g_objects[6]
    s32 opp_situation = mem_s32(blk(AI_SIT_OPP));
    if (opp_situation == 15 || opp_situation == 16 || opp_situation == 19 || opp_situation == 24) {
        s32 health_step = (s16)(mem_s16(blk(AI_OPP_HEALTH)) / 50);
        if (health_step >= 6)
            health_step = 5;
        if (!chance_check(10 * mem_u8(0x80145A00 + (u32)health_step)) || ai_mode_recent(ai_mode::WalkToDownedOpponentAndPickUp, 5))
            return;
        s32 holder = mem_s32(ladder + 8);
        if (holder == self->slot && (self->location & location::InRing)) {
            ai_set_mode(ai_mode::DragOrFlipDownedOpponent);
            return;
        }
        if (holder != -1)
            return;
        Vec3 ladder_pos = {mem_f32(ladder + 0x44), mem_f32(ladder + 0x48), mem_f32(ladder + 0x4C)};
        Vec3 axis = {0.0f, ladder_pos.y, 0.0f};
        if (!((f64)dist_to(&axis, &ladder_pos) > 30.0) && (mem_u16(ladder + 0x20) & 0x100)) {
            if (mem_s16(blk(AI_OPP_DOWN)) >= 60)
                ai_set_mode(ai_mode::GoToLadderAndClimb);
            return;
        }
        if (mem_s16(blk(AI_ZONE_SELF)) != ring_zone_of(&ladder_pos) && !(self->location & location::InRing))
            ai_set_mode(chance_check(500) ? ai_mode::HeadForRing : ai_mode::HeadForRingAlternate);
        else
            ai_set_mode(ai_mode::HeadForLadder);
        return;
    }
    u16 opp_location = g_ai_opp->location;
    if (opp_location & location::OnLadder) {
        if (!(opp_location & location::InRing))
            return;
        if (self->location & location::InRing)
            ai_set_mode(ai_mode::GoForFreeLadder);
        else if (self->location & location::OnApron)
            ai_set_mode(ai_mode::HeadForRing);
        else
            ai_set_mode(ai_mode::HeadForRingAlternate);
        return;
    }
    if (ai_ladder_climbers())
        ai_press_focus_switch();
}

}  // namespace

namespace {

// N64 0x800FBF54: the decision used instead of the where-class deciders backstage (g_arena 10 or
// more).
// - The tag decider and the tag-out wish (61) first.
// - With where-class 0x02: AI flags 0x40 beyond 170 run (10); outside the over-the-top rules 20% the
//   trait +38 chance (0x801459F4) to leave (36, unless 33 / 34 recently), else beyond 170 10.
// - Then by the opponent's situation: 25 / 26 ai_decide_wait_or_engage; 20 / 30 ai_decide_in_ring_main;
//   the ropes (38); against 40 beyond 170 ai_try_running_attack(1), within 130 the trait +37 chance
//   (0x801459E8) for 9 else 1, between 48.
// - With where-class 0x02 in finisher mode: within 130 the grapple (2), else 48.
// - Then an armed runner.
// - Then a helper check: someone (any other wrestler outside team / tag types, else the partner) in
//   state 80 with grapple_flags 0x04: on the CPU's opponent within 160 the grapple (1); on someone else
//   within 160 (the partner itself, or the other's target sharing the CPU's place) a skill roll
//   (halved against an opponent not down) presses C-right (ai_press_focus_switch).
// - Else ai_decide_at_distance, ai_decide_change_area against a finisher-mode opponent, and the standing
//   tree.
void ai_decide_backstage() {
    Wrestler *self = g_ai_self;
    const Wrestler *o = g_ai_opp;
    if (ai_decide_tag())
        return;
    if (ai_wants_tag_out(self)) {
        ai_set_mode(ai_mode::WalkToPartnerAndTag);
        return;
    }
    if (mem_u16(blk(AI_WHERE)) & 2) {
        if ((mem_u8(blk(AI_FLAGS)) & 0x40) && (f64)mem_f32(blk(AI_DIST_P)) > 170.0) {
            ai_set_mode(ai_mode::RunAndStrike);
            return;
        }
        if (!(g_match_rules & match_rules::OverTheTop) && chance_check(200)) {
            if (chance_check(mem_s16(0x801459F4 + 2u * (u32)(s32)mem_s8(kTraits[8].global))) &&
                !ai_mode_recent(ai_mode::HeadForRing, 10) && !ai_mode_recent(ai_mode::HeadForRingAlternate, 10)) {
                ai_set_mode(ai_mode::LeaveRingThroughRopes);
                return;
            }
            if ((f64)mem_f32(blk(AI_DIST_P)) > 170.0) {
                ai_set_mode(ai_mode::RunAndStrike);
                return;
            }
        }
    }
    s32 opp_situation = mem_s32(blk(AI_SIT_OPP));
    if ((u32)(opp_situation - 25) < 2) {
        ai_decide_wait_or_engage();
        return;
    }
    if (opp_situation == 20 || opp_situation == 30) {
        ai_decide_in_ring_main();
        return;
    }
    if (opp_situation == 38 && ai_decide_vs_carried())
        return;
    f64 dist = (f64)mem_f32(blk(AI_DIST_P));
    if (mem_s32(blk(AI_SIT_OPP)) == 40) {
        if (dist > 170.0)
            ai_try_running_attack(1);
        else if (dist < 130.0)
            ai_set_mode(chance_check(mem_s16(0x801459E8 + 2u * (u32)(s32)mem_s8(kTraits[7].global))) ? ai_mode::StrikeThenFollowUp : ai_mode::EngageNearbyOpponent);
        else
            ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    if ((mem_u16(blk(AI_WHERE)) & 2) && (self->meter_flags & meter_flags::FinisherMode)) {
        ai_set_mode(dist > 130.0 ? ai_mode::WalkToDownedOpponent : ai_mode::GrappleApproach);
        return;
    }
    if (ai_vs_runner_armed())
        return;
    auto skill_roll = []() {
        s32 situation = mem_s32(blk(AI_SIT_OPP));
        s32 skill = mem_s32(blk(AI_SKILL));
        return chance_check((situation >= 15 && (situation < 17 || situation == 19)) ? skill : skill / 2);
    };
    Vec3 self_pos = ai_self_point(), opp_pos = ai_opp_point();
    if (!(g_match_type & (match_type::Singles | match_type::Tag))) {
        for (s32 i = 0; i < 4; i++) {
            const Wrestler *w = &g_wrestlers[i];
            if ((w->meter_flags & self->meter_flags & meter_flags::FinisherMode) || w->roster_id == -1 || w->slot == self->slot || (w->end_flags & end_flags::Out) ||
                w->state != state::GrappleAttempt || !(w->grapple_flags & grapple_flags::Strong))
                continue;
            if (w->opponent == self->opponent) {
                if ((self->location & o->location & location::AnyPlace) && (f64)dist_to(&self_pos, &opp_pos) < 160.0) {
                    ai_set_mode(ai_mode::EngageNearbyOpponent);
                    return;
                }
                continue;
            }
            const Wrestler *target = &g_wrestlers[w->opponent];
            if ((f64)dist_to(&self_pos, &target->point_120) < 160.0 && (self->location & target->location & location::AnyPlace) && skill_roll()) {
                ai_press_focus_switch();
                return;
            }
        }
    } else {
        s32 partner_slot = 0;
        if (g_match_type & match_type::Singles)
            partner_slot = (s16)(self->slot ^ 2);
        if (g_match_type & match_type::Tag)
            partner_slot = g_wrestlers[self->partner].slot;
        const Wrestler *partner = &g_wrestlers[partner_slot];
        if (partner->roster_id != -1 && (partner->location & location::InRing) && partner->state == state::GrappleAttempt && (partner->grapple_flags & grapple_flags::Strong) &&
            !(partner->meter_flags & self->meter_flags & meter_flags::FinisherMode)) {
            if (self->opponent == partner->opponent) {
                if ((f64)dist_to(&self_pos, &opp_pos) < 160.0) {
                    ai_set_mode(ai_mode::EngageNearbyOpponent);
                    return;
                }
            } else if ((f64)dist_to(&self_pos, &partner->point_120) < 160.0 && skill_roll()) {
                ai_press_focus_switch();
                return;
            }
        }
    }
    if (ai_decide_at_distance())
        return;
    if ((o->meter_flags & meter_flags::FinisherMode) && ai_decide_change_area())
        return;
    ai_decide_standing();
}

}  // namespace

namespace {

// N64 0x800FD0F0: ai_set_mode with an argument for the mode in AI block +0x86 (and without the mode
// flag 0x01 that ai_set_mode sets).
void ai_set_mode_arg(s32 mode, s16 arg) {
    mem_w32(blk(AI_MODE), (u32)mode);
    mem_w16(blk(AI_RETURN_MODE), (u16)arg);
    mem_w32(blk(AI_STEP), 0);
    mem_w32(blk(AI_SUB_STEP), 0);
    mem_w16(blk(AI_OPP_STATE), (u16)g_ai_opp->state);
    mem_w8(blk(AI_FLAGS), mem_u8(blk(AI_FLAGS)) & 0xFC);
}

// N64 0x800F9C9C: 1 when another loaded wrestler (not the CPU nor its opponent) going after the same
// opponent is in state 10, 97-98, 113-119 or 121-123 (on the turnbuckle, in a ground attack,
// or in a move on or off the ropes, apron or turnbuckle).
s32 ai_third_party_active() {
    const Wrestler *self = g_ai_self;
    for (s32 i = 0; i < 4; i++) {
        const Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1 || w->slot == self->slot || w->slot == g_ai_opp->slot || w->opponent != self->opponent)
            continue;
        s32 other_state = w->state;
        if (other_state == state::TurnbucklePerch || other_state == state::BareHandedGroundAttack || other_state == state::RunningGroundAttack || (other_state >= 113 && other_state <= 119) || (other_state >= 121 && other_state <= 123))
            return 1;
    }
    return 0;
}

// N64 0x800F9C6C: mode 19 (pick the opponent up) unless a third party is busy with it; 1 when set.
s32 ai_try_pick_up() {
    if (ai_third_party_active())
        return 0;
    ai_set_mode(ai_mode::WalkToDownedOpponentAndPickUp);
    return 1;
}

// N64 0x800F96CC: the slot's second CPU list (count 0x801594E2 + 12 x slot, entries 0x8016B940 + 32 x
// slot: moves 209-216, the strikes on a downed opponent); 1 when it set a mode.
// - A favourite at 40% (always when there is nothing else), else another entry.
// - 209 / 210 / 213 / 214: mode 22 (or walk up, 48, beyond the perceived reach +0x7C).
// - 211 / 212 / 215 / 216: mode 77.
s32 ai_list_pick_a(s32 slot) {
    s32 count = mem_s16(A_AI_LIST_A_COUNT + 12u * (u32)slot);
    s32 fav[8], rest[8];
    s32 fav_count = ai_list_filter(count, fav, rest, A_AI_LIST_A + 32u * (u32)slot);
    s32 rest_count = count - fav_count;
    auto act = [](s32 move) -> s32 {
        switch (move) {
        case 209: case 210: case 213: case 214:
            ai_set_mode(mem_f32(blk(AI_BODY_DIST)) < mem_f32(blk(AI_DIST)) ? ai_mode::WalkToDownedOpponent : ai_mode::StrikeDownedOpponent);
            return 1;
        case 211: case 212: case 215: case 216:
            ai_set_mode(ai_mode::CLeftOrStrikeAtDownedOpponentVariant1);
            return 1;
        default:
            return 0;
        }
    };
    if (fav_count != 0 && chance_check(rest_count == 0 ? 1000 : 400) && act(fav[NM_REM(rand_pool_next(), fav_count)]))
        return 1;
    if (rest_count <= 0)
        return 0;
    return act(rest[NM_REM(rand_pool_next(), rest_count)]);
}

// N64 0x800F9894: the slot's first CPU list (count 0x801594E0 + 12 x slot, entries 0x8016B658 + 48 x
// slot: the ground grapples 236-250 and 155-158); 1 when it set a mode.
// - Not while a third party is busy.
// - Beyond the perceived reach: walk up (48).
// - Only the entries 236+ count (all in finisher mode); 40% a favourite among them looked up in the
//   pairs at 0x8014582C (move, arg) starts mode 110 with that arg.
// - Otherwise the ground grapple (23).
s32 ai_list_pick_b(s32 slot) {
    if (ai_third_party_active())
        return 0;
    if (mem_f32(blk(AI_BODY_DIST)) < mem_f32(blk(AI_DIST))) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return 1;
    }
    u32 list = A_AI_LIST_B + 48u * (u32)slot;
    u32 count_at = A_AI_LIST_COUNTS + 12u * (u32)slot;
    s32 n;
    if (g_ai_self->meter_flags & meter_flags::FinisherMode) {
        n = mem_s16(count_at);
    } else {
        n = 0;
        for (s32 i = 0; i < mem_s16(count_at); i++)
            n += mem_s16(list + 4u * (u32)i) >= 236;
    }
    s32 fav[12], rest[12];
    s32 fav_count = ai_list_filter(n, fav, rest, list);
    if (chance_check(400) && fav_count != 0) {
        s32 move = fav[NM_REM(rand_pool_next(), fav_count)];
        for (s32 i = 0; i < n; i++) {
            if (move == mem_s16(0x8014582C + 4u * (u32)i)) {
                ai_set_mode_arg(ai_mode::CLeftTurningAway, mem_s16(0x8014582E + 4u * (u32)i));
                return 1;
            }
        }
    }
    ai_set_mode(ai_mode::GrappleUnlessPickUpMove);
    return 1;
}

// N64 0x800FD5FC: how far a point is from ring side 0-3 (the ring edges at +-230): 230 - z, 230 - x,
// z + 230, x + 230; 230 for any other side.
f32 ai_side_distance(s32 side, const Vec3 *point) {
    switch (side) {
    case ring_side::Far: return (f32)(230.0 - (f64)point->z);
    case ring_side::Right: return (f32)(230.0 - (f64)point->x);
    case ring_side::Near: return (f32)((f64)point->z + 230.0);
    case ring_side::Left: return (f32)((f64)point->x + 230.0);
    default: return 230.0f;
    }
}

// N64 0x800F847C: 1 when the ring side behind the CPU (its direction to the opponent / 2, ^ 2) is
// more than 60 + 7 x walk_speed and under 250 from the CPU: out (when given) gets the side and the
// frames to walk there ((distance - 60) / speed, as s8).
s32 ai_side_target(s32 *out) {
    f32 speed = walk_speed(g_ai_self, 8);
    f32 min_dist = (f32)((f64)(speed * 7.0f) + 60.0);
    Vec3 self_pos = ai_self_point(), opp_pos = ai_opp_point();
    s32 side = (dir8_to(&self_pos, &opp_pos) / 2) ^ 2;
    f32 dist = ai_side_distance(side, &self_pos);
    if (!(min_dist < dist) || !((f64)dist < 250.0))
        return 0;
    if (out) {
        out[0] = side;
        out[1] = (s8)(s32)(((f64)dist - 60.0) / (f64)speed);
    }
    return 1;
}

// N64 0x800F8594: 1 when the CPU can line up with the opponent against a ring side (mode 89).
// - The side behind the CPU, away from the opponent, is more than 60 + 7 x walk_speed away.
// - From the CPU's spot on that side's edge (x or z at +-230, y 0) the opponent lies within 227 of the
//   side's direction (0x8014D1E8) and within the list block's reach (+0x68) + 50.
// - out (when given) gets the side and the frames to walk there.
s32 ai_line_up(s32 *out) {
    f32 speed = walk_speed(g_ai_self, 8);
    f32 min_dist = (f32)((f64)(speed * 7.0f) + 60.0);
    Vec3 self_pos = ai_self_point(), opp_pos = ai_opp_point();
    s32 side = (dir8_to(&self_pos, &opp_pos) / 2) ^ 2;
    f32 dist = ai_side_distance(side, &self_pos);
    if (!(min_dist < dist))
        return 0;
    Vec3 edge = {0.0f, 0.0f, 0.0f};
    switch (side) {
    case ring_side::Far: edge.x = self_pos.x; edge.z = 230.0f; break;
    case ring_side::Right: edge.x = 230.0f; edge.z = self_pos.z; break;
    case ring_side::Near: edge.x = self_pos.x; edge.z = -230.0f; break;
    default: edge.x = -230.0f; edge.z = self_pos.z; break;
    }
    if (abs_i(angle_diff(angle_to(&edge, &opp_pos), mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)side))) >= 227)
        return 0;
    if (!((f64)dist_to(&edge, &opp_pos) < (f64)mem_f32(mem_u32(blk(AI_REACHES)) + 0x68) + 50.0))
        return 0;
    if (out) {
        out[0] = side;
        out[1] = (s32)(((f64)dist - 60.0) / (f64)speed);
    }
    return 1;
}

// N64 0x800F9D70: in the ring against an opponent down (15) longer than a time, with a move-set bit;
// 1 when set.
// - kind 1: mode 91 (45 frames, attrs +0x38 0x2000).
// - kind 2: mode 67 (30, 0x40000).
// - kind 0: mode 92 (60, 0x4000).
s32 ai_try_ground_move(s32 kind) {
    s32 min_down, mode;
    u32 bit;
    switch (kind) {
    case 1: min_down = 45; bit = 0x2000; mode = ai_mode::RopesAerialAtDownedOpponent; break;
    case 2: min_down = 30; bit = 0x40000; mode = ai_mode::RunAtCarriedOpponent; break;
    case 0: min_down = 60; bit = 0x4000; mode = ai_mode::GoToCorner; break;
    default: return 0;
    }
    if (!(mem_u16(blk(AI_WHERE)) & 1) || mem_s32(blk(AI_SIT_OPP)) != 15 || !(min_down < mem_s16(blk(AI_OPP_DOWN))) ||
        !(mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & bit))
        return 0;
    ai_set_mode(mode);
    return 1;
}

// N64 0x800FAB0C: mode 67 against a dazed opponent (16) down 31+ frames, in the ring or on the
// apron side (where-class 0x09), with the move-set bit attrs +0x38 0x20000 (or in finisher mode
// +0x3C 0x8000000); 1 when set.
s32 ai_try_run_at_dazed_opponent() {
    const Wrestler *self = g_ai_self;
    if (!(mem_u16(blk(AI_WHERE)) & 9) || mem_s32(blk(AI_SIT_OPP)) != 16 || mem_s16(blk(AI_OPP_DOWN)) < 31)
        return 0;
    if (!((self->meter_flags & meter_flags::FinisherMode) && (mem_u16(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x800)) && !(mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x20000))
        return 0;
    ai_set_mode(ai_mode::RunAtCarriedOpponent);
    return 1;
}

// N64 0x800F66B8: mode 89 (run the opponent against the ropes side) in the ring when the CPU lines
// up (ai_line_up) with the move-set bit attrs +0x38 0x80000: against a lying opponent (19) after a
// skill roll, or one down longer than the trait +37 time (0x80145574); 1 when set.
s32 ai_try_line_up_on_lying_opponent() {
    const Wrestler *self = g_ai_self;
    if (!(mem_u16(blk(AI_WHERE)) & 1) || !(u8)ai_line_up(nullptr))
        return 0;
    bool lying = mem_s32(blk(AI_SIT_OPP)) == 19 && chance_check(mem_s32(blk(AI_SKILL))) &&
                 (mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x80000);
    bool long_down = mem_s16(0x80145574 + 2u * (u32)(s32)mem_s8(kTraits[7].global)) < mem_s16(blk(AI_OPP_DOWN)) &&
                     (mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x80000);
    if (!lying && !long_down)
        return 0;
    ai_set_mode(ai_mode::LineUpOnLyingOpponent);
    return 1;
}

// N64 0x800F9A70: the slot's third CPU list (count 0x801594E4 + 12 x slot, entries 0x80159630 + 16 x
// slot: 261, 269, 270, 274), not at an opponent on the floor; 1 when it acted.
// - A favourite at 50%, else another.
// - 269 ai_try_ground_move(1), 270 (0), 274 (2), 261 the corner climb.
s32 ai_list_pick_c(s32 slot) {
    if (g_ai_opp->location & location::OnFloor)
        return 0;
    s32 count = mem_s16(A_AI_LIST_C_COUNT + 12u * (u32)slot);
    if (count == 0)
        return 0;
    s32 fav[4], rest[4];
    s32 fav_count = ai_list_filter(count, fav, rest, A_AI_LIST_C + 16u * (u32)slot);
    s32 rest_count = count - fav_count;
    auto act = [](s32 move) -> s32 {
        switch (move) {
        case 269: return ai_try_ground_move(1);
        case 270: return ai_try_ground_move(0);
        case 274: return ai_try_ground_move(2);
        case 261: return ai_try_corner_climb();
        default: return 0;
        }
    };
    if (fav_count != 0 && chance_check(500) && act(fav[NM_REM(rand_pool_next(), fav_count)]))
        return 1;
    if (rest_count <= 0)
        return 0;
    return act(rest[NM_REM(rand_pool_next(), rest_count)]) ? 1 : 0;
}

// N64 0x800FA920: the slot's fourth CPU list (count 0x801594E6 + 12 x slot, entries 0x8016B620 + 12 x
// slot: 256, 273, 278), not at an opponent on the floor; 1 when it acted.
// - A favourite at 50%, else another.
// - 273 ai_try_run_at_dazed_opponent, 278 ai_try_line_up_on_lying_opponent, 256 the corner climb.
s32 ai_list_pick_d(s32 slot) {
    if (g_ai_opp->location & location::OnFloor)
        return 0;
    s32 count = mem_s16(A_AI_LIST_D_COUNT + 12u * (u32)slot);
    if (count == 0)
        return 0;
    s32 fav[3], rest[3];
    s32 fav_count = ai_list_filter(count, fav, rest, A_AI_LIST_D + 12u * (u32)slot);
    s32 rest_count = count - fav_count;
    auto act = [](s32 move) -> s32 {
        switch (move) {
        case 273: return ai_try_run_at_dazed_opponent();
        case 278: return ai_try_line_up_on_lying_opponent();
        case 256: return ai_try_corner_climb();
        default: return 0;
        }
    };
    if (fav_count != 0 && chance_check(500) && act(fav[NM_REM(rand_pool_next(), fav_count)]))
        return 1;
    if (rest_count <= 0)
        return 0;
    return act(rest[NM_REM(rand_pool_next(), rest_count)]) ? 1 : 0;
}

// N64 0x800F95A0: whether the finisher fits a downed opponent (action_flags 0x08), 1 on a passed roll.
// - The kind: face down (pose_flags 0x01) 3 / 7 with the CPU within 1024 of the opponent's facing
//   (AI +0x64), else 1 / 5; face up 0 / 4 within, else 2 / 6 (the higher with the opponent sitting,
//   action_flags 0x10).
// - The move for the kind (0x8014581C) must have the move-set flag 0x200: a roll of 500 (1000 with
//   0x8000).
s32 ai_finisher_kind() {
    const Wrestler *o = g_ai_opp;
    if (!(o->action_flags & action_flags::Down))
        return 0;
    bool facing = abs_i(angle_diff(mem_s32(blk(AI_ANGLE)), o->facing)) < 1024;
    bool sitting = (o->action_flags & action_flags::Sitting) != 0;
    s32 kind;
    if (o->pose_flags & pose_flags::FaceDown)
        kind = facing ? (sitting ? 7 : 3) : (sitting ? 5 : 1);
    else
        kind = facing ? (sitting ? 4 : 0) : (sitting ? 6 : 2);
    s32 move = mem_s16(0x8014581C + 2u * (u32)kind);
    u32 move_flags = mem_u32(mem_u32(blk(AI_MOVESET)) + 36u * (u32)move + 0x20);
    if (!(move_flags & 0x200))
        return 0;
    return chance_check((move_flags & 0x8000) ? 1000 : 500) ? 1 : 0;
}

// N64 0x800F9288: whether the CPU goes for its finisher (1 when it set a mode).
// - Only in the ring (or on the floor under rule 0x4000), with rule 0x20, both legal and the
//   opponent's perceived spirit under 81.
// - Armed for it (misc_flags 0x04, mode 116, or below 30 opponent health with misc_flags 0x02): mode 24
//   when ai_finisher_kind says it fits, else mode 110 with arg 8.
// - Otherwise below 40 opponent health: a roll of 100 (200 with time limit option 1) x match minutes;
//   the opponent down 90+ frames, its last_damage 30+ or in the TKO check (46); then a roll of
//   20 x last_damage + 2 x (15 or 25) x minutes (x1.5 with misc_flags 0x01, again with the finish plan and
//   misc_flags 0x02) for the same choice.
s32 ai_finisher_check() {
    const Wrestler *self = g_ai_self;
    const Wrestler *o = g_ai_opp;
    u16 where = mem_u16(blk(AI_WHERE));
    if (!(where & 0x101) || (!(where & 1) && !(g_match_rules & match_rules::FallsCountAnywhere)) || !(g_match_rules & match_rules::Pin) ||
        !(self->role_flags & role_flags::Legal) || !(o->role_flags & role_flags::Legal) || mem_s16(blk(AI_OPP_SPIRIT)) >= 81)
        return 0;
    bool armed = (self->misc_flags & misc_flags::GrappleFinisher) || mem_s32(blk(AI_MODE)) == ai_mode::RunOffRopes;
    if (mem_s16(blk(AI_OPP_HEALTH)) < 30 && (self->misc_flags & misc_flags::OwnFinisher))
        armed = true;
    if (!armed) {
        if (mem_s16(blk(AI_OPP_HEALTH)) >= 40)
            return 0;
        bool five_minutes = mem_s8(A_TIME_LIMIT) == time_limit::Min5;
        s32 minutes = g_match_clock[0];
        if (!chance_check((five_minutes ? 200 : 100) * minutes))
            return 0;
        if (!((f32)mem_s16(blk(AI_OPP_DOWN)) > 90.0f) && o->last_damage < 30 && o->state != state::TechnicalKnockoutStagger)
            return 0;
        s32 chance = 20 * o->last_damage + 2 * ((five_minutes ? 25 : 15) * minutes);
        if (self->misc_flags & misc_flags::FavouriteMove)
            chance = (s32)((f64)chance * 1.5);
        if (mem_u8(A_AI_FINISH_PLAN + (u32)self->slot) && (self->misc_flags & misc_flags::OwnFinisher))
            chance = (s32)((f64)chance * 1.5);
        if (!chance_check(chance))
            return 0;
    }
    if (ai_finisher_kind())
        ai_set_mode(ai_mode::Grapple);
    else
        ai_set_mode_arg(ai_mode::CLeftTurningAway, 8);
    return 1;
}

}  // namespace

namespace {

// N64 0x800FA5E0: at a downed opponent, the far choice (1 when it set a mode, except mode 6).
// - Lying (19): 55.
// - Beyond 200: a 60% roll and the trait +37 chance (0x80145864) to run at it (10).
// - Then 6 or 9: healthy (100+) 50 / 50; hurt, in the ring, 25% a favourite of moves 192 / 194 / 196 /
//   198 (move-set flag 0x8000) for modes 11 / 12 / 13 / 14, else 90% 9.
// - 9: beyond 200 walk up (48).
// - 6: beyond 200 48, else mode 6, returning 0.
s32 ai_decide_vs_down_far(s32 slot) {
    (void)slot;
    if (mem_s32(blk(AI_SIT_OPP)) == 19) {
        ai_set_mode(ai_mode::LongWait);
        return 1;
    }
    if ((f64)mem_f32(blk(AI_DIST_P)) > 200.0 && chance_check(600) &&
        chance_check(mem_s16(0x80145864 + 2u * (u32)(s32)mem_s8(kTraits[7].global)))) {
        ai_set_mode(ai_mode::RunAndStrike);
        return 1;
    }
    s32 choice;
    if (mem_s16(blk(AI_OPP_HEALTH)) >= 100) {
        choice = chance_check(500) ? 9 : 6;
    } else {
        if ((mem_u16(blk(AI_WHERE)) & 1) && chance_check(250)) {
            u32 moveset = mem_u32(blk(AI_MOVESET));
            static const s32 kMoves[4] = {192, 194, 196, 198};
            for (s32 i = 0; i < 4; i++) {
                if (mem_u32(moveset + 36u * (u32)kMoves[i] + 0x20) & 0x8000) {
                    ai_set_mode(ai_mode::SideStepAndRun + i);
                    return 1;
                }
            }
        }
        choice = chance_check(900) ? 9 : 6;
    }
    if (choice == 9) {
        ai_set_mode((f64)mem_f32(blk(AI_DIST_P)) > 200.0 ? ai_mode::WalkToDownedOpponent : ai_mode::StrikeThenFollowUp);
        return 1;
    }
    if ((f64)mem_f32(blk(AI_DIST_P)) > 200.0) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return 1;
    }
    ai_set_mode(ai_mode::Strike);
    return 0;
}

// N64 0x800FA7C8: at a downed opponent, the near choice (always sets a mode; 1).
// - Lying (19): 55.
// - Healthy: 50 / 50 modes 1 / 2.
// - Hurt: in the ring 25% a favourite move 104 / 105 for modes 4 / 5, else 90% 2.
// - Mode 1 beyond 160, mode 2 beyond 130: walk up (48).
s32 ai_decide_vs_down_near(s32 slot) {
    (void)slot;
    if (mem_s32(blk(AI_SIT_OPP)) == 19) {
        ai_set_mode(ai_mode::LongWait);
        return 1;
    }
    s32 choice;
    if (mem_s16(blk(AI_OPP_HEALTH)) >= 100) {
        choice = chance_check(500) ? 2 : 1;
    } else {
        if ((mem_u16(blk(AI_WHERE)) & 1) && chance_check(250)) {
            u32 moveset = mem_u32(blk(AI_MOVESET));
            if (mem_u32(moveset + 36u * 104u + 0x20) & 0x8000) {
                ai_set_mode(ai_mode::LineUpAndRunIn);
                return 1;
            }
            if (mem_u32(moveset + 36u * 105u + 0x20) & 0x8000) {
                ai_set_mode(ai_mode::LineUpAndRunInAlternate);
                return 1;
            }
        }
        choice = chance_check(900) ? 2 : 1;
    }
    f64 dist = (f64)mem_f32(blk(AI_DIST_P));
    ai_set_mode(dist > (choice == 1 ? 160.0 : 130.0) ? ai_mode::WalkToDownedOpponent : choice);
    return 1;
}

// N64 0x800F9FB4: at a lying or dazed opponent, after a skill roll.
// - A choice 0-2: 40% the trait +25 (opponent health 100+) or +26 level, else random; on the floor 2
//   becomes 0 or 1.
// - In finisher mode: with 301+ frames of the mode left, choice 2 and the turnbuckle dive 257
//   (has-move bit attrs +0x3C 0x200) a roll of 200 (450 with move 257 a favourite) for mode 65; else beyond 130
//   walk up (48), lying (19) 55, else the grapple (2; chance_check(0) for 1).
// - Otherwise choice 0 ai_decide_vs_down_far, 1 ai_decide_vs_down_near, 2 ai_list_pick_d.
void ai_decide_vs_lying_b() {
    Wrestler *self = g_ai_self;
    if (!chance_check(mem_s32(blk(AI_SKILL))))
        return;
    s32 choice = 0;
    if (mem_s16(blk(AI_OPP_HEALTH)) >= 100)
        choice = chance_check(400) ? mem_s8(kTraits[0].global) : rand_pool_next() % 3;
    if (mem_s16(blk(AI_OPP_HEALTH)) < 100)
        choice = chance_check(400) ? mem_s8(kTraits[1].global) : rand_pool_next() % 3;
    if ((self->location & location::OnFloor) && choice == 2) {
        s32 coin = rand_pool_next() % 2;
        if (coin == 0)
            choice = 0;
        else if (coin == 1)
            choice = 1;
    }
    if (self->meter_flags & meter_flags::FinisherMode) {
        if (self->spirit_timer >= 301 && choice == 2 && (mem_u16(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x200) &&
            chance_check((mem_u32(mem_u32(blk(AI_MOVESET)) + 36u * 257u + 0x20) & 0x8000) ? 450 : 200)) {
            ai_set_mode(ai_mode::RunToCornerAndClimb);
            return;
        }
        if ((f64)mem_f32(blk(AI_DIST)) > 130.0)
            ai_set_mode(ai_mode::WalkToDownedOpponent);
        else if (mem_s32(blk(AI_SIT_OPP)) == 19)
            ai_set_mode(ai_mode::LongWait);
        else
            ai_set_mode(chance_check(0) ? ai_mode::EngageNearbyOpponent : ai_mode::GrappleApproach);
        return;
    }
    switch (choice) {
    case 0: ai_decide_vs_down_far(self->slot); break;
    case 1: ai_decide_vs_down_near(self->slot); break;
    case 2: ai_list_pick_d(self->slot); break;
    default: break;
    }
}

// N64 0x800FA26C: the finish plan against a lying or dazed opponent (1 when it acted).
// - Armed: hold R (0x10).
// - Lying (19): 55, beyond 130 walk up (48).
// - SPECIAL: the taunt (50).
// - Then the plan's move (0x8016B580 by slot; none: 0), not with target bit 0x08 outside finisher mode:
//   257 (finisher mode only) and 256 the corner climb, 105 mode 5, 273 and 275 (finisher mode only)
//   ai_try_run_at_dazed_opponent.
// - Else beyond 130: 48.
// - By the plan's target bits (AI +0x84):
//   - 0x1000: with AI flags 0x10 the grapple (1, 2 with 0x4000) when the opponent faces the CPU, else
//     100; without the flag move 192 / 194 / 196 / 198 / 104 modes 11 / 12 / 13 / 14 / 4, 278
//     ai_try_line_up_on_lying_opponent.
//   - 0x2000: with the flag 1 or 100.
//   - 0x100: with 0x10 (or faced) 2 / 1 by 0x4000, else 100.
//   - 0x200: 9.
s32 ai_decide_vs_lying_c() {
    Wrestler *self = g_ai_self;
    if (self->weapon_flags & weapon_flags::HoldingWeapon)
        mem_w16(blk(AI_HELD), btn::R);
    if (mem_s32(blk(AI_SIT_OPP)) == 19) {
        ai_set_mode((f64)mem_f32(blk(AI_DIST)) > 130.0 ? ai_mode::WalkToDownedOpponent : ai_mode::LongWait);
        return 1;
    }
    if (self->meter_flags & meter_flags::Special) {
        ai_set_mode(ai_mode::TauntForFinisherMode);
        return 1;
    }
    s32 plan = mem_s32(A_AI_FINISHER + 4u * (u32)self->slot);
    if (plan == 0)
        return 0;
    if ((mem_u16(blk(AI_TARGET_BITS)) & 8) && !(self->meter_flags & meter_flags::FinisherMode))
        return 0;
    switch (plan) {
    case 257:
        if (!(self->meter_flags & meter_flags::FinisherMode))
            return 0;
        return ai_try_corner_climb() ? 1 : 0;
    case 256:
        return ai_try_corner_climb() ? 1 : 0;
    case 105:
        ai_set_mode(ai_mode::LineUpAndRunInAlternate);
        return 1;
    case 275:
        if (!(self->meter_flags & meter_flags::FinisherMode))
            return 0;
        return ai_try_run_at_dazed_opponent() ? 1 : 0;
    case 273:
        return ai_try_run_at_dazed_opponent() ? 1 : 0;
    default:
        break;
    }
    if ((f64)mem_f32(blk(AI_DIST)) > 130.0) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return 1;
    }
    u16 target_bits = mem_u16(blk(AI_TARGET_BITS));
    bool flag10 = (mem_u8(blk(AI_FLAGS)) & 0x10) != 0;
    s32 mode;
    if (target_bits & 0x1000) {
        if (flag10) {
            mode = ai_faced_by(self, g_ai_opp) ? ((mem_u16(blk(AI_TARGET_BITS)) & 0x4000) ? ai_mode::GrappleApproach : ai_mode::EngageNearbyOpponent) : ai_mode::SpinDazedOpponent;
        } else {
            switch (mem_s32(A_AI_FINISHER + 4u * (u32)self->slot)) {
            case 194: mode = ai_mode::SideStepAndRunAlternate; break;
            case 104: mode = ai_mode::LineUpAndRunIn; break;
            case 192: mode = ai_mode::SideStepAndRun; break;
            case 198: mode = ai_mode::LineUpAndRunInWithStrikeAlternate; break;
            case 196: mode = ai_mode::LineUpAndRunInWithStrike; break;
            case 278: return ai_try_line_up_on_lying_opponent() ? 1 : 0;
            default: return 0;
            }
        }
    } else if (target_bits & 0x2000) {
        if (!flag10)
            return 0;
        mode = ai_faced_by(self, g_ai_opp) ? ai_mode::EngageNearbyOpponent : ai_mode::SpinDazedOpponent;
    } else if (target_bits & 0x100) {
        if (!(target_bits & 0x10) && !ai_faced_by(self, g_ai_opp))
            mode = ai_mode::SpinDazedOpponent;
        else
            mode = (mem_u16(blk(AI_TARGET_BITS)) & 0x4000) ? ai_mode::GrappleApproach : ai_mode::EngageNearbyOpponent;
    } else if (target_bits & 0x200) {
        mode = ai_mode::StrikeThenFollowUp;
    } else {
        return 0;
    }
    ai_set_mode(mode);
    return 1;
}

// N64 0x800F8C04: the finish plan in the ring (1 when it acted).
// - Armed: hold R (0x10).
// - SPECIAL: the taunt (50).
// - ai_finisher_check (skipped in finisher mode with 150+ frames of the mode left).
// - Then the plan's move (0x8016B580 by slot; none: 0): with target bits a pick-up (ai_try_pick_up);
//   262 (finisher mode only) and 261 the corner climb; 274 ai_try_ground_move(2).
// - Else beyond the perceived reach: walk up (48).
// - Strikes 209-216: modes 73, 74, 78, 79, 75, 76, 80, 81.
// - Unless a third party is busy, the ground grapples 236-250 (even) through mode 110 (maybe drag the
//   downed opponent toward the middle first) returning to mode 82-85 / 96-99 (236 not when its
//   animation is style 2843 and the CPU is under 70 spirit).
s32 ai_decide_finisher() {
    Wrestler *self = g_ai_self;
    if (self->weapon_flags & weapon_flags::HoldingWeapon)
        mem_w16(blk(AI_HELD), btn::R);
    if (self->meter_flags & meter_flags::Special) {
        ai_set_mode(ai_mode::TauntForFinisherMode);
        return 1;
    }
    if (!((self->meter_flags & meter_flags::FinisherMode) && self->spirit_timer >= 150) && ai_finisher_check())
        return 1;
    u32 plan_at = A_AI_FINISHER + 4u * (u32)self->slot;
    if (mem_s32(plan_at) == 0)
        return 0;
    if (mem_u16(blk(AI_TARGET_BITS)) && ai_try_pick_up())
        return 1;
    switch (mem_s32(plan_at)) {
    case 262:
        if (!(self->meter_flags & meter_flags::FinisherMode))
            return 0;
        return ai_try_corner_climb() ? 1 : 0;
    case 261:
        return ai_try_corner_climb() ? 1 : 0;
    case 274:
        return ai_try_ground_move(2) ? 1 : 0;
    default:
        break;
    }
    if (mem_f32(blk(AI_BODY_DIST)) < mem_f32(blk(AI_DIST))) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return 1;
    }
    s32 plan = mem_s32(plan_at);
    if (plan >= 209 && plan <= 216) {
        static const s32 kStrikeModes[8] = {73, 74, 78, 79, 75, 76, 80, 81};
        ai_set_mode(kStrikeModes[plan - 209]);
        return 1;
    }
    if (ai_third_party_active())
        return 0;
    s32 return_mode;
    switch (mem_s32(plan_at)) {
    case 236: {
        s16 anim = mem_s16(A_MOVE_ANIMS + 1096u * (u32)self->slot + 2u * 236u);
        if (mem_s16(A_MOVE_ANIM_BASES + 2u * (u32)(s32)anim) + 13090 == 15933 && mem_s16(blk(AI_SPIRIT)) < 70)
            return 0;
        return_mode = 82;
        break;
    }
    case 238: return_mode = 83; break;
    case 240: return_mode = 84; break;
    case 242: return_mode = 85; break;
    case 244: return_mode = 96; break;
    case 246: return_mode = 97; break;
    case 248: return_mode = 98; break;
    case 250: return_mode = 99; break;
    default: return 0;
    }
    ai_set_mode_arg(ai_mode::CLeftTurningAway, (s16)return_mode);
    return 1;
}

}  // namespace

namespace {

// N64 0x800F4BAC: whether to switch focus to another wrestler (ai_press_focus_switch, C-right; 1 when
// it pressed).
// - One-on-one with allies (type 0x1000): the legal man at an opponent neither legal nor in the ring;
//   with role_flags 0x01 and the slot ^ 1 wrestler loaded with role_flags / entrant_flags 0x02, not the opponent, and
//   no partner hold (partner_action_flags 0xC0); with role_flags 0x02 at a non-legal opponent down, dazed or
//   lying.
// - Otherwise: type 0x20000 at an opponent with role_flags 0x02 but not entrant_flags 0x02.
// - A finished CPU (end_flags 0x01) switches when anyone else (not its opponent) is also finished
//   or is within 160.
// - At a finished opponent: when not itself on the floor, or beyond 160.
// - Someone else held from behind or carried (states 0x80 / 0x82); 0 when that is the CPU, its opponent or
//   its partner.
// - In types 0xC000: not with one fall left and the opponent unfinished; in 0x4000 an opponent in
//   state 163 or with entrant_flags 0x01; with AI flags 0x40 (not with where-class 0x02) an opponent on
//   the floor.
// - Then in types 0x8C000: a chance from the first other free wrestler (by slot) within 160 (1000 unless
//   facing the CPU, 800 when it targets the CPU, else 400; halved against a downed opponent), or 1000
//   for one on the apron within 200 with AI flags 0x40 and the CPU in the ring; rolled beyond 160 of
//   the opponent.
s32 ai_focus_switch_check() {
    const Wrestler *self = g_ai_self;
    const Wrestler *o = g_ai_opp;
    Vec3 self_pos = ai_self_point();
    if (g_match_type & match_type::Singles) {
        bool go = false;
        if ((self->role_flags & role_flags::Legal) && !(o->role_flags & role_flags::Legal) && !(o->location & location::InRing))
            go = true;
        if (!go && (self->role_flags & role_flags::RingsideAlly)) {
            s32 ally_slot = (s16)(self->slot ^ 1);
            const Wrestler *ally = &g_wrestlers[ally_slot];
            if (ally->roster_id != -1 && (ally->role_flags & role_flags::RunIn) && (ally->entrant_flags & entrant_flags::FreshRunIn) && self->opponent != ally_slot &&
                !(self->partner_action_flags & action_flags::InHold))
                go = true;
        }
        if (!go) {
            s32 opp_situation = mem_s32(blk(AI_SIT_OPP));
            if (!(self->role_flags & role_flags::RunIn) || (o->role_flags & role_flags::Legal) || !(opp_situation == 15 || opp_situation == 16 || opp_situation == 19))
                return 0;
        }
        ai_press_focus_switch();
        return 1;
    }
    auto press = []() {
        ai_press_focus_switch();
        return 1;
    };
    if ((g_match_type & match_type::Handicap) && (o->role_flags & role_flags::RunIn) && !(o->entrant_flags & entrant_flags::FreshRunIn))
        return press();
    if (self->end_flags & end_flags::Out) {
        for (s32 i = 0; i < 4; i++) {
            const Wrestler *w = &g_wrestlers[i];
            if (w->roster_id == -1 || w->slot == self->slot || w->slot == o->slot)
                continue;
            if ((w->end_flags & end_flags::Out) || (f64)dist_to(&self_pos, &w->point_120) < 160.0)
                return press();
        }
        return 0;
    }
    if ((o->end_flags & end_flags::Out) && (!(self->location & location::OnFloor) || (f64)mem_f32(blk(AI_DIST_P)) > 160.0))
        return press();
    const Wrestler *partner = &g_wrestlers[self->partner];
    for (s32 i = 0; i < 4; i++) {
        const Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1 || (w->state != state::RearHoldDefender && w->state != state::CarryDefender))
            continue;
        if (w->slot == self->slot || w->slot == o->slot || w->slot == partner->slot)
            return 0;
        return press();
    }
    if (g_match_type & (match_type::Elimination | match_type::TripleThreat)) {
        if (ai_one_fall_left() && !(o->end_flags & end_flags::Out))
            return 0;
        if ((g_match_type & match_type::Elimination) && (o->state == state::RunIn || (o->entrant_flags & entrant_flags::NextEntrantPending)))
            return press();
        if (mem_u8(blk(AI_FLAGS)) & 0x40) {
            if (mem_u16(blk(AI_WHERE)) & 2)
                return 0;
            if (o->location & location::OnFloor)
                return press();
        }
    }
    if (!(g_match_type & (match_type::Elimination | match_type::TripleThreat | match_type::GuestReferee)))
        return 0;
    s32 chance = 0;
    for (s32 i = 0; i < 4 && chance == 0; i++) {
        const Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1 || w->slot == self->slot || w->slot == o->slot || (w->role_flags & role_flags::GuestReferee) ||
            (w->action_flags & action_flags::InHold))
            continue;
        if (w->state != state::RunIn && !(w->entrant_flags & entrant_flags::NextEntrantPending) && (f64)dist_to(&self_pos, &w->point_120) < 160.0) {
            if (ai_faced_by(self, w))
                chance = (w->opponent == self->slot) ? 800 : 400;
            else
                chance = 1000;
            s32 opp_situation = mem_s32(blk(AI_SIT_OPP));
            if (opp_situation == 15 || opp_situation == 16 || opp_situation == 19)
                chance /= 2;
        }
        if ((f64)dist_to(&self_pos, &w->point_120) < 200.0 && (mem_u8(blk(AI_FLAGS)) & 0x40) && (self->location & location::InRing) &&
            (w->location & location::OnApron))
            chance = 1000;
    }
    if ((f64)mem_f32(blk(AI_DIST_P)) > 160.0 && chance_check(chance))
        return press();
    return 0;
}

// N64 0x800F51E4: whether to switch focus (ai_press_focus_switch; 1 when it pressed) to help in a
// tag match (type 0x2000), not while the opponent is held from behind or carried (0x80 / 0x82).
// - Without the free-for-all tag rule (0x40):
//   - The CPU on its apron, not legal: at a legal opponent in the ring with the opponent's partner on
//     the same apron side within 160 (and no partner hold); at a non-legal opponent unless it stands
//     on the same apron side within 160 (then only with the partner hold).
//   - The CPU in the ring, legal: at an opponent on the floor while its partner is not, or a non-legal
//     one; at a non-legal opponent off the ring unless its partner is on the floor; in the ring when
//     its partner is too.
//   - The CPU in the ring, not legal: at a legal opponent on the floor with its partner in the ring.
// - Then (and under rule 0x40) after a skill roll, in the ring with no partner hold and the opponent's
//   partner off the floor, beyond 160 of the opponent: a chance from the opponent's partner within 160
//   (700 unless it faces the CPU, 500 when it targets the CPU, else 250).
s32 ai_tag_help_check() {
    const Wrestler *self = g_ai_self;
    const Wrestler *o = g_ai_opp;
    const Wrestler *opp_partner = &g_wrestlers[o->partner];
    if (!(g_match_type & match_type::Tag) || o->state == state::RearHoldDefender || o->state == state::CarryDefender)
        return 0;
    Vec3 self_pos = ai_self_point();
    auto press = []() {
        ai_press_focus_switch();
        return 1;
    };
    if (!(g_match_rules & match_rules::NoTag)) {
        if ((self->location & location::OnApron) && !(self->role_flags & role_flags::Legal)) {
            if (o->role_flags & role_flags::Legal) {
                if ((o->location & location::InRing) && !(self->partner_action_flags & action_flags::InHold) && (opp_partner->location & location::OnApron) &&
                    self->ring_zone == opp_partner->ring_zone && (f64)dist_to(&self_pos, &opp_partner->point_120) < 160.0)
                    return press();
            } else {
                if (!(o->location & location::OnApron) || self->ring_zone != o->ring_zone || !((f64)mem_f32(blk(AI_DIST_P)) < 160.0))
                    return press();
                return (self->partner_action_flags & action_flags::InHold) ? press() : 0;
            }
        }
        if (self->location & location::InRing) {
            if (self->role_flags & role_flags::Legal) {
                if (o->location & location::OnFloor) {
                    if (!(opp_partner->location & location::OnFloor) || !(o->role_flags & role_flags::Legal))
                        return press();
                    return 0;
                }
                if (!(o->role_flags & role_flags::Legal)) {
                    if (!(o->location & location::InRing))
                        return (opp_partner->location & location::OnFloor) ? 0 : press();
                    if (opp_partner->location & location::InRing)
                        return press();
                }
            } else if ((o->role_flags & role_flags::Legal) && (o->location & location::OnFloor) && (opp_partner->location & location::InRing)) {
                return press();
            }
        }
    }
    if (!chance_check(mem_s32(blk(AI_SKILL))) || (self->partner_action_flags & action_flags::InHold) || !(self->location & location::InRing) ||
        (opp_partner->location & location::OnFloor))
        return 0;
    s32 chance = 0;
    if ((f64)dist_to(&self_pos, &opp_partner->point_120) < 160.0) {
        if (ai_faced_by(self, opp_partner))
            chance = (opp_partner->opponent == self->slot) ? 500 : 250;
        else
            chance = 700;
    }
    if (!((f64)mem_f32(blk(AI_DIST_P)) > 160.0))
        return 0;
    return chance_check(chance) ? press() : 0;
}

}  // namespace

namespace {

// N64 0x800F5614: whether the tag deciders should run (1).
// - In a tag match (type 0x2000): always under the free-for-all rule (0x40) or for a man not legal.
// - Then in a one-on-one match (type 0x1000): with role_flags 0x01 when anyone else loaded has role_flags and
//   entrant_flags 0x02; with role_flags 0x02 when the CPU has entrant_flags 0x02 or anyone else has both.
s32 ai_tag_reach_check() {
    const Wrestler *self = g_ai_self;
    if ((g_match_type & match_type::Tag) && ((g_match_rules & match_rules::NoTag) || !(self->role_flags & role_flags::Legal)))
        return 1;
    if (!(g_match_type & match_type::Singles))
        return 0;
    auto other_marked = [self]() {
        for (s32 i = 0; i < 4; i++) {
            const Wrestler *w = &g_wrestlers[i];
            if (i == self->slot || w->roster_id == -1 || !(w->role_flags & role_flags::RunIn))
                continue;
            if (w->entrant_flags & entrant_flags::FreshRunIn)
                return true;
        }
        return false;
    };
    if ((self->role_flags & role_flags::RingsideAlly) && other_marked())
        return 1;
    if (!(self->role_flags & role_flags::RunIn))
        return 0;
    if (self->entrant_flags & entrant_flags::FreshRunIn)
        return 1;
    return other_marked() ? 1 : 0;
}

// N64 0x800F609C: how the CPU relates to a wrestler's place for a tag (`loc` its location, `quad` /
// `zone` its ring quadrant and zone).
// - 2 when both are in the ring.
// - Under rule 0x4000 (FallsCountAnywhere): from the floor, at one also on the floor, 3 in the same
//   zone, 4 in the same quadrant, else 1; otherwise 1.
// - Without it: 1 at one in the ring; both on the floor 1 in the same zone or quadrant, else 0;
//   else 0.
s32 ai_tag_position(u16 loc, s32 quad, s32 zone) {
    u16 self_loc = g_ai_self->location;
    if (self_loc & loc & location::InRing)
        return 2;
    if (g_match_rules & match_rules::FallsCountAnywhere) {
        if (!(self_loc & location::OnFloor) || !(loc & location::OnFloor))
            return 1;
        if (mem_s16(blk(AI_ZONE_SELF)) == zone)
            return 3;
        return mem_s16(blk(AI_QUAD_SELF)) == quad ? 4 : 1;
    }
    if (loc & location::InRing)
        return 1;
    if (!(self_loc & loc & location::OnFloor))
        return 0;
    if (mem_s16(blk(AI_ZONE_SELF)) == zone)
        return 1;
    return mem_s16(blk(AI_QUAD_SELF)) == quad ? 1 : 0;
}

// N64 0x800F5D9C: 1 when the partner, in the ring, is in the middle of a move that should not be
// broken up: state 66, or states 70 (at step 5), 85, 93, 95 with a move whose move-set flags have
// 0x600.
s32 ai_partner_busy() {
    const Wrestler *partner = &g_wrestlers[g_ai_self->partner];
    if (!(partner->location & location::InRing))
        return 0;
    switch (partner->state) {
    case state::CoverFromStanding:
        return 1;
    case state::GroundGrappleAttacker:
        if (partner->state_step != 5)
            return 0;
        break;
    case state::MoveAttacker: case state::ChainMoveAttacker: case state::CarryMoveAttacker:
        break;
    default:
        return 0;
    }
    return (mem_u32(A_MOVESETS + 19728u * (u32)partner->slot + 36u * (u32)partner->move_num + 0x20) & 0x600) ? 1 : 0;
}

// N64 0x800F5770: the tag-team helper (1 when it acted), by ai_tag_position against the partner.
// - 1 (apart): only while the partner or the partner's opponent is below 64 health.
//   - With the walk flag, not allowed into the ring and the partner busy (ai_partner_busy): on its
//     own team's apron half, at an opponent (its partner while legal) on that one's own team's half,
//     mode 118.
//   - Then with the partner's hold flags (partner_action_flags 0xC0; with the walk flag only when allowed
//     into the ring): with 0x40 at an opponent not held (action_flags 0xC0) the grapple in the ring
//     (ai_try_running_attack(1) beyond 170, else 50% 6 / 1); a held one with the CPU and the
//     opponent's partner both in the ring, or an unheld one, C-right.
//   - Else to the partner (in the ring: 33, 34 from the floor; under rule 0x4000 on the floor: 36
//     from the ring, 33 / 35 from the apron by side, else 34).
// - 2-4 (together): with the partner hold.
//   - With 0x40 (not while the partner is in state 0x7F / 0x81): at an opponent held 0x80 40 for 4
//     else C-right.
//     - 2: in the ring or on the floor beyond 170 a grapple (41 when the partner is within 512 of the
//       CPU's angle to the opponent), else 50% 6 / 1, elsewhere 65% 39 else 41.
//     - 4: 40 in another zone, else as 3.
//     - 3: on the floor beyond 170 a grapple, else 6 / 1, elsewhere 39 / 41.
//   - Without 0x40 (the partner is held): at an opponent holding (0x40) 40 for 4, beyond 170 68 unless
//     the opponent's partner is within 130 and 512 of the angle (6), else 6; not holding, C-right.
s32 ai_tag_reach() {
    Wrestler *self = g_ai_self;
    const Wrestler *o = g_ai_opp;
    const Wrestler *partner = &g_wrestlers[self->partner];
    const Wrestler *opp_partner = &g_wrestlers[o->partner];
    s32 partner_zone = ring_zone_of(&partner->point_120);
    s32 relation = ai_tag_position(partner->location, ring_quadrant(partner), partner_zone);
    auto press = []() {
        ai_press_focus_switch();
        return 1;
    };
    auto set_mode = [](s32 mode) {
        ai_set_mode(mode);
        return 1;
    };
    auto grapple_or = []() {
        if ((f64)mem_f32(blk(AI_DIST)) > 170.0) {
            ai_try_running_attack(1);
            return 1;
        }
        ai_set_mode(chance_check(500) ? ai_mode::Strike : ai_mode::EngageNearbyOpponent);
        return 1;
    };
    if (relation == 1) {
        if (partner->health >= 64 && g_wrestlers[partner->opponent].health >= 64)
            return 0;
        if ((mem_u8(blk(AI_FLAGS)) & 0x20) && !illegal_man_may_be_in_ring(self->slot) && ai_partner_busy() && (self->location & location::OnApron)) {
            bool own_half = (self->slot & 2) ? !(self->ring_zone & 2) : (self->ring_zone & 2) != 0;
            if (own_half) {
                const Wrestler *target = (o->role_flags & role_flags::Legal) ? opp_partner : o;
                if (target->location & location::OnApron) {
                    bool its_half = (target->slot & 2) ? !(target->ring_zone & 2) : (target->ring_zone & 2) != 0;
                    if (its_half)
                        return set_mode(118);
                }
            }
        }
        if (!(self->partner_action_flags & action_flags::InHold))
            return 0;
        if ((mem_u8(blk(AI_FLAGS)) & 0x20) && !illegal_man_may_be_in_ring(self->slot))
            return 0;
        if (self->partner_action_flags & action_flags::Holding) {
            if (!(o->action_flags & action_flags::InHold)) {
                if (mem_u16(blk(AI_WHERE)) & 1)
                    return grapple_or();
            } else if (self->location & opp_partner->location & location::InRing) {
                return press();
            }
        }
        if (!(o->action_flags & action_flags::InHold))
            return press();
        if (partner->location & location::InRing)
            return set_mode((self->location & location::OnFloor) ? 34 : 33);
        if (!(g_match_rules & match_rules::FallsCountAnywhere) || !(partner->location & location::OnFloor))
            return 0;
        if (self->location & location::InRing)
            return set_mode(36);
        if (self->location & location::OnApron)
            return set_mode(((partner_zone ^ 2) == self->ring_zone) ? 33 : 35);
        return set_mode(34);
    }
    if (relation < 2 || relation >= 5)
        return 0;
    if (!(self->partner_action_flags & action_flags::InHold))
        return 0;
    if (self->partner_action_flags & action_flags::Holding) {
        if (partner->state == state::RearHoldAttacker || partner->state == state::CarryAttacker)
            return 0;
        if (o->action_flags & action_flags::Held)
            return relation == 4 ? set_mode(40) : press();
        if (relation == 4 && mem_s16(blk(AI_ZONE_SELF)) != partner_zone)
            return set_mode(40);
        f64 dist = (f64)mem_f32(blk(AI_DIST));
        if (relation == 2) {
            if (mem_u16(blk(AI_WHERE)) & 0x101) {
                if (!(dist > 170.0))
                    return set_mode(chance_check(500) ? 6 : 1);
                if (abs_i(angle_diff(angle_to(&self->point_120, &partner->point_120), mem_s32(blk(AI_ANGLE)))) < 512)
                    return set_mode(41);
                ai_try_running_attack(1);
                return 1;
            }
            return set_mode(chance_check(650) ? 39 : 41);
        }
        if (mem_u16(blk(AI_WHERE)) & 0x100)
            return grapple_or();
        return set_mode(chance_check(500) ? 39 : 41);
    }
    if (!(o->action_flags & action_flags::Holding))
        return press();
    if (relation == 4)
        return set_mode(40);
    if ((f64)mem_f32(blk(AI_DIST)) > 170.0) {
        Vec3 self_point = ai_self_point();
        if (!((f64)dist_to(&self_point, &opp_partner->point_120) < 130.0) ||
            abs_i(angle_diff(angle_to(&self_point, &opp_partner->point_120), mem_s32(blk(AI_ANGLE)))) >= 512)
            return set_mode(68);
    }
    return set_mode(6);
}

// N64 0x800F5E5C: with the opponent held (action_flags 0xC0) and it or the third wrestler (the first loaded
// one that is neither) below 64 health (1 when it acted).
// - At an opponent held (action_flags 0x80): C-right, or nothing when it is held from behind or
//   carried (states 0x80 / 0x82).
// - Else by ai_tag_position against the opponent:
//   - 1: to it (in the ring 33, 34 from the floor; under rule 0x4000 on the floor 36 from the ring,
//     33 / 35 from the apron by side, else 34).
//   - 2 / 3: within 170 mode 6, else 68.
//   - 4: run (40).
s32 ai_tag_extra() {
    const Wrestler *self = g_ai_self;
    const Wrestler *o = g_ai_opp;
    if (!(o->action_flags & action_flags::InHold))
        return 0;
    s32 third = 0;
    for (s32 i = 0; i < 4; i++) {
        const Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1 || other->slot == self->slot || other->slot == o->slot)
            continue;
        third = i;
        break;
    }
    if (o->health >= 64 && g_wrestlers[third].health >= 64)
        return 0;
    if (o->action_flags & action_flags::Held) {
        if (o->state == state::RearHoldDefender || o->state == state::CarryDefender)
            return 0;
        ai_press_focus_switch();
        return 1;
    }
    s32 mode;
    switch (ai_tag_position(o->location, mem_s16(blk(AI_QUAD_OPP)), mem_s16(blk(AI_ZONE_OPP)))) {
    case 1:
        if (o->location & location::InRing) {
            mode = (self->location & location::OnFloor) ? ai_mode::HeadForRingAlternate : ai_mode::HeadForRing;
        } else {
            if (!(g_match_rules & match_rules::FallsCountAnywhere) || !(o->location & location::OnFloor))
                return 0;
            if (self->location & location::InRing)
                mode = ai_mode::LeaveRingThroughRopes;
            else if (self->location & location::OnApron)
                mode = ((s16)(mem_u16(blk(AI_ZONE_OPP)) ^ 2) == self->ring_zone) ? ai_mode::HeadForRing : ai_mode::DropOffApron;
            else
                mode = ai_mode::HeadForRingAlternate;
        }
        break;
    case 2: case 3:
        mode = (f64)mem_f32(blk(AI_DIST)) > 170.0 ? ai_mode::RunInDirection : ai_mode::Strike;
        break;
    case 4:
        mode = ai_mode::Run;
        break;
    default:
        return 0;
    }
    ai_set_mode(mode);
    return 1;
}

}  // namespace

namespace {

// N64 0x80102BDC: 1 in a tag match when the partner is in the ring within 100 of the CPU.
s32 ai_partner_distance() {
    const Wrestler *partner = &g_wrestlers[g_ai_self->partner];
    if (!(g_match_type & match_type::Tag) || !(partner->location & location::InRing))
        return 0;
    return (f64)dist_to(&g_ai_self->point_120, &partner->point_120) < 100.0 ? 1 : 0;
}

// N64 0x800FFE6C: the mode for meeting a runner (mode 15's choice; returns it).
// - In finisher mode: 18 with the finish plan's move 94, or without a plan with the move-set bit
//   attrs +0x3C 0x40000.
// - The list (kind 1: 0x80145D54, else 0x80145D34: s16 move, s16 mode pairs) has 3 entries usable;
//   in the ring with the side behind the CPU within 210: 8 with the rope bits (attrs +0x38
//   0x1800000), else 7.
// - With the plan: its move's mode.
// - With 8 entries and AI flags 0x40: 85% a 50 / 50 of 105 and 106.
// - Else 40% a random favourite (move-set flag 0x8000), else a random entry.
s32 ai_meet_runner_mode(s32 kind) {
    const Wrestler *self = g_ai_self;
    bool has_plan = mem_u8(A_AI_FINISH_PLAN + (u32)self->slot) != 0;
    u32 plan_move = A_AI_FINISHER + 4u * (u32)self->slot;
    if (self->meter_flags & meter_flags::FinisherMode) {
        if (has_plan ? mem_s32(plan_move) == 94 : (mem_u16(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 4) != 0)
            return ai_mode::CatchRunnerVariant3;
    }
    s32 n = 3;
    if (mem_u16(blk(AI_WHERE)) & 1) {
        Vec3 self_point = ai_self_point(), opp_point = ai_opp_point();
        f64 side_dist = (f64)ai_side_distance((dir8_to(&self_point, &opp_point) / 2) ^ 2, &self_point);
        if (mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x1800000)
            n = side_dist < 210.0 ? 8 : 3;
        else
            n = side_dist < 210.0 ? 7 : 3;
    }
    u32 list = (kind == 1) ? 0x80145D54u : 0x80145D34u;
    if (has_plan) {
        for (s32 i = 0; i < n; i++)
            if (mem_s32(plan_move) == mem_s16(list + 4u * (u32)i))
                return mem_s16(list + 4u * (u32)i + 2);
    }
    if (n == 8 && (mem_u8(blk(AI_FLAGS)) & 0x40) && chance_check(850))
        return chance_check(500) ? 105 : 106;
    if (chance_check(400)) {
        s16 favourites[8];
        s32 n_favourites = 0;
        u32 moveset = mem_u32(blk(AI_MOVESET));
        for (s32 i = 0; i < n; i++) {
            u32 entry = list + 4u * (u32)i;
            if (mem_u32(moveset + 36u * (u32)(s32)mem_s16(entry) + 0x20) & 0x8000)
                favourites[n_favourites++] = mem_s16(entry + 2);
        }
        if (n_favourites > 0)
            return favourites[NM_REM(rand_pool_next(), n_favourites)];
    }
    return mem_s16(list + 4u * (u32)NM_REM(rand_pool_next(), n) + 2);
}

// N64 0x800FF1B4: a direction for evading: 0 / 2 / 4 / 6 for the first of the four side angles
// (0x8014D1D8) within 170 of the CPU's angle to the opponent, else 1 / 3 / 5 / 7 for the first ring
// corner whose direction from the CPU is within 170 of it; -1 for none.
s32 ai_run_strike_dir() {
    s32 angle = mem_s32(blk(AI_ANGLE));
    for (s32 i = 0; i < 4; i++)
        if (abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)i), angle)) < 170)
            return 2 * i;
    Vec3 self_point = ai_self_point();
    for (s32 i = 0; i < 4; i++) {
        u32 corner_entry = A_RING_CORNERS + 12u * (u32)i;
        Vec3 corner = {mem_f32(corner_entry), mem_f32(corner_entry + 4), mem_f32(corner_entry + 8)};
        if (abs_i(angle_diff(angle_to(&self_point, &corner), angle)) < 170)
            return 1 + 2 * i;
    }
    return -1;
}

// N64 0x80104B2C: against a strike (8) or a dive (25 / 26), after a skill roll, the frames until the
// opponent's move reaches its active window (anim_player.hit_start less anim_frame, at least 0); else 0.
s32 ai_block_timer() {
    s32 opp_sit = mem_s32(blk(AI_SIT_OPP));
    if (opp_sit != 8 && (opp_sit < 25 || opp_sit > 26))
        return 0;
    if (!chance_check(mem_s32(blk(AI_SKILL))))
        return 0;
    s32 frames = (s32)g_ai_opp->anim_player.hit_start - g_ai_opp->anim_frame;
    return frames < 0 ? 0 : frames;
}

}  // namespace

namespace {

// N64 0x8012D82C: the nearest arena wall hit along a move from the wrestler (1 when one is hit; dist
// and seg, when given, get the distance and the wall).
// - The start is point_120 lifted to pos.y + 10; on the apron pos (y + 10), with pose_flags 0x800 taking
//   point_120's x on ring sides 0 / 2 and its z on 1 / 3.
// - The walls come from the place as in keep_in_bounds, except the floor list is per arena area
//   (0x8014DA2C) and the 0x400 one by ring_zone.
// - Each is tested with segment_hit (kind 0).
s32 nearest_segment_along(const Wrestler *w, const Vec3 *move, f32 *dist, s32 *seg) {
    Vec3 start;
    if (w->location & location::OnApron) {
        start = w->pos;
        start.y = (f32)((f64)start.y + 10.0);
        if (w->pose_flags & pose_flags::ApronLine) {
            if (w->ring_zone == ring_side::Far || w->ring_zone == ring_side::Near)
                start.x = w->point_120.x;
            else if (w->ring_zone == ring_side::Right || w->ring_zone == ring_side::Left)
                start.z = w->point_120.z;
        }
    } else {
        start = w->point_120;
        start.y = (f32)((f64)w->pos.y + 10.0);
    }
    Vec3 end;
    vec_add(&start, move, &end);
    u16 loc = w->location;
    u32 wall_set;
    if (loc & location::InRing) {
        wall_set = A_WALLSET_RING;
    } else if (loc & location::OnApron) {
        wall_set = mem_u32(A_WALLSETS_APRON + 4u * (u32)w->ring_zone);
    } else if (loc & location::OnFloor) {
        s32 arena = mem_s32(A_ARENA);
        wall_set = mem_u32(0x8014DA2C + 4u * (u32)(arena < arena_id::FirstBackstage ? 0 : arena - 9));
    } else if (loc & location::Place40) {
        wall_set = A_WALLSET_PLACE40;
    } else if (loc & location::Place80) {
        wall_set = A_WALLSET_PLACE80;
    } else if (loc & location::Place100) {
        wall_set = A_WALLSET_PLACE100;
    } else if (loc & location::CageWall) {
        wall_set = mem_u32(A_WALLSETS_CAGE_WALL + 4u * (u32)w->ring_zone);
    } else {
        wall_set = A_WALLSET_DEFAULT;
    }
    f32 best = 10000.0f;
    u32 best_wall = 0;
    for (u32 group_entry = wall_set; mem_u32(group_entry) != 0; group_entry += 4) {
        u32 group = mem_u32(group_entry);
        for (u32 wall = mem_u32(group);; wall = mem_u32(wall + 0x2C)) {
            f32 wall_dist;
            if (segment_hit(&start, &end, wall, nullptr, &wall_dist, 0) && wall_dist < best) {
                best = wall_dist;
                best_wall = wall;
            }
            if (wall == mem_u32(group + 4))
                break;
        }
    }
    if (!best_wall)
        return 0;
    if (dist)
        *dist = best;
    if (seg)
        *seg = (s32)best_wall;
    return 1;
}

}  // namespace

namespace {

// N64 0x80101D4C: a direction 0-7 for mode 25's backstage lock-up push (mode flag 0x10). Below
// arena 21: 4 within 180 of x 0, else 3 / 5 by the side of x. Arenas 21-24: toward the arena's
// point (0x80145D74 + 12 x arena) from the CPU's pos at y 0. Others: random.
s32 ai_arena_target() {
    const Wrestler *self = g_ai_self;
    s32 arena = mem_s32(A_ARENA);
    if (arena < arena_id::Area21) {
        if (absf(self->pos.x) <= 180.0f)
            return 4;
        return self->pos.x < 0.0f ? 3 : 5;
    }
    if ((u32)(arena - 21) >= 4)
        return rand_pool_next() % 8;
    Vec3 from = {self->pos.x, 0.0f, self->pos.z};
    u32 point_entry = A_AI_GROUND_MOVE_SLOTS + 12u * (u32)arena;
    Vec3 to = {mem_f32(point_entry), mem_f32(point_entry + 4), mem_f32(point_entry + 8)};
    return dir8_to(&from, &to);
}

}  // namespace

namespace {

// N64 0x80101EF0: the directions 0-7 (out[0], out[1]; -1 for none) from the CPU to the first two
// other loaded wrestlers (not the opponent) sharing its place.
void ai_others_dirs(s32 out[2]) {
    const Wrestler *self = g_ai_self;
    out[0] = out[1] = -1;
    Vec3 self_point = ai_self_point();
    s32 n = 0;
    for (s32 i = 0; i < 4; i++) {
        const Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1 || other->slot == self->slot || other->slot == g_ai_opp->slot || !(self->location & other->location & location::AnyPlace))
            continue;
        out[n++] = (s8)angle_dir8(angle_to(&self_point, &other->point_120));
        if (n >= 2)
            return;
    }
}

// N64 0x80102360: how far ahead the CPU is: (100 / 200 / 300 for kind 0 / 1 / 2, + its perceived
// spirit / 2, - the opponent's spirit / 4 and health) / 2.
s32 ai_advantage(s32 kind) {
    s32 base = kind == 1 ? 200 : 100;
    if (kind == 2)
        base = 300;
    s32 own_score = base + mem_s16(blk(AI_SPIRIT)) / 2;
    return (own_score - (mem_s16(blk(AI_OPP_SPIRIT)) / 4 + mem_s16(blk(AI_OPP_HEALTH)))) / 2;
}

// N64 0x801022F0: a 15% roll when the CPU is well ahead (ai_advantage(1) above 80) and neither
// wrestler is in finisher mode. (Its callers pass 1 or 2, which it ignores.)
s32 ai_chance_by_advantage() {
    if (!(ai_advantage(1) > 80) || (g_ai_self->meter_flags & meter_flags::FinisherMode) || (g_ai_opp->meter_flags & meter_flags::FinisherMode))
        return 0;
    return chance_check(150) ? 1 : 0;
}

// N64 0x80101E44: a free direction for the lock-up push: the first of the three by the CPU's facing
// (0x80145EA0) not toward another wrestler (ai_others_dirs), else a random even one.
s32 ai_lockup_free_dir() {
    s32 facing_dir = (s8)angle_dir8(g_ai_self->facing);
    s32 other_dirs[2];
    ai_others_dirs(other_dirs);
    u32 row = 0x80145EA0 + 3u * (u32)facing_dir;
    for (s32 i = 0; i < 3; i++) {
        s32 dir = mem_s8(row + (u32)i);
        if (dir != -1 && dir != other_dirs[0] && dir != other_dirs[1])
            return dir;
    }
    return 2 * (rand_pool_next() % 4);
}

// N64 0x80101BDC: a ring side 0-3 to push the opponent toward (an index into the d-pad table
// 0x8014D218), from the three sides by the CPU's facing (0x80145E58).
// - The first when it is the farthest and no other wrestler stands that way.
// - Else the second when it beats the third's distance (230 when the third is -1, else 0) and is
//   clear.
// - Else the third, else random.
s32 ai_lockup_dir_move() {
    s32 other_dirs[2];
    ai_others_dirs(other_dirs);
    u32 row = 0x80145E58 + 3u * (u32)angle_dir8(g_ai_self->facing);
    s32 first = mem_s8(row), second = mem_s8(row + 1), third = mem_s8(row + 2);
    Vec3 self_point = ai_self_point();
    f32 first_dist = ai_side_distance(first, &self_point);
    f32 second_dist = ai_side_distance(second, &self_point);
    f32 third_dist = third == ring_side::None ? ai_side_distance(ring_side::None, &self_point) : 0.0f;
    if (second_dist < first_dist && third_dist < first_dist && other_dirs[0] != 2 * first && other_dirs[1] != 2 * first)
        return first;
    if (third_dist < second_dist && other_dirs[0] != 2 * second && other_dirs[1] != 2 * second)
        return second;
    if (third != ring_side::None)
        return third;
    return rand_pool_next() % 4;
}

// N64 0x8010183C: in the lock-up, a rope or floor move (1 when it set a mode); not with grapple_flags
// 0x780 or under the over-the-top rule.
// - In the ring (CPU's z within 510): with a legal man in it, the trait +38 chance (0x80145E40, +150
//   under rule 0x4000; none with the finish plan or time limit option 1), else always: mode 102.
// - On the floor in a ring arena with a legal man, z within 530: the +38 chance (0x80145E4C, halved
//   under 0x4000) or the finish plan: mode 103.
s32 ai_lockup_ropes() {
    const Wrestler *self = g_ai_self;
    const Wrestler *o = g_ai_opp;
    if ((self->grapple_flags & (grapple_flags::Rear | grapple_flags::CornerSlumped | grapple_flags::DefenderOnApron | grapple_flags::AttackerOnApron)) || (g_match_rules & match_rules::OverTheTop))
        return 0;
    s32 trait_38 = mem_s8(kTraits[8].global);
    bool has_plan = mem_u8(A_AI_FINISH_PLAN + (u32)self->slot) != 0;
    if (mem_u16(blk(AI_WHERE)) & 1) {
        if ((f64)mem_f32(A_AI_SELF_POINT + 8) > 510.0)
            return 0;
        s32 chance = 0;
        if ((self->role_flags & role_flags::Legal) || (o->role_flags & role_flags::Legal)) {
            if (!has_plan && mem_s8(A_TIME_LIMIT) != time_limit::Min5) {
                chance = mem_s16(0x80145E40 + 2u * (u32)trait_38);
                if (g_match_rules & match_rules::FallsCountAnywhere)
                    chance += 150;
            }
        } else {
            chance = 1000;
        }
        if (chance_check(chance)) {
            ai_set_mode(ai_mode::LockupDirectionMove);
            return 1;
        }
    }
    if (!(mem_u16(blk(AI_WHERE)) & 0x100) || mem_s32(A_ARENA) >= arena_id::FirstBackstage ||
        (!(self->role_flags & role_flags::Legal) && !(o->role_flags & role_flags::Legal)) || (f64)mem_f32(A_AI_SELF_POINT + 8) > 530.0)
        return 0;
    s32 chance = mem_s16(0x80145E4C + 2u * (u32)trait_38);
    if (g_match_rules & match_rules::FallsCountAnywhere)
        chance /= 2;
    if (chance_check(chance) || has_plan) {
        ai_set_mode(ai_mode::LockupWalkToRing);
        return 1;
    }
    return 0;
}

// N64 0x80101A94: for a corner finisher from the lock-up (mode 117): in the ring with attrs +0x38
// 0x1000000 and move 105's animation style 3674, the first ring corner 230-280 away whose direction
// (0x8014D208) is within 170 of the CPU's facing; -1 for none.
s32 ai_lockup_finisher() {
    const Wrestler *self = g_ai_self;
    if (!(mem_u16(blk(AI_WHERE)) & 1) || !(mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x1000000))
        return -1;
    s16 anim = mem_s16(A_MOVE_ANIMS + 1096u * (u32)self->slot + 2u * 105u);
    if (mem_s16(A_MOVE_ANIM_BASES + 2u * (u32)(s32)anim) + 13090 != 16764)
        return -1;
    for (s32 i = 0; i < 4; i++) {
        f64 corner_dist = (f64)mem_f32(blk(AI_CORNERS) + 4u * (u32)i);
        if (230.0 < corner_dist && corner_dist < 280.0 && abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)i), self->facing)) < 170)
            return i;
    }
    return -1;
}

// N64 0x80101FE8: whether to take the rear hold (mode 111), from the ring, not in singles: in a tag
// match only with the partner in the ring and standing (state 1); in types 0xC000 only with a third
// wrestler (not finished, not in state 163) standing in the ring; then ai_chance_by_advantage.
s32 ai_lockup_rear_hold_check() {
    const Wrestler *self = g_ai_self;
    if (!(self->location & location::InRing) || (g_match_type & match_type::Singles))
        return 0;
    if (g_match_type & match_type::Tag) {
        const Wrestler *partner = &g_wrestlers[self->partner];
        if (!(partner->location & location::InRing) || partner->state != state::Standing)
            return 0;
    }
    if (g_match_type & (match_type::Elimination | match_type::TripleThreat)) {
        bool found = false;
        for (s32 i = 0; i < 4 && !found; i++) {
            const Wrestler *other = &g_wrestlers[i];
            if (other->roster_id == -1 || other->slot == self->slot || other->slot == g_ai_opp->slot || other->state == state::RunIn ||
                (other->entrant_flags & entrant_flags::NextEntrantPending) || other->state != state::Standing)
                continue;
            found = (other->location & location::InRing) != 0;
        }
        if (!found)
            return 0;
    }
    return ai_chance_by_advantage();
}

// N64 0x80102120: whether to carry the opponent, from behind (mode 112): not in singles nor once
// finished.
// - In a tag match the partner must stand (state 1) in the ring with the rope bits for the CPU's place
//   (attrs +0x38 0x500000 from the ring, 0x200000 from the floor).
// - In types 0xC000 the same test on a third wrestler, but the original loop never advances: it only
//   ever looks at slot 0.
// - Then ai_chance_by_advantage.
s32 ai_lockup_carry_check() {
    const Wrestler *self = g_ai_self;
    if ((g_match_type & match_type::Singles) || (self->end_flags & end_flags::Out))
        return 0;
    if (g_match_type & match_type::Tag) {
        const Wrestler *partner = &g_wrestlers[self->partner];
        if (!(partner->location & location::InRing) || partner->state != state::Standing)
            return 0;
        if ((self->location & location::InRing) && !(mem_u32(partner->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x500000))
            return 0;
        if ((self->location & location::OnFloor) && !(mem_u32(partner->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x200000))
            return 0;
    }
    if (g_match_type & (match_type::Elimination | match_type::TripleThreat)) {
        const Wrestler *other = &g_wrestlers[0];
        bool found = other->roster_id != -1 && other->slot != self->slot && other->slot != g_ai_opp->slot && other->state != state::RunIn &&
                     !(other->entrant_flags & entrant_flags::NextEntrantPending) && other->state == state::Standing && (other->location & location::InRing) &&
                     (((self->location & location::InRing) && (mem_u32(other->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x500000)) ||
                      ((self->location & location::OnFloor) && (mem_u32(other->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x200000)));
        if (!found)
            return 0;
    }
    return ai_chance_by_advantage();
}

// N64 0x801011E4: the weak-opponent plan's lock-up action (1 when it acted), in the ring, not with
// grapple_flags 0x600, by the plan's target bits (AI +0x84; 0x08 only in finisher mode).
// - 0x1000 (from the front, grapple_flags 0x180 clear, with AI flags 0x10): 0x08 a push
//   (ai_lockup_dir_move); else the hand must match 0x4000 (grapple_flags 0x04), then 0xC00 mode 120, else
//   the push.
// - 0x2000: in the corner (grapple_flags 0x100) with 0x08 and a strong grapple the plan move 138 (rear) /
//   128 for the special stick (80), without 0x08 mode 26; in the open (grapple_flags 0x684 clear, AI flags
//   0x10) a push along a random d-pad direction (0x8014D228).
// - Otherwise: 0x08 with a strong open grapple, the plan move 81 (0x10, rear) / 70 (front) for the
//   special, else L (the side switch, step 3); without 0x08 the hand must match 0x4000, then 0x10: L
//   from the front, 26 from behind; else 26 from the front.
s32 ai_lockup_special() {
    Wrestler *self = g_ai_self;
    if (self->grapple_flags & (grapple_flags::DefenderOnApron | grapple_flags::AttackerOnApron))
        return 0;
    u16 targets = mem_u16(blk(AI_TARGET_BITS));
    if ((targets & 8) && !(self->meter_flags & meter_flags::FinisherMode))
        return 0;
    if (!(mem_u16(blk(AI_WHERE)) & 1))
        return 0;
    auto step_up = []() { mem_w32(blk(AI_STEP), (u32)(mem_s32(blk(AI_STEP)) + 1)); };
    auto push = [&](u16 buttons) {
        mem_w16(blk(AI_PENDING), (u16)(buttons | btn::CDown));
        step_up();
        return 1;
    };
    auto stick_if_plan = [&](s32 move) {
        if (mem_s32(A_AI_FINISHER + 4u * (u32)self->slot) != move)
            return 0;
        mem_w8(blk(AI_STICK_PENDING), 80);
        step_up();
        return 1;
    };
    auto press_l = []() {
        mem_w16(blk(AI_PRESSED), btn::L);
        mem_w16(blk(AI_HELD), btn::L);
        mem_w32(blk(AI_STEP), 3);
        return 1;
    };
    auto hand_ok = [&]() { return (mem_u16(blk(AI_TARGET_BITS)) & 0x4000) ? (self->grapple_flags & grapple_flags::Strong) != 0 : !(self->grapple_flags & grapple_flags::Strong); };
    if (targets & 0x1000) {
        if ((self->grapple_flags & (grapple_flags::Rear | grapple_flags::CornerSlumped)) || !(mem_u8(blk(AI_FLAGS)) & 0x10))
            return 0;
        if (targets & 8) {
            if (!(self->meter_flags & meter_flags::FinisherMode))
                return 0;
            return push(mem_u16(A_SIDE_DPAD + 2u * (u32)ai_lockup_dir_move()));
        }
        if (!hand_ok())
            return 0;
        if (mem_u16(blk(AI_TARGET_BITS)) & 0xC00) {
            ai_set_mode(ai_mode::Lockup);
            return 1;
        }
        return push(mem_u16(A_SIDE_DPAD + 2u * (u32)ai_lockup_dir_move()));
    }
    u32 flags = self->grapple_flags;
    if (targets & 0x2000) {
        if (flags & grapple_flags::CornerSlumped) {
            if (!(targets & 8)) {
                ai_set_mode(ai_mode::LockupPressMove);
                return 1;
            }
            if ((flags & (grapple_flags::FinisherMode | grapple_flags::Strong)) != (grapple_flags::FinisherMode | grapple_flags::Strong))
                return 0;
            return stick_if_plan((flags & grapple_flags::Rear) ? 138 : 128);
        }
        if ((flags & (grapple_flags::Strong | grapple_flags::Rear | grapple_flags::DefenderOnApron | grapple_flags::AttackerOnApron)) || !(mem_u8(blk(AI_FLAGS)) & 0x10))
            return 0;
        return push(mem_u16(A_CORNER_DPAD + 2u * (u32)(rand_pool_next() % 4)));
    }
    if (targets & 8) {
        if ((flags & (grapple_flags::FinisherMode | grapple_flags::Strong | grapple_flags::CornerSlumped)) != (grapple_flags::FinisherMode | grapple_flags::Strong))
            return 0;
        if ((targets & 0x10) && (flags & grapple_flags::Rear))
            return stick_if_plan(81);
        if (!(targets & 0x10) && !(flags & grapple_flags::Rear))
            return stick_if_plan(70);
        return press_l();
    }
    if (!hand_ok())
        return 0;
    if (mem_u16(blk(AI_TARGET_BITS)) & 0x10) {
        if (self->grapple_flags & grapple_flags::Rear) {
            ai_set_mode(ai_mode::LockupPressMove);
            return 1;
        }
        return press_l();
    }
    if (self->grapple_flags & grapple_flags::Rear)
        return 0;
    ai_set_mode(ai_mode::LockupPressMove);
    return 1;
}

}  // namespace

namespace {

// N64 0x80100624: mode 22, a strike on a downed opponent.
// - Step 0: holds B at an opponent down (15), else back to mode 0 (clearing AI +0x86).
// - Step 1: waits for its own strike (situation 9), else mode 0.
// - Step 2: when the strike is over, the mode saved in +0x86.
void ai_mode_22_strike() {
    switch (mem_s32(blk(AI_STEP))) {
    case 0:
        if (mem_s32(blk(AI_SIT_OPP)) != 15) {
            mem_w16(blk(AI_RETURN_MODE), 0);
            ai_set_mode(ai_mode::Think);
            return;
        }
        mem_w16(blk(AI_HELD), btn::B);
        mem_w32(blk(AI_STEP), 1);
        return;
    case 1:
        if (mem_s32(blk(AI_SIT_SELF)) != 9) {
            mem_w16(blk(AI_RETURN_MODE), 0);
            ai_set_mode(ai_mode::Think);
            return;
        }
        mem_w32(blk(AI_STEP), 2);
        return;
    case 2:
        if (mem_s32(blk(AI_SIT_SELF)) != 9)
            ai_set_mode(mem_s16(blk(AI_RETURN_MODE)));
        return;
    default:
        return;
    }
}

// N64 0x801043B4: against an opponent starting a grapple (state 0x50), after a skill roll, the
// frames before its grab lands (anim_player.hit_start less anim_frame less 1, at least 0); else 0.
s32 ai_evade_timer() {
    const Wrestler *o = g_ai_opp;
    if (o->state != state::GrappleAttempt || !chance_check(mem_s32(blk(AI_SKILL))))
        return 0;
    s32 frames = (s32)o->anim_player.hit_start - o->anim_frame - 1;
    return frames < 0 ? 0 : frames;
}

// N64 0x801042F4: mode 42, the grapple evade.
// - Step 0: the wait (ai_evade_timer).
// - Step 1: when it runs out, L.
// - Step 2: back to mode 0 unless the CPU is in the evade (0x6B).
void ai_mode_42_evade_grapple() {
    switch (mem_s32(blk(AI_STEP))) {
    case 0:
        mem_w32(blk(AI_MODE_TIMER), (u32)ai_evade_timer());
        mem_w32(blk(AI_STEP), 1);
        return;
    case 1: {
        s32 timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
        mem_w32(blk(AI_MODE_TIMER), (u32)timer);
        if (timer > 0)
            return;
        mem_w16(blk(AI_HELD), btn::L);
        mem_w32(blk(AI_STEP), 2);
        return;
    }
    case 2:
        if (g_ai_self->state != state::GrappleEvade)
            ai_set_mode(ai_mode::Think);
        return;
    default:
        return;
    }
}

// N64 0x801057BC: mode 55, a long wait: up to 150 frames while standing (situation 1), the
// opponent not dazed (16) and in the state it was in when the mode began (AI +0x56); then mode 0.
void ai_mode_55_wait_long() {
    switch (mem_s32(blk(AI_STEP))) {
    case 0:
        mem_w32(blk(AI_MODE_TIMER), 150);
        mem_w32(blk(AI_STEP), 1);
        return;
    case 1: {
        if (mem_s32(blk(AI_SIT_OPP)) != 16 && mem_s32(blk(AI_SIT_SELF)) == 1 &&
            mem_s16(blk(AI_OPP_STATE)) == g_ai_opp->state) {
            s32 timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
            mem_w32(blk(AI_MODE_TIMER), (u32)timer);
            if (timer >= 0)
                return;
        }
        ai_set_mode(ai_mode::Think);
        return;
    }
    default:
        return;
    }
}

// N64 0x8010A1D0: modes 105-109, a run with a move at its end.
// - Step 0: the move: 109 A with reach 160, the others the entry for the mode in 0x80145F20 (s16
//   mode, s16 list index, u16 buttons; the reach from the list block's entry); 105 / 106 press
//   C-down (step 3), 107-109 press C-down with the d-pad side away from the opponent (0x8014D220 by
//   dir8 / 2; step 1), or step 3 when already running.
// - Step 1: waits for the run (situation 2 stays, 4 step 2, else 0).
// - Step 2: waits for the run's start (situation 2: step 3, 4 stays, else 0).
// - Step 3 while running (2): at run step 2 within 170 a skill roll against a striking or grappling
//   opponent (8 / 11) presses L, else within the reach + 100 the prepared buttons; a rebound (4)
//   mode 119; situations 5 / 8 / 11 wait; others mode 0.
void ai_mode_105_running() {
    s32 mode = mem_s32(blk(AI_MODE));
    switch (mem_s32(blk(AI_STEP))) {
    case 0: {
        mem_wf32(blk(AI_MODE_DIST), 0.0f);
        if (mode == ai_mode::RunWithAButtonMove) {
            mem_w16(blk(AI_PENDING), btn::A);
            mem_wf32(blk(AI_MODE_DIST), 160.0f);
        } else {
            for (s32 i = 0; i < 4; i++) {
                u32 entry = 0x80145F20 + 6u * (u32)i;
                if (mem_s16(entry) == mode) {
                    mem_wf32(blk(AI_MODE_DIST), mem_f32(mem_u32(blk(AI_REACHES)) + 8u * (u32)(s32)mem_s16(entry + 2)));
                    mem_w16(blk(AI_PENDING), mem_u16(entry + 4));
                    break;
                }
            }
        }
        if (mode < ai_mode::RunWithMoveVariant1)
            return;
        if (mode < ai_mode::RunWithMoveVariant3) {
            mem_w16(blk(AI_HELD), btn::CDown);
            mem_w32(blk(AI_STEP), 3);
            return;
        }
        if (mode >= ai_mode::CLeftTurningAway)
            return;
        if (g_ai_self->state == state::Running) {
            mem_w32(blk(AI_STEP), 3);
            return;
        }
        Vec3 self_point = ai_self_point(), opp_point = ai_opp_point();
        mem_w16(blk(AI_HELD), (u16)(mem_u16(A_SIDE_IN_DPAD + 2u * (u32)(dir8_to(&self_point, &opp_point) / 2)) | btn::CDown));
        mem_w32(blk(AI_STEP), 1);
        return;
    }
    case 1: {
        s32 sit = mem_s32(blk(AI_SIT_SELF));
        if (sit == 2)
            return;
        if (sit == 4)
            mem_w32(blk(AI_STEP), 2);
        else
            ai_set_mode(ai_mode::Think);
        return;
    }
    case 2: {
        s32 sit = mem_s32(blk(AI_SIT_SELF));
        if (sit == 2)
            mem_w32(blk(AI_STEP), 3);
        else if (sit != 4)
            ai_set_mode(ai_mode::Think);
        return;
    }
    case 3:
        switch (mem_s32(blk(AI_SIT_SELF))) {
        case 2: {
            if (g_ai_self->state_step != 2)
                return;
            s32 opp_sit;
            if ((f64)mem_f32(blk(AI_DIST_P)) < 170.0 && chance_check(mem_s32(blk(AI_SKILL))) &&
                ((opp_sit = mem_s32(blk(AI_SIT_OPP))) == 8 || opp_sit == 11)) {
                mem_w16(blk(AI_HELD), btn::L);
                return;
            }
            if ((f64)mem_f32(blk(AI_DIST)) < (f64)mem_f32(blk(AI_MODE_DIST)) + 100.0)
                mem_w16(blk(AI_HELD), mem_u16(blk(AI_PENDING)));
            return;
        }
        case 4:
            ai_set_mode(ai_mode::StopRun);
            return;
        case 5: case 8: case 11:
            return;
        default:
            ai_set_mode(ai_mode::Think);
            return;
        }
    default:
        return;
    }
}

}  // namespace

namespace {

inline s32 ai_step() { return mem_s32(blk(AI_STEP)); }
inline void ai_next_step() { mem_w32(blk(AI_STEP), (u32)(ai_step() + 1)); }
inline void ai_hold(u16 b) { mem_w16(blk(AI_HELD), b); }
inline void ai_press(u16 b) { mem_w16(blk(AI_PRESSED), b); }
inline s32 ai_sit_self() { return mem_s32(blk(AI_SIT_SELF)); }
inline s32 ai_sit_opp() { return mem_s32(blk(AI_SIT_OPP)); }

}  // namespace

// N64 0x801023CC: mode 27 goes straight back to thinking. Modes 28, 93, 137, 140 and 142 are separate copies of it
// (ai_mode_28_do_nothing and the rest, below).
void ai_mode_27_do_nothing() {
    ai_set_mode(ai_mode::Think);
}

// N64 0x80103A5C: Mode 38: the taunt unless the meter is in a mode or the taunt trait is 2, then think.
void ai_mode_38_evade_unless_special() {
    if (!(g_ai_self->meter_flags & (meter_flags::Special | meter_flags::FinisherMode)) && mem_s8(kTraits[9].global) != 2)
        ai_stick_taunt();
    ai_set_mode(ai_mode::Think);
}

// N64 0x8010761C: Mode 71: holds d-pad down until its z is below 330.
void ai_mode_71_walk_down() {
    if ((f64)mem_f32(A_AI_SELF_POINT + 8) < 330.0)
        ai_set_mode(ai_mode::Think);
    ai_hold(btn::DDown);
}

// N64 0x8010C434: Mode 130: standing, C-up with d-pad down; ends unless it's climbing (state 0x6F).
void ai_mode_130_c_up_down() {
    s32 self_state = g_ai_self->state;
    if (self_state == state::Standing) {
        ai_press(btn::CUp);
        ai_hold(btn::DDown);
    } else if (self_state != state::ClimbOnto) {
        ai_set_mode(ai_mode::Think);
    }
}

// N64 0x801050D0: Mode 52: C-left, held while approaching a downed opponent (situation 53).
void ai_mode_52_c_left() {
    if (ai_step() == 0) {
        ai_hold(btn::CLeft);
        ai_next_step();
    } else if (ai_step() == 1 && ai_sit_self() != 53) {
        ai_set_mode(ai_mode::Think);
    }
}

// N64 0x8010A9F4: Modes 111 / 112: in a rear lock-up (13), C-down (111, rear hold) or C-up (112, carry).
void ai_mode_111_lockup_rear_hold() {
    if (ai_sit_self() == 13 && (g_ai_self->grapple_flags & grapple_flags::Rear)) {
        u16 button = mem_s32(blk(AI_MODE)) == ai_mode::LockupRearHold ? btn::CDown : btn::CUp;
        ai_press(button);
        ai_hold(button);
    } else {
        ai_set_mode(ai_mode::Think);
    }
}

// N64 0x8010C51C: Mode 132: holds B while in the strike from the cage wall.
void ai_mode_132_strike_from_cage_wall() {
    if (ai_step() == 0) {
        ai_hold(btn::B);
        ai_next_step();
    } else if (ai_step() == 1 && g_ai_self->state != state::CageWallStrike) {
        ai_set_mode(ai_mode::Think);
    }
}

// N64 0x800FEA94: Mode 7: holds R for 2, 6, 10 or 14 frames (step 0, then rand_pool_next & 0xC + 1 more).
void ai_mode_7_hold_r() {
    if (ai_step() == 0) {
        ai_hold(btn::R);
        s32 roll = rand_pool_next();
        mem_w32(blk(AI_MODE_TIMER), (u32)(roll & 0xC));
        ai_next_step();
    } else if (ai_step() == 1) {
        s32 timer = mem_s32(blk(AI_MODE_TIMER));
        ai_hold(btn::R);
        timer--;
        mem_w32(blk(AI_MODE_TIMER), (u32)timer);
        if (timer < 0)
            ai_set_mode(ai_mode::Think);
    }
}

// N64 0x80104428: Mode 43: waits ai_evade_timer frames, then A, and engages at its step 1.
void ai_mode_43_wait_then_grapple() {
    if (ai_step() == 0) {
        s32 timer = ai_evade_timer();
        mem_w32(blk(AI_MODE_TIMER), (u32)timer);
        ai_next_step();
    } else if (ai_step() == 1) {
        s32 timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
        mem_w32(blk(AI_MODE_TIMER), (u32)timer);
        if (timer <= 0) {
            ai_hold(btn::A);
            ai_set_mode(ai_mode::EngageNearbyOpponent);
            mem_w32(blk(AI_STEP), 1);
        }
    }
}

// N64 0x8010C48C: Mode 131: R when the height difference is under the limit; ends once out of the block.
void ai_mode_131_block_when_level() {
    if (ai_step() == 0) {
        if ((f64)mem_f32(blk(AI_HEIGHT_DIFF)) < mem_f64(0x801506A0)) {
            ai_hold(btn::R);
            ai_next_step();
        }
    } else if (ai_step() == 1 && g_ai_self->state != state::Blocking) {
        ai_set_mode(ai_mode::Think);
    }
}

// N64 0x801047C4: Mode 46: holds R while blocking (situation 14), the opponent in the same state,
// 3 or more frames from the end of its animation.
void ai_mode_46_hold_block() {
    if (ai_step() == 0) {
        ai_hold(btn::R);
        ai_next_step();
    } else if (ai_step() == 1) {
        const Wrestler *o = g_ai_opp;
        if (ai_sit_self() == 14 && mem_s16(blk(AI_OPP_STATE)) == o->state && o->anim_player.frame_count - 3 >= o->anim_frame)
            ai_hold(btn::R);
        else
            ai_set_mode(ai_mode::Think);
    }
}

// N64 0x801074E4: Mode 70: its kick caught (situation 35): A or B at even odds, held.
void ai_mode_70_leg_caught() {
    if (ai_step() == 0) {
        mem_w16(blk(AI_PENDING), chance_check(500) ? btn::A : btn::B);
        ai_next_step();
    } else if (ai_step() == 1) {
        if (ai_sit_self() == 35)
            ai_hold(mem_u16(blk(AI_PENDING)));
        else
            ai_set_mode(ai_mode::Think);
    }
}

// N64 0x80100478: Mode 20: R, then waits through the pick-up (situation 54); on to the mode to come back to.
void ai_mode_20_pickup() {
    switch (ai_step()) {
    case 0:
        ai_hold(btn::R);
        ai_next_step();
        return;
    case 1:
        if (ai_sit_self() == 54) {
            mem_w32(blk(AI_STEP), 2);
            return;
        }
        mem_w16(blk(AI_RETURN_MODE), 0);
        ai_set_mode(ai_mode::Think);
        return;
    case 2:
        if (ai_sit_self() != 54)
            ai_set_mode(mem_s16(blk(AI_RETURN_MODE)));
        return;
    default:
        return;
    }
}

// N64 0x80109008: Mode 94: L at a slumped opponent; through situation 21, then on to the mode to come
// back to (the grapple at its step 1).
void ai_mode_94_corner_set_up() {
    switch (ai_step()) {
    case 0:
        ai_hold(btn::L);
        ai_next_step();
        return;
    case 1:
        if (ai_sit_self() == 21) {
            mem_w32(blk(AI_STEP), 2);
        } else {
            mem_w16(blk(AI_RETURN_MODE), 0);
            ai_set_mode(ai_mode::Think);
        }
        return;
    case 2:
        if (ai_sit_self() != 21) {
            ai_set_mode(mem_s16(blk(AI_RETURN_MODE)));
            if (mem_u16(blk(AI_RETURN_MODE)) == ai_mode::GrappleApproach)
                mem_w32(blk(AI_STEP), 1);
        }
        return;
    default:
        return;
    }
}

// N64 0x801085D8: Mode 88: C-down; running (situation 2), within the list's reach (AI_REACHES +0x60),
// A (at a target on the mat, situation 48, the d-pad instead). Ends with situation 26 over.
void ai_mode_88_run_attack() {
    switch (ai_step()) {
    case 0:
        ai_hold(btn::CDown);
        ai_next_step();
        return;
    case 1:
        if (ai_sit_self() != 2) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (mem_f32(blk(AI_DIST_P)) < mem_f32(mem_u32(blk(AI_REACHES)) + 0x60)) {
            if (ai_sit_opp() != 48) {
                ai_press(btn::A);
                ai_hold(btn::A);
                ai_next_step();
                return;
            }
            ai_press(btn::DPad);
        }
        return;
    case 2:
        if (ai_sit_self() != 26)
            ai_set_mode(ai_mode::Think);
        return;
    default:
        return;
    }
}

// N64 0x80100398: Mode 19: walks to a downed opponent (situation 15), R, then keeps R for the first steps of the
// pick-up (0x38).
void ai_mode_19_pick_up() {
    switch (ai_step()) {
    case 0:
        if (ai_sit_opp() != 15) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (mem_f32(blk(AI_BODY_DIST)) < mem_f32(blk(AI_DIST)))
            ai_hold(ai_dir8_to_target());
        else
            mem_w32(blk(AI_STEP), 1);
        return;
    case 1:
        ai_hold(btn::R);
        ai_next_step();
        return;
    case 2:
        if (g_ai_self->state != state::PickUpDownedOpponentAttacker) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (g_ai_self->state_step < 4)
            ai_hold(btn::R);
        return;
    default:
        return;
    }
}

// N64 0x80105854: Mode 56: walks away from the opponent while it dives (situation 25) at the corner it is within
// 380 of.
void ai_mode_56_dodge_dive() {
    if (ai_step() == 0) {
        Vec3 self_point = ai_self_point(), opp_point = ai_opp_point();
        u16 away = dir8_buttons(dir8_to(&opp_point, &self_point));
        mem_w16(blk(AI_PENDING), away);
        ai_hold(away);
        ai_next_step();
    } else if (ai_step() == 1) {
        if (ai_sit_self() == 1 && 380.0 >= (f64)mem_f32(blk(AI_CORNERS) + 4u * (u32)g_ai_opp->dir) && ai_sit_opp() == 25)
            ai_hold(mem_u16(blk(AI_PENDING)));
        else
            ai_set_mode(ai_mode::Think);
    }
}

// N64 0x8010051C: Mode 21: L, then a counter roll against a grapple attempt.
// - Step 0: L.
// - Step 1: near (under 130), standing, against a grapple attempt (situation 11), a skill roll; L again at 100%
//   (50% in the ring), else 42 or 43.
void ai_mode_21_counter_l() {
    if (ai_step() == 0) {
        ai_hold(btn::L);
        ai_next_step();
        return;
    }
    if (ai_step() != 1)
        return;
    s32 next_mode = ai_mode::Think;
    s32 sit = ai_sit_self();
    if (sit == 1) {
        if ((f64)mem_f32(blk(AI_DIST_P)) < 130.0 && chance_check(mem_s32(blk(AI_SKILL))) && ai_sit_opp() == 11) {
            s32 l_chance = (mem_u16(blk(AI_WHERE)) & 0x101) ? 500 : 1000;
            if (chance_check(l_chance))
                next_mode = ai_mode::PressLButton;
            else
                next_mode = l_chance < 750 ? ai_mode::GrappleEvade : ai_mode::WaitThenGrapple;
        }
    } else if (sit == 14) {
        return;
    }
    ai_set_mode(next_mode);
}

// N64 0x8010AEDC: Mode 115: with the opponent in situation 41, a follow-up strike timed on its recovery.
// - Walks at it (while over 130 away) until 6 frames plus the list's +4 before its animation ends.
// - Then B, held through its strike.
void ai_mode_115_timed_follow_up_strike() {
    switch (ai_step()) {
    case 0:
        if (ai_sit_opp() != 41) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        mem_w32(blk(AI_MODE_TIMER), (u32)(g_ai_opp->anim_frames_left - 6 - mem_s16(mem_u32(blk(AI_REACHES)) + 4)));
        ai_next_step();
        return;
    case 1: {
        s32 timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
        mem_w32(blk(AI_MODE_TIMER), (u32)timer);
        if (timer >= 0) {
            if (mem_f64(0x801505A8) < (f64)mem_f32(blk(AI_DIST)))
                ai_hold(ai_dir8_to_target());
        } else {
            ai_hold(btn::B);
            ai_next_step();
        }
        return;
    }
    case 2:
        if (ai_sit_self() != 8) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (g_ai_self->state == state::Strike)
            ai_hold(btn::B);
        return;
    default:
        return;
    }
}

// N64 0x80109F50: Mode 104: a short walk (0-12 frames) along or across by its ring zone, while standing.
void ai_mode_104_circle() {
    if (ai_step() == 0) {
        s32 zone = mem_s16(blk(AI_ZONE_SELF));
        if (zone == 0 || zone == 2)
            mem_w16(blk(AI_PENDING), chance_check(500) ? btn::DRight : btn::DLeft);
        else if (zone == 1 || zone == 3)
            mem_w16(blk(AI_PENDING), chance_check(500) ? btn::DUp : btn::DDown);
        s32 roll = rand_pool_next();
        mem_w32(blk(AI_MODE_TIMER), (u32)(roll & 0xC));
        ai_hold(mem_u16(blk(AI_PENDING)));
        ai_next_step();
    } else if (ai_step() == 1) {
        if (ai_sit_self() == 1) {
            s32 timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
            mem_w32(blk(AI_MODE_TIMER), (u32)timer);
            if (timer > 0) {
                ai_hold(mem_u16(blk(AI_PENDING)));
                return;
            }
        }
        ai_set_mode(ai_mode::Think);
    }
}

// N64 0x80105BDC: Mode 60: walks 25-42 frames by ring zone and slot, while standing.
void ai_mode_60_walk_zone() {
    if (ai_step() == 0) {
        s32 zone = mem_s16(blk(AI_ZONE_SELF));
        u16 dpad = 0;
        if (zone == 0 || zone == 2)
            dpad = (g_ai_self->slot & 2) ? btn::DRight : btn::DLeft;
        else if (zone == 1 || zone == 3)
            dpad = (g_ai_self->slot & 2) ? btn::DUp : btn::DDown;
        mem_w16(blk(AI_PENDING), dpad);
        s32 roll = rand_pool_next();
        ai_next_step();
        mem_w32(blk(AI_MODE_TIMER), (u32)(roll % 18 + 25));
    } else if (ai_step() == 1) {
        s32 timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
        ai_hold(mem_u16(blk(AI_PENDING)));
        mem_w32(blk(AI_MODE_TIMER), (u32)timer);
        if (timer < 0 || ai_sit_self() != 1)
            ai_set_mode(ai_mode::Think);
    }
}

// N64 0x8010BCC4: Modes 121 / 122: the cage climb from the run.
// - Step 0: C-down toward the opponent's zone.
// - Step 1: running, then C-up (121) or C-right (122) at the wall; the rebound on to step 2.
// - Step 2: the d-pad released at the run's end.
void ai_mode_121_cage_climb() {
    s32 self_state = g_ai_self->state;
    switch (ai_step()) {
    case 0:
        ai_press(btn::CDown);
        ai_hold(mem_u16(A_SIDE_DPAD + 2u * (u32)g_ai_opp->joint_zone) | btn::CDown);
        ai_next_step();
        return;
    case 1:
        if (self_state == state::RunningRopeRebound) {
            mem_w32(blk(AI_STEP), 2);
            return;
        }
        if (self_state >= 5) {
            if (self_state != state::DropDown)
                ai_set_mode(ai_mode::Think);
            return;
        }
        if (self_state != state::Running) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (mem_s32(blk(AI_MODE)) == ai_mode::CageClimbFromRun) {
            ai_press(btn::CUp);
            ai_hold(btn::CUp);
        }
        if (mem_s32(blk(AI_MODE)) == ai_mode::CageClimbFromRunAlternate) {
            ai_press(btn::CRight);
            ai_hold(btn::CRight);
        }
        return;
    case 2:
        if (self_state == state::Running)
            ai_press(btn::DPad);
        else if (self_state != state::RunningRopeRebound)
            ai_set_mode(ai_mode::Think);
        return;
    default:
        return;
    }
}

// N64 0x80108A34: how long to wait before running at a runner headed for the ring side:
// - its frames to that side past 100 (+18),
// - plus its frames to come back over 460 less the reach (AI_REACHES +0x68) and 30,
// - less the walk time and the list's +0x6C.
s32 ai_run_time(s32 walk_frames) {
    u32 lists = mem_u32(blk(AI_REACHES));
    s32 lead = walk_frames + mem_s16(lists + 0x6C);
    Vec3 self_point = ai_self_point(), opp_point = ai_opp_point();
    f32 side_dist = ai_side_distance(dir8_to(&self_point, &opp_point) / 2, &opp_point);
    f32 speed = walk_speed(g_ai_opp, 8);
    f64 frames_out = ((f64)side_dist - 100.0) / (f64)speed;
    f32 reach = (f32)((f64)mem_f32(lists + 0x68) + 30.0);
    f32 back = (f32)(460.0 - (f64)reach) / speed;
    return (s32)((f32)((s32)frames_out + 18) + back) - lead;
}

// N64 0x801088EC: Mode 90: runs to meet a running opponent at a side of the ring.
// - Step 0: a side of the ring to run to (ai_side_target).
// - Step 1: after ai_run_time frames with the opponent running (situation 3), C-down that way.
// - Step 2: A at the runner, or the d-pad released once it has stopped; a rebound keeps running.
void ai_mode_90_run_to() {
    switch (ai_step()) {
    case 0: {
        s32 side_target[2];
        if ((s8)ai_side_target(side_target)) {
            mem_w32(blk(AI_MODE_TIMER), (u32)ai_run_time(side_target[1]));
            mem_w16(blk(AI_PENDING), mem_u16(A_SIDE_DPAD + 2u * (u32)side_target[0]));
            ai_next_step();
            return;
        }
        ai_set_mode(ai_mode::Think);
        return;
    }
    case 1: {
        if (ai_sit_opp() != 3) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        s32 timer = mem_s32(blk(AI_MODE_TIMER));
        if (timer > 0) {
            mem_w32(blk(AI_MODE_TIMER), (u32)(timer - 1));
        } else {
            ai_hold(mem_u16(blk(AI_PENDING)) | btn::CDown);
            ai_next_step();
        }
        return;
    }
    case 2: {
        s32 sit = ai_sit_self();
        if (sit == 4) {
            ai_set_mode(ai_mode::StopRun);
        } else if (sit == 26) {
            return;
        } else if (sit != 2) {
            ai_set_mode(ai_mode::Think);
        } else {
            ai_press(ai_sit_opp() == 3 ? btn::A : btn::DPad);
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x80108238: Mode 86: a quarter turn round the opponent's facing, either way, while standing.
// - Near (under 120) off the apron: a skill roll (skill x 0.2) then chance_check of that 0/1 result (0.2%) goes to
//   BlockDive, so almost never.
void ai_mode_86_circle_then_block() {
    if (ai_step() == 0) {
        s32 dir = angle_dir8(g_ai_opp->facing);
        dir = chance_check(500) ? dir + 2 : dir - 2;
        mem_w16(blk(AI_PENDING), dir8_buttons(dir & 7));
        ai_next_step();
        return;
    }
    if (ai_step() != 1)
        return;
    if (g_ai_self->state != state::Standing) {
        ai_set_mode(ai_mode::Think);
    } else {
        if (!(g_ai_self->location & location::OnApron) && (f64)mem_f32(blk(AI_DIST_P)) < 120.0) {
            s32 skill_roll = chance_check((s32)((f64)mem_s32(blk(AI_SKILL)) * 0.2));
            if (chance_check(skill_roll)) {
                ai_set_mode(ai_mode::BlockDive);
                return;
            }
        }
        ai_hold(mem_u16(blk(AI_PENDING)));
    }
    if (mem_s16(blk(AI_OPP_STATE)) != g_ai_opp->state)
        ai_set_mode(ai_mode::Think);
}

// N64 0x8010E3F4: Mode 144: elimination, after its opponent's fall (end_flags 0x01): runs at whoever is still in.
void ai_mode_144_chase_last() {
    const Wrestler *target = nullptr;
    if ((g_match_type & match_type::Elimination) && (g_ai_opp->end_flags & end_flags::Out)) {
        for (s32 i = 0; i < 4; i++) {
            const Wrestler *other = &g_wrestlers[i];
            if (other != g_ai_self && !(other->end_flags & end_flags::Out)) {
                target = other;
                break;
            }
        }
    }
    if (!target) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    if (ai_step() == 0) {
        ai_hold(dir8_buttons(dir8_to(&g_ai_self->pos, &target->pos)) | btn::CDown);
        ai_next_step();
    } else if (ai_step() == 1) {
        s32 sit = ai_sit_self();
        if (sit != 2) {
            ai_set_mode(sit == 4 ? ai_mode::StopRun : ai_mode::Think);
            return;
        }
        if ((f64)dist_to(&g_ai_self->pos, &target->pos) < 200.0) {
            ai_press(btn::DPad);
            ai_set_mode(ai_mode::StopRun);
        }
    }
}

// N64 0x80109650: Mode 100: L at a dazed opponent, which spins it round (0x97; from a mode that wants it facing
// the CPU).
// - Walks to it (within 90), then L.
// - Through situation 51 (0x97), then the mode to come back to: the grapple at its step 1, modes 4 and 5 at step 4.
void ai_mode_100_spin_dazed_opponent() {
    switch (ai_step()) {
    case 0:
        // no early returns: within 90 the step moves on, a changed opponent state ends the mode, and the
        // direction is held either way
        if ((f64)mem_f32(blk(AI_DIST)) < 90.0)
            mem_w32(blk(AI_STEP), 1);
        if (mem_s16(blk(AI_OPP_STATE)) != g_ai_opp->state)
            ai_set_mode(ai_mode::Think);
        ai_hold(ai_dir8_to_target());
        return;
    case 1:
        ai_hold(btn::L);
        ai_next_step();
        return;
    case 2:
        if (ai_sit_self() == 51) {
            mem_w32(blk(AI_STEP), 3);
            return;
        }
        mem_w16(blk(AI_RETURN_MODE), 0);
        ai_set_mode(ai_mode::Think);
        return;
    case 3:
        if (ai_sit_self() != 51) {
            ai_set_mode(mem_s16(blk(AI_RETURN_MODE)));
            s32 return_mode = mem_s16(blk(AI_RETURN_MODE));
            if (return_mode == 2)
                mem_w32(blk(AI_STEP), 1);
            else if (return_mode >= 4 && return_mode < 6)
                mem_w32(blk(AI_STEP), 4);
        }
        return;
    default:
        return;
    }
}

// N64 0x80100850: for an opponent on the mat (action_flags 0x08): whether the CPU's ground move from where it stands
// starts from a pick-up. Renamed from ai_behind_opponent.
// - The move is chosen by the side (under 1024 of the opponent's facing), pose_flags 0x01 and action_flags 0x10 through
//   0x80145D74.
// - Returns 1 when the moveset marks that slot 0x200 or its animation is move 2843; such a move starts from a
//   pick-up instead.
s32 ai_ground_move_needs_pickup() {
    const Wrestler *o = g_ai_opp;
    if (!(o->action_flags & action_flags::Down))
        return 0;
    bool near = abs_i(angle_diff(mem_s32(blk(AI_ANGLE)), o->facing)) < 1024;
    bool sitting = (o->action_flags & action_flags::Sitting) != 0;
    s32 ground_index;
    if (o->pose_flags & pose_flags::FaceDown)
        ground_index = near ? (sitting ? 7 : 3) : (sitting ? 5 : 1);
    else
        ground_index = near ? (sitting ? 4 : 0) : (sitting ? 6 : 2);
    s32 slot = mem_s16(A_AI_GROUND_MOVE_SLOTS + 2u * (u32)ground_index);
    if (mem_u32(mem_u32(blk(AI_MOVESET)) + 36u * (u32)slot + 0x20) & 0x200)
        return 1;
    s16 anim = mem_s16(A_MOVE_ANIMS + 1096u * (u32)g_ai_self->slot + 2u * (u32)slot);
    return mem_s16(A_MOVE_ANIM_BASES + 2u * (u32)(s32)anim) + 13090 == 15933;
}

// N64 0x801006E0: Modes 23 / 24, the grapple.
// - 23, when the ground move wants a pick-up, picks up (19).
// - A while standing (A + B in finisher mode at a tired opponent, mode 23).
// - In the grapple (situation 57): R on the floor with the count at under 3.
void ai_mode_23_grapple() {
    switch (ai_step()) {
    case 0:
        if (mem_s32(blk(AI_MODE)) == ai_mode::GrappleUnlessPickUpMove && ai_ground_move_needs_pickup()) {
            ai_set_mode(ai_mode::WalkToDownedOpponentAndPickUp);
            return;
        }
        ai_next_step();
        return;
    case 1: {
        s32 sit = ai_sit_self();
        if (sit != 1) {
            if (sit == 57)
                mem_w32(blk(AI_STEP), 2);
            else
                ai_set_mode(ai_mode::Think);
            return;
        }
        if (mem_s32(blk(AI_MODE)) == ai_mode::GrappleUnlessPickUpMove && mem_s16(blk(AI_OPP_SPIRIT)) < 10 && (g_ai_self->meter_flags & meter_flags::FinisherMode))
            ai_hold(btn::A | btn::B);
        else
            ai_hold(btn::A);
        return;
    }
    case 2:
        if (ai_sit_self() != 57) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if ((g_ai_self->location & location::OnFloor) && !(g_match_rules & match_rules::FallsCountAnywhere) && (mem_u8(A_COUNTOUT) & countout_flags::Enabled) && mem_s32(A_COUNTOUT_LEFT) < 3)
            ai_press(btn::R);
        return;
    default:
        return;
    }
}

// N64 0x801090D4: Mode 95: the reply to a running opponent.
// - Running within 250: strike (6) at 30%, a chance by trait and spirit to wait, else run away (44).
// - In a running weapon strike (state 8): a chance by trait to wait; R as its strike window opens.
// - Over when it does neither.
void ai_mode_95_vs_runner_reply() {
    if (ai_step() == 0) {
        s32 opp_state = g_ai_opp->state;
        s32 trait = mem_s8(A_AI_TRAIT_35);
        if (opp_state == state::Running) {
            if (!((f64)mem_f32(blk(AI_DIST_P)) < 250.0))
                return;
            if (chance_check(300)) {
                ai_set_mode(ai_mode::Strike);
                return;
            }
            f64 spirit = (f64)mem_s16(blk(AI_SPIRIT));
            if (!chance_check(mem_s16(0x80145F08 + 2u * (u32)trait) + (s32)(spirit + spirit))) {
                ai_set_mode(ai_mode::RunAwayFromOpponent);
                return;
            }
        } else {
            if (opp_state != state::RunningWeaponStrike) {
                ai_set_mode(ai_mode::Think);
                return;
            }
            if (!chance_check(mem_s16(0x80145F08 + 2u * (u32)trait)))
                return;
        }
        ai_next_step();  // step 1 starts next frame (the original switches on the step once)
        return;
    }
    if (ai_step() == 1) {
        s32 opp_state = g_ai_opp->state;
        if (opp_state != state::Running) {
            if (opp_state != state::RunningWeaponStrike) {
                ai_set_mode(ai_mode::Think);
                return;
            }
            if (g_ai_opp->anim_player.hit_start - g_ai_opp->anim_frame - 1 <= 0)
                ai_hold(btn::R);
        }
    }
}

// N64 0x8010D57C: Mode 136: holds d-pad up the ladder (rung under 5).
// - B at 50% with the opponent or its partner within 80 and behind it (over 90 degrees off its facing), in the ring.
void ai_mode_136_strike_from_behind() {
    const Wrestler *self = g_ai_self;
    if (self->ladder_rung >= 5) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    ai_hold(btn::DUp);
    auto behind_in_reach = [&](const Wrestler *other) {
        if (!(vec2_len(other->point_120.x - self->point_120.x, other->point_120.z - self->point_120.z) < 80.0f))
            return false;
        return (relative_position(self, other) & 2) && (other->location & location::InRing) && chance_check(500);
    };
    if (behind_in_reach(g_ai_opp))
        ai_hold(btn::B);
    if (behind_in_reach(&g_wrestlers[(mem_u32(A_AI_OPP_PARTNER) - A_WRESTLERS) / 856u]))
        ai_hold(btn::B);
}

// N64 0x800FEB14: Mode 8: walks to a downed opponent (situation 15), then the cover: in the ring (or falls
// anywhere) step 4, L.
void ai_mode_8_go_pin() {
    if (ai_sit_opp() != 15) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    switch (ai_step()) {
    case 0:
        mem_w16(blk(AI_RETURN_MODE), 0);
        if (mem_f32(blk(AI_BODY_DIST)) >= mem_f32(blk(AI_DIST)))
            ai_next_step();
        else
            ai_hold(ai_dir8_to_target());
        return;
    case 1:
        if (mem_s32(blk(AI_MODE)) == ai_mode::GoPinDownedOpponent && !(mem_u16(blk(AI_WHERE)) & 1) && !(g_match_rules & match_rules::FallsCountAnywhere)) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        mem_w32(blk(AI_STEP), 4);
        return;
    case 2:
        if (ai_sit_self() == 53)
            ai_next_step();
        else
            ai_set_mode(ai_mode::Think);
        return;
    case 3: {
        s32 sit = ai_sit_self();
        if (sit == 47 || sit == 53)
            return;
        if (sit == 1)
            ai_next_step();
        else
            ai_set_mode(ai_mode::Think);
        return;
    }
    case 4:
        ai_hold(btn::L);
        ai_set_mode(ai_mode::Think);
        return;
    default:
        return;
    }
}

// N64 0x8010735C: Mode 69: holding a caught kick: after a time from the style tables, A or B at even odds.
void ai_mode_69_kick_catch() {
    switch (ai_step()) {
    case 0: {
        s32 base = 15, spread = 7;
        if (!(g_ai_opp->meter_flags & meter_flags::FinisherMode)) {
            s32 trait = mem_s8(A_AI_TRAIT_35);
            base = mem_s16(0x80145EF8 + 2u * (u32)trait);
            spread = mem_s16(0x80145F00 + 2u * (u32)trait);
            if (chance_check(100)) {
                base = 15;
                spread = 5;
            }
        }
        s32 roll = rand_pool_next();
        ai_next_step();
        mem_w32(blk(AI_MODE_TIMER), (u32)(base + NM_REM(roll, 2 * spread) - spread));
        return;
    }
    case 1: {
        s32 timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
        mem_w32(blk(AI_MODE_TIMER), (u32)timer);
        if (timer < 0) {
            ai_press(chance_check(500) ? btn::A : btn::B);
            ai_next_step();
        }
        return;
    }
    case 2:
        if (ai_sit_self() != 34)
            ai_set_mode(ai_mode::Think);
        return;
    default:
        return;
    }
}

// N64 0x8010E26C: Mode 143: the opponent running.
// - Engaging when within 160 of the opponent with the teammate in 0x50.
// - Else toward the teammate if near (under 180).
void ai_mode_143_tag_assist() {
    s32 opp_state = g_ai_opp->state;
    if (opp_state < 3 || (opp_state >= 5 && opp_state != state::IrishWhipRunner)) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    const Wrestler *mate = &g_wrestlers[ai_teammate_slot()];
    if (mate->roster_id == -1 || !(mate->location & location::InRing))
        return;
    Vec3 self_point = ai_self_point();
    if (mate->state == state::GrappleAttempt) {
        Vec3 opp_point = ai_opp_point();
        if ((f64)dist_to(&self_point, &opp_point) < 160.0)
            ai_set_mode(ai_mode::EngageNearbyOpponent);
    } else if ((f64)dist_to(&self_point, &mate->point_120) < 180.0) {
        ai_hold(dir8_buttons(dir8_to(&self_point, &mate->point_120)));
    }
}

// N64 0x801044B8: Mode 44: runs (C-down) away from the opponent.
// - Turned a quarter away if that points out toward the ropes (within one direction of outward) from 100 out.
// - After 8-15 frames presses the d-pad (0xF00) and stops the run (mode 119).
void ai_mode_44_run_away() {
    if (ai_step() == 0) {
        Vec3 self_point = ai_self_point(), opp_point = ai_opp_point();
        s32 from_opp = dir8_to(&opp_point, &self_point), run_dir = from_opp;
        if (100.0 < (f64)vec2_len(self_point.x, self_point.z)) {
            s32 outward = angle_dir8(vec_xz_angle(self_point.x, self_point.z));
            if (abs_i(angle_diff(mem_s32(A_DIR8_ANGLES + 4u * (u32)outward),
                                 mem_s32(A_DIR8_ANGLES + 4u * (u32)from_opp))) < 768)
                run_dir = (from_opp + (chance_check(500) ? 2 : -2)) & 7;
        }
        ai_hold(dir8_buttons(run_dir) | btn::CDown);
        s32 roll = rand_pool_next();
        mem_w32(blk(AI_MODE_TIMER), (u32)((roll & 7) + 8));
        ai_next_step();
    } else if (ai_step() == 1) {
        s32 sit = ai_sit_self();
        if (sit != 2) {
            ai_set_mode(sit == 4 ? ai_mode::StopRun : ai_mode::Think);
            return;
        }
        s32 timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
        mem_w32(blk(AI_MODE_TIMER), (u32)timer);
        if (timer < 0) {
            ai_press(btn::DPad);
            ai_set_mode(ai_mode::StopRun);
        }
    }
}

// N64 0x80103120: mode 35, gets down off the apron to the floor.
// - Gives up under the over-the-top rule, with the count nearly out, or the opponent in the ring.
// - C-up toward the ropes' side.
// - Then at an opponent grappling or striking within 160, a skill roll: L at a grapple attempt (11), R at a
//   strike (8) (always R while still on the apron, location 0x02); else waits while in situation 49.
void ai_mode_35_drop_off_apron() {
    switch (ai_step()) {
    case 0: {
        if ((g_match_rules & match_rules::OverTheTop) || ((mem_u8(A_COUNTOUT) & countout_flags::Enabled) && mem_s32(A_COUNTOUT_LEFT) < 4) || (g_ai_opp->location & location::InRing)) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        ai_press(btn::CUp);
        ai_hold(mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(blk(AI_ZONE_SELF))));
        s32 sit = ai_sit_self();
        if (sit == 49)
            ai_next_step();
        else if (sit != 1)
            ai_set_mode(ai_mode::Think);
        return;
    }
    case 1: {
        if (ai_sit_self() != 49) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        s32 opp_sit = ai_sit_opp();
        if ((f64)mem_f32(blk(AI_DIST_P)) < 160.0 && (opp_sit == 11 || opp_sit == 8))
            mem_w32(blk(AI_STEP), chance_check(mem_s32(blk(AI_SKILL))) ? 2 : 3);
        return;
    }
    case 2:
        if (ai_sit_self() != 49) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (g_ai_self->location & location::OnApron) {
            ai_hold(btn::R);
            return;
        }
        if (ai_sit_opp() == 11)
            ai_hold(btn::L);
        if (ai_sit_opp() == 8)
            ai_hold(btn::R);
        return;
    case 3:
        if (ai_sit_self() != 49)
            ai_set_mode(ai_mode::Think);
        return;
    default:
        return;
    }
}

// N64 0x80104E18: mode 51, a running strike, as at an opponent in the corner (20) or whipped to it (30).
// - Step 0: nearer than 220 makes room: the d-pad away from the opponent's zone (0x8014D230), until 220 off.
// - Step 1: C-down with a move from ai_pick_strike_move (or, armed, B / R by rules 0x2000) and its reach.
// - Running (step 2): within reach + 20 the move's button; beyond it, past 160 and a skill roll against an opponent
//   not in 20 or 30, the d-pad (0xF00 pressed) or R (weapon style 3 always the d-pad). A rebound runs on (119).
void ai_mode_51_running_strike() {
    const Wrestler *self = g_ai_self;
    switch (ai_step()) {
    case 0:
        if ((f64)mem_f32(blk(AI_DIST_P)) < 220.0)
            ai_hold(mem_u16(A_CORNER_DPAD + 2u * (u32)((s32)mem_s16(blk(AI_ZONE_OPP)) + 4)));
        else
            mem_w32(blk(AI_STEP), 1);
        return;
    case 1:
        ai_hold(btn::CDown);
        if (mem_u8(A_AI_FINISH_PLAN + (u32)self->slot) || !(self->weapon_flags & weapon_flags::HoldingWeapon)) {
            s32 move_index;
            u16 move_buttons =
                ai_pick_strike_move(1, (g_ai_opp->frame_flags & frame_flags::HeldUpsideDown) ? 7 : 6, &move_index);
            mem_w16(blk(AI_PENDING), move_buttons);
            mem_w32(blk(AI_MODE_DIST), mem_u32(mem_u32(blk(AI_REACHES)) + 8u * (u32)move_index));
        } else {
            mem_w16(blk(AI_PENDING), (g_match_rules & match_rules::Dq) ? btn::R : btn::B);
            mem_w32(blk(AI_MODE_DIST), mem_u32(mem_u32(blk(AI_REACHES)) + 0x70));
        }
        ai_next_step();
        return;
    case 2: {
        s32 sit = ai_sit_self();
        if (sit == 4) {
            ai_set_mode(ai_mode::StopRun);
            return;
        }
        if (sit == 5 || sit == 8)
            return;
        if (sit != 2) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (self->state_step != 2)
            return;
        if (!((f64)mem_f32(blk(AI_DIST)) < (f64)mem_f32(blk(AI_MODE_DIST)) + 20.0)) {
            s32 opp_sit = ai_sit_opp();
            if (opp_sit != 20 && opp_sit != 30 && chance_check(mem_s32(blk(AI_SKILL))) &&
                160.0 < (f64)mem_f32(blk(AI_DIST_P))) {
                if ((self->weapon_flags & weapon_flags::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) == 3)
                    ai_press(btn::DPad);
                else if (chance_check(500))
                    ai_press(btn::DPad);
                else
                    ai_hold(btn::R);
            }
        } else {
            ai_hold(mem_u16(blk(AI_PENDING)));
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x80105F14: on the apron, a roll of skill + spirit:
// - At a striking opponent (8): mode 46 or 47 by trait 35.
// - At a grappling one (11): mode 21 or 42 by trait 36.
// - Returns 1 when a mode was set.
s32 ai_apron_react() {
    if (!chance_check(mem_s32(blk(AI_SKILL)) + mem_s16(blk(AI_SPIRIT))))
        return 0;
    s32 opp_sit = ai_sit_opp();
    if (opp_sit == 8)
        ai_set_mode(chance_check(mem_s16(0x80145EF0 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35))) ? 47 : 46);
    else if (opp_sit == 11)
        ai_set_mode(chance_check(mem_s16(0x80145EF0 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_36))) ? 42 : 21);
    else
        return 0;
    return 1;
}

// N64 0x80105D14: mode 61, the legal man walks to its partner on the apron to tag.
// - 32 frames on one heading, then fresh.
// - A skill roll at an opponent striking (8) or grappling (11) within 160 hands to ai_apron_react.
// - C-up (the tag) within 80 of a partner standing or in 0x95.
// - Over when the partner is legal, allowed into the ring (illegal_man_may_be_in_ring) or off the apron, when it is within 80 but
//   not standing or waiting, or when the CPU is not standing.
void ai_mode_61_walk_to_partner() {
    const Wrestler *partner = &g_wrestlers[(mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 856u];
    if ((partner->role_flags & role_flags::Legal) || illegal_man_may_be_in_ring(partner->slot) ||
        !(partner->location & location::OnApron)) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    Vec3 self_point = ai_self_point();
    if (ai_step() == 0) {
        mem_w32(blk(AI_MODE_TIMER), 32);
        mem_w16(blk(AI_PENDING), dir8_buttons(dir8_to(&self_point, &partner->point_120)));
        ai_next_step();
        return;
    }
    if (ai_step() != 1)
        return;
    bool opp_near = (f64)mem_f32(blk(AI_DIST_P)) < 160.0;
    ai_hold(mem_u16(blk(AI_PENDING)));
    if (opp_near && chance_check(mem_s32(blk(AI_SKILL)))) {
        s32 opp_sit = ai_sit_opp();
        if ((opp_sit == 8 || opp_sit == 11) && ai_apron_react())
            return;
    }
    s32 timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
    mem_w32(blk(AI_MODE_TIMER), (u32)timer);
    if (timer <= 0) {
        mem_w32(blk(AI_STEP), 0);
    } else if ((f64)dist_to(&self_point, &partner->point_120) < 80.0) {
        if (partner->state != state::Standing && partner->state != state::ApronPartnerWaiting) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        ai_press(btn::CUp);
    }
    if (g_ai_self->state != state::Standing)
        ai_set_mode(ai_mode::Think);
}

// N64 0x80109980: mode 102, the lock-up (situation 13).
// - Pushes toward its zone until it is against that side's ropes. While the opponent is against them it
//   sidesteps, by which side of it the CPU is on.
// - Then the zone's direction and C-up (or C-right under g_match_type 0x10000).
// - Over when the whip (28) ends.
void ai_mode_102_lockup_direction() {
    const Wrestler *self = g_ai_self;
    u16 toward = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(blk(AI_ZONE_SELF)));
    switch (ai_step()) {
    case 0:
        mem_w16(blk(AI_PENDING), toward);
        ai_next_step();
        return;
    case 1: {
        if (ai_sit_self() != 13) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        u16 pending = mem_u16(blk(AI_PENDING));
        if (pending & self->wall_dirs) {
            mem_w32(blk(AI_STEP), 2);
            return;
        }
        if (!(pending & g_ai_opp->wall_dirs)) {
            ai_hold(pending);
            return;
        }
        Vec3 self_point = ai_self_point(), opp_point = ai_opp_point();
        s32 zone = mem_s16(blk(AI_ZONE_SELF));
        if (zone == ring_side::Far || zone == ring_side::Near)
            mem_w16(blk(AI_PENDING), toward | (opp_point.x < self_point.x ? btn::DRight : btn::DLeft));
        else if (zone == ring_side::Right || zone == ring_side::Left)
            mem_w16(blk(AI_PENDING), toward | (opp_point.z < self_point.z ? btn::DUp : btn::DDown));
        return;
    }
    case 2: {
        s32 sit = ai_sit_self();
        if (sit == 13) {
            ai_hold(toward);
            ai_press((g_match_type & match_type::Cage) ? btn::CRight : btn::CUp);
        } else if (sit != 28) {
            ai_set_mode(ai_mode::Think);
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x80105934: modes 57 / 58, to the corner the opponent is perched on (situation 25).
// - The d-pad toward its corner (58 also C-down, then only that), until within 160 of it: standing to mode 1,
//   running presses the whole d-pad (0x0F00) and goes to 119.
// - The opponent leaving the corner ends it the same way, standing to Think.
void ai_mode_57_move_to_corner() {
    if (ai_step() == 0) {
        u16 corner_dpad = mem_u16(A_CORNER_DPAD + 2u * (u32)(s32)g_ai_opp->dir);
        if (mem_s32(blk(AI_MODE)) == ai_mode::WalkToPerchedOpponent) {
            mem_w16(blk(AI_PENDING), corner_dpad);
        } else {
            mem_w16(blk(AI_PENDING), 0);
            corner_dpad |= 4;
        }
        ai_hold(corner_dpad);
        ai_next_step();
        return;
    }
    if (ai_step() != 1)
        return;
    s32 sit = ai_sit_self();
    if (sit != 2) {
        if (sit >= 3) {
            ai_set_mode(sit == 4 ? ai_mode::StopRun : ai_mode::Think);
            return;
        }
        if (sit != 1 || mem_s32(blk(AI_MODE)) == ai_mode::RunToPerchedOpponent) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        ai_hold(mem_u16(blk(AI_PENDING)));
    }
    bool standing = g_ai_self->state == state::Standing;
    if (ai_sit_opp() != 25) {
        if (!standing)
            ai_press(btn::DPad);
        ai_set_mode(standing ? ai_mode::Think : ai_mode::StopRun);
        return;
    }
    if ((f64)mem_f32(blk(AI_CORNERS) + 4u * (u32)(s32)g_ai_opp->dir) < 160.0) {
        if (!standing)
            ai_press(btn::DPad);
        ai_set_mode(standing ? ai_mode::EngageNearbyOpponent : ai_mode::StopRun);
    }
}

// N64 0x8010B004: mode 116, C-down off two ropes (steps alternate running and rebounding), B within reach on the third
// run, then a finisher check after the strike (situation 10).
void ai_mode_116_run_ropes() {
    s32 sit = ai_sit_self();
    switch (ai_step()) {
    case 0:
    case 2:
        if (sit == 4)
            ai_next_step();
        else if (sit == 42 || sit == 55 || sit == 2)
            ai_hold(btn::CDown);
        else
            ai_set_mode(ai_mode::Think);
        return;
    case 1:
    case 3:
        if (sit == 2) {
            ai_hold(btn::CDown);
            ai_next_step();
        } else if (sit != 4) {
            ai_set_mode(ai_mode::Think);
        }
        return;
    case 4:
        if (sit == 4) {
            ai_set_mode(ai_mode::StopRun);
        } else if (sit == 10) {
            mem_w32(blk(AI_STEP), 5);
        } else if (sit != 2) {
            ai_set_mode(ai_mode::Think);
        } else if (mem_f32(blk(AI_DIST)) < mem_f32(blk(AI_BODY_DIST))) {
            ai_press(btn::B);
            ai_hold(btn::B);
        }
        return;
    case 5:
        if (sit == 10 || sit == 47)
            return;
        if (sit != 1 || !ai_finisher_check())
            ai_set_mode(ai_mode::Think);
        return;
    default:
        return;
    }
}

// N64 0x8010BFC8: modes 124-126, walks along the wall with the ropes on one side.
// - Which way by the zone and the angle to the opponent.
// - 124 d-pad up, 125 down; over at the timer's end (up to 12), at a zone's end (zone +0x26 / +0x28), or not
//   standing.
// - 126 ends at once.
void ai_mode_124_walk_dir() {
    if (ai_step() == 0) {
        bool ahead = mem_s32(blk(AI_ANGLE)) > 0;
        bool high = g_ai_self->joint_zone == ring_side::Near;
        mem_w16(blk(AI_PENDING), ahead == high ? btn::DLeft : btn::DRight);
        s32 roll = rand_pool_next();
        mem_w32(blk(AI_MODE_TIMER), (u32)(roll & 0xC));
        ai_next_step();
        return;
    }
    if (ai_step() == 1) {
        s32 timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
        mem_w32(blk(AI_MODE_TIMER), (u32)timer);
        const Wrestler *self = g_ai_self;
        if (timer > 0 && self->state == state::Standing) {
            s32 mode = mem_s32(blk(AI_MODE));
            u32 zone_info = self->zone_info;
            if (mode == ai_mode::WalkInDirectionVariant1) {
                if (!(zone_info && (mem_u16(zone_info + 0x26) & 0x800) && (mem_u16(zone_info + 0x28) & 8))) {
                    ai_hold(btn::DUp);
                    return;
                }
            } else if (mode == ai_mode::WalkInDirectionVariant2) {
                if (!(zone_info && (mem_u16(zone_info + 0x26) & 0x400) && (mem_u16(zone_info + 0x28) & 4))) {
                    ai_hold(btn::DDown);
                    return;
                }
            } else if (mode != ai_mode::WalkInDirectionVariant3) {
                return;
            }
        }
        ai_set_mode(ai_mode::Think);
        return;
    }
    if (ai_step() == 2) {
        ai_set_mode(ai_mode::Think);
    } else if (ai_step() == 3) {
        s32 self_state = g_ai_self->state;
        if (self_state != 2 && self_state != 48)
            ai_set_mode(ai_mode::Think);
    }
}

// N64 0x80108E28: mode 92, a downed opponent (situation 15): runs (C-down) to the corner of its quarter; within 60 of
// it standing, then A once it is against the ropes there: the aerial (27, move 270).
void ai_mode_92_go_to_corner() {
    s32 quarter = mem_s16(blk(AI_QUAD_OPP));
    u16 toward = mem_u16(A_CORNER_DPAD + 2u * (u32)quarter);
    switch (ai_step()) {
    case 0:
        mem_w16(blk(AI_PENDING), toward | btn::CDown);
        ai_hold(toward | btn::CDown);
        ai_next_step();
        return;
    case 1: {
        s32 sit = ai_sit_self();
        if (ai_sit_opp() != 15) {
            ai_set_mode(ai_mode::Think);
        } else if (sit == 4) {
            ai_set_mode(ai_mode::StopRun);
        } else if (sit == 42) {
            ai_hold(mem_u16(blk(AI_PENDING)));
        } else if (sit == 1) {
            u32 corner_addr = A_RING_CORNERS + 12u * (u32)quarter;
            Vec3 corner = {mem_f32(corner_addr), mem_f32(corner_addr + 4), mem_f32(corner_addr + 8)};
            Vec3 self_point = ai_self_point();
            if ((f64)dist_to(&corner, &self_point) < 60.0)
                ai_next_step();
            else
                ai_hold(mem_u16(blk(AI_PENDING)));
        } else if (sit != 2) {
            ai_set_mode(ai_mode::Think);
        }
        return;
    }
    case 2: {
        s32 sit = ai_sit_self();
        if (sit == 27) {
            mem_w32(blk(AI_STEP), 3);
            return;
        }
        if (sit != 1 || ai_sit_opp() != 15) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        ai_hold(toward);
        if (toward & g_ai_self->wall_dirs)
            ai_press(btn::A);
        return;
    }
    default:
        return;
    }
}

// N64 0x8010BE00: mode 123, standing: walks to within 180 of the middle of the ring along the opponent's side, then
// C-right holding the way to that side. Over when not standing (or in 0xC8 at step 1).
void ai_mode_123_walk_to_edge_then_c_right() {
    const Wrestler *self = g_ai_self;
    if (ai_step() == 0) {
        if (self->state != state::Standing) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        Vec3 self_point = ai_self_point();
        s32 zone = g_ai_opp->joint_zone;
        if (zone == ring_side::Far || zone == ring_side::Near) {
            if (180.0 < (f64)self_point.x)
                ai_hold(btn::DLeft);
            else if ((f64)self_point.x < -180.0)
                ai_hold(btn::DRight);
            else
                ai_next_step();
        } else if (zone == ring_side::Right || zone == ring_side::Left) {
            if (180.0 < (f64)self_point.z)
                ai_hold(btn::DDown);
            else if ((f64)self_point.z < -180.0)
                ai_hold(btn::DUp);
            else
                ai_next_step();
        }
    } else if (ai_step() == 1) {
        if (self->state == state::Standing) {
            ai_press(btn::CRight);
            ai_hold(mem_u16(A_SIDE_DPAD + 2u * (u32)g_ai_opp->joint_zone) | btn::CRight);
        } else if (self->state != state::CageShake) {
            ai_set_mode(ai_mode::Think);
        }
    }
}

// N64 0x801097A8: mode 101, goes to the barrier on its side for a crowd weapon, C-left (never under rules 0x2000).
// - Gives up at an opponent on the turnbuckle or diving (25, 26), or on the floor within 200.
// - Beyond z 560 turns along the barrier.
// - After the grab (situation 50), with no weapon in hand, a chance by the attrs' +6 to try again.
void ai_mode_101_fetch_crowd_weapon() {
    if (g_match_rules & match_rules::Dq) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    const Wrestler *self = g_ai_self;
    switch (ai_step()) {
    case 0:
        mem_w16(blk(AI_PENDING), mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(blk(AI_ZONE_SELF))));
        ai_next_step();
        return;
    case 1: {
        s32 sit = ai_sit_self();
        if (sit != 1) {
            if (sit == 50)
                mem_w32(blk(AI_STEP), 2);
            else
                ai_set_mode(ai_mode::Think);
            return;
        }
        s32 opp_sit = ai_sit_opp();
        if (opp_sit == 25 || opp_sit == 26 ||
            ((g_ai_opp->location & location::OnFloor) && (f64)mem_f32(blk(AI_DIST_P)) < 200.0)) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        Vec3 self_point = ai_self_point();
        if (560.0 < (f64)self_point.z) {
            s32 quarter = mem_s16(blk(AI_QUAD_SELF));
            if (quarter >= 0 && quarter < 2)
                mem_w16(blk(AI_PENDING), btn::DRight);
            else if (quarter >= 2 && quarter < 4)
                mem_w16(blk(AI_PENDING), btn::DLeft);
        }
        ai_press(btn::CLeft);
        ai_hold(mem_u16(blk(AI_PENDING)));
        return;
    }
    case 2: {
        s32 sit = ai_sit_self();
        if (sit == 50)
            return;
        if (sit == 1 && !(self->weapon_flags & weapon_flags::HoldingWeapon) &&
            chance_check(mem_s16(0x80145F10 + 2u * (u32)(s32)mem_s8(self->attrs + offsetof(WrestlerAttrs, weapon_luck))))) {
            mem_w32(blk(AI_STEP), 1);
            return;
        }
        ai_set_mode(ai_mode::Think);
        return;
    }
    default:
        return;
    }
}

// N64 0x8010AA5C: mode 113, the running special.
// - Only when slot 232 of the move anims is one of a few moves; never in special mode or with trait 39 at 2.
// - Step 0: C-down toward the far corner when it is over 100 away.
// - Step 1: stick up at situation 2; situation 43 waits, 4 keeps running, any other ends it.
void ai_mode_113_special_move() {
    if (ai_step() == 0) {
        const Wrestler *w = g_ai_self;
        s16 anim = mem_s16(A_MOVE_ANIMS + 1096u * (u32)w->slot + 2u * 232u);
        s32 anim_id = mem_s16(A_MOVE_ANIM_BASES + 2u * (u32)(s32)anim) + 13090;
        bool allowed = anim_id == 17142 || anim_id == 17282 || anim_id == 17139 || anim_id == 17140 || (anim_id >= 17285 && anim_id < 17287) || (anim_id >= 17288 && anim_id < 17290) || (anim_id >= 17502 && anim_id < 17505);
        if ((w->meter_flags & meter_flags::Special) || mem_s8(A_AI_TRAIT_39) == 2 || !allowed) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        ai_press(btn::CDown);
        u32 opp_quad = mem_u16(blk(AI_QUAD_OPP));
        u32 corner = 100.0 < (f64)mem_f32(blk(AI_CORNERS) + 4u * (opp_quad ^ 2)) ? opp_quad : opp_quad ^ 1;
        ai_hold(mem_u16(0x8014D230 + 2u * corner) | btn::CDown);
        ai_next_step();
    } else if (ai_step() == 1) {
        s32 sit = ai_sit_self();
        if (sit == 4)
            ai_set_mode(ai_mode::StopRun);
        else if (sit == 2)
            mem_w8(blk(AI_STICK_Y), 80);
        else if (sit != 43)  // 43 waits: no stick, no mode change
            ai_set_mode(ai_mode::Think);
    }
}

// N64 0x80107668: mode 72, along its side toward the corner of its team (slot 2's other way): the side's d-pad, past
// 330 the other; over at the team's own quarter.
void ai_mode_72_walk_to_team_corner() {
    Vec3 sp = ai_self_point();
    s32 zone = mem_s16(blk(AI_ZONE_SELF));
    s32 quad = mem_s16(blk(AI_QUAD_SELF));
    u16 dpad;
    if (g_ai_self->slot != 2) {
        if (zone == ring_side::Far || zone == ring_side::Right) {
            dpad = zone == ring_side::Far ? btn::DRight : btn::DUp;
            if (quad == 0)
                ai_set_mode(ai_mode::Think);
        } else if (zone == ring_side::Near) {
            dpad = 330.0 < (f64)sp.x ? btn::DUp : btn::DRight;
        } else if (zone == ring_side::Left) {
            dpad = 330.0 < (f64)sp.z ? btn::DRight : btn::DUp;
        } else {
            ai_set_mode(ai_mode::Think);
            return;
        }
    } else {
        if (zone == ring_side::Far) {
            dpad = (f64)sp.x < -330.0 ? btn::DDown : btn::DLeft;
        } else if (zone == ring_side::Right) {
            dpad = (f64)sp.z < -330.0 ? btn::DLeft : btn::DDown;
        } else if (zone == ring_side::Near || zone == ring_side::Left) {
            dpad = zone == ring_side::Near ? btn::DLeft : btn::DDown;
            if (quad == 2)
                ai_set_mode(ai_mode::Think);
        } else {
            ai_set_mode(ai_mode::Think);
            return;
        }
    }
    ai_hold(dpad);
}

// N64 0x80107854: modes 73-76, at a downed opponent.
// - 73 and 75 when face down, 74 and 76 when face up C-left, turning it over, then wait for it to resolve (53, 47,
//   then standing).
// - Otherwise, the opponent still on the mat (action_flags 0x08): 75 and 76 first get it sitting, action_flags 0x10
//   (mode 20, coming back), then B.
void ai_mode_73_c_left_at_downed_opponent() {
    const Wrestler *o = g_ai_opp;
    s32 mode = mem_s32(blk(AI_MODE));
    switch (ai_step()) {
    case 0: {
        mem_w16(blk(AI_RETURN_MODE), 0);
        bool grapple = o->pose_flags & pose_flags::FaceDown;
        if (mode == ai_mode::CLeftAtDownedOpponentVariant2 || mode == ai_mode::CLeftAtDownedOpponentVariant4)
            grapple = !grapple;
        else if (mode != ai_mode::CLeftAtDownedOpponentVariant1 && mode != ai_mode::CLeftAtDownedOpponentVariant3)
            return;
        if (grapple) {
            ai_hold(btn::CLeft);
            ai_next_step();
        } else {
            mem_w32(blk(AI_STEP), 3);
        }
        return;
    }
    case 1:
        if (ai_sit_self() == 53)
            ai_next_step();
        else
            ai_set_mode(ai_mode::Think);
        return;
    case 2: {
        s32 sit = ai_sit_self();
        if (sit == 1)
            ai_next_step();
        else if (sit != 47 && sit != 53)
            ai_set_mode(ai_mode::Think);
        return;
    }
    case 3:
        if (!(o->action_flags & action_flags::Down)) {
            ai_set_mode(ai_mode::Think);
        } else if (mode == ai_mode::CLeftAtDownedOpponentVariant1 || mode == ai_mode::CLeftAtDownedOpponentVariant2) {
            ai_next_step();
        } else if (mode == ai_mode::CLeftAtDownedOpponentVariant3 || mode == ai_mode::CLeftAtDownedOpponentVariant4) {
            if (o->action_flags & action_flags::Sitting) {
                ai_next_step();
            } else {
                mem_w16(blk(AI_RETURN_MODE), (u16)mode);
                ai_set_mode(ai_mode::PickUpDownedOpponent);
            }
        }
        return;
    case 4:
        if (!(o->action_flags & action_flags::Down)) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        ai_hold(btn::B);
        ai_next_step();
        return;
    case 5:
        if (ai_sit_self() != 9)
            ai_set_mode(ai_mode::Think);
        return;
    default:
        return;
    }
}

// N64 0x80100174: modes 16-18, a runner (situation 3) meeting the CPU face to face: within 150 (17: within 200) A for
// 3 (15) frames, 18 up-stick in finisher mode; then held through the catch (11).
void ai_mode_16_meet_runner() {
    switch (ai_step()) {
    case 0:
        if (ai_sit_opp() != 3)
            ai_set_mode(ai_mode::Think);
        if (abs_i(angle_diff(g_ai_self->facing, g_ai_opp->facing)) >= 1793)
            ai_next_step();
        return;
    case 1: {
        s32 mode = mem_s32(blk(AI_MODE));
        f64 dist = (f64)mem_f32(blk(AI_DIST_P));
        if (mode == ai_mode::CatchRunnerVariant2) {
            if (dist < 200.0) {
                mem_w32(blk(AI_MODE_TIMER), 15);
                ai_next_step();
            }
        } else if ((mode == ai_mode::CatchRunnerVariant1 || mode == ai_mode::CatchRunnerVariant3) && dist < 150.0) {
            mem_w32(blk(AI_MODE_TIMER), 3);
            ai_next_step();
        }
        if (ai_sit_opp() != 3)
            ai_set_mode(ai_mode::Think);
        return;
    }
    case 2: {
        s32 timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
        mem_w32(blk(AI_MODE_TIMER), (u32)timer);
        if (timer > 0) {
            if (mem_s32(blk(AI_MODE)) == ai_mode::CatchRunnerVariant3 && (g_ai_self->meter_flags & meter_flags::FinisherMode))
                mem_w8(blk(AI_STICK_Y), 80);
            else
                ai_hold(btn::A);
        }
        s32 sit = ai_sit_self();
        if (sit == 11)
            ai_next_step();
        else if (sit != 1)
            ai_set_mode(ai_mode::Think);
        return;
    }
    case 3:
        if (ai_sit_self() == 11) {
            s32 timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
            mem_w32(blk(AI_MODE_TIMER), (u32)timer);
            if (timer > 0)
                ai_hold(btn::A);
        } else {
            ai_set_mode(ai_mode::Think);
        }
        return;
    default:
        return;
    }
}

// Shorthand for ai_struggle_rate(g_ai_blk) (the decomp of 0x80107584 is above); every asm caller passes 0x8015A6F0.
f32 ai_struggle_rate() { return ai_struggle_rate(g_ai_blk); }

// N64 0x8010D70C: mode 138, climbing a ladder with the opponent also on one.
// - Blocks a strike: a skill roll, ai_block_timer frames, then R.
// - B on a low roll.
// - Else d-pad up and the struggle's mash (always when far behind at levels 5 and 6).
// - A at the top (0xBD) comes back in 0xB1.
void ai_mode_138_ladder_top() {
    s32 step = ai_step();
    if (step == 2) {
        s32 timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
        mem_w32(blk(AI_MODE_TIMER), (u32)timer);
        if (timer <= 0) {
            ai_hold(btn::R);
            mem_w32(blk(AI_STEP), 0);
        }
        return;
    }
    if (step != 0 && step != 1) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    if (step == 0) {
        mem_w16(blk(AI_PENDING), 0);
        ai_next_step();
    }
    const Wrestler *w = g_ai_self;
    if (g_ai_opp->location & location::LadderTop) {
        if (ai_sit_opp() == 8 && chance_check(mem_s32(blk(AI_SKILL)))) {
            s32 block_frames = ai_block_timer();
            mem_w32(blk(AI_MODE_TIMER), (u32)block_frames);
            if (block_frames) {
                ai_next_step();
                return;
            }
        }
        if (chance_check(mem_s32(blk(AI_SKILL)) / 15)) {
            ai_hold(btn::B);
            return;
        }
    }
    ai_hold(btn::DUp);
    s32 rate = (s32)((f32)mem_s32(blk(AI_SKILL)) * ai_struggle_rate());
    s32 level = mem_s32(blk(AI_LEVEL));
    if (level <= cpu_level::Level6 && level >= cpu_level::Level5 && (g_ai_opp->role_flags & role_flags::CpuControlled) && mem_s16(blk(AI_OPP_HEALTH)) - mem_s16(blk(AI_HEALTH)) >= 41)
        rate = 1000;
    if (chance_check(rate))
        ai_press(btn::A | btn::B | btn::L | btn::R);
    if (w->state == 189 && w->state_step > 0)
        mem_w16(blk(AI_PENDING), btn::A);
    if (w->state == 177)
        ai_hold(mem_u16(blk(AI_HELD)) | mem_u16(blk(AI_PENDING)));
}

// N64 0x8010C9D8: mode 134, standing: walks until 80 ahead of it is about the centre of the ring (within a perceived
// 20), then C-left.
void ai_mode_134_drag_or_flip() {
    switch (ai_step()) {
    case 0:
        mem_wf32(blk(AI_MODE_DIST), ai_perceive(20.0f, mem_f32(0x80145F80 + 4u * (u32)mem_s32(blk(AI_LEVEL)))));
        ai_next_step();
        return;
    case 1: {
        if (ai_sit_self() != 1) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        const Wrestler *w = g_ai_self;
        f32 angle = angle_to_float(w->facing);
        f32 x = -(w->point_120.x + sinf_n64(angle) * 80.0f);
        f32 z = -(w->point_120.z + cosf_n64(angle) * 80.0f);
        if (vec2_len(x, z) < mem_f32(blk(AI_MODE_DIST))) {
            ai_next_step();
            return;
        }
        if (8.0f < absf(x))
            ai_hold(mem_u16(blk(AI_HELD)) | (x < 0.0f ? btn::DLeft : btn::DRight));
        if (8.0f < absf(z))
            ai_hold(mem_u16(blk(AI_HELD)) | (z < 0.0f ? btn::DDown : btn::DUp));
        return;
    }
    case 2:
        if (ai_sit_self() == 1) {
            ai_press(btn::CLeft);
            ai_hold(btn::CLeft);
        }
        ai_set_mode(ai_mode::Think);
        return;
    default:
        ai_set_mode(ai_mode::Think);
        return;
    }
}

// N64 0x8010711C: mode 68, the run.
// - C-down (with the pending direction too when the mode before this one in the slot's history, A_AI_MODE_HISTORY
//   entry 1, was 118 apron walk to tag).
// - Running: B within 150 at step 2; with run_flags 0x02, once between the opponent and the partner, 119.
// - Standing again: 20 frames a quarter round the opponent.
void ai_mode_68_run() {
    const Wrestler *w = g_ai_self;
    switch (ai_step()) {
    case 0:
        ai_hold(btn::CDown);
        if (mem_s16(A_AI_MODE_HISTORY + 2u + 20u * (u32)w->slot) == ai_mode::ApronWalkToTag)
            ai_hold(mem_u16(blk(AI_PENDING)) | btn::CDown);
        ai_next_step();
        return;
    case 1: {
        s32 sit = ai_sit_self();
        if (sit == 2) {
            if (w->state_step == 2 && (f64)mem_f32(blk(AI_DIST_P)) < 150.0) {
                ai_hold(btn::B);
                return;
            }
            if (w->run_flags & run_flags::Directed) {
                Vec3 sp = ai_self_point(), op = ai_opp_point();
                const Wrestler *partner = &g_wrestlers[(mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 856u];
                s32 gap = abs_i(angle_diff(angle_to(&sp, &op), angle_to(&sp, &partner->point_120)));
                if (2048 - gap < 227)
                    ai_set_mode(ai_mode::StopRun);
            }
        } else if (sit == 1) {
            Vec3 sp = ai_self_point(), op = ai_opp_point();
            mem_w16(blk(AI_PENDING), dir8_buttons((dir8_to(&sp, &op) + 2) & 7));
            mem_w32(blk(AI_MODE_TIMER), 20);
            ai_next_step();
        } else if (sit == 4) {
            ai_set_mode(ai_mode::StopRun);
        } else if (sit != 8) {
            ai_set_mode(ai_mode::Think);
        }
        return;
    }
    case 2: {
        if (w->state != state::Standing) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        s32 timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
        mem_w32(blk(AI_MODE_TIMER), (u32)timer);
        if (timer > 0)
            ai_hold(mem_u16(blk(AI_PENDING)));
        else
            ai_set_mode(ai_mode::Think);
        return;
    }
    default:
        return;
    }
}

// N64 0x801086AC: mode 89, at a lying (19) or dazed (16) opponent.
// - A side to line up on (ai_line_up).
// - Lying with time to spare it waits, within 50 on the axis, for that many frames left.
// - Then C-down and A.
void ai_mode_89_vs_lying() {
    const Wrestler *o = g_ai_opp;
    switch (ai_step()) {
    case 0: {
        s32 line_up[2];
        if (!(s8)ai_line_up(line_up)) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        mem_w16(blk(AI_PENDING), mem_u16(A_SIDE_DPAD + 2u * (u32)line_up[0]));
        mem_w32(blk(AI_MODE_VALUE), (u32)line_up[1]);
        s32 opp_sit = ai_sit_opp();
        if (opp_sit == 16) {
            if (line_up[1] >= mem_s16(blk(AI_OPP_DOWN))) {
                ai_set_mode(ai_mode::Think);
                return;
            }
        } else if (opp_sit != 19) {
            ai_set_mode(ai_mode::Think);
            return;
        } else if (line_up[1] < o->anim_frames_left) {
            mem_w32(blk(AI_STEP), 1);
            return;
        }
        mem_w32(blk(AI_STEP), 2);
        return;
    }
    case 1: {
        s32 opp_sit = ai_sit_opp();
        if (opp_sit == 16) {
            mem_w32(blk(AI_STEP), 2);
            return;
        }
        if (opp_sit != 19) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        u16 dpad = mem_u16(blk(AI_PENDING));
        Vec3 sp = ai_self_point(), op = ai_opp_point();
        f32 offset = (dpad == btn::DDown || dpad == btn::DUp) ? sp.x - op.x : sp.z - op.z;
        if (50.0 < (f64)absf(offset)) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (mem_s32(blk(AI_MODE_VALUE)) >= o->anim_frames_left)
            ai_next_step();
        return;
    }
    case 2: {
        s32 opp_sit = ai_sit_opp();
        if (opp_sit != 16 && opp_sit != 19) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        ai_hold(mem_u16(blk(AI_PENDING)) | btn::CDown);
        ai_next_step();
        return;
    }
    case 3: {
        s32 sit = ai_sit_self();
        if (sit == 4)
            ai_set_mode(ai_mode::StopRun);
        else if (sit == 2)
            ai_press(btn::A);
        else if (sit != 26)
            ai_set_mode(ai_mode::Think);
        return;
    }
    default:
        return;
    }
}

s32 side_point(const Vec3 *p, s32 angle, Vec3 *out);

// N64 0x80106210: mode 62's way through the ropes (AI_SUB_STEP the step; attrs +0x38 0x04).
// - C-down held with the d-pad (0x8014D228) toward one of the two corners across from the opponent's side: the one
//   whose line toward the opponent is longer up to the ropes.
// - Then in step 3 at situation 2 all four d-pad bits (0xF00) pressed.
// - Returns 0 when the CPU is doing something else.
s32 ai_go_outside_steps() {
    s32 sit = ai_sit_self();
    switch (mem_s32(blk(AI_SUB_STEP))) {
    case 0: {
        Vec3 op = ai_opp_point();
        Vec3 on_line;
        s32 first = (mem_s16(blk(AI_ZONE_OPP)) + 1) & 3;
        u32 corner_addr = A_RING_CORNERS + 12u * (u32)first;
        Vec3 corner = {mem_f32(corner_addr), mem_f32(corner_addr + 4), mem_f32(corner_addr + 8)};
        side_point(&corner, angle_to(&corner, &op), &on_line);
        f32 first_dist = dist_to(&corner, &on_line);
        s32 second = (s16)(mem_u16(blk(AI_ZONE_OPP)) ^ 2);
        corner_addr = A_RING_CORNERS + 12u * (u32)second;
        corner = {mem_f32(corner_addr), mem_f32(corner_addr + 4), mem_f32(corner_addr + 8)};
        side_point(&corner, angle_to(&corner, &op), &on_line);
        f32 second_dist = dist_to(&corner, &on_line);
        ai_hold(mem_u16(A_CORNER_DPAD + 2u * (u32)(second_dist < first_dist ? first : second)) | btn::CDown);
        mem_w32(blk(AI_SUB_STEP), 1);
        return 1;
    }
    case 1:
        if (sit == 2) {
            mem_w32(blk(AI_SUB_STEP), 2);
            return 1;
        }
        if (sit == 4) {
            mem_w32(blk(AI_SUB_STEP), 3);
            return 1;
        }
        return 0;
    case 2:
        if (sit == 2)
            return 1;
        if (sit == 1) {
            ai_next_step();
            return 1;
        }
        if (sit == 4) {
            mem_w32(blk(AI_SUB_STEP), 3);
            return 1;
        }
        return 0;
    case 3:
        if (sit == 2) {
            ai_press(btn::DPad);
            return 1;
        }
        return sit == 4;
    default:
        return 1;
    }
}

// N64 0x80105FC8: mode 62, at an opponent on the floor.
// - From its side, walks back from the ropes to 260, then C-down and A over.
// - Or (attrs +0x38 0x04) by ai_go_outside_steps.
// - A rebound off the far ropes goes on to the R dive, a taunt at its end.
void ai_mode_62_go_outside() {
    switch (ai_step()) {
    case 0: {
        if (!(g_ai_opp->location & location::OnFloor) || ai_sit_opp() == 48) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 4) {
            if (!ai_go_outside_steps())
                ai_set_mode(ai_mode::Think);
            return;
        }
        Vec3 sp = ai_self_point();
        s32 zone = mem_s16(blk(AI_ZONE_OPP));
        if ((f64)ai_side_distance(zone, &sp) > 260.0)
            ai_next_step();
        else
            ai_hold(mem_u16(A_SIDE_IN_DPAD + 2u * (u32)zone));
        return;
    }
    case 1:
        ai_hold(btn::CDown);
        ai_next_step();
        return;
    case 2: {
        s32 sit = ai_sit_self();
        if (sit == 4)
            mem_w32(blk(AI_STEP), 4);
        else if (sit == 26)
            ai_next_step();
        else if (sit == 2)
            ai_hold(btn::A);
        else
            ai_set_mode(ai_mode::Think);
        return;
    }
    case 3:
        if (ai_sit_self() != 26)
            ai_set_mode(ai_mode::Think);
        return;
    case 4: {
        s32 sit = ai_sit_self();
        if (sit == 2) {
            ai_hold(btn::R);
            ai_press(btn::R);
        } else if (sit == 5) {
            if (mem_s8(A_AI_TRAIT_39) != 2 && !(g_ai_self->meter_flags & meter_flags::Special))
                ai_stick_taunt();
        } else if (sit != 4 && sit != 43) {
            ai_set_mode(ai_mode::Think);
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x8010AC3C: mode 114, an L duck at a runner.
// - Picks the ring side away from it (with AI_FLAGS 0x40 and that side under 200 off, 70% holds its d-pad).
// - Standing, once the runner has turned in within 260: L, with the side by attrs +0x34.
// - Waits out the duck (58, 47), then mode 15.
void ai_mode_114_l_vs_runner() {
    const Wrestler *w = g_ai_self;
    switch (ai_step()) {
    case 0: {
        Vec3 sp = ai_self_point(), op = ai_opp_point();
        s32 side = (dir8_to(&sp, &op) / 2) ^ 2;
        f32 side_dist = ai_side_distance(side, &sp);
        mem_w32(blk(AI_MODE_VALUE), mem_u16(A_SIDE_DPAD + 2u * (u32)side));
        if ((mem_u8(blk(AI_FLAGS)) & 0x40) && (f64)side_dist < 200.0 && chance_check(700))
            mem_w16(blk(AI_PENDING), (u16)mem_s32(blk(AI_MODE_VALUE)));
        else
            mem_w16(blk(AI_PENDING), 0);
        ai_next_step();
        return;
    }
    case 1:
        if (ai_sit_self() != 1) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (abs_i(angle_diff(w->facing, g_ai_opp->facing)) >= 1025 && (f64)mem_f32(blk(AI_DIST_P)) < 260.0) {
            ai_hold(btn::L);
            if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::LeapRunner)
                ai_hold((u16)mem_s32(blk(AI_MODE_VALUE)) | btn::L);
            if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::LeapOrDropRunner) && chance_check(500))
                ai_hold(mem_u16(blk(AI_HELD)) | (u16)mem_s32(blk(AI_MODE_VALUE)));
            ai_next_step();
            return;
        }
        if ((u32)(ai_sit_opp() - 2) < 2) {
            if (!(mem_u16(blk(AI_PENDING)) & w->wall_dirs))
                ai_hold(mem_u16(blk(AI_PENDING)));
            return;
        }
        ai_set_mode(ai_mode::Think);
        return;
    case 2:
        if (ai_sit_self() == 58)
            mem_w32(blk(AI_STEP), 3);
        else
            ai_set_mode(ai_mode::Think);
        return;
    case 3: {
        s32 sit = ai_sit_self();
        if (sit != 47 && sit != 58)
            ai_set_mode(ai_mode::AfterWhipDecision);
        return;
    }
    default:
        return;
    }
}

// N64 0x8010838C: mode 87, in the opponent's zone, on the apron: walks until within 30 of it on the side's axis, then
// (an opponent not bouncing, not in 48) A with the d-pad toward it, and waits out the leap (situation 26).
void ai_mode_87_walk_to_opponent_zone_axis() {
    s32 zone = mem_s16(blk(AI_ZONE_SELF));
    if (zone != mem_s16(blk(AI_ZONE_OPP)) || zone < 0 || zone > 3) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    Vec3 sp = ai_self_point(), op = ai_opp_point();
    bool x_axis = zone == ring_side::Far || zone == ring_side::Near;
    f32 self_axis = x_axis ? sp.x : sp.z;
    f32 opp_axis = x_axis ? op.x : op.z;
    f32 gap = absf(self_axis - opp_axis);
    switch (ai_step()) {
    case 0:
        mem_w32(blk(AI_STEP), 1);
        return;
    case 1:
        if (g_ai_self->state != state::Standing) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if ((f64)gap < 30.0) {
            mem_w32(blk(AI_STEP), 2);
            return;
        }
        if (x_axis)
            ai_hold(opp_axis < self_axis ? btn::DLeft : btn::DRight);
        else
            ai_hold(opp_axis < self_axis ? btn::DDown : btn::DUp);
        return;
    case 2:
        if (g_ai_opp->action_flags & action_flags::Busy)
            return;
        if (ai_sit_opp() == 48 || !(g_ai_self->location & location::OnApron)) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        ai_press(btn::A);
        ai_hold(mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(blk(AI_ZONE_OPP))));
        ai_next_step();
        return;
    case 3:
        if (ai_sit_self() != 26)
            ai_set_mode(ai_mode::Think);
        return;
    default:
        return;
    }
}

// N64 0x8010C188: modes 127-129, standing.
// - Walks to within 180 of the middle along its own side (127) or the opponent's (128).
// - Then C-up with the d-pad out of the ring (129 straight to it, d-pad up).
// - With SPECIAL 127 and 128 go to the taunt into finisher mode (50).
void ai_mode_127_walk_to_edge_and_climb_out() {
    const Wrestler *w = g_ai_self;
    s32 mode = mem_s32(blk(AI_MODE));
    switch (ai_step()) {
    case 0:
        if (mode == ai_mode::WalkToEdgeAndClimbOutVariant1 || mode == ai_mode::WalkToEdgeAndClimbOutVariant2) {
            if (w->meter_flags & meter_flags::Special) {
                ai_set_mode(ai_mode::TauntForFinisherMode);
                return;
            }
            s32 zone = mode == ai_mode::WalkToEdgeAndClimbOutVariant2 ? g_ai_opp->joint_zone : mem_s16(blk(AI_ZONE_SELF));
            mem_w16(blk(AI_PENDING), mem_u16(A_SIDE_DPAD + 2u * (u32)zone));
            mem_w32(blk(AI_STEP), 1);
        } else if (mode == ai_mode::WalkToEdgeAndClimbOutVariant3) {
            mem_w16(blk(AI_PENDING), btn::DUp);
            mem_w32(blk(AI_STEP), 2);
        }
        return;
    case 1: {
        s32 zone;
        if (mode == ai_mode::WalkToEdgeAndClimbOutVariant1) {
            zone = mem_s8(blk(AI_ZONE_SELF + 1));
        } else if (mode == ai_mode::WalkToEdgeAndClimbOutVariant2) {
            zone = (s8)g_ai_opp->joint_zone;
        } else {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (w->state != state::Standing) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        Vec3 sp = ai_self_point();
        if (zone == ring_side::Far || zone == ring_side::Near) {
            if (180.0 < (f64)sp.x)
                ai_hold(btn::DLeft);
            else if ((f64)sp.x < -180.0)
                ai_hold(btn::DRight);
            else
                ai_next_step();
        } else if (zone == ring_side::Right || zone == ring_side::Left) {
            if (180.0 < (f64)sp.z)
                ai_hold(btn::DDown);
            else if ((f64)sp.z < -180.0)
                ai_hold(btn::DUp);
            else
                ai_next_step();
        }
        return;
    }
    case 2:
        if (w->state != state::Standing) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        ai_press(btn::CUp);
        ai_hold(mem_u16(blk(AI_PENDING)));
        return;
    default:
        return;
    }
}

// N64 0x80108B38: mode 91, the aerial off the ropes (move 269) at a downed opponent (15).
// - Walks to the ropes on its side; C-down once in reach of its body and lined up, the leap over it (42).
// - On the ropes (step 2): A with the side's d-pad within 341 of straight across, else along the ropes to it; A anyway
//   after 16 frames of that against a wall.
void ai_mode_91_walk_to() {
    const Wrestler *w = g_ai_self;
    switch (ai_step()) {
    case 0: {
        u16 dpad = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(blk(AI_ZONE_OPP)));
        mem_w32(blk(AI_MODE_TIMER), 0);
        mem_w16(blk(AI_PENDING), dpad);
        ai_hold(dpad);
        ai_next_step();
        return;
    }
    case 1: {
        s32 sit = ai_sit_self();
        if (ai_sit_opp() != 15) {
            ai_set_mode(ai_mode::Think);
        } else if (sit == 42) {
            ai_hold(mem_u16(blk(AI_PENDING)));
        } else if (sit != 1) {
            ai_set_mode(ai_mode::Think);
        } else if (w->wall_dirs) {
            if (mem_u16(blk(AI_PENDING)) & w->wall_dirs)
                mem_w32(blk(AI_STEP), 2);
            else
                ai_set_mode(ai_mode::Think);
        } else if (mem_f32(blk(AI_DIST)) < mem_f32(blk(AI_BODY_DIST)) && mem_u16(blk(AI_PENDING)) == (u16)ai_dir8_to_target()) {
            ai_press(btn::CDown);
            ai_hold(mem_u16(blk(AI_PENDING)) | btn::CDown);
        } else {
            ai_hold(mem_u16(blk(AI_PENDING)));
        }
        return;
    }
    case 2: {
        s32 sit = ai_sit_self();
        if (sit == 27) {
            mem_w32(blk(AI_STEP), 3);
            return;
        }
        if (sit != 1 || ai_sit_opp() != 15) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        Vec3 sp = ai_self_point(), op = ai_opp_point();
        s32 zone = mem_s16(blk(AI_ZONE_SELF));
        u16 side_dpad = mem_u16(A_SIDE_DPAD + 2u * (u32)zone);
        if (abs_i(angle_diff(angle_to(&sp, &op), mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)zone))) < 341) {
            ai_press(btn::A);
            ai_hold(side_dpad);
            return;
        }
        if (w->wall_dirs) {
            s32 held_frames = mem_s32(blk(AI_MODE_TIMER)) + 1;
            mem_w32(blk(AI_MODE_TIMER), (u32)held_frames);
            if (held_frames >= 16) {
                ai_press(btn::A);
                ai_hold(side_dpad);
                return;
            }
        }
        if (zone & 1)
            ai_hold(op.z >= sp.z ? btn::DUp : btn::DDown);
        else
            ai_hold(op.x >= sp.x ? btn::DRight : btn::DLeft);
        return;
    }
    case 3:
        if (ai_sit_self() != 27)
            ai_set_mode(ai_mode::Think);
        return;
    default:
        return;
    }
}

// N64 0x800FF288: modes 11 / 12, side-steps off the line, then runs and strikes.
// - The side-step is turned a quarter when it points back at the ring's centre from 150 out.
// - Past 185: C-down and a strike: 11 B, 12 A + B at the list's reach.
// - On the run: L at a striker within 170, the strike's button in reach + 25, or at a target in action_flags 0x05 a
//   skill roll of R, L, or running on.
void ai_mode_11_side_step_and_run() {
    switch (ai_step()) {
    case 0: {
        Vec3 sp = ai_self_point(), op = ai_opp_point();
        s32 dir = dir8_to(&op, &sp);
        if (150.0 < (f64)vec2_len(sp.x, sp.z)) {
            s32 out_dir = angle_dir8(vec_xz_angle(sp.x, sp.z));
            if (abs_i(angle_diff(mem_s32(A_DIR8_ANGLES + 4u * (u32)out_dir), mem_s32(A_DIR8_ANGLES + 4u * (u32)dir))) < 768)
                dir = (dir + (chance_check(500) ? 2 : -2)) & 7;
        }
        mem_w32(blk(AI_MODE_DIST), 0);
        mem_w16(blk(AI_PENDING), dir8_buttons(dir));
        ai_next_step();
        return;
    }
    case 1: {
        if (ai_sit_self() != 1) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (!((f64)mem_f32(blk(AI_DIST)) < 185.0)) {
            bool b_only = mem_s32(blk(AI_MODE)) == ai_mode::SideStepAndRun;
            mem_w16(blk(AI_PENDING), b_only ? btn::B : btn::A | btn::B);
            mem_wf32(blk(AI_MODE_DIST), mem_f32(mem_u32(blk(AI_REACHES)) + (b_only ? 0x18 : 0x20)));
            ai_hold(btn::CDown);
            ai_next_step();
        } else {
            ai_hold(mem_u16(blk(AI_PENDING)));
        }
        return;
    }
    case 2: {
        s32 sit = ai_sit_self();
        if (sit == 4) {
            ai_set_mode(ai_mode::StopRun);
            return;
        }
        if (sit == 5 || sit == 8)
            return;
        if (sit != 2) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (g_ai_self->state_step != 2)
            return;
        if ((f64)mem_f32(blk(AI_DIST_P)) < 170.0 && chance_check(mem_s32(blk(AI_SKILL)))) {
            s32 opp_sit = ai_sit_opp();
            if (opp_sit == 8 || opp_sit == 11) {
                ai_hold(btn::L);
                return;
            }
        }
        if (!((f64)mem_f32(blk(AI_DIST)) < (f64)mem_f32(blk(AI_MODE_DIST)) + 25.0))
            return;
        if (!(g_ai_opp->action_flags & (action_flags::Busy | action_flags::Aerial))) {
            ai_hold(mem_u16(blk(AI_PENDING)));
            return;
        }
        if (chance_check(mem_s32(blk(AI_SKILL)))) {
            s32 roll = rand_pool_next();
            if (roll < 200) {
                ai_hold(btn::R);
                return;
            }
            if (roll < 600) {
                ai_hold(btn::L);
                return;
            }
        }
        ai_set_mode(ai_mode::StopRun);
        return;
    }
    default:
        return;
    }
}

// N64 0x8010DEF0: mode 141, walks along the barrier by C-left and C-up to a crowd weapon.
// - Never under rules 0x2000; away from an opponent cornering it or close on the floor.
// - Armed, it walks back to the ring on a 32-frame heading.
void ai_mode_141_after_crowd_weapon() {
    if (g_match_rules & match_rules::Dq) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    const Wrestler *w = g_ai_self;
    const Wrestler *o = g_ai_opp;
    switch (ai_step()) {
    case 0:
        mem_w32(blk(AI_STEP), 1);
        return;
    case 1: {
        s32 sit = ai_sit_self();
        if (sit == 50) {
            mem_w32(blk(AI_STEP), 2);
            return;
        }
        s32 opp_sit = ai_sit_opp();
        if (sit > 50 || (sit < 48 && sit != 1) || opp_sit == 25 || opp_sit == 26 || ((o->location & location::OnFloor) && (f64)mem_f32(blk(AI_DIST_P)) < 200.0)) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        Vec3 sp = ai_self_point();
        if (560.0 < (f64)sp.z || (w->location & location::Place40)) {
            s32 quad = mem_s16(blk(AI_QUAD_SELF));
            if (quad >= 0 && quad < 2)
                mem_w16(blk(AI_PENDING), btn::DRight);
            else if (quad >= 2 && quad < 4)
                mem_w16(blk(AI_PENDING), btn::DLeft);
        } else {
            mem_w16(blk(AI_PENDING), mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(blk(AI_ZONE_SELF))));
        }
        ai_press(btn::CUp | btn::CLeft);
        ai_hold(mem_u16(blk(AI_PENDING)) | btn::CUp);
        return;
    }
    case 2: {
        s32 sit = ai_sit_self();
        if (sit == 50)
            return;
        if (sit == 1) {
            if (w->weapon_flags & weapon_flags::HoldingWeapon) {
                mem_w32(blk(AI_MODE_TIMER), 0);
                ai_next_step();
                return;
            }
            if (chance_check(mem_s16(0x80145FA8 + 2u * (u32)(s32)mem_s8(w->attrs + offsetof(WrestlerAttrs, weapon_luck))))) {
                mem_w32(blk(AI_STEP), 1);
                return;
            }
        }
        ai_set_mode(ai_mode::Think);
        return;
    }
    case 3: {
        s32 timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
        mem_w32(blk(AI_MODE_TIMER), (u32)timer);
        if (timer <= 0) {
            mem_w16(blk(AI_PENDING), dir8_buttons(angle_dir8_back(vec_xz_angle(w->pos.x, w->pos.z))));
            mem_w32(blk(AI_MODE_TIMER), 32);
        }
        if (ai_sit_self() != 1) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        ai_press(btn::CLeft);
        ai_hold(mem_u16(blk(AI_PENDING)));
        if (!(w->weapon_flags & weapon_flags::HoldingWeapon)) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if ((w->location & location::OnFloor) && o->opponent == w->slot) {
            s32 opp_sit = ai_sit_opp();
            if (opp_sit == 25 || opp_sit == 26 || ((f64)mem_f32(blk(AI_DIST_P)) < 170.0 && (o->state == 32 || ((mem_u16(blk(AI_WHERE)) & 0x101) && (opp_sit == 11 || opp_sit == 8)))))
                ai_set_mode(ai_mode::Think);
        }
        return;
    }
    default:
        ai_set_mode(ai_mode::Think);
        return;
    }
}

// N64 0x80103310: mode 36, out of the ring toward the opponent's side.
// - Never over-the-top; not near count-out or with it in the ring.
// - C-down when 180 from the ropes, else C-up at it.
// - On the apron (49) reacts within 160 to a run or a strike: a skill roll for L / R, else waits.
void ai_mode_36_leave_ring() {
    bool through_ropes = mem_s32(blk(AI_MODE)) == ai_mode::LeaveRingThroughRopes;
    if (through_ropes && (g_match_rules & match_rules::OverTheTop)) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    switch (ai_step()) {
    case 0: {
        if (through_ropes && (mem_u8(A_COUNTOUT) & countout_flags::Enabled) && mem_s32(A_COUNTOUT_LEFT) < 4) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        Vec3 sp = ai_self_point();
        f32 side_dist = ai_side_distance(mem_s16(blk(AI_ZONE_OPP)), &sp);
        if (through_ropes && (g_ai_opp->location & location::InRing))
            side_dist = 0.0f;
        if (!((f64)side_dist < 180.0)) {
            ai_hold(btn::CDown);
            mem_w32(blk(AI_STEP), 1);
        } else {
            ai_press(btn::CUp);
            ai_hold(ai_dir8_to_target());
            mem_w32(blk(AI_STEP), 2);
        }
        return;
    }
    case 1: {
        s32 sit = ai_sit_self();
        if (sit == 4) {
            ai_set_mode(ai_mode::StopRun);
        } else if (sit == 2) {
            ai_hold(btn::CDown);
        } else if (sit != 49) {
            ai_set_mode(ai_mode::Think);
        } else {
            s32 opp_sit = ai_sit_opp();
            if ((f64)mem_f32(blk(AI_DIST_P)) < 160.0 && (opp_sit == 11 || opp_sit == 8))
                mem_w32(blk(AI_STEP), chance_check(mem_s32(blk(AI_SKILL))) ? 4 : 5);
        }
        return;
    }
    case 2: {
        ai_press(btn::CUp);
        ai_hold(ai_dir8_to_target());
        s32 sit = ai_sit_self();
        if (sit == 1) {
            if (g_ai_opp->location & location::InRing)
                ai_set_mode(ai_mode::Think);
        } else if (sit == 49) {
            ai_next_step();
        } else {
            ai_set_mode(ai_mode::Think);
        }
        return;
    }
    case 3: {
        if (ai_sit_self() != 49) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        ai_hold(btn::CUp);
        s32 opp_sit = ai_sit_opp();
        if ((f64)mem_f32(blk(AI_DIST_P)) < 160.0 && (opp_sit == 11 || opp_sit == 8))
            mem_w32(blk(AI_STEP), chance_check(mem_s32(blk(AI_SKILL))) ? 4 : 5);
        return;
    }
    case 4:
        if (ai_sit_self() != 49) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (ai_sit_opp() == 11)
            ai_hold(btn::L);
        if (ai_sit_opp() == 8)
            ai_hold(btn::R);
        return;
    case 5:
        if (ai_sit_self() != 49)
            ai_set_mode(ai_mode::Think);
        return;
    default:
        return;
    }
}

// N64 0x8010B1C4: mode 117, the lock-up (13).
// - The pending buttons until the whip (28).
// - Then with the opponent slumped in or stumbling out of the corner (20, 23) a timed run: its corner distance x
//   0.2945 less the CPU's walk to that side and back.
// - C-down that way, off the ropes, L at a near striker or grappler (185), else A or a roll of R / L / run on.
void ai_mode_117_lockup_react() {
    switch (ai_step()) {
    case 0: {
        if (!(mem_u16(blk(AI_WHERE)) & 1)) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        s32 sit = ai_sit_self();
        if (sit == 13) {
            ai_press(mem_u16(blk(AI_PENDING)));
            ai_hold(mem_u16(blk(AI_PENDING)));
        } else if (sit == 28) {
            ai_next_step();
        } else {
            ai_set_mode(ai_mode::Think);
        }
        return;
    }
    case 1: {
        s32 opp_sit = ai_sit_opp();
        if (opp_sit == 20 || opp_sit == 23) {
            s32 opp_quad = mem_s16(blk(AI_QUAD_OPP));
            mem_w32(blk(AI_MODE_VALUE), (u32)opp_quad);
            s32 lead = (s32)((f64)mem_f32(blk(AI_CORNERS) + 4u * (u32)opp_quad) * 0.29454545454545455);
            f32 speed = walk_speed(g_ai_self, 8);
            Vec3 sp = ai_self_point();
            f32 side_dist = ai_side_distance(opp_quad, &sp);
            ai_next_step();
            mem_w32(blk(AI_MODE_TIMER), (u32)(lead - (s32)((side_dist + side_dist) / speed + 18.0f)));
        } else if (opp_sit != 29 && opp_sit != 31) {
            ai_set_mode(ai_mode::Think);
        }
        return;
    }
    case 2: {
        s32 timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
        mem_w32(blk(AI_MODE_TIMER), (u32)timer);
        if (timer <= 0) {
            ai_hold(mem_u16(A_SIDE_DPAD + 2u * (u32)mem_s32(blk(AI_MODE_VALUE))) | btn::CDown);
            ai_next_step();
        }
        return;
    }
    case 3: {
        s32 sit = ai_sit_self();
        if (sit == 4)
            ai_next_step();
        else if (sit != 2)
            ai_set_mode(ai_mode::Think);
        return;
    }
    case 4: {
        s32 sit = ai_sit_self();
        if (sit == 2)
            ai_next_step();
        else if (sit != 4)
            ai_set_mode(ai_mode::Think);
        return;
    }
    case 5: {
        s32 sit = ai_sit_self();
        if (sit == 4) {
            ai_set_mode(ai_mode::StopRun);
            return;
        }
        if (sit == 5 || sit == 11)
            return;
        if (sit != 2) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (g_ai_self->state_step != 2)
            return;
        if ((f64)mem_f32(blk(AI_DIST_P)) < 185.0 && chance_check(mem_s32(blk(AI_SKILL)))) {
            s32 opp_sit = ai_sit_opp();
            if (opp_sit == 8 || opp_sit == 11) {
                ai_hold(btn::L);
                return;
            }
        }
        if (!(g_ai_opp->action_flags & 3)) {
            ai_hold(btn::A);
            return;
        }
        if (chance_check(mem_s32(blk(AI_SKILL)))) {
            s32 roll = rand_pool_next();
            if (roll < 200) {
                ai_hold(btn::R);
                return;
            }
            if (roll < 600) {
                ai_hold(btn::L);
                return;
            }
        }
        ai_set_mode(ai_mode::StopRun);
        return;
    }
    default:
        return;
    }
}

// N64 0x8010B544: mode 118, runs around the apron toward the partner's opponent's side (the target at 265 on the side,
// by that opponent's position).
// - Step 0: holds its zone's d-pad (0x80145F58) with C-down.
// - Within 50 of the target: presses all four d-pad bits (0xF00).
// - On the apron: C-up with the inward d-pad of its side, climbing in when illegal_man_may_be_in_ring allows (100
//   frames at most).
// - Once there (situation 48 then 1): when its opponent is a legal man (role_flags 0x10) ai_press_focus_switch,
//   otherwise it walks on (68) unless its opponent is within 170.
void ai_mode_118_apron_walk_to_tag() {
    const Wrestler *w = g_ai_self;
    Vec3 self_pos = ai_self_point();
    Vec3 target = {mem_f32(blk(AI_TAG_SPOT)), mem_f32(blk(AI_TAG_SPOT + 4)), mem_f32(blk(AI_TAG_SPOT + 8))};
    switch (ai_step()) {
    case 0: {
        ai_hold(mem_u16(0x80145F58 + 2u * (u32)w->ring_zone) | btn::CDown);
        mem_w16(blk(AI_PENDING), mem_u16(A_SIDE_IN_DPAD + 2u * (u32)w->ring_zone));
        const Wrestler *partner_opp = &g_wrestlers[(mem_u32(A_AI_PARTNER_OPP) - A_WRESTLERS) / 856u];
        switch (w->ring_zone) {
        case ring_side::Far:
            mem_wf32(blk(AI_TAG_SPOT + 8), 265.0f);
            mem_wf32(blk(AI_TAG_SPOT), (f32)((f64)partner_opp->point_120.x - 175.0));
            break;
        case ring_side::Right:
            mem_wf32(blk(AI_TAG_SPOT), 265.0f);
            mem_wf32(blk(AI_TAG_SPOT + 8), (f32)((f64)partner_opp->point_120.z - 175.0));
            break;
        case ring_side::Near:
            mem_wf32(blk(AI_TAG_SPOT + 8), -265.0f);
            mem_wf32(blk(AI_TAG_SPOT), (f32)((f64)partner_opp->point_120.x + 175.0));
            break;
        case ring_side::Left:
            mem_wf32(blk(AI_TAG_SPOT), -265.0f);
            mem_wf32(blk(AI_TAG_SPOT + 8), (f32)((f64)partner_opp->point_120.z + 175.0));
            break;
        default:
            break;
        }
        mem_w32(blk(AI_TAG_SPOT + 4), 0);
        ai_next_step();
        return;
    }
    case 1:
        if (ai_sit_self() != 2) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if ((f64)dist_to(&self_pos, &target) < 50.0)
            ai_press(btn::DPad);
        mem_w32(blk(AI_MODE_TIMER), 100);
        ai_next_step();
        return;
    case 2: {
        s32 sit = ai_sit_self();
        if (sit == 2) {
            if ((f64)dist_to(&self_pos, &target) < 50.0)
                ai_press(btn::DPad);
        } else if (sit == 48) {
            mem_w32(blk(AI_STEP), 3);
        } else if (sit != 1) {
            ai_set_mode(ai_mode::Think);
        } else {
            s32 timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
            mem_w32(blk(AI_MODE_TIMER), (u32)timer);
            if (timer < 0) {
                ai_set_mode(ai_mode::Think);
            } else if (illegal_man_may_be_in_ring(w->slot)) {
                ai_press(btn::CUp);
                ai_hold(mem_u16(A_SIDE_IN_DPAD + 2u * (u32)w->ring_zone));
            }
        }
        return;
    }
    case 3: {
        s32 sit = ai_sit_self();
        if (sit == 48)
            return;
        if (sit != 1) {
            ai_set_mode(ai_mode::Think);
        } else if (g_ai_opp->role_flags & role_flags::Legal) {
            ai_press_focus_switch();
        } else {
            ai_set_mode(170.0 < (f64)mem_f32(blk(AI_DIST_P)) ? ai_mode::RunInDirection : ai_mode::Think);
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x80109BCC: mode 103, ring arenas only: in the lock-up (13) walks toward the middle until against a wall,
// sidestepping while the opponent is against one; once within 230 along the side, C-up at its side through the whip.
void ai_mode_103_walk_around() {
    if (mem_s32(A_ARENA) >= arena_id::FirstBackstage) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    const Wrestler *w = g_ai_self;
    s32 zone = mem_s16(blk(AI_ZONE_SELF));
    Vec3 self_pos = ai_self_point();
    switch (ai_step()) {
    case 0:
        mem_w16(blk(AI_PENDING), dir8_buttons(angle_dir8(angle_add(vec_xz_angle(self_pos.x, self_pos.z), 2048))));
        ai_next_step();
        return;
    case 1: {
        if (ai_sit_self() != 13) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (w->wall_dirs) {
            mem_w32(blk(AI_STEP), 2);
            return;
        }
        if (g_ai_opp->wall_dirs) {
            Vec3 opp_pos = ai_opp_point();
            u16 side_dpad = mem_u16(A_SIDE_IN_DPAD + 2u * (u32)zone);
            if (zone == ring_side::Far || zone == ring_side::Near)
                mem_w16(blk(AI_PENDING), side_dpad | (opp_pos.x >= self_pos.x ? btn::DLeft : btn::DRight));
            else if (zone == ring_side::Right || zone == ring_side::Left)
                mem_w16(blk(AI_PENDING), side_dpad | (opp_pos.z >= self_pos.z ? btn::DDown : btn::DUp));
        }
        ai_hold(mem_u16(blk(AI_PENDING)));
        return;
    }
    case 2:
        if (ai_sit_self() != 13) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (zone == ring_side::Far || zone == ring_side::Near) {
            if (230.0 < (f64)self_pos.x)
                ai_hold(btn::DLeft);
            else if ((f64)self_pos.x < -230.0)
                ai_hold(btn::DRight);
            else
                ai_next_step();
        } else if (zone == ring_side::Right || zone == ring_side::Left) {
            if (230.0 < (f64)self_pos.z)
                ai_hold(btn::DDown);
            else if ((f64)self_pos.z < -230.0)
                ai_hold(btn::DUp);
            else
                ai_next_step();
        }
        return;
    case 3: {
        s32 sit = ai_sit_self();
        if (sit == 13) {
            ai_press(btn::CUp);
            ai_hold(mem_u16(A_SIDE_IN_DPAD + 2u * (u32)zone));
        } else if (sit != 28) {
            ai_set_mode(ai_mode::Think);
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x80103690: mode 37 (and 38's check): in the ring with the opponent on the floor, unless it is the legal man near
// count-out.
// - The opponent both over 230 out, or past z 530: gives up.
// - Walks to the ropes on the opponent's side, along them to within 30 of it, then A at it, the leap (situation 26).
void ai_mode_37_walk() {
    const Wrestler *w = g_ai_self;
    if (mem_s32(blk(AI_MODE)) == ai_mode::DiveAtOpponentOnFloor) {
        if (!(w->location & location::InRing) || !(g_ai_opp->location & location::OnFloor) || ((w->role_flags & role_flags::Legal) && (mem_u8(A_COUNTOUT) & countout_flags::Enabled) && mem_s32(A_COUNTOUT_LEFT) < 4)) {
            ai_set_mode(ai_mode::Think);
            return;
        }
    } else if (!(w->location & location::InRing)) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    Vec3 self_pos = ai_self_point(), opp_pos = ai_opp_point();
    if ((230.0 < (f64)absf(opp_pos.x) && 230.0 < (f64)absf(opp_pos.z)) || 530.0 < (f64)opp_pos.z) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    switch (ai_step()) {
    case 0:
        if (ai_sit_self() != 1) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        ai_hold(ai_dir8_to_target());
        if (w->wall_dirs & btn::DPad) {
            if (mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(blk(AI_ZONE_OPP))) & w->wall_dirs)
                ai_next_step();
            else
                ai_set_mode(ai_mode::Think);
        }
        return;
    case 1: {
        s32 zone = mem_s16(blk(AI_ZONE_SELF));
        if (ai_sit_self() != 1 || zone != mem_s16(blk(AI_ZONE_OPP)) || ai_sit_opp() == 48) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (zone == ring_side::Far || zone == ring_side::Near) {
            if (!((f64)absf(self_pos.x - opp_pos.x) < 30.0))
                ai_hold(opp_pos.x >= self_pos.x ? btn::DRight : btn::DLeft);
            else
                ai_next_step();
        } else if (zone == ring_side::Right || zone == ring_side::Left) {
            if (!((f64)absf(self_pos.z - opp_pos.z) < 30.0))
                ai_hold(opp_pos.z >= self_pos.z ? btn::DUp : btn::DDown);
            else
                ai_next_step();
        }
        return;
    }
    case 2: {
        s32 sit = ai_sit_self();
        if (sit == 26) {
            mem_w32(blk(AI_STEP), 3);
        } else if (sit != 1) {
            ai_set_mode(ai_mode::Think);
        } else if (!(g_ai_opp->action_flags & action_flags::Busy)) {
            ai_press(btn::A);
            ai_hold(mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(blk(AI_ZONE_OPP))));
        }
        return;
    }
    case 3:
        if (ai_sit_self() != 26)
            ai_set_mode(ai_mode::Think);
        return;
    default:
        return;
    }
}

// N64 0x8010B8F8: mode 120, in the lock-up (0x51).
// - Past 75 out: turns to face away from the centre of the ring; from facing the centre by the table 0x80145F60 /
//   0x80145F70.
// - Then pushes outward (the d-pad its way) while the count timer is 31 or more and it is within 130 of the centre.
// - Then ai_lockup_dir_move's way with C-down, those buttons until it resolves.
void ai_mode_120_lockup() {
    const Wrestler *w = g_ai_self;
    Vec3 self_pos = ai_self_point();
    s32 facing_dir = angle_dir8(w->facing);
    s32 out_dir = angle_dir8(vec_xz_angle(self_pos.x, self_pos.z));
    f32 center_dist = vec2_len(self_pos.x, self_pos.z);
    if (w->state != state::LockupAttacker) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    switch (ai_step()) {
    case 0:
        if ((f64)center_dist < 75.0 || facing_dir == out_dir) {
            mem_w32(blk(AI_STEP), 2);
        } else {
            mem_w32(blk(AI_MODE_VALUE), (out_dir & 1) == 0);
            mem_w32(blk(AI_STEP), 1);
        }
        return;
    case 1:
        if ((f64)center_dist < 75.0 || facing_dir == out_dir) {
            ai_next_step();
            return;
        }
        if ((facing_dir ^ 4) == out_dir) {
            ai_hold(mem_u16((mem_s32(blk(AI_MODE_VALUE)) ? 0x80145F70 : 0x80145F60) + 2u * (u32)out_dir));
            return;
        }
        if (mem_s16(blk(AI_ZONE_SELF)) != mem_s16(blk(AI_ZONE_OPP)) && mem_s16(blk(AI_QUAD_SELF)) != mem_s16(blk(AI_QUAD_OPP))) {
            ai_next_step();
            return;
        }
        if (abs_i(angle_diff(mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)mem_s16(blk(AI_QUAD_SELF))), w->facing)) < 512 ||
            abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)mem_s16(blk(AI_ZONE_SELF))), w->facing)) < 512) {
            ai_next_step();
            return;
        }
        {
            u16 dpad = dir8_buttons(angle_dir8(angle_add(vec_xz_angle(self_pos.x, self_pos.z), 2048)));
            mem_w16(blk(AI_PENDING), dpad);
            ai_hold(dpad);
            mem_w32(blk(AI_MODE_TIMER), 10);
            mem_w32(blk(AI_STEP), 6);
        }
        return;
    case 2:
        mem_w16(blk(AI_PENDING), dir8_buttons(facing_dir));
        ai_next_step();
        return;
    case 3:
        if ((s16)w->count_timer < 31 || !((f64)center_dist < 130.0))
            ai_next_step();
        else
            ai_hold(mem_u16(blk(AI_PENDING)));
        return;
    case 4: {
        u16 buttons = mem_u16(A_SIDE_DPAD + 2u * (u32)ai_lockup_dir_move()) | btn::CDown;
        mem_w16(blk(AI_PENDING), buttons);
        ai_hold(buttons);
        ai_next_step();
        return;
    }
    case 5:
        if (ai_sit_self() != 13) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        ai_press(mem_u16(blk(AI_PENDING)));
        ai_hold(mem_u16(blk(AI_PENDING)));
        return;
    case 6: {
        ai_hold(mem_u16(blk(AI_PENDING)));
        s32 timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
        mem_w32(blk(AI_MODE_TIMER), (u32)timer);
        if (timer < 0)
            mem_w32(blk(AI_STEP), 1);
        return;
    }
    default:
        return;
    }
}

// N64 0x80106C7C: 1 when no other wrestler at ring corner `dir` blocks a run there. A blocker is one:
// - in the corner slump's early steps (state 0x18, before step 5);
// - on the corner perch (0x0A) or in the corner taunt (0x1C);
// - flagged (frame_flags 0x08);
// - running with run_flags 0x08.
s32 ai_corner_is_free(s32 dir) {
    for (s32 i = 0; i < 4; i++) {
        const Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1 || other->slot == g_ai_self->slot || other->dir != dir)
            continue;
        if (other->state == state::SlumpedInCorner && other->state_step < 5)
            return 0;
        if (other->state == state::TurnbucklePerch || other->state == state::CornerTaunt)
            return 0;
        if (other->frame_flags & frame_flags::HeldUpsideDown)
            return 0;
        if (other->state == state::Running && (other->run_flags & run_flags::ToCorner))
            return 0;
    }
    return 1;
}

// N64 0x801068AC: modes 65 / 66, a run into the opponent's corner to climb and wait there.
// - Steps 0-2: C-down to its quarter's corner (a clear side; on the apron not with partner flags 0xC0), held until on
//   the turnbuckle (10).
// - Step 3: C-down until act_flags 2.
// - On the perch (25; C-down while act_flags 8). C-down held waits up there, R gets down, nothing held dives
//   (state_0A_turnbuckle_perch). By the opponent's situation:
//   - 15, 16: dives, or by chance taunts; 19 waits, or by chance taunts;
//   - 38: waits unless its action_flags 0x80;
//   - 48 / 49: gets down;
//   - else its action_flags 0x01: waits;
//   - else running or a distance outside 130 to list +0x60 + 50: gets down; inside that window it dives.
void ai_mode_65_run_to_corner_and_climb() {
    const Wrestler *w = g_ai_self;
    switch (ai_step()) {
    case 0: {
        mem_w32(blk(AI_MODE_TIMER), 0);
        if (w->location & location::OnFloor) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (w->location & location::InRing) {
            if (!ai_corner_is_free(mem_s16(blk(AI_QUAD_OPP)))) {
                ai_set_mode(ai_mode::Think);
                return;
            }
        } else {
            if (!(w->location & location::OnApron))
                return;
            if ((mem_u8(blk(AI_FLAGS)) & 0x20) && (w->partner_action_flags & action_flags::InHold)) {
                ai_set_mode(ai_mode::Think);
                return;
            }
        }
        ai_press(btn::CDown);
        u16 buttons = mem_u16(A_CORNER_DPAD + 2u * (u32)(s32)mem_s16(blk(AI_QUAD_OPP))) | btn::CDown;
        mem_w16(blk(AI_PENDING), buttons);
        ai_hold(buttons);
        ai_next_step();
        return;
    }
    case 1: {
        s32 sit = ai_sit_self();
        if (sit == 2 || sit == 10) {
            ai_next_step();
        } else if (sit != 1) {
            ai_set_mode(ai_mode::Think);
        } else {
            s32 timer = mem_s32(blk(AI_MODE_TIMER)) + 1;
            mem_w32(blk(AI_MODE_TIMER), (u32)timer);
            if (timer >= 31) {
                ai_set_mode(ai_mode::Think);
                return;
            }
            ai_press(btn::CDown);
            ai_hold(mem_u16(blk(AI_PENDING)));
        }
        return;
    }
    case 2: {
        s32 cur_state = w->state;
        if (cur_state == state::TurnbucklePerch) {
            ai_next_step();
        } else if (cur_state == state::Running || cur_state == 158 || cur_state == 159) {
            ai_hold(mem_u16(blk(AI_PENDING)));
        } else {
            ai_set_mode(cur_state == state::RunningRopeRebound ? ai_mode::StopRun : ai_mode::Think);
        }
        return;
    }
    case 3:
        if (w->state != state::TurnbucklePerch) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        ai_hold(btn::CDown);
        if (w->act_flags & act_flags::Perched)
            ai_next_step();
        return;
    case 4: {
        if (ai_sit_self() != 25) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (w->act_flags & act_flags::Taunting) {
            ai_hold(btn::CDown);
            return;
        }
        s32 opp_sit = ai_sit_opp();
        const Wrestler *o = g_ai_opp;
        if (opp_sit == 15 || opp_sit == 16 || opp_sit == 19) {
            if (opp_sit == 19)
                ai_hold(btn::CDown);
            if (mem_s8(A_AI_TRAIT_39) != 2 && !(w->meter_flags & meter_flags::Special) && mem_s16(blk(AI_OPP_DOWN)) >= 31 && chance_check(200)) {
                ai_hold(btn::CDown);
                ai_stick_taunt();
            }
        } else if (opp_sit == 38) {
            if (!(o->action_flags & action_flags::Held))
                ai_hold(btn::CDown);
        } else if (opp_sit == 48 || opp_sit == 49) {
            ai_hold(btn::CDown);
            ai_press(btn::R);
        } else if (o->action_flags & action_flags::Busy) {
            ai_hold(btn::CDown);
        } else {
            f32 dist = mem_f32(blk(AI_DIST_P));
            if (!((f64)dist < (f64)mem_f32(mem_u32(blk(AI_REACHES)) + 0x60) + 50.0) || !(130.0 < (f64)dist) || o->state == state::Running) {
                ai_hold(btn::CDown);
                ai_press(btn::R);
            }
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x80106D44: mode 67, at an opponent in the ring from the apron (over-the-top or from the floor never).
// - From in the ring: out on to the apron on the opponent's side (C-down and C-up).
// - On the apron: walks the apron until straight across, then, once it is clear, A. With AI_FLAGS 0x20 only while the
//   partner is held, the CPU is allowed into the ring (illegal_man_may_be_in_ring), and the partner or the partner's opponent is
//   under 128 health, at 20% a frame.
void ai_mode_67_vs_carried() {
    const Wrestler *w = g_ai_self;
    switch (ai_step()) {
    case 0:
        if ((g_match_rules & match_rules::OverTheTop) || !(w->location & (location::InRing | location::OnApron))) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (!(w->location & location::OnApron)) {
            u16 buttons = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(blk(AI_ZONE_OPP))) | btn::CUp | btn::CDown;
            mem_w16(blk(AI_PENDING), buttons);
            ai_hold(buttons);
            ai_next_step();
            return;
        }
        if (!(mem_u8(blk(AI_FLAGS)) & 0x20)) {
            mem_w32(blk(AI_STEP), 3);
            return;
        }
        if ((w->partner_action_flags & action_flags::Held) && illegal_man_may_be_in_ring(w->slot)) {
            const Wrestler *partner = &g_wrestlers[(mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 856u];
            const Wrestler *partner_opp = &g_wrestlers[(mem_u32(A_AI_PARTNER_OPP) - A_WRESTLERS) / 856u];
            if ((partner->health < 128 || partner_opp->health < 128) && chance_check(200))
                mem_w32(blk(AI_STEP), 3);
        }
        return;
    case 1: {
        s32 sit = ai_sit_self();
        if (sit == 1) {
            if (w->location & location::OnApron)
                mem_w32(blk(AI_STEP), 3);
            else
                ai_set_mode(ai_mode::Think);
        } else if (sit == 2 || sit == 42) {
            ai_hold(mem_u16(blk(AI_PENDING)));
        } else if (sit == 4) {
            ai_set_mode(ai_mode::StopRun);
        } else if (sit != 49) {
            ai_set_mode(ai_mode::Think);
        }
        return;
    }
    case 2:
        if (ai_sit_self() != 1) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (w->wall_dirs & btn::DDown)
            mem_w32(blk(AI_STEP), 3);
        else
            ai_hold(btn::DDown);
        return;
    case 3: {
        const Wrestler *o = g_ai_opp;
        if (ai_sit_self() != 1 || !(w->location & location::OnApron) || !(o->location & location::InRing)) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        Vec3 self_pos = ai_self_point(), opp_pos = ai_opp_point();
        s32 zone = mem_s16(blk(AI_ZONE_SELF));
        if (abs_i(angle_diff(angle_to(&self_pos, &opp_pos), mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)zone))) >= 341) {
            if (zone & 1)
                ai_hold(opp_pos.z >= self_pos.z ? btn::DUp : btn::DDown);
            else
                ai_hold(opp_pos.x >= self_pos.x ? btn::DRight : btn::DLeft);
        } else {
            if (!(o->action_flags & (action_flags::Busy | action_flags::Aerial)))
                ai_next_step();
            if (o->state == 130 && o->state_step == 2)
                ai_next_step();
        }
        return;
    }
    case 4:
        ai_press(btn::A);
        ai_next_step();
        ai_hold(mem_u16(A_SIDE_IN_DPAD + 2u * (u32)(s32)mem_s16(blk(AI_ZONE_SELF))));
        return;
    case 5:
        if (ai_sit_self() != 26)
            ai_set_mode(ai_mode::Think);
        return;
    default:
        return;
    }
}

// The steps modes 77-85 and 96-99 share, the C-left at a downed opponent settling (53, 47, then standing). Step `next`
// follows.
static void ai_ground_c_left_step1() {
    if (ai_sit_self() == 53)
        ai_next_step();
    else
        ai_set_mode(ai_mode::Think);
}

static void ai_ground_c_left_step2() {
    s32 sit = ai_sit_self();
    if (sit == 1)
        ai_next_step();
    else if (sit != 47 && sit != 53)
        ai_set_mode(ai_mode::Think);
}

// N64 0x80107A64: modes 77-81, at a downed opponent.
// - 78 / 80 C-left when face down, 79 / 81 when face up (80, 81 first with it set up, mode 20).
// - Then a run: away from it, a quarter off the centre from 150 out, past reach + 20 C-down, and B in reach coming
//   back.
// - 77 only the run.
void ai_mode_77_c_left_or_strike_at_downed_opponent() {
    const Wrestler *o = g_ai_opp;
    s32 mode = mem_s32(blk(AI_MODE));
    switch (ai_step()) {
    case 0:
        mem_w16(blk(AI_RETURN_MODE), 0);
        if (mode == ai_mode::CLeftOrStrikeAtDownedOpponentVariant1) {
            mem_w32(blk(AI_STEP), 4);
        } else if (mode == ai_mode::CLeftOrStrikeAtDownedOpponentVariant2 || mode == ai_mode::CLeftOrStrikeAtDownedOpponentVariant4) {
            if (o->pose_flags & pose_flags::FaceDown) {
                ai_hold(btn::CLeft);
                ai_next_step();
            } else {
                mem_w32(blk(AI_STEP), 3);
            }
        } else if (mode == ai_mode::CLeftOrStrikeAtDownedOpponentVariant3 || mode == ai_mode::CLeftOrStrikeAtDownedOpponentVariant5) {
            if (o->pose_flags & pose_flags::FaceDown) {
                mem_w32(blk(AI_STEP), 3);
            } else {
                ai_hold(btn::CLeft);
                ai_next_step();
            }
        }
        return;
    case 1:
        ai_ground_c_left_step1();
        return;
    case 2:
        ai_ground_c_left_step2();
        return;
    case 3:
        if (!(o->action_flags & action_flags::Down)) {
            ai_set_mode(ai_mode::Think);
        } else if (mode == ai_mode::CLeftOrStrikeAtDownedOpponentVariant2 || mode == ai_mode::CLeftOrStrikeAtDownedOpponentVariant3) {
            ai_next_step();
        } else if (mode == ai_mode::CLeftOrStrikeAtDownedOpponentVariant4 || mode == ai_mode::CLeftOrStrikeAtDownedOpponentVariant5) {
            if (o->action_flags & action_flags::Sitting) {
                ai_next_step();
            } else {
                mem_w16(blk(AI_RETURN_MODE), (u16)mode);
                ai_set_mode(ai_mode::PickUpDownedOpponent);
            }
        }
        return;
    case 4: {
        Vec3 self_pos = ai_self_point(), opp_pos = ai_opp_point();
        s32 run_dir = dir8_to(&opp_pos, &self_pos);
        if (150.0 < (f64)vec2_len(self_pos.x, self_pos.z)) {
            s32 out_dir = angle_dir8(vec_xz_angle(self_pos.x, self_pos.z));
            if (abs_i(angle_diff(mem_s32(A_DIR8_ANGLES + 4u * (u32)out_dir),
                                 mem_s32(A_DIR8_ANGLES + 4u * (u32)run_dir))) < 768)
                run_dir = (run_dir + (chance_check(500) ? 2 : -2)) & 7;
        }
        mem_w16(blk(AI_PENDING), dir8_buttons(run_dir));
        ai_next_step();
        return;
    }
    case 5:
        if (g_ai_self->state != state::Standing) {
            ai_set_mode(ai_mode::Think);
        } else if ((f64)mem_f32(blk(AI_DIST)) <= (f64)mem_f32(blk(AI_BODY_DIST)) + 20.0) {
            if (g_ai_self->wall_dirs)
                ai_set_mode(ai_mode::Think);
            else
                ai_hold(mem_u16(blk(AI_PENDING)));
        } else {
            ai_next_step();
        }
        if (ai_sit_opp() != 15)
            ai_set_mode(ai_mode::Think);
        return;
    case 6:
        ai_hold(btn::CDown);
        ai_next_step();
        return;
    case 7: {
        s32 sit = ai_sit_self();
        if (sit == 4) {
            ai_set_mode(ai_mode::StopRun);
        } else if (sit == 2) {
            if (mem_f32(blk(AI_DIST)) < mem_f32(blk(AI_BODY_DIST))) {
                ai_press(btn::B);
                ai_hold(btn::B);
            }
        } else if (sit != 10) {
            ai_set_mode(ai_mode::Think);
        }
        return;
    }
    default:
        return;
    }
}

// The last steps of modes 82-85 and 96-99: 5 the grapple (57); 6 the run; 7 waits it out, back to step 4 standing.
static void ai_ground_approach_tail() {
    s32 sit = ai_sit_self();
    switch (ai_step()) {
    case 5:
        if (sit != 57)
            ai_set_mode(ai_mode::Think);
        return;
    case 6:
        if (sit == 1 || sit == 2)
            ai_hold(btn::CDown);
        else if (sit == 42)
            ai_next_step();
        else
            ai_set_mode(ai_mode::Think);
        return;
    case 7:
        if (sit == 1)
            mem_w32(blk(AI_STEP), 4);
        else if (sit != 2 && sit != 42)
            ai_set_mode(ai_mode::Think);
        return;
    default:
        return;
    }
}

// N64 0x80107E4C: modes 82-85, approach a downed opponent (15).
// - Sitting (action_flags 0x10): struck first by mode 22.
// - Otherwise C-left turns it face up for 82 / 84, face down for 83 / 85, then by the angle to its facing:
//   - 82, 85: A within 796, a run past 1764, else around behind its facing;
//   - 83, 84: A past 1252, a run under 284, else around ahead of it.
// - So 82 and 83 go to its head, 84 and 85 to its legs. 16 frames against a wall force the A.
void ai_mode_82_approach_downed_opponent_and_act() {
    const Wrestler *o = g_ai_opp;
    s32 mode = mem_s32(blk(AI_MODE));
    switch (ai_step()) {
    case 0:
        mem_w32(blk(AI_MODE_TIMER), 0);
        mem_w16(blk(AI_RETURN_MODE), 0);
        if (ai_sit_opp() != 15) {
            ai_set_mode(ai_mode::Think);
        } else if (o->action_flags & action_flags::Sitting) {
            mem_w16(blk(AI_RETURN_MODE), (u16)mode);
            ai_set_mode(ai_mode::StrikeDownedOpponent);
        } else {
            ai_next_step();
        }
        return;
    case 1: {
        bool c_left = o->pose_flags & pose_flags::FaceDown;
        if (mode == ai_mode::ApproachDownedOpponentAndActVariant2 || mode == ai_mode::ApproachDownedOpponentAndActVariant4)
            c_left = !c_left;
        else if (mode != ai_mode::ApproachDownedOpponentAndActVariant1 && mode != ai_mode::ApproachDownedOpponentAndActVariant3)
            return;
        if (c_left) {
            ai_hold(btn::CLeft);
            mem_w32(blk(AI_STEP), 2);
        } else {
            mem_w32(blk(AI_STEP), 4);
        }
        return;
    }
    case 2:
        ai_ground_c_left_step1();
        return;
    case 3:
        ai_ground_c_left_step2();
        return;
    case 4: {
        if (ai_sit_opp() != 15) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (g_ai_self->wall_dirs) {
            s32 timer = mem_s32(blk(AI_MODE_TIMER)) + 1;
            mem_w32(blk(AI_MODE_TIMER), (u32)timer);
            if (timer >= 16) {
                ai_hold(btn::A);
                ai_next_step();
                return;
            }
        }
        s32 facing_gap = abs_i(angle_diff(mem_s32(blk(AI_ANGLE)), o->facing));
        if (mode == ai_mode::ApproachDownedOpponentAndActVariant1 || mode == ai_mode::ApproachDownedOpponentAndActVariant4) {
            if (facing_gap < 796) {
                ai_hold(btn::A);
                ai_next_step();
            } else if (facing_gap >= 1764) {
                ai_hold(btn::CDown);
                mem_w32(blk(AI_STEP), 6);
            } else {
                ai_hold(dir8_buttons(angle_dir8(o->facing) ^ 4));
            }
        } else if (mode == ai_mode::ApproachDownedOpponentAndActVariant2 || mode == ai_mode::ApproachDownedOpponentAndActVariant3) {
            if (facing_gap >= 1252) {
                ai_hold(btn::A);
                ai_next_step();
            } else if (facing_gap < 284) {
                ai_hold(btn::CDown);
                mem_w32(blk(AI_STEP), 6);
            } else {
                ai_hold(dir8_buttons(angle_dir8(o->facing)));
            }
        }
        return;
    }
    default:
        ai_ground_approach_tail();
        return;
    }
}

// N64 0x80109244: modes 96-99, as 82-85 with the opponent set up first (mode 20) and held so.
// - Step 0: C-left by the mode and face up or down.
// - 96, 99: A within 739, a run past 1764.
// - 97, 98: A past 1309, a run under 284.
void ai_mode_96_approach_downed_opponent_by_angle() {
    const Wrestler *o = g_ai_opp;
    s32 mode = mem_s32(blk(AI_MODE));
    switch (ai_step()) {
    case 0: {
        mem_w32(blk(AI_MODE_TIMER), 0);
        mem_w16(blk(AI_RETURN_MODE), 0);
        if (ai_sit_opp() != 15) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        bool first = mode == ai_mode::ApproachDownedOpponentByAngleVariant1 || mode == ai_mode::ApproachDownedOpponentByAngleVariant3;
        bool second = mode == ai_mode::ApproachDownedOpponentByAngleVariant2 || mode == ai_mode::ApproachDownedOpponentByAngleVariant4;
        if ((first && (o->pose_flags & pose_flags::FaceDown)) || (second && !(o->pose_flags & pose_flags::FaceDown))) {
            ai_hold(btn::CLeft);
            ai_next_step();
        } else {
            mem_w32(blk(AI_STEP), 3);
        }
        return;
    }
    case 1:
        ai_ground_c_left_step1();
        return;
    case 2:
        ai_ground_c_left_step2();
        return;
    case 3:
        if (!(o->action_flags & action_flags::Down)) {
            ai_set_mode(ai_mode::Think);
        } else if (o->action_flags & action_flags::Sitting) {
            ai_next_step();
        } else {
            mem_w16(blk(AI_RETURN_MODE), (u16)mode);
            ai_set_mode(ai_mode::PickUpDownedOpponent);
        }
        return;
    case 4: {
        if ((o->action_flags & (action_flags::Down | action_flags::Sitting)) != (action_flags::Down | action_flags::Sitting)) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (g_ai_self->wall_dirs) {
            s32 timer = mem_s32(blk(AI_MODE_TIMER)) + 1;
            mem_w32(blk(AI_MODE_TIMER), (u32)timer);
            if (timer >= 16) {
                ai_hold(btn::A);
                ai_next_step();
                return;
            }
        }
        s32 facing_gap = abs_i(angle_diff(mem_s32(blk(AI_ANGLE)), o->facing));
        if (mode == ai_mode::ApproachDownedOpponentByAngleVariant1 || mode == ai_mode::ApproachDownedOpponentByAngleVariant4) {
            if (facing_gap < 739) {
                ai_hold(btn::A);
                ai_next_step();
            } else if (facing_gap >= 1764) {
                ai_hold(btn::CDown);
                mem_w32(blk(AI_STEP), 6);
            } else {
                ai_hold(dir8_buttons(angle_dir8(o->facing) ^ 4));
            }
        } else if (mode == ai_mode::ApproachDownedOpponentByAngleVariant2 || mode == ai_mode::ApproachDownedOpponentByAngleVariant3) {
            if (facing_gap >= 1309) {
                ai_hold(btn::A);
                ai_next_step();
            } else if (facing_gap < 284) {
                ai_hold(btn::CDown);
                mem_w32(blk(AI_STEP), 6);
            } else {
                ai_hold(dir8_buttons(angle_dir8(o->facing)));
            }
        }
        return;
    }
    default:
        ai_ground_approach_tail();
        return;
    }
}

// N64 0x80106438: modes 63 / 64, an opponent on the floor (not 48).
// - Step 0: lines up with it along its side to within 50.
// - Step 1: more than 100 past the middle, away from the opponent's side, walks toward that side.
// - Then C-down across and A (63) or the stick up (64) on the rebound.
// - Steps 5 / 6 (stick up at the dive, 26) are never set.
void ai_mode_63_walk_to_edge_and_dive() {
    const Wrestler *o = g_ai_opp;
    Vec3 self_pos = ai_self_point(), opp_pos = ai_opp_point();
    s32 zone = mem_s16(blk(AI_ZONE_OPP));
    switch (ai_step()) {
    case 0: {
        if (!(o->location & location::OnFloor) || ai_sit_opp() == 48) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (zone < 0 || zone > 3)
            return;
        bool x_axis = zone == ring_side::Far || zone == ring_side::Near;
        f32 offset = x_axis ? self_pos.x - opp_pos.x : self_pos.z - opp_pos.z;
        if (50.0 <= (f64)offset)
            ai_hold(x_axis ? btn::DLeft : btn::DDown);
        if ((f64)offset <= -50.0)
            ai_hold(x_axis ? btn::DRight : btn::DUp);
        if ((f64)absf(offset) < 50.0)
            ai_next_step();
        return;
    }
    case 1:
        if (!(o->location & location::OnFloor) || ai_sit_opp() == 48) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (zone == ring_side::Far && (f64)self_pos.z < -100.0)
            ai_hold(btn::DUp);
        else if (zone == ring_side::Right && (f64)self_pos.x < -100.0)
            ai_hold(btn::DRight);
        else if (zone == ring_side::Near && 100.0 < (f64)self_pos.z)
            ai_hold(btn::DDown);
        else if (zone == ring_side::Left && 100.0 < (f64)self_pos.x)
            ai_hold(btn::DLeft);
        else if (zone >= 0 && zone <= 3)
            ai_next_step();
        return;
    case 2: {
        s32 mode = mem_s32(blk(AI_MODE));
        ai_hold(mem_u16(A_SIDE_IN_DPAD + 2u * (u32)zone) | btn::CDown);
        if (mode == ai_mode::WalkToEdgeAndDive) {
            mem_w16(blk(AI_PENDING), btn::A);
            mem_w8(blk(AI_STICK_PENDING), 0);
        }
        if (mode == ai_mode::WalkToEdgeAndDiveAlternate) {
            mem_w16(blk(AI_PENDING), 0);
            mem_w8(blk(AI_STICK_PENDING), 80);
        }
        ai_next_step();
        return;
    }
    case 3: {
        s32 sit = ai_sit_self();
        if (sit == 4)
            ai_next_step();
        else if (sit != 2)
            ai_set_mode(ai_mode::Think);
        return;
    }
    case 4: {
        s32 sit = ai_sit_self();
        if (sit == 4 || (sit == 2 && (o->location & location::OnFloor) && ai_sit_opp() != 48)) {
            ai_hold(mem_u16(blk(AI_PENDING)));
            mem_w8(blk(AI_STICK_Y), mem_u8(blk(AI_STICK_PENDING)));
        } else if (sit == 2) {
            ai_press(btn::DPad);
        } else if (sit != 26) {
            ai_set_mode(ai_mode::Think);
        }
        return;
    }
    case 5: {
        s32 sit = ai_sit_self();
        if (sit == 26) {
            mem_w8(blk(AI_STICK_X), 0);
            mem_w8(blk(AI_STICK_Y), 80);
        } else if (sit != 43) {
            ai_set_mode(ai_mode::Think);
        }
        return;
    }
    case 6:
        if (ai_sit_self() != 26)
            ai_set_mode(ai_mode::Think);
        return;
    default:
        return;
    }
}

// Step 0 of modes 4 / 5 and 13 / 14: the ring side the CPU is on, seen from the opponent. With the opponent
// under 170 from it: 15 frames walking clear by the table `words`, or by its second half when the opponent is under 170
// from the next side (table `sides`) too; 45 frames by the facing side's entry when a wall already stops the CPU that
// way (+0x98). Otherwise on to the line-up, step 2.
static void ai_line_up_side(u32 words, u32 sides) {
    Vec3 self_pos = ai_self_point(), opp_pos = ai_opp_point();
    s32 side = angle_to_side(angle_to(&opp_pos, &self_pos));
    mem_w32(blk(AI_MODE_VALUE), (u32)side);
    if ((f64)ai_side_distance(side, &opp_pos) <= 170.0) {
        mem_w32(blk(AI_MODE_TIMER), 15);
        u32 entry_addr = words + 2u * (u32)side;
        if ((f64)ai_side_distance(mem_s32(sides + 4u * (u32)side), &opp_pos) <= 170.0)
            entry_addr += 8;
        u16 dpad = mem_u16(entry_addr);
        mem_w16(blk(AI_PENDING), dpad);
        if (dpad & g_ai_self->wall_dirs) {
            mem_w32(blk(AI_MODE_TIMER), 45);
            mem_w16(blk(AI_PENDING), mem_u16(words + 2u * (u32)(side ^ 2)));
        }
        mem_w32(blk(AI_STEP), 1);
    } else {
        mem_w32(blk(AI_MODE_TIMER), 0);
        mem_w32(blk(AI_STEP), 2);
    }
}

// Step 1 of the same: walks clear for the timer, then chooses again.
static void ai_line_up_walk_clear() {
    if (ai_sit_self() != 1) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    s32 timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
    mem_w32(blk(AI_MODE_TIMER), (u32)timer);
    if (timer <= 0)
        mem_w32(blk(AI_STEP), 0);
    else
        ai_hold(mem_u16(blk(AI_PENDING)));
}

// Step 2 of the same: the d-pad along the side to the opponent.
static void ai_line_up_choose() {
    if (ai_sit_self() != 1) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    Vec3 self_pos = ai_self_point(), opp_pos = ai_opp_point();
    s32 side = mem_s32(blk(AI_MODE_VALUE));
    if (side == ring_side::Right || side == ring_side::Left)
        mem_w16(blk(AI_PENDING), opp_pos.z < self_pos.z ? btn::DDown : btn::DUp);
    else if (side == ring_side::Far || side == ring_side::Near)
        mem_w16(blk(AI_PENDING), opp_pos.x < self_pos.x ? btn::DLeft : btn::DRight);
    ai_next_step();
}

// The distance along the side to the opponent, for step 3.
static f32 ai_line_up_offset() {
    Vec3 self_pos = ai_self_point(), opp_pos = ai_opp_point();
    s32 side = mem_s32(blk(AI_MODE_VALUE));
    return (side == ring_side::Far || side == ring_side::Near) ? absf(self_pos.x - opp_pos.x)
                                                               : absf(self_pos.z - opp_pos.z);
}

// N64 0x800FDEB8: modes 4 / 5, needs attrs +0x38 0x1800000 and an opponent not down.
// - Lines up across it on a ring side, to within 15.
// - By which way it faces 4 or 5 goes on (else mode 100, coming back).
// - C-down at the side, off the ropes.
// - L at a striker within 170.
// - Then A within 130, or at a target with action_flags 0x03 a roll of R, L or running on.
void ai_mode_4_line_up_and_run_in() {
    switch (ai_step()) {
    case 0:
        if (!(mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x1800000) || ai_sit_opp() == 15) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        ai_line_up_side(0x80145C54, 0x80145C64);
        return;
    case 1:
        ai_line_up_walk_clear();
        return;
    case 2:
        ai_line_up_choose();
        return;
    case 3:
        if (ai_sit_self() != 1) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (!((f64)ai_line_up_offset() < 15.0))
            ai_hold(mem_u16(blk(AI_PENDING)));
        else
            ai_next_step();
        return;
    case 4: {
        if (ai_sit_opp() == 15) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        mem_w16(blk(AI_RETURN_MODE), 0);
        s32 want = ai_faced_by(g_ai_self, g_ai_opp) ? ai_mode::LineUpAndRunIn : ai_mode::LineUpAndRunInAlternate;
        if (mem_s32(blk(AI_MODE)) != want) {
            mem_w16(blk(AI_RETURN_MODE), (u16)mem_s32(blk(AI_MODE)));
            ai_set_mode(ai_mode::SpinDazedOpponent);
            return;
        }
        ai_hold(mem_u16(A_SIDE_DPAD + 2u * (u32)mem_s32(blk(AI_MODE_VALUE))) | btn::CDown);
        ai_next_step();
        return;
    }
    case 5: {
        s32 sit = ai_sit_self();
        if (sit == 4)
            ai_next_step();
        else if (sit != 2)
            ai_set_mode(ai_mode::Think);
        return;
    }
    case 6: {
        s32 sit = ai_sit_self();
        if (sit == 2)
            ai_next_step();
        else if (sit != 4)
            ai_set_mode(ai_mode::Think);
        return;
    }
    case 7: {
        s32 sit = ai_sit_self();
        if (sit == 4) {
            ai_set_mode(ai_mode::StopRun);
            return;
        }
        if (sit == 5 || sit == 11)
            return;
        if (sit != 2) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (g_ai_self->state_step != 2)
            return;
        if ((f64)mem_f32(blk(AI_DIST_P)) < 170.0 && chance_check(mem_s32(blk(AI_SKILL)))) {
            s32 opp_sit = ai_sit_opp();
            if (opp_sit == 8 || opp_sit == 11) {
                ai_hold(btn::L);
                return;
            }
        }
        if (!((f64)mem_f32(blk(AI_DIST)) < 130.0))
            return;
        if (!(g_ai_opp->action_flags & 3) && ai_sit_opp() != 15) {
            ai_hold(btn::A);
            return;
        }
        if (chance_check(mem_s32(blk(AI_SKILL)))) {
            s32 roll = rand_pool_next();
            if (roll < 200) {
                ai_hold(btn::R);
                return;
            }
            if (roll < 600) {
                ai_hold(btn::L);
                return;
            }
        }
        ai_set_mode(ai_mode::StopRun);
        return;
    }
    default:
        return;
    }
}

// N64 0x800FF5CC: modes 13 / 14, as 4 / 5 with a strike: from the line-up C-down and B (13) or A + B (14) within its
// list reach + 25; at a target with action_flags 0x05 a roll of R, L or running on.
void ai_mode_13_line_up_and_run_in_strike() {
    switch (ai_step()) {
    case 0:
        mem_w32(blk(AI_MODE_DIST), 0);
        ai_line_up_side(0x80145D14, 0x80145D24);
        return;
    case 1:
        ai_line_up_walk_clear();
        return;
    case 2:
        ai_line_up_choose();
        return;
    case 3:
        if (ai_sit_self() != 1) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (!((f64)ai_line_up_offset() < 15.0)) {
            ai_hold(mem_u16(blk(AI_PENDING)));
        } else {
            bool is_mode_13 = mem_s32(blk(AI_MODE)) == ai_mode::LineUpAndRunInWithStrike;
            ai_hold(mem_u16(A_SIDE_DPAD + 2u * (u32)mem_s32(blk(AI_MODE_VALUE))) | btn::CDown);
            mem_w16(blk(AI_PENDING), is_mode_13 ? btn::B : btn::A | btn::B);
            mem_wf32(blk(AI_MODE_DIST), mem_f32(mem_u32(blk(AI_REACHES)) + (is_mode_13 ? 0x28 : 0x30)));
            ai_next_step();
        }
        return;
    case 4: {
        s32 sit = ai_sit_self();
        if (sit == 4)
            ai_next_step();
        else if (sit != 2)
            ai_set_mode(ai_mode::Think);
        return;
    }
    case 5: {
        s32 sit = ai_sit_self();
        if (sit == 2)
            ai_next_step();
        else if (sit != 4)
            ai_set_mode(ai_mode::Think);
        return;
    }
    case 6: {
        s32 sit = ai_sit_self();
        if (sit == 4) {
            ai_set_mode(ai_mode::StopRun);
            return;
        }
        if (sit == 5 || sit == 8)
            return;
        if (sit != 2) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (g_ai_self->state_step != 2)
            return;
        if ((f64)mem_f32(blk(AI_DIST_P)) < 170.0 && chance_check(mem_s32(blk(AI_SKILL)))) {
            s32 opp_sit = ai_sit_opp();
            if (opp_sit == 8 || opp_sit == 11) {
                ai_hold(btn::L);
                return;
            }
        }
        if (!((f64)mem_f32(blk(AI_DIST)) < (f64)mem_f32(blk(AI_MODE_DIST)) + 25.0))
            return;
        if (!(g_ai_opp->action_flags & (action_flags::Busy | action_flags::Aerial))) {
            ai_hold(mem_u16(blk(AI_PENDING)));
            return;
        }
        if (chance_check(mem_s32(blk(AI_SKILL)))) {
            s32 roll = rand_pool_next();
            if (roll < 200) {
                ai_hold(btn::R);
                return;
            }
            if (roll < 600) {
                ai_hold(btn::L);
                return;
            }
        }
        ai_set_mode(ai_mode::StopRun);
        return;
    }
    default:
        return;
    }
}

// N64 0x8010A94C: in a tag match without rule 0x40, the opponent in its own corner's quarter (0 for team 0x02, else 2)
// and both partners on the apron.
s32 ai_tag_side_check() {
    if (!(g_match_type & match_type::Tag) || (g_match_rules & match_rules::NoTag))
        return 0;
    if (mem_u16(blk(AI_QUAD_OPP)) != ((g_ai_opp->slot & 2) ? 0 : 2))
        return 0;
    const Wrestler *partner = &g_wrestlers[(mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 856u];
    const Wrestler *opp_partner = &g_wrestlers[(mem_u32(A_AI_OPP_PARTNER) - A_WRESTLERS) / 856u];
    return (partner->location & opp_partner->location & location::OnApron) != 0;
}

// N64 0x8010A474: mode 110, before a move at a downed opponent (the return mode): whether to drag it to the middle
// first.
// - Yes for mode 8 at a tag side, and for moves with moveset 0x200 at a tag side or 60 out.
// - No within 60 of the middle, or nearer it than the CPU.
// - Yes for move 2843.
// - Else (rule 2, level 2+, plenty of down time) a chance by the move.
// - Drags by C-left with the d-pad out, away from the opponent's side, till it is within 60 of the middle.
void ai_mode_110_c_left_turn() {
    const Wrestler *w = g_ai_self;
    s32 return_mode = mem_s16(blk(AI_RETURN_MODE));
    auto drag_way = [] {
        Vec3 opp_point = ai_opp_point();
        return dir8_buttons(angle_dir8(angle_add(vec_xz_angle(opp_point.x, opp_point.z), 2048)));
    };
    auto table_move = [&]() -> s32 {
        for (s32 i = 0; i < 12; i++) {
            u32 entry = 0x80145F38 + 4u * (u32)i;
            if (mem_s16(entry + 2) == return_mode)
                return mem_s16(entry);
        }
        return -1;
    };
    switch (ai_step()) {
    case 0: {
        if (!(mem_u16(blk(AI_WHERE)) & 1)) {
            ai_set_mode(return_mode);
            return;
        }
        Vec3 self_point = ai_self_point(), opp_point = ai_opp_point();
        f32 self_dist = vec2_len(self_point.x, self_point.z);
        f32 opp_dist = vec2_len(opp_point.x, opp_point.z);
        if (return_mode == 8 && ai_tag_side_check()) {
            ai_next_step();
            return;
        }
        s32 move_id = table_move();
        if (move_id != -1 && (mem_u32(mem_u32(blk(AI_MOVESET)) + 36u * (u32)move_id + 0x20) & 0x200) && (ai_tag_side_check() || 60.0 < (f64)opp_dist)) {
            ai_next_step();
            return;
        }
        if ((f64)opp_dist < 60.0 || opp_dist < self_dist) {
            ai_set_mode(return_mode);
            return;
        }
        if (return_mode == ai_mode::ApproachDownedOpponentAndActVariant1) {
            s16 anim = mem_s16(A_MOVE_ANIMS + 1096u * (u32)w->slot + 2u * 236u);
            if (mem_s16(A_MOVE_ANIM_BASES + 2u * (u32)(s32)anim) == 2843) {
                ai_next_step();
                return;
            }
        }
        if (!(mem_u16(blk(AI_WHERE)) & 1) || !(g_match_rules & match_rules::RopeBreak) || mem_s32(blk(AI_LEVEL)) < cpu_level::Normal) {
            ai_set_mode(return_mode);
            return;
        }
        s32 odds = 0;
        if (mem_s16(blk(AI_OPP_DOWN)) >= 31) {
            if (return_mode == ai_mode::GoPinDownedOpponent) {
                odds = mem_u8(A_AI_FINISH_PLAN + (u32)w->slot) ? 300 : 150;
            } else if (move_id != -1 && (mem_u32(mem_u32(blk(AI_MOVESET)) + 36u * (u32)move_id + 0x20) & 0x1E00)) {
                if (mem_u8(A_AI_FINISH_PLAN + (u32)w->slot))
                    odds = mem_s32(A_AI_FINISHER + 4u * (u32)w->slot) == move_id ? 1000 : 150;
                else
                    odds = (mem_s8(A_AI_TRAIT_30) == down_list::ListB || mem_s8(A_AI_TRAIT_31) == down_list::ListB) ? 200 : 50;
            }
        }
        if (chance_check(odds))
            ai_next_step();
        else
            ai_set_mode(return_mode);
        return;
    }
    case 1:
        if (ai_sit_self() != 1) {
            ai_set_mode(return_mode);
            return;
        }
        ai_hold(btn::CLeft);
        ai_hold(mem_u16(blk(AI_HELD)) | drag_way());
        ai_next_step();
        return;
    case 2: {
        if (ai_sit_self() != 57) {
            ai_set_mode(return_mode);
            return;
        }
        Vec3 opp_point = ai_opp_point();
        if ((f64)vec2_len(opp_point.x, opp_point.z) < 60.0) {
            ai_next_step();
            return;
        }
        ai_hold(btn::CLeft);
        ai_hold(mem_u16(blk(AI_HELD)) | drag_way());
        return;
    }
    case 3: {
        s32 sit = ai_sit_self();
        if (sit != 47 && sit != 57)
            ai_set_mode(return_mode);
        return;
    }
    default:
        return;
    }
}

// The ladder (g_objects[6], 0x8016B248): holder at +0x08, x at +0x44, z at +0x4C.
static s32 ai_ladder_holder() { return mem_s32(A_OBJECT6 + 8); }
static f32 ai_ladder_x() { return mem_f32(A_OBJECT6 + 0x44); }
static f32 ai_ladder_z() { return mem_f32(A_OBJECT6 + 0x4C); }

// The d-pad toward a point dx, dz away, axis by axis past 70.
static void ai_hold_toward(f32 dx, f32 dz) {
    if (70.0 < (f64)absf(dx))
        ai_hold(mem_u16(blk(AI_HELD)) | (dx < 0.0f ? btn::DLeft : btn::DRight));
    if (70.0 < (f64)absf(dz))
        ai_hold(mem_u16(blk(AI_HELD)) | (dz < 0.0f ? btn::DDown : btn::DUp));
}

// N64 0x8010C58C: mode 133, a free ladder: walks to it (C-up over walls) and, in its place within 100, C-left to take
// it.
// - A downed target near the walk (+0x68) stops it.
// - With 40 or fewer frames spent leaping over a downed wrestler (states 0x9E / 0x9F, counted at +0xA0) it holds 4
//   once, then gives up.
// - Past 40 it walks to the opponent (sit 15), R, and holds R through the pick-up (state 0x38,
//   PickUpDownedOpponentAttacker).
void ai_mode_133_head_for_ladder() {
    const Wrestler *w = g_ai_self;
    u16 place = location::OnFloor;
    if (0.0 < (f64)arena_area_lookup(ai_ladder_x(), ai_ladder_z(), nullptr)) {
        place = 280.0 < (f64)absf(ai_ladder_z()) ? location::Place40 : location::InRing;
    }
    switch (ai_step()) {
    case 0:
        mem_w32(blk(AI_MODE_VALUE), 0);
        mem_w32(blk(AI_MODE_DIST), 0);
        [[fallthrough]];
    case 1: {
        s32 sit = ai_sit_self();
        if ((sit != 1 && sit != 42 && sit != 48 && sit != 49) || ai_ladder_holder() != -1) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if ((u32)(w->state - 158) < 2)
            mem_wf32(blk(AI_MODE_DIST), mem_f32(blk(AI_MODE_DIST)) + 1.0f);
        f32 dx = ai_ladder_x() - w->point_120.x;
        f32 dz = ai_ladder_z() - w->point_120.z;
        if ((f64)vec2_len(dx, dz) < 100.0 && (w->location & place)) {
            ai_next_step();
            return;
        }
        ai_hold_toward(dx, dz);
        ai_press(btn::CUp);
        u32 touched = (u32)w->bumped_slot;
        if (touched < 100) {
            if (!(g_wrestlers[touched].action_flags & (action_flags::Down | action_flags::Sitting)) || mem_s32(blk(AI_MODE_VALUE))) {
                ai_set_mode(ai_mode::Think);
                return;
            }
            if (mem_f32(blk(AI_MODE_DIST)) <= 40.0f) {
                ai_hold(mem_u16(blk(AI_HELD)) | btn::CDown);
                mem_w32(blk(AI_MODE_VALUE), 1);
            } else {
                mem_w32(blk(AI_STEP), 3);
            }
        }
        return;
    }
    case 2:
        if (ai_sit_self() != 1 || ai_ladder_holder() != -1) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        ai_press(btn::CLeft);
        ai_hold(btn::CLeft);
        if (chance_check(500))
            ai_set_mode(ai_mode::Think);
        return;
    case 3:
        if (ai_sit_opp() != 15) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (mem_f32(blk(AI_BODY_DIST)) >= mem_f32(blk(AI_DIST)))
            ai_next_step();
        else
            ai_hold(ai_dir8_to_target());
        return;
    case 4:
        ai_hold(btn::R);
        ai_next_step();
        return;
    case 5:
        if (w->state != state::PickUpDownedOpponentAttacker) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (w->state_step < 4)
            ai_hold(btn::R);
        return;
    default:
        ai_set_mode(ai_mode::Think);
        return;
    }
}

// N64 0x8010D93C: mode 139, a free ladder: 60 frames walking clear of it, then C-down with a grapple move's button in
// reach; or straight to it within 120, mode 9.
void ai_mode_139_go_for_free_ladder() {
    const Wrestler *w = g_ai_self;
    f32 dx = ai_ladder_x() - w->point_120.x;
    f32 dz = ai_ladder_z() - w->point_120.z;
    auto check_hit = [&]() {
        u32 touched = (u32)w->bumped_slot;
        if (touched >= 100)
            return;
        if (!(g_wrestlers[touched].action_flags & (action_flags::Down | action_flags::Sitting)))
            ai_set_mode(ai_mode::Think);
        else
            ai_hold(mem_u16(blk(AI_HELD)) | btn::CDown);
    };
    switch (ai_step()) {
    case 0: {
        bool walk = !((f64)vec2_len(dx, dz) < 200.0);
        if (!walk)
            walk = chance_check((s32)(mem_f32(0x80145F94 + 4u * (u32)mem_s32(blk(AI_LEVEL))) * 10.0f)) != 0;
        mem_w32(blk(AI_MODE_VALUE), walk);
        mem_w32(blk(AI_STEP), walk ? 2 : 1);
        s32 move_index;
        u16 buttons = ai_pick_strike_move(2, 2, &move_index);
        mem_w16(blk(AI_PENDING), buttons);
        mem_w32(blk(AI_MODE_TIMER), 60);
        mem_w32(blk(AI_MODE_DIST), mem_u32(mem_u32(blk(AI_REACHES)) + 8u * (u32)move_index));
        return;
    }
    case 1: {
        s32 sit = ai_sit_self();
        if ((sit != 1 && sit != 48 && sit != 49) || ai_ladder_holder() != -1) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if ((f64)vec2_len(dx, dz) < 120.0) {
            ai_set_mode(ai_mode::StrikeThenFollowUp);
            return;
        }
        ai_hold_toward(dx, dz);
        check_hit();
        return;
    }
    case 2: {
        s32 timer = mem_s32(blk(AI_MODE_TIMER)) - 1;
        mem_w32(blk(AI_MODE_TIMER), (u32)timer);
        if (timer < 0) {
            ai_hold(btn::CDown);
            mem_w32(blk(AI_STEP), 3);
            return;
        }
        if (ai_sit_self() != 1 || ai_ladder_holder() != -1) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (200.0f < vec2_len(dx, dz)) {
            ai_hold(btn::CDown);
            ai_next_step();
            return;
        }
        ai_hold(mem_u16(blk(AI_HELD)) | (w->point_120.x < 0.0f ? btn::DLeft : btn::DRight));
        ai_hold(mem_u16(blk(AI_HELD)) | (w->point_120.z < 0.0f ? btn::DDown : btn::DUp));
        check_hit();
        return;
    }
    case 3: {
        s32 sit = ai_sit_self();
        if (sit == 4) {
            ai_set_mode(ai_mode::StopRun);
        } else if (sit == 2) {
            if (w->state_step != 2)
                return;
            s32 opp_sit = ai_sit_opp();
            if ((f64)mem_f32(blk(AI_DIST_P)) < 170.0 && chance_check(mem_s32(blk(AI_SKILL))) && (opp_sit == 8 || opp_sit == 11)) {
                ai_hold(btn::L);
            } else {
                ai_hold(mem_u16(blk(AI_PENDING)));
                ai_press(mem_u16(blk(AI_PENDING)));
            }
        } else if (sit != 5 && sit != 8) {
            ai_set_mode(ai_mode::Think);
        }
        return;
    }
    default:
        ai_set_mode(ai_mode::Think);
        return;
    }
}

// The offset from the CPU to 100 out along face `i` of the ladder (object_contact_faces, scratch at 0x807FFE00).
static void ai_ladder_face_delta(s32 i, f32 *dx, f32 *dz) {
    object_contact_faces(6, A_QUAD_SCRATCH);
    u32 rec = A_QUAD_SCRATCH + 48u * (u32)i;
    const Wrestler *w = g_ai_self;
    *dx = (f32)((f64)ai_ladder_x() + (f64)mem_f32(rec + 0x18) * 100.0 - (f64)w->point_120.x);
    *dz = (f32)((f64)ai_ladder_z() + (f64)mem_f32(rec + 0x20) * 100.0 - (f64)w->point_120.z);
}

// N64 0x8010CC0C: mode 135, a standing ladder (g_objects[6] flags 0x100): walks to it and climbs.
// - Step 1: to between 140 and 150 from it.
// - Steps 2-3: to 100 out along the nearer of its two faces (to within 20).
// - Step 4: d-pad toward it + C-up (30 frames).
// - A wrestler touched on the way (+0x68, action_flags & 0x18): C-down while +0xA0 (frames spent in 0x9E / 0x9F,
//   leaping over a downed wrestler) <= 40.
// - Else step 5: walk at the opponent (situation 15) and hold R, kept while in 0x38 PickUpDownedOpponentAttacker
//   (step < 4).
void ai_mode_135_ladder_match_climb() {
    if (!(mem_u16(A_OBJECT6 + 0x20) & 0x100)) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    const Wrestler *w = g_ai_self;
    auto count_runs = [&] {
        if ((u32)(w->state - 158) < 2)
            mem_wf32(blk(AI_MODE_DIST), mem_f32(blk(AI_MODE_DIST)) + 1.0f);
    };
    auto toward = [&](f32 dx, f32 dz) {
        if (5.0f < absf(dx))
            ai_hold(mem_u16(blk(AI_HELD)) | (dx < 0.0f ? btn::DLeft : btn::DRight));
        if (5.0f < absf(dz))
            ai_hold(mem_u16(blk(AI_HELD)) | (dz < 0.0f ? btn::DDown : btn::DUp));
    };
    switch (ai_step()) {
    case 0:
        mem_w32(blk(AI_MODE_DIST), 0);
        ai_next_step();
        [[fallthrough]];
    case 1: {
        s32 sit = ai_sit_self();
        if (sit != 1 && sit != 42) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        count_runs();
        f32 dx = ai_ladder_x() - w->point_120.x;
        f32 dz = ai_ladder_z() - w->point_120.z;
        f32 dist = vec2_len(dx, dz);
        if (150.0 < (f64)dist) {
            toward(dx, dz);
        } else if ((f64)dist < 140.0) {
            toward(-dx, -dz);
        } else {
            ai_next_step();
            return;
        }
        u32 touched = (u32)w->bumped_slot;
        if (touched >= 100)
            return;
        if (!(g_wrestlers[touched].action_flags & (action_flags::Down | action_flags::Sitting))) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (mem_f32(blk(AI_MODE_DIST)) <= 40.0f)
            ai_hold(mem_u16(blk(AI_HELD)) | btn::CDown);
        else
            mem_w32(blk(AI_STEP), 5);
        return;
    }
    case 2: {
        f32 dx, dz;
        ai_ladder_face_delta(0, &dx, &dz);
        f32 first = vec2_len(dx, dz);
        ai_ladder_face_delta(1, &dx, &dz);
        f32 second = vec2_len(dx, dz);
        mem_w32(blk(AI_MODE_VALUE), first >= second);
        mem_w32(blk(AI_MODE_DIST), 0);
        ai_next_step();
    }
        [[fallthrough]];
    case 3: {
        s32 sit = ai_sit_self();
        if (sit <= 0 || (sit >= 3 && sit != 42)) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        count_runs();
        if (mem_s32(blk(AI_MODE_VALUE)) >= 2) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        f32 dx, dz;
        ai_ladder_face_delta(mem_s32(blk(AI_MODE_VALUE)), &dx, &dz);
        if (vec2_len(dx, dz) < 20.0f) {
            mem_w32(blk(AI_MODE_DIST), 0);
            mem_w32(blk(AI_MODE_VALUE), 0);
            ai_next_step();
            return;
        }
        toward(dx, dz);
        u32 touched = (u32)w->bumped_slot;
        if (touched >= 100)
            return;
        if (!(g_wrestlers[touched].action_flags & (action_flags::Down | action_flags::Sitting))) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (mem_f32(blk(AI_MODE_DIST)) > 40.0f) {
            mem_w32(blk(AI_MODE_VALUE), 0);
            mem_w32(blk(AI_STEP), 5);
        } else {
            ai_hold(mem_u16(blk(AI_HELD)) | btn::CDown);
        }
        return;
    }
    case 4: {
        s32 sit = ai_sit_self();
        if (sit != 1 && sit != 42) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        s32 n = mem_s32(blk(AI_MODE_VALUE)) + 1;
        mem_w32(blk(AI_MODE_VALUE), (u32)n);
        if (n >= 31) {
            mem_w32(blk(AI_STEP), 5);
            mem_w32(blk(AI_MODE_VALUE), 0);
            return;
        }
        count_runs();
        f32 dx = ai_ladder_x() - w->point_120.x;
        f32 dz = ai_ladder_z() - w->point_120.z;
        ai_hold(mem_u16(blk(AI_HELD)) | (dx < 0.0f ? btn::DLeft : btn::DRight));
        ai_hold(mem_u16(blk(AI_HELD)) | (dz < 0.0f ? btn::DDown : btn::DUp));
        u32 touched = (u32)w->bumped_slot;
        if (touched < 100) {
            if (g_wrestlers[touched].action_flags & (action_flags::Down | action_flags::Sitting)) {
                if (mem_f32(blk(AI_MODE_DIST)) > 40.0f) {
                    mem_w32(blk(AI_STEP), 5);
                    mem_w32(blk(AI_MODE_VALUE), 0);
                    return;
                }
                ai_hold(mem_u16(blk(AI_HELD)) | btn::CDown);
            } else {
                ai_set_mode(ai_mode::Think);
            }
        }
        ai_press(btn::CUp);
        return;
    }
    case 5: {
        s32 n = mem_s32(blk(AI_MODE_VALUE)) + 1;
        mem_w32(blk(AI_MODE_VALUE), (u32)n);
        if (n >= 31 || ai_sit_opp() != 15) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (mem_f32(blk(AI_BODY_DIST)) >= mem_f32(blk(AI_DIST)))
            ai_next_step();
        else
            ai_hold(ai_dir8_to_target());
        return;
    }
    case 6:
        ai_hold(btn::R);
        ai_next_step();
        return;
    case 7:
        if (w->state != state::PickUpDownedOpponentAttacker) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (w->state_step < 4)
            ai_hold(btn::R);
        return;
    default:
        ai_set_mode(ai_mode::Think);
        return;
    }
}

// The mode table g_ai_modes (0x80145A10, 145 entries): the modes decompiled so far; any other stops a
// replay, naming the mode.
void ai_mode_run(s32 mode) {
    switch (mode) {
    case ai_mode::GoToLadderAndClimb: ai_mode_135_ladder_match_climb(); return;
    case ai_mode::CLeftTurningAway: ai_mode_110_c_left_turn(); return;
    case ai_mode::HeadForLadder: ai_mode_133_head_for_ladder(); return;
    case ai_mode::GoForFreeLadder: ai_mode_139_go_for_free_ladder(); return;
    case ai_mode::LineUpAndRunIn: ai_mode_4_line_up_and_run_in(); return;
    case ai_mode::LineUpAndRunInAlternate: ai_mode_4_line_up_and_run_in(); return;
    case ai_mode::LineUpAndRunInWithStrike: ai_mode_13_line_up_and_run_in_strike(); return;
    case ai_mode::LineUpAndRunInWithStrikeAlternate: ai_mode_13_line_up_and_run_in_strike(); return;
    case ai_mode::CLeftOrStrikeAtDownedOpponentVariant1: ai_mode_77_c_left_or_strike_at_downed_opponent(); return;
    case ai_mode::CLeftOrStrikeAtDownedOpponentVariant2: ai_mode_77_c_left_or_strike_at_downed_opponent(); return;
    case ai_mode::CLeftOrStrikeAtDownedOpponentVariant3: ai_mode_77_c_left_or_strike_at_downed_opponent(); return;
    case ai_mode::CLeftOrStrikeAtDownedOpponentVariant4: ai_mode_77_c_left_or_strike_at_downed_opponent(); return;
    case ai_mode::CLeftOrStrikeAtDownedOpponentVariant5: ai_mode_77_c_left_or_strike_at_downed_opponent(); return;
    case ai_mode::ApproachDownedOpponentAndActVariant1: ai_mode_82_approach_downed_opponent_and_act(); return;
    case ai_mode::ApproachDownedOpponentAndActVariant2: ai_mode_82_approach_downed_opponent_and_act(); return;
    case ai_mode::ApproachDownedOpponentAndActVariant3: ai_mode_82_approach_downed_opponent_and_act(); return;
    case ai_mode::ApproachDownedOpponentAndActVariant4: ai_mode_82_approach_downed_opponent_and_act(); return;
    case ai_mode::ApproachDownedOpponentByAngleVariant1: ai_mode_96_approach_downed_opponent_by_angle(); return;
    case ai_mode::ApproachDownedOpponentByAngleVariant2: ai_mode_96_approach_downed_opponent_by_angle(); return;
    case ai_mode::ApproachDownedOpponentByAngleVariant3: ai_mode_96_approach_downed_opponent_by_angle(); return;
    case ai_mode::ApproachDownedOpponentByAngleVariant4: ai_mode_96_approach_downed_opponent_by_angle(); return;
    case ai_mode::WalkToEdgeAndDive: ai_mode_63_walk_to_edge_and_dive(); return;
    case ai_mode::WalkToEdgeAndDiveAlternate: ai_mode_63_walk_to_edge_and_dive(); return;
    case ai_mode::DiveAtOpponentOnFloor: ai_mode_37_walk(); return;
    case ai_mode::Lockup: ai_mode_120_lockup(); return;
    case ai_mode::RunToCornerAndClimb: ai_mode_65_run_to_corner_and_climb(); return;
    case ai_mode::RunToCornerAndClimbAlternate: ai_mode_65_run_to_corner_and_climb(); return;
    case ai_mode::RunAtCarriedOpponent: ai_mode_67_vs_carried(); return;
    case ai_mode::WalkToEdgeAndClimbOutVariant1: ai_mode_127_walk_to_edge_and_climb_out(); return;
    case ai_mode::WalkToEdgeAndClimbOutVariant2: ai_mode_127_walk_to_edge_and_climb_out(); return;
    case ai_mode::WalkToEdgeAndClimbOutVariant3: ai_mode_127_walk_to_edge_and_climb_out(); return;
    case ai_mode::RopesAerialAtDownedOpponent: ai_mode_91_walk_to(); return;
    case ai_mode::SideStepAndRun: ai_mode_11_side_step_and_run(); return;
    case ai_mode::SideStepAndRunAlternate: ai_mode_11_side_step_and_run(); return;
    case ai_mode::AfterCrowdWeapon: ai_mode_141_after_crowd_weapon(); return;
    case ai_mode::LeaveRingThroughRopes: ai_mode_36_leave_ring(); return;
    case ai_mode::LockupReact: ai_mode_117_lockup_react(); return;
    case ai_mode::ApronWalkToTag: ai_mode_118_apron_walk_to_tag(); return;
    case ai_mode::LockupWalkToRing: ai_mode_103_walk_around(); return;
    case ai_mode::CLeftAtDownedOpponentVariant1: ai_mode_73_c_left_at_downed_opponent(); return;
    case ai_mode::CLeftAtDownedOpponentVariant2: ai_mode_73_c_left_at_downed_opponent(); return;
    case ai_mode::CLeftAtDownedOpponentVariant3: ai_mode_73_c_left_at_downed_opponent(); return;
    case ai_mode::CLeftAtDownedOpponentVariant4: ai_mode_73_c_left_at_downed_opponent(); return;
    case ai_mode::CatchRunnerVariant1: ai_mode_16_meet_runner(); return;
    case ai_mode::CatchRunnerVariant2: ai_mode_16_meet_runner(); return;
    case ai_mode::CatchRunnerVariant3: ai_mode_16_meet_runner(); return;
    case ai_mode::OnLadderAgainstOpponent: ai_mode_138_ladder_top(); return;
    case ai_mode::DragOrFlipDownedOpponent: ai_mode_134_drag_or_flip(); return;
    case ai_mode::RunInDirection: ai_mode_68_run(); return;
    case ai_mode::LineUpOnLyingOpponent: ai_mode_89_vs_lying(); return;
    case ai_mode::GoOutsideToOpponent: ai_mode_62_go_outside(); return;
    case ai_mode::LButtonAgainstRunner: ai_mode_114_l_vs_runner(); return;
    case ai_mode::WalkToOpponentZoneAxis: ai_mode_87_walk_to_opponent_zone_axis(); return;
    case ai_mode::WalkToPerchedOpponent: ai_mode_57_move_to_corner(); return;
    case ai_mode::RunToPerchedOpponent: ai_mode_57_move_to_corner(); return;
    case ai_mode::RunOffRopes: ai_mode_116_run_ropes(); return;
    case ai_mode::WalkInDirectionVariant1: ai_mode_124_walk_dir(); return;
    case ai_mode::WalkInDirectionVariant2: ai_mode_124_walk_dir(); return;
    case ai_mode::WalkInDirectionVariant3: ai_mode_124_walk_dir(); return;
    case ai_mode::GoToCorner: ai_mode_92_go_to_corner(); return;
    case ai_mode::WalkToEdgeThenCRight: ai_mode_123_walk_to_edge_then_c_right(); return;
    case ai_mode::FetchCrowdWeapon: ai_mode_101_fetch_crowd_weapon(); return;
    case ai_mode::SpecialMove: ai_mode_113_special_move(); return;
    case ai_mode::WalkToTeamCorner: ai_mode_72_walk_to_team_corner(); return;
    case ai_mode::DropOffApron: ai_mode_35_drop_off_apron(); return;
    case ai_mode::RunThenMove: ai_mode_51_running_strike(); return;
    case ai_mode::WalkToPartnerAndTag: ai_mode_61_walk_to_partner(); return;
    case ai_mode::LockupDirectionMove: ai_mode_102_lockup_direction(); return;
    case ai_mode::CageClimbFromRun: ai_mode_121_cage_climb(); return;
    case ai_mode::CageClimbFromRunAlternate: ai_mode_121_cage_climb(); return;
    case ai_mode::PickTargetAndRun: ai_mode_90_run_to(); return;
    case ai_mode::CircleThenBlock: ai_mode_86_circle_then_block(); return;
    case ai_mode::ChaseLastWrestler: ai_mode_144_chase_last(); return;
    case ai_mode::SpinDazedOpponent: ai_mode_100_spin_dazed_opponent(); return;
    case ai_mode::GrappleUnlessPickUpMove: ai_mode_23_grapple(); return;
    case ai_mode::Grapple: ai_mode_23_grapple(); return;
    case ai_mode::ReplyToRunner: ai_mode_95_vs_runner_reply(); return;
    case ai_mode::StrikeFromBehind: ai_mode_136_strike_from_behind(); return;
    case ai_mode::GoPinDownedOpponent: ai_mode_8_go_pin(); return;
    case ai_mode::HoldCaughtKick: ai_mode_69_kick_catch(); return;
    case ai_mode::TagAssist: ai_mode_143_tag_assist(); return;
    case ai_mode::RunAwayFromOpponent: ai_mode_44_run_away(); return;
    case ai_mode::DoNothing27: ai_mode_27_do_nothing(); return;
    case ai_mode::DoNothing28: ai_mode_28_do_nothing(); return;
    case ai_mode::DoNothing93: ai_mode_93_do_nothing(); return;
    case ai_mode::DoNothing137: ai_mode_137_do_nothing(); return;
    case ai_mode::DoNothing140: ai_mode_140_do_nothing(); return;
    case ai_mode::DoNothing142: ai_mode_142_do_nothing(); return;
    case ai_mode::TauntUnlessMeterMode: ai_mode_38_evade_unless_special(); return;
    case ai_mode::WalkDownTheRing: ai_mode_71_walk_down(); return;
    case ai_mode::CUpWithDpadDown: ai_mode_130_c_up_down(); return;
    case ai_mode::FlipDownedOpponent: ai_mode_52_c_left(); return;
    case ai_mode::LockupRearHold: ai_mode_111_lockup_rear_hold(); return;
    case ai_mode::LockupCarry: ai_mode_111_lockup_rear_hold(); return;
    case ai_mode::StrikeFromCageWall: ai_mode_132_strike_from_cage_wall(); return;
    case ai_mode::ShortBlockHold: ai_mode_7_hold_r(); return;
    case ai_mode::WaitThenGrapple: ai_mode_43_wait_then_grapple(); return;
    case ai_mode::BlockWhenLevel: ai_mode_131_block_when_level(); return;
    case ai_mode::HoldBlock: ai_mode_46_hold_block(); return;
    case ai_mode::BreakOutOfCaughtKick: ai_mode_70_leg_caught(); return;
    case ai_mode::PickUpDownedOpponent: ai_mode_20_pickup(); return;
    case ai_mode::CornerSetUp: ai_mode_94_corner_set_up(); return;
    case ai_mode::RunningAttack: ai_mode_88_run_attack(); return;
    case ai_mode::WalkToDownedOpponentAndPickUp: ai_mode_19_pick_up(); return;
    case ai_mode::DodgeDive: ai_mode_56_dodge_dive(); return;
    case ai_mode::PressLButton: ai_mode_21_counter_l(); return;
    case ai_mode::TimedFollowUpStrike: ai_mode_115_timed_follow_up_strike(); return;
    case ai_mode::CircleBriefly: ai_mode_104_circle(); return;
    case ai_mode::WalkRandomlyByZone: ai_mode_60_walk_zone(); return;
    case ai_mode::Think: ai_mode_0_think(); return;
    case ai_mode::EngageNearbyOpponent: ai_mode_1_engage(); return;
    case ai_mode::GrappleApproach: ai_mode_2_grapple_approach(); return;
    case ai_mode::RunInAndCounter: ai_mode_3_run_in_and_counter(); return;
    case ai_mode::Strike: ai_mode_6_strike(); return;
    case ai_mode::StrikeThenFollowUp: ai_mode_9_strike_follow(); return;
    case ai_mode::RunAndStrike: ai_mode_10_run_and_strike(); return;
    case ai_mode::AfterWhipDecision: ai_mode_15_after_whip(); return;
    case ai_mode::StrikeDownedOpponent: ai_mode_22_strike(); return;
    case ai_mode::LockupChooseAction: ai_mode_25_lockup_choose(); return;
    case ai_mode::LockupPressMove: ai_mode_26_lockup_press_move(); return;
    case ai_mode::StruggleWhileHeldInLockup: ai_mode_29_grappled_struggle(); return;
    case ai_mode::ReverseWhip: ai_mode_30_whip_reverse(); return;
    case ai_mode::GroundHold: ai_mode_31_ground_hold(); return;
    case ai_mode::WaitAndWatch: ai_mode_32_wait(); return;
    case ai_mode::HeadForRing: case ai_mode::HeadForRingAlternate: ai_mode_33_apron(); return;
    case ai_mode::WalkToOpponentRoundWalls: ai_mode_39_walk_to_opponent(); return;
    case ai_mode::Run: ai_mode_40_run(); return;
    case ai_mode::WalkTowardOpponent: ai_mode_41_approach(); return;
    case ai_mode::GrappleEvade: ai_mode_42_evade_grapple(); return;
    case ai_mode::BackAway: ai_mode_45_back_off(); return;
    case ai_mode::BlockDive: ai_mode_47_block_dive(); return;
    case ai_mode::WalkToDownedOpponent: ai_mode_48_approach_downed(); return;
    case ai_mode::Taunt: case ai_mode::TauntForFinisherMode: ai_mode_49_taunt(); return;
    case ai_mode::StruggleWhileDazed: ai_mode_53_react_dazed(); return;
    case ai_mode::GetUp: ai_mode_54_get_up(); return;
    case ai_mode::LongWait: ai_mode_55_wait_long(); return;
    case ai_mode::StrikeOncomingRunner: ai_mode_59_strike_facing(); return;
    case ai_mode::RunWithMoveVariant1: case ai_mode::RunWithMoveVariant2: case ai_mode::RunWithMoveVariant3: case ai_mode::RunWithMoveVariant4: case ai_mode::RunWithAButtonMove: ai_mode_105_running(); return;
    case ai_mode::StopRun: ai_mode_119_stop_run(); return;
    default: break;
    }
    static char msg[48];
    std::snprintf(msg, sizeof msg, "the CPU's mode %d (g_ai_modes)", (int)mode);
    undecompiled("ai_mode_run", msg);
}

// N64 0x800F03F0: the CPU's frame (from wrestler_tick, before the state handler).
// - Sets the AI globals (self, opponent, partner, the partner's opponent, the opponent's partner, the AI block).
// - Clears the pad it will write; notes its move set, the distance, angle and height difference to the opponent.
// - Perceives (ai_update_perception) and classifies both wrestlers (ai_situation).
// - Measures the four corners, the opponent's body (+90), both ring quarters and zones.
// - Copies both point_120 and the ten personality bytes; clears its update_flags 0x01.
// Then the overrides:
// - an opponent taunting (0x1B / 0x1C), with the CPU not level 6, its opponent not its own partner,
//   both in the ring, one there and one on the apron, or both outside (where-class 0x10B), its health 51+
//   and not 100 under the opponent's, the opponent's 31+ with spirit under 90, and the opponent's last
//   16 states holding fewer than three 0x1B and three 0x1C:
//   a weighted pick (trait +39 == 2: 0x80145298, else 0x801452AC) when idle;
// - an opponent in the TKO check (0x2E) and down (action_flags 0x08) reads as 15 (not when the CPU is
//   a ringside ally, role_flags 0x01);
// - running without a target for 151 frames: back to mode 0;
// - by its own situation: 3 → mode 30, 6 → 29, 7 / 15 / 20 / 38 / 40 / 59-61 → 31, LOCKUP 13 → 25
//   (unless already in 26, 102 / 103, 111 / 112, 117, 120), 16-18 → 53, 24 → 54 (not in type
//   0x100000), 25 → 65 at step 4 (unless in 65 / 66), 28 → 15 (unless in 117), 34 → 69, 35 → 70;
// - the opponent hanging on the ropes from the apron (41) → 115; turning into a run (0xA5, from the
//   settle state 0x30 at end pose 12) with both in the ring (where 0x01)
//   and the opponent lying (0x31, scratch_flags 0x02) → 116;
// - the legal man on the apron for 151 frames: mode 0;
// - the floor timer; a watchdog that resets a mode that has run 300 frames; the mode history; then
//   the mode runs.
void ai_update(s8 slot) {
    Wrestler *w = &g_wrestlers[slot];
    Wrestler *o = &g_wrestlers[w->opponent];
    Wrestler *partner = &g_wrestlers[w->partner];
    g_ai_self = w;
    g_ai_opp = o;
    g_ai_blk = A_AI_BLOCKS + 176u * (u32)slot;
    mem_w32(A_AI_SELF, wrestler_n64_addr(w));
    mem_w32(A_AI_PARTNER, wrestler_n64_addr(partner));
    mem_w32(A_AI_WRESTLERS, wrestler_n64_addr(&g_wrestlers[0]));
    mem_w32(A_AI_BLOCK, g_ai_blk);
    mem_w32(A_AI_OPP, wrestler_n64_addr(o));
    mem_w32(A_AI_PARTNER_OPP, wrestler_n64_addr(&g_wrestlers[partner->opponent]));
    mem_w32(A_AI_OPP_PARTNER, wrestler_n64_addr(&g_wrestlers[o->partner]));
    mem_w8(blk(AI_STICK_X), 0);
    mem_w16(blk(AI_HELD), 0);
    mem_w16(blk(AI_PRESSED), 0);
    mem_w8(blk(AI_STICK_Y), 0);
    mem_w32(blk(AI_MOVESET), A_MOVESETS + 19728u * (u32)w->slot);
    mem_w32(blk(AI_REACHES), A_AI_MOVE_REACH + 136u * (u32)w->slot);
    mem_wf32(blk(AI_DIST), dist_to(&w->point_120, &o->point_120));
    mem_w32(blk(AI_ANGLE), (u32)angle_to(&w->point_120, &o->point_120));
    mem_wf32(blk(AI_HEIGHT_DIFF), absf(w->point_120.y - o->point_120.y));
    ai_update_perception();
    mem_w32(blk(AI_SIT_SELF), (u32)ai_situation(w, w, mem_s32(blk(AI_SIT_SELF))));
    mem_w32(blk(AI_SIT_OPP), (u32)ai_situation(o, w, mem_s32(blk(AI_SIT_OPP))));
    for (s32 k = 0; k < 4; k++) {
        Vec3 corner = {mem_f32(A_RING_CORNERS + 12u * (u32)k), mem_f32(A_RING_CORNERS + 12u * (u32)k + 4),
                       mem_f32(A_RING_CORNERS + 12u * (u32)k + 8)};
        mem_wf32(blk(AI_CORNERS) + 4u * (u32)k, dist_to(&w->point_120, &corner));
    }
    Body body;
    lying_body_axis(o, &body);
    mem_wf32(blk(AI_BODY_DIST), (f32)((f64)body_radius_toward(&body, &w->point_120) + 90.0));
    mem_w16(blk(AI_QUAD_SELF), (u16)ring_quadrant(w));
    mem_w16(blk(AI_QUAD_OPP), (u16)ring_quadrant(o));
    mem_w16(blk(AI_ZONE_SELF), (u16)ring_zone_of(&w->point_120));
    mem_w16(blk(AI_ZONE_OPP), (u16)ring_zone_of(&o->point_120));
    for (s32 i = 0; i < 3; i++) {
        mem_wf32(A_AI_SELF_POINT + 4u * (u32)i, (&w->point_120.x)[i]);
        mem_wf32(A_AI_OPP_POINT + 4u * (u32)i, (&o->point_120.x)[i]);
    }
    for (const TraitCopy &trait : kTraits)
        mem_w8(trait.global, mem_u8(w->attrs + trait.attr_off));
    w->update_flags &= ~update_flags::RunAgain;

    if (o->state == state::Taunt || o->state == state::CornerTaunt) {
        s16 health = mem_s16(blk(AI_HEALTH)), opp_health = mem_s16(blk(AI_OPP_HEALTH));
        if (mem_s32(blk(AI_LEVEL)) != cpu_level::Level6 && w->opponent != w->partner && (mem_u16(blk(AI_WHERE)) & 0x10B) &&
            health - opp_health >= -99 && health >= 51 && opp_health >= 31 && mem_s16(blk(AI_OPP_SPIRIT)) < 90 &&
            ai_history_count(o->slot, 27, 16, 0) < 3 && ai_history_count(o->slot, 28, 16, 0) < 3)
            ai_pick_mode_weighted_idle(mem_s8(kTraits[9].global) == 2 ? A_AI_MODE_TABLES : A_AI_TABLES_B);
    } else if (o->state == state::TechnicalKnockoutStagger && !(w->role_flags & role_flags::RingsideAlly) && (o->action_flags & action_flags::Down)) {
        mem_w32(blk(AI_SIT_OPP), 15);
    }

    if ((w->state == state::Running && !(w->run_flags & (run_flags::ToCorner | run_flags::Whipped))) || w->state == state::RunningRopeRebound) {
        s16 run_time = (s16)(mem_s16(blk(AI_RUN_TIME)) + 1);
        mem_w16(blk(AI_RUN_TIME), (u16)run_time);
        if (run_time >= 151)
            ai_set_mode(ai_mode::Think);
    } else {
        mem_w16(blk(AI_RUN_TIME), 0);
    }

    s32 mode = mem_s32(blk(AI_MODE));
    switch (mem_s32(blk(AI_SIT_SELF))) {
    case 3: ai_set_mode(ai_mode::ReverseWhip); break;
    case 6: ai_set_mode(ai_mode::StruggleWhileHeldInLockup); break;
    case 7: case 15: case 20: case 38: case 40: case 59: case 60: case 61:
        ai_set_mode_if_new(ai_mode::GroundHold);
        break;
    case 13:
        if (mode >= ai_mode::SpecialMove) {
            if (mode != ai_mode::LockupReact && mode != ai_mode::Lockup)
                ai_set_mode_if_new(ai_mode::LockupChooseAction);
        } else if (mode < ai_mode::LockupRearHold && mode != ai_mode::LockupPressMove) {
            if (mode < ai_mode::LockupPressMove || mode >= ai_mode::CircleBriefly || mode < ai_mode::LockupDirectionMove)
                ai_set_mode_if_new(ai_mode::LockupChooseAction);
        }
        break;
    case 16: case 17: case 18: ai_set_mode_if_new(ai_mode::StruggleWhileDazed); break;
    case 24:
        if (!(g_match_type & match_type::Ladder))
            ai_set_mode_if_new(ai_mode::GetUp);
        break;
    case 25:
        if ((u32)(mode - ai_mode::RunToCornerAndClimb) >= 2) {
            ai_set_mode(ai_mode::RunToCornerAndClimb);
            mem_w32(blk(AI_STEP), 4);
        }
        break;
    case 28:
        if (mode != ai_mode::LockupReact)
            ai_set_mode_if_new(ai_mode::AfterWhipDecision);
        break;
    case 34: ai_set_mode_if_new(ai_mode::HoldCaughtKick); break;
    case 35: ai_set_mode_if_new(ai_mode::BreakOutOfCaughtKick); break;
    default: break;
    }
    if (mem_s32(blk(AI_SIT_OPP)) == 41)
        ai_set_mode_if_new(ai_mode::TimedFollowUpStrike);
    if (w->state == state::RunToSidePoint && (mem_u16(blk(AI_WHERE)) & 1) && o->state == state::LyingDown && (o->scratch_flags & 2))
        ai_set_mode_if_new(ai_mode::RunOffRopes);
    if ((w->role_flags & role_flags::Legal) && (w->location & location::OnApron)) {
        s32 apron_time = mem_s32(blk(AI_APRON_TIME)) + 1;
        mem_w32(blk(AI_APRON_TIME), (u32)apron_time);
        if (apron_time >= 151) {
            mem_w32(blk(AI_APRON_TIME), 0);
            ai_set_mode(ai_mode::Think);
        }
    } else {
        mem_w32(blk(AI_APRON_TIME), 0);
    }
    ai_floor_timer(w->slot);
    u32 stuck_mode = A_AI_STUCK_MODE + 2u * (u32)w->slot;
    u32 stuck_time = A_AI_STUCK_TIME + 2u * (u32)w->slot;
    if (mem_s16(stuck_mode) == mem_s32(blk(AI_MODE))) {
        s16 frames = (s16)(mem_s16(stuck_time) + 1);
        mem_w16(stuck_time, (u16)frames);
        if (frames >= 300) {
            ai_set_mode_if_new(ai_mode::Think);
            mem_w16(stuck_mode, (u16)mem_s32(blk(AI_MODE)));
            mem_w16(stuck_time, 0);
        }
    } else {
        mem_w16(stuck_mode, (u16)mem_s32(blk(AI_MODE)));
        mem_w16(stuck_time, 0);
    }
    ai_mode_history_push(w->slot);
    ai_mode_run(mem_s32(blk(AI_MODE)));
}

// N64 0x800FB184: a CPU move list from (bit, move) pairs: entries with bit 0, or set in the attrs +0x38, as
// (u16 move, u8 moveset 0x8000). All `n` pairs are read; a zero bit keeps the pair. The count, or -1 in the first entry
// when none.
static s32 ai_list_build(s32 slot, s32 n, u32 out, u32 pairs) {
    s32 kept = 0;
    u32 entry = out;
    for (s32 i = 0; i < n; i++, pairs += 8) {
        u32 bit = mem_u32(pairs);
        if (bit != 0 && !(mem_u32(g_wrestlers[slot].attrs + offsetof(WrestlerAttrs, has_move_a)) & bit))
            continue;
        u32 move = mem_u32(pairs + 4);
        mem_w16(entry, (u16)move);
        mem_w8(entry + 2, (mem_u32(A_MOVESETS + 19728u * (u32)slot + 36u * move + 32) & 0x8000) != 0);
        entry += 4;
        kept++;
    }
    if (!kept)
        mem_w16(out, 0xFFFF);
    return kept;
}

// N64 0x800FB038: the slot's six CPU move lists.
static void ai_lists_init(s32 slot) {
    u32 slot_index = (u32)slot;
    mem_w16(A_AI_LIST_COUNTS + 12 * slot_index, (u16)ai_list_build(slot, 12, A_AI_LIST_B + 48 * slot_index, 0x80145FB0));
    mem_w16(A_AI_LIST_A_COUNT + 12 * slot_index, (u16)ai_list_build(slot, 8, A_AI_LIST_A + 32 * slot_index, 0x80146010));
    mem_w16(A_AI_LIST_C_COUNT + 12 * slot_index, (u16)ai_list_build(slot, 4, A_AI_LIST_C + 16 * slot_index, 0x80146050));
    mem_w16(A_AI_LIST_D_COUNT + 12 * slot_index, (u16)ai_list_build(slot, 3, A_AI_LIST_D + 12 * slot_index, 0x80146070));
    mem_w16(A_AI_LIST_FLOOR_A_COUNT + 12 * slot_index,
            (u16)ai_list_build(slot, 4, A_AI_LIST_FLOOR_A + 16 * slot_index, 0x80146088));
    mem_w16(A_AI_LIST_FLOOR_B_COUNT + 12 * slot_index,
            (u16)ai_list_build(slot, 4, A_AI_LIST_FLOOR_B + 16 * slot_index, 0x801460A8));
}

// N64 0x800FB2A4: the slot's finisher (0x8016B580), when it is one of the 15 moves of the table 0x80145870, must have
// its has-move bit in the attrs (+0x3C or +0x38), or it clears. A finisher not in the table is kept.
static void ai_finisher_validate(s32 slot) {
    u32 finisher = A_AI_FINISHER + 4u * (u32)slot;
    for (u32 i = 0; i < 15; i++) {
        u32 entry = 0x80145870 + 12 * i;
        if (mem_s32(entry) != mem_s32(finisher))
            continue;
        u32 attrs = g_wrestlers[slot].attrs;
        u32 allowed = mem_s32(entry + 8) == 1 ? (mem_u16(attrs + offsetof(WrestlerAttrs, has_move_b)) & mem_u32(entry + 4)) : (mem_u32(attrs + offsetof(WrestlerAttrs, has_move_a)) & mem_u32(entry + 4));
        if (!allowed)
            mem_w32(finisher, 0);
        return;
    }
}

// N64 0x800FB35C: the slot's finisher to a class of 26, and the class's word (0x80145924) to its AI block +0x84.
static void ai_finisher_class(s32 slot) {
    s32 style_class = -1;
    switch (mem_s32(A_AI_FINISHER + 4u * (u32)slot)) {
    case 5: case 10: case 15: case 20: style_class = 0; break;
    case 25: case 30: case 35: case 40: case 45: case 50: case 55: case 60: case 65: style_class = 1; break;
    case 70: style_class = 2; break;
    case 73: case 74: case 75: case 76: style_class = 3; break;
    case 77: case 78: case 79: case 80: style_class = 4; break;
    case 81: style_class = 5; break;
    case 86: case 90: style_class = 6; break;
    case 88: case 92: style_class = 7; break;
    case 94: style_class = 8; break;
    case 104: style_class = 17; break;
    case 105: style_class = 18; break;
    case 108: case 113: style_class = 9; break;
    case 118: case 123: style_class = 10; break;
    case 128: style_class = 11; break;
    case 130: case 132: style_class = 12; break;
    case 134: case 136: style_class = 13; break;
    case 138: style_class = 14; break;
    case 186: case 188: case 190: style_class = 15; break;
    case 192: case 194: case 196: case 198: style_class = 16; break;
    case 200: case 202: style_class = 19; break;
    case 205: style_class = 20; break;
    case 256: style_class = 21; break;
    case 257: style_class = 22; break;
    case 273: style_class = 24; break;
    case 275: style_class = 25; break;
    case 278: style_class = 23; break;
    default: break;
    }
    u32 block = A_AI_BLOCKS + 176u * (u32)slot;
    mem_w16(block + offsetof(AiBlock, target_bits), style_class == -1 ? 0 : mem_u16(0x80145924 + 2u * (u32)style_class));
}

// N64 0x800F01E0: a slot's AI block:
// - level from 0x8009ED10 (5 -> 3, 6 up -> 4);
// - skill by level (0x80145284) +- 20;
// - a random focus count;
// - its lists and finisher.
void ai_state_init(s32 slot) {
    u32 block = A_AI_BLOCKS + 176u * (u32)slot;
    for (u32 i = 0; i < 176; i++)
        mem_w8(block + i, 0);
    s32 level = mem_s16(A_CPU_LEVEL + 2u * (u32)slot);
    if (level == cpu_level::Level5)
        level = cpu_level::Hard;
    if (level == cpu_level::Level6)
        level = cpu_level::Expert;
    if (level >= cpu_level::Level5)
        level = cpu_level::Expert;
    mem_w32(block + offsetof(AiBlock, level), (u32)level);
    s32 skill = mem_s32(0x80145284 + 4u * (u32)level);
    s32 roll = rand_pool_next();
    mem_w8(block + offsetof(AiBlock, flags), 0);
    mem_w32(block, 0);
    mem_w16(block + 0x86, 0);
    skill += roll % 40 - 20;
    if (skill < 10)
        skill = 10;
    if (skill >= 991)
        skill = 990;
    mem_w32(block + offsetof(AiBlock, skill), (u32)skill);
    mem_w16(block + offsetof(AiBlock, focus_count), (u16)(rand_pool_next() % 8));
    ai_lists_init(slot);
    u32 attrs = g_wrestlers[slot].attrs;
    u32 finisher = A_AI_FINISHER + 4u * (u32)slot;
    mem_w32(finisher, 0);
    if (mem_u16(attrs + offsetof(WrestlerAttrs, finisher)))
        mem_w32(finisher, (u32)(s32)mem_s16(attrs + offsetof(WrestlerAttrs, finisher)));
    else if (mem_u16(attrs + offsetof(WrestlerAttrs, finisher2)))
        mem_w32(finisher, (u32)(s32)mem_s16(attrs + offsetof(WrestlerAttrs, finisher2)));
    s16 anim = mem_s16(A_MOVE_ANIMS + 1096u * (u32)slot + 2u * 236u);
    if (mem_s16(A_MOVE_ANIM_BASES + 2u * (u32)(s32)anim) == 2843)
        mem_w32(finisher, 236);
    ai_finisher_validate(slot);
    ai_finisher_class(slot);
}

// For a per-function harness (nm_fncall, removed 2026-12-14) that called single CPU functions on a RAM snapshot:
// the AI globals ai_update sets (self, opponent, AI block), taken from their RDRAM copies.
void ai_globals_import() {
    auto rec = [](u32 a) -> Wrestler * {
        u32 i = (a - A_WRESTLERS) / 856u;
        return (a >= A_WRESTLERS && i < 4) ? &g_wrestlers[i] : nullptr;
    };
    g_ai_self = rec(mem_u32(A_AI_SELF));
    g_ai_opp = rec(mem_u32(A_AI_OPP));
    g_ai_blk = mem_u32(A_AI_BLOCK);
}

// N64 0x800FCF44: ai_set_mode, then the CPU's update_flags 0x01. No caller found.
void ai_set_mode_now(s32 mode) {
    ai_set_mode(mode);
    // lw v1, 0x8016B8E8 after the call: the CPU being updated (g_ai_self mirrors that word).
    Wrestler *w = g_ai_self;
    w->update_flags = (u16)(w->update_flags | update_flags::RunAgain);  // lhu / ori 1 / sh +0x88
}

// N64 0x800FD7C0: weighted pick from a list at `table` of 8-byte (s32 threshold, u16 value, pad) entries ended by a
// threshold of -1: a random roll (rand_pool_next, drawn always), then the value of the first entry whose threshold is
// not below roll; 0 when the list is empty or none qualifies. No caller (World Tour used it for d-pad bits).
u16 ai_pick_dpad(u32 table) {
    s32 roll = rand_pool_next();
    if (mem_s32(table) == -1)
        return 0;
    while (mem_s32(table) < roll) {
        table += 8;
        if (mem_s32(table) == -1)
            return 0;
    }
    return mem_u16(table + 4);
}

// N64 0x801023E8: mode 28: straight back to Think. A copy of ai_mode_27_do_nothing (0x801023CC).
void ai_mode_28_do_nothing() {
    ai_set_mode(ai_mode::Think);
}

// N64 0x80108FEC: mode 93: straight back to Think. A copy of ai_mode_27_do_nothing (0x801023CC).
void ai_mode_93_do_nothing() {
    ai_set_mode(ai_mode::Think);
}

// N64 0x8010D6F0: mode 137: straight back to Think. A copy of ai_mode_27_do_nothing (0x801023CC).
void ai_mode_137_do_nothing() {
    ai_set_mode(ai_mode::Think);
}

// N64 0x8010DED4: mode 140: straight back to Think. A copy of ai_mode_27_do_nothing (0x801023CC).
void ai_mode_140_do_nothing() {
    ai_set_mode(ai_mode::Think);
}

// N64 0x8010E250: mode 142: straight back to Think. A copy of ai_mode_27_do_nothing (0x801023CC).
void ai_mode_142_do_nothing() {
    ai_set_mode(ai_mode::Think);
}

}  // namespace nm
