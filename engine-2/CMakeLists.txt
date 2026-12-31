cmake_minimum_required(VERSION 3.16)
project(engine2 C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(ENGINE_AVX2 "Compile with AVX2 (vectorizes the NNUE)" ON)
# AVX-512 (AVX512F + AVX512BW): the NNUE 64 units a step instead of 32,
# same moves (same bench). About 9% more nodes/s on a Xeon with AVX-512.
# Off by default: the binary would not run on CPUs without it (most AMD
# before Zen 4, Intel desktop chips from 12th generation).
option(ENGINE_AVX512 "Compile with AVX-512 (needs a CPU with AVX512BW)" OFF)

# Link-time optimization (inlining across source files): about 2% faster,
# same moves (same bench). ENGINE_LTO=OFF builds without it.
option(ENGINE_LTO "Link-time optimization" ON)
if(ENGINE_LTO)
  include(CheckIPOSupported)
  check_ipo_supported(RESULT ipo_ok OUTPUT ipo_msg LANGUAGES C CXX)
  if(ipo_ok)
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)
  else()
    message(STATUS "LTO not supported here: ${ipo_msg}")
  endif()
endif()

# Flags shared by every target.
add_library(engine2_options INTERFACE)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(engine2_options INTERFACE -Wall -Wextra -Wshadow)
  # The NNUE's float layers (src/nnue.cpp) must round the same in every
  # build: no fused multiply-adds where one build has them and another not.
  target_compile_options(engine2_options INTERFACE -ffp-contract=off)
  if(ENGINE_AVX2)
    target_compile_options(engine2_options INTERFACE -mavx2 -mpopcnt -mbmi)
  endif()
  if(ENGINE_AVX512)
    target_compile_options(engine2_options INTERFACE -mavx2 -mpopcnt -mbmi -mavx512f -mavx512bw)
  endif()
  if(WIN32)
    # MinGW: link the runtime in so engine2.exe runs without extra DLLs.
    target_link_options(engine2_options INTERFACE -static)
  endif()
endif()

# Profile-Guided Optimization (GCC/Clang): build with -DENGINE_PGO=GEN, run
# `engine2 bench`, then rebuild with -DENGINE_PGO=USE. Produces a standard
# universal AVX2 binary with better branch layout and inlining.
set(ENGINE_PGO "OFF" CACHE STRING "Profile-Guided Optimization mode: OFF, GEN, USE")
set(ENGINE_PGO_DIR "${CMAKE_CURRENT_BINARY_DIR}/pgo-data" CACHE PATH "Directory for PGO profile data")
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  if(ENGINE_PGO STREQUAL "GEN")
    target_compile_options(engine2_options INTERFACE "-fprofile-generate=${ENGINE_PGO_DIR}")
    target_link_options(engine2_options INTERFACE "-fprofile-generate=${ENGINE_PGO_DIR}")
  elseif(ENGINE_PGO STREQUAL "USE")
    target_compile_options(engine2_options INTERFACE "-fprofile-use=${ENGINE_PGO_DIR}" -fprofile-correction)
    target_link_options(engine2_options INTERFACE "-fprofile-use=${ENGINE_PGO_DIR}")
  endif()
endif()

# Hidden units per side of the NNUE (src/accumulator.h); empty keeps the
# source's default. The built-in network must have this size.
set(ENGINE_NNUE_HIDDEN "" CACHE STRING "NNUE hidden units per side (empty: the default in src/accumulator.h)")
if(ENGINE_NNUE_HIDDEN)
  target_compile_definitions(engine2_options INTERFACE NNUE_HIDDEN=${ENGINE_NNUE_HIDDEN})
endif()

# Tuning build: the search parameters in src/tune.h become UCI options
# (for scripts/tune/spsa.py). Off for normal builds, where they are constants.
option(ENGINE_TUNE "Expose the search parameters as UCI options, for tuning" OFF)
if(ENGINE_TUNE)
  target_compile_definitions(engine2_options INTERFACE ENGINE_TUNE)
endif()

# The NNUE network built into the engine (nets/, see src/nnue.h). Empty uses
# the current release default so reused build dirs pick up new nets cleanly.
set(ENGINE_NET "" CACHE FILEPATH "Override NNUE network built into the engine (empty: current release net)")
if(ENGINE_NET)
  set(ENGINE_NET_EFFECTIVE "${ENGINE_NET}")
else()
  set(ENGINE_NET_EFFECTIVE "${CMAKE_CURRENT_SOURCE_DIR}/nets/engine-8.15.nnue")
endif()
set(DEFAULT_NET_CPP ${CMAKE_CURRENT_BINARY_DIR}/default_net.cpp)
add_custom_command(
  OUTPUT ${DEFAULT_NET_CPP}
  COMMAND ${CMAKE_COMMAND} -DNET=${ENGINE_NET_EFFECTIVE} -DOUT=${DEFAULT_NET_CPP} -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_net.cmake
  DEPENDS ${ENGINE_NET_EFFECTIVE} ${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_net.cmake
  COMMENT "Embedding the NNUE network")

add_library(engine2_core STATIC
  src/bench.cpp
  src/bitboard.cpp
  src/datagen.cpp
  src/position.cpp
  src/movegen.cpp
  src/movepick.cpp
  src/nnue.cpp
  src/evaluate.cpp
  src/search.cpp
  src/syzygy.cpp
  src/fathom/tbprobe.c
  src/tt.cpp
  src/uci.cpp
  ${DEFAULT_NET_CPP})
target_include_directories(engine2_core PUBLIC src)
# Syzygy tablebases through Fathom (src/fathom, third-party, MIT): built
# as it is, without our warnings; the WebAssembly build leaves it out.
target_compile_definitions(engine2_core PUBLIC ENGINE_SYZYGY)
target_include_directories(engine2_core PRIVATE src/fathom)
set_source_files_properties(src/fathom/tbprobe.c PROPERTIES COMPILE_OPTIONS "-w")
find_package(Threads REQUIRED)
target_link_libraries(engine2_core PUBLIC engine2_options Threads::Threads)

add_executable(engine2 src/main.cpp)
target_link_libraries(engine2 PRIVATE engine2_core)

enable_testing()
add_executable(perft_test tests/perft_test.cpp)
target_link_libraries(perft_test PRIVATE engine2_core)
add_test(NAME perft COMMAND perft_test)

add_executable(position_test tests/position_test.cpp)
target_link_libraries(position_test PRIVATE engine2_core)
add_test(NAME position COMMAND position_test)

add_executable(see_test tests/see_test.cpp)
target_link_libraries(see_test PRIVATE engine2_core)
add_test(NAME see COMMAND see_test)

add_executable(movepick_test tests/movepick_test.cpp)
target_link_libraries(movepick_test PRIVATE engine2_core)
add_test(NAME movepick COMMAND movepick_test)

add_executable(nnue_test tests/nnue_test.cpp)
target_link_libraries(nnue_test PRIVATE engine2_core)
add_test(NAME nnue COMMAND nnue_test)

add_executable(search_test tests/search_test.cpp)
target_link_libraries(search_test PRIVATE engine2_core)
add_test(NAME search COMMAND search_test ${CMAKE_CURRENT_SOURCE_DIR}/tests/eval_reference.tsv)

# Drives the real binary over UCI the way a GUI does. Needs Python 3.
find_package(Python3 COMPONENTS Interpreter)
if(Python3_FOUND)
  add_test(NAME uci COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/tests/uci_test.py $<TARGET_FILE:engine2>)
endif()
