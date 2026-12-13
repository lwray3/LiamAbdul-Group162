
#include <gtest/gtest.h>

#include "core/Blackjack.h"
#include "core/GameFactory.h"
#include <memory>
#include <vector>

TEST(BlackjackTest, StartsWithTwoCardsEach)
{
    auto game = GameFactory::createBlackjack();

    game->startRound();

    EXPECT_EQ(
        game->getPlayer().getHand().size(),
        2u
    );

    EXPECT_EQ(
        game->getDealer().getHand().size(),
        2u
    );
}

TEST(BlackjackTest, SeparateGamesHaveIndependentHands)
{
    auto gameA = GameFactory::createBlackjack();
    auto gameB = GameFactory::createBlackjack();

    const auto playerCardsBefore =
        gameB->getPlayer().getHand().size();

    const auto dealerCardsBefore =
        gameB->getDealer().getHand().size();

    gameA->startRound();

    EXPECT_EQ(gameA->getPlayer().getHand().size(), 2u);
    EXPECT_EQ(gameA->getDealer().getHand().size(), 2u);

    EXPECT_EQ(
        gameB->getPlayer().getHand().size(),
        playerCardsBefore
        );

    EXPECT_EQ(
        gameB->getDealer().getHand().size(),
        dealerCardsBefore
        );
}


TEST(BlackjackTest, NewGameAlreadyHasInitialCards)
{
    auto game = GameFactory::createBlackjack();

    EXPECT_EQ(
        game->getPlayer().getHand().size(),
        2u
        );

    EXPECT_EQ(
        game->getDealer().getHand().size(),
        2u
        );
}


TEST(BlackjackTest, AceCountsAsOneToAvoidBust)
{
    auto game = GameFactory::createBlackjack();

    std::vector<CardPtr> hand = {
        std::make_shared<Card>(Rank::ace, Suit::hearts),
        std::make_shared<Card>(Rank::nine, Suit::clubs),
        std::make_shared<Card>(Rank::five, Suit::diamonds)
    };

    EXPECT_EQ(game->calcScore(hand), 15);
}


TEST(BlackjackTest, AceCountsAsElevenWhenSafe)
{
    auto game = GameFactory::createBlackjack();

    std::vector<CardPtr> hand = {
        std::make_shared<Card>(Rank::ace, Suit::hearts),
        std::make_shared<Card>(Rank::seven, Suit::clubs)
    };

    EXPECT_EQ(game->calcScore(hand), 18);
}


TEST(BlackjackTest, MultipleAcesAreHandledCorrectly)
{
    auto game = GameFactory::createBlackjack();

    std::vector<CardPtr> hand = {
        std::make_shared<Card>(Rank::ace, Suit::hearts),
        std::make_shared<Card>(Rank::ace, Suit::clubs),
        std::make_shared<Card>(Rank::nine, Suit::diamonds)
    };

    EXPECT_EQ(game->calcScore(hand), 21);
}
