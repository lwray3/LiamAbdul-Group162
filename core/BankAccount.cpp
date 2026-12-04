#include "BankAccount.h"
#include <stdexcept>

BankAccount::BankAccount(
    IDataStorage& storage,
    int playerId)
    : storage(storage),
    playerId(playerId)
{
    if (!storage.initializeBank(playerId)) {
        throw std::runtime_error(
            "Failed to initialize bank account"
            );
    }
}

Money BankAccount::getBalance() const
{
    return storage.getBalance(playerId);
}

bool BankAccount::canAfford(Money amount) const
{
    return amount > 0 &&
           amount <= getBalance();
}

bool BankAccount::withdraw(Money amount)
{
    if (amount <= 0) {
        return false;
    }

    return storage.changeBalance(
        playerId,
        -amount
        );
}

bool BankAccount::deposit(Money amount)
{
    if (amount <= 0) {
        return false;
    }

    return storage.changeBalance(
        playerId,
        amount
        );
}
