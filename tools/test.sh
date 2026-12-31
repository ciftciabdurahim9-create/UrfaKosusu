#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/logic-tests
cxx="${CXX:-g++}"
flags=(-std=c++17 -O2 -Wall -Wextra -Werror -Isrc)
objects=()
for source in src/game/{GameLogic,Character,Camera,Hud,SaveData,Catalog,FrameLimiter}.cpp src/world/UrfaWorld.cpp src/render/Pbr.cpp src/asset/{Json,Glb}.cpp src/platform/Storage.cpp src/ui/{Font,Menu}.cpp; do
  object="build/logic-tests/$(basename "$source" .cpp).o"
  "$cxx" "${flags[@]}" -c "$source" -o "$object"
  objects+=("$object")
done
for test in tests/*_test.cpp; do
  name="$(basename "$test" .cpp)"
  "$cxx" "${flags[@]}" -DURFA_FIXTURE_DIR='"tests/fixtures"' "$test" "${objects[@]}" -o "build/logic-tests/$name"
  "build/logic-tests/$name"
done
"$cxx" "${flags[@]}" -Itools/sdl_stub -fsyntax-only src/main.cpp src/render/Renderer.cpp src/audio/AudioManager.cpp
