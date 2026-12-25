// The sounds of a game, synthesized (no audio files): a wooden knock for a
// move, a sharper double knock for a capture, and two notes when the game
// ends. Browsers allow sound only after the first press on the page, so
// unlock() is called on every press; until then nothing plays.

let context = null;

export function unlock() {
  try {
    context ??= new AudioContext();
    if (context.state === 'suspended') context.resume().catch(() => {});
  } catch {
    // No audio here: the app stays silent.
  }
}

// A knock: a short burst of filtered noise over a low thump that falls in pitch.
function knock(at, { pitch = 190, tone = 1700, volume = 0.5 } = {}) {
  const length = 0.07;
  const noise = context.createBufferSource();
  noise.buffer = context.createBuffer(1, Math.ceil(length * context.sampleRate), context.sampleRate);
  const samples = noise.buffer.getChannelData(0);
  for (let i = 0; i < samples.length; i++) samples[i] = (Math.random() * 2 - 1) * (1 - i / samples.length) ** 4;
  const filter = new BiquadFilterNode(context, { type: 'bandpass', frequency: tone, Q: 1.2 });
  noise.connect(filter).connect(new GainNode(context, { gain: volume })).connect(context.destination);
  noise.start(at);
  ring(at, pitch, length, volume, pitch * 0.6);
}

// A sine note that fades out, sliding to `end` Hz.
function ring(at, pitch, length, volume, end = pitch) {
  const oscillator = new OscillatorNode(context, { frequency: pitch });
  oscillator.frequency.exponentialRampToValueAtTime(end, at + length);
  const gain = new GainNode(context, { gain: 0 });
  gain.gain.setValueAtTime(volume, at);
  gain.gain.exponentialRampToValueAtTime(0.001, at + length);
  oscillator.connect(gain).connect(context.destination);
  oscillator.start(at);
  oscillator.stop(at + length);
}

// kind: 'move', 'capture' or 'end'.
export function play(kind) {
  if (context?.state !== 'running') return;
  const now = context.currentTime;
  if (kind === 'capture') {
    knock(now, { tone: 2600, pitch: 240, volume: 0.55 });
    knock(now + 0.055, { volume: 0.35 });
  } else {
    knock(now);
  }
  if (kind === 'end') {
    ring(now + 0.14, 440, 0.35, 0.16);
    ring(now + 0.3, 330, 0.6, 0.16);
  }
}
