// dragDrop.js — unified mouse & touch drag-and-drop plus click-to-select/move.
// Always asks the C++ engine for valid destinations and move execution.

import { PileType } from './wasmBridge.js';

export class DragDropController {
  constructor({ boardEl, dragLayerEl, bridge, onAction }) {
    this._board = boardEl;
    this._dragLayer = dragLayerEl;
    this._bridge = bridge;
    this._onAction = onAction;

    this._selection = null;  // { pileType, pileIndex, cardId }
    this._drag = null;
    this._lastClick = { cardId: -1, time: 0 };

    this._onPointerDown = this._onPointerDown.bind(this);
    this._onPointerMove = this._onPointerMove.bind(this);
    this._onPointerUp = this._onPointerUp.bind(this);
    this._onBoardClick = this._onBoardClick.bind(this);

    this._board.addEventListener('pointerdown', this._onPointerDown);
    window.addEventListener('pointermove', this._onPointerMove);
    window.addEventListener('pointerup', this._onPointerUp);
    window.addEventListener('pointercancel', this._onPointerUp);
    this._board.addEventListener('click', this._onBoardClick);
  }

  clearSelection() {
    this._selection = null;
    this._clearHighlights();
  }

  _clearHighlights() {
    this._board.querySelectorAll('.card.selected').forEach((el) => el.classList.remove('selected'));
    this._board.querySelectorAll('.pile.valid-target, .pile.drop-hover').forEach((el) => {
      el.classList.remove('valid-target', 'drop-hover');
    });
  }

  _highlightValidDestinations(fromType, fromIndex, cardId) {
    const dests = this._bridge.getValidDestinations(fromType, fromIndex, cardId);
    for (const d of dests) {
      const pileEl = this._board.querySelector(
        `.pile[data-pile-type="${d.type}"][data-pile-index="${d.index}"]`
      );
      if (pileEl) pileEl.classList.add('valid-target');
    }
    return dests;
  }

  _onPointerDown(e) {
    if (e.button !== 0 && e.pointerType === 'mouse') return;
    const cardEl = e.target.closest('.card.face-up');
    if (!cardEl) return;

    const pileType = Number(cardEl.dataset.pileType);
    const pileIndex = Number(cardEl.dataset.pileIndex);
    const cardId = Number(cardEl.dataset.cardId);

    // Only top card of Waste/Foundation is draggable; any face-up card in Tableau is draggable.
    const pileEl = cardEl.closest('.pile');
    if (!pileEl) return;
    const cardsInPile = Array.from(pileEl.querySelectorAll(':scope > .card'));
    const idx = cardsInPile.indexOf(cardEl);
    if (idx === -1) return;
    if ((pileType === PileType.Waste || pileType === PileType.Foundation) && idx !== cardsInPile.length - 1) {
      return;
    }

    const draggedEls = pileType === PileType.Tableau ? cardsInPile.slice(idx) : [cardEl];
    const rect = cardEl.getBoundingClientRect();

    this._drag = {
      pointerId: e.pointerId,
      startX: e.clientX,
      startY: e.clientY,
      offsetX: e.clientX - rect.left,
      offsetY: e.clientY - rect.top,
      started: false,
      pileType,
      pileIndex,
      cardId,
      sourceEls: draggedEls,
      ghostEl: null,
      hoverPile: null
    };
  }

  _startVisualDrag(e) {
    const d = this._drag;
    d.started = true;
    this._clearHighlights();
    const dests = this._highlightValidDestinations(d.pileType, d.pileIndex, d.cardId);
    d.validKeys = new Set(dests.map((x) => `${x.type}:${x.index}`));

    const ghost = document.createElement('div');
    ghost.className = 'drag-stack';
    const firstRect = d.sourceEls[0].getBoundingClientRect();

    d.sourceEls.forEach((src) => {
      const r = src.getBoundingClientRect();
      const clone = src.cloneNode(true);
      clone.style.position = 'absolute';
      clone.style.left = `${r.left - firstRect.left}px`;
      clone.style.top = `${r.top - firstRect.top}px`;
      clone.style.width = `${r.width}px`;
      clone.style.height = `${r.height}px`;
      clone.classList.remove('selected', 'hint-glow');
      ghost.appendChild(clone);
      src.classList.add('is-dragging-source');
    });

    this._dragLayer.appendChild(ghost);
    d.ghostEl = ghost;
    this._positionGhost(e.clientX, e.clientY);
  }

  _positionGhost(clientX, clientY) {
    const d = this._drag;
    if (!d || !d.ghostEl) return;
    const x = clientX - d.offsetX;
    const y = clientY - d.offsetY;
    d.ghostEl.style.transform = `translate3d(${x}px, ${y}px, 0)`;

    const targetPile = this._findBestDropPile(x, y, d.sourceEls[0].offsetWidth, d.sourceEls[0].offsetHeight);
    if (d.hoverPile !== targetPile) {
      if (d.hoverPile) d.hoverPile.classList.remove('drop-hover');
      d.hoverPile = targetPile;
      if (d.hoverPile) d.hoverPile.classList.add('drop-hover');
    }
  }

  _findBestDropPile(x, y, w, h) {
    const validKeys = this._drag && this._drag.validKeys ? this._drag.validKeys : new Set();
    const piles = this._board.querySelectorAll('.pile[data-pile-type="2"], .pile[data-pile-type="3"]');
    let bestValid = null;
    let bestValidArea = 0;
    let bestAny = null;
    let bestAnyArea = 0;

    piles.forEach((pile) => {
      const r = pile.getBoundingClientRect();
      const overlapX = Math.max(0, Math.min(x + w, r.right) - Math.max(x, r.left));
      const overlapY = Math.max(0, Math.min(y + h, r.bottom + 40) - Math.max(y, r.top));
      const area = overlapX * overlapY;
      if (area <= 0) return;

      const key = `${pile.dataset.pileType}:${pile.dataset.pileIndex}`;
      if (validKeys.has(key) && area > bestValidArea) {
        bestValidArea = area;
        bestValid = pile;
      }
      if (area > bestAnyArea) {
        bestAnyArea = area;
        bestAny = pile;
      }
    });
    return bestValid || bestAny;
  }

  _onPointerMove(e) {
    const d = this._drag;
    if (!d || e.pointerId !== d.pointerId) return;
    const dist = Math.hypot(e.clientX - d.startX, e.clientY - d.startY);
    if (!d.started && dist >= 6) {
      this._startVisualDrag(e);
    }
    if (d.started) {
      e.preventDefault();
      this._positionGhost(e.clientX, e.clientY);
    }
  }

  _onPointerUp(e) {
    const d = this._drag;
    if (!d || e.pointerId !== d.pointerId) return;
    this._drag = null;

    if (!d.started) {
      // Treated as a click / double-click
      this._handleCardClick(d.pileType, d.pileIndex, d.cardId);
      return;
    }

    const dropPile = d.hoverPile;
    d.sourceEls.forEach((el) => el.classList.remove('is-dragging-source'));
    if (d.ghostEl) d.ghostEl.remove();
    this._clearHighlights();

    if (!dropPile) return;
    const toType = Number(dropPile.dataset.pileType);
    const toIndex = Number(dropPile.dataset.pileIndex);
    if (toType === d.pileType && toIndex === d.pileIndex) return;

    const ok = this._bridge.moveCard(d.pileType, d.pileIndex, toType, toIndex, d.cardId);
    this._onAction({ type: 'move', ok, toType, targetEl: dropPile });
  }

  _handleCardClick(pileType, pileIndex, cardId) {
    const now = performance.now();
    const isDoubleClick = this._lastClick.cardId === cardId && (now - this._lastClick.time) < 340;
    this._lastClick = { cardId, time: now };

    if (isDoubleClick && (pileType === PileType.Tableau || pileType === PileType.Waste)) {
      this.clearSelection();
      const ok = this._bridge.autoMoveToFoundation(cardId);
      this._onAction({ type: 'foundation', ok });
      return;
    }

    // If a card is already selected, try moving it onto this clicked pile.
    if (this._selection) {
      const sel = this._selection;
      if (sel.cardId === cardId && sel.pileType === pileType && sel.pileIndex === pileIndex) {
        this.clearSelection();
        return;
      }
      if (pileType === PileType.Tableau || pileType === PileType.Foundation) {
        const ok = this._bridge.moveCard(sel.pileType, sel.pileIndex, pileType, pileIndex, sel.cardId);
        this.clearSelection();
        const targetPile = this._board.querySelector(
          `.pile[data-pile-type="${pileType}"][data-pile-index="${pileIndex}"]`
        );
        this._onAction({ type: 'move', ok, toType: pileType, targetEl: targetPile });
        return;
      }
    }

    // Otherwise, select this card and highlight C++-validated legal destinations.
    this.clearSelection();
    this._selection = { pileType, pileIndex, cardId };
    const el = this._board.querySelector(`.card[data-card-id="${cardId}"]`);
    if (el) el.classList.add('selected');
    this._highlightValidDestinations(pileType, pileIndex, cardId);
  }

  _onBoardClick(e) {
    // Clicking an empty foundation or empty tableau pile while a card is selected.
    if (!this._selection) return;
    if (e.target.closest('.card.face-up')) return;
    const pileEl = e.target.closest('.pile[data-pile-type="2"], .pile[data-pile-type="3"]');
    if (!pileEl) {
      this.clearSelection();
      return;
    }

    const toType = Number(pileEl.dataset.pileType);
    const toIndex = Number(pileEl.dataset.pileIndex);
    const sel = this._selection;
    this.clearSelection();

    const ok = this._bridge.moveCard(sel.pileType, sel.pileIndex, toType, toIndex, sel.cardId);
    this._onAction({ type: 'move', ok, toType, targetEl: pileEl });
  }
}
