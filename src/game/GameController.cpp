#include "src/game/GameController.h"

#include <QDir>

#include <filesystem>
#include <random>

GameController::GameController(QObject *parent)
    : QObject(parent),
      settingsRepository_((std::filesystem::current_path() / "data").string()),
      recordRepository_((std::filesystem::current_path() / "data").string()) {
    settings_ = settingsRepository_.load();
    records_ = recordRepository_.load();

    timer_.setInterval(16);
    connect(&timer_, &QTimer::timeout, this, &GameController::tick);
}

const game::GameSession &GameController::session() const {
    return session_;
}

const data::Settings &GameController::settings() const {
    return settings_;
}

const data::Records &GameController::records() const {
    return records_;
}

bool GameController::isPaused() const {
    return paused_;
}

void GameController::startNewRun() {
    std::random_device device;
    session_.startNewRun(31, 31, device());
    paused_ = false;
    emit viewChanged(View::Game);
    emit sessionChanged();
    timer_.start();
}

void GameController::reviveCurrentLevel() {
    if (!session_.reviveCurrentLevel()) {
        return;
    }

    paused_ = false;
    emit viewChanged(View::Game);
    emit sessionChanged();
    timer_.start();
}

void GameController::backToTitle() {
    timer_.stop();
    paused_ = false;
    session_.clearDesiredDirection();
    emit viewChanged(View::Title);
    emit recordsChanged();
}

void GameController::pauseGame() {
    if (paused_ || session_.state() != game::RunState::Running) {
        return;
    }

    paused_ = true;
    timer_.stop();
}

void GameController::resumeGame() {
    if (!paused_ || session_.state() != game::RunState::Running) {
        return;
    }

    paused_ = false;
    timer_.start();
}

void GameController::setDirection(game::Direction direction) {
    session_.setDesiredDirection(direction);
}

void GameController::clearDirection() {
    session_.clearDesiredDirection();
}

void GameController::setSoundEnabled(bool enabled) {
    if (settings_.soundEnabled == enabled) {
        return;
    }

    settings_.soundEnabled = enabled;
    settingsRepository_.save(settings_);
    emit settingsChanged();
}

void GameController::toggleSoundEnabled() {
    setSoundEnabled(!settings_.soundEnabled);
}

void GameController::saveWindowSize(int width, int height) {
    settings_.windowWidth = width;
    settings_.windowHeight = height;
    settingsRepository_.save(settings_);
}

void GameController::tick() {
    session_.update(timer_.interval());
    switch (session_.consumeImpactEvent()) {
        case game::ImpactEvent::TeleportBurst:
            emit impactTriggered(ImpactKind::Teleport);
            break;
        case game::ImpactEvent::LevelBurst:
            emit impactTriggered(ImpactKind::LevelBurst);
            break;
        case game::ImpactEvent::None:
        default:
            break;
    }

    for (const auto cue : session_.consumeSoundCues()) {
        switch (cue) {
            case game::SoundCue::Pickup:
                emit soundTriggered(SoundKind::Pickup);
                break;
            case game::SoundCue::Teleport:
                emit soundTriggered(SoundKind::Teleport);
                break;
            case game::SoundCue::LevelClear:
                emit soundTriggered(SoundKind::LevelClear);
                break;
            case game::SoundCue::Defeat:
                emit soundTriggered(SoundKind::Defeat);
                break;
        }
    }

    if (session_.consumeLevelAdvanced()) {
        records_.highestLevel = std::max(records_.highestLevel, session_.level());
        emit recordsChanged();
    }

    emit sessionChanged();

    if (session_.state() == game::RunState::Lost) {
        timer_.stop();
        paused_ = false;
        records_.lastScore = session_.score();
        records_.bestScore = std::max(records_.bestScore, session_.score());
        records_.highestLevel = std::max(records_.highestLevel, session_.level());
        persistRecords();
        emit recordsChanged();
        emit viewChanged(View::Result);
    }
}

void GameController::persistRecords() {
    recordRepository_.save(records_);
}
