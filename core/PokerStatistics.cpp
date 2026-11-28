#include "PokerStatistics.h"
#include "pokerEvaluator.h"

#include <algorithm>
#include <random>
#include <stdexcept>

PokerStats PokerStatistics::calculate(
    const std::vector<CardPtr>& playerHand,
    const std::vector<CardPtr>& communityCards,
    int simulations) const
{
    // Validate the simulation inputs
    if (playerHand.size() != 2 ||
        communityCards.size() > 5 ||
        simulations <= 0) {

        throw std::invalid_argument(
            "Invalid poker simulation input"
            );
    }

    // Create a standard deck of 52 cards
    std::vector<CardPtr> remainingCards;

    for (Suit suit : {
             Suit::hearts,
             Suit::diamonds,
             Suit::clubs,
             Suit::spades
         }) {
        for (int rank = 2; rank <= 14; ++rank) {
            remainingCards.push_back(
                std::make_shared<const Card>(
                    static_cast<Rank>(rank), suit
                    )
                );
        }
    }

    // Helper function to remove known cards
    auto removeCard = [&](const CardPtr& card) {

        if (!card) {
            throw std::invalid_argument("Null card");
        }

        auto it = std::find_if(
            remainingCards.begin(),
            remainingCards.end(),
            [&](const CardPtr& candidate) {
                return candidate->getRank() == card->getRank()
                && candidate->getSuit() == card->getSuit();
            }
            );

        if (it == remainingCards.end()) {
            throw std::invalid_argument(
                "Duplicate or invalid card"
                );
        }

        remainingCards.erase(it);
    };

    // Remove the player's known cards
    for (const auto& card : playerHand) {
        removeCard(card);
    }

    // Remove the revealed community cards
    for (const auto& card : communityCards) {
        removeCard(card);
    }

    // Initialize the random number generator
    std::mt19937 generator(std::random_device{}());

    int wins = 0;
    int losses = 0;
    int ties = 0;

    // Run the Monte Carlo simulation
    for (int i = 0; i < simulations; ++i) {

        std::shuffle(
            remainingCards.begin(),
            remainingCards.end(),
            generator
            );

        // Generate a hypothetical opponent hand
        std::vector<CardPtr> opponentHand = {
            remainingCards[0],
            remainingCards[1]
        };

        // Copy the currently revealed community cards
        std::vector<CardPtr> board = communityCards;

        std::size_t nextCard = 2;

        // Generate the remaining community cards
        while (board.size() < 5) {
            board.push_back(remainingCards[nextCard++]);
        }

        // Combine the player's hand with the community cards
        std::vector<CardPtr> playerCards = playerHand;

        playerCards.insert(
            playerCards.end(),
            board.begin(),
            board.end()
            );

        // Combine the opponent's hand with the community cards
        opponentHand.insert(
            opponentHand.end(),
            board.begin(),
            board.end()
            );

        // Evaluate both hands
        PokerHandRank playerRank =
            PokerHandEvaluator::evaluate(playerCards);

        PokerHandRank opponentRank =
            PokerHandEvaluator::evaluate(opponentHand);

        // Compare the hand rankings
        if (opponentRank < playerRank) {
            ++wins;
        }
        else if (playerRank < opponentRank) {
            ++losses;
        }
        else {
            ++ties;
        }
    }
    PokerStats stats;

    stats.winProbability =
        static_cast<double>(wins) / simulations;

    stats.lossProbability =
        static_cast<double>(losses) / simulations;

    stats.tieProbability =
        static_cast<double>(ties) / simulations;

    return stats;
}