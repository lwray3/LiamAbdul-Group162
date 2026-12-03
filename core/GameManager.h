#ifndef GAMEMANAGER_H
#define GAMEMANAGER_H

#include <memory>
#include "IGame.h"
#include "IDataStorage.h"
#include "RoundResult.h"

class GameManager
{
private:
    std::unique_ptr<IGame> currentGame;
    IDataStorage& storage;
    int playerId = 1;
    bool resultRecorded = false;

public:
    explicit GameManager(IDataStorage& storage);
    void setGame(std::unique_ptr<IGame> game);
    IGame* getGame() const;
    void startRound();
    void restartRound();
    bool isRoundOver() const;
    bool recordRoundResult();
    void clearGame();
};

#endif