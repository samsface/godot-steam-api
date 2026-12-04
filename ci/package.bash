#!/usr/bin/env bash
set -euo pipefail

artifacts_dir="${1:?artifact directory is required}"
mkdir -p addons/steam_bridge

find "$artifacts_dir" -type f \( -name '*.so' -o -name '*.dll' -o -name '*.dylib' \) \
  -exec cp {} addons/steam_bridge/ \;
