#pragma once

#include "src/entities/Enemy.h"
#include "src/entities/Item.h"
#include "src/entities/Player.h"
#include "src/map/MazeGenerator.h"
#include "src/寻路代码/Pathfinder.h"

#include <cstddef>
#include <random>
#include <vector>

namespace game {

enum class Direction {
    None,
    Up,
    Down,
    Left,
    Right
};

enum class RunState {
    Title,
    Running,
    Lost
};

enum class ImpactEvent {
    None,
    TeleportBurst,
    LevelBurst
};

enum class SoundCue {
    Pickup,
    Teleport,
    LevelClear,
    Defeat
};

class GameSession {
public:
    GameSession();

    void startNewRun(int rows, int cols, unsigned seed);
    void update(int deltaMs);

    void setDesiredDirection(Direction direction);
    void clearDesiredDirection();

    RunState state() const;
    int score() const;
    int level() const;
    int elapsedMs() const;
    int playerMoveIntervalMs() const;
    int enemyMoveIntervalMs() const;

    const maze::MazeMap &map() const;
    const entities::Player &player() const;
    const entities::Enemy &enemy() const;
    const std::vector<entities::Item> &items() const;
    const std::vector<maze::GridPos> &teleporters() const;
    bool shouldRenderItem(std::size_t index) const;
    ImpactEvent consumeImpactEvent();
    std::vector<SoundCue> consumeSoundCues();
    int enemyPathDistanceToPlayer() const;

    bool consumeLevelAdvanced();

    void debugGiveItem(entities::ItemType type);
    void forceEnemyOntoPlayer();
    void forcePlayerOntoExit();
    void debugSetPlayerPosition(const maze::GridPos &position);
    void debugSetEnemyPosition(const maze::GridPos &position);
    bool reviveCurrentLevel();

private:
    struct LevelSnapshot {
        bool valid = false;
        unsigned seed = 0;
        int rows = 31;
        int cols = 31;
        int level = 1;
        int score = 0;
        int elapsedMs = 0;
    };

    int enemyBaseMoveIntervalMs() const;
    void generateLevel(unsigned seed);
    void updateMovement(int deltaMs);
    void movePlayerStep();
    void moveEnemyStep();
    void applyTeleportIfNeeded();
    void collectItemsAtPlayer();
    void updateItems(int deltaMs);
    void resolveCollisions();
    void advanceLevel();
    std::vector<maze::GridPos> candidateSpawns();
    maze::GridPos selectEnemySpawn(const std::vector<maze::GridPos> &spawns,
                                   const std::vector<int> &distanceMap) const;
    maze::GridPos chooseItemSpawn(const maze::GridPos &enemySpawn,
                                  const maze::GridPos *previousPosition = nullptr,
                                  const std::vector<maze::GridPos> *reservedPositions = nullptr);
    std::vector<entities::Item> createItems(const maze::GridPos &enemySpawn);
    std::vector<maze::GridPos> createTeleporterPair();
    maze::GridPos teleporterDestination(const maze::GridPos &position) const;

    maze::MazeMap map_;
    entities::Player player_;
    entities::Enemy enemy_;
    std::vector<entities::Item> items_;
    std::vector<maze::GridPos> teleporters_;
    std::mt19937 rng_;
    Direction desiredDirection_ = Direction::None;
    RunState state_ = RunState::Title;
    int level_ = 1;
    int score_ = 0;
    int elapsedMs_ = 0;
    int playerMoveCooldownMs_ = 0;
    int enemyMoveCooldownMs_ = 0;
    bool levelAdvanced_ = false;
    ImpactEvent pendingImpactEvent_ = ImpactEvent::None;
    std::vector<SoundCue> pendingSoundCues_;
    LevelSnapshot levelSnapshot_;
    int mapRows_ = 31;
    int mapCols_ = 31;

    static constexpr int kBasePlayerMoveIntervalMs = 160;
    static constexpr int kBaseEnemyMoveIntervalMs = 220;
    static constexpr int kEnemyMoveIntervalStepMs = 5;
    static constexpr int kEnemyMoveIntervalCapMs = (kBasePlayerMoveIntervalMs * 95) / 100;
    static constexpr int kItemRelocateMs = 15000;
    static constexpr int kItemBlinkWindowMs = 3000;
    static constexpr int kItemBlinkIntervalMs = 200;
};

}  // namespace game
