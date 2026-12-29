# Copyright (c) 2026 Jeremy Simon Thornton, License: MIT
cmake_minimum_required(VERSION 3.10)

# Toolchain (DOS / I86 / wcl) comes from cmk.sh -D flags.
project(FXPLIB VERSION 0.0.0 LANGUAGES C)

# Build FXP.lib as well as TEST.exe: cmake -D MAKE_LIB=ON, or flip the default here
option(MAKE_LIB "Build FXP.lib, and link TEST.exe against it" OFF)

# Compiler options
# Reference: https://users.pja.edu.pl/~jms/qnx/help/watcom/compiler-tools/cpopts.html
add_compile_options(
    -0          # 8086/8088 instructions only
    -bt=dos     # Target DOS
    -ml         # Large memory model: MUST match every program linking this lib
    -za99       # C99 (partial in OW2)
    -zp1        # 1-byte struct packing: layouts are fixed for asm
    -ox         # Full optimisation (note: implies -s, no stack checks)
    -os         # Favour size
    -d2         # Full debug info
    -w2         # Warning level 2
    -zq         # Quiet
)

# Dependencies: none

# Headers are included as "FXP/fxp_*.h" from anywhere under src/
include_directories(${CMAKE_CURRENT_SOURCE_DIR})

# Versioning: written into the source tree, so a vendored copy of FXP/ carries it
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/../README.md.in
    ${CMAKE_CURRENT_SOURCE_DIR}/../README.md
    @ONLY
)
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/FXP/fxp_version.h.in
    ${CMAKE_CURRENT_SOURCE_DIR}/FXP/fxp_version.h
    @ONLY
)

# Sources
# Library code: FXP/*.c only; header-only parts need no entry
file(GLOB FXP_SOURCES
    CONFIGURE_DEPENDS
    FXP/*.c
)
# Test harness
file(GLOB TEST_SOURCES
    CONFIGURE_DEPENDS
    *.c
    TEST/*.c
)

if(MAKE_LIB)
    # FXP.lib from the library code; TEST.exe gets it only through the lib
    add_library(FXPLIB STATIC ${FXP_SOURCES})
    set_target_properties(FXPLIB PROPERTIES OUTPUT_NAME FXP)
    add_executable(TEST ${TEST_SOURCES})
    target_link_libraries(TEST PRIVATE FXPLIB)
else()
    # Everything compiled straight into TEST.exe
    add_executable(TEST ${TEST_SOURCES} ${FXP_SOURCES})
endif()
