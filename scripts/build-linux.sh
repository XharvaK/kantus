#!/usr/bin/env bash
# Linux build of Kantus (GCC, Ninja). Mirrors scripts/build.ps1.
# usage: scripts/build-linux.sh [--reconfigure] [--extra-cmake-option <arg>]
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="$ROOT/build-linux"
CONFIG="RelWithDebInfo"
RECONFIGURE=0
EXTRA_OPTIONS=()

while [ $# -gt 0 ]; do
    case "$1" in
        --reconfigure) RECONFIGURE=1 ;;
        --config) CONFIG="$2"; shift ;;
        --extra-cmake-option) EXTRA_OPTIONS+=("$2"); shift ;;
        *) echo "unknown argument: $1" >&2; exit 2 ;;
    esac
    shift
done

need_configure=$RECONFIGURE
if [ ! -f "$BUILD_DIR/CMakeCache.txt" ]; then
    need_configure=1
elif ! grep -q "^CMAKE_BUILD_TYPE:STRING=$CONFIG$" "$BUILD_DIR/CMakeCache.txt"; then
    need_configure=1
fi

if [ "$need_configure" -eq 1 ]; then
    echo "Configuring Kantus ($CONFIG)..."
    cmake -S "$ROOT" -B "$BUILD_DIR" -G Ninja \
        -DCMAKE_BUILD_TYPE="$CONFIG" \
        -DCMAKE_C_COMPILER_LAUNCHER=ccache \
        -DCMAKE_CXX_COMPILER_LAUNCHER=ccache \
        "${EXTRA_OPTIONS[@]}"
fi

echo "Building Kantus ($CONFIG)..."
cmake --build "$BUILD_DIR" --parallel
echo "Build succeeded."
