cmake_minimum_required(VERSION 3.16)
project(steam_bridge LANGUAGES CXX)

# Build universal editor/export binaries on macOS, matching the template repo.
if(APPLE)
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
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

# Steamworks is proprietary and deliberately not bundled with this repository.
# Download it from Steamworks and point this cache variable at the SDK root.
set(STEAM_SDK_PATH "${CMAKE_CURRENT_LIST_DIR}/lib/steam-sdk" CACHE PATH "Path to the Steamworks SDK")
find_path(STEAMWORKS_INCLUDE_DIR steam/steam_api.h
  PATHS "${STEAM_SDK_PATH}/public"
  REQUIRED)

if(APPLE)
  find_library(STEAM_API_LIBRARY NAMES steam_api libsteam_api
    PATHS "${STEAM_SDK_PATH}/redistributable_bin/osx" REQUIRED)
  set(STEAM_RUNTIME_FILE "${STEAM_SDK_PATH}/redistributable_bin/osx/libsteam_api.dylib")
elseif(WIN32)
  find_library(STEAM_API_LIBRARY NAMES steam_api64 steam_api
    PATHS "${STEAM_SDK_PATH}/redistributable_bin/win64" REQUIRED)
  set(STEAM_RUNTIME_FILE "${STEAM_SDK_PATH}/redistributable_bin/win64/steam_api64.dll")
else()
  find_library(STEAM_API_LIBRARY NAMES steam_api libsteam_api
    PATHS "${STEAM_SDK_PATH}/redistributable_bin/linux64" REQUIRED)
  set(STEAM_RUNTIME_FILE "${STEAM_SDK_PATH}/redistributable_bin/linux64/libsteam_api.so")
endif()

add_library(steam_bridge SHARED
  src/register_types.cpp
  src/steam_api_gd.cpp
)

target_include_directories(steam_bridge PRIVATE "${STEAMWORKS_INCLUDE_DIR}")
target_link_libraries(steam_bridge PRIVATE godot-cpp "${STEAM_API_LIBRARY}")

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
# Installed beside the extension for editor/debug loading; ignored by Git.
install(FILES "${STEAM_RUNTIME_FILE}" DESTINATION .)
