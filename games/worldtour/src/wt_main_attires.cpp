// wt_main_attires.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_attires.cpp; checked
// against the
// machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x80007AC0: loads a texture file and a palette file into heap buffers owned by obj: for a nonzero id, file_lookup
// gives the file's size (info +8), heap_alloc that much, store the buffer at obj +0 (texture) / +4 (palette), and
// file_read it there. file_lookup and file_read use separate 16-byte stack records (sp+64 / sp+48, and sp+32).
// No Mercy: tex_pair_load (0x8000F944). Here a buffer already at obj is not reused or freed, and the sizes have no
// minimum (No Mercy: at least 2056 / 32 bytes).
// Revenge: tex_pair_load (0x8000670C).
void tex_pal_load(u32 obj, s16 tex_file, s16 pal_file) {
    u32 io[4];  // sp+32: file_read's record, shared by both loads
    if (tex_file != 0) {
        u32 info[4];  // sp+64
        file_lookup(info, (u16)tex_file);
        u32 buf = heap_alloc(info[2]);
        mem_w32(obj + 0, buf);
        file_read(io, (u16)tex_file, buf);
    }
    if (pal_file != 0) {
        u32 info[4];  // sp+48
        file_lookup(info, (u16)pal_file);
        u32 buf = heap_alloc(info[2]);
        mem_w32(obj + 4, buf);
        file_read(io, (u16)pal_file, buf);
    }
}

// N64 0x8002910C: sets up the text system's buffers: the 128-record text pool, the 2176-byte static text buffer,
// and files 1 and 2 (loaded into heap buffers of their unpacked size).
// - Allocates the text pool (3072 bytes, 128 records of 24 bytes, u32 0x80062070) and the static buffer (2176
//   bytes, u32 0x80062078: the buffer text_release recognises as not heap-owned).
// - Files 1 and 2: file_lookup for the unpacked size (info word 2), heap_alloc that much (u32 0x8006207C /
//   0x80062080) and file_read into it (file_read's info goes to a second, discarded stack record).
// - Clears word 0 (the buffer pointer) of every pool record.
// - Clears words +128 and +132 of the first 8 136-byte records of the static buffer (only 1088 of its 2176 bytes).
// - Clears u32 0x80062074.
// Revenge: texts_init (0x8002AA28).
void texts_init() {
    mem_w32(0x80062070, heap_alloc(3072));  // u32: text pool (128 x 24-byte records)
    mem_w32(0x80062078, heap_alloc(2176));  // u32: static text buffer
    u32 size_info[4];  // sp+52: file_lookup's record (+8 = unpacked size)
    u32 load_info[4];  // sp+36: file_read's record, not read afterwards
    file_lookup(size_info, 1);
    u32 file1 = heap_alloc(size_info[2]);
    mem_w32(0x8006207C, file1);  // u32: file 1's buffer
    file_read(load_info, 1, file1);
    file_lookup(size_info, 2);
    u32 file2 = heap_alloc(size_info[2]);
    mem_w32(0x80062080, file2);  // u32: file 2's buffer
    file_read(load_info, 2, file2);
    for (s32 off = 0; off < 3072; off += 24)
        mem_w32(mem_u32(0x80062070) + (u32)off, 0);  // record free
    // ? The loop covers 8 records of 136 bytes (the asm unrolls it four times: 544-byte steps up to 1088), though
    // the buffer holds 16.
    for (s32 off = 0; off < 1088; off += 136) {
        mem_w32(mem_u32(0x80062078) + (u32)off + 128, 0);
        mem_w32(mem_u32(0x80062078) + (u32)off + 132, 0);
    }
    mem_w32(0x80062074, 0);  // u32 beside the pool pointer
}

// N64 0x8002924C: frees the text system: releases every pool record still in use (word 0 set) with text_release,
// then frees file 1's and file 2's buffers, the static text buffer and the pool itself.
void texts_free() {
    for (s32 off = 0; off != 3072; off += 24) {
        u32 pool = mem_u32(0x80062070);  // u32: text pool
        if (mem_u32(pool + (u32)off) != 0)
            text_release((u32)off + pool);
    }
    heap_free(mem_u32(0x8006207C));  // file 1's buffer
    heap_free(mem_u32(0x80062080));  // file 2's buffer
    heap_free(mem_u32(0x80062078));  // static text buffer
    heap_free(mem_u32(0x80062070));  // text pool
}

// N64 0x800292E0: finds the record whose u16 id (+2) is `id` in the six lists of the table at 0x800372C8
// (16-byte entries: +0 u32 list of record pointers, +4 u32 count). Returns (list << 8) + index, or -1.
// - A list with count 0 is skipped. The id is compared as a full word against the zero-extended u16.
s32 roster_group_find(s32 id) {
    for (s32 group = 0; group != 6; group++) {
        u32 entry = 0x800372C8 + 16u * (u32)group;  // table of 6 {list, count, ...}
        u32 count = mem_u32(entry + 4);
        if (count == 0)
            continue;
        u32 slot = mem_u32(entry + 0);
        for (u32 i = 0; i < count; i++, slot += 4) {
            if ((u32)id == (u32)mem_u16(mem_u32(slot) + 2))
                return (s32)(((u32)group << 8) + i);
        }
    }
    return -1;
}

// N64 0x800293AC: the record for `id`: the pointer found by roster_group_find (list = bits 8+, index = low byte), or
// the default record at 0x8003734C when the id is not found.
// Revenge: roster_wrestler_index (0x8002B5AC). Medium confidence.
u32 roster_record(s32 id) {
    s32 found = roster_group_find(id);
    if (found < 0)
        return 0x8003734C;  // default record
    u32 list = mem_u32(0x800372C8 + ((u32)(found >> 8) << 4));
    return mem_u32(list + (((u32)found & 0xFF) << 2));
}

// N64 0x80029544: the name text (+8 word) of the record for `roster` (roster_record). `costume` is stored to the
// caller's argument area and not used.
// Revenge: attire_get (0x8002AD04). Medium confidence.
u32 roster_name_text(s32 roster, u32 costume) {
    (void)costume;
    return mem_u32(roster_record(roster) + 8);
}

// N64 0x80029568: same code as roster_name_text: the +8 word of the record for `roster`; `extra` is not used.
// Revenge: attire_short_name (0x8002AD34). Medium confidence.
u32 roster_name_text_b(u32 roster, u32 extra) {
    (void)extra;
    return mem_u32(roster_record((s32)roster) + 8);
}
}  // namespace wt
