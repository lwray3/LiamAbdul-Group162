#include "GameFactory.h"
#include <stdexcept>
#include <utility>

void GameFactory::registerCreator(
    const std::string& gameName,
    std::unique_ptr<IGameCreator> creator)
{
    if (!creator) {
        throw std::invalid_argument("Invalid game creator");
    }

    if (creators.find(gameName) != creators.end()) {
        throw std::invalid_argument("Game already registered");
    }

    creators.emplace(gameName, std::move(creator));
}


std::unique_ptr<IGame> GameFactory::createGame(const std::string& gameName) const
{
    auto da_game = creators.find(gameName);

    if (da_game == creators.end()) {
        throw std::invalid_argument("Unknown game: " + gameName);
    }

    return da_game->second->createGame();
}


std::vector<std::string>
GameFactory::getAvailableGames() const
{
    std::vector<std::string> games;

    for (const auto& entry : creators) {
        games.push_back(entry.first);
    }

    return games;
}