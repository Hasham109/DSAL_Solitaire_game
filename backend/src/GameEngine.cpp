#include "GameEngine.h"

#include <algorithm>
#include <chrono>
#include <sstream>

namespace solitaire {

namespace {

int clampScoreDelta(int currentScore, int rawDelta) {
    const int next = currentScore + rawDelta;
    return (next < 0) ? -currentScore : rawDelta;
}

}  // namespace

GameEngine::GameEngine() : cardIndex_(64), pileRegistry_(16) {
    registerPiles();
    initializeGame(1);
}

void GameEngine::registerPiles() {
    pileRegistry_.clear();
    pileRegistry_.put(PileId{PileType::Waste, 0}.key(), &waste_);
    for (int i = 0; i < kFoundationCount; ++i) {
        pileRegistry_.put(PileId{PileType::Foundation, i}.key(), &foundations_[i]);
    }
    for (int i = 0; i < kTableauCount; ++i) {
        pileRegistry_.put(PileId{PileType::Tableau, i}.key(), &tableau_[i]);
    }
}

void GameEngine::clearBoard() {
    stock_.clear();
    waste_.clear();
    for (int i = 0; i < kFoundationCount; ++i) foundations_[i].clear();
    for (int i = 0; i < kTableauCount; ++i) tableau_[i].clear();
    cardIndex_.clear();
    undoStack_.clear();
    redoStack_.clear();
    moveCount_ = 0;
    score_ = 0;
    goodMoveStreak_ = 0;
    recycleCount_ = 0;
    wasteVisibleCount_ = 0;
}

std::uint64_t GameEngine::nextAutoSeed() {
    const auto now = static_cast<std::uint64_t>(
        std::chrono::high_resolution_clock::now().time_since_epoch().count());
    SplitMix64 mix(now ^ seedCounter_);
    seedCounter_ = mix.next();
    return seedCounter_ == 0 ? 1 : seedCounter_;
}

void GameEngine::initializeGame() {
    initializeGame(nextAutoSeed());
}

void GameEngine::initializeGame(std::uint64_t seed) {
    dealFromSeed(seed);
}

void GameEngine::newGame() {
    dealFromSeed(nextAutoSeed());
}

void GameEngine::newGame(std::uint64_t seed) {
    dealFromSeed(seed);
}

void GameEngine::restartGame() {
    dealFromSeed(currentSeed_);
}

bool GameEngine::setDrawMode(int mode) {
    if (mode != 1 && mode != 3) return false;
    if (drawMode_ == mode) return true;
    drawMode_ = mode;
    if (wasteVisibleCount_ > drawMode_) {
        wasteVisibleCount_ = drawMode_;
    }
    return true;
}

void GameEngine::dealFromSeed(std::uint64_t seed) {
    currentSeed_ = seed;
    clearBoard();
    deck_.shuffle(seed);

    int cursor = 0;
    // Standard Klondike deal: 7 tableau columns of sizes 1..7 (28 cards total).
    // Only the last (top) card of each column is face-up.
    for (int col = 0; col < kTableauCount; ++col) {
        for (int row = 0; row <= col; ++row) {
            Card c = deck_.at(cursor++);
            c.setFaceUp(row == col);
            tableau_[col].push(c);
        }
    }

    // Remaining 24 cards enter the FIFO stockpile face-down.
    while (cursor < Deck::size()) {
        Card c = deck_.at(cursor++);
        c.setFaceUp(false);
        stock_.enqueue(c);
    }

    rebuildCardIndex();
}

void GameEngine::rebuildCardIndex() {
    cardIndex_.clear();
    indexStockPile();
    indexStackPile(PileType::Waste, 0, waste_);
    for (int i = 0; i < kFoundationCount; ++i) {
        indexStackPile(PileType::Foundation, i, foundations_[i]);
    }
    for (int i = 0; i < kTableauCount; ++i) {
        indexStackPile(PileType::Tableau, i, tableau_[i]);
    }
}

void GameEngine::indexStockPile() {
    stock_.forEach([this](const Card& c, std::size_t pos) {
        cardIndex_.put(c.cardId(),
                       CardLocation{PileType::Stock, 0, static_cast<int>(pos), c.isFaceUp()});
    });
}

void GameEngine::indexStackPile(PileType type, int pileIndex, const CardStack& pile) {
    for (std::size_t i = 0; i < pile.size(); ++i) {
        const Card& c = pile.cardAt(i);
        cardIndex_.put(c.cardId(),
                       CardLocation{type, pileIndex, static_cast<int>(i), c.isFaceUp()});
    }
}

bool GameEngine::isValidPileId(PileId id) {
    switch (id.type) {
        case PileType::Stock: return id.index == 0;
        case PileType::Waste: return id.index == 0;
        case PileType::Foundation: return id.index >= 0 && id.index < kFoundationCount;
        case PileType::Tableau: return id.index >= 0 && id.index < kTableauCount;
    }
    return false;
}

CardStack* GameEngine::findStackPile(PileId id) {
    if (!isValidPileId(id) || id.type == PileType::Stock) return nullptr;
    CardStack** found = pileRegistry_.find(id.key());
    return found ? *found : nullptr;
}

const CardStack* GameEngine::findStackPile(PileId id) const {
    if (!isValidPileId(id) || id.type == PileType::Stock) return nullptr;
    CardStack* const* found = pileRegistry_.find(id.key());
    return found ? *found : nullptr;
}

bool GameEngine::drawCard() {
    if (!stock_.empty()) {
        const int toDraw = static_cast<int>(
            std::min<std::size_t>(static_cast<std::size_t>(drawMode_), stock_.size()));
        Move m;
        m.type = MoveType::DrawFromStock;
        m.from = PileId{PileType::Stock, 0};
        m.to = PileId{PileType::Waste, 0};
        m.cardCount = toDraw;
        m.previousWasteVisible = wasteVisibleCount_;
        m.previousRecycleCount = recycleCount_;
        m.previousStreak = goodMoveStreak_;
        m.scoreDelta = 0;

        for (int i = 0; i < toDraw; ++i) {
            Card c = stock_.dequeue();
            c.setFaceUp(true);
            m.movedCardIds.push_back(c.cardId());
            waste_.push(c);
        }

        wasteVisibleCount_ = toDraw;
        indexStockPile();
        indexStackPile(PileType::Waste, 0, waste_);
        commitMove(m);
        return true;
    }

    // Stock is empty: recycle waste back into stock preserving original order.
    if (waste_.isEmpty()) return false;

    Move m;
    m.type = MoveType::RecycleStock;
    m.from = PileId{PileType::Waste, 0};
    m.to = PileId{PileType::Stock, 0};
    m.cardCount = static_cast<int>(waste_.size());
    m.previousWasteVisible = wasteVisibleCount_;
    m.previousRecycleCount = recycleCount_;
    m.previousStreak = goodMoveStreak_;

    // Standard Klondike recycle penalty (Draw-1: -100 after 1st pass; Draw-3: -20 after 3rd pass).
    const int penaltyThreshold = (drawMode_ == 1) ? 1 : 3;
    const int rawPenalty = (recycleCount_ + 1 >= penaltyThreshold)
                               ? ((drawMode_ == 1) ? -100 : -20)
                               : 0;
    m.scoreDelta = clampScoreDelta(score_, rawPenalty);

    // Pop waste into a temporary stack so bottom-of-waste becomes top-of-temp,
    // then enqueue into stock_ so the earliest drawn card is drawn first again.
    Stack<Card> reversed;
    while (!waste_.isEmpty()) {
        reversed.push(waste_.pop());
    }
    while (!reversed.isEmpty()) {
        Card c = reversed.pop();
        m.movedCardIds.push_back(c.cardId());
        c.setFaceUp(false);
        stock_.enqueue(c);
    }

    wasteVisibleCount_ = 0;
    ++recycleCount_;
    goodMoveStreak_ = 0;
    score_ += m.scoreDelta;
    indexStockPile();
    commitMove(m);
    return true;
}

bool GameEngine::canMoveCard(PileId from, PileId to, int cardId, std::size_t& outStartIndex) const {
    if (!isValidPileId(from) || !isValidPileId(to) || from == to) return false;
    if (from.type == PileType::Stock) return false;
    if (to.type == PileType::Stock || to.type == PileType::Waste) return false;

    const CardStack* src = findStackPile(from);
    if (!src || src->isEmpty()) return false;

    // Determine which card(s) are being moved from `from`.
    if (from.type == PileType::Tableau) {
        const TableauPile& tab = tableau_[from.index];
        if (cardId < 0) {
            outStartIndex = tab.size() - 1;
        } else {
            const long long idx = tab.indexOf(cardId);
            if (idx == LinkedList<Card>::npos) return false;
            outStartIndex = static_cast<std::size_t>(idx);
        }
        if (!tab.isMovableRun(outStartIndex)) return false;

        // Only a single top card can move to a foundation.
        if (to.type == PileType::Foundation && outStartIndex != tab.size() - 1) return false;

        const Card& lead = tab.cardAt(outStartIndex);
        if (to.type == PileType::Tableau) return tableau_[to.index].canAccept(lead);
        if (to.type == PileType::Foundation) return foundations_[to.index].canAccept(lead);
        return false;
    }

    // Source is Waste or Foundation: only the top card can move.
    const Card& topCard = src->peek();
    if (cardId >= 0 && topCard.cardId() != cardId) return false;
    outStartIndex = src->size() - 1;

    if (to.type == PileType::Tableau) return tableau_[to.index].canAccept(topCard);
    if (to.type == PileType::Foundation) {
        if (from.type == PileType::Foundation) return false;  // foundation->foundation is a no-op
        return foundations_[to.index].canAccept(topCard);
    }
    return false;
}

int GameEngine::computeScoreDelta(PileId from, PileId to, bool flippedSource) {
    int delta = 0;
    if (from.type == PileType::Waste && to.type == PileType::Tableau) delta += 5;
    else if (from.type == PileType::Waste && to.type == PileType::Foundation) delta += 10;
    else if (from.type == PileType::Tableau && to.type == PileType::Foundation) delta += 10;
    else if (from.type == PileType::Foundation && to.type == PileType::Tableau) delta -= 15;
    if (flippedSource) delta += 5;
    return delta;
}

bool GameEngine::moveCard(PileId from, PileId to, int cardId) {
    std::size_t startIndex = 0;
    if (!canMoveCard(from, to, cardId, startIndex)) return false;

    Move m;
    m.type = MoveType::MoveCards;
    m.from = from;
    m.to = to;
    m.previousWasteVisible = wasteVisibleCount_;
    m.previousRecycleCount = recycleCount_;
    m.previousStreak = goodMoveStreak_;

    if (from.type == PileType::Tableau && to.type == PileType::Tableau) {
        // O(1) linked-list splice of the face-up run.
        LinkedList<Card> run = tableau_[from.index].detachRun(startIndex);
        m.cardCount = static_cast<int>(run.size());
        run.traverse([&m](const Card& c, std::size_t) { m.movedCardIds.push_back(c.cardId()); });
        tableau_[to.index].attachRun(std::move(run));
    } else {
        CardStack* src = findStackPile(from);
        CardStack* dst = findStackPile(to);
        Card moved = src->pop();
        m.cardCount = 1;
        m.movedCardIds.push_back(moved.cardId());
        dst->push(moved);
    }

    if (from.type == PileType::Waste) {
        if (waste_.isEmpty()) {
            wasteVisibleCount_ = 0;
        } else if (wasteVisibleCount_ > 1) {
            --wasteVisibleCount_;
        } else {
            wasteVisibleCount_ = 1;
        }
    }

    // Flip newly exposed face-down tableau card.
    if (from.type == PileType::Tableau && !tableau_[from.index].isEmpty() &&
        !tableau_[from.index].peek().isFaceUp()) {
        tableau_[from.index].setTopFaceUp(true);
        m.flippedSourceCard = true;
    }

    const int baseDelta = computeScoreDelta(from, to, m.flippedSourceCard);
    int rawDelta = baseDelta;
    if (baseDelta > 0) {
        ++goodMoveStreak_;
        if (goodMoveStreak_ >= 2) {
            const int streakBonus = std::min((goodMoveStreak_ - 1) * 5, 25);
            rawDelta += streakBonus;
        }
    } else if (baseDelta < 0) {
        goodMoveStreak_ = 0;
    }

    m.scoreDelta = clampScoreDelta(score_, rawDelta);
    score_ += m.scoreDelta;

    // Resynchronise the HashMap for both touched piles.
    indexStackPile(from.type, from.index, *findStackPile(from));
    indexStackPile(to.type, to.index, *findStackPile(to));

    commitMove(m);
    return true;
}

bool GameEngine::moveToFoundation(PileId from, int preferredFoundation) {
    if (!isValidPileId(from)) return false;
    if (from.type != PileType::Tableau && from.type != PileType::Waste) return false;
    const CardStack* src = findStackPile(from);
    if (!src || src->isEmpty()) return false;

    if (preferredFoundation >= 0 && preferredFoundation < kFoundationCount) {
        if (moveCard(from, PileId{PileType::Foundation, preferredFoundation})) return true;
    }
    for (int f = 0; f < kFoundationCount; ++f) {
        if (f == preferredFoundation) continue;
        if (moveCard(from, PileId{PileType::Foundation, f})) return true;
    }
    return false;
}

bool GameEngine::autoMoveToFoundation(int cardId) {
    CardLocation loc;
    if (!lookupCard(cardId, loc)) return false;
    if (loc.pileType != PileType::Tableau && loc.pileType != PileType::Waste) return false;
    const CardStack* src = findStackPile(PileId{loc.pileType, loc.pileIndex});
    if (!src || src->isEmpty() || src->peek().cardId() != cardId) return false;
    return moveToFoundation(PileId{loc.pileType, loc.pileIndex});
}

void GameEngine::commitMove(const Move& m) {
    undoStack_.push(m);
    redoStack_.clear();
    ++moveCount_;
}

void GameEngine::revertMove(const Move& m) {
    if (m.type == MoveType::DrawFromStock) {
        // Pop the drawn cards from waste into a temp stack, then prepend to stock_.
        Stack<Card> batch;
        for (int i = 0; i < m.cardCount; ++i) {
            Card c = waste_.pop();
            c.setFaceUp(false);
            batch.push(c);
        }
        Queue<Card> rebuilt;
        while (!batch.empty()) rebuilt.enqueue(batch.pop());
        while (!stock_.empty()) rebuilt.enqueue(stock_.dequeue());
        stock_ = std::move(rebuilt);

        wasteVisibleCount_ = m.previousWasteVisible;
        indexStockPile();
        indexStackPile(PileType::Waste, 0, waste_);
    } else if (m.type == MoveType::RecycleStock) {
        // Dequeue front-to-back from stock_ and push face-up onto waste_.
        while (!stock_.empty()) {
            Card c = stock_.dequeue();
            c.setFaceUp(true);
            waste_.push(c);
        }
        wasteVisibleCount_ = m.previousWasteVisible;
        recycleCount_ = m.previousRecycleCount;
        indexStackPile(PileType::Waste, 0, waste_);
    } else {
        // MoveCards: un-flip source card first if it was flipped by this move.
        if (m.flippedSourceCard && m.from.type == PileType::Tableau &&
            !tableau_[m.from.index].isEmpty()) {
            tableau_[m.from.index].setTopFaceUp(false);
        }

        if (m.from.type == PileType::Tableau && m.to.type == PileType::Tableau) {
            TableauPile& dst = tableau_[m.to.index];
            const std::size_t cutIndex = dst.size() - static_cast<std::size_t>(m.cardCount);
            LinkedList<Card> run = dst.detachRun(cutIndex);
            tableau_[m.from.index].attachRun(std::move(run));
        } else {
            CardStack* src = findStackPile(m.from);
            CardStack* dst = findStackPile(m.to);
            src->push(dst->pop());
        }

        wasteVisibleCount_ = m.previousWasteVisible;
        indexStackPile(m.from.type, m.from.index, *findStackPile(m.from));
        indexStackPile(m.to.type, m.to.index, *findStackPile(m.to));
    }

    score_ -= m.scoreDelta;
    goodMoveStreak_ = m.previousStreak;
    --moveCount_;
}

void GameEngine::applyMove(const Move& m, bool /*isRedo*/) {
    if (m.type == MoveType::DrawFromStock) {
        for (int i = 0; i < m.cardCount; ++i) {
            Card c = stock_.dequeue();
            c.setFaceUp(true);
            waste_.push(c);
        }
        wasteVisibleCount_ = m.cardCount;
        indexStockPile();
        indexStackPile(PileType::Waste, 0, waste_);
    } else if (m.type == MoveType::RecycleStock) {
        Stack<Card> reversed;
        while (!waste_.isEmpty()) reversed.push(waste_.pop());
        while (!reversed.isEmpty()) {
            Card c = reversed.pop();
            c.setFaceUp(false);
            stock_.enqueue(c);
        }
        wasteVisibleCount_ = 0;
        ++recycleCount_;
        goodMoveStreak_ = 0;
        indexStockPile();
    } else {
        if (m.from.type == PileType::Tableau && m.to.type == PileType::Tableau) {
            TableauPile& src = tableau_[m.from.index];
            const std::size_t cutIndex = src.size() - static_cast<std::size_t>(m.cardCount);
            LinkedList<Card> run = src.detachRun(cutIndex);
            tableau_[m.to.index].attachRun(std::move(run));
        } else {
            CardStack* src = findStackPile(m.from);
            CardStack* dst = findStackPile(m.to);
            dst->push(src->pop());
        }

        if (m.from.type == PileType::Waste) {
            if (waste_.isEmpty()) wasteVisibleCount_ = 0;
            else if (wasteVisibleCount_ > 1) --wasteVisibleCount_;
            else wasteVisibleCount_ = 1;
        }
        if (m.flippedSourceCard && m.from.type == PileType::Tableau &&
            !tableau_[m.from.index].isEmpty()) {
            tableau_[m.from.index].setTopFaceUp(true);
        }

        const int baseDelta = computeScoreDelta(m.from, m.to, m.flippedSourceCard);
        if (baseDelta > 0) ++goodMoveStreak_;
        else if (baseDelta < 0) goodMoveStreak_ = 0;

        indexStackPile(m.from.type, m.from.index, *findStackPile(m.from));
        indexStackPile(m.to.type, m.to.index, *findStackPile(m.to));
    }

    score_ += m.scoreDelta;
    ++moveCount_;
}

bool GameEngine::undo() {
    if (undoStack_.empty()) return false;
    Move m = undoStack_.pop();
    revertMove(m);
    redoStack_.push(m);
    return true;
}

bool GameEngine::redo() {
    if (redoStack_.empty()) return false;
    Move m = redoStack_.pop();
    applyMove(m, true);
    undoStack_.push(m);
    return true;
}

bool GameEngine::checkWin() const {
    int total = 0;
    for (int i = 0; i < kFoundationCount; ++i) {
        if (!foundations_[i].isComplete()) return false;
        total += static_cast<int>(foundations_[i].size());
    }
    return total == kDeckSize;
}

bool GameEngine::canAutoComplete() const {
    if (checkWin()) return false;
    // In Draw-3, require stock & waste empty; in Draw-1, once all tableau cards
    // are face-up every remaining card can be cycled and stacked onto foundations.
    if (drawMode_ != 1 && (!stock_.empty() || !waste_.isEmpty())) return false;
    for (int col = 0; col < kTableauCount; ++col) {
        if (!tableau_[col].isEmpty() && tableau_[col].firstFaceUpIndex() != 0) return false;
    }
    return true;
}

bool GameEngine::autoCompleteStep() {
    if (!canAutoComplete()) return false;

    // 1. Find the lowest-rank legal move to any foundation (Tableau or Waste).
    int bestRank = kKing + 1;
    PileId bestFrom{};
    int bestFoundation = -1;

    for (int col = 0; col < kTableauCount; ++col) {
        if (tableau_[col].isEmpty()) continue;
        const Card& top = tableau_[col].peek();
        if (top.rank() >= bestRank) continue;
        for (int f = 0; f < kFoundationCount; ++f) {
            if (foundations_[f].canAccept(top)) {
                bestRank = top.rank();
                bestFrom = PileId{PileType::Tableau, col};
                bestFoundation = f;
                break;
            }
        }
    }

    if (!waste_.isEmpty()) {
        const Card& top = waste_.peek();
        if (top.rank() < bestRank) {
            for (int f = 0; f < kFoundationCount; ++f) {
                if (foundations_[f].canAccept(top)) {
                    bestRank = top.rank();
                    bestFrom = PileId{PileType::Waste, 0};
                    bestFoundation = f;
                    break;
                }
            }
        }
    }

    if (bestFoundation >= 0) {
        return moveCard(bestFrom, PileId{PileType::Foundation, bestFoundation});
    }

    // 2. Otherwise (in Draw-1 with cards still in stock/waste), draw/recycle once.
    if (!stock_.empty() || !waste_.isEmpty()) {
        return drawCard();
    }
    return false;
}

std::vector<Hint> GameEngine::useHint() {
    return getHints();
}

std::vector<PileId> GameEngine::getValidDestinations(PileId from, int cardId) const {
    std::vector<PileId> dests;
    std::size_t dummy = 0;
    for (int f = 0; f < kFoundationCount; ++f) {
        PileId target{PileType::Foundation, f};
        if (canMoveCard(from, target, cardId, dummy)) dests.push_back(target);
    }
    for (int c = 0; c < kTableauCount; ++c) {
        PileId target{PileType::Tableau, c};
        if (canMoveCard(from, target, cardId, dummy)) dests.push_back(target);
    }
    return dests;
}

std::vector<Hint> GameEngine::getHints() const {
    std::vector<Hint> hints;
    std::size_t dummy = 0;

    // 1. Tableau -> Foundation (highest priority, especially Aces/2s)
    for (int col = 0; col < kTableauCount; ++col) {
        if (tableau_[col].isEmpty()) continue;
        const Card& top = tableau_[col].peek();
        for (int f = 0; f < kFoundationCount; ++f) {
            PileId from{PileType::Tableau, col};
            PileId to{PileType::Foundation, f};
            if (canMoveCard(from, to, top.cardId(), dummy)) {
                hints.push_back(Hint{from, to, top.cardId(), 1, 100 - top.rank()});
                break;  // one matching foundation is enough
            }
        }
    }

    // 2. Waste -> Foundation
    if (!waste_.isEmpty()) {
        const Card& top = waste_.peek();
        for (int f = 0; f < kFoundationCount; ++f) {
            PileId from{PileType::Waste, 0};
            PileId to{PileType::Foundation, f};
            if (canMoveCard(from, to, top.cardId(), dummy)) {
                hints.push_back(Hint{from, to, top.cardId(), 1, 95 - top.rank()});
                break;
            }
        }
    }

    // 3. Tableau -> Tableau:
    //    (a) Full face-up run moves (uncovering a face-down card or freeing a column)
    //    (b) Partial run moves that uncover a card immediately playable to a foundation
    for (int col = 0; col < kTableauCount; ++col) {
        const TableauPile& src = tableau_[col];
        if (src.isEmpty()) continue;
        const std::size_t firstUp = src.firstFaceUpIndex();
        if (firstUp >= src.size()) continue;

        for (std::size_t start = firstUp; start < src.size(); ++start) {
            const Card& lead = src.cardAt(start);
            const bool isFullRun = (start == firstUp);
            bool uncoversFoundationCard = false;
            if (!isFullRun) {
                const Card& beneath = src.cardAt(start - 1);
                for (int f = 0; f < kFoundationCount; ++f) {
                    if (foundations_[f].canAccept(beneath)) {
                        uncoversFoundationCard = true;
                        break;
                    }
                }
                if (!uncoversFoundationCard) continue;
            }

            const bool uncoversFaceDown = (isFullRun && firstUp > 0);
            for (int dstCol = 0; dstCol < kTableauCount; ++dstCol) {
                if (dstCol == col) continue;
                // Avoid pointless King-on-empty -> empty-column shuffle.
                if (start == 0 && lead.rank() == kKing && tableau_[dstCol].isEmpty()) continue;
                // Avoid moving a face-up run onto an equivalent parent rank if it uncovers nothing.
                if (isFullRun && !uncoversFaceDown && start == 0 && !tableau_[dstCol].isEmpty()) {
                    // Moving a bottom-of-column non-King frees an empty column for a King.
                }
                PileId from{PileType::Tableau, col};
                PileId to{PileType::Tableau, dstCol};
                if (canMoveCard(from, to, lead.cardId(), dummy)) {
                    const int prio = uncoversFoundationCard ? 85 : (uncoversFaceDown ? 80 : 50);
                    hints.push_back(Hint{from, to, lead.cardId(),
                                         static_cast<int>(src.size() - start), prio});
                }
            }
        }
    }

    // 4. Waste -> Tableau
    if (!waste_.isEmpty()) {
        const Card& top = waste_.peek();
        for (int dstCol = 0; dstCol < kTableauCount; ++dstCol) {
            PileId from{PileType::Waste, 0};
            PileId to{PileType::Tableau, dstCol};
            if (canMoveCard(from, to, top.cardId(), dummy)) {
                hints.push_back(Hint{from, to, top.cardId(), 1, 65});
            }
        }
    }

    // 5. Stock draw / recycle — only suggest if at least one card reachable in
    //    the stock/waste cycle can legally play onto a tableau or foundation.
    //    Otherwise return no hints so the UI can report "No moves left" instead
    //    of looping forever on the stockpile.
    if (!stock_.empty() || !waste_.isEmpty()) {
        auto canCardPlayAnywhere = [this](const Card& raw) -> bool {
            Card c = raw;
            c.setFaceUp(true);
            for (int f = 0; f < kFoundationCount; ++f) {
                if (foundations_[f].canAccept(c)) return true;
            }
            for (int col = 0; col < kTableauCount; ++col) {
                if (tableau_[col].canAccept(c)) return true;
            }
            return false;
        };

        // Build the ordered list of cards that will become top-of-waste across
        // the remainder of the current pass and one full recycled pass.
        std::vector<Card> remainingStock;
        stock_.forEach([&remainingStock](const Card& c, std::size_t) {
            remainingStock.push_back(c);
        });
        std::vector<Card> fullCycle;
        for (std::size_t i = 0; i < waste_.size(); ++i) fullCycle.push_back(waste_.cardAt(i));
        for (const Card& c : remainingStock) fullCycle.push_back(c);

        bool stockHasPlayable = false;
        const std::size_t step = static_cast<std::size_t>(drawMode_);
        // Check stops in remaining stock
        for (std::size_t i = 0; i < remainingStock.size() && !stockHasPlayable; i += step) {
            const std::size_t topIdx = std::min(i + step - 1, remainingStock.size() - 1);
            if (canCardPlayAnywhere(remainingStock[topIdx])) stockHasPlayable = true;
        }
        // Check stops in the next recycled pass
        for (std::size_t i = 0; i < fullCycle.size() && !stockHasPlayable; i += step) {
            const std::size_t topIdx = std::min(i + step - 1, fullCycle.size() - 1);
            if (canCardPlayAnywhere(fullCycle[topIdx])) stockHasPlayable = true;
        }

        if (stockHasPlayable) {
            hints.push_back(Hint{PileId{PileType::Stock, 0}, PileId{PileType::Waste, 0}, -1, 0, 10});
        }
    }

    std::sort(hints.begin(), hints.end(),
              [](const Hint& a, const Hint& b) { return a.priority > b.priority; });
    return hints;
}

bool GameEngine::lookupCard(int cardId, CardLocation& outLocation) const {
    const CardLocation* found = cardIndex_.find(cardId);
    if (!found) return false;
    outLocation = *found;
    return true;
}

CardView GameEngine::toCardView(const Card& c) {
    return CardView{c.cardId(), static_cast<int>(c.suit()), c.rank(),
                    static_cast<int>(c.color()), c.isFaceUp()};
}

GameState GameEngine::getGameState() const {
    GameState st;
    st.seed = currentSeed_;
    st.drawMode = drawMode_;
    st.moveCount = moveCount_;
    st.score = score_;
    st.streak = goodMoveStreak_;
    st.recycleCount = recycleCount_;
    st.wasteVisibleCount = wasteVisibleCount_;
    st.stockCount = static_cast<int>(stock_.size());
    st.isWon = checkWin();
    st.canUndo = canUndo();
    st.canRedo = canRedo();
    st.canAutoComplete = canAutoComplete();

    stock_.forEach([&st](const Card& c, std::size_t) { st.stock.push_back(toCardView(c)); });
    for (std::size_t i = 0; i < waste_.size(); ++i) {
        st.waste.push_back(toCardView(waste_.cardAt(i)));
    }

    st.foundations.resize(kFoundationCount);
    for (int f = 0; f < kFoundationCount; ++f) {
        for (std::size_t i = 0; i < foundations_[f].size(); ++i) {
            st.foundations[f].push_back(toCardView(foundations_[f].cardAt(i)));
        }
    }

    st.tableau.resize(kTableauCount);
    for (int col = 0; col < kTableauCount; ++col) {
        for (std::size_t i = 0; i < tableau_[col].size(); ++i) {
            st.tableau[col].push_back(toCardView(tableau_[col].cardAt(i)));
        }
    }

    return st;
}

std::string GameEngine::verifyIntegrity() const {
    bool seen[kDeckSize] = {};
    int total = 0;

    auto checkCard = [&](const Card& c, PileType expectedType, int expectedPile,
                         int expectedPos) -> std::string {
        if (!c.isValid()) return "Invalid card found on board";
        if (seen[c.cardId()]) {
            std::ostringstream os;
            os << "Duplicate card " << c.toString() << " (id=" << c.cardId() << ")";
            return os.str();
        }
        seen[c.cardId()] = true;
        ++total;

        const CardLocation* loc = cardIndex_.find(c.cardId());
        if (!loc) {
            std::ostringstream os;
            os << "Card " << c.toString() << " missing from HashMap";
            return os.str();
        }
        if (loc->pileType != expectedType || loc->pileIndex != expectedPile ||
            loc->position != expectedPos || loc->faceUp != c.isFaceUp()) {
            std::ostringstream os;
            os << "HashMap mismatch for card " << c.toString();
            return os.str();
        }
        return "";
    };

    std::string err;
    stock_.forEach([&](const Card& c, std::size_t pos) {
        if (err.empty()) err = checkCard(c, PileType::Stock, 0, static_cast<int>(pos));
    });
    if (!err.empty()) return err;

    for (std::size_t i = 0; i < waste_.size(); ++i) {
        err = checkCard(waste_.cardAt(i), PileType::Waste, 0, static_cast<int>(i));
        if (!err.empty()) return err;
    }
    for (int f = 0; f < kFoundationCount; ++f) {
        for (std::size_t i = 0; i < foundations_[f].size(); ++i) {
            err = checkCard(foundations_[f].cardAt(i), PileType::Foundation, f, static_cast<int>(i));
            if (!err.empty()) return err;
        }
    }
    for (int col = 0; col < kTableauCount; ++col) {
        for (std::size_t i = 0; i < tableau_[col].size(); ++i) {
            err = checkCard(tableau_[col].cardAt(i), PileType::Tableau, col, static_cast<int>(i));
            if (!err.empty()) return err;
        }
    }

    if (total != kDeckSize) {
        std::ostringstream os;
        os << "Expected 52 cards, found " << total;
        return os.str();
    }
    if (cardIndex_.size() != static_cast<std::size_t>(kDeckSize)) {
        return "HashMap size is not 52";
    }
    return "";
}

bool GameEngine::loadCustomLayout(
    const std::vector<Card>& stockFrontToBack,
    const std::vector<Card>& wasteBottomToTop,
    const std::vector<std::vector<Card>>& foundationsBottomToTop,
    const std::vector<std::vector<Card>>& tableauBottomToTop) {
    if (foundationsBottomToTop.size() != static_cast<std::size_t>(kFoundationCount) ||
        tableauBottomToTop.size() != static_cast<std::size_t>(kTableauCount)) {
        return false;
    }

    // Validate 52 unique cards before modifying state.
    bool seen[kDeckSize] = {};
    int total = 0;
    auto validateList = [&](const std::vector<Card>& list) -> bool {
        for (const Card& c : list) {
            if (!c.isValid() || seen[c.cardId()]) return false;
            seen[c.cardId()] = true;
            ++total;
        }
        return true;
    };
    if (!validateList(stockFrontToBack) || !validateList(wasteBottomToTop)) return false;
    for (const auto& f : foundationsBottomToTop) if (!validateList(f)) return false;
    for (const auto& t : tableauBottomToTop) if (!validateList(t)) return false;
    if (total != kDeckSize) return false;

    clearBoard();
    for (const Card& c : stockFrontToBack) stock_.enqueue(c);
    for (const Card& c : wasteBottomToTop) waste_.push(c);
    for (int f = 0; f < kFoundationCount; ++f) {
        for (const Card& c : foundationsBottomToTop[f]) foundations_[f].push(c);
    }
    for (int col = 0; col < kTableauCount; ++col) {
        for (const Card& c : tableauBottomToTop[col]) tableau_[col].push(c);
    }
    wasteVisibleCount_ = waste_.isEmpty() ? 0 : 1;
    rebuildCardIndex();
    return true;
}

}  // namespace solitaire
