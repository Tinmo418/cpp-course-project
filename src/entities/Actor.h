#pragma once

#include "src/map/MazeMap.h"

namespace entities {

class Actor {
public:
    Actor() = default;
    explicit Actor(const maze::GridPos &position);
    virtual ~Actor() = default;

    const maze::GridPos &position() const;
    void setPosition(const maze::GridPos &position);

protected:
    maze::GridPos position_{};
};

}  // namespace entities

