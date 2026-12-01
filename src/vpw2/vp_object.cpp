// vp_object.cpp: see README.md. Ported by difference from src/nomercy/nm_object.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x80150B6C: for each of the four objects (0x8016BF10, 64 bytes each): a thrown move object
// (type +4 of 7 or 8) whose model record byte (0x800A4910 + 92 x object) is 1 is cleared (+0, +4,
// +8 to -1, +0x10 to 0); then every object's model is posed in place (object_model_update with the
// object, its +0xA and +6 halves and its pose at +0x14).
// No Mercy: object_pose_in_place (0x80140000) is the wrong pairing: this is No Mercy's
// objects_cleanup (0x80142620) with object_pose_in_place inlined. Against objects_cleanup: 4 objects
// of 64 bytes (No Mercy 7 of 180); types 7 / 8 (No Mercy 31 / 32); model records 92 bytes from
// 0x800A4910 (No Mercy 140 from 0x800A9C70); the clear writes +0 / +4 / +8 and the 16-bit +0x10 (No
// Mercy +0 / +4 / +8 / +0xC and +0x20); the pose is passed in place at +0x14 (No Mercy copies the
// position +0x44 and four angles +0x50 out and back).
void object_pose_in_place() {
    for (s32 i = 0; i < 4; i++) {
        u32 o = 0x8016BF10 + 64u * (u32)i;
        if ((u32)(mem_s32(o + 4) - 7) < 2 && mem_u8(0x800A4910 + 92u * (u32)i) == 1) {
            mem_w32(o + 0, (u32)-1);
            mem_w32(o + 4, (u32)-1);
            mem_w32(o + 8, (u32)-1);
            mem_w16(o + 0x10, 0);
        }
        {
            // the original passes the object's own pose (+0x14: a point, then four angles); it is in the RDRAM
            // image here, so it goes through a host record and back
            ObjectPose p;
            p.pos.x = mem_f32(o + 0x14);
            p.pos.y = mem_f32(o + 0x18);
            p.pos.z = mem_f32(o + 0x1C);
            for (s32 k = 0; k < 4; k++)
                p.angle[k] = mem_s32(o + 0x20 + 4u * (u32)k);
            object_model_update((s16)i, mem_s16(o + 0xA), mem_s16(o + 6), &p);
            mem_wf32(o + 0x14, p.pos.x);
            mem_wf32(o + 0x18, p.pos.y);
            mem_wf32(o + 0x1C, p.pos.z);
            for (s32 k = 0; k < 4; k++)
                mem_w32(o + 0x20 + 4u * (u32)k, (u32)p.angle[k]);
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
        in_play += (wf<s16>(&g_wrestlers[i], 0x18) != -1);
    s32 nfree = 0;
    s32 first = -1;
    for (s32 j = 0; j < 4; j++) {
        if (mem_s32(0x8016BF10 + 64u * (u32)j) != -1)
            continue;
        if (first == -1)
            first = j;
        nfree++;
    }
    return (4 - in_play < nfree) ? first : -1;
}

// N64 0x80150D7C: where w's held object strikes from: of the probe points of its model record
// (0x800A4910 + 92 x the object w holds (+0x2FC): count s8 +1, points from +0x2C, x negated) the
// nearest to and farthest from w's point_120 (in xz) give the midpoint, all three coordinates.
// Returns half the distance between those two (the reach).
// No Mercy: weapon_tip_point (0x80142730). The object is w's +0x2FC (No Mercy a parameter); the
// records are 92 bytes at 0x800A4910; out->y is the midpoint's y (No Mercy the lowest probe's y);
// the midpoint is near + (far - near) x 0.5 in f64 (No Mercy (near + far) x 0.5); the nearest and
// farthest start uninitialised (No Mercy zero).
f32 weapon_tip_point(Wrestler *w, Vec3 *out) {
    s32 obj = wf<s32>(w, 0x2FC);  // the held object (No Mercy's held_obj)
    u32 r = 0x800A4910 + 92u * (u32)obj;
    f32 near_d = 1000.0f, far_d = 0.0f;
    // ? the original leaves these on the stack uninitialised (read as they are when no point wins).
    Vec3 near_p = {0.0f, 0.0f, 0.0f}, far_p = {0.0f, 0.0f, 0.0f};
    for (s32 k = 0; k < mem_s8(r + 1); k++) {
        u32 q = r + 0x2C + 12u * (u32)k;
        Vec3 p;
        p.x = -mem_f32(q);
        p.z = mem_f32(q + 8);
        p.y = mem_f32(q + 4);
        f32 d = func_8013F880(&w->point_120, &p, nullptr);  // the xz distance
        if (d < near_d) {
            near_d = d;
            near_p = p;
        }
        if (far_d < d) {
            far_d = d;
            far_p = p;
        }
    }
    out->x = (f32)((f64)near_p.x + (f64)(far_p.x - near_p.x) * 0.5);
    out->z = (f32)((f64)near_p.z + (f64)(far_p.z - near_p.z) * 0.5);
    out->y = (f32)((f64)near_p.y + (f64)(far_p.y - near_p.y) * 0.5);
    return (f32)((f64)func_8013F880(&near_p, &far_p, nullptr) * 0.5);
}

}  // namespace vpw2
