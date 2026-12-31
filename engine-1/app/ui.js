// Board UI: renders the game and turns pointer input into moves.
//
// Two ways to move, working the same with mouse, touch and pen (Pointer Events):
//   - drag a piece and drop it on a legal square;
//   - tap a piece, then tap a legal square.
// Only the player to move can pick pieces up. Legal squares show a dot (or
// corner brackets for captures), and dropping anywhere illegal sends the
// piece back. The Style button picks the piece set and board colors.
//
// The engine runs in background workers (see engine-client.js): one plays its
// side when you play against it, the other powers the analysis panel.
//
// During a game the moves can be stepped back through too: `review` then
// holds a copy of the game at the position looked at, while the game itself
// goes on.
//
// Three screens: the home page (the app opens on it: new game options,
// continue, analysis board), the game, and the analysis board, where both
// sides move freely and the analysis is always on. The game and the
// analysis board each keep their own moves.

import { Game, PROMOTION_PIECES } from './game.js';
import { EngineClient } from './engine-client.js';
import { ENGINE2_NAME } from './engine2/version.js';
import * as sound from './sound.js';
import { keepAwake, letSleep } from './wake-lock.js';
import {
  Position, START_FEN, parseUci, EMPTY, QUEEN, ROOK, BISHOP, KNIGHT, PIECE_CHARS,
  makeSquare, fileOf, rankOf, squareName, moveFrom, moveTo, movePromotion,
} from '../src/index.js';

const STORAGE_KEY = 'chess-engine/game';
const STYLE_KEY = 'chess-engine/style';
const DRAG_THRESHOLD = 4; // CSS px a press must travel before it counts as a drag
const ANALYSIS_LIMITS = { timeMs: 30000, depth: 40 }; // then it stops, to save battery
const ENGINE_MIN_DELAY = 500; // ms, so instant (book) replies don't feel abrupt
const PV_PLIES = 12; // moves of the engine's best line to show; the others get what fits
const MAX_LINES = 5; // best moves the analysis can show
const DEFAULT_LINES = 3;
const reducedMotion = window.matchMedia('(prefers-reduced-motion: reduce)');
const PIECE_NAMES = { [QUEEN]: 'Queen', [ROOK]: 'Rook', [BISHOP]: 'Bishop', [KNIGHT]: 'Knight' };

const $ = (id) => document.getElementById(id);
const boardEl = $('board');
const promotionEl = $('promotion');
const promotionChoicesEl = $('promotion-choices');
const statusEl = $('status');
const statusHeadlineEl = $('status-headline');
const statusDetailEl = $('status-detail');
const statusMaterialEl = $('status-material');
const thinkBarEl = $('think-bar');
const statusMoveEl = $('status-move');
const turnMarkEl = $('turn-mark');
const ranksEl = $('ranks');
const filesEl = $('files');
const movesEl = $('moves');
const movesEmptyEl = $('moves-empty');
const takeBackButton = $('take-back');
const flipButton = $('flip');
const homeEl = $('home');
const gameEl = $('game');
const homeButton = $('home-button');
const continueButton = $('continue-game');
const styleButton = $('style-button');
const styleSheetEl = $('style-sheet');
const pieceOptionsEl = $('piece-options');
const boardOptionsEl = $('board-options');
const arrowsEl = $('arrows');
const analysisToggle = $('analysis-toggle');
const analysisBodyEl = $('analysis-body');
const analysisMetaEl = $('analysis-meta');
const evalFillEl = $('eval-fill');
const linesEl = $('lines');
const linesValueEl = $('lines-value');
const fewerLinesButton = $('lines-fewer');
const moreLinesButton = $('lines-more');
const resignButton = $('resign');
const rematchButton = $('rematch');
const startButton = $('start-game');
const resetButton = $('reset-board');
const pgnSheetEl = $('pgn-sheet');
const pgnTextEl = $('pgn-text');
const pgnCopyButton = $('pgn-copy');
const fenCopyButton = $('fen-copy');
const soundOptionsEl = $('sound-options');
const importSheetEl = $('import-sheet');
const importTextEl = $('import-text');
const importNoteEl = $('import-note');

// Piece sets live in app/pieces/<id>/ (drawn by scripts/build-pieces.js);
// board schemes are defined in style.css under [data-board="<id>"].
const PIECE_SETS = [
  { id: 'ink', name: 'Ink' },
  { id: 'soft', name: 'Soft' },
  { id: 'tokens', name: 'Tokens' },
  { id: 'bauhaus', name: 'Bauhaus' },
  { id: 'pixel', name: 'Pixel' },
];
const BOARDS = [
  { id: 'walnut', name: 'Walnut' },
  { id: 'stone', name: 'Stone' },
  { id: 'lagoon', name: 'Lagoon' },
  { id: 'coral', name: 'Coral' },
  { id: 'midnight', name: 'Midnight' },
];
const PIECES_URL = new URL('./pieces/', import.meta.url);
let pieceSet = PIECE_SETS[0].id;

// 'wK', 'bN', ... (matches the image file names), or '' for an empty square.
function pieceName(piece) {
  return piece === EMPTY ? '' : (piece & 8 ? 'b' : 'w') + PIECE_CHARS[piece & 7];
}

// SAN as figurine notation: "Nf3" becomes a knight symbol + "f3". The
// letter stays in the text for screen readers and copying.
function figurines(san) {
  return san.split(/([KQRBN])/).filter(Boolean).map((part) => {
    if (!/^[KQRBN]$/.test(part)) return document.createTextNode(part);
    const fig = Object.assign(document.createElement('span'), { className: 'fig' });
    fig.dataset.fig = part;
    fig.append(Object.assign(document.createElement('span'), { className: 'visually-hidden', textContent: part }));
    return fig;
  });
}

// Shows piece `name` ('wK', ...) on an element, from `set`; '' clears it.
function paintPiece(el, name, set = pieceSet) {
  if (el.dataset.piece === name && el.dataset.set === set) return;
  el.dataset.piece = name;
  el.dataset.set = set;
  el.style.backgroundImage = name ? `url("${new URL(`${set}/${name}.svg`, PIECES_URL)}")` : '';
}

function loadStyle() {
  const style = { pieces: PIECE_SETS[0].id, board: BOARDS[0].id, sound: true };
  try {
    const saved = JSON.parse(localStorage.getItem(STYLE_KEY));
    if (PIECE_SETS.some((s) => s.id === saved?.pieces)) style.pieces = saved.pieces;
    if (BOARDS.some((b) => b.id === saved?.board)) style.board = saved.board;
    if (saved?.sound === false) style.sound = false;
  } catch {
    // Storage unavailable or corrupt: use the defaults.
  }
  return style;
}

function loadSaved() {
  try {
    const saved = JSON.parse(localStorage.getItem(STORAGE_KEY));
    if (saved && Array.isArray(saved.moves)) return { ...DEFAULT_SAVE, ...saved };
  } catch {
    // Storage unavailable or corrupt: start fresh.
  }
  return { ...DEFAULT_SAVE };
}

const DEFAULT_SAVE = {
  moves: [], analysisMoves: [], analysisFen: undefined, flipped: false, opponent: 'engine', human: 'w', thinkMs: 5000,
  analysis: false, analysisLines: DEFAULT_LINES,
};

class BoardUI {
  constructor() {
    const saved = loadSaved();
    // 'home', 'play' (the game) or 'analysis' (the analysis board).
    this.mode = 'home';
    this.games = { play: Game.fromUci(saved.moves), analysis: Game.fromUci(saved.analysisMoves, saved.analysisFen) };
    this.games.analysis.goTo(saved.analysisPly ?? Infinity);
    if (saved.resigned) this.games.play.resign(saved.resigned);
    this.review = null; // a copy of the game at an earlier position, while looking back
    this.confirming = null; // { button, label, timer } after the first of two presses
    this.flipped = Boolean(saved.flipped);
    // opponent: 'friend' (both sides on this device) or 'engine'.
    // human: the side you play against it, 'w' or 'b'; color: what was picked
    // for that, which can also be 'random'.
    this.settings = { opponent: saved.opponent, human: saved.human, color: saved.color ?? saved.human, thinkMs: saved.thinkMs };
    this.analysisOn = Boolean(saved.analysis);
    this.lineCount = Math.min(MAX_LINES, Math.max(1, Math.trunc(saved.analysisLines) || DEFAULT_LINES));
    this.player = new EngineClient(); // plays the engine's moves
    this.analyst = new EngineClient(); // runs the analysis panel
    this.thinkingFor = null; // the position (UCI history) the player is thinking about
    this.analysingFor = null; // the position and number of lines the analysis is for
    this.analysis = null; // the latest { lines, done }, best line first, or null
    this.engineError = false;
    this.selected = -1; // square of the picked-up piece, or -1
    this.drag = null; // in-progress press/drag, see onPointerDown
    this.ghost = null; // the piece image that follows the pointer while dragging
    this.pendingPromotion = null; // { from, to } while the promotion picker is open
    this.squareEls = new Map(); // 0x88 square -> element

    document.addEventListener('pointerdown', () => {
      sound.unlock();
      if (this.mode !== 'home') keepAwake();
    }, { capture: true });
    document.addEventListener('visibilitychange', () => {
      if (document.visibilityState === 'visible' && this.mode !== 'home') keepAwake();
    });
    window.addEventListener('popstate', (e) => this.onBack(e.state));
    boardEl.addEventListener('pointerdown', (e) => this.onPointerDown(e));
    boardEl.addEventListener('pointermove', (e) => this.onPointerMove(e));
    boardEl.addEventListener('pointerup', (e) => this.onPointerUp(e));
    boardEl.addEventListener('pointercancel', (e) => this.onPointerCancel(e));
    boardEl.addEventListener('contextmenu', (e) => e.preventDefault());
    promotionEl.addEventListener('click', (e) => {
      const choice = e.target.closest('[data-promotion]');
      if (choice) this.finishPromotion(Number(choice.dataset.promotion));
      else this.cancelPromotion();
    });
    document.addEventListener('keydown', (e) => {
      // Arrow keys step through the moves, Home and End go to their ends, and
      // F flips the board.
      const typing = e.target.closest?.('textarea, input');
      const sheetOpen = !styleSheetEl.hidden || !pgnSheetEl.hidden || !importSheetEl.hidden;
      const plain = !typing && !sheetOpen && !e.ctrlKey && !e.metaKey && !e.altKey;
      const steps = {
        ArrowLeft: this.view.ply - 1, ArrowRight: this.view.ply + 1, Home: 0, End: this.game.lineLength,
      };
      if (plain && this.mode !== 'home' && Object.hasOwn(steps, e.key)) {
        e.preventDefault();
        this.navigate(steps[e.key]);
        return;
      }
      if (plain && this.mode !== 'home' && !this.drag && !this.pendingPromotion && e.key.toLowerCase() === 'f') {
        this.flip();
        return;
      }
      if (e.key !== 'Escape') return;
      if (!styleSheetEl.hidden) this.closeStyle();
      else if (!pgnSheetEl.hidden) this.closePgn();
      else if (!importSheetEl.hidden) this.closeImport();
      else if (this.pendingPromotion) this.cancelPromotion();
      else if (this.selected >= 0 && !this.drag) this.select(-1);
      else if (this.review) this.navigate(this.game.ply);
    });
    takeBackButton.addEventListener('click', () => this.takeBack());
    flipButton.addEventListener('click', () => this.flip());
    resignButton.addEventListener('click', () => this.resign());
    rematchButton.addEventListener('click', () => this.startGame());
    $('export-pgn').addEventListener('click', () => this.openPgn());
    $('pgn-done').addEventListener('click', () => this.closePgn());
    pgnCopyButton.addEventListener('click', () => this.copyText(pgnCopyButton, 'PGN', this.pgnText));
    fenCopyButton.addEventListener('click', () => this.copyText(fenCopyButton, 'FEN', this.view.pos.fen()));
    pgnSheetEl.addEventListener('click', (e) => {
      if (e.target === pgnSheetEl) this.closePgn();
    });
    homeButton.addEventListener('click', () => {
      this.showHome();
      this.stepBack('screen');
      (continueButton.hidden ? startButton : continueButton).focus({ preventScroll: true });
    });
    continueButton.addEventListener('click', () => this.show('play'));
    $('open-analysis').addEventListener('click', () => this.show('analysis'));
    $('analyse-game').addEventListener('click', () => this.analyseGame());
    resetButton.addEventListener('click', () => this.resetAnalysisBoard());
    $('nav-start').addEventListener('click', () => this.navigate(0));
    $('nav-back').addEventListener('click', () => this.navigate(this.view.ply - 1));
    $('nav-forward').addEventListener('click', () => this.navigate(this.view.ply + 1));
    $('nav-end').addEventListener('click', () => this.navigate(this.game.lineLength));
    movesEl.addEventListener('click', (e) => {
      const cell = e.target.closest('[data-ply]');
      if (cell) this.navigate(Number(cell.dataset.ply) + 1);
    });
    $('import-button').addEventListener('click', () => this.openImport());
    $('import-cancel').addEventListener('click', () => this.closeImport());
    $('import-load').addEventListener('click', () => this.loadImport());
    importSheetEl.addEventListener('click', (e) => {
      if (e.target === importSheetEl) this.closeImport();
    });
    analysisToggle.addEventListener('click', () => this.setAnalysis(!this.analysisOn));
    fewerLinesButton.addEventListener('click', () => this.setLineCount(this.lineCount - 1));
    moreLinesButton.addEventListener('click', () => this.setLineCount(this.lineCount + 1));
    linesEl.addEventListener('click', (e) => {
      const row = e.target.closest('button.line');
      if (row) this.playLine(Number(row.dataset.index));
    });
    startButton.addEventListener('click', () => this.startNewGame());
    $('home-engine').textContent = ENGINE2_NAME;
    homeEl.addEventListener('click', (e) => {
      const choice = e.target.closest('.segmented button');
      if (choice) {
        for (const b of choice.parentElement.children) b.setAttribute('aria-pressed', String(b === choice));
        this.updateNewGameForm();
      }
    });

    this.style = loadStyle();
    this.applyStyle();
    styleButton.addEventListener('click', () => (styleSheetEl.hidden ? this.openStyle() : this.closeStyle()));
    soundOptionsEl.addEventListener('click', (e) => {
      const choice = e.target.closest('button');
      if (!choice) return;
      this.style.sound = choice.dataset.value === 'on';
      this.applyStyle();
      this.buildStyleOptions();
      if (this.style.sound) sound.play('move');
    });
    $('style-done').addEventListener('click', () => this.closeStyle());
    // The backdrop is transparent: a tap outside the sheet closes it.
    styleSheetEl.addEventListener('click', (e) => {
      if (e.target === styleSheetEl) this.closeStyle();
    });

    this.buildBoard();
    this.remember('replaceState', { screen: 'home' });
    this.showHome();
  }

  // The game or the analysis board, whichever is on screen.
  get game() {
    return this.mode === 'analysis' ? this.games.analysis : this.games.play;
  }

  // The game at the position on the board: an earlier one while looking back.
  get view() {
    return this.review ?? this.game;
  }

  // ---------------------------------------------------------------- geometry

  // Screen column/row (0-7, from the top left) of a square.
  col(sq) {
    return this.flipped ? 7 - fileOf(sq) : fileOf(sq);
  }

  row(sq) {
    return this.flipped ? rankOf(sq) : 7 - rankOf(sq);
  }

  // The square under a screen point, or -1 if it's off the board.
  squareAt(x, y) {
    const rect = boardEl.getBoundingClientRect();
    const col = Math.floor(((x - rect.left) / rect.width) * 8);
    const row = Math.floor(((y - rect.top) / rect.height) * 8);
    if (col < 0 || col > 7 || row < 0 || row > 7) return -1;
    return makeSquare(this.flipped ? 7 - col : col, this.flipped ? row : 7 - row);
  }

  // ---------------------------------------------------------------- rendering

  buildBoard() {
    boardEl.replaceChildren();
    this.squareEls.clear();
    for (let row = 0; row < 8; row++) {
      for (let col = 0; col < 8; col++) {
        const file = this.flipped ? 7 - col : col;
        const rank = this.flipped ? row : 7 - row;
        const sq = makeSquare(file, rank);
        const el = document.createElement('div');
        el.className = `square ${(file + rank) % 2 ? 'light' : 'dark'}`;
        el.dataset.square = squareName(sq);
        el.append(Object.assign(document.createElement('div'), { className: 'piece' }));
        boardEl.append(el);
        this.squareEls.set(sq, el);
      }
    }
    // Coordinates in the margin, as a printed diagram has them.
    const label = (text) => Object.assign(document.createElement('span'), { textContent: text });
    const ranks = [8, 7, 6, 5, 4, 3, 2, 1];
    const files = [...'abcdefgh'];
    if (this.flipped) {
      ranks.reverse();
      files.reverse();
    }
    ranksEl.replaceChildren(...ranks.map(label));
    filesEl.replaceChildren(...files.map(label));
  }

  render() {
    homeEl.hidden = this.mode !== 'home';
    gameEl.hidden = this.mode === 'home';
    gameEl.dataset.mode = this.mode;
    if (this.mode === 'home') {
      this.save();
      this.syncEngines();
      letSleep();
      return;
    }
    keepAwake();
    const game = this.game;
    const view = this.view;
    const board = view.pos.board;
    const targets = this.selected >= 0 ? view.targets(this.selected) : new Set();
    const last = view.lastMove;
    const checked = view.checkedKingSquare();

    for (const [sq, el] of this.squareEls) {
      const piece = board[sq];
      paintPiece(el.lastElementChild, pieceName(piece));
      el.classList.toggle('is-last', last !== null && (sq === moveFrom(last) || sq === moveTo(last)));
      el.classList.toggle('is-selected', sq === this.selected);
      el.classList.toggle('is-target', targets.has(sq));
      el.classList.toggle('is-occupied', piece !== EMPTY);
      el.classList.toggle('is-check', sq === checked);
      el.classList.toggle('is-movable', this.canPlayerMove(sq));
      el.classList.toggle('is-drag-origin', Boolean(this.drag?.active) && sq === this.drag.from);
      el.classList.toggle('is-hover', Boolean(this.drag?.active) && sq === this.drag.hover && targets.has(sq));
    }

    let { headline, detail, side, tone } = game.describe();
    if (this.vsEngine) {
      // Speak to the player: "Your move", "You win" rather than colors.
      const human = this.settings.human;
      if (!game.isOver) headline = game.turn === human ? 'Your move' : 'Thinking…';
      else if (game.status.reason === 'checkmate' || game.status.reason === 'resignation') {
        const humanWon = (game.status.result === '1-0') === (human === 'w');
        detail = detail.replace(/^(White|Black) wins/, humanWon ? 'You win' : 'Engine wins');
        if (game.status.reason === 'resignation') headline = humanWon ? 'Engine resigns' : 'You resigned';
      }
    }
    if (this.review) {
      detail = 'Looking back';
      tone = 'normal';
    }
    if (this.engineError) detail = 'The engine could not start in this browser';
    statusHeadlineEl.textContent = headline;
    statusDetailEl.textContent = detail;
    statusEl.dataset.tone = tone;
    statusMoveEl.textContent = `${this.mode === 'analysis' ? 'Analysis · ' : ''}Move ${view.pos.fullmoveNumber}`;
    const material = view.material;
    statusMaterialEl.textContent = material === 0 ? '' : `${material > 0 ? 'White' : 'Black'} +${Math.abs(material)}`;
    turnMarkEl.dataset.side = side;
    boardEl.setAttribute('aria-label', `Chess board. ${headline}${detail ? `. ${detail}` : ''}`);

    this.renderScoresheet();
    takeBackButton.disabled = !game.resigned && (this.vsEngine ? this.humanPlies() === 0 : game.ply === 0);
    $('nav-start').disabled = $('nav-back').disabled = view.ply === 0;
    $('nav-forward').disabled = $('nav-end').disabled = view.ply === game.lineLength;
    resignButton.disabled = game.isOver;
    rematchButton.hidden = !game.isOver;
    rematchButton.textContent = this.settings.opponent === 'engine' ? 'Rematch' : 'Play again';
    this.save();
    this.syncEngines();
    this.renderAnalysis();
    this.scrollToCurrentMove(); // last: the analysis takes some of the moves' room
  }

  // Each move is a button to go to it, and moves after the position on the
  // board (stepped back over) are dimmed.
  renderScoresheet() {
    const rows = this.game.scoresheet();
    const current = this.view.ply - 1; // index of the move that led here
    const offset = this.game.startsWithBlack ? 1 : 0; // the "…" cell before Black's first move
    movesEmptyEl.hidden = rows.length > 0;
    movesEl.replaceChildren(...rows.map((row, i) => {
      const li = document.createElement('li');
      const cell = (san, ply) => {
        const isMove = san && ply >= 0;
        const el = document.createElement(isMove ? 'button' : 'span');
        el.append(...figurines(san));
        if (isMove) {
          el.type = 'button';
          el.className = 'move-button';
          el.dataset.ply = ply;
          if (ply > current) el.classList.add('is-future');
        }
        if (isMove && ply === current) el.classList.add('is-latest');
        return el;
      };
      li.append(
        Object.assign(document.createElement('span'), { className: 'num', textContent: `${row.number}.` }),
        cell(row.white, i * 2 - offset),
        cell(row.black, i * 2 + 1 - offset),
      );
      return li;
    }));
  }

  scrollToCurrentMove() {
    const latest = movesEl.querySelector('.is-latest')?.closest('li');
    movesEl.scrollTop = latest ? latest.offsetTop - (movesEl.clientHeight - latest.offsetHeight) / 2 : 0;
  }

  // Shows the position after `ply` moves. The analysis board goes there; a
  // game stays where it is and a copy of it goes there instead.
  navigate(ply) {
    const from = this.view.ply;
    const target = Math.max(0, Math.min(ply, this.game.lineLength));
    if (target === from) return;
    if (this.pendingPromotion) this.cancelPromotion();
    if (this.mode === 'analysis') {
      this.game.goTo(target);
    } else if (target === this.game.ply) {
      this.review = null;
    } else {
      this.review ??= Game.fromUci(this.game.uciHistory(), this.game.startFen);
      this.review.goTo(target);
    }
    this.selected = -1;
    this.render();
    if (target === from + 1) this.moveShown(true);
  }

  // After a move appeared on the board: its sound, and its slide.
  moveShown(animate) {
    const view = this.view;
    if (this.style.sound) sound.play(view.isOver ? 'end' : /x/.test(view.sanHistory.at(-1)) ? 'capture' : 'move');
    if (animate) this.animateMove(moveFrom(view.lastMove), moveTo(view.lastMove));
  }

  // Slides the piece that just landed on `to` from `from`, for tap moves.
  // (A dragged piece is already where the player dropped it.)
  animateMove(from, to) {
    if (reducedMotion.matches) return;
    const pieceEl = this.squareEls.get(to).lastElementChild;
    const dx = (this.col(from) - this.col(to)) * 100;
    const dy = (this.row(from) - this.row(to)) * 100;
    pieceEl.style.zIndex = 4; // above the other pieces it passes over
    const animation = pieceEl.animate(
      [{ transform: `translate(${dx}%, ${dy}%)` }, { transform: 'translate(0, 0)' }],
      { duration: 160, easing: 'ease-out' },
    );
    animation.onfinish = animation.oncancel = () => pieceEl.style.removeProperty('z-index');
  }

  save() {
    try {
      localStorage.setItem(STORAGE_KEY, JSON.stringify({
        moves: this.games.play.uciHistory(),
        analysisMoves: this.games.analysis.lineUci(),
        analysisFen: this.games.analysis.startFen,
        analysisPly: this.games.analysis.ply,
        flipped: this.flipped,
        ...this.settings,
        analysis: this.analysisOn,
        analysisLines: this.lineCount,
        resigned: this.games.play.resigned,
      }));
    } catch {
      // Storage unavailable (private browsing): the game just won't survive a reload.
    }
  }

  // ---------------------------------------------------------------- input

  select(sq) {
    this.selected = sq;
    this.render();
  }

  onPointerDown(e) {
    if (e.button !== 0 || this.drag || this.pendingPromotion) return;
    const sq = this.squareAt(e.clientX, e.clientY);
    if (sq < 0) return;
    e.preventDefault();
    if (this.review) {
      this.navigate(this.game.ply); // back to the game, where moves are made
      return;
    }

    // Second tap of a tap-tap move.
    if (this.selected >= 0 && sq !== this.selected && this.game.targets(this.selected).has(sq)) {
      this.tryMove(this.selected, sq, { animate: true });
      return;
    }

    if (!this.canPlayerMove(sq)) {
      this.select(-1);
      return;
    }

    // Pick the piece up. Whether this becomes a drag or a tap is decided by
    // how far the pointer travels before it's released.
    this.drag = {
      pointerId: e.pointerId,
      from: sq,
      startX: e.clientX,
      startY: e.clientY,
      active: false,
      hover: -1,
      // Tapping the piece that's already selected puts it back down.
      deselectOnTap: sq === this.selected,
    };
    boardEl.setPointerCapture(e.pointerId);
    this.select(sq);
  }

  onPointerMove(e) {
    const drag = this.drag;
    if (!drag || e.pointerId !== drag.pointerId) return;
    if (!drag.active) {
      if (Math.hypot(e.clientX - drag.startX, e.clientY - drag.startY) < DRAG_THRESHOLD) return;
      drag.active = true;
      this.showGhost(drag.from);
      this.render();
    }
    this.moveGhost(e.clientX, e.clientY);
    const sq = this.squareAt(e.clientX, e.clientY);
    if (sq !== drag.hover) {
      const targets = this.game.targets(drag.from);
      this.squareEls.get(drag.hover)?.classList.remove('is-hover');
      if (targets.has(sq)) this.squareEls.get(sq).classList.add('is-hover');
      drag.hover = sq;
    }
  }

  onPointerUp(e) {
    const drag = this.drag;
    if (!drag || e.pointerId !== drag.pointerId) return;
    this.drag = null;
    if (drag.active) {
      this.hideGhost();
      const sq = this.squareAt(e.clientX, e.clientY);
      if (sq !== drag.from && this.game.targets(drag.from).has(sq)) {
        this.tryMove(drag.from, sq, { animate: false });
        return;
      }
      // Dropped somewhere illegal: the piece returns and stays selected.
    } else if (drag.deselectOnTap) {
      this.selected = -1;
    }
    this.render();
  }

  onPointerCancel(e) {
    if (!this.drag || e.pointerId !== this.drag.pointerId) return;
    this.drag = null;
    this.hideGhost();
    this.render();
  }

  showGhost(from) {
    const size = boardEl.getBoundingClientRect().width / 8;
    this.ghost = document.createElement('div');
    this.ghost.className = 'piece ghost';
    paintPiece(this.ghost, pieceName(this.game.pos.board[from]));
    this.ghost.style.width = this.ghost.style.height = `${size}px`;
    this.ghostSize = size;
    document.body.append(this.ghost);
  }

  moveGhost(x, y) {
    const half = this.ghostSize / 2;
    this.ghost.style.transform = `translate(${x - half}px, ${y - half}px)`;
  }

  hideGhost() {
    this.ghost?.remove();
    this.ghost = null;
  }

  tryMove(from, to, { animate }) {
    const result = this.game.play(from, to);
    if (result === 'promotion') {
      this.askPromotion(from, to);
      return;
    }
    this.selected = -1;
    this.render();
    if (result === 'moved') this.moveShown(animate);
  }

  // ---------------------------------------------------------------- promotion

  askPromotion(from, to) {
    this.pendingPromotion = { from, to };
    const color = this.game.turn;
    promotionChoicesEl.replaceChildren(...PROMOTION_PIECES.map((type) => {
      const button = document.createElement('button');
      button.type = 'button';
      button.className = 'promotion-choice';
      button.dataset.promotion = type;
      button.setAttribute('aria-label', PIECE_NAMES[type]);
      button.append(Object.assign(document.createElement('div'), { className: 'piece' }));
      paintPiece(button.firstChild, color + PIECE_CHARS[type]);
      return button;
    }));
    promotionEl.hidden = false;
    promotionChoicesEl.firstChild.focus({ preventScroll: true });
    this.render();
  }

  finishPromotion(type) {
    const { from, to } = this.pendingPromotion;
    this.pendingPromotion = null;
    promotionEl.hidden = true;
    this.game.play(from, to, type);
    this.selected = -1;
    this.render();
    this.moveShown(false);
  }

  cancelPromotion() {
    this.pendingPromotion = null;
    promotionEl.hidden = true;
    this.render();
  }

  // ---------------------------------------------------------------- controls

  takeBack() {
    if (this.pendingPromotion) this.cancelPromotion();
    this.review = null;
    if (this.game.resigned) {
      this.game.takeBack(); // withdraws the resignation; play resumes
    } else if (this.vsEngine) {
      // Undo back to before your last move (taking back the engine's reply too).
      if (this.humanPlies() === 0) return;
      this.player.stop();
      this.thinkingFor = null;
      do this.game.takeBack(); while (this.game.turn !== this.settings.human);
    } else {
      this.game.takeBack();
    }
    this.selected = -1;
    this.render();
  }

  flip() {
    this.flipped = !this.flipped;
    this.buildBoard();
    this.render();
  }

  // ---------------------------------------------------------------- resign and PGN

  // Resigning ends the game, so it takes a second tap to confirm. Against the
  // engine you resign; between friends, the player whose turn it is does.
  resign() {
    if (this.game.isOver) return;
    if (!this.confirm(resignButton, 'Tap to resign')) return;
    if (this.pendingPromotion) this.cancelPromotion();
    this.review = null;
    this.player.stop();
    this.thinkingFor = null;
    this.game.resign(this.vsEngine ? this.settings.human : this.game.turn);
    this.selected = -1;
    this.render();
    if (this.style.sound) sound.play('end');
  }

  // For what can't be undone: true on the second press of `button` within 3
  // seconds. The first turns its text into `prompt`.
  confirm(button, prompt) {
    const confirmed = this.confirming?.button === button;
    this.cancelConfirm();
    if (confirmed) return true;
    this.confirming = { button, label: button.textContent, timer: setTimeout(() => this.cancelConfirm(), 3000) };
    button.dataset.confirm = 'true';
    button.textContent = prompt;
    return false;
  }

  cancelConfirm() {
    if (!this.confirming) return;
    const { button, label, timer } = this.confirming;
    clearTimeout(timer);
    delete button.dataset.confirm;
    button.textContent = label;
    this.confirming = null;
  }

  openPgn() {
    const names = this.vsEngine
      ? (this.settings.human === 'w' ? { white: 'You', black: ENGINE2_NAME } : { white: ENGINE2_NAME, black: 'You' })
      : { white: 'White', black: 'Black' };
    const event = this.mode === 'analysis' ? 'Analysis' : this.vsEngine ? 'Game vs engine' : 'Casual game';
    this.pgnText = this.game.pgn({ ...names, event });
    pgnTextEl.value = this.pgnText;
    pgnCopyButton.textContent = 'Copy PGN';
    fenCopyButton.textContent = 'Copy FEN';
    $('pgn-note').textContent = 'PGN is the whole game, FEN just the position on the board. Paste either into Lichess, Chess.com or any chess app.';
    this.openSheet(pgnSheetEl);
    pgnCopyButton.focus({ preventScroll: true });
  }

  closePgn() {
    this.closeSheet(pgnSheetEl);
    $('export-pgn').focus({ preventScroll: true });
  }

  async copyText(button, name, text) {
    try {
      await navigator.clipboard.writeText(text);
      pgnCopyButton.textContent = 'Copy PGN';
      fenCopyButton.textContent = 'Copy FEN';
      button.textContent = `${name} copied`;
    } catch {
      // Clipboard refused: select the text so it can be copied by hand.
      pgnTextEl.value = text;
      pgnTextEl.focus();
      pgnTextEl.select();
      $('pgn-note').textContent = `Copying was blocked here. The ${name} is selected: use your device's Copy.`;
    }
  }

  // ---------------------------------------------------------------- the Back button

  // The browser's (or Android's) Back closes an open sheet, or goes from a
  // board to the home page. Leaving home and opening a sheet each add a step
  // to the page's history, as { screen, sheet }.
  remember(how, state) {
    try {
      window.history[how](state, '');
    } catch {
      // Not allowed here: Back leaves the app, as it would anyway.
    }
  }

  // Something closed by its own button: drop the history step it had added.
  stepBack(kind) {
    const state = window.history.state;
    if (kind === 'sheet' ? state?.sheet : state?.screen && state.screen !== 'home') window.history.back();
  }

  // The history is now at `state`: show what belongs there.
  onBack(state) {
    for (const sheet of [styleSheetEl, pgnSheetEl, importSheetEl]) sheet.hidden = true;
    styleButton.setAttribute('aria-expanded', 'false');
    const screen = state?.screen ?? 'home';
    if (screen === this.mode) return;
    if (screen === 'home') this.showHome();
    else if (this.mode !== 'home') this.show(screen);
    else this.remember('replaceState', { screen: 'home' }); // Forward from home: stay
  }

  openSheet(sheet) {
    sheet.hidden = false;
    this.remember('pushState', { screen: this.mode, sheet: true });
  }

  closeSheet(sheet) {
    sheet.hidden = true;
    this.stepBack('sheet');
  }

  // ---------------------------------------------------------------- screens

  // (Leaving home is a step the device's Back button takes back.)
  show(mode) {
    if (this.pendingPromotion) this.cancelPromotion();
    this.cancelConfirm();
    this.review = null;
    evalFillEl.style.width = '50%'; // not the last board's evaluation
    if (mode !== 'home') this.remember(this.mode === 'home' ? 'pushState' : 'replaceState', { screen: mode });
    this.mode = mode;
    this.selected = -1;
    this.render();
    window.scrollTo(0, 0);
  }

  // The home page, its options set to the current game's.
  showHome() {
    const press = (group, value) => {
      for (const b of $(group).children) b.setAttribute('aria-pressed', String(b.dataset.value === String(value)));
    };
    press('opponent-options', this.settings.opponent);
    press('color-options', this.settings.color);
    press('time-options', this.settings.thinkMs);
    this.updateNewGameForm();
    const game = this.games.play;
    continueButton.hidden = game.ply === 0 && !game.resigned;
    continueButton.querySelector('.continue-label').textContent = game.isOver ? 'Back to last game' : 'Continue game';
    const against = this.settings.opponent === 'engine' ? `vs ${ENGINE2_NAME}` : 'vs a friend';
    $('continue-detail').textContent = `Move ${game.pos.fullmoveNumber} · ${against}`;
    this.show('home');
  }

  updateNewGameForm() {
    const opponent = $('opponent-options').querySelector('[aria-pressed="true"]').dataset.value;
    $('engine-settings').hidden = opponent !== 'engine';
  }

  // The analysis board, from the game's current position.
  analyseGame() {
    this.games.analysis = Game.fromUci(this.games.play.uciHistory());
    this.games.analysis.goTo(this.view.ply);
    this.show('analysis');
  }

  // Back to the standard starting position (also after an imported one).
  resetAnalysisBoard() {
    const game = this.games.analysis;
    if ((game.lineLength > 0 || game.startFen !== START_FEN) && !this.confirm(resetButton, 'Tap to reset')) return;
    if (this.pendingPromotion) this.cancelPromotion();
    this.games.analysis = new Game();
    this.selected = -1;
    this.render();
  }

  openImport() {
    importNoteEl.classList.remove('is-error');
    importNoteEl.textContent = 'A FEN sets up a position; a PGN replays its moves (comments and variations are skipped).';
    this.openSheet(importSheetEl);
    importTextEl.focus({ preventScroll: true });
  }

  closeImport() {
    this.closeSheet(importSheetEl);
    $('import-button').focus({ preventScroll: true });
  }

  loadImport() {
    let game;
    try {
      game = Game.fromText(importTextEl.value);
    } catch (error) {
      importNoteEl.classList.add('is-error');
      importNoteEl.textContent = error.message;
      return;
    }
    if (this.pendingPromotion) this.cancelPromotion();
    this.games.analysis = game;
    importTextEl.value = '';
    this.closeImport();
    this.selected = -1;
    this.render();
  }

  // From the home page's options. A game still going on is only given up on
  // a second press.
  startNewGame() {
    const going = this.games.play.ply > 0 && !this.games.play.isOver;
    if (going && !this.confirm(startButton, 'Tap to end current game')) return;
    const chosen = (group) => $(group).querySelector('[aria-pressed="true"]').dataset.value;
    const color = chosen('color-options');
    this.settings = {
      opponent: chosen('opponent-options'),
      human: color,
      color,
      thinkMs: Number(chosen('time-options')),
    };
    this.startGame();
  }

  // A new game with the current settings (also for a rematch).
  startGame() {
    if (this.settings.color === 'random') this.settings.human = Math.random() < 0.5 ? 'w' : 'b';
    if (this.pendingPromotion) this.cancelPromotion();
    this.player.stop();
    this.analyst.stop();
    this.thinkingFor = this.analysingFor = null;
    this.analysis = null;
    this.games.play.reset();
    this.engineError = false;
    // Playing Black against the engine, see the board from Black's side.
    const flipped = this.settings.opponent === 'engine' && this.settings.human === 'b';
    if (flipped !== this.flipped) {
      this.flipped = flipped;
      this.buildBoard();
    }
    this.show('play');
  }

  // ---------------------------------------------------------------- engine

  // Only on the game screen: on the home page the engine waits.
  get vsEngine() {
    return this.mode === 'play' && this.settings.opponent === 'engine';
  }

  // The analysis panel: always on the analysis board, switchable in a game.
  get analysisShown() {
    return this.mode === 'analysis' || (this.mode === 'play' && this.analysisOn);
  }

  get engineToMove() {
    return this.vsEngine && !this.game.isOver && this.game.turn !== this.settings.human;
  }

  canPlayerMove(sq) {
    return !this.review && this.game.canMoveFrom(sq) && !this.engineToMove;
  }

  // Moves the human has made in an engine game.
  humanPlies() {
    const ply = this.game.ply;
    return this.settings.human === 'w' ? Math.ceil(ply / 2) : Math.floor(ply / 2);
  }

  // Starts or stops the two engines to match the current position: the player
  // when it's the engine's turn, the analysis whenever it's switched on (but
  // not while the engine is thinking, so they don't share the CPU).
  // Identifies the position on the board: where the game started, and its moves.
  positionKey(game) {
    return `${game.startFen}|${game.uciHistory().join(' ')}`;
  }

  syncEngines() {
    // The workers take the moves from the standard start, or from a FEN.
    const request = (game) => ({ history: game.uciHistory(), fen: game.startFen === START_FEN ? undefined : game.startFen });

    if (this.engineToMove) {
      const key = this.positionKey(this.game);
      if (this.thinkingFor !== key) {
        this.thinkingFor = key;
        this.showThinking(true);
        const started = performance.now();
        this.player.run({ type: 'play', ...request(this.game), timeMs: this.settings.thinkMs }, {
          onDone: (bestMove) => {
            const wait = Math.max(0, ENGINE_MIN_DELAY - (performance.now() - started));
            setTimeout(() => this.playEngineMove(key, bestMove), wait);
          },
          onError: () => this.engineFailed(),
        });
      }
    } else if (this.thinkingFor !== null) {
      this.player.stop();
      this.thinkingFor = null;
    }
    if (!this.engineToMove) this.showThinking(false);

    // The analysis is of the position on the board.
    const analyse = this.analysisShown && !this.engineToMove && !this.view.isOver;
    if (analyse) {
      const job = `${this.positionKey(this.view)}|${this.lineCount}`;
      if (this.analysingFor !== job) {
        this.analysingFor = job;
        this.analysis = null;
        this.analyst.run({ type: 'analyse', ...request(this.view), lines: this.lineCount, ...ANALYSIS_LIMITS }, {
          onInfo: (lines) => this.showAnalysis(job, { lines, done: false }),
          onDone: () => this.showAnalysis(job, { ...this.analysis, done: true }),
          onError: () => this.engineFailed(),
        });
      }
    } else if (this.analysingFor !== null) {
      this.analyst.stop();
      this.analysingFor = null;
      this.analysis = null;
    }
  }

  playEngineMove(key, uci) {
    // Ignore a reply to a position that has since changed (e.g. taken back).
    if (this.thinkingFor !== key || this.positionKey(this.games.play) !== key) return;
    this.thinkingFor = null;
    const move = uci && parseUci(this.game.pos, uci);
    if (!move) return;
    this.review = null; // looking back: return for the reply
    this.game.play(moveFrom(move), moveTo(move), movePromotion(move));
    this.selected = -1;
    this.render();
    this.moveShown(true);
  }

  // A bar that fills over the engine's thinking time.
  showThinking(on) {
    thinkBarEl.hidden = !on;
    if (!on) return;
    const [bar] = thinkBarEl.children;
    bar.style.animation = 'none';
    void bar.offsetWidth; // restarts the animation
    bar.style.animation = `think ${this.settings.thinkMs}ms linear forwards`;
  }

  engineFailed() {
    this.engineError = true;
    this.thinkingFor = this.analysingFor = null;
    this.render();
  }

  setAnalysis(on) {
    this.analysisOn = on;
    this.render();
  }

  setLineCount(count) {
    this.lineCount = Math.min(MAX_LINES, Math.max(1, count));
    this.render();
  }

  // Plays the first move of a line shown, on the analysis board.
  playLine(index) {
    const line = this.analysis?.lines[index];
    const move = line && parseUci(this.game.pos, line.bestMove);
    if (this.mode !== 'analysis' || !move || this.pendingPromotion) return;
    this.game.play(moveFrom(move), moveTo(move), movePromotion(move));
    this.selected = -1;
    this.render();
    this.moveShown(true);
  }

  showAnalysis(job, analysis) {
    if (this.analysingFor !== job || !analysis.lines) return;
    this.analysis = analysis;
    this.renderAnalysis();
  }

  renderAnalysis() {
    const shown = this.analysisShown;
    analysisToggle.hidden = this.mode === 'analysis';
    analysisToggle.setAttribute('aria-checked', String(this.analysisOn));
    analysisBodyEl.hidden = !shown;
    const lines = (shown && this.analysis?.lines) || [];
    this.renderArrows(lines.map((line) => line.bestMove));
    const depth = lines.length ? `Depth ${lines[0].depth}${this.analysis.done ? '' : '…'}` : '';
    analysisMetaEl.textContent = depth;
    if (!shown) return;

    linesValueEl.textContent = `${this.lineCount} ${this.lineCount === 1 ? 'line' : 'lines'}`;
    fewerLinesButton.disabled = this.lineCount === 1;
    moreLinesButton.disabled = this.lineCount === MAX_LINES;

    const { isOver, result } = this.view.status;
    if (isOver) evalFillEl.style.width = { '1-0': '100%', '0-1': '0%' }[result] ?? '50%';
    else if (lines.length) evalFillEl.style.width = `${(this.whiteShare(lines[0]) * 100).toFixed(1)}%`;
    // Otherwise the bar keeps the last evaluation until the new one arrives.

    // A row for every line to come, so the page doesn't jump as they arrive.
    const count = isOver ? 1 : Math.min(this.lineCount, this.view.legal.length);
    const note = isOver ? 'The game is over.' : this.engineToMove ? 'Paused while the engine thinks.' : 'Thinking…';
    // Rows are reused, so a press isn't lost to an update halfway through.
    const tag = this.mode === 'analysis' ? 'BUTTON' : 'DIV';
    if (linesEl.children.length !== count || linesEl.firstElementChild?.firstElementChild.tagName !== tag) {
      linesEl.replaceChildren(...Array.from({ length: count }, (_, i) => this.buildLineRow(tag, i)));
    }
    [...linesEl.children].forEach((li, i) => this.fillLineRow(li.firstElementChild, lines[i], i === 0 ? note : ''));
  }

  buildLineRow(tag, index) {
    const row = document.createElement(tag);
    row.className = 'line';
    row.dataset.index = index;
    if (tag === 'BUTTON') row.type = 'button';
    for (const part of ['score', 'move', 'rest']) {
      row.append(Object.assign(document.createElement('span'), { className: `line-${part}` }));
    }
    const li = document.createElement('li');
    li.append(row);
    return li;
  }

  // `note` stands in for the moves while there is no line yet.
  fillLineRow(row, line, note) {
    const [score, move, rest] = row.children;
    row.classList.toggle('is-empty', !line);
    if (row.tagName === 'BUTTON') row.disabled = !line;
    if (!line) {
      row.removeAttribute('title');
      score.textContent = '';
      delete score.dataset.ahead;
      move.textContent = '';
      rest.textContent = note;
      return;
    }
    const text = this.scoreText(line);
    score.textContent = text;
    score.dataset.ahead = /^#?−/.test(text) ? 'b' : 'w';
    const [first, ...others] = this.lineNodes(line.pv);
    move.replaceChildren(...first);
    rest.replaceChildren(...others.flat());
    if (row.tagName === 'BUTTON') row.title = `Play ${move.textContent}`;
  }

  // The engine scores for the side to move; the app shows everything from
  // White's side: "+0.35", or "#3" and "#−3" for a mate in 3.
  scoreText({ score, mate }) {
    const sign = this.view.turn === 'w' ? 1 : -1;
    if (mate !== null) return mate * sign > 0 ? `#${Math.abs(mate)}` : `#−${Math.abs(mate)}`;
    const pawns = (Math.abs(score) / 100).toFixed(2);
    return `${score === 0 ? '' : score * sign > 0 ? '+' : '−'}${pawns}`;
  }

  // White's part of the evaluation bar, 0 to 1.
  whiteShare({ score, mate }) {
    const sign = this.view.turn === 'w' ? 1 : -1;
    if (mate !== null) return mate * sign > 0 ? 1 : 0;
    return 1 / (1 + Math.exp((-score * sign) / 250));
  }

  // The engine's line in figurine notation, as a list of nodes per move:
  // the first move bare, the rest with move numbers ("♘f6 13. e5").
  lineNodes(pv) {
    const pos = new Position(this.view.pos.fen());
    const moves = [];
    for (const uci of pv.slice(0, PV_PLIES)) {
      const move = parseUci(pos, uci);
      if (move === null) break;
      const nodes = [];
      if (moves.length > 0 && (pos.turn === 0 || moves.length === 1)) {
        const number = `${pos.fullmoveNumber}${pos.turn === 0 ? '.' : '…'}`;
        nodes.push(Object.assign(document.createElement('span'), { className: 'num', textContent: number }), ' ');
      }
      const san = document.createElement('span');
      san.append(...figurines(pos.toSan(move)));
      nodes.push(san);
      if (moves.length > 0) nodes.push(' ');
      moves.push(nodes);
      pos.makeMove(move);
    }
    return moves;
  }

  // Arrows over the board for the engine's best moves (UCI, best first): the
  // best one bold, the others slimmer and fainter, under it.
  renderArrows(ucis) {
    const arrows = ucis.map((uci, i) => {
      const move = uci && parseUci(this.view.pos, uci);
      return move ? this.buildArrow(moveFrom(move), moveTo(move), i === 0) : null;
    });
    arrowsEl.replaceChildren(...arrows.filter(Boolean).reverse());
  }

  buildArrow(from, to, best) {
    const x1 = this.col(from) + 0.5, y1 = this.row(from) + 0.5;
    const x2 = this.col(to) + 0.5, y2 = this.row(to) + 0.5;
    const length = Math.hypot(x2 - x1, y2 - y1);
    const angle = (Math.atan2(y2 - y1, x2 - x1) * 180) / Math.PI;
    // Drawn pointing right from the origin, then rotated into place.
    const [shaft, head, headLength] = best ? [0.13, 0.36, 0.4] : [0.08, 0.25, 0.28];
    const end = length - 0.12;
    const path = `M0 ${-shaft / 2}H${end - headLength}V${-head / 2}L${end} 0L${end - headLength} ${head / 2}V${shaft / 2}H0Z`;
    const arrow = document.createElementNS('http://www.w3.org/2000/svg', 'path');
    arrow.setAttribute('class', best ? 'arrow' : 'arrow is-other');
    arrow.setAttribute('d', path);
    arrow.setAttribute('transform', `translate(${x1} ${y1}) rotate(${angle})`);
    return arrow;
  }

  // ---------------------------------------------------------------- style

  applyStyle() {
    pieceSet = this.style.pieces;
    document.documentElement.dataset.board = this.style.board;
    try {
      localStorage.setItem(STYLE_KEY, JSON.stringify(this.style));
    } catch {
      // Storage unavailable: the choice lasts until the page is closed.
    }
  }

  setStyle(change) {
    Object.assign(this.style, change);
    this.applyStyle();
    this.buildStyleOptions();
    this.render();
    // The options were rebuilt; keep focus on the one just chosen.
    const group = 'pieces' in change ? pieceOptionsEl : boardOptionsEl;
    group.querySelector('[aria-pressed="true"]').focus({ preventScroll: true });
  }

  openStyle() {
    this.buildStyleOptions();
    this.openSheet(styleSheetEl);
    styleButton.setAttribute('aria-expanded', 'true');
    pieceOptionsEl.querySelector('[aria-pressed="true"]')?.focus({ preventScroll: true });
  }

  closeStyle() {
    this.closeSheet(styleSheetEl);
    styleButton.setAttribute('aria-expanded', 'false');
    styleButton.focus({ preventScroll: true });
  }

  // Each option previews a 2 x 2 corner of the board: piece sets on the
  // current board, boards with the current pieces.
  buildStyleOptions() {
    const option = (label, pressed, boardId, setId, onPick) => {
      const button = document.createElement('button');
      button.type = 'button';
      button.className = 'option';
      button.setAttribute('aria-pressed', String(pressed));
      const preview = Object.assign(document.createElement('span'), { className: 'option-preview' });
      preview.dataset.board = boardId;
      for (const [name, dark] of [['bN', false], ['bQ', true], ['wK', true], ['wN', false]]) {
        const square = Object.assign(document.createElement('span'), { className: dark ? 'dark' : '' });
        const piece = Object.assign(document.createElement('span'), { className: 'piece' });
        paintPiece(piece, name, setId);
        square.append(piece);
        preview.append(square);
      }
      button.append(preview, label);
      button.addEventListener('click', onPick);
      return button;
    };
    const { pieces, board } = this.style;
    for (const b of soundOptionsEl.children) b.setAttribute('aria-pressed', String((b.dataset.value === 'on') === this.style.sound));
    pieceOptionsEl.replaceChildren(...PIECE_SETS.map((set) =>
      option(set.name, set.id === pieces, board, set.id, () => this.setStyle({ pieces: set.id }))));
    boardOptionsEl.replaceChildren(...BOARDS.map((b) =>
      option(b.name, b.id === board, b.id, pieces, () => this.setStyle({ board: b.id }))));
  }
}

new BoardUI();
