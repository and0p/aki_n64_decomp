// vp_main_anim_setup.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_anim_setup.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// N64 0x8000C648: binds a shared texture and palette to the sprite / material record `sprite`: +32 = the cached data
// of archive file `tex`, +36 = the cached data of palette file `pal` (both through the ref-counted file cache whose
// list head is 0x8003FDB4: 12-byte records, +0 next, +4 data, +8 id, +10 count), then material_dl_build(sprite, 0).
// A cache miss appends a record (heap_alloc(12)), heap_allocs file_lookup's unpacked size and reads the file into it;
// a newly read palette is turned grey (tlut_greyscale over size / 2 colours) when A_TLUT_GREYSCALE is 1.
// No Mercy: mesh_morph_load (0x80010A50) is the wrong pairing: this is No Mercy's texture_load_bind_shared
// (0x8000CA58), with its file_load and palette_load (No Mercy's file_cache_get) written inline.
// - Finds or adds `tex` in the cache, count + 1, data to +32 (no greyscale on this one).
// - Finds or adds `pal` in the cache (greyscale pass on a new read), count + 1, data to +36.
// - material_dl_build(sprite, 0).
void texture_load_bind_shared(u32 sprite, u16 tex, u16 pal) {
    // texture: file_load inlined
    u32 rec = mem_u32(0x8003FDB4);  // head of the file cache list (No Mercy's A_FILE_CACHE 0x80047EB4)
    u32 prev = 0;
    if (rec != 0) {
        do {
            if (mem_u16(rec + 8) == tex)
                break;
            prev = rec;
            rec = mem_u32(rec + 0);
        } while (rec != 0);
    }
    if (rec == 0) {
        rec = heap_alloc(12);
        if (prev == 0)
            mem_w32(0x8003FDB4, rec);  // first record: the list head
        else
            mem_w32(prev + 0, rec);
        u32 info[4];  // file_lookup's record (sp+16; info[2] the unpacked size)
        u32 rd[4];    // file_read's record (sp+32)
        mem_w32(rec + 0, 0);
        file_lookup(info, tex);
        u32 data = heap_alloc(info[2]);
        mem_w32(rec + 4, data);
        file_read(rd, tex, data);
        mem_w16(rec + 8, tex);
        mem_w16(rec + 10, 0);
    }
    mem_w16(rec + 10, (u16)(mem_u16(rec + 10) + 1));
    mem_w32(sprite + 32, mem_u32(rec + 4));

    // palette: palette_load inlined
    rec = mem_u32(0x8003FDB4);
    prev = 0;
    if (rec != 0) {
        do {
            if (mem_u16(rec + 8) == pal)
                break;
            prev = rec;
            rec = mem_u32(rec + 0);
        } while (rec != 0);
    }
    if (rec == 0) {
        rec = heap_alloc(12);
        if (prev == 0)
            mem_w32(0x8003FDB4, rec);
        else
            mem_w32(prev + 0, rec);
        u32 info[4];
        u32 rd[4];
        mem_w32(rec + 0, 0);
        file_lookup(info, pal);
        u32 data = heap_alloc(info[2]);
        mem_w32(rec + 4, data);
        file_read(rd, pal, data);
        if (mem_u16(A_TLUT_GREYSCALE) == 1)
            tlut_greyscale(mem_u32(rec + 4), (u16)((s32)info[2] / 2));  // size / 2 colours, rounded toward zero
        mem_w16(rec + 8, pal);
        mem_w16(rec + 10, 0);
    }
    mem_w16(rec + 10, (u16)(mem_u16(rec + 10) + 1));
    mem_w32(sprite + 36, mem_u32(rec + 4));

    material_dl_build(sprite, 0);
}

// N64 0x8001084C: converts one channel of a 16-entry RGBA5551 palette at `tlut` in place into IA16 texels. channel
// 0 takes red (entry >> 8), 1 green (entry >> 3), anything else blue (entry << 2), each masked to 0xF8 (c). A zero
// c gives 0; otherwise intensity (high byte) c + 7 and alpha (low byte) 255 - ((255 - c)^2 & 0xFFFF) / 256.
// No Mercy: tlut_channel_to_ia16 (0x80010800). No difference found.
void tlut_channel_to_ia16(u32 tlut, u8 channel) {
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

// N64 0x800108E8: (re)allocates a display-list pool (16 bytes): +0 the Vtx buffer (16-byte entries), +4 u16 its
// capacity, +6 u16 used; +8 the Gfx buffer (8-byte commands), +12 u16 capacity, +14 u16 used. Frees any old buffer,
// zeroes the used counts and sets the capacities to n_vtx / n_cmd.
// No Mercy: gfx_pool_alloc (0x8001089C). No difference found.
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

// N64 0x80010978: empties a display-list pool (both used counts to 0).
// No Mercy: gfx_pool_reset (0x8001092C). No difference found.
void gfx_pool_reset(u32 pool) {
    mem_w16(pool + 6, 0);
    mem_w16(pool + 14, 0);
}

// N64 0x80010984: frees both buffers of a display-list pool (no null check) and zeroes the record.
// No Mercy: gfx_pool_free (0x80010938). No difference found.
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

// N64 0x800109CC: takes n Vtx (16 bytes each) from a pool: the next free entry, or 0 when that passes the capacity
// (the used count is advanced either way, 16-bit). No pool (0): a fresh heap_alloc of n * 16 bytes.
// No Mercy: gfx_pool_take_vtx (0x80010980). No difference found.
u32 gfx_pool_take_vtx(u32 pool, u16 n) {
    if (pool == 0)
        return heap_alloc((u32)n << 4);
    u32 used = mem_u16(pool + 6);
    u32 p = mem_u32(pool) + (used << 4);
    u16 now = (u16)(used + n);
    mem_w16(pool + 6, now);
    return mem_u16(pool + 4) >= now ? p : 0;
}

// N64 0x80010A34: the same for n Gfx commands (8 bytes each), from the pool's second buffer (+8 / +12 / +14).
// No Mercy: gfx_pool_take_cmds (0x800109E8). No difference found.
u32 gfx_pool_take_cmds(u32 pool, u16 n) {
    if (pool == 0)
        return heap_alloc((u32)n << 3);
    u32 used = mem_u16(pool + 14);
    u32 p = mem_u32(pool + 8) + (used << 3);
    u16 now = (u16)(used + n);
    mem_w16(pool + 14, now);
    return mem_u16(pool + 12) >= now ? p : 0;
}

// N64 0x80010F04: (x, y, z, 1) x M with row vectors (M a 4x4 f32 matrix in RDRAM at `m`), writing only the x and z of
// the result to the f32s at `ox` / `oz`.
// No Mercy: mtx_mul_point_xz (0x800111F4). No difference found (pointers are N64 addresses here).
void mtx_mul_point_xz(u32 m, f32 x, f32 y, f32 z, u32 ox, u32 oz) {
    f32 a = mem_f32(m + 0) * x;
    f32 b = mem_f32(m + 16) * y;
    f32 c = mem_f32(m + 32) * z;
    a = a + b;
    a = a + c;
    mem_wf32(ox, a + mem_f32(m + 48));
    a = mem_f32(m + 8) * x;
    b = mem_f32(m + 24) * y;
    c = mem_f32(m + 40) * z;
    a = a + b;
    a = a + c;
    mem_wf32(oz, a + mem_f32(m + 56));
}

// mtx_mul_point_xz (0x80010F04) with the outputs on the host (stack locals in the original: model_shadows_place):
// the same operations. Not a separate original function (no N64 tag).
void mtx_mul_point_xz(u32 m, f32 x, f32 y, f32 z, f32 *ox, f32 *oz) {
    f32 a = mem_f32(m + 0) * x;
    f32 b = mem_f32(m + 16) * y;
    f32 c = mem_f32(m + 32) * z;
    a = a + b;
    a = a + c;
    *ox = a + mem_f32(m + 48);
    a = mem_f32(m + 8) * x;
    b = mem_f32(m + 24) * y;
    c = mem_f32(m + 40) * z;
    a = a + b;
    a = a + c;
    *oz = a + mem_f32(m + 56);
}

// N64 0x80011164: sets slot's model build byte (0x80070808[slot], the part-fit row) from body type `type` through
// the u8 table 0x8003FECC.
// No Mercy: model_build_set (0x80011528). No difference found.
void model_build_set(s16 slot, s8 type) {
    mem_w8(0x80070808 + (u32)(s32)slot,  // the slots' model build bytes (No Mercy's A_BUILD)
           mem_u8(0x8003FECC + (u32)(s32)type));  // build by body type (No Mercy's A_BUILD_BY_TYPE)
}

// N64 0x80011190: the centre and bounds of a render node's vertices (s8 count at +27, Vtx array pointer at +12;
// positions s16 at +0 / +2 / +4 of each 16-byte Vtx), in 64-bit integers. center = sums / count (1 / count in
// double, rounded to f32 once; the count as unsigned). x and y keep true max / min; the z bounds are compared
// against the y ones (a slip in the original): max.z takes a vertex z greater than the running max.y, min.z one
// below the running min.y, starting from vertex 0's z. A count of 0 writes nothing. `center`, `max`, `min` are
// Vec3 (three f32) at N64 addresses.
// No Mercy: vtx_bounds (0x80011554). No difference found (node and outputs are N64 addresses here).
void vtx_bounds(u32 node, u32 center, u32 max, u32 min) {
    s32 n = mem_s8(node + 27);
    u32 v = mem_u32(node + 12);
    s64 sx = 0, sy = 0, sz = 0;
    if (n == 0)
        return;
    s64 min_x = mem_s16(v), min_y = mem_s16(v + 2), min_z = mem_s16(v + 4);
    s64 max_x = min_x, max_y = min_y, max_z = min_z;
    u32 p = v;
    do {
        s64 x = mem_s16(p), y = mem_s16(p + 2), z = mem_s16(p + 4);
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
    mem_wf32(center + 0, (f32)sx * inv);  // __ll_to_f (0x80039520), then mul.s
    mem_wf32(center + 4, (f32)sy * inv);
    mem_wf32(center + 8, (f32)sz * inv);
    mem_wf32(max + 0, (f32)max_x);
    mem_wf32(max + 4, (f32)max_y);
    mem_wf32(max + 8, (f32)max_z);
    mem_wf32(min + 0, (f32)min_x);
    mem_wf32(min + 4, (f32)min_y);
    mem_wf32(min + 8, (f32)min_z);
}

// N64 0x80011598: the animation the slot's stream is playing (the s16 at 0x800704C4 + 192 * slot, -1 none).
// No Mercy: anim_slot_anim (0x8001195C). No difference found (the stream records stay in RDRAM here).
s16 anim_slot_anim(s16 slot) {
    return mem_s16(0x800704C4 + 192 * (u32)(s32)slot);  // stream .anim (No Mercy's g_anim_streams[slot].anim)
}

// N64 0x8001170C: the current animation event of a slot's stream: once the posed frame has reached the record's
// byte 13 (non-zero), byte 14; otherwise byte 0 >> 4. The animation records are 36 bytes, from the table pointed
// to by 0x800707C4, indexed by anim - 6800.
// No Mercy: anim_slot_event (0x80011AE8). First animation id 6800 here (No Mercy 11737); otherwise no difference.
u32 anim_slot_event(s16 slot) {
    u32 st = 192 * (u32)(s32)slot;
    s32 anim = mem_s16(0x800704C4 + st);  // stream .anim (No Mercy's g_anim_streams[slot].anim)
    u32 r = mem_u32(0x800707C4) + (u32)(anim * 36) + 0xFFFC43C0u;  // animation records (No Mercy's A_ANIM_RECORDS); - 36 * 6800
    u32 at = mem_u8(r + 13);
    if (at != 0 && !((s32)mem_s16(0x800704C6 + st) < (s32)at))  // stream .frame (s16)
        return mem_u8(r + 14);
    return mem_u8(r) >> 4;
}

// N64 0x800118F4: match set-up of the four animation streams (0x800704C0 + 192 * slot): loads archive file 843 (the
// animation records) into a heap buffer kept at 0x800707C4, then per slot two 128-byte keyframe buffers, first = 1,
// same_anim = 0, anim = frame = -1, the two one-deep DMA queues (+0x58 with its message at +0xB8, +0x70 with +0xBC),
// cur_buf = dma_pending = 0, limbs 1-7 of the limb-rope tables to -1 / 0 (limb 0 is not touched) and the slot's
// build byte to 0; then keeps the cartridge PI handle (osCartRomInit) at 0x800704BC, animation sounds on
// (A_ANIM_SOUND_ON = 1) and A_HUD_HIDDEN = 0.
// No Mercy: anim_system_init (0x80011D64). The records file is 843 (No Mercy 703) and its load is inline here (No
// Mercy calls anim_records_load); the build byte is set to 0 (No Mercy 1); the osCartRomInit call and its store
// are only here.
// - file_lookup(843), heap_alloc(unpacked size), pointer to 0x800707C4, file_read into it.
// - per slot: buffers, flags, anim / frame, queues, cur_buf / dma_pending, limb-rope tables, build byte.
// - osCartRomInit() to 0x800704BC; A_ANIM_SOUND_ON = 1; A_HUD_HIDDEN = 0.
void anim_system_init() {
    u32 info[4];  // sp+16
    file_lookup(info, 843);
    u32 records = heap_alloc(info[2]);
    mem_w32(0x800707C4, records);  // animation records buffer (No Mercy A_ANIM_RECORDS)
    u32 read_info[4];  // sp+32
    file_read(read_info, 843, records);
    for (u32 i = 0; i < 4; i++) {
        u32 st = 0x800704C0 + 192 * i;  // animation stream (No Mercy g_anim_streams[i])
        u32 mq = st + 0x58;             // keyframe DMA reply queues
        u32 msgs = st + 0xB8;           // their one-message buffers
        mem_w32(st + 0x08, heap_alloc(128));  // buf[0]
        mem_w32(st + 0x0C, heap_alloc(128));  // buf[1]
        mem_w8(st + 0x00, 1);                 // first
        mem_w8(st + 0x01, 0);                 // same_anim
        mem_w16(st + 0x04, (u16)-1);          // anim
        mem_w16(st + 0x06, (u16)-1);          // frame
        osCreateMesgQueue(mq, msgs, 1);
        osCreateMesgQueue(mq + 24, msgs + 4, 1);
        mem_w8(st + 0x02, 0);  // cur_buf
        mem_w8(st + 0x03, 0);  // dma_pending
        for (u32 k = 1; k < 8; k++) {
            mem_w8(0x800707C8 + 8 * i + k, 0xFF);  // limb-rope table: no rope held
            mem_w8(0x800707E8 + 8 * i + k, 0);     // limb-rope side table
        }
        mem_w8(0x80070808 + i, 0);  // slot's model build byte (No Mercy sets 1)
    }
    mem_w32(0x800704BC, osCartRomInit());  // cartridge PI handle
    mem_w16(A_ANIM_SOUND_ON, 1);
    mem_w8(A_HUD_HIDDEN, 0);
}

// N64 0x80011AA8: tears down what anim_system_init set up: per slot waits for a keyframe DMA still pending (on the
// queue of buf[cur_buf ^ 1]; dma_pending is left set) and frees both keyframe buffers; then frees file 843's
// records buffer (0x800707C4).
// No Mercy: anim_system_free (0x80011EE0). The records free is inline (No Mercy calls anim_records_free), and there
// is no morph_buffers_free call.
void anim_system_free() {
    for (u32 i = 0; i < 4; i++) {
        u32 st = 0x800704C0 + 192 * i;  // animation stream
        if (mem_u8(st + 0x03) != 0)     // dma_pending
            osRecvMesg(st + 0x58 + 24 * (u32)(mem_u8(st + 0x02) ^ 1), 0, 1);  // queue of the other buffer
        heap_free(mem_u32(st + 0x08));
        mem_w32(st + 0x08, 0);
        heap_free(mem_u32(st + 0x0C));
        mem_w32(st + 0x0C, 0);
    }
    heap_free(mem_u32(0x800707C4));  // animation records buffer
    mem_w32(0x800707C4, 0);
}

// N64 0x80011CA8: the stream's scale matrix (+0x18, the root of the model's render tree; in RDRAM) to the slot's
// size scale on all three axes.
// No Mercy: model_scale_apply (0x800120DC). No difference found.
void model_scale_apply(s16 slot) {
    f32 s = model_size_scale(slot);
    mtx_scale(0x800704D8 + 192 * (u32)(s32)slot, s, s, s);  // stream +0x18
}

// N64 0x800123FC: opens slot's stream on animation `anim` at frame `frame`: a different animation first releases
// every rope the slot's limbs hold; the stream starts at keyframe frame >> 1 (98 bytes each, after the 4-byte
// header: rom_next = start + 4 + 98 k, bytes_left = size - 98 k - 4), fetches it (wait 1), sets frame = -1 and anim,
// and moves on one keyframe (anim_stream_advance).
// No Mercy: anim_load (0x80012994). No difference found.
void anim_load(s32 slot, s32 anim, s32 frame) {
    s16 sl = (s16)slot;
    u32 st = 0x800704C0 + 192 * (u32)(s32)sl;  // animation stream
    if ((s16)anim != mem_s16(st + 0x04))       // anim
        ropes_release_all(sl);
    u32 info[4];  // sp+16
    file_lookup(info, (u16)anim);
    s32 k = (s32)(s16)frame >> 1;
    s32 off = 98 * k;
    mem_w32(st + 0x10, info[0] + 4 + (u32)off);           // rom_next
    mem_w32(st + 0x14, info[2] - (u32)(off + 4));         // bytes_left
    anim_stream_fetch(sl, 1);
    mem_w16(st + 0x06, (u16)-1);     // frame
    mem_w16(st + 0x04, (u16)anim);   // anim
    anim_stream_advance(sl);
}

// N64 0x80014040: slot's model scale from its size (s16 table 0x80079EAC, 0-255): 0.98 + size x 0.08 / 255 (0.98
// to 1.06), the product rounded to f32 before the add.
// No Mercy: model_size_scale (0x80013F00). Constants differ: factor 0.08 / 255 and base 0.98 (No Mercy 0.12 / 255
// and 0.97), so the range is 0.98-1.06.
f32 model_size_scale(s16 slot) {
    s32 size = mem_s16(0x80079EAC + 2 * (u32)(s32)slot);  // slot's model size (No Mercy A_MODEL_SIZE)
    f32 a = (f32)((f64)size * 0.00031372549019607844);    // 0x8004AAF0
    return (f32)((f64)a + 0.98);                            // 0x8004AAF8
}

// N64 0x80018568: the slot's hand shape (0-18) from animation events 170-188: stores `pose` in the byte table
// 0x8007FA78[slot] when (u16)pose < 19, else does nothing. (Not an animation-record lookup: the name is from the
// call graph.)
// No Mercy: anim_record (0x80011D30). Wrong pairing: this does what No Mercy's anim_hand_pose_set (0x80017160) does
// (No Mercy: < 20, from events 176-195).
void anim_hand_pose_set(s16 slot, u16 pose) {
    if (pose < 19)
        mem_w8(0x8007FA78 + (u32)(s32)slot, (u8)pose);  // hand pose per slot (No Mercy A_HAND_POSE)
}

// N64 0x80011B84: after the model's render tree is built, the bounds of each part's mesh: for joints 1-19,
// vtx_bounds of render node j (A_MODEL_NODES + 5500 x slot + 220 x j) into joint record j (A_MODELS + 2480 x slot
// + 124 x j): +0x48 the centre (pt_a), +0x30 the max, +0x3C the min; then +0x60 = (centre x, max y, centre z), the
// top of the part above its centre. vtx_bounds writes straight into the record (RDRAM), so a 0-vertex node leaves
// the old values in place.
// No Mercy: model_part_bounds (0x80011FB8). Joints 1-19, all of them (No Mercy 1-22 without 20 and 21); the record
// and node strides are this game's.
void model_part_bounds(s16 slot) {
    u32 block = A_MODELS + 2480u * (u32)(s32)slot;
    u32 nodes = A_MODEL_NODES + 5500u * (u32)(s32)slot;
    for (u32 j = 1; j < 20; j++) {
        u32 jt = block + 124u * j;  // joint record j
        vtx_bounds(nodes + 220u * j, jt + 0x48, jt + 0x30, jt + 0x3C);
        f32 x = mem_f32(jt + 0x48);  // centre x
        f32 y = mem_f32(jt + 0x34);  // max y
        f32 z = mem_f32(jt + 0x50);  // centre z
        mem_wf32(jt + 0x60, x);
        mem_wf32(jt + 0x64, y);
        mem_wf32(jt + 0x68, z);
    }
}

// N64 0x80011CFC: poses wrestler `slot`'s model for `frame` of `anim`. `pos` is the position, with the facing
// (s32, 4096ths of a turn) in the word right after it; `look` is the N64 address of the head look (0 none); the
// low byte of `a5` is the mode.
// No Mercy: model_animate (0x80012130) (not given as this function's pair; same steps). No carried-wrestler height
// and no tilts here: the body matrix is the yaw and translation only; facing + 2048 is added as f32; the head look
// writes joint 5; the world points are for joints 1-19 (No Mercy 1-22 without 20 and 21).
// - yaw = -((f32)facing + 2048) x 0.087890625 (in f64, rounded to f32).
// - Another animation than the stream's: stream frame = -1, anim_hand_pose_set(slot, 0), frame = 0.
// - Frame 0 with the stream's frame not 0: same_anim (+1), anim_stream_open, ropes_release_all, stream anim = anim;
//   if not the first pose, the root (joint 1's pt_a_world) is kept and anchoring is on.
// - A new frame: stored; under the frame count (s16 at +2 of the animation's index entry), odd frames but the last
//   one are in-betweens (model_decode_frame_interp), the rest keyframes (model_decode_frame, plus
//   anim_stream_advance at count - 2); mode bit 2 blends the first five frames of a new animation (model_blend_prev);
//   the head look; model_build_skin.
// - Mode bit 1 with anchoring: node 1's parent's world matrix = stream scale x (yaw, old translation); node 1's world;
//   joint 1's pt_a_world (x mirrored); pos moves by the root's shift (x, z; y too with mode bit 8).
// - The translation (-x, y, z), node 0's local matrix = stream scale x (yaw, translation), node_tree_update, the
//   model's yaw, then per joint 1-19 its yaw (rot.y + yaw) and its two world points (x mirrored).
// - The frame's events when a frame was posed; first = 0.
void model_animate(s16 slot, s16 anim, s16 frame, Vec3 *pos, s32 a4, s32 a5) {
    u32 look = (u32)a4;  // N64 address of the head look (f32 x, y), 0 none
    u8 mode = (u8)a5;    // lbu of the argument word's low byte
    // ? the original reads the word after pos (pos + 0xC) as the facing: a wrestler's facing follows its pos, and
    // the replay caller lays its pose out the same way (vp_frame.cpp).
    s32 facing;
    std::memcpy(&facing, (const u8 *)pos + 12, 4);
    f32 facing_f = (f32)facing;
    facing_f = facing_f + 2048.0f;
    f32 yaw = (f32)-((f64)facing_f * 0.087890625);  // 0x8004AA68
    u32 stream = 0x800704C0 + 192u * (u32)(s32)slot;  // animation stream (No Mercy's g_anim_streams[slot])
    u32 model = A_MODELS + 2480u * (u32)(s32)slot;
    u32 nodes = A_MODEL_NODES + 5500u * (u32)(s32)slot;
    s32 anchor = 0;
    s16 posed = 0;
    f32 saved_x = 0.0f, saved_y = 0.0f, saved_z = 0.0f;  // sp+96 (only read with anchor set)
    if (anim != mem_s16(stream + 4)) {  // stream .anim
        mem_w16(stream + 6, 0xFFFF);    // stream .frame = -1
        anim_hand_pose_set(slot, 0);
        frame = 0;
    }
    if (frame == 0 && mem_s16(stream + 6) != 0) {
        mem_w8(stream + 1, (u8)(anim == mem_s16(stream + 4)));  // same_anim
        anim_stream_open(slot, anim);
        ropes_release_all(slot);
        u8 first = mem_u8(stream + 0);
        mem_w16(stream + 4, (u16)anim);
        if (first == 0) {
            saved_x = mem_f32(model + 0xD0);  // joint 1's pt_a_world (A_MODEL_JOINT_PT_A_WORLD + 124)
            saved_y = mem_f32(model + 0xD4);
            saved_z = mem_f32(model + 0xD8);
            anchor = 1;
        }
    }
    if (frame != mem_s16(stream + 6)) {
        mem_w16(stream + 6, (u16)frame);
        // frame count: the s16 at +2 of the animation's index entry (table pointer 0x800707C0, - 4 x 6800)
        s32 count = mem_s16(mem_u32(0x800707C0) + 4u * (u32)(s32)anim - 27200 + 2);
        if (frame < count) {
            if ((frame & 1) && frame != count - 1) {
                model_decode_frame_interp(slot, 0);
            } else {
                model_decode_frame(slot);
                count = mem_s16(mem_u32(0x800707C0) + 4u * (u32)(s32)anim - 27200 + 2);  // (re-read)
                if (frame == count - 2)
                    anim_stream_advance(slot);
            }
            if ((mode & 2) && mem_u8(stream + 0) == 0 && frame < 5 && mem_u8(stream + 1) == 0)
                model_blend_prev(slot, frame, (s8)mode);
            if (look != 0) {
                u32 head = model + 124 * 5;  // joint 5's record
                mem_wf32(head + 0, (f32)((f64)mem_f32(look + 0) + 180.0));  // 0x8004AA70
                f32 look_y = mem_f32(look + 4);
                mem_wf32(head + 8, 180.0f);
                mem_wf32(head + 4, look_y);
            }
            model_build_skin(slot);
            posed = 1;
        }
    }
    f32 body[16];  // sp+32
    f32 scale[16], product[16];
    if ((mode & 1) && anchor) {
        u32 joint1 = model + 124;
        u32 node1 = nodes + 220;
        mtx_rotate_y(body, yaw);
        mtx_set_translation(body, mem_f32(model + 0xC), mem_f32(model + 0x10), mem_f32(model + 0x14));
        // mtx_mul works on host matrices: the original multiplies the stream's scale matrix (stream + 0x18) and the
        // stack matrix straight into node 1's parent's world matrix (+92), then node 1's local (+28) and that into
        // node 1's world (+92).
        ram_mtx_load(stream + 0x18, scale);
        mtx_mul(scale, body, product);
        ram_mtx_store(mem_u32(node1 + 0) + 92, product);
        f32 local[16], parent_world[16];
        ram_mtx_load(node1 + 28, local);
        ram_mtx_load(mem_u32(node1 + 0) + 92, parent_world);
        mtx_mul(local, parent_world, product);
        ram_mtx_store(node1 + 92, product);
        // mtx_mul_point writes host floats: the original writes joint 1's pt_a_world (+84) directly.
        f32 wx, wy, wz;
        mtx_mul_point(node1 + 92, mem_f32(joint1 + 72), mem_f32(joint1 + 76), mem_f32(joint1 + 80), &wx, &wy, &wz);
        mem_wf32(joint1 + 84, wx);
        mem_wf32(joint1 + 88, wy);
        mem_wf32(joint1 + 92, wz);
        f32 root_x = -mem_f32(joint1 + 84);
        mem_wf32(joint1 + 84, root_x);
        f32 shift = saved_x - root_x;
        pos->x = pos->x + shift;
        shift = saved_z - mem_f32(joint1 + 92);
        pos->z = pos->z + shift;
        if (mode & 8) {
            shift = saved_y - mem_f32(joint1 + 88);
            pos->y = pos->y + shift;
        }
    }
    mem_wf32(model + 0xC, -pos->x);  // translation
    mem_wf32(model + 0x10, pos->y);  // A_MODEL_TRANS_Y
    mem_wf32(model + 0x14, pos->z);
    mtx_rotate_y(body, yaw);
    mtx_set_translation(body, mem_f32(model + 0xC), mem_f32(model + 0x10), mem_f32(model + 0x14));
    // the original multiplies straight into node 0's local matrix (+28)
    ram_mtx_load(stream + 0x18, scale);
    mtx_mul(scale, body, product);
    ram_mtx_store(nodes + 28, product);
    node_tree_update(nodes);
    mem_wf32(model + 0x78, yaw);
    for (u32 j = 1; j < 20; j++) {
        u32 joint = model + 124 * j;
        u32 node = nodes + 220 * j;
        mem_wf32(joint + 0x78, mem_f32(joint + 4) + yaw);  // the joint's yaw = rot.y + yaw
        // mtx_mul_point writes host floats: the original writes the joint record (+84 / +108) directly.
        f32 wx, wy, wz;
        mtx_mul_point(node + 92, mem_f32(joint + 72), mem_f32(joint + 76), mem_f32(joint + 80), &wx, &wy, &wz);
        mem_wf32(joint + 84, wx);
        mem_wf32(joint + 88, wy);
        mem_wf32(joint + 92, wz);
        mem_wf32(joint + 84, -mem_f32(joint + 84));
        mtx_mul_point(node + 92, mem_f32(joint + 96), mem_f32(joint + 100), mem_f32(joint + 104), &wx, &wy, &wz);
        mem_wf32(joint + 108, wx);
        mem_wf32(joint + 112, wy);
        mem_wf32(joint + 116, wz);
        mem_wf32(joint + 108, -mem_f32(joint + 108));
    }
    if (posed)
        anim_frame_events(slot, (s16)(frame + 1));
    if (mem_u8(stream + 0) != 0)  // first
        mem_w8(stream + 0, 0);
}

// N64 0x800140CC: the slot's roster name id (s16 at 0x8007F430 + 2 x slot; No Mercy's A_NAME_ID).
s16 roster_name_id(s16 slot) {
    return mem_s16(0x8007F430 + 2u * (u32)(s32)slot);
}

// N64 0x800118C0: the event list of animation `anim` (36-byte animation records from the table pointed to by
// 0x800707C4, indexed by anim - 6800): the record's +20.
u32 anim_events_ptr(s32 anim) {
    // animation records (No Mercy's A_ANIM_RECORDS); 0xFFFC43C0 = - 36 x 6800
    return mem_u32(0x800707C4) + ((u32)((s32)(s16)anim * 36) + 0xFFFC43C0u) + 20;
}
}  // namespace vpw2
