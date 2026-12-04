
#ifndef GAMEWINDOW_H
#define GAMEWINDOW_H
#include <functional>
#include <QWidget>
#include <QLabel>
#include <QString>
#include "IGameAnimation.h"
#include <vector>
#include <string>
#include "core/RulesTutorial.h"
class GameWindow : public QWidget
{
    Q_OBJECT

public:
    explicit GameWindow(QWidget* parent = nullptr);
    ~GameWindow() override = default;

    void setActionLabel(QLabel* label);
    void animateFlip(QWidget* card, std::function<void()> onFinished);
    void animateDeal(QWidget* card,
        const QPoint& start,
        const QPoint& end,
        std::function<void()> onFinished);

    void showRulesTutorial(RulesTutorial tutorial);

    void showActionMessage(const QString& message);
    void showResultMessage(const QString& message);
    void showRulesTutorial(
        const std::vector<std::string>& rules
        );

protected:
    void setupHouseAdvantageShortcut(
        std::function<std::string()> explanationProvider
        );

signals:
    void backRequested();

private:
    QLabel* actionLabel = nullptr;
    std::unique_ptr<IGameAnimation> cardAnimation;

};

#endif
