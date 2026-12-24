// wt_uncategorized.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_uncategorized.cpp; checked
// against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800BC1B8: plays w's turn animation for the get-up animation get_up_anim stored for its slot
// (0x800F1970), and sets the turn step to cover the turn to `angle` over the animation.
// - By the slot's s16 at 0x800F1970: 3043 / 3049 / 3058-3061 play 3046, 3044 / 3050 play 3047,
//   3045 / 3051 play 3048, mode 1.
// - turn_step = angle_diff(angle, facing) / anim_player +4 (frame count).
// Revenge: stance_turn_anim (0x800E1560). Other ids (3043-3061 -> 3046-3048 against 3885-3902 -> 3888-3890,
// table 0x800F1970 against 0x800F98D8). The default animation is an uninitialised local here, not the caller's a2:
// the function takes two arguments.
void stance_turn_anim(Wrestler *w, s32 angle) {
    s16 anim;
    // s16 per slot at 0x800F1970: the get-up animation (Revenge's stance animation table 0x800F98D8)
    switch (mem_s16(A_STANCE_ANIM + 2 * (s32)w->slot) - 3043) {
    case 0: case 6: case 15: case 16: case 17: case 18:
        anim = 3046;
        break;
    case 1: case 7:
        anim = 3047;
        break;
    case 2: case 8:
        anim = 3048;
        break;
    default:
        // ? The original plays an uninitialised stack local (sp+30). get_up_anim, the only writer found of
        // 0x800F1970, stores only values in the table above.
        WT_UNDECOMPILED("stance_turn_anim: animation from an uninitialised local");
    }
    wrestler_set_anim(w, anim, 1);
    s32 turn = angle_diff(angle, w->facing);
    s32 frames = (s32)w->anim_player[4];  // AnimPlayer.frame_count (lbu)
    // ? div with the compiler's break trap when the byte is 0 (it is unsigned, so the -1 trap cannot fire).
    if (frames == 0)
        WT_UNDECOMPILED("stance_turn_anim: an animation of no frames (division by zero)");
    w->turn_step = WT_DIV(turn, frames);
}

// N64 0x800992E0: stores a zero byte at the address it is given (empties a C string, or clears a byte
// flag) and returns that address. The second argument is only spilled to its home slot, never read.
// No callers found by the index (reached through a table, or dead).
u32 str_clear(u32 dest, s32 unused) {
    (void)unused;  // spilled to the caller's arg slot (sw a1, 4(sp)) and never read
    mem_w8(dest, 0);
    return dest;
}

// N64 0x8009F818: empty function (jr ra). No callers found by the index.
void nullsub_14() {
}

// N64 0x800A4000: empty function (jr ra). No callers found by the index.
void nullsub_15() {
}

// N64 0x800A4158: empty function (jr ra). No callers found by the index.
void nullsub_16() {
}
}  // namespace wt
