#ifndef GAMEFACTORY_H
#define GAMEFACTORY_H

#include "IGameCreator.h"

#include <unordered_map>
#include <memory>
#include <string>
#include <vector>

class GameFactory
{
public:
    void registerCreator(
        const std::string& gameName,
        std::unique_ptr<IGameCreator> creator
        );

    std::unique_ptr<IGame> createGame(
        const std::string& gameName
        ) const;

    std::vector<std::string> getAvailableGames() const;

private:
    std::unordered_map<
        std::string,
        std::unique_ptr<IGameCreator>
        > creators;
};

#endif