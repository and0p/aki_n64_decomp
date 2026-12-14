// wm_object.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_object.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x8014C540: the first free object slot of 0-3 (type byte -1 in the 48-byte object records at
// 0x80166D90), but only while more slots are free than wrestlers have +0x02 == -1; otherwise -1.
// No Mercy: object_free_slot (0x801409B8). Different:
// - Four 48-byte object records (No Mercy six of 180 bytes).
// - No ringside-table / arena reservation of slots 4 and 5; instead it counts the wrestlers whose s16 +0x02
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
// to its worker (0x8014C36C, still state_95_crowd_weapon_grab_body).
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

}  // namespace wm2000
