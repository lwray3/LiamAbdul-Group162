#ifndef IDATASTORAGE_H
#define IDATASTORAGE_H
#include <cstdint>
#include <string>
#include "PlayerStats.h"
#include "RoundResult.h"

class IDataStorage
{
public:
    virtual ~IDataStorage() = default;
    virtual bool initializeBank(int playerId) = 0;

    virtual std::int64_t getBalance(
        int playerId
        ) const = 0;

    virtual bool changeBalance(
        int playerId,
        std::int64_t amount
        ) = 0;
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