#pragma once

#include "src/data/Repositories.h"

#include <QPushButton>
#include <QTimer>
#include <QWidget>

class QLabel;
class QFrame;

class TitleScreen : public QWidget {
    Q_OBJECT

public:
    explicit TitleScreen(QWidget *parent = nullptr);

    void updateSummary(const data::Records &records, const data::Settings &settings);

    QPushButton *startButton() const;
    QPushButton *quitButton() const;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QLabel *summaryLabel_ = nullptr;
    QLabel *startHintLabel_ = nullptr;
    QPushButton *startButton_ = nullptr;
    QPushButton *quitButton_ = nullptr;
    QTimer animationTimer_;
    int animationFrame_ = 0;
    bool promptVisible_ = true;
};
