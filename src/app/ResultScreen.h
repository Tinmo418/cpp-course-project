#pragma once

#include "src/data/Repositories.h"

#include <QPushButton>
#include <QWidget>

class QLabel;

class ResultScreen : public QWidget {
    Q_OBJECT

public:
    explicit ResultScreen(QWidget *parent = nullptr);

    void updateResult(const data::Records &records, int finalScore, int finalLevel);

    QPushButton *reviveButton() const;
    QPushButton *retryButton() const;
    QPushButton *titleButton() const;

private:
    QLabel *resultLabel_ = nullptr;
    QPushButton *reviveButton_ = nullptr;
    QPushButton *retryButton_ = nullptr;
    QPushButton *titleButton_ = nullptr;
};
