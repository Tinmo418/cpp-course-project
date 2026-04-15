#pragma once

#include "src/game/GameController.h"
#include "src/game/GameSession.h"

#include <QObject>

class QSoundEffect;

class AudioEngine : public QObject {
    Q_OBJECT

public:
    explicit AudioEngine(const QString &dataRoot, QObject *parent = nullptr);

    void setMasterVolume(int volumePercent);
    void setSoundEnabled(bool enabled);
    void setView(GameController::View view);
    void syncGameplay(const game::GameSession &session, bool paused);
    void playCue(GameController::SoundKind soundKind);

private:
    void initializeAssets(const QString &dataRoot);
    void ensureLoopPlayback();
    void stopLoops();
    void applyMix(qreal targetThreat);

    QSoundEffect *calmLoop_ = nullptr;
    QSoundEffect *tenseLoop_ = nullptr;
    QSoundEffect *pickupCue_ = nullptr;
    QSoundEffect *teleportCue_ = nullptr;
    QSoundEffect *levelClearCue_ = nullptr;
    QSoundEffect *defeatCue_ = nullptr;
    int masterVolumePercent_ = 60;
    qreal currentThreat_ = 0.0;
    GameController::View currentView_ = GameController::View::Title;
    bool soundEnabled_ = true;
};
