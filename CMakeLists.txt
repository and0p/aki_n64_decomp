cmake_minimum_required(VERSION 3.20)
project(aki LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Frame-exact floats: no fused multiply-add, no fast-math, SSE (not x87) on x86.
if(MSVC)
  add_compile_options(/fp:precise /W3)
else()
  add_compile_options(-ffp-contract=off -fno-fast-math -Wall -Wextra -Wno-unused-parameter)
  if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86|AMD64|i.86")
    add_compile_options(-msse2 -mfpmath=sse)
  endif()
  if(NOT EMSCRIPTEN)
    add_compile_options(-fno-exceptions -fno-rtti)
  endif()
endif()

# WWF No Mercy: the faithful decompilation of the match overlay (the oracle for the port).
add_library(nomercy_decomp STATIC
  src/nomercy/nm_ai.cpp
  src/nomercy/nm_aerial.cpp
  src/nomercy/nm_ladder.cpp
  src/nomercy/nm_counter.cpp
  src/nomercy/nm_hud.cpp
  src/nomercy/nm_strings.cpp
  src/nomercy/nm_uncategorized.cpp
  src/nomercy/nm_anim.cpp
  src/nomercy/nm_bounds.cpp
  src/nomercy/nm_down.cpp
  src/nomercy/nm_frame.cpp
  src/nomercy/nm_grapple.cpp
  src/nomercy/nm_hold.cpp
  src/nomercy/nm_host.cpp
  src/nomercy/nm_math.cpp
  src/nomercy/nm_model.cpp
  src/nomercy/nm_object.cpp
  src/nomercy/nm_replay_rec.cpp
  src/nomercy/nm_rng.cpp
  src/nomercy/nm_run.cpp
  src/nomercy/nm_stand.cpp
  src/nomercy/nm_state.cpp
  src/nomercy/nm_strike.cpp
  src/nomercy/nm_tag.cpp
  src/nomercy/nm_states.cpp
  src/nomercy/nm_todo.cpp
  src/nomercy/nm_walk.cpp
  src/nomercy/nm_wrestler.cpp
  src/nomercy/nm_match.cpp
  src/nomercy/nm_pause.cpp
  src/nomercy/nm_results.cpp
  src/nomercy/nm_hud_draw.cpp
  src/nomercy/nm_hud_bars.cpp
  src/nomercy/nm_hud_panels.cpp
  src/nomercy/nm_hud_layout.cpp
  src/nomercy/nm_camera.cpp
  src/nomercy/nm_camera_frame.cpp
  src/nomercy/nm_camera_preset.cpp
  src/nomercy/nm_main_unported.cpp
  src/nomercy/nm_main_anim_setup.cpp
  src/nomercy/nm_main_appearance.cpp
  src/nomercy/nm_main_arena.cpp
  src/nomercy/nm_main_arena_fx.cpp
  src/nomercy/nm_main_attires.cpp
  src/nomercy/nm_main_backstage.cpp
  src/nomercy/nm_main_boot.cpp
  src/nomercy/nm_main_cam_material.cpp
  src/nomercy/nm_main_gfx_audio.cpp
  src/nomercy/nm_main_hands_sfx.cpp
  src/nomercy/nm_main_mesh_tex.cpp
  src/nomercy/nm_main_model_nodes.cpp
  src/nomercy/nm_main_model_tex.cpp
  src/nomercy/nm_main_models.cpp
  src/nomercy/nm_main_music.cpp
  src/nomercy/nm_main_object_fx.cpp
  src/nomercy/nm_main_object_models.cpp
  src/nomercy/nm_main_objects_draw.cpp
  src/nomercy/nm_main_pads.cpp
  src/nomercy/nm_main_props.cpp
  src/nomercy/nm_main_ring.cpp
  src/nomercy/nm_main_ropes.cpp
  src/nomercy/nm_main_save.cpp
  src/nomercy/nm_main_scene.cpp
  src/nomercy/nm_main_scenery.cpp
  src/nomercy/nm_main_texdl.cpp
  src/nomercy/nm_main_text.cpp
  src/nomercy/nm_main_text_objects.cpp
  src/nomercy/nm_main_textures.cpp
  src/nomercy/nm_main_wrestler_data.cpp
  src/nomercy/nm_libultra.cpp
)
target_include_directories(nomercy_decomp PUBLIC src/nomercy)

# Virtual Pro Wrestling 2: the decompilation of its match overlay, written by difference from No Mercy's
# (src/vpw2/README.md). Checked against the machine code only; nothing links it yet.
file(GLOB VPW2_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/vpw2/*.cpp)
add_library(vpw2_decomp STATIC ${VPW2_SOURCES})
target_include_directories(vpw2_decomp PUBLIC src/vpw2)
if(NOT MSVC)
  # wf<T>() reads record fields that have no name yet through a cast
  target_compile_options(vpw2_decomp PRIVATE -fno-strict-aliasing)
endif()

# WCW/nWo Revenge: the decompilation of its match overlay (ovl_b), written by difference from No Mercy's
# (src/revenge/README.md). Checked against the machine code only; nothing links it yet.
file(GLOB REVENGE_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/revenge/*.cpp)
add_library(revenge_decomp STATIC ${REVENGE_SOURCES})
target_include_directories(revenge_decomp PUBLIC src/revenge)
if(NOT MSVC)
  # wf<T>() reads record fields that have no name yet through a cast
  target_compile_options(revenge_decomp PRIVATE -fno-strict-aliasing)
endif()

# WCW vs. nWo: World Tour: the decompilation of its match overlay (ovl_b), written by difference from Revenge's
# (src/wt/README.md). Checked against the machine code only; nothing links it yet.
file(GLOB WT_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/wt/*.cpp)
add_library(wt_decomp STATIC ${WT_SOURCES})
target_include_directories(wt_decomp PUBLIC src/wt)
if(NOT MSVC)
  # wf<T>() reads record fields that have no name yet through a cast
  target_compile_options(wt_decomp PRIVATE -fno-strict-aliasing)
endif()

# WWF WrestleMania 2000: the decompilation of its match overlay (ovl_d), written by difference from No Mercy's
# (src/wm2000/README.md). Checked against the machine code only; wm_replay links it (the harness:
# _re_docs/individual_games/wwf_wrestlemania_2000/harness_plan.md).
# The host boundary (WM2000_BOUNDARY: the library stubs and the main segment's host stubs, each stopping at
# WM_UNPORTED) is kept out of the shared objects, so a host links its own instead: wm2000_decomp takes the stubs,
# wm_replay takes src/tools/wm_replay_host.cpp.
file(GLOB WM2000_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/wm2000/*.cpp)
set(WM2000_BOUNDARY ${CMAKE_SOURCE_DIR}/src/wm2000/wm_libultra.cpp ${CMAKE_SOURCE_DIR}/src/wm2000/wm_main_unported.cpp)
list(REMOVE_ITEM WM2000_SOURCES ${WM2000_BOUNDARY})
add_library(wm2000_core OBJECT ${WM2000_SOURCES})
target_include_directories(wm2000_core PUBLIC src/wm2000)
if(NOT MSVC)
  # wf<T>() reads record fields that have no name yet through a cast
  target_compile_options(wm2000_core PRIVATE -fno-strict-aliasing)
endif()
add_library(wm2000_decomp STATIC $<TARGET_OBJECTS:wm2000_core> ${WM2000_BOUNDARY})
target_include_directories(wm2000_decomp PUBLIC src/wm2000)

add_executable(nm_replay src/tools/nm_replay.cpp)
target_link_libraries(nm_replay PRIVATE nomercy_decomp)

# wm_replay: WrestleMania 2000's nm_replay (src/tools/wm_replay.cpp), with the replay's host boundary.
add_executable(wm_replay src/tools/wm_replay.cpp src/tools/wm_replay_host.cpp $<TARGET_OBJECTS:wm2000_core>)
target_include_directories(wm_replay PRIVATE src/wm2000)
# The harness's checks that need no recording (state import / export, the replay's library calls, the trace files).
add_executable(wm_harness_test src/tools/wm_harness_test.cpp src/tools/wm_replay_host.cpp $<TARGET_OBJECTS:wm2000_core>)
target_include_directories(wm_harness_test PRIVATE src/wm2000)

enable_testing()
# The golden traces are ROM-derived and live in _tools/traces (git-ignored); the test is skipped
# when the trace is missing. Record it with tools/trace/record.py.
find_package(Python3 COMPONENTS Interpreter)
# nm_fncall calls single ported functions on a trace's RAM snapshots, for tools/decomp/fn_compare.py (which
# runs the original machine code on the same snapshots). Its function table is generated from the
# `// N64 0x...` functions at build time (tools/decomp/fncall_table.py), so it follows the sources.
if(Python3_FOUND)
  file(GLOB NM_PORT_SOURCES ${CMAKE_SOURCE_DIR}/src/nomercy/*.cpp)
  add_custom_command(
    OUTPUT ${CMAKE_BINARY_DIR}/fncall/nm_fncall_table.inc
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/fncall_table.py --out ${CMAKE_BINARY_DIR}/fncall/nm_fncall_table.inc
    DEPENDS ${NM_PORT_SOURCES} ${CMAKE_SOURCE_DIR}/tools/decomp/fncall_table.py
    COMMENT "nm_fncall's function table")
  add_executable(nm_fncall src/tools/nm_fncall.cpp ${CMAKE_BINARY_DIR}/fncall/nm_fncall_table.inc)
  target_include_directories(nm_fncall PRIVATE ${CMAKE_BINARY_DIR}/fncall)
  target_link_libraries(nm_fncall PRIVATE nomercy_decomp)
endif()
# The animations stream from the ROM (never committed): the replay reads it with --rom.
set(NM_ROM "${CMAKE_SOURCE_DIR}/_roms/WWF No Mercy (USA) (Rev A).z64" CACHE FILEPATH "WWF No Mercy USA Rev 1 ROM")
# One test per trace and mode; a missing trace skips its tests (record it with tools/trace/record.py
# from tools/trace/scripts/<name>.json).
set(NM_TRACES nm_walk_run nm_strikes nm_grapples nm_lockup_moves nm_pin_move nm_cover nm_count3 nm_match_end)
if(Python3_FOUND)
  foreach(trace ${NM_TRACES})
    foreach(mode step free)
      add_test(NAME ${trace}_${mode}
        COMMAND ${CMAKE_COMMAND} -DREPLAY=$<TARGET_FILE:nm_replay> -DPYTHON=${Python3_EXECUTABLE}
                -DTRACE=${CMAKE_SOURCE_DIR}/_tools/traces/${trace}.akt -DROM=${NM_ROM} -DMODE=${mode}
                -DOUT=${CMAKE_BINARY_DIR}/${trace}_${mode}.akt
                -DDIFF=${CMAKE_SOURCE_DIR}/tools/trace/diff.py -P ${CMAKE_SOURCE_DIR}/tools/trace/replay_test.cmake)
      set_tests_properties(${trace}_${mode} PROPERTIES SKIP_RETURN_CODE 77)
    endforeach()
  endforeach()
  # The static checks: the state / AI-mode / animation setters of the port against the machine code, the IDA
  # function bounds and the prototypes (tools/decomp/static_checks.py). Fails on a hard finding that is not in
  # tools/decomp/static_checks_baseline.txt; skipped without the IDA build's image and export.
  add_test(NAME static_checks COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/static_checks.py --gate)
  set_tests_properties(static_checks PROPERTIES SKIP_RETURN_CODE 77)
  # src/nomercy/nm_globals.h must be what tools/decomp/gen_globals.py makes from the symbol files.
  add_test(NAME nm_globals_header COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_globals.py --check)
  # The same for src/nomercy/nm_enums.h and _re_docs/symbols/nomercy/enums.toml (tools/decomp/gen_enums.py).
  add_test(NAME nm_enums_header COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_enums.py --check)
  # The same for VPW2: src/vpw2/vp_globals.h from _re_docs/symbols/vpw2/*.toml.
  add_test(NAME vp_globals_header COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_globals.py --game vpw2 --check)
  add_test(NAME vp_enums_header COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_enums.py --game vpw2 --check)
  add_test(NAME rv_globals_header COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_globals.py --game revenge --check)
  add_test(NAME rv_enums_header COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_enums.py --game revenge --check)
  # The same for World Tour: src/wt/wt_globals.h and wt_enums.h from _re_docs/symbols/wcw/.
  add_test(NAME wt_globals_header COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_globals.py --game wcw --check)
  add_test(NAME wt_enums_header COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_enums.py --game wcw --check)
  # The same for WrestleMania 2000: src/wm2000/wm_globals.h and wm_enums.h from _re_docs/symbols/wm2000/.
  add_test(NAME wm_globals_header COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_globals.py --game wm2000 --check)
  add_test(NAME wm_enums_header COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_enums.py --game wm2000 --check)
  # _re_docs/symbols/concordance.json and CONCORDANCE.md must be what tools/sym/concordance.py makes from the
  # symbol files, the decompilation's // N64 tags and the state / AI-mode line-ups.
  add_test(NAME symbols_concordance COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/sym/concordance.py --check)
  # src/wm2000/wm_states.cpp (state_handler) must be what tools/trace/gen_wm_dispatch.py makes from g_state_handlers.
  add_test(NAME wm_states_dispatch COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/trace/gen_wm_dispatch.py --check)
endif()
add_test(NAME wm_harness_test COMMAND wm_harness_test ${CMAKE_BINARY_DIR})
# WrestleMania 2000's replay tests, as No Mercy's: one per trace and mode, skipped while the trace is missing (none is
# recorded yet: _re_docs/individual_games/wwf_wrestlemania_2000/harness_plan.md). Add a trace's name to WM_TRACES
# once tools/trace/scripts/<name>.json and its save state exist.
set(WM_ROM "${CMAKE_SOURCE_DIR}/_roms/WWF WrestleMania 2000 (U) (V1.2).z64" CACHE FILEPATH "WWF WrestleMania 2000 USA V1.2 ROM")
set(WM_TRACES "")
if(Python3_FOUND)
  foreach(trace ${WM_TRACES})
    foreach(mode step free)
      add_test(NAME ${trace}_${mode}
        COMMAND ${CMAKE_COMMAND} -DREPLAY=$<TARGET_FILE:wm_replay> -DPYTHON=${Python3_EXECUTABLE}
                -DTRACE=${CMAKE_SOURCE_DIR}/_tools/traces/${trace}.akt -DROM=${WM_ROM} -DMODE=${mode}
                -DOUT=${CMAKE_BINARY_DIR}/${trace}_${mode}.akt
                -DDIFF=${CMAKE_SOURCE_DIR}/tools/trace/diff.py -P ${CMAKE_SOURCE_DIR}/tools/trace/replay_test.cmake)
      set_tests_properties(${trace}_${mode} PROPERTIES SKIP_RETURN_CODE 77)
    endforeach()
  endforeach()
endif()
