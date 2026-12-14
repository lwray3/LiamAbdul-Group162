#include "core/BaccaratCreator.h"
#include <gtest/gtest.h>

#include "core/Baccarat.h"
#include "core/GameFactory.h"

static std::unique_ptr<Baccarat> createBaccaratForTest()
{
    GameFactory factory;

    factory.registerCreator(
        "Baccarat", std::make_unique<BaccaratCreator>()
        );

    auto game = factory.createGame("Baccarat");

    auto* baccarat = dynamic_cast<Baccarat*>(game.get());

    if (!baccarat)
        return nullptr;

    game.release();

    return std::unique_ptr<Baccarat>(baccarat);
}

TEST(BaccaratTest, CompletedRoundHasTwoOrThreeCardsPerHand)
{
    auto game = createBaccaratForTest();
    ASSERT_NE(game, nullptr);

    game->startRound(RoundConfig{});
    game->playRound();

    const auto playerCards =
        game->getPlayer().getHand().size();

    const auto bankerCards =
        game->getBanker().getHand().size();

    EXPECT_GE(playerCards, 2u);
    EXPECT_LE(playerCards, 3u);

    EXPECT_GE(bankerCards, 2u);
    EXPECT_LE(bankerCards, 3u);
}

#include <memory>
#include <vector>

struct BaccaratScoreCase {
    std::vector<Rank> ranks;
    int expectedScore;
};

class BaccaratScoreTest
    : public ::testing::TestWithParam<BaccaratScoreCase> {
};

TEST_P(BaccaratScoreTest, CalculatesCorrectScore)
{
    Baccarat game;

    std::vector<CardPtr> hand;

    const auto& testCase = GetParam();

    for (size_t i = 0; i < testCase.ranks.size(); ++i) {
        Suit suit = (i % 2 == 0)
        ? Suit::hearts
        : Suit::clubs;

        hand.push_back(
            std::make_shared<Card>(testCase.ranks[i], suit)
            );
    }

    EXPECT_EQ(
        game.calcScore(hand),
        testCase.expectedScore
        );
}

INSTANTIATE_TEST_SUITE_P(
    BaccaratExamples,
    BaccaratScoreTest,
    ::testing::Values(
        BaccaratScoreCase{{Rank::seven, Rank::eight}, 5},
        BaccaratScoreCase{{Rank::ace, Rank::nine}, 0},
        BaccaratScoreCase{{Rank::nine, Rank::nine}, 8},
        BaccaratScoreCase{{Rank::ace, Rank::seven}, 8},
        BaccaratScoreCase{{Rank::nine, Rank::seven, Rank::five}, 1},
        BaccaratScoreCase{{Rank::ace, Rank::nine, Rank::five}, 5}
        )
    );

TEST(BaccaratTest, CannotPlayCompletedRoundAgain)
{
    Baccarat game;
    game.startRound(RoundConfig{});


    EXPECT_FALSE(game.isRoundOver());

    game.playRound();
    ASSERT_TRUE(game.isRoundOver());

    const auto playerCards = game.getPlayer().getHand().size();
    const auto bankerCards = game.getBanker().getHand().size();

    const int playerScore = game.getPlayerScore();
    const int bankerScore = game.getBankerScore();

    game.playRound();

    EXPECT_TRUE(game.isRoundOver());

    EXPECT_EQ(game.getPlayer().getHand().size(), playerCards);
    EXPECT_EQ(game.getBanker().getHand().size(), bankerCards);

    EXPECT_EQ(game.getPlayerScore(), playerScore);
    EXPECT_EQ(game.getBankerScore(), bankerScore);
}

TEST(BaccaratTest, ResetClearsHandsAndAllowsNewRound)
{
    Baccarat game;
    game.startRound(RoundConfig{});

    game.playRound();
    ASSERT_TRUE(game.isRoundOver());

    game.reset();

    EXPECT_TRUE(game.getPlayer().getHand().empty());
    EXPECT_TRUE(game.getBanker().getHand().empty());
    EXPECT_TRUE(game.isRoundOver());

    game.startRound(RoundConfig{});

    EXPECT_FALSE(game.isRoundOver());

    EXPECT_EQ(game.getPlayer().getHand().size(), 2u);
    EXPECT_EQ(game.getBanker().getHand().size(), 2u);
}
