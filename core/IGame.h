#pragma once
#include "RoundResult.h"
#include <vector>
#include <string>
#include "Card.h"
#include "RulesTutorial.h"

class IGame {
public:
    virtual ~IGame() = default;
    virtual void startRound() = 0; //ensure all the IGame classes have startRound
    virtual RulesTutorial explain_rules() const = 0;
    virtual void reset() = 0; //and the reset method
    virtual bool isRoundOver() const = 0; //and isRoundOver
    virtual RoundResult getRoundResult() const = 0;
    virtual std::string getGameName() const = 0;
};
