
#include <gtest/gtest.h>

#include "core/Baccarat.h"
#include "core/GameFactory.h"

TEST(BaccaratTest, CompletedRoundHasTwoOrThreeCardsPerHand)
{
    // Create a Baccarat game.
    auto game = GameFactory::createBaccarat();

    // Start and complete a round.
    game->startRound();
    game->playRound();

    // Count the cards in each hand.
    const auto playerCards =
        game->getPlayer().getHand().size();

    const auto bankerCards =
        game->getBanker().getHand().size();

    // Each side must finish with 2 or 3 cards.
    EXPECT_GE(playerCards, 2u);
    EXPECT_LE(playerCards, 3u);

    EXPECT_GE(bankerCards, 2u);
    EXPECT_LE(bankerCards, 3u);
}

#include <memory>
#include <vector>

// Each test case contains cards and the expected score.
struct BaccaratScoreCase {
    std::vector<Rank> ranks;
    int expectedScore;
};

// Parameterized test fixture.
class BaccaratScoreTest
    : public ::testing::TestWithParam<BaccaratScoreCase> {
};

TEST_P(BaccaratScoreTest, CalculatesCorrectScore)
{
    Baccarat game;

    std::vector<CardPtr> hand;

    const auto& testCase = GetParam();

    // Construct the cards specified by this test case.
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

// Run the same test using six different hands.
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

    // A newly started round is active.
    EXPECT_FALSE(game.isRoundOver());

    // Complete the round.
    game.playRound();
    ASSERT_TRUE(game.isRoundOver());

    // Remember the completed round's state.
    const auto playerCards = game.getPlayer().getHand().size();
    const auto bankerCards = game.getBanker().getHand().size();

    const int playerScore = game.getPlayerScore();
    const int bankerScore = game.getBankerScore();

    // Attempt to play the completed round again.
    game.playRound();

    // It must remain completed.
    EXPECT_TRUE(game.isRoundOver());

    // No additional cards or score changes are allowed.
    EXPECT_EQ(game.getPlayer().getHand().size(), playerCards);
    EXPECT_EQ(game.getBanker().getHand().size(), bankerCards);

    EXPECT_EQ(game.getPlayerScore(), playerScore);
    EXPECT_EQ(game.getBankerScore(), bankerScore);
}

TEST(BaccaratTest, ResetClearsHandsAndAllowsNewRound)
{
    Baccarat game;

    // Complete the current round.
    game.playRound();
    ASSERT_TRUE(game.isRoundOver());

    // Reset the game.
    game.reset();

    // Reset should clear both hands.
    EXPECT_TRUE(game.getPlayer().getHand().empty());
    EXPECT_TRUE(game.getBanker().getHand().empty());

    // The previous round must remain over.
    EXPECT_TRUE(game.isRoundOver());

    // Start another round.
    game.startRound();

    // A new round should now be active.
    EXPECT_FALSE(game.isRoundOver());

    // Each participant should receive two new cards.
    EXPECT_EQ(game.getPlayer().getHand().size(), 2u);
    EXPECT_EQ(game.getBanker().getHand().size(), 2u);
}
