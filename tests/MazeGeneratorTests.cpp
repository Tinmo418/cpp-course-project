#include "tests/TestFramework.h"
#include "src/map/MazeGenerator.h"

#include <queue>
#include <set>

namespace {

bool hasPathToExit(const maze::MazeMap &map) {
    std::queue<maze::GridPos> frontier;
    std::set<std::pair<int, int>> visited;
    frontier.push(map.start());
    visited.insert({map.start().row, map.start().col});

    while (!frontier.empty()) {
        const auto current = frontier.front();
        frontier.pop();

        if (current == map.exit()) {
            return true;
        }

        for (const auto &next : map.neighbors(current)) {
            const auto key = std::make_pair(next.row, next.col);
            if (visited.count(key) == 0 && map.isWalkable(next)) {
                visited.insert(key);
                frontier.push(next);
            }
        }
    }

    return false;
}

int countDeadEnds(const maze::MazeMap &map) {
    int total = 0;
    for (const auto &cell : map.walkableCells()) {
        if (cell == map.exit()) {
            continue;
        }

        int walkableNeighbors = 0;
        for (const auto &neighbor : map.neighbors(cell)) {
            if (map.isWalkable(neighbor)) {
                ++walkableNeighbors;
            }
        }

        if (walkableNeighbors <= 1) {
            ++total;
        }
    }
    return total;
}

}  // namespace

TEST_CASE(MazeGeneratorCreatesReachableMap) {
    auto map = maze::MazeGenerator::generate(21, 21, 42);

    ASSERT_TRUE(map.rows() == 21, "rows should be preserved");
    ASSERT_TRUE(map.cols() == 21, "cols should be preserved");
    ASSERT_TRUE(map.isWalkable(map.start()), "start should be walkable");
    ASSERT_TRUE(map.isWalkable(map.exit()), "exit should be walkable");
    ASSERT_TRUE(hasPathToExit(map), "start and exit should be connected");
}

TEST_CASE(MazeGeneratorReducesDeadEndsForChaseGameplay) {
    auto map = maze::MazeGenerator::generate(31, 31, 31415);
    const int walkableCount = static_cast<int>(map.walkableCells().size());
    const int deadEndCount = countDeadEnds(map);

    ASSERT_TRUE(walkableCount > 0, "map should contain walkable cells");
    ASSERT_TRUE(deadEndCount <= walkableCount / 7, "maze should not be dominated by dead ends");
}
