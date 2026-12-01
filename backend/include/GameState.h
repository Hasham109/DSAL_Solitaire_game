// GameState.h - plain serialisable snapshot returned to the frontend (and
// inspected by tests). Contains no game logic; C++ GameEngine owns the rules.
#pragma once

#include <cstdint>
#include <vector>

#include "Card.h"
#include "Move.h"

namespace solitaire {

struct CardView {
    int cardId = -1;
    int suit = 0;
    int rank = 0;
    int color = 0;
    bool faceUp = false;
};

struct GameState {
    std::uint64_t seed = 0;
    int drawMode = 1;            // 1 or 3
    int moveCount = 0;
    int score = 0;
    int streak = 0;              // consecutive good-move combo count
    int recycleCount = 0;
    int wasteVisibleCount = 0;   // number of waste cards to fan (0..3)
    int stockCount = 0;
    bool isWon = false;
    bool canUndo = false;
    bool canRedo = false;
    bool canAutoComplete = false;

    std::vector<CardView> stock;
    std::vector<CardView> waste;
    std::vector<std::vector<CardView>> foundations;  // size 4
    std::vector<std::vector<CardView>> tableau;      // size 7
};

}  // namespace solitaire
