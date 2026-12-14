// rv_rng.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_rng.cpp; checked against the
// machine code only.
#include "rv_funcs.h"

namespace revenge {

// N64 0x800D4148: a value from the 32-entry pool (picked by rng_main), replaced by a new rng_match draw.
// No Mercy: rand_pool_next (0x8012DFF4). The pool is s16 at 0x800EB638; returns the entry as s16.
s16 rand_pool_next() {
    u32 entry = A_RAND_POOL + 2 * (rng_main() & 0x1F);  // the pool (No Mercy's g_rand_pool)
    s16 value = mem_s16(entry);
    mem_w16(entry, (u16)rng_match());
    return value;
}

// N64 0x800D4204: the match generator, 0-999: s = s * 0x5D588B65 + inc, (s & 0xFFFFF) / 1000, drawn
// again while 1000 or more.
// No Mercy: rng_match (0x8012E07C). State at 0x800EB630, increment at 0x800EB634 (read once, before the
// loop); the quotient is taken as s16 (sll 10 / sra 16 of the multiply-high). No other difference found.
s32 rng_match() {
    u32 increment = mem_u32(A_RNG_MATCH_INC);  // No Mercy's g_rng_match_inc
    s16 value;
    do {
        u32 seed = mem_u32(A_RNG_MATCH_STATE) * 0x5D588B65u + increment;  // No Mercy's g_rng_match_state
        mem_w32(A_RNG_MATCH_STATE, seed);
        value = (s16)((seed & 0xFFFFF) / 1000);
    } while (!(value < 1000));
    return value;
}

// N64 0x800D4198: true when the next random-pool value (rand_pool_next, inline here) is at most `chance`
// (`chance` read as an s16); chances are 0-999.
// No Mercy: chance_check (0x8012E040). No early 0 for a zero chance (a pool value of 0 then still passes); the pool
// draw is inline (rng_main & 0x1F into the s16 pool at 0x800EB638, refilled from rng_match), as rand_pool_next.
u8 chance_check(s32 chance) {
    s16 value = rand_pool_next();
    return !((s16)chance < value) ? 1 : 0;
}

// N64 0x8001C580: the main segment's generator: s = ((s << 2) + 2) * ((s << 2) + 3) >> 2, returned.
// No Mercy: rng_main (0x80036110). No difference found (state at 0x80037230).
u32 rng_main() {
    u32 shifted = mem_u32(0x80037230) << 2;  // u32: the generator state (No Mercy's g_rng_main_state)
    u32 next = (shifted + 2) * (shifted + 3) >> 2;
    mem_w32(0x80037230, next);
    return next;
}

}  // namespace revenge
