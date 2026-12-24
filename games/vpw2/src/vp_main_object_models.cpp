// vp_main_object_models.cpp: see README.md. Checked against the machine code only.
#include "vp_funcs.h"
#include "vp_libultra.h"

namespace vpw2 {

// N64 0x800218AC: frees what arena_props_build (vp_hud_bars.cpp, really the arena props) built: the seven scenery objects
// (scenery_object_free, each display-list slot zeroed after), the four vertex rings 0x80089350 (vtx_ring_free), the four
// meshes 0x800893E0 with their pools 0x80089470 (mesh_free, gfx_pool_free), the four textures 0x80089420
// (tex_file_free), the 26 effect frames 0x80088F00 and the two texture pairs 0x80089820 / 0x80089828
// (ptr_pair_free). The render nodes are left alone. Like No Mercy's arena_props_free (0x80024AE4), with no
// context-2/3 models and the effect frames freed after the textures (No Mercy: before the vertex rings).
void arena_props_free() {
    scenery_object_free(0x80087638, mem_u32(0x800873A0), 2);
    mem_w32(0x800873A0, 0);
    scenery_object_free(0x80087598, mem_u32(0x8008739C), 2);
    mem_w32(0x8008739C, 0);
    scenery_object_free(0x800873B8, mem_u32(0x800873A4), 3);
    mem_w32(0x800873A4, 0);
    scenery_object_free(0x80087458, mem_u32(0x800873A8), 3);
    mem_w32(0x800873A8, 0);
    scenery_object_free(0x80087600, mem_u32(0x80087394), 1);
    mem_w32(0x80087394, 0);
    scenery_object_free(0x80087530, mem_u32(0x80087390), 2);
    mem_w32(0x80087390, 0);
    scenery_object_free(0x800874F8, mem_u32(0x80087398), 1);
    mem_w32(0x80087398, 0);

    for (u32 i = 0; i < 4; i++)
        vtx_ring_free(0x80089350 + 36 * i);  // vertex rings
    for (u32 i = 0; i < 4; i++) {
        mesh_free(0x800893E0 + 16 * i);
        gfx_pool_free(0x80089470 + 16 * i);
    }
    for (u32 i = 0; i < 4; i++)
        tex_file_free(0x80089420 + 20 * i);
    for (u32 i = 0; i < 26; i++)
        ptr_pair_free(0x80088F00 + 8 * i);  // effect frames
    ptr_pair_free(0x80089820);
    ptr_pair_free(0x80089828);
}
}  // namespace vpw2
