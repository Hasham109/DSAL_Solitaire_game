#include "Card.h"

#include <stdexcept>

namespace solitaire {

Card::Card(Suit suit, int rank, bool faceUp)
    : cardId_(makeId(suit, rank)), suit_(suit), rank_(rank), faceUp_(faceUp) {}

int Card::makeId(Suit suit, int rank) {
    const int s = static_cast<int>(suit);
    if (s < 0 || s >= kSuitCount) throw std::invalid_argument("Card: invalid suit");
    if (rank < kAce || rank > kKing) throw std::invalid_argument("Card: rank must be 1..13");
    return s * kRankCount + (rank - 1);
}

Card Card::fromId(int cardId, bool faceUp) {
    if (!isValidId(cardId)) throw std::invalid_argument("Card: id must be 0..51");
    return Card(static_cast<Suit>(cardId / kRankCount), cardId % kRankCount + 1, faceUp);
}

Color Card::color() const {
    return (suit_ == Suit::Hearts || suit_ == Suit::Diamonds) ? Color::Red : Color::Black;
}

std::string Card::rankName(int rank) {
    static const char* const names[] = {"?", "A", "2", "3", "4", "5", "6", "7",
                                        "8", "9", "10", "J", "Q", "K"};
    if (rank < kAce || rank > kKing) return "?";
    return names[rank];
}

std::string Card::suitName(Suit suit) {
    switch (suit) {
        case Suit::Hearts: return "Hearts";
        case Suit::Diamonds: return "Diamonds";
        case Suit::Clubs: return "Clubs";
        case Suit::Spades: return "Spades";
    }
    return "?";
}

char Card::suitLetter(Suit suit) {
    switch (suit) {
        case Suit::Hearts: return 'H';
        case Suit::Diamonds: return 'D';
        case Suit::Clubs: return 'C';
        case Suit::Spades: return 'S';
    }
    return '?';
}

std::string Card::toString() const {
    if (!isValid()) return "--";
    return rankName(rank_) + suitLetter(suit_);
}

}  // namespace solitaire

