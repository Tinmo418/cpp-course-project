#include "tests/TestFramework.h"
#include "src/game/GameSession.h"

#include <queue>
#include <set>
#include <vector>

namespace {

int pathDistance(const maze::MazeMap &map, const maze::GridPos &start, const maze::GridPos &goal) {
    std::queue<maze::GridPos> frontier;
    std::vector<int> distance(static_cast<std::size_t>(map.rows() * map.cols()), -1);

    auto indexOf = [&map](const maze::GridPos &pos) {
        return pos.row * map.cols() + pos.col;
    };

    frontier.push(start);
    distance[static_cast<std::size_t>(indexOf(start))] = 0;

    while (!frontier.empty()) {
        const auto current = frontier.front();
        frontier.pop();
        if (current == goal) {
            return distance[static_cast<std::size_t>(indexOf(current))];
        }

        for (const auto &next : map.neighbors(current)) {
            auto &nextDistance = distance[static_cast<std::size_t>(indexOf(next))];
            if (!map.isWalkable(next) || nextDistance >= 0) {
                continue;
            }
            nextDistance = distance[static_cast<std::size_t>(indexOf(current))] + 1;
            frontier.push(next);
        }
    }

    return -1;
}

int manhattanDistance(const maze::GridPos &left, const maze::GridPos &right) {
    return std::abs(left.row - right.row) + std::abs(left.col - right.col);
}

std::vector<maze::GridPos> shortestPath(const maze::MazeMap &map,
                                        const maze::GridPos &start,
                                        const maze::GridPos &goal) {
    std::queue<maze::GridPos> frontier;
    std::vector<int> distance(static_cast<std::size_t>(map.rows() * map.cols()), -1);
    std::vector<int> parent(static_cast<std::size_t>(map.rows() * map.cols()), -1);

    auto indexOf = [&map](const maze::GridPos &pos) {
        return pos.row * map.cols() + pos.col;
    };

    frontier.push(start);
    distance[static_cast<std::size_t>(indexOf(start))] = 0;

    while (!frontier.empty()) {
        const auto current = frontier.front();
        frontier.pop();
        if (current == goal) {
            break;
        }

        for (const auto &next : map.neighbors(current)) {
            auto &nextDistance = distance[static_cast<std::size_t>(indexOf(next))];
            if (!map.isWalkable(next) || nextDistance >= 0) {
                continue;
            }
            nextDistance = distance[static_cast<std::size_t>(indexOf(current))] + 1;
            parent[static_cast<std::size_t>(indexOf(next))] = indexOf(current);
            frontier.push(next);
        }
    }

    std::vector<maze::GridPos> path;
    int cursor = indexOf(goal);
    if (distance[static_cast<std::size_t>(cursor)] < 0) {
        return path;
    }

    while (cursor >= 0) {
        path.push_back({cursor / map.cols(), cursor % map.cols()});
        cursor = parent[static_cast<std::size_t>(cursor)];
    }
    std::reverse(path.begin(), path.end());
    return path;
}

}  // namespace

TEST_CASE(InvincibilityPreventsImmediateLossThenExpires) {
    game::GameSession session;
    session.startNewRun(11, 11, 7);

    session.debugGiveItem(entities::ItemType::Invincibility);
    session.forceEnemyOntoPlayer();
    session.update(16);

    ASSERT_EQ(session.state(), game::RunState::Running, "invincibility should prevent defeat");

    session.update(5001);
    session.forceEnemyOntoPlayer();
    session.update(16);

    ASSERT_EQ(session.state(), game::RunState::Lost, "collision after invincibility should lose");
}

TEST_CASE(SpeedBoostAndSlowEnemyTimersAffectMovementIntervals) {
    game::GameSession session;
    session.startNewRun(11, 11, 11);

    const auto basePlayerInterval = session.playerMoveIntervalMs();
    const auto baseEnemyInterval = session.enemyMoveIntervalMs();

    session.debugGiveItem(entities::ItemType::SpeedBoost);
    session.debugGiveItem(entities::ItemType::SlowEnemy);

    ASSERT_TRUE(session.playerMoveIntervalMs() < basePlayerInterval, "speed boost should reduce player interval");
    ASSERT_TRUE(session.enemyMoveIntervalMs() > baseEnemyInterval, "slow enemy should increase enemy interval");

    session.update(5001);

    ASSERT_EQ(session.playerMoveIntervalMs(), basePlayerInterval, "player interval should reset after boost");
    ASSERT_EQ(session.enemyMoveIntervalMs(), baseEnemyInterval, "enemy interval should reset after slow");
}

TEST_CASE(AdvancingLevelIncreasesScoreAndLevel) {
    game::GameSession session;
    session.startNewRun(11, 11, 19);

    const int baseScore = session.score();
    const int baseLevel = session.level();

    session.forcePlayerOntoExit();
    session.update(16);

    ASSERT_TRUE(session.level() == baseLevel + 1, "reaching exit should advance level");
    ASSERT_TRUE(session.score() > baseScore, "reaching exit should award score");
    ASSERT_EQ(session.state(), game::RunState::Running, "game should continue after level advance");
}

TEST_CASE(EnemyMoveSpeedScalesByLevelAndCapsAtNinetyFivePercentOfPlayerBaseSpeed) {
    game::GameSession session;
    session.startNewRun(11, 11, 31);

    ASSERT_EQ(session.enemyMoveIntervalMs(), 220, "level one enemy speed should start at the base interval");

    session.forcePlayerOntoExit();
    session.update(16);
    ASSERT_EQ(session.level(), 2, "first clear should advance to level two");
    ASSERT_EQ(session.enemyMoveIntervalMs(), 215, "enemy should get slightly faster each level");

    while (session.level() < 30) {
        session.forcePlayerOntoExit();
        session.update(16);
    }

    ASSERT_EQ(session.enemyMoveIntervalMs(), 152, "enemy speed should cap at 95 percent of player base speed");
    ASSERT_TRUE(session.enemyMoveIntervalMs() >= 152, "enemy should never become faster than the intended cap");
}

TEST_CASE(PlayerSteppingOnTeleporterMovesToPairedGate) {
    game::GameSession session;
    session.startNewRun(31, 31, 29);

    const auto &teleporters = session.teleporters();
    ASSERT_TRUE(teleporters.size() >= 2, "level should include a teleporter pair");

    const auto targetGate = teleporters[0];
    const auto pairedGate = teleporters[1];

    maze::GridPos approach = targetGate;
    bool foundApproach = false;
    game::Direction moveDirection = game::Direction::None;

    for (const auto &neighbor : session.map().neighbors(targetGate)) {
        if (!session.map().isWalkable(neighbor) || neighbor == pairedGate) {
            continue;
        }

        if (neighbor.row == targetGate.row - 1 && neighbor.col == targetGate.col) {
            moveDirection = game::Direction::Down;
        } else if (neighbor.row == targetGate.row + 1 && neighbor.col == targetGate.col) {
            moveDirection = game::Direction::Up;
        } else if (neighbor.col == targetGate.col - 1 && neighbor.row == targetGate.row) {
            moveDirection = game::Direction::Right;
        } else if (neighbor.col == targetGate.col + 1 && neighbor.row == targetGate.row) {
            moveDirection = game::Direction::Left;
        }

        if (moveDirection != game::Direction::None) {
            approach = neighbor;
            foundApproach = true;
            break;
        }
    }

    ASSERT_TRUE(foundApproach, "teleporter should have an adjacent approach tile");

    session.debugSetPlayerPosition(approach);
    session.debugSetEnemyPosition(session.map().start());
    session.setDesiredDirection(moveDirection);
    session.update(16);

    ASSERT_EQ(session.player().position().row, pairedGate.row, "player should teleport to pair row");
    ASSERT_EQ(session.player().position().col, pairedGate.col, "player should teleport to pair col");
    ASSERT_EQ(session.consumeImpactEvent(), game::ImpactEvent::TeleportBurst,
              "teleport should trigger a screen impact event");
    ASSERT_EQ(session.consumeImpactEvent(), game::ImpactEvent::None,
              "impact event should be consumed only once");
}

TEST_CASE(TeleportersStayOffMainRouteAndNearMidMapBand) {
    game::GameSession session;
    session.startNewRun(31, 31, 41);

    const auto &map = session.map();
    const auto path = shortestPath(map, map.start(), map.exit());
    ASSERT_TRUE(path.size() > 8, "shortest path should exist");

    std::set<std::pair<int, int>> pathCells;
    for (const auto &cell : path) {
        pathCells.insert({cell.row, cell.col});
    }

    const int exitDistance = static_cast<int>(path.size()) - 1;
    const auto &teleporters = session.teleporters();
    ASSERT_TRUE(teleporters.size() == 2, "teleporter pair should exist");

    for (const auto &teleporter : teleporters) {
        ASSERT_TRUE(pathCells.count({teleporter.row, teleporter.col}) == 0,
                    "teleporter should not sit on the main shortest route");

        const int fromStart = pathDistance(map, map.start(), teleporter);
        ASSERT_TRUE(fromStart >= exitDistance / 3, "teleporter should not be too close to spawn");
        ASSERT_TRUE(fromStart <= (exitDistance * 3) / 4, "teleporter should stay around the middle band");
    }

    const int gateDistance = pathDistance(map, teleporters[0], teleporters[1]);
    ASSERT_TRUE(gateDistance > 0, "teleporters should connect distinct cells");
    const int minimumGateDistance = exitDistance / 5 > 8 ? exitDistance / 5 : 8;
    ASSERT_TRUE(gateDistance >= minimumGateDistance, "teleporters should not spawn too close together");
    ASSERT_TRUE(gateDistance <= exitDistance / 2 + 4, "teleporters should not be excessively far apart");
}

TEST_CASE(SessionEmitsSoundCuesForPickupTeleportAndLevelClear) {
    game::GameSession session;
    session.startNewRun(31, 31, 211);

    const auto itemPosition = session.items()[0].position;
    session.debugSetPlayerPosition(itemPosition);
    session.update(16);

    const auto pickupCues = session.consumeSoundCues();
    ASSERT_TRUE(std::find(pickupCues.begin(), pickupCues.end(), game::SoundCue::Pickup) != pickupCues.end(),
                "collecting an item should emit a pickup cue");

    const auto &teleporters = session.teleporters();
    ASSERT_TRUE(teleporters.size() == 2, "teleporter pair should exist");

    const auto targetGate = teleporters[0];
    const auto pairedGate = teleporters[1];
    maze::GridPos approach = targetGate;
    bool foundApproach = false;
    game::Direction moveDirection = game::Direction::None;

    for (const auto &neighbor : session.map().neighbors(targetGate)) {
        if (!session.map().isWalkable(neighbor) || neighbor == pairedGate) {
            continue;
        }

        if (neighbor.row == targetGate.row - 1 && neighbor.col == targetGate.col) {
            moveDirection = game::Direction::Down;
        } else if (neighbor.row == targetGate.row + 1 && neighbor.col == targetGate.col) {
            moveDirection = game::Direction::Up;
        } else if (neighbor.col == targetGate.col - 1 && neighbor.row == targetGate.row) {
            moveDirection = game::Direction::Right;
        } else if (neighbor.col == targetGate.col + 1 && neighbor.row == targetGate.row) {
            moveDirection = game::Direction::Left;
        }

        if (moveDirection != game::Direction::None) {
            approach = neighbor;
            foundApproach = true;
            break;
        }
    }

    ASSERT_TRUE(foundApproach, "teleporter should have an adjacent approach tile");
    session.debugSetPlayerPosition(approach);
    session.debugSetEnemyPosition(session.map().start());
    session.setDesiredDirection(moveDirection);
    session.update(16);

    const auto teleportCues = session.consumeSoundCues();
    ASSERT_TRUE(std::find(teleportCues.begin(), teleportCues.end(), game::SoundCue::Teleport) != teleportCues.end(),
                "teleporting should emit a teleport cue");

    session.forcePlayerOntoExit();
    session.update(16);

    const auto clearCues = session.consumeSoundCues();
    ASSERT_TRUE(std::find(clearCues.begin(), clearCues.end(), game::SoundCue::LevelClear) != clearCues.end(),
                "reaching the exit should emit a level clear cue");
}

TEST_CASE(EnemySpawnHasMeaningfulMazeDistanceFromPlayerStart) {
    game::GameSession session;
    session.startNewRun(31, 31, 73);

    const int distance = pathDistance(session.map(), session.map().start(), session.enemy().position());
    ASSERT_TRUE(distance >= 20, "enemy should not spawn too close in actual maze distance");
}

TEST_CASE(ItemSpawnsAreSpreadOutAcrossTheMaze) {
    game::GameSession session;
    session.startNewRun(31, 31, 97);

    const auto &items = session.items();
    ASSERT_TRUE(items.size() == 3, "prototype should place three items");

    for (std::size_t i = 0; i < items.size(); ++i) {
        const int fromStart = pathDistance(session.map(), session.map().start(), items[i].position);
        ASSERT_TRUE(fromStart >= 10, "items should not appear right beside the player spawn");
        for (std::size_t j = i + 1; j < items.size(); ++j) {
            ASSERT_TRUE(manhattanDistance(items[i].position, items[j].position) >= 8,
                        "items should be visually distributed instead of clustered");
        }
    }
}

TEST_CASE(UncollectedItemsRelocateAfterTenSeconds) {
    game::GameSession session;
    session.startNewRun(31, 31, 101);

    std::vector<maze::GridPos> originalPositions;
    for (const auto &item : session.items()) {
        originalPositions.push_back(item.position);
    }

    session.update(12000);
    for (std::size_t index = 0; index < session.items().size(); ++index) {
        ASSERT_EQ(session.items()[index].position.row, originalPositions[index].row, "item should not move before timer");
        ASSERT_EQ(session.items()[index].position.col, originalPositions[index].col, "item should not move before timer");
    }

    session.update(3001);
    for (std::size_t index = 0; index < session.items().size(); ++index) {
        ASSERT_TRUE(session.items()[index].position != originalPositions[index],
                    "item should relocate after its 15 second lifetime");
    }
}

TEST_CASE(CollectedItemRespawnsTenSecondsAfterPickup) {
    game::GameSession session;
    session.startNewRun(31, 31, 131);

    const auto oldPosition = session.items()[0].position;
    session.debugSetPlayerPosition(oldPosition);
    session.update(16);

    ASSERT_TRUE(!session.items()[0].active, "item should disappear after pickup");

    session.update(14000);
    ASSERT_TRUE(!session.items()[0].active, "item should still be waiting during respawn cooldown");

    session.update(1001);
    ASSERT_TRUE(session.items()[0].active, "item should respawn after 15 seconds");
    ASSERT_TRUE(session.items()[0].position != oldPosition, "respawned item should move to a new tile");
}

TEST_CASE(ItemsBlinkDuringFinalThreeSecondsBeforeRelocation) {
    game::GameSession session;
    session.startNewRun(31, 31, 151);

    ASSERT_TRUE(session.shouldRenderItem(0), "fresh item should be visible");

    session.update(12200);
    const bool visibleEarlyBlink = session.shouldRenderItem(0);

    session.update(200);
    const bool visibleLaterBlink = session.shouldRenderItem(0);

    ASSERT_TRUE(visibleEarlyBlink != visibleLaterBlink, "item visibility should toggle during blink window");
}

TEST_CASE(AdvancingLevelTriggersLevelBurstImpactEvent) {
    game::GameSession session;
    session.startNewRun(31, 31, 167);

    session.forcePlayerOntoExit();
    session.update(16);

    ASSERT_EQ(session.consumeImpactEvent(), game::ImpactEvent::LevelBurst,
              "level transition should trigger a stronger burst event");
}

TEST_CASE(GettingCaughtEmitsDefeatSoundCue) {
    game::GameSession session;
    session.startNewRun(31, 31, 223);

    session.forceEnemyOntoPlayer();
    session.update(16);

    ASSERT_EQ(session.state(), game::RunState::Lost, "enemy collision should end the run");
    const auto cues = session.consumeSoundCues();
    ASSERT_TRUE(std::find(cues.begin(), cues.end(), game::SoundCue::Defeat) != cues.end(),
                "losing the run should emit a defeat cue");
}

TEST_CASE(ReviveRestartsTheCurrentLevelFromItsOriginalState) {
    game::GameSession session;
    session.startNewRun(31, 31, 257);

    const int originalLevel = session.level();
    const int originalScore = session.score();
    const auto originalEnemy = session.enemy().position();
    const auto originalTeleporters = session.teleporters();
    const auto originalItems = session.items();
    const auto originalStart = session.map().start();
    const auto originalExit = session.map().exit();

    session.debugSetPlayerPosition(session.enemy().position());
    session.update(16);
    ASSERT_EQ(session.state(), game::RunState::Lost, "collision should move the run into the lost state");

    ASSERT_TRUE(session.reviveCurrentLevel(), "lost runs should allow reviving the current level");
    ASSERT_EQ(session.state(), game::RunState::Running, "revive should return the session to the running state");
    ASSERT_EQ(session.level(), originalLevel, "revive should keep the same level number");
    ASSERT_EQ(session.score(), originalScore, "revive should reset score to the level start state");
    ASSERT_EQ(session.player().position().row, originalStart.row, "player should return to the level start row");
    ASSERT_EQ(session.player().position().col, originalStart.col, "player should return to the level start col");
    ASSERT_EQ(session.map().exit().row, originalExit.row, "exit row should match the original level");
    ASSERT_EQ(session.map().exit().col, originalExit.col, "exit col should match the original level");
    ASSERT_EQ(session.enemy().position().row, originalEnemy.row, "enemy row should reset to the original spawn");
    ASSERT_EQ(session.enemy().position().col, originalEnemy.col, "enemy col should reset to the original spawn");
    ASSERT_EQ(session.teleporters().size(), originalTeleporters.size(), "teleporter count should be preserved");
    ASSERT_EQ(session.items().size(), originalItems.size(), "item count should be preserved");

    for (std::size_t index = 0; index < originalTeleporters.size(); ++index) {
        ASSERT_EQ(session.teleporters()[index].row, originalTeleporters[index].row,
                  "teleporter rows should match the original level");
        ASSERT_EQ(session.teleporters()[index].col, originalTeleporters[index].col,
                  "teleporter cols should match the original level");
    }

    for (std::size_t index = 0; index < originalItems.size(); ++index) {
        ASSERT_EQ(static_cast<int>(session.items()[index].type), static_cast<int>(originalItems[index].type),
                  "item types should match the original level");
        ASSERT_EQ(session.items()[index].position.row, originalItems[index].position.row,
                  "item rows should match the original level");
        ASSERT_EQ(session.items()[index].position.col, originalItems[index].position.col,
                  "item cols should match the original level");
    }
}
