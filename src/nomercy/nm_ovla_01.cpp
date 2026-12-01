// ovl_a 0x800D9960-0x800DACD4: the start of the shared base overlay that ovl_b / ovl_c / ovl_d run beside (the
// game thread loads ovl_a at 0x800D9960 and the partner at 0x80106760, then enters 0x800D9960). Here: the entry and
// session loop (set-up, the per-frame tick until the partner says done, teardown), the frame timer, the menu pad
// reader with key repeat, a looped menu sound, the 175-bit save flag block 0x800BD910 and the 9 flag tables that
// filter lists by it. Static port from the asm, not yet run against a recording.
#include "nm_funcs.h"
#include "nm_ovla_01.h"
#include "nm_libultra.h"
#include "nm_main_anim_setup.h"
#include "nm_main_arena.h"
#include "nm_main_arena_fx.h"
#include "nm_main_attires.h"
#include "nm_main_boot.h"
#include "nm_main_gfx_audio.h"
#include "nm_main_hands_sfx.h"
#include "nm_main_model_nodes.h"
#include "nm_main_model_tex.h"
#include "nm_main_models.h"
#include "nm_main_music.h"
#include "nm_main_object_models.h"
#include "nm_main_objects_draw.h"
#include "nm_main_pads.h"
#include "nm_main_ropes.h"
#include "nm_main_scene.h"

namespace nm {

namespace {

enum : u32 {
    // Main segment.
    A_CONTEXT = 0x80097FD8,       // u8: the game's context, set by game_thread per overlay pair (3 ovl_b, 0 ovl_c,
                                  // 2 ovl_d, 1 the match ovl_e; nm_main_objects_draw.cpp game_thread)
    A_ITEM_FLAGS = 0x800BD910,    // u8[25]: 175 flag bits (bit n in byte n / 8, bit n % 8); a copy of the save's
                                  // block at save buffer + 27495 (ovla_800E2C7C / ovla_800E2C44)
    A_PADS = 0x8009EDA0,          // g_pads (Pad[4], 12 bytes each; host mirror)
    A_SOUND_ON = 0x8009EDD4,      // s16: animation sound events play (nm_main_anim_setup.cpp)
    A_ARENA_ID = 0x800BD5A0,      // u8: the arena to build (nm_match.cpp copies it to 0x8016B340)
    A_SLOT_BYTES = 0x80091CB5,    // u8[4] 0x80091CB5-0x80091CB8, set to 0xFF at set-up (meaning unknown)
    A_DEPTH_ARG = 0x800A9580,     // s16: passed with the mean depth to ovla_800DEC8C (meaning unknown)
    A_MODEL_NODES = 0x80091CC0,   // g_model_nodes: 28 nodes x 220 bytes = 6160 a slot; +24 the draw byte
    // ovl_a data / bss.
    A_FRAME_COUNT = 0x800F2950,   // s32: frames this session (cleared at set-up, +1 per ovla_frame)
    A_PADS_LIVE = 0x800F2954,     // s32: pads connected from port 1 up without a gap (menu_pad_update)
    A_TIME_NOW = 0x800F2960,      // u64: microseconds at the last time_usec_sample (hi word, lo at +4)
    A_TIME_PREV = 0x800F2968,     // u64: the sample before that
    A_FRAME_INDEX = 0x800F2974,   // s32: 0 / 1, the frame record being drawn
    A_DRAWS = 0x800F2978,         // s32: frames drawn (+1 per ovla_frame_draw)
    A_LOOP_SFX = 0x800F297C,      // s32: handle of the looped sound 1024, -1 none
    A_LOOP_VOL = 0x800F2980,      // s32: its volume (0-127 after clamping)
    A_TABLE16 = 0x800F3B3C,       // s32[16]: read by tab16_offsets_*; zero in the image (filled at run time)
    A_ITEM_FILES = 0x80103240,    // s16[9]: the flag table file per kind: 19056 19053 19051 19052 19048 19055
                                  // 19054 19049 19050 (copied to the stack by the original)
    A_ITEM_FILE_ID = 0x80103860,  // s16: file now in A_ITEM_TABLE
    A_ITEM_TABLE = 0x80103870,    // the loaded flag table (at most 1024 bytes): records of three big-endian s16
                                  // (key, sub, flag); sub -1 = a record for the key itself; ends with all three < 0
    A_PAD_SEL_SEEN = 0x801059F4,  // s32: last A_PAD_SEL seen (-1 at set-up); a change clears the repeat timers
    A_PAD_SEL = 0x80104CFC,       // s32: the pad the menus read: 0-3 that port, 4+ pads_merge (5 all four)
    A_FRAMES = 0x801059E0,        // the two 8-byte frame records drawn alternately (gfx_sync)
    A_SCENE_ROOT = 0x80105900,    // the scene's node tree root (node_tree_update)
    A_REPEAT_TIMERS = 0x80106328, // u8[4][16]: per pad and button, the key-repeat timer
    A_HALF_FRAMES = 0x80106428,   // s32: (frames elapsed + 1) / 2
    A_PAD_UNK_6498 = 0x80106498,  // u16: cleared each menu_pad_update
    A_LAST_FB = 0x8010651C,       // u32: word +0 of the frame record just handed to gfx_sync
    A_FRAMES_ELAPSED = 0x801064C0,// s32: 60 Hz frames since the last draw (frames_elapsed)
    A_MENU_PAD = 0x80106638,      // Pad-like record (12 bytes): +0 status pointer, +4 held, +6 pressed, +8 pressed
                                  // or repeated, +10 stick x, +11 stick y
    A_MENU_HELD = 0x8010663C,
    A_MENU_PRESSED = 0x8010663E,
    A_MENU_REPEAT = 0x80106640,
    A_MENU_STICK_X = 0x80106642,
    A_MENU_STICK_Y = 0x80106643,
    A_PAD_REPEAT = 0x80106646,    // u16[4]: per pad, buttons pressed this frame or repeating
};

constexpr u32 NODE_SIZE = 220;
constexpr u32 SLOT_NODES = 6160;

// Pad word +0: the address of the port's OSContStatus (pads_init), kept in N64 byte order in the host mirror.
u32 pad_status_addr(s32 i) {
    const u8 *b = g_pads[i]._unk00;
    return (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | (u32)b[3];
}

// mem_copy(0x8009EDA0 + 12 i, A_MENU_PAD, 12) of the original, field by field since g_pads is a host mirror.
void pad_copy_to_menu(s32 i) {
    const Pad &p = g_pads[i];
    for (u32 b = 0; b < 4; b++)
        mem_w8(A_MENU_PAD + b, p._unk00[b]);
    mem_w16(A_MENU_PAD + 4, p.held);
    mem_w16(A_MENU_PAD + 6, p.pressed);
    mem_w16(A_MENU_PAD + 8, p.released);
    mem_w8(A_MENU_PAD + 10, (u8)p.stick_x);
    mem_w8(A_MENU_PAD + 11, (u8)p.stick_y);
}

u8 context() { return mem_u8(A_CONTEXT); }

}  // namespace

// N64 0x800D9960: ovl_a's entry (game_thread's overlay_entry jumps here): ovla_run.
void ovla_entry() { ovla_run(); }

// N64 0x800D997C: one session of a menu-side overlay pair. anim_index_build; music_update(-1, 0, 0) (stop);
// gfx_sync_reset; ovla_setup; scene_setup(1) (the hand meshes); ovla_scene_build; gfx_sync_reset; then
// ovla_frame until it returns nonzero (the partner overlay is done; it has already run ovla_session_end);
// gfx_sync_end, gfx_sync_reset, ovla_scene_free, gfx_sync_reset, models_reset.
void ovla_run() {
    anim_index_build();
    music_update(-1, 0, 0);
    gfx_sync_reset();
    ovla_setup();
    scene_setup(1);
    ovla_scene_build();
    gfx_sync_reset();
    while (ovla_frame() == 0) {
    }
    gfx_sync_end();
    gfx_sync_reset();
    ovla_scene_free();
    gfx_sync_reset();
    models_reset();
}

// N64 0x800D9A10: sets flag n (0-174) of A_ITEM_FLAGS; other n (unsigned compare) do nothing.
void item_flag_set(s32 n) {
    if ((u32)n >= 175)
        return;
    s32 q = n >> 3;  // the original rounds toward zero (n + 7 when negative); n is 0-174 here
    u32 a = A_ITEM_FLAGS + (u32)q;
    mem_w8(a, (u8)(mem_u8(a) | (1u << (n - (q << 3)))));
}

// N64 0x800D9A5C: 1 when flag n (0-174) of A_ITEM_FLAGS is set, else 0 (also for n out of range).
u8 item_flag_test(s32 n) {
    if ((u32)n >= 175)
        return 0;
    s32 q = n >> 3;
    return (mem_u8(A_ITEM_FLAGS + (u32)q) & (1u << (n - (q << 3)))) != 0;
}

// N64 0x800D9AB0: looks `id` (with `sub`) up in flag table `kind` (0-8). Returns 0 for kind >= 9 (unsigned 16-bit);
// 2 for a negative id. Kind 4 with id 0x10 uses table 5 and searches for `sub` in place of id. Loads the table
// (item_table_load(A_ITEM_FILES[kind])), then walks its records (key, rsub, flag) up to the terminator (all three
// negative): a record with key == id and rsub == sub or rsub == -1 counts as found, and returns 1 at once when its
// flag (item_flag_test) is set. After the walk: 0 when some record matched (none flagged), 2 when none did. Callers
// use the low byte. (Guess: a set flag means the entry is still locked; item_table_list keeps only results 0.)
s32 item_table_check(s32 kind, s32 id, s32 sub) {
    if ((u16)kind >= 9)
        return 0;
    if ((s16)id < 0)
        return 2;
    s32 k = kind;
    s32 key = id;
    if ((s16)kind == 4 && (s16)id == 0x10) {
        k = 5;
        key = sub;
    }
    item_table_load(mem_s16(A_ITEM_FILES + 2u * (u32)(s32)(s16)k));
    s32 found = 0;
    s16 want = (s16)key;
    s16 want_sub = (s16)sub;
    u32 p = A_ITEM_TABLE;
    s16 r0, r1, r2;
    do {
        r0 = (s16)(mem_u8(p) << 8 | mem_u8(p + 1));
        r1 = (s16)(mem_u8(p + 2) << 8 | mem_u8(p + 3));
        r2 = (s16)(mem_u8(p + 4) << 8 | mem_u8(p + 5));
        p += 6;
        if (r0 == want && (r1 == want_sub || r1 == -1)) {
            found = 1;
            if (item_flag_test(r2) != 0)
                return 1;
        }
    } while (r0 >= 0 || r1 >= 0 || r2 >= 0);
    return (found ^ 1) << 1;
}

// N64 0x800D9CC0: loads archive file `file` into A_ITEM_TABLE unless it is the one there (A_ITEM_FILE_ID). Only a
// file whose unpacked size (file_lookup out[2], signed) is under 1025 is read and recorded; a bigger one is skipped
// and the old table (and id) stay.
void item_table_load(s32 file) {
    if ((s16)file == mem_s16(A_ITEM_FILE_ID))
        return;
    u32 info[4];
    file_lookup(info, (u16)file);
    if ((s32)info[2] < 1025) {
        u32 rec[4];
        file_read(rec, (u16)file, A_ITEM_TABLE);
        mem_w16(A_ITEM_FILE_ID, (u16)file);
    }
}

// N64 0x800D9D34: clears flag n (0-174) of A_ITEM_FLAGS; other n do nothing.
void item_flag_clear(s32 n) {
    if ((u32)n >= 175)
        return;
    s32 q = n >> 3;
    u32 a = A_ITEM_FLAGS + (u32)q;
    mem_w8(a, (u8)(mem_u8(a) & ~(1u << (n - (q << 3)))));
}

// N64 0x800D9D84: clears all 25 bytes of A_ITEM_FLAGS (0x800BD928 down to 0x800BD910).
void item_flags_clear_all() {
    for (s32 i = 24; i >= 0; i--)
        mem_w8(A_ITEM_FLAGS + (u32)i, 0);
}

// N64 0x800D9DA8: sets all 25 bytes of A_ITEM_FLAGS to 0xFF (0x800BD928 down to 0x800BD910).
void item_flags_set_all() {
    for (s32 i = 24; i >= 0; i--)
        mem_w8(A_ITEM_FLAGS + (u32)i, 0xFF);
}

// N64 0x800D9DD0: a loop over 173..0 (174 passes) with an empty body (a per-flag loop whose work was compiled out); no effect.
// Leaves v0 = -1.
void item_flags_empty_loop() {
    for (s32 i = 174 - 1; i >= 0; i--) {
    }
}

// N64 0x800D9DE8: fills `out` (s16 list at an N64 address) from flag table `kind` and returns the count; 0 for
// kind >= 9 (unsigned 16-bit) or out == 0. Kind 4 with id 0x10 reads table 5. Walking the records (key, rsub, flag)
// to the terminator (all three negative), each id goes in at most once (a linear search of what is already there):
// - rsub == -1: the key, when item_table_check(k, key, -1) is 0 (no record of the key itself flagged; k = the table
//   read, 5 for kind 4 / id 0x10, so the check does not redirect again);
// - else, for key == id only: rsub, when item_table_check(k, id, rsub) is 0 (neither the key's own records nor
//   (id, rsub)'s flagged).
// So the list is every unflagged top-level key, plus id's unflagged sub-entries, in table order. Not terminated.
s32 item_table_list(s32 kind, s32 id, u32 out) {
    if ((u16)kind >= 9 || out == 0)
        return 0;
    s32 k = kind;
    s16 want = (s16)id;
    if ((s16)kind == 4 && want == 0x10)
        k = 5;
    s16 kk = (s16)k;
    item_table_load(mem_s16(A_ITEM_FILES + 2u * (u32)(s32)kk));
    s32 n = 0;
    u32 w = out;
    u32 p = A_ITEM_TABLE;
    s16 r0, r1, r2;
    do {
        r0 = (s16)(mem_u8(p) << 8 | mem_u8(p + 1));
        r1 = (s16)(mem_u8(p + 2) << 8 | mem_u8(p + 3));
        r2 = (s16)(mem_u8(p + 4) << 8 | mem_u8(p + 5));
        p += 6;
        s16 add;
        if (r1 == -1) {
            if ((u8)item_table_check(kk, r0, -1) != 0)
                continue;
            add = r0;
        } else {
            if (r0 != want)
                continue;
            if ((u8)item_table_check(kk, r0, r1) != 0)
                continue;
            add = r1;
        }
        s32 j = 0;
        for (; j < n; j++)
            if (mem_s16(out + 2u * (u32)j) == add)
                break;
        if (j != n)
            continue;
        mem_w16(w, (u16)add);
        w += 2;
        n++;
    } while (r0 >= 0 || r1 >= 0 || r2 >= 0);
    return n;
}

// N64 0x800DA078: loads A_ITEM_FLAGS from the save buffer (ovla_800E2C7C).
void item_flags_load() { ovla_800E2C7C(); }

// N64 0x800DA094: writes A_ITEM_FLAGS into the save buffer and saves (ovla_800E2C44).
void item_flags_save() { ovla_800E2C44(); }

// N64 0x800DA0B0: session set-up. gfx_flag_clear(A_FRAMES, A_FRAMES + 8); gfx_sync_none; gfx_thread_init (the
// original passes 480, unread); pads_mode_set(15) (all four pads); attires_alloc; seven ovl_a set-ups; tex_pal_load(1)
// in between; ovla_800E19BC(A_FRAMES); ovla_800DEAAC unless context 2 (ovl_d); ovla_800DD1EC; the partner's set-up
// (0x80106760). Then the ovl_a globals: 0x801066DC = 8, 0x801056E8 = 128, 0x80104CE8 = 0, 0x801064BC / B8 / B4 / B0 =
// -1, 0x80106660-0x8010666C = 0, 0x80105814 = 0, 0x80104CD0 = 0, 0x80106680 = 64, A_PAD_SEL_SEEN = -1; clears the
// key-repeat timers; A_FRAME_COUNT = 0; time_usec_sample (starts the frame timer); A_SLOT_BYTES 0x80091CB8 down to
// 0x80091CB5 = 0xFF; music_master_volume_set(127).
void ovla_setup() {
    gfx_flag_clear(A_FRAMES, A_FRAMES + 8);
    gfx_sync_none();
    gfx_thread_init();
    pads_mode_set(15);
    attires_alloc();
    ovla_800E7238();
    ovla_800DF1F0();
    tex_pal_load(1);
    ovla_800E49FC();
    ovla_800E347C();
    ovla_800E30DC();
    ovla_800E3664();
    ovla_800E2C7C();  // item_flags_load: the save's flag block into A_ITEM_FLAGS
    ovla_800E451C();
    ovla_800E19BC(A_FRAMES);
    if (context() != 2)
        ovla_800DEAAC();
    ovla_800DD1EC();
    ovlc_80106760();
    mem_w32(0x801066DC, 8);
    mem_w8(0x801056E8, 128);
    mem_w32(0x80104CE8, 0);
    mem_w32(0x801064BC, (u32)-1);
    mem_w32(0x801064B8, (u32)-1);
    mem_w32(0x801064B4, (u32)-1);
    mem_w32(0x801064B0, (u32)-1);
    mem_w32(0x80106660, 0);
    mem_w32(0x80106664, 0);
    mem_w32(0x80106668, 0);
    mem_w32(0x8010666C, 0);
    mem_w32(0x80105814, 0);
    mem_w32(0x80104CD0, 0);
    mem_w8(0x80106680, 64);
    mem_w32(A_PAD_SEL_SEEN, (u32)-1);
    for (s32 i = 0; i < 4; i++)
        for (s32 b = 15; b >= 0; b--)
            mem_w8(A_REPEAT_TIMERS + 16u * (u32)i + (u32)b, 0);
    mem_w32(A_FRAME_COUNT, 0);
    time_usec_sample();
    for (s32 i = 3; i >= 0; i--)
        mem_w8(A_SLOT_BYTES + (u32)i, 0xFF);
    music_master_volume_set(127);
}

// N64 0x800DA26C: ends the session when the partner's frame says done (from ovla_frame): gfx_sync_reset; stops the
// looped sound (menu_loop_sfx(0)); the partner's teardown (0x8010677C); ovla_800DF608(1); texts_free;
// ovla_800E4AC0; ovla_800DD298; the empty ovla_800DEC5C unless context 2; ovla_800E7404; attires_free;
// weapon_off_mask_build (the match's weapon-off mask from the options just chosen).
void ovla_session_end() {
    gfx_sync_reset();
    menu_loop_sfx(0);
    ovlc_8010677C();
    ovla_800DF608(1);
    texts_free();
    ovla_800E4AC0();
    ovla_800DD298();
    if (context() != 2)
        ovla_800DEC5C();
    ovla_800E7404();
    attires_free();
    weapon_off_mask_build();
}

// N64 0x800DA2EC: builds the session's scene: anim_system_init; A_SOUND_ON = 0 (no animation sounds);
// ovla_800E5C30; arena_props_build; each slot 0-3 models_init(slot, 0, 0) and wrestler_nodes_mode_set(slot, 128);
// arena_build(A_ARENA_ID) unless context 0 (ovl_c); main_80015D2C(1); arena_scenery_show(0) (ring scenery hidden).
void ovla_scene_build() {
    anim_system_init();
    mem_w16(A_SOUND_ON, 0);
    ovla_800E5C30();
    arena_props_build();
    for (s32 s = 0; s < 4; s++) {
        models_init((s16)s, 0, 0);
        wrestler_nodes_mode_set((s16)s, 128);
    }
    if (context() != 0)
        arena_build(mem_u8(A_ARENA_ID));
    main_80015D2C(1);
    arena_scenery_show(0);
}

// N64 0x800DA388: frees the scene: wrestler_model_free for slots 0-3, arena_props_free, hud_free_all, arena_free
// unless context 0, ovla_800E5D50.
void ovla_scene_free() {
    for (s32 s = 0; s < 4; s++)
        wrestler_model_free((s16)s);
    arena_props_free();
    hud_free_all();
    if (context() != 0)
        arena_free();
    ovla_800E5D50();
}

// N64 0x800DA3F4: the mean (integer, rounded toward zero) of (s32) f32 +40 of the record that each slot's model
// node 1 points to (+20; 0x80091D9C + 6160 x slot), over the slots whose node is not hidden (draw byte +24 bit
// 0x80 clear) and has a record; 0x7FFFFFFF when there are none. (+40 is likely the draw record's sort key,
// shadows_update.)
s32 wrestlers_mean_depth() {
    s32 result = 0x7FFFFFFF;
    s32 sum = 0;
    s32 count = 0;
    u32 node = A_MODEL_NODES + NODE_SIZE;
    for (s32 i = 0; i < 4; i++, node += SLOT_NODES) {
        if (mem_u8(node + 24) & 0x80)
            continue;
        u32 rec = mem_u32(node + 20);
        if (rec == 0)
            continue;
        count++;
        sum += (s32)mem_f32(rec + 40);
    }
    if (count != 0)
        result = sum / count;
    return result;
}

// N64 0x800DA494: A_TIME_NOW = osGetTime() * 64 / 3000 (OS_CYCLES_TO_USEC: microseconds), as 64-bit unsigned.
void time_usec_sample() {
    unsigned long long t = osGetTime() << 6;
    unsigned long long us = func_80040130(t, 3000);
    mem_w32(A_TIME_NOW, (u32)(us >> 32));
    mem_w32(A_TIME_NOW + 4, (u32)us);
}

// N64 0x800DA4DC: frames since the last call: A_TIME_PREV = A_TIME_NOW; gfx_sync_none (waits for the gfx thread);
// time_usec_sample; returns the low word of (now - prev + 8333) / 16666 (microseconds to 60 Hz frames, rounded).
s32 frames_elapsed() {
    u32 hi = mem_u32(A_TIME_NOW);
    u32 lo = mem_u32(A_TIME_NOW + 4);
    mem_w32(A_TIME_PREV, hi);
    mem_w32(A_TIME_PREV + 4, lo);
    gfx_sync_none();
    time_usec_sample();
    unsigned long long now = (unsigned long long)mem_u32(A_TIME_NOW) << 32 | mem_u32(A_TIME_NOW + 4);
    unsigned long long prev = (unsigned long long)mem_u32(A_TIME_PREV) << 32 | mem_u32(A_TIME_PREV + 4);
    return (s32)(u32)func_80040130(now - prev + 8333, 16666);
}

// N64 0x800DA568: draws one frame. Unless context 2, ovla_800E2388(this frame's record A_FRAMES + 8 x
// A_FRAME_INDEX); node_tree_update(A_SCENE_ROOT); ovla_800DEA70 unless context 2; barrier_update; ovla_800E6274(slot,
// A_FRAME_COUNT) for slots 0-3; objects_draw; arena_tick unless context 0; shadows_update; scene_nodes_select(1);
// unless context 2, ovla_800DEC8C(wrestlers_mean_depth(), A_DEPTH_ARG); A_FRAMES_ELAPSED = frames_elapsed() (waits
// for the gfx thread); ovla_800E6EBC; ovla_800DF744; scene_draw; gfx_sync(the frame record); then A_LAST_FB = the
// record's word +0, A_FRAME_INDEX ^= 1, A_DRAWS += 1.
void ovla_frame_draw() {
    if (context() != 2)
        ovla_800E2388(A_FRAMES + 8u * mem_u32(A_FRAME_INDEX));
    node_tree_update(A_SCENE_ROOT);
    if (context() != 2)
        ovla_800DEA70();
    barrier_update();
    for (s32 s = 0; s < 4; s++)
        ovla_800E6274(s, mem_s32(A_FRAME_COUNT));
    objects_draw();
    if (context() != 0)
        arena_tick();
    shadows_update();
    scene_nodes_select(1);
    if (context() != 2) {
        s32 d = wrestlers_mean_depth();
        ovla_800DEC8C(d, mem_s16(A_DEPTH_ARG));
    }
    mem_w32(A_FRAMES_ELAPSED, (u32)frames_elapsed());
    ovla_800E6EBC();
    ovla_800DF744();
    scene_draw();
    gfx_sync(A_FRAMES + 8u * mem_u32(A_FRAME_INDEX));
    u32 idx = mem_u32(A_FRAME_INDEX);
    u32 fb = mem_u32(A_FRAMES + 8u * idx);
    u32 draws = mem_u32(A_DRAWS);
    mem_w32(A_FRAME_INDEX, idx ^ 1);
    mem_w32(A_DRAWS, draws + 1);
    mem_w32(A_LAST_FB, fb);
}

// N64 0x800DA6D8: sets the volume of sound `handle` (nothing when handle < 0), clamped to 0-127
// (func_80027884).
void sfx_volume_set_clamped(s32 handle, s32 vol) {
    if (handle < 0)
        return;
    vol &= ~(vol >> 31);  // negative -> 0
    if (vol >= 127)
        vol = 127;
    func_80027884((u32)handle, (s16)vol);
}

// N64 0x800DA710: the looped menu sound (sfx_play(1024)). vol != 0: starts it if not playing (A_LOOP_SFX < 0),
// keeps vol as its volume when vol > 0 (a negative vol keeps the old one), sets the volume
// (sfx_volume_set_clamped) and returns 1. vol == 0: stops it when playing and returns -1 (A_LOOP_SFX = -1), else 0.
s32 menu_loop_sfx(s32 vol) {
    if (vol != 0) {
        if (mem_s32(A_LOOP_SFX) < 0)
            mem_w32(A_LOOP_SFX, (u32)sfx_play(1024));
        if (vol > 0)
            mem_w32(A_LOOP_VOL, (u32)vol);
        sfx_volume_set_clamped(mem_s32(A_LOOP_SFX), mem_s32(A_LOOP_VOL));
        return 1;
    }
    s32 h = mem_s32(A_LOOP_SFX);
    if (h < 0)
        return 0;
    sfx_stop_if_playing((u32)h);
    mem_w32(A_LOOP_SFX, (u32)-1);
    return -1;  // v0 is left at the -1 just stored
}

// N64 0x800DA7A4: A_MENU_PAD as the union of several pads: clears repeat / pressed / held (in that order), then for
// the first n live pads (n = A_PADS_LIVE, at most 4 for mode 5, else at most 2) ORs in held, pressed and the repeat
// word (A_PAD_REPEAT), and tracks each stick axis' largest and smallest value (both start at 0). Each axis takes the
// largest when -smallest < largest, else the smallest (so the one further from centre; a tie goes to the
// smallest). Word +0 and +8 (released) are not written.
void pads_merge(s32 mode) {
    s32 xmax = 0, xmin = 0, ymax = 0, ymin = 0;
    mem_w16(A_MENU_REPEAT, 0);
    mem_w16(A_MENU_PRESSED, 0);
    mem_w16(A_MENU_HELD, 0);
    s32 n;
    if (mode == 5) {
        n = mem_s32(A_PADS_LIVE);
        if (n >= 5)
            n = 4;
    } else {
        n = mem_s32(A_PADS_LIVE);
        if (n >= 3)
            n = 2;
    }
    for (s32 i = 0; i < n; i++) {
        mem_w16(A_MENU_HELD, (u16)(mem_u16(A_MENU_HELD) | g_pads[i].held));
        mem_w16(A_MENU_PRESSED, (u16)(mem_u16(A_MENU_PRESSED) | g_pads[i].pressed));
        mem_w16(A_MENU_REPEAT, (u16)(mem_u16(A_MENU_REPEAT) | mem_u16(A_PAD_REPEAT + 2u * (u32)i)));
        s32 x = g_pads[i].stick_x;
        if (xmax < x)
            xmax = x;
        if (x < xmin)
            xmin = x;
        s32 y = g_pads[i].stick_y;
        if (ymax < y)
            ymax = y;
        if (y < ymin)
            ymin = y;
    }
    mem_w8(A_MENU_STICK_X, (u8)(-xmin < xmax ? xmax : xmin));
    mem_w8(A_MENU_STICK_Y, (u8)(-ymin < ymax ? ymax : ymin));
}

// N64 0x800DA90C: the menus' pad read, each frame. pads_read(1); when A_PAD_SEL changed since the last frame, clears
// all key-repeat timers and records it. A_PADS_LIVE = the number of pads connected from port 1 up without a gap
// (OSContStatus errno, pad word +0 -> +3, == 0). Per pad, A_PAD_REPEAT[i] = the buttons pressed this frame (timer =
// 4) or repeating: a held button counts its timer down by 1 (u8) and repeats when the old value had bit 0x80 (it
// had wrapped past 0), timer = 1; so a held button repeats 6 frames after the press, then every 3. Then the menu
// pad A_MENU_PAD: A_PAD_SEL 4 or more, pads_merge(A_PAD_SEL); else a copy of that pad with +8 = its repeat word.
// Clears A_PAD_UNK_6498. (The original's a0 at the end is A_PAD_SEL, loaded after pads_read; it takes no argument.)
void menu_pad_update() {
    pads_read(1);
    s32 sel = mem_s32(A_PAD_SEL);
    if (sel != mem_s32(A_PAD_SEL_SEEN)) {
        for (s32 i = 0; i < 4; i++)
            for (s32 b = 15; b >= 0; b--)
                mem_w8(A_REPEAT_TIMERS + 16u * (u32)i + (u32)b, 0);
        mem_w32(A_PAD_SEL_SEEN, (u32)sel);
    }
    mem_w32(A_PADS_LIVE, 0);
    for (s32 i = 0; i < 4; i++) {
        u32 rep = A_PAD_REPEAT + 2u * (u32)i;
        u32 timers = A_REPEAT_TIMERS + 16u * (u32)i;
        if (mem_u8(pad_status_addr(i) + 3) == 0 && mem_s32(A_PADS_LIVE) == i)
            mem_w32(A_PADS_LIVE, (u32)(i + 1));
        mem_w16(rep, 0);
        for (s32 b = 0; b < 16; b++) {
            u32 t = timers + (u32)b;
            if ((g_pads[i].pressed >> b) & 1) {
                mem_w16(rep, (u16)(mem_u16(rep) | (1u << b)));
                mem_w8(t, 4);
            } else if ((g_pads[i].held >> b) & 1) {
                u8 old = mem_u8(t);
                mem_w8(t, (u8)(old + 255));
                if (old & 0x80) {
                    mem_w16(rep, (u16)(mem_u16(rep) | (1u << b)));
                    mem_w8(t, 1);
                }
            }
        }
    }
    if (sel >= 4) {
        pads_merge(sel);
    } else if (sel >= 0) {
        pad_copy_to_menu(sel);  // mem_copy(A_PADS + 12 x sel, A_MENU_PAD, 12)
        mem_w16(A_MENU_REPEAT, mem_u16(A_PAD_REPEAT + 2u * (u32)sel));
    } else {
        // The original's test is signed (slti 4), so a negative selection also takes the copy: mem_copy reads the
        // 12 bytes of RAM at 0x8009EDA0 + 12 x sel, before g_pads (not mirrored on the host, so read raw), and the u16
        // at A_PAD_REPEAT + 2 x sel. The menus appear to keep the selection 0-5, so this is likely unreachable.
        for (u32 b = 0; b < 12; b++)
            mem_w8(A_MENU_PAD + b, mem_u8(A_PADS + 12u * (u32)sel + b));
        mem_w16(A_MENU_REPEAT, mem_u16(A_PAD_REPEAT + 2u * (u32)sel));
    }
    mem_w16(A_PAD_UNK_6498, 0);
}

// N64 0x800DAAE8: one session frame (ovla_run loops until nonzero). A_HALF_FRAMES = (A_FRAMES_ELAPSED + 1) / 2;
// ovla_800DD668(A_FRAMES_ELAPSED, 400, 8); menu_pad_update; the partner's frame (0x80106798). When that returns
// nonzero: ovla_session_end. Else ovla_800DEC64(A_FRAME_COUNT) and ovla_800E1A54(0) unless context 2, then
// ovla_frame_draw. A_FRAME_COUNT += 1 either way; returns the partner's result.
s32 ovla_frame() {
    s32 elapsed = mem_s32(A_FRAMES_ELAPSED);
    mem_w32(A_HALF_FRAMES, (u32)((elapsed + 1) / 2));
    ovla_800DD668(elapsed, 400, 8);
    menu_pad_update();
    s32 done = ovlc_80106798();
    if (done != 0) {
        ovla_session_end();
    } else {
        if (context() != 2) {
            ovla_800DEC64(mem_s32(A_FRAME_COUNT));
            if (context() != 2)
                ovla_800E1A54(0);
        }
        ovla_frame_draw();
    }
    mem_w32(A_FRAME_COUNT, mem_u32(A_FRAME_COUNT) + 1);
    return done;
}

// N64 0x800DABC0: with T = A_TABLE16 (s32[16], indices & 15): a[0] = -T[i], a[1] = T[i - 3], b[0] = -T[i - 4],
// b[1] = T[i - 7] (a, b: s32[2] at N64 addresses). What T holds is set at run time (zero in the image).
void tab16_offsets_get(s32 i, u32 a, u32 b) {
    mem_w32(a + 0, (u32)-mem_s32(A_TABLE16 + 4u * ((u32)i & 0xF)));
    i -= 3;
    mem_w32(a + 4, (u32)mem_s32(A_TABLE16 + 4u * ((u32)i & 0xF)));
    i -= 1;
    s32 v = mem_s32(A_TABLE16 + 4u * ((u32)i & 0xF));
    i -= 3;
    mem_w32(b + 0, (u32)-v);
    mem_w32(b + 4, (u32)mem_s32(A_TABLE16 + 4u * ((u32)i & 0xF)));
}

// N64 0x800DAC40: the same offsets applied: a[0] -= T[i], a[1] += T[i - 3], b[0] -= T[i - 4], b[1] += T[i - 7].
// (b[1] is read before b[0] is written.)
void tab16_offsets_apply(s32 i, u32 a, u32 b) {
    mem_w32(a + 0, (u32)(mem_s32(a + 0) - mem_s32(A_TABLE16 + 4u * ((u32)i & 0xF))));
    i -= 3;
    mem_w32(a + 4, (u32)(mem_s32(a + 4) + mem_s32(A_TABLE16 + 4u * ((u32)i & 0xF))));
    i -= 1;
    s32 b0 = mem_s32(b + 0) - mem_s32(A_TABLE16 + 4u * ((u32)i & 0xF));
    i -= 3;
    s32 b1 = mem_s32(b + 4);
    mem_w32(b + 0, (u32)b0);
    mem_w32(b + 4, (u32)(b1 + mem_s32(A_TABLE16 + 4u * ((u32)i & 0xF))));
}

}  // namespace nm
