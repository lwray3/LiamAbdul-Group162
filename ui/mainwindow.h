#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "core/GameManager.h"
#include "core/SQLiteStorage.h"
#include "core/GameManager.h"
#include "statisticswindow.h"
namespace Ui {
class MainWindow;
}

class BlackjackWindow;
class PokerWindow;
class BaccaratWindow;

class MainWindow : public QMainWindow
{
    Q_OBJECT

private:
    SQLiteStorage storage;
    GameManager manager;
    StatisticsWindow* statisticsWindow = nullptr;
    Ui::MainWindow *ui;
    BlackjackWindow *blackjackWindow = nullptr;
    PokerWindow *pokerWindow = nullptr;
    BaccaratWindow *baccaratWindow = nullptr;

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

signals:
    void baccaratRoundFinished(
        int playerScore,
        int bankerScore
        );

    void blackjackRoundFinished(
        bool playerWon,
        bool tied
        );

    void pokerRoundFinished(
        bool playerWon,
        bool tied
        );

private slots:
    void openBlackjack();
    void openPoker();
    void openBaccarat();
    void openStatistics();
};

#endif
