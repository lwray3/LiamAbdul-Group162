#include "mainwindow.h"
#include "core/GameFactory.h"
#include "blackjackwindow.h"
#include "pokerwindow.h"
#include "baccaratwindow.h"
#include "ui_mainwindow.h"
#include <QDebug>
#include <QPushButton>
#include "core/BetDialog.h"
#include <memory>
#include <utility>
#include "StatisticsWindow.h"
#include "SQLiteStorage.h"
#include <QMessageBox>
#include "BankAccount.h"
#include <QLocale>
#include "GameRegistration.h"

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
    ui(new Ui::MainWindow),
    storage(),
    bank(nullptr),
    manager(storage)
{
    ui->setupUi(this);

    // Initialize the database
    if (!storage.initialize()) {
        throw std::runtime_error(
            "Failed to initialize database"
            );
    }

    // Create the player's bank account
    bank = std::make_unique<BankAccount>(
        storage,
        playerId
        );

    // Give GameManager access to the bank
    manager.setBankAccount(*bank);
    bank->add(this);
    registerGames(factory);

    connect(
        ui->playBlackjack,
        &QPushButton::clicked,
        this,
        &MainWindow::openBlackjack
        );

    connect(
        ui->playPoker,
        &QPushButton::clicked,
        this,
        &MainWindow::openPoker
        );

    connect(
        ui->playBaccarat,
        &QPushButton::clicked,
        this,
        &MainWindow::openBaccarat
        );

    connect(
        ui->viewStats,
        &QPushButton::clicked,
        this,
        &MainWindow::openStatistics
        );

    // Display the saved bank balance
    updateBankBalance();
}


template<typename WindowType>
void MainWindow::openGame(
    const std::string& gameName,
    WindowType*& window,
    bool wagerBeforeOpening
    )
{
    if (!window) {

        auto game = factory.createGame(gameName); // Create the registered game
        manager.setGame(std::move(game));

        if (wagerBeforeOpening) {

            if (!requestWager(manager, this)) {
                manager.clearGame();
                return;
            }

        } else {

            if (!manager.startBettingRound(0)) {
                manager.clearGame();
                return;
            }
        }

        window = new WindowType(manager, this);

        window->setWindowFlag(Qt::Window, true);

        window->setAttribute(Qt::WA_DeleteOnClose);

        auto* windowSlot = &window; // Store the address of the window pointer

        connect(
            window,
            &GameWindow::backRequested,
            window,
            &QWidget::close
            );

        connect(
            window,
            &QObject::destroyed,
            this,
            [this, windowSlot]() {

                *windowSlot = nullptr;

                try {
                    manager.clearGame();

                    updateBankBalance();
                }
                catch (const std::exception& e) {

                    qCritical() << "Game cleanup failed:"
                                << e.what();

                    QMessageBox::critical(
                        this,
                        "Game Cleanup Error",
                        QString::fromUtf8(e.what())
                        );

                    this->show();

                    // Prevent opening another game while
                    // the previous settlement is unresolved.
                    ui->playBlackjack->setEnabled(false);
                    ui->playPoker->setEnabled(false);
                    ui->playBaccarat->setEnabled(false);

                    return;
                }

                this->show();
                this->raise();
                this->activateWindow();
            }
            );
    }

    window->show();
    window->raise();
    window->activateWindow();

    this->hide();
}

void MainWindow::openBlackjack()
{
    qDebug() << "Play Blackjack button clicked!";

    openGame("Blackjack", blackjackWindow);
}


void MainWindow::openPoker()
{
    qDebug() << "Play Poker button clicked!";

    openGame("Poker", pokerWindow, false);
}


void MainWindow::openBaccarat()
{
    qDebug() << "Play Baccarat button clicked!";

    openGame("Baccarat", baccaratWindow);
}
void MainWindow::onBalanceChanged(Money newBalance)
{
    QLocale locale(
        QLocale::English,
        QLocale::Canada
        );

    QString formattedBalance =
        locale.toCurrencyString(newBalance / 100.0);

    ui->bankBalanceLabel->setText(
        "Bank Balance: " + formattedBalance
        );
}


void MainWindow::updateBankBalance()
{
    if (bank) {
        onBalanceChanged(bank->getBalance());
    }
}

void MainWindow::openStatistics()
{
    if (statisticsWindow != nullptr) {
        statisticsWindow->show();
        statisticsWindow->raise();
        statisticsWindow->activateWindow();
        return;
    }
    statisticsWindow = new StatisticsWindow(storage, this);
    statisticsWindow->setWindowFlag(Qt::Window, true);
    statisticsWindow->setAttribute(Qt::WA_DeleteOnClose);
    connect(statisticsWindow,
            &StatisticsWindow::backRequested,
            statisticsWindow,
            &QWidget::close);
    connect(statisticsWindow,
            &QObject::destroyed,
            this,
            [this]() {
                statisticsWindow = nullptr;
                this->show();
            });
    statisticsWindow->show();
    this->hide();
}

MainWindow::~MainWindow()
{
    // Disconnect cleanup callbacks before destruction.
    if (blackjackWindow) {
        disconnect(blackjackWindow, nullptr, this, nullptr);
        delete blackjackWindow;
        blackjackWindow = nullptr;
    }

    if (pokerWindow) {
        disconnect(pokerWindow, nullptr, this, nullptr);
        delete pokerWindow;
        pokerWindow = nullptr;
    }

    if (baccaratWindow) {
        disconnect(baccaratWindow, nullptr, this, nullptr);
        delete baccaratWindow;
        baccaratWindow = nullptr;
    }

    if (statisticsWindow) {
        disconnect(statisticsWindow, nullptr, this, nullptr);
        delete statisticsWindow;
        statisticsWindow = nullptr;
    }

    if (bank) {
        bank->remove(this);
    }

    delete ui;
}
