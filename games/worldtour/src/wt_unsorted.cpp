// wt_unsorted.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_unsorted.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800B6EEC: CPU AI against a staggered opponent.
// - Over 100 away (f32 compare) and a skill chance: mode 7 (a running attack, ai.md), AI flag 0x02.
// - Else over 130 away (f64 compare): mode 33.
// - Else a weighted pick: table 0x800E7820 with skill under 100, else 0x800E7808.
// Revenge: ai_vs_attacker (0x800AB64C) is a different function (pairing wrong). The same function in Revenge
// is ai_decide_mid (0x800ABC40):
// - it has no AI flag 0x02;
// - it has one table (0x800E35E0) for both skills;
// - it tests "under 130" before choosing mode 33.
void ai_decide_mid() {
    if (g_ai_cur_block->dist_p > 100.0f && chance_check(g_ai_cur_block->skill)) {
        ai_set_mode(ai_mode::EvadeAndCounter);  // 7: a running attack (ai.md)
        g_ai_cur_block->flags |= ai_flags::UseLearntTiming;  // AI flag 0x02
        return;
    }
    if (130.0 < (f64)g_ai_cur_block->dist_p) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);  // 33
        return;
    }
    if (g_ai_cur_block->skill < 100)
        ai_pick_mode_weighted(0x800E7820u);  // (bound, mode, flags) triples, low skill
    else
        ai_pick_mode_weighted(0x800E7808u);  // (bound, mode, flags) triples
}

// N64 0x800DE418: is wrestler w close enough to its partner to tag? Takes the joint-1 (pelvis) distances
// on the two ground axes, swapped by side (sides 0/2: x then z; sides 1/3: z then x), and is true when
// the first is under 90 and the second under 80.
// Revenge: wrestler_bbox (0x800C2B8C) is not this function (it refreshes joint radii); no counterpart decompiled from.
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

// N64 0x8009BD88: sets the camera block: eye 0x800F0520 (x, y, -z) and look-at 0x800F0530 (x, y, -z).
// Revenge: camera_set (0x8009A714). No difference found.
void camera_set(f32 eye_x, f32 eye_y, f32 eye_z, f32 target_x, f32 target_y, f32 target_z) {
    mem_wf32(A_CAM_VIEW_BLOCK, eye_x);
    mem_wf32((A_CAM_VIEW_BLOCK + 0x4), eye_y);
    mem_wf32((A_CAM_VIEW_BLOCK + 0x8), -eye_z);
    mem_wf32((A_CAM_VIEW_TARGET + 0x8), -target_z);
    mem_wf32(A_CAM_VIEW_TARGET, target_x);
    mem_wf32((A_CAM_VIEW_TARGET + 0x4), target_y);
}

// N64 0x800A6808: sets the statistic categories of the move just used for both sides (w->stat_category and,
// when `other` is given, other->stat_category; 58 = none) and counts each one in g_move_stats (u32 per
// slot x 58 categories x 2 words, word 0; not counted at 0xFFFFFFFF, the "not tracked" value).
// Revenge: move_stat_count (0x800A7F6C). World Tour's:
// - takes the other wrestler and a category, and keeps two categories (self, other);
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
        if (mem_u32(w->attrs + 28) & 0x1) {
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
        if (mem_u32(w->attrs + 28) & 0x2) {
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

// N64 0x800A7944: after a move, puts the wrestler in the state its animation ends in.
// Revenge: wrestler_settle_pose (0x800A8D8C).
// - The pose is read unsigned and the table has 29 entries (0-28, Revenge 0-32).
// - The corner slump is a wrestler_set_state call (inlined in Revenge).
// - The bits are flags_hi 0x80000 (on g_cur_wrestler, as in Revenge) and flags_lo 0x8000 (face down).
// - Otherwise no difference found.
// Steps:
// - AnimPlayer byte 6 (location) 5: slumped in the corner (0x13) at step 2, done.
// - Otherwise copies the end pose (AnimPlayer byte 7) to end_pose and picks the state by it, run this frame:
// - Pose 0 / 1: g_cur_wrestler's flags_hi 0x80000 set, state 0x27; 2: 0x2A; 3: 0x29; 4 / 5: standing; 6 and
//   above 28: nothing.
// - Pose 7-28: lying (0x28); odd clears flags_lo 0x8000, even sets it.
void wrestler_settle_pose(Wrestler *w) {
    if (w->anim_player[6] == 5) {  // +0x35E, read with lbu
        wrestler_set_state(w, state::SlumpedInCorner);  // 0x13
        w->state_step = 2;
        return;
    }
    w->end_pose = w->anim_player[7];  // +0x35F: the end pose
    switch ((u8)w->end_pose) {  // lbu; jump table 0x800E8264, < 29 unsigned
    case 0:
    case 1:
        g_cur_wrestler->flags_hi |= flags_hi::SettleGetUp;  // (64-bit or: hi 0x80000, lo 0), read through 0x800F1670
        wrestler_set_state_now(w, state::SettleAfterAnimation);  // 0x27
        break;
    case 2:
        wrestler_set_state_now(w, state::OffBalance);  // 0x2A
        break;
    case 3:
        wrestler_set_state_now(w, state::Dazed);  // 0x29
        break;
    case 4:
    case 5:
        wrestler_set_state_now(w, state::Standing);  // 0x01
        break;
    case 7: case 9: case 11: case 13: case 15: case 17: case 19: case 21: case 23: case 25: case 27:
        w->flags_lo &= (u32)~flags_lo::FaceDown;  // face down off (64-bit and: hi -1)
        wrestler_set_state_now(w, state::LyingDown);  // 0x28
        break;
    case 8: case 10: case 12: case 14: case 16: case 18: case 20: case 22: case 24: case 26: case 28:
        w->flags_lo |= flags_lo::FaceDown;  // (64-bit or: hi 0)
        wrestler_set_state_now(w, state::LyingDown);  // 0x28
        break;
    default:  // 6, and 29 and above
        break;
    }
}

// N64 0x800CA9B0: applies a strike from att to def with hit bits `hit_bits` and picks def's reaction:
// breaks up a pin or hold def is in, lets a block / dazed def counter, keeps a blocker in the block-hit
// state, or sets reaction bits in def->hit_flags (from random rolls, or a weighted table by health band and
// hits in a row) and puts def in state 0x24 (hit reaction).
// Revenge: strike_land (0x800C3A78). Same job, different code:
// - No flags_hi hold test at the top (a switch on def's state 0x31-0x38 sets state_flags 0x10 on def or on
//   its opponent instead, ending the pin or hold).
// - att->hits_taken and def->pair_other are set first.
// - The opponent link is kept only in a two-team match (g_match_type 0x200).
// - No relative_facing (hit_side_check(def, att) instead); flags_lo 0x800000 adds hit_flags 0x800.
// - The move statistics call (strike_stat_count, Revenge's move_use_count) comes before the state switch
//   and is skipped, like move_use_count, for hit_flags 0x200.
// - States 0x13 / 0x16 / 0x29 / 0x39 / 0x3A / 0x66 have their own cases (0x29 can counter through
//   chance_roll + block_counter).
// - The flags_lo 0x8 branch rolls rand_pool_next against 700 / 800 instead of chance_check.
// - The table pick has five table groups (hit_flags 0x40, flags_lo 0x4000, states 0x2A, 0x29, others) and
//   only sets bits 0x2000 / 0x4000 / 0x8000.
// - Every reaction ends in state 0x24 through wrestler_set_state_free_now.
// Steps:
// - att->hits_taken = 0; def->pair_other = att's slot.
// - def in 0x31 / 0x35 / 0x37: def->state_flags |= 0x10, done; in 0x32 / 0x36 / 0x38: the same on
//   g_wrestlers[def->opponent], done.
// - def->opponent = att's slot unless a two-team match where att's partner is def; def->hit_flags =
//   hit_bits; weapon_drop(def); hit_side_check(def, att); flags_lo 0x800000 adds hit_flags 0x800; att's
//   hit_reaction (move_params[0xF]) adds 0x800000 / 0x1000000 / 0x2000000.
// - Unless hit_flags 0x200: strike_stat_count(att, def).
// - By def's state: 0x66: state_flags |= 4, done. 0x13 at step 3: hit_flags 0x1000. 0x16: spirit -10.
//   0x29: may counter (done). 0x39: may counter (done), else state 0x3A (done) unless flags_lo 0x800000.
//   0x3A: done unless hit_flags 0x200 or flags_lo 0x800000.
// - Unless hit_flags 0x200: move_use_count(att).
// - flags_lo 0x8: reaction bits 0x80000 / 0x100000 / 0x200000 from hit_flags and two rolls; state 0x24.
// - Else move_aftermath_check(att, def, 0) may end it; def->hits_taken + 1 (4 at most);
//   hits_taken_decay(def, 0); derived bits 0x20000 / 0x10000 / 0x40000 / 0x8000, or a weighted pick of
//   0x2000 / 0x4000 / 0x8000 / none; state 0x24.
void strike_land(Wrestler *att, Wrestler *def, u32 hit_bits) {
    att->hits_taken = 0;
    def->pair_other = att->slot;  // lb
    switch (def->state) {  // lh
    case state::PinAttacker:          // 0x31
    case state::GroundHoldAttacker:   // 0x35
    case state::PinFromMoveAttacker:  // 0x37
        def->state_flags |= state_flags::BrokenUp;  // break the pin / hold up
        return;
    case state::PinDefender:          // 0x32
    case state::GroundHoldDefender:   // 0x36
    case state::PinFromMoveDefender:  // 0x38
        // The original does not check the index.
        if ((u32)def->opponent >= 4) WT_UNDECOMPILED("g_wrestlers[def->opponent] out of range");
        g_wrestlers[def->opponent].state_flags |= state_flags::BrokenUp;  // break the pin / hold up, on the attacker
        return;
    default:
        break;
    }
    if (!(mem_u16(A_MATCH_TYPE) & match_type::Tag) || att->partner != def->slot)  // two teams
        def->opponent = att->slot;
    def->hit_flags = hit_bits;
    weapon_drop(def);
    hit_side_check(def, att);
    if (def->flags_lo & flags_lo::FromBehind)
        def->hit_flags |= hit_flags::FromBehind;
    switch (att->move_params[0xF]) {  // MoveParams.hit_reaction, lbu
    case 0:
    case 1:
        def->hit_flags |= hit_flags::Reaction01;
        break;
    case 2:
    case 5:
        def->hit_flags |= hit_flags::Reaction2;
        break;
    case 3:
    case 4:
        def->hit_flags |= hit_flags::Reaction3;
        break;
    default:
        break;
    }
    if (!(def->hit_flags & hit_flags::WeaponSwing))
        strike_stat_count(att, def);  // move statistics (Revenge's move_use_count)
    s16 def_state = def->state;  // lh
    if (def_state >= 59) {
        if (def_state == state::CarryAttacker) {  // 0x66
            def->state_flags |= 4;  // ?
            return;
        }
    } else {
        switch (def_state) {
        case state::SlumpedInCorner:  // 0x13
            if (def->state_step == 3)
                def->hit_flags |= hit_flags::CornerSlumped;  // hit while slumped in the corner
            break;
        case state::Taunt:  // 0x16
            wrestler_add_spirit(def, -10);
            break;
        case state::Dazed:  // 0x29
            if (!(def->hit_flags & hit_flags::WeaponSwing) && (def->state_flags & 2) && chance_roll(def, nullptr, 15) &&
                block_counter(def, att))
                return;
            break;
        case state::Blocking:  // 0x39
            if (def->hit_flags & hit_flags::WeaponSwing)
                break;
            if (block_counter(def, att))
                return;
            if (def->flags_lo & flags_lo::FromBehind)
                break;
            wrestler_set_state_now(def, state::BlockHit);  // 0x3A
            return;
        case state::BlockHit:  // 0x3A
            if (def->hit_flags & hit_flags::WeaponSwing)
                break;
            if (def->flags_lo & flags_lo::FromBehind)
                break;
            return;
        default:
            break;
        }
    }
    if (!(def->hit_flags & hit_flags::WeaponSwing))
        move_use_count(att);
    s16 roll;
    if (def->flags_lo & flags_lo::OnApron) {  // Revenge's apron branch (its flags_lo 0x80)
        if (def->hit_flags & hit_flags::Weak) {
            roll = rand_pool_next();
            if (roll < 701)
                def->hit_flags |= hit_flags::ApronFall;
            else
                def->hit_flags |= hit_flags::OffApron;
        }
        if (def->hit_flags & (hit_flags::ApronIntoRing | hit_flags::ApronToFloor | hit_flags::ApronAlong)) {
            roll = rand_pool_next();
            if (roll < 801)
                def->hit_flags |= hit_flags::ApronFall;
            else
                def->hit_flags |= hit_flags::OffApronByRunner;
        }
        if (def->hit_flags & (hit_flags::Strong | hit_flags::AtRunner | hit_flags::WeaponSwing))
            def->hit_flags |= hit_flags::OffApron;
        if (def->hit_flags & (hit_flags::ShoulderBlock | hit_flags::RunningAtWhippedOrSlumped))
            def->hit_flags |= hit_flags::OffApronByRunner;
        if (def->hit_flags & hit_flags::GetupAttack)
            def->hit_flags |= hit_flags::OffApron;
        wrestler_set_state_free_now(def, state::KnockedDown);  // 0x24
        return;
    }
    if (move_aftermath_check(att, def, 0) != 0)
        return;
    def->hits_taken = (s8)(def->hits_taken + 1);
    if (def->hits_taken >= 5)  // lb
        def->hits_taken = 4;
    hits_taken_decay(def, 0);
    u32 hit_bits_now = def->hit_flags;
    if ((hit_bits_now & hit_flags::RunningAtWhippedOrSlumped) && (hit_bits_now & hit_flags::CornerSlumped))
        def->hit_flags |= hit_flags::CornerRunHit;
    hit_bits_now = def->hit_flags;
    if ((hit_bits_now & hit_flags::ShoulderBlock) && !(hit_bits_now & hit_flags::FromBehind))
        def->hit_flags |= hit_flags::RunningStrikeFront;
    if (def->hit_flags & hit_flags::CornerRunHit) {
        // (nothing more)
    } else if (def->hit_flags & hit_flags::CornerSlumped) {
        def->hit_flags |= hit_flags::CornerKnockdown;
    } else if (def->hit_flags & hit_flags::RunningStrikeFront) {
        // (nothing more)
    } else if (def->hit_flags & (hit_flags::ShoulderBlock | hit_flags::RunningAtWhippedOrSlumped | hit_flags::GetupAttack)) {
        def->hit_flags |= hit_flags::KnockedDown;
    } else {
        // def's health band: the first s16 threshold at 0x800E79B4 it is not below (4: none).
        s16 health = wrestler_health_eff(def);
        s16 band = 0;
        for (;;) {
            if (!(health < mem_s16(0x800E79B4u + 2u * (u32)(s32)band)))
                break;
            band = (s16)(band + 1);
            if (!(band < 4))
                break;
        }
        // The weight table (s16 weights for picks 0, 1, 2, 3).
        u32 table;
        if (def->hit_flags & hit_flags::ApronToFloor) {
            table = 0x800E7A94u + 4u * (u32)(s32)band;
        } else if (def->flags_lo & flags_lo::Running) {
            if (def->hit_flags & (hit_flags::Strong | hit_flags::WeaponSwing))
                table = 0x800E7A24u + 4u * (u32)(s32)band;
            else if (def->hit_flags & hit_flags::AtRunner)
                table = 0x800E7A34u;
            else if (def->hit_flags & hit_flags::Weak)
                table = 0x800E7A14u + 4u * (u32)(s32)band;
            else
                table = 0x800E7A38u;
        } else if (def->state == state::OffBalance) {  // 0x2A
            if (def->hit_flags & (hit_flags::Strong | hit_flags::WeaponSwing))
                table = 0x800E7A4Cu + 4u * (u32)(s32)band;
            else if (def->hit_flags & hit_flags::AtRunner)
                table = 0x800E7A5Cu;
            else if (def->hit_flags & hit_flags::Weak)
                table = 0x800E7A3Cu + 4u * (u32)(s32)band;
            else
                table = 0x800E7A60u;
        } else if (def->state == state::Dazed) {  // 0x29
            if (def->hit_flags & (hit_flags::Strong | hit_flags::WeaponSwing))
                table = 0x800E7A7Cu + 4u * (u32)(s32)band;
            else if (def->hit_flags & hit_flags::AtRunner)
                table = 0x800E7A8Cu;
            else if (def->hit_flags & hit_flags::Weak)
                table = 0x800E7A64u + 6u * (u32)(s32)band;  // ? stride 6 here, 4 elsewhere
            else
                table = 0x800E7A90u;
        } else {
            if (def->hit_flags & (hit_flags::Strong | hit_flags::WeaponSwing))
                table = 0x800E79FCu + 4u * (u32)(s32)band;
            else if (def->hit_flags & hit_flags::AtRunner)
                table = 0x800E7A0Cu;
            else if (def->hit_flags & hit_flags::Weak)  // tap strike: by hits in a row (1-4) and health band
                table = A_TAP_REACTION_WEIGHTS + (u32)((s32)def->hits_taken * 16 + (s32)band * 4 - 16);  // lb
            else
                table = 0x800E7A10u;
        }
        // Weighted pick: walk the weights (up to 4), taking each off the roll while it is below it.
        roll = rand_pool_next();
        s16 pick = 0;
        for (;;) {
            if (!(mem_s16(table + 2u * (u32)(s32)pick) < roll))
                break;
            roll = (s16)(roll - mem_s16(table + 2u * (u32)(s32)pick));
            pick = (s16)(pick + 1);
            if (!(pick < 4))
                break;
        }
        if (def->hit_flags & (hit_flags::Strong | hit_flags::AtRunner | hit_flags::WeaponSwing))
            pick = (s16)(pick + 1);
        switch (pick) {
        case 0:
            def->hit_flags |= hit_flags::MoveReaction;
            break;
        case 1:
            def->hit_flags |= hit_flags::KnockedBack;
            break;
        case 2:
            def->hit_flags |= hit_flags::KnockedDown;
            break;
        default:
            break;
        }
    }
    wrestler_set_state_free_now(def, state::KnockedDown);  // 0x24
}

// N64 0x800992E0: stores a zero byte at the address it is given (empties a C string, or clears a byte
// flag) and returns that address. The second argument is only spilled to its home slot, never read.
// No callers found by the index (reached through a table, or dead).
u32 str_clear(u32 dest, s32 unused) {
    (void)unused;  // spilled to the caller's arg slot (sw a1, 4(sp)) and never read
    mem_w8(dest, 0);
    return dest;
}

// N64 0x8009F6EC: empty function (jr ra). No callers found by the index.
void nullsub_12() {
}

// N64 0x8009F770: empty function (jr ra). No callers found by the index.
void nullsub_13() {
}

// N64 0x8009F818: empty function (jr ra). No callers found by the index.
void nullsub_14() {
}

// N64 0x800A4000: empty function (jr ra). No callers found by the index.
void nullsub_15() {
}

// N64 0x800A4158: empty function (jr ra). No callers found by the index.
void nullsub_16() {
}

// N64 0x800A7C38: returns the opponent index (Wrestler.opponent, +0x343, s8) of wrestler slot `slot`.
// The slot arrives as an s16 (sll/sra 16); the result is the sign-extended byte.
s32 wrestler_opponent_slot(s16 slot) {
    // the original does not check the slot
    if ((u32)slot >= 4) WT_UNDECOMPILED("wrestler_opponent_slot: wrestler slot out of range");
    return g_wrestlers[slot].opponent;
}

// N64 0x800B6790: empty function (jr ra). No callers found by the index.
void nullsub_18() {
}

// N64 0x800B6958: empty function (jr ra). No callers found by the index.
void nullsub_19() {
}

// N64 0x800D9C9C: empty function (jr ra). No callers found by the index.
void nullsub_20() {
}

}  // namespace wt
