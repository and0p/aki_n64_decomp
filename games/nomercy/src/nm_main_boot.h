// Main segment 0x80000400-0x800017D0: boot (entry stub, boot thread, idle thread), ROM DMA and overlay loading, the
// heap, the scheduler (a modified libultra sched: VI / audio / graphics threads), the graphics set-up, and the
// render-node / display-record helpers. Static decomp, not yet run against a recording.
#pragma once
#include "nm_funcs.h"

namespace nm {

void entry_point(u32 a0);                                              // 0x80000400 (hand-written asm)
void boot_main(u32 arg);                                               // 0x80000460 (0x80000450-5C are nops)
void idle_thread(u32 arg);                                             // 0x800004D0: never returns
void sched_add_client(u32 client, u32 mq);                             // 0x80000590
void sched_remove_client(u32 client);                                  // 0x800005BC
void sched_gfx_task_send(u32 task);                                    // 0x800005E0
u32 sched_frame_count();                                               // 0x80000614
u32 sched_get();                                                       // 0x80000620
void rom_dma(u32 rom, u32 dst, s32 len);                               // 0x8000062C
void dma_chunk_set(s32 mode);                                          // 0x8000071C
void overlay_load(u32 rom_start, u32 rom_end, u32 ram, u32 text_start, u32 text_end, u32 data_start, u32 data_end,
                  u32 bss_start, u32 bss_end);                         // 0x8000073C
void overlay_entry(u32 a0, u32 a1, u32 a2, u32 a3);                    // 0x800007AC
u32 heap_alloc(u32 size);                                              // 0x800007D4: 0 when nothing fits
void heap_free(u32 p);                                                 // 0x8000093C
void sched_create(u32 sc, u32 stack, s32 pri, u8 vi_mode, u8 retrace); // 0x80000A90 (pri unused)
void sched_client_add(u32 sc, u32 client, u32 mq);                     // 0x80000D38
void sched_client_remove(u32 sc, u32 client);                          // 0x80000DB0
u32 sched_audio_queue();                                               // 0x80000E30
void sched_vi_thread(u32 sc);                                          // 0x80000E3C: never returns
u32 sched_gfx_queue();                                                 // 0x80000F8C
void sched_audio_thread(u32 arg);                                      // 0x80000F98: never returns
void sched_gfx_thread(u32 arg);                                        // 0x800010F4: never returns
void sched_wait_framebuffer(u32 task);                                 // 0x800012B0
void gfx_thread_init();                                                // 0x80001340 (the old stub took an s32 it never read)
void camera_viewproj_set(u32 cam, u32 proj, u32 view);                 // 0x80001580 (cam unused)
void camera_persp_norm_set(u32 cam, u16 persp_norm);                   // 0x800015A4
void camera_horizon_nop(u32 cam, u8 horizon, u8 screen_y);             // 0x800015AC: empty in this build
void node_init(u32 node, s32 kind, f32 x, f32 y, f32 z);               // 0x800015B4
void draw_list_add_unique(u32 node);                                   // 0x8000161C
void node_attach_display(u32 node, s32 layer);                         // 0x80001684
u32 node_display_append(u32 node);                                     // 0x800016E4
u32 node_display_prepend(u32 node);                                    // 0x80001738
u32 draw_rec_alloc();                                                  // 0x8000176C

}  // namespace nm
