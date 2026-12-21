// Random numbers: rng_main (main segment), rng_match and its pool.
#include "nm_funcs.h"

namespace nm {

// N64 0x80036110: the main segment's generator (also driven by the camera and, on hardware, the
// idle loop; the replay recordings include the idle loop's calls).
u32 rng_main() {
    u32 shifted = g_rng_main_state << 2;
    g_rng_main_state = (shifted + 2) * (shifted + 3) >> 2;
    return g_rng_main_state;
}

// N64 0x8012E07C: 0-999.
s32 rng_match() {
    u32 value;
    do {
        g_rng_match_state = g_rng_match_state * 0x5D588B65u + g_rng_match_inc;
        value = (g_rng_match_state & 0xFFFFF) / 1000;
    } while (!((s32)value < 1000));
    return (s32)value;
}

// N64 0x8012DFF4: a value from the 32-entry pool (picked by rng_main), replaced by a new draw.
s32 rand_pool_next() {
    s16 *entry = &g_rand_pool[rng_main() & 0x1F];
    s32 value = *entry;
    *entry = (s16)rng_match();
    return value;
}

// N64 0x8012E040: true when a pool value (0-999) is <= n: (n + 1) / 1000 of the time; 0 never, without a draw.
s32 chance_check(s32 n) {
    if (n == 0)
        return 0;
    return !(n < rand_pool_next());
}

}  // namespace nm
