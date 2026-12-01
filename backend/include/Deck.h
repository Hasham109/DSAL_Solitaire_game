// Deck.h - the 52-card deck.
// Manual "Array/List": store the deck of 52 cards before shuffling and
// dealing; efficiently shuffle and access cards.
//
// Storage is a fixed-size array `Card cards_[52]`: O(1) random access, which
// is exactly what the Fisher-Yates shuffle needs (swap two arbitrary
// positions). A tiny self-contained PRNG (SplitMix64) is used instead of
// std::uniform_int_distribution, whose output differs between standard
// libraries; this way the same seed gives the same deal natively (GCC) and
// in the browser (Emscripten). That makes "Restart" reproducible.
#pragma once

#include <cstdint>

#include "Card.h"

namespace solitaire {

class Deck {
public:
    Deck();  // ordered deck: Hearts A..K, Diamonds A..K, Clubs A..K, Spades A..K

    void reset();                      // restore the ordered 52 cards
    void shuffle(std::uint64_t seed);  // Fisher-Yates, deterministic per seed

    const Card& at(int index) const;   // bounds-checked O(1) access
    static int size() { return kDeckSize; }

    // True when the deck holds exactly 52 distinct valid cards.
    bool isValid() const;

private:
    Card cards_[kDeckSize];
};

// Deterministic 64-bit pseudo-random generator (SplitMix64).
class SplitMix64 {
public:
    explicit SplitMix64(std::uint64_t seed) : state_(seed) {}
    std::uint64_t next();
    // Unbiased integer in [0, bound) using rejection sampling.
    std::uint64_t nextBelow(std::uint64_t bound);

private:
    std::uint64_t state_;
};

}  // namespace solitaire

