#pragma once

#include "src/game/GameController.h"

#include <QPushButton>
#include <QWidget>

class GameWidget : public QWidget {
    Q_OBJECT

public:
    explicit GameWidget(GameController *controller, QWidget *parent = nullptr);

signals:
    void pauseRequested();

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    void startImpact(GameController::ImpactKind impactKind);
    void advanceImpactAnimation();
    void drawHud(QPainter &painter, const QRect &rect);
    void drawMap(QPainter &painter, const QRect &rect);
    void layoutControls();
    void syncSoundButton();
    game::Direction directionForKey(int key) const;

    GameController *controller_ = nullptr;
    QPushButton *soundToggleButton_ = nullptr;
    GameController::ImpactKind currentImpactKind_ = GameController::ImpactKind::Teleport;
    int impactDurationMs_ = 0;
    int impactElapsedMs_ = 0;
    QColor impactColor_ = Qt::white;
    qreal impactAmplitude_ = 0.0;
    qreal impactFlashStrength_ = 0.0;
    qreal impactSquashStrength_ = 0.0;
};
