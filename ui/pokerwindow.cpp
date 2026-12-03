#include "pokerwindow.h"
#include "ui_pokerwindow.h"
#include "core/Poker.h"
#include <QPushButton>
#include <QDebug>
#include <QString>
#include <stdexcept>
#include <utility>
#include <QSpinBox>

PokerWindow::PokerWindow(
    GameManager& manager,
    QWidget* parent)
    : GameWindow(parent),
    ui(new Ui::PokerWindow),
    manager(manager)
{
    ui->setupUi(this);
    connect(
        ui->raiseAmountSpinBox,
        &QSpinBox::valueChanged,
        this,
        [this](int value) {
            updateButtons();
        }
        );
    ui->raiseAmountSpinBox->setRange(20, 1000);
    ui->raiseAmountSpinBox->setValue(20);
    ui->AllInButton->setEnabled(false);

    setActionLabel(ui->actionLabel);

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

    connect(
        ui->RulesButton, &QPushButton::clicked,
        this,
        [this]() {
            showRulesTutorial(
                game().explain_rules()
                );
        }
        );

    connect(ui->Back_Button, &QPushButton::clicked,
            this, &PokerWindow::onMainMenu);
    ui->playAgainButton->hide();
    ui->mainMenuButton->hide();
    ui->playerHandLabel->clear();
    ui->dealerHandLabel->clear();
    displayInitialCards();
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

void PokerWindow::onViewRules()
{
    showRulesTutorial(
        game().explain_rules()
        );
}
void PokerWindow::onCall() //check if the game can call and if so call if the call button
{
    if (animationRunning || !game().canCall()) {
        return;
    }
    game().call();
    afterBettingAction();
    updateButtons();
    updatePlayerStats();
}

void PokerWindow::displayInitialCards()
{
    const auto& playerHand = game().getPlayer().getHand();
    const auto& dealerHand = game().getDealer().getHand();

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
    PokerStats stats = game().getHandStatistics();

    ui->winProbabilityLabel->setText(
        QString("Win Probability: %1%")
            .arg(stats.winProbability * 100, 0, 'f', 2)
        );



}
void PokerWindow::onRaise() //same as the call method but raising
{
    int raiseAmount = ui->raiseAmountSpinBox->value();
    if (animationRunning || !game().canRaise(raiseAmount)) {
        return;
    }
    game().raise(raiseAmount);
    afterBettingAction();
    updatePlayerStats();
    updateButtons();
}
void PokerWindow::updatePlayerStats()
{
    ui->playerChipsLabel->setText(
        QString("Your Chips: $%1")
            .arg(game().getPlayerChips())
        );
    ui->dealerChipsLabel->setText(
        QString("Computer Chips: $%1")
            .arg(game().getDealerChips())
        );
    ui->potLabel->setText(
        QString("Pot: $%1")
            .arg(game().getPot())
        );

    ui->raiseAmountSpinBox->setMaximum(
        std::min(
            game().getPlayerChips(),
            game().getDealerChips()
            )
        );
}

void PokerWindow::displayNewCommunityCards()
{
    const auto& community = game().getCommunityCards();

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
    if (animationRunning || !game().canCheck()) {
        return;
    }

    try {
        showActionMessage("Player checks. Computer checks.");

        game().check();
        afterBettingAction();
    }
    catch (const std::exception& e) {
        qWarning() << "Poker check error:" << e.what();
    }
}

void PokerWindow::onBet()
{
    int betAmount = ui->raiseAmountSpinBox->value();

    if (animationRunning || !game().canBet(betAmount)) {
        return;
    }

    try {
        showActionMessage(
            QString("Player bets $%1. Computer calls.")
                .arg(betAmount)
            );

        game().bet(betAmount);

        afterBettingAction();
    }
    catch (const std::exception& e) {
        qWarning() << "Poker bet error:" << e.what();
    }
}

void PokerWindow::onFold()
{
    if (animationRunning || game().isRoundOver()) {
        return;
    }
    try {
        game().fold();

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

    if (game().isRoundOver()) {
        finishRoundDisplay();
        return;
    }
    displayNewCommunityCards();
    updateButtons();
}

void PokerWindow::updateLabels()
{
    updatePlayerStats();

    if (!game().isRoundOver()) {
        updateHandStatistics();
    }
}


void PokerWindow::updateButtons()
{
    bool canInteract =
        !animationRunning && !game().isRoundOver();

    ui->FoldButton->setEnabled(
        canInteract && game().canFold()
        );

    ui->CheckButton->setEnabled(
        canInteract && game().canCheck()
        );

    ui->CallButton->setEnabled(
        canInteract && game().canCall()
        );

    ui->RaiseButton->setEnabled(
        canInteract &&
        game().canRaise(ui->raiseAmountSpinBox->value())
        );


    ui->BetButton->setEnabled(
        canInteract &&
        game().canBet(ui->raiseAmountSpinBox->value())
        );
        ui->RaiseButton->setText("Raise");

}



void PokerWindow::finishRoundDisplay()
{
    if (!game().isRoundOver()) {
        return;
    }

    if (!manager.recordRoundResult()) {
        qWarning() <<"Did not save Poker result";
    }

    updateLabels();
    QString message;
    bool playerWon = false;
    bool tied = false;

    if (game().getResult() == PokerResult::PlayerWins) {
        message = "You win!";
        playerWon = true;
    }
    else if (game().getResult() == PokerResult::DealerWins) {
        message = "Computer wins!";
    }
    else {
        message = "It's a tie!";
        tied = true;

    }
    if (game().getCommunityCards().size() == 5) {
        const auto playerRank = game().getPlayerHandRank();
        const auto dealerRank = game().getDealerHandRank();
        ui->playerHandLabel->setText(
            QString::fromStdString(
                PokerHandEvaluator::categoryName(
                    playerRank.category
                    )
                )
            );

        ui->dealerHandLabel->setText(
            QString::fromStdString(
                PokerHandEvaluator::categoryName(
                    dealerRank.category
                    )
                )
            );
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
    if (!roundResultReported) {
        roundResultReported = true;
        emit roundFinished(playerWon, tied);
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
    if (animationRunning || !game().isRoundOver()) {
        return;
    }
    clearDisplayedCards();
    ui->playAgainButton->hide();
    ui->mainMenuButton->hide();
    ui->playerHandLabel->clear();
    ui->dealerHandLabel->clear();
    ui->CommunityCardsDisplay->setText("Waiting for cards...");
    manager.startRound();
    roundResultReported = false;
    displayInitialCards();
    updateLabels();
    updateButtons();
    showActionMessage("New Poker round started!");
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
