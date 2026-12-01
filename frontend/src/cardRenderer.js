// cardRenderer.js — builds accessible DOM elements for CardView objects from C++.

const SUIT_SYMBOLS = ['♥', '♦', '♣', '♠'];
const SUIT_NAMES = ['Hearts', 'Diamonds', 'Clubs', 'Spades'];
const RANK_LABELS = ['', 'A', '2', '3', '4', '5', '6', '7', '8', '9', '10', 'J', 'Q', 'K'];
const RANK_NAMES = [
  '', 'Ace', 'Two', 'Three', 'Four', 'Five', 'Six', 'Seven',
  'Eight', 'Nine', 'Ten', 'Jack', 'Queen', 'King'
];

export function describeCard(card) {
  if (!card.faceUp) return 'Face-down card';
  return `${RANK_NAMES[card.rank]} of ${SUIT_NAMES[card.suit]}`;
}

export function createCardElement(card, { pileType, pileIndex, cardIndex, interactive = false, flipped = false } = {}) {
  const el = document.createElement('div');
  el.className = 'card';
  el.dataset.cardId = String(card.cardId);
  el.dataset.pileType = String(pileType);
  el.dataset.pileIndex = String(pileIndex);
  el.dataset.cardIndex = String(cardIndex);

  if (!card.faceUp) {
    el.classList.add('face-down');
    el.setAttribute('aria-label', 'Face-down card');
    const back = document.createElement('div');
    back.className = 'card-back-pattern';
    el.appendChild(back);
    return el;
  }

  const isRed = card.color === 0;
  const rankText = RANK_LABELS[card.rank] || '?';
  const suitSym = SUIT_SYMBOLS[card.suit] || '?';

  el.classList.add('face-up', isRed ? 'suit-red' : 'suit-black');
  if (flipped) el.classList.add('flip-in');
  if (interactive) {
    el.tabIndex = 0;
    el.setAttribute('role', 'button');
    el.setAttribute('aria-label', describeCard(card));
  }

  // Top-left corner index
  const tl = document.createElement('div');
  tl.className = 'card-corner top-left';
  tl.innerHTML = `<span class="corner-rank">${rankText}</span><span class="corner-suit" aria-hidden="true">${suitSym}</span>`;
  el.appendChild(tl);

  // Center artwork (court emblem for J/Q/K, bold suit emblem for A..10)
  const center = document.createElement('div');
  center.className = 'card-center';
  if (card.rank >= 11) {
    center.innerHTML = `
      <div class="court-frame">
        <span class="court-letter">${rankText}</span>
        <span class="court-suit" aria-hidden="true">${suitSym}</span>
      </div>`;
  } else {
    center.innerHTML = `<span class="center-suit-large" aria-hidden="true">${suitSym}</span>`;
  }
  el.appendChild(center);

  // Bottom-right corner index
  const br = document.createElement('div');
  br.className = 'card-corner bottom-right';
  br.setAttribute('aria-hidden', 'true');
  br.innerHTML = `<span class="corner-rank">${rankText}</span><span class="corner-suit">${suitSym}</span>`;
  el.appendChild(br);

  return el;
}
