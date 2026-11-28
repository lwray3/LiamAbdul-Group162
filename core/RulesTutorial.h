#ifndef RULESTUTORIAL_H
#define RULESTUTORIAL_H

#include <string>
#include <vector>
#include <cstddef>

class RulesTutorial
{
private:
    std::string title;
    std::vector<std::string> steps;
    std::size_t currentStep = 0;

public:
    RulesTutorial(
        const std::string& title,
        const std::vector<std::string>& rules
        );

    std::string getTitle() const;
    std::string getCurrentStep() const;
    void next();
    void reset();
    bool isFinished() const;
    std::size_t getStepNumber() const;
    std::size_t getTotalSteps() const;
};

#endif