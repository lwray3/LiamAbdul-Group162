#ifndef IGAMECREATOR_H
#define IGAMECREATOR_H

#include "IGame.h"
#include <memory>

class IGameCreator
{
public:
    virtual ~IGameCreator() = default;

    virtual std::unique_ptr<IGame> createGame() const = 0;
};

#endif