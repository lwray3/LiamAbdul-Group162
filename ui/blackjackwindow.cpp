#include "blackjackwindow.h"
#include "ui_blackjackwindow.h"
#include <QTimer>
#include <QAbstractAnimation>
#include <QDebug>
#include <QEasingCurve>
#include <QLabel>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QString>
#include "GameWindow.h"
#include <stdexcept>
#include <utility>
#include <QResizeEvent>
#include "core/BetDialog.h"

BlackjackWindow::BlackjackWindow( //constructor
    GameManager& manager,
    QWidget* parent
    )
    : GameWindow(parent)
    , ui(new Ui::BlackjackWindow)
    , manager(manager)
{
    ui->setupUi(this);

    setupCommonUI(
        manager,
        ui->bankBalanceLabel,
        ui->houseAdvantageLabel
        );
    setActionLabel(ui->actionLabel);

    connect(ui->HitButton,
            &QPushButton::clicked,
            this,
            &BlackjackWindow::onHit);

    connect(ui->StandButton,
            &QPushButton::clicked,
            this,
            &BlackjackWindow::onStand);

    connect(ui->playAgainButton,
            &QPushButton::clicked,
            this,
            &BlackjackWindow::onPlayAgain);

    connect(ui->mainMenuButton,
            &QPushButton::clicked,
            this,
            &BlackjackWindow::onMainMenu);

    connect(ui->RulesButton, &QPushButton::clicked,
            this, &BlackjackWindow::onViewRules);

    ui->playAgainButton->hide();
    ui->mainMenuButton->hide();

    displayInitialCards();
    updatePlayerScore();
    updateDealerScore();
    updateButtons();
}

void BlackjackWindow::displayInitialCards() {
    GameSnapshot snapshot = manager.getSnapshot();
    const auto &playerHand = snapshot.getHand("player").cards;
    const auto &dealerHand = snapshot.getHand("dealer").cards;
    for (const CardPtr &card : playerHand) { // Display player's initial cards
        animateCard(card, false, true);
    }

    for (int i = 0; i < static_cast<int>(dealerHand.size()); i++) { // Display dealer's initial cards
        bool faceUp = (i == 0);
        animateCard(dealerHand[i], true, faceUp);
    }
}

void BlackjackWindow::onViewRules()
{
    showRulesTutorial(manager.explain_rules());
}


void BlackjackWindow::updateDealerScore()
{
    GameSnapshot snapshot = manager.getSnapshot();

    const HandSnapshot& dealerHand =
        snapshot.getHand("dealer");

    if (!dealerHand.score.has_value()) {

        ui->dealerScoreLabel->setText(
            "Dealer Score: ?"
            );

        return;
    }

    ui->dealerScoreLabel->setText(
        QString("Dealer Score: %1")
            .arg(dealerHand.score.value())
        );
}

void BlackjackWindow::resizeEvent(QResizeEvent* event)
{
    GameWindow::resizeEvent(event);

    if (!animationRunning) {

        repositionCards(
            playerCards,
            ui->playerHandLabel
            );

        repositionCards(
            dealerCards,
            ui->dealerHandLabel
            );
    }
}

QPoint BlackjackWindow::calculateCardPosition(
    QWidget* container,
    int cardIndex,
    int totalCards) const
{
    int totalWidth =
        totalCards * CARD_WIDTH +
        (totalCards - 1) * CARD_SPACING;

    int startX =
        (container->width() - totalWidth) / 2;

    int startY =
        (container->height() - CARD_HEIGHT) / 2;

    int x =
        startX + cardIndex * (CARD_WIDTH + CARD_SPACING);

    return container->mapTo(this, QPoint(x, startY));
}

void BlackjackWindow::repositionCards(
    QVector<CardWidget*>& cards,
    QWidget* container)
{
    int totalCards = cards.size();

    for (int i = 0; i < totalCards; ++i) {

        QPoint position = calculateCardPosition(
            container,
            i,
            totalCards
            );

        cards[i]->move(position);
    }
}
void BlackjackWindow::animateCard(
    const CardPtr& card,
    bool isDealer,
    bool faceUp,
    std::function<void()> onFinished)
{
    CardWidget* cardWidget = new CardWidget(card, this);

    cardWidget->setFixedSize(CARD_WIDTH, CARD_HEIGHT);
    cardWidget->setFaceUp(faceUp);

    QVector<CardWidget*>& cards =
        isDealer ? dealerCards : playerCards;

    QWidget* container =
        isDealer ? ui->dealerHandLabel
                 : ui->playerHandLabel;

    cards.append(cardWidget);

    int cardIndex = cards.size() - 1;
    int totalCards = cards.size();

    QPoint startPosition(width() - 110, 80);

    QPoint targetPosition = calculateCardPosition(
        container,
        cardIndex,
        totalCards
        );

    cardWidget->move(startPosition);
    cardWidget->show();
    cardWidget->raise();

    ++activeAnimations;
    animationRunning = true;

    updateButtons();

    animateDeal(
        cardWidget,
        startPosition,
        targetPosition,
        [this, onFinished = std::move(onFinished)]() mutable {

            --activeAnimations;

            animationRunning = (activeAnimations > 0);

            if (!animationRunning) {

                repositionCards(
                    playerCards,
                    ui->playerHandLabel
                    );

                repositionCards(
                    dealerCards,
                    ui->dealerHandLabel
                    );
            }

            updatePlayerScore();
            updateDealerScore();
            updateButtons();

            if (onFinished) {
                onFinished();
            }
        }
        );
}

void BlackjackWindow::updatePlayerScore()
{
    GameSnapshot snapshot = manager.getSnapshot();

    const auto& playerHand =
        snapshot.getHand("player");

    ui->playerScoreLabel->setText(
        QString("Your Score: %1")
            .arg(playerHand.score.value_or(0))
        );
}

void BlackjackWindow::onHit()
{
    if (animationRunning ||
        !manager.isActionAvailable("hit")) {
        return;
    }

    try {
        // Retrieve the hand before drawing a card
        GameSnapshot before = manager.getSnapshot();

        // Perform the hit through the interface
        if (!manager.performAction({"hit"})) {
            return;
        }

        showActionMessage("Player hits!");

        // Retrieve the updated game state
        GameSnapshot snapshot = manager.getSnapshot();

        const HandSnapshot& playerHand =
            snapshot.getHand("player");

        // Make sure a new card was drawn
        if (playerHand.cards.size() <=
            before.getHand("player").cards.size()) {
            updateButtons();
            return;
        }

        // Retrieve the newly drawn card
        CardPtr newCard = playerHand.cards.back();

        animateCard(
            newCard,
            false,
            true,
            [this]() {
                updatePlayerScore();

                GameSnapshot state =
                    manager.getSnapshot();

                int playerScore =
                    state.getHand("player")
                        .score.value_or(0);

                if (playerScore > 21) {
                    showActionMessage("Player busts!");

                    revealDealerCards();
                    finishRoundDisplay();

                    return;
                }

                if (state.roundOver) {
                    finishRoundDisplay();
                    return;
                }

                if (state.dealerTurn) {
                    beginDealerTurn();
                    return;
                }

                updateButtons();
            }
            );

        updateButtons();
    }
    catch (const std::exception& e) {
        qWarning() << "Hit error:" << e.what();
    }
}

void BlackjackWindow::updateButtons()
{
    bool canInteract =
        !animationRunning &&
        !manager.isRoundOver();

    ui->HitButton->setEnabled(
        canInteract &&
        manager.isActionAvailable("hit")
        );

    ui->StandButton->setEnabled(
        canInteract &&
        manager.isActionAvailable("stand")
        );
}

void BlackjackWindow::finishRoundDisplay()
{
    GameSnapshot snapshot = manager.getSnapshot();
    if (!snapshot.roundOver) {
        return;
    }

    if (!manager.recordRoundResult()) {
        qWarning() <<"Did not save Poker result";
    }
    revealDealerCards();
    int playerScore = snapshot.getHand("player").score.value_or(0);
    int dealerScore = snapshot.getHand("dealer").score.value_or(0);
    QString result;
    if (playerScore > 21) {
        result = "Player busts! You lose!";
    }
    else if (dealerScore > 21) {
        result = "Dealer busts! You win!";
    }
    else if (playerScore > dealerScore) {
        result = "You win!";
    }
    else if (dealerScore > playerScore) {
        result = "Dealer wins! You lose!";
    }
    else {
        result = "Push! It's a tie!";
    }
    showResultMessage(result); //display the result

    updatePlayerScore();
    updateDealerScore();
    // Disable player actions
    ui->HitButton->setEnabled(false);
    ui->StandButton->setEnabled(false);
    //these are the buttons used after the game ends
    ui->playAgainButton->show();
    ui->mainMenuButton->show();
}

void BlackjackWindow::afterPlayerHitAnimation()
{
    GameSnapshot snapshot = manager.getSnapshot();
    if (snapshot.roundOver) {
        finishRoundDisplay();
    }
    else if (snapshot.dealerTurn) {
        beginDealerTurn();
    }
    else {
        updateButtons();
    }
}

void BlackjackWindow::beginDealerTurn()
{
    GameSnapshot snapshot = manager.getSnapshot();
    if (!snapshot.dealerTurn || snapshot.roundOver) {
        return;
    }
    revealDealerCards();
    updateDealerScore();
    updateButtons();

    QTimer::singleShot(600, this, [this]() {
        processDealerTurn();
    });
}

void BlackjackWindow::processDealerTurn()
{
    GameSnapshot snapshot = manager.getSnapshot();

    if (snapshot.dealerShouldHit) {

        if (!manager.performAction({"dealerHit"})) {
            return;
        }

        GameSnapshot updatedSnapshot =
            manager.getSnapshot();

        const auto& dealerHand =
            updatedSnapshot.getHand("dealer").cards;

        if (dealerHand.empty()) {
            return;
        }

        CardPtr newCard = dealerHand.back();

        showActionMessage("Dealer hits!");

        animateCard(
            newCard,
            true,
            true,
            [this]() {
                updateDealerScore();
                processDealerTurn();
            }
            );

            updateButtons();
        }
        else {
            if (snapshot.getHand("dealer").score.value_or(0) > 21) {
                showActionMessage("Dealer busts!");
            }
            else {
                showActionMessage("Dealer stands!");
            }

            manager.performAction({"finishRound"});

            QTimer::singleShot(600, this, [this]() {
                finishRoundDisplay();
            });
        }
}
void BlackjackWindow::displayRoundResult()
{
    GameSnapshot snapshot = manager.getSnapshot();
    int playerScore = snapshot.getHand("player").score.value_or(0);
    int dealerScore = snapshot.getHand("dealer").score.value_or(0);

    QString result;

    if (playerScore > 21) {
        result = "Player busts! Dealer wins!";
    }
    else if (dealerScore > 21) {
        result = "Dealer busts! Player wins!";
    }
    else if (playerScore > dealerScore) {
        result = "Player wins!";
    }
    else if (dealerScore > playerScore) {
        result = "Dealer wins!";
    }
    else {
        result = "It's a tie!";
    }
    showResultMessage(result);
}
void BlackjackWindow::onStand()
{
    if (animationRunning || !manager.isActionAvailable("stand")) {
        return;
    }
    try {
        showActionMessage("Player stands!");

        manager.performAction({"stand"});

        updateButtons();

        beginDealerTurn();
    }
    catch (const std::exception& e) {
        qWarning() << "Stand error:" << e.what();
    }
}

void BlackjackWindow::displayMissingDealerCards()
{
    GameSnapshot snapshot = manager.getSnapshot();
    const auto &dealerHand = snapshot.getHand("dealer").cards;
    int displayed = dealerCards.size();
    for (int i = displayed; i < static_cast<int>(dealerHand.size()); i++) {
        animateCard(dealerHand[i], true, true);
    }
}

void BlackjackWindow::revealDealerCards()
{
    GameSnapshot snapshot = manager.getSnapshot();

    if (!snapshot.dealerTurn && !snapshot.roundOver) {
        return;
    }

    const auto& actualCards =
        snapshot.getHand("dealer").cards;

    for (int i = 0;
         i < dealerCards.size() &&
         i < static_cast<int>(actualCards.size());
         ++i) {

        if (dealerCards[i] && actualCards[i]) {

            dealerCards[i]->setCard(actualCards[i]);

            dealerCards[i]->setFaceUp(true);
        }
    }
}

void BlackjackWindow::clearDisplayedCards()
{
    for (CardWidget* card : playerCards) {
        delete card;
    }

    for (CardWidget* card : dealerCards) {
        delete card;
    }

    playerCards.clear();
    dealerCards.clear();
    activeAnimations = 0;
    animationRunning = false;
}


void BlackjackWindow::onPlayAgain()
{
    if (animationRunning || !manager.isRoundOver()) {
        return;
    }

    if (!requestWager(manager, this)) {

        showActionMessage(
            "Unable to start betting round."
            );

        return;
    }

    clearDisplayedCards();

    ui->playAgainButton->hide();
    ui->mainMenuButton->hide();

    ui->playerScoreLabel->setText(
        "Your Score: 0"
        );

    ui->dealerScoreLabel->setText(
        "Dealer Score: ?"
        );

    displayInitialCards();

    updatePlayerScore();
    updateDealerScore();
    updateButtons();

    showActionMessage(
        "New Blackjack round started!"
        );
}

void BlackjackWindow::onMainMenu()
{
    if (animationRunning) {
        return;
    }
    emit backRequested();
}

BlackjackWindow::~BlackjackWindow()
{
    delete ui;
}
