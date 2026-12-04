#ifndef ROUNDSETTLEMENT_H
#define ROUNDSETTLEMENT_H

#include "GameAction.h"
#include "RoundResult.h"

struct RoundSettlement
{
    RoundResult result = RoundResult::None;

    Money totalWagered = 0;

    Money payout = 0;

    Money getNetProfit() const
    {
        return payout - totalWagered;
    }
};

#endif