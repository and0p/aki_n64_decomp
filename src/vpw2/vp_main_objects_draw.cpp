// vp_main_objects_draw.cpp: see README.md. Ported by difference from src/nomercy/nm_main_objects_draw.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x800E8CAC: at match end: drops the text layer's current list (0x80158900 = 0), releases the banner's text
// (0x801599DC) and the second record's text (0x801599EC) when there are any, then all texts (0x800097F4).
// No Mercy: weapon_models_free (0x80025B4C) is the wrong pairing: this is No Mercy's match_texts_free (0x800DBD10),
// with both results_text_free calls written inline. Nothing here frees a weapon model.
void weapon_models_free() {
    mem_w32(0x80158900, 0);  // the list built last frame (No Mercy's 0x801520C0)
    u32 text = mem_u32(0x801599DC);  // banner record +8: its text (No Mercy's 0x8015319C)
    if (text)
        func_80009278(text);  // text_release in No Mercy's terms (0x8000A1BC there)
    text = mem_u32(0x801599EC);  // second record +8: its text (No Mercy's 0x801531AC)
    if (text)
        func_80009278(text);
    func_800097F4();  // texts_free in No Mercy's terms
}

}  // namespace vpw2
