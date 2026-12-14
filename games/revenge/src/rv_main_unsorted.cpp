// rv_main_unsorted.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_unsorted.cpp; checked against the
// machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

namespace revenge {

// N64 0x80002BA0: clears the graphics thread's frame record (0x800467FC) and reset flag (0x80046800), then sets
// halfword +10 of both camera records to 1.
// No Mercy: gfx_frame_clear (0x80003044). Revenge also clears 0x80046800 and writes 1 to cam_a +10 and cam_b +10
// (No Mercy reads no arguments).
void gfx_frame_clear(u32 cam_a, u32 cam_b) {
    mem_w32(0x800467FC, 0);  // u32: frame record to draw (No Mercy A_GFX_FRAME)
    mem_w32(0x80046800, 0);  // u32: reset flag (set to 1 by gfx_sync_reset)
    mem_w16(cam_a + 10, 1);  // ? camera record halfword +10, meaning not traced
    mem_w16(cam_b + 10, 1);
}

// N64 0x8000337C: when song is nonzero, stops the current song (music_stop(0)) and starts `song`
// (func_8001381C), keeping its handle at 0x8002EED0. Returns the handle at 0x8002EED0 either way.
u32 music_song_start(u32 song) {
    if (song != 0) {
        music_stop(0);
        mem_w32(0x8002EED0, func_8001381C(song));  // u32: the current song's handle
    }
    return mem_u32(0x8002EED0);
}

// N64 0x800033C0: stops the current song (handle at 0x8002EED0) with `speed` (cut to s16) and clears the handle;
// nothing when there is none.
void music_stop(s32 speed) {
    u32 handle = mem_u32(0x8002EED0);  // u32: the current song's handle
    if (handle != 0) {
        func_80013CA4(handle, (s16)speed);
        mem_w32(0x8002EED0, 0);
    }
}

// N64 0x800033F8: 1 while anything in channel group 2 (songs?) is still playing (func_80013C24(2) nonzero), else 0.
s32 music_songs_playing() {
    return func_80013C24(2) != 0 ? 1 : 0;
}

// N64 0x80003418: sets the music volume: a negative volume does nothing; otherwise the halfword at 0x800482D8 =
// volume << 8, or (volume << 8) | 0xFF when that is nonzero, and the library's group 2 volume is set to it
// (func_800137F0(2, ...), re-read as s16).
void music_master_volume_set(s8 volume) {
    s32 v = volume;
    if (v < 0)
        return;
    s32 level = v << 8;
    mem_w16(0x800482D8, (u16)level);  // u16: music volume (high byte read back by 0x80003464)
    if (level != 0)
        mem_w16(0x800482D8, (u16)(level | 0xFF));
    func_800137F0(2, mem_s16(0x800482D8));
}

// N64 0x80003478: does nothing (jr ra).
void nullsub_1(s32 value) {
    (void)value;
}

// N64 0x80003A3C: atan2f(x, z) as the game uses it: the angle of (x, z) measured from +z. The arctangent (a
// continued fraction of 8 terms) is inlined twice, once per sign of x.
// No Mercy: atan2f_n64 (0x800055D8), which calls atanf_n64 (0x800054E0). Same arithmetic: the |t| > 1 tests are
// f32 compares here (f64 in No Mercy), and each term's numerator is (f32)(n * n) * t * t with n an integer, the
// denominator (f32)(2n + 1) + frac; all exact, so no numeric difference found.
// - x == 0: 0 when z >= 0 (compared in double), else pi (0x40490FDB).
// - t = z / x; |t| > 1: t = 1 / t and flip = sign; a = t / (frac + 1), then pi/2 - a or -pi/2 - a in double
//   (rounded to f32) when flipped.
// - x >= 0: (f32)(pi/2 - a); x < 0: (f32)-(a + pi/2), both in double.
// Static helper: the inlined arctangent (no N64 address of its own; both copies are the same code).
static f32 atan2f_n64(f32 t) {
    s32 flip;
    if (1.0f < t) {
        flip = 1;
        t = 1.0f / t;
    } else if (t < -1.0f) {
        flip = -1;
        t = 1.0f / t;
    } else {
        flip = 0;
    }
    f32 frac = 0.0f;
    s32 odd = 17;
    for (s32 n = 8; n > 0; n--) {
        f32 num = (f32)(n * n) * t;
        num = num * t;
        f32 den = (f32)odd + frac;
        odd -= 2;
        frac = num / den;
    }
    f32 result = t / (frac + 1.0f);
    if (flip > 0)
        return (f32)(1.5707963267948966 - (f64)result);   // 0x8003B0C0 / 0x8003B0D8
    if (flip < 0)
        return (f32)(-1.5707963267948966 - (f64)result);  // 0x8003B0C8 / 0x8003B0E0
    return result;
}

f32 atan2f_n64(f32 x, f32 z) {
    if ((f64)x == 0.0) {
        if (0.0 <= (f64)z)
            return 0.0f;
        return 3.14159274f;  // 0x40490FDB
    }
    f32 t = z / x;
    if (0.0 <= (f64)x)
        return (f32)(1.5707963267948966 - (f64)atan2f_n64(t));  // 0x8003B0D0
    return (f32)-((f64)atan2f_n64(t) + 1.5707963267948966);      // 0x8003B0E8
}

// N64 0x80005428: sets camera `cam`'s view with a roll of `angle` about the line of sight: the yaw of the view is
// atan2f_n64(eye_x - target_x, target_z - eye_z); up = (sin(angle) cos(yaw), cos(angle), sin(angle) sin(yaw)).
// Remembers the eye at 0x80048580, builds the projection (33 degrees, 4:3, near 100, far 4000, scale 1) into
// 0x80048500 and the view into 0x80048540, and hands both and the perspNorm to the camera.
// No Mercy: camera_view_build (0x8000E1D8; match_draw calls its no-horizon form, 0x8000E4BC). No horizon row and
// no view count here; the near / far planes are 100 / 4000 (No Mercy 16 / 8192); the target is not remembered.
// - The host matrices are copied into RDRAM after each gu* stub (the asm builds them in place at 0x80048500 /
//   0x80048540).
void camera_view_build(u32 cam, f32 angle, f32 eye_x, f32 eye_y, f32 eye_z, f32 target_x, f32 target_y, f32 target_z) {
    f32 yaw = atan2f_n64(eye_x - target_x, target_z - eye_z);  // f20
    f32 sin_roll = sinf_n64(angle);                               // f30
    f32 up_x = sin_roll * cosf_n64(yaw);                          // s2
    f32 up_z = sin_roll * sinf_n64(yaw);                          // f20
    f32 up_y = cosf_n64(angle);                                   // f30
    mem_wf32(0x80048580, eye_x);  // camera eye (No Mercy A_CAM_EYE)
    mem_wf32(0x80048584, eye_y);
    mem_wf32(0x80048588, eye_z);
    f32 proj[16];
    u16 persp_norm = 0;  // sp+40
    mtx_perspective(proj, &persp_norm, 33.0f, 1.33333337f, 100.0f, 4000.0f, 1.0f);
    for (u32 k = 0; k < 16; k++)
        mem_wf32(0x80048500 + 4 * k, proj[k]);  // projection matrix (No Mercy A_CAM_PROJ)
    f32 view[16];
    mtx_look_at(view, eye_x, eye_y, eye_z, target_x, target_y, target_z, up_x, up_y, up_z);
    for (u32 k = 0; k < 16; k++)
        mem_wf32(0x80048540 + 4 * k, view[k]);  // view matrix (No Mercy A_CAM_VIEW)
    camera_viewproj_set(cam, 0x80048500, 0x80048540);
    camera_persp_norm_set(cam, persp_norm);
}

// N64 0x800087DC: animation `anim`'s frame-event list, bytes 20-35 of its 36-byte record (A_ANIM_RECORDS; the
// first animation id is 3641 here).
// No Mercy: anim_events_ptr (0x80011D30). First animation id 3641 (No Mercy 11737).
u32 anim_events_ptr(s16 anim) {
    return mem_u32(A_ANIM_RECORDS) + 36 * (u32)(s32)anim - 36 * 3641u + 20;
}

// N64 0x80008AF0: frees the animation records (A_ANIM_RECORDS, then 0) and the four stream data buffers at
// 0x800485A0 (one u32 per slot), then stores 0 at 0x800485B0.
// No Mercy: anim_system_free (0x80011EE0). No keyframe-DMA wait, no morph buffers; the four buffers are freed
// without being cleared.
void anim_system_free() {
    heap_free(mem_u32(A_ANIM_RECORDS));
    mem_w32(A_ANIM_RECORDS, 0);
    u32 i = 0;
    do {
        heap_free(mem_u32(0x800485A0 + 4 * i));  // per-slot stream data (rv_model.cpp)
        i++;
    } while (i < 4);
    // ? the store comes after the loop with i = 4, so it clears 0x800485B0 (one past the four slots), not each
    // slot: looks like `buf[i] = 0` placed outside the loop in the source. Kept literally.
    mem_w32(0x800485A0 + 4 * i, 0);
}

// N64 0x80008C94: sets wrestler `slot`'s stream matrix (the 252-byte animation stream record at
// 0x800706A8 + 252 x slot, +0x1C) to a uniform scale by the roster entry's size (model_size_scale).
void model_scale_apply(s16 slot) {
    f32 scale = model_size_scale(slot);
    f32 m[16];
    // The original builds the matrix in place at 0x800706C4 + 252 x slot; guScaleF writes all 16 words, so the
    // host temporary is copied out whole.
    mtx_scale(m, scale, scale, scale);  // guScaleF (No Mercy's mtx_scale)
    const u32 dst = 0x800706C4u + 252u * (u32)(s32)slot;  // the stream record's +0x1C matrix
    for (u32 k = 0; k < 16; k++)
        mem_wf32(dst + 4 * k, m[k]);
}

// N64 0x8000B2B8: every limb (0-7) of wrestler `slot` that holds a rope lets go of it: rope_attach(slot, 0, side,
// rope) and the limb's rope byte back to -1.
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

// N64 0x8000B370: wrestler `slot`'s model scale: the roster word 0x8006A2A4[slot] (bank in bits 8-12, index in
// bits 0-4) picks the u16 0x80031998[bank][index - 1], whose bits 12-14 index the f32 table 0x800318C0.
f32 model_size_scale(s16 slot) {
    u32 name = mem_u16(0x8006A2A4u + 2u * (u32)(s32)slot);  // the slot's roster word
    u32 kinds = mem_u32(0x80031998u + ((name >> 6) & 0x7C));
    u32 entry = (u32)(s32)mem_s16(kinds + (((name & 0x1F) - 1) << 1));
    return mem_f32(0x800318C0u + ((entry & 0x7000) >> 10));
}

// N64 0x8000B3C4: wrestler `slot`'s roster word (0x8006A2A4 + 2 x slot).
s16 roster_name_id(s16 slot) {
    return mem_s16(0x8006A2A4u + 2u * (u32)(s32)slot);
}

// N64 0x8000B710: wrestler `slot`'s alternate-look byte (0x800706A4 + slot).
s8 wrestler_alt_look(s16 slot) {
    return mem_s8(0x800706A4u + (u32)(s32)slot);
}

// N64 0x8000B728: when wrestler `slot`'s alternate-look byte (0x800706A4) is set, copies the saved texture pair
// (0x80070458 + 8 x slot: texture, palette) back into part record 5 (0x80073EB0 + 1012 x slot + 220): the palette,
// u16 count 0x80073E90[slot] x 8 bytes, into its +28 buffer and 257 x 8 bytes of texture into its +24 buffer; then
// greys the palette when A_TLUT_GREYSCALE is 1.
void wrestler_alt_look_apply(s16 slot) {
    const s32 s = slot;
    if (mem_s8(0x800706A4u + (u32)s) == 0)
        return;
    const u32 part5 = 0x80073F8Cu + 1012u * (u32)s;   // the slot's part record 5
    const u32 count = 0x80073E90u + 2u * (u32)s;      // s16: the saved palette's length in 8-byte units
    {
        u32 from = mem_u32(0x8007045Cu + 8u * (u32)s);  // the saved palette
        u32 to = mem_u32(part5 + 28);
        if (mem_s16(count) != 0) {
            u32 i = 0;
            do {
                u32 w0 = mem_u32(from + 0);
                u32 w1 = mem_u32(from + 4);
                from += 8;
                mem_w32(to + 0, w0);
                mem_w32(to + 4, w1);
                i++;
                to += 8;
            } while (i < (u32)(s32)mem_s16(count));
        }
    }
    {
        u32 to = mem_u32(part5 + 24);
        u32 from = mem_u32(0x80070458u + 8u * (u32)s);  // the saved texture
        for (u32 i = 0; i < 257; i++) {
            u32 w0 = mem_u32(from + 0);
            u32 w1 = mem_u32(from + 4);
            from += 8;
            mem_w32(to + 0, w0);
            mem_w32(to + 4, w1);
            to += 8;
        }
    }
    if (mem_u16(A_TLUT_GREYSCALE) == 1)
        tlut_greyscale(mem_u32(part5 + 28), mem_u16(count));
}

// N64 0x8000B884: recolours the 16-colour palette at `tlut` (RDRAM) for wrestler `slot`'s part `idx` from the
// colour ramps of file 2641 (read into 0x800485F0, 16 u16 colours per ramp).
// - When the part's palette length (u16 0x8007C318[slot][idx]) is 17 or more, for the two masks t = 1, 2
//   (u16 0x80030860[t], shift s8 0x80030868[t], ramp s16 0x80075440[slot][t]): every colour c of the part's
//   source palette's second half (+32 + 2 x n, the source being the word 0x8007C438[slot][idx]) that has bits
//   only inside the mask and is 2 or more becomes, with a ramp below 15, ramp colour 15 - ((c & mask) >> shift
//   >> 1); with a ramp of 15 up, the first half's colour n.
// - When s16 0x8003086C[idx] is a file number: that file is read into 0x800485F0 and the first half's colours,
//   tested against mask 0, become ramp colour ((c & mask) >> shift >> 1) of ramp 0x80075440[slot][0].
// - Greys the 16 colours when A_TLUT_GREYSCALE is 1.
void part_palette_recolour(u32 tlut, s16 slot, s16 idx) {
    const s32 s = slot;
    u32 info[4];  // sp+16
    file_read(info, 2641, 0x800485F0u);  // the colour ramps
    if (mem_u16(0x8007C318u + (u32)(s * 46) + (u32)((s32)idx * 2)) >= 17) {  // A_GENERIC_MOVES+0x5A0: part palette lengths
        const u32 src_word = 0x8007C438u + (u32)(s * 92) + (u32)((s32)idx * 4);  // A_GENERIC_MOVES+0x6C0: part palettes
        for (u32 t = 1; t < 3; t++) {
            const u32 maskp = 0x80030860u + 2u * t;
            const u32 rampp = 0x80075440u + (u32)(s * 6) + 2u * t;
            u32 dst = tlut;
            for (u32 n = 0; n < 16; n++, dst += 2) {
                u32 src = mem_u32(src_word) + 2u * n;
                u32 colour = mem_u16(src + 32);
                u32 mask = mem_u16(maskp);
                if ((colour & ~mask) != 0)
                    continue;
                if (colour < 2)
                    continue;
                s32 ramp = mem_s16(rampp);
                if (ramp < 15) {
                    s32 shift = mem_s8(0x80030868u + t);
                    u32 level = (u32)((s32)(mask & colour) >> (shift & 31));
                    u32 col = 15u - (level >> 1);
                    mem_w16(dst, mem_u16(0x800485F0u + (((u32)ramp << 4) + col) * 2u));
                } else {
                    mem_w16(dst, mem_u16(src));
                }
            }
        }
    }
    s16 file = mem_s16(0x8003086Cu + 2u * (u32)(s32)idx);
    if (file != 0) {
        u32 info2[4];  // sp+32
        file_read(info2, (u16)file, 0x800485F0u);
        const u32 src_word = 0x8007C438u + (u32)(s * 92) + 4u * (u32)(s32)idx;
        u32 dst = tlut;
        for (u32 n = 0; n < 16; n++, dst += 2) {
            u32 colour = mem_u16(mem_u32(src_word) + 2u * n);
            u32 mask = mem_u16(0x80030860u);
            if ((colour & ~mask) != 0)
                continue;
            if (colour < 2)
                continue;
            s32 shift = mem_s8(0x80030868u);
            s32 ramp = mem_s16(0x80075440u + (u32)(s * 6));
            u32 level = (u32)((s32)(mask & colour) >> (shift & 31));
            mem_w16(dst, mem_u16(0x800485F0u + (((u32)ramp << 4) + (level >> 1)) * 2u));
        }
    }
    if (mem_u16(A_TLUT_GREYSCALE) == 1)
        tlut_greyscale(tlut, 16);
}

// N64 0x8000C848: paints colour `colour_index` (u16 0x80070B14[colour_index]) into the masks of wrestler `slot`'s
// part records 5, 4 and 3 (0x80073EB0 + 1012 x slot + 44 x part) with tex_paint_mask: masks 0x8003090C,
// 0x80030A0C, and for part 3 0x80030C0C when bit 0x80 of byte 0x80070450[slot] is set, else 0x80030B0C.
void wrestler_masks_paint_colour(s16 slot, s16 colour_index) {
    const u32 colour = mem_u16(0x80070B14u + (u32)((s32)colour_index * 2));
    const u32 parts = 1012u * (u32)(s32)slot;
    tex_paint_mask(0x80073F8Cu + parts, 0x8003090Cu, (u16)colour);  // part 5
    tex_paint_mask(0x80073F60u + parts, 0x80030A0Cu, (u16)colour);  // part 4
    if (mem_u8(0x80070450u + (u32)(s32)slot) & 0x80)
        tex_paint_mask(0x80073F34u + parts, 0x80030C0Cu, (u16)colour);  // part 3
    else
        tex_paint_mask(0x80073F34u + parts, 0x80030B0Cu, (u16)colour);
}

// N64 0x8000DC50: asks for the slot's model to be changed to `roster`. When the slot's model is loaded (step byte
// 0x800566E8[slot] < 0) and its model name id (0x800566E0[slot]) differs, stores the new id, restarts the load
// (step 0) and hides the slot's nodes (mode byte of node 1 | 0x80). Returns 1 while the slot is still loading
// (step >= 0), else 0.
u32 wrestler_model_set_name(s16 slot, s16 roster) {
    s32 s = slot;
    u32 step = 0x800566E8u + (u32)s;  // s8[4]: each slot's model-load step, -1 when loaded
    if (mem_s8(step) < 0) {
        u32 name = 0x800566E0u + 2u * (u32)s;  // s16[4]: each slot's model name id
        if ((s32)roster != (s32)mem_s16(name)) {
            mem_w16(name, (u16)roster);
            mem_w8(step, 0);
            // node 1's draw mode byte (+24) of the slot's render nodes, with the hidden bit set
            wrestler_nodes_mode_set(s, (u8)(mem_u8(A_MODEL_NODES + 5060u * (u32)s + 220u + 24u) | 0x80));
        }
    }
    return (u32)(~(s32)mem_s8(0x800566E8u + (u32)s)) >> 31;
}

// N64 0x8000E55C: changes the music track. Tracks 22 and up are ignored; `enabled` false selects track 0. When the
// track differs from the current one (0x80036748): if the music library reports channel 2 busy
// (music_songs_playing), the current song is stopped with speed max(fade, 2) and the current track set to 0; otherwise
// the current track is set and, when the track's file id (0x80030D0C[track]) is > 0, the song file is read to
// 0x800487F0 and started.
void music_update(s32 track, s32 fade, s32 enabled) {
    if ((u32)(u16)track >= 22) return;
    s32 mask = ((u32)enabled << 24) != 0 ? -1 : 0;  // the enabled byte
    track &= mask;
    s32 speed = fade;
    if ((s32)(s16)fade < 2) speed = 2;
    s32 t = (s16)track;
    if (t == (s32)mem_s16(0x80036748)) return;  // s16: the current music track
    if ((s16)music_songs_playing() != 0) {
        mem_w16(0x80036748, 0);
        music_stop((s16)speed);
        return;
    }
    s16 file = mem_s16(0x80030D0Cu + 2u * (u32)t);  // s16[22]: each track's song file id
    mem_w16(0x80036748, (u16)track);
    if (file <= 0) return;
    u32 info[4];  // sp+16
    file_read(info, (u16)file, 0x800487F0u);  // 0x800487F0: the song file buffer
    music_song_start(0x800487F0u);
}

// N64 0x8000F314: swaps the two sets of arena node pointers: node 4 of the arena node array 0x80056950 (220-byte
// nodes) takes the list 0x80058A0C or 0x80058F90, nodes 1-3 take 0x80059520 or 0x80059898, nodes 5-7 take
// 0x80059C10 or 0x80059CC8, chosen by the flag 0x80036D0A, which is then toggled.
void arena_crowd_swap() {
    const u32 nodes = 0x80056950u;  // arena render nodes, 220 bytes each
    u32 set_a, set_b;
    if (mem_u8(0x80036D0A) != 0) {  // u8: which arena list set is shown
        node_buffer_set(nodes + 880, mem_u32(0x80058A0C));
        set_a = mem_u32(0x80059520);
        set_b = mem_u32(0x80059C10);
    } else {
        node_buffer_set(nodes + 880, mem_u32(0x80058F90));
        set_a = mem_u32(0x80059898);
        set_b = mem_u32(0x80059CC8);
    }
    for (u32 k = 1; k < 4; k++)
        node_buffer_set(nodes + 220 * k, set_a);
    for (u32 k = 5; k < 8; k++)
        node_buffer_set(nodes + 220 * k, set_b);
    mem_w8(0x80036D0A, (u8)(mem_u8(0x80036D0A) ^ 1));
}

// N64 0x8000F408: frees the six arena node lists (their shared textures) through scenery_object_free and clears their
// pointers. The first two lists' counts come from the byte table 0x80036CAC indexed by the arena (0x80059D82),
// read again for the second call; the others have 19, 19, 3 and 3 entries.
void arena_crowd_free() {
    scenery_object_free(0x80058A10u, mem_u32(0x80058A0C), (s16)mem_s8(0x80036CACu + (u32)(s32)mem_s16(0x80059D82)));
    scenery_object_free(0x80058FA0u, mem_u32(0x80058F90), (s16)mem_s8(0x80036CACu + (u32)(s32)mem_s16(0x80059D82)));
    scenery_object_free(0x80059528u, mem_u32(0x80059520), 19);
    scenery_object_free(0x800598A0u, mem_u32(0x80059898), 19);
    scenery_object_free(0x80059C18u, mem_u32(0x80059C10), 3);
    scenery_object_free(0x80059CD0u, mem_u32(0x80059CC8), 3);
    mem_w32(0x80058A0C, 0);
    mem_w32(0x80058F90, 0);
    mem_w32(0x80059520, 0);
    mem_w32(0x80059898, 0);
    mem_w32(0x80059C10, 0);
    mem_w32(0x80059CC8, 0);
}

// N64 0x80011B24: builds an RGBA5551 colour (alpha 1) for entry `i` of the 16-byte records at 0x8005AAA0: the
// record's byte +13 (6 is read as 5) indexes three byte tables 0x80036DFC / 0x80036E04 / 0x80036E0C (red, green,
// blue); each value is halved and, when nonzero, raised by 64.
u16 object_fx_colour(s16 i) {
    u32 k = mem_u8(0x8005AAADu + (u32)((s32)i << 4));
    if (k == 6) k = 5;
    u32 r = (u32)mem_u8(0x80036DFCu + k) >> 1;
    if (r != 0) r += 64;
    u32 g = (u32)mem_u8(0x80036E04u + k) >> 1;
    if (g != 0) g += 64;
    u32 bl = (u32)mem_u8(0x80036E0Cu + k) >> 1;
    if (bl != 0) bl += 64;
    return (u16)((((r & 0xF8) << 8) | 1) | ((g & 0xF8) << 3) | ((bl & 0xF8) >> 2));
}

// N64 0x8001211C: frees a block of node lists and buffers: eleven node lists through scenery_object_free (each
// pointer cleared after its call), six one-entry lists 0x8005B110 + 44k from 0x8005B0F8[k], the buffer
// 0x8005B218, the 26 pointer pairs at 0x8005B220, and the three heap pointers of each 16-byte record at
// 0x8005AAA0 (4 records).
void object_models_free() {
    scenery_object_free(0x8005AAE8u, mem_u32(0x8005AAE0), 2);
    mem_w32(0x8005AAE0, 0);
    scenery_object_free(0x8005AB48u, mem_u32(0x8005AB40), 2);
    mem_w32(0x8005AB40, 0);
    scenery_object_free(0x8005ABA8u, mem_u32(0x8005ABA0), 3);
    mem_w32(0x8005ABA0, 0);
    scenery_object_free(0x8005AC30u, mem_u32(0x8005AC2C), 3);
    mem_w32(0x8005AC2C, 0);
    scenery_object_free(0x8005ACB8u, mem_u32(0x8005ACB4), 3);
    mem_w32(0x8005ACB4, 0);
    scenery_object_free(0x8005AD40u, mem_u32(0x8005AD3C), 3);
    mem_w32(0x8005AD3C, 0);
    scenery_object_free(0x8005ADC8u, mem_u32(0x8005ADC4), 3);
    mem_w32(0x8005ADC4, 0);
    scenery_object_free(0x8005AE50u, mem_u32(0x8005AE4C), 2);
    mem_w32(0x8005AE4C, 0);
    scenery_object_free(0x8005AEB0u, mem_u32(0x8005AEA8), 7);
    mem_w32(0x8005AEA8, 0);
    scenery_object_free(0x8005AFE8u, mem_u32(0x8005AFE4), 3);
    mem_w32(0x8005AFE4, 0);
    scenery_object_free(0x8005B070u, mem_u32(0x8005B06C), 3);
    mem_w32(0x8005B06C, 0);
    for (u32 k = 0; k < 6; k++) {
        scenery_object_free(0x8005B110u + 44 * k, mem_u32(0x8005B0F8u + 4 * k), 1);
        mem_w32(0x8005B0F8u + 4 * k, 0);
    }
    heap_free(mem_u32(0x8005B218));
    mem_w32(0x8005B218, 0);
    for (u32 k = 0; k < 26; k++)
        ptr_pair_free(0x8005B220u + 8 * k);
    for (u32 i = 0; i < 4; i++) {
        for (u32 j = 0; j < 3; j++) {
            u32 p = 0x8005AAA0u + 16 * i + 4 * j;
            heap_free(mem_u32(p));
            mem_w32(p, 0);
        }
    }
}

// The colour nibble a text pixel ORs into the 4-bit image: the colour letter 0x80064AD8 ('B', 'D', 'G', 'R',
// 'Y', anything else white) picks the value, in the high nibble for an even x, the low nibble for an odd x.
// Jump tables 0x8003B9F0 / 0x8003BA50 (24 entries, letter - 66): 0 'B' -> 0xE0/0x0E, 2 'D' -> 0x10/0x01,
// 5 'G' -> 0xB0/0x0B, 16 'R' -> 0x70/0x07, 23 'Y' -> 0x80/0x08, the rest and out of range -> 0xF0/0x0F.
// Static helper (no N64 address): both copies are inline in 0x800291C0.
static u32 text_pixel_colour(s32 px) {
    bool odd = (px & 1) != 0;
    switch ((u32)mem_u8(0x80064AD8) - 66) {  // u8: the current text colour letter
    case 16: return odd ? 7 : 112;   // 'R'
    case 5: return odd ? 11 : 176;   // 'G'
    case 0: return odd ? 14 : 224;   // 'B'
    case 23: return odd ? 8 : 128;   // 'Y'
    case 2: return odd ? 1 : 16;     // 'D'
    default: return odd ? 15 : 240;
    }
}

// N64 0x800291C0: draws the character at `str` into a 4-bit image at `dest` (`stride` pixels per row, two
// pixels per byte), at column `x` and row `y`, ORing in the current colour (0x80064AD8) where a glyph bit is
// CLEAR. Flag 0x10 draws right to left. The glyph is looked up as in 0x80028E28. Returns the advance in pixels:
// last column - first column + 1, or 4 for a null glyph or a small glyph whose last column is before its first.
// - the bit masks use srav, which shifts by the low 5 bits only: written as `>> (col & 31)`
// - large font (flag 0x8000): header 3 bytes (first, last column; flag 0x80 forces 0..23), then 23 rows of
//   24-bit masks (bit 0x800000 >> column), drawn at rows y+1 .. y+23
// - small font: byte 1 holds first / last column (flag 0x80 forces 1..15), then 14 rows of 16-bit masks
//   (bit 0x8000 >> column), drawn at rows y .. y+13
s32 glyph_draw(u32 str, u32 dest, s32 x, s32 y, s32 stride, s32 flags) {
    u32 list = 0x80038AC0u;  // u8[]: the small font's characters, 0-terminated
    u8 c = mem_u8(str);
    if ((flags & 0x8000) != 0) list = 0x80038B40u;  // u8[]: the large font's characters
    s32 i = 0;
    u8 ch = mem_u8(list);
    for (;;) {
        if (ch == c) break;
        list++;
        ch = mem_u8(list);
        i++;
        if (ch == 0) { i = 0; break; }
    }
    s32 i2 = i * 2;
    u32 glyph;
    if (i2 < 0) {  // ? never true for an index found by the scan; kept as the asm has it
        glyph = (flags & 0x8000) != 0 ? 0x80038DF0u : 0x80038DD0u;
    } else if ((flags & 0x8000) != 0) {
        glyph = mem_u32(0x80064AD4) + (u32)(((i << 4) + i2) << 2);  // large glyphs, 72 bytes each
    } else {
        glyph = mem_u32(0x80064AD0) + (u32)((i << 5) - i2);  // small glyphs, 30 bytes each
    }
    if (glyph == 0) return 4;
    bool backwards = (flags & 0x10) != 0;
    if ((flags & 0x8000) != 0) {
        s32 first, last;
        if ((flags & 0x80) != 0) {
            first = 0;
            last = 23;
        } else {
            first = mem_u8(glyph);
            last = mem_u8(glyph + 1);
        }
        u32 row_p = glyph + 3;
        for (s32 row = 1; row < 24; row++, row_p += 3) {
            s32 off = (s32)((u32)stride * (u32)(y + row));
            u32 line = dest + (u32)(off / 2);  // the asm's divide by 2 rounds toward zero
            s32 bits = (s32)(((u32)mem_u8(row_p) << 16) + ((u32)mem_u8(row_p + 1) << 8) + mem_u8(row_p + 2));
            s32 dx = 0;
            if (first < last) {
                for (s32 col = first; col < last; col++) {
                    if ((bits & (0x800000 >> (col & 31))) == 0) {
                        u32 colour = text_pixel_colour(x + dx);
                        u32 p = line + (u32)((x + dx) >> 1);
                        mem_w8(p, (u8)(mem_u8(p) | colour));
                    }
                    if (!backwards) dx++;
                    else dx--;
                }
            }
        }
        return last - first + 1;
    }
    s32 first, last;
    if ((flags & 0x80) != 0) {
        first = 1;
        last = 15;
    } else {
        u32 b = mem_u8(glyph + 1);
        first = (s32)(b >> 4);
        last = (s32)(b & 0xF);
        if (last < first) return 4;
    }
    u32 row_p = glyph + 2;
    for (s32 row = 0; row < 14; row++, row_p += 2) {
        s32 off = (s32)((u32)stride * (u32)(y + row));
        u32 line = dest + (u32)(off / 2);  // the asm's divide by 2 rounds toward zero
        s32 bits = (s32)(((u32)mem_u8(row_p) << 8) + mem_u8(row_p + 1));
        s32 dx = 0;
        if (first < last) {
            for (s32 col = first; col < last; col++) {
                if ((bits & (0x8000 >> (col & 31))) == 0) {
                    u32 colour = text_pixel_colour(x + dx);
                    u32 p = line + (u32)((x + dx) >> 1);
                    mem_w8(p, (u8)(mem_u8(p) | colour));
                }
                if (!backwards) dx++;
                else dx--;
            }
        }
    }
    return last - first + 1;
}

// N64 0x800295B4: draws the string of a text record `rec` (RDRAM: +0 string pointer, +4 4-bit image, +12 s16
// stride, +14 s16 height, +16 s16 width) with glyph_draw, handling control characters.
// - colour letter 0x80064AD8 from flags & 0x700: 0x100 'R', 0x200 'G', 0x300 'B', 0x400 'Y', 0x500 'D', else 'W'
// - drawing on unless flag 0x40; start x = (flags << 2) & 8 (or width - that with flag 0x10, right to left); start
//   y = the same value, or (height - (it + 1)) * stride with flag 0x20 (lines go up)
// - '\n': x back to 0 (or width), y += 14 (-= 14 with flag 0x20); '>': drawing off unless flag 0x40;
//   '<': with flag 0x40 drawing on; '{': drawing = flag 0x40; '}': drawing = !flag 0x40;
//   '@c': colour letter c; '#h': a gap of hex digit h pixels (0-9, a-z, A-Z); the escapes and '\n' do nothing
//   while drawing is off
// - other characters are drawn while drawing is on; x moves by the advance (0 when not drawn)
void text_render(u32 rec, u32 flags) {
    u8 colour;
    s32 sel = flags & 0x700;
    if (sel == 768) colour = 66;        // 'B'
    else if (sel < 769) {
        if (sel == 256) colour = 82;    // 'R'
        else if (sel == 512) colour = 71;  // 'G'
        else colour = 87;               // 'W'
    } else {
        if (sel == 1024) colour = 89;   // 'Y'
        else if (sel == 1280) colour = 68;  // 'D'
        else colour = 87;               // 'W'
    }
    mem_w8(0x80064AD8, colour);  // u8: the current text colour letter
    s32 drawing = (flags & 0x40) == 0;
    u32 s = mem_u32(rec);
    s32 margin = (flags << 2) & 0x8;
    s32 x = margin;
    if ((flags & 0x10) != 0) x = (s32)mem_s16(rec + 16) - margin;
    s32 y;
    if ((flags & 0x20) != 0)
        y = (s32)((u32)((s32)mem_s16(rec + 14) - (margin + 1)) * (u32)(s32)mem_s16(rec + 12));
    else
        y = margin;
    u32 c = mem_u8(s);
    if (c == 0) return;
    s32 rtl = flags & 0x10;
    s32 hide_flag = flags & 0x40;
    s32 on_mask = -(s32)(hide_flag == 0);
    do {
        s32 adv = 0;
        switch (c) {
        case '>':
            drawing &= on_mask;
            s++;
            break;
        case '#':
            if (drawing == 0) { s += 2; break; }
            {
                u32 d = mem_u8(s + 1);
                if (d - 48 < 10) adv = (s32)d - 48;
                else if (d - 97 < 26) adv = (s32)d - 87;
                else if (d - 65 < 26) adv = (s32)d - 55;
            }
            s += 2;
            break;
        case '\n':
            if (drawing == 0) { s++; break; }
            x = 0;
            if (rtl != 0) x = mem_s16(rec + 16);
            if ((flags & 0x20) == 0) y += 14;
            else y -= 14;
            s++;
            break;
        case '<':
            if (hide_flag != 0) { drawing = 1; s++; break; }
            s++;
            break;
        case '{':
            drawing = hide_flag != 0;
            s++;
            break;
        case '}':
            drawing = hide_flag == 0;
            s++;
            break;
        case '@':
            if (drawing == 0) { s += 2; break; }
            mem_w8(0x80064AD8, mem_u8(s + 1));
            s += 2;
            break;
        default:
            if (drawing != 0)
                adv = glyph_draw(s, mem_u32(rec + 4), x, y, (s32)mem_s16(rec + 12), (s32)flags);
            s++;
            break;
        }
        if (rtl == 0) x += adv;
        else x -= adv;
        c = mem_u8(s);
    } while (c != 0);
}

// N64 0x80029868: counts the edges of the 4-bit pixel pair `pixel` at byte column `col`, row `row` of a text
// record's image (`rec` as in 0x800295B4: +4 image, +12 s16 stride, +14 s16 height), against the level `level`:
// reads the bytes above, below, left and right (0 off the image). When the pixel byte's high nibble is 0, adds 16
// for each of: above's high nibble, below's high nibble, left's low nibble, the byte's own low nibble that is
// >= the level. When its low nibble is 0, adds 1 for each of: above's low nibble, below's low nibble, the byte's
// own high nibble, right's high nibble that is >= the level. Returns the sum as a byte.
u8 text_outline_edge(u32 rec, s32 col, s32 row, s32 level, u8 pixel) {
    u32 above;
    if (row != 0) {
        s32 off = (s32)((u32)(row - 1) * (u32)(s32)mem_s16(rec + 12));
        above = mem_u8(mem_u32(rec + 4) + (u32)(col + off / 2));
    } else {
        above = 0;
    }
    u32 below;
    if (row < (s32)mem_s16(rec + 14) - 1) {
        s32 off = (s32)((u32)(row + 1) * (u32)(s32)mem_s16(rec + 12));
        below = mem_u8(mem_u32(rec + 4) + (u32)(col + off / 2));
    } else {
        below = 0;
    }
    u32 left = 0;
    if (col != 0) {
        s32 off = (s32)((u32)row * (u32)(s32)mem_s16(rec + 12));
        left = mem_u8((u32)(off / 2 + col) + mem_u32(rec + 4) - 1);
    }
    s32 stride = (s16)mem_u16(rec + 12);
    u32 right = 0;
    if (col < stride / 2 - 1) {
        s32 off = (s32)((u32)row * (u32)stride);
        right = mem_u8((u32)(off / 2 + col) + mem_u32(rec + 4) + 1);
    }
    u32 hi_level = (u32)level << 4;
    u32 n = 0;
    if ((pixel & 0xF0) == 0) {
        u32 hl = hi_level & 0xFF;
        u32 a = (u32)!((above & 0xF0) < hl) << 4;
        n = a;
        if (!((below & 0xF0) < hl)) n = a + 16;
        u32 ll = (u32)level & 0xFF;
        if (!((left & 0xF) < ll)) n += 16;
        if (!(((u32)pixel & 0xF) < ll)) n += 16;
    }
    u32 lo_level = (u32)level & 0xFF;
    if ((pixel & 0xF) == 0) {
        if (!((above & 0xF) < lo_level)) n++;
        if (!((below & 0xF) < lo_level)) n++;
        u32 hl = hi_level & 0xFF;
        if (!(((u32)pixel & 0xF0) < hl)) n++;
        if (!((right & 0xF0) < hl)) n++;
    }
    return (u8)n;
}

// N64 0x80029A24: formats `value` as decimal text at `out` (RDRAM) and returns the address of the closing NUL.
// Value bit 0x200000 means negative: a '-' first, then the magnitude (-value & 0x3FFFFF). flags & 0x3000 picks a
// suffix string (0x1000 *0x8003BAB0, 0x2000 *0x8003BAB4, 0x3000 *0x8003BAB8); 0x2000 is also a tenths mode: a
// decimal point (byte 0x80038E5C) goes before the last digit, and a single-digit value is printed "0.d".
// - The digits come from the table 0x80038E4C, most significant first, one NUL written after each.
// - No Mercy's number_format (0x800096D0) is the nearest relative (its flags are 0x8C0, it has feet/inches and
//   number_pow10 / number_suffix as separate functions); not paired by the group.
u32 number_format(u32 out, s32 value, u32 flags) {
    if (value & 0x200000) {
        value = -value & 0x3FFFFF;
        mem_w8(out, '-');
        out++;
    }
    mem_w8(out, '0');  // overwritten by the first digit
    // The largest power of ten <= value (1 for 0..9).
    s32 div = 1;
    s32 q = value / 10;
    while (q > 0) {
        div = div * 10;
        q = q / 10;
    }
    u32 lo_flags = flags & 0xFFFF;
    if ((lo_flags & 0x3000) == 0x2000 && div == 1)
        div = 10;  // tenths mode: at least two digits ("0.d")
    if (div != 0) {  // ? always true here (div starts 1 or 10); the asm still tests it
        do {
            s32 n = RV_DIV(value, div);
            s32 digit = n - n / 10 * 10;
            if (div < 10 && (flags & 0x3000) == 0x2000) {
                mem_w8(out, mem_u8(0x80038E5C));  // the decimal point character
                out++;
            }
            mem_w8(out + 1, 0);
            mem_w8(out, mem_u8(0x80038E4C + (u32)digit));  // the digit characters
            div = div / 10;
            out++;
        } while (div != 0);
    }
    u32 mode = flags & 0x3000;
    if (mode != 0) {
        u32 src;
        if (mode == 0x2000)
            src = 0x8003BAB4;  // the 0x2000 suffix string
        else if (mode == 0x1000)
            src = 0x8003BAB0;  // the 0x1000 suffix string
        else if (mode == 0x3000)
            src = 0x8003BAB8;  // the 0x3000 suffix string
        else
            src = 0x8003BAC0;  // ? unreachable (mode is one of the three above); kept as the asm has it
        // Copy the suffix including its NUL; out ends on the NUL.
        for (;;) {
            u8 c = mem_u8(src);
            mem_w8(out, c);
            if (mem_u8(src) == 0)
                break;
            src++;
            out++;
        }
    }
    return out;
}

// N64 0x80029E94: the six-level glow of a text bitmap (4 bits per pixel, two pixels per byte), worked in place:
// for level 6 down to 1, every byte with an empty nibble gets level in each empty half that text_outline_edge (the
// neighbour test, threshold level + 1) reports. Text record: +4 the bitmap address, +12 s16 the width in pixels
// (a row is width / 2 bytes), +14 s16 the row count.
// - No Mercy's text_shade mode 0x10 (six text_outline_pass calls) is the nearest relative; not paired by the
//   group. Different there: Revenge writes into the bitmap itself (no scratch copy), so later bytes of a pass see
//   earlier results, and the byte offset is col + row * width / 2 (the product halved, not the pitch).
void text_glow(u32 rec) {
    for (s32 level = 6; level > 0; level--) {
        for (s32 row = 0; row < mem_s16(rec + 14); row++) {
            for (s32 col = 0; col < mem_s16(rec + 12) / 2; col++) {
                u32 at = mem_u32(rec + 4) + (u32)(col + row * mem_s16(rec + 12) / 2);
                u8 b = mem_u8(at);
                if ((b & 0xF0) && (b & 0xF))
                    continue;  // both pixels already inked
                u32 edge = text_outline_edge(rec, col, row, (u8)(level + 1), b);
                if ((edge & 0xFF) == 0)
                    continue;
                if (edge & 0xF0)
                    b |= (u8)(level << 4);
                if (edge & 0xF)
                    b |= (u8)level;
                mem_w8(mem_u32(rec + 4) + (u32)(col + row * mem_s16(rec + 12) / 2), b);
            }
        }
    }
}

// N64 0x8002B7E0: the 42-byte attire record of roster word `name`, attire `bank` (0-3): finds the entry whose u16
// +0 is `name` in the 11 roster groups at 0x8003A4F8 (8 bytes each: +0 the address of a table of entry pointers,
// +4 u16 the count), else the default entry 0x8003A59C; its byte +2 is the wrestler index. Returns
// *0x8003A594 + 42 * (index * 4 + bank), or *0x8003A594 itself when the index is not 1-79 or bank not 0-3.
// - roster_wrestler_index (0x8002B5AC) and attire_ptr (0x8002B790) in rv_strings.cpp, written inline.
u32 attire_record_get(s16 name, s16 bank) {
    s32 found = -1;  // group << 8 | index
    for (s32 group = 0; group < 11; group++) {
        u32 grp = 0x8003A4F8 + 8u * (u32)group;  // the roster group records
        bool hit = false;
        for (s32 i = 0; i < (s32)mem_u16(grp + 4); i++) {
            // The u16 roster word against the sign-extended name.
            if ((s32)mem_u16(mem_u32(mem_u32(grp) + 4u * (u32)i)) == (s32)name) {
                found = (group << 8) + i;
                hit = true;
                break;
            }
        }
        if (hit)
            break;
    }
    u32 entry;
    if (found >= 0)
        entry = mem_u32(mem_u32(0x8003A4F8 + 8u * (u32)(found >> 8)) + 4u * (u32)(found & 0xFF));
    else
        entry = 0x8003A59C;  // the default entry
    u32 wrestler = mem_u8(entry + 2);
    if (wrestler - 1 < 79 && (u32)(s32)bank < 4)
        return mem_u32(0x8003A594) + 42u * (wrestler * 4 + (u32)(s32)bank);  // the attire records
    return mem_u32(0x8003A594);
}

}  // namespace revenge
