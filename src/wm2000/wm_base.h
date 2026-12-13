// WWF WrestleMania 2000 (US, V1.2) decompilation: basic types and N64 memory access.
//
// A faithful C-style translation of the match overlay (ovl_d), function by function, written by
// difference from the No Mercy decompilation in src/nomercy (see
// _re_docs/individual_games/wwf_wrestlemania_2000/decomp_plan.md): same order of float operations, same
// integer widths, same data as the original. Each function carries its N64 address
// (`// N64 0x800EE5D0`) and, where it has one, its No Mercy counterpart. Nothing here has been run
// against the game: the code is checked against the machine code only.
//
// State the decompiled code owns lives in host structs with the N64 layout (wm_types.h, generated
// from _re_docs/symbols/wm2000/types.h); everything else it reads stays in an N64-order image of
// RDRAM, read through mem_*(). The helpers are the same as src/nomercy/nm_base.h's, in this
// game's own namespace so the trees stay independent.
#pragma once
#include <cstdint>
#include <cstring>

namespace wm2000 {

typedef uint8_t u8;
typedef int8_t s8;
typedef uint16_t u16;
typedef int16_t s16;
typedef uint32_t u32;
typedef int32_t s32;
typedef uint64_t u64;
typedef int64_t s64;
typedef float f32;
typedef double f64;

// One run of a byte-swap table: `count` elements of `size` bytes at `off` (wm_types.h).
struct SwapRun {
    u32 off;
    u8 size;
    u16 count;
};

// ---- the RDRAM image (N64 byte order), 8 MB ----

enum { RAM_SIZE = 0x800000 };
extern u8 *g_ram;

inline u32 ram_off(u32 addr) { return addr & 0x7FFFFF; }
inline u8 mem_u8(u32 a) { return g_ram[ram_off(a)]; }
inline s8 mem_s8(u32 a) { return (s8)g_ram[ram_off(a)]; }
inline u16 mem_u16(u32 a) { const u8 *p = g_ram + ram_off(a); return (u16)(p[0] << 8 | p[1]); }
inline s16 mem_s16(u32 a) { return (s16)mem_u16(a); }
inline u32 mem_u32(u32 a) {
    const u8 *p = g_ram + ram_off(a);
    return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3];
}
inline s32 mem_s32(u32 a) { return (s32)mem_u32(a); }
inline f32 mem_f32(u32 a) { u32 v = mem_u32(a); f32 f; std::memcpy(&f, &v, 4); return f; }
inline f64 mem_f64(u32 a) {
    uint64_t v = (uint64_t)mem_u32(a) << 32 | mem_u32(a + 4);
    f64 d; std::memcpy(&d, &v, 8); return d;
}
inline void mem_w8(u32 a, u8 v) { g_ram[ram_off(a)] = v; }
inline void mem_w16(u32 a, u16 v) { u8 *p = g_ram + ram_off(a); p[0] = (u8)(v >> 8); p[1] = (u8)v; }
inline void mem_w32(u32 a, u32 v) {
    u8 *p = g_ram + ram_off(a);
    p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v;
}
inline void mem_wf32(u32 a, f32 f) { u32 v; std::memcpy(&v, &f, 4); mem_w32(a, v); }

// Converts `n` bytes of an N64-layout struct between N64 byte order and host order, in place
// (the same operation both ways).
void swap_runs(u8 *p, const SwapRun *runs, int nruns);

// A path of the original the decompilation has not translated yet. Reaching one stops with the
// function and what is missing, instead of silently doing something else.
[[noreturn]] void unported(const char *func, const char *what);
#define WM_UNPORTED(what) ::wm2000::unported(__func__, what)

// The checks the original's compiler put around every divide by a variable: `break 7` when the divisor is 0
// (div and divu), `break 6` when a signed divide overflows (INT32_MIN / -1). The game stops there, so the host
// does too (trap() reports the function and which check, then aborts) instead of running C++ undefined
// behaviour. A divide by a constant has no checks in the original (it becomes a multiply) and stays a plain /.
// The checks come before the quotient or remainder is used, so WM_REM traps exactly like WM_DIV.
[[noreturn]] void trap(const char *func, const char *what);
inline s32 div_trap(s32 a, s32 b, const char *func) {
    if (b == 0) trap(func, "break 7: signed divide by zero");
    if (b == -1 && a == INT32_MIN) trap(func, "break 6: signed divide overflow");
    return a / b;
}
inline s32 rem_trap(s32 a, s32 b, const char *func) {
    if (b == 0) trap(func, "break 7: signed divide by zero");
    if (b == -1 && a == INT32_MIN) trap(func, "break 6: signed divide overflow");
    return a % b;
}
inline u32 divu_trap(u32 a, u32 b, const char *func) {
    if (b == 0) trap(func, "break 7: unsigned divide by zero");
    return a / b;
}
inline u32 remu_trap(u32 a, u32 b, const char *func) {
    if (b == 0) trap(func, "break 7: unsigned divide by zero");
    return a % b;
}
#define WM_DIV(a, b) ::wm2000::div_trap((s32)(a), (s32)(b), __func__)
#define WM_REM(a, b) ::wm2000::rem_trap((s32)(a), (s32)(b), __func__)
#define WM_DIVU(a, b) ::wm2000::divu_trap((u32)(a), (u32)(b), __func__)
#define WM_REMU(a, b) ::wm2000::remu_trap((u32)(a), (u32)(b), __func__)

}  // namespace wm2000
