// Host copies of the match globals, the byte-order helper and the stop for untranslated paths.
#include "rv_funcs.h"
#include <cstdio>
#include <cstdlib>

namespace revenge {

u8 *g_ram;
HostHooks g_host;

Wrestler g_wrestlers[4];
AiBlock g_ai_blocks[4];
Wrestler *g_cur_wrestler;
Wrestler *g_cur_opponent;
Wrestler *g_cur_partner;
Wrestler *g_cur_rec_c;
Wrestler *g_cur_rec_d;
u8 g_cur_slot;
u8 g_cur_opp_slot;
u16 g_cur_buttons;
u16 g_cur_pressed;
AiBlock *g_ai_cur_block;
Wrestler *g_ai_self;
Wrestler *g_ai_opp;
u32 g_match_type;
u32 g_match_rules;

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
    std::fprintf(stderr, "revenge: the original traps in %s: %s\n", func, what);
    std::abort();
}

void undecompiled(const char *func, const char *what) {
    std::fprintf(stderr, "revenge: undecompiled path in %s: %s\n", func, what);
    std::abort();
}

}  // namespace revenge
