// wasmBridge.js — thin wrapper around the Emscripten/Embind C++ SolitaireEngine.
// JavaScript NEVER validates Solitaire rules or mutates game state directly;
// every action is delegated to C++, which returns the authoritative JSON state.

export const PileType = Object.freeze({
  Stock: 0,
  Waste: 1,
  Foundation: 2,
  Tableau: 3
});

export class WasmBridge {
  constructor(engineInstance) {
    this._engine = engineInstance;
  }

  static async load() {
    const wasmUrl = new URL('./wasm/solitaire.js', window.location.href).href;
    const mod = await import(/* @vite-ignore */ wasmUrl);
    const factory = mod.default || mod.createSolitaireModule;
    if (typeof factory !== 'function') {
      throw new Error('Could not find createSolitaireModule factory in solitaire.js');
    }
    const wasmModule = await factory();
    const engine = new wasmModule.SolitaireEngine();
    return new WasmBridge(engine);
  }

  initializeGame() {
    this._engine.initializeGame();
    return this.getGameState();
  }

  newGame() {
    this._engine.newGame();
    return this.getGameState();
  }

  restartGame() {
    this._engine.restartGame();
    return this.getGameState();
  }

  setDrawMode(mode) {
    return Boolean(this._engine.setDrawMode(mode));
  }

  drawCard() {
    return Boolean(this._engine.drawCard());
  }

  moveCard(fromType, fromIndex, toType, toIndex, cardId = -1) {
    return Boolean(this._engine.moveCard(fromType, fromIndex, toType, toIndex, cardId));
  }

  moveToFoundation(fromType, fromIndex, preferredFoundation = -1) {
    return Boolean(this._engine.moveToFoundation(fromType, fromIndex, preferredFoundation));
  }

  autoMoveToFoundation(cardId) {
    return Boolean(this._engine.autoMoveToFoundation(cardId));
  }

  undo() {
    return Boolean(this._engine.undo());
  }

  redo() {
    return Boolean(this._engine.redo());
  }

  checkWin() {
    return Boolean(this._engine.checkWin());
  }

  getGameState() {
    return JSON.parse(this._engine.getGameState());
  }

  getHints() {
    return JSON.parse(this._engine.getHints());
  }

  useHint() {
    return JSON.parse(this._engine.useHint());
  }

  autoCompleteStep() {
    return Boolean(this._engine.autoCompleteStep());
  }

  getValidDestinations(fromType, fromIndex, cardId = -1) {
    return JSON.parse(this._engine.getValidDestinations(fromType, fromIndex, cardId));
  }

  verifyIntegrity() {
    return this._engine.verifyIntegrity();
  }

  dispose() {
    if (this._engine && typeof this._engine.delete === 'function') {
      this._engine.delete();
      this._engine = null;
    }
  }
}
