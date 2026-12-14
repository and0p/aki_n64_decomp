// wm_match.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_match.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x800E1B90: the match. Runs match_run (start, frame loop, end) again for as long as the restart flag
// 0x80153F10 is set at the end; the flag is cleared before each run.
// No Mercy: match_main (0x800D9960). No difference found (the restart flag is 0x80153F10, the callee is
// match_run, No Mercy's match_run).
void match_main() {
    do {
        mem_w32(A_MATCH_RESTART, 0);  // the restart flag (No Mercy's A_MATCH_RESTART)
        match_run();         // No Mercy's match_run
    } while (mem_u32(A_MATCH_RESTART) != 0);
}

// N64 0x800EA9B0: sets up the match's scene.
// No Mercy: match_setup (0x800E1980).
// - Takes no arena argument; no A_TLUT_GREYSCALE clear at the start.
// - ropes_build() and ring_build(count, byte 0x800B1014) where No Mercy has arena_build(arena); no weapon models.
// - The fade quad is always white (no area-reload black); no results-screen / camera-mode block at the end.
// Steps:
// - The graphics thread, the cameras (A_CAMS / A_CAMS + 8) from the default view (eye 0, 400, 500 to target
//   0, 150, 0 in the block at 0x801588B8), the light (0, 400, 0), the view angle 0, the camera floats.
// - The ropes, the ring (wrestler count and the byte 0x800B1014), the props, the barrier.
// - For all four slots: a model (wrestler_model_load with the roster name when > 0, else 1 with bank 0; the bank
//   from 0x8009DF78, 0 when negative), the slot's camera points cleared, the floor snap and node tree, the model
//   pose; slots with name < 0 are then hidden.
// - Then the white fade quad (alpha A_FADE_ALPHA + 1), the voices, the HUD and the text layer.
void match_setup() {
    gfx_thread_init();  // the original passes a0 = 480; gfx_thread_init (0x80001410) never reads it
    gfx_frame_clear(A_CAMS, A_CAMS + 8);
    anim_system_init();
    mem_w16(A_WRESTLER_COUNT, 0);
    for (u32 i = 0; i < 4; i++) {
        if (mem_s16(A_SLOT_ROSTER + 2 * i) >= 0)
            mem_w16(A_WRESTLER_COUNT, (u16)(mem_u16(A_WRESTLER_COUNT) + 1));
    }
    // The default camera block (No Mercy's A_CAM_OUT): eye (0, 400, 500), target (0, 150, 0).
    mem_w32(A_CAM_OUT, 0);
    mem_w32(0x801588C4, 0);
    mem_w32(0x801588CC, 0);
    mem_wf32(0x801588BC, 400.0f);
    mem_wf32(0x801588C0, 500.0f);
    mem_wf32(0x801588C8, 150.0f);
    camera_set(A_CAM_OUT);
    camera_set_view(A_CAMS, mem_f32(A_CAM_VIEW_BLOCK), mem_f32(A_CAM_VIEW_BLOCK + 4), mem_f32(A_CAM_VIEW_BLOCK + 8),
                    mem_f32(A_CAM_VIEW_TARGET), mem_f32(A_CAM_VIEW_TARGET + 4), mem_f32(A_CAM_VIEW_TARGET + 8));
    camera_set_view(A_CAMS + 8, mem_f32(A_CAM_VIEW_BLOCK), mem_f32(A_CAM_VIEW_BLOCK + 4), mem_f32(A_CAM_VIEW_BLOCK + 8),
                    mem_f32(A_CAM_VIEW_TARGET), mem_f32(A_CAM_VIEW_TARGET + 4), mem_f32(A_CAM_VIEW_TARGET + 8));
    vec3_set(A_MATCH_LIGHT_POS, 0.0f, 400.0f, 0.0f);  // the match light position (No Mercy's A_MATCH_LIGHT_POS)
    lights_init();
    mem_wf32(A_CAM_ROLL, 0.0f);
    mem_w16(A_CAM_REQUEST, 0);
    mem_w16(A_MUSIC_SELECTED, 0xFFFF);
    static const f32 kCamFloats[12] = {0.0f, 400.0f, 400.0f, 0.0f, 0.0f, 0.0f, 0.0f, 400.0f, 400.0f, 0.0f, 0.0f, 0.0f};
    for (u32 k = 0; k < 12; k++)
        mem_wf32(A_CAM_CUR + 4 * k, kCamFloats[k]);  // A_CAM_CUR[6], then A_CAM_GOAL[6]
    mem_wf32(A_CAM_PULL, 16.0f);
    ropes_build();
    ring_build(mem_s16(A_WRESTLER_COUNT), mem_u8(A_MATCH_ARENA));  // ? 0x800B1014: a byte setting (ring kind?)
    arena_props_build();
    barrier_update();
    for (u32 i = 0; i < 4; i++) {
        s32 name;
        if (mem_s16(A_SLOT_ROSTER + 2 * i) > 0) {
            name = mem_u16(A_SLOT_ROSTER + 2 * i);
            u32 bank = mem_u32(A_SLOT_BANK_IN + 4 * i);  // the slot's model bank (s32, stored as its low half)
            mem_w16(A_MODEL_BANK + 2 * i, (u16)bank);   // the model bank used (No Mercy's A_MODEL_BANK)
            if ((s16)bank < 0)
                mem_w16(A_MODEL_BANK + 2 * i, 0);
        } else {
            name = 1;
            mem_w16(A_MODEL_BANK + 2 * i, 0);
        }
        s32 slot = (s16)i;
        for (u32 k = 0; k < 5; k++)
            mem_w32(A_SLOT_POINTS + 20 * i + 4 * k, 0);  // the slot's camera points (No Mercy's A_SLOT_POINTS)
        wrestler_model_load(slot, (s16)name, mem_s16(A_MODEL_BANK + 2 * i));
        u32 nodes = A_MODEL_NODES + 5500 * i;
        camera_floor_snap(nodes, A_SLOT_POINTS + 20 * i);
        node_tree_update(nodes);
        wrestler_model_update(slot, 90.0f, 0.0f);  // No Mercy's wrestler_model_update
        mem_w8(A_SLOT_LOW_HEALTH + i, 0);         // No Mercy's A_SLOT_LOW_HEALTH
        if (mem_s16(A_SLOT_ROSTER + 2 * i) < 0)
            wrestler_model_visible(slot, 0);
    }
    mem_w16(A_FADE_ALPHA, 255);
    node_init(A_FADE_NODE, 5, 0.0f, 0.0f, 0.0f);
    fade_quad_build(A_FADE_NODE, 255, 255, 255, mem_u8(A_FADE_ALPHA + 1));
    node_tree_update(A_FADE_NODE);
    rumble_patterns_clear();
    hud_init(mem_u8(A_WRESTLER_COUNT + 1));  // No Mercy's hud_init, with the wrestler count's low byte
    text_layer_build();
}

// N64 0x800EADBC: draws a frame. `paused` is the pause state.
// No Mercy: match_draw (0x800E1E60).
// - The model lift is the model's own translation.y when |translation.z| > 400 (No Mercy: arena_ramp_height when
//   translation.z > 800).
// - The arena tick passes -1.0f; ropes_tick and glare_update run with objects_draw.
// Steps:
// - The HUD-hidden byte, the camera, the draw call for this frame's camera record (the view angle in radians, eye
//   and target), the barrier; the arena ticks (ring_tick(-1.0)) unless paused.
// - Per slot with a name: its node modes, its model (passing the model's translation.y when |translation.z| > 400,
//   else 0), and the light on one of them, rotating with the frame count (frame % slots == the slot's place among
//   the present ones).
// - Unless paused (and, with the HUD hidden, only on a new replay frame): ropes, objects, glare. Then voices, scene
//   depth, scene nodes, the HUD, the results page, the scene and the wrestlers.
// - gfx_sync, then flips the camera record and counts the frame.
void match_draw(s32 paused) {
    mem_w8(A_HUD_HIDDEN, (u8)match_hud_hidden());
    s32 pause_state = (s16)paused;
    camera_update(pause_state);
    s32 cam_index = mem_s32(0x8014CCB8);  // the camera record index (No Mercy's A_CAM_INDEX)
    f32 angle = (f32)((f64)mem_f32(A_CAM_ROLL) * mem_f64(0x8014F3B0));  // pi / 180 (double)
    camera_view_build_no_horizon(A_CAMS + ((u32)cam_index << 3), angle, mem_f32(A_CAM_VIEW_BLOCK),
                                 mem_f32(A_CAM_VIEW_BLOCK + 4), mem_f32(A_CAM_VIEW_BLOCK + 8), mem_f32(A_CAM_VIEW_TARGET),
                                 mem_f32(A_CAM_VIEW_TARGET + 4), mem_f32(A_CAM_VIEW_TARGET + 8));
    barrier_update();
    if (pause_state == pause_result::Running)
        ring_tick(-1.0f);  // No Mercy's arena_tick (no argument there)
    u32 present = 0;
    for (u32 i = 0; i < 4; i++) {
        if (mem_s16(A_SLOT_ROSTER + 2 * i) < 0)
            continue;
        s32 slot = (s16)i;
        wrestler_node_modes_pick(slot);  // No Mercy's wrestler_node_modes_pick
        u32 model = A_MODELS + 2480 * i;
        f32 lift = 0.0f;
        if (400.0 < (f64)absf_b(mem_f32(model + 0x14)))  // |translation.z|
            lift = mem_f32(model + 0x10);                // translation.y
        wrestler_model_update(slot, 90.0f, lift);  // No Mercy's wrestler_model_update
        // divu: the frame count and the slot count (sign-extended s16) divide unsigned; the original traps
        // (break) on a zero count, which cannot happen with a slot present.
        u32 n = (u32)(s32)mem_s16(A_WRESTLER_COUNT);
        if (WM_REMU(mem_u32(0x8014CCBC), n) == present)  // the frame count (No Mercy's A_FRAME_COUNT)
            light_set(A_MODEL_NODES + 5500 * i, A_MATCH_LIGHT_POS, mem_u8(0x8014CCB6), mem_u8(0x8014CCB7));
        present++;
    }
    if ((paused & 0xFFFF) == 0) {
        if (mem_s8(A_HUD_HIDDEN) == 0 || (u8)replay_new_frame() != 0) {
            ropes_tick();
            objects_draw();
            glare_update();
        }
    }
    rumble_patterns_update((s16)(paused | mem_u16(A_RESULT_SHOWN)));
    scene_depth_update();
    scene_nodes_sort(1);
    hud_draw_all(pause_state);
    results_page_draw();
    scene_draw();
    wrestler_models_load_tick();
    gfx_sync(A_CAMS + ((u32)mem_s32(0x8014CCB8) << 3));
    mem_w32(0x8014CCB8, mem_u32(0x8014CCB8) ^ 1);
    mem_w32(0x8014CCBC, mem_u32(0x8014CCBC) + 1);
}

// N64 0x800EB098: frees the match's scene: gfx_sync_end, the four wrestler models (and their 0x80097490 bytes), the
// props, the fade node's buffers, the voices, the ring, the ropes, the animation system, the HUD and the arena.
// No Mercy: match_free (0x800E2110). No weapon_models_free and no match_texts_free; ring_free and rope_side_free
// are called here (after rumble_patterns_stop), and anim_system_free / hud_free_nodes come before match_texts_free.
void match_free() {
    gfx_sync_end();
    for (u32 i = 0; i < 4; i++) {
        // (the asm also steps a pointer through A_SLOT_ROSTER here that it never reads)
        wrestler_model_free((s16)i);
        mem_w8(A_SLOT_LOW_HEALTH + i, 0);  // No Mercy's A_SLOT_LOW_HEALTH
    }
    arena_props_free();
    node_free_buffers(A_FADE_NODE);
    rumble_patterns_stop();
    ring_free();
    rope_side_free();
    anim_system_free();
    hud_free_nodes();
    match_texts_free();
    mem_w16(A_TLUT_GREYSCALE, 0);
}

// N64 0x80122EBC: records an abandoned match: a fall with no winners or losers (four -1 bytes, one buffer passed as
// both), cause 0x100800, with the stats; and no results copy (the halfword 0x801589E2 = 1).
// No Mercy: match_abort_draw (0x80116328). The cause word is 0x100800 (No Mercy 0x1400); the lists are s8 bytes and
// one buffer is passed for both; the no-results flag is a halfword store at 0x801589E2 (No Mercy a word).
void match_abort_draw() {
    s8 none[4];
    for (s16 i = 0; i < 4; i++)
        none[i] = -1;
    match_record_fall(none, none, (result_cause::Draw | result_cause::MatchOver), 1);  // ? the cause bits: Draw | MatchOver in No Mercy's terms
    mem_w16(A_NO_RESULTS, 1);  // No Mercy's A_NO_RESULTS
}

// N64 0x8013B3C8: seeds the match RNG from rng_main: the state (A_RNG_MATCH_STATE), `skip` (s8) more rng_main
// draws thrown away, the increment (A_RNG_MATCH_INC, odd), then the 32-entry pool (0x80158B28) from rng_match.
// No Mercy: rng_seed_match (0x8012DF70). `skip` is read as an s8 and counted with an s16 (No Mercy s32).
void rng_seed_match(s32 skip) {
    mem_w32(A_RNG_MATCH_STATE, rng_main());
    for (s16 i = 0; i < (s8)skip; i++)
        rng_main();
    mem_w32(A_RNG_MATCH_INC, rng_main() | 1);
    for (s16 i = 0; i < 32; i++)
        mem_w16(A_RAND_POOL + 2 * (u32)i, (u16)rng_match());  // the random pool (No Mercy's g_rand_pool)
}

// N64 0x80147E10: reads wrestler data file `file` (u16) into a 256-byte stack buffer and unpacks it into the slot's
// 60-byte attribute record (A_ATTRS + 60 x slot).
// No Mercy: slot_load_a (0x8013CAF0). The attribute records are 60 bytes (No Mercy 64); the slot is taken as s16.
void slot_load_a(s32 slot, s32 file) {
    // ? The 256-byte buffer is on the N64 stack (sp+16), which has no address here; 0x807FF000 + 16 stands in for
    // it as No Mercy's A_STACK does (wm_globals.h has no A_STACK yet).
    const u32 stack_buffer = A_STACK + 16;
    u32 info[4];  // file_read's info record (sp+272)
    file_read(info, (u16)file, stack_buffer);
    wrestler_data_unpack(A_ATTRS + (u32)(s32)(s16)slot * 60, stack_buffer);
}

// N64 0x80147EA0: reads move-set file `file` (u16) into a 256-byte stack buffer (sp+16) and unpacks it for the
// slot (moveset_unpack with `attrs`).
// No Mercy: moveset_load (0x8013CB60). No difference found.
void moveset_load(s32 slot, s32 file, u32 attrs) {
    // ? The buffer lives on the N64 stack; 0x807FF000 + 16 stands in for it as No Mercy's A_STACK does.
    const u32 stack_buffer = A_STACK + 16;
    u32 info[4];  // file_read's info record (sp+272)
    file_read(info, (u16)file, stack_buffer);
    moveset_unpack((s16)slot, stack_buffer, attrs);
}

// N64 0x80122458: per slot with a roster entry (A_SLOT_ROSTER != -1): its attribute data (slot_load_b) and move set
// (moveset_unpack into the slot's 60-byte attribute record) from the roster records (244 bytes each).
// No Mercy: match_load_wrestlers (0x80114348). Records are 244 bytes (No Mercy 276), attribute records 60 (64); the
// match type bits are 0x400 (elimination) and 0x40000 (line-ups); team_member / team_size are bytes +0x63 / +0x64.
// - In an elimination match the record is team_member's: with line-ups team_member is the sum of the line-up counts
//   (0x8009029C) of the pads before this one and team_size that plus this pad's; else team_member is the slot.
// - Otherwise the record is the slot's.
void match_load_wrestlers() {
    for (s16 i = 0; i < 4; i++) {
        if (mem_s16(A_SLOT_ROSTER + 2 * (s32)i) == -1)
            continue;
        Wrestler *w = &g_wrestlers[i];
        if (g_match_type & match_type::Elimination) {
            if (g_match_type & match_type::LineUps) {
                u32 lineup_start = 0;
                for (s16 j = 0; j < i; j++)
                    lineup_start += mem_u8(A_LINEUP_SIZE + j);  // the line-up sizes (No Mercy A_LINEUP_SIZE)
                w->team_member = (u8)lineup_start;  // team_member
                w->team_size = (u8)(lineup_start + mem_u8(A_LINEUP_SIZE + i));  // team_size
            } else {
                w->team_member = (u8)i;
            }
            slot_load_b(i, A_ROSTER_RECORD_DATA + 244u * w->team_member);
            moveset_unpack(i, A_ROSTER_RECORDS + 244u * w->team_member, A_ATTRS + 60u * (u32)i);  // the roster records
        } else {
            slot_load_b(i, A_ROSTER_RECORD_DATA + 244u * (u32)i);
            moveset_unpack(i, A_ROSTER_RECORDS + 244u * (u32)i, A_ATTRS + 60u * (u32)i);
        }
    }
}

}  // namespace wm2000
