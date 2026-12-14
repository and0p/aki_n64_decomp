# Virtual Pro Wrestling 2: Oudou Keishou (Japan): the decompilation of the match overlay (ovl_d), written by
# difference from No Mercy's (README.md). Checked against the machine code only.
file(GLOB VPW2_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
add_library(vpw2_decomp STATIC ${VPW2_SOURCES})
target_include_directories(vpw2_decomp PUBLIC src)
if(NOT MSVC)
  # wf<T>() reads record fields that have no name yet through a cast
  target_compile_options(vpw2_decomp PRIVATE -fno-strict-aliasing)
endif()

if(Python3_FOUND)
  add_test(NAME vp_globals_header COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_globals.py --game vpw2 --check)
  add_test(NAME vp_enums_header COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_enums.py --game vpw2 --check)
  # STATUS.md must be what tools/decomp/status_md.py makes from the symbol files and the C++ tree.
  add_test(NAME vp_status COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/status_md.py --game vpw2 --check)
endif()
