#ifndef GAMESNAPSHOT_H
#define GAMESNAPSHOT_H

#include "Card.h"
#include "GameAction.h"
#include <vector>
#include <string>
#include <optional>
#include <unordered_map>
#include <stdexcept>
#include "PokerStatistics.h"
#include <optional>

struct HandSnapshot
{
    std::string id;
    std::string name;

    std::vector<CardPtr> cards;

    std::optional<int> score;
};

struct GameSnapshot {

    std::string gameName;
    std::string message;

    std::vector<HandSnapshot> hands;

    std::unordered_map<std::string, Money> amounts;

    std::unordered_map<std::string, std::string> details;

    std::unordered_map<std::string, double> handStatistics;

    bool roundOver = false;
    bool dealerTurn = false;
    bool dealerShouldHit = false;

    RoundResult result = RoundResult::None;

    const HandSnapshot& getHand(
        const std::string& handId) const
    {
        for (const HandSnapshot& hand : hands) {
            if (hand.id == handId) {
                return hand;
            }
        }

        throw std::logic_error(
            "Hand not found: " + handId
            );
    }
};
#endif