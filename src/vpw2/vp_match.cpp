// vp_match.cpp: see README.md. Ported by difference from src/nomercy/nm_match.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800E6AF0: the match. Runs match_frame (start, frame loop, end) again for as long as the restart flag
// 0x80158740 is set at the end; the flag is cleared before each run.
// No Mercy: match_main (0x800D9960). No difference found (the restart flag is 0x80158740 here, the callee is the whole
// match, match_frame, where No Mercy calls match_globals_init).
void match_main() {
    do {
        mem_w32(0x80158740, 0);  // restart flag (No Mercy's A_RESTART)
        match_frame();
    } while (mem_u32(0x80158740) != 0);
}

// N64 0x800E6B20: the whole match: its start, the frame loop and the end. The loop's state is in locals (registers),
// not globals. Start: music off (fade 2), audio_voices_set(3, 2), four gfx_sync_reset, the pads (rumble_reset(0), mode
// 15), match_load, scene_setup(0), match_setup, the pause menu. Each frame: pads_read; while not paused the opening
// white fade (unless 0x80000) and, once match flag 0x80 is set, the fade to white that ends the loop, then match_tick.
// The pause menu (3 restart, 5 quit, any result > 2 starts the 60-frame end timer); the end timer (it stops at 1: music
// off, match flag 0x80, audio_voices_set(1, 60)); Start (0x1000) on any pad pauses, B or Start (0x5000) on the pausing
// pad unpauses; under 0x8000 any of 0xF03F ends the match in 5 frames. Then match_draw and the music: the picked track
// (music_selected, else the match's track) while the match runs, the winner's theme (match_rule_slot) 90 frames after
// it is over. End: quit runs 0x8012C36C, an end timer without quit clears the result cause; rumble, pads, sounds off,
// music off below track 19; pause_menu_free, match_free, models_reset. Match type 0x80000 skips the fades' first
// part, the pause menu, the pause buttons, the draw and the end's sound handling.
// No Mercy: match_frame (0x800D9AB0). This game's function is the whole match (No Mercy's match_globals_init and
// match_frame in one, with its own frame) and keeps the loop's variables in registers where No Mercy uses globals at
// 0x80151ED0. Differences: no opening-fade delay (the white fade runs from the first frame); no players count and pause
// mask (any of the four pads pauses, under no match-type rule); no entrance wait and no area-change reload; no check
// of any wrestler's flags8c 0x8000 before pausing; the "no fades / no pause" type bit is 0x80000 (No Mercy 0x8000000)
// and the "any button ends" bit 0x8000 (No Mercy 0x2000000); no 300-frame hold of the picked track (a -1 from
// music_selected falls back to the match's track at once) and the music fade is always 8 (No Mercy 30 / 8); at the
// end quit calls 0x8012C36C
// (No Mercy only clears the cause without quit), and the end runs rumble_reset(1), one pads_read and sfx_stop_all(0)
// before the music check (No Mercy: sfx_stop_all, music check, then three pads_read / gfx_sync_reset rounds), the
// music-off threshold is track 19 (No Mercy 22), there is no 0x2000000 audio_voices_set(3, 4) and no match_unload;
// the start calls audio_voices_set(3, 2) once (No Mercy four times) and nullsub_1(0x8009D5D4).
void match_frame() {
    s32 track_start = mem_u8(0x8009D5E8);  // fp: the match's music track (No Mercy's A_MATCH_TRACK 0x800A10F0)
    s32 open_fade = 1;                     // s6: the opening white fade runs (fade_out_step's result)
    s32 track = 0;                         // s0: the track music_update plays
    s32 theme_delay = 90;                  // s7: frames after the match is over before the winner's theme
    u16 music_on = 0;                      // sp+22: the match music has started
    func_800164FC(0, 2, 0);                // music_update (No Mercy's music_update(0, 2, 0))
    audio_voices_set(3, 2);
    s32 paused = 0;                        // s3: pause_menu_update's result (0 playing)
    s32 pause_pad = 0;                     // s2: the pad (1-4) that paused, 0 none
    s32 done = 0;                          // s4: leave the frame loop
    s32 end_timer = 0;                     // s1: frames until the loop ends
    u16 quit = 0;                          // sp+30: pause option 5
    nullsub_1(mem_s8(0x8009D5D4));         // ? an empty function, passed the s8 at 0x8009D5D4
    gfx_sync_reset();
    gfx_sync_reset();
    gfx_sync_reset();
    gfx_sync_reset();
    rumble_reset(0);
    func_800049E8(15);  // pads_mode_set (No Mercy's pads_mode_set(15))
    match_load();
    scene_setup(0);
    match_setup();
    pause_menu();
    gfx_sync_reset();

    do {
        pads_read(0);
        if ((s16)paused == 0) {
            if (!(g_match_type & 0x80000)) {
                if ((s16)open_fade != 0)
                    open_fade = fade_out_step(255, 255, 255);
                // The match is over (match flag 0x80): fade to white; done when the fade has finished.
                if ((mem_u8(0x80175791) & 0x80) && fade_in_step(255, 255, 255) == 0)
                    done = 1;
            } else if (mem_u8(0x80175791) & 0x80) {
                done = 1;
            }
            if (done == 0)
                match_tick();
        }

        if (!(g_match_type & 0x80000)) {
            paused = pause_menu_update((s16)pause_pad);
            s32 p = (s16)paused;
            if (p >= 2) {
                if (p != 2) {
                    // 3: restart (match_main runs the match again); 5: quit; any other result > 2 too (no flag).
                    // All start the 60-frame end timer.
                    if (p == 3) {
                        mem_w32(0x80158740, 1);
                    } else if (p == 5) {
                        quit = 1;
                    }
                    end_timer = 60;
                }
                pause_pad = 0;
            }
        }

        bool stop_sfx = false;
        s32 e = (s16)end_timer;
        if (e != 0) {
            if (e < 2) {
                // The timer stops at 1 (never decremented to 0): every frame from here until the white fade ends
                // the loop: music off, match flag 0x80, audio_voices_set(1, 60).
                track_start = 0;
                track = 0;
                mem_w8(0x80175791, (u8)(mem_u8(0x80175791) | 0x80));
                audio_voices_set(1, 60);
            } else {
                end_timer = end_timer - 1;
            }
        } else {
            u32 type = g_match_type;
            if (type & 0x80000) {
                stop_sfx = true;
            } else if ((s16)pause_pad != 0) {
                // B or Start on the pausing pad: unpause. 0x8009B156 + 12 x pad: the pad's pressed buttons (No
                // Mercy's g_pads[i].pressed).
                s32 i = (s16)pause_pad - 1;
                if (mem_u16(0x8009B156 + 12 * i) & 0x5000)
                    pause_pad = 0;
            } else if ((s16)open_fade == 0 && !(mem_u8(0x80175791) & 0x80) && mem_s16(0x8016C014) == 0) {
                if (!(type & 0x8000)) {
                    for (u32 i = 0; i < 4; i++) {
                        if (mem_u16(0x8009B156 + 12 * i) & 0x1000)
                            pause_pad = (s32)(i + 1);
                    }
                } else {
                    // Type 0x8000: any button ends the match in 5 frames.
                    for (u32 i = 0; i < 4; i++) {
                        if (mem_u16(0x8009B156 + 12 * i) & 0xF03F)
                            end_timer = 5;
                    }
                }
            }
        }

        if (!stop_sfx && (g_match_type & 0x80000))
            stop_sfx = true;
        if (stop_sfx) {
            func_8001600C(0);  // sfx_stop_all (No Mercy's sfx_stop_all(0))
        } else {
            func_800F0054((s16)paused);  // match_draw (No Mercy's match_draw(paused))
            if (music_on != 0) {
                if (mem_s16(0x8016C010) != 0) {
                    // The match is over (No Mercy's A_RESULT_SHOWN).
                    if (mem_s16(0x8009B184) != 0 && match_hud_hidden())
                        mem_w16(0x8009B184, 0);  // animation sound events off (No Mercy's A_SOUND_ON)
                    if ((quit | (u32)((u32)end_timer << 16 != 0)) != 0) {
                        track = 0;
                    } else if ((s16)theme_delay > 0) {
                        theme_delay = theme_delay - 1;
                    } else {
                        track = func_800E8A08();  // match_rule_slot: the winner's theme
                    }
                } else {
                    track = func_800F051C();  // music_selected
                    if ((s16)track < 0)
                        track = track_start;
                }
                func_800164FC((s16)track, (u16)8, -128);  // music_update(track, fade 8, -128)
            } else if (mem_s16(0x8016C014) == 0) {
                music_on = 1;
                track = track_start;
            }
        }
    } while (done == 0);

    // The end of the match.
    if (!(g_match_type & 0x80000)) {
        if (quit != 0)
            func_8012C36C();  // ? on a quit from the pause menu
        else if ((s16)end_timer != 0)
            mem_w32(0x8009D5DC, 0);  // the result cause (No Mercy's A_RESULT_CAUSE): a restart or other option
        rumble_reset(1);
        pads_read(0);
        func_8001600C(0);  // sfx_stop_all
        if ((s16)track < 19) {
            func_800164FC(0, 0, 0);  // music off
            audio_voices_set(3, 2);
            gfx_sync_reset();
            gfx_sync_reset();
        }
        gfx_sync_reset();
        gfx_sync_reset();
    }
    pause_menu_free();  // the original also loads a0 = the restart flag (0x80158740), which pause_menu_free does not read
    match_free();
    models_reset();
}

// N64 0x800E8AA4: empty.
// No Mercy: match_tick_stub (0x800DBB80). No difference found.
void match_tick_stub(s32) {}  // match_tick passes it the s16 at 0x8015DBAE

// N64 0x800EFC10: sets up the match's scene: 0x8003FDB0 = 1 when the byte 0x800A4055 is 1 (else 0), the graphics
// thread (480), the cameras (0x8015D7A0 / 0x8015D7A8) from the default view (eye 0, 400, 500 to target 0, 150, 0), the
// light (0, 400, 0), the view angle 0 and the camera floats at 0x8015D910-0x8015D940; the ropes, the ring (the
// wrestler count and the arena 0x800B5D14), the HUD, the barrier; for all four slots a model (models_init with the
// name 0x80175124 when > 0, else 1 with bank 0; the bank from 0x800A35B8, 0 when negative), the camera's joint mirror
// cleared, the floor snap and node tree, the model pose; slots with name < 0 are then hidden. Then the white fade quad
// (alpha 0x8015D803), voices, 0x800EAA28 with the slot count, the results screen, 0x80016B54 and 0x80016DC4.
// No Mercy: match_setup (0x800E1980). No arena argument (ring_build reads 0x800B5D14 and gets the wrestler count);
// 0x8003FDB0 is set from 0x800A4055 == 1 (No Mercy clears its A_GFX_BUSY); ropes_build / ring_build / hud_init /
// barrier_update where No Mercy has arena_build / arena_props_build / weapon_models_build / barrier_update (hud_init
// takes no argument and comes here, before the models; the count byte goes to 0x800EAA28 after voices_reset); the
// models are 5500 bytes a slot (No Mercy 6160); the fade quad is always white (no reload check); 0x80016B54 and
// 0x80016DC4 follow the results screen; no camera mode / saved option at the end.
void match_setup() {
    if (mem_u8(0x800A4055) == 1)
        mem_w16(0x8003FDB0, 1);
    else
        mem_w16(0x8003FDB0, 0);
    gfx_thread_init(480);
    gfx_flag_clear(0x8015D7A0, 0x8015D7A0 + 8);
    anim_system_init();
    mem_w16(0x8015D800, 0);  // the slots with a wrestler (No Mercy's A_WRESTLER_COUNT)
    for (u32 i = 0; i < 4; i++) {
        if (mem_s16(0x80175124 + 2 * i) >= 0)  // the slot's name id (-1 empty)
            mem_w16(0x8015D800, (u16)(mem_u16(0x8015D800) + 1));
    }
    // The default camera: eye (0, 400, 500), target (0, 150, 0) (No Mercy's A_CAM_PARAMS).
    mem_w32(0x8015D948, 0);
    mem_w32(0x8015D954, 0);
    mem_w32(0x8015D95C, 0);
    mem_wf32(0x8015D94C, 400.0f);
    mem_wf32(0x8015D950, 500.0f);
    mem_wf32(0x8015D958, 150.0f);
    camera_set(0x8015D948);
    // The two camera records from the eye (0x8015D8E4) and target (0x8015D8F0) camera_set wrote.
    camera_set_view(0x8015D7A0, mem_f32(0x8015D8E4), mem_f32(0x8015D8E8), mem_f32(0x8015D8EC), mem_f32(0x8015D8F0),
                    mem_f32(0x8015D8F4), mem_f32(0x8015D8F8));
    camera_set_view(0x8015D7A8, mem_f32(0x8015D8E4), mem_f32(0x8015D8E8), mem_f32(0x8015D8EC), mem_f32(0x8015D8F0),
                    mem_f32(0x8015D8F4), mem_f32(0x8015D8F8));
    vec3_set(0x8015D8FC, 0.0f, 400.0f, 0.0f);  // the light direction
    lights_init();
    mem_wf32(0x8015D90C, 0.0f);  // the view angle
    mem_w16(0x8016C012, 0);
    mem_w16(0x8015D960, 0xFFFF);
    static const f32 kCamFloats[12] = {0.0f, 400.0f, 400.0f, 0.0f, 0.0f, 0.0f, 0.0f, 400.0f, 400.0f, 0.0f, 0.0f, 0.0f};
    for (u32 k = 0; k < 12; k++)
        mem_wf32(0x8015D914 + 4 * k, kCamFloats[k]);
    mem_wf32(0x8015D910, 16.0f);
    ropes_build();
    ring_build(mem_s16(0x8015D800), mem_u8(0x800B5D14));
    hud_init();
    barrier_update();
    for (u32 i = 0; i < 4; i++) {
        s32 name;
        if (mem_s16(0x80175124 + 2 * i) > 0) {
            name = mem_u16(0x80175124 + 2 * i);
            u32 bank = mem_u32(0x800A35B8 + 4 * i);  // the slot's name bank (No Mercy's A_SLOT_BANK)
            mem_w16(0x800A44D0 + 2 * i, (u16)bank);  // the bank the model is built with (No Mercy's A_MODEL_BANK)
            if ((s16)bank < 0)
                mem_w16(0x800A44D0 + 2 * i, 0);
        } else {
            name = 1;
            mem_w16(0x800A44D0 + 2 * i, 0);
        }
        s32 slot = (s16)i;
        for (u32 k = 0; k < 5; k++)
            mem_w32(0x8015D7B0 + 20 * i + 4 * k, 0);  // the camera's joint mirror (No Mercy's A_JOINT_MIRROR)
        models_init(slot, (s16)name, mem_s16(0x800A44D0 + 2 * i));
        u32 nodes = 0x80092900 + 5500 * i;  // the slot's model nodes (No Mercy's A_MODEL_NODES)
        camera_floor_snap(nodes, 0x8015D7B0 + 20 * i);
        node_tree_update(nodes);
        func_80014A40(slot, 90.0f, 0.0f);  // wrestler_model_update (No Mercy's wrestler_model_update(slot, 90, 0))
        mem_w8(0x8009D5C8 + i, 0);  // No Mercy's A_SLOT_SHOWN
        if (mem_s16(0x80175124 + 2 * i) < 0)
            wrestler_model_visible(slot, 0);
    }
    mem_w16(0x8015D802, 255);  // the fade alpha (No Mercy's A_FADE_ALPHA)
    node_init(0x8015D808, 5, 0.0f, 0.0f, 0.0f);  // the full-screen fade quad node
    fade_quad_build(0x8015D808, 255, 255, 255, mem_u8(0x8015D803));
    node_tree_update(0x8015D808);
    voices_reset();
    func_800EAA28(mem_u8(0x8015D801));  // the low byte of the wrestler count (No Mercy passes it to hud_init)
    results_screen_build();
    func_80016B54();
    func_80016DC4();
}

// N64 0x800F032C: frees the match's scene: gfx_sync_end, the four wrestler models (and their 0x8009D5C8 bytes),
// 0x800218AC, the fade node's buffers, the voices, the ring, the rope sides, the HUD, the weapon models, 0x80016C2C,
// 0x80016FCC; 0x8003FDB0 cleared.
// No Mercy: match_free (0x800E2110). The order and the callees differ: 0x800218AC (No Mercy arena_props_free) right
// after the models, then the fade node, voices, ring_free, rope_side_free (no No Mercy counterpart), hud_free_all,
// hud_free_nodes, weapon_models_free (after the HUD here, before the fade node in No Mercy), and two calls No Mercy
// does not make (0x80016C2C, 0x80016FCC) where No Mercy has match_texts_free.
void match_free() {
    gfx_sync_end();
    for (u32 i = 0; i < 4; i++) {
        wrestler_model_free((s16)i);
        mem_w8(0x8009D5C8 + i, 0);
    }
    func_800218AC();
    node_free_buffers(0x8015D808);
    voices_stop();
    ring_free();
    rope_side_free();
    hud_free_all();
    hud_free_nodes();
    weapon_models_free();
    func_80016C2C();
    func_80016FCC();
    mem_w16(0x8003FDB0, 0);
}

// N64 0x801275C0: loads the match's logic side. The match RNG seeded from rng_main, skipping (sum of the four name ids
// & 31) draws; 0x80175B50, the match flags (0x80175790 / 91) and the phase 0x8015DBA0 cleared; type 0x8000: 14 in
// 0x8009C1C0, 8 in 0x800A1B91 and 3 in each of 0x8009B0C0-C6. Rule 0x80000 set when the byte 0x800A4053 is 3, else
// cleared. Type bit 0x40000 recomputed: set for 0x400 with a line-up count at 0x8009B0D0. Under rule 0x10000: rules
// 0x720 cleared and 7 set, 0x8009C1C0 / 0x800A4050 cleared, rule 0x02 cleared when 0x800A4048 is 0 and 0x01 when
// 0x800A2430 is 0. The name ids per slot (0x80175124), the files 630, 632 and 634-639, match_load_wrestlers. Per slot:
// flags_e9 / flags_f1 cleared; in a 0x100 match slots 2-3 get flags_e9 1 when the partner's attribute record (slot & 1)
// has the same name, else e9 = f1 = 2. Then the pads (0x800A24B0 to 0x80175B58).
// No Mercy: match_load (0x80113E30). No `reload` argument and no area-change path; no phase / g_tables_intact /
// collision segments, no buffers allocated, no arena copies; the RNG seeding comes first (No Mercy after the buffers);
// a 0x80175B50 word and the phase word are cleared here; the 0x8000 branch (No Mercy 0x2000000) writes 14 to
// 0x8009C1C0 and 8 to 0x800A1B91 (No Mercy: 7 to its time-limit option); the rule 0x80000 set / clear from 0x800A4053
// and the whole rule 0x10000 block are new; the elimination bits are 0x400 / 0x40000 (No Mercy 0x4000 / 0x4000000);
// one name array (No Mercy two) and no banks, and the records are not cleared; eight files (630, 632, 634-639) to fixed
// addresses (No Mercy ten, one into the move records); per slot no attrs pointer and no wrestler_set_size; the tag
// rule is type 0x100 alone (No Mercy (0x11000) == 0x1000 without 0x80000) and compares only the name, without the
// bank or rule 0x400000; no slot-3 0x20000 rule; no falls, fall times, tallies, elimination masks or result flags.
void match_load() {
    // The four name ids as selected (No Mercy's A_SLOT_NAME_IN).
    u32 sum = mem_u32(0x800A0730) + mem_u32(0x800A0734) + mem_u32(0x800A0738) + mem_u32(0x800A073C);
    rng_seed_match((s32)(sum & 0x1F));
    u32 type = g_match_type;
    mem_w16(0x80175B50, 0);
    mem_w8(0x80175791, 0);  // the match flags (No Mercy's g_match_flags[1], [0])
    mem_w8(0x80175790, 0);
    mem_w32(0x8015DBA0, 0);  // match_tick's phase
    if (type & 0x8000) {
        mem_w8(0x8009C1C0, 14);
        mem_w8(0x800A1B91, 8);
        u32 p = 0x8009B0C6;  // written from the top down, as the asm walks it
        for (s32 k = 3; k >= 0; k--, p -= 2)
            mem_w16(p, 3);
    }
    if (mem_u8(0x800A4053) == 3)
        g_match_rules = g_match_rules | 0x80000;
    else
        g_match_rules = g_match_rules & 0xFFF7FFFF;
    u32 t = g_match_type;
    g_match_type = t & 0xFFFBFFFF;
    if ((t & 0x400) && mem_u8(0x8009B0D0) != 0)  // a line-up count (No Mercy's A_LINEUP)
        g_match_type = (t & 0xFFFBFFFF) | 0x40000;
    u32 rules = g_match_rules;
    if (rules & 0x10000) {
        s8 b = mem_s8(0x800A4048);
        rules = (rules & 0xFFFFF8DF) | 7;
        g_match_rules = rules;
        mem_w8(0x8009C1C0, 0);
        mem_w8(0x800A4050, 0);
        if (b == 0)
            g_match_rules = rules & 0xFFFFFFFD;
        if (mem_s8(0x800A2430) == 0)
            g_match_rules = g_match_rules & 0xFFFFFFFE;
    }
    for (u32 i = 0; i < 4; i++)
        mem_w16(0x80175124 + 2 * i, (u16)mem_u32(0x800A0730 + 4 * i));  // the name ids (-1 empty)
    u32 info[8][4];  // file_read's info records (sp+16, +32, ... +128)
    file_read(info[0], 630, 0x800A24C0);
    file_read(info[1], 632, 0x8016D0B0);
    file_read(info[2], 634, 0x800917D0);
    file_read(info[3], 635, 0x800917D0 + 720);
    file_read(info[4], 636, 0x800917D0 + 1440);
    file_read(info[5], 637, 0x800917D0 + 2160);
    file_read(info[6], 638, 0x800917D0 + 2880);
    file_read(info[7], 639, 0x800917D0 + 3600);
    match_load_wrestlers();
    for (s32 i = 0; i < 4; i++) {
        Wrestler *w = &g_wrestlers[i];
        w->flags_e9 = 0;
        w->flags_f1 = 0;
        if ((g_match_type & 0x100) && i >= 2) {
            u32 k = (u32)(i & 1) * 60;
            // The partner's attribute record (0x8009C3B0 + 60 x slot) +0x2E: its name id.
            if (mem_s16(0x8009C3DE + k) == mem_s16(0x80175124 + 2 * (u32)i)) {
                w->flags_e9 = 1;
            } else {
                w->flags_e9 = 2;
                w->flags_f1 = 2;
            }
        }
    }
    for (u32 i = 0; i < 4; i++)
        mem_w32(0x80175B58 + 4 * i, mem_u32(0x800A24B0 + 4 * i));  // the pad driving each slot (No Mercy's A_SLOT_PAD)
}

// N64 0x801278FC: per slot with a name (0x80175124 != -1): its attribute data (slot_load_b) and move set
// (0x8014D03C into the slot's 60-byte attribute record at 0x8009C3B0) from the roster records (305 bytes each). In an
// elimination match (0x400) the record is team_member's (+0x7D): with line-ups (0x40000) team_member is the sum of the
// line-up counts (0x8009B0D0) of the pads before this one and team_size (+0x7E) that plus this pad's; else team_member
// is the slot.
// No Mercy: match_load_wrestlers (0x80114348). No difference found beyond the numbers: the match bits are 0x400 /
// 0x40000 (No Mercy 0x4000 / 0x4000000), the roster records 305 bytes (No Mercy 276) with the attribute data at
// 0x8009819C and the move set at 0x800980D4 (200 bytes before it; No Mercy 0xB8 after the moves), the attribute
// records 60 bytes (No Mercy 64).
void match_load_wrestlers() {
    for (s32 i = 0; i < 4; i++) {
        u32 attrs = 0x8009C3B0 + 60 * (u32)i;
        if (mem_s16(0x80175124 + 2 * (u32)i) == -1)
            continue;
        Wrestler *w = &g_wrestlers[i];
        if (g_match_type & 0x400) {
            if (g_match_type & 0x40000) {
                u32 sum = 0;
                for (s32 j = 0; j < i; j++)
                    sum += mem_u8(0x8009B0D0 + (u32)j);
                wf<u8>(w, 0x7D) = (u8)sum;                                   // team_member
                wf<u8>(w, 0x7E) = (u8)(mem_u8(0x8009B0D0 + (u32)i) + sum);  // team_size
            } else {
                wf<u8>(w, 0x7D) = (u8)i;
            }
            slot_load_b(i, 0x8009819C + 305u * wf<u8>(w, 0x7D));
            func_8014D03C(i, 0x800980D4 + 305u * wf<u8>(w, 0x7D), attrs);  // moveset_unpack
        } else {
            slot_load_b(i, 0x8009819C + 305u * (u32)i);
            func_8014D03C(i, 0x800980D4 + 305u * (u32)i, attrs);
        }
    }
}

// N64 0x80128708: records an abandoned match: a fall with no winners or losers (four -1s for both), cause 0x100800,
// with the stats; and no results copy (0x8015DBB0 = 1).
// No Mercy: match_abort_draw (0x80116328). The cause word is 0x100800 (No Mercy 0x1400); the flag is 0x8015DBB0.
void match_abort_draw() {
    s32 none[4] = {-1, -1, -1, -1};
    match_record_fall(none, none, 0x100800, 1);
    mem_w32(0x8015DBB0, 1);  // No Mercy's A_NO_RESULTS
}

// N64 0x80140808: seeds the match RNG from rng_main: the state (0x8015DCB0), `skip` more rng_main draws thrown away,
// the increment (0x8015DCB4, odd), then the 32-entry pool (0x8015DCB8) from rng_match.
// No Mercy: rng_seed_match (0x8012DF70). No difference found.
void rng_seed_match(s32 skip) {
    mem_w32(0x8015DCB0, rng_main());  // g_rng_match_seed
    for (s32 i = 0; i < skip; i++)
        rng_main();
    mem_w32(0x8015DCB4, rng_main() | 1);  // the increment
    for (s32 i = 0; i < 32; i++)
        mem_w16(0x8015DCB8 + 2 * (u32)i, (u16)rng_match());  // the random pool (No Mercy's g_rand_pool)
}

// N64 0x8014CF70: reads wrestler data file `file` (u16) into a 256-byte stack buffer and unpacks it into the slot's
// 60-byte attribute record (0x8009C3B0 + 60 x slot).
// No Mercy: slot_load_a (0x8013CAF0). No difference found beyond the numbers: the attribute records are 60 bytes at
// 0x8009C3B0 (No Mercy 64 at 0x8009FE78).
void slot_load_a(s32 slot, s32 file) {
    // The 256-byte buffer is on the N64 stack (sp+16), which has no address here; 0x807FF000 + 16 stands in for it
    // as No Mercy's A_STACK does.
    u32 info[4];  // file_read's info record (sp+272)
    file_read(info, (u16)file, 0x807FF000 + 16);
    wrestler_data_unpack(0x8009C3B0 + (u32)slot * 60, 0x807FF000 + 16);
}

// N64 0x8014CFF0: reads move-set file `file` (u16) into a 256-byte stack buffer (sp+16) and unpacks it for
// the slot (func_8014D03C, No Mercy's moveset_unpack, with `attrs`). No caller.
// No Mercy: moveset_load (0x8013CB60). No difference found (identical machine code).
void moveset_load(s32 slot, s32 file, u32 attrs) {
    // ? The buffer lives on the N64 stack, which has no address here; the unpacker reads it from RAM, so it
    // stands in at a fixed RDRAM address as No Mercy's A_STACK (0x807FF000) does. vpw2 has no such constant yet.
    const u32 stack_buf = 0x807FF000u + 16;
    u32 info[4];  // file_read's info record (sp+272)
    file_read(info, (u16)file, stack_buf);
    func_8014D03C(slot, stack_buf, attrs);
}

}  // namespace vpw2
