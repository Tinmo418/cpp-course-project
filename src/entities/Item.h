#pragma once

#include "src/map/MazeMap.h"

namespace entities {

enum class ItemType {
    Invincibility,
    SpeedBoost,
    SlowEnemy
};

struct Item {
    ItemType type = ItemType::Invincibility;
    maze::GridPos position{};
    bool active = true;
    int remainingMs = 15000;
};

}  // namespace entities
