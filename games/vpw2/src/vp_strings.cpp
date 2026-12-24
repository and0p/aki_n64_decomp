// vp_strings.cpp: see README.md. Checked against the machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800F04B0: stores `id` at 0x8015D962 and, for id >= 0, looks it up with roster_theme_track; the s16 at 0x8015D960
// becomes the result + 19 when it is under 32 (unsigned 16-bit), -1 otherwise (and -1 for a negative id). Returns 1
// when that value is above 0.
s32 music_select(s16 id) {
    mem_w16(0x8015D962, (u16)id);
    s32 selected_track;
    if (id >= 0) {
        s32 track = roster_theme_track(id);
        mem_w16(A_MUSIC_SELECTED, (u16)track);  // overwritten below
        if ((u16)track < 32)
            selected_track = track + 19;
        else
            selected_track = -1;
    } else {
        selected_track = -1;
    }
    mem_w16(A_MUSIC_SELECTED, (u16)selected_track);
    return mem_s16(A_MUSIC_SELECTED) > 0;
}
}  // namespace vpw2
