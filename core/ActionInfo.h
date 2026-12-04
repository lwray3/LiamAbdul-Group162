#ifndef ACTIONINFO_H
#define ACTIONINFO_H

#include "GameAction.h"
#include <string>

struct ActionInfo {
    std::string id;
    std::string label;

    bool requiresAmount = false;

    Money minimumAmount = 0;
    Money maximumAmount = 0;
};


#endif