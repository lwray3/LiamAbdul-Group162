#include <iostream>
#include "Blackjack.h"
#include "TutorialBuilder.h"

Blackjack::Blackjack() { //constuctor
    startRound(RoundConfig());
}

void Blackjack::startRound(const RoundConfig& config)
{
    currentBet = config.initialBet;

    result = RoundResult::None;

    player.clearHand();
    dealer.clearHand();

    deck.reset();
    deck.shuffle();

    roundOver = false;
    dealerTurn = false;

    for (int i = 0; i < 2; i++) {

        player.addCard(deck.dealCard());
        dealer.addCard(deck.dealCard());
    }
}

CardPtr Blackjack::hit() // Player requests another card
{

    if (!canHit()) { // Prevent hitting after the round has ended
        throw std::logic_error("Cannot hit: round is over or hitting is not allowed");
    }
    CardPtr new_card = deck.dealCard(); // Prevent hitting after the round has ended
    player.addCard(new_card); // Prevent hitting after the round has ended
    int score = getPlayerScore();

    if (score > 21) {
        // Check if the player busted
        roundOver = true;
        dealerTurn = false;
        player.addLoss();
        result = RoundResult::Loss;
    }
    else if (score == 21) { // Automatically stand if the player reaches 21
        stand();
    }
    return new_card; // Automatically stand if the player reaches 21
}

bool Blackjack::performAction(
    const GameAction& action)
{
    if (action.id == "hit" && canHit()) {
        hit();
        return true;
    }

    if (action.id == "stand" && canStand()) {
        stand();
        return true;
    }

    if (action.id == "dealerHit" &&
        !isRoundOver() &&
        isDealerTurn() &&
        dealerShouldHit()) {

        dealerHit();
        return true;
    }

    if (action.id == "finishRound" &&
        !isRoundOver() &&
        isDealerTurn() &&
        !dealerShouldHit()) {

        finishRound();
        return true;
    }


    return false;
}

std::vector<ActionInfo>
Blackjack::getAvailableActions() const
{
    std::vector<ActionInfo> actions;

    if (isRoundOver()) {
        return actions;
    }

    if (isDealerTurn()) {

        if (dealerShouldHit()) {

            actions.push_back({
                "dealerHit",
                "Dealer Hit"
            });
        }
        else {

            actions.push_back({
                "finishRound",
                "Finish Round"
            });
        }

        return actions;
    }

    if (canHit()) {
        actions.push_back({"hit", "Hit"});
    }

    if (canStand()) {
        actions.push_back({"stand", "Stand"});
    }

    return actions;
}

GameSnapshot Blackjack::getSnapshot() const
{
    GameSnapshot snapshot;
    snapshot.gameName = "Blackjack";
    snapshot.roundOver = isRoundOver();
    snapshot.dealerTurn = isDealerTurn();
    snapshot.result = getRoundResult();

    snapshot.dealerShouldHit =
        !isRoundOver() &&
        isDealerTurn() &&
        dealerShouldHit();

    HandSnapshot playerHand;

    playerHand.id = "player";
    playerHand.name = "Player";
    playerHand.cards = getPlayer().getHand();
    playerHand.score = getPlayerScore();

    snapshot.hands.push_back(playerHand);
    HandSnapshot dealerHand;

    dealerHand.id = "dealer";

    dealerHand.name = "Dealer";

    dealerHand.cards = dealer.getHand();

    if (isDealerTurn() || isRoundOver()) {

        dealerHand.score = calcScore(dealerHand.cards);
    }
    else {

        dealerHand.score = std::nullopt;

        // Hide the dealer's second card
        if (dealerHand.cards.size() >= 2) {

            dealerHand.cards[1] = nullptr;
        }
    }

    snapshot.hands.push_back(dealerHand);

    return snapshot;
}

void Blackjack::stand()// Player stands, dealer draws until reaching 17
{
    if (!canStand()) {
        throw std::logic_error("Cannot stand");
    }

    dealerTurn = true;
}

std::string Blackjack::getHouseAdvantageExplanation() const
{
    return
        "WHY DOES THE HOUSE HAVE AN ADVANTAGE?\n\n"

        "1. The player acts before the dealer.\n"
        "If the player exceeds 21, they immediately lose, "
        "even if the dealer would have busted afterward.\n\n"

        "2. Casino rules favour the house.\n"
        "Rules concerning dealer actions, Blackjack payouts "
        "and doubling restrictions affect the house edge.\n\n"

        "3. Perfect strategy does not guarantee profit.\n"
        "Even when using optimal basic strategy, many casino "
        "Blackjack games retain a house edge of approximately "
        "0.5% or more, depending on the rules.\n\n"

        "4. Repeated gambling increases financial exposure.\n"
        "Although players can win individual rounds, the "
        "negative expected return produces an average "
        "financial loss over repeated bets.\n\n"

        "Blackjack should be treated as entertainment, "
        "not as a reliable way to earn money.";
}

RoundResult Blackjack::getRoundResult() const {
    return result;
}

RoundSettlement Blackjack::getSettlement() const
{
    RoundSettlement settlement;

    if (!isRoundOver()) {
        return settlement;
    }

    settlement.result = getRoundResult();

    settlement.totalWagered = currentBet;

    if (settlement.result == RoundResult::Win) {
        settlement.payout = currentBet * 2;
    }
    else if (settlement.result == RoundResult::Tie) {
        settlement.payout = currentBet;
    }
    else {
        settlement.payout = 0;
    }

    return settlement;
}
std::string Blackjack::getGameName() const {
    return "Blackjack";
}

const Player& Blackjack::getPlayer() const {// Return the player
    return player;
}

const Player& Blackjack::getDealer() const {// Return the dealer
    return dealer;
}


int Blackjack::getPlayerScore() const {
    return calcScore(player.getHand());
}

CardPtr Blackjack::dealerHit() //add a card to the dealer hand
{
    if (!dealerShouldHit()) {
        throw std::logic_error("Dealer cannot hit");
    }

    CardPtr newCard = deck.dealCard();

    dealer.addCard(newCard);

    return newCard;
}

bool Blackjack::dealerShouldHit() const
{
    return !roundOver
           && dealerTurn
           && getDealerScore() < 17; //the dealer should only hit if it's less than 17
}

int Blackjack::getDealerScore() const {
    return calcScore(dealer.getHand());
}

bool Blackjack::canHit() const
{
    return !roundOver
           && !dealerTurn
           && getPlayerScore() < 21;
}

bool Blackjack::canStand() const
{
    return !roundOver && !dealerTurn;
}

bool Blackjack::isDealerTurn() const
{
    return dealerTurn;
}
void Blackjack::finishRound() //perform all of the computations to determine the winner
{
    if (roundOver || !dealerTurn) {
        return;
    }

    if (dealerShouldHit()) {
        throw std::logic_error(
            "Dealer must finish drawing first"
            );
    }
    int playerScore = getPlayerScore(); //get the player score
    int dealerScore = getDealerScore(); //get the score for the dealer

    if (dealerScore > 21) {
        player.addWin();
        result = RoundResult::Win;
    }
    else if (playerScore > dealerScore) {
        player.addWin();
        result = RoundResult::Win;
    }
    else if (dealerScore > playerScore) {
        player.addLoss();
        result = RoundResult::Loss;
    }
    else {
        result = RoundResult::Tie;
    }
    roundOver = true; // Return the dealer
    dealerTurn = false;
}

bool Blackjack::isRoundOver() const { // Check whether the round is finished
    return roundOver;
}

RulesTutorial Blackjack::explain_rules() const
{
    return TutorialBuilder()
    .setTitle("Blackjack Tutorial")

        .addStep(
            "The objective of Blackjack is to get a hand "
            "value as close to 21 as possible without "
            "exceeding 21, while beating the dealer."
            )

        .addStep(
            "Number cards are worth their face value. "
            "Jacks, Queens and Kings are worth 10. "
            "Aces are worth either 1 or 11."
            )

        .addStep(
            "At the beginning of each round, the player "
            "and dealer receive two cards each. One of "
            "the dealer's cards is hidden."
            )

        .addStep(
            "Select Hit to receive another card and "
            "increase the value of your hand."
            )

        .addStep(
            "Select Stand when you are satisfied with "
            "your hand and want to end your turn."
            )

        .addStep(
            "If your hand value exceeds 21, you bust "
            "and automatically lose the round."
            )

        .addStep(
            "Once you stand, the dealer reveals their "
            "hidden card and draws cards until their "
            "hand reaches at least 17."
            )

        .addStep(
            "If the dealer exceeds 21, you win, provided "
            "you have not already busted."
            )

        .addStep(
            "If neither player busts, the hand closest "
            "to 21 wins. Equal scores result in a tie, "
            "also known as a push."
            )

        .addStep(
            "You have completed the Blackjack tutorial! "
            "You are now ready to play."
            )

        .build();
}


int Blackjack::calcScore(
    const std::vector<CardPtr>& hand
    ) const
{
    int score = 0;
    int aces = 0;

    for (const CardPtr& card : hand) {

        if (!card) {
            continue;
        }

        int rank = static_cast<int>(card->getRank());

        if (rank == 14) {

            score += 11;
            aces++;
        }
        else if (rank >= 11 && rank <= 13) {

            score += 10;
        }
        else {

            score += rank;
        }
    }

    // Reduce the value of aces when necessary
    while (score > 21 && aces > 0) {

        score -= 10;
        aces--;
    }

    return score;
}
void Blackjack::reset() { // Reset the game
    startRound(RoundConfig());
}

// Console version of Blackjack