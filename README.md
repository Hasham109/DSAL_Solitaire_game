# CSC200 Klondike Solitaire (C++17 + WebAssembly)

A complete, professional-quality **Klondike Solitaire** game developed for the **CSC200 Data Structures & Algorithms Mid-Term Project**. All game state, Klondike rules, undo/redo history, hints, and the five mandatory custom data structures are implemented in **C++17**, compiled to **WebAssembly** via Emscripten/Embind, and rendered by a responsive **HTML5 / CSS3 / Vanilla JavaScript** frontend served by **Vite**.

---

## Architecture

```text
┌─────────────────────────────────────────────┐
│  Browser Frontend (HTML5 / CSS3 / Vanilla)  │
│  • gameUI.js      — DOM rendering & HUD     │
│  • cardRenderer.js — Accessible card faces  │
│  • dragDrop.js    — Mouse/touch drag & click│
│  • wasmBridge.js  — Thin Embind JSON client │
└──────────────────────┬──────────────────────┘
                       │ Emscripten / Embind
                       ▼
┌─────────────────────────────────────────────┐
│  C++17 Game Engine (Single Source of Truth) │
│  • GameEngine — Rules, scoring, hints, win  │
│  • Deck       — 52-card Array + Fisher-Yates│
│  • Stock      — Custom Queue<Card> (FIFO)   │
│  • Waste/Fnd  — Custom Stack<Card> (LIFO)   │
│  • Tableau    — Custom LinkedList + Stack   │
│  • CardIndex  — Custom HashMap (Chaining)   │
│  • Undo/Redo  — Custom Stack<Move> × 2      │
└─────────────────────────────────────────────┘
```

JavaScript never duplicates Solitaire rules. Every move, draw, recycle, undo, redo, hint, and valid-destination highlight is computed and validated by the C++ engine.

---

## Five Mandatory Custom Data Structures

Full details, complexity tables, and design justifications are in [DSA_IMPLEMENTATION.md](./DSA_IMPLEMENTATION.md).

| Data Structure | Implementation File | Role in Game |
|---|---|---|
| **Stack (LIFO)** | `backend/include/Stack.h`, `CardStack.h` | Foundation piles, waste pile, undo/redo stacks, and `CardStack` interface for tableau |
| **Queue (FIFO)** | `backend/include/Queue.h` | Stockpile management (Draw-1 / Draw-3 and order-preserving recycling) |
| **Array / List** | `backend/include/Deck.h`, `Deck.cpp` | 52-card deck storage, deterministic Fisher-Yates shuffling, and dealing |
| **Linked List** | `backend/include/LinkedList.h`, `Tableau.h` | Tableau column storage with O(1) run splicing (`splitFrom` / `append`) |
| **HashMap** | `backend/include/HashMap.h` | Separate-chaining dictionary tracking `cardId → CardLocation` and `pileKey → CardStack*` |

---

## Project Structure

```text
Mid-Project/
├── CMakeLists.txt                  # Dual-target CMake (Native CTest + Emscripten WASM)
├── README.md                       # Build, test, and run documentation
├── DSA_IMPLEMENTATION.md           # Viva-ready DSA explanation & complexity analysis
├── PROJECT_STATUS.md               # Phase tracking & design decisions
├── REQUIREMENTS_TRACEABILITY.md    # PDF manual → code & tests mapping
├── env                             # Reference file (no runtime env vars required)
├── .gitignore
├── backend/
│   ├── include/
│   │   ├── Card.h
│   │   ├── CardStack.h
│   │   ├── Deck.h
│   │   ├── Foundation.h
│   │   ├── GameEngine.h
│   │   ├── GameState.h
│   │   ├── HashMap.h
│   │   ├── LinkedList.h
│   │   ├── Move.h
│   │   ├── Queue.h
│   │   ├── Stack.h
│   │   └── Tableau.h
│   └── src/
│       ├── Card.cpp
│       ├── Deck.cpp
│       ├── Foundation.cpp
│       ├── GameEngine.cpp
│       ├── Tableau.cpp
│       └── bindings.cpp            # Embind WebAssembly interface
├── tests/
│   ├── TestFramework.h
│   ├── test_main.cpp
│   ├── test_card.cpp
│   ├── test_deck.cpp
│   ├── test_stack.cpp
│   ├── test_queue.cpp
│   ├── test_linkedlist.cpp
│   ├── test_hashmap.cpp
│   ├── test_game.cpp
│   └── test_undo_redo.cpp
└── frontend/
    ├── index.html
    ├── package.json
    ├── vite.config.js
    ├── public/
    │   └── wasm/                   # Generated solitaire.js & solitaire.wasm
    └── src/
        ├── main.js
        ├── wasmBridge.js
        ├── gameUI.js
        ├── cardRenderer.js
        ├── dragDrop.js
        ├── sound.js
        └── styles/
            ├── main.css
            └── cards.css
```

---

## Klondike Solitaire Rules Implemented

- **Setup:** 52 unique cards shuffled and dealt into 7 tableau columns (1 to 7 cards), with only the top card of each column face-up; 24 remaining cards enter the stockpile face-down; 4 empty foundation piles.
- **Tableau:** Build descending sequences with alternating colors (Red/Black). Valid face-up runs move together. Only a King (or run starting with a King) can occupy an empty column. Moving away the exposed card(s) automatically flips the newly uncovered face-down card.
- **Foundation:** Start each pile with an Ace and build ascending by suit (`A → 2 → … → K`). Cards can also return from foundation to tableau when legal.
- **Stock & Waste:** Supports **Draw 1** and **Draw 3**. Clicking an empty stock recycles the waste back into the stock in the exact original FIFO order.
- **Controls:** Drag-and-drop (mouse & touch), click-to-select/click-to-move, double-click to send to foundation, **Undo** (`Ctrl+Z`), **Redo** (`Ctrl+Y`), **Hint** (`H`), **Draw** (`Space`), **Restart** (replays the exact same deal), **New Game**, **Auto-Complete** (appears once all cards are revealed and stock/waste are empty), and **Sound toggle**.
- **Victory:** Detected by C++ when all 52 cards reach the four foundation piles.

---

## Environment Variables

No runtime environment variables, API keys, or external services are required. The `env` file in the workspace is a documentation reference only.

---

## Prerequisites (Windows 11 PowerShell)

- **C++ compiler:** MinGW `g++` (GCC 6.3+ or newer)
- **CMake:** 3.16+ (`winget install Kitware.CMake --scope user`)
- **Emscripten SDK:** installed at `%USERPROFILE%\emsdk`
- **Node.js & npm:** Node 18+ (for Vite frontend tooling)

---

## Build, Test, and Run Commands (Windows 11 PowerShell)

### 1. Native C++ Build & Automated CTest Suite

```powershell
cmake -S . -B build-native -G "MinGW Makefiles"
cmake --build build-native
ctest --test-dir build-native --output-on-failure
```

### 2. Emscripten / WebAssembly Build

Activates Emscripten in the current PowerShell session and compiles `solitaire.js` + `solitaire.wasm` into `frontend/public/wasm/`:

```powershell
& "$env:USERPROFILE\emsdk\emsdk_env.ps1"
emcmake cmake -S . -B build-wasm -G "MinGW Makefiles"
cmake --build build-wasm
```

### 3. Frontend Development Server (Vite)

```powershell
cd frontend
npm install
npm run dev
```

Open the local URL printed by Vite (typically `http://localhost:5173/`).

### 4. Frontend Production Build

```powershell
cd frontend
npm run build
npm run preview
```

---

## Troubleshooting

- **`Failed to load the C++ WebAssembly module` in the browser:** Run the Emscripten build commands in Step 2 so `frontend/public/wasm/solitaire.js` and `frontend/public/wasm/solitaire.wasm` exist before starting Vite.
- **`cmake` or `emcmake` not recognized:** Open a new PowerShell window after installing CMake, or source `& "$env:USERPROFILE\emsdk\emsdk_env.ps1"` in the current shell.
- **MinGW generator not found:** Ensure `C:\MinGW\bin` (containing `g++.exe` and `mingw32-make.exe`) is in your `PATH`.

## Known Limitations

- The frontend requires the compiled WebAssembly files (`solitaire.js` / `solitaire.wasm`) generated by Emscripten; it intentionally contains no JavaScript fallback rules engine so C++ remains the sole source of truth.
