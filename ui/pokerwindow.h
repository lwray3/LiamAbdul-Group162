#ifndef POKERWINDOW_H
#define POKERWINDOW_H
#include "GameWindow.h"
#include "core/Poker.h"
#include "core/CardWidget.h"
#include "core/GameManager.h"
#include <QVector>
#include <QPoint>
#include <functional>
#include <stdexcept>

namespace Ui {
class PokerWindow;
}

class PokerWindow : public GameWindow
{
    Q_OBJECT

public:
    explicit PokerWindow(
        GameManager& manager,
        QWidget* parent = nullptr
        );

    ~PokerWindow() override;

signals:
    void roundFinished(bool playerWon, bool tied);

private slots:
    void onCheck();
    void onBet();
    void onFold();
    void onPlayAgain();
    void onMainMenu();
    void onCall();
    void onRaise();
    void onViewRules();

private:
    static constexpr int CARD_WIDTH = 60;
    static constexpr int CARD_HEIGHT = 85;
    Ui::PokerWindow* ui;
    GameManager& manager; //GameManager is also in charge of Poker
    Poker& game() const {
        Poker* poker =
            dynamic_cast<Poker*>(manager.getGame());

        if (!poker) {
            throw std::logic_error(
                "No active Poker game"
                );
        }

        return *poker;
    }
    QVector<CardWidget*> playerCards;
    QVector<CardWidget*> dealerCards;
    QVector<CardWidget*> communityCardWidgets;
    bool roundResultReported = false;
    int activeAnimations = 0;
    bool animationRunning = false;
    void animateCard(
        const CardPtr& card,
        QVector<CardWidget*>& collection,
        const QPoint& target,
        bool faceUp,
        std::function<void()> onFinished = nullptr);
    QPoint calculateCardPosition(
        QWidget* container,
        int cardIndex,
        int totalCards
        ) const;
    void updateHandStatistics();
    void displayInitialCards();
    void displayNewCommunityCards();
    void afterBettingAction();
    void updatePlayerStats();
    void updateLabels();
    void updateButtons();
    void finishRoundDisplay();
    void clearDisplayedCards();
};

#endif
