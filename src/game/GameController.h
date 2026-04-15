#pragma once

#include "src/data/Repositories.h"
#include "src/game/GameSession.h"

#include <QObject>
#include <QTimer>

class GameController : public QObject {
    Q_OBJECT

public:
    enum class View {
        Title,
        Game,
        Result
    };
    Q_ENUM(View)

    enum class ImpactKind {
        Teleport,
        LevelBurst
    };
    Q_ENUM(ImpactKind)

    enum class SoundKind {
        Pickup,
        Teleport,
        LevelClear,
        Defeat
    };
    Q_ENUM(SoundKind)

    explicit GameController(QObject *parent = nullptr);

    const game::GameSession &session() const;
    const data::Settings &settings() const;
    const data::Records &records() const;
    bool isPaused() const;

    void startNewRun();
    void reviveCurrentLevel();
    void backToTitle();
    void pauseGame();
    void resumeGame();
    void setDirection(game::Direction direction);
    void clearDirection();
    void setSoundEnabled(bool enabled);
    void toggleSoundEnabled();
    void saveWindowSize(int width, int height);

signals:
    void sessionChanged();
    void viewChanged(GameController::View view);
    void recordsChanged();
    void settingsChanged();
    void impactTriggered(GameController::ImpactKind impactKind);
    void soundTriggered(GameController::SoundKind soundKind);

private slots:
    void tick();

private:
    void persistRecords();

    game::GameSession session_;
    data::SettingsRepository settingsRepository_;
    data::RecordRepository recordRepository_;
    data::Settings settings_;
    data::Records records_;
    QTimer timer_;
    bool paused_ = false;
};
