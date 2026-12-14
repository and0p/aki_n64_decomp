// wm_replay: runs the WrestleMania 2000 decompilation (src/wm2000) over an emulator trace and writes its own trace of
// the same regions, for tools/trace/diff.py to compare. The WM2000 counterpart of nm_replay
// (_re_docs/individual_games/wwf_wrestlemania_2000/harness_plan.md).
//
//     wm_replay IN.akt OUT.akt [--step | --free] [--from K] [--frames N] [--rom ROM.z64] [--keep-going]
//
// --step (default) starts every frame from the recorded state of the frame before (the trace's regions of record k
// over the replay's own image), so each frame is checked on its own; --free starts once from record K (default 0) and
// then runs on its own state. In both modes the host supplies, from the trace: the pads as the game read them (region
// "pads" of record k + 1: pads_read runs before match_tick in match_run's loop) and rng_main's state (region
// "main_misc" of record k: the idle loop is patched out by akiemu --no-idle-rng, but the camera and the renderer draw
// from it outside match_tick). The cartridge DMAs (animation streams) read the ROM (--rom, the USA V1.2 .z64).
// Record k of the output is the state after k frames, like the input; records up to K are copied.
//
// The library calls are src/tools/wm_replay_host.cpp's. WM2000's unported() aborts (wm_host.cpp has no hook like
// No Mercy's set_unported_hook), so --keep-going catches SIGABRT: the reason is on stderr, the count here is by frame.
#include <csetjmp>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "akt_trace.h"
#include "wm_replay_host.h"
#include "../wm2000/wm_funcs.h"
#include "../wm2000/wm_state.h"

using namespace wm2000;

namespace {

const akt::Trace *g_in;
size_t g_frame_running;
akt::Writer g_out;
bool g_keep_going;
std::jmp_buf g_frame_jmp;
volatile std::sig_atomic_t g_in_tick;
std::vector<u8> g_rom;
std::map<std::string, size_t> g_audio_counts;

void load_region(const akt::Trace &t, size_t k, const akt::Region &r) {
    std::memcpy(g_ram + ram_off(r.addr), t.bytes(k, r), r.size);
}

// unported() and trap() print their reason and call abort(): with --keep-going inside a tick, back to the frame loop.
extern "C" void on_abort(int) {
    if (g_keep_going && g_in_tick) {
        g_in_tick = 0;
        std::longjmp(g_frame_jmp, 1);
    }
    std::fprintf(stderr, "frame %zu: stopped (reason above)\n", g_frame_running);
    g_out.close();
    std::_Exit(2);
}

// One match_tick; false when it stopped at unported code (or a trap) under --keep-going.
bool run_tick() {
    std::signal(SIGABRT, on_abort);  // the CRT resets a handler once it has run
    if (setjmp(g_frame_jmp))
        return false;
    g_in_tick = 1;
    match_tick();
    g_in_tick = 0;
    return true;
}

void on_audio(const char *what, s32, s32) { g_audio_counts[what]++; }

// The match clock (A_MATCH_CLOCK, s16 minutes / seconds / frames) as a tick count, from a record's region bytes.
bool clock_ticks(const akt::Trace &t, size_t k, u32 &out) {
    for (const akt::Region &r : t.regions) {
        if (A_MATCH_CLOCK >= r.addr && A_MATCH_CLOCK + 6 <= r.addr + r.size) {
            const u8 *p = t.bytes(k, r) + (A_MATCH_CLOCK - r.addr);
            s32 m = (s16)(p[0] << 8 | p[1]), s = (s16)(p[2] << 8 | p[3]), f = (s16)(p[4] << 8 | p[5]);
            out = (u32)((m * 60 + s) * 30 + f);
            return true;
        }
    }
    return false;
}

}  // namespace

int main(int argc, char **argv) {
    const char *in = nullptr, *out = nullptr, *rom = nullptr;
    bool step = true;
    size_t from = 0, count = (size_t)-1;
    for (int i = 1; i < argc; i++) {
        if (!std::strcmp(argv[i], "--step"))
            step = true;
        else if (!std::strcmp(argv[i], "--free"))
            step = false;
        else if (!std::strcmp(argv[i], "--from") && i + 1 < argc)
            from = (size_t)std::atol(argv[++i]);
        else if (!std::strcmp(argv[i], "--frames") && i + 1 < argc)
            count = (size_t)std::atol(argv[++i]);
        else if (!std::strcmp(argv[i], "--keep-going"))
            g_keep_going = true;
        else if (!std::strcmp(argv[i], "--rom") && i + 1 < argc)
            rom = argv[++i];
        else if (!in)
            in = argv[i];
        else if (!out)
            out = argv[i];
    }
    if (!in || !out) {
        std::fprintf(stderr, "usage: wm_replay IN.akt OUT.akt [--step | --free] [--from K] [--frames N] [--rom ROM.z64] [--keep-going]\n");
        return 1;
    }
    if (rom) {
        if (!akt::read_file(rom, g_rom)) {
            std::fprintf(stderr, "%s: cannot open the ROM\n", rom);
            return 1;
        }
        if (g_rom.size() < 0x40 || g_rom[0] != 0x80 || g_rom[1] != 0x37) {
            std::fprintf(stderr, "%s: not a big-endian (.z64) ROM\n", rom);
            return 1;
        }
        // USA V1.2 is the revision the symbols and the decompilation are for. V1.0 has the same id (NWXE) and version
        // byte (0), so the header's CRC tells them apart: V1.2 BCACD7CB 39BFD590, V1.0 90A59003 31089864.
        static const u8 kV12Crc[8] = {0xBC, 0xAC, 0xD7, 0xCB, 0x39, 0xBF, 0xD5, 0x90};
        if (std::memcmp(&g_rom[0x10], kV12Crc, 8) != 0)
            std::fprintf(stderr, "%s: warning: not WWF WrestleMania 2000 USA V1.2 (the header CRC differs)\n", rom);
        g_replay_host.rom = g_rom.data();
        g_replay_host.rom_size = g_rom.size();
    }
    g_replay_host.audio = on_audio;

    static akt::Trace t;
    if (!akt::read_trace(in, t) || t.image.size() != RAM_SIZE || t.frames.empty()) {
        std::fprintf(stderr, "%s: not a trace with a RAM image\n", in);
        return 1;
    }
    std::string game = akt::header_game(t.header);
    if (game != "wm2000") {
        std::fprintf(stderr, "%s: a trace of \"%s\", not wm2000\n", in, game.c_str());
        return 1;
    }
    const akt::Region *pads = t.region("pads");
    const akt::Region *misc = t.region("main_misc");
    if (!pads || !misc) {
        std::fprintf(stderr, "%s: the trace has no \"pads\" or \"main_misc\" region (tools/trace/wm2000_regions.toml)\n", in);
        return 1;
    }
    g_in = &t;
    std::vector<u8> ram(t.image);
    g_ram = ram.data();

    if (!g_out.open(out, t.header, step ? "step" : "free"))
        return 1;
    size_t last = t.frames.size() - 1;
    if (count != (size_t)-1 && from + count < last)
        last = from + count;
    for (size_t k = 0; k <= from && k < t.frames.size(); k++)
        g_out.copy(t, k);
    for (const akt::Region &r : t.regions)
        load_region(t, from, r);
    state_import();

    size_t skipped = 0, multi = 0;
    for (size_t k = from; k < last; k++) {
        g_frame_running = k + 1;
        if (step && k != from) {
            for (const akt::Region &r : t.regions)
                load_region(t, k, r);
            state_import();
        }
        // What the host supplies for this frame (both live only in the image: no host variable to import).
        load_region(t, k + 1, *pads);
        load_region(t, k, *misc);
        // A record of an akiemu --tick-hook trace holds whole ticks, almost always one; when two finished inside one
        // emulator step, the match clock (counted once a tick in play) shows it.
        u32 c0 = 0, c1 = 0;
        int ticks = 1;
        if (clock_ticks(t, k, c0) && clock_ticks(t, k + 1, c1) && c1 - c0 >= 2 && c1 - c0 <= 4)
            ticks = (int)(c1 - c0);
        bool ok = true;
        for (int n = 0; n < ticks && ok; n++)
            ok = run_tick();
        if (ticks > 1)
            multi++;
        if (!ok) {
            std::fprintf(stderr, "skipped frame %zu\n", k + 1);
            skipped++;
            g_out.copy(t, k + 1);
            continue;
        }
        state_export();
        g_out.frame(t, k + 1, g_ram);
    }
    if (multi)
        std::printf("%zu records ran as several ticks\n", multi);
    if (skipped)
        std::printf("%zu frames stopped at unported code (reasons on stderr) and were written as recorded\n", skipped);
    std::printf("cartridge DMAs: %u (%u bytes); music-library calls: %u\n", g_replay_host.dmas, g_replay_host.dma_bytes,
                g_replay_host.audio_calls);
    for (const auto &e : g_audio_counts)
        std::printf("%6zu %s\n", e.second, e.first.c_str());
    g_out.close();
    std::printf("replayed frames %zu-%zu (%s)\n", from + 1, last, step ? "step" : "free");
    return 0;
}
