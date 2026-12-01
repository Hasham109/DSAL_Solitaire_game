// GameEngine.h - single source of truth for Klondike Solitaire state and rules.
//
// Uses all five mandatory custom data structures:
//   1. Array/List  (Deck)           : 52-card deck, Fisher-Yates shuffle, deal
//   2. Queue       (Queue<Card>)    : stockpile (FIFO draw 1/3 & recycling)
//   3. Stack       (Stack<Card>,    : foundation piles, waste pile, CardStack
//                   Stack<Move>)      interface, and undo/redo history stacks
//   4. Linked List (LinkedList<Card>): tableau columns & O(1) run splicing
//   5. HashMap     (HashMap<K,V>)   : cardId -> CardLocation index AND
//                                     pileKey -> CardStack* registry
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "Card.h"
#include "CardStack.h"
#include "Deck.h"
#include "Foundation.h"
#include "GameState.h"
#include "HashMap.h"
#include "Move.h"
#include "Queue.h"
#include "Stack.h"
#include "Tableau.h"

namespace solitaire {

class GameEngine {
public:
    GameEngine();

    // ---- Lifecycle --------------------------------------------------------
    void initializeGame();
    void initializeGame(std::uint64_t seed);
    void newGame();
    void newGame(std::uint64_t seed);
    void restartGame();

    // Sets draw mode (1 or 3). Returns false if mode is invalid.
    bool setDrawMode(int mode);
    int drawMode() const { return drawMode_; }
    std::uint64_t currentSeed() const { return currentSeed_; }

    // ---- Gameplay actions (all atomic: invalid moves change nothing) ------
    // Draws 1 or 3 cards from stock to waste, or recycles waste to stock when
    // stock is empty and waste is non-empty.
    bool drawCard();

    // Moves a card (or valid face-up tableau run starting at `cardId`, or the
    // top card if `cardId < 0`) from `from` to `to`.
    bool moveCard(PileId from, PileId to, int cardId = -1);

    // Moves the top card of `from` (Tableau or Waste) to the first matching
    // foundation pile (or `preferredFoundation` if 0..3 and valid).
    bool moveToFoundation(PileId from, int preferredFoundation = -1);

    // Convenience: auto-move a card to its foundation if legal.
    bool autoMoveToFoundation(int cardId);

    // ---- Undo / Redo (backed by custom Stack<Move>) -----------------------
    bool undo();
    bool redo();
    bool canUndo() const { return !undoStack_.empty(); }
    bool canRedo() const { return !redoStack_.empty(); }

    // ---- Queries & Hints --------------------------------------------------
    GameState getGameState() const;
    bool checkWin() const;
    bool canAutoComplete() const;
    // Executes one step of auto-complete (lowest-rank legal foundation move,
    // or stock draw in Draw-1 when all cards are revealed).
    bool autoCompleteStep();
    std::vector<Hint> getHints() const;
    // Returns hints and applies a -5 point hint penalty (clamped >= 0) if a
    // hint is available, resetting the combo streak.
    std::vector<Hint> useHint();
    std::vector<PileId> getValidDestinations(PileId from, int cardId = -1) const;

    // HashMap-backed O(1) average lookup of any card's current location.
    bool lookupCard(int cardId, CardLocation& outLocation) const;

    // Verifies all 52 unique cards exist with zero duplicates/losses and that
    // the HashMap matches every pile. Returns empty string on success, or a
    // diagnostic message describing the first discrepancy.
    std::string verifyIntegrity() const;

    int moveCount() const { return moveCount_; }
    int score() const { return score_; }
    int streak() const { return goodMoveStreak_; }
    int recycleCount() const { return recycleCount_; }

    // ---- Test-only deterministic board setup ------------------------------
    // Loads a custom layout (must contain all 52 unique cards) so unit tests
    // can exercise specific rules and victory without relying on RNG luck.
    bool loadCustomLayout(const std::vector<Card>& stockFrontToBack,
                          const std::vector<Card>& wasteBottomToTop,
                          const std::vector<std::vector<Card>>& foundationsBottomToTop,
                          const std::vector<std::vector<Card>>& tableauBottomToTop);

private:
    void registerPiles();
    void clearBoard();
    void dealFromSeed(std::uint64_t seed);
    void rebuildCardIndex();
    void indexStackPile(PileType type, int pileIndex, const CardStack& pile);
    void indexStockPile();

    CardStack* findStackPile(PileId id);
    const CardStack* findStackPile(PileId id) const;
    static bool isValidPileId(PileId id);

    // Validation & execution helpers
    bool canMoveCard(PileId from, PileId to, int cardId, std::size_t& outStartIndex) const;
    void applyMove(const Move& m, bool isRedo);
    void revertMove(const Move& m);
    void commitMove(const Move& m);

    static int computeScoreDelta(PileId from, PileId to, bool flippedSource);
    static CardView toCardView(const Card& c);
    std::uint64_t nextAutoSeed();

    Deck deck_;
    Queue<Card> stock_;
    WastePile waste_;
    FoundationPile foundations_[kFoundationCount];
    TableauPile tableau_[kTableauCount];

    // Mandatory HashMap #1: cardId (0..51) -> CardLocation
    HashMap<int, CardLocation> cardIndex_;
    // Mandatory HashMap #2: PileId::key() -> CardStack* (quick pile lookup)
    HashMap<int, CardStack*> pileRegistry_;

    // Mandatory Stack-based undo/redo history
    Stack<Move> undoStack_;
    Stack<Move> redoStack_;

    std::uint64_t currentSeed_ = 1;
    std::uint64_t seedCounter_ = 0x5A17C0FFEE123456ULL;
    int drawMode_ = 1;
    int moveCount_ = 0;
    int score_ = 0;
    int goodMoveStreak_ = 0;
    int recycleCount_ = 0;
    int wasteVisibleCount_ = 0;
};

}  // namespace solitaire
