#ifndef BACCARAT_H
#define BACCARAT_H

#include "IGame.h"
#include "Deck.h"
#include "Player.h"
#include "RulesTutorial.h"
class Baccarat : public IGame {
private:
    Deck deck;
    Player player;
    Player banker;
    RoundResult result = RoundResult::None;
    bool roundOver = true;

public:
    Baccarat();

    void startRound() override;

    int calcScore(
        const std::vector<CardPtr>& hand
        ) const;

    RulesTutorial explain_rules() const override;
    void reset() override;
    bool isRoundOver() const override;
    virtual RoundResult getRoundResult() const;
    virtual std::string getGameName() const;
    void playRound();

    int getPlayerScore() const;
    int getBankerScore() const;

    const Player& getPlayer() const;
    const Player& getBanker() const;
};

#endif
