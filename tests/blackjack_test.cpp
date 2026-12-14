#include "core/BlackjackCreator.h"
#include <gtest/gtest.h>

#include "core/Blackjack.h"
#include "core/GameFactory.h"
#include <memory>
#include <vector>

static std::unique_ptr<Blackjack> createBlackjackForTest()
{
    GameFactory factory;

    factory.registerCreator(
        "Blackjack", std::make_unique<BlackjackCreator>()
        );

    auto game = factory.createGame("Blackjack");

    auto* blackjack = dynamic_cast<Blackjack*>(game.get());

    if (!blackjack)
        return nullptr;

    game.release();

    return std::unique_ptr<Blackjack>(blackjack);
}
TEST(BlackjackTest, StartsWithTwoCardsEach)
{
    auto game = createBlackjackForTest();

    game->startRound(RoundConfig{});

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
    auto gameA = createBlackjackForTest();
    auto gameB = createBlackjackForTest();

    ASSERT_NE(gameA, nullptr);
    ASSERT_NE(gameB, nullptr);
    const auto playerCardsBefore =
        gameB->getPlayer().getHand().size();

    const auto dealerCardsBefore =
        gameB->getDealer().getHand().size();

    gameA->startRound(RoundConfig{});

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
    auto game = createBlackjackForTest();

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
    auto game = createBlackjackForTest();

    std::vector<CardPtr> hand = {
        std::make_shared<Card>(Rank::ace, Suit::hearts),
        std::make_shared<Card>(Rank::nine, Suit::clubs),
        std::make_shared<Card>(Rank::five, Suit::diamonds)
    };

    EXPECT_EQ(game->calcScore(hand), 15);
}


TEST(BlackjackTest, AceCountsAsElevenWhenSafe)
{
    auto game = createBlackjackForTest();

    std::vector<CardPtr> hand = {
        std::make_shared<Card>(Rank::ace, Suit::hearts),
        std::make_shared<Card>(Rank::seven, Suit::clubs)
    };

    EXPECT_EQ(game->calcScore(hand), 18);
}


TEST(BlackjackTest, MultipleAcesAreHandledCorrectly)
{
    auto game = createBlackjackForTest();

    std::vector<CardPtr> hand = {
        std::make_shared<Card>(Rank::ace, Suit::hearts),
        std::make_shared<Card>(Rank::ace, Suit::clubs),
        std::make_shared<Card>(Rank::nine, Suit::diamonds)
    };

    EXPECT_EQ(game->calcScore(hand), 21);
}
