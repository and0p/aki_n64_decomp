// Host side of the WCW/nWo Revenge decompilation: the globals it owns and the hooks the host fills
// in. Kept to what the decompiled code needs; it grows with the decomp.
#pragma once
#include "rv_types.h"
#include "rv_globals.h"
#include "rv_state_ids.h"
#include "rv_ai_mode_ids.h"
#include "rv_enums.h"

namespace revenge {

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
// understood, regenerate rv_types.h and replace the uses.
template <class T> inline T &wf(Wrestler *w, u32 off) { return *(T *)((u8 *)w + off); }

// N64 0x800F9D10: the four wrestler records (944 bytes each).
extern Wrestler g_wrestlers[4];
// N64 0x800F9B88: the CPU AI's four 96-byte blocks (g_ai_state).
extern AiBlock g_ai_blocks[4];

// ---- the state handlers' context ----
// Revenge has no context record: the handlers take no argument and read globals that wrestler_update
// fills each frame (games/revenge/symbols/types.h, globals.toml). Each pointer is kept twice on the
// N64 (0x800EB408 and 0x800FAF5C for self, and so on); the host keeps one, set where wrestler_update
// sets both. No Mercy's WrestlerCtx gathers the same: self, rec_a .. rec_d, slot, slot_a, buttons, pressed.
extern Wrestler *g_cur_wrestler;  // N64 0x800EB408 / 0x800FAF5C
extern Wrestler *g_cur_opponent;  // N64 0x800EB40C / 0x800F9B00: the record of g_cur_opp_slot
extern Wrestler *g_cur_partner;   // N64 0x800EB410 / 0x800FABE0: the record of +0x355
extern Wrestler *g_cur_rec_c;     // N64 0x800EB414 / 0x800F9B64: the record of +0x351
extern Wrestler *g_cur_rec_d;     // N64 0x800EB418 / 0x800FAF7C: the record of +0x352
extern u8 g_cur_slot;             // N64 0x800FADB8
extern u8 g_cur_opp_slot;         // N64 0x800FABE4
extern u16 g_cur_buttons;         // N64 0x800FABE6
extern u16 g_cur_pressed;         // N64 0x800FAF8A

// ---- the CPU AI's view: host mirrors of N64 pointers ----
extern AiBlock *g_ai_cur_block;   // N64 0x800FABD0: the block of the CPU being decided
extern Wrestler *g_ai_self;       // N64 0x800FAF58 (No Mercy's A_AI_SELF)
extern Wrestler *g_ai_opp;        // N64 0x800F9B60 (No Mercy's A_AI_OPP)

// N64 0x8007E280 / 0x8007F0A0: the match type and rule words, set outside the match (No Mercy's
// g_match_type / g_match_rules by map_fields.py, 16 of 17 and 16 of 19 votes).
extern u32 g_match_type;
extern u32 g_match_rules;

// The address of a stand-in for the calling function's `frame`-byte N64 stack frame, for decompiled code that keeps
// buffers in its own frame (rom_dma's message queue). Host layer; a stub that stops (No Mercy's is the same
// undecompiled stub, nm_main_undecompiled.cpp).
u32 cur_frame_sp(u32 frame);

// Host-only RDRAM scratch: stand-ins for buffers the original keeps in its own stack frame, where the decomp must
// hand a callee an N64 address. Above the 4 MB the game uses (the image is 8 MB, RAM_SIZE); the original never
// touches them. Keep new ranges clear of these (games/wm2000/src / games/vpw2/src use one A_STACK = 0x807FF000 instead).
// - 0x807FFE00-0x807FFE1B: barrier_update (rv_main_ropes.cpp), its two f32[3] points (sp+16, sp+32) for
//   view_x_less.
// - 0x807FFF00-0x807FFF1F: text_create (rv_main_text_objects.cpp), the 32-byte number string (sp+16) that
//   number_format writes and the text record points at while it is measured and drawn.
// cur_frame_sp above has no range yet: give it one outside these when it is defined.

}  // namespace revenge
