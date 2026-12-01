// vp_ai.cpp: see README.md. Ported by difference from src/nomercy/nm_ai.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800FBFA0: a slot's AI block (0x8016C1E0, 152 bytes a slot): the CPU level from 0x8009B0C0,
// the skill from a level table (by a row byte under match type 0x1000) +- 20, clamped 10-990, a
// random focus count 0-7, the slot's lists, and its finisher (the attribute record's +28, else +32,
// or move 236 when the 0x80090888 entry's id is 3322); then the style lookups.
// No Mercy: ai_state_init (0x800F01E0). The block is not cleared first (No Mercy zeroes 176 bytes);
// the skill is read with the level as loaded, then outside match type 0x1000 level 3 becomes 5 and 4
// becomes 6 (No Mercy maps 5 -> 3, 6 and up -> 4 before the lookup); under match type 0x1000 the
// skill comes from a 5-entry row of 0x801525E0 picked by the byte at 0x800A4051 and the level is
// kept (No Mercy has one table, 0x80145284); the cleared fields are +0x88 (u8), +0x00, +0x8E (u16)
// (No Mercy +0x80, +0x00, +0x86); the finisher test compares id + 8278 with 11600 (3322; No Mercy 2843).
// Addresses differ throughout.
void ai_state_init(s32 slot) {
    u32 b = 0x8016C1E0 + 152u * (u32)slot;  // the slot's AI block (No Mercy g_ai_blocks, 176 bytes)
    s32 level = mem_s16(0x8009B0C0 + 2u * (u32)slot);  // CPU level by slot (No Mercy 0x8009ED10)
    mem_w32(b + 0x1C, (u32)level);
    if (g_match_type & 0x1000) {
        u32 row = mem_u8(0x800A4051);  // ? a row byte set outside the match
        mem_w32(b + 0x20, mem_u32(0x801525E0 + 20u * row + 4u * (u32)level));
    } else {
        mem_w32(b + 0x20, mem_u32(0x80152644 + 4u * (u32)level));  // skill by level (No Mercy 0x80145284)
        if (mem_s32(b + 0x1C) == 3)
            mem_w32(b + 0x1C, 5);
        if (mem_s32(b + 0x1C) == 4)
            mem_w32(b + 0x1C, 6);
    }
    s32 r = rand_pool_next();
    mem_w8(b + 0x88, 0);    // the mode flags (No Mercy AI_FLAGS, +0x80)
    mem_w32(b, 0);          // the mode: Think
    mem_w16(b + 0x8E, 0);   // (No Mercy +0x86)
    s32 skill = mem_s32(b + 0x20) + (r % 40 - 20);
    mem_w32(b + 0x20, (u32)skill);
    if (skill < 10)
        mem_w32(b + 0x20, 10);
    if (mem_s32(b + 0x20) >= 991)
        mem_w32(b + 0x20, 990);
    mem_w16(b + 0x5E, (u16)(rand_pool_next() % 8));  // the focus count
    ai_lists_init(slot);
    // The original indexes the records with the slot unchecked.
    if ((u32)slot >= 4)
        VP_UNPORTED("ai_state_init slot outside g_wrestlers");
    u32 attrs = g_wrestlers[slot].attrs;
    u32 fin = 0x80175130 + 4u * (u32)slot;  // the slot's finisher (No Mercy 0x8016B580)
    mem_w32(fin, 0);
    s32 v = mem_s16(attrs + 28);
    if (v != 0) {
        mem_w32(fin, (u32)v);
    } else {
        v = mem_s16(attrs + 32);
        if (v != 0)
            mem_w32(fin, (u32)v);
    }
    // The asm adds 8278 to the table's s16 and compares with 11600.
    s32 anim = mem_s16(0x80090888 + 1096u * (u32)slot);  // (No Mercy 0x8008FA70 + 1096 x slot + 2 x 236)
    if (mem_s16(0x8016D0B0 + 2u * (u32)anim) + 8278 == 11600)  // (No Mercy 0x8015A700, == 2843)
        mem_w32(fin, 236);
    ai_style_lookup(slot);
    ai_style_class(slot);
}

// N64 0x800FCB24: the time the CPU has spent on the floor (flags5c 0x20) and not out of the fall
// (end_flags 0x01), as minutes / seconds / frames bytes at 0x80152520 + 3 x slot; cleared otherwise.
// No Mercy: ai_floor_timer (0x800F0D04). The floor test is flags5c 0x20 (No Mercy location 0x04); the
// counters are at 0x80152520 (No Mercy 0x80145210).
void ai_floor_timer(s32 slot) {
    u32 si = (mem_u32(0x80175A70) - 0x8016C450u) / 788u;  // the CPU being updated (No Mercy g_ai_self)
    if (si >= 4)
        VP_UNPORTED("AI self pointer outside g_wrestlers");  // the original does not check
    Wrestler *self = &g_wrestlers[si];
    u32 t = 0x80152520 + 3u * (u32)slot;
    if (!(self->flags5c & 0x20) || (self->end_flags & 1)) {
        mem_w8(t, 0);
        mem_w8(t + 1, 0);
        mem_w8(t + 2, 0);
        return;
    }
    mem_w8(t + 2, (u8)(mem_u8(t + 2) + 1));
    if (mem_s8(t + 2) >= 30) {
        mem_w8(t + 2, 0);
        mem_w8(t + 1, (u8)(mem_u8(t + 1) + 1));
    }
    if (mem_s8(t + 1) >= 60) {
        mem_w8(t + 1, 0);
        mem_w8(t, (u8)(mem_u8(t) + 1));
    }
}

// N64 0x800FCBC4: the slot's last ten modes (0x8015252C + 20 x slot): a new non-zero mode is pushed
// in front.
// No Mercy: ai_mode_history_push (0x800F0DA4). No difference found (the history is at 0x8015252C,
// No Mercy 0x8014521C; the mode is the AI block's +0x00 through the pointer at 0x8016D0A0).
void ai_mode_history_push(s32 slot) {
    u32 h = 0x8015252C + 20u * (u32)slot;
    s32 mode = mem_s32(mem_u32(0x8016D0A0));  // the CPU's AI block (No Mercy g_ai_blk): its mode
    if (mode == 0 || mode == mem_s16(h))  // 0: Think
        return;
    for (s32 i = 9; i > 0; i--)
        mem_w16(h + 2u * (u32)i, mem_u16(h + 2u * (u32)(i - 1)));
    mem_w16(h, (u16)mem_s32(mem_u32(0x8016D0A0)));  // the asm reloads the mode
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
    u32 si = (mem_u32(0x80175A70) - 0x8016C450u) / 788u;  // the CPU being updated (No Mercy g_ai_self)
    if (si >= 4)
        VP_UNPORTED("AI self pointer outside g_wrestlers");  // the original does not check
    u32 h = 0x8015252C + 20u * (u32)(s32)g_wrestlers[si].slot;
    for (s32 i = 0; i < n; i++)
        if (mem_s16(h + 2u * (u32)i) == mode)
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
        count += mem_s16(0x80175798 + 32u * (u32)slot + 2u * (u32)i) == value;
    if (mode == 0)
        return count;
    return mode == 1 ? (s32)((u32)count >> 31) : 0;
}

// N64 0x800FE798: a roll on the opponent's perceived health (block +0x4C, clamped 100-250, or 50-125
// under rule 0x10000) x 0.004 x 100 x 10.
// No Mercy: ai_chance_by_opp_health (0x800F28E0). Under rule 0x10000 the clamp is 50-125 (No Mercy
// always 100-250).
s32 ai_chance_by_opp_health() {
    s32 h = mem_s16(mem_u32(0x8016D0A0) + 0x4C);  // the opponent's health, perceived
    if (g_match_rules & 0x10000) {
        if (h >= 126)
            h = 125;
        if (h < 50)
            h = 50;
    } else {
        if (h >= 251)
            h = 250;
        if (h < 100)
            h = 100;
    }
    f32 v = (f32)((f64)((f32)h * 0.004f) * 100.0);
    return chance_check((s32)(v * 10.0f)) != 0 ? 1 : 0;
}

// N64 0x800FE9E4: against an armed opponent running (situation 2) at the CPU (its facing within 170
// of the direction from it to the CPU): a skill roll for mode 106, else the weighted list 0x801527A4;
// 1 when it acted.
// No Mercy: ai_vs_runner_armed (0x800F2B04). The angle is the fourth word of func_8013F880(opponent's
// point copy, own point copy, out) (No Mercy angle_to); the reply mode is 106 (No Mercy 95); the list
// is 0x801527A4 (No Mercy 0x801453CC).
s32 ai_vs_runner_armed() {
    u32 oi = (mem_u32(0x8016C144) - 0x8016C450u) / 788u;  // its opponent (No Mercy g_ai_opp)
    if (oi >= 4)
        VP_UNPORTED("AI opponent pointer outside g_wrestlers");  // the original does not check
    Wrestler *opp = &g_wrestlers[oi];
    if (!(opp->flags_ef & 1))
        return 0;
    if (mem_s32(mem_u32(0x8016D0A0) + 0x48) != 2)  // the opponent's situation: running at it
        return 0;
    // ai_update's copies of the opponent's and the CPU's point_120 (No Mercy A_AI_OPP_POINT / A_AI_SELF_POINT).
    Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
    Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
    Vec4 rel;  // x dx, y the distance, z dz, w the angle (an s32)
    func_8013F880(&op, &sp, &rel);
    s32 angle;
    std::memcpy(&angle, &rel.w, 4);
    if (abs_i(func_8013F67C(angle, opp->facing)) >= 170)
        return 0;
    if (chance_check(mem_s32(mem_u32(0x8016D0A0) + 0x20)))  // skill
        ai_set_mode(106);
    else
        func_8010D4B8(0x801527A4);
    return 1;
}

// N64 0x800FF168: the CPU on the apron, its opponent on the floor. Over-the-top rules (0x400) send a
// legal man (flags_e9 0x08) in (36); then ai_decide_tag; under rule 0x04 the trait +39 chance
// (0x80152818) for 59 unless SPECIAL, else the weighted list 0x801527F4; with the walk flag (block
// +0x88 0x20) and a non-legal opponent, free to walk the apron: 42; the ropes (situation 43); the
// apron walk (70); the legal man late in a count-out (under 5 counts, outside type 0x400) goes in
// (36). Then a skill roll (failing: the tail below). On a different ring zone: the trait +38 chance
// (0x8015280C, +150 under rule 0x100) for 42 unless 36 / 37 were recent, else a legal man (or one
// free to walk) 36. In the same zone a dive chance (0x80152800 by +38; +200 / +300 with
// ai_trait_flag2; halved unless the opponent's situation is 15, 16 or 20, and the 42 chance too for
// 17 / 18), 50% the apron dive (ai_decide_apron_jump), else the climb (ai_try_corner_climb) with
// attrs +0x34 bit 0x100 (situation 15) or 0x80; situation 20 may first draw the trait +39 chance
// (0x80152818, 59, not in finisher mode). Failing those the 42 chance; the tail: mode 115 after a
// recent 42 / 43, else a legal man 36.
// No Mercy: ai_decide_apron_vs_floor (0x800F312C). New here: the rule 0x04 block after ai_decide_tag
// (No Mercy has none). The legal-man bit is flags_e9 0x08 (No Mercy 0x10); the count-out test is the
// byte 0x800A4050 non-zero (No Mercy A_COUNTOUT & 1) outside match type 0x400 (No Mercy 0x4000); the
// +150 rule is 0x100 (No Mercy 0x4000); the ropes situation is 43 (No Mercy 38); the switch groups
// situations 15 / 16+20 / 17+18 / others (No Mercy 15 / 16+19 / 17+18 / others; 19 here takes the
// default); the climb trait word is attrs +0x34 (No Mercy +0x38); modes 36 / 37 / 42 / 43 / 59 / 70 /
// 115 (No Mercy 33 / 34 / 35 / 36 / 49 / 60 / 104); the asm inlines ai_mode_recent's loop.
void ai_decide_apron_vs_floor() {
    u32 si = (mem_u32(0x80175A70) - 0x8016C450u) / 788u;  // the CPU being updated (No Mercy g_ai_self)
    u32 oi = (mem_u32(0x8016C144) - 0x8016C450u) / 788u;  // its opponent (No Mercy g_ai_opp)
    if (si >= 4 || oi >= 4)
        VP_UNPORTED("AI record pointer outside g_wrestlers");  // the original does not check
    Wrestler *s = &g_wrestlers[si];
    Wrestler *opp = &g_wrestlers[oi];
    if ((g_match_rules & 0x400) && (s->flags_e9 & 8)) {
        ai_set_mode(36);  // head for the ring (No Mercy HeadForRing)
        return;
    }
    if (ai_decide_tag())
        return;
    if (g_match_rules & 4) {
        // trait +39 (No Mercy 0x8016B9CE)
        if (chance_check(mem_s16(0x80152818 + 2u * (u32)(s32)mem_s8(0x80175B52))) && !(s->flags_ee & 2)) {
            ai_set_mode(59);  // (No Mercy ApronWait, 49)
            return;
        }
        func_8010D4B8(0x801527F4);
        return;
    }
    u32 blk = mem_u32(0x8016D0A0);  // the CPU's AI block (No Mercy g_ai_blk)
    if ((mem_u8(blk + 0x88) & 0x20) && !(opp->flags_e9 & 8) && apron_walk_dpad(s->slot)) {
        ai_set_mode(42);  // (No Mercy DropOffApron, 35)
        return;
    }
    if (mem_s32(blk + 0x48) == 43 && ai_decide_ropes())
        return;
    if ((mem_u8(blk + 0x88) & 0x20) && ai_apron_walk()) {
        ai_set_mode(70);  // (No Mercy WalkRandomlyByZone, 60)
        return;
    }
    if (!(g_match_type & 0x400) && (s->flags_e9 & 8) && mem_s8(0x800A4050) != 0 &&
        mem_s32(0x80175120) < 5) {  // the count-out on (?) and g_countout_left
        ai_set_mode(36);
        return;
    }
    s32 f2 = ai_trait_flag2();
    s32 round;  // the drop-off chance, by trait +38 (No Mercy 0x8016B9E0)
    if (g_match_rules & 0x100)
        round = mem_s16(0x8015280C + 2u * (u32)(s32)mem_s8(0x80175B68)) + 150;
    else
        round = mem_s16(0x8015280C + 2u * (u32)(s32)mem_s8(0x80175B68));
    s32 dive = mem_s16(0x80152800 + 2u * (u32)(s32)mem_s8(0x80175B68));
    if (chance_check(mem_s32(mem_u32(0x8016D0A0) + 0x20))) {  // skill
        blk = mem_u32(0x8016D0A0);
        if (mem_s16(blk + 0x42) != mem_s16(blk + 0x54)) {  // own ring zone vs the opponent's
            if (chance_check(round) && !ai_mode_recent(36, 10) && !ai_mode_recent(37, 10)) {
                ai_set_mode(42);
                return;
            }
            if (s->flags_e9 & 8) {
                ai_set_mode(36);
                return;
            }
            if ((mem_u8(mem_u32(0x8016D0A0) + 0x88) & 0x20) && apron_walk_dpad(s->slot)) {
                ai_set_mode(36);
                return;
            }
        } else {
            u32 climb_bit = 128;
            // jump table 0x80155218 on situation - 15: 0: 15, 1: 16, 2-3: 17 / 18, 4: 19 (default), 5: 20
            switch (mem_s32(blk + 0x48)) {
            case 15:
                if (f2)
                    dive += 200;
                climb_bit = 256;
                break;
            case 16: case 20:
                if (mem_s32(mem_u32(0x8016D0A0) + 0x48) == 20 &&
                    chance_check(mem_s16(0x80152818 + 2u * (u32)(s32)mem_s8(0x80175B52))) && !(s->flags_ee & 4)) {
                    ai_set_mode(59);
                    return;
                }
                if (f2)
                    dive += 300;
                break;
            case 17: case 18:
                if (f2)
                    dive += 200;
                dive /= 2;
                round /= 2;
                break;
            default:
                if (f2)
                    dive += 200;
                dive /= 2;
                break;
            }
            if (chance_check(dive)) {
                if (chance_check(500)) {
                    if (ai_decide_apron_jump())
                        return;
                } else if ((mem_u32(s->attrs + 0x34) & climb_bit) && ai_try_corner_climb()) {
                    return;
                }
            }
            if (chance_check(round) && !ai_mode_recent(36, 10) && !ai_mode_recent(37, 10)) {
                ai_set_mode(42);
                return;
            }
        }
    }
    if (ai_mode_recent(42, 10) || ai_mode_recent(43, 10))
        ai_set_mode(115);  // (No Mercy CircleBriefly, 104)
    else if (s->flags_e9 & 8)
        ai_set_mode(36);
}

// N64 0x800FF798: the CPU on the apron, its opponent in the ring. Over-the-top rules (0x400) send a
// legal man (flags_e9 0x08) back in (36); the tag deciders, the ropes (situation 43) and the walk flag
// (AI block +0x88 0x20: ai_decide_apron_side) come first. Then by the opponent's situation: targeted
// while it runs or attacks (2, 8, 11) a skill roll for 36 (45%) or 7; down (15, 16, 20) 61+ frames the
// trait 0x80175B52 chance (0x80152860) to taunt (59); 17 / 18 within 160 the list 0x80152820; 26 / 27
// ai_decide_wait_or_engage; else armed (trait 0x80175B68 at 2 / 3) 20% mode 42, beyond 200 the same
// taunt chance. A keenness from ai_trait_flag2 and the distance (200-800) then rolls for a top-rope or
// springboard move: the move-set bits in attrs +0x34 / +0x38 pair a climb (ai_try_corner_climb) with
// mode 77; within 160 the trait 0x80175AB8 chance (0x80152854) picks list 0x80152820 (chance 10 x
// spirit) or 0x80152834. Otherwise back in: armed 50% 42, a legal man 36, in team play (g_match_type
// 0x100) 36 when anyone has flags_e9 / flags_f1 0x02.
// No Mercy: ai_decide_apron_vs_ring (0x800F356C). The same tree with this game's numbers: situations
// 15 / 16 / 20 (No Mercy 15 / 16 / 19), 26 / 27 (25 / 26) and the ropes 43 (38); modes 36 / 37 / 42 /
// 59 / 77 (No Mercy 33 / 34 / 35 / 49 / 67); the legal-man bit is flags_e9 0x08 (0x10); the tag extra
// check is g_match_type 0x10000 (0x8000) and the team check 0x100 (0x1000); the move-set words are
// attrs +0x34 / +0x38 (No Mercy +0x38 / +0x3C) with the u16 bits 0x1000 / 0x800 / 0x2000 / 0x400 and
// the word mask 0x28000000 (No Mercy 0x400 / 0x200 / 0x800 / 0x100 and 0xA000000). The armed trait is
// read unsigned (lbu) here.
void ai_decide_apron_vs_ring() {
    Wrestler *s = wrestler_ptr(mem_u32(0x80175A70));        // the CPU (No Mercy's g_ai_self)
    const Wrestler *o = wrestler_ptr(mem_u32(0x8016C144));  // its opponent (No Mercy's g_ai_opp)
    u32 b = mem_u32(0x8016D0A0);                            // its AI block (No Mercy's blk())
    if ((g_match_rules & 0x400) && (s->flags_e9 & 0x08)) {
        ai_set_mode(36);  // back into the ring (No Mercy's HeadForRing)
        return;
    }
    if (ai_tag_partner_check())
        return;
    if (ai_tag_help_check())
        return;
    if (mem_s32(b + 0x48) == 43 && ai_decide_ropes())  // the opponent on the ropes
        return;
    if (ai_tag_reach_check() && ai_tag_reach())
        return;
    if ((g_match_type & 0x10000) && ai_tag_extra())
        return;
    if (mem_u8(b + 0x88) & 0x20) {  // AI flags: the walk flag
        ai_decide_apron_side();
        return;
    }
    s32 keen = 0;
    s32 f2 = ai_trait_flag2();
    // The last ten modes of this slot (No Mercy's ai_mode_recent, written out here).
    u32 hist = 0x8015252C + 20u * (u32)(s32)s->slot;
    switch (mem_s32(b + 0x48)) {  // the opponent's situation
    case 2: case 8: case 11:
        if (o->opponent != s->slot || !chance_check(mem_s32(b + 0x20)))
            break;
        if (chance_check(450)) {
            ai_set_mode(36);
            return;
        }
        ai_set_mode(7);  // ShortBlockHold
        return;
    case 15: case 16: case 20:
        keen = f2 ? 800 : 300;
        if (!chance_check(mem_s32(b + 0x20)))
            break;
        if (mem_s16(b + 0x50) < 61)  // perceived time the opponent stays down
            break;
        if (!chance_check(mem_s16(0x80152860 + 2u * (u32)(s32)mem_s8(0x80175B52))))
            break;
        if (s->flags_ee & 4)
            break;
        ai_set_mode(59);  // taunt (No Mercy's ApronWait)
        return;
    case 17: case 18:
        if (!chance_check(mem_s32(b + 0x20)))
            break;
        if ((f64)mem_f32(b + 0x60) < 160.0) {  // perceived distance
            func_8010D4B8(0x80152820);  // weighted mode list
            return;
        }
        break;
    case 26: case 27:
        ai_decide_wait_or_engage();
        return;
    default: {
        if ((u32)(mem_u8(0x80175B68) - 2) < 2 && chance_check(200)) {  // armed trait at 2 / 3
            s32 found = 0;
            for (s32 i = 0; i < 10; i++)
                if (mem_s16(hist + 2u * (u32)i) == 36) { found = 1; break; }
            if (!found) {
                for (s32 i = 0; i < 10; i++)
                    if (mem_s16(hist + 2u * (u32)i) == 37) { found = 1; break; }
                if (!found) {
                    ai_set_mode(42);  // round the floor (No Mercy's DropOffApron)
                    return;
                }
            }
        }
        if (200.0 < (f64)mem_f32(b + 0x60)) {
            if (chance_check(mem_s16(0x80152860 + 2u * (u32)(s32)mem_s8(0x80175B52)))) {
                s32 found = 0;
                for (s32 i = 0; i < 5; i++)
                    if (mem_s16(hist + 2u * (u32)i) == 59) { found = 1; break; }
                if (!found) {
                    ai_set_mode(59);
                    return;
                }
            }
            keen = f2 ? 600 : 300;
        } else {
            keen = f2 ? 400 : 200;
        }
        break;
    }
    }
    if (chance_check(mem_s32(b + 0x20))) {
        if (mem_s32(b + 0x48) == 15) {
            if (s->flags_ee & 4) {
                if (chance_check(keen) && (mem_u16(s->attrs + 0x38) & 0x1000) && ai_try_corner_climb())
                    return;
                if (s->flags_e9 & 0x08) {
                    ai_set_mode(36);
                    return;
                }
            }
            if (chance_check(mem_s32(b + 0x20)) && chance_check(keen)) {
                u32 m = mem_u32(s->attrs + 0x34);
                if ((m & 0x40040) == 0x40040) {
                    if (!chance_check(500)) {
                        ai_set_mode(77);  // No Mercy's RunAtCarriedOpponent
                        return;
                    }
                    if (ai_try_corner_climb())
                        return;
                } else {
                    if ((m & 0x40) && ai_try_corner_climb())
                        return;
                    if (mem_u32(s->attrs + 0x34) & 0x40000) {
                        ai_set_mode(77);
                        return;
                    }
                }
            }
            if (s->flags_e9 & 0x08) {
                ai_set_mode(36);
                return;
            }
        } else {
            if (s->flags_ee & 4) {
                if (chance_check(keen)) {
                    if ((mem_u32(s->attrs + 0x38) & 0x28000000) == 0x28000000) {
                        if (!chance_check(500)) {
                            ai_set_mode(77);
                            return;
                        }
                        if (ai_try_corner_climb())
                            return;
                    } else {
                        if ((mem_u16(s->attrs + 0x38) & 0x800) && ai_try_corner_climb())
                            return;
                        if (mem_u16(s->attrs + 0x38) & 0x2000) {
                            ai_set_mode(77);
                            return;
                        }
                    }
                }
                if (mem_s32(b + 0x48) == 16) {
                    if (mem_u16(s->attrs + 0x38) & 0x400) {
                        ai_set_mode(2);  // No Mercy's GrappleApproach
                        return;
                    }
                } else if (s->flags_e9 & 0x08) {
                    ai_set_mode(36);
                    return;
                }
            }
            if (chance_check(mem_s32(b + 0x20)) && chance_check(keen)) {
                u32 m = mem_u32(s->attrs + 0x34);
                if ((m & 0x20020) == 0x20020) {
                    if (!chance_check(500)) {
                        ai_set_mode(77);
                        return;
                    }
                    if (ai_try_corner_climb())
                        return;
                } else {
                    if ((m & 0x20) && ai_try_corner_climb())
                        return;
                    if (mem_u32(s->attrs + 0x34) & 0x20000) {
                        ai_set_mode(77);
                        return;
                    }
                }
            }
            if ((f64)mem_f32(b + 0x60) < 160.0 &&
                chance_check(mem_s16(0x80152854 + 2u * (u32)(s32)mem_s8(0x80175AB8)))) {
                if (chance_check(mem_s16(b + 0x3E) * 10))  // perceived spirit
                    func_8010D4B8(0x80152820);
                else
                    func_8010D4B8(0x80152834);
                return;
            }
        }
    }
    // Back into the ring.
    if (chance_check(mem_s32(b + 0x20)) && (u32)(mem_u8(0x80175B68) - 2) < 2 && chance_check(500)) {
        s32 found = 0;
        for (s32 i = 0; i < 10; i++)
            if (mem_s16(hist + 2u * (u32)i) == 36) { found = 1; break; }
        if (!found) {
            for (s32 i = 0; i < 10; i++)
                if (mem_s16(hist + 2u * (u32)i) == 37) { found = 1; break; }
            if (!found) {
                ai_set_mode(42);
                return;
            }
        }
    }
    if (s->flags_e9 & 0x08)
        ai_set_mode(36);  // no return: the team check below can set it again
    if (g_match_type & 0x100) {
        // The original walks the records through the g_wrestlers pointer at 0x80175A74.
        for (s32 i = 0; i < 4; i++) {
            const Wrestler *w = &g_wrestlers[i];
            if (wf<s16>((Wrestler *)w, 0x18) == -1)  // an empty slot (No Mercy's roster_id)
                continue;
            if (!(w->flags_e9 & 2))
                continue;
            if (w->flags_f1 & 2) {
                ai_set_mode(36);
                return;
            }
        }
    }
}

// N64 0x801000FC: the CPU on the apron with the walk flag. Free to walk the apron (apron_walk_dpad):
// by the opponent's place (its partner's, 0x801758D8, while the opponent is legal): in the ring
// (flags5c 0x08) 36 when the CPU is on the apron (0x10) and 39 when it has 0x40 (both can be set);
// on the floor (0x20) 42 in the same ring zone, else 36. Otherwise, slot 2 / 3 with flags5c 0x40 and
// its point's z beyond 270: mode 134. Then a skill roll looks for another wrestler running (state 3)
// within 160 whose facing is within 284 of the direction to the CPU: 80% (40% for the partner) mode
// 7. Then the apron walk (70); against a down / lying opponent (15, 16, 20) or beyond 250 the trait
// 0x80175B52 chance (0x80152874) to taunt (59), else the list 0x80152868; within 160 with a skill
// roll: an opponent targeting the CPU in situation 8 / 11 the trait chances 0x80152884 / 0x8015287C
// for 7; an opponent not in flags5c 0x01 within 130 the trait 0x80175AB8 chance (0x8015288C), then
// the trait 0x8016C440 chance (0x80152898) for 6 (not with 0x04), else 1 (not with 0x02).
// No Mercy: ai_decide_apron_side (0x800F3D70). Besides the numbers (modes 36 / 42 / 59 / 70 for No
// Mercy's 33 / 35 / 49 / 60, situation 20 for 19, the flags5c bits for No Mercy's location 1 / 2 / 4
// and flags80 1 / 2 / 4): the opponent's partner comes from the pointer 0x801758D8 (No Mercy indexes
// g_wrestlers by o->partner); in the ring branch No Mercy sets only 33, this game also sets 39 with
// flags5c 0x40, after the 36; the slot 2 / 3 z > 270 check for mode 134 is new; the angle compared
// with the runner's facing is the s32 word at +12 of sub_8013F880's output (No Mercy (s32)out[7]).
void ai_decide_apron_side() {
    Wrestler *s = wrestler_ptr(mem_u32(0x80175A70));        // the CPU
    const Wrestler *o = wrestler_ptr(mem_u32(0x8016C144));  // its opponent
    u32 b = mem_u32(0x8016D0A0);                            // its AI block
    if (apron_walk_dpad(s->slot)) {
        // While the opponent is the legal man, look at its partner (No Mercy's g_ai_opp_partner).
        const Wrestler *t = (o->flags_e9 & 0x08) ? wrestler_ptr(mem_u32(0x801758D8)) : o;
        u16 tl = t->flags5c;
        if (tl & 0x08) {  // in the ring
            if (s->flags5c & 0x10)  // the CPU on the apron
                ai_set_mode(36);
            if (s->flags5c & 0x40)
                ai_set_mode(39);
        } else if (tl & 0x20) {  // on the floor
            s32 z = ring_zone_of(&t->point_120);
            ai_set_mode(mem_s16(b + 0x42) != z ? 36 : 42);  // its own ring zone
        }
        return;
    }
    if (((u16)s->slot & 2) && (s->flags5c & 0x40)) {
        if (270.0 < (f64)mem_f32(0x8016C198)) {  // z of the CPU's point copy (0x8016C190)
            ai_set_mode(134);
            return;
        }
    }
    if (chance_check(mem_s32(b + 0x20))) {
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
        // The original walks the records through the g_wrestlers pointer at 0x80175A74.
        for (s32 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            if (w->slot == s->slot)
                continue;
            if (w->state != 3)  // running
                continue;
            s32 out[4];  // dx, xz length, dz (f32) and the angle (s32)
            f32 d = func_8013F880(&w->point_120, &sp, out);
            if (!((f64)d < 160.0))
                continue;
            if (abs_i(func_8013F67C(out[3], w->facing)) >= 284)
                continue;
            const Wrestler *partner = wrestler_ptr(mem_u32(0x80175AA8));  // No Mercy's g_ai_partner
            if (chance_check(w->slot == partner->slot ? 400 : 800)) {
                ai_set_mode(7);
                return;
            }
        }
    }
    if (ai_apron_walk()) {
        ai_set_mode(70);  // No Mercy's WalkRandomlyByZone
        return;
    }
    s32 so = mem_s32(b + 0x48);
    f64 d = (f64)mem_f32(b + 0x60);
    if ((u32)(so - 15) < 2 || so == 20 || 250.0 < d) {
        if (chance_check(mem_s16(0x80152874 + 2u * (u32)(s32)mem_s8(0x80175B52)))) {
            // Counts state 0x1B in the opponent's last 16 states (0x80175798, s16[4][16]); the test is
            // count >= 0, always true, so a passed roll always taunts.
            s32 n = 0;
            u32 h = 0x80175798 + 32u * (u32)(s32)o->slot;
            for (s32 i = 0; i < 16; i++)
                n += mem_s16(h + 2u * (u32)i) == 0x1B;
            if (n >= 0) {
                ai_set_mode(59);
                return;
            }
        }
        func_8010D4B8(0x80152868);
        return;
    }
    if (!(d < 160.0))
        return;
    if (!chance_check(mem_s32(b + 0x20)))
        return;
    if (o->opponent == s->slot) {
        s32 so2 = mem_s32(b + 0x48);
        if (so2 == 8) {
            if (chance_check(mem_s16(0x80152884 + 2u * (u32)(s32)mem_s8(0x80175140)))) {
                ai_set_mode(7);
                return;
            }
        } else if (so2 == 11) {
            if (chance_check(mem_s16(0x8015287C + 2u * (u32)(s32)mem_s8(0x80175B69)))) {
                ai_set_mode(7);
                return;
            }
        }
    }
    if (o->flags5c & 0x01)
        return;
    if (!((f64)mem_f32(b + 0x68) < 130.0))  // the distance to the opponent
        return;
    if (!chance_check(mem_s16(0x8015288C + 2u * (u32)(s32)mem_s8(0x80175AB8))))
        return;
    if (chance_check(mem_s16(0x80152898 + 2u * (u32)(s32)mem_s8(0x8016C440)))) {
        if (!(o->flags5c & 0x04))
            ai_set_mode(6);  // Strike
    } else if (!(o->flags5c & 0x02)) {
        ai_set_mode(1);  // EngageNearbyOpponent
    }
}

// N64 0x80101110: the default where-class decider. The tag reach and extra checks first. In state
// 138 (No Mercy's carry, 0x81): beyond 130 of the corner of its own quarter, hold the d-pad toward that
// corner. Otherwise the floor time-out, the tag partner and help checks, an armed runner coming at it
// (situation 2 with flags_ef 0x01, facing within 170: a skill roll for 106, else list 0x801527A4),
// against a finisher-mode opponent sub_800FE1DC, ai_decide_floor_b, else sub_800FDB50.
// No Mercy: ai_decide_floor (0x800F49C8). Besides the numbers (state 138 for 0x81, g_match_type
// 0x10000 for 0x8000, the corner distances at AI block +0x74 for +0x6C): the ring corners are an (x, z)
// table with an 8-byte stride (0x80153BF0) where No Mercy reads Vec3s; the corner's y is never set
// (sub_8013F880 reads only x and z); the armed-runner check is written out in the body here (No Mercy
// calls ai_vs_runner_armed), and its angle is the s32 word at +12 of sub_8013F880's output.
void ai_decide_floor() {
    if (ai_tag_reach_check() && ai_tag_reach())
        return;
    if ((g_match_type & 0x10000) && ai_tag_extra())
        return;
    Wrestler *s = wrestler_ptr(mem_u32(0x80175A70));  // the CPU
    if (s->state == 138) {
        u32 b = mem_u32(0x8016D0A0);
        s32 q = mem_s16(b + 0x40);  // its ring quarter
        if (130.0 < (f64)mem_f32(b + 0x74 + 4u * (u32)q)) {  // distance to that corner
            Vec3 corner;
            corner.x = mem_f32(0x80153BF0 + 8u * (u32)q);
            corner.y = 0.0f;  // ? the original leaves this stack word unset; the callee does not read it
            corner.z = mem_f32(0x80153BF4 + 8u * (u32)mem_s16(b + 0x40));
            Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
            s32 dir = func_8013F5B0(&sp, &corner);  // dir8_to
            b = mem_u32(0x8016D0A0);
            mem_w16(b + 0x0C, mem_u16(0x80153C90 + 2u * (u32)dir));  // held: the d-pad bits for that direction
        }
        return;
    }
    if (ai_decide_floor_timeout())
        return;
    if (ai_tag_partner_check())
        return;
    if (ai_tag_help_check())
        return;
    // An armed opponent running at the CPU (No Mercy's ai_vs_runner_armed).
    const Wrestler *o = wrestler_ptr(mem_u32(0x8016C144));
    s32 acted = 0;
    if ((o->flags_ef & 1) && mem_s32(mem_u32(0x8016D0A0) + 0x48) == 2) {
        Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};  // the opponent's point copy
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
        s32 out[4];
        func_8013F880(&op, &sp, out);
        o = wrestler_ptr(mem_u32(0x8016C144));
        if (abs_i(func_8013F67C(out[3], o->facing)) < 170) {
            if (chance_check(mem_s32(mem_u32(0x8016D0A0) + 0x20)))
                ai_set_mode(106);  // ReplyToRunner
            else
                func_8010D4B8(0x801527A4);
            acted = 1;
        }
    }
    if (acted)
        return;
    o = wrestler_ptr(mem_u32(0x8016C144));
    if ((o->flags_ee & 4) && func_800FE1DC())  // No Mercy's ai_decide_change_area
        return;
    if (ai_decide_floor_b())
        return;
    func_800FDB50();  // No Mercy's ai_decide_standing
}

// N64 0x80101A68: a where-class decider. Over-the-top rules send a legal man back (36); then
// ai_decide_tag. With the walk flag (AI block +0x88 0x20), when the CPU may not act, is slot 2 / 3 in
// ring quarter 0, and the opponent is legal and not after it while the opponent's partner (0x801758D8)
// has flags5c 0x10 and +0x82 bit 0x02: the apron walk (70), else nothing. Otherwise, in the opponent's
// ring zone, a skill roll: beyond 160 mode 133; by the opponent's situation: 8 / 11 mode 7, except a 35% roll
// sends a legal man back (36); 17 / 18 mode 6; 15 / 16 / 20 mode 133; else the trait 0x80175AB8 chance
// (0x80152590) for 6, else 133. In another zone without the walk flag: armed (flags_ef 0x01) 36, else
// the trait 0x80175B52 chance (0x801525B0) for 59, else 36.
// No Mercy: ai_decide_apron_vs_apron (0x800F473C). Rewritten: only the over-the-top check and
// ai_decide_tag are the same. No Mercy compares the wrestlers' own ring_zone and chooses between 35 /
// 33 / 56 / 6 / 60 by distance (170) with 30% / 15% rolls and recent-mode checks; this game compares
// the AI block zones (+0x42 / +0x54), has the walk-flag block (wrestler_may_act, slot, quarter, the
// opponent's partner), a situation switch at under 160 and no recent-mode checks.
void ai_decide_apron_vs_apron() {
    Wrestler *s = wrestler_ptr(mem_u32(0x80175A70));  // the CPU
    if ((g_match_rules & 0x400) && (s->flags_e9 & 0x08)) {
        ai_set_mode(36);
        return;
    }
    if (ai_decide_tag())
        return;
    u32 b = mem_u32(0x8016D0A0);
    if ((mem_u8(b + 0x88) & 0x20) && !wrestler_may_act(s)) {
        u16 slot = (u16)s->slot;
        const Wrestler *o = wrestler_ptr(mem_u32(0x8016C144));
        if ((slot & 2) && mem_s16(b + 0x40) == 0 && (o->flags_e9 & 0x08) && o->opponent != (s16)slot) {
            const Wrestler *op = wrestler_ptr(mem_u32(0x801758D8));  // the opponent's partner
            if ((op->flags5c & 0x10) && ((u16)op->ring_zone & 0x02)) {  // ? +0x82 tested as a flag bit
                if (ai_apron_walk())
                    ai_set_mode(70);
                return;
            }
        }
    }
    b = mem_u32(0x8016D0A0);
    if (mem_s16(b + 0x42) == mem_s16(b + 0x54)) {  // the same ring zone as the opponent
        if (!chance_check(mem_s32(b + 0x20)))
            return;
        b = mem_u32(0x8016D0A0);
        if (!((f64)mem_f32(b + 0x60) < 160.0)) {
            ai_set_mode(133);
            return;
        }
        switch (mem_s32(b + 0x48)) {  // the opponent's situation
        case 8: case 11:
            if (!chance_check(350)) {
                ai_set_mode(7);
                return;
            }
            ai_set_mode((s->flags_e9 & 0x08) ? 36 : 7);
            return;
        case 17: case 18:
            ai_set_mode(6);
            return;
        case 15: case 16: case 20:
            ai_set_mode(133);
            return;
        default:
            if (chance_check(mem_s16(0x80152590 + 2u * (u32)(s32)mem_s8(0x80175AB8))))
                ai_set_mode(6);
            else
                ai_set_mode(133);
            return;
        }
    }
    if (mem_u8(b + 0x88) & 0x20)
        return;
    if (s->flags_ef & 1) {  // armed
        ai_set_mode(36);
        return;
    }
    if (chance_check(mem_s16(0x801525B0 + 2u * (u32)(s32)mem_s8(0x80175B52))))
        ai_set_mode(59);
    else
        ai_set_mode(36);
}

// N64 0x8010325C: a where-class decider (not the ladder decision its name comes from). end_flags 0x01:
// mode 45. Then ai_decide_tag. The walk-flag block of ai_decide_apron_vs_apron (no quarter check here):
// its point's z beyond 270 mode 134, else the apron walk (70), else nothing. Otherwise, unless in
// finisher mode (flags_ee 0x04) or 44 is among the last ten modes, a chance from 0x80152998 by trait
// 0x80175B68 (halved against a down opponent, 15 / 16 / 20) for mode 39. Then the armed-runner check
// (106 / list 0x801527A4), against a finisher-mode opponent sub_800FE1DC, ai_decide_floor_b, else
// sub_800FDB50.
// No Mercy: ai_think (0x800FC810). Not the same function: No Mercy's is the ladder match's prize
// decision (g_objects[6], modes 133-139); nothing of it is here. This one has the shape of ai_decide_floor's
// tail (the armed-runner check, sub_800FE1DC, ai_decide_floor_b, sub_800FDB50).
void ai_think() {
    Wrestler *s = wrestler_ptr(mem_u32(0x80175A70));  // the CPU
    if (s->end_flags & 1) {
        ai_set_mode(45);
        return;
    }
    if (ai_decide_tag())
        return;
    u32 b = mem_u32(0x8016D0A0);
    if ((mem_u8(b + 0x88) & 0x20) && !wrestler_may_act(s)) {
        u16 slot = (u16)s->slot;
        const Wrestler *o = wrestler_ptr(mem_u32(0x8016C144));
        if ((slot & 2) && (o->flags_e9 & 0x08) && o->opponent != (s16)slot) {
            const Wrestler *op = wrestler_ptr(mem_u32(0x801758D8));  // the opponent's partner
            if ((op->flags5c & 0x10) && ((u16)op->ring_zone & 0x02)) {  // ? +0x82 tested as a flag bit
                if (270.0 < (f64)mem_f32(0x8016C198)) {  // z of the CPU's point copy
                    ai_set_mode(134);
                    return;
                }
                if (ai_apron_walk())
                    ai_set_mode(70);
                return;
            }
        }
    }
    b = mem_u32(0x8016D0A0);
    s32 k = (s16)mem_u16(0x80152998 + 2u * (u32)(s32)mem_s8(0x80175B68));
    s32 so = mem_s32(b + 0x48);
    if (so >= 15 && (so < 17 || so == 20))  // the opponent down / lying
        k = k / 2;
    if (!(s->flags_ee & 4)) {
        s32 found = 0;
        u32 hist = 0x8015252C + 20u * (u32)(s32)s->slot;  // this slot's last ten modes
        for (s32 i = 0; i < 10; i++)
            if (mem_s16(hist + 2u * (u32)i) == 44) { found = 1; break; }
        if (!found && chance_check(k)) {
            ai_set_mode(39);
            return;
        }
    }
    // An armed opponent running at the CPU (No Mercy's ai_vs_runner_armed), as in ai_decide_floor.
    const Wrestler *o = wrestler_ptr(mem_u32(0x8016C144));
    s32 acted = 0;
    if ((o->flags_ef & 1) && mem_s32(mem_u32(0x8016D0A0) + 0x48) == 2) {
        Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};  // the opponent's point copy
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
        s32 out[4];
        func_8013F880(&op, &sp, out);
        o = wrestler_ptr(mem_u32(0x8016C144));
        if (abs_i(func_8013F67C(out[3], o->facing)) < 170) {
            if (chance_check(mem_s32(mem_u32(0x8016D0A0) + 0x20)))
                ai_set_mode(106);  // ReplyToRunner
            else
                func_8010D4B8(0x801527A4);
            acted = 1;
        }
    }
    if (acted)
        return;
    o = wrestler_ptr(mem_u32(0x8016C144));
    if ((o->flags_ee & 4) && func_800FE1DC())
        return;
    if (ai_decide_floor_b())
        return;
    func_800FDB50();
}

// N64 0x8010355C: the tag deciders in order (1 when one acted): ai_tag_partner_check,
// ai_tag_help_check, ai_tag_reach_check then ai_tag_reach, and with g_match_type 0x10000 ai_tag_extra.
// No Mercy: ai_decide_tag (0x800F4B30). The ai_tag_extra mask is 0x10000 (No Mercy 0x8000).
s32 ai_decide_tag() {
    if (ai_tag_partner_check())
        return 1;
    if (ai_tag_help_check())
        return 1;
    if (ai_tag_reach_check() && ai_tag_reach())
        return 1;
    if (!(g_match_type & 0x10000))
        return 0;
    return ai_tag_extra() ? 1 : 0;
}

// N64 0x801035DC: whether to switch focus to another wrestler (presses C-right through
// func_801040D0, No Mercy's ai_press_focus_switch; 1 when it pressed). Team play (type 0x100): the
// legal man (flags_e9 0x08) at an opponent neither legal nor in the ring (flags5c 0x08); with flags_e9
// 0x01 and the slot ^ 1 wrestler loaded with flags_e9 / flags_f1 0x02, not the opponent, and no
// partner hold (partner_flags80 0x03); with flags_e9 0x02 at a non-legal opponent whose situation is
// 15, 16 or 20. Otherwise: a finished CPU (end_flags 0x01) switches to anyone else finished or within
// 160; at a finished opponent, off the floor (flags5c 0x20) or beyond 160. Someone else carrying
// (states 0x89 / 0x8B) who is not the partner. Then only in types 0x10400: in 0x400 an opponent in
// state 167 or with flags_f1 0x01; with AI flags 0x40 (not with where-class 0x02) an opponent on the
// floor; then a chance from the first other free wrestler within 160 (1000 unless it faces the CPU,
// 800 when it targets the CPU, else 400; halved against a downed opponent), or 1000 for one on the
// apron within 200 with AI flags 0x40 and the CPU in the ring; rolled beyond 160 of the opponent.
// No Mercy: ai_tag_partner_check (0x800F4BAC). Type bits 0x100 / 0x10400 / 0x400 (No Mercy 0x1000 /
// 0xC000 / 0x4000); no type 0x20000 check before the finished-CPU test; no ai_one_fall_left test; the
// final chance loop runs only inside the 0x10400 block (No Mercy: types 0x8C000, after it); the loop
// does not skip flags_e9 0x04 wrestlers; the downed situations are 15 / 16 / 20 (No Mercy 15 / 16 /
// 19); the partner comes from a global pointer (No Mercy indexes g_wrestlers by self->partner).
s32 ai_tag_partner_check() {
    // The AI's Wrestler pointers are N64 addresses into the wrestler table (0x8016C450).
    auto ptr = [](u32 a) { return &g_wrestlers[(mem_u32(a) - 0x8016C450u) / 788u]; };
    Wrestler *s = ptr(0x80175A70);  // the CPU being updated (No Mercy's g_ai_self)
    Wrestler *o = ptr(0x8016C144);  // its opponent (No Mercy's g_ai_opp)
    u32 blk = mem_u32(0x8016D0A0);  // the CPU's AI block
    // The CPU's copy of its point_120 (No Mercy's A_AI_SELF_POINT); the original passes its address.
    Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
    auto press = []() {
        func_801040D0();  // presses C-right (No Mercy's ai_press_focus_switch)
        return 1;
    };
    if (g_match_type & 0x100) {  // team play
        if ((s->flags_e9 & 8) && !(o->flags_e9 & 8) && !(o->flags5c & 8))
            return press();
        if (s->flags_e9 & 1) {
            s32 k = (s16)(s->slot ^ 1);
            // The original indexes the table (through the pointer at 0x80175A74) without a check.
            if ((u32)k >= 4)
                VP_UNPORTED("slot ^ 1 outside the wrestler table");
            Wrestler *m = &g_wrestlers[k];
            if (wf<s16>(m, 0x18) != -1 && (m->flags_e9 & 2) && (m->flags_f1 & 2) && s->opponent != k &&
                !(s->partner_flags80 & 3))
                return press();
        }
        if (!(s->flags_e9 & 2))
            return 0;
        if (o->flags_e9 & 8)
            return 0;
        s32 so = mem_s32(blk + 0x48);  // the opponent's situation
        if (so == 15 || so == 16 || so == 20)
            return press();
        return 0;
    }
    if (s->end_flags & 1) {
        for (s32 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            if (wf<s16>(w, 0x18) == -1 || w->slot == s->slot || w->slot == o->slot)
                continue;
            if (w->end_flags & 1)
                return press();
            if ((f64)func_8013F880(&sp, &w->point_120, nullptr) < 160.0)
                return press();
        }
        return 0;
    }
    if (o->end_flags & 1) {
        if (!(s->flags5c & 0x20))
            return press();
        if ((f64)mem_f32(blk + 0x60) > 160.0)  // the perceived distance to the opponent
            return press();
    }
    Wrestler *p = ptr(0x80175AA8);  // its partner
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (wf<s16>(w, 0x18) == -1)
            continue;
        if (w->state != 0x89 && w->state != 0x8B)  // carried (No Mercy's RearLiftDefender / CarryDefender here)
            continue;
        if (w->slot == s->slot || w->slot == o->slot)
            return 0;
        if (w->slot != p->slot)
            return press();
        return 0;
    }
    if (!(g_match_type & 0x10400))
        return 0;
    if (g_match_type & 0x400) {
        if (o->state == 167)  // No Mercy's RunIn (163) here
            return press();
        if (o->flags_f1 & 1)
            return press();
    }
    if (mem_u8(blk + 0x88) & 0x40) {  // AI flags 0x40 (No Mercy: over-the-top rules)
        if (mem_u16(blk + 0x8A) & 2)  // where-class
            return 0;
        if (o->flags5c & 0x20)
            return press();
    }
    s32 c = 0;
    for (s32 i = 0; i < 4 && c == 0; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (wf<s16>(w, 0x18) == -1 || w->slot == s->slot || w->slot == o->slot)
            continue;
        if (wf<u8>(w, 0x72) & 3)  // held (No Mercy's flags80 0xC0)
            continue;
        if (w->state != 167 && !(w->flags_f1 & 1) &&
            (f64)func_8013F880(&sp, &w->point_120, nullptr) < 160.0) {
            if (!ai_faced_by(s, w))
                c = 1000;
            else
                c = (w->opponent == s->slot) ? 800 : 400;
            s32 so = mem_s32(blk + 0x48);
            if (so == 15 || so == 16 || so == 20)
                c /= 2;
        }
        if ((f64)func_8013F880(&sp, &w->point_120, nullptr) < 200.0 && (mem_u8(blk + 0x88) & 0x40) &&
            (s->flags5c & 8) && (w->flags5c & 0x10))
            c = 1000;
    }
    if (!((f64)mem_f32(blk + 0x60) > 160.0))
        return 0;
    if (!chance_check(c))
        return 0;
    return press();
}

// N64 0x80103B98: whether to switch focus (C-right through func_801040D0; 1 when it pressed) to help
// in a tag match (type 0x200), not while the opponent is carried (0x89 / 0x8B). Without the
// free-for-all tag rule (0x40): the CPU on the apron (flags5c 0x10), not legal: at a legal opponent in
// the ring with the opponent's partner on the apron in the same zone within 160 (and no partner
// hold); at a non-legal opponent unless it stands on the apron in the same zone within 160 (then only
// with the partner hold). The CPU with flags5c 0x40 and slot bit 0x02, not legal: the same tests with
// 0x50 for the apron, and with the hold (or away from the opponent) only while the partner lacks
// flags5c 0x40. The CPU in the ring: legal, at an opponent on the floor while its partner is not, or a
// non-legal one; at a non-legal opponent off the ring unless its partner is on the floor; in the ring
// when its partner has 0x48. Not legal, at a legal opponent on the floor with its partner 0x48. Then
// (and under rule 0x40) after a skill roll, in the ring with no partner hold and the opponent's partner
// off the floor, beyond 160 of the opponent: a chance from the opponent's partner within 160 (700
// unless it faces the CPU, 500 when it targets the CPU, else 250).
// No Mercy: ai_tag_help_check (0x800F51E4). Type 0x200 (No Mercy 0x2000), legal flags_e9 0x08 (No
// Mercy 0x10), hold partner_flags80 0x03 (No Mercy 0xC0); a whole second apron block for the CPU with
// flags5c 0x40 and slot bit 0x02 that No Mercy does not have; the in-ring tests on the opponent's
// partner use 0x48 (ring or 0x40) where No Mercy tests the ring only.
s32 ai_tag_help_check() {
    auto ptr = [](u32 a) { return &g_wrestlers[(mem_u32(a) - 0x8016C450u) / 788u]; };
    const u32 A_OPP_PARTNER = 0x801758D8;  // Wrestler *: the opponent's partner (No Mercy's A_AI_OPP_PARTNER)
    if (!(g_match_type & 0x200))  // tag match
        return 0;
    Wrestler *o = ptr(0x8016C144);  // the opponent
    if (o->state == 0x89 || o->state == 0x8B)  // carried
        return 0;
    Wrestler *s = ptr(0x80175A70);  // the CPU
    u32 blk = mem_u32(0x8016D0A0);
    Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
    auto press = []() {
        func_801040D0();
        return 1;
    };
    if (!(g_match_rules & 0x40)) {
        // On the apron, not legal.
        if ((s->flags5c & 0x10) && !(s->flags_e9 & 8)) {
            if (o->flags_e9 & 8) {
                if ((o->flags5c & 8) && !(s->partner_flags80 & 3)) {
                    Wrestler *op = ptr(A_OPP_PARTNER);
                    if ((op->flags5c & 0x10) && s->ring_zone == op->ring_zone &&
                        (f64)func_8013F880(&sp, &op->point_120, nullptr) < 160.0)
                        return press();
                }
            } else {
                if (!(o->flags5c & 0x10))
                    return press();
                if (s->ring_zone != o->ring_zone)
                    return press();
                if (!((f64)mem_f32(blk + 0x60) < 160.0))
                    return press();
                if (!(s->partner_flags80 & 3))
                    return 0;
                return press();
            }
        }
        // ? flags5c 0x40 with slot bit 0x02, not legal: a place No Mercy's code has no branch for.
        if ((s->flags5c & 0x40) && (s->slot & 2) && !(s->flags_e9 & 8)) {
            if (o->flags_e9 & 8) {
                if ((o->flags5c & 8) && !(s->partner_flags80 & 3)) {
                    Wrestler *op = ptr(A_OPP_PARTNER);
                    if ((op->flags5c & 0x50) && s->ring_zone == op->ring_zone &&
                        (f64)func_8013F880(&sp, &op->point_120, nullptr) < 160.0)
                        return press();
                }
            } else {
                if ((o->flags5c & 0x50) && s->ring_zone == o->ring_zone && (f64)mem_f32(blk + 0x60) < 160.0) {
                    if (!(s->partner_flags80 & 3))
                        return 0;
                } else if (!(s->partner_flags80 & 3)) {
                    return press();
                }
                if (!(ptr(0x80175AA8)->flags5c & 0x40))  // the partner
                    return press();
            }
        }
        // In the ring.
        if (s->flags5c & 8) {
            if (s->flags_e9 & 8) {
                if (o->flags5c & 0x20) {
                    if (!(ptr(A_OPP_PARTNER)->flags5c & 0x20))
                        return press();
                    if (!(o->flags_e9 & 8))
                        return press();
                    return 0;
                }
                if (!(o->flags_e9 & 8)) {
                    if (!(o->flags5c & 8)) {
                        if (ptr(A_OPP_PARTNER)->flags5c & 0x20)
                            return 0;
                        return press();
                    }
                    if (ptr(A_OPP_PARTNER)->flags5c & 0x48)
                        return press();
                }
            } else if ((o->flags_e9 & 8) && (o->flags5c & 0x20) && (ptr(A_OPP_PARTNER)->flags5c & 0x48)) {
                return press();
            }
        }
    }
    if (!chance_check(mem_s32(blk + 0x20)))  // the CPU's skill
        return 0;
    if (s->partner_flags80 & 3)
        return 0;
    if (!(s->flags5c & 8))
        return 0;
    Wrestler *op = ptr(A_OPP_PARTNER);
    if (op->flags5c & 0x20)
        return 0;
    s32 c = 0;
    if ((f64)func_8013F880(&sp, &op->point_120, nullptr) < 160.0) {
        if (!ai_faced_by(s, op))
            c = 700;
        else
            c = (op->opponent == s->slot) ? 500 : 250;
    }
    if (!((f64)mem_f32(blk + 0x60) > 160.0))
        return 0;
    if (!chance_check(c))
        return 0;
    return press();
}

// N64 0x80104148: whether the tag deciders should run (1). In a tag match (type 0x200): always under
// the free-for-all rule (0x40) or for a man not legal (flags_e9 0x08). Then in team play (type
// 0x100): with flags_e9 0x01 when anyone else loaded has flags_e9 and flags_f1 0x02; with flags_e9
// 0x02 when the CPU has flags_f1 0x02 or anyone else has both.
// No Mercy: ai_tag_reach_check (0x800F5614). Type bits 0x200 / 0x100 (No Mercy 0x2000 / 0x1000) and
// legal flags_e9 0x08 (No Mercy 0x10); otherwise no difference found.
s32 ai_tag_reach_check() {
    Wrestler *s = &g_wrestlers[(mem_u32(0x80175A70) - 0x8016C450u) / 788u];  // the CPU
    if ((g_match_type & 0x200) && ((g_match_rules & 0x40) || !(s->flags_e9 & 8)))
        return 1;
    if (!(g_match_type & 0x100))
        return 0;
    auto other_marked = [s]() {
        for (s32 i = 0; i < 4; i++) {
            Wrestler *w = &g_wrestlers[i];
            if (i == s->slot || wf<s16>(w, 0x18) == -1 || !(w->flags_e9 & 2))
                continue;
            if (w->flags_f1 & 2)
                return true;
        }
        return false;
    };
    if ((s->flags_e9 & 1) && other_marked())
        return 1;
    if (!(s->flags_e9 & 2))
        return 0;
    if (s->flags_f1 & 2)
        return 1;
    return other_marked() ? 1 : 0;
}

// N64 0x801042A4: the tag-team helper (1 when it acted). By ai_tag_position against the partner:
// 1 (apart): only while the partner or the partner's opponent is below 64 health. With AI flag 0x20,
// not free to walk the apron and the partner busy (0x80104A84): on its own team's half (flags5c 0x50,
// z < 300), at an opponent (its partner while legal) on that one's own team's half, mode 131. Then
// with the partner hold (partner_flags80 0x03; with AI flag 0x20 only when free to walk): with 0x01 at
// an opponent not held (+0x72 0x03) a grapple under where-class 0x8001 (beyond 170, else 50% 6 / 1);
// a held one with the CPU and the opponent's partner sharing 0x48, or an unheld one, C-right; else to
// the partner (in the ring: 37 from the floor, 39 with 0x40, else 36; under rule 0x100 on the floor:
// 43 from the ring, 39 / 45 with 0x40, 36 / 42 from the apron by side, else 37; at 0x40: 44 from the
// ring, 37 / 41 from the floor, else 36 / 133). 2-4 (together): with the partner hold. With 0x01 (not
// while the partner is in state 0x88 / 0x8A): at an opponent held 0x02 50 for 4 else C-right; 2: with
// where-class 0x8401, or 0x2000 with the opponent in zone 0 and the CPU's z below the partner's,
// beyond 170 a grapple (51 when the partner is within 512 of the CPU's angle to the opponent), else
// 50% 6 / 1, elsewhere 65% 49 else 51; 4: 50 in another zone, else as 3; 3: with where-class 0x400 a
// grapple beyond 170, else 6 / 1, elsewhere 49 / 51. Without 0x01: at an opponent held 0x01 50 for 4,
// beyond 170 78 unless the opponent's partner is within 130 and 512 of the angle (6), else 6; not
// held, C-right.
// No Mercy: ai_tag_reach (0x800F5770). Modes 131 / 50 / 49 / 51 / 78 / 36 / 37 / 42 / 43 (No Mercy
// 118 / 40 / 39 / 41 / 68 / 33 / 34 / 35 / 36). The apron-walk test also needs flags5c 0x50 and z <
// 300 on both the CPU (its point copy) and the target (No Mercy: location 2 on both). The grapple
// where-class masks are 0x8001 / 0x8401 / 0x400 (No Mercy 1 / 0x101 / 0x100), and 2 adds a 0x2000
// branch on zone 0 and the z order. The shared-ring test is mask 0x48 (No Mercy 1). Heading to a
// partner in the ring has a third choice, 39 with flags5c 0x40; under rule 0x100 (No Mercy 0x4000) a
// partner with flags5c 0x40 gets its own branch (44 / 37 / 41 / 36 / 133), and from the floor 0x40
// gives 39 / 45 by the partner's zone. C-right is ai_press_focus_switch inlined (func_801040D0's code).
s32 ai_tag_reach() {
    auto ptr = [](u32 a) { return &g_wrestlers[(mem_u32(a) - 0x8016C450u) / 788u]; };
    const u32 A_OPP_PARTNER = 0x801758D8;  // Wrestler *: the opponent's partner
    Wrestler *p = ptr(0x80175AA8);  // the partner
    s32 quad = ring_quadrant(p);
    s32 pzone = ring_zone_of(&p->point_120);
    s32 k = ai_tag_position(p->flags5c, quad, pzone);
    Wrestler *s = ptr(0x80175A70);  // the CPU
    Wrestler *o = ptr(0x8016C144);  // the opponent
    u32 blk = mem_u32(0x8016D0A0);
    auto press = []() {
        func_801040D0();  // inlined in the original: the same state 1 / 10 / 82 tests and AI +0x0E = 1
        return 1;
    };
    auto set = [](s32 m) {
        ai_set_mode(m);
        return 1;
    };
    // Beyond 170 the grapple (No Mercy's ai_try_grapple(1)), else 50% mode 6 / 1.
    auto grapple_or = [blk, set]() {
        if ((f64)mem_f32(blk + 0x68) > 170.0) {  // the distance to the opponent
            func_800FE854(1);
            return 1;
        }
        return set(chance_check(500) ? 6 : 1);
    };
    if (k == 1) {
        if (p->health >= 64 && ptr(0x801758D4)->health >= 64)  // the partner's opponent
            return 0;
        if ((mem_u8(blk + 0x88) & 0x20) && !apron_walk_dpad(s->slot) && ai_press_focus_switch() &&
            (s->flags5c & 0x50) && (f64)mem_f32(0x8016C198) < 300.0) {  // the CPU's point copy, z
            bool own_half = (s->slot & 2) ? !(s->ring_zone & 2) : (s->ring_zone & 2) != 0;
            if (own_half) {
                Wrestler *t = (o->flags_e9 & 8) ? ptr(A_OPP_PARTNER) : o;
                if ((t->flags5c & 0x50) && (f64)t->point_120.z < 300.0) {
                    bool its_half = (t->slot & 2) ? !(t->ring_zone & 2) : (t->ring_zone & 2) != 0;
                    if (its_half)
                        return set(131);  // No Mercy's ApronWalkToTag (118) here
                }
            }
        }
        if (!(s->partner_flags80 & 3))
            return 0;
        if ((mem_u8(blk + 0x88) & 0x20) && !apron_walk_dpad(s->slot))
            return 0;
        if (s->partner_flags80 & 1) {
            if (!(wf<u8>(o, 0x72) & 3)) {
                if (mem_u16(blk + 0x8A) & 0x8001)
                    return grapple_or();
            } else if (s->flags5c & ptr(A_OPP_PARTNER)->flags5c & 0x48) {
                return press();
            }
        }
        if (!(wf<u8>(o, 0x72) & 3))
            return press();
        u16 pl = p->flags5c;
        if (pl & 8) {  // the partner in the ring
            u16 sl = s->flags5c;
            if (sl & 0x20)
                return set(37);  // No Mercy's HeadForRingAlternate (34) here
            if (sl & 0x40)
                return set(39);
            return set(36);  // No Mercy's HeadForRing (33) here
        }
        if (!(g_match_rules & 0x100))
            return 0;
        u16 sl = s->flags5c;
        if (pl & 0x20) {  // the partner on the floor
            if (sl & 8)
                return set(43);  // No Mercy's LeaveRingThroughRopes (36) here
            if (sl & 0x40)
                return set(pzone != 0 ? 39 : 45);
            if (sl & 0x10)
                return set(((pzone ^ 2) != s->ring_zone) ? 42 : 36);  // 42: No Mercy's DropOffApron (35)
            return set(37);
        }
        if (!(pl & 0x40))
            return 0;
        if (sl & 8)
            return set(44);
        if (sl & 0x20)
            return set(mem_s16(blk + 0x42) != 0 ? 37 : 41);  // the CPU's own ring zone
        return set(s->ring_zone != 0 ? 36 : 133);
    }
    if (k < 2 || k >= 5)
        return 0;
    u8 pf = s->partner_flags80;
    if (!(pf & 3))
        return 0;
    if (pf & 1) {
        if (p->state == 0x88 || p->state == 0x8A)  // carrying (No Mercy's RearLiftAttacker / CarryAttacker here)
            return 0;
        if (wf<u8>(o, 0x72) & 2)
            return k == 4 ? set(50) : press();  // 50: No Mercy's Run (40) here
        if (k == 2) {
            u16 where = mem_u16(blk + 0x8A);
            if ((where & 0x8401) ||
                ((where & 0x2000) && o->ring_zone == 0 && mem_f32(0x8016C198) < p->point_120.z)) {
                if (!((f64)mem_f32(blk + 0x68) > 170.0))
                    return set(chance_check(500) ? 6 : 1);
                s32 out[4];  // ? the 16-byte buffer the distance call fills; +12 read as the angle
                func_8013F880(&s->point_120, &p->point_120, out);
                if (abs_i(func_8013F67C(out[3], mem_s32(blk + 0x70))) < 512)  // against the angle to the opponent
                    return set(51);  // No Mercy's WalkTowardOpponent (41) here
                func_800FE854(1);
                return 1;
            }
            return set(chance_check(650) ? 49 : 51);  // 49: No Mercy's FetchWeapon (39) here
        }
        if (k == 4 && mem_s16(blk + 0x42) != pzone)
            return set(50);
        if (mem_u16(blk + 0x8A) & 0x400)
            return grapple_or();
        return set(chance_check(500) ? 49 : 51);
    }
    if (!(wf<u8>(o, 0x72) & 1))
        return press();
    if (k == 4)
        return set(50);
    if (!((f64)mem_f32(blk + 0x68) > 170.0))
        return set(6);  // No Mercy's Strike (6)
    Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
    s32 out[4];
    if (!((f64)func_8013F880(&sp, &ptr(A_OPP_PARTNER)->point_120, out) < 130.0))
        return set(78);  // No Mercy's RunInDirection (68) here
    if (abs_i(func_8013F67C(out[3], mem_s32(blk + 0x70))) < 512)
        return set(6);
    return set(78);
}

// N64 0x80104A84: whether the partner is busy: in the ring (flags5c 0x08) and in state 69, in state 73
// at step 5, or in 88 / 102 / 104, with its move's flags 0x600 (the word at 0x800A4ADC in the
// partner's 32-byte move record, 17536 bytes per slot); state 69 always.
// No Mercy: ai_press_focus_switch (0x800F559C) is the wrong pairing: this is No Mercy's
// ai_partner_busy (0x800F5D9C), which it matches with this game's numbers (states 69 / 73 / 88 /
// 102 / 104 for No Mercy's 66 / 70 / 85 / 93 / 95; move records of 32 bytes at 0x800A4ADC, 17536 per slot, No
// Mercy 36 bytes at +0x20, 19728 per slot). This game's ai_press_focus_switch is func_801040D0.
s32 ai_press_focus_switch() {
    Wrestler *p = &g_wrestlers[(mem_u32(0x80175AA8) - 0x8016C450u) / 788u];  // the partner
    if (!(p->flags5c & 8))
        return 0;
    switch (p->state) {
    case 69:
        return 1;
    case 73:
        if (p->state_step != 5)
            return 0;
        break;
    case 88: case 102: case 104:
        break;
    default:
        return 0;
    }
    return (mem_u32(0x800A4ADC + (u32)((s32)p->move_num * 32 + (s32)p->slot * 17536)) & 0x600) ? 1 : 0;
}

// N64 0x80104B3C: with the opponent held (+0x72 0x03) and it or the third wrestler (the first loaded
// one that is neither) below 64 health (1 when it acted): at an opponent held 0x02, not carried
// (0x89 / 0x8B), C-right; else by ai_tag_position against the opponent: 1 to it (in the ring: 37 from
// the floor, 39 with flags5c 0x40, else 36; under rule 0x100 on the floor: 43 from the ring, 39 / 45
// with 0x40 by its zone, 36 / 42 from the apron by side, else 37; at 0x40: 44 from the ring, 37 / 41
// from the floor, else 36 / 133), 2 / 3 beyond 170 mode 78 else 6, 4 run (50).
// No Mercy: ai_tag_extra (0x800F5E5C). Hold bits on +0x72 0x03 / 0x02 (No Mercy flags80 0xC0 / 0x80);
// modes 37 / 36 / 43 / 42 / 78 / 50 (No Mercy 34 / 33 / 36 / 35 / 68 / 40); in the ring a third
// choice 39 with flags5c 0x40; on the floor 0x40 gives 39 / 45 (No Mercy has none); a whole branch for
// an opponent with flags5c 0x40 (44 / 37 / 41 / 36 / 133); rule 0x100 (No Mercy 0x4000). When no third
// wrestler is found the original indexes with a2 as the caller left it (No Mercy starts it at 0).
// C-right is ai_press_focus_switch inlined (func_801040D0's code).
s32 ai_tag_extra() {
    auto ptr = [](u32 a) { return &g_wrestlers[(mem_u32(a) - 0x8016C450u) / 788u]; };
    Wrestler *o = ptr(0x8016C144);  // the opponent
    if (!(wf<u8>(o, 0x72) & 3))  // held (No Mercy's flags80 0xC0)
        return 0;
    Wrestler *s = ptr(0x80175A70);  // the CPU
    s32 third = -1;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (wf<s16>(w, 0x18) == -1 || w->slot == s->slot)
            continue;
        if (w->slot != o->slot) {
            third = i;
            break;
        }
    }
    if (o->health >= 64) {
        // ? With no third wrestler the original indexes with register a2 as its caller left it.
        if ((u32)third >= 4)
            VP_UNPORTED("no third wrestler: index left in a2 by the caller");
        if (g_wrestlers[third].health >= 64)
            return 0;
    }
    if (wf<u8>(o, 0x72) & 2) {
        if (o->state == 0x89 || o->state == 0x8B)
            return 0;
        func_801040D0();  // inlined in the original
        return 1;
    }
    u32 blk = mem_u32(0x8016D0A0);
    s32 m;
    // The opponent's ring quadrant and zone (AI block +0x52 / +0x54).
    switch (ai_tag_position(o->flags5c, mem_s16(blk + 0x52), mem_s16(blk + 0x54))) {
    case 1: {
        u16 ol = o->flags5c;
        if (ol & 8) {
            u16 sl = s->flags5c;
            if (sl & 0x20)
                m = 37;  // No Mercy's HeadForRingAlternate (34) here
            else if (sl & 0x40)
                m = 39;
            else
                m = 36;  // No Mercy's HeadForRing (33) here
            break;
        }
        if (!(g_match_rules & 0x100))
            return 0;
        if (ol & 0x20) {
            u16 sl = s->flags5c;
            if (sl & 8)
                m = 43;  // No Mercy's LeaveRingThroughRopes (36) here
            else if (sl & 0x40)
                m = (mem_s16(blk + 0x54) != 0) ? 39 : 45;
            else if (sl & 0x10)
                m = ((s16)(mem_u16(blk + 0x54) ^ 2) != s->ring_zone) ? 42 : 36;  // 42: No Mercy's DropOffApron (35)
            else
                m = 37;
            break;
        }
        if (!(ol & 0x40))
            return 0;
        u16 sl = s->flags5c;
        if (sl & 8)
            m = 44;
        else if (sl & 0x20)
            m = (mem_s16(blk + 0x42) != 0) ? 37 : 41;  // the CPU's own ring zone
        else
            m = (s->ring_zone != 0) ? 36 : 133;
        break;
    }
    case 2: case 3:
        m = (f64)mem_f32(blk + 0x68) > 170.0 ? 78 : 6;  // No Mercy's RunInDirection (68) / Strike (6)
        break;
    case 4:
        m = 50;  // No Mercy's Run (40) here
        break;
    default:
        return 0;
    }
    ai_set_mode(m);
    return 1;
}

// N64 0x80104E74: how the CPU relates to a wrestler's place for a tag (`loc` its flags5c, `quad` /
// `zone` its ring quadrant and zone): 2 when both have flags5c 0x08 (the ring) or both 0x40. Under
// rule 0x100: from the floor (0x20), at one also on the floor, in the same zone 3 (with the byte at
// 0x800B5D14 equal to 4 and zone 0, only in the same quadrant, else 1), in another zone 4 in the same
// quadrant, else 1; otherwise 1. Without it: 1 at one in the ring; both on the floor, in the same zone
// 1 (with 0x800B5D14 == 4 and zone 0, by the quadrant as below), else 1 in the same quadrant, else 0.
// No Mercy: ai_tag_position (0x800F609C). Location bits 0x08 / 0x20 (No Mercy 1 / 4) and rule 0x100
// (No Mercy 0x4000); a shared flags5c 0x40 also returns 2; in the same zone, with the byte at
// 0x800B5D14 equal to 4 and zone 0, the quadrant decides (3 / 1 under the rule, 1 / 0 without),
// where No Mercy returns 3 / 1 for the same zone outright.
s32 ai_tag_position(u16 loc, s32 quad, s32 zone) {
    u16 sl = g_wrestlers[(mem_u32(0x80175A70) - 0x8016C450u) / 788u].flags5c;  // the CPU's
    u16 both = sl & loc;
    if (both & 8)
        return 2;
    if (both & 0x40)
        return 2;
    if (g_match_rules & 0x100) {
        if (!(sl & 0x20))
            return 1;
        if (!(loc & 0x20))
            return 1;
        u32 blk = mem_u32(0x8016D0A0);
        if (mem_s16(blk + 0x42) != zone)  // the CPU's own ring zone
            return mem_s16(blk + 0x40) == quad ? 4 : 1;  // its own ring quadrant
        if (mem_u8(0x800B5D14) != 4)  // ? a global byte; 4 makes zone 0 need the quadrant too
            return 3;
        if (zone != 0)
            return 3;
        return mem_s16(blk + 0x40) == quad ? 3 : 1;
    }
    if (loc & 8)
        return 1;
    if (!(both & 0x20))
        return 0;
    u32 blk = mem_u32(0x8016D0A0);
    if (mem_s16(blk + 0x42) == zone) {
        if (mem_u8(0x800B5D14) != 4)
            return 1;
        if (zone != 0)
            return 1;
    }
    return mem_s16(blk + 0x40) == quad ? 1 : 0;
}

// N64 0x80104F7C: the legal man on the floor (flags_e9 0x08, flags5c 0x20, not finished: end_flags
// 0x01) heads back in (1 when it set a mode) by the count-out setting (s8 at 0x800A4050). Settings 1
// / 2: once the counts left (g_countout_left) come within 5 of the trait +38 margin (0x801525C8 /
// 0x801525D4 by +38, less 1), under 3 counts mode 37 at once, else a chance of 1000 / margin: with its
// own point beyond z 528 mode 37, else 50% 36 or 37. Setting 0: not with the where-class 0x400 in
// finisher mode (flags_ee 0x04); after its time on the floor (0x80152520, minutes / seconds by slot)
// passes the trait +38 limit (0x801529A4, under rule 0x100 0x801529B4) less 9 seconds, a chance of
// 500 + 50 per second over: mode 36 at 50% (always with the where-class 0x400), else 37.
// No Mercy: ai_decide_floor_timeout (0x800F6154). No arena check (No Mercy needs g_arena below 10);
// the self point's z limit is 528 (No Mercy 530); otherwise the same logic with this game's flags,
// tables and mode numbers (36 / 37 for No Mercy's 33 / 34).
s32 ai_decide_floor_timeout() {
    const Wrestler *s = g_ai_self;
    if (!(s->flags_e9 & 8))  // the legal man
        return 0;
    if (!(s->flags5c & 0x20))  // on the floor
        return 0;
    if (s->end_flags & 1)
        return 0;
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block (No Mercy's A_AI_BLOCK)
    s32 opt = mem_s8(0x800A4050);  // the count-out setting (No Mercy's A_COUNTOUT_OPTION)
    s32 m;
    if (opt == 1 || opt == 2) {
        // the count-out margins by trait +38 (0x80175B68, No Mercy's kTraits[8])
        u32 tab = (opt == 1) ? 0x801525C8u : 0x801525D4u;
        s32 left = mem_s32(0x80175120);  // g_countout_left
        s32 margin = left - (mem_s16(tab + 2 * (s32)mem_s8(0x80175B68)) - 1);
        if (margin >= 5)
            return 0;
        if (margin <= 0)
            margin = 1;
        if (left < 3) {
            m = 37;  // No Mercy's HeadForRingAlternate here
        } else {
            if (!chance_check(1000 / margin))
                return 0;
            if (528.0 < (f64)mem_f32(0x8016C198))  // its own point's z (No Mercy's A_AI_SELF_POINT + 8)
                m = 37;
            else
                m = chance_check(500) ? 36 : 37;  // No Mercy's HeadForRing / HeadForRingAlternate here
        }
    } else if (opt == 0) {
        if ((mem_u16(b + 0x8A) & 0x400) && (s->flags_ee & 4))  // where-class 0x400 (No Mercy's 0x100), finisher mode
            return 0;
        // the floor time limits (minutes, seconds, frames) by trait +38
        u32 lim = ((g_match_rules & 0x100) ? 0x801529B4u : 0x801529A4u) + 3 * (s32)mem_s8(0x80175B68);
        u32 t = 0x80152520u + 3 * (s32)g_ai_self->slot;  // time on the floor (No Mercy's A_AI_FLOOR_TIME)
        s32 over = (mem_s8(t + 1) - mem_s8(lim + 1)) + 60 * (mem_s8(t) - mem_s8(lim));
        if (over < -9)
            return 0;
        if (!chance_check(over * 50 + 500))
            return 0;
        m = chance_check((mem_u16(b + 0x8A) & 0x400) ? 1000 : 500) ? 36 : 37;
    } else {
        return 0;
    }
    ai_set_mode(m);
    return 1;
}

// N64 0x801052C0: 1 when the trait picked by the opponent's situation and perceived health is 2:
// against a downed opponent (situation 15) the byte at 0x8016D0A4 below 100 health, 0x80174EF0
// otherwise; else 0x8016C050 below 100, 0x8016C148 otherwise (No Mercy's traits +31 / +30 / +26 / +25
// by place).
// No Mercy: ai_trait_flag2 (0x800F64AC). No difference found.
s32 ai_trait_flag2() {
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block
    s32 t;
    if (mem_s32(b + 0x48) == 15) {  // the opponent's situation
        if (mem_s16(b + 0x4C) < 100)  // the opponent's health, perceived
            t = mem_s8(0x8016D0A4);  // No Mercy's trait +31
        else
            t = mem_s8(0x80174EF0);  // No Mercy's trait +30
    } else {
        if (mem_s16(b + 0x4C) < 100)
            t = mem_s8(0x8016C050);  // No Mercy's trait +26
        else
            t = mem_s8(0x8016C148);  // No Mercy's trait +25
    }
    return t == 2 ? 1 : 0;
}

// N64 0x801055CC: from the apron at an opponent on the floor below the same ring side (1 when it
// set a mode). Not as the legal man under 4 counts while a count-out setting is on, nor with the
// opponent beyond z 528, nor on different ring zones. The gap is the difference of the two points
// along the side: x on even zones, the second component (y, as written) on odd ones. Against a down /
// dazed / lying opponent (15, 16, 20): beyond 300, with the opponent down longer than a tenth of the
// gap and the long-dive move bit (attrs +0x34 0x10000), mode 99; within 150 the near dive (mode 97,
// attrs +0x34 0x8000) when the opponent is within 215 of the ring's centre line on x or on the
// second component; else only when it stays down longer than a fifth of the gap. Otherwise beyond 300
// mode 99 with that bit, within 150 mode 97 as above. Last, mode 97 as above.
// No Mercy: ai_decide_apron_jump (0x800F6798). The count-out test is the setting byte (0x800A4050)
// being non-zero where No Mercy tests bit 0x01 of its setting; the z limit is 528 (No Mercy 530); the
// lying situation is 20 (No Mercy 19); modes 99 / 97 (No Mercy 88 / 87); the move bits are at attrs
// +0x34 (No Mercy +0x38), same masks.
s32 ai_decide_apron_jump() {
    if ((g_ai_self->flags_e9 & 8) && mem_s8(0x800A4050) != 0 && mem_s32(0x80175120) < 4)  // g_countout_left
        return 0;
    if (528.0 < (f64)mem_f32(0x80175B48))  // the opponent's point's z (No Mercy's A_AI_OPP_POINT + 8)
        return 0;
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block
    s16 zone = mem_s16(b + 0x42);  // its own ring zone
    if (zone != mem_s16(b + 0x54))  // the opponent's ring zone
        return 0;
    // its own point (0x8016C190) and the opponent's (0x80175B40): x on even zones, +4 on odd ones
    f32 gap;
    if (zone & 1)
        gap = absf(mem_f32(0x8016C194) - mem_f32(0x80175B44));
    else
        gap = absf(mem_f32(0x8016C190) - mem_f32(0x80175B40));
    s32 so = mem_s32(b + 0x48);  // the opponent's situation
    if (so >= 15 && (so < 17 || so == 20)) {
        if (300.0 < (f64)gap) {
            if ((f64)gap * 0.1 < (f64)mem_s16(b + 0x50) && (mem_u32(g_ai_self->attrs + 0x34) & 0x10000)) {  // down time, perceived
                ai_set_mode(99);  // No Mercy's RunningAttack here
                return 1;
            }
        } else if ((f64)gap < 150.0) {
            if (mem_u32(g_ai_self->attrs + 0x34) & 0x8000) {
                if ((f64)absf(mem_f32(0x80175B40)) < 215.0 || (f64)absf(mem_f32(0x80175B44)) < 215.0) {
                    ai_set_mode(97);  // No Mercy's WalkToOpponentZoneAxis here
                    return 1;
                }
            }
        }
        if (!((f64)gap * 0.2 < (f64)mem_s16(mem_u32(0x8016D0A0) + 0x50)))
            return 0;
    } else if (300.0 < (f64)gap) {
        if (mem_u32(g_ai_self->attrs + 0x34) & 0x10000) {
            ai_set_mode(99);
            return 1;
        }
    } else if ((f64)gap < 150.0) {
        if (!(mem_u32(g_ai_self->attrs + 0x34) & 0x8000))
            return 0;
        if ((f64)absf(mem_f32(0x80175B40)) < 215.0 || (f64)absf(mem_f32(0x80175B44)) < 215.0) {
            ai_set_mode(97);
            return 1;
        }
    }
    if (!(mem_u32(g_ai_self->attrs + 0x34) & 0x8000))
        return 0;
    if ((f64)absf(mem_f32(0x80175B40)) < 215.0 || (f64)absf(mem_f32(0x80175B44)) < 215.0) {
        ai_set_mode(97);
        return 1;
    }
    return 0;
}

// N64 0x80105B5C: close quarters when the opponent is working on the CPU (its opponent is the CPU).
// The trait chance tc = the trait +36 value (0x80152A98) x the trait +37 rate (f32 at 0x80152A84),
// in f32. A running opponent (flags78 0x40) within 170 on a skill roll: tc for mode 52, else 24.
// Otherwise by the perceived distance: beyond 200 30% func_800FE854(2), else the list 0x801529D0;
// 175-200 tc picks the list 0x80152A1C, else 0x801529F0; within 175 a losing CPU (levels 5-6, the
// opponent flags_e9 0x04 and 41+ healthier) the list 0x80152A70, else a roll on (skill + own spirit)
// x 1.2 x the trait +37 rate x the trait +36 value: list 0x80152A5C, else 0x80152A48.
// No Mercy: ai_decide_close (0x800F6D30). The trait lookups and the losing-CPU test are inlined
// (No Mercy calls ai_trait_s16 / ai_trait_f32 / ai_losing_boost); the losing test reads the
// opponent's flags_e9 0x04 (No Mercy 0x08); modes 52 / 24 (No Mercy 42 / 21); the close roll's chance
// is computed before the losing test (no effect).
void ai_decide_close() {
    // trait +36 at 0x80175B69, trait +37 at 0x80175AB8 (No Mercy's kTraits[6] / [7])
    s32 tc = (s32)((f32)mem_s16(0x80152A98u + 2 * (s32)mem_s8(0x80175B69)) *
                   mem_f32(0x80152A84u + 4 * (s32)mem_s8(0x80175AB8)));
    const Wrestler *o = g_ai_opp;
    if (o->opponent != g_ai_self->slot)
        return;
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block
    if ((o->flags78 & 0x40) && chance_check(mem_s32(b + 0x20)) && (f64)mem_f32(b + 0x60) < 170.0) {  // skill, perceived distance
        if (chance_check(tc))
            ai_set_mode(52);  // No Mercy's GrappleEvade here
        else
            ai_set_mode(24);  // No Mercy's PressLButton here
        return;
    }
    f64 d = (f64)mem_f32(b + 0x60);
    u32 list;
    if (200.0 < d) {
        if (chance_check(300)) {
            func_800FE854(2);  // No Mercy's ai_try_grapple
            return;
        }
        list = 0x801529D0;
    } else if (175.0 < d) {
        list = chance_check(tc) ? 0x80152A1C : 0x801529F0;
    } else {
        s32 c = (s32)((f64)(mem_s32(b + 0x20) + mem_s16(b + 0x3E)) * 1.2 *  // skill + its own spirit, perceived
                      (f64)mem_f32(0x80152A84u + 4 * (s32)mem_s8(0x80175AB8)));
        s32 lvl = mem_s32(b + 0x1C);  // CPU level
        if (lvl < 7 && lvl >= 5 && (g_ai_opp->flags_e9 & 4) && mem_s16(b + 0x4C) - mem_s16(b + 0x3C) >= 41) {
            list = 0x80152A70;
        } else {
            list = chance_check(c * mem_s16(0x80152A98u + 2 * (s32)mem_s8(0x80175B69))) ? 0x80152A5C : 0x80152A48;
        }
    }
    func_8010D4B8(list);  // No Mercy's ai_pick_mode_weighted
}

// N64 0x80105DD0: when the opponent works on the CPU. Against a running shoulder block (state 0x07)
// the trait +35 chance (0x80152AEC; x 1.3 below 100 perceived health, else x 1.15): mode 57, else 56.
// Beyond 200: the trait +35 chance (0x80152AEC with attrs +0x30 0x04, else 0x80152AF4) x the trait
// +37 rate (0x80152AD8), in f32: the list 0x80152AB8, else 20% func_800FE854(2), else the list
// 0x80152AA0. Closer: 101+ healthier (not level 6) a 60% wait (35); then a roll on (skill + own
// spirit) x 1.2 x the trait +37 rate (x 1.2 against states 35 / 38, x 1.35 against 39; 1000 for a
// losing CPU): the trait +35 chance (0x80152AEC with attrs +0x30 0x04 or against an armed opponent,
// else 0x80152AF4) for 57, else 56.
// No Mercy: ai_decide_opponent_focused (0x800F6FA4). New here: the CPU's attrs +0x30 bit 0x04 picks
// the first trait +35 table (No Mercy's +1028, its armed-opponent table) both for the far chance
// (No Mercy always +1036 there) and for the final block chance; the trait lookups and the losing test
// are inlined, the latter on the opponent's flags_e9 0x04 (No Mercy 0x08); modes 57 / 56 / 35 (No
// Mercy 47 / 46 / 32).
void ai_decide_opponent_focused() {
    const Wrestler *s = g_ai_self;
    const Wrestler *o = g_ai_opp;
    if (o->opponent != s->slot)
        return;
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block
    // trait +35 at 0x80175140, trait +37 at 0x80175AB8 (No Mercy's kTraits[5] / [7])
    if (o->state == 7) {  // running shoulder block
        s32 v = mem_s16(0x80152AEC + 2 * (s32)mem_s8(0x80175140));
        f64 k = (mem_s16(b + 0x4C) < 100) ? 1.3 : 1.15;  // the opponent's health, perceived
        if (chance_check((s32)((f64)v * k)))
            ai_set_mode(57);  // No Mercy's BlockDive here
        else
            ai_set_mode(56);  // No Mercy's HoldBlock here
        return;
    }
    if (200.0 < (f64)mem_f32(b + 0x60)) {  // perceived distance
        s32 v;
        if (mem_u32(s->attrs + 0x30) & 4)
            v = mem_s16(0x80152AEC + 2 * (s32)mem_s8(0x80175140));
        else
            v = mem_s16(0x80152AF4 + 2 * (s32)mem_s8(0x80175140));
        if (chance_check((s32)((f32)v * mem_f32(0x80152AD8u + 4 * (s32)mem_s8(0x80175AB8))))) {
            func_8010D4B8(0x80152AB8);  // No Mercy's ai_pick_mode_weighted
        } else if (chance_check(200)) {
            func_800FE854(2);  // No Mercy's ai_try_grapple
        } else {
            func_8010D4B8(0x80152AA0);
        }
        return;
    }
    if (mem_s32(b + 0x1C) != 6 && mem_s16(b + 0x3C) - mem_s16(b + 0x4C) >= 101 && chance_check(600)) {
        ai_set_mode(35);  // No Mercy's WaitAndWatch here
        return;
    }
    s32 c = (s32)((f64)(mem_s32(b + 0x20) + mem_s16(b + 0x3E)) * 1.2 *  // skill + its own spirit
                  (f64)mem_f32(0x80152AD8u + 4 * (s32)mem_s8(0x80175AB8)));
    s16 st = g_ai_opp->state;
    if (st == 38 || st == 35)
        c = (s32)((f64)c * 1.2);
    else if (st == 39)
        c = (s32)((f64)c * 1.35);
    s32 lvl = mem_s32(b + 0x1C);  // CPU level
    if (lvl < 7 && lvl >= 5 && (g_ai_opp->flags_e9 & 4) && mem_s16(b + 0x4C) - mem_s16(b + 0x3C) >= 41)
        c = 1000;  // a losing CPU
    if (!chance_check(c))
        return;
    s32 v;
    if ((mem_u32(g_ai_self->attrs + 0x30) & 4) || (g_ai_opp->flags_ef & 1))  // or an armed opponent
        v = mem_s16(0x80152AEC + 2 * (s32)mem_s8(0x80175140));
    else
        v = mem_s16(0x80152AF4 + 2 * (s32)mem_s8(0x80175140));
    if (chance_check(v))
        ai_set_mode(57);
    else
        ai_set_mode(56);
}

// N64 0x801064B0: against an opponent in the corner (21) or rebounding (31). With SPECIAL
// (flags_ee 0x02) at a cornered opponent mode 60. With the weak-opponent plan (s8 at 0x801758D0 by
// slot), by the plan's target bits (AI block +0x8C): 0x2000 (not at an opponent hung upside down,
// frame_flags 0x08; with 0x08 only in finisher mode): 0x400 mode 61; 0x100: beyond 170 mode 50, beyond
// 130 58, else the grapple (1, or with 0x4000 2) when the opponent lies the way 0x10 wants (face down,
// flags8a 0x01, with it; face up without), else 105; without 0x2000 (and 0x08 only in finisher mode):
// 50 / 58 by distance, else 23. Otherwise: armed with trait +38 == 3: beyond 170 a skill roll for list
// 0x80152BBC else 49, within 160 list 0x80152B8C, between 49; against a rebound (31) the trait +37
// chance (0x80152BEC) for 49, else list 0x80152BBC; in finisher mode at an opponent not hanging: 50 /
// 58 by distance, else without the move bits attrs +0x38 0x1800000 30% 23, else list 0x80152B98 with
// attrs +0x30 0x04, else 2. Otherwise: a staying-down opponent (91+) below 40 health with the trait
// +39 chance (0x80152C04) 59; beyond 170 a skill roll picks list 0x80152BBC or 0x80152BC8; beyond 130
// 58; at a hanging opponent the trait +37 time (0x80152BE0) at least its time down picks list
// 0x80152B8C, else 12; with attrs +0x30 0x04 list 0x80152B98; otherwise by the same time and the trait
// +34 chance (0x80152BF8) list 0x80152B8C / 0x80152BB0, or 12 / 2.
// No Mercy: ai_decide_in_ring_main (0x800F75A8). The finisher-mode branch, after its distance checks,
// rolls 30% for 23 only without the move bits (attrs +0x38 0x1800000; No Mercy +0x3C 0x600000) and
// otherwise (new) picks list 0x80152B98 with attrs +0x30 0x04 before falling back to 2; the
// not-finisher branch also (new) picks list 0x80152B98 with attrs +0x30 0x04 before the trait +34
// roll; the 0x100 target bit is tested on the word already read (No Mercy re-reads it); situations
// 21 / 31 (No Mercy 20 / 30); modes 60, 61, 50, 58, 105, 23, 49, 59, 12 for No Mercy's 50, 51, 40, 48,
// 94, 20, 39, 49, 9.
void ai_decide_in_ring_main() {
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block
    if (mem_s32(b + 0x48) == 21 && (g_ai_self->flags_ee & 2)) {  // the opponent's situation; SPECIAL
        ai_set_mode(60);  // No Mercy's ApronWaitAndTaunt here
        return;
    }
    Wrestler *s = g_ai_self;
    if (mem_s8(0x801758D0u + (s32)s->slot) != 0) {  // the weak-opponent plan (No Mercy's 0x8016B718)
        u16 t = mem_u16(b + 0x8C);  // the plan's target bits (No Mercy's AI block +0x84)
        if (t & 0x2000) {
            const Wrestler *o = g_ai_opp;
            if (!(o->frame_flags & 8) && (!(t & 8) || (s->flags_ee & 4))) {
                if (t & 0x400) {
                    ai_set_mode(61);  // No Mercy's RunThenMove here
                    return;
                }
                if (t & 0x100) {
                    f64 d = (f64)mem_f32(b + 0x68);  // the distance
                    if (170.0 < d) {
                        ai_set_mode(50);  // No Mercy's Run here
                        return;
                    }
                    if (130.0 < d) {
                        ai_set_mode(58);  // No Mercy's WalkToDownedOpponent here
                        return;
                    }
                    bool face_down = (o->flags8a & 1) != 0;
                    if (((t & 0x10) != 0) != face_down) {
                        ai_set_mode(105);  // No Mercy's CornerSetUp here
                        return;
                    }
                    if (t & 0x4000)
                        ai_set_mode(2);  // grapple approach
                    else
                        ai_set_mode(1);  // engage
                    return;
                }
            }
        } else if (!(t & 8) || (s->flags_ee & 4)) {
            f64 d = (f64)mem_f32(b + 0x68);
            if (170.0 < d)
                ai_set_mode(50);
            else if (130.0 < d)
                ai_set_mode(58);
            else
                ai_set_mode(23);  // No Mercy's PickUpDownedOpponent here
            return;
        }
    }
    // trait +38 at 0x80175B68, +37 at 0x80175AB8, +39 at 0x80175B52, +34 at 0x8016C440 (No Mercy's
    // kTraits[8] / [7] / [9] / [4])
    if ((g_ai_self->flags_ef & 1) && mem_s8(0x80175B68) == 3) {  // armed
        f64 d = (f64)mem_f32(b + 0x68);
        if (170.0 < d) {
            if (chance_check(mem_s32(b + 0x20)))  // skill
                func_8010D4B8(0x80152BBC);  // No Mercy's ai_pick_mode_weighted
            else
                ai_set_mode(49);  // No Mercy's FetchWeapon here
        } else if (d < 160.0) {
            func_8010D4B8(0x80152B8C);
        } else {
            ai_set_mode(49);
        }
        return;
    }
    if (mem_s32(b + 0x48) == 31) {
        if (chance_check(mem_s16(0x80152BEC + 2 * (s32)mem_s8(0x80175AB8))))
            ai_set_mode(49);
        else
            func_8010D4B8(0x80152BBC);
        return;
    }
    if ((s->flags_ee & 4) && !(g_ai_opp->frame_flags & 8)) {  // finisher mode, the opponent not hanging
        f64 d = (f64)mem_f32(b + 0x68);
        if (170.0 < d) {
            ai_set_mode(50);
            return;
        }
        if (130.0 < d) {
            ai_set_mode(58);
            return;
        }
        if (!(mem_u32(s->attrs + 0x38) & 0x1800000) && chance_check(300)) {
            ai_set_mode(23);
            return;
        }
        if (mem_u32(g_ai_self->attrs + 0x30) & 4)
            func_8010D4B8(0x80152B98);
        else
            ai_set_mode(2);
        return;
    }
    if (mem_s16(b + 0x50) >= 91 && mem_s16(b + 0x4C) < 40 &&  // down time, the opponent's health
        chance_check(mem_s16(0x80152C04 + 2 * (s32)mem_s8(0x80175B52)))) {
        ai_set_mode(59);  // No Mercy's ApronWait here
        return;
    }
    f64 d = (f64)mem_f32(b + 0x68);
    if (170.0 < d) {
        if (chance_check(mem_s32(b + 0x20)))
            func_8010D4B8(0x80152BBC);
        else
            func_8010D4B8(0x80152BC8);
        return;
    }
    if (130.0 < d) {
        ai_set_mode(58);
        return;
    }
    if (g_ai_opp->frame_flags & 8) {  // hung upside down
        if (mem_s16(0x80152BE0 + 2 * (s32)mem_s8(0x80175AB8)) < mem_s16(b + 0x50))
            ai_set_mode(12);  // No Mercy's StrikeThenFollowUp here
        else
            func_8010D4B8(0x80152B8C);
        return;
    }
    if (mem_u32(g_ai_self->attrs + 0x30) & 4) {
        func_8010D4B8(0x80152B98);
        return;
    }
    s32 hold = mem_s16(0x80152BE0 + 2 * (s32)mem_s8(0x80175AB8));
    s32 c = mem_s16(0x80152BF8 + 2 * (s32)mem_s8(0x8016C440));
    s32 down = mem_s16(b + 0x50);
    if (hold < down) {
        if (chance_check(c))
            ai_set_mode(12);
        else
            ai_set_mode(2);
        return;
    }
    if (chance_check(c))
        func_8010D4B8(0x80152B8C);
    else
        func_8010D4B8(0x80152BB0);
}

// N64 0x80106A04: against an opponent on the ropes, 1 when it acted: in the ring (where-class 0x01),
// outside the over-the-top rules (0x400), with the rope-move bit (attrs +0x34 0x400000) 50% mode 77;
// else, the opponent within the list block's reach (+0x58) + 50 of the corner of its quarter
// (0x80153BF0, x / z pairs), mode 76 with the corner bit for the opponent's place (0x100000 with its
// flags5c 0x48; 0x200000 with flags5c 0x20, not in a match type 0x400 under rules 0x404).
// No Mercy: ai_decide_ropes (0x800F7AAC). New here: the floor case gives up in a match type 0x400
// with rules 0x404; the corner table holds x / z pairs (8 bytes, No Mercy 12-byte points through
// A_RING_CORNERS) read by func_8013F880; the move bits are at attrs +0x34 (No Mercy +0x38); the
// list block is at AI block +0x94 (No Mercy +0x8C); the places are flags5c 0x48 / 0x20 (No Mercy
// location 1 / 4); modes 77 / 76 (No Mercy 67 / 66).
s32 ai_decide_ropes() {
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block
    if ((mem_u16(b + 0x8A) & 1) && !(g_match_rules & 0x400) && (mem_u32(g_ai_self->attrs + 0x34) & 0x400000) &&
        chance_check(500)) {
        ai_set_mode(77);  // No Mercy's RunAtCarriedOpponent here
        return 1;
    }
    s32 q = mem_s16(b + 0x52);  // the opponent's ring quarter
    // ? y is left unset by the asm (stack); func_8013F880 reads only x and z.
    Vec3 corner = {mem_f32(0x80153BF0 + 8 * q), 0.0f, mem_f32(0x80153BF4 + 8 * q)};
    Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};  // the opponent's point (No Mercy's A_AI_OPP_POINT)
    f32 dist = func_8013F880(&op, &corner, nullptr);
    if (!((f64)dist < (f64)mem_f32(mem_u32(mem_u32(0x8016D0A0) + 0x94) + 0x58) + 50.0))
        return 0;
    if ((g_ai_opp->flags5c & 0x48) && (mem_u32(g_ai_self->attrs + 0x34) & 0x100000)) {
        ai_set_mode(76);  // No Mercy's RunToCornerAndClimbAlternate here
        return 1;
    }
    if (!(g_ai_opp->flags5c & 0x20))
        return 0;
    if ((g_match_type & 0x400) && (g_match_rules & 0x404))
        return 0;
    if (mem_u32(g_ai_self->attrs + 0x34) & 0x200000) {
        ai_set_mode(76);
        return 1;
    }
    return 0;
}

// N64 0x80106B9C: against a diving opponent working on the CPU: a failed skill roll waits (65).
// More than 380 away the trait +39 chance (0x80152C0C) for 59, else 65. Closer: on the apron
// (flags5c 0x10) 66; a following wrestler (flags_e9 0x01) a skill roll for 55, else 96; against a
// perched opponent (0x0A) with the CPU in the ring (flags5c 0x08) and without attrs +0x30 0x04: within
// 200 of the corner it perches on (AI block +0x74 by its dir), 67; at its step 3, 68; else (and for a
// perched opponent not in the air, act_flags 0x0B) the trait +35 chance (0x80152C14) for 57, else 96.
// No Mercy: ai_decide_wait_or_engage (0x800F7BFC). New here: the corner checks are skipped with the
// CPU's attrs +0x30 bit 0x04; the corner distances are at AI block +0x74 (No Mercy +0x6C); places
// are flags5c 0x10 / 0x08 (No Mercy location 2 / 1); modes 65, 59, 66, 55, 96, 67, 68, 57 for No
// Mercy's 55, 49, 56, 45, 86, 57, 58, 47.
void ai_decide_wait_or_engage() {
    const Wrestler *o = g_ai_opp;
    if (o->opponent != g_ai_self->slot)
        return;
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block
    s32 m;
    if (!chance_check(mem_s32(b + 0x20))) {  // skill
        m = 65;  // No Mercy's LongWait here
    } else if (380.0 < (f64)mem_f32(b + 0x60)) {  // perceived distance
        // trait +39 at 0x80175B52 (No Mercy's kTraits[9])
        m = chance_check(mem_s16(0x80152C0C + 2 * (s32)mem_s8(0x80175B52))) ? 59 : 65;  // 59: No Mercy's ApronWait here
    } else {
        s32 in_air = 1;
        if (g_ai_opp->state == 10)  // turnbuckle perch
            in_air = (g_ai_opp->act_flags & 0xB) != 0;
        const Wrestler *s = g_ai_self;
        u16 loc = s->flags5c;
        if (loc & 0x10) {  // on the apron
            m = 66;  // No Mercy's DodgeDive here
        } else if (s->flags_e9 & 1) {
            m = chance_check(mem_s32(b + 0x20)) ? 55 : 96;  // No Mercy's BackAway / CircleThenBlock here
        } else {
            const Wrestler *op = g_ai_opp;
            bool done = false;
            if (op->state == 10 && (loc & 8) && !(mem_u32(s->attrs + 0x30) & 4)) {
                if ((f64)mem_f32(mem_u32(0x8016D0A0) + 0x74 + 4 * (s32)op->dir) < 200.0) {  // distance to that corner
                    m = 67;  // No Mercy's WalkOutOfCorner here
                    done = true;
                } else if (op->state_step == 3) {
                    m = 68;  // No Mercy's WalkOutOfCornerAlternate here
                    done = true;
                }
            }
            if (!done) {
                m = 96;
                // trait +35 at 0x80175140 (No Mercy's kTraits[5])
                if (in_air && chance_check(mem_s16(0x80152C14 + 2 * (s32)mem_s8(0x80175140))))
                    m = 57;  // No Mercy's BlockDive here
            }
        }
    }
    ai_set_mode(m);
}

// N64 0x80106D68: the far decision (1 when it chose, only beyond 200 perceived). With attrs +0x30
// 0x04, in the ring and SPECIAL (flags_ee 0x02) mode 60. Beyond 250 the trait +39 chance (0x80152C38)
// for 59. An opponent down (15, 16, 20), or the CPU in a meter mode (flags_ee 0x06): the size-class
// chance (0x80152C30 by attrs +0x15 / 3) for 50, else 58. In a tag match (type 0x200, not rule 0x40)
// after the first minute, in the ring, the opponent's partner on the apron (flags5c 0x10), both legal
// (flags_e9 0x08) and the opponent in its own corner's quarter (0 for slots with bit 0x02, else 2): a
// skill roll and the size chance + 450: 75% func_800FE854(1), else 50. Then ai_decide_vs_down_b;
// against a finisher-mode opponent 51; under rule 0x10000 the list 0x80152C1C; beyond 250 in the ring
// the size chance / 5 for 50; else the list 0x80152C1C.
// No Mercy: ai_decide_vs_down (0x800F7DB0). New here: the attrs +0x30 0x04 / in-ring / SPECIAL check
// for mode 60 first, and rule 0x10000 skipping the far run roll straight to the list; the tag test
// uses match type 0x200 (No Mercy 0x2000), flags_e9 0x08 (No Mercy 0x10), the opponent's partner
// pointer at 0x801758D8 (No Mercy &g_wrestlers[opp->partner]) and its flags5c 0x10 (No Mercy
// location 2); the lying situation is 20 (No Mercy 19); modes 60, 59, 50, 58, 51 for No Mercy's 50,
// 49, 40, 48, 41.
s32 ai_decide_vs_down() {
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block
    if (!(200.0 < (f64)mem_f32(b + 0x60)))  // perceived distance
        return 0;
    const Wrestler *s = g_ai_self;
    if ((mem_u32(s->attrs + 0x30) & 4) && (mem_u16(b + 0x8A) & 1) && (s->flags_ee & 2)) {
        ai_set_mode(60);  // No Mercy's ApronWaitAndTaunt here
        return 1;
    }
    // trait +39 at 0x80175B52 (No Mercy's kTraits[9])
    if (250.0 < (f64)mem_f32(b + 0x60) && chance_check(mem_s16(0x80152C38 + 2 * (s32)mem_s8(0x80175B52)))) {
        ai_set_mode(59);  // No Mercy's ApronWait here
        return 1;
    }
    s32 o = mem_s32(b + 0x48);  // the opponent's situation
    if ((u32)(o - 15) < 2 || o == 20) {
        // the size-class chance (attrs +0x15 / 3)
        if (chance_check(mem_s16(0x80152C30 + 2 * (s32)(s8)(mem_s8(g_ai_self->attrs + 0x15) / 3))))
            ai_set_mode(50);  // No Mercy's Run here
        else
            ai_set_mode(58);  // No Mercy's WalkToDownedOpponent here
        return 1;
    }
    if (g_ai_self->flags_ee & 6) {
        if (chance_check(mem_s16(0x80152C30 + 2 * (s32)(s8)(mem_s8(g_ai_self->attrs + 0x15) / 3))))
            ai_set_mode(50);
        else
            ai_set_mode(58);
        return 1;
    }
    s = g_ai_self;
    if (mem_s32(0x80175AAC) > 0 && (g_match_type & 0x200) && !(g_match_rules & 0x40) &&  // g_match_minutes
        (mem_u16(b + 0x8A) & 1) && (g_ai_opp_partner->flags5c & 0x10) && (s->flags_e9 & 8) &&
        (g_ai_opp->flags_e9 & 8) && mem_s16(b + 0x52) == (((u16)g_ai_opp->slot & 2) == 0) * 2 &&
        chance_check(mem_s32(b + 0x20)) &&
        chance_check(mem_s16(0x80152C30 + 2 * (s32)(s8)(mem_s8(g_ai_self->attrs + 0x15) / 3)) + 450)) {
        if (chance_check(750)) {
            func_800FE854(1);  // No Mercy's ai_try_grapple
            return 1;
        }
        ai_set_mode(50);
        return 1;
    }
    if (ai_decide_vs_down_b())
        return 1;
    if (g_ai_opp->flags_ee & 4) {  // the opponent in finisher mode
        ai_set_mode(51);  // No Mercy's WalkTowardOpponent here
        return 1;
    }
    if (!(g_match_rules & 0x10000)) {
        b = mem_u32(0x8016D0A0);
        if (250.0 < (f64)mem_f32(b + 0x60) && (mem_u16(b + 0x8A) & 1) &&
            chance_check((s16)((s16)mem_u16(0x80152C30 + 2 * (s32)(s8)(mem_s8(g_ai_self->attrs + 0x15) / 3)) / 5))) {
            ai_set_mode(50);
            return 1;
        }
    }
    func_8010D4B8(0x80152C1C);  // No Mercy's ai_pick_mode_weighted
    return 1;
}

// N64 0x80107148: both on the floor (1 when it chose; 0 on a failed skill roll or too close). On
// different sides beyond 200 (perceived): both out of the fall (end_flags 0x01) and on opposite
// sides (zone ^ 2) mode 51; unarmed (flags_ef 0x01) the weapon chance (trait +38 table 0x80152C54
// times the size factor 0x80152C80 by attrs +6) for mode 112, else the trait +39 chance
// (0x80152C78) for mode 48; then the +38 chance (0x80152C60) to head for the ring (50% mode 36 /
// 37), the +38 chance (0x80152C6C) to run (50), else the weighted list 0x80152C40. On the same side
// beyond 250: the same without the opposite-sides check and with every chance but the last halved.
// No Mercy: ai_decide_floor_b (0x800F812C). No difference found beyond offsets, addresses and mode
// numbers.
s32 ai_decide_floor_b() {
    // AI block +0x20: skill
    if (!chance_check(mem_s32(blk(0x20))))
        return 0;
    // the weapon chance: trait +38 (0x80175B68) chance times the size factor by attrs +6
    auto weapon = []() {
        return (s16)(s32)((f32)mem_s16(0x80152C54 + 2u * (u32)(s32)mem_s8(0x80175B68)) *
                          mem_f32(0x80152C80 + 4u * (u32)(s32)mem_s8(g_ai_self->attrs + 6)));
    };
    s16 zs = mem_s16(blk(0x42));  // its own ring zone
    s16 zo = mem_s16(blk(0x54));  // the opponent's ring zone
    if (zs != zo) {
        // AI block +0x60: the distance to the opponent, perceived
        if (!((f64)mem_f32(blk(0x60)) > 200.0))
            return 0;
        if ((g_ai_self->end_flags & g_ai_opp->end_flags & 1) && (s16)(zs ^ 2) == zo) {
            ai_set_mode(51);  // No Mercy's WalkTowardOpponent
            return 1;
        }
        if (!(g_ai_self->flags_ef & 1)) {
            if (chance_check(weapon())) {
                ai_set_mode(112);  // No Mercy's WalkToArea (go for a weapon)
                return 1;
            }
            // trait +39 (0x80175B52)
            if (!(g_ai_self->flags_ef & 1) && chance_check(mem_s16(0x80152C78 + 2u * (u32)(s32)mem_s8(0x80175B52)))) {
                ai_set_mode(48);  // No Mercy's TauntUnlessMeterMode
                return 1;
            }
        }
        if (chance_check(mem_s16(0x80152C60 + 2u * (u32)(s32)mem_s8(0x80175B68)))) {
            ai_set_mode(chance_check(500) ? 36 : 37);  // No Mercy's HeadForRing / HeadForRingAlternate
            return 1;
        }
        if (chance_check(mem_s16(0x80152C6C + 2u * (u32)(s32)mem_s8(0x80175B68)))) {
            ai_set_mode(50);  // No Mercy's Run
            return 1;
        }
        func_8010D4B8(0x80152C40);  // No Mercy's ai_pick_mode_weighted
        return 1;
    }
    if (!((f64)mem_f32(blk(0x60)) > 250.0))
        return 0;
    if (!(g_ai_self->flags_ef & 1)) {
        if (chance_check(weapon() / 2)) {
            ai_set_mode(112);  // No Mercy's WalkToArea
            return 1;
        }
        if (!(g_ai_self->flags_ef & 1) && chance_check(mem_s16(0x80152C78 + 2u * (u32)(s32)mem_s8(0x80175B52)) / 2)) {
            ai_set_mode(48);  // No Mercy's TauntUnlessMeterMode
            return 1;
        }
    }
    if (chance_check(mem_s16(0x80152C60 + 2u * (u32)(s32)mem_s8(0x80175B68)) / 2)) {
        ai_set_mode(chance_check(500) ? 36 : 37);  // No Mercy's HeadForRing / HeadForRingAlternate
        return 1;
    }
    if (chance_check(mem_s16(0x80152C6C + 2u * (u32)(s32)mem_s8(0x80175B68)))) {  // not halved
        ai_set_mode(50);  // No Mercy's Run
        return 1;
    }
    func_8010D4B8(0x80152C40);  // No Mercy's ai_pick_mode_weighted
    return 1;
}

// N64 0x80107498: 1 when the ring side beyond the opponent (the CPU's direction to it / 2, ^ 2) is
// more than 60 + 7 x walk speed and under 250 from the CPU: out (when given) gets the side and the
// frames to walk there ((distance - 60) / speed, as s8).
// No Mercy: ai_side_target (0x800F847C). walk_speed is called with (self, 0, 2) where No Mercy
// passes (self, 8); otherwise no difference found.
s32 ai_side_target(s32 *out) {
    f32 speed = walk_speed(g_ai_self, 0, 2);
    f32 lo = (f32)((f64)(speed * 7.0f) + 60.0);
    // N64 0x8016C190 / 0x80175B40: the copies of the CPU's and the opponent's point_120
    // (No Mercy's 0x80159674 / 0x8016B9C0). The original passes their addresses.
    Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
    Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
    s32 side = (func_8013F5B0(&sp, &op) / 2) ^ 2;  // No Mercy's dir8_to
    f32 d = func_8010DB94(side, &sp);              // No Mercy's ai_side_distance
    if (!(lo < d))
        return 0;
    if (!((f64)d < 250.0))
        return 0;
    if (out) {
        out[0] = side;
        out[1] = (s8)(s32)(((f64)d - 60.0) / (f64)speed);
    }
    return 1;
}

// N64 0x801077C4: a move on a downed opponent (1 when it chose): a skill roll; then for the
// opponent's situation 15 (down), 16 or 20 a roll of 50 per mille (500 with the trait at 2: under
// 100 perceived opponent health +31 for 15, +26 otherwise; else +30 / +25); then in finisher mode
// with the ground special (attrs +0x38: 0x1000 for 15, 0x800 otherwise) a corner climb
// (ai_try_corner_climb), else a move from the lists (ai_list_pick_c for 15, ai_list_pick_d).
// No Mercy: ai_decide_vs_down_b (0x800F87A8). The third situation is 20 here (No Mercy 19); the
// special bits are at attrs +0x38 (No Mercy +0x3C) with other values.
s32 ai_decide_vs_down_b() {
    if (!chance_check(mem_s32(blk(0x20))))  // skill
        return 0;
    s32 o = mem_s32(blk(0x48));  // the opponent's situation
    if (o != 15 && o != 16 && o != 20)
        return 0;
    s32 t;
    // AI block +0x4C: the opponent's health, perceived. The original reads it again after picking
    // the >= 100 trait and would redo the pick below 100; the value cannot have changed.
    if (mem_s16(blk(0x4C)) < 100)
        t = (o == 15) ? mem_s8(0x8016D0A4) : mem_s8(0x8016C050);  // traits +31 / +26
    else
        t = (o == 15) ? mem_s8(0x80174EF0) : mem_s8(0x8016C148);  // traits +30 / +25
    if (!chance_check(t == 2 ? 500 : 50))
        return 0;
    o = mem_s32(blk(0x48));
    if (o == 15) {
        if ((g_ai_self->flags_ee & 4) && (mem_u16(g_ai_self->attrs + 0x38) & 0x1000) && ai_try_corner_climb())
            return 1;
        return ai_list_pick_c(g_ai_self->slot) ? 1 : 0;
    }
    if (o == 16 || o == 20) {
        if ((g_ai_self->flags_ee & 4) && (mem_u16(g_ai_self->attrs + 0x38) & 0x800) && ai_try_corner_climb())
            return 1;
        return ai_list_pick_d(g_ai_self->slot) ? 1 : 0;
    }
    return 0;  // ? not reachable: the situation was checked above
}

// N64 0x801079EC: against a downed opponent. With the finish plan's flag (flags8c 0x04)
// ai_finisher_check first. Not in finisher mode: an opponent staying down (perceived time down 61+)
// or in state 49 (the TKO stagger): the trait +39 chance (0x80152C9C; halved with the weak-opponent
// byte) to taunt (59; under match type 0x100 with both in the ring 5% mode 126). Against state 49
// outside finisher mode the trait +37 chance (0x80152C90) for mode 65. Then in the ring with the
// weak-opponent byte ai_decide_finisher. New here: in finisher mode, in the ring or on the cage
// wall (where 0x8401), without bonus_flags 0x04, with attrs +0x38 0xC0000, a finish plan other than
// 0x47 / 0x52 and both perceived healths under 30, the chance func_80107CC4 gives (by the two
// wrestlers' +0x18) for mode 104. Then with SPECIAL (flags_ee 0x02) the taunt (60); else the move
// list (ai_decide_move_list).
// No Mercy: ai_decide_special (0x800F89D0). No Mercy skips the finisher check and the long-wait
// roll under match type 0x100000; this game has no such check. The mode-104 block is new. The
// team-play match bit is 0x100 here (No Mercy 0x1000).
void ai_decide_special() {
    if ((g_ai_self->flags8c & 4) && ai_finisher_check())
        return;
    bool tko_roll = true;
    if (!(g_ai_self->flags_ee & 4)) {
        // AI block +0x50: how long the opponent will stay down, perceived
        if (mem_s16(blk(0x50)) >= 61 || g_ai_opp->state == 49) {
            // trait +39 (0x80175B52); 0x801758D0[slot]: the weak-opponent byte (No Mercy 0x8016B718)
            s32 c = mem_s16(0x80152C9C + 2u * (u32)(s32)mem_s8(0x80175B52));
            if (mem_s8(0x801758D0 + (u32)(s32)g_ai_self->slot))
                c = c / 2;
            if (chance_check(c)) {
                // AI block +0x8A: the where-class, 0x01 both in the ring
                if ((g_match_type & 0x100) && (mem_u16(blk(0x8A)) & 1) && chance_check(50))
                    ai_set_mode(126);  // No Mercy's SpecialMove
                else
                    ai_set_mode(59);  // No Mercy's ApronWait
                return;
            }
        } else {
            tko_roll = false;  // the opponent is not in state 49: the roll below would not run
        }
    }
    // trait +37 (0x80175AB8)
    if (tko_roll && g_ai_opp->state == 49 && !(g_ai_self->flags_ee & 4) &&
        chance_check(mem_s16(0x80152C90 + 2u * (u32)(s32)mem_s8(0x80175AB8)))) {
        ai_set_mode(65);  // No Mercy's LongWait
        return;
    }
    if ((mem_u16(blk(0x8A)) & 1) && mem_s8(0x801758D0 + (u32)(s32)g_ai_self->slot) && ai_decide_finisher())
        return;
    {
        Wrestler *s = g_ai_self;
        if ((mem_u16(blk(0x8A)) & 0x8401) && (s->flags_ee & 4) && !(s->bonus_flags & 4) &&
            (mem_u32(s->attrs + 0x38) & 0xC0000)) {
            // 0x80175130[slot]: the finish plan's move (No Mercy 0x8016B580)
            s32 plan = mem_s32(0x80175130 + 4u * (u32)(s32)s->slot);
            // AI block +0x3C / +0x4C: its own / the opponent's health, perceived
            if (plan != 0x47 && plan != 0x52 && mem_s16(blk(0x3C)) < 30 && mem_s16(blk(0x4C)) < 30 &&
                chance_check(func_80107CC4())) {
                ai_set_mode(104);
                return;
            }
        }
    }
    if (g_ai_self->flags_ee & 2)
        ai_set_mode(60);  // No Mercy's ApronWaitAndTaunt
    else
        ai_decide_move_list();
}

// N64 0x80107D70: the finish plan in the ring (1 when it acted). Armed: hold R (AI block +0x0C =
// 16). New here: in finisher mode without bonus_flags 0x04, a plan of 0x47 / 0x52 goes to mode 104.
// SPECIAL the taunt (60). ai_finisher_check (skipped in finisher mode with flags_ee 0x08 or 150+
// frames of the mode left). Then the plan's move (0x80175130 by slot; none: 0): with the pick-up
// word (AI block +0x8C) a pick-up (ai_try_pick_up); 262 (finisher mode only) and 261 the corner
// climb; 274 ai_try_ground_move(2). Else beyond the perceived reach walk up (58); strikes 209-216
// modes 83, 84, 88, 89, 85, 86, 90, 91; 252 / 254 modes 10 / 11; unless a third party is busy,
// the ground grapples 236-250 (even) through mode 123 with arg 92-95 / 107-110 (236 not when its
// animation's style is 3322 and the CPU is under 70 spirit, perceived).
// No Mercy: ai_decide_finisher (0x800F8C04). The mode-104 plan check, the flags_ee 0x08 skip of
// ai_finisher_check and the plans 252 / 254 (modes 10 / 11) are new; the style is 3322 (No Mercy
// 2843).
s32 ai_decide_finisher() {
    if (g_ai_self->flags_ef & 1)
        mem_w16(blk(0x0C), 16);  // hold R
    {
        Wrestler *s = g_ai_self;
        if ((s->flags_ee & 4) && !(s->bonus_flags & 4)) {
            s32 plan = mem_s32(0x80175130 + 4u * (u32)(s32)s->slot);
            if (plan == 0x47 || plan == 0x52) {
                ai_set_mode(104);
                return 1;
            }
        }
    }
    u8 ee = g_ai_self->flags_ee;
    if (ee & 2) {
        ai_set_mode(60);  // No Mercy's ApronWaitAndTaunt
        return 1;
    }
    if (!(ee & 4) || (!(ee & 8) && g_ai_self->spirit_timer < 150)) {
        if (ai_finisher_check())
            return 1;
    }
    // 0x80175130[slot]: the finish plan's move (No Mercy 0x8016B580)
    if (mem_s32(0x80175130 + 4u * (u32)(s32)g_ai_self->slot) == 0)
        return 0;
    if (mem_u16(blk(0x8C)) && ai_try_pick_up())
        return 1;
    switch (mem_s32(0x80175130 + 4u * (u32)(s32)g_ai_self->slot)) {
    case 262:
        if (!(g_ai_self->flags_ee & 4))
            return 0;
        return ai_try_corner_climb() ? 1 : 0;
    case 261:
        return ai_try_corner_climb() ? 1 : 0;
    case 274:
        return ai_try_ground_move(2) ? 1 : 0;
    default:
        break;
    }
    // AI block +0x84: the distance to the opponent's body; +0x68: the distance to the opponent
    if (mem_f32(blk(0x84)) < mem_f32(blk(0x68))) {
        ai_set_mode(58);  // No Mercy's WalkToDownedOpponent
        return 1;
    }
    s32 m;
    switch (mem_s32(0x80175130 + 4u * (u32)(s32)g_ai_self->slot)) {
    case 209: m = 83; break;  // No Mercy's C-left (or strike) at the downed opponent variants
    case 210: m = 84; break;
    case 211: m = 88; break;
    case 212: m = 89; break;
    case 213: m = 85; break;
    case 214: m = 86; break;
    case 215: m = 90; break;
    case 216: m = 91; break;
    case 252: m = 10; break;  // go-pin variants (mode 8's handler)
    case 254: m = 11; break;
    default: m = -1; break;
    }
    if (m >= 0) {
        ai_set_mode(m);
        return 1;
    }
    if (ai_third_party_active())
        return 0;
    s16 arg;
    switch (mem_s32(0x80175130 + 4u * (u32)(s32)g_ai_self->slot)) {
    case 236: {
        // ? the slot's animation for move 236 (a table at 0x800906B0 + 1096 x slot, entry 236;
        // No Mercy 0x8008FA70) and its style at 0x8016D0B0 (No Mercy 0x8015A700)
        s32 slot = g_ai_self->slot;
        s16 anim = mem_s16(0x80090888 + 1096u * (u32)slot);
        if (mem_s16(0x8016D0B0 + 2u * (u32)(s32)anim) + 8278 == 11600 && mem_s16(blk(0x3E)) < 70)
            return 0;  // AI block +0x3E: its own spirit, perceived
        arg = 92;
        break;
    }
    case 238: arg = 93; break;
    case 240: arg = 94; break;
    case 242: arg = 95; break;
    case 244: arg = 107; break;
    case 246: arg = 108; break;
    case 248: arg = 109; break;
    case 250: arg = 110; break;
    default: return 0;
    }
    ai_set_mode_arg(123, arg);  // No Mercy's CLeftTurningAway
    return 1;
}

// N64 0x80108118: a move on a downed opponent from the CPU's lists, after a skill roll. Which list:
// 40% the trait +30 (opponent health 100+) or +31 (below) level, else a random 0-3; on the floor
// (flags5c 0x60) list 2 is re-rolled to 0, 1 or 3. In finisher mode: with flags_ee 0x08 a pick-up
// (ai_try_pick_up) first; against an opponent below 10 spirit with list 1 and under 90 frames of
// the mode left 10% mode 26, 30% ai_list_pick_b; under 150 frames ai_finisher_check; with 301+
// frames, list 2 and the ground special (attrs +0x38 0x1000) a 20% roll (45% with move 262's flag
// 0x8000) for mode 75; a pick-up. Then unless ai_finisher_check: list 0-3 = ai_list_pick_a / _b /
// _c / ai_try_pick_up.
// No Mercy: ai_decide_move_list (0x800F8F48). The flags_ee 0x08 pick-up in finisher mode is new.
void ai_decide_move_list() {
    if (!chance_check(mem_s32(blk(0x20))))  // skill
        return;
    s32 v = 0;  // ? always set below; the original leaves the register unset on no path
    // AI block +0x4C: the opponent's health, perceived
    if (mem_s16(blk(0x4C)) >= 100)
        v = chance_check(400) ? mem_s8(0x80174EF0) : rand_pool_next() % 4;  // trait +30
    if (mem_s16(blk(0x4C)) < 100)
        v = chance_check(400) ? mem_s8(0x8016D0A4) : rand_pool_next() % 4;  // trait +31
    if ((g_ai_self->flags5c & 0x60) && v == 2) {
        s32 r = rand_pool_next() % 3;
        if (r == 1)
            v = 1;
        else if (r == 0)
            v = 0;
        else if (r == 2)
            v = 3;
    }
    u8 ee = g_ai_self->flags_ee;
    if (ee & 4) {
        if ((ee & 8) && ai_try_pick_up())
            return;
        // AI block +0x4E: the opponent's spirit, perceived
        if (mem_s16(blk(0x4E)) < 10 && v == 1 && g_ai_self->spirit_timer < 90) {
            if (chance_check(100)) {
                ai_set_mode(26);  // No Mercy's GrappleUnlessPickUpMove
                return;
            }
            if (chance_check(300) && ai_list_pick_b(g_ai_self->slot))
                return;
        }
        if (g_ai_self->spirit_timer < 150 && ai_finisher_check())
            return;
        // AI block +0x90: the move set; 8412 = move 262's flag word (32-byte records, +0x1C)
        if (g_ai_self->spirit_timer >= 301 && v == 2 && (mem_u16(g_ai_self->attrs + 0x38) & 0x1000) &&
            chance_check((mem_u32(mem_u32(blk(0x90)) + 8412) & 0x8000) ? 450 : 200)) {
            ai_set_mode(75);  // No Mercy's RunToCornerAndClimb
            return;
        }
        if (ai_try_pick_up())
            return;
    }
    if (ai_finisher_check())
        return;
    switch (v) {
    case 0: ai_list_pick_a(g_ai_self->slot); break;
    case 1: ai_list_pick_b(g_ai_self->slot); break;
    case 2: ai_list_pick_c(g_ai_self->slot); break;
    case 3: ai_try_pick_up(); break;
    default: break;
    }
}

// N64 0x80108478: whether the CPU goes for its finisher (1 when it set a mode): in the ring (where
// 0x01), or with where 0x8400 under rule 0x100; with rule 0x20, both legal (flags_e9 0x08) and the
// opponent's perceived spirit under 81. Armed for it (flags8c 0x04, mode 129, or below 30
// opponent health with flags8c 0x02): mode 27 when ai_finisher_kind says it fits, else mode 123
// with arg 8. Otherwise below 40 opponent health a roll of 100 (200 with time limit option 1) x
// match minutes, the opponent down 90+ frames (perceived; halved under rule 0x80000), its finisher
// heat 30+ or in state 49, then a roll of 20 x heat + 2 x (15 or 25) x minutes (x1.5 with flags8c
// 0x01, again with the weak-opponent byte and flags8c 0x02) for the same choice.
// No Mercy: ai_finisher_check (0x800F9288). The time down is halved under rule 0x80000 (No Mercy
// has no such rule check); the place test is where 0x8401 with rule 0x100 (No Mercy 0x101 with
// 0x4000).
s32 ai_finisher_check() {
    u16 where = mem_u16(blk(0x8A));  // the where-class
    if (!(where & 0x8401))
        return 0;
    if (!(where & 1) && !(g_match_rules & 0x100))
        return 0;
    if (!(g_match_rules & 0x20))
        return 0;
    if (!(g_ai_self->flags_e9 & 8) || !(g_ai_opp->flags_e9 & 8))
        return 0;
    if (!(mem_s16(blk(0x4E)) < 81))  // the opponent's spirit, perceived
        return 0;
    bool armed = (g_ai_self->flags8c & 4) || mem_s32(blk(0x00)) == 129;  // AI block +0: the mode
    if (mem_s16(blk(0x4C)) < 30 && (g_ai_self->flags8c & 2))
        armed = true;
    if (!armed) {
        if (!(mem_s16(blk(0x4C)) < 40))
            return 0;
        // N64 0x8009C1C0: the time limit option; 0x80175AAC: g_match_minutes
        if (!chance_check(mem_s8(0x8009C1C0) == 1 ? 200 * mem_s32(0x80175AAC) : 100 * mem_s32(0x80175AAC)))
            return 0;
        f32 down;
        if (g_match_rules & 0x80000)
            down = (f32)((f64)(f32)mem_s16(blk(0x50)) * 0.5);
        else
            down = (f32)mem_s16(blk(0x50));
        if (!((f64)down > 90.0) && g_ai_opp->finisher_heat < 30 && g_ai_opp->state != 49)
            return 0;
        s32 c;
        if (mem_s8(0x8009C1C0) == 1)
            c = 20 * g_ai_opp->finisher_heat + 2 * (25 * mem_s32(0x80175AAC));
        else
            c = 20 * g_ai_opp->finisher_heat + 2 * (15 * mem_s32(0x80175AAC));
        u16 f8c = g_ai_self->flags8c;
        if (f8c & 1)
            c = (s32)((f64)c * 1.5);
        if (mem_s8(0x801758D0 + (u32)(s32)g_ai_self->slot) && (f8c & 2))  // the weak-opponent byte
            c = (s32)((f64)c * 1.5);
        if (!chance_check(c))
            return 0;
    }
    if (ai_finisher_kind())
        ai_set_mode(27);  // No Mercy's Grapple
    else
        ai_set_mode_arg(123, 8);  // No Mercy's CLeftTurningAway
    return 1;
}

// N64 0x801087D4: whether the finisher fits a downed opponent (flags5c 0x200), 1 on a passed roll.
// The kind: face down (flags8a 0x01) 3 / 7 with the CPU within 1024 of the opponent's facing (AI
// block +0x70), else 1 / 5; face up 0 / 4 within, else 2 / 6 (the higher with flags5c 0x400, the
// opponent sitting). The move for the kind (0x80152CA4) must have the move-set flag 0x200 (32-byte
// records, flags at +0x1C): a roll of 500 (1000 with 0x8000).
// No Mercy: ai_finisher_kind (0x800F95A0). No difference found beyond offsets, masks and the
// move-set record size (32 here, 36 there).
s32 ai_finisher_kind() {
    if (!(g_ai_opp->flags5c & 0x200))
        return 0;
    // AI block +0x70: the angle to the opponent
    bool within = abs_i(func_8013F67C(mem_s32(blk(0x70)), g_ai_opp->facing)) < 1024;
    const Wrestler *o = g_ai_opp;
    bool sit = (o->flags5c & 0x400) != 0;
    s32 k;
    if (o->flags8a & 1)
        k = within ? (sit ? 7 : 3) : (sit ? 5 : 1);
    else
        k = within ? (sit ? 4 : 0) : (sit ? 6 : 2);
    s32 move = mem_s16(0x80152CA4 + 2u * (u32)k);
    u32 f = mem_u32(mem_u32(blk(0x90)) + 32u * (u32)move + 28);  // AI block +0x90: the move set
    if (!(f & 0x200))
        return 0;
    return chance_check((f & 0x8000) ? 1000 : 500) ? 1 : 0;
}

// N64 0x80108AC0: the slot's first CPU list (count 0x8016C020 + 12 x slot, entries 0x80175850 + 32
// x slot); 1 when it set a mode. Not while a third party is busy; beyond the perceived reach walk
// up (58). 40%: with favourites (ai_list_filter), a roll of 1000 (500 when move 252 or 254 has the
// move-set flag 0x8000) picks one, looked up in the pairs at 0x80152CB4 (move, arg) to start mode
// 123 with that arg; failing that, move 252's flag 0x8000 gives mode 10, move 254's mode 11.
// Otherwise with attrs +0x30 0x4000 50% mode 9, else mode 26.
// No Mercy: ai_list_pick_b (0x800F9894). Here every entry counts (No Mercy counts only 236+
// outside finisher mode), the extra roll before the favourite and the pin modes 10 / 11 / 9 are
// new, and the fallback is always set (No Mercy: mode 23 only). The lists hold 8 entries (No Mercy
// 12).
s32 ai_list_pick_b(s32 slot) {
    if (ai_third_party_active())
        return 0;
    if (mem_f32(blk(0x84)) < mem_f32(blk(0x68))) {
        ai_set_mode(58);  // No Mercy's WalkToDownedOpponent
        return 1;
    }
    s32 n = mem_s16(0x8016C020 + 12u * (u32)slot);
    s32 fav[8], rest[8];
    s32 nf = ai_list_filter(n, fav, rest, 0x80175850 + 32u * (u32)slot);
    if (chance_check(400)) {
        if (nf != 0) {
            // AI block +0x90: the move set; 8092 / 8156: the flag words of moves 252 / 254
            u32 ms = mem_u32(blk(0x90));
            s32 c = 500;
            if (!(mem_u32(ms + 8092) & 0x8000) && !(mem_u32(ms + 8156) & 0x8000))
                c = 1000;
            if (chance_check(c)) {
                s32 move = fav[rand_pool_next() % nf];
                for (s32 i = 0; i < n; i++) {
                    if (move == mem_s16(0x80152CB4 + 4u * (u32)i)) {
                        ai_set_mode_arg(123, mem_s16(0x80152CB6 + 4u * (u32)i));  // No Mercy's CLeftTurningAway
                        return 1;
                    }
                }
            }
        }
        u32 ms = mem_u32(blk(0x90));
        if (mem_u32(ms + 8092) & 0x8000) {
            ai_set_mode(10);  // go-pin variant (mode 8's handler)
            return 1;
        }
        if (mem_u32(ms + 8156) & 0x8000) {
            ai_set_mode(11);  // go-pin variant (mode 8's handler)
            return 1;
        }
    }
    if ((mem_u32(g_ai_self->attrs + 0x30) & 0x4000) && chance_check(500))
        ai_set_mode(9);  // go-pin variant (mode 8's handler)
    else
        ai_set_mode(26);  // No Mercy's GrappleUnlessPickUpMove
    return 1;
}

// N64 0x80108EAC: mode 22 (walk to the opponent and pick it up) unless a third party is busy with
// it; 1 when set.
// No Mercy: ai_try_pick_up (0x800F9C6C). No difference found.
s32 ai_try_pick_up() {
    if (ai_third_party_active())
        return 0;
    ai_set_mode(22);  // No Mercy's WalkToDownedOpponentAndPickUp
    return 1;
}

// N64 0x80108EDC: 1 when another loaded wrestler (not the CPU nor its opponent) going after the same
// opponent is in state 10, 106-107, 122-128 or 130-132 (a run-in, a tag or interference).
// No Mercy: ai_third_party_active (0x800F9C9C). The state set is this game's own (No Mercy 10,
// 97-98, 113-119, 121-123); the loaded check is the s16 at +0x18 (No Mercy's roster_id).
s32 ai_third_party_active() {
    Wrestler *s = g_ai_self;  // N64 0x80175A70: the CPU being updated
    // The original walks the records from the pointer at 0x80175A74 (No Mercy's A_AI_WRESTLERS,
    // the address of g_wrestlers).
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (wf<s16>(w, 0x18) == -1)  // not loaded (No Mercy's roster_id)
            continue;
        if (w->slot == s->slot)
            continue;
        if (w->slot == g_ai_opp->slot)  // N64 0x8016C144: its opponent
            continue;
        if (w->opponent != s->opponent)
            continue;
        s32 st = w->state;
        // 10 the turnbuckle perch; 106-107, 122-128 (0x7A running target move .. 0x80) and
        // 130-132 (0x82 dive ..): numbers from this game's asm.
        if (st == 10 || (st >= 106 && st <= 107) || (st >= 122 && st <= 128) || (st >= 130 && st <= 132))
            return 1;
    }
    return 0;
}

// N64 0x80109354: at a lying or dazed opponent, after a skill roll. A choice 0-2: 40% the trait
// byte 0x8016C148 (opponent health 100+) or 0x8016C050, else random; on the floor or the apron
// (flags5c 0x60) 2 becomes 0 or 1. In finisher mode (flags_ee 0x04): with flags_ee 0x08, beyond 130
// approach (58), opponent situation 20 mode 65, else engage (1) with attrs +0x30 bit 0x04 or the
// grapple approach (2). Without 0x08: spirit_timer 301+, choice 2 and attrs +0x38 bit 0x800 a roll of
// 200 (450 with move 257 a favourite) for mode 75; else beyond 130 mode 58, situation 20 mode 65,
// else a roll (800 with move 70 or 72 a favourite, 500 with attrs +0x38 bit 0x01, both only with
// attrs +0x30 bit 0x04; else 0) for 1, else 2. Otherwise choice 0 func_80109B08, 1 func_80109CF0,
// 2 ai_list_pick_d.
// No Mercy: ai_decide_vs_lying_b (0x800F9FB4). New here: the flags_ee 0x08 branch, and the
// engage roll (No Mercy chance_check(0)); the place test is flags5c 0x60 (No Mercy location 0x04);
// the lying situation is 20 (No Mercy 19); move records are 32 bytes with the flags at +0x1C.
void ai_decide_vs_lying_b() {
    // N64 0x8016D0A0 holds the address of the CPU's AI block (No Mercy's g_ai_blk).
    if (!chance_check(mem_s32(mem_u32(0x8016D0A0) + 0x20)))  // the skill
        return;
    s32 v = 0;  // ? the original leaves it unset; both branches below always set it
    if (mem_s16(mem_u32(0x8016D0A0) + 0x4C) >= 100)  // the opponent's health, perceived
        v = chance_check(400) ? mem_s8(0x8016C148) : rand_pool_next() % 3;  // a trait level (No Mercy attrs +25)
    if (mem_s16(mem_u32(0x8016D0A0) + 0x4C) < 100)
        v = chance_check(400) ? mem_s8(0x8016C050) : rand_pool_next() % 3;  // a trait level (No Mercy attrs +26)
    if ((g_ai_self->flags5c & 0x60) && v == 2) {
        s32 r = rand_pool_next() % 2;
        if (r == 0)
            v = 0;
        else if (r == 1)
            v = 1;
    }
    Wrestler *s = g_ai_self;
    u8 ee = s->flags_ee;
    if (ee & 4) {  // finisher mode
        if (ee & 8) {
            u32 b = mem_u32(0x8016D0A0);
            if ((f64)mem_f32(b + 0x68) > 130.0) {  // the distance to the opponent
                ai_set_mode(58);  // approach_downed
                return;
            }
            if (mem_s32(b + 0x48) == 20) {  // the opponent's situation: lying
                ai_set_mode(65);
                return;
            }
            if (mem_u32(s->attrs + 0x30) & 4)
                ai_set_mode(1);  // engage
            else
                ai_set_mode(2);  // grapple_approach
            return;
        }
        if (v == 2 && s->spirit_timer >= 301 && (mem_u16(s->attrs + 0x38) & 0x800)) {
            // move 257's record flags in the slot's move set (AI block +0x90)
            s32 c = (mem_u32(mem_u32(mem_u32(0x8016D0A0) + 0x90) + 32u * 257u + 0x1C) & 0x8000) ? 450 : 200;
            if (chance_check(c)) {
                ai_set_mode(75);  // run_to_corner_and_climb
                return;
            }
        }
        u32 b = mem_u32(0x8016D0A0);
        if ((f64)mem_f32(b + 0x68) > 130.0) {
            ai_set_mode(58);  // approach_downed
            return;
        }
        if (mem_s32(b + 0x48) == 20) {
            ai_set_mode(65);
            return;
        }
        u32 attrs = g_ai_self->attrs;
        s32 c = 0;
        if (mem_u32(attrs + 0x30) & 4) {
            u32 ms = mem_u32(b + 0x90);  // the slot's move set
            if (mem_u32(ms + 32u * 70u + 0x1C) & 0x8000)  // move 70 a favourite
                c = 800;
            else if (mem_u32(ms + 32u * 72u + 0x1C) & 0x8000)  // move 72 a favourite
                c = 800;
            else if (mem_u16(attrs + 0x38) & 1)
                c = 500;
        }
        if (chance_check(c))
            ai_set_mode(1);  // engage
        else
            ai_set_mode(2);  // grapple_approach
        return;
    }
    switch (v) {
    case 0: func_80109B08(s->slot); break;  // No Mercy's ai_decide_vs_down_far
    case 1: func_80109CF0(s->slot); break;  // No Mercy's ai_decide_vs_down_near
    case 2: ai_list_pick_d(s->slot); break;
    default: break;
    }
}

// N64 0x801096C0: the finish plan against a lying or dazed opponent (1 when it acted). Armed
// (flags_ef 0x01): hold R (0x10). Lying (situation 20): 65, beyond 130 approach (58). In finisher
// mode without bonus_flags 0x04 a plan move 71 or 82 is mode 104. flags_ee 0x02: mode 60. Then the
// plan's move (0x80175130 by slot; none: 0), not with plan bit 0x08 (AI +0x8C) outside finisher mode:
// 257 (finisher mode only) and 256 the corner climb, 252 / 254 the grapple approach (2) or 111 by
// whether the opponent faces the CPU, 105 mode 5, 273 and 275 (finisher mode only)
// ai_try_run_at_dazed_opponent. Else beyond 130 58; by the plan's bits: 0x1000 with AI flags 0x10
// (+0x88) 2 / 1 by 0x4000 when faced, else 111; without the flag move 192 / 194 / 196 / 198 / 104
// modes 14 / 15 / 16 / 17 / 4, 278 ai_try_line_up_on_lying_opponent. 0x2000 with the flag 1 or
// 111. 0x100: with 0x10 (or faced) 2 / 1 by 0x4000, else 111. 0x200: 12.
// No Mercy: ai_decide_vs_lying_c (0x800FA26C). New here: the finisher-mode check of plan moves
// 71 / 82 (mode 104) and the plan moves 252 / 254; the lying situation is 20 (No Mercy 19).
s32 ai_decide_vs_lying_c() {
    Wrestler *s = g_ai_self;
    if (s->flags_ef & 1)
        mem_w16(mem_u32(0x8016D0A0) + 0x0C, 16);  // the AI block's held buttons: R
    u32 b = mem_u32(0x8016D0A0);
    if (mem_s32(b + 0x48) == 20) {  // the opponent's situation: lying
        ai_set_mode((f64)mem_f32(b + 0x68) > 130.0 ? 58 : 65);  // approach_downed / 65
        return 1;
    }
    if ((s->flags_ee & 4) && !(s->bonus_flags & 4)) {
        s32 p = mem_s32(0x80175130 + 4u * (u32)s->slot);  // the slot's plan move (No Mercy 0x8016B580)
        if (p == 0x47 || p == 0x52) {
            ai_set_mode(104);
            return 1;
        }
    }
    u8 ee = s->flags_ee;
    if (ee & 2) {
        ai_set_mode(60);
        return 1;
    }
    if (mem_s32(0x80175130 + 4u * (u32)s->slot) == 0)
        return 0;
    if ((mem_u16(mem_u32(0x8016D0A0) + 0x8C) & 8) && !(ee & 4))
        return 0;
    switch (mem_s32(0x80175130 + 4u * (u32)g_ai_self->slot)) {
    case 256:
        return ai_try_corner_climb() ? 1 : 0;
    case 257:
        if (!(g_ai_self->flags_ee & 4))
            return 0;
        return ai_try_corner_climb() ? 1 : 0;
    case 252:
        ai_set_mode(ai_faced_by(g_ai_self, g_ai_opp) ? 2 : 111);  // grapple_approach / 111
        return 1;
    case 254:
        ai_set_mode(ai_faced_by(g_ai_self, g_ai_opp) ? 111 : 2);
        return 1;
    case 105:
        ai_set_mode(5);
        return 1;
    case 273:
        return ai_try_run_at_dazed_opponent() ? 1 : 0;
    case 275:
        if (!(g_ai_self->flags_ee & 4))
            return 0;
        return ai_try_run_at_dazed_opponent() ? 1 : 0;
    default:
        break;
    }
    b = mem_u32(0x8016D0A0);
    if ((f64)mem_f32(b + 0x68) > 130.0) {
        ai_set_mode(58);  // approach_downed
        return 1;
    }
    u16 t = mem_u16(b + 0x8C);  // the plan's target bits
    s32 m;
    if (t & 0x1000) {
        if (mem_u8(b + 0x88) & 0x10) {  // AI flags: both have the trait
            if (!ai_faced_by(g_ai_self, g_ai_opp))
                m = 111;
            else
                m = (mem_u16(mem_u32(0x8016D0A0) + 0x8C) & 0x4000) ? 2 : 1;
        } else {
            switch (mem_s32(0x80175130 + 4u * (u32)g_ai_self->slot)) {
            case 194: m = 15; break;
            case 104: m = 4; break;   // line_up_and_run_in
            case 192: m = 14; break;  // side_step_and_run
            case 198: m = 17; break;
            case 196: m = 16; break;  // line_up_and_run_in_strike
            case 278: return ai_try_line_up_on_lying_opponent() ? 1 : 0;
            default: return 0;
            }
        }
    } else if (t & 0x2000) {
        if (!(mem_u8(b + 0x88) & 0x10))
            return 0;
        m = ai_faced_by(g_ai_self, g_ai_opp) ? 1 : 111;
    } else if (t & 0x100) {
        if (!(t & 0x10)) {
            if (!ai_faced_by(g_ai_self, g_ai_opp))
                m = 111;
            else
                m = (mem_u16(mem_u32(0x8016D0A0) + 0x8C) & 0x4000) ? 2 : 1;
        } else {
            m = (t & 0x4000) ? 2 : 1;
        }
    } else if (t & 0x200) {
        m = 12;  // strike_follow
    } else {
        return 0;
    }
    ai_set_mode(m);
    return 1;
}

// N64 0x8010A504: splits a slot's move list (count entries of (s16 move, s16 flags)) into the
// favourites (flags 0x01, into fav) and the rest (into rest); returns how many are favourites.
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
    u32 s = (u32)slot;
    mem_w16(0x8016C020 + 12 * s, (u16)ai_list_build(slot, 8, 0x80175850 + 32 * s, 0x80153400));
    mem_w16(0x8016C022 + 12 * s, (u16)ai_list_build(slot, 8, 0x80175AC0 + 32 * s, 0x80153440));
    mem_w16(0x8016C024 + 12 * s, (u16)ai_list_build(slot, 4, 0x8016C150 + 16 * s, 0x80153480));
    mem_w16(0x8016C026 + 12 * s, (u16)ai_list_build(slot, 3, 0x80175818 + 12 * s, 0x801534A0));
    mem_w16(0x8016C028 + 12 * s, (u16)ai_list_build(slot, 4, 0x80174F00 + 16 * s, 0x801534B8));
    mem_w16(0x8016C02A + 12 * s, (u16)ai_list_build(slot, 4, 0x8016C1A0 + 16 * s, 0x801534D8));
}

// N64 0x8010A6A8: a CPU move list from (bit, move) pairs: entries with bit 0, or set in the attrs
// +0x34, as (u16 move, u8 favourite = the move record's flags 0x8000). All `n` pairs are read. The
// count, or -1 in the first entry when none.
// No Mercy: ai_list_build (0x800FB184). The attrs word is +0x34 (No Mercy +0x38); the move sets
// are 0x800A4AC0 + 17536 x slot, 32-byte records with the flags at +0x1C (No Mercy 0x800AA090,
// 19728, 36 bytes, +0x20).
s32 ai_list_build(s32 slot, s32 n, u32 out, u32 pairs) {
    s32 kept = 0;
    u32 at = out;
    for (s32 i = 0; i < n; i++, pairs += 8) {
        u32 bit = mem_u32(pairs);
        if (bit != 0) {
            if ((u32)slot >= 4) VP_UNPORTED("ai_list_build: slot out of range");  // the original does not check
            if (!(mem_u32(g_wrestlers[slot].attrs + 0x34) & bit))
                continue;
        }
        mem_w16(at, (u16)mem_u32(pairs + 4));
        u32 move = mem_u32(pairs + 4);
        mem_w8(at + 2, (mem_u32(0x800A4ADC + 17536u * (u32)slot + 32u * move) & 0x8000) ? 1 : 0);
        at += 4;
        kept++;
    }
    if (!kept)
        mem_w16(out, 0xFFFF);
    return kept;
}

// N64 0x8010A7B0: the slot's plan move (0x80175130) must be allowed by the attrs (the u16 at +0x38
// with kind 1, else the word at +0x34; table 0x80152CE8, 17 entries of (move, mask, kind)), or it
// clears.
// No Mercy: ai_style_lookup (0x800FB2A4). The table has 17 entries here (No Mercy's loop 15); the
// attrs are +0x38 (u16) / +0x34 (No Mercy +0x3C / +0x38).
void ai_style_lookup(s32 slot) {
    u32 fin = 0x80175130 + 4u * (u32)slot;
    for (u32 i = 0; i < 17; i++) {
        u32 e = 0x80152CE8 + 12 * i;
        if (mem_s32(e) != mem_s32(fin))
            continue;
        if ((u32)slot >= 4) VP_UNPORTED("ai_style_lookup: slot out of range");  // the original does not check
        u32 attrs = g_wrestlers[slot].attrs;
        u32 ok = mem_s32(e + 8) == 1 ? (mem_u16(attrs + 0x38) & mem_u32(e + 4)) : (mem_u32(attrs + 0x34) & mem_u32(e + 4));
        if (!ok)
            mem_w32(fin, 0);
        return;
    }
}

// N64 0x8010AA38: whether the legal man w (in the ring by flags5c 0x08, flags_e9 0x08, tag rules)
// wants to tag out, with its partner ready (idle_flags 0x18): a 30% roll when the CPU has lost 51+
// health since it came in (+0x96), or after 2,700 frames in (tag_state) with the partner loaded, on
// the apron (flags5c 0x50) and at point_120.z below 300; only below 90 perceived spirit, not (50%)
// while the opponent is down (situation 15-16 or 20), and with the partner in its team's own quarter
// of the ring (ring_quadrant).
// No Mercy: ai_wants_tag_out (0x800FB4C0). New here: the partner's point_120.z < 300 test; the
// partner comes from the pointer 0x80175AA8 (No Mercy indexes g_wrestlers by the CPU's partner); the
// down situations are 15, 16, 20 (No Mercy 15, 16, 19); masks are this game's (flags5c 0x08 / 0x50,
// flags_e9 0x08, g_match_type 0x200).
s32 ai_wants_tag_out(Wrestler *w) {
    if (!(w->flags5c & 0x08))
        return 0;
    if (!(w->flags_e9 & 0x08))
        return 0;
    if (!(g_match_type & 0x200))
        return 0;
    if (g_match_rules & 0x40)
        return 0;
    if (!(g_ai_partner->idle_flags & 0x18))  // N64 0x80175AA8: the CPU's partner
        return 0;
    s32 want = 0;
    if (abs_i(wf<s16>(g_ai_self, 0x96) - w->health) >= 51) {  // health when it came in (No Mercy's tag_health)
        want = chance_check(300) ? 1 : 0;
    } else if (g_ai_self->tag_state >= 2701) {
        Wrestler *p = g_ai_partner;
        if (wf<s16>(p, 0x18) != -1 && (p->flags5c & 0x50) && (f64)p->point_120.z < 300.0 && chance_check(300))
            want = 1;
    }
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block
    if (mem_s16(b + 0x3E) >= 90)  // its own spirit, perceived
        return 0;
    s32 o = mem_s32(b + 0x48);  // the opponent's situation
    if (o >= 15 && (o < 17 || o == 20) && chance_check(500))
        return 0;
    s32 q = ring_quadrant(g_ai_partner);
    if (g_ai_partner->slot & 2) {
        if (q & 2)
            return 0;
    } else {
        if (!(q & 2))
            return 0;
    }
    return want ? 1 : 0;
}

// N64 0x8010ABE4: 1 when the CPU, not free to walk the apron (apron_walk_dpad), stands on the wrong
// team's ring sides (ring_zone 0-1 for slots 2 / 3, 2-3 for slots 0 / 1) away from its own corner
// (perceived quadrant, AI block +0x40, not 0 / not 2): it walks back along the apron.
// No Mercy: ai_apron_walk (0x800FBEB4). No difference found.
s32 ai_apron_walk() {
    if (apron_walk_dpad(g_ai_self->slot))
        return 0;
    Wrestler *s = g_ai_self;
    s32 z = s->ring_zone;
    if (z < 0)
        return 0;
    if (z < 2) {
        if (!((u16)s->slot & 2))
            return 0;
        return mem_s16(mem_u32(0x8016D0A0) + 0x40) != 0 ? 1 : 0;
    }
    if (z < 4) {
        if ((u16)s->slot & 2)
            return 0;
        return mem_s16(mem_u32(0x8016D0A0) + 0x40) != 2 ? 1 : 0;
    }
    return 0;
}

// N64 0x8010D3BC: ai_set_mode, but mode flag 0x02 instead of 0x01: sets the mode, clears its step
// and timer, notes the opponent's state (+0x56) and sets the flags (+0x88) 0x02 after clearing 0x03.
// No Mercy: ai_set_mode_b (0x800FCEFC). The flags byte is +0x88 (No Mercy +0x80).
void ai_set_mode_b(s32 mode) {
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block (No Mercy's g_ai_blk)
    mem_w32(b + 0x00, (u32)mode);
    mem_w32(b + 0x04, 0);
    mem_w32(b + 0x08, 0);
    mem_w8(b + 0x88, mem_u8(b + 0x88) & 0xFC);
    mem_w16(b + 0x56, (u16)g_ai_opp->state);
    u32 b2 = mem_u32(0x8016D0A0);  // re-read by the original
    mem_w8(b2 + 0x88, mem_u8(b2 + 0x88) | 2);
}

// N64 0x8010D67C: ai_set_mode with an argument: AI block +0 = mode, +0x8E = arg, +4 / +8 (step,
// timer) = 0, +0x56 = the opponent's state, and clears the mode flags 0x03 (+0x88) without setting
// 0x01 as ai_set_mode does.
// No Mercy: ai_set_mode_arg (0x800FD0F0). The block's fields sit at different offsets (the arg at
// +0x8E, No Mercy +0x86; the flags at +0x88, No Mercy +0x80); the block pointer is 0x8016D0A0 and
// the opponent pointer 0x8016C144. Otherwise no difference found.
void ai_set_mode_arg(s32 mode, s16 arg) {
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block (No Mercy's A_AI_BLOCK)
    // The CPU's opponent (No Mercy's g_ai_opp): an N64 pointer into the wrestler records.
    const Wrestler *opp = &g_wrestlers[(mem_u32(0x8016C144) - 0x8016C450) / 788];
    mem_w32(b + 0x00, (u32)mode);         // the mode
    mem_w16(b + 0x8E, (u16)arg);          // the mode's argument (No Mercy's AI_RETURN_MODE)
    mem_w32(b + 0x04, 0);                 // the step
    mem_w32(b + 0x08, 0);                 // the timer
    mem_w16(b + 0x56, (u16)opp->state);   // the opponent's state when the mode was set
    mem_w8(b + 0x88, mem_u8(b + 0x88) & 0xFC);
}

// N64 0x8010D6B4: which quarter of the ring a wrestler's point_120 is in: x > 0: 0 (z > 0) or 1;
// otherwise 3 (z > 0) or 2. The comparisons are 0 < x / 0 < z, so a NaN counts as not above 0.
// No Mercy: ring_quadrant (0x800FD128). No difference found.
s32 ring_quadrant(const Wrestler *w) {
    if (0.0f < w->point_120.x)
        return (0.0f < w->point_120.z) ? 0 : 1;
    return (0.0f < w->point_120.z) ? 3 : 2;
}

// N64 0x8010D714: the CPU's perceived values: own health (cap 0.1) and spirit (0.1), the
// opponent's health (0.3) and spirit (0.2), the distance (+0x68 into +0x60, 0.2), and its own five
// regions (+0x2A4, 0.1); how long the opponent will stay down (its escape counter, 0.3) in states
// 0x18 / 0x34 / 0x35 / 0x37, 60 in state 0x31, else 0. Then the where-class (+0x8A, cleared whole):
// a 4 x 4 grid of its own place (flags5c 0x08 / 0x10 / 0x20 / 0x40) by the opponent's (0x08 / 0x10 /
// 0x20 / none of these): 0x01-0x08 for self 0x08, 0x10-0x80 for 0x10, 0x100-0x800 for 0x20,
// 0x1000-0x8000 for 0x40. Mode flags (+0x88): 0x10 both have attrs +0x30 0x2000 (or only this one,
// with flags_ee 0x04), 0x20 a tag match (type 0x200) without rule 0x40 for a wrestler without
// flags_e9 0x08, 0x40 under type 0x400 with rule 0x400.
// No Mercy: ai_update_perception (0x800FD188). No height-difference reading (No Mercy perceives
// +0x90); the down states are 0x18 / 0x34 / 0x35 / 0x37 and the 60 state 0x31 (No Mercy's own
// numbers differ); the where-class is a different encoding (a full 4 x 4 grid of flags5c bits, the
// word cleared whole instead of keeping 0x1E00); the trait is attrs +0x30 (No Mercy +0x34); the
// illegal-man test is type 0x200 / flags_e9 0x08 (No Mercy 0x2000 / 0x10) and the over-the-top one
// type 0x400 (No Mercy 0x4000). Block offsets: where +0x8A, flags +0x88 (No Mercy +0x82 / +0x80).
void ai_update_perception() {
    // The CPU being updated (0x80175A70, No Mercy's A_AI_SELF) and its opponent (0x8016C144, No
    // Mercy's g_ai_opp): N64 pointers into the wrestler records. The asm re-reads both and the block
    // pointer (0x8016D0A0) after every call; ai_perceive only calls rand_pool_next.
    Wrestler *s = &g_wrestlers[(mem_u32(0x80175A70) - 0x8016C450) / 788];
    Wrestler *o = &g_wrestlers[(mem_u32(0x8016C144) - 0x8016C450) / 788];
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block
    mem_w16(b + 0x3C, (u16)(s32)ai_perceive((f32)s->health, 0.1f));    // own health
    mem_w16(b + 0x4C, (u16)(s32)ai_perceive((f32)o->health, 0.3f));    // the opponent's health
    mem_w16(b + 0x3E, (u16)(s32)ai_perceive((f32)s->spirit, 0.1f));    // own spirit
    mem_w16(b + 0x4E, (u16)(s32)ai_perceive((f32)o->spirit, 0.2f));    // the opponent's spirit
    mem_wf32(b + 0x60, ai_perceive(mem_f32(b + 0x68), 0.2f));          // the distance
    for (s32 k = 0; k < 5; k++)  // its own five body regions (No Mercy's region[])
        mem_wf32(b + 0x28 + 4u * (u32)k, ai_perceive(wf<f32>(s, 0x2A4 + 4u * (u32)k), 0.1f));
    switch (o->state) {  // jump table 0x80156260 on state - 0x18 (0-31)
    case 0x18:
    case 0x34:
    case 0x35:
    case 0x37:
        mem_w16(b + 0x50, (u16)(s32)ai_perceive((f32)o->escape, 0.3f));  // how long it stays down
        break;
    case 0x31:
        mem_w16(b + 0x50, 60);
        break;
    default:
        mem_w16(b + 0x50, 0);
        break;
    }
    mem_w16(b + 0x8A, 0);  // the where-class
    u16 sl = s->flags5c;
    u16 where;
    if (sl & 0x08) {
        u16 ol = o->flags5c;
        if (ol & 0x08)
            where = 0x0001;
        else if (ol & 0x10)
            where = 0x0002;
        else if (ol & 0x20)
            where = 0x0004;
        else
            where = 0x0008;
    } else if (sl & 0x10) {
        u16 ol = o->flags5c;
        if (ol & 0x08)
            where = 0x0010;
        else if (ol & 0x10)
            where = 0x0020;
        else if (ol & 0x20)
            where = 0x0040;
        else
            where = 0x0080;
    } else if (sl & 0x20) {
        u16 ol = o->flags5c;
        if (ol & 0x08)
            where = 0x0100;
        else if (ol & 0x10)
            where = 0x0200;
        else if (ol & 0x20)
            where = 0x0400;
        else
            where = 0x0800;
    } else if (sl & 0x40) {
        u16 ol = o->flags5c;
        if (ol & 0x08)
            where = 0x1000;
        else if (ol & 0x10)
            where = 0x2000;
        else if (ol & 0x20)
            where = 0x4000;
        else
            where = 0x8000;
    } else {
        // ? With none of flags5c 0x08 / 0x10 / 0x20 / 0x40 on itself the original never sets s2 and
        // ORs the caller's s2 (callee-saved; ai_update does not touch it) into +0x8A.
        VP_UNPORTED("self in none of flags5c 0x08/0x10/0x20/0x40: the where-class takes the caller's s2");
    }
    mem_w8(b + 0x88, mem_u8(b + 0x88) & 0xEF);
    mem_w16(b + 0x8A, mem_u16(b + 0x8A) | where);
    u8 f = 0;
    if (mem_u32(s->attrs + 0x30) & 0x2000) {
        f = (u8)((s->flags_ee << 2) & 0x10);
        if (mem_u32(o->attrs + 0x30) & 0x2000)
            f = 0x10;
    }
    mem_w8(b + 0x88, mem_u8(b + 0x88) | f);
    mem_w8(b + 0x88, mem_u8(b + 0x88) & 0xDF);
    if ((g_match_type & 0x200) && !(g_match_rules & 0x40) && !(s->flags_e9 & 0x08))
        mem_w8(b + 0x88, mem_u8(b + 0x88) | 0x20);
    mem_w8(b + 0x88, mem_u8(b + 0x88) & 0xBF);
    if ((g_match_type & 0x400) && (g_match_rules & 0x400))
        mem_w8(b + 0x88, mem_u8(b + 0x88) | 0x40);
}

// N64 0x8010DC6C: the CPU's noisy reading of a value: the error e = value x (1 - skill / 1000),
// at most value x cap; the result value + e x 0.001 x r - e x 0.5 for a random r (rand_pool_next),
// not below 0. A skill-1000 CPU reads exactly. The skill is AI block +0x20. Doubles where the
// original converts.
// No Mercy: ai_perceive (0x800FD6DC). No difference found (the block pointer is 0x8016D0A0).
f32 ai_perceive(f32 value, f32 cap) {
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block
    f32 e = value * (f32)(1.0 - (f64)mem_s32(b + 0x20) * 0.001);
    f32 m = value * cap;
    if (m < e)
        e = m;
    s32 r = rand_pool_next();
    f64 ed = (f64)e;
    f32 out = (f32)((f64)value + ed * 0.001 * (f64)r - ed * 0.5);
    if ((f64)out < 0.0)
        out = 0.0f;
    return out;
}

// N64 0x8010DD50: weighted pick from a list at `table` of 8-byte (s32 threshold, u16 value, pad)
// entries ended by a threshold of -1: a random r (rand_pool_next, drawn always), then the value of
// the first entry whose threshold is not below r; 0 when the list is empty or none qualifies.
// No Mercy: ai_pick_dpad (0x800FD7C0). No difference found.
u16 ai_pick_dpad(u32 table) {
    s32 r = rand_pool_next();
    if (mem_s32(table) == -1)
        return 0;
    while (mem_s32(table) < r) {
        table += 8;
        if (mem_s32(table) == -1)
            return 0;
    }
    return mem_u16(table + 4);
}

// N64 0x8010DF38: mode 0: the choice every frame until a mode is set.
// No Mercy: ai_mode_0_think (0x800FD970). No difference found.
void ai_mode_0_think() { ai_choose_mode(); }

// N64 0x8010F0A8: mode 6, a strike. Step 0: B (0x4000) when the where-class has any of 0x7BFE or it
// holds a weapon (flags_ef 0x01); else a move from the strike list (ai_pick_grapple_move kind 0;
// 4 / 5 against an opponent in situation 21, 5 when its frame_flags has 0x08). Step 1: its own
// strike (situation 8) moves on to step 2, else mode 0; then (the same frame) step 2 once standing
// (situation 1): an opponent in situation 17 / 18, where-class 0x8403, more than 170 away and a
// skill roll: func_800FE854(1) (the grapple try); within 160 a skill roll and 25% strike again (step
// 0); unarmed a skill roll against situation 8 presses R, 11 A or L (50%), and against 1 / 14 goes
// to mode 1; else mode 0.
// No Mercy: ai_mode_6_strike (0x800FE508). Armed it presses B always (No Mercy R under the DQ rule
// g_match_rules 0x2000); the opponent situation for the corner kinds is 21 (No Mercy 20); the
// where-class masks are 0x7BFE / 0x8403 (No Mercy 0xE0FE / 0x103, a different encoding). The mode
// changes are ai_set_mode inlined.
void ai_mode_6_strike() {
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block
    Wrestler *self = &g_wrestlers[(mem_u32(0x80175A70) - 0x8016C450) / 788];  // the CPU
    s32 step = mem_s32(b + 0x04);
    if (step == 0) {
        if ((mem_u16(b + 0x8A) & 0x7BFE) || (self->flags_ef & 1)) {
            mem_w16(b + 0x0C, 0x4000);  // B
        } else {
            s32 kind = 0;
            if (mem_s32(b + 0x48) == 21) {  // the opponent's situation
                const Wrestler *opp = &g_wrestlers[(mem_u32(0x8016C144) - 0x8016C450) / 788];
                kind = (opp->frame_flags & 8) ? 5 : 4;
            }
            mem_w16(b + 0x0C, ai_pick_grapple_move(1, kind, nullptr));
        }
        mem_w32(b + 0x04, (u32)(mem_s32(b + 0x04) + 1));
        return;
    }
    if (step == 1) {
        if (mem_s32(b + 0x24) == 8)  // its own situation: striking
            mem_w32(b + 0x04, 2);
        else
            ai_set_mode(0);  // think (inlined in the original)
    } else if (step != 2) {
        return;
    }
    if (mem_s32(b + 0x24) != 1)  // not standing
        return;
    s32 osit = mem_s32(b + 0x48);
    if (osit < 19 && osit >= 17 && (mem_u16(b + 0x8A) & 0x8403) && 170.0 < (f64)mem_f32(b + 0x60) &&
        chance_check(mem_s32(b + 0x20))) {
        func_800FE854(1);  // the grapple try (No Mercy's ai_try_grapple)
        return;
    }
    if ((f64)mem_f32(b + 0x60) < 160.0) {
        if (chance_check(mem_s32(b + 0x20)) && chance_check(250)) {
            mem_w32(b + 0x04, 0);  // strike again
            return;
        }
        if (!(self->flags_ef & 1) && chance_check(mem_s32(b + 0x20))) {
            s32 o = mem_s32(b + 0x48);
            if (o == 8) {
                mem_w16(b + 0x0C, 0x10);  // R
            } else if (o == 11) {
                mem_w16(b + 0x0C, chance_check(500) ? 0x8000 : 0x20);  // A or L
            } else if (o == 1 || o == 14) {
                ai_set_mode(1);  // engage (inlined in the original)
                return;
            }
        }
    }
    ai_set_mode(0);  // think (inlined in the original)
}

// N64 0x8010F3CC: picks an entry from the CPU's move list of `kind` (kind 0: 0x80153088, 4 entries;
// 1: 0x801530A8, 3; 2: 0x801530C0, 2; 3: 0x801530D0, 4; 4-6: 0x801530F0 / 0x80153100 / 0x80153110,
// 2 each; 7: 0x80153120, 1; 8 bytes an entry: s32 move, u16 buttons, s8 list slot) and returns its
// buttons. With the weak-opponent flag (0x801758D0[slot]) the entry of the planned move
// (0x80175130[slot]); else with flags bit 0x01 a 30% roll for the first whose move record (32 bytes,
// at AI block +0x90) has flag 0x8000 at +0x1C; else, or failing those, a random entry. Flags bit
// 0x02 instead takes the entry whose list slot has the lowest count (+4 of 8-byte entries at AI
// block +0x94; ties 50 / 50). `out_index` gets the entry's list slot.
// No Mercy: ai_pick_grapple_move (0x800FE7C8). A kind outside 0-7 leaves the list and its count
// unset (the No Mercy port uses list 0); with neither the weak flag nor flags bit 0x01 nor 0x02 the
// pick is unset (No Mercy port: 0); the move record is 32 bytes with the flag word at +0x1C, read
// inline (No Mercy ai_move_flags on 36-byte records); the record and count pointers are AI block
// +0x90 / +0x94 (No Mercy +0x88 / +0x8C).
u16 ai_pick_grapple_move(s32 flags, s32 kind, s32 *out_index) {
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
        VP_UNPORTED("kind outside 0-7: the list and count are the caller's s1 / s2");
    }
    const Wrestler *self = &g_wrestlers[(mem_u32(0x80175A70) - 0x8016C450) / 788];  // the CPU
    s32 slot = self->slot;
    s8 weak = mem_s8(0x801758D0 + (u32)slot);  // the weak-opponent flag (No Mercy 0x8016B718)
    s32 pick;
    if (weak != 0 || (flags & 1)) {
        pick = -1;
        if (weak != 0) {
            s32 want = mem_s32(0x80175130 + 4u * (u32)slot);  // the planned move (No Mercy 0x8016B580)
            for (s32 i = 0; i < n; i++) {
                if (want == mem_s32(list + 8u * (u32)i)) {
                    pick = i;
                    break;
                }
            }
        } else if (chance_check(300)) {
            u32 recs = mem_u32(mem_u32(0x8016D0A0) + 0x90);  // the slot's move records (32 bytes)
            for (s32 i = 0; i < n; i++) {
                if (mem_u32(recs + 32u * (u32)mem_s32(list + 8u * (u32)i) + 0x1C) & 0x8000) {
                    pick = i;
                    break;
                }
            }
        }
        if (pick == -1)
            pick = rand_pool_next() % n;
    } else if (!(flags & 2)) {
        // ? Neither branch sets s3 (the pick) and flags bit 0x02 is clear: the original reads the
        // entry at the caller's s3.
        VP_UNPORTED("no weak flag and flags without 0x01 / 0x02: the pick is the caller's s3");
    }
    if (flags & 2) {
        pick = 0;
        for (s32 i = 1; i < n; i++) {
            s8 idx = mem_s8(list + 8u * (u32)i + 6);
            if (idx == -1)
                continue;
            u32 counts = mem_u32(mem_u32(0x8016D0A0) + 0x94);  // per list slot, s16 count at +4
            s16 c = mem_s16(counts + 8u * (u32)(s32)idx + 4);
            if (c < mem_s16(counts + 8u * (u32)(s32)mem_s8(list + 8u * (u32)pick + 6) + 4))
                pick = i;
            if (c == mem_s16(counts + 8u * (u32)(s32)mem_s8(list + 8u * (u32)pick + 6) + 4) && chance_check(500))
                pick = i;
        }
    }
    if (out_index)
        *out_index = mem_s8(list + 8u * (u32)pick + 6);
    return mem_u16(list + 8u * (u32)pick + 4);
}

// N64 0x8010F9D8: mode 12, a strike and a follow-up. Step 0: B. Step 1, while striking (situation
// 8): the next input into +0x10: B when the where-class has 0x200 or (without the weak-opponent
// flag) it holds a weapon; else a move from the strike list (ai_pick_grapple_move kind 1; flags 1
// with the weak-opponent flag, 2 with mode flag 0x02, else 1); then held (+0x0C) and step 2; not
// striking: mode 0. Step 2: while striking in state 0x22 it keeps holding; standing again, against
// an opponent in situation 17 / 18 more than 170 away a 50% roll to try a grapple (func_800FE854(1));
// mode 0 otherwise.
// No Mercy: ai_mode_9_strike_follow (0x800FEC98). Armed it stores B into +0x10 and holds it like the
// other paths (No Mercy stores B / R under the DQ rule into +0x0C and then overwrites it with the
// stale +0x10); the raised-place test is where-class 0x200 (No Mercy 0x80); the mode changes are
// ai_set_mode inlined.
void ai_mode_12_strike_follow() {
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block
    s32 step = mem_s32(b + 0x04);
    if (step == 0) {
        mem_w16(b + 0x0C, 0x4000);  // B
        mem_w32(b + 0x04, (u32)(mem_s32(b + 0x04) + 1));
        return;
    }
    if (step == 1) {
        if (mem_s32(b + 0x24) != 8) {  // not striking
            ai_set_mode(0);  // think (inlined in the original)
            return;
        }
        if (mem_u16(b + 0x8A) & 0x200) {
            mem_w16(b + 0x10, 0x4000);  // the pending input: B
        } else {
            const Wrestler *self = &g_wrestlers[(mem_u32(0x80175A70) - 0x8016C450) / 788];  // the CPU
            if (mem_s8(0x801758D0 + (u32)(s32)self->slot) != 0) {  // the weak-opponent flag
                mem_w16(b + 0x10, ai_pick_grapple_move(1, 1, nullptr));
            } else if (self->flags_ef & 1) {  // holding a weapon
                mem_w16(b + 0x10, 0x4000);
            } else {
                s32 f = (mem_u8(b + 0x88) & 2) ? 2 : 1;
                mem_w16(b + 0x10, ai_pick_grapple_move(f, 1, nullptr));
            }
        }
        mem_w16(b + 0x0C, mem_u16(b + 0x10));
        mem_w32(b + 0x04, (u32)(mem_s32(b + 0x04) + 1));
        return;
    }
    if (step != 2)
        return;
    s32 own = mem_s32(b + 0x24);
    if (own == 1) {
        s32 o = mem_s32(b + 0x48);
        if (o < 19 && o >= 17) {
            if (170.0 < (f64)mem_f32(b + 0x60) && chance_check(500))
                func_800FE854(1);  // the grapple try (No Mercy's ai_try_grapple)
            return;
        }
        ai_set_mode(0);  // think (inlined in the original)
        return;
    }
    if (own == 8) {
        const Wrestler *self = &g_wrestlers[(mem_u32(0x80175A70) - 0x8016C450) / 788];  // the CPU
        if (self->state == 34)  // state 0x22: the strike
            mem_w16(b + 0x0C, mem_u16(b + 0x10));
        return;
    }
    ai_set_mode(0);  // think (inlined in the original)
}

// N64 0x8010FFE0: a direction for evading: 0 / 2 / 4 / 6 for the first of the four side angles
// (0x80153C10) within 170 of the CPU's angle to the opponent (AI block +0x70), else 1 / 3 / 5 / 7
// for the first ring corner (x / z pairs at 0x80153BF0) whose direction from the CPU's point
// (0x8016C190) is within 170 of it; -1 for none.
// No Mercy: ai_evade_direction (0x800FF1B4). The corners are x / z pairs (8 bytes) with the angle
// from func_8013F880's fourth word (No Mercy 12-byte points and angle_to); the angle is at AI block
// +0x70 (No Mercy +0x64), re-read for every test.
s32 ai_evade_direction() {
    for (s32 i = 0; i < 4; i++) {
        s32 a = mem_s32(mem_u32(0x8016D0A0) + 0x70);  // the angle to the opponent
        if (abs_i(func_8013F67C(mem_s32(0x80153C10 + 4u * (u32)i), a)) < 170)  // No Mercy's side_angle
            return 2 * i;
    }
    // The CPU's own copy of its point_120 (No Mercy's A_AI_SELF_POINT).
    Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
    for (s32 i = 0; i < 4; i++) {
        // ? y is left unset by the asm; func_8013F880 reads only x and z.
        Vec3 c = {mem_f32(0x80153BF0 + 8u * (u32)i), 0.0f, mem_f32(0x80153BF4 + 8u * (u32)i)};
        Vec4 rel;  // x dx, y the distance, z dz, w the angle (an s32)
        func_8013F880(&sp, &c, &rel);
        s32 angle;
        std::memcpy(&angle, &rel.w, 4);
        if (abs_i(func_8013F67C(angle, mem_s32(mem_u32(0x8016D0A0) + 0x70))) < 170)
            return 1 + 2 * i;
    }
    return -1;
}

// N64 0x80110CF4: AI mode 18, a partner's decision after a whip or run. Step 0: standing (own
// situation 1), against an opponent rebounding (3) step 1, at 30 wait; own situation 29 wait; else
// mode 0. Step 1: on the floor (flags5c 0x20) mode 0; both in the ring: in team play (match type
// 0x100) or with AI flags 0x40, a running-move trait (attrs +0x30 0x700000) and mode 127 not among
// the last five, the side the opponent is toward more than 260 away and level 2+: 45% (else 15%, or
// 45% with attrs +0x18 == 2) mode 127; with attrs +0x34 0x80000 and a side target: mode 101 at 20%
// (40% with move 278 a favourite, 100% when it is the planned move). Then a running opponent
// (flags86 0x20): in the ring, or with where-class 0x8000 and the opponent facing within 113 of
// 2048, the partner mode (ai_partner_mode, by flags86 0x40), else 0.
// No Mercy: ai_mode_15_partner_decide (0x800FFB98). The partner-distance check (ai_partner_distance,
// mode 16) is gone; the side distance is inlined; the opponent's running test adds the where-class
// 0x8000 / facing branch; the AI block is reached through a pointer (0x8016D0A0) and its fields sit
// at other offsets (flags +0x88, where +0x8A, move set +0x90 with 32-byte entries).
void ai_mode_18_partner_decide() {
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block (No Mercy: g_ai_blk, a fixed block there)
    s32 step = mem_s32(b + 0x04);
    if (step == 0) {
        s32 own = mem_s32(b + 0x24);  // its own situation
        if (own == 1) {
            s32 sit = mem_s32(b + 0x48);  // the opponent's situation
            if (sit == 30)
                return;
            if (sit == 3) {
                mem_w32(b + 0x04, (u32)own);  // step 1
                return;
            }
        } else if (own == 29) {
            return;
        }
        ai_set_mode(0);  // think (inlined ai_set_mode)
        return;
    }
    if (step != 1)
        return;
    Wrestler *s = &g_wrestlers[(mem_u32(0x80175A70) - 0x8016C450u) / 788u];  // the CPU (No Mercy g_ai_self)
    Wrestler *o = &g_wrestlers[(mem_u32(0x8016C144) - 0x8016C450u) / 788u];  // its opponent (No Mercy g_ai_opp)
    if (s->flags5c & 0x20) {  // on the floor (No Mercy location 0x04)
        ai_set_mode(0);  // think (inlined)
        return;
    }
    if (mem_u16(b + 0x8A) & 1) {  // where-class: both in the ring
        if (((g_match_type & 0x100) || (mem_u8(b + 0x88) & 0x40)) && (mem_u32(s->attrs + 0x30) & 0x700000) &&
            (s8)ai_mode_recent(127, 5) == 0) {
            // The CPU's and the opponent's point_120 copies (No Mercy A_AI_SELF_POINT / A_AI_OPP_POINT).
            Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
            Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
            s32 side = func_8013F5B0(&sp, &op) / 2;  // dir8_to / 2
            f32 d;
            switch (side) {  // inlined ai_side_distance
            case 0: d = (f32)(230.0 - (f64)mem_f32(0x8016C198)); break;
            case 1: d = (f32)(230.0 - (f64)mem_f32(0x8016C190)); break;
            case 2: d = (f32)((f64)mem_f32(0x8016C198) + 230.0); break;
            case 3: d = (f32)((f64)mem_f32(0x8016C190) + 230.0); break;
            default:
                // ? the original leaves f20 as the caller left it; unreachable for a dir8 of 0-7.
                d = 230.0f;
                break;
            }
            if (260.0 < (f64)d && mem_s32(b + 0x1C) >= 2) {  // level 2+
                s32 c = 450;
                if (!(mem_u8(b + 0x88) & 0x40))
                    c = (mem_s8(s->attrs + 0x18) == 2) ? 450 : 150;
                if (chance_check(c)) {
                    ai_set_mode(127);  // L against the runner (No Mercy 114 LButtonAgainstRunner); inlined
                    return;
                }
            }
        }
        if ((mem_u32(s->attrs + 0x34) & 0x80000) && (s8)ai_side_target(nullptr) != 0) {
            s32 c;
            // The finish plan: active flag (s8 per slot) and its move (s32 per slot).
            if (mem_s8(0x801758D0 + (u32)(s32)s->slot) != 0 && mem_s32(0x80175130 + 4u * (u32)(s32)s->slot) == 278)
                c = 1000;
            else
                c = (mem_u32(mem_u32(b + 0x90) + 8924) & 0x8000) ? 400 : 200;  // move 278's move-set flags (+0x1C)
            if (chance_check(c)) {
                ai_set_mode(101);  // run to a target (No Mercy 90 PickTargetAndRun); inlined
                return;
            }
        }
    }
    if (!(o->flags86 & 0x20))  // the opponent is not running
        return;
    u16 where = mem_u16(b + 0x8A);
    s32 go = where & 1;
    if ((where & 0x8000) && abs_i(func_8013F67C(o->facing, 2048)) < 113)
        go = 1;
    if (!go) {
        ai_set_mode(0);  // think (inlined)
        return;
    }
    ai_set_mode(ai_partner_mode((o->flags86 & 0x40) ? 1 : 0));  // inlined
}

// N64 0x8011113C: the mode for meeting a runner (mode 18's choice; returns it). In finisher mode
// (flags_ee 0x04) mode 21 with the finish plan's move 102, or without a plan with attrs +0x38 (u16)
// 0x10. The list (kind 1: 0x80153168, kind 0: 0x80153148: s16 move, s16 mode pairs) has 3 entries
// usable; in the ring with the side beyond the opponent within 210: 8 with the rope bits (attrs
// +0x34 0x1800000), else 7; not in the ring, 5 when the CPU's z is beyond 528. With the plan, its
// move's mode. With 8 entries and AI flags 0x40: 85% a 50 / 50 of 118 and 119. Else 40% a random
// favourite (move-set flag 0x8000), else a random entry.
// No Mercy: ai_partner_mode (0x800FFE6C). Out of the ring the count is 5 when the CPU's z is beyond
// 528 (No Mercy: always 3); the side distance is inlined; the move-set entries are 32 bytes with the
// flags at +0x1C (No Mercy 36 / +0x20); a kind other than 0 / 1 picks no list.
s32 ai_partner_mode(s32 kind) {
    Wrestler *s = &g_wrestlers[(mem_u32(0x80175A70) - 0x8016C450u) / 788u];  // the CPU (No Mercy g_ai_self)
    u32 slot = (u32)(s32)s->slot;
    if (s->flags_ee & 4) {  // finisher mode
        if (mem_s8(0x801758D0 + slot) != 0) {  // with a finish plan
            if (mem_s32(0x80175130 + 4u * slot) == 102)
                return 21;  // catch the runner, variant 3 (No Mercy 18)
        } else if (mem_u16(s->attrs + 0x38) & 0x10) {
            return 21;
        }
    }
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block
    s32 n;
    if (mem_u16(b + 0x8A) & 1) {  // both in the ring
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
        Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
        s32 side = (func_8013F5B0(&sp, &op) / 2) ^ 2;  // the side beyond the opponent
        f32 d;
        switch (side) {  // inlined ai_side_distance
        case 0: d = (f32)(230.0 - (f64)mem_f32(0x8016C198)); break;
        case 1: d = (f32)(230.0 - (f64)mem_f32(0x8016C190)); break;
        case 2: d = (f32)((f64)mem_f32(0x8016C198) + 230.0); break;
        case 3: d = (f32)((f64)mem_f32(0x8016C190) + 230.0); break;
        default:
            // ? the original leaves f20 as the caller left it; unreachable for a dir8 of 0-7.
            d = 230.0f;
            break;
        }
        if (mem_u32(s->attrs + 0x34) & 0x1800000)
            n = ((f64)d < 210.0) ? 8 : 3;
        else
            n = ((f64)d < 210.0) ? 7 : 3;
    } else {
        n = (528.0 < (f64)mem_f32(0x8016C198)) ? 5 : 3;
    }
    // ? the original sets the list only for kind 0 and 1 (else s2 keeps the caller's value); the
    // callers pass only 0 / 1.
    u32 list = (kind == 1) ? 0x80153168u : 0x80153148u;
    if (mem_s8(0x801758D0 + slot) != 0) {
        s32 pm = mem_s32(0x80175130 + 4u * slot);
        for (s32 i = 0; i < n; i++)
            if (pm == mem_s16(list + 4u * (u32)i))
                return mem_s16(list + 4u * (u32)i + 2);
    }
    if (n == 8 && (mem_u8(b + 0x88) & 0x40) && chance_check(850))
        return chance_check(500) ? 118 : 119;  // running moves (No Mercy 105 / 106)
    if (chance_check(400)) {
        s16 fav[8];
        s32 nf = 0;
        for (s32 i = 0; i < n; i++) {
            u32 e = list + 4u * (u32)i;
            if (mem_u32(mem_u32(b + 0x90) + 32u * (u32)(s32)mem_s16(e) + 28) & 0x8000)  // a favourite
                fav[nf++] = (s16)mem_u16(e + 2);
        }
        if (nf > 0)
            return fav[rand_pool_next() % nf];
    }
    return mem_s16(list + 4u * (u32)(rand_pool_next() % n) + 2);
}

// N64 0x801114F4: modes 19-21, a runner (situation 3) meeting the CPU face to face: within 150 (20:
// within 200) A for 3 (15) frames, 21 up-stick (80) in finisher mode; then held through the catch
// (situation 11).
// No Mercy: ai_mode_16_meet_runner (0x80100174). No difference found beyond the mode numbers
// (19 / 20 / 21 for No Mercy's 16 / 17 / 18) and the AI block being reached through a pointer.
void ai_mode_19_meet_runner() {
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block
    switch (mem_s32(b + 0x04)) {
    case 0: {
        if (mem_s32(b + 0x48) != 3)
            ai_set_mode(0);  // think (inlined); the facing check below still runs
        Wrestler *s = &g_wrestlers[(mem_u32(0x80175A70) - 0x8016C450u) / 788u];
        Wrestler *o = &g_wrestlers[(mem_u32(0x8016C144) - 0x8016C450u) / 788u];
        if (abs_i(func_8013F67C(s->facing, o->facing)) >= 1793)
            mem_w32(b + 0x04, (u32)(mem_s32(b + 0x04) + 1));
        return;
    }
    case 1: {
        s32 mode = mem_s32(b + 0x00);
        if (mode == 20) {
            if ((f64)mem_f32(b + 0x60) < 200.0) {  // perceived distance
                mem_w32(b + 0x18, 15);
                mem_w32(b + 0x04, (u32)(mem_s32(b + 0x04) + 1));
            }
        } else if (mode == 19 || mode == 21) {
            if ((f64)mem_f32(b + 0x60) < 150.0) {
                mem_w32(b + 0x18, 3);
                mem_w32(b + 0x04, (u32)(mem_s32(b + 0x04) + 1));
            }
        }
        if (mem_s32(b + 0x48) != 3)
            ai_set_mode(0);  // inlined
        return;
    }
    case 2: {
        s32 t = mem_s32(b + 0x18) - 1;
        mem_w32(b + 0x18, (u32)t);
        if (t > 0) {
            Wrestler *s = &g_wrestlers[(mem_u32(0x80175A70) - 0x8016C450u) / 788u];
            if (mem_s32(b + 0x00) == 21 && (s->flags_ee & 4))
                mem_w8(b + 0x13, 80);  // stick up
            else
                mem_w16(b + 0x0C, 0x8000);  // hold A
        }
        s32 sit = mem_s32(b + 0x24);
        if (sit == 1)
            return;
        if (sit == 11) {
            mem_w32(b + 0x04, (u32)(mem_s32(b + 0x04) + 1));
            return;
        }
        ai_set_mode(0);  // inlined
        return;
    }
    case 3:
        if (mem_s32(b + 0x24) == 11) {
            s32 t = mem_s32(b + 0x18) - 1;
            mem_w32(b + 0x18, (u32)t);
            if (t > 0)
                mem_w16(b + 0x0C, 0x8000);  // hold A
        } else {
            ai_set_mode(0);  // inlined
        }
        return;
    default:
        return;
    }
}

// N64 0x80112AD8: the weak-opponent plan's lock-up action (1 when it acted), in the ring, not with
// flags78 0x600, by the plan's target bits (AI +0x8C; 0x08 only in finisher mode). 0x1000 (flags78
// 0x180 clear, AI flags 0x10): 0x08 a push (ai_lockup_dir_move, d-pad table 0x80153C50); else the
// hand must match 0x4000 (flags78 0x04), then 0xC00 mode 135, else the push. 0x2000: in the corner
// (flags78 0x100) with 0x08 and flags78 0x05 the plan move 138 / 128 (rear / front) for the special
// stick (80), 139 / 129 for C-up + C-down (0xC000), without 0x08 mode 29; in the open (flags78
// 0x684 clear, AI flags 0x10) a push along a random d-pad direction (0x80153C60). Otherwise: 0x08
// (flags78 0x01, 0x04 or 0x10000000, not 0x100): with 0x10 from the front L; from behind plan move
// 82 (flags78 0x02) / 81 the stick, 83 0xC000; without 0x10 from behind nothing; from the front plan
// move 71 (flags78 0x02) / 70 the stick, 72 0xC000. Without 0x08 the hand must match 0x4000, then
// 0x10: L from the front, 29 from behind; else 29 from the front.
// No Mercy: ai_lockup_special (0x801011E4). The corner and the 0x08 open branch add a second plan
// move (+1) that queues 0xC000; the 0x08 open branch takes a strong grip as flags78 0x04 or
// 0x10000000, adds the flags78 0x02 move (82 / 71) and with 0x10 from the front presses L (No
// Mercy: from the front without 0x10 too, i.e. on any rear / front mismatch) while without 0x10 from
// behind it does nothing (No Mercy: L).
s32 ai_lockup_special() {
    Wrestler *s = &g_wrestlers[(mem_u32(0x80175A70) - 0x8016C450u) / 788u];  // the CPU (No Mercy g_ai_self)
    if (s->flags78 & 0x600)
        return 0;
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block
    if ((mem_u16(b + 0x8C) & 8) && !(s->flags_ee & 4))
        return 0;
    if (!(mem_u16(b + 0x8A) & 1))  // both in the ring
        return 0;
    u16 t = mem_u16(b + 0x8C);  // the plan's target bits
    u32 slot = (u32)(s32)s->slot;
    auto step_up = [b]() { mem_w32(b + 0x04, (u32)(mem_s32(b + 0x04) + 1)); };
    auto push = [&](u16 dpad) {  // queue a d-pad direction with button bit 0x0004 and go on
        mem_w16(b + 0x10, (u16)(dpad | 4));
        step_up();
        return 1;
    };
    auto stick = [&]() {  // queue the special stick
        mem_w8(b + 0x14, 80);
        step_up();
        return 1;
    };
    auto pend_c000 = [&]() {
        mem_w16(b + 0x10, 0xC000);
        step_up();
        return 1;
    };
    auto press_l = [b]() {
        mem_w16(b + 0x0E, 32);
        mem_w16(b + 0x0C, 32);
        mem_w32(b + 0x04, 3);
        return 1;
    };
    if (t & 0x1000) {
        u32 f = s->flags78;
        if (f & 0x180)
            return 0;
        if (!(mem_u8(b + 0x88) & 0x10))
            return 0;
        if (t & 8) {
            if (!(s->flags_ee & 4))
                return 0;
            s32 d = ai_lockup_dir_move();
            return push(mem_u16(0x80153C50 + 2u * (u32)d));
        }
        if (t & 0x4000) {
            if (!(f & 4))
                return 0;
        } else if (f & 4) {
            return 0;
        }
        if (mem_u16(b + 0x8C) & 0xC00) {
            ai_set_mode(135);  // lock-up (No Mercy 120 Lockup); inlined
            return 1;
        }
        s32 d = ai_lockup_dir_move();
        return push(mem_u16(0x80153C50 + 2u * (u32)d));
    }
    if (t & 0x2000) {
        u32 f = s->flags78;
        if (f & 0x100) {  // in the corner
            if (!(t & 8)) {
                ai_set_mode(29);  // lock-up press move (No Mercy 26 LockupPressMove); inlined
                return 1;
            }
            if ((f & 5) != 5)
                return 0;
            s32 pm = mem_s32(0x80175130 + 4u * slot);  // the finish plan's move
            if (f & 0x80) {
                if (pm == 138)
                    return stick();
                if (pm == 139)
                    return pend_c000();
                return 0;
            }
            if (pm == 128)
                return stick();
            if (pm == 129)
                return pend_c000();
            return 0;
        }
        if (f & 0x684)
            return 0;
        if (!(mem_u8(b + 0x88) & 0x10))
            return 0;
        s32 r = rand_pool_next() % 4;
        return push(mem_u16(0x80153C60 + 2u * (u32)r));
    }
    if (t & 8) {
        u32 f = s->flags78;
        if (f & 0x100)
            return 0;
        if (!(f & 0x10000004))
            return 0;
        if (!(f & 1))
            return 0;
        if (t & 0x10) {
            if (!(f & 0x80))
                return press_l();
            if ((f & 2) && mem_s32(0x80175130 + 4u * slot) == 82)
                return stick();
            s32 pm = mem_s32(0x80175130 + 4u * slot);
            if (pm == 81)
                return stick();
            if (pm == 83)
                return pend_c000();
            return 0;
        }
        if (f & 0x80)
            return 0;
        if ((f & 2) && mem_s32(0x80175130 + 4u * slot) == 71)
            return stick();
        s32 pm = mem_s32(0x80175130 + 4u * slot);
        if (pm == 70)
            return stick();
        if (pm == 72)
            return pend_c000();
        return 0;
    }
    if (t & 0x4000) {
        if (!(s->flags78 & 4))
            return 0;
    } else if (s->flags78 & 4) {
        return 0;
    }
    if (mem_u16(b + 0x8C) & 0x10) {
        if (s->flags78 & 0x80) {
            ai_set_mode(29);  // inlined
            return 1;
        }
        return press_l();
    }
    if (s->flags78 & 0x80)
        return 0;
    ai_set_mode(29);  // inlined
    return 1;
}

// N64 0x80113284: the CPU's lock-up move list (pairs of s16 move, u16 buttons) and its length:
// with its own situation 37 0x801531B0 (4); in the corner (flags78 0x100) front 0x80153244 / strong
// 0x8015324C, rear 0x80153254 / strong 0x8015325C (two each); rear 0x801531E0 / strong (0x04)
// 0x80153234 (4); front weak 0x801531C0 (8), strong (0x04 or 0x10000000) 0x801531F0 (8) or
// 0x80153210 (9, with attrs +0x30 0x06).
// No Mercy: ai_lockup_move_list (0x80101774). Adds the situation-37 list first; the front strong
// test is flags78 0x10000004 (No Mercy 0x04) and the 9-entry test attrs +0x30 0x06 (No Mercy +0x34
// 0x02).
s32 ai_lockup_move_list(u32 *list) {
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block
    if (mem_s32(b + 0x24) == 37) {  // its own situation
        *list = 0x801531B0;
        return 4;
    }
    Wrestler *s = &g_wrestlers[(mem_u32(0x80175A70) - 0x8016C450u) / 788u];  // the CPU
    u32 f = s->flags78;
    if (f & 0x100) {  // in the corner
        if (f & 0x80)
            *list = (f & 4) ? 0x8015325C : 0x80153254;
        else
            *list = (f & 4) ? 0x8015324C : 0x80153244;
        return 2;
    }
    if (f & 0x80) {  // from behind
        *list = (f & 4) ? 0x80153234 : 0x801531E0;
        return 4;
    }
    if (!(f & 0x10000004)) {
        *list = 0x801531C0;
        return 8;
    }
    if (mem_u32(s->attrs + 0x30) & 6) {
        *list = 0x80153210;
        return 9;
    }
    *list = 0x801531F0;
    return 8;
}

// N64 0x80113380: in the lock-up, a rope or floor move (1 when it set a mode); not with flags78
// 0x780 or under rules 0x404. In the ring (CPU's z within 508): with a legal man in it (flags_e9
// 0x08), the trait chance (0x80153264 by the s8 at 0x80175B68, +150 under rule 0x100; none with the
// finish plan or the s8 at 0x8009C1C0 == 1), else always: mode 113. With where-class 0x8400 and a
// legal man, z within 528: the chance (0x80153270, halved under 0x100) or the finish plan: mode 114.
// No Mercy: ai_lockup_ropes (0x8010183C). The rule masks are 0x404 / 0x100 (No Mercy 0x400 /
// 0x4000), the ring z limit 508 (510), and the floor branch tests where-class 0x8400 in place of
// No Mercy's where 0x100 and arena below 10.
s32 ai_lockup_ropes() {
    Wrestler *s = &g_wrestlers[(mem_u32(0x80175A70) - 0x8016C450u) / 788u];  // the CPU
    if (s->flags78 & 0x780)
        return 0;
    if (g_match_rules & 0x404)
        return 0;
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block
    Wrestler *o = &g_wrestlers[(mem_u32(0x8016C144) - 0x8016C450u) / 788u];  // its opponent
    u32 slot = (u32)(s32)s->slot;
    if (mem_u16(b + 0x8A) & 1) {  // both in the ring
        if (508.0 < (f64)mem_f32(0x8016C198))  // the CPU's z (its point_120 copy)
            return 0;
        s32 c = 0;
        if (!(s->flags_e9 & 8) && !(o->flags_e9 & 8)) {
            c = 1000;
        } else if (mem_s8(0x801758D0 + slot) == 0 && mem_s8(0x8009C1C0) != 1) {  // no finish plan; No Mercy A_TIME_LIMIT
            c = mem_s16(0x80153264 + 2u * (u32)(s32)mem_s8(0x80175B68));  // by a trait (No Mercy trait +38)
            if (g_match_rules & 0x100)
                c += 150;
        }
        if (chance_check(c)) {
            ai_set_mode(113);  // lock-up direction move (No Mercy 102); inlined
            return 1;
        }
    }
    if (!(mem_u16(b + 0x8A) & 0x8400))
        return 0;
    if (!(s->flags_e9 & 8) && !(o->flags_e9 & 8))
        return 0;
    if (528.0 < (f64)mem_f32(0x8016C198))
        return 0;
    s32 c;
    if (g_match_rules & 0x100)
        c = mem_s16(0x80153270 + 2u * (u32)(s32)mem_s8(0x80175B68)) / 2;
    else
        c = mem_s16(0x80153270 + 2u * (u32)(s32)mem_s8(0x80175B68));
    if (chance_check(c) || mem_s8(0x801758D0 + slot) != 0) {
        ai_set_mode(114);  // walk around (No Mercy 103 CircleInRing); inlined
        return 1;
    }
    return 0;
}

// N64 0x8011361C: for a corner finisher from the lock-up: in the ring with attrs +0x34 0x1000000
// and the slot's move animation (0x80090782 + 1096 x slot) of style 4125 (the s16 table at
// 0x8016D0B0), the first ring corner 230-280 away (AI +0x74) whose direction (0x80153C40) is
// within 170 of the CPU's facing; -1 for none.
// No Mercy: ai_lockup_finisher (0x80101A94). The trait is attrs +0x34 (No Mercy +0x38), the style
// test value 12403 - 8278 (No Mercy 16764 - 13090), the corner distances at AI +0x74 (+0x6C); the
// animation is read at 0x80090782 + 1096 x slot with no visible move index (No Mercy: table + 2 x 105).
s32 ai_lockup_finisher() {
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block
    if (!(mem_u16(b + 0x8A) & 1))
        return -1;
    Wrestler *s = &g_wrestlers[(mem_u32(0x80175A70) - 0x8016C450u) / 788u];  // the CPU
    if (!(mem_u32(s->attrs + 0x34) & 0x1000000))
        return -1;
    s16 anim = mem_s16(0x80090782 + 1096u * (u32)(s32)s->slot);
    if (mem_s16(0x8016D0B0 + 2u * (u32)(s32)anim) + 8278 != 12403)
        return -1;
    for (s32 i = 0; i < 4; i++) {
        f64 d = (f64)mem_f32(mem_u32(0x8016D0A0) + 0x74 + 4u * (u32)i);  // distance to ring corner i
        if (!(230.0 < d))
            continue;
        if (!(d < 280.0))
            continue;
        Wrestler *s2 = &g_wrestlers[(mem_u32(0x80175A70) - 0x8016C450u) / 788u];
        if (abs_i(func_8013F67C(mem_s32(0x80153C40 + 4u * (u32)i), s2->facing)) < 170)
            return i;
    }
    return -1;
}

// N64 0x80113764: a ring side 0-3 to push the opponent toward (an index into the d-pad table
// 0x80153C50), from the three sides by the CPU's facing (0x8015327C, s8 x 3 per dir8): the first
// when it is the farthest and no other wrestler stands that way, else the second when it beats the
// third's distance (0 unless the third is -1) and is clear, else the third, else random.
// No Mercy: ai_lockup_dir_move (0x80101BDC). The side distance is inlined; for a third side of -1
// the third distance is the caller's f24 (No Mercy: ai_side_distance(-1) = 230), see below.
s32 ai_lockup_dir_move() {
    s32 other[2];
    func_80113A58(other);  // the directions to the other wrestlers (No Mercy ai_others_dirs)
    Wrestler *s = &g_wrestlers[(mem_u32(0x80175A70) - 0x8016C450u) / 788u];  // the CPU
    u32 t = 0x8015327C + 3u * (u32)angle_dir8(s->facing);
    s32 a = mem_s8(t), bs = mem_s8(t + 1), c = mem_s8(t + 2);
    f32 da, db;
    switch (a) {  // inlined ai_side_distance
    case 0: da = (f32)(230.0 - (f64)mem_f32(0x8016C198)); break;
    case 1: da = (f32)(230.0 - (f64)mem_f32(0x8016C190)); break;
    case 2: da = (f32)((f64)mem_f32(0x8016C198) + 230.0); break;
    case 3: da = (f32)((f64)mem_f32(0x8016C190) + 230.0); break;
    default:
        // ? the original leaves f20 as the caller left it (for a table entry outside 0-3).
        da = 230.0f;
        break;
    }
    switch (bs) {
    case 0: db = (f32)(230.0 - (f64)mem_f32(0x8016C198)); break;
    case 1: db = (f32)(230.0 - (f64)mem_f32(0x8016C190)); break;
    case 2: db = (f32)((f64)mem_f32(0x8016C198) + 230.0); break;
    case 3: db = (f32)((f64)mem_f32(0x8016C190) + 230.0); break;
    default:
        // ? the original leaves f22 as the caller left it (for a table entry outside 0-3).
        db = 230.0f;
        break;
    }
    f32 dc = 0.0f;
    if (c == -1)
        dc = 230.0f;  // ? the original takes f24, which this function never sets (the caller's value);
                      // 230 is No Mercy's ai_side_distance(-1). Unknown here.
    if (db < da && dc < da && other[0] != 2 * a && other[1] != 2 * a)
        return a;
    if (dc < db && other[0] != 2 * bs && other[1] != 2 * bs)
        return bs;
    if (c != -1)
        return c;
    return rand_pool_next() % 4;
}

// N64 0x801139AC: a free direction for the lock-up push: the first of the three by the CPU's
// facing (0x80153294, s8 x 3 per dir8) not -1 and not toward another wrestler (func_80113A58),
// else a random even one.
// No Mercy: ai_lockup_free_dir (0x80101E44). No difference found beyond the addresses.
s32 ai_lockup_free_dir() {
    Wrestler *s = &g_wrestlers[(mem_u32(0x80175A70) - 0x8016C450u) / 788u];  // the CPU
    s32 d = (s8)angle_dir8(s->facing);
    s32 other[2];
    func_80113A58(other);
    u32 t = 0x80153294 + 3u * (u32)d;
    for (s32 i = 0; i < 3; i++) {
        s32 v = mem_s8(t + (u32)i);
        if (v != -1 && v != other[0] && v != other[1])
            return v;
    }
    return 2 * (rand_pool_next() % 4);
}

// N64 0x80113E78: a 15% roll when the CPU is well ahead (ai_advantage(1) above 80) and neither
// wrestler is in finisher mode (flags_ee 0x04). (Callers' arguments, if any, are ignored.)
// No Mercy: ai_chance_by_advantage (0x801022F0). No difference found.
s32 ai_chance_by_advantage() {
    if (!(80 < ai_advantage(1)))
        return 0;
    Wrestler *s = &g_wrestlers[(mem_u32(0x80175A70) - 0x8016C450u) / 788u];  // the CPU
    if (s->flags_ee & 4)
        return 0;
    Wrestler *o = &g_wrestlers[(mem_u32(0x8016C144) - 0x8016C450u) / 788u];  // its opponent
    if (o->flags_ee & 4)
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
        VP_UNPORTED("kind not 1 / 2: the base is whatever the caller left in a2");  // ? the original reads an unset a2
    s32 v = base + mem_s16(blk(0x3E)) / 2;                                   // its spirit, perceived
    return (v - (mem_s16(blk(0x4E)) / 4 + mem_s16(blk(0x4C)))) / 2;          // the opponent's spirit, health
}

// N64 0x801145F8: mode 33, being whipped (own situation 3): a roll on skill x the struggle rate,
// then 90%: B or A 50 / 50 (the reversal); when the whip is over, running (2) with flags5c 0x08
// modes 120 / 121 50 / 50, else mode 0.
// No Mercy: ai_mode_30_whip_reverse (0x8010257C). The run check reads flags5c 0x08 (No Mercy
// location 0x01); the run modes are 120 / 121 (No Mercy 107 / 108). ai_set_mode is inlined here.
void ai_mode_33_whip_reverse() {
    f32 rate = ai_struggle_rate(g_ai_blk);
    if (chance_check((s32)((f32)mem_s32(blk(0x20)) * rate)) && chance_check(900))  // skill
        mem_w16(blk(0x0E), chance_check(500) ? 0x4000 : 0x8000);                    // pressed: B / A
    s32 own = mem_s32(blk(0x24));  // its own situation
    if (own == 3)
        return;
    s32 next = 0;  // think
    if (own == 2 && (g_ai_self->flags5c & 8))
        next = chance_check(500) ? 120 : 121;
    ai_set_mode(next);
}

// N64 0x80114758: mode 34, held on the mat. Step 0, in the ground hold (76): the d-pad away from the
// holder along its ring zone's axis (zones 0 / 2: right if the opponent's point is to the left, else
// left; 1 / 3: up / down). Step 1 while held (own situations 7, 15, 21, 43, 45): in 76 it crawls when
// the holder's dpad_held has that side's bit (0x80153C50 by zone); under g_match_rules 0x10000 with
// 0x800B5D15 set and 0x800A4048 in 1-3 it hands over to func_80114A44; else it mashes A+B+L+R on
// skill x the struggle rate (1000 for a losing CPU), A+B+L+R+C-buttons under g_match_rules 0x10000.
// Any other situation: mode 0.
// No Mercy: ai_mode_31_ground_hold (0x80102660). Held situations differ (No Mercy 7, 15, 20, 38, 40,
// 59, 60, and 61 with its cage checks; here 7, 15, 21, 43, 45, no cage case); the g_match_rules
// 0x10000 hand-over to func_80114A44 and the 0xC03F press are new; the mash roll (ai_mash_roll there)
// and ai_set_mode are inlined; the losing-CPU test reads flags_e9 0x04 (No Mercy 0x08).
void ai_mode_34_ground_hold() {
    Wrestler *s = g_ai_self;
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        if (s->state == 76) {  // ground hold, defender
            s16 z = mem_s16(blk(0x42));  // its own ring zone
            // 0x8016C190 / 0x80175B40: the self / opponent point_120 copies (No Mercy's A_AI_SELF_POINT /
            // A_AI_OPP_POINT, by the same comparison there).
            if (z == 0 || z == 2)
                mem_w16(blk(0x10), mem_f32(0x80175B40) < mem_f32(0x8016C190) ? 0x100 : 0x200);
            else if (z == 1 || z == 3)
                mem_w16(blk(0x10), mem_f32(0x80175B48) < mem_f32(0x8016C198) ? 0x800 : 0x400);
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
        ai_set_mode(0);  // think
        return;
    }
    if (s->state == 76) {
        if ((u32)mem_u16(0x80153C50 + 2u * (u32)mem_s16(blk(0x42))) & (u32)g_ai_opp->dpad_held)
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
        if (g_match_rules & 0x10000) {
            if (mem_s8(0x800B5D15) != 0) {
                s32 n = mem_s8(0x800A4048);
                if (n < 4 && n > 0) {
                    func_80114A44(n);
                    return;
                }
            }
        }
    }
    f32 rate = ai_struggle_rate(g_ai_blk);
    s32 n = (s32)((f32)mem_s32(blk(0x20)) * rate);
    s32 lvl = mem_s32(blk(0x1C));
    if (lvl < 7 && lvl >= 5 && (g_ai_opp->flags_e9 & 4) &&
        mem_s16(blk(0x4C)) - mem_s16(blk(0x3C)) >= 41)  // the opponent 41+ healthier
        n = 1000;
    if (chance_check(n)) {
        mem_w16(blk(0x0E), 0xC030);
        if (g_match_rules & 0x10000)
            mem_w16(blk(0x0E), 0xC03F);
    }
}

// N64 0x80116C50: against an opponent starting a grapple (state 83), after a skill roll, the frames
// before its grab lands (anim_player +8 less anim_frame less 1, at least 0); else 0.
// No Mercy: ai_evade_timer (0x801043B4). No difference found beyond the state number.
s32 ai_evade_timer() {
    const Wrestler *o = g_ai_opp;
    if (o->state != 83 || !chance_check(mem_s32(blk(0x20))))
        return 0;
    s32 t = (s32)o->anim_player[8] - o->anim_frame - 1;
    return t < 0 ? 0 : t;
}

// N64 0x80117634: against a strike (opponent situation 8) or 26 / 27, after a skill roll, the frames
// until the opponent's move reaches its active window (anim_player +8 less anim_frame, at least 0);
// else 0.
// No Mercy: ai_block_timer (0x80104B2C). The dive situations are 26 / 27 (No Mercy 25 / 26).
s32 ai_block_timer() {
    s32 so = mem_s32(blk(0x48));  // the opponent's situation
    if (so != 8 && (so < 26 || so >= 28))
        return 0;
    if (!chance_check(mem_s32(blk(0x20))))
        return 0;
    s32 t = (s32)g_ai_opp->anim_player[8] - g_ai_opp->anim_frame;
    return t < 0 ? 0 : t;
}

// N64 0x801176C0: mode 58, walking up to a downed opponent: the direction to it (step 0), held
// until within reach (its lying body's distance + 75 when it is down, 15; else 120), or the
// opponent's state changes, or the CPU stops standing (1): then mode 0 (each check sets it again).
// No Mercy: ai_mode_48_approach_downed (0x80104BB8). ai_dir8_to_target is inlined
// (func_8013F5B0 and the button table 0x80153C90); the body is built by func_801400F8 with a third
// argument 0 (No Mercy lying_body_axis, two); the reach compare is f32 (No Mercy's code compares in
// f64, the same result); ai_set_mode is inlined.
void ai_mode_58_approach_downed() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};  // its point_120 copy
        Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};  // the opponent's
        s32 d = func_8013F5B0(&sp, &op);
        mem_w16(blk(0x10), mem_u16(0x80153C90 + 2u * (u32)d));  // pending: that direction's d-pad bits
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    f32 reach = 120.0f;
    if (mem_s32(blk(0x48)) == 15) {  // the opponent is down
        Body b;
        func_801400F8(g_ai_opp, &b, 0);
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
        reach = (f32)((f64)lying_body_dist(&b, &sp) + 75.0);
    }
    if (mem_f32(blk(0x68)) < reach)  // the distance to the opponent
        ai_set_mode(0);  // think
    if (mem_s16(blk(0x56)) != g_ai_opp->state)
        ai_set_mode(0);
    if (g_ai_self->state != 1)
        ai_set_mode(0);
    mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
}

// N64 0x80117E10: mode 63, struggling while dazed, knocked back or off balance (own situation
// 16-18): a roll on skill x the struggle rate (x 1.2 at levels 5-6 against a flags_e9 0x04 opponent
// 41+ healthier); then a skill x 1.15 roll picks the button by what the opponent does: grappling
// (11) A or L 50 / 50, striking (8) or 26 / 27 R, else B; failing that B. The button is pressed and
// held unless its where-class (AI block +0x8A) has a 0x7BFE bit and its time down (16: escape) or
// animation (17 / 18) is under 3 frames; any other own situation ends the mode.
// No Mercy: ai_mode_53_react_dazed (0x80105134). flags_e9 0x04 (No Mercy 0x08); the dive situations
// are 26 / 27 (No Mercy 25 / 26); the where-class is at +0x8A with mask 0x7BFE (No Mercy +0x82,
// 0xE0FE); ai_set_mode is inlined.
void ai_mode_63_react_dazed() {
    f32 rate = ai_struggle_rate(g_ai_blk);
    s32 lvl = mem_s32(blk(0x1C));
    if (lvl < 7 && lvl >= 5 && (g_ai_opp->flags_e9 & 4) &&
        mem_s16(blk(0x4C)) - mem_s16(blk(0x3C)) >= 41)
        rate = (f32)((f64)rate * 1.2);
    if (!chance_check((s32)((f32)mem_s32(blk(0x20)) * rate)))
        return;
    u16 b = 0x4000;
    if (chance_check((s32)((f64)mem_s32(blk(0x20)) * 1.15))) {
        s32 osit = mem_s32(blk(0x48));
        if (osit == 11)
            b = chance_check(500) ? 0x8000 : 0x20;
        else if (osit == 8 || osit == 26 || osit == 27)
            b = 0x10;
    }
    mem_w16(blk(0x10), b);  // pending
    s32 own = mem_s32(blk(0x24));
    if (own < 16 || own >= 19) {
        ai_set_mode(0);  // think
        return;
    }
    if (mem_u16(blk(0x8A)) & 0x7BFE) {
        s32 left = (own == 16) ? g_ai_self->escape : g_ai_self->anim_frames_left;
        if (left < 3)
            return;
    }
    mem_w16(blk(0x0E), mem_u16(blk(0x10)));  // pressed
    mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held
}

// N64 0x80118A88: mode 69, a strike from behind or the side: standing (own situation 1), when the
// facings differ by more than 90 degrees and the opponent is within the reach of the CPU's list
// block (AI block +0x94: +0x50 plus +0x54 x 10) holds B (step 1); the opponent no longer in
// situation 2 / 3 ends it; step 1 lasts while its strike (8) does.
// No Mercy: ai_mode_59_strike_facing (0x80105AD0). The list block pointer is at +0x94 (No Mercy
// +0x8C); ai_set_mode is inlined.
void ai_mode_69_strike_facing() {
    s32 step = mem_s32(blk(0x04));
    if (step != 0) {
        if (step == 1 && mem_s32(blk(0x24)) != 8)
            ai_set_mode(0);  // think
        return;
    }
    if (mem_s32(blk(0x24)) != 1) {
        ai_set_mode(0);
        return;
    }
    if (abs_i(func_8013F67C(g_ai_self->facing, g_ai_opp->facing)) >= 1025) {
        u32 lb = mem_u32(blk(0x94));
        f32 reach = (f32)((f64)mem_f32(lb + 0x50) + (f64)mem_s16(lb + 0x54) * 10.0);
        if (mem_f32(blk(0x60)) < reach) {  // the distance, perceived
            mem_w16(blk(0x0C), 0x4000);
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        }
    }
    if ((u32)(mem_s32(blk(0x48)) - 2) >= 2)
        ai_set_mode(0);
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
    s32 so = mem_s32(blk(0x48));
    if (so == 8)
        // 0x80175140: trait byte (No Mercy's 35, 0x8016B590)
        ai_set_mode(chance_check(mem_s16(0x80153358 + 2u * (u32)(s32)mem_s8(0x80175140))) ? 57 : 56);
    else if (so == 11)
        // 0x80175B69: trait byte (No Mercy's 36, 0x8016B9E1)
        ai_set_mode(chance_check(mem_s16(0x80153358 + 2u * (u32)(s32)mem_s8(0x80175B69))) ? 52 : 24);
    else
        return 0;
    return 1;
}

// N64 0x8011A170: 1 when no other wrestler on ring side `dir` blocks a run there: not in the corner
// slump's early steps (state 24, before step 5), not in state 10 or 28, not flagged (frame_flags
// 0x08), not running (3) with flags86 0x08.
// No Mercy: ai_runner_target (0x80106C7C). No difference found beyond offsets and numbers (the
// records come through the pointer at 0x80175A74, No Mercy's A_AI_WRESTLERS).
s32 ai_runner_target(s32 dir) {
    for (s32 i = 0; i < 4; i++) {
        Wrestler *x = &g_wrestlers[i];
        if (wf<s16>(x, 0x18) == -1 || x->slot == g_ai_self->slot || x->dir != dir)  // +0x18: roster id?
            continue;
        if (x->state == 24 && x->state_step < 5)  // corner slump
            return 0;
        if (x->state == 10 || x->state == 28)
            return 0;
        if (x->frame_flags & 8)
            return 0;
        if (x->state == 3 && (x->flags86 & 8))  // running
            return 0;
    }
    return 1;
}

// N64 0x8011A23C: AI mode 77, at an opponent in the ring from outside it: from the floor (flags5c 0x08
// without 0x50) up on to the apron (the opponent zone's d-pad with C-down / C-up); on the apron
// (flags5c 0x50; AI flags 0x20 only with partner_flags80 0x02, the tag ready and a tired fighter at
// 20%) to step 2 (flags5c 0x40: holds d-pad 0x400 until it is held) or 3; step 3 walks the apron until straight
// across (within 341), then once the opponent is clear (flags5c 0x05) A; an opponent in state 139 is
// put into its step 2. Steps 4 / 5: A with the self zone's d-pad, then wait for situation 27.
// No Mercy: ai_mode_67_vs_carried (0x80106D44). Place masks flags5c 0x58 / 0x50 / 0x08 for No Mercy's
// location 3 / 2 / 1; the tag path tests partner_flags80 0x02 (No Mercy 0x80); the apron steps go to
// step 2 when flags5c 0x40 (No Mercy always step 3); step 1 holds on situation 47 (No Mercy 42), does
// nothing on 54 (No Mercy 49) and goes to mode 132 on 4; step 3 also lets situations 64 / 65 through,
// thinks with rule 0x10000 and the opponent in state 49, and on the opponent in state 139 writes its
// state_step = 2 and steps on (No Mercy only steps on when the opponent is in 130 step 2); step 5 waits
// for situation 27 (No Mercy 26); ai_set_mode is inlined.
void ai_mode_77_vs_carried() {
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block (No Mercy's 0x8015A6F0)
    Wrestler *s = &g_wrestlers[(mem_u32(0x80175A70) - 0x8016C450u) / 788u];  // the CPU (No Mercy's A_AI_SELF)
    Wrestler *o = &g_wrestlers[(mem_u32(0x8016C144) - 0x8016C450u) / 788u];  // its opponent (No Mercy's A_AI_OPP)
    switch (mem_s32(b + 0x04)) {  // the mode's step
    case 0: {
        if (g_match_rules & 0x400) {
            ai_set_mode(0);  // think (inlined in the asm)
            return;
        }
        u16 loc = s->flags5c;
        if (!(loc & 0x58)) {
            ai_set_mode(0);  // think
            return;
        }
        if (!(loc & 0x50)) {
            // On the floor: the opponent zone's d-pad (0x80153C50, No Mercy's 0x8014D218) with C-down / C-up.
            u16 btn = mem_u16(0x80153C50 + 2u * (u32)(s32)mem_s16(b + 0x54)) | 0xC;
            mem_w32(b + 0x04, (u32)(mem_s32(b + 0x04) + 1));
            mem_w16(b + 0x10, btn);  // pending buttons
            mem_w16(b + 0x0C, btn);  // held
            return;
        }
        if (!(mem_u8(b + 0x88) & 0x20)) {  // AI flags 0x20: an illegal man in tag (No Mercy's +0x80)
            mem_w32(b + 0x04, (loc & 0x40) ? 2 : 3);
            return;
        }
        if (!(s->partner_flags80 & 2))
            return;
        if (!apron_walk_dpad(s->slot))
            return;
        const Wrestler *p = &g_wrestlers[(mem_u32(0x80175AA8) - 0x8016C450u) / 788u];   // its partner (No Mercy's A_AI_PARTNER)
        const Wrestler *po = &g_wrestlers[(mem_u32(0x801758D4) - 0x8016C450u) / 788u];  // the partner's opponent (No Mercy's A_AI_PARTNER_OPP)
        if (p->health >= 128 && po->health >= 128)
            return;
        if (!chance_check(200))
            return;
        mem_w32(b + 0x04, (s->flags5c & 0x40) ? 2 : 3);
        return;
    }
    case 1: {
        s32 sit = mem_s32(b + 0x24);  // its own situation
        if (sit == 4) {
            ai_set_mode(132);  // where No Mercy goes to KeepRunning (inlined in the asm)
        } else if (sit < 5) {
            if (sit == 1) {
                if (s->flags5c & 0x50)
                    mem_w32(b + 0x04, 3);
                else
                    ai_set_mode(0);  // think
            } else if (sit == 2) {
                mem_w16(b + 0x0C, mem_u16(b + 0x10));  // hold the pending buttons
            } else {
                ai_set_mode(0);  // think
            }
        } else if (sit == 47) {
            mem_w16(b + 0x0C, mem_u16(b + 0x10));
        } else if (sit != 54) {
            ai_set_mode(0);  // think
        }
        return;
    }
    case 2:
        if (mem_s32(b + 0x24) != 1) {
            ai_set_mode(0);  // think
            return;
        }
        if (s->dpad_held & 0x400)
            mem_w32(b + 0x04, 3);
        else
            mem_w16(b + 0x0C, 0x400);
        return;
    case 3: {
        s32 sit = mem_s32(b + 0x24);
        if (sit != 1 && !(sit > 0 && sit < 66 && sit >= 64)) {  // 1, 64 or 65
            ai_set_mode(0);  // think
            return;
        }
        if (!(s->flags5c & 0x50) || !(o->flags5c & 0x8)) {
            ai_set_mode(0);  // think
            return;
        }
        if ((g_match_rules & 0x10000) && o->state == 49) {
            ai_set_mode(0);  // think
            return;
        }
        // The CPU's copy of its point_120 (0x8016C190) and its opponent's (0x80175B40).
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
        Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
        Vec4 rel;  // x dx, y the distance, z dz, w the angle (an s32)
        func_8013F880(&sp, &op, &rel);
        s32 angle;
        std::memcpy(&angle, &rel.w, 4);
        s32 zone = mem_s16(b + 0x42);  // its own ring zone
        if (abs_i(func_8013F67C(angle, mem_s32(0x80153C20 + 4u * (u32)zone))) < 341) {  // angle_diff to the zone's straight-across
            if (!(o->flags5c & 5))
                mem_w32(b + 0x04, (u32)(mem_s32(b + 0x04) + 1));
            if (o->state == 139) {
                // ? the opponent's state_step is written here, not tested (No Mercy tests o->state_step == 2)
                o->state_step = 2;
                mem_w32(b + 0x04, (u32)(mem_s32(b + 0x04) + 1));
            }
            return;
        }
        if (mem_u16(b + 0x42) & 1)
            mem_w16(b + 0x0C, (mem_f32(0x80175B48) < mem_f32(0x8016C198)) ? 0x400 : 0x800);
        else
            mem_w16(b + 0x0C, (mem_f32(0x80175B40) < mem_f32(0x8016C190)) ? 0x200 : 0x100);
        return;
    }
    case 4: {
        u16 btn = mem_u16(0x80153C58 + 2u * (u32)(s32)mem_s16(b + 0x42));  // No Mercy's 0x8014D220
        mem_w16(b + 0x0E, 0x8000);  // press A
        mem_w32(b + 0x04, (u32)(mem_s32(b + 0x04) + 1));
        mem_w16(b + 0x0C, btn);
        return;
    }
    case 5:
        if (mem_s32(b + 0x24) != 27)
            ai_set_mode(0);  // think
        return;
    default:
        return;
    }
}

// N64 0x8011ACB8: how hard the CPU mashes out of a struggle: 0.75 at perceived health under 65, 0.65
// under 129, 0.55 above, plus (spirit x 16 / 100 - 8) x 0.01. `b` is an AI block (its health at
// +0x3C); the spirit is the current CPU's (+0x3E).
// No Mercy: ai_struggle_rate (0x80107584). No difference found.
f32 ai_struggle_rate(u32 b) {
    s16 hp = mem_s16(b + 0x3C);
    f32 base = (hp >= 129) ? 0.55f : ((hp < 65) ? 0.75f : 0.65f);
    s32 sp = 16 * (s32)mem_s16(mem_u32(0x8016D0A0) + 0x3E) / 100 - 8;
    return (f32)((f64)base + (f64)sp * 0.01);
}

// N64 0x8011BC18: AI mode 96: step 0 takes the d-pad a quarter turn round the opponent's facing,
// either way (chance 500); step 1 holds it while standing; near (perceived distance under 120) off the
// apron a skill roll (skill x 0.2) then chance_check of that 0/1 result goes to mode 57, so almost
// never. Not standing, or the opponent's state changed: think.
// No Mercy: ai_mode_86_circle_then_block (0x80108238). The apron test is flags5c 0x10 (No Mercy's
// location 2); ai_set_mode is inlined.
void ai_mode_96_circle_then_block() {
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block
    Wrestler *o = &g_wrestlers[(mem_u32(0x8016C144) - 0x8016C450u) / 788u];  // its opponent
    s32 step = mem_s32(b + 0x04);
    if (step == 0) {
        s32 d = angle_dir8(o->facing);
        d = chance_check(500) ? d + 2 : d - 2;
        mem_w16(b + 0x10, mem_u16(0x80153C90 + 2u * (u32)(d & 7)));  // the direction's d-pad (No Mercy's dir8_buttons)
        mem_w32(b + 0x04, (u32)(mem_s32(b + 0x04) + 1));
        return;
    }
    if (step != 1)
        return;
    const Wrestler *s = &g_wrestlers[(mem_u32(0x80175A70) - 0x8016C450u) / 788u];  // the CPU
    if (s->state != 1) {  // standing
        ai_set_mode(0);  // think (inlined in the asm)
    } else {
        if (!(s->flags5c & 0x10) && (f64)mem_f32(b + 0x60) < 120.0) {  // perceived distance
            s32 a = chance_check((s32)((f64)mem_s32(b + 0x20) * 0.2));  // skill
            if (chance_check(a)) {
                ai_set_mode(57);  // No Mercy's BlockDive by the table alignment (inlined in the asm)
                return;
            }
        }
        mem_w16(b + 0x0C, mem_u16(b + 0x10));  // hold the pending buttons
    }
    if (mem_s16(b + 0x56) != o->state)  // the opponent's state when the mode was set
        ai_set_mode(0);  // think
}

// N64 0x8011C824: how long to wait before running at a runner headed for the ring side: its frames to
// that side past 100 (+18), plus its frames to come back over 460 less the reach (lists +0x68) and 30,
// less the walk time and the list's +0x6C. The side is the CPU's direction to the opponent / 2, its
// distance 230 -/+ the opponent point's z / x.
// No Mercy: ai_run_time (0x80108A34). The side distance is inlined here (No Mercy calls
// ai_side_distance) and a side out of 0-3 leaves the distance unset (No Mercy 230); the lists pointer
// is at AI block +0x94 (No Mercy +0x8C); walk_speed is called (opponent, 0, 2) where No Mercy passes
// (opponent, 8).
s32 ai_run_time(s32 walk_frames) {
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block
    u32 lists = mem_u32(b + 0x94);  // the slot's list block (No Mercy's AI_LISTS)
    s32 lead = walk_frames + mem_s16(lists + 0x6C);
    Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};  // the CPU's point copy
    Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};  // the opponent's
    s32 side = func_8013F5B0(&sp, &op) / 2;  // dir8_to
    f32 d;
    switch (side) {
    case 0: d = (f32)(230.0 - (f64)mem_f32(0x80175B48)); break;
    case 1: d = (f32)(230.0 - (f64)mem_f32(0x80175B40)); break;
    case 2: d = (f32)((f64)mem_f32(0x80175B48) + 230.0); break;
    case 3: d = (f32)((f64)mem_f32(0x80175B40) + 230.0); break;
    default:
        // ? the asm leaves f20 (the distance) holding the caller's value; dir8_to returns 0-7, so
        // the side is always 0-3 and this is not reached.
        VP_UNPORTED("side out of 0-3: the distance is the caller's f20");
    }
    Wrestler *o = &g_wrestlers[(mem_u32(0x8016C144) - 0x8016C450u) / 788u];  // its opponent
    f32 speed = walk_speed(o, 0, 2);
    f64 out = ((f64)d - 100.0) / (f64)speed;
    f32 reach = (f32)((f64)mem_f32(lists + 0x68) + 30.0);
    f32 back = (f32)(460.0 - (f64)reach) / speed;
    return (s32)((f32)((s32)out + 18) + back) - lead;
}

// N64 0x8011C9A4: AI mode 102, a downed opponent (situation 15) past the ropes: walks to its zone's
// side; on the ropes (d-pad held matching) notes the distance at 0x8015DA40 and steps on, else C-down
// once nearer than its body (+0x84) and lined up; on the ropes (step 2) A with the zone's d-pad within
// 341 of straight across, else along the ropes to it, for at most 16 frames of holding; step 3 waits
// for situation 28.
// No Mercy: ai_mode_91_walk_to (0x80108B38). Step 1 holds on situation 47 (No Mercy 42) and on
// stepping to 2 stores AI block +0x68 (the distance) into 0x8015DA40 (No Mercy stores nothing); the
// body distance is at +0x84 (No Mercy +0x7C); the line-up is inlined (dir8_to into the 0x80153C90
// d-pad table, No Mercy ai_dir8_to_target); steps 2 / 3 test situation 28 (No Mercy 27); step 2 also
// thinks with rule 0x10000 and the opponent in state 49; ai_set_mode is inlined.
void ai_mode_102_walk_to() {
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block
    switch (mem_s32(b + 0x04)) {
    case 0: {
        u16 btn = mem_u16(0x80153C50 + 2u * (u32)(s32)mem_s16(b + 0x54));  // the opponent zone's d-pad
        mem_w32(b + 0x18, 0);  // the mode's own timer
        mem_w32(b + 0x04, 1);  // step + 1
        mem_w16(b + 0x10, btn);
        mem_w16(b + 0x0C, btn);
        return;
    }
    case 1: {
        if (mem_s32(b + 0x48) != 15) {  // the opponent's situation
            ai_set_mode(0);  // think (inlined in the asm)
            return;
        }
        s32 sit = mem_s32(b + 0x24);
        if (sit == 47) {
            mem_w16(b + 0x0C, mem_u16(b + 0x10));
            return;
        }
        if (sit != 1) {
            ai_set_mode(0);  // think
            return;
        }
        const Wrestler *s = &g_wrestlers[(mem_u32(0x80175A70) - 0x8016C450u) / 788u];  // the CPU
        s32 held = s->dpad_held;
        if (held != 0) {
            if (!(held & mem_u16(b + 0x10))) {
                ai_set_mode(0);  // think
                return;
            }
            mem_wf32(0x8015DA40, mem_f32(b + 0x68));  // the distance to the opponent
            mem_w32(b + 0x04, (u32)(mem_s32(b + 0x04) + 1));
            return;
        }
        if (mem_f32(b + 0x68) < mem_f32(b + 0x84)) {
            Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
            Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
            s32 d = func_8013F5B0(&sp, &op);  // dir8_to
            if (mem_u16(b + 0x10) == mem_u16(0x80153C90 + 2u * (u32)d)) {
                mem_w16(b + 0x0E, 4);  // press C-down
                mem_w16(b + 0x0C, mem_u16(b + 0x10) | 4);
                return;
            }
        }
        mem_w16(b + 0x0C, mem_u16(b + 0x10));
        return;
    }
    case 2: {
        s32 sit = mem_s32(b + 0x24);
        if (sit == 28) {
            mem_w32(b + 0x04, 3);
            return;
        }
        if (sit != 1 || mem_s32(b + 0x48) != 15) {
            ai_set_mode(0);  // think
            return;
        }
        const Wrestler *o = &g_wrestlers[(mem_u32(0x8016C144) - 0x8016C450u) / 788u];  // its opponent
        if ((g_match_rules & 0x10000) && o->state == 49) {
            ai_set_mode(0);  // think
            return;
        }
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
        Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
        Vec4 rel;  // x dx, y the distance, z dz, w the angle (an s32)
        func_8013F880(&sp, &op, &rel);
        s32 angle;
        std::memcpy(&angle, &rel.w, 4);
        s32 zone = mem_s16(b + 0x42);
        if (abs_i(func_8013F67C(angle, mem_s32(0x80153C20 + 4u * (u32)zone))) < 341) {  // angle_diff
            mem_w16(b + 0x0E, 0x8000);  // press A
            mem_w16(b + 0x0C, mem_u16(0x80153C50 + 2u * (u32)(s32)mem_s16(b + 0x42)));
            return;
        }
        const Wrestler *s = &g_wrestlers[(mem_u32(0x80175A70) - 0x8016C450u) / 788u];  // the CPU
        if (s->dpad_held != 0) {
            s32 t = mem_s32(b + 0x18) + 1;
            mem_w32(b + 0x18, (u32)t);
            if (t >= 16) {
                mem_w16(b + 0x0E, 0x8000);
                mem_w16(b + 0x0C, mem_u16(0x80153C50 + 2u * (u32)(s32)mem_s16(b + 0x42)));
                return;
            }
        }
        if (mem_u16(b + 0x42) & 1)
            mem_w16(b + 0x0C, (mem_f32(0x80175B48) < mem_f32(0x8016C198)) ? 0x400 : 0x800);
        else
            mem_w16(b + 0x0C, (mem_f32(0x80175B40) < mem_f32(0x8016C190)) ? 0x200 : 0x100);
        return;
    }
    case 3:
        if (mem_s32(b + 0x24) != 28)
            ai_set_mode(0);  // think
        return;
    default:
        return;
    }
}

// N64 0x8011E864: pushes the stick for a taunt: 40% of the time the first of the four taunts at
// 0x80153394 whose move record has flag 0x8000 (a favourite), else a random one; stick up, down,
// right or left (AI block +0x12 / +0x13 = 0 / 80).
// No Mercy: ai_stick_taunt (0x8010A084). The move records are 32 bytes with the flags at +0x1C, from
// AI block +0x90 (No Mercy 36 bytes, +0x20, from +0x88); the taunt list is at 0x80153394 (No Mercy
// 0x80145F18).
void ai_stick_taunt() {
    s32 pick = -1;
    if (chance_check(400)) {
        u32 moves = mem_u32(mem_u32(0x8016D0A0) + 0x90);  // the slot's move set
        for (s32 i = 0; i < 4; i++) {
            s32 id = mem_s16(0x80153394 + 2u * (u32)i);
            if (mem_u32(moves + ((u32)id << 5) + 28) & 0x8000) {
                pick = i;
                break;
            }
        }
    }
    if (pick == -1)
        pick = rand_pool_next() % 4;
    u32 b = mem_u32(0x8016D0A0);
    switch (pick) {
    case 0: mem_w8(b + 0x12, 0); mem_w8(b + 0x13, 80); break;
    case 1: mem_w8(b + 0x12, 0); mem_w8(b + 0x13, (u8)-80); break;
    case 2: mem_w8(b + 0x12, 80); mem_w8(b + 0x13, 0); break;
    case 3: mem_w8(b + 0x12, (u8)-80); mem_w8(b + 0x13, 0); break;
    default: break;
    }
}

// N64 0x8011F3F8: in a tag match (type 0x200) without rule 0x40, 1 when the opponent is in its own
// corner's quarter (AI block +0x52: 0 for slot bit 0x02, else 2) and both partners are on the apron
// (flags5c 0x10).
// No Mercy: ai_tag_side_check (0x8010A94C). Match type bit 0x200 (No Mercy 0x2000); the apron test is
// flags5c 0x10 (No Mercy's location 2).
s32 ai_tag_side_check() {
    if (!(g_match_type & 0x200))
        return 0;
    if (g_match_rules & 0x40)
        return 0;
    u32 b = mem_u32(0x8016D0A0);  // the CPU's AI block
    const Wrestler *o = &g_wrestlers[(mem_u32(0x8016C144) - 0x8016C450u) / 788u];  // its opponent
    if (!((u16)o->slot & 2)) {
        if (mem_s16(b + 0x52) != 2)
            return 0;
    } else if (mem_s16(b + 0x52) != 0) {
        return 0;
    }
    const Wrestler *p = &g_wrestlers[(mem_u32(0x80175AA8) - 0x8016C450u) / 788u];  // its partner
    const Wrestler *q = &g_wrestlers[(mem_u32(0x801758D8) - 0x8016C450u) / 788u];  // the opponent's partner
    return (p->flags5c & q->flags5c & 0x10) != 0;
}

// N64 0x8013F564: the direction 0-7 opposite an angle.
// No Mercy: angle_dir8_back (0x8012E198). No difference found.
s32 angle_dir8_back(s32 angle) { return angle_dir8(angle + 2048); }

// N64 0x8013F598: the direction 0-7 nearest an angle ((a + 4352) / 512, wrapped).
// No Mercy: angle_dir8 (0x8012E1CC). No difference found.
s32 angle_dir8(s32 angle) { return ((angle + 4352) / 512) & 7; }

// N64 0x80149450: whether the wrestler in a slot may walk along the apron (1) in a tag match with tag
// rules: not flags_e9 0x08, with a partner; while partner_flags80 0x03 is set only without 0x20, else
// when it may act (wrestler_may_act) or may stay inside.
// No Mercy: apron_walk_dpad (0x80138B14). Match type bit 0x200 (No Mercy 0x2000); flags_e9 0x08 (No
// Mercy 0x10); partner_flags80 is a byte here, tested 0x03 then 0x20 (No Mercy's u16 0xC0 then 0x400).
s32 apron_walk_dpad(s32 slot) {
    if ((u32)slot >= 4)
        VP_UNPORTED("slot out of range (the original does not check)");
    Wrestler *w = &g_wrestlers[slot];
    if (!(g_match_type & 0x200) || (g_match_rules & 0x40) || (w->flags_e9 & 0x8) || w->partner == w->slot)
        return 0;
    if (w->partner_flags80 & 0x3)
        return (w->partner_flags80 & 0x20) ? 0 : 1;
    if (wrestler_may_act(w))
        return 1;
    return may_stay_inside(w) ? 1 : 0;
}

// N64 0x800FE418: the standing engage roll. Chance A = skill x the trait +37 rate (0x80152764, or
// 0x80152778 under rule 0x10000) x 1.2, x 1.75 in finisher mode (flags_ee 0x04), x 1.5 with SPECIAL
// (0x02), x 1.25 against an opponent on the apron under the over-the-top rules, x 1.15 / x 1.3 on the
// floor with trait +38 2 / 3, x 1.5 when the opponent is not facing it; chance B = trait +34's
// 0x8015274C (0x80152758 under rule 0x10000), +50 against an opponent on the apron; an opponent with
// +0x72 0x03 (held) forces A 100 and B 1000. Passing A then B: a strike (6 if ai_chance_by_opp_health,
// else 12); A only: 1 if the health roll, else 2; failing A: with flags_ee 0x06 58 on another A roll
// else 49, otherwise 51 / 35 on skill. Under over-the-top rules with the opponent on the apron only A
// then B (6 / 12) or 1, else nothing.
// No Mercy: ai_decide_engage_chance (0x800F25D4). The symbol table starts it at 0x800FE490; its
// prologue is at 0x800FE418. The rate table and chance B's table are picked by rule 0x10000 (No Mercy
// one table each, 0x801453A0 / 0x80145394); the held test is the byte +0x72 & 0x03 (No Mercy flags80
// 0xC0); the floor test is flags5c 0x20 (No Mercy location 0x04); the apron-rule test is one 32-bit
// read of block +0x88..+0x8B (0x40000002); the modes are 6 / 12 / 1 / 2 / 58 / 49 / 51 / 35 (No Mercy
// 6 / 9 / 1 / 2 / 48 / 39 / 41 / 32). Block offsets: flags +0x88, where +0x8A (No Mercy +0x80 / +0x82).
void ai_decide_engage_chance() {
    u32 blk = mem_u32(0x8016D0A0);  // the CPU's AI block (No Mercy g_ai_blk)
    f32 rate;
    if (g_match_rules & 0x10000)
        rate = mem_f32(0x80152778 + 4u * (u32)(s32)mem_s8(0x80175AB8));  // by trait +37 (No Mercy 0x8016B93C)
    else
        rate = mem_f32(0x80152764 + 4u * (u32)(s32)mem_s8(0x80175AB8));
    s32 a = (s16)(s32)((f64)((f32)mem_s32(blk + 0x20) * rate) * 1.2);  // skill
    u32 si = (mem_u32(0x80175A70) - 0x8016C450u) / 788u;  // the CPU being updated (No Mercy g_ai_self)
    u32 oi = (mem_u32(0x8016C144) - 0x8016C450u) / 788u;  // its opponent (No Mercy g_ai_opp)
    if (si >= 4 || oi >= 4)
        VP_UNPORTED("AI record pointer outside g_wrestlers");  // the original does not check
    Wrestler *self = &g_wrestlers[si];
    Wrestler *opp = &g_wrestlers[oi];
    u8 ee = self->flags_ee;
    if (ee & 4)
        a = (s32)((f64)a * 1.75);
    if (ee & 2)
        a = (s32)((f64)a * 1.5);
    if ((mem_u16(blk + 0x8A) & 2) && (mem_u8(blk + 0x88) & 0x40))
        a = (s32)((f64)a * 1.25);
    if (self->flags5c & 0x20) {  // on the floor
        s8 t = mem_s8(0x80175B68);  // trait +38 (No Mercy 0x8016B9E0)
        if (t == 2)
            a = (s32)((f64)a * 1.15);
        if (t == 3)
            a = (s32)((f64)a * 1.3);
    }
    if (!ai_faced_by(self, opp))
        a = (s32)((f64)a * 1.5);
    s32 b;
    if (g_match_rules & 0x10000)
        b = mem_s16(0x80152758 + 2u * (u32)(s32)mem_s8(0x8016C440));  // by trait +34 (No Mercy 0x80159980)
    else
        b = mem_s16(0x8015274C + 2u * (u32)(s32)mem_s8(0x8016C440));
    if (mem_u16(blk + 0x8A) & 2)
        b += 50;
    if (wf<u8>(opp, 0x72) & 3) {  // the opponent held (No Mercy flags80 0xC0)
        a = 100;
        b = 1000;
    }
    // ? one 32-bit read of +0x88..+0x8B: the flags byte's 0x40 and the where word's 0x0002.
    if ((mem_u32(blk + 0x88) & 0x40000002) == 0x40000002) {
        if (!chance_check(a))
            return;
        s32 m;
        if (!chance_check(b))
            m = 1;
        else
            m = ai_chance_by_opp_health() ? 6 : 12;
        ai_set_mode(m);
        return;
    }
    s32 m;
    if (chance_check(a)) {
        if (chance_check(b))
            m = ai_chance_by_opp_health() ? 6 : 12;
        else
            m = ai_chance_by_opp_health() ? 1 : 2;
    } else if (self->flags_ee & 6) {
        m = chance_check(a) ? 58 : 49;
    } else {
        m = chance_check(mem_s32(mem_u32(0x8016D0A0) + 0x20)) ? 51 : 35;  // skill
    }
    ai_set_mode(m);
}

// N64 0x800FE854: the CPU tries a running grapple: with where bits 0x8401, unarmed, with a
// running-attack trait (attrs +0x34 0x1800000), by its favourites (any of the four moves at
// 0x8015278C flagged 0x8000: 80%; of the two at 0x80152794: 20%; both: 50%; neither: trait +34's
// 0x80152798) mode 13 (kind bit 0x02 sets it with ai_set_mode_b), else a plain run (3); otherwise 13.
// No Mercy: ai_try_grapple (0x800F2968). The symbol table starts it at 0x800FE884; its prologue is at
// 0x800FE854. Where mask 0x8401 (No Mercy 0x101); trait word attrs +0x34 (No Mercy +0x38); the move
// flags are the move set's 32-byte records at block +0x90, word +28 (No Mercy ai_move_flags: 36-byte
// records at +0x88, word +0x20), read inline; mode 13 (No Mercy 10).
void ai_try_grapple(s32 kind) {
    u32 blk = mem_u32(0x8016D0A0);  // the CPU's AI block (No Mercy g_ai_blk)
    if (!(mem_u16(blk + 0x8A) & 0x8401)) {
        ai_set_mode(13);
        return;
    }
    u32 si = (mem_u32(0x80175A70) - 0x8016C450u) / 788u;  // the CPU being updated (No Mercy g_ai_self)
    if (si >= 4)
        VP_UNPORTED("AI self pointer outside g_wrestlers");  // the original does not check
    Wrestler *self = &g_wrestlers[si];
    if (self->flags_ef & 1) {  // holding a weapon
        ai_set_mode(13);
        return;
    }
    if (!(mem_u32(self->attrs + 0x34) & 0x1800000)) {
        ai_set_mode(13);
        return;
    }
    s32 fav = 0;
    u32 moves = mem_u32(blk + 0x90);  // the slot's move records, 32 bytes each
    for (s32 i = 0; i < 4; i++)
        if (mem_u32(moves + 32u * (u32)(s32)mem_s16(0x8015278C + 2u * (u32)i) + 28) & 0x8000) {
            fav += 1;
            break;
        }
    moves = mem_u32(mem_u32(0x8016D0A0) + 0x90);
    for (s32 i = 0; i < 2; i++)
        if (mem_u32(moves + 32u * (u32)(s32)mem_s16(0x80152794 + 2u * (u32)i) + 28) & 0x8000) {
            fav += 2;
            break;
        }
    s32 c = 0;  // fav is 0-3, so every value is set below
    if (fav == 1)
        c = 800;
    else if (fav == 2)
        c = 200;
    else if (fav == 3)
        c = 500;
    else if (fav == 0)
        c = mem_s16(0x80152798 + 2u * (u32)(s32)mem_s8(0x8016C440));  // by trait +34
    if (!chance_check(c)) {
        ai_set_mode(3);
        return;
    }
    if (kind & 2)
        ai_set_mode_b(13);
    else
        ai_set_mode(13);
}

// The N64 address of wrestler record n (g_wrestlers at 0x8016C450, 788 bytes each), for the AI
// pointer globals ai_update writes. No address of its own: the original computes it inline.
static u32 ai_wrestler_n64(s32 n) {
    return 0x8016C450u + 788u * (u32)n;
}

// N64 0x800FC1D4: the CPU's frame. Sets the AI globals (self 0x80175A70, partner 0x80175AA8,
// g_wrestlers 0x80175A74, the AI block 0x8016D0A0 = 0x8016C1E0 + 152 x slot, opponent 0x8016C144,
// the partner's opponent 0x801758D4, the opponent's partner 0x801758D8), clears the pad it will
// write, notes its move set and list block, the distance record to the opponent, perceives
// (ai_update_perception), classifies both wrestlers (ai_situation), measures the four corners and
// the opponent's body (+90), both ring quarters and zones; copies both point_120 (16 bytes) and the
// ten personality bytes; clears its flags88 0x01. Then the overrides:
// - an opponent in state 27 / 28 with the CPU not level 6, not its own partner, where-class 0x8413,
//   its health 51+ and not 100 under the opponent's, the opponent's 31+ with spirit under 90, and
//   the opponent's last 16 states holding fewer than three 27 and three 28: a weighted pick when
//   idle (trait +39 == 2: 0x80152658, else 0x8015266C);
// - an opponent in state 49 (not for a following CPU, flags_e9 0x01): under rule 0x10000 the same
//   weighted pick; otherwise, with its flags5c 0x200, its situation reads 15;
// - running (state 3 without flags86 0x28, or 4) for 151 frames: mode 0;
// - by its own situation: 3 -> 33, 6 -> 32, 38 -> 31 (always set); 7 / 15 / 21 / 43 / 45 -> 34,
//   16-18 -> 63, 25 -> 64, 35 -> 79, 36 -> 80, 39 / 40 -> 116, 41 / 42 -> 117, 29 -> 18 (not in
//   130), 13 -> 28 (not in 29, 113, 114, 124, 125, 130, 135), 26 -> 75 at step 4 (not in 75 / 76);
// - the opponent's situation 46 -> 128; in state 169 in the ring (where 0x01) with the opponent in
//   state 52 and its state_counter 0x02 -> 129;
// - the legal man (flags_e9 0x08) on the apron (flags5c 0x10) for 151 frames: mode 0;
// - the floor timer; a watchdog that resets a mode (not 30 or 116) that has run 300 frames; the mode
//   history; then the mode runs (g_ai_modes, 0x80152E20).
// No Mercy: ai_update (0x800F03F0). The block is 152 bytes (No Mercy 176) and laid out differently
// (flags +0x88, where +0x8A, move set +0x90, lists +0x94, body +0x84, corners +0x74, the distance
// record dx / dist / dz / angle at +0x64); the move sets are 17536 bytes a slot at 0x800A4AC0 and the
// list blocks 120 at 0x80174F40; the distance and angle come as one func_8013F880 record (No Mercy
// dist_to and angle_to); no height difference is stored; the corners are x / z pairs; the point
// copies are 16 bytes. The taunt test reads where-class 0x8413 (No Mercy 0x10B); the TKO override is
// state 49 with flags5c 0x200 and gains the rule 0x10000 pick. The situation table differs
// throughout (see above; No Mercy has no 46 / 169 overrides and runs 0x41 -> 115, 0xA5 -> 116). The
// watchdog spares modes 30 and 116.
void ai_update(s32 slot) {
    slot = (s8)slot;  // the asm sign-extends the slot's low byte
    // The original indexes the records with these slots unchecked.
    if ((u32)slot >= 4)
        VP_UNPORTED("ai_update slot outside g_wrestlers");
    Wrestler *s = &g_wrestlers[slot];
    if ((u32)s->opponent >= 4 || (u32)s->partner >= 4)
        VP_UNPORTED("ai_update opponent / partner outside g_wrestlers");
    Wrestler *o = &g_wrestlers[s->opponent];
    Wrestler *p = &g_wrestlers[s->partner];
    if ((u32)p->opponent >= 4 || (u32)o->partner >= 4)
        VP_UNPORTED("ai_update partner's opponent / opponent's partner outside g_wrestlers");
    g_ai_self = s;
    g_ai_partner = p;
    g_ai_opp = o;
    g_ai_opp_partner = &g_wrestlers[o->partner];
    g_ai_blk = 0x8016C1E0u + 152u * (u32)slot;
    mem_w32(0x80175A70, ai_wrestler_n64(slot));            // the CPU (No Mercy's A_AI_SELF)
    mem_w32(0x80175AA8, ai_wrestler_n64(s->partner));      // its partner
    mem_w32(0x80175A74, ai_wrestler_n64(0));               // g_wrestlers (No Mercy's A_AI_WRESTLERS)
    mem_w32(0x8016D0A0, g_ai_blk);                         // its AI block
    mem_w32(0x8016C144, ai_wrestler_n64(s->opponent));     // its opponent
    mem_w32(0x801758D4, ai_wrestler_n64(p->opponent));     // the partner's opponent
    mem_w32(0x801758D8, ai_wrestler_n64(o->partner));      // the opponent's partner
    mem_w8(blk(0x12), 0);   // the stick
    mem_w16(blk(0x0C), 0);  // held
    mem_w16(blk(0x0E), 0);  // pressed
    mem_w8(blk(0x13), 0);
    mem_w32(blk(0x90), 0x800A4AC0u + 17536u * (u32)(s32)s->slot);  // the slot's move set
    mem_w32(blk(0x94), 0x80174F40u + 120u * (u32)(s32)s->slot);    // the slot's list block
    // The original passes blk + 0x64 as the out record: dx, the distance, dz, the angle.
    Vec4 rel;
    func_8013F880(&s->point_120, &o->point_120, &rel);
    mem_wf32(blk(0x64), rel.x);
    mem_wf32(blk(0x68), rel.y);
    mem_wf32(blk(0x6C), rel.z);
    u32 ang;
    std::memcpy(&ang, &rel.w, 4);
    mem_w32(blk(0x70), ang);
    ai_update_perception();
    mem_w32(blk(0x24), (u32)ai_situation(s, s, mem_s32(blk(0x24))));
    mem_w32(blk(0x48), (u32)ai_situation(o, s, mem_s32(blk(0x48))));
    for (s32 i = 0; i < 4; i++) {
        // ? y is left unset by the asm (stack); func_8013F880 reads only x and z.
        Vec3 c = {mem_f32(0x80153BF0 + 8u * (u32)i), 0.0f, mem_f32(0x80153BF4 + 8u * (u32)i)};  // ring corner i
        mem_wf32(blk(0x74) + 4u * (u32)i, func_8013F880(&g_ai_self->point_120, &c, nullptr));
    }
    Body b;
    func_801400F8(g_ai_opp, &b, 0);
    f32 bd = lying_body_dist(&b, &g_ai_self->point_120);
    mem_wf32(blk(0x84), (f32)((f64)bd + 90.0));
    mem_w16(blk(0x40), (u16)ring_quadrant(g_ai_self));
    mem_w16(blk(0x52), (u16)ring_quadrant(g_ai_opp));
    mem_w16(blk(0x42), (u16)ring_zone_of(&g_ai_self->point_120));
    mem_w16(blk(0x54), (u16)ring_zone_of(&g_ai_opp->point_120));
    // The CPU's and the opponent's point_120 and the word after it (No Mercy's A_AI_SELF_POINT /
    // A_AI_OPP_POINT, 12 bytes there).
    for (s32 k = 0; k < 4; k++)
        mem_w32(0x8016C190 + 4u * (u32)k, wf<u32>(g_ai_self, 0xC8 + 4u * (u32)k));
    for (s32 k = 0; k < 4; k++)
        mem_w32(0x80175B40 + 4u * (u32)k, wf<u32>(g_ai_opp, 0xC8 + 4u * (u32)k));
    // The ten personality bytes of the attribute record (No Mercy's kTraits).
    u32 at = g_ai_self->attrs;
    mem_w8(0x8016C148, mem_u8(at + 25));
    mem_w8(0x8016C050, mem_u8(at + 26));
    mem_w8(0x80174EF0, mem_u8(at + 30));
    mem_w8(0x8016D0A4, mem_u8(at + 31));
    mem_w8(0x8016C440, mem_u8(at + 34));
    mem_w8(0x80175140, mem_u8(at + 35));
    mem_w8(0x80175B69, mem_u8(at + 36));
    mem_w8(0x80175AB8, mem_u8(at + 37));
    mem_w8(0x80175B68, mem_u8(at + 38));
    u8 t39 = mem_u8(at + 39);
    g_ai_self->flags88 &= 0xFFFE;
    mem_w8(0x80175B52, t39);

    s = g_ai_self;
    o = g_ai_opp;
    s16 os = o->state;
    if (os == 27 || os == 28) {
        if (mem_s32(blk(0x1C)) != 6 && s->opponent != s->partner && (mem_u16(blk(0x8A)) & 0x8413)) {
            s16 hp = mem_s16(blk(0x3C));   // its own health, perceived
            s16 ohp = mem_s16(blk(0x4C));  // the opponent's, perceived
            if (hp - ohp >= -99 && hp >= 51 && ohp >= 31 && mem_s16(blk(0x4E)) < 90 &&
                ai_history_count(o->slot, 27, 16, 0) < 3 && ai_history_count(g_ai_opp->slot, 28, 16, 0) < 3)
                func_8010D590(mem_s8(0x80175B52) == 2 ? 0x80152658u : 0x8015266Cu);
        }
    } else if (os == 49) {
        if (!(s->flags_e9 & 1)) {
            if (g_match_rules & 0x10000) {
                // The trait +39 byte as loaded above (its register, sign-extended).
                func_8010D590((s8)t39 == 2 ? 0x80152658u : 0x8015266Cu);
            } else if (o->flags5c & 0x200) {
                mem_w32(blk(0x48), 15);  // reads as down
            }
        }
    }

    s = g_ai_self;
    if ((s->state == 3 && !(s->flags86 & 0x28)) || s->state == 4) {
        u16 t = (u16)(mem_u16(blk(0x5C)) + 1);  // frames running without a target
        mem_w16(blk(0x5C), t);
        if ((s16)t >= 151)
            ai_set_mode(0);  // think
    } else {
        mem_w16(blk(0x5C), 0);
    }

    switch (mem_s32(blk(0x24))) {  // its own situation
    case 3: ai_set_mode(33); break;
    case 6: ai_set_mode(32); break;
    case 38: ai_set_mode(31); break;
    case 7: case 15: case 21: case 43: case 45: func_8010D460(34); break;
    case 16: case 17: case 18: func_8010D460(63); break;
    case 35: func_8010D460(79); break;
    case 36: func_8010D460(80); break;
    case 25: func_8010D460(64); break;
    case 29:
        if (mem_s32(blk(0x00)) != 130)
            func_8010D460(18);
        break;
    case 41: case 42: func_8010D460(117); break;
    case 39: case 40: func_8010D460(116); break;
    case 26:
        if ((u32)(mem_s32(blk(0x00)) - 75) >= 2) {  // not already in 75 / 76
            ai_set_mode(75);
            mem_w32(blk(0x04), 4);  // its step
        }
        break;
    case 13: {
        s32 m = mem_s32(blk(0x00));
        if (m >= 126) {
            if (m != 130 && m != 135)
                func_8010D460(28);
        } else if (m < 124 && m != 29) {
            if (m >= 115 || m < 113)
                func_8010D460(28);
        }
        break;
    }
    default: break;
    }
    if (mem_s32(blk(0x48)) == 46)
        func_8010D460(128);
    if (g_ai_self->state == 169 && (mem_u16(blk(0x8A)) & 1) && g_ai_opp->state == 52 && (g_ai_opp->state_counter & 2))
        func_8010D460(129);
    s = g_ai_self;
    if ((s->flags_e9 & 8) && (s->flags5c & 0x10)) {
        s32 t = mem_s32(blk(0x58)) + 1;  // frames the legal man has been on the apron
        mem_w32(blk(0x58), (u32)t);
        if (t >= 151) {
            mem_w32(blk(0x58), 0);
            ai_set_mode(0);
        }
    } else {
        mem_w32(blk(0x58), 0);
    }
    ai_floor_timer(g_ai_self->slot);
    u32 last = 0x80152684u + 2u * (u32)(s32)g_ai_self->slot;  // the mode the watchdog last saw (No Mercy A_AI_STUCK_MODE)
    u32 time = 0x8015268Cu + 2u * (u32)(s32)g_ai_self->slot;  // frames it has run (No Mercy A_AI_STUCK_TIME)
    s32 mode = mem_s32(blk(0x00));
    if (mem_s16(last) == mode) {
        u16 t = (u16)(mem_u16(time) + 1);
        mem_w16(time, t);
        if ((s16)t >= 300) {
            s32 m = mem_s32(blk(0x00));
            if (m != 30 && m != 116) {
                func_8010D460(0);
                mem_w16(last, (u16)mem_s32(blk(0x00)));
                mem_w16(time, 0);
            }
        }
    } else {
        mem_w16(last, (u16)mode);
        mem_w16(time, 0);
    }
    ai_mode_history_push(g_ai_self->slot);
    ai_mode_run(mem_s32(blk(0x00)));  // g_ai_modes[mode] (0x80152E20), called through the table
}

// Whether no other loaded line-up wrestler is marked: 0 when a wrestler other than the CPU, with
// +0x18 not -1 and flags_e9 0x02, has flags_f1 0x02. No address of its own: inlined twice in
// ai_choose_mode (the loop walks the records from the pointer at 0x80175A74, g_wrestlers).
static s32 ai_no_other_marked() {
    s16 me = g_ai_self->slot;
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (i == me || wf<s16>(w, 0x18) == -1 || !(w->flags_e9 & 2))
            continue;
        if (w->flags_f1 & 2)
            return 0;
    }
    return 1;
}

// N64 0x800FCD10: the CPU's choice (mode 0). In order:
// 1. For a following wrestler (flags_e9 0x01) when no other line-up wrestler is marked: in a hurt
//    state (21-23, 48, 74, 76, 78, 89, 91, 99, 101, 103, 105, 108) each new one counts block +0x5E
//    down; below 0 it sets focus flag 0x04 and re-rolls 0-7. With focus 0x08 it keeps on while its
//    opponent is within 300 and shares a place (flags5c 0x78) with it, else both focus bits clear and
//    it stops; with 0x04 it looks for a wrestler working on it (slot ^ 1's opposite, then | 2) within
//    120: already its opponent -> focus 0x08; else C-right (func_801040D0). Otherwise
//    func_8010DDB8 and stop.
// 2. A line-up wrestler (flags_e9 0x02, not itself flags_f1 0x02) with no other marked: func_8010DDB8.
// 3. Not standing (situation 1 / 48): running (state 3 / 4) 151+ frames without a target presses
//    all four d-pad bits (+0x0E 0x0F00).
// 4. Standing: 0x801758D0[slot] = 1 when the opponent looks weak (perceived health < 30, spirit
//    < 50) and the slot's finisher word 0x80175130 is set, else 0. With partner_flags80 0x02 in state
//    138 it presses R and stops; in 138 otherwise it skips the deciders. The deciders by the
//    where-class: 0x01 / 0x02 func_800FD3DC, 0x04 ai_decide_ring_vs_floor, 0x40 _apron_vs_floor,
//    0x10 _apron_vs_ring, 0x100 / 0x200 func_8010057C, 0x20 func_80100BD0; with the byte 0x800B5D14
//    == 4 also 0x08 func_80101334, 0x80 _apron_vs_apron, 0x800 func_80101CAC, 0x1000 func_8010232C,
//    0x2000 func_80102970, 0x4000 func_80102DCC, 0x8000 ai_think. Then where-class 0x400:
//    ai_decide_floor.
// No Mercy: ai_choose_mode (0x800F0EF0). The marked-wrestler loop reads +0x18 (No Mercy roster_id);
// the hurt states differ; the shared-place mask is 0x78 (No Mercy location 0x7FF). There is no arena
// test: the follower and line-up paths always end in func_8010DDB8 (No Mercy ai_decide_ring_simple
// only with g_arena < 10, else C-right when its opponent is its partner). Standing is situation 48
// (No Mercy 43); not standing has no ladder modes; the hold test is partner_flags80 0x02 and state
// 138 (No Mercy 0x80 and 0x81). The where-class bits and their deciders are this game's (see 4),
// the second group gated on 0x800B5D14 == 4 instead of g_arena < 10 (no backstage decider); there are
// no raised-place deciders, no ai_think under type 0x100000, no mode 144, and no C-left at a down
// opponent with an object near; the floor decider (0x400) runs whatever the arena.
void ai_choose_mode() {
    Wrestler *s = g_ai_self;
    if ((s->flags_e9 & 1) && ai_no_other_marked()) {
        switch (g_ai_self->state) {
        case 21: case 22: case 23: case 48: case 74: case 76: case 78: case 89: case 91: case 99:
        case 101: case 103: case 105: case 108:
            if (!(mem_u8(blk(0x88)) & 4) && mem_s16(blk(0x44)) != g_ai_self->state) {
                mem_w16(blk(0x44), (u16)g_ai_self->state);  // the last hurt state counted
                u16 left = (u16)(mem_u16(blk(0x5E)) - 1);   // the focus count
                mem_w16(blk(0x5E), left);
                if ((s16)left < 0) {
                    mem_w8(blk(0x88), mem_u8(blk(0x88)) | 4);
                    s32 r = rand_pool_next();
                    mem_w16(blk(0x5E), (u16)(r % 8));
                }
            }
            break;
        default:
            mem_w16(blk(0x44), (u16)g_ai_self->state);
            break;
        }
        u8 f = mem_u8(blk(0x88));
        // ai_update's copies of the CPU's and the opponent's point_120 (No Mercy A_AI_SELF_POINT /
        // A_AI_OPP_POINT).
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
        if (f & 8) {
            Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
            if (!func_8013FB14(&sp, &op, 300.0f, nullptr) || !(g_ai_self->flags5c & g_ai_opp->flags5c & 0x78)) {
                mem_w8(blk(0x88), mem_u8(blk(0x88)) & 0xF3);
                return;
            }
            // within 300 and a shared place: on to the line-up check below
        } else {
            if (f & 4) {
                s32 c = (g_ai_self->slot & 1) ^ 1;
                for (s32 pass = 0; pass < 2; pass++) {
                    if (pass == 1)
                        c |= 2;
                    Wrestler *w = &g_wrestlers[c];  // through the pointer at 0x80175A74
                    if (w->opponent != g_ai_self->slot)
                        continue;
                    if (!func_8013FB14(&sp, &w->point_120, 120.0f, nullptr))
                        continue;
                    if (g_ai_self->opponent == c)
                        mem_w8(blk(0x88), mem_u8(blk(0x88)) | 8);
                    else
                        func_801040D0();  // C-right: switch focus
                    return;
                }
            }
            func_8010DDB8();
            return;
        }
    }
    s = g_ai_self;
    if ((s->flags_e9 & 2) && !(s->flags_f1 & 2) && ai_no_other_marked()) {
        func_8010DDB8();
        return;
    }
    s32 sit = mem_s32(blk(0x24));  // its own situation
    if (sit != 1 && sit != 48) {
        if (g_ai_self->state < 5 && g_ai_self->state >= 3 && mem_s16(blk(0x5C)) >= 151)
            mem_w16(blk(0x0E), 0x0F00);  // all four d-pad bits
        return;
    }
    u32 weak = 0x801758D0u + (u32)(s32)g_ai_self->slot;  // the weak-opponent byte (No Mercy 0x8016B718)
    if (mem_s16(blk(0x4C)) < 30 && mem_s16(blk(0x4E)) < 50 &&
        mem_u32(0x80175130u + 4u * (u32)(s32)g_ai_self->slot) != 0)  // the slot's finisher (No Mercy 0x8016B580)
        mem_w8(weak, 1);
    else
        mem_w8(weak, 0);
    s = g_ai_self;
    bool deciders = true;
    if (s->partner_flags80 & 2) {
        if (s->state == 138) {
            mem_w16(blk(0x0E), 16);  // R
            return;
        }
    } else if (s->state == 138) {
        deciders = false;
    }
    if (deciders) {
        if (mem_u16(blk(0x8A)) & 0x01) func_800FD3DC();
        if (mem_u16(blk(0x8A)) & 0x02) func_800FD3DC();
        if (mem_u16(blk(0x8A)) & 0x04) ai_decide_ring_vs_floor();
        if (mem_u16(blk(0x8A)) & 0x40) ai_decide_apron_vs_floor();
        if (mem_u16(blk(0x8A)) & 0x10) ai_decide_apron_vs_ring();
        if (mem_u16(blk(0x8A)) & 0x100) func_8010057C();
        if (mem_u16(blk(0x8A)) & 0x200) func_8010057C();
        if (mem_u16(blk(0x8A)) & 0x20) func_80100BD0();
        if (mem_u8(0x800B5D14) == 4) {  // ? a byte set outside the match (No Mercy tests g_arena < 10 here)
            if (mem_u16(blk(0x8A)) & 0x08) func_80101334();
            if (mem_u16(blk(0x8A)) & 0x80) ai_decide_apron_vs_apron();
            if (mem_u16(blk(0x8A)) & 0x800) func_80101CAC();
            if (mem_u16(blk(0x8A)) & 0x1000) func_8010232C();
            if (mem_u16(blk(0x8A)) & 0x2000) func_80102970();
            if (mem_u16(blk(0x8A)) & 0x4000) func_80102DCC();
            if (mem_u16(blk(0x8A)) & 0x8000) ai_think();
        }
    }
    if (mem_u16(blk(0x8A)) & 0x400)
        ai_decide_floor();
}

// N64 0x800FEAA0: the CPU in the ring, its opponent on the floor (where-class 0x04). After
// ai_decide_tag; under rule 0x04 straight to the tail. Neither legal (flags_e9 0x08): with
// partner_flags80 0x03 50% 51 or 35, else 43. In a tag match (type 0x200) with all three others on
// the floor (flags5c 0x20) and 36 / 37 not recent: 43. A go-out chance (trait +38 at 0x801527D8,
// +150 under rule 0x100) and a dive chance (0x801527CC), both x1.5 in finisher mode (flags_ee 0x04)
// and x0.5 against a finisher-mode opponent. The ropes (situation 43); after a skill roll by the
// opponent's situation: 11 targeting the CPU within 160 (perceived) the trait +36 chance
// (0x801527E4) for 54 (no go-out chance either way, no dive); 15 the dive chance (+200 with
// ai_trait_flag2) for ai_list_pick_floor_a; 16 / 20 (+300) ai_list_pick_floor_b; 17 / 18 (+200)
// both halved; else the dive (+200) halved. Then the dive chance for 30% ai_decide_ring_edge(2) or
// ai_list_pick_floor_b; the go-out chance (zeroed when the count-out, option 0x800A4050 1 / 2, is down
// to its trait +38 margin 0x801525C8 / 0x801525D4) for 43 unless 36 / 37 were recent. Otherwise the
// trait +39 chance (0x801527EC) for 59 (not with flags_ee 0x02), else the weighted list 0x801527B8.
// No Mercy: ai_decide_ring_vs_floor (0x800F2BBC). Rule 0x04 skips to the tail (not in No Mercy); the
// legal test is flags_e9 0x08 (No Mercy 0x10); the partner test is partner_flags80 0x03 (No Mercy
// 0xC0); the tag count reads flags5c 0x20 (No Mercy location 0x04) under type 0x200 (No Mercy
// 0x2000); the go-out bonus is under rule 0x100 (No Mercy 0x4000); the ropes are situation 43 (No
// Mercy 38); the lying case is 20 (No Mercy 19, which falls to the default here); the
// ai_history_count test is inlined as a plain count that is never negative (dead code, as No Mercy's
// mode-1 call). Modes 43 / 51 / 35 / 54 / 59 and recent 36 / 37 (No Mercy 36 / 41 / 32 / 44 / 49 and
// 33 / 34); tables and globals at this game's addresses.
void ai_decide_ring_vs_floor() {
    if (ai_decide_tag())
        return;
    if (!(g_match_rules & 4)) {
        Wrestler *s = g_ai_self;
        if (!(s->flags_e9 & 8) && !(g_ai_opp->flags_e9 & 8)) {
            if (!(s->partner_flags80 & 3)) {
                ai_set_mode(43);
                return;
            }
            ai_set_mode(chance_check(500) ? 51 : 35);
            return;
        }
        if (g_match_type & 0x200) {
            s32 out = 0;
            s16 me = g_ai_self->slot;
            for (s32 i = 0; i < 4; i++)  // through the pointer at 0x80175A74 (g_wrestlers)
                if (i != me)
                    out += (g_wrestlers[i].flags5c & 0x20) != 0;
            // ai_mode_recent(36 / 37, 10), inlined in the original.
            if (out == 3 && !ai_mode_recent(36, 10) && !ai_mode_recent(37, 10)) {
                ai_set_mode(43);
                return;
            }
        }
        s32 t38 = mem_s8(0x80175B68);  // trait +38
        s32 go;
        if (g_match_rules & 0x100)
            go = mem_s16(0x801527D8 + 2 * t38) + 150;
        else
            go = mem_s16(0x801527D8 + 2 * t38);
        s32 dive = mem_s16(0x801527CC + 2 * (s32)mem_s8(0x80175B68));
        if (g_ai_self->flags_ee & 4) {
            go = (s32)((f64)go * 1.5);
            dive = (s32)((f64)dive * 1.5);
        }
        if (g_ai_opp->flags_ee & 4) {
            go = (s32)((f64)go * 0.5);
            dive = (s32)((f64)dive * 0.5);
        }
        if (mem_s32(blk(0x48)) == 43 && ai_decide_ropes())
            return;
        // The CPU's own state history (0x80175798 + 32 x slot): how often 13 is among the first 10.
        s32 n13 = 0;
        for (s32 i = 0; i < 10; i++)
            n13 += mem_s16(0x80175798 + 32u * (u32)(s32)g_ai_self->slot + 2u * (u32)i) == 13;
        if (n13 < 0 && !(g_ai_opp->flags_ee & 4)) {  // ? never: the count is not negative
            ai_set_mode(43);
            return;
        }
        s32 f2 = ai_trait_flag2();
        if (chance_check(mem_s32(blk(0x20)))) {  // skill
            switch (mem_s32(blk(0x48))) {  // the opponent's situation
            case 11:
                dive = 0;
                go = 0;
                if (g_ai_opp->opponent == g_ai_self->slot && (f64)mem_f32(blk(0x60)) < 160.0 &&
                    chance_check(mem_s16(0x801527E4 + 2 * (s32)mem_s8(0x80175B69)))) {  // trait +36
                    ai_set_mode(54);
                    return;
                }
                break;
            case 15:
                if (f2)
                    dive += 200;
                if (chance_check(dive) && ai_list_pick_floor_a(g_ai_self->slot))
                    return;
                break;
            case 16: case 20:
                if (f2)
                    dive += 300;
                if (chance_check(dive) && ai_list_pick_floor_b(g_ai_self->slot))
                    return;
                break;
            case 17: case 18:
                if (f2)
                    dive += 200;
                dive /= 2;
                go /= 2;
                break;
            default:
                if (f2)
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
            s8 opt = mem_s8(0x800A4050);  // the count-out option
            if (opt == 1 || opt == 2) {
                s32 margin = mem_s16((opt == 1 ? 0x801525C8 : 0x801525D4) + 2 * (s32)mem_s8(0x80175B68));
                if (!(mem_s32(0x80175120) - margin > 0))  // g_countout_left
                    go = 0;
            }
            if (chance_check(go)) {
                if (!ai_mode_recent(36, 10) && !ai_mode_recent(37, 10)) {  // inlined in the original
                    ai_set_mode(43);
                    return;
                }
            }
        }
    }
    if (chance_check(mem_s16(0x801527EC + 2 * (s32)mem_s8(0x80175B52))) && !(g_ai_self->flags_ee & 2))  // trait +39
        ai_set_mode(59);
    else
        func_8010D4B8(0x801527B8);
}

// N64 0x80105338: mode 75 (to the corner and up) when the opponent is within the list block's
// reach (+0x58) + 50 of the corner of its own quarter and has stayed down 61+ frames (perceived, else
// a 10% roll); 1 when it did. Not from the floor (flags5c 0x60: sets mode 0), not while the CPU
// is legal (flags_e9 0x08) with the opponent on the floor (flags5c 0x20) under a count-out with fewer
// than 4 counts left, not with the opponent's point beyond z 528, and in tag matches (type 0x200) not
// while the partner is in states 69, 71, 73, 75 or 77.
// No Mercy: ai_try_corner_climb (0x800F6524). The floor test is flags5c 0x60 (No Mercy location
// 0x04); the count-out test is the option byte 0x800A4050 non-zero (No Mercy bit 0x01); the z limit is
// 528 (No Mercy 530); the tag test is type 0x200 (No Mercy 0x2000) on states 69-77 odd (No Mercy
// 66-74 even); the corners are x / z pairs read through func_8013F880 (No Mercy dist_to of Vec3s);
// the mode is 75 (No Mercy 65).
s32 ai_try_corner_climb() {
    const Wrestler *s = g_ai_self;
    if (s->flags5c & 0x60) {
        ai_set_mode(0);  // think
        return 0;
    }
    if ((s->flags_e9 & 8) && (g_ai_opp->flags5c & 0x20) && mem_s8(0x800A4050) != 0 &&
        mem_s32(0x80175120) < 4)  // the count-out option, g_countout_left
        return 0;
    if (528.0 < (f64)mem_f32(0x80175B48))  // the opponent's point copy, z
        return 0;
    if (g_match_type & 0x200) {
        s16 i = (s16)(g_ai_partner->state - 69);
        if ((u32)(s32)i < 9 && !(i & 1))
            return 0;
    }
    s16 q = mem_s16(blk(0x52));  // the opponent's ring quarter
    // ? y is left unset by the asm (stack); func_8013F880 reads only x and z.
    Vec3 corner = {mem_f32(0x80153BF0 + 8 * (s32)q), 0.0f, mem_f32(0x80153BF4 + 8 * (s32)mem_s16(blk(0x52)))};
    Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};  // ai_update's copy of its point_120
    f32 d = func_8013F880(&op, &corner, nullptr);
    if (!((f64)d < (f64)mem_f32(mem_u32(blk(0x94)) + 0x58) + 50.0))  // the list block's reach
        return 0;
    if (mem_s16(blk(0x50)) < 61 && !chance_check(100))  // how long the opponent stays down, perceived
        return 0;
    ai_set_mode(75);
    return 1;
}

// N64 0x801054EC: mode 100 in the ring (where-class 0x01) when the CPU lines up (ai_line_up) with
// the move-set bit attrs +0x34 0x80000: against a lying opponent (situation 20) after a skill roll, or
// one down (perceived) longer than the trait +37 time (0x801529C4); 1 when set.
// No Mercy: ai_try_line_up_on_lying_opponent (0x800F66B8). The lying situation is 20 (No Mercy 19),
// the attrs word is +0x34 (No Mercy +0x38), the table 0x801529C4 and the mode 100 (No Mercy 89).
s32 ai_try_line_up_on_lying_opponent() {
    if (!(mem_u16(blk(0x8A)) & 1))
        return 0;
    if (!(u8)ai_line_up(nullptr))
        return 0;
    if (mem_s32(blk(0x48)) == 20 && chance_check(mem_s32(blk(0x20))) &&
        (mem_u32(g_ai_self->attrs + 0x34) & 0x80000)) {
        ai_set_mode(100);
        return 1;
    }
    if (!(mem_s16(0x801529C4 + 2 * (s32)mem_s8(0x80175AB8)) < mem_s16(blk(0x50))))  // trait +37
        return 0;
    if (!(mem_u32(g_ai_self->attrs + 0x34) & 0x80000))
        return 0;
    ai_set_mode(100);
    return 1;
}

// N64 0x80105950: a dive from the ring at the opponent on the floor near the ring (1 when it set a
// mode): kind 1 mode 72 (move bit attrs +0x34 0x200), kind 0 mode 73 (0x400), kind 2 mode 74
// (0x800). Not as the legal man (flags_e9 0x08) with a count-out set and under 4 counts left; the
// opponent's point within the 0x80155718 limit of the centre line on x or z and short of z 528.
// Kinds 0 / 1 want the opponent down 31+ frames (or in situation 1), and against a downed one (15)
// the move set's word (+0x215C / +0x213C) without bit 0x2000000.
// No Mercy: ai_decide_ring_edge (0x800F6B20). The count-out test is the setting byte 0x800A4050
// being non-zero (No Mercy bit 0x01 of its setting); the centre-line limit is the f64 at 0x80155718
// (not annotated; No Mercy 230.0); the z limit is 528 (No Mercy 530); the move bits are at attrs
// +0x34 (No Mercy +0x38), same masks; the move-set words are +0x215C / +0x213C (No Mercy +0x2588 /
// +0x2564); modes 72 / 73 / 74 (No Mercy 62 / 63 / 64).
s32 ai_decide_ring_edge(s32 kind) {
    if ((g_ai_self->flags_e9 & 8) && mem_s8(0x800A4050) != 0 && mem_s32(0x80175120) < 4)  // count-out setting, g_countout_left
        return 0;
    // the f64 at 0x80155718 is 230.0 (read from the image; not annotated by the disassembler)
    f64 lim = 230.0;
    // the opponent's point copy (0x80175B40, No Mercy's A_AI_OPP_POINT): x, then z
    if (!((f64)absf(mem_f32(0x80175B40)) < lim) && !((f64)absf(mem_f32(0x80175B48)) < lim))
        return 0;
    if (!((f64)mem_f32(0x80175B48) < 528.0))
        return 0;
    s32 m;
    if (kind == 1) {
        if (mem_s16(blk(0x50)) < 31 && mem_s32(blk(0x48)) != 1)  // the opponent's down time / situation
            return 0;
        if (!(mem_u32(g_ai_self->attrs + 0x34) & 0x200))
            return 0;
        if (mem_s32(blk(0x48)) == 15 && (mem_u32(mem_u32(blk(0x90)) + 0x213C) & 0x2000000))  // downed; the move set
            return 0;
        m = 72;  // No Mercy's GoOutsideToOpponent
    } else if (kind < 2) {
        if (kind != 0)
            return 0;
        if (mem_s16(blk(0x50)) < 31 && mem_s32(blk(0x48)) != 1)
            return 0;
        if (!(mem_u32(g_ai_self->attrs + 0x34) & 0x400))
            return 0;
        if (mem_s32(blk(0x48)) == 15 && (mem_u32(mem_u32(blk(0x90)) + 0x215C) & 0x2000000))
            return 0;
        m = 73;  // No Mercy's WalkToEdgeAndDive
    } else {
        if (kind != 2)
            return 0;
        if (!(mem_u32(g_ai_self->attrs + 0x34) & 0x800))
            return 0;
        m = 74;  // No Mercy's WalkToEdgeAndDiveAlternate
    }
    ai_set_mode(m);
    return 1;
}

// N64 0x801075B4: 1 when the CPU can line up with the opponent against a ring side: the side
// beyond the opponent (func_8013F5B0's direction / 2, ^ 2) is more than 60 + 7 x walk_speed away
// (func_8010DB94), and from the CPU's spot on that side's edge (x or z at +-230) the opponent lies
// within 227 of the side's direction (0x80153C20) and within the list block's reach (+0x68) + 50.
// out (when given) gets the side and the frames to walk there.
// No Mercy: ai_line_up (0x800F8594). walk_speed is called (self, null, 2); the side directions are
// at 0x80153C20 (No Mercy 0x8014D1E8); the list block is AI block +0x94; side 3 is its own case and a
// side outside 0-3 leaves the edge point unwritten (No Mercy: the default is side 3), and the edge's
// y is never written (No Mercy zeroes it). Otherwise no difference found.
s32 ai_line_up(s32 *out) {
    f32 speed = walk_speed(g_ai_self, nullptr, 2);
    f32 lo = (f32)((f64)(speed * 7.0f) + 60.0);
    // ai_update's copies of the CPU's and the opponent's point_120 (No Mercy A_AI_SELF_POINT / A_AI_OPP_POINT)
    Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
    Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
    s32 side = (func_8013F5B0(&sp, &op) / 2) ^ 2;  // dir8_to
    f32 d = func_8010DB94(side, &sp);  // the distance to that side
    if (!(lo < d))
        return 0;
    // ? the original never writes the edge point's y (stack left as it was), nor x / z for a side
    // outside 0-3; zero here.
    Vec3 edge = {0.0f, 0.0f, 0.0f};
    switch (side) {
    case 0: edge.x = mem_f32(0x8016C190); edge.z = 230.0f; break;
    case 1: edge.x = 230.0f; edge.z = mem_f32(0x8016C198); break;
    case 2: edge.x = mem_f32(0x8016C190); edge.z = -230.0f; break;
    case 3: edge.x = -230.0f; edge.z = mem_f32(0x8016C198); break;
    default: break;
    }
    s32 rel[4];  // dx, xz length, dz (f32) and the angle (s32)
    f32 dist = func_8013F880(&edge, &op, rel);
    if (abs_i(func_8013F67C(rel[3], mem_s32(0x80153C20 + 4u * (u32)side))) >= 227)  // angle_diff to the side's direction
        return 0;
    if (!((f64)dist < (f64)mem_f32(mem_u32(blk(0x94)) + 0x68) + 50.0))  // the list block's reach
        return 0;
    if (out) {
        out[0] = side;
        out[1] = (s32)(((f64)d - 60.0) / (f64)speed);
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
    s32 count = mem_s16(0x8016C022 + 12u * (u32)slot);
    s32 fav[8], rest[8];
    s32 nf = ai_list_filter(count, fav, rest, 0x80175AC0 + 32u * (u32)slot);
    s32 nr = count - nf;
    auto act = [](s32 move) -> s32 {
        switch (move) {
        case 209: case 210: case 213: case 214:
            // No Mercy's StrikeDownedOpponent (25) / WalkToDownedOpponent (58), by AI block +0x84 vs +0x68
            ai_set_mode(mem_f32(blk(0x84)) < mem_f32(blk(0x68)) ? 58 : 25);
            return 1;
        case 211: case 212: case 215: case 216:
            ai_set_mode(87);  // No Mercy's CLeftOrStrikeAtDownedOpponentVariant1
            return 1;
        default:
            return 0;
        }
    };
    if (nf != 0 && chance_check(nr == 0 ? 1000 : 400) && act(fav[rand_pool_next() % nf]))
        return 1;
    if (nr <= 0)
        return 0;
    return act(rest[rand_pool_next() % nr]);
}

// N64 0x80108CB0: the slot's third CPU list (count 0x8016C024 + 12 x slot, entries 0x8016C150 + 16 x
// slot: 261, 269, 270, 274), not at an opponent on the floor (flags5c 0x20); 1 when it acted. A
// favourite at 50%, else another: 269 ai_try_ground_move(1), 270 (0), 274 (2), 261 the corner climb.
// No Mercy: ai_list_pick_c (0x800F9A70). The floor test is flags5c 0x20 (No Mercy location 0x04);
// the list addresses differ (No Mercy 0x801594E4 / 0x80159630). Otherwise no difference found.
s32 ai_list_pick_c(s32 slot) {
    if (g_ai_opp->flags5c & 0x20)
        return 0;
    s32 count = mem_s16(0x8016C024 + 12u * (u32)slot);
    if (count == 0)
        return 0;
    s32 fav[4], rest[4];
    s32 nf = ai_list_filter(count, fav, rest, 0x8016C150 + 16u * (u32)slot);
    s32 nr = count - nf;
    auto act = [](s32 move) -> s32 {
        switch (move) {
        case 269: return ai_try_ground_move(1);
        case 270: return ai_try_ground_move(0);
        case 274: return ai_try_ground_move(2);
        case 261: return ai_try_corner_climb();
        default: return 0;
        }
    };
    if (nf != 0 && chance_check(500) && act(fav[rand_pool_next() % nf]))
        return 1;
    if (nr <= 0)
        return 0;
    return act(rest[rand_pool_next() % nr]) ? 1 : 0;
}

// N64 0x80108FB4: in the ring (AI block +0x8A bit 0x01) against an opponent down (situation 15)
// longer than a time, with a move-set bit (attrs +0x34): kind 1 mode 102 (45 frames, 0x2000), kind 2
// mode 77 (30, 0x40000), kind 0 mode 103 (60, 0x4000); 1 when set.
// No Mercy: ai_try_ground_move (0x800F9D70). The move bits are at attrs +0x34 (No Mercy +0x38), same
// masks and times; modes 102 / 77 / 103 (No Mercy 91 / 67 / 92).
s32 ai_try_ground_move(s32 kind) {
    s32 t, m;
    u32 bit;
    switch (kind) {
    case 1: t = 45; bit = 0x2000; m = 102; break;   // No Mercy's WalkToOpponentAndGrappleAcrossRopes
    case 2: t = 30; bit = 0x40000; m = 77; break;   // No Mercy's RunAtCarriedOpponent
    case 0: t = 60; bit = 0x4000; m = 103; break;   // No Mercy's GoToCorner
    default: return 0;
    }
    if (!(mem_u16(blk(0x8A)) & 1))  // where: in the ring
        return 0;
    if (mem_s32(blk(0x48)) != 15)  // the opponent's situation: down
        return 0;
    if (!(t < mem_s16(blk(0x50))))  // the opponent's down time
        return 0;
    if (!(mem_u32(g_ai_self->attrs + 0x34) & bit))
        return 0;
    ai_set_mode(m);
    return 1;
}

// N64 0x80109E48: the slot's fourth CPU list (count 0x8016C026 + 12 x slot, entries 0x80175818 + 12 x
// slot: 256, 273, 278), not at an opponent on the floor (flags5c 0x20); 1 when it acted. A favourite
// at 50%, else another: 273 ai_try_run_at_dazed_opponent, 278 ai_try_line_up_on_lying_opponent, 256
// the corner climb.
// No Mercy: ai_list_pick_d (0x800FA920). The floor test is flags5c 0x20 (No Mercy location 0x04);
// the list addresses differ (No Mercy 0x801594E6 / 0x8016B620); the two pick arrays are 4 words each
// on the stack (No Mercy's port uses 3). Otherwise no difference found.
s32 ai_list_pick_d(s32 slot) {
    if (g_ai_opp->flags5c & 0x20)
        return 0;
    s32 count = mem_s16(0x8016C026 + 12u * (u32)slot);
    if (count == 0)
        return 0;
    s32 fav[4], rest[4];
    s32 nf = ai_list_filter(count, fav, rest, 0x80175818 + 12u * (u32)slot);
    s32 nr = count - nf;
    auto act = [](s32 move) -> s32 {
        switch (move) {
        case 273: return ai_try_run_at_dazed_opponent();
        case 278: return ai_try_line_up_on_lying_opponent();
        case 256: return ai_try_corner_climb();
        default: return 0;
        }
    };
    if (nf != 0 && chance_check(500) && act(fav[rand_pool_next() % nf]))
        return 1;
    if (nr <= 0)
        return 0;
    return act(rest[rand_pool_next() % nr]) ? 1 : 0;
}

// N64 0x8010A034: mode 77 against a dazed opponent (situation 16) down 31+ frames, where AI block
// +0x8A has any of 0x1011, with the move-set bit attrs +0x34 0x20000 (or, in finisher mode, flags_ee
// 0x04, the u16 attrs +0x38 0x2000); 1 when set.
// No Mercy: ai_try_run_at_dazed_opponent (0x800FAB0C). The where mask is 0x1011 (No Mercy 0x09); the
// finisher-mode bit is the u16 at attrs +0x38 0x2000 (No Mercy +0x3C 0x800), the plain bit attrs
// +0x34 0x20000 (No Mercy +0x38, same mask); mode 77 (No Mercy 67).
s32 ai_try_run_at_dazed_opponent() {
    const Wrestler *s = g_ai_self;
    if (!(mem_u16(blk(0x8A)) & 0x1011))
        return 0;
    if (mem_s32(blk(0x48)) != 16)  // the opponent's situation: dazed
        return 0;
    if (mem_s16(blk(0x50)) < 31)  // the opponent's down time
        return 0;
    if (!((s->flags_ee & 4) && (mem_u16(s->attrs + 0x38) & 0x2000)) && !(mem_u32(s->attrs + 0x34) & 0x20000))
        return 0;
    ai_set_mode(77);  // No Mercy's RunAtCarriedOpponent
    return 1;
}

// The two floor move lists' picker (ai_list_pick_floor_a / _b): no address of its own, the original
// has it inlined in both. With the opponent on the floor (flags5c 0x20), a chance (`fav_chance`) for
// a random favourite, else (or when it fails to act) a random other entry: 265
// ai_decide_ring_edge(1), 266 ai_decide_ring_edge(0), 268 mode 46, `climb_move` ai_try_corner_climb.
static s32 ai_list_pick_floor(s32 slot, u32 count_at, u32 list, s32 fav_chance, s32 climb_move) {
    (void)slot;
    if (!(g_ai_opp->flags5c & 0x20))
        return 0;
    s32 count = mem_s16(count_at);
    if (count == 0)
        return 0;
    s32 fav[4], rest[4];
    s32 nf = ai_list_filter(count, fav, rest, list);
    s32 nr = count - nf;
    auto act = [&](s32 move) -> s32 {
        if (move == 265)
            return ai_decide_ring_edge(1);
        if (move == 266)
            return ai_decide_ring_edge(0);
        if (move == 268) {
            ai_set_mode(46);  // No Mercy's WalkToOpponent
            return 1;
        }
        if (move == climb_move)
            return ai_try_corner_climb();
        return 0;
    };
    if (nf != 0 && chance_check(fav_chance)) {
        if (act(fav[rand_pool_next() % nf]))
            return 1;
    }
    if (nr <= 0)
        return 0;
    return act(rest[rand_pool_next() % nr]) ? 1 : 0;
}

// N64 0x8010A0DC: the slot's fifth CPU list (count 0x8016C028 + 12 x slot, entries 0x80174F00 + 16 x
// slot: 264-268) at a 40% favourite chance; 264 is the corner climb. See ai_list_pick_floor.
// No Mercy: ai_list_pick_floor_a (0x800FABB4). The floor test is flags5c 0x20 (No Mercy location
// 0x04); the list addresses differ (No Mercy 0x801594E8 / 0x8016B300); 268 is mode 46 (No Mercy 37).
s32 ai_list_pick_floor_a(s32 slot) {
    return ai_list_pick_floor(slot, 0x8016C028 + 12u * (u32)slot, 0x80174F00 + 16u * (u32)slot, 400, 264);
}

// N64 0x8010A2F0: the slot's sixth CPU list (count 0x8016C02A + 12 x slot, entries 0x8016C1A0 + 16 x
// slot) at a 50% favourite chance; 263 is the corner climb. See ai_list_pick_floor.
// No Mercy: ai_list_pick_floor_b (0x800FADC8). The floor test is flags5c 0x20 (No Mercy location
// 0x04); the list addresses differ (No Mercy 0x801594EA / 0x80159680); 268 is mode 46 (No Mercy 37).
s32 ai_list_pick_floor_b(s32 slot) {
    return ai_list_pick_floor(slot, 0x8016C02A + 12u * (u32)slot, 0x8016C1A0 + 16u * (u32)slot, 500, 263);
}

// N64 0x8010A868: at AI set-up, the slot's finisher (0x80175130 + 4 x slot) to one of 27 classes
// (0-26; some by the attribute record's +0x30 bit 0x04), and the class's u16 (0x80152DB4 + 2 x class)
// to the slot's AI block +0x8C; 0 for a move with no class.
// No Mercy: ai_style_class (0x800FB35C). The class table differs: 25-65 is class 1, or 0 when
// attrs +0x30 has bit 0x04 (No Mercy always 1); 70-72 is class 2, or 3 with that bit (No Mercy 70 ->
// 2 only); 73-76 -> 4, 77-80 -> 5, 81-83 -> 6, 86 / 94 -> 7, 90 / 98 -> 8, 102 -> 9, 104 -> 18,
// 105 -> 19, 108 / 113 -> 10, 118 / 123 -> 11, 128 / 129 -> 12, 130 / 132 -> 13, 134 / 136 -> 14,
// 138 / 139 -> 15, 186 / 188 / 190 -> 16, 192-198 even -> 17, 200 / 202 -> 20, 205 -> 21, 256 -> 22,
// 257 -> 23, 273 -> 25, 275 -> 26, 278 -> 24 (No Mercy's map is shifted and has 26 classes); the
// finisher is at 0x80175130 (No Mercy 0x8016B580), the class words at 0x80152DB4 (No Mercy
// 0x80145924), and the result goes to AI block +0x8C of 152-byte blocks at 0x8016C1E0 (No Mercy +0x84
// of 176-byte blocks at 0x801596C0).
void ai_style_class(s32 slot) {
    s32 c = -1;
    switch (mem_s32(0x80175130 + 4u * (u32)slot)) {
    case 5: case 10: case 15: case 20: c = 0; break;
    case 25: case 30: case 35: case 40: case 45: case 50: case 55: case 60: case 65:
        // The original indexes the records with the slot unchecked.
        if ((u32)slot >= 4)
            VP_UNPORTED("ai_style_class slot outside g_wrestlers");
        c = (mem_u32(g_wrestlers[slot].attrs + 0x30) & 4) == 0;  // ? attrs +0x30 bit 0x04 picks class 0
        break;
    case 70: case 71: case 72:
        // The original indexes the records with the slot unchecked.
        if ((u32)slot >= 4)
            VP_UNPORTED("ai_style_class slot outside g_wrestlers");
        c = (mem_u32(g_wrestlers[slot].attrs + 0x30) & 4) ? 3 : 2;
        break;
    case 73: case 74: case 75: case 76: c = 4; break;
    case 77: case 78: case 79: case 80: c = 5; break;
    case 81: case 82: case 83: c = 6; break;
    case 86: case 94: c = 7; break;
    case 90: case 98: c = 8; break;
    case 102: c = 9; break;
    case 104: c = 18; break;
    case 105: c = 19; break;
    case 108: case 113: c = 10; break;
    case 118: case 123: c = 11; break;
    case 128: case 129: c = 12; break;
    case 130: case 132: c = 13; break;
    case 134: case 136: c = 14; break;
    case 138: case 139: c = 15; break;
    case 186: case 188: case 190: c = 16; break;
    case 192: case 194: case 196: case 198: c = 17; break;
    case 200: case 202: c = 20; break;
    case 205: c = 21; break;
    case 256: c = 22; break;
    case 257: c = 23; break;
    case 273: c = 25; break;
    case 275: c = 26; break;
    case 278: c = 24; break;
    default: break;
    }
    u32 block = 0x8016C1E0 + 152u * (u32)slot;  // the slot's AI block
    if (c == -1)
        mem_w16(block + 0x8C, 0);
    else
        mem_w16(block + 0x8C, mem_u16(0x80152DB4 + 2u * (u32)c));  // the plan's target bits by class
}

// N64 0x8010D030: a wrestler's situation class for the CPU from its state, step and flags (ai_update
// stores the CPU's own in AI block +0x24 and its opponent's in +0x48). State 0x33 (settle) keeps
// `prev`, other unlisted states give 0; flags8c 0x20 makes it 23 and 0x40 24 (checked last). `self`
// is the CPU: its own run, strike or grapple attempt reads as its own action from the first step.
// No Mercy: ai_situation (0x800FCBB0). The state that keeps `prev` is 0x33 (No Mercy 0x30) and most
// class numbers differ (this game's run to 65): running with flags86 0x08 gives 31 / 32 (No Mercy
// 30 / 31), the turnbuckle perch 26 (25), lying steps 4-6 20 (19), the over-the-top state 46 under
// AI flags 0x40 with flags5c 0x10 (No Mercy 41 with location 0x02), flags8c 0x20 / 0x40 23 / 24
// (22 / 23); the states and their groupings follow this game's jump table (0x80155F70).
s32 ai_situation(const Wrestler *w, const Wrestler *self, s32 prev) {
    s32 c = (w->state == 0x33) ? prev : 0;  // settle keeps the previous class
    switch (w->state) {  // jump table 0x80155F70 on state - 1, states 1-177
    case 0x01: case 0x02: case 0x8A:  // stand, apron corner walk, carry
        c = 1;
        break;
    case 0x03: case 0x1E:  // run, run hop over
        c = 2;
        if (!(w->flags86 & 0x20))
            break;
        if (w->slot == self->slot || !(w->flags86 & 8))
            c = 3;
        else
            c = (w->flags86 & 0x40) ? 32 : 31;
        break;
    case 0x04:  // run rebound
        c = (w->flags86 & 0x20) ? 3 : 4;
        break;
    case 0x06:  // run R move
        c = 5;
        break;
    case 0x07: case 0x08: case 0x1A: case 0x1F: case 0x20: case 0x21:  // shoulder block, weapon strike, corner rebound strike, apron strikes
    case 0x23: case 0x24: case 0x25: case 0x26: case 0x27:             // strong strike, get-up attack, weapon swing
    case 0x29: case 0x2A: case 0x2B: case 0x2C: case 0x2D: case 0x2E: case 0x2F:  // break up, strike at held upside down
    case 0xAC: case 0xAD:  // strike from a raised place at the floor
        c = 8;
        break;
    case 0x09: case 0x4F: case 0x50: case 0x74:  // apron dodge, block, block hit, grapple evade
        c = 14;
        break;
    case 0x0A:  // turnbuckle perch
        if (w->act_flags & 0xB)
            c = 26;
        break;
    case 0x0B:  // whip attacker
        c = 29;
        break;
    case 0x0C:  // whip runner
        c = 30;
        break;
    case 0x11: case 0x13:  // apron lockup C-down
        c = 33;
        break;
    case 0x12: case 0x14:  // apron lockup pushed
        c = 34;
        break;
    case 0x15: case 0x16: case 0x17: case 0x30:  // run into corner, run knockout fall, knocked down
        c = 51;
        break;
    case 0x18: case 0x37:  // corner slump, held upside down
        c = 21;
        break;
    case 0x1B: case 0x1C:  // taunt, corner taunt
        c = 48;
        break;
    case 0x1D:
        c = 63;
        break;
    case 0x22:  // strike
        if (w->slot == self->slot || w->state_step >= 2)
            c = 8;
        break;
    case 0x28: case 0x6A:  // weapon ground attack, running target move
        c = 9;
        break;
    case 0x31: case 0x48: case 0x4A: case 0x4C: case 0x4E: case 0x56: case 0x57:  // TKO check, pin defender, ground grappled, held
        c = 7;
        break;
    case 0x34:  // down: steps 0-3 15, steps 4-6 20, later steps 0
        if (w->state_step < 4)
            c = 15;
        else if ((u16)(w->state_step - 4) < 3)
            c = 20;
        break;
    case 0x35:  // dazed
        c = 16;
        break;
    case 0x36: case 0x76:  // off balance, grapple deflected
        c = 18;
        break;
    case 0x38:  // knocked back
        c = 17;
        break;
    case 0x39:  // cover approach
        c = 58;
        break;
    case 0x3B:  // pickup attacker
        c = 59;
        break;
    case 0x3F:  // place up
        c = 22;
        break;
    case 0x45: case 0x47: case 0x4D:  // cover from standing, pin attacker
        c = 61;
        break;
    case 0x49: case 0x4B:  // ground grapple approach, hold
        c = 62;
        break;
    case 0x51:
        c = 52;
        break;
    case 0x52:  // get up
        c = 25;
        break;
    case 0x53:  // grapple attempt
        if (w->slot == self->slot) {
            c = 11;
            break;
        }
        switch (w->state_step) {  // jump table 0x80156238, steps 0-8
        case 0: case 1: case 2: case 3:
            c = 1;
            break;
        case 4: case 7: case 8:
            c = 11;
            break;
        case 5:
            c = 17;
            break;
        default:  // step 6, or outside 0-8: unchanged
            break;
        }
        break;
    case 0x54:  // grapple attacker
        c = 13;
        break;
    case 0x55:  // grapple defender
        if (w->state_step == 2)
            c = 6;
        break;
    case 0x58: case 0x66: case 0x68:  // move attacker, chain move, carry move
        c = 49;
        break;
    case 0x59: case 0x67: case 0x69:  // move defender, chain move defender, carry move defender
        c = 50;
        break;
    case 0x5A:  // grapple strikes attacker
        c = 37;
        break;
    case 0x5B:  // grapple strikes defender
        c = 38;
        break;
    case 0x5C: case 0x5E:  // ground strikes start / approach, attacker
        c = 39;
        break;
    case 0x5D: case 0x5F:  // ground strikes start / approach, defender
        c = 41;
        break;
    case 0x60:  // ground strikes attacker
        c = 40;
        break;
    case 0x61:  // ground strikes defender
        c = 42;
        break;
    case 0x63: case 0x65:  // move follow-up defender, runner countered
        c = 12;
        break;
    case 0x6B:
        c = 10;
        break;
    case 0x6C:  // hit while down
        c = 15;
        break;
    case 0x72:  // catch holder
        c = 35;
        break;
    case 0x73:  // catch held
        c = 36;
        break;
    case 0x77: case 0x9C:  // climb onto, climb
        c = 54;
        break;
    case 0x78: case 0x9D:
        c = 53;
        break;
    case 0x79:  // over the ropes: under the over-the-top rule (AI flags 0x40) with flags5c 0x10
        if ((mem_u8(blk(0x88)) & 0x40) && (w->flags5c & 0x10))
            c = 46;
        break;
    case 0x7A: case 0x7B: case 0x7E: case 0x7F: case 0x80: case 0x81: case 0xAE:  // rope taunt, apron dive, running move
        c = 27;
        break;
    case 0x7C: case 0x7D:  // apron move
        c = 28;
        break;
    case 0x82: case 0x83: case 0x84: case 0x85: case 0x86:  // dive
        c = 26;
        break;
    case 0x88:  // rear lift
        c = 44;
        break;
    case 0x89:  // lift object
        c = 45;
        break;
    case 0x8B:  // carried
        c = 43;
        break;
    case 0x93:
        c = 55;
        break;
    case 0x99:  // spin dazed
        c = 56;
        break;
    case 0xA0: case 0xA1:  // leapfrog, run dodge
        c = 47;
        break;
    case 0xA7:  // run in
        c = 57;
        break;
    case 0xA9:  // run to side
        c = 60;
        break;
    case 0xAA:
        c = 65;
        break;
    case 0xAB:
        c = 64;
        break;
    case 0xB0:
        c = 6;
        break;
    case 0xB1:
        c = 19;
        break;
    default:
        break;
    }
    if (w->flags8c & 0x20)
        c = 23;
    if (w->flags8c & 0x40)
        c = 24;
    return c;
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

// N64 0x8010DC20: 1 when b faces a: |func_8013F67C(the angle from a's point_120 to b's, b's facing)|
// >= 1024 (b turned within a quarter of the direction back toward a).
// No Mercy: ai_faced_by (0x800FD694). The angle is the fourth word of func_8013F880's out record
// (No Mercy angle_to); otherwise no difference found.
s32 ai_faced_by(const Wrestler *a, const Wrestler *b) {
    Vec4 rel;  // x dx, y the distance, z dz, w the angle (an s32)
    func_8013F880(&a->point_120, &b->point_120, &rel);
    s32 angle;
    std::memcpy(&angle, &rel.w, 4);
    return abs_i(func_8013F67C(angle, b->facing)) >= 1024 ? 1 : 0;
}

// N64 0x8010DF54: mode 1, the grapple attempt: A (step 0), then standing (own situation 1) within 160
// (perceived) a skill roll: against a striker (8) mode 56, a grappler (11) 75% mode 24 (the L
// counter) else 53; anything else (and out of reach or a failed roll) mode 0; while its own grapple
// attempt (11) runs it waits.
// No Mercy: ai_mode_1_engage (0x800FD98C). The reply modes are 56 / 24 / 53 (No Mercy 46 / 21 / 43);
// ai_set_mode is inlined.
void ai_mode_1_engage() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        mem_w16(blk(0x0C), 0x8000);  // hold A
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    s32 own = mem_s32(blk(0x24));  // its own situation
    if (own == 11)
        return;
    if (own == 1 && (f64)mem_f32(blk(0x60)) < 160.0 && chance_check(mem_s32(blk(0x20)))) {  // perceived distance, skill
        s32 so = mem_s32(blk(0x48));  // the opponent's situation
        if (so == 8) {
            ai_set_mode(56);
            return;
        }
        if (so == 11) {
            ai_set_mode(chance_check(750) ? 24 : 53);  // 24: the L counter
            return;
        }
    }
    ai_set_mode(0);  // think
}

// The running counter (no address of its own: inlined in modes 3, 4 / 5, 13 and 14 / 15, as No
// Mercy's file-local ai_run_counter): a skill roll, then by rand_pool_next under 200 R (0x10), under
// 600 L (0x20), else (or on a failed roll) mode 132 (No Mercy 119, keep running).
static void ai_run_counter() {
    if (!chance_check(mem_s32(blk(0x20)))) {  // skill
        ai_set_mode(132);
        return;
    }
    s32 r = rand_pool_next();
    if (r < 200)
        mem_w16(blk(0x0C), 0x10);
    else if (r < 600)
        mem_w16(blk(0x0C), 0x20);
    else
        ai_set_mode(132);
}

// N64 0x8010E4F0: mode 3, a run and a running attack. Step 0: not against a down opponent (15) and
// with where-class 0x8401: C-down (run). Step 1: rebounding (4) mode 132; 5 or its own grapple
// attempt (11) stays; running (2) at the run's step 2: within 170 (perceived) a skill roll against a
// striker or grappler (8 / 11) presses L; within 160 of an opponent with flags5c 0x03 or down (15)
// the running counter, else A. Anything else: mode 0.
// No Mercy: ai_mode_3_run_in_and_counter (0x800FDCD8). The where-class is AI block +0x8A tested with
// 0x8401 (No Mercy +0x82 with 0x101); the rebound and counter mode is 132 (No Mercy 119); the
// opponent test is flags5c 0x03 (No Mercy flags80 0x03); ai_set_mode is inlined.
void ai_mode_3_run_in_and_counter() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        if (mem_s32(blk(0x48)) == 15 || !(mem_u16(blk(0x8A)) & 0x8401)) {
            ai_set_mode(0);  // think
            return;
        }
        mem_w16(blk(0x0C), 4);  // C-down: run
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    s32 own = mem_s32(blk(0x24));
    if (own == 4) {
        ai_set_mode(132);
        return;
    }
    if (own == 5 || own == 11)
        return;
    if (own != 2) {
        ai_set_mode(0);
        return;
    }
    if (g_ai_self->state_step != 2)
        return;
    if ((f64)mem_f32(blk(0x60)) < 170.0 && chance_check(mem_s32(blk(0x20)))) {
        s32 so = mem_s32(blk(0x48));
        if (so == 8 || so == 11) {
            mem_w16(blk(0x0C), 0x20);  // L
            return;
        }
    }
    if (!((f64)mem_f32(blk(0x68)) < 160.0))  // the distance to the opponent
        return;
    if ((g_ai_opp->flags5c & 3) || mem_s32(blk(0x48)) == 15)
        ai_run_counter();
    else
        mem_w16(blk(0x0C), 0x8000);  // A
}

// N64 0x8010E7A8: modes 4 / 5. Needs attrs +0x34 bits 0x1800000 and an opponent not down (15). Step 0:
// the ring side beyond the opponent (angle_to_side of the angle from it to the CPU, kept at
// 0x8015DA00); within 170 of that side 15 frames walking clear (the d-pad at 0x80153068 by side, or
// at 0x80153070 when the next side, 0x80153078, is within 170 too; 45 frames the other way when
// already held), else on to step 2. Step 2 picks the d-pad along the side toward the opponent, step 3
// walks to within 15 of its line; step 4 (by which way the opponent faces mode 4 or 5 goes on, else
// mode 111 with the mode noted in +0x8E) C-down with the side's d-pad (0x80153C50); steps 5 / 6 wait
// through the rope rebound; step 7 as mode 3's run, with A within 130.
// No Mercy: ai_mode_4_line_up_and_run_in (0x800FDEB8). The attribute word is +0x34 (No Mercy +0x38);
// the side is kept in the global 0x8015DA00 (No Mercy AI block +0x9C); the return mode is +0x8E
// (No Mercy +0x86); the detour mode is 111 (No Mercy 100) and the rebound / counter mode 132 (119);
// the opponent test is flags5c 0x03 (No Mercy flags80 0x03); the side distance (func_8010DB94, No
// Mercy ai_side_distance) and ai_faced_by are inlined, as are No Mercy's file-local line-up helpers
// and ai_set_mode; tables at 0x80153068 / 0x80153078 / 0x80153C50 (No Mercy 0x80145C54 /
// 0x80145C64 / 0x8014D218).
void ai_mode_4_line_up_and_run_in() {
    // ai_update's copies of the opponent's and the CPU's point_120 (No Mercy A_AI_OPP_POINT / A_AI_SELF_POINT).
    Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
    Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
    switch ((u32)mem_s32(blk(0x04))) {  // jump table 0x80156330, steps 0-7
    case 0: {
        if (!(mem_u32(g_ai_self->attrs + 0x34) & 0x1800000)) {
            ai_set_mode(0);  // think
            return;
        }
        if (mem_s32(blk(0x48)) == 15) {
            ai_set_mode(0);
            return;
        }
        Vec4 rel;  // w: the angle from the opponent to the CPU (an s32)
        func_8013F880(&op, &sp, &rel);
        s32 angle;
        std::memcpy(&angle, &rel.w, 4);
        mem_w32(0x8015DA00, (u32)angle_to_side(angle));  // the side beyond the opponent
        s32 side = mem_s32(0x8015DA00);
        // The asm inlines func_8010DB94 (230 - z / 230 - x / z + 230 / x + 230 for sides 0-3; another
        // side leaves the result register as it was: angle_to_side gives 0-3 only).
        if (170.0 < (f64)func_8010DB94(side, &op)) {
            mem_w32(blk(0x18), 0);   // the mode's own timer
            mem_w32(blk(0x04), 2);
            return;
        }
        mem_w32(blk(0x18), 15);
        u32 words = 0x80153070;  // the next side is near too
        if (170.0 < (f64)func_8010DB94(mem_s32(0x80153078 + 4u * (u32)side), &op))  // the next side
            words = 0x80153068;
        u16 b = mem_u16(words + 2u * (u32)mem_s32(0x8015DA00));
        mem_w16(blk(0x10), b);  // pending
        if ((u32)b & (u32)g_ai_self->dpad_held) {
            mem_w32(blk(0x18), 45);
            mem_w16(blk(0x10), mem_u16(0x80153068 + 2u * (u32)(mem_s32(0x8015DA00) ^ 2)));
        }
        mem_w32(blk(0x04), 1);
        return;
    }
    case 1: {
        if (mem_s32(blk(0x24)) != 1) {
            ai_set_mode(0);
            return;
        }
        s32 t = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)t);
        if (t <= 0)
            mem_w32(blk(0x04), 0);
        else
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // hold the pending d-pad
        return;
    }
    case 2: {
        if (mem_s32(blk(0x24)) != 1) {
            ai_set_mode(0);
            return;
        }
        s32 side = mem_s32(0x8015DA00);
        if (side == 1 || side == 3)
            mem_w16(blk(0x10), op.z < sp.z ? 1024 : 2048);
        else if (side == 0 || side == 2)
            mem_w16(blk(0x10), op.x < sp.x ? 512 : 256);
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 3: {
        if (mem_s32(blk(0x24)) != 1) {
            ai_set_mode(0);
            return;
        }
        s32 side = mem_s32(0x8015DA00);
        f32 d;
        if (side == 0 || side == 2)
            d = absf(sp.x - op.x);
        else if (side == 1 || side == 3)
            d = absf(sp.z - op.z);
        else
            // ? The original compares whatever f0 holds (angle_to_side only gives 0-3).
            VP_UNPORTED("line-up side outside 0-3");
        if ((f64)d < 15.0)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));
        return;
    }
    case 4: {
        if (mem_s32(blk(0x48)) == 15) {
            ai_set_mode(0);
            return;
        }
        mem_w16(blk(0x8E), 0);  // the mode to come back to
        s32 want = ai_faced_by(g_ai_self, g_ai_opp) ? 4 : 5;  // inlined in the asm
        if (mem_s32(blk(0x00)) != want) {
            mem_w16(blk(0x8E), (u16)mem_s32(blk(0x00)));
            ai_set_mode(111);
            return;
        }
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        mem_w16(blk(0x0C), (u16)(mem_u16(0x80153C50 + 2u * (u32)mem_s32(0x8015DA00)) | 4));  // the side's d-pad + C-down
        return;
    }
    case 5: {
        s32 own = mem_s32(blk(0x24));
        if (own == 2)
            return;
        if (own == 4)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(0);
        return;
    }
    case 6: {
        s32 own = mem_s32(blk(0x24));
        if (own == 2)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else if (own != 4)
            ai_set_mode(0);
        return;
    }
    case 7: {
        s32 own = mem_s32(blk(0x24));
        if (own == 4) {
            ai_set_mode(132);
            return;
        }
        if (own == 5 || own == 11)
            return;
        if (own != 2) {
            ai_set_mode(0);
            return;
        }
        if (g_ai_self->state_step != 2)
            return;
        if ((f64)mem_f32(blk(0x60)) < 170.0 && chance_check(mem_s32(blk(0x20)))) {
            s32 so = mem_s32(blk(0x48));
            if (so == 8 || so == 11) {
                mem_w16(blk(0x0C), 0x20);  // L
                return;
            }
        }
        if (!((f64)mem_f32(blk(0x68)) < 130.0))
            return;
        if ((g_ai_opp->flags5c & 3) || mem_s32(blk(0x48)) == 15)
            ai_run_counter();
        else
            mem_w16(blk(0x0C), 0x8000);  // A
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
        mem_w16(blk(0x0C), 0x10);
        s32 r = rand_pool_next();
        mem_w32(blk(0x18), (u32)(r & 0xC));  // the mode's own timer
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
    } else if (step == 1) {
        s32 t = mem_s32(blk(0x18));
        mem_w16(blk(0x0C), 0x10);
        t--;
        mem_w32(blk(0x18), (u32)t);
        if (t < 0)
            ai_set_mode(0);  // think
    }
}

// N64 0x8010FBF8: mode 13, a run with a planned attack. Step 0: C-down, and the follow-up in +0x10
// with its reach in the global 0x8015DA08: from a raised place (where-class 0x200) B at 175; armed
// with no weak-opponent plan B at the list block's +0x70; else the evade direction picks a running
// move (list 3, the direction's d-pad added for its entries 5 / 6) or, with none, list 2 (flags 1
// with the plan or mode flag 0x01, else 2), the reach from the list block entry. Step 1: rebounding
// (4) mode 132; running (2) at the run's step 2: within 170 a skill roll against a striker or
// grappler: armed all four d-pad bits pressed (0x0F00), else L; within reach + 20 of an opponent with
// flags5c 0x05 the running counter, else the prepared input; 5 / 8 stay; anything else mode 0.
// No Mercy: ai_mode_10_evade (0x800FEE64). The reach is the global 0x8015DA08, written once at the
// end of step 0 (No Mercy AI block +0xA0, zeroed first); the raised-place bit is where-class 0x200
// at +0x8A (No Mercy 0x80 at +0x82); armed it always takes B (No Mercy R under rule 0x2000); the d-pad
// table 0x80153C90 is indexed by the direction unmasked (No Mercy dir8_buttons masks & 7); the list
// block is AI block +0x94 (No Mercy +0x8C); the opponent test is flags5c 0x05 (No Mercy flags80
// 0x05); the rebound / counter mode is 132 (No Mercy 119); ai_set_mode is inlined.
void ai_mode_13_evade() {
    s32 step = mem_s32(blk(0x04));
    Wrestler *s = g_ai_self;
    if (step == 0) {
        f32 reach;
        mem_w16(blk(0x0C), 4);  // C-down: run
        if (mem_u16(blk(0x8A)) & 0x200) {
            mem_w16(blk(0x10), 0x4000);  // B
            reach = 175.0f;
        } else if (mem_s8(0x801758D0 + (u32)(s32)s->slot) == 0 && (s->flags_ef & 1)) {  // no weak-opponent plan, armed
            mem_w16(blk(0x10), 0x4000);
            reach = mem_f32(mem_u32(blk(0x94)) + 0x70);
        } else {
            s32 dir = ai_evade_direction();
            s32 f = (mem_s8(0x801758D0 + (u32)(s32)g_ai_self->slot) != 0 || (mem_u8(blk(0x88)) & 1)) ? 1 : 2;
            s32 idx = 0;  // ai_pick_grapple_move always writes it (the original leaves the slot unset)
            if (dir == -1) {
                mem_w16(blk(0x10), ai_pick_grapple_move(f, 2, &idx));
            } else {
                mem_w16(blk(0x10), ai_pick_grapple_move(f, 3, &idx));
                if ((u32)(idx - 5) < 2)
                    mem_w16(blk(0x0C), (u16)(mem_u16(blk(0x0C)) | mem_u16(0x80153C90 + 2u * (u32)dir)));
            }
            reach = mem_f32(mem_u32(blk(0x94)) + 8u * (u32)idx);
        }
        mem_wf32(0x8015DA08, reach);
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    s32 own = mem_s32(blk(0x24));
    if (own == 4) {
        ai_set_mode(132);
        return;
    }
    if (own == 5 || own == 8)
        return;
    if (own != 2) {
        ai_set_mode(0);
        return;
    }
    if (g_ai_self->state_step != 2)
        return;
    if ((f64)mem_f32(blk(0x60)) < 170.0 && chance_check(mem_s32(blk(0x20)))) {
        s32 so = mem_s32(blk(0x48));
        if (so == 8 || so == 11) {
            if (g_ai_self->flags_ef & 1)
                mem_w16(blk(0x0E), 0x0F00);  // pressed: all four d-pad bits
            else
                mem_w16(blk(0x0C), 0x20);    // L
            return;
        }
    }
    if (!((f64)mem_f32(blk(0x68)) < (f64)mem_f32(0x8015DA08) + 20.0))
        return;
    if (g_ai_opp->flags5c & 5)
        ai_run_counter();
    else
        mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // the prepared input
}

// N64 0x801100D8: modes 14 / 15, side-steps off the line (the d-pad for the 8-way direction from the
// opponent to the CPU, turned a quarter either way 50 / 50 when that points within 768 of the CPU's
// own direction from the ring's centre while more than 150 from it), then past 185 C-down and a
// strike: 14 B (reach the list block's +0x18), 15 A + B (+0x20), the reach in the global 0x8015DA0C.
// On the run: L at a striker or grappler within 170 after a skill roll, the strike within reach + 25,
// or at an opponent with flags5c 0x05 the running counter.
// No Mercy: ai_mode_11_side_step_and_run (0x800FF288). The distance from the centre is func_8013F880
// from a zero point (No Mercy vec2_len) and the centre's direction func_8013F5B0 from it (No Mercy
// angle_dir8(vec_xz_angle)); the reach is the global 0x8015DA0C, not cleared in step 0 (No Mercy AI
// block +0xA0, cleared); the mode tested is 14 (No Mercy 11); the list block is AI block +0x94 (No
// Mercy +0x8C); the opponent test is flags5c 0x05 (No Mercy flags80 0x05); the rebound / counter mode
// is 132 (No Mercy 119); ai_set_mode is inlined.
void ai_mode_14_side_step_and_run() {
    switch (mem_s32(blk(0x04))) {
    case 0: {
        // ai_update's copies of the opponent's and the CPU's point_120.
        Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
        Vec3 origin = {0.0f, 0.0f, 0.0f};  // the original sets x and z only; func_8013F880 / func_8013F5B0 read x / z
        s32 d = func_8013F5B0(&op, &sp);  // the 8-way direction from the opponent to the CPU
        if (150.0 < (f64)func_8013F880(&origin, &sp, nullptr)) {
            s32 c = func_8013F5B0(&origin, &sp);
            // 0x80153C70: the angle of each of the eight directions (No Mercy A_DIR8_ANGLES)
            if (abs_i(func_8013F67C(mem_s32(0x80153C70 + 4u * (u32)c), mem_s32(0x80153C70 + 4u * (u32)d))) < 768)
                d = (d + (chance_check(500) ? 2 : -2)) & 7;
        }
        mem_w16(blk(0x10), mem_u16(0x80153C90 + 2u * (u32)d));  // the direction's d-pad (No Mercy A_DIR8_BUTTONS)
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 1: {
        if (mem_s32(blk(0x24)) != 1) {
            ai_set_mode(0);  // think
            return;
        }
        if ((f64)mem_f32(blk(0x68)) < 185.0) {
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // keep side-stepping
            return;
        }
        f32 reach;
        u16 b;
        if (mem_s32(blk(0x00)) == 14) {
            reach = mem_f32(mem_u32(blk(0x94)) + 0x18);
            b = 0x4000;  // B
        } else {
            reach = mem_f32(mem_u32(blk(0x94)) + 0x20);
            b = 0xC000;  // A + B
        }
        mem_w16(blk(0x10), b);
        mem_wf32(0x8015DA0C, reach);
        mem_w16(blk(0x0C), 4);  // C-down: run
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 2: {
        s32 own = mem_s32(blk(0x24));
        if (own == 4) {
            ai_set_mode(132);
            return;
        }
        if (own == 5 || own == 8)
            return;
        if (own != 2) {
            ai_set_mode(0);
            return;
        }
        if (g_ai_self->state_step != 2)
            return;
        if ((f64)mem_f32(blk(0x60)) < 170.0 && chance_check(mem_s32(blk(0x20)))) {
            s32 so = mem_s32(blk(0x48));
            if (so == 8 || so == 11) {
                mem_w16(blk(0x0C), 0x20);  // L
                return;
            }
        }
        if (!((f64)mem_f32(blk(0x68)) < (f64)mem_f32(0x8015DA0C) + 25.0))
            return;
        if (g_ai_opp->flags5c & 5)
            ai_run_counter();
        else
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // the strike
        return;
    }
    default:
        return;
    }
}

// N64 0x801104E4: modes 16 / 17, a line-up and a running strike. Step 0: the ring side beyond the
// opponent (angle_to_side of the angle from the opponent's point copy to the CPU's, kept at
// 0x8015DA10); within 170 of that side the CPU first walks clear for 15 frames along it (d-pad table
// 0x80153128, or 0x80153130 when it is within 170 of the next side, 0x80153138, too), 45 frames the
// opposite way when it already holds that way (step 1); else step 2. Step 2 the d-pad along the side
// to the opponent; step 3, within 15 of it across the side, C-down plus the side's d-pad
// (0x80153C50), then B (16) or A + B (17) pending and the list's reach (list block +0x28 / +0x30)
// kept at 0x8015DA14. Steps 4-6 wait off the ropes; running at the opponent: L at a striker (8 / 11)
// within 170 after a skill roll; within the reach + 25 the pending input, or at a target with flags5c
// 0x05 a skill roll for R (20%) or L (40%), else mode 132.
// No Mercy: ai_mode_13_line_up_and_run_in_strike (0x800FF5CC). Step 0 does not clear the reach
// first; the side and the reach are fixed globals (0x8015DA10 / 0x8015DA14), not AI block +0x9C /
// AI_REACH; No Mercy's helpers (ai_line_up_side, ai_line_up_walk_clear, ai_line_up_choose,
// ai_line_up_offset, ai_side_distance) are inlined; the target test is flags5c 0x05 (No Mercy
// flags80 0x05); the keep-running mode is 132; the mode changes are ai_set_mode inlined.
void ai_mode_16_line_up_and_run_in_strike() {
    // The gap between the opponent's point copy (0x80175B40) and ring side `side`, in double:
    // No Mercy's ai_side_distance, inlined here (no address of its own).
    auto side_gap = [](s32 side) -> f32 {
        switch (side) {
        case 0: return (f32)(230.0 - (f64)mem_f32(0x80175B48));
        case 1: return (f32)(230.0 - (f64)mem_f32(0x80175B40));
        case 2: return (f32)((f64)mem_f32(0x80175B48) + 230.0);
        case 3: return (f32)((f64)mem_f32(0x80175B40) + 230.0);
        default:
            // ? The original leaves f20 / f22 (callee-saved) as its caller had them.
            VP_UNPORTED("side outside 0-3: the gap is a stale f20 / f22");
        }
    };
    switch (mem_s32(blk(0x04))) {  // jump table 0x80156418
    case 0: {
        // ai_update's copies of the opponent's and the CPU's point_120 (No Mercy A_AI_OPP_POINT /
        // A_AI_SELF_POINT).
        Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
        Vec4 rel;  // x dx, y the distance, z dz, w the angle (an s32)
        func_8013F880(&op, &sp, &rel);
        s32 angle;
        std::memcpy(&angle, &rel.w, 4);
        s32 side = angle_to_side(angle);
        mem_w32(0x8015DA10, (u32)side);  // the line-up side (No Mercy's AI block +0x9C)
        if (170.0 < (f64)side_gap(side)) {
            mem_w32(blk(0x18), 0);  // the mode timer
            mem_w32(blk(0x04), 2);  // on to the line-up
            return;
        }
        mem_w32(blk(0x18), 15);
        s32 next = mem_s32(0x80153138 + 4u * (u32)mem_s32(0x8015DA10));  // the next side round
        f32 gap2 = side_gap(next);
        s32 s = mem_s32(0x8015DA10);
        u32 words = (170.0 < (f64)gap2) ? 0x80153128 : 0x80153130;
        u16 b = mem_u16(words + 2u * (u32)s);
        mem_w16(blk(0x10), b);  // the pending buttons
        if (b & (u32)g_ai_self->dpad_held) {
            mem_w32(blk(0x18), 45);
            mem_w16(blk(0x10), mem_u16(0x80153128 + 2u * (u32)(s ^ 2)));
        }
        mem_w32(blk(0x04), 1);
        return;
    }
    case 1:
        // Walks clear for the timer, then chooses again.
        if (mem_s32(blk(0x24)) == 1) {  // standing
            s32 t = mem_s32(blk(0x18)) - 1;
            mem_w32(blk(0x18), (u32)t);
            if (t > 0)
                mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // hold the pending d-pad
            else
                mem_w32(blk(0x04), 0);
            return;
        }
        ai_set_mode(0);  // think (inlined in the original)
        return;
    case 2: {
        // The d-pad along the side toward the opponent.
        if (mem_s32(blk(0x24)) != 1) {
            ai_set_mode(0);  // think (inlined)
            return;
        }
        s32 side = mem_s32(0x8015DA10);
        if (side == 0 || side == 2)
            mem_w16(blk(0x10), mem_f32(0x80175B40) < mem_f32(0x8016C190) ? 512 : 256);
        else if (side == 1 || side == 3)
            mem_w16(blk(0x10), mem_f32(0x80175B48) < mem_f32(0x8016C198) ? 1024 : 2048);
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 3: {
        if (mem_s32(blk(0x24)) != 1) {
            ai_set_mode(0);  // think (inlined)
            return;
        }
        s32 side = mem_s32(0x8015DA10);
        f32 gap;
        if (side == 0 || side == 2)
            gap = absf(mem_f32(0x8016C190) - mem_f32(0x80175B40));
        else if (side == 1 || side == 3)
            gap = absf(mem_f32(0x8016C198) - mem_f32(0x80175B48));
        else
            // ? The original compares a stale f0 (absf is skipped).
            VP_UNPORTED("side outside 0-3: the offset is a stale f0");
        if (!((f64)gap < 15.0)) {
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // keep walking along the side
            return;
        }
        // C-down plus the d-pad toward the side.
        mem_w16(blk(0x0C), (u16)(mem_u16(0x80153C50 + 2u * (u32)mem_s32(0x8015DA10)) | 4));
        f32 reach;
        u16 pend;
        if (mem_s32(blk(0x00)) == 16) {
            reach = mem_f32(mem_u32(blk(0x94)) + 0x28);  // the slot's list block (No Mercy's AI_LISTS)
            pend = 0x4000;  // B
        } else {
            reach = mem_f32(mem_u32(blk(0x94)) + 0x30);
            pend = 0xC000;  // A + B
        }
        mem_w16(blk(0x10), pend);
        mem_wf32(0x8015DA14, reach);  // the strike's reach (No Mercy's AI_REACH)
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 4: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 2)
            return;
        if (sit == 4)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(0);  // think (inlined)
        return;
    }
    case 5: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 2)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else if (sit != 4)
            ai_set_mode(0);  // think (inlined)
        return;
    }
    case 6: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 4) {
            ai_set_mode(132);  // inlined; No Mercy's KeepRunning sits here
            return;
        }
        if (sit == 5 || sit == 8)
            return;
        if (sit != 2) {
            ai_set_mode(0);  // think (inlined)
            return;
        }
        if (g_ai_self->state_step != 2)
            return;
        if ((f64)mem_f32(blk(0x60)) < 170.0 && chance_check(mem_s32(blk(0x20)))) {  // perceived distance, skill
            s32 so = mem_s32(blk(0x48));  // the opponent's situation
            if (so == 8 || so == 11) {
                mem_w16(blk(0x0C), 0x20);  // L
                return;
            }
        }
        if (!((f64)mem_f32(blk(0x68)) < (f64)mem_f32(0x8015DA14) + 25.0))  // the distance
            return;
        if (!(g_ai_opp->flags5c & 5)) {
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // the strike
            return;
        }
        if (chance_check(mem_s32(blk(0x20)))) {
            s32 r = rand_pool_next();
            if (r < 200) {
                mem_w16(blk(0x0C), 0x10);  // R
                return;
            }
            if (r < 600) {
                mem_w16(blk(0x0C), 0x20);  // L
                return;
            }
        }
        ai_set_mode(132);  // inlined
        return;
    }
    default:
        return;
    }
}

// N64 0x801119A4: mode 24, L. Step 0 holds L. Step 1: standing (situation 1), the opponent within 130
// (perceived) in a grapple attempt (situation 11) after a skill roll: L again (mode 24) at 100%, 50%
// with where-class 0x8401; else mode 52 (at 50%) or 53 (at 100%, never reached). In situation 14 it
// waits; otherwise mode 0.
// No Mercy: ai_mode_21_counter_l (0x8010051C). The where-class mask is 0x8401 (No Mercy 0x101); the
// fallbacks are modes 52 / 53 (No Mercy GrappleEvade / WaitThenGrapple); the mode changes are
// ai_set_mode inlined.
void ai_mode_24_counter_l() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        mem_w16(blk(0x0C), 0x20);  // L
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    s32 sit = mem_s32(blk(0x24));
    if (sit == 14)
        return;
    s32 m = 0;  // think
    if (sit == 1 && (f64)mem_f32(blk(0x60)) < 130.0 && chance_check(mem_s32(blk(0x20))) &&
        mem_s32(blk(0x48)) == 11) {
        s32 c = (mem_u16(blk(0x8A)) & 0x8401) ? 500 : 1000;  // the where-class
        if (chance_check(c))
            m = 24;
        else
            m = c < 750 ? 52 : 53;
    }
    ai_set_mode(m);  // inlined in the original
}

// N64 0x80111FE0: mode 28, the lock-up choice. Step 0: clears the pending stick (+0x14) and buttons
// and waits base +- spread frames (by size class attrs +0x15 / 3: 0x80153198 / 0x801531A4; 15 +- 7
// against a finisher-mode opponent; 10% 15 +- 5). Step 1 (still locked up, 13) when the wait is over
// (or the weak-opponent plan's special, ai_lockup_special):
// - a strong grapple (flags78 0x10000004 and 0x01): with flags78 0x02 and attrs +0x38 0xC0000 bits
//   0x80000 L (step 3; flags78 0x780 clear), 0xC0000 a 20% L, else the special (stick 80) when
//   flags78 0x700 is clear; with attrs +0x38 0x30000 == 0x20000 (flags78 0x780 clear) A + B by a 50%
//   roll on move 72's favourite flag, else L; then 20% L unless the attrs rule it out; corner
//   (flags78 0x100) A + B by move 139 / 129's favourite flag (50%) or 10% at an opponent under 10
//   spirit, else the special by attrs +0x38 bit 0x100 / 0x80 (rear / front) or mode 29; apron
//   0x200 / 0x400 the special by bit 0x200 / 0x400 or A; in the open with attrs +0x30 0x02 70% B;
//   then A + B by move 83 / 72 (rear / front) or low spirit, the special by bit 0x02 / 0x01, or 29.
// - otherwise: 10% L (step 3; flags78 0x780 clear); in the corner from the front 30% (by moves 178 /
//   179 / 204) else 10% L and mode 0; across the ropes (0x600) C-down (30%, 15% strong-handed) or A;
//   in the corner (0x100) from the front with AI flags 0x10 a 5% C-down (not with 0x04), else 29;
//   from the front with AI flags 0x10: with flags78 0x04 the ropes (ai_lockup_ropes) and the corner
//   finisher (ai_lockup_finisher: mode 130); without 0x04 7.5% a free direction (0x80153C90); 25% a
//   push (ai_lockup_dir_move, 0x80153C50); then from the front with 0x04 and attrs +0x30 0x02 70%
//   B, else 29; from behind func_80113B5C (mode 124), func_80113CA0 (125), else 29.
// Step 2: pushes the pending stick and presses / holds the pending buttons while locked up (situation
// 33 waits, 37 goes to mode 30). Steps 3 / 4 wait out the side switch (state_step 10 and back).
// No Mercy: ai_mode_25_lockup_choose (0x801009B0). The strong test is flags78 0x10000004 and 0x01
// (No Mercy 0x05 both); the strong path starts with the flags78 0x02 / attrs +0x38 block (L or the
// special) and the move-72 A + B roll, none of which No Mercy has; the specials' bits are the u16 at
// attrs +0x38 (No Mercy +0x3C); the corner A + B roll uses moves 139 / 129 and the open one 83 / 72
// (No Mercy only the low-spirit roll); in the open the 70% B comes before the A + B roll (No Mercy:
// the reverse, as the last choice); the L tests use flags78 0x780 (No Mercy 0x700); the front path
// has no backstage arena target and no cage C-right, and calls the ropes / finisher checks only with
// flags78 0x04; the finisher mode is 130 (No Mercy LockupReact) with d-pad table 0x80153C60; the
// whip / tag checks are func_80113B5C / func_80113CA0 to modes 124 / 125; step 2 waits in situation
// 33 (No Mercy 32) and goes to mode 30 in 37; move records are 32 bytes with the flags at +0x1C
// (AI block +0x90); the mode changes are ai_set_mode inlined.
void ai_mode_28_lockup_choose() {
    Wrestler *s = g_ai_self;
    // The record flags of move `m` in the CPU's move set (AI block +0x90, 32-byte records); read
    // inline by the original (no address of its own).
    auto move_flags = [](s32 m) { return mem_u32(mem_u32(blk(0x90)) + 32u * (u32)m + 0x1C); };
    auto next_step = []() { mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1)); };
    auto pend = [&](u16 b) {
        mem_w16(blk(0x10), b);  // the pending buttons
        next_step();
    };
    auto special = [&]() {
        mem_w8(blk(0x14), 80);  // the pending stick: up (the special)
        next_step();
    };
    auto press_l = []() {
        mem_w16(blk(0x0E), 0x20);  // L, pressed and held: the side switch
        mem_w16(blk(0x0C), 0x20);
        mem_w32(blk(0x04), 3);
    };
    switch (mem_s32(blk(0x04))) {  // jump table 0x801564D8
    case 0: {
        mem_w8(blk(0x14), 0);
        mem_w16(blk(0x10), 0);
        s32 base = 15, spread;
        if (g_ai_opp->flags_ee & 4) {  // a finisher-mode opponent
            spread = 7;
        } else {
            s32 k = (s8)(mem_s8(s->attrs + 0x15) / 3);  // the size class
            base = mem_s16(0x80153198 + 2u * (u32)k);
            spread = mem_s16(0x801531A4 + 2u * (u32)k);
            if (chance_check(100)) {
                base = 15;
                spread = 5;
            }
        }
        s32 r = rand_pool_next();
        // (2 x spread == 0 traps in the original.)
        s32 rem = r % (2 * spread);
        next_step();
        mem_w32(blk(0x18), (u32)(base + rem - spread));
        return;
    }
    case 1: {
        if (mem_s32(blk(0x24)) != 13) {  // no longer locked up
            ai_set_mode(0);  // think (inlined)
            return;
        }
        s32 t = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)t);
        if (t >= 0)
            return;
        if (mem_s8(0x801758D0 + (u32)(s32)s->slot) != 0 && ai_lockup_special() != 0)  // the weak-opponent flag
            return;
        u32 f = s->flags78;
        if ((f & 0x10000004) && (f & 1)) {
            // A strong one-handed grapple.
            if (f & 2) {
                if ((mem_u32(s->attrs + 0x38) & 0xC0000) == 0x80000 && !(f & 0x780)) {
                    press_l();
                    return;
                }
                if ((mem_u32(s->attrs + 0x38) & 0xC0000) == 0xC0000 && chance_check(200) &&
                    !(s->flags78 & 0x780)) {
                    press_l();
                    return;
                }
                if (!(s->flags78 & 0x700)) {
                    special();
                    return;
                }
            }
            if ((mem_u32(s->attrs + 0x38) & 0x30000) == 0x20000 && !(s->flags78 & 0x780)) {
                if (!(move_flags(72) & 0x8000) || !chance_check(500)) {
                    press_l();
                    return;
                }
                pend(0xC000);  // A + B
                return;
            }
            u16 sp = mem_u16(s->attrs + 0x38);  // the specials allowed (the high half of the word)
            bool ruled_out = (!(sp & 1) || !(sp & 2)) && (mem_u32(s->attrs + 0x38) & 0x30000);
            if (!ruled_out && chance_check(200) && !(s->flags78 & 0x780)) {
                press_l();
                return;
            }
            u32 g = s->flags78;
            if (g & 0x100) {  // in the corner
                s32 c = 0;
                if (g & 0x80) {
                    if (move_flags(139) & 0x8000)
                        c = 500;
                } else if (move_flags(129) & 0x8000) {
                    c = 500;
                }
                if (c == 0 && mem_s16(blk(0x4E)) < 10)  // the opponent's perceived spirit
                    c = 100;
                if (chance_check(c)) {
                    pend(0xC000);
                    return;
                }
                if (mem_u16(s->attrs + 0x38) & ((s->flags78 & 0x80) ? 0x100 : 0x80))
                    special();
                else
                    ai_set_mode(29);  // the lock-up move (inlined)
                return;
            }
            if (g & 0x200) {
                if (mem_u16(s->attrs + 0x38) & 0x200)
                    special();
                else
                    pend(0x8000);  // A
                return;
            }
            if (g & 0x400) {
                if (mem_u16(s->attrs + 0x38) & 0x400)
                    special();
                else
                    pend(0x8000);
                return;
            }
            if ((mem_u32(s->attrs + 0x30) & 2) && !(g & 0x80) && chance_check(700)) {
                pend(0x4000);  // B
                return;
            }
            s32 c = 0;
            if (s->flags78 & 0x80) {
                if (move_flags(83) & 0x8000)
                    c = 500;
            } else if (move_flags(72) & 0x8000) {
                c = 500;
            }
            if (c == 0 && mem_s16(blk(0x4E)) < 10)
                c = 100;
            if (chance_check(c)) {
                pend(0xC000);
                return;
            }
            if (mem_u16(s->attrs + 0x38) & ((s->flags78 & 0x80) ? 2 : 1))
                special();
            else
                ai_set_mode(29);  // inlined
            return;
        }
        if (chance_check(100) && !(s->flags78 & 0x780)) {
            press_l();
            return;
        }
        if ((s->flags78 & 0x180) == 0x100) {  // in the corner, from the front
            u32 ms = mem_u32(blk(0x90));
            s32 c = ((mem_u32(ms + 32u * 178 + 0x1C) & 0x8000) || (mem_u32(ms + 32u * 179 + 0x1C) & 0x8000) ||
                     (mem_u32(ms + 32u * 204 + 0x1C) & 0x8000))
                        ? 300
                        : 100;
            if (chance_check(c)) {
                mem_w16(blk(0x0E), 0x20);
                mem_w16(blk(0x0C), 0x20);
                ai_set_mode(0);  // inlined
                return;
            }
        }
        u32 f2 = s->flags78;
        if (f2 & 0x600) {  // across the ropes
            if (chance_check((f2 & 4) ? 150 : 300))
                pend(4);  // C-down
            else
                pend(0x8000);  // A
            return;
        }
        if (f2 & 0x100) {  // in the corner
            if (!(f2 & 0x80) && (mem_u8(blk(0x88)) & 0x10) && chance_check((f2 & 4) ? 0 : 50)) {
                pend(4);
                return;
            }
            ai_set_mode(29);  // inlined
            return;
        }
        if (!(f2 & 0x80)) {  // from the front
            if (mem_u8(blk(0x88)) & 0x10) {  // the AI flags
                bool free_try = true;
                if (f2 & 4) {
                    if (ai_lockup_ropes())
                        return;
                    s32 fin = ai_lockup_finisher();
                    if (fin != -1) {
                        mem_w16(blk(0x10), (u16)(mem_u16(0x80153C60 + 2u * (u32)fin) | 4));
                        ai_set_mode(130);  // inlined; No Mercy's LockupReact sits here
                        return;
                    }
                    free_try = !(s->flags78 & 4);
                }
                if (free_try && chance_check(75)) {
                    s32 d = ai_lockup_free_dir();
                    pend((u16)(mem_u16(0x80153C90 + 2u * (u32)d) | 4));
                    return;
                }
                if (chance_check(250)) {
                    s32 d = ai_lockup_dir_move();
                    pend((u16)(mem_u16(0x80153C50 + 2u * (u32)d) | 4));
                    return;
                }
            }
            u32 g = s->flags78;
            if (!(g & 0x80)) {
                if ((g & 4) && (mem_u32(s->attrs + 0x30) & 2) && chance_check(700))
                    pend(0x4000);  // B
                else
                    ai_set_mode(29);  // inlined
                return;
            }
        }
        // From behind (No Mercy's whip and tag checks).
        if (func_80113B5C())
            ai_set_mode(124);  // inlined
        else if (func_80113CA0())
            ai_set_mode(125);  // inlined
        else
            ai_set_mode(29);  // inlined
        return;
    }
    case 2: {
        s32 own = mem_s32(blk(0x24));
        if (own == 33)
            return;
        if (own == 13) {
            mem_w8(blk(0x13), mem_u8(blk(0x14)));  // the stick
            u16 b = mem_u16(blk(0x10));
            mem_w16(blk(0x0E), b);  // pressed
            mem_w16(blk(0x0C), b);  // held
            return;
        }
        if (own == 37) {  // the strike exchange inside a grapple
            ai_set_mode(30);  // inlined
            return;
        }
        ai_set_mode(0);  // inlined
        return;
    }
    case 3:
        if (mem_s32(blk(0x24)) != 13) {
            ai_set_mode(0);  // inlined
            return;
        }
        if (s->state_step >= 10)
            next_step();
        return;
    case 4:
        if (mem_s32(blk(0x24)) != 13) {
            ai_set_mode(0);  // inlined
            return;
        }
        if (s->state_step < 10)
            mem_w32(blk(0x04), 0);
        return;
    default:
        return;
    }
}

// N64 0x80112FF0: mode 29, the lock-up move. Step 0 (locked up, situation 13, or in the strike
// exchange inside a grapple, 37): from the lock-up list (ai_lockup_move_list) the planned move's
// buttons with the weak-opponent plan, else 30% the first favourite (record flag 0x8000), else a
// random entry, into +0x10; then step 1 (from 13) or 2 (from 37). Step 1: pressed and held while
// locked up; 37 goes to mode 30; else mode 0. Step 2: pressed and held in situation 37; else mode 0.
// No Mercy: ai_mode_26_lockup_press_move (0x80101590). Step 0 also runs in situation 37 and picks
// step 2 there; step 1 goes to mode 30 in situation 37; step 2 presses in situation 37 (No Mercy:
// step 2 is mode 0); the weak flag / planned move are at 0x801758D0 / 0x80175130 (No Mercy
// 0x8016B718 / 0x8016B580); the move records are 32 bytes with the flags at +0x1C (AI block +0x90),
// read inline; the mode changes are ai_set_mode inlined.
void ai_mode_29_lockup_press_move() {
    s32 step = mem_s32(blk(0x04));
    if (step == 1) {
        s32 own = mem_s32(blk(0x24));
        if (own == 13) {
            u16 b = mem_u16(blk(0x10));
            mem_w16(blk(0x0E), b);  // pressed
            mem_w16(blk(0x0C), b);  // held
            return;
        }
        if (own == 37) {
            ai_set_mode(30);  // inlined
            return;
        }
        ai_set_mode(0);  // inlined
        return;
    }
    if (step == 2) {
        if (mem_s32(blk(0x24)) == 37) {
            u16 b = mem_u16(blk(0x10));
            mem_w16(blk(0x0E), b);
            mem_w16(blk(0x0C), b);
            return;
        }
        ai_set_mode(0);  // inlined
        return;
    }
    if (step != 0)
        return;
    u32 list = 0;  // (s16 move, u16 buttons) pairs
    s32 n = ai_lockup_move_list(&list);
    s32 own = mem_s32(blk(0x24));
    if (own != 13 && own != 37) {
        ai_set_mode(0);  // inlined
        return;
    }
    s32 next = (own == 13) ? 1 : 2;
    s32 slot = g_ai_self->slot;
    if (mem_s8(0x801758D0 + (u32)slot) != 0) {  // the weak-opponent flag
        s32 want = mem_s32(0x80175130 + 4u * (u32)slot);  // the planned move
        for (s32 i = 0; i < n; i++) {
            if (mem_s16(list + 4u * (u32)i) == want) {
                mem_w16(blk(0x10), mem_u16(list + 4u * (u32)i + 2));
                mem_w32(blk(0x04), (u32)next);
                return;
            }
        }
    } else if (chance_check(300)) {
        u32 recs = mem_u32(blk(0x90));  // the move records (32 bytes)
        for (s32 i = 0; i < n; i++) {
            if (mem_u32(recs + 32u * (u32)(s32)mem_s16(list + 4u * (u32)i) + 0x1C) & 0x8000) {
                mem_w32(blk(0x04), (u32)next);
                mem_w16(blk(0x10), mem_u16(list + 4u * (u32)i + 2));
                return;
            }
        }
    }
    s32 pick = rand_pool_next() % n;  // n == 0 traps in the original
    mem_w32(blk(0x04), (u32)next);
    mem_w16(blk(0x10), mem_u16(list + 4u * (u32)pick + 2));
}

// N64 0x8011444C: mode 32, struggling in a lock-up (own situation 6): the trait +36 rate
// (0x801532E8), raised under 128 perceived health (x 1.15, level 3+ x 1.2) and more under 65 (x 1.25,
// level 3+ x 1.3), x 1.2 at levels 5-6 when the opponent has flags_e9 0x04 and is 41+ ahead in
// perceived health, x the trait +37 rate (0x801532D4), x skill: a roll presses A+B+L+R (0xC030).
// Mode 0 once out of the lock-up.
// No Mercy: ai_mode_29_grappled_struggle (0x80102404). The opponent's flags_e9 bit is 0x04 (No Mercy
// 0x08); the rate tables are 0x801532E8 / 0x801532D4 (No Mercy 0x80145ECC / 0x80145EB8) and the
// traits 0x80175B69 / 0x80175AB8; ai_set_mode is inlined.
void ai_mode_32_grappled_struggle() {
    s16 hp = mem_s16(blk(0x3C));  // its own perceived health
    f32 r = mem_f32(0x801532E8 + 4u * (u32)(s32)mem_s8(0x80175B69));  // by trait +36
    if (hp < 128) {
        f64 m;
        if (hp < 65)
            m = (mem_s32(blk(0x1C)) >= 3) ? 1.3 : 1.25;  // the CPU level
        else
            m = (mem_s32(blk(0x1C)) >= 3) ? 1.2 : 1.15;
        r = (f32)((f64)r * m);
    }
    s32 lvl = mem_s32(blk(0x1C));
    if (lvl < 7 && lvl >= 5 && (g_ai_opp->flags_e9 & 4) && mem_s16(blk(0x4C)) - mem_s16(blk(0x3C)) >= 41)
        r = (f32)((f64)r * 1.2);
    f32 t37 = mem_f32(0x801532D4 + 4u * (u32)(s32)mem_s8(0x80175AB8));  // by trait +37
    r = r * t37;
    if (chance_check((s32)((f32)mem_s32(blk(0x20)) * r)))  // skill
        mem_w16(blk(0x0E), 0xC030);
    if (mem_s32(blk(0x24)) != 6)
        ai_set_mode(0);  // inlined
}

// N64 0x80114BF4: mode 35, waiting and watching. Step 0: keeps the opponent's situation at 0x8015DA18
// and waits 8-35 frames (rand % 28 + 8), step 1. Step 1 (each frame): back to mode 0 when the CPU is
// no longer standing, the wait runs out, it may not act (wrestler_may_act), or the opponent's state
// has changed since the mode began. While the opponent is in state 1, 27, 28 or 49 it just waits.
// Otherwise, more than 170 away (perceived) with where-class 0x8401: a 20% roll (0 for a weapon holder
// with trait +38 (0x80175B68) == 3 when the opponent is in situation 15) to try a grapple
// (ai_try_grapple(1)).
// No Mercy: ai_mode_32_wait (0x801028F0). Step 0 also stores the opponent's situation at 0x8015DA18;
// the waiting states are 1 / 27 / 28 / 49 (No Mercy 0x01 / 0x1B / 0x1C / 0x2E); the team branch
// against a running or whipped opponent (modes 143 and the focus switch) is gone; the where-class
// mask is 0x8401 (No Mercy 0x101); ai_set_mode is inlined.
void ai_mode_35_wait() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        mem_w32(0x8015DA18, (u32)mem_s32(blk(0x48)));  // the opponent's situation when the wait began
        s32 r = rand_pool_next();
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        mem_w32(blk(0x18), (u32)(r % 28 + 8));
        return;
    }
    if (step != 1)
        return;
    if (mem_s32(blk(0x24)) != 1) {
        ai_set_mode(0);  // inlined
        return;
    }
    s32 t = mem_s32(blk(0x18)) - 1;
    mem_w32(blk(0x18), (u32)t);
    if (t <= 0 || !wrestler_may_act(g_ai_self) || mem_s16(blk(0x56)) != g_ai_opp->state) {
        ai_set_mode(0);  // inlined
        return;
    }
    s16 os = mem_s16(blk(0x56));  // the opponent's state when the mode was set
    if (os == 1 || os == 27 || os == 28 || os == 49)
        return;
    if (170.0 < (f64)mem_f32(blk(0x60)) && (mem_u16(blk(0x8A)) & 0x8401)) {
        s32 chance = 200;
        if ((g_ai_self->flags_ef & 1) && mem_s8(0x80175B68) == 3)  // armed, trait +38
            chance = (mem_s32(blk(0x48)) != 15) ? 200 : 0;
        if (chance_check(chance))
            ai_try_grapple(1);  // N64 0x800FE854 (the asm's sub_800FE854)
    }
}

// N64 0x80114E30: modes 36-41, back into the ring from outside. 36 / 38 / 40 go onto the apron and
// through the ropes with C-up; 37 / 39 / 41 add C-down (up the corner) and run (step 2). 36-39 aim the
// d-pad at the ring centre (angle_dir8_back of the CPU's position), 40 / 41 take a fixed d-pad from AI
// block +0x40 (0: 0x200, 3: 0x100, else mode 0). An illegal man in tag (mode flag 0x20) whose apron
// side is not open (apron_walk_dpad) stops (mode 0) on the apron (flags5c 0x10), turns 37 into 36 and
// 38 / 39 into mode 0. Step 0: standing (blocking 14 waits; else mode 0); with 0x800B5D14 == 4, in
// zone 0 (block +0x42) mode 37 becomes 41, in another zone nearer than z 290 40 / 41 become 36 / 37;
// mode 39 nearer than z 380, or 30% when partner_flags80 has no 0x03 bit, becomes 38. Out of the fall
// it is mode 0; armed (flags_ef 0x01) it drops the weapon with R unless trait 0x80175B68 is 3; step 1.
// Step 1: every 32 frames the d-pad; the C-down modes hold d-pad + C-down and go to step 2; the others
// press C-up and hold the d-pad while standing, giving up (mode 0) on the floor (flags5c 0x60) against
// an opponent working on it that dives (26 / 27), is within 170 and in state 32, or strikes / grapples
// (8 / 11) with where-class 0x8401; climbing (53) 35% another C-up for a legal man in 36, else step 3.
// Step 2 (running): at the run's step 2 within 170 a skill roll against a striker or grappler holds L,
// else the d-pad + C-down; a rebound (4) mode 132; 5 waits; climbing (53 / 54) step 3. Step 3
// (climbing): within 160 of a striker / grappler a skill roll for step 4 (defend) else step 5. Step 4:
// R on the apron or against a striker, L against a grappler. Step 5: waits while climbing.
// No Mercy: ai_mode_33_apron (0x80102C4C). Six modes here (No Mercy two: 33 / 34 are 36 / 37): modes
// 38-41 and the 0x800B5D14 == 4 mode changes of step 0 are new; the tag check's apron bit is flags5c
// 0x10 (No Mercy location 0x02) and it also ends 38 / 39; the weapon drop has no flags_ef 0x20 test; the
// climbing situation is 53 / 54 (No Mercy 48 / 49), the dives 26 / 27 (25 / 26), the floor bits
// flags5c 0x60 (location 0x04), the legal-man bit flags_e9 0x08 (0x10), the where mask 0x8401
// (0x101), the rebound mode 132 (119), the apron-strike state 32; ai_set_mode is inlined.
void ai_mode_36_apron() {
    Wrestler *s = g_ai_self;
    if ((mem_u8(blk(0x88)) & 0x20) && !apron_walk_dpad(s->slot)) {  // the mode flags: illegal man
        if (s->flags5c & 0x10) {  // on the apron
            ai_set_mode(0);  // think
            return;
        }
        s32 mode = mem_s32(blk(0x00));
        if (mode == 37) {
            ai_set_mode(36);
            return;
        }
        if (mode >= 37 && mode < 40) {  // 38 / 39
            ai_set_mode(0);
            return;
        }
    }
    switch (mem_s32(blk(0x04))) {  // the step
    case 0: {
        s32 own = mem_s32(blk(0x24));  // the CPU's situation
        if (own != 1) {
            if (own != 14)
                ai_set_mode(0);
            return;
        }
        if (mem_u8(0x800B5D14) == 4) {  // ? a byte global (vp_aerial: lets a dive land on the 0x40 place)
            if (mem_s16(blk(0x42)) == 0) {  // the CPU's ring zone
                if (mem_s32(blk(0x00)) == 37) {
                    ai_set_mode(41);
                    return;
                }
            } else if ((f64)mem_f32(0x8016C198) < 290.0) {  // z of the CPU's point copy (0x8016C190)
                s32 mode = mem_s32(blk(0x00));
                if (mode == 40) {
                    ai_set_mode(36);
                    return;
                }
                if (mode == 41) {
                    ai_set_mode(37);
                    return;
                }
            }
            if (mem_s32(blk(0x00)) == 39) {
                if ((f64)mem_f32(0x8016C198) < 380.0) {
                    ai_set_mode(38);
                    return;
                }
                if (!(s->partner_flags80 & 3) && chance_check(300)) {
                    ai_set_mode(38);
                    return;
                }
            }
        }
        if (s->end_flags & 1) {  // out of the fall
            ai_set_mode(0);
            return;
        }
        mem_w32(blk(0x18), 0);  // the mode timer
        if ((s->flags_ef & 1) && mem_s8(0x80175B68) != 3) {  // armed; the trait byte (No Mercy trait +38)
            mem_w16(blk(0x0C), 0x10);  // hold R: drop it
            return;
        }
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 1: {
        s32 t = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)t);
        if (t <= 0) {
            s32 mode = mem_s32(blk(0x00));
            if (mode >= 36) {
                if (mode < 40) {
                    // pending: the d-pad toward the ring centre
                    mem_w16(blk(0x10), mem_u16(0x80153C90 + 2u * (u32)angle_dir8_back(vec_xz_angle(s->pos.x, s->pos.z))));
                } else if (mode < 42) {
                    s32 side = mem_s16(blk(0x40));  // ? an s16 of the AI block (0 / 3 pick the d-pad)
                    u16 b;
                    if (side == 0) {
                        b = 0x200;
                    } else if (side == 3) {
                        b = 0x100;
                    } else {
                        ai_set_mode(0);
                        return;
                    }
                    mem_w16(blk(0x10), b);
                }
            }
            mode = mem_s32(blk(0x00));
            if (mode == 37 || mode == 39 || mode == 41) {  // the C-down modes
                mem_w16(blk(0x0C), (u16)(mem_u16(blk(0x10)) | 4));  // held: d-pad + C-down
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
                return;
            }
            mem_w32(blk(0x18), 32);
        }
        s32 own = mem_s32(blk(0x24));
        if (own == 1) {
            mem_w16(blk(0x0E), 8);  // press C-up
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));
            if ((s->flags5c & 0x60) && g_ai_opp->opponent == s->slot) {  // on the floor, the opponent on it
                s32 o = mem_s32(blk(0x48));  // the opponent's situation
                if ((u32)(o - 26) < 2) {  // diving
                    ai_set_mode(0);
                    return;
                }
                if ((f64)mem_f32(blk(0x60)) < 170.0) {  // the distance to the opponent
                    if (g_ai_opp->state == 32) {  // (No Mercy's ApronStrikeDownToFloor)
                        ai_set_mode(0);
                        return;
                    }
                    if ((mem_u16(blk(0x8A)) & 0x8401) && (o == 11 || o == 8)) {  // the where-class
                        ai_set_mode(0);
                        return;
                    }
                }
            }
        } else if (own == 53) {  // climbing in
            if (mem_s32(blk(0x00)) == 36 && (s->flags_e9 & 8) && chance_check(350))
                mem_w16(blk(0x0E), 8);
            else
                mem_w32(blk(0x04), 3);
        } else {
            ai_set_mode(0);
        }
        return;
    }
    case 2: {
        s32 own = mem_s32(blk(0x24));
        if (own == 5)
            return;
        if (own < 6) {
            if (own == 2) {  // running
                if (s->state_step == 2 && (f64)mem_f32(blk(0x60)) < 170.0 && chance_check(mem_s32(blk(0x20))) &&
                    (mem_s32(blk(0x48)) == 8 || mem_s32(blk(0x48)) == 11))
                    mem_w16(blk(0x0C), 0x20);  // hold L
                else
                    mem_w16(blk(0x0C), (u16)(mem_u16(blk(0x10)) | 4));
                return;
            }
            if (own == 4) {  // rebounding
                ai_set_mode(132);  // (No Mercy KeepRunning, 119)
                return;
            }
            ai_set_mode(0);
            return;
        }
        if (own < 55 && own >= 53) {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        ai_set_mode(0);
        return;
    }
    case 3:
        if (mem_s32(blk(0x24)) != 53) {
            ai_set_mode(0);
            return;
        }
        if ((f64)mem_f32(blk(0x60)) < 160.0 && (mem_s32(blk(0x48)) == 11 || mem_s32(blk(0x48)) == 8))
            mem_w32(blk(0x04), chance_check(mem_s32(blk(0x20))) ? 4 : 5);
        return;
    case 4:
        if (mem_s32(blk(0x24)) != 53) {
            ai_set_mode(0);
            return;
        }
        if (s->flags5c & 0x10) {
            mem_w16(blk(0x0C), 0x10);  // hold R
            return;
        }
        if (mem_s32(blk(0x48)) == 11)
            mem_w16(blk(0x0C), 0x20);  // L against a grapple
        if (mem_s32(blk(0x48)) == 8)
            mem_w16(blk(0x0C), 0x10);  // R against a strike
        return;
    case 5:
        if (mem_s32(blk(0x24)) != 53)
            ai_set_mode(0);
        return;
    default:
        return;
    }
}

// N64 0x801155DC: mode 42, gets down off the apron to the floor: gives up under rule 0x400, under rule
// 0x04 while on the apron (flags5c 0x10), with the count-out on and under 4 counts left, or the
// opponent in the ring (flags5c 0x08). C-up and the d-pad of its ring zone; standing waits, situation
// 54 steps on. Then at an opponent grappling or striking within 160 a skill roll: L at a grapple
// attempt (11), R at a strike (8), always R while still on the apron; else waits while in 54.
// No Mercy: ai_mode_35_drop_off_apron (0x80103120). The rule 0x04 + apron test is new; the count-out
// test is the s8 at 0x800A4050 non-zero (No Mercy A_COUNTOUT & 1); the opponent-in-ring bit is
// flags5c 0x08 (No Mercy location 0x01), the apron bit flags5c 0x10 (location 0x02); the situation is
// 54 (No Mercy 49); the d-pad table is 0x80153C50; ai_set_mode is inlined.
void ai_mode_42_drop_off_apron() {
    switch (mem_s32(blk(0x04))) {
    case 0: {
        if ((g_match_rules & 0x400) || ((g_match_rules & 4) && (g_ai_self->flags5c & 0x10)) ||
            (mem_s8(0x800A4050) != 0 && mem_s32(0x80175120) < 4) ||  // the count-out setting, g_countout_left
            (g_ai_opp->flags5c & 8)) {
            ai_set_mode(0);  // think
            return;
        }
        mem_w16(blk(0x0E), 8);  // press C-up
        mem_w16(blk(0x0C), mem_u16(0x80153C50 + 2u * (u32)(s32)mem_s16(blk(0x42))));  // its zone's d-pad
        s32 own = mem_s32(blk(0x24));
        if (own == 1)
            return;
        if (own == 54)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(0);
        return;
    }
    case 1: {
        if (mem_s32(blk(0x24)) != 54) {
            ai_set_mode(0);
            return;
        }
        s32 so = mem_s32(blk(0x48));
        if ((f64)mem_f32(blk(0x60)) < 160.0 && (so == 11 || so == 8))
            mem_w32(blk(0x04), chance_check(mem_s32(blk(0x20))) ? 2 : 3);
        return;
    }
    case 2:
        if (mem_s32(blk(0x24)) != 54) {
            ai_set_mode(0);
            return;
        }
        if (g_ai_self->flags5c & 0x10) {
            mem_w16(blk(0x0C), 0x10);  // hold R
            return;
        }
        if (mem_s32(blk(0x48)) == 11)
            mem_w16(blk(0x0C), 0x20);
        if (mem_s32(blk(0x48)) == 8)
            mem_w16(blk(0x0C), 0x10);
        return;
    case 3:
        if (mem_s32(blk(0x24)) != 54)
            ai_set_mode(0);
        return;
    default:
        return;
    }
}

// N64 0x80115E6C: modes 46 / 47, in the ring (flags5c 0x08) with the opponent outside (46: flags5c
// 0x20, 47: 0x40); 46 also gives up for a legal man (flags_e9 0x08) with the count-out on and under 4
// counts left. The opponent more than 230 out on both axes, or past z 528, ends it. Step 0: the d-pad
// toward it while standing; once on the ropes (dpad_held 0xF00) the side matching the opponent's zone
// steps on, another side thinks. Step 1: in the opponent's zone (and it not climbing, 53) along the
// ropes to within 30 of it. Step 2: 47 first steps back toward the middle (x past +-140); then A and the
// zone's d-pad unless the opponent has flags5c 0x01; situation 27 is step 3, which waits in it.
// No Mercy: ai_mode_37_walk (0x80103690). Mode 47's opponent test (flags5c 0x40) and its step-2
// x +-140 d-pad are new; the in-ring bit is flags5c 0x08 (No Mercy location 0x01), the opponent's
// outside bit 0x20 (location 0x04), the count-out test the s8 at 0x800A4050 (A_COUNTOUT & 1), the
// legal-man bit flags_e9 0x08 (0x10); the z limit is 528 (No Mercy 530); the climbing situation 53
// (48), the leap 27 (26); the opponent's A-blocking bit is flags5c 0x01 (No Mercy flags80 0x01);
// ai_dir8_to_target is inlined (func_8013F5B0, table 0x80153C90); ai_set_mode is inlined.
void ai_mode_46_walk() {
    const Wrestler *s = g_ai_self;
    if (mem_s32(blk(0x00)) == 46) {
        if (!(s->flags5c & 8) || !(g_ai_opp->flags5c & 0x20)) {
            ai_set_mode(0);  // think
            return;
        }
        if ((s->flags_e9 & 8) && mem_s8(0x800A4050) != 0 && mem_s32(0x80175120) < 4) {  // g_countout_left
            ai_set_mode(0);
            return;
        }
    } else if (!(s->flags5c & 8) || !(g_ai_opp->flags5c & 0x40)) {
        ai_set_mode(0);
        return;
    }
    // The opponent's point copy (0x80175B40) and the CPU's (0x8016C190).
    if ((230.0 < (f64)absf(mem_f32(0x80175B40)) && 230.0 < (f64)absf(mem_f32(0x80175B48))) ||
        528.0 < (f64)mem_f32(0x80175B48)) {
        ai_set_mode(0);
        return;
    }
    switch (mem_s32(blk(0x04))) {
    case 0: {
        if (mem_s32(blk(0x24)) != 1) {
            ai_set_mode(0);
            return;
        }
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
        Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
        s32 d = func_8013F5B0(&sp, &op);  // dir8_to
        mem_w16(blk(0x0C), mem_u16(0x80153C90 + 2u * (u32)d));  // held: that direction's d-pad
        s32 held = s->dpad_held;
        if (held & 0xF00) {
            if (held & mem_u16(0x80153C50 + 2u * (u32)(s32)mem_s16(blk(0x54))))  // the opponent zone's d-pad
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            else
                ai_set_mode(0);
        }
        return;
    }
    case 1: {
        if (mem_s32(blk(0x24)) != 1) {
            ai_set_mode(0);
            return;
        }
        s32 zone = mem_s16(blk(0x42));
        if (zone != mem_s16(blk(0x54)) || mem_s32(blk(0x48)) == 53) {
            ai_set_mode(0);
            return;
        }
        if (zone == 0 || zone == 2) {
            if ((f64)absf(mem_f32(0x8016C190) - mem_f32(0x80175B40)) < 30.0)
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            else if (mem_f32(0x80175B40) < mem_f32(0x8016C190))
                mem_w16(blk(0x0C), 0x200);
            else
                mem_w16(blk(0x0C), 0x100);
        } else if (zone == 1 || zone == 3) {
            if ((f64)absf(mem_f32(0x8016C198) - mem_f32(0x80175B48)) < 30.0)
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            else if (mem_f32(0x80175B48) < mem_f32(0x8016C198))
                mem_w16(blk(0x0C), 0x400);
            else
                mem_w16(blk(0x0C), 0x800);
        }
        return;
    }
    case 2: {
        s32 own = mem_s32(blk(0x24));
        if (own == 1) {
            if (mem_s32(blk(0x00)) == 47) {
                f64 x = (f64)mem_f32(0x8016C190);
                if (140.0 < x) {
                    mem_w16(blk(0x0C), 0x200);
                    return;
                }
                if (x < -140.0) {
                    mem_w16(blk(0x0C), 0x100);
                    return;
                }
            }
            if (!(g_ai_opp->flags5c & 1)) {
                u16 b = mem_u16(0x80153C50 + 2u * (u32)(s32)mem_s16(blk(0x54)));
                mem_w16(blk(0x0E), 0x8000);  // press A
                mem_w16(blk(0x0C), b);
            }
            return;
        }
        if (own == 27) {  // the leap
            mem_w32(blk(0x04), 3);
            return;
        }
        ai_set_mode(0);
        return;
    }
    case 3:
        if (mem_s32(blk(0x24)) != 27)
            ai_set_mode(0);
        return;
    default:
        return;
    }
}

// No N64 address of its own: inlined in modes 51, 54 and 55 (No Mercy's ai_avoid_outward, a static
// helper there too). More than 100 from the ring centre (func_8013F880 from a zero point to the CPU's
// point copy) with `*dir` within 768 of the centre-to-CPU direction (the angles at 0x80153C70), turns
// it two steps one way or the other (50 / 50); returns whether it did.
static s32 ai_avoid_outward(s32 *dir) {
    // ? the asm zeroes only x and z of the stack point (y is left unset); y is 0 here.
    Vec3 c = {0.0f, 0.0f, 0.0f};
    Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
    if (!(100.0 < (f64)func_8013F880(&c, &sp, nullptr)))
        return 0;
    s32 out = func_8013F5B0(&c, &sp);  // dir8 from the centre to the CPU
    if (abs_i(func_8013F67C(mem_s32(0x80153C70 + 4u * (u32)out), mem_s32(0x80153C70 + 4u * (u32)*dir))) >= 768)
        return 0;
    *dir = (*dir + (chance_check(500) ? 2 : -2)) & 7;
    return 1;
}

// N64 0x8011683C: mode 51, walking up to the opponent. Step 0: the direction to it; away from the
// centre and pointing outward (ai_avoid_outward), two steps aside for 5-36 frames; otherwise 40%
// straight, 60% a direction 2-6 steps round, for 7-38 frames, noting the opponent's situation at
// 0x8015DA1C. Step 1: holds that d-pad; mode 0 when the time is up or the opponent's state changed;
// while it is in state 1, 27, 28 or 49 it just walks; otherwise more than 170 away with where-class
// 0x8401, a 40% roll (none for a holder of a weapon with trait 0x80175B68 at 3 when the opponent's
// situation is 15) to try a grapple.
// No Mercy: ai_mode_41_approach (0x80104024). The straight path also stores the opponent's situation
// (AI block +0x48) at 0x8015DA1C (No Mercy stores nothing); the walking states are 1 / 27 / 28 / 49
// (No Mercy 1 / 27 / 28 / 46); the where mask 0x8401 (0x101); ai_dir8_to_target, ai_grapple_try_chance
// and ai_set_mode are inlined.
void ai_mode_51_approach() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
        Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
        s32 d = func_8013F5B0(&sp, &op);  // dir8_to the opponent
        if (ai_avoid_outward(&d)) {
            mem_w16(blk(0x10), mem_u16(0x80153C90 + 2u * (u32)d));  // pending
            s32 r = rand_pool_next();
            mem_w32(blk(0x18), (u32)((r & 0x1F) + 5));
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        s32 off = 0;
        if (rand_pool_next() >= 400)
            off = rand_pool_next() % 5 + 2;
        mem_w16(blk(0x10), mem_u16(0x80153C90 + 2u * (u32)((d + off) & 7)));
        s32 r = rand_pool_next();
        mem_w32(blk(0x18), (u32)((r & 0x1F) + 7));
        mem_w32(0x8015DA1C, mem_u32(blk(0x48)));  // ? the opponent's situation, noted
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    s32 t = mem_s32(blk(0x18)) - 1;
    mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
    mem_w32(blk(0x18), (u32)t);
    s32 noted = mem_s16(blk(0x56));  // the opponent's state when the mode was set
    if (t <= 0 || noted != g_ai_opp->state) {
        ai_set_mode(0);  // think
        return;
    }
    if (noted == 1 || noted == 27 || noted == 28 || noted == 49)
        return;
    if ((f64)mem_f32(blk(0x60)) > 170.0 && (mem_u16(blk(0x8A)) & 0x8401)) {
        s32 chance = 400;
        if ((g_ai_self->flags_ef & 1) && mem_s8(0x80175B68) == 3)
            chance = (mem_s32(blk(0x48)) != 15) ? 400 : 0;
        if (chance_check(chance))
            ai_try_grapple(1);
    }
}

// N64 0x80116B5C: mode 52, the grapple evade: step 0 the wait (ai_evade_timer); step 1 when it runs
// out, L; step 2 back to mode 0 unless the CPU is in the evade (state 116).
// No Mercy: ai_mode_42_evade_grapple (0x801042F4). The evade state is 116 (No Mercy 0x6B); steps 0 / 1
// add one to the step (No Mercy stores 1 / 2, the same); ai_set_mode is inlined.
void ai_mode_52_evade_grapple() {
    switch (mem_s32(blk(0x04))) {
    case 0: {
        s32 t = ai_evade_timer();
        mem_w32(blk(0x18), (u32)t);
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 1: {
        s32 t = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)t);
        if (t > 0)
            return;
        mem_w16(blk(0x0C), 32);  // hold L
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 2:
        if (g_ai_self->state != 116)  // the grapple evade
            ai_set_mode(0);  // think
        return;
    default:
        return;
    }
}

// N64 0x80116DD0: mode 54, runs (C-down) from the opponent's side through itself, turned two steps
// away if that points outward from 100 out (ai_avoid_outward); after 8-15 frames of running (own
// situation 2) presses the d-pad (0xF00) and keeps running (mode 132); a rebound (4) keeps running
// at once; anything else thinks.
// No Mercy: ai_mode_44_run_at (0x801044B8). No difference found beyond numbers: the keep-running mode
// is 132 (No Mercy 119); the direction angles are at 0x80153C70 and the d-pad table at 0x80153C90;
// ai_set_mode is inlined.
void ai_mode_54_run_at() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
        s32 d = func_8013F5B0(&op, &sp);  // dir8 from the opponent to the CPU
        ai_avoid_outward(&d);
        mem_w16(blk(0x0C), (u16)(mem_u16(0x80153C90 + 2u * (u32)d) | 4));  // held: d-pad + C-down
        s32 r = rand_pool_next();
        mem_w32(blk(0x18), (u32)((r & 7) + 8));
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    s32 own = mem_s32(blk(0x24));
    if (own == 2) {  // running
        s32 t = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)t);
        if (t >= 0)
            return;
        mem_w16(blk(0x0E), 0xF00);  // press the d-pad
        ai_set_mode(132);  // keep running (No Mercy KeepRunning)
        return;
    }
    if (own == 4) {
        ai_set_mode(132);
        return;
    }
    ai_set_mode(0);  // think
}

// N64 0x80116FE0: mode 55, backing off: the direction away from the opponent (turned aside like mode
// 51's when it points outward), held for 15-30 frames while standing; then mode 0.
// No Mercy: ai_mode_45_back_off (0x80104648). No difference found beyond addresses (direction angles
// 0x80153C70, d-pad table 0x80153C90); ai_set_mode is inlined.
void ai_mode_55_back_off() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
        s32 d = func_8013F5B0(&op, &sp);
        ai_avoid_outward(&d);
        u16 b = mem_u16(0x80153C90 + 2u * (u32)d);
        mem_w16(blk(0x10), b);  // pending
        mem_w16(blk(0x0C), b);  // held
        s32 r = rand_pool_next();
        mem_w32(blk(0x18), (u32)((r & 0xF) + 15));
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    if (mem_s32(blk(0x24)) == 1) {
        s32 t = mem_s32(blk(0x18));
        mem_w32(blk(0x18), (u32)(t - 1));
        if (t > 0) {
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));
            return;
        }
    }
    ai_set_mode(0);  // think
}

// N64 0x80117288: mode 57, blocking a strike or a dive. Step 0: against a striker (opponent
// situation 8) or a diver (26, or 27 when the opponent's (state, step) is one of the seven pairs at
// 0x8015333C; otherwise 27 waits) the block timer (ai_block_timer) and the joints the opponent's
// move hits with (its record bytes +0x0D-+0x0F: 20 stands for joints 9 and 17, 21 for joints 8 and
// 15) into the list at 0x8015DA20 (count 0x8015DA28); any other situation mode 0. Step 1 (from the
// same frame): the timer counts down; at 0 against a striker R (the block); against a diver, while
// every listed joint is still more than 50 above the CPU's joint 5 (+0x10C) the timer waits, else R;
// anything else mode 0. Step 2: mode 0 when no longer blocking (own situation 14).
// No Mercy: ai_mode_47_block_dive (0x80104860). The dive situations are 26 / 27 (No Mercy 25 / 26);
// the (state, step) table has seven pairs at 0x8015333C (No Mercy six at 0x80145ED8); the joint
// list and its count are the globals 0x8015DA20 (bytes) / 0x8015DA28 (s32) (No Mercy in the AI
// block); a move byte 21 expands to joints 8 and 15 (No Mercy has only the 20 case); the joints are
// 16-byte records from +0xB8, y at +4 (No Mercy 12-byte from +0x114); ai_set_mode is inlined.
void ai_mode_57_block_dive() {
    s32 step = mem_s32(blk(0x04));
    const Wrestler *o = g_ai_opp;
    if (step == 0) {
        s32 osit = mem_s32(blk(0x48));  // the opponent's situation
        if (osit == 27) {
            s32 i;
            for (i = 0; i < 7; i++) {
                if (o->state == mem_s16(0x8015333C + 4u * (u32)i) &&
                    o->state_step == mem_s16(0x8015333E + 4u * (u32)i))
                    break;
            }
            if (i == 7)
                return;
        } else if (osit != 26 && osit != 8) {
            ai_set_mode(0);  // think
            return;
        }
        s32 t = ai_block_timer();
        mem_w32(0x8015DA28, 0);  // the joint count
        mem_w32(blk(0x18), (u32)t);  // the mode timer
        for (s32 i = 0; i < 3; i++) {
            s8 j = mem_s8(g_ai_opp->move + 0x0D + (u32)i);
            if (j == 20) {
                mem_w8(0x8015DA20 + (u32)mem_s32(0x8015DA28), 9);
                mem_w32(0x8015DA28, (u32)(mem_s32(0x8015DA28) + 1));
                mem_w8(0x8015DA20 + (u32)mem_s32(0x8015DA28), 17);
            } else if (j == 21) {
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
        s32 t = mem_s32(blk(0x18)) - 1;
        s32 osit = mem_s32(blk(0x48));
        mem_w32(blk(0x18), (u32)t);
        if (osit == 8) {
            if (t <= 0) {
                mem_w16(blk(0x0C), 0x10);  // held: R
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            }
            return;
        }
        if (osit < 26 || osit >= 28) {
            ai_set_mode(0);  // think
            return;
        }
        if (t > 0)
            return;
        s32 above = 0;
        s32 n = mem_s32(0x8015DA28);
        if (n > 0) {
            f32 sy = wf<f32>(g_ai_self, 0x10C);  // the CPU's joint 5, y
            for (s32 i = 0; i < n; i++) {
                s32 j = mem_s8(0x8015DA20 + (u32)i);
                // The move's joint numbers address 16-byte records at Wrestler +0xB8 (joint 1 is point_120); y at +4.
                f32 jy;
                std::memcpy(&jy, (const u8 *)o + 0xBC + 16 * j, 4);
                if (50.0 < (f64)(f32)(jy - sy))
                    above++;
            }
        }
        if (above == mem_s32(0x8015DA28)) {
            mem_w32(blk(0x18), (u32)(mem_s32(blk(0x18)) + 1));
        } else {
            mem_w16(blk(0x0C), 0x10);  // held: R
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        }
        return;
    }
    if (step == 2 && mem_s32(blk(0x24)) != 14)  // no longer blocking
        ai_set_mode(0);  // think
}

// N64 0x8011789C: modes 59 / 60 on the apron or standing. Step 0: the mode timer cleared; mode 59
// (not in a meter mode, flags_ee 0x06, nor with the trait byte 0x80175B52 == 2) pushes the stick for
// a taunt (ai_stick_taunt); mode 60 needs SPECIAL (flags_ee 0x02) and pushes the stick up (AI block
// +0x13 = 80): the taunt into finisher mode. Step 1: mode 60 gives up after 60 frames; back to mode
// 0 when the opponent's state changed or the CPU is no longer taunting (own situation 48).
// No Mercy: ai_mode_49_apron_wait_taunt (0x80104CDC). Modes 59 / 60 (No Mercy 49 / 50); the trait
// byte is 0x80175B52 (No Mercy kTraits[9]); the taunting situation is 48 (No Mercy 43); ai_set_mode
// is inlined.
void ai_mode_59_apron_wait_taunt() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        mem_w32(blk(0x18), 0);  // the mode timer
        if (mem_s32(blk(0x00)) == 59 &&
            ((g_ai_self->flags_ee & 6) || mem_s8(0x80175B52) == 2)) {
            ai_set_mode(0);  // think
            return;
        }
        if (mem_s32(blk(0x00)) == 60) {
            if (!(g_ai_self->flags_ee & 2)) {
                ai_set_mode(0);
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
    if (mem_s32(blk(0x00)) == 60) {
        s32 t = mem_s32(blk(0x18)) + 1;
        mem_w32(blk(0x18), (u32)t);
        if (t >= 61)
            ai_set_mode(0);
    }
    if (mem_s16(blk(0x56)) != g_ai_opp->state)  // the opponent's state when the mode was set
        ai_set_mode(0);
    if (mem_s32(blk(0x24)) != 48)
        ai_set_mode(0);
}

// N64 0x80117A6C: mode 61, the running grapple move. Step 0: within 220 (perceived) holds the
// d-pad for the opponent's zone (0x80153C68); beyond it step 1. Step 1: C-down held, and the move:
// unless the flag 0x801758D0 + slot is clear and the CPU is armed (flags_ef 0x01: B, reach from the
// list block +0x70), one from ai_pick_grapple_move (kind 7 against an opponent with frame_flags
// 0x08, else 6) and its reach (list block + 8 x index); the reach goes to 0x8015DA2C. Step 2, by own
// situation: rebounding (4) mode 132; 5 / 8 wait; running (2), at run step 2: within reach + 20 the
// move's button held; beyond it, against an opponent not in 21 / 31, after a skill roll and past
// 160 (perceived), the d-pad (0xF00 pressed) or R (weapon style 0x80175B68 == 3 with a weapon:
// always the d-pad); anything else mode 0.
// No Mercy: ai_mode_51_grapple_move (0x80104E18). The armed button is always B (No Mercy R under
// g_match_rules 0x2000, else B); the reach is kept in the global 0x8015DA2C (No Mercy in the AI
// block); the zone table 0x80153C68 is indexed by the zone itself (No Mercy 0x8014D228 by zone + 4);
// the opponent situations are 21 / 31 (No Mercy 20 / 30); the rebound mode is 132 (No Mercy 119);
// ai_set_mode is inlined.
void ai_mode_61_grapple_move() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        if ((f64)mem_f32(blk(0x60)) < 220.0)  // the distance, perceived
            mem_w16(blk(0x0C), mem_u16(0x80153C68 + 2u * (u32)(s32)mem_s16(blk(0x54))));  // by the opponent's zone
        else
            mem_w32(blk(0x04), 1);
        return;
    }
    if (step == 1) {
        const Wrestler *s = g_ai_self;
        mem_w16(blk(0x0C), 4);  // held: C-down
        f32 reach;
        if (mem_s8(0x801758D0 + (u32)(s32)s->slot) == 0 && (s->flags_ef & 1)) {
            mem_w16(blk(0x10), 0x4000);  // pending: B
            reach = mem_f32(mem_u32(blk(0x94)) + 0x70);
        } else {
            s32 idx;
            u16 b = ai_pick_grapple_move(1, (g_ai_opp->frame_flags & 8) ? 7 : 6, &idx);
            mem_w16(blk(0x10), b);
            reach = mem_f32(mem_u32(blk(0x94)) + 8u * (u32)idx);
        }
        mem_wf32(0x8015DA2C, reach);
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 2)
        return;
    s32 sit = mem_s32(blk(0x24));
    if (sit == 4) {
        ai_set_mode(132);  // keep running
        return;
    }
    if (sit == 5 || sit == 8)
        return;
    if (sit != 2) {
        ai_set_mode(0);  // think
        return;
    }
    if (g_ai_self->state_step != 2)
        return;
    if ((f64)mem_f32(blk(0x68)) < (f64)mem_f32(0x8015DA2C) + 20.0) {
        mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
        return;
    }
    s32 so = mem_s32(blk(0x48));
    if (so == 21 || so == 31)
        return;
    if (!chance_check(mem_s32(blk(0x20))))  // skill
        return;
    if (!(160.0 < (f64)mem_f32(blk(0x60))))
        return;
    if ((g_ai_self->flags_ef & 1) && mem_s8(0x80175B68) == 3)  // weapon style trait
        mem_w16(blk(0x0E), 0xF00);  // pressed
    else if (chance_check(500))
        mem_w16(blk(0x0E), 0xF00);
    else
        mem_w16(blk(0x0C), 0x10);  // held: R
}

// N64 0x8011806C: mode 64, getting up (own situation 25). Step 0, by the get-up's step: in the
// crouch (state_step 2): with the opponent 160 or more away (perceived), in a tag match its partner
// in the ring with the CPU (flags5c 0x08 on both) within 130 (or under match type 0x10400 anyone
// else within 160), R and func_801040D0; else step 1. Closer, with the where-class (AI block +0x8A)
// 0x8401: R (the crouch) and, facing the opponent within 170, a skill roll by what it does:
// standing (1) B / A by the get-up strike's chance (800 if move 217 is a favourite, else 500) then
// mode 0; striking (8) L too and step 1; grappling (11) B, blocking (14) A, then mode 0; down (15),
// held (+0x72 0x03) or flags5c 0x07 step 1. Failing the roll a random 0-449 as standing, 450-899
// adds L, 900+ releases all; step 1. Earlier steps of the get-up: a skill roll within 160 holds R;
// later steps step 1. Not in situation 25 any more: mode 0. Step 1: standing, a skill roll against a
// striker R, against a grappler mode 53 or 52; else mode 0 (still getting up: wait).
// No Mercy: ai_mode_54_get_up (0x80105354). The where-class mask is 0x8401 at +0x8A (No Mercy
// 0x101); the tag test is match type 0x200 with the in-ring flag flags5c 0x08 on the CPU and on
// g_ai_opp_partner (No Mercy 0x2000, location 0x01, g_wrestlers[opponent's partner]), the others'
// test match type 0x10400 (No Mercy 0xC000); the focus switch is func_801040D0 (No Mercy
// ai_press_focus_switch); the default case tests +0x72 0x03 and flags5c 0x07 (No Mercy flags80 0xC0
// / 0x07); the situation is 25 (No Mercy 24) and the step-1 modes 53 / 52; after a press that sets
// mode 0 the code still runs the situation check (a second, identical ai_set_mode(0)); ai_set_mode
// is inlined.
void ai_mode_64_get_up() {
    Wrestler *s = g_ai_self;
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        s32 gs = s->state_step;
        if (gs == 2) {
            if (!((f64)mem_f32(blk(0x60)) < 160.0)) {  // the distance, perceived
                // The CPU's own copy of its point_120 (No Mercy's A_AI_SELF_POINT).
                Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
                if ((g_match_type & 0x200) && (s->flags5c & g_ai_opp_partner->flags5c & 8) &&
                    (f64)func_8013F880(&sp, &g_ai_opp_partner->point_120, nullptr) < 130.0) {
                    mem_w16(blk(0x0C), 0x10);  // held: R
                    func_801040D0();
                    return;
                }
                if (g_match_type & 0x10400) {
                    // The records come through the pointer at 0x80175A74 (No Mercy's A_AI_WRESTLERS).
                    for (s32 i = 0; i < 4; i++) {
                        Wrestler *x = &g_wrestlers[i];
                        if (wf<s16>(x, 0x18) == -1 || x->slot == g_ai_self->slot || x->slot == g_ai_opp->slot)
                            continue;
                        if ((f64)func_8013F880(&sp, &x->point_120, nullptr) < 160.0) {
                            mem_w16(blk(0x0C), 0x10);
                            func_801040D0();
                            return;
                        }
                    }
                }
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
                return;
            }
            if (mem_u16(blk(0x8A)) & 0x8401) {  // the where-class
                mem_w16(blk(0x0C), 0x10);  // held: R
                if (abs_i(func_8013F67C(s->facing, mem_s32(blk(0x70)))) >= 170)  // vs the angle to the opponent
                    return;
                // AI block +0x90: the move set (32-byte entries, flags at +28): move 217's favourite bit.
                s32 strike = (mem_u32(mem_u32(blk(0x90)) + 0x1B3C) & 0x8000) ? 800 : 500;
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
                        mem_w16(blk(0x0C), (u16)(mem_u16(blk(0x0C)) | 0x4000));
                        ai_set_mode(0);  // think
                        break;
                    case 14:
                        mem_w16(blk(0x0C), (u16)(mem_u16(blk(0x0C)) | 0x8000));
                        ai_set_mode(0);
                        break;
                    case 15:
                        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
                        break;
                    default:
                        if ((wf<u8>(g_ai_opp, 0x72) & 3) || (g_ai_opp->flags5c & 7))  // held (No Mercy flags80 0xC0)
                            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
                        break;
                    }
                } else {
                    s32 r = rand_pool_next();
                    if (r < 450) {
                        act = 1;
                    } else if (r < 900) {
                        act = 2;
                    } else {
                        mem_w16(blk(0x0C), 0);
                        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
                    }
                }
                if (act == 1) {
                    u16 b = chance_check(strike) ? 0x4000 : 0x8000;
                    mem_w16(blk(0x0C), (u16)(mem_u16(blk(0x0C)) | b));
                    ai_set_mode(0);
                } else if (act == 2) {
                    mem_w16(blk(0x0C), (u16)(mem_u16(blk(0x0C)) | 0x20));  // add L
                    mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
                }
            }
        } else if (gs >= 2) {
            mem_w32(blk(0x04), 1);
        } else if (chance_check(mem_s32(blk(0x20))) && (f64)mem_f32(blk(0x60)) < 160.0) {
            mem_w16(blk(0x0C), 0x10);
        }
        if (mem_s32(blk(0x24)) != 25)  // no longer getting up
            ai_set_mode(0);
        return;
    }
    if (step != 1)
        return;
    s32 own = mem_s32(blk(0x24));
    if (own != 1) {
        if (own != 25)
            ai_set_mode(0);
        return;
    }
    if (!chance_check(mem_s32(blk(0x20)))) {
        ai_set_mode(0);
        return;
    }
    s32 so = mem_s32(blk(0x48));
    if (so == 8) {
        mem_w16(blk(0x0C), 0x10);  // held: R
        return;
    }
    if (so == 11)
        ai_set_mode(chance_check(500) ? 53 : 52);
    else
        ai_set_mode(0);
}

// N64 0x80118BC8: mode 70, walks 25-42 frames by ring zone and slot. Step 0: by the CPU's
// zone (AI block +0x42), zones 0 / 2 d-pad 0x100 or 0x200, zones 1 / 3 0x800 or 0x400 (slot bit
// 0x02 picks), and a timer of 25 + rand % 18. Step 1: holds it; mode 0 when the timer runs out, when
// the CPU stops standing (own situation 1), or when it is on the floor (flags5c 0x40) with that
// direction in the upper half of its dpad_held.
// No Mercy: ai_mode_60_walk_zone (0x80105BDC). The extra end on flags5c 0x40 and dpad_held is new
// (No Mercy has none); for a zone outside 0-3 the original stores whatever the caller left in a2
// (No Mercy 0); ai_set_mode is inlined.
void ai_mode_70_walk_zone() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        s32 z = mem_s16(blk(0x42));  // the CPU's zone
        u16 b;
        if (z == 0 || z == 2)
            b = (g_ai_self->slot & 2) ? 0x100 : 0x200;
        else if (z == 1 || z == 3)
            b = (g_ai_self->slot & 2) ? 0x800 : 0x400;
        else
            // ? the original leaves a2 unset here and stores the caller's a2 as the pending d-pad.
            VP_UNPORTED("zone outside 0-3: pending d-pad from an unset register");
        mem_w16(blk(0x10), b);  // pending
        s32 r = rand_pool_next();
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        mem_w32(blk(0x18), (u32)(r % 18 + 25));  // the mode timer
        return;
    }
    if (step != 1)
        return;
    s32 t = mem_s32(blk(0x18)) - 1;
    mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
    mem_w32(blk(0x18), (u32)t);
    if (t >= 0 && mem_s32(blk(0x24)) == 1) {
        const Wrestler *s = g_ai_self;
        if (!(s->flags5c & 0x40))
            return;
        // ? a u16 read at +0xA4: the upper half of the s32 dpad_held.
        if (!((u16)((u32)s->dpad_held >> 16) & mem_u16(blk(0x10))))
            return;
    }
    ai_set_mode(0);  // think
}

// N64 0x80118D60: mode 71, walks the apron to the partner: 32 frames on one heading (the direction
// from the CPU's point copy to the partner's point_120), then fresh. Over at once when the partner
// is flagged (flags_e9 0x08), not free to walk the apron (apron_walk_dpad), or not where expected:
// slot bit 0x02 needs flags5c 0x50 and, with 0x40, z not beyond 300; otherwise flags5c 0x10. Within
// 160 (perceived) a skill roll at an opponent striking (8) or grappling (11) hands to
// ai_apron_react; C-up (the tag) within 80 of a partner standing (1) or in 151. Over when not
// standing.
// No Mercy: ai_mode_61_apron_walk (0x80105D14). The partner is g_ai_partner; flags_e9 0x08 (No Mercy
// 0x10); the place test by slot bit 0x02 (flags5c 0x50, and 0x40 only up to z 300; else 0x10) is
// new (No Mercy: location 0x02); the partner states are 1 / 151; the direction table is 0x80153C90
// and the direction / distance come from func_8013F5B0 / func_8013F880 on the point copy
// 0x8016C190; ai_set_mode is inlined.
void ai_mode_71_apron_walk() {
    const Wrestler *p = g_ai_partner;
    if (p->flags_e9 & 8) {
        ai_set_mode(0);  // think
        return;
    }
    if (apron_walk_dpad(p->slot)) {
        ai_set_mode(0);
        return;
    }
    if ((u16)p->slot & 2) {
        u16 loc = p->flags5c;
        if (!(loc & 0x50)) {
            ai_set_mode(0);
            return;
        }
        if ((loc & 0x40) && 300.0 < (f64)p->point_120.z) {
            ai_set_mode(0);
            return;
        }
    } else if (!(p->flags5c & 0x10)) {
        ai_set_mode(0);
        return;
    }
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};  // the CPU's point copy
        mem_w32(blk(0x18), 32);  // the mode timer
        s32 d = func_8013F5B0(&sp, &g_ai_partner->point_120);
        mem_w16(blk(0x10), mem_u16(0x80153C90 + 2u * (u32)d));  // pending: that direction's d-pad
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    bool near = (f64)mem_f32(blk(0x60)) < 160.0;  // the distance, perceived
    mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
    if (near && chance_check(mem_s32(blk(0x20)))) {
        s32 so = mem_s32(blk(0x48));
        if ((so == 8 || so == 11) && ai_apron_react())
            return;
    }
    s32 t = mem_s32(blk(0x18)) - 1;
    mem_w32(blk(0x18), (u32)t);
    if (t <= 0) {
        mem_w32(blk(0x04), 0);
    } else {
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
        if ((f64)func_8013F880(&sp, &g_ai_partner->point_120, nullptr) < 80.0) {
            s32 ps = g_ai_partner->state;
            if (ps != 1 && ps != 151) {
                ai_set_mode(0);
                return;
            }
            mem_w16(blk(0x0E), 8);  // pressed: C-up
        }
    }
    if (g_ai_self->state != 1)
        ai_set_mode(0);
}

// N64 0x801190F4: mode 72, at an opponent on the floor (flags5c 0x20): from its side, walks back
// from the ropes to 260, then C-down and A over; or (attrs +0x34 0x04) by ai_go_outside_steps. A
// rebound (own situation 4) off the far ropes goes on to step 4: R held and pressed while running,
// a taunt (ai_stick_taunt) at its end (situation 5) unless the trait byte 0x80175B52 is 2 or the
// CPU has SPECIAL (flags_ee 0x02). With the byte 0x800B5D14 == 4 and the opponent's zone 0 the mode
// ends at once.
// No Mercy: ai_mode_62_go_outside (0x80105FC8). The first test (0x800B5D14 == 4 with zone 0) is new;
// the opponent's place is flags5c 0x20 (No Mercy location 0x04) and the situation that ends it 53
// (No Mercy 48); the attrs word is +0x34 (No Mercy +0x38); the side distance is inlined (230 - x /
// z or x / z + 230 by zone, from the point copy 0x8016C190); the d-pad table is 0x80153C58 (No
// Mercy 0x8014D220); the through-the-ropes situation is 27 (No Mercy 26), the taunting one 48 (No
// Mercy 43); the trait byte is 0x80175B52 (No Mercy 0x8016B9CE); ai_set_mode is inlined.
void ai_mode_72_go_outside() {
    switch ((u32)mem_s32(blk(0x04))) {
    case 0: {
        // ? 0x800B5D14: a byte not in No Mercy's code (4 with the opponent's zone 0 ends the mode).
        if (mem_u8(0x800B5D14) == 4 && mem_s16(blk(0x54)) == 0) {
            ai_set_mode(0);  // think
            return;
        }
        if (!(g_ai_opp->flags5c & 0x20)) {
            ai_set_mode(0);
            return;
        }
        if (mem_s32(blk(0x48)) == 53) {
            ai_set_mode(0);
            return;
        }
        if (mem_u32(g_ai_self->attrs + 0x34) & 4) {
            if (!ai_go_outside_steps())
                ai_set_mode(0);
            return;
        }
        s32 zone = mem_s16(blk(0x54));  // the opponent's zone
        f32 d;
        if (zone == 0)
            d = (f32)(230.0 - (f64)mem_f32(0x8016C198));  // the CPU's point copy, z
        else if (zone == 1)
            d = (f32)(230.0 - (f64)mem_f32(0x8016C190));  // x
        else if (zone == 2)
            d = (f32)((f64)mem_f32(0x8016C198) + 230.0);
        else if (zone == 3)
            d = (f32)((f64)mem_f32(0x8016C190) + 230.0);
        else
            // ? the original compares f0 as the caller left it.
            VP_UNPORTED("zone outside 0-3: distance from an unset register");
        if (260.0 < (f64)d)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            mem_w16(blk(0x0C), mem_u16(0x80153C58 + 2u * (u32)zone));  // held: toward the ropes
        return;
    }
    case 1:
        mem_w16(blk(0x0C), 4);  // held: C-down
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 2: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 4)
            mem_w32(blk(0x04), 4);
        else if (sit == 2)
            mem_w16(blk(0x0C), 0x8000);  // held: A
        else if (sit == 27)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(0);
        return;
    }
    case 3:
        if (mem_s32(blk(0x24)) != 27)
            ai_set_mode(0);
        return;
    case 4: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 4)
            return;
        if (sit == 2) {
            mem_w16(blk(0x0C), 16);  // held: R
            mem_w16(blk(0x0E), 16);  // pressed: R
        } else if (sit == 5) {
            if (mem_s8(0x80175B52) != 2 && !(g_ai_self->flags_ee & 2))
                ai_stick_taunt();
        } else if (sit != 48) {
            ai_set_mode(0);
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x80119480: mode 72's way through the ropes (AI block +0x08 the sub-step; attrs +0x34 0x04):
// C-down held with the d-pad (0x80153C60) along the side whose corner (x / z pairs at 0x80153BF0,
// the zone after the opponent's or the one across) is farther from the line through the opponent's
// point copy; then on situation 2 / 4 the sub-steps 2 / 3, in sub-step 2 standing (1) the mode's
// next step, in sub-step 3 running (2) all four d-pad bits (0xF00) pressed. 0 when the CPU is doing
// something else.
// No Mercy: ai_go_outside_steps (0x80106210). The corners are x / z pairs (8 bytes) at 0x80153BF0
// (No Mercy 12-byte points at 0x8014D1A8) and the angle to the opponent is func_8013F880's fourth
// word (No Mercy angle_to); the first zone wraps only at 4 (No Mercy & 3); sub-step 0 increments
// the sub-step (No Mercy sets 1); the d-pad table is 0x80153C60 (No Mercy 0x8014D228).
s32 ai_go_outside_steps() {
    switch (mem_s32(blk(0x08))) {
    case 0: {
        // ai_update's copy of the opponent's point_120 (No Mercy's A_AI_OPP_POINT).
        Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
        s32 first = mem_s16(blk(0x54)) + 1;  // the zone after the opponent's
        if (first == 4)
            first = 0;
        // ? the corner's y is left unset by the asm; func_8013F880 and side_point read only x and z.
        Vec3 corner = {mem_f32(0x80153BF0 + 8u * (u32)first), 0.0f, mem_f32(0x80153BF4 + 8u * (u32)first)};
        Vec4 rel;  // x dx, y the distance, z dz, w the angle (an s32)
        func_8013F880(&corner, &op, &rel);
        s32 angle;
        std::memcpy(&angle, &rel.w, 4);
        Vec3 at;  // the original writes it over rel's first 12 bytes
        side_point(&corner, angle, &at);
        f32 d1 = func_8013F880(&corner, &at, nullptr);
        s32 second = (s16)(mem_u16(blk(0x54)) ^ 2);  // the zone across
        corner = {mem_f32(0x80153BF0 + 8u * (u32)second), 0.0f, mem_f32(0x80153BF4 + 8u * (u32)second)};
        func_8013F880(&corner, &op, &rel);
        std::memcpy(&angle, &rel.w, 4);
        side_point(&corner, angle, &at);
        f32 d2 = func_8013F880(&corner, &at, nullptr);
        s32 pick = (d2 < d1) ? first : second;
        mem_w16(blk(0x0C), (u16)(mem_u16(0x80153C60 + 2u * (u32)pick) | 4));  // held: that d-pad and C-down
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
            mem_w16(blk(0x0E), 0xF00);  // pressed
            return 1;
        }
        return sit == 4;
    }
    default:
        return 1;
    }
}

// N64 0x801196D0: modes 73 / 74, a dive at an opponent outside the ring (flags5c 0x20, not in situation 53): lines up
// with it along its zone's side to within 50 (step 0), keeps within 100 of the side's middle (1), then the zone's d-pad
// with C-down, A pending (73) or the stick up (74) (2); waits for situation 4 (3); then holds the pending button and
// stick on 4, or on a run (2) at an opponent still out there, else presses the whole d-pad on 2 (4). In situation 27
// under match type 0x100, for a +0x18 == 1 wrestler (flags_ee 0x04 or spirit under 90) in state step 4: step 5 or 6
// at even odds; 5 puts the stick up on 27 and waits through 48, 6 waits out 27.
// No Mercy: ai_mode_63_walk_to_edge_and_dive (0x80106438). The opponent test is flags5c 0x20 and situation 53 (No
// Mercy location 0x04 and 48); the zone d-pad table is 0x80153C58 (No Mercy 0x8014D220); step 4 ends on anything but
// 4 / 2 / 27 (No Mercy 26) and on 27 may pick step 5 or 6 (No Mercy just waits there); step 5 sets the stick on 27 and
// waits on 48 (No Mercy 26 and 43); step 6 waits on 27 (No Mercy 26); ai_set_mode is inlined.
void ai_mode_73_walk_to_edge_and_dive() {
    switch (mem_s32(blk(0x04))) {  // the mode's step
    case 0: {
        if (!(g_ai_opp->flags5c & 0x20) || mem_s32(blk(0x48)) == 53) {  // the opponent's situation
            ai_set_mode(0);  // think
            return;
        }
        s32 zone = mem_s16(blk(0x54));  // the opponent's ring zone
        f32 d;
        f64 dd;
        if (zone == 0 || zone == 2) {
            // ai_update's copies of the CPU's and the opponent's point_120: along x.
            d = mem_f32(0x8016C190) - mem_f32(0x80175B40);
            dd = (f64)d;
            if (50.0 <= dd)
                mem_w16(blk(0x0C), 512);  // held
            if (dd <= -50.0)
                mem_w16(blk(0x0C), 256);
        } else if (zone == 1 || zone == 3) {
            d = mem_f32(0x8016C198) - mem_f32(0x80175B48);  // along z
            dd = (f64)d;
            if (50.0 <= dd)
                mem_w16(blk(0x0C), 1024);
            if (dd <= -50.0)
                mem_w16(blk(0x0C), 2048);
        } else {
            return;
        }
        if ((f64)absf(d) < 50.0)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 1: {
        if (!(g_ai_opp->flags5c & 0x20) || mem_s32(blk(0x48)) == 53) {
            ai_set_mode(0);  // think
            return;
        }
        s32 zone = mem_s16(blk(0x54));
        if (zone == 0) {
            if ((f64)mem_f32(0x8016C198) < -100.0) {
                mem_w16(blk(0x0C), 2048);
                return;
            }
        } else if (zone == 1) {
            if ((f64)mem_f32(0x8016C190) < -100.0) {
                mem_w16(blk(0x0C), 256);
                return;
            }
        } else if (zone == 2) {
            if (100.0 < (f64)mem_f32(0x8016C198)) {
                mem_w16(blk(0x0C), 1024);
                return;
            }
        } else if (zone == 3) {
            if (100.0 < (f64)mem_f32(0x8016C190)) {
                mem_w16(blk(0x0C), 512);
                return;
            }
        } else {
            return;
        }
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 2: {
        u16 b = mem_u16(0x80153C58 + 2u * (u32)(s32)mem_s16(blk(0x54)));  // the zone's d-pad
        s32 mode = mem_s32(blk(0x00));
        mem_w16(blk(0x0C), b | 4);  // held: with C-down
        if (mode == 73) {
            mem_w16(blk(0x10), 0x8000);  // pending: A
            mem_w8(blk(0x14), 0);        // the stick y to come
        }
        if (mem_s32(blk(0x00)) == 74) {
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
            ai_set_mode(0);  // think
        return;
    }
    case 4: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 4 ||
            (sit == 2 && (g_ai_opp->flags5c & 0x20) && mem_s32(blk(0x48)) != 53)) {
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // held = pending
            mem_w8(blk(0x13), mem_u8(blk(0x14)));    // the stick y
            return;
        }
        if (sit == 2) {
            mem_w16(blk(0x0E), 3840);  // pressed: the whole d-pad
            return;
        }
        if (sit != 27) {
            ai_set_mode(0);  // think
            return;
        }
        if (!(g_match_type & 0x100))
            return;
        Wrestler *s = g_ai_self;
        if (wf<s16>(s, 0x18) != 1)  // ? +0x18: a roster / control word
            return;
        if (!(s->flags_ee & 4) && !(s->spirit < 90))
            return;
        if (s->state_step != 4)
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
            ai_set_mode(0);  // think
        return;
    }
    case 6:
        if (mem_s32(blk(0x24)) != 27)
            ai_set_mode(0);  // think
        return;
    default:
        return;
    }
}

// N64 0x80119C78: modes 75 / 76, a run into the opponent's corner to climb and wait there: C-down to its quarter's
// corner (a clear side when flags5c 0x08; else, with the opponent at flags5c 0x40 past z 330 it thinks, and it needs
// flags5c 0x10, not with the AI flags 0x20 and partner_flags80 0x03), held until on the turnbuckle (situations 2 / 10;
// 30 frames at most), then C-down until act_flags 0x02 on state 10; perched (situation 26; C-down while act_flags
// 0x08): rule 0x10000 with the opponent in state 49 C-down and R; at a downed opponent (15, 16; 20 also C-down) a
// taunt by chance; 43 C-down unless its +0x72 0x02; 53 / 54 C-down and R; else its flags5c 0x01 C-down; else a running
// (3) opponent or a distance outside 130 to list +0x60 + 50 C-down and R; inside that window it waits.
// No Mercy: ai_mode_65_run_to_corner_and_climb (0x801068AC). Place masks flags5c 0x60 (think) / 0x08 (runner check) /
// 0x10 (No Mercy location 4 / 1 / 2); the extra think when the opponent is at flags5c 0x40 beyond z 330; the tag test
// is partner_flags80 0x03 (No Mercy 0xC0); the corner table is 0x80153C60 (No Mercy 0x8014D228); step 2 holds on states
// 3 / 160 / 161 and goes to mode 132 from state 4 (No Mercy Running / 158 / 159 and KeepRunning from the rebound);
// step 4 checks perch situation 26 (No Mercy 25) and first the rule 0x10000 / state 49 case (not in No Mercy); the
// downed situations are 15 / 16 / 20 (No Mercy 15 / 16 / 19), 43 (No Mercy 38) tests the opponent's byte +0x72 0x02
// (No Mercy flags80 0x80), 53 / 54 (No Mercy 48 / 49); the trait byte is 0x80175B52 (No Mercy 0x8016B9CE); the list
// pointer is at +0x94 (No Mercy +0x8C); ai_set_mode is inlined.
void ai_mode_75_run_to_corner_and_climb() {
    Wrestler *s = g_ai_self;
    switch (mem_s32(blk(0x04))) {  // the mode's step
    case 0: {
        mem_w32(blk(0x18), 0);  // the mode's timer
        u16 loc = s->flags5c;
        if (loc & 0x60) {
            ai_set_mode(0);  // think
            return;
        }
        if (loc & 0x08) {
            if (!ai_runner_target(mem_s16(blk(0x52)))) {  // the opponent's ring quarter
                ai_set_mode(0);
                return;
            }
        } else {
            // The opponent at 0x40 beyond z 330 (ai_update's copy of its point_120).
            if ((g_ai_opp->flags5c & 0x40) && 330.0 < (f64)mem_f32(0x80175B48)) {
                ai_set_mode(0);
                return;
            }
            if (!(s->flags5c & 0x10))
                return;
            if ((mem_u8(blk(0x88)) & 0x20) && (s->partner_flags80 & 3)) {  // AI flags 0x20: tag
                ai_set_mode(0);
                return;
            }
        }
        s32 q = mem_s16(blk(0x52));
        mem_w16(blk(0x0E), 4);  // pressed: C-down
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        u16 b = mem_u16(0x80153C60 + 2u * (u32)q) | 4;  // the quarter's corner d-pad, with C-down
        mem_w16(blk(0x10), b);  // pending
        mem_w16(blk(0x0C), b);  // held
        return;
    }
    case 1: {
        s32 sit = mem_s32(blk(0x24));  // its own situation
        if (sit == 2 || sit == 10) {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        } else if (sit != 1) {
            ai_set_mode(0);  // think
        } else {
            s32 t = mem_s32(blk(0x18)) + 1;
            mem_w32(blk(0x18), (u32)t);
            if (t >= 31) {
                ai_set_mode(0);
                return;
            }
            mem_w16(blk(0x0E), 4);
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));
        }
        return;
    }
    case 2: {
        s32 st = s->state;
        if (st == 10)  // turnbuckle perch
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else if (st == 3 || st == 160 || st == 161)  // running
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));
        else if (st == 4)  // run rebound
            ai_set_mode(132);
        else
            ai_set_mode(0);  // think
        return;
    }
    case 3:
        if (s->state != 10) {
            ai_set_mode(0);  // think
            return;
        }
        mem_w16(blk(0x0C), 4);
        if (s->act_flags & 2)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 4: {
        if (mem_s32(blk(0x24)) != 26) {
            ai_set_mode(0);  // think
            return;
        }
        if (g_ai_self->act_flags & 8) {
            mem_w16(blk(0x0C), 4);
            return;
        }
        if ((g_match_rules & 0x10000) && g_ai_opp->state == 49) {
            mem_w16(blk(0x0C), 4);
            mem_w16(blk(0x0E), 16);  // pressed: R
            return;
        }
        Wrestler *o = g_ai_opp;
        s32 so = mem_s32(blk(0x48));  // the opponent's situation
        if (so == 15 || so == 16 || so == 20) {
            if (so == 20)
                mem_w16(blk(0x0C), 4);
            // 0x80175B52: a trait byte of the opponent's AI copy (No Mercy 0x8016B9CE).
            if (mem_s8(0x80175B52) != 2 && !(g_ai_self->flags_ee & 2) && mem_s16(blk(0x50)) >= 31 &&
                chance_check(200)) {
                mem_w16(blk(0x0C), 4);
                ai_stick_taunt();
            }
        } else if (so == 43) {
            if (!(wf<u8>(o, 0x72) & 2))  // ? +0x72: No Mercy's flags80 0x80 by place
                mem_w16(blk(0x0C), 4);
        } else if (so == 53 || so == 54) {
            mem_w16(blk(0x0C), 4);
            mem_w16(blk(0x0E), 16);
        } else if (o->flags5c & 1) {
            mem_w16(blk(0x0C), 4);
        } else {
            f64 d = (f64)mem_f32(blk(0x60));  // the distance, perceived
            u32 lb = mem_u32(blk(0x94));      // the slot's list block
            if (!(d < (f64)mem_f32(lb + 0x60) + 50.0) || !(130.0 < d) || o->state == 3) {
                mem_w16(blk(0x0C), 4);
                mem_w16(blk(0x0E), 16);
            }
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x8011A758: mode 78, C-down (with the pending direction too when the mode before this one in the slot's
// history, 0x8015252C entry 1, was 131). Running (situation 2): B within 150 at state step 2; with flags86 0x01,
// turned back away from the partner (within 227 of straight away), mode 132. Standing again (1): 20 frames a quarter
// round the opponent; 4 mode 132; 8 waits; else think.
// No Mercy: ai_mode_68_run (0x8010711C). The history mode is 131 (No Mercy ApronWalkToTag, 118); the flags86 bit is
// 0x01 (No Mercy 0x02); the angles come from func_8013F880's fourth word (No Mercy angle_to); the run mode is 132
// (No Mercy KeepRunning); ai_dir8_to_target is inlined (func_8013F5B0 and the table 0x80153C90); ai_set_mode is
// inlined.
void ai_mode_78_run() {
    Wrestler *s = g_ai_self;
    switch (mem_s32(blk(0x04))) {  // the mode's step
    case 0:
        mem_w16(blk(0x0C), 4);  // held: C-down
        if (mem_s16(0x8015252C + 2u + 20u * (u32)(s32)s->slot) == 131)  // the slot's previous mode
            mem_w16(blk(0x0C), mem_u16(blk(0x10)) | 4);
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 1: {
        s32 sit = mem_s32(blk(0x24));  // its own situation
        if (sit == 2) {
            if (s->state_step == 2 && (f64)mem_f32(blk(0x60)) < 150.0) {  // the distance, perceived
                mem_w16(blk(0x0C), 16384);  // B
                return;
            }
            if (!(s->flags86 & 1))
                return;
            // ai_update's copies of the CPU's and the opponent's point_120.
            Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
            Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
            s32 out_o[4], out_p[4];  // the 16-byte buffers func_8013F880 fills; +12 is the angle
            func_8013F880(&sp, &op, out_o);
            func_8013F880(&sp, &g_ai_partner->point_120, out_p);
            s32 d = abs_i(func_8013F67C(out_o[3], out_p[3]));
            if (2048 - d < 227)
                ai_set_mode(132);
            return;
        }
        if (sit == 1) {
            Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
            Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
            s32 dir = func_8013F5B0(&sp, &op);
            mem_w16(blk(0x10), mem_u16(0x80153C90 + 2u * (u32)((dir + 2) & 7)));  // pending: a quarter round
            mem_w32(blk(0x18), 20);  // the mode's timer
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        if (sit == 4)
            ai_set_mode(132);
        else if (sit != 8)
            ai_set_mode(0);  // think
        return;
    }
    case 2: {
        if (s->state != 1) {  // standing
            ai_set_mode(0);  // think
            return;
        }
        s32 t = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)t);
        if (t > 0)
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));
        else
            ai_set_mode(0);
        return;
    }
    default:
        return;
    }
}

// N64 0x8011AA28: mode 79, holding a caught kick: after a time from the style tables (15 +- 7 against a flags_ee 0x04
// opponent; else by the trait byte at 0x80175140, or 15 +- 5 by a 10% chance), A or B at even odds; then waits out
// situation 35.
// No Mercy: ai_mode_69_kick_catch (0x8010735C). The trait byte is 0x80175140 (No Mercy 0x8016B590), the tables
// 0x80153360 / 0x80153368 (No Mercy 0x80145EF8 / 0x80145F00); step 2 waits on situation 35 (No Mercy 34);
// ai_set_mode is inlined.
void ai_mode_79_kick_catch() {
    switch (mem_s32(blk(0x04))) {  // the mode's step
    case 0: {
        s32 base = 15, spread = 7;
        if (!(g_ai_opp->flags_ee & 4)) {
            s32 t = mem_s8(0x80175140);  // trait byte (No Mercy 0x8016B590)
            base = mem_s16(0x80153360 + 2u * (u32)t);
            spread = mem_s16(0x80153368 + 2u * (u32)t);
            if (chance_check(100)) {
                base = 15;
                spread = 5;
            }
        }
        s32 r = rand_pool_next();
        s32 m = r % (2 * spread);
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        mem_w32(blk(0x18), (u32)(base + m - spread));  // the mode's timer
        return;
    }
    case 1: {
        s32 t = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)t);
        if (t >= 0)
            return;
        mem_w16(blk(0x0E), chance_check(500) ? 0x8000 : 16384);  // pressed: A or B
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 2:
        if (mem_s32(blk(0x24)) != 35)  // its own situation
            ai_set_mode(0);  // think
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
        mem_w16(blk(0x10), chance_check(500) ? 0x8000 : 16384);  // pending: A or B
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
    } else if (step == 1) {
        if (mem_s32(blk(0x24)) == 36)  // its own situation
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));
        else
            ai_set_mode(0);  // think
    }
}

// N64 0x8011ADCC: mode 82, along its side toward the corner of its team (slot 2's other way): the side's d-pad, past
// 330 the other; over at the team's own quarter.
// No Mercy: ai_mode_72_walk_to_centre (0x80107668). Out of zones 0-3 it neither thinks nor returns: the asm stores
// a register no path sets (a2) as the held buttons (No Mercy thinks and holds nothing); in its own quarter it thinks and
// still holds the d-pad (as No Mercy); ai_set_mode is inlined.
void ai_mode_82_walk_to_centre() {
    s32 zone = mem_s16(blk(0x42));  // its own ring zone
    u16 b;
    if (g_ai_self->slot != 2) {
        if (zone == 0 || zone == 1) {
            b = zone == 0 ? 256 : 2048;
            if (mem_s16(blk(0x40)) == 0)  // its own ring quarter
                ai_set_mode(0);  // think
        } else if (zone == 2) {
            b = 330.0 < (f64)mem_f32(0x8016C190) ? 2048 : 256;  // ai_update's copy of its point_120
        } else if (zone == 3) {
            b = 330.0 < (f64)mem_f32(0x8016C198) ? 256 : 2048;
        } else {
            // ? a2 is not set on this path; the held buttons are whatever the caller left in it.
            VP_UNPORTED("held from an unset register (a2), zone outside 0-3");
        }
    } else {
        if (zone == 0) {
            b = (f64)mem_f32(0x8016C190) < -330.0 ? 1024 : 512;
        } else if (zone == 1) {
            b = (f64)mem_f32(0x8016C198) < -330.0 ? 512 : 1024;
        } else if (zone == 2 || zone == 3) {
            b = zone == 2 ? 512 : 1024;
            if (mem_s16(blk(0x40)) == 2)
                ai_set_mode(0);  // think
        } else {
            // ? a2 is not set on this path; the held buttons are whatever the caller left in it.
            VP_UNPORTED("held from an unset register (a2), zone outside 0-3");
        }
    }
    mem_w16(blk(0x0C), b);  // held
}

// N64 0x8011B79C: modes 92-95, approach a downed opponent (15): set up by mode 25 when it is flagged (flags5c 0x400),
// otherwise C-left by the mode and face up or down (flags8a 0x01) and waits through situations 58, 52 to standing,
// then by the angle to its facing: 92, 95 A within 796, a run past 1764, else around to its feet; 93, 94 A past
// 1252, a run under 284, else around to its head. 16 frames of d-pad force the A. Step 5 waits out the grapple (62),
// 6 runs (C-down on 1 / 2) to situation 47, 7 waits it out, back to step 4 standing.
// No Mercy: ai_mode_82_approach_downed_opponent_and_act (0x80107E4C). The opponent flag is flags5c 0x400 (No Mercy
// flags80 0x10) and the set-up mode 25 (No Mercy StrikeDownedOpponent); the angle is at +0x70 (No Mercy +0x64); the
// shared steps No Mercy keeps in helpers are inline here, with situations 58 / 52 (No Mercy 53 / 47), 62 (No Mercy 57)
// and 47 (No Mercy 42); the dir8 button table is 0x80153C90 and the dir8 is masked to 16 bits; ai_set_mode is inlined.
void ai_mode_92_approach_downed_opponent_and_act() {
    switch (mem_s32(blk(0x04))) {  // the mode's step
    case 0:
        mem_w32(blk(0x18), 0);  // the mode's timer
        mem_w16(blk(0x8E), 0);  // the mode to come back to
        if (mem_s32(blk(0x48)) != 15) {  // the opponent's situation: down
            ai_set_mode(0);  // think
        } else if (g_ai_opp->flags5c & 0x400) {
            s32 mode = mem_s32(blk(0x00));
            mem_w16(blk(0x8E), (u16)mode);
            ai_set_mode(25);
        } else {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        }
        return;
    case 1: {
        s32 mode = mem_s32(blk(0x00));
        bool up = g_ai_opp->flags8a & 1;
        if (mode == 93 || mode == 95)
            up = !up;
        else if (mode != 92 && mode != 94)
            return;
        if (up) {
            mem_w16(blk(0x0C), 2);  // held: C-left
            mem_w32(blk(0x04), 2);
        } else {
            mem_w32(blk(0x04), 4);
        }
        return;
    }
    case 2:
        if (mem_s32(blk(0x24)) != 58) {  // its own situation
            ai_set_mode(0);  // think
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
            ai_set_mode(0);  // think
        return;
    }
    case 4: {
        if (mem_s32(blk(0x48)) != 15) {
            ai_set_mode(0);  // think
            return;
        }
        if (g_ai_self->dpad_held) {
            s32 t = mem_s32(blk(0x18)) + 1;
            mem_w32(blk(0x18), (u32)t);
            if (t >= 16) {
                mem_w16(blk(0x0C), 0x8000);  // A
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
                return;
            }
        }
        s32 a = abs_i(func_8013F67C(mem_s32(blk(0x70)), g_ai_opp->facing));  // the angle to it against its facing
        s32 mode = mem_s32(blk(0x00));
        if (mode == 92 || mode == 95) {
            if (a < 796) {
                mem_w16(blk(0x0C), 0x8000);
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            } else if (a >= 1764) {
                mem_w16(blk(0x0C), 4);
                mem_w32(blk(0x04), 6);
            } else {
                u16 dir = (u16)(angle_dir8(g_ai_opp->facing) ^ 4);
                mem_w16(blk(0x0C), mem_u16(0x80153C90 + 2u * (u32)dir));  // round to its feet
            }
        } else if (mode == 93 || mode == 94) {
            if (a >= 1252) {
                mem_w16(blk(0x0C), 0x8000);
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            } else if (a < 284) {
                mem_w16(blk(0x0C), 4);
                mem_w32(blk(0x04), 6);
            } else {
                u16 dir = (u16)angle_dir8(g_ai_opp->facing);
                mem_w16(blk(0x0C), mem_u16(0x80153C90 + 2u * (u32)dir));  // round to its head
            }
        }
        return;
    }
    case 5:
        if (mem_s32(blk(0x24)) != 62)  // the grapple
            ai_set_mode(0);  // think
        return;
    case 6: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 1 || sit == 2)
            mem_w16(blk(0x0C), 4);  // C-down: run
        else if (sit == 47)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(0);  // think
        return;
    }
    case 7: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 1)
            mem_w32(blk(0x04), 4);
        else if (sit != 2 && sit != 47)
            ai_set_mode(0);  // think
        return;
    }
    default:
        return;
    }
}

// N64 0x8011C324: mode 100, at a lying (20) or dazed (16) opponent: a side to line up on (ai_line_up, into the words
// at 0x8015DA30: the side, then the frames to get there). Lying with time to spare it waits, within 50 on the axis,
// for that many frames left; then the side's d-pad with C-down, and A on a run (2); on the apron (4) mode 132.
// No Mercy: ai_mode_89_vs_lying (0x801086AC). ai_line_up writes to the fixed words 0x8015DA30 / 0x8015DA34 and the
// mode reads them there each step (No Mercy copies them to the pending buttons and block +0x9C in step 0); the side's
// d-pad table is 0x80153C50; the lying situation is 20 (No Mercy 19); on the run's leap the situation is 27 (No Mercy
// 26); 4 goes to mode 132 (No Mercy KeepRunning); a side d-pad other than the four leaves the distance in an unset
// register (No Mercy takes z); ai_set_mode is inlined.
void ai_mode_100_vs_lying() {
    switch (mem_s32(blk(0x04))) {  // the mode's step
    case 0: {
        // the original passes the fixed words 0x8015DA30 / 0x8015DA34; they are in the RDRAM image here, so the
        // two words go through a host pair and back
        s32 lu[2] = {mem_s32(0x8015DA30), mem_s32(0x8015DA34)};
        s32 lined = ai_line_up(lu);
        mem_w32(0x8015DA30, (u32)lu[0]);
        mem_w32(0x8015DA34, (u32)lu[1]);
        if (!(s8)lined) {
            ai_set_mode(0);  // think
            return;
        }
        s32 so = mem_s32(blk(0x48));  // the opponent's situation
        if (so == 16) {
            // Dazed: only when it gets there before the opponent's perceived time down runs out.
            if (mem_s32(0x8015DA34) < mem_s16(blk(0x50)))
                mem_w32(blk(0x04), 2);
            else
                ai_set_mode(0);  // think
            return;
        }
        if (so != 20) {
            ai_set_mode(0);
            return;
        }
        if (mem_s32(0x8015DA34) < g_ai_opp->anim_frames_left)
            mem_w32(blk(0x04), 1);
        else
            mem_w32(blk(0x04), 2);
        return;
    }
    case 1: {
        s32 so = mem_s32(blk(0x48));
        if (so == 16) {
            mem_w32(blk(0x04), 2);
            return;
        }
        if (so != 20) {
            ai_set_mode(0);  // think
            return;
        }
        u16 b = mem_u16(0x80153C50 + 2u * (u32)mem_s32(0x8015DA30));  // the side's d-pad
        f32 d;
        // ai_update's copies of the CPU's and the opponent's point_120.
        if (b == 512 || b == 256)
            d = absf(mem_f32(0x8016C198) - mem_f32(0x80175B48));
        else if (b == 1024 || b == 2048)
            d = absf(mem_f32(0x8016C190) - mem_f32(0x80175B40));
        else
            // ? the compare below then reads f0 as the caller left it.
            VP_UNPORTED("distance from an unset register (f0), side d-pad not one of the four");
        if (50.0 < (f64)d) {
            ai_set_mode(0);
            return;
        }
        if (mem_s32(0x8015DA34) < g_ai_opp->anim_frames_left)
            return;
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 2: {
        s32 so = mem_s32(blk(0x48));
        if (so != 16 && so != 20) {
            ai_set_mode(0);  // think
            return;
        }
        u16 b = mem_u16(0x80153C50 + 2u * (u32)mem_s32(0x8015DA30));
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        mem_w16(blk(0x0C), b | 4);  // held: with C-down
        return;
    }
    case 3: {
        s32 sit = mem_s32(blk(0x24));  // its own situation
        if (sit == 4)
            ai_set_mode(132);
        else if (sit == 2)
            mem_w16(blk(0x0E), 0x8000);  // pressed: A
        else if (sit != 27)
            ai_set_mode(0);  // think
        return;
    }
    default:
        return;
    }
}

// N64 0x8011C64C: AI mode 101, a run at a runner. Step 0: a ring side to run to (ai_side_target, its
// side and walk frames into the globals 0x8015DA38 / 0x8015DA3C), the wait from ai_run_time into the
// mode timer; no side: think. Step 1, while the opponent runs (situation 3): counts the timer down,
// then holds C-down with the side's d-pad. Step 2: running (2) A at a runner, else C-buttons 0xF00; a
// rebound (4) mode 132; 27 waits; anything else thinks.
// No Mercy: ai_mode_90_run_to (0x801088EC). ai_side_target writes into the globals 0x8015DA38 /
// 0x8015DA3C (No Mercy a stack array); step 0 stores no pending d-pad, step 1 holds the side's d-pad
// (0x80153C50 by the side global) | C-down straight into the held buttons (No Mercy the pending word
// | 4); step 2 waits on situation 27 (No Mercy 26); a rebound sets mode 132 (No Mercy KeepRunning);
// ai_set_mode is inlined.
void ai_mode_101_run_to() {
    switch (mem_s32(blk(0x04))) {  // the step
    case 0: {
        // The original passes the address of the globals; ai_side_target writes them only on success.
        s32 out[2] = {mem_s32(0x8015DA38), mem_s32(0x8015DA3C)};
        if ((s8)ai_side_target(out)) {
            mem_w32(0x8015DA38, (u32)out[0]);  // the ring side
            mem_w32(0x8015DA3C, (u32)out[1]);  // the frames to walk there
            s32 t = ai_run_time(mem_s32(0x8015DA3C));
            mem_w32(blk(0x18), (u32)t);  // the mode timer
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        ai_set_mode(0);  // think (inlined in the asm)
        return;
    }
    case 1: {
        if (mem_s32(blk(0x48)) != 3) {  // the opponent's situation: running
            ai_set_mode(0);  // think (inlined in the asm)
            return;
        }
        s32 t = mem_s32(blk(0x18));
        if (t > 0) {
            mem_w32(blk(0x18), (u32)(t - 1));
            return;
        }
        u16 d = mem_u16(0x80153C50 + 2u * (u32)mem_s32(0x8015DA38));  // the side's d-pad
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        mem_w16(blk(0x0C), (u16)(d | 4));  // hold it with C-down
        return;
    }
    case 2: {
        s32 sit = mem_s32(blk(0x24));  // the CPU's situation
        if (sit == 4) {
            ai_set_mode(132);  // No Mercy's KeepRunning by the pairing (inlined in the asm)
        } else if (sit == 27) {
            return;
        } else if (sit != 2) {
            ai_set_mode(0);  // think (inlined in the asm)
        } else {
            mem_w16(blk(0x0E), mem_s32(blk(0x48)) == 3 ? 0x8000 : 0xF00);  // press A / the C-buttons
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x8011D2D0: AI mode 106, against a runner. Step 0: the opponent running (state 3) within 250
// (perceived): strike (mode 6) at 30%, else a chance by the trait table (0x80153370 by the byte at
// 0x80175140) + twice the perceived spirit to wait (step 1), failing it mode 54; in a running weapon
// strike (state 8) a chance by the trait to wait; any other state thinks. Step 1: still running waits;
// in state 8 holds R (0x10) once the anim player's byte +8 is at most one frame ahead; else thinks.
// No Mercy: ai_mode_95_vs_runner_reply (0x801090D4). States 3 / 8 and modes 6 / 54 come from this
// game's asm; the trait byte is 0x80175140 and its table 0x80153370 (No Mercy 0x8016B590 /
// 0x80145F08); the spirit is AI block +0x3E; ai_set_mode is inlined. Otherwise no difference found.
void ai_mode_106_vs_runner_reply() {
    s32 step = mem_s32(blk(0x04));
    if (step == 0) {
        s32 st = g_ai_opp->state;
        if (st == 3) {  // running
            if (!((f64)mem_f32(blk(0x60)) < 250.0))  // the perceived distance
                return;
            if (chance_check(300)) {
                ai_set_mode(6);  // strike (inlined in the asm)
                return;
            }
            f64 sp = (f64)mem_s16(blk(0x3E));  // the perceived spirit
            s32 t = mem_s8(0x80175140);         // the trait index (No Mercy's 0x8016B590)
            if (!chance_check(mem_s16(0x80153370 + 2u * (u32)t) + (s32)(sp + sp))) {
                ai_set_mode(54);  // No Mercy's RunAtOpponent by the pairing (inlined in the asm)
                return;
            }
        } else if (st == 8) {  // a running weapon strike
            s32 t = mem_s8(0x80175140);
            if (!chance_check(mem_s16(0x80153370 + 2u * (u32)t)))
                return;
        } else {
            ai_set_mode(0);  // think (inlined in the asm)
            return;
        }
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    if (step != 1)
        return;
    const Wrestler *o = g_ai_opp;
    s32 st = o->state;
    if (st == 3)
        return;
    if (st != 8) {
        ai_set_mode(0);  // think (inlined in the asm)
        return;
    }
    if ((s32)o->anim_player[8] - o->anim_frame - 1 <= 0)  // No Mercy's AP_HIT_FROM
        mem_w16(blk(0x0C), 0x10);  // hold R
}

// N64 0x8011D4E4: AI modes 107-110 at a downed opponent (situation 15). Step 0: C-left (held 2) when
// 107 / 109 and the opponent's flags8a 0x01 is set, or 108 / 110 and it is clear (step 1); otherwise
// step 3. Steps 1-2 wait for the C-left (58, then 52 / 58, standing 1). Step 3: not flagged
// flags5c 0x200, think; 0x400 too, step 4; else mode 23 with this mode as its return mode. Step 4, the
// opponent flagged 0x600: 16 frames of d-pad force A; by the angle between AI block +0x70 and its
// facing: 107 / 110 A within 739, a run (C-down, step 6) from 1764, else the d-pad opposite its
// facing; 108 / 109 A from 1309, a run under 284, else the d-pad of its facing. Step 5 waits on 62;
// step 6 holds C-down while standing or walking, on 47 step 7; step 7 back to step 4 standing.
// No Mercy: ai_mode_96_approach_downed_opponent_by_angle (0x80109244). The same shape and thresholds;
// the situations differ (58 / 52 / 62 / 47 for No Mercy's 53 / 47 / 57 / 42), the place flags are
// flags5c 0x200 / 0x400 (No Mercy flags80 0x08 / 0x10), step 4 reads them as one 32-bit word from +0x5C
// with flags88, the set-up mode is 23 (No Mercy PickUpDownedOpponent), the d-pad table is 0x80153C90;
// the shared steps are written out (No Mercy's ai_ground_* helpers) and ai_set_mode is inlined.
void ai_mode_107_approach_downed_opponent_by_angle() {
    switch (mem_s32(blk(0x04))) {  // the step (jump table 0x80156A50, 0-7)
    case 0: {
        mem_w32(blk(0x18), 0);  // the mode timer
        mem_w16(blk(0x8E), 0);  // the return mode
        if (mem_s32(blk(0x48)) != 15) {  // the opponent's situation: downed
            ai_set_mode(0);  // think (inlined in the asm)
            return;
        }
        s32 mode = mem_s32(blk(0x00));
        bool hit = false;
        if (mode == 107 || mode == 109)
            hit = (g_ai_opp->flags8a & 1) != 0;
        else if (mode == 108 || mode == 110)
            hit = (g_ai_opp->flags8a & 1) == 0;
        if (hit) {
            mem_w16(blk(0x0C), 2);  // hold C-left
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        } else {
            mem_w32(blk(0x04), 3);
        }
        return;
    }
    case 1:
        if (mem_s32(blk(0x24)) != 58) {  // the CPU's situation
            ai_set_mode(0);  // think (inlined in the asm)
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
            ai_set_mode(0);  // think (inlined in the asm)
        return;
    }
    case 3: {
        u16 f = g_ai_opp->flags5c;
        if (!(f & 0x200)) {
            ai_set_mode(0);  // think (inlined in the asm)
            return;
        }
        if (f & 0x400) {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        s32 mode = mem_s32(blk(0x00));
        mem_w16(blk(0x8E), (u16)mode);  // come back to this mode
        ai_set_mode(23);  // No Mercy's PickUpDownedOpponent by the pairing (inlined in the asm)
        return;
    }
    case 4: {
        const Wrestler *o = g_ai_opp;
        // The asm reads +0x5C as one 32-bit word (flags5c and flags88).
        if ((((u32)o->flags5c << 16 | o->flags88) & 0x06000000u) != 0x06000000u) {
            ai_set_mode(0);  // think (inlined in the asm)
            return;
        }
        if (g_ai_self->dpad_held != 0) {
            s32 t = mem_s32(blk(0x18)) + 1;
            mem_w32(blk(0x18), (u32)t);
            if (t >= 16) {
                mem_w16(blk(0x0C), 0x8000);  // hold A
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
                return;
            }
        }
        s32 a = abs_i(func_8013F67C(mem_s32(blk(0x70)), g_ai_opp->facing));  // angle_diff
        s32 mode = mem_s32(blk(0x00));
        if (mode == 107 || mode == 110) {
            if (a < 739) {
                mem_w16(blk(0x0C), 0x8000);
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            } else if (a >= 1764) {
                mem_w16(blk(0x0C), 4);  // C-down: run
                mem_w32(blk(0x04), 6);
            } else {
                s32 d = angle_dir8(g_ai_opp->facing) ^ 4;
                mem_w16(blk(0x0C), mem_u16(0x80153C90 + 2u * (u32)(u16)d));  // the direction's d-pad
            }
        } else if (mode == 108 || mode == 109) {
            if (a >= 1309) {
                mem_w16(blk(0x0C), 0x8000);
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            } else if (a < 284) {
                mem_w16(blk(0x0C), 4);
                mem_w32(blk(0x04), 6);
            } else {
                s32 d = angle_dir8(g_ai_opp->facing);
                mem_w16(blk(0x0C), mem_u16(0x80153C90 + 2u * (u32)(u16)d));
            }
        }
        return;
    }
    case 5:
        if (mem_s32(blk(0x24)) != 62)
            ai_set_mode(0);  // think (inlined in the asm)
        return;
    case 6: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 1 || sit == 2)
            mem_w16(blk(0x0C), 4);  // keep C-down
        else if (sit == 47)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(0);  // think (inlined in the asm)
        return;
    }
    case 7: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 2 || sit == 47)
            return;
        if (sit == 1)
            mem_w32(blk(0x04), 4);
        else
            ai_set_mode(0);  // think (inlined in the asm)
        return;
    }
    default:
        return;
    }
}

// N64 0x8011DBB0: AI mode 112, heads toward an area by its ring zone's d-pad with C-up. Step 0: the
// zone's d-pad as the pending word. Step 1, standing: gives up (think) at an opponent in situation 26 /
// 27 or with flags5c 0x60 within 200 (perceived); beyond z 558 turns along the barrier (quadrant 0-1:
// 0x100, 2-3: 0x200); presses C-up and holds the pending d-pad. Situation 55 goes to step 2, others
// think. Step 2 waits on 55; standing, without flags_ef 0x01, a chance by the attrs' +6 (table
// 0x80153378) goes back to step 1; else think.
// No Mercy: ai_mode_101_go_to_area (0x801097A8). No rule 0x2000 check; the press is C-up (8, No Mercy
// C-left 2); the gives-up situations are 26 / 27 (No Mercy 25 / 26) with flags5c 0x60 (No Mercy
// location 4); the z limit is 558 (No Mercy 560); the arrival situation is 55 (No Mercy 50); the
// tables are 0x80153C50 / 0x80153378 (No Mercy 0x8014D218 / 0x80145F10); ai_set_mode is inlined.
void ai_mode_112_go_to_area() {
    switch (mem_s32(blk(0x04))) {
    case 0:
        mem_w32(blk(0x04), 1);  // step + 1
        mem_w16(blk(0x10), mem_u16(0x80153C50 + 2u * (u32)(s32)mem_s16(blk(0x42))));  // the zone's d-pad
        return;
    case 1: {
        s32 sit = mem_s32(blk(0x24));  // the CPU's situation
        if (sit != 1) {
            if (sit == 55)
                mem_w32(blk(0x04), 2);
            else
                ai_set_mode(0);  // think (inlined in the asm)
            return;
        }
        if ((u32)(mem_s32(blk(0x48)) - 26) < 2u) {  // the opponent's situation 26 or 27
            ai_set_mode(0);  // think (inlined in the asm)
            return;
        }
        if ((g_ai_opp->flags5c & 0x60) && (f64)mem_f32(blk(0x60)) < 200.0) {  // the perceived distance
            ai_set_mode(0);  // think (inlined in the asm)
            return;
        }
        if (558.0 < (f64)mem_f32(0x8016C198)) {  // the CPU's point z (copy of point_120)
            s32 q = mem_s16(blk(0x40));  // the CPU's quadrant
            if (q >= 0) {
                if (q < 2)
                    mem_w16(blk(0x10), 256);
                else if (q < 4)
                    mem_w16(blk(0x10), 512);
            }
        }
        u16 pend = mem_u16(blk(0x10));
        mem_w16(blk(0x0E), 8);     // press C-up
        mem_w16(blk(0x0C), pend);  // hold the pending d-pad
        return;
    }
    case 2: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 55)
            return;
        if (sit == 1) {
            const Wrestler *s = g_ai_self;
            if (s->flags_ef & 1) {
                ai_set_mode(0);  // think (inlined in the asm)
                return;
            }
            if (chance_check(mem_s16(0x80153378 + 2u * (u32)(s32)mem_s8(s->attrs + 6)))) {
                mem_w32(blk(0x04), (u32)sit);  // back to step 1 (the situation's value)
                return;
            }
        }
        ai_set_mode(0);  // think (inlined in the asm)
        return;
    }
    default:
        return;
    }
}

// N64 0x8011DDF4: AI mode 113, the lock-up (situation 13): pushes toward its zone's d-pad until the
// CPU holds it (step 2); while the opponent holds the same, sidesteps by which side of it the CPU is
// on. Step 2: in the lock-up presses C-down and holds the zone's d-pad; 29 waits; else think.
// No Mercy: ai_mode_102_lockup_direction (0x80109980). Step 2 presses C-down (4) always (No Mercy C-up
// or C-right by g_match_type 0x10000) and waits on 29 (No Mercy 28); the zone table is 0x80153C50
// (No Mercy 0x8014D218); ai_set_mode is inlined.
void ai_mode_113_lockup_direction() {
    switch (mem_s32(blk(0x04))) {
    case 0:
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        mem_w16(blk(0x10), mem_u16(0x80153C50 + 2u * (u32)(s32)mem_s16(blk(0x42))));
        return;
    case 1: {
        if (mem_s32(blk(0x24)) != 13) {  // the CPU's situation: the lock-up
            ai_set_mode(0);  // think (inlined in the asm)
            return;
        }
        u16 pending = mem_u16(blk(0x10));
        if (g_ai_self->dpad_held & (s32)pending) {
            mem_w32(blk(0x04), 2);
            return;
        }
        if (!(g_ai_opp->dpad_held & (s32)pending)) {
            mem_w16(blk(0x0C), pending);
            return;
        }
        s32 zone = mem_s16(blk(0x42));
        if (zone == 0 || zone == 2) {
            u16 t = mem_u16(0x80153C50 + 2u * (u32)(s32)mem_s16(blk(0x42)));
            // the opponent's and the CPU's point x (copies of point_120)
            mem_w16(blk(0x10), (u16)(t | (mem_f32(0x80175B40) < mem_f32(0x8016C190) ? 0x100 : 0x200)));
        } else if (zone == 1 || zone == 3) {
            u16 t = mem_u16(0x80153C50 + 2u * (u32)(s32)mem_s16(blk(0x42)));
            mem_w16(blk(0x10), (u16)(t | (mem_f32(0x80175B48) < mem_f32(0x8016C198) ? 0x800 : 0x400)));
        }
        return;
    }
    case 2: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 13) {
            u16 t = mem_u16(0x80153C50 + 2u * (u32)(s32)mem_s16(blk(0x42)));
            mem_w16(blk(0x0E), 4);  // press C-down
            mem_w16(blk(0x0C), t);  // hold the zone's d-pad
        } else if (sit != 29) {
            ai_set_mode(0);  // think (inlined in the asm)
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x8011E044: AI mode 114, in the lock-up (13) walks toward the middle: step 0 the d-pad of the
// direction from the CPU's point to the ring centre; step 1 holds it, sidestepping (the zone's table at
// 0x80153C58 | a side) while the opponent holds the d-pad, until the CPU holds one (step 2); step 2
// walks along its axis until within 230 of the middle; step 3 C-down and the zone's d-pad, 29 waits.
// No Mercy: ai_mode_103_walk_around (0x80109BCC). No arena check (No Mercy ring arenas only); the
// direction to the middle is dir8_to(the CPU's point, a zero point) (No Mercy angle_dir8 of its angle +
// 2048); the side tables are 0x80153C90 / 0x80153C58 (No Mercy dir8_buttons / 0x8014D220); step 3
// presses C-down (No Mercy C-up) and waits on 29 (No Mercy 28); ai_set_mode is inlined.
void ai_mode_114_walk_around() {
    switch (mem_s32(blk(0x04))) {
    case 0: {
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};  // the CPU's point copy
        // ? the original's stack point has x and z zeroed and y left unset; dir8_to reads x and z only.
        Vec3 mid = {0.0f, 0.0f, 0.0f};
        s32 d = func_8013F5B0(&sp, &mid);  // dir8_to
        mem_w16(blk(0x10), mem_u16(0x80153C90 + 2u * (u32)d));  // the direction's d-pad
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 1: {
        if (mem_s32(blk(0x24)) != 13) {
            ai_set_mode(0);  // think (inlined in the asm)
            return;
        }
        if (g_ai_self->dpad_held != 0) {
            mem_w32(blk(0x04), 2);
            return;
        }
        if (g_ai_opp->dpad_held != 0) {
            s32 zone = mem_s16(blk(0x42));
            if (zone == 0 || zone == 2) {
                u16 t = mem_u16(0x80153C58 + 2u * (u32)(s32)mem_s16(blk(0x42)));
                mem_w16(blk(0x10), (u16)(t | (mem_f32(0x80175B40) < mem_f32(0x8016C190) ? 0x100 : 0x200)));
            } else if (zone == 1 || zone == 3) {
                u16 t = mem_u16(0x80153C58 + 2u * (u32)(s32)mem_s16(blk(0x42)));
                mem_w16(blk(0x10), (u16)(t | (mem_f32(0x80175B48) < mem_f32(0x8016C198) ? 0x800 : 0x400)));
            }
        }
        mem_w16(blk(0x0C), mem_u16(blk(0x10)));
        return;
    }
    case 2: {
        if (mem_s32(blk(0x24)) != 13) {
            ai_set_mode(0);  // think (inlined in the asm)
            return;
        }
        s32 zone = mem_s16(blk(0x42));
        if (zone == 0 || zone == 2) {
            f64 x = (f64)mem_f32(0x8016C190);
            if (230.0 < x)
                mem_w16(blk(0x0C), 512);
            else if (x < -230.0)
                mem_w16(blk(0x0C), 256);
            else
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        } else if (zone == 1 || zone == 3) {
            f64 z = (f64)mem_f32(0x8016C198);
            if (230.0 < z)
                mem_w16(blk(0x0C), 1024);
            else if (z < -230.0)
                mem_w16(blk(0x0C), 2048);
            else
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        }
        return;
    }
    case 3: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 13) {
            u16 t = mem_u16(0x80153C58 + 2u * (u32)(s32)mem_s16(blk(0x42)));
            mem_w16(blk(0x0E), 4);  // press C-down
            mem_w16(blk(0x0C), t);
        } else if (sit != 29) {
            ai_set_mode(0);  // think (inlined in the asm)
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
        s32 z = mem_s16(blk(0x42));  // the CPU's ring zone
        if (z == 0 || z == 2)
            mem_w16(blk(0x10), chance_check(500) ? 256 : 512);
        else if (z == 1 || z == 3)
            mem_w16(blk(0x10), chance_check(500) ? 2048 : 1024);
        s32 r = rand_pool_next();
        u16 pend = mem_u16(blk(0x10));
        s32 st = mem_s32(blk(0x04));
        mem_w32(blk(0x18), (u32)(r & 0xC));  // the mode timer
        mem_w16(blk(0x0C), pend);
        mem_w32(blk(0x04), (u32)(st + 1));
        return;
    }
    if (step != 1)
        return;
    if (mem_s32(blk(0x24)) == 1) {  // standing
        s32 t = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)t);
        if (t > 0) {
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));
            return;
        }
    }
    ai_set_mode(0);  // think (inlined in the asm)
}

// N64 0x8011EBA4: AI modes 118-122, a run with a move at its end. Step 0: the move: 122 A with reach
// 160, the others the entry for the mode in 0x8015339C (s16 mode, s16 list index, u16 buttons; the
// reach the f32 at the list block (+0x94) + 8 x index); the reach goes to the global 0x8015DA44. 118 /
// 119 hold C-down (step 3); 120-122 hold C-down with the side toward the opponent (0x80153C58 by
// dir8_to / 2; step 1), or step 3 when already running (state 3). Step 1 waits for the run (2 stays, 4
// step 2, else think); step 2 for its start (2: step 3, 4 stays, else think). Step 3 running (2): at
// run step 2 within 170 a skill roll against a striking or grappling opponent (8 / 11) holds L (0x20),
// else within the reach + 100 the prepared buttons; a rebound (4) mode 132; 5 / 8 / 11 wait; others
// think.
// No Mercy: ai_mode_105_running (0x8010A1D0). The reach is the global 0x8015DA44 (No Mercy AI block
// AI_REACH) and is not zeroed first, so a mode missing from the table keeps the last reach and leaves
// the pending word as it was; the table is 0x8015339C and the side table 0x80153C58 (No Mercy
// 0x80145F20 / 0x8014D220); ai_set_mode is inlined. Otherwise no difference found beyond the numbers.
void ai_mode_118_running() {
    switch (mem_s32(blk(0x04))) {
    case 0: {
        s32 mode = mem_s32(blk(0x00));
        if (mode == 122) {
            mem_w16(blk(0x10), 0x8000);  // A
            mem_wf32(0x8015DA44, 160.0f);  // the move's reach (No Mercy's AI_REACH)
        } else {
            for (s32 i = 0; i < 4; i++) {
                u32 e = 0x8015339C + 6u * (u32)i;
                if (mem_s16(e) == mode) {
                    u32 lists = mem_u32(blk(0x94));  // the slot's list block
                    f32 reach = mem_f32(lists + 8u * (u32)(s32)mem_s16(e + 2));
                    mem_w16(blk(0x10), mem_u16(e + 4));
                    mem_wf32(0x8015DA44, reach);
                    break;
                }
            }
        }
        mode = mem_s32(blk(0x00));
        if (mode < 118)
            return;
        if (mode < 120) {
            mem_w16(blk(0x0C), 4);  // C-down
            mem_w32(blk(0x04), 3);
            return;
        }
        if (mode >= 123)
            return;
        if (g_ai_self->state == 3) {  // already running
            mem_w32(blk(0x04), 3);
            return;
        }
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};  // the CPU's point copy
        Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};  // the opponent's
        s32 side = func_8013F5B0(&sp, &op) / 2;  // dir8_to
        mem_w16(blk(0x0C), (u16)(mem_u16(0x80153C58 + 2u * (u32)side) | 4));
        mem_w32(blk(0x04), 1);
        return;
    }
    case 1: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 2)
            return;
        if (sit == 4)
            mem_w32(blk(0x04), 2);
        else
            ai_set_mode(0);  // think (inlined in the asm)
        return;
    }
    case 2: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 2)
            mem_w32(blk(0x04), 3);
        else if (sit != 4)
            ai_set_mode(0);  // think (inlined in the asm)
        return;
    }
    case 3:
        switch (mem_s32(blk(0x24))) {  // jump table 0x80156AA8 on situation - 2
        case 2: {
            if (g_ai_self->state_step != 2)
                return;
            if ((f64)mem_f32(blk(0x60)) < 170.0 && chance_check(mem_s32(blk(0x20)))) {  // perceived distance, skill
                s32 so = mem_s32(blk(0x48));
                if (so == 8 || so == 11) {
                    mem_w16(blk(0x0C), 32);  // L
                    return;
                }
            }
            if ((f64)mem_f32(blk(0x68)) < (f64)mem_f32(0x8015DA44) + 100.0)  // the distance, the reach
                mem_w16(blk(0x0C), mem_u16(blk(0x10)));
            return;
        }
        case 4:
            ai_set_mode(132);  // No Mercy's KeepRunning by the pairing (inlined in the asm)
            return;
        case 5: case 8: case 11:
            return;
        default:
            ai_set_mode(0);  // think (inlined in the asm)
            return;
        }
    default:
        return;
    }
}

// N64 0x8011EEE4: AI mode 123, before a move at a downed opponent (the return mode, AI block +0x8E):
// whether to drag it to the middle first. Not in the ring (where 0x01): the return mode. Yes for mode 8
// at a tag side; for a move (table 0x801533B4) whose moveset flags have 0x200 at a tag side or with
// the opponent beyond 60 of the middle; no within 60 of the middle or nearer it than the CPU; yes for
// mode 92 with the slot's move 3322; else (rule 2, level 2+, the opponent down 31+) a chance by the
// move. Drags by C-left with the d-pad from the opponent toward the middle (situation 62) till it is
// within 60 of it; 52 / 62 wait, anything else goes to the return mode.
// No Mercy: ai_mode_110_c_left_turn (0x8010A474). The distances are func_8013F880 to the zero point at
// the globals 0x8015DA48 (x) / 0x8015DA50 (z) (No Mercy vec2_len), zeroed at steps 0 and 1 only; the
// direction is dir8_to(the opponent's point, that point) into 0x80153C90 (No Mercy angle_dir8 of its
// angle + 2048); the move table has 8 entries at 0x801533B4 (No Mercy 12 at 0x80145F38) and the
// moveset records are 32 bytes from +0x90 with the flags at +0x1C (No Mercy 36, +0x88, +0x20); the
// special case is mode 92 with move 3322 through 0x80090888 + 1096 x slot / 0x8016D0B0 (No Mercy 2843,
// 0x8008FA70 + 472 / 0x8015A700); the step-0 drag is not pressed here but in step 1 (as No Mercy); the
// situations are 62 / 52 (No Mercy 57 / 47); the odds globals are 0x801758D0 / 0x80175130 /
// 0x80174EF0 / 0x8016D0A4 (No Mercy 0x8016B718 / 0x8016B580 / 0x80162A78 / 0x8015A6F4); ai_set_mode
// is inlined.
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
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};  // the CPU's point copy
        Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};  // the opponent's
        f32 own = func_8013F880(&sp, &mid, nullptr);
        f32 opp = func_8013F880(&op, &mid, nullptr);
        if (mem_s16(blk(0x8E)) == 8 && ai_tag_side_check()) {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        for (s32 i = 0; i < 8; i++) {
            u32 e = 0x801533B4 + 4u * (u32)i;  // (s16 move, s16 mode)
            if (mem_s16(blk(0x8E)) != mem_s16(e + 2))
                continue;
            s32 m = mem_s16(e);
            if (mem_u32(mem_u32(blk(0x90)) + 32u * (u32)m + 0x1C) & 0x200) {  // the move's flags
                if (ai_tag_side_check()) {
                    mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
                    return;
                }
                if (60.0 < (f64)opp) {
                    mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
                    return;
                }
            }
            break;
        }
        if ((f64)opp < 60.0 || opp < own) {
            ai_set_mode(mem_s16(blk(0x8E)));  // the return mode (inlined in the asm)
            return;
        }
        if (mem_s16(blk(0x8E)) == 92) {
            s32 slot = g_ai_self->slot;
            s16 anim = mem_s16(0x80090888 + (u32)(1096 * slot));  // the slot's move table entry
            if (mem_s16(0x8016D0B0 + 2u * (u32)(s32)anim) == 3322) {
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
                return;
            }
        }
        if (!(mem_u16(blk(0x8A)) & 1) || !(g_match_rules & 2) || mem_s32(blk(0x1C)) < 2) {  // the CPU level
            ai_set_mode(mem_s16(blk(0x8E)));  // the return mode (inlined in the asm)
            return;
        }
        s32 odds = 0;
        if (mem_s16(blk(0x50)) >= 31) {  // the opponent's down time
            s32 ret = mem_s16(blk(0x8E));
            if (ret == 8) {
                odds = mem_s8(0x801758D0 + (u32)(s32)g_ai_self->slot) ? 300 : 150;
            } else {
                for (s32 i = 0; i < 8; i++) {
                    u32 e = 0x801533B4 + 4u * (u32)i;
                    if (ret != mem_s16(e + 2))
                        continue;
                    s32 m = mem_s16(e);
                    if (mem_u32(mem_u32(blk(0x90)) + 32u * (u32)m + 0x1C) & 0x1E00) {
                        s32 slot = g_ai_self->slot;
                        if (mem_s8(0x801758D0 + (u32)slot))
                            odds = mem_s32(0x80175130 + 4u * (u32)slot) == m ? 1000 : 150;  // the slot's plan move
                        else
                            odds = (mem_s8(0x80174EF0) == 1 || mem_s8(0x8016D0A4) == 1) ? 200 : 50;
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
        mem_w16(blk(0x0C), 2);  // hold C-left
        Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
        Vec3 mid = {mem_f32(0x8015DA48), mem_f32(0x8015DA4C), mem_f32(0x8015DA50)};
        s32 d = func_8013F5B0(&op, &mid);  // dir8_to: from the opponent toward the middle
        mem_w16(blk(0x0C), (u16)(mem_u16(blk(0x0C)) | mem_u16(0x80153C90 + 2u * (u32)d)));
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 2: {
        if (mem_s32(blk(0x24)) != 62) {
            ai_set_mode(mem_s16(blk(0x8E)));  // the return mode (inlined in the asm)
            return;
        }
        // The zero point is not rewritten here: the globals as they are.
        Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};
        Vec3 mid = {mem_f32(0x8015DA48), mem_f32(0x8015DA4C), mem_f32(0x8015DA50)};
        if ((f64)func_8013F880(&op, &mid, nullptr) < 60.0) {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        mem_w16(blk(0x0C), 2);
        s32 d = func_8013F5B0(&op, &mid);
        mem_w16(blk(0x0C), (u16)(mem_u16(blk(0x0C)) | mem_u16(0x80153C90 + 2u * (u32)d)));
        return;
    }
    case 3: {
        s32 sit = mem_s32(blk(0x24));
        if (sit != 52 && sit != 62)
            ai_set_mode(mem_s16(blk(0x8E)));  // the return mode (inlined in the asm)
        return;
    }
    default:
        return;
    }
}

// N64 0x8011F78C: AI mode 127, an L sidestep at a runner. Step 0 picks the ring side away from the
// opponent (the CPU's direction to it / 2, xor 2), notes that side's d-pad (0x80153C50) at 0x8015DA58,
// and with mode flag 0x40 and that side nearer than 200, 70% of the time makes it the pending d-pad
// (else none). Step 1, standing (situation 1): once the runner has turned in (facing apart by 1025 or
// more) within 260, holds L, with the side's d-pad by attrs +0x30 bits 0x100000 / 0x400000 (50%);
// while the opponent is in situation 2 / 3 it holds the pending d-pad (when not already held).
// Steps 2 / 3 wait out the dodge (situations 63, then 52 / 63) and end in mode 18.
// No Mercy: ai_mode_114_l_vs_runner (0x8010AC3C). The side distance is inlined (230 -/+ the CPU
// point copy's z / x; No Mercy calls ai_side_distance) and a side out of 0-3 would leave it unset; the
// side's d-pad is kept in the global 0x8015DA58 (u16; No Mercy AI block +0x9C, s32) from the table
// 0x80153C50; the trait word is attrs +0x30 (No Mercy +0x34); the dodge situations are 63 and 52
// (No Mercy 58 and 47); it ends in mode 18 (No Mercy 15); ai_set_mode is inlined.
void ai_mode_127_l_vs_runner() {
    const Wrestler *s = g_ai_self;
    switch (mem_s32(blk(0x04))) {  // the step
    case 0: {
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};  // the CPU's point copy
        Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};  // the opponent's
        s32 side = (func_8013F5B0(&sp, &op) / 2) ^ 2;  // dir8_to: the side away from the opponent
        f32 d;
        switch (side) {
        case 0: d = (f32)(230.0 - (f64)mem_f32(0x8016C198)); break;
        case 1: d = (f32)(230.0 - (f64)mem_f32(0x8016C190)); break;
        case 2: d = (f32)((f64)mem_f32(0x8016C198) + 230.0); break;
        case 3: d = (f32)((f64)mem_f32(0x8016C190) + 230.0); break;
        default:
            // ? the asm leaves f20 (the distance) holding the caller's value; dir8_to returns 0-7,
            // so the side is always 0-3 and this is not reached.
            VP_UNPORTED("side out of 0-3: the distance is the caller's f20");
        }
        mem_w16(0x8015DA58, mem_u16(0x80153C50 + 2u * (u32)side));  // the side's d-pad
        if ((mem_u8(blk(0x88)) & 0x40) && (f64)d < 200.0 && chance_check(700))  // mode flags
            mem_w16(blk(0x10), mem_u16(0x8015DA58));  // pending: step to that side
        else
            mem_w16(blk(0x10), 0);
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 1:
        if (mem_s32(blk(0x24)) != 1) {  // the CPU's situation: not standing
            ai_set_mode(0);  // think (inlined)
            return;
        }
        if (abs_i(func_8013F67C(s->facing, g_ai_opp->facing)) >= 1025 &&
            (f64)mem_f32(blk(0x60)) < 260.0) {  // perceived distance
            mem_w16(blk(0x0C), 0x20);  // hold L
            if (mem_u32(s->attrs + 0x30) & 0x100000)
                mem_w16(blk(0x0C), mem_u16(0x8015DA58) | 0x20);
            if ((mem_u32(s->attrs + 0x30) & 0x400000) && chance_check(500))
                mem_w16(blk(0x0C), mem_u16(blk(0x0C)) | mem_u16(0x8015DA58));
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        if ((u32)(mem_s32(blk(0x48)) - 2) < 2) {  // the opponent's situation 2 or 3
            u16 pending = mem_u16(blk(0x10));
            if (!((u32)pending & (u32)s->dpad_held))
                mem_w16(blk(0x0C), pending);  // hold the pending d-pad
            return;
        }
        ai_set_mode(0);  // think (inlined)
        return;
    case 2:
        if (mem_s32(blk(0x24)) == 63)
            mem_w32(blk(0x04), 3);
        else
            ai_set_mode(0);  // think (inlined)
        return;
    case 3: {
        s32 sit = mem_s32(blk(0x24));
        if (sit != 52 && sit != 63)
            ai_set_mode(18);  // No Mercy's PartnerDecision by the counterpart (inlined)
        return;
    }
    default:
        return;
    }
}

// N64 0x8011FC98: AI mode 129, C-down off two ropes (steps 0-3 alternate running, situation 4, and
// rebounding, situation 2), then on the third run B (pressed and held) once nearer than the body
// distance, a finisher check after the strike (situation 10), and mode 132 if it is still running.
// No Mercy: ai_mode_116_run_ropes (0x8010B004). The hold situations in steps 0 / 2 are 47 / 60 / 2
// (No Mercy 42 / 55 / 2); step 5 waits on 10 / 52 (No Mercy 10 / 47); the run-on mode is 132; the
// distance and body distance are AI block +0x68 / +0x84; ai_set_mode is inlined. The situation is
// read after the step dispatch (No Mercy reads it first; same value).
void ai_mode_129_run_ropes() {
    switch (mem_u32(blk(0x04))) {  // the step (compared unsigned: a negative step does nothing)
    case 0:
    case 2: {
        s32 sit = mem_s32(blk(0x24));  // the CPU's situation
        if (sit == 4)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else if (sit == 2 || sit == 47 || sit == 60)
            mem_w16(blk(0x0C), 4);  // hold C-down
        else
            ai_set_mode(0);  // think (inlined)
        return;
    }
    case 1:
    case 3: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 2) {
            mem_w16(blk(0x0C), 4);  // hold C-down
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        } else if (sit != 4) {
            ai_set_mode(0);  // think (inlined)
        }
        return;
    }
    case 4: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 4) {
            ai_set_mode(132);  // No Mercy's KeepRunning by the counterpart (inlined)
        } else if (sit == 10) {
            mem_w32(blk(0x04), 5);
        } else if (sit != 2) {
            ai_set_mode(0);  // think (inlined)
        } else if (mem_f32(blk(0x68)) < mem_f32(blk(0x84))) {  // distance < body distance (c.lt.s)
            mem_w16(blk(0x0E), 0x4000);  // press B
            mem_w16(blk(0x0C), 0x4000);  // hold B
        }
        return;
    }
    case 5: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 10 || sit == 52)
            return;
        if (sit != 1 || !ai_finisher_check())
            ai_set_mode(0);  // think (inlined)
        return;
    }
    default:
        return;
    }
}

// N64 0x8011FEDC: AI mode 130, the lock-up (situation 13): presses and holds the pending buttons until
// the whip (29); then, the opponent thrown (21, 24), a timed run: its quarter's corner distance
// (AI block +0x74) x 0.2945 less the CPU's walk to that side and back plus 18, then C-down with the
// side's d-pad, off the ropes (4, 2, 4), and on the rebound (state step 2) L near a downed opponent
// (185, skill chance, situation 8 / 11), A at an opponent without flags5c 0x03, else by skill a
// roll of R (20%) / L (40%), otherwise mode 132.
// No Mercy: ai_mode_117_lockup_react (0x8010B1C4). The whip situation is 29 (No Mercy 28); the thrown
// situations are 21 / 24 and the wait ones 30 / 32 (No Mercy 20 / 23, 29 / 31); the quarter is kept
// in the global 0x8015DA5C (No Mercy AI block +0x9C) and its d-pad from 0x80153C50; walk_speed is
// called (self, 0, 2) where No Mercy passes (self, 8); the side distance is inlined (a side out of
// 0-3 would leave f20 unset); the opponent's held test is flags5c 0x03 (No Mercy flags80 0x03); the
// run-on mode is 132; ai_set_mode is inlined.
void ai_mode_130_lockup_react() {
    switch (mem_u32(blk(0x04))) {  // the step (compared unsigned)
    case 0: {
        if (!(mem_u16(blk(0x8A)) & 1)) {  // where bits
            ai_set_mode(0);  // think (inlined)
            return;
        }
        s32 sit = mem_s32(blk(0x24));  // the CPU's situation
        if (sit == 13) {
            u16 p = mem_u16(blk(0x10));
            mem_w16(blk(0x0E), p);  // press the pending buttons
            mem_w16(blk(0x0C), p);  // and hold them
        } else if (sit == 29) {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        } else {
            ai_set_mode(0);  // think (inlined)
        }
        return;
    }
    case 1: {
        s32 so = mem_s32(blk(0x48));  // the opponent's situation
        if (so == 21 || so == 24) {
            s32 q = mem_s16(blk(0x52));  // the opponent's quarter
            f32 corner = mem_f32(blk(0x74) + 4u * (u32)q);
            mem_w32(0x8015DA5C, (u32)q);
            s32 lead = (s32)((f64)corner * 0.29454545454545455);
            f32 speed = walk_speed(g_ai_self, nullptr, 2);
            f32 d;
            switch (mem_s32(0x8015DA5C)) {
            case 0: d = (f32)(230.0 - (f64)mem_f32(0x8016C198)); break;  // the CPU's point copy
            case 1: d = (f32)(230.0 - (f64)mem_f32(0x8016C190)); break;
            case 2: d = (f32)((f64)mem_f32(0x8016C198) + 230.0); break;
            case 3: d = (f32)((f64)mem_f32(0x8016C190) + 230.0); break;
            default:
                // ? the asm uses f20 (the distance) as the caller left it; the quarter is 0-3 in
                // practice.
                VP_UNPORTED("quarter out of 0-3: the distance is the caller's f20");
            }
            f32 t = (d + d) / speed + 18.0f;
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            mem_w32(blk(0x18), (u32)(lead - (s32)t));  // the mode timer
        } else if (so != 30 && so != 32) {
            ai_set_mode(0);  // think (inlined)
        }
        return;
    }
    case 2: {
        s32 t = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)t);
        if (t > 0)
            return;
        u16 b = mem_u16(0x80153C50 + 2u * (u32)mem_s32(0x8015DA5C)) | 4;  // the quarter's d-pad + C-down
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        mem_w16(blk(0x0C), b);
        return;
    }
    case 3: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 2)
            return;
        if (sit == 4)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(0);  // think (inlined)
        return;
    }
    case 4: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 2)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else if (sit != 4)
            ai_set_mode(0);  // think (inlined)
        return;
    }
    case 5: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 4) {
            ai_set_mode(132);  // No Mercy's KeepRunning by the counterpart (inlined)
            return;
        }
        if (sit == 5 || sit == 11)
            return;
        if (sit != 2) {
            ai_set_mode(0);  // think (inlined)
            return;
        }
        if (g_ai_self->state_step != 2)
            return;
        if ((f64)mem_f32(blk(0x60)) < 185.0 && chance_check(mem_s32(blk(0x20)))) {  // perceived distance; skill
            s32 so = mem_s32(blk(0x48));
            if (so == 8 || so == 11) {
                mem_w16(blk(0x0C), 0x20);  // hold L
                return;
            }
        }
        if (!(g_ai_opp->flags5c & 3)) {
            mem_w16(blk(0x0C), 0x8000);  // hold A
            return;
        }
        if (chance_check(mem_s32(blk(0x20)))) {  // skill
            s32 r = rand_pool_next();
            if (r < 200) {
                mem_w16(blk(0x0C), 0x10);  // hold R
                return;
            }
            if (r < 600) {
                mem_w16(blk(0x0C), 0x20);  // hold L
                return;
            }
        }
        ai_set_mode(132);  // inlined
        return;
    }
    default:
        return;
    }
}

// N64 0x801203C4: AI mode 131, runs around the apron toward the partner's opponent's side: holds its
// zone's d-pad (0x801533D4) with C-down, notes the zone's other d-pad (0x80153C58) as pending, and
// sets the target (0x8015DA60 x / 0x8015DA68 z) at 264 on its side, 175 past the partner's opponent's
// point; while running (situation 2) presses all four d-pad bits (0xF00) within 50 of the target. On
// the apron (situation 1) C-up with the pending d-pad when apron_walk_dpad allows (100 frames at
// most); once there (situation 53, then 1), with its opponent flags_e9 0x08 the focus switch
// (func_801040D0), otherwise mode 78 beyond 170, else think.
// No Mercy: ai_mode_118_apron_walk_to_tag (0x8010B544). The target is the global 0x8015DA60..68 (No
// Mercy AI block +0xA4..+0xAC) and its y is not written (No Mercy zeroes +0xA8); the side coordinate is
// 264 (No Mercy 265); the partner's opponent is the pointer 0x801758D4; the d-pad tables are 0x801533D4
// / 0x80153C58; the arrival situation is 53 (No Mercy 48); the opponent's test is flags_e9 0x08 (No
// Mercy 0x10); the focus switch is func_801040D0 (this game's symbol ai_press_focus_switch names
// another function); the walk-on mode is 78; ai_set_mode is inlined.
void ai_mode_131_apron_walk_to_tag() {
    const Wrestler *s = g_ai_self;
    switch (mem_s32(blk(0x04))) {  // the step
    case 0: {
        mem_w16(blk(0x0C), mem_u16(0x801533D4 + 2u * (u32)(s32)s->ring_zone) | 4);  // hold zone d-pad + C-down
        mem_w16(blk(0x10), mem_u16(0x80153C58 + 2u * (u32)(s32)s->ring_zone));    // pending
        const Wrestler *po = wrestler_ptr(mem_u32(0x801758D4));  // the partner's opponent
        switch (s->ring_zone) {
        case 0:
            mem_wf32(0x8015DA68, 264.0f);
            mem_wf32(0x8015DA60, (f32)((f64)po->point_120.x - 175.0));
            break;
        case 1:
            mem_wf32(0x8015DA60, 264.0f);
            mem_wf32(0x8015DA68, (f32)((f64)po->point_120.z - 175.0));
            break;
        case 2:
            mem_wf32(0x8015DA68, -264.0f);
            mem_wf32(0x8015DA60, (f32)((f64)po->point_120.x + 175.0));
            break;
        case 3:
            mem_wf32(0x8015DA60, -264.0f);
            mem_wf32(0x8015DA68, (f32)((f64)po->point_120.z + 175.0));
            break;
        default:
            break;
        }
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 1: {
        if (mem_s32(blk(0x24)) != 2) {  // the CPU's situation: not running
            ai_set_mode(0);  // think (inlined)
            return;
        }
        Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};  // the CPU's point copy
        Vec3 tg = {mem_f32(0x8015DA60), mem_f32(0x8015DA64), mem_f32(0x8015DA68)};  // the target
        if ((f64)func_8013F880(&sp, &tg, nullptr) < 50.0)
            mem_w16(blk(0x0E), 0xF00);  // press all four d-pad bits
        mem_w32(blk(0x18), 100);  // the mode timer
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 2: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 2) {
            Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
            Vec3 tg = {mem_f32(0x8015DA60), mem_f32(0x8015DA64), mem_f32(0x8015DA68)};
            if ((f64)func_8013F880(&sp, &tg, nullptr) < 50.0)
                mem_w16(blk(0x0E), 0xF00);
        } else if (sit == 53) {
            mem_w32(blk(0x04), 3);
        } else if (sit != 1) {
            ai_set_mode(0);  // think (inlined)
        } else {
            s32 t = mem_s32(blk(0x18)) - 1;
            mem_w32(blk(0x18), (u32)t);
            if (t < 0) {
                ai_set_mode(0);  // think (inlined)
            } else if (apron_walk_dpad(s->slot)) {
                mem_w16(blk(0x0E), 8);  // press C-up
                mem_w16(blk(0x0C), mem_u16(0x80153C58 + 2u * (u32)(s32)s->ring_zone));
            }
        }
        return;
    }
    case 3: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 53)
            return;
        if (sit != 1) {
            ai_set_mode(0);  // think (inlined)
        } else if (g_ai_opp->flags_e9 & 0x08) {
            func_801040D0();  // the focus switch (No Mercy's ai_press_focus_switch)
        } else if (170.0 < (f64)mem_f32(blk(0x60))) {  // perceived distance
            ai_set_mode(78);  // No Mercy's RunInDirection by the counterpart (inlined)
        } else {
            ai_set_mode(0);  // think (inlined)
        }
        return;
    }
    default:
        return;
    }
}

// N64 0x80120C38: AI mode 135, in the lock-up (state 84): turns it toward the ring's centre (while the
// CPU is 75 or more out and not facing straight out: half a turn by the tables 0x801533DC /
// 0x801533EC, alternating by 0x8015DA70; or, not lined up with its quarter / zone heading, 10 frames
// of the d-pad toward the centre), then pushes (the facing's d-pad held while the count timer is 31
// or more and within 130 of the centre), then ai_lockup_dir_move's d-pad with C-down, pressed and held
// until the lock-up (situation 13) resolves.
// No Mercy: ai_mode_120_lockup (0x8010B8F8). The direction and distance out are dir8_to / the xz
// distance from the origin to the CPU's point copy (func_8013F5B0 / func_8013F880; No Mercy
// vec_xz_angle / vec2_len of the point), and step 3 calls the distance again; the alternation flag
// is the global 0x8015DA70 (No Mercy AI block +0x9C); the centre-ward d-pad in step 1 is dir8_to from
// the CPU's point to the origin into 0x80153C90 (No Mercy rotates the out angle by 2048); step 6
// returns to the step in the global 0x8015DA74, set to 1 by step 1 (No Mercy: step 1); state 84 (No
// Mercy LockupAttacker); tables 0x801533DC / 0x801533EC / 0x80153C30 / 0x80153C10 / 0x80153C90 /
// 0x80153C50; ai_set_mode is inlined.
void ai_mode_135_lockup() {
    const Wrestler *s = g_ai_self;
    s32 facing_dir = angle_dir8(s->facing);
    // The ring's centre, on the stack: the original zeroes x and z and leaves y unset; the callees
    // read x and z only.
    Vec3 origin = {0.0f, 0.0f, 0.0f};
    Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};  // the CPU's point copy
    s32 out_dir = func_8013F5B0(&origin, &sp);       // dir8_to: the CPU's direction from the centre
    f32 out = func_8013F880(&origin, &sp, nullptr);  // its xz distance from the centre
    if (s->state != 84) {  // the lock-up (No Mercy LockupAttacker)
        ai_set_mode(0);  // think (inlined)
        return;
    }
    switch (mem_u32(blk(0x04))) {  // the step (compared unsigned)
    case 0:
        if ((f64)out < 75.0 || facing_dir == out_dir) {
            mem_w32(blk(0x04), 2);
        } else {
            mem_w32(0x8015DA70, (out_dir & 1) ? 0u : 1u);
            mem_w32(blk(0x04), 1);
        }
        return;
    case 1:
        if ((f64)out < 75.0 || facing_dir == out_dir) {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        if ((facing_dir ^ 4) == out_dir) {  // facing the centre: half a turn
            mem_w16(blk(0x0C), mem_u16((mem_s32(0x8015DA70) ? 0x801533EC : 0x801533DC) + 2u * (u32)out_dir));
            return;
        }
        if (mem_s16(blk(0x42)) != mem_s16(blk(0x54)) && mem_s16(blk(0x40)) != mem_s16(blk(0x52))) {
            // zone and quarter both differ from the opponent's
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        if (abs_i(func_8013F67C(mem_s32(0x80153C30 + 4u * (u32)(s32)mem_s16(blk(0x40))), s->facing)) < 512 ||
            abs_i(func_8013F67C(mem_s32(0x80153C10 + 4u * (u32)(s32)mem_s16(blk(0x42))), s->facing)) < 512) {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        {
            Vec3 cp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
            u16 b = mem_u16(0x80153C90 + 2u * (u32)func_8013F5B0(&cp, &origin));  // the d-pad toward the centre
            mem_w32(0x8015DA74, 1);  // the step to return to after step 6
            mem_w32(blk(0x18), 10);  // the mode timer
            mem_w16(blk(0x10), b);
            mem_w16(blk(0x0C), b);
            mem_w32(blk(0x04), 6);
        }
        return;
    case 2:
        mem_w16(blk(0x10), mem_u16(0x80153C90 + 2u * (u32)facing_dir));  // the facing's d-pad
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    case 3: {
        if ((s16)s->count_timer < 31) {  // read as s16 (lh)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        Vec3 cp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};
        if ((f64)func_8013F880(&origin, &cp, nullptr) < 130.0)
            mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // hold the pending d-pad
        else
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 4: {
        u16 b = mem_u16(0x80153C50 + 2u * (u32)ai_lockup_dir_move()) | 4;  // with C-down
        mem_w16(blk(0x10), b);
        mem_w16(blk(0x0C), b);
        mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        return;
    }
    case 5:
        if (mem_s32(blk(0x24)) != 13) {  // the CPU's situation: not the lock-up
            ai_set_mode(0);  // think (inlined)
            return;
        }
        mem_w16(blk(0x0E), mem_u16(blk(0x10)));  // press the pending buttons
        mem_w16(blk(0x0C), mem_u16(blk(0x10)));  // and hold them
        return;
    case 6: {
        mem_w16(blk(0x0C), mem_u16(blk(0x10)));
        s32 t = mem_s32(blk(0x18)) - 1;
        mem_w32(blk(0x18), (u32)t);
        if (t < 0)
            mem_w32(blk(0x04), mem_u32(0x8015DA74));
        return;
    }
    default:
        return;
    }
}

// N64 0x8010E108: mode 2, a grapple with a detour. Step 0 by the opponent's situation: dazed (16)
// with where-class 0x8401 in finisher mode (flags_ee 0x04): facing the CPU goes on to step 1; turned
// away, with flags_ee 0x08 the attrs +0x38 word & 0xC0000 == 0x40000, else its high half 0x01 without
// 0x02: mode 111 (coming back to this mode, +0x8E); otherwise with where-class 0x10 and the opponent
// turned away mode 0, else step 1. Slumped in the corner (21): in finisher mode mode 105 when the
// attrs +0x38 & 0x1800000 suits the opponent's side (0x800000 face down, flags8a 0x01, 0x1000000 face
// up), else step 1; not in finisher mode without the weak-opponent byte a 15% roll for mode 105, else
// step 1. Anything else step 1. Step 1: A. Step 2: the attempt (0x53) holds A; standing again: mode
// 1 (at step 1); anything else mode 0.
// No Mercy: ai_mode_2_grapple_approach (0x800FDA7C). The detour modes are 111 / 105 (No Mercy 100 /
// 94) and the corner situation 21 (No Mercy 20); the where-class is AI block +0x8A with 0x8401 and
// 0x10 (No Mercy 0x101 and 0x08); the dazed special test is attrs +0x38's high half (No Mercy +0x3C)
// and, with flags_ee 0x08, a new test of the word's 0xC0000 bits == 0x40000 instead; the corner
// masks are 0x1800000 with 0x800000 / 0x1000000 (No Mercy 0x600000 with 0x200000 / 0x400000); the
// weak-opponent byte is 0x801758D0 (No Mercy 0x8016B718); ai_faced_by and ai_set_mode are inlined.
void ai_mode_2_grapple_approach() {
    s32 step = mem_s32(blk(0x04));
    if (step == 1) {
        mem_w16(blk(0x8E), 0);       // no mode to come back to
        mem_w16(blk(0x0C), 0x8000);  // hold A
        mem_w32(blk(0x04), (u32)(step + 1));
        return;
    }
    if (step == 2) {
        s32 st = g_ai_self->state;
        if (st == 1) {  // standing again
            ai_set_mode(1);
            mem_w32(blk(0x04), (u32)st);  // step 1
        } else if (st == 83) {  // 0x53, the grapple attempt
            mem_w16(blk(0x0C), 0x8000);
        } else {
            ai_set_mode(0);  // think
        }
        return;
    }
    if (step != 0)
        return;
    s32 osit = mem_s32(blk(0x48));  // the opponent's situation
    if (osit == 16) {  // dazed
        if ((mem_u16(blk(0x8A)) & 0x8401) && (g_ai_self->flags_ee & 4)) {
            if (ai_faced_by(g_ai_self, g_ai_opp)) {
                mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
                return;
            }
            Wrestler *s = g_ai_self;
            if (s->flags_ee & 8) {
                if ((mem_u32(s->attrs + 0x38) & 0xC0000) == 0x40000) {
                    mem_w16(blk(0x8E), (u16)mem_s32(blk(0x00)));  // come back to this mode
                    ai_set_mode(111);
                    return;
                }
            } else {
                u16 t = mem_u16(s->attrs + 0x38);
                if (!(t & 2) && (t & 1)) {
                    mem_w16(blk(0x8E), (u16)mem_s32(blk(0x00)));
                    ai_set_mode(111);
                    return;
                }
            }
        }
        if (!(mem_u16(blk(0x8A)) & 0x10) || ai_faced_by(g_ai_self, g_ai_opp)) {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
            return;
        }
        ai_set_mode(0);  // think
        return;
    }
    if (osit == 21) {  // slumped in the corner
        Wrestler *s = g_ai_self;
        if (s->flags_ee & 4) {
            u32 want = (g_ai_opp->flags8a & 1) ? 0x800000u : 0x1000000u;  // face down / face up
            if ((mem_u32(s->attrs + 0x38) & 0x1800000) == want) {
                mem_w16(blk(0x8E), (u16)mem_s32(blk(0x00)));
                ai_set_mode(105);
                return;
            }
        } else if (mem_s8(0x801758D0 + (u32)(s32)s->slot) == 0 && chance_check(150)) {  // the weak-opponent byte
            mem_w16(blk(0x8E), (u16)mem_s32(blk(0x00)));
            ai_set_mode(105);
            return;
        }
    }
    mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
}

// N64 0x8010F740: modes 8-11, the pin: walks to an opponent that is down (situation 15; else mode 0).
// Step 0 holds the d-pad toward it until within its body's reach. Step 1: mode 10 with the opponent
// face down (flags8a 0x01), or mode 11 with it face up, presses C-left (step 2); mode 8 without
// where-class 0x01 and rule 0x100 goes back to mode 0; else step 4. Step 2 waits for its own situation
// 58, else mode 0; step 3 stays through 52 / 58 and goes on standing (1), else mode 0. Step 4: L (the
// cover) and mode 0.
// No Mercy: ai_mode_8_go_pin (0x800FEB14). Modes 10 / 11 are new (the C-left first); mode 8's give-up
// test is AI block +0x8A 0x01 and rule 0x100 (No Mercy where 0x01 and rule 0x4000); the situations
// are 58 / 52 (No Mercy 53 / 47); ai_set_mode is inlined.
void ai_mode_8_go_pin() {
    if (mem_s32(blk(0x48)) != 15) {  // the opponent is not down
        ai_set_mode(0);
        return;
    }
    switch ((u32)mem_s32(blk(0x04))) {
    case 0:
        mem_w16(blk(0x8E), 0);
        // AI block +0x84: the distance to the opponent's body; +0x68: the distance to the opponent
        if (mem_f32(blk(0x84)) < mem_f32(blk(0x68))) {
            Vec3 sp = {mem_f32(0x8016C190), mem_f32(0x8016C194), mem_f32(0x8016C198)};  // the CPU's point copy
            Vec3 op = {mem_f32(0x80175B40), mem_f32(0x80175B44), mem_f32(0x80175B48)};  // the opponent's point copy
            s32 dir = func_8013F5B0(&sp, &op);  // dir8_to
            mem_w16(blk(0x0C), mem_u16(0x80153C90 + 2u * (u32)dir));  // held: the d-pad bits for that direction
        } else {
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        }
        return;
    case 1: {
        s32 mode = mem_s32(blk(0x00));
        if (mode == 10) {
            if (g_ai_opp->flags8a & 1) {
                mem_w16(blk(0x0C), 2);  // C-left
                mem_w32(blk(0x04), 2);
                return;
            }
        } else if (mode == 11) {
            if (!(g_ai_opp->flags8a & 1)) {
                mem_w16(blk(0x0C), 2);  // C-left
                mem_w32(blk(0x04), 2);
                return;
            }
        } else if (mode == 8) {
            if (!(mem_u16(blk(0x8A)) & 1) && !(g_match_rules & 0x100)) {
                ai_set_mode(0);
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
            ai_set_mode(0);
        return;
    case 3: {
        s32 sit = mem_s32(blk(0x24));
        if (sit == 52 || sit == 58)
            return;
        if (sit == 1)
            mem_w32(blk(0x04), (u32)(mem_s32(blk(0x04)) + 1));
        else
            ai_set_mode(0);
        return;
    }
    case 4:
        mem_w16(blk(0x0C), 0x20);  // L: the cover
        ai_set_mode(0);
        return;
    default:
        return;
    }
}

}  // namespace vpw2
