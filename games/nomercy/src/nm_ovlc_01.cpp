// ovl_c 0x80106760-0x801079B4: the start of the menu overlay (loaded at 0x80106760 beside ovl_a). The three entry
// stubs ovl_a calls (set-up, teardown, per-frame tick), the build of the 43 menu screens' item records from the
// screen definition table, and the per-item draw: placement matrix, depth key, render mode and the dispatch on the
// item's kind word to the widget drawers. Static decomp from the asm, not yet run against a recording.
#include "nm_funcs.h"
#include "nm_ovlc_01.h"
#include "nm_libultra.h"
#include "nm_main_boot.h"
#include "nm_ovla_06.h"

namespace nm {

namespace {

enum : u32 {
    // Main segment.
    A_A3E31 = 0x800A3E31,        // s8: cleared by menu_screens_build (ovla_16 writes it with 0x800A9461)
    A_STAGE_SEL = 0x800A9461,    // s8: set to -1 by menu_screens_build; when >= 0, (value % 3) picks one of three
                                 // placements in A_PLACE (menu_item_draw). Meaning not settled.
    A_BD950 = 0x800BD950,        // u32: cleared by menu_screens_build (meaning unknown)
    A_SCREEN = 0x800457A4,       // s16: the current menu screen (index into A_SCREENS)
    // ovl_a data.
    A_NODE_BOUND = 0x800F38C0,   // ovl_a data put in each pool node's +12 (reads as seven 16-byte vertex-like
                                 // records in the image; guess: the node's bounding data)
    A_DL_HIDDEN = 0x800F3930,    // ovl_a data put in a node's +16 (its display list) while the item is hidden
    A_PAD_SEL = 0x80104CFC,      // s32: the pad the menus read (0-3 that decomp; 4+ merged pads), ovl_a bss
    // ovl_c data / bss.
    A_TEX_OF_KIND = 0x80147F60,  // u16[]: texture file per full kind word (index = the u16 kind word itself)
    A_TEXT_OF_KIND = 0x80148494, // {u16 text key, u16 text flags}[206]: kind words 0xF000-0xF0CD (entry 0 is 0, 0)
    A_TEMPLATES = 0x8014BA98,    // 12-byte item templates: +0 u32 a display list called after the item (0 none),
                                 // +4 u32 passed to the drawers, +8 u16, +10 s16 depth bias (0, -3, -2, 2, 4 ...)
    A_SCREEN_DEFS = 0x8014DFC8,  // 43 x 8 bytes: +0 u32 the screen's item definitions (22 bytes each), +4 u8 count
    A_PLACE = 0x80150D44,        // f32[3][3]: offsets (-750, 200, 2000), (-100, 150, 1800), (350, 150, 1700)
    A_GDL = 0x80155630,          // u32: the menu display-list write pointer
    A_ITEMS = 0x80155624,        // u32: the item record array (136 bytes each)
    A_NODE_POOL = 0x80155628,    // u32: the pool of 96 render nodes (296 bytes each)
    A_ITEM_COUNT = 0x8015563C,   // s16: item records handed out so far (menu_screens_build advances it)
    A_SCREENS = 0x80158360,      // 43 x 312-byte screen records
    A_1581E8 = 0x801581E8,       // s8: in Pay Per View (mode 2) a nonzero value skips the placement offset
};

constexpr u32 NODE_SIZE = 296;
constexpr s32 NODE_COUNT = 96;
constexpr u32 SCREEN_SIZE = 312;
constexpr s32 SCREEN_COUNT = 43;
constexpr u32 ITEM_SIZE = 136;
constexpr u32 DEF_SIZE = 22;
constexpr u32 TMPL_SIZE = 12;

// Item record (136 bytes, A_ITEMS), as far as this file sets or reads it:
//   +64 f32 x, +68 f32 y (from the definition), +72 u16, +74 u16 (def +21 << 8), +76/+77/+78 u8 (def +21 >> 4),
//   +79 u8, +80/+82/+84 u16 (+84 s16 is passed to the text drawer), +86 u8 alpha (0 hidden, 255 opaque),
//   +87 u8 (read by drawers), +88/+89 u8, +90 u16 (def +12), +92 u16 (def +4), +94 u16 depth (menu_item_set_depth),
//   +96 u16 kind word (def +10: high byte the drawer, low byte its parameter), +98 u16 second parameter,
//   +100 the definition, +104 the template (A_TEMPLATES), +108 its render node (0 none), +112 a linked item of the
//   same screen (def +16 index, 0 none), +116/+118 u16 the definition's x / y when def +15 bit 0x20 is set.
// Item definition (22 bytes): +0 s16 x, +2 s16 y, +4 u16, +10 u16 kind word, +12 u16, +14 u8 template,
//   +15 u8 (low nibble a list type for menu_item_index_offset, 0x20 keep the home position), +16 s16 linked item
//   (-1 none), +20 u16 flags (0x400 depth - 3, 0x800 never opaque; low byte also gives +74 / +76..+78).
enum : u32 {
    IT_X = 64, IT_Y = 68, IT_72 = 72, IT_74 = 74, IT_76 = 76, IT_77 = 77, IT_78 = 78, IT_79 = 79, IT_80 = 80,
    IT_82 = 82, IT_84 = 84, IT_ALPHA = 86, IT_88 = 88, IT_89 = 89, IT_90 = 90, IT_92 = 92, IT_DEPTH = 94,
    IT_KIND = 96, IT_PARAM2 = 98, IT_DEF = 100, IT_TMPL = 104, IT_NODE = 108, IT_LINK = 112, IT_HOME_X = 116,
    IT_HOME_Y = 118,
};

// Render node fields used here (main segment node, see node_init): +12 bound data, +16 display list, +20 the
// display record (its +36 f32 is the depth key), +24 u8 kind / hide bit 0x80, +28 the placement matrix.
enum : u32 { ND_BOUND = 12, ND_DL = 16, ND_REC = 20, ND_FLAGS = 24, ND_MTX = 28 };

inline void ram_mtx_store(u32 addr, const f32 *m) {
    for (u32 i = 0; i < 16; i++)
        mem_wf32(addr + 4 * i, m[i]);
}

// Appends one 8-byte command at the global menu list pointer.
inline void gdl_emit(u32 w0, u32 w1) {
    const u32 p = mem_u32(A_GDL);
    mem_w32(A_GDL, p + 8);
    mem_w32(p + 0, w0);
    mem_w32(p + 4, w1);
}

}  // namespace

// N64 0x80106760: ovl_c's set-up entry, called by ovl_a's session start: ovlc_80108B10 (menu_ovl_init).
void ovlc_setup() {
    ovlc_80108B10();
}

// N64 0x8010677C: ovl_c's teardown entry: ovlc_80108BB0 (menu_ovl_free).
void ovlc_teardown() {
    ovlc_80108BB0();
}

// N64 0x80106798: ovl_c's per-frame entry: returns ovlc_80108C54()'s result (v0 passed through; nonzero = the
// menus are done).
s32 ovlc_frame() {
    return ovlc_80108C54();
}

// N64 0x801067B4 (IDA split it; 0x8010684C is the rest of this function): builds the menus' render state.
// 1. The 96 pool nodes at *A_NODE_POOL (296 bytes each): +288 = 0, node_init kind 3 at the origin, +12 = A_NODE_BOUND,
//    +16 = A_DL_HIDDEN, node_attach_display layer 1, draw_list_add_unique, then hidden (+24 |= 0x80).
// 2. The 43 screens (A_SCREENS, 312 bytes; definitions A_SCREEN_DEFS): +0 = its definition entry, +4 / +12 / +16 = 0,
//    +14 / +18 = 0 / 0 for screen 0 and 136 / 16 for the rest, +308 = 0, +20 = the next free item record
//    (*A_ITEMS + *A_ITEM_COUNT * 136); its own node at +88 (node_init kind 3) gets guPositionF rotation (0, 0, 180),
//    scale 1, at (0, 214, -900). Then one item record per definition (see the layouts above): position from the
//    definition, kind word, template, depth (menu_item_set_depth(item, 0)), alpha 0 (hidden), no node, the linked
//    item resolved within this screen; A_ITEM_COUNT advances by one per item.
// 3. 0x800A9461 = -1, 0x800A3E31 = 0, 0x800BD950 = 0.
// The original also keeps the largest item count of any screen (sp+44) but never uses it.
void menu_screens_build() {
    u32 node = mem_u32(A_NODE_POOL);
    for (s32 i = 0; i < NODE_COUNT; i++) {
        mem_w32(node + 288, 0);
        node_init(node, 3, 0.0f, 0.0f, 0.0f);
        mem_w32(node + ND_BOUND, A_NODE_BOUND);
        mem_w32(node + ND_DL, A_DL_HIDDEN);
        node_attach_display(node, 1);
        draw_list_add_unique(node);
        mem_w8(node + ND_FLAGS, (u8)(mem_u8(node + ND_FLAGS) | 0x80));
        node += NODE_SIZE;
    }

    s32 max_items = 0;  // sp+44: computed, never read
    u32 entry = A_SCREEN_DEFS;
    u32 scr = A_SCREENS;
    for (s32 j = 0; j < SCREEN_COUNT; j++) {
        mem_w32(scr + 0, entry);
        mem_w16(scr + 4, 0);
        mem_w16(scr + 12, 0);
        mem_w16(scr + 16, 0);
        if (j != 0) {
            mem_w16(scr + 14, 136);
            mem_w16(scr + 18, 16);
        } else {
            mem_w16(scr + 14, 0);
            mem_w16(scr + 18, 0);
        }
        const s32 n0 = mem_s16(A_ITEM_COUNT);
        const u32 items = mem_u32(A_ITEMS);
        mem_w32(scr + 308, 0);
        u32 item = items + (u32)(n0 * (s32)ITEM_SIZE);
        mem_w32(scr + 20, item);
        u32 def = mem_u32(entry);
        node_init(scr + 88, 3, 0.0f, 0.0f, 0.0f);
        {
            f32 m[16];
            mtx_rotate_xyz(m, 0.0f, 0.0f, 180.0f, 1.0f, 0.0f, 214.0f, -900.0f);
            ram_mtx_store(scr + 88 + ND_MTX, m);  // scr +116
        }
        s32 k = 0;
        if (mem_u8(entry + 4) > 0) {
            do {
                mem_w16(item + IT_72, 0);
                mem_w8(item + IT_79, 0);
                mem_wf32(item + IT_X, (f32)mem_s16(def + 0));
                mem_wf32(item + IT_Y, (f32)mem_s16(def + 2));
                mem_w16(item + IT_92, mem_u16(def + 4));
                if (mem_u8(def + 15) & 0x20) {
                    mem_w16(item + IT_HOME_X, mem_u16(def + 0));
                    mem_w16(item + IT_HOME_Y, mem_u16(def + 2));
                }
                mem_w16(item + IT_80, 0);
                mem_w16(item + IT_82, 0);
                mem_w16(item + IT_84, 0);
                mem_w8(item + IT_88, 0);
                mem_w8(item + IT_ALPHA, 0);
                mem_w8(item + IT_89, 0);
                mem_w32(item + IT_DEF, def);
                mem_w32(item + IT_TMPL, A_TEMPLATES + (u32)mem_u8(def + 14) * TMPL_SIZE);
                menu_item_set_depth(item, 0);
                mem_w16(item + IT_PARAM2, 0);
                mem_w16(item + IT_KIND, mem_u16(def + 10));
                mem_w8(item + IT_76, (u8)(mem_u8(def + 21) >> 4));
                mem_w8(item + IT_77, (u8)(mem_u8(def + 21) >> 4));
                mem_w8(item + IT_78, (u8)(mem_u8(def + 21) >> 4));
                mem_w16(item + IT_90, mem_u16(def + 12));
                mem_w16(item + IT_74, (u16)(mem_u8(def + 21) << 8));
                const s32 link = mem_s16(def + 16);
                if (link != -1)
                    mem_w32(item + IT_LINK, mem_u32(scr + 20) + (u32)(link * (s32)ITEM_SIZE));
                else
                    mem_w32(item + IT_LINK, 0);
                const u16 count = mem_u16(A_ITEM_COUNT);
                k++;
                mem_w32(item + IT_NODE, 0);
                item += ITEM_SIZE;
                mem_w16(A_ITEM_COUNT, (u16)(count + 1));
                def += DEF_SIZE;
            } while (k < (s32)mem_u8(entry + 4));
        }
        if (max_items < k)
            max_items = k;
        entry += 8;
        scr += SCREEN_SIZE;
    }
    (void)max_items;
    mem_w8(A_STAGE_SEL, 0xFF);  // -1
    mem_w8(A_A3E31, 0);
    mem_w32(A_BD950, 0);
}

// N64 0x80106B14: draws one menu item by its kind word (item +96): the high byte picks the drawer, the low byte is
// passed to the drawers that take a parameter (a2). Works on a local copy of *dl (sp+24) and writes it back at the
// end. Kinds (high byte, hex): 06 / 85 / 87 call their drawer and close the list with G_ENDDL; 0B 5C 62 65 and
// 0xF0-0xF3 (text) also skip the template call below; 54 66 67 78 7A 82 84 draw nothing themselves; FF writes
// G_ENDDL but still takes the template call. Text kinds: words 0xF000-0xF0CD look up (key, flags) in
// A_TEXT_OF_KIND [word - 0xF000]; higher words (0xF0CE-0xF3FF) use the word itself as the key with flags 0.
// Any other kind: texture A_TEX_OF_KIND[word] (dl_load_tex_id) drawn by ovlc_8011C8C0. Afterwards, unless the
// drawer set the "done" flag (s1), a nonzero template +0 is called with G_DL.
// arg2 / arg3 are the caller's a2 / a3, read only by kind 0x30's drawer.
void menu_item_draw_kind(u32 *dl, u32 item, s32 arg2, s32 arg3) {
    u32 g = *dl;  // sp+24
    bool done = false;  // s1
    const u16 word = mem_u16(item + IT_KIND);
    const s32 param = word & 0xFF;  // a2 at the drawer calls
    switch (word & 0xFF00) {
    case 0x0600: ovlc_80122E08(&g, item, param); goto end_dl;
    case 0x0700: ovlc_8012AAF8(&g, item); break;
    case 0x0800: ovlc_8011ED80(&g, item, mem_u16(item + IT_PARAM2)); break;
    case 0x0900: ovlc_8011F304(&g, item); break;
    case 0x0B00:
        ovlc_8012CEE8(&g);  // a1 still holds item; the callee reads only a0
        done = true;
        break;
    case 0x0C00: ovlc_8011E624(&g, item); break;
    case 0x1000: ovlc_801252B0(&g, item); break;
    case 0x1100: ovlc_80126904(&g, item); break;
    case 0x1200: ovlc_80126624(&g, item); break;
    case 0x1300: ovlc_80124E50(&g, item); break;
    case 0x1400: ovlc_80125864(&g, item); break;
    case 0x1500: ovlc_80125DF4(&g, item); break;
    case 0x2100: ovlc_8011FA20(&g, item); break;
    case 0x2400: ovlc_8011FADC(&g, item); break;
    case 0x3000: ovlc_8011DCC4(&g, item, arg2, arg3); break;
    case 0x3100: ovlc_80121080(&g, item); break;
    case 0x3200: ovlc_8011F60C(&g, item, param); break;
    case 0x3300: ovlc_801210C4(&g, item); break;
    case 0x3400: ovlc_801211D4(&g, item); break;
    case 0x5100: ovlc_80127DCC(&g, item); break;
    case 0x5400: break;
    case 0x5500: ovlc_80128A3C(&g, item, param); break;
    case 0x5700: ovlc_80128D2C(&g, item, param); break;
    case 0x5800:
    case 0x5900:
    case 0x5A00:
    case 0x5B00: ovlc_80129E08(&g, item, param); break;
    case 0x5C00:
        ovlc_8012A648(&g, item);
        done = true;
        break;
    case 0x6200:
        ovlc_80124690(&g, item);  // empty
        done = true;
        break;
    case 0x6400: ovlc_80122410(&g, item); break;
    case 0x6500:
        ovlc_80124698(&g, item, param);
        done = true;
        break;
    case 0x6600:
    case 0x6700: break;
    case 0x6800: ovlc_8012B4F0(&g, item); break;
    case 0x6900:
    case 0x6C00: ovlc_8012CD2C(&g, item); break;
    case 0x6A00: ovlc_8012AFB0(&g, item); break;
    case 0x6B00: ovlc_8012CEE0(&g, item); break;  // empty
    case 0x6D00: ovlc_8012CED4(&g, item); break;
    case 0x7300: ovlc_8011FD1C(&g, item); break;
    case 0x7400: ovlc_80120288(&g, item); break;
    case 0x7500: ovlc_80120530(&g, item); break;
    case 0x7800: break;
    case 0x7900: ovlc_80120918(&g, item); break;
    case 0x7A00: break;
    case 0x7B00: ovlc_80120C00(&g, item); break;
    case 0x7C00: ovlc_801212D8(&g, item); break;
    case 0x7D00: ovlc_80121BA0(&g, item); break;
    case 0x8100: ovlc_8011E9C0(&g, item); break;
    case 0x8200: break;
    case 0x8300: ovlc_80120D18(&g, item); break;
    case 0x8400: break;
    case 0x8500: ovlc_80123588(&g, item, param); goto end_dl;
    case 0x8600: ovlc_8012412C(&g, item, param); break;
    case 0x8700: ovlc_801232A4(&g, item, param); goto end_dl;
    case 0x8800: ovlc_80128384(&g, item); break;
    case 0xF000:
    case 0xF100:
    case 0xF200:
    case 0xF300: {
        const u32 w = mem_u16(item + IT_KIND);  // a3, reloaded
        s32 key, tflags;
        if (w > 0xF0CD) {
            tflags = 0;
            key = (s32)w;
        } else {
            const u32 e = A_TEXT_OF_KIND + ((w - 0xF000) << 2);
            tflags = mem_u16(e + 2);
            key = mem_u16(e + 0);
        }
        const s32 w84 = mem_s16(item + IT_84);
        ovlc_80122ABC(&g, item, mem_u32(mem_u32(item + IT_TMPL) + 4), key, tflags, w84);
        done = true;
        break;
    }
    case 0xFF00:
        // G_ENDDL written straight at the list pointer; the "done" flag stays clear.
        mem_w32(g + 0, 0xDF000000);  // G_ENDDL
        mem_w32(g + 4, 0);
        g += 8;
        break;
    default: {
        const s32 file = mem_u16(A_TEX_OF_KIND + ((u32)mem_u16(item + IT_KIND) << 1));
        const u32 tex = dl_load_tex_id(&g, file);
        // The original also stores 0 at sp+16 (a fifth argument) that ovlc_8011C8C0 does not read.
        ovlc_8011C8C0(&g, item, mem_u32(mem_u32(item + IT_TMPL) + 4), tex);
        break;
    }
    }
    goto tail;

end_dl:  // 0x80107338
    mem_w32(g + 0, 0xDF000000);  // G_ENDDL
    mem_w32(g + 4, 0);
    g += 8;
    done = true;

tail:  // 0x80107390
    if (!done && mem_u32(mem_u32(item + IT_TMPL) + 0) != 0) {
        mem_w32(g + 0, 0xDE000000);  // G_DL (push): the template's list
        const u32 sub = mem_u32(mem_u32(item + IT_TMPL) + 0);
        mem_w32(g + 4, sub - 0x80000000);
        g += 8;
    }
    *dl = g;
}

// N64 0x801073EC: appends G_SETENVCOLOR to the menu list in a pad's colour. For kind 26 / 27 the colour follows
// the menus' pad A_PAD_SEL: 1 -> 0x007FFFFF (blue), 2 -> 0xFFFF00FF (yellow), 3 -> 0x00FF00FF (green), anything
// else (0, the merged modes 4+) -> 0xFF0000FF (red). Any other kind -> red. a0 is not read.
void dl_env_color_by_pad(u32 unused, s32 kind) {
    (void)unused;
    s32 pad = 0;
    if ((u32)(kind - 26) < 2)
        pad = mem_s32(A_PAD_SEL);
    u32 color;
    if (pad == 2)
        color = 0xFFFF00FF;
    else if (pad < 3) {
        if (pad == 1)
            color = 0x007FFFFF;
        else
            color = 0xFF0000FF;
    } else if (pad == 3)
        color = 0x00FF00FF;
    else
        color = 0xFF0000FF;
    gdl_emit(0xFB000000, color);  // G_SETENVCOLOR
}

// N64 0x80107498: draws menu item `item` with placement record `xf` (f32 +0/+4/+8 position, +12/+16/+20 rotation,
// +24 scale). No node (+108 = 0): nothing. Alpha (+86) 0: the node's list becomes A_DL_HIDDEN and the node is hidden
// (+24 |= 0x80). Otherwise the node's list (+16) starts at the current A_GDL, it is shown, and its matrix (+28) is
// guPositionF(rotation, scale, position) where the position is (scale + p) plus an offset:
// - Championship (game mode 8) on screens 18 / 20 / 21 / 22 / 23: offset A_PLACE[1] (-100, 150, 1800);
// - else Pay Per View (mode 2) with 0x801581E8 != 0, or 0x800A9461 < 0: no offset;
// - else A_PLACE[0x800A9461 % 3].
// (A factor 1.0 multiplies each term, as in the original; it changes nothing.) The game mode is read twice when the
// first test fails. The display record's depth key (+36) = item depth (+94) * 1024, 2048 less with flags bit 2.
// Then the list: G_RDPPIPESYNC; render mode 0x0F0A4000 (alpha 255 and template flag 0x800 clear; guess: opaque) or
// 0x00504240 (guess: translucent), alpha compare off; env colour 0x000000FF; prim colour (0, 0, 0, alpha);
// the item's kind drawer (menu_item_draw_kind with arg3 / arg4) and G_ENDDL.
void menu_item_draw(u32 item, u32 xf, u32 flags, s32 arg3, s32 arg4) {
    u32 node = mem_u32(item + IT_NODE);
    if (node == 0)
        return;
    if (mem_u8(item + IT_ALPHA) == 0) {
        mem_w32(node + ND_DL, A_DL_HIDDEN);
        node = mem_u32(item + IT_NODE);
        mem_w8(node + ND_FLAGS, (u8)(mem_u8(node + ND_FLAGS) | 0x80));
        return;
    }
    mem_w32(node + ND_DL, mem_u32(A_GDL));
    node = mem_u32(item + IT_NODE);
    mem_w8(node + ND_FLAGS, (u8)(mem_u8(node + ND_FLAGS) & 0x7F));

    const f32 one = 1.0f;  // f20
    f32 s, x, y, z;        // sp+16 .. sp+28
    bool champ = false;
    if (ovlc_801091F0() == 8) {
        const u16 scr = mem_u16(A_SCREEN);
        if ((u32)scr - 21 < 2 || (s16)scr == 23 || (s16)scr == 18 || (s16)scr == 20)
            champ = true;
    }
    if (champ) {
        s = mem_f32(xf + 24) * one;
        x = one * ((mem_f32(xf + 24) + mem_f32(xf + 0)) + mem_f32(A_PLACE + 12));  // -100
        y = one * ((mem_f32(xf + 24) + mem_f32(xf + 4)) + mem_f32(A_PLACE + 16));  // 150
        z = one * ((mem_f32(xf + 24) + mem_f32(xf + 8)) + mem_f32(A_PLACE + 20));  // 1800
    } else {
        bool plain = false;
        if (ovlc_801091F0() == 2 && mem_s8(A_1581E8) != 0) {
            plain = true;
        } else {
            const s32 sel = mem_s8(A_STAGE_SEL);
            if (sel < 0) {
                plain = true;
            } else {
                const s32 idx = (s8)(sel % 3);
                const u32 t = A_PLACE + (u32)(idx * 12);
                s = mem_f32(xf + 24) * one;
                x = one * ((mem_f32(xf + 24) + mem_f32(xf + 0)) + mem_f32(t + 0));
                y = one * ((mem_f32(xf + 24) + mem_f32(xf + 4)) + mem_f32(t + 4));
                z = one * ((mem_f32(xf + 24) + mem_f32(xf + 8)) + mem_f32(t + 8));
            }
        }
        if (plain) {
            s = mem_f32(xf + 24) * one;
            x = one * mem_f32(xf + 24) + mem_f32(xf + 0);
            y = one * mem_f32(xf + 24) + mem_f32(xf + 4);
            z = one * mem_f32(xf + 24) + mem_f32(xf + 8);
        }
    }
    {
        f32 m[16];
        mtx_rotate_xyz(m, mem_f32(xf + 12), mem_f32(xf + 16), mem_f32(xf + 20), s, x, y, z);
        ram_mtx_store(mem_u32(item + IT_NODE) + ND_MTX, m);
    }

    u32 rec = mem_u32(mem_u32(item + IT_NODE) + ND_REC);
    mem_wf32(rec + 36, (f32)(s32)((u32)(s32)mem_s16(item + IT_DEPTH) << 10));
    if (flags & 2) {
        rec = mem_u32(mem_u32(item + IT_NODE) + ND_REC);
        mem_wf32(rec + 36, mem_f32(rec + 36) - 2048.0f);
    }

    gdl_emit(0xE7000000, 0);  // G_RDPPIPESYNC
    if (mem_u8(item + IT_ALPHA) == 255 && (mem_u16(mem_u32(item + IT_DEF) + 20) & 0x800) == 0) {
        gdl_emit(0xE200001C, 0x0F0A4000);  // G_SETOTHERMODE_L render mode (guess: opaque surface)
        gdl_emit(0xE2001E01, 0);           // G_SETOTHERMODE_L alpha compare: none
    } else {
        gdl_emit(0xE200001C, 0x00504240);  // G_SETOTHERMODE_L render mode (guess: translucent surface)
        gdl_emit(0xE2001E01, 0);           // G_SETOTHERMODE_L alpha compare: none
    }
    gdl_emit(0xFB000000, 0x000000FF);                 // G_SETENVCOLOR (0, 0, 0, 255)
    gdl_emit(0xFA000000, mem_u8(item + IT_ALPHA));    // G_SETPRIMCOLOR (0, 0, 0, alpha)
    {
        // The original passes the address of A_GDL itself; the drawer works on its own copy and writes it back.
        u32 g = mem_u32(A_GDL);
        menu_item_draw_kind(&g, item, arg3, arg4);
        mem_w32(A_GDL, g);
    }
    gdl_emit(0xDF000000, 0);  // G_ENDDL
}

// N64 0x8010791C: sets item +94 (its depth, u16) = the template's depth bias (A_TEMPLATES[def +14] +10), less 3
// when the definition's flags (+20) have 0x400, plus `add`.
void menu_item_set_depth(u32 item, s32 add) {
    const u16 bias = mem_u16(A_TEMPLATES + 10 + (u32)mem_u8(mem_u32(item + IT_DEF) + 14) * TMPL_SIZE);
    mem_w16(item + IT_DEPTH, bias);
    if (mem_u16(mem_u32(item + IT_DEF) + 20) & 0x400)
        mem_w16(item + IT_DEPTH, (u16)(bias - 3));
    mem_w16(item + IT_DEPTH, (u16)(mem_u16(item + IT_DEPTH) + add));
}

// N64 0x80107968: the offset of list entry `index` for the item's list type (definition +15 & 0xF; jump table
// 0x80153EA0, cases 1-23): types 1 / 5 -> index << 7, types 2 / 6 -> index, everything else (0, 3, 4, 7-15) ->
// index << 6. The table's case 23 (-> index) cannot be reached after the & 0xF.
s32 menu_item_index_offset(u32 item, s32 index) {
    const u32 type = mem_u8(mem_u32(item + IT_DEF) + 15) & 0xF;
    switch (type) {
    case 1:
    case 5: return (s32)((u32)index << 7);
    case 2:
    case 6:
    case 23: return index;
    default: return (s32)((u32)index << 6);
    }
}

}  // namespace nm
