// Move.h - pile identifiers, card-location metadata, hints, and reversible
// move records stored on the custom undo/redo stacks.
#pragma once

#include <cstddef>
#include <vector>

namespace solitaire {

constexpr int kTableauCount = 7;
constexpr int kFoundationCount = 4;

enum class PileType : int {
    Stock = 0,
    Waste = 1,
    Foundation = 2,
    Tableau = 3
};

// Identifies any pile on the board.
//   Stock:      index 0
//   Waste:      index 0
//   Foundation: index 0..3
//   Tableau:    index 0..6
struct PileId {
    PileType type = PileType::Tableau;
    int index = 0;

    bool operator==(const PileId& other) const {
        return type == other.type && index == other.index;
    }
    bool operator!=(const PileId& other) const { return !(*this == other); }

    // Unique integer key used by the custom HashMap pile registry.
    int key() const { return static_cast<int>(type) * 16 + index; }
};

// Value stored in the custom HashMap<int, CardLocation> (cardId -> location).
struct CardLocation {
    PileType pileType = PileType::Stock;
    int pileIndex = 0;
    int position = 0;  // 0 = bottom (or front of stock queue)
    bool faceUp = false;
};

enum class MoveType : int {
    MoveCards = 0,     // Tableau->Tableau, Waste->Tableau, Waste->Foundation,
                       // Tableau->Foundation, Foundation->Tableau
    DrawFromStock = 1, // Dequeue 1..3 cards from Stock onto Waste
    RecycleStock = 2   // Move all cards from Waste back into Stock
};

// Reversible command record pushed onto undoStack_ / redoStack_.
// Stores everything needed to invert and re-apply a move exactly.
struct Move {
    MoveType type = MoveType::MoveCards;
    PileId from{};
    PileId to{};
    int cardCount = 0;
    std::vector<int> movedCardIds;  // bottom-to-top order of moved/drawn cards
    bool flippedSourceCard = false; // true if a face-down tableau card was flipped
    int previousWasteVisible = 0;   // waste fan count (1..3) before the move
    int scoreDelta = 0;             // exact score change applied by this move
    int previousRecycleCount = 0;   // recycle count before this move
    int previousStreak = 0;         // good-move combo streak before this move
};

// Suggested legal move returned by GameEngine::getHints().
struct Hint {
    PileId from{};
    PileId to{};
    int cardId = -1;
    int cardCount = 1;
    int priority = 0;  // higher = better suggestion (e.g. Ace to foundation)
};

}  // namespace solitaire
