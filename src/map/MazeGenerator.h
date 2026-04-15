#pragma once

#include "src/map/MazeMap.h"

namespace maze {

class MazeGenerator {
public:
    static MazeMap generate(int rows, int cols, unsigned seed);
};

}  // namespace maze

