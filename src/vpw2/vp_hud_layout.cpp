// vp_hud_layout.cpp: see README.md. Ported by difference from src/nomercy/nm_hud_layout.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800EE2D8: hides the panels: sets the hide bit (0x80) of the display nodes whose words are at 0x8015BD34,
// 0x8015B81C, 0x8015C99C, 0x8015C33C and 0x8015CDDC (+220 for each of four slots), and clears byte 0x8015D2A8 + slot.
// No Mercy: hud_panels_hide (0x800DFE38). Each slot also zeroes the byte 0x8015D2A8 + slot, which No Mercy does not.
void hud_panels_hide() {
    for (u32 i = 0; i < 4; i++) {
        u32 n = mem_u32(0x8015BD34 + 220 * i);  // No Mercy 0x80154B94
        mem_w32(n, mem_u32(n) | 0x80);
        n = mem_u32(0x8015B81C + 220 * i);  // No Mercy 0x8015467C
        mem_w32(n, mem_u32(n) | 0x80);
        n = mem_u32(0x8015C99C + 220 * i);  // No Mercy 0x80155B64
        mem_w32(n, mem_u32(n) | 0x80);
        n = mem_u32(0x8015C33C + 220 * i);  // No Mercy 0x80155704
        mem_w32(n, mem_u32(n) | 0x80);
        n = mem_u32(0x8015CDDC + 220 * i);  // No Mercy 0x801551AC
        mem_w32(n, mem_u32(n) | 0x80);
        mem_w8(0x8015D2A8 + i, 0);  // ? a per-slot byte cleared with the panels (not in No Mercy's version)
    }
}

// N64 0x800EE954: the HUD's per-frame tick. With the HUD hidden (match_hud_hidden) it hides the pin count and the
// count-out digits; otherwise:
//  1. A pin count up (0x8015A444 > 0): shows its number and shadow and steps their animation (hud_name_plate, y 10.0f);
//     when it is over the count is cleared, else the step 0x8015A446 counts up.
//  2. A count-out up (0x8015AFE2): from 10 the tens digit is shown and animated (hud_panel_3, its result unused);
//     from 1 the ones digit; when the ones digit's animation is over the count is cleared and the step 0x8015AFE0
//     set to -1, else it counts up.
// Then, hidden or not:
//  3. The result message: 0x8015AFEE counts down; at 0 a pending message 0-6 (0x8015AFEC) is shown from 0x80151B9C,
//     or 0x80151BB8 under g_match_type 0x400, and the kind set to -1.
//  4. Unless rules 0x10000: a timed event started by hud_clock_draw (0x8015B7CC >= 0) is shown and stepped
//     (func_800EA7F4); at its step 6 its sound 0x80151C48[e] plays, at step 78 0x80151C68[e] (when [e] >= 0);
//     when it is over both nodes are hidden and the event is set to -1.
// No Mercy: hud_draw_panels (0x800E0304). Parts 1-2 as No Mercy. Part 3: kinds 0-6 (No Mercy 0-7), the alternative
// table under g_match_type 0x400 (No Mercy 0x4000, which also maps kinds 0-3 and 5 to one message), hud_message_show
// inline. No Mercy's parts 4-5 (falls panels: hud_panel_positions / hud_panel_update) are not here; part 4 above is
// new.
void hud_draw_panels() {
    if (match_hud_hidden()) {
        u32 r = mem_u32(0x8015A15C);  // the pin count's display record (node 0x8015A148 + 0x14)
        mem_w32(r, mem_u32(r) | 0x80);
        r = mem_u32(0x8015A23C);  // its shadow's (node 0x8015A228 + 0x14)
        mem_w32(r, mem_u32(r) | 0x80);
    } else {
        s32 count = mem_s16(0x8015A444);
        if (count > 0) {
            u32 r = mem_u32(0x8015A15C);
            mem_w32(r, mem_u32(r) & 0xFFFFFF7Fu);
            r = mem_u32(0x8015A23C);
            mem_w32(r, mem_u32(r) & 0xFFFFFF7Fu);
            const u32 nodes[4] = {0x8015A148, 0x8015A2D4 + 52u * (u32)count, 0x8015A228,
                                  0x8015A374 + 52u * (u32)count};
            if (hud_name_plate(nodes, 10.0f, mem_s16(0x8015A446)) == 0)
                mem_w16(0x8015A446, (u16)(mem_u16(0x8015A446) + 1));
            else
                mem_w16(0x8015A444, 0);
        }
    }

    if (match_hud_hidden()) {
        for (u32 i = 0; i < 2; i++) {
            u32 r = mem_u32(0x8015A45C + 220 * i);  // count-out digit i's display record
            mem_w32(r, mem_u32(r) | 0x80);
            r = mem_u32(0x8015A614 + 220 * i);  // its shadow's
            mem_w32(r, mem_u32(r) | 0x80);
        }
    } else {
        s32 co = mem_s16(0x8015AFE2);
        if (co >= 10) {  // the tens digit
            u32 r = mem_u32(0x8015A45C);
            mem_w32(r, mem_u32(r) & 0xFFFFFF7Fu);
            r = mem_u32(0x8015A614);
            mem_w32(r, mem_u32(r) & 0xFFFFFF7Fu);
            s32 d = mem_s16(0x8015AFE8);
            const u32 nodes[4] = {0x8015A448, 0x8015A7C0 + 52u * (u32)d, 0x8015A600, 0x8015ABD0 + 52u * (u32)d};
            f32 x = (f32)(s32)mem_u16(0x80151C00 + 2u * (u32)(s32)mem_s16(0x8015AFE4));
            hud_panel_3(nodes, x, mem_s16(0x8015AFE0), co);
            co = mem_s16(0x8015AFE2);
        }
        if (co > 0) {  // the ones digit
            u32 r = mem_u32(0x8015A538);
            mem_w32(r, mem_u32(r) & 0xFFFFFF7Fu);
            r = mem_u32(0x8015A6F0);
            mem_w32(r, mem_u32(r) & 0xFFFFFF7Fu);
            s32 d = mem_s16(0x8015AFEA);
            const u32 nodes[4] = {0x8015A524, 0x8015A9C8 + 52u * (u32)d, 0x8015A6DC, 0x8015ADD8 + 52u * (u32)d};
            f32 x = (f32)(s32)mem_u16(0x80151C00 + 2u * (u32)(s32)mem_s16(0x8015AFE6));
            u16 step;
            if (hud_panel_3(nodes, x, mem_s16(0x8015AFE0), co) != 0) {
                step = 0xFFFF;
                mem_w16(0x8015AFE2, 0);
            } else {
                step = (u16)(mem_u16(0x8015AFE0) + 1);
            }
            mem_w16(0x8015AFE0, step);
        }
    }

    s32 delay = mem_s16(0x8015AFEE);
    if (delay > 0) {
        mem_w16(0x8015AFEE, (u16)(delay - 1));
    } else {
        u16 kind = mem_u16(0x8015AFEC);
        if (kind < 7) {
            u32 table = (g_match_type & 0x400) ? 0x80151BB8 : 0x80151B9C;
            u32 message = mem_u32(table + 4u * (u32)(s32)(s16)kind);
            if (mem_u32(0x8015D780) == 0) {  // No Mercy's hud_message_show: the first message wins
                mem_w32(0x8015D780, message);
                mem_w16(0x8015D784, 0);
            }
            mem_w16(0x8015AFEC, 0xFFFF);
        }
    }

    if (!(g_match_rules & 0x10000)) {
        s32 e = mem_s16(0x8015B7CC);  // the timed event hud_clock_draw started
        if (e >= 0) {
            u32 r = mem_u32(0x8015B004);  // node 0x8015AFF0 + 0x14
            mem_w32(r, mem_u32(r) & 0xFFFFFF7Fu);
            r = mem_u32(0x8015B0E4);  // node 0x8015B0D0 + 0x14
            mem_w32(r, mem_u32(r) & 0xFFFFFF7Fu);
            const u32 nodes[4] = {0x8015AFF0, 0x8015B1B0 + 52u * (u32)e, 0x8015B0D0, 0x8015B4C0 + 52u * (u32)e};
            if (func_800EA7F4(nodes, mem_s16(0x8015B7CE)) == 0) {
                s32 snd = mem_s16(0x80151C48 + 2 * e);
                if (snd >= 0) {
                    s32 st = mem_s16(0x8015B7CE);
                    if (st == 6) {
                        func_80016C88((s16)snd);  // ? a sound / voice start (main segment), id from 0x80151C48[e]
                    } else if (st == 78) {
                        func_80016C88(mem_s16(0x80151C68 + 2 * e));  // ? the second one, from 0x80151C68[e]
                    }
                }
                mem_w16(0x8015B7CE, (u16)(mem_u16(0x8015B7CE) + 1));
            } else {  // over: hide both and end the event
                r = mem_u32(0x8015B004);
                mem_w32(r, mem_u32(r) | 0x80);
                u32 r2 = mem_u32(0x8015B0E4);
                mem_w16(0x8015B7CC, 0xFFFF);
                mem_w32(r2, mem_u32(r2) | 0x80);
            }
        }
    }
}

}  // namespace vpw2
