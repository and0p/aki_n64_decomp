// Main segment 0x800044D8-0x80005818: the flash save manager (the game data kept as 120-byte chunks in 128-byte flash
// pages, written log-style with a header page), the Transfer Pak (Game Boy cartridge) read / write wrappers, int_abs
// and pads_init. Static decomp from the disassembly and IDA drafts, not yet run against a recording; nothing calls it.
#include "nm_main_save.h"
#include "nm_libultra.h"
#include "nm_main_gfx_audio.h"
#include "nm_main_pads.h"

namespace nm {

namespace {

// Flash save state. A flash page is 128 bytes: +0 s16 link (the page this one follows; 0x2000 on the first chunk
// of a full save), +2 s16 chunk index (0x4000 on a header page), +4 u32 checksum (set by save_page_write), +8 the
// 120-byte payload. 1022 pages are used (0-1021); a sector is 128 pages.
enum : u32 {
    A_SAVE_DATA = 0x80062C20,      // u32: the caller's save buffer (N64 address); 0 when closed
    A_SAVE_SIZE = 0x80062C24,      // u32: its size in bytes
    A_HDR = 0x80062CA8,            // 128-byte header page image
    A_HDR_LINK = 0x80062CA8,       // s16 +0: the last chunk page written (head of the chain)
    A_HDR_KIND = 0x80062CAA,       // s16 +2: 0x4000 marks a header page
    A_HDR_SERIAL = 0x80062CB0,     // u32[2] +8: 64-bit save serial (hi, lo); 0:1 right after flash_format
    A_HDR_SERIAL_LO = 0x80062CB4,
    A_HDR_TAG1 = 0x80062CB8,       // u8[8] +16: "WWF2 AKI" (copied from 0x80043630)
    A_HDR_MAGIC = 0x80062CC0,      // u32 +24: 0x00080721
    A_HDR_FIRST = 0x80062CC4,      // s16 +28: the page of chunk 0 of the last full save
    A_HDR_PAGE = 0x80062CC6,       // s16 +30: the page this header was written to
    A_HDR_TAG2 = 0x80062CC8,       // u8[8] +32: "NO MERCY" (copied from 0x80043638)
    A_HDR_CHUNKS = 0x80062CD0,     // s16 +40: chunk count ((size + 119) / 120); 0 after flash_format
    A_RD = 0x80062DA8,             // 128-byte page read buffer (save_page_read)
    A_RD_PAYLOAD = 0x80062DB0,     // its payload
    A_WR = 0x80062EA8,             // 128-byte page write buffer (save_page_write)
    A_WR_LINK = 0x80062EA8,        // s16 +0
    A_WR_CHUNK = 0x80062EAA,       // s16 +2
    A_WR_PAYLOAD = 0x80062EB0,     // +8: 120 bytes
    A_FLASH_MQ = 0x80062FC8,       // OSMesgQueue for flash DMA
    A_FLASH_MQ_MSGS = 0x80062FC0,  // its one message slot
    A_HDR_SECTOR_REF = 0x80062FE4, // s16: the page the sector distance is measured from (the header's page?)
    A_CHUNK_MAP = 0x80062FF0,      // s16[320]: chunk index -> its newest page (-1 none), rebuilt by save_index_build
    A_TAG1_SRC = 0x80043630,       // "WWF2 AKI"
    A_TAG2_SRC = 0x80043638,       // "NO MERCY"
    A_FLASH_FIRST_OPEN = 0x80043640,  // u8: 1 in the image; cleared once osFlashInit has run
};

// Transfer Pak state.
enum : u32 {
    A_GB_MQ = 0x8004365C,          // u32: the SI queue held while the pak is open (pads_lock), 0 when closed
    A_GB_PFS = 0x80063270,         // OSPfs for the Transfer Pak
    A_GB_ID = 0x800632D8,          // Game Boy cartridge header (OSGbpakId, from ROM 0x100)
    A_GB_ID_TITLE = 0x8006330C,    // A_GB_ID + 0x34: the title (ROM 0x134)
    A_GB_ID_COMPANY = 0x8006331C,  // A_GB_ID + 0x44: u16 licensee code (ROM 0x144)
    A_GB_TITLE_REF = 0x80043650,   // "NOMERCY W64" (11 bytes compared)
    A_GB_ERR = 0x80063328,         // s32: the last osGbpak* return
    A_GB_STATUS = 0x8006332C,      // u8: the status byte osGbpak* fill
    A_GB_MBC_BUF = 0x80063330,     // u8[32]: the block written to the cartridge's MBC registers
    A_GB_MBC_BUF_LAST = 0x8006334F,  // its last byte (the value the MBC latches)
};

// Controller state.
enum : u32 {
    A_CONT_PADS = 0x80063388,      // OSContStatus[4] (4 bytes each) that osContInit fills; g_pads[i] word +0 points at entry i
    A_CONT_PFS = 0x80063398,       // OSPfs[4] (104 bytes each) for the Rumble Paks
    A_SI_MQ = 0x80063368,          // the SI event queue
    A_SI_MQ_MSGS = 0x80063380,     // its one message slot
    A_CONT_BITS = 0x80063538,      // u8: osContInit's bit pattern (controllers present)
    A_SI_BUSY = 0x8006353A,        // u8: set while a function holds the SI queue (pads_lock)
    A_RUMBLE_BITS = 0x8006353B,    // u8: bit n set when channel n has a Rumble Pak (rumble_probe)
    A_RUMBLE_3C = 0x8006353C,      // s8[4]: per-channel rumble state (cleared here)
    A_RUMBLE_40 = 0x80063540,      // u8[4]: per-channel rumble state (cleared here)
    A_RUMBLE_44 = 0x80063544,      // u8[4]: per-channel rumble state (cleared here)
    // pads_init's own stack frame: an OSMesgQueue at sp+16 and its message at sp+40. It has no fixed N64
    // address; the host supplies one when it implements osCreateMesgQueue / osContInit.
    A_PADS_INIT_STACK_MQ = 0,
    A_PADS_INIT_STACK_MSG = 0,
};

constexpr s32 PAGE_COUNT = 1022;
constexpr s32 CHUNK_BYTES = 120;

inline u32 chunk_addr(s16 chunk) { return mem_u32(A_SAVE_DATA) + (u32)((s32)chunk * CHUNK_BYTES); }

}  // namespace

// N64 0x800044D8: erases the flash sector holding `page`, up to four tries until osFlashSectorErase returns 0.
// Returns the last osFlashSectorErase result (0 on success).
s32 flash_sector_erase_retry(s16 page) {
    s32 r;
    s16 tries = 0;
    do {
        r = osFlashSectorErase((u32)(s32)page);
        if (r == 0) break;
        tries++;
    } while (tries < 4);
    return r;
}

// N64 0x80004534: writes the header image A_HDR to the next free page. Loop: take the next free page
// (save_page_next; -1 = none, return -1). A page that starts a sector (page & 0x7F == 0) is only used when that
// sector is fewer than 4 sectors past sector_ref's (save_sector_distance) and erases cleanly; otherwise return -1. The
// page goes in A_HDR_PAGE, the header is copied to the write buffer and written (save_page_write); a failed write
// tries the next page. Returns 0 (written) or -1.
s16 flash_write_header(s16 sector_ref) {
    s32 result = -1;  // s2
    for (;;) {
        s16 page = save_page_next();
        if (page == -1) break;
        if ((page & 0x7F) == 0) {
            if (save_sector_distance(sector_ref, page) >= 4) break;
            if (flash_sector_erase_retry(page) == -1) break;
        }
        mem_w16(A_HDR_PAGE, (u16)page);
        mem_copy(A_HDR, A_WR, 128);
        result = save_page_write(page);
        if (result != -1) break;
    }
    return (s16)result;
}

// N64 0x8000461C: writes save chunk `chunk` (120 bytes of the save buffer at chunk * 120) to the next free page,
// linked to prev_page. Builds the write buffer (payload, link = prev_page, chunk index), then the same page loop as
// flash_write_header: a sector-start page needs the sector to be under 4 sectors past sector_ref's and to erase.
// Returns the page written, or -1.
s16 flash_write_chunk(s16 chunk, s16 prev_page, s16 sector_ref) {
    mem_copy(chunk_addr(chunk), A_WR_PAYLOAD, CHUNK_BYTES);
    mem_w16(A_WR_LINK, (u16)prev_page);
    mem_w16(A_WR_CHUNK, (u16)chunk);
    s16 page;
    for (;;) {
        page = save_page_next();
        if (page == -1) break;
        if ((page & 0x7F) == 0) {
            if (save_sector_distance(sector_ref, page) >= 4) { page = -1; break; }
            if (flash_sector_erase_retry(page) == -1) { page = -1; break; }
        }
        if (save_page_write(page) != -1) break;
    }
    return page;
}

// N64 0x80004714: full save. Chunk count = (size + 119) / 120 into A_HDR_CHUNKS. Chunk 0 is written linked to
// 0x2000 (the chain's end marker) and its page kept in A_HDR_FIRST; each further chunk links to the previous one's
// page. The header then gets link = the last chunk's page, kind 0x4000, and is written (flash_write_header).
// Returns flash_write_header's result, or -1 if any chunk write failed.
s16 flash_save_full(s16 sector_ref) {
    u32 count = (mem_u32(A_SAVE_SIZE) + 119) / 120;  // multu 0x88888889, >> 38
    mem_w16(A_HDR_CHUNKS, (u16)count);
    s16 page = flash_write_chunk(0, 0x2000, sector_ref);
    mem_w16(A_HDR_FIRST, (u16)page);
    if (page == -1) return -1;
    if (1 < (s16)count) {
        s16 i = 1;
        do {
            page = flash_write_chunk(i, page, sector_ref);
            if (page == -1) return -1;
            i++;
        } while (i < (s16)count);
    }
    if (page == -1) return -1;
    mem_w16(A_HDR_LINK, (u16)page);
    mem_w16(A_HDR_KIND, 0x4000);
    return flash_write_header(sector_ref);
}

// N64 0x80004858: incremental chunk write. If the chunk map has a page for `chunk`, that page is read
// (save_page_read, result ignored) and its payload compared with the chunk's bytes (min(size - chunk * 120, 120),
// signed); when equal nothing is written and the existing page is returned. Otherwise the chunk is written to a new
// page linked to prev_page (the same loop as flash_write_chunk, measured from A_HDR_SECTOR_REF read each pass).
// Returns the page holding the chunk, or -1.
s16 flash_write_chunk_changed(s16 chunk, s16 prev_page) {
    s32 result = -1;  // s3
    u32 src = mem_u32(A_SAVE_DATA) + (u32)((s32)chunk * CHUNK_BYTES);  // s2
    s16 old_page = mem_s16(A_CHUNK_MAP + (u32)((s32)chunk * 2));     // s1
    s32 page = old_page;
    if (old_page != -1) {
        s32 len = (s32)(mem_u32(A_SAVE_SIZE) - (u32)((s32)chunk * CHUNK_BYTES));
        if (!(len < 121)) len = 120;
        save_page_read(old_page);
        if (func_80036600(A_RD_PAYLOAD, src, len) == 0) {
            src = 0;
            result = 0;
        }
    }
    if (src != 0) {
        mem_copy(src, A_WR_PAYLOAD, CHUNK_BYTES);
        mem_w16(A_WR_LINK, (u16)prev_page);
        mem_w16(A_WR_CHUNK, (u16)chunk);
        if (result != -1) return (s16)page;  // cannot happen: result is still -1 here
        for (;;) {
            page = save_page_next();
            if ((s16)page == -1) break;
            if ((page & 0x7F) == 0) {
                if (save_sector_distance(mem_s16(A_HDR_SECTOR_REF), (s16)page) >= 4) { page = -1; break; }
                if (flash_sector_erase_retry((s16)page) == -1) { page = -1; break; }
            }
            result = save_page_write((s16)page);
            if (result != -1) break;
        }
    }
    if (result == -1) page = -1;
    return (s16)page;
}

// N64 0x800049E8: incremental save. Chunk count into A_HDR_CHUNKS as in flash_save_full. Each chunk goes through
// flash_write_chunk_changed, chained from the current head (A_HDR_LINK); a result that differs from the chunk map's
// page counts as a change and becomes the new head. Stops on -1. No changes: returns 0 without writing a header.
// Otherwise (and no failure) the header gets link = the new head, kind 0x4000, and is written. Returns 0 / -1.
s16 flash_save_changed() {
    s16 head = mem_s16(A_HDR_LINK);  // s1
    u32 count = (mem_u32(A_SAVE_SIZE) + 119) / 120;
    s32 changed = 0;  // s3
    mem_w16(A_HDR_CHUNKS, (u16)count);
    s16 page = flash_write_chunk_changed(0, head);
    if (page != mem_s16(A_CHUNK_MAP)) {
        head = page;
        changed = 1;
    }
    if (page == -1) return -1;
    if (1 < (s16)count) {
        s16 i = 1;
        do {
            page = flash_write_chunk_changed(i, head);
            if (page != mem_s16(A_CHUNK_MAP + (u32)((s32)i * 2))) {
                head = page;
                changed++;
            }
            if (page == -1) break;
            i++;
        } while (i < (s16)count);
    }
    if ((s16)changed <= 0) return 0;
    if (page == -1) return -1;
    s16 ref = mem_s16(A_HDR_SECTOR_REF);
    mem_w16(A_HDR_LINK, (u16)head);
    mem_w16(A_HDR_KIND, 0x4000);
    return flash_write_header(ref);
}

// N64 0x80004B7C: reads flash page `page` (save_page_read) and, if it read, copies min(len, 120) payload bytes to
// chunk `chunk` of the save buffer (nothing when that is <= 0). Returns save_page_read's result (0 / -1).
s16 flash_read_chunk(s16 page, s16 chunk, s16 len) {
    s32 r = save_page_read(page);
    if (r != -1) {
        s16 n = len;
        if (!(len < 121)) n = 120;
        if (n > 0) mem_copy(A_RD_PAYLOAD, chunk_addr(chunk), (u32)(s32)n);
    }
    return (s16)r;
}

// N64 0x80004C28: opens the flash save for a buffer. First call: osFlashInit and the flash DMA queue
// (A_FLASH_MQ, one message). Stores data / size, then finds the newest header (save_root_find); none: formats the
// flash (flash_format), returning -1 if that fails. Then rebuilds the chunk map (save_index_build). Returns 0 (header
// found) or 1 (freshly formatted), or -1.
s32 flash_save_open(u32 data, u32 size) {
    if (mem_u8(A_FLASH_FIRST_OPEN) != 0) {
        osFlashInit();
        osCreateMesgQueue(A_FLASH_MQ, A_FLASH_MQ_MSGS, 1);
        mem_w8(A_FLASH_FIRST_OPEN, 0);
    }
    mem_w32(A_SAVE_DATA, data);
    mem_w32(A_SAVE_SIZE, size);
    s32 r = save_root_find();
    if (r == -1) {
        r = flash_format();
        if (r == -1) return r;
    }
    save_index_build();
    return r;
}

// N64 0x80004CCC: forgets the save buffer (data and size to 0). Returns 0.
s32 flash_save_close() {
    mem_w32(A_SAVE_DATA, 0);
    mem_w32(A_SAVE_SIZE, 0);
    return 0;
}

// N64 0x80004CE4: erases the whole flash (osFlashAllErase; a nonzero result is returned as is) and writes a fresh
// header: serial 0:1, magic 0x00080721, the tags "WWF2 AKI" / "NO MERCY", 0 chunks, kind 0x4000, first-chunk and
// own page = the page tried. Tries pages 0, 1, ... 1021 until one writes (save_page_write == 0). Returns 1 when a
// header was written, else the last write result (-1).
s32 flash_format() {
    s32 r = osFlashAllErase();
    if (r != 0) return r;
    mem_w32(A_HDR_SERIAL, 0);
    mem_w32(A_HDR_SERIAL_LO, 1);
    mem_w32(A_HDR_MAGIC, 0x00080721);
    for (u32 i = 0; i < 8; i++) {
        mem_w8(A_HDR_TAG1 + i, mem_u8(A_TAG1_SRC + i));
        mem_w8(A_HDR_TAG2 + i, mem_u8(A_TAG2_SRC + i));
    }
    mem_w16(A_HDR_CHUNKS, 0);
    mem_w16(A_HDR_KIND, 0x4000);
    u32 page = 0;
    do {
        mem_w16(A_HDR_FIRST, (u16)page);
        mem_w16(A_HDR_PAGE, (u16)page);
        mem_copy(A_HDR, A_WR, 128);
        r = save_page_write((s16)page);
        if (r == 0) return 1;
        page++;
    } while (page < (u32)PAGE_COUNT);
    return r;
}

// N64 0x80004DD8: loads the save into the buffer. -1 if no buffer is open; 1 if the header is the fresh one from
// flash_format (serial 0:1, nothing to load). Otherwise reads every chunk from its mapped page, last chunk first
// (size % 120 bytes, 120 when that is 0; then 120 each), stopping at the first failed read. Returns 0 / -1 (also
// -1 when the header holds no chunks).
s32 flash_save_load() {
    s16 r = -1;  // a1
    if (mem_u32(A_SAVE_DATA) == 0) return r;
    if (mem_u32(A_HDR_SERIAL) == 0 && mem_u32(A_HDR_SERIAL_LO) == 1) return 1;
    u32 size = mem_u32(A_SAVE_SIZE);
    u32 len = size - size / 120 * 120;
    s16 left = (s16)mem_u16(A_HDR_CHUNKS);
    if ((u16)len == 0) len = 120;
    if (left <= 0) return r;
    s16 chunk;
    do {
        left--;
        chunk = left;
        r = flash_read_chunk(mem_s16(A_CHUNK_MAP + (u32)((s32)chunk * 2)), chunk, (s16)len);
        if (r == -1) return r;
        len = 120;
    } while (chunk > 0);
    return r;
}

// N64 0x80004EE8: saves the buffer. -1 if none is open. Bumps the 64-bit serial (A_HDR_SERIAL hi:lo), then a full
// save (flash_save_full, from A_HDR_SECTOR_REF) when the header holds no chunks yet, else an incremental one
// (flash_save_changed). On -1 it moves on a sector (save_cursor_next_sector) and retries a full save there, up to 4 times
// until one returns 0; still -1: re-reads the newest header (save_root_find). Always rebuilds the chunk map
// (save_index_build). Returns 0 / -1.
s32 flash_save_write() {
    s32 r = -1;  // s0
    if (mem_u32(A_SAVE_DATA) == 0) return r;
    u32 hi = mem_u32(A_HDR_SERIAL);
    u32 lo = mem_u32(A_HDR_SERIAL_LO) + 1;
    s16 chunks = mem_s16(A_HDR_CHUNKS);
    hi += (lo < 1) ? 1 : 0;
    mem_w32(A_HDR_SERIAL, hi);
    mem_w32(A_HDR_SERIAL_LO, lo);
    if (chunks == 0) {
        r = flash_save_full(mem_s16(A_HDR_SECTOR_REF));
    } else {
        r = flash_save_changed();
    }
    if (r == -1) {
        s16 tries = 0;
        do {
            r = flash_save_full(save_cursor_next_sector());
            if (r == 0) break;
            tries++;
        } while (tries < 4);
        if (r == -1) save_root_find();
    }
    save_index_build();
    return r;
}

// N64 0x80004FE0: 1 when the Game Boy cartridge header read into A_GB_ID has the title "NOMERCY W64" (11 bytes,
// 0x80043650) and licensee code "78" (0x3738, THQ), else 0.
s32 gbpak_cart_check() {
    s32 i = 0;
    do {
        if (mem_u8(A_GB_ID_TITLE + (u32)i) != mem_u8(A_GB_TITLE_REF + (u32)i)) break;
        i++;
    } while (i < 11);
    if (i != 11) return 0;
    return mem_u16(A_GB_ID_COMPANY) == 0x3738 ? 1 : 0;
}

// N64 0x80005034: opens the Transfer Pak on `channel`. Takes the SI queue (pads_lock) unless already held,
// then func_80038BD0: on failure releases the queue (pads_unlock) and returns 1. func_800391F0 into A_GB_ID: on
// failure returns 1 (queue still held). A cartridge that is not the expected one (gbpak_cart_check) returns 4;
// else func_80039430 decides 1 (failed) / 0. Each osGbpak result is kept in A_GB_ERR.
s32 gbpak_open(s32 channel) {
    s32 flags = 0;
    if (mem_u32(A_GB_MQ) == 0) mem_w32(A_GB_MQ, pads_lock());
    s32 r = func_80038BD0(mem_u32(A_GB_MQ), A_GB_PFS, channel);
    mem_w32(A_GB_ERR, (u32)r);
    if (r == 0) {
        r = func_800391F0(A_GB_PFS, A_GB_ID, A_GB_STATUS);
        mem_w32(A_GB_ERR, (u32)r);
        if (r != 0) return flags | 1;
        if (gbpak_cart_check() != 1) {
            flags = 4;
        } else {
            mem_w32(A_GB_ERR, (u32)func_80039430(A_GB_PFS, A_GB_STATUS));
        }
    } else {
        pads_unlock();
        mem_w32(A_GB_MQ, 0);
    }
    if (mem_u32(A_GB_ERR) != 0) flags |= 1;
    return flags;
}

// N64 0x8000512C: closes the Transfer Pak if open: func_80038EF0 off, releases the SI queue (pads_unlock).
void gbpak_close() {
    if (mem_u32(A_GB_MQ) != 0) {
        func_80038EF0(A_GB_PFS, 0);
        pads_unlock();
        mem_w32(A_GB_MQ, 0);
    }
}

// N64 0x8000516C: 1 when a Game Boy address range is usable: addr and len multiples of 32, addr >= 0 and
// addr + len <= 0xBFFF; else 0.
s32 gbpak_range_ok(s32 addr, s32 len) {
    if ((addr & 0x1F) != 0) return 0;
    if ((len & 0x1F) != 0) return 0;
    s32 neg = (s32)((u32)addr >> 31);
    s32 over = (0xBFFF < addr + len) ? 1 : 0;
    return (neg | over) ^ 1;
}

// N64 0x800051A8: sets up the cartridge's MBC for RAM access with two 32-byte writes whose last byte is the value:
// 0 to 0x4000 (RAM bank 0), then, if that worked, 0x0A to 0x0000 (RAM enable). Returns the last func_80039010
// result.
s32 gbpak_mbc_ram_enable() {
    mem_zero(A_GB_MBC_BUF, 32);
    mem_w8(A_GB_MBC_BUF_LAST, 0);
    s32 r = func_80039010(A_GB_PFS, 1, 0x4000, A_GB_MBC_BUF, 32);
    if (r != 0) return r;
    mem_zero(A_GB_MBC_BUF, 32);
    mem_w8(A_GB_MBC_BUF_LAST, 10);
    return func_80039010(A_GB_PFS, 1, 0, A_GB_MBC_BUF, 32);
}

// N64 0x80005248: reads len bytes from Game Boy address addr into buf through the Transfer Pak on `channel`.
// Result bits: 0x80 bad arguments (channel outside 0-3, buf 0, or the range fails gbpak_range_ok); else
// gbpak_open's (1 / 4); 8 when the MBC setup, the read or func_80038DD0 fails; 16 when the status byte's bit 0
// is clear (OS_GBPAK_POWER in libultra, if these are the osGbpak calls). The pak is closed after any open, then the
// function spins len iterations.
s32 gbpak_read(s32 channel, u32 buf, s32 addr, s32 len) {
    s32 flags = 0;
    if (!(channel >= 0 && buf != 0)) return flags | 0x80;
    if (!(channel < 4)) return flags | 0x80;
    if (gbpak_range_ok(addr, len) != 1) return flags | 0x80;
    flags = gbpak_open(channel);
    if (flags == 0) {
        s32 r = gbpak_mbc_ram_enable();
        mem_w32(A_GB_ERR, (u32)r);
        if (r != 0) {
            flags |= 8;
        } else {
            r = func_80039010(A_GB_PFS, 0, (u16)addr, buf, (u16)len);
            mem_w32(A_GB_ERR, (u32)r);
            if (r != 0) {
                flags |= 8;
            } else {
                r = func_80038DD0(A_GB_PFS, A_GB_STATUS);
                mem_w32(A_GB_ERR, (u32)r);
                if (r != 0) {
                    flags |= 8;
                } else if ((mem_u8(A_GB_STATUS) & 1) == 0) {
                    flags = 16;
                }
            }
        }
    }
    gbpak_close();
    if (len > 0) {
        // A bare delay loop (1 .. len); no side effects.
        for (volatile s32 i = 1; i < len; i = i + 1) {
        }
    }
    return flags;
}

// N64 0x80005390: writes len bytes from buf to Game Boy address addr through the Transfer Pak on `channel`. The
// same checks, steps and result bits as gbpak_read, with an func_80039010 write, and no delay loop.
s32 gbpak_write(s32 channel, u32 buf, s32 addr, s32 len) {
    s32 flags = 0;
    if (!(channel >= 0 && buf != 0)) return flags | 0x80;
    if (!(channel < 4)) return flags | 0x80;
    if (gbpak_range_ok(addr, len) != 1) return flags | 0x80;
    flags = gbpak_open(channel);
    if (flags == 0) {
        s32 r = gbpak_mbc_ram_enable();
        mem_w32(A_GB_ERR, (u32)r);
        if (r != 0) {
            flags |= 8;
        } else {
            r = func_80039010(A_GB_PFS, 1, (u16)addr, buf, (u16)len);
            mem_w32(A_GB_ERR, (u32)r);
            if (r != 0) {
                flags |= 8;
            } else {
                r = func_80038DD0(A_GB_PFS, A_GB_STATUS);
                mem_w32(A_GB_ERR, (u32)r);
                if (r != 0) {
                    flags |= 8;
                } else if ((mem_u8(A_GB_STATUS) & 1) == 0) {
                    flags = 16;
                }
            }
        }
    }
    gbpak_close();
    return flags;
}

// N64 0x800054C0: the last osGbpak* result (A_GB_ERR).
s32 gbpak_last_error() { return mem_s32(A_GB_ERR); }

// N64 0x800054CC: the last Transfer Pak status byte (A_GB_STATUS).
u8 gbpak_last_status() { return mem_u8(A_GB_STATUS); }

// N64 0x800056A4: absolute value of a 32-bit int (bltzl / negu; 0x80000000 stays as is).
s32 int_abs(s32 x) { return x < 0 ? (s32)(0u - (u32)x) : x; }

// N64 0x800056C0: controller start-up. Points each g_pads[i] word +0 at its OSContStatus (0x80063388 + 4i), runs
// osContInit with a stack queue bound to the SI event (OS_EVENT_SI = 5), func_80034A80(4), creates the SI queue
// A_SI_MQ (event message 0), clears the Rumble Pak bits, probes each channel's Rumble Pak (rumble_probe) and stops
// the motor where one is found (func_80039890(pfs, 0)), clears the three per-channel rumble bytes, starts the
// first controller read (func_80034590) and clears A_SI_BUSY. Returns osContInit's result.
s32 pads_init() {
    for (u32 i = 0; i < 4; i++) {
        u32 p = A_CONT_PADS + i * 4;
        // g_pads is a host mirror; the word is kept in N64 byte order like the RAM image.
        g_pads[i]._unk00[0] = (u8)(p >> 24);
        g_pads[i]._unk00[1] = (u8)(p >> 16);
        g_pads[i]._unk00[2] = (u8)(p >> 8);
        g_pads[i]._unk00[3] = (u8)p;
    }
    osCreateMesgQueue(A_PADS_INIT_STACK_MQ, A_PADS_INIT_STACK_MSG, 1);
    osSetEventMesg(5, A_PADS_INIT_STACK_MQ, 1);
    s32 r = osContInit(A_PADS_INIT_STACK_MQ, A_CONT_BITS, A_CONT_PADS);
    func_80034A80(4);
    osCreateMesgQueue(A_SI_MQ, A_SI_MQ_MSGS, 1);
    osSetEventMesg(5, A_SI_MQ, 0);
    mem_w8(A_RUMBLE_BITS, 0);
    for (u32 i = 0; i < 4; i++) {
        rumble_probe((s16)i);
        if (((mem_u8(A_RUMBLE_BITS) >> i) & 1) != 0) func_80039890(A_CONT_PFS + i * 104, 0);
        mem_w8(A_RUMBLE_44 + i, 0);
        mem_w8(A_RUMBLE_3C + i, 0);
        mem_w8(A_RUMBLE_40 + i, 0);
    }
    func_80034590(A_SI_MQ);
    mem_w8(A_SI_BUSY, 0);
    return r;
}

}  // namespace nm
