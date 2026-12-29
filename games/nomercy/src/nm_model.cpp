// The posing of a wrestler's model (main segment): the animation stream from the ROM, the keyframe
// decode and the in-between frames, the blend from the previous animation, the skin matrices and the
// render tree, the root anchoring on an animation switch, and the frame events.
//
// Matrices are row-major 4 x 4 with row vectors (v' = v * M), so a product A * B applies A first.
// The joint records live in the slot's model block (g_models), the render tree in g_model_nodes,
// the stream state in g_anim_streams; the keyframe buffers are heap memory in the RDRAM image,
// filled from the ROM through the host (the original DMAs them).
#include "nm_globals.h"
#include "nm_funcs.h"
#include <cstring>
#include "nm_host.h"
#include "nm_main_object_fx.h"

namespace nm {

namespace {

// ---- the skeleton (main data segment) ----
enum : u32 {
    A_BIND_XY = 0x80047ED0,       // s8 (x, y) per joint 0-19: the bind pose
    A_ROPE_KINDS = 0x80047F20,    // s8[20]: rope push kind per frame-event code 200-219; also the limb of codes 240-243
    A_LIMB_JOINTS = 0x80047F38,   // s8[8]: the joint whose world point places limb 1-7 on a rope
    A_JOINT_FIT = 0x80047F40,     // s8[20]: -1 for a joint drawn at its bind offset, else a row of A_FIT_X
    A_FIT_SX = 0x80047F54,        // f32[5]: the model's part scale by build (x, y, z)
    A_FIT_SY = 0x80047F68,
    A_FIT_SZ = 0x80047F7C,
    A_FIT_Y = 0x80047FB8,         // f32[5]: part offset y by build
    A_FIT_Z = 0x80047FCC,         // f32[5]: part offset z by build
    A_FIT_X = 0x80047FE0,         // f32 *[]: rows of part offset x by build, picked by A_JOINT_FIT
    A_BLEND_WEIGHTS = 0x80047FF8, // f32[5]: 0.75 0.6 0.45 0.3 0.15, the blend from the previous pose
    A_INTERP_WEIGHTS = 0x8004800C,// f32[3]: 0.5 1/3 0.5, the in-between frame's step
    A_LAST_ABS_POS = 0x80069F10,  // Vec3: the last absolute joint position decoded (deltas add to it)
    A_BUILD = 0x8006A268,         // s8[4]: each slot's model build (1 from anim_system_init), indexes the fit tables
    A_FILE_SIZES = 0x80062C14,    // pointer to the archive's u32 unpacked sizes
    A_HAND_POSE = 0x80076588,     // u8[4]: each slot's hand shape 0-19
    A_CLIMBER_SLOT = 0x8009FDE0,    // u16: 1 + the slot drawn with the height offset below, 0 none (ring_tick, for the cage shake)
    A_CLIMBER_Y = 0x800A9352,       // s16: that slot's height offset
    A_ROM_FILES = 0x1BD150,       // ROM address of the archive's data
};
enum { NODE_SIZE = 220, NODES_PER_SLOT = 28 };

inline ModelJoint *joint(s32 slot, s32 j) { return &g_models[slot].joint[j - 1]; }
inline ModelNode *node(s32 slot, s32 j) { return &g_model_nodes[slot][j]; }
inline ModelNode *node_at(u32 addr) {
    u32 i = (addr - A_MODEL_NODES) / NODE_SIZE;
    return &g_model_nodes[i / NODES_PER_SLOT][i % NODES_PER_SLOT];
}
inline u32 node_addr(const ModelNode *n) {
    u32 i = (u32)(n - &g_model_nodes[0][0]);
    return A_MODEL_NODES + NODE_SIZE * i;
}

// ---- matrices (main segment) ----

}  // namespace

// N64 0x80038820
void mtx_identity(f32 *m) {
    for (s32 i = 0; i < 16; i++)
        m[i] = (i % 5 == 0) ? 1.0f : 0.0f;
}

// N64 0x80038AC0
void mtx_translate(f32 *m, f32 x, f32 y, f32 z) {
    mtx_identity(m);
    m[12] = x;
    m[13] = y;
    m[14] = z;
}

// N64 0x80038A00
void mtx_scale(f32 *m, f32 x, f32 y, f32 z) {
    mtx_identity(m);
    m[0] = x;
    m[5] = y;
    m[10] = z;
}

// N64 0x80010FC4
void mtx_set_translation(f32 *m, f32 x, f32 y, f32 z) {
    m[12] = x;
    m[13] = y;
    m[14] = z;
}

// N64 0x80010FD4: a turn of `deg` about y.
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

// N64 0x80010E50: the joint rotation from three Euler angles in degrees (the animations' convention).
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

// N64 0x80036140: the body's rotation from three Euler angles in degrees (a different convention
// from mtx_rotate_joint: the x turn is applied first).
void mtx_rotate_xyz_b(f32 *m, f32 ax, f32 ay, f32 az) {
    f32 deg_to_rad = mem_f32(0x80053790);  // pi / 180 again
    f32 rx = ax * deg_to_rad;
    f32 ry = ay * deg_to_rad;
    f32 rz = az * deg_to_rad;
    f32 sx = sinf_n64(rx);
    f32 cx = cosf_n64(rx);
    f32 sy = sinf_n64(ry);
    f32 cy = cosf_n64(ry);
    f32 sz = sinf_n64(rz);
    f32 cz = cosf_n64(rz);
    mtx_identity(m);
    f32 cycz = cy * cz;
    f32 cysz = cy * sz;
    f32 cxcz = cx * cz;
    f32 cxsy = cx * sy;
    f32 sxsy = sx * sy;
    f32 cxsz = cx * sz;
    f32 cxcy = cx * cy;
    f32 cxsycz = cxsy * cz;
    f32 sxsycz = sxsy * cz;
    f32 sxsysz = sxsy * sz;
    f32 sxcy = sx * cy;
    f32 sxsz = sx * sz;
    f32 m4 = sxsycz - cxsz;
    f32 sxcz = sx * cz;
    f32 nsy = -sy;
    f32 cxsysz = cxsy * sz;
    f32 m5 = sxsysz + cxcz;
    m[2] = nsy;
    m[0] = cycz;
    f32 m8 = cxsycz + sxsz;
    m[1] = cysz;
    m[10] = cxcy;
    m[6] = sxcy;
    f32 m9 = cxsysz - sxcz;
    m[4] = m4;
    m[5] = m5;
    m[8] = m8;
    m[9] = m9;
}

// N64 0x80001E08: out = a * b (row vectors: a applied first).
void mtx_mul(const f32 *a, const f32 *b, f32 *out) {
    for (s32 i = 0; i < 4; i++) {
        f32 row0 = a[4 * i], row1 = a[4 * i + 1], row2 = a[4 * i + 2], row3 = a[4 * i + 3];
        for (s32 j = 0; j < 4; j++) {
            f32 sum = row0 * b[j];
            f32 term1 = row1 * b[4 + j];
            f32 term2 = row2 * b[8 + j];
            f32 term3 = row3 * b[12 + j];
            sum = sum + term1;
            sum = sum + term2;
            sum = sum + term3;
            out[4 * i + j] = sum;
        }
    }
}

// N64 0x80038B20: (x, y, z, 1) * m.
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

// The matrix routines on matrices in N64 RAM (the scenery, HUD and object nodes keep theirs there): the host routine
// on a copy, written back word for word. Not separate original functions (no N64 tag).
void mtx_translate(u32 m, f32 x, f32 y, f32 z) {
    f32 host_m[16];
    mtx_translate(host_m, x, y, z);
    for (u32 i = 0; i < 16; i++)
        mem_wf32(m + 4 * i, host_m[i]);
}

void mtx_set_translation(u32 m, f32 x, f32 y, f32 z) {
    mem_wf32(m + 48, x);
    mem_wf32(m + 52, y);
    mem_wf32(m + 56, z);
}

void mtx_rotate_joint(u32 m, f32 ax, f32 ay, f32 az) {
    f32 host_m[16];
    for (u32 i = 0; i < 16; i++)
        host_m[i] = mem_f32(m + 4 * i);
    mtx_rotate_joint(host_m, ax, ay, az);
    for (u32 i = 0; i < 16; i++)
        mem_wf32(m + 4 * i, host_m[i]);
}

void mtx_identity(u32 m) {
    for (u32 i = 0; i < 16; i++)
        mem_wf32(m + 4 * i, (i % 5 == 0) ? 1.0f : 0.0f);
}

// mtx_mul on matrices in N64 RAM. The original writes each element of out as soon as it is formed (row by row, a's
// row read first), so out == a or out == b behaves as it does there: the copies alias the same way.
void mtx_mul(u32 a, u32 b, u32 out) {
    f32 ha[16], hb[16], ho[16];
    for (u32 i = 0; i < 16; i++) {
        ha[i] = mem_f32(a + 4 * i);
        hb[i] = mem_f32(b + 4 * i);
    }
    f32 *b_copy = (b == a) ? ha : hb;
    f32 *out_copy = (out == a) ? ha : (out == b) ? b_copy : ho;
    mtx_mul(ha, b_copy, out_copy);
    for (u32 i = 0; i < 16; i++)
        mem_wf32(out + 4 * i, out_copy[i]);
}

void mtx_mul_point(u32 m, f32 x, f32 y, f32 z, f32 *ox, f32 *oy, f32 *oz) {
    f32 host_m[16];
    for (u32 i = 0; i < 16; i++)
        host_m[i] = mem_f32(m + 4 * i);
    mtx_mul_point(host_m, x, y, z, ox, oy, oz);
}

// node_tree_update (0x80002268) on a tree of nodes in N64 RAM (the scenery, HUD and fade nodes; the wrestlers' trees
// are the host ModelNode records below): the same walk, each sibling's world = local (+28) x its parent's world (+92),
// or a copy of local at a root, then its children. Not a separate original function (no N64 tag).
void node_tree_update(u32 n) {
    for (; n; n = mem_u32(n + 8)) {
        const u32 parent = mem_u32(n + 0);
        if (parent == 0) {
            for (u32 i = 0; i < 16; i++)
                mem_w32(n + 92 + 4 * i, mem_u32(n + 28 + 4 * i));  // bcopy(local, world)
        } else {
            f32 local[16], parent_world[16], world[16];
            for (u32 i = 0; i < 16; i++) {
                local[i] = mem_f32(n + 28 + 4 * i);
                parent_world[i] = mem_f32(parent + 92 + 4 * i);
            }
            mtx_mul(local, parent_world, world);
            for (u32 i = 0; i < 16; i++)
                mem_wf32(n + 92 + 4 * i, world[i]);
        }
        if (mem_u32(n + 4))
            node_tree_update(mem_u32(n + 4));
    }
}

namespace {

// N64 0x80002268: world = local * parent's world down the tree (a root's world is its local
// matrix, which model_animate builds for the body).
void node_tree_update(ModelNode *n) {
    for (; n; n = n->next ? node_at(n->next) : nullptr) {
        if (n->parent == 0)
            std::memcpy(n->world, n->local, sizeof n->world);  // bcopy(local, world)
        else
            mtx_mul(n->local, node_at(n->parent)->world, n->world);
        if (n->child)
            node_tree_update(node_at(n->child));
    }
}

// ---- angles ----

}  // namespace

// N64 0x8000567C
f32 absf_b(f32 x) {
    if ((f64)x < 0.0)
        x = -x;
    return x;
}

namespace {


// N64 0x80011270: wraps an angle in degrees to (-180, 180].
f32 angle_wrap_deg(f32 x) {
    f64 d = (f64)x;
    if (0.0 <= d) {
        if (180.0 < d) {
            d = d - 360.0;
            for (;;) {
                x = (f32)d;
                if (!(180.0 < (f64)x))
                    break;
                d = (f64)x - 360.0;
            }
        }
    } else if (d <= -180.0) {
        d = (f64)x + 360.0;
        for (;;) {
            x = (f32)d;
            if (!((f64)x <= -180.0))
                break;
            d = (f64)x + 360.0;
        }
    }
    return x;
}

// N64 0x80011324: b - a, the short way round.
f32 angle_diff_deg(f32 a, f32 b) { return angle_wrap_deg(b - a); }

// ---- the animation stream ----

}  // namespace

// N64 0x80003BD0: looks up archive file `id` (1-19458).
// - out[0] / out[1]: its ROM start and end.
// - out[2]: its unpacked size.
// - out[3]: its packed length (0 when stored raw).
void file_lookup(u32 *out, u16 id) {
    // Out of range (0, or 19459 up after the u16 cut) the original spins on itself for good (0x80003BEC: j
    // 0x80003BEC), hanging the game. Every caller passes a fixed file number or one from the game's own tables
    // (move animations, textures, music), which should all be in range (not checked entry by entry), so play is not expected to reach it; the hang is not reproduced.
    if (id == 0 || id >= 19459)
        NM_UNDECOMPILED("file_lookup: a file number out of range (the original hangs)");
    u32 entry = mem_u32(A_FILE_STARTS) + 4u * (u32)(id - 1);
    u32 start = mem_u32(entry);
    u32 end = mem_u32(entry + 4);
    out[0] = (start & ~1u) + A_ROM_FILES;
    out[1] = (end & ~1u) + A_ROM_FILES;
    out[2] = mem_u32(mem_u32(A_FILE_SIZES) + 4u * (u32)(id - 1));
    out[3] = (start & 1) ? out[1] - out[0] : 0;
}

// N64 0x80011340: fetches the next keyframe (at most 98 bytes) into buf[cur_buf], waits for the
// fetch before it, and makes the buffer that holds that one current. `pri` is the DMA priority.
void anim_stream_fetch(s32 slot, s32 pri) {
    AnimStream *stream = &g_anim_streams[slot];
    if (stream->bytes_left == 0)
        return;
    u8 cur_buf = stream->cur_buf;
    s32 n = stream->bytes_left < 98 ? stream->bytes_left : 98;
    (void)pri;
    // The original starts a PI DMA of n bytes from rom_next to buf[cur_buf] (OSIoMesg at +0x88 + 24 *
    // cur_buf, reply queue at +0x58 + 24 * cur_buf); the host copies them now.
    host_rom_read(stream->rom_next, g_ram + ram_off(stream->buf[cur_buf]), (u32)n);
    cur_buf ^= 1;
    if (stream->dma_pending) {
        // osRecvMesg on the other buffer's queue: that fetch is complete here.
    }
    stream->cur_buf = cur_buf;
    stream->dma_pending = 1;
    stream->rom_next = stream->rom_next + (u32)n;
    stream->bytes_left = stream->bytes_left - n;
}

// N64 0x80012B24: moves the stream on a keyframe: fetches the one after next, or when the file is
// exhausted waits for the last fetch and makes its buffer current.
void anim_stream_advance(s32 slot) {
    AnimStream *stream = &g_anim_streams[slot];
    if (stream->bytes_left != 0) {
        anim_stream_fetch(slot, 0);
        return;
    }
    if (stream->dma_pending) {
        u8 cur_buf = stream->cur_buf ^ 1;
        // osRecvMesg on that buffer's queue
        stream->cur_buf = cur_buf;
        stream->dma_pending = 0;
    }
}

namespace {

// N64 0x80012A8C: starts streaming animation `anim` (an archive file stored raw): the first
// keyframe, then the second.
void anim_stream_open(s32 slot, s16 anim) {
    AnimStream *stream = &g_anim_streams[slot];
    u32 info[4];
    file_lookup(info, (u16)anim);
    stream->rom_next = info[0] + 4;
    stream->bytes_left = (s32)info[2] - 4;
    anim_stream_fetch(slot, 1);
    stream->anim = anim;
    anim_stream_advance(slot);
}

// N64 0x800135D0: decodes one joint: a word with three 10-bit angles (x 360 / 1024 degrees).
// - Bit 31 adds a position:
//   - Bit 30 clear: absolute, a word of 11 / 11 / 10-bit sign-magnitude units.
//   - Bit 30 set: a delta from the last absolute one, three sign-magnitude bytes x 0.5.
// - Returns the next source byte.
const u8 *anim_decode_joint(const u8 *src, Vec3 *rot, Vec3 *pos) {
    u32 rot_word = (u32)src[0] << 24 | (u32)src[1] << 16 | (u32)src[2] << 8 | src[3];
    src += 4;
    u32 has_pos = rot_word & 0x80000000u;
    u32 is_delta = rot_word & 0x40000000u;
    rot->x = (f32)((f64)(f32)(s32)(rot_word & 0x3FF) * 0.3515625);
    rot->y = (f32)((f64)(f32)(s32)((rot_word >> 10) & 0x3FF) * 0.3515625);
    rot->z = (f32)((f64)(f32)(s32)((rot_word >> 20) & 0x3FF) * 0.3515625);
    if (!has_pos)
        return src;
    if (is_delta) {
        s32 x = src[0] & 0x7F, y = src[1] & 0x7F, z = src[2] & 0x7F;
        if (src[0] & 0x80)
            x = -x;
        if (src[1] & 0x80)
            y = -y;
        if (src[2] & 0x80)
            z = -z;
        src += 3;
        pos->x = (f32)x;
        pos->y = (f32)y;
        pos->z = (f32)z;
        pos->x = (f32)((f64)pos->x * 0.5);
        pos->z = (f32)((f64)pos->z * 0.5);
        pos->y = (f32)((f64)pos->y * 0.5);
        pos->x = pos->x + mem_f32(A_LAST_ABS_POS);
        pos->y = pos->y + mem_f32(A_LAST_ABS_POS + 4);
        pos->z = pos->z + mem_f32(A_LAST_ABS_POS + 8);
        return src;
    }
    u32 pos_word = (u32)src[0] << 24 | (u32)src[1] << 16 | (u32)src[2] << 8 | src[3];
    src += 4;
    s32 x = (s32)(pos_word & 0x3FF), y = (s32)((pos_word >> 11) & 0x3FF), z = (s32)((pos_word >> 22) & 0x1FF);
    if (pos_word & 0x400)
        x = -x;
    if ((pos_word >> 11) & 0x400)
        y = -y;
    if ((pos_word >> 22) & 0x200)
        z = -z;
    pos->x = (f32)x;
    pos->y = (f32)y;
    pos->z = (f32)z;
    mem_wf32(A_LAST_ABS_POS, pos->x);
    mem_wf32(A_LAST_ABS_POS + 4, pos->y);
    mem_wf32(A_LAST_ABS_POS + 8, pos->z);
    return src;
}

// N64 0x80013234: decodes the current keyframe (buf[cur_buf]) into joints 1-19.
void model_decode_frame(s32 slot) {
    const AnimStream *stream = &g_anim_streams[slot];
    const u8 *src = g_ram + ram_off(stream->buf[stream->cur_buf]);
    for (s32 j = 1; j < 20; j++) {
        ModelJoint *bone = joint(slot, j);
        src = anim_decode_joint(src, &bone->rot, &bone->pos);
    }
}

// N64 0x800132D8: an in-between frame: moves the stream on, decodes the next keyframe and moves
// every joint toward it by the phase's weight (angles the short way round, with the Euler flip
// when x or z would turn more than 120 degrees).
void model_decode_frame_interp(s32 slot, s32 phase) {
    Vec3 target_rot[20], target_pos[20];
    f32 weight = mem_f32(A_INTERP_WEIGHTS + 4 * (u32)(phase % 3));
    anim_stream_advance(slot);
    const AnimStream *stream = &g_anim_streams[slot];
    const u8 *src = g_ram + ram_off(stream->buf[stream->cur_buf]);
    for (s32 j = 1; j < 20; j++)
        src = anim_decode_joint(src, &target_rot[j], &target_pos[j]);
    for (s32 k = 1; k < 20; k++) {
        s32 j = mem_s8(A_JOINT_ORDER + k);
        ModelJoint *bone = joint(slot, j);
        if (mem_s8(A_JOINT_PARENT + j) == 0) {
            f32 step = target_pos[j].x - bone->pos.x;
            step = step * weight;
            bone->pos.x = bone->pos.x + step;
            step = target_pos[j].y - bone->pos.y;
            step = step * weight;
            bone->pos.y = bone->pos.y + step;
            step = target_pos[j].z - bone->pos.z;
            step = step * weight;
            bone->pos.z = bone->pos.z + step;
        }
        target_rot[j].x = angle_diff_deg(bone->rot.x, target_rot[j].x);
        target_rot[j].y = angle_diff_deg(bone->rot.y, target_rot[j].y);
        target_rot[j].z = angle_diff_deg(bone->rot.z, target_rot[j].z);
        if (120.0 < (f64)absf_b(target_rot[j].x) || 120.0 < (f64)absf_b(target_rot[j].z)) {
            target_rot[j].x = angle_wrap_deg(target_rot[j].x + 180.0f);
            target_rot[j].z = angle_wrap_deg(target_rot[j].z + 180.0f);
        }
        f32 step = target_rot[j].x * weight;
        bone->rot.x = bone->rot.x + step;
        step = target_rot[j].y * weight;
        bone->rot.y = bone->rot.y + step;
        step = target_rot[j].z * weight;
        bone->rot.z = bone->rot.z + step;
    }
}

// N64 0x80012F48: the first frames of a new animation (0-4) lean toward the previous pose by the
// frame's weight.
// - On frame 0, unless mode bit 4 is set: the previous pose is first re-centred on its pelvis (x and z;
//   y too with mode bit 8).
void model_blend_prev(s32 slot, s32 frame, s8 mode) {
    if (frame == 0 && !(mode & 4)) {
        f32 pelvis_x = joint(slot, 1)->prev_pos.x;
        f32 pelvis_z = joint(slot, 1)->prev_pos.z;
        for (s32 j = 1; j < 20; j++) {
            ModelJoint *bone = joint(slot, j);
            bone->prev_pos.x = bone->prev_pos.x - pelvis_x;
            bone->prev_pos.z = bone->prev_pos.z - pelvis_z;
        }
        if (mode & 8) {
            f32 pelvis_y = joint(slot, 1)->prev_pos.y;
            for (s32 j = 1; j < 20; j++) {
                ModelJoint *bone = joint(slot, j);
                bone->prev_pos.y = bone->prev_pos.y - pelvis_y;
            }
        }
    }
    f32 weight = mem_f32(A_BLEND_WEIGHTS + 4 * (u32)frame);
    for (s32 j = 1; j < 20; j++) {
        ModelJoint *bone = joint(slot, j);
        if (mem_s8(A_JOINT_PARENT + j) == 0) {
            f32 step = bone->prev_pos.x - bone->pos.x;
            step = step * weight;
            bone->pos.x = bone->pos.x + step;
            step = bone->prev_pos.y - bone->pos.y;
            step = step * weight;
            bone->pos.y = bone->pos.y + step;
            step = bone->prev_pos.z - bone->pos.z;
            step = step * weight;
            bone->pos.z = bone->pos.z + step;
        }
        bone->prev_rot.x = angle_diff_deg(bone->rot.x, bone->prev_rot.x);
        bone->prev_rot.y = angle_diff_deg(bone->rot.y, bone->prev_rot.y);
        bone->prev_rot.z = angle_diff_deg(bone->rot.z, bone->prev_rot.z);
        if (110.0 < (f64)absf_b(bone->prev_rot.x) && 110.0 < (f64)absf_b(bone->prev_rot.z)) {
            bone->prev_rot.x = angle_wrap_deg(bone->prev_rot.x + 180.0f);
            bone->prev_rot.z = angle_wrap_deg(bone->prev_rot.z + 180.0f);
        }
        f32 step = bone->prev_rot.x * weight;
        bone->rot.x = bone->rot.x + step;
        step = bone->prev_rot.y * weight;
        bone->rot.y = bone->rot.y + step;
        step = bone->prev_rot.z * weight;
        bone->rot.z = bone->rot.z + step;
    }
}

// N64 0x80012BE0: walks the joints in order and builds each one's skin matrix.
// - A child's position is its parent's plus the bind offset turned by the parent's rotation.
// - The joint matrix is its rotation and position.
// - The node's local matrix is the part's fit (its bind offset, or the build's scale and offsets)
//   times that.
// - The joint's rot / pos are kept as the previous frame's.
void model_build_skin(s32 slot) {
    f32 joint_mtx[20][16];
    f32 fit[16];
    for (s32 k = 1; k < 20; k++) {
        s32 j = mem_s8(A_JOINT_ORDER + k);
        ModelJoint *bone = joint(slot, j);
        ModelNode *bone_node = node(slot, j);
        s32 parent = mem_s8(A_JOINT_PARENT + j);
        s32 bind_x = mem_s8(A_BIND_XY + 2 * j), bind_y = mem_s8(A_BIND_XY + 2 * j + 1);
        if (parent != 0) {
            s32 parent_bind_x = mem_s8(A_BIND_XY + 2 * parent), parent_bind_y = mem_s8(A_BIND_XY + 2 * parent + 1);
            mtx_mul_point(joint_mtx[parent], (f32)(bind_x - parent_bind_x), (f32)(bind_y - parent_bind_y), 0.0f,
                          &bone->pos.x, &bone->pos.y, &bone->pos.z);
        }
        mtx_rotate_joint(joint_mtx[j], bone->rot.x, bone->rot.y, bone->rot.z);
        mtx_set_translation(joint_mtx[j], bone->pos.x, bone->pos.y, bone->pos.z);
        s32 fit_row = mem_s8(A_JOINT_FIT + j);
        if (fit_row == -1) {
            mtx_translate(fit, (f32)-bind_x, (f32)-bind_y, 0.0f);
        } else {
            u32 build_offset = 4 * (u32)mem_s8(A_BUILD + slot);
            mtx_scale(fit, mem_f32(A_FIT_SX + build_offset), mem_f32(A_FIT_SY + build_offset),
                      mem_f32(A_FIT_SZ + build_offset));
            f32 offset_y = mem_f32(A_FIT_Y + build_offset) - (f32)bind_y;
            f32 offset_x = mem_f32(mem_u32(A_FIT_X + 4 * (u32)fit_row) + build_offset) - (f32)bind_x;
            mtx_set_translation(fit, offset_x, offset_y, mem_f32(A_FIT_Z + build_offset));
        }
        mtx_mul(fit, joint_mtx[j], bone_node->local);
        bone->prev_pos = bone->pos;
        bone->prev_rot = bone->rot;
    }
}

// N64 0x80017160: the slot's hand shape (0-19).
void anim_hand_pose_set(s32 slot, s32 pose) {
    if (pose < 20)
        mem_w8(A_HAND_POSE + (u32)slot, (u8)pose);
}

// N64 0x8002240C: records who holds rope `rope` (0-2) on ring side `side`: the slot and its limb.
void rope_attach(s32 slot, s32 limb, s32 side, s32 rope) {
    u32 holder = A_ROPE_HOLDERS + 4 * (u32)rope + 12 * (u32)side;
    mem_w16(holder, (u16)slot);
    mem_w16(holder + 2, (u16)limb);
}

// N64 0x80013E40: lets go of the rope limb `limb` holds, if any.
void rope_release(s32 slot, s32 limb) {
    u32 limb_rope = A_LIMB_ROPE + 8 * (u32)slot + (u32)limb;
    s32 rope = mem_s8(limb_rope);
    if (rope < 0)
        return;
    rope_attach(slot, 0, mem_s8(A_LIMB_ROPE_SIDE + 8 * (u32)slot + (u32)limb), rope);
    mem_w8(limb_rope, 0xFF);
}

}  // namespace

// N64 0x80013EB0
void ropes_release_all(s32 slot) {
    for (s32 limb = 0; limb < 8; limb++)
        rope_release(slot, limb);
}

namespace {

// The ring side (0-3) nearest a world point: by which diagonal half-plane (x, z) falls in.
s32 side_of_point(f32 x, f32 z) {
    if (z <= x)
        return (-z <= x) ? 1 : 2;
    return (-z <= x) ? 0 : 3;
}

// N64 0x80013860: fires the animation's (frame, event) byte pairs (file 703 record bytes 20-35)
// whose frame is `frame`. By event code:
// - 1-169: a sound.
// - 170-175: a special.
// - 176-195: a hand shape.
// - 200-219: a rope push.
// - 220-243: a limb grabbing or releasing a rope.
void anim_frame_events(s32 slot, s32 frame) {
    const AnimStream *stream = &g_anim_streams[slot];
    u32 event = mem_u32(A_ANIM_RECORDS) + 36 * (u32)(stream->anim - 11737) + 20;  // anim_events_ptr (0x80011D30)
    if (event == 0)
        return;
    const ModelBlock *model = &g_models[slot];
    for (s32 i = 0; i < 8; i++, event += 2) {
        s32 code = mem_u8(event + 1);
        if (code == 0 || mem_u8(event) != frame)
            continue;
        if (code < 170) {
            if (mem_s16(A_ANIM_SOUND_ON) != 0)
                host_sfx_slot(slot, code | 0x100);
            continue;
        }
        if (code < 176) {
            host_anim_event_special(slot, code - 170);
            continue;
        }
        if (code < 200) {
            anim_hand_pose_set(slot, code - 176);
            continue;
        }
        if (code - 200 < 20) {
            s32 kind = mem_s8(A_ROPE_KINDS + (u32)(code - 200));
            const Vec3 *root = &model->joint[0].pt_a_world;
            if (kind == 6 && 280.0 <= (f64)root->z)
                kind = 0;
            if (kind == 10 && (f64)model->translation.y == 0.0)
                kind = 0;
            if (kind <= 0)
                continue;
            f32 wx = root->x, wz = root->z;
            s32 side = side_of_point(wx, wz);
            s32 quarter = (s32)(((f64)-model->yaw + 45.0) * 0.011111111111111112);
            s32 facing_side = quarter + 2;
            if (kind == 9) {
                side = quarter + 3;
            } else if ((side & 1) != (facing_side & 1)) {
                if (side & 1)
                    side = (0.0f <= wz) ? 0 : 2;
                else
                    side = (0.0f <= wx) ? 1 : 3;
            }
            side = (s16)side % 4;
            f32 along = (side & 1) ? wz : wx;
            if (kind == 6 && 230.0f <= wz)
                kind = 12;
            host_rope_push(kind, side, along);
            continue;
        }
        s32 rope_code = code - 220;
        if (rope_code >= 20) {
            rope_release(slot, mem_s8(A_ROPE_KINDS + (u32)rope_code));
            continue;
        }
        if (rope_code % 10 == 0) {
            if (rope_code < 10) {
                rope_release(slot, 1);
                rope_release(slot, 2);
                rope_release(slot, 3);
            } else {
                rope_release(slot, 5);
                rope_release(slot, 6);
                rope_release(slot, 7);
            }
            continue;
        }
        s32 limb, rope;
        if (rope_code < 10) {
            rope = 2 - (rope_code - 1) % 3;
            limb = (s32)((f64)(rope_code - 1) * 0.3333333333333333) + 1;
        } else {
            rope = 2 - (rope_code - 11) % 3;
            limb = (s32)((f64)(rope_code - 11) * 0.3333333333333333) + 5;
        }
        const Vec3 *limb_point = &model->joint[mem_s8(A_LIMB_JOINTS + (u32)limb) - 1].pt_a_world;
        s32 side = side_of_point(limb_point->x, limb_point->z);
        rope_attach(slot, limb, side, rope);
        rope_release(slot, limb);
        mem_w8(A_LIMB_ROPE + 8 * (u32)slot + (u32)limb, (u8)rope);
        mem_w8(A_LIMB_ROPE_SIDE + 8 * (u32)slot + (u32)limb, (u8)side);
    }
}

// A tilt in 1/4096 turns (as the ladder states keep it) to whole degrees, the long way round
// ((4096 - t) * 360 / 4096, truncated; then taken mod 4096, not 360, so not wrapped into one turn).
f32 tilt_to_degrees(s32 tilt) {
    if (tilt == 0)
        return 0.0f;
    s32 scaled = (4096 - tilt) * 360;
    s32 degrees = scaled / 4096;
    s32 wrapped = degrees - (degrees / 4096) * 4096;
    return (f32)wrapped;
}

// Builds the body's matrix from the yaw and tilts, the drawn translation and the stream's scale.
void body_matrix(s32 slot, f32 yaw, f32 tilt_x, f32 tilt_z, const Vec3 *translation, f32 *out) {
    f32 yaw_mtx[16], tilt_mtx[16], body[16];
    mtx_rotate_y(yaw_mtx, yaw);
    mtx_rotate_xyz_b(tilt_mtx, tilt_x, 0.0f, tilt_z);
    mtx_mul(tilt_mtx, yaw_mtx, body);
    mtx_set_translation(body, translation->x, translation->y, translation->z);
    mtx_mul(g_anim_streams[slot].scale, body, out);
}

}  // namespace

// The point (x, 0, z) on a ladder, turned by its tilts (+0x50, +0x54) and yaw (+0x5C), in 4096ths of a
// turn (ladder_pose, ladder_object_update; they build the rotation with mtx_rotate_xyz_b and mtx_mul_obj,
// 0x80038900, the same product as mtx_mul).
Vec3 ladder_point(u32 ladder, f32 x, f32 z) {
    f32 rot[16], yaw_mtx[16];
    const f64 to_degrees = 0.087890625;
    mtx_rotate_xyz_b(rot, (f32)((f64)mem_s32(ladder + 0x50) * to_degrees), 0.0f,
                     (f32)((f64)mem_s32(ladder + 0x54) * to_degrees));
    mtx_rotate_xyz_b(yaw_mtx, 0.0f, (f32)((f64)-mem_s32(ladder + 0x5C) * to_degrees), 0.0f);
    mtx_mul(rot, yaw_mtx, rot);
    Vec3 point;
    mtx_mul_point(rot, x, 0.0f, z, &point.x, &point.y, &point.z);
    return point;
}

// N64 0x80012130: poses wrestler `slot`'s model for `frame` of `anim`.
// - Opens the stream on a change (or a restart at frame 0).
// - Decodes the frame: keyframes on even frames, the halfway pose on odd ones.
// - Blends the first five frames of a new animation from the previous pose (mode bit 2).
// - Aims the head by `lean`, then builds the skin matrices.
// - With mode bit 1: moves *pos so that the root joint stays where the previous animation left it
//   (x and z; y too with bit 8).
// - Then the body's world matrix from pos (x mirrored), facing and the tilts, the whole render tree,
//   the world points of every joint, and the frame's events.
// (The original takes pos and facing as one (x, y, z, facing) record.)
void model_animate(s32 slot, s32 anim, s32 frame, Vec3 *pos, s32 facing, const Vec3 *lean, s8 mode, s32 tilt_a,
                   s32 tilt_b) {
    AnimStream *stream = &g_anim_streams[slot];
    ModelBlock *model = &g_models[slot];
    s16 carry_y = 0;
    if ((s16)slot == (s16)(mem_u16(A_CLIMBER_SLOT) - 1))
        carry_y = mem_s16(A_CLIMBER_Y);
    s32 anchor = 0;
    s16 posed = 0;
    f32 tilt_x = tilt_to_degrees(tilt_a);
    f32 tilt_z = tilt_to_degrees(-tilt_b);  // the asm converts this one as (4096 + t), not (4096 - t)
    f32 yaw = -(f32)((f64)(facing + 2048) * 0.087890625);
    Vec3 saved_root = {0.0f, 0.0f, 0.0f};
    if ((s16)anim != stream->anim) {
        stream->frame = -1;
        anim_hand_pose_set(slot, 0);
        frame = 0;
    }
    if ((s16)frame == 0 && stream->frame != 0) {
        stream->same_anim = (u8)((s16)anim == stream->anim);
        anim_stream_open(slot, (s16)anim);
        ropes_release_all(slot);
        stream->anim = (s16)anim;
        if (stream->first == 0) {
            saved_root = model->joint[0].pt_a_world;
            anchor = 1;
        }
    }
    if ((s16)frame != stream->frame) {
        stream->frame = (s16)frame;
        s32 count = (s16)anim_frame_count((s16)anim);
        if ((s16)frame < count) {
            if ((frame & 1) && (s16)frame != count - 1) {
                model_decode_frame_interp(slot, 0);
            } else {
                model_decode_frame(slot);
                if ((s16)frame == count - 2)
                    anim_stream_advance(slot);
            }
            if ((mode & 2) && stream->first == 0 && (s16)frame < 5 && stream->same_anim == 0)
                model_blend_prev(slot, (s16)frame, mode);
            if (lean) {
                ModelJoint *head = &model->joint[4];
                head->rot.x = (f32)((f64)lean->x + 180.0);
                head->rot.z = 180.0f;
                head->rot.y = lean->y;
            }
            model_build_skin(slot);
            posed = 1;
        }
    }
    if ((mode & 1) && anchor) {
        // The root joint's place under the previous translation and the new pose: the body matrix
        // goes straight into node 1's parent's world matrix, node 1 follows.
        ModelNode *root_node = node(slot, 1);
        body_matrix(slot, yaw, tilt_x, tilt_z, &model->translation, node_at(root_node->parent)->world);
        mtx_mul(root_node->local, node_at(root_node->parent)->world, root_node->world);
        ModelJoint *root = &model->joint[0];
        mtx_mul_point(root_node->world, root->pt_a.x, root->pt_a.y, root->pt_a.z, &root->pt_a_world.x,
                      &root->pt_a_world.y, &root->pt_a_world.z);
        root->pt_a_world.x = -root->pt_a_world.x;
        f32 shift = saved_root.x - root->pt_a_world.x;
        pos->x = pos->x + shift;
        shift = saved_root.z - root->pt_a_world.z;
        pos->z = pos->z + shift;
        if (mode & 8) {
            shift = saved_root.y - root->pt_a_world.y;
            pos->y = pos->y + shift;
        }
    }
    model->translation.x = -pos->x;
    model->translation.y = pos->y + (f32)carry_y;
    model->translation.z = pos->z;
    body_matrix(slot, yaw, tilt_x, tilt_z, &model->translation, node(slot, 0)->local);
    node_tree_update(node(slot, 0));
    model->yaw = yaw;
    for (s32 j = 1; j < 23; j++) {
        if (j == 20 || j == 21)
            continue;
        ModelJoint *bone = joint(slot, j);
        const ModelNode *bone_node = node(slot, j);
        bone->yaw = bone->rot.y + yaw;
        mtx_mul_point(bone_node->world, bone->pt_a.x, bone->pt_a.y, bone->pt_a.z, &bone->pt_a_world.x,
                      &bone->pt_a_world.y, &bone->pt_a_world.z);
        bone->pt_a_world.x = -bone->pt_a_world.x;
        mtx_mul_point(bone_node->world, bone->pt_b.x, bone->pt_b.y, bone->pt_b.z, &bone->pt_b_world.x,
                      &bone->pt_b_world.y, &bone->pt_b_world.z);
        bone->pt_b_world.x = -bone->pt_b_world.x;
    }
    if (posed)
        anim_frame_events(slot, (s16)(frame + 1));
    if (stream->first)
        stream->first = 0;
}

// The part of objects_draw (N64 0x80025F40, main segment, run by the draw after each tick) that the
// match logic reads back. For each posed object:
// - Its matrix: its model record's angles in 4096ths, as degrees, then the yaw, then the place at +4,
//   under its holder's hand node (joint 17's, which object_model_update hangs it from).
// - Its probe points (the per-type s8 offsets at 0x80052914 / 0x800529E4 / 0x80052AB4, 8 a type, as
//   many as the record's +1) into the record's +0x2C.
// - Its origin into +0x20.
// object_fly and weapon_release read them on the next tick; the rest of the draw (the render tree,
// lighting, the ladder's hinge) is left to the host. Types 31 and up (a move's effect sprite) run
// object_fx_draw first (0x80026078), which counts the flipbook down and on its last frame ends the pose
// (+0 = 1, +3 = -1), so that part is kept. It must not run as well as objects_draw, or a sprite is counted down twice:
// match_tick calls it only while g_host_has_draw (nm_host.h) is false.
// During an instant replay match_draw runs objects_draw only on the frames that show a new recorded frame
// (replay_new_frame), so nothing is done here on the others.
void objects_probe_points() {
    if ((g_frame_bits & frame_bits::Replaying) && !replay_new_frame())
        return;
    for (s32 j = 0; j < 7; j++) {
        u32 rec = A_OBJ_MODELS + 140u * (u32)j;
        s32 type = mem_s8(rec + 3);
        if (type == -1)
            continue;
        const f64 to_degrees = 0.087890625;
        f32 rot[16], yaw[16], local[16], world[16];
        if (type >= 31) {
            // A move's effect sprite (0x80026078): object_fx_draw(j), then the matrix is lined up with the
            // camera eye -> the object (0x80034B50, angle 0) instead of the angles. That rotation reaches
            // nothing the match reads: types 31 / 32 take 0 probe points (0x800528F0 + 31 / + 32 are 0)
            // and the origin below is the translation alone, so identity stands in for it. If the sprite
            // ended (+3 now -1) the probe loop is skipped (0x80026130) but the origin is still written.
            object_fx_draw((s16)j);
            mtx_identity(local);
        } else {
            mtx_rotate_joint(rot, (f32)((f64)mem_s32(rec + 0x10) * to_degrees),
                             (f32)((f64)mem_s32(rec + 0x14) * to_degrees),
                             (f32)((f64)mem_s32(rec + 0x18) * to_degrees));
            mtx_rotate_y(yaw, (f32)((f64)mem_s32(rec + 0x1C) * to_degrees));
            mtx_mul(rot, yaw, local);
        }
        mtx_set_translation(local, mem_f32(rec + 4), mem_f32(rec + 8), mem_f32(rec + 0xC));
        // The node's parent (node +0) is the hand node of the holder the record was posed for (+2).
        s32 holder = mem_s8(rec + 2);
        if (holder >= 0)
            mtx_mul(local, node(holder, 17)->world, world);
        else
            std::memcpy(world, local, sizeof world);
        s32 n = mem_s8(rec + 3) == -1 ? 0 : mem_s8(rec + 1);
        for (s32 point = 0; point < n; point++) {
            u32 offset = 8u * (u32)type + (u32)point;
            f32 x, y, z;
            mtx_mul_point(world, (f32)mem_s8(0x80052914 + offset), (f32)mem_s8(0x800529E4 + offset),
                          (f32)mem_s8(0x80052AB4 + offset), &x, &y, &z);
            u32 out = rec + 0x2C + 12u * (u32)point;
            mem_wf32(out, x);
            mem_wf32(out + 4, y);
            mem_wf32(out + 8, z);
        }
        f32 x, y, z;
        mtx_mul_point(world, 0.0f, 0.0f, 0.0f, &x, &y, &z);
        mem_wf32(rec + 0x20, x);
        mem_wf32(rec + 0x24, y);
        mem_wf32(rec + 0x28, z);
    }
}

// N64 0x80006154: reads n bits from a packed stream, top bit first.
// - `go` 0 restarts it (byte 0x80063554, bit 0x80063556).
unsigned long long bits_read(u32 data, s32 n, s32 go) {
    if (!go) {
        mem_w16(0x80063554, 0);
        mem_w16(0x80063556, 0);
        return 0;
    }
    unsigned long long out = 0;
    while (n > 0) {
        s32 bit = mem_s16(0x80063556);
        s32 left = 8 - bit;
        u8 byte = mem_u8(data + (u32)(s32)mem_s16(0x80063554));
        if (bit + n >= 9) {
            out = (out << left) | (u32)(byte & ((1u << left) - 1));
            n -= left;
            bit = 8;
        } else {
            out = (out << n) | (u32)((byte >> (left - n)) & ((1u << n) - 1));
            bit += n;
            n = 0;
        }
        if (bit >= 8) {
            bit -= 8;
            mem_w16(0x80063554, (u16)(mem_s16(0x80063554) + 1));
        }
        mem_w16(0x80063556, (u16)bit);
    }
    return out;
}

// N64 0x800063BC: unpacks the 64-byte attribute record from its packed bits.
void wrestler_data_unpack(u32 rec, u32 data) {
    static const struct { u8 off, bits; } kFields[] = {
        {0, 3}, {1, 4}, {2, 3}, {3, 4}, {4, 4}, {5, 3}, {6, 3}, {7, 3}, {8, 5}, {9, 6}, {10, 4}, {11, 4}, {12, 4}, {13, 4},
        {14, 4}, {15, 4}, {16, 4}, {17, 4}, {18, 4}, {19, 4}, {20, 3}, {21, 5}, {22, 3}, {23, 3}, {24, 4}, {25, 3}, {26, 3},
    };
    bits_read(0, 0, 0);
    for (const auto &field : kFields)
        mem_w8(rec + field.off, (u8)bits_read(data, field.bits, 1));
    mem_w16(rec + 28, (u16)bits_read(data, 9, 1));
    mem_w8(rec + 30, (u8)bits_read(data, 4, 1));
    mem_w8(rec + 31, (u8)bits_read(data, 4, 1));
    mem_w16(rec + 32, (u16)bits_read(data, 9, 1));
    mem_w8(rec + 34, (u8)bits_read(data, 4, 1));
    mem_w8(rec + 35, (u8)bits_read(data, 3, 1));
    mem_w8(rec + 36, (u8)bits_read(data, 3, 1));
    mem_w8(rec + 37, (u8)bits_read(data, 4, 1));
    mem_w8(rec + 38, (u8)bits_read(data, 4, 1));
    mem_w8(rec + 39, (u8)bits_read(data, 3, 1));
    for (u32 k = 0; k < 4; k++)
        mem_w16(rec + 40 + 2 * k, (u16)bits_read(data, 12, 1));
    for (u32 k = 0; k < 4; k++)
        mem_w8(rec + 48 + k, (u8)bits_read(data, 3, 1));
    mem_w32(rec + 52, (u32)bits_read(data, 32, 1));
    mem_w32(rec + 56, (u32)bits_read(data, 1, 1));
    mem_w16(rec + 60, (u16)bits_read(data, 1, 1));
    mem_w8(rec + 62, (u8)bits_read(data, 4, 1));
}

// N64 0x8013CB38: a wrestler data buffer into the slot's attribute record.
void slot_load_b(s32 slot, u32 data) {
    wrestler_data_unpack(A_ATTRS + ((u32)slot << 6), data);
}

// N64 0x800159FC: shows or hides a wrestler's model; shown only once it has loaded (0x80076278 + slot, the top bit).
void wrestler_model_visible(s32 slot, s32 visible) {
    // The N64 passes node 1's draw-mode byte (0x80091DB4 + 6160 x slot) with its top bit cleared (show) or set
    // (hide) to wrestler_nodes_mode_set (0x80014E44), which sets all the slot's nodes; the host draws here.
    if (visible != 1)
        host_model_visible(slot, 0);
    else if (mem_s8(A_MODEL_LOAD_STEP + (u32)slot) < 0)
        host_model_visible(slot, 1);
}

// N64 0x80015AAC: changes a wrestler's costume when it differs (hides the model until loaded). 1 while it is loading.
s32 wrestler_model_set_costume(s32 slot, s32 name, s32 costume) {
    if (mem_s8(A_MODEL_LOAD_STEP + (u32)slot) < 0) {
        u32 costume_addr = A_MODEL_COSTUME + 2u * (u32)slot;
        u32 name_addr = A_MODEL_NAME + 2u * (u32)slot;
        s32 new_costume = costume & 3;
        if (new_costume != mem_s16(costume_addr) || name != mem_s16(name_addr)) {
            mem_w16(costume_addr, (u16)new_costume);
            mem_w16(name_addr, (u16)name);
            mem_w8(A_MODEL_LOAD_STEP + (u32)slot, (u8)model_load::CopyName);
            wrestler_model_visible(slot, 0);
        }
    }
    return mem_s8(A_MODEL_LOAD_STEP + (u32)slot) >= 0;
}

// N64 0x8013CBAC: unpacks a wrestler's move set. A move's record comes from the table at 0x8016B344
// via 0x80162A90.
// - Each move slot's animation from the packed data (a list and index, tables 0x800442DC).
// - Fixed slots (0x8014DCE0).
// - Slots following others (0x8014DD34).
// - For moves with flags 0x1E00, a follow-up at 292 + k.
// - Then the attrs' move bits.
void moveset_unpack(s32 slot, u32 data, u32 attrs) {
    const u32 anims = A_MOVE_ANIMS + 1096u * (u32)slot;
    const u32 record_ids = A_MOVE_RECORD_IDS + 1096u * (u32)slot;
    const u32 sets = A_MOVESETS + 19728u * (u32)slot;
    const u32 followups = A_MOVE_FOLLOWUP + 548u * (u32)slot;
    const u32 records = mem_u32(A_MOVE_RECORDS);
    for (u32 i = 0; i < 548; i++) {
        u32 move = sets + 36 * i;
        for (u32 k = 0; k < 27; k++)
            mem_w8(move + k, 0);
        mem_w32(move + 32, 0);
        mem_w8(followups + i, 0);
        mem_w16(anims + 2 * i, 0);
        mem_w16(record_ids + 2 * i, 0);
    }
    auto assign = [&](s32 dest, s32 anim) {
        mem_w16(anims + 2u * (u32)dest, (u16)anim);
        s32 rec = mem_s16(A_ANIM_MOVE_RECORD_IDS + 2u * (u32)anim);
        mem_w16(record_ids + 2u * (u32)dest, (u16)rec);
        u32 from = records + 36u * (u32)rec;
        u32 to = sets + 36u * (u32)dest;
        for (u32 k = 0; k < 36; k += 4)
            mem_w32(to + k, mem_u32(from + k));
    };
    u32 entry = mem_u32((mem_u32(attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleHybrid) ? A_MOVE_LISTS + 4 : A_MOVE_LISTS);
    bits_read(0, 0, 0);
    while (mem_s16(entry) != -1) {
        s32 width = 0;
        for (u32 k = 0; k < 4; k++) {
            s32 list_width = mem_s16(A_MOVE_LIST_WIDTHS + 2u * (u32)(s32)mem_s16(entry + 2 + 2 * k));
            if (width < list_width)
                width = list_width;
        }
        unsigned long long packed = bits_read(data, width + 5, 1);
        u32 which = (u32)(packed >> width) & 3;
        s32 list = mem_s16(entry + 2 + 2 * which);
        s32 anim = mem_s16(mem_u32(A_MOVE_LIST_IDS + 4u * (u32)list) + 2u * (u32)(packed & ((1ull << width) - 1)));
        s32 dest = mem_s16(entry);
        assign(dest, anim);
        if ((packed >> (width + 2)) & 4) {
            u32 move_flags = sets + 36u * (u32)dest + 32;
            mem_w32(move_flags, mem_u32(move_flags) | 0x8000);
        }
        entry += 10;
    }
    for (u32 row = 0x8014DCE0; mem_s16(row) != -1; row += 6)
        assign(mem_s16(row),
               mem_s16(mem_u32(A_MOVE_LIST_IDS + 4u * (u32)(s32)mem_s16(row + 2)) + 2u * (u32)(s32)mem_s16(row + 4)));
    for (u32 row = 0x8014DD34; mem_s16(row) != -1; row += 6) {
        s32 from = mem_s16(row), to = mem_s16(row + 2), step = mem_s16(row + 4);
        s32 anim = mem_s16(anims + 2u * (u32)from);
        if (to > 0) {
            assign(to, anim + step);
        } else {
            s32 i = to, dest = from;
            do {  // the asm tests after the body: to == 0 still assigns one slot
                dest++;
                anim += step;
                assign(dest, anim);
            } while (++i < 0);
        }
    }
    s32 k = 0;
    for (s32 i = 0; i < 292 && k < 256; i++) {
        if (!(mem_u32(sets + 36u * (u32)i + 32) & 0x1E00))
            continue;
        mem_w8(followups + (u32)i, (u8)k);
        assign(292 + k, mem_s16(anims + 2u * (u32)i) + 1);
        k++;
    }
    for (u32 row = 0x8014DE2C; mem_s16(row) != -1; row += 8)
        if (mem_u16(anims + 2u * (u32)(s32)mem_s16(row)))
            mem_w16(attrs + offsetof(WrestlerAttrs, has_move_b), (u16)(mem_u16(attrs + offsetof(WrestlerAttrs, has_move_b)) | mem_u32(row + 4)));
    for (u32 row = 0x8014DEB4; mem_s16(row) != -1; row += 8)
        if (mem_u16(anims + 2u * (u32)(s32)mem_s16(row)))
            mem_w32(attrs + offsetof(WrestlerAttrs, has_move_a), mem_u32(attrs + offsetof(WrestlerAttrs, has_move_a)) | mem_u32(row + 4));
    if (mem_u32(sets + 36 * 235 + 32) & 8)
        mem_w32(attrs + offsetof(WrestlerAttrs, has_move_a), mem_u32(attrs + offsetof(WrestlerAttrs, has_move_a)) | 1);
    if (mem_u32(sets + 36 * 265 + 32) & 0x20)
        mem_w32(attrs + offsetof(WrestlerAttrs, has_move_a), mem_u32(attrs + offsetof(WrestlerAttrs, has_move_a)) | 4);
    if (mem_u32(sets + 36 * 266 + 32) & 0x20)
        mem_w32(attrs + offsetof(WrestlerAttrs, has_move_a), mem_u32(attrs + offsetof(WrestlerAttrs, has_move_a)) | 8);
}

}  // namespace nm
