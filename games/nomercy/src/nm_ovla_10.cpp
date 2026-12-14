// ovl_a 0x800E45A0-0x800E58E0: the game-data save buffer (heap, 0x9F40 bytes) and its defaults, the flash save reset,
// and the Controller Pak driver: the 18 created wrestlers (roster words 0x0B01-0x0B12) as one 8960-byte note
// ("NO MERCY", company "78", game code NW4E). Static decomp from the asm, not yet run against a recording.
#include "nm_ovla_10.h"
#include "nm_ovla_08.h"
#include "nm_ovla_09.h"
#include "nm_libultra.h"
#include "nm_main_attires.h"
#include "nm_main_boot.h"
#include "nm_main_pads.h"
#include "nm_main_save.h"

namespace nm {

namespace {

enum : u32 {
    // Main segment.
    A_SAVE_HEAP = 0x800457B0,     // u32: the save buffer (heap_alloc 0x9F40); flash_save_open is given its first 29040
    A_CPAK_CH = 0x800457B4,       // u8: the Controller Pak channel initialised into A_PFS; 255 = none
    A_OPTIONS = 0x800A9468,       // u8[9]: option bytes (0x800A946A also gates instant replays; meaning of the rest unknown)
    A_BUTTONS = 0x800A8760,       // u8[4][9]: per-pad button configuration (wrestler_buttons_apply reads it)
    // ovl_a data / bss.
    A_SAVE = 0x800F6134,          // u32: copy of A_SAVE_HEAP (the save image's base; offsets below are into it)
    A_CPAK_MQ = 0x800F6138,       // u32: the SI queue held by cpak_lock (pads_lock's return); 0 when unlocked
    A_CPAK_DIR = 0x800F613C,      // u32: heap array of 80-byte directory entries (cpak_dir_read); 0 when freed
    A_DEF_KIND = 0x800F5E04,      // u8[14]: field-list index per default 12-byte record (rules_preset_pack)
    A_DEF_OPTIONS = 0x800F5E14,   // u8[7]: default option bytes 01 00 00 00 00 00 01
    A_GAME_NAME = 0x800F5E54,     // u8[16]: note name in the pak's charset, "NO MERCY"
    A_EXT_NAME = 0x800F5E64,      // u8[4]: note extension, all 0
    A_PAK_CHARS = 0x800F6140,     // u8[256]: pak charset -> ASCII (0x0F ' ', 0x10 '0'.., 0x1A 'A'.., 0x34 '!' .. 0x41 '@',
                                  //          '*' for the rest)
    A_NO_NAME = 0x801032D0,       // name returned for an entry past the count (reads as an empty string in the image)
    A_PFS = 0x80104B60,           // OSPfs (104 bytes) of the current Controller Pak
    A_RESULT = 0x80104BC8,        // s32: the last pak call's result (most functions here return it)
    A_FILE_NO = 0x80104BCC,       // s32: our note's file number (osPfsFindFile / osPfsAllocateFile)
    A_CPAK_BUF = 0x80104BD0,      // u32: the 8960-byte note image (save buffer + 30720)
    A_SAVE_TAIL = 0x80104BD4,     // u32: save buffer + 0x9B00 (the last 1088 bytes; not used here)
    A_FREE_BYTES = 0x80104BD8,    // s32: osPfsFreeBlocks
    A_FILES_USED = 0x80104BDC,    // s32: osPfsNumFiles files used (directory entries read)
    A_MAX_FILES = 0x80104BE0,     // s32: osPfsNumFiles max files
    A_PAK_SWAPPED = 0x80106658,   // u32: bit 0 set by cpak_open when the pak was new (PFS_ERR_NEW_PACK) and re-inited
    // Stand-ins for the original's stack buffers (the callees take N64 addresses); the host picks these.
    A_STACK_REC12 = 0x807FFA00,   // save_image_defaults sp+16: a 12-byte record
    A_STACK_PFS = 0x807FFA80,     // rumble_pak_check sp+16: an OSPfs (104 bytes)
    A_STACK_ATTIRE = 0x807FF600,  // cpak_image_build sp+16: a 78-byte attire
    A_STACK_BLOCK = 0x807FF700,   // cpak_image_build sp+96: a 216-byte wrestler block
};

// Save image layout (offsets from *A_SAVE; flash_save_open covers the first 29040 bytes).
enum : u32 {
    SV_ATTIRES = 0,       // wrestlers 1-83: 276 bytes each, 4 packed attires of 68 (+272 unused here)
    SV_BLOCKS = 23280,    // wrestlers 65-83: 220-byte packed blocks
    SV_OPTIONS = 27480,   // 3 bytes LSB-first, save_options_store's layout: bits 0-11 the option bytes 0x800A9468-946E,
                          // 12-15 0x800A946F, 16-17 0x800A9470 (both just cleared, so written 0 here)
    SV_BUTTONS = 27483,   // 4 x 3 bytes: each pad's 8 buttons as 3-bit fields (low byte first)
    SV_LIVE25 = 27495,    // 25 bytes copied to 0x800BD910 (save_bd910_load)
    SV_BYTE_A9350 = 27523,  // u8 -> 0x800A9350 (save_money_load)
    SV_WORD_90B94 = 27524,  // u32 -> 0x80090B94, the money counter (save_money_load)
    SV_FF_X4 = 27600,     // 24 x 4 bytes set to 255 (24 words <-> 0x801582C8 per nm_ovla_09)
    SV_ROSTER = 27720,    // 12 x 23 bytes: the roster groups (save_groups_pack)
    SV_ZERO196 = 27996,   // 196 bytes cleared (read through 0x800ECE78, save_area_6D5C_ptr)
    SV_RECS = 28200,      // 14 x 4 bytes: the custom rule-option presets, one per match style (rules_preset_pack)
    SV_ZERO249 = 28256,   // the Pay-Per-View card (249): cleared, its 15 card entries (28292 + 14 * i) and 28502 set
                          // to 255 = empty
    SV_ZERO136 = 28560,   // the saved tournament (136): cleared, then 28561 set to 255
    SV_ZERO266 = 28696,   // the seven title records (7 x 38): cleared
};

// Controller Pak note image (at *A_CPAK_BUF, 8960 bytes): the 18 created wrestlers.
enum : u32 {
    CP_SIZE = 8960,
    CP_WRESTLER = 276,    // per wrestler: 4 x 68-byte packed attires, +272 big-endian checksum of the 272
    CP_BLOCKS = 4968,     // 18 x 220: 216-byte packed block, +216 big-endian checksum of the 216
    CP_SUM = 8928,        // big-endian checksum of bytes 0-8927
};

constexpr u16 PAK_COMPANY = 14136;         // 0x3738 "78" (THQ's licensee code)
constexpr u32 PAK_GAME = 0x4E573445;       // "NW4E": No Mercy (USA) game code

inline u32 save_base() { return mem_u32(A_SAVE); }

}  // namespace

// N64 0x800E45A0: fills the save image (*0x800F6134) with a fresh game's data. Packs every wrestler 1-83's 4 current
// attires (attire_ptr, attire_pack) to +276 * (w - 1) + 68 * a, and wrestlers 65-83's blocks (wrestler_blocks_ptr,
// block216_copy_from) to +23280 + 220 * i. Resets the option bytes 0x800A9468-0x800A946E from 0x800F5E14 (and clears
// 0x800A946F / 0x800A9470), packing them into +27480 (bits 0-2 b0, 3 b1, 4 b2, 5 b3, 6 b4, 7-9 b5, 10-11 b6). Resets
// each pad's button configuration (0x800A8760 + 9 * pad, buttons_default_set) and packs its first 8 bytes as 3-bit
// fields into +27483 + 3 * pad. Clears +27495 (25) and copies it out to 0x800BD910, clears +27523 and the money
// counter +27524 (-> 0x80090B94), packs the roster groups (built from the names file) into +27720, seeds the 14
// custom rule-option presets (+28200, one per match style) from built-in presets 0-13 (rules_preset_get, packed by
// rules_preset_pack with kind 0x800F5E04[i]), clears the seven title records (+28696, 266), the Pay-Per-View card
// (+28256, 249; its 15 card entries at +28292 + 14 * i and +28502 set to 255 = empty) and the saved tournament
// (+28560, 136; +28561 = 255), fills +27600-27695 with 255 and clears +27996 (196). The extra
// rules_preset_get(1, sp+16) after the preset loop is dead: its record is never read.
void save_image_defaults() {
    u32 att = save_base();  // s3, read once
    for (s32 w = 1; w < 84; w++) {
        u32 p = att;
        for (s32 a = 0; a < 4; a++) {
            attire_pack(p, attire_ptr(w, a));
            p += 68;
        }
        att += 276;
    }
    for (s32 i = 0; i < 19; i++) {
        u32 blk = wrestler_blocks_ptr(i + 65);
        block216_copy_from(save_base() + SV_BLOCKS + 220u * (u32)i, blk);
    }
    for (u32 i = 0; i < 7; i++)
        mem_w8(A_OPTIONS + i, mem_u8(A_DEF_OPTIONS + i));

    // 0x800E466C: pack the options.
    u32 s = save_base();
    mem_w8(A_OPTIONS + 7, 0);  // 0x800A946F
    mem_w8(A_OPTIONS + 8, 0);  // 0x800A9470
    u32 v = (mem_u8(A_OPTIONS + 0) & 7u) | (mem_u8(A_OPTIONS + 1) & 1u) << 3 | (mem_u8(A_OPTIONS + 2) & 1u) << 4 |
            (mem_u8(A_OPTIONS + 3) & 1u) << 5 | (mem_u8(A_OPTIONS + 4) & 1u) << 6 | (mem_u8(A_OPTIONS + 5) & 7u) << 7 |
            (mem_u8(A_OPTIONS + 6) & 3u) << 10;
    mem_w8(s + SV_OPTIONS + 2, 0);
    mem_w8(s + SV_OPTIONS, (u8)v);
    mem_w8(s + SV_OPTIONS + 1, (u8)(v >> 8));

    // 0x800E4724: button configurations.
    for (u32 pad = 0; pad < 4; pad++) {
        u32 rec = A_BUTTONS + 9 * pad;
        buttons_default_set(rec);
        u32 dst = save_base() + SV_BUTTONS + 3 * pad;
        u32 bits = 0;
        for (u32 k = 0; k < 8; k++)
            bits |= (mem_u8(rec + k) & 7u) << (3 * k);
        mem_w8(dst, (u8)bits);
        mem_w8(dst + 1, (u8)(bits >> 8));
        mem_w8(dst + 2, (u8)(bits >> 16));
    }

    mem_zero(save_base() + SV_LIVE25, 25);
    save_bd910_load();
    mem_w8(save_base() + SV_BYTE_A9350, 0);
    mem_w32(save_base() + SV_WORD_90B94, 0);
    names_file_load();
    roster_groups_build();
    save_groups_pack();
    names_file_free();

    // 0x800E4870: the 14 default records, each packed by its field list.
    for (u32 i = 0; i < 14; i++) {
        rules_preset_get((s32)i, A_STACK_REC12);
        rules_preset_pack(save_base() + SV_RECS + 4 * i, A_STACK_REC12, mem_u8(A_DEF_KIND + i));
    }
    rules_preset_get(1, A_STACK_REC12);

    mem_zero(save_base() + SV_ZERO266, 266);
    mem_zero(save_base() + SV_ZERO249, 249);
    mem_w8(save_base() + 28502, 255);
    for (u32 i = 0; i < 15; i++)
        mem_w8(save_base() + 28292 + 14 * i, 255);
    mem_zero(save_base() + SV_ZERO136, 136);
    mem_w8(save_base() + 28561, 255);
    for (u32 i = 0; i < 24; i++) {
        u32 p = save_base() + SV_FF_X4 + 4 * i;
        for (s32 j = 3; j >= 0; j--)
            mem_w8(p + (u32)j, 255);
    }
    mem_zero(save_base() + SV_ZERO196, 196);
}

// N64 0x800E49B0: wipes the flash and writes a fresh save: flash_format, flash_save_open on the save buffer
// (29040 bytes, also copied to 0x800F6134), the built-in attires reloaded (attires_load_all), save_image_defaults,
// flash_save_write.
void save_flash_reformat() {
    flash_format();
    u32 buf = mem_u32(A_SAVE_HEAP);
    mem_w32(A_SAVE, buf);
    flash_save_open(buf, 29040);
    attires_load_all();
    save_image_defaults();
    flash_save_write();
}

// N64 0x800E49FC: boot-time save set-up. Clears our note number and the pak channel (255), allocates the 0x9F40-byte
// save buffer (0x800457B0 / 0x800F6134; the pak image at +30720 in 0x80104BD0, +0x9B00 in 0x80104BD4), loads the
// built-in attires, frees any pak directory, opens and loads the flash save, copies save +27495 to 0x800BD910 and
// +27523 / +27524 to 0x800A9350 / 0x80090B94. A load result of -1 (nothing readable) reformats the flash
// (save_flash_reformat); 1 (the flash was freshly formatted) builds the defaults in memory only.
void save_init() {
    mem_w32(A_FILE_NO, 0);
    mem_w8(A_CPAK_CH, 255);
    u32 buf = heap_alloc(0x9F40);
    mem_w32(A_CPAK_BUF, buf + 30720);
    mem_w32(A_SAVE_HEAP, buf);
    mem_w32(A_SAVE, buf);
    mem_w32(A_SAVE_TAIL, buf + 0x9B00);
    attires_load_all();
    cpak_dir_free();
    flash_save_open(mem_u32(A_SAVE), 29040);
    s32 r = flash_save_load();
    save_bd910_load();
    save_money_load();
    if (r == -1)
        save_flash_reformat();
    else if (r == 1)
        save_image_defaults();
}

// N64 0x800E4AC0: frees the save buffer (0x800457B0, cleared) and the pak directory. Same code as 0x800E5398.
void save_buffer_free() {
    heap_free(mem_u32(A_SAVE_HEAP));
    mem_w32(A_SAVE_HEAP, 0);
    cpak_dir_free();
}

// N64 0x800E4AF0: the save checksum: the sum over i < len of (byte[i] << (i & 15)) + i.
u32 save_checksum(u32 p, s32 len) {
    u32 sum = 0;
    for (s32 i = 0; i < len; i++)
        sum += ((u32)mem_u8(p + (u32)i) << ((u32)i & 15)) + (u32)i;
    return sum;
}

// N64 0x800E4B30: stores save_checksum(p, len) big-endian at dst.
void save_checksum_store(u32 dst, u32 p, s32 len) {
    u32 v = save_checksum(p, len);
    mem_w8(dst, (u8)(v >> 24));
    mem_w8(dst + 1, (u8)(v >> 16));
    mem_w8(dst + 2, (u8)(v >> 8));
    mem_w8(dst + 3, (u8)v);
}

// N64 0x800E4B78: a big-endian u32 read byte by byte (unaligned).
u32 be32_read(u32 p) {
    return (((u32)mem_u8(p) << 24) + ((u32)mem_u8(p + 1) << 16) + ((u32)mem_u8(p + 2) << 8)) | mem_u8(p + 3);
}

// N64 0x800E4BA4: takes the SI queue for pak calls (pads_lock), kept in 0x800F6138.
void cpak_lock() { mem_w32(A_CPAK_MQ, pads_lock()); }

// N64 0x800E4BC8: gives the SI queue back (pads_unlock) and clears 0x800F6138.
void cpak_unlock() {
    pads_unlock();
    mem_w32(A_CPAK_MQ, 0);
}

// N64 0x800E4BEC: empty (called after several pak operations; perhaps a stripped debug hook).
void cpak_nop() {}

// N64 0x800E4BF4: converts n pak-charset bytes at src to ASCII at dst through 0x800F6140 and returns the end of dst.
// '#', '$', '%' (35-37) and '@' (64) are written twice, presumably so the game's text printer shows them literally.
u32 cpak_name_decode(u32 src, u32 dst, s32 n) {
    for (s32 i = 0; i < n; i++) {
        u8 c = mem_u8(A_PAK_CHARS + mem_u8(src));
        mem_w8(dst, c);
        if (c >= 35 && (c < 38 || c == 64)) {
            mem_w8(dst + 1, c);
            dst++;
        }
        src++;
        dst++;
    }
    return dst;
}

// N64 0x800E4C60: empty; nothing in this group calls it.
void ovla_nop_800E4C60() {}

// N64 0x800E4C68: reads the 8 x 32-byte blocks at pak addresses 0-7 (the label / ID area) of channel 0 into a
// 256-byte heap buffer (cache invalidated first) and frees it again; nothing is kept. Only cpak_label_scramble_test
// calls it; looks like debug code.
void cpak_label_read() {
    u32 buf = heap_alloc(256);
    func_80034310(buf, 256);  // osInvalDCache
    u32 p = buf;
    for (s32 i = 0; i < 8; i++) {
        func_8003BF40(mem_u32(A_CPAK_MQ), 0, (u16)i, p);
        p += 32;
    }
    heap_free(buf);
}

// N64 0x800E4CE8: reads channel 0's pak addresses 0-7 (256 bytes), adds 1 to every byte and writes them back (force
// 1). This corrupts the pak's label / ID area; a guess: a debug routine for testing the repair path.
void cpak_label_scramble() {
    u32 buf = heap_alloc(256);
    func_80034310(buf, 256);  // osInvalDCache
    u32 p = buf;
    for (s32 i = 0; i < 8; i++) {
        func_8003BF40(mem_u32(A_CPAK_MQ), 0, (u16)i, p);
        p += 32;
    }
    for (u32 q = buf; (s32)q < (s32)(buf + 256); q++)
        mem_w8(q, (u8)(mem_u8(q) + 1));
    func_80034440(buf, 256);  // osWritebackDCache
    p = buf;
    for (s32 i = 0; i < 8; i++) {
        func_8003C130(mem_u32(A_CPAK_MQ), 0, (u16)i, p, 1);
        p += 32;
    }
    heap_free(buf);
}

// N64 0x800E4DD8: under the SI lock: cpak_label_read, cpak_label_scramble, cpak_nop, cpak_label_read.
void cpak_label_scramble_test() {
    cpak_lock();
    cpak_label_read();
    cpak_label_scramble();
    cpak_nop();
    cpak_label_read();
    cpak_unlock();
}

// N64 0x800E4E1C: makes `channel` the current Controller Pak: 0 at once if it already is (0x800457B4); else
// cpak_init_pak (result in 0x80104BC8) and, when that is 0, records the channel. Returns 0 or the error.
s32 cpak_select(s32 channel) {
    if ((s32)mem_u8(A_CPAK_CH) == channel)
        return 0;
    s32 r = cpak_init_pak(channel);
    mem_w32(A_RESULT, (u32)r);
    if (r != 0)
        return r;
    mem_w8(A_CPAK_CH, (u8)channel);
    return 0;
}

// N64 0x800E4E6C: selects the pak and finds our note (osPfsFindFile: company "78", NW4E, "NO MERCY", file number into
// 0x80104BCC). On PFS_ERR_NEW_PACK (2: the pak was swapped) it forgets the channel, sets 0x80106658 bit 0,
// re-inits the pak and, if that works, records the channel and searches again. Returns the last result (0x80104BC8;
// 5, PFS_ERR_INVALID, when the note is not there).
s32 cpak_open(s32 channel) {
    mem_w32(A_PAK_SWAPPED, 0);
    s32 r = cpak_select(channel);
    mem_w32(A_RESULT, (u32)r);
    if (r == 0) {
        r = func_8003A850(A_PFS, PAK_COMPANY, PAK_GAME, A_GAME_NAME, A_EXT_NAME, A_FILE_NO);  // osPfsFindFile
        mem_w32(A_RESULT, (u32)r);
        if (r == 2) {
            mem_w8(A_CPAK_CH, 255);
            mem_w32(A_PAK_SWAPPED, mem_u32(A_PAK_SWAPPED) | 1);
            r = cpak_init_pak(channel);
            mem_w32(A_RESULT, (u32)r);
            if (r == 0) {
                mem_w8(A_CPAK_CH, (u8)channel);
                r = func_8003A850(A_PFS, PAK_COMPANY, PAK_GAME, A_GAME_NAME, A_EXT_NAME, A_FILE_NO);
                mem_w32(A_RESULT, (u32)r);
            }
        }
    }
    return mem_s32(A_RESULT);
}

// N64 0x800E4F80: reads the pak's directory for the pak screen. Under the SI lock: cpak_open; any result but 0 or 5
// (our note missing) sets the file count 0x80104BDC to 0 and stops. Else the free space (osPfsFreeBlocks, bytes, into
// 0x80104BD8), the note counts (0x8003AE00, likely osPfsNumFiles: max files into 0x80104BE0, used into 0x80104BDC),
// and, allocating the entry array (80 x used bytes, 0x800F613C) only if there is none yet, one entry per used note:
// for each file number below max files whose osPfsFileState succeeds, the OSPfsState at +0 (size +0, game code +4,
// company +8, ext +10, name +14) and its name decoded to ASCII at +32 (48 bytes cleared; the extension's first
// character appended when not 0), until `used` entries are filled. Returns 0x80104BC8 (osPfsNumFiles' result).
// The array is not regrown when a later read finds more notes.
s32 cpak_dir_read(s32 channel) {
    cpak_lock();
    s32 r = cpak_open(channel);
    mem_w32(A_RESULT, (u32)r);
    if (r != 0 && r != 5) {
        mem_w32(A_FILES_USED, 0);
    } else {
        r = func_8003ACF0(A_PFS, A_FREE_BYTES);  // osPfsFreeBlocks
        mem_w32(A_RESULT, (u32)r);
        r = func_8003AE00(A_PFS, A_MAX_FILES, (s32)A_FILES_USED);  // osPfsNumFiles(pfs, &max, &used)
        mem_w32(A_RESULT, (u32)r);
        if (mem_u32(A_CPAK_DIR) == 0)
            mem_w32(A_CPAK_DIR, heap_alloc(80u * mem_u32(A_FILES_USED)));
        u32 ent = mem_u32(A_CPAK_DIR);  // s1 (s3 = ent + 10 moves with it)
        s32 found = 0;
        for (s32 f = 0; f < mem_s32(A_MAX_FILES); f++) {
            if (func_8003A6B0(A_PFS, f, ent) != 0)  // osPfsFileState
                continue;
            mem_zero(ent + 32, 48);
            u32 end = cpak_name_decode(ent + 14, ent + 32, 16);
            if (mem_u8(ent + 10) != 0)
                cpak_name_decode(ent + 10, end, 1);
            found++;
            if (!(found < mem_s32(A_FILES_USED)))
                break;
            ent += 80;
        }
    }
    cpak_unlock();
    return mem_s32(A_RESULT);
}

// N64 0x800E511C: frees the directory entry array (0x800F613C) if allocated.
void cpak_dir_free() {
    u32 p = mem_u32(A_CPAK_DIR);
    if (p != 0) {
        heap_free(p);
        mem_w32(A_CPAK_DIR, 0);
    }
}

// N64 0x800E514C: directory entry i's decoded name (+32), or 0x801032D0 when i is not below the used count.
u32 cpak_entry_name(s32 i) {
    if (i < mem_s32(A_FILES_USED))
        return mem_u32(A_CPAK_DIR) + 80u * (u32)i + 32;
    return A_NO_NAME;
}

// N64 0x800E518C: directory entry i's note size in bytes (OSPfsState +0), 0 past the used count.
u32 cpak_entry_size(s32 i) {
    if (i < mem_s32(A_FILES_USED))
        return mem_u32(mem_u32(A_CPAK_DIR) + 80u * (u32)i);
    return 0;
}

// N64 0x800E51C8: notes used on the pak (0x80104BDC).
s32 cpak_files_used() { return mem_s32(A_FILES_USED); }

// N64 0x800E51D4: the pak's maximum note count (0x80104BE0).
s32 cpak_max_files() { return mem_s32(A_MAX_FILES); }

// N64 0x800E51E0: free bytes on the pak (0x80104BD8).
s32 cpak_free_bytes() { return mem_s32(A_FREE_BYTES); }

// N64 0x800E51EC: deletes the note a directory entry describes (osPfsDeleteFile with its company +8, game code +4,
// name +14, extension +10). Result in 0x80104BC8 and returned.
s32 cpak_entry_delete(u32 entry) {
    s32 r = func_8003A050(A_PFS, mem_u16(entry + 8), mem_u32(entry + 4), entry + 14, entry + 10);
    mem_w32(A_RESULT, (u32)r);
    return r;
}

// N64 0x800E522C: deletes directory entry i (the pak screen's delete). Takes the SI lock first; an i outside
// 0..used-1 returns -1 with the lock still held (the original does not unlock on that path).
s32 cpak_file_delete(s32 i) {
    cpak_lock();
    if (i < 0)
        return -1;
    if (!(i < mem_s32(A_FILES_USED)))
        return -1;
    s32 r = cpak_entry_delete(mem_u32(A_CPAK_DIR) + 80u * (u32)i);
    mem_w32(A_RESULT, (u32)r);
    cpak_unlock();
    return mem_s32(A_RESULT);
}

// N64 0x800E52A0: under the SI lock, the one-argument pak call 0x8003B1D0 on the current pak (likely osPfsChecker,
// the repair; a guess), then forgets the channel (255) so the next access re-inits. Returns its result.
s32 cpak_repair() {
    cpak_lock();
    mem_w32(A_RESULT, (u32)func_8003B1D0(A_PFS));
    cpak_nop();
    mem_w8(A_CPAK_CH, 255);
    cpak_unlock();
    return mem_s32(A_RESULT);
}

// N64 0x800E52EC: tries the accessory as a Rumble Pak (osMotorInit into a stack OSPfs): 64 when that works, else its
// error. Never 0.
s32 rumble_pak_check(s32 channel) {
    s32 r = func_800399D4(mem_u32(A_CPAK_MQ), A_STACK_PFS, channel);  // osMotorInit
    if (r == 0)
        return 64;
    return r;
}

// N64 0x800E5324: osPfsInitPak on the channel into 0x80104B60. On PFS_ERR_DEVICE (11: not a Controller Pak) the
// result becomes rumble_pak_check's (64 for a Rumble Pak) and the channel is forgotten (255). Returns 0x80104BC8.
s32 cpak_init_pak(s32 channel) {
    s32 r = func_8003AF00(mem_u32(A_CPAK_MQ), A_PFS, channel);  // osPfsInitPak
    mem_w32(A_RESULT, (u32)r);
    if (r == 11) {
        s32 m = rumble_pak_check(channel);
        if (m != 0) {
            mem_w32(A_RESULT, (u32)m);
            mem_w8(A_CPAK_CH, 255);
        }
    }
    return mem_s32(A_RESULT);
}

// N64 0x800E5398: the same code as save_buffer_free (0x800E4AC0).
void save_buffer_free_2() {
    heap_free(mem_u32(A_SAVE_HEAP));
    mem_w32(A_SAVE_HEAP, 0);
    cpak_dir_free();
}

// N64 0x800E53C8: as cpak_init_pak under the SI lock, but without forgetting the channel on a non-Controller-Pak:
// 0, a pak error, or 64 for a Rumble Pak. (osPfsInitPak still overwrites 0x80104B60.)
s32 cpak_probe(s32 channel) {
    cpak_lock();
    s32 r = func_8003AF00(mem_u32(A_CPAK_MQ), A_PFS, channel);  // osPfsInitPak
    mem_w32(A_RESULT, (u32)r);
    if (r == 11) {
        s32 m = rumble_pak_check(channel);
        if (m != 0)
            mem_w32(A_RESULT, (u32)m);
    }
    cpak_unlock();
    return mem_s32(A_RESULT);
}

// N64 0x800E543C: cpak_open under the SI lock.
s32 cpak_open_locked(s32 channel) {
    cpak_lock();
    mem_w32(A_RESULT, (u32)cpak_open(channel));
    cpak_unlock();
    return mem_s32(A_RESULT);
}

// N64 0x800E547C: writes the 8960-byte image (0x80104BD0, cache written back) to our note (osPfsReadWriteFile,
// PFS_WRITE, offset 0). Result in 0x80104BC8 and returned.
s32 cpak_file_write() {
    func_80034440(mem_u32(A_CPAK_BUF), CP_SIZE);  // osWritebackDCache
    s32 r = func_8003A270(A_PFS, mem_s32(A_FILE_NO), 1, 0, CP_SIZE, mem_u32(A_CPAK_BUF));
    mem_w32(A_RESULT, (u32)r);
    return r;
}

// N64 0x800E54D8: creates our 8960-byte note (osPfsAllocateFile: "78", NW4E, "NO MERCY"; the file number into
// 0x80104BCC; an existing note is reused by libultra). Result in 0x80104BC8 and returned. Its caller passes a
// channel in a0, which it ignores.
s32 cpak_file_create(s32 unused) {
    (void)unused;
    s32 r = func_80039C20(A_PFS, PAK_COMPANY, PAK_GAME, A_GAME_NAME, A_EXT_NAME, CP_SIZE, A_FILE_NO);
    mem_w32(A_RESULT, (u32)r);
    return r;
}

// N64 0x800E5534: builds the note image at 0x80104BD0 from the created wrestlers' data files: cleared, then for
// each of the 18 roster words 0x0B01 + i its 4 attires (attire_load, packed by attire_pack to +276 * i + 68 * a)
// with their checksum at +276 * i + 272, and its block (wrestler_blocks_load, block216_copy_from to +4968 + 220 * i)
// with its checksum at +216; last the checksum of bytes 0-8927 at +8928.
void cpak_image_build() {
    mem_zero(mem_u32(A_CPAK_BUF), CP_SIZE);
    attire_files_load();
    u32 woff = 0;          // s3
    u32 boff = CP_BLOCKS;  // s4
    for (s32 i = 0; i < 18; i++) {
        u32 aoff = 0;  // s1
        for (s32 a = 0; a < 4; a++) {
            attire_load(i + 2817, a, A_STACK_ATTIRE);
            attire_pack(mem_u32(A_CPAK_BUF) + woff + aoff, A_STACK_ATTIRE);
            aoff += 68;
        }
        wrestler_blocks_load(i + 2817, A_STACK_BLOCK);
        block216_copy_from(mem_u32(A_CPAK_BUF) + boff, A_STACK_BLOCK);
        u32 w = mem_u32(A_CPAK_BUF) + woff;
        save_checksum_store(w + 272, w, 272);
        u32 b = mem_u32(A_CPAK_BUF) + boff;
        save_checksum_store(b + 216, b, 216);
        woff += CP_WRESTLER;
        boff += 220;
    }
    u32 base = mem_u32(A_CPAK_BUF);
    save_checksum_store(base + CP_SUM, base, CP_SUM);
    attire_files_free();
}

// N64 0x800E5660: saves the created wrestlers to the pak: cpak_image_build, then under the SI lock cpak_select of
// channel 0 (always 0, whatever the argument), cpak_file_create, cpak_file_write, each only if the last returned 0.
// Returns the last result (0x80104BC8). The argument only reaches cpak_file_create, which ignores it.
s32 cpak_save(s32 unused) {
    cpak_image_build();
    cpak_lock();
    s32 r = cpak_select(0);
    mem_w32(A_RESULT, (u32)r);
    if (r == 0) {
        r = cpak_file_create(unused);
        mem_w32(A_RESULT, (u32)r);
        if (r == 0) {
            r = cpak_file_write();
            mem_w32(A_RESULT, (u32)r);
        }
    }
    cpak_unlock();
    cpak_nop();
    return mem_s32(A_RESULT);
}

// N64 0x800E56DC: reads our note into the 8960-byte image (cache invalidated; osPfsReadWriteFile, PFS_READ,
// offset 0). Result in 0x80104BC8 and returned.
s32 cpak_file_read() {
    func_80034310(mem_u32(A_CPAK_BUF), CP_SIZE);  // osInvalDCache
    s32 r = func_8003A270(A_PFS, mem_s32(A_FILE_NO), 0, 0, CP_SIZE, mem_u32(A_CPAK_BUF));
    mem_w32(A_RESULT, (u32)r);
    cpak_nop();
    return mem_s32(A_RESULT);
}

// N64 0x800E5744: loads the created wrestlers from the pak. Under the SI lock: cpak_open, cpak_file_read; when the
// whole-image checksum (+8928) matches, each wrestler i whose attire checksum (+276 * i + 272) and block checksum
// (+4968 + 220 * i + 216) both match is unpacked into created wrestler 84 + i: its 4 attires (attire_unpack into
// attire_ptr(84 + i, a)) and its block (block216_copy into wrestler_blocks_ptr(84 + i)); a wrestler that fails is
// left as it was. A bad image checksum returns 0 (the read's result) having loaded nothing. Returns 0x80104BC8.
s32 cpak_load(s32 channel) {
    u32 wrec = mem_u32(A_CPAK_BUF);  // s5, read before the lock
    cpak_lock();
    s32 r = cpak_open(channel);
    mem_w32(A_RESULT, (u32)r);
    u32 brec = wrec + CP_BLOCKS;     // s6
    if (r == 0) {
        r = cpak_file_read();
        mem_w32(A_RESULT, (u32)r);
        if (r == 0) {
            u32 sum = save_checksum(mem_u32(A_CPAK_BUF), CP_SUM);
            if (be32_read(mem_u32(A_CPAK_BUF) + CP_SUM) == sum) {
                u32 boff = CP_BLOCKS;  // fp
                u32 woff = 0;          // s7
                for (s32 i = 0; i < 18; i++) {
                    u32 s = save_checksum(wrec, 272);
                    bool ok = be32_read(wrec + 272) == s;
                    if (ok) {
                        s = save_checksum(brec, 216);
                        ok = be32_read(brec + 216) == s;
                    }
                    if (ok) {
                        u32 aoff = 0;
                        for (s32 a = 0; a < 4; a++) {
                            u32 att = attire_ptr(i + 84, a);
                            attire_unpack(mem_u32(A_CPAK_BUF) + woff + aoff, att);
                            aoff += 68;
                        }
                        u32 blk = wrestler_blocks_ptr(i + 84);
                        block216_copy(mem_u32(A_CPAK_BUF) + boff, blk);
                    }
                    boff += 220;
                    woff += CP_WRESTLER;
                    wrec += CP_WRESTLER;
                    brec += 220;
                }
            }
        }
    }
    cpak_unlock();
    return mem_s32(A_RESULT);
}

}  // namespace nm
