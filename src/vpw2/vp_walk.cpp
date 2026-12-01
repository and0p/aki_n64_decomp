// vp_walk.cpp: see README.md. Ported by difference from src/nomercy/nm_walk.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x80130650: a body region's condition (the f32 at +0x2A4 + 4 x region), or 50 while flags_ee
// has bit 0x04 or 0x08 set (finisher mode in No Mercy's reading of bit 0x04).
// No Mercy: wrestler_region_condition (0x8011CC80). The mask is 0x0C, where No Mercy tests 0x04 only;
// the region array is at +0x2A4 (No Mercy +0x2C4).
f32 wrestler_region_condition(Wrestler *w, s32 region) {
    if (w->flags_ee & 0xC)
        return 50.0f;
    return wf<f32>(w, 0x2A4 + 4 * region);  // region[region] (No Mercy's region[5])
}

// N64 0x801416A0: true while a walk animation has not passed its footstep frame: two records of
// {s16 first id, s16 last id, u32 frame table} at 0x80157A20 (copied to the stack); in the record whose
// range holds anim_id, the s8 table[anim_id - first] is compared with anim_frame (true when
// anim_frame <= it). No record matching: false.
// No Mercy: walk_anim_step (0x801302E0). The ranges and tables come from a two-record rodata list
// (No Mercy: the ranges 11752-11793 / 11797-11820 are immediates and one 6-entry table at 0x8014DB28 is
// indexed by (id - base) % 6); here each record has its own table indexed by id - first, with no
// modulo; anim_id is compared signed (lh), where No Mercy compares it as u16.
s32 walk_anim_step(const Wrestler *w) {
    s16 id = w->anim_id;
    for (s32 i = 0; i < 2; i++) {
        u32 rec = 0x80157A20 + 8 * i;  // rodata: {s16 first, s16 last, u32 table}
        s16 first = mem_s16(rec);
        if (id < first)
            continue;
        if (mem_s16(rec + 2) < id)
            continue;
        u32 table = mem_u32(rec + 4);
        return !(mem_s8(table + (u32)id - (u32)first) < w->anim_frame);
    }
    return 0;
}

// N64 0x8014173C: picks one of the generic animations for the context's wrestler by kind: 0 walking
// (at `angle`, anim_pick_hurt), 1 / 7 idle (0x80141C90), 2 / 3 the hurt idles by the weakest region
// (condition under 15) or the style's from the tables at 0x8015439C / 0x801543AC, 4 / 5 / 6 the run's
// start, run and turn: on the apron (flags5c 0x10) by flags8a 0x04, with a weapon (+0x70 bit 0) by
// its bit 0x02, else by the trait bits 0x200 / 0x400 (the attrs word at +0x30). Kind 6 first drops
// the apron bit when the byte at 0x800B5D14 is 4, ring_zone is 0 and |pos.x| < 130. Kinds 8 and up: 0.
// No Mercy: anim_pick (0x80130364). Kind 4-6 with a weapon return a fixed pair of ids by flags_ef 0x02
// (No Mercy: 3 x wrestler_move_anim + base); kind 6 has the apron-bit drop (0x800B5D14 == 4, ring_zone
// 0, |pos.x| < 130: flags5c &= ~0x78, |= 0x40) that No Mercy does not; the trait word is read inside
// the cases from attrs + 0x30 (No Mercy reads attrs + 0x34 once at the top).
s32 anim_pick(WrestlerCtx *ctx, s32 kind, s32 angle) {
    s32 style = anim_style_variant(ctx->self);
    switch ((u32)kind < 8 ? kind : -1) {
    case 0:
        return anim_pick_hurt(ctx->self, ctx->rec_a, angle);
    case 1:
    case 7:
        return func_80141C90(ctx->self, ctx->rec_a, kind);  // the idle (No Mercy's anim_pick_hurt_b)
    case 2:
        if ((f64)wrestler_region_condition(ctx->self, (s8)ctx->self->weakest_region) < 15.0)
            return (s8)ctx->self->weakest_region + 6930;
        return mem_s16(0x8015439C + 2 * style);  // the style's hurt idle (s16 table)
    case 3:
        if ((f64)wrestler_region_condition(ctx->self, (s8)ctx->self->weakest_region) < 15.0)
            return (s8)ctx->self->weakest_region + 6940;
        return mem_s16(0x801543AC + 2 * style);  // the style's second hurt idle (s16 table)
    case 4: {
        Wrestler *w = ctx->self;
        if (w->flags5c & 0x10)  // on the apron
            return (w->flags8a & 4) ? 6867 : 6868;
        if (w->flags_ef & 1)  // holding a weapon
            return (w->flags_ef & 2) ? 7815 : 7812;
        return (mem_u32(w->attrs + 0x30) & 0x200) ? 6866 : 6865;
    }
    case 5: {
        Wrestler *w = ctx->self;
        if (w->flags5c & 0x10)  // on the apron
            return (w->flags8a & 4) ? 6899 : 6900;
        if (w->flags_ef & 1)  // holding a weapon
            return (w->flags_ef & 2) ? 7816 : 7813;
        if ((mem_u32(w->attrs + 0x30) & 0x200) && (w->flags86 & 0x20))
            return 6895;
        return mem_s16(0x8015438C + 2 * style);  // the style's run (s16 table)
    }
    case 6: {
        Wrestler *w = ctx->self;
        if (w->flags5c & 0x10) {
            // ? the byte at 0x800B5D14 (4 here) is not identified; with ring_zone 0 and |pos.x| under
            // 130 the apron bits 0x08-0x40 are cleared and 0x40 set, so the apron test below fails.
            if (mem_u8(0x800B5D14) == 4 && w->ring_zone == 0 && (f64)absf(w->pos.x) < 130.0) {
                ctx->self->flags5c &= 0xFF87;
                ctx->self->flags5c |= 0x40;
            }
            Wrestler *s = ctx->self;
            if (s->flags5c & 0x10)
                return (s->flags8a & 4) ? 6904 : 6905;
            w = ctx->self;
        }
        if (w->flags_ef & 1)  // holding a weapon
            return (w->flags_ef & 2) ? 7817 : 7814;
        u32 traits = mem_u32(w->attrs + 0x30);
        if (traits & 0x200)
            return 6903;
        return (traits & 0x400) ? 6901 : 6902;
    }
    default:
        return 0;
    }
}

// N64 0x80141AD0: the walk animation for moving at `angle`, in four directions against the facing
// (+0 ahead within 341, +2 behind from 1707, else +3 when the difference is positive, +1 when not; the
// sets read forward / sideways / backwards / left, as 6815-6818). The set: with a weapon (+0x70 bit 0)
// 7781 (steel chair) or 7786 (two-handed weapon, bit 0x02); else the weakest region's 6846 + 4 x region
// (walk with head injury...) when its condition is under 15; else by the xz distance to the opponent
// (point_120 to point_120): under 340 the style's 6815 + 4 x style, over 360 6835, and between the two
// 6835 only while already playing 6835-6838, else the style's.
// No Mercy: anim_pick_hurt (0x80130690). Four directions, not six (no 910 split, and the sides are
// +1 / +3 here); the sets are 4 wide (No Mercy 6 / 7) and the weapon set is a fixed pair by flags_ef
// 0x02 (No Mercy 12397 + 7 x wrestler_move_anim); the distance to the opponent (No Mercy ignores the
// opponent) picks 6835 far away, with hysteresis between 340 and 360; the style is computed inline from
// attrs + 0x30 (No Mercy calls anim_style_variant, attrs + 0x34).
s32 anim_pick_hurt(Wrestler *w, Wrestler *opp, s32 angle) {
    u32 traits = mem_u32(w->attrs + 0x30);
    s32 style;
    if (traits & 0x3F8) {
        // The original starts from its caller's s0 masked by bit 0x08 clear; with any bit of 0x3F8 set
        // one of the tests below always overrides it, so it is never the result.
        style = 0;
        if (traits & 0x10) style = 1;
        if (traits & 0x20) style = 2;
        if (traits & 0x40) style = 3;
        if (traits & 0x80) style = 4;
        if (traits & 0x100) style = 5;
        if (traits & 0x200) style = 6;
    } else {
        style = 0;
    }
    s32 base;
    if (w->flags_ef & 1) {  // holding a weapon
        base = (w->flags_ef & 2) ? 7786 : 7781;  // two-handed weapon / steel chair walk
    } else if ((f64)wrestler_region_condition(w, (s8)w->weakest_region) < 15.0) {
        base = 4 * (s8)w->weakest_region + 6846;  // the injured walks
    } else {
        f64 d = (f64)func_8013F880(&w->point_120, &opp->point_120, nullptr);
        if (d < 340.0) {
            base = 4 * style + 6815;
        } else if (360.0 < d) {
            base = 6835;
        } else if ((u32)((u16)w->anim_id - 6835) < 4) {
            base = 6835;  // keep the far walk between 340 and 360
        } else {
            base = 4 * style + 6815;
        }
    }
    s32 diff = func_8013F67C(w->facing, angle);  // facing - angle, wrapped (No Mercy's angle_diff)
    s32 dir;
    if (abs_i(diff) < 341)
        dir = 0;
    else if (!(abs_i(diff) < 1707))
        dir = 2;
    else
        dir = (0 < diff) ? 3 : 1;
    return base + dir;
}

// N64 0x80144340: the d-pad as one of 8 directions (1 up, then clockwise; 0 none).
// No Mercy: dpad_dir8 (0x80132F28). No difference found (written as a chain of tests, same results).
s32 dpad_dir8(u16 buttons) {
    u16 d = buttons & 0xF00;
    if (d == 0x800) return 1;
    if (d == 0x900) return 2;
    if (d == 0x100) return 3;
    if (d == 0x500) return 4;
    if (d == 0x400) return 5;
    if (d == 0x600) return 6;
    if (d == 0x200) return 7;
    return (d == 0xA00) << 3;
}

// N64 0x8013DE6C: state 0xAF, yanking the opponent (on the cage). Step 0: the slide behind it
// (pair_scripted_place) with 6989; step 1: the slide, then 8264 / move 88 (flags5c 0x08) or 8268 /
// move 90; step 2: following it (pair_follow 4.0, mask 0x300), restarting at anim + 3 when the
// opponent's flags_f0 has 0x06 but not 0x01 on the frame anim_player[0x10] names, and the events 0x2480.
// No Mercy: state_CD_cage_yank (0x800EFDB4). Step 1 here also sets the follow-up animation and generic
// move when the slide ends (No Mercy only steps on); step 2's pair_follow mask is 0x300 (No Mercy 0)
// and it has the frame / flags_f0 restart; move_event takes 0x2480 (No Mercy 0).
void state_AF_cage_yank(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    switch (w->state_step) {
    case 0:
        pair_scripted_place(ctx->self, ctx->rec_a, 0);
        wrestler_set_anim(ctx->self, 6989, 2);
        ctx->self->state_step++;
        [[fallthrough]];
    case 1:
        if (pair_slide_step(ctx->self, nullptr)) {
            s32 anim, move;
            if (ctx->self->flags5c & 0x08) {  // ? flags5c 0x08 (not the apron bit 0x10)
                anim = 8264;
                move = 88;
            } else {
                anim = 8268;
                move = 90;
            }
            wrestler_set_anim(ctx->self, anim, 3);
            wrestler_set_generic_move(ctx->self, move);
            ctx->self->state_step++;
        }
        return;
    case 2: {
        pair_follow(ctx->self, ctx->rec_a, nullptr, 4.0f, 0x300, 0xFFFFE);
        u8 of = ctx->rec_a->flags_f0;
        if (!(of & 1)) {
            Wrestler *s = ctx->self;
            if (s->anim_frame == (s32)s->anim_player[0x10]) {  // +0x2D8 (lbu)
                if (of & 6) {
                    // ? the bit tested on the opponent's flags_f0 is set on the wrestler's own
                    s->flags_f0 |= 1;
                    wrestler_set_anim(ctx->self, ctx->self->anim_id + 3, 1);
                }
            }
        }
        move_event(ctx, 0x2480);
        return;
    }
    default:
        return;
    }
}

// N64 0x80141A5C: the wrestler's animation style from the trait bits of the attrs word at +0x30
// (0x10-0x200 give styles 1-6, the highest wins; 0 without any of 0x3F8).
// No Mercy: anim_style_variant (0x8013061C). The trait word is at attrs + 0x30 (No Mercy + 0x34).
// The code also keeps the caller's a1 unless bit 0x08 is set, but any set bit of 0x3F8 other than
// 0x08 overwrites it, so the result never depends on a1 (as No Mercy).
s32 anim_style_variant(const Wrestler *w) {
    u32 t = mem_u32(w->attrs + 0x30);
    s32 v = 0;
    if (!(t & 0x3F8))
        return 0;
    if (t & 0x10) v = 1;
    if (t & 0x20) v = 2;
    if (t & 0x40) v = 3;
    if (t & 0x80) v = 4;
    if (t & 0x100) v = 5;
    if (t & 0x200) v = 6;
    return v;
}

// N64 0x80142D40: the walk speed. The speed class (attrs +0, 1-3) drops one step for each threshold
// the legs' condition (region 3) is under (tables 0x801543F0 / 0x801543F8 / 0x80154404); the class
// gives {fast, normal} from 0x80154410. Mode 2 doubles both, modes 3 / 4 set fast to 1.5; `out`
// (if any) gets fast in x and normal in z; then on the apron (flags5c 0x10) mode 0 gives 3.0 and
// mode 2 gives 12.0, and mode 5 gives 8.0. Returns the fast value (never the normal one).
// No Mercy: walk_speed (0x80131C40). Takes a mode compared by value (2 / 3 / 4 / 0 / 5) where No Mercy
// takes flag bits (0x08 / 0x10 / 0x20 / 0x02 / 0x40); writes both speeds to `out` (No Mercy has no
// out); always returns the fast column (No Mercy returns the normal one unless flags & 1).
f32 walk_speed(Wrestler *w, Vec3 *out, s32 mode) {
    s32 cls = mem_s8(w->attrs);
    u32 thresholds;  // f32 list, walked down from the class
    switch (cls) {
    case 1: thresholds = 0x801543F0; break;
    case 2: thresholds = 0x801543F8; break;
    case 3: thresholds = 0x80154404; break;
    default:
        // The list pointer is then whatever the caller left in a3.
        VP_UNPORTED("walk_speed: speed class outside 1-3");
    }
    cls = mem_s8(w->attrs);
    for (;;) {
        f32 c = wrestler_region_condition(w, 3);
        f32 t = mem_f32(thresholds);
        thresholds += 4;
        if (t <= c)
            break;
        cls--;
    }
    f32 fast = mem_f32(0x80154410 + 8 * cls);
    f32 normal = mem_f32(0x80154414 + 8 * cls);
    if (mode == 2) {
        fast = (f32)((f64)fast + (f64)fast);
        normal = (f32)((f64)normal + (f64)normal);
    }
    if (mode == 3)
        fast = 1.5f;
    if (mode == 4)
        fast = 1.5f;
    if (out) {
        out->x = fast;
        out->z = normal;
    }
    if (w->flags5c & 0x10) {  // on the apron
        if (mode == 0)
            fast = 3.0f;
        if (mode == 2)
            fast = 12.0f;
    }
    if (mode == 5)
        fast = 8.0f;
    return fast;
}

// N64 0x80142EE0: on the apron, whether the d-pad points along it (1) or back along it (2), by the
// tables at 0x80154430 / 0x80154438 for ring_zone; 0 neither.
// No Mercy: side_input_check (0x80131DC8). No difference found.
s32 side_input_check(const Wrestler *w, u16 dpad) {
    if (mem_u16(0x80154430 + 2 * w->ring_zone) & dpad)
        return 1;
    return (mem_u16(0x80154438 + 2 * w->ring_zone) & dpad) ? 2 : 0;
}

// N64 0x80142F64: moves the wrestler with the d-pad (buttons 0xF00), in world axes. On the apron
// (flags5c 0x10) along it at 3.0 with 6843 (d-pad along the apron, side_input_check) or 6808, pushed
// off the others. Elsewhere toward the opponent at the fast speed and away at the normal one, diagonals
// by 0.7071, mode 1 by 0.125; with flags8a 0x20 (pushing an opponent in state 53) both move at half
// the step, else the walk animation (6862 while pushing) and, in mode 0, the push off the others and
// the check that starts the push. No direction: clears flags8a 0x20, func_8014DF78(ctx, 0, 0), the push
// off the others and in mode 0 the standing animation (6808 on the apron). Returns keep_in_bounds_self.
// No Mercy: walk_step (0x80131E08). No walk_move branch (No Mercy's location 0x400); the mode is a
// value (0 animates, 1 slows by 0.125, anything else neither) where No Mercy has flag bits 2 / 4; the
// speeds are walk_speed(w, &speeds, 0) inlined (fast / normal, 3.0 on the apron) where No Mercy calls
// walk_speed 2 / 3; the apron speed is 3.0 in every axis; the push check (state 53, weapon flags_ef 0x01)
// now runs only in mode 0, the slide's result is not stored (No Mercy +0x68) and there is no
// object_underfoot / flags8e step; the pushing animation is 6862 (No Mercy 11821), the apron ones
// 6843 / 6808 (No Mercy 11794 / 11745); the no-direction path calls func_8014DF78 and always slides
// (No Mercy skips the slide for its location 1 / 0x400 case). The fourth argument is only the class-0
// speed list pointer (see below).
u32 walk_step(WrestlerCtx *ctx, u16 buttons, s32 mode, f32 a3) {
    (void)a3;
    if (buttons & 0xF00) {
        Vec3 step = {0.0f, 0.0f, 0.0f};
        Wrestler *w = ctx->self;
        // walk_speed(w, &speeds, 0), inlined: speeds.x fast, speeds.z normal; apron 3.0 on the apron.
        s32 cls = mem_s8(w->attrs);
        u32 thresholds;
        switch (cls) {
        case 1: thresholds = 0x801543F0; break;
        case 2: thresholds = 0x801543F8; break;
        case 3: thresholds = 0x80154404; break;
        default:
            // ? the list pointer is then this function's a3 argument (the caller's f32 bits)
            VP_UNPORTED("walk_step: speed class outside 1-3 (list pointer from a3)");
        }
        cls = mem_s8(w->attrs);
        for (;;) {
            f32 c = wrestler_region_condition(w, 3);
            f32 t = mem_f32(thresholds);
            thresholds += 4;
            if (t <= c)
                break;
            cls--;
        }
        f32 fast = mem_f32(0x80154410 + 8 * cls);
        f32 normal = mem_f32(0x80154414 + 8 * cls);
        f32 apron = fast;
        if (w->flags5c & 0x10)
            apron = 3.0f;

        if (ctx->self->flags5c & 0x10) {
            // On the apron: along it at 3.0, then holding the ropes walking along (6843) or not (6808).
            if (buttons & 0x800) step.z = apron;
            if (buttons & 0x100) step.x = apron;
            if (buttons & 0x400) step.z = -apron;
            if (buttons & 0x200) step.x = -apron;
            wrestler_translate(ctx->self, &step);  // inlined in the original
            s32 along = side_input_check(ctx->self, buttons);  // inlined in the original
            wrestler_set_anim(ctx->self, along ? 6843 : 6808, 2);
            wrestler_slide(ctx->self, 4.0f);
            return keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
        }

        if (buttons & 0x800) step.z = ctx->self->point_120.z < ctx->rec_a->point_120.z ? fast : normal;
        if (buttons & 0x100) step.x = ctx->self->point_120.x < ctx->rec_a->point_120.x ? fast : normal;
        if (buttons & 0x400) step.z = ctx->rec_a->point_120.z < ctx->self->point_120.z ? -fast : -normal;
        if (buttons & 0x200) step.x = ctx->rec_a->point_120.x < ctx->self->point_120.x ? -fast : -normal;
        s32 dir = dpad_dir8(buttons);
        if (!(dir & 1)) {
            step.x = (f32)((f64)step.x * 0.707106781);
            step.z = (f32)((f64)step.z * 0.707106781);
        }
        if (mode == 1) {
            step.x = (f32)((f64)step.x * 0.125);
            step.z = (f32)((f64)step.z * 0.125);
        }
        if (ctx->self->flags8a & 0x20) {
            // Pushing an opponent: both move at half the step while the d-pad points within 257 of the
            // facing (direction angles 0x80153C6C) and the opponent is still in state 53.
            if (abs_i(func_8013F67C(ctx->self->facing, mem_s32(0x80153C6C + 4 * dir))) < 257 &&
                ctx->rec_a->state == 53) {
                step.x = (f32)((f64)step.x * 0.5);
                step.z = (f32)((f64)step.z * 0.5);
                wrestler_translate(ctx->self, &step);  // inlined in the original
                wrestler_translate(ctx->rec_a, &step);  // inlined in the original
                return keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
            }
            ctx->self->flags8a &= 0xFFDF;
            wrestler_translate(ctx->self, &step);  // inlined in the original
            wrestler_set_anim(ctx->self, anim_pick(ctx, 0, 0), 1);
            return keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
        }
        s32 angle = vec_xz_angle(step.x, step.z);
        wrestler_translate(ctx->self, &step);  // inlined in the original
        if (mode != 0)
            return keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
        Wrestler *self = ctx->self;
        if (self->opponent == wrestler_slide(self, 4.0f) && ctx->rec_a->state == 53 &&
            !(ctx->self->flags_ef & 1)) {
            // Walked into the opponent (state 53) facing it within 23 and with the d-pad within 257 of
            // the facing, no weapon: start pushing.
            Vec4 rel;  // the fourth word is the angle from the wrestler to the opponent (an s32)
            func_8013F880(&ctx->self->point_120, &ctx->rec_a->point_120, &rel);
            s32 to;
            std::memcpy(&to, &rel.w, 4);
            if (abs_i(func_8013F67C(ctx->self->facing, to)) < 23 &&
                abs_i(func_8013F67C(ctx->self->facing, mem_s32(0x80153C6C + 4 * dir))) < 257)
                ctx->self->flags8a |= 0x20;
        }
        if (ctx->self->flags8a & 0x20)
            wrestler_set_anim(ctx->self, 6862, 3);
        else
            wrestler_set_anim(ctx->self, anim_pick(ctx, 0, angle), 3);
        return keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
    }

    // No direction: stand, still pushed off the others.
    ctx->self->flags8a &= 0xFFDF;
    func_8014DF78(ctx, 0, 0);
    wrestler_slide(ctx->self, 4.0f);
    if (mode == 0) {
        if (ctx->self->flags5c & 0x10)  // on the apron: standing holding the ropes
            wrestler_set_anim(ctx->self, 6808, 2);
        else if (!walk_anim_step(ctx->self))
            wrestler_set_anim(ctx->self, anim_pick(ctx, 1, 0), 3);
    }
    return keep_in_bounds_self(ctx->self, 1.0f, 0, 2);
}

}  // namespace vpw2
