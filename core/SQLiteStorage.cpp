#include "SQLiteStorage.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDebug>
#include <QDir>
#include <QStandardPaths>
#include <stdexcept>

SQLiteStorage::SQLiteStorage()
{
    db = QSqlDatabase::addDatabase(
        "QSQLITE",
        "casino_connection"
        );

    QString directory =
        QStandardPaths::writableLocation(
            QStandardPaths::AppDataLocation
            );

    QDir().mkpath(directory);

    db.setDatabaseName(
        QDir(directory).filePath("casino.db")
        );
}

bool SQLiteStorage::initialize()
{
    if (!db.open()) {
        qWarning() << db.lastError().text();
        return false;
    }

    QSqlQuery query(db);

    if (!query.exec("PRAGMA foreign_keys = ON")) {
        qWarning() << query.lastError().text();
        return false;
    }

    if (!query.exec(
            "CREATE TABLE IF NOT EXISTS players ("
            "player_id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "username TEXT NOT NULL UNIQUE"
            ")"
            )) {
        qWarning() << query.lastError().text();
        return false;
    }
    if (!query.exec(
            "CREATE TABLE IF NOT EXISTS player_bank ("
            "player_id INTEGER PRIMARY KEY, "
            "balance INTEGER NOT NULL DEFAULT 10000000, "
            "CHECK(balance >= 0)"
            ")"
            )) {
        qWarning() << query.lastError().text();

        return false;
    }

    if (!query.exec(
            "CREATE TABLE IF NOT EXISTS game_results ("
            "result_id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "player_id INTEGER NOT NULL,"
            "game_type TEXT NOT NULL,"
            "result TEXT NOT NULL "
            "CHECK(result IN ('Win', 'Loss', 'Tie')),"
            "played_at DATETIME DEFAULT CURRENT_TIMESTAMP,"
            "FOREIGN KEY(player_id) REFERENCES players(player_id)"
            ")"
            )) {
        qWarning() << query.lastError().text();
        return false;
    }
    qDebug() << "Database initialized successfully";
    qDebug() << "Database location:" << db.databaseName();
    qDebug() << "Database open:" << db.isOpen();
    qDebug() << "Database tables:" << db.tables();
    if (!query.exec(
            "INSERT OR IGNORE INTO players "
            "(player_id, username) "
            "VALUES (1, 'Player1')"
            )) {
        qWarning() << query.lastError().text();
        return false;
    }

    return true;
}

bool SQLiteStorage::changeBalance(
    int playerId,
    std::int64_t amount)
{
    QSqlQuery query(db);

    if (!query.prepare(
            "UPDATE player_bank "
            "SET balance = balance + :amount "
            "WHERE player_id = :playerId "
            "AND balance + :amount >= 0"
            )) {
        return false;
    }

    query.bindValue(
        ":amount",
        static_cast<qlonglong>(amount)
        );

    query.bindValue(":playerId", playerId);

    if (!query.exec()) {
        qWarning() << query.lastError().text();
        return false;
    }

    return query.numRowsAffected() == 1;
}
bool SQLiteStorage::initializeBank(int playerId)
{
    QSqlQuery query(db);

    if (!query.prepare(
            "INSERT INTO player_bank (player_id, balance) "
            "VALUES (:playerId, 10000000) "
            "ON CONFLICT(player_id) DO NOTHING"
            )) {
        return false;
    }

    query.bindValue(":playerId", playerId);

    if (!query.exec()) {
        qWarning() << query.lastError().text();
        return false;
    }

    return true;
}

bool SQLiteStorage::recordResult(
    int playerId,
    const std::string& gameType,
    RoundResult result)
{
    QString resultText;

    switch (result) {
    case RoundResult::Win:
        resultText = "Win";
        break;

    case RoundResult::Loss:
        resultText = "Loss";
        break;

    case RoundResult::Tie:
        resultText = "Tie";
        break;

    default:
        return false;
    }

    QSqlQuery query(db);

    query.prepare(
        "INSERT INTO game_results "
        "(player_id, game_type, result) "
        "VALUES (:playerId, :gameType, :result)"
        );

    query.bindValue(":playerId", playerId);

    query.bindValue(
        ":gameType",
        QString::fromStdString(gameType)
        );

    query.bindValue(":result", resultText);

    if (!query.exec()) {
        qWarning() << query.lastError().text();
        return false;
    }

    return true;
}
std::int64_t SQLiteStorage::getBalance(
    int playerId) const
{
    QSqlQuery query(db);

    if (!query.prepare(
            "SELECT balance "
            "FROM player_bank "
            "WHERE player_id = :playerId"
            )) {
        throw std::runtime_error(
            query.lastError().text().toStdString()
            );
    }

    query.bindValue(":playerId", playerId);

    if (!query.exec()) {
        throw std::runtime_error(
            query.lastError().text().toStdString()
            );
    }

    if (!query.next()) {
        throw std::runtime_error(
            "Player bank account not found"
            );
    }

    return query.value(0).toLongLong();
}
PlayerStats SQLiteStorage::getStatistics(
    int playerId,
    const std::string& gameType) const
{
    PlayerStats stats;

    QSqlQuery query(db);

    QString sql =
        "SELECT result, COUNT(*) "
        "FROM game_results "
        "WHERE player_id = :playerId ";

    if (!gameType.empty()) {
        sql += "AND game_type = :gameType ";
    }

    sql += "GROUP BY result";

    query.prepare(sql);

    query.bindValue(":playerId", playerId);

    if (!gameType.empty()) {
        query.bindValue(
            ":gameType",
            QString::fromStdString(gameType)
            );
    }

    if (!query.exec()) {
        throw std::runtime_error(
            query.lastError().text().toStdString()
            );
    }

    while (query.next()) {

        QString result = query.value(0).toString();
        int count = query.value(1).toInt();

        if (result == "Win") {
            stats.wins = count;
        }
        else if (result == "Loss") {
            stats.losses = count;
        }
        else if (result == "Tie") {
            stats.ties = count;
        }
    }

    return stats;
}