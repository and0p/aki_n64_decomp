// akt_trace.h: the trace files of tools/trace/trace.py (`AKITRC1`), for the replay tools of every game. Header-only and
// game-agnostic: no decompilation's types. wm_replay uses it; nm_replay still has its own copy of the same reader
// (src/tools/nm_replay.cpp) and can move to this one.
//
//     magic  "AKITRC1\0"
//     u32    header length (little-endian), then the header as JSON (game, regions [{name, addr, size}], ...)
//     u32    image length, then the image: the 8 MB of RDRAM (N64 byte order) at record 0, or nothing
//     frames each: u32 tick, u32 emulator frame, then every region's bytes in header order
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace akt {

struct Region {
    std::string name;
    uint32_t addr = 0, size = 0, off = 0;  // off: within a record's region bytes
};

struct Trace {
    std::string header;  // the JSON text
    std::vector<Region> regions;
    std::vector<uint8_t> image;
    uint32_t frame_size = 0;                  // the regions' bytes in one record
    std::vector<std::vector<uint8_t>> frames;  // each: u32 tick, u32 emu frame, region bytes

    const Region *region(const char *name) const {
        for (const Region &r : regions)
            if (r.name == name)
                return &r;
        return nullptr;
    }
    uint32_t tick(size_t k) const { return rd32(frames[k].data()); }
    // Region r's bytes in record k.
    const uint8_t *bytes(size_t k, const Region &r) const { return frames[k].data() + 8 + r.off; }

    static uint32_t rd32(const uint8_t *p) {
        return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
    }
};

// The value of `key` in a flat JSON object's text (a number or a string; "" when absent).
inline std::string json_field(const std::string &obj, const char *key) {
    size_t k = obj.find(std::string("\"") + key + "\"");
    if (k == std::string::npos)
        return "";
    k = obj.find(':', k);
    if (k == std::string::npos)
        return "";
    k++;
    while (k < obj.size() && obj[k] == ' ')
        k++;
    if (k < obj.size() && obj[k] == '"') {
        size_t e = obj.find('"', k + 1);
        return obj.substr(k + 1, e - k - 1);
    }
    size_t e = k;
    while (e < obj.size() && obj[e] != ',' && obj[e] != '}')
        e++;
    return obj.substr(k, e - k);
}

// The header's region list (only it and "game" are needed by a replay).
inline bool parse_regions(const std::string &h, std::vector<Region> &out) {
    size_t p = h.find("\"regions\"");
    if (p == std::string::npos)
        return false;
    size_t end = h.find(']', p);
    uint32_t off = 0;
    while (true) {
        size_t a = h.find('{', p);
        if (a == std::string::npos || a > end)
            break;
        size_t b = h.find('}', a);
        std::string obj = h.substr(a, b - a + 1);
        Region r;
        r.name = json_field(obj, "name");
        r.addr = (uint32_t)std::strtoul(json_field(obj, "addr").c_str(), nullptr, 10);
        r.size = (uint32_t)std::strtoul(json_field(obj, "size").c_str(), nullptr, 10);
        r.off = off;
        off += r.size;
        out.push_back(r);
        p = b;
    }
    return !out.empty();
}

// The game named in the header ("nomercy", "wm2000", ...), "" when it names none.
inline std::string header_game(const std::string &h) { return json_field(h.substr(0, h.find("\"regions\"")), "game"); }

inline bool read_file(const char *path, std::vector<uint8_t> &out) {
    FILE *f = std::fopen(path, "rb");
    if (!f)
        return false;
    uint8_t buf[1 << 16];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0)
        out.insert(out.end(), buf, buf + n);
    std::fclose(f);
    return true;
}

inline bool read_trace(const char *path, Trace &t) {
    std::vector<uint8_t> d;
    if (!read_file(path, d) || d.size() < 16 || std::memcmp(d.data(), "AKITRC1\0", 8) != 0)
        return false;
    uint32_t hl = Trace::rd32(&d[8]);
    if (12 + (size_t)hl + 4 > d.size())
        return false;
    t.header.assign((const char *)&d[12], hl);
    size_t p = 12 + hl;
    uint32_t il = Trace::rd32(&d[p]);
    if (p + 4 + (size_t)il > d.size())
        return false;
    t.image.assign(d.begin() + p + 4, d.begin() + p + 4 + il);
    p += 4 + il;
    if (!parse_regions(t.header, t.regions))
        return false;
    for (const Region &r : t.regions)
        t.frame_size += r.size;
    while (p + 8 + t.frame_size <= d.size()) {
        t.frames.emplace_back(d.begin() + p, d.begin() + p + 8 + t.frame_size);
        p += 8 + t.frame_size;
    }
    return true;
}

// The output trace of a replay: the input's header with "replay": mode added, and no image.
struct Writer {
    FILE *f = nullptr;

    bool open(const char *path, const std::string &in_header, const char *mode) {
        std::string h = in_header;
        size_t brace = h.rfind('}');
        h = h.substr(0, brace) + ", \"replay\": \"" + mode + "\"}";
        f = std::fopen(path, "wb");
        if (!f)
            return false;
        uint32_t hl = (uint32_t)h.size(), zero = 0;
        uint8_t le[4] = {(uint8_t)hl, (uint8_t)(hl >> 8), (uint8_t)(hl >> 16), (uint8_t)(hl >> 24)};
        std::fwrite("AKITRC1\0", 1, 8, f);
        std::fwrite(le, 1, 4, f);
        std::fwrite(h.data(), 1, h.size(), f);
        std::fwrite(&zero, 4, 1, f);
        return true;
    }
    // A record copied as recorded.
    void copy(const Trace &t, size_t k) { std::fwrite(t.frames[k].data(), 1, t.frames[k].size(), f); }
    // Record k's tick and emulator frame, then the regions read from the RDRAM image `ram`.
    void frame(const Trace &t, size_t k, const uint8_t *ram) {
        std::fwrite(t.frames[k].data(), 1, 8, f);
        for (const Region &r : t.regions)
            std::fwrite(ram + (r.addr & 0x7FFFFF), 1, r.size, f);
    }
    void close() {
        if (f)
            std::fclose(f);
        f = nullptr;
    }
};

}  // namespace akt
