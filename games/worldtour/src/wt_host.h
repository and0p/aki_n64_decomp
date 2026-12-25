// Host side of the WCW vs. nWo: World Tour decompilation: the globals it owns and the hooks the host fills
// in. Kept to what the decompiled code needs; it grows with the decomp.
#pragma once
#include "wt_types.h"
#include "wt_globals.h"
#include "wt_state_ids.h"
#include "wt_ai_mode_ids.h"
#include "wt_enums.h"

namespace wt {

// Calls out of the match logic that the decompilation does not translate (drawing, sound).
// Same convention as games/revenge/src and games/nomercy/src: a sound call in the original becomes host_sfx_slot /
// host_sfx, never a comment.
struct HostHooks {
    void (*hud)(const char *what, s32 a, s32 b);  // HUD drawing calls
    void (*sfx)(s32 slot, s32 id);                // sound effects (slot -1: not tied to a wrestler)
};
extern HostHooks g_host;

inline void host_sfx_slot(s32 slot, s32 id) { if (g_host.sfx) g_host.sfx(slot, id); }
inline void host_sfx(s32 id) { if (g_host.sfx) g_host.sfx(-1, id); }

// A field of the wrestler record that types.h does not name yet, by its N64 offset:
// `wf<s16>(w, 0x22)`. Host byte order, like the named fields. Name the field in types.h when it is
// understood, regenerate wt_types.h and replace the uses.
template <class T> inline T &wf(Wrestler *w, u32 off) { return *(T *)((u8 *)w + off); }

// N64 0x800F07F0: the four wrestler records (928 bytes each).
extern Wrestler g_wrestlers[4];
// N64 0x800F1710: the CPU AI's four 84-byte blocks (g_ai_state).
extern AiBlock g_ai_blocks[4];

// ---- the state handlers' context ----
// World Tour has no context record (nor has Revenge): the handlers take no argument and read globals that
// wrestler_update fills each frame (games/worldtour/symbols/types.h). Each pointer is kept twice on the N64
// (0x800F1680 and 0x800F1670 for self, and so on); the host keeps one, set where wrestler_update sets both.
// The host names are Revenge's (games/revenge/src/rv_host.h), so the decompiled code reads the same; World Tour's
// symbol names are in brackets. World Tour keeps no pointer to the tag partner's record (Revenge's
// g_cur_partner): its index is Wrestler.partner, and wrestler_update copies its flags into partner_flags.
extern Wrestler *g_cur_wrestler;  // N64 0x800F1680 / 0x800F1670 (g_cur_wrestler / g_cur_wrestler2)
extern Wrestler *g_cur_opponent;  // N64 0x800F1684 / 0x800F1674 (g_cur_opponent / 2): the record of g_cur_opp_slot
extern Wrestler *g_cur_rec_c;     // N64 0x800F1688 / 0x800F1678 (g_cur_partner / 2): the record of +0x341 pair_other
extern Wrestler *g_cur_rec_d;     // N64 0x800F168C / 0x800F167C (g_cur_other / 2): the record of +0x342 third_slot
extern s8 g_cur_slot;             // N64 0x800F1698 (g_cur_index)
extern s8 g_cur_opp_slot;         // N64 0x800F16B0 (g_opp_index)
extern s8 g_cur_far;              // N64 0x800F16B1 (g_input_far): the stick pushed past 41, or set by the AI
extern u16 g_cur_buttons;         // N64 0x800F16B2 (g_input_held)
extern u16 g_cur_pressed;         // N64 0x800F16B4 (g_input_pressed)

// ---- the CPU AI's view: host mirrors of N64 pointers ----
extern AiBlock *g_ai_cur_block;   // N64 0x800F1868: the block of the CPU being decided
extern Wrestler *g_ai_self;       // N64 0x800F1860 (A_AI_SELF)
extern Wrestler *g_ai_opp;        // N64 0x800F1864 (A_AI_OPP)

// ---- host-only scratch in RDRAM ----
// World Tour uses 4 MB; the image is 8 MB (wt_base.h RAM_SIZE), so 0x80400000 and up is free for stand-ins of
// the original's stack buffers (which have no address here). Each address once, no two overlapping; add new
// ones here (grep 0x807F games/worldtour/src).
// - 0x807FE500, 44 bytes: text_create's (0x80028E90) number text buffer (wt_main_text_objects.cpp, its sp+44)
// - 0x807FE540, 24 bytes: text_slot_find's key record (wt_main_text_objects.cpp, its sp+36)

}  // namespace wt
