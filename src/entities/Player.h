#pragma once

#include "src/entities/Actor.h"
#include "src/entities/Item.h"

namespace entities {

class Player : public Actor {
public:
    using Actor::Actor;

    void resetEffects();
    void applyItem(ItemType type);
    void updateTimers(int deltaMs);

    bool isInvincible() const;
    int invincibilityRemainingMs() const;
    int speedBoostRemainingMs() const;
    int slowEnemyRemainingMs() const;

    int playerMoveIntervalMs(int baseIntervalMs) const;
    int enemyMoveIntervalMs(int baseIntervalMs) const;

private:
    int invincibilityMs_ = 0;
    int speedBoostMs_ = 0;
    int slowEnemyMs_ = 0;
};

}  // namespace entities

