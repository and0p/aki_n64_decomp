// Match functions whose purpose the code does not explain. Move one to its system's file once it is understood.
#include "nm_uncategorized.h"

namespace nm {

// N64 0x800EB51C: an unused weapon-swing test nothing sets.
// - Step 0: puts it at the ring's centre (x 0, z 0, y 90, facing 0) and plays, mode 0, the hard two-handed
//   weapon swing (12491 + 5 x family, as state_26_weapon_swing) the d-pad picks: none 12491 (stairs / half
//   table), up 12496 (bat), right 12501 (big swing, large object), down or left 12506 (battering-ram smack);
//   a later test wins (left/down > right > up).
// - Step 1: returns to Standing when the animation ends.
void state_D2_test_pose(WrestlerCtx *ctx) {
    Wrestler *w = ctx->self;
    if (w->state_step == 0) {
        w->facing = 0;
        w->pos.x = 0.0f;
        w->pos.z = 0.0f;
        w->pos.y = 90.0f;
        u16 buttons = ctx->buttons;
        // 12491 + 5 x family: no d-pad 12491 (stairs / half table), up 12496 (bat), right 12501 (large swing), down / left 12506 (ram)
        s32 anim = 12491;
        if (buttons & btn::DUp)
            anim = 12496;
        if (buttons & btn::DRight)
            anim = 12501;
        if (buttons & btn::DDown)
            anim = 12506;
        if (buttons & btn::DLeft)
            anim = 12506;
        wrestler_set_anim(w, anim, 0);
        w->state_step++;
    } else if (w->state_step == 1 && w->anim_frames_left <= 0) {
        wrestler_set_state_now(w, state::Standing);
    }
}

// N64 0x80119C20: does nothing (jr ra). Called once, from the fall recorder 0x80118A20 (at 0x80119038);
// the decomp omits that call since it has no effect.
void nullsub_5_0() {
}

}  // namespace nm
