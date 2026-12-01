// nm_fncall: calls single decompiled functions on RAM snapshots from an emulator trace, for
// tools/decomp/fn_compare.py, which runs the original machine code on the same snapshots.
//
//     nm_fncall TRACE.akt OUT.bin [--rom ROM.z64]   (commands on stdin)
//
// Each stdin line is `K ADDR A0 A1 ...` (hex): the RDRAM image of record K (the trace's image with
// record K's regions over it) is imported (state_import), the port's function for N64 address ADDR is
// called with the arguments as raw N64 words (a wrestler or context pointer as its N64 address, an
// f32 as its bits), and the state is exported again. stdout gets one line per command:
//     OK <return value, hex>        and OUT.bin gets every region's bytes (the trace's frame layout)
//     UNPORTED <where>: <what>      the call reached code the port does not have
//     NOFUNC                        no entry for ADDR (static, or a parameter kind not supported)
// A line `+ ADDR A0 ...` calls on from the state the last OK call left (no import): fn_compare.py's entered
// sequences (a state set, then its frames). After anything but OK it answers NOSTATE until the next K line.
// `+ 1 ADDR VALUE [SIZE]` writes a word (SIZE 2 or 1: a half or a byte) into that state (exported, written,
// imported again).
// The table of functions is generated at build time (tools/decomp/fncall_table.py; see CMakeLists.txt).
#include <csetjmp>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../nomercy/nm_funcs.h"
#include "../nomercy/nm_host.h"

using namespace nm;

namespace {

struct FnEntry {
    u32 addr;
    const char *name;
    u32 (*call)(const u32 *a);
};

Wrestler *fc_wrestler(u32 a) {
    u32 i = (a - 0x80159990u) / 856u;
    if (a < 0x80159990u || i >= 4 || (a - 0x80159990u) % 856u) {
        std::fprintf(stderr, "not a wrestler record: 0x%08X\n", a);
        std::exit(3);
    }
    return &g_wrestlers[i];
}

WrestlerCtx *fc_ctx(u32 a) {
    if (a != 0x80159080u) {
        std::fprintf(stderr, "not the context: 0x%08X\n", a);
        std::exit(3);
    }
    return &g_wrestler_ctx;
}

f32 fc_f32(u32 bits) {
    f32 x;
    std::memcpy(&x, &bits, 4);
    return x;
}

u32 fc_bits(f32 x) {
    u32 b;
    std::memcpy(&b, &x, 4);
    return b;
}

}  // namespace

#include "nm_fncall_table.inc"

namespace {

struct Region {
    u32 addr = 0, size = 0, off = 0;
};

u32 rd32(const u8 *p) { return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24; }

// The regions from the JSON header (tools/trace/trace.py): only addr and size are needed.
std::vector<Region> parse_regions(const std::string &h) {
    std::vector<Region> out;
    size_t p = h.find("\"regions\""), end = h.find(']', p);
    u32 off = 0;
    while (p != std::string::npos) {
        size_t a = h.find('{', p);
        if (a == std::string::npos || a > end)
            break;
        size_t b = h.find('}', a);
        std::string obj = h.substr(a, b - a);
        auto num = [&](const char *key) {
            size_t k = obj.find(std::string("\"") + key + "\"");
            return k == std::string::npos ? 0u : (u32)std::strtoul(obj.c_str() + obj.find(':', k) + 1, nullptr, 10);
        };
        Region r;
        r.addr = num("addr");
        r.size = num("size");
        r.off = off;
        off += r.size;
        out.push_back(r);
        p = b;
    }
    return out;
}

std::vector<u8> g_rom;
std::jmp_buf g_jmp;
std::string g_unported;

void rom_read(u32 rom_addr, u8 *dst, u32 n) {
    if ((size_t)rom_addr + n > g_rom.size()) {
        std::fprintf(stderr, "ROM read past the end: 0x%X + %u\n", rom_addr, n);
        std::exit(2);
    }
    std::memcpy(dst, g_rom.data() + rom_addr, n);
}

void on_unported(const char *func, const char *what) {
    g_unported = std::string(func) + ": " + what;
    std::longjmp(g_jmp, 1);
}

const FnEntry *find(u32 addr) {
    for (const FnEntry &e : kFunctions)
        if (e.addr == addr)
            return &e;
    return nullptr;
}

}  // namespace

int main(int argc, char **argv) {
    const char *in = nullptr, *out = nullptr, *rom = nullptr;
    for (int i = 1; i < argc; i++) {
        if (!std::strcmp(argv[i], "--rom") && i + 1 < argc)
            rom = argv[++i];
        else if (!std::strcmp(argv[i], "--list")) {
            for (const FnEntry &e : kFunctions)
                std::printf("%08X %s\n", e.addr, e.name);
            return 0;
        } else if (!in)
            in = argv[i];
        else if (!out)
            out = argv[i];
    }
    if (!in || !out) {
        std::fprintf(stderr, "usage: nm_fncall TRACE.akt OUT.bin [--rom ROM.z64] < commands\n");
        return 1;
    }
    if (rom) {
        FILE *f = std::fopen(rom, "rb");
        if (!f)
            return 1;
        u8 buf[1 << 16];
        size_t n;
        while ((n = std::fread(buf, 1, sizeof buf, f)) > 0)
            g_rom.insert(g_rom.end(), buf, buf + n);
        std::fclose(f);
        g_host.rom_read = rom_read;
    }
    FILE *f = std::fopen(in, "rb");
    if (!f)
        return 1;
    std::vector<u8> d;
    {
        u8 buf[1 << 16];
        size_t n;
        while ((n = std::fread(buf, 1, sizeof buf, f)) > 0)
            d.insert(d.end(), buf, buf + n);
        std::fclose(f);
    }
    if (d.size() < 16 || std::memcmp(d.data(), "AKITRC1\0", 8) != 0)
        return 1;
    u32 hl = rd32(&d[8]);
    std::vector<Region> regions = parse_regions(std::string((const char *)&d[12], hl));
    size_t p = 12 + hl;
    u32 il = rd32(&d[p]);
    if (il != RAM_SIZE) {
        std::fprintf(stderr, "%s: no RAM image\n", in);
        return 1;
    }
    const u8 *image = &d[p + 4];
    p += 4 + il;
    u32 frame_size = 0;
    for (const Region &r : regions)
        frame_size += r.size;
    std::vector<const u8 *> frames;
    for (; p + 8 + frame_size <= d.size(); p += 8 + frame_size)
        frames.push_back(&d[p + 8]);

    static std::vector<u8> ram(RAM_SIZE);
    g_ram = ram.data();
    set_unported_hook(on_unported);
    FILE *o = std::fopen(out, "wb");
    if (!o)
        return 1;
    char line[512];
    volatile bool have_state = false;  // the host state of the last OK call, for a `+` line (volatile: setjmp)
    while (std::fgets(line, sizeof line, stdin)) {
        char *s = line;
        bool cont = *s == '+';
        unsigned long k = cont ? 0 : std::strtoul(s, &s, 16);
        if (cont)
            s++;
        u32 addr = (u32)std::strtoul(s, &s, 16);
        u32 args[16] = {};
        for (int i = 0; i < 16; i++) {
            char *e;
            args[i] = (u32)std::strtoul(s, &e, 16);
            if (e == s)
                break;
            s = e;
        }
        if (addr == 1 && cont && have_state) {
            // `+ 1 ADDR VALUE [SIZE]`: writes the word (or SIZE 2 / 1 bytes) into the state (fn_compare.py's entered sequences set up what
            // the move leading into a state would have, such as a leapfrog's runner slot)
            state_export();
            if (args[2] == 2)
                mem_w16(args[0], (u16)args[1]);
            else if (args[2] == 1)
                mem_w8(args[0], (u8)args[1]);
            else
                mem_w32(args[0], args[1]);
            state_import();
            for (const Region &r : regions)
                std::fwrite(g_ram + ram_off(r.addr), 1, r.size, o);
            std::fflush(o);
            std::printf("OK 00000000\n");
            std::fflush(stdout);
            continue;
        }
        const FnEntry *fn = find(addr);
        if (!fn || k >= frames.size() || (cont && !have_state)) {
            std::printf(cont && fn ? "NOSTATE\n" : "NOFUNC\n");
            std::fflush(stdout);
            continue;
        }
        if (!cont) {
            std::memcpy(g_ram, image, RAM_SIZE);
            for (const Region &r : regions)
                std::memcpy(g_ram + ram_off(r.addr), frames[k] + r.off, r.size);
            state_import();
            ai_globals_import();  // the CPU's self / opponent / block, kept in host variables by the port
        }
        have_state = false;
        u32 ret = 0;
        if (setjmp(g_jmp)) {
            std::printf("UNPORTED %s\n", g_unported.c_str());
            std::fflush(stdout);
            continue;
        }
        ret = fn->call(args);
        state_export();
        for (const Region &r : regions)
            std::fwrite(g_ram + ram_off(r.addr), 1, r.size, o);
        std::fflush(o);
        have_state = true;
        std::printf("OK %08X\n", ret);
        std::fflush(stdout);
    }
    std::fclose(o);
    return 0;
}
