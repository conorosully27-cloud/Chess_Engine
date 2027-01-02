# Engine 2 changelog

Every accepted change with its measured effect, newest first. Matches use
`scripts/match.sh` (fastchess, openings from `engine-1/test/openings.epd`,
each played with both colors). Elo figures are fastchess's estimate with its
95% error margin.

## 9.5: refuter-safe history pruning (`REFUTER_SAFE` 1)

9.4 plus an exemption from history pruning (`src/search.cpp`, `REFUTER_SAFE`
1): the two killers and the countermove are never history-pruned, since
their global history can be poor while they are right in this spot. Bench
**731380** (9.4: 655859).

Vs 9.4 at 40+0.4, 1t, 64 MB, SPRT [0, 5] (`claude/swarm-counter`, 4 cores):
released by the owner at **1,960 games**, +135 -104 =1721, **+5.5 +/- 5.1**,
LOS 98.2%, LLR +2.18, pentanomial [2, 85, 776, 114, 3]. Short of the 3,000-game
LOS rule and of SPRT H1; the owner's call.

## 9.4: non-improving LMR on all reduced quiet moves (`IMPROVING_LMR_MOVE` 3)

9.3 plus lowering `IMPROVING_LMR_MOVE` from `10` to `3` (`src/search.cpp`):
every reduced quiet move at a non-PV node (`legal >= 3`) now receives the extra
ply of reduction when the static evaluation is not improving over two plies
earlier (previously skipped moves 3-9, an obsolete 6.1 threshold). Bench
**655859** (9.3: 661776; `bench 14`: 2629909 vs 2924035, -10.1% nodes).

Vs 9.3 at 40+0.4, 1t, 64 MB, SPRT [0, 5] (owner's laptop, 16 cores): released
under the LOS rule at **2,242 games**, +210 -167 =1865, **+6.66 +/- 5.48**,
LOS 99.14%, LLR +1.39, pentanomial [4, 125, 821, 166, 5].

## 9.3: non-improving late move pruning (`LMP_NOT_IMP_PCT` 70)

9.2 plus tighter late move pruning when the position is not improving
(`src/search.cpp`, `LMP_NOT_IMP_PCT` 70): when static evaluation is not above
the one two plies earlier, LMP keeps 70% of its usual quiet-move count (min 1)
before pruning (depths 1-7: 4->3, 5->4, 9->6, 14->10, 20->14, 27->19, 36->25).
Bench **661776** (9.2: 723468, -8.5% nodes).

Vs 9.2 at 40+0.4, 1t, 64 MB, SPRT [0, 5] (owner's laptop, 16 cores): released
under the LOS rule at **1,960 games**, +195 -165 =1600, **+5.32 +/- 6.13**,
LOS 95.55%, LLR +0.88, pentanomial [6, 114, 713, 138, 9]. Note: includes 16
laptop-sleep time forfeits (13 against 9.3, 3 against 9.2); excluding those
forfeits the clean score over 1,944 games is +192 -152 =1600 (**~+7.2 Elo**,
LOS ~98.4%).

## 9.2: deeper quiet pruning (`LMP_DEPTH` 7, `FUT_DEPTH` 7)

9.1 plus deeper quiet-move pruning caps (`src/search.cpp`, `LMP_DEPTH` 5 -> 7,
`FUT_DEPTH` 6 -> 7): late move pruning now extends through depth 7 (27 quiet
moves at depth 6, 36 at depth 7) and static futility pruning through depth 7
(655 cp margin at depth 7). Bench **723468** (9.1: 747093; `bench 14`:
2903938 vs 3064478, -5.2% nodes).

Vs 9.1 at 40+0.4, 1t, 64 MB, SPRT [0, 5] (owner's laptop, 16 cores, two legs
combined): released under the LOS rule at **2,310 games**, +210 -174 =1926,
**+5.42 +/- 5.27**, LOS 97.81%, LLR +1.16, pentanomial [0, 138, 847, 166, 4].
- Leg 1: 1,634 games, +145 -119 =1370, +5.53 +/- 6.20, LOS 95.98%, LLR +0.85,
  pentanomial [0, 96, 601, 118, 2].
- Leg 2: 676 games, +65 -55 =556, +5.14 +/- 9.96, LOS 84.42%, LLR +0.31,
  pentanomial [0, 42, 246, 48, 2].
- Sanity check at 8+0.08: ~-2.5 over ~1,500 games (depth 6-7 pruning scales
  with search depth, similar to 8.17's `COUNTER_BONUS`).

## 9.1 (was 8.23): defended-victim capture history

Released as 8.23; renamed 9.1 when 8.22 became 9.0. 9.0 plus one move-ordering change (`src/movepick.cpp`, `src/search.cpp`,
`CAPT_DEF_HIST` 1, own design, `claude/swarm-ordering`): capture history
gets a second half for captures onto a square the opponent attacks, so
taking a defended piece and taking a hanging one learn apart (ordering,
capture reductions, quiescence pruning and its bonus all read the matching
half). Bench **747093** (9.0: 798629).

Vs 9.0 (8.22) at 40+0.4, SPRT [0, 5], 4 at a time: **H1** at 1,936 games,
+158 -120 =1658, **+6.8 +/- 5.3**, LOS 99.4%, LLR 3.00, pentanomial
[0, 91, 751, 123, 3].

## 9.0 (was 8.22): check SEE pruning, the first version above 3650

Released as 8.22; renamed 9.0 by the owner after the gauntlet below. 8.21 plus one search change (`src/search.cpp`, `CHECK_SEE_MARGIN` 120, own
design, `claude/swarm-pruning`): checking moves were exempt from every
pruning rule; now, within SEE-pruning depth, a check whose SEE loses more
than 120 cp per ply of depth is pruned too. Bench **798629** (8.21: 908474).

Vs 8.21 at 40+0.4, SPRT [0, 5], 4 at a time: **H1** at 1,328 games,
+101 -70 =1157, **+8.1 +/- 6.0**, LOS 99.6%, LLR 3.05, pentanomial
[0, 51, 533, 78, 2].

**Gauntlet: the first cycle above 3650** (Dec 30-31; cloud, 40+0.4, Hash 64,
1 thread each, 4 games at a time, `scripts/match.sh`'s book, 750 games per
opponent, `~/matches/822/`). Renamed 9.0 by the owner once the combined
rating passed 3650:

| opponent (taken as) | result | Elo | pentanomial [0-2] | LOS | performance |
|---|---|---|---|---|---|
| Bread 4.0.0 (3625) | +151 -40 =559 | **+51.8 +/- 11.4** | [0, 24, 228, 111, 12] | 100.0% | **3677** |
| Cataphract 1.5.1 (3653) | +82 -90 =578 | **-3.7 +/- 10.7** | [2, 64, 253, 52, 4] | 24.9% | **3649** |
| Motor 0.9.0 (3695) | +34 -144 =572 | **-51.3 +/- 10.5** | [3, 125, 227, 19, 1] | 0.0% | **3644** |

Combined (weighted by 1/error squared): **about 3656 +/- 6**. Best result
yet against all three opponents. Before it: 8.20 about 3641 (Bread +36.3,
Cataphract -18.5, Motor -69.5) and 8.17 about 3640.

## 8.21: late-capture limit in quiescence

8.20 plus one search change (`src/search.cpp`, `QS_LATE_LIMIT` 3, own
design, `claude/swarm-tm-corr`): out of check, once three captures have
been searched at a quiescence node, the rest (ordered last by victim value
and capture history) are skipped; promotions are still searched. Bench
**908474** (8.20: 871502).

Vs 8.20 at 40+0.4, SPRT [0, 5], 4 at a time: **H1** at 2,052 games,
+164 -125 =1763, **+6.6 +/- 5.1**, LOS 99.4%, LLR 3.01, pentanomial
[0, 99, 790, 136, 1].

## 8.20: Wave-3 NPS cleanups, universal AVX2 PGO, and generation-aged 1-slot TT

8.19 plus three pure 1-CPU upgrades:
- **Wave-3 hot-path cleanups** (`src/search.h`, `src/search.cpp`,
  `src/evaluate.cpp`): guards the 4.2 MB `HIST_DECAY_SHIFT == 0` loop per
  search, merges the duplicate `see_ge(move, 0)` / `see_ge(move, 1)` calls in
  `quiesce()`, uses a register-local `nodes_local_` counter synced to atomic
  `nodes_` every 2,048 nodes, drops dead `CONT_CAPT_SPLIT` / `PAWN_HIST`
  allocations and indexing when off, and caches material-scaled NNUE scores in
  `eval_cache`.
- **Universal AVX2 PGO + CMake fix** (`CMakeLists.txt`): adds `ENGINE_PGO`
  (`OFF`/`GEN`/`USE`) for Profile-Guided Optimization (standard universal AVX2
  binary, no extra ISA flags) and fixes `ENGINE_NET` caching so reused build
  directories pick up new default nets cleanly.
- **Generation-aged 1-slot 12-byte TT protection** (`src/tt.h`, `src/tt.cpp`,
  `src/search.cpp`, `TT_COLLISION_MARGIN` 4): packs a 6-bit search generation
  into `TTEntry::genbound` (still 12 bytes, zero cache-line splits), refreshes
  age on hit, freely replaces entries from previous searches, and protects deep
  current-search entries from much shallower colliding writes.

Bench **871502** (8.19: 871280).

**Against 8.19** (40+0.4, SPRT [0, 5], 1 thread, 64 MB, laptop 16 cores, PGO
build): **H1 accepted** at 1,462 games, +157 -115 =1190, **+10.0 +/- 6.9**,
LOS 99.8%, LLR 2.99, Ptnml [3, 78, 526, 122, 2].

## 8.19: capped correction-history error

8.18 plus `CORR_ERROR_CAP_CP` 150 (`src/search.cpp`): when a search result
trains the correction histories, its difference from the corrected
evaluation counts as at most 150 centipawns. A combination that swings the
score by hundreds says little about the evaluation of similar positions.
Bench **871280** (8.18: 912657; with `CORR_ERROR_CAP_CP` 0 it is 912657
again).

**Against 8.18** (40+0.4, SPRT [0, 5]), two matches added together, final:
2,800 games, +298 -264 =2238, **+4.2 +/- 5.3**, LOS 94.2%, LLR 1.20, Ptnml
[6, 189, 980, 215, 10]. Both were stopped by the owner, undecided.
Released earlier under the LOS rule, at 1,186 games (+8.5 +/- 7.7, LOS
98.5%, LLR 1.95); the final LOS is just under the rule's 95%.
- Cloud container, 4 at a time: 900 games, +80 -63 =757, +6.6 +/- 8.3, LOS
  93.9%, LLR 1.14, Ptnml [0, 50, 335, 63, 2] (`~/matches/cap-818.log`).
- Laptop (`scripts/tune/laptop-sprt-818-cap.ps1`): 1,900 games, +218 -201
  =1481, +3.1 +/- 6.7, LOS 81.9%, LLR 0.26, Ptnml [6, 139, 645, 152, 8].

The same change was one of five that were level with 8.17 when tested
together (`FAILED_EXPERIMENTS.md`).

## 8.18: recapture ordering

8.17 plus `RECAPT_ORDER` 500 (`src/movepick.cpp`): a capture whose target
square is the square the opponent's last move went to gets +500 on its
MVV-LVA ordering score (victim value x 10 - attacker, so a pawn victim is
1000), in both the main search's capture ordering and quiescence. Taking
back the piece that just arrived is tried before other captures of a
similar victim. Ordering only. Bench **912657** (8.17: 964119; with
`RECAPT_ORDER` 0 it is 964119 again).

**Against 8.17** (40+0.4, SPRT [0, 5], 4 at a time, cloud container):
passed under the LOS rule at 3,360 games, before H1: +261 -220 =2879,
**+4.2 +/- 3.9**, LOS 98.4%, LLR 2.20, Ptnml [2, 156, 1324, 195, 3]
(`~/matches/recapt-817-ltc.log`). Against 8.16 the same change had been
stopped without a verdict at 5,660 games (+1.5 +/- 3.2, LOS 83.0%, LLR
-1.86) when 8.17 was released.

## MultiPV option (no version change)

`MultiPV` (default 1, max 256): analysis with several best moves, each with
its score and line, best first. Its own loop (`search_multipv`,
`src/search.cpp`): every depth searches the root once per line, leaving out
the moves already found, and reports the lines once all are done. The
normal search is untouched: bench still **907235**, and 8351071 at depth 16
before and after. For the app's analysis; not for games (it splits the time
between the lines).

## 8.17: countermove ordering bonus

8.16 plus `COUNTER_BONUS` 8000 (`src/search.cpp`, `src/movepick.*`): a
table indexed by the opponent's last move (piece * 64 + to, as the
continuation history) holds the quiet move that last caused a beta cutoff
in reply to it; that move gets +8000 on its quiet-ordering score (the
history sum), so it competes with the history-ordered quiets instead of
taking a slot of its own. Ordering only, not in pruning or reductions.
Bench **964119** (8.16: 890519; with `COUNTER_BONUS` 0 it is 890519
again). The version with a fixed slot after the killers (`COUNTER_MOVE` 1)
lost at 8+0.08 and stays off.

**Against 8.16** (40+0.4, SPRT [0, 5], 4 at a time, cloud container):
passed under the LOS rule at 3,098 games, before H1: +227 -194 =2677,
**+3.7 +/- 4.0**, LOS 96.4%, LLR 1.41, Ptnml [1, 148, 1219, 179, 2]
(`~/matches/counter2-ltc.log`; resumed once after a container restart).
At 8+0.08 it had been -3.8 +/- 10.1 over 1,000 games, the screen that
first rejected it.

## 8.16: even-trade pruning in quiescence

8.15 plus `QS_FUT_MARGIN` 120 (`src/search.cpp`): out of check in
quiescence, when the stand pat is at least 120 centipawns below alpha,
captures whose SEE is below 1 (even trades) are skipped, since they leave
the side still short of alpha. Bench **890519** (8.15: 907235; with
`QS_FUT_MARGIN` 0 it is 907235 again).

**Against 8.15** (40+0.4, SPRT [0, 5], 4 at a time, cloud container):
released by the owner at 3,400 games under the LOS rule, before H1:
+269 -223 =2908, **+4.7 +/- 4.0**, LOS 98.9%, LLR 2.59, Ptnml
[2, 170, 1313, 210, 5] (`~/matches/qsfut-ltc.log`). Above 95% LOS since
about game 1,100.
The match was then stopped by the owner at 3,420 games (3,000+ games
counted as enough): +271 -225 =2924, +4.7 +/- 4.0, LOS 98.8%, LLR 2.57,
Ptnml [2, 172, 1319, 212, 5].

Also `tests/search_test.cpp`: the MultiPV test's searches now start with
`new_game()`, which clears the global eval cache; otherwise the second of
two back-to-back searches could differ by a few nodes because of the first
one's cache.

## 8.15: fine-tuned net v24, Threads option

8.14 with a new built-in network, `nets/engine-8.15.nnue` (v24): 8.6's net
(v22) fine-tuned with bullet `--init-from`, 140 superbatches on the same
1.77B positions, learning rate 1e-5 cosine down to 1e-7, game-result weight
sliding from 0.3 to 0.6 (`--wdl 0.3 --wdl-end 0.6`, new in
`scripts/bullet/src/bin/train.rs`). Same shape as v22: 1536 units, 4 king
buckets, 8 output buckets.

Also a `Threads` UCI option (default 1, max 64): Lazy SMP, helper threads
searching the same root with their own histories and sharing only the hash
table; the main thread keeps the clock, the output and the move. One thread
plays exactly as before (8.14's bench unchanged at 867311 with 8.6's net).
2 threads vs 1 (8.14, 8+0.08, 600 games, 2 at a time): **+44.8 +/- 10.9**,
+103 -26 =471.

Bench **907235** (8.14: 867311).

**Against 8.14** (40+0.4, SPRT [0, 5], 4 at a time, cloud container): **H1
accepted** at 2,402 games, +196 -154 =2052, **+6.1 +/- 4.8**, LOS 99.4%,
LLR 2.97, Ptnml [4, 107, 937, 149, 4] (`matches/sprt-v24-40s.log`).
At 8+0.08 against 8.13 it was level: -1.0 +/- 5.6 after 2,700 games
(stopped at LLR -2.19), so the gain shows at the longer time control.

## 8.14: capped surprise reductions

8.13 with `LMR_SURPRISE_DEPTH` 10 (`src/search.cpp`): once a reduced late
move at a node has beaten alpha and its full-depth re-search agreed, the move
ordering at that node is not trusted, so every later reduced move there (quiet
or capture) is reduced one ply less. Only nodes at depth <= 10 can be
"surprised"; the earlier uncapped version (commit 9b60145, see
`FAILED_EXPERIMENTS.md`) triggered far more often at deep nodes and lost.

Bench **867311** (8.13: 916278).

**Against 8.13** (4 cores, SPRT [0, 5], 64 MB, cloud container):
- 8+0.08: released under the LOS rule at 1,358 games, +162 -128 =1068,
  **+8.7 +/- 7.9**, LOS 98.5%, LLR 1.92, Ptnml [4, 88, 464, 116, 7].
- 40+0.4: **H1 accepted** at 884 games, +74 -47 =763, **+10.6 +/- 7.3**,
  LOS 99.8%, LLR 2.95, Ptnml [0, 31, 354, 56, 1].

## 8.13: history-modulated quiet SEE pruning

8.12 with `SEE_QUIET_HIST_DIV` 128 (`src/search.cpp`): shifts the quiet SEE
pruning threshold by `quiet_history / SEE_QUIET_HIST_DIV` (main + cont1 +
cont2 + cont4), clamped to `<= 0` so `SEE == 0` quiet moves are never pruned by
SEE pruning while tactical sacrifices with strong positive history are spared
and losing quiet moves with negative history are pruned earlier.

Bench **916278** (8.12: 882458).

**Against 8.12** (40+0.4, SPRT [0, 5], 64 MB, laptop 8 cores): released under
the LOS rule at 3,840 games, +378 -336 =3126, **+3.8 +/- 4.3**, LOS 95.8%,
LLR 1.34, Ptnml [8, 241, 1383, 277, 11].

## 8.12: best-move churn time management

8.11 with `TM_CHURN_PCT` 15 and `TM_CHURN_DECAY` 50 (`src/search.cpp`): a
running count of best-move changes across iterations (each depth keeps 50%
of it, a change adds 100) extends the soft time limit by 15% of the count,
so a best move that keeps flipping gets up to about 30% more time even after
it has held for a few depths. Time management only; nothing else changed.

Bench **882458** (unchanged from 8.11; the clock is not used in bench).

**Against 8.11** (40+0.4, SPRT [0, 5], cloud 4 cores): released under the
LOS rule at 2,620 games, +220 -190 =2210, **+4.0 +/- 4.5**, LOS 95.8%,
LLR 1.38, Ptnml [3, 126, 1021, 158, 2]. Final: the SPRT ended **H0** at
4,498 games, +338 -330 =3830, **+0.6 +/- 3.5**, LOS 63.7%, LLR -3.03,
Ptnml [4, 239, 1755, 247, 4]. Churn is roughly neutral; kept on by the
owner's decision (Dec 21).
Earlier against 8.10: 3,018 games, +255 -222 =2541, +3.8 +/- 4.1, LOS 96.4%.

## 8.11: triple extension

8.10 with `TRIPLE_EXT_MARGIN` 100 (`src/search.cpp`): when the singular test
already gives the hash move a double extension, the move is quiet, and every
alternative falls short of the singular bound by more than 100, it is
extended three plies instead; it counts toward `DOUBLE_EXT_MAX`. Nothing else
changed (`UPCOMING_REP` is present but off).

Bench **882458** (8.10: 890946).

**Against 8.10** (40+0.4, SPRT [0, 5], cloud 4 cores): released under the
LOS rule at 1,002 games, +93 -73 =836, **+6.9 +/- 7.9**, LOS 95.7%, LLR 1.35.
Final: **H1 accepted** at 4,292 games, +364 -307 =3621, **+4.6 +/- 3.7**,
LOS 99.3%, LLR 2.98, Ptnml [4, 225, 1633, 278, 6].

## 8.10: aspiration fail-high reduction

8.9 with `ASP_FH_REDUCE` 1 (`src/search.cpp`): each fail high of the root
aspiration window re-searches one ply shallower (down to depth - 3), as
Stockfish does; a fail low resets the count and pulls beta to the middle of
the old window. Nothing else changed.

Bench **890946** (8.9: 1100147).

**Against 8.9** (40+0.4, SPRT [0, 5], laptop 16 cores): released by the owner
mid-test at 2,254 games, +230 -207 =1817, **+3.6 +/- 5.4**, LOS 90.0%, LLR 0.68,
Ptnml [1, 143, 819, 160, 4]. The SPRT continues for the final figure.

**Against 8.9** (8+0.08, SPRT [0, 5], cloud 4 at a time): at 2,680 games,
+326 -281 =2073, **+5.8 +/- 5.9**, LOS 97.5%, LLR 1.87; still running.

**Earlier, on 8.4** (40+0.4, cloud): paused at 2,004 games, +160 -152 =1692,
+1.4 +/- 5.4, LOS 69%.

## 8.9: butterfly main history

8.8 with the main quiet history indexed by the mover's colour and start
square instead of the moving piece: `HistoryTable` is now
`int16_t[4 threat buckets][colour * 64 + from][to]` (`bfly_row()` in
`src/movepick.h`). The continuation, pawn and low-ply histories stay indexed
by piece and target square, so the main table now carries the one thing none
of the others do (where the move came from). Everything else is unchanged:
same bonus/malus, `HIST_GRAVITY`, eval-change history (`EVAL_HIST_OFFSET` 600),
LMR history and history pruning. Storage is 16-bit (64 KiB); gravity keeps
entries within +/-`HIST_GRAVITY`, so values are identical to `int` storage.
`quiets_searched` packs `bucket << 13 | butterfly index`, with a parallel
`quiets_index` (piece * 64 + to) for the continuation/pawn/low-ply maluses;
`ply_bfly_[]` gives the eval-change and prior-countermove updates the previous
move's butterfly slot. NPS unchanged within noise (about -1%).

Bench **1100147** (8.8: 1009314).

**Against 8.8** (8+0.08, SPRT [0, 5], cloud): stopped at 120 games for the
laptop run, +13 -13 =94, 0.0 +/- 30.1, LLR -0.05 (uninformative).

**Against 8.8** (40+0.4, SPRT [0, 5], laptop 16 cores): stopped by the owner at
about 3,000 games with **LOS 93%**, released on that.

## 8.8: quiet-check fix and engine speedups

Fixes 8.7's `MovePicker::skip_quiets()` dropping quiet checks in futile/LMP
nodes via a direct `generate_quiet_checks()` fast path, and adds a second wave
of bit-exact NPS speedups (+7.0% NPS over 8.7 / +17.0% over 8.6 on interleaved
bench):
- **Bugfix / MovePicker:**
  - Direct [`generate_quiet_checks()`](src/movegen.cpp) (direct, discovered,
    and castling checks, plus push promotions) when `skip_quiets()` is active,
    restoring 100% of quiet checks without generating/scoring non-checking
    quiets or computing `enemy_attacks()`.
  - Dedicated `score_quiets()` stripping TT/emitted killer moves in place, and
    early-exit `pick_next()`.
- **Speedups:**
  - **Bitboards & build (`CMakeLists.txt`, `src/bitboard.*`):** enabled `-mbmi`
    under `ENGINE_AVX2` (`tzcnt`/`blsr`/`andn`), `__builtin_ctzll` in `lsb()`,
    and L1-resident `RookEmpty`/`BishopEmpty` empty-ray pre-filters to skip
    ~80% of magic lookups.
  - **Position (`src/position.*`):** flat `StateInfo` stack (eliminates
    128-byte double-copy per move), saved `pawn_key`/`non_pawn_key` (zero
    Zobrist work on `unmake_move()`), `acc_ply` for zero-copy null moves,
    cached `king_sq_[2]`, dedicated fast `update_checkers()`/`is_attacked()`,
    and inline fast paths for `is_repetition()` and `insufficient_material()`.
  - **MoveGen (`src/movegen.cpp`):** bitboard shift pawn captures and
    compile-time unrolled piece generation.
  - **NNUE / Eval / Search (`src/nnue.cpp`, `src/evaluate.cpp`, `src/search.*`):**
    8-register AVX2 `add_sub`, spill-free 2-stream 4x-unrolled
    `output_squared_fine`, fixed Finny cache with diff/no-op fast paths,
    compact 8-byte `eval_cache` (512 KiB), single-probe `evaluate_lazy()`,
    direct `corr_total()`, null-move TT prefetch, and packed `uint16_t`
    `quiets_searched`.

Bench **1009314** (8.7: 1027955, 8.6: 1016816).

**Against 8.7** (8+0.08, SPRT [0, 5]): **H1** at 880 games, +140 -88 =652,
**+20.6 +/- 10.7**, LOS 99.99%, LLR 2.96, pentanomial [3, 56, 273, 102, 6].

**Against 8.7** (40+0.4, SPRT [0, 5], laptop 16 cores): **H1** at 1,090 games,
+122 -81 =887, **+13.1 +/- 8.3**, LOS 99.90%, LLR 2.96, pentanomial
[1, 61, 384, 94, 5].

## 8.7: bugfixes and NPS speedups

8.6's network (`nets/engine-8.6.nnue`) with search/position bugfixes and speedups (~+7% NPS on bench, +33% TT capacity at power-of-two Hash sizes):
- **Bugfixes:**
  - `Position::repetitions()` bounded by `plies_from_null` so it does not walk backwards across null moves (`src/position.*`).
  - Repetition, insufficient-material and fifty-move draw checks in `quiesce()`, `insufficient_material()` at `negamax()` entry, and fifty-move draw check no longer overrides checkmate on the 100th half-move (`src/search.cpp`).
  - Guarded LMP, SEE pruning and futility pruning with `best_score > -(TB_WIN - MAX_PLY)` so mate escapes are never pruned (`src/search.cpp`).
  - PV full-window re-search now uses `new_depth` instead of the decremented `full_depth` when `RESEARCH_SHALLOWER_CP` fires, and `PARTIAL_ITER` updates `result.score` (`src/search.cpp`).
- **Speedups:**
  - Lazy enemy attack map in `MovePicker` (computed only when quiet moves are reached), skipping quiet generation/scoring when `futile` is active (while preserving push promotions), and reusing `tte->eval` in `quiesce()` (`src/movepick.*`, `src/search.cpp`).
  - Removed incremental `psq_mg_`/`psq_eg_`/`phase_`/`minor_key_`/`major_key_` updates from `make_move`/`unmake_move` (computed on demand for the non-NNUE fallback) and made `pinned` lazy so `make_null_move()` skips check/pin work (`src/position.*`).
  - 64-byte aligned `ft_weight` rows with unrolled aligned AVX2 `add_sub` and `output_squared_fine` (`src/nnue.cpp`).
  - Lemire fast-range TT indexing with disjoint low-32-bit verification keys, recovering ~25% wasted Hash RAM (`src/tt.*`).

Bench **1027955** (8.6: 1016816).

**Against 8.6** (8+0.08, SPRT [0, 5]): **H1** at 1,884 games, +287 -223
=1374, **+11.8 +/- 7.7**, LOS 99.86%, LLR 2.96, pentanomial [13, 145, 563, 207, 14].

**Against 8.6** (40+0.4, SPRT [0, 5], laptop 16 cores): stopped by the owner
at 2,138 games, +250 -240 =1648, **+1.6 +/- 6.7**, LOS 68.4%, LLR -0.38,
pentanomial [12, 161, 718, 161, 17]. Released on the strong 8+0.08 H1,
non-regression at 40+0.4, bugfixes and NPS/TT-capacity gains.

## 8.6: bullet-trained net (v22)

8.5's search with a new network, `nets/engine-8.6.nnue` (same shape as 8.3's:
1536 hidden units, SCReLU, 4 mirrored king buckets, 8 output buckets, fine
output). Trained with bullet (`scripts/bullet`, `train --king-buckets 4`),
warm-started from 8.3 (`scripts/nnue/e2nn_to_bullet.py`, `--init-from`) on
1.77B positions (the 1.16B used for 8.3 interleaved with 620M new positions
from the cloud generators), 300 superbatches of 100M, cosine LR. On 8.3's
scale (mean |eval| 147.1 vs 147.4 cp, correlation 0.988). Bench **1016816**
(8.5: 1070445).

**Against 8.4.1** (8+0.08, SPRT [0, 5]): **H1** at 2,520 games, +345 -283
=1892, **+8.6 +/- 6.3**, LLR 2.97, pentanomial [8, 195, 804, 233, 20].
At 40+0.4, stopped at 1,000 games: +88 -80 =832, +2.8 +/- 7.9.

**Against 8.5** (40+0.4, SPRT [0, 5]): released by the owner's rule (LOS
95% past 1,000 games) at 3,042 games, +288 -252 =2502, **+4.1 +/- 4.6**,
LOS 96.0%, LLR 1.46, pentanomial [3, 179, 1124, 209, 6].

## 8.5: capture futility + low-ply history

8.4.1 plus two search changes in `src/search.cpp`:
- **Capture futility** (`CAP_FUT_DEPTH` 5): at depth 5 or less off the main
  line, a capture is skipped when the static evaluation plus the captured
  piece, a margin and its capture history still can't reach alpha.
- **Low-ply history** (`LOW_PLY_HIST` 200): a quiet-move history table for
  each of the first 5 plies from the root, cleared each search, added to
  quiet-move ordering at 200 / (ply + 1) percent.

Bench **1070445** (8.4.1: 1030481).

**Against 8.4.1** (40+0.4, SPRT [0, 5]): released by the owner's rule (LOS
95% past 1,000 games) at 1,118 games, +90 -66 =962, **+7.5 +/- 6.8**,
LOS 98.4%, LLR 2.06.

## 8.4.1: fresher table entries

8.4 plus one search change (`TT_FRESH_MARGIN` 3 in `src/search.cpp`): a
new result for a position already in the transposition table replaces the
stored entry unless the stored one is more than 3 plies deeper (before:
only if not deeper). Bench **1030481** (8.4: 1096068).

**Against 8.3.1** (as 8.3.2, 40+0.4, SPRT [0, 5]): H1 at 2,182 games,
+206 -161 =1815, **+7.2 +/- 5.5**, LOS 99.5%.

**Against 8.4** (40+0.4, SPRT [0, 5]): released by the owner at 880 games,
+81 -62 =737, **+7.5 +/- 8.1**, LOS 96.6%, LLR 1.49.

## 8.4: threat history

8.3.1 plus one search change (`THREAT_HIST` 1 in `src/search.cpp`): the
main quiet-move history is kept in four tables instead of one, chosen by
whether the move's start square and its target square are attacked by
the opponent (`hist_bucket` in `src/movepick.h`), as Ethereal and Berserk
do. A move that takes an attacked piece to safety and the same move into
an attacked square are now learned apart. Ordering, history pruning and
late move reductions all read the bucket's entry. Same network as 8.3.
Bench **1096068** (8.3.1: 1003661).

**Against 8.3.1** (cloud, 40+0.4, 4 at a time, SPRT [0, 5]): released by
the owner's rule (at LOS 95%) before the SPRT finished, at **4,700
games**, +425 -382 =3893, **+3.2 +/- 3.8**, LOS 95.1%, LLR 0.92 (31%),
pentanomial [4, 296, 1713, 327, 10]. The run was resumed once after a
container restart. A first run at 3 at a time was abandoned after 17
games when the owner asked for 4.

## 8.3.1: quiescence stand-pat softening

8.3 plus one search change (`QS_STANDPAT_SOFT` 1 in `src/search.cpp`):
when quiescence search stands pat at or above beta (outside mate
scores), it returns the average of the corrected static evaluation and
beta instead of the evaluation itself, as Stockfish does. A stand pat
far above beta is an estimate, not a proven margin. (Fail-high softening
in the main search was flat on 7.0; quiescence was never tried.) Same
network as 8.3. Bench **1003661** (8.3: 990463).

**Against 8.3** (cloud, 40+0.4, 4 at a time, SPRT [0, 5]): **H1 after
1,982 games**, +175 -135 =1672, **+7.0 +/- 5.4**, LOS 99.4%, LLR 2.96,
pentanomial [1, 99, 753, 135, 3]. An earlier run of the same build, cut
short at 3,020 games when the container was replaced, stood at +238 -214
=2568, +2.8 +/- 4.4, LOS 89.3%; both together: 4,900 games, +403 -347
=4150, about **+4.0 +/- 3.8**.

## 8.3: the same run, finished (epoch 10)

8.2's code with run v17-1536-warm's **final net (epoch 10)** instead of
its epoch 7: same 1,536 units, 4 king buckets, 660M + ~500M fresh
positions; re-exported on 7.3's scale (x1.021), built in as
`nets/engine-8.3.nnue`. Bench **990463** (8.2: 1083398).

**Against 8.2** (cloud, 8+0.08, 4 at a time, SPRT [0, 5], both 8.2's
code): **H1 after 1,186 games**, +180 -129 =877, **+15.0 +/- 9.0**, LOS
99.94%, LLR 2.95, pentanomial [2, 86, 371, 127, 7] (released by the owner
at 1,080 games, +14.5, before the SPRT finished). The last three epochs,
at the lowest learning rate, added as much again as 8.2 had over 8.1:
about +30 over 8.1 in all.

## 8.2: a 1536-unit network warm-started on fresh data

8.1's code with a new network: **1,536 hidden units** (was 1,024), 4 king
buckets, built in as `nets/engine-8.2.nnue` (network file version 3;
`NNUE_HIDDEN` 1536 by default in `src/accumulator.h`). Bench **1083398**
(8.1: 1207041), the same on AVX2, AVX-512 and WebAssembly.

How it was trained (owner's laptop):
1. Run v16-1536: 7.3's recipe at 1,536 units on the same 661.8M
   positions (`scripts/nnue/run_1536.ps1`). Its final net was **about
   equal to 8.0** (+1.0 +/- 8.2 over 1,780 games at 8+0.08, 0.0 +/- 9.4
   over 860 at 40+0.4); 8 king buckets did no better (-1.9 +/- 9.3, H0).
2. Run v17-1536-warm: `--init-from` v16-1536's final checkpoint, 10
   epochs on the old 660M plus **about 500M fresh positions from 8.0**
   (about 1.16B in all), otherwise the same flags. **8.2 is its epoch 7**,
   re-exported on 7.3's scale (x1.028).

**Against 8.1** (cloud, 8+0.08, 4 at a time, SPRT [0, 10], both 8.1's
code): **H1 after 960 games**, +168 -126 =666, **+15.2 +/- 11.6**, LOS
99.5%, LLR 2.96, pentanomial [5, 83, 272, 105, 15]. About 0.85x the
nodes/s of the 1,024-unit net. **At 40+0.4** (cloud, 3 at a time, SPRT
[0, 5], stopped at 480 games to test the run's epoch 10): +59 -32 =389,
**+19.6 +/- 12.4**, LOS 99.9%, LLR 2.14 (73%), pentanomial [0, 24, 167,
47, 2]: the gain holds, larger, at the longer time control. The bigger net
paid only once it had more data: the same size on the old data alone was
flat. Epochs 8-10 of the run are still to be tested (a further gain would
be 8.2.1).

## 8.1: eval-change history

8.0 with eval-change history (`EVAL_HIST_MUL` 100, `EVAL_HIST_MAX` 1800,
`EVAL_HIST_OFFSET` 600 in `src/search.cpp`): at each node, when the
opponent's last move was quiet, the change in static evaluation it caused
(its evaluation before plus ours after, negated, x10, clamped to +/-1800,
plus 600) trains that move's main history entry with the usual gravity,
as Stockfish does. Quiet moves that improve their side's position are
tried earlier elsewhere. Same network (`nets/engine-7.3.nnue`). Bench
**1207041** (8.0: 1213141).

**Against 8.0** (cloud, 40+0.4, 4 at a time, SPRT [0, 5]): released by
the owner before the SPRT finished, at **3,300 games**, +323 -286 =2691,
**+3.9 +/- 4.7**, LOS 95.0%, LLR 1.24 (42%), pentanomial [6, 211, 1180,
246, 7] (`~/matches/evalhist-80.log`). Continued after release for
confidence and stopped by the owner at **3,618 games**: +358 -313 =2947,
**+4.3 +/- 4.5**, LOS 97.1%, LLR 1.75 (60%), pentanomial [6, 233, 1289,
272, 9] (peak LLR 2.06, LOS 97.9% at 3,584). It led for the whole run (peak
+7.5, LOS 98.3%, LLR 2.02 at 1,580 games), unlike the flat changes before
it, whose early leads faded by 1,000 games. Comparable to 7.1's release
(+6 +/- 6, LOS 96.5%, LLR 1.60 at 40+0.4).

## 8.0: 7.6 renamed, the first version above 3600

The same code and network as 7.6 (net `nets/engine-7.3.nnue`), renamed by
the owner once it measured above 3600 on CCRL Blitz. Bench **1213141**
(unchanged).

**Against Bread 4.0.0** (tag `v4.0.0`, Jul 29 2026, its embedded network;
taken as **3620** on CCRL Blitz; cloud, 40+0.4, Hash 64, 1 thread each,
4 games at a time, `scripts/match.sh`'s book), with the earlier versions
in the same conditions:

| version | games | result | Elo | pentanomial [0-2] | performance |
|---|---|---|---|---|---|
| **7.6 = 8.0** | 1,300 | +152 -214 =934 | **-16.6 +/- 9.3** | [7, 161, 376, 99, 7] | **about 3603** |
| 7.5 | 750 | +65 -137 =548 | -33.5 +/- 12.8 | [11, 103, 212, 45, 4] | about 3587 |
| 7.4 | 480 (stopped) | +45 -82 =353 | -26.8 +/- 14.7 | [6, 56, 147, 31, 0] | about 3593 |
| 7.3 | 750 | +67 -142 =541 | -34.9 +/- 12.1 | [6, 110, 216, 39, 4] | about 3585 |
| 7.2 | 750 | +68 -141 =541 | -33.9 +/- 12.1 | [12, 94, 225, 43, 1] | about 3586 |

7.6 was planned at 750 games and extended to 1,300 by the owner to bring
the margin under 10 (`~/matches/76-bread4-ltc.log`; the "Finished match"
line midway is where it was paused to extend it). No time losses. About
an 80% chance that the true result is better than -20 (3600), counting
only the match's own error; Bread's own rating carries more. 7.5 at
8+0.08 against Bread: +163 -203 =634, -13.9 +/- 12.3 over 1,000 games
(`~/matches/75-bread4-stc.log`), about 20 Elo closer than at 40+0.4,
which fits Bread's larger network (768x8 king buckets -> 1536 pairwise ->
16 -> 1, about 9.6M parameters, against our 3.1M) paying off with time.

**Other outside checks at 40+0.4** (same conditions): 7.3 vs Thrawn 3.2
(3591) +143 -93 =514, +23.2 +/- 12.9 over 750 games (7.2: +25.1 +/-
13.9); 7.4 vs 7.0, +67 -35 =276, +29.5 +/- 17.5 over 378 games (stopped
by the owner; +47.5 +/- 23.9 at 8+0.08 over 302 games).

## 7.6: late quiet checks reduced

7.5 with late quiet moves that give check reduced by late move reductions,
a ply less than other quiet moves (`CHECK_LMR` 1 in `src/search.cpp`;
before, they were never reduced). Same network as 7.3. Bench **1213141**
(7.5: 1381697).

**Against 7.5** (cloud, 8moves_v3, 4 games at a time):

| time control | games | result | Elo | LLR (bounds) |
|---|---|---|---|---|
| 40+0.4 | 1,500 | +156 -119 =1225 | +8.6 +/- 6.8 | 2.49 (0/5), running |

Released by the owner at 1,500 games and recorded as **+8 Elo**
(`~/sprt-75-checklmr-ltc.log`). 82% draws. Not tested at 8+0.08.

## 7.5: cut-node negative extension

7.4 with the hash move searched a ply shallower at a cut node when the
singular test fails and the table's score is below beta (`CUT_NEG_EXT` 1
in `src/search.cpp`): other moves are about as good, and a refutation is
expected there anyway. (The existing negative extension only covered the
case where the table's score beats beta.) Same network as 7.3. Bench
**1381697** (7.4: 1425857).

**Against 7.4** (cloud, 8moves_v3, 4 games at a time):

| time control | games | result | Elo | LLR (bounds) |
|---|---|---|---|---|
| 40+0.4 | 2,390 | +235 -187 =1968 | **+7.0 +/- 5.4** | 2.96 (0/5), passed |

Pentanomial [4, 141, 854, 195, 1], LOS 99.5%. Released by the owner at
1,962 games (+6.6 +/- 5.9, LLR 2.24); the SPRT passed after, played as
three runs split by container restarts and computed over all of them
(`~/matches/cutneg-74.log`). 82% draws. On 7.3 the same change was flat, +0.4 +/- 6.0 over 1,940 games
(stopped). Not tested at 8+0.08.

## 7.4: quiet moves reduced more after a noisy hash move

7.3 with one more ply of late move reduction for quiet moves when the hash
move is a capture or promotion (`TT_NOISY_LMR` 1): the position is tactical
and its best move is a noisy one, so the late quiet moves matter less. Same
network as 7.3. Bench **1425857** (7.3: 1290299).

**Against 7.3** (cloud, 8moves_v3, 4 games at a time):

| time control | games | result | Elo | LLR (bounds) |
|---|---|---|---|---|
| 40+0.4 | 1,922 | +193 -142 =1587 | **+9.2 +/- 5.9** | 3.75 (0/5), passed |

Pentanomial [4, 96, 711, 145, 5]. Played as three runs (780, 62 and 1,080
games) because the cloud container restarted twice; the Elo and LLR are
computed over all three together (each run alone was short of the bound).
86% draws. Not tested at 8+0.08 before release (a check was started
after).

## 7.3: king buckets, trained longer

7.2's code (the v15 trainer and engine work: king input buckets, fine output
weights, refresh cache) with the owner's run v15 network (`--hidden 1024
--wdl 0.4 --epochs 20 --screlu --output-buckets 8 --lr-end 0.01 --ema 0.25
--fine-output --king-buckets 4 --factorize --bucket-decay 1 --loss-power
2.5`, 661.8M positions): 7.2's net plus 4 king buckets (factorised, pulled
toward the shared weights), the learning rate falling 100x, a moving average
of the weights, power-2.5 loss and fine output weights. The net came out
colder than 7.2's, so net-20 was re-exported on 7.2's scale
(`export.py --fine-output --scale 1.061`). Built in as
`nets/engine-7.3.nnue` (network file version 3). Bench **1290299**
(7.2: 1224793).

**Against 7.2** (owner's laptop, 8moves_v3; 7.2 = this build with
`EvalFile` 7.2's net, bench 1224793):

| time control | games | result | Elo | LOS | LLR (bounds) |
|---|---|---|---|---|---|
| 40+0.4 | 1,112 | +179 -124 =809 | **+17.2 +/- 9.8** | 99.97% | 2.94, H1 (0/5) |
| 8+0.08 | 354 | +80 -40 =234 | **+39.4 +/- 20.6** | 99.99% | 2.96, H1 (0/10) |

Pentanomial [3, 83, 336, 124, 10] and [2, 27, 84, 57, 7]; no time
losses. 40+0.4: the first 198 games at 3 games at a time (+28), the rest
at 12 (about +14). 8+0.08: 10 at a time, 13 minutes.

The same run's earlier nets, each on 7.2's scale: epoch 5 -33 +/- 22
(8+0.08, H0, 388 games); epoch 10 +6 +/- 12 (8+0.08, 1,260 games) and
-4 +/- 18 (40+0.4, 360 games); epoch 15 -2 +/- 17 (40+0.4, 420 games),
all stopped when the next net was ready. Most of the gain came in the last
five epochs, at the lowest learning rate. For comparison, the withdrawn
7.2.1 (v14b, king buckets without the factoriser, epoch 10) was +3 +/- 8
over 7.2 at 40+0.4.

## 7.2.1: king buckets (withdrawn Nov 23)

Withdrawn by the owner: main is back on 7.2's network and name, waiting
for a better-trained king-bucket net. The king-bucket code stays (it loads
7.2's net and plays the same moves, bench 1224793).

7.2 with king input buckets: the owner's run v14b (v13's command plus
`--king-buckets 4`, warm-started from v13's checkpoint with
`--init-from`), epoch 10 of 20, built in as `nets/engine-7.2.1.nnue`
(network file version 3: hidden 1024, SCReLU, 8 output buckets, 4 king
zones, mirrored). Each side's half of the first layer uses weights for its
own king's zone (castled corner, c-f back rank, second rank, further up);
a king move into another zone refreshes that side from a per-thread cache.
About 5% slower per node than 7.2.

**Against 7.2** (cloud, 8moves_v3, 4 games at a time):

| time control | games | result | Elo | LOS | LLR (bounds) |
|---|---|---|---|---|---|
| 8+0.08 | 646 | +102 -126 =418 | -13 +/- 15 | 4.4% | -2.96, H0 (0/10) |
| 40+0.4 | 1,760 | +235 -220 =1305 | **+3 +/- 8** | 77.2% | 0.15 (0/5), stopped |

Pentanomial [6, 85, 168, 55, 9] and [12, 148, 545, 163, 12]. Released by
the owner on the 40+0.4 result (+4 at 1,638 games; stopped at 1,760 to
build the release), as a base for
the finished v14b net (epoch 20). Bench **1248929** (7.2: 1224793).

## 7.2: output buckets

7.1.1's code with the owner's run v13 network (`--hidden 1024 --wdl 0.4
--epochs 20 --screlu --output-buckets 8`, the same data as 7.1's net):
SCReLU as 7.1, plus 8 output layers chosen by the number of pieces on the
board. Built in as `nets/engine-7.2.nnue` (network file version 2,
buckets 8). About 6% slower per node than 7.1.1.

**Against 7.1.1** (cloud, 8moves_v3, 4 games at a time):

| time control | games | result | Elo | LOS | LLR (bounds) |
|---|---|---|---|---|---|
| 8+0.08 | 412 | +76 -44 =292 | **+27 +/- 17** | 99.9% | 2.96, H1 (0/10) |
| 40+0.4 | 1,500 | +201 -168 =1131 | **+8 +/- 8** | 96.6% | 1.47 (0/5), stopped |

Pentanomial [1, 29, 119, 51, 6] and [5, 120, 475, 137, 13]. The 40+0.4
SPRT was stopped by the owner (it read +16 at 518 games, +3 at 1,200,
then +8), who released on both together, as with 7.1. Bench **1224793**
(7.1.1: 1382932).

**Against outside engines at 8+0.08** (Nov 20; Hash 64, 1 thread, 4 at a
time, as 7.0's runs):

| opponent | games | result | Elo | notes |
|---|---|---|---|---|
| Renegade 1.1.0 | 850 | +176 -157 =517 | +8 +/- 14 | H1 (-10/+10); 13 wins on Renegade time losses, about +2.5 without them |
| Thrawn 3.2 | 100 | +29 -19 =52 | +35 +/- 47 | stopped by the owner |

7.0 had -58 +/- 40 against Renegade at the same settings (H0 after 126
games), so 7.2 is roughly level with it where 7.0 was well behind.

**In the app** (Nov 20): WebAssembly rebuilt from 7.2 (wasm bench
1224793, the native bench), Android `versionCode` 10 / `versionName`
"7.2".

## 7.1.1: dead experiment code removed

7.1 with the code of nine switched-off failed experiments removed (each
is in `FAILED_EXPERIMENTS.md` with the commit that has its code): singular
memo, recapture extension, history extension, corrected-evaluation
reductions, near/far-miss reductions, network correction history (and
`nnue::signature`), TT eval refinement and volatility history. Two of
them still cost something while off: the volatility table was updated at
every node, and the 64K-entry singular-memo table was read and written on
every singular test. About 640 KB less memory per search thread.

Plays the same moves: bench **1382932**, as 7.1. 0.31% fewer instructions
for the bench (valgrind: 4,817,616,117 against 4,832,839,556). vs 7.1 at
8+0.08 (stopped by the owner, a check only): 700 games, +79 -76 =545,
+1 +/- 11, pentanomial [1, 57, 236, 50, 6].

## 7.1: a SCReLU network

7.0's code with the owner's run v12 network (`--hidden 1024 --wdl 0.4
--epochs 20 --screlu`, the same data as 7.0's net): the clipped hidden
units are squared before the output layer. Built in as
`nets/engine-7.1.nnue` (network file version 2). The engine reads the new
format (and output buckets, `--output-buckets`, not used yet) since commit
`9294859`; 7.0's network still benches the same with it. About 5% slower
per node.

**Against 7.0** (cloud, 8moves_v3, 4 games at a time):

| time control | games | result | Elo | LOS | LLR (bounds) |
|---|---|---|---|---|---|
| 8+0.08 | 1,324 | +227 -175 =922 | **+14 +/- 10** | 99.5% | 3.02, H1 (0/10) |
| 40+0.4 | 2,298 | +281 -243 =1774 | **+6 +/- 6** | 96.5% | 1.60 (0/5), stopped |

Pentanomial [15, 114, 361, 148, 24] and [8, 170, 756, 206, 9]. The 40+0.4
SPRT was stopped by the owner, who released on the two together. Bench
**1382932** (7.0: 1277145).

## 7.0: a new network (first released as 6.10)

Released on Nov 17 as 6.10 and renamed 7.0 the same day by the owner,
after matches against three outside engines put it at about 3550 on
CCRL Blitz (the owner's mark for 7.0). Same code, network and bench as
6.10.

**Against outside engines at 40+0.4** (Hash 64, 1 thread, 4 at a time,
SPRT -10 / +10; CCRL Blitz ratings from older list pages):

| opponent (CCRL Blitz) | games | result | Elo | SPRT |
|---|---|---|---|---|
| Berserk 8 (3553) | 108 | +23 -10 =75 | +42 +/- 31 | H1 |
| Renegade 1.1.0 (~3550) | 346 | +53 -70 =223 | -17 +/- 20 | H0 |
| Thrawn 3.2 (3591) | 230 | +27 -44 =159 | -26 +/- 24 | H0 |

About 3555 weighted by games. At 8+0.08 the picture differs a lot by
opponent (Berserk -1 +/- 12 over 1,160 games; Renegade -58 +/- 40, H0
after 126 games, +18 -39 =69; Thrawn +82 +/- 43), so the longer matches
are the ones that count; none was run at CCRL's own 2+1.

6.9's code with the owner's new network, a run's `net-20` (1,024 hidden
units, the same format as 6.0's), as `nets/engine-6.10.nnue` (now `nets/engine-7.0.nnue`). No search
change.

**Against 6.9** (cloud, 8moves_v3, 4 games at a time, both SPRTs passed):

| time control | games | result | Elo | LLR (bounds) |
|---|---|---|---|---|
| 40+0.4 | 984 | +142 -89 =753 | **+19 +/- 10** | 2.96, H1 (0/5) |
| 8+0.08 | 476 | +97 -59 =320 | **+28 +/- 17** | 3.02, H1 (0/10) |

Pentanomial [5, 61, 306, 116, 4] and [3, 36, 125, 68, 6]. At 40+0.4 it
read +36 at 420 games and drifted down. **Against Berserk 8** (CCRL Blitz
3553; Hash 64, 1 thread, SPRT -10/+10) at 8+0.08: stopped at 1,160
games, +227 -231 =702, **-1 +/- 12**, pentanomial [20, 131, 279, 133,
17]: level with Berserk at that time control, not proof of 3550 (one
opponent, short time control). A 40+0.4 run against it followed. Bench
**1277145** (6.9: 1471053).

## 6.9: re-search depth from the reduced search's result

6.8 with one search change, aimed at longer time controls. A late move
that beats alpha in its reduced search is searched again at full depth;
how far it beat the best score so far now sets the depth of that second
search: by more than 40 + 2 x depth centipawns, a ply deeper than full
depth; by less than 8, a ply shallower (`RESEARCH_DEEPER_CP` 40,
`RESEARCH_SHALLOWER_CP` 8; Stockfish's rule and values, untuned here).
Reductions grow with depth, so the re-searches matter more in longer
games.

**Against 6.8** (cloud, 8moves_v3, 4 games at a time, both stopped by
the owner before the SPRT finished):

| time control | games | result | Elo | LOS | LLR (bounds) |
|---|---|---|---|---|---|
| 40+0.4 | 1,018 | +129 -95 =794 | **+12 +/- 9** | 99.4% | 2.13 (0/5) |
| 8+0.08 | 978 | +144 -120 =714 | +9 +/- 10 | 94.7% | 1.27 (0/10) |

Pentanomial [1, 65, 350, 85, 8] and [0, 93, 285, 105, 6]. The 8+0.08
match was a check that it does not hurt at a short time control. Bench
**1471053** (6.8: 1440683). Network unchanged.

## 6.8: twelve more search values retuned

6.7 with a second SPSA of twelve values the first tune left out
(`scripts/tune/spsa.py`, 6,000 pairs at 8+0.08, `--r-end 0.02 --c-scale
2`, 4 at a time); the release uses the average of the last 1,000 pairs:

| value | 6.7 | 6.8 |
|---|---|---|
| `HIST_BONUS_MUL` | 200 | 323 |
| `HIST_BONUS_SUB` | 150 | 29 |
| `HIST_BONUS_MAX` | 1800 | 2461 |
| `HIST_GRAVITY` | 16384 | 12573 |
| `CONT_HIST_GRAVITY` | 16384 | 14859 |
| `CAPT_HIST_GRAVITY` | 16384 | 26137 |
| `CORR_LIMIT_CP` | 50 | 45 |
| `CORR_NON_PAWN_RATE` | 27 | 20 |
| `NULL_EVAL_DIV` | 200 | 65 |
| `CAPT_LMR_BASE` | 100 | 128 |
| `CAPT_LMR_HISTORY` | 4000 | 3825 |
| `IMPROVING_RFP` | 79 | 53 |

**Against 6.7** (cloud, 8+0.08, 8moves_v3, SPRT 0/10, 4 games at a
time): **H1 after 1,734 games**, +261 -211 =1262 (51.4%), **+10 Elo
(+/- 8)**, LLR 2.95. Bench **1440683** (6.7: 1626117). Network
unchanged. Only measured at 8+0.08 against 6.7; the values from halfway
through the tune were +20 at 8+0.08 but +4 +/- 9 at 40+0.4 (1,040 games,
stopped), and the final values were level with them at 8+0.08 (H0, 1,982
games, +0 +/- 8) and after 240 games at 60+0.5.

## 6.7: twelve search values retuned

6.6 with twelve pruning, reduction and history values retuned by SPSA
(`scripts/tune/spsa.py`, 6,000 pairs at 8+0.08, `--r-end 0.02 --c-scale
2`, 4 at a time, about 19 h; log and state in
`release-matches/spsa-66/`). The last tune was on 6.1, before 6.4
changed the tree and 6.5 the history. The values were still swinging at
the end, so the release uses the average of the last 1,000 pairs:

| value | 6.6 | 6.7 |
|---|---|---|
| `RFP_MARGIN` | 90 | 72 |
| `FUT_MARGIN` | 115 | 94 |
| `LMP_SCALE` | 80 | 69 |
| `SEE_QUIET_MARGIN` | 25 | 10 |
| `SEE_CAPTURE_MARGIN` | 97 | 67 |
| `LMR_BASE` | 98 | 64 |
| `LMR_DIV` | 198 | 280 |
| `LMR_HISTORY` | 2600 | 5319 |
| `HIST_PRUNE_MARGIN` | 4000 | 6431 |
| `SINGULAR_MARGIN` | 19 | 12 |
| `PROBCUT_MARGIN` | 222 | 190 |
| `ASP_DELTA` | 15 | 16 |

Late moves are reduced less overall and history decides more of which.
**Against 6.6** (cloud, 8+0.08, 8moves_v3, SPRT 0/10, 4 games at a time,
both sides the tuning build, the values set as options): **H1 after 754
games**, +132 -93 =529 (52.6%), **+18 Elo (+/- 13)**, pentanomial [3,
67, 205, 92, 10], LLR 2.95, LOS 99.7%. Bench **1626117** (6.6:
1169368). Network unchanged. Only measured at 8+0.08. Numbered 6.7, not
6.6.1, by the owner.

## 6.6: more time when the best move fails low

6.5 with the "fail-low rescue" on (`TM_FAIL_LOW_PCT` 150 in
`src/search.cpp`): when the previous depth's best move falls below the
aspiration window at the root, the hard time limit grows to 150% of
itself (4.5x the plan instead of 3x, still within half the clock), so
the re-search has time to find a replacement, which 6.4's
`PARTIAL_ITER` then plays even if the depth does not finish. The score
drop scaling from 4.3 only acts between finished depths. Older engines
(Crafty, Glaurung, early Stockfish) had this rule; most modern ones use
a larger fixed hard limit instead. **Against 6.5** (cloud, 8+0.08,
8moves_v3, SPRT 0/10, 4 games at a time, both sides the tuning build):
**cut at the 2-hour limit after 1,338 games, undecided**, +210 -172 =956
(51.4%), **+10 Elo (+/- 9)**, pentanomial [7, 114, 397, 136, 15], LLR
2.15 of 2.94, **LOS 98%**. It read 0 at 558 games. Released by the
owner on the LOS without a second leg. No time losses. Bench
**1169368**, unchanged (only clock-based searches differ). Network
unchanged. Only measured at 8+0.08. Not tried: the plain version, a hard
limit of 5x the plan for every move with no fail-low condition.

## 6.5: history kept between moves

6.4 keeping its history tables (main, continuation, capture) from one
move of the game to the next (`HIST_DECAY_SHIFT` 0 in `src/search.cpp`).
Until now every search began by dividing them all by 4, a leftover from
Engine 1.6, before history gravity bounded the values; they are still
cleared on `ucinewgame`. **Against 6.4** (cloud, 8+0.08, 8moves_v3, SPRT
0/10, 4 games at a time, both sides the tuning build), in two legs:

| leg | games | result | Elo | pentanomial | LLR (bound 2.94) |
|---|---|---|---|---|---|
| 1 (cut at the 2-hour limit) | 1,320 | +204 -182 =934 (50.8%) | +5.8 +/- 10.0 | [11, 131, 356, 149, 13] | 0.30 |
| 2 (stopped by the owner) | 458 | +74 -56 =328 (52.0%) | +13.7 +/- 15.2 | [2, 37, 132, 57, 1] | 1.41 |
| **both** | **1,778** | **+278 -238 =1262 (51.1%)** | **+8 +/- 8** | [13, 168, 488, 206, 14] | |

**LOS 96.6%.** The SPRT did not finish: released by the owner on the LOS,
as 6.2.1 was, and the second leg was stopped while it was ahead, so the
figure is likely a little high. No time losses. Bench **1169368**,
unchanged (bench runs one search per position, so it cannot show this).
Network unchanged. Only measured at 8+0.08. Not tried: keeping half
(`HIST_DECAY_SHIFT` 1).

## 6.4: three changes that were flat alone, on together

6.3 with three search changes switched on (all in `src/search.cpp`), each
flat when tested alone:
- **A move from a depth the clock cut short** (`PARTIAL_ITER` 1): when
  the hard time limit stops a depth part-way, a root move that already
  beat the previous depth's best move in it is played (6.3 discarded the
  unfinished depth). Alone, on 6.2.1: +2 +/- 9 over 1,480 games.
- **Quiescence uses the table** (`QS_TT` 1): it probes the table (a
  cutoff at null-window nodes when the bound allows) and stores its
  result at depth 0, only over an empty slot or another quiescence entry.
  Alone, on 6.3: +3 +/- 9 over 1,380 games.
- **Aspiration window of 15 cp instead of 35** (`ASP_DELTA` 15). Alone,
  on 6.3: 0 +/- 12 over 700 games.

**Against 6.3** (cloud, 8+0.08, 8moves_v3, SPRT 0/10, 4 games at a time,
both sides the tuning build), in two legs because a background match is
cut at 2 hours:

| leg | games | result | Elo | pentanomial | LLR (bound 2.94) |
|---|---|---|---|---|---|
| 1 (cut at the 2-hour limit) | 1,340 | +229 -189 =922 (51.5%) | +10.4 +/- 9.7 | [8, 122, 379, 144, 17] | 2.20 |
| 2 (stopped by the owner) | 1,260 | +182 -143 =935 (51.6%) | +10.8 +/- 9.1 | [10, 87, 393, 134, 6] | 2.63 |
| **both** | **2,600** | **+411 -332 =1857 (51.5%)** | **+11 +/- 7** | [18, 209, 772, 278, 23] | 4.82 |

Neither leg reached the bound on its own; the owner released on the two
together (the combined LLR is computed from the summed pentanomial
counts, not a single uninterrupted SPRT). No time losses. The single
results add up to +5, within the error of the +11 measured together, so
this reads as three small gains adding up rather than the changes
needing each other. Bench **1169368** (6.3: 1088726); the release build,
the tuning build and the tested binary with the three options set all
give it. Network unchanged. Only measured at 8+0.08. Fastchess warns
"Bestmove does not match beginning of last PV" for moves taken from an
unfinished depth (208 times in 2,600 games): expected, that depth
printed no line.

## 6.3: a larger share of the clock per move

6.2.1 planning **1/25 of the remaining clock per move** instead of 1/40
(`TM_MOVES`, new in `src/search.cpp`; plus 3/4 of the increment, as
before). The plan had been 1/40 since Engine 1, and 4.3's and 5.3's
scaling (stable best move, search effort) cut it further on quiet moves,
so games ended with much of the clock unspent. The caps are unchanged (a
fifth of the clock for the plan, half for the hard stop). **Against
6.2.1** (cloud, 8+0.08, 8moves_v3, SPRT 0/10, 4 games at a time, both
sides the tuning build): **H1 accepted after 448 games**, +93 -58 =297
(53.9%), **+27 Elo (+/- 17)**, pentanomial [2, 33, 124, 58, 7], no time
losses. Not extended to a fixed length (owner's call), so the figure is
likely high. **1/20 against 1/25**: stopped by the owner at 1,098 games,
+162 -170 =766 (49.6%), -3 +/- 11, LLR -2.40 (it read +15 at 280 games):
no better, 25 stays. Bench **1088726**, unchanged (only clock-based
searches differ). Network unchanged. Only measured at 8+0.08; check at
40+0.4. Also in the code, off until 6.4: `PARTIAL_ITER`, `QS_TT`
(quiescence uses the table) and `ASP_DELTA` (aspiration window width).

## 6.2.1: final SPSA values and a check extension near the leaves

6.2 with the finished SPSA run (4,000 pairs on 6.1 + the check extension,
rounded): `FUT_MARGIN` 174 -> 115, `LMP_SCALE` 85 -> 80, `IMPROVING_RFP`
72 -> 79, `IMPROVING_LMR_MOVE` 9 -> 10 (`RFP_MARGIN` 90, `NULL_DEEP_START`
7, `NULL_DEEP_DIV` 3 unchanged). Also the check extension only while the
remaining depth is below 7 (`CHECK_EXT_DEPTH`; was every check), held
from Nov 10 (+7 +/- 7 vs 6.1 at 40+0.4, LOS 96.6%) and tuned with.
**Against 6.2** (cloud, 8+0.08, 8moves_v3, SPRT 0/5, 4 games at a time):
**stopped undecided by the owner after 5,658 games**, +832 -789 =4037
(50.4%), **+3 Elo (+/- 5)**, LOS 86.9%, LLR 0.13 (4%). A first run, cut at
1,380 games by a container restart, read +12 +/- 9. Released on the LOS
(a retune, no new search code apart from the held extension). Bench
**1088726**. Network unchanged.

## 6.2: tuned pruning, "improving" and null-move values

6.1's code and network with seven values from the owner's SPSA run on 6.1
(taken at 2,380 of 4,000 pairs, rounded): `RFP_MARGIN` 94 -> 90,
`FUT_MARGIN` 147 -> 174, `LMP_SCALE` 102 -> 85, `IMPROVING_RFP` 45 -> 72,
`IMPROVING_LMR_MOVE` 6 -> 9, `NULL_DEEP_START` 10 -> 7, `NULL_DEEP_DIV`
4 -> 3. **Against 6.1** (cloud, 8+0.08, 8moves_v3, SPRT 0/10, 4 games at
a time): **H1 accepted after 960 games**, +154 -115 =691 (52.0%), **+14
Elo (+/- 11)**, LOS 99.5%, no time losses. Bench **1531486**. Network
unchanged. Version convention from here: 6.x for new features, 6.x.y for
retunes (the finished tune, if it beats 6.2, becomes 6.2.1).

## 6.1: gentle "improving" and a deeper null move for deep nodes

6.0's network with two search changes (from studying Berserk 8):
- **Gentle "improving":** improving = the static eval is above the one
  two plies earlier (no information counts as improving). Reverse
  futility margin 45 cp smaller when improving (`IMPROVING_RFP`); late
  quiet moves (6th on) at non-PV nodes one ply more reduction when not
  improving (`IMPROVING_LMR`, `IMPROVING_LMR_MOVE`). Alone vs 6.0: +6 +/- 7
  over 3,078 games (stopped, LOS 95%). Earlier "improving" versions (2.10)
  pruned far more and lost.
- **Deeper null move for deep nodes:** one more ply of null-move
  reduction from depth 10 (`NULL_DEEP_START`), one more every 4 plies
  after (`NULL_DEEP_DIV`); depths 3-9 unchanged. On top of improving:
  H1 after 1,032 games, +14 +/- 11.

**Together against 6.0** (cloud, 8+0.08, 8moves_v3, SPRT 0/10, 4 games at
a time): **H1 accepted after 1,126 games**, +174 -132 =820 (51.9%), **+13
Elo (+/- 10)**, LOS 99.4%, no time losses. Bench **1887286**. Network
unchanged (`nets/engine-6.0.nnue`). Also tried and switched off: the
table's score refining the static eval in pruning (`TT_EVAL_REFINE`, two
versions, -47 and -13; `FAILED_EXPERIMENTS.md`).

## 6.0 (released as 5.7): run 9's network (game result weight 0.4), deeper futility and late move pruning

Renamed 6.0 (Nov 9) after **1,000 games against Tucano 12.00** (CCRL
Blitz 3489; cloud, 10+0.1, 8moves_v3, 1 thread, Hash 64): **+242 -178
=580 (53.2%), +22 Elo (+/- 13)**, pentanomial [11, 105, 220, 137, 27]
(an SPRT -10/+10, H1 after 382 games, then 618 more), so **about 3510 on
CCRL Blitz**. The first version clearly above Tucano (5.5: -23 +/- 24).
Same code and network as 5.7; only the name and the network's file name
(`nets/engine-6.0.nnue`) changed. Bench **2285231**.


5.6 with three changes: **run 9's net-20** (`nets/engine-6.0.nnue`, 1,024
units; run 8 repeated with `train.py --wdl 0.4` instead of 0.25),
**futility pruning to depth 6** (`FUT_DEPTH` 3 -> 6) and **late move
pruning to depth 5** (`LMP_DEPTH` 3 -> 5). Separately each was flat or
unproven: the net -2 +/- 10 vs 5.6 at 8+0.08 but +15 +/- 21 vs run 8's net
at 40+0.4 (398 games, owner's laptop); futility +1 +/- 7 and late move
pruning 0 +/- 10 on 5.5. **Together, against 5.6** (owner's laptop, 8+0.08,
8moves_v3, SPRT 0/10): **H1 accepted after 1,502 games**, +330 -271 =901
(52.0%), **+14 Elo (+/- 11)**, LOS 99.4%. Bench **2285231**.
`build_wasm.sh` embeds the 5.7 network for the next app build (the app is
not rebuilt).

## 5.6: a 1,024-unit network (run 8, net-20)

5.5's code with a network twice as wide: **1,024 hidden units per side**
(was 512), `nets/engine-5.6.nnue` (the owner's laptop run 8 `net-20.nnue`).
`NNUE_HIDDEN` now defaults to 1024 (`src/accumulator.h`); a 512-unit net
needs `-DENGINE_NNUE_HIDDEN=512`. About 0.8x 5.5's nodes/s (best of 5
bench runs: 2.76M vs 3.30M). **Against 5.5** (cloud, 8+0.08, 8moves_v3,
SPRT 0/10, 4 games at a time, 64 MB): **H1 accepted after 804 games**,
+166 -119 =519 (52.9%), **+20 Elo (+/- 14)**, LOS 99.8%, no time losses.
(Run 8's net-9 was -26 +/- 19 over 352 games.) Bench **2435717**.
`build_wasm.sh` embeds the 5.6 network for the next app build (the app is
not rebuilt).

## 5.5: a network trained on 395M positions (run 7)

5.4's code with a new 512-unit network (`nets/engine-5.5.nnue`, the
owner's laptop run 7 `net-20.nnue`, replacing `engine-5.0.nnue`), trained
from scratch for 20 epochs on **394,989,080 positions** (52 files; run 6
had 216M). **Against 5.4** (cloud, 8+0.08, 8moves_v3, SPRT 0/10, 4 games
at a time; `release-matches/net20/`): **H1 accepted after 388 games**,
+92 -45 =251 (56.1%), +42 +/- 21, then extended to a fixed 800 games:
**+181 -105 =514 (54.75%), +33 Elo (+/- 14)**, LOS 100%, no time losses.
Bench **2808189**. `build_wasm.sh` now embeds the 5.5 network for the next
app build (the app is not rebuilt).

## Re-measurement of 5.1 to 5.4 (Nov 6, 2026)

Each release against the one before, rebuilt from its release commit, over
a fixed 800 games (cloud, 8+0.08, 8moves_v3, 4 games at a time,
`scripts/match.sh` with adjudication), against the figures recorded
above:

| Step | Recorded | Re-measured |
|---|---|---|
| 5.0 -> 5.1 | +12 +/- 11 | +10 +/- 13 |
| 5.1 -> 5.2 | +33 +/- 19 | +4 +/- 13 |
| 5.2 -> 5.3 | +20 +/- 14 | +3 +/- 13 |
| 5.3 -> 5.4 | +11 +/- 11 | +7 +/- 13 |

5.4 against 5.0 directly (800 games, 3 at a time): **+23 +/- 13**, not the
+76 the recorded steps add up to. Most of the gap is in 5.2 and 5.3, whose
SPRTs stopped early (482 and 868 games). Taking changes back out of 5.4 in
groups of three (800 games each, against 5.4) found nothing harmful:
reductions for captures, time by search effort and continuation
correction history together -7 +/- 12; negative extension, endgame scaling
and the stronger null move -16 +/- 13; double extension, threat-aware
reductions and history pruning -7 +/- 13. All nine stay. From 5.5 on, an
accepted SPRT is extended to a fixed length before its Elo is recorded.

## 5.4: history pruning, continuation correction history, stronger null move

5.3 plus the "second bumper build" (commit `f4a0fea`; same network):
three changes that were each flat alone, together. **Released early by
the owner** (to test it elsewhere) while its SPRT against 5.3 was still
running (at release: 1,258 games, +11 +/- 11, LOS 97.0%). **Final: H1
accepted after 2,658 games, 669 wins, 595 losses, 1,394 draws (51.4%),
+10 Elo (+/- 8)**, LOS 99.3%, no time losses (cloud, 8+0.08, SPRT 0/10, 4
games at a time; the last test on the old 1,000-opening file). Bench **2822382**. Code only, no APK.

- **History pruning:** off the main line at depth <= 3, a quiet move whose
  history plus both continuation histories is below -4000 per ply is
  skipped once a move has been searched (`HIST_PRUNE_*`). Alone on 5.2:
  +3 +/- 9.
- **Continuation correction history:** a fourth correction table keyed by
  the last two moves, learning at 10% with its own 16 cp limit
  (`CORR_CONT_*`). Alone: -3 on 5.2, flat on 4.0.
- **Stronger null move:** a ply more reduction per 200 cp the static
  evaluation is above beta, at most 3 (`NULL_EVAL_*`). Alone: flat on 2.2.

Also: SPRTs, tunes and release matches now use Stockfish's 8moves_v3
opening book (`scripts/8moves_v3.epd`, 34,700 lines).

## 5.3: ChessMcEngineFace — endgame scaling, threat-aware reductions, time by search effort; Syzygy and LTO

**Renamed:** the engine now reports itself as **ChessMcEngineFace 5.3**
(owner's choice; author unchanged).

5.2 plus the "bumper build" (commit `f1161db`; same network): three
changes that were each flat to slightly positive alone, together:
**against 5.2** (built with LTO; cloud, 8+0.08, SPRT 0/10, 4 games at a
time): **H1 accepted after 868 games**, 229 wins, 180 losses, 459 draws
(52.8%), **+20 Elo (+/- 14)**, LOS 99.75%, no time losses. Bench
**2656864**. Code only, no APK.

- **Endgame scaling** (`src/evaluate.cpp`, network scores only): below 40
  units of material (pawn 1, minor 3, rook 5, queen 9) the score is
  multiplied by (120 + material) / 160 (`MAT_SCALE_BASE`,
  `MAT_SCALE_FULL`), and by (200 - fifty-move counter) / 200
  (`FIFTY_SCALE_DIV`). Alone: +2 over 8,510 games.
- **Threat-aware reductions** (`src/search.cpp`): when the null move fails,
  its refutation is the opponent's threat; if it captures one of our
  pieces, moves of that piece are reduced a ply less (`THREAT_LMR`).
  Alone: +2 +/- 7.
- **Time by search effort:** nodes spent under each root move are counted;
  from depth 6 the soft time is scaled by (150 - share of nodes on the best
  move) % (`TM_NODE_*`): a best move that took most of the effort (clear
  position) moves sooner, a contested one gets more time. Alone: +1 +/- 7.

Also in this release, outside the SPRT:
- **Syzygy endgame tablebases** (UCI option `SyzygyPath`, off by default):
  Fathom (MIT, `src/fathom/`, unchanged). At the root the engine plays the
  tables' move; in the search, win/draw/loss probes after captures and
  pawn moves cut off. Checked on the 3-5 man tables against python-chess's
  own reader (300 positions, 0 mismatches). With tables vs without (on
  5.2): +20 +/- 17 over 580 games. Native build only.
- **Link-time optimization** on by default (`ENGINE_LTO`): about 2% faster,
  same moves.
- `CAPT_LMR_BASE` now really in hundredths of a ply (it was a whole-ply
  division); same behaviour at its value of 100.
- Switched-off code from the flat experiments (history pruning,
  continuation correction history, surprise clock): see
  `FAILED_EXPERIMENTS.md`.

## 5.2: reductions for captures, double and negative extensions

5.1 plus the changes below (commit `7a0a684`; same network).
**Against 5.1** (cloud, 8+0.08, SPRT 0/10, 4 games at a time): **H1
accepted after 482 games**, 133 wins, 88 losses, 261 draws (54.7%),
**+33 Elo (+/- 19)**, LOS 99.96%, no time losses. Bench **2626846**.
Code only, no APK. Each alone vs 5.1 first (2 at a time each, stopped
early by the owner): reductions for captures +10 +/- 15 after 640 games,
singular variants +20 +/- 16 after 660.

- **Late move reductions for captures** (`src/search.cpp`): captures
  from the third move at depth >= 3 get the LMR table's value less a ply
  (`CAPT_LMR_BASE`), a ply less per 4000 of capture history or more below
  zero (`CAPT_LMR_HISTORY`, at most two either way), one less on the main
  line and `CUT_NODE_LMR` more at cut nodes.
- **Double extension:** off the main line, a singular hash move whose
  alternatives fall more than 20 cp (`DOUBLE_EXT_MARGIN`) short of the
  test score gets two plies, at most 6 times on a line (`DOUBLE_EXT_MAX`).
- **Negative extension:** when the alternatives reach the test score
  (not singular), the test score is below beta (no multi-cut) but the
  table's score beats beta, the hash move is searched a ply shallower.

## 5.1: ProbCut

5.0 plus the change below (same network).
**Against 5.0** (cloud, 8+0.08, SPRT 0/10, 4 games at a time): **accepted
by the owner** after 1,340 games, 381 wins, 336 losses, 623 draws
(51.7%), **+12 Elo (+/- 11)**, LOS 97.9%, LLR 2.00 (SPRT undecided).
Bench **2607254**. Code only, no APK.

- **ProbCut** (`src/search.cpp`): at a non-PV node from depth 4
  (`PROBCUT_DEPTH`), not in check, captures whose SEE gains at least
  beta + 222 (`PROBCUT_MARGIN`) less the static eval get a quiescence
  check against beta + 222, then a search 4 plies shallower
  (`PROBCUT_REDUCTION`; at depth 4 the quiescence check alone). A pass
  stores a lower bound and returns. Skipped when the table holds a search
  at least depth - 3 deep scoring below beta + 222. The margin is from an
  SPSA (780 pairs; 200 -> 222); untuned (depth 5, margin 200) it was
  +4 +/- 9 over 1,978 games, and depth 4 vs 5 alone was flat
  (`FAILED_EXPERIMENTS.md`).

## 5.0: a network trained on 216M positions from 3.3-4.5

4.6's search with a new 512-unit network (`nets/engine-5.0.nnue`, the
owner's laptop run `run6/net-15.nnue`, replacing `engine-3.3.nnue`),
trained from scratch for 15 epochs on the owner's laptop GPU on
**215.9M positions**, all with book openings and `keep 4` (each quiet
position kept with probability 1/4): run 4's games from 3.3 (`part-*`),
run 5's 45.4M from 4.0 (cloud, `4.0-part-*`) and run 6's from 4.5
(`v6_part-*`). Validation 0.00867 at epoch 7 (not comparable with
earlier runs: harder, less repetitive data). **Owner's test: +21.5 Elo
against Stockfish 18 at `UCI_Elo` 3190** (the top of its scale), the
strongest version yet, hence 5.0. New bench signature **2795181** (4.6:
3078714). Code only: the phone app stays on 4.0.

## 4.6: more reduction at cut nodes

4.5 plus the change below (commit `c41831d`; same network).
**Against 4.5** (cloud, 8+0.08, SPRT 0/10, 4 games at a time): **accepted
by the owner's LOS rule** (97.5%) after 3,760 games, 917 wins, 849
losses, 1,994 draws (50.9%), **+6 Elo (+/- 6)**, LOS 97.5%, LLR 1.25
(SPRT undecided). Bench **3078714**. Code only, no APK. State in
`release-matches/cutnode/`. **To be retuned** (owner): a small gain, so
`CUT_NODE_LMR` goes into an SPSA with the other LMR values.

- **Cut nodes** (`src/search.*`): `negamax` knows whether a node is a
  cut node (a null-window node expected to fail high). The first move of
  a non-PV node flips it, later null-window moves are cut nodes, a
  re-search after a reduction flips it, full-window searches are not;
  null move flips it and the singular test keeps it. Late move reductions
  take one more ply at cut nodes (`CUT_NODE_LMR`, tunable).

## 4.5: capture history

4.4 plus the change below (commit `f3a8b73`; same network).
**Against 4.4** (cloud, 8+0.08, SPRT 0/10, 4 games at a time): **accepted
by the owner's LOS rule** (release when LOS reaches 97.5% if the SPRT has
not decided) after 1,720 games, 437 wins, 389 losses, 894 draws (51.4%),
**+10 Elo (+/- 10)**, LOS 97.7%, LLR 1.99 (SPRT undecided). Bench
**2926457**. Code only, no APK. State in `release-matches/capthist/`.

- **Capture history** (`src/movepick.*`, `src/search.*`): a table by
  moving piece, destination and captured piece type, updated with the
  same bonus and gravity as the quiet history (toward +/-16384, tunable
  `CAPT_HIST_GRAVITY`): a bonus for a capture that cuts off, a malus for
  every capture tried before the move that did. Captures are ordered by
  10 x the victim's value less the attacker's, plus history / 8, in the
  main search and in quiescence.

## 4.4: history gravity

4.3 plus the change below (commit `537f61e`; same network).
**Against 4.3** (cloud, 8+0.08, SPRT 0/10, 4 games at a time): **H1
accepted after 718 games**, 202 wins, 154 losses, 362 draws (53.3%),
**+23 Elo (+/- 15)**. Bench **2930588**. Code only, no APK. State in
`release-matches/gravity/`.

- **History gravity** (`src/search.cpp`): quiet-move history updates
  (the main table and both continuation tables) now move an entry toward
  +/-16384 by a share of the bonus that shrinks as it nears the limit,
  instead of adding until a hard cap. The bonus is larger and linear:
  min(200 x depth - 150, 1800), was depth squared. Late move reductions'
  history divisor is rescaled to match (`LMR_HISTORY` 200 -> 2600: the
  mean history seen there on the bench went from 164 to 2144). The five
  new values are tunable (`HIST_*`, `CONT_HIST_GRAVITY`).

## 4.3: smarter time use

4.2 plus the change below (commit `0476b93`; same network and search).
**Against 4.2** (cloud, 8+0.08, SPRT 0/10, 4 games at a time): **H1
accepted after 600 games**, 168 wins, 121 losses, 311 draws (53.9%),
**+27 Elo (+/- 17)**. Bench **3005772**, unchanged (only clock-based
searches are affected). Code only, no APK. State in
`release-matches/timeman/`.

- **Time use** (`src/search.*`): after each depth the planned time
  (remaining / 40 + 3/4 of the increment, as before) is scaled by how
  settled the search is: 130% when the best move just changed, 10% less
  for each depth it has survived (down to 70% after 6), plus 1% per
  centipawn the score fell since the last depth (at most 40%). The hard
  limit (3x the plan, half the clock) is unchanged; fixed `movetime`
  searches are not scaled. The five values are tunable (`TM_*`).

## 4.2: no sorting of quiet moves that will all be pruned

4.1 plus the change below (commit `fcda4f4`; same network). **Against 4.1**
(cloud, 8+0.08, SPRT 0/10, 4 games at a time): **H1 accepted after 976
games**, 259 wins, 208 losses, 509 draws (52.6%), **+18 Elo (+/- 13)**.
New bench signature **3005772** (4.1: 3236061), the same as the tested
build. Code only, no APK. State in `release-matches/speed2/`.

- **Skip sorting pruned quiet moves** (`src/movepick.*`, `src/search.cpp`):
  once futility or late move pruning prunes one quiet move, every later
  one is pruned too unless it gives check, so the picker hands the rest out
  as generated, without scoring or sorting, and the search tests each only
  for check (cheap since 4.1). Only the order of the few quiet checks
  searched changes. 15% more nodes/s, and 15% less time to depth 15.

## 4.1: faster code

4.0 with speed changes found by profiling (commits `66fc41c`, `a4eb9f8`;
same network and search rules). **Against 4.0** (`scripts/release_match.sh`,
cloud, 8+0.08, SPRT 0/10, 4 games at a time): **H1 accepted after 1,810
games**, 502 wins, 437 losses, 871 draws (51.8%), **+12 Elo (+/- 10)**.
New bench signature **3236061** (4.0: 3027103), the same as the tested
build. Code only: no APK (owner). State in `release-matches/speed1/`.

- **Cheap check test** (`src/position.*`): the squares from which each
  piece type would check the enemy king, and the pieces that would uncover
  a check, are worked out once per position on the first `gives_check`;
  each test is then a few bitwise ANDs instead of two slider lookups.
  Same search (bench unchanged); about 10% more nodes/s.
- **Move picker** (`src/movepick.*`, `src/search.cpp`): killer moves are
  tried before the quiet moves are generated and scored (unless a pawn can
  promote by a push), and captures are SEE-tested only when reached, in
  the main search and in quiescence. At depth 15, 3% less time than the
  check test alone.
- Profile of 4.0 before (callgrind, bench depth 9, search only): network
  ~20%, picking and scoring quiet moves ~15%, SEE at generation ~5%,
  check tests ~5.5%. Link-time optimization was tried and was 2-5%
  slower, so it was left out.

## 4.0: non-pawn correction history, tuned; above 3100

3.4 plus the change below (commit `01ca8c6`; same network). **Against
3.4**: H1 after 1,308 games, **+16 Elo (+/- 12)**. **Against Stockfish
18 at `UCI_Elo` 3100** (99% SPRT): H1 after 498 games, +30 +/- 22, the
first version above 3100, hence 4.0 by the owner's numbering rule (one
major version per hundred on Stockfish's scale). Bench **3027103**, the
same as the tested build. Code only: the phone app stays on 3.0. SPRTs
that stop early tend to overstate the gain; 3.4 was -5 +/- 19 against
3100, so about 3110-3120 is a fair estimate.

- **Non-pawn correction history, tuned** (commits `4464ca7`, `0eef8c3`,
  `9490f18`, `01ca8c6`; `src/position.*`, `src/search.*`): two more
  correction tables beside the pawn table, keyed by each side's non-pawn
  pieces (king included; a new incremental key in `Position`), the three
  corrections summed; every update moves each table by its share of the
  error they still leave together, the non-pawn tables at 27% of the
  pawn table's speed. SPSA (2,000 pairs at 8+0.08, `--r-end 0.005
  --c-scale 2`) set the correction limit to 50 cp (64), the maximum
  weight to 15/256 (16) and the non-pawn rate to 27% (25); `LMR_HISTORY`
  stayed at 200. **Against 3.4** (cloud, 8+0.08, SPRT 0/10, 4 at a time):
  **H1 accepted after 1,308 games**, 388 wins, 328 losses, 592 draws
  (52.3%), **+16 Elo (+/- 12)**. Bench **3027103**. At full learning
  rate the non-pawn tables lost (`FAILED_EXPERIMENTS.md`). **Against
  Stockfish 18 at `UCI_Elo` 3100** (99% SPRT, 10+0.1, `8moves_v3`): **H1
  after 498 games**, +173 -130 =195 (54.3%), **+30 +/- 22**: about 3130.

## 3.4: history in late move reductions, and correction history

3.3 plus the two search changes below (commit `b9a2ef3`; same network).
**Against 3.3** (`scripts/release_match.sh`, cloud, 8+0.08, SPRT 0/10, 4
games at a time): **H1 accepted after 812 games**, 231 wins, 178 losses,
403 draws (53.3%), **+23 Elo (+/- 15)**. New bench signature **2944258**
(3.3: 2826031), the same as the tested build. Code only: the phone app
stays on 3.0. An SPRT that stops early tends to overstate the gain. State
in `release-matches/rel34/`. Against Stockfish-3100 (99% SPRT, 10+0.1):
stopped at 660 games, -5 +/- 19: about 3095, not yet 4.0.

- **History in late move reductions** (commit `b4f1e10`, `src/search.cpp`):
  a late quiet move's history score (its own plus both continuation
  histories) takes a ply off its reduction per 200 points, or adds one per
  200 below zero, at most 2 either way (`LMR_HISTORY`). **Against 3.3**
  (`scripts/release_match.sh`, cloud, 8+0.08, SPRT 0/10, 4 games at a
  time): **H1 accepted after 2,048 games**, 544 wins, 477 losses, 1,027
  draws (51.6%), **+11 Elo (+/- 9)**. Bench **3450556** (22% more nodes:
  well-ordered moves are searched deeper).
- **Correction history** (commit `b9a2ef3`, `src/search.h`,
  `src/search.cpp`): the static evaluation is corrected by a running
  average of (search score - evaluation) for the pawn structure and side
  to move (16K entries each, keyed by the pawn hash, within +/-64 cp,
  weight min(depth + 1, 16) / 256 per update, from quiet results that bound
  the evaluation from the right side); the table keeps the raw evaluation.
  Main search and quiescence's stand-pat. **Against the history build
  above** (cloud, 8+0.08, SPRT 0/10, 4 at a time): **H1 accepted after 532
  games**, 159 wins, 112 losses, 261 draws (54.4%), **+31 Elo (+/- 18)**.
  Bench **2944258** (15% fewer nodes).

## 3.3: a 512-unit network, and faster network code

3.2's search with a network twice as wide, 768 -> **512**x2 -> 1
(`nets/engine-3.3.nnue`; trained on the owner's laptop GPU, 15 epochs, on
the same 346.5M positions as 3.2's), plus speed changes that leave the
search unchanged (commit `64a5f7c`). **Against 3.2** (owner's laptop,
8+0.08, SPRT 0/10, 12 games at a time, adjudication on): **H1 accepted
after 472 games**, 181 wins, 119 losses, 172 draws (56.6%), **+46 Elo
(+/- 23)**. New bench signature **2826031** (3.2: 2608402), the same as
the tested build. Code only: the phone app stays on 3.0. An SPRT that
stops early tends to overstate the gain.

- **The network alone** was only **+5 +/- 6** against 3.2 over 6,984
  games (LOS 94.7%, SPRT undecided): about 20% fewer nodes/s on the
  laptop (10% on the cloud CPU) took back most of what it evaluates
  better. Against Stockfish-3100 (cloud, 10+0.1): H0 after 558 games, -19
  +/- 22 (3.2: -25 +/- 25).
- **Speed** (`src/nnue.cpp`, `src/tt.h`, `src/search.cpp`): the network's
  updates written with AVX2, 32 units a step (the compiler's loops stepped
  16), and its output layer clamping with min/max in one pass for both
  sides; plain loops without AVX2 (WebAssembly). A prefetch of the
  transposition-table entry right after each move into a node that will
  probe it. Same evaluations and search (bench unchanged with and without
  AVX2). On the cloud CPU: +4% nodes/s at 512 (+1.5% at 256) and ~2% from
  the prefetch with a 64 MB table; on the laptop clearly more, judging by
  the jump from +5 to +46.
- `scripts/strength_match.sh`: `ALPHA=0.01` runs the SPRT at 99%.

## 3.2: a network trained on 350M positions

3.1's search with a new 256-unit network (`nets/engine-3.2.nnue`, the
training run's `net-15.nnue`), trained on
the owner's laptop GPU (15 epochs) on **346.5M positions**: 2.3's 50M,
2.7's 100M and **200M new ones from 3.0 with book openings** (data run 3,
`datagen`'s new `[book]` argument; random 8moves_v3 lines then 2-5 random
plies). Validation (2.3 data only in this run, see below) 0.00914 after
epoch 1, 0.00846 after epoch 13. **Against 3.1** (owner's laptop,
8+0.08, SPRT 0/10, 12 games at a time, adjudication on): **H1 accepted
after 278 games**, 129 wins, 60 losses, 89 draws (62.4%), **+88 Elo
(+/- 31)**. New bench signature **2608402** (3.1: 2851725), the same as
the tested build. Code only: the phone app stays on 3.0. An SPRT that
stops this early tends to overstate the gain.

**Playing strength: about 3080 (3050-3105) on Stockfish's scale.**
Against Stockfish 18 held to `UCI_Elo` 3050 (`scripts/strength_match.sh`;
cloud, 10+0.1, 4 games at a time, 1 thread and 64 MB each, `8moves_v3`
openings, adjudication on, SPRT -10/+10): **H1 accepted after 372
games** (stronger than Stockfish-3050), 132 wins, 102 losses, 138 draws
(54.0%), **+28 Elo (+/- 27)**, in 58 minutes. No time losses. 3.0
measured about 3010 the same way (at 3000). Against Stockfish-3100 (same
setup): **H0 accepted after 462 games** (weaker), 122 wins, 155 losses,
185 draws (46.4%), -25 Elo (+/- 25), so about 3075; between 3050 and
3100, consistent with the 3050 test.

- The trainer read each position from a random place in the files: fine
  while the data fit in memory, 13.5k positions/s on 11 GB. Batches now
  come from a shuffle buffer (chunks of consecutive positions, in random
  order, shuffled 16M at a time): ~220-280k positions/s on the laptop's
  GPU, ~26 min an epoch.
- Validation took the first 200k held-out positions in file order (here
  all 2.3 data); it now takes the same fraction from every file (after
  this run).

## 3.1: tuned search values + continuation history

3.0 plus SPSA-tuned pruning and reduction values (commit `6f9d162`) and
continuation history (commit `15f2781`). **Against 3.0** (`scripts/match.sh`,
cloud, **20+0.2**, SPRT 0/10, 4 games at a time, adjudication on): **H1
accepted after 1,226 games**, 323 wins, 269 losses, 634 draws (52.2%),
**+15 Elo (+/- 12)**, LOS 99.5%. New bench signature **2851725** (3.0:
3044298), the same as the tested build. Code only: the phone app stays
on 3.0. An SPRT that stops early tends to overstate the gain.

- **Tuning build and SPSA** (`src/tune.h`, `scripts/tune/spsa.py`): with
  `-DENGINE_TUNE=ON` the search parameters become UCI options; a
  fishtest-style SPSA run of 4,000 game pairs at 8+0.08 tuned 15 of them
  on 3.0. Rounded changes: futility pruning up to depth 3 (was 2), base
  -3, margin 147 (150); reverse futility margin 94 (90); SEE capture
  margin 97 (100); late move reductions 0.98 + ln d ln m / 1.98 (1 + ... /
  2); singular margin 1.9 x depth (2). Alone vs 3.0 at 8+0.08: +4 +/- 7
  over 3,560 games (LOS 88%), stopped undecided by the owner to test it
  with continuation history.
- **Continuation history** (`src/movepick.h`, `src/search.cpp`): how well
  a quiet move did after the moves one and two plies earlier, added to its
  history score in move ordering, updated like history. 16-bit entries
  (1.2 MB); speed within noise. First tried before NNUE (-7 +/- 17 at
  8+0.08); this is its first pass.

## 3.0: singular extensions, the first version above 3000

2.10 plus singular extensions (commit `0cf4005`). Named 3.0 by the owner:
the first version rated above 3000 on Stockfish's `UCI_Elo` scale. **Against 2.10**
(`scripts/release_match.sh`, cloud, 8+0.08, SPRT 0/10, 4 games at a time,
no adjudication): **H1 accepted after 368 games**, 121 wins, 73 losses,
174 draws (56.5%), **+46 Elo (+/- 22)**. No time losses. New bench
signature **3044298** (2.10: 1962997), the same as the tested build. An
SPRT that stops early tends to overstate the gain.

**Playing strength: about 3010 (2995-3025) on Stockfish's scale.**
Against Stockfish 18 held to `UCI_Elo` 3000 (`scripts/strength_match.sh`;
cloud, 10+0.1, 4 games at a time, 1 thread and 64 MB each, `8moves_v3`
openings, adjudication on): 471 wins, 434 losses, 395 draws after 1,300
games (51.4%), **+10 Elo (+/- 15)** over Stockfish-3000. The SPRT
(-10/+10) stood near 0 at 424 games; the owner then had it extended to a
fixed 1,424 games (SPRT off), and the session stopped it at 1,300. Its
LLR computed from the game pairs at 1,300 games: **+3.18**, past the
+2.94 for H1 (stronger than Stockfish-3000), so a narrow pass. No time
losses. 2.10 measured about 3000 the same way (even after 620 games).

- **Singular extensions** (`src/search.cpp`): from depth 8 (not at the
  root, and not past twice the iteration's depth), when the hash move's
  entry is a lower or exact bound at most 3 plies shallower and not a
  mate score, the other moves are searched to (depth - 1) / 2 against the
  table's score less 2 x depth, with the hash move left out. If none
  reaches it the hash move gets a ply more; if they do and that margin is
  at or above beta, the node cuts off (multi-cut). At bench 13: 44% of the
  8,145 tests extend, 34% cut off, and the tests cost 5% of the nodes.
- The tested build also has commit `a92cc44` (no change to the search):
  the static evaluation kept in the table entry, and `nnue::update`
  filling in the accumulators it passed over after a refresh.

## 2.10: keep the hash move after a fail low

2.9 plus two fixes (commits `48d9824`, `d8641a9`; tested as merge
`615c3c2`). Named 2.10 rather than 3.0 by the owner: it matched
Stockfish-3000 but didn't beat it.
**Against 2.9** (`scripts/release_match.sh`, cloud, 8+0.08, SPRT 0/10, 3
games at a time, no adjudication): **H1 accepted after 296 games** (112
wins, 54 losses, 130 draws, +69 +/- 27), then extended for a better
estimate and stopped by the owner at 700 games: 257 wins, 145 losses, 298
draws (58.0%), **+56 Elo (+/- 17)**, the final figure. The release build
searches identically to the tested one (same bench). New bench signature
**1962997** (2.9: 3300701). Code only, like 2.9: the phone app stays on
2.8.

First tested on top of 2.8, **against 2.8**
(`scripts/release_match.sh`, cloud, 8+0.08, SPRT 0/10, 3 games at a time,
no adjudication): **H1 accepted after 462 games**, 145 wins, 103 losses,
214 draws (54.5%), **+32 Elo (+/- 19)**. Bench signature on 2.8
**1820176** (2.8: 2933981).

**Playing strength: about 3000 (2980-3020) on Stockfish's scale.**
Against Stockfish 18 held to `UCI_Elo` 3000 (`scripts/strength_match.sh`;
cloud, 10+0.1, 3 games at a time, 1 thread and 64 MB each, `8moves_v3`
openings, adjudication on, SPRT -10/+10): undecided after two hours,
stopped at 620 games, 209 wins, 208 losses, 203 draws (50.1%), **+1 Elo
(+/- 22)** over Stockfish-3000 (LLR 0.09). It had led toward H0 (-13
+/- 28 at 360 games) before evening out. No time losses. 2.7 measured
about 2920 the same way (at 2900).

- **Hash move after a fail low** (`src/search.cpp`): at a node where every
  move scored below alpha, the highest of those scores picks a move more
  or less at random, and storing it overwrote the table's move for the
  position. Now a fail low keeps the move already stored for the same
  position and stores none for a new one (Stockfish's rule), so a revisit
  with no known best move also gets IIR. 38% fewer nodes on bench, 44% at
  bench 13; most of that is the extra IIR. Keeping the old move while
  still storing the noisy one for new positions saved only 3% (bench
  2856600, not match-tested).
- **FEN en passant square** (`src/position.cpp`): a square no pawn can
  have just passed (e.g. `4k3/8/8/3P4/8/8/8/4K3 w - e6`) is now dropped.
  Before, en passant "captured" from an empty square and read past the
  piece tables. No change to the search (bench unchanged).

## 2.9: a 256-unit network

2.8's search with a network twice as wide: 768 -> **256**x2 -> 1 (was
128), trained on the same 150M positions as 2.8 (20 epochs, cloud CPU).
**Against 2.8** (cloud, 8+0.08, SPRT 0/10, 4 games at a time,
adjudication on): **H1 accepted after 760 games**, 263 wins, 208 losses,
289 draws (53.6%), **+25 Elo (+/- 16)**. The release build searches
identically to the tested one (same bench). New bench signature
**3300701** (2.8: 2933981). Validation loss 0.00803 (2.8's net: 0.00813).

- The size is an option: `train.py --hidden N`, engine
  `-DENGINE_NNUE_HIDDEN=N` (the default, in `src/accumulator.h`, is now
  256; the built-in network must match it).
- Code only: the phone app stays on Engine 2.8 for now.

## 2.8: a network trained on 2.7's games

2.7's search with a new network (`nets/engine-2.8.nnue`). **Against 2.7**
(cloud, 8+0.08, SPRT 0/10, 4 games at a time, adjudication on): **H1
accepted after 242 games**, 116 wins, 45 losses, 81 draws (64.7%), **+105
Elo (+/- 33)**. The release build searches identically to the tested one
(same bench). New bench signature **2933981** (2.7: 2870078).

- **Data:** 100M new positions from 2.7's self-play at 5,000 nodes a move,
  with a random opening of 6-11 moves (was always 8, so either side can
  move first): 32% White wins, 35% draws, 32% Black wins (the 2.3 data
  leaned White, 37/31/32). About 26 hours on the cloud's 4 cores.
- **Training:** on the cloud CPU this time (the laptop was away), 20
  epochs, same network shape (768 -> 128x2 -> 1) and settings as 2.5.
- **Old data kept:** a net on the new 100M plus the old 50M (2.3's)
  beat one on the new 100M alone by **+16 Elo (+/- 12)** (H1 after 1,734
  games), so 2.8 uses all 150M.
- `-DENGINE_NET=<file>` now builds the engine with another network.

## 2.7: staged move generation (speed)

2.6 with moves generated and scored a stage at a time. **Against 2.6**
(cloud, 8+0.08, SPRT 0/10, 4 games at a time, adjudication on): **H1
accepted after 1,186 games**, 381 wins, 313 losses, 492 draws (52.9%),
**+20 Elo (+/- 14)**. New bench signature **2870078** (2.6: 3183003).

**Playing strength: about 2920 (2900-2940) on Stockfish's scale.** Against
Stockfish 18 held to `UCI_Elo` 2900 (`scripts/strength_match.sh`; cloud,
10+0.1, 3 games at a time, 1 thread and 64 MB each, Stockfish's
`8moves_v3` openings, adjudication on, SPRT -10/+10): **H1 accepted after
724 games**, 285 wins, 246 losses, 193 draws (52.7%), **+19 Elo (+/- 22)**
over Stockfish-2900. `UCI_Elo` is mapped to CCRL Blitz and calibrated at
longer time controls, so this is an estimate, not a list rating. One time
loss, Stockfish's (10 ms over). An earlier start on the random openings
(`engine-1/test/openings.epd`), stopped at 96 games to switch books, stood
at +45 -40 =11.

- **Staged move generation** (`src/movepick.h`, `MovePicker`): the hash
  move first, before anything is generated (checked with the new
  `pseudo_legal`), then the captures that don't lose material by SEE, the
  quiet moves (promotions, killers, then by history), and last the losing
  captures. A cutoff by an early move skips generating and scoring the
  rest. The order is score_moves' as before; only ties between equal
  scores come out differently (generation order), hence the new bench.
- **Lazy gives_check:** worked out only when a pruning rule needs it; LMR
  reads it from the position after the move. Same search on its own.
- **Speed:** about 7% fewer instructions per node than 2.6.
- **Test:** `tests/movepick_test.cpp`: the capture and quiet generators
  split the full one exactly, `pseudo_legal` agrees with the generator on
  all 65,536 move codes, and the picker returns every move once in score
  order (it catches four deliberately broken variants).

## 2.6: incremental NNUE updates (speed)

2.5's search and network, evaluated faster. **Against 2.5** (cloud,
8+0.08, SPRT 0/10, 4 games at a time, adjudication on): **H1 accepted
after 242 games**, 106 wins, 37 losses, 99 draws (64.3%), **+102 Elo
(+/- 32)**, no time losses. Evaluations are unchanged: bench signature
**3183003**, as 2.5.

- **Incremental accumulators:** `make_move` records the pieces each move
  adds and removes; the hidden layer's sums are kept per position
  (`src/accumulator.h`) and updated lazily at evaluation from the nearest
  computed position before, or from scratch when that is cheaper. Each
  accumulator is tagged with its network, so a new `EvalFile` never
  reuses stale sums.
- **Vectorized output layer:** the clipped-units-times-weights loop is now
  a plain 16-bit dot product the compiler vectorizes (`pmaddwd`); before,
  it ran one unit at a time and was a quarter of all instructions.
- **Speed:** bench about 1.14M -> 1.46M nodes/s on the cloud; NNUE went
  from 42% of the instructions to 8%. WebAssembly (with `-msimd128`)
  275k -> 1.25M nodes/s; the phone app is not rebuilt yet (still 2.5).
- **Test:** `tests/nnue_test.cpp` compares ~60,000 incremental evaluations
  with from-scratch ones (castling, en passant, promotions, null moves,
  unmaking, a change of network); it catches a broken castling update and
  a stale network.

## 2.5: the trained network

2.4 with the final network of the same training run (epoch 20 of 20; 2.4
had epoch 3). **Against 2.4** (cloud, 8+0.08, SPRT 0/10, 4 games at a
time, adjudication on): **H1 accepted after 332 games**, 156 wins, 81
losses, 95 draws (61.3%), **+80 Elo (+/- 30)**, LOS 100%, no time losses.
The release build (network built in, `nets/engine-2.5.nnue`) searches
identically to the tested setup (same scores and node counts at fixed depth
on four positions). New bench signature **3183003** (2.4: 3116434). Also
in the phone app (Android app version 2.5).

## 2.4: NNUE evaluation

2.3's search with a neural-network evaluation in place of the hand-written
one. **Against 2.3** (cloud, 8+0.08, SPRT 0/10, 4 games at a time,
adjudication on): **H1 accepted after 234 games**, 147 wins, 35 losses, 52
draws (73.9%), **+181 Elo (+/- 42)**, LOS 100%, no time losses. That test
ran 2.3's search with the network loaded from a file; the release build
(network built in) searches identically: same scores and node counts at
fixed depth on four test positions. Released on the owner's call without
a separate release match. New bench signature **3116434** (2.3: 3601124).

- **Network:** 768 inputs per side (piece kind x square, seen from that
  side) -> 128 hidden units (shared, clipped) -> both sides' units, side
  to move first -> 1 output. Integer inference (`src/nnue.h`), the hidden
  layer recomputed per evaluation (incremental updates are a later speed
  gain). About 20% fewer nodes/s than the hand-written evaluation, and
  more nodes per depth (pruning margins were tuned for the old scale).
- **Training data:** 50M quiet positions from 2.3's self-play at 5,000
  nodes a move (`engine2 datagen`, cloud, ~10 hours on 4 cores).
- **Training:** `scripts/nnue/train.py` (PyTorch) on the owner's laptop GPU
  (RTX A2000): target 75% search score, 25% game result; this network is
  epoch 3 of a 20-epoch run (about 13 minutes of training).
- **Built in:** `nets/engine-2.4.nnue` (now `nets/engine-2.5.nnue`, 2.5's network), embedded at build time
  (`cmake/embed_net.cmake`). UCI `EvalFile`: a network file, `<empty>` for
  the built-in one, `classical` for the hand-written evaluation.
- **Phone app:** the WebAssembly build carries the network too (same bench
  node count); analysis reaches about depth 13 in 4 s.

## 2.3: internal iterative reduction and logarithmic LMR

**Release match against 2.2** (cloud, `scripts/release_match.sh`, 8+0.08,
SPRT 0/10, 4 games at a time, every game played out): **H1 accepted after
586 games**: 203 wins, 138 losses, 245 draws (55.5%), **+39 Elo (+/- 21)**,
LOS 99.99%, no time losses. Extended for a firmer estimate and stopped
by the owner at **760 games**: 261 wins, 180 losses, 319 draws (55.3%),
**+37 Elo (+/- 18)**, no time losses. New bench signature **3601124** (2.2: 6533990): 45% fewer nodes
for the same depths. Also in the phone app (`engine-1/app/engine2/`).

Not in 2.3: the transposition-table change (quiescence probes + buckets;
flat at 8+0.08, under test at 40+0.4) and continuation history (parked for
a longer time control); see `HANDOFF.md`.

- **Internal iterative reduction**: at depth 4 or more with no move from
  the transposition table (not at the root), search one ply shallower:
  without a remembered best move the ordering is poor. SPRT against 2.2
  (cloud, 8+0.08, 2 games at a time): **H1 accepted after 776 games**,
  267 wins, 204 losses, 305 draws (54.1%), **+28 Elo (+/- 17)**, LOS
  99.9%. Bench 5320123 (2.2: 6533990). The match was resumed once from
  its saved state after a container restart.
- **Logarithmic late move reductions** (mild version): late quiet moves
  reduced by 1 + ln(depth) ln(move number) / 2 from the third move, one
  ply less on the main line and for killers, never at the root, at most
  depth - 2 (was 1 ply, 2 after the tenth move). Against 2.2 + IIR (cloud,
  8+0.08, 3 games at a time): 2,180 games, 677 wins, 620 losses, 883 draws
  (51.3%), **+9 Elo (+/- 10)**, LOS 96%, LLR 1.54. **Accepted by the
  owner** on that evidence without a formal H1 (the SPRT was still between
  its bounds: a gain of this size takes thousands more games to settle).
  Bench 3601124 (2.2 + IIR: 5320123). The steeper version (divisor 1.75,
  an extra ply for zero-history moves) added nothing on top of IIR; see
  `FAILED_EXPERIMENTS.md`.

## 2.2: static exchange evaluation (SEE)

**Release match against 2.1** (owner's laptop, fastchess, 8+0.08, SPRT
0/10, 12 games at a time): **H1 accepted after 1,366 games**: 461 wins,
385 losses, 520 draws (52.8%), **+19 Elo (+/- 14)**, LOS 99.8%. New bench
signature **6533990** (2.1: 9557353): 32% fewer nodes for the same depths.

- `Position::see_ge(move, threshold)`: does the move, followed by the best
  recaptures on its square (each side taking with its cheapest piece and
  free to stop), win at least `threshold`? Swap algorithm with x-rays, en
  passant, promotion by the moving pawn, kings taking only when nothing can
  take back; pins ignored; values 100/325/325/500/900. Checked by
  `tests/see_test.cpp` against hand-worked exchanges and a slow recursive
  reference (84M comparisons on random playouts).
- Quiescence skips captures that lose material by SEE, replacing 1.6's
  pawn-guard rule. Flat on its own: -1 +/- 17 over 800 games vs 2.1.
- Captures that lose material by SEE are tried after the quiet moves
  instead of before the killers. +11 +/- 11 over 2,118 games vs the
  previous step (LLR 1.79, stopped; laptop).
- SEE pruning in the main search (non-PV nodes, depth <= 6, not in check,
  not checking moves, after the first move): skip quiet moves losing more
  than 25*depth^2 and captures losing more than 100*depth. +18 +/- 21 over
  540 games vs the previous step (LLR 1.18, stopped; cloud).

## 2.1: speed

Search and evaluation unchanged; the same work done faster. **About 28%
more nodes per second than 2.0** (median of 8 alternating `bench` runs:
2.02M -> 2.59M nodes/s on the cloud machine), 30% fewer instructions per
node (callgrind, bench depth 8).

**Release match against 2.0** (`scripts/release_match.sh`, 8+0.08, SPRT
0/10): **H1 accepted after 430 games**, 158 wins, 94 losses, 178 draws,
+52 Elo (+/- 24). Extended to 1,000 games for a firmer estimate: 354 wins,
249 losses, 397 draws (55.3%), **+37 Elo (+/- 16)**, no time losses. The
early-stopped SPRT overstated the gain, as expected.

- Material and piece-square sums kept up to date in `Position` instead of
  recounted every evaluation (as Engine 1.4 did in JS): 12% fewer
  instructions in the search. Bench unchanged.
- Pawn hash table for the pawn-structure terms, and the evaluation's
  arithmetic made exact (integers over a common denominator instead of
  floating point): about 8% fewer instructions per node. Engine 1.6 summed
  king danger's fractions in floating point, which sometimes landed a hair
  below a whole-number score and truncated 1 cp low; 0.13% of the
  positions the bench evaluates were affected (each one checked to be an
  exact integer). Scores still match Engine 1.6 on all 30,000 test
  positions. **New bench signature 9557353** (was 9559579).

- Move picking: the top ordering score is found with a loop the compiler
  vectorizes, then the first move with it (same move as before); move
  lists are no longer zeroed when created. About 6% fewer instructions.
- Futility and late move pruning are decided before making the move, with
  a new `Position::gives_check` instead of making the move to look: about
  8% fewer instructions, and the biggest wall-time gain. Tested against
  making the move on 5.3M random-playout moves.

Tried and dropped (no change in search, so no SPRT needed):
- Larger evaluation cache (2^18, 2^20 entries): slower in wall time, and
  it changes the search, because lazy evaluation uses a cached full score
  when there is one.
- BMI1/BMI2 instructions and link-time optimization: within noise.
- Trying the hash move before generating the rest: most move generation
  happens in quiescence, so at most ~4% to gain; not done.

## 2.0: Engine 1.6 ported to C++

Same search and evaluation as Engine 1.6, term for term: the evaluation gives
identical scores on 30,000 test positions. The only difference is speed:
about 1.2M nodes/s on the cloud machine (1.8M on the owner's laptop) against
Engine 1.6's ~200k, so it searches 2-3 plies deeper in the same time.

**Against Engine 1.6**, 200 games at 8+0.08, concurrency 3:
163 wins, 5 losses, 32 draws (89.5%), **+372 Elo (+/- 59)**.
One of the losses was on time; see below.

Bench signature: 9559579 nodes (`engine2 bench`, depth 11), the same on
Linux/gcc and Windows/MinGW.

### Time allocation fix

The time loss above: at 8+0.08 the clock drained below 100 ms over the last
15 moves because each move could take up to four times its planned time, and
the planned time leaned on the increment. Now the plan is capped at a fifth of
the clock and the hard limit at three times the plan or half the clock. A
test plays out a 300-move game at 8+0.08 to check the clock can't run out.

Checked with 200 games at 8+0.08 against the build above, on an otherwise
idle machine: no time losses, 56 wins, 61 losses, 83 draws, -9 Elo (+/- 33),
so no measurable change in strength.
