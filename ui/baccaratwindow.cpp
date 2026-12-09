#include "baccaratwindow.h"
#include "ui_baccaratwindow.h"
#include "BetDialog.h"
#include "core/CardWidget.h"

#include <QPushButton>
#include <QMessageBox>
#include <QHBoxLayout>
#include <QDebug>
#include <exception>


// Remove all previously displayed cards
static void clearHand(QHBoxLayout* layout)
{
    if (!layout) {
        return;
    }

    while (QLayoutItem* item = layout->takeAt(0)) {
        delete item->widget();
        delete item;
    }
}


// Display the cards contained in a hand
static void displayHand(
    QHBoxLayout* layout,
    const std::vector<CardPtr>& hand
    )
{
    if (!layout) {
        return;
    }

    clearHand(layout);

    for (const CardPtr& card : hand) {

        if (!card) {
            continue;
        }

        CardWidget* cardWidget =
            new CardWidget(card, layout->parentWidget());

        cardWidget->setFixedSize(60, 85);

        cardWidget->setFaceUp(true);

        layout->addWidget(cardWidget);
    }
}

BaccaratWindow::BaccaratWindow(
    GameManager& manager,
    QWidget* parent
    )
    : GameWindow(parent),
    ui(new Ui::Dialog),
    manager(manager)
{
    ui->setupUi(this);
    setupCommonUI(
        manager,
        ui->bankBalanceLabel,
        ui->houseAdvantageLabel
        );

    setActionLabel(ui->result_label);

    // Initialize card layouts
    playerCardsLayout =
        new QHBoxLayout(ui->PlayerCards);

    bankerCardsLayout =
        new QHBoxLayout(ui->BankerCards);

    playerCardsLayout->setContentsMargins(0, 0, 0, 0);
    bankerCardsLayout->setContentsMargins(0, 0, 0, 0);

    playerCardsLayout->setSpacing(8);
    bankerCardsLayout->setSpacing(8);

    playerCardsLayout->setAlignment(Qt::AlignCenter);
    bankerCardsLayout->setAlignment(Qt::AlignCenter);

    // Return to the main menu
    connect(
        ui->Back_Button,
        &QPushButton::clicked,
        this,
        &BaccaratWindow::backRequested
        );

    // Deal a new round
    connect(
        ui->pushButton_2,
        &QPushButton::clicked,
        this,
        &BaccaratWindow::onDeal
        );

    // Initialize the display
    ui->label_6->setText("0");
    ui->label_7->setText("0");

    ui->pushButton_2->setEnabled(true);

    showActionMessage("Press Deal to begin.");
}

void BaccaratWindow::onDeal()
{
    ui->pushButton_2->setEnabled(false);

    try {

        // Request the wager and start the round
        if (!requestWager(manager, this)) {

            showActionMessage(
                "Bet cancelled or unable to place bet."
                );

            ui->pushButton_2->setEnabled(true);

            return;
        }

        // Clear the previous round's cards
        clearDisplayedCards();

        // Complete the Baccarat round
        if (!manager.performAction({"deal"})) {

            showActionMessage(
                "Unable to complete round."
                );

            updateButtons();

            return;
        }

        updateLabels();

        finishRoundDisplay();

        updateButtons();
    }
    catch (const std::exception& e) {

        qWarning() << "Baccarat error:"
                   << e.what();

        showActionMessage(
            QString::fromUtf8(e.what())
            );

        updateButtons();
    }
}

void BaccaratWindow::updateLabels()
{
    GameSnapshot snapshot = manager.getSnapshot();

    const auto& playerHand =
        snapshot.getHand("player").cards;

    const auto& bankerHand =
        snapshot.getHand("banker").cards;

    displayHand(
        playerCardsLayout,
        playerHand
        );

    displayHand(
        bankerCardsLayout,
        bankerHand
        );

    updateScores();
}


// Update player and banker scores
void BaccaratWindow::updateScores()
{
    GameSnapshot snapshot = manager.getSnapshot();

    int playerScore =
        snapshot.getHand("player").score.value_or(0);

    int bankerScore =
        snapshot.getHand("banker").score.value_or(0);

    ui->label_6->setText(
        QString::number(playerScore)
        );

    ui->label_7->setText(
        QString::number(bankerScore)
        );
}


// Update the available buttons
void BaccaratWindow::updateButtons()
{
    GameSnapshot snapshot = manager.getSnapshot();

    // Allow another round once the current round finishes
    ui->pushButton_2->setEnabled(snapshot.roundOver);

    ui->Back_Button->setEnabled(true);
}


// Display the final result
void BaccaratWindow::finishRoundDisplay()
{
    GameSnapshot snapshot = manager.getSnapshot();

    if (!snapshot.roundOver) {
        return;
    }

    QString result;

    switch (snapshot.result) {

    case RoundResult::Win:

        result = "Player wins!";
        break;

    case RoundResult::Loss:

        result = "Banker wins!";
        break;

    case RoundResult::Tie:

        result = "It's a tie!";
        break;

    default:

        result = "Round completed.";
        break;
    }

    showResultMessage(result);
}


// Clear the displayed cards
void BaccaratWindow::clearDisplayedCards()
{
    clearHand(playerCardsLayout);
    clearHand(bankerCardsLayout);
}


// Destructor
BaccaratWindow::~BaccaratWindow()
{
    delete ui;
}