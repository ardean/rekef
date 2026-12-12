# rekef - ReXGlue Recompiled Project
#
# The SDK package provides rexglue_project and the rexglue_setup_* functions.

cmake_minimum_required(VERSION 3.25)
project(rekef LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (REXSDK_DIR)
  add_subdirectory("${REXSDK_DIR}" rexglue-sdk)
else ()
  find_package(rexglue 0.14.0 REQUIRED CONFIG)
endif ()
rexglue_project(rekef OUTPUT_DIR generated/default)

# Host sources. src/main.cpp stays on the executable.
set(REKEF_HOST_SOURCES src/dlc.cpp src/rekef_hooks.cpp src/settings_menu.cpp)

# OBJECT and never STATIC, an archive drops the REX_EXPORT symbols.
add_library(rekef_common OBJECT ${REKEF_HOST_SOURCES})
rexglue_setup_host_library(rekef_common)

if (WIN32)
  add_executable(rekef WIN32 src/main.cpp)
else ()
  add_executable(rekef src/main.cpp)
endif ()

rexglue_setup_target(rekef)
target_link_libraries(rekef PRIVATE rekef_common)

# Builds the patched menu files from the stock game files (./setup runs it).
find_package(BZip2 REQUIRED)
add_executable(rekef-patch tools/rekef_patch.cpp)
target_link_libraries(rekef-patch PRIVATE BZip2::BZip2)
