
#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "core/GameManager.h"
#include "core/IDataStorage.h"
#include "core/Poker.h"

#include <memory>
#include <string>

using ::testing::_;
using ::testing::Return;

// ========================================
// Mock implementation of IDataStorage
// ========================================

class MockDataStorage : public IDataStorage
{
public:
    MOCK_METHOD(
        bool,
        initialize,
        (),
        (override)
    );

    MOCK_METHOD(
        bool,
        recordResult,
        (int playerId,
         const std::string& gameType,
         RoundResult result),
        (override)
    );

    MOCK_METHOD(
        PlayerStats,
        getStatistics,
        (int playerId,
         const std::string& gameType),
        (const, override)
    );
};

// ========================================
// TEST 1: No active game = no save
// ========================================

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

// ========================================
// TEST 2: Active round must not be saved
// ========================================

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

// ========================================
// TEST 3: Completed round saved once
// ========================================

TEST(GameManagerMockTest, CompletedRoundSavedExactlyOnce)
{
    MockDataStorage storage;
    GameManager manager(storage);

    manager.setGame(std::make_unique<Poker>());

    auto* poker =
        dynamic_cast<Poker*>(manager.getGame());

    ASSERT_NE(poker, nullptr);

    // Folding ends the round with a loss.
    poker->fold();

    ASSERT_TRUE(manager.isRoundOver());

    // Verify exact arguments AND call count.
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

    // Must not save the same result again.
    EXPECT_TRUE(manager.recordRoundResult());
}

// ========================================
// TEST 4: Failed save can be retried
// ========================================

TEST(GameManagerMockTest, FailedSaveCanBeRetried)
{
    MockDataStorage storage;
    GameManager manager(storage);

    manager.setGame(std::make_unique<Poker>());

    auto* poker =
        dynamic_cast<Poker*>(manager.getGame());

    ASSERT_NE(poker, nullptr);

    poker->fold();

    // First storage call fails.
    // Second storage call succeeds.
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

    // The successful result is now recorded.
    // No third database call should occur.
    EXPECT_TRUE(manager.recordRoundResult());
}

// ========================================
// TEST 5: Restart allows another save
// ========================================

TEST(GameManagerMockTest, RestartAllowsAnotherResult)
{
    MockDataStorage storage;
    GameManager manager(storage);

    manager.setGame(std::make_unique<Poker>());

    auto* poker =
        dynamic_cast<Poker*>(manager.getGame());

    ASSERT_NE(poker, nullptr);

    // We expect two successful saves:
    // one for each completed round.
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

    // First round.
    poker->fold();
    ASSERT_TRUE(manager.isRoundOver());
    EXPECT_TRUE(manager.recordRoundResult());

    // Restart the game.
    manager.restartRound();

    ASSERT_FALSE(manager.isRoundOver());

    // Second round.
    poker->fold();
    ASSERT_TRUE(manager.isRoundOver());
    EXPECT_TRUE(manager.recordRoundResult());
}

class MockGame : public IGame
{
public:
    MOCK_METHOD(void, startRound, (), (override));

    MOCK_METHOD(
        RulesTutorial,
        explain_rules,
        (),
        (const, override)
    );

    MOCK_METHOD(void, reset, (), (override));

    MOCK_METHOD(
        bool,
        isRoundOver,
        (),
        (const, override)
    );

    MOCK_METHOD(
        RoundResult,
        getRoundResult,
        (),
        (const, override)
    );

    MOCK_METHOD(
        std::string,
        getGameName,
        (),
        (const, override)
    );
};

// ========================================
// TEST 6: Unfinished game cannot be saved
// ========================================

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

// ========================================
// TEST 7: Verify interaction order
// ========================================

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

        // 1. Check whether the round finished.
        EXPECT_CALL(*mockGame, isRoundOver())
            .WillOnce(::testing::Return(true));

        // 2. Read the result.
        EXPECT_CALL(*mockGame, getRoundResult())
            .WillOnce(::testing::Return(RoundResult::Win));

        // 3. Retrieve the game name.
        EXPECT_CALL(*mockGame, getGameName())
            .WillOnce(::testing::Return(std::string("Poker")));

        // 4. Save the exact result to storage.
        EXPECT_CALL(
            storage,
            recordResult(1, "Poker", RoundResult::Win)
        )
            .WillOnce(::testing::Return(true));
    }

    EXPECT_TRUE(manager.recordRoundResult());
}

// ========================================
// TEST 8: Finished game with no result
// must not write to storage
// ========================================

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
