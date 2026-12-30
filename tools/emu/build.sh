#!/bin/sh
# Builds the headless emulator driver. Usage: build.sh [melonDS source dir] [output dir]
set -e
H=$(cd "$(dirname "$0")" && pwd); M=${1:-$H/../../build/melonDS}; O=${2:-$H/../../build/emu}
[ -d "$M" ] || git clone --depth 1 https://github.com/melonDS-emu/melonDS "$M"
cmake -S "$M" -B "$O/melon" -DCMAKE_BUILD_TYPE=Release -DBUILD_QT_SDL=OFF -DENABLE_JIT=OFF -DENABLE_OGLRENDERER=OFF -DENABLE_GDBSTUB=OFF -DENABLE_LTO_RELEASE=OFF -DENABLE_LTO=OFF >/dev/null
cmake --build "$O/melon" --target core -j"$(nproc)"
g++ -std=c++17 -O2 -fwrapv -I"$M/src" -I"$O/melon/src" "$H/driver.cpp" $(find "$O/melon" -name libcore.a) $(find "$O/melon" -name 'libteakra.a') -lpthread -o "$O/spoodemu"
echo "built $O/spoodemu"
