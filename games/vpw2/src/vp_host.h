// Host side of the Virtual Pro Wrestling 2 decompilation: the globals it owns and the hooks the
// host fills in. Kept to what the decompiled code needs; it grows with the decomp.
#pragma once
#include "vp_types.h"
#include "vp_state_ids.h"
#include "vp_ai_mode_ids.h"
#include "vp_globals.h"
#include "vp_enums.h"

namespace vpw2 {

// Calls out of the match logic that the decompilation does not translate (drawing, sound).
// Same convention as games/nomercy/src: a sound call in the original becomes host_sfx_slot / host_sfx,
// never a comment.
struct HostHooks {
    void (*hud)(const char *what, s32 a, s32 b);  // HUD drawing calls
    void (*sfx)(s32 slot, s32 id);                // sound effects (slot -1: not tied to a wrestler)
};
extern HostHooks g_host;

inline void host_sfx_slot(s32 slot, s32 id) { if (g_host.sfx) g_host.sfx(slot, id); }
inline void host_sfx(s32 id) { if (g_host.sfx) g_host.sfx(-1, id); }

// A field of the wrestler record that types.h does not name yet, by its N64 offset:
// `wf<s16>(w, 0x24)`. Host byte order, like the named fields. Name the field in types.h when it is
// understood, regenerate vp_types.h and replace the uses.
template <class T> inline T &wf(Wrestler *w, u32 off) { return *(T *)((u8 *)w + off); }

// ---- small records the match code passes around (not in types.h: they live on the stack) ----

// A body for the wrestler-against-wrestler push and the lying-body distance: an ellipse rx by rz
// round `center`, turned by `angle`. Not No Mercy's order: the angle is at +0x0C, the centre at +0x10.
struct Body {
    f32 rx, ry, rz;
    s32 angle;
    Vec3 center;
    u32 w1c;  // +0x1C: ? a fourth word copied with the centre (the wrestler's +0xD4); 32 bytes in all
};
// What object_model_update takes and gives back (as No Mercy's).
struct ObjectPose {
    Vec3 pos;
    s32 angle[4];
};
// The style record hud_text takes (as No Mercy's).
struct HudTextStyle {
    s16 x, y;
    f32 anchor_x, anchor_y, scale_x, scale_y;
    u8 r, g, b, a;
};

// ---- the CPU AI's view (No Mercy's names): host mirrors of N64 pointers ----
// N64 0x80175A70 / 0x8016C144 / 0x80175AA8 / 0x801758D8: the CPU being updated, its opponent, its
// partner and the opponent's partner (records in g_wrestlers).
extern Wrestler *g_ai_self;
extern Wrestler *g_ai_opp;
extern Wrestler *g_ai_partner;
extern Wrestler *g_ai_opp_partner;
// The N64 address of the CPU's AI block (the pointer at 0x8016D0A0); blk(off) is a field of it.
extern u32 g_ai_blk;
inline u32 blk(u32 off) { return g_ai_blk + off; }

// N64 0x8016C450: the four wrestler records (788 bytes each).
extern Wrestler g_wrestlers[4];
extern WrestlerCtx g_wrestler_ctx;  // N64 0x8015D970: the one context record wrestler_update fills each frame
// N64 0x800980A0 / 0x800A44D8: the match type and rule words, set outside the match.
extern u32 g_match_type;
extern u32 g_match_rules;

}  // namespace vpw2
