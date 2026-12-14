// Host copies of the match globals, the byte-order helper and the stop for untranslated paths.
#include "wt_funcs.h"
#include <cstdio>
#include <cstdlib>

namespace wt {

u8 *g_ram;
HostHooks g_host;

Wrestler g_wrestlers[4];
AiBlock g_ai_blocks[4];
Wrestler *g_cur_wrestler;
Wrestler *g_cur_opponent;
Wrestler *g_cur_rec_c;
Wrestler *g_cur_rec_d;
s8 g_cur_slot;
s8 g_cur_opp_slot;
s8 g_cur_far;
u16 g_cur_buttons;
u16 g_cur_pressed;
AiBlock *g_ai_cur_block;
Wrestler *g_ai_self;
Wrestler *g_ai_opp;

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
    std::fprintf(stderr, "wt: the original traps in %s: %s\n", func, what);
    std::abort();
}

void undecompiled(const char *func, const char *what) {
    std::fprintf(stderr, "wt: undecompiled path in %s: %s\n", func, what);
    std::abort();
}

}  // namespace wt
