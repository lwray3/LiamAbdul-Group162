#include <gtest/gtest.h>

#include "core/Poker.h"
#include "core/GameFactory.h"
#include "core/pokerEvaluator.h"

#include <initializer_list>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

// Create deterministic hands without using the shuffled game deck.
static std::vector<CardPtr> makePokerHand(
    std::initializer_list<std::pair<Rank, Suit>> cards)
{
    std::vector<CardPtr> hand;
    hand.reserve(cards.size());

    for (const auto& [rank, suit] : cards) {
        hand.push_back(std::make_shared<Card>(rank, suit));
    }
    return hand;
}

// 1. Factory should create a real Poker instance.
TEST(PokerTest, FactoryCreatesPokerGame)
{
    auto game = GameFactory::createPoker();
    ASSERT_NE(game, nullptr);
    EXPECT_NE(dynamic_cast<Poker*>(game.get()), nullptr);
}

// 2. Two factory calls must not return the same game object.
TEST(PokerTest, FactoryCreatesIndependentPokerInstances)
{
    auto gameA = GameFactory::createPoker();
    auto gameB = GameFactory::createPoker();

    ASSERT_NE(gameA, nullptr);
    ASSERT_NE(gameB, nullptr);
    EXPECT_NE(gameA.get(), gameB.get());
}

// 3. Starting a fresh round deals two hole cards per side,
//    with no community cards revealed yet.
TEST(PokerTest, NewRoundDealsCorrectCards)
{
    Poker game;
    game.startRound();

    EXPECT_EQ(game.getPhase(), PokerPhase::PreFlop);
    EXPECT_FALSE(game.isRoundOver());
    EXPECT_EQ(game.getPlayer().getHand().size(), 2u);
    EXPECT_EQ(game.getDealer().getHand().size(), 2u);
    EXPECT_TRUE(game.getCommunityCards().empty());
    EXPECT_EQ(game.getPot(), 0);

    // Check progresses to the flop, which reveals three shared cards.
    game.check();
    ASSERT_EQ(game.getPhase(), PokerPhase::Flop);
    EXPECT_EQ(game.getCommunityCards().size(), 3u);
}

// 4. The evaluator must distinguish all nine standard categories.
TEST(PokerTest, RecognizesPokerHandRankings)
{
    struct Example {
        std::vector<CardPtr> cards;
        PokerHandCategory expected;
    };

    const std::vector<Example> examples = {
        {makePokerHand({
             {Rank::ace, Suit::spades}, {Rank::jack, Suit::hearts},
             {Rank::nine, Suit::diamonds}, {Rank::six, Suit::clubs},
             {Rank::three, Suit::hearts}}), PokerHandCategory::HighCard},

        {makePokerHand({
             {Rank::eight, Suit::spades}, {Rank::eight, Suit::hearts},
             {Rank::king, Suit::clubs}, {Rank::seven, Suit::diamonds},
             {Rank::two, Suit::clubs}}), PokerHandCategory::OnePair},

        {makePokerHand({
             {Rank::king, Suit::spades}, {Rank::king, Suit::diamonds},
             {Rank::four, Suit::clubs}, {Rank::four, Suit::hearts},
             {Rank::nine, Suit::spades}}), PokerHandCategory::TwoPair},

        {makePokerHand({
             {Rank::seven, Suit::hearts}, {Rank::seven, Suit::spades},
             {Rank::seven, Suit::diamonds}, {Rank::jack, Suit::clubs},
             {Rank::two, Suit::spades}}), PokerHandCategory::ThreeOfAKind},

        {makePokerHand({
             {Rank::five, Suit::hearts}, {Rank::six, Suit::clubs},
             {Rank::seven, Suit::diamonds}, {Rank::eight, Suit::spades},
                        {Rank::nine, Suit::hearts}}), PokerHandCategory::Straight},

        {makePokerHand({
                        {Rank::ace, Suit::hearts}, {Rank::jack, Suit::hearts},
                        {Rank::eight, Suit::hearts}, {Rank::five, Suit::hearts},
                        {Rank::two, Suit::hearts}}), PokerHandCategory::Flush},

        {makePokerHand({
                        {Rank::ten, Suit::spades}, {Rank::ten, Suit::hearts},
                        {Rank::ten, Suit::diamonds}, {Rank::three, Suit::clubs},
                        {Rank::three, Suit::diamonds}}), PokerHandCategory::FullHouse},

        {makePokerHand({
                        {Rank::queen, Suit::spades}, {Rank::queen, Suit::hearts},
                        {Rank::queen, Suit::diamonds}, {Rank::queen, Suit::clubs},
                        {Rank::two, Suit::hearts}}), PokerHandCategory::FourOfAKind},

        {makePokerHand({
                        {Rank::five, Suit::spades}, {Rank::six, Suit::spades},
                        {Rank::seven, Suit::spades}, {Rank::eight, Suit::spades},
                        {Rank::nine, Suit::spades}}), PokerHandCategory::StraightFlush}
    };

    for (size_t i = 0; i < examples.size(); ++i) {
        SCOPED_TRACE(i);
        EXPECT_EQ(PokerHandEvaluator::evaluate(examples[i].cards).category,
                  examples[i].expected);
    }
}

// 5. Stronger categories win, and the best five of seven are used.
TEST(PokerTest, HigherRankedHandWins)
{
    const auto flush = PokerHandEvaluator::evaluate(makePokerHand({
        {Rank::ace, Suit::hearts}, {Rank::jack, Suit::hearts},
        {Rank::eight, Suit::hearts}, {Rank::five, Suit::hearts},
        {Rank::two, Suit::hearts}
    }));

    const auto fullHouse = PokerHandEvaluator::evaluate(makePokerHand({
        {Rank::ten, Suit::spades}, {Rank::ten, Suit::hearts},
        {Rank::ten, Suit::diamonds}, {Rank::three, Suit::clubs},
        {Rank::three, Suit::diamonds}
    }));

    EXPECT_TRUE(flush < fullHouse);
    EXPECT_FALSE(fullHouse < flush);
    const auto bestOfSeven = PokerHandEvaluator::evaluate(makePokerHand({
        {Rank::nine, Suit::hearts}, {Rank::ten, Suit::hearts},
        {Rank::jack, Suit::hearts}, {Rank::queen, Suit::hearts},
        {Rank::king, Suit::hearts}, {Rank::two, Suit::clubs},
        {Rank::four, Suit::diamonds}
    }));
    EXPECT_EQ(bestOfSeven.category, PokerHandCategory::StraightFlush);
}

// 6. Suits do not break ties when rank and kickers are the same.
//    This tests evaluator equality, not a randomly dealt showdown.
TEST(PokerTest, EqualHandsProduceTie)
{
    const auto a = PokerHandEvaluator::evaluate(makePokerHand({
        {Rank::king, Suit::spades}, {Rank::king, Suit::diamonds},
        {Rank::ace, Suit::clubs}, {Rank::nine, Suit::diamonds},
        {Rank::two, Suit::hearts}
    }));
    const auto b = PokerHandEvaluator::evaluate(makePokerHand({
        {Rank::king, Suit::clubs}, {Rank::king, Suit::hearts},
        {Rank::ace, Suit::diamonds}, {Rank::nine, Suit::clubs},
        {Rank::two, Suit::spades}
    }));

    EXPECT_TRUE(a == b);
    EXPECT_FALSE(a < b);
    EXPECT_FALSE(b < a);
}

// 7. Folding ends the round, awards the pot, and records a loss.
TEST(PokerTest, PlayerCanFold)
{
    Poker game;
    ASSERT_TRUE(game.canBet(20));
    game.bet(20);
    ASSERT_EQ(game.getPot(), 40);
    ASSERT_TRUE(game.canFold());
    game.fold();

    EXPECT_TRUE(game.isRoundOver());
    EXPECT_EQ(game.getPhase(), PokerPhase::Finished);
    EXPECT_EQ(game.getResult(), PokerResult::DealerWins);
    EXPECT_EQ(game.getRoundResult(), RoundResult::Loss);
    EXPECT_EQ(game.getPot(), 0);
    EXPECT_EQ(game.getPlayerChips(), 980);
    EXPECT_EQ(game.getDealerChips(), 1020);
}

// 8. An action after a finished round must be rejected.
//    NOTE: The current Poker.cpp likely FAILS the raise assertions:
//    canRaise() checks 'roundOver', but fold() only sets phase=Finished.
TEST(PokerTest, CannotActAfterRoundEnds)
{
    Poker game;
    game.fold();
    ASSERT_TRUE(game.isRoundOver());

    EXPECT_FALSE(game.canCheck());
    EXPECT_THROW(game.check(), std::logic_error);

    EXPECT_FALSE(game.canBet(20));
    EXPECT_THROW(game.bet(20), std::logic_error);

    EXPECT_FALSE(game.canFold());
    EXPECT_THROW(game.fold(), std::logic_error);

    // These assertions expose an actual lifecycle bug if they fail.
    EXPECT_FALSE(game.canRaise(20));
    EXPECT_THROW(game.raise(20), std::logic_error);
}

// 9. Reset starts a fresh round after folding.
TEST(PokerTest, ResetAllowsNewRound)
{
    Poker game;
    game.bet(20);
    game.fold();
    ASSERT_TRUE(game.isRoundOver());

    game.reset();

    EXPECT_FALSE(game.isRoundOver());
    EXPECT_EQ(game.getPhase(), PokerPhase::PreFlop);
    EXPECT_EQ(game.getResult(), PokerResult::None);
    EXPECT_EQ(game.getRoundResult(), RoundResult::None);
    EXPECT_EQ(game.getPlayer().getHand().size(), 2u);
    EXPECT_EQ(game.getDealer().getHand().size(), 2u);
    EXPECT_TRUE(game.getCommunityCards().empty());
    EXPECT_EQ(game.getPot(), 0);
    EXPECT_EQ(game.getCurrentBet(), 0);
}
