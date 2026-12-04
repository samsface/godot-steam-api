cmake_minimum_required(VERSION 3.16)
project(steam_bridge LANGUAGES CXX)

# Build universal editor/export binaries on macOS, matching the template repo.
if(APPLE)
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
endif()

set(STEAM_SDK_PATH "lib/steam-sdk" CACHE STRING "Steam SDK path")

if(APPLE)
  find_library(STEAM_API NAMES steam_api libsteam_api
    PATHS "${STEAM_SDK_PATH}/redistributable_bin/osx" REQUIRED)
elseif(WIN32)
  find_library(STEAM_API NAMES steam_api64 steam_api
    PATHS "${STEAM_SDK_PATH}/redistributable_bin/win64" REQUIRED)
else()
  find_library(STEAM_API NAMES steam_api libsteam_api
    PATHS "${STEAM_SDK_PATH}/redistributable_bin/linux64" REQUIRED)
endif()

# Newer godot-cpp revisions require this explicitly. Godot 4.7 is the default
# target; override it with -DGODOTCPP_API_VERSION=4.x for another supported API.
set(GODOTCPP_API_VERSION "4.7" CACHE STRING "Godot API version for godot-cpp bindings")

# This needs to happen before adding godot-cpp: its install rules otherwise
# cause CMake to retain the Windows Program Files default in the cache.
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
  set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_LIST_DIR}/addons/steam_bridge" CACHE PATH "" FORCE)
endif()

if(MSVC)
  add_compile_options(/utf-8)
endif()

add_subdirectory(lib/godot-cpp)

add_library(steam_bridge SHARED
  src/register_types.cpp
  src/steam_api_gd.cpp
)

target_include_directories(steam_bridge PRIVATE ${STEAM_SDK_PATH}/public)
target_link_libraries(steam_bridge PRIVATE godot-cpp "${STEAM_API}")

if(UNIX AND NOT APPLE)
  target_link_libraries(steam_bridge PRIVATE dl)
  set(CMAKE_INSTALL_RPATH "$ORIGIN")
endif()

set_target_properties(steam_bridge PROPERTIES
  CXX_STANDARD 17
  CXX_STANDARD_REQUIRED ON
  CXX_EXTENSIONS OFF
)

install(TARGETS steam_bridge DESTINATION .)
