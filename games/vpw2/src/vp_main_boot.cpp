// vp_main_boot.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_boot.cpp; checked against the
// machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// N64 0x800005C4: adds client record `client` with queue `mq` to the scheduler (sched_client_add on the scheduler
// record 0x8004BE00).
// No Mercy: sched_add_client (0x80000590). No difference found (the scheduler record is at 0x8004BE00).
void sched_add_client(u32 client, u32 mq) {
    sched_client_add(0x8004BE00, client, mq);  // the scheduler (No Mercy's A_SCHED)
}

// N64 0x80000660: ROM -> RAM DMA of `len` bytes from cartridge offset `rom` to `dst`. Makes a one-message queue in
// its own stack frame (sp+16, buffer sp+40), invalidates the data cache over the destination, then moves pieces of
// at most 256 bytes through the OSIoMesg 0x8004BD70 (queue, priority 0, dram, dev, size), retrying osEPiStartDma on
// the PI handle stored at 0x8004BD68 until it is accepted, and waits for each completion message (into sp+44).
// No Mercy: rom_dma (0x8000062C). The piece size is the constant 256 (No Mercy reads it from 0x80057184), and the
// PI handle is read from the global 0x8004BD68 on every try (No Mercy calls osCartRomInit on every try).
void rom_dma(u32 rom, u32 dst, s32 len) {
    u32 sp = cur_frame_sp(80);
    u32 mq = sp + 16;
    osCreateMesgQueue(mq, sp + 40, 1);
    func_80030250(dst, len);  // osInvalDCache over the destination
    u32 dev = rom;
    u32 dram = dst;
    s32 rem = len;
    if (rem > 0) {
        do {
            s32 n = rem;
            if (rem >= 257)
                n = 256;
            mem_w32(0x8004BD70 + 4, mq);          // OSIoMesg 0x8004BD70: hdr.retQueue
            mem_w8(0x8004BD70 + 2, 0);            // hdr.pri
            mem_w32(0x8004BD70 + 12, dev);        // devAddr
            mem_w32(0x8004BD70 + 8, dram);        // dramAddr
            mem_w32(0x8004BD70 + 16, (u32)n);     // size
            s32 r;
            do {
                u32 handle = mem_u32(0x8004BD68);  // the cartridge PI handle (OSPiHandle *)
                r = osEPiStartDma(handle, 0x8004BD70, 0);  // OS_READ
            } while (r != 0);
            osRecvMesg(mq, sp + 44, 1);  // OS_MESG_BLOCK
            dev += (u32)n;
            rem -= n;
            dram += (u32)n;
        } while (rem > 0);
    }
}

// N64 0x80000A00: returns block `p` to the heap. Ignored unless p is nonzero, its header word +8 is 0 and +12 is
// 0xCAFE4ABE. Finds the free block it follows (K&R: from the rover 0x8003C890, stopping where blk lies between q and
// q->next, or at the list's wrap point when blk lies past either end), merges with the next free block if adjacent
// (that one gets units 0, next 0, (0, 0xBABEBACA)), then with the previous one if adjacent (blk gets units 0, next 0
// and 0xBABEBACA) or links in after it (blk gets 0xBABEFACE). The rover becomes the previous block; the count of
// blocks in use 0x800A404C goes down.
// No Mercy: heap_free (0x8000093C). No difference found (rover 0x8003C890, count 0x800A404C).
void heap_free(u32 p) {
    if (p == 0)
        return;
    if (mem_u32(p - 8) != 0)
        return;
    u32 blk = p - 16;
    if (mem_u32(p - 4) != 0xCAFE4ABE)  // the in-use magic
        return;
    u32 q = mem_u32(0x8003C890);  // the heap's rover (No Mercy's A_HEAP_ROVER)
    for (;;) {
        if (q < blk && blk < mem_u32(q))
            break;
        u32 next = mem_u32(q);
        if (q < next) {
            q = next;
            continue;
        }
        if (q < blk || blk < next)
            break;
        q = next;
    }
    u32 units = mem_u32(blk + 4);
    u32 next = mem_u32(q);
    if (blk + (units << 4) == next) {
        mem_w32(blk + 4, units + mem_u32(next + 4));
        mem_w32(mem_u32(q) + 4, 0);
        mem_w32(blk, mem_u32(mem_u32(q)));
        mem_w32(mem_u32(q), 0);
        u32 merged = mem_u32(q);
        mem_w32(merged + 8, 0);
        mem_w32(merged + 12, 0xBABEBACA);  // the merged-away magic
    } else {
        mem_w32(blk, next);
    }
    u32 magic;
    u32 q_units = mem_u32(q + 4);
    if (q + (q_units << 4) == blk) {
        mem_w32(q + 4, q_units + mem_u32(blk + 4));
        u32 blk_next = mem_u32(blk);
        mem_w32(blk + 4, 0);
        mem_w32(q, blk_next);
        magic = 0xBABEBACA;  // merged away
        mem_w32(blk, 0);
    } else {
        mem_w32(q, blk);
        magic = 0xBABEFACE;  // the free magic
    }
    mem_w32(blk + 8, 0);
    mem_w32(blk + 12, magic);
    s32 count = mem_s32(0x800A404C);  // blocks in use (No Mercy's A_HEAP_COUNT)
    mem_w32(0x8003C890, q);
    mem_w32(0x800A404C, (u32)(count - 1));
}

// N64 0x80000E98: links client record `client` (next +0, queue +4) at the head of sc's list (+608) with interrupts
// masked; after pre-NMI (u16 0x80052554 nonzero) it also sends the new client the pre-NMI message (sc+32) at once.
// No Mercy: sched_client_add (0x80000D38). No difference found (the pre-NMI flag is at 0x80052554).
void sched_client_add(u32 sc, u32 client, u32 mq) {
    u32 mask = osSetIntMask(1);
    mem_w32(client + 4, mq);
    u32 head = mem_u32(sc + 608);
    u16 prenmi = mem_u16(0x80052554);  // pre-NMI has happened (No Mercy's A_PRENMI); read before the stores, as the asm
    mem_w32(client + 0, head);
    mem_w32(sc + 608, client);
    if (prenmi != 0)
        osSendMesg(mq, sc + 32, 0);  // OS_MESG_NOBLOCK
    osSetIntMask(mask);
}

// N64 0x800014D0: graphics set-up, once (u8 0x8003C8B4 == 1, then 0): copies ROM 0x4BEA0-0x4BF40 (160 bytes) into a
// heap block (0x800B62EC); makes the graphics thread's queue 0x80055728 (16 messages) and registers it as a scheduler
// client (record 0x80055720); creates the graphics thread (id 3, entry gfx_thread_main 0x800033D4, argument 0,
// stack 0x80055720, priority 70) and two one-message queues (0x80055780, 0x800557A0), starts it; copies a VI mode by
// TV type (1: 0x80049870, 2: 0x800498C0, else 0x80049910) to 0x800559A0 and, with interrupts masked (0x80401), sets
// its width 480, xScale 768 and both fields' origin 960; sets it, special features 0x6A, blacks the screen. Then two
// 11320-byte task buffers (0x80052560), the 110400-byte display-record pool 0x800559F0 (cleared), fills two 60-word
// tables with doubled halves, and calls 0x80001B0C. Every call clears the display counts 0x80056360 / 62 / 64.
// - The flag 0x8003C8B4 must be 1 (not just nonzero).
// - Task buffers: each gets done queue 0x80055728 at +11280, done message = its own +11288 (at +11284), u16 2 at
//   +11288.
// - Tables 0x800557C0[60] = 7166 | 7166 << 16 and 0x800558B0[60] = 6632 | 6632 << 16: read by dl_frame_begin as one
//   table of 120 clear colours. With the camera record's horizon byte (+6) set, 4-line band i of the screen is filled
//   with word (+7) + i, so the first colour fills the top 60 - (+7) bands and the second the rest.
// No Mercy: gfx_thread_init (0x80001340). Besides addresses and sizes (ROM 0x4BEA0 not 0x57270, task buffers 11320
// not 12120 with the fields at +11280 / +11284 / +11288 not +12080 / +12084 / +12088, pool 0x1AF40 (600 records) not
// 0x286E0 (900)): the two 60-word table fills before the final call are new here, and the final call is 0x80001B0C
// (No Mercy's tints_reset 0x80001A04 by position).
void gfx_thread_init(s32 a0) {
    (void)a0;  // ? declared with an argument; the asm never reads a0
    u8 first = mem_u8(0x8003C8B4);  // graphics not set up yet (No Mercy's A_GFX_INIT)
    if (first == 1) {
        u32 len = 0x4BF40 - 0x4BEA0;
        mem_w8(0x8003C8B4, 0);
        u32 block = heap_alloc(len);
        mem_w32(0x800B62EC, block);  // the ROM data block (No Mercy's A_GFX_ROMDATA)
        rom_dma(0x4BEA0, block, (s32)len);
        osCreateMesgQueue(0x80055728, 0x80055740, 16);  // the graphics thread's queue (No Mercy's A_GFX_MQ)
        sched_add_client(0x80055720, 0x80055728);       // its scheduler client record (No Mercy's A_GFX_CLIENT)
        osCreateThread(0x80053570, 3, 0x800033D4 /* gfx_thread_main */, 0, 0x80055720, 70);  // thread record
        osCreateMesgQueue(0x80055780, 0x80055798, 1);
        osCreateMesgQueue(0x800557A0, 0x800557B8, 1);
        osStartThread(0x80053570);
        u32 tv = mem_u32(0x80000300);  // osTvType
        u32 src;
        if (tv == (u32)first)  // first is 1 here
            src = 0x80049870;
        else if (tv == 2)
            src = 0x800498C0;
        else
            src = 0x80049910;
        mem_copy(src, 0x800559A0, 80);  // the VI mode (No Mercy's A_VI_MODE)
        u32 mask = osSetIntMask(0x80401);
        mem_w32(0x800559A0 + 8, 480);   // comRegs.width
        mem_w32(0x800559A0 + 32, 768);  // comRegs.xScale
        mem_w32(0x800559A0 + 40, 960);  // fldRegs[0].origin
        mem_w32(0x800559A0 + 60, 960);  // fldRegs[1].origin
        osSetIntMask(mask);
        osViSetMode(0x800559A0);
        osViSetSpecialFeatures(106);
        osViBlack(1);
        for (u32 i = 0; i < 2; i++) {
            u32 task = heap_alloc(11320);
            mem_w32(0x80052560 + 4 * i, task);  // the two task buffers (No Mercy's A_GFX_TASKS)
            mem_w16(task + 11288, 2);
            mem_w32(task + 11280, 0x80055728);
            mem_w32(task + 11284, mem_u32(0x80052560 + 4 * i) + 11288);
        }
        u32 pool = heap_alloc(0x1AF40);
        mem_w32(0x800559F0, pool);  // the display-record pool (No Mercy's A_DRAW_POOL)
        mem_zero(pool, 0x1AF40);
        for (u32 i = 0; i < 60; i++) {
            u32 a = 0x800557C0 + 4 * i;  // the clear colours dl_frame_begin reads (not in No Mercy)
            u32 b = 0x800558B0 + 4 * i;
            mem_w32(a, 7166);
            mem_w32(b, 6632);
            u32 va = mem_u32(a);
            mem_w32(a, va | (va << 16));
            u32 vb = mem_u32(b);
            mem_w32(b, vb | (vb << 16));
        }
        tints_reset();
    }
    mem_w16(0x80056360, 0);  // display records taken from the pool (No Mercy's A_DRAW_POOL_N)
    mem_w16(0x80056362, 0);  // draw list count (No Mercy's A_DRAW_LIST_N)
    mem_w16(0x80056364, 0);  // No Mercy's A_DRAW_N3
}

// N64 0x80001768: 0x80056F78 = view x proj (mtx_mul). `cam` is not read.
// No Mercy: camera_viewproj_set (0x80001580). No difference found (the product is at 0x80056F78).
void camera_viewproj_set(u32 cam, u32 proj, u32 view) {
    (void)cam;
    // mtx_mul is declared on host matrices: copy the RDRAM matrices in and the product out. The original writes
    // the product straight into 0x80056F78. mtx_mul is not alias-safe, but all three callers (camera_set_view,
    // camera_view_build, camera_view_build_persp) pass proj 0x8006FE10 / view 0x8006FE50, so the copies change nothing.
    f32 view_m[16], proj_m[16], product[16];
    for (u32 i = 0; i < 16; i++) {
        view_m[i] = mem_f32(view + 4 * i);
        proj_m[i] = mem_f32(proj + 4 * i);
    }
    mtx_mul(view_m, proj_m, product);
    for (u32 i = 0; i < 16; i++)
        mem_wf32(0x80056F78 + 4 * i, product[i]);  // the view-projection matrix (No Mercy's A_VIEWPROJ)
}

// N64 0x80001800: initialises a render node: kind (+24, byte), +25 / +26 = 0, words +0..+20 = 0 (+20: the display
// record chain), a translation matrix (x, y, z) at +28 and identities at +92 and +156.
// No Mercy: node_init (0x800015B4). No difference found.
void node_init(u32 node, s32 kind, f32 x, f32 y, f32 z) {
    mem_w8(node + 24, (u8)kind);
    mem_w32(node + 0, 0);
    mem_w32(node + 4, 0);
    mem_w32(node + 8, 0);
    mem_w8(node + 25, 0);
    mem_w8(node + 26, 0);
    mem_w32(node + 12, 0);
    mem_w32(node + 16, 0);
    mem_w32(node + 20, 0);
    // mtx_translate / mtx_identity (guTranslateF / guMtxIdentF, library range) work on host matrices: build each
    // in a host temporary and write it to the node's matrix in RDRAM.
    f32 m[16];
    mtx_translate(m, x, y, z);
    for (u32 i = 0; i < 16; i++)
        mem_wf32(node + 28 + 4 * i, m[i]);
    mtx_identity(m);
    for (u32 i = 0; i < 16; i++)
        mem_wf32(node + 92 + 4 * i, m[i]);
    mtx_identity(m);
    for (u32 i = 0; i < 16; i++)
        mem_wf32(node + 156 + 4 * i, m[i]);
}

// N64 0x8000186C: appends node's display record (+20) to the draw list 0x80055A00 (s16 count 0x80056362) unless it
// is already there. No bound check.
// No Mercy: draw_list_add_unique (0x8000161C). No difference found.
void draw_list_add_unique(u32 node) {
    s32 n = mem_s16(0x80056362);  // draw list count
    u32 rec = mem_u32(node + 20);
    if (n != 0) {
        u32 lim = (u32)n;
        u32 i = 0;
        u32 a = 0x80055A00;  // the draw list (No Mercy's A_DRAW_LIST)
        do {
            u32 e = mem_u32(a);
            i++;
            if (e == rec)
                return;
            a += 4;
        } while (i < lim);
        n = mem_s16(0x80056362);
    }
    mem_w32(0x80055A00 + ((u32)n << 2), rec);  // the original does not check the list's size
    mem_w16(0x80056362, (u16)(n + 1));
}

// N64 0x800018D4: gives the node a display record (+20; allocated if it has none), sets its vertex count (+27, byte),
// the record's next (+8) = 0, node (+4) and +52 = node +16, then node_recs_centre on the node.
// No Mercy: node_attach_display (0x80001684). No difference found.
void node_attach_display(u32 node, s32 vtx_count) {
    u32 rec = mem_u32(node + 20);
    if (rec == 0) {
        rec = draw_rec_alloc();
        mem_w32(node + 20, rec);
    }
    mem_w8(node + 27, (u8)vtx_count);
    mem_w32(rec + 8, 0);
    mem_w32(rec + 4, node);
    mem_w32(rec + 52, mem_u32(node + 16));
    node_recs_centre(node);
}

// N64 0x80001934: allocates a display record for `node` (+4) and appends it at the end of the node's chain (+20,
// linked by +8). The node must already have a record (no check). Returns the new record.
// No Mercy: node_display_append (0x800016E4). No difference found.
u32 node_display_append(u32 node) {
    u32 rec = draw_rec_alloc();
    mem_w32(rec + 4, node);
    u32 r = mem_u32(node + 20);
    while (mem_u32(r + 8) != 0)
        r = mem_u32(r + 8);
    mem_w32(r + 8, rec);
    return rec;
}

// N64 0x800019BC: takes the next 184-byte display record from the pool *0x800559F0 (s16 index 0x80056360, no bound
// check), clears +0 / +4 / +8, +36, the halves +44 / +46, +48 / +52, and returns it.
// No Mercy: draw_rec_alloc (0x8000176C). Word +40 is not cleared here (No Mercy clears it).
u32 draw_rec_alloc() {
    s32 i = mem_s16(0x80056360);  // records taken (No Mercy's A_DRAW_POOL_N)
    u32 rec = mem_u32(0x800559F0) + (u32)(i * 184);  // the pool (No Mercy's A_DRAW_POOL); no bound check
    mem_w32(rec + 0, 0);
    mem_w32(rec + 4, 0);
    mem_w32(rec + 8, 0);
    mem_w32(rec + 36, 0);
    mem_w16(rec + 44, 0);
    mem_w16(rec + 46, 0);
    mem_w32(rec + 48, 0);
    mem_w32(rec + 52, 0);
    mem_w16(0x80056360, (u16)(i + 1));
    return rec;
}

// N64 0x80000898: allocates `size` bytes from the heap (0x80179200, 0x216600 bytes, 16-byte units). The first call
// clears the heap and makes it one free block that points at itself (header: next, units 0x21660, 0, 0xBABEFACE).
// A request takes (size + 15) / 16 + 1 units (one for the header). Best fit: walks the circular free list from the
// block after the rover 0x8003C890 round to the rover itself, keeping the smallest block that fits (the first of
// equal sizes). An exact fit is unlinked (its next cleared); otherwise the tail of the block is cut off (its next =
// the block it was cut from). The header gets (0, 0xCAFE4ABE), the rover moves to the block before, the count
// 0x800A404C goes up. Returns the address after the header, or 0 when nothing fits.
// No Mercy: heap_alloc (0x800007D4). No difference found (heap 0x80179200 / 0x216600 bytes, rover 0x8003C890,
// count 0x800A404C).
u32 heap_alloc(u32 size) {
    u32 prev = mem_u32(0x8003C890);  // the free-list rover (No Mercy A_HEAP_ROVER)
    if (prev == 0) {
        prev = 0x80179200;  // the heap (No Mercy A_HEAP)
        mem_zero(0x80179200, 0x216600);
        mem_w32(0x80179200 + 0, 0x80179200);
        mem_w32(0x80179200 + 4, 0x21660);
        mem_w32(0x8003C890, 0x80179200);
        mem_w32(0x80179200 + 8, 0);
        mem_w32(0x80179200 + 12, 0xBABEFACE);  // free-block magic
        mem_w32(0x800A404C, 0);  // allocation count (No Mercy A_HEAP_COUNT)
    }
    u32 units = ((size + 15) >> 4) + 1;
    u32 best = 0;
    u32 best_prev = 0;  // s1: only read when a block was found
    u32 best_units = 0xFFFFFFFF;
    u32 b = mem_u32(prev);
    for (;;) {
        u32 n = mem_u32(b + 4);
        if (n >= units && n < best_units) {
            best = b;
            best_prev = prev;
            best_units = n;
        }
        if (b == mem_u32(0x8003C890))
            break;
        prev = b;
        b = mem_u32(b);
    }
    b = best;
    if (b == 0)
        return 0;
    prev = best_prev;
    u32 n = mem_u32(b + 4);
    if (n == units) {
        mem_w32(prev, mem_u32(b));
        mem_w32(b, 0);
    } else {
        n -= units;
        mem_w32(b + 4, n);
        b += n << 4;
        mem_w32(b + 4, units);
        mem_w32(b, mem_u32(prev));
    }
    u32 count = mem_u32(0x800A404C);
    mem_w32(b + 8, 0);
    mem_w32(b + 12, 0xCAFE4ABE);  // used-block magic
    mem_w32(0x8003C890, prev);
    mem_w32(0x800A404C, count + 1);
    return b + 16;
}

// N64 0x8000178C: stores perspNorm in the camera record (+4, u16) and clears the two bytes after it (+6, +7).
// No Mercy: camera_persp_norm_set (0x800015A4). Also clears bytes +6 and +7 (No Mercy only stores the halfword).
void camera_persp_norm_set(u32 cam, u16 persp_norm) {
    mem_w16(cam + 4, persp_norm);
    mem_w8(cam + 6, 0);
    mem_w8(cam + 7, 0);
}

// N64 0x8000179C: the camera record's horizon: cam+6 = horizon, cam+7 = row * 0.25 (the 0-240 screen row camera_view_build
// hands over, as a 0-60 byte), converted through a double and the compiler's unsigned truncation.
void camera_horizon_set(u32 cam, u8 horizon, u8 row) {
    f64 quarter = (f64)(s32)row * 0.25;  // 0x8004A610 (double 0.25)
    mem_w8(cam + 6, horizon);            // u8: horizon flag (sb in the branch delay slot, before the truncation)
    u32 q;
    if (!(2147483648.0 <= quarter))      // 0x8004A618 (double 2^31): the compiler's double -> u32 path
        q = (u32)(s32)quarter;           // trunc.w.d
    else
        q = (u32)(s32)(quarter - 2147483648.0) | 0x80000000u;
    mem_w8(cam + 7, (u8)q);              // u8: horizon row / 4
}

// N64 0x80003C98: empty.
void nullsub_1(s32 a0) { (void)a0; }
}  // namespace vpw2
