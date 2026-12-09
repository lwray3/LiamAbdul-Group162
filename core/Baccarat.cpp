#include "Baccarat.h"
#include <stdio.h>
#include <iostream>
#include "TutorialBuilder.h"

Baccarat::Baccarat()
{
    startRound(RoundConfig());
}

GameSnapshot Baccarat::getSnapshot() const
{
    GameSnapshot snapshot;

    snapshot.gameName = "Baccarat";
    snapshot.roundOver = isRoundOver();
    snapshot.result = getRoundResult();

    // Player's hand
    HandSnapshot playerHand;

    playerHand.id = "player";
    playerHand.name = "Player";
    playerHand.cards = player.getHand();

    if (!playerHand.cards.empty()) {
        playerHand.score = getPlayerScore();
    }

    snapshot.hands.push_back(playerHand);

    // Banker's hand
    HandSnapshot bankerHand;

    bankerHand.id = "banker";
    bankerHand.name = "Banker";
    bankerHand.cards = banker.getHand();

    if (!bankerHand.cards.empty()) {
        bankerHand.score = getBankerScore();
    }

    snapshot.hands.push_back(bankerHand);

    // Betting information
    snapshot.amounts["currentBet"] = currentBet;

    // Round result message
    if (isRoundOver()) {
        if (snapshot.result == RoundResult::Win) {
            snapshot.message = "Player wins!";
        }
        else if (snapshot.result == RoundResult::Loss) {
            snapshot.message = "Banker wins!";
        }
        else if (snapshot.result == RoundResult::Tie) {
            snapshot.message = "It's a tie!";
        }
    }

    return snapshot;
}

std::vector<ActionInfo> Baccarat::getAvailableActions() const
{
    std::vector<ActionInfo> actions;

    if (isRoundOver()) {
        return actions;
    }

    actions.push_back({
        "deal",
        "Deal",
        false,
        0,
        0
    });

    return actions;
}

void Baccarat::startRound(const RoundConfig& config)
{
    deck.reset();
    deck.shuffle();

    player.clearHand();
    banker.clearHand();

    result = RoundResult::None;

    roundOver = false;

    currentBet = config.initialBet;

    player.addCard(deck.dealCard());
    banker.addCard(deck.dealCard());

    player.addCard(deck.dealCard());
    banker.addCard(deck.dealCard());
}

int Baccarat::calcScore(
    const std::vector<CardPtr>& hand
    ) const
{
    int total = 0;

    for (CardPtr card : hand) {
        int value = static_cast<int>(card->getRank());

        if (value == 14) {
            value = 1;  // Ace
        }
        else if (value >= 10) {
            value = 0;  // 10, J, Q, K
        }

        total += value;
    }

    return total % 10;
}

RoundSettlement Baccarat::getSettlement() const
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
std::string Baccarat::getHouseAdvantageExplanation() const
{
    return
        "WHY DOES THE HOUSE HAVE AN ADVANTAGE?\n\n"

        "1. Baccarat is primarily a game of chance.\n"
        "Players have little control over the outcome because "
        "the drawing rules are predetermined.\n\n"

        "2. Banker bets are subject to commission.\n"
        "In standard Baccarat, casinos commonly charge a "
        "5% commission on winning Banker bets.\n\n"

        "3. Every standard bet has a house advantage.\n"
        "Typical house edges for eight-deck Baccarat are:\n"
        "Banker bet: approximately 1.06%.\n"
        "Player bet: approximately 1.24%.\n"
        "Tie bet paying 8 to 1: approximately 14.36%.\n\n"

        "4. Previous outcomes do not guarantee future wins.\n"
        "Winning and losing streaks do not establish a "
        "reliable method of overcoming the house edge.\n\n"

        "Baccarat is not a reliable way to make money. "
        "Over repeated bets, the casino expects to profit.";
}

bool Baccarat::performAction(
    const GameAction& action
    )
{
    if (isRoundOver()) {

        return false;
    }

    if (action.id == "deal") {

        playRound();

        return true;
    }

    return false;
}

RoundResult Baccarat::getRoundResult() const
{
    if (!isRoundOver() ||
        getPlayer().getHand().empty() ||
        getBanker().getHand().empty()) {
        return RoundResult::None;
    }

    int playerScore = getPlayerScore();
    int bankerScore = getBankerScore();

    if (playerScore > bankerScore) {
        return RoundResult::Win;
    }
    else if (bankerScore > playerScore) {
        return RoundResult::Loss;
    }
    else {
        return RoundResult::Tie;
    }
}


std::string Baccarat::getGameName() const {
    return "Baccarat";
}
void Baccarat::playRound()
{
    if (roundOver) {
        return;
    }

    int playerScore = getPlayerScore();
    int bankerScore = getBankerScore();

    // Natural 8 or 9: no additional cards.
    if (playerScore >= 8 || bankerScore >= 8) {
        roundOver = true;
    }
    else {
        bool playerDrew = false;
        int thirdCardValue = -1;

        // Player draws on totals of 0-5.
        if (playerScore <= 5) {
            CardPtr thirdCard = deck.dealCard();
            player.addCard(thirdCard);
            playerDrew = true;

            thirdCardValue = static_cast<int>(
                thirdCard->getRank()
                );

            if (thirdCardValue == 14) {
                thirdCardValue = 1;
            }
            else if (thirdCardValue >= 10) {
                thirdCardValue = 0;
            }
        }

        // Standard banker third-card rules.
        bool bankerDraws = false;

        if (!playerDrew) {
            bankerDraws = bankerScore <= 5;
        }
        else {
            if (bankerScore <= 2) {
                bankerDraws = true;
            }
            else if (bankerScore == 3) {
                bankerDraws = thirdCardValue != 8;
            }
            else if (bankerScore == 4) {
                bankerDraws =
                    thirdCardValue >= 2 &&
                    thirdCardValue <= 7;
            }
            else if (bankerScore == 5) {
                bankerDraws =
                    thirdCardValue >= 4 &&
                    thirdCardValue <= 7;
            }
            else if (bankerScore == 6) {
                bankerDraws =
                    thirdCardValue == 6 ||
                    thirdCardValue == 7;
            }
        }

        if (bankerDraws) {
            banker.addCard(deck.dealCard());
        }

        roundOver = true;
    }

    if (getPlayerScore() > getBankerScore()) {
        player.addWin();
    }
    else if (getPlayerScore() < getBankerScore()) {
        player.addLoss();
    }
}

int Baccarat::getPlayerScore() const
{
    return calcScore(player.getHand());
}

int Baccarat::getBankerScore() const
{
    return calcScore(banker.getHand());
}

const Player& Baccarat::getPlayer() const
{
    return player;
}

const Player& Baccarat::getBanker() const
{
    return banker;
}

bool Baccarat::isRoundOver() const
{
    return roundOver;
}

void Baccarat::reset()
{
    player.clearHand();
    banker.clearHand();
    deck.reset();
    roundOver = true;
}

RulesTutorial Baccarat::explain_rules() const
{
    return TutorialBuilder()
    .setTitle("Baccarat Tutorial")

        .addStep(
            "The objective of Baccarat is to predict "
            "which hand will have a value closest to 9."
            )

        .addStep(
            "There are two hands in Baccarat: "
            "the Player hand and the Banker hand."
            )

        .addStep(
            "Before the cards are dealt, you can bet "
            "on the Player, Banker or a Tie."
            )

        .addStep(
            "Cards numbered 2 through 9 are worth "
            "their face value. Aces are worth 1. "
            "Tens, Jacks, Queens and Kings are worth 0."
            )

        .addStep(
            "Only the last digit of a hand's total "
            "determines its value. For example, a hand "
            "containing a 7 and an 8 has a value of 5."
            )

        .addStep(
            "At the beginning of the round, two cards "
            "are dealt to both the Player and Banker."
            )

        .addStep(
            "If either hand has an initial value of "
            "8 or 9, it is called a natural and no "
            "additional cards are drawn."
            )

        .addStep(
            "If there is no natural, a third card may "
            "be dealt according to Baccarat's drawing "
            "rules. These decisions are automatic."
            )

        .addStep(
            "The hand with a final value closest "
            "to 9 wins. If both hands have the same "
            "value, the result is a tie."
            )

        .addStep(
            "Your bet determines whether you win, "
            "lose or have your stake returned."
            )

        .addStep(
            "You have completed the Baccarat tutorial! "
            "You are now ready to play."
            )

        .build();
}