#include <vector>

#include "GameEngine.h"
#include "TestFramework.h"

using namespace solitaire;

namespace {

std::vector<Card> fillStock(const std::vector<Card>& waste,
                            const std::vector<std::vector<Card>>& foundations,
                            const std::vector<std::vector<Card>>& tableau) {
    bool used[kDeckSize] = {};
    auto mark = [&used](const std::vector<Card>& v) {
        for (const Card& c : v) used[c.cardId()] = true;
    };
    mark(waste);
    for (const auto& f : foundations) mark(f);
    for (const auto& t : tableau) mark(t);

    std::vector<Card> stock;
    for (int id = 0; id < kDeckSize; ++id) {
        if (!used[id]) stock.push_back(Card::fromId(id, false));
    }
    return stock;
}

bool statesEqual(const GameState& a, const GameState& b) {
    if (a.moveCount != b.moveCount || a.score != b.score ||
        a.recycleCount != b.recycleCount || a.wasteVisibleCount != b.wasteVisibleCount ||
        a.stock.size() != b.stock.size() || a.waste.size() != b.waste.size()) {
        return false;
    }
    auto vecEq = [](const std::vector<CardView>& x, const std::vector<CardView>& y) {
        if (x.size() != y.size()) return false;
        for (std::size_t i = 0; i < x.size(); ++i) {
            if (x[i].cardId != y[i].cardId || x[i].faceUp != y[i].faceUp) return false;
        }
        return true;
    };
    if (!vecEq(a.stock, b.stock) || !vecEq(a.waste, b.waste)) return false;
    for (std::size_t f = 0; f < 4; ++f) {
        if (!vecEq(a.foundations[f], b.foundations[f])) return false;
    }
    for (std::size_t c = 0; c < 7; ++c) {
        if (!vecEq(a.tableau[c], b.tableau[c])) return false;
    }
    return true;
}

}  // namespace

TEST_CASE("Undo and redo restore tableau sequence move, flip state, and score") {
    GameEngine engine;
    std::vector<std::vector<Card>> foundations(4);
    std::vector<std::vector<Card>> tableau(7);
    Card c8H(Suit::Hearts, 8, true);
    tableau[0] = {Card(Suit::Diamonds, 4, false), c8H, Card(Suit::Clubs, 7, true)};
    tableau[1] = {Card(Suit::Spades, 9, true)};

    CHECK(engine.loadCustomLayout(fillStock({}, foundations, tableau), {}, foundations, tableau));
    GameState before = engine.getGameState();

    CHECK(engine.moveCard(PileId{PileType::Tableau, 0}, PileId{PileType::Tableau, 1}, c8H.cardId()));
    GameState after = engine.getGameState();
    CHECK(after.tableau[0][0].faceUp);
    CHECK_EQ(after.score, 5);  // +5 for revealing a face-down tableau card
    CHECK(engine.canUndo());
    CHECK(!engine.canRedo());

    CHECK(engine.undo());
    CHECK_EQ(engine.verifyIntegrity(), std::string(""));
    CHECK(statesEqual(engine.getGameState(), before));
    CHECK(!engine.getGameState().tableau[0][0].faceUp);
    CHECK(!engine.canUndo());
    CHECK(engine.canRedo());

    CHECK(engine.redo());
    CHECK_EQ(engine.verifyIntegrity(), std::string(""));
    CHECK(statesEqual(engine.getGameState(), after));
}

TEST_CASE("Undo and redo work for draw-3 and stock recycling") {
    GameEngine engine;
    engine.initializeGame(123);
    CHECK(engine.setDrawMode(3));

    std::vector<GameState> snapshots;
    snapshots.push_back(engine.getGameState());

    // 24 cards in stock -> 8 draws of 3 + 1 recycle = 9 actions.
    for (int i = 0; i < 9; ++i) {
        CHECK(engine.drawCard());
        CHECK_EQ(engine.verifyIntegrity(), std::string(""));
        snapshots.push_back(engine.getGameState());
    }
    CHECK_EQ(engine.getGameState().recycleCount, 1);

    // Undo all 9 actions back to the initial state.
    for (int i = 8; i >= 0; --i) {
        CHECK(engine.undo());
        CHECK_EQ(engine.verifyIntegrity(), std::string(""));
        CHECK(statesEqual(engine.getGameState(), snapshots[static_cast<std::size_t>(i)]));
    }
    CHECK(!engine.undo());

    // Redo all 9 actions forward again.
    for (int i = 1; i <= 9; ++i) {
        CHECK(engine.redo());
        CHECK_EQ(engine.verifyIntegrity(), std::string(""));
        CHECK(statesEqual(engine.getGameState(), snapshots[static_cast<std::size_t>(i)]));
    }
    CHECK(!engine.redo());
}

TEST_CASE("New valid move after undo clears redo history; invalid moves do not touch history") {
    GameEngine engine;
    std::vector<std::vector<Card>> foundations(4);
    std::vector<std::vector<Card>> tableau(7);
    tableau[0] = {Card(Suit::Hearts, kAce, true)};
    tableau[1] = {Card(Suit::Spades, kAce, true)};
    CHECK(engine.loadCustomLayout(fillStock({}, foundations, tableau), {}, foundations, tableau));

    CHECK(engine.moveToFoundation(PileId{PileType::Tableau, 0}));
    CHECK(engine.undo());
    CHECK(engine.canRedo());

    // Invalid move must not clear redo or change state.
    CHECK(!engine.moveCard(PileId{PileType::Tableau, 0}, PileId{PileType::Tableau, 1}));
    CHECK(engine.canRedo());
    CHECK_EQ(engine.moveCount(), 0);

    // A different valid move clears redo.
    CHECK(engine.moveToFoundation(PileId{PileType::Tableau, 1}));
    CHECK(!engine.canRedo());
    CHECK(engine.canUndo());
    CHECK_EQ(engine.verifyIntegrity(), std::string(""));
}
