#ifndef POKERCREATOR_H
#define POKERCREATOR_H

#include "IGameCreator.h"
#include "Poker.h"

class PokerCreator : public IGameCreator
{
public:
    std::unique_ptr<IGame> createGame() const override
    {
        return std::make_unique<Poker>();
    }
};

#endif