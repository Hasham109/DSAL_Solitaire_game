# DSA Implementation Guide — CSC200 Klondike Solitaire

This document explains each of the **five mandatory custom data structures** required by `Mid_Project_Fall_2026.pdf`, why it was chosen, how it is implemented in C++17 without replacing it with STL containers (`std::stack`, `std::queue`, `std::list`, `std::unordered_map`), its time complexity, where it is used in the game, and which automated tests verify it.

---

## 1. Stack (LIFO) — `backend/include/Stack.h` & `backend/include/CardStack.h`

### How it works
- Implemented as a generic class template `Stack<T>` backed by a contiguous dynamic array owned by `std::unique_ptr<T[]>` (RAII — zero manual `delete[]` leaks).
- When `size_ == capacity_`, the backing array doubles in size (`grow()`), giving **amortized O(1)** `push()`.
- Provides `push()`, `pop()`, `top()` / `peek()`, `empty()` / `isEmpty()`, `size()`, `clear()`, and read-only `at(i)` for bottom-to-top rendering without altering LIFO order.
- Empty-stack `pop()` and `top()` throw `std::out_of_range`.

### Where it is used in the game
1. **Foundation piles (`FoundationPile`)** — Ace at the bottom, building up to King on top; only the top card is visible and removable.
2. **Waste pile (`WastePile`)** — Drawn stock cards are pushed face-up; only the top card is playable.
3. **Undo & Redo history (`undoStack_`, `redoStack_`)** — Two `Stack<Move>` instances track reversible move records.
4. **Abstract `CardStack` interface** — Implemented by `FoundationPile`, `WastePile`, and `TableauPile` so `GameEngine` manipulates piles through a unified LIFO abstraction.

### Time complexity
| Operation | Complexity |
|---|---|
| `push()` | O(1) amortized, O(n) on resize |
| `pop()` | O(1) |
| `top()` / `peek()` | O(1) |
| `empty()` / `size()` | O(1) |
| `clear()` | O(n) |

### Verified by
- `tests/test_stack.cpp` (7 test cases: empty checks, LIFO ordering, peek non-destructive, growth to 1000 elements, clear/reuse, deep copy/move, foundation pile simulation).
- `tests/test_undo_redo.cpp` (undo/redo stack behavior).

---

## 2. Queue (FIFO) — `backend/include/Queue.h`

### How it works
- Implemented as a generic class template `Queue<T>` backed by a singly linked chain of nodes.
- `head_` owns the front node via `std::unique_ptr<Node>`, and each node owns its `next` pointer; `tail_` is a non-owning raw pointer to the last node so `enqueue()` is strictly **O(1)**.
- The destructor calls iterative `clear()` so even a 100,000-element queue cannot overflow the call stack.
- Provides `enqueue()`, `dequeue()`, `front()`, `empty()` / `isEmpty()`, `size()`, `clear()`, and read-only `forEach()`.

### Where it is used in the game
- **Stockpile (`stock_`)** — Holds the 24 undealt cards face-down after dealing.
- **Draw-1 / Draw-3** — `GameEngine::drawCard()` dequeues 1 or 3 cards from the front of `stock_`, flips them face-up, and pushes them onto `waste_`.
- **Stock recycling** — When `stock_` is empty, `waste_` is popped into a temporary `Stack<Card>` (reversing it so the earliest drawn card is on top) and then enqueued face-down back into `stock_`. This preserves the exact original FIFO draw order on every pass.

### Time complexity
| Operation | Complexity |
|---|---|
| `enqueue()` | O(1) |
| `dequeue()` | O(1) |
| `front()` | O(1) |
| `empty()` / `size()` | O(1) |
| `clear()` | O(n) |

### Verified by
- `tests/test_queue.cpp` (7 test cases: empty checks, FIFO order, tail reset after emptying, draw-1/draw-3 simulation, `forEach`, copy/move, 100,000-element stress test).
- `tests/test_game.cpp` & `tests/test_undo_redo.cpp` (stock draw, recycle order preservation, undo/redo of draw & recycle).

---

## 3. Array / List — `backend/include/Deck.h` & `backend/src/Deck.cpp`

### How it works
- `Deck` stores the 52 playing cards in a fixed-size C++ array: `Card cards_[52]`.
- Initializes all 4 suits × 13 ranks with unique IDs `0..51` (`suit * 13 + (rank - 1)`).
- Shuffles in-place using the **Fisher-Yates algorithm** in O(n) time and O(1) extra space, driven by a portable deterministic 64-bit PRNG (`SplitMix64` with rejection sampling to eliminate modulo bias). Because it is deterministic per seed, **Restart** always reproduces the exact same deal across both native GCC and WebAssembly.

### Where it is used in the game
- `GameEngine::dealFromSeed()` calls `deck_.shuffle(seed)` and deals cards `0..27` into the 7 tableau columns (1..7 cards each, only the top card face-up) and cards `28..51` into the `Queue<Card>` stockpile.

### Time complexity
| Operation | Complexity |
|---|---|
| `at(index)` | O(1) |
| `reset()` | O(52) = O(1) |
| `shuffle(seed)` | O(52) = O(1) (O(n) for n cards) |
| `isValid()` | O(52) = O(1) |

### Verified by
- `tests/test_card.cpp` (5 test cases) and `tests/test_deck.cpp` (6 test cases: 52 unique cards, 4×13 distribution, shuffle changes order while preserving uniqueness, deterministic seeding, bounds checking).

---

## 4. Linked List — `backend/include/LinkedList.h` & `backend/include/Tableau.h`

### How it works
- Implemented as a generic doubly linked list `LinkedList<T>` where `head_` owns the first node via `std::unique_ptr<Node>`, each node owns its `next` pointer, and `prev` / `tail_` are non-owning raw pointers.
- Supports `insert()`, `remove()`, `find()`, `traverse()`, `at()`, `back()`, `pushBack()`, `popBack()`, `size()`, `empty()`, `clear()`, plus two sequence-splicing operations:
  - `splitFrom(index)` — Detaches the suffix `[index, size)` into a new `LinkedList` by relinking pointers without copying cards.
  - `append(LinkedList&& other)` — Appends another list onto the tail in **O(1)** time.

### Combined Stack + Linked List Tableau Design (Single Source of Truth)
The manual specifies **both** Stack and Linked List for tableau piles. Keeping two separate containers for the same cards would risk desynchronization. Instead:
- `TableauPile` **inherits from `CardStack`** (exposing `push`, `pop`, `peek`, `isEmpty`, `size`) and **owns a single `LinkedList<Card>`** as its sole storage.
- Single-card moves (e.g., Waste → Tableau, Tableau → Foundation) use the LIFO stack operations (`push` / `pop` / `peek`).
- Multi-card face-up sequence moves (Tableau → Tableau) use `detachRun(index)` (`splitFrom`) and `attachRun()` (`append`), moving an entire run by pointer relinking in O(1) once the split point is located.

### Time complexity
| Operation | Complexity |
|---|---|
| `pushBack()` / `popBack()` / `back()` | O(1) |
| `insert(i)` / `remove(i)` / `at(i)` | O(n) (walks from closer end: head or tail) |
| `find()` / `traverse()` | O(n) |
| `splitFrom(i)` | O(n) locate + O(1) relink |
| `append(LinkedList&&)` | O(1) |

### Verified by
- `tests/test_linkedlist.cpp` (8 test cases: empty access, head/middle/tail insert & remove, find & traverse, `splitFrom` + `append` splicing, card-conservation loop, deep copy/move).
- `tests/test_game.cpp` (tableau sequence moves and card flipping).

---

## 5. HashMap / Dictionary — `backend/include/HashMap.h`

### How it works
- Implemented as a generic class template `HashMap<K, V, Hasher>` using **Separate Chaining** for collision resolution.
- Stores an array of buckets (`std::unique_ptr<Entry>[]`). Each bucket is the head of a singly linked chain of `(key, value)` entries.
- Uses Knuth's multiplicative integer hash (`key * 2654435761u`) by default, and accepts a custom `Hasher` template parameter so automated tests can inject a constant-zero hash function to force 100% collisions and prove chaining works.
- Automatically **rehashes** (doubles the bucket array and relinks entries without copying values) whenever `(size + 1) / bucketCount > 0.75`.
- Provides `insert()`, `get()`, `find()`, `update()`, `put()`, `erase()`, `contains()`, `size()`, `empty()`, `clear()`, and collision diagnostics (`bucketCount()`, `longestChain()`, `collisionCount()`).

### Where it is used in the game
1. **Card Location Index (`cardIndex_`: `HashMap<int, CardLocation>`)** — Maps every `cardId` (`0..51`) to `{pileType, pileIndex, position, faceUp}`. Updated after every deal, move, draw, recycle, flip, undo, and redo. Used by `autoMoveToFoundation(cardId)` for O(1) card lookup and verified against all piles by `verifyIntegrity()`.
2. **Pile Registry (`pileRegistry_`: `HashMap<int, CardStack*>`)** — Maps `PileId::key()` to the corresponding `CardStack*` (Waste, 4 Foundations, 7 Tableau columns) for O(1) pile dispatch during move validation and execution.

### Time complexity
| Operation | Average | Worst Case (all keys collide) |
|---|---|---|
| `insert()` / `put()` | O(1) amortized | O(n) |
| `get()` / `find()` / `contains()` | O(1) | O(n) |
| `update()` / `erase()` | O(1) | O(n) |
| `rehash()` | O(n) | O(n) |

### Verified by
- `tests/test_hashmap.cpp` (8 test cases, including forced 52-way collision test with `AlwaysZeroHash`, natural collisions, automatic rehashing at load factor 0.75, and card-location tracking).
- `tests/test_game.cpp` & `tests/test_undo_redo.cpp` (`verifyIntegrity()` asserts all 52 cards match `cardIndex_` after every single move, undo, and redo).

---

## 6. Undo / Redo Architecture — Reversible Command Pattern

Instead of deep-copying the entire board on every move, `GameEngine` uses a **reversible-command** design backed by two custom stacks: `Stack<Move> undoStack_` and `Stack<Move> redoStack_`.

Each `Move` record stores:
- `type` (`MoveCards`, `DrawFromStock`, `RecycleStock`)
- `from` and `to` `PileId`
- `cardCount` and `movedCardIds`
- `flippedSourceCard` (whether a face-down tableau card was revealed)
- `previousWasteVisible` (1..3 fan count before the move)
- `scoreDelta` (exact clamped score delta so undo restores the exact prior score)
- `previousRecycleCount`

Rules enforced:
- Every valid move pushes onto `undoStack_` and clears `redoStack_`.
- `undo()` pops from `undoStack_`, applies the exact inverse (including un-flipping a revealed card or restoring the exact FIFO stock order), resynchronizes `cardIndex_`, and pushes the `Move` onto `redoStack_`.
- `redo()` pops from `redoStack_`, re-applies the move, and pushes it back onto `undoStack_`.
- Invalid moves never modify board state, score, move count, or history stacks.
