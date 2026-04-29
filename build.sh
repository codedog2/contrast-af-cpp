#!/usr/bin/env bash
# Quick POSIX build using g++ or clang++.
# Output: build/af_select

set -euo pipefail
mkdir -p build

CXX=${CXX:-g++}
EXTRA_FLAGS=""
case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*) EXTRA_FLAGS="-static-libgcc -static-libstdc++" ;;
esac

"${CXX}" -std=c++17 -O2 -Wall -Wextra -Wpedantic \
    ${EXTRA_FLAGS} \
    src/main.cpp src/image.cpp src/sharpness.cpp \
    -I third_party -I src \
    -o build/af_select

echo "Built build/af_select"
