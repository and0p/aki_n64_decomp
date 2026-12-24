// wm_main_boot.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_boot.cpp; checked against the
// machine code only.
#include "wm_funcs.h"
#include "wm_libultra.h"

namespace wm2000 {

// N64 0x800005C4: adds client record `client` with queue `mq` to the scheduler (sched_client_add on the scheduler
// record 0x8004C020).
// No Mercy: sched_add_client (0x80000590). No difference found (the scheduler record is at 0x8004C020 here).
void sched_add_client(u32 client, u32 mq) {
    sched_client_add(0x8004C020, client, mq);  // 0x8004C020: the scheduler record (No Mercy A_SCHED)
}

// N64 0x80000660: ROM -> RAM DMA of `len` bytes from cartridge offset `rom` to `dst`. Makes a one-message queue in
// its own stack frame (sp+16, buffer sp+40), invalidates the data cache over the destination, then moves pieces of
// at most 512 bytes: fills the OSIoMesg 0x8004BF90 (retQueue +4, pri +2 = 0, dramAddr +8, devAddr +12, size +16),
// retries osEPiStartDma on the cartridge handle kept at 0x8004BF88 until it is accepted, and waits for the
// completion message (into sp+44).
// No Mercy: rom_dma (0x8000062C). The piece size is the constant 512 (No Mercy reads it from 0x80057184), and the
// PI handle is read from the global 0x8004BF88 on each try instead of calling osCartRomInit each try.
void rom_dma(u32 rom, u32 dst, s32 len) {
    u32 sp = cur_frame_sp(80);
    u32 mq = sp + 16;
    osCreateMesgQueue(mq, sp + 40, 1);
    func_8002F480(dst, len);  // osInvalDCache
    u32 dev = rom;
    u32 dram = dst;
    s32 rem = len;
    if (rem > 0) {
        do {
            s32 n = rem;
            if (rem >= 513)
                n = 512;
            // 0x8004BF90: the OSIoMesg rom_dma uses (No Mercy A_DMA_IOMSG)
            mem_w32(0x8004BF90 + 4, mq);         // hdr.retQueue
            mem_w8(0x8004BF90 + 2, 0);           // hdr.pri
            mem_w32(0x8004BF90 + 12, dev);       // devAddr
            mem_w32(0x8004BF90 + 8, dram);       // dramAddr
            mem_w32(0x8004BF90 + 16, (u32)n);    // size
            s32 r;
            do {
                // 0x8004BF88: u32 the cartridge PI handle (set elsewhere; No Mercy calls osCartRomInit here)
                r = osEPiStartDma(mem_u32(0x8004BF88), 0x8004BF90, 0);  // OS_READ
            } while (r != 0);
            osRecvMesg(mq, sp + 44, 1);  // OS_MESG_BLOCK
            dev += n;
            rem -= n;
            dram += n;
        } while (rem > 0);
    }
}

// N64 0x80000DD8: links client record `client` (next +0, queue +4) at the head of sc's list (+608) with interrupts
// masked; after pre-NMI (u16 0x80052774 nonzero) it also sends the new client the pre-NMI message (sc+32) at once.
// No Mercy: sched_client_add (0x80000D38). No difference found.
void sched_client_add(u32 sc, u32 client, u32 mq) {
    u32 mask = osSetIntMask(1);
    mem_w32(client + 4, mq);
    mem_w32(client + 0, mem_u32(sc + 608));
    mem_w32(sc + 608, client);
    if (mem_u16(0x80052774) != 0)  // 0x80052774: u16 pre-NMI state (No Mercy A_PRENMI)
        osSendMesg(mq, sc + 32, 0);  // OS_MESG_NOBLOCK
    osSetIntMask(mask);
}

// N64 0x80001410: graphics set-up, once (u8 0x8003BAD4 == 1, then 0): copies ROM 0x4C0C0-0x4C160 (160 bytes) into
// a heap block (kept at 0x800B1384); makes the graphics thread's queue 0x80055948 (16 messages at 0x80055960) and
// registers it as a scheduler client (record 0x80055940); creates the graphics thread (OSThread 0x80053790, id 3,
// entry gfx_thread_main 0x800033D4, argument 0, stack 0x80055940, priority 70), two one-message queues
// (0x800559A0, 0x800559C0), starts it; copies a VI mode by TV type (NTSC 0x80049A30, MPAL 0x80049A80, else
// 0x80049AD0) to 0x80055BC0 and, with interrupts masked (0x80401), sets its width 480, xScale 768 and both fields'
// origin 960; sets it, special features 0x6A, blacks the screen. Then two 10520-byte task buffers (0x80052780),
// the 110400-byte display-record pool (0x80055C10, cleared), two 60-word tables of doubled halfwords, and
// tints_reset. Every call clears the display counts 0x80056580 / 82 / 84.
// No Mercy: gfx_thread_init (0x80001340). The task buffers are 10520 bytes (done queue at +10480, done message
// pointer +10484 = its own +10488, a u16 2) instead of 12120 (+12080 / +12084 / +12088); the pool is 0x1AF40 bytes
// (600 records) instead of 0x286E0 (900); and it fills two 60-word tables (0x800559E0 with 0x1BFE1BFE, 0x80055AD0
// with 0x19E819E8) before the last call, which No Mercy does not do.
// - init flag 0x8003BAD4 == 1: clear it, heap block, rom_dma of the 160 bytes
// - the queue, the scheduler client, the thread, two more queues, start the thread
// - the VI mode by TV type, edited with interrupts masked, set; special features; screen black
// - the two task buffers, the display-record pool, the two 60-word tables, tints_reset
// - always: the three display counts = 0
void gfx_thread_init() {
    u8 first = mem_u8(0x8003BAD4);  // u8: 1 until gfx_thread_init has run once (No Mercy A_GFX_INIT)
    if (first == 1) {
        u32 len = 0x4C160 - 0x4C0C0;
        mem_w8(0x8003BAD4, 0);
        u32 p = heap_alloc(len);
        mem_w32(0x800B1384, p);  // u32: heap copy of the 160 ROM bytes (No Mercy A_GFX_ROMDATA)
        rom_dma(0x4C0C0, p, (s32)len);
        // 0x80055948: the graphics thread's OSMesgQueue, 16 messages at 0x80055960 (No Mercy A_GFX_MQ)
        osCreateMesgQueue(0x80055948, 0x80055960, 16);
        // 0x80055940: the graphics thread's scheduler client (next, queue); also its stack top (No Mercy A_GFX_CLIENT)
        sched_add_client(0x80055940, 0x80055948);
        // 0x80053790: the graphics OSThread (No Mercy A_GFX_THREAD_T); entry 0x800033D4 = gfx_thread_main
        osCreateThread(0x80053790, 3, 0x800033D4, 0, 0x80055940, 70);
        osCreateMesgQueue(0x800559A0, 0x800559B8, 1);  // No Mercy A_GFX_MQ2
        osCreateMesgQueue(0x800559C0, 0x800559D8, 1);  // No Mercy A_GFX_MQ3
        osStartThread(0x80053790);
        u32 tv = mem_u32(0x80000300);  // osTvType: 0 PAL, 1 NTSC, 2 MPAL
        u32 src;
        if (tv == first)  // the asm compares with the flag value read above (1)
            src = 0x80049A30;
        else if (tv == 2)
            src = 0x80049A80;
        else
            src = 0x80049AD0;
        mem_copy(src, 0x80055BC0, 80);  // 0x80055BC0: the OSViMode copy the game edits and sets (No Mercy A_VI_MODE)
        u32 mask = osSetIntMask(0x80401);
        mem_w32(0x80055BC0 + 8, 480);   // comRegs.width
        mem_w32(0x80055BC0 + 32, 768);  // comRegs.xScale
        mem_w32(0x80055BC0 + 40, 960);  // fldRegs[0].origin
        mem_w32(0x80055BC0 + 60, 960);  // fldRegs[1].origin
        osSetIntMask(mask);
        osViSetMode(0x80055BC0);
        osViSetSpecialFeatures(106);
        osViBlack(1);
        // 0x80052780: u32[2] the two task buffers (No Mercy A_GFX_TASKS)
        for (u32 i = 0; i < 2; i++) {
            u32 t = heap_alloc(10520);
            mem_w32(0x80052780 + 4 * i, t);
            mem_w16(t + 10488, 2);
            mem_w32(t + 10480, 0x80055948);
            mem_w32(t + 10484, mem_u32(0x80052780 + 4 * i) + 10488);
        }
        u32 pool = heap_alloc(0x1AF40);
        mem_w32(0x80055C10, pool);  // u32: pool of 184-byte display records (No Mercy A_DRAW_POOL)
        mem_zero(pool, 0x1AF40);
        // two 60-word tables (0x800559E0 and 0x80055AD0) filled with a halfword repeated in both halves (0x1BFE and
        // 0x19E8, RGBA5551): with cam+6 set, dl_frame_begin reads them as one table of 120 fill colours, one per
        // 4-line band of the screen, from entry cam+7 (camera_horizon_set); the asm stores, reloads and ORs, as here
        for (u32 i = 0; i < 60; i++) {
            u32 a = 0x800559E0 + 4 * i;
            u32 b = 0x80055AD0 + 4 * i;
            mem_w32(a, 7166);
            mem_w32(b, 6632);
            u32 va = mem_u32(a);
            mem_w32(a, va | (va << 16));
            u32 vb = mem_u32(b);
            mem_w32(b, vb | (vb << 16));
        }
        tints_reset();
    }
    mem_w16(0x80056580, 0);  // s16: records taken from the pool (No Mercy A_DRAW_POOL_N)
    mem_w16(0x80056582, 0);  // s16: entries in the draw list (No Mercy A_DRAW_LIST_N)
    mem_w16(0x80056584, 0);  // s16: cleared with the two counts (No Mercy A_DRAW_N3)
}

// N64 0x800016A8: 0x80057198 = view x proj (mtx_mul). `cam` is not read.
// No Mercy: camera_viewproj_set (0x80001580). No difference found (the product goes to 0x80057198 here).
void camera_viewproj_set(u32 cam, u32 proj, u32 view) {
    (void)cam;
    // mtx_mul takes host matrices: view and proj are copied out of RDRAM and the product written back to
    // 0x80057198 (the original multiplies straight into RDRAM; see notes on aliasing)
    f32 a[16], b[16], out[16];
    for (u32 k = 0; k < 16; k++) {
        a[k] = mem_f32(view + 4 * k);
        b[k] = mem_f32(proj + 4 * k);
    }
    mtx_mul(a, b, out);
    for (u32 k = 0; k < 16; k++)
        mem_wf32(0x80057198 + 4 * k, out[k]);  // f32[16]: view x projection (No Mercy A_VIEWPROJ)
}

// N64 0x80001740: initialises a render node: kind (+24, byte), words +0 / +4 / +8 = 0, bytes +25 / +26 = 0, words
// +12 / +16 / +20 = 0 (+20: the display record chain), a translation matrix (x, y, z) at +28 and identities at +92
// and +156.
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
    mtx_translate(node + 28, x, y, z);
    mtx_identity(node + 92);
    mtx_identity(node + 156);
}

// N64 0x800017AC: appends node's display record (+20) to the draw list 0x80055C20 (count s16 0x80056582) unless it
// is already there. No bound check.
// No Mercy: draw_list_add_unique (0x8000161C). No difference found.
void draw_list_add_unique(u32 node) {
    s32 n = mem_s16(0x80056582);  // s16: entries in the draw list (No Mercy A_DRAW_LIST_N)
    u32 rec = mem_u32(node + 20);
    if (n != 0) {
        u32 lim = (u32)n;
        u32 i = 0;
        u32 a = 0x80055C20;  // u32[]: display records to draw (No Mercy A_DRAW_LIST)
        do {
            u32 e = mem_u32(a);
            i++;
            if (e == rec)
                return;
            a += 4;
        } while (i < lim);
        n = mem_s16(0x80056582);
    }
    mem_w32(0x80055C20 + ((u32)n << 2), rec);
    mem_w16(0x80056582, (u16)(n + 1));
}

// N64 0x80001814: gives the node a display record (+20; allocated if it has none), sets its vertex count (+27, byte),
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

// N64 0x80001874: allocates a display record for `node` (+4) and appends it at the end of the node's chain (+20,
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

// N64 0x800018FC: takes the next 184-byte display record from the pool *0x80055C10 (s16 index 0x80056580, no bound
// check), clears +0 / +4 / +8, +36, the halves +44 / +46, +48 / +52, and returns it.
// No Mercy: draw_rec_alloc (0x8000176C). Word +40 is not cleared here (No Mercy clears it).
u32 draw_rec_alloc() {
    s32 i = mem_s16(0x80056580);  // s16: records taken from the pool (No Mercy A_DRAW_POOL_N)
    u32 rec = mem_u32(0x80055C10) + (u32)(i * 184);  // u32: the display-record pool (No Mercy A_DRAW_POOL)
    mem_w32(rec + 0, 0);
    mem_w32(rec + 4, 0);
    mem_w32(rec + 8, 0);
    mem_w32(rec + 36, 0);
    mem_w16(rec + 44, 0);
    mem_w16(rec + 46, 0);
    mem_w32(rec + 48, 0);
    mem_w32(rec + 52, 0);
    mem_w16(0x80056580, (u16)(i + 1));
    return rec;
}

// N64 0x80000898: allocates `size` bytes from the heap (0x80172000, 0x21D800 bytes, 16-byte units). The first call
// (rover 0x8003BAB0 still 0) clears the heap and makes it one free block that points at itself (next +0, units +4 =
// 0x21D80; +8 / +12 are left as cleared). A request takes (size + 15) / 16 + 1 units (one for the header). First
// fit: walks the circular free list from the block after the rover until a block of enough units turns up, giving up
// when the rover itself was too small. An exact fit is unlinked from its predecessor; a larger block keeps its head
// and gives up its tail. The header gets (+8 = 0, +12 = 0xCAFE4ABE), the rover becomes the block before, the count
// 0x8009E988 goes up. Returns the address after the header, or 0 when nothing fits.
// No Mercy: heap_alloc (0x800007D4). What differs:
// - First fit, not best fit: the first block with at least the units needed is taken (No Mercy walks the whole list
//   and keeps the smallest that fits).
// - The first-call set-up writes only next and units (No Mercy also writes +8 = 0 and the free magic 0xBABEFACE).
// - An exact fit is unlinked without clearing its own next word, and a split-off tail's next word is not written
//   (No Mercy clears the one / links the other).
// - Heap 0x80172000 / 0x21D800 bytes, rover 0x8003BAB0, count 0x8009E988 (No Mercy 0x8016E000, 0x800435F0, 0x800A945C).
u32 heap_alloc(u32 size) {
    u32 prev = mem_u32(0x8003BAB0);  // the rover: the free block the last search ended before (No Mercy A_HEAP_ROVER)
    u32 units = ((size + 15) >> 4) + 1;
    if (prev == 0) {
        prev = 0x80172000;  // the heap (No Mercy A_HEAP)
        mem_zero(0x80172000, 0x21D800);
        mem_w32(0x8003BAB0, 0x80172000);
        mem_w32(0x80172000 + 0, 0x80172000);  // next: itself
        mem_w32(0x80172000 + 4, 0x21D80);     // units: the whole heap
        mem_w32(0x8009E988, 0);               // allocation count (No Mercy A_HEAP_COUNT)
    }
    u32 b = mem_u32(prev);
    for (;;) {
        u32 n = mem_u32(b + 4);
        if (n >= units) {
            if (n == units) {
                mem_w32(prev, mem_u32(b));  // exact fit: unlink it
            } else {
                n -= units;                 // cut the tail off
                mem_w32(b + 4, n);
                b += n << 4;
                mem_w32(b + 4, units);
            }
            s32 count = mem_s32(0x8009E988);
            mem_w32(b + 8, 0);
            mem_w32(b + 12, 0xCAFE4ABE);    // in-use magic
            mem_w32(0x8003BAB0, prev);
            mem_w32(0x8009E988, (u32)(count + 1));
            return b + 16;
        }
        if (b == mem_u32(0x8003BAB0))
            return 0;  // round the list to the rover: nothing fits
        prev = b;
        b = mem_u32(b);
    }
}

// N64 0x800016CC: stores perspNorm in the camera record (+4, u16) and clears the two bytes after it (+6, +7).
// No Mercy: camera_persp_norm_set (0x800015A4). No Mercy does not clear the two bytes (+6, +7); VPW2 does.
void camera_persp_norm_set(u32 cam, u16 persp_norm) {
    mem_w16(cam + 4, persp_norm);
    mem_w8(cam + 6, 0);
    mem_w8(cam + 7, 0);
}

// N64 0x800016DC: stores the horizon byte at cam+6 and row / 4 at cam+7 (camera_view_build's horizon row).
// The quarter is taken in f64 ((f64)(row & 0xFF) * 0.25) and converted the compiler's double-to-unsigned way.
// No Mercy: camera_horizon_nop (0x800015AC).
void camera_horizon_set(u32 cam, u8 horizon, u8 row) {
    f64 quarter = (f64)(s32)(row & 0xFF) * 0.25;  // 0x8004A7D0 (f64 0.25)
    mem_w8(cam + 6, horizon);  // stored in the bc1t delay slot: before the row on both paths
    u32 v;
    if (2147483648.0 <= quarter)  // 0x8004A7D8 (f64 2^31): the unsigned conversion's upper half (never, row <= 255)
        v = (u32)(s32)(quarter - 2147483648.0) | 0x80000000u;
    else
        v = (u32)(s32)quarter;  // trunc.w.d
    mem_w8(cam + 7, (u8)v);
}

// N64 0x800009A0: returns block `p` (the address heap_alloc handed out, 16 bytes past the block header) to the heap.
// Nothing for p == 0. Clears header words +8 / +12 with no check of them, finds the free block it follows (K&R: from
// the rover 0x8003BAB0, stopping where blk lies between q and q->next, or at the list's wrap point when blk lies past
// either end), merges with the next free block if adjacent, then with the previous one if adjacent (else links in
// after it). The rover becomes the previous block; the block count 0x8009E988 goes down.
// - header words +8 / +12 cleared, blk = p - 16
// - the walk from the rover
// - merge with (or link to) the next block, then merge into (or link from) the previous one
// - rover = previous block, count - 1
// No Mercy: heap_free (0x8000093C).
void heap_free(u32 p) {
    if (p == 0)
        return;
    u32 q = mem_u32(0x8003BAB0);  // heap rover (No Mercy's A_HEAP_ROVER)
    mem_w32(p - 8, 0);
    mem_w32(p - 4, 0);
    u32 blk = p - 16;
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
        // the next free block is adjacent: absorb it
        mem_w32(blk + 4, units + mem_u32(next + 4));
        mem_w32(blk, mem_u32(mem_u32(q)));
    } else {
        mem_w32(blk, next);
    }
    u32 q_units = mem_u32(q + 4);
    if (q + (q_units << 4) == blk) {
        // adjacent to the previous free block: that one absorbs blk
        mem_w32(q + 4, q_units + mem_u32(blk + 4));
        mem_w32(q, mem_u32(blk));
    } else {
        mem_w32(q, blk);
    }
    s32 count = mem_s32(0x8009E988);  // heap block count (No Mercy's A_HEAP_COUNT)
    mem_w32(0x8003BAB0, q);           // heap rover
    mem_w32(0x8009E988, (u32)(count - 1));
}

// N64 0x80003CAC: does nothing.
void nullsub_1(s32 value) {
    (void)value;
}
}  // namespace wm2000
