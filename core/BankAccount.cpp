#include "BankAccount.h"
#include <stdexcept>
#include <algorithm>

BankAccount::BankAccount(
    IDataStorage& storage,
    int playerId
    )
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
    if (!canAfford(amount)) {
        return false;
    }

    if (!storage.changeBalance(playerId, -amount)) {
        return false;
    }

    notifyObservers();

    return true;
}

bool BankAccount::deposit(Money amount)
{
    if (amount <= 0) {
        return false;
    }

    if (!storage.changeBalance(playerId, amount)) {
        return false;
    }

    notifyObservers();

    return true;
}

void BankAccount::add(IBankObserver* observer)
{
    if (!observer) {
        return;
    }

    // Prevent duplicate observers
    if (std::find(
            observers.begin(),
            observers.end(),
            observer
            ) == observers.end()) {

        observers.push_back(observer);
    }
}

void BankAccount::remove(IBankObserver* observer)
{
    observers.erase(
        std::remove(
            observers.begin(),
            observers.end(),
            observer
            ),
        observers.end()
        );
}

void BankAccount::notifyObservers()
{
    Money balance = getBalance();

    for (IBankObserver* observer : observers) {

        observer->onBalanceChanged(balance);
    }
}