
#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "ui/statisticswindow.h"
#include "core/IDataStorage.h"
#include "core/PlayerStats.h"

#include <QApplication>
#include <QComboBox>
#include <QLabel>
#include <QByteArray>
#include <QString>

#include <string>

using ::testing::Return;
using ::testing::StrictMock;

void ensureQtApplication()
{
    qputenv("QT_QPA_PLATFORM", QByteArray("offscreen"));

    static int argc = 1;
    static char programName[] = "MirageTests";
    static char* argv[] = {programName, nullptr};

    static QApplication app(argc, argv);
}

class MockStatisticsStorage : public IDataStorage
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
                (int, const std::string&, RoundResult),
                (override));

    MOCK_METHOD(PlayerStats, getStatistics,
                (int, const std::string&),
                (const, override));
};

void expectStatisticsLabel(
    StatisticsWindow& window,
    const char* objectName,
    const QString& expected)
{
    auto* label = window.findChild<QLabel*>(objectName);

    ASSERT_NE(label, nullptr) << objectName;

    EXPECT_EQ(label->text(), expected) << objectName;
}


TEST(StatisticsWindowMockTest, LoadsAllGamesOnOpening)
{
    ensureQtApplication();

    StrictMock<MockStatisticsStorage> storage;

    PlayerStats stats;
    stats.wins = 3;
    stats.losses = 1;
    stats.ties = 1;

    EXPECT_CALL(
        storage,
        getStatistics(1, std::string(""))
    )
        .Times(1)
        .WillOnce(Return(stats));

    StatisticsWindow window(storage);

    expectStatisticsLabel(
        window, "totalGamesLabel", "5");

    expectStatisticsLabel(
        window, "winsLabel", "3");

    expectStatisticsLabel(
        window, "lossesLabel", "1");

    expectStatisticsLabel(
        window, "tiesLabel", "1");

    expectStatisticsLabel(
        window, "winPercentageLabel", "60.00%");

    expectStatisticsLabel(
        window, "lossPercentageLabel", "20.00%");

    expectStatisticsLabel(
        window, "tiePercentageLabel", "20.00%");
}


TEST(StatisticsWindowMockTest, FilterQueriesSelectedGame)
{
    ensureQtApplication();

    StrictMock<MockStatisticsStorage> storage;

    PlayerStats allStats;

    PlayerStats pokerStats;
    pokerStats.wins = 2;
    pokerStats.losses = 1;

    {
        ::testing::InSequence sequence;

        EXPECT_CALL(
            storage,
            getStatistics(1, std::string(""))
        )
            .WillOnce(Return(allStats));

        EXPECT_CALL(
            storage,
            getStatistics(1, std::string("Poker"))
        )
            .WillOnce(Return(pokerStats));
    }

    StatisticsWindow window(storage);

    auto* filter =
        window.findChild<QComboBox*>("gameFilterComboBox");

    ASSERT_NE(filter, nullptr);

    filter->setCurrentText("Poker");

    expectStatisticsLabel(
        window, "totalGamesLabel", "3");

    expectStatisticsLabel(
        window, "winsLabel", "2");

    expectStatisticsLabel(
        window, "winPercentageLabel", "66.67%");
}


TEST(StatisticsWindowMockTest, ZeroGamesDisplaysZeroPercentages)
{
    ensureQtApplication();

    StrictMock<MockStatisticsStorage> storage;

    PlayerStats emptyStats;

    EXPECT_CALL(
        storage,
        getStatistics(1, std::string(""))
    )
        .Times(1)
        .WillOnce(Return(emptyStats));

    StatisticsWindow window(storage);

    expectStatisticsLabel(
        window, "totalGamesLabel", "0");

    expectStatisticsLabel(
        window, "winPercentageLabel", "0.00%");

    expectStatisticsLabel(
        window, "lossPercentageLabel", "0.00%");

    expectStatisticsLabel(
        window, "tiePercentageLabel", "0.00%");
}


TEST(StatisticsWindowMockTest, SwitchingBackRestoresAllGames)
{
    ensureQtApplication();

    StrictMock<MockStatisticsStorage> storage;

    PlayerStats initialStats;

    PlayerStats baccaratStats;
    baccaratStats.losses = 2;
    baccaratStats.ties = 1;

    PlayerStats allStats;
    allStats.wins = 3;
    allStats.losses = 1;
    allStats.ties = 1;

    {
        ::testing::InSequence sequence;

        EXPECT_CALL(
            storage,
            getStatistics(1, std::string(""))
        )
            .WillOnce(Return(initialStats));

        EXPECT_CALL(
            storage,
            getStatistics(1, std::string("Baccarat"))
        )
            .WillOnce(Return(baccaratStats));

        EXPECT_CALL(
            storage,
            getStatistics(1, std::string(""))
        )
            .WillOnce(Return(allStats));
    }

    StatisticsWindow window(storage);

    auto* filter =
        window.findChild<QComboBox*>("gameFilterComboBox");

    ASSERT_NE(filter, nullptr);

    filter->setCurrentText("Baccarat");

    expectStatisticsLabel(
        window, "totalGamesLabel", "3");

    filter->setCurrentText("All Games");

    expectStatisticsLabel(
        window, "totalGamesLabel", "5");

    expectStatisticsLabel(
        window, "winsLabel", "3");
}
