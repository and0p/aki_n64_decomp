# WCW/nWo Revenge (USA): the decompilation of the match overlay (ovl_b), written by difference from No Mercy's
# (README.md). Checked against the machine code only.
file(GLOB REVENGE_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
add_library(revenge_decomp STATIC ${REVENGE_SOURCES})
target_include_directories(revenge_decomp PUBLIC src)
if(NOT MSVC)
  # wf<T>() reads record fields that have no name yet through a cast
  target_compile_options(revenge_decomp PRIVATE -fno-strict-aliasing)
endif()

if(Python3_FOUND)
  add_test(NAME rv_globals_header COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_globals.py --game revenge --check)
  add_test(NAME rv_enums_header COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_enums.py --game revenge --check)
  add_test(NAME rv_state_ids COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_states.py --game revenge --check)
  # every decompiled function has its symbol-file name (tools/decomp/name_check.py)
  add_test(NAME rv_names COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/name_check.py --game revenge --check)
  # src/rv_states.cpp (state_handler) must be what tools/decomp/gen_wm_dispatch.py makes from g_state_handlers.
  add_test(NAME rv_states_dispatch COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_wm_dispatch.py --game revenge --check)
  set_tests_properties(rv_states_dispatch PROPERTIES SKIP_RETURN_CODE 77)
  # STATUS.md must be what tools/decomp/status_md.py makes from the symbol files and the C++ tree.
  add_test(NAME rv_status COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/status_md.py --game revenge --check)
endif()
