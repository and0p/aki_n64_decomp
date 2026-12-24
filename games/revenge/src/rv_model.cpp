// rv_model.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_model.cpp; checked against the
// machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

namespace revenge {

// N64 0x80003CF0: |x|, compared as a double: x is kept when 0.0 <= x, negated otherwise.
// No Mercy: absf_b (0x8000567C). The branch tests 0.0 <= x (c.le.d, bc1t), not x < 0.0: a NaN is negated here.
f32 absf_b(f32 x) {
    if (0.0 <= (f64)x)
        return x;
    return -x;
}

// Host copies of a 4x4 f32 matrix kept in the RDRAM image (no N64 address of their own: the matrix routines
// below and their callers take host matrices, the game keeps its matrices in RDRAM). Static helpers of this file.
static void mtx_from_rdram(f32 *m, u32 addr) {
    for (u32 i = 0; i < 16; i++)
        m[i] = mem_f32(addr + 4 * i);
}
static void mtx_to_rdram(u32 addr, const f32 *m) {
    for (u32 i = 0; i < 16; i++)
        mem_wf32(addr + 4 * i, m[i]);
}

// N64 0x80007C90: the joints' rotation matrix from three Euler angles in degrees (row vectors):
// row 0 (cz cy, sz cx + cz sy sx, sz sx - cz sy cx), row 1 (-sz cy, cz cx - sz sy sx, cz sx + sz sy cx),
// row 2 (sy, -cy sx, cy cx), no translation.
// No Mercy: mtx_rotate_joint (0x80010E50). No difference found.
void mtx_rotate_joint(f32 *m, f32 ax, f32 ay, f32 az) {
    f32 deg_to_rad = mem_f32(A_DEG_TO_RAD);
    f32 rx = ax * deg_to_rad;
    f32 ry = ay * deg_to_rad;
    f32 rz = az * deg_to_rad;
    f32 sx = sinf_n64(rx);
    f32 cx = cosf_n64(rx);
    f32 sy = sinf_n64(ry);
    f32 cy = cosf_n64(ry);
    f32 sz = sinf_n64(rz);
    f32 cz = cosf_n64(rz);
    f32 czcy = cz * cy;
    f32 czsy = cz * sy;
    f32 szcx = sz * cx;
    f32 szsx = sz * sx;
    f32 nsz = -sz;
    f32 szsy = sz * sy;
    f32 czcx = cz * cx;
    f32 czsx = cz * sx;
    f32 nszcy = nsz * cy;
    f32 ncy = -cy;
    f32 ncysx = ncy * sx;
    f32 cycx = cy * cx;
    f32 czsysx = czsy * sx;
    f32 czsycx = czsy * cx;
    m[3] = 0.0f;
    m[7] = 0.0f;
    m[8] = sy;
    f32 szsysx = szsy * sx;
    m[11] = 0.0f;
    f32 m1 = szcx + czsysx;
    m[12] = 0.0f;
    m[13] = 0.0f;
    f32 m2 = szsx - czsycx;
    f32 szsycx = szsy * cx;
    m[14] = 0.0f;
    m[0] = czcy;
    f32 m5 = czcx - szsysx;
    m[10] = cycx;
    m[4] = nszcy;
    m[9] = ncysx;
    f32 m6 = czsx + szsycx;
    m[15] = 1.0f;
    m[1] = m1;
    m[2] = m2;
    m[5] = m5;
    m[6] = m6;
}

// N64 0x80007E04: sets a matrix's translation (elements 12-14).
// No Mercy: mtx_set_translation (0x80010FC4). No difference found.
void mtx_set_translation(f32 *m, f32 x, f32 y, f32 z) {
    m[12] = x;
    m[13] = y;
    m[14] = z;
}

// N64 0x80007E14: a turn of `deg` degrees about y (the whole matrix is written).
// No Mercy: mtx_rotate_y (0x80010FD4). No difference found.
void mtx_rotate_y(f32 *m, f32 deg) {
    f32 rad = deg * mem_f32(A_DEG_TO_RAD);
    f32 sin_a = sinf_n64(rad);
    f32 cos_a = cosf_n64(rad);
    m[8] = sin_a;
    m[0] = cos_a;
    m[1] = 0.0f;
    m[3] = 0.0f;
    m[4] = 0.0f;
    m[6] = 0.0f;
    m[7] = 0.0f;
    m[9] = 0.0f;
    m[10] = cos_a;
    m[11] = 0.0f;
    m[12] = 0.0f;
    m[13] = 0.0f;
    m[14] = 0.0f;
    m[2] = -sin_a;
    m[5] = 1.0f;
    m[15] = 1.0f;
}

// N64 0x80008CE8: poses wrestler `slot`'s model for `frame` of `anim`. Everything it touches is in RDRAM: the
// slot's 252-byte animation stream record at 0x800706A8 (+0 first-pose flag, +2 same-anim flag, +4 the anim
// the events are read for, +6, +8 the frame data read pointer, +0x18 anim, +0x1A frame, +0x1C a 4x4 matrix the
// body matrix is multiplied by), the 2852-byte model block A_MODELS (record 0: translation +0xC, yaw +0x78;
// 124-byte joint records 1-22 at +124 * j: rot +0, pos +0xC, yaw +0x78, point a +0x48 -> world +0x54,
// point b +0x60 -> world +0x6C) and the 23 220-byte render nodes A_MODEL_NODES (local +0x1C, world +0x5C).
// - A new anim restarts the stream (frame forced to 0); at frame 0 of a stream not at 0, the limbs let go of
//   the ropes (ropes_release_all) and the anim is forgotten.
// - A new anim: reuses the stream's data pointer (0x800485A0 + 4 * slot) when it is the same anim and +6 is 0,
//   else opens it (anim_stream_open); then, unless this is the first pose, keeps joint 1's world x / z.
// - A new frame within the anim's frame count (0x8006A2B0 + 4 * (anim - 3641) + 2): decodes it (odd frames but the last
//   through model_decode_frame_interp), blends the first five frames of a new anim from the previous pose (mode bit 2),
//   aims the head (record 5) from `a4`, builds the skin matrices.
// - With mode bit 1 and the anchor kept: moves pos (x and z) so that joint 1 stays where it was.
// - Then the body's matrix from pos (x mirrored) and the facing (pos + 0xC), the render tree, the yaw and the
//   world points of joints 1-22 but 20, and the frame's events.
// No Mercy: model_animate (0x80012130). Takes no tilts or carry height and the facing from pos + 0xC; the head
// aim is an N64 address; an anim change reuses the buffered data when it can, else calls anim_stream_open (no
// anim_hand_pose_set / anim_stream_advance calls); the anchor moves x and z only (no mode bit 8); joint 21
// is not skipped; the body matrix is a y turn and translation times the stream's matrix (no tilt matrix).
void model_animate(s32 slot, s32 anim, s32 frame, Vec3 *pos, s32 a4, s8 mode) {
    // The original takes pos and facing as one (x, y, z, facing) record: the facing word is at pos + 0xC.
    s32 facing;
    std::memcpy(&facing, (const u8 *)pos + 0xC, sizeof facing);
    const s16 s = (s16)slot;
    const u8 mode_bits = (u8)mode;  // read with lbu
    const u32 stream = 0x800706A8u + 252u * (u32)(s32)s;  // the slot's animation stream record
    const u32 model = A_MODELS + 2852u * (u32)(s32)s;
    const u32 nodes = A_MODEL_NODES + 5060u * (u32)(s32)s;
    s32 anchor = 0;
    s16 posed = 0;
    f32 saved_x = 0.0f, saved_z = 0.0f;  // only read when anchor is set (uninitialised stack slots in the original)
    s16 cur_frame = (s16)frame;
    const f32 yaw = (f32)(-((f64)((f32)facing + 2048.0f) * 0.087890625));  // 0x8003B138
    if ((s16)anim != mem_s16(stream + 0x18)) {
        mem_w16(stream + 0x1A, (u16)-1);
        cur_frame = 0;
    }
    if (cur_frame == 0 && mem_s16(stream + 0x1A) != 0) {
        mem_w16(stream + 0x02, (u16)((s16)anim == mem_s16(stream + 0x18)));
        ropes_release_all(s);  // the limbs let go of the ropes (No Mercy ropes_release_all)
        mem_w16(stream + 0x18, (u16)-1);
    }
    if ((s16)anim != mem_s16(stream + 0x18)) {
        if (mem_s16(stream + 0x02) != 0 && mem_s16(stream + 0x06) == 0) {
            mem_w16(stream + 0x04, (u16)anim);
            mem_w32(stream + 0x08, mem_u32(0x800485A0u + 4u * (u32)(s32)s));  // the slot's stream data start
        } else {
            anim_stream_open(s, (s16)anim);
        }
        mem_w16(stream + 0x18, (u16)anim);
        if (mem_s16(stream + 0x00) == 0) {
            saved_x = mem_f32(model + 124 + 0x54);  // joint record 1's world point a
            saved_z = mem_f32(model + 124 + 0x5C);
            anchor = 1;
        }
    }
    if (cur_frame != mem_s16(stream + 0x1A)) {
        mem_w16(stream + 0x1A, (u16)cur_frame);
        // the anim's frame count (u16 pairs at 0x8006A2B0, from anim 3641)
        s16 count = mem_s16(0x800669CEu + (u32)((s32)(s16)anim * 4));
        if (cur_frame < count) {
            if ((cur_frame & 1) && cur_frame != (s32)count - 1)
                model_decode_frame_interp(s, 0);  // an odd frame (No Mercy model_decode_frame_interp)
            else
                model_decode_frame(s);
            if ((mode_bits & 2) && mem_s16(stream + 0x00) == 0 && cur_frame < 5 && mem_s16(stream + 0x02) == 0)
                model_blend_prev(s, cur_frame, (s8)mode_bits);
            if (a4 != 0) {
                // the head (joint record 5) aimed from the two f32 at a4
                mem_wf32(model + 620 + 0x0, (f32)((f64)mem_f32((u32)a4) + 180.0));  // 0x8003B140
                mem_wf32(model + 620 + 0x8, 180.0f);
                mem_wf32(model + 620 + 0x4, mem_f32((u32)a4 + 4));
            }
            model_build_skin(s);
            posed = 1;
        }
    }
    if ((mode_bits & 1) && anchor) {
        // Joint 1's place under the previous translation and the new pose: the body matrix goes into node 1's
        // parent's world matrix, node 1's world follows.
        const u32 node1 = nodes + 220;
        const u32 parent_world = mem_u32(node1 + 0) + 92;
        f32 body[16], stream_mtx[16], world[16];
        mtx_rotate_y(body, yaw);  // the original builds it in place in parent_world
        mtx_set_translation(body, mem_f32(model + 0xC), mem_f32(model + 0x10), mem_f32(model + 0x14));
        mtx_from_rdram(stream_mtx, stream + 0x1C);
        mtx_mul_obj(stream_mtx, body, world);  // out = parent_world in the original (the stub is alias-safe)
        mtx_to_rdram(parent_world, world);
        f32 local[16], node_world[16];
        mtx_from_rdram(local, node1 + 0x1C);
        mtx_mul(local, world, node_world);
        mtx_to_rdram(node1 + 0x5C, node_world);
        const u32 rec1 = model + 124;
        f32 wx, wy, wz;
        mtx_mul_point(node_world, mem_f32(rec1 + 0x48), mem_f32(rec1 + 0x4C), mem_f32(rec1 + 0x50), &wx, &wy, &wz);
        mem_wf32(rec1 + 0x54, wx);
        mem_wf32(rec1 + 0x58, wy);
        mem_wf32(rec1 + 0x5C, wz);
        f32 mirrored_x = -mem_f32(rec1 + 0x54);
        mem_wf32(rec1 + 0x54, mirrored_x);
        f32 shift = saved_x - mirrored_x;
        pos->x = pos->x + shift;
        shift = saved_z - mem_f32(rec1 + 0x5C);
        pos->z = pos->z + shift;
    }
    mem_wf32(model + 0xC, -pos->x);
    mem_wf32(model + 0x10, pos->y);
    mem_wf32(model + 0x14, pos->z);
    f32 body[16], stream_mtx[16], root_local[16];
    mtx_rotate_y(body, yaw);
    mtx_set_translation(body, mem_f32(model + 0xC), mem_f32(model + 0x10), mem_f32(model + 0x14));
    mtx_from_rdram(stream_mtx, stream + 0x1C);
    mtx_mul(stream_mtx, body, root_local);
    mtx_to_rdram(nodes + 0x1C, root_local);  // node 0's local matrix
    node_tree_update(nodes);                    // the render tree's world matrices (No Mercy node_tree_update)
    mem_wf32(model + 0x78, yaw);
    for (u32 j = 1; j < 23; j++) {
        if (j == 20)
            continue;
        const u32 rec = model + 124 * j;
        const u32 world = nodes + 220 * j + 0x5C;
        mem_wf32(rec + 0x78, mem_f32(rec + 0x4) + yaw);
        f32 m[16];
        mtx_from_rdram(m, world);
        f32 x, y, z;
        mtx_mul_point(m, mem_f32(rec + 0x48), mem_f32(rec + 0x4C), mem_f32(rec + 0x50), &x, &y, &z);
        mem_wf32(rec + 0x54, x);
        mem_wf32(rec + 0x58, y);
        mem_wf32(rec + 0x5C, z);
        mem_wf32(rec + 0x54, -mem_f32(rec + 0x54));
        mtx_mul_point(m, mem_f32(rec + 0x60), mem_f32(rec + 0x64), mem_f32(rec + 0x68), &x, &y, &z);
        mem_wf32(rec + 0x6C, x);
        mem_wf32(rec + 0x70, y);
        mem_wf32(rec + 0x74, z);
        mem_wf32(rec + 0x6C, -mem_f32(rec + 0x6C));
    }
    if (posed)
        anim_frame_events(s, (s16)(cur_frame + 1));
    if (mem_s16(stream + 0x00) != 0)
        mem_w16(stream + 0x00, 0);
}

// N64 0x80009B84: walks joints 1-19 in skeleton order (s8 table 0x800307E8) and builds each one's skin matrix.
// - A joint with a parent (s8 table 0x800307FC): its position is the parent's joint matrix applied to the
//   difference of their bind points (s8 x / y pairs at 0x800307C0).
// - Its joint matrix (64 bytes a joint at 0x800738D0, shared by all slots) is its rotation and position.
// - Its node's local matrix is the joint's fit matrix (64 bytes a joint at 0x80074E80) times that.
// - Its rot / pos are kept as the previous frame's (+0x18 / +0x24).
// No Mercy: model_build_skin (0x80012BE0). The fit matrix is read from a per-joint table instead of being built
// from the build's scale and offsets, and the joint matrices live in RDRAM.
void model_build_skin(s32 slot) {
    const s16 s = (s16)slot;
    for (u32 k = 1; k < 20; k++) {
        s32 j = mem_s8(0x800307E8u + k);  // joint order
        const u32 node = A_MODEL_NODES + 5060u * (u32)(s32)s + (u32)(j * 220);
        const u32 rec = A_MODELS + 2852u * (u32)(s32)s + (u32)(j * 124);
        s32 parent = mem_s8(0x800307FCu + (u32)j);  // joint parent
        if (parent != 0) {
            s32 bind_x = mem_s8(0x800307C0u + (u32)(j * 2));
            s32 parent_bind_x = mem_s8(0x800307C0u + (u32)(parent * 2));
            s32 bind_y = mem_s8(0x800307C1u + (u32)(j * 2));
            s32 parent_bind_y = mem_s8(0x800307C1u + (u32)(parent * 2));
            f32 parent_mtx[16];
            mtx_from_rdram(parent_mtx, 0x800738D0u + (u32)(parent * 64));
            f32 x, y, z;
            mtx_mul_point(parent_mtx, (f32)(bind_x - parent_bind_x), (f32)(bind_y - parent_bind_y), 0.0f, &x, &y, &z);
            mem_wf32(rec + 0xC, x);
            mem_wf32(rec + 0x10, y);
            mem_wf32(rec + 0x14, z);
        }
        const u32 joint_mtx = 0x800738D0u + (u32)(j * 64);
        f32 jm[16];
        mtx_rotate_joint(jm, mem_f32(rec + 0x0), mem_f32(rec + 0x4), mem_f32(rec + 0x8));
        mtx_set_translation(jm, mem_f32(rec + 0xC), mem_f32(rec + 0x10), mem_f32(rec + 0x14));
        mtx_to_rdram(joint_mtx, jm);
        f32 fit[16], local[16];
        mtx_from_rdram(fit, 0x80074E80u + (u32)(j * 64));
        mtx_mul(fit, jm, local);
        mtx_to_rdram(node + 0x1C, local);
        f32 px = mem_f32(rec + 0xC), py = mem_f32(rec + 0x10), pz = mem_f32(rec + 0x14);
        f32 rx = mem_f32(rec + 0x0), ry = mem_f32(rec + 0x4), rz = mem_f32(rec + 0x8);
        mem_wf32(rec + 0x24, px);
        mem_wf32(rec + 0x28, py);
        mem_wf32(rec + 0x2C, pz);
        mem_wf32(rec + 0x18, rx);
        mem_wf32(rec + 0x1C, ry);
        mem_wf32(rec + 0x20, rz);
    }
}

// N64 0x8000A310: decodes the stream's next keyframe into joints 1-19 (rot +0, pos +0xC), reading from and
// advancing the stream's data pointer (+8). Past frame 0 it first runs anim_stream_fetch.
// No Mercy: model_decode_frame (0x80013234). The source is the stream's running pointer (+8), written back after
// every joint, not buf[cur_buf]; anim_stream_fetch runs first when the stream's frame (+0x1A) is above 0.
void model_decode_frame(s32 slot) {
    const s16 s = (s16)slot;
    const u32 stream = 0x800706A8u + 252u * (u32)(s32)s;
    if (mem_s16(stream + 0x1A) > 0)
        anim_stream_fetch(s);
    const u32 model = A_MODELS + 2852u * (u32)(s32)s;
    for (u32 j = 1; j < 20; j++) {
        const u32 rec = model + 124 * j;
        mem_w32(stream + 0x08, anim_decode_joint(mem_u32(stream + 0x08), rec, rec + 0xC));
    }
}

// N64 0x8000AA70: decodes one joint at `src` (RDRAM): a word with three 10-bit angles (x 360 / 1024 degrees)
// into rot (3 f32).
// - Bit 31 adds a position into pos (3 f32):
//   - Bit 30 clear: absolute, a word of 11 / 11 / 10-bit sign-magnitude units, also kept at 0x80048590.
//   - Bit 30 set: a delta from the last absolute one, three sign-magnitude bytes x 0.5.
// - Returns the next source address.
// No Mercy: anim_decode_joint (0x800135D0). No difference found (addresses in RDRAM instead of host pointers).
u32 anim_decode_joint(u32 src, u32 rot, u32 pos) {
    u32 rot_word = (u32)mem_u8(src) << 24 | (u32)mem_u8(src + 1) << 16 | (u32)mem_u8(src + 2) << 8 | mem_u8(src + 3);
    src += 4;
    u32 has_pos = rot_word & 0x80000000u;
    u32 is_delta = rot_word & 0x40000000u;
    f32 rot_x = (f32)((f64)(f32)(s32)(rot_word & 0x3FF) * 0.3515625);  // 0x8003B188
    f32 rot_y = (f32)((f64)(f32)(s32)(((s32)rot_word >> 10) & 0x3FF) * 0.3515625);
    f32 rot_z = (f32)((f64)(f32)(s32)(((s32)rot_word >> 20) & 0x3FF) * 0.3515625);
    mem_wf32(rot + 0, rot_x);
    mem_wf32(rot + 4, rot_y);
    mem_wf32(rot + 8, rot_z);
    if (!has_pos)
        return src;
    if (is_delta) {
        s32 x = mem_u8(src), y = mem_u8(src + 1), z = mem_u8(src + 2);
        src += 3;
        if (x & 0x80)
            x = -(x & 0x7F);
        else
            x = x & 0x7F;
        if (y & 0x80)
            y = -(y & 0x7F);
        else
            y = y & 0x7F;
        if (z & 0x80)
            z = -(z & 0x7F);
        else
            z = z & 0x7F;
        mem_wf32(pos + 0, (f32)x);
        f32 half_x = (f32)((f64)mem_f32(pos + 0) * 0.5);  // 0x8003B190
        mem_wf32(pos + 4, (f32)y);
        mem_wf32(pos + 8, (f32)z);
        f32 half_z = (f32)((f64)mem_f32(pos + 8) * 0.5);
        f32 half_y = (f32)((f64)mem_f32(pos + 4) * 0.5);
        mem_wf32(pos + 0, half_x);
        mem_wf32(pos + 8, half_z);
        mem_wf32(pos + 4, half_y);
        // plus the last absolute position (0x80048590, No Mercy A_LAST_ABS_POS)
        mem_wf32(pos + 0, mem_f32(pos + 0) + mem_f32(0x80048590));
        mem_wf32(pos + 4, mem_f32(pos + 4) + mem_f32(0x80048594));
        mem_wf32(pos + 8, mem_f32(pos + 8) + mem_f32(0x80048598));
        return src;
    }
    u32 pos_word = (u32)mem_u8(src) << 24 | (u32)mem_u8(src + 1) << 16 | (u32)mem_u8(src + 2) << 8 | mem_u8(src + 3);
    src += 4;
    s32 y_bits = (s32)pos_word >> 11;
    s32 z_bits = (s32)pos_word >> 22;
    s32 x = (s32)(pos_word & 0x3FF);
    if (pos_word & 0x400)
        x = -x;
    s32 y = y_bits & 0x3FF;
    if (y_bits & 0x400)
        y = -y;
    s32 z = z_bits & 0x1FF;
    if (z_bits & 0x200)
        z = -z;
    mem_wf32(pos + 0, (f32)x);
    f32 abs_x = mem_f32(pos + 0);
    mem_wf32(pos + 4, (f32)y);
    mem_wf32(pos + 8, (f32)z);
    mem_wf32(0x80048590, abs_x);  // the last absolute position
    mem_wf32(0x80048594, mem_f32(pos + 4));
    mem_wf32(0x80048598, mem_f32(pos + 8));
    return src;
}

// The ring side a point is on, by the two diagonals (inlined twice in anim_frame_events; no N64 address of its
// own, No Mercy's side_of_point): z <= x: 1 when -z <= x else 2; z > x: 0 when -z <= x else 3. Static helper.
static s32 ring_side_of_point(f32 x, f32 z) {
    if (z <= x)
        return (-z <= x) ? 1 : 2;
    return (-z <= x) ? 0 : 3;
}

// N64 0x8000AD00: fires the animation's (frame, event) byte pairs (8 pairs at byte 20 of the anim's 36-byte record
// in A_ANIM_RECORDS, the anim the stream's +4 holds) whose frame is `frame`. By event code:
// - 1-189: a sound (sfx_play_slot, code | 0x100) while 0x8006E440 is set.
// - 190-199: a voice (wrestler_voice_sound) while 0x8006E440 is set.
// - 200-219: a rope push (kind from the s8 table 0x80030810), on the side joint 1 is on.
// - 220-239: a limb grabbing a rope (the limb's joint from 0x80030828) or letting go of three; 240 up: a release.
// No Mercy: anim_frame_events (0x80013860). Sounds run up to 189 and 190-199 are voices (No Mercy: sounds to 169,
// specials 170-175, hand poses 176-199); no null check of the event pointer; the rope push has none of No Mercy's
// kind 6 / 10 / 12 adjustments; the limb's point is joint record [table] (No Mercy's joint[table - 1]).
void anim_frame_events(s32 slot, s32 frame) {
    const s16 s = (s16)slot;
    const u32 stream = 0x800706A8u + 252u * (u32)(s32)s;
    const u32 model = A_MODELS + 2852u * (u32)(s32)s;
    s32 anim = mem_s16(stream + 0x04);
    // 36 * (anim - 3641) + 20, as the asm adds 36 * anim + 0xFFFDFFFC
    u32 event = mem_u32(A_ANIM_RECORDS) + ((u32)(anim * 36) + 0xFFFDFFFCu) + 20;
    for (u32 i = 0; i < 8; i++, event += 2) {
        s32 code = mem_u8(event + 1);
        if (code == 0 || (s32)mem_u8(event) != (s32)(s16)frame)
            continue;
        if (code < 190) {
            if (mem_s16(0x8006E440) != 0)  // animation sounds on (No Mercy A_ANIM_SOUND_ON)
                sfx_play_slot(s, (s16)(code | 0x100));
            continue;
        }
        if (code < 200) {
            if (mem_s16(0x8006E440) != 0)
                sfx_play_slot(s, wrestler_voice_sound(s, (s16)(code - 190)));
            continue;
        }
        s32 push = code - 200;
        if (push < 20) {
            s32 kind = mem_s8(0x80030810u + (u32)push);  // rope kinds
            if (kind <= 0)
                continue;
            f32 wx = mem_f32(model + 124 + 0x54);  // joint record 1's world point a
            f32 wz = mem_f32(model + 124 + 0x5C);
            s32 side = ring_side_of_point(wx, wz);
            // 0x8003B198 / 0x8003B1A0
            s32 quarter = (s32)(((f64)(-mem_f32(model + 0x78)) + 45.0) * 0.011111111111111112);
            s32 facing_side = quarter + 2;
            if ((s16)kind == 9) {
                side = quarter + 3;
            } else if ((side & 1) != (facing_side & 1)) {
                if (side & 1)
                    side = (0.0f <= wz) ? 0 : 2;
                else
                    side = (0.0f <= wx) ? 1 : 3;
            }
            side = (s16)side % 4;
            f32 along = (side & 1) ? wz : wx;
            ring_rope_push((s16)kind, (s16)side, along);
            continue;
        }
        s32 rope_code = (s16)(code - 220);
        if (rope_code >= 20) {
            rope_release(s, mem_s8(0x80030810u + (u32)rope_code));
            continue;
        }
        if ((s16)(rope_code % 10) == 0) {
            if (rope_code < 10) {
                rope_release(s, 1);
                rope_release(s, 2);
                rope_release(s, 3);
            } else {
                rope_release(s, 5);
                rope_release(s, 6);
                rope_release(s, 7);
            }
            continue;
        }
        s32 limb, rope;
        if (rope_code < 10) {
            s32 n = rope_code - 1;
            rope = 2 - n % 3;
            limb = (s32)((f64)n * 0.3333333333333333) + 1;  // 0x8003B1A8
        } else {
            s32 n = rope_code - 11;
            rope = 2 - n % 3;
            limb = (s32)((f64)n * 0.3333333333333333) + 5;  // 0x8003B1B0
        }
        limb = (s16)limb;
        s32 limb_joint = mem_s8(0x80030828u + (u32)limb);  // the limb's joint record
        const u32 point = model + (u32)(limb_joint * 124);
        s32 side = ring_side_of_point(mem_f32(point + 0x54), mem_f32(point + 0x5C));
        rope_attach(s, (s16)limb, (s16)side, (s16)rope);
        rope_release(s, (s16)limb);
        mem_w8(A_LIMB_ROPE + 8u * (u32)(s32)s + (u32)limb, (u8)rope);
        mem_w8(A_LIMB_ROPE_SIDE + 8u * (u32)(s32)s + (u32)limb, (u8)side);
    }
}

// N64 0x8000B248: lets go of the rope limb `limb` holds, if any (clears the rope's holder, marks the limb free).
// No Mercy: rope_release (0x80013E40). No difference found.
void rope_release(s32 slot, s32 limb) {
    const s16 s = (s16)slot;
    const u32 limb_rope = A_LIMB_ROPE + 8u * (u32)(s32)s + (u32)(s32)(s16)limb;
    s32 rope = mem_s8(limb_rope);
    if (rope < 0)
        return;
    rope_attach(s, 0, mem_s8(A_LIMB_ROPE_SIDE + 8u * (u32)(s32)s + (u32)(s32)(s16)limb), rope);
    mem_w8(limb_rope, 0xFF);
}

// N64 0x8000DB90: shows (visible 1) or hides a wrestler's model through the top bit of its nodes' mode byte
// (node 1 +0x18, set on all the nodes by wrestler_nodes_mode_set); shown only once the model has loaded
// (0x800566E8 + slot negative). Returns `visible` (as s16), hiding always;
// showing returns 0 when the model has not loaded yet.
// No Mercy: wrestler_model_visible (0x800159FC). The mode byte is written here (No Mercy's decomp draws through a
// host hook); the original returns a value.
s16 wrestler_model_visible(s32 slot, s32 visible) {
    const s16 s = (s16)slot;
    const u32 mode_byte = A_MODEL_NODES + 5060u * (u32)(s32)s + 0xF4;  // node 1 + 0x18
    if ((s16)visible == 1) {
        if (mem_s8(0x800566E8u + (u32)(s32)s) >= 0)  // the model's load step (No Mercy A_MODEL_LOAD_STEP)
            return 0;
        wrestler_nodes_mode_set(s, (u8)(mem_u8(mode_byte) & 0x7F));
    } else {
        wrestler_nodes_mode_set(s, (u8)(mem_u8(mode_byte) | 0x80));
    }
    return (s16)visible;
}

// N64 0x80010060: records who holds rope `rope` (0-2) on ring side `side`: the slot and its limb (0 = nobody's limb),
// in the 12-byte side records at 0x8005A380 (4 bytes a rope).
// No Mercy: rope_attach (0x8002240C). No difference found.
void rope_attach(s32 slot, s32 limb, s32 side, s32 rope) {
    const u32 holder = 0x8005A380u + (u32)((s32)(s16)rope * 4) + (u32)((s32)(s16)side * 12);
    mem_w16(holder, (u16)slot);
    mem_w16(holder + 2, (u16)limb);
}

// N64 0x8001B3EC: (x, y, z, 1) x m for a row-major matrix with the translation in row 3: ox = m0 x + m4 y + m8 z
// + m12, oy and oz likewise from columns 1 and 2, each summed in that order in f32. x, y, z arrive in a1-a3 (the
// matrix pointer takes a0), the three outputs on the stack (sp+16, +20, +24).
// No Mercy: mtx_mul_point (0x80038B20). No difference found (identical machine code).
void mtx_mul_point(const f32 *m, f32 x, f32 y, f32 z, f32 *ox, f32 *oy, f32 *oz) {
    f32 sum = m[0] * x;
    f32 term_y = m[4] * y;
    f32 term_z = m[8] * z;
    sum = sum + term_y;
    sum = sum + term_z;
    *ox = sum + m[12];
    sum = m[1] * x;
    term_y = m[5] * y;
    term_z = m[9] * z;
    sum = sum + term_y;
    sum = sum + term_z;
    *oy = sum + m[13];
    sum = m[2] * x;
    term_y = m[6] * y;
    term_z = m[10] * z;
    sum = sum + term_y;
    sum = sum + term_z;
    *oz = sum + m[14];
}

// mtx_mul_point on a matrix in N64 RAM: the host routine on a copy. Not a separate original function (no N64 tag);
// No Mercy's nm_model.cpp keeps the same overload.
void mtx_mul_point(u32 m, f32 x, f32 y, f32 z, f32 *ox, f32 *oy, f32 *oz) {
    f32 host_m[16];
    for (u32 i = 0; i < 16; i++)
        host_m[i] = mem_f32(m + 4 * i);
    mtx_mul_point(host_m, x, y, z, ox, oy, oz);
}

// N64 0x800035B4: looks up archive file `id` (1-7657).
// - out[0] / out[1]: its ROM start and end (table entries with bit 0 cleared, plus the archive base 0xDAC50).
// - out[2]: its unpacked size.
// - out[3]: its packed length (end - start) when bit 0 of its start entry is set, else 0 (stored raw).
// No Mercy: file_lookup (0x80003BD0). The file count (7657 against 19458), the start / size table pointers
// (0x800482E0 / 0x800482E4) and the ROM base (0xDAC50) differ; the logic is the same.
void file_lookup(u32 *out, u16 id) {
    // Out of range (0, or 7658 up) the original spins on itself for good (0x800035D4: j 0x800035D4), hanging the
    // game; the hang is not reproduced.
    if (id == 0 || id >= 7658)
        RV_UNDECOMPILED("file_lookup: a file number out of range (the original hangs)");
    const u32 index = 4u * (u32)(u16)(id - 1);
    const u32 entry = mem_u32(0x800482E0u) + index;  // the file start table (No Mercy A_FILE_STARTS)
    const u32 start = mem_u32(entry);
    const u32 end = mem_u32(entry + 4);
    const u32 rom_start = (start & ~1u) + 0xDAC50u;  // the archive's ROM base (No Mercy A_ROM_FILES)
    const u32 rom_end = (end & ~1u) + 0xDAC50u;
    const u32 size = mem_u32(mem_u32(0x800482E4u) + index);  // the file size table (No Mercy A_FILE_SIZES)
    out[0] = rom_start;
    out[1] = rom_end;
    out[2] = size;
    out[3] = (start & 1) ? rom_end - rom_start : 0;
}

// N64 0x80009784: opens animation `anim` (an archive file) on wrestler `slot`'s stream record (252 bytes a slot at
// 0x800706A8): skips the file's 4-byte header, DMAs its first 256 bytes (fewer when the file is shorter) into the
// slot's frame data buffer (0x800485A0 + 4 * slot) and waits for them.
// - Record: +4 the anim, +6 cleared, +8 the frame data read pointer (the buffer), +0xC the ROM read address,
//   +0x10 the buffer write address, +0x14 the bytes still in ROM, +0x5C the DMA reply queue, +0x74 the OSIoMesg.
// - The whole data length (not just the 256 bytes) of the buffer is invalidated in the data cache first.
// No Mercy: anim_stream_open (0x80012A8C). No Mercy's double-buffers 98-byte keyframes; this one does a single
// blocking DMA of up to 256 bytes into one per-slot buffer, and sets the read pointer and the anim itself.
void anim_stream_open(s16 slot, s16 anim) {
    u32 info[4];
    file_lookup(info, (u16)anim);
    const u32 stream = 0x800706A8u + 252u * (u32)(s32)slot;  // the slot's animation stream record
    const u32 buffer_ptr = 0x800485A0u + 4u * (u32)(s32)slot;  // the slot's frame data buffer pointer
    mem_w32(stream + 0x0C, info[0] + 4);  // ROM read address, past the header
    mem_w32(stream + 0x10, mem_u32(buffer_ptr));  // write address: the buffer
    mem_w32(stream + 0x14, info[2] - 4);  // bytes left
    // osInvalDCache over the buffer for the whole data length
    func_8001C5B0(mem_u32(stream + 0x10), (s32)(info[2] - 4));
    s32 n = 256;
    if (mem_s32(stream + 0x14) < 256)
        n = mem_s32(stream + 0x14);
    const u32 queue = stream + 0x5C;  // the DMA reply OSMesgQueue (0x80070704 for slot 0)
    const u32 io_mesg = stream + 0x74;  // the OSIoMesg (0x8007071C for slot 0)
    const u32 rom_addr = mem_u32(stream + 0x0C);
    const u32 dram_addr = mem_u32(stream + 0x10);
    mem_w32(io_mesg + 0x04, queue);  // hdr.retQueue
    mem_w8(io_mesg + 0x02, 0);  // hdr.pri
    mem_w32(io_mesg + 0x10, (u32)n);  // size
    mem_w32(io_mesg + 0x0C, rom_addr);  // devAddr
    mem_w32(io_mesg + 0x08, dram_addr);  // dramAddr
    // Retried until the PI manager takes the request (PI handle at 0x8004859C, stored by anim_system_init).
    while (osEPiStartDma(mem_u32(0x8004859Cu), io_mesg, 0) != 0) {
    }
    mem_w16(stream + 0x04, (u16)anim);
    mem_w32(stream + 0x0C, mem_u32(stream + 0x0C) + (u32)n);
    mem_w32(stream + 0x10, mem_u32(stream + 0x10) + (u32)n);
    mem_w32(stream + 0x14, (u32)(mem_s32(stream + 0x14) - n));
    mem_w16(stream + 0x06, 0);
    mem_w32(stream + 0x08, mem_u32(buffer_ptr));  // read from the start of the buffer
    osRecvMesg(queue, 0, 1);  // OS_MESG_BLOCK: wait for the DMA
}

// The wrap of an angle in degrees to (-180, 180] that the original inlines five times (in f64, rounding to f32 on
// every step). Static helper of this function (no N64 address of its own).
static f32 blend_wrap_deg(f32 x) {
    f64 d = (f64)x;
    if (0.0 <= d) {
        if (180.0 < d) {  // 0x8003B148
            d = d - 360.0;  // 0x8003B150
            for (;;) {
                x = (f32)d;
                d = (f64)x;
                if (!(180.0 < d))
                    break;
                d = d - 360.0;
            }
        }
    } else if (d <= -180.0) {  // 0x8003B158
        d = (f64)x + 360.0;
        for (;;) {
            x = (f32)d;
            d = (f64)x;
            if (!(d <= -180.0))
                break;
            d = d + 360.0;
        }
    }
    return x;
}

// N64 0x80009D98: the first frames of a new animation lean wrestler `slot`'s pose toward the previous one by the
// frame's weight (f32 table at 0x80030834).
// - On frame 0, unless mode bit 4 is set: the previous pose (+0x24) is first re-centred on joint 1's (x and z).
// - Then for joints 1-19: a joint with no parent (s8 table 0x800307FC) moves its position toward the previous
//   one; each rotation's difference to the previous (+0x18) is wrapped to (-180, 180], flipped (x and z + 180)
//   when both x and z turn more than 110 degrees, and added times the weight.
// No Mercy: model_blend_prev (0x80012F48). No mode bit 8 (no y re-centring); the joint records are RDRAM
// (A_MODELS + 2852 * slot + 124 * j: rot +0, pos +0xC, prev_rot +0x18, prev_pos +0x24); the angle wrap is
// inlined (same code as No Mercy's angle_wrap_deg).
void model_blend_prev(s16 slot, s16 frame, s8 mode) {
    const u32 model = A_MODELS + 2852u * (u32)(s32)slot;
    if (frame == 0 && !(mode & 4)) {
        f32 pelvis_x = mem_f32(model + 124 + 0x24);  // joint 1's previous position
        f32 pelvis_z = mem_f32(model + 124 + 0x2C);
        for (u32 j = 1; j < 20; j++) {
            const u32 rec = model + 124 * j;
            mem_wf32(rec + 0x24, mem_f32(rec + 0x24) - pelvis_x);
            mem_wf32(rec + 0x2C, mem_f32(rec + 0x2C) - pelvis_z);
        }
    }
    const u32 weight_addr = 0x80030834u + 4u * (u32)(s32)frame;  // per-frame blend weight (No Mercy A_BLEND_WEIGHTS)
    for (u32 j = 1; j < 20; j++) {
        const u32 rec = model + 124 * j;
        if (mem_s8(0x800307FCu + j) == 0) {  // joint parent (No Mercy A_JOINT_PARENT)
            f32 step = mem_f32(rec + 0x24) - mem_f32(rec + 0x0C);
            step = step * mem_f32(weight_addr);
            mem_wf32(rec + 0x0C, mem_f32(rec + 0x0C) + step);
            step = mem_f32(rec + 0x28) - mem_f32(rec + 0x10);
            step = step * mem_f32(weight_addr);
            mem_wf32(rec + 0x10, mem_f32(rec + 0x10) + step);
            step = mem_f32(rec + 0x2C) - mem_f32(rec + 0x14);
            step = step * mem_f32(weight_addr);
            mem_wf32(rec + 0x14, mem_f32(rec + 0x14) + step);
        }
        mem_wf32(rec + 0x18, blend_wrap_deg(mem_f32(rec + 0x18) - mem_f32(rec + 0x00)));
        mem_wf32(rec + 0x1C, blend_wrap_deg(mem_f32(rec + 0x1C) - mem_f32(rec + 0x04)));
        mem_wf32(rec + 0x20, blend_wrap_deg(mem_f32(rec + 0x20) - mem_f32(rec + 0x08)));
        if (110.0 < (f64)absf_b(mem_f32(rec + 0x18)) && 110.0 < (f64)absf_b(mem_f32(rec + 0x20))) {  // 0x8003B160
            mem_wf32(rec + 0x18, blend_wrap_deg(mem_f32(rec + 0x18) + 180.0f));
            mem_wf32(rec + 0x20, blend_wrap_deg(mem_f32(rec + 0x20) + 180.0f));
        }
        f32 step = mem_f32(rec + 0x18) * mem_f32(weight_addr);
        mem_wf32(rec + 0x00, mem_f32(rec + 0x00) + step);
        step = mem_f32(rec + 0x1C) * mem_f32(weight_addr);
        mem_wf32(rec + 0x04, mem_f32(rec + 0x04) + step);
        step = mem_f32(rec + 0x20) * mem_f32(weight_addr);
        mem_wf32(rec + 0x08, mem_f32(rec + 0x08) + step);
    }
}

// N64 0x8001B1D0: the 4x4 identity into the f32 matrix at `m` (RDRAM), written row by row.
// No Mercy: mtx_identity (0x80038820). No difference found (the matrix is an RDRAM address, as rv_funcs.h
// declares it, not a host pointer).
void mtx_identity(u32 m) {
    for (u32 i = 0; i < 4; i++)
        for (u32 j = 0; j < 4; j++)
            mem_wf32(m + 16 * i + 4 * j, (i == j) ? 1.0f : 0.0f);
}

// mtx_identity's body for a host matrix (no N64 address of its own; the original mtx_scale calls
// mtx_identity (0x8001B1D0), which rv_funcs.h declares on an RDRAM matrix). Static helper of this file.
static void mtx_identity_host(f32 *m) {
    for (s32 i = 0; i < 4; i++)
        for (s32 j = 0; j < 4; j++)
            m[i * 4 + j] = (i == j) ? 1.0f : 0.0f;
}

// N64 0x8001BE70: a scale matrix (guScaleF): the identity with (x, y, z) on the diagonal and m[15] = 1.
// No Mercy: mtx_scale (0x80038A00). Also stores 1.0 into m[15] again after the identity (no effect).
void mtx_scale(f32 *m, f32 x, f32 y, f32 z) {
    mtx_identity_host(m);  // the original calls mtx_identity (0x8001B1D0) on m
    m[0] = x;
    m[5] = y;
    m[10] = z;
    m[15] = 1.0f;
}

// N64 0x8001C0F0: the identity with (x, y, z) in row 3 (m[12..14]): a translation matrix, at `m` (RDRAM).
// No Mercy: mtx_translate (0x80038AC0). No difference found (an RDRAM matrix, as rv_funcs.h declares it).
void mtx_translate(u32 m, f32 x, f32 y, f32 z) {
    mtx_identity(m);
    mem_wf32(m + 48, x);
    mem_wf32(m + 52, y);
    mem_wf32(m + 56, z);
}

// N64 0x8000946C: points wrestler `slot`'s animation stream (record 0x800706A8 + 252 x slot) at `frame` of
// `anim`. When the anim differs from the stream's (+0x18) or the frame is before the stream's start frame (+6),
// the stream is reopened: the limbs let go of the ropes (ropes_release_all), the archive file `anim` is looked up and
// the data from the 32-byte-aligned offset of the frame pair (98 bytes per two frames) is read again from ROM, the
// first chunk (up to 256 bytes) synchronously. Then the read pointer (+8) is set to the frame pair's data, the
// frame first clamped to the anim's frame count.
// - Stream record: +4 anim (events), +6 start frame, +8 read pointer, +0xC ROM address, +0x10 RAM address,
//   +0x14 bytes left, +0x18 anim, +0x1A frame, +0x5C an OSMesgQueue, +0x74 its OSIoMesg.
// - The slot's data buffer is the word 0x800485A0 + 4 x slot; it mirrors the file from its +4.
// No Mercy: anim_load (0x80012994).
void anim_load(s32 slot, s32 anim, s32 frame) {
    const s16 s = (s16)slot;
    const u32 rec = 0x800706A8u + 252u * (u32)(s32)s;  // the slot's animation stream record
    s16 at_frame = (s16)frame;                            // s4
    if ((s16)anim != mem_s16(rec + 0x18) || (s16)frame < mem_s16(rec + 0x06)) {
        ropes_release_all(s);  // the limbs let go of the ropes
        u32 info[4];
        file_lookup(info, (u16)anim);
        s32 off = ((s32)(s16)frame >> 1) * 98 & -32;  // the frame pair's offset, rounded down to 32 bytes
        mem_w32(rec + 0x0C, info[0] + 4 + (u32)off);                                  // ROM address
        mem_w32(rec + 0x10, mem_u32(0x800485A0u + 4u * (u32)(s32)s) + (u32)off);       // RAM address
        mem_w32(rec + 0x14, info[2] - (u32)(off + 4));                                // bytes left
        mem_w16(rec + 0x06, (u16)frame);                                              // start frame
        func_8001C5B0(mem_u32(rec + 0x10), mem_s32(rec + 0x14));  // osInvalDCache over the rest of the buffer
        s32 chunk = 256;
        if (mem_s32(rec + 0x14) < 256)
            chunk = mem_s32(rec + 0x14);
        const u32 queue = rec + 0x5C;  // 0x80070704 + 252 x slot
        const u32 io = rec + 0x74;     // 0x8007071C + 252 x slot: the OSIoMesg
        mem_w32(io + 0x04, queue);                 // hdr.retQueue
        mem_w8(io + 0x02, 0);                      // hdr.pri
        mem_w32(io + 0x10, (u32)chunk);            // size
        mem_w32(io + 0x0C, mem_u32(rec + 0x0C));   // devAddr
        mem_w32(io + 0x08, mem_u32(rec + 0x10));   // dramAddr
        while (osEPiStartDma(mem_u32(0x8004859C), io, 0) != 0) {  // 0x8004859C: the cart PI handle
        }
        mem_w16(rec + 0x1A, (u16)-1);
        mem_w16(rec + 0x04, (u16)anim);
        mem_w16(rec + 0x18, (u16)anim);
        mem_w32(rec + 0x0C, mem_u32(rec + 0x0C) + (u32)chunk);
        mem_w32(rec + 0x10, mem_u32(rec + 0x10) + (u32)chunk);
        mem_w32(rec + 0x14, mem_u32(rec + 0x14) - (u32)chunk);
        osRecvMesg(queue, 0, 1);  // wait for the first chunk
    }
    // The anim's frame count: u16 pairs at 0x8006A2B0, from anim 3641.
    s16 count = mem_s16(0x8006A2B2u + (u32)(((s32)mem_s16(rec + 0x18) - 3641) * 4));
    if (count < at_frame)
        at_frame = count;
    mem_w32(rec + 0x08, mem_u32(0x800485A0u + 4u * (u32)(s32)s) + (u32)(((s32)at_frame >> 1) * 98));
}

// N64 0x80009990: streams the next chunk (up to 128 bytes) of wrestler `slot`'s animation from ROM, when any is
// left (stream record 0x800706A8 + 252 x slot, +0x14). Double-buffered: two OSMesgQueues (24 bytes, +0x90) and
// two OSIoMesgs (24 bytes, +0xC0), the one in use by the u16 index +0xF8. The DMA starts on the current pair, then
// the index flips and, once a DMA has gone out before (u16 +0xFA), the previous one is waited for on the other
// queue; the first time only the flag is set. ROM / RAM addresses advance and bytes left shrink by the chunk.
// No Mercy: anim_stream_fetch (0x80011340).
void anim_stream_fetch(s16 slot) {
    const u32 rec = 0x800706A8u + 252u * (u32)(s32)slot;  // the slot's animation stream record
    s32 left = mem_s32(rec + 0x14);
    if (left == 0)
        return;
    s32 chunk = 128;
    if (left < 128)
        chunk = left;
    u16 idx = mem_u16(rec + 0xF8);  // 0x800707A0 + 252 x slot
    const u32 queue = rec + 0x90 + 24u * idx;  // 0x80070738 + ...
    const u32 io = rec + 0xC0 + 24u * idx;     // 0x80070768 + ...
    mem_w32(io + 0x04, queue);                 // hdr.retQueue
    mem_w8(io + 0x02, 0);                      // hdr.pri
    mem_w32(io + 0x0C, mem_u32(rec + 0x0C));   // devAddr
    mem_w32(io + 0x10, (u32)chunk);            // size
    mem_w32(io + 0x08, mem_u32(rec + 0x10));   // dramAddr
    while (osEPiStartDma(mem_u32(0x8004859C), io, 0) != 0) {  // 0x8004859C: the cart PI handle
    }
    idx ^= 1;
    if (mem_u16(rec + 0xFA) != 0)
        osRecvMesg(rec + 0x90 + 24u * idx, 0, 1);  // wait for the previous chunk
    else
        mem_w16(rec + 0xFA, 1);
    mem_w16(rec + 0xF8, idx);
    mem_w32(rec + 0x0C, mem_u32(rec + 0x0C) + (u32)chunk);
    mem_w32(rec + 0x10, mem_u32(rec + 0x10) + (u32)chunk);
    mem_w32(rec + 0x14, mem_u32(rec + 0x14) - (u32)chunk);
}

// Static helper (no N64 address of its own; the original repeats it inline five times): brings an angle
// difference into (-180, 180] by steps of 360, the test and each step in f64 and the value kept as f32.
static f32 frame_blend_wrap180(f32 d) {
    f64 dd = (f64)d;
    if (0.0 <= dd) {
        if (180.0 < dd) {
            do {
                d = (f32)(dd - 360.0);  // 0x8003B170
                dd = (f64)d;
            } while (180.0 < dd);
        }
    } else if (dd <= -180.0) {  // 0x8003B178
        do {
            d = (f32)(dd + 360.0);
            dd = (f64)d;
        } while (dd <= -180.0);
    }
    return d;
}

// N64 0x8000A3DC: the odd-frame pose: decodes the next keyframe of wrestler `slot`'s stream into scratch joint
// records and moves the model's joints part of the way to it.
// - anim_stream_fetch (stream the next chunk) runs first.
// - Joints 1-19 are decoded from the stream's read pointer (+8, not advanced here) into the scratch rotations
//   0x80070488 + 12 x j and positions 0x80070B28 + 12 x j.
// - The weight is the f32 0x80030848[phase % 3].
// - For each i 1-19, joint j = s8 0x800307E8[i] of the model block (A_MODELS + 2852 x slot, 124 x j):
//   - when s8 0x800307FC[j] is 0, its position (+0xC) moves by weight x (target - position);
//   - the rotation differences (target - rot, +0 / +4 / +8) are wrapped into (-180, 180] and kept in the scratch;
//   - when |dx| or |dz| is above 120, dx and dz each get 180 added and wrapped again (dy not);
//   - rot += difference x weight.
// No Mercy: model_decode_frame_interp (0x800132D8).
void model_decode_frame_interp(s16 slot, s16 phase) {
    const s32 weight_index = (s32)phase % 3;
    anim_stream_fetch(slot);
    {
        u32 src = mem_u32(0x800706B0u + 252u * (u32)(s32)slot);  // the stream's read pointer (+8)
        u32 rot = 0x80070494u;  // scratch rotations from joint 1
        u32 pos = 0x80070B34u;  // scratch positions from joint 1
        for (u32 j = 1; j < 20; j++) {
            src = anim_decode_joint(src, rot, pos);
            pos += 12;
            rot += 12;
        }
    }
    const u32 weight = 0x80030848u + (u32)((s32)(s16)weight_index * 4);  // f32[3]
    for (u32 i = 1; i < 20; i++) {
        const s32 j = mem_s8(0x800307E8u + i);  // the i-th joint in skeleton order
        const u32 joint = A_MODELS + 2852u * (u32)(s32)slot + (u32)(j * 124);
        const u32 tpos = 0x80070B28u + (u32)(j * 12);
        const u32 trot = 0x80070488u + (u32)(j * 12);
        if (mem_s8(0x800307FCu + (u32)j) == 0) {  // the joint follows its position
            f32 p = mem_f32(joint + 0xC);
            mem_wf32(joint + 0xC, p + (mem_f32(tpos + 0) - p) * mem_f32(weight));
            p = mem_f32(joint + 0x10);
            mem_wf32(joint + 0x10, p + (mem_f32(tpos + 4) - p) * mem_f32(weight));
            p = mem_f32(joint + 0x14);
            mem_wf32(joint + 0x14, p + (mem_f32(tpos + 8) - p) * mem_f32(weight));
        }
        mem_wf32(trot + 0, frame_blend_wrap180(mem_f32(trot + 0) - mem_f32(joint + 0)));
        mem_wf32(trot + 4, frame_blend_wrap180(mem_f32(trot + 4) - mem_f32(joint + 4)));
        mem_wf32(trot + 8, frame_blend_wrap180(mem_f32(trot + 8) - mem_f32(joint + 8)));
        if (120.0 < (f64)absf_b(mem_f32(trot + 0)) || 120.0 < (f64)absf_b(mem_f32(trot + 8))) {  // 0x8003B180
            // the same turn the other way round: x and z flipped by 180 degrees
            mem_wf32(trot + 0, frame_blend_wrap180(mem_f32(trot + 0) + 180.0f));
            mem_wf32(trot + 8, frame_blend_wrap180(mem_f32(trot + 8) + 180.0f));
        }
        mem_wf32(joint + 0, mem_f32(joint + 0) + mem_f32(trot + 0) * mem_f32(weight));
        mem_wf32(joint + 4, mem_f32(joint + 4) + mem_f32(trot + 4) * mem_f32(weight));
        mem_wf32(joint + 8, mem_f32(joint + 8) + mem_f32(trot + 8) * mem_f32(weight));
    }
}

// N64 0x8000B2B8: every limb (0-7) of wrestler `slot` that holds a rope lets go of it: rope_attach(slot, 0, side,
// rope) and the limb's rope byte back to -1.
// No Mercy: ropes_release_all (0x80013EB0).
void ropes_release_all(s16 slot) {
    const u32 ropes = A_LIMB_ROPE + 8u * (u32)(s32)slot;
    const u32 sides = A_LIMB_ROPE_SIDE + 8u * (u32)(s32)slot;
    for (u32 i = 0; i < 8; i++) {
        const u32 k = (u32)(s32)(s16)i;
        s8 rope = mem_s8(ropes + k);
        if (rope < 0)
            continue;
        // ? the limb argument is 0 for every limb (the asm passes a1 = 0, not i)
        rope_attach(slot, 0, mem_s8(sides + k), rope);
        mem_w8(ropes + k, (u8)-1);
    }
}
}  // namespace revenge
