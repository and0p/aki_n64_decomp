// Host side of the WWF WrestleMania 2000 decompilation: the globals it owns and the hooks the host fills
// in. Kept to what the decompiled code needs; it grows with the decomp.
#pragma once
#include "wm_types.h"
#include "wm_globals.h"
#include "wm_state_ids.h"
#include "wm_ai_mode_ids.h"
#include "wm_enums.h"

namespace wm2000 {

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
// `wf<s16>(w, 0x1A)`. Host byte order, like the named fields. Name the field in types.h when it is
// understood, regenerate wm_types.h and replace the uses.
template <class T> inline T &wf(Wrestler *w, u32 off) { return *(T *)((u8 *)w + off); }

// N64 0x801671E0: the four wrestler records (1172 bytes each).
extern Wrestler g_wrestlers[4];
// N64 0x80167028: the CPU AI's four 108-byte blocks (A_AI_BLOCKS).
extern AiBlock g_ai_blocks[4];

// ---- the state handlers' context ----
// No context record is passed: the handlers take no argument and read globals that wrestler_update
// fills each frame, as in Revenge (games/wm2000/symbols/types.h, globals.toml). On the N64 they are one
// block at 0x801588F0 laid out like a packed WrestlerCtx, each pointer kept once. No Mercy's WrestlerCtx
// gathers the same: self, rec_a .. rec_d, slot, slot_a .. slot_d, buttons, pressed, the other input words.
extern Wrestler *g_cur_wrestler;  // N64 0x801588F8 (WrestlerCtx.self)
extern Wrestler *g_cur_opponent;  // N64 0x801588FC: the record of g_cur_opp_slot (rec_a)
extern Wrestler *g_cur_partner;   // N64 0x80158900: the record of +0x41D (rec_b)
extern Wrestler *g_cur_rec_c;     // N64 0x80158904: the record of +0x419 (rec_c)
extern Wrestler *g_cur_rec_d;     // N64 0x80158908: the record of +0x41A (rec_d)
extern s8 g_cur_slot;             // N64 0x801588F0
extern s8 g_cur_opp_slot;         // N64 0x801588F1: +0x41B (slot_a)
extern s8 g_cur_partner_slot;     // N64 0x801588F2: +0x41D (slot_b)
extern s8 g_cur_slot_c;           // N64 0x801588F3: +0x419
extern s8 g_cur_slot_d;           // N64 0x801588F4: +0x41A
extern u16 g_cur_buttons;         // N64 0x8015890C
extern u16 g_cur_pressed;         // N64 0x8015890E
extern u16 g_cur_held2;           // N64 0x80158910: input entry +0x0A
extern u16 g_cur_pressed2;           // N64 0x80158912: input entry +0x0C
extern u16 g_cur_stick_pushed;         // N64 0x80158914: input entry +0x08
extern s16 g_cur_stick_x;         // N64 0x80158916: input entry +0x04
extern s16 g_cur_stick_y;         // N64 0x80158918: input entry +0x06

// ---- the CPU AI's view: host mirrors of N64 pointers ----
extern AiBlock *g_ai_cur_block;   // N64 0x80168430 (No Mercy's A_AI_BLOCK)
extern Wrestler *g_ai_self;       // N64 0x8016F088 (No Mercy's A_AI_SELF)
extern Wrestler *g_ai_opp;        // N64 0x80166F90 (No Mercy's A_AI_OPP)

// N64 0x8008DC00 / 0x8009EE18: the match type and rule words, set outside the match (No Mercy's
// g_match_type / g_match_rules by map_fields.py, 73 of 79 and 41 of 48 votes).
extern u32 g_match_type;
extern u32 g_match_rules;

}  // namespace wm2000
