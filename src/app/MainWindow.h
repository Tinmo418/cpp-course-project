#pragma once

#include "src/app/AudioEngine.h"
#include "src/app/PauseDialog.h"
#include "src/app/ResultScreen.h"
#include "src/app/TitleScreen.h"
#include "src/game/GameController.h"
#include "src/game/GameWidget.h"

#include <QMainWindow>

class QStackedWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void showPauseDialog();
    void syncTitle();
    void syncResult();

    GameController controller_;
    AudioEngine *audioEngine_ = nullptr;
    QStackedWidget *stack_ = nullptr;
    TitleScreen *titleScreen_ = nullptr;
    GameWidget *gameWidget_ = nullptr;
    ResultScreen *resultScreen_ = nullptr;
};
