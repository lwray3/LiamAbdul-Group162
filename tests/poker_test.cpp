#include <gtest/gtest.h>

#include "core/Poker.h"
#include "core/GameFactory.h"
#include "core/pokerEvaluator.h"

#include <initializer_list>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>
#include "core/PokerCreator.h"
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

static std::unique_ptr<IGame> createPokerForTest()
{
    GameFactory factory;
    factory.registerCreator(
        "Poker", std::make_unique<PokerCreator>()
        );

    return factory.createGame("Poker");
}

TEST(PokerTest, FactoryCreatesPokerGame)
{
    auto game = createPokerForTest();
    ASSERT_NE(game, nullptr);
    EXPECT_NE(dynamic_cast<Poker*>(game.get()), nullptr);
}

TEST(PokerTest, FactoryCreatesIndependentPokerInstances)
{
    auto gameA = createPokerForTest();
    auto gameB = createPokerForTest();

    ASSERT_NE(gameA, nullptr);
    ASSERT_NE(gameB, nullptr);
    EXPECT_NE(gameA.get(), gameB.get());
}

TEST(PokerTest, NewRoundDealsCorrectCards)
{
    Poker game;
    game.startRound(RoundConfig{});

    EXPECT_EQ(game.getPhase(), PokerPhase::PreFlop);
    EXPECT_FALSE(game.isRoundOver());
    EXPECT_EQ(game.getPlayer().getHand().size(), 2u);
    EXPECT_EQ(game.getDealer().getHand().size(), 2u);
    EXPECT_TRUE(game.getCommunityCards().empty());
    EXPECT_EQ(game.getPot(), 0);

    game.check();
    ASSERT_EQ(game.getPhase(), PokerPhase::Flop);
    EXPECT_EQ(game.getCommunityCards().size(), 3u);
}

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
static Money minimumPokerBet(const Poker& game)
{
    for (const auto& action : game.getAvailableActions()) {
        if (action.id == "bet") {
            return action.minimumAmount;
        }
    }

    return 0;
}

TEST(PokerTest, PlayerCanFold)
{
    Poker game;

    const auto playerInitial = game.getPlayerChips();
    const auto dealerInitial = game.getDealerChips();
    const auto betAmount = minimumPokerBet(game);

    ASSERT_GT(betAmount, 0);
    ASSERT_TRUE(game.canBet(betAmount));

    game.bet(betAmount);

    EXPECT_EQ(game.getPot(), betAmount * 2);

    ASSERT_TRUE(game.canFold());

    game.fold();

    EXPECT_TRUE(game.isRoundOver());
    EXPECT_EQ(game.getRoundResult(), RoundResult::Loss);
    EXPECT_EQ(game.getPot(), 0);

    EXPECT_EQ(game.getPlayerChips(),
              playerInitial - betAmount);

    EXPECT_EQ(game.getDealerChips(),
              dealerInitial + betAmount);

    EXPECT_FALSE(game.canBet(betAmount));
}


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

    EXPECT_FALSE(game.canRaise(20));
    EXPECT_THROW(game.raise(20), std::logic_error);
}


TEST(PokerTest, ResetAllowsNewRound)
{
    Poker game;

    const auto playerInitial = game.getPlayerChips();
    const auto dealerInitial = game.getDealerChips();
    const auto betAmount = minimumPokerBet(game);

    ASSERT_GT(betAmount, 0);
    ASSERT_TRUE(game.canBet(betAmount));

    game.bet(betAmount);
    game.fold();

    ASSERT_TRUE(game.isRoundOver());

    game.reset();

    EXPECT_FALSE(game.isRoundOver());
    EXPECT_EQ(game.getPhase(), PokerPhase::PreFlop);
    EXPECT_EQ(game.getRoundResult(), RoundResult::None);

    EXPECT_EQ(game.getPlayer().getHand().size(), 2u);
    EXPECT_EQ(game.getDealer().getHand().size(), 2u);
    EXPECT_TRUE(game.getCommunityCards().empty());

    EXPECT_EQ(game.getPot(), 0);
    EXPECT_EQ(game.getCurrentBet(), 0);

    EXPECT_EQ(game.getPlayerChips(), playerInitial);
    EXPECT_EQ(game.getDealerChips(), dealerInitial);

    EXPECT_TRUE(game.canBet(betAmount));
}



TEST(PokerTest, CannotBetMoreChipsThanAvailable)
{
    Poker game;
    ASSERT_GT(minimumPokerBet(game), 0);
    ASSERT_TRUE(game.canBet(minimumPokerBet(game)));
    const auto initialBalance = game.getPlayerChips();
    const auto invalidBet = initialBalance + 1;

    EXPECT_FALSE(game.canBet(invalidBet));

    EXPECT_THROW(
        game.bet(invalidBet),
        std::logic_error
        );

    EXPECT_EQ(game.getPlayerChips(), initialBalance);
    EXPECT_EQ(game.getPot(), 0);
}

