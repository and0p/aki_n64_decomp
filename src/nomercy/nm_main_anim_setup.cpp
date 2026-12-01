// Main segment 0x80010800-0x80013FD4: a palette-to-IA16 converter, the display-list pools (Vtx + Gfx), the special
// body's two-target vertex morph, small matrix helpers, model part bounds, the animation tables (file 703 records and
// the per-animation index), the animation streams' set-up / tear-down / open at a frame, and the per-slot model size.
// Static port from the asm, not yet run against a recording.
#include "nm_main_anim_setup.h"
#include "nm_libultra.h"
#include "nm_main_boot.h"
#include "nm_main_gfx_audio.h"
#include "nm_main_textures.h"

namespace nm {

namespace {

enum : u32 {
    A_MORPH_FREED = 0x80047EB8,   // u32: 1 while the morph buffers below are free (initially 1 in the image)
    A_MORPH_BASE = 0x80069EF0,    // u32[4]: per slot, a 1024-byte heap buffer of decoded Vtx (morph target A)
    A_MORPH_TARGET = 0x80069F00,  // u32[4]: per slot, the same for morph target B (A_MORPH_BASE + 16)
    A_VTX_STAGING = 0x800698F0,   // 1536-byte staging buffer the packed vertex files are read into
    A_DEG_TO_RAD = 0x80047EC0,    // f32 pi / 180
    A_BUILD_BY_TYPE = 0x80047FE8, // u8[8]: build (0-4) per body type: 0 1 1 2 3 2 4 4
    A_BUILD = 0x8006A268,         // s8[4]: each slot's model build, indexes the part-fit tables (nm_model.cpp)
    A_ANIM_INDEX_STALE = 0x80047FF4,  // u32: 1 until anim_index_build has run (1 in the image)
    A_ANIM_INDEX = 0x8006A220,    // pointer to the 4-byte index per animation 11737-17523 (anim_index_build)
    A_ANIM_RECORDS = 0x8006A224,  // pointer to file 703's 36-byte animation records
    A_LIMB_ROPE = 0x8006A228,     // s8[4][8]: the rope each limb holds, -1 none
    A_LIMB_SIDE = 0x8006A248,     // s8[4][8]: the ring side of that rope
    A_SOUND_ON = 0x8009EDD4,      // s16: 1 when animation sound events play
    A_800A98C0 = 0x800A98C0,      // u8: cleared by anim_system_init (meaning unknown)
    A_STREAMS = 0x80069F20,       // AnimStream[4] (g_anim_streams), 192 bytes each
    A_MODEL_SIZE = 0x80070D02,    // s16[4]: per slot, the body size 0-255 (model_size_set; 128 when out of range)
    A_BODY_CLASS = 0x80070D0A,    // s16[4]: per slot, the body type's word from 0x80048A48 (wrestler_model_build)
    A_SIZE_K = 0x80055C30,        // f64 0.12 / 255 (0.000470588...)
    A_SIZE_BASE = 0x80055C38,     // f64 0.97
    A_EMPTY_FMT = 0x80055B88,     // "" (an empty format string)
};
enum { ANIM_FIRST = 11737, ANIM_COUNT = 5787, STREAM_SIZE = 192, STREAM_MQ = 0x58 };

// Reads / writes an f32 kept in N64 byte order inside one of the host structs' raw byte arrays.
inline void be_wf32(u8 *p, f32 f) {
    u32 v;
    std::memcpy(&v, &f, 4);
    p[0] = (u8)(v >> 24);
    p[1] = (u8)(v >> 16);
    p[2] = (u8)(v >> 8);
    p[3] = (u8)v;
}
inline u32 be_u32(const u8 *p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }
inline f32 be_rf32(const u8 *p) {
    u32 v = be_u32(p);
    f32 f;
    std::memcpy(&f, &v, 4);
    return f;
}

}  // namespace

// N64 0x80010800: converts one channel of a 16-entry RGBA5551 palette at `tlut` in place into IA16 texels. channel
// 0 takes red (entry >> 8), 1 green (entry >> 3), anything else blue (entry << 2), each masked to 0xF8 (c). A zero
// c gives 0; otherwise intensity (high byte) c + 7 and alpha (low byte) 255 - ((255 - c)^2 & 0xFFFF) / 256.
void hud_tint_text(u32 tlut, u8 channel) {
    for (u32 i = 0; i < 16; i++, tlut += 2) {
        u32 e = mem_u16(tlut);
        u32 v;
        if (channel == 1)
            v = e >> 3;
        else if (channel == 0)
            v = e >> 8;
        else
            v = e << 2;
        u32 c = v & 0xF8;
        u32 inten = c;
        u32 alpha = c;
        if (c != 0) {
            inten = c + 7;
            u32 d = 255 - c;
            alpha = 255 - (((d * d) & 0xFFFF) >> 8);
        }
        mem_w16(tlut, (u16)(alpha | inten << 8));
    }
}

// N64 0x8001089C: (re)allocates a display-list pool (16 bytes): +0 the Vtx buffer (16-byte entries), +4 u16 its
// capacity, +6 u16 used; +8 the Gfx buffer (8-byte commands), +12 u16 capacity, +14 u16 used. Frees any old buffer,
// zeroes the used counts and sets the capacities to n_vtx / n_cmd.
void gfx_pool_alloc(u32 pool, u16 n_vtx, u16 n_cmd) {
    if (mem_u32(pool) != 0) {
        heap_free(mem_u32(pool));
        mem_w32(pool, 0);
    }
    mem_w16(pool + 6, 0);
    mem_w16(pool + 4, n_vtx);
    mem_w32(pool, heap_alloc((u32)n_vtx << 4));
    if (mem_u32(pool + 8) != 0) {
        heap_free(mem_u32(pool + 8));
        mem_w32(pool + 8, 0);
    }
    mem_w16(pool + 14, 0);
    mem_w16(pool + 12, n_cmd);
    mem_w32(pool + 8, heap_alloc((u32)n_cmd << 3));
}

// N64 0x8001092C: empties a display-list pool (both used counts to 0).
void gfx_pool_reset(u32 pool) {
    mem_w16(pool + 6, 0);
    mem_w16(pool + 14, 0);
}

// N64 0x80010938: frees both buffers of a display-list pool (no null check) and zeroes the record.
void gfx_pool_free(u32 pool) {
    u32 p = mem_u32(pool);
    mem_w16(pool + 6, 0);
    mem_w16(pool + 4, 0);
    heap_free(p);
    p = mem_u32(pool + 8);
    mem_w32(pool, 0);
    mem_w16(pool + 14, 0);
    mem_w16(pool + 12, 0);
    heap_free(p);
    mem_w32(pool + 8, 0);
}

// N64 0x80010980: takes n Vtx (16 bytes each) from a pool: the next free entry, or 0 when that passes the capacity
// (the used count is advanced either way, 16-bit). No pool (0): a fresh heap_alloc of n * 16 bytes.
u32 gfx_pool_take_vtx(u32 pool, u16 n) {
    if (pool == 0)
        return heap_alloc((u32)n << 4);
    u32 used = mem_u16(pool + 6);
    u32 p = mem_u32(pool) + (used << 4);
    u16 now = (u16)(used + n);
    mem_w16(pool + 6, now);
    return mem_u16(pool + 4) >= now ? p : 0;
}

// N64 0x800109E8: the same for n Gfx commands (8 bytes each), from the pool's second buffer.
u32 gfx_pool_take_cmds(u32 pool, u16 n) {
    if (pool == 0)
        return heap_alloc((u32)n << 3);
    u32 used = mem_u16(pool + 14);
    u32 p = mem_u32(pool + 8) + (used << 3);
    u16 now = (u16)(used + n);
    mem_w16(pool + 14, now);
    return mem_u16(pool + 12) >= now ? p : 0;
}

// N64 0x80010A50: loads slot `slot`'s two morph targets for `mesh` (wrestler_model_build, for a body with appearance
// flag 0x02, files from the 6-byte table 0x80048042). A first call after hud_buffers_free clears the 4 x 2 buffer
// pointers. Negative slot: nothing. Each non-zero file: a 1024-byte buffer (allocated once), the packed vertex file
// read into A_VTX_STAGING, and if its count (byte 1 & 0x7F) equals the mesh's s8 count (+2) it is decoded into the
// buffer (mesh_verts_build); a count mismatch on file_a returns before file_b.
void mesh_morph_load(s16 slot, u32 mesh, u16 file_a, u16 file_b) {
    if (mem_u32(A_MORPH_FREED) != 0) {
        for (u32 row = 0; row < 2; row++)
            for (u32 i = 0; i < 4; i++)
                mem_w32(A_MORPH_BASE + 16 * row + 4 * i, 0);
        mem_w32(A_MORPH_FREED, 0);
    }
    if (slot < 0)
        return;
    u32 info[4];
    if (file_a != 0) {
        u32 b = A_MORPH_BASE + 4 * (u32)(s32)slot;
        if (mem_u32(b) == 0)
            mem_w32(b, heap_alloc(1024));
        file_read(info, file_a, A_VTX_STAGING);
        if ((s32)(mem_u8(A_VTX_STAGING + 1) & 0x7F) != (s32)mem_s8(mesh + 2))
            return;
        mesh_verts_build(mem_u32(b), A_VTX_STAGING);
    }
    if (file_b != 0) {
        u32 b = A_MORPH_TARGET + 4 * (u32)(s32)slot;
        if (mem_u32(b) == 0)
            mem_w32(b, heap_alloc(1024));
        file_read(info, file_b, A_VTX_STAGING);
        if ((s32)(mem_u8(A_VTX_STAGING + 1) & 0x7F) != (s32)mem_s8(mesh + 2))
            return;
        mesh_verts_build(mem_u32(b), A_VTX_STAGING);
    }
}

// N64 0x80010BD8: frees the 4 x 2 morph buffers (A_MORPH_BASE, A_MORPH_TARGET) and sets A_MORPH_FREED; nothing when
// already freed. (Not HUD code: the name is from the call graph.)
void hud_buffers_free() {
    if (mem_u32(A_MORPH_FREED) != 0)
        return;
    for (u32 row = 0; row < 2; row++) {
        for (s16 i = 0; i < 4; i++) {
            u32 a = A_MORPH_BASE + 16 * row + 4 * (u32)(s32)i;
            if (mem_u32(a) != 0) {
                heap_free(mem_u32(a));
                mem_w32(a, 0);
            }
        }
    }
    mem_w32(A_MORPH_FREED, 1);
}

// N64 0x80010C84: writes the mesh's vertex positions (Vtx array at mesh +20, count s8 at +2) as A + (B - A) * t of
// slot's two morph targets, truncated to s16 (x, y, z only). wrestler_model_build calls it with t = 0,
// wrestler_model_update each frame with the slot's t (0x80076CC0). Nothing while the buffers are freed.
void mesh_morph_lerp(s16 slot, u32 mesh, f32 t) {
    if (mem_u32(A_MORPH_FREED) != 0)
        return;
    u32 out = mem_u32(mesh + 20);
    u32 a = mem_u32(A_MORPH_BASE + 4 * (u32)(s32)slot);
    u32 b = mem_u32(A_MORPH_TARGET + 4 * (u32)(s32)slot);
    if (mem_s8(mesh + 2) == 0)
        return;
    u32 i = 0;
    do {
        for (u32 k = 0; k < 3; k++) {
            s32 va = mem_s16(a + 2 * k);
            s32 vb = mem_s16(b + 2 * k);
            f32 d = (f32)(vb - va) * t;
            f32 r = (f32)va + d;
            mem_w16(out + 2 * k, (u16)(s32)r);  // trunc.w.s
        }
        out += 16;
        a += 16;
        i++;
        b += 16;
    } while (i < (u32)(s32)mem_s8(mesh + 2));
}

// N64 0x80010D58: calls a set of matrix routines and sprintf with zero / dummy arguments on stack scratch and drops
// every result; apparently only there to link them in (no effect beyond the callees' own). guOrthoF (mtx_mul4) gets
// -160, 160, -120, 120, 100, 4000, 1; mtx_mul_obj multiplies by an uninitialised stack matrix (zero here); sprintf
// formats the empty string 0x80055B88 (its leftover a2 / a3 are not read).
void gu_link_dummy() {
    f32 m[16];
    f32 prod[16] = {};
    char buf[8];
    func_80034B50(m, 0.0f, 0.0f, 0.0f, 0.0f);
    mtx_rotate_xyz_b(m, 0.0f, 0.0f, 0.0f);
    mtx_rotate_xyz(m, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    mtx_scale(m, 0.0f, 0.0f, 0.0f);
    mtx_mul4(m, -160.0f, 160.0f, -120.0f, 120.0f, 100.0f, 4000.0f, 1.0f);
    mtx_mul_obj(m, prod, prod);
    func_80036AD0(buf, A_EMPTY_FMT);
}

// N64 0x8001106C: the inverse of a perspective projection (guPerspectiveF without the scale): identity, then with
// t = tan(fovy / 2) (sin / cos, degrees): m[0] = t * aspect, m[5] = t, m[10] = 0, m[11] = (near - far) / (2 near far),
// m[14] = -1, m[15] = (near + far) / (2 near far); 1 / (2 near far) is done in double and rounded once.
void mtx_perspective_inv(f32 *m, f32 fovy, f32 aspect, f32 near_z, f32 far_z) {
    mtx_identity(m);
    f32 a = fovy * mem_f32(A_DEG_TO_RAD);
    a = a * 0.5f;
    f32 s = sinf_n64(a);
    f32 c = cosf_n64(a);
    f64 d = (f64)near_z;
    d = d + d;
    d = d * (f64)far_z;
    f64 inv = 1.0 / d;
    f32 t = s / c;
    f32 m0 = t * aspect;
    f32 k = (f32)inv;
    f32 m11 = (near_z - far_z) * k;
    f32 m15 = (near_z + far_z) * k;
    m[10] = 0.0f;
    m[14] = -1.0f;
    m[5] = t;
    m[0] = m0;
    m[11] = m11;
    m[15] = m15;
}

// N64 0x80011148: M x (x, y, z, 1) with column vectors, rows 0-2 of a row-major 4 x 4: o = m[r0] x + m[r1] y +
// m[r2] z + m[r3], added in that order.
void mtx_mul_point_col(const f32 *m, f32 x, f32 y, f32 z, f32 *ox, f32 *oy, f32 *oz) {
    f32 a = m[0] * x;
    f32 b = m[1] * y;
    f32 c = m[2] * z;
    a = a + b;
    a = a + c;
    *ox = a + m[3];
    a = m[4] * x;
    b = m[5] * y;
    c = m[6] * z;
    a = a + b;
    a = a + c;
    *oy = a + m[7];
    a = m[8] * x;
    b = m[9] * y;
    c = m[10] * z;
    a = a + b;
    a = a + c;
    *oz = a + m[11];
}

// N64 0x800111F4: (x, y, z, 1) x M with row vectors, x and z of the result only.
void mtx_mul_point_xz(const f32 *m, f32 x, f32 y, f32 z, f32 *ox, f32 *oz) {
    f32 a = m[0] * x;
    f32 b = m[4] * y;
    f32 c = m[8] * z;
    a = a + b;
    a = a + c;
    *ox = a + m[12];
    a = m[2] * x;
    b = m[6] * y;
    c = m[10] * z;
    a = a + b;
    a = a + c;
    *oz = a + m[14];
}

// N64 0x80011528: sets slot's model build (A_BUILD, the part-fit row) from body type `type` through A_BUILD_BY_TYPE
// (wrestler_model_build passes the s8 at 0x80048A49 + 2 x body type).
void model_build_set(s16 slot, s8 type) {
    mem_w8(A_BUILD + (u32)(s32)slot, mem_u8(A_BUILD_BY_TYPE + (u32)(s32)type));
}

// N64 0x80011554: the centre and bounds of a render node's vertices (s8 count at +27, Vtx array at +12; positions s16
// at +0 / +2 / +4 of each 16-byte Vtx), in 64-bit integers. center = sums / count (1 / count in double, rounded to
// f32 once; the count as unsigned). x and y keep true max / min; the z bounds are compared against the y ones (a
// slip in the original): max.z takes a vertex z greater than the running max.y, min.z one below the running min.y,
// starting from vertex 0's z. A count of 0 writes nothing.
void vtx_bounds(const ModelNode *node, Vec3 *center, Vec3 *max, Vec3 *min) {
    s32 n = (s8)node->_unk0c[15];
    u32 v = be_u32(&node->_unk0c[0]);
    int64_t sx = 0, sy = 0, sz = 0;
    if (n == 0)
        return;
    int64_t min_x = mem_s16(v), min_y = mem_s16(v + 2), min_z = mem_s16(v + 4);
    int64_t max_x = min_x, max_y = min_y, max_z = min_z;
    u32 p = v;
    do {
        int64_t x = mem_s16(p), y = mem_s16(p + 2), z = mem_s16(p + 4);
        sx += x;
        sy += y;
        sz += z;
        if (max_x < x)
            max_x = x;
        if (x < min_x)
            min_x = x;
        if (max_y < y)
            max_y = y;
        if (y < min_y)
            min_y = y;
        if (max_y < z)  // sic: against max_y
            max_z = z;
        if (z < min_y)  // sic: against min_y
            min_z = z;
        p += 16;
    } while (p < v + ((u32)n << 4));
    f64 cnt = (f64)n;
    if (n < 0)
        cnt = cnt + 4294967296.0;
    f32 inv = (f32)(1.0 / cnt);
    center->x = (f32)sx * inv;  // __ll_to_f (0x80040280), then mul.s
    center->y = (f32)sy * inv;
    center->z = (f32)sz * inv;
    max->x = (f32)max_x;
    max->y = (f32)max_y;
    max->z = (f32)max_z;
    min->x = (f32)min_x;
    min->y = (f32)min_y;
    min->z = (f32)min_z;
}

// N64 0x8001195C: the animation the slot's stream is playing (g_anim_streams[slot].anim, -1 none).
s16 anim_slot_anim(s16 slot) { return g_anim_streams[slot].anim; }

// N64 0x80011980: the frame the slot's stream posed last (-1 after a change).
s16 anim_slot_frame(s16 slot) { return g_anim_streams[slot].frame; }

// N64 0x800119A4: builds the animation index once (A_ANIM_INDEX_STALE): a 23148-byte table (A_ANIM_INDEX) with, for
// each animation file 11737-17523, the first 4 bytes of the file (u16: low 10 bits the turn, top 6 the pose class;
// s16 the frame count; see anim_turn_deg / anim_frame_count / anim_pose_class), read from the ROM 4 bytes at a time
// through a 4-byte heap buffer.
void anim_index_build() {
    if (mem_u32(A_ANIM_INDEX_STALE) == 0)
        return;
    mem_w32(A_ANIM_INDEX, heap_alloc(23148));
    u32 tmp = heap_alloc(4);
    for (u32 i = 0; i < ANIM_COUNT; i++) {
        u32 info[4];
        file_lookup(info, (u16)(i + ANIM_FIRST));
        // rom_dma (0x8000062C, nm_main_boot.cpp): the blocking ROM DMA of 4 bytes from the file's start into tmp (it
        // also fills the shared OSIoMesg 0x800570F8, so it is called rather than routed to host_rom_read).
        rom_dma(info[0], tmp, 4);
        u32 e = mem_u32(A_ANIM_INDEX) + 4 * i;
        mem_w16(e, mem_u16(tmp));
        mem_w16(e + 2, mem_u16(tmp + 2));
    }
    heap_free(tmp);
    mem_w32(A_ANIM_INDEX_STALE, 0);
}

// N64 0x80011A78: animation `anim`'s turn in degrees: the low 10 bits of its index word x 360 / 1024 (in double).
f32 anim_turn_deg(s16 anim) {
    u32 e = mem_u32(A_ANIM_INDEX) + 4 * (u32)(s32)anim - 4 * ANIM_FIRST;
    s32 v = mem_u16(e) & 0x3FF;
    return (f32)((f64)(f32)v * 0.3515625);
}

// N64 0x80011AE8: the current animation event of a slot's stream: once the posed frame has reached the record's
// byte 13 (non-zero), byte 14; otherwise byte 0 >> 4.
u32 anim_slot_event(s16 slot) {
    AnimStream *st = &g_anim_streams[slot];
    u32 r = mem_u32(A_ANIM_RECORDS) + 36 * (u32)(s32)st->anim - 36 * ANIM_FIRST;
    u32 at = mem_u8(r + 13);
    if (at != 0 && !(st->frame < (s32)at))
        return mem_u8(r + 14);
    return mem_u8(r) >> 4;
}

// N64 0x80011B68: loads file 703 (the 36-byte animation records) into a heap buffer of its unpacked size and keeps
// the pointer in A_ANIM_RECORDS (stored before the read).
void anim_records_load() {
    u32 info[4];
    file_lookup(info, 703);
    u32 p = heap_alloc(info[2]);
    u32 info2[4];
    mem_w32(A_ANIM_RECORDS, p);
    file_read(info2, 703, p);
}

// N64 0x80011BAC: frees file 703's records.
void anim_records_free() {
    heap_free(mem_u32(A_ANIM_RECORDS));
    mem_w32(A_ANIM_RECORDS, 0);
}

// N64 0x80011D30 (symbol anim_record; renamed here because nm_anim.cpp has a file-local anim_record returning the
// record itself): animation `anim`'s frame-event list, bytes 20-35 of its file 703 record.
u32 anim_events_ptr(s16 anim) {
    return mem_u32(A_ANIM_RECORDS) + 36 * (u32)(s32)anim - 36 * ANIM_FIRST + 20;
}

// N64 0x80011D64: match set-up of the animation streams: loads file 703 (anim_records_load), then per slot two
// 128-byte keyframe buffers, first = 1, same_anim = 0, anim = frame = -1, the two one-deep DMA queues (+0x58 with
// its message at +0xB8, +0x70 with +0xBC), cur_buf = dma_pending = 0, limbs 1-7 of the limb-rope tables to -1 / 0
// (limb 0 is not touched), build 1; then animation sounds on (A_SOUND_ON = 1) and 0x800A98C0 = 0.
void anim_system_init() {
    anim_records_load();
    for (u32 i = 0; i < 4; i++) {
        AnimStream *st = &g_anim_streams[i];
        u32 mq = A_STREAMS + STREAM_SIZE * i + STREAM_MQ;
        st->buf[0] = heap_alloc(128);
        st->buf[1] = heap_alloc(128);
        st->first = 1;
        st->same_anim = 0;
        st->anim = -1;
        st->frame = -1;
        osCreateMesgQueue(mq, mq + 96, 1);
        osCreateMesgQueue(mq + 24, mq + 100, 1);
        st->cur_buf = 0;
        st->dma_pending = 0;
        for (u32 k = 1; k < 8; k++) {
            mem_w8(A_LIMB_ROPE + 8 * i + k, 0xFF);
            mem_w8(A_LIMB_SIDE + 8 * i + k, 0);
        }
        mem_w8(A_BUILD + i, 1);
    }
    mem_w16(A_SOUND_ON, 1);
    mem_w8(A_800A98C0, 0);
}

// N64 0x80011EE0: tears down what anim_system_init set up: per slot waits for a keyframe DMA still pending (on the
// queue of buf[cur_buf ^ 1]; dma_pending is left set) and frees both keyframe buffers; then frees file 703's records
// and the morph buffers (hud_buffers_free). (Not HUD code: the name is from the call graph.)
void hud_free_all() {
    for (u32 i = 0; i < 4; i++) {
        AnimStream *st = &g_anim_streams[i];
        u32 mq = A_STREAMS + STREAM_SIZE * i + STREAM_MQ;
        if (st->dma_pending != 0)
            osRecvMesg(mq + 24 * (u32)(st->cur_buf ^ 1), 0, 1);
        heap_free(st->buf[0]);
        st->buf[0] = 0;
        heap_free(st->buf[1]);
        st->buf[1] = 0;
    }
    anim_records_free();
    hud_buffers_free();
}

// N64 0x80011FB8: after the model's render tree is built (wrestler_model_build), the bounds of each part's mesh: for
// joints 1-22 except 20 and 21, vtx_bounds of render node j into the joint record's pt_a (the centre), +0x30 (max)
// and +0x3C (min); then pt_b = (pt_a.x, max.y, pt_a.z), the top of the part above its centre. vtx_bounds writes
// straight into the joint record and stores nothing for a 0-vertex node, so then +0x30..+0x44 keep their old values
// and pt_b.y comes from the unchanged +0x34: mx / mn are seeded from the record and copied back to model that.
void model_part_bounds(s16 slot) {
    for (u32 j = 1; j < 23; j++) {
        if (j - 20 < 2)
            continue;
        ModelJoint *jt = &g_models[slot].joint[j - 1];
        Vec3 mx = {be_rf32(&jt->_unk30[0]), be_rf32(&jt->_unk30[4]), be_rf32(&jt->_unk30[8])};
        Vec3 mn = {be_rf32(&jt->_unk30[12]), be_rf32(&jt->_unk30[16]), be_rf32(&jt->_unk30[20])};
        vtx_bounds(&g_model_nodes[slot][j], &jt->pt_a, &mx, &mn);
        be_wf32(&jt->_unk30[0], mx.x);
        be_wf32(&jt->_unk30[4], mx.y);
        be_wf32(&jt->_unk30[8], mx.z);
        be_wf32(&jt->_unk30[12], mn.x);
        be_wf32(&jt->_unk30[16], mn.y);
        be_wf32(&jt->_unk30[20], mn.z);
        f32 x = jt->pt_a.x;
        f32 y = mx.y;
        f32 z = jt->pt_a.z;
        jt->pt_b.x = x;
        jt->pt_b.y = y;
        jt->pt_b.z = z;
    }
}

// N64 0x800120DC: the stream's scale matrix (the root of the model's render tree) to the slot's size scale on all
// three axes.
void model_scale_apply(s16 slot) {
    f32 s = model_size_scale(slot);
    mtx_scale(g_anim_streams[slot].scale, s, s, s);
}

// N64 0x80012994: opens slot's stream on animation `anim` at frame `frame`: a different animation first releases
// every rope the slot's limbs hold; the stream starts at keyframe frame >> 1 (98 bytes each, after the 4-byte
// header: rom_next = start + 4 + 98 k, bytes_left = size - 98 k - 4), fetches it (wait 1), sets frame = -1 and anim,
// and moves on one keyframe (anim_stream_advance). Like anim_stream_open (0x80012A8C) with a start frame.
void anim_load(s16 slot, s16 anim, s16 frame) {
    AnimStream *st = &g_anim_streams[slot];
    if (anim != st->anim)
        ropes_release_all(slot);
    u32 info[4];
    file_lookup(info, (u16)anim);
    s32 k = frame >> 1;
    s32 off = 98 * k;
    st->rom_next = info[0] + 4 + (u32)off;
    st->bytes_left = (s32)(info[2] - (u32)(off + 4));
    anim_stream_fetch(slot, 1);
    st->frame = -1;
    st->anim = anim;
    anim_stream_advance(slot);
}

// N64 0x80013F00: slot's model scale from its size (A_MODEL_SIZE, 0-255): 0.97 + size x 0.12 / 255 (0.97 to 1.09;
// 128 gives about 1.030), the product rounded to f32 before the add.
f32 model_size_scale(s16 slot) {
    s32 v = mem_s16(A_MODEL_SIZE + 2 * (u32)(s32)slot);
    f32 a = (f32)((f64)v * mem_f64(A_SIZE_K));
    return (f32)((f64)a + mem_f64(A_SIZE_BASE));
}

// N64 0x80013F48: sets slot's size (256 and up become 128) and applies it to the stream's scale matrix.
void model_size_set(s16 slot, u16 size) {
    if (size >= 256)
        size = 128;
    mem_w16(A_MODEL_SIZE + 2 * (u32)(s32)slot, size);
    model_scale_apply(slot);
}

// N64 0x80013FBC: slot's body class word (A_BODY_CLASS, set by wrestler_model_build from 0x80048A48 by body type).
s16 model_body_class(s16 slot) { return mem_s16(A_BODY_CLASS + 2 * (u32)(s32)slot); }

}  // namespace nm
