#ifndef BACCARATWINDOW_H
#define BACCARATWINDOW_H

#include "GameWindow.h"
#include "core/GameManager.h"
#include "core/GameSnapshot.h"

#include <QHBoxLayout>

namespace Ui {
class Dialog;
}

class BaccaratWindow : public GameWindow
{
    Q_OBJECT

public:
    explicit BaccaratWindow(
        GameManager& manager,
        QWidget* parent = nullptr
        );

    ~BaccaratWindow() override;

private slots:

    void onDeal();

private:

    Ui::Dialog* ui;

    GameManager& manager;

    QHBoxLayout* playerCardsLayout = nullptr;
    QHBoxLayout* bankerCardsLayout = nullptr;

    // Display methods
    void updateLabels();
    void updateScores();
    void updateButtons();
    void finishRoundDisplay();
    void clearDisplayedCards();
};

#endif