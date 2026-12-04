#ifndef GAMEACTION_H
#define GAMEACTION_H

#include <string>
#include <cstdint>

using Money = std::int64_t; // Store money in cents

struct GameAction
{
    std::string id;
    Money amount = 0;
};

#endif