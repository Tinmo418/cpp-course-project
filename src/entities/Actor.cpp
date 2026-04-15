#include "src/entities/Actor.h"

namespace entities {

Actor::Actor(const maze::GridPos &position) : position_(position) {}

const maze::GridPos &Actor::position() const {
    return position_;
}

void Actor::setPosition(const maze::GridPos &position) {
    position_ = position;
}

}  // namespace entities

