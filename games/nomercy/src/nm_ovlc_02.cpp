// ovl_c 0x801079B4-0x80108C54 (menus / match set-up): the menu-screen widget layer. Each frame the menu loop
// 0x80108C54 walks the 43 screen records, updates each screen's visibility and slide-in, and animates every item
// (fade, slide-in, cursor scroll, bounce) into a transform record that 0x80107498 then draws. Also the pool of 96
// item render nodes and the menu overlay's init / teardown. Static decomp from the asm, not yet run against a recording.
#include "nm_ovlc_02.h"
#include "nm_libultra.h"
#include "nm_main_boot.h"
#include "nm_ovla_07.h"

namespace nm {

namespace {

enum : u32 {
    // main segment
    A_EXIT = 0x800457A0,          // s32: menu-loop exit code (non-zero makes 0x80111158 return); cleared at init
    A_A3E31 = 0x800A3E31,         // s8: non-zero freezes every item (alpha forced to 0, nothing animates); written by
                                  // menu transition steps 113 / 116
    A_A958E = 0x800A958E,         // s16: an id highlighted on kind-0x13 items (copied from a 0x800A84F8 card record)
    A_A9590 = 0x800A9590,         // s16: a second such id
    // ovl_a data / bss (first overlay slot)
    A_ITEM_DL = 0x800F3930,       // static display list every item node draws (with its bbox quad as vertices)
    A_CAM_PATHS = 0x800F5CF0,     // the menu camera path table handed to cam_path_init
    A_ROOT = 0x80105900,          // the menu render tree's root node (node_init kind 0 at the origin)
    // ovl_c bss
    A_HEAP_A = 0x80155624,        // u32: 0x11000-byte heap block (user not in this file)
    A_SLOTS = 0x80155628,         // u32: the item-node pool, 96 slots of 296 bytes (see below)
    A_HEAP_B = 0x8015562C,        // u32: 0x12000-byte heap block (user not in this file)
    A_55634 = 0x80155634,         // s32: cleared at init (meaning not known)
    A_HEAP_C = 0x80155638,        // u32: 0xA000-byte heap block (user not in this file)
    A_563C = 0x8015563C,          // s16: cleared by menu_screens_init (meaning not known)
    A_ITEM_SCALE = 0x80155640,    // f32: depth scale the menu loop passes to menu_item_animate (1.0 at init)
    A_SCREENS = 0x80158360,       // 43 screen records of 312 bytes (index 0x800457A4 = the current screen)
    A_FOCUS_ITEM = 0x8015A1EC,    // u32: an item address; when that item's scroll arrives its alpha snaps to target
                                  // (guess: the item that owns the focus / cursor)
};

// A screen record (312 bytes at 0x80158360 + i * 312):
//   +0 u32 template (u8 +4 = item count), +4 s16 cursor (selected item index), +6 s16 (cleared at init),
//   +14 s16 slide offset (0 shown, grows to 136 while hidden), +16 s16 (the item transform's z), +18 s16 slide speed,
//   +20 u32 the item array (136-byte items), +88 a render-tree header {+88 parent = root, +92 first child = first
//   item node, +96 next sibling = the next screen's +88}, +308 u32 nodes-allocated (= the first item node, 0 none).
enum : u32 {
    SC_TEMPLATE = 0, SC_CURSOR = 4, SC_WORD6 = 6, SC_SLIDE = 14, SC_Z = 16, SC_SLIDE_SPEED = 18, SC_ITEMS = 20,
    SC_HDR = 88, SC_HDR_CHILD = 92, SC_HDR_NEXT = 96, SC_NODES = 308, SC_SIZE = 312, SC_COUNT = 43,
    TPL_ITEM_COUNT = 4,
};

// An item (136 bytes):
//   +64 f32 x, +68 f32 y (rest position), +72 s16 slide (offset, 0 at rest), +74 u16 flags (1 hidden: skips the
//   animation; set when a 0x20 slide ends, cleared elsewhere,
//   2 fade out, 4 half-fade, 0x10 sliding, 0x20 hide when the slide ends, 0x40 take the new position when it ends,
//   0x80 bounce, bits 8-11 max list index, 12-15 min list index), +76 s8 list index (destination), +77 s8 previous
//   index, +78 s8 index after wrap, +79 s8 slide speed, +80 s16 scroll position, +82 s16 scroll speed, +84 s16
//   (copied from a linked item or bumped while selected), +86 u8 alpha, +87 u8 (128 or 0), +89 u8 fade speed,
//   +92 s16 depth (1/1024 units), +96 u16 kind (high byte) and bits, +98 u16, +100 u32 template, +104 u32 model
//   (+4 vertex list, 8-byte vertices with s16 x, y; +8 u16 vertex count; +10 s16 layer depth), +108 u32 the item's
//   render node (a slot), +112 u32 linked item (follows its slide / +84), +116 s16 / +118 s16 alternate target x / y.
// An item template: +0 s16 x, +2 s16 y, +4 u16 depth, +15 u8 type (low nibble: 1 vertical list, 5 / 3 / 8
// rotating, ...; 0x10, 0x20 use +116 / +118 as target, 0x40 / 0x80 apply the scroll to y / x or to rotation x / y),
// +16 s16 (compared with the screen cursor), +20 u16 flags (0x200 no slide, 0x400 node pushed 3184 back).
enum : u32 {
    IT_X = 64, IT_Y = 68, IT_SLIDE = 72, IT_FLAGS = 74, IT_INDEX = 76, IT_PREV = 77, IT_WRAPPED = 78,
    IT_SLIDE_SPEED = 79, IT_SCROLL = 80, IT_SCROLL_LO = 81, IT_SCROLL_SPEED = 82, IT_84 = 84, IT_ALPHA = 86,
    IT_87 = 87, IT_FADE_SPEED = 89, IT_DEPTH = 92, IT_KIND = 96, IT_98 = 98, IT_TEMPLATE = 100, IT_MODEL = 104,
    IT_NODE = 108, IT_LINK = 112, IT_ALT_X = 116, IT_ALT_Y = 118, IT_SIZE = 136,
    TP_X = 0, TP_Y = 2, TP_DEPTH = 4, TP_TYPE = 15, TP_16 = 16, TP_FLAGS = 20,
};

// An item-node slot (296 bytes): +0 the render node (node_init layout), +224 four 16-byte vertices (the model's
// bounding rectangle), +288 u32 owner item (0 free).
enum : u32 { SL_BBOX = 224, SL_OWNER = 288, SL_SIZE = 296, SL_COUNT = 96 };

// The menu transform record menu_item_animate fills (read by 0x80107498): f32 +0 x, +4 y, +8 z, +12 rot x, +16 rot
// y, +20 rot z, +24 depth scale.
enum : u32 { TR_X = 0, TR_Y = 4, TR_Z = 8, TR_RX = 12, TR_RY = 16, TR_RZ = 20, TR_SCALE = 24 };

// trunc.w.s with the compiler's unsigned-conversion guard (values >= 2^31 are biased first).
inline u32 f32_to_u32(f32 f) {
    if (2147483648.0f <= f)
        return (u32)(s32)(f - 2147483648.0f) | 0x80000000u;
    return (u32)(s32)f;
}

const f64 K_Y_LIFT = 0x1.6666666666667p+1;   // 0x80153F00: 2.8 (one ulp high)
const f64 K_DEPTH = 0x1.0p-10;               // 0x80153F08: 1/1024
const f64 K_FADE = 1.5;                      // 0x80153F10 / 0x80153F18
const f64 K_SLIDE_DEPTH = 0x1.0204081020408p-17;  // 0x80153F20 / 0x80153F28: 1/130048 (1/1024 / 127)
const f64 K_THIRD = 0x1.5555555555555p-2;    // 0x80153F30: 1/3
const f64 K_ANGLE = 0.0078125;               // 0x80153F38 / 40 / 48: 1/128
const f32 K_SLIDE_XY = 0x1.020408p-7f;       // 0x3C010204: 1/127

}  // namespace

// N64 0x801079B4: animates one menu item for this frame and fills the transform record `out` for 0x80107498.
// `flags` are the item's draw flags from menu_item_flags (1 on the current screen, 2 under the cursor, 8 template
// +16 == cursor, 0x10 screens 38 / 39); `scale` multiplies the depth; `screen` is the item's screen record;
// `list_index` (the caller's item index + screen index * 2, passed on the stack at +20) is never read.
//  1. out = {x, y - 2.8, (f32)screen +16, 0, 0, 0, depth / 1024}. Hidden (+74 bit 1) or 0x800A3E31 set: alpha = 0
//     and return. (The later store clearing +74 bit 1 is a no-op: that path only runs with it clear.)
//  2. Fade: target alpha 0 (+74 bit 2), 128 (+74 bit 4 on the current screen) or 255 (flags 0x11) else 0; the fade
//     speed +89 grows by 8 a frame and alpha moves by speed * 1.5 until it would pass the target (then target,
//     speed 0).
//  3. +87 = 128; +84 follows a linked item, or for kind 0x81 keeps its value, or is bumped (mod 256) while fully
//     shown under the cursor (flags 0xA); +87 = 0 on those paths and for flags 0x10. Alpha 0: reset the scroll to the
//     index's position, the slide to rest, and return.
//  4. Slide (unless template +20 & 0x200): copy a linked item's slide, else ease (+74 0x10: speed 2 beyond 127,
//     growing beyond 63, shrinking inside) or bounce (0x80: falls back under gravity 8 to at most -20). The position
//     moves (target - x) * slide / 127 towards the template position (or +116 / +118), and the depth by the slide
//     too; at rest, 0x40 takes the target as the new position and 0x20 hides the item.
//  5. Scroll (template type != 0): the scroll speed +82 accelerates by 2 (3 for types 1 / 5) until the position
//     passes the destination index's; then it snaps to the wrapped index. A new index starts the scroll (-1 / +1)
//     and works out the wrapped index from the min / max in +74.
//  6. depth *= scale. Type 1: scroll added to y (type bit 0x40) and x (0x80). Type 5: rotation x / y -= the scroll's
//     low byte * 180 / 128 degrees. Others: rotation += (types 3 / 8: (scroll * 2) & 0xFF, else the low byte) * 180
//     / 128.
void menu_item_animate(u32 item, u32 flags, u32 out, f32 scale, u32 screen, s32 list_index) {
    (void)list_index;
    u32 link = mem_u32(item + IT_LINK);
    mem_w32(out + TR_X, mem_u32(item + IT_X));
    mem_wf32(out + TR_Y, (f32)((f64)mem_f32(item + IT_Y) - K_Y_LIFT));
    mem_wf32(out + TR_Z, (f32)(s32)mem_s16(screen + SC_Z));
    mem_w32(out + TR_RX, 0);
    mem_w32(out + TR_RY, 0);
    mem_w32(out + TR_RZ, 0);
    mem_wf32(out + TR_SCALE, (f32)((f64)(s32)mem_s16(item + IT_DEPTH) * K_DEPTH));
    if ((mem_u16(item + IT_FLAGS) & 1) != 0 || mem_s8(A_A3E31) != 0) {
        mem_w8(item + IT_ALPHA, 0);
        return;
    }

    u32 kind = mem_u16(item + IT_KIND) & 0xFF00;
    s32 dest_pos = ovlc_80107968(item, mem_s8(item + IT_INDEX));     // s2: the destination index's scroll position
    s32 wrap_pos = ovlc_80107968(item, mem_s8(item + IT_WRAPPED));   // t0: the wrapped index's position
    u32 type = mem_u8(mem_u32(item + IT_TEMPLATE) + TP_TYPE) & 0xF;
    u32 fl = mem_u16(item + IT_FLAGS);
    s32 accel = (type == 1 || type == 5) ? 3 : 2;                    // a3
    mem_w16(item + IT_FLAGS, (u16)(fl & 0xFFFE));

    // 2. Fade.
    f32 target;                                                      // f10
    if ((fl & 2) != 0) {
        target = 0.0f;
    } else if ((fl & 4) != 0 && (flags & 1) != 0) {
        target = 128.0f;
    } else {
        target = 0.0f;
        if ((flags & 0x11) != 0)
            target = 255.0f;
    }
    if ((f32)(s32)mem_u8(item + IT_ALPHA) != target) {
        s32 a = mem_u8(item + IT_ALPHA);
        u32 sp = (u32)mem_u8(item + IT_FADE_SPEED) + 8;
        mem_w8(item + IT_FADE_SPEED, (u8)sp);
        s32 vel = (s8)(u8)sp;
        if ((f32)a < target) {
            f32 next = (f32)((f64)a + (f64)vel * K_FADE);
            if (target < next) {
                mem_w8(item + IT_ALPHA, (u8)f32_to_u32(target));
                mem_w8(item + IT_FADE_SPEED, 0);
            } else {
                mem_w8(item + IT_ALPHA, (u8)f32_to_u32(next));
            }
        } else {
            f32 next = (f32)((f64)a - (f64)vel * K_FADE);
            if (next < target) {
                mem_w8(item + IT_ALPHA, (u8)f32_to_u32(target));
                mem_w8(item + IT_FADE_SPEED, 0);
            } else {
                mem_w8(item + IT_ALPHA, (u8)f32_to_u32(next));
            }
        }
    }

    // 3. +84 / +87.
    s32 v84 = 0;                                                     // a0
    mem_w8(item + IT_87, 128);
    if (link != 0) {
        v84 = mem_s16(link + IT_84);
    } else if (kind == 0x8100) {
        v84 = mem_s16(item + IT_84);
        mem_w8(item + IT_87, 0);
    } else if ((flags & 0x10) != 0) {
        mem_w8(item + IT_87, 0);
    } else if (mem_u8(item + IT_ALPHA) == 255 && (flags & 0xA) != 0) {
        v84 = mem_s16(item + IT_84);
        mem_w8(item + IT_87, 0);
        v84 = (v84 + 1) & 0xFF;
    }
    mem_w16(item + IT_84, (u16)v84);
    if (mem_u8(item + IT_ALPHA) == 0) {
        if ((mem_u8(mem_u32(item + IT_TEMPLATE) + TP_TYPE) & 0xF) != 0) {
            u8 v = mem_u8(item + IT_WRAPPED);
            mem_w8(item + IT_PREV, v);
            mem_w8(item + IT_INDEX, v);
        }
        mem_w16(item + IT_SCROLL, (u16)dest_pos);
        mem_w16(item + IT_SCROLL_SPEED, 0);
        mem_w16(item + IT_84, (u16)v84);
        mem_w8(item + IT_SLIDE_SPEED, 0);
        mem_w16(item + IT_SLIDE, 0);
        return;
    }

    // 4. Slide.
    if ((mem_u16(mem_u32(item + IT_TEMPLATE) + TP_FLAGS) & 0x200) == 0) {
        f32 old = (f32)(s32)mem_s16(item + IT_SLIDE);                // f2: the slide before this frame
        if (link != 0 && (mem_u16(link + IT_FLAGS) & 0x10) != 0) {
            mem_w16(item + IT_SLIDE, mem_u16(link + IT_SLIDE));
        } else if ((mem_u16(item + IT_FLAGS) & 0x10) != 0) {
            if ((mem_u16(item + IT_FLAGS) & 0x80) == 0) {
                // Ease towards 0 from either side.
                s32 sp = mem_s8(item + IT_SLIDE_SPEED);
                bool neg = old < 0.0f;
                if (neg)
                    mem_w16(item + IT_SLIDE, (u16)(mem_u16(item + IT_SLIDE) + sp));
                else
                    mem_w16(item + IT_SLIDE, (u16)(mem_u16(item + IT_SLIDE) - sp));
                bool moving;
                if (neg && mem_s16(item + IT_SLIDE) < 0)
                    moving = true;
                else
                    moving = 0.0f < old && mem_s16(item + IT_SLIDE) > 0;
                if (!moving) {
                    mem_w8(item + IT_SLIDE_SPEED, 0);                // crossed or reached 0
                    mem_w16(item + IT_SLIDE, 0);
                } else {
                    u16 p = mem_u16(item + IT_SLIDE);
                    if ((u16)(p + 127) >= 255)
                        mem_w8(item + IT_SLIDE_SPEED, 2);            // |slide| > 127
                    else if ((u16)(p + 63) >= 127)
                        mem_w8(item + IT_SLIDE_SPEED, (u8)(mem_u8(item + IT_SLIDE_SPEED) + 1));  // 64..127
                    else
                        mem_w8(item + IT_SLIDE_SPEED, (u8)(mem_u8(item + IT_SLIDE_SPEED) - 1));  // within 63
                }
            } else {
                // Bounce: the speed carries the slide; below 0 it is pulled back by 8 a frame (floor -20).
                u16 v = (u16)(mem_u16(item + IT_SLIDE) + mem_s8(item + IT_SLIDE_SPEED));
                mem_w16(item + IT_SLIDE, v);
                if ((s16)v < 0) {
                    mem_w8(item + IT_SLIDE_SPEED, (u8)(mem_u8(item + IT_SLIDE_SPEED) + 8));
                    if (mem_s16(item + IT_SLIDE) < -20) {
                        mem_w16(item + IT_SLIDE, (u16)-20);
                        mem_w8(item + IT_SLIDE_SPEED, 0);
                    }
                } else if (old < 0.0f) {
                    mem_w8(item + IT_SLIDE_SPEED, 0);
                    mem_w16(item + IT_SLIDE, 0);
                } else {
                    mem_w8(item + IT_SLIDE_SPEED, (u8)(mem_u8(item + IT_SLIDE_SPEED) - 1));
                }
            }
            if (mem_s16(item + IT_SLIDE) == 0 && mem_s8(item + IT_SLIDE_SPEED) == 0)
                mem_w16(item + IT_FLAGS, (u16)(mem_u16(item + IT_FLAGS) & 0xFFEF));
        }
        u32 f = mem_u16(item + IT_FLAGS);
        if ((f & 0x80) != 0) {
            if (mem_s16(item + IT_SLIDE) == 0 && mem_s8(item + IT_SLIDE_SPEED) == 0)
                mem_w16(item + IT_FLAGS, (u16)(f & 0xFF7F));
        } else {
            u32 tpl = mem_u32(item + IT_TEMPLATE);
            s32 tx, ty;                                              // a1, a2
            if ((mem_u8(tpl + TP_TYPE) & 0x20) != 0) {
                tx = mem_s16(item + IT_ALT_X);
                ty = mem_s16(item + IT_ALT_Y);
            } else {
                tx = mem_s16(tpl + TP_X);
                ty = mem_s16(tpl + TP_Y);
            }
            s32 k = mem_s16(item + IT_SLIDE);                        // a0: the weight towards the target
            if (k > 0 || 0.0f < old) {
                tpl = mem_u32(item + IT_TEMPLATE);
                if ((mem_u8(tpl + TP_TYPE) & 0x20) == 0) {
                    s32 prod = (s32)((u32)((s32)mem_u16(tpl + TP_DEPTH) - mem_s16(item + IT_DEPTH)) * (u32)k);
                    f64 d = (f64)prod * K_SLIDE_DEPTH;
                    mem_wf32(out + TR_SCALE, (f32)((f64)mem_f32(out + TR_SCALE) + d));
                }
            } else if (k < 0 || old < 0.0f) {
                k += 127;
                u32 t = mem_u32(item + IT_TEMPLATE);
                s32 prod = (s32)((u32)((s32)mem_u16(t + TP_DEPTH) - mem_s16(item + IT_DEPTH)) * (u32)k);
                f64 d = (f64)prod * K_SLIDE_DEPTH;
                f32 sc = (f32)((f64)mem_f32(out + TR_SCALE) + d);    // f4
                mem_wf32(out + TR_SCALE, sc);
                if ((mem_u8(mem_u32(item + IT_TEMPLATE) + TP_TYPE) & 0x20) != 0) {
                    s32 sp = mem_s8(item + IT_SLIDE_SPEED);
                    if (sp != 0) {
                        f64 m = (f64)(sp - 6) * K_THIRD;
                        m = m * (f64)sc;
                        mem_wf32(out + TR_SCALE, (f32)(m + (f64)sc));
                    }
                }
            } else {
                k = 0;
            }
            f32 ftx = (f32)tx;                                       // f12
            f32 fk = (f32)k;                                         // f6
            f32 dx = ftx - mem_f32(item + IT_X);
            dx = dx * fk;
            dx = dx * K_SLIDE_XY;
            mem_wf32(out + TR_X, mem_f32(out + TR_X) + dx);
            f32 fty = (f32)ty;                                       // f8
            f32 dy = fty - mem_f32(item + IT_Y);
            dy = dy * fk;
            dy = dy * K_SLIDE_XY;
            mem_wf32(out + TR_Y, mem_f32(out + TR_Y) + dy);
            if (mem_s16(item + IT_SLIDE) == 0) {
                u32 f2 = mem_u16(item + IT_FLAGS);
                if ((f2 & 0x40) != 0) {
                    // The slide has ended: the target becomes the rest position and depth.
                    u32 t = mem_u32(item + IT_TEMPLATE);
                    mem_w16(item + IT_FLAGS, (u16)(f2 & 0xFFBF));
                    mem_wf32(item + IT_X, ftx);
                    mem_wf32(item + IT_Y, fty);
                    mem_w16(item + IT_DEPTH, mem_u16(t + TP_DEPTH));
                    if ((mem_u8(mem_u32(item + IT_TEMPLATE) + TP_TYPE) & 0x10) != 0 && mem_u16(item + IT_98) == 2)
                        mem_w16(item + IT_98, 0);
                }
                u32 kd = mem_u16(item + IT_KIND);
                if ((kd & 0xFF00) == 0x3200 && (kd & 0x40) != 0)
                    mem_w16(item + IT_KIND, (u16)(kd & 0xFF1F));
                u32 f3 = mem_u16(item + IT_FLAGS);
                if ((f3 & 0x20) != 0) {
                    mem_w16(item + IT_FLAGS, (u16)((f3 & 0xFFDF) | 1));   // hide from next frame
                    mem_w8(item + IT_ALPHA, 0);
                }
            }
        }
    }

    // 5. Scroll.
    if ((mem_u8(mem_u32(item + IT_TEMPLATE) + TP_TYPE) & 0xF) != 0) {
        s32 sv = mem_s16(item + IT_SCROLL_SPEED);
        if (sv != 0) {
            mem_w16(item + IT_SCROLL, (u16)(mem_u16(item + IT_SCROLL) + sv));
            s32 v = mem_s16(item + IT_SCROLL_SPEED);
            v = v >= 0 ? v + accel : v - accel;
            mem_w16(item + IT_SCROLL_SPEED, (u16)v);
            s32 nv = mem_s16(item + IT_SCROLL_SPEED);
            bool arrived;
            if (nv < 0)
                arrived = mem_s16(item + IT_SCROLL) < dest_pos;
            else
                arrived = nv > 0 && dest_pos < mem_s16(item + IT_SCROLL);
            if (arrived) {
                u8 w = mem_u8(item + IT_WRAPPED);
                mem_w16(item + IT_SCROLL, (u16)wrap_pos);
                mem_w16(item + IT_SCROLL_SPEED, 0);
                mem_w8(item + IT_PREV, w);
                mem_w8(item + IT_INDEX, w);
                if (item == mem_u32(A_FOCUS_ITEM))
                    mem_w8(item + IT_ALPHA, (u8)f32_to_u32(target));
            }
        } else {
            s32 cur = mem_s8(item + IT_INDEX);
            s32 prev = mem_s8(item + IT_PREV);
            if (prev != cur) {
                // A new index: start scrolling (down if it is lower) and wrap it into [min, max].
                mem_w16(item + IT_SCROLL_SPEED, (u16)(prev < cur ? 1 : -1));
                u32 f = mem_u16(item + IT_FLAGS);
                s32 hi = (s32)((f >> 8) & 0xF);
                s32 lo = (s32)((f >> 12) & 0xFFFF);
                if (hi == lo) {
                    mem_w8(item + IT_WRAPPED, mem_u8(item + IT_INDEX));
                } else {
                    s32 idx = mem_s8(item + IT_INDEX);
                    if (hi < idx)
                        mem_w8(item + IT_WRAPPED, (u8)lo);
                    else if (idx < lo)
                        mem_w8(item + IT_WRAPPED, (u8)hi);
                    else
                        mem_w8(item + IT_WRAPPED, (u8)idx);
                }
            }
        }
    }

    // 6. Depth scale, then the scroll applied by type.
    mem_wf32(out + TR_SCALE, mem_f32(out + TR_SCALE) * scale);
    u32 tb = mem_u8(mem_u32(item + IT_TEMPLATE) + TP_TYPE);
    u32 ty = tb & 0xF;
    if (ty == 1) {
        if ((tb & 0x40) != 0)
            mem_wf32(out + TR_Y, mem_f32(out + TR_Y) + (f32)(s32)mem_s16(item + IT_SCROLL));
        if ((mem_u8(mem_u32(item + IT_TEMPLATE) + TP_TYPE) & 0x80) != 0)
            mem_wf32(out + TR_X, mem_f32(out + TR_X) + (f32)(s32)mem_s16(item + IT_SCROLL));
        return;
    }
    if (ty == 5) {
        s32 ang = (s32)((f64)(s32)(mem_u8(item + IT_SCROLL_LO) * 180) * K_ANGLE);
        if ((tb & 0x40) != 0)
            mem_wf32(out + TR_RX, mem_f32(out + TR_RX) - (f32)ang);
        if ((mem_u8(mem_u32(item + IT_TEMPLATE) + TP_TYPE) & 0x80) != 0)
            mem_wf32(out + TR_RY, mem_f32(out + TR_RY) - (f32)ang);
        return;
    }
    u32 t2 = mem_u8(mem_u32(item + IT_TEMPLATE) + TP_TYPE) & 0xF;
    s32 ang;
    if (t2 == 3 || t2 == 8) {
        u32 b = ((u32)(s32)mem_s16(item + IT_SCROLL) << 1) & 0xFF;
        ang = (s32)((f64)(s32)(b * 180) * K_ANGLE);
    } else {
        ang = (s32)((f64)(s32)(mem_u8(item + IT_SCROLL_LO) * 180) * K_ANGLE);
    }
    if ((mem_u8(mem_u32(item + IT_TEMPLATE) + TP_TYPE) & 0x40) != 0)
        mem_wf32(out + TR_RX, mem_f32(out + TR_RX) + (f32)ang);
    if ((mem_u8(mem_u32(item + IT_TEMPLATE) + TP_TYPE) & 0x80) != 0)
        mem_wf32(out + TR_RY, mem_f32(out + TR_RY) + (f32)ang);
}

// N64 0x80108550: clears s16 +6 of every screen record (42 down to 0).
void menu_screens_clear_word6() {
    s32 off = 42 * (s32)SC_SIZE;
    do {
        mem_w16(A_SCREENS + (u32)off + SC_WORD6, 0);
        off -= (s32)SC_SIZE;
    } while (off >= 0);
}

// N64 0x80108574: sets up the menu render tree: clears 0x8015563C, runs 0x801067B4, makes the root node 0x80105900
// (kind 0 at the origin) and stores 0x8011388C(root, screen 0's header) at root +4 (its first child). Every
// screen's header (+88) gets parent = root and, for screens 0-41, next sibling (+96) = the next screen's header.
// Ends with menu_screens_clear_word6.
void menu_screens_init() {
    mem_w16(A_563C, 0);
    ovlc_801067B4();
    node_init(A_ROOT, 0, 0.0f, 0.0f, 0.0f);
    u32 r = ovlc_8011388C(A_ROOT, A_SCREENS + SC_HDR);
    mem_w32(A_ROOT + 4, r);
    u32 next = A_SCREENS + SC_SIZE + SC_HDR;
    for (s32 i = 0; i < (s32)SC_COUNT; i++) {
        u32 sc = A_SCREENS + (u32)i * SC_SIZE;
        mem_w32(sc + SC_HDR, A_ROOT);
        if (i < 42)
            mem_w32(sc + SC_HDR_NEXT, next);
        next += SC_SIZE;
    }
    menu_screens_clear_word6();
}

// N64 0x80108630: the number of free item-node slots (owner +288 == 0) among the 96.
s32 menu_slots_count_free() {
    s32 n = 0;
    u32 s = mem_u32(A_SLOTS);
    for (s32 i = 0; i < (s32)SL_COUNT; i++) {
        n += mem_u32(s + SL_OWNER) == 0 ? 1 : 0;
        s += SL_SIZE;
    }
    return n;
}

// N64 0x80108664: the first free item-node slot (owner +288 == 0), or 0 when all 96 are taken.
u32 menu_slot_find_free() {
    u32 s = mem_u32(A_SLOTS);
    for (s32 i = 0; i < (s32)SL_COUNT; i++) {
        if (mem_u32(s + SL_OWNER) == 0)
            return s;
        s += SL_SIZE;
    }
    return 0;
}

// N64 0x8010869C: builds the slot's four vertices (+224, 16 bytes each, cleared first) as the bounding rectangle of
// the item's model vertices (model +4, 8-byte entries {s16 x, s16 y, ...}, model +8 count): v0 (min x, min y),
// v1 (max x, min y), v2 (min x, max y), v3 (max x, max y). The first vertex seeds the bounds even if the count is 0.
void menu_slot_set_bbox_quad(u32 item, u32 slot) {
    u32 v = mem_u32(mem_u32(item + IT_MODEL) + 4);
    s32 min_x = mem_s16(v + 0);
    s32 max_x = mem_s16(v + 0);
    s32 min_y = mem_s16(v + 2);
    s32 max_y = mem_s16(v + 2);
    s32 i = 1;
    v += 8;
    if (i < (s32)mem_u16(mem_u32(item + IT_MODEL) + 8)) {
        do {
            if (mem_s16(v + 0) < min_x) min_x = mem_s16(v + 0);
            if (max_x < mem_s16(v + 0)) max_x = mem_s16(v + 0);
            if (mem_s16(v + 2) < min_y) min_y = mem_s16(v + 2);
            if (max_y < mem_s16(v + 2)) max_y = mem_s16(v + 2);
            i++;
            v += 8;
        } while (i < (s32)mem_u16(mem_u32(item + IT_MODEL) + 8));
    }
    mem_zero(slot + SL_BBOX, 64);
    mem_w16(slot + SL_BBOX + 0, (u16)min_x);
    mem_w16(slot + SL_BBOX + 32, (u16)min_x);
    mem_w16(slot + SL_BBOX + 16, (u16)max_x);
    mem_w16(slot + SL_BBOX + 48, (u16)max_x);
    mem_w16(slot + SL_BBOX + 2, (u16)min_y);
    mem_w16(slot + SL_BBOX + 18, (u16)min_y);
    mem_w16(slot + SL_BBOX + 34, (u16)max_y);
    mem_w16(slot + SL_BBOX + 50, (u16)max_y);
}

// N64 0x801087B8: gives every item of the screen a render node from the pool: owner = the item, item +108 = the
// slot, the bounding quad as its vertices (+12), display list 0x800F3930 (+16), display layer 4, node flag 0x80 in
// +24 (hidden until shown), the display record's depth (+36) = model +10 << 10 (3184 less with template flag
// 0x400), parent = the screen header (+88), next sibling 0. Then the header's first child (+92) and +308 = the
// first item's node, and the item nodes are chained as siblings in order. No check for running out of slots (the
// caller checks menu_slots_count_free first).
void menu_screen_nodes_alloc(u32 screen) {
    s32 n = 0;
    u32 it = mem_u32(screen + SC_ITEMS);
    if ((s32)mem_u8(mem_u32(screen + SC_TEMPLATE) + TPL_ITEM_COUNT) > 0) {
        do {
            u32 slot = menu_slot_find_free();
            mem_w32(slot + SL_OWNER, it);
            mem_w32(it + IT_NODE, slot);
            menu_slot_set_bbox_quad(it, slot);
            mem_w32(mem_u32(it + IT_NODE) + 12, slot + SL_BBOX);
            mem_w32(mem_u32(it + IT_NODE) + 16, A_ITEM_DL);
            node_attach_display(mem_u32(it + IT_NODE), 4);
            u32 node = mem_u32(it + IT_NODE);
            mem_w8(node + 24, (u8)(mem_u8(node + 24) | 0x80));
            u32 rec = mem_u32(mem_u32(it + IT_NODE) + 20);
            mem_wf32(rec + 36, (f32)(s32)((u32)(s32)mem_s16(mem_u32(it + IT_MODEL) + 10) << 10));
            if ((mem_u16(mem_u32(it + IT_TEMPLATE) + TP_FLAGS) & 0x400) != 0) {
                u32 r = mem_u32(mem_u32(it + IT_NODE) + 20);
                mem_wf32(r + 36, mem_f32(r + 36) - 3184.0f);
            }
            mem_w32(mem_u32(it + IT_NODE) + 0, screen + SC_HDR);
            mem_w32(mem_u32(it + IT_NODE) + 8, 0);
            n++;
            it += IT_SIZE;
        } while (n < (s32)mem_u8(mem_u32(screen + SC_TEMPLATE) + TPL_ITEM_COUNT));
    }
    u32 first = mem_u32(mem_u32(screen + SC_ITEMS) + IT_NODE);
    mem_w32(screen + SC_HDR_CHILD, first);
    mem_w32(screen + SC_NODES, first);
    it = mem_u32(screen + SC_ITEMS);
    n = 0;
    if ((s32)mem_u8(mem_u32(screen + SC_TEMPLATE) + TPL_ITEM_COUNT) - 1 > 0) {
        do {
            mem_w32(mem_u32(it + IT_NODE) + 8, mem_u32(it + IT_SIZE + IT_NODE));
            n++;
            it += IT_SIZE;
        } while (n < (s32)mem_u8(mem_u32(screen + SC_TEMPLATE) + TPL_ITEM_COUNT) - 1);
    }
}

// N64 0x8010895C: returns the screen's item nodes to the pool: +308 and the header's first child (+92) = 0, each
// item's slot owner = 0 and item +108 = 0.
void menu_screen_nodes_free(u32 screen) {
    mem_w32(screen + SC_NODES, 0);
    mem_w32(screen + SC_HDR_CHILD, 0);
    s32 n = 0;
    u32 it = mem_u32(screen + SC_ITEMS);
    if ((s32)mem_u8(mem_u32(screen + SC_TEMPLATE) + TPL_ITEM_COUNT) > 0) {
        do {
            mem_w32(mem_u32(it + IT_NODE) + SL_OWNER, 0);
            mem_w32(it + IT_NODE, 0);
            n++;
            it += IT_SIZE;
        } while (n < (s32)mem_u8(mem_u32(screen + SC_TEMPLATE) + TPL_ITEM_COUNT));
    }
}

// N64 0x801089B0: a screen's per-frame visibility. Items with alpha 0 get node flag 0x80 (hidden); if any item is
// visible the screen needs nodes: without them (+308 == 0) they are allocated when enough slots are free and the
// result is 0 this frame either way; with them the result is 1 and the slide offset +14 moves: shown (flags & 0x31:
// 1 current screen, 0x10 screens 38 / 39, 0x20 not set by the loop seen) it drops by a speed that shrinks by 1 a
// frame, stopping at 0; hidden it grows by a speed that grows by 1, capped at 136 (speed then 16). No visible item:
// the nodes are freed. Returns whether the caller should animate / draw the items. `index` is not read.
s32 menu_screen_update(u32 screen, u32 flags, s32 index) {
    (void)index;
    s32 vis = 0;
    s32 n = 0;
    u32 it = mem_u32(screen + SC_ITEMS);
    if ((s32)mem_u8(mem_u32(screen + SC_TEMPLATE) + TPL_ITEM_COUNT) > 0) {
        do {
            if (mem_u8(it + IT_ALPHA) != 0) {
                vis = 1;
            } else {
                u32 node = mem_u32(it + IT_NODE);
                if (node != 0)
                    mem_w8(node + 24, (u8)(mem_u8(node + 24) | 0x80));
            }
            n++;
            it += IT_SIZE;
        } while (n < (s32)mem_u8(mem_u32(screen + SC_TEMPLATE) + TPL_ITEM_COUNT));
    }
    if (vis == 0) {
        if (mem_u32(screen + SC_NODES) != 0)
            menu_screen_nodes_free(screen);
        return vis;
    }
    if (mem_u32(screen + SC_NODES) == 0) {
        s32 free_n = menu_slots_count_free();
        vis = 0;
        if (!(free_n < (s32)mem_u8(mem_u32(screen + SC_TEMPLATE) + TPL_ITEM_COUNT))) {
            menu_screen_nodes_alloc(screen);
            vis = 0;
        }
    }
    if ((flags & 0x31) != 0) {
        mem_w16(screen + SC_SLIDE, (u16)(mem_u16(screen + SC_SLIDE) - mem_u16(screen + SC_SLIDE_SPEED)));
        u16 sp = (u16)(mem_u16(screen + SC_SLIDE_SPEED) - 1);
        s32 s = mem_s16(screen + SC_SLIDE);
        mem_w16(screen + SC_SLIDE_SPEED, sp);
        if (s <= 0) {
            mem_w16(screen + SC_SLIDE_SPEED, 0);
            mem_w16(screen + SC_SLIDE, 0);
        }
    } else if (mem_s16(screen + SC_SLIDE) < 136) {
        u16 sp = (u16)(mem_u16(screen + SC_SLIDE_SPEED) + 1);
        u16 s = (u16)(mem_u16(screen + SC_SLIDE) + sp);
        mem_w16(screen + SC_SLIDE_SPEED, sp);
        mem_w16(screen + SC_SLIDE, s);
    } else {
        mem_w16(screen + SC_SLIDE, 136);
        mem_w16(screen + SC_SLIDE_SPEED, 16);
    }
    return vis;
}

// N64 0x80108B10: the menu overlay's start-up: installs the menu camera paths (0x800F5CF0), clears the exit word
// 0x800457A0 and 0x80155634, item depth scale 0x80155640 = 1.0, allocates the heap blocks 0x8015562C (0x12000),
// 0x80155638 (0xA000), 0x80155624 (0x11000) and the item-node pool 0x80155628 (96 x 296 = 28416), then
// menu_screens_init, 0x8010A458 and 0x8011C5B0.
void menu_ovl_init() {
    cam_path_init(A_CAM_PATHS);
    mem_w32(A_EXIT, 0);
    mem_w32(A_55634, 0);
    mem_wf32(A_ITEM_SCALE, 1.0f);
    mem_w32(A_HEAP_B, heap_alloc(0x12000));
    mem_w32(A_HEAP_C, heap_alloc(0xA000));
    mem_w32(A_HEAP_A, heap_alloc(0x11000));
    mem_w32(A_SLOTS, heap_alloc(28416));
    menu_screens_init();
    ovlc_8010A458();
    ovlc_8011C5B0();
}

// N64 0x80108BB0: frees the four heap blocks menu_ovl_init allocated (0x80155638, 0x8015562C, 0x80155624, then the
// node pool 0x80155628).
void menu_ovl_free() {
    heap_free(mem_u32(A_HEAP_C));
    heap_free(mem_u32(A_HEAP_B));
    heap_free(mem_u32(A_HEAP_A));
    heap_free(mem_u32(A_SLOTS));
}

// N64 0x80108BF8: an item's draw flags: `flags` | 2 when item `index` is the screen's cursor (+4), | 8 when the
// template's +16 equals the cursor, and | 2 for kind-0x13 items (+96 high byte) whose id (+96 & 0x3F) equals
// 0x800A958E or 0x800A9590 (the two picked ids, e.g. a match set-up's chosen entries; guess).
u32 menu_item_flags(s32 index, u32 item, u32 screen, u32 flags) {
    u32 kd = mem_u16(item + IT_KIND);
    s32 cursor = mem_s16(screen + SC_CURSOR);
    s32 id = (s32)(kd & 0x3F);
    if (index == cursor)
        flags |= 2;
    if (mem_s16(mem_u32(item + IT_TEMPLATE) + TP_16) == cursor)
        flags |= 8;
    if ((kd & 0xFF00) == 0x1300) {
        if (id == mem_s16(A_A958E))
            flags |= 2;
        else if (id == mem_s16(A_A9590))
            flags |= 2;
    }
    return flags;
}

}  // namespace nm
