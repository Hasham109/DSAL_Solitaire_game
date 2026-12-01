// main.js — boots the C++ WebAssembly engine and mounts the Solitaire UI.

import { GameUI } from './gameUI.js';
import { WasmBridge } from './wasmBridge.js';

async function bootstrap() {
  const loadingBanner = document.getElementById('loading-banner');
  try {
    const bridge = await WasmBridge.load();
    const ui = new GameUI(bridge);
    ui.start();
    // Expose bridge in dev console for university viva inspection if desired.
    window.__solitaireBridge = bridge;
  } catch (err) {
    console.error('Failed to initialize WebAssembly Solitaire engine:', err);
    if (loadingBanner) {
      loadingBanner.textContent =
        'Failed to load the C++ WebAssembly module (frontend/public/wasm/solitaire.js). ' +
        'Run the Emscripten build first — see README.md.';
    }
  }
}

bootstrap();
