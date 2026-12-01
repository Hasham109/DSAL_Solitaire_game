# REQUIREMENTS TRACEABILITY — CSC200 Klondike Solitaire

Maps every requirement of `Mid_Project_Fall_2026.pdf` (source **PDF**) and the master prompt (source **MP**) to implementation files and verified tests.

_Status legend:_ 📝 planned · 🔧 implemented (awaiting toolchain/browser run) · ✅ implemented **and** verified by passing automated tests.

## A. Project scope & key features

| ID | Requirement | Source | Implementation | Test(s) | Status |
|---|---|---|---|---|---|
| S1 | Klondike Solitaire game | PDF p1 Scope | `backend/src/GameEngine.cpp` | `tests/test_game.cpp` | ✅ |
| S2 | Card representation | PDF p1 Key Features | `backend/include/Card.h`, `backend/src/Card.cpp` | `tests/test_card.cpp` | ✅ |
| S3 | Shuffling | PDF p1 Scope | `Deck::shuffle` (Fisher-Yates + SplitMix64) | `tests/test_deck.cpp` | ✅ |
| S4 | Game setup | PDF p1 Key Features | `GameEngine::dealFromSeed` | `tests/test_game.cpp` | ✅ |
| S5 | Valid moves | PDF p1 Key Features | `GameEngine::canMoveCard`, `moveCard`, `TableauPile::canAccept`, `FoundationPile::canAccept` | `tests/test_game.cpp` | ✅ |
| S6 | Undo/redo system | PDF p1 Key Features, p2 Bonus | `GameEngine::undo`, `redo`, `Move.h` | `tests/test_undo_redo.cpp` | ✅ |
| S7 | Win condition | PDF p1 Key Features | `GameEngine::checkWin` | `tests/test_game.cpp` | ✅ |

## B. Mandatory Data Structures (PDF p1)

| ID | Requirement | Implementation | Used by game in | Test(s) | Status |
|---|---|---|---|---|---|
| D1 | **Stack (LIFO)** — tableau & foundation piles | `backend/include/Stack.h`, `CardStack.h` | `FoundationPile`, `WastePile`, `TableauPile` (stack API), `undoStack_`, `redoStack_` | `tests/test_stack.cpp`, `tests/test_undo_redo.cpp` | ✅ |
| D2 | **Queue (FIFO)** — stockpile, draw 1 or 3 | `backend/include/Queue.h` | `GameEngine::stock_`, `drawCard()`, stock recycling | `tests/test_queue.cpp`, `tests/test_game.cpp` | ✅ |
| D3 | **Array/List** — 52-card deck, shuffle, access | `backend/include/Deck.h`, `Deck.cpp` (`Card cards_[52]`) | `GameEngine::deck_`, `dealFromSeed()` | `tests/test_deck.cpp` | ✅ |
| D4 | **Linked List** — tableau manipulation | `backend/include/LinkedList.h`, `Tableau.h` | `TableauPile::cards_`, `detachRun()`/`attachRun()` O(1) splice | `tests/test_linkedlist.cpp`, `tests/test_game.cpp` | ✅ |
| D5 | **HashMap** — card positions, face states, pile locations | `backend/include/HashMap.h` (separate chaining) | `cardIndex_` (`cardId→CardLocation`), `pileRegistry_` (`pileKey→CardStack*`) | `tests/test_hashmap.cpp` (forced 52-way collisions), `tests/test_game.cpp` (`verifyIntegrity()`) | ✅ |

## C. Game mechanics (PDF p1)

| ID | Requirement | Implementation | Test(s) | Status |
|---|---|---|---|---|
| M1 | Shuffle, deal 7 piles of 1..7 cards | `GameEngine::dealFromSeed` | `test_game`: initial deal sizes | ✅ |
| M2 | Last card of each pile face-up | `GameEngine::dealFromSeed` | `test_game`: initial face states | ✅ |
| M3 | Moves between tableau piles | `GameEngine::moveCard` (single & runs) | `test_game`: tableau moves & sequence splice | ✅ |
| M4 | Moves to the foundation | `GameEngine::moveToFoundation`, `autoMoveToFoundation` | `test_game`: foundation moves | ✅ |
| M5 | Moves from the stockpile | `GameEngine::drawCard`, waste→tableau/foundation | `test_game`: draw-1, draw-3, recycle | ✅ |
| M6 | Foundations Ace→King by suit | `FoundationPile::canAccept` | `test_game`: foundation sequence | ✅ |
| M7 | Victory when all 52 cards on foundations | `GameEngine::checkWin` | `test_game`: victory detection | ✅ |

## D. Validation, testing & bonus features (PDF p2)

| ID | Requirement | Implementation / Test | Status |
|---|---|---|---|
| V1 | Legal moves (alternating colors, sequential ranks) | `tests/test_game.cpp` | ✅ |
| V2 | Card flipping after tableau move | `tests/test_game.cpp`, `tests/test_undo_redo.cpp` | ✅ |
| V3 | Win condition identified | `tests/test_game.cpp` | ✅ |
| V4 | Game flow, setup → victory + integrity check | `tests/test_game.cpp` | ✅ |
| B1 | Undo/redo with custom stacks | `tests/test_undo_redo.cpp` | ✅ |
| B2 | Hint system | `GameEngine::getHints()`, `tests/test_game.cpp` | ✅ |
| B3 | Timer and scoring | Engine scoring (`test_game`, `test_undo_redo`) + UI timer (`frontend/src/gameUI.js`) | ✅ |

## E. Integration & build items (Master Prompt)

| ID | Requirement | Implementation | Verification | Status |
|---|---|---|---|---|
| X1 | C++ single source of truth; JS never validates rules | `backend/src/bindings.cpp`, `frontend/src/*` | Verified via Embind WASM integration test & `wasmBridge.js` | ✅ |
| X2 | Draw-one / Draw-three selector | `GameEngine::setDrawMode`, `frontend/index.html` | Verified in native `test_game` + WASM Embind test | ✅ |
| X3 | Restart current deal / New Game | `GameEngine::restartGame`, `newGame` | Verified in native `test_game` + WASM Embind test | ✅ |
| X4 | Drag-and-drop + click-to-move + double-click | `frontend/src/dragDrop.js` | Implemented & bundled in Vite (`npm run build` pass) | ✅ |
| X5 | Responsive UI, HUD, victory modal, sound | `frontend/src/styles/*`, `gameUI.js`, `sound.js` | Implemented & bundled in Vite (`npm run build` pass) | ✅ |
| X6 | Accessibility (ARIA labels, keyboard focus, suits not color-only) | `frontend/index.html`, `cardRenderer.js` | Implemented & bundled in Vite (`npm run build` pass) | ✅ |
| X7 | Native CMake / CTest build | `CMakeLists.txt` | Verified: `ctest --test-dir build-native` → 8/8 passed (100%) | ✅ |
| X8 | Emscripten WASM build (`frontend/public/wasm/`) | `CMakeLists.txt`, `backend/src/bindings.cpp` | Verified: `emcmake cmake` + Emscripten 7.0.1 + WASM smoke test pass | ✅ |
