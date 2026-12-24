// wt_strings.cpp: see README.md. Decompiled by difference from games/revenge/src/rv_strings.cpp; checked against the
// machine code only.
#include "wt_funcs.h"

namespace wt {

// N64 0x8002718C: strcpy in RDRAM; returns the address of the terminator written.
// No Mercy: str_copy (0x80007F94). No difference found.
u32 str_copy(u32 to, u32 from) {
    for (;;) {
        u8 c = mem_u8(from++);
        mem_w8(to, c);
        if (!c)
            return to;
        to++;
    }
}

// N64 0x800271EC: copies the marked parts of a string: only the characters between '<' and '>' or between '{' and
// '}' are copied (the markers themselves are dropped); a byte with bit 7 set starts a two-byte (EUC-JP) character
// that is copied or skipped whole. No terminator is written. Returns the address after the last byte written.
// No Mercy: attire_ptr (0x8000B4B8). Not the same function (pairing wrong): No Mercy's returns an attire record of a
// wrestler; this one is a markup filter over a name string.
// - the copy flag starts off; '<' / '{' turn it on, '>' / '}' turn it off;
// - any other byte is copied while the flag is on; a lead byte (bit 7) takes its second byte with it.
// Revenge: func_80028BB8 (0x80028BB8).
u32 str_copy_marked(u32 to, u32 from) {
    u8 c = mem_u8(from);
    bool copying = false;
    while (c != 0) {
        if (c == '<' || c == '{') {
            copying = true;
            from += 1;
        } else if (c == '>' || c == '}') {
            copying = false;
            from += 1;
        } else if (!(c & 0x80)) {
            if (copying) {
                mem_w8(to, c);
                to += 1;
            }
            from += 1;
        } else {
            if (copying) {
                mem_w8(to, c);
                mem_w8(to + 1, mem_u8(from + 1));  // ? second byte read even if it is the terminator
                to += 2;
            }
            from += 2;  // ? skips past the terminator if the lead byte is the string's last byte
        }
        c = mem_u8(from);
    }
    return to;
}

}  // namespace wt
