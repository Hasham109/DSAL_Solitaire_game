#include "Card.h"
#include "TestFramework.h"

using namespace solitaire;

TEST_CASE("Card stores suit, rank and face state") {
    Card c(Suit::Spades, kQueen, true);
    CHECK(c.suit() == Suit::Spades);
    CHECK_EQ(c.rank(), kQueen);
    CHECK(c.isFaceUp());
    c.flip();
    CHECK(!c.isFaceUp());
    c.setFaceUp(true);
    CHECK(c.isFaceUp());
}

TEST_CASE("Hearts and Diamonds are red, Clubs and Spades are black") {
    CHECK(Card(Suit::Hearts, 5).color() == Color::Red);
    CHECK(Card(Suit::Diamonds, 5).color() == Color::Red);
    CHECK(Card(Suit::Clubs, 5).color() == Color::Black);
    CHECK(Card(Suit::Spades, 5).color() == Color::Black);
}

TEST_CASE("Card ids are unique in 0..51 and round-trip through fromId") {
    bool seen[kDeckSize] = {};
    for (int s = 0; s < kSuitCount; ++s) {
        for (int r = kAce; r <= kKing; ++r) {
            Card c(static_cast<Suit>(s), r);
            CHECK(Card::isValidId(c.cardId()));
            CHECK(!seen[c.cardId()]);
            seen[c.cardId()] = true;
            Card back = Card::fromId(c.cardId());
            CHECK(back.suit() == c.suit());
            CHECK_EQ(back.rank(), c.rank());
        }
    }
}

TEST_CASE("Invalid card construction is rejected") {
    CHECK_THROWS(Card(Suit::Hearts, 0));
    CHECK_THROWS(Card(Suit::Hearts, 14));
    CHECK_THROWS(Card::fromId(-1));
    CHECK_THROWS(Card::fromId(52));
    Card placeholder;
    CHECK(!placeholder.isValid());
}

TEST_CASE("Card names") {
    CHECK_EQ(Card(Suit::Hearts, kAce).toString(), std::string("AH"));
    CHECK_EQ(Card(Suit::Spades, 10).toString(), std::string("10S"));
    CHECK_EQ(Card(Suit::Diamonds, kKing).toString(), std::string("KD"));
    CHECK_EQ(Card(Suit::Clubs, kJack).toString(), std::string("JC"));
}
