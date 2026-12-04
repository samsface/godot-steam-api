#!/usr/bin/env bash
set -euo pipefail

mkdir -p work
cmake -S . -B work/build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PWD/work/install/lib"
cmake --build work/build --config Release --target install

case "$(uname -s)" in
  Linux*) strip work/install/lib/*.so ;;
  Darwin*) strip -x work/install/lib/*.dylib ;;
esac
