// wt_main_boot.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_boot.cpp; checked against
// the
// machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x800008FC: returns the heap_alloc block whose payload is `ptr` to the free list (K&R free). Clears the two
// header words before the payload (+8 / +12 of the 16-byte header), finds the free block it follows (from the rover,
// stopping where the block lies between q and q->next, or at the list's wrap point when it lies past either end),
// merges with the next free block if adjacent, then with the previous one if adjacent, else links in after it. The
// rover becomes the previous block and the block count (0x8003ED08) goes down by one.
// No Mercy: heap_free (0x8000093C). No header-word checks (No Mercy returns unless +8 == 0 and +12 == 0xCAFE4ABE) and
// no magic words written: World Tour just zeroes the header's +8 / +12 on entry and never touches the merged blocks.
void heap_free(u32 ptr) {
    if (ptr == 0)
        return;
    mem_w32(ptr - 4, 0);
    mem_w32(ptr - 8, 0);
    u32 blk = ptr - 16;
    u32 q = mem_u32(0x8002D274);  // the heap rover (No Mercy's A_HEAP_ROVER)
    u32 next;
    for (;;) {
        next = mem_u32(q);
        if (q < blk && blk < next)
            break;
        if (q >= next && (q < blk || blk < next))
            break;  // the list's wrap point
        q = next;
    }
    // - merge with the following free block if it starts where this one ends (sizes are in 16-byte units)
    u32 units = mem_u32(blk + 4);
    if (blk + (units << 4) == next) {
        mem_w32(blk + 4, units + mem_u32(next + 4));
        mem_w32(blk, mem_u32(mem_u32(q)));  // q->next re-read: blk->next = q->next->next
    } else {
        mem_w32(blk, next);
    }
    // - merge into the previous free block if it ends where this one starts, else link in after it
    u32 q_units = mem_u32(q + 4);
    if (q + (q_units << 4) == blk) {
        mem_w32(q + 4, q_units + mem_u32(blk + 4));
        mem_w32(q, mem_u32(blk));
    } else {
        mem_w32(q, blk);
    }
    s32 count = mem_s32(0x8003ED08);  // the heap's block count (No Mercy's A_HEAP_COUNT)
    mem_w32(0x8002D274, q);
    mem_w32(0x8003ED08, (u32)(count - 1));
}

// N64 0x80001724: stores perspNorm in the camera record (+8, u16).
// No Mercy: camera_persp_norm_set (0x800015A4). The field is at +8 here (+4 in No Mercy).
void camera_persp_norm_set(u32 cam, u16 persp_norm) {
    mem_w16(cam + 8, persp_norm);
}

// N64 0x80001730: initialises a render node: words +0 / +4 / +8 = 0, bytes +25 / +26 = 0, words +12 / +16 / +20 = 0
// (+20: the display record chain), the type byte +24, a translation matrix (x, y, z) at +28 and identities at +92
// and +156.
// No Mercy: node_init (0x800015B4). No difference found (store order only).
void node_init(u32 node, s8 type, f32 x, f32 y, f32 z) {
    mem_w32(node + 0, 0);
    mem_w32(node + 4, 0);
    mem_w32(node + 8, 0);
    mem_w8(node + 25, 0);
    mem_w8(node + 26, 0);
    mem_w32(node + 12, 0);
    mem_w32(node + 16, 0);
    mem_w32(node + 20, 0);
    mem_w8(node + 24, (u8)type);
    mtx_translate(node + 28, x, y, z);
    mtx_identity(node + 92);
    mtx_identity(node + 156);
}

// N64 0x80001808: gives the node a display record (+20; allocated if it has none), sets its vertex count (+27, byte),
// the record's next (+8) = 0, node (+4) and +52 = node +16 (the display list), then recomputes the records' centres.
// No Mercy: node_attach_display (0x80001684). No difference found.
void node_attach_display(u32 node, s32 vtx_count) {
    u32 rec = mem_u32(node + 20);
    if (rec == 0) {
        rec = draw_rec_alloc();
        mem_w32(node + 20, rec);
    }
    mem_w8(node + 27, (u8)(s16)vtx_count);  // read back as a halfword (lh), stored as a byte
    mem_w32(rec + 8, 0);
    mem_w32(rec + 4, node);
    mem_w32(rec + 52, mem_u32(node + 16));
    node_recs_centre(node);
}

// N64 0x800018E8: takes the next 184-byte display record from the pool *0x80041058 (s16 index 0x80041860, no bound
// check), clears +0 / +4 / +8, the f32 +36, the halves +44 / +46, +48 / +52, and returns it.
// No Mercy: draw_rec_alloc (0x8000176C). Word +40 is not cleared here; the index is re-read before the increment.
u32 draw_rec_alloc() {
    s32 i = mem_s16(0x80041860);  // the pool's next index (No Mercy's A_DRAW_POOL_N)
    u32 rec = mem_u32(0x80041058) + (u32)(i * 184);  // the display record pool (No Mercy's A_DRAW_POOL)
    mem_w32(rec + 0, 0);
    mem_w32(rec + 4, 0);
    mem_w32(rec + 8, 0);
    mem_w16(rec + 44, 0);
    mem_w16(rec + 46, 0);
    mem_w32(rec + 48, 0);
    mem_w32(rec + 52, 0);
    mem_wf32(rec + 36, 0.0f);
    mem_w16(0x80041860, (u16)(mem_s16(0x80041860) + 1));
    return rec;
}

// N64 0x800005C0: adds client record `client` with message queue `mq` to the scheduler at 0x8003CA78
// (sched_client_add).
// No Mercy: sched_add_client (0x80000590). No difference found (the scheduler is at 0x8003CA78 here).
void sched_add_client(u32 client, u32 mq) {
    sched_client_add(0x8003CA78, client, mq);  // the scheduler record (No Mercy's A_SCHED)
}

// N64 0x80000650: ROM -> RAM DMA of `len` bytes from cartridge offset `rom` to `dst`. Invalidates the data cache over
// the destination, then moves pieces of at most 8192 bytes: fills the OSIoMesg 0x8003CA60 (retQueue 0x8003CA40,
// priority 0, dramAddr, devAddr, size), retries osEPiStartDma on the PI handle stored at 0x8003CA58 until it is
// accepted, and waits for the completion message on 0x8003CA40.
// No Mercy: rom_dma (0x8000062C). World Tour has no message queue of its own in the stack frame: it uses the global
// queue 0x8003CA40; the piece size is the constant 8192 (No Mercy reads *0x80057184); the PI handle is read from
// 0x8003CA58 on each try (No Mercy calls osCartRomInit each try).
void rom_dma(u32 rom, u32 dst, s32 len) {
    func_80011D70(dst, len);  // osInvalDCache over the destination
    u32 dev = rom;
    u32 dram = dst;
    s32 rem = len;
    if (rem > 0) {
        do {
            s32 n = rem;
            if (rem >= 8193)
                n = 8192;
            mem_w32(0x8003CA60 + 4, 0x8003CA40);  // hdr.retQueue: the DMA message queue
            mem_w8(0x8003CA60 + 2, 0);            // hdr.pri
            mem_w32(0x8003CA60 + 12, dev);        // devAddr
            mem_w32(0x8003CA60 + 8, dram);        // dramAddr
            mem_w32(0x8003CA60 + 16, (u32)n);     // size
            while (osEPiStartDma(mem_u32(0x8003CA58), 0x8003CA60, 0) != 0) {  // 0x8003CA58: the cartridge PI handle
            }
            // ? the original receives into its stack slot sp+76 and never reads it; the host passes 0 (no slot).
            osRecvMesg(0x8003CA40, 0, 1);  // OS_MESG_BLOCK
            rem -= n;
            dev += n;
            dram += n;
        } while (rem > 0);
    }
}

// N64 0x800007F4: allocates `size` bytes from the 2 MB heap at 0x80200000 (16-byte units). The first call (rover
// 0x8002D274 still 0) clears the heap and makes it one free block of 0x20000 units that points at itself. A request
// takes (size + 15) / 16 + 1 units (one for the header). First fit: walks the circular free list from the block
// after the rover, taking the first block with enough units; returns 0 after the rover itself has been tried. An
// exact fit is unlinked; otherwise the tail of the block is cut off. The header gets (+8 = 0, +12 = 0xCAFE4ABE), the
// rover moves to the block before, the block count 0x8003ED08 goes up. Returns the address after the header.
// No Mercy: heap_alloc (0x800007D4). First fit, not best fit; an exact fit keeps its next word (No Mercy clears it)
// and a cut-off tail's next word is not written (No Mercy sets it); the first free block gets no +8 / +12 words
// (No Mercy writes 0 / 0xBABEFACE).
u32 heap_alloc(u32 size) {
    u32 prev = mem_u32(0x8002D274);  // the heap rover (No Mercy's A_HEAP_ROVER)
    if (prev == 0) {
        mem_zero(0x80200000, 0x200000);
        prev = 0x80200000;
        mem_w32(0x8002D274, 0x80200000);
        mem_w32(0x80200000, 0x80200000);  // one free block whose next is itself
        mem_w32(mem_u32(0x8002D274) + 4, 0x20000);  // 0x20000 units: the whole 2 MB
        mem_w32(0x8003ED08, 0);  // the heap's block count (No Mercy's A_HEAP_COUNT)
    }
    u32 units = ((size + 15) >> 4) + 1;
    u32 b = mem_u32(prev);
    for (;;) {
        u32 n = mem_u32(b + 4);
        if (n >= units) {
            if (units == n) {
                mem_w32(prev, mem_u32(b));  // exact fit: unlink it
            } else {
                n -= units;  // cut the tail off
                mem_w32(b + 4, n);
                b += n << 4;
                mem_w32(b + 4, units);
            }
            mem_w32(b + 12, 0xCAFE4ABE);
            mem_w32(b + 8, 0);
            s32 count = mem_s32(0x8003ED08);
            mem_w32(0x8002D274, prev);
            mem_w32(0x8003ED08, (u32)(count + 1));
            return b + 16;
        }
        u32 rover = mem_u32(0x8002D274);
        prev = b;
        if (b == rover)
            return 0;  // went all the way round: nothing fits
        b = mem_u32(b);
    }
}

// N64 0x80000BDC: links client record `client` (next +0, queue +4) at the head of sc's client list (+608) with
// interrupts masked.
// No Mercy: sched_client_add (0x80000D38). No pre-NMI check: World Tour never sends the new client a pre-NMI
// message.
void sched_client_add(u32 sc, u32 client, u32 mq) {
    u32 mask = osSetIntMask(1);
    mem_w32(client + 4, mq);
    mem_w32(client + 0, mem_u32(sc + 608));
    mem_w32(sc + 608, client);
    osSetIntMask(mask);
}

// N64 0x800014B0: graphics set-up, once (the s16 flag 0x8002D2A4 nonzero, then 0): stores 0x801F8C00 at 0x80041000
// and DMAs ROM 0x393F0-0x39490 (160 bytes) there; makes the graphics thread's queue 0x80040F68 (16 messages, buffer
// 0x80040F80) and registers it as a scheduler client (record 0x80040F60); creates the graphics thread (record
// 0x8003EDB0, id 3, entry gfx_thread_main 0x80003450, argument 0, stack 0x80040F60, priority 99) and two
// one-message queues (0x80040FC0, 0x80040FE0), starts it; allocates three buffers (1024, 3072, 16392 bytes) into
// 0x8003EDA0 / A4 / A8; copies a VI mode by TV type (1: 0x80033990, else 0x800339E0) to 0x80041008 and, with
// interrupts masked (0x80401), sets its width 480, xScale 768 and both fields' origin 960; sets it, special features
// 0x6A, blacks the screen. Then four 16504-byte task buffers (0x8003ED90..9C; each with done queue 0x80040F68 at
// +16464 and done message = its own +16472, a u16 2) and a 0x17000-byte buffer at 0x80041058. Every call clears the
// counts 0x80041860 / 62 (draw list) / 0x80041C68 / 6A. `size` (a0) is stored to the stack and never read.
// No Mercy: gfx_thread_init (0x80001340). The ROM block goes to a fixed address (No Mercy heap-allocates it); the
// thread's priority is 99 (No Mercy 70) and its entry differs; World Tour allocates three more buffers after
// starting the thread; only two VI-mode tables (No Mercy has three); four task buffers of 16504 bytes (No Mercy two of
// 12120), no cleared display pool and no tints_reset call; four counts cleared (No Mercy three).
void gfx_thread_init(s32 size) {
    (void)size;  // stored to the stack, never read
    if (mem_s16(0x8002D2A4) != 0) {  // set-up not done yet
        mem_w16(0x8002D2A4, 0);
        mem_w32(0x80041000, 0x801F8C00);  // where the ROM block below goes
        rom_dma(0x393F0, 0x801F8C00, (s32)(0x39490 - 0x393F0));
        osCreateMesgQueue(0x80040F68, 0x80040F80, 16);  // the graphics thread's queue
        sched_add_client(0x80040F60, 0x80040F68);
        // entry 0x80003450 = gfx_thread_main; the stack top is the client record's address
        osCreateThread(0x8003EDB0, 3, 0x80003450, 0, 0x80040F60, 99);
        osCreateMesgQueue(0x80040FC0, 0x80040FD8, 1);
        osCreateMesgQueue(0x80040FE0, 0x80040FF8, 1);
        osStartThread(0x8003EDB0);
        mem_w32(0x8003EDA0, heap_alloc(1024));
        mem_w32(0x8003EDA4, heap_alloc(3072));
        u32 buf = heap_alloc(16392);
        u32 tv = mem_u32(0x80000300);  // osTvType
        mem_w32(0x8003EDA8, buf);
        if (tv == 1)
            mem_copy(0x80033990, 0x80041008, 80);  // VI mode table for TV type 1
        else
            mem_copy(0x800339E0, 0x80041008, 80);  // VI mode table for the other types
        u32 mask = osSetIntMask(0x80401);
        mem_w32(0x80041008 + 8, 480);   // comRegs.width
        mem_w32(0x80041008 + 32, 768);  // comRegs.xScale
        mem_w32(0x80041008 + 40, 960);  // fldRegs[0].origin
        mem_w32(0x80041008 + 60, 960);  // fldRegs[1].origin
        osSetIntMask(mask);
        osViSetMode(0x80041008);
        osViSetSpecialFeatures(106);
        osViBlack(1);
        for (u32 slot = 0x8003ED90; slot != 0x8003EDA0; slot += 4) {  // four task buffers
            u32 t = heap_alloc(16504);
            mem_w32(slot, t);
            mem_w16(t + 16472, 2);
            mem_w32(t + 16464, 0x80040F68);
            mem_w32(t + 16468, mem_u32(slot) + 16472);
        }
        mem_w32(0x80041058, heap_alloc(0x17000));
    }
    mem_w16(0x80041860, 0);
    mem_w16(0x80041862, 0);  // the draw list's count
    mem_w16(0x80041C68, 0);
    mem_w16(0x80041C6A, 0);
}

// N64 0x800016F8: 0x80042C80 = view x proj (mtx_mul; view applied first). `cam` is not read.
// No Mercy: camera_viewproj_set (0x80001580). No difference found (the product is at 0x80042C80 here).
// The three matrices live in RDRAM; mtx_mul is declared on host matrices, so they are copied through host
// temporaries. The original writes the product element by element while reading the inputs: the same result as long
// as 0x80042C80 is neither input (its callers pass other matrices).
void camera_viewproj_set(u32 cam, u32 proj, u32 view) {
    (void)cam;
    f32 mv[16], mp[16], mo[16];
    for (u32 i = 0; i < 16; i++) {
        mv[i] = mem_f32(view + 4 * i);
        mp[i] = mem_f32(proj + 4 * i);
    }
    mtx_mul(mv, mp, mo);
    for (u32 i = 0; i < 16; i++)
        mem_wf32(0x80042C80 + 4 * i, mo[i]);  // the view-projection matrix
}

// N64 0x800017AC: appends node's display record (+20) to the draw list 0x80041060 (s16 count 0x80041862) unless it
// is already there. No bound check.
// No Mercy: draw_list_add_unique (0x8000161C). The count is kept from the first read (No Mercy reads it again after
// the search) and the search is skipped for a count <= 0 (No Mercy: == 0).
void draw_list_add_unique(u32 node) {
    s32 n = mem_s16(0x80041862);
    u32 rec = mem_u32(node + 20);
    if (n > 0) {
        s32 i = 0;
        u32 a = 0x80041060;
        do {
            u32 e = mem_u32(a);
            i++;
            if (e == rec)
                return;
            a += 4;
        } while (i < n);
    }
    mem_w32(0x80041060 + ((u32)n << 2), rec);  // no bound check in the original
    mem_w16(0x80041862, (u16)(n + 1));
}

// N64 0x80000644: returns the word at 0x8003CCF4, the scheduler record's retrace count (scheduler record at
// 0x8003CA78, +0x27C). Its callers (the match frame loop) do not use it.
// Revenge: func_80000604 (0x80000604). Same code on its scheduler record.
u32 sched_frame_count() {
    return mem_u32(0x8003CCF4);  // scheduler (0x8003CA78) +0x27C: retrace count (No Mercy sched_frame_count)
}

// N64 0x80001860: takes a new display record (draw_rec_alloc), points it at node (record +4), appends it to the end
// of the node's record chain (the first record is node +20; records link through +8) and returns it.
// Revenge: node_display_append (0x8000160C).
u32 node_display_append(u32 node) {
    u32 rec = draw_rec_alloc();
    mem_w32(rec + 4, node);
    u32 tail = mem_u32(node + 20);  // the node's first display record
    // ? The original does not check node +20 for 0; it reads +8 of whatever is there.
    u32 next = mem_u32(tail + 8);
    while (next != 0) {
        tail = next;
        next = mem_u32(next + 8);
    }
    mem_w32(tail + 8, rec);
    return rec;
}

}  // namespace wt
