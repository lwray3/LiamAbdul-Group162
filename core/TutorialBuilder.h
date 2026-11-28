#ifndef TUTORIALBUILDER_H
#define TUTORIALBUILDER_H

#include "RulesTutorial.h"
#include <string>
#include <vector>

class TutorialBuilder
{
private:
    std::string title;
    std::vector<std::string> steps;

public:
    TutorialBuilder() = default;

    TutorialBuilder& setTitle(const std::string& title);

    TutorialBuilder& addStep(const std::string& step);

    RulesTutorial build() const;
};

#endif