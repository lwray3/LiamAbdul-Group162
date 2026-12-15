cmake_minimum_required(VERSION 3.16)

project(CasinoGame_3307 VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)
qt_standard_project_setup()
qt_add_executable(CasinoGame_3307
    main.cpp
    core/Blackjack.cpp
    core/Blackjack.h
    core/Baccarat.cpp
    core/Baccarat.h
    core/Card.cpp
    core/Card.h
    core/CardFactory.cpp
    core/CardFactory.h
    core/Deck.cpp
    core/Deck.h
    core/Player.cpp
    core/Player.h
    core/IGame.h
    core/GameManager.h
    core/Poker.cpp
    core/Poker.h
    core/pokerEvaluator.cpp
    core/pokerEvaluator.h
    core/GameFactory.cpp
    core/GameFactory.h
    core/CardWidget.cpp
    core/CardWidget.h
    ui/mainwindow.cpp
    ui/mainwindow.h
    ui/mainwindow.ui
    ui/blackjackwindow.cpp
    ui/blackjackwindow.h
    ui/blackjackwindow.ui
    ui/pokerwindow.cpp
    ui/pokerwindow.h
    ui/pokerwindow.ui
    ui/baccaratwindow.cpp
    ui/baccaratwindow.h
    ui/baccaratwindow.ui
    ui/IGameAnimation.h
    ui/QtCardAnimation.cpp
    ui/QtCardAnimation.h
    ui/GameWindow.cpp
    ui/GameWindow.h
    README.md
    core/PokerStatistics.h
    core/TutorialBuilder.h
    core/TutorialBuilder.cpp
    core/PlayerStats.h
    core/RoundResult.h
    core/IDataStorage.h
    core/SQLiteStorage.h
    core/SQLiteStorage.cpp
    core/GameManager.cpp
    ui/StatisticsWindow.ui
    ui/StatisticsWindow.h
    ui/StatisticsWindow.cpp
    core/RulesTutorial.h
    core/RulesTutorial.cpp
    core/PokerStatistics.cpp
    core/IGameCreator.h
    core/BlackjackCreator.h
    core/PokerCreator.h
    core/GameRegistration.h
    core/GameRegistration.cpp
    core/BaccaratCreator.h
    core/GameAction.h
    core/ActionInfo.h
    core/GameSnapshot.h
    core/BankAccount.h
    core/BankAccount.cpp
    core/RoundSettlement.h
    core/RoundConfig.h
    core/IBankObserver.h
    core/BetDialog.h


)

# Allow source files to include headers from both folders
target_include_directories(CasinoGame_3307 PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/core
    ${CMAKE_CURRENT_SOURCE_DIR}/ui
)

# Allow Qt AUTOUIC to locate .ui files
set_target_properties(CasinoGame_3307 PROPERTIES
    AUTOUIC_SEARCH_PATHS "${CMAKE_CURRENT_SOURCE_DIR}/ui"
)

target_link_libraries(CasinoGame_3307 PRIVATE
    Qt6::Widgets
    Qt6::Sql
)

set_target_properties(CasinoGame_3307 PROPERTIES
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING
        ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)

install(TARGETS CasinoGame_3307
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

include(FetchContent)


FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)


set(CMAKE_AUTOUIC OFF)
set(CMAKE_AUTORCC OFF)
FetchContent_MakeAvailable(googletest)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

foreach(target gtest gtest_main gmock gmock_main)
    if(TARGET ${target})
        set_target_properties(${target} PROPERTIES
            AUTOMOC OFF
            AUTOUIC OFF
            AUTORCC OFF
        )
    endif()
endforeach()
enable_testing()

# Separate executable for unit tests
add_executable(MirageTests
    tests/deck_test.cpp
    tests/poker_test.cpp
    tests/blackjack_test.cpp
    tests/baccarat_test.cpp
    core/TutorialBuilder.cpp
    core/RulesTutorial.cpp
    core/Blackjack.cpp
    core/Baccarat.cpp
    core/Poker.cpp
    core/pokerEvaluator.cpp
    core/Card.cpp
    core/CardFactory.cpp
    core/Deck.cpp
    core/Player.cpp
    core/GameFactory.cpp
    core/PokerStatistics.cpp
    tests/gamemanager_mock_test.cpp
    core/GameManager.cpp
    tests/statisticswindow_mock_test.cpp
    ui/statisticswindow.cpp
    ui/statisticswindow.h
    ui/statisticswindow.ui
    core/BankAccount.cpp
)

target_include_directories(MirageTests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/core
)

target_link_libraries(MirageTests PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::Sql
    GTest::gmock_main
)

include(GoogleTest)

gtest_discover_tests(MirageTests)
