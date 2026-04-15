#include "src/app/TitleScreen.h"

#include <QFrame>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>
#include <QVBoxLayout>

#include <array>

namespace {

void drawPixelMaze(QPainter &painter, const QRect &rect) {
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, false);

    QPen mazePen(QColor("#1d4ed8"));
    mazePen.setWidth(6);
    painter.setPen(mazePen);

    const QRect mazeRect = rect.adjusted(28, 26, -28, -24);
    const int lane = 22;

    painter.drawRect(mazeRect);
    painter.drawRect(mazeRect.adjusted(34, 28, -34, -28));
    painter.drawLine(mazeRect.left() + lane, mazeRect.center().y(), mazeRect.right() - lane, mazeRect.center().y());
    painter.drawLine(mazeRect.center().x(), mazeRect.top() + lane, mazeRect.center().x(), mazeRect.bottom() - lane);
    painter.drawLine(mazeRect.left() + 88, mazeRect.top() + 76, mazeRect.right() - 88, mazeRect.top() + 76);
    painter.drawLine(mazeRect.left() + 88, mazeRect.bottom() - 76, mazeRect.right() - 88, mazeRect.bottom() - 76);
    painter.drawLine(mazeRect.left() + 132, mazeRect.top() + 76, mazeRect.left() + 132, mazeRect.bottom() - 76);
    painter.drawLine(mazeRect.right() - 132, mazeRect.top() + 76, mazeRect.right() - 132, mazeRect.bottom() - 76);

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#fde047"));
    const int pellet = 6;
    for (int x = mazeRect.left() + 18; x < mazeRect.right() - 18; x += 32) {
        painter.drawRect(x, mazeRect.center().y() - pellet / 2, pellet, pellet);
    }
    for (int y = mazeRect.top() + 18; y < mazeRect.bottom() - 18; y += 32) {
        painter.drawRect(mazeRect.center().x() - pellet / 2, y, pellet, pellet);
    }
    painter.restore();
}

void drawPacman(QPainter &painter, const QPointF &center, qreal radius, int frame) {
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#facc15"));

    const int mouth = (frame % 4 < 2) ? 70 : 35;
    QRectF body(center.x() - radius, center.y() - radius, radius * 2.0, radius * 2.0);
    painter.drawPie(body, mouth * 8, (360 - mouth * 2) * 16);
    painter.restore();
}

void drawGhost(QPainter &painter, const QPointF &topLeft, const QColor &color) {
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);

    const QRectF body(topLeft.x(), topLeft.y(), 42, 42);
    painter.drawRect(QRectF(body.left(), body.top() + 10, body.width(), body.height() - 10));
    painter.drawEllipse(QRectF(body.left(), body.top(), body.width(), 24));

    painter.setBrush(Qt::white);
    painter.drawRect(QRectF(body.left() + 10, body.top() + 14, 7, 10));
    painter.drawRect(QRectF(body.left() + 23, body.top() + 14, 7, 10));
    painter.setBrush(QColor("#1d4ed8"));
    painter.drawRect(QRectF(body.left() + 13, body.top() + 17, 3, 5));
    painter.drawRect(QRectF(body.left() + 26, body.top() + 17, 3, 5));
    painter.restore();
}

}  // namespace

TitleScreen::TitleScreen(QWidget *parent) : QWidget(parent) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(42, 34, 42, 34);
    layout->setSpacing(14);

    auto *hero = new QFrame(this);
    hero->setObjectName("heroPanel");
    auto *heroLayout = new QVBoxLayout(hero);
    heroLayout->setContentsMargins(30, 26, 30, 24);
    heroLayout->setSpacing(8);

    const QFont fixedFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    const QString pixelFontFamily = fixedFont.family() == "Monospace" ? "Menlo" : fixedFont.family();

    auto *badge = new QLabel("INSERT COIN  |  1 PLAYER", hero);
    badge->setAlignment(Qt::AlignCenter);
    badge->setObjectName("heroBadge");
    badge->setFont(QFont(pixelFontFamily, 12, QFont::Bold));

    auto *title = new QLabel("MAZE CHASE", hero);
    title->setAlignment(Qt::AlignCenter);
    title->setObjectName("heroTitle");
    title->setFont(QFont(pixelFontFamily, 30, QFont::Bold));

    auto *subtitle = new QLabel("EAT ORBS. OUTRUN THE HUNTER. HIT THE EXIT.", hero);
    subtitle->setAlignment(Qt::AlignCenter);
    subtitle->setObjectName("heroSubtitle");
    subtitle->setFont(QFont(pixelFontFamily, 13, QFont::Bold));

    startHintLabel_ = new QLabel("PRESS START", hero);
    startHintLabel_->setAlignment(Qt::AlignCenter);
    startHintLabel_->setObjectName("heroHint");
    startHintLabel_->setFont(QFont(pixelFontFamily, 15, QFont::Bold));

    auto *controlHint = new QLabel("ARROWS / WASD MOVE   |   ESC PAUSE   |   CYAN GATES = ESCAPE ROUTE", hero);
    controlHint->setAlignment(Qt::AlignCenter);
    controlHint->setObjectName("controlHint");
    controlHint->setFont(QFont(pixelFontFamily, 11, QFont::Bold));

    heroLayout->addWidget(badge);
    heroLayout->addWidget(title);
    heroLayout->addWidget(subtitle);
    heroLayout->addWidget(startHintLabel_);
    heroLayout->addWidget(controlHint);

    auto *infoPanel = new QFrame(this);
    infoPanel->setObjectName("infoPanel");
    auto *infoLayout = new QHBoxLayout(infoPanel);
    infoLayout->setContentsMargins(18, 18, 18, 18);
    infoLayout->setSpacing(18);

    auto *leftColumn = new QVBoxLayout();
    auto *modeTitle = new QLabel("HOW TO PLAY", infoPanel);
    modeTitle->setObjectName("panelHeader");
    modeTitle->setFont(QFont(pixelFontFamily, 13, QFont::Bold));
    auto *mission = new QLabel(
        "BLUE ORB = 5S SHIELD\nORANGE ORB = SPEED UP\nPURPLE ORB = SLOW GHOST\nCYAN GATES HELP YOU ESCAPE",
        infoPanel);
    mission->setWordWrap(true);
    mission->setObjectName("panelBody");
    mission->setFont(QFont(pixelFontFamily, 11, QFont::Bold));
    leftColumn->addWidget(modeTitle);
    leftColumn->addWidget(mission);

    auto *rightColumn = new QVBoxLayout();
    auto *recordTitle = new QLabel("HI-SCORE DATA", infoPanel);
    recordTitle->setObjectName("panelHeader");
    recordTitle->setFont(QFont(pixelFontFamily, 13, QFont::Bold));
    summaryLabel_ = new QLabel(infoPanel);
    summaryLabel_->setAlignment(Qt::AlignCenter);
    summaryLabel_->setWordWrap(true);
    summaryLabel_->setObjectName("panelBody");
    summaryLabel_->setFont(QFont(pixelFontFamily, 11, QFont::Bold));
    rightColumn->addWidget(recordTitle);
    rightColumn->addWidget(summaryLabel_);

    infoLayout->addLayout(leftColumn, 1);
    infoLayout->addLayout(rightColumn, 1);

    startButton_ = new QPushButton("PRESS START", this);
    startButton_->setObjectName("startButton");
    startButton_->setMinimumHeight(48);
    startButton_->setFont(QFont(pixelFontFamily, 14, QFont::Bold));

    quitButton_ = new QPushButton("QUIT GAME", this);
    quitButton_->setObjectName("quitButton");
    quitButton_->setMinimumHeight(44);
    quitButton_->setFont(QFont(pixelFontFamily, 13, QFont::Bold));

    layout->addStretch();
    layout->addWidget(hero);
    layout->addWidget(infoPanel);
    layout->addSpacing(8);
    layout->addWidget(startButton_);
    layout->addWidget(quitButton_);
    layout->addStretch();

    setStyleSheet(
        "TitleScreen { color: #f8fafc; }"
        "#heroPanel {"
        "  background-color: rgba(2, 6, 23, 215);"
        "  border: 4px solid #2563eb;"
        "}"
        "#heroBadge { color: #f472b6; }"
        "#heroTitle { color: #fde047; }"
        "#heroSubtitle { color: #f8fafc; }"
        "#heroHint { color: #facc15; }"
        "#controlHint { color: #93c5fd; }"
        "#infoPanel {"
        "  background-color: rgba(2, 6, 23, 220);"
        "  border: 4px solid #2563eb;"
        "}"
        "#panelHeader { color: #f472b6; }"
        "#panelBody { color: #e2e8f0; }"
        "#startButton {"
        "  background-color: #facc15;"
        "  color: #111827;"
        "  border: 4px solid #fef08a;"
        "}"
        "#startButton:hover { background-color: #fde047; }"
        "#quitButton {"
        "  background-color: #ec4899;"
        "  color: #fff7ed;"
        "  border: 4px solid #f9a8d4;"
        "}"
        "#quitButton:hover { background-color: #f472b6; }");

    animationTimer_.setInterval(150);
    connect(&animationTimer_, &QTimer::timeout, this, [this]() {
        ++animationFrame_;
        promptVisible_ = (animationFrame_ / 2) % 2 == 0;
        startHintLabel_->setVisible(promptVisible_);
        update();
    });
    animationTimer_.start();
}

void TitleScreen::paintEvent(QPaintEvent *event) {
    QWidget::paintEvent(event);

    QPainter painter(this);
    painter.fillRect(rect(), QColor("#020617"));

    drawPixelMaze(painter, rect());

    painter.save();
    painter.setPen(QPen(QColor(255, 255, 255, 22), 1));
    for (int y = 0; y < height(); y += 4) {
        painter.drawLine(0, y, width(), y);
    }
    painter.restore();

    drawPacman(painter, QPointF(width() * 0.17, height() * 0.2), 34.0, animationFrame_);

    static const std::array<QColor, 3> ghostColors = {QColor("#ef4444"), QColor("#38bdf8"), QColor("#f472b6")};
    for (std::size_t i = 0; i < ghostColors.size(); ++i) {
        drawGhost(painter, QPointF(width() * 0.72 + static_cast<int>(i) * 54, height() * 0.14), ghostColors[i]);
    }

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#fde047"));
    for (int i = 0; i < 7; ++i) {
        painter.drawRect(QRectF(width() * 0.21 + i * 18, height() * 0.2 - 3, 5, 5));
    }
}

void TitleScreen::updateSummary(const data::Records &records, const data::Settings &settings) {
    summaryLabel_->setText(
        QString("PLAYER %1\nBEST %2\nSTAGE %3\nVOL %4")
            .arg(QString::fromStdString(settings.playerName).toUpper())
            .arg(records.bestScore)
            .arg(records.highestLevel)
            .arg(settings.masterVolume));
}

QPushButton *TitleScreen::startButton() const {
    return startButton_;
}

QPushButton *TitleScreen::quitButton() const {
    return quitButton_;
}
