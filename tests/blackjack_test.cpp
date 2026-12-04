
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
    // Create two separate Blackjack games.
    auto gameA = GameFactory::createBlackjack();
    auto gameB = GameFactory::createBlackjack();

    // Record Game B's initial hand sizes.
    const auto playerCardsBefore =
        gameB->getPlayer().getHand().size();

    const auto dealerCardsBefore =
        gameB->getDealer().getHand().size();

    // Start a round in Game A only.
    gameA->startRound();

    // Game A should receive two cards per hand.
    EXPECT_EQ(gameA->getPlayer().getHand().size(), 2u);
    EXPECT_EQ(gameA->getDealer().getHand().size(), 2u);

    // Game B must remain unchanged.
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
    // Create a new Blackjack game.
    auto game = GameFactory::createBlackjack();

    // Check whether the constructor automatically
    // deals two cards to each participant.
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
    // Create a Blackjack game.
    auto game = GameFactory::createBlackjack();

    // Create a hand using CardPtr instead of Card.
    std::vector<CardPtr> hand = {
        std::make_shared<Card>(Rank::ace, Suit::hearts),
        std::make_shared<Card>(Rank::nine, Suit::clubs),
        std::make_shared<Card>(Rank::five, Suit::diamonds)
    };

    // Ace = 1, because counting it as 11 would bust.
    // 1 + 9 + 5 = 15.
    EXPECT_EQ(game->calcScore(hand), 15);
}


TEST(BlackjackTest, AceCountsAsElevenWhenSafe)
{
    // Create a Blackjack game.
    auto game = GameFactory::createBlackjack();

    // Construct a hand containing Ace and 7.
    std::vector<CardPtr> hand = {
        std::make_shared<Card>(Rank::ace, Suit::hearts),
        std::make_shared<Card>(Rank::seven, Suit::clubs)
    };

    // Ace = 11, since the total doesn't exceed 21.
    // 11 + 7 = 18.
    EXPECT_EQ(game->calcScore(hand), 18);
}


TEST(BlackjackTest, MultipleAcesAreHandledCorrectly)
{
    // Create a Blackjack game.
    auto game = GameFactory::createBlackjack();

    // A hand containing two Aces and a 9.
    std::vector<CardPtr> hand = {
        std::make_shared<Card>(Rank::ace, Suit::hearts),
        std::make_shared<Card>(Rank::ace, Suit::clubs),
        std::make_shared<Card>(Rank::nine, Suit::diamonds)
    };

    // One Ace must count as 11 and the other as 1.
    // 11 + 1 + 9 = 21.
    EXPECT_EQ(game->calcScore(hand), 21);
}
