#include "Deck.h"

#include <stdexcept>
#include <utility>

namespace solitaire {

std::uint64_t SplitMix64::next() {
    std::uint64_t z = (state_ += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

std::uint64_t SplitMix64::nextBelow(std::uint64_t bound) {
    if (bound == 0) throw std::invalid_argument("SplitMix64::nextBelow bound must be > 0");
    // Reject values from the incomplete last "bucket" to avoid modulo bias.
    const std::uint64_t limit = UINT64_MAX - (UINT64_MAX % bound);
    std::uint64_t r = next();
    while (r >= limit) r = next();
    return r % bound;
}

Deck::Deck() { reset(); }

void Deck::reset() {
    int i = 0;
    for (int s = 0; s < kSuitCount; ++s)
        for (int r = kAce; r <= kKing; ++r)
            cards_[i++] = Card(static_cast<Suit>(s), r, false);
}

void Deck::shuffle(std::uint64_t seed) {
    reset();  // always shuffle from the canonical order => same seed, same deal
    SplitMix64 rng(seed);
    // Fisher-Yates: walk from the end, swap each slot with a random slot at or
    // before it. Every permutation is equally likely; O(n) time, O(1) memory.
    for (int i = kDeckSize - 1; i > 0; --i) {
        const int j = static_cast<int>(rng.nextBelow(static_cast<std::uint64_t>(i) + 1));
        std::swap(cards_[i], cards_[j]);
    }
}

const Card& Deck::at(int index) const {
    if (index < 0 || index >= kDeckSize) throw std::out_of_range("Deck::at index out of range");
    return cards_[index];
}

bool Deck::isValid() const {
    bool seen[kDeckSize] = {};
    for (int i = 0; i < kDeckSize; ++i) {
        const Card& c = cards_[i];
        if (!c.isValid() || seen[c.cardId()]) return false;
        seen[c.cardId()] = true;
    }
    return true;
}

}  // namespace solitaire

