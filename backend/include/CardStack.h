// CardStack.h - the STACK abstraction shared by every card pile that the
// player can take cards from or put cards on (tableau, foundation, waste).
//
// The manual asks for stacks to "represent tableau columns and foundation
// piles". Each concrete pile implements this LIFO interface; the game engine
// manipulates piles through it (push / pop / peek / isEmpty / size), so the
// stack discipline is genuinely enforced by gameplay code.
//
//   FoundationPile : CardStack  -> storage: custom Stack<Card>
//   WastePile      : CardStack  -> storage: custom Stack<Card>
//   TableauPile    : CardStack  -> storage: custom LinkedList<Card>
//                                  (plus O(1) run splicing for sequences)
#pragma once

#include <cstddef>

#include "Card.h"

namespace solitaire {

class CardStack {
public:
    virtual ~CardStack() = default;

    virtual void push(const Card& card) = 0;
    virtual Card pop() = 0;                    // throws std::out_of_range if empty
    virtual const Card& peek() const = 0;      // throws std::out_of_range if empty
    virtual bool isEmpty() const = 0;
    virtual std::size_t size() const = 0;

    // Read-only view of position i (0 = bottom). Needed to render a pile and
    // to keep the card-location HashMap synchronised; never reorders cards.
    virtual const Card& cardAt(std::size_t index) const = 0;

    // Changes the face state of the top card only (e.g. flipping the newly
    // exposed tableau card). The order of the stack is not affected.
    virtual void setTopFaceUp(bool faceUp) = 0;

    virtual void clear() = 0;
};

}  // namespace solitaire
