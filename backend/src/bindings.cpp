// bindings.cpp - Emscripten / Embind bridge exposing the C++ GameEngine to JS.
//
// JavaScript calls these methods to request actions; C++ validates every move,
// updates the authoritative state, and returns a plain JSON snapshot so the
// frontend never duplicates game rules or holds raw C++ pointers across calls.
#include <emscripten/bind.h>

#include <sstream>
#include <string>

#include "GameEngine.h"

namespace {

using namespace solitaire;

PileId makePileId(int pileType, int pileIndex) {
    return PileId{static_cast<PileType>(pileType), pileIndex};
}

void writeCardJson(std::ostringstream& os, const CardView& c) {
    os << "{\"cardId\":" << c.cardId
       << ",\"suit\":" << c.suit
       << ",\"rank\":" << c.rank
       << ",\"color\":" << c.color
       << ",\"faceUp\":" << (c.faceUp ? "true" : "false") << "}";
}

void writeCardArrayJson(std::ostringstream& os, const std::vector<CardView>& cards) {
    os << "[";
    for (std::size_t i = 0; i < cards.size(); ++i) {
        if (i > 0) os << ",";
        writeCardJson(os, cards[i]);
    }
    os << "]";
}

std::string serializeState(const GameState& st) {
    std::ostringstream os;
    os << "{"
       << "\"seed\":" << st.seed
       << ",\"drawMode\":" << st.drawMode
       << ",\"moveCount\":" << st.moveCount
       << ",\"score\":" << st.score
       << ",\"streak\":" << st.streak
       << ",\"recycleCount\":" << st.recycleCount
       << ",\"wasteVisibleCount\":" << st.wasteVisibleCount
       << ",\"stockCount\":" << st.stockCount
       << ",\"isWon\":" << (st.isWon ? "true" : "false")
       << ",\"canUndo\":" << (st.canUndo ? "true" : "false")
       << ",\"canRedo\":" << (st.canRedo ? "true" : "false")
       << ",\"canAutoComplete\":" << (st.canAutoComplete ? "true" : "false")
       << ",\"stock\":";
    writeCardArrayJson(os, st.stock);
    os << ",\"waste\":";
    writeCardArrayJson(os, st.waste);
    os << ",\"foundations\":[";
    for (std::size_t f = 0; f < st.foundations.size(); ++f) {
        if (f > 0) os << ",";
        writeCardArrayJson(os, st.foundations[f]);
    }
    os << "],\"tableau\":[";
    for (std::size_t col = 0; col < st.tableau.size(); ++col) {
        if (col > 0) os << ",";
        writeCardArrayJson(os, st.tableau[col]);
    }
    os << "]}";
    return os.str();
}

std::string serializeHints(const std::vector<Hint>& hints) {
    std::ostringstream os;
    os << "[";
    for (std::size_t i = 0; i < hints.size(); ++i) {
        if (i > 0) os << ",";
        const Hint& h = hints[i];
        os << "{\"fromType\":" << static_cast<int>(h.from.type)
           << ",\"fromIndex\":" << h.from.index
           << ",\"toType\":" << static_cast<int>(h.to.type)
           << ",\"toIndex\":" << h.to.index
           << ",\"cardId\":" << h.cardId
           << ",\"cardCount\":" << h.cardCount
           << ",\"priority\":" << h.priority << "}";
    }
    os << "]";
    return os.str();
}

std::string serializeDestinations(const std::vector<PileId>& dests) {
    std::ostringstream os;
    os << "[";
    for (std::size_t i = 0; i < dests.size(); ++i) {
        if (i > 0) os << ",";
        os << "{\"type\":" << static_cast<int>(dests[i].type)
           << ",\"index\":" << dests[i].index << "}";
    }
    os << "]";
    return os.str();
}

class SolitaireBridge {
public:
    void initializeGame() { engine_.initializeGame(); }
    void initializeGameWithSeed(double seed) {
        engine_.initializeGame(static_cast<std::uint64_t>(seed));
    }
    void newGame() { engine_.newGame(); }
    void restartGame() { engine_.restartGame(); }

    bool setDrawMode(int mode) { return engine_.setDrawMode(mode); }
    bool drawCard() { return engine_.drawCard(); }

    bool moveCard(int fromType, int fromIndex, int toType, int toIndex, int cardId) {
        return engine_.moveCard(makePileId(fromType, fromIndex),
                                makePileId(toType, toIndex), cardId);
    }

    bool moveToFoundation(int fromType, int fromIndex, int preferredFoundation) {
        return engine_.moveToFoundation(makePileId(fromType, fromIndex), preferredFoundation);
    }

    bool autoMoveToFoundation(int cardId) { return engine_.autoMoveToFoundation(cardId); }

    bool undo() { return engine_.undo(); }
    bool redo() { return engine_.redo(); }
    bool checkWin() const { return engine_.checkWin(); }
    bool autoCompleteStep() { return engine_.autoCompleteStep(); }

    std::string getGameState() const { return serializeState(engine_.getGameState()); }
    std::string getHints() const { return serializeHints(engine_.getHints()); }
    std::string useHint() { return serializeHints(engine_.useHint()); }
    std::string getValidDestinations(int fromType, int fromIndex, int cardId) const {
        return serializeDestinations(
            engine_.getValidDestinations(makePileId(fromType, fromIndex), cardId));
    }
    std::string verifyIntegrity() const { return engine_.verifyIntegrity(); }

private:
    GameEngine engine_;
};

}  // namespace

EMSCRIPTEN_BINDINGS(solitaire_module) {
    emscripten::class_<SolitaireBridge>("SolitaireEngine")
        .constructor<>()
        .function("initializeGame", &SolitaireBridge::initializeGame)
        .function("initializeGameWithSeed", &SolitaireBridge::initializeGameWithSeed)
        .function("newGame", &SolitaireBridge::newGame)
        .function("restartGame", &SolitaireBridge::restartGame)
        .function("setDrawMode", &SolitaireBridge::setDrawMode)
        .function("drawCard", &SolitaireBridge::drawCard)
        .function("moveCard", &SolitaireBridge::moveCard)
        .function("moveToFoundation", &SolitaireBridge::moveToFoundation)
        .function("autoMoveToFoundation", &SolitaireBridge::autoMoveToFoundation)
        .function("undo", &SolitaireBridge::undo)
        .function("redo", &SolitaireBridge::redo)
        .function("checkWin", &SolitaireBridge::checkWin)
        .function("autoCompleteStep", &SolitaireBridge::autoCompleteStep)
        .function("getGameState", &SolitaireBridge::getGameState)
        .function("getHints", &SolitaireBridge::getHints)
        .function("useHint", &SolitaireBridge::useHint)
        .function("getValidDestinations", &SolitaireBridge::getValidDestinations)
        .function("verifyIntegrity", &SolitaireBridge::verifyIntegrity);
}
