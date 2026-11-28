#ifndef IDATASTORAGE_H
#define IDATASTORAGE_H

#include <string>
#include "PlayerStats.h"
#include "RoundResult.h"

class IDataStorage
{
public:
    virtual ~IDataStorage() = default;

    virtual bool initialize() = 0;

    virtual bool recordResult(
        int playerId,
        const std::string& gameType,
        RoundResult result
        ) = 0;

    virtual PlayerStats getStatistics(
        int playerId,
        const std::string& gameType = ""
        ) const = 0;
};

#endif