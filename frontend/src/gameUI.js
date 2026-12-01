// gameUI.js — renders the C++ GameState onto the DOM and wires UI controls.

import { createCardElement } from './cardRenderer.js';
import { DragDropController } from './dragDrop.js';
import { SoundEffects } from './sound.js';
import { PileType } from './wasmBridge.js';

function formatTime(totalSeconds) {
  const mins = Math.floor(totalSeconds / 60);
  const secs = totalSeconds % 60;
  return `${String(mins).padStart(2, '0')}:${String(secs).padStart(2, '0')}`;
}

export class GameUI {
  constructor(bridge) {
    this._bridge = bridge;
    this._sound = new SoundEffects();
    this._prevFaceUpIds = new Set();
    this._elapsedSeconds = 0;
    this._timerId = null;
    this._timerRunning = false;
    this._autoCompleting = false;
    this._toastTimer = null;
    this._winShown = false;

    this._el = {
      loading: document.getElementById('loading-banner'),
      board: document.getElementById('board'),
      dragLayer: document.getElementById('drag-layer'),
      stock: document.getElementById('stock-pile'),
      stockBadge: document.getElementById('stock-count-badge'),
      waste: document.getElementById('waste-pile'),
      foundations: Array.from(document.querySelectorAll('.foundation-pile')),
      tableau: Array.from(document.querySelectorAll('.tableau-pile')),
      score: document.getElementById('stat-score'),
      streakPill: document.getElementById('stat-streak-pill'),
      streak: document.getElementById('stat-streak'),
      moves: document.getElementById('stat-moves'),
      timer: document.getElementById('stat-timer'),
      toast: document.getElementById('status-toast'),
      btnDraw1: document.getElementById('btn-draw-1'),
      btnDraw3: document.getElementById('btn-draw-3'),
      btnNew: document.getElementById('btn-new-game'),
      btnRestart: document.getElementById('btn-restart'),
      btnHint: document.getElementById('btn-hint'),
      btnUndo: document.getElementById('btn-undo'),
      btnRedo: document.getElementById('btn-redo'),
      btnAutoComplete: document.getElementById('btn-autocomplete'),
      btnSound: document.getElementById('btn-sound'),
      soundIcon: document.getElementById('sound-icon'),
      winModal: document.getElementById('victory-modal'),
      winScore: document.getElementById('win-score'),
      winMoves: document.getElementById('win-moves'),
      winTime: document.getElementById('win-time'),
      btnWinNew: document.getElementById('btn-win-new-game'),
      btnWinClose: document.getElementById('btn-win-close')
    };

    this._dragDrop = new DragDropController({
      boardEl: this._el.board,
      dragLayerEl: this._el.dragLayer,
      bridge: this._bridge,
      onAction: (info) => this._handleInteractionResult(info)
    });

    this._bindEvents();
  }

  start() {
    this._bridge.initializeGame();
    this._el.loading.hidden = true;
    this._el.board.hidden = false;
    this._resetTimer();
    this._winShown = false;
    this.render();
  }

  _bindEvents() {
    this._el.stock.addEventListener('click', () => this.draw());
    this._el.btnNew.addEventListener('click', () => this.newGame());
    this._el.btnRestart.addEventListener('click', () => this.restartGame());
    this._el.btnUndo.addEventListener('click', () => this.undo());
    this._el.btnRedo.addEventListener('click', () => this.redo());
    this._el.btnHint.addEventListener('click', () => this.showHint());
    this._el.btnAutoComplete.addEventListener('click', () => this.runAutoComplete());

    this._el.btnDraw1.addEventListener('click', () => this.setDrawMode(1));
    this._el.btnDraw3.addEventListener('click', () => this.setDrawMode(3));

    this._el.btnSound.addEventListener('click', () => {
      this._sound.enabled = !this._sound.enabled;
      this._el.btnSound.setAttribute('aria-pressed', String(this._sound.enabled));
      this._el.soundIcon.textContent = this._sound.enabled ? '🔊' : '🔇';
    });

    this._el.btnWinNew.addEventListener('click', () => {
      this._el.winModal.hidden = true;
      this.newGame();
    });
    this._el.btnWinClose.addEventListener('click', () => {
      this._el.winModal.hidden = true;
    });

    window.addEventListener('keydown', (e) => {
      if (e.target && (e.target.tagName === 'INPUT' || e.target.tagName === 'TEXTAREA')) return;
      if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'z') {
        e.preventDefault();
        if (e.shiftKey) this.redo();
        else this.undo();
      } else if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'y') {
        e.preventDefault();
        this.redo();
      } else if (e.key.toLowerCase() === 'h' && !e.ctrlKey && !e.metaKey) {
        this.showHint();
      } else if (e.code === 'Space' && e.target === document.body) {
        e.preventDefault();
        this.draw();
      }
    });
  }

  _startTimerIfNeeded() {
    if (this._timerRunning) return;
    this._timerRunning = true;
    this._timerId = window.setInterval(() => {
      this._elapsedSeconds += 1;
      this._el.timer.textContent = formatTime(this._elapsedSeconds);
    }, 1000);
  }

  _stopTimer() {
    this._timerRunning = false;
    if (this._timerId !== null) {
      window.clearInterval(this._timerId);
      this._timerId = null;
    }
  }

  _resetTimer() {
    this._stopTimer();
    this._elapsedSeconds = 0;
    this._el.timer.textContent = '00:00';
  }

  _showToast(message, isError = false) {
    this._el.toast.textContent = message;
    this._el.toast.classList.toggle('error', isError);
    this._el.toast.hidden = false;
    window.clearTimeout(this._toastTimer);
    this._toastTimer = window.setTimeout(() => {
      this._el.toast.hidden = true;
    }, 1900);
  }

  _handleInteractionResult({ type, ok, toType, targetEl }) {
    if (ok) {
      this._startTimerIfNeeded();
      const state = this._bridge.getGameState();
      if (type === 'foundation' || toType === PileType.Foundation) {
        this._sound.playFoundation(state.streak);
      } else {
        this._sound.playMove(state.streak);
      }
      const flippedAny = this.render();
      if (flippedAny) {
        this._sound.playFlip();
      }
      if (state.streak >= 2) {
        const bonus = Math.min((state.streak - 1) * 5, 25);
        this._showToast(`Combo ×${state.streak}! +${bonus} bonus pts`);
      }
    } else {
      this._sound.playInvalid();
      this._showToast('Illegal move — follow Klondike rules', true);
      if (targetEl) {
        targetEl.classList.remove('shake');
        void targetEl.offsetWidth;
        targetEl.classList.add('shake');
      }
    }
  }

  draw() {
    if (this._autoCompleting) return;
    this._dragDrop.clearSelection();
    if (this._bridge.drawCard()) {
      this._startTimerIfNeeded();
      this._sound.playDraw();
      this.render();
    } else {
      this._sound.playInvalid();
      this._showToast('Stock and waste are both empty');
    }
  }

  newGame() {
    this._autoCompleting = false;
    this._dragDrop.clearSelection();
    this._prevFaceUpIds.clear();
    this._bridge.newGame();
    this._resetTimer();
    this._winShown = false;
    this._el.winModal.hidden = true;
    this._sound.playDeal();
    this.render();
    this._showToast('New shuffled deal ready');
  }

  restartGame() {
    this._autoCompleting = false;
    this._dragDrop.clearSelection();
    this._prevFaceUpIds.clear();
    this._bridge.restartGame();
    this._resetTimer();
    this._winShown = false;
    this._el.winModal.hidden = true;
    this._sound.playDeal();
    this.render();
    this._showToast('Deal restarted');
  }

  setDrawMode(mode) {
    if (this._bridge.setDrawMode(mode)) {
      this._sound.playDraw();
      this.render();
      this._showToast(`Switched to Draw ${mode}`);
    }
  }

  undo() {
    if (this._autoCompleting) return;
    this._dragDrop.clearSelection();
    if (this._bridge.undo()) {
      this._sound.playUndo();
      this.render();
    }
  }

  redo() {
    if (this._autoCompleting) return;
    this._dragDrop.clearSelection();
    if (this._bridge.redo()) {
      this._sound.playRedo();
      this.render();
    }
  }

  showHint() {
    this._el.board.querySelectorAll('.hint-glow').forEach((el) => el.classList.remove('hint-glow'));
    const hints = this._bridge.getHints();
    if (!hints.length) {
      this._sound.playInvalid();
      this._showToast('No moves available — try Undo or New Game', true);
      return;
    }

    this._sound.playHint();
    const best = hints[0];
    if (best.fromType === PileType.Stock) {
      this._el.stock.classList.add('hint-glow');
      this._showToast('Hint: Draw or recycle the stockpile');
    } else {
      const cardEl = this._el.board.querySelector(`.card[data-card-id="${best.cardId}"]`);
      const dstEl = this._el.board.querySelector(
        `.pile[data-pile-type="${best.toType}"][data-pile-index="${best.toIndex}"]`
      );
      if (cardEl) cardEl.classList.add('hint-glow');
      if (dstEl) dstEl.classList.add('hint-glow');
      this._showToast('Hint highlighted on the board');
    }

    window.setTimeout(() => {
      this._el.board.querySelectorAll('.hint-glow').forEach((el) => el.classList.remove('hint-glow'));
    }, 2200);
  }

  runAutoComplete() {
    if (this._autoCompleting) return;
    const initial = this._bridge.getGameState();
    if (!initial.canAutoComplete) {
      this._sound.playInvalid();
      this._showToast('Auto-Complete unlocks once all tableau cards are face-up');
      return;
    }

    this._autoCompleting = true;
    this._startTimerIfNeeded();

    const step = () => {
      if (!this._autoCompleting) return;
      const state = this._bridge.getGameState();
      if (state.isWon) {
        this._autoCompleting = false;
        this.render();
        return;
      }
      if (this._bridge.autoCompleteStep()) {
        const next = this._bridge.getGameState();
        this._sound.playFoundation(next.streak);
        this.render();
        window.setTimeout(step, 85);
      } else {
        this._autoCompleting = false;
        this.render();
      }
    };
    step();
  }

  render() {
    const state = this._bridge.getGameState();
    const nextFaceUpIds = new Set();

    // Update HUD stats & buttons
    this._el.score.textContent = String(state.score);
    this._el.moves.textContent = String(state.moveCount);
    this._el.streakPill.hidden = state.streak < 2;
    if (state.streak >= 2) {
      this._el.streak.textContent = `🔥 ×${state.streak}`;
    }
    this._el.btnUndo.disabled = !state.canUndo;
    this._el.btnRedo.disabled = !state.canRedo;
    this._el.btnAutoComplete.disabled = !state.canAutoComplete;
    this._el.btnAutoComplete.title = state.canAutoComplete
      ? 'Click to automatically finish the game'
      : 'Available once all tableau cards are face-up';

    this._el.btnDraw1.classList.toggle('active', state.drawMode === 1);
    this._el.btnDraw1.setAttribute('aria-pressed', String(state.drawMode === 1));
    this._el.btnDraw3.classList.toggle('active', state.drawMode === 3);
    this._el.btnDraw3.setAttribute('aria-pressed', String(state.drawMode === 3));

    // ---- 1. Stockpile ----
    this._el.stock.innerHTML = '';
    this._el.stock.classList.remove('empty-recycle', 'empty-done');
    this._el.stockBadge.textContent = String(state.stockCount);
    this._el.stockBadge.hidden = state.stockCount === 0;

    if (state.stockCount > 0) {
      const topStock = state.stock[0];
      const el = createCardElement(topStock, {
        pileType: PileType.Stock,
        pileIndex: 0,
        cardIndex: 0,
        interactive: false
      });
      this._el.stock.appendChild(el);
      this._el.stock.setAttribute('aria-label', `Stockpile: ${state.stockCount} cards remaining, click to draw`);
    } else if (state.waste.length > 0) {
      this._el.stock.classList.add('empty-recycle');
      this._el.stock.setAttribute('aria-label', 'Stockpile empty: click to recycle waste pile');
    } else {
      this._el.stock.classList.add('empty-done');
      this._el.stock.setAttribute('aria-label', 'Stockpile empty');
    }

    // ---- 2. Waste pile (fan up to wasteVisibleCount cards) ----
    this._el.waste.innerHTML = '';
    const wasteCount = state.waste.length;
    const fanCount = Math.min(wasteCount, Math.max(1, state.wasteVisibleCount || 1));
    const startWaste = Math.max(0, wasteCount - fanCount);
    for (let i = startWaste; i < wasteCount; i++) {
      const card = state.waste[i];
      nextFaceUpIds.add(card.cardId);
      const isTop = i === wasteCount - 1;
      const el = createCardElement(card, {
        pileType: PileType.Waste,
        pileIndex: 0,
        cardIndex: i,
        interactive: isTop
      });
      const fanIndex = i - startWaste;
      el.style.left = `calc(-2px + ${fanIndex} * var(--waste-fan))`;
      el.style.zIndex = String(i + 1);
      this._el.waste.appendChild(el);
    }

    // ---- 3. Four Foundation piles ----
    state.foundations.forEach((pile, fIdx) => {
      const container = this._el.foundations[fIdx];
      container.innerHTML = '';
      if (pile.length > 0) {
        const top = pile[pile.length - 1];
        nextFaceUpIds.add(top.cardId);
        const el = createCardElement(top, {
          pileType: PileType.Foundation,
          pileIndex: fIdx,
          cardIndex: pile.length - 1,
          interactive: true
        });
        container.appendChild(el);
      }
    });

    // ---- 4. Seven Tableau columns ----
    const rootStyle = getComputedStyle(document.documentElement);
    const offsetDown = parseFloat(rootStyle.getPropertyValue('--offset-down')) || 16;
    const offsetUp = parseFloat(rootStyle.getPropertyValue('--offset-up')) || 28;
    const cardHeight = this._el.stock.getBoundingClientRect().height || 140;

    let flippedAny = false;
    state.tableau.forEach((col, colIdx) => {
      const container = this._el.tableau[colIdx];
      container.innerHTML = '';
      container.classList.toggle('is-empty', col.length === 0);

      let y = -2;
      col.forEach((card, rowIdx) => {
        if (card.faceUp) nextFaceUpIds.add(card.cardId);
        const justFlipped =
          card.faceUp && this._prevFaceUpIds.size > 0 && !this._prevFaceUpIds.has(card.cardId);
        if (justFlipped) flippedAny = true;
        const el = createCardElement(card, {
          pileType: PileType.Tableau,
          pileIndex: colIdx,
          cardIndex: rowIdx,
          interactive: card.faceUp,
          flipped: justFlipped
        });
        el.style.top = `${y}px`;
        el.style.zIndex = String(rowIdx + 1);
        container.appendChild(el);

        if (rowIdx < col.length - 1) {
          y += card.faceUp ? offsetUp : offsetDown;
        }
      });

      const totalHeight = col.length > 0 ? Math.max(cardHeight, y + cardHeight + 4) : cardHeight;
      container.style.minHeight = `${totalHeight}px`;
    });

    this._prevFaceUpIds = nextFaceUpIds;

    // ---- 5. Victory modal ----
    if (state.isWon && !this._winShown) {
      this._winShown = true;
      this._stopTimer();
      this._sound.playVictory();
      this._el.winScore.textContent = String(state.score);
      this._el.winMoves.textContent = String(state.moveCount);
      this._el.winTime.textContent = formatTime(this._elapsedSeconds);
      this._el.winModal.hidden = false;
    }

    return flippedAny;
  }
}
