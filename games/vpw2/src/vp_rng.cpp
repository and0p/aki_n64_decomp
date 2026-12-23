// vp_rng.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_rng.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x8014088C: a value from the 32-entry pool (0x8015DCB8, picked by rng_main), replaced by a new
// draw of rng_match.
// No Mercy: rand_pool_next (0x8012DFF4). No difference found (the pool's address is this game's).
s32 rand_pool_next() {
    u32 entry = A_RAND_POOL + 2u * (u32)(rng_main() & 0x1F);  // No Mercy's g_rand_pool
    s32 value = mem_s16(entry);
    mem_w16(entry, (u16)rng_match());
    return value;
}

// N64 0x80140944: the match random number, 0-999: seed = seed * 0x5D588B65 + increment, repeated
// until (seed & 0xFFFFF) / 1000 is below 1000.
// No Mercy: rng_match (0x8012E07C). No difference found (the increment, 0x8015DCB4, is read once
// before the loop; nothing in the loop writes it).
s32 rng_match() {
    u32 increment = mem_u32(A_RNG_MATCH_INC);  // No Mercy's g_rng_match_inc
    u32 result;
    do {
        u32 seed = mem_u32(A_RNG_MATCH_STATE) * 0x5D588B65u + increment;  // No Mercy's g_rng_match_state
        result = (seed & 0xFFFFF) / 1000;
        mem_w32(A_RNG_MATCH_STATE, seed);
    } while (!((s32)result < 1000));
    return (s32)result;
}

// N64 0x801408D8: true with probability (n + 1) / 1000: 0 for n 0, else whether n is not below the next
// pool value (the pool 0x8015DCB8 entry picked by rng_main, replaced by a new rng_match draw).
// No Mercy: chance_check (0x8012E040). rand_pool_next is inlined here (same order: rng_main, the
// read, rng_match, the write); same result.
s32 chance_check(s32 n) {
    if (n == 0)
        return 0;
    u32 entry = A_RAND_POOL + 2u * (u32)(rng_main() & 0x1F);  // No Mercy's g_rand_pool
    s32 below = n < mem_s16(entry);
    mem_w16(entry, (u16)rng_match());
    return below ^ 1;
}

// N64 0x80032050: the main segment's generator: s = state << 2; state = ((s + 2) * (s + 3)) >> 2.
// No Mercy: rng_main (0x80036110). No difference found (the state is the RDRAM word 0x80048670 here).
u32 rng_main() {
    u32 shifted = mem_u32(0x80048670) << 2;  // rng_main's state (No Mercy's g_rng_main_state)
    u32 state = (shifted + 2) * (shifted + 3) >> 2;
    mem_w32(0x80048670, state);
    return state;
}

}  // namespace vpw2
