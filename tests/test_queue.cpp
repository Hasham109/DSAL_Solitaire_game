#include <string>

#include "Card.h"
#include "Queue.h"
#include "TestFramework.h"

using namespace solitaire;

TEST_CASE("Queue starts empty and rejects dequeue/front when empty") {
    Queue<int> q;
    CHECK(q.empty());
    CHECK(q.isEmpty());
    CHECK_EQ(q.size(), 0u);
    CHECK_THROWS(q.dequeue());
    CHECK_THROWS(q.front());
}

TEST_CASE("Queue enqueue/dequeue follows FIFO order") {
    Queue<int> q;
    for (int i = 1; i <= 5; ++i) q.enqueue(i);
    CHECK_EQ(q.size(), 5u);
    CHECK_EQ(q.front(), 1);
    for (int expected = 1; expected <= 5; ++expected) CHECK_EQ(q.dequeue(), expected);
    CHECK(q.empty());
}

TEST_CASE("Queue works after becoming empty (tail is reset)") {
    Queue<int> q;
    q.enqueue(1);
    CHECK_EQ(q.dequeue(), 1);
    q.enqueue(2);
    q.enqueue(3);
    CHECK_EQ(q.front(), 2);
    CHECK_EQ(q.size(), 2u);
}

TEST_CASE("Queue supports multiple stock draws of 1 and 3 cards") {
    Queue<Card> stock;
    for (int r = kAce; r <= 10; ++r) stock.enqueue(Card(Suit::Clubs, r));
    // draw three
    int drawn[3];
    for (int i = 0; i < 3; ++i) drawn[i] = stock.dequeue().rank();
    CHECK_EQ(drawn[0], 1);
    CHECK_EQ(drawn[1], 2);
    CHECK_EQ(drawn[2], 3);
    // draw one
    CHECK_EQ(stock.dequeue().rank(), 4);
    CHECK_EQ(stock.size(), 6u);
    CHECK_EQ(stock.front().rank(), 5);
}

TEST_CASE("Queue forEach traverses front to back without consuming") {
    Queue<std::string> q;
    q.enqueue("a");
    q.enqueue("b");
    q.enqueue("c");
    std::string seen;
    q.forEach([&seen](const std::string& s, std::size_t) { seen += s; });
    CHECK_EQ(seen, std::string("abc"));
    CHECK_EQ(q.size(), 3u);
}

TEST_CASE("Queue clear, copy and move") {
    Queue<int> a;
    for (int i = 0; i < 100; ++i) a.enqueue(i);
    Queue<int> b(a);
    CHECK_EQ(b.size(), 100u);
    CHECK_EQ(b.dequeue(), 0);
    CHECK_EQ(a.front(), 0);  // deep copy
    Queue<int> c(std::move(b));
    CHECK_EQ(c.front(), 1);
    c.clear();
    CHECK(c.empty());
    c.enqueue(9);
    CHECK_EQ(c.front(), 9);
}

TEST_CASE("Queue handles a large number of elements") {
    Queue<int> q;
    for (int i = 0; i < 100000; ++i) q.enqueue(i);
    long long sum = 0;
    while (!q.empty()) sum += q.dequeue();
    CHECK_EQ(sum, 4999950000LL);
}
