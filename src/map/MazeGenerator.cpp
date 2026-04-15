#include "src/map/MazeGenerator.h"

#include <algorithm>
#include <array>
#include <queue>
#include <random>
#include <vector>

namespace maze {
namespace {

GridPos farthestReachableCell(const MazeMap &map, const GridPos &start) {
    std::queue<GridPos> frontier;
    std::vector<int> distance(static_cast<std::size_t>(map.rows() * map.cols()), -1);

    auto indexOf = [&map](const GridPos &pos) {
        return pos.row * map.cols() + pos.col;
    };

    frontier.push(start);
    distance[static_cast<std::size_t>(indexOf(start))] = 0;
    GridPos best = start;

    while (!frontier.empty()) {
        GridPos current = frontier.front();
        frontier.pop();

        if (distance[static_cast<std::size_t>(indexOf(current))] >
            distance[static_cast<std::size_t>(indexOf(best))]) {
            best = current;
        }

        for (const auto &next : map.neighbors(current)) {
            auto &nextDistance = distance[static_cast<std::size_t>(indexOf(next))];
            if (map.isWalkable(next) && nextDistance < 0) {
                nextDistance = distance[static_cast<std::size_t>(indexOf(current))] + 1;
                frontier.push(next);
            }
        }
    }

    return best;
}

int walkableNeighborCount(const MazeMap &map, const GridPos &cell) {
    int total = 0;
    for (const auto &neighbor : map.neighbors(cell)) {
        if (map.isWalkable(neighbor)) {
            ++total;
        }
    }
    return total;
}

int countDeadEnds(const MazeMap &map) {
    int total = 0;
    for (const auto &cell : map.walkableCells()) {
        if (cell == map.exit()) {
            continue;
        }
        if (walkableNeighborCount(map, cell) <= 1) {
            ++total;
        }
    }
    return total;
}

void addLoopOpenings(MazeMap &map, std::mt19937 &rng) {
    std::vector<GridPos> candidates;
    for (int row = 1; row < map.rows() - 1; ++row) {
        for (int col = 1; col < map.cols() - 1; ++col) {
            GridPos pos{row, col};
            if (map.cellAt(pos) != CellType::Wall) {
                continue;
            }

            const bool vertical = map.isWalkable(row - 1, col) && map.isWalkable(row + 1, col);
            const bool horizontal = map.isWalkable(row, col - 1) && map.isWalkable(row, col + 1);
            if (vertical || horizontal) {
                candidates.push_back(pos);
            }
        }
    }

    std::shuffle(candidates.begin(), candidates.end(), rng);
    const int targetLoops = std::min<int>(static_cast<int>(candidates.size()), std::max(6, (map.rows() * map.cols()) / 18));
    for (int index = 0; index < targetLoops; ++index) {
        map.setCell(candidates[static_cast<std::size_t>(index)], CellType::Floor);
    }
}

void reduceDeadEnds(MazeMap &map, std::mt19937 &rng) {
    const std::array<GridPos, 4> directions = {{{-1, 0}, {1, 0}, {0, -1}, {0, 1}}};
    const int targetDeadEnds = std::max(6, static_cast<int>(map.walkableCells().size() / 8));

    bool changed = true;
    while (changed && countDeadEnds(map) > targetDeadEnds) {
        changed = false;
        auto walkable = map.walkableCells();
        std::shuffle(walkable.begin(), walkable.end(), rng);

        for (const auto &cell : walkable) {
            if (cell == map.start() || cell == map.exit() || walkableNeighborCount(map, cell) > 1) {
                continue;
            }

            std::array<GridPos, 4> shuffledDirections = directions;
            std::shuffle(shuffledDirections.begin(), shuffledDirections.end(), rng);

            for (const auto &direction : shuffledDirections) {
                GridPos wall{cell.row + direction.row, cell.col + direction.col};
                GridPos beyond{cell.row + direction.row * 2, cell.col + direction.col * 2};

                if (!map.inBounds(wall) || !map.inBounds(beyond)) {
                    continue;
                }
                if (map.cellAt(wall) != CellType::Wall) {
                    continue;
                }
                if (!map.isWalkable(beyond)) {
                    continue;
                }

                map.setCell(wall, CellType::Floor);
                changed = true;
                break;
            }
        }
    }
}

}  // namespace

MazeMap MazeGenerator::generate(int rows, int cols, unsigned seed) {
    rows = std::max(rows | 1, 5);
    cols = std::max(cols | 1, 5);

    MazeMap map(rows, cols);
    std::mt19937 rng(seed);
    std::vector<GridPos> stack;
    GridPos start{1, 1};

    map.setStart(start);
    stack.push_back(start);

    const GridPos offsets[] = {{-2, 0}, {2, 0}, {0, -2}, {0, 2}};

    while (!stack.empty()) {
        const GridPos current = stack.back();
        std::vector<GridPos> candidates;

        for (const auto &offset : offsets) {
            GridPos next{current.row + offset.row, current.col + offset.col};
            if (next.row > 0 && next.row < rows - 1 && next.col > 0 && next.col < cols - 1 &&
                map.cellAt(next) == CellType::Wall) {
                candidates.push_back(next);
            }
        }

        if (candidates.empty()) {
            stack.pop_back();
            continue;
        }

        std::shuffle(candidates.begin(), candidates.end(), rng);
        const GridPos chosen = candidates.front();
        const GridPos between{(current.row + chosen.row) / 2, (current.col + chosen.col) / 2};

        map.setCell(between, CellType::Floor);
        map.setCell(chosen, CellType::Floor);
        stack.push_back(chosen);
    }

    addLoopOpenings(map, rng);
    reduceDeadEnds(map, rng);
    map.setExit(farthestReachableCell(map, start));
    return map;
}

}  // namespace maze
