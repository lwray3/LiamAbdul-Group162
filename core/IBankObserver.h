#ifndef IBANKOBSERVER_H
#define IBANKOBSERVER_H

#include "GameAction.h"

class IBankObserver
{
public:
    virtual ~IBankObserver() = default;

    virtual void onBalanceChanged(Money newBalance) = 0;
};

#endif