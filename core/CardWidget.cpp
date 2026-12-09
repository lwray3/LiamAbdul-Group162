#include "CardWidget.h"

#include <QVBoxLayout>
#include <QString>
#include <QStyle>
#include <utility>

CardWidget::CardWidget(
    CardPtr card,
    QWidget* parent
    )
    : QWidget(parent),
    card(std::move(card))
{
    setFixedSize(60, 85);
    setObjectName("playingCard");
    setAttribute(Qt::WA_StyledBackground, true);

    rankLabel = new QLabel(this);
    suitLabel = new QLabel(this);

    rankLabel->setAlignment(Qt::AlignLeft);
    suitLabel->setAlignment(Qt::AlignCenter);

    QVBoxLayout* layout = new QVBoxLayout(this);

    layout->setContentsMargins(9, 8, 9, 8);
    layout->addWidget(rankLabel);
    layout->addWidget(suitLabel);

    faceUp = (this->card != nullptr);

    updateAppearance();
}

void CardWidget::setCard(const CardPtr& newCard)
{
    card = newCard;

    updateAppearance();
}

void CardWidget::setFaceUp(bool faceUp)
{
    this->faceUp = faceUp;

    updateAppearance();
}

void CardWidget::updateAppearance()
{
    // Display the card back if hidden or unavailable
    if (!faceUp || !card) {

        rankLabel->hide();
        suitLabel->hide();

        setStyleSheet(
            "QWidget#playingCard {"
            " background-color: #203c55;"
            " border: 2px solid #d6ae60;"
            " border-radius: 10px;"
            "}"
            );

        return;
    }

    rankLabel->show();
    suitLabel->show();

    QString rank;

    switch (card->getRank()) {
    case Rank::two:   rank = "2"; break;
    case Rank::three: rank = "3"; break;
    case Rank::four:  rank = "4"; break;
    case Rank::five:  rank = "5"; break;
    case Rank::six:   rank = "6"; break;
    case Rank::seven: rank = "7"; break;
    case Rank::eight: rank = "8"; break;
    case Rank::nine:  rank = "9"; break;
    case Rank::ten:   rank = "10"; break;
    case Rank::jack:  rank = "J"; break;
    case Rank::queen: rank = "Q"; break;
    case Rank::king:  rank = "K"; break;
    case Rank::ace:   rank = "A"; break;
    }

    QString suit;

    switch (card->getSuit()) {
    case Suit::hearts:   suit = "♥"; break;
    case Suit::diamonds: suit = "♦"; break;
    case Suit::clubs:    suit = "♣"; break;
    case Suit::spades:   suit = "♠"; break;
    }

    QString color =
        (card->getSuit() == Suit::hearts ||
         card->getSuit() == Suit::diamonds)
            ? "#d81e3f"
            : "#203044";

    setStyleSheet(
        "QWidget#playingCard {"
        " background-color: #f5f0e6;"
        " border: 1px solid #d5c9b7;"
        " border-radius: 10px;"
        "}"
        "QWidget#playingCard QLabel {"
        " background-color: transparent;"
        " border: none;"
        "}"
        );

    rankLabel->setText(rank + " " + suit);
    suitLabel->setText(suit);

    rankLabel->setStyleSheet(
        "QLabel {"
        " color: " + color + ";"
                  " background-color: transparent;"
                  " font-size: 17px;"
                  " font-weight: bold;"
                  " border: none;"
                  "}"
        );

    suitLabel->setStyleSheet(
        "QLabel {"
        " color: " + color + ";"
                  " background-color: transparent;"
                  " font-size: 30px;"
                  " border: none;"
                  "}"
        );
}