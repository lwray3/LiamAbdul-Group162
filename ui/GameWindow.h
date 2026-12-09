#ifndef GAMEWINDOW_H
#define GAMEWINDOW_H
#include <functional>
#include <memory>
#include <vector>
#include <string>

#include <QWidget>
#include <QLabel>
#include <QString>
#include <QPoint>
#include "core/IBankObserver.h"
#include "IGameAnimation.h"
#include "core/RulesTutorial.h"

class GameManager; // Forward declaration outside the class
class QShortcut;
class GameWindow : public QWidget, public IBankObserver
{
    Q_OBJECT

public:
    explicit GameWindow(QWidget* parent = nullptr);
    ~GameWindow() override = default;

    void setActionLabel(QLabel* label);

    void animateFlip(
        QWidget* card,
        std::function<void()> onFinished
        );

    void animateDeal(
        QWidget* card,
        const QPoint& start,
        const QPoint& end,
        std::function<void()> onFinished
        );

    void showRulesTutorial(RulesTutorial tutorial);
    void onBalanceChanged(Money newBalance) override;
    void showRulesTutorial(
        const std::vector<std::string>& rules
        );

    void showActionMessage(const QString& message);
    void showResultMessage(const QString& message);

protected:
    void setupHouseAdvantageShortcut(
        std::function<std::string()> explanationProvider
        );

    void setupBankBalance(
        QLabel* label,
        GameManager& manager
        );

    void setupHouseAdvantage(
        QLabel* label,
        GameManager& manager
        );

    void setupCommonUI(
        GameManager& manager,
        QLabel* balanceLabel,
        QLabel* advantageLabel
        );

    void updateBankBalance();

signals:
    void backRequested();

private:
    QLabel* actionLabel = nullptr;
    QShortcut* houseAdvantageShortcut = nullptr;
    std::unique_ptr<IGameAnimation> cardAnimation;
    GameManager* observedManager = nullptr;
    QLabel* observedBankLabel = nullptr;

    QLabel* bankBalanceLabel = nullptr;

    GameManager* balanceManager = nullptr;
};

#endif // GAMEWINDOW_H