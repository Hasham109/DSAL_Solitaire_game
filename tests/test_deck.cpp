#include "Deck.h"
#include "TestFramework.h"

using namespace solitaire;

TEST_CASE("Deck contains exactly 52 unique cards") {
    Deck d;
    CHECK_EQ(Deck::size(), 52);
    CHECK(d.isValid());
}

TEST_CASE("Ordered deck has 4 suits x 13 ranks") {
    Deck d;
    int perSuit[kSuitCount] = {};
    for (int i = 0; i < Deck::size(); ++i) {
        const Card& c = d.at(i);
        perSuit[static_cast<int>(c.suit())]++;
        CHECK(c.rank() >= kAce && c.rank() <= kKing);
        CHECK(!c.isFaceUp());
    }
    for (int s = 0; s < kSuitCount; ++s) CHECK_EQ(perSuit[s], 13);
    CHECK(d.at(0) == Card(Suit::Hearts, kAce));
    CHECK(d.at(51) == Card(Suit::Spades, kKing));
}

TEST_CASE("Shuffle keeps all 52 unique cards and changes the order") {
    Deck d;
    d.shuffle(12345);
    CHECK(d.isValid());
    int inPlace = 0;
    Deck ordered;
    for (int i = 0; i < 52; ++i)
        if (d.at(i) == ordered.at(i)) ++inPlace;
    CHECK(inPlace < 10);  // a real shuffle leaves very few cards in place
}

TEST_CASE("Shuffle is deterministic per seed and differs between seeds") {
    Deck a, b, c;
    a.shuffle(777);
    b.shuffle(777);
    c.shuffle(778);
    bool sameAB = true, sameAC = true;
    for (int i = 0; i < 52; ++i) {
        if (a.at(i) != b.at(i)) sameAB = false;
        if (a.at(i) != c.at(i)) sameAC = false;
    }
    CHECK(sameAB);
    CHECK(!sameAC);
}

TEST_CASE("Deck access is bounds checked") {
    Deck d;
    CHECK_THROWS(d.at(-1));
    CHECK_THROWS(d.at(52));
}

TEST_CASE("SplitMix64::nextBelow stays in range and covers all values") {
    SplitMix64 rng(42);
    bool hit[7] = {};
    for (int i = 0; i < 1000; ++i) {
        std::uint64_t v = rng.nextBelow(7);
        CHECK(v < 7);
        hit[v] = true;
    }
    for (int i = 0; i < 7; ++i) CHECK(hit[i]);
    CHECK_THROWS(rng.nextBelow(0));
}
