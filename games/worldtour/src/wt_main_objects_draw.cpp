// wt_main_objects_draw.cpp: see README.md. Checked against the machine code only.
#include "wt_funcs.h"
#include "wt_libultra.h"

namespace wt {

// N64 0x80091D14: frees the four weapon display lists and their parts (built by weapon_models_build) and clears
// their pointers.
// Revenge: object_models_free (0x8001211C).
void weapon_models_free() {
    scenery_object_free(A_OBJ_TYPE0_PARTS, mem_u32(A_OBJ_TYPE0_LIST), 2);
    mem_w32(A_OBJ_TYPE0_LIST, 0);
    scenery_object_free(A_OBJ_TYPE1_PARTS, mem_u32(A_OBJ_TYPE1_LIST), 2);
    mem_w32(A_OBJ_TYPE1_LIST, 0);
    scenery_object_free(A_OBJ_TYPE2_PARTS, mem_u32(A_OBJ_TYPE2_LIST), 3);
    mem_w32(A_OBJ_TYPE2_LIST, 0);
    scenery_object_free(A_OBJ_TYPE3_PARTS, mem_u32(A_OBJ_TYPE3_LIST), 3);
    mem_w32(A_OBJ_TYPE3_LIST, 0);
}
}  // namespace wt
