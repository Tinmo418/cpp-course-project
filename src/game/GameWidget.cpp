#include "src/game/GameWidget.h"

#include "src/entities/Item.h"

#include <QtGlobal>
#include <QKeyEvent>
#include <QPainter>
#include <QPainterPath>
#include <QResizeEvent>

#include <cmath>

namespace {

QColor colorForItem(entities::ItemType type) {
    switch (type) {
        case entities::ItemType::Invincibility:
            return QColor("#42a5f5");
        case entities::ItemType::SpeedBoost:
            return QColor("#f59e0b");
        case entities::ItemType::SlowEnemy:
            return QColor("#8b5cf6");
    }
    return Qt::white;
}

QColor teleporterColor() {
    return QColor("#06b6d4");
}

qreal normalizedPulse(int elapsedMs, qreal speed) {
    return 0.5 + 0.5 * std::sin(static_cast<qreal>(elapsedMs) * speed);
}

void drawGlowCircle(QPainter &painter, const QRectF &rect, const QColor &color, int layers, qreal growthStep) {
    for (int layer = layers; layer >= 1; --layer) {
        QRectF glowRect = rect.adjusted(-growthStep * layer, -growthStep * layer, growthStep * layer, growthStep * layer);
        QColor glow = color;
        glow.setAlpha(18 + layer * 12);
        painter.setBrush(glow);
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(glowRect);
    }
}

void drawGlowRoundedRect(QPainter &painter,
                         const QRectF &rect,
                         const QColor &color,
                         int layers,
                         qreal growthStep,
                         qreal radius) {
    for (int layer = layers; layer >= 1; --layer) {
        QRectF glowRect = rect.adjusted(-growthStep * layer, -growthStep * layer, growthStep * layer, growthStep * layer);
        QColor glow = color;
        glow.setAlpha(16 + layer * 10);
        painter.setBrush(glow);
        painter.setPen(Qt::NoPen);
        painter.drawRoundedRect(glowRect, radius + layer * 1.5, radius + layer * 1.5);
    }
}

QPainterPath diamondPath(const QRectF &rect) {
    QPainterPath path;
    const QPointF top(rect.center().x(), rect.top());
    const QPointF right(rect.right(), rect.center().y());
    const QPointF bottom(rect.center().x(), rect.bottom());
    const QPointF left(rect.left(), rect.center().y());
    path.moveTo(top);
    path.lineTo(right);
    path.lineTo(bottom);
    path.lineTo(left);
    path.closeSubpath();
    return path;
}

}  // namespace

GameWidget::GameWidget(GameController *controller, QWidget *parent)
    : QWidget(parent), controller_(controller) {
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(960, 720);
    setStyleSheet("background-color: #020617;");

    soundToggleButton_ = new QPushButton(this);
    soundToggleButton_->setCursor(Qt::PointingHandCursor);
    soundToggleButton_->setFocusPolicy(Qt::NoFocus);
    soundToggleButton_->setStyleSheet(
        "QPushButton {"
        "  background-color: rgba(15, 23, 42, 220);"
        "  color: #f8fafc;"
        "  border: 3px solid #67e8f9;"
        "  padding: 6px 12px;"
        "  font: 700 12px 'Menlo';"
        "}"
        "QPushButton:hover {"
        "  background-color: rgba(8, 47, 73, 235);"
        "}");
    connect(soundToggleButton_, &QPushButton::clicked, controller_, &GameController::toggleSoundEnabled);
    connect(controller_, &GameController::settingsChanged, this, &GameWidget::syncSoundButton);
    syncSoundButton();
    layoutControls();

    connect(controller_, &GameController::sessionChanged, this, [this]() {
        advanceImpactAnimation();
        update();
    });
    connect(controller_, &GameController::impactTriggered, this, &GameWidget::startImpact);
}

void GameWidget::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), QColor("#020617"));

    painter.save();
    if (impactDurationMs_ > 0 && impactElapsedMs_ < impactDurationMs_) {
        const qreal progress = static_cast<qreal>(impactElapsedMs_) / static_cast<qreal>(impactDurationMs_);
        const qreal decay = 1.0 - progress;
        if (currentImpactKind_ == GameController::ImpactKind::Teleport) {
            const qreal shakeX = std::sin(progress * 86.0) * impactAmplitude_ * decay;
            const qreal shakeY = std::cos(progress * 63.0) * impactAmplitude_ * decay * 0.48;
            painter.translate(shakeX, shakeY);
        } else {
            const qreal burst = std::sin(progress * 10.5) * impactAmplitude_ * decay;
            const qreal shakeX = std::sin(progress * 58.0) * burst;
            const qreal shakeY = std::cos(progress * 46.0) * burst * 0.65;
            const qreal squash = 1.0 - impactSquashStrength_ * std::exp(-progress * 10.0);
            const qreal rebound = 1.0 + 0.035 * std::sin(progress * 8.5) * decay;

            painter.translate(rect().center());
            painter.translate(shakeX, shakeY);
            painter.scale(squash * rebound, (2.0 - squash) * rebound);
            painter.translate(-rect().center());
        }
    }

    QRect hudRect = rect().adjusted(24, 16, -24, -rect().height() + 110);
    QRect mapRect = rect().adjusted(24, 122, -24, -24);

    drawHud(painter, hudRect);
    drawMap(painter, mapRect);
    painter.restore();

    if (impactDurationMs_ > 0 && impactElapsedMs_ < impactDurationMs_) {
        const qreal progress = static_cast<qreal>(impactElapsedMs_) / static_cast<qreal>(impactDurationMs_);
        const qreal decay = 1.0 - progress;

        QRadialGradient gradient(rect().center(), rect().width() * 0.42);
        QColor inner = impactColor_;
        inner.setAlpha(static_cast<int>(impactFlashStrength_ * decay));
        QColor outer = impactColor_;
        outer.setAlpha(0);
        gradient.setColorAt(0.0, inner);
        gradient.setColorAt(0.55,
                            QColor(inner.red(), inner.green(), inner.blue(), static_cast<int>(impactFlashStrength_ * 0.38 * decay)));
        gradient.setColorAt(1.0, outer);

        painter.setPen(Qt::NoPen);
        painter.setBrush(gradient);
        painter.drawEllipse(QPointF(rect().center()), rect().width() * 0.34, rect().height() * 0.34);

        QColor flash = impactColor_;
        flash.setAlpha(static_cast<int>(impactFlashStrength_ * 0.48 * decay));
        painter.fillRect(rect(), flash);

        if (currentImpactKind_ == GameController::ImpactKind::Teleport) {
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(QColor(103, 232, 249, static_cast<int>(120 * decay)), 4));
            painter.drawRect(rect().adjusted(10, 10, -10, -10));
        }
    }
}

void GameWidget::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Escape) {
        emit pauseRequested();
        event->accept();
        return;
    }

    const auto direction = directionForKey(event->key());
    if (direction != game::Direction::None) {
        controller_->setDirection(direction);
        event->accept();
        return;
    }

    if (event->key() == Qt::Key_Space) {
        controller_->clearDirection();
        event->accept();
        return;
    }

    QWidget::keyPressEvent(event);
}

void GameWidget::keyReleaseEvent(QKeyEvent *event) {
    const auto direction = directionForKey(event->key());
    if (direction != game::Direction::None) {
        controller_->clearDirection();
        event->accept();
        return;
    }

    QWidget::keyReleaseEvent(event);
}

void GameWidget::showEvent(QShowEvent *event) {
    QWidget::showEvent(event);
    layoutControls();
    syncSoundButton();
    setFocus();
}

void GameWidget::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    layoutControls();
}

void GameWidget::startImpact(GameController::ImpactKind impactKind) {
    currentImpactKind_ = impactKind;
    switch (impactKind) {
        case GameController::ImpactKind::Teleport:
            impactDurationMs_ = 170;
            impactColor_ = QColor("#67e8f9");
            impactAmplitude_ = 11.5;
            impactFlashStrength_ = 42.0;
            impactSquashStrength_ = 0.0;
            break;
        case GameController::ImpactKind::LevelBurst:
            impactDurationMs_ = 220;
            impactColor_ = QColor("#dcfce7");
            impactAmplitude_ = 10.0;
            impactFlashStrength_ = 145.0;
            impactSquashStrength_ = 0.11;
            break;
    }
    impactElapsedMs_ = 0;
}

void GameWidget::advanceImpactAnimation() {
    if (impactDurationMs_ <= 0 || impactElapsedMs_ >= impactDurationMs_) {
        return;
    }

    impactElapsedMs_ += 16;
    if (impactElapsedMs_ > impactDurationMs_) {
        impactElapsedMs_ = impactDurationMs_;
    }
}

void GameWidget::drawHud(QPainter &painter, const QRect &rect) {
    const auto &session = controller_->session();
    painter.save();
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(255, 255, 255, 18));
    painter.drawRoundedRect(rect, 18, 18);

    painter.setPen(Qt::white);
    painter.setFont(QFont("Helvetica", 13, QFont::Bold));
    painter.drawText(rect.adjusted(18, 12, -18, -12),
                     Qt::AlignLeft | Qt::AlignTop,
                     QString("Level %1    Score %2    Time %3s")
                         .arg(session.level())
                         .arg(session.score())
                         .arg(session.elapsedMs() / 1000));

    painter.setFont(QFont("Helvetica", 11));
    QString status = "Status: Running";
    if (session.player().isInvincible()) {
        status += QString(" | Invincible %1.%2s")
                      .arg(session.player().invincibilityRemainingMs() / 1000)
                      .arg((session.player().invincibilityRemainingMs() % 1000) / 100);
    }
    if (session.player().speedBoostRemainingMs() > 0) {
        status += " | Speed Boost";
    }
    if (session.player().slowEnemyRemainingMs() > 0) {
        status += " | Enemy Slowed";
    }

    painter.drawText(rect.adjusted(18, 46, -18, -12), Qt::AlignLeft | Qt::AlignTop, status);
    painter.drawText(rect.adjusted(18, 72, -18, -12),
                     Qt::AlignLeft | Qt::AlignTop,
                     "Blue = 5s invincibility, Orange = speed boost, Purple = slow enemy, Cyan = fixed teleporter");
    painter.drawText(rect.adjusted(18, 72, -18, -12),
                     Qt::AlignRight | Qt::AlignTop,
                     controller_->settings().soundEnabled ? "Sound On" : "Sound Off");
    painter.restore();
}

void GameWidget::drawMap(QPainter &painter, const QRect &rect) {
    const auto &session = controller_->session();
    const auto &map = session.map();
    if (map.rows() == 0 || map.cols() == 0) {
        return;
    }

    const int tile = std::min(rect.width() / map.cols(), rect.height() / map.rows());
    const int mapWidth = tile * map.cols();
    const int mapHeight = tile * map.rows();
    const int originX = rect.x() + (rect.width() - mapWidth) / 2;
    const int originY = rect.y() + (rect.height() - mapHeight) / 2;
    const qreal pulse = normalizedPulse(session.elapsedMs(), 0.011);
    const qreal slowPulse = normalizedPulse(session.elapsedMs(), 0.0065);

    painter.save();
    painter.setPen(Qt::NoPen);

    for (int row = 0; row < map.rows(); ++row) {
        for (int col = 0; col < map.cols(); ++col) {
            QRect cellRect(originX + col * tile, originY + row * tile, tile - 1, tile - 1);
            const auto cell = map.cellAt({row, col});
            QColor color = QColor("#111827");
            if (cell == maze::CellType::Wall) {
                color = QColor("#334155");
            }
            painter.setBrush(color);
            painter.drawRect(cellRect);
        }
    }

    const QRectF exitGlowRect(originX + map.exit().col * tile + tile * 0.08,
                              originY + map.exit().row * tile + tile * 0.08,
                              tile * 0.84,
                              tile * 0.84);
    drawGlowRoundedRect(painter, exitGlowRect, QColor("#22c55e"), 3, 2.0, 8.0);
    painter.setBrush(Qt::NoBrush);
    for (int ring = 0; ring < 3; ++ring) {
        const qreal ringPulse = std::fmod(slowPulse + ring * 0.26, 1.0);
        QColor ringColor("#86efac");
        ringColor.setAlpha(static_cast<int>(90 * (1.0 - ringPulse)));
        painter.setPen(QPen(ringColor, std::max(1, tile / 16)));
        painter.drawEllipse(exitGlowRect.center(),
                            exitGlowRect.width() * (0.34 + ringPulse * 0.28),
                            exitGlowRect.height() * (0.34 + ringPulse * 0.28));
    }
    painter.setPen(Qt::NoPen);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#15803d"));
    painter.drawRoundedRect(exitGlowRect, 8, 8);
    const QRectF diamondRect(originX + map.exit().col * tile + tile * 0.2,
                             originY + map.exit().row * tile + tile * 0.2,
                             tile * 0.6,
                             tile * 0.6);
    painter.setBrush(QColor("#bbf7d0"));
    painter.drawPath(diamondPath(diamondRect));
    painter.setBrush(QColor(255, 255, 255, 90));
    painter.drawEllipse(QRectF(originX + map.exit().col * tile + tile * 0.36,
                               originY + map.exit().row * tile + tile * 0.22,
                               tile * 0.18,
                               tile * 0.18));
    painter.setPen(QPen(QColor(187, 247, 208, 125), std::max(1, tile / 18)));
    for (int ray = 0; ray < 8; ++ray) {
        const qreal angle = (ray / 8.0) * 6.28318530718 + slowPulse * 1.35;
        const QPointF center = exitGlowRect.center();
        const qreal inner = tile * 0.42;
        const qreal outer = tile * (0.58 + slowPulse * 0.12);
        const QPointF start(center.x() + std::cos(angle) * inner, center.y() + std::sin(angle) * inner);
        const QPointF end(center.x() + std::cos(angle) * outer, center.y() + std::sin(angle) * outer);
        painter.drawLine(start, end);
    }
    painter.setPen(Qt::NoPen);

    for (std::size_t index = 0; index < session.items().size(); ++index) {
        const auto &item = session.items()[index];
        if (!session.shouldRenderItem(index)) {
            continue;
        }
        QRectF itemRect(originX + item.position.col * tile + tile * 0.24,
                        originY + item.position.row * tile + tile * 0.24,
                        tile * 0.52,
                        tile * 0.52);
        drawGlowCircle(painter, itemRect, colorForItem(item.type), 2, 2.0);
        painter.setBrush(colorForItem(item.type));
        painter.drawEllipse(itemRect);
        painter.setBrush(QColor(255, 255, 255, 110));
        painter.drawEllipse(QRectF(itemRect.left() + itemRect.width() * 0.18,
                                   itemRect.top() + itemRect.height() * 0.15,
                                   itemRect.width() * 0.24,
                                   itemRect.height() * 0.24));
    }

    painter.setPen(Qt::NoPen);
    for (const auto &teleporter : session.teleporters()) {
        QRectF teleporterRect(originX + teleporter.col * tile + tile * 0.14,
                              originY + teleporter.row * tile + tile * 0.14,
                              tile * 0.72,
                              tile * 0.72);
        drawGlowRoundedRect(painter, teleporterRect, teleporterColor(), 4, 2.2, 8.0);

        painter.setBrush(QColor("#0f172a"));
        painter.drawRoundedRect(teleporterRect, 10, 10);

        painter.setPen(QPen(QColor("#67e8f9"), std::max(2, tile / 10)));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(teleporterRect.adjusted(tile * 0.06, tile * 0.06, -tile * 0.06, -tile * 0.06), 9, 9);

        painter.setPen(QPen(QColor(255, 255, 255, 160), std::max(1, tile / 18)));
        painter.drawArc(teleporterRect.adjusted(tile * 0.12, tile * 0.12, -tile * 0.12, -tile * 0.12), 35 * 16, 110 * 16);
        painter.drawArc(teleporterRect.adjusted(tile * 0.12, tile * 0.12, -tile * 0.12, -tile * 0.12), 215 * 16, 110 * 16);

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(255, 255, 255, 80));
        painter.drawEllipse(QRectF(teleporterRect.left() + tile * 0.18,
                                   teleporterRect.top() + tile * 0.12,
                                   tile * 0.14,
                                   tile * 0.14));
    }

    QRectF enemyShadowRect(originX + session.enemy().position().col * tile + tile * 0.2,
                           originY + session.enemy().position().row * tile + tile * 0.24,
                           tile * 0.62,
                           tile * 0.62);
    painter.setBrush(QColor(0, 0, 0, 70));
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(enemyShadowRect.translated(tile * 0.04, tile * 0.06));
    QRectF enemyRect(originX + session.enemy().position().col * tile + tile * 0.14,
                     originY + session.enemy().position().row * tile + tile * 0.14,
                     tile * 0.72,
                     tile * 0.72);
    drawGlowCircle(painter, enemyRect, QColor("#ef4444"), 2, 1.8);
    painter.setBrush(QColor("#7f1d1d"));
    painter.drawEllipse(enemyRect);
    painter.setPen(QPen(QColor("#fecaca"), std::max(2, tile / 12)));
    painter.setBrush(QColor("#ef4444"));
    painter.drawEllipse(enemyRect.adjusted(tile * 0.05, tile * 0.05, -tile * 0.05, -tile * 0.05));
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#fff1f2"));
    painter.drawEllipse(QRectF(enemyRect.left() + tile * 0.18, enemyRect.top() + tile * 0.22, tile * 0.11, tile * 0.11));
    painter.drawEllipse(QRectF(enemyRect.left() + tile * 0.43, enemyRect.top() + tile * 0.22, tile * 0.11, tile * 0.11));

    QColor playerColor = session.player().isInvincible() ? QColor("#22d3ee") : QColor("#10b981");
    QRectF playerShadowRect(originX + session.player().position().col * tile + tile * 0.18,
                            originY + session.player().position().row * tile + tile * 0.22,
                            tile * 0.66,
                            tile * 0.66);
    painter.setBrush(QColor(0, 0, 0, 65));
    painter.drawEllipse(playerShadowRect.translated(tile * 0.04, tile * 0.06));
    QRectF playerRect(originX + session.player().position().col * tile + tile * 0.14,
                      originY + session.player().position().row * tile + tile * 0.14,
                      tile * 0.72,
                      tile * 0.72);
    drawGlowRoundedRect(painter, playerRect, playerColor, session.player().isInvincible() ? 4 : 2, 1.8, 7.0);
    painter.setBrush(playerColor);
    painter.setPen(QPen(QColor(255, 255, 255, session.player().isInvincible() ? 220 : 160), std::max(2, tile / 12)));
    painter.drawRoundedRect(playerRect, 8, 8);
    painter.setPen(Qt::NoPen);
    painter.setBrush(session.player().isInvincible() ? QColor("#ecfeff") : QColor("#d1fae5"));
    painter.drawRoundedRect(playerRect.adjusted(tile * 0.07, tile * 0.07, -tile * 0.07, -tile * 0.07), 7, 7);
    painter.setBrush(QColor(255, 255, 255, 120));
    painter.drawRoundedRect(QRectF(playerRect.left() + tile * 0.14,
                                   playerRect.top() + tile * 0.12,
                                   tile * 0.18,
                                   tile * 0.12),
                            4,
                            4);

    if (session.player().isInvincible()) {
        const qreal auraGrow = tile * (0.14 + pulse * 0.08);
        const QRectF auraRect = playerRect.adjusted(-auraGrow, -auraGrow, auraGrow, auraGrow);
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(QColor(125, 211, 252, 175), std::max(2, tile / 14)));
        painter.drawEllipse(auraRect);
        painter.setPen(QPen(QColor(255, 255, 255, 105), std::max(1, tile / 18), Qt::DashLine));
        painter.drawEllipse(auraRect.adjusted(-tile * 0.05, -tile * 0.05, tile * 0.05, tile * 0.05));

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(255, 255, 255, static_cast<int>(120 + 60 * pulse)));
        for (int spark = 0; spark < 4; ++spark) {
            const qreal angle = (spark / 4.0) * 6.28318530718 + session.elapsedMs() * 0.01;
            const qreal radius = tile * 0.52;
            const QPointF center = playerRect.center();
            painter.drawEllipse(QRectF(center.x() + std::cos(angle) * radius - tile * 0.05,
                                       center.y() + std::sin(angle) * radius - tile * 0.05,
                                       tile * 0.1,
                                       tile * 0.1));
        }
    }

    painter.restore();
}

game::Direction GameWidget::directionForKey(int key) const {
    switch (key) {
        case Qt::Key_W:
        case Qt::Key_Up:
            return game::Direction::Up;
        case Qt::Key_S:
        case Qt::Key_Down:
            return game::Direction::Down;
        case Qt::Key_A:
        case Qt::Key_Left:
            return game::Direction::Left;
        case Qt::Key_D:
        case Qt::Key_Right:
            return game::Direction::Right;
        default:
            return game::Direction::None;
    }
}

void GameWidget::layoutControls() {
    if (soundToggleButton_ == nullptr) {
        return;
    }

    soundToggleButton_->setFixedSize(132, 38);
    soundToggleButton_->move(width() - soundToggleButton_->width() - 36, 30);
    soundToggleButton_->raise();
}

void GameWidget::syncSoundButton() {
    if (soundToggleButton_ == nullptr) {
        return;
    }

    soundToggleButton_->setText(controller_->settings().soundEnabled ? "SOUND: ON" : "SOUND: OFF");
}
