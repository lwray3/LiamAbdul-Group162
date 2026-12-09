#include "GameManager.h"
#include <utility>
#include <string>
#include <iostream>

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
    if (!bank) {
        throw std::logic_error(
            "Bank account has not been initialized"
            );
    }

    return bank->getBalance();
}

bool GameManager::startBettingRound(Money amount)
{
    if (!currentGame || !bank || amount < 0) {
        return false;
    }

    // Prevent overwriting an unresolved round
    if (roundActive || activeWager != 0) {
        return false;
    }

    // Only withdraw if there is an initial wager
    if (amount > 0 && !bank->withdraw(amount)) {
        return false;
    }

    activeWager = amount;

    roundActive = true;
    roundSettled = false;
    resultRecorded = false;

    RoundConfig config;

    config.initialBet = amount;

    try {

        currentGame->startRound(config);
    }
    catch (...) {

        if (amount == 0 || bank->deposit(amount)) {

            activeWager = 0;
            roundActive = false;
        }

        throw;
    }

    if (currentGame->isRoundOver()) {
        return settleRound();
    }

    return true;
}

bool GameManager::settleRound()
{
    if (!currentGame ||
        !bank ||
        !currentGame->isRoundOver()) {

        return false;
    }

    if (roundSettled) {
        return recordRoundResult();
    }

    if (!roundActive) {
        return false;
    }

    RoundSettlement settlement =
        currentGame->getSettlement();

    if (settlement.result == RoundResult::None ||
        settlement.totalWagered != activeWager ||
        settlement.payout < 0) {

        return false;
    }

    if (settlement.payout > 0) {

        if (!bank->deposit(settlement.payout)) {
            return false;
        }
    }

    roundSettled = true;
    roundActive = false;
    activeWager = 0;

    return recordRoundResult();
}

bool GameManager::performAction(
    const GameAction& action)
{
    if (!currentGame ||
        !roundActive ||
        currentGame->isRoundOver()) {

        return false;
    }

    Money actionCost =
        currentGame->getActionCost(action);

    if (actionCost < 0) {
        return false;
    }

    // Withdraw additional wager
    if (actionCost > 0) {

        if (!bank || !bank->withdraw(actionCost)) {
            return false;
        }

        activeWager += actionCost;
    }

    // Execute the gameplay action
    if (!currentGame->performAction(action)) {

        // Refund a rejected action
        if (actionCost > 0) {

            if (!bank->deposit(actionCost)) {
                throw std::runtime_error(
                    "Unable to refund rejected action"
                    );
            }

            activeWager -= actionCost;
        }

        return false;
    }

    // Settle completed rounds
    if (currentGame->isRoundOver()) {
        return settleRound();
    }

    return true;
}
void GameManager::addBankObserver(
    IBankObserver* observer)
{
    if (bank) {
        bank->add(observer);
    }
}

void GameManager::removeBankObserver(
    IBankObserver* observer)
{
    if (bank) {
        bank->remove(observer);
    }
}
// Set the current game
void GameManager::setGame(
    std::unique_ptr<IGame> game)
{
    if (roundActive || activeWager != 0) {
        throw std::logic_error(
            "Previous round has not been settled"
            );
    }

    currentGame = std::move(game);

    resultRecorded = false;

    roundSettled = false;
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
void GameManager::startRound(
    const RoundConfig& config)
{
    if (!currentGame) {
        throw std::logic_error("No active game");
    }

    if (roundActive || activeWager != 0) {
        throw std::logic_error(
            "Previous round has not been settled"
            );
    }

    if (config.initialBet != 0) {
        throw std::logic_error(
            "Use startBettingRound for paid rounds"
            );
    }

    currentGame->startRound(config);

    resultRecorded = false;
    roundSettled = false;
}

bool GameManager::restartRound(Money amount)
{
    if (!currentGame ||
        !currentGame->isRoundOver()) {
        return false;
    }

    return startBettingRound(amount);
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
    if (currentGame && currentGame->isRoundOver()) {

        if (!settleRound()) {

            throw std::runtime_error(
                "Unable to settle completed round"
                );
        }
    }
    else if (activeWager > 0) {
        // Unfinished round is forfeited.
        activeWager = 0;
    }

    currentGame.reset();

    activeWager = 0;
    resultRecorded = false;
    roundSettled = false;
}