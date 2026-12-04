#ifndef BANKACCOUNT_H
#define BANKACCOUNT_H

#include "IDataStorage.h"
#include "GameAction.h"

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

private:
    IDataStorage& storage;
    int playerId;
};

#endif