
#include <gtest/gtest.h>

#include "core/Deck.h"
#include "core/Card.h"

#include <set>
#include <utility>

// ========================================
// TEST 1: A new deck has 52 unique cards
// ========================================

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

    // Every card must have a unique rank/suit pair.
    EXPECT_EQ(seenCards.size(), 52u);

    // Verify that every rank exists in every suit.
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

// ========================================
// TEST 2: Cannot draw more than 52 cards
// ========================================

TEST(DeckTest, DealingPastEndThrows)
{
    Deck deck;

    // Deal all 52 available cards.
    for (int i = 0; i < 52; ++i) {
        ASSERT_NE(deck.dealCard(), nullptr);
    }

    // The next attempt must fail.
    EXPECT_THROW(
        deck.dealCard(),
        std::runtime_error
    );
}

// ========================================
// TEST 3: Reset restores the entire deck
// ========================================

TEST(DeckTest, ResetRestoresFullDeck)
{
    Deck deck;

    // Exhaust the original deck.
    for (int i = 0; i < 52; ++i) {
        deck.dealCard();
    }

    EXPECT_THROW(
        deck.dealCard(),
        std::runtime_error
    );

    // Reset the deck.
    deck.reset();

    // All 52 cards should be available again.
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

    // After drawing all restored cards, it is exhausted.
    EXPECT_THROW(
        deck.dealCard(),
        std::runtime_error
    );
}

// ========================================
// TEST 4: Shuffle preserves all 52 cards
// ========================================

TEST(DeckTest, ShufflePreservesAllCards)
{
    Deck originalDeck;
    Deck shuffledDeck;

    // Shuffle one deck.
    shuffledDeck.shuffle();

    std::set<std::pair<int, int>> originalCards;
    std::set<std::pair<int, int>> shuffledCards;

    // Collect every card from both decks.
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

    // Shuffling must not lose or duplicate cards.
    EXPECT_EQ(shuffledCards.size(), 52u);

    // Both decks must contain exactly the same cards.
    EXPECT_EQ(shuffledCards, originalCards);
}
