#include "Tableau.h"

namespace solitaire {

bool TableauPile::canAccept(const Card& lead) const {
    if (!lead.isValid() || !lead.isFaceUp()) return false;
    if (cards_.empty()) return lead.rank() == kKing;
    const Card& top = cards_.back();
    return top.isFaceUp() && top.color() != lead.color() && top.rank() == lead.rank() + 1;
}

bool TableauPile::isMovableRun(std::size_t index) const {
    if (index >= cards_.size()) return false;
    bool ok = true;
    const Card* previous = nullptr;
    cards_.traverse([&](const Card& c, std::size_t i) {
        if (!ok || i < index) return;
        if (!c.isFaceUp()) ok = false;
        else if (previous && (previous->color() == c.color() || previous->rank() != c.rank() + 1)) ok = false;
        previous = &c;
    });
    return ok;
}

std::size_t TableauPile::firstFaceUpIndex() const {
    const long long i = cards_.find([](const Card& c) { return c.isFaceUp(); });
    return i == LinkedList<Card>::npos ? cards_.size() : static_cast<std::size_t>(i);
}

long long TableauPile::indexOf(int cardId) const {
    return cards_.find([cardId](const Card& c) { return c.cardId() == cardId; });
}

}  // namespace solitaire
