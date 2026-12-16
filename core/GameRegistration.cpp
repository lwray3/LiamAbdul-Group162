#include "GameRegistration.h"

#include "core/BlackjackCreator.h"
#include "core/PokerCreator.h"
#include "core/BaccaratCreator.h"

void registerGames(GameFactory& factory)
{
    factory.registerCreator(
        "Blackjack",
        std::make_unique<BlackjackCreator>()
        );

    factory.registerCreator(
        "Poker",
        std::make_unique<PokerCreator>()
        );

    factory.registerCreator(
        "Baccarat",
        std::make_unique<BaccaratCreator>()
        );
}
