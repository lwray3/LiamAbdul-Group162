#pragma once
#include "RoundResult.h"
#include <vector>
#include <string>
#include "Card.h"
#include "RulesTutorial.h"
#include "GameAction.h"
#include "ActionInfo.h"
#include "GameSnapshot.h"
#include <vector>
#include "RoundSettlement.h"
#include "RoundConfig.h"

class IGame {
public:
    virtual ~IGame() = default;
    virtual void startRound(const RoundConfig& config) = 0; //ensure all the IGame classes have startRound
    virtual RulesTutorial explain_rules() const = 0;
    virtual void reset() = 0; //and the reset method
    virtual bool isRoundOver() const = 0; //and isRoundOver
    virtual std::string getHouseAdvantageExplanation() const = 0;
    virtual RoundResult getRoundResult() const = 0;
    virtual std::string getGameName() const = 0;
    virtual bool performAction(
        const GameAction& action
        ) = 0;

    virtual Money getActionCost(
        const GameAction& action
        ) const
    {
        return 0;
    }

    virtual std::vector<ActionInfo>
    getAvailableActions() const = 0;
    virtual RoundSettlement getSettlement() const = 0;
    virtual GameSnapshot getSnapshot() const = 0;

};
