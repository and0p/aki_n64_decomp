// Main segment 0x80000400-0x800017D0: boot (entry stub, boot thread, idle thread), ROM DMA and overlay loading, the
// heap allocator, the scheduler (a modified libultra sched.c with VI, audio and graphics threads), the graphics set-up,
// and the render-node / display-record helpers. Static decomp from the asm, not yet run against a recording.
#include "nm_main_boot.h"
#include "nm_libultra.h"
#include "nm_main_objects_draw.h"
#include "nm_main_scene.h"
#include "nm_main_undecompiled.h"
#include "nm_match.h"  // match_main (0x800D9960)

namespace nm {

namespace {

enum : u32 {
    A_TV_TYPE = 0x80000300,        // u32 osTvType: 0 PAL, 1 NTSC, 2 MPAL
    A_BSS_START = 0x80056670,      // entry_point clears 0x672F0 bytes from here (to 0x800BD960)
    BSS_SIZE = 0x672F0,
    A_BOOT_THREAD = 0x80056670,    // OSThread (id 1) running idle_thread
    A_BOOT_STACK = 0x80057020,     // its stack top; also the PI manager's message buffer
    A_PI_QUEUE = 0x800570E0,       // PI manager queue (48 messages at 0x80057020)
    A_PI_FLAG = 0x8005711C,        // u32 cleared by idle_thread after osDriveRomInit (meaning unknown)
    A_DMA_IOMSG = 0x800570F8,      // OSIoMesg rom_dma uses (+2 pri, +4 retQueue, +8 dram, +12 dev, +16 size)
    A_DMA_CHUNK = 0x80057184,      // s32: largest piece rom_dma moves at once
    A_DMA_CHUNKS = 0x800435F4,     // u32[2] = {0x40, 0x8000} (flat image)
    A_SCHED = 0x80057188,          // the scheduler record (below)
    A_SCHED_STACK = 0x80059410,    // sched_vi_thread's stack top
    A_HEAP_ROVER = 0x800435F0,     // u32: the free-list block the next search starts after (0: heap not set up)
    A_HEAP = 0x8016E000,           // the heap: 0x221800 bytes = 0x22180 16-byte units
    HEAP_SIZE = 0x221800,
    A_HEAP_COUNT = 0x800A945C,     // s32: live allocations
    MAGIC_USED = 0xCAFE4ABE,       // header +12 of an allocated block
    MAGIC_FREE = 0xBABEFACE,       // header +12 of a free block
    MAGIC_MERGED = 0xBABEBACA,     // header +12 of a block absorbed into its neighbour
    A_VI_MODES = 0x80053810,       // osViModeTable (80-byte OSViMode records)
    A_AUDIO_TASKQ = 0x8005D410,    // OSMesgQueue: audio tasks for sched_audio_thread (buffer 0x8005D428)
    A_GFX_TASKQ = 0x8005D448,      // OSMesgQueue: graphics tasks for sched_gfx_thread (buffer 0x8005D460)
    A_SP_DONEQ = 0x8005D480,       // OSMesgQueue: OS_EVENT_SP (message 667) (buffer 0x8005D498)
    A_DP_DONEQ = 0x8005D4B8,       // OSMesgQueue: OS_EVENT_DP (message 668) (buffer 0x8005D4D0)
    A_AUDIO_DONEQ = 0x8005D4F0,    // OSMesgQueue: audio done, wakes a graphics task waiting on it (buffer 0x8005D508)
    A_GFX_RETRACEQ = 0x8005D528,   // OSMesgQueue: retraces for sched_gfx_thread's client (buffer 0x8005D540)
    A_AUDIO_THREAD = 0x8005D560,   // OSThread id 18, sched_audio_thread, stack top 0x8005B410
    A_AUDIO_STACK = 0x8005B410,
    A_GFX_THREAD = 0x8005D710,     // OSThread id 17, sched_gfx_thread, stack top 0x8005D410
    A_GFX_TASK_RUN = 0x8005D8C0,   // u32: graphics task on the RSP (0 none)
    A_AUDIO_TASK_RUN = 0x8005D8C4, // u32: audio task on the RSP (0 none)
    A_GFX_TASK_WAIT = 0x8005D8C8,  // u32: graphics task waiting for the audio task to finish (0 none)
    A_SCHED_PTR = 0x8005D8D0,      // u32: the scheduler record (A_SCHED)
    A_PRENMI = 0x8005D8D4,         // u16: 1 after pre-NMI, |2 once the countdown ran out (tasks then dropped)
    A_PRENMI_WAIT = 0x8005D8D6,    // u16: retraces from pre-NMI to blanking (refresh / retrace - 3)
    A_VI_FIRST = 0x80043600,       // u32: 1 until the first buffer swap (initial value from the flat image)
    A_GFX_INIT = 0x80043614,       // u8: 1 until gfx_thread_init has run once
    A_GFX_ROMDATA = 0x800BD94C,    // u32: heap copy of ROM 0x57270-0x57310 (160 bytes)
    A_GFX_THREAD_T = 0x8005E8F0,   // OSThread id 3, entry 0x80003138, stack top 0x80060AA0
    A_GFX_CLIENT = 0x80060AA0,     // the graphics thread's scheduler client (next, queue); also its stack top
    A_GFX_MQ = 0x80060AA8,         // OSMesgQueue, 16 messages at 0x80060AC0
    A_GFX_MQ2 = 0x80060B00,        // OSMesgQueue, 1 message at 0x80060B18
    A_GFX_MQ3 = 0x80060B20,        // OSMesgQueue, 1 message at 0x80060B38
    A_VI_MODE = 0x80060B40,        // OSViMode copy the game edits and sets
    A_GFX_TASKS = 0x8005D8E0,      // u32[2]: the two 12120-byte task buffers
    A_DRAW_POOL = 0x80060B90,      // u32: 165600-byte pool of 184-byte display records (900)
    A_DRAW_LIST = 0x80060BA0,      // u32[]: display records to draw (draw_list_add_unique)
    A_DRAW_POOL_N = 0x800619B0,    // s16: records taken from the pool
    A_DRAW_LIST_N = 0x800619B2,    // s16: entries in A_DRAW_LIST
    A_DRAW_N3 = 0x800619B4,        // s16: cleared with the two counts (use not seen here)
    A_VIEWPROJ = 0x80062BA8,       // f32[16]: view x projection
};

// OS event numbers and messages.
enum : s32 { OS_EVENT_SP = 4, OS_EVENT_DP = 9, OS_EVENT_PRENMI = 14 };
enum : u32 { MSG_RETRACE = 666, MSG_SP_DONE = 667, MSG_DP_DONE = 668, MSG_PRENMI = 669 };
enum : s32 { OS_MESG_NOBLOCK = 0, OS_MESG_BLOCK = 1, OS_READ = 0 };

// Stack slots of the scheduler threads: osCreateThread starts a thread at sp = stack - 16, then the prologue takes
// the frame. sched_vi_thread: stack 0x80059410, frame 56. sched_audio_thread: stack 0x8005B410, frame 56.
// sched_gfx_thread: stack 0x8005D410, frame 48.
enum : u32 {
    VI_SP = 0x80059410 - 16 - 56,      // 0x800593C8
    AUDIO_SP = 0x8005B3C8,             // 0x8005B410 - 16 - 56
    GFX_SP = 0x8005D410 - 16 - 48,     // 0x8005D3D0
};

// The scheduler record (A_SCHED; offsets as libultra's OSSched where they line up):
//   +0 u16 retrace message type (1 = OS_SC_RETRACE_MSG)   +32 u16 pre-NMI message type (4 = OS_SC_PRE_NMI_MSG)
//   +64 OSMesgQueue interrupts (8 messages at +88)         +176 OSThread (id 4, sched_vi_thread)
//   +608 u32 client list                                   +636 u32 retrace count
// A client is (next, queue). A task record passed through the task queues: +8 u32 flags (0x40: swap buffer when
// done), +12 u32 frame buffer, +16 OSTask, +80 u32 done queue, +84 u32 done message.

}  // namespace

// N64 0x80000400: the boot entry (hand-written asm). Clears the BSS (0x80056670, 0x672F0 bytes, two words per
// step), sets sp to 0x8009FDE0 and jumps to boot_main (0x80000460) with a0 as IPL3 left it.
void entry_point(u32 a0) {
    u32 p = A_BSS_START;
    u32 n = BSS_SIZE;
    do {
        mem_w32(p, 0);
        mem_w32(p + 4, 0);
        p += 8;
        n -= 8;
    } while (n != 0);
    // sp = 0x8009FDE0
    boot_main(a0);
}

// N64 0x80000460 (the function at 0x80000450 starts with four nops; entry_point jumps past them): osInitialize, the
// audio frequency 28800 Hz, then starts the boot thread (id 1, idle_thread, priority 8, stack 0x80057020) with
// `arg`. Its own return is never reached once that thread runs.
void boot_main(u32 arg) {
    osInitialize();
    osAiSetFrequency(28800);
    osCreateThread(A_BOOT_THREAD, 1, 0x800004D0 /* idle_thread */, arg, A_BOOT_STACK, 8);
    osStartThread(A_BOOT_THREAD);
}

// N64 0x800004D0: the boot / idle thread. Starts the PI manager (priority 150, 48 messages), osDriveRomInit, clears
// 0x8005711C, sets the DMA chunk to 0x8000 bytes, creates the scheduler with VI mode LAN1 for the TV type (NTSC 2,
// MPAL 30, otherwise (PAL) 44 = FPAL LAN1), one field per retrace; starts the game thread (0x80026830 with `arg`),
// drops to priority 0 and then spins calling rng_main for ever: rng_main advances whenever nothing else runs.
void idle_thread(u32 arg) {
    osCreatePiManager(150, A_PI_QUEUE, A_BOOT_STACK, 48);
    osDriveRomInit();
    mem_w32(A_PI_FLAG, 0);
    dma_chunk_set(1);
    u32 tv = mem_u32(A_TV_TYPE);
    u8 mode;
    if (tv == 1)
        mode = 2;   // OS_VI_NTSC_LAN1
    else if (tv == 2)
        mode = 30;  // OS_VI_MPAL_LAN1
    else
        mode = 44;  // OS_VI_FPAL_LAN1
    sched_create(A_SCHED, A_SCHED_STACK, 120, mode, 1);
    game_thread_start(arg);
    osSetThreadPri(0, 0);
    for (;;)
        rng_main();
}

// 0x80000580 (main segment): not a function. The epilogue (lw ra / s0, frame 32) the compiler left after idle_thread's endless
// loop; nothing reaches it. Not decompiled.

// N64 0x80000590: adds client record `client` with queue `mq` to the scheduler (sched_client_add on 0x80057188).
void sched_add_client(u32 client, u32 mq) {
    sched_client_add(A_SCHED, client, mq);
}

// N64 0x800005BC: removes client record `client` from the scheduler.
void sched_remove_client(u32 client) {
    sched_client_remove(A_SCHED, client);
}

// N64 0x800005E0: queues graphics task `task` for sched_gfx_thread (blocking send to 0x8005D448).
void sched_gfx_task_send(u32 task) {
    u32 q = sched_gfx_queue();
    osSendMesg(q, task, OS_MESG_BLOCK);
}

// N64 0x80000614: the scheduler's retrace count (0x80057188 +636 = 0x80057404).
u32 sched_frame_count() {
    return mem_u32(A_SCHED + 636);
}

// N64 0x80000620: the scheduler record, 0x80057188.
u32 sched_get() {
    return A_SCHED;
}

// N64 0x8000062C: ROM -> RAM DMA of `len` bytes from cartridge offset `rom` to `dst`. Makes a one-message queue in its
// own stack frame (sp+16, buffer sp+40), invalidates the data cache over the destination, then moves pieces of at
// most 0x80057184 bytes: fills the OSIoMesg 0x800570F8 (queue, priority 0, dram, dev, size), retries osEPiStartDma
// (handle from osCartRomInit each try) until it is accepted, and waits for the completion message (into sp+44).
void rom_dma(u32 rom, u32 dst, s32 len) {
    u32 sp = cur_frame_sp(80);
    u32 mq = sp + 16;
    osCreateMesgQueue(mq, sp + 40, 1);
    func_80034310(dst, len);  // osInvalDCache
    u32 dev = rom;
    u32 dram = dst;
    s32 rem = len;
    if (rem > 0) {
        do {
            s32 max = mem_s32(A_DMA_CHUNK);
            s32 n = rem;
            if (max < rem)
                n = max;
            mem_w32(A_DMA_IOMSG + 4, mq);    // hdr.retQueue
            mem_w8(A_DMA_IOMSG + 2, 0);      // hdr.pri
            mem_w32(A_DMA_IOMSG + 12, dev);  // devAddr
            mem_w32(A_DMA_IOMSG + 8, dram);  // dramAddr
            mem_w32(A_DMA_IOMSG + 16, (u32)n);  // size
            s32 r;
            do {
                u32 h = osCartRomInit();
                r = osEPiStartDma(h, A_DMA_IOMSG, OS_READ);
            } while (r != 0);
            osRecvMesg(mq, sp + 44, OS_MESG_BLOCK);
            dev += n;
            rem -= n;
            dram += n;
        } while (rem > 0);
    }
}

// N64 0x8000071C: sets rom_dma's piece size from 0x800435F4[mode & 1]: 0x40 bytes (0) or 0x8000 (1).
void dma_chunk_set(s32 mode) {
    mem_w32(A_DMA_CHUNK, mem_u32(A_DMA_CHUNKS + 4 * ((u32)mode & 1)));
}

// N64 0x8000073C: loads an overlay: invalidates the instruction cache over its text and the data cache over its data,
// DMAs ROM rom_start..rom_end to `ram`, and clears its BSS.
void overlay_load(u32 rom_start, u32 rom_end, u32 ram, u32 text_start, u32 text_end, u32 data_start, u32 data_end,
                  u32 bss_start, u32 bss_end) {
    s32 len = (s32)(rom_end - rom_start);
    func_800343C0(text_start, (s32)(text_end - text_start));  // osInvalICache
    func_80034310(data_start, (s32)(data_end - data_start));  // osInvalDCache
    rom_dma(rom_start, ram, len);
    mem_zero(bss_start, bss_end - bss_start);
}

// N64 0x800007AC: calls the entry of the overlay loaded at 0x800D9960 (match_main for the match overlay), passing
// a0-a3 through untouched (it only spills them to its caller's argument slots).
void overlay_entry(u32 a0, u32 a1, u32 a2, u32 a3) {
    (void)a0; (void)a1; (void)a2; (void)a3;
    match_main();
}

// N64 0x800007D4: allocates `size` bytes from the heap (0x8016E000, 16-byte units). The first call clears the heap
// and makes it one free block that points at itself (header: next, units, 0, 0xBABEFACE). A request takes
// (size + 15) / 16 + 1 units (one for the header). Best fit: walks the circular free list from the block after the
// rover 0x800435F0 round to the rover itself, keeping the smallest block that fits (the first of equal sizes). An
// exact fit is unlinked (its next cleared); otherwise the tail of the block is cut off (its next = the block it was
// cut from). The header gets (0, 0xCAFE4ABE), the rover moves to the block before, the count 0x800A945C goes up.
// Returns the address after the header, or 0 when nothing fits.
u32 heap_alloc(u32 size) {
    u32 prev = mem_u32(A_HEAP_ROVER);
    if (prev == 0) {
        prev = A_HEAP;
        mem_zero(A_HEAP, HEAP_SIZE);
        mem_w32(A_HEAP + 0, A_HEAP);
        mem_w32(A_HEAP + 4, HEAP_SIZE / 16);
        mem_w32(A_HEAP_ROVER, A_HEAP);
        mem_w32(A_HEAP + 8, 0);
        mem_w32(A_HEAP + 12, MAGIC_FREE);
        mem_w32(A_HEAP_COUNT, 0);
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
        if (b == mem_u32(A_HEAP_ROVER))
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
    s32 count = mem_s32(A_HEAP_COUNT);
    mem_w32(b + 8, 0);
    mem_w32(b + 12, MAGIC_USED);
    mem_w32(A_HEAP_ROVER, prev);
    mem_w32(A_HEAP_COUNT, (u32)(count + 1));
    return b + 16;
}

// N64 0x8000093C: returns block `p` to the heap. Ignored unless p is nonzero, its header word +8 is 0 and +12 is
// 0xCAFE4ABE. Finds the free block it follows (K&R: from the rover, stopping where blk lies between p and p->next,
// or at the list's wrap point when blk lies past either end), merges with the next free block if adjacent (that one
// gets units 0, next 0, (0, 0xBABEBACA)), then with the previous one if adjacent (blk gets units 0, next 0 and
// 0xBABEBACA) or links in after it (blk gets 0xBABEFACE). The rover becomes the previous block; the count goes down.
void heap_free(u32 p) {
    if (p == 0)
        return;
    if (mem_u32(p - 8) != 0)
        return;
    u32 blk = p - 16;
    if (mem_u32(p - 4) != MAGIC_USED)
        return;
    u32 q = mem_u32(A_HEAP_ROVER);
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
        u32 nb = mem_u32(q);
        mem_w32(nb + 8, 0);
        mem_w32(nb + 12, MAGIC_MERGED);
    } else {
        mem_w32(blk, next);
    }
    u32 magic;
    u32 qu = mem_u32(q + 4);
    if (q + (qu << 4) == blk) {
        mem_w32(q + 4, qu + mem_u32(blk + 4));
        u32 bn = mem_u32(blk);
        mem_w32(blk + 4, 0);
        mem_w32(q, bn);
        magic = MAGIC_MERGED;
        mem_w32(blk, 0);
    } else {
        mem_w32(q, blk);
        magic = MAGIC_FREE;
    }
    mem_w32(blk + 8, 0);
    mem_w32(blk + 12, magic);
    s32 count = mem_s32(A_HEAP_COUNT);
    mem_w32(A_HEAP_ROVER, q);
    mem_w32(A_HEAP_COUNT, (u32)(count - 1));
}

// N64 0x80000A90: creates the scheduler at `sc` (osCreateScheduler, modified). Sets the retrace (1) and pre-NMI (4)
// message types, 0x8005D8D0 = sc, empties the client list and retrace count, clears the task flags 0x8005D8C0-C8 and
// the pre-NMI flag; the pre-NMI countdown 0x8005D8D6 = (25 PAL / 30 otherwise) / retrace - 3 (a division by 0 traps).
// Creates the interrupt queue (sc+64) and the six global queues (0x8005D448 graphics tasks, 0x8005D410 audio tasks,
// 0x8005D480 SP done, 0x8005D4B8 DP done, 0x8005D528 graphics retrace, 0x8005D4F0 audio done; 8 messages each), the
// VI manager (priority 254), sets VI mode `vi_mode` from osViModeTable, blacks the screen, routes the VI retrace
// (666, every `retrace` fields), pre-NMI (669), SP (667) and DP (668) events, and starts sched_vi_thread (id 4,
// priority 120, stack `stack`), sched_audio_thread (id 18, priority 110) and sched_gfx_thread (id 17, priority 100).
// `pri` is not read (the VI thread's priority is the constant 120).
void sched_create(u32 sc, u32 stack, s32 pri, u8 vi_mode, u8 retrace) {
    (void)pri;
    u32 tv = mem_u32(A_TV_TYPE);
    mem_w16(sc + 0, 1);
    mem_w32(A_SCHED_PTR, sc);
    mem_w32(sc + 608, 0);
    mem_w32(sc + 636, 0);
    mem_w16(sc + 32, 4);
    mem_w32(A_GFX_TASK_RUN, 0);
    mem_w32(A_AUDIO_TASK_RUN, 0);
    mem_w32(A_GFX_TASK_WAIT, 0);
    mem_w16(A_PRENMI, 0);
    mem_w16(A_PRENMI_WAIT, tv != 0 ? 30 : 25);
    s32 rate = (s32)mem_u16(A_PRENMI_WAIT);
    s32 div = (s32)retrace;  // the original traps (break) on 0
    mem_w16(A_PRENMI_WAIT, (u16)(rate / div - 3));
    osCreateMesgQueue(sc + 64, sc + 88, 8);
    osCreateMesgQueue(A_GFX_TASKQ, A_GFX_TASKQ + 24, 8);
    osCreateMesgQueue(A_AUDIO_TASKQ, A_AUDIO_TASKQ + 24, 8);
    osCreateMesgQueue(A_SP_DONEQ, A_SP_DONEQ + 24, 8);
    osCreateMesgQueue(A_DP_DONEQ, A_DP_DONEQ + 24, 8);
    osCreateMesgQueue(A_GFX_RETRACEQ, A_GFX_RETRACEQ + 24, 8);
    osCreateMesgQueue(A_AUDIO_DONEQ, A_AUDIO_DONEQ + 24, 8);
    osCreateViManager(254);
    osViSetMode(A_VI_MODES + (u32)vi_mode * 80);
    osViBlack(1);
    osViSetEvent(sc + 64, MSG_RETRACE, retrace);
    osSetEventMesg(OS_EVENT_PRENMI, sc + 64, MSG_PRENMI);
    osSetEventMesg(OS_EVENT_SP, A_SP_DONEQ, MSG_SP_DONE);
    osSetEventMesg(OS_EVENT_DP, A_DP_DONEQ, MSG_DP_DONE);
    osCreateThread(sc + 176, 4, 0x80000E3C /* sched_vi_thread */, sc, stack, 120);
    osStartThread(sc + 176);
    osCreateThread(A_AUDIO_THREAD, 18, 0x80000F98 /* sched_audio_thread */, A_AUDIO_TASKQ, A_AUDIO_STACK, 110);
    osStartThread(A_AUDIO_THREAD);
    osCreateThread(A_GFX_THREAD, 17, 0x800010F4 /* sched_gfx_thread */, A_AUDIO_TASKQ, A_AUDIO_TASKQ, 100);
    osStartThread(A_GFX_THREAD);
}

// N64 0x80000D38: links client record `client` (next +0, queue +4) at the head of sc's list (+608) with interrupts
// masked; after pre-NMI (0x8005D8D4 nonzero) it also sends the new client the pre-NMI message (sc+32) at once.
void sched_client_add(u32 sc, u32 client, u32 mq) {
    u32 mask = osSetIntMask(1);
    mem_w32(client + 4, mq);
    mem_w32(client + 0, mem_u32(sc + 608));
    mem_w32(sc + 608, client);
    if (mem_u16(A_PRENMI) != 0)
        osSendMesg(mq, sc + 32, OS_MESG_NOBLOCK);
    osSetIntMask(mask);
}

// N64 0x80000DB0: unlinks client record `client` from sc's list (+608) with interrupts masked; no-op if absent.
void sched_client_remove(u32 sc, u32 client) {
    u32 mask = osSetIntMask(1);
    u32 c = mem_u32(sc + 608);
    u32 prev = 0;
    while (c != 0) {
        if (c == client) {
            if (prev != 0)
                mem_w32(prev, mem_u32(c));
            else
                mem_w32(sc + 608, mem_u32(c));
            break;
        }
        prev = c;
        c = mem_u32(c);
    }
    osSetIntMask(mask);
}

// N64 0x80000E30: the audio task queue, 0x8005D410.
u32 sched_audio_queue() {
    return A_AUDIO_TASKQ;
}

// N64 0x80000E3C: the scheduler's VI thread (argument: the scheduler record). Waits on sc+64 (message into sp+16):
// - 666 retrace: counts it (+636); unless the countdown has run out (0x8005D8D4 bit 2), sends sc to every client's
//   queue (no block). Then, once pre-NMI has come (0x8005D8D4 nonzero): while the countdown (0x8005D8D6, read when
//   the thread starts) is nonzero it counts down; at zero it sets bit 2, osViSetYScale(1.0) and blacks the screen
//   (again on every later retrace). Either way it then calls 0x8003C3A0.
// - 669 pre-NMI: 0x8005D8D4 = 1 and every client gets the pre-NMI message (sc+32).
// - anything else: ignored.
void sched_vi_thread(u32 sc) {
    u32 wait = mem_u16(A_PRENMI_WAIT);  // s2
    const u32 slot = VI_SP + 16;
    for (;;) {
        osRecvMesg(sc + 64, slot, OS_MESG_BLOCK);
        u32 msg = mem_u32(slot);
        if (msg == MSG_RETRACE) {
            u32 count = mem_u32(sc + 636) + 1;
            u16 flags = mem_u16(A_PRENMI);
            mem_w32(sc + 636, count);
            if ((flags & 2) == 0) {
                for (u32 c = mem_u32(sc + 608); c != 0; c = mem_u32(c))
                    osSendMesg(mem_u32(c + 4), sc, OS_MESG_NOBLOCK);
            }
            u16 pn = mem_u16(A_PRENMI);
            if (pn == 0)
                continue;
            if ((wait & 0xFFFF) != 0) {
                wait -= 1;
            } else {
                mem_w16(A_PRENMI, (u16)(pn | 2));
                osViSetYScale(1.0f);
                osViBlack(1);
            }
            func_8003C3A0();
        } else if (msg == MSG_PRENMI) {
            u32 c = mem_u32(sc + 608);
            mem_w16(A_PRENMI, 1);
            for (; c != 0; c = mem_u32(c))
                osSendMesg(mem_u32(c + 4), sc + 32, OS_MESG_NOBLOCK);
        }
    }
}

// 0x80000F68 (main segment): not a function. The epilogue (frame 56, ra and s0-s5) left after sched_vi_thread's endless loop;
// nothing reaches it. Not decompiled.

// N64 0x80000F8C: the graphics task queue, 0x8005D448.
u32 sched_gfx_queue() {
    return A_GFX_TASKQ;
}

// N64 0x80000F98: the scheduler's audio thread. Takes a task from 0x8005D410 (into sp+16). Unless the pre-NMI
// countdown has run out (0x8005D8D4 bit 2): writes back the data cache; if a graphics task is on the RSP
// (0x8005D8C0) it yields it and waits for the SP (into sp+20): yielded -> 1 (resume it after), finished first -> 2
// (posts an SP-done wake-up to 0x8005D480 for the graphics thread; like the audio-done one, the message is the
// address sp+20, not 667). Runs the audio task (0x8005D8C4 = task while it runs), waits for
// its SP message, and if a graphics task is waiting on audio (0x8005D8C8) wakes it through 0x8005D4F0 (the message is
// the address sp+20). Then resumes or re-posts as above. Finally (also when dropped) sends the task's done message
// (+84) to its queue (+80). `arg` (0x8005D410) is not read.
void sched_audio_thread(u32 arg) {
    (void)arg;
    const u32 slot_task = AUDIO_SP + 16;
    const u32 slot_msg = AUDIO_SP + 20;
    for (;;) {
        osRecvMesg(A_AUDIO_TASKQ, slot_task, OS_MESG_BLOCK);
        if ((mem_u16(A_PRENMI) & 2) == 0) {
            s32 yielded = 0;
            func_800344C0();  // osWritebackDCacheAll
            u32 gfx = mem_u32(A_GFX_TASK_RUN);
            if (gfx != 0) {
                osSpTaskYield();
                yielded = 2;
                osRecvMesg(A_SP_DONEQ, slot_msg, OS_MESG_BLOCK);
                if (osSpTaskYielded(gfx + 16) != 0)
                    yielded = 1;
            }
            u32 task = mem_u32(slot_task);
            mem_w32(A_AUDIO_TASK_RUN, task);
            osSpTaskLoad(task + 16);
            osSpTaskStartGo(mem_u32(slot_task) + 16);
            osRecvMesg(A_SP_DONEQ, slot_msg, OS_MESG_BLOCK);
            u32 waiting = mem_u32(A_GFX_TASK_WAIT);
            mem_w32(A_AUDIO_TASK_RUN, 0);
            if (waiting != 0)
                osSendMesg(A_AUDIO_DONEQ, slot_msg, OS_MESG_BLOCK);
            if (yielded == 1) {
                osSpTaskLoad(gfx + 16);
                osSpTaskStartGo(gfx + 16);
            } else if (yielded == 2) {
                osSendMesg(A_SP_DONEQ, slot_msg, OS_MESG_BLOCK);
            }
        }
        u32 task = mem_u32(slot_task);
        osSendMesg(mem_u32(task + 80), mem_u32(task + 84), OS_MESG_BLOCK);
    }
}

// 0x800010D0 (main segment): not a function. The epilogue (frame 56) left after sched_audio_thread's endless loop. Not decompiled.

// N64 0x800010F4: the scheduler's graphics thread. Registers a client record in its own frame (sp+16) with queue
// 0x8005D528, then for each task from 0x8005D448 (into sp+24):
// - pre-NMI countdown run out (0x8005D8D4 bit 2): sends the task itself (not +84) to its done queue (+80).
// - otherwise: waits until its frame buffer (+12) is neither shown nor next; if an audio task is on the RSP
//   (0x8005D8C4) marks itself waiting (0x8005D8C8) and sleeps on 0x8005D4F0 (into sp+28); then, each with
//   interrupts masked, 0x8005D8C0 = task, runs it, waits for SP done, clears 0x8005D8C0; waits for DP done. If flag
//   0x40 (+8) is set: on the first swap ever (0x80043600) it sets the PAL Y scale 0.833 (osTvType 0 only), unblacks
//   the screen and clears 0x80043600; swaps to the task's frame buffer. Sends the done message (+84) to (+80).
// `arg` (0x8005D410) is not read.
void sched_gfx_thread(u32 arg) {
    (void)arg;
    const u32 client = GFX_SP + 16;
    const u32 slot_task = GFX_SP + 24;
    const u32 slot_msg = GFX_SP + 28;
    sched_client_add(mem_u32(A_SCHED_PTR), client, A_GFX_RETRACEQ);
    for (;;) {
        osRecvMesg(A_GFX_TASKQ, slot_task, OS_MESG_BLOCK);
        if ((mem_u16(A_PRENMI) & 2) != 0) {
            u32 task = mem_u32(slot_task);
            osSendMesg(mem_u32(task + 80), task, OS_MESG_BLOCK);
            continue;
        }
        sched_wait_framebuffer(mem_u32(slot_task));
        u32 mask = osSetIntMask(1);
        if (mem_u32(A_AUDIO_TASK_RUN) != 0) {
            mem_w32(A_GFX_TASK_WAIT, mem_u32(slot_task));
            osSetIntMask(mask);
            osRecvMesg(A_AUDIO_DONEQ, slot_msg, OS_MESG_BLOCK);
            mask = osSetIntMask(1);
            mem_w32(A_GFX_TASK_WAIT, 0);
        }
        osSetIntMask(mask);
        mask = osSetIntMask(1);
        mem_w32(A_GFX_TASK_RUN, mem_u32(slot_task));
        osSetIntMask(mask);
        osSpTaskLoad(mem_u32(slot_task) + 16);
        osSpTaskStartGo(mem_u32(slot_task) + 16);
        osRecvMesg(A_SP_DONEQ, slot_msg, OS_MESG_BLOCK);
        mask = osSetIntMask(1);
        mem_w32(A_GFX_TASK_RUN, 0);
        osSetIntMask(mask);
        osRecvMesg(A_DP_DONEQ, slot_msg, OS_MESG_BLOCK);
        if ((mem_u32(mem_u32(slot_task) + 8) & 0x40) != 0) {
            if (mem_u32(A_VI_FIRST) != 0) {
                if (mem_u32(A_TV_TYPE) == 0)
                    osViSetYScale(0.833f);  // 0x3F553F7D
                osViBlack(0);
                mem_w32(A_VI_FIRST, 0);
            }
            osViSwapBuffer(mem_u32(mem_u32(slot_task) + 12));
        }
        u32 task = mem_u32(slot_task);
        osSendMesg(mem_u32(task + 80), mem_u32(task + 84), OS_MESG_BLOCK);
    }
}

// 0x8000129C (main segment): not a function. The epilogue (frame 48) left after sched_gfx_thread's endless loop. Not decompiled.

// N64 0x800012B0: waits until task's frame buffer (+12) is free: drains the graphics retrace queue 0x8005D528 (no
// block, until it reports empty), then while the buffer is the one shown or the next one, waits for a retrace.
void sched_wait_framebuffer(u32 task) {
    u32 fb = mem_u32(task + 12);
    while (osRecvMesg(A_GFX_RETRACEQ, 0, OS_MESG_NOBLOCK) != -1) {
    }
    for (;;) {
        if (osViGetCurrentFramebuffer() != fb && osViGetNextFramebuffer() != fb)
            break;
        osRecvMesg(A_GFX_RETRACEQ, 0, OS_MESG_BLOCK);
    }
}

// N64 0x80001340: graphics set-up, once (0x80043614 == 1, then 0): copies ROM 0x57270-0x57310 (160 bytes) into a heap
// block (0x800BD94C); makes the graphics thread's queue 0x80060AA8 (16 messages) and registers it as a scheduler
// client (record 0x80060AA0); creates the graphics thread (id 3, entry 0x80003138, argument 0, stack 0x80060AA0,
// priority 70) and two one-message queues (0x80060B00, 0x80060B20), starts it; copies a VI mode by TV type (NTSC
// 0x80054990, MPAL 0x800549E0, else 0x80054A30) to 0x80060B40 and, with interrupts masked (0x80401), sets its width
// 480, xScale 768 and both fields' origin 960 (OSViMode +8 / +32 / +40 / +60); sets it, special features 0x6A (gamma
// off, gamma dither off, divot off, dither filter on), blacks the screen. Then two 12120-byte task buffers
// (0x8005D8E0; each with done queue 0x80060AA8 at +12080 and done message = its own +12088, a u16 2: the task record
// seems to sit at +12000), the 165600-byte display-record pool 0x80060B90 (cleared), and 0x80001A04. Every call
// clears the display counts 0x800619B0 / B2 / B4.
void gfx_thread_init() {
    u8 first = mem_u8(A_GFX_INIT);
    if (first == 1) {
        u32 len = 0x57310 - 0x57270;
        mem_w8(A_GFX_INIT, 0);
        u32 p = heap_alloc(len);
        mem_w32(A_GFX_ROMDATA, p);
        rom_dma(0x57270, p, (s32)len);
        osCreateMesgQueue(A_GFX_MQ, 0x80060AC0, 16);
        sched_add_client(A_GFX_CLIENT, A_GFX_MQ);
        osCreateThread(A_GFX_THREAD_T, 3, 0x80003138, 0, A_GFX_CLIENT, 70);
        osCreateMesgQueue(A_GFX_MQ2, 0x80060B18, 1);
        osCreateMesgQueue(A_GFX_MQ3, 0x80060B38, 1);
        osStartThread(A_GFX_THREAD_T);
        u32 tv = mem_u32(A_TV_TYPE);
        u32 src;
        if (tv == 1)
            src = 0x80054990;
        else if (tv == 2)
            src = 0x800549E0;
        else
            src = 0x80054A30;
        mem_copy(src, A_VI_MODE, 80);
        u32 mask = osSetIntMask(0x80401);
        mem_w32(A_VI_MODE + 8, 480);   // comRegs.width
        mem_w32(A_VI_MODE + 32, 768);  // comRegs.xScale
        mem_w32(A_VI_MODE + 40, 960);  // fldRegs[0].origin
        mem_w32(A_VI_MODE + 60, 960);  // fldRegs[1].origin
        osSetIntMask(mask);
        osViSetMode(A_VI_MODE);
        osViSetSpecialFeatures(106);
        osViBlack(1);
        for (u32 i = 0; i < 2; i++) {
            u32 t = heap_alloc(12120);
            mem_w32(A_GFX_TASKS + 4 * i, t);
            mem_w16(t + 12088, 2);
            mem_w32(t + 12080, A_GFX_MQ);
            mem_w32(t + 12084, mem_u32(A_GFX_TASKS + 4 * i) + 12088);
        }
        u32 pool = heap_alloc(0x286E0);
        mem_w32(A_DRAW_POOL, pool);
        mem_zero(pool, 0x286E0);
        tints_reset();
    }
    mem_w16(A_DRAW_POOL_N, 0);
    mem_w16(A_DRAW_LIST_N, 0);
    mem_w16(A_DRAW_N3, 0);
}

// N64 0x80001580: 0x80062BA8 = view x proj (mtx_mul). `cam` is not read.
void camera_viewproj_set(u32 cam, u32 proj, u32 view) {
    (void)cam;
    mtx_mul(view, proj, A_VIEWPROJ);
}

// N64 0x800015A4: stores perspNorm in the camera record (+4, u16).
void camera_persp_norm_set(u32 cam, u16 persp_norm) {
    mem_w16(cam + 4, persp_norm);
}

// N64 0x800015AC: empty in this build (called with the horizon colour and screen row).
void camera_horizon_nop(u32 cam, u8 horizon, u8 screen_y) {
    (void)cam; (void)horizon; (void)screen_y;
}

// N64 0x800015B4: initialises a render node: kind (+24, byte), +25 / +26 = 0, words +0..+20 = 0 (+20: the display
// record chain), a translation matrix (x, y, z) at +28 and identities at +92 and +156.
void node_init(u32 node, s32 kind, f32 x, f32 y, f32 z) {
    mem_w8(node + 24, (u8)kind);
    mem_w8(node + 25, 0);
    mem_w8(node + 26, 0);
    mem_w32(node + 0, 0);
    mem_w32(node + 4, 0);
    mem_w32(node + 8, 0);
    mem_w32(node + 12, 0);
    mem_w32(node + 16, 0);
    mem_w32(node + 20, 0);
    mtx_translate(node + 28, x, y, z);
    mtx_identity(node + 92);
    mtx_identity(node + 156);
}

// N64 0x8000161C: appends node's display record (+20) to the draw list 0x80060BA0 (count 0x800619B2) unless it is
// already there. No bound check.
void draw_list_add_unique(u32 node) {
    s32 n = mem_s16(A_DRAW_LIST_N);
    u32 rec = mem_u32(node + 20);
    if (n != 0) {
        u32 lim = (u32)n;
        u32 i = 0;
        u32 a = A_DRAW_LIST;
        do {
            u32 e = mem_u32(a);
            i++;
            if (e == rec)
                return;
            a += 4;
        } while (i < lim);
        n = mem_s16(A_DRAW_LIST_N);
    }
    mem_w32(A_DRAW_LIST + ((u32)n << 2), rec);
    mem_w16(A_DRAW_LIST_N, (u16)(n + 1));
}

// N64 0x80001684: gives the node a display record (+20; allocated if it has none), sets its layer (+27, byte), the
// record's next (+8) = 0, node (+4) and +52 = node +16, then 0x800018A4 on the node.
void node_attach_display(u32 node, s32 layer) {
    u32 rec = mem_u32(node + 20);
    if (rec == 0) {
        rec = draw_rec_alloc();
        mem_w32(node + 20, rec);
    }
    mem_w8(node + 27, (u8)layer);
    mem_w32(rec + 8, 0);
    mem_w32(rec + 4, node);
    mem_w32(rec + 52, mem_u32(node + 16));
    node_recs_centre(node);
}

// N64 0x800016E4: allocates a display record for `node` (+4) and appends it at the end of the node's chain (+20,
// linked by +8). The node must already have a record (no check). Returns the new record.
u32 node_display_append(u32 node) {
    u32 rec = draw_rec_alloc();
    mem_w32(rec + 4, node);
    u32 r = mem_u32(node + 20);
    while (mem_u32(r + 8) != 0)
        r = mem_u32(r + 8);
    mem_w32(r + 8, rec);
    return rec;
}

// N64 0x80001738: allocates a display record for `node` (+4) and puts it at the head of the node's chain (+20, next
// +8). Returns it.
u32 node_display_prepend(u32 node) {
    u32 rec = draw_rec_alloc();
    mem_w32(rec + 4, node);
    mem_w32(rec + 8, mem_u32(node + 20));
    mem_w32(node + 20, rec);
    return rec;
}

// N64 0x8000176C: takes the next 184-byte display record from the pool 0x80060B90 (index 0x800619B0, no bound
// check), clears +0 / +4 / +8, +36 / +40, the halves +44 / +46, +48 / +52, and returns it.
u32 draw_rec_alloc() {
    s32 i = mem_s16(A_DRAW_POOL_N);
    u32 rec = mem_u32(A_DRAW_POOL) + (u32)(i * 184);
    mem_w32(rec + 0, 0);
    mem_w32(rec + 4, 0);
    mem_w32(rec + 8, 0);
    mem_w32(rec + 36, 0);
    mem_w32(rec + 40, 0);
    mem_w16(rec + 44, 0);
    mem_w16(rec + 46, 0);
    mem_w32(rec + 48, 0);
    mem_w32(rec + 52, 0);
    mem_w16(A_DRAW_POOL_N, (u16)(i + 1));
    return rec;
}

}  // namespace nm
