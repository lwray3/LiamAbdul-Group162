#ifndef BLACKJACK_H
#define BLACKJACK_H

#include "IGame.h"
#include "Deck.h"
#include "Player.h"
#include "RulesTutorial.h"
#include "RoundConfig.h"

class Blackjack : public IGame {
private:
    Deck deck;
    Player player;
    Player dealer;
    bool dealerTurn = false;
    bool roundOver = false;
    RoundResult result = RoundResult::None;
    Money currentBet = 0;


public:
    Blackjack();
    bool performAction(
        const GameAction& action
        ) override;

    std::vector<ActionInfo>
    getAvailableActions() const override;

    GameSnapshot getSnapshot() const override;
    void startRound(const RoundConfig& config) override;
    bool dealerShouldHit() const;
    std::string getHouseAdvantageExplanation() const override;
    RoundResult getRoundResult() const override;
    std::string getGameName() const override;
    RoundSettlement getSettlement() const;
    CardPtr dealerHit();
    void finishRound();
    bool isDealerTurn() const;
    int calcScore(const std::vector<CardPtr>& hand) const;
    RulesTutorial explain_rules() const override;
    void reset() override;
    bool isRoundOver() const override;

    // Blackjack-specific functions
    CardPtr hit();
    void stand();

    bool canHit() const;
    bool canStand() const;

    int getPlayerScore() const;
    int getDealerScore() const;

    const Player& getPlayer() const;
    const Player& getDealer() const;
};

#endif