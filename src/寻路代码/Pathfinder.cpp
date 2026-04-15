#include "src/寻路代码/Pathfinder.h"

#include <queue>
#include <unordered_map>

namespace pathfinding {
namespace {

int keyFor(const maze::MazeMap &map, const maze::GridPos &pos) {
    return pos.row * map.cols() + pos.col;
}

}  // namespace

std::vector<int> distanceFrom(const maze::MazeMap &map, const maze::GridPos &origin) {
    std::vector<int> distance(static_cast<std::size_t>(map.rows() * map.cols()), -1);
    std::queue<maze::GridPos> frontier;

    frontier.push(origin);
    distance[static_cast<std::size_t>(keyFor(map, origin))] = 0;

    while (!frontier.empty()) {
        const auto current = frontier.front();
        frontier.pop();

        for (const auto &next : map.neighbors(current)) {
            auto &nextDistance = distance[static_cast<std::size_t>(keyFor(map, next))];
            if (!map.isWalkable(next) || nextDistance >= 0) {
                continue;
            }
            nextDistance = distance[static_cast<std::size_t>(keyFor(map, current))] + 1;
            frontier.push(next);
        }
    }

    return distance;
}

int pathDistanceBetween(const maze::MazeMap &map, const maze::GridPos &start, const maze::GridPos &goal) {
    const auto distance = distanceFrom(map, start);
    return distance[static_cast<std::size_t>(keyFor(map, goal))];
}

maze::GridPos nextStepToward(const maze::MazeMap &map, const maze::GridPos &start, const maze::GridPos &goal) {
    if (start == goal) {
        return start;
    }

    std::queue<maze::GridPos> frontier;
    std::unordered_map<int, int> cameFrom;
    frontier.push(start);
    cameFrom[keyFor(map, start)] = -1;

    while (!frontier.empty()) {
        const auto current = frontier.front();
        frontier.pop();
        if (current == goal) {
            break;
        }

        for (const auto &next : map.neighbors(current)) {
            const int nextKey = keyFor(map, next);
            if (!map.isWalkable(next) || cameFrom.count(nextKey) > 0) {
                continue;
            }

            cameFrom[nextKey] = keyFor(map, current);
            frontier.push(next);
        }
    }

    const int goalKey = keyFor(map, goal);
    if (cameFrom.count(goalKey) == 0) {
        return start;
    }

    int cursor = goalKey;
    int previous = cameFrom.at(cursor);
    while (previous != -1 && previous != keyFor(map, start)) {
        cursor = previous;
        previous = cameFrom.at(cursor);
    }

    return {cursor / map.cols(), cursor % map.cols()};
}

}  // namespace pathfinding
