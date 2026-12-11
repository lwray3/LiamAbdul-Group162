#ifndef GAMEMANAGER_H
#define GAMEMANAGER_H
#include "BankAccount.h"
#include "RoundSettlement.h"
#include <memory>
#include "IGame.h"
#include "IDataStorage.h"
#include "RoundResult.h"
#include "GameSnapshot.h"
#include "RulesTutorial.h"

class GameManager
{
private:
    std::unique_ptr<IGame> currentGame;
    IDataStorage& storage;
    int playerId = 1;
    bool resultRecorded = false;
    BankAccount* bank = nullptr;
    Money activeWager = 0;
    bool roundSettled = false;
    bool roundActive = false;

public:
    explicit GameManager(IDataStorage& storage);
    void setGame(std::unique_ptr<IGame> game);
    bool startBettingRound(Money amount);
    HandSnapshot getHand(const std::string& handId) const;
    bool settleRound();
    RulesTutorial explain_rules() const;
    IGame* getGame() const;
    void addBankObserver(IBankObserver* observer);
    void removeBankObserver(IBankObserver* observer);
    void startRound(const RoundConfig& config = RoundConfig{});
    std::string getHouseAdvantageExplanation() const;
    bool restartRound(Money amount);
    bool isRoundOver() const;
    bool recordRoundResult();
    void clearGame();
    bool performAction(const GameAction& action);
    GameSnapshot getSnapshot() const;
    void setBankAccount(BankAccount& account);
    Money getBalance() const;
    std::vector<ActionInfo> getAvailableActions() const;
    bool isActionAvailable(
        const std::string& actionId
        ) const;

    bool isActionAvailable(
        const std::string& actionId,
        Money amount
        ) const;
};
#endif