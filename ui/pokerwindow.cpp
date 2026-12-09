#include "pokerwindow.h"
#include "ui_pokerwindow.h"
#include "core/Poker.h"
#include <QPushButton>
#include <QDebug>
#include <QString>
#include <stdexcept>
#include <utility>
#include <QSpinBox>
#include <algorithm>

PokerWindow::PokerWindow(
    GameManager& manager,
    QWidget* parent)
    : GameWindow(parent),
    ui(new Ui::PokerWindow),
    manager(manager)
{
    ui->setupUi(this);

    setupCommonUI(
        manager,
        ui->bankBalanceLabel,
        ui->houseAdvantageLabel
        );

    setActionLabel(ui->actionLabel);


    ui->raiseAmountSpinBox->setRange(20, 1000);
    ui->raiseAmountSpinBox->setValue(20);

    connect(
        ui->raiseAmountSpinBox,
        &QSpinBox::valueChanged,
        this,
        [this](int) {
            updateButtons();
        }
        );

    connect(ui->CheckButton, &QPushButton::clicked,
            this, &PokerWindow::onCheck);

    connect(ui->CallButton, &QPushButton::clicked,
            this, &PokerWindow::onCall);

    connect(ui->RaiseButton, &QPushButton::clicked,
            this, &PokerWindow::onRaise);

    connect(ui->BetButton, &QPushButton::clicked,
            this, &PokerWindow::onBet);

    connect(ui->FoldButton, &QPushButton::clicked,
            this, &PokerWindow::onFold);

    connect(ui->playAgainButton, &QPushButton::clicked,
            this, &PokerWindow::onPlayAgain);

    connect(ui->mainMenuButton, &QPushButton::clicked,
            this, &PokerWindow::onMainMenu);

    connect(ui->RulesButton, &QPushButton::clicked,
            this, &PokerWindow::onViewRules);

    ui->playAgainButton->hide();
    ui->mainMenuButton->show();

    ui->playerHandLabel->clear();
    ui->dealerHandLabel->clear();

    GameSnapshot snapshot = this->manager.getSnapshot();

    const auto& playerHand =
        snapshot.getHand("player").cards;

    const auto& dealerHand =
        snapshot.getHand("dealer").cards;

    if (playerHand.size() >= 2 &&
        dealerHand.size() >= 2) {

        displayInitialCards();
    }

    updateLabels();
    updateButtons();
}

void PokerWindow::animateCard(
    const CardPtr& card,
    QVector<CardWidget*>& collection,
    const QPoint& target,
    bool faceUp,
    std::function<void()> onFinished)
{
    CardWidget* widget = new CardWidget(card, this);

    widget->setFixedSize(CARD_WIDTH, CARD_HEIGHT);
    widget->setFaceUp(faceUp);

    collection.append(widget);

    QPoint start(width() - 110, 80);

    widget->move(start); // Set the initial card position
    widget->show();     // Make the card visible
    widget->raise();    // Bring the card above other widgets

    ++activeAnimations;
    animationRunning = true;

    updateButtons();

    animateDeal(
        widget,
        start,
        target,
        [this, onFinished = std::move(onFinished)]() mutable {

            --activeAnimations;

            animationRunning = (activeAnimations > 0);

            updateButtons();

            if (onFinished) {
                onFinished();
            }
        }
        );
}

void PokerWindow::onViewRules()
{
    showRulesTutorial(manager.explain_rules());
}

QPoint PokerWindow::calculateCardPosition(
    QWidget* container,
    int cardIndex,
    int totalCards) const
{
    const int spacing = 10;

    int totalWidth =
        totalCards * CARD_WIDTH +
        (totalCards - 1) * spacing;

    int startX =
        (container->width() - totalWidth) / 2;

    int startY =
        (container->height() - CARD_HEIGHT) / 2;

    int x =
        startX + cardIndex * (CARD_WIDTH + spacing);

    return container->mapTo(this, QPoint(x, startY));
}


void PokerWindow::onCall()
{
    if (manager.performAction({"call"})) {
        afterBettingAction();
    }
    updateButtons();
    updatePlayerStats();
}

void PokerWindow::displayInitialCards()
{
    GameSnapshot snapshot = manager.getSnapshot();
    const auto& playerHand = snapshot.getHand("player").cards;
    const auto& dealerHand = snapshot.getHand("dealer").cards;

    for (int i = 0; i < 2; ++i) {

        QPoint playerPosition = calculateCardPosition(
            ui->playerHandLabel,
            i,
            2
            );

        QPoint dealerPosition = calculateCardPosition(
            ui->dealerHandLabel,
            i,
            2
            );

        animateCard(
            playerHand[i],
            playerCards,
            playerPosition,
            true
            );

        animateCard(
            dealerHand[i],
            dealerCards,
            dealerPosition,
            false
            );
    }
}

void PokerWindow::updateHandStatistics()
{
    GameSnapshot snapshot = manager.getSnapshot();

    auto it = snapshot.handStatistics.find("winProbability");

    if (it == snapshot.handStatistics.end()) {

        ui->winProbabilityLabel->setText(
            "Win Probability: N/A"
            );

        return;
    }

    double winProbability = it->second;

    ui->winProbabilityLabel->setText(
        QString("Win Probability: %1%")
            .arg(winProbability * 100, 0, 'f', 2)
        );
}

void PokerWindow::onRaise()
{
    Money raiseAmount =
        ui->raiseAmountSpinBox->value() * 100;

    if (animationRunning ||
        !manager.isActionAvailable("raise", raiseAmount)) {

        return;
    }

    try {

        if (!manager.performAction({"raise", raiseAmount})) {

            showActionMessage("Raise was rejected.");

            return;
        }

        showActionMessage(
            QString("Player raises by $%1.")
                .arg(raiseAmount)
            );

        afterBettingAction();
    }
    catch (const std::exception& e) {

        qWarning() << "Poker raise error:"
                   << e.what();
    }
}

void PokerWindow::updatePlayerStats()
{
    const GameSnapshot snapshot =
        manager.getSnapshot();

    Money playerChips =
        snapshot.amounts.at("playerChips");

    Money dealerChips =
        snapshot.amounts.at("dealerChips");

    Money pot =
        snapshot.amounts.at("pot");

    Money bankBalance =
        manager.getBalance();

    ui->playerChipsLabel->setText(
        QString("Your Chips: $%1")
            .arg(playerChips / 100.0, 0, 'f', 2)
        );

    ui->dealerChipsLabel->setText(
        QString("Computer Chips: $%1")
            .arg(dealerChips / 100.0, 0, 'f', 2)
        );

    ui->potLabel->setText(
        QString("Pot: $%1")
            .arg(pot / 100.0, 0, 'f', 2)
        );

    Money maximumBet = std::min({
        playerChips,
        dealerChips,
        bankBalance
    });

    int maximumDollars =
        static_cast<int>(maximumBet / 100);

    ui->raiseAmountSpinBox->setEnabled(
        maximumDollars >= 20
        );

    ui->raiseAmountSpinBox->setMaximum(
        std::max(20, maximumDollars)
        );
}

void PokerWindow::displayNewCommunityCards()
{
    GameSnapshot snapshot = manager.getSnapshot();
    const auto& community = snapshot.getHand("community").cards;

    int displayed = communityCardWidgets.size();

    if (!community.empty()) {
        ui->CommunityCardsDisplay->clear(); // Clear the waiting message
    }

    for (int i = displayed;
         i < static_cast<int>(community.size());
         ++i) {

        QPoint position = calculateCardPosition(
            ui->CommunityCardsDisplay,
            i,
            5
            );

        animateCard(
            community[i],
            communityCardWidgets,
            position,
            true
            );
    }
}

void PokerWindow::onCheck()
{
    GameSnapshot snapshot = manager.getSnapshot();
    if (animationRunning || !manager.isActionAvailable("check")) {
        return;
    }

    try {
        showActionMessage("Player checks. Computer checks.");

        manager.performAction({"check"});
        afterBettingAction();
    }
    catch (const std::exception& e) {
        qWarning() << "Poker check error:" << e.what();
    }
}

void PokerWindow::onBet()
{
    Money betAmount = static_cast<Money>(ui->raiseAmountSpinBox->value()) * 100;

    if (animationRunning) {
        return;
    }

    if (!manager.isActionAvailable("bet", betAmount)) {

        showActionMessage("Invalid bet amount.");

        qDebug() << "Invalid bet:" << betAmount;

        return;
    }

    try {

        if (!manager.performAction({"bet", betAmount})) {

            showActionMessage("Bet was rejected.");

            qDebug() << "Rejected bet:" << betAmount;

            return;
        }

        showActionMessage(
            QString("Player bets $%1. Computer calls.")
                .arg(betAmount/ 100.0,0,'f',2)
            );

        afterBettingAction();
    }
    catch (const std::exception& e) {

        qWarning() << "Poker bet error:"
                   << e.what();
    }
}
void PokerWindow::onFold()
{
    if (animationRunning || manager.isRoundOver()) {
        return;
    }
    try {
        manager.performAction({"fold"});

        showActionMessage("Player folds!");
        finishRoundDisplay();
    }
    catch (const std::exception& e) {
        qWarning() << "Poker fold error:" << e.what();
    }
}

void PokerWindow::afterBettingAction()
{
    updateLabels();

    if (manager.isRoundOver()) {
        finishRoundDisplay();
        return;
    }
    displayNewCommunityCards();
    updateBankBalance();
    updateButtons();
}

void PokerWindow::updateLabels()
{
    updatePlayerStats();

    if (!manager.isRoundOver()) {
        updateHandStatistics();
    }
}

void PokerWindow::updateButtons()
{
    bool canInteract =
        !animationRunning &&
        !manager.isRoundOver();

    Money amount =
        static_cast<Money>(
            ui->raiseAmountSpinBox->value()
            ) * 100;

    ui->FoldButton->setEnabled(
        canInteract &&
        manager.isActionAvailable("fold")
        );

    ui->CheckButton->setEnabled(
        canInteract &&
        manager.isActionAvailable("check")
        );

    ui->CallButton->setEnabled(
        canInteract &&
        manager.isActionAvailable("call")
        );

    ui->BetButton->setEnabled(
        canInteract &&
        manager.isActionAvailable("bet", amount)
        );

    ui->RaiseButton->setEnabled(
        canInteract &&
        manager.isActionAvailable("raise", amount)
        );
}
void PokerWindow::finishRoundDisplay()
{
    GameSnapshot snapshot = manager.getSnapshot();

    if (!snapshot.roundOver) {
        return;
    }

    if (!manager.recordRoundResult()) {
        qWarning() << "Did not save Poker result";
    }

    updateLabels();

    QString message;

    if (snapshot.result == RoundResult::Win) {
        message = "You win!";
    }
    else if (snapshot.result == RoundResult::Loss) {
        message = "Computer wins!";
    }
    else if (snapshot.result == RoundResult::Tie) {
        message = "It's a tie!";
    }
    else {
        message = "Round finished.";
    }

    const auto& communityCards =
        snapshot.getHand("community").cards;

    if (communityCards.size() == 5) {

        if (snapshot.details.count("playerHandRank") > 0) {

            ui->playerHandLabel->setText(
                QString::fromStdString(
                    snapshot.details.at("playerHandRank")
                    )
                );
        }

        if (snapshot.details.count("dealerHandRank") > 0) {

            ui->dealerHandLabel->setText(
                QString::fromStdString(
                    snapshot.details.at("dealerHandRank")
                    )
                );
        }
    }

    showResultMessage(message);

    updateButtons();

    ui->playAgainButton->show();
    ui->mainMenuButton->show();

    for (CardWidget* card : dealerCards) {
        if (card) {
            card->setFaceUp(true);
        }
    }
}

void PokerWindow::clearDisplayedCards()
{
    for (CardWidget* card : playerCards) {
        delete card;
    }

    for (CardWidget* card : dealerCards) {
        delete card;
    }

    for (CardWidget* card : communityCardWidgets) {
        delete card;
    }
    playerCards.clear();
    dealerCards.clear();
    communityCardWidgets.clear();
    activeAnimations = 0;
    animationRunning = false;
}

void PokerWindow::onPlayAgain()
{
    if (animationRunning ||
        !manager.isRoundOver()) {

        return;
    }

    if (!manager.startBettingRound(0)) {

        showActionMessage(
            "Unable to start Poker round."
            );

        return;
    }

    clearDisplayedCards();

    ui->playAgainButton->hide();
    ui->mainMenuButton->hide();

    ui->playerHandLabel->clear();
    ui->dealerHandLabel->clear();

    ui->CommunityCardsDisplay->setText(
        "Waiting for cards..."
        );

    displayInitialCards();

    updateLabels();
    updateButtons();

    showActionMessage(
        "New Poker round started!"
        );
}

void PokerWindow::onMainMenu()
{
    if (animationRunning) {
        return;
    }
    emit backRequested();
}


PokerWindow::~PokerWindow()
{
    delete ui;
}
