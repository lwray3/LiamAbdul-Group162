#ifndef BETDIALOG_H
#define BETDIALOG_H

#include <QInputDialog>
#include <QMessageBox>
#include <algorithm>
#include <limits>
#include "core/GameManager.h"

inline bool requestWager(
    GameManager& manager,
    QWidget* parent)
{
    Money balance = manager.getBalance();

    if (balance < 100) {

        QMessageBox::warning(
            parent,
            "Insufficient Funds",
            "You do not have enough money to bet."
            );

        return false;
    }

    int maximum = static_cast<int>(
        std::min<Money>(
            balance / 100,
            std::numeric_limits<int>::max()
            )
        );

    bool accepted = false;

    int wager = QInputDialog::getInt(
        parent,
        "Place Your Wager",
        "Enter your wager ($):",
        std::min(20, maximum),
        1,
        maximum,
        1,
        &accepted
        );

    if (!accepted) {
        return false;
    }

    return manager.startBettingRound(
        static_cast<Money>(wager) * 100
        );
}

#endif