// vp_ai.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_ai.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800FBFA0: fills a slot's AI block (0x8016C1E0, 152 bytes a slot).
// No Mercy: ai_state_init (0x800F01E0). What differs:
// - The block is not cleared first (No Mercy zeroes 176 bytes).
// - The skill is read with the level as loaded, then outside match type 0x1000 level 3 becomes 5 and
//   4 becomes 6 (No Mercy maps 5 -> 3, 6 and up -> 4 before the lookup).
// - Under match type 0x1000 the skill comes from a 5-entry row of 0x801525E0 picked by the byte at
//   0x800A4051 and the level is kept (No Mercy has one table, 0x80145284).
// - The cleared fields are +0x88 (u8), +0x00, +0x8E (u16) (No Mercy +0x80, +0x00, +0x86).
// - The finisher test compares id + 8278 with 11600 (3322; No Mercy 2843).
// - Addresses differ throughout.
// Steps:
// - The CPU level from 0x8009B0C0.
// - The skill from a level table (by a row byte under match type 0x1000) +- 20, clamped 10-990.
// - A random focus count 0-7, then the slot's lists.
// - Its finisher: the attribute record's +28, else +32, or move 236 when the 0x80090888 entry's id
//   is 3322.
// - Then the style lookups.
void ai_state_init(s32 slot) {
    u32 block = A_AI_BLOCKS + 152u * (u32)slot;  // the slot's AI block (No Mercy g_ai_blocks, 176 bytes)
    s32 level = mem_s16(A_CPU_LEVEL + 2u * (u32)slot);  // CPU level by slot (No Mercy 0x8009ED10)
    mem_w32(block + 0x1C, (u32)level);
    if (g_match_type & match_type::Championship) {
        u32 row = mem_u8(0x800A4051);  // ? a row byte set outside the match
        mem_w32(block + 0x20, mem_u32(0x801525E0 + 20u * row + 4u * (u32)level));
    } else {
        mem_w32(block + 0x20, mem_u32(0x80152644 + 4u * (u32)level));  // skill by level (No Mercy 0x80145284)
        if (mem_s32(block + 0x1C) == cpu_level::Hard)
            mem_w32(block + 0x1C, cpu_level::AiHard);
        if (mem_s32(block + 0x1C) == cpu_level::Expert)
            mem_w32(block + 0x1C, cpu_level::AiExpert);
    }
    s32 roll = rand_pool_next();
    mem_w8(block + 0x88, 0);    // the mode flags (No Mercy AI_FLAGS, +0x80)
    mem_w32(block, ai_mode::Think);  // the mode
    mem_w16(block + 0x8E, 0);   // (No Mercy +0x86)
    s32 skill = mem_s32(block + 0x20) + (roll % 40 - 20);
    mem_w32(block + 0x20, (u32)skill);
    if (skill < 10)
        mem_w32(block + 0x20, 10);
    if (mem_s32(block + 0x20) >= 991)
        mem_w32(block + 0x20, 990);
    mem_w16(block + 0x5E, (u16)(rand_pool_next() % 8));  // the focus count
    ai_lists_init(slot);
    // The original indexes the records with the slot unchecked.
    if ((u32)slot >= 4)
        VP_UNDECOMPILED("ai_state_init slot outside g_wrestlers");
    u32 attrs = g_wrestlers[slot].attrs;
    u32 finisher = A_AI_FINISHER + 4u * (u32)slot;  // the slot's finisher (No Mercy 0x8016B580)
    mem_w32(finisher, 0);
    s32 move_id = mem_s16(attrs + offsetof(WrestlerAttrs, finisher));
    if (move_id != 0) {
        mem_w32(finisher, (u32)move_id);
    } else {
        move_id = mem_s16(attrs + offsetof(WrestlerAttrs, finisher2));
        if (move_id != 0)
            mem_w32(finisher, (u32)move_id);
    }
    // The asm adds 8278 to the table's s16 and compares with 11600.
    s32 anim = mem_s16(A_MOVE_ANIM_236 + 1096u * (u32)slot);  // (No Mercy 0x8008FA70 + 1096 x slot + 2 x 236)
    if (mem_s16(A_STYLE_ANIMS + 2u * (u32)anim) + 8278 == 11600)  // (No Mercy 0x8015A700, == 2843)
        mem_w32(finisher, 236);
    ai_finisher_validate(slot);
    ai_finisher_class(slot);
}

// N64 0x800FCB24: the time the CPU has spent on the floor (place_action_flags 0x20) and not out of the fall
// (end_flags 0x01), as minutes / seconds / frames bytes at 0x80152520 + 3 x slot; cleared otherwise.
// No Mercy: ai_floor_timer (0x800F0D04). The floor test is place_action_flags 0x20 (No Mercy location 0x04); the
// counters are at 0x80152520 (No Mercy 0x80145210).
void ai_floor_timer(s32 slot) {
    u32 self_index = (mem_u32(A_AI_SELF) - A_WRESTLERS) / 788u;  // the CPU being updated (No Mercy g_ai_self)
    if (self_index >= 4)
        VP_UNDECOMPILED("AI self pointer outside g_wrestlers");  // the original does not check
    Wrestler *self = &g_wrestlers[self_index];
    u32 timer = A_AI_FLOOR_TIME + 3u * (u32)slot;
    if (!(self->place_action_flags & place_action_flags::OnFloor) || (self->end_flags & end_flags::Out)) {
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

// N64 0x800FCBC4: the slot's last ten modes (0x8015252C + 20 x slot): a new non-zero mode is pushed
// in front.
// No Mercy: ai_mode_history_push (0x800F0DA4). No difference found (the history is at 0x8015252C,
// No Mercy 0x8014521C; the mode is the AI block's +0x00 through the pointer at 0x8016D0A0).
void ai_mode_history_push(s32 slot) {
    u32 history = A_AI_MODE_HISTORY + 20u * (u32)slot;
    s32 mode = mem_s32(mem_u32(A_AI_BLOCK));  // the CPU's AI block (No Mercy g_ai_blk): its mode
    if (mode == ai_mode::Think || mode == mem_s16(history))
        return;
    for (s32 i = 9; i > 0; i--)
        mem_w16(history + 2u * (u32)i, mem_u16(history + 2u * (u32)(i - 1)));
    mem_w16(history, (u16)mem_s32(mem_u32(A_AI_BLOCK)));  // the asm reloads the mode
}

// N64 0x800FCC2C: 1 when `mode` is among the first n (at most 10) of the CPU's last ten modes
// (0x8015252C, ai_mode_history_push).
// No Mercy: ai_mode_recent (0x800F0E0C). No difference found (history at 0x8015252C, No Mercy
// 0x8014521C).
s32 ai_mode_recent(s32 mode, s32 n) {
    if (n >= 11)
        n = 10;
    if (n <= 0)
        return 0;
    u32 self_index = (mem_u32(A_AI_SELF) - A_WRESTLERS) / 788u;  // the CPU being updated (No Mercy g_ai_self)
    if (self_index >= 4)
        VP_UNDECOMPILED("AI self pointer outside g_wrestlers");  // the original does not check
    u32 history = A_AI_MODE_HISTORY + 20u * (u32)(s32)g_wrestlers[self_index].slot;
    for (s32 i = 0; i < n; i++)
        if (mem_s16(history + 2u * (u32)i) == mode)
            return 1;
    return 0;
}

// N64 0x800FCC98: how often `value` is among the first n (at most 16) entries of the slot's state
// history (0x80175798 + 32 x slot); with mode 1 the count's sign bit (always 0), other modes 0.
// No Mercy: ai_history_count (0x800F0E78). No difference found (history at 0x80175798, No Mercy
// 0x8016B5A0).
s32 ai_history_count(s32 slot, s16 value, s32 n, s32 mode) {
    if (n >= 17)
        n = 16;
    s32 count = 0;
    for (s32 i = 0; i < n; i++)
        count += mem_s16(A_STATE_HISTORY + 32u * (u32)slot + 2u * (u32)i) == value;
    if (mode == 0)
        return count;
    return mode == 1 ? (s32)((u32)count >> 31) : 0;
}

// N64 0x800FE798: a roll on the opponent's perceived health (block +0x4C, clamped 100-250, or 50-125
// under rule 0x10000) x 0.004 x 100 x 10.
// No Mercy: ai_chance_by_opp_health (0x800F28E0). Under rule 0x10000 the clamp is 50-125 (No Mercy
// always 100-250).
s32 ai_chance_by_opp_health() {
    s32 health = mem_s16(mem_u32(A_AI_BLOCK) + 0x4C);  // the opponent's health, perceived
    if (g_match_rules & match_rules::PointRule) {
        if (health >= 126)
            health = 125;
        if (health < 50)
            health = 50;
    } else {
        if (health >= 251)
            health = 250;
        if (health < 100)
            health = 100;
    }
    f32 percent = (f32)((f64)((f32)health * 0.004f) * 100.0);
    return chance_check((s32)(percent * 10.0f)) != 0 ? 1 : 0;
}

// N64 0x800FE9E4: against an armed opponent running (situation 2) at the CPU (its facing within 170
// of the direction from it to the CPU): a skill roll for mode 106, else the weighted list 0x801527A4;
// 1 when it acted.
// No Mercy: ai_vs_runner_armed (0x800F2B04). The angle is the fourth word of line_xz(opponent's
// point copy, own point copy, out) (No Mercy angle_to); the reply mode is 106 (No Mercy 95); the list
// is 0x801527A4 (No Mercy 0x801453CC).
s32 ai_vs_runner_armed() {
    u32 opp_index = (mem_u32(A_AI_OPP) - A_WRESTLERS) / 788u;  // its opponent (No Mercy g_ai_opp)
    if (opp_index >= 4)
        VP_UNDECOMPILED("AI opponent pointer outside g_wrestlers");  // the original does not check
    Wrestler *opp = &g_wrestlers[opp_index];
    if (!(opp->weapon_flags & weapon_flags::HoldingWeapon))
        return 0;
    if (mem_s32(mem_u32(A_AI_BLOCK) + 0x48) != 2)  // the opponent's situation: running at it
        return 0;
    // ai_update's copies of the opponent's and the CPU's point_120 (No Mercy A_AI_OPP_POINT / A_AI_SELF_POINT).
    Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
    Vec4 rel;  // x dx, y the distance, z dz, w the angle (an s32)
    line_xz(&opp_point, &self_point, &rel);
    s32 angle;
    std::memcpy(&angle, &rel.w, 4);
    if (abs_i(angle_diff(angle, opp->facing)) >= 170)
        return 0;
    if (chance_check(mem_s32(mem_u32(A_AI_BLOCK) + 0x20)))  // skill
        ai_set_mode(ai_mode::ReplyToRunner);
    else
        ai_pick_mode_weighted(A_AI_LIST_VS_ARMED_RUNNER);
    return 1;
}

// N64 0x800FF168: the CPU on the apron, its opponent on the floor.
// No Mercy: ai_decide_apron_vs_floor (0x800F312C). What differs:
// - New here: the rule 0x04 block after ai_decide_tag (No Mercy has none).
// - The legal-man bit is role_flags 0x08 (No Mercy 0x10).
// - The count-out test is the byte 0x800A4050 non-zero (No Mercy A_COUNTOUT & 1) outside match type
//   0x400 (No Mercy 0x4000).
// - The +150 rule is 0x100 (No Mercy 0x4000); the carried-opponent situation is 43 (No Mercy 38).
// - The switch groups situations 15 / 16+20 / 17+18 / others (No Mercy 15 / 16+19 / 17+18 / others;
//   19 here takes the default).
// - The climb trait word is attrs +0x34 (No Mercy +0x38).
// - Modes 36 / 37 / 42 / 43 / 59 / 70 / 115 (No Mercy 33 / 34 / 35 / 36 / 49 / 60 / 104).
// - The asm inlines ai_mode_recent's loop.
// Steps:
// - Over-the-top rules (0x400) send a legal man (role_flags 0x08) in (36); then ai_decide_tag.
// - Under rule 0x04: the trait +39 chance (0x80152818) for 59 unless SPECIAL, else the weighted list
//   0x801527F4.
// - With the walk flag (block +0x88 0x20) and a non-legal opponent, allowed into the ring: 42.
// - A carried opponent (situation 43); the apron walk (70).
// - The legal man late in a count-out (under 5 counts, outside type 0x400) goes in (36).
// - Then a skill roll (failing: the tail below).
// - On a different ring zone: the trait +38 chance (0x8015280C, +150 under rule 0x100) for 42 unless
//   36 / 37 were recent, else a legal man (or one allowed into the ring) 36.
// - In the same zone a dive chance (0x80152800 by +38; +200 / +300 with ai_trait_flag2; halved
//   unless the opponent's situation is 15, 16 or 20, and the 42 chance too for 17 / 18): 50% the
//   apron dive (ai_decide_apron_jump), else the climb (ai_try_corner_climb) with attrs +0x34 bit
//   0x100 (situation 15) or 0x80. Situation 20 may first draw the trait +39 chance (0x80152818, 59,
//   not in finisher mode). Failing those the 42 chance.
// - The tail: mode 115 after a recent 42 / 43, else a legal man 36.
void ai_decide_apron_vs_floor() {
    u32 self_index = (mem_u32(A_AI_SELF) - A_WRESTLERS) / 788u;  // the CPU being updated (No Mercy g_ai_self)
    u32 opp_index = (mem_u32(A_AI_OPP) - A_WRESTLERS) / 788u;  // its opponent (No Mercy g_ai_opp)
    if (self_index >= 4 || opp_index >= 4)
        VP_UNDECOMPILED("AI record pointer outside g_wrestlers");  // the original does not check
    Wrestler *self = &g_wrestlers[self_index];
    Wrestler *opp = &g_wrestlers[opp_index];
    if ((g_match_rules & match_rules::OverTheTop) && (self->role_flags & role_flags::Legal)) {
        ai_set_mode(ai_mode::HeadForRing);  // head for the ring (No Mercy HeadForRing)
        return;
    }
    if (ai_decide_tag())
        return;
    if (g_match_rules & match_rules::InRingOnly) {
        // trait +39 (No Mercy 0x8016B9CE)
        if (chance_check(mem_s16(0x80152818 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39))) && !(self->meter_flags & meter_flags::Special)) {
            ai_set_mode(ai_mode::Taunt);  // (No Mercy Taunt, 49)
            return;
        }
        ai_pick_mode_weighted(0x801527F4);
        return;
    }
    u32 block = mem_u32(A_AI_BLOCK);  // the CPU's AI block (No Mercy g_ai_blk)
    if ((mem_u8(block + 0x88) & 0x20) && !(opp->role_flags & role_flags::Legal) && illegal_man_may_be_in_ring(self->slot)) {
        ai_set_mode(ai_mode::DropOffApron);  // (No Mercy DropOffApron, 35)
        return;
    }
    if (mem_s32(block + 0x48) == 43 && ai_decide_vs_carried())
        return;
    if ((mem_u8(block + 0x88) & 0x20) && ai_apron_walk()) {
        ai_set_mode(ai_mode::WalkRandomlyByZone);  // (No Mercy WalkRandomlyByZone, 60)
        return;
    }
    if (!(g_match_type & match_type::Elimination) && (self->role_flags & role_flags::Legal) && mem_s8(A_COUNTOUT_OPTION) != countout::Off &&
        mem_s32(A_COUNTOUT_LEFT) < 5) {  // the count-out on (?) and g_countout_left
        ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    s32 trait_flag2 = ai_trait_flag2();
    s32 drop_chance;  // the drop-off chance, by trait +38 (No Mercy 0x8016B9E0)
    if (g_match_rules & match_rules::FallsCountAnywhere)
        drop_chance = mem_s16(0x8015280C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)) + 150;
    else
        drop_chance = mem_s16(0x8015280C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38));
    s32 dive_chance = mem_s16(0x80152800 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38));
    if (chance_check(mem_s32(mem_u32(A_AI_BLOCK) + 0x20))) {  // skill
        block = mem_u32(A_AI_BLOCK);
        if (mem_s16(block + 0x42) != mem_s16(block + 0x54)) {  // own ring zone vs the opponent's
            if (chance_check(drop_chance) && !ai_mode_recent(ai_mode::HeadForRing, 10) &&
                !ai_mode_recent(ai_mode::HeadForRingAlternate, 10)) {
                ai_set_mode(ai_mode::DropOffApron);
                return;
            }
            if (self->role_flags & role_flags::Legal) {
                ai_set_mode(ai_mode::HeadForRing);
                return;
            }
            if ((mem_u8(mem_u32(A_AI_BLOCK) + 0x88) & 0x20) && illegal_man_may_be_in_ring(self->slot)) {
                ai_set_mode(ai_mode::HeadForRing);
                return;
            }
        } else {
            u32 climb_bit = 128;
            // jump table 0x80155218 on situation - 15: 0: 15, 1: 16, 2-3: 17 / 18, 4: 19 (default), 5: 20
            switch (mem_s32(block + 0x48)) {
            case 15:
                if (trait_flag2)
                    dive_chance += 200;
                climb_bit = 256;
                break;
            case 16: case 20:
                if (mem_s32(mem_u32(A_AI_BLOCK) + 0x48) == 20 &&
                    chance_check(mem_s16(0x80152818 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39))) && !(self->meter_flags & meter_flags::FinisherMode)) {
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
                drop_chance /= 2;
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
            if (chance_check(drop_chance) && !ai_mode_recent(ai_mode::HeadForRing, 10) &&
                !ai_mode_recent(ai_mode::HeadForRingAlternate, 10)) {
                ai_set_mode(ai_mode::DropOffApron);
                return;
            }
        }
    }
    if (ai_mode_recent(ai_mode::DropOffApron, 10) || ai_mode_recent(ai_mode::LeaveRingThroughRopes, 10))
        ai_set_mode(ai_mode::CircleBriefly);  // (No Mercy CircleBriefly, 104)
    else if (self->role_flags & role_flags::Legal)
        ai_set_mode(ai_mode::HeadForRing);
}

// N64 0x800FF798: the CPU on the apron, its opponent in the ring.
// No Mercy: ai_decide_apron_vs_ring (0x800F356C). The same tree with this game's numbers:
// - Situations 15 / 16 / 20 (No Mercy 15 / 16 / 19), 26 / 27 (25 / 26) and a carried opponent 43 (38).
// - Modes 36 / 37 / 42 / 59 / 77 (No Mercy 33 / 34 / 35 / 49 / 67).
// - The legal-man bit is role_flags 0x08 (0x10).
// - The tag extra check is g_match_type 0x10000 (0x8000) and the one-on-one run-in check 0x100 (0x1000).
// - The move-set words are attrs +0x34 / +0x38 (No Mercy +0x38 / +0x3C) with the u16 bits 0x1000 /
//   0x800 / 0x2000 / 0x400 and the word mask 0x28000000 (No Mercy 0x400 / 0x200 / 0x800 / 0x100 and
//   0xA000000).
// Steps:
// - Over-the-top rules (0x400) send a legal man (role_flags 0x08) back in (36).
// - The tag deciders, a carried opponent (situation 43) and the walk flag (AI block +0x88 0x20:
//   ai_decide_apron_side) come first.
// - Then by the opponent's situation:
//   - targeted while it runs or attacks (2, 8, 11): a skill roll for 36 (45%) or 7;
//   - down (15, 16, 20) 61+ frames: the trait 0x80175B52 chance (0x80152860) to taunt (59);
//   - 17 / 18 within 160: the list 0x80152820;
//   - 26 / 27: ai_decide_wait_or_engage;
//   - else armed (trait 0x80175B68 at 2 / 3) 20% mode 42; beyond 200 the same taunt chance.
// - A keenness from ai_trait_flag2 and the distance (200-800) then rolls for a top-rope or springboard
//   move: the move-set bits in attrs +0x34 / +0x38 pair a climb (ai_try_corner_climb) with mode 77;
//   within 160 the trait 0x80175AB8 chance (0x80152854) picks list 0x80152820 (chance 10 x spirit) or
//   0x80152834.
// - Otherwise back in: armed 50% 42, a legal man 36, in a one-on-one match (g_match_type 0x100) 36
//   when a fresh run-in (both role_flags and entrant_flags 0x02) is there.
void ai_decide_apron_vs_ring() {
    Wrestler *self = wrestler_ptr(mem_u32(A_AI_SELF));     // the CPU (No Mercy's g_ai_self)
    const Wrestler *o = wrestler_ptr(mem_u32(A_AI_OPP));  // its opponent (No Mercy's g_ai_opp)
    u32 block = mem_u32(A_AI_BLOCK);                        // its AI block (No Mercy's blk())
    if ((g_match_rules & match_rules::OverTheTop) && (self->role_flags & role_flags::Legal)) {
        ai_set_mode(ai_mode::HeadForRing);  // back into the ring (No Mercy's HeadForRing)
        return;
    }
    if (ai_focus_switch_check())
        return;
    if (ai_tag_help_check())
        return;
    if (mem_s32(block + 0x48) == 43 && ai_decide_vs_carried())  // the opponent is being carried
        return;
    if (ai_tag_reach_check() && ai_tag_reach())
        return;
    if ((g_match_type & match_type::TripleThreat) && ai_tag_extra())
        return;
    if (mem_u8(block + 0x88) & 0x20) {  // AI flags: the walk flag
        ai_decide_apron_side();
        return;
    }
    s32 keen = 0;
    s32 trait_flag2 = ai_trait_flag2();
    // The last ten modes of this slot (No Mercy's ai_mode_recent, written out here).
    u32 history = A_AI_MODE_HISTORY + 20u * (u32)(s32)self->slot;
    switch (mem_s32(block + 0x48)) {  // the opponent's situation
    case 2: case 8: case 11:
        if (o->opponent != self->slot || !chance_check(mem_s32(block + 0x20)))
            break;
        if (chance_check(450)) {
            ai_set_mode(ai_mode::HeadForRing);
            return;
        }
        ai_set_mode(ai_mode::ShortBlockHold);
        return;
    case 15: case 16: case 20:
        keen = trait_flag2 ? 800 : 300;
        if (!chance_check(mem_s32(block + 0x20)))
            break;
        if (mem_s16(block + 0x50) < 61)  // perceived time the opponent stays down
            break;
        if (!chance_check(mem_s16(0x80152860 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39))))
            break;
        if (self->meter_flags & meter_flags::FinisherMode)
            break;
        ai_set_mode(ai_mode::Taunt);  // taunt (No Mercy's Taunt)
        return;
    case 17: case 18:
        if (!chance_check(mem_s32(block + 0x20)))
            break;
        if ((f64)mem_f32(block + 0x60) < 160.0) {  // perceived distance
            ai_pick_mode_weighted(0x80152820);  // weighted mode list
            return;
        }
        break;
    case 26: case 27:
        ai_decide_wait_or_engage();
        return;
    default: {
        if ((u32)(mem_u8(A_AI_TRAIT_38) - 2) < 2 && chance_check(200)) {  // armed trait at 2 / 3
            s32 found = 0;
            for (s32 i = 0; i < 10; i++)
                if (mem_s16(history + 2u * (u32)i) == ai_mode::HeadForRing) { found = 1; break; }
            if (!found) {
                for (s32 i = 0; i < 10; i++)
                    if (mem_s16(history + 2u * (u32)i) == ai_mode::HeadForRingAlternate) { found = 1; break; }
                if (!found) {
                    ai_set_mode(ai_mode::DropOffApron);  // round the floor (No Mercy's DropOffApron)
                    return;
                }
            }
        }
        if (200.0 < (f64)mem_f32(block + 0x60)) {
            if (chance_check(mem_s16(0x80152860 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39)))) {
                s32 found = 0;
                for (s32 i = 0; i < 5; i++)
                    if (mem_s16(history + 2u * (u32)i) == ai_mode::Taunt) { found = 1; break; }
                if (!found) {
                    ai_set_mode(ai_mode::Taunt);
                    return;
                }
            }
            keen = trait_flag2 ? 600 : 300;
        } else {
            keen = trait_flag2 ? 400 : 200;
        }
        break;
    }
    }
    if (chance_check(mem_s32(block + 0x20))) {
        if (mem_s32(block + 0x48) == 15) {
            if (self->meter_flags & meter_flags::FinisherMode) {
                if (chance_check(keen) && (mem_u16(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x1000) && ai_try_corner_climb())
                    return;
                if (self->role_flags & role_flags::Legal) {
                    ai_set_mode(ai_mode::HeadForRing);
                    return;
                }
            }
            if (chance_check(mem_s32(block + 0x20)) && chance_check(keen)) {
                u32 move_bits = mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_a));
                if ((move_bits & 0x40040) == 0x40040) {
                    if (!chance_check(500)) {
                        ai_set_mode(ai_mode::RunAtCarriedOpponent);  // No Mercy's RunAtCarriedOpponent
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
                    if ((mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x28000000) == 0x28000000) {
                        if (!chance_check(500)) {
                            ai_set_mode(ai_mode::RunAtCarriedOpponent);
                            return;
                        }
                        if (ai_try_corner_climb())
                            return;
                    } else {
                        if ((mem_u16(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x800) && ai_try_corner_climb())
                            return;
                        if (mem_u16(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x2000) {
                            ai_set_mode(ai_mode::RunAtCarriedOpponent);
                            return;
                        }
                    }
                }
                if (mem_s32(block + 0x48) == 16) {
                    if (mem_u16(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x400) {
                        ai_set_mode(ai_mode::GrappleApproach);  // No Mercy's GrappleApproach
                        return;
                    }
                } else if (self->role_flags & role_flags::Legal) {
                    ai_set_mode(ai_mode::HeadForRing);
                    return;
                }
            }
            if (chance_check(mem_s32(block + 0x20)) && chance_check(keen)) {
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
            if ((f64)mem_f32(block + 0x60) < 160.0 &&
                chance_check(mem_s16(0x80152854 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37)))) {
                if (chance_check(mem_s16(block + 0x3E) * 10))  // perceived spirit
                    ai_pick_mode_weighted(0x80152820);
                else
                    ai_pick_mode_weighted(0x80152834);
                return;
            }
        }
    }
    // Back into the ring.
    if (chance_check(mem_s32(block + 0x20)) && (u32)(mem_u8(A_AI_TRAIT_38) - 2) < 2 && chance_check(500)) {
        s32 found = 0;
        for (s32 i = 0; i < 10; i++)
            if (mem_s16(history + 2u * (u32)i) == ai_mode::HeadForRing) { found = 1; break; }
        if (!found) {
            for (s32 i = 0; i < 10; i++)
                if (mem_s16(history + 2u * (u32)i) == ai_mode::HeadForRingAlternate) { found = 1; break; }
            if (!found) {
                ai_set_mode(ai_mode::DropOffApron);
                return;
            }
        }
    }
    if (self->role_flags & role_flags::Legal)
        ai_set_mode(ai_mode::HeadForRing);  // no return: the run-in check below can set it again
    if (g_match_type & match_type::Singles) {
        // The original walks the records through the g_wrestlers pointer at 0x80175A74.
        for (s32 i = 0; i < 4; i++) {
            const Wrestler *w = &g_wrestlers[i];
            if (((Wrestler *)w)->roster_id == -1)  // an empty slot (No Mercy's roster_id)
                continue;
            if (!(w->role_flags & role_flags::RunIn))
                continue;
            if (w->entrant_flags & entrant_flags::FreshRunIn) {
                ai_set_mode(ai_mode::HeadForRing);
                return;
            }
        }
    }
}

// N64 0x801000FC: the CPU on the apron with the walk flag.
// No Mercy: ai_decide_apron_side (0x800F3D70). Besides the numbers (modes 36 / 42 / 59 / 70 for No
// Mercy's 33 / 35 / 49 / 60, situation 20 for 19, the place_action_flags bits for No Mercy's location 1 / 2 / 4
// and action_flags 1 / 2 / 4):
// - The opponent's partner comes from the pointer 0x801758D8 (No Mercy indexes g_wrestlers by
//   o->partner).
// - In the ring branch No Mercy sets only 33; this game also sets 39 with place_action_flags 0x40, after the 36.
// - The slot 2 / 3 z > 270 check for mode 134 is new.
// - The angle compared with the runner's facing is the s32 word at +12 of line_xz's output (No Mercy
//   (s32)out[7]).
// Steps:
// - Allowed into the ring (illegal_man_may_be_in_ring): by the opponent's place (its partner's, 0x801758D8,
//   while the opponent is legal): in the ring (place_action_flags 0x08) 36 when the CPU is on the apron (0x10)
//   and 39 when it has 0x40 (both can be set); on the floor (0x20) 42 in the same ring zone, else 36.
// - Otherwise, slot 2 / 3 with place_action_flags 0x40 and its point's z beyond 270: mode 134.
// - Then a skill roll looks for another wrestler running (state 3) within 160 whose facing is within
//   284 of the direction to the CPU: 80% (40% for the partner) mode 7.
// - Then the apron walk (70).
// - Against a down / lying opponent (15, 16, 20) or beyond 250: the trait 0x80175B52 chance
//   (0x80152874) to taunt (59), else the list 0x80152868.
// - Within 160 with a skill roll: an opponent targeting the CPU in situation 8 / 11 the trait chances
//   0x80152884 / 0x8015287C for 7; an opponent not in place_action_flags 0x01 within 130 the trait 0x80175AB8
//   chance (0x8015288C), then the trait 0x8016C440 chance (0x80152898) for 6 (not with 0x04), else 1
//   (not with 0x02).
void ai_decide_apron_side() {
    Wrestler *self = wrestler_ptr(mem_u32(A_AI_SELF));     // the CPU
    const Wrestler *o = wrestler_ptr(mem_u32(A_AI_OPP));  // its opponent
    u32 block = mem_u32(A_AI_BLOCK);                        // its AI block
    if (illegal_man_may_be_in_ring(self->slot)) {
        // While the opponent is the legal man, look at its partner (No Mercy's g_ai_opp_partner).
        const Wrestler *target = (o->role_flags & role_flags::Legal) ? wrestler_ptr(mem_u32(A_AI_OPP_PARTNER)) : o;
        u16 target_place = target->place_action_flags;
        if (target_place & place_action_flags::InRing) {  // in the ring
            if (self->place_action_flags & place_action_flags::OnApron)  // the CPU on the apron
                ai_set_mode(ai_mode::HeadForRing);
            if (self->place_action_flags & place_action_flags::RaisedPlace)
                ai_set_mode(ai_mode::HeadForRingFromRaisedPlaceAlternate);
        } else if (target_place & place_action_flags::OnFloor) {  // on the floor
            s32 zone = ring_zone_of(&target->point_120);
            ai_set_mode(mem_s16(block + 0x42) != zone ? ai_mode::HeadForRing : ai_mode::DropOffApron);  // its own ring zone
        }
        return;
    }
    if (((u16)self->slot & 2) && (self->place_action_flags & place_action_flags::RaisedPlace)) {
        if (270.0 < (f64)mem_f32(A_AI_SELF_POINT_Z)) {  // z of the CPU's point copy (0x8016C190)
            ai_set_mode(ai_mode::WalkDownFromRaisedPlace);
            return;
        }
    }
    if (chance_check(mem_s32(block + 0x20))) {
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
        // The original walks the records through the g_wrestlers pointer at 0x80175A74.
        for (s32 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            if (w->slot == self->slot)
                continue;
            if (w->state != state::Running)
                continue;
            s32 out[4];  // dx, xz length, dz (f32) and the angle (s32)
            f32 dist = line_xz(&w->point_120, &self_point, out);
            if (!((f64)dist < 160.0))
                continue;
            if (abs_i(angle_diff(out[3], w->facing)) >= 284)
                continue;
            const Wrestler *partner = wrestler_ptr(mem_u32(A_AI_PARTNER));  // No Mercy's g_ai_partner
            if (chance_check(w->slot == partner->slot ? 400 : 800)) {
                ai_set_mode(ai_mode::ShortBlockHold);
                return;
            }
        }
    }
    if (ai_apron_walk()) {
        ai_set_mode(ai_mode::WalkRandomlyByZone);  // No Mercy's WalkRandomlyByZone
        return;
    }
    s32 situation = mem_s32(block + 0x48);
    f64 dist = (f64)mem_f32(block + 0x60);
    if ((u32)(situation - 15) < 2 || situation == 20 || 250.0 < dist) {
        if (chance_check(mem_s16(0x80152874 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39)))) {
            // Counts state 0x1B in the opponent's last 16 states (0x80175798, s16[4][16]); the test is
            // count >= 0, always true, so a passed roll always taunts.
            s32 n = 0;
            u32 history = A_STATE_HISTORY + 32u * (u32)(s32)o->slot;
            for (s32 i = 0; i < 16; i++)
                n += mem_s16(history + 2u * (u32)i) == state::Taunt;
            if (n >= 0) {
                ai_set_mode(ai_mode::Taunt);
                return;
            }
        }
        ai_pick_mode_weighted(0x80152868);
        return;
    }
    if (!(dist < 160.0))
        return;
    if (!chance_check(mem_s32(block + 0x20)))
        return;
    if (o->opponent == self->slot) {
        s32 situation_reread = mem_s32(block + 0x48);
        if (situation_reread == 8) {
            if (chance_check(mem_s16(0x80152884 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35)))) {
                ai_set_mode(ai_mode::ShortBlockHold);
                return;
            }
        } else if (situation_reread == 11) {
            if (chance_check(mem_s16(0x8015287C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_36)))) {
                ai_set_mode(ai_mode::ShortBlockHold);
                return;
            }
        }
    }
    if (o->place_action_flags & place_action_flags::Busy)
        return;
    if (!((f64)mem_f32(block + 0x68) < 130.0))  // the distance to the opponent
        return;
    if (!chance_check(mem_s16(0x8015288C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37))))
        return;
    if (chance_check(mem_s16(0x80152898 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34)))) {
        if (!(o->place_action_flags & place_action_flags::Aerial))
            ai_set_mode(ai_mode::Strike);
    } else if (!(o->place_action_flags & 0x02)) {
        ai_set_mode(ai_mode::EngageNearbyOpponent);
    }
}

// N64 0x80101110: the where-class 0x400 decider: the CPU and its opponent both on the floor.
// No Mercy: ai_decide_floor (0x800F49C8). Besides the numbers (state 138 for 0x81, g_match_type
// 0x10000 for 0x8000, the corner distances at AI block +0x74 for +0x6C):
// - The ring corners are an (x, z) table with an 8-byte stride (0x80153BF0) where No Mercy reads
//   Vec3s; the corner's y is never set (line_xz reads only x and z).
// - The armed-runner check is written out in the body here (No Mercy calls ai_vs_runner_armed), and
//   its angle is the s32 word at +12 of line_xz's output.
// Steps:
// - The tag reach and extra checks first.
// - In state 138 (No Mercy's carry, 0x81): beyond 130 of the corner of its own quarter, hold the
//   d-pad toward that corner.
// - Otherwise the floor time-out, the tag partner and help checks.
// - An armed runner coming at it (situation 2 with weapon_flags 0x01, facing within 170): a skill roll
//   for 106, else list 0x801527A4.
// - Against a finisher-mode opponent ai_decide_change_area, ai_decide_floor_b, else
//   ai_decide_standing.
void ai_decide_floor() {
    if (ai_tag_reach_check() && ai_tag_reach())
        return;
    if ((g_match_type & match_type::TripleThreat) && ai_tag_extra())
        return;
    Wrestler *self = wrestler_ptr(mem_u32(A_AI_SELF));  // the CPU
    if (self->state == state::CarryAttacker) {
        u32 block = mem_u32(A_AI_BLOCK);
        s32 quarter = mem_s16(block + 0x40);  // its ring quarter
        if (130.0 < (f64)mem_f32(block + 0x74 + 4u * (u32)quarter)) {  // distance to that corner
            Vec3 corner;
            corner.x = mem_f32(A_RING_CORNERS + 8u * (u32)quarter);
            corner.y = 0.0f;  // ? the original leaves this stack word unset; the callee does not read it
            corner.z = mem_f32(A_RING_CORNERS_Z + 8u * (u32)mem_s16(block + 0x40));
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
            s32 dir = dir8_to(&self_point, &corner);  // dir8_to
            block = mem_u32(A_AI_BLOCK);
            mem_w16(block + 0x0C, mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir));  // held: the d-pad bits for that direction
        }
        return;
    }
    if (ai_decide_floor_timeout())
        return;
    if (ai_focus_switch_check())
        return;
    if (ai_tag_help_check())
        return;
    // An armed opponent running at the CPU (No Mercy's ai_vs_runner_armed).
    const Wrestler *o = wrestler_ptr(mem_u32(A_AI_OPP));
    s32 acted = 0;
    if ((o->weapon_flags & weapon_flags::HoldingWeapon) && mem_s32(mem_u32(A_AI_BLOCK) + 0x48) == 2) {
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};  // the opponent's point copy
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
        s32 out[4];
        line_xz(&opp_point, &self_point, out);
        o = wrestler_ptr(mem_u32(A_AI_OPP));
        if (abs_i(angle_diff(out[3], o->facing)) < 170) {
            if (chance_check(mem_s32(mem_u32(A_AI_BLOCK) + 0x20)))
                ai_set_mode(ai_mode::ReplyToRunner);
            else
                ai_pick_mode_weighted(A_AI_LIST_VS_ARMED_RUNNER);
            acted = 1;
        }
    }
    if (acted)
        return;
    o = wrestler_ptr(mem_u32(A_AI_OPP));
    if ((o->meter_flags & meter_flags::FinisherMode) && ai_decide_change_area())  // No Mercy's ai_decide_change_area
        return;
    if (ai_decide_floor_b())
        return;
    ai_decide_standing();  // No Mercy's ai_decide_standing
}

// N64 0x80101A68: the where-class 0x80 decider: the CPU on the apron, its opponent in the raised place
// (place_action_flags 0x40).
// Not No Mercy's ai_decide_apron_vs_apron (0x800F473C): that one is this game's 0x80100BD0. Only the over-the-top
// check and ai_decide_tag at the start are the same.
// Steps:
// - Over-the-top rules send a legal man back (36); then ai_decide_tag.
// - With the walk flag (AI block +0x88 0x20), when the CPU may not act, is slot 2 / 3 in ring quarter
//   0, and the opponent is legal and not after it while the opponent's partner (0x801758D8) has
//   place_action_flags 0x10 and ring_zone 2 / 3 (slots 0 / 1's half, as in ai_tag_reach): the apron walk (70), else
//   nothing.
// - Otherwise, in the opponent's ring zone, a skill roll: beyond 160 mode 133; by the opponent's
//   situation:
//   - 8 / 11: mode 7, except a 35% roll sends a legal man back (36);
//   - 17 / 18: mode 6;
//   - 15 / 16 / 20: mode 133;
//   - else the trait 0x80175AB8 chance (0x80152590) for 6, else 133.
// - In another zone without the walk flag: armed (weapon_flags 0x01) 36, else the trait 0x80175B52 chance
//   (0x801525B0) for 59, else 36.
void ai_decide_apron_vs_area40() {
    Wrestler *self = wrestler_ptr(mem_u32(A_AI_SELF));  // the CPU
    if ((g_match_rules & match_rules::OverTheTop) && (self->role_flags & role_flags::Legal)) {
        ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    if (ai_decide_tag())
        return;
    u32 block = mem_u32(A_AI_BLOCK);
    if ((mem_u8(block + 0x88) & 0x20) && !wrestler_may_act(self)) {
        u16 slot = (u16)self->slot;
        const Wrestler *o = wrestler_ptr(mem_u32(A_AI_OPP));
        if ((slot & 2) && mem_s16(block + 0x40) == 0 && (o->role_flags & role_flags::Legal) && o->opponent != (s16)slot) {
            const Wrestler *opp_partner = wrestler_ptr(mem_u32(A_AI_OPP_PARTNER));  // the opponent's partner
            if ((opp_partner->place_action_flags & place_action_flags::OnApron) && ((u16)opp_partner->ring_zone & 0x02)) {  // zones 2 / 3
                if (ai_apron_walk())
                    ai_set_mode(ai_mode::WalkRandomlyByZone);
                return;
            }
        }
    }
    block = mem_u32(A_AI_BLOCK);
    if (mem_s16(block + 0x42) == mem_s16(block + 0x54)) {  // the same ring zone as the opponent
        if (!chance_check(mem_s32(block + 0x20)))
            return;
        block = mem_u32(A_AI_BLOCK);
        if (!((f64)mem_f32(block + 0x60) < 160.0)) {
            ai_set_mode(ai_mode::WalkToRaisedPlace);
            return;
        }
        switch (mem_s32(block + 0x48)) {  // the opponent's situation
        case 8: case 11:
            if (!chance_check(350)) {
                ai_set_mode(ai_mode::ShortBlockHold);
                return;
            }
            ai_set_mode((self->role_flags & role_flags::Legal) ? ai_mode::HeadForRing : ai_mode::ShortBlockHold);
            return;
        case 17: case 18:
            ai_set_mode(ai_mode::Strike);
            return;
        case 15: case 16: case 20:
            ai_set_mode(ai_mode::WalkToRaisedPlace);
            return;
        default:
            if (chance_check(mem_s16(A_AI_AREA40_T37_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37))))
                ai_set_mode(ai_mode::Strike);
            else
                ai_set_mode(ai_mode::WalkToRaisedPlace);
            return;
        }
    }
    if (mem_u8(block + 0x88) & 0x20)
        return;
    if (self->weapon_flags & weapon_flags::HoldingWeapon) {  // armed
        ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    if (chance_check(mem_s16(A_AI_AREA40_T39_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39))))
        ai_set_mode(ai_mode::Taunt);
    else
        ai_set_mode(ai_mode::HeadForRing);
}

// N64 0x8010325C: the where-class 0x8000 decider: the CPU and its opponent both in the raised place
// (place_action_flags 0x40). Not No Mercy's ai_think (0x800FC810, the ladder match's decision), whose name it had
// until 2026-12-09; nothing of that is here. This one has the shape of
// ai_decide_floor's tail (the armed-runner check, ai_decide_change_area, ai_decide_floor_b,
// ai_decide_standing).
// Steps:
// - end_flags 0x01: mode 45. Then ai_decide_tag.
// - The walk-flag block of ai_decide_apron_vs_area40 (no quarter check here): its point's z beyond
//   270 mode 134, else the apron walk (70), else nothing.
// - Otherwise, unless in finisher mode (meter_flags 0x04) or 44 is among the last ten modes, a chance
//   from 0x80152998 by trait 0x80175B68 (halved against a down opponent, 15 / 16 / 20) for mode 39.
// - Then the armed-runner check (106 / list 0x801527A4), against a finisher-mode opponent
//   ai_decide_change_area, ai_decide_floor_b, else ai_decide_standing.
void ai_decide_area40_vs_area40() {
    Wrestler *self = wrestler_ptr(mem_u32(A_AI_SELF));  // the CPU
    if (self->end_flags & end_flags::Out) {
        ai_set_mode(ai_mode::LeaveRaisedPlaceToFloor);
        return;
    }
    if (ai_decide_tag())
        return;
    u32 block = mem_u32(A_AI_BLOCK);
    if ((mem_u8(block + 0x88) & 0x20) && !wrestler_may_act(self)) {
        u16 slot = (u16)self->slot;
        const Wrestler *o = wrestler_ptr(mem_u32(A_AI_OPP));
        if ((slot & 2) && (o->role_flags & role_flags::Legal) && o->opponent != (s16)slot) {
            const Wrestler *opp_partner = wrestler_ptr(mem_u32(A_AI_OPP_PARTNER));  // the opponent's partner
            if ((opp_partner->place_action_flags & place_action_flags::OnApron) && ((u16)opp_partner->ring_zone & 0x02)) {  // zones 2 / 3
                if (270.0 < (f64)mem_f32(A_AI_SELF_POINT_Z)) {  // z of the CPU's point copy
                    ai_set_mode(ai_mode::WalkDownFromRaisedPlace);
                    return;
                }
                if (ai_apron_walk())
                    ai_set_mode(ai_mode::WalkRandomlyByZone);
                return;
            }
        }
    }
    block = mem_u32(A_AI_BLOCK);
    s32 chance = (s16)mem_u16(0x80152998 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38));
    s32 situation = mem_s32(block + 0x48);
    if (situation >= 15 && (situation < 17 || situation == 20))  // the opponent down / lying
        chance = chance / 2;
    if (!(self->meter_flags & meter_flags::FinisherMode)) {
        s32 found = 0;
        u32 history = A_AI_MODE_HISTORY + 20u * (u32)(s32)self->slot;  // this slot's last ten modes
        for (s32 i = 0; i < 10; i++)
            if (mem_s16(history + 2u * (u32)i) == ai_mode::LeaveRingTowardRaisedPlace) { found = 1; break; }
        if (!found && chance_check(chance)) {
            ai_set_mode(ai_mode::HeadForRingFromRaisedPlaceAlternate);
            return;
        }
    }
    // An armed opponent running at the CPU (No Mercy's ai_vs_runner_armed), as in ai_decide_floor.
    const Wrestler *o = wrestler_ptr(mem_u32(A_AI_OPP));
    s32 acted = 0;
    if ((o->weapon_flags & weapon_flags::HoldingWeapon) && mem_s32(mem_u32(A_AI_BLOCK) + 0x48) == 2) {
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};  // the opponent's point copy
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
        s32 out[4];
        line_xz(&opp_point, &self_point, out);
        o = wrestler_ptr(mem_u32(A_AI_OPP));
        if (abs_i(angle_diff(out[3], o->facing)) < 170) {
            if (chance_check(mem_s32(mem_u32(A_AI_BLOCK) + 0x20)))
                ai_set_mode(ai_mode::ReplyToRunner);
            else
                ai_pick_mode_weighted(A_AI_LIST_VS_ARMED_RUNNER);
            acted = 1;
        }
    }
    if (acted)
        return;
    o = wrestler_ptr(mem_u32(A_AI_OPP));
    if ((o->meter_flags & meter_flags::FinisherMode) && ai_decide_change_area())
        return;
    if (ai_decide_floor_b())
        return;
    ai_decide_standing();
}

// N64 0x8010355C: the tag deciders in order (1 when one acted): ai_focus_switch_check,
// ai_tag_help_check, ai_tag_reach_check then ai_tag_reach, and with g_match_type 0x10000 ai_tag_extra.
// No Mercy: ai_decide_tag (0x800F4B30). The ai_tag_extra mask is 0x10000 (No Mercy 0x8000).
s32 ai_decide_tag() {
    if (ai_focus_switch_check())
        return 1;
    if (ai_tag_help_check())
        return 1;
    if (ai_tag_reach_check() && ai_tag_reach())
        return 1;
    if (!(g_match_type & match_type::TripleThreat))
        return 0;
    return ai_tag_extra() ? 1 : 0;
}

// N64 0x801035DC: whether to switch focus to another wrestler (presses C-right through
// ai_press_focus_switch, No Mercy's ai_press_focus_switch; 1 when it pressed).
// No Mercy: ai_focus_switch_check (0x800F4BAC). What differs:
// - Type bits 0x100 / 0x10400 / 0x400 (No Mercy 0x1000 / 0xC000 / 0x4000).
// - No type 0x20000 check before the finished-CPU test; no ai_one_fall_left test.
// - The final chance loop runs only inside the 0x10400 block (No Mercy: types 0x8C000, after it); the
//   loop does not skip role_flags 0x04 wrestlers.
// - The downed situations are 15 / 16 / 20 (No Mercy 15 / 16 / 19).
// - The partner comes from a global pointer (No Mercy indexes g_wrestlers by self->partner).
// Steps:
// - One-on-one with allies (type 0x100):
//   - the legal man (role_flags 0x08) at an opponent neither legal nor in the ring (place_action_flags 0x08);
//   - with role_flags 0x01 and the slot ^ 1 wrestler loaded with role_flags / entrant_flags 0x02, not the
//     opponent, and no partner hold (partner_hold_flags 0x03);
//   - with role_flags 0x02 at a non-legal opponent whose situation is 15, 16 or 20.
// - Otherwise: a finished CPU (end_flags 0x01) switches to anyone else finished or within 160.
// - At a finished opponent: off the floor (place_action_flags 0x20) or beyond 160.
// - Someone else being lifted or carried (states 0x89 / 0x8B); 0 when that is the CPU, its opponent or
//   its partner.
// - Then only in types 0x10400:
//   - in 0x400 an opponent in state 167 or with entrant_flags 0x01;
//   - with AI flags 0x40 (not with where-class 0x02) an opponent on the floor;
//   - then a chance from the first other free wrestler within 160 (1000 unless it faces the CPU, 800
//     when it targets the CPU, else 400; halved against a downed opponent), or 1000 for one on the
//     apron within 200 with AI flags 0x40 and the CPU in the ring; rolled beyond 160 of the opponent.
s32 ai_focus_switch_check() {
    // The AI's Wrestler pointers are N64 addresses into the wrestler table (0x8016C450).
    auto ptr = [](u32 a) { return &g_wrestlers[(mem_u32(a) - A_WRESTLERS) / 788u]; };
    Wrestler *self = ptr(A_AI_SELF);  // the CPU being updated (No Mercy's g_ai_self)
    Wrestler *o = ptr(A_AI_OPP);  // its opponent (No Mercy's g_ai_opp)
    u32 block = mem_u32(A_AI_BLOCK);  // the CPU's AI block
    // The CPU's copy of its point_120 (No Mercy's A_AI_SELF_POINT); the original passes its address.
    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
    auto press = []() {
        ai_press_focus_switch();  // presses C-right (No Mercy's ai_press_focus_switch)
        return 1;
    };
    if (g_match_type & match_type::Singles) {  // one-on-one with allies
        if ((self->role_flags & role_flags::Legal) && !(o->role_flags & role_flags::Legal) && !(o->place_action_flags & place_action_flags::InRing))
            return press();
        if (self->role_flags & role_flags::RingsideAlly) {
            s32 mate_slot = (s16)(self->slot ^ 1);
            // The original indexes the table (through the pointer at 0x80175A74) without a check.
            if ((u32)mate_slot >= 4)
                VP_UNDECOMPILED("slot ^ 1 outside the wrestler table");
            Wrestler *mate = &g_wrestlers[mate_slot];
            if (mate->roster_id != -1 && (mate->role_flags & role_flags::RunIn) && (mate->entrant_flags & entrant_flags::FreshRunIn) &&
                self->opponent != mate_slot && !(self->partner_hold_flags & hold_flags::InHold))
                return press();
        }
        if (!(self->role_flags & role_flags::RunIn))
            return 0;
        if (o->role_flags & role_flags::Legal)
            return 0;
        s32 situation = mem_s32(block + 0x48);  // the opponent's situation
        if (situation == 15 || situation == 16 || situation == 20)
            return press();
        return 0;
    }
    if (self->end_flags & end_flags::Out) {
        for (s32 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            if (w->roster_id == -1 || w->slot == self->slot || w->slot == o->slot)
                continue;
            if (w->end_flags & end_flags::Out)
                return press();
            if ((f64)line_xz(&self_point, &w->point_120, nullptr) < 160.0)
                return press();
        }
        return 0;
    }
    if (o->end_flags & end_flags::Out) {
        if (!(self->place_action_flags & place_action_flags::OnFloor))
            return press();
        if ((f64)mem_f32(block + 0x60) > 160.0)  // the perceived distance to the opponent
            return press();
    }
    Wrestler *partner = ptr(A_AI_PARTNER);  // its partner
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)
            continue;
        if (w->state != state::RearHoldDefender && w->state != state::CarryDefender)  // carried
            continue;
        if (w->slot == self->slot || w->slot == o->slot)
            return 0;
        if (w->slot != partner->slot)
            return press();
        return 0;
    }
    if (!(g_match_type & (match_type::Elimination | match_type::TripleThreat)))
        return 0;
    if (g_match_type & match_type::Elimination) {
        if (o->state == state::RunIn)  // (No Mercy's RunIn is 163)
            return press();
        if (o->entrant_flags & entrant_flags::NextEntrantPending)
            return press();
    }
    if (mem_u8(block + 0x88) & 0x40) {  // AI flags 0x40 (No Mercy: over-the-top rules)
        if (mem_u16(block + 0x8A) & 2)  // where-class
            return 0;
        if (o->place_action_flags & place_action_flags::OnFloor)
            return press();
    }
    s32 chance = 0;
    for (s32 i = 0; i < 4 && chance == 0; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1 || w->slot == self->slot || w->slot == o->slot)
            continue;
        if (w->hold_flags & hold_flags::InHold)  // held (No Mercy's action_flags 0xC0)
            continue;
        if (w->state != state::RunIn && !(w->entrant_flags & entrant_flags::NextEntrantPending) &&
            (f64)line_xz(&self_point, &w->point_120, nullptr) < 160.0) {
            if (!ai_faced_by(self, w))
                chance = 1000;
            else
                chance = (w->opponent == self->slot) ? 800 : 400;
            s32 situation = mem_s32(block + 0x48);
            if (situation == 15 || situation == 16 || situation == 20)
                chance /= 2;
        }
        if ((f64)line_xz(&self_point, &w->point_120, nullptr) < 200.0 && (mem_u8(block + 0x88) & 0x40) &&
            (self->place_action_flags & place_action_flags::InRing) && (w->place_action_flags & place_action_flags::OnApron))
            chance = 1000;
    }
    if (!((f64)mem_f32(block + 0x60) > 160.0))
        return 0;
    if (!chance_check(chance))
        return 0;
    return press();
}

// N64 0x80103B98: whether to switch focus (C-right through ai_press_focus_switch; 1 when it pressed)
// to help in a tag match (type 0x200), not while the opponent is carried (0x89 / 0x8B).
// No Mercy: ai_tag_help_check (0x800F51E4). What differs:
// - Type 0x200 (No Mercy 0x2000), legal role_flags 0x08 (No Mercy 0x10), hold partner_hold_flags 0x03 (No
//   Mercy 0xC0).
// - A whole second apron block for the CPU with place_action_flags 0x40 and slot bit 0x02 that No Mercy does not
//   have.
// - The in-ring tests on the opponent's partner use 0x48 (ring or 0x40) where No Mercy tests the ring
//   only.
// Steps, without the free-for-all tag rule (0x40):
// - The CPU on the apron (place_action_flags 0x10), not legal: at a legal opponent in the ring with the
//   opponent's partner on the apron in the same zone within 160 (and no partner hold); at a non-legal
//   opponent unless it stands on the apron in the same zone within 160 (then only with the partner
//   hold).
// - The CPU with place_action_flags 0x40 and slot bit 0x02, not legal: the same tests with 0x50 for the apron,
//   but with the partner hold (near the non-legal opponent or not) only while the partner lacks 0x40.
// - The CPU in the ring: legal, at an opponent on the floor while its partner is not, or a non-legal
//   one; at a non-legal opponent off the ring unless its partner is on the floor; in the ring when its
//   partner has 0x48. Not legal, at a legal opponent on the floor with its partner 0x48.
// Then (and under rule 0x40):
// - After a skill roll, in the ring with no partner hold and the opponent's partner off the floor,
//   beyond 160 of the opponent: a chance from the opponent's partner within 160 (700 unless it faces
//   the CPU, 500 when it targets the CPU, else 250).
s32 ai_tag_help_check() {
    auto ptr = [](u32 a) { return &g_wrestlers[(mem_u32(a) - A_WRESTLERS) / 788u]; };
    if (!(g_match_type & match_type::Tag))  // tag match
        return 0;
    Wrestler *o = ptr(A_AI_OPP);  // the opponent
    if (o->state == state::RearHoldDefender || o->state == state::CarryDefender)  // carried
        return 0;
    Wrestler *self = ptr(A_AI_SELF);  // the CPU
    u32 block = mem_u32(A_AI_BLOCK);
    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
    auto press = []() {
        ai_press_focus_switch();
        return 1;
    };
    if (!(g_match_rules & match_rules::NoTag)) {
        // On the apron, not legal.
        if ((self->place_action_flags & place_action_flags::OnApron) && !(self->role_flags & role_flags::Legal)) {
            if (o->role_flags & role_flags::Legal) {
                if ((o->place_action_flags & place_action_flags::InRing) && !(self->partner_hold_flags & hold_flags::InHold)) {
                    Wrestler *opp_partner = ptr(A_AI_OPP_PARTNER);
                    if ((opp_partner->place_action_flags & place_action_flags::OnApron) && self->ring_zone == opp_partner->ring_zone &&
                        (f64)line_xz(&self_point, &opp_partner->point_120, nullptr) < 160.0)
                        return press();
                }
            } else {
                if (!(o->place_action_flags & place_action_flags::OnApron))
                    return press();
                if (self->ring_zone != o->ring_zone)
                    return press();
                if (!((f64)mem_f32(block + 0x60) < 160.0))
                    return press();
                if (!(self->partner_hold_flags & hold_flags::InHold))
                    return 0;
                return press();
            }
        }
        // ? place_action_flags 0x40 with slot bit 0x02, not legal: a place No Mercy's code has no branch for.
        if ((self->place_action_flags & place_action_flags::RaisedPlace) && (self->slot & 2) && !(self->role_flags & role_flags::Legal)) {
            if (o->role_flags & role_flags::Legal) {
                if ((o->place_action_flags & place_action_flags::InRing) && !(self->partner_hold_flags & hold_flags::InHold)) {
                    Wrestler *opp_partner = ptr(A_AI_OPP_PARTNER);
                    if ((opp_partner->place_action_flags & (place_action_flags::OnApron | place_action_flags::RaisedPlace)) &&
                        self->ring_zone == opp_partner->ring_zone &&
                        (f64)line_xz(&self_point, &opp_partner->point_120, nullptr) < 160.0)
                        return press();
                }
            } else {
                if ((o->place_action_flags & (place_action_flags::OnApron | place_action_flags::RaisedPlace)) && self->ring_zone == o->ring_zone &&
                    (f64)mem_f32(block + 0x60) < 160.0) {
                    if (!(self->partner_hold_flags & hold_flags::InHold))
                        return 0;
                } else if (!(self->partner_hold_flags & hold_flags::InHold)) {
                    return press();
                }
                if (!(ptr(A_AI_PARTNER)->place_action_flags & place_action_flags::RaisedPlace))  // the partner
                    return press();
            }
        }
        // In the ring.
        if (self->place_action_flags & place_action_flags::InRing) {
            if (self->role_flags & role_flags::Legal) {
                if (o->place_action_flags & place_action_flags::OnFloor) {
                    if (!(ptr(A_AI_OPP_PARTNER)->place_action_flags & place_action_flags::OnFloor))
                        return press();
                    if (!(o->role_flags & role_flags::Legal))
                        return press();
                    return 0;
                }
                if (!(o->role_flags & role_flags::Legal)) {
                    if (!(o->place_action_flags & place_action_flags::InRing)) {
                        if (ptr(A_AI_OPP_PARTNER)->place_action_flags & place_action_flags::OnFloor)
                            return 0;
                        return press();
                    }
                    if (ptr(A_AI_OPP_PARTNER)->place_action_flags & (place_action_flags::InRing | place_action_flags::RaisedPlace))
                        return press();
                }
            } else if ((o->role_flags & role_flags::Legal) && (o->place_action_flags & place_action_flags::OnFloor) && (ptr(A_AI_OPP_PARTNER)->place_action_flags & (place_action_flags::InRing | place_action_flags::RaisedPlace))) {
                return press();
            }
        }
    }
    if (!chance_check(mem_s32(block + 0x20)))  // the CPU's skill
        return 0;
    if (self->partner_hold_flags & hold_flags::InHold)
        return 0;
    if (!(self->place_action_flags & place_action_flags::InRing))
        return 0;
    Wrestler *opp_partner = ptr(A_AI_OPP_PARTNER);
    if (opp_partner->place_action_flags & place_action_flags::OnFloor)
        return 0;
    s32 chance = 0;
    if ((f64)line_xz(&self_point, &opp_partner->point_120, nullptr) < 160.0) {
        if (!ai_faced_by(self, opp_partner))
            chance = 700;
        else
            chance = (opp_partner->opponent == self->slot) ? 500 : 250;
    }
    if (!((f64)mem_f32(block + 0x60) > 160.0))
        return 0;
    if (!chance_check(chance))
        return 0;
    return press();
}

// N64 0x80104148: whether the tag deciders should run (1).
// - In a tag match (type 0x200): always under the free-for-all rule (0x40) or for a man not legal
//   (role_flags 0x08).
// - Then in a one-on-one match (type 0x100): with role_flags 0x01 when anyone else loaded has role_flags and
//   entrant_flags 0x02; with role_flags 0x02 when the CPU has entrant_flags 0x02 or anyone else has both.
// No Mercy: ai_tag_reach_check (0x800F5614). Type bits 0x200 / 0x100 (No Mercy 0x2000 / 0x1000) and
// legal role_flags 0x08 (No Mercy 0x10); otherwise no difference found.
s32 ai_tag_reach_check() {
    Wrestler *self = &g_wrestlers[(mem_u32(A_AI_SELF) - A_WRESTLERS) / 788u];  // the CPU
    if ((g_match_type & match_type::Tag) && ((g_match_rules & match_rules::NoTag) || !(self->role_flags & role_flags::Legal)))
        return 1;
    if (!(g_match_type & match_type::Singles))
        return 0;
    auto other_marked = [self]() {
        for (s32 i = 0; i < 4; i++) {
            Wrestler *other = &g_wrestlers[i];
            if (i == self->slot || other->roster_id == -1 || !(other->role_flags & role_flags::RunIn))
                continue;
            if (other->entrant_flags & entrant_flags::FreshRunIn)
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

// N64 0x801042A4: the tag-team helper (1 when it acted), by ai_tag_position against the partner.
// - 1 (apart): only while the partner or the partner's opponent is below 64 health.
//   - With AI flag 0x20, not allowed into the ring and the partner busy (0x80104A84): on its own
//     team's half (place_action_flags 0x50, z < 300), at an opponent (its partner while legal) on that one's own
//     team's half, mode 131.
//   - Then with the partner hold (partner_hold_flags 0x03; with AI flag 0x20 only when allowed into the ring):
//     with 0x01 at an opponent not held (+0x72 0x03) under where-class 0x8001 a running attack (beyond
//     170, else 50% 6 / 1); a held one with the CPU and the opponent's partner sharing 0x48, or an unheld
//     one, C-right.
//   - Else to the partner: in the ring: 37 from the floor, 39 with 0x40, else 36; under rule 0x100 on
//     the floor: 43 from the ring, 39 / 45 with 0x40, 36 / 42 from the apron by side, else 37; at
//     0x40: 44 from the ring, 37 / 41 from the floor, else 36 / 133.
// - 2-4 (together): with the partner hold.
//   - With 0x01 (not while the partner is in state 0x88 / 0x8A): at an opponent held 0x02 50 for 4
//     else C-right.
//     - 2: with where-class 0x8401, or 0x2000 with the opponent in zone 0 and the CPU's z below the
//       partner's, beyond 170 a running attack (51 when the partner is within 512 of the CPU's angle to the
//       opponent), else 50% 6 / 1, elsewhere 65% 49 else 51.
//     - 4: 50 in another zone, else as 3.
//     - 3: with where-class 0x400 a running attack beyond 170, else 6 / 1, elsewhere 49 / 51.
//   - Without 0x01 (the partner is held): at an opponent holding (0x01) 50 for 4, beyond 170 78 unless
//     the opponent's partner is within 130 and 512 of the angle (6), else 6; not holding, C-right.
// No Mercy: ai_tag_reach (0x800F5770). Modes 131 / 50 / 49 / 51 / 78 / 36 / 37 / 42 / 43 (No Mercy
// 118 / 40 / 39 / 41 / 68 / 33 / 34 / 35 / 36). The apron-walk test also needs place_action_flags 0x50 and z <
// 300 on both the CPU (its point copy) and the target (No Mercy: location 2 on both). The attack
// where-class masks are 0x8001 / 0x8401 / 0x400 (No Mercy 1 / 0x101 / 0x100), and 2 adds a 0x2000
// branch on zone 0 and the z order. The shared-ring test is mask 0x48 (No Mercy 1). Heading to a
// partner in the ring has a third choice, 39 with place_action_flags 0x40; under rule 0x100 (No Mercy 0x4000) a
// partner with place_action_flags 0x40 gets its own branch (44 / 37 / 41 / 36 / 133), and with the partner on
// the floor a CPU at 0x40 gets 39 / 45 by the partner's zone. C-right is ai_press_focus_switch inlined.
s32 ai_tag_reach() {
    auto ptr = [](u32 addr) { return &g_wrestlers[(mem_u32(addr) - A_WRESTLERS) / 788u]; };
    Wrestler *partner = ptr(A_AI_PARTNER);  // the partner
    s32 partner_quadrant = ring_quadrant(partner);
    s32 partner_zone = ring_zone_of(&partner->point_120);
    s32 relation = ai_tag_position(partner->place_action_flags, partner_quadrant, partner_zone);
    Wrestler *self = ptr(A_AI_SELF);  // the CPU
    Wrestler *o = ptr(A_AI_OPP);  // the opponent
    u32 block = mem_u32(A_AI_BLOCK);
    auto press = []() {
        ai_press_focus_switch();  // inlined in the original: the same state 1 / 10 / 82 tests and AI +0x0E = 1
        return 1;
    };
    auto set_mode = [](s32 mode) {
        ai_set_mode(mode);
        return 1;
    };
    // Beyond 170 a running attack (ai_try_running_attack(1)), else 50% mode 6 / 1.
    auto attack_or_engage = [block, set_mode]() {
        if ((f64)mem_f32(block + 0x68) > 170.0) {  // the distance to the opponent
            ai_try_running_attack(1);
            return 1;
        }
        return set_mode(chance_check(500) ? ai_mode::Strike : ai_mode::EngageNearbyOpponent);
    };
    if (relation == 1) {
        if (partner->health >= 64 && ptr(A_AI_PARTNER_OPP)->health >= 64)  // the partner's opponent
            return 0;
        if ((mem_u8(block + 0x88) & 0x20) && !illegal_man_may_be_in_ring(self->slot) && ai_partner_busy() &&
            (self->place_action_flags & (place_action_flags::OnApron | place_action_flags::RaisedPlace)) && (f64)mem_f32(A_AI_SELF_POINT_Z) < 300.0) {  // the CPU's point copy, z
            bool on_their_side = (self->slot & 2) ? !(self->ring_zone & 2) : (self->ring_zone & 2) != 0;
            if (on_their_side) {
                Wrestler *target = (o->role_flags & role_flags::Legal) ? ptr(A_AI_OPP_PARTNER) : o;
                if ((target->place_action_flags & (place_action_flags::OnApron | place_action_flags::RaisedPlace)) && (f64)target->point_120.z < 300.0) {
                    bool on_our_side = (target->slot & 2) ? !(target->ring_zone & 2) : (target->ring_zone & 2) != 0;
                    if (on_our_side)
                        return set_mode(ai_mode::ApronWalkToTag);  // (No Mercy's 118)
                }
            }
        }
        if (!(self->partner_hold_flags & hold_flags::InHold))
            return 0;
        if ((mem_u8(block + 0x88) & 0x20) && !illegal_man_may_be_in_ring(self->slot))
            return 0;
        if (self->partner_hold_flags & hold_flags::Holding) {
            if (!(o->hold_flags & hold_flags::InHold)) {
                if (mem_u16(block + 0x8A) & 0x8001)
                    return attack_or_engage();
            } else if (self->place_action_flags & ptr(A_AI_OPP_PARTNER)->place_action_flags & (place_action_flags::InRing | place_action_flags::RaisedPlace)) {
                return press();
            }
        }
        if (!(o->hold_flags & hold_flags::InHold))
            return press();
        u16 partner_place = partner->place_action_flags;
        if (partner_place & place_action_flags::InRing) {  // the partner in the ring
            u16 self_place = self->place_action_flags;
            if (self_place & place_action_flags::OnFloor)
                return set_mode(ai_mode::HeadForRingAlternate);  // (No Mercy's 34)
            if (self_place & place_action_flags::RaisedPlace)
                return set_mode(ai_mode::HeadForRingFromRaisedPlaceAlternate);
            return set_mode(ai_mode::HeadForRing);  // (No Mercy's 33)
        }
        if (!(g_match_rules & match_rules::FallsCountAnywhere))
            return 0;
        u16 self_place = self->place_action_flags;
        if (partner_place & place_action_flags::OnFloor) {  // the partner on the floor
            if (self_place & place_action_flags::InRing)
                return set_mode(ai_mode::LeaveRingThroughRopes);  // (No Mercy's 36)
            if (self_place & place_action_flags::RaisedPlace)
                return set_mode(partner_zone != ring_side::Far ? ai_mode::HeadForRingFromRaisedPlaceAlternate : ai_mode::LeaveRaisedPlaceToFloor);
            if (self_place & place_action_flags::OnApron)
                return set_mode(((partner_zone ^ 2) != self->ring_zone) ? ai_mode::DropOffApron : ai_mode::HeadForRing);  // (No Mercy's DropOffApron 35)
            return set_mode(ai_mode::HeadForRingAlternate);
        }
        if (!(partner_place & place_action_flags::RaisedPlace))
            return 0;
        if (self_place & place_action_flags::InRing)
            return set_mode(ai_mode::LeaveRingTowardRaisedPlace);
        if (self_place & place_action_flags::OnFloor)
            return set_mode(mem_s16(block + 0x42) != ring_side::Far ? ai_mode::HeadForRingAlternate : ai_mode::HeadForRaisedPlaceAlternate);  // the CPU's own ring zone
        return set_mode(self->ring_zone != ring_side::Far ? ai_mode::HeadForRing : ai_mode::WalkToRaisedPlace);
    }
    if (relation < 2 || relation >= 5)
        return 0;
    u8 partner_hold = self->partner_hold_flags;
    if (!(partner_hold & hold_flags::InHold))
        return 0;
    if (partner_hold & hold_flags::Holding) {
        if (partner->state == state::RearHoldAttacker || partner->state == state::CarryAttacker)  // carrying
            return 0;
        if (o->hold_flags & hold_flags::Held)
            return relation == 4 ? set_mode(ai_mode::Run) : press();  // (No Mercy's Run, 40)
        if (relation == 2) {
            u16 where = mem_u16(block + 0x8A);
            if ((where & 0x8401) ||
                ((where & 0x2000) && o->ring_zone == ring_side::Far && mem_f32(A_AI_SELF_POINT_Z) < partner->point_120.z)) {
                if (!((f64)mem_f32(block + 0x68) > 170.0))
                    return set_mode(chance_check(500) ? ai_mode::Strike : ai_mode::EngageNearbyOpponent);
                s32 line[4];  // ? the 16-byte buffer the distance call fills; +12 read as the angle
                line_xz(&self->point_120, &partner->point_120, line);
                if (abs_i(angle_diff(line[3], mem_s32(block + 0x70))) < 512)  // against the angle to the opponent
                    return set_mode(ai_mode::WalkTowardOpponent);  // (No Mercy's 41)
                ai_try_running_attack(1);
                return 1;
            }
            return set_mode(chance_check(650) ? ai_mode::HeadForOpponent : ai_mode::WalkTowardOpponent);  // 49: No Mercy's 39 here
        }
        if (relation == 4 && mem_s16(block + 0x42) != partner_zone)
            return set_mode(ai_mode::Run);
        if (mem_u16(block + 0x8A) & 0x400)
            return attack_or_engage();
        return set_mode(chance_check(500) ? ai_mode::HeadForOpponent : ai_mode::WalkTowardOpponent);
    }
    if (!(o->hold_flags & hold_flags::Holding))
        return press();
    if (relation == 4)
        return set_mode(ai_mode::Run);
    if (!((f64)mem_f32(block + 0x68) > 170.0))
        return set_mode(ai_mode::Strike);
    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
    s32 line[4];
    if (!((f64)line_xz(&self_point, &ptr(A_AI_OPP_PARTNER)->point_120, line) < 130.0))
        return set_mode(ai_mode::RunInDirection);  // (No Mercy's 68)
    if (abs_i(angle_diff(line[3], mem_s32(block + 0x70))) < 512)
        return set_mode(ai_mode::Strike);
    return set_mode(ai_mode::RunInDirection);
}

// N64 0x80104A84: whether the partner is busy: in the ring (place_action_flags 0x08) and in state 69, in state 73
// at step 5, or in 88 / 102 / 104, with its move's flags 0x600 (the word at 0x800A4ADC in the
// partner's 32-byte move record, 17536 bytes per slot); state 69 always.
// No Mercy: ai_partner_busy (0x800F5D9C). The same with this game's numbers:
// - states 69 / 73 / 88 / 102 / 104 for No Mercy's 66 / 70 / 85 / 93 / 95;
// - move records of 32 bytes at 0x800A4ADC, 17536 per slot (No Mercy 36 bytes at +0x20, 19728 per slot).
s32 ai_partner_busy() {
    Wrestler *partner = &g_wrestlers[(mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 788u];  // the partner
    if (!(partner->place_action_flags & place_action_flags::InRing))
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
    return (mem_u32(A_MOVESET_FLAGS + (u32)((s32)partner->move_num * 32 + (s32)partner->slot * 17536)) & 0x600) ? 1 : 0;
}

// N64 0x80104B3C: with the opponent held (+0x72 0x03) and it or the third wrestler (the first loaded
// one that is neither) below 64 health (1 when it acted):
// - At an opponent held 0x02, not carried (0x89 / 0x8B): C-right.
// - Else by ai_tag_position against the opponent:
//   - 1: to it. In the ring: 37 from the floor, 39 with place_action_flags 0x40, else 36; under rule 0x100 on
//     the floor: 43 from the ring, 39 / 45 with 0x40 by its zone, 36 / 42 from the apron by side, else
//     37; at 0x40: 44 from the ring, 37 / 41 from the floor, else 36 / 133.
//   - 2 / 3: beyond 170 mode 78, else 6.
//   - 4: run (50).
// No Mercy: ai_tag_extra (0x800F5E5C). Hold bits on +0x72 0x03 / 0x02 (No Mercy action_flags 0xC0 / 0x80);
// modes 37 / 36 / 43 / 42 / 78 / 50 (No Mercy 34 / 33 / 36 / 35 / 68 / 40); in the ring a third
// choice 39 with place_action_flags 0x40; on the floor 0x40 gives 39 / 45 (No Mercy has none); a whole branch for
// an opponent with place_action_flags 0x40 (44 / 37 / 41 / 36 / 133); rule 0x100 (No Mercy 0x4000). When no third
// wrestler is found the original indexes with a2 as the caller left it (No Mercy starts it at 0).
// C-right is ai_press_focus_switch inlined.
s32 ai_tag_extra() {
    auto ptr = [](u32 addr) { return &g_wrestlers[(mem_u32(addr) - A_WRESTLERS) / 788u]; };
    Wrestler *o = ptr(A_AI_OPP);  // the opponent
    if (!(o->hold_flags & hold_flags::InHold))  // held (No Mercy's action_flags 0xC0)
        return 0;
    Wrestler *self = ptr(A_AI_SELF);  // the CPU
    s32 third = -1;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1 || other->slot == self->slot)
            continue;
        if (other->slot != o->slot) {
            third = i;
            break;
        }
    }
    if (o->health >= 64) {
        // ? With no third wrestler the original indexes with register a2 as its caller left it.
        if ((u32)third >= 4)
            VP_UNDECOMPILED("no third wrestler: index left in a2 by the caller");
        if (g_wrestlers[third].health >= 64)
            return 0;
    }
    if (o->hold_flags & hold_flags::Held) {
        if (o->state == state::RearHoldDefender || o->state == state::CarryDefender)
            return 0;
        ai_press_focus_switch();  // inlined in the original
        return 1;
    }
    u32 block = mem_u32(A_AI_BLOCK);
    s32 mode;
    // The opponent's ring quadrant and zone (AI block +0x52 / +0x54).
    switch (ai_tag_position(o->place_action_flags, mem_s16(block + 0x52), mem_s16(block + 0x54))) {
    case 1: {
        u16 opp_place = o->place_action_flags;
        if (opp_place & place_action_flags::InRing) {
            u16 self_place = self->place_action_flags;
            if (self_place & place_action_flags::OnFloor)
                mode = ai_mode::HeadForRingAlternate;  // (No Mercy's 34)
            else if (self_place & place_action_flags::RaisedPlace)
                mode = ai_mode::HeadForRingFromRaisedPlaceAlternate;
            else
                mode = ai_mode::HeadForRing;  // (No Mercy's 33)
            break;
        }
        if (!(g_match_rules & match_rules::FallsCountAnywhere))
            return 0;
        if (opp_place & place_action_flags::OnFloor) {
            u16 self_place = self->place_action_flags;
            if (self_place & place_action_flags::InRing)
                mode = ai_mode::LeaveRingThroughRopes;  // (No Mercy's 36)
            else if (self_place & place_action_flags::RaisedPlace)
                mode = (mem_s16(block + 0x54) != ring_side::Far) ? ai_mode::HeadForRingFromRaisedPlaceAlternate : ai_mode::LeaveRaisedPlaceToFloor;
            else if (self_place & place_action_flags::OnApron)
                mode = ((s16)(mem_u16(block + 0x54) ^ 2) != self->ring_zone) ? ai_mode::DropOffApron : ai_mode::HeadForRing;  // (No Mercy's DropOffApron 35)
            else
                mode = ai_mode::HeadForRingAlternate;
            break;
        }
        if (!(opp_place & place_action_flags::RaisedPlace))
            return 0;
        u16 self_place = self->place_action_flags;
        if (self_place & place_action_flags::InRing)
            mode = ai_mode::LeaveRingTowardRaisedPlace;
        else if (self_place & place_action_flags::OnFloor)
            mode = (mem_s16(block + 0x42) != ring_side::Far) ? ai_mode::HeadForRingAlternate : ai_mode::HeadForRaisedPlaceAlternate;  // the CPU's own ring zone
        else
            mode = (self->ring_zone != ring_side::Far) ? ai_mode::HeadForRing : ai_mode::WalkToRaisedPlace;
        break;
    }
    case 2: case 3:
        mode = (f64)mem_f32(block + 0x68) > 170.0 ? ai_mode::RunInDirection : ai_mode::Strike;  // (No Mercy's 68 / 6)
        break;
    case 4:
        mode = ai_mode::Run;  // (No Mercy's 40)
        break;
    default:
        return 0;
    }
    ai_set_mode(mode);
    return 1;
}

// N64 0x80104E74: how the CPU relates to a wrestler's place for a tag (`place` its place_action_flags,
// `quadrant` / `zone` its ring quadrant and zone).
// - 2 when both have place_action_flags 0x08 (the ring) or both 0x40.
// - Under rule 0x100: from the floor (0x20), at one also on the floor (otherwise 1):
//   - in another zone 4 in the same quadrant, else 1;
//   - in the same zone 3 (with the byte at 0x800B5D14 equal to 4 and zone 0, only in the same
//     quadrant, else 1).
// - Without it: 1 at one in the ring; both on the floor, in the same zone 1 (with 0x800B5D14 == 4 and
//   zone 0, by the quadrant as below), else 1 in the same quadrant, else 0.
// No Mercy: ai_tag_position (0x800F609C). Location bits 0x08 / 0x20 (No Mercy 1 / 4) and rule 0x100
// (No Mercy 0x4000); a shared place_action_flags 0x40 also returns 2; in the same zone, with the byte at
// 0x800B5D14 equal to 4 and zone 0, the quadrant decides (3 / 1 under the rule, 1 / 0 without),
// where No Mercy returns 3 / 1 for the same zone outright.
s32 ai_tag_position(u16 place, s32 quadrant, s32 zone) {
    u16 self_place = g_wrestlers[(mem_u32(A_AI_SELF) - A_WRESTLERS) / 788u].place_action_flags;  // the CPU's
    u16 both = self_place & place;
    if (both & place_action_flags::InRing)
        return 2;
    if (both & place_action_flags::RaisedPlace)
        return 2;
    if (g_match_rules & match_rules::FallsCountAnywhere) {
        if (!(self_place & place_action_flags::OnFloor))
            return 1;
        if (!(place & place_action_flags::OnFloor))
            return 1;
        u32 block = mem_u32(A_AI_BLOCK);
        if (mem_s16(block + 0x42) != zone)  // the CPU's own ring zone
            return mem_s16(block + 0x40) == quadrant ? 4 : 1;  // its own ring quadrant
        if (mem_u8(A_ARENA_KIND_B5D14) != arena_kind::RaisedPlaceAtFar)  // ? a global byte; 4 makes zone 0 need the quadrant too
            return 3;
        if (zone != ring_side::Far)
            return 3;
        return mem_s16(block + 0x40) == quadrant ? 3 : 1;
    }
    if (place & place_action_flags::InRing)
        return 1;
    if (!(both & place_action_flags::OnFloor))
        return 0;
    u32 block = mem_u32(A_AI_BLOCK);
    if (mem_s16(block + 0x42) == zone) {
        if (mem_u8(A_ARENA_KIND_B5D14) != arena_kind::RaisedPlaceAtFar)
            return 1;
        if (zone != ring_side::Far)
            return 1;
    }
    return mem_s16(block + 0x40) == quadrant ? 1 : 0;
}

// N64 0x80104F7C: the legal man on the floor (role_flags 0x08, place_action_flags 0x20, not finished: end_flags
// 0x01) heads back in (1 when it set a mode) by the count-out setting (s8 at 0x800A4050).
// - Settings 1 / 2: once the counts left (g_countout_left) come within 5 of the trait +38 margin
//   (0x801525C8 / 0x801525D4 by +38, less 1): under 3 counts mode 37 at once, else a chance of
//   1000 / margin: with its own point beyond z 528 mode 37, else 50% 36 or 37.
// - Setting 0: not with the where-class 0x400 in finisher mode (meter_flags 0x04). After its time on the
//   floor (0x80152520, minutes / seconds by slot) passes the trait +38 limit (0x801529A4, under rule
//   0x100 0x801529B4) less 9 seconds, a chance of 500 + 50 per second over: mode 36 at 50% (always
//   with the where-class 0x400), else 37.
// No Mercy: ai_decide_floor_timeout (0x800F6154). No arena check (No Mercy needs g_arena below 10);
// the self point's z limit is 528 (No Mercy 530); otherwise the same logic with this game's flags,
// tables and mode numbers (36 / 37 for No Mercy's 33 / 34).
s32 ai_decide_floor_timeout() {
    const Wrestler *self = g_ai_self;
    if (!(self->role_flags & role_flags::Legal))  // the legal man
        return 0;
    if (!(self->place_action_flags & place_action_flags::OnFloor))  // on the floor
        return 0;
    if (self->end_flags & end_flags::Out)
        return 0;
    u32 block = mem_u32(A_AI_BLOCK);  // the CPU's AI block (No Mercy's A_AI_BLOCK)
    s32 setting = mem_s8(A_COUNTOUT_OPTION);  // the count-out setting (No Mercy's A_COUNTOUT_OPTION)
    s32 mode;
    if (setting == countout::Ten || setting == countout::Twenty) {
        // the count-out margins by trait +38 (0x80175B68, No Mercy's kTraits[8])
        u32 margin_table = (setting == countout::Ten) ? A_AI_COUNTOUT_MARGIN_10 : A_AI_COUNTOUT_MARGIN_20;
        s32 left = mem_s32(A_COUNTOUT_LEFT);  // g_countout_left
        s32 margin = left - (mem_s16(margin_table + 2 * (s32)mem_s8(A_AI_TRAIT_38)) - 1);
        if (margin >= 5)
            return 0;
        if (margin <= 0)
            margin = 1;
        if (left < 3) {
            mode = ai_mode::HeadForRingAlternate;
        } else {
            if (!chance_check(VP_DIV(1000, margin)))
                return 0;
            if (528.0 < (f64)mem_f32(A_AI_SELF_POINT_Z))  // its own point's z (No Mercy's A_AI_SELF_POINT + 8)
                mode = ai_mode::HeadForRingAlternate;
            else
                mode = chance_check(500) ? ai_mode::HeadForRing : ai_mode::HeadForRingAlternate;
        }
    } else if (setting == countout::Off) {
        if ((mem_u16(block + 0x8A) & 0x400) && (self->meter_flags & meter_flags::FinisherMode))  // where-class 0x400 (No Mercy's 0x100), finisher mode
            return 0;
        // the floor time limits (minutes, seconds, frames) by trait +38
        u32 limit = ((g_match_rules & match_rules::FallsCountAnywhere) ? 0x801529B4u : 0x801529A4u) + 3 * (s32)mem_s8(A_AI_TRAIT_38);
        u32 floor_time = A_AI_FLOOR_TIME + 3 * (s32)g_ai_self->slot;  // time on the floor (No Mercy's A_AI_FLOOR_TIME)
        s32 over = (mem_s8(floor_time + 1) - mem_s8(limit + 1)) + 60 * (mem_s8(floor_time) - mem_s8(limit));
        if (over < -9)
            return 0;
        if (!chance_check(over * 50 + 500))
            return 0;
        mode = chance_check((mem_u16(block + 0x8A) & 0x400) ? 1000 : 500) ? ai_mode::HeadForRing : ai_mode::HeadForRingAlternate;
    } else {
        return 0;
    }
    ai_set_mode(mode);
    return 1;
}

// N64 0x801052C0: 1 when the trait picked by the opponent's situation and perceived health is 2:
// against a downed opponent (situation 15) the byte at 0x8016D0A4 below 100 health, 0x80174EF0
// otherwise; else 0x8016C050 below 100, 0x8016C148 otherwise (No Mercy's traits +31 / +30 / +26 / +25
// by place).
// No Mercy: ai_trait_flag2 (0x800F64AC). No difference found.
s32 ai_trait_flag2() {
    u32 block = mem_u32(A_AI_BLOCK);  // the CPU's AI block
    s32 trait;
    if (mem_s32(block + 0x48) == 15) {  // the opponent's situation
        if (mem_s16(block + 0x4C) < 100)  // the opponent's health, perceived
            trait = mem_s8(A_AI_TRAIT_31);  // No Mercy's trait +31
        else
            trait = mem_s8(A_AI_TRAIT_30);  // No Mercy's trait +30
    } else {
        if (mem_s16(block + 0x4C) < 100)
            trait = mem_s8(A_AI_TRAIT_26);  // No Mercy's trait +26
        else
            trait = mem_s8(A_AI_TRAIT_25);  // No Mercy's trait +25
    }
    return trait == 2 ? 1 : 0;
}

// N64 0x801055CC: from the apron at an opponent on the floor below the same ring side (1 when it
// set a mode).
// - Not as the legal man under 4 counts while a count-out setting is on, nor with the opponent beyond
//   z 528, nor on different ring zones.
// - The gap is the difference of the two points along the side: x on even zones, the second
//   component (y, as written) on odd ones.
// - Against a down / dazed / lying opponent (15, 16, 20): beyond 300, with the opponent down longer
//   than a tenth of the gap and the long-dive move bit (attrs +0x34 0x10000), mode 99; within 150 the
//   near dive (mode 97, attrs +0x34 0x8000) when the opponent is within 215 of the ring's centre line
//   on x or on the second component; else only when it stays down longer than a fifth of the gap.
// - Otherwise beyond 300 mode 99 with that bit, within 150 mode 97 as above.
// - Last, mode 97 as above.
// No Mercy: ai_decide_apron_jump (0x800F6798). The count-out test is the setting byte (0x800A4050)
// being non-zero where No Mercy tests bit 0x01 of its setting; the z limit is 528 (No Mercy 530); the
// lying situation is 20 (No Mercy 19); modes 99 / 97 (No Mercy 88 / 87); the move bits are at attrs
// +0x34 (No Mercy +0x38), same masks.
s32 ai_decide_apron_jump() {
    if ((g_ai_self->role_flags & role_flags::Legal) && mem_s8(A_COUNTOUT_OPTION) != countout::Off && mem_s32(A_COUNTOUT_LEFT) < 4)  // g_countout_left
        return 0;
    if (528.0 < (f64)mem_f32(A_AI_OPP_POINT_Z))  // the opponent's point's z (No Mercy's A_AI_OPP_POINT + 8)
        return 0;
    u32 block = mem_u32(A_AI_BLOCK);  // the CPU's AI block
    s16 zone = mem_s16(block + 0x42);  // its own ring zone
    if (zone != mem_s16(block + 0x54))  // the opponent's ring zone
        return 0;
    // its own point (0x8016C190) and the opponent's (0x80175B40): x on even zones, +4 on odd ones
    f32 gap;
    if (zone & 1)
        gap = absf(mem_f32(A_AI_SELF_POINT_Y) - mem_f32(A_AI_OPP_POINT_Y));
    else
        gap = absf(mem_f32(A_AI_SELF_POINT) - mem_f32(A_AI_OPP_POINT));
    s32 opp_situation = mem_s32(block + 0x48);  // the opponent's situation
    if (opp_situation >= 15 && (opp_situation < 17 || opp_situation == 20)) {
        if (300.0 < (f64)gap) {
            if ((f64)gap * 0.1 < (f64)mem_s16(block + 0x50) && (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x10000)) {  // down time, perceived
                ai_set_mode(ai_mode::RunningAttack);  // (No Mercy's 88)
                return 1;
            }
        } else if ((f64)gap < 150.0) {
            if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x8000) {
                if ((f64)absf(mem_f32(A_AI_OPP_POINT)) < 215.0 || (f64)absf(mem_f32(A_AI_OPP_POINT_Y)) < 215.0) {
                    ai_set_mode(ai_mode::WalkToOpponentZoneAxis);  // (No Mercy's 87)
                    return 1;
                }
            }
        }
        if (!((f64)gap * 0.2 < (f64)mem_s16(mem_u32(A_AI_BLOCK) + 0x50)))
            return 0;
    } else if (300.0 < (f64)gap) {
        if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x10000) {
            ai_set_mode(ai_mode::RunningAttack);
            return 1;
        }
    } else if ((f64)gap < 150.0) {
        if (!(mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x8000))
            return 0;
        if ((f64)absf(mem_f32(A_AI_OPP_POINT)) < 215.0 || (f64)absf(mem_f32(A_AI_OPP_POINT_Y)) < 215.0) {
            ai_set_mode(ai_mode::WalkToOpponentZoneAxis);
            return 1;
        }
    }
    if (!(mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x8000))
        return 0;
    if ((f64)absf(mem_f32(A_AI_OPP_POINT)) < 215.0 || (f64)absf(mem_f32(A_AI_OPP_POINT_Y)) < 215.0) {
        ai_set_mode(ai_mode::WalkToOpponentZoneAxis);
        return 1;
    }
    return 0;
}

// N64 0x80105B5C: close quarters when the opponent is working on the CPU (its opponent is the CPU).
// - The trait chance trait_chance = the trait +36 value (0x80152A98) x the trait +37 rate (f32 at
//   0x80152A84), in f32.
// - A running opponent (grapple_flags 0x40) within 170 on a skill roll: trait_chance for mode 52, else 24.
// - Otherwise by the perceived distance:
//   - beyond 200: 30% ai_try_running_attack(2), else the list 0x801529D0;
//   - 175-200: trait_chance picks the list 0x80152A1C, else 0x801529F0;
//   - within 175: a losing CPU (levels 5-6, the opponent role_flags 0x04 and 41+ healthier) the list
//     0x80152A70, else a roll on (skill + own spirit) x 1.2 x the trait +37 rate x the trait +36
//     value: list 0x80152A5C, else 0x80152A48.
// No Mercy: ai_decide_close (0x800F6D30). The trait lookups and the losing-CPU test are inlined
// (No Mercy calls ai_trait_s16 / ai_trait_f32 / ai_losing_boost); the losing test reads the
// opponent's role_flags 0x04 (No Mercy 0x08); modes 52 / 24 (No Mercy 42 / 21); the close roll's chance
// is computed before the losing test (no effect).
void ai_decide_close() {
    // trait +36 at 0x80175B69, trait +37 at 0x80175AB8 (No Mercy's kTraits[6] / [7])
    s32 trait_chance = (s32)((f32)mem_s16(0x80152A98u + 2 * (s32)mem_s8(A_AI_TRAIT_36)) *
                             mem_f32(0x80152A84u + 4 * (s32)mem_s8(A_AI_TRAIT_37)));
    const Wrestler *o = g_ai_opp;
    if (o->opponent != g_ai_self->slot)
        return;
    u32 block = mem_u32(A_AI_BLOCK);  // the CPU's AI block
    if ((o->grapple_flags & grapple_flags::Running) && chance_check(mem_s32(block + 0x20)) && (f64)mem_f32(block + 0x60) < 170.0) {  // skill, perceived distance
        if (chance_check(trait_chance))
            ai_set_mode(ai_mode::GrappleEvade);
        else
            ai_set_mode(ai_mode::PressLButton);
        return;
    }
    f64 dist = (f64)mem_f32(block + 0x60);
    u32 list;
    if (200.0 < dist) {
        if (chance_check(300)) {
            ai_try_running_attack(2);  // No Mercy's ai_try_running_attack
            return;
        }
        list = 0x801529D0;
    } else if (175.0 < dist) {
        list = chance_check(trait_chance) ? 0x80152A1C : 0x801529F0;
    } else {
        s32 close_chance = (s32)((f64)(mem_s32(block + 0x20) + mem_s16(block + 0x3E)) * 1.2 *  // skill + its own spirit, perceived
                                 (f64)mem_f32(0x80152A84u + 4 * (s32)mem_s8(A_AI_TRAIT_37)));
        s32 level = mem_s32(block + 0x1C);  // CPU level
        if (level < 7 && level >= cpu_level::AiHard && (g_ai_opp->role_flags & role_flags::CpuControlled) && mem_s16(block + 0x4C) - mem_s16(block + 0x3C) >= 41) {
            list = 0x80152A70;
        } else {
            list = chance_check(close_chance * mem_s16(0x80152A98u + 2 * (s32)mem_s8(A_AI_TRAIT_36))) ? 0x80152A5C : 0x80152A48;
        }
    }
    ai_pick_mode_weighted(list);  // No Mercy's ai_pick_mode_weighted
}

// N64 0x80105DD0: when the opponent works on the CPU.
// - Against a running shoulder block (state 0x07): the trait +35 chance (0x80152AEC; x 1.3 below 100
//   perceived health, else x 1.15): mode 57, else 56.
// - Beyond 200: the trait +35 chance (0x80152AEC with trait StyleShoot, else 0x80152AF4) x the trait
//   +37 rate (0x80152AD8), in f32: the list 0x80152AB8, else 20% ai_try_running_attack(2), else the
//   list 0x80152AA0.
// - Closer: 101+ healthier (not level 6) a 60% wait (35); then a roll on (skill + own spirit) x 1.2 x
//   the trait +37 rate (x 1.2 against states 35 / 38, x 1.35 against 39; 1000 for a losing CPU): the
//   trait +35 chance (0x80152AEC with trait StyleShoot or against an armed opponent, else
//   0x80152AF4) for 57, else 56.
// No Mercy: ai_decide_opponent_focused (0x800F6FA4). New here: the CPU's trait StyleShoot picks
// the first trait +35 table (No Mercy's +1028, its armed-opponent table) both for the far chance
// (No Mercy always +1036 there) and for the final block chance; the trait lookups and the losing test
// are inlined, the latter on the opponent's role_flags 0x04 (No Mercy 0x08); modes 57 / 56 / 35 (No
// Mercy 47 / 46 / 32).
void ai_decide_opponent_focused() {
    const Wrestler *self = g_ai_self;
    const Wrestler *o = g_ai_opp;
    if (o->opponent != self->slot)
        return;
    u32 block = mem_u32(A_AI_BLOCK);  // the CPU's AI block
    // trait +35 at 0x80175140, trait +37 at 0x80175AB8 (No Mercy's kTraits[5] / [7])
    if (o->state == state::RunningShoulderBlock) {
        s32 block_chance = mem_s16(0x80152AEC + 2 * (s32)mem_s8(A_AI_TRAIT_35));
        f64 scale = (mem_s16(block + 0x4C) < 100) ? 1.3 : 1.15;  // the opponent's health, perceived
        if (chance_check((s32)((f64)block_chance * scale)))
            ai_set_mode(ai_mode::BlockDive);
        else
            ai_set_mode(ai_mode::HoldBlock);
        return;
    }
    if (200.0 < (f64)mem_f32(block + 0x60)) {  // perceived distance
        s32 trait_chance;
        if (mem_u32(self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)
            trait_chance = mem_s16(0x80152AEC + 2 * (s32)mem_s8(A_AI_TRAIT_35));
        else
            trait_chance = mem_s16(0x80152AF4 + 2 * (s32)mem_s8(A_AI_TRAIT_35));
        if (chance_check((s32)((f32)trait_chance * mem_f32(0x80152AD8u + 4 * (s32)mem_s8(A_AI_TRAIT_37))))) {
            ai_pick_mode_weighted(0x80152AB8);  // No Mercy's ai_pick_mode_weighted
        } else if (chance_check(200)) {
            ai_try_running_attack(2);  // No Mercy's ai_try_running_attack
        } else {
            ai_pick_mode_weighted(0x80152AA0);
        }
        return;
    }
    if (mem_s32(block + 0x1C) != cpu_level::AiExpert && mem_s16(block + 0x3C) - mem_s16(block + 0x4C) >= 101 && chance_check(600)) {
        ai_set_mode(ai_mode::WaitAndWatch);
        return;
    }
    s32 react_chance = (s32)((f64)(mem_s32(block + 0x20) + mem_s16(block + 0x3E)) * 1.2 *  // skill + its own spirit
                             (f64)mem_f32(0x80152AD8u + 4 * (s32)mem_s8(A_AI_TRAIT_37)));
    s16 opp_state = g_ai_opp->state;
    if (opp_state == state::WeaponSwingLight || opp_state == state::StrongStrike)
        react_chance = (s32)((f64)react_chance * 1.2);
    else if (opp_state == state::WeaponSwingHard)
        react_chance = (s32)((f64)react_chance * 1.35);
    s32 level = mem_s32(block + 0x1C);  // CPU level
    if (level < 7 && level >= cpu_level::AiHard && (g_ai_opp->role_flags & role_flags::CpuControlled) && mem_s16(block + 0x4C) - mem_s16(block + 0x3C) >= 41)
        react_chance = 1000;  // a losing CPU
    if (!chance_check(react_chance))
        return;
    s32 block_chance;
    if ((mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) || (g_ai_opp->weapon_flags & weapon_flags::HoldingWeapon))  // or an armed opponent
        block_chance = mem_s16(0x80152AEC + 2 * (s32)mem_s8(A_AI_TRAIT_35));
    else
        block_chance = mem_s16(0x80152AF4 + 2 * (s32)mem_s8(A_AI_TRAIT_35));
    if (chance_check(block_chance))
        ai_set_mode(ai_mode::BlockDive);
    else
        ai_set_mode(ai_mode::HoldBlock);
}

// N64 0x801064B0: against an opponent in the corner (21) or whipped toward it (31).
// - With SPECIAL (meter_flags 0x02) at a cornered opponent: mode 60.
// - With the weak-opponent plan (s8 at 0x801758D0 by slot), by the plan's target bits (AI block +0x8C):
//   - 0x2000 (not at an opponent hung upside down, frame_flags 0x08; with 0x08 only in finisher mode):
//     0x400 mode 61; 0x100: beyond 170 mode 50, beyond 130 58, else the grapple (1, or with 0x4000 2)
//     when the opponent lies the way 0x10 wants (face down, pose_flags 0x01, with it; face up without),
//     else 105.
//   - Without 0x2000 (and 0x08 only in finisher mode): 50 / 58 by distance, else 23.
// - Otherwise:
//   - Armed with trait +38 == 3: beyond 170 a skill roll for list 0x80152BBC else 49, within 160 list
//     0x80152B8C, between 49.
//   - Against one whipped toward the corner (31): the trait +37 chance (0x80152BEC) for 49, else list 0x80152BBC.
//   - In finisher mode at an opponent not hanging: 50 / 58 by distance, else without the move bits
//     attrs +0x38 0x1800000 30% 23, else list 0x80152B98 with trait StyleShoot, else 2.
// - Otherwise:
//   - A staying-down opponent (91+) below 40 health with the trait +39 chance (0x80152C04): 59.
//   - Beyond 170 a skill roll picks list 0x80152BBC or 0x80152BC8; beyond 130 58.
//   - At a hanging opponent the trait +37 time (0x80152BE0) at least its time down picks list
//     0x80152B8C, else 12.
//   - With trait StyleShoot list 0x80152B98.
//   - Otherwise by the same time and the trait +34 chance (0x80152BF8): list 0x80152B8C / 0x80152BB0,
//     or 12 / 2.
// No Mercy: ai_decide_in_ring_main (0x800F75A8). The finisher-mode branch, after its distance checks,
// rolls 30% for 23 only without the move bits (attrs +0x38 0x1800000; No Mercy +0x3C 0x600000) and
// otherwise (new) picks list 0x80152B98 with trait StyleShoot before falling back to 2; the
// not-finisher branch also (new) picks list 0x80152B98 with trait StyleShoot before the trait +34
// roll; the 0x100 target bit is tested on the word already read (No Mercy re-reads it); situations
// 21 / 31 (No Mercy 20 / 30); modes 60, 61, 50, 58, 105, 23, 49, 59, 12 for No Mercy's 50, 51, 40, 48,
// 94, 20, 39, 49, 9.
void ai_decide_in_ring_main() {
    u32 block = mem_u32(A_AI_BLOCK);  // the CPU's AI block
    if (mem_s32(block + 0x48) == 21 && (g_ai_self->meter_flags & meter_flags::Special)) {  // the opponent's situation; SPECIAL
        ai_set_mode(ai_mode::TauntForFinisherMode);
        return;
    }
    Wrestler *self = g_ai_self;
    if (mem_s8(A_AI_FINISH_PLAN + (s32)self->slot) != 0) {  // the weak-opponent plan (No Mercy's 0x8016B718)
        u16 target_bits = mem_u16(block + 0x8C);  // the plan's target bits (No Mercy's AI block +0x84)
        if (target_bits & 0x2000) {
            const Wrestler *o = g_ai_opp;
            if (!(o->frame_flags & frame_flags::HeldUpsideDown) && (!(target_bits & 8) || (self->meter_flags & meter_flags::FinisherMode))) {
                if (target_bits & 0x400) {
                    ai_set_mode(ai_mode::RunThenMove);
                    return;
                }
                if (target_bits & 0x100) {
                    f64 dist = (f64)mem_f32(block + 0x68);  // the distance
                    if (170.0 < dist) {
                        ai_set_mode(ai_mode::Run);
                        return;
                    }
                    if (130.0 < dist) {
                        ai_set_mode(ai_mode::WalkToDownedOpponent);
                        return;
                    }
                    bool face_down = (o->pose_flags & pose_flags::FaceDown) != 0;
                    if (((target_bits & 0x10) != 0) != face_down) {
                        ai_set_mode(ai_mode::CornerSetUp);
                        return;
                    }
                    if (target_bits & 0x4000)
                        ai_set_mode(ai_mode::GrappleApproach);
                    else
                        ai_set_mode(ai_mode::EngageNearbyOpponent);
                    return;
                }
            }
        } else if (!(target_bits & 8) || (self->meter_flags & meter_flags::FinisherMode)) {
            f64 dist = (f64)mem_f32(block + 0x68);
            if (170.0 < dist)
                ai_set_mode(ai_mode::Run);
            else if (130.0 < dist)
                ai_set_mode(ai_mode::WalkToDownedOpponent);
            else
                ai_set_mode(ai_mode::PickUpDownedOpponent);
            return;
        }
    }
    // trait +38 at 0x80175B68, +37 at 0x80175AB8, +39 at 0x80175B52, +34 at 0x8016C440 (No Mercy's
    // kTraits[8] / [7] / [9] / [4])
    if ((g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) == 3) {  // armed
        f64 dist = (f64)mem_f32(block + 0x68);
        if (170.0 < dist) {
            if (chance_check(mem_s32(block + 0x20)))  // skill
                ai_pick_mode_weighted(0x80152BBC);  // No Mercy's ai_pick_mode_weighted
            else
                ai_set_mode(ai_mode::HeadForOpponent);  // No Mercy's WalkToOpponentRoundWalls here
        } else if (dist < 160.0) {
            ai_pick_mode_weighted(0x80152B8C);
        } else {
            ai_set_mode(ai_mode::HeadForOpponent);
        }
        return;
    }
    if (mem_s32(block + 0x48) == 31) {
        if (chance_check(mem_s16(0x80152BEC + 2 * (s32)mem_s8(A_AI_TRAIT_37))))
            ai_set_mode(ai_mode::HeadForOpponent);
        else
            ai_pick_mode_weighted(0x80152BBC);
        return;
    }
    if ((self->meter_flags & meter_flags::FinisherMode) && !(g_ai_opp->frame_flags & frame_flags::HeldUpsideDown)) {  // finisher mode, the opponent not hanging
        f64 dist = (f64)mem_f32(block + 0x68);
        if (170.0 < dist) {
            ai_set_mode(ai_mode::Run);
            return;
        }
        if (130.0 < dist) {
            ai_set_mode(ai_mode::WalkToDownedOpponent);
            return;
        }
        if (!(mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x1800000) && chance_check(300)) {
            ai_set_mode(ai_mode::PickUpDownedOpponent);
            return;
        }
        if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)
            ai_pick_mode_weighted(0x80152B98);
        else
            ai_set_mode(ai_mode::GrappleApproach);
        return;
    }
    if (mem_s16(block + 0x50) >= 91 && mem_s16(block + 0x4C) < 40 &&  // down time, the opponent's health
        chance_check(mem_s16(0x80152C04 + 2 * (s32)mem_s8(A_AI_TRAIT_39)))) {
        ai_set_mode(ai_mode::Taunt);
        return;
    }
    f64 dist = (f64)mem_f32(block + 0x68);
    if (170.0 < dist) {
        if (chance_check(mem_s32(block + 0x20)))
            ai_pick_mode_weighted(0x80152BBC);
        else
            ai_pick_mode_weighted(0x80152BC8);
        return;
    }
    if (130.0 < dist) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    if (g_ai_opp->frame_flags & frame_flags::HeldUpsideDown) {  // hung upside down
        if (mem_s16(0x80152BE0 + 2 * (s32)mem_s8(A_AI_TRAIT_37)) < mem_s16(block + 0x50))
            ai_set_mode(ai_mode::StrikeThenFollowUp);
        else
            ai_pick_mode_weighted(0x80152B8C);
        return;
    }
    if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) {
        ai_pick_mode_weighted(0x80152B98);
        return;
    }
    s32 trait_time = mem_s16(0x80152BE0 + 2 * (s32)mem_s8(A_AI_TRAIT_37));
    s32 trait_chance = mem_s16(0x80152BF8 + 2 * (s32)mem_s8(A_AI_TRAIT_34));
    s32 down_time = mem_s16(block + 0x50);
    if (trait_time < down_time) {
        if (chance_check(trait_chance))
            ai_set_mode(ai_mode::StrikeThenFollowUp);
        else
            ai_set_mode(ai_mode::GrappleApproach);
        return;
    }
    if (chance_check(trait_chance))
        ai_pick_mode_weighted(0x80152B8C);
    else
        ai_pick_mode_weighted(0x80152BB0);
}

// N64 0x80106A04: against an opponent being carried (situation 43, state 0x8B), 1 when it acted.
// - In the ring (where-class 0x01), outside the over-the-top rules (0x400), with the rope-move bit
//   (attrs +0x34 0x400000): 50% mode 77.
// - Else, the opponent within the list block's reach (+0x58) + 50 of the corner of its quarter
//   (0x80153BF0, x / z pairs): mode 76 with the corner bit for the opponent's place (0x100000 with its
//   place_action_flags 0x48; 0x200000 with place_action_flags 0x20, not in a match type 0x400 under rules 0x404).
// No Mercy: ai_decide_vs_carried (0x800F7AAC). New here: the floor case gives up in a match type 0x400
// with rules 0x404; the corner table holds x / z pairs (8 bytes, No Mercy 12-byte points through
// A_RING_CORNERS) read by line_xz; the move bits are at attrs +0x34 (No Mercy +0x38); the
// list block is at AI block +0x94 (No Mercy +0x8C); the places are place_action_flags 0x48 / 0x20 (No Mercy
// location 1 / 4); modes 77 / 76 (No Mercy 67 / 66).
s32 ai_decide_vs_carried() {
    u32 block = mem_u32(A_AI_BLOCK);  // the CPU's AI block
    if ((mem_u16(block + 0x8A) & 1) && !(g_match_rules & match_rules::OverTheTop) && (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x400000) &&
        chance_check(500)) {
        ai_set_mode(ai_mode::RunAtCarriedOpponent);
        return 1;
    }
    s32 quarter = mem_s16(block + 0x52);  // the opponent's ring quarter
    // ? y is left unset by the asm (stack); line_xz reads only x and z.
    Vec3 corner = {mem_f32(A_RING_CORNERS + 8 * quarter), 0.0f, mem_f32(A_RING_CORNERS_Z + 8 * quarter)};
    Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};  // the opponent's point (No Mercy's A_AI_OPP_POINT)
    f32 dist = line_xz(&opp_point, &corner, nullptr);
    if (!((f64)dist < (f64)mem_f32(mem_u32(mem_u32(A_AI_BLOCK) + 0x94) + 0x58) + 50.0))
        return 0;
    if ((g_ai_opp->place_action_flags & (place_action_flags::InRing | place_action_flags::RaisedPlace)) && (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x100000)) {
        ai_set_mode(ai_mode::RunToCornerAndClimbAlternate);
        return 1;
    }
    if (!(g_ai_opp->place_action_flags & place_action_flags::OnFloor))
        return 0;
    if ((g_match_type & match_type::Elimination) && (g_match_rules & (match_rules::InRingOnly | match_rules::OverTheTop)))
        return 0;
    if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x200000) {
        ai_set_mode(ai_mode::RunToCornerAndClimbAlternate);
        return 1;
    }
    return 0;
}

// N64 0x80106B9C: against a diving opponent working on the CPU: a failed skill roll waits (65).
// - More than 380 away: the trait +39 chance (0x80152C0C) for 59, else 65.
// - Closer:
//   - on the apron (place_action_flags 0x10): 66;
//   - a following wrestler (role_flags 0x01): a skill roll for 55, else 96;
//   - against a perched opponent (0x0A) with the CPU in the ring (place_action_flags 0x08) and without attrs
//     +0x30 0x04: within 200 of the corner it perches on (AI block +0x74 by its dir), 67; at its
//     step 3, 68;
//   - else the trait +35 chance (0x80152C14) for 57, else 96; one in state 0x0A that is not climbing,
//     perched or taunting (act_flags 0x0B) gets 96 without the roll.
// No Mercy: ai_decide_wait_or_engage (0x800F7BFC). New here: the corner checks are skipped with the
// CPU's trait StyleShoot; the corner distances are at AI block +0x74 (No Mercy +0x6C); places
// are place_action_flags 0x10 / 0x08 (No Mercy location 2 / 1); modes 65, 59, 66, 55, 96, 67, 68, 57 for No
// Mercy's 55, 49, 56, 45, 86, 57, 58, 47.
void ai_decide_wait_or_engage() {
    const Wrestler *o = g_ai_opp;
    if (o->opponent != g_ai_self->slot)
        return;
    u32 block = mem_u32(A_AI_BLOCK);  // the CPU's AI block
    s32 mode;
    if (!chance_check(mem_s32(block + 0x20))) {  // skill
        mode = ai_mode::LongWait;
    } else if (380.0 < (f64)mem_f32(block + 0x60)) {  // perceived distance
        // trait +39 at 0x80175B52 (No Mercy's kTraits[9])
        mode = chance_check(mem_s16(0x80152C0C + 2 * (s32)mem_s8(A_AI_TRAIT_39))) ? ai_mode::Taunt : ai_mode::LongWait;
    } else {
        s32 may_dive = 1;
        if (g_ai_opp->state == state::TurnbucklePerch)
            may_dive = (g_ai_opp->act_flags & (act_flags::Climbing | act_flags::Perched | act_flags::Taunting)) != 0;
        const Wrestler *self = g_ai_self;
        u16 self_place = self->place_action_flags;
        if (self_place & place_action_flags::OnApron) {  // on the apron
            mode = ai_mode::DodgeDive;
        } else if (self->role_flags & role_flags::RingsideAlly) {
            mode = chance_check(mem_s32(block + 0x20)) ? ai_mode::BackAway : ai_mode::CircleThenBlock;
        } else {
            const Wrestler *opponent = g_ai_opp;
            bool done = false;
            if (opponent->state == state::TurnbucklePerch && (self_place & place_action_flags::InRing) && !(mem_u32(self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)) {
                if ((f64)mem_f32(mem_u32(A_AI_BLOCK) + 0x74 + 4 * (s32)opponent->dir) < 200.0) {  // distance to that corner
                    mode = ai_mode::WalkToPerchedOpponent;
                    done = true;
                } else if (opponent->state_step == 3) {
                    mode = ai_mode::RunToPerchedOpponent;
                    done = true;
                }
            }
            if (!done) {
                mode = ai_mode::CircleThenBlock;
                // trait +35 at 0x80175140 (No Mercy's kTraits[5])
                if (may_dive && chance_check(mem_s16(0x80152C14 + 2 * (s32)mem_s8(A_AI_TRAIT_35))))
                    mode = ai_mode::BlockDive;
            }
        }
    }
    ai_set_mode(mode);
}

// N64 0x80106D68: the far decision (1 when it chose, only beyond 200 perceived).
// - With trait StyleShoot, in the ring and SPECIAL (meter_flags 0x02): mode 60.
// - Beyond 250: the trait +39 chance (0x80152C38) for 59.
// - An opponent down (15, 16, 20), or the CPU in SPECIAL or finisher mode (meter_flags 0x06): the size-class chance
//   (0x80152C30 by attrs +0x15 / 3) for 50, else 58.
// - In a tag match (type 0x200, not rule 0x40) after the first minute, in the ring, the opponent's
//   partner on the apron (place_action_flags 0x10), both legal (role_flags 0x08) and the opponent in its own
//   corner's quarter (0 for slots with bit 0x02, else 2): a skill roll and the size chance + 450: 75%
//   ai_try_running_attack(1), else 50.
// - Then ai_decide_vs_down_b; against a finisher-mode opponent 51; under rule 0x10000 the list
//   0x80152C1C; beyond 250 in the ring the size chance / 5 for 50; else the list 0x80152C1C.
// No Mercy: ai_decide_at_distance (0x800F7DB0). New here: the attrs +0x30 0x04 / in-ring / SPECIAL check
// for mode 60 first, and rule 0x10000 skipping the far run roll straight to the list; the tag test
// uses match type 0x200 (No Mercy 0x2000), role_flags 0x08 (No Mercy 0x10), the opponent's partner
// pointer at 0x801758D8 (No Mercy &g_wrestlers[opp->partner]) and its place_action_flags 0x10 (No Mercy
// location 2); the lying situation is 20 (No Mercy 19); modes 60, 59, 50, 58, 51 for No Mercy's 50,
// 49, 40, 48, 41.
s32 ai_decide_at_distance() {
    u32 block = mem_u32(A_AI_BLOCK);  // the CPU's AI block
    if (!(200.0 < (f64)mem_f32(block + 0x60)))  // perceived distance
        return 0;
    const Wrestler *self = g_ai_self;
    if ((mem_u32(self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) && (mem_u16(block + 0x8A) & 1) && (self->meter_flags & meter_flags::Special)) {
        ai_set_mode(ai_mode::TauntForFinisherMode);
        return 1;
    }
    // trait +39 at 0x80175B52 (No Mercy's kTraits[9])
    if (250.0 < (f64)mem_f32(block + 0x60) && chance_check(mem_s16(0x80152C38 + 2 * (s32)mem_s8(A_AI_TRAIT_39)))) {
        ai_set_mode(ai_mode::Taunt);
        return 1;
    }
    s32 opp_situation = mem_s32(block + 0x48);  // the opponent's situation
    if ((u32)(opp_situation - 15) < 2 || opp_situation == 20) {
        // the size-class chance (attrs +0x15 / 3)
        if (chance_check(mem_s16(0x80152C30 + 2 * (s32)(s8)(mem_s8(g_ai_self->attrs + offsetof(WrestlerAttrs, weight_class)) / 3))))
            ai_set_mode(ai_mode::Run);
        else
            ai_set_mode(ai_mode::WalkToDownedOpponent);
        return 1;
    }
    if (g_ai_self->meter_flags & (meter_flags::Special | meter_flags::FinisherMode)) {
        if (chance_check(mem_s16(0x80152C30 + 2 * (s32)(s8)(mem_s8(g_ai_self->attrs + offsetof(WrestlerAttrs, weight_class)) / 3))))
            ai_set_mode(ai_mode::Run);
        else
            ai_set_mode(ai_mode::WalkToDownedOpponent);
        return 1;
    }
    self = g_ai_self;
    if (mem_s32(A_MATCH_CLOCK) > 0 && (g_match_type & match_type::Tag) && !(g_match_rules & match_rules::NoTag) &&  // g_match_minutes
        (mem_u16(block + 0x8A) & 1) && (g_ai_opp_partner->place_action_flags & place_action_flags::OnApron) && (self->role_flags & role_flags::Legal) &&
        (g_ai_opp->role_flags & role_flags::Legal) && mem_s16(block + 0x52) == (((u16)g_ai_opp->slot & 2) == 0) * 2 &&
        chance_check(mem_s32(block + 0x20)) &&
        chance_check(mem_s16(0x80152C30 + 2 * (s32)(s8)(mem_s8(g_ai_self->attrs + offsetof(WrestlerAttrs, weight_class)) / 3)) + 450)) {
        if (chance_check(750)) {
            ai_try_running_attack(1);  // No Mercy's ai_try_running_attack
            return 1;
        }
        ai_set_mode(ai_mode::Run);
        return 1;
    }
    if (ai_decide_vs_down_b())
        return 1;
    if (g_ai_opp->meter_flags & meter_flags::FinisherMode) {  // the opponent in finisher mode
        ai_set_mode(ai_mode::WalkTowardOpponent);
        return 1;
    }
    if (!(g_match_rules & match_rules::PointRule)) {
        block = mem_u32(A_AI_BLOCK);
        if (250.0 < (f64)mem_f32(block + 0x60) && (mem_u16(block + 0x8A) & 1) &&
            chance_check((s16)((s16)mem_u16(0x80152C30 + 2 * (s32)(s8)(mem_s8(g_ai_self->attrs + offsetof(WrestlerAttrs, weight_class)) / 3)) / 5))) {
            ai_set_mode(ai_mode::Run);
            return 1;
        }
    }
    ai_pick_mode_weighted(0x80152C1C);  // No Mercy's ai_pick_mode_weighted
    return 1;
}

// N64 0x80107148: both on the floor (1 when it chose; 0 on a failed skill roll or too close).
// - On different sides beyond 200 (perceived):
//   - both out of the fall (end_flags 0x01) and on opposite sides (zone ^ 2): mode 51;
//   - unarmed (weapon_flags 0x01): the weapon chance (trait +38 table 0x80152C54 times the size factor
//     0x80152C80 by attrs +6) for mode 112, else the trait +39 chance (0x80152C78) for mode 48;
//   - then the +38 chance (0x80152C60) to head for the ring (50% mode 36 / 37), the +38 chance
//     (0x80152C6C) to run (50), else the weighted list 0x80152C40.
// - On the same side beyond 250: the same without the opposite-sides check and with every chance but
//   the last halved.
// No Mercy: ai_decide_floor_b (0x800F812C). No difference found beyond offsets, addresses and mode
// numbers.
s32 ai_decide_floor_b() {
    // AI block +0x20: skill
    if (!chance_check(mem_s32(blk(0x20))))
        return 0;
    // the weapon chance: trait +38 (0x80175B68) chance times the size factor by attrs +6
    auto weapon_chance = []() {
        return (s16)(s32)((f32)mem_s16(0x80152C54 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)) *
                          mem_f32(0x80152C80 + 4u * (u32)(s32)mem_s8(g_ai_self->attrs + offsetof(WrestlerAttrs, weapon_luck))));
    };
    s16 self_zone = mem_s16(blk(0x42));  // its own ring zone
    s16 opp_zone = mem_s16(blk(0x54));  // the opponent's ring zone
    if (self_zone != opp_zone) {
        // AI block +0x60: the distance to the opponent, perceived
        if (!((f64)mem_f32(blk(0x60)) > 200.0))
            return 0;
        if ((g_ai_self->end_flags & g_ai_opp->end_flags & end_flags::Out) && (s16)(self_zone ^ 2) == opp_zone) {
            ai_set_mode(ai_mode::WalkTowardOpponent);
            return 1;
        }
        if (!(g_ai_self->weapon_flags & weapon_flags::HoldingWeapon)) {
            if (chance_check(weapon_chance())) {
                ai_set_mode(ai_mode::FetchCrowdWeapon);  // go for a weapon
                return 1;
            }
            // trait +39 (0x80175B52)
            if (!(g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && chance_check(mem_s16(0x80152C78 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39)))) {
                ai_set_mode(ai_mode::TauntUnlessMeterMode);
                return 1;
            }
        }
        if (chance_check(mem_s16(0x80152C60 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)))) {
            ai_set_mode(chance_check(500) ? ai_mode::HeadForRing : ai_mode::HeadForRingAlternate);
            return 1;
        }
        if (chance_check(mem_s16(0x80152C6C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)))) {
            ai_set_mode(ai_mode::Run);
            return 1;
        }
        ai_pick_mode_weighted(0x80152C40);  // No Mercy's ai_pick_mode_weighted
        return 1;
    }
    if (!((f64)mem_f32(blk(0x60)) > 250.0))
        return 0;
    if (!(g_ai_self->weapon_flags & weapon_flags::HoldingWeapon)) {
        if (chance_check(weapon_chance() / 2)) {
            ai_set_mode(ai_mode::FetchCrowdWeapon);
            return 1;
        }
        if (!(g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && chance_check(mem_s16(0x80152C78 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39)) / 2)) {
            ai_set_mode(ai_mode::TauntUnlessMeterMode);
            return 1;
        }
    }
    if (chance_check(mem_s16(0x80152C60 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)) / 2)) {
        ai_set_mode(chance_check(500) ? ai_mode::HeadForRing : ai_mode::HeadForRingAlternate);
        return 1;
    }
    if (chance_check(mem_s16(0x80152C6C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)))) {  // not halved
        ai_set_mode(ai_mode::Run);
        return 1;
    }
    ai_pick_mode_weighted(0x80152C40);  // No Mercy's ai_pick_mode_weighted
    return 1;
}

// N64 0x80107498: 1 when the ring side behind the CPU, away from the opponent (dir8_to / 2, ^ 2), is
// more than 60 + 7 x walk speed and under 250 from the CPU: out (when given) gets the side and the
// frames to walk there ((distance - 60) / speed, as s8).
// No Mercy: ai_side_target (0x800F847C). walk_speed is called with (self, 0, 2) where No Mercy
// passes (self, 8); otherwise no difference found.
s32 ai_side_target(s32 *out) {
    f32 speed = walk_speed(g_ai_self, 0, 2);
    f32 min_dist = (f32)((f64)(speed * 7.0f) + 60.0);
    // N64 0x8016C190 / 0x80175B40: the copies of the CPU's and the opponent's point_120
    // (No Mercy's 0x80159674 / 0x8016B9C0). The original passes their addresses.
    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
    Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
    s32 side = (dir8_to(&self_point, &opp_point) / 2) ^ 2;  // No Mercy's dir8_to
    f32 dist = ai_side_distance(side, &self_point);              // No Mercy's ai_side_distance
    if (!(min_dist < dist))
        return 0;
    if (!((f64)dist < 250.0))
        return 0;
    if (out) {
        out[0] = side;
        out[1] = (s8)(s32)(((f64)dist - 60.0) / (f64)speed);
    }
    return 1;
}

// N64 0x801077C4: a move on a downed opponent (1 when it chose).
// - A skill roll.
// - Then for the opponent's situation 15 (down), 16 or 20 a roll of 50 per mille (500 with the trait
//   at 2: under 100 perceived opponent health +31 for 15, +26 otherwise; else +30 / +25).
// - Then in finisher mode with the turnbuckle dive for it (has-move bits attrs +0x38: 0x1000, move
//   262, for 15; 0x800, move 257, otherwise) a corner climb (ai_try_corner_climb), else a move from
//   the lists (ai_list_pick_c for 15, ai_list_pick_d).
// No Mercy: ai_decide_vs_down_b (0x800F87A8). The third situation is 20 here (No Mercy 19); the
// has-move bits are at attrs +0x38 (No Mercy +0x3C) with other values.
s32 ai_decide_vs_down_b() {
    if (!chance_check(mem_s32(blk(0x20))))  // skill
        return 0;
    s32 opp_situation = mem_s32(blk(0x48));  // the opponent's situation
    if (opp_situation != 15 && opp_situation != 16 && opp_situation != 20)
        return 0;
    s32 trait;
    // AI block +0x4C: the opponent's health, perceived. The original reads it again after picking
    // the >= 100 trait and would redo the pick below 100; the value cannot have changed.
    if (mem_s16(blk(0x4C)) < 100)
        trait = (opp_situation == 15) ? mem_s8(A_AI_TRAIT_31) : mem_s8(A_AI_TRAIT_26);  // traits +31 / +26
    else
        trait = (opp_situation == 15) ? mem_s8(A_AI_TRAIT_30) : mem_s8(A_AI_TRAIT_25);  // traits +30 / +25
    if (!chance_check(trait == 2 ? 500 : 50))
        return 0;
    opp_situation = mem_s32(blk(0x48));
    if (opp_situation == 15) {
        if ((g_ai_self->meter_flags & meter_flags::FinisherMode) && (mem_u16(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x1000) && ai_try_corner_climb())
            return 1;
        return ai_list_pick_c(g_ai_self->slot) ? 1 : 0;
    }
    if (opp_situation == 16 || opp_situation == 20) {
        if ((g_ai_self->meter_flags & meter_flags::FinisherMode) && (mem_u16(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x800) && ai_try_corner_climb())
            return 1;
        return ai_list_pick_d(g_ai_self->slot) ? 1 : 0;
    }
    return 0;  // ? not reachable: the situation was checked above
}

// N64 0x801079EC: against a downed opponent.
// - With a grapple finisher (70-72 / 81-83) as the current move (misc_flags 0x04): ai_finisher_check first.
// - Not in finisher mode: an opponent staying down (perceived time down 61+) or in state 49 (the TKO
//   stagger): the trait +39 chance (0x80152C9C; halved with the weak-opponent byte) to taunt (59;
//   under match type 0x100 with both in the ring 5% mode 126).
// - Against state 49 outside finisher mode: the trait +37 chance (0x80152C90) for mode 65.
// - Then in the ring with the weak-opponent byte: ai_decide_finisher.
// - New here: in finisher mode, both in the ring, on the floor or on the raised place (where 0x8401),
//   without bonus_flags 0x04, with attrs +0x38 0xC0000, a finish plan other than 0x47 / 0x52 and both perceived healths
//   under 30, the chance ai_mode_104_pair_chance gives (by the two wrestlers' +0x18) for mode 104.
// - Then with SPECIAL (meter_flags 0x02) the taunt (60); else the move list (ai_decide_move_list).
// No Mercy: ai_decide_vs_opponent_down (0x800F89D0). No Mercy skips the finisher check and the long-wait
// roll under match type 0x100000; this game has no such check. The mode-104 block is new. The
// one-on-one (Singles) match bit is 0x100 here (No Mercy 0x1000).
void ai_decide_vs_opponent_down() {
    if ((g_ai_self->misc_flags & misc_flags::GrappleFinisher) && ai_finisher_check())
        return;
    bool tko_roll = true;
    if (!(g_ai_self->meter_flags & meter_flags::FinisherMode)) {
        // AI block +0x50: how long the opponent will stay down, perceived
        if (mem_s16(blk(0x50)) >= 61 || g_ai_opp->state == state::TechnicalKnockoutStagger) {
            // trait +39 (0x80175B52); 0x801758D0[slot]: the weak-opponent byte (No Mercy 0x8016B718)
            s32 taunt_chance = mem_s16(0x80152C9C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39));
            if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)g_ai_self->slot))
                taunt_chance = taunt_chance / 2;
            if (chance_check(taunt_chance)) {
                // AI block +0x8A: the where-class, 0x01 both in the ring
                if ((g_match_type & match_type::Singles) && (mem_u16(blk(0x8A)) & 1) && chance_check(50))
                    ai_set_mode(ai_mode::SpecialMove);
                else
                    ai_set_mode(ai_mode::Taunt);
                return;
            }
        } else {
            tko_roll = false;  // the opponent is not in state 49: the roll below would not run
        }
    }
    // trait +37 (0x80175AB8)
    if (tko_roll && g_ai_opp->state == state::TechnicalKnockoutStagger && !(g_ai_self->meter_flags & meter_flags::FinisherMode) &&
        chance_check(mem_s16(0x80152C90 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37)))) {
        ai_set_mode(ai_mode::LongWait);
        return;
    }
    if ((mem_u16(blk(0x8A)) & 1) && mem_s8(A_AI_FINISH_PLAN + (u32)(s32)g_ai_self->slot) && ai_decide_finisher())
        return;
    {
        Wrestler *self = g_ai_self;
        if ((mem_u16(blk(0x8A)) & 0x8401) && (self->meter_flags & meter_flags::FinisherMode) && !(self->bonus_flags & bonus_flags::FinisherTauntUsed) &&
            (mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0xC0000)) {
            // 0x80175130[slot]: the finish plan's move (No Mercy 0x8016B580)
            s32 plan_move = mem_s32(A_AI_FINISHER + 4u * (u32)(s32)self->slot);
            // AI block +0x3C / +0x4C: its own / the opponent's health, perceived
            if (plan_move != 0x47 && plan_move != 0x52 && mem_s16(blk(0x3C)) < 30 && mem_s16(blk(0x4C)) < 30 &&
                chance_check(ai_mode_104_pair_chance())) {
                ai_set_mode(ai_mode::FinisherStickUpThenGrapple);
                return;
            }
        }
    }
    if (g_ai_self->meter_flags & meter_flags::Special)
        ai_set_mode(ai_mode::TauntForFinisherMode);
    else
        ai_decide_move_list();
}

// N64 0x80107D70: the finish plan in the ring (1 when it acted).
// - Armed: hold R (AI block +0x0C = 16).
// - New here: in finisher mode without bonus_flags 0x04, a plan of 0x47 / 0x52 goes to mode 104.
// - SPECIAL: the taunt (60).
// - ai_finisher_check (skipped in finisher mode with meter_flags 0x08 or 150+ frames of the mode left).
// - Then the plan's move (0x80175130 by slot; none: 0):
//   - with the pick-up word (AI block +0x8C) a pick-up (ai_try_pick_up);
//   - 262 (finisher mode only) and 261 the corner climb; 274 ai_try_ground_move(2).
// - Else beyond the reach (AI block +0x84) walk up (58).
// - Strikes 209-216: modes 83, 84, 88, 89, 85, 86, 90, 91; 252 / 254: modes 10 / 11.
// - Unless a third party is busy, the ground grapples 236-250 (even) through mode 123 with arg
//   92-95 / 107-110 (236 not when its animation's style is 3322 and the CPU is under 70 spirit,
//   perceived).
// No Mercy: ai_decide_finisher (0x800F8C04).
// - The mode-104 plan check, the meter_flags 0x08 skip of ai_finisher_check and the plans 252 / 254
//   (modes 10 / 11) are new; the style is 3322 (No Mercy 2843).
s32 ai_decide_finisher() {
    if (g_ai_self->weapon_flags & weapon_flags::HoldingWeapon)
        mem_w16(blk(0x0C), btn::R);  // hold R
    {
        Wrestler *self = g_ai_self;
        if ((self->meter_flags & meter_flags::FinisherMode) && !(self->bonus_flags & bonus_flags::FinisherTauntUsed)) {
            s32 plan = mem_s32(A_AI_FINISHER + 4u * (u32)(s32)self->slot);
            if (plan == 0x47 || plan == 0x52) {
                ai_set_mode(ai_mode::FinisherStickUpThenGrapple);
                return 1;
            }
        }
    }
    u8 ee_flags = g_ai_self->meter_flags;
    if (ee_flags & meter_flags::Special) {
        ai_set_mode(ai_mode::TauntForFinisherMode);
        return 1;
    }
    if (!(ee_flags & meter_flags::FinisherMode) ||
        (!(ee_flags & meter_flags::FinisherTauntBoost) && g_ai_self->spirit_timer < 150)) {
        if (ai_finisher_check())
            return 1;
    }
    // 0x80175130[slot]: the finish plan's move (No Mercy 0x8016B580)
    if (mem_s32(A_AI_FINISHER + 4u * (u32)(s32)g_ai_self->slot) == 0)
        return 0;
    if (mem_u16(blk(0x8C)) && ai_try_pick_up())
        return 1;
    switch (mem_s32(A_AI_FINISHER + 4u * (u32)(s32)g_ai_self->slot)) {
    case 262:
        if (!(g_ai_self->meter_flags & meter_flags::FinisherMode))
            return 0;
        return ai_try_corner_climb() ? 1 : 0;
    case 261:
        return ai_try_corner_climb() ? 1 : 0;
    case 274:
        return ai_try_ground_move(2) ? 1 : 0;
    default:
        break;
    }
    // AI block +0x84: the reach (the lying body's radius toward the CPU + 90); +0x68: the distance
    if (mem_f32(blk(0x84)) < mem_f32(blk(0x68))) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return 1;
    }
    s32 mode;
    switch (mem_s32(A_AI_FINISHER + 4u * (u32)(s32)g_ai_self->slot)) {
    case 209: mode = ai_mode::CLeftAtDownedOpponentVariant1; break;
    case 210: mode = ai_mode::CLeftAtDownedOpponentVariant2; break;
    case 211: mode = ai_mode::CLeftOrStrikeAtDownedOpponentVariant2; break;
    case 212: mode = ai_mode::CLeftOrStrikeAtDownedOpponentVariant3; break;
    case 213: mode = ai_mode::CLeftAtDownedOpponentVariant3; break;
    case 214: mode = ai_mode::CLeftAtDownedOpponentVariant4; break;
    case 215: mode = ai_mode::CLeftOrStrikeAtDownedOpponentVariant4; break;
    case 216: mode = ai_mode::CLeftOrStrikeAtDownedOpponentVariant5; break;
    case 252: mode = ai_mode::CLeftAtFaceDownOpponentElsePin; break;  // go-pin variants (mode 8's handler)
    case 254: mode = ai_mode::CLeftAtFaceUpOpponentElsePin; break;
    default: mode = -1; break;
    }
    if (mode >= 0) {
        ai_set_mode(mode);
        return 1;
    }
    if (ai_third_party_active())
        return 0;
    s16 arg;
    switch (mem_s32(A_AI_FINISHER + 4u * (u32)(s32)g_ai_self->slot)) {
    case 236: {
        // ? the slot's animation for move 236 (a table at 0x800906B0 + 1096 x slot, entry 236;
        // No Mercy 0x8008FA70) and its style at 0x8016D0B0 (No Mercy 0x8015A700)
        s32 slot = g_ai_self->slot;
        s16 anim = mem_s16(A_MOVE_ANIM_236 + 1096u * (u32)slot);
        if (mem_s16(A_STYLE_ANIMS + 2u * (u32)(s32)anim) + 8278 == 11600 && mem_s16(blk(0x3E)) < 70)
            return 0;  // AI block +0x3E: its own spirit, perceived
        arg = ai_mode::ApproachDownedOpponentAndActVariant1;
        break;
    }
    case 238: arg = ai_mode::ApproachDownedOpponentAndActVariant2; break;
    case 240: arg = ai_mode::ApproachDownedOpponentAndActVariant3; break;
    case 242: arg = ai_mode::ApproachDownedOpponentAndActVariant4; break;
    case 244: arg = ai_mode::ApproachDownedOpponentByAngleVariant1; break;
    case 246: arg = ai_mode::ApproachDownedOpponentByAngleVariant2; break;
    case 248: arg = ai_mode::ApproachDownedOpponentByAngleVariant3; break;
    case 250: arg = ai_mode::ApproachDownedOpponentByAngleVariant4; break;
    default: return 0;
    }
    ai_set_mode_arg(ai_mode::CLeftTurningAway, arg);  // arg: the mode it returns to
    return 1;
}

// N64 0x80108118: a move on a downed opponent from the CPU's lists, after a skill roll.
// - Which list: 40% the trait +30 (opponent health 100+) or +31 (below) level, else a random 0-3;
//   on the floor or the raised place (place_action_flags 0x60) list 2 is re-rolled to 0, 1 or 3.
// - In finisher mode:
//   - with meter_flags 0x08 a pick-up (ai_try_pick_up) first;
//   - against an opponent below 10 spirit with list 1 and under 90 frames of the mode left: 10%
//     mode 26, 30% ai_list_pick_b;
//   - under 150 frames ai_finisher_check;
//   - with 301+ frames, list 2 and the turnbuckle dive 262 (its has-move bit, attrs +0x38 0x1000) a 20%
//     roll (45% with move 262's flag 0x8000) for mode 75;
//   - a pick-up.
// - Then unless ai_finisher_check: list 0-3 = ai_list_pick_a / _b / _c / ai_try_pick_up.
// No Mercy: ai_decide_move_list (0x800F8F48). The meter_flags 0x08 pick-up in finisher mode is new.
void ai_decide_move_list() {
    if (!chance_check(mem_s32(blk(0x20))))  // skill
        return;
    s32 list = 0;  // ? always set below; the original leaves the register unset on no path
    // AI block +0x4C: the opponent's health, perceived
    if (mem_s16(blk(0x4C)) >= 100)
        list = chance_check(400) ? mem_s8(A_AI_TRAIT_30) : rand_pool_next() % 4;  // trait +30
    if (mem_s16(blk(0x4C)) < 100)
        list = chance_check(400) ? mem_s8(A_AI_TRAIT_31) : rand_pool_next() % 4;  // trait +31
    if ((g_ai_self->place_action_flags & (place_action_flags::OnFloor | place_action_flags::RaisedPlace)) && list == down_list::ListC) {
        s32 reroll = rand_pool_next() % 3;
        if (reroll == 1)
            list = down_list::ListB;
        else if (reroll == 0)
            list = down_list::ListA;
        else if (reroll == 2)
            list = down_list::PickUp;
    }
    u8 ee_flags = g_ai_self->meter_flags;
    if (ee_flags & meter_flags::FinisherMode) {
        if ((ee_flags & meter_flags::FinisherTauntBoost) && ai_try_pick_up())
            return;
        // AI block +0x4E: the opponent's spirit, perceived
        if (mem_s16(blk(0x4E)) < 10 && list == down_list::ListB && g_ai_self->spirit_timer < 90) {
            if (chance_check(100)) {
                ai_set_mode(ai_mode::GrappleUnlessPickUpMove);
                return;
            }
            if (chance_check(300) && ai_list_pick_b(g_ai_self->slot))
                return;
        }
        if (g_ai_self->spirit_timer < 150 && ai_finisher_check())
            return;
        // AI block +0x90: the move set; 8412 = move 262's flag word (32-byte records, +0x1C)
        if (g_ai_self->spirit_timer >= 301 && list == down_list::ListC && (mem_u16(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x1000) &&
            chance_check((mem_u32(mem_u32(blk(0x90)) + 8412) & 0x8000) ? 450 : 200)) {
            ai_set_mode(ai_mode::RunToCornerAndClimb);
            return;
        }
        if (ai_try_pick_up())
            return;
    }
    if (ai_finisher_check())
        return;
    switch (list) {
    case down_list::ListA: ai_list_pick_a(g_ai_self->slot); break;
    case down_list::ListB: ai_list_pick_b(g_ai_self->slot); break;
    case down_list::ListC: ai_list_pick_c(g_ai_self->slot); break;
    case down_list::PickUp: ai_try_pick_up(); break;
    default: break;
    }
}

// N64 0x80108478: whether the CPU goes for its finisher (1 when it set a mode).
// - Only in the ring (where 0x01), or with where 0x8400 under rule 0x100; with rule 0x20, both
//   legal (role_flags 0x08) and the opponent's perceived spirit under 81.
// - Armed for it (misc_flags 0x04, mode 129, or below 30 opponent health with misc_flags 0x02): mode 27
//   when ai_finisher_kind says it fits, else mode 123 with arg 8.
// - Otherwise below 40 opponent health: a roll of 100 (200 with time limit option 1) x match
//   minutes; the opponent down more than 90 frames (perceived; halved under rule 0x80000), its last
//   damage 30+ or in state 49; then a roll of 20 x that + 2 x (15 or 25) x minutes (x1.5 with
//   misc_flags 0x01, again with the weak-opponent byte and misc_flags 0x02) for the same choice.
// No Mercy: ai_finisher_check (0x800F9288).
// - The time down is halved under rule 0x80000 (No Mercy has no such rule check).
// - The place test is where 0x8401 with rule 0x100 (No Mercy 0x101 with 0x4000).
s32 ai_finisher_check() {
    u16 where = mem_u16(blk(0x8A));  // the where-class
    if (!(where & 0x8401))
        return 0;
    if (!(where & 1) && !(g_match_rules & match_rules::FallsCountAnywhere))
        return 0;
    if (!(g_match_rules & match_rules::Pin))
        return 0;
    if (!(g_ai_self->role_flags & role_flags::Legal) || !(g_ai_opp->role_flags & role_flags::Legal))
        return 0;
    if (!(mem_s16(blk(0x4E)) < 81))  // the opponent's spirit, perceived
        return 0;
    bool armed = (g_ai_self->misc_flags & misc_flags::GrappleFinisher) || mem_s32(blk(0x00)) == ai_mode::RunOffRopes;  // AI block +0: the mode
    if (mem_s16(blk(0x4C)) < 30 && (g_ai_self->misc_flags & misc_flags::OwnFinisher))
        armed = true;
    if (!armed) {
        if (!(mem_s16(blk(0x4C)) < 40))
            return 0;
        // N64 0x8009C1C0: the time limit option; 0x80175AAC: g_match_minutes
        if (!chance_check(mem_s8(A_TIME_LIMIT) == time_limit::Min5 ? 200 * mem_s32(A_MATCH_CLOCK) : 100 * mem_s32(A_MATCH_CLOCK)))
            return 0;
        f32 down;
        if (g_match_rules & match_rules::SlowCount)
            down = (f32)((f64)(f32)mem_s16(blk(0x50)) * 0.5);
        else
            down = (f32)mem_s16(blk(0x50));
        if (!((f64)down > 90.0) && g_ai_opp->last_damage < 30 && g_ai_opp->state != state::TechnicalKnockoutStagger)
            return 0;
        s32 chance;
        if (mem_s8(A_TIME_LIMIT) == time_limit::Min5)
            chance = 20 * g_ai_opp->last_damage + 2 * (25 * mem_s32(A_MATCH_CLOCK));
        else
            chance = 20 * g_ai_opp->last_damage + 2 * (15 * mem_s32(A_MATCH_CLOCK));
        u16 self_misc_flags = g_ai_self->misc_flags;
        if (self_misc_flags & misc_flags::FavouriteMove)
            chance = (s32)((f64)chance * 1.5);
        if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)g_ai_self->slot) && (self_misc_flags & misc_flags::OwnFinisher))  // the weak-opponent byte
            chance = (s32)((f64)chance * 1.5);
        if (!chance_check(chance))
            return 0;
    }
    if (ai_finisher_kind())
        ai_set_mode(ai_mode::Grapple);
    else
        ai_set_mode_arg(ai_mode::CLeftTurningAway, ai_mode::GoPinDownedOpponent);
    return 1;
}

// N64 0x801087D4: whether the finisher fits a downed opponent (place_action_flags 0x200), 1 on a passed roll.
// - The kind: face down (pose_flags 0x01) 3 / 7 with the CPU within 1024 of the opponent's facing (AI
//   block +0x70), else 1 / 5; face up 0 / 4 within, else 2 / 6 (the higher with place_action_flags 0x400, the
//   opponent sitting).
// - The move for the kind (0x80152CA4) must have the move-set flag 0x200 (32-byte records, flags at
//   +0x1C): a roll of 500 (1000 with 0x8000).
// No Mercy: ai_finisher_kind (0x800F95A0). No difference found beyond offsets, masks and the
// move-set record size (32 here, 36 there).
s32 ai_finisher_kind() {
    if (!(g_ai_opp->place_action_flags & place_action_flags::Down))
        return 0;
    // AI block +0x70: the angle to the opponent
    bool within = abs_i(angle_diff(mem_s32(blk(0x70)), g_ai_opp->facing)) < 1024;
    const Wrestler *o = g_ai_opp;
    bool sitting = (o->place_action_flags & place_action_flags::Sitting) != 0;
    s32 kind;
    if (o->pose_flags & pose_flags::FaceDown)
        kind = within ? (sitting ? 7 : 3) : (sitting ? 5 : 1);
    else
        kind = within ? (sitting ? 4 : 0) : (sitting ? 6 : 2);
    s32 move = mem_s16(0x80152CA4 + 2u * (u32)kind);
    u32 move_flags = mem_u32(mem_u32(blk(0x90)) + 32u * (u32)move + 28);  // AI block +0x90: the move set
    if (!(move_flags & 0x200))
        return 0;
    return chance_check((move_flags & 0x8000) ? 1000 : 500) ? 1 : 0;
}

// N64 0x80108AC0: the slot's first CPU list (count 0x8016C020 + 12 x slot, entries 0x80175850 + 32
// x slot); 1 when it set a mode.
// - Not while a third party is busy; beyond the reach (AI block +0x84) walk up (58).
// - 40%: with favourites (ai_list_filter), a roll of 1000 (500 when move 252 or 254 has the
//   move-set flag 0x8000) picks one, looked up in the pairs at 0x80152CB4 (move, arg) to start
//   mode 123 with that arg; failing that, move 252's flag 0x8000 gives mode 10, move 254's mode 11.
// - Otherwise with trait MountOnDowned 50% mode 9, else mode 26.
// No Mercy: ai_list_pick_b (0x800F9894).
// - Here every entry counts (No Mercy counts only 236+ outside finisher mode).
// - The extra roll before the favourite and the pin modes 10 / 11 / 9 are new.
// - The fallback is mode 9 or 26 (No Mercy: always its mode 23, the same mode as 26 here).
// - The lists hold 8 entries (No Mercy 12).
s32 ai_list_pick_b(s32 slot) {
    if (ai_third_party_active())
        return 0;
    if (mem_f32(blk(0x84)) < mem_f32(blk(0x68))) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return 1;
    }
    s32 n = mem_s16(A_AI_LIST_COUNTS + 12u * (u32)slot);
    s32 fav[8], rest[8];
    s32 n_fav = ai_list_filter(n, fav, rest, A_AI_LIST_B + 32u * (u32)slot);
    if (chance_check(400)) {
        if (n_fav != 0) {
            // AI block +0x90: the move set; 8092 / 8156: the flag words of moves 252 / 254
            u32 moveset = mem_u32(blk(0x90));
            s32 chance = 500;
            if (!(mem_u32(moveset + 8092) & 0x8000) && !(mem_u32(moveset + 8156) & 0x8000))
                chance = 1000;
            if (chance_check(chance)) {
                s32 move = fav[VP_REM(rand_pool_next(), n_fav)];
                for (s32 i = 0; i < n; i++) {
                    if (move == mem_s16(0x80152CB4 + 4u * (u32)i)) {
                        ai_set_mode_arg(ai_mode::CLeftTurningAway, mem_s16(0x80152CB6 + 4u * (u32)i));
                        return 1;
                    }
                }
            }
        }
        u32 moveset = mem_u32(blk(0x90));
        if (mem_u32(moveset + 8092) & 0x8000) {
            ai_set_mode(ai_mode::CLeftAtFaceDownOpponentElsePin);  // go-pin variant (mode 8's handler)
            return 1;
        }
        if (mem_u32(moveset + 8156) & 0x8000) {
            ai_set_mode(ai_mode::CLeftAtFaceUpOpponentElsePin);  // go-pin variant (mode 8's handler)
            return 1;
        }
    }
    if ((mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & trait::MountOnDowned) && chance_check(500))
        ai_set_mode(ai_mode::GoPinDownedOpponentAlways);  // go-pin variant (mode 8's handler)
    else
        ai_set_mode(ai_mode::GrappleUnlessPickUpMove);
    return 1;
}

// N64 0x80108EAC: mode 22 (walk to the opponent and pick it up) unless a third party is busy with
// it; 1 when set.
// No Mercy: ai_try_pick_up (0x800F9C6C). No difference found.
s32 ai_try_pick_up() {
    if (ai_third_party_active())
        return 0;
    ai_set_mode(ai_mode::WalkToDownedOpponentAndPickUp);
    return 1;
}

// N64 0x80108EDC: 1 when another loaded wrestler (not the CPU nor its opponent) going after the same
// opponent is in state 10, 106-107, 122-128 or 130-132 (on the turnbuckle, in a ground attack, or in
// a move on or off the ropes, apron or turnbuckle).
// No Mercy: ai_third_party_active (0x800F9C9C). The state set is this game's own (No Mercy 10,
// 97-98, 113-119, 121-123); the loaded check is the s16 at +0x18 (No Mercy's roster_id).
s32 ai_third_party_active() {
    Wrestler *self = g_ai_self;  // N64 0x80175A70: the CPU being updated
    // The original walks the records from the pointer at 0x80175A74 (No Mercy's A_AI_WRESTLERS,
    // the address of g_wrestlers).
    for (s32 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1)  // not loaded (No Mercy's roster_id)
            continue;
        if (other->slot == self->slot)
            continue;
        if (other->slot == g_ai_opp->slot)  // N64 0x8016C144: its opponent
            continue;
        if (other->opponent != self->opponent)
            continue;
        s32 other_state = other->state;
        // 10 the turnbuckle perch; 106-107, 122-128 (0x7A running target move .. 0x80) and
        // 130-132 (0x82 dive ..): numbers from this game's asm.
        if (other_state == state::TurnbucklePerch ||
            (other_state >= state::BareHandedGroundAttack && other_state <= state::RunningGroundAttack) ||
            (other_state >= state::RunningMoveOffTheSide && other_state <= state::ApronToRingMove) ||
            (other_state >= state::TurnbuckleDiveMoves256And257 && other_state <= state::TurnbuckleDiveMoves261And262))
            return 1;
    }
    return 0;
}

// N64 0x80109354: at a lying or dazed opponent, after a skill roll.
// - A choice 0-2: 40% the trait byte 0x8016C148 (opponent health 100+) or 0x8016C050, else random;
//   on the floor or the raised place (place_action_flags 0x60) 2 becomes 0 or 1.
// - In finisher mode (meter_flags 0x04), with meter_flags 0x08: beyond 130 approach (58), opponent
//   situation 20 mode 65, else engage (1) with trait StyleShoot or the grapple approach (2).
// - In finisher mode without 0x08: spirit_timer 301+, choice 2 and attrs +0x38 bit 0x800 a roll of
//   200 (450 with move 257 a favourite) for mode 75; else beyond 130 mode 58, situation 20 mode
//   65, else a roll (800 with move 70 or 72 a favourite, 500 with attrs +0x38 bit 0x01, both only
//   with trait StyleShoot; else 0) for 1, else 2.
// - Otherwise choice 0 ai_decide_vs_down_far, 1 ai_decide_vs_down_near, 2 ai_list_pick_d.
// No Mercy: ai_decide_vs_lying_b (0x800F9FB4).
// - New here: the meter_flags 0x08 branch, and the engage roll (No Mercy chance_check(0)).
// - The place test is place_action_flags 0x60 (No Mercy location 0x04); the lying situation is 20 (No Mercy
//   19); move records are 32 bytes with the flags at +0x1C.
void ai_decide_vs_lying_b() {
    // N64 0x8016D0A0 holds the address of the CPU's AI block (No Mercy's g_ai_blk).
    if (!chance_check(mem_s32(mem_u32(A_AI_BLOCK) + 0x20)))  // the skill
        return;
    s32 choice = 0;  // ? the original leaves it unset; both branches below always set it
    if (mem_s16(mem_u32(A_AI_BLOCK) + 0x4C) >= 100)  // the opponent's health, perceived
        // a trait level (No Mercy attrs +25)
        choice = chance_check(400) ? mem_s8(A_AI_TRAIT_25) : rand_pool_next() % 3;
    if (mem_s16(mem_u32(A_AI_BLOCK) + 0x4C) < 100)
        // a trait level (No Mercy attrs +26)
        choice = chance_check(400) ? mem_s8(A_AI_TRAIT_26) : rand_pool_next() % 3;
    if ((g_ai_self->place_action_flags & (place_action_flags::OnFloor | place_action_flags::RaisedPlace)) && choice == 2) {
        s32 reroll = rand_pool_next() % 2;
        if (reroll == 0)
            choice = 0;
        else if (reroll == 1)
            choice = 1;
    }
    Wrestler *self = g_ai_self;
    u8 ee_flags = self->meter_flags;
    if (ee_flags & meter_flags::FinisherMode) {  // finisher mode
        if (ee_flags & meter_flags::FinisherTauntBoost) {
            u32 ai_block = mem_u32(A_AI_BLOCK);
            if ((f64)mem_f32(ai_block + 0x68) > 130.0) {  // the distance to the opponent
                ai_set_mode(ai_mode::WalkToDownedOpponent);
                return;
            }
            if (mem_s32(ai_block + 0x48) == 20) {  // the opponent's situation: lying
                ai_set_mode(ai_mode::LongWait);
                return;
            }
            if (mem_u32(self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)
                ai_set_mode(ai_mode::EngageNearbyOpponent);
            else
                ai_set_mode(ai_mode::GrappleApproach);
            return;
        }
        if (choice == 2 && self->spirit_timer >= 301 && (mem_u16(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x800)) {
            // move 257's record flags in the slot's move set (AI block +0x90)
            s32 chance = (mem_u32(mem_u32(mem_u32(A_AI_BLOCK) + 0x90) + 32u * 257u + 0x1C) & 0x8000) ? 450 : 200;
            if (chance_check(chance)) {
                ai_set_mode(ai_mode::RunToCornerAndClimb);
                return;
            }
        }
        u32 ai_block = mem_u32(A_AI_BLOCK);
        if ((f64)mem_f32(ai_block + 0x68) > 130.0) {
            ai_set_mode(ai_mode::WalkToDownedOpponent);
            return;
        }
        if (mem_s32(ai_block + 0x48) == 20) {
            ai_set_mode(ai_mode::LongWait);
            return;
        }
        u32 attrs = g_ai_self->attrs;
        s32 chance = 0;
        if (mem_u32(attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) {
            u32 moveset = mem_u32(ai_block + 0x90);  // the slot's move set
            if (mem_u32(moveset + 32u * 70u + 0x1C) & 0x8000)  // move 70 a favourite
                chance = 800;
            else if (mem_u32(moveset + 32u * 72u + 0x1C) & 0x8000)  // move 72 a favourite
                chance = 800;
            else if (mem_u16(attrs + offsetof(WrestlerAttrs, has_move_b)) & 1)
                chance = 500;
        }
        if (chance_check(chance))
            ai_set_mode(ai_mode::EngageNearbyOpponent);
        else
            ai_set_mode(ai_mode::GrappleApproach);
        return;
    }
    switch (choice) {
    case 0: ai_decide_vs_down_far(self->slot); break;  // No Mercy's ai_decide_vs_down_far
    case 1: ai_decide_vs_down_near(self->slot); break;  // No Mercy's ai_decide_vs_down_near
    case 2: ai_list_pick_d(self->slot); break;
    default: break;
    }
}

// N64 0x801096C0: the finish plan against a lying or dazed opponent (1 when it acted).
// - Armed (weapon_flags 0x01): hold R (0x10).
// - Lying (situation 20): 65, beyond 130 approach (58).
// - In finisher mode without bonus_flags 0x04 a plan move 71 or 82 is mode 104.
// - meter_flags 0x02: mode 60.
// - Then the plan's move (0x80175130 by slot; none: 0), not with plan bit 0x08 (AI +0x8C) outside
//   finisher mode: 257 (finisher mode only) and 256 the corner climb; 252 / 254 the grapple
//   approach (2) or 111 by whether the opponent faces the CPU; 105 mode 5; 273 and 275 (finisher
//   mode only) ai_try_run_at_dazed_opponent.
// - Else beyond 130: 58.
// - By the plan's bits:
//   - 0x1000: with AI flags 0x10 (+0x88) 2 / 1 by 0x4000 when faced, else 111; without the flag
//     move 192 / 194 / 196 / 198 / 104 modes 14 / 15 / 16 / 17 / 4, 278
//     ai_try_line_up_on_lying_opponent.
//   - 0x2000: with the flag 1 or 111.
//   - 0x100: with 0x10 (or faced) 2 / 1 by 0x4000, else 111.
//   - 0x200: 12.
// No Mercy: ai_decide_vs_lying_c (0x800FA26C).
// - New here: the finisher-mode check of plan moves 71 / 82 (mode 104) and the plan moves 252 / 254.
// - The lying situation is 20 (No Mercy 19).
s32 ai_decide_vs_lying_c() {
    Wrestler *self = g_ai_self;
    if (self->weapon_flags & weapon_flags::HoldingWeapon)
        mem_w16(mem_u32(A_AI_BLOCK) + 0x0C, btn::R);  // the AI block's held buttons: R
    u32 ai_block = mem_u32(A_AI_BLOCK);
    if (mem_s32(ai_block + 0x48) == 20) {  // the opponent's situation: lying
        ai_set_mode((f64)mem_f32(ai_block + 0x68) > 130.0 ? ai_mode::WalkToDownedOpponent : ai_mode::LongWait);
        return 1;
    }
    if ((self->meter_flags & meter_flags::FinisherMode) && !(self->bonus_flags & bonus_flags::FinisherTauntUsed)) {
        s32 plan = mem_s32(A_AI_FINISHER + 4u * (u32)self->slot);  // the slot's plan move (No Mercy 0x8016B580)
        if (plan == 0x47 || plan == 0x52) {
            ai_set_mode(ai_mode::FinisherStickUpThenGrapple);
            return 1;
        }
    }
    u8 ee_flags = self->meter_flags;
    if (ee_flags & meter_flags::Special) {
        ai_set_mode(ai_mode::TauntForFinisherMode);
        return 1;
    }
    if (mem_s32(A_AI_FINISHER + 4u * (u32)self->slot) == 0)
        return 0;
    if ((mem_u16(mem_u32(A_AI_BLOCK) + 0x8C) & 8) && !(ee_flags & meter_flags::FinisherMode))
        return 0;
    switch (mem_s32(A_AI_FINISHER + 4u * (u32)g_ai_self->slot)) {
    case 256:
        return ai_try_corner_climb() ? 1 : 0;
    case 257:
        if (!(g_ai_self->meter_flags & meter_flags::FinisherMode))
            return 0;
        return ai_try_corner_climb() ? 1 : 0;
    case 252:
        ai_set_mode(ai_faced_by(g_ai_self, g_ai_opp) ? ai_mode::GrappleApproach : ai_mode::SpinDazedOpponent);
        return 1;
    case 254:
        ai_set_mode(ai_faced_by(g_ai_self, g_ai_opp) ? ai_mode::SpinDazedOpponent : ai_mode::GrappleApproach);
        return 1;
    case 105:
        ai_set_mode(ai_mode::LineUpAndRunInAlternate);
        return 1;
    case 273:
        return ai_try_run_at_dazed_opponent() ? 1 : 0;
    case 275:
        if (!(g_ai_self->meter_flags & meter_flags::FinisherMode))
            return 0;
        return ai_try_run_at_dazed_opponent() ? 1 : 0;
    default:
        break;
    }
    ai_block = mem_u32(A_AI_BLOCK);
    if ((f64)mem_f32(ai_block + 0x68) > 130.0) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return 1;
    }
    u16 target_bits = mem_u16(ai_block + 0x8C);  // the plan's target bits
    s32 mode;
    if (target_bits & 0x1000) {
        if (mem_u8(ai_block + 0x88) & 0x10) {  // AI flags 0x10: both have the trait (or it, in finisher mode)
            if (!ai_faced_by(g_ai_self, g_ai_opp))
                mode = ai_mode::SpinDazedOpponent;
            else
                mode = (mem_u16(mem_u32(A_AI_BLOCK) + 0x8C) & 0x4000) ? ai_mode::GrappleApproach : ai_mode::EngageNearbyOpponent;
        } else {
            switch (mem_s32(A_AI_FINISHER + 4u * (u32)g_ai_self->slot)) {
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
        if (!(mem_u8(ai_block + 0x88) & 0x10))
            return 0;
        mode = ai_faced_by(g_ai_self, g_ai_opp) ? ai_mode::EngageNearbyOpponent : ai_mode::SpinDazedOpponent;
    } else if (target_bits & 0x100) {
        if (!(target_bits & 0x10)) {
            if (!ai_faced_by(g_ai_self, g_ai_opp))
                mode = ai_mode::SpinDazedOpponent;
            else
                mode = (mem_u16(mem_u32(A_AI_BLOCK) + 0x8C) & 0x4000) ? ai_mode::GrappleApproach : ai_mode::EngageNearbyOpponent;
        } else {
            mode = (target_bits & 0x4000) ? ai_mode::GrappleApproach : ai_mode::EngageNearbyOpponent;
        }
    } else if (target_bits & 0x200) {
        mode = ai_mode::StrikeThenFollowUp;
    } else {
        return 0;
    }
    ai_set_mode(mode);
    return 1;
}

// N64 0x8010A504: splits a slot's move list (count entries of (s16 move, u8 favourite)) into the
// favourites (that byte 0x01, into fav) and the rest (into rest); returns how many are favourites.
// No Mercy: ai_list_filter (0x800FAFDC). No difference found.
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

// N64 0x8010A560: the slot's six CPU move lists, built with ai_list_build from this game's
// (bit, move) tables at 0x80153400-0x801534D8; the counts go to 0x8016C020 + 12 x slot.
// No Mercy: ai_lists_init (0x800FB038). Every table, list and count address is this game's own;
// the first list has 8 pairs in 32 bytes per slot (No Mercy 12 in 48).
void ai_lists_init(s32 slot) {
    u32 slot_index = (u32)slot;
    mem_w16(A_AI_LIST_COUNTS + 12 * slot_index,
            (u16)ai_list_build(slot, 8, A_AI_LIST_B + 32 * slot_index, 0x80153400));
    mem_w16(A_AI_LIST_A_COUNT + 12 * slot_index,
            (u16)ai_list_build(slot, 8, A_AI_LIST_A + 32 * slot_index, 0x80153440));
    mem_w16(A_AI_LIST_C_COUNT + 12 * slot_index,
            (u16)ai_list_build(slot, 4, A_AI_LIST_C + 16 * slot_index, 0x80153480));
    mem_w16(A_AI_LIST_D_COUNT + 12 * slot_index,
            (u16)ai_list_build(slot, 3, A_AI_LIST_D + 12 * slot_index, 0x801534A0));
    mem_w16(A_AI_LIST_FLOOR_A_COUNT + 12 * slot_index,
            (u16)ai_list_build(slot, 4, A_AI_LIST_FLOOR_A + 16 * slot_index, 0x801534B8));
    mem_w16(A_AI_LIST_FLOOR_B_COUNT + 12 * slot_index,
            (u16)ai_list_build(slot, 4, A_AI_LIST_FLOOR_B + 16 * slot_index, 0x801534D8));
}

// N64 0x8010A6A8: a CPU move list from (bit, move) pairs.
// - Keeps entries with bit 0, or set in the attrs +0x34, as (u16 move, u8 favourite = the move
//   record's flags 0x8000). All `n` pairs are read.
// - Returns the count; when it is 0 the first entry's move is set to -1.
// No Mercy: ai_list_build (0x800FB184).
// - The attrs word is +0x34 (No Mercy +0x38); the move sets are 0x800A4AC0 + 17536 x slot,
//   32-byte records with the flags at +0x1C (No Mercy 0x800AA090, 19728, 36 bytes, +0x20).
s32 ai_list_build(s32 slot, s32 n, u32 out, u32 pairs) {
    s32 kept = 0;
    u32 entry = out;
    for (s32 i = 0; i < n; i++, pairs += 8) {
        u32 bit = mem_u32(pairs);
        if (bit != 0) {
            if ((u32)slot >= 4) VP_UNDECOMPILED("ai_list_build: slot out of range");  // the original does not check
            if (!(mem_u32(g_wrestlers[slot].attrs + offsetof(WrestlerAttrs, has_move_a)) & bit))
                continue;
        }
        mem_w16(entry, (u16)mem_u32(pairs + 4));
        u32 move = mem_u32(pairs + 4);
        mem_w8(entry + 2, (mem_u32(A_MOVESET_FLAGS + 17536u * (u32)slot + 32u * move) & 0x8000) ? 1 : 0);
        entry += 4;
        kept++;
    }
    if (!kept)
        mem_w16(out, 0xFFFF);
    return kept;
}

// N64 0x8010A7B0: the slot's plan move (0x80175130), when it is one of the 17 moves of the table
// 0x80152CE8 ((move, mask, kind) entries), must have its bit in the attrs (the u16 at +0x38 with kind 1,
// else the word at +0x34), or it clears. A plan move not in the table is kept.
// No Mercy: ai_finisher_validate (0x800FB2A4). The table has 17 entries here (No Mercy's loop 15); the
// attrs are +0x38 (u16) / +0x34 (No Mercy +0x3C / +0x38).
void ai_finisher_validate(s32 slot) {
    u32 plan_word = A_AI_FINISHER + 4u * (u32)slot;
    for (u32 i = 0; i < 17; i++) {
        u32 entry = 0x80152CE8 + 12 * i;
        if (mem_s32(entry) != mem_s32(plan_word))
            continue;
        if ((u32)slot >= 4) VP_UNDECOMPILED("ai_finisher_validate: slot out of range");  // the original does not check
        u32 attrs = g_wrestlers[slot].attrs;
        u32 allowed = mem_s32(entry + 8) == 1 ? (mem_u16(attrs + offsetof(WrestlerAttrs, has_move_b)) & mem_u32(entry + 4)) : (mem_u32(attrs + offsetof(WrestlerAttrs, has_move_a)) & mem_u32(entry + 4));
        if (!allowed)
            mem_w32(plan_word, 0);
        return;
    }
}

// N64 0x8010AA38: whether the legal man w (in the ring by place_action_flags 0x08, role_flags 0x08, tag rules)
// wants to tag out, with its partner ready (tag_place_flags 0x18).
// - A 30% roll when the CPU has lost 51+ health since it came in (+0x96), or after 2,700 frames in
//   (tag_state) with the partner loaded, on the apron or the raised place (place_action_flags 0x50) and at
//   point_120.z below 300.
// - Only below 90 perceived spirit.
// - Not (50%) while the opponent is down (situation 15-16 or 20).
// - Only with the partner in its team's own quarter of the ring (ring_quadrant).
// No Mercy: ai_wants_tag_out (0x800FB4C0).
// - New here: the partner's point_120.z < 300 test.
// - The partner comes from the pointer 0x80175AA8 (No Mercy indexes g_wrestlers by the CPU's
//   partner).
// - The down situations are 15, 16, 20 (No Mercy 15, 16, 19); masks are this game's (place_action_flags 0x08 /
//   0x50, role_flags 0x08, g_match_type 0x200).
s32 ai_wants_tag_out(Wrestler *w) {
    if (!(w->place_action_flags & place_action_flags::InRing))
        return 0;
    if (!(w->role_flags & role_flags::Legal))
        return 0;
    if (!(g_match_type & match_type::Tag))
        return 0;
    if (g_match_rules & match_rules::NoTag)
        return 0;
    if (!(g_ai_partner->tag_place_flags & (tag_place_flags::TagReachSide | tag_place_flags::TagReachCorner)))  // N64 0x80175AA8: the CPU's partner
        return 0;
    s32 want = 0;
    if (abs_i(g_ai_self->tag_health - w->health) >= 51) {  // health when it came in (No Mercy's tag_health)
        want = chance_check(300) ? 1 : 0;
    } else if (g_ai_self->tag_state >= 2701) {
        Wrestler *partner = g_ai_partner;
        if (partner->roster_id != -1 && (partner->place_action_flags & (place_action_flags::OnApron | place_action_flags::RaisedPlace)) && (f64)partner->point_120.z < 300.0 && chance_check(300))
            want = 1;
    }
    u32 ai_block = mem_u32(A_AI_BLOCK);  // the CPU's AI block
    if (mem_s16(ai_block + 0x3E) >= 90)  // its own spirit, perceived
        return 0;
    s32 opponent_situation = mem_s32(ai_block + 0x48);  // the opponent's situation
    if (opponent_situation >= 15 && (opponent_situation < 17 || opponent_situation == 20) && chance_check(500))
        return 0;
    s32 quadrant = ring_quadrant(g_ai_partner);
    if (g_ai_partner->slot & 2) {
        if (quadrant & 2)
            return 0;
    } else {
        if (!(quadrant & 2))
            return 0;
    }
    return want ? 1 : 0;
}

// N64 0x8010ABE4: 1 when the CPU, not allowed into the ring (illegal_man_may_be_in_ring), stands on the wrong
// team's ring sides (ring_zone 0-1 for slots 2 / 3, 2-3 for slots 0 / 1) away from its own corner
// (perceived quadrant, AI block +0x40, not 0 / not 2): it walks back along the apron.
// No Mercy: ai_apron_walk (0x800FBEB4). No difference found.
s32 ai_apron_walk() {
    if (illegal_man_may_be_in_ring(g_ai_self->slot))
        return 0;
    Wrestler *self = g_ai_self;
    s32 zone = self->ring_zone;
    if (zone < 0)
        return 0;
    if (zone < 2) {
        if (!((u16)self->slot & 2))
            return 0;
        return mem_s16(mem_u32(A_AI_BLOCK) + 0x40) != 0 ? 1 : 0;
    }
    if (zone < 4) {
        if ((u16)self->slot & 2)
            return 0;
        return mem_s16(mem_u32(A_AI_BLOCK) + 0x40) != 2 ? 1 : 0;
    }
    return 0;
}

// N64 0x8010D3BC: ai_set_mode, but mode flag 0x02 instead of 0x01: sets the mode, clears its step
// and timer, notes the opponent's state (+0x56) and sets the flags (+0x88) 0x02 after clearing 0x03.
// No Mercy: ai_set_mode_b (0x800FCEFC). The flags byte is +0x88 (No Mercy +0x80).
void ai_set_mode_b(s32 mode) {
    u32 ai_block = mem_u32(A_AI_BLOCK);  // the CPU's AI block (No Mercy's g_ai_blk)
    mem_w32(ai_block + 0x00, (u32)mode);
    mem_w32(ai_block + 0x04, 0);
    mem_w32(ai_block + 0x08, 0);
    mem_w8(ai_block + 0x88, mem_u8(ai_block + 0x88) & 0xFC);
    mem_w16(ai_block + 0x56, (u16)g_ai_opp->state);
    u32 ai_block_reread = mem_u32(A_AI_BLOCK);  // re-read by the original
    mem_w8(ai_block_reread + 0x88, mem_u8(ai_block_reread + 0x88) | 2);
}

// N64 0x8010D67C: ai_set_mode with an argument.
// - AI block +0 = mode, +0x8E = arg, +4 / +8 (step, timer) = 0, +0x56 = the opponent's state.
// - Clears the mode flags 0x03 (+0x88) without setting 0x01 as ai_set_mode does.
// No Mercy: ai_set_mode_arg (0x800FD0F0).
// - The block's fields sit at different offsets (the arg at +0x8E, No Mercy +0x86; the flags at
//   +0x88, No Mercy +0x80).
// - The block pointer is 0x8016D0A0 and the opponent pointer 0x8016C144.
// - Otherwise no difference found.
void ai_set_mode_arg(s32 mode, s16 arg) {
    u32 ai_block = mem_u32(A_AI_BLOCK);  // the CPU's AI block (No Mercy's A_AI_BLOCK)
    // The CPU's opponent (No Mercy's g_ai_opp): an N64 pointer into the wrestler records.
    const Wrestler *opp = &g_wrestlers[(mem_u32(A_AI_OPP) - A_WRESTLERS) / 788];
    mem_w32(ai_block + 0x00, (u32)mode);         // the mode
    mem_w16(ai_block + 0x8E, (u16)arg);          // the mode's argument (No Mercy's AI_RETURN_MODE)
    mem_w32(ai_block + 0x04, 0);                 // the step
    mem_w32(ai_block + 0x08, 0);                 // the timer
    mem_w16(ai_block + 0x56, (u16)opp->state);   // the opponent's state when the mode was set
    mem_w8(ai_block + 0x88, mem_u8(ai_block + 0x88) & 0xFC);
}

// N64 0x8010D6B4: which quarter of the ring a wrestler's point_120 is in: x > 0: 0 (z > 0) or 1;
// otherwise 3 (z > 0) or 2. The comparisons are 0 < x / 0 < z, so a NaN counts as not above 0.
// No Mercy: ring_quadrant (0x800FD128). No difference found.
s32 ring_quadrant(const Wrestler *w) {
    if (0.0f < w->point_120.x)
        return (0.0f < w->point_120.z) ? ring_corner::FarRight : ring_corner::NearRight;
    return (0.0f < w->point_120.z) ? ring_corner::FarLeft : ring_corner::NearLeft;
}

// N64 0x8010D714: the CPU's perceived values, the where-class and the mode flags.
// - Perceived: own health (cap 0.1) and spirit (0.1), the opponent's health (0.3) and spirit
//   (0.2), the distance (+0x68 into +0x60, 0.2), and its own five regions (+0x2A4, 0.1).
// - How long the opponent will stay down (its escape counter, 0.3) in states 0x18 / 0x34 / 0x35 /
//   0x37, 60 in state 0x31, else 0.
// - The where-class (+0x8A, cleared whole): a 4 x 4 grid of its own place (place_action_flags 0x08 / 0x10 /
//   0x20 / 0x40) by the opponent's (0x08 / 0x10 / 0x20 / none of these): 0x01-0x08 for self 0x08,
//   0x10-0x80 for 0x10, 0x100-0x800 for 0x20, 0x1000-0x8000 for 0x40.
// - Mode flags (+0x88): 0x10 both have trait IrishWhip (or only this one, with meter_flags 0x04);
//   0x20 a tag match (type 0x200) without rule 0x40 for a wrestler without role_flags 0x08; 0x40
//   under type 0x400 with rule 0x400.
// No Mercy: ai_update_perception (0x800FD188).
// - No height-difference reading (No Mercy perceives +0x90).
// - The down states are 0x18 / 0x34 / 0x35 / 0x37 and the 60 state 0x31 (No Mercy's own numbers
//   differ).
// - The where-class is a different encoding (a full 4 x 4 grid of place_action_flags bits, the word cleared
//   whole instead of keeping 0x1E00).
// - The trait is attrs +0x30 (No Mercy +0x34); the illegal-man test is type 0x200 / role_flags 0x08
//   (No Mercy 0x2000 / 0x10) and the over-the-top one type 0x400 (No Mercy 0x4000).
// - Block offsets: where +0x8A, flags +0x88 (No Mercy +0x82 / +0x80).
void ai_update_perception() {
    // The CPU being updated (0x80175A70, No Mercy's A_AI_SELF) and its opponent (0x8016C144, No
    // Mercy's g_ai_opp): N64 pointers into the wrestler records. The asm re-reads both and the block
    // pointer (0x8016D0A0) after every call; ai_perceive only calls rand_pool_next.
    Wrestler *self = &g_wrestlers[(mem_u32(A_AI_SELF) - A_WRESTLERS) / 788];
    Wrestler *o = &g_wrestlers[(mem_u32(A_AI_OPP) - A_WRESTLERS) / 788];
    u32 ai_block = mem_u32(A_AI_BLOCK);  // the CPU's AI block
    mem_w16(ai_block + 0x3C, (u16)(s32)ai_perceive((f32)self->health, 0.1f));    // own health
    mem_w16(ai_block + 0x4C, (u16)(s32)ai_perceive((f32)o->health, 0.3f));    // the opponent's health
    mem_w16(ai_block + 0x3E, (u16)(s32)ai_perceive((f32)self->spirit, 0.1f));    // own spirit
    mem_w16(ai_block + 0x4E, (u16)(s32)ai_perceive((f32)o->spirit, 0.2f));    // the opponent's spirit
    mem_wf32(ai_block + 0x60, ai_perceive(mem_f32(ai_block + 0x68), 0.2f));   // the distance
    for (s32 k = 0; k < 5; k++)  // its own five body regions (No Mercy's region[])
        mem_wf32(ai_block + 0x28 + 4u * (u32)k, ai_perceive(wf<f32>(self, 0x2A4 + 4u * (u32)k), 0.1f));
    switch (o->state) {  // jump table 0x80156260 on state - 0x18 (0-31)
    case state::SlumpedInCorner:
    case state::LyingDown:
    case state::Dazed:
    case state::HeldUpsideDown:
        mem_w16(ai_block + 0x50, (u16)(s32)ai_perceive((f32)o->escape, 0.3f));  // how long it stays down
        break;
    case state::TechnicalKnockoutStagger:
        mem_w16(ai_block + 0x50, 60);
        break;
    default:
        mem_w16(ai_block + 0x50, 0);
        break;
    }
    mem_w16(ai_block + 0x8A, 0);  // the where-class
    u16 self_place = self->place_action_flags;
    u16 where;
    if (self_place & place_action_flags::InRing) {
        u16 opponent_place = o->place_action_flags;
        if (opponent_place & place_action_flags::InRing)
            where = 0x0001;
        else if (opponent_place & place_action_flags::OnApron)
            where = 0x0002;
        else if (opponent_place & place_action_flags::OnFloor)
            where = 0x0004;
        else
            where = 0x0008;
    } else if (self_place & place_action_flags::OnApron) {
        u16 opponent_place = o->place_action_flags;
        if (opponent_place & place_action_flags::InRing)
            where = 0x0010;
        else if (opponent_place & place_action_flags::OnApron)
            where = 0x0020;
        else if (opponent_place & place_action_flags::OnFloor)
            where = 0x0040;
        else
            where = 0x0080;
    } else if (self_place & place_action_flags::OnFloor) {
        u16 opponent_place = o->place_action_flags;
        if (opponent_place & place_action_flags::InRing)
            where = 0x0100;
        else if (opponent_place & place_action_flags::OnApron)
            where = 0x0200;
        else if (opponent_place & place_action_flags::OnFloor)
            where = 0x0400;
        else
            where = 0x0800;
    } else if (self_place & place_action_flags::RaisedPlace) {
        u16 opponent_place = o->place_action_flags;
        if (opponent_place & place_action_flags::InRing)
            where = 0x1000;
        else if (opponent_place & place_action_flags::OnApron)
            where = 0x2000;
        else if (opponent_place & place_action_flags::OnFloor)
            where = 0x4000;
        else
            where = 0x8000;
    } else {
        // ? With none of place_action_flags 0x08 / 0x10 / 0x20 / 0x40 on itself the original never sets s2 and
        // ORs the caller's s2 (callee-saved; ai_update does not touch it) into +0x8A.
        VP_UNDECOMPILED("self in none of place_action_flags 0x08/0x10/0x20/0x40: the where-class takes the caller's s2");
    }
    mem_w8(ai_block + 0x88, mem_u8(ai_block + 0x88) & 0xEF);
    mem_w16(ai_block + 0x8A, mem_u16(ai_block + 0x8A) | where);
    u8 trait_flag = 0;
    if (mem_u32(self->attrs + offsetof(WrestlerAttrs, traits)) & trait::IrishWhip) {
        trait_flag = (u8)((self->meter_flags << 2) & 0x10);
        if (mem_u32(o->attrs + offsetof(WrestlerAttrs, traits)) & trait::IrishWhip)
            trait_flag = 0x10;
    }
    mem_w8(ai_block + 0x88, mem_u8(ai_block + 0x88) | trait_flag);
    mem_w8(ai_block + 0x88, mem_u8(ai_block + 0x88) & 0xDF);
    if ((g_match_type & match_type::Tag) && !(g_match_rules & match_rules::NoTag) &&
        !(self->role_flags & role_flags::Legal))
        mem_w8(ai_block + 0x88, mem_u8(ai_block + 0x88) | 0x20);
    mem_w8(ai_block + 0x88, mem_u8(ai_block + 0x88) & 0xBF);
    if ((g_match_type & match_type::Elimination) && (g_match_rules & match_rules::OverTheTop))
        mem_w8(ai_block + 0x88, mem_u8(ai_block + 0x88) | 0x40);
}

// N64 0x8010DC6C: the CPU's noisy reading of a value.
// - The error e = value x (1 - skill / 1000), at most value x cap.
// - The result value + e x 0.001 x r - e x 0.5 for a random r (rand_pool_next), not below 0.
// - A skill-1000 CPU reads exactly. The skill is AI block +0x20. Doubles where the original
//   converts.
// No Mercy: ai_perceive (0x800FD6DC). No difference found (the block pointer is 0x8016D0A0).
f32 ai_perceive(f32 value, f32 cap) {
    u32 ai_block = mem_u32(A_AI_BLOCK);  // the CPU's AI block
    f32 error = value * (f32)(1.0 - (f64)mem_s32(ai_block + 0x20) * 0.001);
    f32 max_error = value * cap;
    if (max_error < error)
        error = max_error;
    s32 roll = rand_pool_next();
    f64 error_wide = (f64)error;
    f32 out = (f32)((f64)value + error_wide * 0.001 * (f64)roll - error_wide * 0.5);
    if ((f64)out < 0.0)
        out = 0.0f;
    return out;
}

// N64 0x8010DD50: weighted pick from a list at `table` of 8-byte (s32 threshold, u16 value, pad)
// entries ended by a threshold of -1: a random r (rand_pool_next, drawn always), then the value of
// the first entry whose threshold is not below r; 0 when the list is empty or none qualifies.
// No Mercy: ai_pick_dpad (0x800FD7C0). No difference found.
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

// N64 0x8010DF38: mode 0: the choice every frame until a mode is set.
// No Mercy: ai_mode_0_think (0x800FD970). No difference found.
void ai_mode_0_think() { ai_choose_mode(); }

// N64 0x8010F0A8: mode 6, a strike.
// - Step 0: B (0x4000) when the where-class has any of 0x7BFE or it holds a weapon (weapon_flags
//   0x01); else a move from the strike list (ai_pick_strike_move kind 0; 4 / 5 against an
//   opponent in situation 21, 5 when its frame_flags has 0x08).
// - Step 1: its own strike (situation 8) moves on to step 2, else mode 0; then (the same frame)
//   step 2.
// - Step 2, once standing (situation 1):
//   - an opponent in situation 17 / 18, where-class 0x8403, more than 170 away and a skill roll:
//     ai_try_running_attack(1) (a running attack);
//   - within 160 a skill roll and 25% strike again (step 0);
//   - unarmed a skill roll against situation 8 presses R, 11 A or L (50%), and against 1 / 14
//     goes to mode 1;
//   - else mode 0.
// No Mercy: ai_mode_6_strike (0x800FE508).
// - Armed it presses B always (No Mercy R under the DQ rule g_match_rules 0x2000).
// - The opponent situation for the corner kinds is 21 (No Mercy 20).
// - The where-class masks are 0x7BFE / 0x8403 (No Mercy 0xE0FE / 0x103, a different encoding).
// - The mode changes are ai_set_mode inlined.
void ai_mode_6_strike() {
    u32 ai_block = mem_u32(A_AI_BLOCK);  // the CPU's AI block
    Wrestler *self = &g_wrestlers[(mem_u32(A_AI_SELF) - A_WRESTLERS) / 788];  // the CPU
    s32 step = mem_s32(ai_block + 0x04);
    if (step == 0) {
        if ((mem_u16(ai_block + 0x8A) & 0x7BFE) || (self->weapon_flags & weapon_flags::HoldingWeapon)) {
            mem_w16(ai_block + 0x0C, btn::B);  // B
        } else {
            s32 kind = 0;
            if (mem_s32(ai_block + 0x48) == 21) {  // the opponent's situation
                const Wrestler *opp = &g_wrestlers[(mem_u32(A_AI_OPP) - A_WRESTLERS) / 788];
                kind = (opp->frame_flags & frame_flags::HeldUpsideDown) ? 5 : 4;
            }
            mem_w16(ai_block + 0x0C, ai_pick_strike_move(1, kind, nullptr));
        }
        mem_w32(ai_block + 0x04, (u32)(mem_s32(ai_block + 0x04) + 1));
        return;
    }
    if (step == 1) {
        if (mem_s32(ai_block + 0x24) == 8)  // its own situation: striking
            mem_w32(ai_block + 0x04, 2);
        else
            ai_set_mode(ai_mode::Think);  // (inlined in the original)
    } else if (step != 2) {
        return;
    }
    if (mem_s32(ai_block + 0x24) != 1)  // not standing
        return;
    s32 opponent_situation = mem_s32(ai_block + 0x48);
    if (opponent_situation < 19 && opponent_situation >= 17 && (mem_u16(ai_block + 0x8A) & 0x8403) &&
        170.0 < (f64)mem_f32(ai_block + 0x60) && chance_check(mem_s32(ai_block + 0x20))) {
        ai_try_running_attack(1);  // a running attack (No Mercy's ai_try_running_attack)
        return;
    }
    if ((f64)mem_f32(ai_block + 0x60) < 160.0) {
        if (chance_check(mem_s32(ai_block + 0x20)) && chance_check(250)) {
            mem_w32(ai_block + 0x04, 0);  // strike again
            return;
        }
        if (!(self->weapon_flags & weapon_flags::HoldingWeapon) && chance_check(mem_s32(ai_block + 0x20))) {
            s32 situation_now = mem_s32(ai_block + 0x48);  // the opponent's situation, read again
            if (situation_now == 8) {
                mem_w16(ai_block + 0x0C, btn::R);  // R
            } else if (situation_now == 11) {
                mem_w16(ai_block + 0x0C, chance_check(500) ? btn::A : btn::L);  // A or L
            } else if (situation_now == 1 || situation_now == 14) {
                ai_set_mode(ai_mode::EngageNearbyOpponent);  // (inlined in the original)
                return;
            }
        }
    }
    ai_set_mode(ai_mode::Think);  // (inlined in the original)
}

// N64 0x8010F3CC: picks an entry from the CPU's move list of `kind` and returns its buttons.
// - The lists: kind 0: 0x80153088, 4 entries; 1: 0x801530A8, 3; 2: 0x801530C0, 2; 3: 0x801530D0,
//   4; 4-6: 0x801530F0 / 0x80153100 / 0x80153110, 2 each; 7: 0x80153120, 1; 8 bytes an entry:
//   s32 move, u16 buttons, s8 list slot.
// - With the weak-opponent flag (0x801758D0[slot]): the entry of the planned move
//   (0x80175130[slot]).
// - Else with flags bit 0x01: a 30% roll for the first whose move record (32 bytes, at AI block
//   +0x90) has flag 0x8000 at +0x1C.
// - Else, or failing those, a random entry.
// - Flags bit 0x02 instead takes the entry whose list slot has the lowest count (+4 of 8-byte
//   entries at AI block +0x94; ties 50 / 50).
// - `out_index` gets the entry's list slot.
// No Mercy: ai_pick_strike_move (0x800FE7C8).
// - A kind outside 0-7 leaves the list and its count unset (the No Mercy decomp uses list 0).
// - With neither the weak flag nor flags bit 0x01 nor 0x02 the pick is unset (No Mercy decomp: 0).
// - The move record is 32 bytes with the flag word at +0x1C, read inline (No Mercy ai_move_flags
//   on 36-byte records); the record and count pointers are AI block +0x90 / +0x94 (No Mercy
//   +0x88 / +0x8C).
u16 ai_pick_strike_move(s32 flags, s32 kind, s32 *out_index) {
    u32 list;
    s32 n;
    switch ((u32)kind) {  // jump table 0x801563A8
    case 0: list = 0x80153088; n = 4; break;
    case 1: list = 0x801530A8; n = 3; break;
    case 2: list = 0x801530C0; n = 2; break;
    case 3: list = 0x801530D0; n = 4; break;
    case 4: list = 0x801530F0; n = 2; break;
    case 5: list = 0x80153100; n = 2; break;
    case 6: list = 0x80153110; n = 2; break;
    case 7: list = 0x80153120; n = 1; break;
    default:
        // ? The original falls through with s1 / s2 (count / list) as the caller left them.
        VP_UNDECOMPILED("kind outside 0-7: the list and count are the caller's s1 / s2");
    }
    const Wrestler *self = &g_wrestlers[(mem_u32(A_AI_SELF) - A_WRESTLERS) / 788];  // the CPU
    s32 slot = self->slot;
    s8 weak = mem_s8(A_AI_FINISH_PLAN + (u32)slot);  // the weak-opponent flag (No Mercy 0x8016B718)
    s32 pick;
    if (weak != 0 || (flags & 1)) {
        pick = -1;
        if (weak != 0) {
            s32 planned_move = mem_s32(A_AI_FINISHER + 4u * (u32)slot);  // the planned move (No Mercy 0x8016B580)
            for (s32 i = 0; i < n; i++) {
                if (planned_move == mem_s32(list + 8u * (u32)i)) {
                    pick = i;
                    break;
                }
            }
        } else if (chance_check(300)) {
            u32 records = mem_u32(mem_u32(A_AI_BLOCK) + 0x90);  // the slot's move records (32 bytes)
            for (s32 i = 0; i < n; i++) {
                if (mem_u32(records + 32u * (u32)mem_s32(list + 8u * (u32)i) + 0x1C) & 0x8000) {
                    pick = i;
                    break;
                }
            }
        }
        if (pick == -1)
            pick = VP_REM(rand_pool_next(), n);
    } else if (!(flags & 2)) {
        // ? Neither branch sets s3 (the pick) and flags bit 0x02 is clear: the original reads the
        // entry at the caller's s3.
        VP_UNDECOMPILED("no weak flag and flags without 0x01 / 0x02: the pick is the caller's s3");
    }
    if (flags & 2) {
        pick = 0;
        for (s32 i = 1; i < n; i++) {
            s8 list_slot = mem_s8(list + 8u * (u32)i + 6);
            if (list_slot == -1)
                continue;
            u32 counts = mem_u32(mem_u32(A_AI_BLOCK) + 0x94);  // per list slot, s16 count at +4
            s16 count = mem_s16(counts + 8u * (u32)(s32)list_slot + 4);
            if (count < mem_s16(counts + 8u * (u32)(s32)mem_s8(list + 8u * (u32)pick + 6) + 4))
                pick = i;
            if (count == mem_s16(counts + 8u * (u32)(s32)mem_s8(list + 8u * (u32)pick + 6) + 4) && chance_check(500))
                pick = i;
        }
    }
    if (out_index)
        *out_index = mem_s8(list + 8u * (u32)pick + 6);
    return mem_u16(list + 8u * (u32)pick + 4);
}

// N64 0x8010F9D8: mode 12, a strike and a follow-up.
// - Step 0: B.
// - Step 1, while striking (situation 8): the next input into +0x10: B when the where-class has
//   0x200 or (without the weak-opponent flag) it holds a weapon; else a move from the strike list
//   (ai_pick_strike_move kind 1; flags 1 with the weak-opponent flag, 2 with mode flag 0x02, else
//   1); then held (+0x0C) and step 2. Not striking: mode 0.
// - Step 2: while striking in state 0x22 it keeps holding; standing again, against an opponent in
//   situation 17 / 18 more than 170 away a 50% roll to try a running attack (ai_try_running_attack(1));
//   nearer, or the roll failed, it stays in this step and tests again; any other situation mode 0.
// No Mercy: ai_mode_9_strike_follow (0x800FEC98).
// - Armed it stores B into +0x10 and holds it like the other paths (No Mercy stores B / R under
//   the DQ rule into +0x0C and then overwrites it with the stale +0x10).
// - The test for an opponent on the apron (the CPU on the floor) is where-class 0x200 (No Mercy 0x80).
// - The mode changes are ai_set_mode inlined.
void ai_mode_12_strike_follow() {
    u32 ai_block = mem_u32(A_AI_BLOCK);  // the CPU's AI block
    s32 step = mem_s32(ai_block + 0x04);
    if (step == 0) {
        mem_w16(ai_block + 0x0C, btn::B);  // B
        mem_w32(ai_block + 0x04, (u32)(mem_s32(ai_block + 0x04) + 1));
        return;
    }
    if (step == 1) {
        if (mem_s32(ai_block + 0x24) != 8) {  // not striking
            ai_set_mode(ai_mode::Think);  // (inlined in the original)
            return;
        }
        if (mem_u16(ai_block + 0x8A) & 0x200) {
            mem_w16(ai_block + 0x10, btn::B);  // the pending input: B
        } else {
            const Wrestler *self = &g_wrestlers[(mem_u32(A_AI_SELF) - A_WRESTLERS) / 788];  // the CPU
            if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)self->slot) != 0) {  // the weak-opponent flag
                mem_w16(ai_block + 0x10, ai_pick_strike_move(1, 1, nullptr));
            } else if (self->weapon_flags & weapon_flags::HoldingWeapon) {  // holding a weapon
                mem_w16(ai_block + 0x10, btn::B);
            } else {
                s32 pick_flags = (mem_u8(ai_block + 0x88) & 2) ? 2 : 1;
                mem_w16(ai_block + 0x10, ai_pick_strike_move(pick_flags, 1, nullptr));
            }
        }
        mem_w16(ai_block + 0x0C, mem_u16(ai_block + 0x10));
        mem_w32(ai_block + 0x04, (u32)(mem_s32(ai_block + 0x04) + 1));
        return;
    }
    if (step != 2)
        return;
    s32 own_situation = mem_s32(ai_block + 0x24);
    if (own_situation == 1) {
        s32 opponent_situation = mem_s32(ai_block + 0x48);
        if (opponent_situation < 19 && opponent_situation >= 17) {
            if (170.0 < (f64)mem_f32(ai_block + 0x60) && chance_check(500))
                ai_try_running_attack(1);  // a running attack (No Mercy's ai_try_running_attack)
            return;
        }
        ai_set_mode(ai_mode::Think);  // (inlined in the original)
        return;
    }
    if (own_situation == 8) {
        const Wrestler *self = &g_wrestlers[(mem_u32(A_AI_SELF) - A_WRESTLERS) / 788];  // the CPU
        if (self->state == state::Strike)
            mem_w16(ai_block + 0x0C, mem_u16(ai_block + 0x10));
        return;
    }
    ai_set_mode(ai_mode::Think);  // (inlined in the original)
}

// N64 0x8010FFE0: a direction for evading, -1 for none.
// - 0 / 2 / 4 / 6 for the first of the four side angles (0x80153C10) within 170 of the CPU's angle
//   to the opponent (AI block +0x70).
// - Else 1 / 3 / 5 / 7 for the first ring corner (x / z pairs at 0x80153BF0) whose direction from
//   the CPU's point (0x8016C190) is within 170 of it.
// No Mercy: ai_run_strike_dir (0x800FF1B4).
// - The corners are x / z pairs (8 bytes) with the angle from line_xz's fourth word (No Mercy
//   12-byte points and angle_to).
// - The angle is at AI block +0x70 (No Mercy +0x64), re-read for every test.
s32 ai_run_strike_dir() {
    for (s32 i = 0; i < 4; i++) {
        s32 angle = mem_s32(mem_u32(A_AI_BLOCK) + 0x70);  // the angle to the opponent
        if (abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)i), angle)) < 170)  // No Mercy's side_angle
            return 2 * i;
    }
    // The CPU's own copy of its point_120 (No Mercy's A_AI_SELF_POINT).
    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
    for (s32 i = 0; i < 4; i++) {
        // ? y is left unset by the asm; line_xz reads only x and z.
        Vec3 corner = {mem_f32(A_RING_CORNERS + 8u * (u32)i), 0.0f, mem_f32(A_RING_CORNERS_Z + 8u * (u32)i)};
        Vec4 relative;  // x dx, y the distance, z dz, w the angle (an s32)
        line_xz(&self_point, &corner, &relative);
        s32 angle;
        std::memcpy(&angle, &relative.w, 4);
        if (abs_i(angle_diff(angle, mem_s32(mem_u32(A_AI_BLOCK) + 0x70))) < 170)
            return 1 + 2 * i;
    }
    return -1;
}

// N64 0x80110CF4: AI mode 18, the CPU's decision after it whips the opponent (or after mode 127).
// No Mercy: ai_mode_15_after_whip (0x800FFB98). What differs:
// - The partner-distance check (ai_partner_distance, mode 16) is gone; the side distance is inlined.
// - The opponent's running test adds the where-class 0x8000 / facing branch.
// - The AI block is reached through a pointer (0x8016D0A0) and its fields sit at other offsets
//   (flags +0x88, where +0x8A, move set +0x90 with 32-byte entries).
// Steps:
// - Step 0: standing (own situation 1), against an opponent rebounding (3) step 1, at 30 wait; own
//   situation 29 wait; else mode 0.
// - Step 1: on the floor (place_action_flags 0x20) mode 0.
// - Both in the ring: in singles (match type 0x100) or over the top (AI flags 0x40), a running-move trait
//   (attrs +0x30 0x700000) and mode 127 not among the last five, the side the opponent is toward
//   more than 260 away and level 2+: 45% (else 15%, or 45% with attrs +0x18 == 2) mode 127.
// - Still in the ring, with attrs +0x34 0x80000 and a side target: mode 101 at 20% (40% with move 278
//   a favourite, 100% when it is the planned move).
// - Then a running opponent (run_flags 0x20): in the ring, or with where-class 0x8000 and the opponent
//   facing within 113 of 2048, the partner mode (ai_meet_runner_mode, by run_flags 0x40), else 0.
void ai_mode_18_after_whip() {
    u32 block = mem_u32(A_AI_BLOCK);  // the CPU's AI block (No Mercy: g_ai_blk, a fixed block there)
    s32 step = mem_s32(block + 0x04);
    if (step == 0) {
        s32 own_situation = mem_s32(block + 0x24);  // its own situation
        if (own_situation == 1) {
            s32 opp_situation = mem_s32(block + 0x48);  // the opponent's situation
            if (opp_situation == 30)
                return;
            if (opp_situation == 3) {
                mem_w32(block + 0x04, (u32)own_situation);  // step 1
                return;
            }
        } else if (own_situation == 29) {
            return;
        }
        ai_set_mode(ai_mode::Think);  // (inlined ai_set_mode)
        return;
    }
    if (step != 1)
        return;
    Wrestler *self = &g_wrestlers[(mem_u32(A_AI_SELF) - A_WRESTLERS) / 788u];  // the CPU (No Mercy g_ai_self)
    Wrestler *o = &g_wrestlers[(mem_u32(A_AI_OPP) - A_WRESTLERS) / 788u];  // its opponent (No Mercy g_ai_opp)
    if (self->place_action_flags & place_action_flags::OnFloor) {  // on the floor (No Mercy location 0x04)
        ai_set_mode(ai_mode::Think);  // (inlined)
        return;
    }
    if (mem_u16(block + 0x8A) & 1) {  // where-class: both in the ring
        if (((g_match_type & match_type::Singles) || (mem_u8(block + 0x88) & 0x40)) && (mem_u32(self->attrs + offsetof(WrestlerAttrs, traits)) & (trait::LeapRunner | trait::DropUnderRunner | trait::LeapOrDropRunner)) &&
            (s8)ai_mode_recent(ai_mode::LButtonAgainstRunner, 5) == 0) {
            // The CPU's and the opponent's point_120 copies (No Mercy A_AI_SELF_POINT / A_AI_OPP_POINT).
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
            Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
            s32 side = dir8_to(&self_point, &opp_point) / 2;  // dir8_to / 2
            f32 side_dist;
            switch (side) {  // inlined ai_side_distance
            case ring_side::Far: side_dist = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT_Z)); break;
            case ring_side::Right: side_dist = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT)); break;
            case ring_side::Near: side_dist = (f32)((f64)mem_f32(A_AI_SELF_POINT_Z) + 230.0); break;
            case ring_side::Left: side_dist = (f32)((f64)mem_f32(A_AI_SELF_POINT) + 230.0); break;
            default:
                // ? the original leaves f20 as the caller left it; unreachable for a dir8 of 0-7.
                side_dist = 230.0f;
                break;
            }
            if (260.0 < (f64)side_dist && mem_s32(block + 0x1C) >= cpu_level::Normal) {  // level 2+
                s32 chance = 450;
                if (!(mem_u8(block + 0x88) & 0x40))
                    chance = (mem_s8(self->attrs + offsetof(WrestlerAttrs, ai_type)) == 2) ? 450 : 150;
                if (chance_check(chance)) {
                    ai_set_mode(ai_mode::LButtonAgainstRunner);  // (No Mercy 114); inlined
                    return;
                }
            }
        }
        if ((mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x80000) && (s8)ai_side_target(nullptr) != 0) {
            s32 chance;
            // The finish plan: active flag (s8 per slot) and its move (s32 per slot).
            if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)self->slot) != 0 && mem_s32(A_AI_FINISHER + 4u * (u32)(s32)self->slot) == 278)
                chance = 1000;
            else
                chance = (mem_u32(mem_u32(block + 0x90) + 8924) & 0x8000) ? 400 : 200;  // move 278's move-set flags (+0x1C)
            if (chance_check(chance)) {
                ai_set_mode(ai_mode::PickTargetAndRun);  // (No Mercy 90); inlined
                return;
            }
        }
    }
    if (!(o->run_flags & run_flags::Whipped))  // the opponent is not running
        return;
    u16 where = mem_u16(block + 0x8A);
    s32 can_meet = where & 1;
    if ((where & 0x8000) && abs_i(angle_diff(o->facing, 2048)) < 113)
        can_meet = 1;
    if (!can_meet) {
        ai_set_mode(ai_mode::Think);  // (inlined)
        return;
    }
    ai_set_mode(ai_meet_runner_mode((o->run_flags & run_flags::StrongWhip) ? 1 : 0));  // inlined
}

// N64 0x8011113C: the mode for meeting a runner (mode 18's choice; returns it).
// No Mercy: ai_meet_runner_mode (0x800FFE6C). What differs:
// - Out of the ring the count is 5 when the CPU's z is beyond 528 (No Mercy: always 3).
// - The side distance is inlined.
// - The move-set entries are 32 bytes with the flags at +0x1C (No Mercy 36 / +0x20).
// - A kind other than 0 / 1 picks no list.
// Steps:
// - In finisher mode (meter_flags 0x04): mode 21 with the finish plan's move 102, or without a plan
//   with attrs +0x38 (u16) 0x10.
// - The list (kind 1: 0x80153168, kind 0: 0x80153148: s16 move, s16 mode pairs) has 3 entries
//   usable; in the ring with the side behind the CPU within 210: 8 with the rope bits (attrs
//   +0x34 0x1800000), else 7; not in the ring, 5 when the CPU's z is beyond 528.
// - With the plan, its move's mode.
// - With 8 entries and AI flags 0x40: 85% a 50 / 50 of 118 and 119.
// - Else 40% a random favourite (move-set flag 0x8000), else a random entry.
s32 ai_meet_runner_mode(s32 kind) {
    Wrestler *self = &g_wrestlers[(mem_u32(A_AI_SELF) - A_WRESTLERS) / 788u];  // the CPU (No Mercy g_ai_self)
    u32 slot = (u32)(s32)self->slot;
    if (self->meter_flags & meter_flags::FinisherMode) {  // finisher mode
        if (mem_s8(A_AI_FINISH_PLAN + slot) != 0) {  // with a finish plan
            if (mem_s32(A_AI_FINISHER + 4u * slot) == 102)
                return ai_mode::CatchRunnerVariant3;  // catch the runner, variant 3 (No Mercy 18)
        } else if (mem_u16(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x10) {
            return ai_mode::CatchRunnerVariant3;
        }
    }
    u32 block = mem_u32(A_AI_BLOCK);  // the CPU's AI block
    s32 n;
    if (mem_u16(block + 0x8A) & 1) {  // both in the ring
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
        s32 side = (dir8_to(&self_point, &opp_point) / 2) ^ 2;  // the side behind the CPU, away from the opponent
        f32 side_dist;
        switch (side) {  // inlined ai_side_distance
        case 0: side_dist = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT_Z)); break;
        case 1: side_dist = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT)); break;
        case 2: side_dist = (f32)((f64)mem_f32(A_AI_SELF_POINT_Z) + 230.0); break;
        case 3: side_dist = (f32)((f64)mem_f32(A_AI_SELF_POINT) + 230.0); break;
        default:
            // ? the original leaves f20 as the caller left it; unreachable for a dir8 of 0-7.
            side_dist = 230.0f;
            break;
        }
        if (mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x1800000)
            n = ((f64)side_dist < 210.0) ? 8 : 3;
        else
            n = ((f64)side_dist < 210.0) ? 7 : 3;
    } else {
        n = (528.0 < (f64)mem_f32(A_AI_SELF_POINT_Z)) ? 5 : 3;
    }
    // ? the original sets the list only for kind 0 and 1 (else s2 keeps the caller's value); the
    // callers pass only 0 / 1.
    u32 list = (kind == 1) ? 0x80153168u : 0x80153148u;
    if (mem_s8(A_AI_FINISH_PLAN + slot) != 0) {
        s32 plan_move = mem_s32(A_AI_FINISHER + 4u * slot);
        for (s32 i = 0; i < n; i++)
            if (plan_move == mem_s16(list + 4u * (u32)i))
                return mem_s16(list + 4u * (u32)i + 2);
    }
    if (n == 8 && (mem_u8(block + 0x88) & 0x40) && chance_check(850))
        return chance_check(500) ? ai_mode::RunWithMoveVariant1 : ai_mode::RunWithMoveVariant2;  // running moves (No Mercy 105 / 106)
    if (chance_check(400)) {
        s16 favourites[8];
        s32 favourite_count = 0;
        for (s32 i = 0; i < n; i++) {
            u32 entry = list + 4u * (u32)i;
            if (mem_u32(mem_u32(block + 0x90) + 32u * (u32)(s32)mem_s16(entry) + 28) & 0x8000)  // a favourite
                favourites[favourite_count++] = (s16)mem_u16(entry + 2);
        }
        if (favourite_count > 0)
            return favourites[VP_REM(rand_pool_next(), favourite_count)];
    }
    return mem_s16(list + 4u * (u32)VP_REM(rand_pool_next(), n) + 2);
}

// N64 0x801114F4: modes 19-21, a runner (situation 3) meeting the CPU face to face: within 150 (20:
// within 200) A for 2 (14) frames (the timer 3 / 15 is counted down first), 21 up-stick (80) in finisher
// mode; caught (situation 11), A for what is left of the timer.
// No Mercy: ai_mode_16_meet_runner (0x80100174). No difference found beyond the mode numbers
// (19 / 20 / 21 for No Mercy's 16 / 17 / 18) and the AI block being reached through a pointer.
void ai_mode_19_meet_runner() {
    u32 block = mem_u32(A_AI_BLOCK);  // the CPU's AI block
    switch (mem_s32(block + 0x04)) {
    case 0: {
        if (mem_s32(block + 0x48) != 3)
            ai_set_mode(ai_mode::Think);  // think (inlined); the facing check below still runs
        Wrestler *self = &g_wrestlers[(mem_u32(A_AI_SELF) - A_WRESTLERS) / 788u];
        Wrestler *o = &g_wrestlers[(mem_u32(A_AI_OPP) - A_WRESTLERS) / 788u];
        if (abs_i(angle_diff(self->facing, o->facing)) >= 1793)
            mem_w32(block + 0x04, (u32)(mem_s32(block + 0x04) + 1));
        return;
    }
    case 1: {
        s32 mode = mem_s32(block + 0x00);
        if (mode == ai_mode::CatchRunnerVariant2) {
            if ((f64)mem_f32(block + 0x60) < 200.0) {  // perceived distance
                mem_w32(block + 0x18, 15);
                mem_w32(block + 0x04, (u32)(mem_s32(block + 0x04) + 1));
            }
        } else if (mode == ai_mode::CatchRunnerVariant1 || mode == ai_mode::CatchRunnerVariant3) {
            if ((f64)mem_f32(block + 0x60) < 150.0) {
                mem_w32(block + 0x18, 3);
                mem_w32(block + 0x04, (u32)(mem_s32(block + 0x04) + 1));
            }
        }
        if (mem_s32(block + 0x48) != 3)
            ai_set_mode(ai_mode::Think);  // inlined
        return;
    }
    case 2: {
        s32 timer = mem_s32(block + 0x18) - 1;
        mem_w32(block + 0x18, (u32)timer);
        if (timer > 0) {
            Wrestler *self = &g_wrestlers[(mem_u32(A_AI_SELF) - A_WRESTLERS) / 788u];
            if (mem_s32(block + 0x00) == ai_mode::CatchRunnerVariant3 && (self->meter_flags & meter_flags::FinisherMode))
                mem_w8(block + 0x13, 80);  // stick up
            else
                mem_w16(block + 0x0C, btn::A);  // hold A
        }
        s32 own_situation = mem_s32(block + 0x24);
        if (own_situation == 1)
            return;
        if (own_situation == 11) {
            mem_w32(block + 0x04, (u32)(mem_s32(block + 0x04) + 1));
            return;
        }
        ai_set_mode(ai_mode::Think);  // inlined
        return;
    }
    case 3:
        if (mem_s32(block + 0x24) == 11) {
            s32 timer = mem_s32(block + 0x18) - 1;
            mem_w32(block + 0x18, (u32)timer);
            if (timer > 0)
                mem_w16(block + 0x0C, btn::A);  // hold A
        } else {
            ai_set_mode(ai_mode::Think);  // inlined
        }
        return;
    default:
        return;
    }
}

// N64 0x80112AD8: the weak-opponent plan's lock-up action (1 when it acted), in the ring, not with
// grapple_flags 0x600, by the plan's target bits (AI +0x8C; 0x08 only in finisher mode).
// No Mercy: ai_lockup_special (0x801011E4). What differs:
// - The corner (139 / 129) and the 0x08 open branch (83 / 72) add a plan move that queues A + B (0xC000).
// - The 0x08 open branch takes a strong grip as grapple_flags 0x04 or 0x10000000 and adds the grapple_flags 0x02
//   move (82 / 71).
// - In that branch, with 0x10 from the front it presses L (as No Mercy), but without 0x10 from behind it
//   does nothing (No Mercy: L there too).
// Branches:
// - 0x1000 (grapple_flags 0x180 clear, AI flags 0x10): 0x08 a push (ai_lockup_dir_move, d-pad table
//   0x80153C50); else the hand must match 0x4000 (grapple_flags 0x04), then 0xC00 mode 135, else the push.
// - 0x2000, in the corner (grapple_flags 0x100): with 0x08 and grapple_flags 0x05 the plan move 138 / 128 (rear /
//   front) for the special stick (80), 139 / 129 for A + B (0xC000); without 0x08 mode 29.
// - 0x2000, in the open (grapple_flags 0x684 clear, AI flags 0x10): a push along a random d-pad direction
//   (0x80153C60).
// - Otherwise 0x08 (grapple_flags 0x01, 0x04 or 0x10000000, not 0x100): with 0x10 from the front L; from
//   behind plan move 82 (grapple_flags 0x02) / 81 the stick, 83 0xC000. Without 0x10 from behind nothing;
//   from the front plan move 71 (grapple_flags 0x02) / 70 the stick, 72 0xC000.
// - Without 0x08 the hand must match 0x4000, then 0x10: L from the front, 29 from behind; else 29
//   from the front.
s32 ai_lockup_special() {
    Wrestler *self = &g_wrestlers[(mem_u32(A_AI_SELF) - A_WRESTLERS) / 788u];  // the CPU (No Mercy g_ai_self)
    if (self->grapple_flags & grapple_flags::AcrossRopes)
        return 0;
    u32 block = mem_u32(A_AI_BLOCK);  // the CPU's AI block
    if ((mem_u16(block + 0x8C) & 8) && !(self->meter_flags & meter_flags::FinisherMode))
        return 0;
    if (!(mem_u16(block + 0x8A) & 1))  // both in the ring
        return 0;
    u16 targets = mem_u16(block + 0x8C);  // the plan's target bits
    u32 slot = (u32)(s32)self->slot;
    auto step_up = [block]() { mem_w32(block + 0x04, (u32)(mem_s32(block + 0x04) + 1)); };
    auto push = [&](u16 dpad) {  // queue a d-pad direction with button bit 0x0004 and go on
        mem_w16(block + 0x10, (u16)(dpad | btn::CDown));
        step_up();
        return 1;
    };
    auto stick = [&]() {  // queue the special stick
        mem_w8(block + 0x14, 80);
        step_up();
        return 1;
    };
    auto pend_c000 = [&]() {
        mem_w16(block + 0x10, (u16)(btn::A | btn::B));
        step_up();
        return 1;
    };
    auto press_l = [block]() {
        mem_w16(block + 0x0E, btn::L);
        mem_w16(block + 0x0C, btn::L);
        mem_w32(block + 0x04, 3);
        return 1;
    };
    if (targets & 0x1000) {
        u32 grip = self->grapple_flags;
        if (grip & (grapple_flags::Rear | grapple_flags::CornerSlumped))
            return 0;
        if (!(mem_u8(block + 0x88) & 0x10))
            return 0;
        if (targets & 8) {
            if (!(self->meter_flags & meter_flags::FinisherMode))
                return 0;
            s32 side = ai_lockup_dir_move();
            return push(mem_u16(A_SIDE_DPAD + 2u * (u32)side));
        }
        if (targets & 0x4000) {
            if (!(grip & grapple_flags::Strong))
                return 0;
        } else if (grip & grapple_flags::Strong) {
            return 0;
        }
        if (mem_u16(block + 0x8C) & 0xC00) {
            ai_set_mode(ai_mode::Lockup);  // lock-up (No Mercy 120 Lockup); inlined
            return 1;
        }
        s32 side = ai_lockup_dir_move();
        return push(mem_u16(A_SIDE_DPAD + 2u * (u32)side));
    }
    if (targets & 0x2000) {
        u32 grip = self->grapple_flags;
        if (grip & grapple_flags::CornerSlumped) {  // in the corner
            if (!(targets & 8)) {
                ai_set_mode(ai_mode::LockupPressMove);  // lock-up press move (No Mercy 26 LockupPressMove); inlined
                return 1;
            }
            if ((grip & (grapple_flags::FinisherMode | grapple_flags::Strong)) != (grapple_flags::FinisherMode | grapple_flags::Strong))
                return 0;
            s32 plan_move = mem_s32(A_AI_FINISHER + 4u * slot);  // the finish plan's move
            if (grip & grapple_flags::Rear) {
                if (plan_move == 138)
                    return stick();
                if (plan_move == 139)
                    return pend_c000();
                return 0;
            }
            if (plan_move == 128)
                return stick();
            if (plan_move == 129)
                return pend_c000();
            return 0;
        }
        if (grip & (grapple_flags::Strong | grapple_flags::Rear | grapple_flags::AcrossRopes))
            return 0;
        if (!(mem_u8(block + 0x88) & 0x10))
            return 0;
        s32 dir_index = rand_pool_next() % 4;
        return push(mem_u16(A_CORNER_DPAD + 2u * (u32)dir_index));
    }
    if (targets & 8) {
        u32 grip = self->grapple_flags;
        if (grip & grapple_flags::CornerSlumped)
            return 0;
        if (!(grip & (grapple_flags::Strong | grapple_flags::StrongTrait)))
            return 0;
        if (!(grip & grapple_flags::FinisherMode))
            return 0;
        if (targets & 0x10) {
            if (!(grip & grapple_flags::Rear))
                return press_l();
            if ((grip & grapple_flags::FinisherTauntBoost) && mem_s32(A_AI_FINISHER + 4u * slot) == 82)
                return stick();
            s32 plan_move = mem_s32(A_AI_FINISHER + 4u * slot);
            if (plan_move == 81)
                return stick();
            if (plan_move == 83)
                return pend_c000();
            return 0;
        }
        if (grip & grapple_flags::Rear)
            return 0;
        if ((grip & grapple_flags::FinisherTauntBoost) && mem_s32(A_AI_FINISHER + 4u * slot) == 71)
            return stick();
        s32 plan_move = mem_s32(A_AI_FINISHER + 4u * slot);
        if (plan_move == 70)
            return stick();
        if (plan_move == 72)
            return pend_c000();
        return 0;
    }
    if (targets & 0x4000) {
        if (!(self->grapple_flags & grapple_flags::Strong))
            return 0;
    } else if (self->grapple_flags & grapple_flags::Strong) {
        return 0;
    }
    if (mem_u16(block + 0x8C) & 0x10) {
        if (self->grapple_flags & grapple_flags::Rear) {
            ai_set_mode(ai_mode::LockupPressMove);  // inlined
            return 1;
        }
        return press_l();
    }
    if (self->grapple_flags & grapple_flags::Rear)
        return 0;
    ai_set_mode(ai_mode::LockupPressMove);  // inlined
    return 1;
}

// N64 0x80113284: the CPU's lock-up move list (pairs of s16 move, u16 buttons) and its length.
// No Mercy: ai_lockup_move_list (0x80101774). What differs:
// - Adds the situation-37 list first.
// - The front strong test is grapple_flags 0x10000004 (No Mercy 0x04) and the 9-entry test attrs +0x30
//   0x06 (No Mercy +0x34 0x02).
// Cases:
// - With its own situation 37: 0x801531B0 (4).
// - In the corner (grapple_flags 0x100): front 0x80153244 / strong 0x8015324C, rear 0x80153254 / strong
//   0x8015325C (two each).
// - Rear: 0x801531E0 / strong (0x04) 0x80153234 (4).
// - Front: weak 0x801531C0 (8), strong (0x04 or 0x10000000) 0x801531F0 (8) or 0x80153210 (9, with
//   attrs +0x30 0x06).
s32 ai_lockup_move_list(u32 *list) {
    u32 block = mem_u32(A_AI_BLOCK);  // the CPU's AI block
    if (mem_s32(block + 0x24) == 37) {  // its own situation
        *list = 0x801531B0;
        return 4;
    }
    Wrestler *self = &g_wrestlers[(mem_u32(A_AI_SELF) - A_WRESTLERS) / 788u];  // the CPU
    u32 grip = self->grapple_flags;
    if (grip & grapple_flags::CornerSlumped) {  // in the corner
        if (grip & grapple_flags::Rear)
            *list = (grip & grapple_flags::Strong) ? 0x8015325C : 0x80153254;
        else
            *list = (grip & grapple_flags::Strong) ? 0x8015324C : 0x80153244;
        return 2;
    }
    if (grip & grapple_flags::Rear) {  // from behind
        *list = (grip & grapple_flags::Strong) ? 0x80153234 : 0x801531E0;
        return 4;
    }
    if (!(grip & (grapple_flags::Strong | grapple_flags::StrongTrait))) {
        *list = 0x801531C0;
        return 8;
    }
    if (mem_u32(self->attrs + offsetof(WrestlerAttrs, traits)) & 6) {
        *list = 0x80153210;
        return 9;
    }
    *list = 0x801531F0;
    return 8;
}

// N64 0x80113380: in the lock-up, a rope or floor move (1 when it set a mode); not with grapple_flags
// 0x780 or under rules 0x404.
// No Mercy: ai_lockup_ropes (0x8010183C). What differs:
// - The rule masks are 0x404 / 0x100 (No Mercy 0x400 / 0x4000).
// - The ring z limit is 508 (510).
// - The floor branch tests where-class 0x8400 in place of No Mercy's where 0x100 and arena below 10.
// Steps:
// - In the ring (CPU's z within 508): with a legal man in it (role_flags 0x08), the trait chance
//   (0x80153264 by the s8 at 0x80175B68, +150 under rule 0x100; none with the finish plan or the s8
//   at 0x8009C1C0 == 1), else always: mode 113.
// - With where-class 0x8400 and a legal man, z within 528: the chance (0x80153270, halved under
//   0x100) or the finish plan: mode 114.
s32 ai_lockup_ropes() {
    Wrestler *self = &g_wrestlers[(mem_u32(A_AI_SELF) - A_WRESTLERS) / 788u];  // the CPU
    if (self->grapple_flags & (grapple_flags::Rear | grapple_flags::CornerSlumped | grapple_flags::AcrossRopes))
        return 0;
    if (g_match_rules & (match_rules::InRingOnly | match_rules::OverTheTop))
        return 0;
    u32 block = mem_u32(A_AI_BLOCK);  // the CPU's AI block
    Wrestler *o = &g_wrestlers[(mem_u32(A_AI_OPP) - A_WRESTLERS) / 788u];  // its opponent
    u32 slot = (u32)(s32)self->slot;
    if (mem_u16(block + 0x8A) & 1) {  // both in the ring
        if (508.0 < (f64)mem_f32(A_AI_SELF_POINT_Z))  // the CPU's z (its point_120 copy)
            return 0;
        s32 chance = 0;
        if (!(self->role_flags & role_flags::Legal) && !(o->role_flags & role_flags::Legal)) {
            chance = 1000;
        } else if (mem_s8(A_AI_FINISH_PLAN + slot) == 0 && mem_s8(A_TIME_LIMIT) != time_limit::Min5) {  // no finish plan; No Mercy A_TIME_LIMIT
            chance = mem_s16(0x80153264 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38));  // by a trait (No Mercy trait +38)
            if (g_match_rules & match_rules::FallsCountAnywhere)
                chance += 150;
        }
        if (chance_check(chance)) {
            ai_set_mode(ai_mode::LockupDirectionMove);  // lock-up direction move (No Mercy 102); inlined
            return 1;
        }
    }
    if (!(mem_u16(block + 0x8A) & 0x8400))
        return 0;
    if (!(self->role_flags & role_flags::Legal) && !(o->role_flags & role_flags::Legal))
        return 0;
    if (528.0 < (f64)mem_f32(A_AI_SELF_POINT_Z))
        return 0;
    s32 chance;
    if (g_match_rules & match_rules::FallsCountAnywhere)
        chance = mem_s16(0x80153270 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)) / 2;
    else
        chance = mem_s16(0x80153270 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38));
    if (chance_check(chance) || mem_s8(A_AI_FINISH_PLAN + slot) != 0) {
        ai_set_mode(ai_mode::LockupWalkToRing);  // No Mercy 103 LockupWalkToRing; inlined
        return 1;
    }
    return 0;
}

// N64 0x8011361C: for a corner finisher from the lock-up: in the ring with attrs +0x34 0x1000000
// and move 105's animation (0x80090782 + 1096 x slot) of style 4125 (the s16 table at
// 0x8016D0B0), the first ring corner 230-280 away (AI +0x74) whose direction (0x80153C40) is
// within 170 of the CPU's facing; -1 for none.
// No Mercy: ai_lockup_finisher (0x80101A94). The trait is attrs +0x34 (No Mercy +0x38), the style
// test value 12403 - 8278 (No Mercy 16764 - 13090), the corner distances at AI +0x74 (+0x6C); the
// animation is move 105's in both (0x80090782 is g_move_anims 0x800906B0 + 2 x 105).
s32 ai_lockup_finisher() {
    u32 block = mem_u32(A_AI_BLOCK);  // the CPU's AI block
    if (!(mem_u16(block + 0x8A) & 1))
        return -1;
    Wrestler *self = &g_wrestlers[(mem_u32(A_AI_SELF) - A_WRESTLERS) / 788u];  // the CPU
    if (!(mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x1000000))
        return -1;
    s16 anim = mem_s16(0x80090782 + 1096u * (u32)(s32)self->slot);
    if (mem_s16(A_STYLE_ANIMS + 2u * (u32)(s32)anim) + 8278 != 12403)
        return -1;
    for (s32 i = 0; i < 4; i++) {
        f64 corner_dist = (f64)mem_f32(mem_u32(A_AI_BLOCK) + 0x74 + 4u * (u32)i);  // distance to ring corner i
        if (!(230.0 < corner_dist))
            continue;
        if (!(corner_dist < 280.0))
            continue;
        Wrestler *self_reread = &g_wrestlers[(mem_u32(A_AI_SELF) - A_WRESTLERS) / 788u];
        if (abs_i(angle_diff(mem_s32(A_CORNER_IN_ANGLES + 4u * (u32)i), self_reread->facing)) < 170)
            return i;
    }
    return -1;
}

// N64 0x80113764: a ring side 0-3 to push the opponent toward (an index into the d-pad table
// 0x80153C50), from the three sides by the CPU's facing (0x8015327C, s8 x 3 per dir8).
// No Mercy: ai_lockup_dir_move (0x80101BDC). What differs:
// - The side distance is inlined.
// - For a third side of -1 the third distance is the caller's f24 (No Mercy: ai_side_distance(-1) =
//   230), see below.
// Picks, in order:
// - The first when it is the farthest and no other wrestler stands that way.
// - Else the second when it beats the third's distance (0 unless the third is -1) and is clear.
// - Else the third, else random.
s32 ai_lockup_dir_move() {
    s32 other[2];
    ai_others_dirs(other);  // the directions to the other wrestlers (No Mercy ai_others_dirs)
    Wrestler *self = &g_wrestlers[(mem_u32(A_AI_SELF) - A_WRESTLERS) / 788u];  // the CPU
    u32 row = 0x8015327C + 3u * (u32)angle_dir8(self->facing);
    s32 first = mem_s8(row), second = mem_s8(row + 1), third = mem_s8(row + 2);
    f32 first_dist, second_dist;
    switch (first) {  // inlined ai_side_distance
    case 0: first_dist = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT_Z)); break;
    case 1: first_dist = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT)); break;
    case 2: first_dist = (f32)((f64)mem_f32(A_AI_SELF_POINT_Z) + 230.0); break;
    case 3: first_dist = (f32)((f64)mem_f32(A_AI_SELF_POINT) + 230.0); break;
    default:
        // ? the original leaves f20 as the caller left it (for a table entry outside 0-3).
        first_dist = 230.0f;
        break;
    }
    switch (second) {
    case 0: second_dist = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT_Z)); break;
    case 1: second_dist = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT)); break;
    case 2: second_dist = (f32)((f64)mem_f32(A_AI_SELF_POINT_Z) + 230.0); break;
    case 3: second_dist = (f32)((f64)mem_f32(A_AI_SELF_POINT) + 230.0); break;
    default:
        // ? the original leaves f22 as the caller left it (for a table entry outside 0-3).
        second_dist = 230.0f;
        break;
    }
    f32 third_dist = 0.0f;
    if (third == -1)
        third_dist = 230.0f;  // ? the original takes f24, which this function never sets (the caller's value);
                              // 230 is No Mercy's ai_side_distance(-1). Unknown here.
    if (second_dist < first_dist && third_dist < first_dist && other[0] != 2 * first && other[1] != 2 * first)
        return first;
    if (third_dist < second_dist && other[0] != 2 * second && other[1] != 2 * second)
        return second;
    if (third != -1)
        return third;
    return rand_pool_next() % 4;
}

// N64 0x801139AC: a free direction for the lock-up push: the first of the three by the CPU's
// facing (0x80153294, s8 x 3 per dir8) not -1 and not toward another wrestler (ai_others_dirs),
// else a random even one.
// No Mercy: ai_lockup_free_dir (0x80101E44). No difference found beyond the addresses.
s32 ai_lockup_free_dir() {
    Wrestler *self = &g_wrestlers[(mem_u32(A_AI_SELF) - A_WRESTLERS) / 788u];  // the CPU
    s32 facing_dir = (s8)angle_dir8(self->facing);
    s32 other[2];
    ai_others_dirs(other);
    u32 row = 0x80153294 + 3u * (u32)facing_dir;
    for (s32 i = 0; i < 3; i++) {
        s32 dir = mem_s8(row + (u32)i);
        if (dir != -1 && dir != other[0] && dir != other[1])
            return dir;
    }
    return 2 * (rand_pool_next() % 4);
}

// N64 0x80113E78: a 15% roll when the CPU is well ahead (ai_advantage(1) above 80) and neither
// wrestler is in finisher mode (meter_flags 0x04). (Callers' arguments, if any, are ignored.)
// No Mercy: ai_chance_by_advantage (0x801022F0). No difference found.
s32 ai_chance_by_advantage() {
    if (!(80 < ai_advantage(1)))
        return 0;
    Wrestler *self = &g_wrestlers[(mem_u32(A_AI_SELF) - A_WRESTLERS) / 788u];  // the CPU
    if (self->meter_flags & meter_flags::FinisherMode)
        return 0;
    Wrestler *o = &g_wrestlers[(mem_u32(A_AI_OPP) - A_WRESTLERS) / 788u];  // its opponent
    if (o->meter_flags & meter_flags::FinisherMode)
        return 0;
    return chance_check(150) ? 1 : 0;
}

// N64 0x80113EE8: how far ahead the CPU is: (200 / 300 for kind 1 / 2, + its perceived spirit / 2,
// - the opponent's perceived spirit / 4 and health) / 2.
// No Mercy: ai_advantage (0x80102360). No base for kind 0: No Mercy starts from 100, this game leaves
// the base register (a2) unset unless kind is 1 or 2. Its only caller (ai_chance_by_advantage) passes 1.
s32 ai_advantage(s32 kind) {
    s32 base;
    if (kind == 1)
        base = 200;
    else if (kind == 2)
        base = 300;
    else
        VP_UNDECOMPILED("kind not 1 / 2: the base is whatever the caller left in a2");  // ? the original reads an unset a2
    s32 score = base + mem_s16(blk(0x3E)) / 2;                               // its spirit, perceived
    return (score - (mem_s16(blk(0x4E)) / 4 + mem_s16(blk(0x4C)))) / 2;      // the opponent's spirit, health
}

// N64 0x801145F8: mode 33, being whipped (own situation 3): a roll on skill x the struggle rate,
// then 90%: B or A 50 / 50 (the reversal); when the whip is over, running (2) with place_action_flags 0x08
// modes 120 / 121 50 / 50, else mode 0.
// No Mercy: ai_mode_30_whip_reverse (0x8010257C). The run check reads place_action_flags 0x08 (No Mercy
// location 0x01); the run modes are 120 / 121 (No Mercy 107 / 108). ai_set_mode is inlined here.
void ai_mode_33_whip_reverse() {
    f32 rate = ai_struggle_rate(g_ai_blk);
    if (chance_check((s32)((f32)mem_s32(blk(0x20)) * rate)) && chance_check(900))  // skill
        mem_w16(blk(0x0E), chance_check(500) ? btn::B : btn::A);                    // pressed: B / A
    s32 own_situation = mem_s32(blk(0x24));  // its own situation
    if (own_situation == 3)
        return;
    s32 next = ai_mode::Think;
    if (own_situation == 2 && (g_ai_self->place_action_flags & place_action_flags::InRing))
        next = chance_check(500) ? ai_mode::RunWithMoveVariant3 : ai_mode::RunWithMoveVariant4;
    ai_set_mode(next);
}

// N64 0x80114758: mode 34, held on the mat.
// No Mercy: ai_mode_31_ground_hold (0x80102660). What differs:
// - Held situations differ (No Mercy 7, 15, 20, 38, 40, 59, 60, and 61 with its cage checks; here 7,
//   15, 21, 43, 45, no cage case).
// - The g_match_rules 0x10000 hand-over to ai_ground_hold_struggle_points and the 0xC03F press are new.
// - The mash roll (ai_mash_roll there) and ai_set_mode are inlined.
// - The losing-CPU test reads role_flags 0x04 (No Mercy 0x08).
// Steps:
// - Step 0, in the ground hold (76): the d-pad away from the holder along its ring zone's axis (zones
//   0 / 2: right if the opponent's point is to the left, else left; 1 / 3: up / down).
// - Step 1 while held (own situations 7, 15, 21, 43, 45): in 76 it crawls when the holder is against
//   the ropes of the CPU's zone (wall_dirs, 0x80153C50 by zone); under g_match_rules 0x10000 with 0x800B5D15 set and
//   0x800A4048 in 1-3 it hands over to ai_ground_hold_struggle_points.
// - Else it mashes A+B+L+R on skill x the struggle rate (1000 for a losing CPU),
//   A+B+L+R+C-buttons under g_match_rules 0x10000.
// - Any other situation: mode 0.
void ai_mode_34_ground_hold() {
    Wrestler *self = g_ai_self;
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        if (self->state == state::GroundHoldDefender) {
            s16 zone = mem_s16(blk(0x42));  // its own ring zone
            // 0x8016C190 / 0x80175B40: the self / opponent point_120 copies (No Mercy's A_AI_SELF_POINT /
            // A_AI_OPP_POINT, by the same comparison there).
            if (zone == 0 || zone == 2)
                mem_w16(blk(0x10), mem_f32(A_AI_OPP_POINT) < mem_f32(A_AI_SELF_POINT) ? btn::DRight : btn::DLeft);
            else if (zone == 1 || zone == 3)
                mem_w16(blk(0x10), mem_f32(A_AI_OPP_POINT_Z) < mem_f32(A_AI_SELF_POINT_Z) ? btn::DUp : btn::DDown);
        }
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    switch (mem_s32(blk(0x24))) {  // its own situation
    case 7: case 15: case 21: case 43: case 45:
        break;
    default:
        ai_set_mode(ai_mode::Think);
        return;
    }
    if (self->state == state::GroundHoldDefender) {
        if ((u32)mem_u16(A_SIDE_DPAD + 2u * (u32)mem_s16(blk(0x42))) & (u32)g_ai_opp->wall_dirs)
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
        if (g_match_rules & match_rules::PointRule) {
            if (mem_s8(A_POINT_RULE_SETTING) != point_rule::Off) {
                s32 rope_break_option = mem_s8(A_ROPE_BREAK_OPTION);
                if (rope_break_option < rope_break_rule::FreeWithMessage && rope_break_option > rope_break_rule::Off) {
                    ai_ground_hold_struggle_points(rope_break_option);
                    return;
                }
            }
        }
    }
    f32 rate = ai_struggle_rate(g_ai_blk);
    s32 chance = (s32)((f32)mem_s32(blk(0x20)) * rate);
    s32 level = mem_s32(blk(0x1C));
    if (level < 7 && level >= cpu_level::AiHard && (g_ai_opp->role_flags & role_flags::CpuControlled) &&
        mem_s16(blk(0x4C)) - mem_s16(blk(0x3C)) >= 41)  // the opponent 41+ healthier
        chance = 1000;
    if (chance_check(chance)) {
        mem_w16(blk(0x0E), (u16)(btn::A | btn::B | btn::L | btn::R));
        if (g_match_rules & match_rules::PointRule)
            mem_w16(blk(0x0E), (u16)(btn::A | btn::B | btn::L | btn::R | btn::CButtons));
    }
}

// N64 0x80116C50: against an opponent starting a grapple (state 83), after a skill roll, the frames
// before its grab lands (anim_player +8 less anim_frame less 1, at least 0); else 0.
// No Mercy: ai_evade_timer (0x801043B4). No difference found beyond the state number.
s32 ai_evade_timer() {
    const Wrestler *o = g_ai_opp;
    if (o->state != state::GrappleAttempt || !chance_check(mem_s32(blk(0x20))))
        return 0;
    s32 frames = (s32)o->anim_player[8] - o->anim_frame - 1;
    return frames < 0 ? 0 : frames;
}

// N64 0x80117634: against a strike (opponent situation 8) or 26 / 27, after a skill roll, the frames
// until the opponent's move reaches its active window (anim_player +8 less anim_frame, at least 0);
// else 0.
// No Mercy: ai_block_timer (0x80104B2C). The dive situations are 26 / 27 (No Mercy 25 / 26).
s32 ai_block_timer() {
    s32 opp_situation = mem_s32(blk(0x48));  // the opponent's situation
    if (opp_situation != 8 && (opp_situation < 26 || opp_situation >= 28))
        return 0;
    if (!chance_check(mem_s32(blk(0x20))))
        return 0;
    s32 frames = (s32)g_ai_opp->anim_player[8] - g_ai_opp->anim_frame;
    return frames < 0 ? 0 : frames;
}

// N64 0x801176C0: mode 58, walking up to a downed opponent.
// No Mercy: ai_mode_48_approach_downed (0x80104BB8). What differs:
// - ai_dir8_to_target is inlined (dir8_to and the button table 0x80153C90).
// - The body is built by lying_body_axis with a third argument 0 (No Mercy lying_body_axis, two).
// - The reach compare is f32 (No Mercy's code compares in f64, the same result).
// - ai_set_mode is inlined.
// Steps:
// - Step 0: the direction to it.
// - Step 1: held until within reach (its lying body's distance + 75 when it is down, 15; else 120),
//   or the opponent's state changes, or the CPU stops standing: then mode 0 (each check sets it
//   again).
void ai_mode_58_approach_downed() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};  // its point_120 copy
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};  // the opponent's
        s32 dir = dir8_to(&self_point, &opp_point);
        mem_w16(blk(0x10), mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir));  // pending: that direction's d-pad bits
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    f32 reach = 120.0f;
    if (mem_s32(blk(0x48)) == 15) {  // the opponent is down
        Body body;
        lying_body_axis(g_ai_opp, &body, 0);
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
        reach = (f32)((f64)body_radius_toward(&body, &self_point) + 75.0);
    }
    if (mem_f32(blk(0x68)) < reach)  // the distance to the opponent
        ai_set_mode(ai_mode::Think);
    if (mem_s16(blk(0x56)) != g_ai_opp->state)
        ai_set_mode(ai_mode::Think);
    if (g_ai_self->state != state::Standing)
        ai_set_mode(ai_mode::Think);
    mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
}

// N64 0x80117E10: mode 63, struggling while dazed, knocked back or off balance (own situation
// 16-18).
// No Mercy: ai_mode_53_react_dazed (0x80105134). What differs:
// - role_flags 0x04 (No Mercy 0x08).
// - The dive situations are 26 / 27 (No Mercy 25 / 26).
// - The where-class is at +0x8A with mask 0x7BFE (No Mercy +0x82, 0xE0FE).
// - ai_set_mode is inlined.
// Steps:
// - A roll on skill x the struggle rate (x 1.2 at levels 5-6 against a role_flags 0x04 opponent 41+
//   healthier).
// - Then a skill x 1.15 roll picks the button by what the opponent does: grappling (11) A or L
//   50 / 50, striking (8) or 26 / 27 R, else B; failing that B.
// - The button is pressed and held unless its where-class (AI block +0x8A) has a 0x7BFE bit and its
//   time down (16: escape) or animation (17 / 18) is under 3 frames.
// - Any other own situation ends the mode, but only on a frame where the first roll passed.
void ai_mode_63_react_dazed() {
    f32 rate = ai_struggle_rate(g_ai_blk);
    s32 level = mem_s32(blk(0x1C));
    if (level < 7 && level >= cpu_level::AiHard && (g_ai_opp->role_flags & role_flags::CpuControlled) &&
        mem_s16(blk(0x4C)) - mem_s16(blk(0x3C)) >= 41)
        rate = (f32)((f64)rate * 1.2);
    if (!chance_check((s32)((f32)mem_s32(blk(0x20)) * rate)))
        return;
    u16 button = btn::B;
    if (chance_check((s32)((f64)mem_s32(blk(0x20)) * 1.15))) {
        s32 opp_situation = mem_s32(blk(0x48));
        if (opp_situation == 11)
            button = chance_check(500) ? btn::A : btn::L;
        else if (opp_situation == 8 || opp_situation == 26 || opp_situation == 27)
            button = btn::R;
    }
    mem_w16(blk(0x10), button);  // pending
    s32 own_situation = mem_s32(blk(0x24));
    if (own_situation < 16 || own_situation >= 19) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    if (mem_u16(blk(0x8A)) & 0x7BFE) {
        s32 frames_left = (own_situation == 16) ? g_ai_self->escape : g_ai_self->anim_frames_left;
        if (frames_left < 3)
            return;
    }
    mem_w16(blk(0x0E), mem_u16(blk(0x10)));  // pressed
    mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held
}

// N64 0x80118A88: mode 69, a strike at a runner coming at the CPU (from ai_meet_runner_mode, move 205).
// No Mercy: ai_mode_59_strike_facing (0x80105AD0). The list block pointer is at +0x94 (No Mercy
// +0x8C); ai_set_mode is inlined.
// Steps:
// - Step 0, standing (own situation 1): when the facings differ by more than 90 degrees and the
//   opponent is within the reach of the CPU's list block (AI block +0x94: +0x50 plus +0x54 x 10)
//   holds B (step 1); the opponent no longer in situation 2 / 3 ends it.
// - Step 1 lasts while its strike (8) does.
void ai_mode_69_strike_facing() {
    s32 step = mem_s32(blk(0x04));
    if (step != 0) {
        if (step == 1 && mem_s32(blk(0x24)) != 8)
            ai_set_mode(ai_mode::Think);
        return;
    }
    if (mem_s32(blk(0x24)) != 1) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    if (abs_i(angle_diff(g_ai_self->facing, g_ai_opp->facing)) >= 1025) {
        u32 lists = mem_u32(blk(0x94));
        f32 reach = (f32)((f64)mem_f32(lists + 0x50) + (f64)mem_s16(lists + 0x54) * 10.0);
        if (mem_f32(blk(0x60)) < reach) {  // the distance, perceived
            mem_w16(blk(0x0C), btn::B);
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        }
    }
    if ((u32)(mem_s32(blk(0x48)) - 2) >= 2)
        ai_set_mode(ai_mode::Think);
}

// N64 0x80118FC8: on the apron, a roll of skill + spirit: at a striking opponent (8) mode 56 or 57
// by the trait at 0x80175140, at a grappling one (11) mode 24 or 52 by the trait at 0x80175B69
// (chances from the s16 table 0x80153358). 1 when a mode was set.
// No Mercy: ai_apron_react (0x80105F14). Modes 56 / 57 and 24 / 52 (No Mercy 46 / 47 and 21 / 42);
// the opponent's situation is read straight from the block (No Mercy through ai_sit_opp, the same);
// ai_set_mode is inlined.
s32 ai_apron_react() {
    if (!chance_check(mem_s32(blk(0x20)) + mem_s16(blk(0x3E))))  // skill + spirit
        return 0;
    s32 opp_situation = mem_s32(blk(0x48));
    if (opp_situation == 8)
        // 0x80175140: trait byte (No Mercy's 35, 0x8016B590)
        ai_set_mode(chance_check(mem_s16(0x80153358 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35))) ? ai_mode::BlockDive : ai_mode::HoldBlock);
    else if (opp_situation == 11)
        // 0x80175B69: trait byte (No Mercy's 36, 0x8016B9E1)
        ai_set_mode(chance_check(mem_s16(0x80153358 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_36))) ? ai_mode::GrappleEvade : ai_mode::PressLButton);
    else
        return 0;
    return 1;
}

// N64 0x8011A170: 1 when no other wrestler at ring corner `dir` blocks a run there: not in the corner
// slump's early steps (state 24, before step 5), not in state 10 or 28, not flagged (frame_flags
// 0x08), not running (3) with run_flags 0x08.
// No Mercy: ai_corner_is_free (0x80106C7C). No difference found beyond offsets and numbers (the
// records come through the pointer at 0x80175A74, No Mercy's A_AI_WRESTLERS).
s32 ai_corner_is_free(s32 dir) {
    for (s32 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (other->roster_id == -1 || other->slot == g_ai_self->slot || other->dir != dir)  // +0x18: roster id?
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

// N64 0x8011A23C: AI mode 77, a move from the apron or the raised place at an opponent in the ring.
// No Mercy: ai_mode_67_vs_carried (0x80106D44). What differs:
// - Place masks place_action_flags 0x58 / 0x50 / 0x08 for No Mercy's location 3 / 2 / 1.
// - The tag path tests partner_hold_flags 0x02 (No Mercy 0x80).
// - The apron steps go to step 2 when place_action_flags 0x40 (No Mercy always step 3).
// - Step 1 holds on situation 47 (No Mercy 42), does nothing on 54 (No Mercy 49) and goes to mode 132
//   on 4.
// - Step 3 also lets situations 64 / 65 through, thinks with rule 0x10000 and the opponent in state
//   49, and on the opponent in state 139 writes its state_step = 2 and steps on (No Mercy only steps
//   on when the opponent is in 130 step 2).
// - Step 5 waits for situation 27 (No Mercy 26); ai_set_mode is inlined.
// Steps:
// - From in the ring (place_action_flags 0x08; on the floor it ends at once): out on to the apron (the opponent zone's
//   d-pad with C-down and C-up).
// - On the apron (place_action_flags 0x50; AI flags 0x20 only with its partner held, partner_hold_flags 0x02, itself
//   allowed into the ring, and the partner or its opponent under 128 health, at 20%):
//   to step 2 (place_action_flags 0x40: holds d-pad 0x400 until at that edge) or 3.
// - Step 3 walks the apron until straight across (within 341), then once the opponent is clear
//   (place_action_flags 0x05) A; an opponent in state 139 is put into its step 2.
// - Steps 4 / 5: A with the d-pad into the ring from its zone (0x80153C58), then wait for situation 27.
void ai_mode_77_vs_carried() {
    u32 block = mem_u32(A_AI_BLOCK);  // the CPU's AI block (No Mercy's 0x8015A6F0)
    Wrestler *self = &g_wrestlers[(mem_u32(A_AI_SELF) - A_WRESTLERS) / 788u];  // the CPU (No Mercy's A_AI_SELF)
    Wrestler *o = &g_wrestlers[(mem_u32(A_AI_OPP) - A_WRESTLERS) / 788u];  // its opponent (No Mercy's A_AI_OPP)
    switch (mem_s32(block + 0x04)) {  // the mode's step
    case 0: {
        if (g_match_rules & match_rules::OverTheTop) {
            ai_set_mode(ai_mode::Think);  // inlined in the asm
            return;
        }
        u16 place = self->place_action_flags;
        if (!(place & (place_action_flags::InRing | place_action_flags::OnApron | place_action_flags::RaisedPlace))) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (!(place & (place_action_flags::OnApron | place_action_flags::RaisedPlace))) {
            // In the ring: out by the opponent zone's d-pad (0x80153C50, No Mercy's 0x8014D218), C-down + C-up.
            u16 pad = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(block + 0x54)) | (btn::CUp | btn::CDown);
            mem_w32(block + 0x04, (u32)(mem_s32(block + 0x04) + 1));
            mem_w16(block + 0x10, pad);  // pending buttons
            mem_w16(block + 0x0C, pad);  // held
            return;
        }
        if (!(mem_u8(block + 0x88) & 0x20)) {  // AI flags 0x20: an illegal man in tag (No Mercy's +0x80)
            mem_w32(block + 0x04, (place & place_action_flags::RaisedPlace) ? 2 : 3);
            return;
        }
        if (!(self->partner_hold_flags & hold_flags::Held))
            return;
        if (!illegal_man_may_be_in_ring(self->slot))
            return;
        const Wrestler *partner = &g_wrestlers[(mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 788u];   // its partner (No Mercy's A_AI_PARTNER)
        const Wrestler *partner_opp = &g_wrestlers[(mem_u32(A_AI_PARTNER_OPP) - A_WRESTLERS) / 788u];  // the partner's opponent (No Mercy's A_AI_PARTNER_OPP)
        if (partner->health >= 128 && partner_opp->health >= 128)
            return;
        if (!chance_check(200))
            return;
        mem_w32(block + 0x04, (self->place_action_flags & place_action_flags::RaisedPlace) ? 2 : 3);
        return;
    }
    case 1: {
        s32 own_situation = mem_s32(block + 0x24);  // its own situation
        if (own_situation == 4) {
            ai_set_mode(ai_mode::StopRun);  // where No Mercy goes to StopRun (inlined in the asm)
        } else if (own_situation < 5) {
            if (own_situation == 1) {
                if (self->place_action_flags & (place_action_flags::OnApron | place_action_flags::RaisedPlace))
                    mem_w32(block + 0x04, 3);
                else
                    ai_set_mode(ai_mode::Think);
            } else if (own_situation == 2) {
                mem_w16(block + 0x0C, mem_u16(block + 0x10));  // hold the pending buttons
            } else {
                ai_set_mode(ai_mode::Think);
            }
        } else if (own_situation == 47) {
            mem_w16(block + 0x0C, mem_u16(block + 0x10));
        } else if (own_situation != 54) {
            ai_set_mode(ai_mode::Think);
        }
        return;
    }
    case 2:
        if (mem_s32(block + 0x24) != 1) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (self->wall_dirs & btn::DDown)
            mem_w32(block + 0x04, 3);
        else
            mem_w16(block + 0x0C, btn::DDown);
        return;
    case 3: {
        s32 own_situation = mem_s32(block + 0x24);
        if (own_situation != 1 && !(own_situation > 0 && own_situation < 66 && own_situation >= 64)) {  // 1, 64 or 65
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (!(self->place_action_flags & (place_action_flags::OnApron | place_action_flags::RaisedPlace)) || !(o->place_action_flags & place_action_flags::InRing)) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if ((g_match_rules & match_rules::PointRule) && o->state == state::TechnicalKnockoutStagger) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        // The CPU's copy of its point_120 (0x8016C190) and its opponent's (0x80175B40).
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
        Vec4 relative;  // x dx, y the distance, z dz, w the angle (an s32)
        line_xz(&self_point, &opp_point, &relative);
        s32 angle;
        std::memcpy(&angle, &relative.w, 4);
        s32 zone = mem_s16(block + 0x42);  // its own ring zone
        if (abs_i(angle_diff(angle, mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)zone))) < 341) {  // angle_diff to the zone's straight-across
            if (!(o->place_action_flags & (place_action_flags::Busy | place_action_flags::Aerial)))
                mem_w32(block + 0x04, (u32)(mem_s32(block + 0x04) + 1));
            if (o->state == state::CarryDefender) {
                // ? the opponent's state_step is written here, not tested (No Mercy tests o->state_step == 2)
                o->state_step = 2;
                mem_w32(block + 0x04, (u32)(mem_s32(block + 0x04) + 1));
            }
            return;
        }
        if (mem_u16(block + 0x42) & 1)
            mem_w16(block + 0x0C, (mem_f32(A_AI_OPP_POINT_Z) < mem_f32(A_AI_SELF_POINT_Z)) ? btn::DDown : btn::DUp);
        else
            mem_w16(block + 0x0C, (mem_f32(A_AI_OPP_POINT) < mem_f32(A_AI_SELF_POINT)) ? btn::DLeft : btn::DRight);
        return;
    }
    case 4: {
        u16 pad = mem_u16(A_SIDE_IN_DPAD + 2u * (u32)(s32)mem_s16(block + 0x42));  // No Mercy's 0x8014D220
        mem_w16(block + 0x0E, btn::A);  // press A
        mem_w32(block + 0x04, (u32)(mem_s32(block + 0x04) + 1));
        mem_w16(block + 0x0C, pad);
        return;
    }
    case 5:
        if (mem_s32(block + 0x24) != 27)
            ai_set_mode(ai_mode::Think);
        return;
    default:
        return;
    }
}

// N64 0x8011ACB8: how hard the CPU mashes out of a struggle: 0.75 at perceived health under 65, 0.65
// under 129, 0.55 above, plus (spirit x 16 / 100 - 8) x 0.01. `block` is an AI block (its health at
// +0x3C); the spirit is the current CPU's (+0x3E).
// No Mercy: ai_struggle_rate (0x80107584). No difference found.
f32 ai_struggle_rate(u32 block) {
    s16 health = mem_s16(block + 0x3C);
    f32 base = (health >= 129) ? 0.55f : ((health < 65) ? 0.75f : 0.65f);
    s32 spirit_bonus = 16 * (s32)mem_s16(mem_u32(A_AI_BLOCK) + 0x3E) / 100 - 8;
    return (f32)((f64)base + (f64)spirit_bonus * 0.01);
}

// N64 0x8011BC18: AI mode 96, circling the opponent then (rarely) blocking.
// No Mercy: ai_mode_86_circle_then_block (0x80108238). The apron test is place_action_flags 0x10 (No Mercy's
// location 2); ai_set_mode is inlined.
// Steps:
// - Step 0 takes the d-pad a quarter turn round the opponent's facing, either way (chance 500).
// - Step 1 holds it while standing; near (perceived distance under 120) off the apron a skill roll
//   (skill x 0.2) then chance_check of that 0/1 result goes to mode 57, so almost never.
// - Not standing, or the opponent's state changed: think.
void ai_mode_96_circle_then_block() {
    u32 block = mem_u32(A_AI_BLOCK);  // the CPU's AI block
    Wrestler *o = &g_wrestlers[(mem_u32(A_AI_OPP) - A_WRESTLERS) / 788u];  // its opponent
    s32 step = mem_s32(block + 0x04);
    if (step == 0) {
        s32 dir = angle_dir8(o->facing);
        dir = chance_check(500) ? dir + 2 : dir - 2;
        mem_w16(block + 0x10, mem_u16(A_DIR8_BUTTONS + 2u * (u32)(dir & 7)));  // the direction's d-pad (No Mercy's dir8_buttons)
        mem_w32(block + 0x04, (u32)(mem_s32(block + 0x04) + 1));
        return;
    }
    if (step != 1)
        return;
    const Wrestler *self = &g_wrestlers[(mem_u32(A_AI_SELF) - A_WRESTLERS) / 788u];  // the CPU
    if (self->state != state::Standing) {
        ai_set_mode(ai_mode::Think);  // inlined in the asm
    } else {
        if (!(self->place_action_flags & place_action_flags::OnApron) && (f64)mem_f32(block + 0x60) < 120.0) {  // perceived distance
            s32 skill_roll = chance_check((s32)((f64)mem_s32(block + 0x20) * 0.2));  // skill
            if (chance_check(skill_roll)) {
                ai_set_mode(ai_mode::BlockDive);  // No Mercy's BlockDive by the table alignment (inlined in the asm)
                return;
            }
        }
        mem_w16(block + 0x0C, mem_u16(block + 0x10));  // hold the pending buttons
    }
    if (mem_s16(block + 0x56) != o->state)  // the opponent's state when the mode was set
        ai_set_mode(ai_mode::Think);
}

// N64 0x8011C824: how long to wait before running at a runner headed for the ring side: its frames to
// that side past 100 (+18), plus its frames to come back over 460 less the reach (lists +0x68) and 30,
// less the walk time and the list's +0x6C. The side is the CPU's direction to the opponent / 2, its
// distance 230 -/+ the opponent point's z / x.
// No Mercy: ai_run_time (0x80108A34). What differs:
// - The side distance is inlined here (No Mercy calls ai_side_distance) and a side out of 0-3 leaves
//   the distance unset (No Mercy 230).
// - The lists pointer is at AI block +0x94 (No Mercy +0x8C).
// - walk_speed is called (opponent, 0, 2) where No Mercy passes (opponent, 8).
s32 ai_run_time(s32 walk_frames) {
    u32 block = mem_u32(A_AI_BLOCK);  // the CPU's AI block
    u32 lists = mem_u32(block + 0x94);  // the slot's list block (No Mercy's AI_LISTS)
    s32 lead = walk_frames + mem_s16(lists + 0x6C);
    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};  // the CPU's point copy
    Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};  // the opponent's
    s32 side = dir8_to(&self_point, &opp_point) / 2;  // dir8_to
    f32 side_dist;
    switch (side) {
    case 0: side_dist = (f32)(230.0 - (f64)mem_f32(A_AI_OPP_POINT_Z)); break;
    case 1: side_dist = (f32)(230.0 - (f64)mem_f32(A_AI_OPP_POINT)); break;
    case 2: side_dist = (f32)((f64)mem_f32(A_AI_OPP_POINT_Z) + 230.0); break;
    case 3: side_dist = (f32)((f64)mem_f32(A_AI_OPP_POINT) + 230.0); break;
    default:
        // ? the asm leaves f20 (the distance) holding the caller's value; dir8_to returns 0-7, so
        // the side is always 0-3 and this is not reached.
        VP_UNDECOMPILED("side out of 0-3: the distance is the caller's f20");
    }
    Wrestler *o = &g_wrestlers[(mem_u32(A_AI_OPP) - A_WRESTLERS) / 788u];  // its opponent
    f32 speed = walk_speed(o, 0, 2);
    f64 out_frames = ((f64)side_dist - 100.0) / (f64)speed;
    f32 reach = (f32)((f64)mem_f32(lists + 0x68) + 30.0);
    f32 back_frames = (f32)(460.0 - (f64)reach) / speed;
    return (s32)((f32)((s32)out_frames + 18) + back_frames) - lead;
}

// N64 0x8011C9A4: AI mode 102, the aerial off the ropes (move 269) at a downed opponent (situation 15).
// No Mercy: ai_mode_91_walk_to (0x80108B38). What differs:
// - Step 1 holds on situation 47 (No Mercy 42) and on stepping to 2 stores AI block +0x68 (the
//   distance) into 0x8015DA40 (No Mercy stores nothing).
// - The reach to the lying body is at +0x84 (No Mercy +0x7C).
// - The line-up is inlined (dir8_to into the 0x80153C90 d-pad table, No Mercy ai_dir8_to_target).
// - Steps 2 / 3 test situation 28 (No Mercy 27); step 2 also thinks with rule 0x10000 and the
//   opponent in state 49.
// - ai_set_mode is inlined.
// Steps:
// - Walks to the ropes on the opponent's side (its zone's d-pad).
// - At the ropes (wall_dirs matching) notes the distance at 0x8015DA40 and steps on; before that C-down once
//   within reach of its body (+0x84) and lined up: the leap over it (situation 47).
// - At the ropes (step 2): A with the d-pad toward them once the opponent is within 341 of straight inward,
//   else along the ropes to line up; A anyway on the 16th frame of that with wall_dirs set.
// - Step 3 waits for situation 28.
void ai_mode_102_walk_to() {
    u32 block = mem_u32(A_AI_BLOCK);  // the CPU's AI block
    switch (mem_s32(block + 0x04)) {
    case 0: {
        u16 pad = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(block + 0x54));  // the opponent zone's d-pad
        mem_w32(block + 0x18, 0);  // the mode's own timer
        mem_w32(block + 0x04, 1);  // step + 1
        mem_w16(block + 0x10, pad);
        mem_w16(block + 0x0C, pad);
        return;
    }
    case 1: {
        if (mem_s32(block + 0x48) != 15) {  // the opponent's situation
            ai_set_mode(ai_mode::Think);  // inlined in the asm
            return;
        }
        s32 own_situation = mem_s32(block + 0x24);
        if (own_situation == 47) {
            mem_w16(block + 0x0C, mem_u16(block + 0x10));
            return;
        }
        if (own_situation != 1) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        const Wrestler *self = &g_wrestlers[(mem_u32(A_AI_SELF) - A_WRESTLERS) / 788u];  // the CPU
        s32 held = self->wall_dirs;
        if (held != 0) {
            if (!(held & mem_u16(block + 0x10))) {
                ai_set_mode(ai_mode::Think);
                return;
            }
            mem_wf32(0x8015DA40, mem_f32(block + 0x68));  // the distance to the opponent
            mem_w32(block + 0x04, (u32)(mem_s32(block + 0x04) + 1));
            return;
        }
        if (mem_f32(block + 0x68) < mem_f32(block + 0x84)) {
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
            Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
            s32 dir = dir8_to(&self_point, &opp_point);  // dir8_to
            if (mem_u16(block + 0x10) == mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir)) {
                mem_w16(block + 0x0E, btn::CDown);  // press C-down
                mem_w16(block + 0x0C, mem_u16(block + 0x10) | btn::CDown);
                return;
            }
        }
        mem_w16(block + 0x0C, mem_u16(block + 0x10));
        return;
    }
    case 2: {
        s32 own_situation = mem_s32(block + 0x24);
        if (own_situation == 28) {
            mem_w32(block + 0x04, 3);
            return;
        }
        if (own_situation != 1 || mem_s32(block + 0x48) != 15) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        const Wrestler *o = &g_wrestlers[(mem_u32(A_AI_OPP) - A_WRESTLERS) / 788u];  // its opponent
        if ((g_match_rules & match_rules::PointRule) && o->state == state::TechnicalKnockoutStagger) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
        Vec4 relative;  // x dx, y the distance, z dz, w the angle (an s32)
        line_xz(&self_point, &opp_point, &relative);
        s32 angle;
        std::memcpy(&angle, &relative.w, 4);
        s32 zone = mem_s16(block + 0x42);
        if (abs_i(angle_diff(angle, mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)zone))) < 341) {  // angle_diff
            mem_w16(block + 0x0E, btn::A);  // press A
            mem_w16(block + 0x0C, mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(block + 0x42)));
            return;
        }
        const Wrestler *self = &g_wrestlers[(mem_u32(A_AI_SELF) - A_WRESTLERS) / 788u];  // the CPU
        if (self->wall_dirs != 0) {
            s32 timer = mem_s32(block + 0x18) + 1;
            mem_w32(block + 0x18, (u32)timer);
            if (timer >= 16) {
                mem_w16(block + 0x0E, btn::A);
                mem_w16(block + 0x0C, mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(block + 0x42)));
                return;
            }
        }
        if (mem_u16(block + 0x42) & 1)
            mem_w16(block + 0x0C, (mem_f32(A_AI_OPP_POINT_Z) < mem_f32(A_AI_SELF_POINT_Z)) ? btn::DDown : btn::DUp);
        else
            mem_w16(block + 0x0C, (mem_f32(A_AI_OPP_POINT) < mem_f32(A_AI_SELF_POINT)) ? btn::DLeft : btn::DRight);
        return;
    }
    case 3:
        if (mem_s32(block + 0x24) != 28)
            ai_set_mode(ai_mode::Think);
        return;
    default:
        return;
    }
}

// N64 0x8011E864: pushes the stick for a taunt.
// - 40% of the time: the first of the four taunts at 0x80153394 whose move record has flag 0x8000
//   (a favourite).
// - Else (or with no favourite): a random one.
// - The taunt pushes the stick up, down, right or left (AI block +0x12 / +0x13 = 0 / 80).
// No Mercy: ai_stick_taunt (0x8010A084). The move records are 32 bytes with the flags at +0x1C, from
// AI block +0x90 (No Mercy 36 bytes, +0x20, from +0x88); the taunt list is at 0x80153394 (No Mercy
// 0x80145F18).
void ai_stick_taunt() {
    s32 taunt = -1;
    if (chance_check(400)) {
        u32 moves = mem_u32(mem_u32(A_AI_BLOCK) + 0x90);  // the slot's move set
        for (s32 i = 0; i < 4; i++) {
            s32 move_id = mem_s16(0x80153394 + 2u * (u32)i);
            if (mem_u32(moves + ((u32)move_id << 5) + 28) & 0x8000) {
                taunt = i;
                break;
            }
        }
    }
    if (taunt == -1)
        taunt = rand_pool_next() % 4;
    u32 block = mem_u32(A_AI_BLOCK);
    switch (taunt) {
    case 0: mem_w8(block + 0x12, 0); mem_w8(block + 0x13, 80); break;
    case 1: mem_w8(block + 0x12, 0); mem_w8(block + 0x13, (u8)-80); break;
    case 2: mem_w8(block + 0x12, 80); mem_w8(block + 0x13, 0); break;
    case 3: mem_w8(block + 0x12, (u8)-80); mem_w8(block + 0x13, 0); break;
    default: break;
    }
}

// N64 0x8011F3F8: in a tag match (type 0x200) without rule 0x40, 1 when the opponent is in its own
// corner's quarter (AI block +0x52: 0 for slot bit 0x02, else 2) and both partners are on the apron
// (place_action_flags 0x10).
// No Mercy: ai_tag_side_check (0x8010A94C). Match type bit 0x200 (No Mercy 0x2000); the apron test is
// place_action_flags 0x10 (No Mercy's location 2).
s32 ai_tag_side_check() {
    if (!(g_match_type & match_type::Tag))
        return 0;
    if (g_match_rules & match_rules::NoTag)
        return 0;
    u32 block = mem_u32(A_AI_BLOCK);  // the CPU's AI block
    const Wrestler *o = &g_wrestlers[(mem_u32(A_AI_OPP) - A_WRESTLERS) / 788u];  // its opponent
    if (!((u16)o->slot & 2)) {
        if (mem_s16(block + 0x52) != 2)
            return 0;
    } else if (mem_s16(block + 0x52) != 0) {
        return 0;
    }
    const Wrestler *partner = &g_wrestlers[(mem_u32(A_AI_PARTNER) - A_WRESTLERS) / 788u];  // its partner
    const Wrestler *opp_partner = &g_wrestlers[(mem_u32(A_AI_OPP_PARTNER) - A_WRESTLERS) / 788u];  // the opponent's partner
    return (partner->place_action_flags & opp_partner->place_action_flags & place_action_flags::OnApron) != 0;
}

// N64 0x8013F564: the direction 0-7 opposite an angle.
// No Mercy: angle_dir8_back (0x8012E198). No difference found.
s32 angle_dir8_back(s32 angle) { return angle_dir8(angle + 2048); }

// N64 0x8013F598: the direction 0-7 nearest an angle ((a + 4352) / 512, wrapped).
// No Mercy: angle_dir8 (0x8012E1CC). No difference found.
s32 angle_dir8(s32 angle) { return ((angle + 4352) / 512) & 7; }

// N64 0x80149450: whether the wrestler in a slot, as an illegal man, may be in the ring (1).
// - Only in a tag match with tag rules, not role_flags 0x08, with a partner.
// - While partner_hold_flags 0x03 is set: only without 0x20.
// - Else: when it may act (wrestler_may_act) or may stay inside.
// No Mercy: illegal_man_may_be_in_ring (0x80138B14). Match type bit 0x200 (No Mercy 0x2000); role_flags 0x08 (No
// Mercy 0x10); partner_hold_flags is a byte here, tested 0x03 then 0x20 (No Mercy's u16 0xC0 then 0x400).
s32 illegal_man_may_be_in_ring(s32 slot) {
    if ((u32)slot >= 4)
        VP_UNDECOMPILED("slot out of range (the original does not check)");
    Wrestler *w = &g_wrestlers[slot];
    if (!(g_match_type & match_type::Tag) || (g_match_rules & match_rules::NoTag) || (w->role_flags & role_flags::Legal) || w->partner == w->slot)
        return 0;
    if (w->partner_hold_flags & hold_flags::InHold)
        return (w->partner_hold_flags & hold_flags::NoPartnerSave) ? 0 : 1;
    if (wrestler_may_act(w))
        return 1;
    return may_stay_inside(w) ? 1 : 0;
}

// N64 0x800FE418: the standing engage roll.
// - Chance A = skill x the trait +37 rate (0x80152764, or 0x80152778 under rule 0x10000) x 1.2;
//   x 1.75 in finisher mode (meter_flags 0x04), x 1.5 with SPECIAL (0x02), x 1.25 against an opponent on
//   the apron under the over-the-top rules, x 1.15 / x 1.3 on the floor with trait +38 2 / 3, x 1.5
//   when the opponent is not facing it.
// - Chance B = trait +34's 0x8015274C (0x80152758 under rule 0x10000), +50 against an opponent on the
//   apron.
// - An opponent in a hold, on either side (+0x72 0x03), forces A 100 and B 1000.
// - Under over-the-top rules with the opponent on the apron: only A then B (6 / 12) or 1, else
//   nothing.
// - Passing A then B: a strike (6 if ai_chance_by_opp_health, else 12).
// - A only: 1 if the health roll, else 2.
// - Failing A: with meter_flags 0x06 58 on another A roll else 49, otherwise 51 / 35 on skill.
// No Mercy: ai_decide_engage_chance (0x800F25D4). The symbol table starts it at 0x800FE490; its
// prologue is at 0x800FE418. The rate table and chance B's table are picked by rule 0x10000 (No Mercy
// one table each, 0x801453A0 / 0x80145394); the held test is the byte +0x72 & 0x03 (No Mercy action_flags
// 0xC0); the floor test is place_action_flags 0x20 (No Mercy location 0x04); the apron-rule test is one 32-bit
// read of block +0x88..+0x8B (0x40000002); the modes are 6 / 12 / 1 / 2 / 58 / 49 / 51 / 35 (No Mercy
// 6 / 9 / 1 / 2 / 48 / 39 / 41 / 32). Block offsets: flags +0x88, where +0x8A (No Mercy +0x80 / +0x82).
void ai_decide_engage_chance() {
    u32 block = mem_u32(A_AI_BLOCK);  // the CPU's AI block (No Mercy g_ai_blk)
    f32 rate;
    if (g_match_rules & match_rules::PointRule)
        rate = mem_f32(0x80152778 + 4u * (u32)(s32)mem_s8(A_AI_TRAIT_37));  // by trait +37 (No Mercy 0x8016B93C)
    else
        rate = mem_f32(0x80152764 + 4u * (u32)(s32)mem_s8(A_AI_TRAIT_37));
    s32 chance_a = (s16)(s32)((f64)((f32)mem_s32(block + 0x20) * rate) * 1.2);  // skill
    u32 self_index = (mem_u32(A_AI_SELF) - A_WRESTLERS) / 788u;  // the CPU being updated (No Mercy g_ai_self)
    u32 opp_index = (mem_u32(A_AI_OPP) - A_WRESTLERS) / 788u;  // its opponent (No Mercy g_ai_opp)
    if (self_index >= 4 || opp_index >= 4)
        VP_UNDECOMPILED("AI record pointer outside g_wrestlers");  // the original does not check
    Wrestler *self = &g_wrestlers[self_index];
    Wrestler *opp = &g_wrestlers[opp_index];
    u8 self_meter_flags = self->meter_flags;
    if (self_meter_flags & meter_flags::FinisherMode)
        chance_a = (s32)((f64)chance_a * 1.75);
    if (self_meter_flags & meter_flags::Special)
        chance_a = (s32)((f64)chance_a * 1.5);
    if ((mem_u16(block + 0x8A) & 2) && (mem_u8(block + 0x88) & 0x40))
        chance_a = (s32)((f64)chance_a * 1.25);
    if (self->place_action_flags & place_action_flags::OnFloor) {  // on the floor
        s8 trait_38 = mem_s8(A_AI_TRAIT_38);  // trait +38 (No Mercy 0x8016B9E0)
        if (trait_38 == 2)
            chance_a = (s32)((f64)chance_a * 1.15);
        if (trait_38 == 3)
            chance_a = (s32)((f64)chance_a * 1.3);
    }
    if (!ai_faced_by(self, opp))
        chance_a = (s32)((f64)chance_a * 1.5);
    s32 chance_b;
    if (g_match_rules & match_rules::PointRule)
        chance_b = mem_s16(0x80152758 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34));  // by trait +34 (No Mercy 0x80159980)
    else
        chance_b = mem_s16(0x8015274C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34));
    if (mem_u16(block + 0x8A) & 2)
        chance_b += 50;
    if (opp->hold_flags & hold_flags::InHold) {  // the opponent in a hold, either side (No Mercy action_flags 0xC0)
        chance_a = 100;
        chance_b = 1000;
    }
    // ? one 32-bit read of +0x88..+0x8B: the flags byte's 0x40 and the where word's 0x0002.
    if ((mem_u32(block + 0x88) & 0x40000002) == 0x40000002) {
        if (!chance_check(chance_a))
            return;
        s32 mode;
        if (!chance_check(chance_b))
            mode = ai_mode::EngageNearbyOpponent;
        else
            mode = ai_chance_by_opp_health() ? ai_mode::Strike : ai_mode::StrikeThenFollowUp;
        ai_set_mode(mode);
        return;
    }
    s32 mode;
    if (chance_check(chance_a)) {
        if (chance_check(chance_b))
            mode = ai_chance_by_opp_health() ? ai_mode::Strike : ai_mode::StrikeThenFollowUp;
        else
            mode = ai_chance_by_opp_health() ? ai_mode::EngageNearbyOpponent : ai_mode::GrappleApproach;
    } else if (self->meter_flags & (meter_flags::Special | meter_flags::FinisherMode)) {
        mode = chance_check(chance_a) ? ai_mode::WalkToDownedOpponent : ai_mode::HeadForOpponent;
    } else {
        mode = chance_check(mem_s32(mem_u32(A_AI_BLOCK) + 0x20)) ? ai_mode::WalkTowardOpponent : ai_mode::WaitAndWatch;  // skill
    }
    ai_set_mode(mode);
}

// N64 0x800FE854: the CPU runs at the opponent: with a planned attack (mode 13) or for the running
// grapple (mode 3).
// - Without where bits 0x8401, armed, or without a running grapple (attrs +0x34 0x1800000, the bits of
//   moves 104 / 105): mode 13.
// - Else a chance by its favourites: any of the four moves at 0x8015278C flagged 0x8000: 80%; of the
//   two at 0x80152794: 20%; both: 50%; neither: trait +34's 0x80152798.
// - Passing: mode 13 (kind bit 0x02 sets it with ai_set_mode_b); failing: mode 3, the run that ends in A.
// No Mercy: ai_try_running_attack (0x800F2968).
// Where mask 0x8401 (No Mercy 0x101); trait word attrs +0x34 (No Mercy +0x38); the move
// flags are the move set's 32-byte records at block +0x90, word +28 (No Mercy ai_move_flags: 36-byte
// records at +0x88, word +0x20), read inline; mode 13 (No Mercy 10).
void ai_try_running_attack(s32 kind) {
    u32 block = mem_u32(A_AI_BLOCK);  // the CPU's AI block (No Mercy g_ai_blk)
    if (!(mem_u16(block + 0x8A) & 0x8401)) {
        ai_set_mode(ai_mode::RunAndStrike);
        return;
    }
    u32 self_index = (mem_u32(A_AI_SELF) - A_WRESTLERS) / 788u;  // the CPU being updated (No Mercy g_ai_self)
    if (self_index >= 4)
        VP_UNDECOMPILED("AI self pointer outside g_wrestlers");  // the original does not check
    Wrestler *self = &g_wrestlers[self_index];
    if (self->weapon_flags & weapon_flags::HoldingWeapon) {  // holding a weapon
        ai_set_mode(ai_mode::RunAndStrike);
        return;
    }
    if (!(mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x1800000)) {
        ai_set_mode(ai_mode::RunAndStrike);
        return;
    }
    s32 favourites = 0;
    u32 moves = mem_u32(block + 0x90);  // the slot's move records, 32 bytes each
    for (s32 i = 0; i < 4; i++)
        if (mem_u32(moves + 32u * (u32)(s32)mem_s16(0x8015278C + 2u * (u32)i) + 28) & 0x8000) {
            favourites += 1;
            break;
        }
    moves = mem_u32(mem_u32(A_AI_BLOCK) + 0x90);
    for (s32 i = 0; i < 2; i++)
        if (mem_u32(moves + 32u * (u32)(s32)mem_s16(0x80152794 + 2u * (u32)i) + 28) & 0x8000) {
            favourites += 2;
            break;
        }
    s32 chance = 0;  // favourites is 0-3, so every value is set below
    if (favourites == 1)
        chance = 800;
    else if (favourites == 2)
        chance = 200;
    else if (favourites == 3)
        chance = 500;
    else if (favourites == 0)
        chance = mem_s16(0x80152798 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34));  // by trait +34
    if (!chance_check(chance)) {
        ai_set_mode(ai_mode::RunInAndCounter);
        return;
    }
    if (kind & 2)
        ai_set_mode_b(ai_mode::RunAndStrike);
    else
        ai_set_mode(ai_mode::RunAndStrike);
}

// The N64 address of wrestler record n (g_wrestlers at 0x8016C450, 788 bytes each), for the AI
// pointer globals ai_update writes. No address of its own: the original computes it inline.
static u32 ai_wrestler_n64(s32 n) {
    return A_WRESTLERS + 788u * (u32)n;
}

// No N64 address: the AI mode table g_ai_modes (A_AI_MODES, 0x80152E20, 136 entries), which ai_update calls
// through (jalr) unchecked. Every entry is decompiled; several modes share one function, as in the table.
void ai_mode_run(s32 mode) {
    switch (mode) {
    case ai_mode::Think: ai_mode_0_think(); return;
    case ai_mode::EngageNearbyOpponent: ai_mode_1_engage(); return;
    case ai_mode::GrappleApproach: ai_mode_2_grapple_approach(); return;
    case ai_mode::RunInAndCounter: ai_mode_3_run_in_and_counter(); return;
    case ai_mode::LineUpAndRunIn: ai_mode_4_line_up_and_run_in(); return;
    case ai_mode::LineUpAndRunInAlternate: ai_mode_4_line_up_and_run_in(); return;
    case ai_mode::Strike: ai_mode_6_strike(); return;
    case ai_mode::ShortBlockHold: ai_mode_7_hold_r(); return;
    case ai_mode::GoPinDownedOpponent: ai_mode_8_go_pin(); return;
    case ai_mode::GoPinDownedOpponentAlways: ai_mode_8_go_pin(); return;
    case ai_mode::CLeftAtFaceDownOpponentElsePin: ai_mode_8_go_pin(); return;
    case ai_mode::CLeftAtFaceUpOpponentElsePin: ai_mode_8_go_pin(); return;
    case ai_mode::StrikeThenFollowUp: ai_mode_12_strike_follow(); return;
    case ai_mode::RunAndStrike: ai_mode_13_run_and_strike(); return;
    case ai_mode::SideStepAndRun: ai_mode_14_side_step_and_run(); return;
    case ai_mode::SideStepAndRunAlternate: ai_mode_14_side_step_and_run(); return;
    case ai_mode::LineUpAndRunInWithStrike: ai_mode_16_line_up_and_run_in_strike(); return;
    case ai_mode::LineUpAndRunInWithStrikeAlternate: ai_mode_16_line_up_and_run_in_strike(); return;
    case ai_mode::AfterWhipDecision: ai_mode_18_after_whip(); return;
    case ai_mode::CatchRunnerVariant1: ai_mode_19_meet_runner(); return;
    case ai_mode::CatchRunnerVariant2: ai_mode_19_meet_runner(); return;
    case ai_mode::CatchRunnerVariant3: ai_mode_19_meet_runner(); return;
    case ai_mode::WalkToDownedOpponentAndPickUp: ai_mode_22_pick_up(); return;
    case ai_mode::PickUpDownedOpponent: ai_mode_23_pickup(); return;
    case ai_mode::PressLButton: ai_mode_24_counter_l(); return;
    case ai_mode::StrikeDownedOpponent: ai_mode_25_strike(); return;
    case ai_mode::GrappleUnlessPickUpMove: ai_mode_26_grapple(); return;
    case ai_mode::Grapple: ai_mode_26_grapple(); return;
    case ai_mode::LockupChooseAction: ai_mode_28_lockup_choose(); return;
    case ai_mode::LockupPressMove: ai_mode_29_lockup_press_move(); return;
    case ai_mode::StrikeExchangeAttack: ai_mode_30_grapple_strikes(); return;
    case ai_mode::StrikeExchangeDefend: ai_mode_31_grapple_strikes_defend(); return;
    case ai_mode::StruggleWhileHeldInLockup: ai_mode_32_grappled_struggle(); return;
    case ai_mode::ReverseWhip: ai_mode_33_whip_reverse(); return;
    case ai_mode::GroundHold: ai_mode_34_ground_hold(); return;
    case ai_mode::WaitAndWatch: ai_mode_35_wait(); return;
    case ai_mode::HeadForRing: ai_mode_36_apron(); return;
    case ai_mode::HeadForRingAlternate: ai_mode_36_apron(); return;
    case ai_mode::HeadForRingFromRaisedPlace: ai_mode_36_apron(); return;
    case ai_mode::HeadForRingFromRaisedPlaceAlternate: ai_mode_36_apron(); return;
    case ai_mode::HeadForRaisedPlace: ai_mode_36_apron(); return;
    case ai_mode::HeadForRaisedPlaceAlternate: ai_mode_36_apron(); return;
    case ai_mode::DropOffApron: ai_mode_42_drop_off_apron(); return;
    case ai_mode::LeaveRingThroughRopes: ai_mode_43_leave_ring(); return;
    case ai_mode::LeaveRingTowardRaisedPlace: ai_mode_43_leave_ring(); return;
    case ai_mode::LeaveRaisedPlaceToFloor: ai_mode_43_leave_ring(); return;
    case ai_mode::DiveAtOpponentOnFloor: ai_mode_46_walk(); return;
    case ai_mode::WalkToOpponentOnRaisedPlace: ai_mode_46_walk(); return;
    case ai_mode::TauntUnlessMeterMode: ai_mode_48_taunt_unless_special(); return;
    case ai_mode::HeadForOpponent: ai_mode_49_walk_to_opponent(); return;
    case ai_mode::Run: ai_mode_50_run(); return;
    case ai_mode::WalkTowardOpponent: ai_mode_51_approach(); return;
    case ai_mode::GrappleEvade: ai_mode_52_evade_grapple(); return;
    case ai_mode::WaitThenGrapple: ai_mode_53_wait_then_grapple(); return;
    case ai_mode::RunAwayFromOpponent: ai_mode_54_run_away(); return;
    case ai_mode::BackAway: ai_mode_55_back_off(); return;
    case ai_mode::HoldBlock: ai_mode_56_hold_block(); return;
    case ai_mode::BlockDive: ai_mode_57_block_dive(); return;
    case ai_mode::WalkToDownedOpponent: ai_mode_58_approach_downed(); return;
    case ai_mode::Taunt: ai_mode_59_taunt(); return;
    case ai_mode::TauntForFinisherMode: ai_mode_59_taunt(); return;
    case ai_mode::RunThenMove: ai_mode_61_running_strike(); return;
    case ai_mode::FlipDownedOpponent: ai_mode_62_c_left(); return;
    case ai_mode::StruggleWhileDazed: ai_mode_63_react_dazed(); return;
    case ai_mode::GetUp: ai_mode_64_get_up(); return;
    case ai_mode::LongWait: ai_mode_65_wait_long(); return;
    case ai_mode::DodgeDive: ai_mode_66_dodge_dive(); return;
    case ai_mode::WalkToPerchedOpponent: ai_mode_67_move_to_corner(); return;
    case ai_mode::RunToPerchedOpponent: ai_mode_67_move_to_corner(); return;
    case ai_mode::StrikeOncomingRunner: ai_mode_69_strike_facing(); return;
    case ai_mode::WalkRandomlyByZone: ai_mode_70_walk_zone(); return;
    case ai_mode::WalkToPartnerAndTag: ai_mode_71_walk_to_partner(); return;
    case ai_mode::GoOutsideToOpponent: ai_mode_72_go_outside(); return;
    case ai_mode::WalkToEdgeAndDive: ai_mode_73_walk_to_edge_and_dive(); return;
    case ai_mode::WalkToEdgeAndDiveAlternate: ai_mode_73_walk_to_edge_and_dive(); return;
    case ai_mode::RunToCornerAndClimb: ai_mode_75_run_to_corner_and_climb(); return;
    case ai_mode::RunToCornerAndClimbAlternate: ai_mode_75_run_to_corner_and_climb(); return;
    case ai_mode::RunAtCarriedOpponent: ai_mode_77_vs_carried(); return;
    case ai_mode::RunInDirection: ai_mode_78_run(); return;
    case ai_mode::HoldCaughtKick: ai_mode_79_kick_catch(); return;
    case ai_mode::BreakOutOfCaughtKick: ai_mode_80_leg_caught(); return;
    case ai_mode::WalkDownTheRing: ai_mode_81_walk_down(); return;
    case ai_mode::WalkToTeamCorner: ai_mode_82_walk_to_team_corner(); return;
    case ai_mode::CLeftAtDownedOpponentVariant1: ai_mode_83_c_left_at_downed_opponent(); return;
    case ai_mode::CLeftAtDownedOpponentVariant2: ai_mode_83_c_left_at_downed_opponent(); return;
    case ai_mode::CLeftAtDownedOpponentVariant3: ai_mode_83_c_left_at_downed_opponent(); return;
    case ai_mode::CLeftAtDownedOpponentVariant4: ai_mode_83_c_left_at_downed_opponent(); return;
    case ai_mode::CLeftOrStrikeAtDownedOpponentVariant1: ai_mode_87_c_left_or_strike_at_downed_opponent(); return;
    case ai_mode::CLeftOrStrikeAtDownedOpponentVariant2: ai_mode_87_c_left_or_strike_at_downed_opponent(); return;
    case ai_mode::CLeftOrStrikeAtDownedOpponentVariant3: ai_mode_87_c_left_or_strike_at_downed_opponent(); return;
    case ai_mode::CLeftOrStrikeAtDownedOpponentVariant4: ai_mode_87_c_left_or_strike_at_downed_opponent(); return;
    case ai_mode::CLeftOrStrikeAtDownedOpponentVariant5: ai_mode_87_c_left_or_strike_at_downed_opponent(); return;
    case ai_mode::ApproachDownedOpponentAndActVariant1: ai_mode_92_approach_downed_opponent_and_act(); return;
    case ai_mode::ApproachDownedOpponentAndActVariant2: ai_mode_92_approach_downed_opponent_and_act(); return;
    case ai_mode::ApproachDownedOpponentAndActVariant3: ai_mode_92_approach_downed_opponent_and_act(); return;
    case ai_mode::ApproachDownedOpponentAndActVariant4: ai_mode_92_approach_downed_opponent_and_act(); return;
    case ai_mode::CircleThenBlock: ai_mode_96_circle_then_block(); return;
    case ai_mode::WalkToOpponentZoneAxis: ai_mode_97_walk_to_opponent_zone_axis(); return;
    case ai_mode::WalkToOpponentZAxis: ai_mode_97_walk_to_opponent_zone_axis(); return;
    case ai_mode::RunningAttack: ai_mode_99_run_attack(); return;
    case ai_mode::LineUpOnLyingOpponent: ai_mode_100_vs_lying(); return;
    case ai_mode::PickTargetAndRun: ai_mode_101_run_to(); return;
    case ai_mode::RopesAerialAtDownedOpponent: ai_mode_102_walk_to(); return;
    case ai_mode::GoToCorner: ai_mode_103_go_to_corner(); return;
    case ai_mode::FinisherStickUpThenGrapple: ai_mode_104_finisher_taunt_then_grapple(); return;
    case ai_mode::CornerSetUp: ai_mode_105_corner_set_up(); return;
    case ai_mode::ReplyToRunner: ai_mode_106_vs_runner_reply(); return;
    case ai_mode::ApproachDownedOpponentByAngleVariant1: ai_mode_107_approach_downed_opponent_by_angle(); return;
    case ai_mode::ApproachDownedOpponentByAngleVariant2: ai_mode_107_approach_downed_opponent_by_angle(); return;
    case ai_mode::ApproachDownedOpponentByAngleVariant3: ai_mode_107_approach_downed_opponent_by_angle(); return;
    case ai_mode::ApproachDownedOpponentByAngleVariant4: ai_mode_107_approach_downed_opponent_by_angle(); return;
    case ai_mode::SpinDazedOpponent: ai_mode_111_spin_dazed_opponent(); return;
    case ai_mode::FetchCrowdWeapon: ai_mode_112_fetch_crowd_weapon(); return;
    case ai_mode::LockupDirectionMove: ai_mode_113_lockup_direction(); return;
    case ai_mode::LockupWalkToRing: ai_mode_114_walk_around(); return;
    case ai_mode::CircleBriefly: ai_mode_115_circle(); return;
    case ai_mode::MountAttack: ai_mode_116_ground_strikes(); return;
    case ai_mode::MountDefend: ai_mode_117_ground_strikes_defend(); return;
    case ai_mode::RunWithMoveVariant1: ai_mode_118_running(); return;
    case ai_mode::RunWithMoveVariant2: ai_mode_118_running(); return;
    case ai_mode::RunWithMoveVariant3: ai_mode_118_running(); return;
    case ai_mode::RunWithMoveVariant4: ai_mode_118_running(); return;
    case ai_mode::RunWithAButtonMove: ai_mode_118_running(); return;
    case ai_mode::CLeftTurningAway: ai_mode_123_c_left_turn(); return;
    case ai_mode::LockupRearHold: ai_mode_124_lockup_rear_hold(); return;
    case ai_mode::LockupCarry: ai_mode_124_lockup_rear_hold(); return;
    case ai_mode::SpecialMove: ai_mode_126_special_move(); return;
    case ai_mode::LButtonAgainstRunner: ai_mode_127_l_vs_runner(); return;
    case ai_mode::TimedFollowUpStrike: ai_mode_128_timed_follow_up_strike(); return;
    case ai_mode::RunOffRopes: ai_mode_129_run_ropes(); return;
    case ai_mode::LockupReact: ai_mode_130_lockup_react(); return;
    case ai_mode::ApronWalkToTag: ai_mode_131_apron_walk_to_tag(); return;
    case ai_mode::StopRun: ai_mode_132_stop_run(); return;
    case ai_mode::WalkToRaisedPlace: ai_mode_133_go_to_place_40(); return;
    case ai_mode::WalkDownFromRaisedPlace: ai_mode_134_walk_down_from_place_40(); return;
    case ai_mode::Lockup: ai_mode_135_lockup(); return;
    default: break;
    }
    VP_UNDECOMPILED("an AI mode outside the table (g_ai_modes, A_AI_MODES)");
}

// N64 0x800FC1D4: the CPU's frame.
// - Sets the AI globals (self 0x80175A70, partner 0x80175AA8, g_wrestlers 0x80175A74, the AI block
//   0x8016D0A0 = 0x8016C1E0 + 152 x slot, opponent 0x8016C144, the partner's opponent 0x801758D4,
//   the opponent's partner 0x801758D8).
// - Clears the pad it will write; notes its move set and list block and the distance record to the
//   opponent.
// - Perceives (ai_update_perception) and classifies both wrestlers (ai_situation).
// - Measures the four corners and the opponent's body (+90), both ring quarters and zones.
// - Copies both point_120 (16 bytes) and the ten personality bytes; clears its update_flags 0x01.
// Then the overrides:
// - an opponent in state 27 / 28 with the CPU not level 6, not its own partner, where-class 0x8413,
//   its health 51+ and not 100 under the opponent's, the opponent's 31+ with spirit under 90, and
//   the opponent's last 16 states holding fewer than three 27 and three 28: a weighted pick when
//   idle (trait +39 == 2: 0x80152658, else 0x8015266C);
// - an opponent in state 49 (not when the CPU is a ringside ally, role_flags 0x01): under rule 0x10000 the same
//   weighted pick; otherwise, with its place_action_flags 0x200, its situation reads 15;
// - running (state 3 without run_flags 0x28, or 4) for 151 frames: mode 0;
// - by its own situation: 3 -> 33, 6 -> 32, 38 -> 31 (always set); 7 / 15 / 21 / 43 / 45 -> 34,
//   16-18 -> 63, 25 -> 64, 35 -> 79, 36 -> 80, 39 / 40 -> 116, 41 / 42 -> 117, 29 -> 18 (not in
//   130), 13 -> 28 (not in 29, 113, 114, 124, 125, 130, 135), 26 -> 75 at step 4 (not in 75 / 76);
// - the opponent's situation 46 -> 128; in state 169 in the ring (where 0x01) with the opponent in
//   state 52 and its scratch_flags 0x02 -> 129;
// - the legal man (role_flags 0x08) on the apron (place_action_flags 0x10) for 151 frames: mode 0;
// - the floor timer; a watchdog that resets a mode (not 30 or 116) that has run 300 frames; the mode
//   history; then the mode runs (g_ai_modes, 0x80152E20).
// No Mercy: ai_update (0x800F03F0). The block is 152 bytes (No Mercy 176) and laid out differently
// (flags +0x88, where +0x8A, move set +0x90, lists +0x94, body +0x84, corners +0x74, the distance
// record dx / dist / dz / angle at +0x64); the move sets are 17536 bytes a slot at 0x800A4AC0 and the
// list blocks 120 at 0x80174F40; the distance and angle come as one line_xz record (No Mercy
// dist_to and angle_to); no height difference is stored; the corners are x / z pairs; the point
// copies are 16 bytes. The taunt test reads where-class 0x8413 (No Mercy 0x10B); the TKO override is
// state 49 with place_action_flags 0x200 and gains the rule 0x10000 pick. The situation table differs
// throughout (see above); 46 -> 128 and 169 -> 129 are No Mercy's situation 41 -> 115 and state 0xA5 -> 116. The
// watchdog spares modes 30 and 116.
void ai_update(s32 slot) {
    slot = (s8)slot;  // the asm sign-extends the slot's low byte
    // The original indexes the records with these slots unchecked.
    if ((u32)slot >= 4)
        VP_UNDECOMPILED("ai_update slot outside g_wrestlers");
    Wrestler *w = &g_wrestlers[slot];
    if ((u32)w->opponent >= 4 || (u32)w->partner >= 4)
        VP_UNDECOMPILED("ai_update opponent / partner outside g_wrestlers");
    Wrestler *o = &g_wrestlers[w->opponent];
    Wrestler *partner = &g_wrestlers[w->partner];
    if ((u32)partner->opponent >= 4 || (u32)o->partner >= 4)
        VP_UNDECOMPILED("ai_update partner's opponent / opponent's partner outside g_wrestlers");
    g_ai_self = w;
    g_ai_partner = partner;
    g_ai_opp = o;
    g_ai_opp_partner = &g_wrestlers[o->partner];
    g_ai_blk = A_AI_BLOCKS + 152u * (u32)slot;
    mem_w32(A_AI_SELF, ai_wrestler_n64(slot));            // the CPU (No Mercy's A_AI_SELF)
    mem_w32(A_AI_PARTNER, ai_wrestler_n64(w->partner));      // its partner
    mem_w32(A_AI_WRESTLERS, ai_wrestler_n64(0));               // g_wrestlers (No Mercy's A_AI_WRESTLERS)
    mem_w32(A_AI_BLOCK, g_ai_blk);                         // its AI block
    mem_w32(A_AI_OPP, ai_wrestler_n64(w->opponent));     // its opponent
    mem_w32(A_AI_PARTNER_OPP, ai_wrestler_n64(partner->opponent));     // the partner's opponent
    mem_w32(A_AI_OPP_PARTNER, ai_wrestler_n64(o->partner));      // the opponent's partner
    mem_w8(blk(0x12), 0);   // the stick
    mem_w16(blk(0x0C), 0);  // held
    mem_w16(blk(0x0E), 0);  // pressed
    mem_w8(blk(0x13), 0);
    mem_w32(blk(0x90), A_MOVESETS + 17536u * (u32)(s32)w->slot);  // the slot's move set
    mem_w32(blk(0x94), A_AI_MOVE_REACH + 120u * (u32)(s32)w->slot);    // the slot's list block
    // The original passes blk + 0x64 as the out record: dx, the distance, dz, the angle.
    Vec4 rel;
    line_xz(&w->point_120, &o->point_120, &rel);
    mem_wf32(blk(0x64), rel.x);
    mem_wf32(blk(0x68), rel.y);
    mem_wf32(blk(0x6C), rel.z);
    u32 angle_bits;
    std::memcpy(&angle_bits, &rel.w, 4);
    mem_w32(blk(0x70), angle_bits);
    ai_update_perception();
    mem_w32(blk(0x24), (u32)ai_situation(w, w, mem_s32(blk(0x24))));
    mem_w32(blk(0x48), (u32)ai_situation(o, w, mem_s32(blk(0x48))));
    for (s32 i = 0; i < 4; i++) {
        // ? y is left unset by the asm (stack); line_xz reads only x and z.
        Vec3 corner = {mem_f32(A_RING_CORNERS + 8u * (u32)i), 0.0f, mem_f32(A_RING_CORNERS_Z + 8u * (u32)i)};  // ring corner i
        mem_wf32(blk(0x74) + 4u * (u32)i, line_xz(&g_ai_self->point_120, &corner, nullptr));
    }
    Body body;
    lying_body_axis(g_ai_opp, &body, 0);
    f32 body_dist = body_radius_toward(&body, &g_ai_self->point_120);
    mem_wf32(blk(0x84), (f32)((f64)body_dist + 90.0));
    mem_w16(blk(0x40), (u16)ring_quadrant(g_ai_self));
    mem_w16(blk(0x52), (u16)ring_quadrant(g_ai_opp));
    mem_w16(blk(0x42), (u16)ring_zone_of(&g_ai_self->point_120));
    mem_w16(blk(0x54), (u16)ring_zone_of(&g_ai_opp->point_120));
    // The CPU's and the opponent's point_120 and the word after it (No Mercy's A_AI_SELF_POINT /
    // A_AI_OPP_POINT, 12 bytes there).
    for (s32 k = 0; k < 4; k++)
        mem_w32(A_AI_SELF_POINT + 4u * (u32)k, wf<u32>(g_ai_self, 0xC8 + 4u * (u32)k));
    for (s32 k = 0; k < 4; k++)
        mem_w32(A_AI_OPP_POINT + 4u * (u32)k, wf<u32>(g_ai_opp, 0xC8 + 4u * (u32)k));
    // The ten personality bytes of the attribute record (No Mercy's kTraits).
    u32 attrs = g_ai_self->attrs;
    mem_w8(A_AI_TRAIT_25, mem_u8(attrs + offsetof(WrestlerAttrs, ai_standing_list)));
    mem_w8(A_AI_TRAIT_26, mem_u8(attrs + offsetof(WrestlerAttrs, ai_standing_list) + 1));
    mem_w8(A_AI_TRAIT_30, mem_u8(attrs + offsetof(WrestlerAttrs, ai_down_list)));
    mem_w8(A_AI_TRAIT_31, mem_u8(attrs + offsetof(WrestlerAttrs, ai_down_list) + 1));
    mem_w8(A_AI_TRAIT_34, mem_u8(attrs + offsetof(WrestlerAttrs, ai_traits)));
    mem_w8(A_AI_TRAIT_35, mem_u8(attrs + offsetof(WrestlerAttrs, ai_traits) + 1));
    mem_w8(A_AI_TRAIT_36, mem_u8(attrs + offsetof(WrestlerAttrs, ai_traits) + 2));
    mem_w8(A_AI_TRAIT_37, mem_u8(attrs + offsetof(WrestlerAttrs, ai_traits) + 3));
    mem_w8(A_AI_TRAIT_38, mem_u8(attrs + offsetof(WrestlerAttrs, ai_traits) + 4));
    u8 trait_39 = mem_u8(attrs + offsetof(WrestlerAttrs, ai_traits) + 5);
    g_ai_self->update_flags &= (u16)~update_flags::RunAgain;
    mem_w8(A_AI_TRAIT_39, trait_39);

    w = g_ai_self;
    o = g_ai_opp;
    s16 opp_state = o->state;
    if (opp_state == state::Taunt || opp_state == state::CornerTaunt) {
        if (mem_s32(blk(0x1C)) != cpu_level::AiExpert && w->opponent != w->partner && (mem_u16(blk(0x8A)) & 0x8413)) {
            s16 health = mem_s16(blk(0x3C));   // its own health, perceived
            s16 opp_health = mem_s16(blk(0x4C));  // the opponent's, perceived
            if (health - opp_health >= -99 && health >= 51 && opp_health >= 31 && mem_s16(blk(0x4E)) < 90 &&
                ai_history_count(o->slot, state::Taunt, 16, 0) < 3 && ai_history_count(g_ai_opp->slot, state::CornerTaunt, 16, 0) < 3)
                ai_pick_mode_weighted_idle(mem_s8(A_AI_TRAIT_39) == 2 ? 0x80152658u : 0x8015266Cu);
        }
    } else if (opp_state == state::TechnicalKnockoutStagger) {
        if (!(w->role_flags & role_flags::RingsideAlly)) {
            if (g_match_rules & match_rules::PointRule) {
                // The trait +39 byte as loaded above (its register, sign-extended).
                ai_pick_mode_weighted_idle((s8)trait_39 == 2 ? 0x80152658u : 0x8015266Cu);
            } else if (o->place_action_flags & place_action_flags::Down) {
                mem_w32(blk(0x48), 15);  // reads as down
            }
        }
    }

    w = g_ai_self;
    if ((w->state == state::Running && !(w->run_flags & (run_flags::ToCorner | run_flags::Whipped))) || w->state == state::RunningRopeRebound) {
        u16 run_frames = (u16)(mem_u16(blk(0x5C)) + 1);  // frames running without a target
        mem_w16(blk(0x5C), run_frames);
        if ((s16)run_frames >= 151)
            ai_set_mode(ai_mode::Think);
    } else {
        mem_w16(blk(0x5C), 0);
    }

    switch (mem_s32(blk(0x24))) {  // its own situation
    case 3: ai_set_mode(ai_mode::ReverseWhip); break;
    case 6: ai_set_mode(ai_mode::StruggleWhileHeldInLockup); break;
    case 38: ai_set_mode(ai_mode::StrikeExchangeDefend); break;
    case 7: case 15: case 21: case 43: case 45: ai_set_mode_if_new(ai_mode::GroundHold); break;
    case 16: case 17: case 18: ai_set_mode_if_new(ai_mode::StruggleWhileDazed); break;
    case 35: ai_set_mode_if_new(ai_mode::HoldCaughtKick); break;
    case 36: ai_set_mode_if_new(ai_mode::BreakOutOfCaughtKick); break;
    case 25: ai_set_mode_if_new(ai_mode::GetUp); break;
    case 29:
        if (mem_s32(blk(0x00)) != ai_mode::LockupReact)
            ai_set_mode_if_new(ai_mode::AfterWhipDecision);
        break;
    case 41: case 42: ai_set_mode_if_new(ai_mode::MountDefend); break;
    case 39: case 40: ai_set_mode_if_new(ai_mode::MountAttack); break;
    case 26:
        if ((u32)(mem_s32(blk(0x00)) - ai_mode::RunToCornerAndClimb) >= 2) {  // not already in 75 / 76
            ai_set_mode(ai_mode::RunToCornerAndClimb);
            mem_w32(blk(0x04), 4);  // its step
        }
        break;
    case 13: {
        s32 current = mem_s32(blk(0x00));
        if (current >= ai_mode::SpecialMove) {
            if (current != ai_mode::LockupReact && current != ai_mode::Lockup)
                ai_set_mode_if_new(ai_mode::LockupChooseAction);
        } else if (current < ai_mode::LockupRearHold && current != ai_mode::LockupPressMove) {
            if (current >= ai_mode::CircleBriefly || current < ai_mode::LockupDirectionMove)
                ai_set_mode_if_new(ai_mode::LockupChooseAction);
        }
        break;
    }
    default: break;
    }
    if (mem_s32(blk(0x48)) == 46)
        ai_set_mode_if_new(ai_mode::TimedFollowUpStrike);
    if (g_ai_self->state == state::RunToSidePoint && (mem_u16(blk(0x8A)) & 1) && g_ai_opp->state == state::LyingDown && (g_ai_opp->scratch_flags & 2))
        ai_set_mode_if_new(ai_mode::RunOffRopes);
    w = g_ai_self;
    if ((w->role_flags & role_flags::Legal) && (w->place_action_flags & place_action_flags::OnApron)) {
        s32 apron_frames = mem_s32(blk(0x58)) + 1;  // frames the legal man has been on the apron
        mem_w32(blk(0x58), (u32)apron_frames);
        if (apron_frames >= 151) {
            mem_w32(blk(0x58), 0);
            ai_set_mode(ai_mode::Think);
        }
    } else {
        mem_w32(blk(0x58), 0);
    }
    ai_floor_timer(g_ai_self->slot);
    u32 last_mode_at = 0x80152684u + 2u * (u32)(s32)g_ai_self->slot;  // the mode the watchdog last saw (No Mercy A_AI_STUCK_MODE)
    u32 mode_frames_at = 0x8015268Cu + 2u * (u32)(s32)g_ai_self->slot;  // frames it has run (No Mercy A_AI_STUCK_TIME)
    s32 mode = mem_s32(blk(0x00));
    if (mem_s16(last_mode_at) == mode) {
        u16 frames = (u16)(mem_u16(mode_frames_at) + 1);
        mem_w16(mode_frames_at, frames);
        if ((s16)frames >= 300) {
            s32 current = mem_s32(blk(0x00));
            if (current != ai_mode::StrikeExchangeAttack && current != ai_mode::MountAttack) {
                ai_set_mode_if_new(ai_mode::Think);
                mem_w16(last_mode_at, (u16)mem_s32(blk(0x00)));
                mem_w16(mode_frames_at, 0);
            }
        }
    } else {
        mem_w16(last_mode_at, (u16)mode);
        mem_w16(mode_frames_at, 0);
    }
    ai_mode_history_push(g_ai_self->slot);
    ai_mode_run(mem_s32(blk(0x00)));  // g_ai_modes[mode] (0x80152E20), called through the table
}

// Whether no other loaded run-in is fresh: 0 when a wrestler other than the CPU, with
// +0x18 not -1 and role_flags 0x02 (RunIn), has entrant_flags 0x02 (FreshRunIn). No address of its own: inlined twice
// in ai_choose_mode (the loop walks the records from the pointer at 0x80175A74, g_wrestlers).
static s32 ai_no_other_marked() {
    s16 self_slot = g_ai_self->slot;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *other = &g_wrestlers[i];
        if (i == self_slot || other->roster_id == -1 || !(other->role_flags & role_flags::RunIn))
            continue;
        if (other->entrant_flags & entrant_flags::FreshRunIn)
            return 0;
    }
    return 1;
}

// N64 0x800FCD10: the CPU's choice (mode 0). In order:
// 1. For a ringside ally (role_flags 0x01) when no other run-in is fresh: in a hurt
//    state (21-23, 48, 74, 76, 78, 89, 91, 99, 101, 103, 105, 108) each new one counts block +0x5E
//    down; below 0 it sets focus flag 0x04 and re-rolls 0-7. With focus 0x08 it keeps on while its
//    opponent is within 300 and shares a place (place_action_flags 0x78) with it, else both focus bits clear and
//    it stops; with 0x04 it looks for a wrestler working on it ((slot & 1) ^ 1, then that | 2) within
//    120: already its opponent -> focus 0x08; else C-right (ai_press_focus_switch). Otherwise
//    ai_decide_ring_simple and stop.
// 2. A run-in (role_flags 0x02) no longer fresh (entrant_flags 0x02 clear), with no other run-in fresh:
//    ai_decide_ring_simple.
// 3. Not standing (situation 1 / 48): running (state 3 / 4) 151+ frames without a target presses
//    all four d-pad bits (+0x0E 0x0F00).
// 4. Standing: 0x801758D0[slot] = 1 when the opponent looks weak (perceived health < 30, spirit
//    < 50) and the slot's finisher word 0x80175130 is set, else 0.
//    - With partner_hold_flags 0x02 in state 138 it presses R and stops; in 138 otherwise it skips the
//      deciders.
//    - The deciders by the where-class: 0x01 / 0x02 ai_decide_in_ring, 0x04 ai_decide_ring_vs_floor,
//      0x40 _apron_vs_floor, 0x10 _apron_vs_ring, 0x100 / 0x200 ai_decide_floor_vs_ring, 0x20
//      ai_decide_apron_vs_apron.
//    - With the byte 0x800B5D14 == 4 also 0x08 ai_decide_ring_vs_area40, 0x80 ai_decide_apron_vs_area40,
//      0x800 ai_decide_floor_vs_area40, 0x1000 ai_decide_area40_vs_ring, 0x2000 ai_decide_area40_vs_apron,
//      0x4000 ai_decide_area40_vs_floor, 0x8000 ai_decide_area40_vs_area40.
//    - Then where-class 0x400: ai_decide_floor.
// No Mercy: ai_choose_mode (0x800F0EF0). The marked-wrestler loop reads +0x18 (No Mercy roster_id);
// the hurt states differ; the shared-place mask is 0x78 (No Mercy location 0x7FF). There is no arena
// test: the ringside-ally and run-in paths always end in ai_decide_ring_simple (No Mercy ai_decide_ring_simple
// only with g_arena < 10, else C-right when its opponent is its partner). Standing is situation 48
// (No Mercy 43); not standing has no ladder modes; the hold test is partner_hold_flags 0x02 and state
// 138 (No Mercy 0x80 and 0x81). The where-class bits and their deciders are this game's (see 4),
// the first group with no arena test (No Mercy runs all its where-class deciders only with g_arena < 10, else the
// backstage decider), the second only with 0x800B5D14 == 4; there are no deciders for No Mercy's raised
// places, no ai_think under type 0x100000, no mode 144, and no C-left at a down opponent with an object near;
// the floor decider (0x400) runs whatever the arena.
void ai_choose_mode() {
    Wrestler *w = g_ai_self;
    if ((w->role_flags & role_flags::RingsideAlly) && ai_no_other_marked()) {
        switch (g_ai_self->state) {
        case state::RunIntoWall: case state::RunIntoBarrier: case state::RunKnockoutFall:
        case state::KnockedDown: case state::GroundGrappleDefender: case state::GroundHoldDefender:
        case state::PinFromMoveDefender: case state::MoveDefender: case state::StrikeExchangeDefender:
        case state::MoveFollowUpDefender: case state::CatchWhippedRunnerDefender:
        case state::ChainMoveDefender: case state::CarryMoveDefender: case state::HitWhileDown:
            if (!(mem_u8(blk(0x88)) & 4) && mem_s16(blk(0x44)) != g_ai_self->state) {
                mem_w16(blk(0x44), (u16)g_ai_self->state);  // the last hurt state counted
                u16 focus_left = (u16)(mem_u16(blk(0x5E)) - 1);   // the focus count
                mem_w16(blk(0x5E), focus_left);
                if ((s16)focus_left < 0) {
                    mem_w8(blk(0x88), mem_u8(blk(0x88)) | 4);
                    s32 roll = rand_pool_next();
                    mem_w16(blk(0x5E), (u16)(roll % 8));
                }
            }
            break;
        default:
            mem_w16(blk(0x44), (u16)g_ai_self->state);
            break;
        }
        u8 focus_flags = mem_u8(blk(0x88));
        // ai_update's copies of the CPU's and the opponent's point_120 (No Mercy A_AI_SELF_POINT /
        // A_AI_OPP_POINT).
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
        if (focus_flags & 8) {
            Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
            if (!vec_xz_within(&self_point, &opp_point, 300.0f, nullptr) || !(g_ai_self->place_action_flags & g_ai_opp->place_action_flags & place_action_flags::AnyPlace)) {
                mem_w8(blk(0x88), mem_u8(blk(0x88)) & 0xF3);
                return;
            }
            // within 300 and a shared place: on to the line-up check below
        } else {
            if (focus_flags & 4) {
                s32 candidate = (g_ai_self->slot & 1) ^ 1;
                for (s32 pass = 0; pass < 2; pass++) {
                    if (pass == 1)
                        candidate |= 2;
                    Wrestler *other = &g_wrestlers[candidate];  // through the pointer at 0x80175A74
                    if (other->opponent != g_ai_self->slot)
                        continue;
                    if (!vec_xz_within(&self_point, &other->point_120, 120.0f, nullptr))
                        continue;
                    if (g_ai_self->opponent == candidate)
                        mem_w8(blk(0x88), mem_u8(blk(0x88)) | 8);
                    else
                        ai_press_focus_switch();  // C-right: switch focus
                    return;
                }
            }
            ai_decide_ring_simple();
            return;
        }
    }
    w = g_ai_self;
    if ((w->role_flags & role_flags::RunIn) && !(w->entrant_flags & entrant_flags::FreshRunIn) && ai_no_other_marked()) {
        ai_decide_ring_simple();
        return;
    }
    s32 situation = mem_s32(blk(0x24));  // its own situation
    if (situation != 1 && situation != 48) {
        if (g_ai_self->state < state::RunningRopeRebound + 1 && g_ai_self->state >= state::Running && mem_s16(blk(0x5C)) >= 151)
            mem_w16(blk(0x0E), btn::DPad);  // all four d-pad bits
        return;
    }
    u32 weak_at = A_AI_FINISH_PLAN + (u32)(s32)g_ai_self->slot;  // the weak-opponent byte (No Mercy 0x8016B718)
    if (mem_s16(blk(0x4C)) < 30 && mem_s16(blk(0x4E)) < 50 &&
        mem_u32(A_AI_FINISHER + 4u * (u32)(s32)g_ai_self->slot) != 0)  // the slot's finisher (No Mercy 0x8016B580)
        mem_w8(weak_at, 1);
    else
        mem_w8(weak_at, 0);
    w = g_ai_self;
    bool deciders = true;
    if (w->partner_hold_flags & hold_flags::Held) {
        if (w->state == state::CarryAttacker) {
            mem_w16(blk(0x0E), btn::R);  // R
            return;
        }
    } else if (w->state == state::CarryAttacker) {
        deciders = false;
    }
    if (deciders) {
        if (mem_u16(blk(0x8A)) & 0x01) ai_decide_in_ring();
        if (mem_u16(blk(0x8A)) & 0x02) ai_decide_in_ring();
        if (mem_u16(blk(0x8A)) & 0x04) ai_decide_ring_vs_floor();
        if (mem_u16(blk(0x8A)) & 0x40) ai_decide_apron_vs_floor();
        if (mem_u16(blk(0x8A)) & 0x10) ai_decide_apron_vs_ring();
        if (mem_u16(blk(0x8A)) & 0x100) ai_decide_floor_vs_ring();
        if (mem_u16(blk(0x8A)) & 0x200) ai_decide_floor_vs_ring();
        if (mem_u16(blk(0x8A)) & 0x20) ai_decide_apron_vs_apron();
        if (mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar) {  // ? a byte set outside the match
            if (mem_u16(blk(0x8A)) & 0x08) ai_decide_ring_vs_area40();
            if (mem_u16(blk(0x8A)) & 0x80) ai_decide_apron_vs_area40();
            if (mem_u16(blk(0x8A)) & 0x800) ai_decide_floor_vs_area40();
            if (mem_u16(blk(0x8A)) & 0x1000) ai_decide_area40_vs_ring();
            if (mem_u16(blk(0x8A)) & 0x2000) ai_decide_area40_vs_apron();
            if (mem_u16(blk(0x8A)) & 0x4000) ai_decide_area40_vs_floor();
            if (mem_u16(blk(0x8A)) & 0x8000) ai_decide_area40_vs_area40();
        }
    }
    if (mem_u16(blk(0x8A)) & 0x400)
        ai_decide_floor();
}

// N64 0x800FEAA0: the CPU in the ring, its opponent on the floor (where-class 0x04).
// - After ai_decide_tag; under rule 0x04 straight to the tail.
// - Neither legal (role_flags 0x08): with partner_hold_flags 0x03 50% 51 or 35, else 43.
// - In a tag match (type 0x200) with all three others on the floor (place_action_flags 0x20) and 36 / 37 not
//   recent: 43.
// - A go-out chance (trait +38 at 0x801527D8, +150 under rule 0x100) and a dive chance (0x801527CC),
//   both x1.5 in finisher mode (meter_flags 0x04) and x0.5 against a finisher-mode opponent.
// - A carried opponent (situation 43).
// - After a skill roll, by the opponent's situation:
//   - 11 targeting the CPU within 160 (perceived): the trait +36 chance (0x801527E4) for 54 (no
//     go-out chance either way, no dive);
//   - 15: the dive chance (+200 with ai_trait_flag2) for ai_list_pick_floor_a;
//   - 16 / 20 (+300): ai_list_pick_floor_b;
//   - 17 / 18 (+200): both halved;
//   - else the dive (+200) halved.
//   Then the dive chance for 30% ai_decide_ring_edge(2) or ai_list_pick_floor_b; the go-out chance
//   (zeroed when the count-out, option 0x800A4050 1 / 2, is down to its trait +38 margin 0x801525C8 /
//   0x801525D4) for 43 unless 36 / 37 were recent.
// - Otherwise (the tail): the trait +39 chance (0x801527EC) for 59 (not with meter_flags 0x02), else the
//   weighted list 0x801527B8.
// No Mercy: ai_decide_ring_vs_floor (0x800F2BBC). Rule 0x04 skips to the tail (not in No Mercy); the
// legal test is role_flags 0x08 (No Mercy 0x10); the partner test is partner_hold_flags 0x03 (No Mercy
// 0xC0); the tag count reads place_action_flags 0x20 (No Mercy location 0x04) under type 0x200 (No Mercy
// 0x2000); the go-out bonus is under rule 0x100 (No Mercy 0x4000); a carried opponent is situation 43 (No
// Mercy 38); the lying case is 20 (No Mercy 19, which falls to the default here); the
// ai_history_count test is inlined as a plain count that is never negative (dead code, as No Mercy's
// mode-1 call). Modes 43 / 51 / 35 / 54 / 59 and recent 36 / 37 (No Mercy 36 / 41 / 32 / 44 / 49 and
// 33 / 34); tables and globals at this game's addresses.
void ai_decide_ring_vs_floor() {
    if (ai_decide_tag())
        return;
    if (!(g_match_rules & match_rules::InRingOnly)) {
        Wrestler *w = g_ai_self;
        if (!(w->role_flags & role_flags::Legal) && !(g_ai_opp->role_flags & role_flags::Legal)) {
            if (!(w->partner_hold_flags & hold_flags::InHold)) {
                ai_set_mode(ai_mode::LeaveRingThroughRopes);
                return;
            }
            ai_set_mode(chance_check(500) ? ai_mode::WalkTowardOpponent : ai_mode::WaitAndWatch);
            return;
        }
        if (g_match_type & match_type::Tag) {
            s32 n_on_floor = 0;
            s16 self_slot = g_ai_self->slot;
            for (s32 i = 0; i < 4; i++)  // through the pointer at 0x80175A74 (g_wrestlers)
                if (i != self_slot)
                    n_on_floor += (g_wrestlers[i].place_action_flags & place_action_flags::OnFloor) != 0;
            // ai_mode_recent(36 / 37, 10), inlined in the original.
            if (n_on_floor == 3 && !ai_mode_recent(ai_mode::HeadForRing, 10) && !ai_mode_recent(ai_mode::HeadForRingAlternate, 10)) {
                ai_set_mode(ai_mode::LeaveRingThroughRopes);
                return;
            }
        }
        s32 trait_38 = mem_s8(A_AI_TRAIT_38);  // trait +38
        s32 go_out;
        if (g_match_rules & match_rules::FallsCountAnywhere)
            go_out = mem_s16(0x801527D8 + 2 * trait_38) + 150;
        else
            go_out = mem_s16(0x801527D8 + 2 * trait_38);
        s32 dive = mem_s16(0x801527CC + 2 * (s32)mem_s8(A_AI_TRAIT_38));
        if (g_ai_self->meter_flags & meter_flags::FinisherMode) {
            go_out = (s32)((f64)go_out * 1.5);
            dive = (s32)((f64)dive * 1.5);
        }
        if (g_ai_opp->meter_flags & meter_flags::FinisherMode) {
            go_out = (s32)((f64)go_out * 0.5);
            dive = (s32)((f64)dive * 0.5);
        }
        if (mem_s32(blk(0x48)) == 43 && ai_decide_vs_carried())
            return;
        // The CPU's own state history (0x80175798 + 32 x slot): how often 13 is among the first 10.
        s32 n_shove = 0;
        for (s32 i = 0; i < 10; i++)
            n_shove += mem_s16(A_STATE_HISTORY + 32u * (u32)(s32)g_ai_self->slot + 2u * (u32)i) == state::ShoveAtWallAttacker;
        if (n_shove < 0 && !(g_ai_opp->meter_flags & meter_flags::FinisherMode)) {  // ? never: the count is not negative
            ai_set_mode(ai_mode::LeaveRingThroughRopes);
            return;
        }
        s32 trait_flag = ai_trait_flag2();
        if (chance_check(mem_s32(blk(0x20)))) {  // skill
            switch (mem_s32(blk(0x48))) {  // the opponent's situation
            case 11:
                dive = 0;
                go_out = 0;
                if (g_ai_opp->opponent == g_ai_self->slot && (f64)mem_f32(blk(0x60)) < 160.0 &&
                    chance_check(mem_s16(0x801527E4 + 2 * (s32)mem_s8(A_AI_TRAIT_36)))) {  // trait +36
                    ai_set_mode(ai_mode::RunAwayFromOpponent);
                    return;
                }
                break;
            case 15:
                if (trait_flag)
                    dive += 200;
                if (chance_check(dive) && ai_list_pick_floor_a(g_ai_self->slot))
                    return;
                break;
            case 16: case 20:
                if (trait_flag)
                    dive += 300;
                if (chance_check(dive) && ai_list_pick_floor_b(g_ai_self->slot))
                    return;
                break;
            case 17: case 18:
                if (trait_flag)
                    dive += 200;
                dive /= 2;
                go_out /= 2;
                break;
            default:
                if (trait_flag)
                    dive += 200;
                dive /= 2;
                break;
            }
            if (chance_check(dive)) {
                if (chance_check(300) && ai_decide_ring_edge(2))
                    return;
                if (ai_list_pick_floor_b(g_ai_self->slot))
                    return;
            }
            s8 countout_option = mem_s8(A_COUNTOUT_OPTION);  // the count-out option
            if (countout_option == countout::Ten || countout_option == countout::Twenty) {
                s32 margin = mem_s16((countout_option == countout::Ten ? A_AI_COUNTOUT_MARGIN_10 : A_AI_COUNTOUT_MARGIN_20) + 2 * (s32)mem_s8(A_AI_TRAIT_38));
                if (!(mem_s32(A_COUNTOUT_LEFT) - margin > 0))  // g_countout_left
                    go_out = 0;
            }
            if (chance_check(go_out)) {
                if (!ai_mode_recent(ai_mode::HeadForRing, 10) && !ai_mode_recent(ai_mode::HeadForRingAlternate, 10)) {  // inlined in the original
                    ai_set_mode(ai_mode::LeaveRingThroughRopes);
                    return;
                }
            }
        }
    }
    if (chance_check(mem_s16(0x801527EC + 2 * (s32)mem_s8(A_AI_TRAIT_39))) && !(g_ai_self->meter_flags & meter_flags::Special))  // trait +39
        ai_set_mode(ai_mode::Taunt);
    else
        ai_pick_mode_weighted(0x801527B8);
}

// N64 0x80105338: mode 75 (to the corner and up) when the opponent is within the list block's
// reach (+0x58) + 50 of the corner of its own quarter and has stayed down 61+ frames (perceived, else
// a 10% roll); 1 when it did. Not:
// - from the floor (place_action_flags 0x60: sets mode 0);
// - while the CPU is legal (role_flags 0x08) with the opponent on the floor (place_action_flags 0x20) under a
//   count-out with fewer than 4 counts left;
// - with the opponent's point beyond z 528;
// - in tag matches (type 0x200), while the partner is in states 69, 71, 73, 75 or 77.
// No Mercy: ai_try_corner_climb (0x800F6524). The floor test is place_action_flags 0x60 (No Mercy location
// 0x04); the count-out test is the option byte 0x800A4050 non-zero (No Mercy bit 0x01); the z limit is
// 528 (No Mercy 530); the tag test is type 0x200 (No Mercy 0x2000) on states 69-77 odd (No Mercy
// 66-74 even); the corners are x / z pairs read through line_xz (No Mercy dist_to of Vec3s);
// the mode is 75 (No Mercy 65).
s32 ai_try_corner_climb() {
    const Wrestler *w = g_ai_self;
    if (w->place_action_flags & (place_action_flags::OnFloor | place_action_flags::RaisedPlace)) {
        ai_set_mode(ai_mode::Think);
        return 0;
    }
    if ((w->role_flags & role_flags::Legal) && (g_ai_opp->place_action_flags & place_action_flags::OnFloor) && mem_s8(A_COUNTOUT_OPTION) != countout::Off &&
        mem_s32(A_COUNTOUT_LEFT) < 4)  // the count-out option, g_countout_left
        return 0;
    if (528.0 < (f64)mem_f32(A_AI_OPP_POINT_Z))  // the opponent's point copy, z
        return 0;
    if (g_match_type & match_type::Tag) {
        s16 partner_state_offset = (s16)(g_ai_partner->state - state::CoverFromStanding);
        if ((u32)(s32)partner_state_offset < 9 && !(partner_state_offset & 1))
            return 0;
    }
    s16 opp_quarter = mem_s16(blk(0x52));  // the opponent's ring quarter
    // ? y is left unset by the asm (stack); line_xz reads only x and z.
    Vec3 corner = {mem_f32(A_RING_CORNERS + 8 * (s32)opp_quarter), 0.0f, mem_f32(A_RING_CORNERS_Z + 8 * (s32)mem_s16(blk(0x52)))};
    Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};  // ai_update's copy of its point_120
    f32 dist = line_xz(&opp_point, &corner, nullptr);
    if (!((f64)dist < (f64)mem_f32(mem_u32(blk(0x94)) + 0x58) + 50.0))  // the list block's reach
        return 0;
    if (mem_s16(blk(0x50)) < 61 && !chance_check(100))  // how long the opponent stays down, perceived
        return 0;
    ai_set_mode(ai_mode::RunToCornerAndClimb);
    return 1;
}

// N64 0x801054EC: mode 100 in the ring (where-class 0x01) when the CPU lines up (ai_line_up) with
// the move-set bit attrs +0x34 0x80000; 1 when set.
// - Against a lying opponent (situation 20) after a skill roll.
// - Or one down (perceived) longer than the trait +37 time (0x801529C4).
// No Mercy: ai_try_line_up_on_lying_opponent (0x800F66B8). The lying situation is 20 (No Mercy 19),
// the attrs word is +0x34 (No Mercy +0x38), the table 0x801529C4 and the mode 100 (No Mercy 89).
s32 ai_try_line_up_on_lying_opponent() {
    if (!(mem_u16(blk(0x8A)) & 1))
        return 0;
    if (!(u8)ai_line_up(nullptr))
        return 0;
    if (mem_s32(blk(0x48)) == 20 && chance_check(mem_s32(blk(0x20))) &&
        (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x80000)) {
        ai_set_mode(ai_mode::LineUpOnLyingOpponent);
        return 1;
    }
    if (!(mem_s16(0x801529C4 + 2 * (s32)mem_s8(A_AI_TRAIT_37)) < mem_s16(blk(0x50))))  // trait +37
        return 0;
    if (!(mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x80000))
        return 0;
    ai_set_mode(ai_mode::LineUpOnLyingOpponent);
    return 1;
}

// N64 0x80105950: a dive from the ring at the opponent on the floor near the ring (1 when it set a
// mode).
// - Kind 1 mode 72 (move bit attrs +0x34 0x200), kind 0 mode 73 (0x400), kind 2 mode 74 (0x800).
// - Not as the legal man (role_flags 0x08) with a count-out set and under 4 counts left.
// - The opponent's point within the 0x80155718 limit of the centre line on x or z and short of z 528.
// - Kinds 0 / 1 want the opponent down 31+ frames (or in situation 1), and against a downed one (15)
//   the move set's word (+0x215C / +0x213C) without bit 0x2000000.
// No Mercy: ai_decide_ring_edge (0x800F6B20). The count-out test is the setting byte 0x800A4050
// being non-zero (No Mercy bit 0x01 of its setting); the centre-line limit is the f64 at 0x80155718
// (not annotated; No Mercy 230.0); the z limit is 528 (No Mercy 530); the move bits are at attrs
// +0x34 (No Mercy +0x38), same masks; the move-set words are +0x215C / +0x213C (No Mercy +0x2588 /
// +0x2564); modes 72 / 73 / 74 (No Mercy 62 / 63 / 64).
s32 ai_decide_ring_edge(s32 kind) {
    if ((g_ai_self->role_flags & role_flags::Legal) && mem_s8(A_COUNTOUT_OPTION) != countout::Off && mem_s32(A_COUNTOUT_LEFT) < 4)  // count-out setting, g_countout_left
        return 0;
    // the f64 at 0x80155718 is 230.0 (read from the image; not annotated by the disassembler)
    f64 limit = 230.0;
    // the opponent's point copy (0x80175B40, No Mercy's A_AI_OPP_POINT): x, then z
    if (!((f64)absf(mem_f32(A_AI_OPP_POINT)) < limit) && !((f64)absf(mem_f32(A_AI_OPP_POINT_Z)) < limit))
        return 0;
    if (!((f64)mem_f32(A_AI_OPP_POINT_Z) < 528.0))
        return 0;
    s32 mode;
    if (kind == 1) {
        if (mem_s16(blk(0x50)) < 31 && mem_s32(blk(0x48)) != 1)  // the opponent's down time / situation
            return 0;
        if (!(mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x200))
            return 0;
        if (mem_s32(blk(0x48)) == 15 && (mem_u32(mem_u32(blk(0x90)) + 0x213C) & 0x2000000))  // downed; the move set
            return 0;
        mode = ai_mode::GoOutsideToOpponent;
    } else if (kind < 2) {
        if (kind != 0)
            return 0;
        if (mem_s16(blk(0x50)) < 31 && mem_s32(blk(0x48)) != 1)
            return 0;
        if (!(mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x400))
            return 0;
        if (mem_s32(blk(0x48)) == 15 && (mem_u32(mem_u32(blk(0x90)) + 0x215C) & 0x2000000))
            return 0;
        mode = ai_mode::WalkToEdgeAndDive;
    } else {
        if (kind != 2)
            return 0;
        if (!(mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x800))
            return 0;
        mode = ai_mode::WalkToEdgeAndDiveAlternate;
    }
    ai_set_mode(mode);
    return 1;
}

// N64 0x801075B4: 1 when the CPU can line up with the opponent against a ring side.
// - The side behind the CPU, away from the opponent (dir8_to / 2, ^ 2), is more than 60 + 7 x walk_speed away
//   (ai_side_distance).
// - From the CPU's spot on that side's edge (x or z at +-230) the opponent lies within 227 of the
//   side's direction (0x80153C20) and within the list block's reach (+0x68) + 50.
// - out (when given) gets the side and the frames to walk there.
// No Mercy: ai_line_up (0x800F8594). walk_speed is called (self, null, 2); the side directions are
// at 0x80153C20 (No Mercy 0x8014D1E8); the list block is AI block +0x94; side 3 is its own case and a
// side outside 0-3 leaves the edge point unwritten (No Mercy: the default is side 3), and the edge's
// y is never written (No Mercy zeroes it). Otherwise no difference found.
s32 ai_line_up(s32 *out) {
    f32 speed = walk_speed(g_ai_self, nullptr, 2);
    f32 min_dist = (f32)((f64)(speed * 7.0f) + 60.0);
    // ai_update's copies of the CPU's and the opponent's point_120 (No Mercy A_AI_SELF_POINT / A_AI_OPP_POINT)
    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
    Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
    s32 side = (dir8_to(&self_point, &opp_point) / 2) ^ 2;  // dir8_to
    f32 side_dist = ai_side_distance(side, &self_point);  // the distance to that side
    if (!(min_dist < side_dist))
        return 0;
    // ? the original never writes the edge point's y (stack left as it was), nor x / z for a side
    // outside 0-3; zero here.
    Vec3 edge = {0.0f, 0.0f, 0.0f};
    switch (side) {
    case 0: edge.x = mem_f32(A_AI_SELF_POINT); edge.z = 230.0f; break;
    case 1: edge.x = 230.0f; edge.z = mem_f32(A_AI_SELF_POINT_Z); break;
    case 2: edge.x = mem_f32(A_AI_SELF_POINT); edge.z = -230.0f; break;
    case 3: edge.x = -230.0f; edge.z = mem_f32(A_AI_SELF_POINT_Z); break;
    default: break;
    }
    s32 rel[4];  // dx, xz length, dz (f32) and the angle (s32)
    f32 dist = line_xz(&edge, &opp_point, rel);
    if (abs_i(angle_diff(rel[3], mem_s32(A_SIDE_IN_ANGLES + 4u * (u32)side))) >= 227)  // angle_diff to the side's direction
        return 0;
    if (!((f64)dist < (f64)mem_f32(mem_u32(blk(0x94)) + 0x68) + 50.0))  // the list block's reach
        return 0;
    if (out) {
        out[0] = side;
        out[1] = (s32)(((f64)side_dist - 60.0) / (f64)speed);
    }
    return 1;
}

// N64 0x801088F8: the slot's second CPU list (count 0x8016C022 + 12 x slot, entries 0x80175AC0 + 32 x
// slot: moves 209-216, the strikes on a downed opponent); 1 when it set a mode. A favourite at 40%
// (always when there is nothing else), else another entry: 209 / 210 / 213 / 214 mode 25 (or 58,
// walk up, when the AI block's +0x84 is under its +0x68), 211 / 212 / 215 / 216 mode 87.
// No Mercy: ai_list_pick_a (0x800F96CC). The list addresses differ (No Mercy 0x801594E2 /
// 0x8016B940); modes 25 / 58 / 87 (No Mercy 22 / 48 / 77). Otherwise no difference found.
s32 ai_list_pick_a(s32 slot) {
    s32 count = mem_s16(A_AI_LIST_A_COUNT + 12u * (u32)slot);
    s32 fav[8], rest[8];
    s32 fav_count = ai_list_filter(count, fav, rest, A_AI_LIST_A + 32u * (u32)slot);
    s32 rest_count = count - fav_count;
    auto act = [](s32 move) -> s32 {
        switch (move) {
        case 209: case 210: case 213: case 214:
            // No Mercy's StrikeDownedOpponent (25) / WalkToDownedOpponent (58), by AI block +0x84 vs +0x68
            ai_set_mode(mem_f32(blk(0x84)) < mem_f32(blk(0x68)) ? ai_mode::WalkToDownedOpponent : ai_mode::StrikeDownedOpponent);
            return 1;
        case 211: case 212: case 215: case 216:
            ai_set_mode(ai_mode::CLeftOrStrikeAtDownedOpponentVariant1);
            return 1;
        default:
            return 0;
        }
    };
    if (fav_count != 0 && chance_check(rest_count == 0 ? 1000 : 400) && act(fav[VP_REM(rand_pool_next(), fav_count)]))
        return 1;
    if (rest_count <= 0)
        return 0;
    return act(rest[VP_REM(rand_pool_next(), rest_count)]);
}

// N64 0x80108CB0: the slot's third CPU list (count 0x8016C024 + 12 x slot, entries 0x8016C150 + 16 x
// slot: 261, 269, 270, 274), not at an opponent on the floor (place_action_flags 0x20); 1 when it acted. A
// favourite at 50%, else another: 269 ai_try_ground_move(1), 270 (0), 274 (2), 261 the corner climb.
// No Mercy: ai_list_pick_c (0x800F9A70). The floor test is place_action_flags 0x20 (No Mercy location 0x04);
// the list addresses differ (No Mercy 0x801594E4 / 0x80159630). Otherwise no difference found.
s32 ai_list_pick_c(s32 slot) {
    if (g_ai_opp->place_action_flags & place_action_flags::OnFloor)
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
    if (fav_count != 0 && chance_check(500) && act(fav[VP_REM(rand_pool_next(), fav_count)]))
        return 1;
    if (rest_count <= 0)
        return 0;
    return act(rest[VP_REM(rand_pool_next(), rest_count)]) ? 1 : 0;
}

// N64 0x80108FB4: in the ring (AI block +0x8A bit 0x01) against an opponent down (situation 15)
// longer than a time, with a move-set bit (attrs +0x34): kind 1 mode 102 (45 frames, 0x2000), kind 2
// mode 77 (30, 0x40000), kind 0 mode 103 (60, 0x4000); 1 when set.
// No Mercy: ai_try_ground_move (0x800F9D70). The move bits are at attrs +0x34 (No Mercy +0x38), same
// masks and times; modes 102 / 77 / 103 (No Mercy 91 / 67 / 92).
s32 ai_try_ground_move(s32 kind) {
    s32 min_down, mode;
    u32 bit;
    switch (kind) {
    case 1: min_down = 45; bit = 0x2000; mode = ai_mode::RopesAerialAtDownedOpponent; break;
    case 2: min_down = 30; bit = 0x40000; mode = ai_mode::RunAtCarriedOpponent; break;
    case 0: min_down = 60; bit = 0x4000; mode = ai_mode::GoToCorner; break;
    default: return 0;
    }
    if (!(mem_u16(blk(0x8A)) & 1))  // where: in the ring
        return 0;
    if (mem_s32(blk(0x48)) != 15)  // the opponent's situation: down
        return 0;
    if (!(min_down < mem_s16(blk(0x50))))  // the opponent's down time
        return 0;
    if (!(mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & bit))
        return 0;
    ai_set_mode(mode);
    return 1;
}

// N64 0x80109E48: the slot's fourth CPU list (count 0x8016C026 + 12 x slot, entries 0x80175818 + 12 x
// slot: 256, 273, 278), not at an opponent on the floor (place_action_flags 0x20); 1 when it acted. A favourite
// at 50%, else another: 273 ai_try_run_at_dazed_opponent, 278 ai_try_line_up_on_lying_opponent, 256
// the corner climb.
// No Mercy: ai_list_pick_d (0x800FA920). The floor test is place_action_flags 0x20 (No Mercy location 0x04);
// the list addresses differ (No Mercy 0x801594E6 / 0x8016B620); the two pick arrays are 4 words each
// on the stack (No Mercy's decomp uses 3). Otherwise no difference found.
s32 ai_list_pick_d(s32 slot) {
    if (g_ai_opp->place_action_flags & place_action_flags::OnFloor)
        return 0;
    s32 count = mem_s16(A_AI_LIST_D_COUNT + 12u * (u32)slot);
    if (count == 0)
        return 0;
    s32 fav[4], rest[4];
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
    if (fav_count != 0 && chance_check(500) && act(fav[VP_REM(rand_pool_next(), fav_count)]))
        return 1;
    if (rest_count <= 0)
        return 0;
    return act(rest[VP_REM(rand_pool_next(), rest_count)]) ? 1 : 0;
}

// N64 0x8010A034: mode 77 against a dazed opponent (situation 16) down 31+ frames, where AI block
// +0x8A has any of 0x1011, with the move-set bit attrs +0x34 0x20000 (or, in finisher mode, meter_flags
// 0x04, the u16 attrs +0x38 0x2000); 1 when set.
// No Mercy: ai_try_run_at_dazed_opponent (0x800FAB0C). The where mask is 0x1011 (No Mercy 0x09); the
// finisher-mode bit is the u16 at attrs +0x38 0x2000 (No Mercy +0x3C 0x800), the plain bit attrs
// +0x34 0x20000 (No Mercy +0x38, same mask); mode 77 (No Mercy 67).
s32 ai_try_run_at_dazed_opponent() {
    const Wrestler *w = g_ai_self;
    if (!(mem_u16(blk(0x8A)) & 0x1011))
        return 0;
    if (mem_s32(blk(0x48)) != 16)  // the opponent's situation: dazed
        return 0;
    if (mem_s16(blk(0x50)) < 31)  // the opponent's down time
        return 0;
    if (!((w->meter_flags & meter_flags::FinisherMode) && (mem_u16(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x2000)) && !(mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x20000))
        return 0;
    ai_set_mode(ai_mode::RunAtCarriedOpponent);
    return 1;
}

// The two floor move lists' picker (ai_list_pick_floor_a / _b): no address of its own, the original
// has it inlined in both. With the opponent on the floor (place_action_flags 0x20), a chance (`fav_chance`) for
// a random favourite, else (or when it fails to act) a random other entry: 265
// ai_decide_ring_edge(1), 266 ai_decide_ring_edge(0), 268 mode 46, `climb_move` ai_try_corner_climb.
static s32 ai_list_pick_floor(s32 slot, u32 count_at, u32 list, s32 fav_chance, s32 climb_move) {
    (void)slot;
    if (!(g_ai_opp->place_action_flags & place_action_flags::OnFloor))
        return 0;
    s32 count = mem_s16(count_at);
    if (count == 0)
        return 0;
    s32 fav[4], rest[4];
    s32 fav_count = ai_list_filter(count, fav, rest, list);
    s32 rest_count = count - fav_count;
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
        if (act(fav[VP_REM(rand_pool_next(), fav_count)]))
            return 1;
    }
    if (rest_count <= 0)
        return 0;
    return act(rest[VP_REM(rand_pool_next(), rest_count)]) ? 1 : 0;
}

// N64 0x8010A0DC: the slot's fifth CPU list (count 0x8016C028 + 12 x slot, entries 0x80174F00 + 16 x
// slot: 264, 265, 266, 268) at a 40% favourite chance; 264 is the corner climb. See ai_list_pick_floor.
// No Mercy: ai_list_pick_floor_a (0x800FABB4). The floor test is place_action_flags 0x20 (No Mercy location
// 0x04); the list addresses differ (No Mercy 0x801594E8 / 0x8016B300); 268 is mode 46 (No Mercy 37).
s32 ai_list_pick_floor_a(s32 slot) {
    return ai_list_pick_floor(slot, A_AI_LIST_FLOOR_A_COUNT + 12u * (u32)slot, A_AI_LIST_FLOOR_A + 16u * (u32)slot, 400, 264);
}

// N64 0x8010A2F0: the slot's sixth CPU list (count 0x8016C02A + 12 x slot, entries 0x8016C1A0 + 16 x
// slot) at a 50% favourite chance; 263 is the corner climb. See ai_list_pick_floor.
// No Mercy: ai_list_pick_floor_b (0x800FADC8). The floor test is place_action_flags 0x20 (No Mercy location
// 0x04); the list addresses differ (No Mercy 0x801594EA / 0x80159680); 268 is mode 46 (No Mercy 37).
s32 ai_list_pick_floor_b(s32 slot) {
    return ai_list_pick_floor(slot, A_AI_LIST_FLOOR_B_COUNT + 12u * (u32)slot, A_AI_LIST_FLOOR_B + 16u * (u32)slot, 500, 263);
}

// N64 0x8010A868: at AI set-up, the slot's finisher (0x80175130 + 4 x slot) to one of 27 classes
// (0-26; some by the attribute record's +0x30 bit 0x04), and the class's u16 (0x80152DB4 + 2 x class)
// to the slot's AI block +0x8C; 0 for a move with no class.
// No Mercy: ai_finisher_class (0x800FB35C).
// - The class table differs: 25-65 is class 1, or 0 when attrs +0x30 has bit 0x04 (No Mercy always
//   1); 70-72 is class 2, or 3 with that bit (No Mercy 70 -> 2 only); 73-76 -> 4, 77-80 -> 5, 81-83
//   -> 6, 86 / 94 -> 7, 90 / 98 -> 8, 102 -> 9, 104 -> 18, 105 -> 19, 108 / 113 -> 10, 118 / 123 ->
//   11, 128 / 129 -> 12, 130 / 132 -> 13, 134 / 136 -> 14, 138 / 139 -> 15, 186 / 188 / 190 -> 16,
//   192-198 even -> 17, 200 / 202 -> 20, 205 -> 21, 256 -> 22, 257 -> 23, 273 -> 25, 275 -> 26,
//   278 -> 24 (No Mercy's map is shifted and has 26 classes).
// - The finisher is at 0x80175130 (No Mercy 0x8016B580), the class words at 0x80152DB4 (No Mercy
//   0x80145924).
// - The result goes to AI block +0x8C of 152-byte blocks at 0x8016C1E0 (No Mercy +0x84 of 176-byte
//   blocks at 0x801596C0).
void ai_finisher_class(s32 slot) {
    s32 style = -1;
    switch (mem_s32(A_AI_FINISHER + 4u * (u32)slot)) {
    case 5: case 10: case 15: case 20: style = 0; break;
    case 25: case 30: case 35: case 40: case 45: case 50: case 55: case 60: case 65:
        // The original indexes the records with the slot unchecked.
        if ((u32)slot >= 4)
            VP_UNDECOMPILED("ai_finisher_class slot outside g_wrestlers");
        style = (mem_u32(g_wrestlers[slot].attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) == 0;  // ? trait StyleShoot picks class 0
        break;
    case 70: case 71: case 72:
        // The original indexes the records with the slot unchecked.
        if ((u32)slot >= 4)
            VP_UNDECOMPILED("ai_finisher_class slot outside g_wrestlers");
        style = (mem_u32(g_wrestlers[slot].attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) ? 3 : 2;
        break;
    case 73: case 74: case 75: case 76: style = 4; break;
    case 77: case 78: case 79: case 80: style = 5; break;
    case 81: case 82: case 83: style = 6; break;
    case 86: case 94: style = 7; break;
    case 90: case 98: style = 8; break;
    case 102: style = 9; break;
    case 104: style = 18; break;
    case 105: style = 19; break;
    case 108: case 113: style = 10; break;
    case 118: case 123: style = 11; break;
    case 128: case 129: style = 12; break;
    case 130: case 132: style = 13; break;
    case 134: case 136: style = 14; break;
    case 138: case 139: style = 15; break;
    case 186: case 188: case 190: style = 16; break;
    case 192: case 194: case 196: case 198: style = 17; break;
    case 200: case 202: style = 20; break;
    case 205: style = 21; break;
    case 256: style = 22; break;
    case 257: style = 23; break;
    case 273: style = 25; break;
    case 275: style = 26; break;
    case 278: style = 24; break;
    default: break;
    }
    u32 block = A_AI_BLOCKS + 152u * (u32)slot;  // the slot's AI block
    if (style == -1)
        mem_w16(block + 0x8C, 0);
    else
        mem_w16(block + 0x8C, mem_u16(0x80152DB4 + 2u * (u32)style));  // the plan's target bits by class
}

// N64 0x8010D030: a wrestler's situation class for the CPU from its state, step and flags (ai_update
// stores the CPU's own in AI block +0x24 and its opponent's in +0x48).
// No Mercy: ai_situation (0x800FCBB0).
// - The state that keeps `prev` is 0x33 (No Mercy 0x30).
// - Most class numbers differ (this game's run to 65): running with run_flags 0x08 gives 31 / 32 (No
//   Mercy 30 / 31), the turnbuckle perch 26 (25), lying steps 4-6 20 (19), the over-the-top state 46
//   under AI flags 0x40 with place_action_flags 0x10 (No Mercy 41 with location 0x02), misc_flags 0x20 / 0x40
//   23 / 24 (22 / 23).
// - The states and their groupings follow this game's jump table (0x80155F70).
// - State 0x33 (settle) keeps `prev`; other unlisted states give 0.
// - `self` is the CPU: its own run, strike or grapple attempt reads as its own action from the first
//   step.
// - Checked last: misc_flags 0x20 makes it 23 and 0x40 24.
s32 ai_situation(const Wrestler *w, const Wrestler *self, s32 prev) {
    s32 situation = (w->state == state::SettleAfterAnimation) ? prev : 0;  // settle keeps the previous class
    switch (w->state) {  // jump table 0x80155F70 on state - 1, states 1-177
    case state::Standing: case state::ApronCornerWalk: case state::CarryAttacker:
        situation = 1;
        break;
    case state::Running: case state::RunnerHopOver:
        situation = 2;
        if (!(w->run_flags & run_flags::Whipped))
            break;
        if (w->slot == self->slot || !(w->run_flags & run_flags::ToCorner))
            situation = 3;
        else
            situation = (w->run_flags & run_flags::StrongWhip) ? 32 : 31;
        break;
    case state::RunningRopeRebound:
        situation = (w->run_flags & run_flags::Whipped) ? 3 : 4;
        break;
    case state::RunningRButtonMove:
        situation = 5;
        break;
    case state::RunningShoulderBlock: case state::RunningWeaponStrike: case state::CornerReboundStrike:
    case state::ApronStrikeIntoRing: case state::ApronStrikeDownToFloor: case state::ApronStrikeAlongApron:
    case state::StrongStrike: case state::StrikeAtRunner: case state::GetUpAttack:
    case state::WeaponSwingLight: case state::WeaponSwingHard:
    case state::BreakUpPinOrHold: case state::RunningBreakUpPinOrHold: case state::StrikeAtOpponentSlumpedInCorner:
    case state::StrikeAtOpponentHeldUpsideDown: case state::FloorStrikeAtApronOpponent:
    case state::FloorStrongStrikeAtApronOpponent: case state::RunningFloorStrikeAtApronOpponent:
    case state::StrikeFromRaisedPlaceAtFloor: case state::StrikeFromFloorAtRaisedPlace:
        situation = 8;
        break;
    case state::ApronDodge: case state::Blocking: case state::BlockHit: case state::GrappleEvade:
        situation = 14;
        break;
    case state::TurnbucklePerch:
        if (w->act_flags & (act_flags::Climbing | act_flags::Perched | act_flags::Taunting))
            situation = 26;
        break;
    case state::IrishWhipAttacker:
        situation = 29;
        break;
    case state::IrishWhipRunner:
        situation = 30;
        break;
    case state::RopesLockupPushFromRingAttacker: case state::RopesLockupPushFromApronAttacker:
        situation = 33;
        break;
    case state::RopesLockupPushFromRingDefender: case state::RopesLockupPushFromApronDefender:
        situation = 34;
        break;
    case state::RunIntoWall: case state::RunIntoBarrier: case state::RunKnockoutFall: case state::KnockedDown:
        situation = 51;
        break;
    case state::SlumpedInCorner: case state::HeldUpsideDown:
        situation = 21;
        break;
    case state::Taunt: case state::CornerTaunt:
        situation = 48;
        break;
    case state::DuckingRunner:
        situation = 63;
        break;
    case state::Strike:
        if (w->slot == self->slot || w->state_step >= 2)
            situation = 8;
        break;
    case state::WeaponGroundAttack: case state::BareHandedGroundAttack:
        situation = 9;
        break;
    case state::TechnicalKnockoutStagger: case state::PinDefender: case state::GroundGrappleDefender:
    case state::GroundHoldDefender: case state::PinFromMoveDefender: case state::LockupStruggleAttacker:
    case state::LockupStruggleDefender:
        situation = 7;
        break;
    case state::LyingDown:  // steps 0-3 15, steps 4-6 20, later steps 0
        if (w->state_step < 4)
            situation = 15;
        else if ((u16)(w->state_step - 4) < 3)
            situation = 20;
        break;
    case state::Dazed:
        situation = 16;
        break;
    case state::OffBalance: case state::GrappleDeflectDefender:
        situation = 18;
        break;
    case state::KnockedBack:
        situation = 17;
        break;
    case state::FlipDownedOpponentAttacker:
        situation = 58;
        break;
    case state::PickUpDownedOpponentAttacker:
        situation = 59;
        break;
    case state::CornerPlaceOnTopAttacker:
        situation = 22;
        break;
    case state::CoverFromStanding: case state::PinAttacker: case state::PinFromMoveAttacker:
        situation = 61;
        break;
    case state::GroundGrappleAttacker: case state::GroundHoldAttacker:
        situation = 62;
        break;
    case state::CrouchAfterGetUp:
        situation = 52;
        break;
    case state::GetUp:
        situation = 25;
        break;
    case state::GrappleAttempt:
        if (w->slot == self->slot) {
            situation = 11;
            break;
        }
        switch (w->state_step) {  // jump table 0x80156238, steps 0-8
        case 0: case 1: case 2: case 3:
            situation = 1;
            break;
        case 4: case 7: case 8:
            situation = 11;
            break;
        case 5:
            situation = 17;
            break;
        default:  // step 6, or outside 0-8: unchanged
            break;
        }
        break;
    case state::LockupAttacker:
        situation = 13;
        break;
    case state::LockupDefender:
        if (w->state_step == 2)
            situation = 6;
        break;
    case state::MoveAttacker: case state::ChainMoveAttacker: case state::CarryMoveAttacker:
        situation = 49;
        break;
    case state::MoveDefender: case state::ChainMoveDefender: case state::CarryMoveDefender:
        situation = 50;
        break;
    case state::StrikeExchangeAttacker:
        situation = 37;
        break;
    case state::StrikeExchangeDefender:
        situation = 38;
        break;
    case state::MountTackleAttacker: case state::MountFromSideAttacker:
        situation = 39;
        break;
    case state::MountTackleDefender: case state::MountFromSideDefender:
        situation = 41;
        break;
    case state::MountAttacker:
        situation = 40;
        break;
    case state::MountDefender:
        situation = 42;
        break;
    case state::MoveFollowUpDefender: case state::CatchWhippedRunnerDefender:
        situation = 12;
        break;
    case state::RunningGroundAttack:
        situation = 10;
        break;
    case state::HitWhileDown:
        situation = 15;
        break;
    case state::CaughtLegHolder:
        situation = 35;
        break;
    case state::CaughtLegHeld:
        situation = 36;
        break;
    case state::DropDown: case state::RunOffEdge:
        situation = 54;
        break;
    case state::ClimbOnto: case state::RunOntoRaisedPlace:
        situation = 53;
        break;
    case state::KnockedOverTopRope:  // under the over-the-top rule (AI flags 0x40) with place_action_flags 0x10
        if ((mem_u8(blk(0x88)) & 0x40) && (w->place_action_flags & place_action_flags::OnApron))
            situation = 46;
        break;
    case state::RunningMoveOffTheSide: case state::RopeTaunt: case state::ApronDiveMove271:
    case state::ApronDiveMove272: case state::ApronToRingMove: case state::RunningFlyingMove:
    case state::ApronDiveGenericMove87:
        situation = 27;
        break;
    case state::RopesAerial: case state::AerialAttackAtDownedOpponent:
        situation = 28;
        break;
    case state::TurnbuckleDiveMoves256And257: case state::TurnbuckleDiveMoves263And264:
    case state::TurnbuckleDiveMoves261And262: case state::TurnbuckleDiveMove279:
    case state::TurnbuckleDiveMove280:
        situation = 26;
        break;
    case state::RearHoldAttacker:
        situation = 44;
        break;
    case state::RearHoldDefender:
        situation = 45;
        break;
    case state::CarryDefender:
        situation = 43;
        break;
    case state::CrowdWeaponGrab:
        situation = 55;
        break;
    case state::SpinDazedOpponentAttacker:
        situation = 56;
        break;
    case state::LeapOverDownedOpponent: case state::RunningLeapOverDownedOpponent:
        situation = 47;
        break;
    case state::RunIn:
        situation = 57;
        break;
    case state::RunToSidePoint:
        situation = 60;
        break;
    case state::RaisedPlaceToApron:
        situation = 65;
        break;
    case state::ApronToRaisedPlace:
        situation = 64;
        break;
    case state::RaisedPlaceRopesGrappleDefender:
        situation = 6;
        break;
    case state::AgainstRopesOnRaisedPlace:
        situation = 19;
        break;
    default:
        break;
    }
    if (w->misc_flags & misc_flags::KnockdownCue)
        situation = 23;
    if (w->misc_flags & misc_flags::CornerStumble)
        situation = 24;
    return situation;
}

// N64 0x8010D374: sets the CPU's mode: AI block +0x00 = mode, its step (+0x04) and timer (+0x08) 0,
// the opponent's state noted in +0x56, mode flags (+0x88) 0x03 cleared and 0x01 set.
// No Mercy: ai_set_mode (0x800FCEB4). The mode flags are at +0x88 (No Mercy +0x80).
void ai_set_mode(s32 mode) {
    mem_w32(blk(0x00), (u32)mode);
    mem_w32(blk(0x04), 0);
    mem_w32(blk(0x08), 0);
    mem_w8(blk(0x88), mem_u8(blk(0x88)) & 0xFC);
    mem_w16(blk(0x56), (u16)g_ai_opp->state);  // the opponent's state when the mode was set
    mem_w8(blk(0x88), mem_u8(blk(0x88)) | 1);
}

// N64 0x8010DC20: 1 when b faces a: |angle_diff(the angle from a's point_120 to b's, b's facing)|
// >= 1024 (b turned within a quarter of the direction back toward a).
// No Mercy: ai_faced_by (0x800FD694). The angle is the fourth word of line_xz's out record
// (No Mercy angle_to); otherwise no difference found.
s32 ai_faced_by(const Wrestler *a, const Wrestler *b) {
    Vec4 line;  // x dx, y the distance, z dz, w the angle (an s32)
    line_xz(&a->point_120, &b->point_120, &line);
    s32 angle;
    std::memcpy(&angle, &line.w, 4);
    return abs_i(angle_diff(angle, b->facing)) >= 1024 ? 1 : 0;
}

// N64 0x8010DF54: mode 1, the grapple attempt.
// No Mercy: ai_mode_1_engage (0x800FD98C). The reply modes are 56 / 24 / 53 (No Mercy 46 / 21 / 43);
// ai_set_mode is inlined.
// - Step 0: A.
// - Step 1: while its own grapple attempt (11) runs it waits. Standing (own situation 1) within 160
//   (perceived), a skill roll: against a striker (8) mode 56, a grappler (11) 75% mode 24 (the L
//   counter) else 53.
// - Anything else (and out of reach or a failed roll): mode 0.
void ai_mode_1_engage() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        mem_w16(blk(0x0C), btn::A);  // hold A
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    s32 own_situation = mem_s32(blk(0x24));  // its own situation
    if (own_situation == 11)
        return;
    if (own_situation == 1 && (f64)mem_f32(blk(0x60)) < 160.0 && chance_check(mem_s32(blk(0x20)))) {  // perceived distance, skill
        s32 opponent_situation = mem_s32(blk(0x48));  // the opponent's situation
        if (opponent_situation == 8) {
            ai_set_mode(ai_mode::HoldBlock);
            return;
        }
        if (opponent_situation == 11) {
            ai_set_mode(chance_check(750) ? ai_mode::PressLButton : ai_mode::WaitThenGrapple);  // PressLButton: the L counter
            return;
        }
    }
    ai_set_mode(ai_mode::Think);
}

// The running counter (no address of its own: inlined in modes 3, 4 / 5, 13 and 14 / 15, as No
// Mercy's file-local ai_run_counter): a skill roll, then by rand_pool_next under 200 R (0x10), under
// 600 L (0x20), else (or on a failed roll) mode 132 (No Mercy 119, stop the run).
static void ai_run_counter() {
    if (!chance_check(mem_s32(blk(0x20)))) {  // skill
        ai_set_mode(ai_mode::StopRun);
        return;
    }
    s32 roll = rand_pool_next();
    if (roll < 200)
        mem_w16(blk(0x0C), btn::R);
    else if (roll < 600)
        mem_w16(blk(0x0C), btn::L);
    else
        ai_set_mode(ai_mode::StopRun);
}

// N64 0x8010E4F0: mode 3, a run and a running attack.
// No Mercy: ai_mode_3_run_in_and_counter (0x800FDCD8).
// - The where-class is AI block +0x8A tested with 0x8401 (No Mercy +0x82 with 0x101).
// - The rebound and counter mode is 132 (No Mercy 119).
// - The opponent test is place_action_flags 0x03 (No Mercy action_flags 0x03); ai_set_mode is inlined.
// - Step 0: not against a down opponent (15) and with where-class 0x8401: C-down (run).
// - Step 1: rebounding (4) mode 132; 5 or its own grapple attempt (11) stays; running (2) at the run's
//   step 2: within 170 (perceived) a skill roll against a striker or grappler (8 / 11) presses L;
//   within 160 of an opponent with place_action_flags 0x03 or down (15) the running counter, else A.
// - Anything else: mode 0.
void ai_mode_3_run_in_and_counter() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        if (mem_s32(blk(0x48)) == 15 || !(mem_u16(blk(0x8A)) & 0x8401)) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        mem_w16(blk(0x0C), btn::CDown);  // C-down: run
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    s32 own_situation = mem_s32(blk(0x24));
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
    if ((f64)mem_f32(blk(0x60)) < 170.0 && chance_check(mem_s32(blk(0x20)))) {
        s32 opponent_situation = mem_s32(blk(0x48));
        if (opponent_situation == 8 || opponent_situation == 11) {
            mem_w16(blk(0x0C), btn::L);  // L
            return;
        }
    }
    if (!((f64)mem_f32(blk(0x68)) < 160.0))  // the distance to the opponent
        return;
    if ((g_ai_opp->place_action_flags & 3) || mem_s32(blk(0x48)) == 15)
        ai_run_counter();
    else
        mem_w16(blk(0x0C), btn::A);  // A
}

// N64 0x8010E7A8: modes 4 / 5, a line-up and a run. Needs attrs +0x34 bits 0x1800000 and an opponent
// not down (15).
// No Mercy: ai_mode_4_line_up_and_run_in (0x800FDEB8).
// - The attribute word is +0x34 (No Mercy +0x38); the side is kept in the global 0x8015DA00 (No Mercy
//   AI block +0x9C); the return mode is +0x8E (No Mercy +0x86).
// - The detour mode is 111 (No Mercy 100) and the rebound / counter mode 132 (119); the opponent test
//   is place_action_flags 0x03 (No Mercy action_flags 0x03).
// - The side distance (ai_side_distance, No Mercy ai_side_distance) and ai_faced_by are inlined, as
//   are No Mercy's file-local line-up helpers and ai_set_mode.
// - Tables at 0x80153068 / 0x80153078 / 0x80153C50 (No Mercy 0x80145C54 / 0x80145C64 / 0x8014D218).
// - Step 0: the ring side on the CPU's side of the opponent (angle_to_side of the angle from it to the CPU,
//   kept at 0x8015DA00); with the opponent within 170 of that side 15 frames walking clear (the d-pad at
//   0x80153068 by side, or at 0x80153070 when it is within 170 of the next side, 0x80153078, too), or 45
//   frames by 0x80153068 of the facing side when the ropes already stop the CPU that way (wall_dirs);
//   else on to step 2.
// - Step 2 picks the d-pad along the side toward the opponent.
// - Step 3 walks to within 15 of its line.
// - Step 4 (by which way the opponent faces mode 4 or 5 goes on, else mode 111 with the mode noted in
//   +0x8E): C-down with the side's d-pad (0x80153C50).
// - Steps 5 / 6 wait through the rope rebound.
// - Step 7 as mode 3's run, with A within 130.
void ai_mode_4_line_up_and_run_in() {
    // ai_update's copies of the opponent's and the CPU's point_120 (No Mercy A_AI_OPP_POINT / A_AI_SELF_POINT).
    Vec3 opponent_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
    switch ((u32)mem_s32(blk(0x04))) {  // jump table 0x80156330, steps 0-7
    case 0: {
        if (!(mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x1800000)) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (mem_s32(blk(0x48)) == 15) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        Vec4 line;  // w: the angle from the opponent to the CPU (an s32)
        line_xz(&opponent_point, &self_point, &line);
        s32 angle;
        std::memcpy(&angle, &line.w, 4);
        mem_w32(0x8015DA00, (u32)angle_to_side(angle));  // the side on the CPU's side of the opponent
        s32 side = mem_s32(0x8015DA00);
        // The asm inlines ai_side_distance (230 - z / 230 - x / z + 230 / x + 230 for sides 0-3; another
        // side leaves the result register as it was: angle_to_side gives 0-3 only).
        if (170.0 < (f64)ai_side_distance(side, &opponent_point)) {
            mem_w32(blk(0x18), 0);   // the mode's own timer
            mem_w32(blk(0x04), 2);
            return;
        }
        mem_w32(blk(0x18), 15);
        u32 dpad_table = 0x80153070;  // the next side is near too
        if (170.0 < (f64)ai_side_distance(mem_s32(0x80153078 + 4u * (u32)side), &opponent_point))  // the next side
            dpad_table = 0x80153068;
        u16 dpad = mem_u16(dpad_table + 2u * (u32)mem_s32(0x8015DA00));
        mem_w16(blk(0x10), dpad);  // pending
        if ((u32)dpad & (u32)g_ai_self->wall_dirs) {
            mem_w32(blk(0x18), 45);
            mem_w16(blk(0x10), mem_u16(0x80153068 + 2u * (u32)(mem_s32(0x8015DA00) ^ 2)));
        }
        mem_w32(blk(0x04), 1);
        return;
    }
    case 1: {
        if (mem_s32(blk(0x24)) != 1) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        s32 timer = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)timer);
        if (timer <= 0)
            mem_w32(blk(0x04), 0);
        else
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // hold the pending d-pad
        return;
    }
    case 2: {
        if (mem_s32(blk(0x24)) != 1) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        s32 side = mem_s32(0x8015DA00);
        if (side == 1 || side == 3)
            mem_w16(blk(0x10), opponent_point.z < self_point.z ? btn::DDown : btn::DUp);
        else if (side == 0 || side == 2)
            mem_w16(blk(0x10), opponent_point.x < self_point.x ? btn::DLeft : btn::DRight);
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 3: {
        if (mem_s32(blk(0x24)) != 1) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        s32 side = mem_s32(0x8015DA00);
        f32 offset;
        if (side == 0 || side == 2)
            offset = absf(self_point.x - opponent_point.x);
        else if (side == 1 || side == 3)
            offset = absf(self_point.z - opponent_point.z);
        else
            // ? The original compares whatever f0 holds (angle_to_side only gives 0-3).
            VP_UNDECOMPILED("line-up side outside 0-3");
        if ((f64)offset < 15.0)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));
        return;
    }
    case 4: {
        if (mem_s32(blk(0x48)) == 15) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        mem_w16(blk(0x8E), 0);  // the mode to come back to
        s32 wanted_mode = ai_faced_by(g_ai_self, g_ai_opp) ? ai_mode::LineUpAndRunIn : ai_mode::LineUpAndRunInAlternate;  // inlined in the asm
        if (mem_s32(blk(0x00)) != wanted_mode) {
            mem_w16(blk(0x8E), (u16)mem_s32(blk(0x00)));
            ai_set_mode(ai_mode::SpinDazedOpponent);
            return;
        }
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        mem_w16(blk(0x0C), (u16)(mem_u16(A_SIDE_DPAD + 2u * (u32)mem_s32(0x8015DA00)) | btn::CDown));  // the side's d-pad + C-down
        return;
    }
    case 5: {
        s32 own_situation = mem_s32(blk(0x24));
        if (own_situation == 2)
            return;
        if (own_situation == 4)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(ai_mode::Think);
        return;
    }
    case 6: {
        s32 own_situation = mem_s32(blk(0x24));
        if (own_situation == 2)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else if (own_situation != 4)
            ai_set_mode(ai_mode::Think);
        return;
    }
    case 7: {
        s32 own_situation = mem_s32(blk(0x24));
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
        if ((f64)mem_f32(blk(0x60)) < 170.0 && chance_check(mem_s32(blk(0x20)))) {
            s32 opponent_situation = mem_s32(blk(0x48));
            if (opponent_situation == 8 || opponent_situation == 11) {
                mem_w16(blk(0x0C), btn::L);  // L
                return;
            }
        }
        if (!((f64)mem_f32(blk(0x68)) < 130.0))
            return;
        if ((g_ai_opp->place_action_flags & 3) || mem_s32(blk(0x48)) == 15)
            ai_run_counter();
        else
            mem_w16(blk(0x0C), btn::A);  // A
        return;
    }
    default:
        return;
    }
}

// N64 0x8010F68C: mode 7, holds R (0x10) for 2, 6, 10 or 14 frames: step 0, then rand_pool_next & 0xC
// + 1 more frames, then mode 0.
// No Mercy: ai_mode_7_hold_r (0x800FEA94). No difference found (ai_set_mode is inlined).
void ai_mode_7_hold_r() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        mem_w16(blk(0x0C), btn::R);
        s32 roll = rand_pool_next();
        mem_w32(blk(0x18), (u32)(roll & 0xC));  // the mode's own timer
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
    } else if (step == 1) {
        s32 timer = mem_s32(blk(0x18));
        mem_w16(blk(0x0C), btn::R);
        timer--;
        mem_w32(blk(0x18), (u32)timer);
        if (timer < 0)
            ai_set_mode(ai_mode::Think);
    }
}

// N64 0x8010FBF8: mode 13, a run with a planned attack.
// No Mercy: ai_mode_10_run_and_strike (0x800FEE64).
// - The reach is the global 0x8015DA08, written once at the end of step 0 (No Mercy AI block +0xA0,
//   zeroed first).
// - The floor-against-apron bit is where-class 0x200 at +0x8A (No Mercy 0x80 at +0x82).
// - Armed it always takes B (No Mercy R under rule 0x2000).
// - The d-pad table 0x80153C90 is indexed by the direction unmasked (No Mercy dir8_buttons masks & 7).
// - The list block is AI block +0x94 (No Mercy +0x8C); the opponent test is place_action_flags 0x05 (No Mercy
//   action_flags 0x05); the rebound / counter mode is 132 (No Mercy 119); ai_set_mode is inlined.
// - Step 0: C-down, and the follow-up in +0x10 with its reach in the global 0x8015DA08:
//   - from the floor at an opponent on the apron (where-class 0x200) B at 175;
//   - armed with no weak-opponent plan B at the list block's +0x70;
//   - else the evade direction picks a running move (list 3, the direction's d-pad added for its
//     entries 5 / 6) or, with none, list 2 (flags 1 with the plan or mode flag 0x01, else 2), the
//     reach from the list block entry.
// - Step 1: rebounding (4) mode 132; 5 / 8 stay; running (2) at the run's step 2: within 170 a skill
//   roll against a striker or grappler: armed all four d-pad bits pressed (0x0F00), else L; within
//   reach + 20 of an opponent with place_action_flags 0x05 the running counter, else the prepared input;
//   anything else mode 0.
void ai_mode_13_run_and_strike() {
    s32 step = mem_s32(blk(0x04));
    Wrestler *self = g_ai_self;
    if (step == 0) {
        f32 reach;
        mem_w16(blk(0x0C), btn::CDown);  // C-down: run
        if (mem_u16(blk(0x8A)) & 0x200) {
            mem_w16(blk(0x10), btn::B);  // B
            reach = 175.0f;
        } else if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)self->slot) == 0 && (self->weapon_flags & weapon_flags::HoldingWeapon)) {  // no weak-opponent plan, armed
            mem_w16(blk(0x10), btn::B);
            reach = mem_f32(mem_u32(blk(0x94)) + 0x70);
        } else {
            s32 dir = ai_run_strike_dir();
            s32 list_flags = (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)g_ai_self->slot) != 0 || (mem_u8(blk(0x88)) & 1)) ? 1 : 2;
            s32 entry = 0;  // ai_pick_strike_move always writes it (the original leaves the slot unset)
            if (dir == -1) {
                mem_w16(blk(0x10), ai_pick_strike_move(list_flags, 2, &entry));
            } else {
                mem_w16(blk(0x10), ai_pick_strike_move(list_flags, 3, &entry));
                if ((u32)(entry - 5) < 2)
                    mem_w16(blk(0x0C), (u16)(mem_u16(blk(0x0C)) | mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir)));
            }
            reach = mem_f32(mem_u32(blk(0x94)) + 8u * (u32)entry);
        }
        mem_wf32(0x8015DA08, reach);
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    s32 own_situation = mem_s32(blk(0x24));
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
    if (g_ai_self->state_step != 2)
        return;
    if ((f64)mem_f32(blk(0x60)) < 170.0 && chance_check(mem_s32(blk(0x20)))) {
        s32 opponent_situation = mem_s32(blk(0x48));
        if (opponent_situation == 8 || opponent_situation == 11) {
            if (g_ai_self->weapon_flags & weapon_flags::HoldingWeapon)
                mem_w16(blk(0x0E), btn::DPad);  // pressed: all four d-pad bits
            else
                mem_w16(blk(0x0C), btn::L);    // L
            return;
        }
    }
    if (!((f64)mem_f32(blk(0x68)) < (f64)mem_f32(0x8015DA08) + 20.0))
        return;
    if (g_ai_opp->place_action_flags & (place_action_flags::Busy | place_action_flags::Aerial))
        ai_run_counter();
    else
        mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // the prepared input
}

// N64 0x801100D8: modes 14 / 15, a side-step off the line, then a run and a strike.
// No Mercy: ai_mode_11_side_step_and_run (0x800FF288).
// - The distance from the centre is line_xz from a zero point (No Mercy vec2_len) and the centre's
//   direction dir8_to from it (No Mercy angle_dir8(vec_xz_angle)).
// - The reach is the global 0x8015DA0C, not cleared in step 0 (No Mercy AI block +0xA0, cleared).
// - The mode tested is 14 (No Mercy 11); the list block is AI block +0x94 (No Mercy +0x8C).
// - The opponent test is place_action_flags 0x05 (No Mercy action_flags 0x05); the rebound / counter mode is 132 (No
//   Mercy 119); ai_set_mode is inlined.
// - The side-step: the d-pad for the 8-way direction from the opponent to the CPU, turned a quarter
//   either way 50 / 50 when that points within 768 of the CPU's own direction from the ring's centre
//   while more than 150 from it.
// - Past 185: C-down and a strike: 14 B (reach the list block's +0x18), 15 A + B (+0x20), the reach in
//   the global 0x8015DA0C.
// - On the run: L at a striker or grappler within 170 after a skill roll, the strike within
//   reach + 25, or at an opponent with place_action_flags 0x05 the running counter.
void ai_mode_14_side_step_and_run() {
    switch (mem_s32(blk(0x04))) {
    case 0: {
        // ai_update's copies of the opponent's and the CPU's point_120.
        Vec3 opponent_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
        Vec3 origin = {0.0f, 0.0f, 0.0f};  // the original sets x and z only; line_xz / dir8_to read x / z
        s32 dir = dir8_to(&opponent_point, &self_point);  // the 8-way direction from the opponent to the CPU
        if (150.0 < (f64)line_xz(&origin, &self_point, nullptr)) {
            s32 centre_dir = dir8_to(&origin, &self_point);
            // 0x80153C70: the angle of each of the eight directions (No Mercy A_DIR8_ANGLES)
            if (abs_i(angle_diff(mem_s32(A_DIR8_ANGLES + 4u * (u32)centre_dir),
                                 mem_s32(A_DIR8_ANGLES + 4u * (u32)dir))) < 768)
                dir = (dir + (chance_check(500) ? 2 : -2)) & 7;
        }
        mem_w16(blk(0x10), mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir));  // the direction's d-pad (No Mercy A_DIR8_BUTTONS)
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 1: {
        if (mem_s32(blk(0x24)) != 1) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if ((f64)mem_f32(blk(0x68)) < 185.0) {
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // keep side-stepping
            return;
        }
        f32 reach;
        u16 strike_buttons;
        if (mem_s32(blk(0x00)) == ai_mode::SideStepAndRun) {
            reach = mem_f32(mem_u32(blk(0x94)) + 0x18);
            strike_buttons = btn::B;  // B
        } else {
            reach = mem_f32(mem_u32(blk(0x94)) + 0x20);
            strike_buttons = (u16)(btn::A | btn::B);  // A + B
        }
        mem_w16(blk(0x10), strike_buttons);
        mem_wf32(0x8015DA0C, reach);
        mem_w16(blk(0x0C), btn::CDown);  // C-down: run
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 2: {
        s32 own_situation = mem_s32(blk(0x24));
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
        if (g_ai_self->state_step != 2)
            return;
        if ((f64)mem_f32(blk(0x60)) < 170.0 && chance_check(mem_s32(blk(0x20)))) {
            s32 opponent_situation = mem_s32(blk(0x48));
            if (opponent_situation == 8 || opponent_situation == 11) {
                mem_w16(blk(0x0C), btn::L);  // L
                return;
            }
        }
        if (!((f64)mem_f32(blk(0x68)) < (f64)mem_f32(0x8015DA0C) + 25.0))
            return;
        if (g_ai_opp->place_action_flags & (place_action_flags::Busy | place_action_flags::Aerial))
            ai_run_counter();
        else
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // the strike
        return;
    }
    default:
        return;
    }
}

// N64 0x801104E4: modes 16 / 17, a line-up and a running strike.
// No Mercy: ai_mode_13_line_up_and_run_in_strike (0x800FF5CC).
// - Step 0 does not clear the reach first; the side and the reach are fixed globals (0x8015DA10 /
//   0x8015DA14), not AI block +0x9C / AI_REACH.
// - No Mercy's helpers (ai_line_up_side, ai_line_up_walk_clear, ai_line_up_choose, ai_line_up_offset,
//   ai_side_distance) are inlined.
// - The target test is place_action_flags 0x05 (No Mercy action_flags 0x05); the stop-run mode is 132; the mode
//   changes are ai_set_mode inlined.
// - Step 0: the ring side behind the CPU, seen from the opponent (angle_to_side of the angle from the
//   opponent's point copy to the CPU's, kept at 0x8015DA10). With the opponent within 170 of that side
//   the CPU first walks clear for 15 frames along it (d-pad table 0x80153128, or 0x80153130 when the
//   opponent is within 170 of the next side, 0x80153138, too), or for 45 frames by 0x80153128 of the
//   opposite side when the ropes already stop it that way (wall_dirs) (step 1); else step 2.
// - Step 2: the d-pad along the side to the opponent.
// - Step 3: within 15 of it across the side, C-down plus the side's d-pad (0x80153C50), then B (16) or
//   A + B (17) pending and the list's reach (list block +0x28 / +0x30) kept at 0x8015DA14.
// - Steps 4-6 wait off the ropes; running at the opponent: L at a striker (8 / 11) within 170 after a
//   skill roll; within the reach + 25 the pending input, or at a target with place_action_flags 0x05 a skill
//   roll for R (20%) or L (40%), else mode 132.
void ai_mode_16_line_up_and_run_in_strike() {
    // The gap between the opponent's point copy (0x80175B40) and ring side `side`, in double:
    // No Mercy's ai_side_distance, inlined here (no address of its own).
    auto side_gap = [](s32 side) -> f32 {
        switch (side) {
        case 0: return (f32)(230.0 - (f64)mem_f32(A_AI_OPP_POINT_Z));
        case 1: return (f32)(230.0 - (f64)mem_f32(A_AI_OPP_POINT));
        case 2: return (f32)((f64)mem_f32(A_AI_OPP_POINT_Z) + 230.0);
        case 3: return (f32)((f64)mem_f32(A_AI_OPP_POINT) + 230.0);
        default:
            // ? The original leaves f20 / f22 (callee-saved) as its caller had them.
            VP_UNDECOMPILED("side outside 0-3: the gap is a stale f20 / f22");
        }
    };
    switch (mem_s32(blk(0x04))) {  // jump table 0x80156418
    case 0: {
        // ai_update's copies of the opponent's and the CPU's point_120 (No Mercy A_AI_OPP_POINT /
        // A_AI_SELF_POINT).
        Vec3 opponent_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
        Vec4 line;  // x dx, y the distance, z dz, w the angle (an s32)
        line_xz(&opponent_point, &self_point, &line);
        s32 angle;
        std::memcpy(&angle, &line.w, 4);
        s32 side = angle_to_side(angle);
        mem_w32(0x8015DA10, (u32)side);  // the line-up side (No Mercy's AI block +0x9C)
        if (170.0 < (f64)side_gap(side)) {
            mem_w32(blk(0x18), 0);  // the mode timer
            mem_w32(blk(0x04), 2);  // on to the line-up
            return;
        }
        mem_w32(blk(0x18), 15);
        s32 next_side = mem_s32(0x80153138 + 4u * (u32)mem_s32(0x8015DA10));  // the next side round
        f32 next_gap = side_gap(next_side);
        s32 stored_side = mem_s32(0x8015DA10);
        u32 dpad_table = (170.0 < (f64)next_gap) ? 0x80153128 : 0x80153130;
        u16 dpad = mem_u16(dpad_table + 2u * (u32)stored_side);
        mem_w16(blk(0x10), dpad);  // the pending buttons
        if (dpad & (u32)g_ai_self->wall_dirs) {
            mem_w32(blk(0x18), 45);
            mem_w16(blk(0x10), mem_u16(0x80153128 + 2u * (u32)(stored_side ^ 2)));
        }
        mem_w32(blk(0x04), 1);
        return;
    }
    case 1:
        // Walks clear for the timer, then chooses again.
        if (mem_s32(blk(0x24)) == 1) {  // standing
            s32 timer = mem_s32(blk(0x18)) - 1;
            mem_w32(blk(0x18), (u32)timer);
            if (timer > 0)
                mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // hold the pending d-pad
            else
                mem_w32(blk(0x04), 0);
            return;
        }
        ai_set_mode(ai_mode::Think);  // inlined in the original
        return;
    case 2: {
        // The d-pad along the side toward the opponent.
        if (mem_s32(blk(0x24)) != 1) {
            ai_set_mode(ai_mode::Think);  // inlined
            return;
        }
        s32 side = mem_s32(0x8015DA10);
        if (side == 0 || side == 2)
            mem_w16(blk(0x10), mem_f32(A_AI_OPP_POINT) < mem_f32(A_AI_SELF_POINT) ? btn::DLeft : btn::DRight);
        else if (side == 1 || side == 3)
            mem_w16(blk(0x10), mem_f32(A_AI_OPP_POINT_Z) < mem_f32(A_AI_SELF_POINT_Z) ? btn::DDown : btn::DUp);
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 3: {
        if (mem_s32(blk(0x24)) != 1) {
            ai_set_mode(ai_mode::Think);  // inlined
            return;
        }
        s32 side = mem_s32(0x8015DA10);
        f32 gap;
        if (side == 0 || side == 2)
            gap = absf(mem_f32(A_AI_SELF_POINT) - mem_f32(A_AI_OPP_POINT));
        else if (side == 1 || side == 3)
            gap = absf(mem_f32(A_AI_SELF_POINT_Z) - mem_f32(A_AI_OPP_POINT_Z));
        else
            // ? The original compares a stale f0 (absf is skipped).
            VP_UNDECOMPILED("side outside 0-3: the offset is a stale f0");
        if (!((f64)gap < 15.0)) {
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // keep walking along the side
            return;
        }
        // C-down plus the d-pad toward the side.
        mem_w16(blk(0x0C), (u16)(mem_u16(A_SIDE_DPAD + 2u * (u32)mem_s32(0x8015DA10)) | btn::CDown));
        f32 reach;
        u16 pending_buttons;
        if (mem_s32(blk(0x00)) == ai_mode::LineUpAndRunInWithStrike) {
            reach = mem_f32(mem_u32(blk(0x94)) + 0x28);  // the slot's list block (No Mercy's AI_LISTS)
            pending_buttons = btn::B;  // B
        } else {
            reach = mem_f32(mem_u32(blk(0x94)) + 0x30);
            pending_buttons = (u16)(btn::A | btn::B);  // A + B
        }
        mem_w16(blk(0x10), pending_buttons);
        mem_wf32(0x8015DA14, reach);  // the strike's reach (No Mercy's AI_REACH)
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 4: {
        s32 own_situation = mem_s32(blk(0x24));
        if (own_situation == 2)
            return;
        if (own_situation == 4)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(ai_mode::Think);  // inlined
        return;
    }
    case 5: {
        s32 own_situation = mem_s32(blk(0x24));
        if (own_situation == 2)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else if (own_situation != 4)
            ai_set_mode(ai_mode::Think);  // inlined
        return;
    }
    case 6: {
        s32 own_situation = mem_s32(blk(0x24));
        if (own_situation == 4) {
            ai_set_mode(ai_mode::StopRun);  // inlined; No Mercy's StopRun sits here
            return;
        }
        if (own_situation == 5 || own_situation == 8)
            return;
        if (own_situation != 2) {
            ai_set_mode(ai_mode::Think);  // inlined
            return;
        }
        if (g_ai_self->state_step != 2)
            return;
        if ((f64)mem_f32(blk(0x60)) < 170.0 && chance_check(mem_s32(blk(0x20)))) {  // perceived distance, skill
            s32 opponent_situation = mem_s32(blk(0x48));  // the opponent's situation
            if (opponent_situation == 8 || opponent_situation == 11) {
                mem_w16(blk(0x0C), btn::L);  // L
                return;
            }
        }
        if (!((f64)mem_f32(blk(0x68)) < (f64)mem_f32(0x8015DA14) + 25.0))  // the distance
            return;
        if (!(g_ai_opp->place_action_flags & (place_action_flags::Busy | place_action_flags::Aerial))) {
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // the strike
            return;
        }
        if (chance_check(mem_s32(blk(0x20)))) {
            s32 roll = rand_pool_next();
            if (roll < 200) {
                mem_w16(blk(0x0C), btn::R);  // R
                return;
            }
            if (roll < 600) {
                mem_w16(blk(0x0C), btn::L);  // L
                return;
            }
        }
        ai_set_mode(ai_mode::StopRun);  // inlined
        return;
    }
    default:
        return;
    }
}

// N64 0x801119A4: mode 24, L.
// No Mercy: ai_mode_21_counter_l (0x8010051C). The where-class mask is 0x8401 (No Mercy 0x101); the
// fallbacks are modes 52 / 53 (No Mercy GrappleEvade / WaitThenGrapple); the mode changes are
// ai_set_mode inlined.
// - Step 0 holds L.
// - Step 1: in situation 14 it waits. Standing (situation 1), the opponent within 130 (perceived) in
//   a grapple attempt (situation 11) after a skill roll: L again (mode 24) at 100%, 50% with
//   where-class 0x8401; else mode 52 (at 50%) or 53 (at 100%, never reached). Otherwise mode 0.
void ai_mode_24_counter_l() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        mem_w16(blk(0x0C), btn::L);  // L
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    s32 own_situation = mem_s32(blk(0x24));
    if (own_situation == 14)
        return;
    s32 next_mode = ai_mode::Think;
    if (own_situation == 1 && (f64)mem_f32(blk(0x60)) < 130.0 && chance_check(mem_s32(blk(0x20))) &&
        mem_s32(blk(0x48)) == 11) {
        s32 odds = (mem_u16(blk(0x8A)) & 0x8401) ? 500 : 1000;  // the where-class
        if (chance_check(odds))
            next_mode = ai_mode::PressLButton;
        else
            next_mode = odds < 750 ? ai_mode::GrappleEvade : ai_mode::WaitThenGrapple;
    }
    ai_set_mode(next_mode);  // inlined in the original
}

// N64 0x80111FE0: mode 28, the lock-up choice.
// No Mercy: ai_mode_25_lockup_choose (0x801009B0).
// - The strong test is grapple_flags 0x10000004 and 0x01 (No Mercy 0x05 both).
// - The strong path starts with the grapple_flags 0x02 / attrs +0x38 block (L or the special) and the
//   move-72 A + B roll, none of which No Mercy has.
// - The specials' bits are the u16 at attrs +0x38 (No Mercy +0x3C).
// - The corner A + B roll uses moves 139 / 129 and the open one 83 / 72 (No Mercy only the low-spirit
//   roll).
// - The L tests use grapple_flags 0x780 (No Mercy 0x700).
// - The front path has no backstage arena target and no cage C-right, and calls the ropes / finisher
//   checks only with grapple_flags 0x04; the finisher mode is 130 (No Mercy LockupReact) with d-pad table
//   0x80153C60.
// - The checks from behind are ai_lockup_rear_hold_check / ai_lockup_carry_check to modes 124 / 125.
// - Step 2 waits in situation 33 (No Mercy 32) and goes to mode 30 in 37.
// - Move records are 32 bytes with the flags at +0x1C (AI block +0x90); the mode changes are
//   ai_set_mode inlined.
// - Step 0: clears the pending stick (+0x14) and buttons and waits base +- spread frames (by size
//   class attrs +0x15 / 3: 0x80153198 / 0x801531A4; 15 +- 7 against a finisher-mode opponent; 10%
//   15 +- 5).
// - Step 1 (still locked up, 13) when the wait is over (with the weak-opponent plan ai_lockup_special
//   comes first, and nothing below runs if it acts):
//   - A strong grapple (grapple_flags 0x10000004 and 0x01): with grapple_flags 0x02 and attrs +0x38 0xC0000 bits
//     0x80000 L (step 3; grapple_flags 0x780 clear), 0xC0000 a 20% L, else the special (stick 80) when
//     grapple_flags 0x700 is clear; with attrs +0x38 0x30000 == 0x20000 (grapple_flags 0x780 clear) A + B by a
//     50% roll on move 72's favourite flag, else L; then 20% L with both or neither special (attrs
//     +0x38 0x01 / 0x02); corner
//     (grapple_flags 0x100) A + B by move 139 / 129's favourite flag (50%) or 10% at an opponent under 10
//     spirit, else the special by attrs +0x38 bit 0x100 / 0x80 (rear / front) or mode 29; apron
//     0x200 / 0x400 the special by bit 0x200 / 0x400 or A; in the open with trait StyleHybrid 70% B;
//     then A + B by move 83 / 72 (rear / front) or low spirit, the special by bit 0x02 / 0x01, or 29.
//   - Otherwise: 10% L (step 3; grapple_flags 0x780 clear); in the corner from the front 30% (by moves
//     178 / 179 / 204) else 10% L and mode 0; across the ropes (0x600) C-down (30%, 15%
//     strong-handed) or A; in the corner (0x100) from the front with AI flags 0x10 a 5% C-down (not
//     with 0x04), else 29; from the front with AI flags 0x10: with grapple_flags 0x04 the ropes
//     (ai_lockup_ropes) and the corner finisher (ai_lockup_finisher: mode 130); without 0x04 7.5% a
//     free direction (0x80153C90); 25% a push (ai_lockup_dir_move, 0x80153C50); then from the front
//     with 0x04 and trait StyleHybrid 70% B, else 29; from behind ai_lockup_rear_hold_check (mode 124),
//     ai_lockup_carry_check (125), else 29.
// - Step 2: pushes the pending stick and presses / holds the pending buttons while locked up
//   (situation 33 waits, 37 goes to mode 30).
// - Steps 3 / 4 wait out the side switch (state_step 10 and back).
void ai_mode_28_lockup_choose() {
    Wrestler *self = g_ai_self;
    // The record flags of move `move_id` in the CPU's move set (AI block +0x90, 32-byte records);
    // read inline by the original (no address of its own).
    auto move_flags = [](s32 move_id) { return mem_u32(mem_u32(blk(0x90)) + 32u * (u32)move_id + 0x1C); };
    auto next_step = []() { mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1)); };
    auto pend = [&](u16 buttons) {
        mem_w16(blk(0x10), buttons);  // the pending buttons
        next_step();
    };
    auto special = [&]() {
        mem_w8(blk(0x14), 80);  // the pending stick: up (the special)
        next_step();
    };
    auto press_l = []() {
        mem_w16(blk(0x0E), btn::L);  // L, pressed and held: the side switch
        mem_w16(blk(0x0C), btn::L);
        mem_w32(blk(0x04), 3);
    };
    switch (mem_s32(blk(0x04))) {  // jump table 0x801564D8
    case 0: {
        mem_w8(blk(0x14), 0);
        mem_w16(blk(0x10), 0);
        s32 base = 15, spread;
        if (g_ai_opp->meter_flags & meter_flags::FinisherMode) {  // a finisher-mode opponent
            spread = 7;
        } else {
            s32 size_class = (s8)(mem_s8(self->attrs + offsetof(WrestlerAttrs, weight_class)) / 3);  // the size class
            base = mem_s16(0x80153198 + 2u * (u32)size_class);
            spread = mem_s16(0x801531A4 + 2u * (u32)size_class);
            if (chance_check(100)) {
                base = 15;
                spread = 5;
            }
        }
        s32 roll = rand_pool_next();
        // (2 x spread == 0 traps in the original.)
        s32 offset = VP_REM(roll, 2 * spread);
        next_step();
        mem_w32(blk(0x18), (u32)(base + offset - spread));
        return;
    }
    case 1: {
        if (mem_s32(blk(0x24)) != 13) {  // no longer locked up
            ai_set_mode(ai_mode::Think);  // inlined
            return;
        }
        s32 timer = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)timer);
        if (timer >= 0)
            return;
        if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)self->slot) != 0 && ai_lockup_special() != 0)  // the weak-opponent flag
            return;
        u32 flags = self->grapple_flags;
        if ((flags & (grapple_flags::Strong | grapple_flags::StrongTrait)) && (flags & grapple_flags::FinisherMode)) {
            // A strong grapple (or the attrs trait) started in finisher mode.
            if (flags & grapple_flags::FinisherTauntBoost) {
                if ((mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0xC0000) == 0x80000 &&
                    !(flags & (grapple_flags::Rear | grapple_flags::CornerSlumped | grapple_flags::AcrossRopes))) {
                    press_l();
                    return;
                }
                if ((mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0xC0000) == 0xC0000 && chance_check(200) &&
                    !(self->grapple_flags & (grapple_flags::Rear | grapple_flags::CornerSlumped | grapple_flags::AcrossRopes))) {
                    press_l();
                    return;
                }
                if (!(self->grapple_flags & (grapple_flags::CornerSlumped | grapple_flags::AcrossRopes))) {
                    special();
                    return;
                }
            }
            if ((mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x30000) == 0x20000 &&
                !(self->grapple_flags & (grapple_flags::Rear | grapple_flags::CornerSlumped | grapple_flags::AcrossRopes))) {
                if (!(move_flags(72) & 0x8000) || !chance_check(500)) {
                    press_l();
                    return;
                }
                pend(btn::A | btn::B);  // A + B
                return;
            }
            u16 specials = mem_u16(self->attrs + offsetof(WrestlerAttrs, has_move_b));  // the specials allowed (the high half of the word)
            bool ruled_out = (!(specials & 1) || !(specials & 2)) && (mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x30000);
            if (!ruled_out && chance_check(200) &&
                !(self->grapple_flags & (grapple_flags::Rear | grapple_flags::CornerSlumped | grapple_flags::AcrossRopes))) {
                press_l();
                return;
            }
            u32 strong_flags = self->grapple_flags;
            if (strong_flags & grapple_flags::CornerSlumped) {  // in the corner
                s32 odds = 0;
                if (strong_flags & grapple_flags::Rear) {
                    if (move_flags(139) & 0x8000)
                        odds = 500;
                } else if (move_flags(129) & 0x8000) {
                    odds = 500;
                }
                if (odds == 0 && mem_s16(blk(0x4E)) < 10)  // the opponent's perceived spirit
                    odds = 100;
                if (chance_check(odds)) {
                    pend(btn::A | btn::B);
                    return;
                }
                if (mem_u16(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & ((self->grapple_flags & grapple_flags::Rear) ? 0x100 : 0x80))
                    special();
                else
                    ai_set_mode(ai_mode::LockupPressMove);  // the lock-up move (inlined)
                return;
            }
            if (strong_flags & grapple_flags::DefenderOnApron) {
                if (mem_u16(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x200)
                    special();
                else
                    pend(btn::A);  // A
                return;
            }
            if (strong_flags & grapple_flags::AttackerOnApron) {
                if (mem_u16(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x400)
                    special();
                else
                    pend(btn::A);
                return;
            }
            if ((mem_u32(self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleHybrid) && !(strong_flags & grapple_flags::Rear) && chance_check(700)) {
                pend(btn::B);  // B
                return;
            }
            s32 odds = 0;
            if (self->grapple_flags & grapple_flags::Rear) {
                if (move_flags(83) & 0x8000)
                    odds = 500;
            } else if (move_flags(72) & 0x8000) {
                odds = 500;
            }
            if (odds == 0 && mem_s16(blk(0x4E)) < 10)
                odds = 100;
            if (chance_check(odds)) {
                pend(btn::A | btn::B);
                return;
            }
            if (mem_u16(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & ((self->grapple_flags & grapple_flags::Rear) ? 2 : 1))
                special();
            else
                ai_set_mode(ai_mode::LockupPressMove);  // inlined
            return;
        }
        if (chance_check(100) && !(self->grapple_flags & (grapple_flags::Rear | grapple_flags::CornerSlumped | grapple_flags::AcrossRopes))) {
            press_l();
            return;
        }
        if ((self->grapple_flags & (grapple_flags::Rear | grapple_flags::CornerSlumped)) == grapple_flags::CornerSlumped) {  // in the corner, from the front
            u32 move_set = mem_u32(blk(0x90));
            s32 odds = ((mem_u32(move_set + 32u * 178 + 0x1C) & 0x8000) ||
                        (mem_u32(move_set + 32u * 179 + 0x1C) & 0x8000) ||
                        (mem_u32(move_set + 32u * 204 + 0x1C) & 0x8000))
                           ? 300
                           : 100;
            if (chance_check(odds)) {
                mem_w16(blk(0x0E), btn::L);
                mem_w16(blk(0x0C), btn::L);
                ai_set_mode(ai_mode::Think);  // inlined
                return;
            }
        }
        u32 flags_now = self->grapple_flags;
        if (flags_now & grapple_flags::AcrossRopes) {  // across the ropes
            if (chance_check((flags_now & grapple_flags::Strong) ? 150 : 300))
                pend(btn::CDown);  // C-down
            else
                pend(btn::A);  // A
            return;
        }
        if (flags_now & grapple_flags::CornerSlumped) {  // in the corner
            if (!(flags_now & grapple_flags::Rear) && (mem_u8(blk(0x88)) & 0x10) &&
                chance_check((flags_now & grapple_flags::Strong) ? 0 : 50)) {
                pend(btn::CDown);
                return;
            }
            ai_set_mode(ai_mode::LockupPressMove);  // inlined
            return;
        }
        if (!(flags_now & grapple_flags::Rear)) {  // from the front
            if (mem_u8(blk(0x88)) & 0x10) {  // the AI flags
                bool free_try = true;
                if (flags_now & grapple_flags::Strong) {
                    if (ai_lockup_ropes())
                        return;
                    s32 finisher_dir = ai_lockup_finisher();
                    if (finisher_dir != -1) {
                        mem_w16(blk(0x10), (u16)(mem_u16(A_CORNER_DPAD + 2u * (u32)finisher_dir) | btn::CDown));
                        ai_set_mode(ai_mode::LockupReact);  // inlined; No Mercy's LockupReact sits here
                        return;
                    }
                    free_try = !(self->grapple_flags & grapple_flags::Strong);
                }
                if (free_try && chance_check(75)) {
                    s32 dir = ai_lockup_free_dir();
                    pend((u16)(mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir) | btn::CDown));
                    return;
                }
                if (chance_check(250)) {
                    s32 dir = ai_lockup_dir_move();
                    pend((u16)(mem_u16(A_SIDE_DPAD + 2u * (u32)dir) | btn::CDown));
                    return;
                }
            }
            u32 front_flags = self->grapple_flags;
            if (!(front_flags & grapple_flags::Rear)) {
                if ((front_flags & grapple_flags::Strong) && (mem_u32(self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleHybrid) && chance_check(700))
                    pend(btn::B);  // B
                else
                    ai_set_mode(ai_mode::LockupPressMove);  // inlined
                return;
            }
        }
        // From behind: the hold from behind (124), the carry (125), else mode 29.
        if (ai_lockup_rear_hold_check())
            ai_set_mode(ai_mode::LockupRearHold);  // inlined
        else if (ai_lockup_carry_check())
            ai_set_mode(ai_mode::LockupCarry);  // inlined
        else
            ai_set_mode(ai_mode::LockupPressMove);  // inlined
        return;
    }
    case 2: {
        s32 own_situation = mem_s32(blk(0x24));
        if (own_situation == 33)
            return;
        if (own_situation == 13) {
            mem_w8(blk(0x13), mem_u8(blk(0x14)));  // the stick
            u16 buttons = mem_u16(blk(0x10));
            mem_w16(blk(0x0E), buttons);  // pressed
            mem_w16(blk(0x0C), buttons);  // held
            return;
        }
        if (own_situation == 37) {  // the strike exchange inside a grapple
            ai_set_mode(ai_mode::StrikeExchangeAttack);  // inlined
            return;
        }
        ai_set_mode(ai_mode::Think);  // inlined
        return;
    }
    case 3:
        if (mem_s32(blk(0x24)) != 13) {
            ai_set_mode(ai_mode::Think);  // inlined
            return;
        }
        if (self->state_step >= 10)
            next_step();
        return;
    case 4:
        if (mem_s32(blk(0x24)) != 13) {
            ai_set_mode(ai_mode::Think);  // inlined
            return;
        }
        if (self->state_step < 10)
            mem_w32(blk(0x04), 0);
        return;
    default:
        return;
    }
}

// N64 0x80112FF0: mode 29, the lock-up move.
// - Step 0 (locked up, situation 13, or in the strike exchange inside a grapple, 37): from the
//   lock-up list (ai_lockup_move_list) the planned move's buttons with the weak-opponent plan, else
//   30% the first favourite (record flag 0x8000), else a random entry, into +0x10; then step 1
//   (from 13) or 2 (from 37).
// - Step 1: pressed and held while locked up; 37 goes to mode 30; else mode 0.
// - Step 2: pressed and held in situation 37; else mode 0.
// No Mercy: ai_mode_26_lockup_press_move (0x80101590).
// - Step 0 also runs in situation 37 and picks step 2 there.
// - Step 1 goes to mode 30 in situation 37.
// - Step 2 presses in situation 37 (No Mercy: step 2 is mode 0).
// - The weak flag / planned move are at 0x801758D0 / 0x80175130 (No Mercy 0x8016B718 / 0x8016B580).
// - The move records are 32 bytes with the flags at +0x1C (AI block +0x90), read inline.
// - The mode changes are ai_set_mode inlined.
void ai_mode_29_lockup_press_move() {
    s32 step = mem_s32(blk(0x04));
    if (step == 1) {
        s32 situation = mem_s32(blk(0x24));
        if (situation == 13) {
            u16 buttons = mem_u16(blk(0x10));
            mem_w16(blk(0x0E), buttons);  // pressed
            mem_w16(blk(0x0C), buttons);  // held
            return;
        }
        if (situation == 37) {
            ai_set_mode(ai_mode::StrikeExchangeAttack);  // inlined
            return;
        }
        ai_set_mode(ai_mode::Think);  // inlined
        return;
    }
    if (step == 2) {
        if (mem_s32(blk(0x24)) == 37) {
            u16 buttons = mem_u16(blk(0x10));
            mem_w16(blk(0x0E), buttons);
            mem_w16(blk(0x0C), buttons);
            return;
        }
        ai_set_mode(ai_mode::Think);  // inlined
        return;
    }
    if (step != 0)
        return;
    u32 list = 0;  // (s16 move, u16 buttons) pairs
    s32 n = ai_lockup_move_list(&list);
    s32 situation = mem_s32(blk(0x24));
    if (situation != 13 && situation != 37) {
        ai_set_mode(ai_mode::Think);  // inlined
        return;
    }
    s32 next_step = (situation == 13) ? 1 : 2;
    s32 slot = g_ai_self->slot;
    if (mem_s8(A_AI_FINISH_PLAN + (u32)slot) != 0) {  // the weak-opponent flag
        s32 planned_move = mem_s32(A_AI_FINISHER + 4u * (u32)slot);  // the planned move
        for (s32 i = 0; i < n; i++) {
            if (mem_s16(list + 4u * (u32)i) == planned_move) {
                mem_w16(blk(0x10), mem_u16(list + 4u * (u32)i + 2));
                mem_w32(blk(0x04), (u32)next_step);
                return;
            }
        }
    } else if (chance_check(300)) {
        u32 records = mem_u32(blk(0x90));  // the move records (32 bytes)
        for (s32 i = 0; i < n; i++) {
            if (mem_u32(records + 32u * (u32)(s32)mem_s16(list + 4u * (u32)i) + 0x1C) & 0x8000) {
                mem_w32(blk(0x04), (u32)next_step);
                mem_w16(blk(0x10), mem_u16(list + 4u * (u32)i + 2));
                return;
            }
        }
    }
    s32 pick = VP_REM(rand_pool_next(), n);  // n == 0 traps in the original
    mem_w32(blk(0x04), (u32)next_step);
    mem_w16(blk(0x10), mem_u16(list + 4u * (u32)pick + 2));
}

// N64 0x8011444C: mode 32, struggling in a lock-up (own situation 6).
// - The rate: the trait +36 rate (0x801532E8), raised under 128 perceived health (x 1.15, level 3+
//   x 1.2) and more under 65 (x 1.25, level 3+ x 1.3); x 1.2 at levels 5-6 when the opponent has
//   role_flags 0x04 and is 41+ ahead in perceived health; x the trait +37 rate (0x801532D4); x skill.
// - A roll on it presses A+B+L+R (0xC030).
// - Mode 0 once out of the lock-up.
// No Mercy: ai_mode_29_grappled_struggle (0x80102404).
// - The opponent's role_flags bit is 0x04 (No Mercy 0x08).
// - The rate tables are 0x801532E8 / 0x801532D4 (No Mercy 0x80145ECC / 0x80145EB8) and the traits
//   0x80175B69 / 0x80175AB8.
// - ai_set_mode is inlined.
void ai_mode_32_grappled_struggle() {
    s16 health = mem_s16(blk(0x3C));  // its own perceived health
    f32 rate = mem_f32(0x801532E8 + 4u * (u32)(s32)mem_s8(A_AI_TRAIT_36));  // by trait +36
    if (health < 128) {
        f64 factor;
        if (health < 65)
            factor = (mem_s32(blk(0x1C)) >= cpu_level::Hard) ? 1.3 : 1.25;  // the CPU level
        else
            factor = (mem_s32(blk(0x1C)) >= cpu_level::Hard) ? 1.2 : 1.15;
        rate = (f32)((f64)rate * factor);
    }
    s32 level = mem_s32(blk(0x1C));
    if (level < 7 && level >= cpu_level::AiHard && (g_ai_opp->role_flags & role_flags::CpuControlled) && mem_s16(blk(0x4C)) - mem_s16(blk(0x3C)) >= 41)
        rate = (f32)((f64)rate * 1.2);
    f32 trait37_rate = mem_f32(0x801532D4 + 4u * (u32)(s32)mem_s8(A_AI_TRAIT_37));  // by trait +37
    rate = rate * trait37_rate;
    if (chance_check((s32)((f32)mem_s32(blk(0x20)) * rate)))  // skill
        mem_w16(blk(0x0E), btn::A | btn::B | btn::L | btn::R);
    if (mem_s32(blk(0x24)) != 6)
        ai_set_mode(ai_mode::Think);  // inlined
}

// N64 0x80114BF4: mode 35, waiting and watching.
// - Step 0: keeps the opponent's situation at 0x8015DA18 and waits 8-35 frames (rand % 28 + 8),
//   step 1.
// - Step 1 (each frame): back to mode 0 when the CPU is no longer standing, the wait runs out, it may
//   not act (wrestler_may_act), or the opponent's state has changed since the mode began.
// - While the opponent is in state 1, 27, 28 or 49 it just waits.
// - Otherwise, more than 170 away (perceived) with where-class 0x8401: a 20% roll (0 for a weapon
//   holder with trait +38 (0x80175B68) == 3 when the opponent is in situation 15) to start a running
//   attack (ai_try_running_attack(1)).
// No Mercy: ai_mode_32_wait (0x801028F0).
// - Step 0 also stores the opponent's situation at 0x8015DA18.
// - The waiting states are 1 / 27 / 28 / 49 (No Mercy 0x01 / 0x1B / 0x1C / 0x2E).
// - The team branch against a running or whipped opponent (modes 143 and the focus switch) is gone.
// - The where-class mask is 0x8401 (No Mercy 0x101); ai_set_mode is inlined.
void ai_mode_35_wait() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        mem_w32(0x8015DA18, (u32)mem_s32(blk(0x48)));  // the opponent's situation when the wait began
        s32 roll = rand_pool_next();
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        mem_w32(blk(0x18), (u32)(roll % 28 + 8));
        return;
    }
    if (step != 1)
        return;
    if (mem_s32(blk(0x24)) != 1) {
        ai_set_mode(ai_mode::Think);  // inlined
        return;
    }
    s32 timer = mem_s32(blk(0x18)) - 1;
    mem_w32(blk(0x18), (u32)timer);
    if (timer <= 0 || !wrestler_may_act(g_ai_self) || mem_s16(blk(0x56)) != g_ai_opp->state) {
        ai_set_mode(ai_mode::Think);  // inlined
        return;
    }
    s16 opp_state = mem_s16(blk(0x56));  // the opponent's state when the mode was set
    if (opp_state == state::Standing || opp_state == state::Taunt || opp_state == state::CornerTaunt || opp_state == state::TechnicalKnockoutStagger)
        return;
    if (170.0 < (f64)mem_f32(blk(0x60)) && (mem_u16(blk(0x8A)) & 0x8401)) {
        s32 chance = 200;
        if ((g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) == 3)  // armed, trait +38
            chance = (mem_s32(blk(0x48)) != 15) ? 200 : 0;
        if (chance_check(chance))
            ai_try_running_attack(1);  // N64 0x800FE854 (the asm's ai_try_running_attack)
    }
}

// N64 0x80114E30: modes 36-39, into the ring from outside; 40 / 41, onto the raised place.
// - The modes: 36 / 38 / 40 climb with C-up (36 / 38 the apron and through the ropes); 37 / 39 / 41 add
//   C-down (up the corner) and run (step 2). 36-39 aim the d-pad at the ring centre (angle_dir8_back
//   of the CPU's position), 40 / 41 go by the CPU's ring quarter, AI block +0x40 (0 far right:
//   left, 3 far left: right, else mode 0).
// - First, an illegal man in tag (mode flag 0x20) not allowed into the ring (illegal_man_may_be_in_ring)
//   stops (mode 0) on the apron (place_action_flags 0x10), turns 37 into 36 and 38 / 39 into mode 0.
// - Step 0: standing (blocking 14 waits; else mode 0).
//   - With 0x800B5D14 == 4: in zone 0 (block +0x42) mode 37 becomes 41, in another zone nearer than
//     z 290 40 / 41 become 36 / 37; mode 39 nearer than z 380, or 30% when partner_hold_flags has no
//     0x03 bit, becomes 38.
//   - Out of the fall it is mode 0; armed (weapon_flags 0x01) it drops the weapon with R unless trait
//     0x80175B68 is 3; step 1.
// - Step 1: every 32 frames the d-pad; the C-down modes hold d-pad + C-down and go to step 2.
//   - The others press C-up and hold the d-pad while standing, giving up (mode 0) on the floor
//     (place_action_flags 0x60) against an opponent working on it that dives (26 / 27), is within 170 and in
//     state 32, or strikes / grapples (8 / 11) with where-class 0x8401.
//   - Climbing (53): 35% another C-up for a legal man in 36, else step 3.
// - Step 2 (running): at the run's step 2 within 170 a skill roll against a striker or grappler holds
//   L, else the d-pad + C-down; a rebound (4) mode 132; 5 waits; climbing (53 / 54) step 3.
// - Step 3 (climbing): within 160 of a striker / grappler a skill roll for step 4 (defend) else step 5.
// - Step 4: R on the apron or against a striker, L against a grappler.
// - Step 5: waits while climbing.
// No Mercy: ai_mode_33_apron (0x80102C4C).
// - Six modes here (No Mercy two: 33 / 34 are 36 / 37): modes 38-41 and the 0x800B5D14 == 4 mode
//   changes of step 0 are new.
// - The tag check's apron bit is place_action_flags 0x10 (No Mercy location 0x02) and it also ends 38 / 39.
// - The weapon drop has no weapon_flags 0x20 test.
// - The climbing situation is 53 / 54 (No Mercy 48 / 49), the dives 26 / 27 (25 / 26), the floor bits
//   place_action_flags 0x60 (location 0x04), the legal-man bit role_flags 0x08 (0x10), the where mask 0x8401
//   (0x101), the rebound mode 132 (119), the apron-strike state 32.
// - ai_set_mode is inlined.
void ai_mode_36_apron() {
    Wrestler *w = g_ai_self;
    if ((mem_u8(blk(0x88)) & 0x20) && !illegal_man_may_be_in_ring(w->slot)) {  // the mode flags: illegal man
        if (w->place_action_flags & place_action_flags::OnApron) {  // on the apron
            ai_set_mode(ai_mode::Think);  // think
            return;
        }
        s32 mode = mem_s32(blk(0x00));
        if (mode == ai_mode::HeadForRingAlternate) {
            ai_set_mode(ai_mode::HeadForRing);
            return;
        }
        if (mode >= ai_mode::HeadForRingAlternate && mode < ai_mode::HeadForRaisedPlace) {  // 38 / 39
            ai_set_mode(ai_mode::Think);
            return;
        }
    }
    switch (mem_s32(blk(0x04))) {  // the step
    case 0: {
        s32 situation = mem_s32(blk(0x24));  // the CPU's situation
        if (situation != 1) {
            if (situation != 14)
                ai_set_mode(ai_mode::Think);
            return;
        }
        if (mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar) {  // ? a byte global (vp_aerial: lets a dive land on the 0x40 place)
            if (mem_s16(blk(0x42)) == ring_side::Far) {  // the CPU's ring zone
                if (mem_s32(blk(0x00)) == ai_mode::HeadForRingAlternate) {
                    ai_set_mode(ai_mode::HeadForRaisedPlaceAlternate);
                    return;
                }
            } else if ((f64)mem_f32(A_AI_SELF_POINT_Z) < 290.0) {  // z of the CPU's point copy (0x8016C190)
                s32 mode = mem_s32(blk(0x00));
                if (mode == ai_mode::HeadForRaisedPlace) {
                    ai_set_mode(ai_mode::HeadForRing);
                    return;
                }
                if (mode == ai_mode::HeadForRaisedPlaceAlternate) {
                    ai_set_mode(ai_mode::HeadForRingAlternate);
                    return;
                }
            }
            if (mem_s32(blk(0x00)) == ai_mode::HeadForRingFromRaisedPlaceAlternate) {
                if ((f64)mem_f32(A_AI_SELF_POINT_Z) < 380.0) {
                    ai_set_mode(ai_mode::HeadForRingFromRaisedPlace);
                    return;
                }
                if (!(w->partner_hold_flags & hold_flags::InHold) && chance_check(300)) {
                    ai_set_mode(ai_mode::HeadForRingFromRaisedPlace);
                    return;
                }
            }
        }
        if (w->end_flags & end_flags::Out) {  // out of the fall
            ai_set_mode(ai_mode::Think);
            return;
        }
        mem_w32(blk(0x18), 0);  // the mode timer
        if ((w->weapon_flags & weapon_flags::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) != 3) {  // armed; the trait byte (No Mercy trait +38)
            mem_w16(blk(0x0C), btn::R);  // hold R: drop it
            return;
        }
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 1: {
        s32 timer = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)timer);
        if (timer <= 0) {
            s32 mode = mem_s32(blk(0x00));
            if (mode >= ai_mode::HeadForRing) {
                if (mode < ai_mode::HeadForRaisedPlace) {
                    // pending: the d-pad toward the ring centre
                    mem_w16(blk(0x10), mem_u16(A_DIR8_BUTTONS + 2u * (u32)angle_dir8_back(vec_xz_angle(w->pos.x, w->pos.z))));
                } else if (mode < ai_mode::DropOffApron) {
                    s32 side = mem_s16(blk(0x40));  // the CPU's ring quarter: 0 far right, 3 far left
                    u16 dpad;
                    if (side == 0) {
                        dpad = btn::DLeft;
                    } else if (side == 3) {
                        dpad = btn::DRight;
                    } else {
                        ai_set_mode(ai_mode::Think);
                        return;
                    }
                    mem_w16(blk(0x10), dpad);
                }
            }
            mode = mem_s32(blk(0x00));
            if (mode == ai_mode::HeadForRingAlternate || mode == ai_mode::HeadForRingFromRaisedPlaceAlternate || mode == ai_mode::HeadForRaisedPlaceAlternate) {  // the C-down modes
                mem_w16(blk(0x0C), (u16)(mem_u16(blk(0x10)) | btn::CDown));  // held: d-pad + C-down
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
                return;
            }
            mem_w32(blk(0x18), 32);
        }
        s32 situation = mem_s32(blk(0x24));
        if (situation == 1) {
            mem_w16(blk(0x0E), btn::CUp);  // press C-up
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));
            if ((w->place_action_flags & (place_action_flags::OnFloor | place_action_flags::RaisedPlace)) && g_ai_opp->opponent == w->slot) {  // on the floor, the opponent on it
                s32 opp_situation = mem_s32(blk(0x48));  // the opponent's situation
                if ((u32)(opp_situation - 26) < 2) {  // diving
                    ai_set_mode(ai_mode::Think);
                    return;
                }
                if ((f64)mem_f32(blk(0x60)) < 170.0) {  // the distance to the opponent
                    if (g_ai_opp->state == state::ApronStrikeDownToFloor) {  // (No Mercy's ApronStrikeDownToFloor)
                        ai_set_mode(ai_mode::Think);
                        return;
                    }
                    if ((mem_u16(blk(0x8A)) & 0x8401) && (opp_situation == 11 || opp_situation == 8)) {  // the where-class
                        ai_set_mode(ai_mode::Think);
                        return;
                    }
                }
            }
        } else if (situation == 53) {  // climbing in
            if (mem_s32(blk(0x00)) == ai_mode::HeadForRing && (w->role_flags & role_flags::Legal) && chance_check(350))
                mem_w16(blk(0x0E), btn::CUp);
            else
                mem_w32(blk(0x04), 3);
        } else {
            ai_set_mode(ai_mode::Think);
        }
        return;
    }
    case 2: {
        s32 situation = mem_s32(blk(0x24));
        if (situation == 5)
            return;
        if (situation < 6) {
            if (situation == 2) {  // running
                if (w->state_step == 2 && (f64)mem_f32(blk(0x60)) < 170.0 && chance_check(mem_s32(blk(0x20))) &&
                    (mem_s32(blk(0x48)) == 8 || mem_s32(blk(0x48)) == 11))
                    mem_w16(blk(0x0C), btn::L);  // hold L
                else
                    mem_w16(blk(0x0C), (u16)(mem_u16(blk(0x10)) | btn::CDown));
                return;
            }
            if (situation == 4) {  // rebounding
                ai_set_mode(ai_mode::StopRun);  // (No Mercy StopRun, 119)
                return;
            }
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (situation < 55 && situation >= 53) {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        ai_set_mode(ai_mode::Think);
        return;
    }
    case 3:
        if (mem_s32(blk(0x24)) != 53) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if ((f64)mem_f32(blk(0x60)) < 160.0 && (mem_s32(blk(0x48)) == 11 || mem_s32(blk(0x48)) == 8))
            mem_w32(blk(0x04), chance_check(mem_s32(blk(0x20))) ? 4 : 5);
        return;
    case 4:
        if (mem_s32(blk(0x24)) != 53) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (w->place_action_flags & place_action_flags::OnApron) {
            mem_w16(blk(0x0C), btn::R);  // hold R
            return;
        }
        if (mem_s32(blk(0x48)) == 11)
            mem_w16(blk(0x0C), btn::L);  // L against a grapple
        if (mem_s32(blk(0x48)) == 8)
            mem_w16(blk(0x0C), btn::R);  // R against a strike
        return;
    case 5:
        if (mem_s32(blk(0x24)) != 53)
            ai_set_mode(ai_mode::Think);
        return;
    default:
        return;
    }
}

// N64 0x801155DC: mode 42, gets down off the apron to the floor.
// - Gives up under rule 0x400, under rule 0x04 while on the apron (place_action_flags 0x10), with the count-out
//   on and under 4 counts left, or the opponent in the ring (place_action_flags 0x08).
// - Step 0: C-up and the d-pad of its ring zone; standing waits, situation 54 steps on.
// - Then at an opponent grappling or striking within 160 a skill roll: L at a grapple attempt (11),
//   R at a strike (8), always R while still on the apron; else waits while in 54.
// No Mercy: ai_mode_35_drop_off_apron (0x80103120).
// - The rule 0x04 + apron test is new.
// - The count-out test is the s8 at 0x800A4050 non-zero (No Mercy A_COUNTOUT & 1).
// - The opponent-in-ring bit is place_action_flags 0x08 (No Mercy location 0x01), the apron bit place_action_flags 0x10
//   (location 0x02); the situation is 54 (No Mercy 49).
// - The d-pad table is 0x80153C50; ai_set_mode is inlined.
void ai_mode_42_drop_off_apron() {
    switch (mem_s32(blk(0x04))) {
    case 0: {
        if ((g_match_rules & match_rules::OverTheTop) || ((g_match_rules & match_rules::InRingOnly) && (g_ai_self->place_action_flags & place_action_flags::OnApron)) ||
            (mem_s8(A_COUNTOUT_OPTION) != countout::Off && mem_s32(A_COUNTOUT_LEFT) < 4) ||  // the count-out setting, g_countout_left
            (g_ai_opp->place_action_flags & place_action_flags::InRing)) {
            ai_set_mode(ai_mode::Think);  // think
            return;
        }
        mem_w16(blk(0x0E), btn::CUp);  // press C-up
        mem_w16(blk(0x0C), mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(blk(0x42))));  // its zone's d-pad
        s32 situation = mem_s32(blk(0x24));
        if (situation == 1)
            return;
        if (situation == 54)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(ai_mode::Think);
        return;
    }
    case 1: {
        if (mem_s32(blk(0x24)) != 54) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        s32 opp_situation = mem_s32(blk(0x48));
        if ((f64)mem_f32(blk(0x60)) < 160.0 && (opp_situation == 11 || opp_situation == 8))
            mem_w32(blk(0x04), chance_check(mem_s32(blk(0x20))) ? 2 : 3);
        return;
    }
    case 2:
        if (mem_s32(blk(0x24)) != 54) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (g_ai_self->place_action_flags & place_action_flags::OnApron) {
            mem_w16(blk(0x0C), btn::R);  // hold R
            return;
        }
        if (mem_s32(blk(0x48)) == 11)
            mem_w16(blk(0x0C), btn::L);
        if (mem_s32(blk(0x48)) == 8)
            mem_w16(blk(0x0C), btn::R);
        return;
    case 3:
        if (mem_s32(blk(0x24)) != 54)
            ai_set_mode(ai_mode::Think);
        return;
    default:
        return;
    }
}

// N64 0x80115E6C: modes 46 / 47, in the ring (place_action_flags 0x08) with the opponent outside (46:
// place_action_flags 0x20, 47: 0x40).
// - 46 also gives up for a legal man (role_flags 0x08) with the count-out on and under 4 counts left.
// - The opponent more than 230 out on both axes, or past z 528, ends it.
// - Step 0: the d-pad toward it while standing; once on the ropes (wall_dirs 0xF00) the side
//   matching the opponent's zone steps on, another side thinks.
// - Step 1: in the opponent's zone (and it not climbing, 53) along the ropes to within 30 of it.
// - Step 2: 47 first steps back toward the middle (x past +-140); then A and the zone's d-pad unless
//   the opponent has place_action_flags 0x01; situation 27 is step 3, which waits in it.
// No Mercy: ai_mode_37_walk (0x80103690).
// - Mode 47's opponent test (place_action_flags 0x40) and its step-2 x +-140 d-pad are new.
// - The in-ring bit is place_action_flags 0x08 (No Mercy location 0x01), the opponent's outside bit 0x20
//   (location 0x04), the count-out test the s8 at 0x800A4050 (A_COUNTOUT & 1), the legal-man bit
//   role_flags 0x08 (0x10).
// - The z limit is 528 (No Mercy 530); the climbing situation 53 (48), the leap 27 (26).
// - The opponent's A-blocking bit is place_action_flags 0x01 (No Mercy action_flags 0x01).
// - ai_dir8_to_target is inlined (dir8_to, table 0x80153C90); ai_set_mode is inlined.
void ai_mode_46_walk() {
    const Wrestler *w = g_ai_self;
    if (mem_s32(blk(0x00)) == ai_mode::DiveAtOpponentOnFloor) {
        if (!(w->place_action_flags & place_action_flags::InRing) || !(g_ai_opp->place_action_flags & place_action_flags::OnFloor)) {
            ai_set_mode(ai_mode::Think);  // think
            return;
        }
        if ((w->role_flags & role_flags::Legal) && mem_s8(A_COUNTOUT_OPTION) != countout::Off && mem_s32(A_COUNTOUT_LEFT) < 4) {  // g_countout_left
            ai_set_mode(ai_mode::Think);
            return;
        }
    } else if (!(w->place_action_flags & place_action_flags::InRing) || !(g_ai_opp->place_action_flags & place_action_flags::RaisedPlace)) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    // The opponent's point copy (0x80175B40) and the CPU's (0x8016C190).
    if ((230.0 < (f64)absf(mem_f32(A_AI_OPP_POINT)) && 230.0 < (f64)absf(mem_f32(A_AI_OPP_POINT_Z))) ||
        528.0 < (f64)mem_f32(A_AI_OPP_POINT_Z)) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    switch (mem_s32(blk(0x04))) {
    case 0: {
        if (mem_s32(blk(0x24)) != 1) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
        s32 dir = dir8_to(&self_point, &opp_point);  // dir8_to
        mem_w16(blk(0x0C), mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir));  // held: that direction's d-pad
        s32 held = w->wall_dirs;
        if (held & btn::DPad) {
            if (held & mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(blk(0x54))))  // the opponent zone's d-pad
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            else
                ai_set_mode(ai_mode::Think);
        }
        return;
    }
    case 1: {
        if (mem_s32(blk(0x24)) != 1) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        s32 zone = mem_s16(blk(0x42));
        if (zone != mem_s16(blk(0x54)) || mem_s32(blk(0x48)) == 53) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (zone == ring_side::Far || zone == ring_side::Near) {
            if ((f64)absf(mem_f32(A_AI_SELF_POINT) - mem_f32(A_AI_OPP_POINT)) < 30.0)
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            else if (mem_f32(A_AI_OPP_POINT) < mem_f32(A_AI_SELF_POINT))
                mem_w16(blk(0x0C), btn::DLeft);
            else
                mem_w16(blk(0x0C), btn::DRight);
        } else if (zone == ring_side::Right || zone == ring_side::Left) {
            if ((f64)absf(mem_f32(A_AI_SELF_POINT_Z) - mem_f32(A_AI_OPP_POINT_Z)) < 30.0)
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            else if (mem_f32(A_AI_OPP_POINT_Z) < mem_f32(A_AI_SELF_POINT_Z))
                mem_w16(blk(0x0C), btn::DDown);
            else
                mem_w16(blk(0x0C), btn::DUp);
        }
        return;
    }
    case 2: {
        s32 situation = mem_s32(blk(0x24));
        if (situation == 1) {
            if (mem_s32(blk(0x00)) == ai_mode::WalkToOpponentOnRaisedPlace) {
                f64 x = (f64)mem_f32(A_AI_SELF_POINT);
                if (140.0 < x) {
                    mem_w16(blk(0x0C), btn::DLeft);
                    return;
                }
                if (x < -140.0) {
                    mem_w16(blk(0x0C), btn::DRight);
                    return;
                }
            }
            if (!(g_ai_opp->place_action_flags & place_action_flags::Busy)) {
                u16 dpad = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(blk(0x54)));
                mem_w16(blk(0x0E), btn::A);  // press A
                mem_w16(blk(0x0C), dpad);
            }
            return;
        }
        if (situation == 27) {  // the leap
            mem_w32(blk(0x04), 3);
            return;
        }
        ai_set_mode(ai_mode::Think);
        return;
    }
    case 3:
        if (mem_s32(blk(0x24)) != 27)
            ai_set_mode(ai_mode::Think);
        return;
    default:
        return;
    }
}

// No N64 address of its own: inlined in modes 51, 54 and 55 (No Mercy's ai_avoid_outward, a static
// helper there too). More than 100 from the ring centre (line_xz from a zero point to the CPU's
// point copy) with `*dir` within 768 of the centre-to-CPU direction (the angles at 0x80153C70), turns
// it two steps one way or the other (50 / 50); returns whether it did.
static s32 ai_avoid_outward(s32 *dir) {
    // ? the asm zeroes only x and z of the stack point (y is left unset); y is 0 here.
    Vec3 centre = {0.0f, 0.0f, 0.0f};
    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
    if (!(100.0 < (f64)line_xz(&centre, &self_point, nullptr)))
        return 0;
    s32 outward = dir8_to(&centre, &self_point);  // dir8 from the centre to the CPU
    if (abs_i(angle_diff(mem_s32(A_DIR8_ANGLES + 4u * (u32)outward), mem_s32(A_DIR8_ANGLES + 4u * (u32)*dir))) >= 768)
        return 0;
    *dir = (*dir + (chance_check(500) ? 2 : -2)) & 7;
    return 1;
}

// N64 0x8011683C: mode 51, walking up to the opponent.
// - Step 0: the direction to it; away from the centre and pointing outward (ai_avoid_outward), two
//   steps aside for 5-36 frames; otherwise 40% straight, 60% a direction 2-6 steps round, for 7-38
//   frames, noting the opponent's situation at 0x8015DA1C.
// - Step 1: holds that d-pad; mode 0 when the time is up or the opponent's state changed; while it
//   is in state 1, 27, 28 or 49 it just walks; otherwise more than 170 away with where-class 0x8401,
//   a 40% roll (none for a holder of a weapon with trait 0x80175B68 at 3 when the opponent's
//   situation is 15) to start a running attack.
// No Mercy: ai_mode_41_approach (0x80104024).
// - The straight path also stores the opponent's situation (AI block +0x48) at 0x8015DA1C (No Mercy
//   stores nothing).
// - The walking states are 1 / 27 / 28 / 49 (No Mercy 1 / 27 / 28 / 46); the where mask 0x8401
//   (0x101).
// - ai_dir8_to_target, ai_running_attack_chance and ai_set_mode are inlined.
void ai_mode_51_approach() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
        s32 dir = dir8_to(&self_point, &opp_point);  // dir8_to the opponent
        if (ai_avoid_outward(&dir)) {
            mem_w16(blk(0x10), mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir));  // pending
            s32 roll = rand_pool_next();
            mem_w32(blk(0x18), (u32)((roll & 0x1F) + 5));
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        s32 turn = 0;
        if (rand_pool_next() >= 400)
            turn = rand_pool_next() % 5 + 2;
        mem_w16(blk(0x10), mem_u16(A_DIR8_BUTTONS + 2u * (u32)((dir + turn) & 7)));
        s32 roll = rand_pool_next();
        mem_w32(blk(0x18), (u32)((roll & 0x1F) + 7));
        mem_w32(0x8015DA1C, mem_u32(blk(0x48)));  // ? the opponent's situation, noted
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    s32 timer = mem_s32(blk(0x18)) - 1;
    mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
    mem_w32(blk(0x18), (u32)timer);
    s32 noted = mem_s16(blk(0x56));  // the opponent's state when the mode was set
    if (timer <= 0 || noted != g_ai_opp->state) {
        ai_set_mode(ai_mode::Think);  // think
        return;
    }
    if (noted == state::Standing || noted == state::Taunt || noted == state::CornerTaunt || noted == state::TechnicalKnockoutStagger)
        return;
    if ((f64)mem_f32(blk(0x60)) > 170.0 && (mem_u16(blk(0x8A)) & 0x8401)) {
        s32 chance = 400;
        if ((g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) == 3)
            chance = (mem_s32(blk(0x48)) != 15) ? 400 : 0;
        if (chance_check(chance))
            ai_try_running_attack(1);
    }
}

// N64 0x80116B5C: mode 52, the grapple evade: step 0 the wait (ai_evade_timer); step 1 when it runs
// out, L; step 2 back to mode 0 unless the CPU is in the evade (state 116).
// No Mercy: ai_mode_42_evade_grapple (0x801042F4). The evade state is 116 (No Mercy 0x6B); steps 0 / 1
// add one to the step (No Mercy stores 1 / 2, the same); ai_set_mode is inlined.
void ai_mode_52_evade_grapple() {
    switch (mem_s32(blk(0x04))) {
    case 0: {
        s32 timer = ai_evade_timer();
        mem_w32(blk(0x18), (u32)timer);
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 1: {
        s32 timer = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)timer);
        if (timer > 0)
            return;
        mem_w16(blk(0x0C), btn::L);  // hold L
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 2:
        if (g_ai_self->state != state::GrappleEvade)  // the grapple evade
            ai_set_mode(ai_mode::Think);  // think
        return;
    default:
        return;
    }
}

// N64 0x80116DD0: mode 54, runs (C-down) away from the opponent.
// - Step 0: the direction from the opponent, turned two steps away if that points outward from 100
//   out (ai_avoid_outward).
// - Step 1: after 8-15 frames of running (own situation 2) presses the d-pad (0xF00) and stops
//   the run (mode 132); a rebound (4) goes to mode 132 at once; anything else thinks.
// No Mercy: ai_mode_44_run_away (0x801044B8). No difference found beyond numbers: the stop-run mode
// is 132 (No Mercy 119); the direction angles are at 0x80153C70 and the d-pad table at 0x80153C90;
// ai_set_mode is inlined.
void ai_mode_54_run_away() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
        s32 dir = dir8_to(&opp_point, &self_point);  // dir8 from the opponent to the CPU
        ai_avoid_outward(&dir);
        mem_w16(blk(0x0C), (u16)(mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir) | btn::CDown));  // held: d-pad + C-down
        s32 roll = rand_pool_next();
        mem_w32(blk(0x18), (u32)((roll & 7) + 8));
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    s32 situation = mem_s32(blk(0x24));
    if (situation == 2) {  // running
        s32 timer = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)timer);
        if (timer >= 0)
            return;
        mem_w16(blk(0x0E), btn::DPad);  // press the d-pad
        ai_set_mode(ai_mode::StopRun);  // stop the run (No Mercy StopRun)
        return;
    }
    if (situation == 4) {
        ai_set_mode(ai_mode::StopRun);
        return;
    }
    ai_set_mode(ai_mode::Think);  // think
}

// N64 0x80116FE0: mode 55, backing off: the direction away from the opponent (turned aside like mode
// 51's when it points outward), held for 15-30 frames while standing; then mode 0.
// No Mercy: ai_mode_45_back_off (0x80104648). No difference found beyond addresses (direction angles
// 0x80153C70, d-pad table 0x80153C90); ai_set_mode is inlined.
void ai_mode_55_back_off() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
        s32 dir = dir8_to(&opp_point, &self_point);
        ai_avoid_outward(&dir);
        u16 dpad = mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir);
        mem_w16(blk(0x10), dpad);  // pending
        mem_w16(blk(0x0C), dpad);  // held
        s32 roll = rand_pool_next();
        mem_w32(blk(0x18), (u32)((roll & 0xF) + 15));
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    if (mem_s32(blk(0x24)) == 1) {
        s32 timer = mem_s32(blk(0x18));
        mem_w32(blk(0x18), (u32)(timer - 1));
        if (timer > 0) {
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));
            return;
        }
    }
    ai_set_mode(ai_mode::Think);  // think
}

// N64 0x80117288: mode 57, blocking a strike or a dive.
// - Step 0: against a striker (opponent situation 8) or a diver (26, or 27 when the opponent's
//   (state, step) is one of the seven pairs at 0x8015333C; otherwise 27 waits) the block timer
//   (ai_block_timer) and the joints the opponent's move hits with (its record bytes +0x0D-+0x0F: 20
//   stands for joints 9 and 17, 21 for joints 8 and 15) into the list at 0x8015DA20 (count
//   0x8015DA28); any other situation mode 0.
// - Step 1 (from the same frame): the timer counts down; at 0 against a striker R (the block);
//   against a diver, while every listed joint is still more than 50 above the CPU's joint 5 (+0x10C)
//   the timer waits, else R; anything else mode 0.
// - Step 2: mode 0 when no longer blocking (own situation 14).
// No Mercy: ai_mode_47_block_dive (0x80104860).
// - The dive situations are 26 / 27 (No Mercy 25 / 26).
// - The (state, step) table has seven pairs at 0x8015333C (No Mercy six at 0x80145ED8).
// - The joint list and its count are the globals 0x8015DA20 (bytes) / 0x8015DA28 (s32) (No Mercy in
//   the AI block).
// - A move byte 21 expands to joints 8 and 15 (No Mercy has only the 20 case).
// - The joints are 16-byte records from +0xB8, y at +4 (No Mercy 12-byte from +0x114).
// - ai_set_mode is inlined.
void ai_mode_57_block_dive() {
    s32 step = mem_s32(blk(0x04));
    const Wrestler *o = g_ai_opp;
    if (step == 0) {
        s32 opp_situation = mem_s32(blk(0x48));  // the opponent's situation
        if (opp_situation == 27) {
            s32 i;
            for (i = 0; i < 7; i++) {
                if (o->state == mem_s16(0x8015333C + 4u * (u32)i) &&
                    o->state_step == mem_s16(0x8015333E + 4u * (u32)i))
                    break;
            }
            if (i == 7)
                return;
        } else if (opp_situation != 26 && opp_situation != 8) {
            ai_set_mode(ai_mode::Think);  // think
            return;
        }
        s32 timer = ai_block_timer();
        mem_w32(0x8015DA28, 0);  // the joint count
        mem_w32(blk(0x18), (u32)timer);  // the mode timer
        for (s32 i = 0; i < 3; i++) {
            s8 joint = mem_s8(g_ai_opp->move + 0x0D + (u32)i);
            if (joint == 20) {
                mem_w8(0x8015DA20 + (u32)mem_s32(0x8015DA28), 9);
                mem_w32(0x8015DA28, (u32)(mem_s32(0x8015DA28) + 1));
                mem_w8(0x8015DA20 + (u32)mem_s32(0x8015DA28), 17);
            } else if (joint == 21) {
                mem_w8(0x8015DA20 + (u32)mem_s32(0x8015DA28), 8);
                mem_w32(0x8015DA28, (u32)(mem_s32(0x8015DA28) + 1));
                mem_w8(0x8015DA20 + (u32)mem_s32(0x8015DA28), 15);
            } else {
                mem_w8(0x8015DA20 + (u32)mem_s32(0x8015DA28), mem_u8(g_ai_opp->move + 0x0D + (u32)i));
            }
            mem_w32(0x8015DA28, (u32)(mem_s32(0x8015DA28) + 1));
        }
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        step = 1;
    }
    if (step == 1) {
        s32 timer = mem_s32(blk(0x18)) - 1;
        s32 opp_situation = mem_s32(blk(0x48));
        mem_w32(blk(0x18), (u32)timer);
        if (opp_situation == 8) {
            if (timer <= 0) {
                mem_w16(blk(0x0C), btn::R);  // held: R
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            }
            return;
        }
        if (opp_situation < 26 || opp_situation >= 28) {
            ai_set_mode(ai_mode::Think);  // think
            return;
        }
        if (timer > 0)
            return;
        s32 above = 0;
        s32 n = mem_s32(0x8015DA28);
        if (n > 0) {
            f32 self_y = wf<f32>(g_ai_self, 0x10C);  // the CPU's joint 5, y
            for (s32 i = 0; i < n; i++) {
                s32 joint = mem_s8(0x8015DA20 + (u32)i);
                // The move's joint numbers address 16-byte records at Wrestler +0xB8 (joint 1 is point_120); y at +4.
                f32 joint_y;
                std::memcpy(&joint_y, (const u8 *)o + 0xBC + 16 * joint, 4);
                if (50.0 < (f64)(f32)(joint_y - self_y))
                    above++;
            }
        }
        if (above == mem_s32(0x8015DA28)) {
            mem_w32(blk(0x18), (u32)(mem_s32(blk(0x18)) + 1));
        } else {
            mem_w16(blk(0x0C), btn::R);  // held: R
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        }
        return;
    }
    if (step == 2 && mem_s32(blk(0x24)) != 14)  // no longer blocking
        ai_set_mode(ai_mode::Think);  // think
}

// N64 0x8011789C: modes 59 / 60, a taunt.
// - Step 0: the mode timer cleared; mode 59 (not in a meter mode, meter_flags 0x06, nor with the trait
//   byte 0x80175B52 == 2) pushes the stick for a taunt (ai_stick_taunt); mode 60 needs SPECIAL
//   (meter_flags 0x02) and pushes the stick up (AI block +0x13 = 80): the taunt into finisher mode.
// - Step 1: mode 60 gives up after 60 frames; back to mode 0 when the opponent's state changed or
//   the CPU is no longer taunting (own situation 48).
// No Mercy: ai_mode_49_taunt (0x80104CDC). Modes 59 / 60 (No Mercy 49 / 50); the trait
// byte is 0x80175B52 (No Mercy kTraits[9]); the taunting situation is 48 (No Mercy 43); ai_set_mode
// is inlined.
void ai_mode_59_taunt() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        mem_w32(blk(0x18), 0);  // the mode timer
        if (mem_s32(blk(0x00)) == ai_mode::Taunt &&
            ((g_ai_self->meter_flags & (meter_flags::Special | meter_flags::FinisherMode)) || mem_s8(A_AI_TRAIT_39) == 2)) {
            ai_set_mode(ai_mode::Think);  // think
            return;
        }
        if (mem_s32(blk(0x00)) == ai_mode::TauntForFinisherMode) {
            if (!(g_ai_self->meter_flags & meter_flags::Special)) {
                ai_set_mode(ai_mode::Think);
                return;
            }
            mem_w8(blk(0x13), 80);  // stick y: up
        } else {
            ai_stick_taunt();
        }
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    if (mem_s32(blk(0x00)) == ai_mode::TauntForFinisherMode) {
        s32 timer = mem_s32(blk(0x18)) + 1;
        mem_w32(blk(0x18), (u32)timer);
        if (timer >= 61)
            ai_set_mode(ai_mode::Think);
    }
    if (mem_s16(blk(0x56)) != g_ai_opp->state)  // the opponent's state when the mode was set
        ai_set_mode(ai_mode::Think);
    if (mem_s32(blk(0x24)) != 48)
        ai_set_mode(ai_mode::Think);
}

// N64 0x80117A6C: mode 61, the running strike at an opponent in the corner (21) or whipped to it (31).
// - Step 0: within 220 (perceived) makes room, holding the d-pad away from the opponent's zone
//   (0x80153C68); beyond it step 1.
// - Step 1: C-down held, and the move: unless the flag 0x801758D0 + slot is clear and the CPU is
//   armed (weapon_flags 0x01: B, reach from the list block +0x70), one from ai_pick_strike_move (kind 7
//   against an opponent with frame_flags 0x08, else 6) and its reach (list block + 8 x index); the
//   reach goes to 0x8015DA2C.
// - Step 2, by own situation:
//   - rebounding (4) mode 132; 5 / 8 wait;
//   - running (2), at run step 2: within reach + 20 the move's button held; beyond it, against an
//     opponent not in 21 / 31, after a skill roll and past 160 (perceived), the d-pad (0xF00
//     pressed) or R (weapon style 0x80175B68 == 3 with a weapon: always the d-pad);
//   - anything else mode 0.
// No Mercy: ai_mode_51_running_strike (0x80104E18).
// - The armed button is always B (No Mercy R under g_match_rules 0x2000, else B).
// - The reach is kept in the global 0x8015DA2C (No Mercy in the AI block).
// - The zone table 0x80153C68 is indexed by the zone itself (No Mercy 0x8014D228 by zone + 4).
// - The opponent situations are 21 / 31 (No Mercy 20 / 30); the rebound mode is 132 (No Mercy 119).
// - ai_set_mode is inlined.
void ai_mode_61_running_strike() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        if ((f64)mem_f32(blk(0x60)) < 220.0)  // the distance, perceived
            mem_w16(blk(0x0C), mem_u16(A_CORNER_IN_DPAD + 2u * (u32)(s32)mem_s16(blk(0x54))));  // by the opponent's zone
        else
            mem_w32(blk(0x04), 1);
        return;
    }
    if (step == 1) {
        const Wrestler *w = g_ai_self;
        mem_w16(blk(0x0C), btn::CDown);  // held: C-down
        f32 reach;
        if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)w->slot) == 0 && (w->weapon_flags & weapon_flags::HoldingWeapon)) {
            mem_w16(blk(0x10), btn::B);  // pending: B
            reach = mem_f32(mem_u32(blk(0x94)) + 0x70);
        } else {
            s32 move_index;
            u16 buttons = ai_pick_strike_move(1, (g_ai_opp->frame_flags & frame_flags::HeldUpsideDown) ? 7 : 6, &move_index);
            mem_w16(blk(0x10), buttons);
            reach = mem_f32(mem_u32(blk(0x94)) + 8u * (u32)move_index);
        }
        mem_wf32(0x8015DA2C, reach);
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 2)
        return;
    s32 situation = mem_s32(blk(0x24));
    if (situation == 4) {
        ai_set_mode(ai_mode::StopRun);  // stop the run
        return;
    }
    if (situation == 5 || situation == 8)
        return;
    if (situation != 2) {
        ai_set_mode(ai_mode::Think);  // think
        return;
    }
    if (g_ai_self->state_step != 2)
        return;
    if ((f64)mem_f32(blk(0x68)) < (f64)mem_f32(0x8015DA2C) + 20.0) {
        mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
        return;
    }
    s32 opp_situation = mem_s32(blk(0x48));
    if (opp_situation == 21 || opp_situation == 31)
        return;
    if (!chance_check(mem_s32(blk(0x20))))  // skill
        return;
    if (!(160.0 < (f64)mem_f32(blk(0x60))))
        return;
    if ((g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) == 3)  // weapon style trait
        mem_w16(blk(0x0E), btn::DPad);  // pressed
    else if (chance_check(500))
        mem_w16(blk(0x0E), btn::DPad);
    else
        mem_w16(blk(0x0C), btn::R);  // held: R
}

// N64 0x8011806C: mode 64, getting up (own situation 25).
// - Step 0, by the get-up's step:
//   - In the crouch (state_step 2), with the opponent 160 or more away (perceived): in a tag match
//     the opponent's partner in the ring with the CPU (place_action_flags 0x08 on both) within 130 (or under match type
//     0x10400 anyone else within 160), R and ai_press_focus_switch; else step 1.
//   - In the crouch, closer, with the where-class (AI block +0x8A) 0x8401: R (the crouch) and, facing
//     the opponent within 170, a skill roll by what it does: standing (1) B / A by the get-up
//     strike's chance (800 if move 217 is a favourite, else 500) then mode 0; striking (8) L too and
//     step 1; grappling (11) B, blocking (14) A, then mode 0; down (15), held (+0x72 0x03) or
//     place_action_flags 0x07 step 1. Failing the roll a random 0-449 as standing, 450-899 adds L, 900+
//     releases all; step 1.
//   - Earlier steps of the get-up: a skill roll within 160 holds R; later steps step 1.
//   - Not in situation 25 any more: mode 0.
// - Step 1: standing, a skill roll against a striker R, against a grappler mode 53 or 52; else
//   mode 0 (still getting up: wait).
// No Mercy: ai_mode_54_get_up (0x80105354).
// - The where-class mask is 0x8401 at +0x8A (No Mercy 0x101).
// - The tag test is match type 0x200 with the in-ring flag place_action_flags 0x08 on the CPU and on
//   g_ai_opp_partner (No Mercy 0x2000, location 0x01, g_wrestlers[opponent's partner]), the others'
//   test match type 0x10400 (No Mercy 0xC000).
// - The focus switch is ai_press_focus_switch (No Mercy ai_press_focus_switch).
// - The default case tests +0x72 0x03 and place_action_flags 0x07 (No Mercy action_flags 0xC0 / 0x07).
// - The situation is 25 (No Mercy 24) and the step-1 modes 53 / 52.
// - After a press that sets mode 0 the code still runs the situation check (a second, identical
//   ai_set_mode(0)); ai_set_mode is inlined.
void ai_mode_64_get_up() {
    Wrestler *w = g_ai_self;
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        s32 getup_step = w->state_step;
        if (getup_step == 2) {
            if (!((f64)mem_f32(blk(0x60)) < 160.0)) {  // the distance, perceived
                // The CPU's own copy of its point_120 (No Mercy's A_AI_SELF_POINT).
                Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
                if ((g_match_type & match_type::Tag) && (w->place_action_flags & g_ai_opp_partner->place_action_flags & place_action_flags::InRing) &&
                    (f64)line_xz(&self_point, &g_ai_opp_partner->point_120, nullptr) < 130.0) {
                    mem_w16(blk(0x0C), btn::R);  // held: R
                    ai_press_focus_switch();
                    return;
                }
                if (g_match_type & (match_type::Elimination | match_type::TripleThreat)) {
                    // The records come through the pointer at 0x80175A74 (No Mercy's A_AI_WRESTLERS).
                    for (s32 i = 0; i < 4; i++) {
                        Wrestler *other = &g_wrestlers[i];
                        if (other->roster_id == -1 || other->slot == g_ai_self->slot || other->slot == g_ai_opp->slot)
                            continue;
                        if ((f64)line_xz(&self_point, &other->point_120, nullptr) < 160.0) {
                            mem_w16(blk(0x0C), btn::R);
                            ai_press_focus_switch();
                            return;
                        }
                    }
                }
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
                return;
            }
            if (mem_u16(blk(0x8A)) & 0x8401) {  // the where-class
                mem_w16(blk(0x0C), btn::R);  // held: R
                if (abs_i(angle_diff(w->facing, mem_s32(blk(0x70)))) >= 170)  // vs the angle to the opponent
                    return;
                // AI block +0x90: the move set (32-byte entries, flags at +28): move 217's favourite bit.
                s32 strike_chance = (mem_u32(mem_u32(blk(0x90)) + 0x1B3C) & 0x8000) ? 800 : 500;
                s32 act = 0;  // 1: B / A then mode 0; 2: add L, next step
                if (chance_check(mem_s32(blk(0x20)))) {  // skill
                    switch (mem_s32(blk(0x48))) {  // the opponent's situation
                    case 1:
                        act = 1;
                        break;
                    case 8:
                        act = 2;
                        break;
                    case 11:
                        mem_w16(blk(0x0C), (u16)(mem_u16(blk(0x0C)) | btn::B));
                        ai_set_mode(ai_mode::Think);  // think
                        break;
                    case 14:
                        mem_w16(blk(0x0C), (u16)(mem_u16(blk(0x0C)) | btn::A));
                        ai_set_mode(ai_mode::Think);
                        break;
                    case 15:
                        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
                        break;
                    default:
                        if ((g_ai_opp->hold_flags & hold_flags::InHold) || (g_ai_opp->place_action_flags & 7))  // held (No Mercy action_flags 0xC0)
                            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
                        break;
                    }
                } else {
                    s32 roll = rand_pool_next();
                    if (roll < 450) {
                        act = 1;
                    } else if (roll < 900) {
                        act = 2;
                    } else {
                        mem_w16(blk(0x0C), 0);
                        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
                    }
                }
                if (act == 1) {
                    u16 button = chance_check(strike_chance) ? btn::B : btn::A;
                    mem_w16(blk(0x0C), (u16)(mem_u16(blk(0x0C)) | button));
                    ai_set_mode(ai_mode::Think);
                } else if (act == 2) {
                    mem_w16(blk(0x0C), (u16)(mem_u16(blk(0x0C)) | btn::L));  // add L
                    mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
                }
            }
        } else if (getup_step >= 2) {
            mem_w32(blk(0x04), 1);
        } else if (chance_check(mem_s32(blk(0x20))) && (f64)mem_f32(blk(0x60)) < 160.0) {
            mem_w16(blk(0x0C), btn::R);
        }
        if (mem_s32(blk(0x24)) != 25)  // no longer getting up
            ai_set_mode(ai_mode::Think);
        return;
    }
    if (step != 1)
        return;
    s32 situation = mem_s32(blk(0x24));
    if (situation != 1) {
        if (situation != 25)
            ai_set_mode(ai_mode::Think);
        return;
    }
    if (!chance_check(mem_s32(blk(0x20)))) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    s32 opp_situation = mem_s32(blk(0x48));
    if (opp_situation == 8) {
        mem_w16(blk(0x0C), btn::R);  // held: R
        return;
    }
    if (opp_situation == 11)
        ai_set_mode(chance_check(500) ? ai_mode::WaitThenGrapple : ai_mode::GrappleEvade);
    else
        ai_set_mode(ai_mode::Think);
}

// N64 0x80118BC8: mode 70, walks 25-42 frames by ring zone and slot.
// - Step 0: by the CPU's zone (AI block +0x42), zones 0 / 2 d-pad 0x100 or 0x200, zones 1 / 3 0x800
//   or 0x400 (slot bit 0x02 picks), and a timer of 25 + rand % 18.
// - Step 1: holds it; mode 0 when the timer runs out, when the CPU stops standing (own situation 1),
//   or when it is on the raised place (place_action_flags 0x40) and stopped at its limit in that direction (the
//   upper half of wall_dirs).
// No Mercy: ai_mode_60_walk_zone (0x80105BDC). The extra end on place_action_flags 0x40 and wall_dirs is new
// (No Mercy has none); for a zone outside 0-3 the original stores whatever the caller left in a2
// (No Mercy 0); ai_set_mode is inlined.
void ai_mode_70_walk_zone() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        s32 zone = mem_s16(blk(0x42));  // the CPU's zone
        u16 dpad;
        if (zone == ring_side::Far || zone == ring_side::Near)
            dpad = (g_ai_self->slot & 2) ? btn::DRight : btn::DLeft;
        else if (zone == ring_side::Right || zone == ring_side::Left)
            dpad = (g_ai_self->slot & 2) ? btn::DUp : btn::DDown;
        else
            // ? the original leaves a2 unset here and stores the caller's a2 as the pending d-pad.
            VP_UNDECOMPILED("zone outside 0-3: pending d-pad from an unset register");
        mem_w16(blk(0x10), dpad);  // pending
        s32 roll = rand_pool_next();
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        mem_w32(blk(0x18), (u32)(roll % 18 + 25));  // the mode timer
        return;
    }
    if (step != 1)
        return;
    s32 timer = mem_s32(blk(0x18)) - 1;
    mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
    mem_w32(blk(0x18), (u32)timer);
    if (timer >= 0 && mem_s32(blk(0x24)) == 1) {
        const Wrestler *w = g_ai_self;
        if (!(w->place_action_flags & place_action_flags::RaisedPlace))
            return;
        // The upper half of wall_dirs: the raised place's limits touched (keep_in_bounds, box 13).
        if (!((u16)((u32)w->wall_dirs >> 16) & mem_u16(blk(0x10))))
            return;
    }
    ai_set_mode(ai_mode::Think);  // think
}

// N64 0x80118D60: mode 71, the legal man walks to its partner on the apron to tag out.
// - Over at once when the partner is flagged (role_flags 0x08), allowed into the ring
//   (illegal_man_may_be_in_ring), or not where expected: slot bit 0x02 needs place_action_flags 0x50 and, with 0x40, z
//   not beyond 300; otherwise place_action_flags 0x10.
// - Step 0 / 1: 32 frames on one heading (the direction from the CPU's point copy to the partner's
//   point_120), then fresh.
// - Within 160 (perceived) a skill roll at an opponent striking (8) or grappling (11) hands to
//   ai_apron_react.
// - C-up (the tag) within 80 of a partner standing (1) or in 151.
// - Over when not standing.
// No Mercy: ai_mode_61_walk_to_partner (0x80105D14).
// - The partner is g_ai_partner; role_flags 0x08 (No Mercy 0x10).
// - The place test by slot bit 0x02 (place_action_flags 0x50, and 0x40 only up to z 300; else 0x10) is new
//   (No Mercy: location 0x02).
// - The partner states are 1 / 151; the direction table is 0x80153C90 and the direction / distance
//   come from dir8_to / line_xz on the point copy 0x8016C190; ai_set_mode is inlined.
void ai_mode_71_walk_to_partner() {
    const Wrestler *partner = g_ai_partner;
    if (partner->role_flags & role_flags::Legal) {
        ai_set_mode(ai_mode::Think);  // think
        return;
    }
    if (illegal_man_may_be_in_ring(partner->slot)) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    if ((u16)partner->slot & 2) {
        u16 place = partner->place_action_flags;
        if (!(place & (place_action_flags::OnApron | place_action_flags::RaisedPlace))) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if ((place & place_action_flags::RaisedPlace) && 300.0 < (f64)partner->point_120.z) {
            ai_set_mode(ai_mode::Think);
            return;
        }
    } else if (!(partner->place_action_flags & place_action_flags::OnApron)) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};  // the CPU's point copy
        mem_w32(blk(0x18), 32);  // the mode timer
        s32 dir = dir8_to(&self_point, &g_ai_partner->point_120);
        mem_w16(blk(0x10), mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir));  // pending: that direction's d-pad
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    bool near = (f64)mem_f32(blk(0x60)) < 160.0;  // the distance, perceived
    mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
    if (near && chance_check(mem_s32(blk(0x20)))) {
        s32 opp_situation = mem_s32(blk(0x48));
        if ((opp_situation == 8 || opp_situation == 11) && ai_apron_react())
            return;
    }
    s32 timer = mem_s32(blk(0x18)) - 1;
    mem_w32(blk(0x18), (u32)timer);
    if (timer <= 0) {
        mem_w32(blk(0x04), 0);
    } else {
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
        if ((f64)line_xz(&self_point, &g_ai_partner->point_120, nullptr) < 80.0) {
            s32 partner_state = g_ai_partner->state;
            if (partner_state != state::Standing && partner_state != state::ApronPartnerWaiting) {
                ai_set_mode(ai_mode::Think);
                return;
            }
            mem_w16(blk(0x0E), btn::CUp);  // pressed: C-up
        }
    }
    if (g_ai_self->state != state::Standing)
        ai_set_mode(ai_mode::Think);
}

// N64 0x801190F4: mode 72, at an opponent on the floor (place_action_flags 0x20): goes out through the ropes at it.
// No Mercy: ai_mode_62_go_outside (0x80105FC8).
// - The first test (0x800B5D14 == 4 with zone 0) is new.
// - The opponent's place is place_action_flags 0x20 (No Mercy location 0x04) and the situation that ends it 53
//   (No Mercy 48); the attrs word is +0x34 (No Mercy +0x38).
// - The side distance is inlined (230 - x / z or x / z + 230 by zone, from the point copy 0x8016C190);
//   the d-pad table is 0x80153C58 (No Mercy 0x8014D220).
// - The through-the-ropes situation is 27 (No Mercy 26), the taunting one 48 (No Mercy 43); the trait
//   byte is 0x80175B52 (No Mercy 0x8016B9CE); ai_set_mode is inlined.
// Steps:
// - With the byte 0x800B5D14 == 4 and the opponent's zone 0 the mode ends at once.
// - From its side, walks back from the ropes to 260, then C-down and A over; or (attrs +0x34 0x04) by
//   ai_go_outside_steps.
// - A rebound (own situation 4) off the far ropes goes on to step 4: R held and pressed while running, a
//   taunt (ai_stick_taunt) at its end (situation 5) unless the trait byte 0x80175B52 is 2 or the CPU has
//   SPECIAL (meter_flags 0x02).
void ai_mode_72_go_outside() {
    switch ((u32)mem_s32(blk(0x04))) {
    case 0: {
        // ? 0x800B5D14: a byte not in No Mercy's code (4 with the opponent's zone 0 ends the mode).
        if (mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar && mem_s16(blk(0x54)) == ring_side::Far) {
            ai_set_mode(ai_mode::Think);  // think
            return;
        }
        if (!(g_ai_opp->place_action_flags & place_action_flags::OnFloor)) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (mem_s32(blk(0x48)) == 53) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a)) & 4) {
            if (!ai_go_outside_steps())
                ai_set_mode(ai_mode::Think);
            return;
        }
        s32 zone = mem_s16(blk(0x54));  // the opponent's zone
        f32 dist;
        if (zone == ring_side::Far)
            dist = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT_Z));  // the CPU's point copy, z
        else if (zone == ring_side::Right)
            dist = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT));  // x
        else if (zone == ring_side::Near)
            dist = (f32)((f64)mem_f32(A_AI_SELF_POINT_Z) + 230.0);
        else if (zone == ring_side::Left)
            dist = (f32)((f64)mem_f32(A_AI_SELF_POINT) + 230.0);
        else
            // ? the original compares f0 as the caller left it.
            VP_UNDECOMPILED("zone outside 0-3: distance from an unset register");
        if (260.0 < (f64)dist)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            mem_w16(blk(0x0C), mem_u16(A_SIDE_IN_DPAD + 2u * (u32)zone));  // held: away from those ropes
        return;
    }
    case 1:
        mem_w16(blk(0x0C), btn::CDown);  // held: C-down
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 2: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 4)
            mem_w32(blk(0x04), 4);
        else if (sit == 2)
            mem_w16(blk(0x0C), btn::A);  // held: A
        else if (sit == 27)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(ai_mode::Think);
        return;
    }
    case 3:
        if (mem_s32(blk(0x24)) != 27)
            ai_set_mode(ai_mode::Think);
        return;
    case 4: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 4)
            return;
        if (sit == 2) {
            mem_w16(blk(0x0C), btn::R);  // held: R
            mem_w16(blk(0x0E), btn::R);  // pressed: R
        } else if (sit == 5) {
            if (mem_s8(A_AI_TRAIT_39) != 2 && !(g_ai_self->meter_flags & meter_flags::Special))
                ai_stick_taunt();
        } else if (sit != 48) {
            ai_set_mode(ai_mode::Think);
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x80119480: mode 72's way through the ropes (AI block +0x08 the sub-step; attrs +0x34 0x04).
// No Mercy: ai_go_outside_steps (0x80106210).
// - The corners are x / z pairs (8 bytes) at 0x80153BF0 (No Mercy 12-byte points at 0x8014D1A8) and the
//   angle to the opponent is line_xz's fourth word (No Mercy angle_to).
// - The first zone wraps only at 4 (No Mercy & 3); sub-step 0 increments the sub-step (No Mercy sets 1);
//   the d-pad table is 0x80153C60 (No Mercy 0x8014D228).
// Sub-steps:
// - 0: C-down held with the diagonal d-pad (0x80153C60) toward one of the two corners (0x80153BF0) across
//   from the opponent's side: the one whose line toward the opponent's point copy is longer up to the ropes.
// - 1: on situation 2 / 4 the sub-steps 2 / 3.
// - 2: standing (1) the mode's next step.
// - 3: running (2) all four d-pad bits (0xF00) pressed.
// - Returns 0 when the CPU is doing something else.
s32 ai_go_outside_steps() {
    switch (mem_s32(blk(0x08))) {
    case 0: {
        // ai_update's copy of the opponent's point_120 (No Mercy's A_AI_OPP_POINT).
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
        s32 first_zone = mem_s16(blk(0x54)) + 1;  // the zone after the opponent's
        if (first_zone == 4)
            first_zone = 0;
        // ? the corner's y is left unset by the asm; line_xz and side_point read only x and z.
        Vec3 corner = {mem_f32(A_RING_CORNERS + 8u * (u32)first_zone), 0.0f,
                       mem_f32(A_RING_CORNERS_Z + 8u * (u32)first_zone)};
        Vec4 rel;  // x dx, y the distance, z dz, w the angle (an s32)
        line_xz(&corner, &opp_point, &rel);
        s32 angle;
        std::memcpy(&angle, &rel.w, 4);
        Vec3 on_side;  // the original writes it over rel's first 12 bytes
        side_point(&corner, angle, &on_side);
        f32 first_dist = line_xz(&corner, &on_side, nullptr);
        s32 second_zone = (s16)(mem_u16(blk(0x54)) ^ 2);  // the zone across
        corner = {mem_f32(A_RING_CORNERS + 8u * (u32)second_zone), 0.0f,
                  mem_f32(A_RING_CORNERS_Z + 8u * (u32)second_zone)};
        line_xz(&corner, &opp_point, &rel);
        std::memcpy(&angle, &rel.w, 4);
        side_point(&corner, angle, &on_side);
        f32 second_dist = line_xz(&corner, &on_side, nullptr);
        s32 picked_zone = (second_dist < first_dist) ? first_zone : second_zone;
        // held: that d-pad and C-down
        mem_w16(blk(0x0C), (u16)(mem_u16(A_CORNER_DPAD + 2u * (u32)picked_zone) | btn::CDown));
        mem_w32(blk(0x08), (u32)(mem_s32(blk(0x08)) + 1));
        return 1;
    }
    case 1: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 2) {
            mem_w32(blk(0x08), 2);
            return 1;
        }
        if (sit == 4) {
            mem_w32(blk(0x08), 3);
            return 1;
        }
        return 0;
    }
    case 2: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 2)
            return 1;
        if (sit == 1) {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return 1;
        }
        if (sit == 4) {
            mem_w32(blk(0x08), 3);
            return 1;
        }
        return 0;
    }
    case 3: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 2) {
            mem_w16(blk(0x0E), btn::DPad);  // pressed
            return 1;
        }
        return sit == 4;
    }
    default:
        return 1;
    }
}

// N64 0x801196D0: modes 73 / 74, a dive at an opponent outside the ring (place_action_flags 0x20, not in situation 53).
// No Mercy: ai_mode_63_walk_to_edge_and_dive (0x80106438).
// - The opponent test is place_action_flags 0x20 and situation 53 (No Mercy location 0x04 and 48); the zone d-pad table
//   is 0x80153C58 (No Mercy 0x8014D220).
// - Step 4 ends on anything but 4 / 2 / 27 (No Mercy 26) and on 27 may pick step 5 or 6 (No Mercy just waits there).
// - Step 5 sets the stick on 27 and waits on 48 (No Mercy 26 and 43); step 6 waits on 27 (No Mercy 26).
// - ai_set_mode is inlined.
// Steps:
// - Step 0: lines up with it along its zone's side to within 50.
// - Step 1: more than 100 past the ring's middle, away from the opponent's side, walks toward that side.
// - Step 2: the zone's d-pad with C-down, A pending (73) or the stick up (74).
// - Step 3: waits for situation 4.
// - Step 4: holds the pending button and stick on 4, or on a run (2) at an opponent still out there, else presses
//   the whole d-pad on 2. In situation 27 under match type 0x100, for a +0x18 == 1 wrestler (meter_flags 0x04 or
//   spirit under 90) in state step 4: step 5 or 6 at even odds.
// - Step 5 puts the stick up on 27 and waits through 48; step 6 waits out 27.
void ai_mode_73_walk_to_edge_and_dive() {
    switch (mem_s32(blk(0x04))) {  // the mode's step
    case 0: {
        if (!(g_ai_opp->place_action_flags & place_action_flags::OnFloor) || mem_s32(blk(0x48)) == 53) {  // the opponent's situation
            ai_set_mode(ai_mode::Think);  // think
            return;
        }
        s32 zone = mem_s16(blk(0x54));  // the opponent's ring zone
        f32 gap;
        f64 gap_f64;
        if (zone == ring_side::Far || zone == ring_side::Near) {
            // ai_update's copies of the CPU's and the opponent's point_120: along x.
            gap = mem_f32(A_AI_SELF_POINT) - mem_f32(A_AI_OPP_POINT);
            gap_f64 = (f64)gap;
            if (50.0 <= gap_f64)
                mem_w16(blk(0x0C), btn::DLeft);  // held
            if (gap_f64 <= -50.0)
                mem_w16(blk(0x0C), btn::DRight);
        } else if (zone == ring_side::Right || zone == ring_side::Left) {
            gap = mem_f32(A_AI_SELF_POINT_Z) - mem_f32(A_AI_OPP_POINT_Z);  // along z
            gap_f64 = (f64)gap;
            if (50.0 <= gap_f64)
                mem_w16(blk(0x0C), btn::DDown);
            if (gap_f64 <= -50.0)
                mem_w16(blk(0x0C), btn::DUp);
        } else {
            return;
        }
        if ((f64)absf(gap) < 50.0)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 1: {
        if (!(g_ai_opp->place_action_flags & place_action_flags::OnFloor) || mem_s32(blk(0x48)) == 53) {
            ai_set_mode(ai_mode::Think);  // think
            return;
        }
        s32 zone = mem_s16(blk(0x54));
        if (zone == ring_side::Far) {
            if ((f64)mem_f32(A_AI_SELF_POINT_Z) < -100.0) {
                mem_w16(blk(0x0C), btn::DUp);
                return;
            }
        } else if (zone == ring_side::Right) {
            if ((f64)mem_f32(A_AI_SELF_POINT) < -100.0) {
                mem_w16(blk(0x0C), btn::DRight);
                return;
            }
        } else if (zone == ring_side::Near) {
            if (100.0 < (f64)mem_f32(A_AI_SELF_POINT_Z)) {
                mem_w16(blk(0x0C), btn::DDown);
                return;
            }
        } else if (zone == ring_side::Left) {
            if (100.0 < (f64)mem_f32(A_AI_SELF_POINT)) {
                mem_w16(blk(0x0C), btn::DLeft);
                return;
            }
        } else {
            return;
        }
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 2: {
        u16 dpad = mem_u16(A_SIDE_IN_DPAD + 2u * (u32)(s32)mem_s16(blk(0x54)));  // the zone's d-pad
        s32 mode = mem_s32(blk(0x00));
        mem_w16(blk(0x0C), dpad | btn::CDown);  // held: with C-down
        if (mode == ai_mode::WalkToEdgeAndDive) {
            mem_w16(blk(0x10), btn::A);  // pending: A
            mem_w8(blk(0x14), 0);        // the stick y to come
        }
        if (mem_s32(blk(0x00)) == ai_mode::WalkToEdgeAndDiveAlternate) {
            mem_w16(blk(0x10), 0);
            mem_w8(blk(0x14), 80);
        }
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 3: {
        s32 sit = mem_s32(blk(0x24));  // its own situation
        if (sit == 2)
            return;
        if (sit == 4)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(ai_mode::Think);  // think
        return;
    }
    case 4: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 4 ||
            (sit == 2 && (g_ai_opp->place_action_flags & place_action_flags::OnFloor) && mem_s32(blk(0x48)) != 53)) {
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
            mem_w8(blk(0x13), mem_u8(blk(0x14)));    // the stick y
            return;
        }
        if (sit == 2) {
            mem_w16(blk(0x0E), btn::DPad);  // pressed: the whole d-pad
            return;
        }
        if (sit != 27) {
            ai_set_mode(ai_mode::Think);  // think
            return;
        }
        if (!(g_match_type & match_type::Singles))
            return;
        Wrestler *w = g_ai_self;
        if (w->roster_id != 1)  // ? +0x18: a roster / control word
            return;
        if (!(w->meter_flags & meter_flags::FinisherMode) && !(w->spirit < 90))
            return;
        if (w->state_step != 4)
            return;
        mem_w32(blk(0x04), chance_check(500) ? 5 : 6);
        return;
    }
    case 5: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 27) {
            mem_w8(blk(0x12), 0);   // the stick x
            mem_w8(blk(0x13), 80);  // the stick y: up
            return;
        }
        if (sit != 48)
            ai_set_mode(ai_mode::Think);  // think
        return;
    }
    case 6:
        if (mem_s32(blk(0x24)) != 27)
            ai_set_mode(ai_mode::Think);  // think
        return;
    default:
        return;
    }
}

// N64 0x80119C78: modes 75 / 76, a run into the opponent's corner to climb and wait there.
// No Mercy: ai_mode_65_run_to_corner_and_climb (0x801068AC).
// - Place masks place_action_flags 0x60 (think) / 0x08 (runner check) / 0x10 (No Mercy location 4 / 1 / 2); the extra
//   think when the opponent is at place_action_flags 0x40 beyond z 330; the tag test is partner_hold_flags 0x03 (No
//   Mercy 0xC0); the corner table is 0x80153C60 (No Mercy 0x8014D228).
// - Step 2 holds on states 3 / 160 / 161 and goes to mode 132 from state 4 (No Mercy Running / 158 / 159 and
//   StopRun from the rebound).
// - Step 4 checks perch situation 26 (No Mercy 25) and first the rule 0x10000 / state 49 case (not in No Mercy); the
//   downed situations are 15 / 16 / 20 (No Mercy 15 / 16 / 19), 43 (No Mercy 38) tests the opponent's byte +0x72
//   0x02 (No Mercy action_flags 0x80), 53 / 54 (No Mercy 48 / 49).
// - The trait byte is 0x80175B52 (No Mercy 0x8016B9CE); the list pointer is at +0x94 (No Mercy +0x8C); ai_set_mode
//   is inlined.
// Steps:
// - C-down to its quarter's corner: a clear side when place_action_flags 0x08; else, with the opponent at
//   place_action_flags 0x40 past z 330 it thinks, and it needs place_action_flags 0x10, not with the AI flags 0x20 and
//   partner_hold_flags 0x03.
// - Held until it runs (situations 2 / 10; 30 frames at most), and on through the run to the turnbuckle (state 10).
// - Then C-down until act_flags 0x02 on state 10.
// - Perched (situation 26; C-down while act_flags 0x08). C-down held waits up there, R gets down, nothing held
//   dives if climb_check gives a move (state_0A_turnbuckle_perch):
//   - rule 0x10000 with the opponent in state 49: gets down;
//   - a downed (15) or dazed (16) opponent: dives, or by chance taunts; 20 waits, or by chance taunts;
//   - 43: waits unless its +0x72 0x02;
//   - 53 / 54: gets down;
//   - else its place_action_flags 0x01: waits;
//   - else a running (3) opponent or a distance outside 130 to list +0x60 + 50: gets down; inside that window it
//     dives.
void ai_mode_75_run_to_corner_and_climb() {
    Wrestler *w = g_ai_self;
    switch (mem_s32(blk(0x04))) {  // the mode's step
    case 0: {
        mem_w32(blk(0x18), 0);  // the mode's timer
        u16 place_flags = w->place_action_flags;
        if (place_flags & (place_action_flags::OnFloor | place_action_flags::RaisedPlace)) {
            ai_set_mode(ai_mode::Think);  // think
            return;
        }
        if (place_flags & place_action_flags::InRing) {
            if (!ai_corner_is_free(mem_s16(blk(0x52)))) {  // the opponent's ring quarter
                ai_set_mode(ai_mode::Think);
                return;
            }
        } else {
            // The opponent at 0x40 beyond z 330 (ai_update's copy of its point_120).
            if ((g_ai_opp->place_action_flags & place_action_flags::RaisedPlace) && 330.0 < (f64)mem_f32(A_AI_OPP_POINT_Z)) {
                ai_set_mode(ai_mode::Think);
                return;
            }
            if (!(w->place_action_flags & place_action_flags::OnApron))
                return;
            if ((mem_u8(blk(0x88)) & 0x20) && (w->partner_hold_flags & hold_flags::InHold)) {  // AI flags 0x20: tag
                ai_set_mode(ai_mode::Think);
                return;
            }
        }
        s32 quarter = mem_s16(blk(0x52));
        mem_w16(blk(0x0E), btn::CDown);  // pressed: C-down
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        u16 dpad = mem_u16(A_CORNER_DPAD + 2u * (u32)quarter) | btn::CDown;  // the quarter's corner d-pad, with C-down
        mem_w16(blk(0x10), dpad);  // pending
        mem_w16(blk(0x0C), dpad);  // held
        return;
    }
    case 1: {
        s32 sit = mem_s32(blk(0x24));  // its own situation
        if (sit == 2 || sit == 10) {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        } else if (sit != 1) {
            ai_set_mode(ai_mode::Think);  // think
        } else {
            s32 timer = mem_s32(blk(0x18)) + 1;
            mem_w32(blk(0x18), (u32)timer);
            if (timer >= 31) {
                ai_set_mode(ai_mode::Think);
                return;
            }
            mem_w16(blk(0x0E), btn::CDown);
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));
        }
        return;
    }
    case 2: {
        s32 cur_state = w->state;
        if (cur_state == state::TurnbucklePerch)  // turnbuckle perch
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else if (cur_state == state::Running || cur_state == state::LeapOverDownedOpponent ||
                 cur_state == state::RunningLeapOverDownedOpponent)  // running
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));
        else if (cur_state == state::RunningRopeRebound)  // run rebound
            ai_set_mode(ai_mode::StopRun);
        else
            ai_set_mode(ai_mode::Think);  // think
        return;
    }
    case 3:
        if (w->state != state::TurnbucklePerch) {
            ai_set_mode(ai_mode::Think);  // think
            return;
        }
        mem_w16(blk(0x0C), btn::CDown);
        if (w->act_flags & act_flags::Perched)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 4: {
        if (mem_s32(blk(0x24)) != 26) {
            ai_set_mode(ai_mode::Think);  // think
            return;
        }
        if (g_ai_self->act_flags & act_flags::Taunting) {
            mem_w16(blk(0x0C), btn::CDown);
            return;
        }
        if ((g_match_rules & match_rules::PointRule) && g_ai_opp->state == state::TechnicalKnockoutStagger) {
            mem_w16(blk(0x0C), btn::CDown);
            mem_w16(blk(0x0E), btn::R);  // pressed: R
            return;
        }
        Wrestler *o = g_ai_opp;
        s32 opp_sit = mem_s32(blk(0x48));  // the opponent's situation
        if (opp_sit == 15 || opp_sit == 16 || opp_sit == 20) {
            if (opp_sit == 20)
                mem_w16(blk(0x0C), btn::CDown);
            // 0x80175B52: a trait byte of the opponent's AI copy (No Mercy 0x8016B9CE).
            if (mem_s8(A_AI_TRAIT_39) != 2 && !(g_ai_self->meter_flags & meter_flags::Special) && mem_s16(blk(0x50)) >= 31 &&
                chance_check(200)) {
                mem_w16(blk(0x0C), btn::CDown);
                ai_stick_taunt();
            }
        } else if (opp_sit == 43) {
            if (!(o->hold_flags & hold_flags::Held))  // ? +0x72: No Mercy's action_flags 0x80 by place
                mem_w16(blk(0x0C), btn::CDown);
        } else if (opp_sit == 53 || opp_sit == 54) {
            mem_w16(blk(0x0C), btn::CDown);
            mem_w16(blk(0x0E), btn::R);
        } else if (o->place_action_flags & place_action_flags::Busy) {
            mem_w16(blk(0x0C), btn::CDown);
        } else {
            f64 dist = (f64)mem_f32(blk(0x60));  // the distance, perceived
            u32 list_block = mem_u32(blk(0x94));   // the slot's list block
            if (!(dist < (f64)mem_f32(list_block + 0x60) + 50.0) || !(130.0 < dist) || o->state == state::Running) {
                mem_w16(blk(0x0C), btn::CDown);
                mem_w16(blk(0x0E), btn::R);
            }
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x8011A758: mode 78, a run: C-down, then acts by its situation while running and when standing again.
// No Mercy: ai_mode_68_run (0x8010711C).
// - The history mode is 131 (No Mercy ApronWalkToTag, 118); the run_flags bit is 0x01 (No Mercy 0x02).
// - The angles come from line_xz's fourth word (No Mercy angle_to); the stop-run mode is 132 (No Mercy StopRun).
// - ai_dir8_to_target is inlined (dir8_to and the table 0x80153C90); ai_set_mode is inlined.
// Steps:
// - C-down (with the pending direction too when the mode before this one in the slot's history, 0x8015252C
//   entry 1, was 131).
// - Running (situation 2): B within 150 at state step 2; with run_flags 0x01 and the CPU between the opponent and
//   the partner (their directions within 227 of opposite), mode 132.
// - Standing again (1): 20 frames a quarter round the opponent; 4 mode 132; 8 waits; else think.
void ai_mode_78_run() {
    Wrestler *w = g_ai_self;
    switch (mem_s32(blk(0x04))) {  // the mode's step
    case 0:
        mem_w16(blk(0x0C), btn::CDown);  // held: C-down
        // the slot's previous mode
        if (mem_s16(A_AI_MODE_HISTORY + 2u + 20u * (u32)(s32)w->slot) == ai_mode::ApronWalkToTag)
            mem_w16(blk(0x0C), mem_u16(blk(0x10)) | btn::CDown);
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 1: {
        s32 sit = mem_s32(blk(0x24));  // its own situation
        if (sit == 2) {
            if (w->state_step == 2 && (f64)mem_f32(blk(0x60)) < 150.0) {  // the distance, perceived
                mem_w16(blk(0x0C), btn::B);  // B
                return;
            }
            if (!(w->run_flags & run_flags::Directed))
                return;
            // ai_update's copies of the CPU's and the opponent's point_120.
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
            Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
            s32 to_opp[4], to_partner[4];  // the 16-byte buffers line_xz fills; +12 is the angle
            line_xz(&self_point, &opp_point, to_opp);
            line_xz(&self_point, &g_ai_partner->point_120, to_partner);
            s32 angle_gap = abs_i(angle_diff(to_opp[3], to_partner[3]));
            if (2048 - angle_gap < 227)
                ai_set_mode(ai_mode::StopRun);
            return;
        }
        if (sit == 1) {
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
            Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
            s32 dir = dir8_to(&self_point, &opp_point);
            mem_w16(blk(0x10), mem_u16(A_DIR8_BUTTONS + 2u * (u32)((dir + 2) & 7)));  // pending: a quarter round
            mem_w32(blk(0x18), 20);  // the mode's timer
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        if (sit == 4)
            ai_set_mode(ai_mode::StopRun);
        else if (sit != 8)
            ai_set_mode(ai_mode::Think);  // think
        return;
    }
    case 2: {
        if (w->state != state::Standing) {  // standing
            ai_set_mode(ai_mode::Think);  // think
            return;
        }
        s32 timer = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)timer);
        if (timer > 0)
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));
        else
            ai_set_mode(ai_mode::Think);
        return;
    }
    default:
        return;
    }
}

// N64 0x8011AA28: mode 79, holding a caught kick.
// No Mercy: ai_mode_69_kick_catch (0x8010735C). The trait byte is 0x80175140 (No Mercy 0x8016B590), the tables
// 0x80153360 / 0x80153368 (No Mercy 0x80145EF8 / 0x80145F00); step 2 waits on situation 35 (No Mercy 34);
// ai_set_mode is inlined.
// - After a time from the style tables (15 +- 7 against a meter_flags 0x04 opponent; else by the trait byte at
//   0x80175140, or 15 +- 5 by a 10% chance), A or B at even odds.
// - Then waits out situation 35.
void ai_mode_79_kick_catch() {
    switch (mem_s32(blk(0x04))) {  // the mode's step
    case 0: {
        s32 base = 15, spread = 7;
        if (!(g_ai_opp->meter_flags & meter_flags::FinisherMode)) {
            s32 trait = mem_s8(A_AI_TRAIT_35);  // trait byte (No Mercy 0x8016B590)
            base = mem_s16(0x80153360 + 2u * (u32)trait);
            spread = mem_s16(0x80153368 + 2u * (u32)trait);
            if (chance_check(100)) {
                base = 15;
                spread = 5;
            }
        }
        s32 roll = rand_pool_next();
        s32 offset = VP_REM(roll, 2 * spread);
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        mem_w32(blk(0x18), (u32)(base + offset - spread));  // the mode's timer
        return;
    }
    case 1: {
        s32 timer = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)timer);
        if (timer >= 0)
            return;
        mem_w16(blk(0x0E), chance_check(500) ? btn::A : btn::B);  // pressed: A or B
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 2:
        if (mem_s32(blk(0x24)) != 35)  // its own situation
            ai_set_mode(ai_mode::Think);  // think
        return;
    default:
        return;
    }
}

// N64 0x8011ABE4: mode 80, its kick caught (situation 36): A or B at even odds, held.
// No Mercy: ai_mode_70_leg_caught (0x801074E4). Situation 36 (No Mercy 35); the step is read once; ai_set_mode is
// inlined.
void ai_mode_80_leg_caught() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        mem_w16(blk(0x10), chance_check(500) ? btn::A : btn::B);  // pending: A or B
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
    } else if (step == 1) {
        if (mem_s32(blk(0x24)) == 36)  // its own situation
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));
        else
            ai_set_mode(ai_mode::Think);  // think
    }
}

// N64 0x8011ADCC: mode 82, along its side toward the corner of its team (slot 2's other way): the side's d-pad, past
// 330 the other; over at the team's own quarter.
// No Mercy: ai_mode_72_walk_to_team_corner (0x80107668).
// - Out of zones 0-3 it neither thinks nor returns: the asm stores a register no path sets (a2) as the held buttons
//   (No Mercy thinks and holds nothing).
// - In its own quarter it thinks and still holds the d-pad (as No Mercy).
// - ai_set_mode is inlined.
void ai_mode_82_walk_to_team_corner() {
    s32 zone = mem_s16(blk(0x42));  // its own ring zone
    u16 dpad;
    if (g_ai_self->slot != 2) {
        if (zone == ring_side::Far || zone == ring_side::Right) {
            dpad = zone == ring_side::Far ? btn::DRight : btn::DUp;
            if (mem_s16(blk(0x40)) == ring_corner::FarRight)  // its own ring quarter
                ai_set_mode(ai_mode::Think);  // think
        } else if (zone == ring_side::Near) {
            // ai_update's copy of its point_120
            dpad = 330.0 < (f64)mem_f32(A_AI_SELF_POINT) ? btn::DUp : btn::DRight;
        } else if (zone == ring_side::Left) {
            dpad = 330.0 < (f64)mem_f32(A_AI_SELF_POINT_Z) ? btn::DRight : btn::DUp;
        } else {
            // ? a2 is not set on this path; the held buttons are whatever the caller left in it.
            VP_UNDECOMPILED("held from an unset register (a2), zone outside 0-3");
        }
    } else {
        if (zone == ring_side::Far) {
            dpad = (f64)mem_f32(A_AI_SELF_POINT) < -330.0 ? btn::DDown : btn::DLeft;
        } else if (zone == ring_side::Right) {
            dpad = (f64)mem_f32(A_AI_SELF_POINT_Z) < -330.0 ? btn::DLeft : btn::DDown;
        } else if (zone == ring_side::Near || zone == ring_side::Left) {
            dpad = zone == ring_side::Near ? btn::DLeft : btn::DDown;
            if (mem_s16(blk(0x40)) == ring_corner::NearLeft)
                ai_set_mode(ai_mode::Think);  // think
        } else {
            // ? a2 is not set on this path; the held buttons are whatever the caller left in it.
            VP_UNDECOMPILED("held from an unset register (a2), zone outside 0-3");
        }
    }
    mem_w16(blk(0x0C), dpad);  // held
}

// N64 0x8011B79C: modes 92-95, approach a downed opponent (15).
// No Mercy: ai_mode_82_approach_downed_opponent_and_act (0x80107E4C).
// - The opponent flag is place_action_flags 0x400 (No Mercy action_flags 0x10) and the set-up mode 25 (No Mercy
//   StrikeDownedOpponent); the angle is at +0x70 (No Mercy +0x64).
// - The shared steps No Mercy keeps in helpers are inline here, with situations 58 / 52 (No Mercy 53 / 47), 62
//   (No Mercy 57) and 47 (No Mercy 42).
// - The dir8 button table is 0x80153C90 and the dir8 is masked to 16 bits; ai_set_mode is inlined.
// Steps:
// - Set up by mode 25 when it is flagged (place_action_flags 0x400).
// - Otherwise C-left by the mode and face up or down (pose_flags 0x01) and waits through situations 58, 52 to
//   standing.
// - Then by the angle to its facing: 92, 95 A within 796, a run past 1764, else around behind its facing; 93, 94 A
//   past 1252, a run under 284, else around ahead of it. Step 1 wants it face up for 92 and 94, face down for 93 and
//   95, so 92 and 93 go to its head, 94 and 95 to its legs. 16 frames against a wall force the A.
// - Step 5 waits out the grapple (62); 6 runs (C-down on 1 / 2) to situation 47; 7 waits it out, back to step 4
//   standing.
void ai_mode_92_approach_downed_opponent_and_act() {
    switch (mem_s32(blk(0x04))) {  // the mode's step
    case 0:
        mem_w32(blk(0x18), 0);  // the mode's timer
        mem_w16(blk(0x8E), 0);  // the mode to come back to
        if (mem_s32(blk(0x48)) != 15) {  // the opponent's situation: down
            ai_set_mode(ai_mode::Think);  // think
        } else if (g_ai_opp->place_action_flags & place_action_flags::Sitting) {
            s32 mode = mem_s32(blk(0x00));
            mem_w16(blk(0x8E), (u16)mode);
            ai_set_mode(ai_mode::StrikeDownedOpponent);
        } else {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        }
        return;
    case 1: {
        s32 mode = mem_s32(blk(0x00));
        bool use_c_left = g_ai_opp->pose_flags & pose_flags::FaceDown;
        if (mode == ai_mode::ApproachDownedOpponentAndActVariant2 || mode == ai_mode::ApproachDownedOpponentAndActVariant4)
            use_c_left = !use_c_left;
        else if (mode != ai_mode::ApproachDownedOpponentAndActVariant1 && mode != ai_mode::ApproachDownedOpponentAndActVariant3)
            return;
        if (use_c_left) {
            mem_w16(blk(0x0C), btn::CLeft);  // held: C-left
            mem_w32(blk(0x04), 2);
        } else {
            mem_w32(blk(0x04), 4);
        }
        return;
    }
    case 2:
        if (mem_s32(blk(0x24)) != 58) {  // its own situation
            ai_set_mode(ai_mode::Think);  // think
            return;
        }
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 3: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 52 || sit == 58)
            return;
        if (sit == 1)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(ai_mode::Think);  // think
        return;
    }
    case 4: {
        if (mem_s32(blk(0x48)) != 15) {
            ai_set_mode(ai_mode::Think);  // think
            return;
        }
        if (g_ai_self->wall_dirs) {
            s32 timer = mem_s32(blk(0x18)) + 1;
            mem_w32(blk(0x18), (u32)timer);
            if (timer >= 16) {
                mem_w16(blk(0x0C), btn::A);  // A
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
                return;
            }
        }
        s32 angle_gap = abs_i(angle_diff(mem_s32(blk(0x70)), g_ai_opp->facing));  // the angle to it against its facing
        s32 mode = mem_s32(blk(0x00));
        if (mode == ai_mode::ApproachDownedOpponentAndActVariant1 || mode == ai_mode::ApproachDownedOpponentAndActVariant4) {
            if (angle_gap < 796) {
                mem_w16(blk(0x0C), btn::A);
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            } else if (angle_gap >= 1764) {
                mem_w16(blk(0x0C), btn::CDown);
                mem_w32(blk(0x04), 6);
            } else {
                u16 dir = (u16)(angle_dir8(g_ai_opp->facing) ^ 4);
                mem_w16(blk(0x0C), mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir));  // behind its facing (92 head, 95 legs)
            }
        } else if (mode == ai_mode::ApproachDownedOpponentAndActVariant2 || mode == ai_mode::ApproachDownedOpponentAndActVariant3) {
            if (angle_gap >= 1252) {
                mem_w16(blk(0x0C), btn::A);
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            } else if (angle_gap < 284) {
                mem_w16(blk(0x0C), btn::CDown);
                mem_w32(blk(0x04), 6);
            } else {
                u16 dir = (u16)angle_dir8(g_ai_opp->facing);
                mem_w16(blk(0x0C), mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir));  // ahead of its facing (93 head, 94 legs)
            }
        }
        return;
    }
    case 5:
        if (mem_s32(blk(0x24)) != 62)  // the grapple
            ai_set_mode(ai_mode::Think);  // think
        return;
    case 6: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 1 || sit == 2)
            mem_w16(blk(0x0C), btn::CDown);  // C-down: run
        else if (sit == 47)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(ai_mode::Think);  // think
        return;
    }
    case 7: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 1)
            mem_w32(blk(0x04), 4);
        else if (sit != 2 && sit != 47)
            ai_set_mode(ai_mode::Think);  // think
        return;
    }
    default:
        return;
    }
}

// N64 0x8011C324: mode 100, at a lying (20) or dazed (16) opponent.
// No Mercy: ai_mode_89_vs_lying (0x801086AC).
// - ai_line_up writes to the fixed words 0x8015DA30 / 0x8015DA34 and the mode reads them there each step (No Mercy
//   copies them to the pending buttons and block +0x9C in step 0); the side's d-pad table is 0x80153C50.
// - The lying situation is 20 (No Mercy 19); on the run's leap the situation is 27 (No Mercy 26); 4 goes to mode 132
//   (No Mercy StopRun).
// - A side d-pad other than the four leaves the distance in an unset register (No Mercy takes z); ai_set_mode is
//   inlined.
// Steps:
// - A side to line up on (ai_line_up, into the words at 0x8015DA30: the side, then the frames to get there).
// - Lying with time to spare it waits, within 50 on the axis, for that many frames left.
// - Then the side's d-pad with C-down, and A on a run (2); a rebound (4) mode 132.
void ai_mode_100_vs_lying() {
    switch (mem_s32(blk(0x04))) {  // the mode's step
    case 0: {
        // the original passes the fixed words 0x8015DA30 / 0x8015DA34; they are in the RDRAM image here, so the
        // two words go through a host pair and back
        s32 side_and_frames[2] = {mem_s32(0x8015DA30), mem_s32(0x8015DA34)};
        s32 lined = ai_line_up(side_and_frames);
        mem_w32(0x8015DA30, (u32)side_and_frames[0]);
        mem_w32(0x8015DA34, (u32)side_and_frames[1]);
        if (!(s8)lined) {
            ai_set_mode(ai_mode::Think);  // think
            return;
        }
        s32 opp_sit = mem_s32(blk(0x48));  // the opponent's situation
        if (opp_sit == 16) {
            // Dazed: only when it gets there before the opponent's perceived time down runs out.
            if (mem_s32(0x8015DA34) < mem_s16(blk(0x50)))
                mem_w32(blk(0x04), 2);
            else
                ai_set_mode(ai_mode::Think);  // think
            return;
        }
        if (opp_sit != 20) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (mem_s32(0x8015DA34) < g_ai_opp->anim_frames_left)
            mem_w32(blk(0x04), 1);
        else
            mem_w32(blk(0x04), 2);
        return;
    }
    case 1: {
        s32 opp_sit = mem_s32(blk(0x48));
        if (opp_sit == 16) {
            mem_w32(blk(0x04), 2);
            return;
        }
        if (opp_sit != 20) {
            ai_set_mode(ai_mode::Think);  // think
            return;
        }
        u16 dpad = mem_u16(A_SIDE_DPAD + 2u * (u32)mem_s32(0x8015DA30));  // the side's d-pad
        f32 dist;
        // ai_update's copies of the CPU's and the opponent's point_120.
        if (dpad == btn::DLeft || dpad == btn::DRight)
            dist = absf(mem_f32(A_AI_SELF_POINT_Z) - mem_f32(A_AI_OPP_POINT_Z));
        else if (dpad == btn::DDown || dpad == btn::DUp)
            dist = absf(mem_f32(A_AI_SELF_POINT) - mem_f32(A_AI_OPP_POINT));
        else
            // ? the compare below then reads f0 as the caller left it.
            VP_UNDECOMPILED("distance from an unset register (f0), side d-pad not one of the four");
        if (50.0 < (f64)dist) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (mem_s32(0x8015DA34) < g_ai_opp->anim_frames_left)
            return;
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 2: {
        s32 opp_sit = mem_s32(blk(0x48));
        if (opp_sit != 16 && opp_sit != 20) {
            ai_set_mode(ai_mode::Think);  // think
            return;
        }
        u16 dpad = mem_u16(A_SIDE_DPAD + 2u * (u32)mem_s32(0x8015DA30));
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        mem_w16(blk(0x0C), dpad | btn::CDown);  // held: with C-down
        return;
    }
    case 3: {
        s32 sit = mem_s32(blk(0x24));  // its own situation
        if (sit == 4)
            ai_set_mode(ai_mode::StopRun);
        else if (sit == 2)
            mem_w16(blk(0x0E), btn::A);  // pressed: A
        else if (sit != 27)
            ai_set_mode(ai_mode::Think);  // think
        return;
    }
    default:
        return;
    }
}

// N64 0x8011C64C: AI mode 101, a run at a runner.
// No Mercy: ai_mode_90_run_to (0x801088EC).
// - ai_side_target writes into the globals 0x8015DA38 / 0x8015DA3C (No Mercy a stack array).
// - Step 0 stores no pending d-pad; step 1 holds the side's d-pad (0x80153C50 by the side global) | C-down
//   straight into the held buttons (No Mercy the pending word | 4).
// - Step 2 waits on situation 27 (No Mercy 26); a rebound sets mode 132 (No Mercy StopRun).
// - ai_set_mode is inlined.
// Steps:
// - Step 0: a ring side to run to (ai_side_target, its side and walk frames into the globals 0x8015DA38 /
//   0x8015DA3C), the wait from ai_run_time into the mode timer; no side: think.
// - Step 1, while the opponent runs from a whip (situation 3): counts the timer down, then holds C-down with the
//   side's d-pad.
// - Step 2: running (2) A at a runner, else the whole d-pad (0xF00); a rebound (4) mode 132; 27 waits; anything else
//   thinks.
void ai_mode_101_run_to() {
    switch (mem_s32(blk(0x04))) {  // the step
    case 0: {
        // The original passes the address of the globals; ai_side_target writes them only on success.
        s32 side_and_frames[2] = {mem_s32(0x8015DA38), mem_s32(0x8015DA3C)};
        if ((s8)ai_side_target(side_and_frames)) {
            mem_w32(0x8015DA38, (u32)side_and_frames[0]);  // the ring side
            mem_w32(0x8015DA3C, (u32)side_and_frames[1]);  // the frames to walk there
            s32 run_wait = ai_run_time(mem_s32(0x8015DA3C));
            mem_w32(blk(0x18), (u32)run_wait);  // the mode timer
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
        return;
    }
    case 1: {
        if (mem_s32(blk(0x48)) != 3) {  // the opponent's situation: running from a whip
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
            return;
        }
        s32 timer = mem_s32(blk(0x18));
        if (timer > 0) {
            mem_w32(blk(0x18), (u32)(timer - 1));
            return;
        }
        u16 dpad = mem_u16(A_SIDE_DPAD + 2u * (u32)mem_s32(0x8015DA38));  // the side's d-pad
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        mem_w16(blk(0x0C), (u16)(dpad | btn::CDown));  // hold it with C-down
        return;
    }
    case 2: {
        s32 sit = mem_s32(blk(0x24));  // the CPU's situation
        if (sit == 4) {
            ai_set_mode(ai_mode::StopRun);  // No Mercy's StopRun by the pairing (inlined in the asm)
        } else if (sit == 27) {
            return;
        } else if (sit != 2) {
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
        } else {
            mem_w16(blk(0x0E), mem_s32(blk(0x48)) == 3 ? btn::A : btn::DPad);  // press A / the whole d-pad
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x8011D2D0: AI mode 106, against a runner.
// No Mercy: ai_mode_95_vs_runner_reply (0x801090D4).
// - States 3 / 8 and modes 6 / 54 come from this game's asm.
// - The trait byte is 0x80175140 and its table 0x80153370 (No Mercy 0x8016B590 / 0x80145F08); the spirit is AI
//   block +0x3E.
// - ai_set_mode is inlined. Otherwise no difference found.
// Steps:
// - Step 0, the opponent running (state 3) within 250 (perceived): strike (mode 6) at 30%, else a chance by the
//   trait table (0x80153370 by the byte at 0x80175140) + twice the perceived spirit to wait (step 1), failing it
//   mode 54.
// - Step 0, in a running weapon strike (state 8): a chance by the trait to wait; any other state thinks.
// - Step 1: still running waits; in state 8 holds R (0x10) once the anim player's byte +8 is at most one frame
//   ahead; else thinks.
void ai_mode_106_vs_runner_reply() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        s32 opp_state = g_ai_opp->state;
        if (opp_state == state::Running) {  // running
            if (!((f64)mem_f32(blk(0x60)) < 250.0))  // the perceived distance
                return;
            if (chance_check(300)) {
                ai_set_mode(ai_mode::Strike);  // strike (inlined in the asm)
                return;
            }
            f64 spirit = (f64)mem_s16(blk(0x3E));  // the perceived spirit
            s32 trait = mem_s8(A_AI_TRAIT_35);      // the trait index (No Mercy's 0x8016B590)
            if (!chance_check(mem_s16(0x80153370 + 2u * (u32)trait) + (s32)(spirit + spirit))) {
                ai_set_mode(ai_mode::RunAwayFromOpponent);  // No Mercy's RunAwayFromOpponent by the pairing (inlined in the asm)
                return;
            }
        } else if (opp_state == state::RunningWeaponStrike) {  // a running weapon strike
            s32 trait = mem_s8(A_AI_TRAIT_35);
            if (!chance_check(mem_s16(0x80153370 + 2u * (u32)trait)))
                return;
        } else {
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
            return;
        }
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    const Wrestler *o = g_ai_opp;
    s32 opp_state = o->state;
    if (opp_state == state::Running)
        return;
    if (opp_state != state::RunningWeaponStrike) {
        ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
        return;
    }
    if ((s32)o->anim_player[8] - o->anim_frame - 1 <= 0)  // No Mercy's AP_HIT_FROM
        mem_w16(blk(0x0C), btn::R);  // hold R
}

// N64 0x8011D4E4: AI modes 107-110 at a downed opponent (situation 15).
// No Mercy: ai_mode_96_approach_downed_opponent_by_angle (0x80109244). The same shape and thresholds.
// - The situations differ (58 / 52 / 62 / 47 for No Mercy's 53 / 47 / 57 / 42).
// - The place flags are place_action_flags 0x200 / 0x400 (No Mercy action_flags 0x08 / 0x10); step 4 reads them as one
//   32-bit word from +0x5C with update_flags.
// - The set-up mode is 23 (No Mercy PickUpDownedOpponent); the d-pad table is 0x80153C90.
// - The shared steps are written out (No Mercy's ai_ground_* helpers) and ai_set_mode is inlined.
// Steps:
// - Step 0: C-left (held 2) when 107 / 109 and the opponent's pose_flags 0x01 is set, or 108 / 110 and it is clear
//   (step 1); otherwise step 3.
// - Steps 1-2 wait for the C-left (58, then 52 / 58, standing 1).
// - Step 3: not flagged place_action_flags 0x200, think; 0x400 too, step 4; else mode 23 with this mode as its return
//   mode.
// - Step 4, the opponent flagged 0x600: 16 frames against a wall force A; by the angle between AI block +0x70 and its
//   facing:
//   - 107 / 110: A within 739, a run (C-down, step 6) from 1764, else the d-pad opposite its facing;
//   - 108 / 109: A from 1309, a run under 284, else the d-pad of its facing.
// - Step 5 waits on 62.
// - Step 6 holds C-down while standing or running (1 / 2), on 47 step 7; step 7 back to step 4 standing.
void ai_mode_107_approach_downed_opponent_by_angle() {
    switch (mem_s32(blk(0x04))) {  // the step (jump table 0x80156A50, 0-7)
    case 0: {
        mem_w32(blk(0x18), 0);  // the mode timer
        mem_w16(blk(0x8E), 0);  // the return mode
        if (mem_s32(blk(0x48)) != 15) {  // the opponent's situation: downed
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
            return;
        }
        s32 mode = mem_s32(blk(0x00));
        bool use_c_left = false;
        if (mode == ai_mode::ApproachDownedOpponentByAngleVariant1 || mode == ai_mode::ApproachDownedOpponentByAngleVariant3)
            use_c_left = (g_ai_opp->pose_flags & pose_flags::FaceDown) != 0;
        else if (mode == ai_mode::ApproachDownedOpponentByAngleVariant2 || mode == ai_mode::ApproachDownedOpponentByAngleVariant4)
            use_c_left = (g_ai_opp->pose_flags & pose_flags::FaceDown) == 0;
        if (use_c_left) {
            mem_w16(blk(0x0C), btn::CLeft);  // hold C-left
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        } else {
            mem_w32(blk(0x04), 3);
        }
        return;
    }
    case 1:
        if (mem_s32(blk(0x24)) != 58) {  // the CPU's situation
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
            return;
        }
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 2: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 52 || sit == 58)
            return;
        if (sit == 1)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
        return;
    }
    case 3: {
        u16 place_flags = g_ai_opp->place_action_flags;
        if (!(place_flags & place_action_flags::Down)) {
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
            return;
        }
        if (place_flags & place_action_flags::Sitting) {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        s32 mode = mem_s32(blk(0x00));
        mem_w16(blk(0x8E), (u16)mode);  // come back to this mode
        ai_set_mode(ai_mode::PickUpDownedOpponent);  // No Mercy's PickUpDownedOpponent by the pairing (inlined in the asm)
        return;
    }
    case 4: {
        const Wrestler *o = g_ai_opp;
        // The asm reads +0x5C as one 32-bit word (place_action_flags and update_flags).
        if ((((u32)o->place_action_flags << 16 | o->update_flags) & 0x06000000u) != 0x06000000u) {
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
            return;
        }
        if (g_ai_self->wall_dirs != 0) {
            s32 timer = mem_s32(blk(0x18)) + 1;
            mem_w32(blk(0x18), (u32)timer);
            if (timer >= 16) {
                mem_w16(blk(0x0C), btn::A);  // hold A
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
                return;
            }
        }
        s32 angle_gap = abs_i(angle_diff(mem_s32(blk(0x70)), g_ai_opp->facing));  // angle_diff
        s32 mode = mem_s32(blk(0x00));
        if (mode == ai_mode::ApproachDownedOpponentByAngleVariant1 || mode == ai_mode::ApproachDownedOpponentByAngleVariant4) {
            if (angle_gap < 739) {
                mem_w16(blk(0x0C), btn::A);
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            } else if (angle_gap >= 1764) {
                mem_w16(blk(0x0C), btn::CDown);  // C-down: run
                mem_w32(blk(0x04), 6);
            } else {
                s32 dir = angle_dir8(g_ai_opp->facing) ^ 4;
                mem_w16(blk(0x0C), mem_u16(A_DIR8_BUTTONS + 2u * (u32)(u16)dir));  // the direction's d-pad
            }
        } else if (mode == ai_mode::ApproachDownedOpponentByAngleVariant2 || mode == ai_mode::ApproachDownedOpponentByAngleVariant3) {
            if (angle_gap >= 1309) {
                mem_w16(blk(0x0C), btn::A);
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            } else if (angle_gap < 284) {
                mem_w16(blk(0x0C), btn::CDown);
                mem_w32(blk(0x04), 6);
            } else {
                s32 dir = angle_dir8(g_ai_opp->facing);
                mem_w16(blk(0x0C), mem_u16(A_DIR8_BUTTONS + 2u * (u32)(u16)dir));
            }
        }
        return;
    }
    case 5:
        if (mem_s32(blk(0x24)) != 62)
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
        return;
    case 6: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 1 || sit == 2)
            mem_w16(blk(0x0C), btn::CDown);  // keep C-down
        else if (sit == 47)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
        return;
    }
    case 7: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 2 || sit == 47)
            return;
        if (sit == 1)
            mem_w32(blk(0x04), 4);
        else
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
        return;
    }
    default:
        return;
    }
}

// N64 0x8011DBB0: AI mode 112, goes for a weapon from the crowd: its ring zone's d-pad with C-up.
// No Mercy: ai_mode_101_fetch_crowd_weapon (0x801097A8).
// - No rule 0x2000 check; the press is C-up (8, No Mercy C-left 2).
// - The gives-up situations are 26 / 27 (No Mercy 25 / 26) with place_action_flags 0x60 (No Mercy location 4); the z
//   limit is 558 (No Mercy 560); the weapon grab (state 0x93) is situation 55 (No Mercy 50).
// - The tables are 0x80153C50 / 0x80153378 (No Mercy 0x8014D218 / 0x80145F10); ai_set_mode is inlined.
// Steps:
// - Step 0: the zone's d-pad as the pending word.
// - Step 1, standing: gives up (think) at an opponent in situation 26 / 27 or with place_action_flags 0x60 within 200
//   (perceived); beyond z 558 turns along the barrier (quadrant 0-1: 0x100, 2-3: 0x200); presses C-up and holds
//   the pending d-pad. Situation 55 goes to step 2, others think.
// - Step 2 waits on 55; standing, without weapon_flags 0x01, a chance by the attrs' +6 (table 0x80153378) goes back to
//   step 1; else think.
void ai_mode_112_fetch_crowd_weapon() {
    switch (mem_s32(blk(0x04))) {
    case 0:
        mem_w32(blk(0x04), 1);  // step + 1
        mem_w16(blk(0x10), mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(blk(0x42))));  // the zone's d-pad
        return;
    case 1: {
        s32 sit = mem_s32(blk(0x24));  // the CPU's situation
        if (sit != 1) {
            if (sit == 55)
                mem_w32(blk(0x04), 2);
            else
                ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
            return;
        }
        if ((u32)(mem_s32(blk(0x48)) - 26) < 2u) {  // the opponent's situation 26 or 27
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
            return;
        }
        if ((g_ai_opp->place_action_flags & (place_action_flags::OnFloor | place_action_flags::RaisedPlace)) && (f64)mem_f32(blk(0x60)) < 200.0) {  // the perceived distance
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
            return;
        }
        if (558.0 < (f64)mem_f32(A_AI_SELF_POINT_Z)) {  // the CPU's point z (copy of point_120)
            s32 quadrant = mem_s16(blk(0x40));  // the CPU's quadrant
            if (quadrant >= 0) {
                if (quadrant < 2)
                    mem_w16(blk(0x10), btn::DRight);
                else if (quadrant < 4)
                    mem_w16(blk(0x10), btn::DLeft);
            }
        }
        u16 pending = mem_u16(blk(0x10));
        mem_w16(blk(0x0E), btn::CUp);  // press C-up
        mem_w16(blk(0x0C), pending);   // hold the pending d-pad
        return;
    }
    case 2: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 55)
            return;
        if (sit == 1) {
            const Wrestler *w = g_ai_self;
            if (w->weapon_flags & weapon_flags::HoldingWeapon) {
                ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
                return;
            }
            if (chance_check(mem_s16(0x80153378 + 2u * (u32)(s32)mem_s8(w->attrs + offsetof(WrestlerAttrs, weapon_luck))))) {
                mem_w32(blk(0x04), (u32)sit);  // back to step 1 (the situation's value)
                return;
            }
        }
        ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
        return;
    }
    default:
        return;
    }
}

// N64 0x8011DDF4: AI mode 113, the lock-up (situation 13): pushes toward its zone's d-pad.
// No Mercy: ai_mode_102_lockup_direction (0x80109980).
// - Step 2 presses C-down (4) always (No Mercy C-up or C-right by g_match_type 0x10000) and waits on 29
//   (No Mercy 28).
// - The zone table is 0x80153C50 (No Mercy 0x8014D218); ai_set_mode is inlined.
// - Step 1: pushes toward the zone's d-pad until the CPU is against that side's ropes (step 2); while the
//   opponent is against them, sidesteps by which side of it the CPU is on.
// - Step 2: in the lock-up presses C-down and holds the zone's d-pad; 29 waits; else think.
void ai_mode_113_lockup_direction() {
    switch (mem_s32(blk(0x04))) {
    case 0:
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        mem_w16(blk(0x10), mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(blk(0x42))));
        return;
    case 1: {
        if (mem_s32(blk(0x24)) != 13) {  // the CPU's situation: the lock-up
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
            return;
        }
        u16 pending = mem_u16(blk(0x10));
        if (g_ai_self->wall_dirs & (s32)pending) {
            mem_w32(blk(0x04), 2);
            return;
        }
        if (!(g_ai_opp->wall_dirs & (s32)pending)) {
            mem_w16(blk(0x0C), pending);
            return;
        }
        s32 zone = mem_s16(blk(0x42));
        if (zone == ring_side::Far || zone == ring_side::Near) {
            u16 zone_dpad = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(blk(0x42)));
            // the opponent's and the CPU's point x (copies of point_120)
            mem_w16(blk(0x10), (u16)(zone_dpad | (mem_f32(A_AI_OPP_POINT) < mem_f32(A_AI_SELF_POINT) ? btn::DRight : btn::DLeft)));
        } else if (zone == ring_side::Right || zone == ring_side::Left) {
            u16 zone_dpad = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(blk(0x42)));
            mem_w16(blk(0x10), (u16)(zone_dpad | (mem_f32(A_AI_OPP_POINT_Z) < mem_f32(A_AI_SELF_POINT_Z) ? btn::DUp : btn::DDown)));
        }
        return;
    }
    case 2: {
        s32 situation = mem_s32(blk(0x24));
        if (situation == 13) {
            u16 zone_dpad = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(blk(0x42)));
            mem_w16(blk(0x0E), btn::CDown);  // press C-down
            mem_w16(blk(0x0C), zone_dpad);  // hold the zone's d-pad
        } else if (situation != 29) {
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x8011E044: AI mode 114, in the lock-up (13) walks toward the middle.
// No Mercy: ai_mode_103_walk_around (0x80109BCC).
// - No arena check (No Mercy ring arenas only).
// - The direction to the middle is dir8_to(the CPU's point, a zero point) (No Mercy angle_dir8 of its
//   angle + 2048).
// - The side tables are 0x80153C90 / 0x80153C58 (No Mercy dir8_buttons / 0x8014D220).
// - Step 3 presses C-down (No Mercy C-up) and waits on 29 (No Mercy 28); ai_set_mode is inlined.
// - Step 0: the d-pad of the direction from the CPU's point to the ring centre.
// - Step 1: holds it, sidestepping (the zone's table at 0x80153C58 | a side) while the opponent is
//   against the ropes, until the CPU is (step 2).
// - Step 2: walks along its axis until within 230 of the middle.
// - Step 3: C-down and the zone's d-pad, 29 waits.
void ai_mode_114_walk_around() {
    switch (mem_s32(blk(0x04))) {
    case 0: {
        Vec3 cpu_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};  // the CPU's point copy
        // ? the original's stack point has x and z zeroed and y left unset; dir8_to reads x and z only.
        Vec3 mid = {0.0f, 0.0f, 0.0f};
        s32 dir = dir8_to(&cpu_point, &mid);  // dir8_to
        mem_w16(blk(0x10), mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir));  // the direction's d-pad
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 1: {
        if (mem_s32(blk(0x24)) != 13) {
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
            return;
        }
        if (g_ai_self->wall_dirs != 0) {
            mem_w32(blk(0x04), 2);
            return;
        }
        if (g_ai_opp->wall_dirs != 0) {
            s32 zone = mem_s16(blk(0x42));
            if (zone == ring_side::Far || zone == ring_side::Near) {
                u16 zone_dpad = mem_u16(A_SIDE_IN_DPAD + 2u * (u32)(s32)mem_s16(blk(0x42)));
                mem_w16(blk(0x10), (u16)(zone_dpad | (mem_f32(A_AI_OPP_POINT) < mem_f32(A_AI_SELF_POINT) ? btn::DRight : btn::DLeft)));
            } else if (zone == ring_side::Right || zone == ring_side::Left) {
                u16 zone_dpad = mem_u16(A_SIDE_IN_DPAD + 2u * (u32)(s32)mem_s16(blk(0x42)));
                mem_w16(blk(0x10), (u16)(zone_dpad | (mem_f32(A_AI_OPP_POINT_Z) < mem_f32(A_AI_SELF_POINT_Z) ? btn::DUp : btn::DDown)));
            }
        }
        mem_w16(blk(0x0C), mem_u16(blk(0x10)));
        return;
    }
    case 2: {
        if (mem_s32(blk(0x24)) != 13) {
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
            return;
        }
        s32 zone = mem_s16(blk(0x42));
        if (zone == ring_side::Far || zone == ring_side::Near) {
            f64 x = (f64)mem_f32(A_AI_SELF_POINT);
            if (230.0 < x)
                mem_w16(blk(0x0C), btn::DLeft);
            else if (x < -230.0)
                mem_w16(blk(0x0C), btn::DRight);
            else
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        } else if (zone == ring_side::Right || zone == ring_side::Left) {
            f64 z = (f64)mem_f32(A_AI_SELF_POINT_Z);
            if (230.0 < z)
                mem_w16(blk(0x0C), btn::DDown);
            else if (z < -230.0)
                mem_w16(blk(0x0C), btn::DUp);
            else
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        }
        return;
    }
    case 3: {
        s32 situation = mem_s32(blk(0x24));
        if (situation == 13) {
            u16 zone_dpad = mem_u16(A_SIDE_IN_DPAD + 2u * (u32)(s32)mem_s16(blk(0x42)));
            mem_w16(blk(0x0E), btn::CDown);  // press C-down
            mem_w16(blk(0x0C), zone_dpad);
        } else if (situation != 29) {
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x8011E3D8: AI mode 115, a short walk (0-12 frames, rand_pool_next & 0xC) along or across by
// its ring zone (0 / 2: 0x100 or 0x200, 1 / 3: 0x800 or 0x400 at even odds), while standing; then
// think.
// No Mercy: ai_mode_104_circle (0x80109F50). No difference found (ai_set_mode is inlined).
void ai_mode_115_circle() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        s32 zone = mem_s16(blk(0x42));  // the CPU's ring zone
        if (zone == ring_side::Far || zone == ring_side::Near)
            mem_w16(blk(0x10), chance_check(500) ? btn::DRight : btn::DLeft);
        else if (zone == ring_side::Right || zone == ring_side::Left)
            mem_w16(blk(0x10), chance_check(500) ? btn::DUp : btn::DDown);
        s32 roll = rand_pool_next();
        u16 pending = mem_u16(blk(0x10));
        s32 current_step = mem_s32(blk(0x04));
        mem_w32(blk(0x18), (u32)(roll & 0xC));  // the mode timer
        mem_w16(blk(0x0C), pending);
        mem_w32(blk(0x04), (u32)(current_step + 1));
        return;
    }
    if (step != 1)
        return;
    if (mem_s32(blk(0x24)) == 1) {  // standing
        s32 timer = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)timer);
        if (timer > 0) {
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));
            return;
        }
    }
    ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
}

// N64 0x8011EBA4: AI modes 118-122, a run with a move at its end.
// No Mercy: ai_mode_105_running (0x8010A1D0).
// - The reach is the global 0x8015DA44 (No Mercy AI block AI_REACH) and is not zeroed first, so a mode
//   missing from the table keeps the last reach and leaves the pending word as it was.
// - The table is 0x8015339C and the side table 0x80153C58 (No Mercy 0x80145F20 / 0x8014D220);
//   ai_set_mode is inlined. Otherwise no difference found beyond the numbers.
// - Step 0, the move: 122 A with reach 160, the others the entry for the mode in 0x8015339C (s16 mode,
//   s16 list index, u16 buttons; the reach the f32 at the list block (+0x94) + 8 x index); the reach
//   goes to the global 0x8015DA44.
//   - 118 / 119 hold C-down (step 3).
//   - 120-122 hold C-down with the d-pad away from the opponent (0x80153C58 by dir8_to / 2; step 1), or
//     step 3 when already running (state 3).
// - Step 1 runs to the ropes (2 stays, the rebound 4 step 2, else think).
// - Step 2 waits for the run back (2: step 3, 4 stays, else think).
// - Step 3, running (2): at run step 2 within 170 a skill roll against a striking or grappling
//   opponent (8 / 11) holds L (0x20), else within the reach + 100 the prepared buttons; a rebound (4)
//   mode 132; 5 / 8 / 11 wait; others think.
void ai_mode_118_running() {
    switch (mem_s32(blk(0x04))) {
    case 0: {
        s32 mode = mem_s32(blk(0x00));
        if (mode == ai_mode::RunWithAButtonMove) {
            mem_w16(blk(0x10), btn::A);  // A
            mem_wf32(0x8015DA44, 160.0f);  // the move's reach (No Mercy's AI_REACH)
        } else {
            for (s32 i = 0; i < 4; i++) {
                u32 entry = 0x8015339C + 6u * (u32)i;
                if (mem_s16(entry) == mode) {
                    u32 lists = mem_u32(blk(0x94));  // the slot's list block
                    f32 reach = mem_f32(lists + 8u * (u32)(s32)mem_s16(entry + 2));
                    mem_w16(blk(0x10), mem_u16(entry + 4));
                    mem_wf32(0x8015DA44, reach);
                    break;
                }
            }
        }
        mode = mem_s32(blk(0x00));
        if (mode < ai_mode::RunWithMoveVariant1)
            return;
        if (mode < ai_mode::RunWithMoveVariant3) {
            mem_w16(blk(0x0C), btn::CDown);  // C-down
            mem_w32(blk(0x04), 3);
            return;
        }
        if (mode >= ai_mode::CLeftTurningAway)
            return;
        if (g_ai_self->state == state::Running) {  // already running
            mem_w32(blk(0x04), 3);
            return;
        }
        Vec3 cpu_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};  // the CPU's point copy
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};  // the opponent's
        s32 side = dir8_to(&cpu_point, &opp_point) / 2;  // dir8_to
        mem_w16(blk(0x0C), (u16)(mem_u16(A_SIDE_IN_DPAD + 2u * (u32)side) | btn::CDown));
        mem_w32(blk(0x04), 1);
        return;
    }
    case 1: {
        s32 situation = mem_s32(blk(0x24));
        if (situation == 2)
            return;
        if (situation == 4)
            mem_w32(blk(0x04), 2);
        else
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
        return;
    }
    case 2: {
        s32 situation = mem_s32(blk(0x24));
        if (situation == 2)
            mem_w32(blk(0x04), 3);
        else if (situation != 4)
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
        return;
    }
    case 3:
        switch (mem_s32(blk(0x24))) {  // jump table 0x80156AA8 on situation - 2
        case 2: {
            if (g_ai_self->state_step != 2)
                return;
            if ((f64)mem_f32(blk(0x60)) < 170.0 && chance_check(mem_s32(blk(0x20)))) {  // perceived distance, skill
                s32 opp_situation = mem_s32(blk(0x48));
                if (opp_situation == 8 || opp_situation == 11) {
                    mem_w16(blk(0x0C), btn::L);  // L
                    return;
                }
            }
            if ((f64)mem_f32(blk(0x68)) < (f64)mem_f32(0x8015DA44) + 100.0)  // the distance, the reach
                mem_w16(blk(0x0C), mem_u16(blk(0x10)));
            return;
        }
        case 4:
            ai_set_mode(ai_mode::StopRun);  // No Mercy's StopRun by the pairing (inlined in the asm)
            return;
        case 5: case 8: case 11:
            return;
        default:
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
            return;
        }
    default:
        return;
    }
}

// N64 0x8011EEE4: AI mode 123, before a move at a downed opponent (the return mode, AI block +0x8E):
// whether to drag it to the middle first.
// No Mercy: ai_mode_110_c_left_turn (0x8010A474).
// - The distances are line_xz to the zero point at the globals 0x8015DA48 (x) / 0x8015DA50 (z) (No
//   Mercy vec2_len), zeroed at steps 0 and 1 only.
// - The direction is dir8_to(the opponent's point, that point) into 0x80153C90 (No Mercy angle_dir8 of
//   its angle + 2048).
// - The move table has 8 entries at 0x801533B4 (No Mercy 12 at 0x80145F38) and the moveset records are
//   32 bytes from +0x90 with the flags at +0x1C (No Mercy 36, +0x88, +0x20).
// - The special case is mode 92 with move 3322 through 0x80090888 + 1096 x slot / 0x8016D0B0 (No Mercy
//   2843, 0x8008FA70 + 472 / 0x8015A700).
// - The step-0 drag is not pressed here but in step 1 (as No Mercy).
// - The situations are 62 / 52 (No Mercy 57 / 47).
// - The odds globals are 0x801758D0 / 0x80175130 / 0x80174EF0 / 0x8016D0A4 (No Mercy 0x8016B718 /
//   0x8016B580 / 0x80162A78 / 0x8015A6F4); ai_set_mode is inlined.
// - Not in the ring (where 0x01): the return mode.
// - Yes for mode 8 at a tag side.
// - Yes for a move (table 0x801533B4) whose moveset flags have 0x200 at a tag side or with the opponent
//   beyond 60 of the middle.
// - No within 60 of the middle or nearer it than the CPU.
// - Yes for mode 92 with the slot's move 3322.
// - Else (rule 2, level 2+, the opponent down 31+) a chance by the move.
// - Drags by C-left with the d-pad from the opponent toward the middle (situation 62) till it is within
//   60 of it; 52 / 62 wait, anything else goes to the return mode.
void ai_mode_123_c_left_turn() {
    switch (mem_s32(blk(0x04))) {
    case 0: {
        if (!(mem_u16(blk(0x8A)) & 1)) {  // the where-class: in the ring
            ai_set_mode(mem_s16(blk(0x8E)));  // the return mode (inlined in the asm)
            return;
        }
        // The zero point the distances are taken to: x and z at 0x8015DA48 / 0x8015DA50.
        mem_w32(0x8015DA48, 0);
        mem_w32(0x8015DA50, 0);
        Vec3 mid = {mem_f32(0x8015DA48), mem_f32(0x8015DA4C), mem_f32(0x8015DA50)};
        Vec3 cpu_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};  // the CPU's point copy
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};  // the opponent's
        f32 cpu_distance = line_xz(&cpu_point, &mid, nullptr);
        f32 opp_distance = line_xz(&opp_point, &mid, nullptr);
        if (mem_s16(blk(0x8E)) == ai_mode::GoPinDownedOpponent && ai_tag_side_check()) {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        for (s32 i = 0; i < 8; i++) {
            u32 entry = 0x801533B4 + 4u * (u32)i;  // (s16 move, s16 mode)
            if (mem_s16(blk(0x8E)) != mem_s16(entry + 2))
                continue;
            s32 move_id = mem_s16(entry);
            if (mem_u32(mem_u32(blk(0x90)) + 32u * (u32)move_id + 0x1C) & 0x200) {  // the move's flags
                if (ai_tag_side_check()) {
                    mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
                    return;
                }
                if (60.0 < (f64)opp_distance) {
                    mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
                    return;
                }
            }
            break;
        }
        if ((f64)opp_distance < 60.0 || opp_distance < cpu_distance) {
            ai_set_mode(mem_s16(blk(0x8E)));  // the return mode (inlined in the asm)
            return;
        }
        if (mem_s16(blk(0x8E)) == ai_mode::ApproachDownedOpponentAndActVariant1) {
            s32 slot = g_ai_self->slot;
            s16 anim = mem_s16(A_MOVE_ANIM_236 + (u32)(1096 * slot));  // the slot's move table entry
            if (mem_s16(A_STYLE_ANIMS + 2u * (u32)(s32)anim) == 3322) {
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
                return;
            }
        }
        if (!(mem_u16(blk(0x8A)) & 1) || !(g_match_rules & match_rules::RopeBreak) || mem_s32(blk(0x1C)) < cpu_level::Normal) {  // the CPU level
            ai_set_mode(mem_s16(blk(0x8E)));  // the return mode (inlined in the asm)
            return;
        }
        s32 odds = 0;
        if (mem_s16(blk(0x50)) >= 31) {  // the opponent's down time
            s32 return_mode = mem_s16(blk(0x8E));
            if (return_mode == ai_mode::GoPinDownedOpponent) {
                odds = mem_s8(A_AI_FINISH_PLAN + (u32)(s32)g_ai_self->slot) ? 300 : 150;
            } else {
                for (s32 i = 0; i < 8; i++) {
                    u32 entry = 0x801533B4 + 4u * (u32)i;
                    if (return_mode != mem_s16(entry + 2))
                        continue;
                    s32 move_id = mem_s16(entry);
                    if (mem_u32(mem_u32(blk(0x90)) + 32u * (u32)move_id + 0x1C) & 0x1E00) {
                        s32 slot = g_ai_self->slot;
                        if (mem_s8(A_AI_FINISH_PLAN + (u32)slot))
                            odds = mem_s32(A_AI_FINISHER + 4u * (u32)slot) == move_id ? 1000 : 150;  // the slot's plan move
                        else
                            odds = (mem_s8(A_AI_TRAIT_30) == down_list::ListB || mem_s8(A_AI_TRAIT_31) == down_list::ListB) ? 200 : 50;
                    }
                    break;
                }
            }
        }
        if (chance_check(odds))
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(mem_s16(blk(0x8E)));  // the return mode (inlined in the asm)
        return;
    }
    case 1: {
        if (mem_s32(blk(0x24)) != 1) {  // standing
            ai_set_mode(mem_s16(blk(0x8E)));  // the return mode (inlined in the asm)
            return;
        }
        mem_w32(0x8015DA48, 0);
        mem_w32(0x8015DA50, 0);
        mem_w16(blk(0x0C), btn::CLeft);  // hold C-left
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
        Vec3 mid = {mem_f32(0x8015DA48), mem_f32(0x8015DA4C), mem_f32(0x8015DA50)};
        s32 dir = dir8_to(&opp_point, &mid);  // dir8_to: from the opponent toward the middle
        mem_w16(blk(0x0C), (u16)(mem_u16(blk(0x0C)) | mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir)));
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 2: {
        if (mem_s32(blk(0x24)) != 62) {
            ai_set_mode(mem_s16(blk(0x8E)));  // the return mode (inlined in the asm)
            return;
        }
        // The zero point is not rewritten here: the globals as they are.
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
        Vec3 mid = {mem_f32(0x8015DA48), mem_f32(0x8015DA4C), mem_f32(0x8015DA50)};
        if ((f64)line_xz(&opp_point, &mid, nullptr) < 60.0) {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        mem_w16(blk(0x0C), btn::CLeft);
        s32 dir = dir8_to(&opp_point, &mid);
        mem_w16(blk(0x0C), (u16)(mem_u16(blk(0x0C)) | mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir)));
        return;
    }
    case 3: {
        s32 situation = mem_s32(blk(0x24));
        if (situation != 52 && situation != 62)
            ai_set_mode(mem_s16(blk(0x8E)));  // the return mode (inlined in the asm)
        return;
    }
    default:
        return;
    }
}

// N64 0x8011F78C: AI mode 127, an L duck (state 0x1D) at a runner.
// No Mercy: ai_mode_114_l_vs_runner (0x8010AC3C).
// - The side distance is inlined (230 -/+ the CPU point copy's z / x; No Mercy calls ai_side_distance)
//   and a side out of 0-3 would leave it unset.
// - The side's d-pad is kept in the global 0x8015DA58 (u16; No Mercy AI block +0x9C, s32) from the
//   table 0x80153C50.
// - The trait word is attrs +0x30 (No Mercy +0x34).
// - The dodge situations are 63 and 52 (No Mercy 58 and 47); it ends in mode 18 (No Mercy 15);
//   ai_set_mode is inlined.
// - Step 0: picks the ring side away from the opponent (the CPU's direction to it / 2, xor 2), notes
//   that side's d-pad (0x80153C50) at 0x8015DA58, and with mode flag 0x40 and that side nearer than
//   200, 70% of the time makes it the pending d-pad (else none).
// - Step 1, standing (situation 1): once the runner has turned in (facing apart by 1025 or more) within
//   260, holds L, with the side's d-pad by attrs +0x30 bits 0x100000 / 0x400000 (50%); while the
//   opponent is in situation 2 / 3 it holds the pending d-pad (unless against that side).
// - Steps 2 / 3: wait out the dodge (situations 63, then 52 / 63) and end in mode 18.
void ai_mode_127_l_vs_runner() {
    const Wrestler *w = g_ai_self;
    switch (mem_s32(blk(0x04))) {  // the step
    case 0: {
        Vec3 cpu_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};  // the CPU's point copy
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};  // the opponent's
        s32 side = (dir8_to(&cpu_point, &opp_point) / 2) ^ 2;  // dir8_to: the side away from the opponent
        f32 side_distance;
        switch (side) {
        case ring_side::Far: side_distance = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT_Z)); break;
        case ring_side::Right: side_distance = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT)); break;
        case ring_side::Near: side_distance = (f32)((f64)mem_f32(A_AI_SELF_POINT_Z) + 230.0); break;
        case ring_side::Left: side_distance = (f32)((f64)mem_f32(A_AI_SELF_POINT) + 230.0); break;
        default:
            // ? the asm leaves f20 (the distance) holding the caller's value; dir8_to returns 0-7,
            // so the side is always 0-3 and this is not reached.
            VP_UNDECOMPILED("side out of 0-3: the distance is the caller's f20");
        }
        mem_w16(0x8015DA58, mem_u16(A_SIDE_DPAD + 2u * (u32)side));  // the side's d-pad
        if ((mem_u8(blk(0x88)) & 0x40) && (f64)side_distance < 200.0 && chance_check(700))  // mode flags
            mem_w16(blk(0x10), mem_u16(0x8015DA58));  // pending: step to that side
        else
            mem_w16(blk(0x10), 0);
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 1:
        if (mem_s32(blk(0x24)) != 1) {  // the CPU's situation: not standing
            ai_set_mode(ai_mode::Think);  // think (inlined)
            return;
        }
        if (abs_i(angle_diff(w->facing, g_ai_opp->facing)) >= 1025 &&
            (f64)mem_f32(blk(0x60)) < 260.0) {  // perceived distance
            mem_w16(blk(0x0C), btn::L);  // hold L
            if (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::LeapRunner)
                mem_w16(blk(0x0C), mem_u16(0x8015DA58) | btn::L);
            if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, traits)) & trait::LeapOrDropRunner) && chance_check(500))
                mem_w16(blk(0x0C), mem_u16(blk(0x0C)) | mem_u16(0x8015DA58));
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        if ((u32)(mem_s32(blk(0x48)) - 2) < 2) {  // the opponent's situation 2 or 3
            u16 pending = mem_u16(blk(0x10));
            if (!((u32)pending & (u32)w->wall_dirs))
                mem_w16(blk(0x0C), pending);  // hold the pending d-pad
            return;
        }
        ai_set_mode(ai_mode::Think);  // think (inlined)
        return;
    case 2:
        if (mem_s32(blk(0x24)) == 63)
            mem_w32(blk(0x04), 3);
        else
            ai_set_mode(ai_mode::Think);  // think (inlined)
        return;
    case 3: {
        s32 situation = mem_s32(blk(0x24));
        if (situation != 52 && situation != 63)
            ai_set_mode(ai_mode::AfterWhipDecision);  // No Mercy's AfterWhipDecision by the counterpart (inlined)
        return;
    }
    default:
        return;
    }
}

// N64 0x8011FC98: AI mode 129, C-down off two ropes, then a running B.
// No Mercy: ai_mode_116_run_ropes (0x8010B004).
// - The hold situations in steps 0 / 2 are 47 / 60 / 2 (No Mercy 42 / 55 / 2); step 5 waits on 10 / 52
//   (No Mercy 10 / 47); the run-on mode is 132.
// - The distance and the reach to the lying body are AI block +0x68 / +0x84; ai_set_mode is inlined.
// - The situation is read after the step dispatch (No Mercy reads it first; same value).
// - Steps 0-3 alternate running (situation 2) and rebounding (situation 4), holding C-down.
// - Then on the third run B (pressed and held) once within reach of the lying body (+0x84).
// - A finisher check after the strike (situation 10); a third rebound (4) instead goes to mode 132.
void ai_mode_129_run_ropes() {
    switch (mem_u32(blk(0x04))) {  // the step (compared unsigned: a negative step does nothing)
    case 0:
    case 2: {
        s32 situation = mem_s32(blk(0x24));  // the CPU's situation
        if (situation == 4)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else if (situation == 2 || situation == 47 || situation == 60)
            mem_w16(blk(0x0C), btn::CDown);  // hold C-down
        else
            ai_set_mode(ai_mode::Think);  // think (inlined)
        return;
    }
    case 1:
    case 3: {
        s32 situation = mem_s32(blk(0x24));
        if (situation == 2) {
            mem_w16(blk(0x0C), btn::CDown);  // hold C-down
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        } else if (situation != 4) {
            ai_set_mode(ai_mode::Think);  // think (inlined)
        }
        return;
    }
    case 4: {
        s32 situation = mem_s32(blk(0x24));
        if (situation == 4) {
            ai_set_mode(ai_mode::StopRun);  // No Mercy's StopRun by the counterpart (inlined)
        } else if (situation == 10) {
            mem_w32(blk(0x04), 5);
        } else if (situation != 2) {
            ai_set_mode(ai_mode::Think);  // think (inlined)
        } else if (mem_f32(blk(0x68)) < mem_f32(blk(0x84))) {  // distance < reach (c.lt.s)
            mem_w16(blk(0x0E), btn::B);  // press B
            mem_w16(blk(0x0C), btn::B);  // hold B
        }
        return;
    }
    case 5: {
        s32 situation = mem_s32(blk(0x24));
        if (situation == 10 || situation == 52)
            return;
        if (situation != 1 || !ai_finisher_check())
            ai_set_mode(ai_mode::Think);  // think (inlined)
        return;
    }
    default:
        return;
    }
}

// N64 0x8011FEDC: AI mode 130, the lock-up (situation 13) into a whip and a timed run off the ropes.
// No Mercy: ai_mode_117_lockup_react (0x8010B1C4).
// - The whip situation is 29 (No Mercy 28); the corner situations are 21 / 24 and the whipped ones 30 / 32
//   (No Mercy 20 / 23, 29 / 31).
// - The quarter is kept in the global 0x8015DA5C (No Mercy AI block +0x9C) and its d-pad from
//   0x80153C50.
// - walk_speed is called (self, 0, 2) where No Mercy passes (self, 8).
// - The side distance is inlined (a side out of 0-3 would leave f20 unset).
// - The opponent's held test is place_action_flags 0x03 (No Mercy action_flags 0x03); the run-on mode is 132;
//   ai_set_mode is inlined.
// - Step 0: presses and holds the pending buttons until the whip (29).
// - Step 1: the opponent slumped in or stumbling out of the corner (21, 24), a timed run: its quarter's
//   corner distance (AI block +0x74) x 0.2945 less the CPU's walk to that side and back plus 18.
// - Step 2: then C-down with the side's d-pad.
// - Steps 3-5: off the ropes (4, 2, 4), and on the rebound (state step 2) L at a near striker or grappler
//   (within 185, a skill chance, situation 8 / 11), A at an opponent without place_action_flags 0x03, else by skill a
//   roll of R (20%) / L (40%), otherwise mode 132.
void ai_mode_130_lockup_react() {
    switch (mem_u32(blk(0x04))) {  // the step (compared unsigned)
    case 0: {
        if (!(mem_u16(blk(0x8A)) & 1)) {  // where bits
            ai_set_mode(ai_mode::Think);  // think (inlined)
            return;
        }
        s32 situation = mem_s32(blk(0x24));  // the CPU's situation
        if (situation == 13) {
            u16 pending = mem_u16(blk(0x10));
            mem_w16(blk(0x0E), pending);  // press the pending buttons
            mem_w16(blk(0x0C), pending);  // and hold them
        } else if (situation == 29) {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        } else {
            ai_set_mode(ai_mode::Think);  // think (inlined)
        }
        return;
    }
    case 1: {
        s32 opp_situation = mem_s32(blk(0x48));  // the opponent's situation
        if (opp_situation == 21 || opp_situation == 24) {
            s32 quarter = mem_s16(blk(0x52));  // the opponent's quarter
            f32 corner_distance = mem_f32(blk(0x74) + 4u * (u32)quarter);
            mem_w32(0x8015DA5C, (u32)quarter);
            s32 lead = (s32)((f64)corner_distance * 0.29454545454545455);
            f32 speed = walk_speed(g_ai_self, nullptr, 2);
            f32 side_distance;
            switch (mem_s32(0x8015DA5C)) {
            case 0: side_distance = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT_Z)); break;  // the CPU's point copy
            case 1: side_distance = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT)); break;
            case 2: side_distance = (f32)((f64)mem_f32(A_AI_SELF_POINT_Z) + 230.0); break;
            case 3: side_distance = (f32)((f64)mem_f32(A_AI_SELF_POINT) + 230.0); break;
            default:
                // ? the asm uses f20 (the distance) as the caller left it; the quarter is 0-3 in
                // practice.
                VP_UNDECOMPILED("quarter out of 0-3: the distance is the caller's f20");
            }
            f32 walk_frames = (side_distance + side_distance) / speed + 18.0f;
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            mem_w32(blk(0x18), (u32)(lead - (s32)walk_frames));  // the mode timer
        } else if (opp_situation != 30 && opp_situation != 32) {
            ai_set_mode(ai_mode::Think);  // think (inlined)
        }
        return;
    }
    case 2: {
        s32 timer = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)timer);
        if (timer > 0)
            return;
        u16 buttons = mem_u16(A_SIDE_DPAD + 2u * (u32)mem_s32(0x8015DA5C)) | btn::CDown;  // the quarter's d-pad + C-down
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        mem_w16(blk(0x0C), buttons);
        return;
    }
    case 3: {
        s32 situation = mem_s32(blk(0x24));
        if (situation == 2)
            return;
        if (situation == 4)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(ai_mode::Think);  // think (inlined)
        return;
    }
    case 4: {
        s32 situation = mem_s32(blk(0x24));
        if (situation == 2)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else if (situation != 4)
            ai_set_mode(ai_mode::Think);  // think (inlined)
        return;
    }
    case 5: {
        s32 situation = mem_s32(blk(0x24));
        if (situation == 4) {
            ai_set_mode(ai_mode::StopRun);  // No Mercy's StopRun by the counterpart (inlined)
            return;
        }
        if (situation == 5 || situation == 11)
            return;
        if (situation != 2) {
            ai_set_mode(ai_mode::Think);  // think (inlined)
            return;
        }
        if (g_ai_self->state_step != 2)
            return;
        if ((f64)mem_f32(blk(0x60)) < 185.0 && chance_check(mem_s32(blk(0x20)))) {  // perceived distance; skill
            s32 opp_situation = mem_s32(blk(0x48));
            if (opp_situation == 8 || opp_situation == 11) {
                mem_w16(blk(0x0C), btn::L);  // hold L
                return;
            }
        }
        if (!(g_ai_opp->place_action_flags & 3)) {
            mem_w16(blk(0x0C), btn::A);  // hold A
            return;
        }
        if (chance_check(mem_s32(blk(0x20)))) {  // skill
            s32 roll = rand_pool_next();
            if (roll < 200) {
                mem_w16(blk(0x0C), btn::R);  // hold R
                return;
            }
            if (roll < 600) {
                mem_w16(blk(0x0C), btn::L);  // hold L
                return;
            }
        }
        ai_set_mode(ai_mode::StopRun);  // inlined
        return;
    }
    default:
        return;
    }
}

// N64 0x801203C4: AI mode 131, runs around the apron toward the partner's opponent's side.
// No Mercy: ai_mode_118_apron_walk_to_tag (0x8010B544).
// - The target is the global 0x8015DA60..68 (No Mercy AI block +0xA4..+0xAC) and its y is not written
//   (No Mercy zeroes +0xA8); the side coordinate is 265, as in No Mercy.
// - The partner's opponent is the pointer 0x801758D4; the d-pad tables are 0x801533D4 / 0x80153C58.
// - The arrival situation is 53 (No Mercy 48); the opponent's test is role_flags 0x08 (No Mercy 0x10).
// - The focus switch is ai_press_focus_switch; the walk-on mode is 78; ai_set_mode is inlined.
// - Step 0: holds its zone's d-pad (0x801533D4) with C-down, notes the zone's other d-pad (0x80153C58)
//   as pending, and sets the target (0x8015DA60 x / 0x8015DA68 z) at 265 on its side, 175 past the
//   partner's opponent's point.
// - While running (situation 2): presses all four d-pad bits (0xF00) within 50 of the target.
// - On the apron (situation 1): C-up with the inward d-pad of its present zone (climbs in) when
//   illegal_man_may_be_in_ring allows (100 frames at most).
// - Once there (situation 53, then 1): with its opponent role_flags 0x08 the focus switch
//   (ai_press_focus_switch), otherwise mode 78 beyond 170, else think.
void ai_mode_131_apron_walk_to_tag() {
    const Wrestler *w = g_ai_self;
    switch (mem_s32(blk(0x04))) {  // the step
    case 0: {
        mem_w16(blk(0x0C), mem_u16(0x801533D4 + 2u * (u32)(s32)w->ring_zone) | btn::CDown);  // hold zone d-pad + C-down
        mem_w16(blk(0x10), mem_u16(A_SIDE_IN_DPAD + 2u * (u32)(s32)w->ring_zone));    // pending
        const Wrestler *partner_opp = wrestler_ptr(mem_u32(A_AI_PARTNER_OPP));  // the partner's opponent
        switch (w->ring_zone) {
        case ring_side::Far:
            mem_wf32(0x8015DA68, 265.0f);
            mem_wf32(0x8015DA60, (f32)((f64)partner_opp->point_120.x - 175.0));
            break;
        case ring_side::Right:
            mem_wf32(0x8015DA60, 265.0f);
            mem_wf32(0x8015DA68, (f32)((f64)partner_opp->point_120.z - 175.0));
            break;
        case ring_side::Near:
            mem_wf32(0x8015DA68, -265.0f);
            mem_wf32(0x8015DA60, (f32)((f64)partner_opp->point_120.x + 175.0));
            break;
        case ring_side::Left:
            mem_wf32(0x8015DA60, -265.0f);
            mem_wf32(0x8015DA68, (f32)((f64)partner_opp->point_120.z + 175.0));
            break;
        default:
            break;
        }
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 1: {
        if (mem_s32(blk(0x24)) != 2) {  // the CPU's situation: not running
            ai_set_mode(ai_mode::Think);  // think (inlined)
            return;
        }
        Vec3 cpu_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};  // the CPU's point copy
        Vec3 target = {mem_f32(0x8015DA60), mem_f32(0x8015DA64), mem_f32(0x8015DA68)};  // the target
        if ((f64)line_xz(&cpu_point, &target, nullptr) < 50.0)
            mem_w16(blk(0x0E), btn::DPad);  // press all four d-pad bits
        mem_w32(blk(0x18), 100);  // the mode timer
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 2: {
        s32 situation = mem_s32(blk(0x24));
        if (situation == 2) {
            Vec3 cpu_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
            Vec3 target = {mem_f32(0x8015DA60), mem_f32(0x8015DA64), mem_f32(0x8015DA68)};
            if ((f64)line_xz(&cpu_point, &target, nullptr) < 50.0)
                mem_w16(blk(0x0E), btn::DPad);
        } else if (situation == 53) {
            mem_w32(blk(0x04), 3);
        } else if (situation != 1) {
            ai_set_mode(ai_mode::Think);  // think (inlined)
        } else {
            s32 timer = mem_s32(blk(0x18)) - 1;
            mem_w32(blk(0x18), (u32)timer);
            if (timer < 0) {
                ai_set_mode(ai_mode::Think);  // think (inlined)
            } else if (illegal_man_may_be_in_ring(w->slot)) {
                mem_w16(blk(0x0E), btn::CUp);  // press C-up
                mem_w16(blk(0x0C), mem_u16(A_SIDE_IN_DPAD + 2u * (u32)(s32)w->ring_zone));
            }
        }
        return;
    }
    case 3: {
        s32 situation = mem_s32(blk(0x24));
        if (situation == 53)
            return;
        if (situation != 1) {
            ai_set_mode(ai_mode::Think);  // think (inlined)
        } else if (g_ai_opp->role_flags & role_flags::Legal) {
            ai_press_focus_switch();  // the focus switch (No Mercy's ai_press_focus_switch)
        } else if (170.0 < (f64)mem_f32(blk(0x60))) {  // perceived distance
            ai_set_mode(ai_mode::RunInDirection);  // No Mercy's RunInDirection by the counterpart (inlined)
        } else {
            ai_set_mode(ai_mode::Think);  // think (inlined)
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x80120C38: AI mode 135, in the lock-up (state 84): turns the CPU to face away from the ring's
// centre, pushes that way, then presses a direction with C-down.
// No Mercy: ai_mode_120_lockup (0x8010B8F8).
// - The direction and distance out are dir8_to / the xz distance from the origin to the CPU's point
//   copy (dir8_to / line_xz; No Mercy vec_xz_angle / vec2_len of the point), and step 3 calls the
//   distance again.
// - The turn-direction flag is the global 0x8015DA70 (No Mercy AI block +0x9C): step 0 sets it to 1 when
//   the outward direction is a side, 0 when it is a corner.
// - The centre-ward d-pad in step 1 is dir8_to from the CPU's point to the origin into 0x80153C90 (No
//   Mercy rotates the out angle by 2048).
// - Step 6 returns to the step in the global 0x8015DA74, set to 1 by step 1 (No Mercy: step 1).
// - State 84 (No Mercy LockupAttacker); tables 0x801533DC / 0x801533EC / 0x80153C30 / 0x80153C10 /
//   0x80153C90 / 0x80153C50; ai_set_mode is inlined.
// - Turn (while the CPU is 75 or more out and not facing straight out): facing the centre, the d-pad at
//   0x801533DC by the outward direction, or at 0x801533EC with 0x8015DA70 set, to start the turn. Else,
//   when it shares the opponent's zone or quarter and is not within 512 of its quarter's or zone's
//   outward angle, 10 frames of the d-pad toward the centre: the lock-up turns the attacker's back to
//   the pressed direction (grapple_walk).
// - Push: the facing's d-pad held while the count timer is 31 or more and within 130 of the centre.
// - Then ai_lockup_dir_move's d-pad with C-down, pressed and held until the lock-up (situation 13)
//   resolves.
void ai_mode_135_lockup() {
    const Wrestler *w = g_ai_self;
    s32 facing_dir = angle_dir8(w->facing);
    // The ring's centre, on the stack: the original zeroes x and z and leaves y unset; the callees
    // read x and z only.
    Vec3 origin = {0.0f, 0.0f, 0.0f};
    Vec3 cpu_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};  // the CPU's point copy
    s32 out_dir = dir8_to(&origin, &cpu_point);       // dir8_to: the CPU's direction from the centre
    f32 out_distance = line_xz(&origin, &cpu_point, nullptr);  // its xz distance from the centre
    if (w->state != state::LockupAttacker) {  // the lock-up (No Mercy LockupAttacker)
        ai_set_mode(ai_mode::Think);  // think (inlined)
        return;
    }
    switch (mem_u32(blk(0x04))) {  // the step (compared unsigned)
    case 0:
        if ((f64)out_distance < 75.0 || facing_dir == out_dir) {
            mem_w32(blk(0x04), 2);
        } else {
            mem_w32(0x8015DA70, (out_dir & 1) ? 0u : 1u);
            mem_w32(blk(0x04), 1);
        }
        return;
    case 1:
        if ((f64)out_distance < 75.0 || facing_dir == out_dir) {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        if ((facing_dir ^ 4) == out_dir) {  // facing the centre: start the turn
            mem_w16(blk(0x0C), mem_u16((mem_s32(0x8015DA70) ? 0x801533EC : 0x801533DC) + 2u * (u32)out_dir));
            return;
        }
        if (mem_s16(blk(0x42)) != mem_s16(blk(0x54)) && mem_s16(blk(0x40)) != mem_s16(blk(0x52))) {
            // zone and quarter both differ from the opponent's
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        if (abs_i(angle_diff(mem_s32(A_CORNER_OUT_ANGLES + 4u * (u32)(s32)mem_s16(blk(0x40))), w->facing)) < 512 ||
            abs_i(angle_diff(mem_s32(A_SIDE_ANGLES + 4u * (u32)(s32)mem_s16(blk(0x42))), w->facing)) < 512) {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        {
            Vec3 current_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
            u16 buttons = mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir8_to(&current_point, &origin));  // the d-pad toward the centre
            mem_w32(0x8015DA74, 1);  // the step to return to after step 6
            mem_w32(blk(0x18), 10);  // the mode timer
            mem_w16(blk(0x10), buttons);
            mem_w16(blk(0x0C), buttons);
            mem_w32(blk(0x04), 6);
        }
        return;
    case 2:
        mem_w16(blk(0x10), mem_u16(A_DIR8_BUTTONS + 2u * (u32)facing_dir));  // the facing's d-pad
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 3: {
        if ((s16)w->count_timer < 31) {  // read as s16 (lh)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        Vec3 current_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
        if ((f64)line_xz(&origin, &current_point, nullptr) < 130.0)
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // hold the pending d-pad
        else
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 4: {
        u16 buttons = mem_u16(A_SIDE_DPAD + 2u * (u32)ai_lockup_dir_move()) | btn::CDown;  // with C-down
        mem_w16(blk(0x10), buttons);
        mem_w16(blk(0x0C), buttons);
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 5:
        if (mem_s32(blk(0x24)) != 13) {  // the CPU's situation: not the lock-up
            ai_set_mode(ai_mode::Think);  // think (inlined)
            return;
        }
        mem_w16(blk(0x0E), mem_u16(blk(0x10)));  // press the pending buttons
        mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // and hold them
        return;
    case 6: {
        mem_w16(blk(0x0C), mem_u16(blk(0x10)));
        s32 timer = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)timer);
        if (timer < 0)
            mem_w32(blk(0x04), mem_u32(0x8015DA74));
        return;
    }
    default:
        return;
    }
}

// N64 0x8010E108: mode 2, a grapple with a detour.
// No Mercy: ai_mode_2_grapple_approach (0x800FDA7C).
// - The detour modes are 111 / 105 (No Mercy 100 / 94) and the corner situation 21 (No Mercy 20).
// - The where-class is AI block +0x8A with 0x8401 and 0x10 (No Mercy 0x101 and 0x08).
// - The dazed special test is attrs +0x38's high half (No Mercy +0x3C) and, with meter_flags 0x08, a new
//   test of the word's 0xC0000 bits == 0x40000 instead.
// - The corner masks are 0x1800000 with 0x800000 / 0x1000000 (No Mercy 0x600000 with 0x200000 /
//   0x400000).
// - The weak-opponent byte is 0x801758D0 (No Mercy 0x8016B718); ai_faced_by and ai_set_mode are
//   inlined.
// - Step 0, by the opponent's situation:
//   - Dazed (16) with where-class 0x8401 in finisher mode (meter_flags 0x04): facing the CPU goes on to
//     step 1; turned away, with meter_flags 0x08 the attrs +0x38 word & 0xC0000 == 0x40000, else its high
//     half 0x01 without 0x02: mode 111 (coming back to this mode, +0x8E).
//   - Otherwise (dazed) with where-class 0x10 and the opponent turned away mode 0, else step 1.
//   - Slumped in the corner (21): in finisher mode mode 105 when the attrs +0x38 & 0x1800000 suits the
//     opponent's side (0x800000 face down, pose_flags 0x01, 0x1000000 face up), else step 1; not in
//     finisher mode without the weak-opponent byte a 15% roll for mode 105, else step 1.
//   - Anything else step 1.
// - Step 1: A.
// - Step 2: the attempt (0x53) holds A; standing again: mode 1 (at step 1); anything else mode 0.
void ai_mode_2_grapple_approach() {
    s32 step = mem_s32(blk(0x04));
    if (step == 1) {
        mem_w16(blk(0x8E), 0);       // no mode to come back to
        mem_w16(blk(0x0C), btn::A);  // hold A
        mem_w32(blk(0x04), (u32)(step + 1));
        return;
    }
    if (step == 2) {
        s32 cpu_state = g_ai_self->state;
        if (cpu_state == state::Standing) {  // standing again
            ai_set_mode(ai_mode::EngageNearbyOpponent);
            mem_w32(blk(0x04), (u32)cpu_state);  // step 1
        } else if (cpu_state == state::GrappleAttempt) {  // 0x53, the grapple attempt
            mem_w16(blk(0x0C), btn::A);
        } else {
            ai_set_mode(ai_mode::Think);  // think
        }
        return;
    }
    if (step != 0)
        return;
    s32 opp_situation = mem_s32(blk(0x48));  // the opponent's situation
    if (opp_situation == 16) {  // dazed
        if ((mem_u16(blk(0x8A)) & 0x8401) && (g_ai_self->meter_flags & meter_flags::FinisherMode)) {
            if (ai_faced_by(g_ai_self, g_ai_opp)) {
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
                return;
            }
            Wrestler *w = g_ai_self;
            if (w->meter_flags & meter_flags::FinisherTauntBoost) {
                if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0xC0000) == 0x40000) {
                    mem_w16(blk(0x8E), (u16)mem_s32(blk(0x00)));  // come back to this mode
                    ai_set_mode(ai_mode::SpinDazedOpponent);
                    return;
                }
            } else {
                u16 attrs_high = mem_u16(w->attrs + offsetof(WrestlerAttrs, has_move_b));
                if (!(attrs_high & 2) && (attrs_high & 1)) {
                    mem_w16(blk(0x8E), (u16)mem_s32(blk(0x00)));
                    ai_set_mode(ai_mode::SpinDazedOpponent);
                    return;
                }
            }
        }
        if (!(mem_u16(blk(0x8A)) & 0x10) || ai_faced_by(g_ai_self, g_ai_opp)) {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        ai_set_mode(ai_mode::Think);  // think
        return;
    }
    if (opp_situation == 21) {  // slumped in the corner
        Wrestler *w = g_ai_self;
        if (w->meter_flags & meter_flags::FinisherMode) {
            u32 want = (g_ai_opp->pose_flags & pose_flags::FaceDown) ? 0x800000u : 0x1000000u;  // face down / face up
            if ((mem_u32(w->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x1800000) == want) {
                mem_w16(blk(0x8E), (u16)mem_s32(blk(0x00)));
                ai_set_mode(ai_mode::CornerSetUp);
                return;
            }
        } else if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)w->slot) == 0 && chance_check(150)) {  // the weak-opponent byte
            mem_w16(blk(0x8E), (u16)mem_s32(blk(0x00)));
            ai_set_mode(ai_mode::CornerSetUp);
            return;
        }
    }
    mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
}

// N64 0x8010F740: modes 8-11, the pin: walks to an opponent that is down (situation 15; else mode 0).
// No Mercy: ai_mode_8_go_pin (0x800FEB14).
// - Modes 10 / 11 are new (the C-left first).
// - Mode 8's give-up test is AI block +0x8A 0x01 and rule 0x100 (No Mercy where 0x01 and rule 0x4000).
// - The situations are 58 / 52 (No Mercy 53 / 47); ai_set_mode is inlined.
// - Step 0: holds the d-pad toward it until within its body's reach.
// - Step 1: mode 10 with the opponent face down (pose_flags 0x01), or mode 11 with it face up, presses
//   C-left (step 2); mode 8 without where-class 0x01 and rule 0x100 goes back to mode 0; else step 4.
// - Step 2: waits for its own situation 58, else mode 0.
// - Step 3: stays through 52 / 58 and goes on standing (1), else mode 0.
// - Step 4: L (the cover) and mode 0.
void ai_mode_8_go_pin() {
    if (mem_s32(blk(0x48)) != 15) {  // the opponent is not down
        ai_set_mode(ai_mode::Think);
        return;
    }
    switch ((u32)mem_s32(blk(0x04))) {
    case 0:
        mem_w16(blk(0x8E), 0);
        // AI block +0x84: the distance to the opponent's body; +0x68: the distance to the opponent
        if (mem_f32(blk(0x84)) < mem_f32(blk(0x68))) {
            Vec3 cpu_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};  // the CPU's point copy
            Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};  // the opponent's point copy
            s32 dir = dir8_to(&cpu_point, &opp_point);  // dir8_to
            mem_w16(blk(0x0C), mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir));  // held: the d-pad bits for that direction
        } else {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        }
        return;
    case 1: {
        s32 mode = mem_s32(blk(0x00));
        if (mode == ai_mode::CLeftAtFaceDownOpponentElsePin) {
            if (g_ai_opp->pose_flags & pose_flags::FaceDown) {
                mem_w16(blk(0x0C), btn::CLeft);  // C-left
                mem_w32(blk(0x04), 2);
                return;
            }
        } else if (mode == ai_mode::CLeftAtFaceUpOpponentElsePin) {
            if (!(g_ai_opp->pose_flags & pose_flags::FaceDown)) {
                mem_w16(blk(0x0C), btn::CLeft);  // C-left
                mem_w32(blk(0x04), 2);
                return;
            }
        } else if (mode == ai_mode::GoPinDownedOpponent) {
            if (!(mem_u16(blk(0x8A)) & 1) && !(g_match_rules & match_rules::FallsCountAnywhere)) {
                ai_set_mode(ai_mode::Think);
                return;
            }
        }
        mem_w32(blk(0x04), 4);
        return;
    }
    case 2:
        if (mem_s32(blk(0x24)) == 58)  // its own situation
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(ai_mode::Think);
        return;
    case 3: {
        s32 situation = mem_s32(blk(0x24));
        if (situation == 52 || situation == 58)
            return;
        if (situation == 1)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(ai_mode::Think);
        return;
    }
    case 4:
        mem_w16(blk(0x0C), btn::L);  // L: the cover
        ai_set_mode(ai_mode::Think);
        return;
    default:
        return;
    }
}

// N64 0x800FD3DC: the CPU's decider for where-classes 0x01 / 0x02 (ai_choose_mode).
// - ai_decide_tag, then tag out (71).
// - The opponent on the apron (block +0x8A 0x02): with block +0x88 0x40 and beyond 170 mode 13;
//   outside rules 0x404 on a 20% roll the trait 0x80175B68 chance (0x801526A0) for 43 unless 36 or
//   37 is among the slot's last ten modes, else beyond 170 mode 13.
// - By situation: 26 / 27 ai_decide_wait_or_engage, 21 / 31 ai_decide_in_ring_main, 43
//   ai_decide_vs_carried, 45 by distance (beyond 170 ai_try_running_attack(1); under 130 the trait
//   0x80175AB8 chance (0x80152694) for 12, else 1; otherwise 58).
// - The opponent on the apron and the CPU in finisher mode (meter_flags 0x04): 58 beyond 130, else 2.
// - Then ai_vs_runner_armed.
// - Then, unless the CPU has trait StyleShoot, helping a strong grapple attempt (state 83, grapple_flags
//   0x04; not both in finisher mode) by a wrestler without trait StyleShoot:
//   - in types 0x100 (slot ^ 2) and 0x200 (the partner) the friend's, in the ring: on the same opponent
//     within 160 mode 1; on another, the friend within 160, ai_press_focus_switch on a skill roll;
//   - in others that of any loaded wrestler not out: the same, but with the one it is on within 160
//     and sharing a place_action_flags 0x78 place with the CPU.
// - Then ai_decide_at_distance, against an opponent with meter_flags 0x04 ai_decide_change_area, else
//   ai_decide_standing.
void ai_decide_in_ring() {
    if (ai_decide_tag())
        return;
    if (ai_wants_tag_out(g_ai_self)) {
        ai_set_mode(ai_mode::WalkToPartnerAndTag);
        return;
    }
    if (mem_u16(blk(0x8A)) & 2) {
        if ((mem_u8(blk(0x88)) & 0x40) && 170.0 < (f64)mem_f32(blk(0x60))) {  // the opponent's distance
            ai_set_mode(ai_mode::RunAndStrike);
            return;
        }
        if (!(g_match_rules & (match_rules::InRingOnly | match_rules::OverTheTop)) && chance_check(200)) {
            if (chance_check(mem_s16(0x801526A0 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)))) {
                u32 hist = A_AI_MODE_HISTORY + 20u * (u32)(s32)g_ai_self->slot;  // this slot's last ten modes
                s32 found = 0;
                for (s32 i = 0; i < 10; i++)
                    if (mem_s16(hist + 2u * (u32)i) == ai_mode::HeadForRing) { found = 1; break; }
                if (!found) {
                    hist = A_AI_MODE_HISTORY + 20u * (u32)(s32)g_ai_self->slot;
                    for (s32 i = 0; i < 10; i++)
                        if (mem_s16(hist + 2u * (u32)i) == ai_mode::HeadForRingAlternate) { found = 1; break; }
                    if (!found) {
                        ai_set_mode(ai_mode::LeaveRingThroughRopes);
                        return;
                    }
                }
            }
            if (170.0 < (f64)mem_f32(blk(0x60))) {
                ai_set_mode(ai_mode::RunAndStrike);
                return;
            }
        }
    }
    s32 situation = mem_s32(blk(0x48));
    if ((u32)(situation - 26) < 2) {
        ai_decide_wait_or_engage();
        return;
    }
    if (situation == 21 || situation == 31) {
        ai_decide_in_ring_main();
        return;
    }
    if (situation == 43) {
        if (ai_decide_vs_carried())
            return;
    }
    if (mem_s32(blk(0x48)) == 45) {
        f64 dist = (f64)mem_f32(blk(0x60));
        if (170.0 < dist) {
            ai_try_running_attack(1);
            return;
        }
        if (dist < 130.0) {
            if (chance_check(mem_s16(0x80152694 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37))))
                ai_set_mode(ai_mode::StrikeThenFollowUp);
            else
                ai_set_mode(ai_mode::EngageNearbyOpponent);
            return;
        }
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    if ((mem_u16(blk(0x8A)) & 2) && (g_ai_self->meter_flags & meter_flags::FinisherMode)) {
        if (130.0 < (f64)mem_f32(blk(0x60)))
            ai_set_mode(ai_mode::WalkToDownedOpponent);
        else
            ai_set_mode(ai_mode::GrappleApproach);
        return;
    }
    if (ai_vs_runner_armed())
        return;
    Wrestler *self = g_ai_self;
    if (!(mem_u32(self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)) {
        u32 type_bits = g_match_type;
        if (type_bits & (match_type::Singles | match_type::Tag)) {
            s32 ally_slot = 0;  // ? left unset by the original when neither bit is set (cannot happen here)
            if (type_bits & match_type::Singles)
                ally_slot = (s16)(self->slot ^ 2);
            if (type_bits & match_type::Tag)
                ally_slot = g_ai_partner->slot;
            // The original indexes the records through the g_wrestlers pointer at 0x80175A74.
            if ((u32)ally_slot >= 4)
                VP_UNDECOMPILED("friend slot outside g_wrestlers");  // the original does not check
            Wrestler *ally = &g_wrestlers[ally_slot];
            if (!(mem_u32(ally->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) && ally->roster_id != -1 && (ally->place_action_flags & place_action_flags::InRing) &&
                ally->state == state::GrappleAttempt && (ally->grapple_flags & grapple_flags::Strong) &&
                !(ally->meter_flags & self->meter_flags & meter_flags::FinisherMode)) {
                Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};  // the CPU's point copy
                if (self->opponent == ally->opponent) {
                    Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};  // the opponent's point copy
                    f32 dist = line_xz(&self_point, &opp_point, nullptr);
                    if ((f64)dist < 160.0) {
                        ai_set_mode(ai_mode::EngageNearbyOpponent);
                        return;
                    }
                } else {
                    f32 dist = line_xz(&self_point, &ally->point_120, nullptr);
                    if ((f64)dist < 160.0 && chance_check(fd3dc_help_chance())) {
                        ai_press_focus_switch();
                        return;
                    }
                }
            }
        } else {
            // The original walks the records through the g_wrestlers pointer at 0x80175A74.
            for (s32 i = 0; i < 4; i++) {
                Wrestler *other = &g_wrestlers[i];
                self = g_ai_self;
                if (other->meter_flags & self->meter_flags & meter_flags::FinisherMode)
                    continue;
                if (mem_u32(other->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)
                    continue;
                if (other->roster_id == -1)  // an empty slot
                    continue;
                if (other->slot == self->slot)
                    continue;
                if (other->end_flags & end_flags::Out)
                    continue;
                if (other->state != state::GrappleAttempt)
                    continue;
                if (!(other->grapple_flags & grapple_flags::Strong))
                    continue;
                s32 their_opponent = other->opponent;
                if (their_opponent == self->opponent) {
                    if (!(self->place_action_flags & g_ai_opp->place_action_flags & place_action_flags::AnyPlace))
                        continue;
                    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
                    Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
                    f32 dist = line_xz(&self_point, &opp_point, nullptr);
                    if ((f64)dist < 160.0) {
                        ai_set_mode(ai_mode::EngageNearbyOpponent);
                        return;
                    }
                } else {
                    if ((u32)their_opponent >= 4)
                        VP_UNDECOMPILED("held wrestler's opponent outside g_wrestlers");  // the original does not check
                    Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
                    f32 dist = line_xz(&self_point, &g_wrestlers[their_opponent].point_120, nullptr);
                    if (!((f64)dist < 160.0))
                        continue;
                    if (!(g_ai_self->place_action_flags & g_wrestlers[their_opponent].place_action_flags & place_action_flags::AnyPlace))
                        continue;
                    if (chance_check(fd3dc_help_chance())) {
                        ai_press_focus_switch();
                        return;
                    }
                }
            }
        }
    }
    if (ai_decide_at_distance())
        return;
    if ((g_ai_opp->meter_flags & meter_flags::FinisherMode) && ai_decide_change_area())
        return;
    ai_decide_standing();
}

// The skill (AI block +0x20) scaled for situation 11: x 1.2 when the opponent has grapple_flags 0x44, else
// x 0.8 (f64, truncated); other situations unscaled. Inlined twice in ai_decide_standing; it has no
// address of its own.
static s32 fdb50_close_chance() {
    s32 chance = mem_s32(blk(0x20));
    if (mem_s32(blk(0x48)) == 11) {
        f64 scale = (g_ai_opp->grapple_flags & (grapple_flags::Strong | grapple_flags::Running)) ? 1.2 : 0.8;
        chance = (s32)((f64)chance * scale);
    }
    return chance;
}

// N64 0x800FDB50: the CPU's standing decider (callers' comments: No Mercy's ai_decide_standing). The
// function runs to 0x800FE1D8: the symbols 0x800FDC40 and 0x800FE188 are pieces of it.
// - Within 170 of the opponent, armed (weapon_flags 0x01) with trait 0x80175B68 3 (or 2 with block +0x8A
//   0x400): against a busy opponent (place_action_flags 0x01) 35, else on a skill roll situation 15 picks
//   58 / 25 by block +0x84 vs +0x68 and others 12 (70%) / 6, else 51 on a second roll, else 35.
// - Otherwise within 170, by situation: 15 ai_decide_vs_opponent_down, 16 / 19 / 20 / 23 / 24
//   ai_decide_vs_lying, 17 / 18 / 25 their deciders, 8 / 11 a scaled skill roll for ai_decide_close
//   (11) / ai_decide_opponent_focused, else the list 0x801526AC on a roll, else 51; 2 nothing.
// - The rest within 170: 60, the list 0x801526E8 at an opponent on the apron, a busy opponent 55 (rule
//   0x10000) / 35, else ai_decide_engage_chance.
// - Beyond 170: against a busy opponent 35 / 55 / 58; armed as above 58 (15) / 13 / the list
//   0x801526D0; on a skill roll by situation (60, ai_decide_vs_down_b, 58, the deciders,
//   ai_decide_close / _opponent_focused, the list 0x801526E8, 60, 7).
// - Then three rolls (skill, the trait 0x80175AB8 chance 0x8015270C, 10%) for
//   ai_try_running_attack(1), else the lists 0x80152700 (meter_flags 0x06) / 0x801526E8 (rule 0x10000) /
//   0x801526D0.
void ai_decide_standing() {
    if ((f64)mem_f32(blk(0x60)) < 170.0) {  // the opponent's distance
        if (g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) {  // holding a weapon
            s8 trait = mem_s8(A_AI_TRAIT_38);
            if ((trait == 2 && (mem_u16(blk(0x8A)) & 0x400)) || trait == 3) {
                if (g_ai_opp->place_action_flags & place_action_flags::Busy) {
                    ai_set_mode(ai_mode::WaitAndWatch);
                    return;
                }
                if (chance_check(mem_s32(blk(0x20)))) {
                    if (mem_s32(blk(0x48)) == 15) {
                        if (mem_f32(blk(0x84)) < mem_f32(blk(0x68))) {  // f32 compare
                            ai_set_mode(ai_mode::WalkToDownedOpponent);
                            return;
                        }
                        ai_set_mode(ai_mode::StrikeDownedOpponent);
                        return;
                    }
                    if (chance_check(700)) {  // the piece the symbols call sub_800FDC40
                        ai_set_mode(ai_mode::StrikeThenFollowUp);
                        return;
                    }
                    ai_set_mode(ai_mode::Strike);
                    return;
                }
                if (chance_check(mem_s32(blk(0x20)))) {
                    ai_set_mode(ai_mode::WalkTowardOpponent);
                    return;
                }
                ai_set_mode(ai_mode::WaitAndWatch);
                return;
            }
        }
        switch (mem_s32(blk(0x48))) {  // the situation (jump table 0x801550B0, situations 2..25)
        case 2:
            return;
        case 15:
            ai_decide_vs_opponent_down();
            return;
        case 16: case 19: case 20: case 23: case 24:
            ai_decide_vs_lying();
            return;
        case 17:
            ai_decide_far();
            return;
        case 18:
            ai_decide_far_b();
            return;
        case 25:
            ai_decide_close_b();
            return;
        case 8:
        case 11:
            if (chance_check(fdb50_close_chance())) {
                if (mem_s32(blk(0x48)) == 11)
                    ai_decide_close();
                else
                    ai_decide_opponent_focused();
                return;
            }
            if (chance_check(mem_s32(blk(0x20)))) {
                ai_pick_mode_weighted(0x801526AC);
                return;
            }
            ai_set_mode(ai_mode::WalkTowardOpponent);
            return;
        default:
            break;
        }
        Wrestler *self = g_ai_self;
        if ((mem_u32(self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) && (mem_u16(blk(0x8A)) & 1) && (self->meter_flags & meter_flags::Special)) {
            ai_set_mode(ai_mode::TauntForFinisherMode);
            return;
        }
        if (mem_u16(blk(0x8A)) & 2) {
            ai_pick_mode_weighted(0x801526E8);
            return;
        }
        if (g_ai_opp->place_action_flags & place_action_flags::Busy) {
            if (g_match_rules & match_rules::PointRule)
                ai_set_mode(ai_mode::BackAway);
            else
                ai_set_mode(ai_mode::WaitAndWatch);
            return;
        }
        ai_decide_engage_chance();
        return;
    }
    // Beyond 170 (or not a number).
    if (g_ai_opp->place_action_flags & place_action_flags::Busy) {
        if (!chance_check(mem_s32(blk(0x20)))) {
            ai_set_mode(ai_mode::WaitAndWatch);
            return;
        }
        if (g_match_rules & match_rules::PointRule) {
            ai_set_mode(ai_mode::BackAway);
            return;
        }
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    if (g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) {
        s8 trait = mem_s8(A_AI_TRAIT_38);
        if ((trait == 2 && (mem_u16(blk(0x8A)) & 0x400)) || trait == 3) {
            if (mem_s32(blk(0x48)) == 15) {
                ai_set_mode(ai_mode::WalkToDownedOpponent);
                return;
            }
            if (chance_check(mem_s32(blk(0x20)))) {
                ai_set_mode(ai_mode::RunAndStrike);
                return;
            }
            ai_pick_mode_weighted(0x801526D0);
            return;
        }
    }
    if (chance_check(mem_s32(blk(0x20)))) {
        s32 fall = 0;  // the cases that go on to the closing rolls instead of returning
        switch (mem_s32(blk(0x48))) {  // jump table 0x80155120, situations 2..25
        case 2:
            return;
        case 15: case 16: case 20: {
            Wrestler *self = g_ai_self;
            if (self->meter_flags & meter_flags::Special) {
                ai_set_mode(ai_mode::TauntForFinisherMode);
                return;
            }
            if (self->place_action_flags & place_action_flags::InRing) {
                if (ai_decide_vs_down_b())
                    return;
            }
            ai_set_mode(ai_mode::WalkToDownedOpponent);
            fall = 1;  // no return: on to the closing rolls
            break;
        }
        case 17: case 19: case 23: case 24:
            ai_decide_far();
            return;
        case 18:
            ai_decide_far_b();
            return;
        case 25:
            ai_decide_close_b();
            return;
        case 8:
        case 11:
            if (chance_check(fdb50_close_chance())) {
                if (mem_s32(blk(0x48)) == 11)
                    ai_decide_close();
                else
                    ai_decide_opponent_focused();
                return;
            }
            break;
        default:
            break;
        }
        if (!fall) {
            u16 where = mem_u16(blk(0x8A));
            if (where & 2) {
                ai_pick_mode_weighted(0x801526E8);
                return;
            }
            Wrestler *self = g_ai_self;
            if (mem_u32(self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) {
                if ((where & 1) && (self->meter_flags & meter_flags::Special)) {
                    ai_set_mode(ai_mode::TauntForFinisherMode);  // no return: on to the closing rolls
                } else if (chance_check(450)) {
                    ai_set_mode(ai_mode::ShortBlockHold);
                    return;
                }
            }
        }
    }
    if (chance_check(mem_s32(blk(0x20))) &&
        chance_check(mem_s16(0x8015270C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37))) && chance_check(100)) {
        ai_try_running_attack(1);
        return;
    }
    // The piece the symbols call sub_800FE188 starts in the test below.
    if (g_ai_self->meter_flags & (meter_flags::Special | meter_flags::FinisherMode))
        ai_pick_mode_weighted(0x80152700);
    else if (g_match_rules & match_rules::PointRule)
        ai_pick_mode_weighted(0x801526E8);
    else
        ai_pick_mode_weighted(0x801526D0);
}

// N64 0x800FDC40: not a function: the symbol table's sub_800FDC40 is the middle of ai_decide_standing
// (0x800FDC40-0x800FDC50: "chance_check(700) passed: ai_set_mode(12)", then the shared epilogue at
// 0x800FE1D0). Nothing to decomp on its own; it is in ai_decide_standing above.

// N64 0x800FE188: not a function: the symbol table's sub_800FE188 is the tail of ai_decide_standing
// (0x800FE188-0x800FE1D8: the meter_flags 0x06 / rule 0x10000 pick of the weighted list 0x80152700 /
// 0x801526E8 / 0x801526D0 and the epilogue). Nothing to decomp on its own; it is in ai_decide_standing above.

// N64 0x800FE1DC: against a finisher-mode opponent, after a skill roll (1 when it set a mode).
// No Mercy: ai_decide_change_area (0x800F2428).
// - One function from 0x800FE1DC to 0x800FE417, which the symbol table cuts into
//   ai_decide_change_area / sub_800FE224 / sub_800FE2C4 / sub_800FE33C (and the unnamed
//   0x800FE2CC-0x800FE33B).
// - Where bit 0x400 (No Mercy 0x100).
// - The "last 5 modes" tests are inline loops over the history 0x8015252C (No Mercy calls
//   ai_mode_recent; written with it here, it reads the same entries).
// - The modes are 112 / 36 / 37 / 51 / 55 and the excluded ones 42 / 43 (No Mercy 101 / 33 / 34 / 41 /
//   45, excluded 35 / 36); the tables are this game's.
// - With where-class 0x400 (block +0x8A), the two ring zones (block +0x42 / +0x54) different and the
//   perceived distance (block +0x60) beyond 200: unarmed (weapon_flags 0x01 clear) the weapon chance
//   (0x80152724 by trait +38 times the f32 0x8015273C by attrs +6) for mode 112; else the trait +38
//   chance (0x80152730), unless 42 or 43 is among the last 5 modes, for 50% 36 / 37.
// - Then, with role_flags 0x03 clear, the trait +37 chance (0x80152718) for 25% 51, else 55.
s32 ai_decide_change_area() {
    Wrestler *self = g_ai_self;
    if (!chance_check(mem_s32(blk(0x20))))  // skill
        return 0;
    if ((mem_u16(blk(0x8A)) & 0x400) && mem_s16(blk(0x42)) != mem_s16(blk(0x54)) &&
        200.0 < (f64)mem_f32(blk(0x60))) {  // the perceived distance to the opponent
        if (!(self->weapon_flags & weapon_flags::HoldingWeapon) &&  // not holding a weapon
            chance_check((s16)(s32)((f32)mem_s16(0x80152724 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)) *
                                    mem_f32(0x8015273C + 4u * (u32)(s32)mem_s8(self->attrs + offsetof(WrestlerAttrs, weapon_luck)))))) {
            ai_set_mode(ai_mode::FetchCrowdWeapon);
            return 1;
        }
        // The original inlines both history tests (first 5 of 0x8015252C + 20 x slot).
        if (chance_check(mem_s16(0x80152730 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38))) &&  // trait +38
            !ai_mode_recent(ai_mode::DropOffApron, 5) && !ai_mode_recent(ai_mode::LeaveRingThroughRopes, 5)) {
            ai_set_mode(chance_check(500) ? ai_mode::HeadForRing : ai_mode::HeadForRingAlternate);
            return 1;
        }
    }
    if (!(self->role_flags & (role_flags::RingsideAlly | role_flags::RunIn)) &&
        chance_check(mem_s16(0x80152718 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37)))) {  // trait +37
        ai_set_mode(chance_check(250) ? ai_mode::WalkTowardOpponent : ai_mode::BackAway);
        return 1;
    }
    return 0;
}

// N64 0x800FE224: no code of its own: the middle of ai_decide_change_area (0x800FE224-0x800FE2C3, the
// distance test and the weapon chance for mode 112). Decompiled there.

// N64 0x800FE2C4: no code of its own: a branch stub inside ai_decide_change_area (mode 42 found in the
// history: `j 0x800FE340` with v0 = 1). Decompiled there.

// N64 0x800FE33C: no code of its own: the tail of ai_decide_change_area (0x800FE33C-0x800FE417: the mode 43
// history test, the 36 / 37 roll, the role_flags / trait +37 roll for 51 / 55 and the epilogue).
// Decompiled there.

// N64 0x800FE424: no code of its own: 0x800FE424-0x800FE48F of ai_decide_engage_chance (the rule
// 0x10000 rate pick 0x80152778 / 0x80152764 and skill x rate). Already decompiled in vp_ai.cpp.

// N64 0x8010057C: a decider for where-class 0x100 / 0x200 (ai_choose_mode).
// - The floor-timeout and tag deciders first.
// - A ringside ally (role_flags 0x01) at a fresh run-in (role_flags 0x02, entrant_flags 0x02): 37.
// - Situation 26 / 27: ai_decide_wait_or_engage.
// - (Dead history tests: state 15 in its last 10, 120 / 157 in the opponent's last 16 counted as
//   negative, then a rand_pool_next 36 / 37 / on.)
// - After a skill roll (else the list 0x801528A4): legal (role_flags 0x08) armed with trait +38 at 3
//   at an opponent with place_action_flags 0x08: 37; legal with SPECIAL (meter_flags 0x02): 50% 36 / 37.
// - Within 160: not situation 15, the opponent's place_action_flags 0x03 clear and the +38 chance (0x801528E8):
//   at an opponent with 0x08, or with 0x10 failing the trait +34 chance (0x80152900), mode 1 when
//   unarmed; with 0x10 and that chance 12 in situation 16, else 6; with neither nothing.
//   Otherwise the +38 chance (0x801528DC) doubled in situation 15 / 16 / 20 or halved elsewhere for
//   50% 36 / 37, and in situation 8 against an opponent targeting it the +37 chance (0x801528F4) for
//   56, else 57; otherwise the list 0x801528C4.
// - Beyond 160: an opponent with place_action_flags 0x10 and not 0x05 in the same ring zone beyond 220 with the
//   +37 chance: 13.
// - Then unarmed the weapon chance (0x801528D0 x 0x80152914 by attrs +6, zero with end_flags 0x01
//   or, under block +0x88 0x20, no illegal_man_may_be_in_ring) for 112; the +38 chance (0x801528DC) for 50%
//   36 / 37; unarmed the trait 0x80175B52 chance (0x8015290C) for 48; else the list 0x801528A4.
void ai_decide_floor_vs_ring() {
    s32 roll;
    if (ai_decide_floor_timeout())
        return;
    if (ai_decide_tag())
        return;
    if ((g_ai_self->role_flags & role_flags::RingsideAlly) && (g_ai_opp->role_flags & role_flags::RunIn) &&
        (g_ai_opp->entrant_flags & entrant_flags::FreshRunIn))
        goto set37;
    if ((u32)(mem_s32(blk(0x48)) - 26) < 2) {  // the opponent's situation 26 / 27
        ai_decide_wait_or_engage();
        return;
    }
    // ? The original counts inline (as ai_history_count mode 0) and branches on a negative count,
    // which never happens: the 36 / 37 roll here and the rand_pool_next below are never reached.
    if (ai_history_count(g_ai_self->slot, 15, 10, 0) < 0)
        goto roll36;
    if (ai_history_count(g_ai_opp->slot, 120, 16, 0) < 0 || ai_history_count(g_ai_opp->slot, 157, 16, 0) < 0) {
        roll = rand_pool_next();
        if (roll < 400) {
            if (roll < 200)
                goto set36;
            goto set37;
        }
    }
    if (!chance_check(mem_s32(blk(0x20))))  // skill
        goto fallback;
    if (g_ai_self->role_flags & role_flags::Legal) {  // the legal man
        if ((g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) == 3 &&
            (g_ai_opp->place_action_flags & place_action_flags::InRing))
            goto set37;
        if (g_ai_self->meter_flags & meter_flags::Special)  // SPECIAL
            goto roll36;
    }
    {
        f64 dist = (f64)mem_f32(blk(0x60));  // the perceived distance to the opponent
        if (dist < 160.0) {
            s32 chance = mem_s16(0x801528E8 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38));  // trait +38
            if (mem_s32(blk(0x48)) != 15 && !(g_ai_opp->place_action_flags & 3) && chance_check(chance)) {
                u16 opp_flags = g_ai_opp->place_action_flags;
                if (!(opp_flags & place_action_flags::InRing)) {
                    if (!(opp_flags & place_action_flags::OnApron))
                        return;
                    if (chance_check(mem_s16(0x80152900 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34)))) {  // trait +34
                        ai_set_mode(mem_s32(blk(0x48)) == 16 ? ai_mode::StrikeThenFollowUp : ai_mode::Strike);
                        return;
                    }
                }
                if (g_ai_self->weapon_flags & weapon_flags::HoldingWeapon)
                    return;
                ai_set_mode(ai_mode::EngageNearbyOpponent);
                return;
            }
            s32 situation = mem_s32(blk(0x48));
            chance = mem_s16(0x801528DC + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38));  // trait +38
            if (situation == 15 || situation == 16 || situation == 20) {
                if (chance_check(chance << 1))
                    goto roll36;
            } else if (situation == 8) {
                if (g_ai_opp->opponent == g_ai_self->slot) {  // the opponent is after the CPU
                    ai_set_mode(chance_check(mem_s16(0x801528F4 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37))) ? ai_mode::HoldBlock : ai_mode::BlockDive);
                    return;
                }
            } else {
                if (chance_check(chance / 2))  // the original: (chance + sign) >> 1
                    goto roll36;
            }
            ai_pick_mode_weighted(0x801528C4);
            return;
        }
        u16 opp_flags = g_ai_opp->place_action_flags;
        if (!(opp_flags & (place_action_flags::Busy | place_action_flags::Aerial)) && (opp_flags & place_action_flags::OnApron) &&
            mem_s16(blk(0x42)) == mem_s16(blk(0x54)) && 220.0 < dist &&
            chance_check(mem_s16(0x801528F4 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37)))) {  // trait +37
            ai_set_mode(ai_mode::RunAndStrike);
            return;
        }
    }
    if (!(g_ai_self->weapon_flags & weapon_flags::HoldingWeapon)) {  // not holding a weapon
        s32 chance = (s16)(s32)((f32)mem_s16(0x801528D0 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)) *
                                mem_f32(0x80152914 + 4u * (u32)(s32)mem_s8(g_ai_self->attrs + offsetof(WrestlerAttrs, weapon_luck))));
        if (g_ai_self->end_flags & end_flags::Out)
            chance = 0;
        if ((mem_u8(blk(0x88)) & 0x20) && !illegal_man_may_be_in_ring(g_ai_self->slot))
            chance = 0;
        if (chance_check(chance)) {
            ai_set_mode(ai_mode::FetchCrowdWeapon);
            return;
        }
    }
    if (chance_check(mem_s16(0x801528DC + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38))))  // trait +38
        goto roll36;
    if (!(g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) &&
        chance_check(mem_s16(0x8015290C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39)))) {
        ai_set_mode(ai_mode::TauntUnlessMeterMode);
        return;
    }
fallback:
    ai_pick_mode_weighted(0x801528A4);
    return;
roll36:
    if (!chance_check(500))
        goto set37;
set36:
    ai_set_mode(ai_mode::HeadForRing);
    return;
set37:
    ai_set_mode(ai_mode::HeadForRingAlternate);
}

// N64 0x80100BD0: a decider for where-class 0x20 (ai_choose_mode).
// No Mercy: ai_decide_apron_vs_apron (0x800F473C).
// - Under rule 0x400 the legal man (role_flags 0x08): 36.
// - Then ai_decide_tag.
// - In the opponent's ring zone (+0x82) within 170: 30% 6; on the apron side (place_action_flags 0x10) with
//   block +0x88 0x20 and ai_apron_walk: 70; then on a 30% roll the trait +38 chance (0x80152924) for
//   42 unless 36 / 37 is among the last 10 modes, else 36 unless 42 / 43 is; failing those 15% 66.
// - In the opponent's ring zone, farther: the +38 chance for 42 (not after 36 / 37), 15% 66, else
//   36 unless 42 / 43 was recent.
// - In another ring zone: the +38 chance for 42 (not after 36 / 37), else the legal man 36.
void ai_decide_apron_vs_apron() {
    if ((g_match_rules & match_rules::OverTheTop) && (g_ai_self->role_flags & role_flags::Legal)) {
        ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    if (ai_decide_tag())
        return;
    // The original inlines every history test (first 10 of 0x8015252C + 20 x slot).
    if (g_ai_self->ring_zone == g_ai_opp->ring_zone) {
        if ((f64)mem_f32(blk(0x60)) < 170.0) {  // the perceived distance to the opponent
            if (chance_check(300)) {
                ai_set_mode(ai_mode::Strike);
                return;
            }
            if ((g_ai_self->place_action_flags & place_action_flags::OnApron) && (mem_u8(blk(0x88)) & 0x20) && ai_apron_walk()) {
                ai_set_mode(ai_mode::WalkRandomlyByZone);
                return;
            }
            if (chance_check(300)) {
                if (chance_check(mem_s16(0x80152924 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38))) &&
                    !ai_mode_recent(ai_mode::HeadForRing, 10) && !ai_mode_recent(ai_mode::HeadForRingAlternate, 10)) {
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
            return;
        }
        if (chance_check(mem_s16(0x80152924 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38))) &&
            !ai_mode_recent(ai_mode::HeadForRing, 10) && !ai_mode_recent(ai_mode::HeadForRingAlternate, 10)) {
            ai_set_mode(ai_mode::DropOffApron);
            return;
        }
        if (chance_check(150)) {
            ai_set_mode(ai_mode::DodgeDive);
            return;
        }
        if (!ai_mode_recent(ai_mode::DropOffApron, 10) && !ai_mode_recent(ai_mode::LeaveRingThroughRopes, 10))
            ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    if (chance_check(mem_s16(0x80152924 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38))) &&
        !ai_mode_recent(ai_mode::HeadForRing, 10) && !ai_mode_recent(ai_mode::HeadForRingAlternate, 10)) {
        ai_set_mode(ai_mode::DropOffApron);
        return;
    }
    if (g_ai_self->role_flags & role_flags::Legal)
        ai_set_mode(ai_mode::HeadForRing);
}

// N64 0x80101334: a decider for where-class 0x08 (ai_choose_mode, with the byte 0x800B5D14 == 4).
// - After ai_decide_tag: chance A (0x80152944) and B (0x80152950, +100 under rule 0x100) by trait
//   +38, both x1.5 in finisher mode (meter_flags 0x04) and x0.5 against a finisher-mode opponent; B x0.5
//   x the count of state 27 in the opponent's last 16 states when 3+.
// - After a skill roll (else the list 0x8015257C), by the opponent's situation: 11 against an
//   opponent targeting it within 160: 24; 2 / 8 the same: an armed opponent the list 0x80152930,
//   else 7; 26 / 27 ai_decide_wait_or_engage; 15, 16, 20 (+200 on A with ai_trait_flag2) and the rest
//   look up two move bits (attrs +0x34 / +0x38, by finisher mode): the first adds 1, the second 2.
// - Passing A with the opponent's point z (0x80175B48) under 428: with only the first move
//   ai_try_corner_climb; only the second 47; both 50% the climb, else 47.
// - Then, not situation 15 and the opponent's place_action_flags 0x01 clear: within 160 the trait +37 chance
//   (0x80152590) and the +34 chance (0x8015259C) for 12 / 6 (an 850 / 200 / 600 roll by situation;
//   nothing at place_action_flags 0x04), failing +34 mode 1 (not at place_action_flags 0x02); beyond 170, not at 0x04,
//   an opponent up against the ring's edge (wall_dirs 0x400) 30% 13.
// - Then with its own point z (0x8016C198) under 200 unarmed the trait 0x80175B52 chance
//   (0x801525B0) for 59; chance B for 44 unless 38 / 39 is among the last 10 modes; else the list
//   0x8015257C.
void ai_decide_ring_vs_area40() {
    if (ai_decide_tag())
        return;
    s32 trait = mem_s8(A_AI_TRAIT_38);  // trait +38
    s32 chance_a = mem_s16(0x80152944 + 2u * (u32)trait);
    s32 chance_b = mem_s16(0x80152950 + 2u * (u32)trait);
    if (g_match_rules & match_rules::FallsCountAnywhere)
        chance_b += 100;
    if (g_ai_self->meter_flags & meter_flags::FinisherMode) {  // finisher mode
        chance_b = (s32)((f64)chance_b * 1.5);
        chance_a = (s32)((f64)chance_a * 1.5);
    }
    if (g_ai_opp->meter_flags & meter_flags::FinisherMode) {
        chance_b = (s32)((f64)chance_b * 0.5);
        chance_a = (s32)((f64)chance_a * 0.5);
    }
    // The original counts inline (state 27 in the opponent's first 16 history entries, 0x80175798).
    s32 count27 = ai_history_count(g_ai_opp->slot, 27, 16, 0);
    if (count27 >= 3)
        chance_b = (s32)((f64)chance_b * 0.5 * (f64)count27);
    s32 climb = 0;  // the climb moves the CPU has: +1 / +2 by bit
    s32 trait_flag = ai_trait_flag2();
    if (!chance_check(mem_s32(blk(0x20))))  // skill
        goto fallback;
    switch (mem_s32(blk(0x48))) {  // the opponent's situation
    case 11:
        if (g_ai_opp->opponent == g_ai_self->slot && (f64)mem_f32(blk(0x60)) < 160.0) {
            ai_set_mode(ai_mode::PressLButton);
            return;
        }
        break;
    case 2:
    case 8:
        if (g_ai_opp->opponent == g_ai_self->slot && (f64)mem_f32(blk(0x60)) < 160.0) {
            if (g_ai_opp->weapon_flags & weapon_flags::HoldingWeapon)  // the opponent holds a weapon
                ai_pick_mode_weighted(0x80152930);
            else
                ai_set_mode(ai_mode::ShortBlockHold);
            return;
        }
        break;
    case 26:
    case 27:
        ai_decide_wait_or_engage();
        return;
    case 15:
        if (trait_flag)
            chance_a += 200;
        if (g_ai_self->meter_flags & meter_flags::FinisherMode) {
            climb += (mem_u16(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0x1000) != 0;
        } else {
            u32 move_set = mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a));
            climb += (move_set & 0x40) != 0;
            if (move_set & 0x40000)
                climb += 2;
        }
        break;
    default: {
        s32 situation = mem_s32(blk(0x48));
        if ((situation == 16 || situation == 20) && trait_flag)
            chance_a += 200;
        u32 second_move;
        if (g_ai_self->meter_flags & meter_flags::FinisherMode) {
            u16 move_set = mem_u16(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_b));
            climb += (move_set & 0x800) != 0;
            second_move = move_set & 0x2000;
        } else {
            u32 move_set = mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_a));
            climb += (move_set & 0x20) != 0;
            second_move = move_set & 0x20000;
        }
        if (second_move)
            climb += 2;
        break;
    }
    }
    if (chance_check(chance_a) && (f64)mem_f32(A_AI_OPP_POINT_Z) < 428.0) {  // z of the opponent's point copy
        if (climb == 1) {
            if (ai_try_corner_climb())
                return;
        } else if (climb == 2) {
            ai_set_mode(ai_mode::WalkToOpponentOnRaisedPlace);
            return;
        } else if (climb == 3) {
            if (!chance_check(500) || !ai_try_corner_climb())
                ai_set_mode(ai_mode::WalkToOpponentOnRaisedPlace);
            return;
        }
    }
    if (mem_s32(blk(0x48)) != 15 && !(g_ai_opp->place_action_flags & place_action_flags::Busy)) {
        u16 opp_flags = g_ai_opp->place_action_flags;
        f64 dist = (f64)mem_f32(blk(0x60));  // the perceived distance to the opponent
        if (dist < 160.0) {
            if (chance_check(mem_s16(A_AI_AREA40_T37_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37)))) {  // trait +37
                if (chance_check(mem_s16(A_AI_AREA40_T34_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34)))) {  // trait +34
                    if (!(g_ai_opp->place_action_flags & place_action_flags::Aerial)) {
                        s32 situation = mem_s32(blk(0x48));
                        s32 chance;
                        if (situation == 16)
                            chance = 850;
                        else if (situation < 16)
                            chance = 200;
                        else if (situation < 19)
                            chance = 600;
                        else
                            chance = 200;
                        ai_set_mode(chance_check(chance) ? ai_mode::StrikeThenFollowUp : ai_mode::Strike);
                        return;
                    }
                } else if (!(g_ai_opp->place_action_flags & 2)) {
                    ai_set_mode(ai_mode::EngageNearbyOpponent);
                    return;
                }
            }
        } else if (170.0 < dist && !(opp_flags & place_action_flags::Aerial) && (g_ai_opp->wall_dirs & 0x400) &&
                   chance_check(300)) {
            // wall_dirs (+0xA4) is the walls keep_in_bounds pushed the opponent off, as d-pad bits: on the
            // raised place 0x400 is its min-z side, the edge toward the ring
            ai_set_mode(ai_mode::RunAndStrike);
            return;
        }
    }
    if ((f64)mem_f32(A_AI_SELF_POINT_Z) < 200.0 && !(g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) &&  // z of the CPU's point copy
        chance_check(mem_s16(A_AI_AREA40_T39_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39)))) {
        ai_set_mode(ai_mode::Taunt);
        return;
    }
    // The original inlines both history tests (first 10 of 0x8015252C + 20 x slot).
    if (chance_check(chance_b) && !ai_mode_recent(ai_mode::HeadForRingFromRaisedPlace, 10) && !ai_mode_recent(ai_mode::HeadForRingFromRaisedPlaceAlternate, 10)) {
        ai_set_mode(ai_mode::LeaveRingTowardRaisedPlace);
        return;
    }
fallback:
    ai_pick_mode_weighted(A_AI_AREA40_LIST);
}

// No address of its own: the state-history count the deciders below write out inline (the first n
// entries of the slot's state history, 0x80175798 + 32 x slot, equal to `value`). The callers test
// the count with < 0 / >= 0, so those tests always come out the same way (count >= 0).
static s32 unsorted08_state_history_count(s32 slot, s32 value, s32 n) {
    s32 count = 0;
    u32 hist = A_STATE_HISTORY + 32u * (u32)slot;
    for (s32 i = 0; i < n; i++)
        count += mem_s16(hist + 2u * (u32)i) == value;
    return count;
}

// N64 0x80101CAC: the CPU's choice for where-class 0x800 (ai_choose_mode, with the byte 0x800B5D14
// == 4).
// - The floor time-out and ai_decide_tag first.
// - A ringside ally (role_flags 0x01) at a fresh run-in (role_flags 0x02, entrant_flags 0x02): 37.
// - Then (history counts that always pass) an armed CPU (weapon_flags 0x01) with trait +38 == 3 at an
//   opponent in the ring (place_action_flags 0x08): 41; with SPECIAL (meter_flags 0x02) 50% 40, else 41.
// - In another ring zone than the opponent: an unarmed CPU the trait +38 chance
//   (0x8015295C) x the attribute scale (0x801525B8 by attrs +6) for 112 (zero once finished,
//   end_flags 0x01, and with the walk flag when illegal_man_may_be_in_ring says no), the trait +39 chance
//   (0x801525B0) for 59, else 36.
// - Same zone: a skill roll (failing: the list 0x8015257C); unless the situation is 15 or the
//   opponent has place_action_flags 0x01, the trait +37 chance (0x80152590): then the trait +34 chance
//   (0x8015259C) within 160 a strike (6; 12 armed in situation 16), beyond 170 armed mode 13 when
//   the opponent is at the raised place's edge on the CPU's side (the walls touched, high half of +0xA4:
//   0x100 max x for quarter 0, 0x200 min x for quarter 3); without the +34
//   chance, within 160 unarmed at an opponent without place_action_flags 0x02: 1.
// - Then by the situation: 8 within 160 at an unarmed opponent the trait +37 chance (0x80152590) for
//   56, else 57; 15 / 16 / 20 a finished CPU within 160 at an opponent without place_action_flags 0x02: 1 (not
//   finished: 50% 40, else 41); 27 ai_decide_wait_or_engage; others 20% then 50% 40 / 41, else the
//   list.
void ai_decide_floor_vs_area40() {
    if (ai_decide_floor_timeout())
        return;
    if (ai_decide_tag())
        return;
    bool roll_40_41 = false;  // L80101D24: 50% mode 40, else 41
    // State 0x0F among the CPU's last ten states: count < 0 never holds.
    if (unsorted08_state_history_count(g_ai_self->slot, 0x0F, 10) < 0) {
        roll_40_41 = true;
    } else {
        if ((g_ai_self->role_flags & role_flags::RingsideAlly) && (g_ai_opp->role_flags & role_flags::RunIn) &&
            (g_ai_opp->entrant_flags & entrant_flags::FreshRunIn)) {
            ai_set_mode(ai_mode::HeadForRingAlternate);
            return;
        }
        // States 0x78 / 0x9D among the opponent's last 16: count < 0 never holds.
        bool rand_roll = unsorted08_state_history_count(g_ai_opp->slot, 0x78, 16) < 0 ||
                         unsorted08_state_history_count(g_ai_opp->slot, 0x9D, 16) < 0;
        if (rand_roll) {
            s32 roll = rand_pool_next();
            if (roll < 200) {
                if (roll < 100)
                    ai_set_mode(ai_mode::HeadForRaisedPlace);
                else
                    ai_set_mode(ai_mode::HeadForRaisedPlaceAlternate);
                return;
            }
        }
        // trait +38 at 0x80175B68
        if ((g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) == 3 &&
            (g_ai_opp->place_action_flags & place_action_flags::InRing)) {
            ai_set_mode(ai_mode::HeadForRaisedPlaceAlternate);
            return;
        }
        if (g_ai_self->meter_flags & meter_flags::Special)  // SPECIAL
            roll_40_41 = true;
    }
    if (roll_40_41) {
        if (chance_check(500))
            ai_set_mode(ai_mode::HeadForRaisedPlace);
        else
            ai_set_mode(ai_mode::HeadForRaisedPlaceAlternate);
        return;
    }
    Wrestler *self = g_ai_self;
    if (mem_s16(blk(0x42)) != mem_s16(blk(0x54))) {  // own ring zone vs the opponent's
        if (self->weapon_flags & weapon_flags::HoldingWeapon) {  // armed
            ai_set_mode(ai_mode::HeadForRing);
            return;
        }
        // trait +38 chance x the attribute record's scale (0x801525B8 by its s8 at +6), in f32
        f32 scale = mem_f32(A_AI_AREA40_ATTR_SCALE + 4u * (u32)(s32)mem_s8(self->attrs + offsetof(WrestlerAttrs, weapon_luck)));
        s32 chance = (s16)(s32)((f32)mem_s16(0x8015295C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)) * scale);
        chance &= -(s32)((self->end_flags & end_flags::Out) == 0);  // 0 once finished
        if (mem_u8(blk(0x88)) & 0x20)  // AI flags: the walk flag
            chance &= -(s32)(illegal_man_may_be_in_ring(self->slot) != 0);
        if (chance_check(chance)) {
            ai_set_mode(ai_mode::FetchCrowdWeapon);
            return;
        }
        // trait +39 at 0x80175B52
        if (chance_check(mem_s16(A_AI_AREA40_T39_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39)))) {
            ai_set_mode(ai_mode::Taunt);  // No Mercy's Taunt here
            return;
        }
        ai_set_mode(ai_mode::HeadForRing);
        return;
    }
    if (!chance_check(mem_s32(blk(0x20)))) {  // skill
        ai_pick_mode_weighted(A_AI_AREA40_LIST);
        return;
    }
    // trait +37 at 0x80175AB8
    s32 chance37 = mem_s16(A_AI_AREA40_T37_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37));
    if (mem_s32(blk(0x48)) != 15 && !(g_ai_opp->place_action_flags & place_action_flags::Busy) && chance_check(chance37)) {
        // trait +34 at 0x8016C440
        if (chance_check(mem_s16(A_AI_AREA40_T34_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34)))) {
            if (!(g_ai_opp->place_action_flags & place_action_flags::Aerial)) {
                f64 dist = (f64)mem_f32(blk(0x60));  // perceived distance
                if (dist < 160.0) {
                    if ((g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && mem_s32(blk(0x48)) == 16)
                        ai_set_mode(ai_mode::StrikeThenFollowUp);
                    else
                        ai_set_mode(ai_mode::Strike);  // Strike
                    return;
                }
                if ((g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && 170.0 < dist) {
                    s16 quarter = mem_s16(blk(0x40));  // the CPU's ring quarter
                    // The asm reads the halfword at +0xA4: the upper half of the s32 wall_dirs.
                    u16 dpad_upper = (u16)((u32)g_ai_opp->wall_dirs >> 16);
                    bool known = true;
                    u16 mask = 0;
                    if (quarter == 0)
                        mask = 256;
                    else if (quarter == 3)
                        mask = 512;
                    else
                        known = false;  // ? quarters 1 / 2: the original uses s1 unset (the caller's s1)
                    if (!known && dpad_upper != 0)
                        VP_UNDECOMPILED("mode 13 mask for quarter 1 / 2 is the caller's s1");
                    if (dpad_upper & mask) {
                        ai_set_mode(ai_mode::RunAndStrike);
                        return;
                    }
                }
            }
        } else {
            if ((f64)mem_f32(blk(0x60)) < 160.0 && !(g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && !(g_ai_opp->place_action_flags & 2)) {
                ai_set_mode(ai_mode::EngageNearbyOpponent);  // EngageNearbyOpponent
                return;
            }
        }
    }
    // jump table 0x80155400, by the opponent's situation - 8
    switch (mem_s32(blk(0x48))) {
    case 8:
        if (!((f64)mem_f32(blk(0x60)) < 160.0) || (g_ai_opp->weapon_flags & weapon_flags::HoldingWeapon)) {
            ai_pick_mode_weighted(A_AI_AREA40_LIST);
            return;
        }
        if (chance_check(mem_s16(A_AI_AREA40_T37_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37))))
            ai_set_mode(ai_mode::HoldBlock);
        else
            ai_set_mode(ai_mode::BlockDive);
        return;
    case 15:
    case 16:
    case 20:
        if (!(g_ai_self->end_flags & end_flags::Out)) {
            if (chance_check(500))
                ai_set_mode(ai_mode::HeadForRaisedPlace);
            else
                ai_set_mode(ai_mode::HeadForRaisedPlaceAlternate);
            return;
        }
        if (!((f64)mem_f32(blk(0x60)) < 160.0))
            return;
        if (g_ai_opp->place_action_flags & 2)
            return;
        ai_set_mode(ai_mode::EngageNearbyOpponent);
        return;
    case 27:
        ai_decide_wait_or_engage();
        return;
    default:
        if (!chance_check(200)) {
            ai_pick_mode_weighted(A_AI_AREA40_LIST);
            return;
        }
        if (chance_check(500))
            ai_set_mode(ai_mode::HeadForRaisedPlace);
        else
            ai_set_mode(ai_mode::HeadForRaisedPlaceAlternate);
        return;
    }
}

// N64 0x8010232C: the CPU's choice for where-class 0x1000 (ai_choose_mode, with 0x800B5D14 == 4).
// - A finished CPU (end_flags 0x01): 45.
// - ai_decide_tag; with the walk flag ai_decide_apron_side.
// - A ringside ally (role_flags 0x01) at a fresh run-in (role_flags 0x02, entrant_flags 0x02): 39; (history
//   counts that always pass).
// - Then a skill roll (failing: the list 0x8015257C).
// - The legal man (role_flags 0x08) armed with trait +38 == 3, or with SPECIAL: 39.
// - By the situation:
//   - 8 / 11: an opponent targeting the CPU within 160, the trait +35 / +36 chance (0x801525A8) for
//     7 / 24, else the list;
//   - 26 / 27: ai_decide_wait_or_engage;
//   - 15: with the opponent's point z beyond 100 ai_try_ground_move(2), else 39.
// - Others a 50% roll (100% in situations 16 / 20):
//   - within 160 at an opponent without place_action_flags 0x01, the trait +37 then +34 chances for a strike
//     (6; 12 in situation 16) unless place_action_flags 0x04, or mode 1 unless place_action_flags 0x02;
//   - z beyond 100: ai_try_run_at_dazed_opponent;
//   - beyond 170 at an opponent with |x| under 140 against the ropes of side 0 (wall_dirs 0x800, the
//     wall it was pushed off): mode 13;
//   - else 39 unless 44 was among its last ten modes.
// - A failed roll or a recent 44: unarmed, the trait +38 chance (0x80152968) for 112, the trait +39
//   chance (0x801525B0) for 59, else the list.
void ai_decide_area40_vs_ring() {
    if (g_ai_self->end_flags & end_flags::Out) {
        ai_set_mode(ai_mode::LeaveRaisedPlaceToFloor);
        return;
    }
    if (ai_decide_tag())
        return;
    if (mem_u8(blk(0x88)) & 0x20) {  // AI flags: the walk flag
        ai_decide_apron_side();
        return;
    }
    bool mode_39 = false;  // L801028C8
    if ((g_ai_self->role_flags & role_flags::RingsideAlly) && (g_ai_opp->role_flags & role_flags::RunIn) &&
        (g_ai_opp->entrant_flags & entrant_flags::FreshRunIn))
        mode_39 = true;
    // State 0x0F among the CPU's last ten states: count < 0 never holds.
    else if (unsorted08_state_history_count(g_ai_self->slot, 0x0F, 10) < 0)
        mode_39 = true;
    else if ((unsorted08_state_history_count(g_ai_opp->slot, 0x78, 16) < 0 ||
              unsorted08_state_history_count(g_ai_opp->slot, 0x9D, 16) < 0) &&
             chance_check(400))
        mode_39 = true;
    if (mode_39) {
        ai_set_mode(ai_mode::HeadForRingFromRaisedPlaceAlternate);
        return;
    }
    if (!chance_check(mem_s32(blk(0x20)))) {  // skill
        ai_pick_mode_weighted(A_AI_AREA40_LIST);
        return;
    }
    {
        const Wrestler *self = g_ai_self;
        if (self->role_flags & role_flags::Legal) {  // the legal man
            // trait +38 at 0x80175B68
            if (((self->weapon_flags & weapon_flags::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) == 3) ||
                (g_ai_self->meter_flags & meter_flags::Special)) {
                ai_set_mode(ai_mode::HeadForRingFromRaisedPlaceAlternate);
                return;
            }
        }
    }
    s32 engage_chance = 500;
    bool fallback = false;  // L801028D8
    // jump table 0x80155460, by the opponent's situation - 8
    switch (mem_s32(blk(0x48))) {
    case 8:
        if (g_ai_opp->opponent != g_ai_self->slot || !((f64)mem_f32(blk(0x60)) < 160.0)) {
            ai_pick_mode_weighted(A_AI_AREA40_LIST);
            return;
        }
        // trait +35 at 0x80175140
        if (!chance_check(mem_s16(A_AI_AREA40_T35_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35)))) {
            ai_pick_mode_weighted(A_AI_AREA40_LIST);
            return;
        }
        ai_set_mode(ai_mode::ShortBlockHold);
        return;
    case 11:
        if (g_ai_opp->opponent != g_ai_self->slot || !((f64)mem_f32(blk(0x60)) < 160.0)) {
            ai_pick_mode_weighted(A_AI_AREA40_LIST);
            return;
        }
        // trait +36 at 0x80175B69; the same table as case 8
        if (!chance_check(mem_s16(A_AI_AREA40_T35_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_36)))) {
            ai_pick_mode_weighted(A_AI_AREA40_LIST);
            return;
        }
        ai_set_mode(ai_mode::PressLButton);
        return;
    case 26:
    case 27:
        ai_decide_wait_or_engage();
        return;
    case 15:
        // z of the opponent's point copy (0x80175B40)
        if (100.0 < (f64)mem_f32(A_AI_OPP_POINT_Z) && ai_try_ground_move(2))
            return;
        ai_set_mode(ai_mode::HeadForRingFromRaisedPlaceAlternate);
        return;
    case 16:
    case 20:
        engage_chance = 1000;
        break;
    default:
        break;
    }
    if (!chance_check(engage_chance)) {
        fallback = true;
    } else {
        if ((f64)mem_f32(blk(0x60)) < 160.0 && !(g_ai_opp->place_action_flags & place_action_flags::Busy) &&
            chance_check(mem_s16(A_AI_AREA40_T37_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37)))) {  // trait +37
            // trait +34 at 0x8016C440
            if (chance_check(mem_s16(A_AI_AREA40_T34_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34))) &&
                !(g_ai_opp->place_action_flags & place_action_flags::Aerial)) {
                if (mem_s32(blk(0x48)) == 16)
                    ai_set_mode(ai_mode::StrikeThenFollowUp);
                else
                    ai_set_mode(ai_mode::Strike);  // Strike
                return;
            }
            if (!(g_ai_opp->place_action_flags & 2)) {
                ai_set_mode(ai_mode::EngageNearbyOpponent);  // EngageNearbyOpponent
                return;
            }
        }
        if (100.0 < (f64)mem_f32(A_AI_OPP_POINT_Z) && ai_try_run_at_dazed_opponent())
            return;
        if (170.0 < (f64)mem_f32(blk(0x60)) && (f64)absf(mem_f32(A_AI_OPP_POINT)) < 140.0 &&
            (g_ai_opp->wall_dirs & 0x800)) {
            ai_set_mode(ai_mode::RunAndStrike);
            return;
        }
        // Mode 44 among the CPU's last ten modes (0x8015252C + 20 x slot; ai_mode_recent written out).
        s32 recent_44 = 0;
        u32 history = A_AI_MODE_HISTORY + 20u * (u32)(s32)g_ai_self->slot;
        for (s32 i = 0; i < 10; i++) {
            if (mem_s16(history + 2u * (u32)i) == ai_mode::LeaveRingTowardRaisedPlace) {
                recent_44 = 1;
                break;
            }
        }
        if (recent_44 == 0) {
            ai_set_mode(ai_mode::HeadForRingFromRaisedPlaceAlternate);
            return;
        }
        fallback = true;
    }
    if (fallback) {
        if (g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) {  // armed
            ai_pick_mode_weighted(A_AI_AREA40_LIST);
            return;
        }
        // trait +38 at 0x80175B68
        if (chance_check(mem_s16(0x80152968 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)))) {
            ai_set_mode(ai_mode::FetchCrowdWeapon);
            return;
        }
        // trait +39 at 0x80175B52
        if (chance_check(mem_s16(A_AI_AREA40_T39_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39)))) {
            ai_set_mode(ai_mode::Taunt);
            return;
        }
        ai_pick_mode_weighted(A_AI_AREA40_LIST);
    }
}

// N64 0x80102970: the CPU's choice for where-class 0x2000 (ai_choose_mode, with 0x800B5D14 == 4).
// - A finished CPU: 45.
// - ai_decide_tag.
// - With the walk flag, a CPU that may not act (wrestler_may_act 0) in slot 2 / 3: its point's z
//   beyond 270 mode 134, else the apron walk (70).
// - Then a skill roll (failing: the list 0x8015257C).
// - The trait +38 chance (0x80152974) x the attribute scale and the trait +39 chance (0x801525B0):
//   in another ring zone, unarmed, 112 / 59, else 39.
// - Same zone: situation 8 within 160 the trait +35 chance (0x801525A8) for 7; 26
//   ai_decide_wait_or_engage.
// - Within 160 at an opponent without place_action_flags 0x01 the trait +37 / +34 chances: 50% 12 else 6 (not
//   with place_action_flags 0x04), or 1 (not with 0x02).
// - Beyond 170 the +37 / +34 chances for 13 (not with 0x04); then unarmed the halved 112 / 59
//   chances; else the list.
void ai_decide_area40_vs_apron() {
    if (g_ai_self->end_flags & end_flags::Out) {
        ai_set_mode(ai_mode::LeaveRaisedPlaceToFloor);
        return;
    }
    if (ai_decide_tag())
        return;
    if ((mem_u8(blk(0x88)) & 0x20) && !wrestler_may_act(g_ai_self) && ((u16)g_ai_self->slot & 2)) {
        if (270.0 < (f64)mem_f32(A_AI_SELF_POINT_Z)) {  // z of the CPU's point copy (0x8016C190)
            ai_set_mode(ai_mode::WalkDownFromRaisedPlace);
            return;
        }
        if (ai_apron_walk()) {
            ai_set_mode(ai_mode::WalkRandomlyByZone);  // No Mercy's WalkRandomlyByZone here
            return;
        }
    }
    if (!chance_check(mem_s32(blk(0x20)))) {  // skill
        ai_pick_mode_weighted(A_AI_AREA40_LIST);
        return;
    }
    Wrestler *self = g_ai_self;
    // trait +38 chance x the attribute record's scale (0x801525B8 by its s8 at +6), in f32
    f32 scale = mem_f32(A_AI_AREA40_ATTR_SCALE + 4u * (u32)(s32)mem_s8(self->attrs + offsetof(WrestlerAttrs, weapon_luck)));
    s32 walk_chance = (s16)(s32)((f32)mem_s16(0x80152974 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)) * scale);
    s32 wait_chance = mem_s16(A_AI_AREA40_T39_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39));  // trait +39
    if (mem_s16(blk(0x42)) != mem_s16(blk(0x54))) {  // own ring zone vs the opponent's
        if (!(self->weapon_flags & weapon_flags::HoldingWeapon)) {
            if (chance_check(walk_chance)) {
                ai_set_mode(ai_mode::FetchCrowdWeapon);
                return;
            }
            if (chance_check(wait_chance)) {
                ai_set_mode(ai_mode::Taunt);
                return;
            }
        }
        ai_set_mode(ai_mode::HeadForRingFromRaisedPlaceAlternate);
        return;
    }
    s32 situation = mem_s32(blk(0x48));
    if (situation == 8) {
        // trait +35 at 0x80175140
        if ((f64)mem_f32(blk(0x60)) < 160.0 && chance_check(mem_s16(A_AI_AREA40_T35_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35)))) {
            ai_set_mode(ai_mode::ShortBlockHold);
            return;
        }
    } else if (situation == 26) {
        ai_decide_wait_or_engage();
        return;
    }
    if ((f64)mem_f32(blk(0x60)) < 160.0 && !(g_ai_opp->place_action_flags & place_action_flags::Busy) &&
        chance_check(mem_s16(A_AI_AREA40_T37_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37)))) {  // trait +37
        // trait +34 at 0x8016C440
        if (chance_check(mem_s16(A_AI_AREA40_T34_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34))) &&
            !(g_ai_opp->place_action_flags & place_action_flags::Aerial)) {
            if (chance_check(500))
                ai_set_mode(ai_mode::StrikeThenFollowUp);
            else
                ai_set_mode(ai_mode::Strike);  // Strike
            return;
        }
        if (!(g_ai_opp->place_action_flags & 2)) {
            ai_set_mode(ai_mode::EngageNearbyOpponent);  // EngageNearbyOpponent
            return;
        }
    }
    if (!(170.0 < (f64)mem_f32(blk(0x60)))) {
        ai_pick_mode_weighted(A_AI_AREA40_LIST);
        return;
    }
    if (chance_check(mem_s16(A_AI_AREA40_T37_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37))) &&
        chance_check(mem_s16(A_AI_AREA40_T34_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34))) &&
        !(g_ai_opp->place_action_flags & place_action_flags::Aerial)) {
        ai_set_mode(ai_mode::RunAndStrike);
        return;
    }
    if (g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) {  // armed
        ai_pick_mode_weighted(A_AI_AREA40_LIST);
        return;
    }
    if (chance_check(walk_chance / 2)) {
        ai_set_mode(ai_mode::FetchCrowdWeapon);
        return;
    }
    if (!chance_check(wait_chance / 2)) {
        ai_pick_mode_weighted(A_AI_AREA40_LIST);
        return;
    }
    ai_set_mode(ai_mode::Taunt);
}

// N64 0x80102DCC: the CPU's choice for where-class 0x4000 (ai_choose_mode, with 0x800B5D14 == 4).
// - A finished CPU: 45.
// - ai_decide_tag.
// - Outside rules 0x404: (a history count that always passes) the trait +38 chance (0x8015298C,
//   +150 under rule 0x100; x 1.5 in the CPU's finisher mode, meter_flags 0x04; x 0.5 in the opponent's;
//   1000 armed) for 45.
// - Then a skill roll (failing: the list 0x8015257C).
// - The trait +38 chance (0x80152980) x the attribute scale and the trait +39 chance (0x801525B0):
//   in another ring zone, unarmed, 112 / 59, else 38.
// - Same zone: situation 8 the trait +35 chance (0x801525A8) within 160: 54 when armed with trait
//   +38 == 3, else 7; situation 11 within 160: 54.
// - Then within 170 at an opponent without place_action_flags 0x05, unarmed: within 160 the +37 / +34 chances
//   for 6, else 98.
// - Beyond, unarmed, the halved 112 / 59 chances; else the list.
void ai_decide_area40_vs_floor() {
    if (g_ai_self->end_flags & end_flags::Out) {
        ai_set_mode(ai_mode::LeaveRaisedPlaceToFloor);
        return;
    }
    if (ai_decide_tag())
        return;
    if (!(g_match_rules & (match_rules::InRingOnly | match_rules::OverTheTop))) {
        bool to_45 = false;
        bool do_roll = true;
        // State 0x0D among the CPU's last ten states: count < 0 never holds.
        if (unsorted08_state_history_count(g_ai_self->slot, 0x0D, 10) < 0) {
            if (!(g_ai_opp->meter_flags & meter_flags::FinisherMode)) {
                to_45 = true;
                do_roll = false;
            }
        }
        if (do_roll) {
            // trait +38 at 0x80175B68
            s32 leave_chance = mem_s16(0x8015298C + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38));
            if (g_match_rules & match_rules::FallsCountAnywhere)
                leave_chance += 150;
            const Wrestler *self = g_ai_self;
            if (self->meter_flags & meter_flags::FinisherMode)  // the CPU in finisher mode
                leave_chance = (s32)((f64)leave_chance * 1.5);
            if (g_ai_opp->meter_flags & meter_flags::FinisherMode)  // the opponent in finisher mode
                leave_chance = (s32)((f64)leave_chance * 0.5);
            if (self->weapon_flags & weapon_flags::HoldingWeapon)  // armed
                leave_chance = 1000;
            if (chance_check(leave_chance))
                to_45 = true;
        }
        if (to_45) {
            ai_set_mode(ai_mode::LeaveRaisedPlaceToFloor);
            return;
        }
    }
    if (!chance_check(mem_s32(blk(0x20)))) {  // skill
        ai_pick_mode_weighted(A_AI_AREA40_LIST);
        return;
    }
    Wrestler *self = g_ai_self;
    // trait +38 chance x the attribute record's scale (0x801525B8 by its s8 at +6), in f32
    f32 scale = mem_f32(A_AI_AREA40_ATTR_SCALE + 4u * (u32)(s32)mem_s8(self->attrs + offsetof(WrestlerAttrs, weapon_luck)));
    s32 walk_chance = (s16)(s32)((f32)mem_s16(0x80152980 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_38)) * scale);
    s32 wait_chance = mem_s16(A_AI_AREA40_T39_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39));  // trait +39
    if (mem_s16(blk(0x42)) != mem_s16(blk(0x54))) {  // own ring zone vs the opponent's
        if (!(self->weapon_flags & weapon_flags::HoldingWeapon)) {
            if (chance_check(walk_chance)) {
                ai_set_mode(ai_mode::FetchCrowdWeapon);
                return;
            }
            if (chance_check(wait_chance)) {
                ai_set_mode(ai_mode::Taunt);
                return;
            }
        }
        ai_set_mode(ai_mode::HeadForRingFromRaisedPlace);
        return;
    }
    s32 situation = mem_s32(blk(0x48));
    if (situation == 8) {
        // trait +35 at 0x80175140
        if (chance_check(mem_s16(A_AI_AREA40_T35_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_35))) &&
            (f64)mem_f32(blk(0x60)) < 160.0) {
            if ((g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) && mem_s8(A_AI_TRAIT_38) == 3)
                ai_set_mode(ai_mode::RunAwayFromOpponent);
            else
                ai_set_mode(ai_mode::ShortBlockHold);
            return;
        }
    } else if (situation == 11) {
        if ((f64)mem_f32(blk(0x60)) < 160.0) {
            ai_set_mode(ai_mode::RunAwayFromOpponent);
            return;
        }
    }
    f64 dist = (f64)mem_f32(blk(0x60));  // perceived distance
    if (dist < 170.0) {
        if (g_ai_opp->place_action_flags & (place_action_flags::Busy | place_action_flags::Aerial)) {
            ai_pick_mode_weighted(A_AI_AREA40_LIST);
            return;
        }
        if (g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) {  // armed
            ai_pick_mode_weighted(A_AI_AREA40_LIST);
            return;
        }
        if (dist < 160.0 && chance_check(mem_s16(A_AI_AREA40_T37_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37))) &&
            chance_check(mem_s16(A_AI_AREA40_T34_CHANCE + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34)))) {  // traits +37 / +34
            ai_set_mode(ai_mode::Strike);  // Strike
            return;
        }
        ai_set_mode(ai_mode::WalkToOpponentZAxis);
        return;
    }
    if (g_ai_self->weapon_flags & weapon_flags::HoldingWeapon) {  // armed
        ai_pick_mode_weighted(A_AI_AREA40_LIST);
        return;
    }
    if (chance_check(walk_chance / 2)) {
        ai_set_mode(ai_mode::FetchCrowdWeapon);
        return;
    }
    if (!chance_check(wait_chance / 2)) {
        ai_pick_mode_weighted(A_AI_AREA40_LIST);
        return;
    }
    ai_set_mode(ai_mode::Taunt);
}

// N64 0x801040D0: presses C-right (AI block +0x0E = 1) to switch focus, when the CPU can: in state 1,
// in state 10 with act_flags 0x02, or in state 82 at step 2.
void ai_press_focus_switch() {
    const Wrestler *self = g_ai_self;
    s16 state_id = self->state;
    if (state_id == state::TurnbucklePerch) {
        if (!(self->act_flags & act_flags::Perched))
            return;
    } else if (state_id < 11) {
        if (state_id != state::Standing)
            return;
    } else {
        if (state_id != state::GetUp)
            return;
        if (self->state_step != 2)
            return;
    }
    mem_w16(blk(0x0E), btn::CRight);  // the AI's pressed buttons: C-right
}

// N64 0x8010619C: a mode decider.
// - With SPECIAL (meter_flags 0x02): the taunt (60).
// - Beyond 170: a skill roll for ai_try_running_attack(1) (a running attack), else 58.
// - Within 160: the trait +34 chance (0x80152B14, x 10) picks the list 0x80152AFC, else the list
//   0x80152B08.
// - Between 160 and 170: mode 58.
void ai_decide_far() {
    if (g_ai_self->meter_flags & meter_flags::Special) {
        ai_set_mode(ai_mode::TauntForFinisherMode);  // No Mercy's TauntForFinisherMode here
        return;
    }
    f64 dist = (f64)mem_f32(blk(0x60));  // perceived distance
    if (170.0 < dist) {
        if (!chance_check(mem_s32(blk(0x20)))) {  // skill
            ai_set_mode(ai_mode::WalkToDownedOpponent);
            return;
        }
        ai_try_running_attack(1);
        return;
    }
    // trait +34 at 0x8016C440
    s32 trait_chance = mem_s16(0x80152B14 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34));
    if (!(dist < 160.0)) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    if (chance_check(trait_chance * 10))
        ai_pick_mode_weighted(0x80152AFC);
    else
        ai_pick_mode_weighted(0x80152B08);
}

// N64 0x80106284: a mode decider.
// - With SPECIAL: the taunt (60).
// - A failed skill roll: 58.
// - Beyond 170: a second skill roll for ai_try_running_attack(1), else 58.
// - Beyond 160: 58.
// - Within 160: the trait +34 chance (0x80152B38, x 10) picks the list 0x80152B20, else the list
//   0x80152B2C.
void ai_decide_far_b() {
    if (g_ai_self->meter_flags & meter_flags::Special) {
        ai_set_mode(ai_mode::TauntForFinisherMode);
        return;
    }
    if (!chance_check(mem_s32(blk(0x20)))) {  // skill
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    f64 dist = (f64)mem_f32(blk(0x60));  // perceived distance
    if (170.0 < dist) {
        if (!chance_check(mem_s32(blk(0x20)))) {
            ai_set_mode(ai_mode::WalkToDownedOpponent);
            return;
        }
        ai_try_running_attack(1);
        return;
    }
    if (160.0 < dist) {
        ai_set_mode(ai_mode::WalkToDownedOpponent);
        return;
    }
    // trait +34 at 0x8016C440
    s32 trait_chance = mem_s16(0x80152B38 + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_34));
    if (chance_check(trait_chance * 10))
        ai_pick_mode_weighted(0x80152B20);
    else
        ai_pick_mode_weighted(0x80152B2C);
}

// N64 0x8010638C: a mode decider.
// - With SPECIAL: the taunt (60).
// - Under rule 0x10000: a skill roll picks the list 0x80152B44.
// - Beyond 160: a skill roll (failing: nothing) picks the list 0x80152B58 with trait StyleShoot,
//   else 0x80152B64.
// - Within: a skill roll (failing: nothing) gives 55 with that bit, else the list 0x80152B78.
void ai_decide_close_b() {
    if (g_ai_self->meter_flags & meter_flags::Special) {
        ai_set_mode(ai_mode::TauntForFinisherMode);
        return;
    }
    if ((g_match_rules & match_rules::PointRule) && chance_check(mem_s32(blk(0x20)))) {  // skill
        ai_pick_mode_weighted(0x80152B44);
        return;
    }
    if (160.0 < (f64)mem_f32(blk(0x60))) {  // perceived distance
        if (!chance_check(mem_s32(blk(0x20))))
            return;
        if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot)
            ai_pick_mode_weighted(0x80152B58);
        else
            ai_pick_mode_weighted(0x80152B64);
        return;
    }
    if (!chance_check(mem_s32(blk(0x20))))
        return;
    if (mem_u32(g_ai_self->attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) {
        ai_set_mode(ai_mode::BackAway);  // No Mercy's BackAway here
        return;
    }
    ai_pick_mode_weighted(0x80152B78);
}

// N64 0x80107CC4: a chance (out of 1000) from the CPU's and its opponent's roster ids: CPU 1 against
// 5: 250, against 6: 150, against 268: 100; CPU 3 / 5 against 1: 150; otherwise 25.
s32 ai_mode_104_pair_chance() {
    s16 self_roster = g_ai_self->roster_id;
    if (self_roster == 3 || self_roster == 5)
        return g_ai_opp->roster_id == 1 ? 150 : 25;
    if (self_roster != 1)
        return 25;
    s16 opp_roster = g_ai_opp->roster_id;
    if (opp_roster == 6)
        return 150;
    if (opp_roster == 5)
        return 250;
    if (opp_roster == 268)
        return 100;
    return 25;
}

// N64 0x80109084: the CPU against a lying or dazed opponent (situations 16, 19, 20, 23, 24 of the
// standing decider).
// - In the ring (block +0x8A 0x01) with the weak-opponent plan (0x801758D0[slot]):
//   ai_decide_vs_lying_c first.
// - Then a pairing special: both in the ring, on the floor or on the raised place (0x8401), in finisher mode
//   without bonus_flags 0x04, with attrs +0x38 bits 0xC0000, a finisher other than 0x47 / 0x52 and
//   block +0x3C / +0x4C both under 30, a roll by the two wrestlers' roster ids for mode 104.
// - meter_flags 0x02: mode 60.
// - Not in finisher mode with block +0x50 81+: the trait 0x80175B52 chance (0x80152CD4) for 59
//   (match type 0x100 in the ring: 5% mode 126).
// - Else lying (20) beyond 130 mode 58, otherwise ai_decide_vs_lying_b.
// No Mercy: ai_decide_vs_lying (0x800F9E40), proposed (the group gives no counterpart). New here: the
// mode-104 block by roster id; situation 20 (No Mercy 19); mode numbers differ.
void ai_decide_vs_lying() {
    Wrestler *self = g_ai_self;
    // 0x801758D0[slot]: the weak-opponent plan byte (No Mercy's 0x8016B718), read signed
    if ((mem_u16(blk(0x8A)) & 1) && mem_s8(A_AI_FINISH_PLAN + (u32)(s32)self->slot) != 0) {
        if (ai_decide_vs_lying_c())
            return;
    }
    if (mem_u16(blk(0x8A)) & 0x8401) {
        self = g_ai_self;
        if ((self->meter_flags & meter_flags::FinisherMode) && !(self->bonus_flags & bonus_flags::FinisherTauntUsed) &&
            (mem_u32(self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 0xC0000)) {
            s32 finisher = mem_s32(A_AI_FINISHER + 4u * (u32)(s32)self->slot);  // the slot's finisher
            if (finisher != 0x47 && finisher != 0x52 && mem_s16(blk(0x3C)) < 30 && mem_s16(blk(0x4C)) < 30) {
                // the roster ids: the chance depends on who
                // the CPU and its opponent are
                s32 self_roster = self->roster_id;
                s32 pair_chance = 25;
                if (self_roster == 3 || self_roster == 5) {
                    if (g_ai_opp->roster_id == 1)
                        pair_chance = 150;
                } else if (self_roster == 1) {
                    s32 opp_roster = g_ai_opp->roster_id;
                    if (opp_roster == 6)
                        pair_chance = 150;
                    else if (opp_roster == 5)
                        pair_chance = 250;
                    else if (opp_roster == 268)
                        pair_chance = 100;
                }
                if (chance_check(pair_chance)) {
                    ai_set_mode(ai_mode::FinisherStickUpThenGrapple);
                    return;
                }
            }
        }
    }
    u8 self_ee = g_ai_self->meter_flags;
    if (self_ee & meter_flags::Special) {
        ai_set_mode(ai_mode::TauntForFinisherMode);  // No Mercy's TauntForFinisherMode here
        return;
    }
    // block +0x50: how long the opponent has been down, perceived (No Mercy's AI_OPP_DOWN)
    if (!(self_ee & meter_flags::FinisherMode) && mem_s16(blk(0x50)) >= 81 &&
        chance_check(mem_s16(0x80152CD4u + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_39)))) {  // trait +39
        if ((g_match_type & match_type::Singles) && (mem_u16(blk(0x8A)) & 1) && chance_check(50))
            ai_set_mode(ai_mode::SpecialMove);  // No Mercy's SpecialMove here
        else
            ai_set_mode(ai_mode::Taunt);  // taunt (No Mercy's Taunt)
        return;
    }
    if (mem_s32(blk(0x48)) == 20 && 130.0 < (f64)mem_f32(blk(0x68)))  // lying, beyond 130
        ai_set_mode(ai_mode::WalkToDownedOpponent);  // approach_downed
    else
        ai_decide_vs_lying_b();
}

// N64 0x80109B08: at a downed opponent, the far choice (1 when it set a mode, except mode 6).
// - Lying (situation 20): mode 65.
// - Beyond 200 (block +0x60): a 60% roll and the trait 0x80175AB8 chance (0x80152CDC) for mode 13.
// - Then 6 or 12: healthy (block +0x4C 100+) 50 / 50; hurt, in the ring (block +0x8A 0x01), 25% a
//   favourite of moves 192 / 194 / 196 / 198 (move-set flag 0x8000) for modes 14 / 15 / 16 / 17,
//   else 90% 12.
// - 12: beyond 200 mode 58, else 12.
// - 6: beyond 200 58, else mode 6, returning 0.
// The slot argument is not read.
// No Mercy: ai_decide_vs_down_far (0x800FA5E0), proposed (the group gives no counterpart). Mode numbers
// and the lying situation (20, No Mercy 19) differ; the move records are 32 bytes with the flags at
// +0x1C (No Mercy 36 / +0x20); the health is read again after the healthy roll.
s32 ai_decide_vs_down_far(s32 slot) {
    (void)slot;  // the original overwrites a0 at once
    if (mem_s32(blk(0x48)) == 20) {  // the opponent's situation: lying
        ai_set_mode(ai_mode::LongWait);
        return 1;
    }
    if (200.0 < (f64)mem_f32(blk(0x60)) && chance_check(600) &&
        chance_check(mem_s16(0x80152CDCu + 2u * (u32)(s32)mem_s8(A_AI_TRAIT_37)))) {  // trait +37
        ai_set_mode(ai_mode::RunAndStrike);  // No Mercy's RunAndStrike here
        return 1;
    }
    s32 planned_mode = 0;  // ? left unset by the original on no path that reads it
    bool hurt = mem_s16(blk(0x4C)) < 100;  // the opponent's health, perceived
    if (!hurt) {
        planned_mode = chance_check(500) ? ai_mode::StrikeThenFollowUp : ai_mode::Strike;
        hurt = mem_s16(blk(0x4C)) < 100;  // the original reads it again
    }
    if (hurt) {
        if ((mem_u16(blk(0x8A)) & 1) && chance_check(250)) {
            u32 move_set = mem_u32(blk(0x90));  // the slot's move set, 32-byte records
            if (mem_u32(move_set + 0x181C) & 0x8000) {  // move 192 a favourite
                ai_set_mode(ai_mode::SideStepAndRun);
                return 1;
            }
            if (mem_u32(move_set + 0x185C) & 0x8000) {  // move 194
                ai_set_mode(ai_mode::SideStepAndRunAlternate);
                return 1;
            }
            if (mem_u32(move_set + 0x189C) & 0x8000) {  // move 196
                ai_set_mode(ai_mode::LineUpAndRunInWithStrike);
                return 1;
            }
            if (mem_u32(move_set + 0x18DC) & 0x8000) {  // move 198
                ai_set_mode(ai_mode::LineUpAndRunInWithStrikeAlternate);
                return 1;
            }
        }
        planned_mode = chance_check(900) ? ai_mode::StrikeThenFollowUp : ai_mode::Strike;
    }
    if (planned_mode == ai_mode::Strike) {
        if (200.0 < (f64)mem_f32(blk(0x60))) {
            ai_set_mode(ai_mode::WalkToDownedOpponent);  // approach_downed
            return 1;
        }
        ai_set_mode(ai_mode::Strike);  // strike
        return 0;
    }
    if (planned_mode == ai_mode::StrikeThenFollowUp) {
        ai_set_mode(200.0 < (f64)mem_f32(blk(0x60)) ? ai_mode::WalkToDownedOpponent : ai_mode::StrikeThenFollowUp);  // 12: No Mercy's StrikeThenFollowUp
        return 1;
    }
    return 0;
}

// N64 0x80109CF0: at a downed opponent, the near choice (1 when it set a mode).
// - Lying (situation 20): mode 65.
// - Healthy (block +0x4C 100+): 50 / 50 modes 1 / 2.
// - Hurt: in the ring 25% a favourite move 104 / 105 for modes 4 / 5, else 90% 2.
// - Mode 1 beyond 160, mode 2 beyond 130 (block +0x60): mode 58.
// The slot argument is not read.
// No Mercy: ai_decide_vs_down_near (0x800FA7C8), proposed (the group gives no counterpart). Mode
// numbers and the lying situation (20) differ; 32-byte move records, flags at +0x1C; the health is
// read again after the healthy roll.
s32 ai_decide_vs_down_near(s32 slot) {
    (void)slot;  // the original overwrites a0 at once
    if (mem_s32(blk(0x48)) == 20) {  // lying
        ai_set_mode(ai_mode::LongWait);
        return 1;
    }
    s32 planned_mode = 0;  // ? left unset by the original on no path that reads it
    bool hurt = mem_s16(blk(0x4C)) < 100;
    if (!hurt) {
        planned_mode = chance_check(500) ? ai_mode::GrappleApproach : ai_mode::EngageNearbyOpponent;
        hurt = mem_s16(blk(0x4C)) < 100;  // the original reads it again
    }
    if (hurt) {
        if ((mem_u16(blk(0x8A)) & 1) && chance_check(250)) {
            u32 move_set = mem_u32(blk(0x90));  // the slot's move set
            if (mem_u32(move_set + 0xD1C) & 0x8000) {  // move 104 a favourite
                ai_set_mode(ai_mode::LineUpAndRunIn);
                return 1;
            }
            if (mem_u32(move_set + 0xD3C) & 0x8000) {  // move 105
                ai_set_mode(ai_mode::LineUpAndRunInAlternate);
                return 1;
            }
        }
        planned_mode = chance_check(900) ? ai_mode::GrappleApproach : ai_mode::EngageNearbyOpponent;
    }
    if (planned_mode == ai_mode::EngageNearbyOpponent) {
        ai_set_mode(160.0 < (f64)mem_f32(blk(0x60)) ? ai_mode::WalkToDownedOpponent : ai_mode::EngageNearbyOpponent);
        return 1;
    }
    if (planned_mode == ai_mode::GrappleApproach) {
        ai_set_mode(130.0 < (f64)mem_f32(blk(0x60)) ? ai_mode::WalkToDownedOpponent : ai_mode::GrappleApproach);
        return 1;
    }
    return 0;
}

// N64 0x8010D404: sets the CPU's mode (ai_set_mode, inlined: AI block +0x00 = mode, step +0x04 and
// timer +0x08 0, mode flags +0x88 0x03 cleared, +0x56 = the opponent's state, then flag 0x01), then
// sets the CPU's update_flags (+0x5E) 0x01.
// No Mercy: ai_set_mode_now (0x800FCF44). ai_set_mode is inlined; the flag word is +0x5E here
// (No Mercy +0x88); otherwise no difference found.
void ai_set_mode_now(s32 mode) {
    ai_set_mode(mode);
    Wrestler *w = g_ai_self;  // re-read from 0x80175A70 after the mode is set
    w->update_flags = (u16)(w->update_flags | update_flags::RunAgain);  // lhu / ori 1 / sh +0x5E
}

// N64 0x8010D460: ai_set_mode (inlined) when the mode differs from the current one (AI block +0x00,
// compared as a full word).
// No Mercy: ai_set_mode_if_new (0x800FCF74). ai_set_mode is inlined here; no difference found.
void ai_set_mode_if_new(s32 mode) {
    if (mem_s32(blk(0x00)) != mode)
        ai_set_mode(mode);
}

// N64 0x8010D4B8: a weighted mode pick: `table` is a list of 6-byte (s16 threshold, s16 mode, u8 ?,
// u8 flags) entries; the first entry whose threshold is not below a random 0-999 (rand_pool_next) gives
// the mode (the loop would also stop at a threshold of -1, but every list here ends at 1000). It is set as
// ai_set_mode does (inlined), and the entry's flags byte
// (+5) goes into the mode flags (AI block +0x88) bits 0x03.
// No Mercy: ai_pick_mode_weighted (0x800FCFA4). ai_set_mode is inlined; the flags byte is +0x88
// (No Mercy +0x80); otherwise no difference found.
void ai_pick_mode_weighted(u32 table) {
    s32 roll = rand_pool_next();
    while (mem_s16(table) != -1 && mem_s16(table) < roll)
        table += 6;
    ai_set_mode(mem_s16(table + 2));
    mem_w8(blk(0x88), (u8)(mem_u8(blk(0x88)) & 0xFC));
    mem_w8(blk(0x88), (u8)(mem_u8(blk(0x88)) | mem_u8(table + 5)));
}

// N64 0x8010D590: ai_pick_mode_weighted's weighted pick, only while the CPU has no mode (AI block +0x00 == 0,
// mode 0: think). No random number is drawn otherwise.
// No Mercy: ai_pick_mode_weighted_idle (0x800FD040). ai_set_mode is inlined; the flags byte is +0x88
// (No Mercy +0x80); otherwise no difference found.
void ai_pick_mode_weighted_idle(u32 table) {
    if (mem_s32(blk(0x00)) != ai_mode::Think)  // mode 0: think
        return;
    s32 roll = rand_pool_next();
    while (mem_s16(table) != -1 && mem_s16(table) < roll)
        table += 6;
    ai_set_mode(mem_s16(table + 2));
    mem_w8(blk(0x88), (u8)(mem_u8(blk(0x88)) & 0xFC));
    mem_w8(blk(0x88), (u8)(mem_u8(blk(0x88)) | mem_u8(table + 5)));
}

// N64 0x8010DB94: how far a point is from ring side 0-3 (the ring edges at +-230): 230 - z, 230 - x,
// z + 230, x + 230 (in f64, rounded to f32).
// No Mercy: ai_side_distance (0x800FD5FC). For a side outside 0-3 No Mercy returns 230; this game
// returns $f0 untouched (whatever the caller left there).
f32 ai_side_distance(s32 side, const Vec3 *point) {
    switch (side) {
    case ring_side::Far: return (f32)(230.0 - (f64)point->z);  // 0x801562E0
    case ring_side::Right: return (f32)(230.0 - (f64)point->x);
    case ring_side::Near: return (f32)((f64)point->z + 230.0);  // 0x801562E8
    case ring_side::Left: return (f32)((f64)point->x + 230.0);
    default:
        // ? the original returns with $f0 unset: the caller's leftover value
        VP_UNDECOMPILED("side outside 0-3: the original returns whatever $f0 held");
    }
}

// N64 0x8010DDB8: the decision for a wrestler that follows another (role_flags 0x01; a run-in ally),
// standing (state 1) only.
// - It takes its partner as its opponent when its own opponent is more than 200 away (perceived, AI
//   block +0x68).
// - On the floor (place_action_flags 0x20): it walks down the entrance way to the ring (mode 81) when its point (copy
//   at 0x8016C190) is 528 or more down the z axis, else round to its team's corner (82) when its ring zone (AI block
//   +0x42) is below 2 (slot 2) or 2 and above (other slots).
// No Mercy: ai_decide_ring_simple (0x800FD828). The floor test is place_action_flags 0x20 (No Mercy location
// 0x04); the entrance-way threshold is 528 (No Mercy 530); the modes are 81 / 82 (No Mercy 71 / 72);
// ai_set_mode is inlined.
void ai_decide_ring_simple() {
    Wrestler *self = g_ai_self;
    if (self->state != state::Standing)
        return;
    if ((self->role_flags & role_flags::RingsideAlly) && self->opponent != self->partner &&
        200.0 < (f64)mem_f32(blk(0x68))) {
        self->opponent = self->partner;
        return;
    }
    if (!(self->place_action_flags & place_action_flags::OnFloor))  // on the floor
        return;
    if (528.0 <= (f64)mem_f32(A_AI_SELF_POINT_Z)) {  // z of the CPU's point copy (No Mercy A_AI_SELF_POINT + 8)
        ai_set_mode(ai_mode::WalkDownTheRing);  // walk down the entrance way
        return;
    }
    s16 zone = mem_s16(blk(0x42));  // its own ring zone (No Mercy AI_ZONE_SELF)
    if (self->slot == 2) {
        if (zone < 2)
            ai_set_mode(ai_mode::WalkToTeamCorner);  // walk round to its team's corner
    } else {
        if (zone >= 2)
            ai_set_mode(ai_mode::WalkToTeamCorner);
    }
}

// N64 0x80111794: mode 22, walk to an opponent that is down and pick it up.
// - Step 0: not down (15) mode 0; out of its body's reach the d-pad toward it, else step 1.
// - Step 1: R.
// - Step 2: while its own state is 0x3B (the pickup) R is held for the first four steps; any other
//   state mode 0.
void ai_mode_22_pick_up() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        if (mem_s32(blk(0x48)) != 15) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (mem_f32(blk(0x84)) < mem_f32(blk(0x68))) {
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};  // the CPU's point copy
            Vec3 opponent_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};  // the opponent's point copy
            s32 dir = dir8_to(&self_point, &opponent_point);  // dir8_to
            mem_w16(blk(0x0C), mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir));
        } else {
            mem_w32(blk(0x04), 1);
        }
        return;
    }
    if (step == 1) {
        mem_w16(blk(0x0C), btn::R);  // R
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 2)
        return;
    Wrestler *self = g_ai_self;
    if (self->state != state::PickUpDownedOpponentAttacker) {  // 0x3B, the pickup
        ai_set_mode(ai_mode::Think);
        return;
    }
    if (self->state_step < 4)
        mem_w16(blk(0x0C), btn::R);
}

// N64 0x801118C4: mode 23, pick up a downed opponent: step 0 R; step 1 its own situation 59 goes on,
// else mode 0 (the saved mode +0x8E cleared); step 2 waits through 59, then the mode saved at +0x8E.
void ai_mode_23_pickup() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        mem_w16(blk(0x0C), btn::R);  // R
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step == 1) {
        if (mem_s32(blk(0x24)) == 59) {
            mem_w32(blk(0x04), 2);
            return;
        }
        mem_w16(blk(0x8E), ai_mode::Think);
        ai_set_mode(ai_mode::Think);
        return;
    }
    if (step != 2)
        return;
    if (mem_s32(blk(0x24)) == 59)
        return;
    ai_set_mode(mem_s16(blk(0x8E)));  // back to the saved mode
}

// N64 0x80111B74: AI mode 25, a strike at a downed opponent.
// - Step 0: against an opponent in situation 15 (down) B is pressed (held, +0x0C) and the step moves
//   on; otherwise the return mode (+0x8E) is cleared and the CPU thinks again (mode 0).
// - Step 1: its own strike (situation 9) moves on to step 2; otherwise as step 0's give-up.
// - Step 2: once its strike (situation 9) is over, the mode saved at +0x8E (kept, not cleared).
void ai_mode_25_strike() {
    switch (mem_s32(blk(0x04))) {
    case 0:
        if (mem_s32(blk(0x48)) == 15) {  // the opponent's situation: down
            mem_w16(blk(0x0C), btn::B);  // held: B
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        mem_w16(blk(0x8E), ai_mode::Think);  // the return mode
        ai_set_mode(ai_mode::Think);  // think (inlined in the original)
        return;
    case 1:
        if (mem_s32(blk(0x24)) == 9) {  // its own situation: striking
            mem_w32(blk(0x04), 2);
            return;
        }
        mem_w16(blk(0x8E), ai_mode::Think);  // the return mode
        ai_set_mode(ai_mode::Think);  // think (inlined in the original)
        return;
    case 2:
        if (mem_s32(blk(0x24)) == 9)  // still striking
            return;
        ai_set_mode(mem_s16(blk(0x8E)));  // the return mode (inlined in the original; +0x8E kept)
        return;
    default:
        return;
    }
}

// N64 0x80111C80: AI modes 26 / 27, a grapple.
// - Step 0: mode 26 first goes to mode 22 (walk to the opponent and pick it up) when
//   ai_ground_move_needs_pickup says so; otherwise the step moves on.
// - Step 1: standing (situation 1) holds A, or A + B in mode 26 with the opponent's perceived spirit
//   (+0x4E) under 10 and the CPU's meter_flags 0x04; in the grapple (situation 62) step 2; anything else
//   thinks (mode 0).
// - Step 2: while in the grapple, on the floor (place_action_flags 0x20) with the rule 0x100 off, the count-out
//   option (s8 0x800A4050) on and fewer than 3 counts left (0x80175120), R is pressed (+0x0E); out of
//   the grapple, mode 0.
void ai_mode_26_grapple() {
    switch (mem_s32(blk(0x04))) {
    case 0:
        if (mem_s32(blk(0x00)) == ai_mode::GrappleUnlessPickUpMove && ai_ground_move_needs_pickup()) {
            ai_set_mode(ai_mode::WalkToDownedOpponentAndPickUp);  // pick-up (inlined in the original)
            return;
        }
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 1: {
        s32 own_situation = mem_s32(blk(0x24));  // its own situation
        if (own_situation == 1) {  // standing
            if (mem_s32(blk(0x00)) == ai_mode::GrappleUnlessPickUpMove && mem_s16(blk(0x4E)) < 10 && (g_ai_self->meter_flags & meter_flags::FinisherMode)) {
                mem_w16(blk(0x0C), (btn::A | btn::B));  // held: A + B
                return;
            }
            mem_w16(blk(0x0C), btn::A);  // held: A
            return;
        }
        if (own_situation == 62) {  // in the grapple
            mem_w32(blk(0x04), 2);
            return;
        }
        ai_set_mode(ai_mode::Think);  // think (inlined in the original)
        return;
    }
    case 2:
        if (mem_s32(blk(0x24)) == 62) {
            if ((g_ai_self->place_action_flags & place_action_flags::OnFloor) && !(g_match_rules & match_rules::FallsCountAnywhere) && mem_s8(A_COUNTOUT_OPTION) != countout::Off &&
                mem_s32(A_COUNTOUT_LEFT) < 3)  // the count-out option, g_countout_left
                mem_w16(blk(0x0E), btn::R);  // pressed: R
            return;
        }
        ai_set_mode(ai_mode::Think);  // think (inlined in the original)
        return;
    default:
        return;
    }
}

// N64 0x80111E88: for an opponent on the mat (place_action_flags 0x200): the CPU's ground move from where it
// stands.
// - Chosen by the side (|angle to the opponent (AI block +0x70) against its facing| under 1024), its
//   pose_flags 0x01 (face down) and place_action_flags 0x400 through the table at 0x80153188.
// - 1 when the move set (AI block +0x90, 32-byte records) marks that move 0x200 (flags at +0x1C) or
//   the slot's animation for it (0x800906B0 + 1096 x slot) is the style that gives 11600 after + 8278
//   at 0x8016D0B0; such a move starts from a pick-up instead.
// No Mercy: ai_ground_move_needs_pickup (0x80100850). The mat / sitting flags are place_action_flags 0x200 /
// 0x400 (No Mercy action_flags 0x08 / 0x10); the move-set records are 32 bytes with the flags at +0x1C
// (No Mercy 36 / +0x20); the tables are 0x80153188 / 0x800906B0 / 0x8016D0B0 (No Mercy 0x80145D74 /
// 0x8008FA70 / 0x8015A700) and the style test + 8278 == 11600 (No Mercy + 13090 == 15933).
s32 ai_ground_move_needs_pickup() {
    const Wrestler *o = g_ai_opp;
    if (!(o->place_action_flags & place_action_flags::Down))
        return 0;
    bool near_side = abs_i(angle_diff(mem_s32(blk(0x70)), o->facing)) < 1024;  // No Mercy's angle_diff
    o = g_ai_opp;  // re-read by the original
    bool sitting = (o->place_action_flags & place_action_flags::Sitting) != 0;
    s32 table_index;
    if (o->pose_flags & pose_flags::FaceDown)
        table_index = near_side ? (sitting ? 7 : 3) : (sitting ? 5 : 1);
    else  // the near face-up case is (place_action_flags >> 8) & 4
        table_index = near_side ? (sitting ? 4 : 0) : (sitting ? 6 : 2);
    s32 move_id = mem_s16(0x80153188 + 2u * (u32)table_index);
    if (mem_u32(mem_u32(blk(0x90)) + 32u * (u32)move_id + 28) & 0x200)  // the move set's flags (+0x1C)
        return 1;
    s16 anim = mem_s16(A_MOVE_ANIMS + 1096u * (u32)(s32)g_ai_self->slot + 2u * (u32)move_id);
    // The asm adds 8278 to the table's s16 and compares with 11600.
    return mem_s16(A_STYLE_ANIMS + 2u * (u32)(s32)anim) + 8278 == 11600 ? 1 : 0;
}

// N64 0x80113A58: the directions 0-7 (out[0], out[1]; -1 for none) from the CPU to the first two
// other loaded wrestlers (not the CPU, not its opponent) sharing a place bit (place_action_flags 0x78) with it.
// No Mercy: ai_others_dirs (0x80101EF0). The place test is place_action_flags & 0x78 (No Mercy location &
// 0x7FF); the CPU's point is the copy at 0x8016C190, passed by address; the angle is the fourth word
// of line_xz's out record (No Mercy angle_to). Otherwise no difference found.
void ai_others_dirs(s32 *out) {
    out[0] = -1;
    out[1] = -1;
    s32 n = 0;
    // The original walks the records through the g_wrestlers pointer at 0x80175A74.
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)  // an empty slot (No Mercy's roster_id)
            continue;
        const Wrestler *self = g_ai_self;
        if (w->slot == self->slot)
            continue;
        if (w->slot == g_ai_opp->slot)
            continue;
        if (!(self->place_action_flags & w->place_action_flags & place_action_flags::AnyPlace))
            continue;
        // N64 0x8016C190: the copy of the CPU's point_120 (No Mercy's ai_self_point).
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
        Vec4 line;  // x dx, y the distance, z dz, w the angle (an s32)
        line_xz(&self_point, &w->point_120, &line);
        s32 angle;
        std::memcpy(&angle, &line.w, 4);
        n++;
        *out = (s8)angle_dir8(angle);
        out++;
        if (n >= 2)
            return;
    }
}

// N64 0x80113B5C: whether to take the hold from behind (mode 124), in the ring (place_action_flags 0x08).
// - Not under match type 0x100.
// - With match type 0x200: only with the partner (0x80175AA8) in the ring and standing (state 1).
// - With types 0x10400: only with a third wrestler (loaded, not the CPU or its opponent, not in state
//   167, not entrant_flags 0x01) standing in the ring.
// - Then ai_chance_by_advantage (1 when it passed).
// No Mercy: ai_lockup_rear_hold_check (0x80101FE8). The ring test is place_action_flags 0x08 (No Mercy location
// 0x01); the match types are 0x100 / 0x200 / 0x10400 (No Mercy 0x1000 / 0x2000 / 0xC000); the
// partner is the g_ai_partner pointer (No Mercy g_wrestlers[s->partner]); the excluded state is 167
// (No Mercy 163, RunIn); the result is normalised to 0 / 1.
s32 ai_lockup_rear_hold_check() {
    const Wrestler *self = g_ai_self;
    if (!(self->place_action_flags & place_action_flags::InRing))  // in the ring
        return 0;
    if (g_match_type & match_type::Singles)
        return 0;
    if (g_match_type & match_type::Tag) {
        const Wrestler *partner = g_ai_partner;
        if (!(partner->place_action_flags & place_action_flags::InRing))
            return 0;
        if (partner->state != state::Standing)
            return 0;
    }
    if (g_match_type & (match_type::Elimination | match_type::TripleThreat)) {
        s32 i;
        // The original walks the records through the g_wrestlers pointer at 0x80175A74.
        for (i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            if (w->roster_id == -1)  // an empty slot (No Mercy's roster_id)
                continue;
            if (w->slot == g_ai_self->slot)
                continue;
            if (w->slot == g_ai_opp->slot)
                continue;
            if (w->state == state::RunIn)
                continue;
            if (w->entrant_flags & entrant_flags::NextEntrantPending)
                continue;
            if (w->state != state::Standing)
                continue;
            if (w->place_action_flags & place_action_flags::InRing)  // in the ring
                break;
        }
        if (i == 4)
            return 0;
    }
    return ai_chance_by_advantage() != 0 ? 1 : 0;  // the original passes a0 = 1, which it ignores
}

// N64 0x80113CA0: whether the CPU, behind its opponent in a lock-up, carries it (mode 125, C-up), with a
// partner or third wrestler standing ready in the ring.
// - Never in match type 0x100 or with its end_flags 0x01.
// - In a tag match (type 0x200): its partner must be standing (state 1) at place_action_flags 0x08 and have the
//   attrs +0x34 bit 0x500000 when the CPU is at 0x08, 0x200000 when it is at 0x20.
// - In match types 0x10400: the record at 0x80175A74 is checked the same way four times (see the
//   loop).
// - Then ai_chance_by_advantage.
s32 ai_lockup_carry_check() {
    u32 type_bits = g_match_type;
    if (type_bits & match_type::Singles)
        return 0;
    Wrestler *cpu = g_ai_self;  // the CPU
    if (cpu->end_flags & end_flags::Out)
        return 0;
    if (type_bits & match_type::Tag) {
        Wrestler *partner = g_ai_partner;
        if (!(partner->place_action_flags & place_action_flags::InRing))
            return 0;
        if (partner->state != state::Standing)
            return 0;
        if (cpu->place_action_flags & place_action_flags::InRing) {
            if (!(mem_u32(partner->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x500000))
                return 0;
        }
        if (g_ai_self->place_action_flags & place_action_flags::OnFloor) {
            if (!(mem_u32(g_ai_partner->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x200000))
                return 0;
        }
    }
    if (g_match_type & (match_type::Elimination | match_type::TripleThreat)) {
        Wrestler *self = g_ai_self;
        Wrestler *opp = g_ai_opp;
        // The pointer at 0x80175A74 (A_AI_WRESTLERS, slot 0's record), read once. The loop below never
        // moves on from it, so all four passes test slot 0 (i ends 0 or 4).
        Wrestler *rec = &g_wrestlers[(mem_u32(A_AI_WRESTLERS) - A_WRESTLERS) / 788u];
        s16 rec_roster_id = rec->roster_id;  // read once, before the loop
        s32 i = 0;
        for (; i < 4; i++) {
            if (rec_roster_id == -1)
                continue;
            if (rec->slot == self->slot)
                continue;
            if (rec->slot == opp->slot)
                continue;
            if (rec->state == state::RunIn)
                continue;
            if (rec->entrant_flags & entrant_flags::NextEntrantPending)
                continue;
            if (rec->state != state::Standing)
                continue;
            if (!(rec->place_action_flags & place_action_flags::InRing))
                continue;
            u16 self_place = self->place_action_flags;
            if ((self_place & place_action_flags::InRing) && (mem_u32(rec->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x500000))
                break;
            if ((self_place & place_action_flags::OnFloor) &&(mem_u32(rec->attrs + offsetof(WrestlerAttrs, has_move_a)) & 0x200000))
                break;
        }
        if (i == 4)
            return 0;
    }
    // (the original also loads 2 into a0; ai_chance_by_advantage takes no argument and sets its own)
    if (ai_chance_by_advantage() != 0)
        return 1;
    return 0;
}

// N64 0x80113F50: AI mode 30, the CPU's side of the strike exchange inside a grapple (own situation
// 37).
// - Step 0: a timer (+0x18) of 3-6 (rand_pool_next & 3, + 3).
// - Step 1: out of situation 37 it thinks (mode 0); else the timer counts down and, once below 0 (so
//   every frame from then on), acts. n is the CPU's exchange count (grapple_strikes_blows_left:
//   aux_timer in state 90, else -1).
// - With grapple_flags 0x01: a roll under the s16 at 0x801532C0 + 2 x (10 - n) either presses A + B (+0x0E)
//   (weak-opponent flag with plan move 72, or without it the opponent's perceived spirit under 10 and
//   a 10% roll), or pushes the stick up (+0x13 = 80) (plan move 70, or attrs +0x38 bit 0x01), or goes
//   to mode 29 (lock-up move); a failed roll falls to the B path.
// - Without grapple_flags 0x01: a roll on the skill (+0x20; halved when the opponent's count,
//   strikes_defender_guard_count, is 2; 0 when under 2) goes to mode 29.
// - The B path: B pressed (+0x0E), then a held input (+0x0C) from the five 4-byte (s16 move, u16
//   buttons) entries at 0x801532AC:
//   - with the weak-opponent flag and a 15% roll the plan move's entry;
//   - else with a 15% roll the first whose move record (32 bytes at AI block +0x90, flags at +0x1C)
//     has 0x8000;
//   - both only when the record has 0x80000 and n < 3 (a match that fails sets nothing);
//   - else a random entry (roll % 5), set unless its record has 0x80000 and n >= 3.
void ai_mode_30_grapple_strikes() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        s32 roll = rand_pool_next();
        mem_w32(blk(0x18), (u32)((roll & 3) + 3));  // the timer
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    if (mem_s32(blk(0x24)) != 37) {  // its own situation: the strike exchange
        ai_set_mode(ai_mode::Think);  // think (inlined in the original)
        return;
    }
    s32 timer = mem_s32(blk(0x18)) - 1;
    mem_w32(blk(0x18), (u32)timer);
    if (timer >= 0)
        return;
    s32 n = grapple_strikes_blows_left(g_ai_self->slot);  // the CPU's exchange count (-1 out of state 90)
    if (g_ai_self->grapple_flags & grapple_flags::FinisherMode) {
        if (rand_pool_next() < mem_s16(0x801532C0 + 2u * (u32)(10 - n))) {
            s32 slot = g_ai_self->slot;
            if (mem_s8(A_AI_FINISH_PLAN + (u32)slot) != 0) {  // the weak-opponent flag
                s32 plan = mem_s32(A_AI_FINISHER + 4u * (u32)slot);  // the planned move
                if (plan == 72) {
                    mem_w16(blk(0x0E), (btn::A | btn::B));  // pressed: A + B
                    return;
                }
                if (plan == 70) {
                    mem_w8(blk(0x13), 80);  // stick up
                    return;
                }
            } else {
                if (mem_s16(blk(0x4E)) < 10 && chance_check(100)) {  // the opponent's spirit, perceived
                    mem_w16(blk(0x0E), (btn::A | btn::B));  // pressed: A + B
                    return;
                }
                if (mem_u16(g_ai_self->attrs + offsetof(WrestlerAttrs, has_move_b)) & 1) {
                    mem_w8(blk(0x13), 80);  // stick up
                    return;
                }
            }
            ai_set_mode(ai_mode::LockupPressMove);  // the lock-up move (inlined in the original)
            return;
        }
        // a failed roll: the B path below
    } else {
        s32 chance = 0;
        s32 guard_count = strikes_defender_guard_count(g_ai_opp->slot);  // the opponent's exchange count (0 out of 0x5B / 0x61)
        if (guard_count == 2)
            chance = mem_s32(blk(0x20)) / 2;  // the skill, halved
        if (!(guard_count < 3))
            chance = mem_s32(blk(0x20));  // the skill
        if (chance_check(chance)) {
            ai_set_mode(ai_mode::LockupPressMove);  // the lock-up move (inlined in the original)
            return;
        }
    }
    mem_w16(blk(0x0E), btn::B);  // pressed: B
    const u32 table = 0x801532AC;  // five (s16 move, u16 buttons) entries
    if (mem_s8(A_AI_FINISH_PLAN + (u32)(s32)g_ai_self->slot) != 0 && chance_check(150)) {
        for (s32 i = 0; i < 5; i++) {
            u32 entry = table + 4u * (u32)i;
            s32 plan = mem_s32(A_AI_FINISHER + 4u * (u32)(s32)g_ai_self->slot);  // the planned move
            if (plan == mem_s16(entry)) {
                if ((mem_u32(mem_u32(blk(0x90)) + 32u * (u32)plan + 0x1C) & 0x80000) && n < 3)
                    mem_w16(blk(0x0C), mem_u16(entry + 2));  // held: the entry's buttons
                return;
            }
        }
    }
    if (chance_check(150)) {
        u32 move_records = mem_u32(blk(0x90));  // the move records (read once by the original)
        for (s32 i = 0; i < 5; i++) {
            u32 entry = table + 4u * (u32)i;
            u32 move_flags = mem_u32(move_records + 32u * (u32)(s32)mem_s16(entry) + 0x1C);
            if (move_flags & 0x8000) {  // a favourite
                if ((move_flags & 0x80000) && n < 3)
                    mem_w16(blk(0x0C), mem_u16(entry + 2));
                return;
            }
        }
    }
    s32 roll = rand_pool_next();
    u32 entry = table + 4u * (u32)(roll % 5);
    if (!(mem_u32(mem_u32(blk(0x90)) + 32u * (u32)(s32)mem_s16(entry) + 0x1C) & 0x80000) || n < 3)
        mem_w16(blk(0x0C), mem_u16(entry + 2));  // held: the entry's buttons
}

// N64 0x8011437C: AI mode 31, the defending side of the strike exchange inside a grapple (own
// situation 38): each frame a held d-pad direction (+0x0C) from the weighted list at 0x80153040
// (ai_pick_dpad's walk, inlined). Out of situation 38 it thinks (mode 0).
void ai_mode_31_grapple_strikes_defend() {
    if (mem_s32(blk(0x24)) != 38) {
        ai_set_mode(ai_mode::Think);  // think (inlined in the original)
        return;
    }
    mem_w16(blk(0x0C), ai_pick_dpad(A_AI_GUARD_DPAD_LIST));  // inlined in the original (same walk, r drawn first)
}

// N64 0x80114A44: the CPU's press in a struggle, with `n` (the caller's count).
// - First roll: on skill (block +0x20) x the struggle rate, made certain (1000) at CPU levels 5-6
//   against an opponent with role_flags 0x04 and a perceived health lead of 41 or more
//   (block +0x4C - +0x3C); presses 0xC020 (block +0x0E).
// - Second roll, against the ropes (wall_dirs 0xF00) with the record's points (+0x30C) - n - 1 above 0: 1000
//   under rule 0x08, else the table chance by both +22 traits once a region the opponent's move
//   hurts is below the table threshold + the margin; presses 15.
void ai_ground_hold_struggle_points(s32 n) {
    f32 rate = ai_struggle_rate(g_ai_blk);
    s32 press_chance = (s32)((f32)mem_s32(blk(0x20)) * rate);  // its skill x the rate
    s32 level = mem_s32(blk(0x1C));  // the CPU level
    if (level < 7 && !(level < cpu_level::AiHard) && (g_ai_opp->role_flags & role_flags::CpuControlled)) {
        if (!(mem_s16(blk(0x4C)) - mem_s16(blk(0x3C)) < 41))
            press_chance = 1000;
    }
    if (chance_check(press_chance))
        mem_w16(blk(0x0E), (btn::A | btn::B | btn::L));  // the press
    Wrestler *self = g_ai_self;
    s32 left = self->points - n - 1;
    if (left < 0)
        left = 0;
    press_chance = 0;
    if ((self->wall_dirs & btn::DPad) && left > 0) {
        if (g_match_rules & match_rules::Knockout) {
            press_chance = 1000;
        } else {
            Wrestler *o = g_ai_opp;
            u32 row = 8u * (u32)(3 * (s32)mem_s8(self->attrs + offsetof(WrestlerAttrs, hold_skill)) + (s32)mem_s8(o->attrs + offsetof(WrestlerAttrs, hold_skill)));
            s32 threshold = mem_s32(0x801532F4 + row) + left;  // the threshold for the two traits, plus the margin
            s32 chance = mem_s32(0x801532F8 + row);
            u32 move_rec = o->move;
            for (s32 i = 0; i < 5; i++) {
                if (mem_s8(move_rec + 18 + i) > 0) {  // the opponent's move hurts region i
                    if (mem_f32(blk(0x28 + 4u * (u32)i)) < (f32)threshold) {
                        press_chance = chance;
                        break;
                    }
                }
            }
        }
    }
    if (chance_check(press_chance))
        mem_w16(blk(0x0E), btn::CButtons);
}

// N64 0x80115894: AI modes 43 / 44 / 45, leaving the ring through the ropes.
// - Modes 43 and 45 give up (mode 0) under the rules 0x404, and in step 0 with the count-out option
//   (s8 0x800A4050) on and fewer than 4 counts left (0x80175120).
// - Step 0, mode 45: past z 498 (the CPU's point, 0x8016C198) holds d-pad down and stays; else the
//   d-pad by the opponent's ring quarter (+0x52: 0-1 right, 2-3 left) into +0x10; beyond |x| 75 C-up
//   pressed and that d-pad held (step 2), else it with C-down held (step 1).
// - Step 0, modes 43 / 44: the CPU's distance to the ropes of the opponent's ring zone (+0x54; 0 for
//   mode 43 when the opponent is in the ring, place_action_flags 0x08); under 180 C-up pressed and the d-pad
//   toward the opponent held (step 2), else C-down held (step 1).
// - Step 1: situation 4 goes to mode 132; situation 2 holds C-down; situation 54 (getting out) within
//   160 of an opponent in situation 8 / 11 rolls the skill for step 4 (else step 5); others think.
// - Step 2: C-up pressed with the d-pad (45: the one in +0x10; else toward the opponent) held;
//   situation 54 steps on; standing (1) with the opponent in the ring, or any other situation, thinks.
// - Step 3: getting out, C-up held, and within 160 of an opponent in situation 8 / 11 the skill roll
//   for step 4 / 5.
// - Step 4: getting out, L against situation 11, R against 8.
// - Step 5: waits while getting out.
// - Out of situation 54 in steps 3-5: mode 0.
void ai_mode_43_leave_ring() {
    s32 mode = mem_s32(blk(0x00));
    if ((mode == ai_mode::LeaveRingThroughRopes || mode == ai_mode::LeaveRaisedPlaceToFloor) && (g_match_rules & (match_rules::InRingOnly | match_rules::OverTheTop))) {
        ai_set_mode(ai_mode::Think);  // think (inlined in the original)
        return;
    }
    switch ((u32)mem_s32(blk(0x04))) {
    case 0: {
        mode = mem_s32(blk(0x00));
        if ((mode == ai_mode::LeaveRingThroughRopes || mode == ai_mode::LeaveRaisedPlaceToFloor) && mem_s8(A_COUNTOUT_OPTION) != countout::Off && mem_s32(A_COUNTOUT_LEFT) < 4) {  // g_countout_left
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (mem_s32(blk(0x00)) == ai_mode::LeaveRaisedPlaceToFloor) {
            if (498.0 < (f64)mem_f32(A_AI_SELF_POINT_Z)) {  // the CPU's point z
                mem_w16(blk(0x0C), btn::DDown);  // held: d-pad down
                return;
            }
            s32 quarter = mem_s16(blk(0x52));  // the opponent's ring quarter
            if (quarter >= 0) {
                if (quarter < 2)
                    mem_w16(blk(0x10), btn::DRight);  // d-pad right
                else if (quarter < 4)
                    mem_w16(blk(0x10), btn::DLeft);  // d-pad left
            }
            if (75.0 < (f64)absf(mem_f32(A_AI_SELF_POINT))) {  // the CPU's point x
                u16 dpad = mem_u16(blk(0x10));
                mem_w16(blk(0x0E), btn::CUp);  // pressed: C-up
                mem_w32(blk(0x04), 2);
                mem_w16(blk(0x0C), dpad);
            } else {
                mem_w32(blk(0x04), 1);
                mem_w16(blk(0x0C), (u16)(mem_u16(blk(0x10)) | btn::CDown));  // held: the d-pad + C-down
            }
            return;
        }
        f32 dist = 0.0f;
        bool dist_set = true;
        switch (mem_s16(blk(0x54))) {  // the opponent's ring zone
        case ring_side::Far: dist = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT_Z)); break;
        case ring_side::Right: dist = (f32)(230.0 - (f64)mem_f32(A_AI_SELF_POINT)); break;
        case ring_side::Near: dist = (f32)((f64)mem_f32(A_AI_SELF_POINT_Z) + 230.0); break;
        case ring_side::Left: dist = (f32)((f64)mem_f32(A_AI_SELF_POINT) + 230.0); break;
        default: dist_set = false; break;
        }
        if (mem_s32(blk(0x00)) == ai_mode::LeaveRingThroughRopes && (g_ai_opp->place_action_flags & place_action_flags::InRing)) {  // the opponent in the ring
            dist = 0.0f;
            dist_set = true;
        }
        // ? a zone outside 0-3 leaves f0 unset: the original compares whatever the register held.
        if (!dist_set)
            VP_UNDECOMPILED("ring zone outside 0-3: the original compares a stale f0");
        if ((f64)dist < 180.0) {
            mem_w16(blk(0x0E), btn::CUp);  // pressed: C-up
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
            Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
            s32 dir = dir8_to(&self_point, &opp_point);  // dir8_to
            mem_w16(blk(0x0C), mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir));  // held: that direction's d-pad
            mem_w32(blk(0x04), 2);
        } else {
            mem_w16(blk(0x0C), btn::CDown);  // held: C-down
            mem_w32(blk(0x04), 1);
        }
        return;
    }
    case 1: {
        s32 situation = mem_s32(blk(0x24));  // its own situation
        if (situation == 4) {
            ai_set_mode(ai_mode::StopRun);  // inlined in the original
            return;
        }
        if (situation < 5) {
            if (situation == 2) {
                mem_w16(blk(0x0C), btn::CDown);  // held: C-down
                return;
            }
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (situation != 54) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if ((f64)mem_f32(blk(0x60)) < 160.0) {  // the perceived distance
            s32 opp_situation = mem_s32(blk(0x48));
            if (opp_situation == 11 || opp_situation == 8) {
                if (chance_check(mem_s32(blk(0x20))))
                    mem_w32(blk(0x04), 4);
                else
                    mem_w32(blk(0x04), 5);
            }
        }
        return;
    }
    case 2: {
        mem_w16(blk(0x0E), btn::CUp);  // pressed: C-up
        if (mem_s32(blk(0x00)) == ai_mode::LeaveRaisedPlaceToFloor) {
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));
        } else {
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
            Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
            s32 dir = dir8_to(&self_point, &opp_point);  // dir8_to
            mem_w16(blk(0x0C), mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir));
        }
        s32 situation = mem_s32(blk(0x24));
        if (situation == 1) {
            if (g_ai_opp->place_action_flags & place_action_flags::InRing)
                ai_set_mode(ai_mode::Think);  // the original jumps into the inlined ai_set_mode past its opponent load
            return;
        }
        if (situation == 54) {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        ai_set_mode(ai_mode::Think);
        return;
    }
    case 3: {
        if (mem_s32(blk(0x24)) != 54) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        bool within = (f64)mem_f32(blk(0x60)) < 160.0;
        mem_w16(blk(0x0C), btn::CUp);  // held: C-up (the branch delay slot: set either way)
        if (!within)
            return;
        s32 opp_situation = mem_s32(blk(0x48));
        if (opp_situation == 11 || opp_situation == 8) {
            if (chance_check(mem_s32(blk(0x20))))
                mem_w32(blk(0x04), 4);
            else
                mem_w32(blk(0x04), 5);
        }
        return;
    }
    case 4:
        if (mem_s32(blk(0x24)) != 54) {
            ai_set_mode(ai_mode::Think);
            return;
        }
        if (mem_s32(blk(0x48)) == 11)
            mem_w16(blk(0x0C), btn::L);  // held: L
        if (mem_s32(blk(0x48)) == 8)
            mem_w16(blk(0x0C), btn::R);  // held: R
        return;
    case 5:
        if (mem_s32(blk(0x24)) == 54)
            return;
        ai_set_mode(ai_mode::Think);
        return;
    default:
        return;
    }
}

// N64 0x80116410: AI mode 48: a taunt with the stick (ai_stick_taunt) unless the CPU has meter_flags
// 0x06 or the trait at 0x80175B52 is 2, then straight back to thinking (mode 0).
void ai_mode_48_taunt_unless_special() {
    if (!(g_ai_self->meter_flags & (meter_flags::Special | meter_flags::FinisherMode)) && mem_s8(A_AI_TRAIT_39) != 2)
        ai_stick_taunt();
    ai_set_mode(ai_mode::Think);  // think (inlined in the original)
}

// N64 0x80116498: AI mode 49, a walk toward the opponent.
// - Step 0, standing (situation 1): nothing held, the d-pad toward the opponent (dir8_to from the CPU's
//   point to the opponent's, table 0x80153C90) kept in +0x10 and a timer (+0x18) of
//   rand_pool_next & 0x16.
// - Step 1, standing: the timer counts down (at 0 or below, mode 0). Within 180 (perceived) it resets
//   to mode 0, and again when the opponent's state differs from the one noted (+0x56), but carries
//   on; on the floor (place_action_flags 0x20) against a wall it thinks and stops. Then the kept d-pad is
//   held, replaced by the d-pad of the opponent's ring zone (+0x54, table 0x80153C50) when the
//   where-class has 0x400 and the CPU's zone differs.
// - Not standing: mode 0.
void ai_mode_49_walk_to_opponent() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        if (mem_s32(blk(0x24)) != 1) {
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
            return;
        }
        mem_w16(blk(0x0C), 0);
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
        s32 dir = dir8_to(&self_point, &opp_point);  // dir8_to
        mem_w16(blk(0x10), mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir));  // the d-pad toward the opponent
        s32 roll = rand_pool_next();
        mem_w32(blk(0x18), (u32)(roll & 0x16));  // the timer
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    if (mem_s32(blk(0x24)) != 1) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    s32 timer = mem_s32(blk(0x18)) - 1;
    mem_w32(blk(0x18), (u32)timer);
    if (timer <= 0) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    // ? the two resets below do not return: the code goes on and sets the held input after them.
    if ((f64)mem_f32(blk(0x60)) < 180.0)  // the perceived distance
        ai_set_mode(ai_mode::Think);
    if (mem_s16(blk(0x56)) != g_ai_opp->state)  // the opponent's state when the mode was set
        ai_set_mode(ai_mode::Think);
    if ((g_ai_self->place_action_flags & place_action_flags::OnFloor) && g_ai_self->wall_dirs != 0) {
        ai_set_mode(ai_mode::Think);
        return;
    }
    mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held: the kept d-pad
    if ((mem_u16(blk(0x8A)) & 0x400) && mem_s16(blk(0x42)) != mem_s16(blk(0x54)))
        mem_w16(blk(0x0C), mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(blk(0x54))));  // the opponent zone's d-pad
}

// N64 0x801166E8: AI mode 50.
// - Step 0: C-down held, with the d-pad of the opponent's ring zone (+0x54, table 0x80153C50) when the
//   where-class has 0x400 and the CPU's zone (+0x42) differs; step 1.
// - Step 1: running (situation 2) within 180 (perceived) presses the whole d-pad (0xF00, +0x0E) and
//   goes to mode 132; situation 4 goes to mode 132; running further off waits; anything else thinks.
void ai_mode_50_run() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        mem_w16(blk(0x0C), btn::CDown);  // held: C-down
        if ((mem_u16(blk(0x8A)) & 0x400) && mem_s16(blk(0x42)) != mem_s16(blk(0x54)))
            mem_w16(blk(0x0C), (u16)(mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(blk(0x54))) | btn::CDown));
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    s32 situation = mem_s32(blk(0x24));
    if (situation == 2) {  // running
        if ((f64)mem_f32(blk(0x60)) < 180.0) {
            mem_w16(blk(0x0E), btn::DPad);  // pressed: the whole d-pad
            ai_set_mode(ai_mode::StopRun);  // inlined in the original
        }
        return;
    }
    if (situation == 4) {
        ai_set_mode(ai_mode::StopRun);  // inlined in the original
        return;
    }
    ai_set_mode(ai_mode::Think);  // think (inlined in the original)
}

// N64 0x80116CC4: AI mode 53, a timed A.
// - Step 0: a wait (+0x18) of 0, or against an opponent in state 83 after a skill roll the frames until
//   its grab can connect (anim_player[8] - anim_frame - 1, at least 0).
// - Step 1: once the wait runs out, A held and mode 1 (engage) set, then its step forced to 1.
void ai_mode_53_wait_then_grapple() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        s32 wait = 0;
        if (g_ai_opp->state == state::GrappleAttempt && chance_check(mem_s32(blk(0x20)))) {
            wait = (s32)g_ai_opp->anim_player[8] - g_ai_opp->anim_frame - 1;  // +0x2D0
            wait &= ~wait >> 31;  // not below 0
        }
        mem_w32(blk(0x18), (u32)wait);
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    s32 timer = mem_s32(blk(0x18)) - 1;
    mem_w32(blk(0x18), (u32)timer);
    if (timer > 0)
        return;
    mem_w16(blk(0x0C), btn::A);  // held: A
    ai_set_mode(ai_mode::EngageNearbyOpponent);  // engage (inlined in the original; the mode is the step value, 1)
    mem_w32(blk(0x04), 1);  // and its step 1 at once
}

// N64 0x8011718C: AI mode 56, R held.
// - Step 0: R.
// - Step 1: in situation 14, while the opponent stays in the state noted (+0x56) and its animation has
//   at least 3 frames to go (anim_frame at most anim_player[4] - 3), R stays held; otherwise, or out
//   of situation 14, mode 0.
void ai_mode_56_hold_block() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        mem_w16(blk(0x0C), btn::R);  // held: R
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    if (mem_s32(blk(0x24)) == 14 && mem_s16(blk(0x56)) == g_ai_opp->state) {
        if (!((s32)g_ai_opp->anim_player[4] - 3 < g_ai_opp->anim_frame)) {  // +0x2CC
            mem_w16(blk(0x0C), btn::R);  // held: R
            return;
        }
    }
    ai_set_mode(ai_mode::Think);  // think (inlined in the original)
}

// N64 0x80117D84: mode 62: C-left (flip the downed opponent over) for one frame, then waits while the CPU
// is turning it over (situation 58, state 0x39 FlipDownedOpponentAttacker); anything else ends the mode (Think).
// No Mercy: ai_mode_52_c_left (0x801050D0). The wait is on situation 58 (No Mercy 53); otherwise no
// difference found. (Not paired by the group file; lined up by the code.)
void ai_mode_62_c_left() {
    switch (mem_s32(blk(0x04))) {  // the step
    case 0:
        mem_w16(blk(0x0C), btn::CLeft);  // held: C-left
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 1:
        if (mem_s32(blk(0x24)) != 58)  // its own situation: no longer turning the downed opponent over
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
        return;
    default:
        return;
    }
}

// N64 0x801185F4: mode 65, a long wait: up to 150 frames (timer +0x18) while standing (situation 1),
// the opponent not dazed (16) and still in the state it was in when the mode began (+0x56); then Think.
// No Mercy: ai_mode_55_wait_long (0x801057BC). No difference found beyond the block offsets.
// (Not paired by the group file; lined up by the code and by ai_decide_wait_or_engage.)
void ai_mode_65_wait_long() {
    switch (mem_s32(blk(0x04))) {  // the step
    case 0:
        mem_w32(blk(0x18), 150);  // the mode timer
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 1: {
        if (mem_s32(blk(0x48)) == 16) {  // the opponent's situation: dazed
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
            return;
        }
        if (mem_s32(blk(0x24)) != 1 || mem_s16(blk(0x56)) != g_ai_opp->state) {  // not standing, or the opponent changed state
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
            return;
        }
        s32 timer = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)timer);
        if (timer >= 0)
            return;
        ai_set_mode(ai_mode::Think);  // think (inlined in the original)
        return;
    }
    default:
        return;
    }
}

// N64 0x801186F4: mode 66, on the apron: holds the d-pad away from the opponent (the direction from
// its point to the CPU's) while standing (situation 1) and the opponent dives (situation 26) from the
// corner it is within 380 of; anything else ends the mode (Think).
// No Mercy: ai_mode_56_dodge_dive (0x80105854). (Not paired by the group file.)
// - The dive is situation 26 (No Mercy 25).
// - The corner distances are at block +0x74 (No Mercy +0x6C).
// - The direction is dir8_to and the d-pad table 0x80153C90 (No Mercy dir8_to / dir8_buttons).
// - The distance test is `380 < d` ends (No Mercy `380 >= d` holds: differs only for a NaN).
void ai_mode_66_dodge_dive() {
    switch (mem_s32(blk(0x04))) {  // the step
    case 0: {
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};  // the opponent's point copy
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};  // the CPU's point copy
        s32 dir = dir8_to(&opp_point, &self_point);  // dir8 from the opponent to the CPU
        u16 dpad = mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir);  // the d-pad bits for that direction
        mem_w16(blk(0x10), dpad);  // pending
        mem_w16(blk(0x0C), dpad);  // held
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 1:
        if (mem_s32(blk(0x24)) != 1) {  // its own situation: not standing
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
            return;
        }
        if (380.0 < (f64)mem_f32(blk(0x74) + 4u * (u32)(s32)g_ai_opp->dir)) {  // distance to the opponent's corner
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
            return;
        }
        if (mem_s32(blk(0x48)) == 26) {  // the opponent's situation: diving
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
            return;
        }
        ai_set_mode(ai_mode::Think);  // think (inlined in the original)
        return;
    default:
        return;
    }
}

// N64 0x80118824: modes 67 / 68, toward the opponent's corner while it is perched / diving
// (situation 26).
// - The d-pad toward its corner (0x80153C60 by its dir; 68 also C-down once, then nothing pending),
//   until within 160 of it: standing goes to mode 1, otherwise presses the whole d-pad (0x0F00) and
//   goes to mode 132 (stop the run).
// - The opponent leaving situation 26 ends it the same way, standing to Think.
// - A run rebound (situation 4) goes to 132; mode 68 standing ends at once.
// No Mercy: ai_mode_57_move_to_corner (0x80105934). No difference in the logic found. (Not paired
// by the group file; lined up by ai_decide_wait_or_engage.)
// - The corner situation is 26 (No Mercy 25).
// - The d-pad table is 0x80153C60 (No Mercy 0x8014D228), the corner distances block +0x74 (No Mercy
//   +0x6C).
// - Stopping a run is mode 132 (No Mercy 119).
void ai_mode_67_move_to_corner() {
    switch (mem_s32(blk(0x04))) {  // the step
    case 0:
        if (mem_s32(blk(0x00)) == ai_mode::WalkToPerchedOpponent) {
            u16 dpad = mem_u16(A_CORNER_DPAD + 2u * (u32)(s32)g_ai_opp->dir);  // the d-pad toward the opponent's corner
            mem_w16(blk(0x10), dpad);  // pending
            mem_w16(blk(0x0C), dpad);  // held
        } else {
            u16 dpad = mem_u16(A_CORNER_DPAD + 2u * (u32)(s32)g_ai_opp->dir);
            mem_w16(blk(0x10), 0);  // pending: nothing
            mem_w16(blk(0x0C), (u16)(dpad | btn::CDown));  // held: that way and C-down (run)
        }
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 1: {
        s32 situation = mem_s32(blk(0x24));  // its own situation
        if (situation != 2) {  // not running
            if (situation >= 3) {
                if (situation == 4)  // run rebound
                    ai_set_mode(ai_mode::StopRun);  // stop the run (inlined in the original)
                else
                    ai_set_mode(ai_mode::Think);  // think (inlined in the original)
                return;
            }
            if (situation != 1) {  // not standing
                ai_set_mode(ai_mode::Think);  // think (inlined in the original)
                return;
            }
            if (mem_s32(blk(0x00)) == ai_mode::RunToPerchedOpponent) {
                ai_set_mode(ai_mode::Think);  // think (inlined in the original)
                return;
            }
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
        }
        if (mem_s32(blk(0x48)) != 26) {  // the opponent left the corner
            if (g_ai_self->state == state::Standing) {  // standing
                ai_set_mode(ai_mode::Think);  // think (inlined in the original)
            } else {
                mem_w16(blk(0x0E), btn::DPad);  // pressed: the whole d-pad
                ai_set_mode(ai_mode::StopRun);  // stop the run (inlined in the original)
            }
            return;
        }
        if ((f64)mem_f32(blk(0x74) + 4u * (u32)(s32)g_ai_opp->dir) < 160.0) {  // distance to its corner
            if (g_ai_self->state == state::Standing) {  // standing
                ai_set_mode(ai_mode::EngageNearbyOpponent);  // engage (inlined in the original)
            } else {
                mem_w16(blk(0x0E), btn::DPad);  // pressed: the whole d-pad
                ai_set_mode(ai_mode::StopRun);  // stop the run (inlined in the original)
            }
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x8011AD50: mode 81: holds d-pad down while the CPU's z (its point copy) is 330 or more; the
// mode ends (Think) once z is below 330, and d-pad down is still held that frame.
// No Mercy: ai_mode_71_walk_down (0x8010761C). No difference found. (Not paired by the group file.)
void ai_mode_81_walk_down() {
    if ((f64)mem_f32(A_AI_SELF_POINT_Z) < 330.0)  // the CPU's point copy, z
        ai_set_mode(ai_mode::Think);  // think (inlined in the original)
    mem_w16(blk(0x0C), btn::DDown);  // held: d-pad down
}

// N64 0x8011AFBC: modes 83-86, at a downed opponent.
// - 83 / 85 press C-left when the opponent is face down (pose_flags 0x01), 84 / 86 when face up, then
//   wait it out (situation 58, then 52 / 58 until standing).
// - Otherwise (or after) the opponent still on the mat (place_action_flags 0x200): 83 / 84 go on, 85 / 86 first
//   get it sitting (place_action_flags 0x400) through mode 23 (the pick-up, coming back to this mode).
// - Then B, waited out through situation 9.
// No Mercy: ai_mode_73_c_left_at_downed_opponent (0x80107854). No difference in the logic found.
// - The on-the-mat and sitting tests are place_action_flags 0x200 / 0x400 (No Mercy action_flags 0x08 / 0x10).
// - The waits are situations 58, 52 (No Mercy 53, 47).
// - The return mode is block +0x8E (No Mercy +0x86).
void ai_mode_83_c_left_at_downed_opponent() {
    switch (mem_s32(blk(0x04))) {  // the step (jump table 0x80156970, steps 0-5)
    case 0: {
        s32 mode = mem_s32(blk(0x00));
        mem_w16(blk(0x8E), ai_mode::Think);  // the return mode
        bool c_left;
        if (mode == ai_mode::CLeftAtDownedOpponentVariant1 || mode == ai_mode::CLeftAtDownedOpponentVariant3)
            c_left = (g_ai_opp->pose_flags & pose_flags::FaceDown) != 0;  // face down
        else if (mode == ai_mode::CLeftAtDownedOpponentVariant2 || mode == ai_mode::CLeftAtDownedOpponentVariant4)
            c_left = !(g_ai_opp->pose_flags & pose_flags::FaceDown);  // face up
        else
            return;
        if (c_left) {
            mem_w16(blk(0x0C), btn::CLeft);  // held: C-left
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        } else {
            mem_w32(blk(0x04), 3);
        }
        return;
    }
    case 1:
        if (mem_s32(blk(0x24)) == 58)  // its own situation: turning the opponent over
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
        return;
    case 2: {
        s32 situation = mem_s32(blk(0x24));  // its own situation
        if (situation == 52 || situation == 58)
            return;
        if (situation == 1)  // standing
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
        return;
    }
    case 3: {
        u16 opp_flags = g_ai_opp->place_action_flags;
        if (!(opp_flags & place_action_flags::Down)) {  // the opponent no longer on the mat
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
            return;
        }
        s32 mode = mem_s32(blk(0x00));
        if (mode < ai_mode::CLeftAtDownedOpponentVariant1)
            return;
        if (mode < ai_mode::CLeftAtDownedOpponentVariant3) {  // 83, 84
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        if (mode >= ai_mode::CLeftOrStrikeAtDownedOpponentVariant1)
            return;
        if (opp_flags & place_action_flags::Sitting) {  // 85, 86: sitting
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        // ai_set_mode(23) inlined, with the return mode stored after the mode word.
        mem_w16(blk(0x8E), (u16)mode);  // come back to this mode
        ai_set_mode(ai_mode::PickUpDownedOpponent);  // the pick-up
        return;
    }
    case 4:
        if (!(g_ai_opp->place_action_flags & place_action_flags::Down)) {  // the opponent no longer on the mat
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
            return;
        }
        mem_w16(blk(0x0C), btn::B);  // held: B
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 5:
        if (mem_s32(blk(0x24)) != 9)  // its own situation: the ground strike over
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
        return;
    default:
        return;
    }
}

// N64 0x8011B278: modes 87-91, at a downed opponent.
// - 88 / 90 C-left when face down, 89 / 91 when face up (90 / 91 first get it sitting through mode 23),
//   as ai_mode_83_c_left_at_downed_opponent.
// - 87 only the run: a direction away from the opponent (turned a quarter, at even odds either way,
//   when the CPU is past 150 from the ring centre and that direction is within 768 of the centre's),
//   walked while standing until past the reach to the lying body (+0x84) + 20 (being against a wall ends it), then
//   C-down, and B in reach while running; a rebound (situation 4) goes to mode 132.
// - The opponent must stay down (situation 15) through the walk.
// No Mercy: ai_mode_77_c_left_or_strike_at_downed_opponent (0x80107A64). No other difference found.
// - The distance from the centre is line_xz(centre, own point) and the centre's direction
//   dir8_to(centre, own point) (No Mercy vec2_len and angle_dir8(vec_xz_angle)).
// - The angle table is 0x80153C70 (No Mercy 0x8014D238), the d-pad table 0x80153C90.
// - The walk test is `body + 20 < dist` goes on (No Mercy `dist <= body + 20` walks: differs only for
//   a NaN).
// - place_action_flags 0x200 / 0x400 (No Mercy action_flags 0x08 / 0x10); situations 58, 52 (No Mercy 53, 47).
// - Stopping a run is mode 132 (No Mercy 119).
void ai_mode_87_c_left_or_strike_at_downed_opponent() {
    switch (mem_s32(blk(0x04))) {  // the step (jump table 0x80156988, steps 0-7)
    case 0: {
        s32 mode = mem_s32(blk(0x00));
        mem_w16(blk(0x8E), ai_mode::Think);  // the return mode
        bool c_left;
        switch (mode) {  // jump table 0x801569A8 on mode - 87
        case ai_mode::CLeftOrStrikeAtDownedOpponentVariant1:
            mem_w32(blk(0x04), 4);  // straight to the run
            return;
        case ai_mode::CLeftOrStrikeAtDownedOpponentVariant2: case ai_mode::CLeftOrStrikeAtDownedOpponentVariant4:
            c_left = (g_ai_opp->pose_flags & pose_flags::FaceDown) != 0;  // face down
            break;
        case ai_mode::CLeftOrStrikeAtDownedOpponentVariant3: case ai_mode::CLeftOrStrikeAtDownedOpponentVariant5:
            c_left = !(g_ai_opp->pose_flags & pose_flags::FaceDown);  // face up
            break;
        default:
            return;
        }
        if (c_left) {
            mem_w16(blk(0x0C), btn::CLeft);  // held: C-left
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        } else {
            mem_w32(blk(0x04), 3);
        }
        return;
    }
    case 1:
        if (mem_s32(blk(0x24)) == 58)  // its own situation: turning the opponent over
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
        return;
    case 2: {
        s32 situation = mem_s32(blk(0x24));  // its own situation
        if (situation == 52 || situation == 58)
            return;
        if (situation == 1)  // standing
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
        return;
    }
    case 3: {
        u16 opp_flags = g_ai_opp->place_action_flags;
        if (!(opp_flags & place_action_flags::Down)) {  // the opponent no longer on the mat
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
            return;
        }
        s32 mode = mem_s32(blk(0x00));
        if (mode < ai_mode::CLeftOrStrikeAtDownedOpponentVariant2)
            return;
        if (mode < ai_mode::CLeftOrStrikeAtDownedOpponentVariant4) {  // 88, 89
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        if (mode >= ai_mode::ApproachDownedOpponentAndActVariant1)
            return;
        if (opp_flags & place_action_flags::Sitting) {  // 90, 91: sitting
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        // ai_set_mode(23) inlined, with the return mode stored after the mode word.
        mem_w16(blk(0x8E), (u16)mode);  // come back to this mode
        ai_set_mode(ai_mode::PickUpDownedOpponent);  // the pick-up
        return;
    }
    case 4: {
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};  // the opponent's point copy
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};  // the CPU's point copy
        // The ring centre: x and z are zeroed on the stack; y is an unset stack word, which neither
        // callee reads.
        Vec3 centre = {0.0f, 0.0f, 0.0f};
        s32 dir = dir8_to(&opp_point, &self_point);  // dir8 from the opponent to the CPU
        f32 centre_dist = line_xz(&centre, &self_point, nullptr);  // the CPU's distance from the centre
        if (150.0 < (f64)centre_dist) {
            s32 centre_dir = dir8_to(&centre, &self_point);  // dir8 from the centre to the CPU
            if (abs_i(angle_diff(mem_s32(A_DIR8_ANGLES + 4u * (u32)centre_dir), mem_s32(A_DIR8_ANGLES + 4u * (u32)dir))) < 768)
                dir = (dir + (chance_check(500) ? 2 : -2)) & 7;  // a quarter turn off the way out
        }
        mem_w16(blk(0x10), mem_u16(A_DIR8_BUTTONS + 2u * (u32)dir));  // pending: the d-pad for that direction
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 5:
        if (g_ai_self->state != state::Standing) {  // not standing
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
        } else if ((f64)mem_f32(blk(0x84)) + 20.0 < (f64)mem_f32(blk(0x68))) {  // past the reach + 20
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        } else if (g_ai_self->wall_dirs != 0) {
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
        } else {
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
        }
        if (mem_s32(blk(0x48)) != 15)  // the opponent's situation: no longer down
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
        return;
    case 6:
        mem_w16(blk(0x0C), btn::CDown);  // held: C-down (run)
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 7: {
        s32 situation = mem_s32(blk(0x24));  // its own situation
        if (situation == 4) {  // run rebound
            ai_set_mode(ai_mode::StopRun);  // stop the run (inlined in the original)
        } else if (situation < 5) {
            if (situation == 2) {  // running
                if (mem_f32(blk(0x68)) < mem_f32(blk(0x84))) {  // in reach of its body
                    mem_w16(blk(0x0E), btn::B);  // pressed: B
                    mem_w16(blk(0x0C), btn::B);  // held: B
                }
            } else {
                ai_set_mode(ai_mode::Think);  // think (inlined in the original)
            }
        } else if (situation != 10) {
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x8011BE14: modes 97 / 98, the CPU and its opponent in the same ring zone: 97 on the apron, 98 set
// on the raised place (? step 2 still asks for the apron, so 98 seems to think there without its A).
// - Mode 98 first holds d-pad right / left (quarter 0 / 3; other quarters end the mode) until it
//   is against the edge on that side.
// - Walks until within 30 of the opponent along the side's axis (97: x on zones 0 / 2, z on 1 / 3;
//   98: always z).
// - Then, the opponent not busy (place_action_flags 0x01), not in situation 53, and the CPU on the apron
//   (place_action_flags 0x10), A with the d-pad toward the opponent's zone side (97) or d-pad right / left by the
//   opponent's quarter 0 / 3 (98).
// - Waits out situation 27.
// No Mercy: ai_mode_87_walk_to_opponent_zone_axis (0x8010838C), not hit_candidates as the group's
// call-graph pairing says.
// - Mode 98 is new (its z axis, its step 0 and its d-pad in step 2).
// - A zone outside 0-3 is not ended here (No Mercy ends it, see the // ? below).
// - The tests are place_action_flags 0x01 / 0x10 (No Mercy action_flags 0x01 / location 0x02), situations 53 / 27
//   (No Mercy 48 / 26).
// - The zone d-pad table is 0x80153C50 (No Mercy 0x8014D218).
void ai_mode_97_walk_to_opponent_zone_axis() {
    s32 zone = mem_s16(blk(0x42));  // its own ring zone
    if (zone != mem_s16(blk(0x54))) {  // not the opponent's
        ai_set_mode(ai_mode::Think);  // think (inlined in the original)
        return;
    }
    s32 mode = mem_s32(blk(0x00));
    f32 own_axis, opp_axis;  // the axis coordinate of the CPU's and the opponent's point copies (f22 / f20)
    if (mode == ai_mode::WalkToOpponentZAxis || zone == ring_side::Right || zone == ring_side::Left) {
        own_axis = mem_f32(A_AI_SELF_POINT_Z);
        opp_axis = mem_f32(A_AI_OPP_POINT_Z);
    } else if (zone == ring_side::Far || zone == ring_side::Near) {
        own_axis = mem_f32(A_AI_SELF_POINT);
        opp_axis = mem_f32(A_AI_OPP_POINT);
    } else {
        // ? the asm leaves f22 / f20 holding the caller's values; the zone comes from ring_zone_of
        // (0-3), so this is not reached.
        VP_UNDECOMPILED("zone out of 0-3: the axis values are the caller's f22 / f20");
    }
    f32 axis_dist = absf(own_axis - opp_axis);
    switch (mem_s32(blk(0x04))) {  // the step
    case 0: {
        if (mode != ai_mode::WalkToOpponentZAxis) {
            mem_w32(blk(0x04), 1);
            return;
        }
        s32 quarter = mem_s16(blk(0x52));  // the opponent's ring quarter
        u16 dpad;
        if (quarter == 0) {
            dpad = btn::DRight;  // d-pad right
        } else if (quarter == 3) {
            dpad = btn::DLeft;  // d-pad left
        } else {
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
            return;
        }
        mem_w16(blk(0x0C), dpad);  // held
        // ? a u16 read at +0xA4: the upper half of the s32 wall_dirs.
        if ((u16)((u32)g_ai_self->wall_dirs >> 16) & mem_u16(blk(0x0C)))
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 1:
        if (g_ai_self->state != state::Standing) {  // not standing
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
            return;
        }
        if ((f64)axis_dist < 30.0) {
            mem_w32(blk(0x04), 2);
            return;
        }
        if (mode == ai_mode::WalkToOpponentZAxis) {
            mem_w16(blk(0x0C), opp_axis < own_axis ? btn::DDown : btn::DUp);  // held: d-pad down / up
            return;
        }
        switch (zone) {
        case ring_side::Right: case ring_side::Left:
            mem_w16(blk(0x0C), opp_axis < own_axis ? btn::DDown : btn::DUp);  // held: d-pad down / up
            return;
        case ring_side::Far: case ring_side::Near:
            mem_w16(blk(0x0C), opp_axis < own_axis ? btn::DLeft : btn::DRight);  // held: d-pad left / right
            return;
        default:
            return;
        }
    case 2: {
        if (g_ai_opp->place_action_flags & place_action_flags::Busy)
            return;
        if (mem_s32(blk(0x48)) == 53) {  // the opponent's situation
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
            return;
        }
        if (!(g_ai_self->place_action_flags & place_action_flags::OnApron)) {  // not on the apron
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
            return;
        }
        mem_w16(blk(0x0E), btn::A);  // pressed: A
        u16 dpad;
        if (mode == ai_mode::WalkToOpponentZAxis) {
            s32 quarter = mem_s16(blk(0x52));  // the opponent's ring quarter
            if (quarter == 0) {
                dpad = btn::DRight;  // d-pad right
            } else if (quarter == 3) {
                dpad = btn::DLeft;  // d-pad left
            } else {
                ai_set_mode(ai_mode::Think);  // think (inlined in the original)
                return;
            }
        } else {
            dpad = mem_u16(A_SIDE_DPAD + 2u * (u32)(s32)mem_s16(blk(0x54)));  // the d-pad toward the opponent's zone side
        }
        mem_w16(blk(0x0C), dpad);  // held
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 3:
        if (mem_s32(blk(0x24)) != 27)  // its own situation: the leap over
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
        return;
    default:
        return;
    }
}

// N64 0x8011C1F8: mode 99, a running attack.
// - C-down (not with 0x800B5D14 at 4 in zone 0).
// - Running (situation 2), within the list block's reach (+0x60 of the block at AI +0x94) of the
//   perceived distance, A (at an opponent in situation 53 the whole d-pad instead).
// - Ends with situation 27 over.
// No Mercy: ai_mode_88_run_attack (0x801085D8). (Not paired by the group file; lined up by
// ai_decide_apron_jump.)
// - New: step 0 ends the mode (Think) when the byte at 0x800B5D14 is 4 and the CPU's zone (+0x42) is 0.
// - The situations are 53 / 27 (No Mercy 48 / 26).
// - The list block pointer is AI +0x94 (No Mercy +0x8C).
void ai_mode_99_run_attack() {
    switch (mem_s32(blk(0x04))) {  // the step
    case 0:
        // ? 0x800B5D14: a byte global (also tested against 4 in the dive code), not known.
        if (mem_u8(A_ARENA_KIND_B5D14) == arena_kind::RaisedPlaceAtFar && mem_s16(blk(0x42)) == ring_side::Far) {
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
            return;
        }
        mem_w16(blk(0x0C), btn::CDown);  // held: C-down (run)
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 1:
        if (mem_s32(blk(0x24)) != 2) {  // its own situation: not running
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
            return;
        }
        if (mem_f32(blk(0x60)) < mem_f32(mem_u32(blk(0x94)) + 0x60)) {  // perceived distance within the reach
            if (mem_s32(blk(0x48)) == 53) {  // the opponent's situation
                mem_w16(blk(0x0E), btn::DPad);  // pressed: the whole d-pad
                return;
            }
            mem_w16(blk(0x0E), btn::A);  // pressed: A
            mem_w16(blk(0x0C), btn::A);  // held: A
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        }
        return;
    case 2:
        if (mem_s32(blk(0x24)) != 27)  // its own situation: the running move over
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
        return;
    default:
        return;
    }
}

// N64 0x8011CD84: mode 103, a downed opponent (situation 15): runs (C-down) toward the corner of its
// quarter.
// - Standing within 60 of that corner goes on.
// - Then (standing, the opponent still down) holds the way there and presses A once against the
//   ropes on a side of it. Situation 28 (the apron move) is the next step's landing.
// - Under rule 0x10000 an opponent in state 49 (0x31, the TKO check) ends it.
// No Mercy: ai_mode_92_go_to_corner (0x80108E28). Not paired by the group file; lined up by
// ai_try_ground_move.
// - New: the rule 0x10000 / opponent state 49 end in step 2.
// - The corner is an x / z pair at 0x80153BF0 + 8 x quarter, y unset (No Mercy a Vec3 at 0x8014D1A8
//   + 12 x quarter); the distance is line_xz (No Mercy dist_to).
// - The d-pad table is 0x80153C60 (No Mercy 0x8014D228).
// - The situations are 47 / 28 (No Mercy 42 / 27); stopping the run is mode 132 (No Mercy 119).
// - Step 2 checks its own situation before the opponent's (same result).
void ai_mode_103_go_to_corner() {
    s32 quarter = mem_s16(blk(0x52));  // the opponent's ring quarter
    switch (mem_s32(blk(0x04))) {  // the step
    case 0: {
        u16 dpad = (u16)(mem_u16(A_CORNER_DPAD + 2u * (u32)quarter) | btn::CDown);  // the d-pad toward its corner, C-down
        mem_w16(blk(0x10), dpad);  // pending
        mem_w16(blk(0x0C), dpad);  // held
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 1: {
        if (mem_s32(blk(0x48)) != 15) {  // the opponent's situation: no longer down
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
            return;
        }
        s32 situation = mem_s32(blk(0x24));  // its own situation
        if (situation == 2)  // running
            return;
        if (situation == 1) {  // standing
            // The quarter's corner; y is an unset stack word, which line_xz does not read.
            Vec3 corner = {mem_f32(A_RING_CORNERS + 8u * (u32)quarter), 0.0f, mem_f32(A_RING_CORNERS_Z + 8u * (u32)quarter)};
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};  // the CPU's point copy
            if ((f64)line_xz(&corner, &self_point, nullptr) < 60.0)
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            else
                mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
            return;
        }
        if (situation == 4) {  // run rebound
            ai_set_mode(ai_mode::StopRun);  // stop the run (inlined in the original)
            return;
        }
        if (situation == 47) {  // leapfrog / run dodge
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
            return;
        }
        ai_set_mode(ai_mode::Think);  // think (inlined in the original)
        return;
    }
    case 2: {
        s32 situation = mem_s32(blk(0x24));  // its own situation
        if (situation == 28) {  // the apron move
            mem_w32(blk(0x04), 3);
            return;
        }
        if (situation != 1) {  // not standing
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
            return;
        }
        if (mem_s32(blk(0x48)) != 15) {  // the opponent no longer down
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
            return;
        }
        if ((g_match_rules & match_rules::PointRule) && g_ai_opp->state == state::TechnicalKnockoutStagger) {  // the opponent in the TKO check (0x31)
            ai_set_mode(ai_mode::Think);  // think (inlined in the original)
            return;
        }
        mem_w16(blk(0x0C), mem_u16(A_CORNER_DPAD + 2u * (u32)quarter));  // held: the way to the corner
        if ((u32)g_ai_self->wall_dirs & (u32)mem_u16(A_CORNER_DPAD + 2u * (u32)quarter))
            mem_w16(blk(0x0E), btn::A);  // pressed: A
        return;
    }
    default:
        return;
    }
}

// N64 0x8011D064: AI mode 104.
// - Step 0: with meter_flags 0x04 pushes the stick up (AI block +0x13 = 80) and goes on to step 1, else
//   thinks.
// - Step 1: in its own situation 1 with meter_flags 0x08 and the opponent within 130 (perceived distance)
//   goes to mode 2; situation 48 waits; anything else thinks.
void ai_mode_104_finisher_taunt_then_grapple() {
    switch (mem_s32(blk(0x04))) {  // the step
    case 0:
        if (g_ai_self->meter_flags & meter_flags::FinisherMode) {
            mem_w8(blk(0x13), 80);  // stick y: up
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
        return;
    case 1: {
        s32 situation = mem_s32(blk(0x24));  // its own situation
        if (situation == 1) {
            if ((g_ai_self->meter_flags & meter_flags::FinisherTauntBoost) && (f64)mem_f32(blk(0x60)) < 130.0) {  // perceived distance
                ai_set_mode(ai_mode::GrappleApproach);  // inlined in the asm
                return;
            }
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
            return;
        }
        if (situation == 48)
            return;
        ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
        return;
    }
    default:
        return;
    }
}

// N64 0x8011D1B8: AI mode 105, a detour that comes back to the mode noted in AI block +0x8E.
// - Step 0: holds L (0x20).
// - Step 1: its own situation 22 goes on to step 2, anything else clears the return mode and thinks.
// - Step 2: waits through situation 22, then sets the return mode (step 1 of it when that mode is 2).
void ai_mode_105_corner_set_up() {
    s32 step = mem_s32(blk(0x04));
    switch (step) {
    case 0:
        mem_w16(blk(0x0C), btn::L);  // held: L
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 1:
        if (mem_s32(blk(0x24)) == 22) {  // its own situation
            mem_w32(blk(0x04), 2);
            return;
        }
        mem_w16(blk(0x8E), ai_mode::Think);  // the return mode
        ai_set_mode(ai_mode::Think);         // think (inlined in the asm)
        return;
    case 2:
        if (mem_s32(blk(0x24)) == 22)
            return;
        ai_set_mode(mem_s16(blk(0x8E)));  // the return mode (inlined in the asm)
        if (mem_s16(blk(0x8E)) == ai_mode::GrappleApproach)      // return mode 2: resume it at step 1 (the asm compares with the step, 2)
            mem_w32(blk(0x04), 1);
        return;
    default:
        return;
    }
}

// N64 0x8011D9B0: AI mode 111, a detour that comes back to the mode noted in AI block +0x8E (modes 4 /
// 5 set it).
// - Step 0: walks at the opponent (the d-pad toward its point from 0x80153C90) and moves on to step 1
//   within 90; thinks when the opponent's state is no longer the one noted at +0x56 (the d-pad is
//   written all the same).
// - Step 1: holds L (0x20).
// - Step 2: its own situation 56 goes on to step 3, anything else clears the return mode and thinks.
// - Step 3: waits through situation 56, then sets the return mode, at step 1 for mode 2 and step 4 for
//   modes 4 / 5.
void ai_mode_111_spin_dazed_opponent() {
    switch (mem_s32(blk(0x04))) {
    case 0: {
        if ((f64)mem_f32(blk(0x68)) < 90.0)  // the distance to the opponent
            mem_w32(blk(0x04), 1);
        if (mem_s16(blk(0x56)) != g_ai_opp->state)  // the opponent's state when the mode was set
            ai_set_mode(ai_mode::Think);                          // think (inlined in the asm)
        // The CPU's and the opponent's point_120 copies (No Mercy A_AI_SELF_POINT / A_AI_OPP_POINT).
        Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
        Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
        s32 direction = dir8_to(&self_point, &opp_point);  // dir8_to
        mem_w16(blk(0x0C), mem_u16(A_DIR8_BUTTONS + 2u * (u32)direction));  // held: that direction's d-pad bits
        return;
    }
    case 1:
        mem_w16(blk(0x0C), btn::L);  // held: L
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 2:
        if (mem_s32(blk(0x24)) == 56) {  // its own situation
            mem_w32(blk(0x04), 3);
            return;
        }
        mem_w16(blk(0x8E), ai_mode::Think);  // the return mode
        ai_set_mode(ai_mode::Think);         // think (inlined in the asm)
        return;
    case 3: {
        if (mem_s32(blk(0x24)) == 56)
            return;
        ai_set_mode(mem_s16(blk(0x8E)));  // the return mode (inlined in the asm)
        s16 return_mode = mem_s16(blk(0x8E));
        if (return_mode == ai_mode::GrappleApproach) {
            mem_w32(blk(0x04), 1);
            return;
        }
        // the asm tests return_mode >= 2, < 6, >= 4
        if (return_mode == ai_mode::LineUpAndRunIn || return_mode == ai_mode::LineUpAndRunInAlternate)
            mem_w32(blk(0x04), 4);
        return;
    }
    default:
        return;
    }
}

// N64 0x8011E540: AI mode 116, the attacker's side of the strikes on a downed opponent.
// - Step 0: a timer (AI block +0x18) of 3-6 frames (rand_pool_next & 3, + 3).
// - Step 1: waits through its own situation 39 (getting on); in situation 40 counts the timer down, and
//   once it is below 0 (it is not reset, so from then on every frame) while its state waits at step 2:
//   - A by the chance ai_ground_strikes_a_chance gives (from the opponent),
//   - else by the chance ai_ground_strikes_taunt_chance gives (falls with the opponent's health, AI
//     block +0x4C) the stick for a taunt while mounting (ai_stick_taunt),
//   - else B with a d-pad direction picked from the table at 0x80153040.
// - Any other situation: think.
void ai_mode_116_ground_strikes() {
    switch (mem_s32(blk(0x04))) {
    case 0: {
        s32 roll = rand_pool_next();
        mem_w32(blk(0x18), (u32)((roll & 3) + 3));  // the mode's own timer
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 1: {
        s32 own = mem_s32(blk(0x24));  // its own situation
        if (own == 39)
            return;
        if (own != 40) {
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
            return;
        }
        s32 timer = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)timer);
        if (timer >= 0)
            return;
        if (g_ai_self->state_step != 2)
            return;
        if (chance_check(ai_ground_strikes_a_chance())) {
            mem_w16(blk(0x0E), btn::A);  // pressed: A
            return;
        }
        if (chance_check(ai_ground_strikes_taunt_chance())) {
            ai_stick_taunt();
            return;
        }
        mem_w16(blk(0x0E), btn::B);                  // pressed: B
        mem_w16(blk(0x0C), ai_pick_dpad(A_AI_GUARD_DPAD_LIST));  // held: a d-pad direction (inlined in the asm)
        return;
    }
    default:
        return;
    }
}

// N64 0x8011E6DC: a per-mille chance from the table 0x80153380 (s16) by the opponent's
// strikes_defender_guard_count value (capped at 3), x 1.5 when the block's +0x90 record has bit 0x8000 in its word
// +0x1FDC (opponent at pose_flags 0x01) / +0x1F9C (otherwise) or the CPU's finisher (0x80175130) is 254
// / 252.
s32 ai_ground_strikes_a_chance() {
    s32 guard_count = strikes_defender_guard_count(g_ai_opp->slot);
    if (!(guard_count < 4))
        guard_count = 3;
    f32 factor = 1.0f;
    if (g_ai_opp->pose_flags & pose_flags::FaceDown) {
        if ((mem_u32(mem_u32(blk(0x90)) + 8156) & 0x8000) ||
            mem_u32(A_AI_FINISHER + 4u * (u32)(s32)g_ai_self->slot) == 254)  // the slot's finisher
            factor = 1.5f;
    } else {
        if ((mem_u32(mem_u32(blk(0x90)) + 8092) & 0x8000) ||
            mem_u32(A_AI_FINISHER + 4u * (u32)(s32)g_ai_self->slot) == 252)  // the slot's finisher
            factor = 1.5f;
    }
    return (s32)((f32)mem_s16(0x80153380 + 2u * (u32)guard_count) * factor);
}

// N64 0x8011E7E4: a per-mille chance from the perceived health of the opponent (block +0x4C, capped
// at 250): (250 - it) / 25 x the factor of the CPU's trait 0x80175B52 (f32 table 0x80153388), x 10.
s32 ai_ground_strikes_taunt_chance() {
    s32 health = mem_s16(blk(0x4C));
    if (!(health < 251))
        health = 250;
    s32 steps = (250 - health) / 25;
    f32 factor = mem_f32(0x80153388 + 4u * (u32)(s32)mem_s8(A_AI_TRAIT_39));
    s32 scaled = (s32)((f32)steps * factor);
    return scaled * 10;
}

// N64 0x8011E9A8: AI mode 117, the defender's side of the strikes on a downed opponent.
// - Waits through its own situation 41.
// - In situation 42, while the attacker is at step 4 of its state:
//   - against a blow with the attacker's state_flags 0x200 (the mounting taunt), by the skill chance
//     (AI block +0x20) a 2-frame timer then the stick up (+0x13 = 80) every frame while that lasts
//     (step 1), else step 2, which waits for it to end;
//   - against any other blow a d-pad direction picked each frame from the table at 0x80153040 (the
//     guard).
// - Back at step 0 once the attacker leaves step 4 or the bit clears.
// - Out of situation 42 (41 at step 0): think.
void ai_mode_117_ground_strikes_defend() {
    switch (mem_s32(blk(0x04))) {
    case 0: {
        s32 own = mem_s32(blk(0x24));  // its own situation
        if (own == 41)
            return;
        if (own != 42) {
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
            return;
        }
        Wrestler *o = g_ai_opp;
        if (o->state_step != 4)
            return;
        if (o->state_flags & 0x200) {
            if (chance_check(mem_s32(blk(0x20)))) {  // skill
                mem_w32(blk(0x18), 2);  // the mode's own timer
                mem_w32(blk(0x04), 1);
            } else {
                mem_w32(blk(0x04), 2);
            }
            return;
        }
        mem_w16(blk(0x0C), ai_pick_dpad(A_AI_GUARD_DPAD_LIST));  // held: a d-pad direction (inlined in the asm)
        return;
    }
    case 1: {
        if (mem_s32(blk(0x24)) != 42) {
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
            return;
        }
        s32 timer = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)timer);
        if (timer >= 0)
            return;
        Wrestler *o = g_ai_opp;
        if (o->state_step == 4 && (o->state_flags & 0x200)) {
            mem_w8(blk(0x13), 80);  // stick y: up
            return;
        }
        mem_w32(blk(0x04), 0);
        return;
    }
    case 2: {
        if (mem_s32(blk(0x24)) != 42) {
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
            return;
        }
        Wrestler *o = g_ai_opp;
        if (o->state_step != 4) {
            mem_w32(blk(0x04), 0);
            return;
        }
        if (!(o->state_flags & 0x200))
            mem_w32(blk(0x04), 0);
        return;
    }
    default:
        return;
    }
}

// N64 0x8011F4A0: AI modes 124 / 125: in a lock-up (its own situation 13) with grapple_flags 0x80, holds
// and presses L (0x20, mode 124) or C-up (0x08, any other mode); otherwise thinks.
void ai_mode_124_lockup_rear_hold() {
    if (mem_s32(blk(0x24)) == 13 && (g_ai_self->grapple_flags & grapple_flags::Rear)) {
        u16 button = mem_s32(blk(0x00)) == ai_mode::LockupRearHold ? btn::L : btn::CUp;  // L / C-up
        mem_w16(blk(0x0E), button);  // pressed
        mem_w16(blk(0x0C), button);  // held
        return;
    }
    ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
}

// N64 0x8011F538: AI mode 126.
// - Step 0: thinks with SPECIAL (meter_flags 0x02) or the trait byte 0x80175B52 == 2, or unless the slot's
//   animation for move 232 (0x80090880 + 1096 x slot) is of one of twelve styles (the s16 table at
//   0x8016D0B0, + 8278: 12776-12778, 12780, 12926, 12929, 12930, 12932, 12933, 13086-13088).
//   Else presses C-down (4) and holds C-down with the d-pad from 0x80153C68 for the opponent's ring
//   quarter (AI block +0x52) when the CPU is more than 100 from the corner opposite it (+0x74 by
//   quarter ^ 2), else for quarter ^ 1; step 1.
// - Step 1, by its own situation: 4 goes to mode 132, 2 pushes the stick up (+0x13 = 80), 48 waits,
//   anything else thinks.
void ai_mode_126_special_move() {
    switch (mem_s32(blk(0x04))) {
    case 0: {
        Wrestler *cpu = g_ai_self;
        if ((cpu->meter_flags & meter_flags::Special) || mem_s8(A_AI_TRAIT_39) == 2) {  // SPECIAL; a trait byte
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
            return;
        }
        // The slot's animation for move 232 (the per-slot table at 0x800906B0, entry 232), then its
        // style in the s16 table at 0x8016D0B0; the asm adds 8278 before comparing.
        s16 anim = mem_s16(0x80090880 + 1096u * (u32)(s32)cpu->slot);
        s32 style = mem_s16(A_STYLE_ANIMS + 2u * (u32)(s32)anim) + 8278;
        switch (style) {
        case 12776: case 12777: case 12778: case 12780:
        case 12926: case 12929: case 12930: case 12932: case 12933:
        case 13086: case 13087: case 13088:
            break;
        default:
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
            return;
        }
        u16 quarter = mem_u16(blk(0x52));  // the opponent's ring quarter
        mem_w16(blk(0x0E), btn::CDown);       // pressed: C-down
        // the distance to the opposite corner
        f32 corner_dist = mem_f32(blk(0x74) + 4u * (u32)(s32)(s16)(quarter ^ 2));
        s32 dpad_quarter = (100.0 < (f64)corner_dist) ? (s32)(s16)quarter : (s32)(s16)(quarter ^ 1);
        // held: that d-pad + C-down
        mem_w16(blk(0x0C), (u16)(mem_u16(A_CORNER_IN_DPAD + 2u * (u32)dpad_quarter) | btn::CDown));
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 1: {
        s32 own = mem_s32(blk(0x24));  // its own situation
        if (own == 4) {
            ai_set_mode(ai_mode::StopRun);  // inlined in the asm
            return;
        }
        if (own == 2) {
            mem_w8(blk(0x13), 80);  // stick y: up
            return;
        }
        if (own == 48)
            return;
        ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
        return;
    }
    default:
        return;
    }
}

// N64 0x8011FB20: AI mode 128.
// - Step 0: needs the opponent in situation 46 (AI block +0x48), else thinks; a timer (+0x18) of the
//   opponent's anim_frames_left - 6 - the s16 at +4 of the slot's list block (+0x94).
// - Step 1: until the timer runs out, beyond 130 the d-pad toward the opponent (0x80153C90); then holds
//   B and goes on to step 2.
// - Step 2: its own situation 8, holding B while in state 34; any other situation thinks.
void ai_mode_128_timed_follow_up_strike() {
    switch (mem_s32(blk(0x04))) {
    case 0: {
        if (mem_s32(blk(0x48)) != 46) {  // the opponent's situation
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
            return;
        }
        s32 frames_left = g_ai_opp->anim_frames_left;
        mem_w32(blk(0x18), (u32)frames_left);  // the mode's own timer (written twice by the original)
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        mem_w32(blk(0x18), (u32)(frames_left - 6 - mem_s16(mem_u32(blk(0x94)) + 4)));  // +0x94: the slot's list block
        return;
    }
    case 1: {
        s32 timer = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)timer);
        if (timer < 0) {
            mem_w16(blk(0x0C), btn::B);  // held: B
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        if (130.0 < (f64)mem_f32(blk(0x68))) {  // the distance to the opponent
            // The CPU's and the opponent's point_120 copies (No Mercy A_AI_SELF_POINT / A_AI_OPP_POINT).
            Vec3 self_point = {mem_f32(A_AI_SELF_POINT), mem_f32(A_AI_SELF_POINT_Y), mem_f32(A_AI_SELF_POINT_Z)};
            Vec3 opp_point = {mem_f32(A_AI_OPP_POINT), mem_f32(A_AI_OPP_POINT_Y), mem_f32(A_AI_OPP_POINT_Z)};
            s32 direction = dir8_to(&self_point, &opp_point);  // dir8_to
            mem_w16(blk(0x0C), mem_u16(A_DIR8_BUTTONS + 2u * (u32)direction));  // held: that direction's d-pad bits
        }
        return;
    }
    case 2:
        if (mem_s32(blk(0x24)) != 8) {  // its own situation
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
            return;
        }
        if (g_ai_self->state == state::Strike)
            mem_w16(blk(0x0C), btn::B);  // held: B
        return;
    default:
        return;
    }
}

// N64 0x801207D8: AI mode 132: in its own situation 2 presses all four d-pad bits (0x0F00); waits
// through situation 4; anything else thinks.
void ai_mode_132_stop_run() {
    s32 own = mem_s32(blk(0x24));  // its own situation
    if (own == 2) {
        mem_w16(blk(0x0E), btn::DPad);  // pressed: all four d-pad bits
        return;
    }
    if (own == 4)
        return;
    ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
}

// N64 0x80120848: AI mode 133.
// - Step 0: in ring zone 0 and in ring quarter 0 / 3 (AI block +0x40), notes the d-pad 0x200 / 0x100
//   as pending (+0x10) and goes on, else thinks.
// - Step 1: in its own situation 1 holds the pending d-pad; situation 64 goes on to step 2; else thinks.
// - Step 2 (in 64): within 160 (perceived) of an opponent in situation 11 or 8, by the skill chance
//   step 3, else step 4.
// - Step 3 (in 64): holds L (0x20) against situation 11, R (0x10) against 8.
// - Step 4: waits through 64.
// - Out of 64 at steps 2-4: think.
void ai_mode_133_go_to_place_40() {
    switch ((u32)mem_s32(blk(0x04))) {  // jump table 0x80156BB0, steps 0-4
    case 0: {
        if (g_ai_self->ring_zone == ring_side::Far) {
            s16 quarter = mem_s16(blk(0x40));  // its ring quarter
            u16 dpad;
            if (quarter == 0)
                dpad = btn::DLeft;
            else if (quarter == 3)
                dpad = btn::DRight;
            else {
                ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
                return;
            }
            mem_w16(blk(0x10), dpad);  // pending d-pad
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
        return;
    }
    case 1: {
        s32 own = mem_s32(blk(0x24));  // its own situation
        if (own == 1) {
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
            return;
        }
        if (own == 64) {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
        return;
    }
    case 2: {
        if (mem_s32(blk(0x24)) != 64) {
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
            return;
        }
        if (!((f64)mem_f32(blk(0x60)) < 160.0))  // perceived distance
            return;
        s32 opp_situation = mem_s32(blk(0x48));  // the opponent's situation
        if (!(opp_situation == 11 || opp_situation == 8))
            return;
        if (chance_check(mem_s32(blk(0x20))))  // skill
            mem_w32(blk(0x04), 3);
        else
            mem_w32(blk(0x04), 4);
        return;
    }
    case 3:
        if (mem_s32(blk(0x24)) != 64) {
            ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
            return;
        }
        if (mem_s32(blk(0x48)) == 11)
            mem_w16(blk(0x0C), btn::L);  // held: L
        if (mem_s32(blk(0x48)) == 8)
            mem_w16(blk(0x0C), btn::R);  // held: R
        return;
    case 4:
        if (mem_s32(blk(0x24)) == 64)
            return;
        ai_set_mode(ai_mode::Think);  // think (inlined in the asm)
        return;
    default:
        return;
    }
}

// N64 0x80120A88: AI mode 134: holds button 0x400 every frame (AI block +0x0C).
// - Not standing (own situation 1) or without place_action_flags 0x40, or once the CPU is against the edge toward
//   the ring (wall_dirs 0x400): mode 0 (think).
// - Else, within 160 (perceived distance, +0x60), on a skill roll, and with the opponent targeting the
//   CPU (its opponent is the CPU's slot): an opponent in situation 2, 3 or 8 gives mode 7, in 11 mode 24.
// - Otherwise the mode carries on.
void ai_mode_134_walk_down_from_place_40() {
    mem_w16(blk(0x0C), btn::DDown);  // held
    if (mem_s32(blk(0x24)) != 1 || !(g_ai_self->place_action_flags & place_action_flags::RaisedPlace)) {  // its own situation: standing
        ai_set_mode(ai_mode::Think);  // think (inlined in the original)
        return;
    }
    if (g_ai_self->wall_dirs & 0x400) {
        ai_set_mode(ai_mode::Think);  // think (inlined)
        return;
    }
    if (!((f64)mem_f32(blk(0x60)) < 160.0))  // the perceived distance
        return;
    if (!chance_check(mem_s32(blk(0x20))))  // skill
        return;
    if (g_ai_opp->opponent != g_ai_self->slot)
        return;
    s32 opp_situation = mem_s32(blk(0x48));  // the opponent's situation
    if (opp_situation == 8 || opp_situation == 2 || opp_situation == 3)
        ai_set_mode(ai_mode::ShortBlockHold);  // inlined
    else if (opp_situation == 11)
        ai_set_mode(ai_mode::PressLButton);  // inlined
}

// N64 0x8013F5B0: the direction from `from` to `to` as one of eight (angle + 256 over 512, the
// angle being line_xz's, 4096 to a turn).
s32 dir8_to(const Vec3 *from, const Vec3 *to) {
    struct { f32 dx, dist, dz; s32 angle; } seg;
    line_xz(from, to, &seg);
    s32 biased = seg.angle + 4352;
    if (biased < 0)
        biased = seg.angle + 4863;
    return (biased >> 9) & 7;
}
}  // namespace vpw2
