# Master Build Prompt — CSC200 Klondike Solitaire

**Target IDE:** Google Antigravity  
**Project:** CSC200 Data Structures & Algorithms Mid-Term Project  
**Primary language:** C++17  
**Frontend:** HTML, CSS, and vanilla JavaScript  
**Web runtime:** WebAssembly using Emscripten  
**Build system:** CMake + Vite

---

## 1. Your role

Act as a senior C++ game developer, data-structures engineer, software architect, UI/UX designer, and test engineer.

Build a complete, polished, playable **Klondike Solitaire** application for my CSC200 Data Structures & Algorithms mid-term project. Work directly in the opened workspace. Do not merely explain what should be done: inspect the workspace, create the project, implement it, build it, test it, and document it.

I will provide these project materials in the workspace:

1. `Mid_Project_Fall_2026.pdf` — the official project manual. Treat this as the authoritative academic specification.
2. This Markdown prompt — implementation and quality instructions.

Read the PDF before coding. If the PDF and this prompt conflict, follow the PDF for academic requirements and explain the conflict in `PROJECT_STATUS.md`. Do not invent requirements and do not silently omit any required feature.

## 2. Project objective and academic requirements

Develop a Klondike Solitaire game with card representation, game setup, valid moves, undo/redo, and win-condition detection.

The official manual requires the following data structures and their purposes:

| Required structure | Required purpose |
|---|---|
| Stack (LIFO) | Represent tableau columns and foundation piles for card movement; only the top card is visible while other cards are face-down. |
| Queue (FIFO) | Manage the stockpile/draw pile and draw cards one or three at a time. |
| Array/List | Store the 52-card deck before shuffling and dealing. |
| Linked List | Represent tableau piles and allow easy manipulation of cards. |
| HashMap/Dictionary | Track card positions, states (face-up/face-down), and pile locations for quick access. |

The game must:
- Create and shuffle a standard 52-card deck.
- Deal seven tableau piles containing 1, 2, 3, 4, 5, 6, and 7 cards respectively.
- Make only the last card of each tableau pile face-up at the start.
- Support moves between tableau piles, to foundation piles, and from the stockpile/waste.
- Build each foundation from Ace to King, by suit.
- Enforce legal moves, including alternating colors and sequential ranks.
- Flip the newly exposed top tableau card after a valid move when appropriate.
- Detect victory when all 52 cards have been moved to the four foundation piles.
- Include undo/redo functionality. The manual lists undo/redo as a key feature and also as an optional bonus; implement it.

The manual describes a graphical or text-based interface as an optional phase. For this implementation, build a polished graphical interface.

## 3. Technical architecture

Use a clean separation of responsibilities:

### C++ game engine
C++ owns all game rules and authoritative game state:
- Card and deck models
- Shuffle and initial deal
- Tableau, stock, waste, and foundation state
- Move validation and execution
- Card flipping
- Stock recycling
- Undo/redo
- Hint calculation, if implemented
- Victory detection
- Move count and scoring data, if implemented

### Web frontend
Use HTML, CSS, and vanilla JavaScript for presentation and interaction:
- Render cards and piles
- Display game status
- Handle pointer, drag-and-drop, and click interactions
- Call the C++ engine through the WebAssembly interface
- Re-render from the state returned by C++

**Important:** Do not duplicate game rules in JavaScript. JavaScript must not become a second game engine. C++ is the single source of truth.

### WebAssembly bridge
Use Emscripten and Embind (or another simple, well-documented Emscripten interface) to expose the C++ game engine to JavaScript.

### Build tools
- C++17
- CMake
- Emscripten SDK
- Vite for the frontend development server and production build
- A native C++ build for fast testing before WebAssembly integration

Do not add a backend server, database, authentication, cloud service, or external API unless there is a clear requirement. The game should run locally in the browser after building.

## 4. Required custom data structures

Implement the required structures yourself in C++. Do not replace the required coursework structures with `std::stack`, `std::queue`, `std::list`, or `std::unordered_map`.

You may use standard-library utilities for strings, vectors where appropriate, random-number generation, algorithms, smart pointers, and other general-purpose tasks. However, the required data structures must be genuinely implemented and used by the game.

### 4.1 Custom Stack
Implement a reusable generic or card-specific Stack with:
- `push`
- `pop`
- `top` / `peek`
- `isEmpty`
- `size`
- Safe handling of empty-stack operations

Use it for foundation piles and for stack-style access to tableau columns. Make sure the stack abstraction is genuinely used by gameplay code, not just included to satisfy a checklist.

### 4.2 Custom Queue
Implement a FIFO Queue for the stockpile:
- `enqueue`
- `dequeue`
- `front`
- `isEmpty`
- `size`
- Safe handling of empty-queue operations

Drawing from the stock must preserve the correct order. Carefully design stock-to-waste and waste-recycling behavior so that cards return in the correct order.

### 4.3 Array/List deck
Represent the original 52-card deck using an array or list structure. Shuffle it using a suitable random-number generator and deal the cards into the piles.

### 4.4 Custom Linked List
Implement a linked list for tableau pile representation/manipulation. Include the operations actually needed by the game, such as:
- Insert/append a card
- Remove a card or a sequence from a position
- Access a node/card
- Traverse
- Check whether empty
- Get size
- Clear and safely manage memory

The manual asks for both Stack and Linked List in relation to tableau piles. Design these together rather than keeping two unsynchronized copies of the same cards. A suitable design is to use a custom linked-list-backed tableau pile that exposes stack-style top-card operations through a Stack abstraction or adapter. Document the exact design and how both required structures are genuinely used.

### 4.5 Custom HashMap/Dictionary
Implement a custom hash map/dictionary that tracks useful card information, such as:
- Card identifier
- Current pile/location
- Face-up or face-down state
- Optional tableau column or pile index

Support insertion/update, lookup, removal, and collision handling. Use the map to maintain or efficiently retrieve card-location/state information. Update it consistently after every move, flip, undo, redo, shuffle, and restart. Avoid stale or contradictory records.

## 5. Game model and rules

Use a clear model for:
- Suits: Hearts, Diamonds, Clubs, Spades
- Ranks: Ace through King
- Card color: red or black
- Face-up / face-down state
- Unique card identity

The game must support:

### Tableau
- Seven columns at the start, containing 1 through 7 cards.
- Only the top card of each column initially face-up.
- Build descending sequences with alternating colors.
- Move a valid face-up sequence between tableau columns.
- Only a King (or a valid sequence beginning with a King) may be placed into an empty tableau column.
- Flip the newly exposed card after removing the face-up top card, when the card beneath it is face-down.

### Foundation
- Four foundation piles, one for each suit.
- An Ace starts an empty foundation.
- Add cards in ascending order, same suit, through King.
- Permit valid moves from tableau and waste to foundation.
- Permit a foundation card to return to tableau only when the move is legal and the game design supports it.

### Stock and waste
- Support draw-one and draw-three modes.
- Draw cards from the stock into the waste in the correct order.
- Allow playable waste cards to move to tableau or foundation.
- When stock is empty, allow recycling the waste back into the stock according to a clearly documented and consistently implemented rule.
- Do not lose, duplicate, or reorder cards incorrectly during draw/recycle operations.

### Victory
- The game is won only when all 52 cards are in their correct foundation piles.
- Display a clear victory state in the interface.

### Restart and new game
- Restart the current deal in its original initial state.
- New Game creates a newly shuffled deal.
- Reset undo/redo history and counters appropriately.

## 6. Undo and redo

Implement undo and redo using custom Stack data structures.

Undo/redo must restore the complete relevant game state, not just move a card visually. This includes:
- All pile contents and ordering
- Face-up/face-down states
- Stock and waste order
- Foundation contents
- Card-location map
- Move count and any scoring state

Use a safe state-snapshot or reversible-command design. Explain the selected approach in `DSA_IMPLEMENTATION.md`.

Expected behavior:
- A successful move creates an undoable action.
- Undo restores the exact previous state.
- Redo reapplies the undone action.
- A new successful move after undo clears the redo history.
- Invalid moves do not alter the state or history.
- Restart/new game clears or resets history correctly.

## 7. User interface and visual quality

Create a professional, modern Solitaire interface. It should look like a finished game, not a basic classroom demo.

### Visual direction
- Premium dark-green/felt-inspired game table.
- Clear, high-contrast playing cards.
- Red suits (hearts/diamonds) and black suits (clubs/spades).
- Subtle shadows, rounded corners, refined spacing, and smooth but restrained transitions.
- Responsive layout for desktop and smaller screens.
- Consistent typography and polished buttons.
- Clear visual distinction between stock, waste, foundation, and tableau.

### Main game screen
Display:
- Stock pile
- Waste pile
- Four foundation piles
- Seven tableau columns
- New Game
- Restart
- Undo
- Redo
- Draw One / Draw Three selector
- Move counter
- Timer
- Win message/state

### Interaction
Support both:
- Drag-and-drop card movement
- Click-to-select and click-to-move as an accessible alternative

Show useful feedback for invalid moves without breaking the game state. Ensure controls work with mouse and touch where practical. Do not make cards or buttons decorative/inert: every visible control must perform its advertised action.

### Accessibility and usability
- Provide readable text and sufficient contrast.
- Make buttons keyboard-focusable.
- Give controls meaningful accessible labels.
- Do not rely on color alone to communicate card suit or state.
- Ensure card interactions are understandable on smaller screens.

## 8. Optional enhancements

After all required features are complete and tested, implement optional features in this order:
1. Timer
2. Move counter and basic scoring
3. Hint system that suggests a legal move
4. Small animations and sound toggle, if they do not distract

Do not allow optional enhancements to delay or compromise required project functionality.

## 9. Testing requirements

Create automated native C++ tests. Test the data structures independently and test game rules.

At minimum, test:

### Data structures
- Stack push, pop, peek, size, and empty behavior
- Queue enqueue, dequeue, front, size, and empty behavior
- Linked-list insertion, removal, traversal, and memory safety
- Hash map insert, update, lookup, removal, and collision handling

### Game setup
- Exactly 52 unique cards exist.
- Seven tableau piles are dealt with sizes 1 through 7.
- Exactly one card per initial tableau pile is face-up.
- Remaining cards are in the stock.
- No card is missing or duplicated.

### Rules and gameplay
- Valid and invalid tableau moves
- Alternating-color rule
- Descending-rank rule
- King placement into an empty tableau column
- Valid and invalid foundation moves
- Ace as the first foundation card
- Same-suit ascending foundation sequence
- Tableau card flipping
- Draw-one and draw-three behavior
- Stock recycling and card order
- Waste-to-tableau and waste-to-foundation moves
- Victory detection

### Undo/redo
- Undo restores the exact prior state.
- Redo restores the state after the move.
- Undo followed by a new move clears redo history.
- Invalid moves do not create history entries.
- Undo/redo correctly restore card positions and face-up states.

Run tests after each major phase. Fix failures before moving to the next phase.

## 10. Project structure

Use a clean, maintainable structure similar to:

```text
solitaire/
├── CMakeLists.txt
├── README.md
├── PROJECT_STATUS.md
├── REQUIREMENTS_TRACEABILITY.md
├── DSA_IMPLEMENTATION.md
├── .gitignore
├── backend/
│   ├── include/
│   │   ├── Card.h
│   │   ├── Deck.h
│   │   ├── Stack.h
│   │   ├── Queue.h
│   │   ├── LinkedList.h
│   │   ├── HashMap.h
│   │   ├── GameState.h
│   │   ├── GameEngine.h
│   │   └── ...
│   └── src/
│       ├── Card.cpp
│       ├── Deck.cpp
│       ├── GameEngine.cpp
│       ├── ...
│       └── bindings.cpp
├── frontend/
│   ├── index.html
│   ├── package.json
│   ├── src/
│   │   ├── main.js
│   │   ├── style.css
│   │   └── ...
│   └── public/
│       └── wasm/
├── tests/
│   └── ...
└── docs/
    └── ...
```

You may adjust the structure if there is a strong technical reason. Keep C++ source, frontend source, tests, and documentation clearly separated.

## 11. Implementation workflow — follow in order

Do not attempt to generate the entire project in one unverified step. Work in small phases, verify each phase, and keep the project buildable.

### Phase 0 — Inspect and plan
1. Inspect the workspace and identify the provided PDF and this prompt.
2. Read the complete PDF.
3. Inspect existing files before modifying anything.
4. Create `PROJECT_STATUS.md` with the requirements, architecture, phase checklist, and any blockers.
5. Create `REQUIREMENTS_TRACEABILITY.md`, mapping every manual requirement to source files and tests.
6. Explain the proposed custom data-structure design, especially the combined Stack/Linked List tableau design.

### Phase 1 — Core models and deck
1. Implement Card, Suit, Rank, and color logic.
2. Implement the 52-card deck using an array/list.
3. Implement and test shuffling.
4. Verify uniqueness and card count.

### Phase 2 — Custom data structures
1. Implement Stack.
2. Implement Queue.
3. Implement Linked List.
4. Implement HashMap/Dictionary.
5. Add independent tests for all structures.
6. Document their actual use in the game.

### Phase 3 — Game state and setup
1. Implement tableau, stock, waste, and foundation.
2. Implement the initial seven-column deal.
3. Verify all card locations and face states.
4. Add consistency checks that detect missing or duplicated cards.

### Phase 4 — Game rules
1. Implement all legal move validation.
2. Implement tableau sequence movement.
3. Implement foundation rules.
4. Implement stock/waste draw-one and draw-three.
5. Implement stock recycling.
6. Implement card flipping.
7. Implement victory detection.
8. Test each rule.

### Phase 5 — Undo and redo
1. Implement history with custom stacks.
2. Restore complete state correctly.
3. Test undo, redo, branching after undo, and invalid moves.

### Phase 6 — Native build and tests
1. Configure CMake for a native C++ build.
2. Build the engine.
3. Run all automated tests.
4. Fix all errors and warnings that indicate real defects.
5. Do not begin frontend integration while core tests are failing.

### Phase 7 — WebAssembly integration
1. Configure Emscripten through CMake.
2. Expose a small, stable API to JavaScript.
3. Return serializable game-state data to the frontend.
4. Verify that the WASM module loads and basic game actions work.

### Phase 8 — Frontend
1. Set up Vite.
2. Build the game board and card components.
3. Implement responsive styling.
4. Connect UI actions to the C++ engine.
5. Implement drag-and-drop and click-to-move.
6. Implement controls, counters, timer, and victory state.
7. Ensure the frontend never independently changes game rules or card state.

### Phase 9 — Full integration and quality assurance
1. Run the complete game in the browser.
2. Test every control and move type.
3. Test undo/redo through the UI.
4. Test restart and new game.
5. Check for missing, duplicated, or incorrectly ordered cards.
6. Fix layout and interaction issues at desktop and mobile widths.

### Phase 10 — Final documentation and handoff
Complete:
- `README.md` — prerequisites, installation, build, run, and test commands.
- `PROJECT_STATUS.md` — completed items, known limitations, and exact current status.
- `REQUIREMENTS_TRACEABILITY.md` — each manual requirement mapped to implementation and tests.
- `DSA_IMPLEMENTATION.md` — explanation of each required data structure, where it is used, and why.
- Comments for non-obvious algorithms and design decisions.

Give me exact commands to build and run the project on Windows 11 PowerShell. Clearly separate:
- Native C++ build and tests
- Emscripten/WebAssembly build
- Frontend development server
- Production build

Never claim a command was tested unless you actually ran it and observed success. If a dependency is missing, report it and provide the exact installation/setup steps.

## 12. Engineering standards

- Use clear, beginner-readable C++17.
- Use meaningful names and modular classes.
- Avoid giant source files and giant functions.
- Avoid unnecessary dependencies.
- Use RAII and safe memory management.
- Avoid raw owning pointers where smart pointers are suitable.
- Validate inputs and handle empty data structures safely.
- Keep game-state changes atomic: an invalid move must not partially modify the state.
- Keep the card-location HashMap synchronized with the actual piles.
- Avoid duplicate sources of truth.
- Do not hardcode a pre-arranged deal as the normal game.
- Do not fake game functionality with static UI.
- Do not leave TODO placeholders for required features.
- Do not silently skip tests.
- Do not hide build errors or claim success without evidence.
- Keep the project runnable after each major completed phase.

## 13. Environment and secrets

There may be a `.env` file in the workspace. Inspect it if it exists, but do not assume it contains required settings.

The official manual does not require API keys, database credentials, or external services. Do not invent secrets or add unnecessary environment variables. Do not put secrets in source control. If the project does not need environment variables, state that clearly in the README.

## 14. Definition of done

The project is complete only when:
- All mandatory manual requirements are implemented.
- All five required data structures are custom implementations and genuinely used.
- The initial deal follows the specified 1-to-7 tableau arrangement.
- Legal and illegal moves behave correctly.
- Stock, waste, tableau, and foundation work correctly.
- Card flipping and victory detection work.
- Undo/redo restores the complete state correctly.
- Automated native tests pass.
- The WebAssembly build and frontend integration work, or any genuine environment blocker is clearly documented.
- The UI is polished, responsive, and playable.
- Documentation and Windows PowerShell commands are complete.
- `REQUIREMENTS_TRACEABILITY.md` shows evidence for every required item.

## 15. How to work with me

I am a student, and this is a Data Structures & Algorithms project. Make the implementation professional, but keep the code understandable enough for me to explain in a viva or project demonstration.

As you work:
- Briefly explain major architectural decisions.
- Explain where each required data structure is used.
- Do not overwhelm me with unrelated theory.
- If a critical decision is ambiguous, ask one focused question; otherwise choose a sensible implementation and document it.
- If you encounter a build or test failure, investigate and fix it rather than merely describing it.
- At the end of each phase, report what was implemented, which tests were run, their actual results, and what remains.

**Start with Phase 0. Inspect the files and read the official PDF before writing application code.**
