// vp_model.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_model.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// N64 0x8014CFC0: a wrestler data buffer into the slot's attribute record (0x8009C3B0 + 60 x
// slot).
// No Mercy: slot_load_b (0x8013CB38). The records are 60 bytes apart (No Mercy 64).
void slot_load_b(s32 slot, u32 data) {
    wrestler_data_unpack(A_ATTRS + 60u * (u32)slot, data);
}

// N64 0x80002108: out = a x b for row-major 4x4 matrices (with row vectors, a is applied first); each element
// is a[i][0] b[0][j] + a[i][1] b[1][j] + a[i][2] b[2][j] + a[i][3] b[3][j], added in that order.
// No Mercy: mtx_mul (0x80001E08). No difference found.
// - Per output row the four elements of a's row are read once, then each column of b is read as it is used and
//   the element is stored, so out may be a (each row of a is read before that row is written) but not b.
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

// N64 0x80002568: walks a render node tree (220-byte nodes in RDRAM: +0 parent, +4 first child, +8 next sibling,
// +0x1C local matrix, +0x5C world matrix): a node without a parent gets its local matrix copied to its world one,
// the others get local x the parent's world; recurses into the children, loops over the siblings.
// No Mercy: node_tree_update (0x80002268). No difference found.
// - The parent pointer is read once per node; the child pointer after the matrix is done; the sibling last.
void node_tree_update(u32 node) {
    for (; node != 0; node = mem_u32(node + 8)) {  // next sibling
        u32 parent = mem_u32(node + 0);
        if (parent == 0) {
            mem_copy(node + 28, node + 92, 64);  // bcopy(local, world)
        } else {
            // mtx_mul works on host matrices: the original multiplies straight from node + 28 and parent + 92 into
            // node + 92 (no overlap: the parent is another node).
            f32 local[16], parent_world[16], world[16];
            for (u32 i = 0; i < 16; i++) {
                local[i] = mem_f32(node + 28 + 4 * i);
                parent_world[i] = mem_f32(parent + 92 + 4 * i);
            }
            mtx_mul(local, parent_world, world);
            for (u32 i = 0; i < 16; i++)
                mem_wf32(node + 92 + 4 * i, world[i]);
        }
        u32 child = mem_u32(node + 4);
        if (child != 0)
            node_tree_update(child);
    }
}

// N64 0x80004494: |x| (the sign test is done on x widened to a double).
// No Mercy: absf_b (0x8000567C). No difference found.
f32 absf_b(f32 x) {
    if ((f64)x < 0.0)
        x = -x;
    return x;
}

// N64 0x80004F64: reads n bits from a packed byte stream at `data`, top bit first, and returns them as a 64-bit
// value; `go` 0 restarts the stream (byte index 0x800571F4 and bit index 0x800571F6, both s16) and returns 0.
// No Mercy: bits_read (0x80006154). No difference found (its byte / bit indices are at 0x80063554 / 0x80063556).
// - Per step: when the rest of the request fits in the current byte (bit + n <= 8) the n bits below the ones
//   already read are taken and the bit index moves on by n; else the rest of the byte (8 - bit bits) is taken, n
//   drops by that and the bit index moves on by it.
// - A bit index of 8 or more moves on to the next byte (bit -= 8, byte + 1).
unsigned long long bits_read(u32 data, s32 n, s32 go) {
    if (go == 0) {
        mem_w16(0x800571F4, 0);  // stream byte index
        mem_w16(0x800571F6, 0);  // stream bit index
        return 0;
    }
    unsigned long long out = 0;
    while (n > 0) {
        u16 bit = mem_u16(0x800571F6);
        s32 left = 8 - (s32)bit;  // bits still unread in the current byte
        if ((s32)(s16)bit + n < 9) {
            // ? the asm shifts the 64-bit value by n with the compiler's split 32-bit shift; n is at most 8 here
            out = out << n;
            u8 byte = mem_u8(data + (u32)(s32)mem_s16(0x800571F4));
            s32 part = (s32)byte >> ((s32)(s16)left - n);
            unsigned long long mask = 0;
            for (s16 k = 0; k < n; k++)
                mask = (mask << 1) | 1;
            out |= (unsigned long long)(long long)part & mask;  // part sign-extended to 64 bits (it is >= 0)
            mem_w16(0x800571F6, (u16)(mem_u16(0x800571F6) + n));
            n = 0;
        } else {
            s32 take = (s16)left;
            out = out << take;
            u8 byte = mem_u8(data + (u32)(s32)mem_s16(0x800571F4));
            unsigned long long mask = 0;
            for (s16 k = 0; k < take; k++)
                mask = (mask << 1) | 1;
            out |= (unsigned long long)byte & mask;
            n -= (s16)left;
            mem_w16(0x800571F6, (u16)(mem_u16(0x800571F6) + left));
        }
        s32 bit_now = mem_s16(0x800571F6);
        if (bit_now >= 8) {
            mem_w16(0x800571F6, (u16)(bit_now - 8));
            mem_w16(0x800571F4, (u16)(mem_u16(0x800571F4) + 1));
        }
    }
    return out;
}

// N64 0x800051CC: unpacks the 60-byte attribute record at `rec` from the packed bit stream at `data` with
// bits_read (top bit first): 44 fields of 1-32 bits.
// No Mercy: wrestler_data_unpack (0x800063BC). Byte 9 is 4 bits (No Mercy 6); after the four 12-bit halves at
// +40 come a 32-bit word at +48, a 1-bit word at +52 and a 1-bit half at +56 (No Mercy: four 3-bit bytes at +48,
// the 32-bit word at +52, the 1-bit word at +56, a 1-bit half at +60 and a 4-bit byte at +62).
// - bits_read(0, 0, 0) restarts the stream.
// - Bytes 0-26, then a 9-bit half at +28, bytes +30 / +31, a 9-bit half at +32, bytes +34-+39, four 12-bit halves
//   at +40, then the words at +48 / +52 and the half at +56. Each store keeps the low bits of the value read.
void wrestler_data_unpack(u32 rec, u32 data) {
    static const struct { u8 off, bits; } kBytes[] = {
        {0, 3},  {1, 4},  {2, 3},  {3, 4},  {4, 4},  {5, 3},  {6, 3},  {7, 3},  {8, 5},
        {9, 4},  {10, 4}, {11, 4}, {12, 4}, {13, 4}, {14, 4}, {15, 4}, {16, 4}, {17, 4},
        {18, 4}, {19, 4}, {20, 3}, {21, 5}, {22, 3}, {23, 3}, {24, 4}, {25, 3}, {26, 3},
    };
    bits_read(0, 0, 0);
    for (const auto &field : kBytes)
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
    mem_w32(rec + 48, (u32)bits_read(data, 32, 1));
    mem_w32(rec + 52, (u32)bits_read(data, 1, 1));
    mem_w16(rec + 56, (u16)bits_read(data, 1, 1));
}

// N64 0x80010B60: the joints' rotation matrix from three Euler angles in degrees (row vectors): row 0
// (cz cy, sz cx + cz sy sx, sz sx - cz sy cx), row 1 (-sz cy, cz cx - sz sy sx, cz sx + sz sy cx), row 2 (sy,
// -cy sx, cy cx); no translation.
// No Mercy: mtx_rotate_joint (0x80010E50). No difference found.
// - The three angles are scaled by pi/180 (0x8003FDC0) first; then sin and cos of x, of y, of z, in that order.
void mtx_rotate_joint(f32 *m, f32 ax, f32 ay, f32 az) {
    f32 deg_to_rad = mem_f32(0x8003FDC0);  // pi/180 (No Mercy's A_DEG_TO_RAD)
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

// N64 0x80010CD4: sets a matrix's translation (elements 12-14) to (x, y, z); the matrix is in RDRAM.
// No Mercy: mtx_set_translation (0x80010FC4). No difference found.
void mtx_set_translation(u32 m, f32 x, f32 y, f32 z) {
    mem_wf32(m + 48, x);
    mem_wf32(m + 52, y);
    mem_wf32(m + 56, z);
}

// mtx_set_translation (0x80010CD4) on a host matrix (model_build_skin's matrices are on its stack): the same stores.
// Not a separate original function (no N64 tag).
void mtx_set_translation(f32 *m, f32 x, f32 y, f32 z) {
    m[12] = x;
    m[13] = y;
    m[14] = z;
}

// N64 0x80010CE4: a rotation of `deg` degrees about y (row vectors: m[0] = m[10] = cos, m[8] = sin, m[2] = -sin,
// m[5] = m[15] = 1, the rest 0), on a host matrix.
// No Mercy: mtx_rotate_y (0x80010FD4). No difference found.
void mtx_rotate_y(f32 *m, f32 deg) {
    f32 rad = deg * mem_f32(0x8003FDC0);  // pi/180 (No Mercy's A_DEG_TO_RAD)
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

// mtx_rotate_y (0x80010CE4) on a matrix in RDRAM: every one of the 16 words is written, so the host matrix is built
// whole and stored. Not a separate original function (no N64 tag).
void mtx_rotate_y(u32 m, f32 deg) {
    f32 host_m[16];
    mtx_rotate_y(host_m, deg);
    for (u32 i = 0; i < 16; i++)
        mem_wf32(m + 4 * i, host_m[i]);
}

// N64 0x80010F80: fetches the next keyframe of the slot's animation stream (0x800704C0 + 192 * slot): nothing
// when bytes_left is 0; else starts a PI DMA of min(98, bytes_left) bytes from rom_next into buf[cur_buf] with
// priority `pri`, waits for the fetch before it when one is pending, then cur_buf ^= 1, dma_pending = 1, rom_next
// += n, bytes_left -= n. So afterwards buf[cur_buf] holds the keyframe fetched the time before.
// No Mercy: anim_stream_fetch (0x80011340). The PI handle is the one anim_system_init keeps at 0x800704BC, read
// on every try (No Mercy calls osCartRomInit on every try).
// - The slot is used as an s16.
// - func_80030250 (osInvalDCache) over the target buffer, n bytes.
// - The OSIoMesg at stream + 0x88 + 24 * cur_buf: retQueue (+4) = the queue at stream + 0x58 + 24 * cur_buf, pri
//   (+2) = pri, devAddr (+0xC) = rom_next, size (+0x10) = n, dramAddr (+8) = buf[cur_buf].
// - osEPiStartDma(handle, io_mesg, OS_READ) until it returns 0.
// - When dma_pending: osRecvMesg on the other buffer's queue (blocking, message dropped).
// - cur_buf, dma_pending = 1, rom_next and bytes_left (both re-read) stored.
void anim_stream_fetch(s32 slot, s32 pri) {
    u32 stream = 0x800704C0 + 192 * (u32)(s32)(s16)slot;  // animation stream (No Mercy's g_anim_streams[slot])
    s32 bytes_left = mem_s32(stream + 0x14);
    if (bytes_left == 0)
        return;
    u8 cur_buf = mem_u8(stream + 0x02);
    s32 n = 98;
    if (bytes_left < 98)
        n = bytes_left;
    u32 buf_slot = stream + 0x08 + 4 * (u32)cur_buf;  // buf[cur_buf]
    func_80030250(mem_u32(buf_slot), n);  // osInvalDCache over the target
    u32 io_mesg = stream + 0x88 + 24 * (u32)cur_buf;
    mem_w32(io_mesg + 4, stream + 0x58 + 24 * (u32)cur_buf);  // hdr.retQueue
    mem_w8(io_mesg + 2, (u8)pri);                            // hdr.pri
    mem_w32(io_mesg + 12, mem_u32(stream + 0x10));            // devAddr = rom_next
    mem_w32(io_mesg + 16, (u32)n);                            // size
    mem_w32(io_mesg + 8, mem_u32(buf_slot));                  // dramAddr = buf[cur_buf]
    s32 r;
    do {
        r = osEPiStartDma(mem_u32(0x800704BC), io_mesg, 0);  // cartridge PI handle (anim_system_init), OS_READ
    } while (r != 0);
    cur_buf ^= 1;
    if (mem_u8(stream + 0x03) != 0)  // dma_pending: wait for the fetch into the other buffer
        osRecvMesg(stream + 0x58 + 24 * (u32)cur_buf, 0, 1);
    mem_w8(stream + 0x02, cur_buf);
    mem_w8(stream + 0x03, 1);
    u32 rom_next = mem_u32(stream + 0x10);
    s32 left_now = mem_s32(stream + 0x14);
    mem_w32(stream + 0x10, rom_next + (u32)n);
    mem_w32(stream + 0x14, (u32)(left_now - n));
}

// N64 0x800124F4: starts streaming animation file `anim` (stored raw) into the slot's stream (0x800704C0 + 192 *
// slot): rom_next = the file's ROM start + 4, bytes_left = its size - 4, fetches the first keyframe (priority 1),
// stores anim, then anim_stream_advance starts the second.
// No Mercy: anim_stream_open (0x80012A8C). No difference found.
void anim_stream_open(s16 slot, s16 anim) {
    u32 stream = 0x800704C0 + 192 * (u32)(s32)slot;  // animation stream
    u32 info[4];  // sp+16: file_lookup's record (ROM start, ?, size, ...)
    file_lookup(info, (u16)anim);
    mem_w32(stream + 0x10, info[0] + 4);         // rom_next
    mem_w32(stream + 0x14, (u32)(info[2] - 4));  // bytes_left
    anim_stream_fetch(slot, 1);
    mem_w16(stream + 0x04, (u16)anim);  // anim
    anim_stream_advance(slot);
}

// N64 0x8001258C: moves the slot's stream on a keyframe: with bytes left, anim_stream_fetch(slot, 0); at the end
// of the file, when a fetch is pending, waits for it on the other buffer's queue and makes that buffer current
// (dma_pending = 0).
// No Mercy: anim_stream_advance (0x80012B24). No difference found.
void anim_stream_advance(s32 slot) {
    s16 s = (s16)slot;
    u32 stream = 0x800704C0 + 192 * (u32)(s32)s;  // animation stream
    if (mem_s32(stream + 0x14) != 0) {  // bytes_left
        anim_stream_fetch(s, 0);
        return;
    }
    if (mem_u8(stream + 0x03) != 0) {  // dma_pending
        u8 cur_buf = mem_u8(stream + 0x02) ^ 1;
        osRecvMesg(stream + 0x58 + 24 * (u32)cur_buf, 0, 1);
        mem_w8(stream + 0x02, cur_buf);
        mem_w8(stream + 0x03, 0);
    }
}

// N64 0x80012648: builds each joint's skin matrix, walking joints 1-19 in the order of 0x8003FDF8 (parents first).
// No Mercy: model_build_skin (0x80012BE0). No difference found beyond addresses (the build tables here hold 4
// entries, 16 bytes apart; No Mercy's 5).
// - A joint with a parent (0x8003FE0C) gets its position from the parent's joint matrix at the bind-pose offset
//   (bind x / y pairs, s8, at 0x8003FDD0), written into the joint record (A_MODELS + 2480 * slot + 124 * j, +0xC).
// - Its joint matrix is mtx_rotate_joint(rot at +0) with the position as translation.
// - The part's fit: a translation by -bind for joints with -1 in 0x8003FE40; else the build's scale (0x8003FE54 /
//   64 / 74, by the slot's build byte 0x80070808) with translation (row 0x8003FEC4[fit] by build - bind x, the
//   build's 0x8003FEA4 - bind y, the build's 0x8003FEB4).
// - The render node's local matrix (A_MODEL_NODES + 5500 * slot + 220 * j, +0x1C) = fit x joint matrix.
// - rot / pos are copied to prev_rot (+0x18) / prev_pos (+0x24).
void model_build_skin(s16 slot) {
    f32 joint_mtx[20][16];  // sp+32: the joints' matrices, by joint number
    f32 fit[16];            // sp+1312
    u32 node_base = A_MODEL_NODES + 5500 * (u32)(s32)slot;
    u32 joint_base = A_MODELS + 2480 * (u32)(s32)slot;
    for (u32 k = 1; k < 20; k++) {
        s32 j = mem_s8(0x8003FDF8 + k);  // joint evaluation order (No Mercy's A_JOINT_ORDER)
        u32 node = node_base + 220 * (u32)j;
        u32 joint = joint_base + 124 * (u32)j;
        s32 parent = mem_s8(0x8003FE0C + (u32)j);  // parent joint (No Mercy's A_JOINT_PARENT)
        if (parent != 0) {
            s32 bind_x = mem_s8(0x8003FDD0 + 2 * (u32)j), parent_bind_x = mem_s8(0x8003FDD0 + 2 * (u32)parent);
            s32 bind_y = mem_s8(0x8003FDD1 + 2 * (u32)j), parent_bind_y = mem_s8(0x8003FDD1 + 2 * (u32)parent);
            if ((u32)parent >= 20) VP_UNDECOMPILED("joint parent out of range");  // the original does not check
            // mtx_mul_point writes to host floats: the original writes the joint record's pos (+0xC) directly.
            f32 px, py, pz;
            mtx_mul_point(joint_mtx[parent], (f32)(bind_x - parent_bind_x), (f32)(bind_y - parent_bind_y), 0.0f, &px,
                          &py, &pz);
            mem_wf32(joint + 12, px);
            mem_wf32(joint + 16, py);
            mem_wf32(joint + 20, pz);
        }
        if ((u32)j >= 20) VP_UNDECOMPILED("joint number out of range");  // the original does not check
        mtx_rotate_joint(joint_mtx[j], mem_f32(joint + 0), mem_f32(joint + 4), mem_f32(joint + 8));
        mtx_set_translation(joint_mtx[j], mem_f32(joint + 12), mem_f32(joint + 16), mem_f32(joint + 20));
        if (mem_s8(0x8003FE40 + (u32)j) == -1) {  // part fit row (No Mercy's A_JOINT_FIT): -1 = bind offset only
            s32 bind_x = mem_s8(0x8003FDD0 + 2 * (u32)j), bind_y = mem_s8(0x8003FDD1 + 2 * (u32)j);
            mtx_translate(fit, (f32)-bind_x, (f32)-bind_y, 0.0f);
        } else {
            u32 build_offset = 4 * (u32)(s32)mem_s8(0x80070808 + (u32)(s32)slot);  // slot's build byte (A_BUILD)
            mtx_scale(fit, mem_f32(0x8003FE54 + build_offset),   // part scale x by build (A_FIT_SX)
                      mem_f32(0x8003FE64 + build_offset),        // y (A_FIT_SY)
                      mem_f32(0x8003FE74 + build_offset));       // z (A_FIT_SZ)
            s32 fit_row = mem_s8(0x8003FE40 + (u32)j);
            build_offset = 4 * (u32)(s32)mem_s8(0x80070808 + (u32)(s32)slot);
            s32 bind_y = mem_s8(0x8003FDD1 + 2 * (u32)j);
            f32 offset_y = mem_f32(0x8003FEA4 + build_offset) - (f32)bind_y;  // part offset y by build (A_FIT_Y)
            s32 bind_x = mem_s8(0x8003FDD0 + 2 * (u32)j);
            // part offset x: row 0x8003FEC4[fit_row] (A_FIT_X), by build
            f32 offset_x = mem_f32(build_offset + mem_u32(0x8003FEC4 + 4 * (u32)fit_row)) - (f32)bind_x;
            mtx_set_translation(fit, offset_x, offset_y, mem_f32(0x8003FEB4 + build_offset));  // z (A_FIT_Z)
        }
        // mtx_mul works on host matrices: the original writes the product straight into the node's local
        // matrix (node + 28).
        f32 local[16];
        mtx_mul(fit, joint_mtx[j], local);
        for (u32 i = 0; i < 16; i++)
            mem_wf32(node + 28 + 4 * i, local[i]);
        // prev_pos = pos, prev_rot = rot (word copies)
        u32 pos_x = mem_u32(joint + 12), pos_y = mem_u32(joint + 16), pos_z = mem_u32(joint + 20);
        u32 rot_x = mem_u32(joint + 0), rot_y = mem_u32(joint + 4), rot_z = mem_u32(joint + 8);
        mem_w32(joint + 36, pos_x);
        mem_w32(joint + 40, pos_y);
        mem_w32(joint + 44, pos_z);
        mem_w32(joint + 24, rot_x);
        mem_w32(joint + 28, rot_y);
        mem_w32(joint + 32, rot_z);
    }
}

// N64 0x8001366C: decodes one joint of a keyframe: a big-endian word with three 10-bit angles (bits 0-9 x,
// 10-19 y, 20-29 z, each x 0.3515625 = 360 / 1024 degrees). Bit 31 adds a position, bit 30 says which kind.
// Returns the N64 address of the next source byte.
// No Mercy: anim_decode_joint (0x800135D0). No difference found (the last absolute position is at 0x800704B0
// here; the source is an N64 address).
// - Bit 31 clear: rotation only.
// - Bit 30 clear: absolute, a word of sign-magnitude units (x bits 0-10, y 11-21, z 22-31); it also becomes
//   the last absolute position.
// - Bit 30 set: three sign-magnitude bytes x 0.5, added to the last absolute position.
u32 anim_decode_joint(u32 src, Vec3 *rot, Vec3 *pos) {
    u32 rot_word = (u32)mem_u8(src) << 24 | (u32)mem_u8(src + 1) << 16 | (u32)mem_u8(src + 2) << 8 |
                   (u32)mem_u8(src + 3);
    src += 4;
    const u32 has_pos = rot_word & 0x80000000u;
    const u32 is_delta = rot_word & 0x40000000u;
    rot->x = (f32)((f64)(f32)(s32)(rot_word & 0x3FF) * 0.3515625);  // 0x8004AAB8
    rot->y = (f32)((f64)(f32)(s32)(((s32)rot_word >> 10) & 0x3FF) * 0.3515625);
    rot->z = (f32)((f64)(f32)(s32)(((s32)rot_word >> 20) & 0x3FF) * 0.3515625);
    if (!has_pos)
        return src;
    if (is_delta) {
        const u8 bx = mem_u8(src), by = mem_u8(src + 1), bz = mem_u8(src + 2);
        src += 3;
        s32 x = bx & 0x7F, y = by & 0x7F, z = bz & 0x7F;
        if (bx & 0x80)
            x = -x;
        if (by & 0x80)
            y = -y;
        if (bz & 0x80)
            z = -z;
        pos->x = (f32)x;
        pos->y = (f32)y;
        pos->z = (f32)z;
        // Halved in double (0x8004AAC0 = 0.5), stored x, z, y as the asm does.
        const f32 half_x = (f32)((f64)pos->x * 0.5);
        const f32 half_z = (f32)((f64)pos->z * 0.5);
        const f32 half_y = (f32)((f64)pos->y * 0.5);
        pos->x = half_x;
        pos->z = half_z;
        pos->y = half_y;
        pos->x = pos->x + mem_f32(0x800704B0);  // last absolute joint position (No Mercy A_LAST_ABS_POS)
        pos->y = pos->y + mem_f32(0x800704B4);
        pos->z = pos->z + mem_f32(0x800704B8);
        return src;
    }
    const u32 pos_word = (u32)mem_u8(src) << 24 | (u32)mem_u8(src + 1) << 16 | (u32)mem_u8(src + 2) << 8 |
                         (u32)mem_u8(src + 3);
    src += 4;
    s32 x = (s32)pos_word;
    s32 y = (s32)pos_word >> 11;
    s32 z = (s32)pos_word >> 22;
    if (x & 0x400)
        x = -(x & 0x3FF);
    else
        x = x & 0x3FF;
    if (y & 0x400)
        y = -(y & 0x3FF);
    else
        y = y & 0x3FF;
    if (z & 0x200)
        z = -(z & 0x1FF);
    else
        z = z & 0x1FF;
    pos->x = (f32)x;
    pos->y = (f32)y;
    pos->z = (f32)z;
    mem_wf32(0x800704B0, pos->x);  // becomes the last absolute position
    mem_wf32(0x800704B4, pos->y);
    mem_wf32(0x800704B8, pos->z);
    return src;
}

// The ring side (0-3) nearest a world point: by which diagonal half-plane (x, z) falls in. No N64 address of
// its own: No Mercy's nm_model.cpp keeps it static (inlined twice in anim_frame_events).
static s32 side_of_point(f32 x, f32 z) {
    if (z <= x)
        return (-z <= x) ? 1 : 2;
    return (-z <= x) ? 0 : 3;
}

// N64 0x800138FC: fires the animation's (frame, event) byte pairs (eight pairs from byte 20 of the animation's
// 36-byte record, the table at 0x800707C4 from animation 6800) whose frame equals `frame`.
// No Mercy: anim_frame_events (0x80013860). The code ranges differ: 1-169 a sound through sfx_play_slot (the
// sound front end), 170-189 anim_hand_pose_set (176-195 in No Mercy), 190-199 a voice through
// wrestler_voice_id / voice_play (new; No Mercy has 170-175 anim_event_special instead). The rope codes 200-243
// are as No Mercy's.
// - 1-169: when animation sounds are on, sound code + 0x100 for the slot.
// - 170-189: the hand shape code - 170.
// - 190-199: when animation sounds are on, voice code - 190.
// - 200-219: a rope push: kind from 0x8003FE20[code - 200] (6 dropped when joint 1's world z >= 280, 10 when
//   the drawn y is 0; 6 becomes 12 when z >= 230), the side from joint 1's world x / z, moved, when it is not
//   on the axis the body faces along, to that axis's side by the sign of joint 1's z or x,
//   ring_rope_push(kind, side, the x or z along it).
// - 220-243: limbs grab or release the ropes (240-243 release the limb in 0x8003FE20[code - 220]).
void anim_frame_events(s16 slot, s16 frame) {
    const s16 anim = mem_s16(0x800704C4 + 192 * (u32)(s32)slot);  // the slot's animation stream: its animation
    u32 event = mem_u32(0x800707C4) + (u32)((s32)anim * 36 - 244800) + 20;  // anim records buffer; 244800 = 6800 x 36
    if (event == 0)
        return;
    const u32 model = A_MODELS + 2480 * (u32)(s32)slot;  // the slot's model block
    for (u32 i = 0; i < 8; i++, event += 2) {
        const u8 code = mem_u8(event + 1);
        if (code == 0)
            continue;
        if ((s32)mem_u8(event) != (s32)frame)
            continue;
        if (code < 170) {
            if (mem_s16(A_ANIM_SOUND_ON) != 0)
                sfx_play_slot(slot, (s16)(code | 0x100));
            continue;
        }
        if (code < 190) {
            anim_hand_pose_set(slot, (u16)(code - 170));  // No Mercy's anim_hand_pose_set
            continue;
        }
        if (code < 200) {
            if (mem_s16(A_ANIM_SOUND_ON) == 0)
                continue;
            const s16 voice = wrestler_voice_id(slot, (s16)(code - 190));
            voice_play(voice);
            continue;
        }
        if ((s32)code - 200 < 20) {
            s32 kind = mem_s8(0x8003FE20 + (u32)(code - 200));  // rope push kind per code (No Mercy A_ROPE_KINDS)
            // Joint 1's world point: x at model + 0xD0, z at + 0xD8 (A_MODEL_JOINT_PT_A_WORLD + 124).
            if (kind == 6 && 280.0 <= (f64)mem_f32(model + 0xD8))  // 0x8004AAC8
                kind = 0;
            if ((s16)kind == 10 && (f64)mem_f32(A_MODEL_TRANS_Y + 2480 * (u32)(s32)slot) == 0.0)
                kind = 0;
            if ((s16)kind <= 0)
                continue;
            const f32 wx = mem_f32(model + 0xD0);
            const f32 wz = mem_f32(model + 0xD8);
            s32 side = side_of_point(wx, wz);
            // The quarter turn the body faces, from the block's yaw (+0x78): 0x8004AAD0 = 45, 0x8004AAD8 = 1 / 90.
            const s32 quarter = (s32)(((f64)(-mem_f32(model + 0x78)) + 45.0) * 0.011111111111111112);
            const s32 facing_side = quarter + 2;
            if ((s16)kind == 9) {
                side = quarter + 3;
            } else if ((side & 1) != (facing_side & 1)) {
                if (side & 1)
                    side = (0.0f <= wz) ? 0 : 2;
                else
                    side = (0.0f <= wx) ? 1 : 3;
            }
            side = (s16)side % 4;
            const f32 along = (side & 1) ? wz : wx;
            if ((s16)kind == 6 && 230.0f <= mem_f32(model + 0xD8))
                kind = 12;
            ring_rope_push((s16)kind, (s16)side, along);
            continue;
        }
        const s32 rope_code = (s16)(code - 220);
        if (rope_code >= 20) {
            // 240-243: release the limb the table names (0x8003FE20 + 20..23).
            rope_release((s16)slot, (s16)mem_s8(0x8003FE20 + (u32)rope_code));  // No Mercy rope_release
            continue;
        }
        if ((s16)(rope_code % 10) == 0) {
            if (rope_code < 10) {  // 220: release the hands' limbs 1-3
                rope_release(slot, 1);
                rope_release(slot, 2);
                rope_release(slot, 3);
            } else {  // 230: the feet's limbs 5-7
                rope_release(slot, 5);
                rope_release(slot, 6);
                rope_release(slot, 7);
            }
            continue;
        }
        s32 limb, rope;
        if (rope_code < 10) {  // 221-229: a hand (limb 1-3) takes rope 2 - (k - 1) % 3
            const s32 k = rope_code - 1;
            rope = 2 - k % 3;
            limb = (s32)((f64)k * 0.3333333333333333) + 1;  // 0x8004AAE0
        } else {  // 231-239: a foot (limb 5-7)
            const s32 k = rope_code - 11;
            rope = 2 - k % 3;
            limb = (s32)((f64)k * 0.3333333333333333) + 5;  // 0x8004AAE8
        }
        // The limb's joint (0x8003FE38[limb], No Mercy A_LIMB_JOINTS), counted from 1: its pt_a_world.
        const s32 jt = mem_s8(0x8003FE38 + (u32)(s32)(s16)limb);
        const u32 point = A_MODEL_JOINT_PT_A_WORLD + (u32)(jt * 124) + 2480 * (u32)(s32)slot;
        const s32 side = side_of_point(mem_f32(point), mem_f32(point + 8));
        rope_attach(slot, (s16)limb, (s16)side, (s16)rope);  // No Mercy rope_attach
        rope_release(slot, (s16)limb);                         // No Mercy rope_release
        mem_w8(0x800707C8 + 8 * (u32)(s32)slot + (u32)(s32)(s16)limb, (u8)rope);  // the limb's rope (No Mercy A_LIMB_ROPE)
        mem_w8(0x800707E8 + 8 * (u32)(s32)slot + (u32)(s32)(s16)limb, (u8)side);  // its side (No Mercy A_LIMB_ROPE_SIDE)
    }
}

// N64 0x800159A8: shows or hides a wrestler's model: hiding sets the top bit of the draw mode of its render nodes
// (from node 1's byte), showing clears it, but only once the model has loaded (0x8007F698 + slot, the top bit).
// Returns `visible`, or 0 when asked to show a model that has not loaded.
// No Mercy: wrestler_model_visible (0x800159FC). No Mercy's decomp draws through host_model_visible; here the
// draw-mode byte is written through wrestler_nodes_mode_set as the asm does, and the function returns a value.
s16 wrestler_model_visible(s16 slot, s16 visible) {
    const u32 node1_mode = A_MODEL_NODES + 5500 * (u32)(s32)slot + 220 + 24;  // node 1's draw mode byte (0x800929F4)
    if (visible == 1) {
        if (mem_s8(0x8007F698 + (u32)(s32)slot) >= 0)  // model load step: top bit set once loaded
            return 0;
        wrestler_nodes_mode_set(slot, (u8)(mem_u8(node1_mode) & 0x7F));
    } else {
        wrestler_nodes_mode_set(slot, (u8)(mem_u8(node1_mode) | 0x80));
    }
    return visible;
}

// N64 0x80003DC4: looks up archive file `id` (1-13090).
// - out[0] / out[1]: its ROM start and end (table *0x80056FE0, bit 0 cleared, plus the archive base 0x152DF0).
// - out[2]: its unpacked size (table *0x80056FE4).
// - out[3]: its packed length (end - start) when bit 0 of the start word is set, else 0.
// No Mercy: file_lookup (0x80003BD0). No difference found (range 1-13090, ROM base 0x152DF0, tables
// 0x80056FE0 / 0x80056FE4).
void file_lookup(u32 *out, u16 id) {
    // Out of range (0, or 13091 up) the original spins on itself for good (0x80003DE0: j 0x80003DE0), hanging the
    // game; the hang is not reproduced.
    if (id == 0 || id >= 13091)
        VP_UNDECOMPILED("file_lookup: a file number out of range (the original hangs)");
    u32 off = 4u * (u32)(u16)(id - 1);
    u32 entry = mem_u32(0x80056FE0) + off;  // file start table (pointer)
    u32 start = mem_u32(entry);
    out[0] = start;
    out[1] = mem_u32(entry + 4);
    out[0] = out[0] & ~1u;
    out[1] = out[1] & ~1u;
    out[0] = out[0] + 0x152DF0;  // ROM address of the archive
    out[1] = out[1] + 0x152DF0;
    out[2] = mem_u32(off + mem_u32(0x80056FE4));  // unpacked size table (pointer)
    if (start & 1)
        out[3] = out[1] - out[0];
    else
        out[3] = 0;
}

// N64 0x80012F90: decodes the slot's current keyframe (stream buf[cur_buf]: the stream records at 0x800704C0 + 192 x
// slot, cur_buf the byte at +2, the u32 buffers at +8) into the rotation (+0) and position (+12) of joint records
// 1-19 of the slot's model block (A_MODELS + 2480 x slot + 124 x j), one anim_decode_joint each.
// No Mercy: model_decode_frame (0x80013234). No difference found (the addresses are this game's). anim_decode_joint
// writes host Vec3s here, so each joint's rotation and position go through host copies seeded from the record
// (it writes the position only when the joint has one).
void model_decode_frame(s16 slot) {
    u32 stream = 0x800704C0 + 192u * (u32)(s32)slot;  // No Mercy's g_anim_streams[slot]
    u32 src = mem_u32(stream + 8 + 4u * mem_u8(stream + 2));  // buf[cur_buf]
    u32 jt = A_MODELS + 2480u * (u32)(s32)slot + 124;  // joint record 1
    for (u32 j = 1; j < 20; j++) {
        Vec3 rot = {mem_f32(jt + 0), mem_f32(jt + 4), mem_f32(jt + 8)};
        Vec3 pos = {mem_f32(jt + 12), mem_f32(jt + 16), mem_f32(jt + 20)};
        src = anim_decode_joint(src, &rot, &pos);
        mem_wf32(jt + 0, rot.x);
        mem_wf32(jt + 4, rot.y);
        mem_wf32(jt + 8, rot.z);
        mem_wf32(jt + 12, pos.x);
        mem_wf32(jt + 16, pos.y);
        mem_wf32(jt + 20, pos.z);
        jt += 124;
    }
}

// The angle wrap model_decode_frame_interp inlines six times (no N64 address of its own): a value above 180 comes
// down by 360 and one at or below -180 goes up by 360 until it is in (-180, 180], each step in f64 and rounded
// back to f32; 0 <= v picks the downward side (a NaN takes the other one and is kept).
static f32 interp_wrap_deg(f32 v) {
    f64 d = (f64)v;
    if (0.0 <= d) {
        if (180.0 < d) {  // 0x8004AA98
            f64 t = d - 360.0;  // 0x8004AAA0
            for (;;) {
                v = (f32)t;
                t = (f64)v;
                if (!(180.0 < t))
                    break;
                t = t - 360.0;
            }
        }
    } else if (d <= -180.0) {  // 0x8004AAA8
        f64 t = (f64)v + 360.0;
        for (;;) {
            v = (f32)t;
            t = (f64)v;
            if (!(t <= -180.0))
                break;
            t = t + 360.0;
        }
    }
    return v;
}

// N64 0x80013034: an in-between frame: moves the slot's stream on (anim_stream_advance), decodes the next keyframe
// into a scratch pose, and moves joints 1-19 (in the order of the s8 table 0x8003FDF8) toward it by the weight
// 0x8003FEF0[phase % 3] (0.5, 1/3, 0.5).
// No Mercy: model_decode_frame_interp (0x800132D8). No difference found (the tables and records are this game's).
// - The decode: joint j's rotation into target_rot[j], its position into target_pos[j].
// - Per joint j in order: a joint with no parent (s8 table 0x8003FE0C) moves its position (record +12) by the
//   weight; each rotation axis's difference target - current is wrapped into (-180, 180]; when |x| or |z| of it
//   exceeds 120 both get 180 added and are wrapped again; the rotation (record +0) moves by difference x weight.
void model_decode_frame_interp(s16 slot, s16 phase) {
    Vec3 target_pos[20];  // sp+16 (entry 0 unused)
    Vec3 target_rot[20];  // sp+256 (entry 0 unused)
    s32 rem = phase % 3;  // mult by 0x55555556: a truncating remainder, negative for a negative phase
    u32 weight_at = 0x8003FEF0 + 4u * (u32)(s32)(s16)rem;  // f32[3]: 0.5, 1/3, 0.5 (No Mercy A_INTERP_WEIGHTS)
    anim_stream_advance(slot);
    u32 stream = 0x800704C0 + 192u * (u32)(s32)slot;  // No Mercy's g_anim_streams[slot]
    u32 src = mem_u32(stream + 8 + 4u * mem_u8(stream + 2));  // buf[cur_buf]
    for (u32 j = 1; j < 20; j++)
        src = anim_decode_joint(src, &target_rot[j], &target_pos[j]);
    u32 block = A_MODELS + 2480u * (u32)(s32)slot;
    for (u32 k = 1; k < 20; k++) {
        s32 j = mem_s8(0x8003FDF8 + k);  // s8[20]: joint order (No Mercy A_JOINT_ORDER)
        u32 jt = block + 124u * (u32)j;  // joint record j
        // ? the original does not check j against the 20 scratch entries
        if ((u32)j >= 20) VP_UNDECOMPILED("joint order entry out of range");
        if (mem_s8(0x8003FE0C + (u32)j) == 0) {  // s8[20]: joint parent (No Mercy A_JOINT_PARENT); 0 none
            f32 cur = mem_f32(jt + 12);
            f32 step = target_pos[j].x - cur;
            step = step * mem_f32(weight_at);
            mem_wf32(jt + 12, cur + step);
            cur = mem_f32(jt + 16);
            step = target_pos[j].y - cur;
            step = step * mem_f32(weight_at);
            mem_wf32(jt + 16, cur + step);
            cur = mem_f32(jt + 20);
            step = target_pos[j].z - cur;
            step = step * mem_f32(weight_at);
            mem_wf32(jt + 20, cur + step);
        }
        target_rot[j].x = interp_wrap_deg(target_rot[j].x - mem_f32(jt + 0));
        target_rot[j].y = interp_wrap_deg(target_rot[j].y - mem_f32(jt + 4));
        target_rot[j].z = interp_wrap_deg(target_rot[j].z - mem_f32(jt + 8));
        if (120.0 < (f64)absf_b(target_rot[j].x) || 120.0 < (f64)absf_b(target_rot[j].z)) {  // 0x8004AAB0
            target_rot[j].x = interp_wrap_deg(target_rot[j].x + 180.0f);
            target_rot[j].z = interp_wrap_deg(target_rot[j].z + 180.0f);
        }
        f32 step = target_rot[j].x * mem_f32(weight_at);
        mem_wf32(jt + 0, mem_f32(jt + 0) + step);
        step = target_rot[j].y * mem_f32(weight_at);
        mem_wf32(jt + 4, mem_f32(jt + 4) + step);
        step = target_rot[j].z * mem_f32(weight_at);
        mem_wf32(jt + 8, mem_f32(jt + 8) + step);
    }
}

// N64 0x80013F90: every hand and foot of the slot lets go of the ropes: for limbs 0-7 holding a rope (s8 table
// 0x800707C8 + 8 x slot, -1 none), rope_attach(slot, 0, side, rope) with the side from 0x800707E8 + 8 x slot
// (writes (slot, limb 0) as the rope's holder), then the limb's rope byte -1.
// No Mercy: ropes_release_all (0x80013EB0). The per-limb release is inline here (No Mercy calls rope_release,
// which does the same); the rope-holder write is rope_attach (No Mercy rope_attach).
void ropes_release_all(s32 slot) {
    s16 s = (s16)slot;
    u32 limb_rope = 0x800707C8 + 8u * (u32)(s32)s;  // s8[4][8]: the rope each limb holds (No Mercy A_LIMB_ROPE)
    u32 limb_side = 0x800707E8 + 8u * (u32)(s32)s;  // s8[4][8]: that rope's side (No Mercy A_LIMB_ROPE_SIDE)
    for (u32 limb = 0; limb < 8; limb++) {
        s32 rope = mem_s8(limb_rope + (u32)(s32)(s16)limb);
        if (rope < 0)
            continue;
        rope_attach(s, 0, mem_s8(limb_side + (u32)(s32)(s16)limb), (s16)rope);
        mem_w8(limb_rope + (u32)(s32)(s16)limb, 0xFF);
    }
}

// N64 0x800129C4: the first frames of a new animation (0-4) lean toward the previous pose by the frame's weight
// (f32 table 0x8003FEDC, by frame).
// No Mercy: model_blend_prev (0x80012F48). No difference found (the weight table and records are this game's).
// - On frame 0, unless mode bit 4 is set: the previous positions (+36 / +44) of joints 1-19 are re-centred on joint
//   1's (read once, before the loop): x and z; y (+40) too with mode bit 8.
// - Per joint 1-19: a joint with no parent (s8 table 0x8003FE0C) moves its position (+12) by (prev_pos - pos) x
//   weight; the rotation differences prev_rot - rot (+24 - +0) are wrapped into (-180, 180] and stored in prev_rot;
//   when |x| and |z| of them both exceed 110 both get 180 added and are wrapped again; the rotation moves by
//   difference x weight.
void model_blend_prev(s16 slot, s16 frame, s8 mode) {
    u32 block = A_MODELS + 2480u * (u32)(s32)slot;
    if (frame == 0 && !(mode & 4)) {
        f32 root_x = mem_f32(block + 0xA0);  // joint 1's prev_pos.x
        f32 root_z = mem_f32(block + 0xA8);  // joint 1's prev_pos.z
        for (u32 j = 1; j < 20; j++) {
            u32 jt = block + 124 * j;
            f32 x = mem_f32(jt + 36) - root_x;
            f32 z = mem_f32(jt + 44) - root_z;
            mem_wf32(jt + 36, x);
            mem_wf32(jt + 44, z);
        }
        if (mode & 8) {
            f32 root_y = mem_f32(block + 0xA4);  // joint 1's prev_pos.y
            for (u32 j = 1; j < 20; j++) {
                u32 jt = block + 124 * j;
                mem_wf32(jt + 40, mem_f32(jt + 40) - root_y);
            }
        }
    }
    u32 weight_at = 0x8003FEDC + 4u * (u32)(s32)frame;  // f32[5]: blend weight by frame (No Mercy A_BLEND_WEIGHTS)
    for (u32 j = 1; j < 20; j++) {
        u32 jt = block + 124 * j;
        if (mem_s8(0x8003FE0C + j) == 0) {  // s8[20]: joint parent (No Mercy A_JOINT_PARENT); 0 none
            f32 cur = mem_f32(jt + 12);
            f32 step = mem_f32(jt + 36) - cur;
            step = step * mem_f32(weight_at);
            mem_wf32(jt + 12, cur + step);
            cur = mem_f32(jt + 16);
            step = mem_f32(jt + 40) - cur;
            step = step * mem_f32(weight_at);
            mem_wf32(jt + 16, cur + step);
            cur = mem_f32(jt + 20);
            step = mem_f32(jt + 44) - cur;
            step = step * mem_f32(weight_at);
            mem_wf32(jt + 20, cur + step);
        }
        mem_wf32(jt + 24, interp_wrap_deg(mem_f32(jt + 24) - mem_f32(jt + 0)));
        mem_wf32(jt + 28, interp_wrap_deg(mem_f32(jt + 28) - mem_f32(jt + 4)));
        mem_wf32(jt + 32, interp_wrap_deg(mem_f32(jt + 32) - mem_f32(jt + 8)));
        if (110.0 < (f64)absf_b(mem_f32(jt + 24)) && 110.0 < (f64)absf_b(mem_f32(jt + 32))) {  // 0x8004AA90
            mem_wf32(jt + 24, interp_wrap_deg(mem_f32(jt + 24) + 180.0f));
            mem_wf32(jt + 32, interp_wrap_deg(mem_f32(jt + 32) + 180.0f));
        }
        f32 step = mem_f32(jt + 24) * mem_f32(weight_at);
        mem_wf32(jt + 0, mem_f32(jt + 0) + step);
        step = mem_f32(jt + 28) * mem_f32(weight_at);
        mem_wf32(jt + 4, mem_f32(jt + 4) + step);
        step = mem_f32(jt + 32) * mem_f32(weight_at);
        mem_wf32(jt + 8, mem_f32(jt + 8) + step);
    }
}

// N64 0x80013F20: limb `limb` of the slot lets go of its rope, if it holds one (s8 table 0x800707C8 + 8 x slot, -1
// none): rope_attach(slot, 0, side, rope) with the side from 0x800707E8 + 8 x slot, then the limb's rope byte -1.
// No Mercy: rope_release (0x80013E40). No difference found (the tables are this game's; the holder write is
// rope_attach, No Mercy's rope_attach).
void rope_release(s16 slot, s16 limb) {
    u32 limb_rope = 0x800707C8 + 8u * (u32)(s32)slot + (u32)(s32)limb;  // s8[4][8]: rope held (No Mercy A_LIMB_ROPE)
    s32 rope = mem_s8(limb_rope);
    if (rope < 0)
        return;
    s32 side = mem_s8(0x800707E8 + 8u * (u32)(s32)slot + (u32)(s32)limb);  // s8[4][8]: its side (A_LIMB_ROPE_SIDE)
    rope_attach(slot, 0, (s16)side, (s16)rope);
    mem_w8(limb_rope, 0xFF);
}

// N64 0x80015A78: asks for slot `slot`'s model to be (re)loaded as roster `roster`, costume `costume` & 3, when no
// load is running (step byte 0x8007F698[slot] < 0) and either differs from the current costume (0x80079EBC) / name
// (0x8007F690): stores them, sets the load step to 0, and hides the slot's nodes (wrestler_nodes_mode_set with node
// 1's draw byte | 0x80). Returns 1 while a load is running (step >= 0), else 0.
s32 wrestler_model_set_costume(s16 slot, s16 roster, s32 costume) {
    u32 step = 0x8007F698 + slot;  // s8[4]: model load step, -1 loaded
    if (mem_s8(step) < 0) {
        u32 cost = 0x80079EBC + 2 * slot;  // s16[4]: the costume
        u32 name = 0x8007F690 + 2 * slot;  // s16[4]: the model name
        s32 c = costume & 3;
        if (c != mem_s16(cost) || roster != mem_s16(name)) {
            mem_w16(cost, (u16)c);
            mem_w16(name, (u16)roster);
            mem_w8(step, 0);
            wrestler_nodes_mode_set(slot, (u8)(mem_u8(A_MODEL_NODES + 5500 * slot + 244) | 0x80));
        }
    }
    return mem_s8(step) >= 0 ? 1 : 0;
}

// N64 0x8014D03C: unpacks a wrestler's move set for `slot` from the packed data at `data`.
// No Mercy: moveset_unpack (0x8013CBAC).
// - Records are 32 bytes with the flags at +28 (No Mercy 36, +32), cleared as +0..+26 and +28..+31
//   (+27 left alone).
// - The records and the animation -> record index are read from files 631 / 633 into heap buffers
//   and freed at the end (No Mercy reads them in RAM, 0x8016B344 / 0x80162A90).
// - Three move lists picked by attrs +48 bits 2 then 4 (No Mercy two by attrs +52 bit 2).
// - The entry's flag bits 1 / 2 are for record +10 / +9: bit set, a 0 there becomes 3 (another value is
//   kept); bit clear, the byte is cleared (No Mercy has no such step).
// - The fixed-move table is cut after 17 entries without attrs +48 bit 4 (No Mercy takes all).
// - The moves 73-80 copy with attrs +48 bit 4 is new.
// - The attrs' move bits go to +56 (u16) / +52 (No Mercy +60 / +56).
// Steps:
// - Clears the slot's 548 moves (animation 0x800906B0, record index 0x8009C4A0, 1096 bytes a slot;
//   the 32-byte move records 0x800A4AC0, 17536 a slot; the follow-up index 0x800A1BA0, 548 a slot).
// - Reads the move records (file 631) and the animation -> record index (file 633) into heap
//   buffers.
// - Each move-list entry's animation from the packed bits (list 0x8003D924 / 928 / 92C by attrs +48
//   bits 2 / 4; widths 0x8003D930, id lists 0x8003EA8C), with the entry's three flag bits setting
//   record +10 / +9 to 3 (or clearing them) and +28 bit 0x8000.
// - The fixed moves (0x80154540; past the 17th entry only with attrs +48 bit 4).
// - Moves that follow others (0x801545B8).
// - With attrs +48 bit 4 moves 73-80 all take move 73's.
// - For moves with record flags 0x1E00 a follow-up at 292 + n (at most 256).
// - Then the attrs' move bits (+56 from 0x801546A8, +52 from 0x80154720 and moves 235 / 265 / 266).
// - Frees the buffers.
void moveset_unpack(s32 slot, u32 data, u32 attrs) {
    const u32 anims = A_MOVE_ANIMS + 1096u * (u32)slot;    // s16 animation per move
    const u32 record_ids = A_MOVE_RECORD_IDS + 1096u * (u32)slot;   // s16 record index per move
    const u32 sets = A_MOVESETS + 17536u * (u32)slot;    // 32-byte move records
    const u32 followups = A_MOVE_FOLLOWUP + 548u * (u32)slot;      // u8 follow-up index per move
    for (s32 i = 0; i < 548; i++) {
        u32 move = sets + 32u * (u32)i;
        mem_w16(move + 0, 0);
        mem_w16(move + 2, 0);
        mem_w16(move + 4, 0);
        for (u32 k = 6; k <= 26; k++)
            mem_w8(move + k, 0);  // +27 is not cleared
        mem_w32(move + 28, 0);
        mem_w8(followups + (u32)i, 0);
        mem_w16(anims + 2u * (u32)i, 0);
        mem_w16(record_ids + 2u * (u32)i, 0);
    }
    u32 info_a[4];  // file_read's info record (sp+16)
    u32 info_b[4];  // (sp+32)
    const u32 records = heap_alloc(0x11FE0);  // 73696 bytes: the 32-byte move records
    file_read(info_a, 631, records);
    const u32 index = heap_alloc(32322);  // s16 record index by animation
    file_read(info_b, 633, index);

    // No address of its own: the store / look-up / 32-byte copy the original repeats inline.
    auto assign = [&](s32 dest, s32 anim) {
        mem_w16(anims + 2u * (u32)dest, (u16)anim);
        s32 rec = mem_s16(index + 2u * (u32)anim);
        mem_w16(record_ids + 2u * (u32)dest, (u16)rec);
        u32 from = records + 32u * (u32)rec;
        u32 to = sets + 32u * (u32)dest;
        for (u32 k = 0; k < 32; k += 4)
            mem_w32(to + k, mem_u32(from + k));
    };

    const u32 list_bits = mem_u32(attrs + offsetof(WrestlerAttrs, traits));  // read once for both tests
    u32 list_entry = mem_u32(A_MOVE_LISTS);
    if (list_bits & trait::StyleHybrid)
        list_entry = mem_u32(A_MOVE_LIST_ATTR2);
    if (list_bits & trait::StyleShoot)
        list_entry = mem_u32(A_MOVE_LIST_ATTR4);
    bits_read(0, 0, 0);
    while (mem_s16(list_entry) != -1) {
        s32 width = 0;
        for (s32 k = 0; k < 4; k++) {
            s32 list_width = mem_s16(0x8003D930 + 2u * (u32)(s32)mem_s16(list_entry + 2 + 2u * (u32)k));
            if (width < list_width)
                width = list_width;
        }
        unsigned long long packed = bits_read(data, width + 5, 1);
        unsigned long long mask = 0;  // `width` ones, built a bit at a time
        for (s32 k = 0; k < width; k++)
            mask = (mask << 1) | 1;
        u32 pick = (u32)(packed >> (width & 63)) & 3;
        s32 list = mem_s16(list_entry + 2 + 2u * pick);
        u32 flags = (u32)(packed >> ((width + 2) & 63)) & 7;  // the entry's three flag bits
        s32 anim = mem_s16(mem_u32(0x8003EA8C + 4u * (u32)list) + 2u * ((u32)packed & (u32)mask));  // low words
        assign(mem_s16(list_entry), anim);
        u32 move = sets + 32u * (u32)(s32)mem_s16(list_entry);
        if (flags & 1) {
            if (mem_s8(move + 10) == 0)
                mem_w8(move + 10, 3);
        } else {
            mem_w8(move + 10, 0);
        }
        if (flags & 2) {
            if (mem_s8(move + 9) == 0)
                mem_w8(move + 9, 3);
        } else {
            mem_w8(move + 9, 0);
        }
        if (flags & 4)
            mem_w32(move + 28, mem_u32(move + 28) | 0x8000);
        list_entry += 10;
    }
    // The fixed moves: {s16 move, s16 list, s16 index}; the first 17 always, the rest with attrs +48 bit 4
    // (attrs +48 re-read per entry).
    for (u32 entry = 0x80154540; mem_s16(entry) != -1; entry += 6) {
        if (((mem_u32(attrs + offsetof(WrestlerAttrs, traits)) >> 2) & 1) | ((s32)entry < (s32)0x801545A6u))
            assign(mem_s16(entry), mem_s16(mem_u32(0x8003EA8C + 4u * (u32)(s32)mem_s16(entry + 2)) +
                                           2u * (u32)(s32)mem_s16(entry + 4)));
    }
    // Moves that follow others: {s16 from, s16 to, s16 step}; to > 0: one move; else the -to moves after
    // `from`, each `step` on (the asm tests after the body, so to == 0 still assigns one).
    for (u32 entry = 0x801545B8; mem_s16(entry) != -1; entry += 6) {
        s32 to = mem_s16(entry + 2);
        if (to > 0) {
            assign(to, mem_s16(anims + 2u * (u32)(s32)mem_s16(entry)) + mem_s16(entry + 4));
        } else {
            s32 i = to;
            s32 move = mem_s16(entry);
            s32 anim = mem_s16(anims + 2u * (u32)move);
            do {
                move++;
                anim += mem_s16(entry + 4);  // kept as s32 between moves, as the original
                assign(move, anim);
            } while (++i < 0);
        }
    }
    if (mem_u32(attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) {
        // moves 73-80 all take move 73's animation and record (read once)
        s32 anim = mem_s16(anims + 2u * 73);
        s32 rec = mem_s16(index + 2u * (u32)anim);
        for (s32 i = 73; i < 81; i++) {
            mem_w16(anims + 2u * (u32)i, (u16)anim);
            mem_w16(record_ids + 2u * (u32)i, (u16)rec);
            u32 from = records + 32u * (u32)rec;
            u32 to = sets + 32u * (u32)i;
            for (u32 k = 0; k < 32; k += 4)
                mem_w32(to + k, mem_u32(from + k));
        }
    }
    s32 n = 0;
    for (s32 i = 0; i < 292; i++) {
        if (!(mem_u32(sets + 32u * (u32)i + 28) & 0x1E00))
            continue;
        mem_w8(followups + (u32)i, (u8)n);
        assign(292 + n, mem_s16(anims + 2u * (u32)i) + 1);
        n++;
        if (n >= 256)
            break;
    }
    // {s16 move, pad, u32 bits}: a move that has an animation sets the bits
    for (u32 entry = 0x801546A8; mem_s16(entry) != -1; entry += 8)
        if (mem_s16(anims + 2u * (u32)(s32)mem_s16(entry)) != 0)
            mem_w16(attrs + offsetof(WrestlerAttrs, has_move_b), (u16)(mem_u16(attrs + offsetof(WrestlerAttrs, has_move_b)) | mem_u32(entry + 4)));  // lhu / or / sh: the low 16 bits
    for (u32 entry = 0x80154720; mem_s16(entry) != -1; entry += 8)
        if (mem_s16(anims + 2u * (u32)(s32)mem_s16(entry)) != 0)
            mem_w32(attrs + offsetof(WrestlerAttrs, has_move_a), mem_u32(attrs + offsetof(WrestlerAttrs, has_move_a)) | mem_u32(entry + 4));
    if (mem_u32(sets + 32u * 235 + 28) & 8)
        mem_w32(attrs + offsetof(WrestlerAttrs, has_move_a), mem_u32(attrs + offsetof(WrestlerAttrs, has_move_a)) | 1);
    if (mem_u32(sets + 32u * 265 + 28) & 0x20)
        mem_w32(attrs + offsetof(WrestlerAttrs, has_move_a), mem_u32(attrs + offsetof(WrestlerAttrs, has_move_a)) | 4);
    if (mem_u32(sets + 32u * 266 + 28) & 0x20)
        mem_w32(attrs + offsetof(WrestlerAttrs, has_move_a), mem_u32(attrs + offsetof(WrestlerAttrs, has_move_a)) | 8);
    heap_free(index);
    heap_free(records);
}
}  // namespace vpw2
