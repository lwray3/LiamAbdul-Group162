#ifndef BACCARAT_H
#define BACCARAT_H
#include "RoundSettlement.h"
#include "IGame.h"
#include "Deck.h"
#include "Player.h"
#include "RulesTutorial.h"
#include "RoundResult.h"
#include "RoundConfig.h"
#include <string>
class Baccarat : public IGame {
private:
    Deck deck;
    Player player;
    Player banker;
    RoundResult result = RoundResult::None;
    bool roundOver = true;
    Money currentBet = 0;
    void finishRound();

public:
    Baccarat();

    int calcScore(
        const std::vector<CardPtr>& hand
        ) const;

    std::vector<ActionInfo> getAvailableActions() const override;
    bool performAction(const GameAction& action) override;
    void startRound(const RoundConfig& config) override;
    RulesTutorial explain_rules() const override;
    void reset() override;
    bool isRoundOver() const override;
    void playRound();
    RoundSettlement getSettlement() const override;
    GameSnapshot getSnapshot() const override;
    int getPlayerScore() const;
    int getBankerScore() const;
    std::string getHouseAdvantageExplanation() const override;
    RoundResult getRoundResult() const override;
    std::string getGameName() const override;
    const Player& getPlayer() const;
    const Player& getBanker() const;

};

#endif
