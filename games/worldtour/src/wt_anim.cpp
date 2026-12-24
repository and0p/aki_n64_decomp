// wt_anim.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_anim.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800A13A4: the head-look lean (`lean`, degrees) of the wrestler in `slot` toward its opponent, from the head
// (joint 5, joints[3], +0x9C) of both. Without flags_hi 0x400: no lean, returns 0.
// Revenge: head_look_update (0x800D4604). What differs:
// - The look bit is flags_hi 0x400 (Revenge 0x1000); angles are (f64)angle / 4096.0 * 360.0.
// - y is zeroed under flags_lo 0x14 unless in animation 3020 (Revenge: 0x140 / 3859).
// - x: only when the two joints' heights differ by more than 30 is it aimed (vec_yz_dist_angle, the record's x
//   left from the first call; x is not read), else the target is 0; then 8 a frame, not past the target, +-40
//   (Revenge: the difference 4 a frame, no overshoot check, +-30).
// - y: the angle to the opponent against the facing, 8 a frame, not past the target, +-67.5. Returns 1.
s32 head_look_update(s8 slot, Vec3 *lean) {
    // The original does not check the slot.
    if ((u32)slot >= 4) WT_UNDECOMPILED("head_look_update: slot out of range");
    Wrestler *w = &g_wrestlers[slot];
    if (!(w->flags_hi & flags_hi::HeadLook)) {  // looking at the opponent (the original also tests flags_lo & 0: never)
        lean->x = 0.0f;
        lean->y = 0.0f;
        lean->z = 0.0f;
        return 0;
    }
    s8 opp_slot = w->opponent;
    // The original does not check the opponent slot.
    if ((u32)opp_slot >= 4) WT_UNDECOMPILED("head_look_update: opponent slot out of range");
    struct {
        f32 x;
        f32 y;
        f32 z;
        s32 angle;
    } look;  // sp+36: vec_xz_dist_angle's out record {dx, distance, dz, angle}, then vec_yz_dist_angle's target and out
    f32 distance = vec_xz_dist_angle((Vec3 *)&w->joints[3], (Vec3 *)&g_wrestlers[opp_slot].joints[3], &look);
    f32 target = (f32)((f64)angle_diff(look.angle, w->facing) / 4096.0 * 360.0);
    f32 step = target;
    if (8.0 < (f64)target)
        step = 8.0f;
    if ((f64)target < -8.0)
        step = -8.0f;
    lean->y = lean->y + step;
    f32 magnitude = absf(lean->y);
    if (absf(target) < magnitude)
        lean->y = target;
    if (67.5 < (f64)lean->y)
        lean->y = 67.5f;
    if ((f64)lean->y < -67.5)
        lean->y = -67.5f;
    // flags_lo 0x14 (the original also tests flags_hi & 0: never); 3020 keeps the turn.
    if ((w->flags_lo & (flags_lo::InRing | flags_lo::OnFloor)) && w->anim_id != 3020)
        lean->y = 0.0f;

    // The pitch: only when the joints' heights differ by more than 30.
    if (30.0 < (f64)absf(w->joints[3].y - g_wrestlers[opp_slot].joints[3].y)) {
        look.y = g_wrestlers[opp_slot].joints[3].y;
        look.z = w->joints[3].z + distance;
        vec_yz_dist_angle((Vec3 *)&w->joints[3], (Vec3 *)&look, &look);  // the same record as target and out
        target = (f32)((f64)look.angle / 4096.0 * 360.0);
    } else {
        target = 0.0f;
    }
    step = target;
    if (8.0 < (f64)target)
        step = 8.0f;
    if ((f64)target < -8.0)
        step = -8.0f;
    lean->x = lean->x + step;
    magnitude = absf(lean->x);
    if (absf(target) < magnitude)
        lean->x = target;
    if (40.0 < (f64)lean->x)
        lean->x = 40.0f;
    if ((f64)lean->x < -40.0)
        lean->x = -40.0f;
    return 1;
}

// N64 0x800A0E48: starts animation `anim` (a no-op when it is already playing): the player from anim_player_set,
// its window / class bytes defaulted, frame 0, and the set-anim mode word per slot (0x800F0640).
// Revenge: wrestler_set_anim (0x800D427C). Differences:
// - The player bytes defaulted are +8 / +9 (0 -> 1, 255 -> frame count), +0x11 (255 -> frame count) and +0xE
//   (0 -> 1).
// - The last two are Revenge's +0x13 and +0x10 (the same record bytes, +12 and +9); its +0x14 and +0x1A defaults do
//   not exist here.
void wrestler_set_anim(Wrestler *w, s16 anim, s32 mode) {
    u32 last_anim_at = A_LAST_ANIM + 2 * (s32)w->slot;
    mem_w16(last_anim_at, (u16)w->anim_id);
    w->anim_id = anim;
    if (mem_s16(last_anim_at) == w->anim_id)
        return;
    mem_w16(last_anim_at, (u16)w->anim_id);
    u8 *player = w->anim_player;
    anim_player_set(player, w->anim_id);
    if (player[ap::HitStart] == 0)
        player[ap::HitStart] = 1;
    if (player[ap::HitStart] == 255)
        player[ap::HitStart] = player[4];
    if (player[ap::HitEnd] == 0)
        player[ap::HitEnd] = 1;
    if (player[ap::HitEnd] == 255)
        player[ap::HitEnd] = player[4];
    if (player[0x11] == 255)
        player[0x11] = player[4];
    if (player[0xE] == 0)
        player[0xE] = 1;
    w->anim_frames_left = (s16)player[4];
    w->anim_frame = 0;
    // set-anim mode per slot (models.toml: bit 0 keep pelvis xz, bit 1 blend)
    mem_w32(A_ANIM_MODE + 4 * (s32)w->slot, (u32)mode);
}

// N64 0x800A1024: plays the animation from its start even when it is the current one (wrestler_anim_invalidate
// sets anim_id to -1 first, so wrestler_set_anim sees a change).
// Revenge: wrestler_restart_anim (0x800D43B4). The invalidation is a call to wrestler_anim_invalidate (inline in
// Revenge).
void wrestler_restart_anim(Wrestler *w, s16 anim, s32 mode) {
    wrestler_anim_invalidate(w);
    wrestler_set_anim(w, anim, mode);
}

// N64 0x80009678: frame count of animation anim_id: the s16 low half of its header word (A_ANIM_HEADERS points at
// the words of anim 2901 onward, so the index is anim_id - 2901; nothing is checked).
// No Mercy: anim_frame_count (0x80011A54). No difference found beyond the table (a direct pointer + 4 * id - 11604
// here, No Mercy's anim_index helper there).
// Revenge: anim_frame_count (0x80008574).
s16 anim_frame_count(s16 anim_id) {
    const u32 hdr = mem_u32(A_ANIM_HEADERS) + (u32)((s32)anim_id * 4 - 11604);
    return mem_s16(hdr + 2);
}

// N64 0x800096F4: pose class of animation anim_id: bits 26-30 of its header word ((high half >> 10) & 0x1F).
// No Mercy: anim_pose_class (0x80011AC0). World Tour masks the class to 5 bits (& 0x1F), returned as s16; No Mercy
// returns high half >> 10 unmasked.
s16 anim_pose_class(s16 anim_id) {
    const u32 hdr = mem_u32(A_ANIM_HEADERS) + (u32)((s32)anim_id * 4 - 11604);
    return (s16)((mem_u16(hdr) >> 10) & 0x1F);
}

// N64 0x800097EC: starts animation anim_id (an archive file number, 2901 or more; lower ids do nothing) on an
// animation player (a host byte array kept in the N64 byte order): bytes 0-3 the word 4 * (header bits 16-25, the
// yaw change), byte 4 the frame count, 7 the pose class, and the rest from the animation's 32-byte metadata record
// (A_ANIM_META points at anim 2901's).
// No Mercy: anim_player_set (0x80011BD8). Threshold 2901 (11737 there); the record is 16 bytes used of 32 and maps
// onto player bytes 5-22 only (No Mercy fills 5-26 from 20 record bytes), in another order: record +2 goes to
// byte 19, +5..+13 to bytes 10-18, +0 >> 4 to byte 20, +14 / +15 to bytes 21 / 22.
void anim_player_set(u8 *player, s16 anim_id) {
    if (anim_id < 2901)
        return;
    const u32 hdr = mem_u32(A_ANIM_HEADERS) + (u32)((s32)anim_id * 4 - 11604);
    const u32 turn = (u32)(mem_u16(hdr) & 0x3FF) << 2;
    player[0] = (u8)(turn >> 24);  // sw: big-endian word
    player[1] = (u8)(turn >> 16);
    player[2] = (u8)(turn >> 8);
    player[3] = (u8)turn;
    const u32 rec = mem_u32(A_ANIM_META) + ((u32)((s32)anim_id - 2901) << 5);
    player[4] = (u8)anim_frame_count(anim_id);
    player[7] = (u8)anim_pose_class(anim_id);
    player[19] = mem_u8(rec + 2);
    player[5] = (u8)(mem_u8(rec + 1) >> 7);
    player[6] = (u8)(mem_u8(rec + 0) & 0xF);
    player[8] = mem_u8(rec + 3);   // ap::HitStart
    player[9] = mem_u8(rec + 4);   // ap::HitEnd
    player[10] = mem_u8(rec + 5);
    player[11] = mem_u8(rec + 6);
    player[12] = mem_u8(rec + 7);  // ap::BusyStart
    player[13] = mem_u8(rec + 8);  // ap::BusyEnd
    player[14] = mem_u8(rec + 9);
    player[15] = mem_u8(rec + 10);
    player[16] = mem_u8(rec + 11);
    player[17] = mem_u8(rec + 12);
    player[18] = mem_u8(rec + 13);
    player[20] = (u8)(mem_u8(rec + 0) >> 4);
    player[21] = mem_u8(rec + 14);
    player[22] = mem_u8(rec + 15);
}

// N64 0x80009728: the camera framing class of model `slot`'s current animation: the high nibble of byte 0 of the
// animation's 32-byte record in file 618 (A_ANIM_META), the animation being the s16 at stream +2.
// Revenge: anim_slot_event (0x800085E4).
s16 anim_meta_class(s16 slot) {
    u32 stream = A_ANIM_STREAM + 140u * (u32)(s32)slot;  // g_anim_stream[slot]
    s16 anim = mem_s16(stream + 2);
    u32 rec = (u32)((s32)anim - 2901) * 32u + mem_u32(A_ANIM_META);  // (anim - 2901) << 5, unchecked
    u8 meta = mem_u8(rec);
    return (s16)(meta >> 4);
}

// N64 0x8000977C: loads file 618 (32 bytes of metadata per animation, from anim id 2901) into a heap buffer of
// its size and keeps the pointer in g_anim_meta (A_ANIM_META).
void anim_table_load() {
    u32 info[4];  // sp+48: the FileInfo (+8 size)
    file_lookup(info, 618);
    u32 buf = heap_alloc(info[2]);
    mem_w32(A_ANIM_META, buf);
    u32 io[4];  // sp+28: file_read's copy, unused after
    file_read(io, 618, buf);
}

// N64 0x800097C4: frees the animation metadata (file 618's contents, g_anim_meta) and clears its pointer.
void anim_table_free() {
    heap_free(mem_u32(A_ANIM_META));
    mem_w32(A_ANIM_META, 0);
}

// N64 0x800A0E30: forgets the current animation (anim_id = -1), so the next wrestler_set_anim starts its
// animation even when it is the same one.
// Revenge: wrestler_anim_invalidate (0x800D4270). No difference found.
void wrestler_anim_invalidate(Wrestler *w) {
    w->anim_id = -1;
}

// N64 0x800A1070: poses all four wrestlers' models for this frame and advances their animations.
// Revenge: wrestlers_animate (0x800D43DC). flags_lo 0x400000 is cleared first and set when the animation has
// ended (not in Revenge); the head-look lean (0x800F0658, degrees) comes from head_look_update and is passed
// when it returns non-zero (the whole word; Revenge tests the low byte); a looping animation restarts with
// wrestler_restart_anim (Revenge: anim_id -1, then wrestler_set_anim).
// - A slot whose roster_id is -1 (no wrestler in it) is skipped.
// - Animation ended (anim_frames_left <= 0): flags_lo |= 0x400000; without anim_player byte +5 (+0x35D) the
//   last frame is posed again and nothing advances; with it the animation restarts.
// - model_animate with the slot, anim_id, anim_frame, the position, the lean and the slot's set_anim
//   flags (low byte of the s32 at 0x800F0640).
// - Then, while frames are left: anim_frame + 1, anim_frames_left - 1.
void wrestlers_animate() {
    for (s16 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        if (w->roster_id == -1)  // no wrestler in this slot
            continue;
        w->flags_lo &= ~(u32)flags_lo::AnimEnded;  // the animation ended (flags_hi rewritten unchanged)
        u32 look_addr = 0x800F0658u + 12u * (u32)(s32)i;  // f32 x3 per slot: the head-look lean (degrees)
        // head_look_update takes a host Vec3: copy the lean in and back out.
        Vec3 look;
        look.x = mem_f32(look_addr + 0);
        look.y = mem_f32(look_addr + 4);
        look.z = mem_f32(look_addr + 8);
        s32 looked = head_look_update((s8)i, &look);
        mem_wf32(look_addr + 0, look.x);
        mem_wf32(look_addr + 4, look.y);
        mem_wf32(look_addr + 8, look.z);
        u32 look_arg = (looked != 0) ? look_addr : 0;  // sp+32
        if (w->anim_frames_left <= 0) {
            w->flags_lo |= flags_lo::AnimEnded;  // the animation ended
            if (w->anim_player[5] == 0) {  // +0x35D AnimPlayer.loops: it does not loop
                // 0x800F0640: s32 per slot, the set_anim flags; model_animate reads its low byte (lb)
                model_animate(w->slot, w->anim_id, w->anim_frame, &w->pos, look_arg,
                              mem_s8(A_ANIM_MODE + 4u * (u32)(s32)i + 3));
                continue;
            }
            wrestler_restart_anim(w, w->anim_id, 0);
        }
        model_animate(w->slot, w->anim_id, w->anim_frame, &w->pos, look_arg,
                      mem_s8(A_ANIM_MODE + 4u * (u32)(s32)i + 3));
        if (w->anim_frames_left > 0) {
            w->anim_frame = (s16)(w->anim_frame + 1);
            w->anim_frames_left = (s16)(w->anim_frames_left - 1);
        }
    }
}
}  // namespace wt
