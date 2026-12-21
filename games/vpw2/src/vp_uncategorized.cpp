// vp_uncategorized.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_uncategorized.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800F8E18: state 0xB2: an unused test pose nothing is known to set.
// - Step 0: puts the wrestler at x 0, z 0, y 90, facing -1024, and plays, mode 0, an animation the d-pad
//   picks: none 12279, up 8268, right 8269, down 8270, left 8271 (a later test wins: left > down > right > up).
// - Step 1: returns to standing when the animation ends.
// No Mercy: state_D2_test_pose (0x800EB51C).
// - Facing is set to -1024 (No Mercy 0).
// - The animations are 12279 / 8268-8271, four distinct ones for up / right / down / left (No Mercy's 12491 /
//   12496 / 12501 / 12506, down and left the same).
void state_B2_test_pose(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        w->pos.x = 0.0f;
        w->pos.z = 0.0f;
        w->facing = -1024;
        w->pos.y = 90.0f;
        u16 buttons = ctx->buttons;
        s32 anim = 12279;
        if (buttons & btn::DUp)  // up
            anim = 8268;
        if (buttons & btn::DRight)  // right
            anim = 8269;
        if (buttons & btn::DDown)  // down
            anim = 8270;
        if (buttons & btn::DLeft)  // left
            anim = 8271;
        wrestler_set_anim(w, anim, 0);
        w->state_step++;
    } else if (w->state_step == 1 && w->anim_frames_left <= 0) {
        wrestler_set_state_now(w, state::Standing);
    }
}

// N64 0x800EEE6C: an empty function (jr ra).
void nullsub_4() {
}

// N64 0x800EEE74: an empty function (jr ra).
void nullsub_5() {
}

// N64 0x800F26FC: does nothing.
void nullsub_7() {
}

// N64 0x800F2704: does nothing.
void nullsub_8() {
}

// N64 0x800FBF90: returns 0 (no callers).
s32 func_800FBF90(void) {
    return 0;
}

// The test the two "friend in a hold" branches of ai_decide_in_ring share: within 15 / 16 / 20
// situations the skill (AI block +0x20) is rolled whole, otherwise halved. Inlined twice in the
// original; it has no address of its own.
s32 fd3dc_help_chance() {
    s32 situation = mem_s32(blk(0x48));
    if (situation == 15 || situation == 16 || situation == 20)
        return mem_s32(blk(0x20));
    return mem_s32(blk(0x20)) / 2;
}

// N64 0x80150230: state 0xA6: does nothing.
void state_A6_do_nothing(WrestlerCtx *ctx) { (void)ctx; }
}  // namespace vpw2
