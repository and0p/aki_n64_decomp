// wt_main_unsorted.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_unsorted.cpp; checked against the
// machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x800020EC: depth-order test of two points (f32[3] in RDRAM) through the view matrix at 0x80042C80
// (f32[4][4], row-major): for each point takes x' = column 0 and z' = column 2 of the transform (row 3 the
// translation) and returns 1 when a's x' / (z' + 1000) is less than b's, otherwise 0.
s32 view_x_less(u32 a, u32 b) {
    const u32 m = 0x80042C80;  // f32[4][4]: the view matrix (also used by scene_depth_sort)
    f32 ax = mem_f32(a + 0), ay = mem_f32(a + 4), az = mem_f32(a + 8);
    f32 m00 = mem_f32(m + 0), m10 = mem_f32(m + 16), m20 = mem_f32(m + 32), m30 = mem_f32(m + 48);
    f32 m02 = mem_f32(m + 8), m12 = mem_f32(m + 24), m22 = mem_f32(m + 40), m32 = mem_f32(m + 56);
    f32 a_x = m30 + ((m00 * ax + m10 * ay) + m20 * az);
    f32 a_z = m32 + ((m02 * ax + m12 * ay) + m22 * az);
    f32 bx = mem_f32(b + 0), by = mem_f32(b + 4), bz = mem_f32(b + 8);
    f32 b_x = m30 + ((m00 * bx + m10 * by) + m20 * bz);
    f32 b_z = m32 + ((m02 * bx + m12 * by) + m22 * bz);
    a_z = a_z + 1000.0f;
    b_z = b_z + 1000.0f;
    f32 qa = a_x / a_z;
    f32 qb = b_x / b_z;
    return (qa < qb) ? 1 : 0;
}

// N64 0x800020EC with the two points at host pointers (barrier_update's stack vectors). Same code as above.
s32 view_x_less(const f32 *a, const f32 *b) {
    const u32 m = 0x80042C80;  // f32[4][4]: the view matrix
    f32 ax = a[0], ay = a[1], az = a[2];
    f32 m00 = mem_f32(m + 0), m10 = mem_f32(m + 16), m20 = mem_f32(m + 32), m30 = mem_f32(m + 48);
    f32 m02 = mem_f32(m + 8), m12 = mem_f32(m + 24), m22 = mem_f32(m + 40), m32 = mem_f32(m + 56);
    f32 a_x = m30 + ((m00 * ax + m10 * ay) + m20 * az);
    f32 a_z = m32 + ((m02 * ax + m12 * ay) + m22 * az);
    f32 bx = b[0], by = b[1], bz = b[2];
    f32 b_x = m30 + ((m00 * bx + m10 * by) + m20 * bz);
    f32 b_z = m32 + ((m02 * bx + m12 * by) + m22 * bz);
    a_z = a_z + 1000.0f;
    b_z = b_z + 1000.0f;
    f32 qa = a_x / a_z;
    f32 qb = b_x / b_z;
    return (qa < qb) ? 1 : 0;
}

// N64 0x800022EC: computes each display record's sort depth and sorts the record list. The list is the u32[] of
// display records at 0x80041060, s16 count at 0x80041862 (re-read every pass).
// - Per record: +40 = +36 x 1024. When its node (+4) is visible (node byte +25 == 0): node +156 = node +92 x the
//   view matrix 0x80042C80 (mtx_mul), transforms the record's point (+12, +16, +20) through node +156 into
//   (+24, +28, +32) (mtx_mul_point), then +40 += +32 x 1024 and +40 += sqrt(+24^2 + +28^2).
// - mode != 0: a full insertion sort, largest +40 first.
// - mode == 0: one bubble pass, swapping neighbours whose later one has the larger +40.
void scene_depth_sort(s32 mode) {
    const u32 list = 0x80041060;   // u32[]: the display records to draw
    const u32 n_addr = 0x80041862; // s16: their count
    const u32 view = 0x80042C80;   // f32[4][4]: the view matrix
    s32 count = mem_s16(n_addr);
    for (s32 i = 0; i < count; i++) {
        u32 rec = mem_u32(list + 4u * (u32)i);
        u32 node = mem_u32(rec + 4);
        mem_wf32(rec + 40, mem_f32(rec + 36) * 1024.0f);
        if (mem_u8(node + 25) == 0) {
            // mtx_mul takes host matrices: copy node +92 and the view matrix out, write the product to node +156
            f32 lhs[16], rhs[16], out[16];
            for (s32 k = 0; k < 16; k++) {
                lhs[k] = mem_f32(node + 92 + 4u * (u32)k);
                rhs[k] = mem_f32(view + 4u * (u32)k);
            }
            mtx_mul(lhs, rhs, out);
            for (s32 k = 0; k < 16; k++)
                mem_wf32(node + 156 + 4u * (u32)k, out[k]);
            mtx_mul_point(node + 156, mem_f32(rec + 12), mem_f32(rec + 16), mem_f32(rec + 20), rec + 24, rec + 28,
                          rec + 32);
            f32 x = mem_f32(rec + 24);
            f32 y = mem_f32(rec + 28);
            f32 zs = mem_f32(rec + 32) * 1024.0f;
            mem_wf32(rec + 40, mem_f32(rec + 40) + zs);
            f32 d = sqrtf_n64(x * x + y * y);
            mem_wf32(rec + 40, mem_f32(rec + 40) + d);
        }
        count = mem_s16(n_addr);
    }
    if ((s16)mode != 0) {
        if (count < 2)
            return;
        for (s32 i = 1; i < mem_s16(n_addr); i++) {
            u32 cur = mem_u32(list + 4u * (u32)i);
            s32 j = i;
            while (j > 0 && mem_f32(mem_u32(list + 4u * (u32)(j - 1)) + 40) < mem_f32(cur + 40)) {
                mem_w32(list + 4u * (u32)j, mem_u32(list + 4u * (u32)(j - 1)));
                j--;
            }
            mem_w32(list + 4u * (u32)j, cur);
        }
    } else {
        if (count < 2)
            return;
        for (s32 i = 1; i < count; i++) {
            u32 prev = mem_u32(list + 4u * (u32)(i - 1));
            u32 cur = mem_u32(list + 4u * (u32)i);
            if (mem_f32(prev + 40) < mem_f32(cur + 40)) {
                mem_w32(list + 4u * (u32)i, prev);
                mem_w32(list + 4u * (u32)(i - 1), cur);
                count = mem_s16(n_addr);  // the count is re-read only after a swap
            }
        }
    }
}

// N64 0x80003BBC: returns the s16 at 0x8002D2D0 (the full volume that music_volume_apply scales by the music volume and
// voice_init gives a new voice).
s16 audio_base_volume_get() {
    return mem_s16(0x8002D2D0);
}

// N64 0x80003D00: starts song `song`: returns -1 when it is not below the song table's count, otherwise records it
// as the current song (0x8002D2C0) and returns it.
// - The song table is *0x80044F2C: +2 s16 count, then 8-byte entries from +4 (+0 ROM address, +4 length).
// - DMAs the song (length rounded up to even) to the sequence buffer *0x800450D0, makes it the compressed sequence
//   at 0x80044FD8 (alCSeqNew), sets it on the sequence player 0x80044F58 (alCSPSetSeq), applies the music volume
//   (music_volume_apply) and plays it (alCSPPlay).
// - When the last song (0x8002D378) is not -1, clears the word 0x8002D2E0; then the last song = this one.
s32 music_song_start(s32 song) {
    u32 table = mem_u32(0x80044F2C);  // the song table
    if (!(song < (s32)mem_s16(table + 2)))
        return -1;
    mem_w32(0x8002D2C0, (u32)song);  // the current song
    u32 entry = table + 8u * (u32)song;
    s32 len = mem_s32(entry + 8);
    u32 rom = mem_u32(entry + 4);
    if (len & 1)
        len = len + 1;
    rom_dma(rom, mem_u32(0x800450D0), len);  // into the sequence buffer
    func_80015A3C(0x80044FD8, mem_u32(0x800450D0));  // alCSeqNew(sequence, buffer)
    func_80015FA0(0x80044F58, 0x80044FD8);           // alCSPSetSeq(sequence player, sequence)
    music_volume_apply();
    func_80015FE0(0x80044F58);  // alCSPPlay
    if (mem_s32(0x8002D378) != -1)  // the last song started
        mem_w32(0x8002D2E0, 0);     // ? meaning not known
    s32 cur = mem_s32(0x8002D2C0);
    mem_w32(0x8002D378, (u32)cur);
    return cur;
}

// N64 0x80003DD0: stops the music: when the sequence player at 0x80044F58 is playing (alCSPGetState == 1), stops
// it (alCSPStop).
void music_stop() {
    if (func_80016010(0x80044F58) == 1)
        func_80016020(0x80044F58);
}

// N64 0x80003E08: returns the sequence player's state (alCSPGetState on 0x80044F58; 1 = playing).
s32 music_seq_state() {
    return func_80016010(0x80044F58);
}

// N64 0x80003E2C: sets the music volume (s8 at 0x8002D2D4) when volume is not negative and applies it
// (music_volume_apply); a negative volume does nothing.
void music_volume_set(s8 volume) {
    if (volume >= 0) {
        mem_w8(0x8002D2D4, (u8)volume);  // s8: music volume
        music_volume_apply();
    }
}

// N64 0x80003E6C: applies the music volume: sets the sequence player 0x80044F58's volume (alCSPSetVol) to
// (s16 0x8002D2D0 & 0x7FFF) x music volume (s8 0x8002D2D4) / 160.
void music_volume_apply() {
    u32 full = (u32)(mem_s16(0x8002D2D0) & 0x7FFF);
    s32 vol = (s32)mem_s8(0x8002D2D4);  // music volume
    // multu, low word; then a signed div by the constant 160 (no divide checks in the asm)
    s32 scaled = (s32)(full * (u32)vol);
    func_80016050(0x80044F58, (s16)(scaled / 160));
}

// N64 0x80004180: posts msg (sign-extended from s16) to the message queue at 0x80047798, blocking
// (osSendMesg(..., 1)); voice_sound_release hands a released sound id back through it.
void sound_release_send(s16 msg) {
    osSendMesg(0x80047798, (u32)(s32)msg, 1);  // message queue (its owner not identified)
}

// N64 0x800041B4: initialises a sound voice record (12 bytes, see voice_sound_release): no sound (+0 = -1), pitch 0.5
// (+4), pan 64 (+8), fx mix 0 (+9), volume = s16 0x8002D2D0 (+2). Priority (+10) is left alone.
void voice_init(u32 voice) {
    mem_w16(voice + 0, (u16)-1);
    mem_wf32(voice + 4, 0.5f);
    s16 vol = mem_s16(0x8002D2D0);
    mem_w8(voice + 8, 64);
    mem_w8(voice + 9, 0);
    mem_w16(voice + 2, (u16)vol);
}

// N64 0x800041E4: when sound is below the bank's sound count (word 0x80045130) and the voice has no sound (+0 ==
// -1), allocates it on the sound player 0x800450D8 (alSndpAllocate with the ALSound pointer at *0x8004512C + 16 +
// 4 x sound) and stores the id it gets (-1 when none is free) in +0.
void voice_sound_alloc(u32 voice, s32 sound) {
    if (!(sound < mem_s32(0x80045130)))  // the number of sounds
        return;
    if (mem_s16(voice + 0) != -1)
        return;
    u32 bank = mem_u32(0x8004512C);  // the sound bank / instrument: ALSound pointers from +16
    s16 id = func_80016880(0x800450D8, mem_u32(bank + 4u * (u32)sound + 16));
    mem_w16(voice + 0, (u16)id);
}

// N64 0x80004248: releases a sound voice's sound. A voice record (12 bytes, in RDRAM) holds: +0 s16 sound id
// (-1 = none), +2 s16 volume (bit 15 ignored), +4 f32 pitch, +8 u8 pan, +9 u8 fx mix, +10 u8 priority. With a
// sound, hands its id back (sound_release_send, which posts it to the message queue at 0x80047798) and marks the voice
// empty (+0 = -1).
void voice_sound_release(u32 voice) {
    s16 id = mem_s16(voice + 0);
    if (id != -1) {
        sound_release_send(id);
        mem_w16(voice + 0, (u16)-1);
    }
}

// N64 0x80004290: pushes a voice's settings into the sound player at 0x800450D8 (libaudio alSndp*): selects the
// voice's sound, then sets its priority (+10), fx mix (+9), pitch (+4, f32), pan (+8) and volume. The volume is
// (+2 & 0x7FFF) scaled by the master sound volume (s8 at 0x8002D2D8, set by sfx_master_volume_set) / 160. Nothing for an
// empty voice (+0 == -1).
void voice_params_apply(u32 voice) {
    const u32 sndp = 0x800450D8;  // the game's libaudio sound player (ALSndPlayer) in RDRAM
    s16 id = mem_s16(voice + 0);
    if (id == -1)
        return;
    func_800167A0(sndp, id);                                  // select the sound
    func_80016920(sndp, mem_s16(voice + 0), mem_u8(voice + 10)); // priority (re-reads +0)
    func_80016950(sndp, mem_u8(voice + 9));                   // fx mix
    func_800169B0(sndp, mem_f32(voice + 4));                  // pitch (passed by its bits in a1)
    func_80016A10(sndp, mem_u8(voice + 8));                   // pan
    u32 vol = (u32)(mem_s16(voice + 2) & 0x7FFF);
    s32 master = (s32)mem_s8(0x8002D2D8);  // s8: master sound volume
    // multu, low word; then signed div by the constant 160 (no divide checks in the asm)
    s32 scaled = (s32)(vol * (u32)master);
    func_80016A70(sndp, (s16)(scaled / 160));
}

// N64 0x80004348: applies a voice's settings (voice_params_apply) and, if it has a sound, starts it playing
// (func_80016AD0 on the sound player at 0x800450D8: alSndpPlay).
void voice_play(u32 voice) {
    voice_params_apply(voice);
    if (mem_s16(voice + 0) != -1)
        func_80016AD0(0x800450D8);  // sound player
}

// N64 0x80004388: stops a voice: with a sound (+0 != -1) selects it on the sound player at 0x800450D8 and stops it
// (func_800167E0: alSndpStop), then clears the voice's volume (+2 = 0).
void voice_stop(u32 voice) {
    s16 id = mem_s16(voice + 0);
    if (id != -1) {
        func_800167A0(0x800450D8, id);  // sound player: select the sound
        func_800167E0(0x800450D8);      // stop it
        mem_w16(voice + 2, 0);
    }
}

// N64 0x8000441C: sets the master sound volume (s8 at 0x8002D2D8, read by voice_params_apply) when value is not negative.
void sfx_master_volume_set(s8 value) {
    if (value >= 0)
        mem_w8(0x8002D2D8, (u8)value);  // s8: master sound volume
}

// N64 0x80005A58: resets all four ports' rumble: no request (0x80047B14[i] = 0), re-init flag = mode
// (0x80047B18[i]), state -1 (0x80047B1C[i]) so pads_read sends stop commands. Unrolled in the original, decomp by
// decomp, in this order.
void rumble_reset(s32 mode) {
    for (u32 i = 0; i < 4; i++) {
        mem_w8(0x80047B14 + i, 0);        // s8[4]: rumble requested (No Mercy RUMBLE_REQ)
        mem_w8(0x80047B18 + i, (u8)mode); // s8[4]: re-init flag (No Mercy RUMBLE_INIT); A_PAD_HELD_BY_ID's base
        mem_w8(0x80047B1C + i, (u8)-1);   // s8[4]: rumble state (No Mercy RUMBLE_STATE)
    }
}

// N64 0x80006584: loads the part's texture and palette files (texture_load), then builds its texture display list
// with material_dl_build(part, 1) (texture_load_bind passes 0).
void texture_load_bind_scenery(u32 part, s16 tex_file, s16 pal_file) {
    texture_load(part, tex_file, pal_file);
    material_dl_build(part, 1);
}

// N64 0x80006934: stores the three floats x, y, z at `out` (+0, +4, +8): a vec3 set.
void vec3_set(u32 out, f32 x, f32 y, f32 z) {
    mem_wf32(out + 0, x);
    mem_wf32(out + 4, y);
    mem_wf32(out + 8, z);
}

// N64 0x80009B14: frees the animation data: the metadata (anim_table_free), the four slots' stream buffers and
// the animation header table, clearing the header pointer.
void anim_system_free() {
    anim_table_free();
    u32 p = A_ANIM_STREAM_BUF;
    do {
        heap_free(mem_u32(p));
        p += 4;
    } while (p != A_ANIM_STREAM);
    // ? The buffer pointers are not cleared; the one store after the loop lands one past the array, on
    //   g_anim_stream[0] +0x00 (0x80047BE8). Looks like a `buf[i] = NULL;` outside the loop's braces in the
    //   source. Kept literally.
    mem_w32(p, 0);
    heap_free(mem_u32(A_ANIM_HEADERS));
    mem_w32(A_ANIM_HEADERS, 0);
}

// N64 0x80009CA4: sets model slot `slot`'s animation stream scale matrix (g_anim_stream[slot] +0x18) to a
// uniform guScaleF by the slot's body scale (model_size_scale).
void model_scale_apply(s16 slot) {
    const f32 scale = model_size_scale(slot);
    // The original builds the matrix straight into RDRAM; mtx_scale takes a host matrix, so it is built
    // in a temporary and copied out (mtx_scale only stores: mtx_identity writes all 16 floats, then the
    // diagonal is set).
    f32 m[16];
    mtx_scale(m, scale, scale, scale);
    const u32 dst = A_ANIM_STREAM + 0x8Cu * (u32)(s32)slot + 0x18;
    for (u32 k = 0; k < 16; k++)
        mem_wf32(dst + 4 * k, m[k]);
}

// N64 0x8000B844: lets go of every rope limb (0-7) of model slot `slot`: rope_release for each.
// No Mercy: ropes_release_all (0x80013EB0), a missed pairing. No difference found.
void ropes_release_all(s16 slot) {
    for (s32 limb = 0; limb < 8; limb++)
        rope_release(slot, (s16)limb);
}

// N64 0x8000B8B0: the body scale of the wrestler loaded in model slot `slot`: the roster entry
// (g_model_roster, group << 8 | index + 1) and costume (g_model_costume) pick the costume record in
// g_costume_tables; bits 12-14 of its first s16 index the f32 table at 0x8002E5B0 (1.0, 0.98, 1.02, 1.04, 1.03).
f32 model_size_scale(s16 slot) {
    const s32 roster = mem_s16(A_MODEL_ROSTER + 2u * (u32)(s32)slot);
    const u32 group = (u32)(roster >> 8) & 0x1F;
    const u32 index = (u32)(roster - 1) & 0x1F;
    const u32 list = mem_u32(mem_u32(A_COSTUME_TABLES + 4 * group) + 4 * index);  // the wrestler's costume list
    const s32 costume = mem_s16(A_MODEL_COSTUME + 2u * (u32)(s32)slot);
    const u32 rec = mem_u32(list + 4u * (u32)costume);
    const s32 bits = mem_s16(rec);
    const u32 kind = (u32)(bits & 0x7000) >> 12;
    return mem_f32(0x8002E5B0u + 4 * kind);  // f32[5]: body scale by kind (only 5 entries are floats)
}

// N64 0x8000B950: the number of costumes of roster entry `roster` (group << 8 | index + 1): the length of its
// 0-terminated list in g_costume_tables.
s16 costume_count(s32 roster) {
    const u32 group = (u32)(roster >> 8) & 0x1F;
    const u32 index = (u32)(roster - 1) & 0x1F;
    u32 p = mem_u32(mem_u32(A_COSTUME_TABLES + 4 * group) + 4 * index);
    s32 count = 0;
    if (mem_u32(p) != 0) {
        do {
            count++;
            p += 4;
        } while (mem_u32(p) != 0);
    }
    return (s16)count;
}

// N64 0x8000B9D0: returns 0 whatever it is given (an emptied-out function).
s32 costume_variant_count(s32 arg) {
    (void)arg;
    return 0;
}

// N64 0x8000BA20: swaps in model slot `slot`'s alternate look (the AltLook power-out), when the slot has one
// loaded (s8 at 0x800574E0[slot]): copies the 0x200 bytes at 0x80051630[slot].+4 over mesh part 5's +0x1C
// buffer and the 0x808 bytes at 0x80051630[slot].+0 over its +0x18 texture, a word at a time.
void model_alt_look_apply(s16 slot) {
    if (mem_s8(0x800574E0u + (u32)(s32)slot) == 0)  // s8[4]: slot has alternate-look data
        return;
    const u32 alt = 0x80051630u + 8u * (u32)(s32)slot;            // u32[4][2]: alternate-look texture, second block
    const u32 part = A_MESH_PARTS + 0x398u * (u32)(s32)slot;      // the slot's 23 mesh part records (0x28 each)
    u32 src = mem_u32(alt + 4);
    u32 dst = mem_u32(part + 0xE4);  // part 5 +0x1C
    for (u32 i = 0; i < 64; i++) {   // 64 x 8 bytes
        mem_w32(dst + 0, mem_u32(src + 0));
        mem_w32(dst + 4, mem_u32(src + 4));
        src += 8;
        dst += 8;
    }
    src = mem_u32(alt + 0);
    dst = mem_u32(part + 0xE0);  // part 5 +0x18 (texture)
    // 257 x 8 bytes: one, then 64 unrolled groups of four (the original's load / store order within a group
    // differs, which only matters if the two areas overlap).
    for (u32 i = 0; i < 257; i++) {
        mem_w32(dst + 0, mem_u32(src + 0));
        mem_w32(dst + 4, mem_u32(src + 4));
        src += 8;
        dst += 8;
    }
}

// N64 0x8000BB24: does nothing: wrestler_model_load and model_reload pass it the slot and their three byte arguments, and it
// only spills them to the caller's argument area.
void model_load_nop(s16 slot, s8 a1, s8 a2, s8 a3) {
    (void)slot;
    (void)a1;
    (void)a2;
    (void)a3;
}

// N64 0x8000BB54: binds a texture to a model node: texture_load_bind(node, a1, a2). The fourth (s16) and fifth
// (stack) arguments model_load_textures passes are spilled and never read.
void texture_load_bind_s16(u32 node, s16 a1, s16 a2, s16 a3, s32 a4) {
    (void)a3;
    (void)a4;
    texture_load_bind(node, a1, a2);
}

// N64 0x8000C770: frees model slot `slot`'s loaded parts: node_buffers_free on each of its 23 render nodes
// (g_model_nodes, 0xDC each) with its mesh part record (g_mesh_parts, 0x28 each); then, when the slot's byte
// 0x800574E0[slot] is 1, ptr_pair_free on its pointer pair at 0x80051630 + 8 * slot.
void model_nodes_free(s16 slot) {
    s32 s = slot;
    u32 node = A_MODEL_NODES + 5060u * (u32)s;
    u32 part = A_MESH_PARTS + 920u * (u32)s;
    for (s32 k = 0; k < 23; k++) {
        node_buffers_free(node, part);
        node += 220;
        part += 40;
    }
    if (mem_s8(0x800574E0u + (u32)s) == 1)        // s8[4] per slot (wrestler_model_load zeroes it)
        ptr_pair_free(0x80051630u + 8u * (u32)s);  // per-slot pointer pair
}

// N64 0x8000CD08: reloads model slot `slot` with roster entry `roster`, costume `costume` and variant `a3` into
// the nodes it already has: the same record keeping as wrestler_model_load, then frees and rebuilds the parts. The
// textures are not loaded here (model_reload_textures does that, one half per call).
// - Clamps the costume to costume_count's count and the variant to costume_variant_count's (always 0) and records the three
//   (g_model_roster, g_model_costume, 0x800574D8).
// - model_load_nop (empty) with the three byte arguments.
// - Frees and clears the slot's 23 non-null heap words at 0x800574E8 + 92 * slot.
// - model_nodes_free (frees the parts), model_build_nodes, model_part_bounds, model_scale_apply.
void model_reload(s16 slot, s16 roster, s16 costume, s16 a3, s8 a4, s8 a5, s8 a6) {
    if (!(costume < costume_count(roster)))
        costume = 0;
    if (!(a3 < costume_variant_count(roster)))
        a3 = 0;
    s32 s = slot;
    mem_w16(A_MODEL_ROSTER + 2u * (u32)s, (u16)roster);
    mem_w16(A_MODEL_COSTUME + 2u * (u32)s, (u16)costume);
    mem_w16(0x800574D8u + 2u * (u32)s, (u16)a3);  // s16[4] variant per slot
    model_load_nop(slot, a4, a5, a6);
    u32 word = 0x800574E8u + 92u * (u32)s;  // u32[4][23] heap blocks per slot
    for (s32 k = 0; k < 23; k++) {
        u32 p = mem_u32(word);
        if (p != 0) {
            heap_free(p);
            mem_w32(word, 0);
        }
        word += 4;
    }
    model_nodes_free(slot);
    model_build_nodes(slot);
    model_part_bounds(slot);
    model_scale_apply(slot);
}

// N64 0x8000CE84: loads one half of model slot `slot`'s textures: model_load_textures(slot, half).
void model_reload_textures(s16 slot, s16 half) {
    model_load_textures(slot, half);
}

// N64 0x8000D66C: fills a 12-byte sound voice record in RDRAM for sound `sound`: volume percent `volume` and pitch
// percent `pitch` (sfx_play passes 100).
// - +2 s16 volume: volume / 100 (in f64, back to f32) x the master sound volume (audio_base_volume_get, s16 at
//   0x8002D2D0), capped at 32767.0 and truncated.
// - +4 f32 pitch: the sound's base pitch (f32 table 0x8002D4B4, by sound) x pitch / 100, in f64.
// - +8 byte 64 (pan centre), +9 byte 0, +10 byte 5.
void sound_voice_setup(u32 voice, s16 sound, u8 volume, u8 pitch) {
    // cvt.s.w of the byte (the original's unsigned-convert fix-up for a negative word never fires on a byte).
    f32 vol_pct = (f32)(s32)volume;
    f32 vol = (f32)((f64)vol_pct / 100.0);
    s16 master = audio_base_volume_get();
    vol = vol * (f32)(s32)master;
    if (32767.0f < vol)  // f32 at 0x80033FE0
        vol = 32767.0f;
    f32 pitch_pct = (f32)(s32)pitch;
    f64 pitch_scale = (f64)pitch_pct / 100.0;
    f32 base = mem_f32(0x8002D4B4u + 4u * (u32)(s32)sound);  // f32 per sound: base pitch; sound not checked
    mem_w8(voice + 8, 64);
    mem_w8(voice + 9, 0);
    mem_w8(voice + 10, 5);
    mem_w16(voice + 2, (u16)(s32)vol);  // trunc.w.s
    mem_wf32(voice + 4, (f32)((f64)base * pitch_scale));
}

// N64 0x8000DCBC: stops the most recently started of the three voices in the ring at 0x8005748C (12 bytes each;
// s32 next index at 0x80057488): from the entry before the next index, walking back with wrap 0 -> 2, the first
// whose +2 (volume) is nonzero; if the walk comes back to the next index, that entry is stopped whatever its +2.
// The argument is spilled and never read.
void crowd_sound_stop_last(s32 value) {
    (void)value;
    s32 next = mem_s32(0x80057488);  // s32: ring's next index
    s32 i = next - 1;
    u32 entry;
    for (;;) {
        if (i < 0)
            i = 2;
        entry = 0x80057488u + (u32)i * 12u;  // multu: voice i is entry + 4
        if (mem_s16(entry + 6) != 0)
            break;
        if (i == next)
            break;
        i--;
    }
    voice_stop(entry + 4);
}

// N64 0x8000DD24: initialises model slot `slot`'s three voice records (0x800573C0 + 40 * slot + 4, 12 bytes each)
// with voice_init, then zeroes the record's first word.
void slot_voices_init(s16 slot) {
    s32 s = slot;
    u32 voice = 0x800573C0u + 40u * (u32)s + 4;  // u8[4][40]: per-slot sound record, word + 3 voices
    for (s32 k = 0; k < 3; k++) {
        voice_init(voice);
        voice += 12;
    }
    mem_w32(0x800573C0u + 40u * (u32)s, 0);
}

// N64 0x8000DDAC: stops model slot `slot`'s three voices (0x800573C0 + 40 * slot + 4, 12 bytes each) with
// voice_sound_release.
void slot_voices_free(s16 slot) {
    s32 s = slot;
    u32 voice = 0x800573C0u + 40u * (u32)s + 4;
    for (s32 k = 0; k < 3; k++) {
        voice_sound_release(voice);
        voice += 12;
    }
}

// N64 0x8000E180: counts down the s16 timer at 0x80032B68 when it is positive; when it reaches 0 it clears the s16
// at 0x80032B64. Returns the s16 at 0x80032B64.
s16 crowd_reaction_tick() {
    s16 t = mem_s16(0x80032B68);  // s16 countdown
    if (t > 0) {
        mem_w16(0x80032B68, (u16)(t - 1));
        if (mem_s16(0x80032B68) == 0)
            mem_w16(0x80032B64, 0);
    }
    return mem_s16(0x80032B64);  // s16 value held while the countdown runs
}

// N64 0x8000E218: per-frame music change to track `track` (0-19, 0 = silence), fading the current one out over
// `fade` steps (at least 2).
// - Nothing for a track >= 20 or the track already playing (s16 0x80032B74).
// - On a new request (track != the pending one, s16 0x80032B78): the start volume (f32 0x8004B8B0) and current
//   volume (f32 0x8004B8B4) become music_option_volume(), the step (f32 0x8004B8B8) (volume - 20) / fade, at
//   least 1.0 (compared in f64); the track becomes the pending one.
// - While the sequence player is playing (music_seq_state nonzero): steps the volume down, sets it
//   (music_volume_set), and below 27.0 stops the sequence (music_stop).
// - Once stopped: sets the start volume, records the track as playing and starts sequence track - 1
//   (music_song_start) unless the track is 0.
void music_update(s16 track, s16 fade) {
    if (!(track < 20))
        return;
    if (fade < 2)
        fade = 2;
    if (track == mem_s16(0x80032B74))  // s16: track playing
        return;
    if (track != mem_s16(0x80032B78)) {  // s16: track pending
        f32 vol = (f32)music_option_volume();
        mem_wf32(0x8004B8B0, vol);  // f32: fade start volume
        mem_wf32(0x8004B8B4, vol);  // f32: fade current volume
        f32 step = (vol - 20.0f) / (f32)(s32)fade;
        mem_wf32(0x8004B8B8, step);  // f32: fade step
        if ((f64)step < 1.0) {
            step = 1.0f;
            mem_wf32(0x8004B8B8, step);
        }
        mem_w16(0x80032B78, (u16)track);
    }
    if (music_seq_state() != 0) {
        f32 cur = mem_f32(0x8004B8B4) - mem_f32(0x8004B8B8);
        mem_wf32(0x8004B8B4, cur);
        music_volume_set((s8)(s32)cur);  // trunc.w.s, low byte sign-extended
        if (mem_f32(0x8004B8B4) < 27.0f)
            music_stop();
        return;
    }
    music_volume_set((s8)(s32)mem_f32(0x8004B8B0));  // trunc.w.s, low byte sign-extended
    mem_w16(0x80032B74, (u16)track);
    if (track != 0)
        music_song_start(track - 1);
}

// N64 0x8000E3BC: zeroes the 20 bytes 0x80057658-0x8005766B (four 4-byte records then four bytes; probably the rumble
// pattern state rumble_patterns_stop / _update use, unconfirmed),
// in the original's order: each record's four bytes, then that index's byte at 0x80057668.
void rumble_patterns_clear() {
    for (u32 k = 0; k < 4; k++) {
        mem_w8(0x80057658u + 4 * k + 0, 0);  // u8[4][4]
        mem_w8(0x80057658u + 4 * k + 1, 0);
        mem_w8(0x80057658u + 4 * k + 2, 0);
        mem_w8(0x80057658u + 4 * k + 3, 0);
        mem_w8(0x80057668u + k, 0);          // u8[4]
    }
}

// N64 0x80010F74: fills the u32 table 0x80058810 (4 words, one per diagonal quadrant; weapons_draw /
// shadow_node_place read it) with 5 or 0: for each quadrant two apron corners (+-280, 0, +-280) are compared by
// view_x_less (a projected-depth test against the camera terms at 0x80042C80); 5 when it returns nonzero.
// - Quadrant 0: a = (280, 0, 280), b = (280, 0, -280); 1: a = (-280, 0, 280), b = (280, 0, 280);
//   2: a = (280, 0, -280), b = (-280, 0, -280); 3: a = (-280, 0, -280), b = (-280, 0, 280).
// - a is the stack vector sp+100, b sp+88; their y (0) is set once before the loop.
void barrier_update() {
    f32 a[3];  // sp+100
    f32 b[3];  // sp+88
    b[1] = 0.0f;
    a[1] = 0.0f;
    u32 table = 0x80058810;  // u32[4]: per-quadrant value for render node byte +0x18
    for (s32 q = 0; q != 4; q++, table += 4) {
        if (q == 0) {
            b[0] = 280.0f;
            b[2] = -280.0f;
            a[0] = 280.0f;
            a[2] = 280.0f;
        } else if (q == 1) {
            b[0] = 280.0f;
            b[2] = 280.0f;
            a[0] = -280.0f;
            a[2] = 280.0f;
        } else if (q == 2) {
            b[0] = -280.0f;
            b[2] = -280.0f;
            a[0] = 280.0f;
            a[2] = -280.0f;
        } else {
            b[0] = -280.0f;
            b[2] = 280.0f;
            a[0] = -280.0f;
            a[2] = -280.0f;
        }
        if (view_x_less(a, b) != 0)
            mem_w32(table, 5);
        else
            mem_w32(table, 0);
    }
}

// N64 0x80027060: the index of 1-byte char c in the char table (0x800348B8 with kind 0x100, the big font; else
// 0x80034850), a 0-ended byte string; 0 when absent (the same as index 0). The first entry is compared before the
// end test.
s32 charset_index(u8 c, u32 kind) {
    u32 t = (kind & 0x100) ? 0x800348B8u : 0x80034850u;  // big / small font char tables
    s32 i = 0;
    u8 e = mem_u8(t);
    do {
        if (c == e)
            return i;
        e = mem_u8(t + 1);
        i++;
        t++;
    } while (e != 0);
    return 0;
}

// N64 0x800274D0: clears a string-pool buffer: its two key words (+128, +132) and its first byte.
void text_buf_free(u32 buf) {
    mem_w32(buf + 128, 0);
    mem_w32(buf + 132, 0);
    mem_w8(buf + 0, 0);
}

// N64 0x800274E8: the byte offset of the 2-byte char at ch in the 2-byte char table (0x80034A00 with kind 0x100,
// else 0x8003491C; pairs ended by a 0 first byte, the first entry compared even if it is the end), or -1.
s32 text_char_find(u32 ch, u32 kind) {
    u32 t = (kind & 0x100) ? 0x80034A00u : 0x8003491Cu;  // big / small 2-byte char tables
    s32 off = 0;
    u8 second = mem_u8(ch + 1);
    u8 next;
    do {
        if (second == mem_u8(t + 1) && mem_u8(ch + 0) == mem_u8(t + 0))
            return off;
        next = mem_u8(t + 2);
        off += 2;
        t += 2;
    } while (next != 0);
    return -1;
}

// N64 0x80027584: the glyph of the char at ch. A 1-byte char (bit 7 clear): charset_index's index x 2; a 2-byte
// char: text_char_find's byte offset. Big font (kind 0x100): *0x80062080 + n x 36 (72-byte glyphs), else
// *0x8006207C + n x 15 (30-byte glyphs). A negative n (2-byte char not found) gives the fallback glyph 0x80034B40
// (big) or 0x80034B20.
u32 glyph_get(u32 ch, u32 kind) {
    u8 c = mem_u8(ch);
    s32 n;
    if (!(c & 0x80))
        n = charset_index(c, kind) << 1;
    else
        n = text_char_find(ch, kind);
    if (n < 0)
        return (kind & 0x100) ? 0x80034B40u : 0x80034B20u;  // fallback glyphs
    if (kind & 0x100)
        return mem_u32(0x80062080) + (u32)(n * 36);  // u32: big font glyph base
    return mem_u32(0x8006207C) + (u32)(n * 15);  // u32: small font glyph base
}

// N64 0x80027630: the advance of the char at ch in pixels. Fixed width (kind 0x80): 24 big (0x100) / 14. Else 4 with
// no glyph; big: header bytes 1 - 0 + 1; small: header byte 1's nibbles (left high, right low), right - left + 1,
// 4 when right < left.
s32 glyph_width(u32 ch, u32 kind) {
    if (kind & 0x80) {
        if (kind & 0x100)
            return 24;
        return 14;
    }
    u32 g = glyph_get(ch, kind);
    if (g == 0)
        return 4;
    if (kind & 0x100) {
        s32 left = mem_u8(g + 0);
        s32 right = mem_u8(g + 1);
        return right - left + 1;
    }
    u8 b = mem_u8(g + 1);
    s32 left = (b & 0xF0) >> 4;
    s32 right = b & 0xF;
    if (right < left)
        return 4;
    return right - left + 1;
}

// N64 0x800276D4: a base-36 digit's value: '0'-'9' 0-9, 'a'-'z' and 'A'-'Z' 10-35, anything else 0.
s32 base36_digit(u8 c) {
    s32 v = c;
    if (v >= 48 && v < 58)
        return v - 48;
    if (v >= 97 && v < 123)
        return v - 87;
    if (v >= 65 && v < 91)
        return v - 55;
    return 0;
}

// N64 0x80027740: a text record's lookup key: zeroes the count (u16 +20) and the hash (u16 +22), then, unless the
// string word (+0) has bit 30 set (a number, not a pointer), adds each byte shifted left by (its index & 7) into the
// hash (16-bit), counting the bytes.
void text_key_hash(u32 text) {
    u32 s = mem_u32(text + 0);
    mem_w16(text + 20, 0);
    mem_w16(text + 22, 0);
    if (s & 0x40000000)
        return;
    u8 c = mem_u8(s);
    if (c == 0)
        return;
    do {
        u16 idx = mem_u16(text + 20);
        u16 sum = mem_u16(text + 22);
        s++;
        mem_w16(text + 22, (u16)(sum + ((u32)c << (idx & 7))));
        mem_w16(text + 20, (u16)(idx + 1));
        c = mem_u8(s);
    } while (c != 0);
}

// N64 0x8002779C: measures a text record's string (+0) for its bitmap: line height 24 (kind 0x100, big) or 14.
// Width counts only while "on" (on at the start; off at the start with kind 0x40).
// - '\n': when on, a new line (width 0, height + line height). '#d': when on, a gap of base-36 d pixels. '$x':
//   when on, 20. '@x': nothing (2 bytes). '<' / '>': on / off, only with kind 0x40. '{': on with kind 0x40, else
//   off. '}': off with kind 0x40, else on. Anything else: when on, glyph_width's advance; 2 bytes when bit 7 is
//   set, else 1.
// - +14 = height + 1, +16 = widest line + 1, +12 = widest + 2 (+16 big / +8 with kind 1); then +12 = (+12 + 16) &
//   0xFFF0 (the pitch) and +8 = pitch x height / 2 (the bitmap's bytes).
void text_measure(u32 text, u32 kind) {
    u32 s = mem_u32(text + 0);
    s32 line_w = 0;
    s32 max_w = 0;
    u32 big = kind & 0x100;
    s32 h = big ? 24 : 14;
    u32 toggles = kind & 0x40;
    s32 on = 1;
    if (toggles)
        on = 0;
    u8 c = mem_u8(s);
    while (c != 0) {
        u32 cur = c;
        bool other = false;
        if (c >= 124) {
            if (c == 125) {  // '}'
                on = toggles ? 0 : 1;
                s++;
            } else {
                other = true;
            }
        } else if (c >= 65) {
            if (c == 123) {  // '{'
                on = toggles ? 1 : 0;
                s++;
            } else {
                other = true;
            }
        } else {
            switch (c) {  // jump table 0x80035CC8 on c - 10
            case 10:  // '\n'
                if (on) {
                    line_w = 0;
                    if (big)
                        h += 24;
                    else
                        h += 14;
                }
                s++;
                break;
            case 35:  // '#': a gap of base-36 pixels
                if (on)
                    line_w += base36_digit(mem_u8(s + 1));
                s += 2;
                break;
            case 36:  // '$': 20 pixels
                if (on)
                    line_w += 20;
                s += 2;
                break;
            case 60:  // '<'
                if (toggles)
                    on = 1;
                s++;
                break;
            case 62:  // '>'
                if (toggles)
                    on = 0;
                s++;
                break;
            case 64:  // '@': a colour code, no width
                s += 2;
                break;
            default:
                other = true;
                break;
            }
        }
        if (other) {
            if (on) {
                line_w += glyph_width(s, kind);
                cur = mem_u8(s);
            }
            if (cur & 0x80)
                s += 2;
            else
                s += 1;
        }
        if (max_w < line_w)
            max_w = line_w;
        c = mem_u8(s);
    }
    mem_w16(text + 14, (u16)(h + 1));
    mem_w16(text + 16, (u16)(max_w + 1));
    mem_w16(text + 12, (u16)(max_w + 2));
    if (kind & 1) {
        s32 extra = big ? 16 : 8;
        mem_w16(text + 12, (u16)(mem_s16(text + 12) + extra));
    }
    s32 w = mem_s16(text + 12);
    s32 hh = mem_s16(text + 14);
    u32 padded = (u32)(w + 16);
    u32 pitch = padded & 0xFFF0;
    mem_w16(text + 12, (u16)padded);
    mem_w16(text + 12, (u16)pitch);
    s32 bytes = (s32)(pitch * (u32)hh);
    mem_w32(text + 8, (u32)(bytes / 2));  // the asm rounds toward zero (bgez / +1 / sra)
}

// N64 0x80027A28: the 4-bit colour nibble for a pixel at x, by the colour letter at 0x80062084: 'B' 14, 'G' 11,
// 'R' 7, 'Y' 8, else 15; in the low nibble for odd x, the high nibble (value << 4) for even x.
u8 text_color_nibble(s32 x) {
    u8 letter = mem_u8(0x80062084);  // u8: the current text colour letter
    u32 odd = x & 1;
    switch (letter) {
    case 66:  // 'B'
        return odd ? 14 : 224;
    case 71:  // 'G'
        return odd ? 11 : 176;
    case 82:  // 'R'
        return odd ? 7 : 112;
    case 89:  // 'Y'
        return odd ? 8 : 128;
    default:
        return odd ? 15 : 240;
    }
}

// N64 0x80027AF4: draws the glyph of the char at ch into a 4-bit bitmap (pitch pixels a row) with its left edge at
// x and top at y; returns its advance (4 with no glyph, or a small glyph with right < left). Pixels are plotted where
// the glyph's bit is CLEAR, ORed with text_color_nibble's nibble. Kind 0x10 steps x leftwards (mirrored).
// - Big (0x100): columns left..right-1 (header bytes 0 / 1; 0..23 fixed-width, 0x80) of rows 1-23, 24-bit rows from
//   glyph + 3.
// - Small: columns from header byte 1's nibbles (1..15 fixed-width) of rows 0-13, 16-bit rows from glyph + 2.
// - Returns right - left + 1.
s32 glyph_draw(u32 ch, u32 bitmap, s32 x, s32 y, s32 pitch, u32 kind) {
    u32 g = glyph_get(ch, kind);
    if (g == 0)
        return 4;
    s32 left, right;
    if (kind & 0x100) {
        if (kind & 0x80) {
            left = 0;
            right = 23;
        } else {
            left = mem_u8(g + 0);
            right = mem_u8(g + 1);
        }
        u32 rowp = g + 3;
        for (s32 row = 1; row != 24; row++, rowp += 3) {
            s32 col = left;
            s32 dx = 0;
            u32 bits = (u32)mem_u8(rowp + 2) + ((u32)mem_u8(rowp + 0) << 16) + ((u32)mem_u8(rowp + 1) << 8);
            if (col < right) {
                u32 mirror = kind & 0x10;
                do {
                    if (((u32)(0x800000 >> (col & 31)) & bits) == 0) {
                        s32 off = (s32)((u32)(y + row) * (u32)pitch);
                        s32 px = x + dx;
                        u32 line = (u32)(off / 2) + bitmap;  // the asm rounds toward zero
                        u8 nib = text_color_nibble(px);
                        u32 a = (u32)(px >> 1) + line;
                        mem_w8(a, (u8)(mem_u8(a) | nib));
                    }
                    col++;
                    if (mirror)
                        dx--;
                    else
                        dx++;
                } while (col != right);
            }
        }
        return right - left + 1;
    }
    if (kind & 0x80) {
        left = 1;
        right = 15;
    } else {
        u8 b = mem_u8(g + 1);
        left = (b & 0xF0) >> 4;
        right = b & 0xF;
        if (right < left)
            return 4;
    }
    u32 rowp = g + 2;
    for (s32 row = 0; row != 14; row++, rowp += 2) {
        s32 col = left;
        s32 dx = 0;
        u32 bits = (u32)mem_u8(rowp + 1) + ((u32)mem_u8(rowp + 0) << 8);
        if (col < right) {
            u32 mirror = kind & 0x10;
            do {
                if (((u32)(0x8000 >> (col & 31)) & bits) == 0) {
                    s32 off = (s32)((u32)(y + row) * (u32)pitch);
                    s32 px = x + dx;
                    u32 line = (u32)(off / 2) + bitmap;  // the asm rounds toward zero
                    u8 nib = text_color_nibble(px);
                    u32 a = (u32)(px >> 1) + line;
                    mem_w8(a, (u8)(mem_u8(a) | nib));
                }
                col++;
                if (mirror)
                    dx--;
                else
                    dx++;
            } while (col != right);
        }
    }
    return right - left + 1;
}

// N64 0x80027D9C: the address of big-digit glyph n: 256 bytes each from 0x80034B9C (4 bits per pixel, 16 bytes a
// row, 14 rows used by big_digit_draw).
u32 big_digit_glyph(s32 n) {
    return ((u32)n << 8) + 0x80034B9Cu;  // the big-digit glyphs
}

// N64 0x80027DB0: draws big digit `c` (a base-36 character, base36_digit; glyph digit + 1) into a 4-bit text bitmap
// at pixel (x, y), `pitch` pixels a row: 14 rows of 20 pixels, each glyph nibble ORed into the bitmap nibble of the
// same parity. Flags & 0x10 draws right to left. Returns the advance, always 20.
// - ? right to left (flags & 0x10) steps the glyph column down from 0, so `col < 20` stays true until the counter
//   wraps past INT32_MIN: the original walks about 2^31 pixels down memory. Translated literally (wrapping
//   arithmetic); text_render's '$' code reaches it whenever the text was made with kind & 0x10.
s32 big_digit_draw(u32 c, u32 bitmap, s32 x, s32 y, s32 pitch, u32 flags) {
    s32 digit = base36_digit(c & 0xFF);
    u32 glyph = big_digit_glyph(digit + 1);
    u32 rtl = flags & 0x10;
    s32 row_off = (s32)((u32)y * (u32)pitch);  // multu: the low word
    for (s32 row = 0; row != 14; row++) {
        s32 col = 0;       // glyph pixel
        s32 px = x;        // bitmap pixel
        u32 line = bitmap + (u32)(row_off / 2);
        do {
            u8 ink;
            if (col & 1) {
                u8 b = mem_u8(glyph + (u32)(col / 2)) & 0xF;  // the right pixel of the glyph byte
                ink = (px & 1) ? b : (u8)(b << 4);
            } else {
                u8 b = mem_u8(glyph + (u32)(col / 2)) & 0xF0;  // the left pixel
                ink = (px & 1) ? (u8)(b >> 4) : b;
            }
            u32 dst = line + (u32)(px >> 1);  // sra: rounds down
            mem_w8(dst, (u8)(mem_u8(dst) | ink));
            if (rtl != 0) {
                col = (s32)((u32)col - 1);
                px = (s32)((u32)px - 1);
            } else {
                col = (s32)((u32)col + 1);
                px = (s32)((u32)px + 1);
            }
        } while (col < 20);
        row_off = (s32)((u32)row_off + (u32)pitch);
        glyph += 16;
    }
    return 20;
}

// N64 0x80027F00: draws a text's string (+0) into its zeroed 4-bit bitmap (+4, pitch +12 pixels). Kind bits: 0x10
// right to left from x = +16; 0x20 bottom up, from y = (rows - 1) * pitch (? as the asm has it) and 14 up per line;
// 0x40 starts with drawing off. Colour byte 0x80062084 starts at 87. Codes: '\n' new line; "#c" moves the pen by
// base-36 digit c; "$c" big digit c (big_digit_draw); "@c" sets the colour byte to c; '<' / '{' (with 0x40) turn
// drawing on, '>' / '}' turn it off ('{' without 0x40 turns it off, '}' without 0x40 on); any other character is a
// glyph (glyph_draw), two bytes when its first byte has bit 0x80 (EUC-JP). While drawing is off the codes still
// consume their bytes but draw nothing and the pen does not move.
// - ? a '\n' while drawing is off does not reset x or move y.
void text_render(u32 text, u32 kind) {
    mem_w8(0x80062084, 87);  // u8: the current glyph colour (No Mercy's A_COLOUR)
    u32 off_mode = kind & 0x40;
    s32 draw = (off_mode != 0) ? 0 : 1;
    u32 rtl = kind & 0x10;
    u32 p = mem_u32(text + 0);
    s32 x = (rtl != 0) ? mem_s16(text + 16) : 0;
    u32 up = kind & 0x20;  // sp+68
    s32 y;
    if (up != 0)
        y = (s32)((u32)(mem_s16(text + 14) - 1) * (u32)mem_s16(text + 12));  // ? rows - 1 times the pitch
    else
        y = 0;
    u8 c = mem_u8(p);
    while (c != 0) {
        s32 adv = 0;
        switch (c) {
        case '\n':
            if (draw != 0) {
                x = (rtl != 0) ? mem_s16(text + 16) : 0;
                if (up != 0)
                    y -= 14;
                else
                    y += 14;
            }
            p += 1;
            break;
        case '<':
            if (off_mode != 0)
                draw = 1;
            p += 1;
            break;
        case '>':
            if (off_mode != 0)
                draw = 0;
            p += 1;
            break;
        case '{':
            draw = (off_mode != 0) ? 1 : 0;
            p += 1;
            break;
        case '}':
            draw = (off_mode != 0) ? 0 : 1;
            p += 1;
            break;
        case '#':
            if (draw != 0)
                adv = base36_digit(mem_u8(p + 1));
            p += 2;
            break;
        case '$':
            if (draw != 0)
                adv = big_digit_draw(mem_u8(p + 1), mem_u32(text + 4), x, y, mem_s16(text + 12), kind);
            p += 2;
            break;
        case '@':
            if (draw != 0)
                mem_w8(0x80062084, mem_u8(p + 1));  // the colour byte
            p += 2;
            break;
        default: {
            u8 first = c;
            if (draw != 0) {
                adv = glyph_draw(p, mem_u32(text + 4), x, y, mem_s16(text + 12), kind);
                first = mem_u8(p);  // reloaded after the call
            }
            p += (first & 0x80) ? 2 : 1;
            break;
        }
        }
        if (rtl == 0)
            x += adv;
        else
            x -= adv;
        c = mem_u8(p);
    }
}

// N64 0x80028194: counts the neighbours of bitmap byte (x, y) (x in bytes; `cur`'s low byte is the threshold
// colour) for the thicken passes. When the byte's left pixel is empty: +16 for each of the pixel above, below, to
// the left (previous byte's low nibble) and to the right (own low nibble) at or above the threshold's high / low
// nibble. When its right pixel is empty: +1 for each of above, below (low nibbles, against the threshold's low
// nibble), own high nibble and next byte's high nibble (against the threshold's high nibble). Neighbours off the
// bitmap read as 0. The byte's pitch is +12 / 2. Returns at most 64 + 4.
u32 text_outline_edge(u32 text, s32 x, s32 y, u32 cur) {
    s32 pitch = mem_s16(text + 12);  // pixels
    u32 col = mem_u32(text + 4) + (u32)x;
    u32 at = col + (u32)((s32)((u32)y * (u32)pitch) / 2);
    u8 self = mem_u8(at);
    u8 up = 0;
    if (y != 0)
        up = mem_u8(col + (u32)((s32)((u32)(y - 1) * (u32)pitch) / 2));
    u8 down = 0;
    if (y < mem_s16(text + 14) - 1)
        down = mem_u8(col + (u32)((s32)((u32)(y + 1) * (u32)pitch) / 2));
    u8 left = (x != 0) ? mem_u8(at - 1) : 0;
    u8 right = 0;
    if (x < pitch / 2 - 1)
        right = mem_u8(at + 1);
    u8 thr = (u8)cur;  // the low byte of the argument (lbu 15(sp))
    u32 n = 0;
    s32 self_hi = self & 0xF0;
    if (self_hi == 0) {
        s32 thr_hi = thr & 0xF0;
        if (!((up & 0xF0) < thr_hi))
            n = 16;
        if (!((down & 0xF0) < thr_hi))
            n = (n + 16) & 0xFF;
        s32 thr_lo = thr & 0xF;
        if (!((left & 0xF) < thr_lo))
            n = (n + 16) & 0xFF;
        if (!((self & 0xF) < thr_lo))
            n = (n + 16) & 0xFF;
    }
    if ((self & 0xF) == 0) {
        s32 thr_lo = thr & 0xF;
        s32 thr_hi = thr & 0xF0;
        if (!((up & 0xF) < thr_lo))
            n = (n + 1) & 0xFF;
        if (!((down & 0xF) < thr_lo))
            n = (n + 1) & 0xFF;
        if (!(self_hi < thr_hi))
            n = (n + 1) & 0xFF;
        if (!((right & 0xF0) < thr_hi))
            n = (n + 1) & 0xFF;
    }
    return n;
}

// N64 0x80028384: the unit suffix string for number flags & 0xF000 (EUC-JP): 0x1000 0x80035CA0 (a "points" kanji),
// 0x2000 0x80035CA4 (fullwidth '%'), 0x3000 0x80035CA8 ("bouts"), 0x4000 0x80035CAC ("wins"), 0x5000 0x80035CB0
// ("losses"), 0x6000 0x80035CB4 ("minutes"), 0x7000 0x80035CB8 (fullwidth "pts."); else 0x80035CC4 ("").
u32 number_suffix(u32 flags) {
    switch (flags & 0xF000) {
    case 0x1000: return 0x80035CA0;
    case 0x2000: return 0x80035CA4;
    case 0x3000: return 0x80035CA8;
    case 0x4000: return 0x80035CAC;
    case 0x5000: return 0x80035CB0;
    case 0x6000: return 0x80035CB4;
    case 0x7000: return 0x80035CB8;
    default: return 0x80035CC4;
    }
}

// N64 0x8002842C: the largest power of ten not above `value` (1 for value < 10); 10 at least in percent mode (flags
// & 0xF000 == 0x2000: the value is in tenths, at least "0.x").
s32 number_pow10(s32 value, u32 flags) {
    s32 p = 1;
    for (;;) {
        value = WT_DIV(value, 10);
        if (value <= 0)
            break;
        p = (s32)((u32)p * 10u);
    }
    if ((flags & 0xF000) == 0x2000 && p == 1)
        p = 10;
    return p;
}

// N64 0x8002849C: writes a number as text at `out`; returns the address of its end (the terminator). `value` is 20
// bits, bit 0x80000 its sign ('-' then the magnitude). Flags & 0xF000 == 0x2000: tenths, a '.' (0x80034B98) before
// the last digit; any flags & 0xF000: a unit suffix (number_suffix) appended with str_copy. Digits from 0x80034B88.
u32 number_format(u32 out, u32 value, u32 flags) {
    u32 fl = flags & 0xFFFF;
    s32 v = (s32)value;
    if ((s32)(value << 12) < 0) {
        v = (s32)((0u - value) & 0x000FFFFF);
        mem_w8(out, '-');
        out += 1;
    }
    s32 div = number_pow10(v, fl);
    if (div != 0) {
        do {
            s32 q = WT_DIV(v, div);
            s32 d = WT_REM(q, 10);
            u32 digit = 0x80034B88u + (u32)d;  // "0123456789ABCDEF"
            if (div < 10 && (fl & 0xF000) == 0x2000) {
                mem_w8(out, mem_u8(0x80034B98));  // '.'
                out += 1;
            }
            div = WT_DIV(div, 10);
            u8 ch = mem_u8(digit);
            mem_w8(out + 1, 0);
            out += 1;
            mem_w8(out - 1, ch);
        } while (div != 0);
    }
    if ((fl & 0xF000) != 0)
        out = str_copy(out, number_suffix(fl));
    return out;
}

// N64 0x800287EC: a thicken pass (text_create kind & 2): every byte of the bitmap (in order, in place) whose left
// pixel has at least three full-ink (15) neighbours (text_outline_edge with threshold 255: high count >= 48) gets 3 ORed
// into its left pixel, and likewise 3 into its right pixel for three or more full right-pixel neighbours.
void text_thicken(u32 text) {
    for (s32 row = 0; row < mem_s16(text + 14); row++) {
        for (s32 col = 0; col < mem_s16(text + 12) / 2; col++) {
            u8 b = mem_u8(mem_u32(text + 4) + (u32)col +
                          (u32)((s32)((u32)row * (u32)mem_s16(text + 12)) / 2));
            u32 n = text_outline_edge(text, col, row, 255);
            if (!((s32)(n & 0xF0) < 33))
                b = (u8)(b | 0x30);
            if (!((s32)(n & 0xF) < 3))
                b = (u8)(b | 0x3);
            mem_w8(mem_u32(text + 4) + (u32)col + (u32)((s32)((u32)row * (u32)mem_s16(text + 12)) / 2), b);
        }
    }
}

// N64 0x8002891C: italics (text_create kind & 1): shifts each bitmap row right, in place, by (line height - row % line
// height - 1) / 4 pixels, line height 24 with kind & 0x100 else 14, so the top of each line leans right; the bytes
// uncovered on the left are cleared. Every row, from 0.
void text_italic(u32 text, u32 kind) {
    u32 tall = kind & 0x100;
    for (s32 row = 0; row < mem_s16(text + 14); row++) {
        s32 pitch_b = mem_s16(text + 12) / 2;  // bytes a row
        s32 off = (s32)((u32)row * (u32)mem_s16(text + 12));  // in pixels; halved below
        s32 d = pitch_b - 1;
        s32 shift;  // pixels
        if (tall != 0)
            shift = (23 - WT_REM(row, 24)) / 4;
        else
            shift = (13 - WT_REM(row, 14)) / 4;
        s32 bytes = shift / 2;
        u32 src = mem_u32(text + 4) + (u32)pitch_b - (u32)bytes + (u32)(off / 2) - 1;
        if (bytes < d) {
            u32 odd = (u32)shift & 1;
            do {
                s32 row_b = (s32)((u32)row * (u32)mem_s16(text + 12)) / 2;
                u32 bitmap = mem_u32(text + 4);
                u32 w;
                if (src == 0)  // ? the original tests the address against 0 (never true in practice)
                    w = mem_u8(src);
                else
                    w = ((u32)mem_u8(src - 1) << 8 | mem_u8(src)) & 0xFFFF;
                if (odd != 0)
                    mem_w8(bitmap + (u32)d + (u32)row_b, (u8)((s32)w >> 4));
                else
                    mem_w8(bitmap + (u32)d + (u32)row_b, (u8)w);
                d--;
                src--;
            } while (bytes < d);
        }
        while (d >= 0) {
            u32 at = mem_u32(text + 4) + (u32)d;
            d--;
            mem_w8(at + (u32)((s32)((u32)row * (u32)mem_s16(text + 12)) / 2), 0);
        }
    }
}

// N64 0x80028B1C: fills half-inked bytes (text_create kind & 4), walking the bitmap bytes in order: a byte (not the
// last of its row) whose right pixel is empty and whose next byte's left pixel is full ink (15) gets its right pixel
// set to 15; then a byte (not the first of its row) whose left pixel is empty and right pixel is 15 gets its left
// pixel set to 15 (reading the byte after the first step).
void text_bold(u32 text) {
    u32 p = mem_u32(text + 4);
    for (s32 row = 0; row < mem_s16(text + 14); row++) {
        for (s32 col = 0; col < mem_s16(text + 12) / 2; col++, p++) {
            if (col < mem_s16(text + 12) / 2 - 1) {
                u8 b = mem_u8(p);
                if ((b & 0xF) == 0 && (mem_u8(p + 1) & 0xF0) == 0xF0)
                    mem_w8(p, (u8)(b | 0xF));
            }
            if (col != 0) {
                u8 b = mem_u8(p);
                if ((b & 0xF0) == 0 && (b & 0xF) == 15)
                    mem_w8(p, (u8)(b | 0xF0));
            }
        }
    }
}

// N64 0x80028BF8: an outline pass (text_create kind & 8): every byte of the bitmap (in order, in place) whose left
// pixel is empty and has a neighbour of colour 2 or more (text_outline_edge with threshold 0x22) gets colour 1 there,
// and likewise for its right pixel.
void text_outline_pass(u32 text) {
    for (s32 row = 0; row < mem_s16(text + 14); row++) {
        for (s32 col = 0; col < mem_s16(text + 12) / 2; col++) {
            u8 b = mem_u8(mem_u32(text + 4) + (u32)col +
                          (u32)((s32)((u32)row * (u32)mem_s16(text + 12)) / 2));
            u32 n = text_outline_edge(text, col, row, 34);
            if ((n & 0xF0) != 0 && (b & 0xF0) == 0)
                b = (u8)(b | 0x10);
            if ((n & 0xF) != 0 && (b & 0xF) == 0)
                b = (u8)(b | 0x1);
            mem_w8(mem_u32(text + 4) + (u32)col + (u32)((s32)((u32)row * (u32)mem_s16(text + 12)) / 2), b);
        }
    }
}

// N64 0x80028D40: the text slot for (text, kind): builds a key record on the stack (+0 the string) and hashes it
// (text_key_hash: +20 length, +22 hash); returns the slot of the table *0x80062070 (128 slots of 24 bytes) whose
// string, kind (+18), hash and length all match, else the first free slot (string 0) with the key's length and hash
// stored, else 0.
// - ? the key record is the original's stack (sp+36, 24 bytes), which has no address here: a stand-in, as No
//   Mercy's text_slot_find uses (A_STK_KEY 0x807FE540). Its +18 is never written, as in the original.
u32 text_slot_find(u32 text, u32 kind) {
    const u32 key = 0x807FE540;  // stand-in for the stack key record
    mem_w32(key + 0, text);
    text_key_hash(key);
    u32 table = mem_u32(0x80062070);  // u32: the text table (No Mercy's A_TEXTS)
    u32 t = table;
    for (s32 i = 0; i < 128; i++, t += 24) {
        if (mem_u32(t + 0) == text && mem_u16(t + 18) == kind &&  // u16 vs the full a1
            mem_u16(key + 22) == mem_u16(t + 22) && mem_u16(key + 20) == mem_u16(t + 20))
            return t;
    }
    t = table;
    for (s32 i = 0; i < 128; i++, t += 24) {
        if (mem_u32(t + 0) == 0) {
            mem_w16(t + 20, mem_u16(key + 20));
            mem_w16(t + 22, mem_u16(key + 22));
            return t;
        }
    }
    return 0;
}

// N64 0x8002910C: sets up the text system's buffers: the 128-record text pool, the 2176-byte static text buffer,
// and files 1 and 2 (loaded into heap buffers of their unpacked size).
// - Allocates the text pool (3072 bytes, 128 records of 24 bytes, u32 0x80062070) and the static buffer (2176
//   bytes, u32 0x80062078: the buffer text_release recognises as not heap-owned).
// - Files 1 and 2: file_lookup for the unpacked size (info word 2), heap_alloc that much (u32 0x8006207C /
//   0x80062080) and file_read into it (file_read's info goes to a second, discarded stack record).
// - Clears word 0 (the buffer pointer) of every pool record.
// - Clears words +128 and +132 of the first 8 136-byte records of the static buffer (only 1088 of its 2176 bytes).
// - Clears u32 0x80062074.
void texts_init() {
    mem_w32(0x80062070, heap_alloc(3072));  // u32: text pool (128 x 24-byte records)
    mem_w32(0x80062078, heap_alloc(2176));  // u32: static text buffer
    u32 size_info[4];  // sp+52: file_lookup's record (+8 = unpacked size)
    u32 load_info[4];  // sp+36: file_read's record, not read afterwards
    file_lookup(size_info, 1);
    u32 file1 = heap_alloc(size_info[2]);
    mem_w32(0x8006207C, file1);  // u32: file 1's buffer
    file_read(load_info, 1, file1);
    file_lookup(size_info, 2);
    u32 file2 = heap_alloc(size_info[2]);
    mem_w32(0x80062080, file2);  // u32: file 2's buffer
    file_read(load_info, 2, file2);
    for (s32 off = 0; off < 3072; off += 24)
        mem_w32(mem_u32(0x80062070) + (u32)off, 0);  // record free
    // ? The loop covers 8 records of 136 bytes (the asm unrolls it four times: 544-byte steps up to 1088), though
    // the buffer holds 16.
    for (s32 off = 0; off < 1088; off += 136) {
        mem_w32(mem_u32(0x80062078) + (u32)off + 128, 0);
        mem_w32(mem_u32(0x80062078) + (u32)off + 132, 0);
    }
    mem_w32(0x80062074, 0);  // u32 beside the pool pointer
}

// N64 0x8002924C: frees the text system: releases every pool record still in use (word 0 set) with text_release,
// then frees file 1's and file 2's buffers, the static text buffer and the pool itself.
void texts_free() {
    for (s32 off = 0; off != 3072; off += 24) {
        u32 pool = mem_u32(0x80062070);  // u32: text pool
        if (mem_u32(pool + (u32)off) != 0)
            text_release((u32)off + pool);
    }
    heap_free(mem_u32(0x8006207C));  // file 1's buffer
    heap_free(mem_u32(0x80062080));  // file 2's buffer
    heap_free(mem_u32(0x80062078));  // static text buffer
    heap_free(mem_u32(0x80062070));  // text pool
}

// N64 0x800292E0: finds the record whose u16 id (+2) is `id` in the six lists of the table at 0x800372C8
// (16-byte entries: +0 u32 list of record pointers, +4 u32 count). Returns (list << 8) + index, or -1.
// - A list with count 0 is skipped. The id is compared as a full word against the zero-extended u16.
s32 roster_group_find(s32 id) {
    for (s32 group = 0; group != 6; group++) {
        u32 entry = 0x800372C8 + 16u * (u32)group;  // table of 6 {list, count, ...}
        u32 count = mem_u32(entry + 4);
        if (count == 0)
            continue;
        u32 slot = mem_u32(entry + 0);
        for (u32 i = 0; i < count; i++, slot += 4) {
            if ((u32)id == (u32)mem_u16(mem_u32(slot) + 2))
                return (s32)(((u32)group << 8) + i);
        }
    }
    return -1;
}

// N64 0x800293AC: the record for `id`: the pointer found by roster_group_find (list = bits 8+, index = low byte), or
// the default record at 0x8003734C when the id is not found.
u32 roster_record(s32 id) {
    s32 found = roster_group_find(id);
    if (found < 0)
        return 0x8003734C;  // default record
    u32 list = mem_u32(0x800372C8 + ((u32)(found >> 8) << 4));
    return mem_u32(list + (((u32)found & 0xFF) << 2));
}

// N64 0x80029544: the name text (+8 word) of the record for `roster` (roster_record). `costume` is stored to the
// caller's argument area and not used.
u32 roster_name_text(s32 roster, u32 costume) {
    (void)costume;
    return mem_u32(roster_record(roster) + 8);
}

// N64 0x80029568: same code as roster_name_text: the +8 word of the record for `roster`; `extra` is not used.
u32 roster_name_text_b(u32 roster, u32 extra) {
    (void)extra;
    return mem_u32(roster_record((s32)roster) + 8);
}

}  // namespace wt
