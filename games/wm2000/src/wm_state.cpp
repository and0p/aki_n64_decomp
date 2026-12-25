// wm_state.h: the host variables of wm_host.h from / to the RDRAM image (the replay harness's state import / export).
// No Mercy's counterpart is games/nomercy/src/nm_state.cpp (its kVars table and the WrestlerCtx exchange).
#include "wm_state.h"
#include <cstring>

namespace wm2000 {

namespace {

// One host variable: `count` records of `size` bytes at N64 address `addr`, swapped by `runs` or as elements of
// `elem` bytes (1: no swap).
struct Var {
    u32 addr;
    void *p;
    u32 size;
    const SwapRun *runs;
    int nruns;
    u8 elem;
    int count;
};

#define RUNS(T) k##T##Swap, (int)(sizeof(k##T##Swap) / sizeof(SwapRun))
const Var kVars[] = {
    {A_WRESTLERS, g_wrestlers, sizeof(Wrestler), RUNS(Wrestler), 0, 4},
    {A_AI_BLOCKS, g_ai_blocks, sizeof(AiBlock), RUNS(AiBlock), 0, 4},
    {A_CUR_SLOT, &g_cur_slot, 1, nullptr, 0, 1, 1},
    {A_CUR_OPP_SLOT, &g_cur_opp_slot, 1, nullptr, 0, 1, 1},
    {A_CUR_PARTNER_SLOT, &g_cur_partner_slot, 1, nullptr, 0, 1, 1},
    {A_CUR_SLOT_C, &g_cur_slot_c, 1, nullptr, 0, 1, 1},
    {A_CUR_SLOT_D, &g_cur_slot_d, 1, nullptr, 0, 1, 1},
    {A_CUR_BUTTONS, &g_cur_buttons, 2, nullptr, 0, 2, 1},
    {A_CUR_PRESSED, &g_cur_pressed, 2, nullptr, 0, 2, 1},
    {A_CUR_HELD2, &g_cur_held2, 2, nullptr, 0, 2, 1},
    {A_CUR_PRESSED2, &g_cur_pressed2, 2, nullptr, 0, 2, 1},
    {A_CUR_STICK_PUSHED, &g_cur_stick_pushed, 2, nullptr, 0, 2, 1},
    {A_CUR_STICK_X, &g_cur_stick_x, 2, nullptr, 0, 2, 1},
    {A_CUR_STICK_Y, &g_cur_stick_y, 2, nullptr, 0, 2, 1},
    {A_MATCH_TYPE, &g_match_type, 4, nullptr, 0, 4, 1},
    {A_MATCH_RULES, &g_match_rules, 4, nullptr, 0, 4, 1},
};
#undef RUNS

void copy_var(const Var &v, bool to_host) {
    for (int i = 0; i < v.count; i++) {
        u8 *host = (u8 *)v.p + i * v.size;
        u8 *ram = g_ram + ram_off(v.addr) + i * v.size;
        if (to_host)
            std::memcpy(host, ram, v.size);
        else
            std::memcpy(ram, host, v.size);
        u8 *swap = to_host ? host : ram;
        if (v.runs) {
            swap_runs(swap, v.runs, v.nruns);
        } else if (v.elem > 1) {
            SwapRun r = {0, v.elem, (u16)(v.size / v.elem)};
            swap_runs(swap, &r, 1);
        }
    }
}

// The pointer globals: N64 address of the word, the host pointer, and the word as imported (written back unchanged
// when it named no record).
struct WrestlerPtr {
    u32 addr;
    Wrestler **p;
    u32 raw;
};
WrestlerPtr g_wrestler_ptrs[] = {
    {A_CUR_WRESTLER, &g_cur_wrestler, 0},
    {A_CUR_OPPONENT, &g_cur_opponent, 0},
    {A_CUR_PARTNER, &g_cur_partner, 0},
    {A_CUR_REC_C, &g_cur_rec_c, 0},
    {A_CUR_REC_D, &g_cur_rec_d, 0},
    {A_AI_SELF, &g_ai_self, 0},
    {A_AI_OPP, &g_ai_opp, 0},
};
u32 g_ai_block_raw;

constexpr s32 kWrestlerSize = 1172;
constexpr s32 kAiBlockSize = 108;

}  // namespace

Wrestler *wrestler_from_n64(u32 addr) {
    s32 d = (s32)(addr - A_WRESTLERS);
    if (d % kWrestlerSize != 0)
        return nullptr;
    s32 index = d / kWrestlerSize;
    if (index < -4 || index > 7)
        return nullptr;
    return g_wrestlers + index;  // may lie outside the array, as the original's address does
}

u32 wrestler_to_n64(const Wrestler *w) { return A_WRESTLERS + (u32)((w - g_wrestlers) * kWrestlerSize); }

void state_import() {
    for (const Var &v : kVars)
        copy_var(v, true);
    for (WrestlerPtr &w : g_wrestler_ptrs) {
        w.raw = mem_u32(w.addr);
        *w.p = wrestler_from_n64(w.raw);
    }
    g_ai_block_raw = mem_u32(A_AI_BLOCK);
    s32 d = (s32)(g_ai_block_raw - A_AI_BLOCKS);
    g_ai_cur_block = (d % kAiBlockSize == 0 && d >= 0 && d / kAiBlockSize < 4) ? g_ai_blocks + d / kAiBlockSize : nullptr;
}

void state_export() {
    for (const Var &v : kVars)
        copy_var(v, false);
    for (const WrestlerPtr &w : g_wrestler_ptrs)
        mem_w32(w.addr, *w.p ? wrestler_to_n64(*w.p) : w.raw);
    mem_w32(A_AI_BLOCK, g_ai_cur_block ? A_AI_BLOCKS + (u32)((g_ai_cur_block - g_ai_blocks) * kAiBlockSize) : g_ai_block_raw);
}

}  // namespace wm2000
