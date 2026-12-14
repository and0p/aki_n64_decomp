// Host copies of the match globals, the byte-order helper and the stop for untranslated paths.
#include "vp_host.h"
#include <cstdio>
#include <cstdlib>

namespace vpw2 {

u8 *g_ram;
HostHooks g_host;

Wrestler g_wrestlers[4];
WrestlerCtx g_wrestler_ctx;
u32 g_match_type;
u32 g_match_rules;
Wrestler *g_ai_self;
Wrestler *g_ai_opp;
Wrestler *g_ai_partner;
Wrestler *g_ai_opp_partner;
u32 g_ai_blk;

void swap_runs(u8 *p, const SwapRun *runs, int nruns) {
    for (int i = 0; i < nruns; i++) {
        u8 *q = p + runs[i].off;
        for (int k = 0; k < runs[i].count; k++, q += runs[i].size) {
            if (runs[i].size == 2) {
                u8 t = q[0]; q[0] = q[1]; q[1] = t;
            } else if (runs[i].size == 4) {
                u8 t = q[0]; q[0] = q[3]; q[3] = t;
                t = q[1]; q[1] = q[2]; q[2] = t;
            }
        }
    }
}

void trap(const char *func, const char *what) {
    std::fprintf(stderr, "vpw2: the original traps in %s: %s\n", func, what);
    std::abort();
}

void undecompiled(const char *func, const char *what) {
    std::fprintf(stderr, "vpw2: undecompiled path in %s: %s\n", func, what);
    std::abort();
}

}  // namespace vpw2
