// wt_object.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_object.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800B0210: handler of state 0x6F (reaching into the crowd for a weapon): calls its body.
// Revenge: state_7D_crowd_weapon_grab (0x800A5E8C). No difference found.
void state_6F_crowd_weapon_grab() {
    state_6F_crowd_weapon_grab_body();
}

// N64 0x800D8210: where w's held weapon strikes from, out of its probe points: the middle of the nearest and
// farthest probes (in x/z) from w's point_120, with half the distance between them in out->y.
// - The weapon is the slot's byte at 0x800F1CA0; its model record at 0x800EBD40 (92 bytes each, count at +1,
//   probes at +0x2C, 12 bytes each, x negated).
// Revenge: weapon_tip_point (0x800E2230). No difference found besides the addresses (0x800F1CA0 / 0x800EBD40
// against 0x800F99A0 / 0x8007E010); the halves are divisions by 2.0 here (Revenge: * 0.5; the same result).
void weapon_tip_point(Wrestler *w, Vec3 *out) {
    // s8 per slot at 0x800F1CA0: the weapon the wrestler holds (g_weapon_held); the slot is not checked
    s8 weapon = mem_s8(A_HELD_OBJECT + (s32)w->slot);
    // ? near.x / near.z (sp+56 / sp+64) and far.x / far.z (sp+40 / sp+48) start uninitialised on the stack; the
    // decomp starts them at 0. They stay unset for a model with no probes, and near's also when no probe is under
    // 1000 away, far's when no probe is over 0 away.
    Vec3 near_point = {0.0f, 1000.0f, 0.0f};  // y is the nearest distance (sp+60)
    Vec3 far_point = {0.0f, 0.0f, 0.0f};      // y is the farthest distance (sp+44)
    u32 model = A_OBJ_MODELS + 92 * (s32)weapon;  // the weapon's model record
    for (s16 k = 0; k < mem_s8(model + 1); k++) {
        u32 probe = 0x800EBD6C + 92 * (s32)weapon + 12 * (s32)k;
        Vec3 point;  // sp+24; y is not set in the original (vec_xz_dist_angle reads only +0 and +8 of both points)
        point.x = -mem_f32(probe);
        point.y = 0.0f;
        point.z = mem_f32(probe + 8);
        f32 dist = vec_xz_dist_angle(&w->point_120, &point, nullptr);
        if (dist < near_point.y) {
            near_point.y = dist;
            near_point.x = point.x;
            near_point.z = point.z;
        }
        if (far_point.y < dist) {
            far_point.y = dist;
            far_point.x = point.x;
            far_point.z = point.z;
        }
    }
    out->x = (f32)((f64)near_point.x + (f64)(far_point.x - near_point.x) / 2.0);
    out->z = (f32)((f64)near_point.z + (f64)(far_point.z - near_point.z) / 2.0);
    out->y = (f32)((f64)vec_xz_dist_angle(&near_point, &far_point, nullptr) / 2.0);
}

// N64 0x800D85A8: state 0x6F, reaching into the crowd for a weapon; flags_hi 0x4 (busy) while sliding in.
// - Step 0: flags_hi 0x4; the idle animation anim_pick(w, 1, g_opp_dist) (mode 2);
//   pair_scripted_place(w, 0); step 1, and on into step 1.
// - Step 1: flags_hi 0x4; after the slide, the grab 3244 (mode 2) and, with chance_roll(10), a weapon from
//   weapon_alloc: held by the slot, type rand_pool_next() / 250, holder the slot; types 0-1 set flags_hi
//   0x4000, any flags_hi 0x2000 (holding a weapon); step 2.
// - Step 2 waits for the grab's end: holding a weapon, the weapon's +1 = +0, then 3262 (flags_hi 0x4000) or
//   3261, else 3263 (empty-handed); mode 1; step 3.
// - Step 3: at the end anim_end_apply and state 1.
// Revenge: state_7D_crowd_weapon_grab_body (0x800E27B4). What differs: no weapon_release at step 0; the weapon
// is allocated and typed here (Revenge: weapon_pick_type(w, 1)); 32-byte weapon records at 0x800F1C20 (Revenge
// 48-byte objects at 0x800F98E0); other ids and bits.
void state_6F_crowd_weapon_grab_body() {
    // The original re-reads g_cur_wrestler2 (0x800F1670) at each use; no callee here changes it.
    Wrestler *w = g_cur_wrestler;
    switch (w->state_step) {
    case 0:
        w->flags_hi |= flags_hi::Busy;  // busy (the 64-bit OR leaves flags_lo as is)
        // g_opp_dist (f32) goes in a2, as o32 passes an f32 after an integer argument
        wrestler_set_anim(w, anim_pick(w, 1, mem_f32(A_OPP_DISTANCE)), 2);
        pair_scripted_place(w, nullptr);
        w->state_step = (s16)(w->state_step + 1);
        [[fallthrough]];
    case 1:
        w->flags_hi |= flags_hi::Busy;  // busy
        if (pair_slide_step(w, nullptr)) {
            wrestler_set_anim(w, 3244, 2);  // reaching into the crowd
            if (chance_roll(w, nullptr, 10)) {
                s8 weapon = weapon_alloc();
                if (weapon != -1) {
                    // g_cur_slot is not checked by the original (RDRAM tables here)
                    mem_w8(A_HELD_OBJECT + (s32)g_cur_slot, (u8)weapon);  // g_weapon_held[slot]
                    mem_w8(A_OBJECTS + 32 * (s32)weapon, (u8)(rand_pool_next() / 250));  // type 0-3
                    mem_w8(A_OBJECTS + 32 * (s32)weapon + 2, (u8)g_cur_slot);  // holder
                    if (mem_s8(A_OBJECTS + 32 * (s32)weapon) < 2)
                        w->flags_hi |= flags_hi::OneHandedWeapon;  // WEAPON_ALT (types 0-1)
                    w->flags_hi |= flags_hi::HoldingWeapon;        // holding a weapon
                }
            }
            w->state_step = (s16)(w->state_step + 1);
        }
        return;
    case 2: {
        if (w->anim_frames_left > 0)
            return;
        s16 anim;
        if (w->flags_hi & flags_hi::HoldingWeapon) {  // holding a weapon (flags_lo & 0 is tested too)
            s8 weapon = mem_s8(A_HELD_OBJECT + (s32)g_cur_slot);  // g_weapon_held[slot]
            u32 rec = A_OBJECTS + 32 * (s32)weapon;
            mem_w8(rec + 1, (u8)mem_s8(rec));
            if (w->flags_hi & flags_hi::OneHandedWeapon)  // WEAPON_ALT (flags_lo & 0 is tested too)
                anim = 3262;
            else
                anim = 3261;
            w->state_step = (s16)(w->state_step + 1);
        } else {
            anim = 3263;  // empty-handed
            w->state_step = (s16)(w->state_step + 1);
        }
        wrestler_set_anim(w, anim, 1);
        return;
    }
    case 3:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::Standing);  // 1
        return;
    default:
        return;
    }
}

}  // namespace wt
