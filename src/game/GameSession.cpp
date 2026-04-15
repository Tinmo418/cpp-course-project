#include "src/game/GameSession.h"

#include <algorithm>
#include <map>
#include <set>

namespace game {
namespace {

maze::GridPos stepFor(Direction direction) {
    switch (direction) {
        case Direction::Up:
            return {-1, 0};
        case Direction::Down:
            return {1, 0};
        case Direction::Left:
            return {0, -1};
        case Direction::Right:
            return {0, 1};
        case Direction::None:
        default:
            return {0, 0};
    }
}

int keyFor(const maze::MazeMap &map, const maze::GridPos &pos) {
    return pos.row * map.cols() + pos.col;
}

int manhattanDistance(const maze::GridPos &left, const maze::GridPos &right) {
    return std::abs(left.row - right.row) + std::abs(left.col - right.col);
}

int walkableNeighborCount(const maze::MazeMap &map, const maze::GridPos &cell) {
    int total = 0;
    for (const auto &neighbor : map.neighbors(cell)) {
        if (map.isWalkable(neighbor)) {
            ++total;
        }
    }
    return total;
}

}  // namespace

GameSession::GameSession() : rng_(std::random_device{}()) {}

void GameSession::startNewRun(int rows, int cols, unsigned seed) {
    mapRows_ = rows;
    mapCols_ = cols;
    rng_.seed(seed);
    level_ = 1;
    score_ = 0;
    elapsedMs_ = 0;
    desiredDirection_ = Direction::None;
    state_ = RunState::Running;
    playerMoveCooldownMs_ = 0;
    enemyMoveCooldownMs_ = 0;
    levelAdvanced_ = false;
    generateLevel(seed);
}

void GameSession::update(int deltaMs) {
    if (state_ != RunState::Running) {
        return;
    }

    elapsedMs_ += deltaMs;
    player_.updateTimers(deltaMs);
    playerMoveCooldownMs_ = std::max(0, playerMoveCooldownMs_ - deltaMs);
    enemyMoveCooldownMs_ = std::max(0, enemyMoveCooldownMs_ - deltaMs);

    updateMovement(deltaMs);
    collectItemsAtPlayer();
    updateItems(deltaMs);
    resolveCollisions();
}

void GameSession::setDesiredDirection(Direction direction) {
    desiredDirection_ = direction;
}

void GameSession::clearDesiredDirection() {
    desiredDirection_ = Direction::None;
}

RunState GameSession::state() const {
    return state_;
}

int GameSession::score() const {
    return score_;
}

int GameSession::level() const {
    return level_;
}

int GameSession::elapsedMs() const {
    return elapsedMs_;
}

int GameSession::playerMoveIntervalMs() const {
    return player_.playerMoveIntervalMs(kBasePlayerMoveIntervalMs);
}

int GameSession::enemyMoveIntervalMs() const {
    return player_.enemyMoveIntervalMs(enemyBaseMoveIntervalMs());
}

int GameSession::enemyBaseMoveIntervalMs() const {
    const int scaledInterval = kBaseEnemyMoveIntervalMs - (level_ - 1) * kEnemyMoveIntervalStepMs;
    return std::max(kEnemyMoveIntervalCapMs, scaledInterval);
}

const maze::MazeMap &GameSession::map() const {
    return map_;
}

const entities::Player &GameSession::player() const {
    return player_;
}

const entities::Enemy &GameSession::enemy() const {
    return enemy_;
}

const std::vector<entities::Item> &GameSession::items() const {
    return items_;
}

const std::vector<maze::GridPos> &GameSession::teleporters() const {
    return teleporters_;
}

bool GameSession::shouldRenderItem(std::size_t index) const {
    if (index >= items_.size()) {
        return false;
    }

    const auto &item = items_[index];
    if (!item.active) {
        return false;
    }
    if (item.remainingMs > kItemBlinkWindowMs) {
        return true;
    }

    return ((item.remainingMs / kItemBlinkIntervalMs) % 2) == 0;
}

ImpactEvent GameSession::consumeImpactEvent() {
    const ImpactEvent event = pendingImpactEvent_;
    pendingImpactEvent_ = ImpactEvent::None;
    return event;
}

std::vector<SoundCue> GameSession::consumeSoundCues() {
    auto cues = pendingSoundCues_;
    pendingSoundCues_.clear();
    return cues;
}

int GameSession::enemyPathDistanceToPlayer() const {
    return pathfinding::pathDistanceBetween(map_, enemy_.position(), player_.position());
}

bool GameSession::consumeLevelAdvanced() {
    const bool advanced = levelAdvanced_;
    levelAdvanced_ = false;
    return advanced;
}

void GameSession::debugGiveItem(entities::ItemType type) {
    player_.applyItem(type);
}

void GameSession::forceEnemyOntoPlayer() {
    enemy_.setPosition(player_.position());
}

void GameSession::forcePlayerOntoExit() {
    player_.setPosition(map_.exit());
}

void GameSession::debugSetPlayerPosition(const maze::GridPos &position) {
    player_.setPosition(position);
}

void GameSession::debugSetEnemyPosition(const maze::GridPos &position) {
    enemy_.setPosition(position);
}

bool GameSession::reviveCurrentLevel() {
    if (state_ != RunState::Lost || !levelSnapshot_.valid) {
        return false;
    }

    mapRows_ = levelSnapshot_.rows;
    mapCols_ = levelSnapshot_.cols;
    level_ = levelSnapshot_.level;
    score_ = levelSnapshot_.score;
    elapsedMs_ = levelSnapshot_.elapsedMs;
    desiredDirection_ = Direction::None;
    state_ = RunState::Running;
    playerMoveCooldownMs_ = 0;
    enemyMoveCooldownMs_ = 0;
    levelAdvanced_ = false;
    pendingImpactEvent_ = ImpactEvent::None;
    pendingSoundCues_.clear();
    generateLevel(levelSnapshot_.seed);
    return true;
}

void GameSession::generateLevel(unsigned seed) {
    rng_.seed(seed);
    levelSnapshot_.valid = true;
    levelSnapshot_.seed = seed;
    levelSnapshot_.rows = mapRows_;
    levelSnapshot_.cols = mapCols_;
    levelSnapshot_.level = level_;
    levelSnapshot_.score = score_;
    levelSnapshot_.elapsedMs = elapsedMs_;

    map_ = maze::MazeGenerator::generate(mapRows_, mapCols_, seed + static_cast<unsigned>(level_ * 17));
    player_.setPosition(map_.start());
    player_.resetEffects();

    teleporters_ = createTeleporterPair();

    const auto distanceMap = pathfinding::distanceFrom(map_, map_.start());
    auto spawns = candidateSpawns();
    if (!spawns.empty()) {
        enemy_.setPosition(selectEnemySpawn(spawns, distanceMap));
    } else {
        enemy_.setPosition(map_.start());
    }

    items_ = createItems(enemy_.position());

    playerMoveCooldownMs_ = 0;
    enemyMoveCooldownMs_ = 0;
}

void GameSession::updateMovement(int) {
    if (desiredDirection_ != Direction::None && playerMoveCooldownMs_ == 0) {
        movePlayerStep();
        playerMoveCooldownMs_ = playerMoveIntervalMs();
    }

    if (enemyMoveCooldownMs_ == 0) {
        moveEnemyStep();
        enemyMoveCooldownMs_ = enemyMoveIntervalMs();
    }
}

void GameSession::movePlayerStep() {
    const auto offset = stepFor(desiredDirection_);
    const maze::GridPos next{player_.position().row + offset.row, player_.position().col + offset.col};
    if (map_.isWalkable(next)) {
        player_.setPosition(next);
        applyTeleportIfNeeded();
    }
}

void GameSession::moveEnemyStep() {
    const auto next = pathfinding::nextStepToward(map_, enemy_.position(), player_.position());
    if (map_.isWalkable(next)) {
        enemy_.setPosition(next);
    }
}

void GameSession::collectItemsAtPlayer() {
    for (auto &item : items_) {
        if (item.active && item.position == player_.position()) {
            item.active = false;
            item.remainingMs = kItemRelocateMs;
            player_.applyItem(item.type);
            score_ += 25;
            pendingSoundCues_.push_back(SoundCue::Pickup);
        }
    }
}

void GameSession::updateItems(int deltaMs) {
    std::vector<maze::GridPos> reserved = teleporters_;
    reserved.push_back(map_.start());
    reserved.push_back(map_.exit());
    reserved.push_back(enemy_.position());
    reserved.push_back(player_.position());

    for (const auto &item : items_) {
        if (item.active) {
            reserved.push_back(item.position);
        }
    }

    for (auto &item : items_) {
        item.remainingMs = std::max(0, item.remainingMs - deltaMs);
        if (item.remainingMs > 0) {
            continue;
        }

        reserved.erase(std::remove_if(reserved.begin(), reserved.end(), [&item](const auto &pos) {
                           return pos == item.position;
                       }),
                       reserved.end());

        const maze::GridPos previous = item.position;
        item.position = chooseItemSpawn(enemy_.position(), &previous, &reserved);
        item.active = true;
        item.remainingMs = kItemRelocateMs;
        reserved.push_back(item.position);
    }
}

void GameSession::resolveCollisions() {
    if (player_.position() == map_.exit()) {
        advanceLevel();
        return;
    }

    if (enemy_.position() == player_.position() && !player_.isInvincible()) {
        state_ = RunState::Lost;
        pendingSoundCues_.push_back(SoundCue::Defeat);
    }
}

void GameSession::advanceLevel() {
    score_ += 100 + level_ * 40;
    ++level_;
    levelAdvanced_ = true;
    pendingImpactEvent_ = ImpactEvent::LevelBurst;
    if (level_ % 2 == 0 && mapRows_ < 39) {
        mapRows_ += 2;
        mapCols_ += 2;
    }
    pendingSoundCues_.push_back(SoundCue::LevelClear);
    generateLevel(static_cast<unsigned>(rng_()));
}

void GameSession::applyTeleportIfNeeded() {
    const auto destination = teleporterDestination(player_.position());
    if (destination != player_.position()) {
        player_.setPosition(destination);
        pendingImpactEvent_ = ImpactEvent::TeleportBurst;
        pendingSoundCues_.push_back(SoundCue::Teleport);
    }
}

std::vector<maze::GridPos> GameSession::candidateSpawns() {
    auto cells = map_.walkableCells();
    cells.erase(std::remove_if(cells.begin(), cells.end(), [this](const auto &pos) {
                    if (pos == map_.start() || pos == map_.exit()) {
                        return true;
                    }
                    return std::find(teleporters_.begin(), teleporters_.end(), pos) != teleporters_.end();
                }),
                cells.end());

    std::shuffle(cells.begin(), cells.end(), rng_);
    const auto distanceMap = pathfinding::distanceFrom(map_, map_.start());
    std::sort(cells.begin(), cells.end(), [this, &distanceMap](const auto &left, const auto &right) {
        return distanceMap[static_cast<std::size_t>(keyFor(map_, left))] >
               distanceMap[static_cast<std::size_t>(keyFor(map_, right))];
    });
    return cells;
}

maze::GridPos GameSession::selectEnemySpawn(const std::vector<maze::GridPos> &spawns,
                                            const std::vector<int> &distanceMap) const {
    const int minDistance = std::max(18, map_.rows() / 2);
    for (const auto &pos : spawns) {
        if (distanceMap[static_cast<std::size_t>(keyFor(map_, pos))] >= minDistance) {
            return pos;
        }
    }
    return spawns.front();
}

std::vector<entities::Item> GameSession::createItems(const maze::GridPos &enemySpawn) {
    std::vector<entities::Item> items;
    const entities::ItemType types[] = {
        entities::ItemType::Invincibility,
        entities::ItemType::SpeedBoost,
        entities::ItemType::SlowEnemy,
    };

    for (auto type : types) {
        std::vector<maze::GridPos> reserved = teleporters_;
        reserved.push_back(map_.start());
        reserved.push_back(map_.exit());
        reserved.push_back(enemySpawn);
        for (const auto &existing : items) {
            reserved.push_back(existing.position);
        }

        const auto position = chooseItemSpawn(enemySpawn, nullptr, &reserved);
        entities::Item item;
        item.type = type;
        item.position = position;
        item.active = true;
        item.remainingMs = kItemRelocateMs;
        items.push_back(item);
    }

    return items;
}

maze::GridPos GameSession::chooseItemSpawn(const maze::GridPos &enemySpawn,
                                           const maze::GridPos *previousPosition,
                                           const std::vector<maze::GridPos> *reservedPositions) {
    auto candidates = map_.walkableCells();
    std::shuffle(candidates.begin(), candidates.end(), rng_);

    const auto distanceMap = pathfinding::distanceFrom(map_, map_.start());
    const int minFromStart = 10;
    const int minFromEnemy = 8;
    const int minBetweenReserved = 7;

    for (const auto &pos : candidates) {
        if (pos == map_.start() || pos == map_.exit()) {
            continue;
        }
        if (previousPosition != nullptr && pos == *previousPosition) {
            continue;
        }
        if (std::find(teleporters_.begin(), teleporters_.end(), pos) != teleporters_.end()) {
            continue;
        }
        if (distanceMap[static_cast<std::size_t>(keyFor(map_, pos))] < minFromStart) {
            continue;
        }
        if (manhattanDistance(pos, enemySpawn) < minFromEnemy) {
            continue;
        }
        if (reservedPositions != nullptr) {
            bool overlapsReserved = false;
            for (const auto &reserved : *reservedPositions) {
                if (manhattanDistance(pos, reserved) < minBetweenReserved) {
                    overlapsReserved = true;
                    break;
                }
            }
            if (overlapsReserved) {
                continue;
            }
        }
        return pos;
    }

    return candidates.empty() ? map_.start() : candidates.front();
}

std::vector<maze::GridPos> GameSession::createTeleporterPair() {
    const auto distanceFromStart = pathfinding::distanceFrom(map_, map_.start());
    const auto distanceFromExit = pathfinding::distanceFrom(map_, map_.exit());
    const int exitDistance = distanceFromStart[static_cast<std::size_t>(keyFor(map_, map_.exit()))];

    auto collectCandidates = [&](int minBand, int maxBand, bool allowShortestRouteCells) {
        std::vector<maze::GridPos> result;
        for (const auto &cell : map_.walkableCells()) {
            if (cell == map_.start() || cell == map_.exit()) {
                continue;
            }

            const int fromStart = distanceFromStart[static_cast<std::size_t>(keyFor(map_, cell))];
            const int toExit = distanceFromExit[static_cast<std::size_t>(keyFor(map_, cell))];
            const bool onShortestRoute = (fromStart + toExit == exitDistance);
            if (!allowShortestRouteCells && onShortestRoute) {
                continue;
            }
            if (fromStart < minBand || fromStart > maxBand) {
                continue;
            }
            if (walkableNeighborCount(map_, cell) < 2) {
                continue;
            }
            result.push_back(cell);
        }
        return result;
    };

    std::vector<maze::GridPos> candidates = collectCandidates(exitDistance / 3, (exitDistance * 3) / 4, false);
    if (candidates.size() < 2) {
        candidates = collectCandidates(exitDistance / 4, (exitDistance * 4) / 5, false);
    }
    if (candidates.size() < 2) {
        candidates = collectCandidates(exitDistance / 4, (exitDistance * 4) / 5, true);
    }
    if (candidates.size() < 2) {
        return {};
    }

    std::shuffle(candidates.begin(), candidates.end(), rng_);
    std::sort(candidates.begin(), candidates.end(),
              [this, &distanceFromStart, exitDistance](const auto &left, const auto &right) {
                  const int target = exitDistance / 2;
                  return std::abs(distanceFromStart[static_cast<std::size_t>(keyFor(map_, left))] - target) <
                         std::abs(distanceFromStart[static_cast<std::size_t>(keyFor(map_, right))] - target);
              });

    const int minimumPairDistance = std::max(8, exitDistance / 5);
    const int maxPairDistance = exitDistance / 2 + 4;
    for (std::size_t i = 0; i < candidates.size(); ++i) {
        for (std::size_t j = i + 1; j < candidates.size(); ++j) {
            const int distance = pathfinding::pathDistanceBetween(map_, candidates[i], candidates[j]);
            if (distance >= minimumPairDistance && distance <= maxPairDistance) {
                return {candidates[i], candidates[j]};
            }
        }
    }

    return {candidates[0], candidates[1]};
}

maze::GridPos GameSession::teleporterDestination(const maze::GridPos &position) const {
    if (teleporters_.size() < 2) {
        return position;
    }

    if (position == teleporters_[0]) {
        return teleporters_[1];
    }
    if (position == teleporters_[1]) {
        return teleporters_[0];
    }
    return position;
}

}  // namespace game
