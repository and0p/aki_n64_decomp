// wm_object.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_object.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x8014C540: the first free object slot of 0-3 (type byte -1 in the 48-byte object records at
// 0x80166D90), but only while more slots are free than wrestlers have +0x02 == -1; otherwise -1.
// No Mercy: object_free_slot (0x801409B8). Different:
// - Four 48-byte object records (No Mercy six of 180 bytes).
// - No slots 4 and 5 kept for the ring steps / arena 24 boxes; instead it counts the wrestlers whose s16 +0x02
//   is not -1 (n) and the free slots (f), and returns the first free slot only when f > 4 - n.
s8 object_free_slot() {
    s16 busy = 0;  // wrestlers with +0x02 != -1
    for (s16 i = 0; i < 4; i++) {
        if (g_wrestlers[i].roster_id != -1)
            busy++;
    }
    s16 free_count = 0;
    s16 first_free = -1;
    for (s16 j = 0; j < 4; j++) {
        if (mem_s8(A_OBJECTS + 48u * (u32)j) == -1) {  // object type (No Mercy A_OBJECTS +0, 180-byte records)
            free_count++;
            if (first_free == -1)
                first_free = j;
        }
    }
    if (4 - busy < free_count)
        return (s8)first_free;
    return -1;
}

// N64 0x800F42B0: state 0x95, taking a weapon from the crowd: the handler only passes the context block (0x801588F0)
// to its worker (0x8014C36C, state_95_crowd_weapon_grab_body).
// No Mercy: state_8A_crowd_weapon_grab (0x8014310C). The body is not here: it is the worker 0x8014C36C.
void state_95_crowd_weapon_grab() {
    state_95_crowd_weapon_grab_body(A_CUR_SLOT);  // the context block at 0x801588F0
}

// N64 0x800210A0: poses object `obj` (0-3) for holder `holder` (-1 loose) as type `type` (-1 or 23+ none).
// No Mercy: object_model_update (0x80024F84). Different:
// - Types run 0-22 (No Mercy 0-32). A new type is bound inline instead of through a helper: the render node's
//   draw record (node +20) word 0 loses bit 0x80 (shown), the probe count comes from 0x80047CB0 by type; types
//   0-20 bind their model with node_bind_model_ex(node, 0x80047E28[type], 0x8007D840[type], 0); 21 and 22 set the
//   effect bytes of 0x8007E670 + 1544 x obj (+1 = 6, or 0x80047E12 for 22, which also sets 0x8007F9A0[obj] = 2;
//   +2 = +3 = 0) and store object_fx_colour5551(obj) to the s16 at 0x800974B8 + 2 x obj. No debris pick
//   (rng_main) here. No type (23+) sets bit 0x80 (hidden).
// - The holder's hand node is 0x800892FC + 5500 x holder; the holder's model block is 2480 bytes.
// - Hand offsets by type: below 17 (-20, -5, 30); 17-20 (10, -5, 40); 21 and up (0, 0, 0).
// - `io` is the caller's pose block (a position, then four s32 angles), as before.
void object_model_update(s32 obj, s32 holder, s32 type, void *io) {
    f32 *io_pos = (f32 *)io;                                     // io +0 / +4 / +8: x, y, z
    s32 *io_angle = io ? (s32 *)((u8 *)io + 12) : nullptr;      // io +12 .. +24: the four angles
    s16 o = (s16)obj;
    u32 node = 0x8007D4D0 + 220u * (u32)(s32)o;                 // the object's render node (No Mercy A_OBJ_NODES)
    u32 model = A_OBJ_MODELS + 92u * (u32)(s32)o;               // the object's 92-byte model record
    s16 pose_type = (s16)type;
    s32 stored_type = type;  // what goes to +3 (sb of the argument, or -1)
    bool changed = false;
    if (pose_type != mem_s8(model + 3)) {
        if ((u16)type < 23) {
            u32 rec = mem_u32(node + 20);  // the node's draw record
            mem_w32(rec, mem_u32(rec) & ~0x80u);  // shown
            mem_w8(model + 1, mem_u8(0x80047CB0 + (u32)(s32)pose_type));  // probe count by type
            if (pose_type < 21) {
                // the model by type (No Mercy's node_bind_model_ex, left to the renderer there)
                node_bind_model_ex(node, mem_u32(0x80047E28 + 4u * (u32)(s32)pose_type),
                              mem_u32(0x8007D840 + 4u * (u32)(s32)pose_type), 0);
            } else {
                u32 fx = 0x8007E670 + 1544u * (u32)(s32)o;  // the object's effect record (1544 bytes)
                if (pose_type == 21) {
                    mem_w8(fx + 1, 6);
                    mem_w8(fx + 2, 0);
                    mem_w8(fx + 3, 0);
                } else {
                    mem_w8(0x8007F9A0 + (u32)(s32)o, 2);  // ? a per-object byte, set for type 22 only
                    u8 kind = mem_u8(0x80047E12);         // ? the effect kind type 22 uses
                    mem_w8(fx + 2, 0);
                    mem_w8(fx + 3, 0);
                    mem_w8(fx + 1, kind);
                }
                mem_w16(0x800974B8 + 2u * (u32)(s32)o, object_fx_colour5551(o));  // the object's effect colour
            }
        } else {
            mem_w8(model + 1, 0);
            u32 rec = mem_u32(node + 20);
            stored_type = -1;
            mem_w32(rec, mem_u32(rec) | 0x80u);  // hidden
        }
        changed = true;
        mem_w8(model + 0, 0);
        mem_w8(model + 3, (u8)stored_type);
    }
    s16 pose_holder = (s16)holder;
    s8 prev_holder = mem_s8(model + 2);
    if (pose_holder != prev_holder) {
        if (pose_holder >= 0) {
            // The render node hangs under the holder's hand node (node 17 of its tree).
            mem_w32(node + 0, 0x800892FC + 5500u * (u32)(s32)pose_holder);
            mem_w32(model + 0x1C, 0);
            mem_w32(model + 0x10, 0);
            mem_w32(model + 0x14, 0);
            mem_w32(model + 0x18, 0);
            changed = true;
        } else {
            mem_w32(node + 0, 0);
            const f64 turn_scale = 11.377777777777778;  // 0x8004AE90: 4096 / 360
            u32 holder_model = A_MODELS + 2480u * (u32)(s32)mem_s8(model + 2);
            mem_w32(model + 0x1C, (u32)(s32)((f64)mem_f32(holder_model + 0x78) * turn_scale));
            holder_model = A_MODELS + 2480u * (u32)(s32)mem_s8(model + 2);
            mem_w32(model + 0x10, (u32)(s32)((f64)mem_f32(holder_model + 0x83C) * turn_scale));
            holder_model = A_MODELS + 2480u * (u32)(s32)mem_s8(model + 2);
            mem_w32(model + 0x14, (u32)(s32)((f64)mem_f32(holder_model + 0x840) * turn_scale));
            holder_model = A_MODELS + 2480u * (u32)(s32)mem_s8(model + 2);
            f64 angle_z = (f64)mem_f32(holder_model + 0x844) * turn_scale;
            u32 px = mem_u32(model + 0x20), pz = mem_u32(model + 0x28), py = mem_u32(model + 0x24);
            mem_w32(model + 0x04, px);  // the place: the hand point (origin) worked out by objects_draw
            mem_w32(model + 0x0C, pz);
            mem_w32(model + 0x08, py);
            mem_w32(model + 0x18, (u32)(s32)angle_z);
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
    if (!(pose_holder >= 0 && changed))
        return;
    s32 held_type = mem_s8(model + 3);
    if (held_type < 17) {
        mem_wf32(model + 0x04, -20.0f);
        mem_wf32(model + 0x08, -5.0f);
        mem_wf32(model + 0x0C, 30.0f);
    } else if (held_type < 21) {
        mem_wf32(model + 0x04, 10.0f);
        mem_wf32(model + 0x08, -5.0f);
        mem_wf32(model + 0x0C, 40.0f);
    } else {
        mem_w32(model + 0x04, 0);
        mem_w32(model + 0x08, 0);
        mem_w32(model + 0x0C, 0);
    }
}

// No N64 address of its own (shared with wm_main_objects_draw.cpp). Stores a 4x4 f32 matrix built in a host array to where the original builds
// it in RDRAM (a render node's +28), after the matrix builders that take a host pointer.
void objects_draw_mtx_store(u32 addr, const f32 *m) {
    for (u32 k = 0; k < 16; k++)
        mem_wf32(addr + 4 * k, m[k]);
}

// N64 0x8014B4D0: gives w a weapon (the crowd weapon grab, how 1): a free object slot (object_free_slot; 0
// returned without one) becomes w's held object (the per-slot byte table 0x80166E50, weapon_flags 0x01), its
// 48-byte record (0x80166D90) taking a kind and w's slot (+2). Returns 1 when it gave one.
// - how 0x04: the kind from the 2-byte table at 0x8014F25F by attrs +8 (0 returned when attrs +8 is 0).
// - Else with a signature weapon (attrs +9) on an 80% roll (chance_check 800) the table at 0x8014F28D by attrs +9.
// - Else one of 8 from the table at 0x8014F27D (rand_pool_next % 8).
// - A kind below 17 also sets weapon_flags 0x02; how 0x02 copies the kind to +1.
// No Mercy: weapon_pick_type (0x80140694).
s32 weapon_pick_type(Wrestler *w, s32 how) {
    if ((how & 0x4) && mem_s8(w->attrs + offsetof(WrestlerAttrs, own_weapon)) == 0)
        return 0;
    s8 slot = object_free_slot();
    if (slot == -1)
        return 0;
    w->weapon_flags |= weapon_flags::HoldingWeapon;
    mem_w8(A_HELD_OBJECT + (u32)(s32)w->slot, (u8)slot);  // the slot's held object
    u8 kind;
    if (how & 0x4) {
        kind = mem_u8(0x8014F25F + (u32)(2 * (s32)mem_s8(w->attrs + offsetof(WrestlerAttrs, own_weapon))));  // its own weapon's kind (NM 0x8014E05B)
    } else if (mem_s8(w->attrs + offsetof(WrestlerAttrs, signature_weapon)) != 0 && (s8)chance_check(800) != 0) {
        kind = mem_u8(0x8014F28D + (u32)(2 * (s32)mem_s8(w->attrs + offsetof(WrestlerAttrs, signature_weapon))));  // the wrestler's signature weapon
    } else {
        s16 roll = (s16)rand_pool_next();
        s16 pick = (s16)(roll % 8);
        kind = mem_u8(0x8014F27D + (u32)((s32)pick * 2));  // sll 16 / sra 15  // the crowd kinds (No Mercy g_crowd_weapon_types)
    }
    u32 obj = A_OBJECTS + 48u * (u32)(s32)slot;  // the object records (No Mercy's A_OBJECTS)
    mem_w8(obj + 0, kind);
    if ((s8)kind < 17)
        w->weapon_flags |= weapon_flags::WeaponKindBelow17;
    mem_w8(obj + 2, (u8)w->slot);  // the holder
    if (how & 0x2)
        mem_w8(obj + 1, mem_u8(obj + 0));
    return 1;
}

// N64 0x8014BC98: w drops its held weapon (weapon_flags 0x01; No Mercy's weapon_release): weapon_flags 0x03 off, the
// object loose (holder -1, posed in place by object_model_update), then falling (flags +3 0x01; 0x09 when w
// is at place_action_flags 0x08, to the ring's floor).
// No Mercy: weapon_release (0x80141880).
void weapon_release(Wrestler *w) {
    u8 weapon_flags = w->weapon_flags;
    if (!(weapon_flags & weapon_flags::HoldingWeapon))
        return;
    w->weapon_flags = weapon_flags & (u8)~(weapon_flags::HoldingWeapon | weapon_flags::WeaponKindBelow17);
    s8 object = mem_s8(A_HELD_OBJECT + (u32)(s32)w->slot);  // the slot's held object
    // ? the object index is not checked (-1 would reach record -1)
    u32 obj = A_OBJECTS + (u32)(48 * (s32)object);
    mem_w8(obj + 2, 0xFF);
    object_model_update_at(object, -1, mem_s8(obj + 1), obj + 4);
    u8 record_flags = mem_u8(obj + 3);
    mem_w8(obj + 3, record_flags | object_flags::Falling);
    if (w->place_action_flags & place_action_flags::InRing)
        mem_w8(obj + 3, record_flags | (object_flags::Falling | object_flags::InRing));
}

// N64 0x8014BD58: where w's held weapon strikes from: of the probe points of its model record (0x8009F128,
// 92 bytes an object: the s8 count at +1, 12-byte points from +0x2C, x negated) the nearest to and farthest
// from w's point_120 (vec_xz_offset's distance) give the midpoint in `out`. Returns half the distance
// between those two (the reach).
// No Mercy: weapon_mid_point (0x80142730).
f32 weapon_mid_point(Wrestler *w, Vec3 *out) {
    s32 object = mem_s8(A_HELD_OBJECT + (u32)(s32)w->slot);  // the slot's held object
    u32 model = A_OBJ_MODELS + (u32)(92 * object);
    f32 near_dist = 1000.0f;
    f32 far_dist = 0.0f;
    // ? the original leaves both points unset (stack) when no probe is nearer than 1000 / farther than 0
    Vec3 near_point = {0.0f, 0.0f, 0.0f};  // sp+16
    Vec3 far_point = {0.0f, 0.0f, 0.0f};   // sp+32
    for (s16 k = 0; k < mem_s8(model + 1); k++) {
        u32 probe = model + 0x2C + 12u * (u32)(s32)k;
        Vec3 point;  // sp+48
        point.x = -mem_f32(probe + 0);
        point.z = mem_f32(probe + 8);
        point.y = mem_f32(probe + 4);
        f32 dist = vec_xz_offset(&w->point_120, &point, nullptr);
        if (dist < near_dist) {
            near_dist = dist;
            near_point = point;
        }
        if (far_dist < dist) {
            far_dist = dist;
            far_point = point;
        }
    }
    out->x = (f32)((f64)near_point.x + (f64)(far_point.x - near_point.x) * 0.5);
    out->z = (f32)((f64)near_point.z + (f64)(far_point.z - near_point.z) * 0.5);
    out->y = (f32)((f64)near_point.y + (f64)(far_point.y - near_point.y) * 0.5);
    return (f32)((f64)vec_xz_offset(&near_point, &far_point, nullptr) * 0.5);
}

// N64 0x8014C36C: state 0x95's worker (takes the context block 0x801588F0): taking a weapon from the crowd.
// - Step 0: place_action_flags 0x01; any held weapon dropped (weapon_release); the stand set's 1 (anim_pick 1, mode 2)
//   and the scripted slide (pair_scripted_place); step + 1, then on into step 1.
// - Step 1: place_action_flags 0x01; when the slide ends, the grab 6205 (mode 2) and, with weapon luck (attrs +6)
//   and the chance (chance_roll 10), the weapon (weapon_pick_type 1); step + 1.
// - Step 2: at the animation's end, with a weapon its kind +0 copied to +1 and 6207 (6208 with weapon_flags
//   0x02), else 6206 (mode 1); step + 1.
// - Step 3: at the animation's end anim_end_apply and stand (0x01).
// No Mercy: state_8A_crowd_weapon_grab (0x8014310C).
void state_95_crowd_weapon_grab_body(u32 ctx) {
    Wrestler *w = g_cur_wrestler;  // ctx +0x08
    switch (w->state_step) {
    case 0:
        w->place_action_flags |= place_action_flags::Busy;
        weapon_release(g_cur_wrestler);  // drop the weapon (No Mercy weapon_release)
        wrestler_set_anim(g_cur_wrestler, anim_pick(ctx, 1, 0), 2);
        pair_scripted_place(g_cur_wrestler, nullptr, 0);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        g_cur_wrestler->place_action_flags |= place_action_flags::Busy;
        if ((s8)pair_slide_step(g_cur_wrestler, nullptr) == 0)
            return;
        wrestler_set_anim(g_cur_wrestler, 6205, 2);
        if (mem_s8(g_cur_wrestler->attrs + offsetof(WrestlerAttrs, weapon_luck)) != 0 && (s8)chance_roll(g_cur_wrestler, nullptr, 10) != 0)
            weapon_pick_type(g_cur_wrestler, 1);
        g_cur_wrestler->state_step++;
        return;
    case 2: {
        if (w->anim_frames_left > 0)
            return;
        s32 anim;
        if (w->weapon_flags & weapon_flags::HoldingWeapon) {
            s8 object = mem_s8(A_HELD_OBJECT + (u32)(s32)g_cur_slot);  // ctx +0: the slot's held object
            u32 obj = A_OBJECTS + (u32)(48 * (s32)object);
            mem_w8(obj + 1, mem_u8(obj + 0));
            anim = (g_cur_wrestler->weapon_flags & weapon_flags::WeaponKindBelow17) ? 6208 : 6207;
        } else {
            anim = 6206;
        }
        wrestler_set_anim(g_cur_wrestler, anim, 1);
        g_cur_wrestler->state_step++;
        return;
    }
    case 3:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(g_cur_wrestler, state::Standing);  // stand (0x01)
        return;
    default:
        return;
    }
}

// N64 0x8014B678: empties the four 48-byte object records at 0x80166D90: kind bytes +0 / +1 and the
// holder +2 -1, flags +3 0, the position (+4 / +8 / +0xC) and the four angle words (+0x10 .. +0x1C) 0.
// No Mercy: objects_match_init (0x8014012C). Medium confidence.
void objects_clear_all() {
    for (s16 i = 0; i < 4; i++) {
        u32 obj = A_OBJECTS + 48u * (u32)(s32)i;
        mem_w8(obj + 0, 0xFF);
        mem_w8(obj + 1, 0xFF);
        mem_w8(obj + 2, 0xFF);
        mem_w8(obj + 3, 0);
        mem_w32(obj + 0x04, 0);
        mem_w32(obj + 0x0C, 0);
        mem_w32(obj + 0x08, 0);
        mem_w32(obj + 0x10, 0);
        mem_w32(obj + 0x18, 0);
        mem_w32(obj + 0x14, 0);
        mem_w32(obj + 0x1C, 0);
    }
}

// N64 0x8014B73C: every object's frame (the four 48-byte records at 0x80166D90), by its flags byte +3:
// - 0x01 (dropped): falls 10 a frame; below the floor (90 with 0x08, the ring; else 0) it is gone (kind,
//   holder -1, flags 0).
// - 0x02 / 0x04 (thrown): moves along the angle +0x1C by the speed +0x20 (vec_from_angle), up by +0x28;
//   the speed changes by +0x24 and the rise by +0x2C, each kept at 1.0 or more.
// No Mercy: objects_update (0x80140A84).
void objects_update() {
    for (s16 i = 0; i < 4; i++) {
        u32 obj = A_OBJECTS + 48u * (u32)(s32)i;
        if (mem_u8(obj + 3) == 0)
            continue;
        if (mem_u8(obj + 3) & object_flags::Falling) {
            f32 y = (f32)((f64)mem_f32(obj + 8) - 10.0);
            f32 floor = 0.0f;
            mem_wf32(obj + 8, y);
            if (mem_u8(obj + 3) & object_flags::InRing)
                floor = 90.0f;
            if (y < floor) {
                mem_w8(obj + 0, 0xFF);
                mem_w8(obj + 1, 0xFF);
                mem_w8(obj + 2, 0xFF);
                mem_w8(obj + 3, 0);
            }
        }
        if (!(mem_u8(obj + 3) & object_flags::Thrown))
            continue;
        Vec3 step;  // sp+16
        vec_from_angle(mem_s32(obj + 0x1C), mem_f32(obj + 0x20), &step);
        mem_wf32(obj + 0x04, mem_f32(obj + 0x04) + step.x);
        f32 z = mem_f32(obj + 0x0C) + step.z;
        f32 speed = mem_f32(obj + 0x20) + mem_f32(obj + 0x24);
        f32 y = mem_f32(obj + 0x08) + mem_f32(obj + 0x28);
        mem_wf32(obj + 0x0C, z);
        mem_wf32(obj + 0x20, speed);
        mem_wf32(obj + 0x08, y);
        if ((f64)speed <= 1.0)
            mem_wf32(obj + 0x20, 1.0f);
        f32 rise = mem_f32(obj + 0x28) + mem_f32(obj + 0x2C);
        mem_wf32(obj + 0x28, rise);
        if ((f64)rise <= 1.0)
            mem_wf32(obj + 0x28, 1.0f);
    }
}

// object_model_update's pose argument for an object record kept in RDRAM: the position (+4) and the four
// angle words (+0x10 .. +0x1C) copied to a host temporary and back (the original passes the record's +4).
// static: no N64 address of its own (the original passes the address).
void object_model_update_at(s32 obj, s32 holder, s32 type, u32 io) {
    struct { Vec3 pos; s32 angle[4]; } pose;
    pose.pos.x = mem_f32(io + 0);
    pose.pos.y = mem_f32(io + 4);
    pose.pos.z = mem_f32(io + 8);
    for (u32 k = 0; k < 4; k++)
        pose.angle[k] = mem_s32(io + 12 + 4 * k);
    object_model_update(obj, holder, type, &pose);
    mem_wf32(io + 0, pose.pos.x);
    mem_wf32(io + 4, pose.pos.y);
    mem_wf32(io + 8, pose.pos.z);
    for (u32 k = 0; k < 4; k++)
        mem_w32(io + 12 + 4 * k, (u32)pose.angle[k]);
}

// N64 0x8014B9A8: poses the four objects.
// - First a thrown one (kind +1 21 or 22) whose model byte (0x8009F128, 92 bytes an object) is 1 is gone
//   (kind, holder -1, flags 0).
// - Then each is posed for its holder (+2) as its kind +1 (object_model_update with the record's position
//   and angles).
// No Mercy: objects_cleanup (0x80142620).
void objects_cleanup() {
    for (s16 i = 0; i < 4; i++) {
        u32 obj = A_OBJECTS + 48u * (u32)(s32)i;
        if ((u32)(mem_u8(obj + 1) - 21) < 2 && mem_u8(A_OBJ_MODELS + 92u * (u32)(s32)i) == 1) {
            mem_w8(obj + 0, 0xFF);
            mem_w8(obj + 1, 0xFF);
            mem_w8(obj + 2, 0xFF);
            mem_w8(obj + 3, 0);
        }
        object_model_update_at(i, mem_s8(obj + 2), mem_s8(obj + 1), obj + 4);
    }
}
}  // namespace wm2000
