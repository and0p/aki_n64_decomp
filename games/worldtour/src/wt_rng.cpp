// wt_rng.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_rng.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x800A039C: a value from the 32-entry pool (picked by rng_main), replaced by a new rng_match draw.
// Revenge: rand_pool_next (0x800D4148). No difference found.
s16 rand_pool_next() {
    s16 index = (s16)(rng_main() & 0x1F);
    s16 value = mem_s16(A_RAND_POOL + 2 * (s32)index);
    mem_w16(A_RAND_POOL + 2 * (s32)index, (u16)rng_match());
    return value;
}

// N64 0x800A0468: the match generator, 0-999: s = s * 0x5D588B65 + inc, (s & 0xFFFFF) / 1000 as s16, drawn
// again while 1000 or more.
// Revenge: rng_match (0x800D4204). The increment (0x800F05C4) is re-read on every draw; returns s16.
s16 rng_match() {
    s16 value;
    do {
        // 0x800F05C0: the state (Revenge A_RNG_MATCH_STATE); 0x800F05C4: the increment (A_RNG_MATCH_INC).
        mem_w32(A_RNG_MATCH_STATE, mem_u32(A_RNG_MATCH_STATE) * 0x5D588B65u + mem_u32(A_RNG_MATCH_INC));
        value = (s16)((mem_u32(A_RNG_MATCH_STATE) & 0xFFFFF) / 1000u);
    } while (!(value < 1000));
    return value;
}

// N64 0x800A0410: 1 when the next random-pool value (rand_pool_next) is at most `chance`, else 0; chances are
// 0-999.
// Revenge: chance_check (0x800D4198). The pool draw is a call to rand_pool_next (inline in Revenge); returns s32.
s32 chance_check(s16 chance) {
    s16 value = rand_pool_next();
    if (!(chance < value))
        return 1;
    return 0;
}

// N64 0x80011BF0: the main segment's generator: s = ((4s + 2) x (4s + 3)) >> 2 (unsigned 32-bit), state at
// 0x80032C40; returns the new state.
// No Mercy: rng_main (0x80036110). No difference found (the state is read and written in RDRAM here).
u32 rng_main() {
    u32 shifted = mem_u32(A_RNG_MAIN_STATE) << 2;
    u32 next = (shifted + 2) * (shifted + 3) >> 2;
    mem_w32(A_RNG_MAIN_STATE, next);
    return next;
}

}  // namespace wt
