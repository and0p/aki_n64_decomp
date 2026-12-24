# WWF No Mercy (USA Rev 1): the decompilation of the match overlay (ovl_e) and the main-segment code it uses.
# The other overlays' files (nm_ovla_*, nm_ovlc_*: menus, story) are read but not built yet.
file(GLOB NOMERCY_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
list(FILTER NOMERCY_SOURCES EXCLUDE REGEX "nm_ovl[ac]_")
add_library(nomercy_decomp STATIC ${NOMERCY_SOURCES})
target_include_directories(nomercy_decomp PUBLIC src)

if(Python3_FOUND)
  # The static checks: the state / AI-mode / animation setters against the machine code, the IDA function
  # bounds and the prototypes (tools/decomp/static_checks.py). Fails on a hard finding that is not in
  # tools/decomp/static_checks_baseline.txt; skipped without the IDA build's image and export.
  add_test(NAME static_checks COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/static_checks.py --gate)
  set_tests_properties(static_checks PROPERTIES SKIP_RETURN_CODE 77)
  # src/nm_globals.h and src/nm_enums.h must be what the generators make from symbols/.
  add_test(NAME nm_globals_header COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_globals.py --game nomercy --check)
  # replays/symbols.csv, decomp-dj's symbol map, must be what tools/decomp/gen_dj_symbols.py makes from symbols/.
  add_test(NAME nm_dj_symbols COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_dj_symbols.py --game nomercy --check)
  add_test(NAME nm_enums_header COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_enums.py --game nomercy --check)
  add_test(NAME nm_state_ids COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/gen_states.py --game nomercy --check)
  # every decompiled function has its symbol-file name (tools/decomp/name_check.py)
  add_test(NAME nm_names COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/name_check.py --game nomercy --check)
  # STATUS.md must be what tools/decomp/status_md.py makes from the symbol files and the C++ tree.
  add_test(NAME nm_status COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/status_md.py --game nomercy --check)
endif()
