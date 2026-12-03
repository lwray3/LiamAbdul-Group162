#ifndef SQLITESTORAGE_H
#define SQLITESTORAGE_H

#include "IDataStorage.h"
#include <QSqlDatabase>

class SQLiteStorage : public IDataStorage
{
private:
    QSqlDatabase db;

public:
    SQLiteStorage();

    bool initialize() override;

    bool recordResult(
        int playerId,
        const std::string& gameType,
        RoundResult result
        ) override;

    PlayerStats getStatistics(
        int playerId,
        const std::string& gameType = ""
        ) const override;
};

#endif