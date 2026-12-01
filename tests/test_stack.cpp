#include <string>

#include "Card.h"
#include "Stack.h"
#include "TestFramework.h"

using namespace solitaire;

TEST_CASE("Stack starts empty and rejects pop/top when empty") {
    Stack<int> s;
    CHECK(s.empty());
    CHECK(s.isEmpty());
    CHECK_EQ(s.size(), 0u);
    CHECK_THROWS(s.pop());
    CHECK_THROWS(s.top());
    CHECK_THROWS(s.peek());
}

TEST_CASE("Stack push/pop follows LIFO order") {
    Stack<int> s;
    for (int i = 1; i <= 5; ++i) s.push(i);
    CHECK_EQ(s.size(), 5u);
    CHECK_EQ(s.top(), 5);
    for (int expected = 5; expected >= 1; --expected) CHECK_EQ(s.pop(), expected);
    CHECK(s.empty());
}

TEST_CASE("Stack top/peek do not remove the element") {
    Stack<std::string> s;
    s.push("bottom");
    s.push("top");
    CHECK_EQ(s.peek(), std::string("top"));
    CHECK_EQ(s.top(), std::string("top"));
    CHECK_EQ(s.size(), 2u);
}

TEST_CASE("Stack grows past its initial capacity without losing data") {
    Stack<int> s;
    for (int i = 0; i < 1000; ++i) s.push(i);
    CHECK_EQ(s.size(), 1000u);
    for (int i = 0; i < 1000; ++i) CHECK_EQ(s.at(static_cast<std::size_t>(i)), i);  // bottom -> top
    for (int i = 999; i >= 0; --i) CHECK_EQ(s.pop(), i);
}

TEST_CASE("Stack clear empties it and it can be reused") {
    Stack<int> s;
    s.push(1);
    s.push(2);
    s.clear();
    CHECK(s.empty());
    s.push(7);
    CHECK_EQ(s.top(), 7);
}

TEST_CASE("Stack copy is deep and move transfers ownership") {
    Stack<int> a;
    a.push(1);
    a.push(2);
    Stack<int> b(a);
    b.push(3);
    CHECK_EQ(a.size(), 2u);
    CHECK_EQ(b.size(), 3u);
    Stack<int> c(std::move(b));
    CHECK_EQ(c.size(), 3u);
    CHECK_EQ(c.top(), 3);
    a = c;
    CHECK_EQ(a.size(), 3u);
    CHECK_THROWS(a.at(3));
}

TEST_CASE("Stack of cards models a foundation pile (Ace at bottom)") {
    Stack<Card> pile;
    for (int r = kAce; r <= kKing; ++r) pile.push(Card(Suit::Hearts, r, true));
    CHECK_EQ(pile.top().rank(), kKing);
    CHECK_EQ(pile.at(0).rank(), kAce);
    CHECK_EQ(pile.pop().rank(), kKing);
    CHECK_EQ(pile.top().rank(), kQueen);
}
