#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <memory>
#include <string>
#include "IBankObserver.h"
#include "core/GameManager.h"
#include "core/SQLiteStorage.h"
#include "core/GameFactory.h"
#include "BankAccount.h"

namespace Ui {
class MainWindow;
}

class BlackjackWindow;
class PokerWindow;
class BaccaratWindow;
class StatisticsWindow;
class QShowEvent;

class MainWindow : public QMainWindow, public IBankObserver
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;



private:
    Ui::MainWindow* ui;

    int playerId = 1; // Default persistent player ID

    SQLiteStorage storage; // Manages database operations
    GameFactory factory; // Creates registered games
    std::unique_ptr<BankAccount> bank; // Manages player balance
    GameManager manager; // Manages the active game

    BlackjackWindow* blackjackWindow = nullptr;
    PokerWindow* pokerWindow = nullptr;
    BaccaratWindow* baccaratWindow = nullptr;
    StatisticsWindow* statisticsWindow = nullptr;

    template<typename WindowType>
    void openGame(
            const std::string& gameName,
            WindowType*& window,
            bool wagerBeforeOpening = true
        );

private slots:
    void openBlackjack();
    void openPoker();
    void openBaccarat();
    void onBalanceChanged(Money newBalance) override;
    void openStatistics();
    void updateBankBalance();
};

#endif // MAINWINDOW_H