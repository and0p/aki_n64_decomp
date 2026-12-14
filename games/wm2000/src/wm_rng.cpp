// wm_rng.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_rng.cpp; checked against the
// machine code only.
#include "wm_funcs.h"

namespace wm2000 {

// N64 0x8013B484: a value (0-999) from the 32-entry random pool (s16 at 0x80158B28) at a slot picked by
// rng_main, replaced by a new rng_match draw.
// No Mercy: rand_pool_next (0x8012DFF4). No difference found.
s32 rand_pool_next() {
    u32 entry = A_RAND_POOL + 2u * (rng_main() & 0x1F);  // No Mercy's g_rand_pool
    s32 value = mem_s16(entry);
    mem_w16(entry, (u16)rng_match());
    return value;
}

// N64 0x8013B4D4: true when a pool draw is <= n (n out of 1000; n = 0 always fails).
// No Mercy: chance_check (0x8012E040). n is taken as an s16; rand_pool_next is inlined.
s32 chance_check(s32 per_mille) {
    s16 n = (s16)per_mille;
    if (n == 0)
        return 0;
    u32 entry = A_RAND_POOL + 2u * (rng_main() & 0x1F);  // the random pool
    s16 value = mem_s16(entry);
    mem_w16(entry, (u16)rng_match());
    return !(n < value);
}

// N64 0x8013B54C: the match LCG (s = s * 0x5D588B65 + inc), returning (s & 0xFFFFF) / 1000, drawn again
// while that is 1000 or more.
// No Mercy: rng_match (0x8012E07C). No difference found.
s32 rng_match() {
    u32 increment = mem_u32(A_RNG_MATCH_INC);  // loaded once, before the loop
    s32 value;
    do {
        u32 seed = mem_u32(A_RNG_MATCH_STATE) * 0x5D588B65u + increment;
        mem_w32(A_RNG_MATCH_STATE, seed);
        u32 product_hi = (u32)(((u64)(seed & 0xFFFFF) * 0x10624DD3u) >> 32);  // multu by the reciprocal of 1000
        value = (s32)(product_hi << 10) >> 16;  // = (seed & 0xFFFFF) / 1000
    } while (!(value < 1000));
    return value;
}

// N64 0x80031280: the main segment's generator: s = ((4s + 2) * (4s + 3)) >> 2 on the word at 0x80048830.
// No Mercy: rng_main (0x80036110). No difference found; the state is read from RDRAM here (No Mercy keeps it
// in the host variable g_rng_main_state).
u32 rng_main() {
    u32 shifted = mem_u32(0x80048830) << 2;  // the main RNG state (No Mercy g_rng_main_state, 0x80053780)
    u32 state = (shifted + 2) * (shifted + 3) >> 2;
    mem_w32(0x80048830, state);
    return state;
}

}  // namespace wm2000
