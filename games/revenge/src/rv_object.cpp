// rv_object.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_object.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800E2230: where w's held object strikes from, out of its probe points.
// No Mercy: weapon_tip_point (0x80142730). The object is the slot's byte at 0x800F99A0 (No Mercy's
// held_obj); y is not the lowest probe but half the near-far distance, which is not returned; the middle
// is near + (far - near) * 0.5; no initial points.
// - The probe points: the object model record at 0x8007E010 (92 bytes each, count at +1, probes at
//   +0x2C, 12 bytes each, x negated).
// - The nearest to and farthest from w's point_120 (in xz) give the middle x / z, and half the distance
//   between them goes in out->y.
void weapon_tip_point(Wrestler *w, Vec3 *out) {
    // s8 per slot at 0x800F99A0: the object the wrestler holds
    s32 object_id = (s32)(s8)mem_u8(A_HELD_OBJECT + (u32)(s32)(s8)w->slot);
    u32 model = A_OBJ_MODELS + 92u * (u32)object_id;  // the object's model record
    // ? near_point and far_point x / z start uninitialized on the stack (sp+16 / sp+24, sp+32 / sp+40);
    // the decomp starts them at 0.
    Vec3 near_point = {0.0f, 1000.0f, 0.0f};  // y is the nearest distance (sp+20)
    Vec3 far_point = {0.0f, 0.0f, 0.0f};      // y is the farthest distance (sp+36)
    for (s16 k = 0; k < mem_s8(model + 1); k++) {
        u32 probe = model + 0x2C + 12u * (u32)(s32)k;
        Vec3 point;  // sp+48; y is not set (vec_xz_dist_angle reads x and z only)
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
    out->x = (f32)((f64)near_point.x + (f64)(far_point.x - near_point.x) * 0.5);
    out->z = (f32)((f64)near_point.z + (f64)(far_point.z - near_point.z) * 0.5);
    out->y = (f32)((f64)vec_xz_dist_angle(&near_point, &far_point, nullptr) * 0.5);
}

// N64 0x800E2A18: the first free object slot of 0-3 (type byte -1 at 0x800F98E0, 48 bytes each), or -1
// when there are no more free slots than wrestlers without a held object.
// No Mercy: object_free_slot (0x801409B8). Four slots, not six; no table slots; a free slot is given
// only while the free slots outnumber the wrestlers whose +0x02 is -1 (4 minus those with another value).
s8 object_free_slot() {
    s16 with_roster = 0;  // wrestlers whose +0x02 is not -1
    for (s16 i = 0; i < 4; i++) {
        if (g_wrestlers[i].roster_id != -1)
            with_roster++;
    }
    s16 free_count = 0;
    s16 first_free = -1;
    for (s16 j = 0; j < 4; j++) {
        // s8 type at the start of each 48-byte object record at 0x800F98E0
        if (mem_s8(A_OBJECTS + 48u * (u32)(s32)j) != -1)
            continue;
        if (first_free == -1)
            first_free = j;
        free_count++;
    }
    if (4 - with_roster < free_count)
        return (s8)first_free;
    return -1;
}

// N64 0x800A5E8C: handler of state 0x7D (crowd weapon grab): calls its body.
// No Mercy: state_8A_crowd_weapon_grab (0x8014310C). Revenge's handler is only a call to
// state_6F_crowd_weapon_body (0x800E27B4), which holds the code No Mercy's handler pairs with.
void state_7D_crowd_weapon_grab() {
    state_7D_crowd_weapon_grab_body();
}

// N64 0x800E27B4: state 0x7D, taking a weapon from the crowd; flags_hi 0x10 while in it.
// No Mercy: state_8A_crowd_weapon_grab (0x8014310C). What differs:
// - Step 0 clears the weapon flags (No Mercy drops a ladder only); the stand animation is
//   anim_pick(w, 1, word 0x800F9B0C).
// - Step 1: after the slide the grab 4098 and, with the chance (kind 10), weapon_pick_type(w, 1) at once (No
//   Mercy: zone-dependent grab animations at step 2 and the weapon at its end, by crowd type).
// - Step 2 waits for the grab's end: holding a weapon (flags_hi 0x10000) its object's +1 = +0, then
//   4116 (flags_hi 0x20000) or 4115, else 4117; step 3.
// - Step 3: at the end back to stand (No Mercy: move_event).
void state_7D_crowd_weapon_grab_body() {
    Wrestler *w = g_cur_wrestler;
    s16 step = w->state_step;
    switch (step) {
    case 0:
        w->flags_hi |= flags_hi::Busy;
        weapon_release(w);
        // the word at 0x800F9B0C passed in a2 (an f32 elsewhere, passed as its bits)
        wrestler_set_anim(w, anim_pick(w, 1, (s32)mem_u32(A_OPP_DISTANCE)), 2);
        pair_scripted_place(w, nullptr);
        w->state_step++;
        [[fallthrough]];
    case 1:
        w->flags_hi |= flags_hi::Busy;
        if (!pair_slide_step(w, nullptr))
            return;
        wrestler_set_anim(w, 4098, 2);
        if (chance_roll(w, nullptr, 10))
            weapon_pick_type(w, 1);
        w->state_step++;
        return;
    case 2: {
        if (w->anim_frames_left > 0)
            return;
        s32 anim;
        if (w->flags_hi & flags_hi::HoldingWeapon) {  // holding a weapon (flags_lo & 0 is tested too)
            // s8 per slot at 0x800F99A0: the wrestler's object; objects at 0x800F98E0, 48 bytes
            s8 object_id = mem_s8(A_HELD_OBJECT + (u32)(s32)(s8)g_cur_slot);
            u32 rec = A_OBJECTS + 48u * (u32)(s32)object_id;
            mem_w8(rec + 1, mem_u8(rec));
            anim = (w->flags_hi & flags_hi::OneHandedWeapon) ? 4116 : 4115;
            w->state_step++;
        } else {
            anim = 4117;
            w->state_step = (s16)(step + 1);
        }
        wrestler_set_anim(w, anim, 1);
        return;
    }
    case 3:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::Standing);
        return;
    default:
        return;
    }
}

// N64 0x80012364: poses loose object `obj` for holder `holder` (-1 loose) as type `type` (-1 or 13+ none).
// No Mercy: object_model_update (0x80024F84). Model records are 92 bytes (A_OBJ_MODELS); render nodes 220 bytes at
// 0x8005A3C0; only 13 types (0-12), each with its own bind / probe-count code (no probe table); a new type clears
// (or, for none, sets) the hide bit 0x80 of the node's display record; type 11 / 12 set a colour record instead of
// binding (12 picks one of 8 colours with rng_main, with no 0x800A98C0-style guard); the holder's node is
// 0x8006603C + 5060 * holder; the hand offset has three bands only (below 6, 6-10, 11+ zero).
// - A new type: clears the hide bit, binds the model and sets the probe count (+1) by type; none sets the hide bit
//   and stores -1. Then +0 = 0 and +3 = the type byte.
// - A new holder: holding hangs the node under the holder's hand node and clears the angles; a release takes the
//   angles from the old holder's model block (yaw +0x78 and +0x83C..+0x844, scaled to 4096ths) and the place
//   from the hand point (+0x20), and hands both back in `io` (x negated).
// - Same holder, loose and posed: the record takes the place and angles from `io`.
// - With a holder and a new type or holder: the hand offset by type.
// `io` is the callers' host struct { Vec3 pos; s32 angle[4]; } (28 bytes).
void object_model_update(s32 obj, s32 holder, s32 type, void *io) {
    s16 obj16 = (s16)obj;
    u32 node = 0x8005A3C0 + 220u * (u32)(s32)obj16;         // the object's render node (No Mercy's A_OBJ_NODES)
    u32 model = A_OBJ_MODELS + 92u * (u32)(s32)obj16;       // the object's model record
    f32 *io_pos = (f32 *)io;                                // io +0 / +4 / +8
    s32 *io_angle = io ? (s32 *)((u8 *)io + 12) : nullptr;  // io +12 .. +24
    s32 changed = 0;
    s32 type_byte = type;  // what +3 gets (the low byte of the argument, or -1)
    s16 type16 = (s16)type;
    if (type16 != mem_s8(model + 3)) {
        u32 disp = mem_u32(node + 20);  // the node's display record
        mem_w32(disp, mem_u32(disp) & ~0x80u);  // shown
        if ((u32)(s32)type16 < 13) {
            switch (type16) {  // jump table 0x8003B2D0
            case 0:
                node_bind_model_ex(node, 0x8005ADC8, mem_u32(0x8005ADC4), 0);
                mem_w8(model + 1, 2);
                break;
            case 1:
                node_bind_model_ex(node, 0x8005AFE8, mem_u32(0x8005AFE4), 0);
                mem_w8(model + 1, 2);
                break;
            case 2:
                node_bind_model_ex(node, 0x8005B070, mem_u32(0x8005B06C), 0);
                mem_w8(model + 1, 2);
                break;
            case 3:
                node_bind_model_ex(node, 0x8005AEB0, mem_u32(0x8005AEA8), 0);
                mem_w8(model + 1, 2);
                break;
            case 4:
                node_bind_model_ex(node, 0x8005AAE8, mem_u32(0x8005AAE0), 0);
                mem_w8(model + 1, 2);
                break;
            case 5:
                node_bind_model_ex(node, 0x8005AB48, mem_u32(0x8005AB40), 0);
                mem_w8(model + 1, 2);
                break;
            case 6:
                node_bind_model_ex(node, 0x8005ABA8, mem_u32(0x8005ABA0), 0);
                mem_w8(model + 1, 4);
                break;
            case 7:
                node_bind_model_ex(node, 0x8005AC30, mem_u32(0x8005AC2C), 0);
                mem_w8(model + 1, 4);
                break;
            case 8:
                node_bind_model_ex(node, 0x8005AD40, mem_u32(0x8005AD3C), 0);
                mem_w8(model + 1, 4);
                break;
            case 9:
                node_bind_model_ex(node, 0x8005AE50, mem_u32(0x8005AE4C), 0);
                mem_w8(model + 1, 4);
                break;
            case 10:
                node_bind_model_ex(node, 0x8005ACB8, mem_u32(0x8005ACB4), 0);
                mem_w8(model + 1, 4);
                break;
            case 11: {
                // ? 16-byte per-object records at 0x8005AAA0: +0xD a colour index, +0xE / +0xF cleared
                u32 colour_rec = 0x8005AAA0 + 16u * (u32)(s32)obj16;
                mem_w8(colour_rec + 0xD, 6);
                mem_w8(colour_rec + 0xE, 0);
                mem_w8(colour_rec + 0xF, 0);
                mem_w16(0x80070B14 + 2u * (u32)(s32)obj16, object_fx_colour(obj16));  // ? the object's 5551 colour
                mem_w8(model + 1, 0);
                break;
            }
            default: {  // 12
                s32 r = (s32)rng_main();
                u8 colour = mem_u8(0x80036E1C + (u32)(r % 8));  // u8[8]: the colour indices to pick from
                u32 colour_rec = 0x8005AAA0 + 16u * (u32)(s32)obj16;
                mem_w8(colour_rec + 0xE, 0);
                mem_w8(colour_rec + 0xF, 0);
                mem_w8(colour_rec + 0xD, colour);
                mem_w16(0x80070B14 + 2u * (u32)(s32)obj16, object_fx_colour(obj16));
                mem_w8(model + 1, 0);
                break;
            }
            }
        } else {
            mem_w8(model + 1, 0);
            disp = mem_u32(node + 20);
            mem_w32(disp, mem_u32(disp) | 0x80u);  // hidden
            type_byte = -1;
        }
        changed = 1;
        mem_w8(model + 0, 0);
        mem_w8(model + 3, (u8)type_byte);
    }

    s16 holder16 = (s16)holder;
    s8 prev_holder = mem_s8(model + 2);
    if (holder16 != prev_holder) {
        if (holder16 >= 0) {
            // The render node hangs under the holder's hand node.
            mem_w32(node + 0, 0x8006603C + 5060u * (u32)(s32)holder16);
            mem_w32(model + 0x1C, 0);
            mem_w32(model + 0x10, 0);
            mem_w32(model + 0x14, 0);
            mem_w32(model + 0x18, 0);
            changed = 1;
        } else {
            mem_w32(node + 0, 0);
            const f64 turn_scale = 11.377777777777778;  // f64 at 0x8003B308 (4096 / 360)
            u32 holder_model = A_MODELS + 2852u * (u32)(s32)mem_s8(model + 2);
            mem_w32(model + 0x1C, (u32)(s32)((f64)mem_f32(holder_model + 0x78) * turn_scale));
            mem_w32(model + 0x10, (u32)(s32)((f64)mem_f32(holder_model + 0x83C) * turn_scale));
            mem_w32(model + 0x14, (u32)(s32)((f64)mem_f32(holder_model + 0x840) * turn_scale));
            s32 angle_z = (s32)((f64)mem_f32(holder_model + 0x844) * turn_scale);
            mem_w32(model + 0x04, mem_u32(model + 0x20));
            mem_w32(model + 0x0C, mem_u32(model + 0x28));
            mem_w32(model + 0x08, mem_u32(model + 0x24));
            mem_w32(model + 0x18, (u32)angle_z);
            if (io) {
                io_pos[0] = -mem_f32(model + 0x04);
                io_pos[1] = mem_f32(model + 0x08);
                io_pos[2] = mem_f32(model + 0x0C);
                io_angle[0] = mem_s32(model + 0x10);
                io_angle[1] = mem_s32(model + 0x14);
                io_angle[2] = mem_s32(model + 0x18);
                io_angle[3] = mem_s32(model + 0x1C);
            }
        }
        mem_w8(model + 2, (u8)holder);
    } else if (prev_holder == -1 && mem_s8(model + 3) != -1 && io) {
        mem_wf32(model + 0x04, -io_pos[0]);
        mem_wf32(model + 0x08, io_pos[1]);
        mem_wf32(model + 0x0C, io_pos[2]);
        mem_w32(model + 0x10, (u32)io_angle[0]);
        mem_w32(model + 0x14, (u32)io_angle[1]);
        mem_w32(model + 0x18, (u32)io_angle[2]);
        mem_w32(model + 0x1C, (u32)io_angle[3]);
    }

    if (!(holder16 >= 0 && changed))
        return;
    s32 held_type = mem_s8(model + 3);
    if (held_type < 6) {
        mem_wf32(model + 0x04, -20.0f);
        mem_wf32(model + 0x08, -5.0f);
        mem_wf32(model + 0x0C, 30.0f);
    } else if (held_type < 11) {
        mem_wf32(model + 0x04, 10.0f);
        mem_wf32(model + 0x08, -5.0f);
        mem_wf32(model + 0x0C, 40.0f);
    } else {
        mem_w32(model + 0x04, 0);
        mem_w32(model + 0x08, 0);
        mem_w32(model + 0x0C, 0);
    }
}

}  // namespace revenge
