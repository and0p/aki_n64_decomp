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
// Revenge: weapon_mid_point (0x800E2230). No difference found besides the addresses (0x800F1CA0 / 0x800EBD40
// against 0x800F99A0 / 0x8007E010); the halves are divisions by 2.0 here (Revenge: * 0.5; the same result).
void weapon_mid_point(Wrestler *w, Vec3 *out) {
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
// - Step 0: flags_hi 0x4; the idle animation anim_pick(w, 1, A_OPP_DISTANCE) (mode 2);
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
        // A_OPP_DISTANCE (f32) goes in a2, as o32 passes an f32 after an integer argument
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

// N64 0x80091B80: builds the weapon models: four display lists (two of 2 parts from the meshes at 0x800E6400, two
// of 3 parts from 0x800E640C / 0x800E641C), then the 4 weapon nodes (0x800EB820, 220 bytes) bound to the first
// list and hidden, and their 92-byte records (0x800EBD40) cleared: no holder, no type, position 0. These are the
// lists weapon_models_free frees and weapon_model_set uses.
// Revenge: arena_props_build (0x80011BB4).
void weapon_models_build() {
    mem_w32(A_OBJ_TYPE0_LIST, scenery_object(A_OBJ_TYPE0_PARTS, 0x800E6400, 0x800E6404, 2));
    mem_w32(A_OBJ_TYPE1_LIST, scenery_object(A_OBJ_TYPE1_PARTS, 0x800E6400, 0x800E6408, 2));
    mem_w32(A_OBJ_TYPE2_LIST, scenery_object(A_OBJ_TYPE2_PARTS, 0x800E640C, 0x800E6414, 3));
    mem_w32(A_OBJ_TYPE3_LIST, scenery_object(A_OBJ_TYPE3_PARTS, 0x800E641C, 0x800E6424, 3));
    u32 node = A_OBJ_NODES;
    for (u32 model = A_OBJ_MODELS; model != A_HUD_CLOCK_NODES; model += 92) {
        node_init(node, 3, 0.0f, 0.0f, 0.0f);
        node_bind_model_ex(node, A_OBJ_TYPE0_PARTS, mem_u32(A_OBJ_TYPE0_LIST), 0);
        draw_list_add_unique(node);
        u32 display = mem_u32(node + 20);  // display record (+0x14)
        mem_w32(display, mem_u32(display) | node_display::Hidden);
        mem_w8(model + 0, 0);
        mem_w8(model + 3, 0xFF);  // s8 -1: the type weapon_model_set compares with
        mem_w8(model + 2, 0xFF);  // s8 -1
        mem_w32(model + 16, 0);
        mem_w32(model + 20, 0);
        mem_w32(model + 24, 0);
        mem_wf32(model + 4, 0.0f);
        mem_wf32(model + 8, 0.0f);
        mem_wf32(model + 12, 0.0f);
        node += 220;
    }
}

// N64 0x80091DA8: sets weapon object `weapon`'s model by its type (0-3; anything else hides it) and attaches it to
// the holder's hand node or leaves it on the floor at its last world position (or at `pose`).
// - The model record is 0x800EBD40 + 92 x weapon (s8 +1 probe count, s8 +2 holder, s8 +3 type, f32 +4/+8/+12
//   position, s32 +16/+20/+24 rotation and +28 yaw in 4096ths of a turn, f32 +32/+36/+40 world position from
//   weapons_draw); its render node 0x800EB820 + 220 x weapon (+0 the parent node, +20 the display record).
// - `pose` is an RDRAM record (f32 x, y, z, s32 three angles) or 0.
// - A new type: shows the node, binds the type's model (node_bind_model_ex with the parts at 0x800EBB98 / 0x800EBBF0 /
//   0x800EBC48 / 0x800EBCC8 and the list pointer 8 bytes before each) and sets the probe count
//   (2, 2, 4, 4); another type: count 0, node hidden, type -1. The type is stored.
// - A new holder >= 0: parent = the holder's model node 17 (A_MODEL_NODES + 23 x 220 x holder + 17 x 220), angles 0.
//   A new holder < 0 (dropped): no parent, the angles from the old holder's joints (joint 0 +0x78 as the yaw, joint
//   17's rotation, degrees x 4096 / 360 in f64), the position from the world position with x negated. The holder is
//   stored.
// - The same holder, both -1, a model, and `pose` given: the position (x negated) and angles from `pose`.
// - Holder >= 0 and anything changed: the in-hand offset by type: (-20, -5, 30) for 0 and 1, (10, -5, 40) for 2
//   and 3.
// Revenge: object_model_update (0x80012364).
void weapon_model_set(s16 weapon, s16 holder, s16 type, u32 pose) {
    u32 model = A_OBJ_MODELS + 92 * (s32)weapon;  // the weapon's model record
    s32 changed = 0;
    if (type != mem_s8(model + 3)) {
        u32 node = A_OBJ_NODES + 220 * (s32)weapon;  // the weapon's render node
        u32 display = mem_u32(node + 20);
        mem_w32(display, mem_u32(display) & ~(u32)node_display::Hidden);  // shown
        switch (type) {
        case 0:
            node_bind_model_ex(node, A_OBJ_TYPE0_PARTS, mem_u32(A_OBJ_TYPE0_LIST), 0);
            mem_w8(model + 1, 2);  // probe points
            break;
        case 1:
            node_bind_model_ex(node, A_OBJ_TYPE1_PARTS, mem_u32(A_OBJ_TYPE1_LIST), 0);
            mem_w8(model + 1, 2);
            break;
        case 2:
            node_bind_model_ex(node, A_OBJ_TYPE2_PARTS, mem_u32(A_OBJ_TYPE2_LIST), 0);
            mem_w8(model + 1, 4);
            break;
        case 3:
            node_bind_model_ex(node, A_OBJ_TYPE3_PARTS, mem_u32(A_OBJ_TYPE3_LIST), 0);
            mem_w8(model + 1, 4);
            break;
        default:
            mem_w8(model + 1, 0);
            display = mem_u32(node + 20);
            mem_w32(display, mem_u32(display) | node_display::Hidden);
            type = -1;
            break;
        }
        mem_w8(model + 3, (u8)type);
        changed = 1;
    }
    s8 old_holder = mem_s8(model + 2);
    if (holder != old_holder) {
        u32 node = A_OBJ_NODES + 220 * (s32)weapon;
        if (holder >= 0) {
            // Parent: the holder's model node 17 (the hand).
            mem_w32(node + 0, A_MODEL_NODES + 5060 * (s32)holder + 3740);
            mem_w32(model + 28, 0);
            mem_w32(model + 16, 0);
            mem_w32(model + 20, 0);
            mem_w32(model + 24, 0);
            changed = 1;
        } else {
            mem_w32(node + 0, 0);  // no parent
            // The old holder's joint records (0x7C each, 23 per slot).
            u32 joints = A_MODEL_JOINTS + 2852 * (s32)mem_s8(model + 2);
            // ? joint 0 +0x78 is taken as the yaw; joint 17 +0/+4/+8 is the hand's rotation (degrees).
            mem_w32(model + 28, (u32)(s32)((f64)mem_f32(joints + 120) * 4096.0 / 360.0));
            mem_w32(model + 16, (u32)(s32)((f64)mem_f32(joints + 2108) * 4096.0 / 360.0));
            mem_wf32(model + 8, mem_f32(model + 36));
            mem_wf32(model + 12, mem_f32(model + 40));
            mem_w32(model + 20, (u32)(s32)((f64)mem_f32(joints + 2112) * 4096.0 / 360.0));
            mem_wf32(model + 4, -mem_f32(model + 32));
            mem_w32(model + 24, (u32)(s32)((f64)mem_f32(joints + 2116) * 4096.0 / 360.0));
        }
        mem_w8(model + 2, (u8)holder);
    } else if (old_holder == -1 && mem_s8(model + 3) != -1 && pose != 0) {
        mem_wf32(model + 4, -mem_f32(pose + 0));
        mem_wf32(model + 8, mem_f32(pose + 4));
        mem_wf32(model + 12, mem_f32(pose + 8));
        mem_w32(model + 16, mem_u32(pose + 12));
        mem_w32(model + 20, mem_u32(pose + 16));
        mem_w32(model + 24, mem_u32(pose + 20));
    }
    if (holder < 0)
        return;
    if (changed == 0)
        return;
    // The offset in the hand, by type.
    switch (mem_s8(model + 3)) {
    case 0:
        mem_wf32(model + 4, -20.0f);
        mem_wf32(model + 8, -5.0f);
        mem_wf32(model + 12, 30.0f);
        break;
    case 1:
        mem_wf32(model + 4, -20.0f);
        mem_wf32(model + 8, -5.0f);
        mem_wf32(model + 12, 30.0f);
        break;
    case 2:
        mem_wf32(model + 4, 10.0f);
        mem_wf32(model + 8, -5.0f);
        mem_wf32(model + 12, 40.0f);
        break;
    case 3:
        mem_wf32(model + 4, 10.0f);
        mem_wf32(model + 8, -5.0f);
        mem_wf32(model + 12, 40.0f);
        break;
    }
}

// N64 0x800D7DC0: match start: resets the four weapon objects (32 bytes each at A_OBJECTS): the type (+0), shown
// type (+1) and holder (+2) to -1, the byte +3 to 0, the position floats (+4, +0xC, +8)
// to 0.0 and the words +0x10, +0x18,
// +0x14, +0x1C to 0.
// Revenge: objects_match_init (0x800E1AD8). The records are 32 bytes (48 there); +4 / +0xC / +8 are stored as
// floats (swc1 of 0.0), the rest as words, in the same order.
void objects_match_init() {
    for (s16 i = 0; i < 4; i++) {
        u32 rec = A_OBJECTS + 32u * (u32)(s32)i;
        mem_w8(rec + 0, 0xFF);
        mem_w8(rec + 1, 0xFF);
        mem_w8(rec + 2, 0xFF);
        mem_w8(rec + 3, 0);
        mem_wf32(rec + 0x04, 0.0f);
        mem_wf32(rec + 0x0C, 0.0f);
        mem_wf32(rec + 0x08, 0.0f);
        mem_w32(rec + 0x10, 0);
        mem_w32(rec + 0x18, 0);
        mem_w32(rec + 0x14, 0);
        mem_w32(rec + 0x1C, 0);
    }
}

// N64 0x800D8094: when w holds a weapon (flags_hi 0x2000), drops it.
// - Clears flags_hi 0x6000.
// - Frees the weapon from its holder (byte +2 = -1) and updates its model.
// - Copies the 28-byte hand record of that weapon (0x800EBD40 + weapon * 92 + 4) into the weapon from +4.
// - Sets its byte +3 bit 0x1 (falling).
// Revenge: weapon_release (0x800E212C).
void weapon_drop(Wrestler *w) {
    // The flag pair is tested as one 64-bit mask; its flags_lo half is 0.
    if (!(w->flags_hi & flags_hi::HoldingWeapon))  // holding a weapon
        return;
    w->flags_hi &= (u32)~(flags_hi::HoldingWeapon | flags_hi::OneHandedWeapon);  // flags_lo ANDed with -1, unchanged
    // 0x800F1CA0: s8 per slot, the weapon each wrestler holds (g_weapon_held).
    s8 weapon = mem_s8(A_HELD_OBJECT + (u32)(s32)w->slot);  // sp+31
    mem_w8(A_OBJECTS + (u32)((s32)weapon << 5) + 2, (u8)-1);  // no holder
    {
        u32 rec = A_OBJECTS + (u32)((s32)weapon << 5);
        weapon_model_set(weapon, mem_s8(rec + 2), mem_s8(rec + 1), rec + 4);
    }
    // 0x800EBD40: 92-byte records per weapon; 7 words from +4 copied to the weapon's +4.
    u32 from = A_OBJ_MODELS + (u32)((s32)weapon * 92) + 4;
    u32 to = A_OBJECTS + (u32)((s32)weapon << 5) + 4;
    for (u32 k = 0; k < 28; k += 4)
        mem_w32(to + k, mem_u32(from + k));
    u32 rec = A_OBJECTS + (u32)((s32)weapon << 5);
    mem_w8(rec + 3, (u8)(mem_u8(rec + 3) | object_flags::Falling));  // lbu: falling
}

// N64 0x800D8980: a free weapon slot (byte +0 of the record is -1), the first one, but only when more weapon
// slots are free than 4 minus the number of wrestlers in the match (roster_id != -1); else -1.
// Revenge: object_free_slot (0x800E2A18).
s8 weapon_alloc() {
    s16 wrestler_count = 0;  // sp+6
    for (s16 i = 0; i < 4; i++) {  // sp+0
        if (g_wrestlers[i].roster_id != -1)
            wrestler_count = (s16)(wrestler_count + 1);
    }
    s16 free_count = 0;   // sp+4
    s16 first_free = -1;  // sp+2
    for (s16 i = 0; i < 4; i++) {
        if (mem_s8(A_OBJECTS + (u32)((s32)i << 5)) == -1) {  // lb +0
            free_count = (s16)(free_count + 1);
            if (first_free == -1)
                first_free = i;
        }
    }
    if (4 - wrestler_count < free_count)
        return (s8)first_free;  // lb of the halfword's low byte
    return -1;
}

// N64 0x800921D0: places the four weapon objects in use (model records 0x800EBD40, 92 bytes; render nodes
// 0x800EB820, 220 bytes) and sets each node's byte +24 (? the lighting zone the node is drawn with).
// - Skips a record whose type (s8 +3) is -1.
// - Local matrix (node +28) = rotate_xyz(+16, +20, +24) x rotate_y(+28), the s32 angles x 360 / 4096 (f64
//   0.087890625), translated to (+4, +8, +12); node_tree_update; the world origin of the node's world matrix
//   (node +92) goes to +32/+36/+40.
// - With a type, each probe point k < count (s8 +1) at (x, 0, z) from the s8 tables 0x800E63E0 / 0x800E63F0 [type x 4
//   + k] is transformed into +44 + 12k.
// - Held (s8 +2 >= 0): byte +24 copied from the holder's model node 17. On the floor, from the last point transformed
//   (the last probe, or the origin): at height >= 90 within |x|, |z| < 230 (the ring) 4; at height >= 90 within the
//   apron square (point_in_ring_area, |x|, |z| < 280) 5 if the table word 0x80058810 by quadrant ((x + z < 0) x 2 |
//   (x - z < 0)) is not 0, else 1; elsewhere the table word itself (its low byte).
void weapons_draw() {
    for (s32 i = 0; i < 4; i++) {
        u32 model = A_OBJ_MODELS + 92 * i;  // the weapon's model record
        if (mem_s8(model + 3) == -1)
            continue;
        u32 node = A_OBJ_NODES + 220 * i;  // its render node
        s16 holder = mem_s8(model + 2);
        f32 rotation[16];  // sp+200
        f32 yaw[16];       // sp+264
        // 0x800E6850: f64 0.087890625 (360 / 4096)
        mtx_rotate_joint(rotation, (f32)((f64)mem_s32(model + 16) * 0.087890625),
                       (f32)((f64)mem_s32(model + 20) * 0.087890625), (f32)((f64)mem_s32(model + 24) * 0.087890625));
        mtx_rotate_y(yaw, (f32)((f64)mem_s32(model + 28) * 0.087890625));
        // The original multiplies straight into node + 28 and sets the translation there; the host builds the
        // matrix in a local and copies it in.
        f32 local[16];
        mtx_mul(rotation, yaw, local);
        mtx_set_translation(local, mem_f32(model + 4), mem_f32(model + 8), mem_f32(model + 12));
        for (u32 k = 0; k < 16; k++)
            mem_wf32(node + 28 + 4 * k, local[k]);
        node_tree_update(node);
        u32 point = model + 32;  // the last point transformed (s4)
        mtx_mul_point(node + 92, 0.0f, 0.0f, 0.0f, model + 32, model + 36, model + 40);
        if (mem_s8(model + 3) != -1) {
            for (s32 k = 0; k < mem_s8(model + 1); k++) {
                s32 probe = mem_s8(model + 3) * 4 + k;
                point = model + 44 + 12 * k;
                // s8 probe x / z per type (4 each) at 0x800E63E0 / 0x800E63F0
                mtx_mul_point(node + 92, (f32)mem_s8(0x800E63E0 + probe), 0.0f, (f32)mem_s8(0x800E63F0 + probe),
                              point, point + 4, point + 8);
            }
        }
        if (mem_s8(model + 2) >= 0) {
            // The holder's model node 17, byte +24.
            mem_w8(node + 24, mem_u8(A_MODEL_NODES + 5060 * (s32)holder + 3764));
            continue;
        }
        f32 x = mem_f32(point + 0);
        f32 y = mem_f32(point + 4);
        f32 z = mem_f32(point + 8);
        // 0x800E6848: f64 90.0 (the mat height)
        // |x| and |z| are the inline abs.s (not a call to absf).
        if (90.0 <= (f64)y && (x < 0.0f ? -x : x) < 230.0f && (z < 0.0f ? -z : z) < 230.0f) {
            mem_w8(node + 24, 4);  // in the ring
        } else if (90.0 <= (f64)y && point_in_ring_area(x, z) != 0) {
            s32 quadrant = ((f64)(x + z) < 0.0 ? 1 : 0) << 1 | ((f64)(x - z) < 0.0 ? 1 : 0);
            if (ring_side_draw_mode(quadrant) != 0)
                mem_w8(node + 24, 5);
            else
                mem_w8(node + 24, 1);
        } else {
            s32 quadrant = ((f64)(x + z) < 0.0 ? 1 : 0) << 1 | ((f64)(x - z) < 0.0 ? 1 : 0);
            mem_w8(node + 24, (u8)ring_side_draw_mode(quadrant));
        }
    }
}

// N64 0x800D8028: every frame, for each of the four weapon objects (32 bytes at A_OBJECTS): weapon_model_set
// with its index, byte +2 (the holder), byte +1 and its record from +4.
// Revenge: objects_cleanup (0x800E1E08).
void weapons_update_models() {
    for (s16 i = 0; i < 4; i++) {
        u32 rec = A_OBJECTS + (u32)((s32)i << 5);
        weapon_model_set(i, mem_s8(rec + 2), mem_s8(rec + 1), rec + 4);
    }
}
}  // namespace wt
