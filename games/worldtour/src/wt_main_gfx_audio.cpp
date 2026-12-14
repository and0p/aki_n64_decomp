// wt_main_gfx_audio.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_main_gfx_audio.cpp; checked against the
// machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x800033A0: hands `frame` to the graphics thread (0x80040FFC) and waits until the thread has taken it.
// No Mercy: gfx_sync (0x80003050). No difference found.
void gfx_sync(u32 frame) {
    mem_w32(0x80040FFC, frame);           // the frame handed to the gfx thread (No Mercy's A_GFX_FRAME)
    osSendMesg(0x80040FC0, 0, 1);         // the gfx thread's start queue (OS_MESG_BLOCK)
    osRecvMesg(0x80040FE0, 0, 1);         // its done queue
}

// N64 0x800033E8: gfx_sync with no frame: clears 0x80040FFC and does the start / done handshake.
// No Mercy: gfx_sync_reset (0x800030F4). No difference found.
void gfx_sync_reset() {
    mem_w32(0x80040FFC, 0);
    osSendMesg(0x80040FC0, 0, 1);
    osRecvMesg(0x80040FE0, 0, 1);
}

// N64 0x80003430: gfx_sync_reset wrapper.
// No Mercy: gfx_sync_end (0x800030D8). No difference found.
void gfx_sync_end() {
    gfx_sync_reset();
}

// N64 0x80004E8C: LZSS unpacker (4096-byte window, matches of 3-18 bytes). src: u32 output size, then the stream:
// a flag byte per 8 items (LSB first), bit set = a literal byte, clear = two bytes: a 12-bit window position (low
// byte, high nibble of the second byte; stored 18 ahead, i.e. the window starts at 0xFEE) and length - 3 (low
// nibble). Window positions before the output start give 0. The first min(size, 4096) output bytes are zeroed first.
// No Mercy: lzss_decode (0x80003D64). The size is unsigned here: min(size, 4096) and the end test (sltu) compare
// unsigned, where No Mercy's compare signed.
void lzss_decode(u32 src, u32 dst) {
    u32 size = mem_u32(src);
    src += 4;
    u32 clear = size < 4096u ? size : 4096u;
    for (s32 i = 0; i < (s32)clear; i++)  // blez: signed
        mem_w8(dst + (u32)i, 0);
    if (size == 0)
        return;
    u32 out = 0;    // v1: bytes written
    u32 flags = 0;  // a3: u16 flag shifter, bit 8 set while flag bits remain
    do {
        flags = (flags >> 1) & 0xFFFF;
        if (!(flags & 0x100)) {
            flags = (mem_u8(src) | 0xFF00u) & 0xFFFF;
            src++;
        }
        if (flags & 1) {
            mem_w8(dst + out, mem_u8(src));
            src++;
            out++;
        } else {
            u32 lo = mem_u8(src);
            u32 hi = mem_u8(src + 1);
            src += 2;
            s32 pos = (s32)((lo | ((hi & 0xF0) << 4)) + 18);
            s32 rel = (s32)((u32)pos & 0xFFF) - (s32)(out & 0xFFF);
            s32 len = (s32)(hi & 0xF) + 2;  // copies len + 1 bytes
            if (!(rel < 0))
                rel -= 4096;
            if (!(len < 0)) {
                s32 at = (s32)out + rel;  // t3, tested signed
                for (s32 k = 0; k != len + 1; k++) {
                    if (at < 0)
                        mem_w8(dst + out, 0);
                    else
                        mem_w8(dst + out, mem_u8(dst + (u32)at));
                    out++;
                    at++;
                }
            }
        }
    } while (out < size);
}

}  // namespace wt
