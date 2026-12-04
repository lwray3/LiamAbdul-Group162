#ifndef BACCARATCREATOR_H
#define BACCARATCREATOR_H

#include "IGameCreator.h"
#include "Baccarat.h"

class BaccaratCreator : public IGameCreator
{
public:
    std::unique_ptr<IGame> createGame() const override
    {
        return std::make_unique<Baccarat>();
    }
};

#endif