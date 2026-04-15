#include "src/app/ResultScreen.h"

#include <QLabel>
#include <QVBoxLayout>

ResultScreen::ResultScreen(QWidget *parent) : QWidget(parent) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(36, 36, 36, 36);
    layout->setSpacing(18);

    auto *panel = new QFrame(this);
    panel->setObjectName("resultPanel");
    auto *panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(28, 26, 28, 24);
    panelLayout->setSpacing(14);

    auto *title = new QLabel("RUN FINISHED", panel);
    title->setAlignment(Qt::AlignCenter);
    title->setObjectName("resultTitle");

    resultLabel_ = new QLabel(panel);
    resultLabel_->setAlignment(Qt::AlignCenter);
    resultLabel_->setWordWrap(true);
    resultLabel_->setObjectName("resultBody");

    reviveButton_ = new QPushButton("REVIVE THIS LEVEL", panel);
    reviveButton_->setObjectName("reviveButton");
    reviveButton_->setMinimumHeight(44);
    retryButton_ = new QPushButton("TRY AGAIN", panel);
    retryButton_->setObjectName("retryButton");
    retryButton_->setMinimumHeight(44);
    titleButton_ = new QPushButton("BACK TO TITLE", panel);
    titleButton_->setObjectName("titleButton");
    titleButton_->setMinimumHeight(40);

    layout->addStretch();
    panelLayout->addWidget(title);
    panelLayout->addWidget(resultLabel_);
    panelLayout->addWidget(reviveButton_);
    panelLayout->addWidget(retryButton_);
    panelLayout->addWidget(titleButton_);
    layout->addWidget(panel);
    layout->addStretch();

    setStyleSheet(
        "ResultScreen {"
        "  background: qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #0f172a, stop:1 #172554);"
        "}"
        "#resultPanel {"
        "  background-color: rgba(15, 23, 42, 220);"
        "  border: 5px solid #fef08a;"
        "  border-radius: 12px;"
        "}"
        "#resultTitle {"
        "  color: #fef08a;"
        "  font: 700 28px 'Courier New';"
        "  letter-spacing: 3px;"
        "}"
        "#resultBody {"
        "  color: #e2e8f0;"
        "  font: 16px 'Courier New';"
        "}"
        "#reviveButton {"
        "  background-color: #38bdf8;"
        "  color: #082f49;"
        "  border: 4px solid #e0f2fe;"
        "  font: 700 16px 'Courier New';"
        "}"
        "#retryButton {"
        "  background-color: #22c55e;"
        "  color: #04110a;"
        "  border: 4px solid #f0fdf4;"
        "  font: 700 16px 'Courier New';"
        "}"
        "#titleButton {"
        "  background-color: #ef4444;"
        "  color: white;"
        "  border: 4px solid #fee2e2;"
        "  font: 700 16px 'Courier New';"
        "}");
}

void ResultScreen::updateResult(const data::Records &records, int finalScore, int finalLevel) {
    resultLabel_->setText(
        QString("Final Score: %1\nReached Level: %2\nBest Score: %3\nHighest Level Record: %4\nYou can revive to replay this level.")
            .arg(finalScore)
            .arg(finalLevel)
            .arg(records.bestScore)
            .arg(records.highestLevel));
}

QPushButton *ResultScreen::reviveButton() const {
    return reviveButton_;
}

QPushButton *ResultScreen::retryButton() const {
    return retryButton_;
}

QPushButton *ResultScreen::titleButton() const {
    return titleButton_;
}
