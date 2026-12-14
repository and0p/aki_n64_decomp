// vp_object.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_object.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x80150B6C: for each of the four objects (0x8016BF10, 64 bytes each):
// - A thrown move object (type +4 of 7 or 8) whose model record byte (0x800A4910 + 92 x object) is 1
//   is cleared (+0, +4, +8 to -1, +0x10 to 0).
// - Then every object's model is posed in place (object_model_update with the object, its +0xA and +6
//   halves and its pose at +0x14).
// No Mercy: object_pose_in_place (0x80140000) is the wrong pairing: this is No Mercy's
// objects_cleanup (0x80142620) with objects_cleanup inlined. Against objects_cleanup:
// - 4 objects of 64 bytes (No Mercy 7 of 180); types 7 / 8 (No Mercy 31 / 32).
// - Model records 92 bytes from 0x800A4910 (No Mercy 140 from 0x800A9C70).
// - The clear writes +0 / +4 / +8 and the 16-bit +0x10 (No Mercy +0 / +4 / +8 / +0xC and +0x20).
// - The pose is passed in place at +0x14 (No Mercy copies the position +0x44 and four angles +0x50
//   out and back).
void objects_cleanup() {
    for (s32 i = 0; i < 4; i++) {
        u32 object = A_OBJECTS + 64u * (u32)i;
        if ((u32)(mem_s32(object + 4) - 7) < 2 && mem_u8(A_OBJ_MODELS + 92u * (u32)i) == 1) {
            mem_w32(object + 0, (u32)-1);
            mem_w32(object + 4, (u32)-1);
            mem_w32(object + 8, (u32)-1);
            mem_w16(object + 0x10, 0);
        }
        {
            // the original passes the object's own pose (+0x14: a point, then four angles); it is in the RDRAM
            // image here, so it goes through a host record and back
            ObjectPose pose;
            pose.pos.x = mem_f32(object + 0x14);
            pose.pos.y = mem_f32(object + 0x18);
            pose.pos.z = mem_f32(object + 0x1C);
            for (s32 k = 0; k < 4; k++)
                pose.angle[k] = mem_s32(object + 0x20 + 4u * (u32)k);
            object_model_update((s16)i, mem_s16(object + 0xA), mem_s16(object + 6), &pose);
            mem_wf32(object + 0x14, pose.pos.x);
            mem_wf32(object + 0x18, pose.pos.y);
            mem_wf32(object + 0x1C, pose.pos.z);
            for (s32 k = 0; k < 4; k++)
                mem_w32(object + 0x20 + 4u * (u32)k, (u32)pose.angle[k]);
        }
    }
}

// N64 0x80151554: the first free object slot of 0-3 (+0 of -1, 0x8016BF10, 64 bytes each), or -1:
// one is handed out only while more slots are free than 4 less the wrestlers in play (+0x18 not -1).
// No Mercy: object_free_slot (0x801409B8). Four slots (No Mercy six); no ringside-table / arena
// test; instead the count of wrestlers in play limits it: the first free slot when the free count is
// above 4 - that count, else -1.
s32 object_free_slot() {
    s32 in_play = 0;
    for (s32 i = 0; i < 4; i++)
        in_play += (g_wrestlers[i].roster_id != -1);
    s32 free_count = 0;
    s32 first_free = -1;
    for (s32 j = 0; j < 4; j++) {
        if (mem_s32(A_OBJECTS + 64u * (u32)j) != -1)
            continue;
        if (first_free == -1)
            first_free = j;
        free_count++;
    }
    return (4 - in_play < free_count) ? first_free : -1;
}

// N64 0x80150D7C: where w's held object strikes from: of the probe points of its model record
// (0x800A4910 + 92 x the object w holds (+0x2FC): count s8 +1, points from +0x2C, x negated) the
// nearest to and farthest from w's point_120 (in xz) give the midpoint, all three coordinates.
// Returns half the distance between those two (the reach).
// No Mercy: weapon_tip_point (0x80142730).
// - The object is w's +0x2FC (No Mercy a parameter); the records are 92 bytes at 0x800A4910.
// - out->y is the midpoint's y (No Mercy the lowest probe's y).
// - The midpoint is near + (far - near) x 0.5 in f64 (No Mercy (near + far) x 0.5).
// - The nearest and farthest start uninitialised (No Mercy zero).
f32 weapon_tip_point(Wrestler *w, Vec3 *out) {
    s32 object = w->held_obj;  // the held object (No Mercy's held_obj)
    u32 model_rec = A_OBJ_MODELS + 92u * (u32)object;
    f32 near_dist = 1000.0f, far_dist = 0.0f;
    // ? the original leaves these on the stack uninitialised (read as they are when no point wins).
    Vec3 near_point = {0.0f, 0.0f, 0.0f}, far_point = {0.0f, 0.0f, 0.0f};
    for (s32 k = 0; k < mem_s8(model_rec + 1); k++) {
        u32 probe = model_rec + 0x2C + 12u * (u32)k;
        Vec3 point;
        point.x = -mem_f32(probe);
        point.z = mem_f32(probe + 8);
        point.y = mem_f32(probe + 4);
        f32 dist = line_xz(&w->point_120, &point, nullptr);  // the xz distance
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
    return (f32)((f64)line_xz(&near_point, &far_point, nullptr) * 0.5);
}

// N64 0x80021D94: poses object `obj` for holder `holder` (-1 loose) as type `type` (-1 or 9+ none).
// No Mercy: object_model_update (0x80024F84). Nine types (0-8), not 33: a new type 0-8 shows the node (record flag
// 0x80 cleared) and binds the model itself: types 0-6 node_bind_model_ex (node_bind_model_ex) with the part table
// 0x80047C98[type] and display list 0x80087390[type]; type 7 starts the object's effect (state +1 = 6, +2 / +3 = 0)
// and stores object_fx_colour5551 to 0x8009D5E0[obj]; type 8 is the debris (rng_main % 8 unless A_HUD_HIDDEN, then
// state +1 = 0x80047C80[debris] and the colour likewise). Type 9+ hides the node. Records are 92 bytes; a holder's
// node is 0x8009379C + 5500 holder and its model block 2480 bytes. The hand offset has three cases only: type < 5
// (-20, -5, 30), 5-6 (10, -5, 40), else 0.
// - a new type: as above; then record +0 = 0, +3 = the type (-1 for 9+); `changed`;
// - a new holder >= 0: the node's parent (+0) = the holder's hand node, angles cleared; `changed`;
// - a release (holder -1): parent 0, the angles from the old holder's model block (yaw +0x78, +0x83C / +0x840 /
//   +0x844, x 4096 / 360 truncated), the place from the hand point (+0x20); both handed back in `io` (x negated);
//   record +2 = the holder;
// - the same holder, loose and posed: the record takes the place and angles from `io` (x negated);
// - with a holder and `changed`: the hand offset by type.
void object_model_update(s32 obj, s32 holder, s32 type, ObjectPose *io) {
    const s32 o = (s16)obj;
    const u32 node = 0x80087020 + 220u * (u32)o;  // the object's render node
    const u32 model = A_OBJ_MODELS + 92u * (u32)o;
    s16 pose_type = (s16)type;
    bool changed = false;  // t1
    if (pose_type != mem_s8(model + 3)) {
        if ((u16)type < 9) {
            u32 rec = mem_u32(node + 20);
            mem_w32(rec, mem_u32(rec) & ~0x80u);                    // shown
            mem_w8(model + 1, mem_u8(0x80047BF0 + (u32)(s32)pose_type));  // u8 per type: probe count (No Mercy 0x800528F0)
            if (pose_type < 7) {
                node_bind_model_ex(node, mem_u32(0x80047C98 + 4u * (u32)(s32)pose_type),
                              mem_u32(0x80087390 + 4u * (u32)(s32)pose_type), 0);  // node_bind_model_ex
            } else if (pose_type == 7) {
                const u32 fx = 0x80087CA0 + 1544u * (u32)o;  // the object's effect state
                mem_w8(fx + 1, 6);
                mem_w8(fx + 2, 0);
                mem_w8(fx + 3, 0);
                mem_w16(0x8009D5E0 + 2u * (u32)o, object_fx_colour5551((s16)o));
            } else {  // type 8: the debris
                if (mem_s8(A_HUD_HIDDEN) == 0) {
                    const s32 r = (s32)rng_main();
                    mem_w8(0x80088FD0 + (u32)o, (u8)(r % 8));  // the debris pick (signed remainder)
                }
                const s8 debris = mem_s8(0x80088FD0 + (u32)o);
                const u8 kind = mem_u8(0x80047C80 + (u32)(s32)debris);  // u8 per debris pick: the effect kind
                const u32 fx = 0x80087CA0 + 1544u * (u32)o;
                mem_w8(fx + 2, 0);
                mem_w8(fx + 3, 0);
                mem_w8(fx + 1, kind);
                mem_w16(0x8009D5E0 + 2u * (u32)o, object_fx_colour5551((s16)o));
            }
        } else {
            mem_w8(model + 1, 0);
            u32 rec = mem_u32(node + 20);
            pose_type = -1;
            mem_w32(rec, mem_u32(rec) | 0x80);  // hidden
        }
        changed = true;
        mem_w8(model + 0, 0);
        mem_w8(model + 3, (u8)pose_type);
    }
    const s16 pose_holder = (s16)holder;
    const s8 prev_holder = mem_s8(model + 2);
    if (pose_holder != prev_holder) {
        if (pose_holder >= 0) {
            // The render node hangs under the holder's hand node (5500 bytes a slot; No Mercy 0x80092B5C + 6160).
            mem_w32(node + 0, 0x8009379C + 5500u * (u32)(s32)pose_holder);
            mem_w32(model + 0x1C, 0);
            mem_w32(model + 0x10, 0);
            mem_w32(model + 0x14, 0);
            mem_w32(model + 0x18, 0);
            changed = true;
        } else {
            mem_w32(node + 0, 0);
            const u32 hm = A_MODELS + 2480u * (u32)(s32)mem_s8(model + 2);  // the old holder's model block
            const f64 turn_scale = 11.377777777777778;  // 0x8004AC70: 4096 / 360
            mem_w32(model + 0x1C, (u32)(s32)((f64)mem_f32(hm + 0x78) * turn_scale));
            mem_w32(model + 0x10, (u32)(s32)((f64)mem_f32(hm + 0x83C) * turn_scale));
            mem_w32(model + 0x14, (u32)(s32)((f64)mem_f32(hm + 0x840) * turn_scale));
            const f64 a18 = (f64)mem_f32(hm + 0x844) * turn_scale;
            const u32 px = mem_u32(model + 0x20), pz = mem_u32(model + 0x28), py = mem_u32(model + 0x24);
            mem_w32(model + 0x04, px);
            mem_w32(model + 0x0C, pz);
            mem_w32(model + 0x08, py);
            mem_w32(model + 0x18, (u32)(s32)a18);
            if (io) {
                io->pos.x = -mem_f32(model + 0x04);
                io->pos.y = mem_f32(model + 0x08);
                io->pos.z = mem_f32(model + 0x0C);
                io->angle[0] = mem_s32(model + 0x10);
                io->angle[1] = mem_s32(model + 0x14);
                io->angle[2] = mem_s32(model + 0x18);
                io->angle[3] = mem_s32(model + 0x1C);
            }
        }
        mem_w8(model + 2, (u8)pose_holder);
    } else if (prev_holder == -1 && mem_s8(model + 3) != -1 && io) {
        mem_wf32(model + 0x04, -io->pos.x);
        mem_wf32(model + 0x08, io->pos.y);
        mem_wf32(model + 0x0C, io->pos.z);
        mem_w32(model + 0x10, (u32)io->angle[0]);
        mem_w32(model + 0x14, (u32)io->angle[1]);
        mem_w32(model + 0x18, (u32)io->angle[2]);
        mem_w32(model + 0x1C, (u32)io->angle[3]);
    }
    if (pose_holder < 0 || !changed)
        return;
    const s32 held_type = mem_s8(model + 3);
    if (held_type < 5) {
        mem_wf32(model + 0x04, -20.0f);
        mem_wf32(model + 0x08, -5.0f);
        mem_wf32(model + 0x0C, 30.0f);
    } else if (held_type < 7) {
        mem_wf32(model + 0x04, 10.0f);
        mem_wf32(model + 0x08, -5.0f);
        mem_wf32(model + 0x0C, 40.0f);
    } else {
        mem_w32(model + 0x04, 0);
        mem_w32(model + 0x08, 0);
        mem_w32(model + 0x0C, 0);
    }
}

}  // namespace vpw2
