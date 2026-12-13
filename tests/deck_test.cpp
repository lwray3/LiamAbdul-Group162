
#include <gtest/gtest.h>

#include "core/Deck.h"
#include "core/Card.h"

#include <set>
#include <utility>


TEST(DeckTest, FreshDeckContains52UniqueCards)
{
    Deck deck;

    std::set<std::pair<int, int>> seenCards;

    for (int i = 0; i < 52; ++i) {
        CardPtr card = deck.dealCard();

        ASSERT_NE(card, nullptr);

        int rank = static_cast<int>(card->getRank());
        int suit = static_cast<int>(card->getSuit());

        seenCards.insert({rank, suit});
    }

    EXPECT_EQ(seenCards.size(), 52u);

    for (Suit suit : {
             Suit::hearts,
             Suit::diamonds,
             Suit::clubs,
             Suit::spades
         }) {
        for (int rank = 2; rank <= 14; ++rank) {
            EXPECT_EQ(
                seenCards.count({
                    rank,
                    static_cast<int>(suit)
                }),
                1u
            );
        }
    }
}

TEST(DeckTest, DealingPastEndThrows)
{
    Deck deck;

    for (int i = 0; i < 52; ++i) {
        ASSERT_NE(deck.dealCard(), nullptr);
    }

    EXPECT_THROW(
        deck.dealCard(),
        std::runtime_error
    );
}


TEST(DeckTest, ResetRestoresFullDeck)
{
    Deck deck;

    for (int i = 0; i < 52; ++i) {
        deck.dealCard();
    }

    EXPECT_THROW(
        deck.dealCard(),
        std::runtime_error
    );

    deck.reset();

    std::set<std::pair<int, int>> restoredCards;

    for (int i = 0; i < 52; ++i) {
        CardPtr card = deck.dealCard();

        ASSERT_NE(card, nullptr);

        restoredCards.insert({
            static_cast<int>(card->getRank()),
            static_cast<int>(card->getSuit())
        });
    }

    EXPECT_EQ(restoredCards.size(), 52u);

    EXPECT_THROW(
        deck.dealCard(),
        std::runtime_error
    );
}



TEST(DeckTest, ShufflePreservesAllCards)
{
    Deck originalDeck;
    Deck shuffledDeck;

    shuffledDeck.shuffle();

    std::set<std::pair<int, int>> originalCards;
    std::set<std::pair<int, int>> shuffledCards;

    for (int i = 0; i < 52; ++i) {
        CardPtr original = originalDeck.dealCard();
        CardPtr shuffled = shuffledDeck.dealCard();

        ASSERT_NE(original, nullptr);
        ASSERT_NE(shuffled, nullptr);

        originalCards.insert({
            static_cast<int>(original->getRank()),
            static_cast<int>(original->getSuit())
        });

        shuffledCards.insert({
            static_cast<int>(shuffled->getRank()),
            static_cast<int>(shuffled->getSuit())
        });
    }

    EXPECT_EQ(shuffledCards.size(), 52u);

    EXPECT_EQ(shuffledCards, originalCards);
}
