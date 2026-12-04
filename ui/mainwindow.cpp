#include "mainwindow.h"
#include "core/GameFactory.h"
#include "blackjackwindow.h"
#include "pokerwindow.h"
#include "baccaratwindow.h"
#include "ui_mainwindow.h"
#include <QDebug>
#include <QPushButton>
#include <memory>
#include <utility>
#include "StatisticsWindow.h"
#include "SQLiteStorage.h"
#include <QMessageBox>
#include "BankAccount.h"
#include <QShowEvent>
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
    WindowType*& window
    )
{
    if (!window) {

        auto game = factory.createGame(gameName); // Create the registered game

        manager.setGame(std::move(game)); // Transfer ownership to GameManager

        window = new WindowType(manager, this); // Create the game window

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

                *windowSlot = nullptr; // Reset the window pointer

                manager.clearGame(); // Remove the active game

                updateBankBalance(); // Refresh the player's balance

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

    openGame("Poker", pokerWindow);
}

void MainWindow::openBaccarat()
{
    qDebug() << "Play Baccarat button clicked!";

    openGame("Blackjack", baccaratWindow);
}

void MainWindow::updateBankBalance()
{
    if (!bank) {
        return;
    }

    Money balance = bank->getBalance();

    QLocale locale(
        QLocale::English,
        QLocale::Canada
        );

    QString formattedBalance =
        locale.toCurrencyString(balance / 100.0);

    ui->bankBalanceLabel->setText(
        "Bank Balance: " + formattedBalance
        );
}
void MainWindow::showEvent(QShowEvent* event)
{
    QMainWindow::showEvent(event);

    if (bank) {
        updateBankBalance();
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
    delete ui;
}
