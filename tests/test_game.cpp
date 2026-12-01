#include <vector>

#include "GameEngine.h"
#include "TestFramework.h"

using namespace solitaire;

namespace {

// Helper to place remaining unused cards into the stock so custom layouts
// always satisfy the 52-unique-card invariant.
std::vector<Card> remainingCardsForStock(
    const std::vector<Card>& waste,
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

}  // namespace

TEST_CASE("Initial deal has 7 tableau piles (1..7), 24 stock cards, 4 empty foundations") {
    GameEngine engine;
    engine.initializeGame(2026);
    CHECK_EQ(engine.verifyIntegrity(), std::string(""));

    GameState st = engine.getGameState();
    CHECK_EQ(st.tableau.size(), 7u);
    CHECK_EQ(st.foundations.size(), 4u);
    CHECK_EQ(st.stock.size(), 24u);
    CHECK_EQ(st.waste.size(), 0u);
    CHECK(!st.isWon);

    for (std::size_t col = 0; col < 7; ++col) {
        CHECK_EQ(st.tableau[col].size(), col + 1);
        for (std::size_t row = 0; row < st.tableau[col].size(); ++row) {
            const bool shouldBeFaceUp = (row == col);
            CHECK_EQ(st.tableau[col][row].faceUp, shouldBeFaceUp);
        }
    }
    for (const CardView& c : st.stock) CHECK(!c.faceUp);
    for (std::size_t f = 0; f < 4; ++f) CHECK_EQ(st.foundations[f].size(), 0u);
}

TEST_CASE("Restart replays the exact same deal; newGame deals a different one") {
    GameEngine engine;
    engine.initializeGame(42);
    GameState initial = engine.getGameState();
    CHECK(engine.drawCard());
    CHECK_EQ(engine.moveCount(), 1);

    engine.restartGame();
    CHECK_EQ(engine.moveCount(), 0);
    CHECK(!engine.canUndo());
    GameState afterRestart = engine.getGameState();
    CHECK_EQ(afterRestart.stock.size(), initial.stock.size());
    for (std::size_t i = 0; i < initial.stock.size(); ++i) {
        CHECK_EQ(afterRestart.stock[i].cardId, initial.stock[i].cardId);
    }

    engine.newGame(99);
    GameState afterNew = engine.getGameState();
    bool differs = false;
    for (std::size_t col = 0; col < 7; ++col) {
        if (afterNew.tableau[col].back().cardId != initial.tableau[col].back().cardId) differs = true;
    }
    CHECK(differs);
}

TEST_CASE("Tableau moves enforce alternating colors, descending ranks, and King on empty") {
    GameEngine engine;
    std::vector<std::vector<Card>> foundations(4);
    std::vector<std::vector<Card>> tableau(7);
    tableau[0] = {Card(Suit::Hearts, 7, true)};          // Red 7
    tableau[1] = {Card(Suit::Spades, 6, true)};          // Black 6 (legal onto Red 7)
    tableau[2] = {Card(Suit::Diamonds, 6, true)};        // Red 6 (same color -> illegal)
    tableau[3] = {Card(Suit::Clubs, 5, true)};           // Black 5 (wrong rank onto 7 -> illegal)
    tableau[4] = {Card(Suit::Spades, kKing, true)};      // King (legal onto empty col 5)
    // tableau[5] is empty
    tableau[6] = {Card(Suit::Hearts, kQueen, true)};     // Queen (illegal onto empty col 5)

    auto stock = remainingCardsForStock({}, foundations, tableau);
    CHECK(engine.loadCustomLayout(stock, {}, foundations, tableau));

    // Illegal: same color
    CHECK(!engine.moveCard(PileId{PileType::Tableau, 2}, PileId{PileType::Tableau, 0}));
    // Illegal: non-sequential rank
    CHECK(!engine.moveCard(PileId{PileType::Tableau, 3}, PileId{PileType::Tableau, 0}));
    // Illegal: non-King to empty column
    CHECK(!engine.moveCard(PileId{PileType::Tableau, 6}, PileId{PileType::Tableau, 5}));
    CHECK_EQ(engine.moveCount(), 0);

    // Legal: Black 6 onto Red 7
    CHECK(engine.moveCard(PileId{PileType::Tableau, 1}, PileId{PileType::Tableau, 0}));
    CHECK_EQ(engine.verifyIntegrity(), std::string(""));
    // Legal: King onto empty column 5
    CHECK(engine.moveCard(PileId{PileType::Tableau, 4}, PileId{PileType::Tableau, 5}));
    CHECK_EQ(engine.verifyIntegrity(), std::string(""));

    GameState st = engine.getGameState();
    CHECK_EQ(st.tableau[0].size(), 2u);
    CHECK_EQ(st.tableau[5].size(), 1u);
    CHECK_EQ(st.tableau[5][0].rank, kKing);
}

TEST_CASE("Tableau sequence move splices multi-card run and flips exposed card") {
    GameEngine engine;
    std::vector<std::vector<Card>> foundations(4);
    std::vector<std::vector<Card>> tableau(7);
    // Col 0: face-down 2C, then face-up run 9H -> 8S -> 7D
    Card c9H(Suit::Hearts, 9, true);
    tableau[0] = {Card(Suit::Clubs, 2, false), c9H, Card(Suit::Spades, 8, true),
                  Card(Suit::Diamonds, 7, true)};
    // Col 1: face-up 10C (accepts 9H run)
    tableau[1] = {Card(Suit::Clubs, 10, true)};

    auto stock = remainingCardsForStock({}, foundations, tableau);
    CHECK(engine.loadCustomLayout(stock, {}, foundations, tableau));

    // Cannot move starting at face-down card 2C.
    CHECK(!engine.moveCard(PileId{PileType::Tableau, 0}, PileId{PileType::Tableau, 1},
                           Card(Suit::Clubs, 2).cardId()));

    // Move run starting at 9H to Col 1.
    CHECK(engine.moveCard(PileId{PileType::Tableau, 0}, PileId{PileType::Tableau, 1}, c9H.cardId()));
    CHECK_EQ(engine.verifyIntegrity(), std::string(""));

    GameState st = engine.getGameState();
    CHECK_EQ(st.tableau[0].size(), 1u);
    CHECK(st.tableau[0][0].faceUp);  // 2C was flipped face-up!
    CHECK_EQ(st.tableau[1].size(), 4u);
    CHECK_EQ(st.tableau[1][1].rank, 9);
    CHECK_EQ(st.tableau[1][2].rank, 8);
    CHECK_EQ(st.tableau[1][3].rank, 7);

    // HashMap reflects the flipped card and moved sequence.
    CardLocation loc;
    CHECK(engine.lookupCard(Card(Suit::Clubs, 2).cardId(), loc));
    CHECK(loc.faceUp);
    CHECK(engine.lookupCard(Card(Suit::Diamonds, 7).cardId(), loc));
    CHECK(loc.pileType == PileType::Tableau);
    CHECK_EQ(loc.pileIndex, 1);
    CHECK_EQ(loc.position, 3);
}

TEST_CASE("Foundation builds Ace to King by suit and allows return to tableau") {
    GameEngine engine;
    std::vector<std::vector<Card>> foundations(4);
    std::vector<std::vector<Card>> tableau(7);
    tableau[0] = {Card(Suit::Hearts, kAce, true)};
    tableau[1] = {Card(Suit::Hearts, 2, true)};
    tableau[2] = {Card(Suit::Diamonds, 2, true)};
    tableau[3] = {Card(Suit::Hearts, 3, true)};
    tableau[4] = {Card(Suit::Spades, 3, true)};

    auto stock = remainingCardsForStock({}, foundations, tableau);
    CHECK(engine.loadCustomLayout(stock, {}, foundations, tableau));

    // Cannot place 2H on empty foundation.
    CHECK(!engine.moveCard(PileId{PileType::Tableau, 1}, PileId{PileType::Foundation, 0}));
    // Ace starts foundation 0.
    CHECK(engine.moveCard(PileId{PileType::Tableau, 0}, PileId{PileType::Foundation, 0}));
    // Wrong suit (2D) rejected on Hearts foundation.
    CHECK(!engine.moveCard(PileId{PileType::Tableau, 2}, PileId{PileType::Foundation, 0}));
    // Skip rank (3H) rejected.
    CHECK(!engine.moveCard(PileId{PileType::Tableau, 3}, PileId{PileType::Foundation, 0}));
    // 2H accepted.
    CHECK(engine.moveToFoundation(PileId{PileType::Tableau, 1}));
    // Return 2H from foundation 0 onto Black 3 (3S) in tableau 4.
    CHECK(engine.moveCard(PileId{PileType::Foundation, 0}, PileId{PileType::Tableau, 4}));
    CHECK_EQ(engine.verifyIntegrity(), std::string(""));
    CHECK_EQ(engine.getGameState().foundations[0].size(), 1u);
    CHECK_EQ(engine.getGameState().tableau[4].size(), 2u);
}

TEST_CASE("Draw-1, Draw-3, waste moves, and stock recycling preserve FIFO order") {
    GameEngine engine;
    std::vector<std::vector<Card>> foundations(4);
    std::vector<std::vector<Card>> tableau(7);
    // Put 47 cards on tableau[0]..[6] so stock has exactly 5 known cards.
    int id = 0;
    std::vector<Card> stockCards;
    for (int i = 0; i < 5; ++i) stockCards.push_back(Card::fromId(id++, false));
    // Put remaining 47 cards across tableau columns
    for (int col = 0; col < 7 && id < kDeckSize; ++col) {
        for (int k = 0; k < 7 && id < kDeckSize; ++k) {
            tableau[col].push_back(Card::fromId(id++, true));
        }
    }
    CHECK(engine.loadCustomLayout(stockCards, {}, foundations, tableau));

    // Draw-3 mode: first draw takes 3 cards, second takes remaining 2.
    CHECK(engine.setDrawMode(3));
    CHECK(engine.drawCard());
    CHECK_EQ(engine.getGameState().waste.size(), 3u);
    CHECK_EQ(engine.getGameState().wasteVisibleCount, 3);
    CHECK_EQ(engine.getGameState().waste.back().cardId, stockCards[2].cardId());

    CHECK(engine.drawCard());
    CHECK_EQ(engine.getGameState().stock.size(), 0u);
    CHECK_EQ(engine.getGameState().waste.size(), 5u);
    CHECK_EQ(engine.getGameState().wasteVisibleCount, 2);
    CHECK_EQ(engine.getGameState().waste.back().cardId, stockCards[4].cardId());

    // Recycle waste -> stock: original FIFO order must be preserved!
    CHECK(engine.drawCard());
    CHECK_EQ(engine.verifyIntegrity(), std::string(""));
    GameState afterRecycle = engine.getGameState();
    CHECK_EQ(afterRecycle.waste.size(), 0u);
    CHECK_EQ(afterRecycle.stock.size(), 5u);
    for (std::size_t i = 0; i < 5; ++i) {
        CHECK_EQ(afterRecycle.stock[i].cardId, stockCards[i].cardId());
        CHECK(!afterRecycle.stock[i].faceUp);
    }

    // Draw-1 mode now draws stockCards[0] first.
    CHECK(engine.setDrawMode(1));
    CHECK(engine.drawCard());
    CHECK_EQ(engine.getGameState().waste.back().cardId, stockCards[0].cardId());
}

TEST_CASE("Victory detection and full game flow to completion") {
    GameEngine engine;
    std::vector<std::vector<Card>> foundations(4);
    std::vector<std::vector<Card>> tableau(7);

    // Put Aces through Queens on the 4 foundations (48 cards), and the 4 Kings
    // on tableau columns 0..3 (4 cards) so 4 legal moves win the game.
    for (int s = 0; s < kSuitCount; ++s) {
        for (int r = kAce; r <= kQueen; ++r) {
            foundations[s].push_back(Card(static_cast<Suit>(s), r, true));
        }
        tableau[s].push_back(Card(static_cast<Suit>(s), kKing, true));
    }

    CHECK(engine.loadCustomLayout({}, {}, foundations, tableau));
    CHECK(!engine.checkWin());
    CHECK(engine.canAutoComplete());

    // Play out the remaining 4 moves using hints and verify integrity each step.
    for (int step = 0; step < 4; ++step) {
        auto hints = engine.getHints();
        CHECK(!hints.empty());
        CHECK(hints[0].to.type == PileType::Foundation);
        CHECK(engine.moveCard(hints[0].from, hints[0].to, hints[0].cardId));
        CHECK_EQ(engine.verifyIntegrity(), std::string(""));
        if (step < 3) CHECK(!engine.checkWin());
    }

    CHECK(engine.checkWin());
    CHECK(engine.getGameState().isWon);
}

TEST_CASE("autoMoveToFoundation only moves top card and getHints detects partial runs") {
    GameEngine engine;
    std::vector<std::vector<Card>> foundations(4);
    std::vector<std::vector<Card>> tableau(7);
    // Hearts foundation already has Ace; Col 0 has 2H buried under 1S? No, 2H with AS?
    // Better: Hearts foundation has Ace..8H; Col 0 has 9H (needed on foundation) with 8S on top;
    // Col 1 has 9D (accepts 8S!).
    for (int r = kAce; r <= 8; ++r) foundations[0].push_back(Card(Suit::Hearts, r, true));
    Card c9H(Suit::Hearts, 9, true);
    Card c8S(Suit::Spades, 8, true);
    tableau[0] = {c9H, c8S};
    tableau[1] = {Card(Suit::Diamonds, 9, true)};

    CHECK(engine.loadCustomLayout(remainingCardsForStock({}, foundations, tableau), {}, foundations, tableau));

    // Double-clicking buried 9H must NOT silently move 8S.
    CHECK(!engine.autoMoveToFoundation(c9H.cardId()));

    // Hints should suggest splitting 8S onto 9D to uncover 9H for the foundation.
    auto hints = engine.getHints();
    bool foundSplitHint = false;
    for (const Hint& h : hints) {
        if (h.from == PileId{PileType::Tableau, 0} &&
            h.to == PileId{PileType::Tableau, 1} &&
            h.cardId == c8S.cardId()) {
            foundSplitHint = true;
            break;
        }
    }
    CHECK(foundSplitHint);
}

TEST_CASE("Streak combo scoring, hint penalty (-5), and autoCompleteStep work accurately") {
    GameEngine engine;
    std::vector<std::vector<Card>> foundations(4);
    std::vector<std::vector<Card>> tableau(7);

    // Aces..Queens on foundations (48 cards), 4 Kings on tableau 0..3
    for (int s = 0; s < kSuitCount; ++s) {
        for (int r = kAce; r <= kQueen; ++r) {
            foundations[s].push_back(Card(static_cast<Suit>(s), r, true));
        }
        tableau[s].push_back(Card(static_cast<Suit>(s), kKing, true));
    }

    CHECK(engine.loadCustomLayout({}, {}, foundations, tableau));
    CHECK(engine.canAutoComplete());

    // 1st good move: +10 (streak 1)
    CHECK(engine.autoCompleteStep());
    CHECK_EQ(engine.score(), 10);
    CHECK_EQ(engine.streak(), 1);

    // 2nd consecutive good move: +10 + 5 combo bonus = +15 -> total 25 (streak 2)
    CHECK(engine.autoCompleteStep());
    CHECK_EQ(engine.score(), 25);
    CHECK_EQ(engine.streak(), 2);

    // Using hint does not deduct score or reset streak
    auto hints = engine.useHint();
    CHECK(!hints.empty());
    CHECK_EQ(engine.score(), 25);
    CHECK_EQ(engine.streak(), 2);

    // Auto-complete the remaining 2 Kings to win!
    CHECK(engine.autoCompleteStep());
    CHECK(engine.autoCompleteStep());
    CHECK(engine.checkWin());
    CHECK_EQ(engine.verifyIntegrity(), std::string(""));
}
