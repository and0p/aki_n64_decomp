# WCW vs. nWo: World Tour (USA): the decompilation of the match overlay (ovl_b), written by difference from
# Revenge's (README.md). Checked against the machine code only.
file(GLOB WORLDTOUR_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
add_library(worldtour_decomp STATIC ${WORLDTOUR_SOURCES})
target_include_directories(worldtour_decomp PUBLIC src)
if(NOT MSVC)
  # wf<T>() reads record fields that have no name yet through a cast
  target_compile_options(worldtour_decomp PRIVATE -fno-strict-aliasing)
endif()

if(Python3_FOUND)
  add_test(NAME wt_globals_header COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_globals.py --game worldtour --check)
  add_test(NAME wt_enums_header COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_enums.py --game worldtour --check)
  add_test(NAME wt_state_ids COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_states.py --game worldtour --check)
  # every decompiled function has its symbol-file name (tools/decomp/name_check.py)
  add_test(NAME wt_names COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/name_check.py --game worldtour --check)
  # src/wt_states.cpp (state_handler) must be what tools/decomp/gen_wm_dispatch.py makes from g_state_handlers.
  add_test(NAME wt_states_dispatch COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_wm_dispatch.py --game worldtour --check)
  set_tests_properties(wt_states_dispatch PROPERTIES SKIP_RETURN_CODE 77)
  # STATUS.md must be what tools/decomp/status_md.py makes from the symbol files and the C++ tree.
  add_test(NAME wt_status COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/status_md.py --game worldtour --check)
endif()
