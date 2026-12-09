#ifndef BANKACCOUNT_H
#define BANKACCOUNT_H

#include "IDataStorage.h"
#include "GameAction.h"
#include "IBankObserver.h"
#include <vector>

class BankAccount
{
public:
    BankAccount(
        IDataStorage& storage,
        int playerId
        );

    Money getBalance() const;

    bool canAfford(Money amount) const;

    bool withdraw(Money amount);

    bool deposit(Money amount);

    // Observer pattern methods
    void add(IBankObserver* observer);

    void remove(IBankObserver* observer);

private:
    IDataStorage& storage;

    int playerId;

    std::vector<IBankObserver*> observers;

    void notifyObservers();
};

#endif