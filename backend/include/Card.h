// Card.h - playing card value type.
// Manual Phase 1: "Design a card class with attributes (suit, rank, face-up/down)."
#pragma once

#include <string>

namespace solitaire {

enum class Suit : int { Hearts = 0, Diamonds = 1, Clubs = 2, Spades = 3 };
enum class Color : int { Red = 0, Black = 1 };

constexpr int kSuitCount = 4;
constexpr int kRankCount = 13;
constexpr int kDeckSize = kSuitCount * kRankCount;  // 52

// Ranks are stored as integers 1..13 so "one higher / one lower" checks are
// simple arithmetic. Named constants keep the code readable.
constexpr int kAce = 1;
constexpr int kJack = 11;
constexpr int kQueen = 12;
constexpr int kKing = 13;

class Card {
public:
    // A default-constructed card is an "invalid" placeholder (cardId == -1).
    // Containers that pre-allocate storage (Stack, Deck) need this.
    Card() = default;
    Card(Suit suit, int rank, bool faceUp = false);

    // Unique, stable identifier in [0, 51]: suit * 13 + (rank - 1).
    static int makeId(Suit suit, int rank);
    static Card fromId(int cardId, bool faceUp = false);
    static bool isValidId(int cardId) { return cardId >= 0 && cardId < kDeckSize; }

    int cardId() const { return cardId_; }
    Suit suit() const { return suit_; }
    int rank() const { return rank_; }
    Color color() const;
    bool isRed() const { return color() == Color::Red; }
    bool isFaceUp() const { return faceUp_; }
    bool isValid() const { return isValidId(cardId_); }

    void setFaceUp(bool faceUp) { faceUp_ = faceUp; }
    void flip() { faceUp_ = !faceUp_; }

    // "AH", "10S", "QD" ... used in debugging output and test messages.
    std::string toString() const;
    static std::string rankName(int rank);
    static std::string suitName(Suit suit);
    static char suitLetter(Suit suit);

    // Identity comparison (face state is a property, not identity).
    bool operator==(const Card& other) const { return cardId_ == other.cardId_; }
    bool operator!=(const Card& other) const { return !(*this == other); }

private:
    int cardId_ = -1;
    Suit suit_ = Suit::Hearts;
    int rank_ = 0;
    bool faceUp_ = false;
};

}  // namespace solitaire

