#!/usr/bin/env bash
set -euo pipefail

# Override with STEAM_SDK_PATH=/absolute/path/to/steamworks_sdk if needed.
godot_api_version="${GODOTCPP_API_VERSION:-4.7}"
addon_install_path="$PWD/addons/steam_bridge"

cmake -S . -B work \
  -DCMAKE_BUILD_TYPE=Release \
  -DGODOTCPP_API_VERSION="$godot_api_version" \
  -DCMAKE_INSTALL_PREFIX="$addon_install_path"
cmake --build work --config Release --target install
