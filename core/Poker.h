
#ifndef POKER_H
#define POKER_H
#include "GameAction.h"
#include "Deck.h"
#include "Player.h"
#include "pokerEvaluator.h"
#include "IGame.h"
#include "PokerStatistics.h"
#include <vector>
#include "RoundConfig.h"
#include "RoundSettlement.h"

enum class PokerPhase {
    PreFlop,
    Flop,
    Turn,
    River,
    Showdown,
    Finished
};

enum class PokerResult {
    None,
    PlayerWins,
    DealerWins,
    Tie
};

class Poker: public IGame {
private:
    Deck deck;
    Player player;
    Player dealer;
    PokerStatistics stats;

    std::vector<CardPtr> communityCards;

    PokerPhase phase = PokerPhase::PreFlop;
    PokerResult result = PokerResult::None;
    Money totalWagered = 0;
    Money roundPayout = 0;

    Money pot = 0;

    Money playerChips = 100000;
    Money dealerChips = 100000;

    Money currentBet = 0;
    Money playerBet = 0;
    Money opponentBet = 0;

    Money minimumRaise = 2000;

    static constexpr Money BET_AMOUNT = 2000;
    bool playerTurn = true;
    bool roundOver = false;

    void advancePhase();
    void showdown();

public:
    Poker();
    bool performAction(const GameAction& action) override;
    Money getActionCost(
        const GameAction& action
        ) const override;
    std::vector<ActionInfo>
    getAvailableActions() const override;

    GameSnapshot getSnapshot() const override;
    RoundResult getRoundResult() const override;
    std::string getGameName() const override;
    PokerStats getHandStatistics() const;
    RulesTutorial explain_rules() const override;
    void startRound(const RoundConfig& config) override;
    bool canCall() const;
    bool canRaise(Money raiseAmount) const;
    void call();
    void raise(Money raiseAmount);
    Money getPlayerChips() const;
    Money getPot() const;
    Money getCurrentBet() const;
    // Simplified player actions
    void check();
    void bet(Money betAmount);
    std::string getHouseAdvantageExplanation() const override;
    void fold();
    bool canCheck() const;
    bool canBet(Money betAmount) const;
    void reset();
    bool isRoundOver() const;
    PokerPhase getPhase() const;
    PokerResult getResult() const;
    Money getDealerChips() const;
    bool canFold() const;
    const Player& getPlayer() const;
    const Player& getDealer() const;
    virtual RoundSettlement getSettlement() const;
    const std::vector<CardPtr>& getCommunityCards() const;

    PokerHandRank getPlayerHandRank() const;
    PokerHandRank getDealerHandRank() const;
};

#endif
