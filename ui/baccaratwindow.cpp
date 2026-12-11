#include "baccaratwindow.h"
#include "ui_baccaratwindow.h"
#include "BetDialog.h"
#include "core/CardWidget.h"
#include "core/BetDialog.h"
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

    // Deal button
    connect(
        ui->pushButton_2,
        &QPushButton::clicked,
        this,
        &BaccaratWindow::onDeal
        );

    // Play Again button
    connect(
        ui->playAgainButton,
        &QPushButton::clicked,
        this,
        &BaccaratWindow::onPlayAgain
        );

    // Main Menu button
    connect(
        ui->mainMenuButton,
        &QPushButton::clicked,
        this,
        &BaccaratWindow::onMainMenu
        );

    // Initialize display
    ui->label_6->setText("?");
    ui->label_7->setText("?");

    ui->playAgainButton->hide();
    ui->mainMenuButton->hide();

    updateButtons();

    showActionMessage("Press Deal to begin.");
}

void BaccaratWindow::onViewRules()
{
    showRulesTutorial(manager.explain_rules());
}


void BaccaratWindow::onDeal()
{
    if (manager.isRoundOver() ||
        !manager.isActionAvailable("deal")) {

        return;
    }

    ui->pushButton_2->setEnabled(false);

    try {

        if (!manager.performAction({"deal"})) {

            showActionMessage(
                "Unable to complete Baccarat round."
                );

            if (manager.isRoundOver()) {
                updateLabels();
            }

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

void BaccaratWindow::updateButtons()
{
    bool roundOver = manager.isRoundOver();

    ui->pushButton_2->setEnabled(
        !roundOver &&
        manager.isActionAvailable("deal")
        );

    ui->pushButton_2->setVisible(!roundOver);

    ui->playAgainButton->setVisible(roundOver);

    ui->mainMenuButton->setVisible(roundOver);
}

void BaccaratWindow::finishRoundDisplay()
{
    GameSnapshot snapshot = manager.getSnapshot();

    if (!snapshot.roundOver) {
        return;
    }

    QString result;

    switch (snapshot.result) {

    case RoundResult::Win:

        result = "Player wins! You win!";
        break;

    case RoundResult::Loss:

        result = "Banker wins! You lose!";
        break;

    case RoundResult::Tie:

        result = "It's a tie! Wager returned.";
        break;

    default:

        result = "Round completed.";
        break;
    }

    showResultMessage(result);

    updateButtons();
}

void BaccaratWindow::onPlayAgain()
{
    if (!manager.isRoundOver()) {
        return;
    }

    // Request a new wager and start the round.
    if (!requestWager(manager, this)) {

        showActionMessage(
            "Unable to start a new betting round."
            );

        return;
    }

    // Remove cards from the previous round.
    clearDisplayedCards();

    // Reset scores.
    ui->label_6->setText("?");
    ui->label_7->setText("?");

    // Hide end-of-round buttons.
    ui->playAgainButton->hide();
    ui->mainMenuButton->hide();

    // Enable the Deal button.
    updateButtons();

    showActionMessage(
        "New Baccarat round started! Press Deal."
        );
}

void BaccaratWindow::onMainMenu()
{
    if (!manager.isRoundOver()) {
        return;
    }

    emit backRequested();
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