#include "src/app/PauseDialog.h"

#include <QDialogButtonBox>
#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

PauseDialog::PauseDialog(QWidget *parent) : QDialog(parent) {
    setModal(true);
    setWindowTitle("Paused");
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setMinimumSize(360, 260);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(22, 22, 22, 22);

    auto *panel = new QFrame(this);
    panel->setObjectName("pausePanel");
    auto *panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(22, 20, 22, 20);
    panelLayout->setSpacing(14);

    auto *title = new QLabel("PAUSE", panel);
    title->setAlignment(Qt::AlignCenter);
    title->setObjectName("pauseTitle");

    auto *subtitle = new QLabel("Take a breath. Continue the run or return to the title screen.", panel);
    subtitle->setWordWrap(true);
    subtitle->setAlignment(Qt::AlignCenter);
    subtitle->setObjectName("pauseSubtitle");

    auto *buttonBox = new QDialogButtonBox(panel);
    auto *continueButton = buttonBox->addButton("CONTINUE", QDialogButtonBox::AcceptRole);
    auto *exitButton = buttonBox->addButton("EXIT RUN", QDialogButtonBox::DestructiveRole);
    continueButton->setObjectName("continueButton");
    exitButton->setObjectName("exitButton");
    continueButton->setMinimumHeight(42);
    exitButton->setMinimumHeight(42);

    panelLayout->addWidget(title);
    panelLayout->addWidget(subtitle);
    panelLayout->addSpacing(8);
    panelLayout->addWidget(continueButton);
    panelLayout->addWidget(exitButton);

    layout->addWidget(panel);

    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(exitButton, &QPushButton::clicked, this, &QDialog::reject);

    setStyleSheet(
        "PauseDialog {"
        "  background-color: rgba(12, 24, 36, 220);"
        "}"
        "#pausePanel {"
        "  background: qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #10243a, stop:1 #0b1423);"
        "  border: 4px solid #f8fafc;"
        "  border-radius: 10px;"
        "}"
        "#pauseTitle {"
        "  color: #fef08a;"
        "  font: 700 28px 'Courier New';"
        "  letter-spacing: 3px;"
        "}"
        "#pauseSubtitle {"
        "  color: #dbeafe;"
        "  font: 15px 'Courier New';"
        "}"
        "#continueButton {"
        "  background-color: #22c55e;"
        "  color: #04110a;"
        "  border: 3px solid #f0fdf4;"
        "  font: 700 16px 'Courier New';"
        "}"
        "#continueButton:hover {"
        "  background-color: #4ade80;"
        "}"
        "#exitButton {"
        "  background-color: #ef4444;"
        "  color: white;"
        "  border: 3px solid #fee2e2;"
        "  font: 700 16px 'Courier New';"
        "}"
        "#exitButton:hover {"
        "  background-color: #f87171;"
        "}");
}
