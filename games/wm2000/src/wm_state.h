// The host variables of wm_host.h and their exchange with the RDRAM image, for whatever runs the decompilation from a RAM snapshot (the replay harness that did was removed 2026-12-14)
// and anything else that starts the decompilation from a RAM snapshot.
//
// WrestleMania 2000's decomp keeps far less in host variables than No Mercy's (games/nomercy/src/nm_state.h): the wrestler
// records, the AI blocks, the handler context globals (the N64 block at 0x801588F0), the AI's three pointers and the
// match type / rules words. Everything else lives in the image and is reached through mem_*() at its N64 address, so
// only these need copying. state_import() fills them from the image (byte-swapping the records, turning N64 record
// addresses into host pointers); state_export() writes them back the same way.
#pragma once
#include "wm_funcs.h"

namespace wm2000 {

// RDRAM image <-> host variables.
void state_import();
void state_export();

// The host mirror of a record pointer: g_wrestlers + index for an N64 address A_WRESTLERS + 1172 x index. The
// original forms these from a slot that may be -1 (no partner), giving the address just before the array, so any
// index from -4 to 7 is kept as a host pointer of the same offset; any other word (0, or a stale value) is kept as
// it was and written back unchanged.
Wrestler *wrestler_from_n64(u32 addr);
u32 wrestler_to_n64(const Wrestler *w);

}  // namespace wm2000
