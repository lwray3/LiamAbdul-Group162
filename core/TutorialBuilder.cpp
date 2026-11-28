#include "TutorialBuilder.h"

TutorialBuilder& TutorialBuilder::setTitle(
    const std::string& title)
{
    this->title = title;
    return *this;
}

TutorialBuilder& TutorialBuilder::addStep(
    const std::string& step)
{
    steps.push_back(step);
    return *this;
}

RulesTutorial TutorialBuilder::build() const
{
    return RulesTutorial(title, steps);
}