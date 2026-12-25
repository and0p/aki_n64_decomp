// wm_model.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_model.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x80147E68: unpacks a wrestler data buffer into the slot's attribute record (0x80096280 + 60 x slot).
// No Mercy: slot_load_b (0x8013CB38). The records are 60 bytes apart here (No Mercy 64); the slot is taken
// as s16.
void slot_load_b(s32 slot, u32 data) {
    wrestler_data_unpack(A_ATTRS + (u32)((s32)(s16)slot * 60), data);
}

// N64 0x80147EF0: unpacks a wrestler's move set for `slot` from the packed data at `data` into the
// slot's move animations (0x80086210), record indices (0x80096370), 32-byte move records (0x8009FDC0)
// and follow-up indices (0x8009C530), then sets the attribute record's has-move bits.
// No Mercy: moveset_unpack (0x8013CBAC). Laid out as VPW2's (32-byte records, flags at +28, files read into
// heap buffers), not No Mercy's:
// - Records 32 bytes with the flags at +28 (No Mercy 36, +32), cleared as +0..+26 and +28..+31.
// - The records and the animation -> record index come from files 941 / 943 in heap buffers freed at the
//   end (No Mercy reads them in RAM).
// - Three move lists picked by attrs +48 bits 2 then 4 (No Mercy two by attrs +52 bit 2).
// - The entry's flag bits 1 / 2 set record +10 / +9.
// - A second fixed-move table and the moves 73-80 copy with attrs +48 bit 4.
// - The attrs' move bits go to +56 / +52 as words (No Mercy +60 as u16 / +56).
// Steps:
// - Clears the slot's 548 moves.
// - Reads the move records (file 941) and the animation -> record index (file 943) into heap buffers.
// - Each move-list entry's animation from the packed bits (list 0x8003CB94 / 98 / 9C by attrs +48 bits
//   2 / 4; widths 0x8003CBA0, id lists 0x8003DA70), the entry's three flag bits for record +10 / +9
//   (bit set: a 0 there becomes 3, another value is kept; bit clear: 0) and +28 bit 0x8000.
// - The fixed moves (0x8014EFA0), and with attrs +48 bit 4 more fixed moves (0x8014EFF4).
// - Moves that follow others (0x8014F018).
// - With attrs +48 bit 4 moves 73-80 all take move 73's.
// - For moves with record flags 0x1E00 a follow-up at 292 + n (at most 256).
// - The attrs' move bits (+56 from 0x8014F108, +52 from 0x8014F190 and moves 235 / 265 / 266).
// - Frees the two buffers.
void moveset_unpack(s32 slot, u32 data, u32 attrs) {
    const u32 slot_index = (u32)(s32)(s16)slot;                     // the asm indexes by (s16)slot (sll/sra 16)
    const u32 anims = A_MOVE_ANIMS + 1096u * slot_index;            // s16 animation per move
    // s16 record index per move (No Mercy g_move_record_ids)
    const u32 record_ids = A_MOVE_RECORD_IDS + 1096u * slot_index;
    const u32 slot_records = A_MOVESETS + 17536u * slot_index;      // 32-byte move records (No Mercy g_movesets)
    const u32 followups = A_MOVE_FOLLOWUP + 548u * slot_index;      // u8 follow-up index per move
    for (s32 i = 0; i < 548; i++) {
        u32 move = slot_records + 32u * (u32)i;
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
    u32 records_info[4];  // file_read's info record (sp+16)
    u32 index_info[4];    // (sp+32)
    const u32 file_records = heap_alloc(0xD4E0);  // 54496 bytes: the 32-byte move records
    file_read(records_info, 941, file_records);
    const u32 record_index = heap_alloc(26162);   // s16 record index by animation
    file_read(index_info, 943, record_index);

    // No address of its own: the store / look-up / 32-byte copy the original repeats inline. The
    // animation and the record index are 16-bit values (sh, then sign-extended for the look-ups).
    auto assign = [&](s32 dest, s32 anim) {
        mem_w16(anims + 2u * (u32)dest, (u16)anim);
        s32 record_id = mem_s16(record_index + (u32)(2 * (s32)(s16)anim));
        mem_w16(record_ids + 2u * (u32)dest, (u16)record_id);
        u32 from = file_records + (u32)(32 * record_id);
        u32 to = slot_records + 32u * (u32)dest;
        for (u32 k = 0; k < 32; k += 4)
            mem_w32(to + k, mem_u32(from + k));
    };

    const u32 list_bits = mem_u32(attrs + offsetof(WrestlerAttrs, traits));  // read once for both tests
    u32 list_entry = mem_u32(0x8003CB94);       // move-list pointers (VPW2 A_MOVE_LISTS)
    if (list_bits & trait::StyleHybrid)
        list_entry = mem_u32(0x8003CB98);
    if (list_bits & trait::StyleShoot)
        list_entry = mem_u32(0x8003CB9C);
    bits_read(0, 0, 0);
    // {s16 move, s16 list[4]}: the packed value holds an index (width bits), a pick of list (2 bits)
    // and three flag bits.
    while (mem_s16(list_entry) != -1) {
        s16 width = 0;
        for (s32 k = 0; k < 4; k++) {
            s32 list_width = mem_s16(0x8003CBA0u + (u32)(2 * (s32)mem_s16(list_entry + 2 + 2u * (u32)k)));
            if (width < list_width)
                width = (s16)list_width;
        }
        unsigned long long packed = bits_read(data, (s16)(width + 5), 1);
        unsigned long long mask = 0;  // `width` ones, built a bit at a time
        for (s32 k = 0; k < width; k++)
            mask = (mask << 1) | 1;
        u32 pick = (u32)(packed >> (width & 63)) & 3;
        s32 list = mem_s16(list_entry + 2 + 2u * pick);
        u32 flags = (u32)(packed >> ((width + 2) & 63)) & 7;  // the entry's three flag bits
        s32 entry_index = (s16)((u32)packed & (u32)mask);     // low words, sign-extended from 16 bits
        s32 anim = mem_u16(mem_u32(0x8003DA70u + 4u * (u32)list) + (u32)(2 * entry_index));
        assign(mem_s16(list_entry), anim);
        u32 move = slot_records + (u32)(32 * (s32)mem_s16(list_entry));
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
    // The fixed moves: {s16 move, s16 list, s16 index}.
    for (u32 entry = 0x8014EFA0; mem_s16(entry) != -1; entry += 6)
        assign(mem_s16(entry), mem_u16(mem_u32(0x8003DA70u + (u32)(4 * (s32)mem_s16(entry + 2))) +
                                       (u32)(2 * (s32)mem_s16(entry + 4))));
    // More fixed moves with attrs +48 bit 4 (attrs +48 re-read).
    if (mem_u32(attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) {
        for (u32 entry = 0x8014EFF4; mem_s16(entry) != -1; entry += 6)
            assign(mem_s16(entry), mem_u16(mem_u32(0x8003DA70u + (u32)(4 * (s32)mem_s16(entry + 2))) +
                                           (u32)(2 * (s32)mem_s16(entry + 4))));
    }
    // Moves that follow others: {s16 from, s16 to, u16 step}; to > 0: one move; else max(1, -to) moves
    // after `from`, each `step` on (the asm tests after the body, so to == 0 still assigns one).
    for (u32 entry = 0x8014F018; mem_s16(entry) != -1; entry += 6) {
        s32 to = mem_s16(entry + 2);
        if (to > 0) {
            assign(to, (s32)mem_u16(anims + (u32)(2 * (s32)mem_s16(entry))) + (s32)mem_u16(entry + 4));
        } else {
            s32 i = to;
            s32 move = mem_s16(entry);
            u32 anim = mem_u16(anims + (u32)(2 * move));
            do {
                move++;
                anim += mem_u16(entry + 4);  // a 32-bit register between moves; only its low 16 bits are used
                assign(move, (s32)anim);
            } while (++i < 0);
        }
    }
    if (mem_u32(attrs + offsetof(WrestlerAttrs, traits)) & trait::StyleShoot) {
        // moves 73-80 all take move 73's animation and record (read once)
        s32 anim = mem_s16(anims + 2u * 73);
        s32 record_id = mem_s16(record_index + (u32)(2 * anim));
        for (s32 i = 73; i < 81; i++) {
            mem_w16(anims + 2u * (u32)i, (u16)anim);
            mem_w16(record_ids + 2u * (u32)i, (u16)record_id);
            u32 from = file_records + (u32)(32 * record_id);
            u32 to = slot_records + 32u * (u32)i;
            for (u32 k = 0; k < 32; k += 4)
                mem_w32(to + k, mem_u32(from + k));
        }
    }
    s32 n = 0;
    for (s32 i = 0; i < 292; i++) {
        if (!(mem_u32(slot_records + 32u * (u32)i + 28) & 0x1E00))
            continue;
        mem_w8(followups + (u32)i, (u8)n);
        assign(292 + n, (s32)mem_u16(anims + 2u * (u32)i) + 1);
        n++;
        if (n >= 256)
            break;
    }
    // {s16 move, pad, u32 bits}: a move that has an animation sets the bits
    for (u32 entry = 0x8014F108; mem_s16(entry) != -1; entry += 8)
        if (mem_s16(anims + (u32)(2 * (s32)mem_s16(entry))) != 0)
            mem_w32(attrs + offsetof(WrestlerAttrs, has_move_b), mem_u32(attrs + offsetof(WrestlerAttrs, has_move_b)) | mem_u32(entry + 4));
    for (u32 entry = 0x8014F190; mem_s16(entry) != -1; entry += 8)
        if (mem_s16(anims + (u32)(2 * (s32)mem_s16(entry))) != 0)
            mem_w32(attrs + offsetof(WrestlerAttrs, has_move_a), mem_u32(attrs + offsetof(WrestlerAttrs, has_move_a)) | mem_u32(entry + 4));
    if (mem_u32(slot_records + 32u * 235 + 28) & 8)
        mem_w32(attrs + offsetof(WrestlerAttrs, has_move_a), mem_u32(attrs + offsetof(WrestlerAttrs, has_move_a)) | 1);
    if (mem_u32(slot_records + 32u * 265 + 28) & 0x20)
        mem_w32(attrs + offsetof(WrestlerAttrs, has_move_a), mem_u32(attrs + offsetof(WrestlerAttrs, has_move_a)) | 4);
    if (mem_u32(slot_records + 32u * 266 + 28) & 0x20)
        mem_w32(attrs + offsetof(WrestlerAttrs, has_move_a), mem_u32(attrs + offsetof(WrestlerAttrs, has_move_a)) | 8);
    heap_free(record_index);    // heap free
    heap_free(file_records);
}

// Host helper, no N64 address: reads a 4x4 f32 matrix the game keeps in RDRAM into a host copy (the original's
// matrix routines work on it in place).
static void model_mtx_load(f32 *m, u32 addr) {
    for (u32 k = 0; k < 16; k++)
        m[k] = mem_f32(addr + 4 * k);
}

// Host helper, no N64 address: writes a host matrix back into RDRAM at `addr`.
static void model_mtx_store(u32 addr, const f32 *m) {
    for (u32 k = 0; k < 16; k++)
        mem_wf32(addr + 4 * k, m[k]);
}

// N64 0x80002568: walks a render node tree (220-byte nodes in RDRAM: +0 parent, +4 first child, +8 next sibling,
// +28 local matrix, +92 world matrix): a node without a parent copies its local matrix to its world one (bcopy),
// the others get local x the parent's world; recurses into children, loops over siblings.
// No Mercy: node_tree_update (0x80002268). No difference found (the nodes are RDRAM addresses here).
void node_tree_update(u32 node) {
    for (; node != 0; node = mem_u32(node + 8)) {
        u32 parent = mem_u32(node + 0);
        if (parent == 0) {
            mem_copy(node + 28, node + 92, 64);  // bcopy(local, world, 64)
        } else {
            // mtx_mul(local, parent's world, world): the RDRAM matrices through host copies.
            f32 local[16], parent_world[16], world[16];
            model_mtx_load(local, node + 28);
            model_mtx_load(parent_world, parent + 92);
            mtx_mul(local, parent_world, world);
            model_mtx_store(node + 92, world);
        }
        u32 child = mem_u32(node + 4);
        if (child != 0)
            node_tree_update(child);
    }
}

// N64 0x80004494: |x|, the sign tested as a double.
// No Mercy: absf_b (0x8000567C). No difference found.
f32 absf_b(f32 x) {
    if ((f64)x < 0.0)
        x = -x;
    return x;
}

// N64 0x80005228: unpacks the 60-byte attribute record at `rec` from the packed bit stream at `data` (bits_read,
// MSB first, restarted by bits_read(0, 0, 0)): 27 bytes (+0..+26), two 9-bit halfwords (+28, +32) with bytes
// between, six more bytes (+34..+39), four 12-bit halfwords (+40..+46), a 32-bit word (+48) and two 1-bit words
// (+52, +56).
// No Mercy: wrestler_data_unpack (0x800063BC). Byte +9 is 4 bits (No Mercy 6); no four 3-bit bytes at +48..+51;
// the 32-bit word is at +48 (No Mercy +52), the 1-bit fields are words at +52 and +56 (No Mercy a word at +56 and
// a halfword at +60), and there is no 4-bit byte at +62.
void wrestler_data_unpack(u32 rec, u32 data) {
    static const struct { u8 off, bits; } kBytes[] = {
        {0, 3},  {1, 4},  {2, 3},  {3, 4},  {4, 4},  {5, 3},  {6, 3},  {7, 3},  {8, 5},
        {9, 4},  {10, 4}, {11, 4}, {12, 4}, {13, 4}, {14, 4}, {15, 4}, {16, 4}, {17, 4}, {18, 4}, {19, 4},
        {20, 3}, {21, 5}, {22, 3}, {23, 3}, {24, 4}, {25, 3}, {26, 3},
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
    mem_w32(rec + 56, (u32)bits_read(data, 1, 1));
}

// N64 0x80010540: the joints' rotation matrix from three Euler angles in degrees (row vectors): row 0 (cz cy,
// sz cx + cz sy sx, sz sx - cz sy cx), row 1 (-sz cy, cz cx - sz sy sx, cz sx + sz sy cx), row 2 (sy, -cy sx,
// cy cx), no translation.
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

// N64 0x800106B4: sets a matrix's translation (elements 12-14).
// No Mercy: mtx_set_translation (0x80010FC4). No difference found.
void mtx_set_translation(f32 *m, f32 x, f32 y, f32 z) {
    m[12] = x;
    m[13] = y;
    m[14] = z;
}

// N64 0x800106C4: a turn of `deg` degrees about y (m[0] = m[10] = cos, m[8] = sin, m[2] = -sin, row vectors).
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

// N64 0x80011488: poses wrestler `slot`'s model for `frame` of `anim`. `pos` is followed in memory by the facing
// (s32, 1/4096 turns, read at pos + 0xC); `lean` is the N64 address of the head-look lean (f32 x, y) or 0.
// No Mercy: model_animate (0x80012130). Much simpler here: no tilts (the body matrix is the yaw alone, no
// mtx_rotate_xyz_b), no cage-shake height offset on the translation y, the lean is an RDRAM address, the frame
// count is read inline from the table at 0x8005B420, and joints 1-19 get their world points (No Mercy 1-22 minus
// 20 / 21). The streams, model blocks and render nodes all live in RDRAM here.
// - On a new animation: the stream's frame (+6) becomes -1, the hand shape is cleared (anim_hand_pose_set(slot, 0))
//   and frame is taken as 0.
// - At frame 0 when the stream's frame is not 0: same_anim (+1) = anim == the stream's anim, the stream is
//   reopened (anim_stream_open), the ropes let go (ropes_release_all), the stream's anim (+4) = anim; unless this is the
//   slot's first animation (+0), joint 1's world point is kept and the anchor is set.
// - When the frame is new and under the animation's frame count: decodes it (model_decode_frame on even frames and
//   the last, model_decode_frame_interp on odd ones; anim_stream_advance at count - 2), blends frames 0-4 of a new
//   animation with mode bit 2 (model_blend_prev), writes the lean into joint 5 (x + 180, y, z = 180), builds the
//   skin (model_build_skin).
// - With mode bit 1 and the anchor: the body matrix under the old translation goes into node 1's parent's world,
//   node 1's world follows, and pos moves so that joint 1's world point stays (x and z; y too with bit 8).
// - The block's translation (-pos.x, pos.y, pos.z), the body matrix (stream scale x (yaw + translation)) into
//   node 0's local, node_tree_update, the block's yaw (+0x78), then per joint 1-19 its yaw (rot.y + the body's)
//   and its two world points (x mirrored).
// - The frame's events (anim_frame_events, frame + 1) when it was posed; the stream's first flag is cleared.
void model_animate(s32 slot, s32 anim, s32 frame, Vec3 *pos, s32 lean, s8 mode) {
    // The facing word right after the position (Wrestler.facing follows Wrestler.pos; replay passes a
    // {Vec3, s32} stack pair).
    s32 facing;
    std::memcpy(&facing, (const u8 *)pos + 12, 4);
    const s16 sl = (s16)slot;
    s16 cur_frame = (s16)frame;   // sp+126
    s32 anchor = 0;               // s7
    s16 posed = 0;                // sp+134
    f32 saved_root_x = 0.0f, saved_root_y = 0.0f, saved_root_z = 0.0f;  // sp+96..104
    // The yaw in degrees: -((facing + 2048) * 360 / 4096), the add in f32, the scale in f64.
    f32 yaw = (f32)-((f64)((f32)facing + 2048.0f) * 0.087890625);  // 0x8004AC98

    const u32 stream = 0x8005B120 + 192u * (u32)(s32)sl;   // AnimStream[4] (No Mercy g_anim_streams)
    const u32 block = A_MODELS + 2480u * (u32)(s32)sl;     // the slot's model block
    const u32 nodes = A_MODEL_NODES + 5500u * (u32)(s32)sl; // the slot's render nodes (220 bytes each)
    const u32 scale = stream + 0x18;                        // the stream's scale matrix (0x8005B138)

    if ((s16)anim != mem_s16(stream + 4)) {
        mem_w16(stream + 6, 0xFFFF);  // frame = -1
        anim_hand_pose_set(sl, 0);         // hand shape 0 (No Mercy anim_hand_pose_set)
        cur_frame = 0;
    }
    if (cur_frame == 0 && mem_s16(stream + 6) != 0) {
        mem_w8(stream + 1, (u8)((s16)anim == mem_s16(stream + 4)));  // same_anim
        anim_stream_open(sl, (s16)anim);  // opens the keyframe stream (No Mercy anim_stream_open)
        ropes_release_all(sl);             // lets go of the ropes (No Mercy ropes_release_all)
        u8 first = mem_u8(stream + 0);
        mem_w16(stream + 4, (u16)anim);
        if (first == 0) {
            // joint 1's pt_a world point (block + 124 + 84)
            saved_root_x = mem_f32(block + 124 + 84);
            saved_root_y = mem_f32(block + 124 + 88);
            saved_root_z = mem_f32(block + 124 + 92);
            anchor = 1;
        }
    }
    if (cur_frame != mem_s16(stream + 6)) {
        // The frame count: per animation a 4-byte entry, the s16 count at +2, the first animation 5641
        // (-22562 = 2 - 4 x 5641).
        const u32 count_at = mem_u32(0x8005B420) + (u32)((s32)(s16)anim * 4) - 22562u;
        mem_w16(stream + 6, (u16)cur_frame);
        s32 count = mem_s16(count_at);
        if (cur_frame < count) {
            if ((cur_frame & 1) && cur_frame != (s16)count - 1) {
                model_decode_frame_interp(sl, 0);
            } else {
                model_decode_frame(sl);
                if (cur_frame == mem_s16(mem_u32(0x8005B420) + (u32)((s32)(s16)anim * 4) - 22562u) - 2)
                    anim_stream_advance(sl);  // No Mercy anim_stream_advance
            }
            if ((mode & 2) && mem_u8(stream + 0) == 0 && cur_frame < 5 && mem_u8(stream + 1) == 0)
                model_blend_prev(sl, cur_frame, (s8)mode);  // blends from the previous pose (No Mercy model_blend_prev)
            if (lean != 0) {
                // joint 5's rot: x = lean x + 180, z = 180, y = lean y
                const u32 head = block + 124u * 5;
                mem_wf32(head + 0, (f32)((f64)mem_f32((u32)lean) + 180.0));  // 0x8004ACA0
                mem_wf32(head + 8, 180.0f);
                mem_wf32(head + 4, mem_f32((u32)lean + 4));
            }
            model_build_skin(sl);
            posed = 1;
        }
    }
    if ((mode & 1) && anchor != 0) {
        // Joint 1's place under the previous translation and the new pose: the body matrix goes straight into
        // node 1's parent's world matrix and node 1's world follows.
        const u32 node1 = nodes + 220;
        const u32 joint1 = block + 124;
        f32 body[16], scale_m[16], out[16];
        mtx_rotate_y(body, yaw);
        mtx_set_translation(body, mem_f32(block + 0xC), mem_f32(block + 0x10), mem_f32(block + 0x14));
        model_mtx_load(scale_m, scale);
        mtx_mul(scale_m, body, out);
        model_mtx_store(mem_u32(node1 + 0) + 92, out);
        f32 local[16], parent_world[16];
        model_mtx_load(local, node1 + 28);
        model_mtx_load(parent_world, mem_u32(node1 + 0) + 92);
        mtx_mul(local, parent_world, out);
        model_mtx_store(node1 + 92, out);
        f32 wx, wy, wz;
        mtx_mul_point(node1 + 92, mem_f32(joint1 + 72), mem_f32(joint1 + 76), mem_f32(joint1 + 80), &wx, &wy, &wz);
        mem_wf32(joint1 + 84, wx);
        mem_wf32(joint1 + 88, wy);
        mem_wf32(joint1 + 92, wz);
        f32 new_x = -mem_f32(joint1 + 84);
        mem_wf32(joint1 + 84, new_x);
        f32 shift = saved_root_x - new_x;
        pos->x = pos->x + shift;
        shift = saved_root_z - mem_f32(joint1 + 92);
        pos->z = pos->z + shift;
        if (mode & 8) {
            shift = saved_root_y - mem_f32(joint1 + 88);
            pos->y = pos->y + shift;
        }
    }
    mem_wf32(block + 0xC, -pos->x);
    mem_wf32(block + 0x10, pos->y);
    mem_wf32(block + 0x14, pos->z);
    {
        f32 body[16], scale_m[16], out[16];
        mtx_rotate_y(body, yaw);
        mtx_set_translation(body, mem_f32(block + 0xC), mem_f32(block + 0x10), mem_f32(block + 0x14));
        model_mtx_load(scale_m, scale);
        mtx_mul(scale_m, body, out);
        model_mtx_store(nodes + 28, out);  // node 0's local matrix (0x8008847C)
    }
    node_tree_update(nodes);
    mem_wf32(block + 0x78, yaw);
    for (u32 j = 1; j < 20; j++) {
        const u32 joint = block + 124u * j;
        const u32 world = nodes + 220u * j + 92;  // the joint's node's world matrix
        mem_wf32(joint + 120, mem_f32(joint + 4) + yaw);  // the joint's yaw = rot.y + the body's
        f32 x, y, z;
        mtx_mul_point(world, mem_f32(joint + 72), mem_f32(joint + 76), mem_f32(joint + 80), &x, &y, &z);
        mem_wf32(joint + 84, x);
        mem_wf32(joint + 88, y);
        mem_wf32(joint + 92, z);
        mem_wf32(joint + 84, -mem_f32(joint + 84));
        mtx_mul_point(world, mem_f32(joint + 96), mem_f32(joint + 100), mem_f32(joint + 104), &x, &y, &z);
        mem_wf32(joint + 108, x);
        mem_wf32(joint + 112, y);
        mem_wf32(joint + 116, z);
        mem_wf32(joint + 108, -mem_f32(joint + 108));
    }
    if (posed != 0)
        anim_frame_events(sl, (s16)(cur_frame + 1));
    if (mem_u8(stream + 0) != 0)
        mem_w8(stream + 0, 0);
}

// N64 0x800122A8: walks joints 1-19 in the order at 0x800413F8 (parents first) and builds each one's skin
// matrix: a joint with a parent (0x8004140C) gets its position from the parent's joint matrix at the bind-pose
// offset (s8 x / y pairs at 0x800413D0); its matrix is mtx_rotate_joint(rot) with pos as translation; the render
// node's local matrix is the part's fit times that: a translation by -bind for joints with -1 in 0x80041440, else
// the build's scale (0x80041454 / 64 / 74 by the build byte 0x8005B468[slot]) and offsets (x from the row
// 0x800414C4[fit] by build, y 0x800414A4, z 0x800414B4, minus the bind x / y). rot and pos are then kept as
// prev_rot (+24) / prev_pos (+36).
// No Mercy: model_build_skin (0x80012BE0). Same steps; the build tables hold 4 builds (No Mercy 5), and the joint
// records and nodes are RDRAM here.
void model_build_skin(s32 slot) {
    const s16 sl = (s16)slot;
    f32 joint_mtx[20][16];  // sp+32, one per joint number
    f32 fit[16];            // sp+1312
    const u32 nodes = A_MODEL_NODES + 5500u * (u32)(s32)sl;
    const u32 block = A_MODELS + 2480u * (u32)(s32)sl;
    for (u32 k = 1; k < 20; k++) {
        s32 j = mem_s8(0x800413F8 + k);                     // joint order (No Mercy g_joint_order)
        const u32 node = nodes + 220u * (u32)j;
        const u32 joint = block + 124u * (u32)j;
        s32 parent = mem_s8(0x8004140C + (u32)j);            // joint parent (No Mercy 0x80047F0C)
        if (parent != 0) {
            // bind-pose offsets (No Mercy 0x80047ED0)
            s32 bind_x = mem_s8(0x800413D0 + 2u * (u32)j);
            s32 parent_bind_x = mem_s8(0x800413D0 + 2u * (u32)parent);
            s32 bind_y = mem_s8(0x800413D1 + 2u * (u32)j);
            s32 parent_bind_y = mem_s8(0x800413D1 + 2u * (u32)parent);
            if ((u32)parent >= 20)
                WM_UNDECOMPILED("model_build_skin: joint parent out of range");  // the original does not check
            f32 px, py, pz;
            mtx_mul_point(joint_mtx[parent], (f32)(bind_x - parent_bind_x), (f32)(bind_y - parent_bind_y), 0.0f,
                          &px, &py, &pz);
            mem_wf32(joint + 12, px);
            mem_wf32(joint + 16, py);
            mem_wf32(joint + 20, pz);
        }
        if ((u32)j >= 20)
            WM_UNDECOMPILED("model_build_skin: joint number out of range");  // the original does not check
        mtx_rotate_joint(joint_mtx[j], mem_f32(joint + 0), mem_f32(joint + 4), mem_f32(joint + 8));
        mtx_set_translation(joint_mtx[j], mem_f32(joint + 12), mem_f32(joint + 16), mem_f32(joint + 20));
        s32 fit_row = mem_s8(0x80041440 + (u32)j);           // part fit row (No Mercy 0x80047F40)
        if (fit_row == -1) {
            s32 bind_x = mem_s8(0x800413D0 + 2u * (u32)j);
            s32 bind_y = mem_s8(0x800413D1 + 2u * (u32)j);
            mtx_translate(fit, (f32)-bind_x, (f32)-bind_y, 0.0f);  // the stack matrix: host form
        } else {
            u32 build4 = 4u * (u32)(s32)mem_s8(0x8005B468 + (u32)(s32)sl);  // build byte (No Mercy A_BUILD)
            // build scales x / y / z (No Mercy 0x80047F54 / 68 / 7C)
            mtx_scale(fit, mem_f32(0x80041454 + build4), mem_f32(0x80041464 + build4), mem_f32(0x80041474 + build4));
            s32 row4 = 4 * (s32)mem_s8(0x80041440 + (u32)j);
            s32 bind_y = mem_s8(0x800413D1 + 2u * (u32)j);
            f32 offset_y = mem_f32(0x800414A4 + build4) - (f32)bind_y;               // y offset by build
            u32 row = mem_u32(0x800414C4 + (u32)row4);                               // x offsets row by fit
            s32 bind_x = mem_s8(0x800413D0 + 2u * (u32)j);
            f32 offset_x = mem_f32(build4 + row) - (f32)bind_x;
            mtx_set_translation(fit, offset_x, offset_y, mem_f32(0x800414B4 + build4));  // z offset by build
        }
        f32 local[16];
        mtx_mul(fit, joint_mtx[j], local);
        model_mtx_store(node + 28, local);
        f32 pos_x = mem_f32(joint + 12), pos_y = mem_f32(joint + 16), pos_z = mem_f32(joint + 20);
        f32 rot_x = mem_f32(joint + 0), rot_y = mem_f32(joint + 4), rot_z = mem_f32(joint + 8);
        mem_wf32(joint + 36, pos_x);  // prev_pos
        mem_wf32(joint + 40, pos_y);
        mem_wf32(joint + 44, pos_z);
        mem_wf32(joint + 24, rot_x);  // prev_rot
        mem_wf32(joint + 28, rot_y);
        mem_wf32(joint + 32, rot_z);
    }
}

// N64 0x800132CC: decodes one joint of a keyframe at `src` (RDRAM): a big-endian word with three 10-bit angles
// (bits 0-9 x, 10-19 y, 20-29 z, each x 0.3515625 degrees); bit 31 adds a position: bit 30 clear a word of
// sign-magnitude units (x bits 0-10, y 11-21, z 22-31) that also becomes the last absolute position (0x8005B110),
// bit 30 set three sign-magnitude bytes x 0.5 added to that last absolute position. Returns the next source byte.
// No Mercy: anim_decode_joint (0x800135D0). No difference found (src is an RDRAM address here).
u32 anim_decode_joint(u32 src, Vec3 *rot, Vec3 *pos) {
    const u32 last_abs = 0x8005B110;  // Vec3: the last absolute joint position (No Mercy A_LAST_ABS_POS)
    u32 rot_word = (u32)mem_u8(src) << 24 | (u32)mem_u8(src + 1) << 16 | (u32)mem_u8(src + 2) << 8 | mem_u8(src + 3);
    src += 4;
    u32 has_pos = rot_word & 0x80000000u;
    u32 is_delta = rot_word & 0x40000000u;
    rot->x = (f32)((f64)(f32)(s32)(rot_word & 0x3FF) * 0.3515625);          // 0x8004ACE8
    rot->y = (f32)((f64)(f32)(s32)((rot_word >> 10) & 0x3FF) * 0.3515625);
    rot->z = (f32)((f64)(f32)(s32)((rot_word >> 20) & 0x3FF) * 0.3515625);
    if (!has_pos)
        return src;
    if (is_delta) {
        u32 bx = mem_u8(src), by = mem_u8(src + 1), bz = mem_u8(src + 2);
        src += 3;
        s32 x = (s32)(bx & 0x7F), y = (s32)(by & 0x7F), z = (s32)(bz & 0x7F);
        if (bx & 0x80)
            x = -x;
        if (by & 0x80)
            y = -y;
        if (bz & 0x80)
            z = -z;
        pos->x = (f32)x;
        pos->y = (f32)y;
        pos->z = (f32)z;
        pos->x = (f32)((f64)pos->x * 0.5);  // 0x8004ACF0
        pos->z = (f32)((f64)pos->z * 0.5);
        pos->y = (f32)((f64)pos->y * 0.5);
        pos->x = pos->x + mem_f32(last_abs);
        pos->y = pos->y + mem_f32(last_abs + 4);
        pos->z = pos->z + mem_f32(last_abs + 8);
        return src;
    }
    u32 pos_word = (u32)mem_u8(src) << 24 | (u32)mem_u8(src + 1) << 16 | (u32)mem_u8(src + 2) << 8 | mem_u8(src + 3);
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
    mem_wf32(last_abs, pos->x);
    mem_wf32(last_abs + 4, pos->y);
    mem_wf32(last_abs + 8, pos->z);
    return src;
}

// Host helper, no N64 address (inline twice in the original; No Mercy's file keeps it static): which side of the
// ring a point (x, z) is on, by the diagonals: 1 when z <= x and -z <= x, 2 when z <= x only, 0 when -z <= x
// only, else 3.
static s32 side_of_point(f32 x, f32 z) {
    if (z <= x)
        return (-z <= x) ? 1 : 2;
    return (-z <= x) ? 0 : 3;
}

// N64 0x8001355C: fires the animation's (frame, event) byte pairs (the animation's 36-byte record in file 1077 at
// 0x8005B424, bytes 20-35, eight pairs) whose frame equals `frame`:
// - 1-169: sfx_play_slot(slot, 0x100 + code) while animation sounds are on (A_ANIM_SOUND_ON).
// - 170-189: the hand shape code - 170 (anim_hand_pose_set).
// - 190-199: nothing.
// - 200-219: a rope push: kind from 0x80041420[code - 200] (10 is dropped when the block's translation y is 0);
//   the side from joint 1's world x / z by diagonal halves, moved, when it is not on the axis the body faces along
//   (quarter turns from the block's yaw), to that axis's side by the sign of joint 1's z or x (kind 9 takes that
//   quarter + 3); ring_rope_push(kind, side % 4, the x or z along it).
// - 220-255: the ropes: 240+ release the limb in 0x80041420[code - 220]; 220 / 230 release limbs 1-3 / 5-7;
//   221-229 (k = code - 220) limb (k - 1) / 3 + 1 (hands) takes rope 2 - (k - 1) % 3, 231-239 limb
//   (k - 11) / 3 + 5 (feet) rope 2 - (k - 11) % 3, on the side of its joint's world point
//   (joint 0x80041438[limb]), recorded in A_LIMB_ROPE / A_LIMB_ROPE_SIDE.
// No Mercy: anim_frame_events (0x80013860). Here 170-189 are all hand shapes (No Mercy 170-175 specials, 176-195
// hand shapes), the record is file 1077's (first animation 5641), and the rope push has no kind 6 tests (No Mercy
// drops 6 when z >= 280 and makes it 12 when z >= 230). The sound goes through sfx_play_slot.
void anim_frame_events(s32 slot, s32 frame) {
    const s16 sl = (s16)slot;
    const s16 fr = (s16)frame;
    s32 anim = mem_s16(0x8005B124 + 192u * (u32)(s32)sl);  // the stream's anim
    // 0x8005B424: the animation records (No Mercy A_ANIM_RECORDS); 0xFFFCE6BC = -36 x 5641
    u32 event = mem_u32(0x8005B424) + (u32)(anim * 36) + 0xFFFCE6BCu + 20;
    if (event == 0)
        return;
    const u32 block = A_MODELS + 2480u * (u32)(s32)sl;
    for (u32 i = 0; i < 8; i++, event += 2) {
        u32 code = mem_u8(event + 1);
        if (code == 0)
            continue;
        if ((s32)mem_u8(event) != (s32)fr)
            continue;
        if (code < 170) {
            if (mem_s16(A_ANIM_SOUND_ON) == 0)
                continue;
            sfx_play_slot(sl, (s32)(code | 0x100));
            continue;
        }
        if (code < 190) {
            anim_hand_pose_set(sl, (s16)(code - 170));  // hand shape (No Mercy anim_hand_pose_set)
            continue;
        }
        if (code < 200)
            continue;
        s32 push = (s32)code - 200;
        if (push < 20) {
            s32 kind = mem_s8(0x80041420 + (u32)push);  // rope event table (No Mercy A_ROPE_KINDS)
            if (kind == 10) {
                if ((f64)mem_f32(block + 0x10) == 0.0)  // the block's translation y
                    kind = 0;
            }
            if ((s16)kind <= 0)
                continue;
            f32 wx = mem_f32(block + 124 + 84);  // joint 1's pt_a world x
            f32 wz = mem_f32(block + 124 + 92);  // and z
            s32 side = side_of_point(wx, wz);
            // ? trunc.w.d: out of s32 range (or NaN) the R4300 gives 0x7FFFFFFF; the host cast is undefined there.
            s32 quarter = (s32)(((f64)-mem_f32(block + 0x78) + 45.0) * 0.011111111111111112);  // 0x8004ACF8, AD00
            s32 facing_side = quarter + 2;
            if ((s16)kind == 9) {
                side = quarter + 3;
            } else if ((side & 1) != (facing_side & 1)) {
                if (side & 1)
                    side = (0.0f <= wz) ? 0 : 2;
                else
                    side = (0.0f <= wx) ? 1 : 3;
            }
            s32 side4 = (s32)(s16)side % 4;
            f32 along = (side4 & 1) ? wz : wx;
            ring_rope_push((s16)kind, (s16)side4, along);  // rope push (No Mercy ring_rope_push)
            continue;
        }
        s32 rope_code = (s16)(code - 220);
        if (rope_code >= 20) {
            rope_release(sl, mem_s8(0x80041420 + (u32)rope_code));
            continue;
        }
        if ((s16)(rope_code % 10) == 0) {
            if (rope_code < 10) {
                rope_release(sl, 1);
                rope_release(sl, 2);
                rope_release(sl, 3);
            } else {
                rope_release(sl, 5);
                rope_release(sl, 6);
                rope_release(sl, 7);
            }
            continue;
        }
        s32 limb, rope;
        if (rope_code < 10) {
            s32 k = rope_code - 1;
            rope = 2 - k % 3;
            limb = (s32)((f64)k * 0.3333333333333333) + 1;  // 0x8004AD08
        } else {
            s32 k = rope_code - 11;
            rope = 2 - k % 3;
            limb = (s32)((f64)k * 0.3333333333333333) + 5;  // 0x8004AD10
        }
        // the limb's joint (No Mercy A_LIMB_JOINTS) and its pt_a world point (A_MODEL_JOINTS_1BASED + 124 x joint)
        s32 limb_joint = mem_s8(0x80041438 + (u32)(s32)(s16)limb);
        u32 point = A_MODEL_JOINTS_1BASED + (u32)(limb_joint * 124) + 2480u * (u32)(s32)sl;
        s32 side = side_of_point(mem_f32(point), mem_f32(point + 8));
        rope_attach(sl, (s16)limb, (s16)side, (s16)rope);
        rope_release(sl, (s16)limb);
        mem_w8(A_LIMB_ROPE + 8u * (u32)(s32)sl + (u32)(s32)(s16)limb, (u8)rope);
        mem_w8(A_LIMB_ROPE_SIDE + 8u * (u32)(s32)sl + (u32)(s32)(s16)limb, (u8)side);
    }
}

// N64 0x80013AD4: lets go of the rope limb `limb` (1-7) of `slot` holds, if any (A_LIMB_ROPE[slot][limb] >= 0):
// rope_attach(slot, 0, side, rope) clears the holder entry and the limb's byte becomes -1.
// No Mercy: rope_release (0x80013E40). No difference found.
void rope_release(s32 slot, s32 limb) {
    const s32 sl = (s16)slot;
    const s32 lb = (s16)limb;
    u32 limb_rope = A_LIMB_ROPE + 8u * (u32)sl + (u32)lb;
    s32 rope = mem_s8(limb_rope);
    if (rope < 0)
        return;
    rope_attach((s16)sl, 0, (s16)mem_s8(A_LIMB_ROPE_SIDE + 8u * (u32)sl + (u32)lb), (s16)rope);
    mem_w8(limb_rope, 0xFF);
}

// N64 0x80015834: shows (visible == 1) or hides a wrestler's model through the draw byte of its render node 1
// (0x80088554 + 5500 x slot, the top bit set = hidden): shown only once the model has loaded (load step
// 0x80073A68[slot] negative); returns `visible`, or 0 when the model has not loaded yet.
// No Mercy: wrestler_model_visible (0x800159FC). Calls wrestler_nodes_mode_set with node 1's draw byte (top bit
// cleared to show, set to hide) where No Mercy's decomp draws through host_model_visible; returns a value.
s16 wrestler_model_visible(s32 slot, s32 visible) {
    s32 result = visible;
    const s32 sl = (s16)slot;
    if ((s16)visible == 1) {
        if (mem_s8(0x80073A68 + (u32)sl) >= 0)  // load step (No Mercy A_MODEL_LOAD_STEP): not loaded yet
            return 0;
        wrestler_nodes_mode_set(sl, (u8)(mem_u8(0x80088554 + 5500u * (u32)sl) & 0x7F));
    } else {
        wrestler_nodes_mode_set(sl, (u8)(mem_u8(0x80088554 + 5500u * (u32)sl) | 0x80));
    }
    return (s16)result;
}

// N64 0x8001E640: records who holds rope `rope` (0-2) on ring side `side` (0-3): the slot and its limb, as two
// halfwords at 0x8007D490 + 12 * side + 4 * rope (limb 0 = nobody). The rope's drawn shape follows the limb.
// No Mercy: rope_attach (0x8002240C). No difference found (the table is at 0x8007D490 here, No Mercy 0x800845F0).
void rope_attach(s32 slot, s32 limb, s32 side, s32 rope) {
    // side and rope are taken as s16 (sll 16 / sra); the offset is formed in 32 bits.
    const u32 holder = 0x8007D490u /* rope holders, s16 (slot, limb) per [side][rope]: No Mercy A_ROPE_LIMBS */
                       + (u32)((s32)(s16)rope * 4) + (u32)((s32)(s16)side * 12);
    mem_w16(holder, (u16)slot);
    mem_w16(holder + 2, (u16)limb);
}

// N64 0x80033500: the 4x4 identity, written word by word into a matrix in RDRAM.
// No Mercy: mtx_identity (0x80038820). No difference found (No Mercy's decomp takes a host f32 *; the declared form
// here is the RDRAM address).
void mtx_identity(u32 m) {
    for (u32 i = 0; i < 16; i++)
        mem_wf32(m + 4 * i, (i % 5 == 0) ? 1.0f : 0.0f);
}

// N64 0x800336E0: a scale matrix: x, y, z on the diagonal, 1 at [15], zero elsewhere.
// No Mercy: mtx_scale (0x80038A00). No difference found (the asm stores all 16 words itself; it does not call
// mtx_identity, which the No Mercy decomp's form does: the result is the same).
void mtx_scale(f32 *m, f32 x, f32 y, f32 z) {
    m[0] = x;
    m[1] = 0.0f;
    m[2] = 0.0f;
    m[3] = 0.0f;
    m[4] = 0.0f;
    m[5] = y;
    m[6] = 0.0f;
    m[7] = 0.0f;
    m[8] = 0.0f;
    m[9] = 0.0f;
    m[10] = z;
    m[11] = 0.0f;
    m[12] = 0.0f;
    m[13] = 0.0f;
    m[14] = 0.0f;
    m[15] = 1.0f;
}

// N64 0x800337A0: a translation matrix: the identity with (x, y, z) in row 3, written into a matrix in RDRAM.
// No Mercy: mtx_translate (0x80038AC0). No difference found (the declared form here is the RDRAM address; the
// asm stores all 16 words itself, in index order).
void mtx_translate(u32 m, f32 x, f32 y, f32 z) {
    for (u32 i = 0; i < 12; i++)
        mem_wf32(m + 4 * i, (i % 5 == 0) ? 1.0f : 0.0f);
    mem_wf32(m + 48, x);
    mem_wf32(m + 52, y);
    mem_wf32(m + 56, z);
    mem_wf32(m + 60, 1.0f);
}

// mtx_translate (0x800337A0) on a host matrix: the callers that build it on their stack (model_build_skin).
// static form of the function above; no N64 address of its own.
void mtx_translate(f32 *m, f32 x, f32 y, f32 z) {
    for (u32 i = 0; i < 12; i++)
        m[i] = (i % 5 == 0) ? 1.0f : 0.0f;
    m[12] = x;
    m[13] = y;
    m[14] = z;
    m[15] = 1.0f;
}

// N64 0x80033800: (x, y, z, 1) x m for a row-major matrix with the translation in row 3:
// ox = ((m0 x + m4 y) + m8 z) + m12, and likewise oy from column 1 and oz from column 2, all f32, each output
// stored before the next column is read.
// No Mercy: mtx_mul_point (0x80038B20). No difference found.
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

// mtx_mul_point (0x80033800) on a matrix in RDRAM (the scenery and object nodes keep theirs there): the same
// operations, reading the matrix words from the image in the asm's order. Not a separate original function (no N64
// tag). The outputs are host pointers (stack locals in the original).
void mtx_mul_point(u32 m, f32 x, f32 y, f32 z, f32 *ox, f32 *oy, f32 *oz) {
    f32 sum = mem_f32(m + 0) * x;
    f32 term_y = mem_f32(m + 16) * y;
    f32 term_z = mem_f32(m + 32) * z;
    sum = sum + term_y;
    sum = sum + term_z;
    *ox = sum + mem_f32(m + 48);
    sum = mem_f32(m + 4) * x;
    term_y = mem_f32(m + 20) * y;
    term_z = mem_f32(m + 36) * z;
    sum = sum + term_y;
    sum = sum + term_z;
    *oy = sum + mem_f32(m + 52);
    sum = mem_f32(m + 8) * x;
    term_y = mem_f32(m + 24) * y;
    term_z = mem_f32(m + 40) * z;
    sum = sum + term_y;
    sum = sum + term_z;
    *oz = sum + mem_f32(m + 56);
}

// N64 0x80002048: out = a * b for row-major 4 x 4 matrices (out[i][j] = a[i][0] * b[0][j] + ... + a[i][3] *
// b[3][j], added in k order), so with row vectors a is applied first.
// No Mercy: mtx_mul (0x80001E08). No difference found.
void mtx_mul(const f32 *a, const f32 *b, f32 *out) {
    for (s32 i = 0; i < 4; i++) {
        for (s32 j = 0; j < 4; j++) {
            // a[i][k] and b are re-read for every output, as the asm does (so an `out` that aliases `a` or `b`
            // behaves as in the original)
            f32 sum = a[4 * i] * b[j];
            f32 term1 = a[4 * i + 1] * b[4 + j];
            f32 term2 = a[4 * i + 2] * b[8 + j];
            f32 term3 = a[4 * i + 3] * b[12 + j];
            sum = sum + term1;
            sum = sum + term2;
            sum = sum + term3;
            out[4 * i + j] = sum;
        }
    }
}

// N64 0x80003DD4: looks up archive file `id` (1-10311).
// - out[0] / out[1]: its ROM start and end (the table words with bit 0 cleared, plus the archive's ROM base
//   0x144AA0).
// - out[2]: its unpacked size.
// - out[3]: its packed length (end - start) when bit 0 of the start word is set, else 0 (stored raw).
// No Mercy: file_lookup (0x80003BD0). The file count (10311, No Mercy 19458), the table pointers and the ROM
// base differ; the logic is the same.
void file_lookup(u32 *out, u16 id) {
    // Out of range (0, or 10312 up) the original spins on itself for good (0x80003DF0: j 0x80003DF0),
    // hanging the game; the hang is not reproduced.
    if (id == 0 || id >= 10312)
        WM_UNDECOMPILED("file_lookup: a file number out of range (the original hangs)");
    const u32 index = 4u * (u32)(u16)(id - 1);
    // 0x80057200: pointer to the archive's u32 file starts (bit 0: compressed; No Mercy A_FILE_STARTS)
    const u32 entry = mem_u32(0x80057200) + index;
    const u32 start = mem_u32(entry);
    out[0] = start;
    out[1] = mem_u32(entry + 4);
    out[0] = out[0] & ~1u;
    out[1] = out[1] & ~1u;
    out[0] = out[0] + 0x144AA0;  // ROM address of the archive's data (No Mercy A_ROM_FILES)
    out[1] = out[1] + 0x144AA0;
    // 0x80057204: pointer to the archive's u32 unpacked sizes (No Mercy A_FILE_SIZES)
    out[2] = mem_u32(mem_u32(0x80057204) + index);
    if (start & 1)
        out[3] = out[1] - out[0];
    else
        out[3] = 0;
}

// N64 0x80004FA8: reads n bits from a packed stream at `data`, top bit first, and returns them (64-bit).
// `go` 0 restarts the stream (byte index s16 at 0x80057414, bit index s16 at 0x80057416) and returns 0.
// No Mercy: bits_read (0x80006154). `n` and `go` are taken as s16 here (the asm cuts both to 16 bits; No
// Mercy uses the full words); the stream state is at 0x80057414 / 0x80057416.
unsigned long long bits_read(u32 data, s32 n, s32 go) {
    if ((s16)go == 0) {
        mem_w16(0x80057414, 0);
        mem_w16(0x80057416, 0);
        return 0;
    }
    unsigned long long out = 0;
    s32 count = (s16)n;  // bits still to read (t5, tested as s16)
    while ((s16)count > 0) {
        const u16 bit = mem_u16(0x80057416);  // bit index in the current byte
        const s32 left = 8 - (s32)bit;         // bits left in the current byte (t4)
        u16 new_bit;
        if ((s32)(s16)bit + (s32)(s16)count < 9) {
            // the rest fits in this byte
            const s32 take = (s16)count;
            out = out << (take & 63);
            const u8 byte = mem_u8(data + (u32)(s32)mem_s16(0x80057414));
            // srav: low 5 bits of the amount (0..8 while the bit index stays 0..7)
            const s32 value = (s32)byte >> (((s32)(s16)left - take) & 31);
            unsigned long long mask = 0;  // `take` ones, built a bit at a time
            for (s32 k = 0; (s16)k < take; k++)
                mask = (mask << 1) | 1;
            out |= (unsigned long long)(long long)value & mask;
            new_bit = (u16)(mem_u16(0x80057416) + (u32)count);
            count = 0;
        } else {
            // take the rest of this byte
            const s32 take = (s16)left;
            out = out << (take & 63);
            const u8 byte = mem_u8(data + (u32)(s32)mem_s16(0x80057414));
            unsigned long long mask = 0;
            for (s32 k = 0; (s16)k < take; k++)
                mask = (mask << 1) | 1;
            out |= (unsigned long long)byte & mask;
            count -= left;
            new_bit = (u16)(mem_u16(0x80057416) + (u32)left);
        }
        mem_w16(0x80057416, new_bit);
        const s32 bit_now = mem_s16(0x80057416);
        if (bit_now >= 8) {
            mem_w16(0x80057416, (u16)(bit_now - 8));
            mem_w16(0x80057414, (u16)(mem_u16(0x80057414) + 1));
        }
    }
    return out;
}

// N64 0x80012064: moves the slot's animation stream (0x8005B120 + 192 x slot) on a keyframe.
// - With bytes left: fills the stream's OSIoMesg for buf[cur_buf] (+0x88 + 24 x cur_buf: priority 0, reply
//   queue +0x58 + 24 x cur_buf, RAM buf[cur_buf], ROM rom_next, size min(98, bytes_left)) and starts the PI
//   DMA (osEPiStartDma on the cartridge handle at 0x8005B11C, retried until accepted); then when a fetch is
//   pending waits for it (osRecvMesg on the other buffer's queue), else marks one pending; flips cur_buf
//   and moves rom_next / bytes_left on.
// - With none left: waits for the pending fetch if any, flips cur_buf and clears dma_pending.
// So after a call buf[cur_buf] is the keyframe fetched the time before.
// No Mercy: anim_stream_fetch (0x80011340) and anim_stream_advance (0x80012B24) in one function:
// - the second argument is not read (No Mercy's is the DMA priority); the OSIoMesg priority is always 0;
// - with no bytes left it waits for a pending fetch and flips the buffer, as No Mercy's anim_stream_advance,
//   but flips cur_buf even when nothing is pending (No Mercy's leaves it);
// - the stream records are in RDRAM (0x8005B120, 192 bytes each).
void anim_stream_advance(s32 slot) {
    const u32 st = 0x8005B120 + 192u * (u32)(s32)(s16)slot;  // AnimStream (No Mercy g_anim_streams[slot])
    const s32 bytes_left = mem_s32(st + 0x14);
    if (bytes_left == 0) {
        u8 cur_buf = (u8)(mem_u8(st + 0x2) ^ 1);
        if (mem_u8(st + 0x3) != 0)  // dma_pending: wait for that fetch
            osRecvMesg(st + 0x58 + 24u * cur_buf, 0, 1);
        mem_w8(st + 0x2, cur_buf);
        mem_w8(st + 0x3, 0);
        return;
    }
    const s32 n = bytes_left < 98 ? bytes_left : 98;
    u8 cur_buf = mem_u8(st + 0x2);
    const u32 io = st + 0x88 + 24u * cur_buf;                 // OSIoMesg for this buffer
    mem_w32(io + 0x4, st + 0x58 + 24u * cur_buf);             // hdr.retQueue: this buffer's queue
    mem_w8(io + 0x2, 0);                                      // hdr.pri
    mem_w32(io + 0xC, mem_u32(st + 0x10));                    // devAddr: rom_next
    mem_w32(io + 0x10, (u32)n);                               // size
    mem_w32(io + 0x8, mem_u32(st + 0x8 + 4u * cur_buf));      // dramAddr: buf[cur_buf]
    while (osEPiStartDma(mem_u32(0x8005B11C), io, 0) != 0) {  // 0x8005B11C: the cartridge PI handle (read each try)
    }
    cur_buf ^= 1;
    if (mem_u8(st + 0x3) != 0)
        osRecvMesg(st + 0x58 + 24u * cur_buf, 0, 1);  // wait for the fetch before (the other buffer)
    else
        mem_w8(st + 0x3, 1);  // dma_pending
    const u32 rom_next = mem_u32(st + 0x10);
    const s32 left_now = mem_s32(st + 0x14);
    mem_w8(st + 0x2, cur_buf);
    mem_w32(st + 0x10, rom_next + (u32)n);
    mem_w32(st + 0x14, (u32)(left_now - n));
}

// N64 0x80012BF0: decodes the current keyframe (the stream's buf[cur_buf]) into the rot / pos of joints 1-19
// of the slot's model block (A_MODELS + 2480 x slot + 124 x j: rot at +0, pos at +12).
// No Mercy: model_decode_frame (0x80013234). No difference found (the joint records are in RDRAM here).
void model_decode_frame(s32 slot) {
    const s32 s = (s16)slot;
    const u32 st = 0x8005B120 + 192u * (u32)s;  // the animation stream
    u32 src = mem_u32(st + 0x8 + 4u * mem_u8(st + 0x2));  // buf[cur_buf]
    for (u32 j = 1; j < 20; j++) {
        const u32 rec = A_MODELS + 2480u * (u32)s + 124u * j;  // joint j's record (0x8009756C + ... for j = 1)
        // anim_decode_joint takes host Vec3s: copy the record's rot / pos through host temporaries (pos is
        // only written for a joint that carries one, so it is copied in first).
        Vec3 rot = {mem_f32(rec + 0), mem_f32(rec + 4), mem_f32(rec + 8)};
        Vec3 pos = {mem_f32(rec + 12), mem_f32(rec + 16), mem_f32(rec + 20)};
        src = anim_decode_joint(src, &rot, &pos);
        mem_wf32(rec + 0, rot.x);
        mem_wf32(rec + 4, rot.y);
        mem_wf32(rec + 8, rot.z);
        mem_wf32(rec + 12, pos.x);
        mem_wf32(rec + 16, pos.y);
        mem_wf32(rec + 20, pos.z);
    }
}

// Wraps an angle in degrees to (-180, 180]: down by 360 while above 180, up by 360 while at or below -180,
// in f64 with an f32 round each step. No N64 address of its own: model_decode_frame_interp has it inline five
// times (No Mercy calls angle_wrap_deg, 0x80011270, which does the same).
static f32 interp_wrap_deg(f32 x) {
    f64 d = (f64)x;
    if (0.0 <= d) {
        if (180.0 < d) {
            d = d - 360.0;
            for (;;) {
                x = (f32)d;
                d = (f64)x;
                if (!(180.0 < d))
                    break;
                d = d - 360.0;
            }
        }
    } else if (d <= -180.0) {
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

// N64 0x80012C94: an in-between frame: moves the stream on a keyframe, decodes it into a scratch pose and
// moves joints 1-19 (in the joint order) toward it by the weight 0x800414F0[phase % 3].
// - anim_stream_advance(slot), then joints 1-19 of buf[cur_buf] into the scratch pose.
// - For k = 1..19, j = joint order[k]: a parentless joint moves its pos by (target - pos) x weight.
// - Every joint: the rot differences (target - rot) wrapped to (-180, 180]; when |x| or |z| is over 120.0
//   both x and z get 180 added and are wrapped again; then rot += difference x weight.
// No Mercy: model_decode_frame_interp (0x800132D8). Calls anim_stream_advance (No Mercy's
// anim_stream_fetch and anim_stream_advance in one function) and has the angle wrap inline; the tables and model blocks
// are at this game's addresses. No other difference found.
void model_decode_frame_interp(s32 slot, s32 phase) {
    const s32 s = (s16)slot;
    // s4: phase % 3 (as s16, a truncating remainder by multiply: no divide trap); the weight is re-read
    // from the table at every use
    const s32 rem = (s16)((s32)(s16)phase % 3);
    const u32 weight_addr = 0x800414F0 + (u32)(rem * 4);  // f32[3]: the in-between step (No Mercy A_INTERP_WEIGHTS)
    anim_stream_advance(s);
    const u32 st = 0x8005B120 + 192u * (u32)s;
    u32 src = mem_u32(st + 0x8 + 4u * mem_u8(st + 0x2));  // buf[cur_buf]
    // The scratch pose (sp+256 rot, sp+16 pos, indexed by joint 1-19; entry 0 unused).
    // ? The original leaves the stack as it is: a joint whose keyframe carries no position keeps whatever the
    // stack held; the host starts from zeros.
    Vec3 target_rot[20] = {};
    Vec3 target_pos[20] = {};
    for (s32 j = 1; j < 20; j++)
        src = anim_decode_joint(src, &target_rot[j], &target_pos[j]);
    for (u32 k = 1; k < 20; k++) {
        const s32 j = mem_s8(0x800413F8 + k);  // s8[20]: joints in evaluation order (No Mercy A_JOINT_ORDER)
        if ((u32)j >= 20)
            WM_UNDECOMPILED("model_decode_frame_interp: joint order entry out of range (the original does not check)");
        const u32 rec = A_MODELS + 2480u * (u32)s + 124u * (u32)j;  // joint j's record: rot +0, pos +12
        if (mem_s8(0x8004140C + (u32)j) == 0) {  // s8[20]: parent joint (No Mercy A_JOINT_PARENT); 0 none
            f32 cur = mem_f32(rec + 12);
            f32 step = target_pos[j].x - cur;
            step = step * mem_f32(weight_addr);
            mem_wf32(rec + 12, cur + step);
            cur = mem_f32(rec + 16);
            step = target_pos[j].y - cur;
            step = step * mem_f32(weight_addr);
            mem_wf32(rec + 16, cur + step);
            cur = mem_f32(rec + 20);
            step = target_pos[j].z - cur;
            step = step * mem_f32(weight_addr);
            mem_wf32(rec + 20, cur + step);
        }
        target_rot[j].x = interp_wrap_deg(target_rot[j].x - mem_f32(rec + 0));
        target_rot[j].y = interp_wrap_deg(target_rot[j].y - mem_f32(rec + 4));
        target_rot[j].z = interp_wrap_deg(target_rot[j].z - mem_f32(rec + 8));
        if (120.0 < (f64)absf_b(target_rot[j].x) || 120.0 < (f64)absf_b(target_rot[j].z)) {
            target_rot[j].x = interp_wrap_deg(target_rot[j].x + 180.0f);
            target_rot[j].z = interp_wrap_deg(target_rot[j].z + 180.0f);
        }
        f32 step = target_rot[j].x * mem_f32(weight_addr);
        mem_wf32(rec + 0, mem_f32(rec + 0) + step);
        step = target_rot[j].y * mem_f32(weight_addr);
        mem_wf32(rec + 4, mem_f32(rec + 4) + step);
        step = target_rot[j].z * mem_f32(weight_addr);
        mem_wf32(rec + 8, mem_f32(rec + 8) + step);
    }
}

// N64 0x80011B88: opens slot's animation stream (0x8005B120 + 192 x slot) on animation `anim` at frame `frame`.
// - A different animation (anim != the stream's +4) first lets go of the slot's ropes (ropes_release_all).
// - file_lookup(anim); the stream starts at keyframe k = frame >> 1 (98 bytes each, after the 4-byte header):
//   rom_next (+0x10) = start + 4 + 98 k, bytes_left (+0x14) = size - (98 k + 4).
// - func_8002F480 (cache invalidate) on buf[cur_buf] for bytes_left bytes.
// - The OSIoMesg for buf[cur_buf] (+0x88 + 24 x cur_buf): reply queue +0x58 + 24 x cur_buf, priority 1, dramAddr
//   buf[cur_buf], devAddr rom_next, size min(98, bytes_left); osEPiStartDma on the cartridge handle (*0x8005B11C)
//   until accepted.
// - frame (+6) = -1, anim (+4) = anim, rom_next / bytes_left moved on; cur_buf flipped; with a fetch pending
//   (+3) waits for it (osRecvMesg on the flipped buffer's queue), else marks one pending; cur_buf stored.
// - anim_stream_advance(slot): the next keyframe.
// No Mercy: anim_load (0x80012994). The keyframe fetch (No Mercy anim_stream_fetch(slot, 1)) is inline, and its cache
// invalidate covers all bytes_left bytes (No Mercy: only the bytes fetched); the advance is this game's
// anim_stream_advance.
void anim_load(s32 slot, s32 anim, s32 frame) {
    const s16 sl = (s16)slot;
    const u32 st = 0x8005B120 + 192u * (u32)(s32)sl;  // AnimStream (No Mercy g_anim_streams[slot])
    u8 cur_buf = mem_u8(st + 0x2);
    if ((s16)anim != mem_s16(st + 0x4))
        ropes_release_all(sl);  // lets go of the ropes (No Mercy ropes_release_all)
    u32 info[4];
    file_lookup(info, (u16)anim);
    const s32 k = (s32)(s16)frame >> 1;
    const s32 off = 98 * k;
    mem_w32(st + 0x10, info[0] + 4 + (u32)off);           // rom_next
    const s32 left = (s32)(info[2] - (u32)(off + 4));
    mem_w32(st + 0x14, (u32)left);                        // bytes_left
    const u32 buf_at = st + 0x8 + 4u * cur_buf;           // &buf[cur_buf]
    func_8002F480(mem_u32(buf_at), left);                 // cache invalidate (host no-op)
    s32 n = 98;
    if (mem_s32(st + 0x14) < 98)
        n = mem_s32(st + 0x14);
    const u32 io = st + 0x88 + 24u * cur_buf;             // OSIoMesg for this buffer
    mem_w32(io + 0x4, st + 0x58 + 24u * cur_buf);         // hdr.retQueue: this buffer's queue
    mem_w8(io + 0x2, 1);                                  // hdr.pri
    mem_w32(io + 0xC, mem_u32(st + 0x10));                // devAddr: rom_next
    const u32 dram = mem_u32(buf_at);
    mem_w32(io + 0x10, (u32)n);                           // size
    mem_w32(io + 0x8, dram);                              // dramAddr: buf[cur_buf]
    while (osEPiStartDma(mem_u32(0x8005B11C), io, 0) != 0) {  // 0x8005B11C: the cartridge PI handle
    }
    const u32 rom_next = mem_u32(st + 0x10);
    const s32 left_now = mem_s32(st + 0x14);
    const u8 pending = mem_u8(st + 0x3);
    mem_w16(st + 0x6, 0xFFFF);                            // frame = -1
    mem_w16(st + 0x4, (u16)anim);                         // anim
    mem_w32(st + 0x10, rom_next + (u32)n);
    mem_w32(st + 0x14, (u32)(left_now - n));
    cur_buf ^= 1;
    if (pending != 0)
        osRecvMesg(st + 0x58 + 24u * cur_buf, 0, 1);      // waits for the fetch before (the other buffer)
    else
        mem_w8(st + 0x3, 1);                              // dma_pending
    mem_w8(st + 0x2, cur_buf);
    anim_stream_advance(sl);
}

// N64 0x80011E20: starts streaming animation `anim` on slot's stream (0x8005B120 + 192 x slot) from its first
// keyframe: as anim_load at frame 0 without the rope release and without setting the frame (+6).
// - file_lookup(anim): rom_next (+0x10) = start + 4, bytes_left (+0x14) = size - 4.
// - func_8002F480 (cache invalidate) on buf[cur_buf] for bytes_left bytes; the OSIoMesg for buf[cur_buf] (priority
//   1, size min(98, bytes_left)); osEPiStartDma until accepted.
// - anim (+4) = anim, rom_next / bytes_left moved on, cur_buf flipped, the pending fetch waited for (or marked).
// - anim_stream_advance(slot): the next keyframe.
// No Mercy: anim_stream_open (0x80012A8C). The first fetch (No Mercy anim_stream_fetch(slot, 1)) is inline, and its
// cache invalidate covers all bytes_left bytes (No Mercy: only the bytes fetched); the advance is this game's
// anim_stream_advance.
void anim_stream_open(s16 slot, s16 anim) {
    const u32 st = 0x8005B120 + 192u * (u32)(s32)slot;  // AnimStream (No Mercy g_anim_streams[slot])
    u8 cur_buf = mem_u8(st + 0x2);
    u32 info[4];
    file_lookup(info, (u16)anim);
    mem_w32(st + 0x10, info[0] + 4);                      // rom_next
    const s32 left = (s32)(info[2] - 4);
    mem_w32(st + 0x14, (u32)left);                        // bytes_left
    const u32 buf_at = st + 0x8 + 4u * cur_buf;           // &buf[cur_buf]
    func_8002F480(mem_u32(buf_at), left);                 // cache invalidate (host no-op)
    s32 n = 98;
    if (mem_s32(st + 0x14) < 98)
        n = mem_s32(st + 0x14);
    const u32 io = st + 0x88 + 24u * cur_buf;             // OSIoMesg for this buffer
    mem_w32(io + 0x4, st + 0x58 + 24u * cur_buf);         // hdr.retQueue
    mem_w8(io + 0x2, 1);                                  // hdr.pri
    mem_w32(io + 0xC, mem_u32(st + 0x10));                // devAddr: rom_next
    const u32 dram = mem_u32(buf_at);
    mem_w32(io + 0x10, (u32)n);                           // size
    mem_w32(io + 0x8, dram);                              // dramAddr: buf[cur_buf]
    while (osEPiStartDma(mem_u32(0x8005B11C), io, 0) != 0) {  // 0x8005B11C: the cartridge PI handle
    }
    const u32 rom_next = mem_u32(st + 0x10);
    const s32 left_now = mem_s32(st + 0x14);
    const u8 pending = mem_u8(st + 0x3);
    mem_w16(st + 0x4, (u16)anim);                         // anim
    mem_w32(st + 0x10, rom_next + (u32)n);
    mem_w32(st + 0x14, (u32)(left_now - n));
    cur_buf ^= 1;
    if (pending != 0)
        osRecvMesg(st + 0x58 + 24u * cur_buf, 0, 1);      // waits for the fetch before (the other buffer)
    else
        mem_w8(st + 0x3, 1);                              // dma_pending
    mem_w8(st + 0x2, cur_buf);
    anim_stream_advance(slot);
}

// Wraps an angle in degrees to (-180, 180]: down by 360 while above 180, up by 360 while at or below -180, in f64
// with an f32 round each step. No N64 address of its own: model_blend_prev has it inline five times (No Mercy calls
// angle_wrap_deg, 0x80011270). The same as wm_model.cpp's interp_wrap_deg; kept separate since the two are spliced
// into the file independently (merge them when integrating).
static f32 blend_wrap_deg(f32 x) {
    f64 d = (f64)x;
    if (0.0 <= d) {
        if (180.0 < d) {  // 0x8004ACA8
            d = d - 360.0;  // 0x8004ACB0
            for (;;) {
                x = (f32)d;
                d = (f64)x;
                if (!(180.0 < d))
                    break;
                d = d - 360.0;
            }
        }
    } else if (d <= -180.0) {  // 0x8004ACB8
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

// N64 0x80012624: the first frames of a new animation (0-4) lean the decoded pose toward the previous one by the
// frame's weight (f32 table 0x800414DC). Joint j's record is A_MODELS + 2480 x slot + 124 x j: +0 rot, +12 pos,
// +24 prev_rot, +36 prev_pos.
// - On frame 0, unless mode bit 4 is set: the previous pose is re-centred on joint 1 (x and z of prev_pos; y too
//   with mode bit 8), joint 1's own values read first.
// - Per joint 1-19: a joint with no parent (s8 table 0x8004140C == 0) moves its pos toward prev_pos by the weight;
//   prev_rot becomes the wrapped difference prev_rot - rot per axis; when both |x| and |z| of it exceed 110, x and
//   z turn by 180 (wrapped); rot moves by prev_rot x weight.
// No Mercy: model_blend_prev (0x80012F48). No difference found (the records are in RDRAM here; the angle wrap is
// inline).
void model_blend_prev(s16 slot, s16 frame, s8 mode) {
    const u32 block = A_MODELS + 2480u * (u32)(s32)slot;  // the slot's model block
    if (frame == 0 && !(mode & 4)) {
        const f32 root_x = mem_f32(block + 124 + 36);  // joint 1's prev_pos.x (0x80097590)
        const f32 root_z = mem_f32(block + 124 + 44);  // joint 1's prev_pos.z (0x80097598)
        for (u32 j = 1; j < 20; j++) {
            const u32 bone = block + 124u * j;
            mem_wf32(bone + 36, mem_f32(bone + 36) - root_x);
            mem_wf32(bone + 44, mem_f32(bone + 44) - root_z);
        }
        if (mode & 8) {
            const f32 root_y = mem_f32(block + 124 + 40);  // joint 1's prev_pos.y (0x80097594)
            for (u32 j = 1; j < 20; j++) {
                const u32 bone = block + 124u * j;
                mem_wf32(bone + 40, mem_f32(bone + 40) - root_y);
            }
        }
    }
    const u32 weight_at = 0x800414DC + (u32)((s32)frame * 4);  // f32[]: blend weight by frame (No Mercy A_BLEND_WEIGHTS)
    for (u32 j = 1; j < 20; j++) {
        const u32 bone = block + 124u * j;
        if (mem_s8(0x8004140C + j) == 0) {  // s8[20]: parent joint (No Mercy A_JOINT_PARENT); 0 = none
            f32 step = mem_f32(bone + 36) - mem_f32(bone + 12);
            step = step * mem_f32(weight_at);
            mem_wf32(bone + 12, mem_f32(bone + 12) + step);
            step = mem_f32(bone + 40) - mem_f32(bone + 16);
            step = step * mem_f32(weight_at);
            mem_wf32(bone + 16, mem_f32(bone + 16) + step);
            step = mem_f32(bone + 44) - mem_f32(bone + 20);
            step = step * mem_f32(weight_at);
            mem_wf32(bone + 20, mem_f32(bone + 20) + step);
        }
        mem_wf32(bone + 24, blend_wrap_deg(mem_f32(bone + 24) - mem_f32(bone + 0)));
        mem_wf32(bone + 28, blend_wrap_deg(mem_f32(bone + 28) - mem_f32(bone + 4)));
        mem_wf32(bone + 32, blend_wrap_deg(mem_f32(bone + 32) - mem_f32(bone + 8)));
        // 110.0 at 0x8004ACC0
        if (110.0 < (f64)absf_b(mem_f32(bone + 24)) && 110.0 < (f64)absf_b(mem_f32(bone + 32))) {
            mem_wf32(bone + 24, blend_wrap_deg(mem_f32(bone + 24) + 180.0f));
            mem_wf32(bone + 32, blend_wrap_deg(mem_f32(bone + 32) + 180.0f));
        }
        mem_wf32(bone + 0, mem_f32(bone + 0) + mem_f32(bone + 24) * mem_f32(weight_at));
        mem_wf32(bone + 4, mem_f32(bone + 4) + mem_f32(bone + 28) * mem_f32(weight_at));
        mem_wf32(bone + 8, mem_f32(bone + 8) + mem_f32(bone + 32) * mem_f32(weight_at));
    }
}

// N64 0x80013B44: lets go of every rope the slot's limbs hold: for limbs 0-7 whose rope (A_LIMB_ROPE[slot][limb])
// is set (>= 0), rope_attach(slot, 0, that limb's side, rope) marks the rope free, and the limb's rope becomes -1.
// No Mercy: ropes_release_all (0x80013EB0). rope_release (No Mercy's per-limb helper) is inline.
void ropes_release_all(s16 slot) {
    const u32 ropes = A_LIMB_ROPE + 8u * (u32)(s32)slot;
    const u32 sides = A_LIMB_ROPE_SIDE + 8u * (u32)(s32)slot;
    for (u32 limb = 0; limb < 8; limb++) {
        const s32 rope = mem_s8(ropes + limb);
        if (rope < 0)
            continue;
        rope_attach(slot, 0, mem_s8(sides + limb), rope);
        mem_w8(ropes + limb, 0xFF);
    }
}

// N64 0x80015904: asks for the slot's model to become wrestler `id` in costume `costume` (0-3). While the slot's
// load step (s8 0x80073A68 + slot) is negative (loaded) and the id (0x80073A60) or costume (0x8006E288) differs,
// records both, sets the step to 0 (start loading) and hides the slot's nodes (node 1's mode | 0x80). Returns 1
// while the step is not negative (loading), 0 once the model is the one asked for.
// No Mercy: wrestler_model_set_costume (0x80015AAC).
s32 wrestler_model_set_costume(s32 slot, s32 id, s32 costume) {
    const s32 s = (s16)slot;
    if (mem_s8(0x80073A68 + (u32)s) < 0) {  // load step: loaded
        const u32 bank = 0x8006E288 + 2u * (u32)s;  // s16[4]: the costume
        const s32 c = costume & 3;
        if (c != mem_s16(bank) || (s16)id != mem_s16(0x80073A60 + 2u * (u32)s)) {
            mem_w16(bank, (u16)c);
            mem_w16(0x80073A60 + 2u * (u32)s, (u16)id);  // s16[4]: the model's wrestler id
            mem_w8(0x80073A68 + (u32)s, 0);               // load step 0
            wrestler_nodes_mode_set(s, (u8)(mem_u8(A_MODEL_NODES + 5500u * (u32)s + 244) | 0x80));
        }
    }
    return mem_s8(0x80073A68 + (u32)(s32)(s16)slot) >= 0 ? 1 : 0;  // nor + srl 31
}
}  // namespace wm2000
