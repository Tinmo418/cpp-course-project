#pragma once

#include "src/map/MazeMap.h"

#include <vector>

namespace pathfinding {

std::vector<int> distanceFrom(const maze::MazeMap &map, const maze::GridPos &origin);
int pathDistanceBetween(const maze::MazeMap &map, const maze::GridPos &start, const maze::GridPos &goal);
maze::GridPos nextStepToward(const maze::MazeMap &map, const maze::GridPos &start, const maze::GridPos &goal);

}  // namespace pathfinding
