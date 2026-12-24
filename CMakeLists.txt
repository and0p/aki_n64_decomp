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

enable_testing()
# The checks are Python scripts over the symbol files, the generated headers and the IDA build's export;
# a check that needs the git-ignored IDA build skips (return code 77) when it is missing.
find_package(Python3 COMPONENTS Interpreter)

# One decompilation per game, each under games/<game>/ (its CMakeLists.txt builds the library and
# registers its checks). Turn a game off to build the others alone.
option(AKI_GAME_NOMERCY "WWF No Mercy (USA Rev 1)" ON)
option(AKI_GAME_WM2000 "WWF WrestleMania 2000 (USA V1.0)" ON)
option(AKI_GAME_REVENGE "WCW/nWo Revenge (USA)" ON)
option(AKI_GAME_WORLDTOUR "WCW vs. nWo: World Tour (USA)" ON)
option(AKI_GAME_VPW2 "Virtual Pro Wrestling 2: Oudou Keishou (Japan)" ON)

if(AKI_GAME_NOMERCY)
  add_subdirectory(games/nomercy)
endif()
if(AKI_GAME_WM2000)
  add_subdirectory(games/wm2000)
endif()
if(AKI_GAME_REVENGE)
  add_subdirectory(games/revenge)
endif()
if(AKI_GAME_WORLDTOUR)
  add_subdirectory(games/worldtour)
endif()
if(AKI_GAME_VPW2)
  add_subdirectory(games/vpw2)
endif()

# Cross-game: docs/concordance/concordance.json and CONCORDANCE.md must be what tools/sym/concordance.py
# makes from the symbol files, the decompilations' // N64 tags and the state / AI-mode line-ups.
if(Python3_FOUND)
  add_test(NAME symbols_concordance COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/sym/concordance.py --check)
  # The status table in README.md (and every games/*/STATUS.md) must be what tools/decomp/status_md.py makes.
  add_test(NAME readme_status COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/decomp/status_md.py --check)
endif()
