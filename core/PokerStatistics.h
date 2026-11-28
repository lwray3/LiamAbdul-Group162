#ifndef POKERSTATISTICS_H
#define POKERSTATISTICS_H

#include "Card.h"
#include <vector>

struct PokerStats
{
    double winProbability = 0.0;
    double lossProbability = 0.0;
    double tieProbability = 0.0;
};

class PokerStatistics
{
public:
    PokerStats calculate(
        const std::vector<CardPtr>& playerHand,
        const std::vector<CardPtr>& communityCards,
        int simulations = 10000
        ) const;
};

#endif