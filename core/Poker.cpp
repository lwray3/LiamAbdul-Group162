
#include "Poker.h"
#include <stdexcept>
#include <iostream>
#include <algorithm>
#include "TutorialBuilder.h"

Poker::Poker()
{
    startRound(RoundConfig()); // Initialize the game by starting the first round
}

void Poker::startRound(const RoundConfig& config)
{
    currentBet = config.initialBet;
    player.clearHand(); // Clear the player's cards from the previous round
    dealer.clearHand(); // Clear the dealer's cards
    communityCards.clear();
    deck.reset();
    deck.shuffle();
    totalPlayerBet = 0;
    playerPayout = 0;

    phase = PokerPhase::PreFlop; // Set the initial phase to PreFlop
    result = PokerResult::None; // Reset the previous round's result
    pot = 0; // Reset the total pot
    currentBet = 0;
    playerBet = 0;
    opponentBet = 0;
    minimumRaise = 20;

    playerTurn = true;
    roundOver = false;

    for (int i = 0; i < 2; ++i) { // Deal two private cards to each participant
        player.addCard(deck.dealCard());
        dealer.addCard(deck.dealCard());
    }
}

RoundSettlement Poker::getSettlement() const
{
    RoundSettlement settlement;

    if (!isRoundOver()) {
        return settlement;
    }

    settlement.result = getRoundResult();

    settlement.totalWagered = totalPlayerBet;

    settlement.payout = playerPayout;

    return settlement;
}

bool Poker::performAction(const GameAction& action)
{
    if (isRoundOver() || !playerTurn) {
        return false;
    }

    if (action.id == "check" && canCheck()) {
        check();
        return true;
    }

    if (action.id == "call" && canCall()) {
        call();
        return true;
    }

    if (action.id == "fold" && canFold()) {
        fold();
        return true;
    }

    if (action.id == "raise" &&
        canRaise(action.amount)) {

        raise(action.amount);
        return true;
    }

    if (action.id == "bet" &&
        canBet(action.amount)) {

        bet(action.amount);
        return true;
    }

    return false;
}

GameSnapshot Poker::getSnapshot() const
{
    GameSnapshot snapshot;

    snapshot.gameName = "Poker";
    snapshot.roundOver = isRoundOver();
    snapshot.result = getRoundResult();

    // Player's hand
    HandSnapshot playerHand;

    playerHand.id = "player";
    playerHand.name = "Player";
    playerHand.cards = getPlayer().getHand();

    snapshot.hands.push_back(playerHand);

    // Dealer's hand
    HandSnapshot dealerHand;

    dealerHand.id = "dealer";
    dealerHand.name = "Computer";
    dealerHand.cards = getDealer().getHand();

    snapshot.hands.push_back(dealerHand);

    // Community cards
    HandSnapshot communityHand;

    communityHand.id = "community";
    communityHand.name = "Community Cards";
    communityHand.cards = getCommunityCards();

    snapshot.hands.push_back(communityHand);

    // Betting information
    snapshot.amounts["pot"] = getPot();
    snapshot.amounts["currentBet"] = getCurrentBet();
    snapshot.amounts["playerChips"] = getPlayerChips();
    snapshot.amounts["dealerChips"] = getDealerChips();
    snapshot.amounts["minimumRaise"] = minimumRaise;
    snapshot.amounts["playerBet"] = playerBet;

    // Poker-specific statistics
    if (player.getHand().size() == 2) {

        PokerStats handStats = getHandStatistics();

        snapshot.handStatistics["winProbability"] =
            handStats.winProbability;
    }

    // Hand rankings
    if (communityCards.size() == 5 &&
        playerHand.cards.size() == 2 &&
        dealerHand.cards.size() == 2) {

        snapshot.details["playerHandRank"] =
            PokerHandEvaluator::categoryName(
                getPlayerHandRank().category
                );

        if (isRoundOver()) {
            snapshot.details["dealerHandRank"] =
                PokerHandEvaluator::categoryName(
                    getDealerHandRank().category
                    );
        }
    }



    // Round result
    if (isRoundOver()) {
        switch (getRoundResult()) {
        case RoundResult::Win:
            snapshot.message = "Player wins!";
            break;

        case RoundResult::Loss:
            snapshot.message = "Computer wins!";
            break;

        case RoundResult::Tie:
            snapshot.message = "It's a tie!";
            break;

        default:
            break;
        }
    }
    snapshot.result = getRoundResult();

    if (communityCards.size() == 5 &&
        player.getHand().size() == 2 &&
        dealer.getHand().size() == 2) {

        const auto playerRank = getPlayerHandRank();

        snapshot.details["playerHandRank"] =
            PokerHandEvaluator::categoryName(
                playerRank.category
                );

        if (isRoundOver()) {

            const auto dealerRank = getDealerHandRank();

            snapshot.details["dealerHandRank"] =
                PokerHandEvaluator::categoryName(
                    dealerRank.category
                    );
        }
    }
    return snapshot;
}
std::string Poker::getHouseAdvantageExplanation() const
{
    return
        "HOW DOES THE CASINO PROFIT FROM POKER?\n\n"

        "1. Casinos collect a rake.\n"
        "In traditional casino Poker, the casino takes a "
        "portion of eligible pots or charges participation "
        "fees, regardless of which player wins.\n\n"

        "2. Players compete against other players.\n"
        "Experienced opponents may have a significant "
        "advantage over inexperienced players.\n\n"

        "3. Skill does not eliminate financial risk.\n"
        "Even experienced players can experience substantial "
        "losses because of randomness and variance.\n\n"

        "4. Repeated fees reduce player returns.\n"
        "The rake removes money from the player pool, making "
        "Poker collectively negative-sum for the players.\n\n"

        "5. Short-term success does not guarantee profit.\n"
        "Winning several hands does not mean that future "
        "hands will be profitable.\n\n"

        "Poker should be treated as entertainment rather "
        "than a guaranteed source of income.";
}

PokerStats Poker::getHandStatistics() const {
    return stats.calculate(player.getHand(), communityCards);
}

bool Poker::isRoundOver() const
{
    return phase == PokerPhase::Finished; // Check whether the game has reached its final phase
}

bool Poker::canCall() const
{
    if (roundOver || !playerTurn) { // Cannot call if the round is over or it is not the player's turn
        return false;
    }
    int amountToCall = currentBet - playerBet; // Calculate how many chips are needed to match the current bet
    return amountToCall > 0 && playerChips > 0; // Allow calling if there is an outstanding bet and the player has chips
}

bool Poker::canFold() const
{
    return !isRoundOver() && // Folding is only allowed while the round is active
           phase != PokerPhase::Showdown &&
           phase != PokerPhase::Finished;
}

RoundResult Poker::getRoundResult() const
{
    switch (result) {

    case PokerResult::PlayerWins:
        return RoundResult::Win;

    case PokerResult::DealerWins:
        return RoundResult::Loss;

    case PokerResult::Tie:
        return RoundResult::Tie;

    default:
        return RoundResult::None;
    }
}

std::string Poker::getGameName() const
{
    return "Poker";
}

void Poker::call()
{
    if (!canCall()) { // Check whether the player is allowed to call
        throw std::logic_error("Player cannot call");
    }
    int amountToCall = currentBet - playerBet; // Calculate the amount required to match the bet
    int amountPaid = std::min(amountToCall, playerChips); // Limit payment to the player's available chips
    playerChips -= amountPaid;
    playerBet += amountPaid;
    pot += amountPaid;
    playerTurn = false; // End the player's turn
}

bool Poker::canCheck() const
{
    return !isRoundOver(); // Allow checking as long as the round has not finished
}


bool Poker::canRaise(int raiseAmount) const
{
    if (roundOver || !playerTurn) { // Cannot raise if the round is over or it is not the player's turn
        return false;
    }
    if (raiseAmount < minimumRaise) { // Ensure the raise meets the minimum required amount
        return false;
    }
    int amountToCall = currentBet - playerBet; // Determine the amount needed to match the current bet
    int totalRequired = amountToCall + raiseAmount; // Calculate the total chips required for the raise
    return totalRequired <= playerChips; // Check whether the player has enough chips
}

void Poker::reset() {
    startRound(RoundConfig()); // Restart the game by resetting the cards, deck, phase, and pot
}

void Poker::raise(int raiseAmount)
{
    if (!canRaise(raiseAmount)) { // Validate the raise before modifying the game state
        throw std::logic_error("Invalid raise");
    }

    int amountToCall = currentBet - playerBet; // Calculate the chips needed to match the current bet
    int totalRequired = amountToCall + raiseAmount; // Add the additional raise amount
    playerChips -= totalRequired; // Deduct the total amount from the player's chips
    playerBet += totalRequired;
    pot += totalRequired;
    currentBet = playerBet; // Update the highest current bet
    minimumRaise = raiseAmount;
    playerTurn = false; // End the player's turn
}

bool Poker::canBet(int betAmount) const
{
    return !isRoundOver() &&
           betAmount > 0 &&
           playerChips >= betAmount &&
           dealerChips >= betAmount;
}

int Poker::getCurrentBet() const
{
    return currentBet; // Return the current highest bet
}

void Poker::check()
{
    if (!canCheck()) { // Verify that checking is allowed
        throw std::logic_error("Cannot check");
    }
    advancePhase(); // Move to the next stage of the Poker round
}

void Poker::bet(int betAmount)
{
    if (!canBet(betAmount)) { // Validate the selected bet
        throw std::logic_error("Cannot bet");
    }

    playerChips -= betAmount; // Deduct the player's bet
    dealerChips -= betAmount; // Computer matches the bet

    pot += betAmount * 2; // Add both bets to the pot

    advancePhase(); // Move to the next Poker phase
}
void Poker::fold()
{
    if (isRoundOver()) { // Prevent folding after the round has ended
        throw std::logic_error("Round already finished");
    }
    result = PokerResult::DealerWins; // The dealer automatically wins when the player folds
    dealerChips += pot; // Award the entire pot to the dealer
    pot = 0; // Clear the pot
    player.addLoss(); // Increment the player's loss count
    phase = PokerPhase::Finished; // Mark the round as finished
}

void Poker::advancePhase()
{
    switch (phase) { // Determine which stage of Texas Hold'em is currently active
    case PokerPhase::PreFlop:
        deck.dealCard(); // Burn the top card before dealing the flop
        for (int i = 0; i < 3; ++i) { // Deal three community cards
            communityCards.push_back(deck.dealCard());
        }
        phase = PokerPhase::Flop; // Advance to the Flop phase
        break;

    case PokerPhase::Flop:
        deck.dealCard(); // Burn the top card before the turn
        communityCards.push_back(deck.dealCard()); // Deal the fourth community card
        phase = PokerPhase::Turn; // Advance to the Turn phase
        break;

    case PokerPhase::Turn:
        deck.dealCard(); // Burn the top card before the river
        communityCards.push_back(deck.dealCard()); // Deal the fifth and final community card
        phase = PokerPhase::River; // Advance to the River phase
        break;

    case PokerPhase::River:
        phase = PokerPhase::Showdown; // Enter the final hand comparison phase
        showdown(); // Determine the winner based on the best Poker hand
        break;

    default:
        throw std::logic_error(
            "Cannot advance the current Poker phase" // Prevent invalid phase transitions
            );
    }
}

void Poker::showdown()
{
    PokerHandRank playerRank = getPlayerHandRank(); // Evaluate the player's best five-card hand
    PokerHandRank dealerRank = getDealerHandRank(); // Evaluate the dealer's best five-card hand

    if (dealerRank < playerRank) { // The player wins if their hand ranks higher
        result = PokerResult::PlayerWins;
        playerChips += pot; // Award the pot to the player
        player.addWin(); // Increment the player's win count
    }
    else if (playerRank < dealerRank) { // The dealer wins if their hand ranks higher
        result = PokerResult::DealerWins;
        dealerChips += pot; // Award the pot to the dealer
        player.addLoss(); // Increment the player's loss count
    }
    else {
        result = PokerResult::Tie; // Both participants have equally ranked hands
        playerChips += pot / 2; // Return half the pot to the player
        dealerChips += pot / 2; // Return half the pot to the dealer
    }

    pot = 0; // Reset the pot after distributing winnings
    phase = PokerPhase::Finished; // Mark the round as completed
}

PokerHandRank Poker::getPlayerHandRank() const
{
    std::vector<CardPtr> cards = player.getHand(); // Copy the player's two private cards
    cards.insert(
        cards.end(),
        communityCards.begin(),
        communityCards.end() // Add all community cards to the player's hand
        );
    return PokerHandEvaluator::evaluate(cards); // Determine the player's strongest five-card combination
}

PokerHandRank Poker::getDealerHandRank() const
{
    std::vector<CardPtr> cards = dealer.getHand(); // Copy the dealer's two private cards
    cards.insert(
        cards.end(),
        communityCards.begin(),
        communityCards.end() // Add the five shared community cards
        );
    return PokerHandEvaluator::evaluate(cards); // Determine the dealer's strongest five-card combination
}

PokerPhase Poker::getPhase() const {
    return phase; // Return the current phase of the Poker round
}

PokerResult Poker::getResult() const {
    return result; // Return the result of the round
}

int Poker::getPot() const {
    return pot; // Return the total number of chips currently in the pot
}

RulesTutorial Poker::explain_rules() const
{
    TutorialBuilder builder;

    builder.setTitle("Texas Hold'em Poker Tutorial");

    builder.addStep(
        "The objective is to create the strongest "
        "five-card hand."
        );

    builder.addStep(
        "Each player receives two private cards."
        );

    builder.addStep(
        "The flop reveals three community cards."
        );

    builder.addStep(
        "The turn reveals the fourth community card."
        );

    builder.addStep(
        "The river reveals the fifth community card."
        );

    builder.addStep(
        "Players can check, call, bet, raise or fold "
        "depending on the current game state."
        );

    builder.addStep(
        "The strongest five-card hand wins at showdown."
        );

    builder.addStep(
        "You have completed the Poker tutorial!"
        );

    return builder.build();
}
int Poker::getPlayerChips() const {
    return playerChips;
}

int Poker::getDealerChips() const {
    return dealerChips;
}

std::vector<ActionInfo> Poker::getAvailableActions() const
{
    std::vector<ActionInfo> actions;

    if (isRoundOver() || !playerTurn) {
        return actions;
    }

    if (canCheck()) {
        actions.push_back({"check", "Check"});
    }

    Money minimumBet = BET_AMOUNT;
    Money maximumBet = std::min(playerChips, dealerChips);

    if (maximumBet >= minimumBet && canBet(minimumBet)) {
        actions.push_back({
            "bet",
            "Bet",
            true,
            minimumBet,
            maximumBet
        });
    }

    if (canCall()) {
        actions.push_back({"call", "Call"});
    }

    if (canFold()) {
        actions.push_back({"fold", "Fold"});
    }

    Money amountToCall = currentBet - playerBet;

    Money maximumRaise = playerChips - amountToCall;

    if (maximumRaise >= minimumRaise &&
        canRaise(minimumRaise)) {

        actions.push_back({
            "raise",
            "Raise",
            true,
            minimumRaise,
            maximumRaise
        });
    }
    return actions;
}

const Player& Poker::getPlayer() const {
    return player;
}

const Player& Poker::getDealer() const {
    return dealer;
}

const std::vector<CardPtr>& Poker::getCommunityCards() const {
    return communityCards; // Return a read-only reference to the shared community cards
}
