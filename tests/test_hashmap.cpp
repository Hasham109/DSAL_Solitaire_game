#include <string>

#include "Card.h"
#include "HashMap.h"
#include "TestFramework.h"

using namespace solitaire;

namespace {
// Worst possible hash: every key collides into bucket 0.
struct AlwaysZeroHash {
    std::size_t operator()(int) const { return 0; }
};

struct Location {
    int pile;
    int position;
    bool faceUp;
};
}  // namespace

TEST_CASE("HashMap insert, get, find, contains, size") {
    HashMap<int, std::string> m;
    CHECK(m.empty());
    CHECK(m.insert(1, "one"));
    CHECK(m.insert(2, "two"));
    CHECK(!m.insert(1, "uno"));  // duplicate key rejected
    CHECK_EQ(m.size(), 2u);
    CHECK_EQ(m.get(1), std::string("one"));
    CHECK(m.contains(2));
    CHECK(!m.contains(3));
    CHECK(m.find(3) == nullptr);
    CHECK_THROWS(m.get(3));
    CHECK_EQ(*m.find(2), std::string("two"));
}

TEST_CASE("HashMap update and put") {
    HashMap<int, int> m;
    CHECK(!m.update(5, 50));  // absent
    m.insert(5, 1);
    CHECK(m.update(5, 2));
    CHECK_EQ(m.get(5), 2);
    m.put(5, 3);
    m.put(6, 4);
    CHECK_EQ(m.get(5), 3);
    CHECK_EQ(m.get(6), 4);
    CHECK_EQ(m.size(), 2u);
}

TEST_CASE("HashMap erase") {
    HashMap<int, int> m;
    for (int i = 0; i < 10; ++i) m.insert(i, i * i);
    CHECK(m.erase(3));
    CHECK(!m.erase(3));
    CHECK(!m.contains(3));
    CHECK_EQ(m.size(), 9u);
    CHECK_EQ(m.get(9), 81);
    m.clear();
    CHECK(m.empty());
    CHECK(m.insert(3, 1));
}

TEST_CASE("HashMap resolves collisions by separate chaining (forced collisions)") {
    HashMap<int, int, AlwaysZeroHash> m(8);
    for (int i = 0; i < 52; ++i) CHECK(m.insert(i, i + 1000));
    CHECK_EQ(m.size(), 52u);
    CHECK_EQ(m.longestChain(), 52u);    // all entries share one chain
    CHECK_EQ(m.collisionCount(), 51u);
    for (int i = 0; i < 52; ++i) CHECK_EQ(m.get(i), i + 1000);
    // update / erase in the middle, head and tail of the chain
    CHECK(m.update(25, -1));
    CHECK(m.erase(0));
    CHECK(m.erase(51));
    CHECK(m.erase(30));
    CHECK_EQ(m.size(), 49u);
    CHECK_EQ(m.get(25), -1);
    CHECK(!m.contains(30));
    CHECK(m.contains(29) && m.contains(31));
}

TEST_CASE("HashMap natural collisions in a small table are handled") {
    HashMap<int, int> m(4);  // grows as items are added
    for (int i = 0; i < 3; ++i) m.insert(i * 4, i);  // likely to share buckets in a 4-slot table
    for (int i = 0; i < 3; ++i) CHECK_EQ(m.get(i * 4), i);
}

TEST_CASE("HashMap rehashes to keep the load factor <= 0.75") {
    HashMap<int, int> m(2);
    for (int i = 0; i < 500; ++i) m.insert(i, -i);
    CHECK(m.bucketCount() >= 500u * 4 / 3);
    CHECK(m.loadFactor() <= 0.75);
    for (int i = 0; i < 500; ++i) CHECK_EQ(m.get(i), -i);
}

TEST_CASE("HashMap tracks multiple card locations and face states") {
    HashMap<int, Location> index;
    // 3 cards in tableau column 2, 1 card on foundation 0.
    index.insert(Card(Suit::Hearts, 7).cardId(), Location{2, 0, false});
    index.insert(Card(Suit::Spades, 6).cardId(), Location{2, 1, true});
    index.insert(Card(Suit::Diamonds, 5).cardId(), Location{2, 2, true});
    index.insert(Card(Suit::Clubs, kAce).cardId(), Location{10, 0, true});
    CHECK_EQ(index.size(), 4u);
    // Move 5D to another column and flip 7H.
    index.update(Card(Suit::Diamonds, 5).cardId(), Location{4, 3, true});
    Location* h7 = index.find(Card(Suit::Hearts, 7).cardId());
    CHECK(h7 != nullptr);
    h7->faceUp = true;
    CHECK_EQ(index.get(Card(Suit::Diamonds, 5).cardId()).pile, 4);
    CHECK_EQ(index.get(Card(Suit::Diamonds, 5).cardId()).position, 3);
    CHECK(index.get(Card(Suit::Hearts, 7).cardId()).faceUp);
    CHECK_EQ(index.get(Card(Suit::Clubs, kAce).cardId()).pile, 10);
}

TEST_CASE("HashMap copy and move") {
    HashMap<int, int> a;
    for (int i = 0; i < 20; ++i) a.insert(i, i);
    HashMap<int, int> b(a);
    b.erase(0);
    CHECK(a.contains(0));
    CHECK(!b.contains(0));
    HashMap<int, int> c(std::move(b));
    CHECK_EQ(c.size(), 19u);
    CHECK(b.empty());
    b.insert(1, 1);  // moved-from map is still usable
    CHECK_EQ(b.get(1), 1);
}
