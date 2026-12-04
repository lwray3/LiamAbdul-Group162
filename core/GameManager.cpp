#include "GameManager.h"
#include <utility>

GameManager::GameManager(IDataStorage& storage)
    : storage(storage)
{
}

GameSnapshot GameManager::getSnapshot() const
{
    if (!currentGame) {
        throw std::logic_error("No active game");
    }

    return currentGame->getSnapshot();
}
void GameManager::setBankAccount(
    BankAccount& account)
{
    bank = &account;
}

std::vector<ActionInfo>
GameManager::getAvailableActions() const
{
    if (!currentGame) {
        return {};
    }

    return currentGame->getAvailableActions();
}
bool GameManager::isActionAvailable(
    const std::string& actionId,
    Money amount) const
{
    for (const ActionInfo& action : getAvailableActions()) {

        if (action.id == actionId &&
            action.requiresAmount) {

            return amount >= action.minimumAmount &&
                   amount <= action.maximumAmount;
        }
    }

    return false;
}

bool GameManager::isActionAvailable(
    const std::string& actionId) const
{
    for (const ActionInfo& action : getAvailableActions()) {
        if (action.id == actionId) {
            return true;
        }
    }
    return false;
}

Money GameManager::getBalance() const
{
    return bank->getBalance();
}

bool GameManager::startBettingRound(Money amount)
{
    RoundConfig config;

    config.initialBet = amount;

    currentGame->startRound(config);

    if (!currentGame || amount <= 0) {
        return false;
    }

    if (activeWager != 0) {
        return false;
    }

    if (!bank->withdraw(amount)) {
        return false;
    }

    activeWager = amount;
    roundSettled = false;
    resultRecorded = false;

    if (currentGame->isRoundOver()) {
        return settleRound();
    }

    return true;
}

bool GameManager::settleRound()
{
    if (!currentGame ||
        !currentGame->isRoundOver() ||
        activeWager == 0) {

        return false;
    }

    if (roundSettled) {
        return true;
    }

    RoundSettlement settlement =
        currentGame->getSettlement();

    if (settlement.totalWagered != activeWager ||
        settlement.payout < 0) {

        return false;
    }

    if (settlement.payout > 0) {
        if (!bank->deposit(settlement.payout)) {
            return false;
        }
    }

    roundSettled = true;
    activeWager = 0;

    return recordRoundResult();
}

bool GameManager::performAction(
    const GameAction& action)
{
    if (!currentGame ||
        currentGame->isRoundOver()) {

        return false;
    }

    if (!currentGame->performAction(action)) {
        return false;
    }

    if (currentGame->isRoundOver()) {
        return settleRound();
    }

    return true;
}
// Set the current game
void GameManager::setGame(std::unique_ptr<IGame> game)
{
    currentGame = std::move(game);
    resultRecorded = false;
}

std::string GameManager::getHouseAdvantageExplanation() const
{
    if (!currentGame) {
        return "No game is currently active.";
    }

    return currentGame->getHouseAdvantageExplanation();
}

IGame* GameManager::getGame() const
{
    return currentGame.get();
}

// Start a new round
void GameManager::startRound(const RoundConfig& config)
{
    if (currentGame) {
        currentGame->startRound(config);
        resultRecorded = false;
    }
}

void GameManager::restartRound()
{
    if (currentGame) {
        currentGame->reset();
        resultRecorded = false;
    }
}

RulesTutorial GameManager::explain_rules() const
{
    if (!currentGame) {
        throw std::logic_error("No active game");
    }

    return currentGame->explain_rules();
}

bool GameManager::isRoundOver() const
{
    if (!currentGame) {
        return false;
    }

    return currentGame->isRoundOver();
}

bool GameManager::recordRoundResult()
{
    if (!currentGame || !currentGame->isRoundOver()) {
        return false;
    }
    if (resultRecorded) {
        return true;
    }
    RoundResult result = currentGame->getRoundResult();
    if (result == RoundResult::None) {
        return false;
    }
    bool success = storage.recordResult(
        playerId,
        currentGame->getGameName(),
        result
        );
    if (success) {
        resultRecorded = true;
    }
    return success;
}
void GameManager::clearGame()
{
    currentGame.reset();
    resultRecorded = false;
}