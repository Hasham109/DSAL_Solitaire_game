// Tableau.h - one of the seven tableau columns.
//
// Combined STACK + LINKED LIST design (manual: "Stack - represent tableau
// columns" and "Linked List - represent tableau piles for easy manipulation"):
//   * The ONLY storage is a custom LinkedList<Card> (bottom = head, top = tail),
//     so there is exactly one copy of every card - no unsynchronised mirrors.
//   * The class implements the CardStack interface, so single-card play uses
//     LIFO operations: push (onto tail), pop (from tail), peek (tail).
//   * Moving a run of several face-up cards uses linked-list splicing:
//     detachRun(i) cuts the nodes [i, top] off in O(1) relinking and
//     attachRun() appends them to another column in O(1).
#pragma once

#include "CardStack.h"
#include "LinkedList.h"

namespace solitaire {

class TableauPile : public CardStack {
public:
    // ---- CardStack (LIFO) interface --------------------------------------
    void push(const Card& card) override { cards_.pushBack(card); }
    Card pop() override { return cards_.popBack(); }
    const Card& peek() const override { return cards_.back(); }
    bool isEmpty() const override { return cards_.empty(); }
    std::size_t size() const override { return cards_.size(); }
    const Card& cardAt(std::size_t index) const override { return cards_.at(index); }
    void setTopFaceUp(bool faceUp) override { cards_.back().setFaceUp(faceUp); }
    void clear() override { cards_.clear(); }

    // ---- Klondike rules for this column ----------------------------------
    // Can a run whose first (lowest-position) card is `lead` be placed here?
    // Empty column: only a King. Otherwise: one rank lower, opposite colour,
    // and the current top card must be face-up.
    bool canAccept(const Card& lead) const;

    // True when cards [index, top] are all face-up, ranks descend by one and
    // colours alternate, i.e. they may be moved together.
    bool isMovableRun(std::size_t index) const;

    // Index of the lowest face-up card, or size() if none.
    std::size_t firstFaceUpIndex() const;

    // Position of a card in this column, or LinkedList<Card>::npos.
    long long indexOf(int cardId) const;

    // ---- Linked-list sequence operations ---------------------------------
    LinkedList<Card> detachRun(std::size_t index) { return cards_.splitFrom(index); }
    void attachRun(LinkedList<Card>&& run) { cards_.append(std::move(run)); }

    template <typename Fn>
    void forEach(Fn fn) const { cards_.traverse(fn); }

private:
    LinkedList<Card> cards_;
};

}  // namespace solitaire
