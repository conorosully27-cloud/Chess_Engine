// Runs the engine (../../engine-2, C++ compiled to WebAssembly by its
// scripts/build_wasm.sh) in a background thread, so the board stays
// responsive while it thinks. Messages in:
//   { id, type: 'analyse', history, fen, timeMs, depth, lines }  the `lines` best moves
//   { id, type: 'play', history, fen, timeMs }                   pick a move for a game
// where `history` is the game's moves as UCI from `fen` (if given) or the
// starting position. Messages out: { id, type: 'info', lines } after each
// depth, the best line first (see uci-info.js for their shape), then
// { id, type: 'done', bestMove }. The search runs on this worker's thread;
// to stop early the page ends the worker.

import createEngine2 from './engine2/engine2.js';
import { parseInfo } from './uci-info.js';
import { bookMove, positionFromHistory } from '../src/engine/index.js';
import { parseUci } from '../src/index.js';

let onLine = null;
// Loading is asynchronous: the handler below is attached at once (a message
// arriving while nothing listens would be lost) and waits for it.
const ready = createEngine2({ onInfo: (line) => onLine?.(line) }).then((engine) => {
  engine._engine_init(32);
  return engine.cwrap('engine_go', 'string', ['string', 'number', 'number', 'number']);
});

self.onmessage = async ({ data }) => {
  const { id, type, history, fen, timeMs, depth = 0, lines = 1 } = data;
  const pos = positionFromHistory(history, fen);
  if (type === 'play' && !fen) {
    // A book move in the opening, for variety.
    const book = bookMove(history);
    if (book && parseUci(pos, book) !== null) {
      self.postMessage({ id, type: 'done', bestMove: book });
      return;
    }
  }
  const go = await ready;
  // The engine sends one info line per move; pass them on a depth at a time.
  const count = Math.min(lines, pos.legalMoves().length);
  const found = [];
  onLine = (line) => {
    const info = parseInfo(line);
    if (!info?.bestMove) return;
    found[info.rank - 1] = info;
    if (info.rank === count) self.postMessage({ id, type: 'info', lines: found });
  };
  const moves = history.join(' ');
  const reply = go(fen ? `fen ${fen} moves ${moves}` : moves, timeMs, depth, count);
  onLine = null;
  const move = reply.split(' ')[1];
  self.postMessage({ id, type: 'done', bestMove: move && move !== '0000' ? move : null });
};
