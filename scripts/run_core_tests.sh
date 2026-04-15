#!/bin/zsh
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="$ROOT_DIR/build/tests"

mkdir -p "$BUILD_DIR"

/usr/bin/clang++ -std=c++17 -Wall -Wextra -pedantic \
  -I"$ROOT_DIR" \
  "$ROOT_DIR/tests/TestMain.cpp" \
  "$ROOT_DIR/tests/MazeGeneratorTests.cpp" \
  "$ROOT_DIR/tests/GameSessionTests.cpp" \
  "$ROOT_DIR/tests/PathfinderTests.cpp" \
  "$ROOT_DIR/tests/RepositoriesTests.cpp" \
  "$ROOT_DIR/src/map/MazeMap.cpp" \
  "$ROOT_DIR/src/map/MazeGenerator.cpp" \
  "$ROOT_DIR/src/entities/Actor.cpp" \
  "$ROOT_DIR/src/entities/Player.cpp" \
  "$ROOT_DIR/src/entities/Enemy.cpp" \
  "$ROOT_DIR/src/entities/Item.cpp" \
  "$ROOT_DIR/src/game/GameSession.cpp" \
  "$ROOT_DIR/src/寻路代码/Pathfinder.cpp" \
  "$ROOT_DIR/src/data/Repositories.cpp" \
  -o "$BUILD_DIR/core_tests"

"$BUILD_DIR/core_tests"
