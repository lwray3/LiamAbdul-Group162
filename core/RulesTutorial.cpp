#include "RulesTutorial.h"
#include <stdexcept>

RulesTutorial::RulesTutorial(
    const std::string& title,
    const std::vector<std::string>& rules)
    : title(title), steps(rules)
{
    if (steps.empty()) {
        throw std::invalid_argument(
            "Tutorial cannot be empty"
            );
    }
}

std::string RulesTutorial::getTitle() const
{
    return title;
}

std::string RulesTutorial::getCurrentStep() const
{
    return steps.at(currentStep);
}

void RulesTutorial::next()
{
    if (!isFinished()) {
        currentStep++;
    }
}

void RulesTutorial::reset()
{
    currentStep = 0;
}

bool RulesTutorial::isFinished() const
{
    return currentStep == steps.size() - 1;
}

std::size_t RulesTutorial::getStepNumber() const
{
    return currentStep + 1;
}

std::size_t RulesTutorial::getTotalSteps() const
{
    return steps.size();
}