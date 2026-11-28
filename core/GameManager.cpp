#include "GameManager.h"
#include <utility>

// Constructor
GameManager::GameManager(IDataStorage& storage)
    : storage(storage)
{
}

// Set the current game
void GameManager::setGame(std::unique_ptr<IGame> game)
{
    currentGame = std::move(game);
    resultRecorded = false;
}

IGame* GameManager::getGame() const
{
    return currentGame.get();
}

// Start a new round
void GameManager::startRound()
{
    if (currentGame) {
        currentGame->startRound();
        resultRecorded = false;
    }
}

void GameManager::restartRound()
{
    if (currentGame) {
        currentGame->reset();
        resultRecorded = false;
    }
}

bool GameManager::isRoundOver() const
{
    if (!currentGame) {
        return false;
    }

    return currentGame->isRoundOver();
}

bool GameManager::recordRoundResult()
{
    if (!currentGame || !currentGame->isRoundOver()) {
        return false;
    }
    if (resultRecorded) {
        return true;
    }
    RoundResult result = currentGame->getRoundResult();
    if (result == RoundResult::None) {
        return false;
    }
    bool success = storage.recordResult(
        playerId,
        currentGame->getGameName(),
        result
        );
    if (success) {
        resultRecorded = true;
    }
    return success;
}
void GameManager::clearGame()
{
    currentGame.reset();
    resultRecorded = false;
}