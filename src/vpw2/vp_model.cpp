// vp_model.cpp: see README.md. Ported by difference from src/nomercy/nm_model.cpp; checked against the
// machine code only.
#include "vp_funcs.h"

namespace vpw2 {

// N64 0x8014CFC0: a wrestler data buffer into the slot's attribute record (0x8009C3B0 + 60 x
// slot).
// No Mercy: slot_load_b (0x8013CB38). The records are 60 bytes apart (No Mercy 64).
void slot_load_b(s32 slot, u32 data) {
    wrestler_data_unpack(0x8009C3B0 + 60u * (u32)slot, data);
}

}  // namespace vpw2
