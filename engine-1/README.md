# Chess app

The board app for **ChessMcEngineFace**, the engine in [`../engine-2`](../engine-2).
The rules and the page are plain JavaScript (ES modules, no dependencies) and
the engine is its C++ code compiled to WebAssembly, so everything runs on the
phone itself, offline too. It runs in a browser and as an Android app
(`mobile/`).

(The folder is called `engine-1` because the first engine, JavaScript, 1.0 to
1.6, grew up here. It was removed in December 2026, far behind Engine 2; its
last version is commit `1576297`. What was learned from it is in
`ENGINE_CHANGELOG.md` and `FAILED_EXPERIMENTS.md`.)

## Play

```sh
npm start
```

Then open http://localhost:8000. To play on your phone, open the
"On your phone" address it prints while your phone is on the same Wi-Fi.
(Browsers won't load the app straight from the file system, so it needs this
small server.)

- **Drag** a piece onto a square, or **tap** a piece and then tap a square.
  Legal squares are marked with a small blue square (corner brackets for
  captures), and only the player whose turn it is can pick pieces up.
- Pawns reaching the last rank ask which piece to promote to.
- **Take back** undoes a move and **Flip** turns the board around.
- The arrow buttons step back through the moves, also during a game (or tap a
  move in the list). Tap the board to return to the game; when the engine
  replies you return by yourself.
- **Resign** (tap twice to confirm) ends the game; Take back withdraws it.
  After a game, **Rematch** starts the next one with the same settings.
- **Export** copies the game as PGN or the position as FEN, ready to paste
  into Lichess, Chess.com or any chess app; **Import** on the analysis board
  reads either.
- The line above the board shows who is ahead in material ("White +2"), and a
  bar under it fills over the engine's thinking time.
- Moves make a sound; **Style** turns it off.
- The device's Back button closes a sheet or returns to the home page.
- The screen stays on during a game, until five minutes without a press.
- The game is saved in the browser, so it survives a reload. Starting a new
  one while it's going on takes a second tap.
- The engine that plays and analyses is always the current
  **ChessMcEngineFace** (the C++ engine from `../engine-2`, compiled to
  WebAssembly; the home page shows its version), with a small opening book
  (`app/book.js`) in games for variety. A test fails if the app falls behind the engine.
- On a keyboard: Left/Right and Home/End step through the moves, F flips the
  board.

### Analysis and playing the engine

- **Analysis**: switch it on to see the engine's best moves, each with its
  evaluation (from White's side, in pawns; `#3` means mate in 3), the line it
  expects and an arrow on the board. It shows 3 lines; − and + change that
  from 1 to 5 (fewer lines search deeper), and it's remembered. The best move
  is the highlighted card on top. On the analysis board, tap a line to play
  its move. It analyses the position on the board for up to 30 seconds.
- **Play vs engine**: New game → Engine, choose your color (or Random) and how long it
  thinks per move (2-20 s). It plays at full strength, with a small opening
  book for variety. Take back undoes your move and its reply.

### Board and pieces

Tap **Style** to choose a piece set and a board; your choice is remembered.

| Pieces | |
| --- | --- |
| Ink | Printed-book style: White in outline, Black in solid ink |
| Soft | Rounded, turned-looking pieces with soft shading |
| Tokens | Board-game counters stamped with the piece |
| Bauhaus | Geometric blocks after Josef Hartwig's 1924 Bauhaus set, where each shape shows how the piece moves |
| Pixel | 8-bit sprites |

| Boards | |
| --- | --- |
| Walnut | Maple and walnut, with wood grain |
| Stone | Warm greys |
| Lagoon | Teal and sea-glass |
| Coral | Coral and shell |
| Midnight | Navy and periwinkle |

All the piece sets are original artwork, drawn by `scripts/build-pieces.js`
from one file per set in `scripts/pieces/`; after editing one, run
`npm run pieces`. Board colors live in `app/style.css` under
`[data-board="..."]`. To add either, add it there and to the lists at the top
of `app/ui.js`.

## Using the rules library

```js
import { Position } from './src/index.js';

const pos = new Position();          // or new Position(fen)
pos.play('e4');                      // SAN or UCI ("e2e4") both work
pos.play('e7e5');

const moves = pos.legalMoves();      // moves are integers
moves.map((m) => pos.toSan(m));      // ['Na3', 'Nc3', ..., 'Qh5', ...]

pos.fen();                           // 'rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2'
pos.unmakeMove();                    // take back
pos.status();                        // { isOver: false, result: '*', reason: null }
pos.pieceAt('e1');                   // { color: 'w', type: 'k' }
```

`status()` reports checkmate, stalemate, insufficient material, the fifty-move
rule and threefold repetition. The last two end the game automatically, as in
most chess apps.

## What's implemented

- All piece moves, captures, check, pins
- Castling, with every condition (rights, empty squares, not out of, through
  or into check)
- En passant, including the rare case where it's illegal because it exposes
  the king along a rank
- Promotion to queen, rook, bishop or knight
- Checkmate, stalemate, insufficient material, fifty-move rule, threefold
  repetition
- FEN import/export with validation; SAN and UCI move notation
- Zobrist hashing, for repetition

## Layout

| File | Contents |
| --- | --- |
| `src/board.js` | Piece/square constants, 0x88 board helpers, move encoding |
| `src/position.js` | `Position`: board state, FEN, move generation, make/unmake, game end |
| `src/notation.js` | SAN and UCI conversion |
| `src/zobrist.js` | Hash keys |
| `index.html`, `app/style.css` | The page |
| `app/ui.js` | Board rendering and drag/tap input |
| `app/game.js` | Game session behind the board (no DOM code, so it's unit-tested) |
| `app/engine-client.js`, `app/engine2-worker.js` | Runs the engine's WebAssembly build in a background thread |
| `app/uci-info.js` | Reads the engine's UCI output |
| `app/engine2/` | Engine 2 as WebAssembly, built by `../engine-2/scripts/build_wasm.sh` (rebuild after an engine change) |
| `app/book.js`, `app/sound.js`, `app/wake-lock.js` | Opening book, move sounds, keeping the screen on |
| `mobile/` | The Android app (Capacitor) |
| `HANDOFF.md` | How to update and release the app |
| `ENGINE_CHANGELOG.md`, `FAILED_EXPERIMENTS.md`, `games/`, `docs/` | Records of the old JavaScript engine |
| `app/pieces/` | Piece images, one folder per set, generated from `scripts/pieces/` |

## Testing

```sh
npm test                    # a few seconds
npm run perft -- 5          # perft breakdown and speed from the start position
npm run perft -- 4 <fen>    # ... or from any position
```

The tests include **perft**: counting every position reachable to a fixed depth
and matching published counts exactly. It covers the 6 standard reference
positions and 14 edge-case positions (illegal en passant, castling through check,
promotions with check, self-stalemate and more), about 30 million positions in all.
Unit tests cover each rule directly, along with a fuzz test of make/unmake
across random games.
