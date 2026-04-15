#include "src/entities/Player.h"

#include <algorithm>

namespace entities {

void Player::resetEffects() {
    invincibilityMs_ = 0;
    speedBoostMs_ = 0;
    slowEnemyMs_ = 0;
}

void Player::applyItem(ItemType type) {
    switch (type) {
        case ItemType::Invincibility:
            invincibilityMs_ = 5000;
            break;
        case ItemType::SpeedBoost:
            speedBoostMs_ = 5000;
            break;
        case ItemType::SlowEnemy:
            slowEnemyMs_ = 5000;
            break;
    }
}

void Player::updateTimers(int deltaMs) {
    invincibilityMs_ = std::max(0, invincibilityMs_ - deltaMs);
    speedBoostMs_ = std::max(0, speedBoostMs_ - deltaMs);
    slowEnemyMs_ = std::max(0, slowEnemyMs_ - deltaMs);
}

bool Player::isInvincible() const {
    return invincibilityMs_ > 0;
}

int Player::invincibilityRemainingMs() const {
    return invincibilityMs_;
}

int Player::speedBoostRemainingMs() const {
    return speedBoostMs_;
}

int Player::slowEnemyRemainingMs() const {
    return slowEnemyMs_;
}

int Player::playerMoveIntervalMs(int baseIntervalMs) const {
    return speedBoostMs_ > 0 ? baseIntervalMs / 2 : baseIntervalMs;
}

int Player::enemyMoveIntervalMs(int baseIntervalMs) const {
    return slowEnemyMs_ > 0 ? baseIntervalMs + baseIntervalMs / 2 : baseIntervalMs;
}

}  // namespace entities

