# WWF WrestleMania 2000 (USA V1.0): the decompilation of the match overlay (ovl_d), written by difference from
# No Mercy's (README.md). Checked against the machine code only.
file(GLOB WM2000_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
add_library(wm2000_decomp STATIC ${WM2000_SOURCES})
target_include_directories(wm2000_decomp PUBLIC src)
if(NOT MSVC)
  # wf<T>() reads record fields that have no name yet through a cast
  target_compile_options(wm2000_decomp PRIVATE -fno-strict-aliasing)
endif()

if(Python3_FOUND)
  add_test(NAME wm_globals_header COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_globals.py --game wm2000 --check)
  add_test(NAME wm_enums_header COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_enums.py --game wm2000 --check)
  add_test(NAME wm_state_ids COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_states.py --game wm2000 --check)
  # every decompiled function has its symbol-file name (tools/decomp/name_check.py)
  add_test(NAME wm_names COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/name_check.py --game wm2000 --check)
  # src/wm_states.cpp (state_handler) must be what tools/decomp/gen_wm_dispatch.py makes from g_state_handlers.
  add_test(NAME wm_states_dispatch COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_wm_dispatch.py --check)
  set_tests_properties(wm_states_dispatch PROPERTIES SKIP_RETURN_CODE 77)
  # STATUS.md must be what tools/decomp/status_md.py makes from the symbol files and the C++ tree.
  add_test(NAME wm_status COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/status_md.py --game wm2000 --check)
endif()
