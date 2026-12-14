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
  # STATUS.md must be what tools/decomp/status_md.py makes from the symbol files and the C++ tree.
  add_test(NAME rv_status COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/status_md.py --game revenge --check)
endif()
