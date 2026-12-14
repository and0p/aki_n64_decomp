// The replay harness's side of WrestleMania 2000's host boundary (src/tools/wm_replay_host.cpp): what the library code
// of wm_libultra.h and the stubs of wm_main_unported.cpp do in a replay. wm_replay links these instead of those two
// files (CMakeLists.txt, WM2000_BOUNDARY).
#pragma once
#include <cstddef>
#include <cstdint>

namespace wm2000 {

struct ReplayHost {
    // The ROM (big-endian .z64) for the cartridge DMAs (osEPiStartDma): the animation streams, rom_dma.
    const uint8_t *rom = nullptr;
    size_t rom_size = 0;
    // Called for each music-library call (the effect / song number or handle and a second value); may be null.
    void (*audio)(const char *what, int32_t a, int32_t b) = nullptr;
    // Counts, for the report at the end.
    uint32_t dmas = 0, dma_bytes = 0, audio_calls = 0;
};
extern ReplayHost g_replay_host;

// Where cur_frame_sp() puts the stack frames the original keeps on its thread's stack (rom_dma's message queue,
// text_create's number string): a scratch area at the top of the 8 MB, below akiemu's tick-hook cave (0x807FF000).
// Those words differ from the game's (its stack addresses) and are compared as unknown.
constexpr uint32_t kReplayStackTop = 0x807FE000;

}  // namespace wm2000
