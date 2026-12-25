// rv_object.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_object.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800E2230: where w's held object strikes from, out of its probe points.
// No Mercy: weapon_mid_point (0x80142730). The object is the slot's byte at 0x800F99A0 (No Mercy's
// held_obj); y is not the lowest probe but half the near-far distance, which is not returned; the middle
// is near + (far - near) * 0.5; no initial points.
// - The probe points: the object model record at 0x8007E010 (92 bytes each, count at +1, probes at
//   +0x2C, 12 bytes each, x negated).
// - The nearest to and farthest from w's point_120 (in xz) give the middle x / z, and half the distance
//   between them goes in out->y.
void weapon_mid_point(Wrestler *w, Vec3 *out) {
    // s8 per slot at 0x800F99A0: the object the wrestler holds
    s32 object_id = (s32)(s8)mem_u8(A_HELD_OBJECT + (u32)(s32)(s8)w->slot);
    u32 model = A_OBJ_MODELS + 92u * (u32)object_id;  // the object's model record
    // ? near_point and far_point x / z start uninitialized on the stack (sp+16 / sp+24, sp+32 / sp+40);
    // the decomp starts them at 0.
    Vec3 near_point = {0.0f, 1000.0f, 0.0f};  // y is the nearest distance (sp+20)
    Vec3 far_point = {0.0f, 0.0f, 0.0f};      // y is the farthest distance (sp+36)
    for (s16 k = 0; k < mem_s8(model + 1); k++) {
        u32 probe = model + 0x2C + 12u * (u32)(s32)k;
        Vec3 point;  // sp+48; y is not set (vec_xz_dist_angle reads x and z only)
        point.x = -mem_f32(probe);
        point.y = 0.0f;
        point.z = mem_f32(probe + 8);
        f32 dist = vec_xz_dist_angle(&w->point_120, &point, nullptr);
        if (dist < near_point.y) {
            near_point.y = dist;
            near_point.x = point.x;
            near_point.z = point.z;
        }
        if (far_point.y < dist) {
            far_point.y = dist;
            far_point.x = point.x;
            far_point.z = point.z;
        }
    }
    out->x = (f32)((f64)near_point.x + (f64)(far_point.x - near_point.x) * 0.5);
    out->z = (f32)((f64)near_point.z + (f64)(far_point.z - near_point.z) * 0.5);
    out->y = (f32)((f64)vec_xz_dist_angle(&near_point, &far_point, nullptr) * 0.5);
}

// N64 0x800E2A18: the first free object slot of 0-3 (type byte -1 at 0x800F98E0, 48 bytes each), or -1
// when there are no more free slots than empty wrestler slots.
// No Mercy: object_free_slot (0x801409B8). Four slots, not six; none kept for ring steps; a free slot is given
// only while the free slots outnumber the wrestlers whose +0x02 is -1 (4 minus those with another value).
s8 object_free_slot() {
    s16 with_roster = 0;  // wrestlers whose +0x02 is not -1
    for (s16 i = 0; i < 4; i++) {
        if (g_wrestlers[i].roster_id != -1)
            with_roster++;
    }
    s16 free_count = 0;
    s16 first_free = -1;
    for (s16 j = 0; j < 4; j++) {
        // s8 type at the start of each 48-byte object record at 0x800F98E0
        if (mem_s8(A_OBJECTS + 48u * (u32)(s32)j) != -1)
            continue;
        if (first_free == -1)
            first_free = j;
        free_count++;
    }
    if (4 - with_roster < free_count)
        return (s8)first_free;
    return -1;
}

// N64 0x800A5E8C: handler of state 0x7D (crowd weapon grab): calls its body.
// No Mercy: state_8A_crowd_weapon_grab (0x8014310C). Revenge's handler is only a call to
// state_7D_crowd_weapon_grab_body (0x800E27B4), which holds the code No Mercy's handler pairs with.
void state_7D_crowd_weapon_grab() {
    state_7D_crowd_weapon_grab_body();
}

// N64 0x800E27B4: state 0x7D, taking a weapon from the crowd; flags_hi 0x10 while sliding in (steps 0-1).
// No Mercy: state_8A_crowd_weapon_grab (0x8014310C). What differs:
// - Step 0 drops any held weapon (No Mercy drops a ladder only); the stand animation is
//   anim_pick(w, 1, word 0x800F9B0C).
// - Step 1: after the slide the grab 4098 and, with the chance (kind 10), weapon_pick_type(w, 1) at once (No
//   Mercy: zone-dependent grab animations at step 2 and the weapon at its end, by crowd type).
// - Step 2 waits for the grab's end: holding a weapon (flags_hi 0x10000) its object's +1 = +0, then
//   4116 (flags_hi 0x20000) or 4115, else 4117; step 3.
// - Step 3: at the end back to stand (No Mercy: move_event).
void state_7D_crowd_weapon_grab_body() {
    Wrestler *w = g_cur_wrestler;
    s16 step = w->state_step;
    switch (step) {
    case 0:
        w->flags_hi |= flags_hi::Busy;
        weapon_release(w);
        // the word at 0x800F9B0C passed in a2 (an f32 elsewhere, passed as its bits)
        wrestler_set_anim(w, anim_pick(w, 1, (s32)mem_u32(A_OPP_DISTANCE)), 2);
        pair_scripted_place(w, nullptr);
        w->state_step++;
        [[fallthrough]];
    case 1:
        w->flags_hi |= flags_hi::Busy;
        if (!pair_slide_step(w, nullptr))
            return;
        wrestler_set_anim(w, 4098, 2);
        if (chance_roll(w, nullptr, 10))
            weapon_pick_type(w, 1);
        w->state_step++;
        return;
    case 2: {
        if (w->anim_frames_left > 0)
            return;
        s32 anim;
        if (w->flags_hi & flags_hi::HoldingWeapon) {  // holding a weapon (flags_lo & 0 is tested too)
            // s8 per slot at 0x800F99A0: the wrestler's object; objects at 0x800F98E0, 48 bytes
            s8 object_id = mem_s8(A_HELD_OBJECT + (u32)(s32)(s8)g_cur_slot);
            u32 rec = A_OBJECTS + 48u * (u32)(s32)object_id;
            mem_w8(rec + 1, mem_u8(rec));
            anim = (w->flags_hi & flags_hi::OneHandedWeapon) ? 4116 : 4115;
            w->state_step++;
        } else {
            anim = 4117;
            w->state_step = (s16)(step + 1);
        }
        wrestler_set_anim(w, anim, 1);
        return;
    }
    case 3:
        if (w->anim_frames_left > 0)
            return;
        anim_end_apply(w);
        wrestler_set_state_now(w, state::Standing);
        return;
    default:
        return;
    }
}

// N64 0x80012364: poses loose object `obj` for holder `holder` (-1 loose) as type `type` (-1 or 13+ none).
// No Mercy: object_model_update (0x80024F84). Model records are 92 bytes (A_OBJ_MODELS); render nodes 220 bytes at
// 0x8005A3C0; only 13 types (0-12), each with its own bind / probe-count code (no probe table); a new type clears
// (or, for none, sets) the hide bit 0x80 of the node's display record; type 11 / 12 set a colour record instead of
// binding (12 picks one of 8 colours with rng_main, with no 0x800A98C0-style guard); the holder's node is
// 0x8006603C + 5060 * holder; the hand offset has three bands only (below 6, 6-10, 11+ zero).
// - A new type: clears the hide bit, binds the model and sets the probe count (+1) by type; none sets the hide bit
//   and stores -1. Then +0 = 0 and +3 = the type byte.
// - A new holder: holding hangs the node under the holder's hand node and clears the angles; a release takes the
//   angles from the old holder's model block (yaw +0x78 and +0x83C..+0x844, scaled to 4096ths) and the place
//   from the hand point (+0x20), and hands both back in `io` (x negated).
// - Same holder, loose and posed: the record takes the place and angles from `io`.
// - With a holder and a new type or holder: the hand offset by type.
// `io` is the callers' host struct { Vec3 pos; s32 angle[4]; } (28 bytes).
void object_model_update(s32 obj, s32 holder, s32 type, void *io) {
    s16 obj16 = (s16)obj;
    u32 node = 0x8005A3C0 + 220u * (u32)(s32)obj16;         // the object's render node (No Mercy's A_OBJ_NODES)
    u32 model = A_OBJ_MODELS + 92u * (u32)(s32)obj16;       // the object's model record
    f32 *io_pos = (f32 *)io;                                // io +0 / +4 / +8
    s32 *io_angle = io ? (s32 *)((u8 *)io + 12) : nullptr;  // io +12 .. +24
    s32 changed = 0;
    s32 type_byte = type;  // what +3 gets (the low byte of the argument, or -1)
    s16 type16 = (s16)type;
    if (type16 != mem_s8(model + 3)) {
        u32 disp = mem_u32(node + 20);  // the node's display record
        mem_w32(disp, mem_u32(disp) & ~0x80u);  // shown
        if ((u32)(s32)type16 < 13) {
            switch (type16) {  // jump table 0x8003B2D0
            case 0:
                node_bind_model_ex(node, 0x8005ADC8, mem_u32(0x8005ADC4), 0);
                mem_w8(model + 1, 2);
                break;
            case 1:
                node_bind_model_ex(node, 0x8005AFE8, mem_u32(0x8005AFE4), 0);
                mem_w8(model + 1, 2);
                break;
            case 2:
                node_bind_model_ex(node, 0x8005B070, mem_u32(0x8005B06C), 0);
                mem_w8(model + 1, 2);
                break;
            case 3:
                node_bind_model_ex(node, 0x8005AEB0, mem_u32(0x8005AEA8), 0);
                mem_w8(model + 1, 2);
                break;
            case 4:
                node_bind_model_ex(node, 0x8005AAE8, mem_u32(0x8005AAE0), 0);
                mem_w8(model + 1, 2);
                break;
            case 5:
                node_bind_model_ex(node, 0x8005AB48, mem_u32(0x8005AB40), 0);
                mem_w8(model + 1, 2);
                break;
            case 6:
                node_bind_model_ex(node, 0x8005ABA8, mem_u32(0x8005ABA0), 0);
                mem_w8(model + 1, 4);
                break;
            case 7:
                node_bind_model_ex(node, 0x8005AC30, mem_u32(0x8005AC2C), 0);
                mem_w8(model + 1, 4);
                break;
            case 8:
                node_bind_model_ex(node, 0x8005AD40, mem_u32(0x8005AD3C), 0);
                mem_w8(model + 1, 4);
                break;
            case 9:
                node_bind_model_ex(node, 0x8005AE50, mem_u32(0x8005AE4C), 0);
                mem_w8(model + 1, 4);
                break;
            case 10:
                node_bind_model_ex(node, 0x8005ACB8, mem_u32(0x8005ACB4), 0);
                mem_w8(model + 1, 4);
                break;
            case 11: {
                // ? 16-byte per-object records at 0x8005AAA0: +0xD a colour index, +0xE / +0xF cleared
                u32 colour_rec = 0x8005AAA0 + 16u * (u32)(s32)obj16;
                mem_w8(colour_rec + 0xD, 6);
                mem_w8(colour_rec + 0xE, 0);
                mem_w8(colour_rec + 0xF, 0);
                mem_w16(0x80070B14 + 2u * (u32)(s32)obj16, object_fx_colour(obj16));  // ? the object's 5551 colour
                mem_w8(model + 1, 0);
                break;
            }
            default: {  // 12
                s32 r = (s32)rng_main();
                u8 colour = mem_u8(0x80036E1C + (u32)(r % 8));  // u8[8]: the colour indices to pick from
                u32 colour_rec = 0x8005AAA0 + 16u * (u32)(s32)obj16;
                mem_w8(colour_rec + 0xE, 0);
                mem_w8(colour_rec + 0xF, 0);
                mem_w8(colour_rec + 0xD, colour);
                mem_w16(0x80070B14 + 2u * (u32)(s32)obj16, object_fx_colour(obj16));
                mem_w8(model + 1, 0);
                break;
            }
            }
        } else {
            mem_w8(model + 1, 0);
            disp = mem_u32(node + 20);
            mem_w32(disp, mem_u32(disp) | 0x80u);  // hidden
            type_byte = -1;
        }
        changed = 1;
        mem_w8(model + 0, 0);
        mem_w8(model + 3, (u8)type_byte);
    }

    s16 holder16 = (s16)holder;
    s8 prev_holder = mem_s8(model + 2);
    if (holder16 != prev_holder) {
        if (holder16 >= 0) {
            // The render node hangs under the holder's hand node.
            mem_w32(node + 0, 0x8006603C + 5060u * (u32)(s32)holder16);
            mem_w32(model + 0x1C, 0);
            mem_w32(model + 0x10, 0);
            mem_w32(model + 0x14, 0);
            mem_w32(model + 0x18, 0);
            changed = 1;
        } else {
            mem_w32(node + 0, 0);
            const f64 turn_scale = 11.377777777777778;  // f64 at 0x8003B308 (4096 / 360)
            u32 holder_model = A_MODELS + 2852u * (u32)(s32)mem_s8(model + 2);
            mem_w32(model + 0x1C, (u32)(s32)((f64)mem_f32(holder_model + 0x78) * turn_scale));
            mem_w32(model + 0x10, (u32)(s32)((f64)mem_f32(holder_model + 0x83C) * turn_scale));
            mem_w32(model + 0x14, (u32)(s32)((f64)mem_f32(holder_model + 0x840) * turn_scale));
            s32 angle_z = (s32)((f64)mem_f32(holder_model + 0x844) * turn_scale);
            mem_w32(model + 0x04, mem_u32(model + 0x20));
            mem_w32(model + 0x0C, mem_u32(model + 0x28));
            mem_w32(model + 0x08, mem_u32(model + 0x24));
            mem_w32(model + 0x18, (u32)angle_z);
            if (io) {
                io_pos[0] = -mem_f32(model + 0x04);
                io_pos[1] = mem_f32(model + 0x08);
                io_pos[2] = mem_f32(model + 0x0C);
                io_angle[0] = mem_s32(model + 0x10);
                io_angle[1] = mem_s32(model + 0x14);
                io_angle[2] = mem_s32(model + 0x18);
                io_angle[3] = mem_s32(model + 0x1C);
            }
        }
        mem_w8(model + 2, (u8)holder);
    } else if (prev_holder == -1 && mem_s8(model + 3) != -1 && io) {
        mem_wf32(model + 0x04, -io_pos[0]);
        mem_wf32(model + 0x08, io_pos[1]);
        mem_wf32(model + 0x0C, io_pos[2]);
        mem_w32(model + 0x10, (u32)io_angle[0]);
        mem_w32(model + 0x14, (u32)io_angle[1]);
        mem_w32(model + 0x18, (u32)io_angle[2]);
        mem_w32(model + 0x1C, (u32)io_angle[3]);
    }

    if (!(holder16 >= 0 && changed))
        return;
    s32 held_type = mem_s8(model + 3);
    if (held_type < 6) {
        mem_wf32(model + 0x04, -20.0f);
        mem_wf32(model + 0x08, -5.0f);
        mem_wf32(model + 0x0C, 30.0f);
    } else if (held_type < 11) {
        mem_wf32(model + 0x04, 10.0f);
        mem_wf32(model + 0x08, -5.0f);
        mem_wf32(model + 0x0C, 40.0f);
    } else {
        mem_w32(model + 0x04, 0);
        mem_w32(model + 0x08, 0);
        mem_w32(model + 0x0C, 0);
    }
}

// N64 0x800E1920: gives a wrestler a weapon.
// - With `flags` bit 0x04 only when the wrestler's attribute record allows it (its 64-bit flags at +0x38: high
//   word bits 0xC0).
// - Picks a free weapon object (object_free_slot; none: returns 0), sets flags_hi 0x10000 (holding) and the
//   slot's object index (s8 per slot at 0x800F99A0).
// - The type: with bit 0x04 4 (attribute bit 0x40) or 6; else 0 for roster 1795 (+0x02), else a random 3-10.
//   Types below 6 set flags_hi 0x20000.
// - The object's holder is the wrestler's slot; with `flags` bit 0x02 its second type byte copies the first.
// - Returns 1.
// No Mercy: weapon_pick_type (0x80140694).
s32 weapon_pick_type(Wrestler *w, s32 flags) {
    // w->attrs holds the N64 address of the wrestler's attribute record.
    if ((flags & 0x4) && !(mem_u32(w->attrs + offsetof(WrestlerAttrs, traits_hi)) & 0xC0))  // (the low word's mask is 0)
        return 0;
    s8 obj = object_free_slot();
    if (obj == -1)
        return 0;
    w->flags_hi |= flags_hi::HoldingWeapon;  // holding a weapon
    // s8 per slot at 0x800F99A0: the weapon object each slot holds.
    mem_w8(A_HELD_OBJECT + (u32)(s32)(s8)w->slot, (u8)obj);
    s32 type;
    if (flags & 0x4) {
        type = (mem_u32(w->attrs + offsetof(WrestlerAttrs, traits_hi)) & 0x40) ? 4 : 6;
    } else if (w->roster_id == 1795) {  // +0x02: the roster id
        type = 0;
    } else {
        s16 roll = rand_pool_next();
        type = (s32)roll % 8 + 3;
    }
    // The weapon objects: 48 bytes each at 0x800F98E0 (+0 type, +1 type, +2 holder slot, +3 flags).
    u32 rec = A_OBJECTS + 48u * (u32)(s32)obj;
    mem_w8(rec + 0, (u8)type);
    if ((s8)type < 6)
        w->flags_hi |= flags_hi::OneHandedWeapon;
    mem_w8(rec + 2, w->slot);
    if (flags & 0x2)
        mem_w8(rec + 1, mem_u8(rec + 0));
    return 1;
}

// N64 0x800E1AD8: resets the four weapon objects (48 bytes each at 0x800F98E0): the type bytes and the
// holder to -1, the flags byte to 0, the seven words from +4 (position and angles) to 0.
// No Mercy: objects_match_init (0x8014012C).
void objects_match_init() {
    for (s16 i = 0; i < 4; i++) {
        u32 rec = A_OBJECTS + 48u * (u32)(s32)i;
        mem_w8(rec + 0, 0xFF);
        mem_w8(rec + 1, 0xFF);
        mem_w8(rec + 2, 0xFF);
        mem_w8(rec + 3, 0);
        mem_w32(rec + 0x04, 0);
        mem_w32(rec + 0x0C, 0);
        mem_w32(rec + 0x08, 0);
        mem_w32(rec + 0x10, 0);
        mem_w32(rec + 0x18, 0);
        mem_w32(rec + 0x14, 0);
        mem_w32(rec + 0x1C, 0);
    }
}

// N64 0x800E212C: drops the weapon the wrestler holds (flags_hi 0x10000), at the start of most input actions.
// - flags_hi 0x30000 off, the object's holder to -1.
// - object_model_update with no holder.
// - The object's flags byte gets 0x01 (0x09 with flags_lo 0x40, in the ring).
// No Mercy: weapon_release (0x80141880).
void weapon_release(Wrestler *w) {
    if (!(w->flags_hi & flags_hi::HoldingWeapon))  // (the flags_lo half of the mask is 0)
        return;
    w->flags_hi &= (u32)~(flags_hi::HoldingWeapon | flags_hi::OneHandedWeapon);
    s8 obj = mem_s8(A_HELD_OBJECT + (u32)(s32)(s8)w->slot);
    u32 rec = A_OBJECTS + 48u * (u32)(s32)obj;
    s8 type = mem_s8(rec + 1);
    mem_w8(rec + 2, 0xFF);  // no holder
    // The original passes the object's own words (+4: position and four angles) as the record
    // object_model_update reads and writes; the decomp copies them through a host temporary.
    struct { Vec3 pos; s32 angle[4]; } pose;
    pose.pos.x = mem_f32(rec + 0x04);
    pose.pos.y = mem_f32(rec + 0x08);
    pose.pos.z = mem_f32(rec + 0x0C);
    for (s32 k = 0; k < 4; k++)
        pose.angle[k] = mem_s32(rec + 0x10 + 4u * (u32)k);
    object_model_update(obj, -1, type, &pose);
    mem_wf32(rec + 0x04, pose.pos.x);
    mem_wf32(rec + 0x08, pose.pos.y);
    mem_wf32(rec + 0x0C, pose.pos.z);
    for (s32 k = 0; k < 4; k++)
        mem_w32(rec + 0x10 + 4u * (u32)k, (u32)pose.angle[k]);
    u8 object_flags = mem_u8(rec + 3);
    mem_w8(rec + 3, (u8)(object_flags | 0x1));
    if (w->flags_lo & flags_lo::InRing)  // (the flags_hi half of the mask is 0)
        mem_w8(rec + 3, (u8)(object_flags | 0x9));
}

// N64 0x800A67E8: state 0x8D, off-screen weapon fetch: the wrestler is hidden, runs, and comes back in.
// - He runs (animation 3694) for 30 frames, during which a press of A, B, L or R (pressed 0xC030, standard
//   N64 bits) once rolls chance_roll 3 for a weapon.
// - Then he is turned to face in (dir 2, x 0, facing from 0x800E3C98), handed the weapon (weapon_pick_type 2)
//   if the roll won, and runs back in, shown again below z 1250 and running (state 3) below z 1210.
// - Every frame: flags_hi 0x10 (busy).
// - Step 0: count_timer 0, model hidden, move_stat_count(opponent, 85), move_use_count(opponent).
// - Step 1: anim 3694 (mode 1), move by step_vec; the first press (scratch_flags 0x01 clear) rolls chance_roll
//   (self, null, 3): a win sets scratch_flags 0x02; the press sets 0x01. count_timer 30: a won roll whose
//   weapon_pick_type(self, 2) returns 0 loses 0x02; then dir 2, pos.x 0, facing from 0x800E3C98, step_vec from
//   walk_speed(self, null, 2) along the facing; step 2.
// - Step 2: the base animation 10 (mode 1), move by step_vec; z below 1250: model shown; z below 1210: with
//   0x02, run_flags 0x24 cleared and 0x03 set; state 3 (run) at step 2, flags_lo 0x01000000 cleared.
void state_8D_fetch_weapon_off_screen() {
    Wrestler *w = g_cur_wrestler;
    w->flags_hi |= flags_hi::Busy;
    w->flags_lo |= 0;  // ? a 64-bit or's low word: a no-op load/or/store
    switch (w->state_step) {
    case 0:
        w->count_timer = 0;
        wrestler_model_visible((s8)w->slot, 0);
        move_stat_count(g_cur_opponent, 85);
        move_use_count(g_cur_opponent);
        g_cur_wrestler->state_step++;
        [[fallthrough]];
    case 1:
        wrestler_set_anim(g_cur_wrestler, 3694, 1);
        wrestler_translate(g_cur_wrestler, &g_cur_wrestler->step_vec);
        w = g_cur_wrestler;
        // scratch_flags is used as flags here: 0x01 the press is spent, 0x02 the weapon roll won
        if (!(w->scratch_flags & 1) && (g_cur_pressed & (btn::A | btn::B | btn::L | btn::R))) {
            if ((u8)chance_roll(w, nullptr, 3) != 0)
                g_cur_wrestler->scratch_flags |= 2;
            g_cur_wrestler->scratch_flags |= 1;
            w = g_cur_wrestler;
        }
        w->count_timer++;
        if ((s16)w->count_timer < 30)
            return;
        if (w->scratch_flags & 2) {
            if ((u8)weapon_pick_type(w, 2) == 0)
                g_cur_wrestler->scratch_flags &= 0xFFFD;
        }
        w = g_cur_wrestler;
        w->dir = ring_side::Near;
        w->pos.x = 0.0f;  // stored as the word 0
        w->facing = mem_s32(0x800E3C98);  // A_SIDE_ANGLES[2] (2048), the side in dir
        {
            f32 speed = walk_speed(w, nullptr, 2);
            vec_from_angle(g_cur_wrestler->facing, speed, &g_cur_wrestler->step_vec);
        }
        g_cur_wrestler->state_step++;
        return;
    case 2:
        wrestler_set_anim(g_cur_wrestler, (s16)anim_pick(w, 10, 0), 1);
        wrestler_translate(g_cur_wrestler, &g_cur_wrestler->step_vec);
        w = g_cur_wrestler;
        if ((f64)w->pos.z < 1250.0)
            wrestler_model_visible((s8)w->slot, 1);
        w = g_cur_wrestler;
        if (!((f64)w->pos.z < 1210.0))
            return;
        if (w->scratch_flags & 2)
            w->run_flags = (u16)((w->run_flags & (u16)~(run_flags::AtOpponent | run_flags::Whipped)) |
                               (run_flags::Directed | run_flags::ToSide));
        wrestler_set_state_now(g_cur_wrestler, state::Running);
        w = g_cur_wrestler;
        w->state_step = 2;
        w->flags_hi &= 0xFFFFFFFF;  // ? a 64-bit mask's high word: a no-op load/and/store
        w->flags_lo &= (u32)~flags_lo::MoveReversal;
        return;
    default:
        return;
    }
}

// N64 0x800E1B9C: moves the four weapon objects (48-byte records at 0x800F98E0) each frame.
// - Flag byte +3 zero: skipped.
// - Bit 1: falls 10 (y, +8); below 0 (90 with bit 8) the object is removed (+0 / +1 / +2 = -1, +3 = 0).
// - Bits 6 (re-read): flies: vec_from_angle(+0x1C angle, +0x20 speed) added to x / z; speed += +0x24
//   (floored at 1.0); y += +0x28; +0x28 += +0x2C (floored at 1.0).
// No Mercy: objects_update (0x80140A84).
void objects_update() {
    for (s16 i = 0; i < 4; i++) {
        u32 obj = A_OBJECTS + 48u * (u32)(s32)i;
        u8 flags = mem_u8(obj + 3);
        if (flags == 0)
            continue;
        if (flags & 0x1) {  // falling
            f32 y = (f32)((f64)mem_f32(obj + 8) - 10.0);
            mem_wf32(obj + 8, y);
            f32 floor = 0.0f;
            if (mem_u8(obj + 3) & 0x8)
                floor = 90.0f;
            if (y < floor) {
                mem_w8(obj + 0, 0xFF);
                mem_w8(obj + 1, 0xFF);
                mem_w8(obj + 2, 0xFF);
                mem_w8(obj + 3, 0);
            }
        }
        if (!(mem_u8(obj + 3) & 0x6))
            continue;
        Vec3 step;  // sp+16; y not read
        vec_from_angle(mem_s32(obj + 0x1C), mem_f32(obj + 0x20), &step);
        f32 x = mem_f32(obj + 4) + step.x;
        mem_wf32(obj + 4, x);
        f32 z = mem_f32(obj + 0xC) + step.z;
        f32 speed = mem_f32(obj + 0x20) + mem_f32(obj + 0x24);
        f32 y = mem_f32(obj + 8) + mem_f32(obj + 0x28);
        mem_wf32(obj + 0xC, z);
        mem_wf32(obj + 0x20, speed);
        mem_wf32(obj + 8, y);
        if ((f64)speed <= 1.0)
            mem_wf32(obj + 0x20, 1.0f);
        f32 climb = mem_f32(obj + 0x28) + mem_f32(obj + 0x2C);
        mem_wf32(obj + 0x28, climb);
        if ((f64)climb <= 1.0)
            mem_wf32(obj + 0x28, 1.0f);
    }
}

// N64 0x800E1E08: poses the four weapon objects' models.
// - A thrown object (type +1 of 11 or 12) whose model record (0x8007E010, 92 bytes each) byte 0 is 1 is
//   removed first (+0 / +1 / +2 = -1, +3 = 0).
// - Then object_model_update(i, +2, +1, the object's position and angles at +4).
void objects_cleanup() {
    for (s16 i = 0; i < 4; i++) {
        u32 obj = A_OBJECTS + 48u * (u32)(s32)i;
        if ((u32)(mem_u8(obj + 1) - 11) < 2) {
            // byte 0 of the object's model record (No Mercy A_OBJ_MODELS)
            if (mem_u8(A_OBJ_MODELS + 92u * (u32)(s32)i) == 1) {
                mem_w8(obj + 0, 0xFF);
                mem_w8(obj + 1, 0xFF);
                mem_w8(obj + 2, 0xFF);
                mem_w8(obj + 3, 0);
            }
        }
        // the original passes obj + 4 (N64 address) as io: x / y / z f32 at +4 / +8 / +0xC, four s32
        // angles at +0x10 .. +0x1C; object_model_update reads and writes all seven words, so the decomp
        // copies them through a host temporary and back.
        struct {
            Vec3 pos;
            s32 angle[4];
        } pose;
        pose.pos.x = mem_f32(obj + 4);
        pose.pos.y = mem_f32(obj + 8);
        pose.pos.z = mem_f32(obj + 0xC);
        for (s32 k = 0; k < 4; k++)
            pose.angle[k] = mem_s32(obj + 0x10 + 4u * (u32)k);
        object_model_update(i, mem_s8(obj + 2), mem_s8(obj + 1), &pose);
        mem_wf32(obj + 4, pose.pos.x);
        mem_wf32(obj + 8, pose.pos.y);
        mem_wf32(obj + 0xC, pose.pos.z);
        for (s32 k = 0; k < 4; k++)
            mem_w32(obj + 0x10 + 4u * (u32)k, (u32)pose.angle[k]);
    }
}
}  // namespace revenge
