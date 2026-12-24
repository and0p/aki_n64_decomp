// rv_main_boot.cpp: see README.md. Decompiled by difference from games/nomercy/src/nm_main_boot.cpp; checked against
// the machine code only.
#include "rv_funcs.h"
#include "rv_libultra.h"

namespace revenge {

// N64 0x80000580: adds client record `client` with queue `mq` to the scheduler 0x8003DE30 (sched_client_add).
// No Mercy: sched_add_client (0x80000590). The scheduler record is at 0x8003DE30 (No Mercy 0x80057188).
void sched_add_client(u32 client, u32 mq) {
    sched_client_add(0x8003DE30, client, mq);  // the scheduler record (No Mercy A_SCHED)
}

// N64 0x8000061C: ROM -> RAM DMA of `len` bytes from cartridge offset `rom` to `dst`. Makes a one-message queue in
// its own stack frame (sp+16, buffer sp+40), invalidates the data cache over the destination, then moves pieces of
// at most 512 bytes: fills the OSIoMesg 0x8003DDA0 (queue, priority 0, dram, dev, size), retries osEPiStartDma with
// the PI handle held at 0x8003DD98 until it is accepted, and waits for the completion message (into sp+44).
// No Mercy: rom_dma (0x8000062C). The piece size is the constant 512 (No Mercy reads it from 0x80057184); the PI
// handle is read from the global 0x8003DD98 on each try (No Mercy calls osCartRomInit each try); the OSIoMesg is
// at 0x8003DDA0.
void rom_dma(u32 rom, u32 dst, s32 len) {
    u32 sp = cur_frame_sp(80);  // the original keeps the queue and message slots in its own 80-byte frame
    u32 mq = sp + 16;
    osCreateMesgQueue(mq, sp + 40, 1);
    func_8001C5B0(dst, len);  // osInvalDCache over the destination
    u32 dev = rom;
    u32 dram = dst;
    s32 rem = len;
    if (rem > 0) {
        do {
            s32 n = rem;
            if (!(rem < 513))
                n = 512;
            mem_w32(0x8003DDA4, mq);         // OSIoMesg 0x8003DDA0 hdr.retQueue
            mem_w8(0x8003DDA2, 0);           // hdr.pri
            mem_w32(0x8003DDAC, dev);        // devAddr
            mem_w32(0x8003DDA8, dram);       // dramAddr
            mem_w32(0x8003DDB0, (u32)n);     // size
            s32 r;
            do {
                // PI handle (0x8003DD98), OSIoMesg 0x8003DDA0, direction 0 = OS_READ
                r = osEPiStartDma(mem_u32(0x8003DD98), 0x8003DDA0, 0);
            } while (r != 0);
            osRecvMesg(mq, sp + 44, 1);  // OS_MESG_BLOCK
            dev += n;
            rem -= n;
            dram += n;
        } while (rem > 0);
    }
}

// N64 0x80000D28: links client record `client` (next +0, queue +4) at the head of sc's client list (+608) with
// interrupts masked.
// No Mercy: sched_client_add (0x80000D38). No pre-NMI check: Revenge never sends the new client a pre-NMI message.
void sched_client_add(u32 sc, u32 client, u32 mq) {
    u32 mask = osSetIntMask(1);
    mem_w32(client + 4, mq);
    mem_w32(client + 0, mem_u32(sc + 608));
    mem_w32(sc + 608, client);
    osSetIntMask(mask);
}

// N64 0x80001260: graphics set-up, once (s16 0x8002EEC4 nonzero, then 0): DMAs 160 bytes of ROM 0x3C6D0 to the
// 16-byte-aligned 0x8007FC40 (pointer kept at 0x8007E228); makes the graphics thread's queue 0x80046768 (16
// messages, buffer 0x80046780) and registers it as a scheduler client (record 0x80046760); creates the graphics
// thread (record 0x800445B0, id 3, entry gfx_thread_main 0x80002CC4, argument 0, stack 0x80046760, priority 70) and
// two one-message queues (0x800467C0, 0x800467E0), starts it; allocates three heap blocks (1024, 3072, 0x10008
// bytes: 0x800445A0 / A4 / A8); copies a VI mode by TV type (NTSC 0x80037540, else 0x80037590) to 0x80046808 and,
// with interrupts masked (0x80401), sets its width 480, xScale 768 and both fields' origin 960 (OSViMode +8 / +32 /
// +40 / +60); sets it, special features 0x6A, blacks the screen. Then four 16504-byte task buffers (0x80044590;
// each with done queue 0x80046768 at +16464 and done message = its own +16472, a u16 2) and the 94208-byte
// (512 x 184) display-record pool 0x80046858. Every call clears the counts 0x80047060 / 62 / 64 / 66.
// No Mercy: gfx_thread_init (0x80001340). The once-flag is an s16 tested for nonzero (No Mercy: u8 == 1); the ROM
// block goes to a fixed aligned address, not a heap block; Revenge allocates three extra heap blocks after
// starting the thread; only two VI tables (NTSC / other, no MPAL table); four task buffers of 16504 bytes (No
// Mercy two of 12120); the pool is 94208 bytes and is not cleared; no tints_reset call; four counts are cleared
// (No Mercy three). `a0` is not read.
void gfx_thread_init(s32 a0) {
    (void)a0;  // not read by the asm
    if (mem_s16(0x8002EEC4) != 0) {  // first-call flag
        u32 rom = 0x3C6D0;
        u32 dst = (0x8007FC4Fu >> 4) << 4;  // 0x8007FC40
        u32 len = 0x3C770 - rom;            // 160
        mem_w16(0x8002EEC4, 0);
        mem_w32(0x8007E228, dst);  // pointer to the DMA'd ROM block
        rom_dma(rom, dst, (s32)len);
        osCreateMesgQueue(0x80046768, 0x80046780, 16);  // the graphics thread's queue
        sched_add_client(0x80046760, 0x80046768);       // client record 0x80046760
        // thread record 0x800445B0, entry gfx_thread_main (0x80002CC4), arg 0, stack 0x80046760, priority 70
        osCreateThread(0x800445B0, 3, 0x80002CC4, 0, 0x80046760, 70);
        osCreateMesgQueue(0x800467C0, 0x800467D8, 1);
        osCreateMesgQueue(0x800467E0, 0x800467F8, 1);
        osStartThread(0x800445B0);
        mem_w32(0x800445A0, heap_alloc(1024));     // ? heap block, 1024 bytes
        mem_w32(0x800445A4, heap_alloc(3072));     // ? heap block, 3072 bytes
        mem_w32(0x800445A8, heap_alloc(0x10008));  // ? heap block, 65544 bytes
        u32 src = 0x80037590;                      // VI mode table for TV types other than NTSC
        if (mem_u32(0x80000300) == 1)              // osTvType == NTSC
            src = 0x80037540;
        mem_copy(src, 0x80046808, 80);  // the VI mode 0x80046808
        u32 mask = osSetIntMask(0x80401);
        mem_w32(0x80046810, 480);  // comRegs.width (+8)
        mem_w32(0x80046828, 768);  // comRegs.xScale (+32)
        mem_w32(0x80046830, 960);  // fldRegs[0].origin (+40)
        mem_w32(0x80046844, 960);  // fldRegs[1].origin (+60)
        osSetIntMask(mask);
        osViSetMode(0x80046808);
        osViSetSpecialFeatures(106);
        osViBlack(1);
        u32 slot = 0x80044590;  // task buffer pointers, u32[4]
        for (u32 i = 0; i < 4; i++) {
            u32 t = heap_alloc(16504);
            mem_w32(slot, t);
            mem_w16(t + 16472, 2);           // done message value
            mem_w32(t + 16464, 0x80046768);  // done queue
            mem_w32(t + 16468, mem_u32(slot) + 16472);  // done message = its own +16472
            slot += 4;
        }
        mem_w32(0x80046858, heap_alloc(0x17000));  // display-record pool (512 records of 184 bytes)
    }
    mem_w16(0x80047060, 0);  // display records used (draw_rec_alloc)
    mem_w16(0x80047062, 0);  // draw list count (draw_list_add_unique)
    mem_w16(0x80047064, 0);
    mem_w16(0x80047066, 0);
}

// N64 0x800014AC: 0x80048288 = view x proj (mtx_mul, view applied first). `cam` is not read.
// No Mercy: camera_viewproj_set (0x80001580). The product goes to 0x80048288 (No Mercy 0x80062BA8); the product
// routine is 0x80001C28.
void camera_viewproj_set(u32 cam, u32 proj, u32 view) {
    (void)cam;
    // mtx_mul is declared on host matrices: copy the RDRAM matrices in and the product out.
    f32 a[16], b[16], out[16];
    for (u32 i = 0; i < 16; i++) {
        a[i] = mem_f32(view + 4 * i);
        b[i] = mem_f32(proj + 4 * i);
    }
    mtx_mul(a, b, out);
    for (u32 i = 0; i < 16; i++)
        mem_wf32(0x80048288 + 4 * i, out[i]);  // the view-projection matrix
}

// N64 0x800014D0: stores perspNorm in the camera record (+8, u16).
// No Mercy: camera_persp_norm_set (0x800015A4). The field is at +8 (No Mercy +4).
void camera_persp_norm_set(u32 cam, u16 persp_norm) {
    mem_w16(cam + 8, persp_norm);
}

// N64 0x800014D8: initialises a render node: kind (+24, byte), +25 / +26 = 0, words +0..+20 = 0 (+20: the display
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
    mtx_translate(node + 28, x, y, z);
    mtx_identity(node + 92);
    mtx_identity(node + 156);
}

// N64 0x80001544: appends node's display record (+20) to the draw list 0x80046860 (s16 count 0x80047062) unless
// it is already there. No bound check.
// No Mercy: draw_list_add_unique (0x8000161C). List and count addresses only.
void draw_list_add_unique(u32 node) {
    s32 n = mem_s16(0x80047062);  // draw list count
    u32 rec = mem_u32(node + 20);
    if (n != 0) {
        u32 lim = (u32)n;
        u32 i = 0;
        u32 a = 0x80046860;  // draw list, u32[]
        do {
            u32 e = mem_u32(a);
            i++;
            if (e == rec)
                return;
            a += 4;
        } while (i < lim);
        n = mem_s16(0x80047062);
    }
    mem_w32(0x80046860 + ((u32)n << 2), rec);
    mem_w16(0x80047062, (u16)(n + 1));
}

// N64 0x800015AC: gives the node a display record (+20; allocated if it has none), sets its vertex count (+27, byte),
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

// N64 0x8000160C: allocates a display record for `node` (+4) and appends it at the end of the node's chain (+20,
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

// N64 0x80001694: takes the next 184-byte display record from the pool *0x80046858 (s16 index 0x80047060, no bound
// check), clears +0 / +4 / +8, +36, the halves +44 / +46, +48 / +52, and returns it.
// No Mercy: draw_rec_alloc (0x8000176C). Pool / index addresses; +40 is not cleared (No Mercy clears it).
u32 draw_rec_alloc() {
    s32 i = mem_s16(0x80047060);  // display records used
    u32 rec = mem_u32(0x80046858) + (u32)i * 184u;  // the display-record pool
    mem_w32(rec + 0, 0);
    mem_w32(rec + 4, 0);
    mem_w32(rec + 8, 0);
    mem_w32(rec + 36, 0);
    mem_w16(rec + 44, 0);
    mem_w16(rec + 46, 0);
    mem_w32(rec + 48, 0);
    mem_w32(rec + 52, 0);
    mem_w16(0x80047060, (u16)(i + 1));
    return rec;
}

// N64 0x80000854: allocates `size` bytes from the heap (0x801F0000, 0x210000 bytes, 16-byte units). The first call
// (rover 0x8002EE94 still 0) clears the heap and makes it one free block that points at itself (header: next, units;
// words +8 / +12 left 0). A request takes (size + 15) / 16 + 1 units (one for the header). First fit (K&R): walks
// the circular free list from the block after the rover; an exact fit is unlinked (its own next word is kept), a
// larger block gives up its tail. The header gets (0, 0xCAFE4ABE), the rover becomes the block before, the
// allocation count 0x8007C430 goes up. Returns the address after the header, or 0 when the walk comes back round
// to the rover without a fit.
// No Mercy: heap_alloc (0x800007D4). First fit, not best fit: takes the first block that is big enough. An exact
// fit does not clear the block's next word; a split does not write the tail's next word. The first-call setup
// writes no 0xBABEFACE magic (+8 / +12 stay zero from the clear). Heap at 0x801F0000 / 0x210000 bytes, rover
// 0x8002EE94, count 0x8007C430.
u32 heap_alloc(u32 size) {
    u32 prev = mem_u32(0x8002EE94);  // u32: heap rover (No Mercy A_HEAP_ROVER)
    u32 units = ((size + 15) >> 4) + 1;
    if (prev == 0) {
        prev = 0x801F0000;  // the heap (No Mercy A_HEAP)
        mem_zero(0x801F0000, 0x210000);
        mem_w32(0x8002EE94, prev);
        mem_w32(prev + 0, prev);              // one block, linked to itself
        mem_w32(0x801F0004, 0x21000);         // its size: 0x210000 / 16 units
        mem_w32(0x8007C430, 0);               // s32: allocation count (No Mercy A_HEAP_COUNT)
    }
    u32 b = mem_u32(prev);
    for (;;) {
        u32 n = mem_u32(b + 4);
        if (n >= units) {
            if (n == units) {
                mem_w32(prev, mem_u32(b));  // unlink; b's own next word is left as it is
            } else {
                n -= units;
                mem_w32(b + 4, n);  // the front stays free
                b += n << 4;
                mem_w32(b + 4, units);  // the tail is handed out (its next word not written)
            }
            u32 count = mem_u32(0x8007C430);
            mem_w32(b + 8, 0);
            mem_w32(b + 12, 0xCAFE4ABE);  // in-use magic
            mem_w32(0x8002EE94, prev);
            mem_w32(0x8007C430, count + 1);
            return b + 16;
        }
        if (b == mem_u32(0x8002EE94))
            return 0;  // round the list once: nothing fits
        prev = b;
        b = mem_u32(b);
    }
}

// N64 0x80000958: returns block `ptr` to the heap (K&R free). Ignored when ptr is 0. Clears the header words +8 / +12
// (no magic check), finds the free block it follows (from the rover: stop where blk lies between q and q->next, or at
// the list's wrap point when blk lies past either end), merges with the next free block if adjacent, else links to
// it, then merges into the previous one if adjacent, else links in after it. The rover becomes the previous block;
// the allocation count 0x8007C430 goes down.
// No Mercy: heap_free (0x8000093C). No header check: the words +8 / +12 are zeroed instead of tested against 0 /
// 0xCAFE4ABE, so any nonzero pointer is freed. Merged-away headers are not cleared and no 0xBABEFACE / 0xBABEBACA
// magic is written.
void heap_free(u32 ptr) {
    if (ptr == 0)
        return;
    u32 q = mem_u32(0x8002EE94);  // u32: heap rover
    mem_w32(ptr - 8, 0);
    mem_w32(ptr - 4, 0);
    u32 blk = ptr - 16;
    for (;;) {
        if (q < blk && blk < mem_u32(q))
            break;
        u32 next = mem_u32(q);
        if (q < next) {
            q = next;
            continue;
        }
        if (q < blk || blk < next)
            break;  // at the wrap point, blk past one end
        q = next;
    }
    u32 units = mem_u32(blk + 4);
    u32 next = mem_u32(q);
    if (blk + (units << 4) == next) {
        mem_w32(blk + 4, units + mem_u32(next + 4));  // join the next free block
        mem_w32(blk, mem_u32(mem_u32(q)));
    } else {
        mem_w32(blk, next);
    }
    u32 qu = mem_u32(q + 4);
    if (q + (qu << 4) == blk) {
        mem_w32(q + 4, qu + mem_u32(blk + 4));  // join the previous free block
        mem_w32(q, mem_u32(blk));
    } else {
        mem_w32(q, blk);
    }
    u32 count = mem_u32(0x8007C430);  // s32: allocation count
    mem_w32(0x8002EE94, q);
    mem_w32(0x8007C430, count - 1);
}

// N64 0x80003478: does nothing (jr ra).
void nullsub_1(s32 value) {
    (void)value;
}
}  // namespace revenge
