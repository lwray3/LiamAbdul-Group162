#ifndef BLACKJACKCREATOR_H
#define BLACKJACKCREATOR_H

#include "IGameCreator.h"
#include "Blackjack.h"

class BlackjackCreator : public IGameCreator
{
public:
    std::unique_ptr<IGame> createGame() const override
    {
        return std::make_unique<Blackjack>();
    }
};

#endif