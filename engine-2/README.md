# ChessMcEngineFace (Engine 2)

The engine's name since 5.3 ("id name ChessMcEngineFace 5.5" now); "Engine 2" is
the folder and the project's history.

New session? Start with [`HANDOFF.md`](HANDOFF.md). Everything about the neural network (every net, what data, size and buckets were worth, the trainer's history): [`NETWORK.md`](NETWORK.md).

C++20 engine (bitboards, magic bitboards, NNUE evaluation). Built with CMake; the
goal is maximum playing strength. Engine 1 (JavaScript, up to version 1.6, in
`../engine-1` until it was removed in December 2026; last at commit `1576297`)
was the baseline it was first measured against.

## Status

| Step | State |
| --- | --- |
| 1. Position: bitboards, legal move generation, make/unmake, Zobrist, FEN | done, perft matches the standard counts |
| 2. UCI front end | done |
| 3. Search and transposition table, evaluation ported from Engine 1 | done: **Engine 2.0**, same algorithms as 1.6, about 6x faster, +372 Elo over 1.6 |
| 4. Speed and search improvements (2.1: speed; 2.2: SEE; 2.3: IIR and LMR; 2.7: staged move generation; 2.10: hash move kept after a fail low, +56 over 2.9; **3.0**: singular extensions, +46 over 2.10, about 3010 on Stockfish's scale; **3.1**: SPSA-tuned search values and continuation history, +15 over 3.0; **3.4**: history in late move reductions and correction history, +23 over 3.3; **4.0**: non-pawn correction history, tuned, +16 over 3.4, the first version above 3100 on Stockfish's scale; **4.1**: faster code (cheap check test, killers before quiet moves, SEE only when reached), +12 over 4.0; **4.2**: no sorting of quiet moves once all are pruned, +18 over 4.1; **4.3**: time use scaled by best-move stability and score drops, +27 over 4.2; **4.4**: history gravity, +23 over 4.3; **4.5**: capture history, +10 over 4.4; **4.6**: more reduction at cut nodes, +6 over 4.5; **5.1**: ProbCut, tuned, +12 over 5.0; **5.2**: reductions for captures and singular extension variants, +33 over 5.1; **5.3**: endgame scaling, threat-aware reductions and time by search effort together, +20 over 5.2, plus Syzygy tablebases and LTO; **5.4**: history pruning, continuation correction history and a stronger null move together, +11 over 5.3 at release, +10 in the final SPRT; **6.1**: gentle "improving" and a deeper null move for deep nodes, +13 over 6.0; **6.2**: SPSA-tuned pruning, improving and null-move values, +14 over 6.1; **6.2.1**: final SPSA values and the check extension only near the leaves, +3 over 6.2; **6.3**: 1/25 of the clock per move instead of 1/40, +27 over 6.2.1; **6.4**: a move from an unfinished depth, the table in quiescence and a narrower aspiration window, flat alone and +11 over 6.3 together; **6.5**: history tables kept between moves, +8 over 6.4; **6.6**: more time when the best move fails low at the root, +10 over 6.5; **6.7**: twelve search values retuned by SPSA, +18 over 6.6; **6.8**: twelve more history, correction and pruning values retuned by SPSA, +10 over 6.7; **6.9**: re-search depth set by the reduced search's result, +12 over 6.8 at 40+0.4; **7.0** (first released as 6.10): a new network (1,024 units), +19 over 6.9 at 40+0.4 and +28 at 8+0.08, about 3550 on CCRL Blitz from 40+0.4 matches against Berserk 8, Renegade 1.1.0 and Thrawn 3.2; **7.1**: a SCReLU network (squared clipped units, same data), +14 over 7.0 at 8+0.08 and +6 at 40+0.4; **7.1.1**: dead experiment code removed, same moves; **7.2**: 8 output buckets by piece count, +27 over 7.1.1 at 8+0.08 and +8 at 40+0.4; **7.3**: 4 king buckets and a longer learning-rate schedule (run v15), +17 over 7.2 at 40+0.4 and +39 at 8+0.08; **7.4**: quiet moves reduced a ply more when the hash move is a capture or promotion, +9 over 7.3 at 40+0.4; **7.5**: the hash move searched a ply shallower at cut nodes when the singular test fails, +7 over 7.4 at 40+0.4; **7.6**: late quiet checks reduced a ply less than other quiets instead of not at all, +8 over 7.5 at 40+0.4; **8.0**: 7.6 renamed after scoring -16.6 +/- 9.3 against Bread 4.0.0 (taken as 3620 on CCRL Blitz) over 1,300 games at 40+0.4, a performance of about 3603, the first version above 3600; **8.1**: eval-change history (a quiet move that improves the static evaluation for its side gains history), +4.3 over 8.0 at 40+0.4; **8.2**: a 1,536-unit network warm-started on 660M + 500M fresh positions, +15 over 8.1 at 8+0.08; **8.3**: the same training run finished (epoch 10), +15 over 8.2 at 8+0.08; **8.3.1**: quiescence stand-pat softening, +7 over 8.3 at 40+0.4; re-measured Nov 6 over 800 games each on 8moves_v3, 5.1 to 5.4 were +10, +4, +3 and +7, and 5.4 is +23 over 5.0) | in progress; see HANDOFF.md |
| 5. NNUE evaluation | **Engine 2.4**: first network, +181 Elo over 2.3; **2.5**: fully trained, +80 over 2.4; **2.6**: incremental updates (speed), +102 over 2.5; **2.8**: network trained on 2.7's games (150M positions), +105 over 2.7; **2.9**: 256-unit network, +25 over 2.8; **3.2**: network trained on 350M positions (incl. 200M from 3.0 with book openings), +88 over 3.1; **3.3**: 512-unit network and faster network code, +46 over 3.2; **5.0**: network trained on 216M positions from 3.3, 4.0 and 4.5, +21.5 against Stockfish at 3190; **5.5**: network trained on 395M positions (run 7, 20 epochs), +33 over 5.4 (800 games, 8moves_v3); **5.6**: 1,024-unit network (run 8), +20 over 5.5; **6.0** (first released as 5.7): run 9's network (game result weight 0.4) with deeper futility and late move pruning, +14 over 5.6, +22 over Tucano 12.00 (CCRL Blitz 3489) over 1,000 games, about 3510; trainer and data generator in `scripts/nnue/`, network in `nets/` |

## Build and test

Needs a C++20 compiler (gcc 10+, clang 12+) and CMake 3.16+. Ninja is optional.

```sh
cd engine-2
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build          # perft, position, search and UCI tests, a few seconds
./build/perft_test full         # deeper perft counts, about 6 s
./build/engine2 perft 6         # node count from the start position
./build/engine2 divide 5 "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1"
./build/engine2 bench           # fixed-depth search: node signature and speed
```

On Windows (PowerShell) the executables are `build\engine2.exe` and so on.
`-DENGINE_AVX2=OFF` builds without AVX2 for older CPUs.

## Cute Chess

Run `engine2` with no arguments and it speaks UCI. In Cute Chess add an engine
with Command `C:\...\engine-2\build\engine2.exe`, Working Directory
`C:\...\engine-2\build`, Protocol UCI. No `.bat` file or Node.js is needed.
Rebuild (`cmake --build build`) after each `git pull`.

Options: `Hash` (transposition table size in MB, default 64), `Move
Overhead` (ms kept spare per move for GUI and system lag, default 50) and
`SyzygyPath` (folder(s) of Syzygy endgame tablebases, `;`-separated on
Windows, `:` elsewhere; empty = none). `SoftNodes` (default off): when on,
`go nodes N` works like datagen's limit, finishing the iteration that passes
N nodes (hard stop at 8N), e.g. fastchess `-each nodes=10000
option.SoftNodes=true`. Tablebase probing uses Fathom (MIT,
`src/fathom/`); the WebAssembly app has no tablebases.
Besides the standard commands it understands `d` (show the board, FEN and
hash), `eval` (static evaluation), `perft <depth>` (per-move node counts) and
`bench [depth]` for debugging.

## Matches

`scripts/match.sh` plays engine-vs-engine matches with
[fastchess](https://github.com/Disservin/fastchess), the match runner
Stockfish's testing uses, on Stockfish's 8moves_v3 opening book
(`scripts/8moves_v3.epd`, 34,700 lines; each played with both colors;
until Nov 2026 1,000 random openings):

```sh
scripts/match.sh new/engine2 old/engine2          # 200 games at 8+0.08
SPRT=1 scripts/match.sh new/engine2 old/engine2   # SPRT between two builds
```

`scripts/strength_match.sh` estimates playing strength against Stockfish
held to a rating (`UCI_Elo`), on Stockfish's `8moves_v3` opening book:

```sh
scripts/strength_match.sh build/engine2 2900      # SPRT vs Stockfish at 2900, 10+0.1
```

Stockfish and the book are not in the repo; see the script's header.
Results go in `CHANGELOG.md` under the version tested.

### In the browser (the phone app)

`scripts/build_wasm.sh` compiles the engine to WebAssembly with Emscripten
(install it outside the repo, e.g. `~/tools/emsdk`; see the script) into
`../engine-1/app/engine2/`, where the app (`../engine-1`) runs it in a Web
Worker. Same search and evaluation, no AVX2, no search thread; about 85% of
native speed. `node scripts/wasm_bench.mjs` must print the same bench node
count as `build/engine2 bench`. The entry points are in `src/wasm.cpp` (not
part of the native build). Rebuild it from the best accepted build only,
after every release: `npm test` in `../engine-1` fails while the app's engine
is older than `src/uci.cpp`.

Release matches use `scripts/release_match.sh`, which builds both versions
from their git commits and runs a restartable SPRT (`start`, `resume`,
`status`, `checkpoint`; see the script's header). Checkpoints of a match in
progress are kept in `release-matches/` so it can continue even after the
cloud machine is reset.

fastchess is not in the repo; build it once with
`git clone https://github.com/Disservin/fastchess ~/tools/fastchess && make -C ~/tools/fastchess -j`.
Results and PGNs go to `matches/` (git-ignored); accepted changes and their
measured Elo go in `CHANGELOG.md`.

## Layout

- `src/types.h`: colors, pieces, squares, the 16-bit `Move`.
- `src/bitboard.*`: attack tables, magic bitboards (generated at startup with
  fixed seeds), between/line tables.
- `src/position.*`: board state, FEN, make/unmake (incl. null move), Zobrist
  hash, check and pin info, legality test, repetition and draw rules.
- `src/movegen.*`: pseudo-legal and legal move generation, UCI move parsing, perft.
- `src/evaluate.*`: Engine 1.6's hand-tuned evaluation, ported term for term
  (identical scores; checked against 500 recorded Engine 1.6 evaluations).
- `src/tt.*`: transposition table.
- `src/search.*`: Engine 1.6's search (iterative deepening, aspiration windows,
  PVS, quiescence, null move, reverse futility, futility and late move
  pruning, LMR, killers and history), time allocation, and the search thread.
- `src/bench.cpp`: `bench`, fixed-depth searches over a set of positions.
- `src/uci.*`: the UCI loop; `stop` takes effect immediately since the search has its own thread.
- `tests/`: perft against the standard positions; FEN round trips, hash and
  make/unmake consistency over 200k random-playout moves, castling, en passant,
  repetition and draw rules; time allocation; evaluation vs Engine 1.6;
  mates and tactics; `uci_test.py` drives the binary
  over UCI like a GUI (needs Python 3, skipped if missing).

Call `init_all()` once at startup, before creating any `Position`.
