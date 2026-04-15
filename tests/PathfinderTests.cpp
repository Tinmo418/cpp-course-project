#include "tests/TestFramework.h"
#include "src/map/MazeMap.h"
#include "src/寻路代码/Pathfinder.h"

namespace {

maze::MazeMap makeSimpleMaze() {
    maze::MazeMap map(5, 5);
    for (int row = 0; row < 5; ++row) {
        for (int col = 0; col < 5; ++col) {
            map.setCell({row, col}, maze::CellType::Wall);
        }
    }

    map.setStart({1, 1});
    map.setCell({1, 2}, maze::CellType::Floor);
    map.setCell({1, 3}, maze::CellType::Floor);
    map.setCell({2, 3}, maze::CellType::Floor);
    map.setExit({3, 3});
    return map;
}

}  // namespace

TEST_CASE(PathfinderFindsNextStepTowardTarget) {
    const auto map = makeSimpleMaze();
    const auto next = pathfinding::nextStepToward(map, {1, 1}, {3, 3});

    ASSERT_EQ(next.row, 1, "pathfinder should stay on the shortest corridor row first");
    ASSERT_EQ(next.col, 2, "pathfinder should return the first BFS step toward the goal");
}

TEST_CASE(PathfinderComputesPathDistanceAndHandlesBlockedTargets) {
    const auto map = makeSimpleMaze();

    ASSERT_EQ(pathfinding::pathDistanceBetween(map, {1, 1}, {3, 3}), 4, "path distance should match corridor length");
    ASSERT_EQ(pathfinding::pathDistanceBetween(map, {1, 1}, {0, 0}), -1, "blocked targets should report unreachable");
}
