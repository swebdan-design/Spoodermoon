#!/bin/sh
# Builds and runs the host-side tests and traversal bots.
set -e
cd "$(dirname "$0")/.."; mkdir -p build/host; rm -f build/host/tests build/host/bots
[ -f generated/city_data.cpp ] || python3 tools/build_assets.py city
SRC="source/core/trig.cpp source/world/world.cpp source/traversal/*.cpp source/camera/camera.cpp generated/city_data.cpp"
EXTRA=""; [ -f source/missions/game.cpp ] && EXTRA="-DHAVE_GAME source/missions/*.cpp source/save/savedata.cpp tools/physics_testing/test_game.cpp"
g++ -std=c++20 -O2 -Wall -fsanitize=undefined,address -fwrapv -Isource -Igenerated $SRC $EXTRA tools/physics_testing/tests.cpp -o build/host/tests &
g++ -std=c++20 -O2 -Wall -Wno-misleading-indentation -fwrapv -Isource -Igenerated $SRC tools/physics_testing/bots.cpp -o build/host/bots & wait
R=0; build/host/tests || R=1
build/host/bots "$@"; exit $R
