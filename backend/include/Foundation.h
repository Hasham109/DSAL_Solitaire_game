// Foundation.h - foundation piles and the waste pile, both backed by the
// custom Stack<Card> (manual: "Stack - represent ... foundation piles").
#pragma once

#include "CardStack.h"
#include "Stack.h"

namespace solitaire {

// Foundation: built Ace -> King in one suit. Only the top card is accessible.
class FoundationPile : public CardStack {
public:
    void push(const Card& card) override { cards_.push(card); }
    Card pop() override { return cards_.pop(); }
    const Card& peek() const override { return cards_.top(); }
    bool isEmpty() const override { return cards_.empty(); }
    std::size_t size() const override { return cards_.size(); }
    const Card& cardAt(std::size_t index) const override { return cards_.at(index); }
    void setTopFaceUp(bool) override {}  // foundation cards are always face-up
    void clear() override { cards_.clear(); }

    // Empty pile accepts any Ace; otherwise same suit and exactly one higher.
    bool canAccept(const Card& card) const;
    bool isComplete() const { return cards_.size() == static_cast<std::size_t>(kRankCount); }

private:
    Stack<Card> cards_;
};

// Waste: cards drawn from the stock, face-up; only the top card is playable.
class WastePile : public CardStack {
public:
    void push(const Card& card) override { cards_.push(card); }
    Card pop() override { return cards_.pop(); }
    const Card& peek() const override { return cards_.top(); }
    bool isEmpty() const override { return cards_.empty(); }
    std::size_t size() const override { return cards_.size(); }
    const Card& cardAt(std::size_t index) const override { return cards_.at(index); }
    void setTopFaceUp(bool faceUp) override { cards_.top().setFaceUp(faceUp); }
    void clear() override { cards_.clear(); }

private:
    Stack<Card> cards_;
};

}  // namespace solitaire
