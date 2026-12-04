#include "statisticswindow.h"
#include "ui_statisticswindow.h"
#include "baccaratwindow.h"
#include "blackjackwindow.h"
#include <QSqlQuery>
#include <QComboBox>
#include <QPushButton>
#include <QMessageBox>
#include <exception>
#include "SQLiteStorage.h"
#include <QSqlError>

StatisticsWindow::StatisticsWindow(
    IDataStorage& storage,
    QWidget* parent)
    : QWidget(parent),
    ui(new Ui::StatisticsWindow),
    storage(storage)
{
    ui->setupUi(this);

    ui->gameFilterComboBox->addItems({
        "All Games",
        "Poker",
        "Blackjack",
        "Baccarat"
    });

    connect(
        ui->gameFilterComboBox,
        &QComboBox::currentTextChanged,
        this,
        &StatisticsWindow::updateStatistics
        );

    connect(ui->mainMenuButton,
            &QPushButton::clicked,
            this,
            &StatisticsWindow::onMainMenu);

    updateStatistics();
}

void StatisticsWindow::updateStatistics()
{
    QString game =
        ui->gameFilterComboBox->currentText();

    if (game == "All Games") {
        game.clear();
    }

    PlayerStats stats;

    try {
        stats = storage.getStatistics(
            playerId,
            game.toStdString()
            );
    }
    catch (const std::exception& e) {
        QMessageBox::warning(
            this, "Database Error", e.what()
            );
        return;
    }

    ui->totalGamesLabel->setText(
        QString::number(stats.getTotalGames())
        );

    ui->winsLabel->setText(
        QString::number(stats.wins)
        );

    ui->lossesLabel->setText(
        QString::number(stats.losses)
        );

    ui->tiesLabel->setText(
        QString::number(stats.ties)
        );

    ui->winPercentageLabel->setText(
        QString::number(
            stats.getWinPercentage(), 'f', 2
            ) + "%"
        );

    ui->lossPercentageLabel->setText(
        QString::number(
            stats.getLossPercentage(), 'f', 2
            ) + "%"
        );

    ui->tiePercentageLabel->setText(
        QString::number(
            stats.getTiePercentage(), 'f', 2
            ) + "%"
        );
}
void StatisticsWindow::onMainMenu()
{
    emit backRequested();
}




StatisticsWindow::~StatisticsWindow()
{
    delete ui;
}