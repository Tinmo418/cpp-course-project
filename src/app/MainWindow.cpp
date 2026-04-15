#include "src/app/MainWindow.h"

#include <QCloseEvent>
#include <QDir>
#include <QStackedWidget>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    resize(controller_.settings().windowWidth, controller_.settings().windowHeight);
    setWindowTitle("Maze Chase Prototype");
    audioEngine_ = new AudioEngine(QDir::currentPath() + "/data", this);
    audioEngine_->setMasterVolume(controller_.settings().masterVolume);
    audioEngine_->setSoundEnabled(controller_.settings().soundEnabled);

    stack_ = new QStackedWidget(this);
    setCentralWidget(stack_);

    titleScreen_ = new TitleScreen(this);
    gameWidget_ = new GameWidget(&controller_, this);
    resultScreen_ = new ResultScreen(this);

    stack_->addWidget(titleScreen_);
    stack_->addWidget(gameWidget_);
    stack_->addWidget(resultScreen_);
    stack_->setCurrentWidget(titleScreen_);

    syncTitle();
    syncResult();

    connect(titleScreen_->startButton(), &QPushButton::clicked, &controller_, &GameController::startNewRun);
    connect(titleScreen_->quitButton(), &QPushButton::clicked, this, &QWidget::close);
    connect(resultScreen_->reviveButton(), &QPushButton::clicked, &controller_, &GameController::reviveCurrentLevel);
    connect(resultScreen_->retryButton(), &QPushButton::clicked, &controller_, &GameController::startNewRun);
    connect(resultScreen_->titleButton(), &QPushButton::clicked, &controller_, &GameController::backToTitle);
    connect(gameWidget_, &GameWidget::pauseRequested, this, &MainWindow::showPauseDialog);
    connect(&controller_, &GameController::soundTriggered, audioEngine_, &AudioEngine::playCue);
    connect(&controller_, &GameController::sessionChanged, this, [this]() {
        audioEngine_->syncGameplay(controller_.session(), controller_.isPaused());
    });
    connect(&controller_, &GameController::settingsChanged, this, [this]() {
        audioEngine_->setSoundEnabled(controller_.settings().soundEnabled);
        audioEngine_->syncGameplay(controller_.session(), controller_.isPaused());
        syncTitle();
    });

    connect(&controller_, &GameController::viewChanged, this, [this](GameController::View view) {
        audioEngine_->setView(view);
        switch (view) {
            case GameController::View::Title:
                syncTitle();
                stack_->setCurrentWidget(titleScreen_);
                break;
            case GameController::View::Game:
                stack_->setCurrentWidget(gameWidget_);
                gameWidget_->setFocus();
                break;
            case GameController::View::Result:
                syncResult();
                stack_->setCurrentWidget(resultScreen_);
                break;
        }
    });

    connect(&controller_, &GameController::recordsChanged, this, [this]() {
        syncTitle();
        syncResult();
    });
}

void MainWindow::closeEvent(QCloseEvent *event) {
    controller_.saveWindowSize(width(), height());
    QMainWindow::closeEvent(event);
}

void MainWindow::showPauseDialog() {
    if (stack_->currentWidget() != gameWidget_ || controller_.session().state() != game::RunState::Running ||
        controller_.isPaused()) {
        return;
    }

    controller_.pauseGame();
    audioEngine_->syncGameplay(controller_.session(), true);

    PauseDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        controller_.resumeGame();
        audioEngine_->syncGameplay(controller_.session(), false);
        gameWidget_->setFocus();
        return;
    }

    controller_.backToTitle();
}

void MainWindow::syncTitle() {
    titleScreen_->updateSummary(controller_.records(), controller_.settings());
}

void MainWindow::syncResult() {
    resultScreen_->updateResult(controller_.records(), controller_.session().score(), controller_.session().level());
}
