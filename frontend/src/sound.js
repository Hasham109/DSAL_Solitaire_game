// sound.js — realistic synthesized card sound effects using Web Audio API.
// Combines short filtered noise bursts (paper card slide/snap) with subtle
// musical tones that scale up in pitch with combo streaks.

export class SoundEffects {
  constructor() {
    this.enabled = true;
    this._ctx = null;
    this._noiseBuffer = null;
  }

  _ensureContext() {
    if (!this.enabled) return null;
    if (!this._ctx) {
      const AudioCtx = window.AudioContext || window.webkitAudioContext;
      if (!AudioCtx) return null;
      this._ctx = new AudioCtx();
    }
    if (this._ctx.state === 'suspended') {
      this._ctx.resume().catch(() => {});
    }
    return this._ctx;
  }

  _getNoiseBuffer(ctx) {
    if (this._noiseBuffer) return this._noiseBuffer;
    const length = Math.floor(ctx.sampleRate * 0.12);
    const buffer = ctx.createBuffer(1, length, ctx.sampleRate);
    const data = buffer.getChannelData(0);
    for (let i = 0; i < length; i++) {
      data[i] = (Math.random() * 2 - 1) * Math.exp(-i / (length * 0.35));
    }
    this._noiseBuffer = buffer;
    return buffer;
  }

  _cardSnap(filterFreq = 1800, gainValue = 0.14, duration = 0.055, delay = 0) {
    const ctx = this._ensureContext();
    if (!ctx) return;
    const now = ctx.currentTime + delay;
    const src = ctx.createBufferSource();
    src.buffer = this._getNoiseBuffer(ctx);

    const filter = ctx.createBiquadFilter();
    filter.type = 'bandpass';
    filter.frequency.setValueAtTime(filterFreq, now);
    filter.Q.setValueAtTime(1.2, now);

    const gain = ctx.createGain();
    gain.gain.setValueAtTime(gainValue, now);
    gain.gain.exponentialRampToValueAtTime(0.0001, now + duration);

    src.connect(filter);
    filter.connect(gain);
    gain.connect(ctx.destination);
    src.start(now);
    src.stop(now + duration);
  }

  _tone(freq, duration, type = 'sine', gainValue = 0.06, delay = 0) {
    const ctx = this._ensureContext();
    if (!ctx) return;
    const now = ctx.currentTime + delay;
    const osc = ctx.createOscillator();
    const gain = ctx.createGain();
    osc.type = type;
    osc.frequency.setValueAtTime(freq, now);
    gain.gain.setValueAtTime(gainValue, now);
    gain.gain.exponentialRampToValueAtTime(0.0001, now + duration);
    osc.connect(gain);
    gain.connect(ctx.destination);
    osc.start(now);
    osc.stop(now + duration);
  }

  playMove(streak = 0) {
    this._cardSnap(1900, 0.15, 0.055);
    const pitchBoost = Math.min(streak, 6) * 35;
    this._tone(360 + pitchBoost, 0.065, 'triangle', 0.055);
    if (streak >= 2) {
      this._tone(540 + pitchBoost, 0.08, 'sine', 0.045, 0.04);
    }
  }

  playFlip() {
    this._cardSnap(2600, 0.12, 0.045, 0.04);
    this._tone(520, 0.055, 'sine', 0.04, 0.05);
  }

  playFoundation(streak = 0) {
    this._cardSnap(2200, 0.12, 0.05);
    const boost = Math.min(streak, 6) * 40;
    this._tone(587.33 + boost, 0.085, 'sine', 0.065, 0);
    this._tone(880.0 + boost, 0.12, 'sine', 0.055, 0.055);
  }

  playDraw() {
    this._cardSnap(1500, 0.14, 0.05);
    this._tone(290, 0.045, 'triangle', 0.035);
  }

  playUndo() {
    this._cardSnap(1300, 0.1, 0.045);
    this._tone(330, 0.055, 'sine', 0.045, 0);
    this._tone(250, 0.07, 'sine', 0.04, 0.04);
  }

  playRedo() {
    this._cardSnap(1600, 0.1, 0.045);
    this._tone(270, 0.05, 'sine', 0.04, 0);
    this._tone(360, 0.065, 'sine', 0.045, 0.04);
  }

  playHint() {
    this._tone(660, 0.07, 'sine', 0.05, 0);
    this._tone(520, 0.09, 'sine', 0.045, 0.06);
  }

  playDeal() {
    for (let i = 0; i < 4; i++) {
      this._cardSnap(1600 + i * 180, 0.1, 0.04, i * 0.045);
    }
  }

  playInvalid() {
    this._tone(165, 0.11, 'sawtooth', 0.04);
  }

  playVictory() {
    const notes = [523.25, 659.25, 783.99, 1046.5, 1318.5];
    notes.forEach((n, i) => this._tone(n, 0.28, 'triangle', 0.075, i * 0.085));
  }
}
