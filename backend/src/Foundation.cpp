#include "Foundation.h"

namespace solitaire {

bool FoundationPile::canAccept(const Card& card) const {
    if (!card.isValid()) return false;
    if (cards_.empty()) return card.rank() == kAce;
    const Card& top = cards_.top();
    return card.suit() == top.suit() && card.rank() == top.rank() + 1;
}

}  // namespace solitaire
