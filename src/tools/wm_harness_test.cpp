// wm_harness_test: checks of the WrestleMania 2000 replay harness that need no recording (CTest wm_harness_test).
// - state_import / state_export give back the image they read (records byte-swapped both ways, the pointer words
//   through host pointers, a word that names no record kept as it was);
// - the replay's message queues and cartridge DMA (wm_replay_host.cpp) behave as the library's machine code;
// - a trace written by akt::Writer reads back through akt::read_trace;
// - every state in g_state_handlers dispatches to a handler (wm_states.cpp).
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "akt_trace.h"
#include "wm_replay_host.h"
#include "../wm2000/wm_funcs.h"
#include "../wm2000/wm_state.h"

using namespace wm2000;

namespace {

int g_failures;

void check(bool ok, const char *what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        g_failures++;
    }
}

u32 g_seed = 12345;
u8 next_byte() {
    g_seed = g_seed * 1103515245u + 12345u;
    return (u8)(g_seed >> 16);
}

void test_state_roundtrip(std::vector<u8> &ram) {
    for (u8 &b : ram)
        b = next_byte();
    // Some pointer words that name records (the rest stay random: kept as they were).
    mem_w32(A_CUR_WRESTLER, A_WRESTLERS + 1172 * 2);
    mem_w32(A_CUR_OPPONENT, A_WRESTLERS - 1172);  // slot -1: the address before the array
    mem_w32(A_CUR_PARTNER, 0);
    mem_w32(A_AI_SELF, A_WRESTLERS + 1172 * 3);
    mem_w32(A_AI_BLOCK, A_AI_BLOCKS + 108 * 1);
    std::vector<u8> before(ram);
    state_import();
    check(g_cur_wrestler == &g_wrestlers[2], "A_CUR_WRESTLER -> g_wrestlers[2]");
    check((uintptr_t)g_cur_opponent == (uintptr_t)g_wrestlers - sizeof(Wrestler), "A_CUR_OPPONENT of slot -1 -> g_wrestlers - 1");
    check(g_cur_partner == nullptr, "A_CUR_PARTNER 0 -> null");
    check(g_ai_self == &g_wrestlers[3], "A_AI_SELF -> g_wrestlers[3]");
    check(g_ai_cur_block == &g_ai_blocks[1], "A_AI_BLOCK -> g_ai_blocks[1]");
    check(g_wrestlers[1].roster_id == mem_s16(A_WRESTLERS + 1172 + 2), "Wrestler.roster_id byte-swapped on import");
    check(g_match_type == mem_u32(A_MATCH_TYPE), "g_match_type imported");
    check(g_cur_buttons == mem_u16(A_CUR_BUTTONS), "g_cur_buttons imported");
    // Clobber the image where the host variables live, then export: it must come back.
    std::memset(g_ram + ram_off(A_WRESTLERS), 0xEE, 4 * 1172);
    std::memset(g_ram + ram_off(A_AI_BLOCKS), 0xEE, 4 * 108);
    std::memset(g_ram + ram_off(A_CUR_SLOT), 0xEE, 0x2C);
    mem_w32(A_AI_SELF, 0);
    mem_w32(A_AI_OPP, 0);
    mem_w32(A_AI_BLOCK, 0);
    mem_w32(A_MATCH_TYPE, 0);
    mem_w32(A_MATCH_RULES, 0);
    state_export();
    // The context block has padding bytes the port keeps no variable for (0x801588F5-F7): compare the rest.
    for (u32 a = 0x801588F5; a < 0x801588F8; a++)
        mem_w8(a, before[ram_off(a)]);
    for (u32 a = 0x8015891A; a < 0x8015891C; a++)
        mem_w8(a, before[ram_off(a)]);
    check(std::memcmp(ram.data(), before.data(), ram.size()) == 0, "state_export(state_import(image)) == image");
    // A change through a host variable reaches the image.
    g_wrestlers[0].roster_id = 0x1234;
    g_cur_wrestler = &g_wrestlers[1];
    state_export();
    check(mem_u16(A_WRESTLERS + 2) == 0x1234, "Wrestler.roster_id byte-swapped on export");
    check(mem_u32(A_CUR_WRESTLER) == A_WRESTLERS + 1172, "g_cur_wrestler exported as its N64 address");
}

void test_queues_and_dma(std::vector<u8> &ram) {
    std::memset(ram.data(), 0, ram.size());
    const u32 mq = 0x80300000, msgs = 0x80300040;
    osCreateMesgQueue(mq, msgs, 2);
    check(mem_u32(mq) == 0x80048860 && mem_u32(mq + 4) == 0x80048860, "osCreateMesgQueue: thread queues = __osThreadTail");
    check(mem_s32(mq + 16) == 2 && mem_u32(mq + 20) == msgs, "osCreateMesgQueue: count and buffer");
    check(osRecvMesg(mq, 0, 0) == -1, "osRecvMesg NOBLOCK on an empty queue: -1");
    check(osSendMesg(mq, 0x11, 0) == 0 && osSendMesg(mq, 0x22, 0) == 0, "osSendMesg twice into 2 slots");
    check(osSendMesg(mq, 0x33, 0) == -1, "osSendMesg NOBLOCK into a full queue: -1");
    const u32 slot = 0x80300080;
    check(osRecvMesg(mq, slot, 1) == 0 && mem_u32(slot) == 0x11, "osRecvMesg: first in, first out");
    check(osSendMesg(mq, 0x33, 0) == 0, "osSendMesg after a receive (wraps)");
    check(osRecvMesg(mq, slot, 1) == 0 && mem_u32(slot) == 0x22, "osRecvMesg: second");
    check(osRecvMesg(mq, slot, 1) == 0 && mem_u32(slot) == 0x33 && mem_s32(mq + 8) == 0, "osRecvMesg: wrapped third");

    // A cartridge read: the copy, the IO message's type and handle, the completion message.
    std::vector<u8> rom(0x1000);
    for (size_t i = 0; i < rom.size(); i++)
        rom[i] = (u8)(i * 7);
    g_replay_host.rom = rom.data();
    g_replay_host.rom_size = rom.size();
    mem_w32(0x800484D0, 1);  // __osPiDevMgr.active
    const u32 io = 0x80300100, dst = 0x80310000;
    mem_w32(io + 4, mq);
    mem_w32(io + 8, dst);
    mem_w32(io + 12, 0x123);
    mem_w32(io + 16, 98);
    check(osEPiStartDma(0x8005B000, io, 0) == 0, "osEPiStartDma accepted");
    check(std::memcmp(g_ram + ram_off(dst), rom.data() + 0x123, 98) == 0, "osEPiStartDma copied the ROM bytes");
    check(mem_u16(io) == 15 && mem_u32(io + 20) == 0x8005B000, "osEPiStartDma: hdr.type 15, piHandle");
    check(osRecvMesg(mq, slot, 1) == 0 && mem_u32(slot) == io, "osEPiStartDma: the IO message posted to retQueue");
    mem_w32(0x800484D0, 0);
    check(osEPiStartDma(0x8005B000, io, 0) == -1, "osEPiStartDma with no PI manager: -1");
    g_replay_host.rom = nullptr;

    check(virt_to_phys(0x80123456) == 0x00123456 && virt_to_phys(0xA0123456) == 0x00123456, "virt_to_phys KSEG0 / KSEG1");
    mem_w32(0x80320000, 0x01020304);
    mem_copy(0x80320000, 0x80320002, 4);
    check(mem_u32(0x80320000) == 0x01020102 && mem_u16(0x80320004) == 0x0304, "bcopy overlapping forward");
    mem_zero(0x80320000, 6);
    check(mem_u32(0x80320000) == 0 && mem_u16(0x80320004) == 0, "bzero");
}

void test_trace_io(const char *dir) {
    // A two-record trace of one region through the writer and back.
    std::string path = std::string(dir) + "/wm_harness_test.akt";
    std::string header = "{\"game\": \"wm2000\", \"regions\": [{\"name\": \"pads\", \"addr\": 2148094336, \"size\": 48}], "
                         "\"frame_size\": 48}";
    akt::Trace in;
    in.header = header;
    check(akt::parse_regions(header, in.regions) && in.regions.size() == 1 && in.regions[0].addr == 0x80095180 &&
              in.regions[0].size == 48, "parse_regions");
    check(akt::header_game(header) == "wm2000", "header_game");
    for (int k = 0; k < 2; k++) {
        std::vector<u8> rec(8 + 48);
        rec[0] = (u8)(100 + k);
        for (int i = 0; i < 48; i++)
            rec[8 + i] = (u8)(k * 48 + i);
        in.frames.push_back(rec);
    }
    akt::Writer w;
    check(w.open(path.c_str(), header, "step"), "Writer.open");
    w.copy(in, 0);
    std::vector<u8> ram(RAM_SIZE);
    std::memcpy(ram.data() + 0x95180, in.frames[1].data() + 8, 48);
    w.frame(in, 1, ram.data());
    w.close();
    akt::Trace out;
    check(akt::read_trace(path.c_str(), out), "read_trace of the written trace");
    check(out.frames.size() == 2 && out.tick(1) == 101 && out.image.empty(), "records, ticks, no image");
    check(out.frames.size() == 2 && out.frames[1] == in.frames[1], "a record written from the image reads back");
    check(out.header.find("\"replay\": \"step\"") != std::string::npos, "the replay mode in the header");
    std::remove(path.c_str());
}

void test_dispatch() {
    // Every entry of g_state_handlers has a ported handler (tools/trace/gen_wm_dispatch.py reports the others).
    for (s32 s = 0; s < 189; s++)
        check(state_handler(s) != nullptr, "state_handler returns a function");
}

}  // namespace

int main(int argc, char **argv) {
    std::vector<u8> ram(RAM_SIZE);
    g_ram = ram.data();
    test_state_roundtrip(ram);
    test_queues_and_dma(ram);
    test_trace_io(argc > 1 ? argv[1] : ".");
    test_dispatch();
    if (g_failures) {
        std::fprintf(stderr, "%d checks failed\n", g_failures);
        return 1;
    }
    std::printf("wm_harness_test: all checks pass\n");
    return 0;
}
