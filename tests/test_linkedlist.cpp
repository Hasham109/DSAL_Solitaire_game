#include <string>

#include "Card.h"
#include "LinkedList.h"
#include "TestFramework.h"

using namespace solitaire;

namespace {
std::string join(const LinkedList<int>& list) {
    std::string out;
    list.traverse([&out](int v, std::size_t i) {
        if (i) out += ",";
        out += std::to_string(v);
    });
    return out;
}
}  // namespace

TEST_CASE("LinkedList starts empty and rejects invalid access") {
    LinkedList<int> l;
    CHECK(l.empty());
    CHECK_EQ(l.size(), 0u);
    CHECK_THROWS(l.at(0));
    CHECK_THROWS(l.back());
    CHECK_THROWS(l.popBack());
    CHECK_THROWS(l.remove(0));
    CHECK_THROWS(l.insert(1, 5));
    CHECK_EQ(l.find([](int) { return true; }), LinkedList<int>::npos);
}

TEST_CASE("LinkedList insert at head, middle and tail") {
    LinkedList<int> l;
    l.pushBack(2);
    l.pushFront(0);
    l.insert(1, 1);
    l.insert(3, 4);
    l.insert(3, 3);
    CHECK_EQ(join(l), std::string("0,1,2,3,4"));
    CHECK_EQ(l.size(), 5u);
    CHECK_EQ(l.back(), 4);
}

TEST_CASE("LinkedList remove from head, middle and tail") {
    LinkedList<int> l;
    for (int i = 0; i < 6; ++i) l.pushBack(i);
    CHECK_EQ(l.remove(0), 0);
    CHECK_EQ(l.remove(2), 3);
    CHECK_EQ(l.popBack(), 5);
    CHECK_EQ(join(l), std::string("1,2,4"));
    CHECK_EQ(l.back(), 4);
    while (!l.empty()) l.remove(0);
    CHECK_EQ(l.size(), 0u);
    l.pushBack(9);  // still usable after being emptied
    CHECK_EQ(join(l), std::string("9"));
}

TEST_CASE("LinkedList find and traverse") {
    LinkedList<int> l;
    for (int i = 10; i <= 50; i += 10) l.pushBack(i);
    CHECK_EQ(l.find([](int v) { return v == 30; }), 2LL);
    CHECK_EQ(l.find([](int v) { return v > 100; }), LinkedList<int>::npos);
    int sum = 0;
    l.traverse([&sum](int v, std::size_t) { sum += v; });
    CHECK_EQ(sum, 150);
    CHECK_EQ(l.at(4), 50);
    CHECK_EQ(l.at(1), 20);
}

TEST_CASE("LinkedList splitFrom + append moves a sequence preserving order") {
    LinkedList<int> source, dest;
    for (int i = 1; i <= 6; ++i) source.pushBack(i);
    dest.pushBack(100);
    LinkedList<int> run = source.splitFrom(3);  // 4,5,6
    CHECK_EQ(join(source), std::string("1,2,3"));
    CHECK_EQ(join(run), std::string("4,5,6"));
    dest.append(std::move(run));
    CHECK(run.empty());
    CHECK_EQ(join(dest), std::string("100,4,5,6"));
    CHECK_EQ(dest.back(), 6);
    CHECK_EQ(source.back(), 3);
    // Node links in both directions remain valid after the splice.
    CHECK_EQ(dest.at(3), 6);
    CHECK_EQ(dest.at(1), 4);
    CHECK_EQ(dest.popBack(), 6);
    CHECK_EQ(dest.back(), 5);
}

TEST_CASE("LinkedList split of whole list, empty split and append to empty") {
    LinkedList<int> a;
    for (int i = 0; i < 3; ++i) a.pushBack(i);
    LinkedList<int> none = a.splitFrom(3);
    CHECK(none.empty());
    LinkedList<int> all = a.splitFrom(0);
    CHECK(a.empty());
    CHECK_EQ(join(all), std::string("0,1,2"));
    a.append(std::move(all));
    CHECK_EQ(join(a), std::string("0,1,2"));
    a.pushBack(3);
    CHECK_EQ(a.back(), 3);
    CHECK_THROWS(a.splitFrom(5));
}

TEST_CASE("LinkedList moving card runs never loses cards") {
    LinkedList<Card> colA, colB;
    for (int r = kKing; r >= 8; --r) colA.pushBack(Card(r % 2 ? Suit::Spades : Suit::Hearts, r, true));
    const std::size_t total = colA.size() + colB.size();
    for (int i = 0; i < 20; ++i) {
        LinkedList<Card>& from = (i % 2 == 0) ? colA : colB;
        LinkedList<Card>& to = (i % 2 == 0) ? colB : colA;
        to.append(from.splitFrom(from.size() / 2));
        CHECK_EQ(colA.size() + colB.size(), total);
    }
}

TEST_CASE("LinkedList copy, move and clear") {
    LinkedList<int> a;
    for (int i = 0; i < 1000; ++i) a.pushBack(i);
    LinkedList<int> b(a);
    b.remove(0);
    CHECK_EQ(a.size(), 1000u);
    CHECK_EQ(b.size(), 999u);
    LinkedList<int> c(std::move(b));
    CHECK_EQ(c.at(0), 1);
    c.clear();
    CHECK(c.empty());
    a = c;
    CHECK(a.empty());
}
