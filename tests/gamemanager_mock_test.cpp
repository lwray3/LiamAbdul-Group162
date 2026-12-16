
#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "core/GameManager.h"
#include "core/IDataStorage.h"
#include "core/Poker.h"

#include <memory>
#include <string>

using ::testing::_;
using ::testing::Return;



class MockDataStorage : public IDataStorage
{
public:
    MOCK_METHOD(bool, initialize, (), (override));

    MOCK_METHOD(bool, initializeBank,
                (int playerId), (override));

    MOCK_METHOD(std::int64_t, getBalance,
                (int playerId), (const, override));

    MOCK_METHOD(bool, changeBalance,
                (int playerId, std::int64_t amount),
                (override));

    MOCK_METHOD(bool, recordResult,
                (int playerId,
                 const std::string& gameType,
                 RoundResult result),
                (override));

    MOCK_METHOD(PlayerStats, getStatistics,
                (int playerId,
                 const std::string& gameType),
                (const, override));
};


TEST(GameManagerMockTest, NoGameDoesNotWrite)
{
    MockDataStorage storage;
    GameManager manager(storage);

    EXPECT_CALL(
        storage,
        recordResult(_, _, _)
    ).Times(0);

    EXPECT_FALSE(manager.recordRoundResult());
}


TEST(GameManagerMockTest, ActiveRoundDoesNotWrite)
{
    MockDataStorage storage;
    GameManager manager(storage);

    manager.setGame(std::make_unique<Poker>());

    ASSERT_NE(manager.getGame(), nullptr);
    ASSERT_FALSE(manager.isRoundOver());

    EXPECT_CALL(
        storage,
        recordResult(_, _, _)
    ).Times(0);

    EXPECT_FALSE(manager.recordRoundResult());
}


TEST(GameManagerMockTest, CompletedRoundSavedExactlyOnce)
{
    MockDataStorage storage;
    GameManager manager(storage);

    manager.setGame(std::make_unique<Poker>());

    auto* poker =
        dynamic_cast<Poker*>(manager.getGame());

    ASSERT_NE(poker, nullptr);

    poker->fold();

    ASSERT_TRUE(manager.isRoundOver());

    EXPECT_CALL(
        storage,
        recordResult(
            1,
            std::string("Poker"),
            RoundResult::Loss
        )
    )
        .Times(1)
        .WillOnce(Return(true));

    EXPECT_TRUE(manager.recordRoundResult());

    EXPECT_TRUE(manager.recordRoundResult());
}


TEST(GameManagerMockTest, FailedSaveCanBeRetried)
{
    MockDataStorage storage;
    GameManager manager(storage);

    manager.setGame(std::make_unique<Poker>());

    auto* poker =
        dynamic_cast<Poker*>(manager.getGame());

    ASSERT_NE(poker, nullptr);

    poker->fold();


    EXPECT_CALL(
        storage,
        recordResult(
            1,
            std::string("Poker"),
            RoundResult::Loss
        )
    )
        .Times(2)
        .WillOnce(Return(false))
        .WillOnce(Return(true));

    EXPECT_FALSE(manager.recordRoundResult());

    EXPECT_TRUE(manager.recordRoundResult());

    EXPECT_TRUE(manager.recordRoundResult());
}



TEST(GameManagerMockTest, RestartAllowsAnotherResult)
{
    MockDataStorage storage;

    EXPECT_CALL(storage, initializeBank(1))
        .WillOnce(Return(true));

    BankAccount bank(storage, 1);

    GameManager manager(storage);
    manager.setBankAccount(bank);

    manager.setGame(std::make_unique<Poker>());

    auto* poker =
        dynamic_cast<Poker*>(manager.getGame());

    ASSERT_NE(poker, nullptr);

    EXPECT_CALL(
        storage,
        recordResult(
            1,
            std::string("Poker"),
            RoundResult::Loss
            )
        )
        .Times(2)
        .WillRepeatedly(Return(true));

    poker->fold();
    ASSERT_TRUE(manager.isRoundOver());
    EXPECT_TRUE(manager.recordRoundResult());

    ASSERT_TRUE(manager.restartRound(0));

    ASSERT_FALSE(manager.isRoundOver());

    poker->fold();
    ASSERT_TRUE(manager.isRoundOver());
    EXPECT_TRUE(manager.recordRoundResult());
}


class MockGame : public IGame
{
public:
    MOCK_METHOD(void, startRound,
                (const RoundConfig&), (override));

    MOCK_METHOD(RulesTutorial, explain_rules,
                (), (const, override));

    MOCK_METHOD(void, reset,
                (), (override));

    MOCK_METHOD(bool, isRoundOver,
                (), (const, override));

    MOCK_METHOD(std::string, getHouseAdvantageExplanation,
                (), (const, override));

    MOCK_METHOD(RoundResult, getRoundResult,
                (), (const, override));

    MOCK_METHOD(std::string, getGameName,
                (), (const, override));

    MOCK_METHOD(bool, performAction,
                (const GameAction&), (override));

    MOCK_METHOD(std::vector<ActionInfo>, getAvailableActions,
                (), (const, override));

    MOCK_METHOD(RoundSettlement, getSettlement,
                (), (const, override));

    MOCK_METHOD(GameSnapshot, getSnapshot,
                (), (const, override));
};

TEST(GameManagerMockTest, MockUnfinishedGameDoesNotSave)
{
    ::testing::StrictMock<MockDataStorage> storage;
    GameManager manager(storage);

    auto game =
        std::make_unique<::testing::StrictMock<MockGame>>();

    auto* mockGame = game.get();

    manager.setGame(std::move(game));

    EXPECT_CALL(*mockGame, isRoundOver())
        .Times(1)
        .WillOnce(::testing::Return(false));

    EXPECT_CALL(storage, recordResult(_, _, _))
        .Times(0);

    EXPECT_FALSE(manager.recordRoundResult());
}


TEST(GameManagerMockTest, MockGameResultSavedInCorrectOrder)
{
    ::testing::StrictMock<MockDataStorage> storage;
    GameManager manager(storage);

    auto game =
        std::make_unique<::testing::StrictMock<MockGame>>();

    auto* mockGame = game.get();

    manager.setGame(std::move(game));

    {
        ::testing::InSequence sequence;

        EXPECT_CALL(*mockGame, isRoundOver())
            .WillOnce(::testing::Return(true));

        EXPECT_CALL(*mockGame, getRoundResult())
            .WillOnce(::testing::Return(RoundResult::Win));

        EXPECT_CALL(*mockGame, getGameName())
            .WillOnce(::testing::Return(std::string("Poker")));

        EXPECT_CALL(
            storage,
            recordResult(1, "Poker", RoundResult::Win)
        )
            .WillOnce(::testing::Return(true));
    }

    EXPECT_TRUE(manager.recordRoundResult());
}


TEST(GameManagerMockTest, NoResultDoesNotWrite)
{
    ::testing::StrictMock<MockDataStorage> storage;
    GameManager manager(storage);

    auto game =
        std::make_unique<::testing::StrictMock<MockGame>>();

    auto* mockGame = game.get();

    manager.setGame(std::move(game));

    EXPECT_CALL(*mockGame, isRoundOver())
        .WillOnce(::testing::Return(true));

    EXPECT_CALL(*mockGame, getRoundResult())
        .WillOnce(::testing::Return(RoundResult::None));

    EXPECT_CALL(storage, recordResult(_, _, _))
        .Times(0);

    EXPECT_FALSE(manager.recordRoundResult());
}
