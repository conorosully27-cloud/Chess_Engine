# Engine 2 handoff

Start here when picking up Engine 2 in a new session. Companion files:
`README.md` (build, layout, tools), `NETWORK.md` (everything about the neural network and its training), `CHANGELOG.md` (every accepted change and
its measured Elo), `FAILED_EXPERIMENTS.md` (every rejected one), and Engine 1's
`../engine-1/ENGINE_CHANGELOG.md` and `../engine-1/FAILED_EXPERIMENTS.md` for the
history behind the search and evaluation (Engine 1's code was removed on Dec 24,
2026; its last version is commit `1576297`).

## Rejected: six-idea bundle on 9.4 (Jan 2)

Combo 6 (`9b33aeb`, all six 9.3 swarm ideas) vs 9.4 at 40+0.4: failed, about -1.5 Elo over about 6,000 games (owner's laptop). See `FAILED_EXPERIMENTS.md`. Only REFUTER_SAFE held up alone (now 9.5).

## Accepted: refuter-safe history pruning = 9.5 (Jan 2)

`REFUTER_SAFE` 1 (`claude/swarm-counter`) vs 9.4 at 40+0.4, 1t, 64 MB, SPRT [0, 5] (4 cores): released by the owner at **1,960 games**, +135 -104 =1721, **+5.5 +/- 5.1** Elo, LOS 98.2%, LLR +2.18, Ptnml [2, 85, 776, 114, 3] (before the 3,000-game LOS rule or H1; owner's call). Bench **731380** (9.4: 655859). Same session also tested on 9.4 and rejected: CORR_EXACT_PCT 50 (H0), CUT_NOTT_LMR 1 (H0), PV_DOUBLE_EXT_MARGIN 60 (H0); stopped flat: CAPT_FROM_HIST (+0.9, 1,960 games), LMP_TT_NOISY_PCT 75 (+1.8, 1,940 games).

## Accepted: non-improving LMR from move 3 = 9.4 (Jan 1)

`IMPROVING_LMR_MOVE` 10 -> 3 (`imp-lmr-93`) vs 9.3 at 40+0.4, 1t, 64 MB, SPRT [0, 5] (owner's laptop, 16 cores): released under the LOS rule at **2,242 games**, +210 -167 =1865, **+6.66 +/- 5.48** Elo, LOS 99.14%, LLR +1.39, Ptnml [4, 125, 821, 166, 5]. Bench **655859** (9.3: 661776; `bench 14`: -10.1% nodes).

## Accepted: non-improving LMP tightening = 9.3 (Jan 1)

`LMP_NOT_IMP_PCT` 70 (`lmp-not-imp-92`) vs 9.2 at 40+0.4, 1t, 64 MB, SPRT [0, 5] (owner's laptop, 16 cores): released under the LOS rule at **1,960 games**, +195 -165 =1600, **+5.32 +/- 6.13** Elo, LOS 95.55%, LLR +0.88, Ptnml [6, 114, 713, 138, 9] (includes 13 vs 3 laptop-sleep forfeits against 9.3; clean 1,944 games: +192 -152 =1600, ~+7.2 Elo). Bench **661776** (9.2: 723468).

## Accepted: deeper quiet pruning = 9.2 (Dec 31)

`LMP_DEPTH` 5 -> 7 and `FUT_DEPTH` 6 -> 7 (`deeper-pruning-91`) vs 9.1 at 40+0.4, 1t, 64 MB, SPRT [0, 5] (owner's laptop, 16 cores, two legs combined): released under the LOS rule at **2,310 games**, +210 -174 =1926, **+5.42 +/- 5.27** Elo, LOS 97.81%, LLR +1.16, Ptnml [0, 138, 847, 166, 4]. Bench **723468** (9.1: 747093).

## Failed: capture history weighted 200% in capture ordering (Dec 30, swarm-ordering)

`CAPT_ORDER_PCT` 200 (commit 4547746): vs 8.20 stopped for 8.21 at 2,880 games, +228 -202 =2450, +3.1 +/- 4.4, LOS 91.9%, LLR 0.64; vs 8.21 stopped for 8.22 (now 9.0) at 1,380 games, +101 -101 =1178, 0.0 +/- 6.4, LOS 50.0%, LLR -1.16. Switched off (100). Details in FAILED_EXPERIMENTS.md.

## Failed: quiescence capture history (Dec 29, swarm-ordering)

`QS_CAPT_BONUS` 100 (commit dd20d45): vs 8.18 +6.4 +/- 7.1 at 980 games (stopped for 8.19); vs 8.19 stopped for 8.20 at 1,320 games, +97 -101 =1122, -1.1 +/- 6.6, LOS 37.7%, LLR -1.55. Switched off (0). Details in FAILED_EXPERIMENTS.md.

## Dropped untested: history-relaxed good-capture test (Dec 28, swarm-ordering)

`GOOD_CAPT_HIST_DIV` 128 (commit 0a9adb9, bench 915785 on 8.18) was stopped at 0 games: it is the relax half of the failed capture-history SEE threshold on 8.12 (FAILED_EXPERIMENTS.md). Switched off (0); bench 912657. Replaced by quiescence capture history (`QS_CAPT_BONUS`).

## Accepted: recapture ordering = 8.18 (Dec 28, swarm-ordering)

`RECAPT_ORDER` 500 vs 8.17 at 40+0.4, SPRT [0, 5]: passed under the LOS rule at 3,360 games, +261 -220 =2879, **+4.2 +/- 3.9** Elo, LOS 98.4%, LLR 2.20, Ptnml [2, 156, 1324, 195, 3] (`~/matches/recapt-817-ltc.log`). Earlier vs 8.16 it was stopped without a verdict at 5,660 games (+1.5 +/- 3.2, LOS 83.0%, LLR -1.86) when 8.17 came out. Bench 912657; with `RECAPT_ORDER` 0 it is 964119 (8.17).

## Failed: capture-split continuation history (Dec 25, swarm-ordering)

`CONT_CAPT_SPLIT` 1 (commit d766cca) vs 8.16: 8+0.08 screen +0.7 +/- 9.0 at 1,000 games; 40+0.4 **H0** at 772 games, +47 -66 =659, -8.6 +/- 8.4 Elo, LLR -2.96. Switched off (0); bench 890519.

## Failed: main history weighted 50% in ordering (Dec 25, swarm-ordering)

`MAIN_ORDER_PCT` 50 (commit ce9c5cd) vs 8.16: 8+0.08 stopped at the 1,000-game cap, +102 -104 =794, -0.7 +/- 9.2 Elo, LOS 44.1%, LLR -0.72 (vs 8.15 earlier: 778 games, -2.2). At or below 0, so no 40+0.4. Switched off (100); bench 890519.

## Failed: main history weighted 200% in ordering (Dec 25, swarm-ordering)

`MAIN_ORDER_PCT` 200 (commit 501df60) vs 8.15: 8+0.08 **H0** at 796 games, +75 -110 =611, -15.3 +/- 10.7 Elo, LLR -2.97; no 40+0.4 run. 50% tested next.

## Failed: PV-node quiet history (Dec 25, swarm-ordering)

`EXACT_HIST_PCT` 100 (commit 3153252) vs 8.15: 8+0.08 stopped flat at 1,460 games, -1.2 +/- 8.4; 40+0.4 **H0** at 2,328 games, +168 -177 =1983, -1.3 +/- 5.0 Elo, LLR -2.95 (led +6.6, LOS 96.8% at 1,100 games, then faded). Switched off (0); bench 907235.

## Failed: reply history weighted 200% / 50% in ordering (Dec 24, swarm-ordering)

`CONT1_ORDER_PCT` 200 (commit 929dca3) vs 8.15: 8+0.08 **H0** at 1,014 games, +95 -126 =793, -10.6 +/- 9.2 Elo, LLR -2.95; no 40+0.4 run. 50% (7eb9a41) also **H0** at 8+0.08: 2,302 games, -3.6 +/- 6.3, LLR -2.96. Switched off (100); bench 907235.

## Failed: quiet-check ordering (Dec 24, swarm-ordering)

`CHECK_ORDER` 8000 (commit 917642c) vs 8.14: 8+0.08 stopped at 3,422 games, +1.2 +/- 5.3; 40+0.4 **H0** at 1,942 games, +151 -163 =1628, -2.2 +/- 5.5 Elo, LLR -2.95. Switched off (0). Details in FAILED_EXPERIMENTS.md.

## Failed: TT_PV_FRESH 2 alone (Dec 23, swarm-ordering)

`TT_PV_FRESH` 2 (commit 67dd3c7) vs 8.14: 8+0.08 stopped at 2,640 games, -1.3 +/- 6.0 (LLR -2.02, "+1 or less after 2,500" rule); 40+0.4 stopped at 260 games (-6.7 +/- 14.6) to start a new idea. Switched off (0); bench 867311.

## Failed: threat correction history (Dec 23, swarm-ordering)

`CORR_THREAT_RATE` 20 (commit e698e66) vs 8.14: 8+0.08 **H0** at 966 games, +98 -134 =734, -13.0 +/- 9.8 Elo, LLR -2.98; 40+0.4 stopped at 344 games (-1.0 +/- 13.0). Switched off (0); bench 867311. Details in FAILED_EXPERIMENTS.md.

## Failed: separate quadratic quiet-history bonus/malus (Dec 23, swarm-ordering)

`HIST_CURVE` (commit 300d61b) vs 8.13: 8+0.08 stopped unresolved at 2,260 games (+2.3 +/- 6.4, LLR -0.09); 40+0.4 **H0** at 1,354 games, +93 -110 =1151, -4.4 +/- 6.7 Elo, LLR -3.01. Switched off (0); bench 867311 on 8.14. Details in FAILED_EXPERIMENTS.md.

## Failed: lesser-attacker quiet ordering (Dec 19, swarm-ordering)

`ESCAPE_ORDER` (commit adf1d6a, 4000) vs 8.10: H0 at 2,212 games, +155 -163 =1894, -1.3 +/- 4.9 Elo, LLR -2.96. Switched off (0, bench 890946); details in FAILED_EXPERIMENTS.md.

## Paused: low-ply history (Dec 13, swarm-ordering)

Low-ply history (`LOW_PLY_HIST` 200, commit e8f5de1) vs 8.4 was paused at 882 games, +82 -68 =732, Elo +5.5 +/- 8.5, LLR 0.80, because the combined low-ply + capture-futility test on 8.4.1 covers it. Not a fail. Resume from `matches/run-20261213-161117/config.json` (`fastchess -config file=config.json`, log `~/matches/lowply-84.log`) if the combo fails.

## Next session: start here (Nov 9, after 6.1)

### Testing policy from 6.7 on (owner, Nov 14): read before any SPRT

1. **Every SPRT runs at the CCRL Blitz time control, 2 minutes + 1
   second a move** (`scripts/match.sh A B games 120+1 4`), no longer at
   8+0.08. CCRL Blitz is the list the engine is measured against, and
   values that are best at 8+0.08 (depth 17) are not necessarily best
   there. 8+0.08 is still fine for SPSA tunes and quick sanity checks,
   but it no longer decides what is released.
2. **Smaller gains are accepted.** The aim is steady improvement from
   many small confirmed steps, not only changes worth +10. Use SPRT
   bounds 0 / 5 (`ELO0=0 ELO1=5`), not 0 / 10, which rejects anything
   under about +5 by design.
3. **Score reports: no pentanomial explanation needed** (owner, Nov 16:
   "I don't care about the pentanomial that much"). Give games, W/L/D,
   Elo and LLR; the `Ptnml(0-2)` line can be recorded in logs but need
   not be explained in replies.

What this costs: a 120+1 game takes about 5 minutes, so 4 at a time is
about 50 games an hour, against about 650 at 8+0.08. A 2-hour leg is
about 100 games (+/- 35 Elo); resolving +5 takes thousands of games,
i.e. days on 4 cores. Plan tests in many resumed legs (keep the PGNs and
add up the pentanomial counts), test fewer things, and prefer bundles of
changes that each looked good at 8+0.08. More cores are the real fix.

Not yet settled by the owner: the confidence needed to release (it was
LOS 96% or more at 8+0.08), and whether engine-vs-engine checks
(Berserk 8, Renegade; so far 10+0.1) move to 120+1 too.

**Before 7.1.1: ChessMcEngineFace 7.1** (Nov 19) = 7.0 with
the owner's SCReLU network (run v12, `--screlu`, same data;
`nets/engine-7.1.nnue`): **+14 +/- 10 over 7.0 at 8+0.08** (H1, 1,324
games, LOS 99.5%) and **+6 +/- 6 at 40+0.4** (2,298 games, LOS 96.5%,
LLR 1.60 of 2.94, stopped by the owner, released on both together).
Bench **1382932**. Baseline for SPRTs: build it, copy to
`~/matches/engine2-7.1`. Next network (owner's run v13): the same with
`--output-buckets 8`, to test against 7.1.

### King buckets: the code (Nov 19, branch `claude/king-buckets`)

- **Trainer** (`scripts/nnue/train.py`): `--king-buckets 4` (or 8): each
  side's inputs offset by its own king's bucket (`KING_MAPS`; 4 = castled
  short corner a/b, centre or long c/d, rank 2, anything higher, all after
  mirroring), the squares mirrored left-right when that king is on files
  e-h. Mirroring folds kingside and queenside together, so the 4 zones are
  by how far the king is from its corner, not which side. The first layer
  is now stored input-major (`FeatureTransformer`, (inputs, hidden)) and,
  with king buckets, sparse (embedding_bag over the ~32 active inputs):
  through a transposed view the backward pass was ~70x slower; this way a
  4-bucket epoch costs about what a plain one did. Old checkpoints are
  transposed on load (`upgrade_state`; also their Adam moments on
  `--resume`). `--init-from CKPT` starts from another run's checkpoint,
  copying its input weights into every bucket (so v14 can start as v13).
  Network file version 3: version 2's header plus u32 king_buckets, u32
  mirror, u8 king_map[64]; first layer king_buckets x 768 rows.
- **Engine** (`src/nnue.cpp`): reads versions 1-3. Accumulators are kept
  per side (`Accumulator::net[2]`): a king move into another bucket (or
  across files d/e) recomputes that side only, from a per-thread cache of
  the sums last seen per side and bucket ("Finny table"), adding and
  removing only the pieces that differ. Plain nets take the old path: 7.2
  still benches **1224793**.
- **Checks:** dense and sparse first layers agree (1e-7); `check_net.py`
  engine vs trainer on fresh nets: mean 3.9 cp (4 buckets), 3.6 cp (8), as
  close as a plain net (6.3); `nnue_test` (60,707 incremental evaluations vs
  from scratch, through king moves, castling, null moves) passes with a
  4-bucket net built in; 7.2's net copied into 4 buckets (no mirror) benches
  1224793 exactly. Cost: +2.8% instructions, about 5% fewer nodes/s (the
  4x larger first layer misses the cache more).
- **To train v14:** the v13 command plus `--king-buckets 4`, optionally
  `--init-from <v13 run>/checkpoint.pt`; the net file is about 6.3 MB.

### Network roadmap (owner, Nov 19)

One unproven network change per training run, so a flat or worse net
points at one cause; once a change is proven, low-risk training tweaks
can ride along with it. Each run compared against the release before it
on the same data unless the step says otherwise (SPRT 8+0.08 0 / 10,
then 40+0.4 0 / 5). The SPSA on the owner's laptop (16 cores, 20+0.2)
waits until the network settles, so the margins are tuned once.

| Run | Change | Engine work | Why this order |
|---|---|---|---|
| v12 (7.1) | SCReLU | loader (done) | +14 at 8+0.08, +6 at 40+0.4 |
| v13 (7.2) | + 8 output buckets by piece count | none | +27 at 8+0.08, +8 at 40+0.4 |
| **v14 (7.2.1)** | **+ king input buckets: 4 zones for the side's own king, mirrored (king on files e-h uses flipped squares). Code on branch `claude/king-buckets` (Nov 19), waiting for the owner's training run** | accumulator per zone, refresh cache ("Finny tables") on zone changes; `train.py --king-buckets 4`; old nets still load | biggest expected gain (+20 to +50 in other engines); same data and 20 epochs as v13 for a clean comparison |
| v15 | training schedule: more epochs, learning rate falling 100x (now 10x), maybe a `--wdl` schedule | none | cheap, works with any architecture; can ride on v14's architecture |
| v16 | more king zones (8-16) and/or a bigger hidden layer (1536-2048), with more data | small (file format) | only once 4 zones is proven; both want more data |
| later | small extra hidden layers after the first (int8, SIMD), pairwise multiplication, threat inputs | large | biggest engine projects; after the simpler gains run out |

Data generation already skips positions in check, captures or promotions
as best move, and mate scores (`src/datagen.cpp`), so the gaps against
top engines are in the architecture. King buckets were listed as a next
step in the 2.x days and never tried. With king buckets each side's half
of the hidden layer uses weights for its own king's zone and sees all 32
pieces, so the opponent's king safety (our attackers near their king) is
learned in their half, not only our own.

**v14 post-mortem and v15 work (Nov 21-22, cloud; full detail in
`NETWORK.md` sections 4, 5 and 6):** v14 (4 king buckets, 660M
positions) lost to 7.2.
- **No bugs found** in the king-bucket trainer or engine code, or in the
  pause and resume.
- **The weakness:** too little data per bucket. The median first-layer
  row sees 1.9M positions instead of 8.3M, and the nets overfit.
- **New trainer options:**
  - `--factorize`: shared input weights that every bucket adds to.
  - `--bucket-decay L`: pulls the buckets' own weights toward the shared
    ones. On CPU tests, king buckets went from 4.2% worse than no buckets
    to **0.7% better** at 2.5M positions (`--bucket-decay 10`) and
    **0.97% better** at 10.4M (`--bucket-decay 1`, the setting for v15b).
    In games, a v15b-style net beat a v15a-style one by **+34 +/- 12 Elo
    over 1,640 games** (256 units, 10.4M positions, 8+0.08).
  - `--k`: the score -> win probability scale; `data.py` fits it (300 on
    7.2's games, against the 400 used so far).
  - `--wdl-end` (result weight schedule); `--tf32` is now opt-in.
- **Fine output weights** (activation 2, `--fine-output`,
  `scripts/nnue/export.py`): output rounding error 6.5 -> 0.7 cp on 7.2's
  net, +1.2% instructions per node.
- **Refresh cache** in one pass: -2.9% instructions with king-bucket nets.
- **Next:**
  1. Re-export v13's checkpoint with `--fine-output` as a 7.2.1 candidate
     (no training) and SPRT it against 7.2.
  2. v15a (v13 + `--lr-end 0.01`) and v15b (+ king buckets, factoriser,
     bucket decay); commands in `NETWORK.md` section 8.
  3. Fresh data from 7.2.

**Nov 22 (cloud), more v15 work** (detail in `NETWORK.md` section 3):
- **7.2 without its endgame scaling: H0, -12 +/- 10** (1,272 games): the
  output buckets do not replace it; keep it.
- **Extra hidden layers** (`train.py --layers 16,32`, network file
  version 4, engine support on AVX2 / AVX-512 / WebAssembly / plain with
  identical bench counts): **4.0% better validation** than one output
  layer on CPU (256 units, 10.4M positions), at about **0.7x the node
  rate** (1024 units), **but -38 +/- 22 in games** at 256 units. Not for
  v15.
- **Warm start** (`--init-from` a finished plain net, v15b recipe): 1.2%
  better validation than v15b from scratch after 2 epochs. For v15b:
  start from v13's checkpoint and train fewer epochs. **Games: +13.0 +/-
  12.0 over 1,500** (4 warm epochs vs 8 from scratch).
- **`--loss-power 2.5`**: **+17.0 +/- 11.4 over 1,620 games**; lower
  squared error too. The net comes out colder, so match the scale. In the
  owner's v15 run.
- **8 king buckets**: 0.2% better validation, about 7% fewer nodes/s than
  4. Not for v15.
- **`--k 300`**: much colder net (scale 0.83). Games queued.
- Trainer: records unpacked on the GPU, loss summed on the device;
  `diagnose.py` reports dead and sparse hidden units (7.2: none dead, 89%
  of values 0).

**Network speed and trainer review (Nov 20, cloud):**
- **train.py is faster, same results.** The first layer sums the 32 rows
  of the pieces on the board (`embedding_bag`) instead of multiplying a
  (B, 768) one-hot matrix, and the side to move is put first by swapping
  the (B, 32) inputs rather than the (B, 2048) hidden units (that
  `where` + `cat` was a third of a step). Decoding runs a few batches
  ahead in a thread; TF32 is on for CUDA matrix products. 2 epochs on
  600k test positions (1024, SCReLU, 8 buckets, CPU): **identical losses
  and byte-identical net files** to the old trainer, **31 s vs 52 s**.
  Not yet timed on the laptop GPU: compare the `pos/s` lines of a short
  `--limit` run against the old ~220-280k. Checkpoints are compatible.
  New `--lr-end F` (default 0.1 = as before; 0.01 for v15's 100x fall).
- **`-DENGINE_AVX512=ON`**: AVX-512 network code, same bench (1224793),
  all tests pass; on this cloud Xeon roughly +5-15% nodes/s (noisy VM,
  medians 1.78M vs 1.55M). Off by default (CPUs without AVX-512 crash).
- **Profile (callgrind, bench):** network ~37% of instructions (updates
  24%, output layer 12%), so a further network speedup of x% gives about
  0.4x% nodes/s.
- **Overflow headroom for v16:** the SCReLU output sum is int32. With
  7.2's weights the worst case is 0.90 of the int32 range (bucket 0), so
  1024 units are safe, but **2048 units could overflow**: sum each half
  separately and divide by QA before adding, or clamp, before v16.
- **Output-weight clip:** 23 of bucket 0's 2048 weights (2-5 pieces) sit
  at the +/-127 limit SCReLU's 16-bit multiply needs; other buckets 0-7.
  Mildly limiting in bare endgames only.
- **Merged with king buckets (7.2.1, Nov 22):** the king-bucket trainer's
  own sparse first layer (`FeatureTransformer`, input-major, any number of
  zones) was kept in place of the 32-row `embedding_bag` path above, which
  only handles plain nets; prefetch, TF32 and `--lr-end` were kept.

**Failed (Dec 19): upcoming repetition** (`UPCOMING_REP`, now 0): H0 vs 8.10 at 1,340 games, -3.6 +/- 6.3 (see FAILED_EXPERIMENTS.md).
A table of every reversible move keyed by its change to the position hash
(`Position::has_upcoming_repetition`, own implementation) finds nodes where
the side to move can step straight back into a position from 3+ plies ago;
there alpha is raised to the draw score. Bench 876982 (off = 890946 = 8.10).
SPRT [0, 5] vs 8.10 at 40+0.4, `~/matches/uprep-810.log`.

**Failed (Dec 19): quiet check-escape pruning in quiescence** (`QS_EVASION_PRUNE`, now 0): stopped by the owner near H0 vs 8.11 at 1,738 games, -1.4 +/- 5.3 (see FAILED_EXPERIMENTS.md).

**Failed (Dec 20): table ProbCut** (`TT_PROBCUT_MARGIN`, now 0; swarm-pruning `108de63`): stopped by the owner near H0 vs 8.12 at 400 games, -15.7 +/- 10.6, LLR -2.83 (see FAILED_EXPERIMENTS.md).

**Failed (Dec 21): capture-history pruning in quiescence** (`QS_CHIST_PRUNE`, now 0): H0 vs 8.12 at 2,684 games, -0.9 +/- 4.7 (see FAILED_EXPERIMENTS.md).

**Failed (Dec 28): score-based negative extension** (SING_SCORE_NEG_EXT 1; swarm-pruning `08b4e45`, switched off): vs 8.17 at 40+0.4, H0 at 1,048 games, -4.6 +/- 6.7, LOS 8.9%, LLR -2.97 (see FAILED_EXPERIMENTS.md).

**Failed (Dec 30): cut-node LMP** (LMP_CUT_PCT 75; swarm-pruning `b91c0e4`, switched off): vs 8.20 at 40+0.4, 1,598 games, -2.0 +/- 5.9, LOS 25.7%, LLR -2.43, stopped when 8.21 landed (see FAILED_EXPERIMENTS.md).

**Failed (Dec 29): correction-size RFP margin** (CORR_RFP_PCT 50; swarm-pruning `d312351`, switched off): H0 vs 8.20 at 40+0.4, 1,328 games, -2.9 +/- 5.9, LOS 16.8% (see FAILED_EXPERIMENTS.md).

**Failed (Dec 29): single-reply extension** (SINGLE_REPLY_EXT 1; swarm-pruning `e69ec5c`, switched off): vs 8.19 at 40+0.4, 1,300 games, +1.9 +/- 6.4, LOS 71.8%, LLR -0.30, stopped when 8.20 landed (see FAILED_EXPERIMENTS.md).

**Failed (Dec 28): passed-pawn reductions** (PASSED_LMR 1; swarm-pruning `78eb7d1`, switched off): vs 8.18 at 40+0.4, 1,000 games, -4.2 +/- 7.7, LOS 14.4%, LLR -2.13, stopped as negative when testing moved to 8.19 (see FAILED_EXPERIMENTS.md).

**Failed (Dec 27): stronger negative extension** (TT_NEG_EXT_EXTRA 1; swarm-pruning `751a8ec`, switched off): vs 8.17 at 40+0.4, H0 at 1,558 games, -3.4 +/- 6.0, LOS 13.9%, LLR -3.03 (vs 8.16: +1.8 +/- 7.7 at 958 games and +2.3 +/- 6.4 at 1,200 games, both cut short; see FAILED_EXPERIMENTS.md).

**Failed (Dec 26): null-move verification** (NULL_VERIFY_DEPTH 10; swarm-pruning `250c2a3`, switched off): vs 8.16 at 40+0.4, H0 at 4,644 games, +0.6 +/- 3.5, LOS 63.3%, LLR -3.06 (vs 8.15: +1.4 +/- 11.8 at 482 games before testing moved to 8.16; see FAILED_EXPERIMENTS.md).

**Failed (Dec 25): ProbCut margin cut when improving** (PROBCUT_IMPROVING 60; swarm-pruning `d5187de`, switched off): vs 8.15, -3.1 +/- 8.7 at 1,340 games at 8+0.08 (stopped by the owner), H0 at 40+0.4 at 1,488 games, -3.5 +/- 6.2, LLR -2.95 (see FAILED_EXPERIMENTS.md).

**Failed (Dec 24): deeper RFP with quadratic margin** (RFP_DEEP_DEPTH 7, RFP_DEEP_QUAD 30; swarm-pruning `3e10f13`, switched off): vs 8.15, +3.1 +/- 9.0 at 1,120 games at 8+0.08 (stopped by the owner), H0 at 40+0.4 at 854 games, -8.1 +/- 8.2, LLR -2.95 (see FAILED_EXPERIMENTS.md).

**Failed (Dec 24): SPSA of 14 pruning/extension values** (30+0.3, 6,000 pairs on 8.12; swarm-pruning `6c73bf3`, reverted): stopped by the owner vs 8.14, -7.6 +/- 10.9 at 780 games at 8+0.08, and +0.3 +/- 4.7 at 2,618 games at 40+0.4, LLR -1.92 (see FAILED_EXPERIMENTS.md).

**Version numbering:** 8.22 measured about 3656 combined in the
Bread/Cataphract/Motor gauntlet (see CHANGELOG 9.0), the owner's mark for
version 9, so 8.22 is now **9.0** and 8.23 is **9.1**. The next release is
**9.2**, then 9.3 and so on.

**Current best: ChessMcEngineFace 9.1** (Dec 31; released as 8.23) = 9.0 plus
defended-victim capture history (`CAPT_DEF_HIST` 1, `src/movepick.cpp` and
`src/search.cpp`: capture history split by whether the opponent attacks the
target square). Bench **747093**. Vs 9.0 at 40+0.4, SPRT [0, 5]: **H1** at
1,936 games, +158 -120 =1658, **+6.8 +/- 5.3**, LOS 99.4%, LLR 3.00. New
experiments go on top of 9.1.

**Previous best: ChessMcEngineFace 9.0** (Dec 30; released as 8.22) = 8.21 plus check SEE
pruning (`CHECK_SEE_MARGIN` 120, `src/search.cpp`: within SEE-pruning depth,
a checking move whose SEE loses more than 120 cp per ply of depth is pruned;
checks were exempt before). Bench **798629**. Vs 8.21 at 40+0.4, SPRT
[0, 5]: **H1** at 1,328 games, +101 -70 =1157, **+8.1 +/- 6.0**, LOS 99.6%,
LLR 3.05.
Gauntlet at 40+0.4, 750 games each: Bread 4.0.0 +51.8 +/- 11.4 (3677),
Cataphract 1.5.1 -3.7 +/- 10.7 (3649), Motor 0.9.0 -51.3 +/- 10.5 (3644);
combined **about 3656 +/- 6**, the first version above 3650.

**Previous best: ChessMcEngineFace 8.21** (Dec 29) = 8.20 plus a
late-capture limit in quiescence (`QS_LATE_LIMIT` 3, `src/search.cpp`: out
of check, at most three captures per quiescence node; promotions still
searched). Bench **908474**. Vs 8.20 at 40+0.4, SPRT [0, 5]: **H1** at
2,052 games, +164 -125 =1763, **+6.6 +/- 5.1**, LOS 99.4%, LLR 3.01.

**Previous best: ChessMcEngineFace 8.18** (Dec 28) = 8.17 plus recapture
ordering (`RECAPT_ORDER` 500, `src/movepick.cpp`: a capture on the square
the opponent's last move went to gets +500 on its MVV-LVA score, in the main
search and in quiescence). Bench **912657**. Vs 8.17 at 40+0.4, SPRT [0, 5]:
passed under the LOS rule at 3,360 games, **+4.2 +/- 3.9**, LOS 98.4%, LLR
2.20.

**Previous best: ChessMcEngineFace 8.17** (Dec 27) = 8.16 plus a
countermove ordering bonus (`COUNTER_BONUS` 8000: the quiet move that last
cut off after the opponent's last move gets +8000 on its history score).
Bench **964119**. Vs 8.16 at 40+0.4, SPRT [0, 5]: passed under the LOS rule
at 3,098 games, **+3.7 +/- 4.0**, LOS 96.4%, LLR 1.41.

**Previous best: ChessMcEngineFace 8.16** (Dec 25) = 8.15 plus even-trade
pruning in quiescence (`QS_FUT_MARGIN` 120: with the stand pat 120 or more
below alpha, captures with SEE below 1 are skipped). Bench **890519**. Vs
8.15 at 40+0.4, SPRT [0, 5]: released by the owner at 3,400 games before
H1, **+4.7 +/- 4.0**, LOS 98.9%, LLR 2.59. The phone app is still 8.15.

**Previous best: ChessMcEngineFace 8.15** (Dec 24) = 8.14 plus a new net,
`nets/engine-8.15.nnue` (v24: 8.6's v22 fine-tuned, 140 superbatches,
LR 1e-5 to 1e-7, result weight 0.3 to 0.6), and a `Threads` option (Lazy
SMP; default 1, so single-thread play is unchanged). Bench **907235**.
Vs 8.14 at 40+0.4, SPRT [0, 5]: **H1 at 2,402 games, +6.1 +/- 4.8**,
LOS 99.4%. Level at 8+0.08 (vs 8.13: -1.0 +/- 5.6, 2,700 games).
2 threads vs 1: +44.8 +/- 10.9 at 8+0.08.

**Previous: ChessMcEngineFace 8.14** (Dec 22) = 8.13 plus capped surprise
reductions (`LMR_SURPRISE_DEPTH` 10). Bench **867311**. Vs 8.13: H1 at
40+0.4, +10.6 +/- 7.3, 884 games.

**Previous: ChessMcEngineFace 8.13** (Dec 21) = 8.12 plus history-modulated
quiet SEE pruning (`SEE_QUIET_HIST_DIV` 128). Bench **916278**. Vs 8.12 at
40+0.4: +3.8 +/- 4.3, 3,840 games, LOS 95.8%.

**Previous: ChessMcEngineFace 8.12** (Dec 20) = 8.11 plus best-move churn
time management (`TM_CHURN_PCT` 15, `TM_CHURN_DECAY` 50 in `src/search.cpp`,
from swarm-tm-corr ed48fc5): a decaying count of best-move changes across
depths (each depth keeps 50%, a change adds 100) grows the soft time limit by
15% of the count. Clock-only, so bench is unchanged at **882458**. Vs 8.11 at
40+0.4 (cloud): released under the LOS rule at 2,620 games, +220 -190 =2210,
**+4.0 +/- 4.5**, LOS 95.8%, LLR 1.38. Final: H0 at 4,498 games,
+338 -330 =3830, +0.6 +/- 3.5, LOS 63.7%, LLR -3.03, so churn is roughly
neutral; the owner chose to keep it on (Dec 21). Earlier vs 8.10:
3,018 games, +3.8 +/- 4.1, LOS 96.4%. New experiments go on top of 8.12.

**Previous: ChessMcEngineFace 8.11** (Dec 19) = 8.10 plus triple
extension (`TRIPLE_EXT_MARGIN` 100 in `src/search.cpp`, from swarm-pruning
08bc596): a double-extended quiet hash move whose alternatives fall short of
the singular bound by more than 100 is extended three plies (counts toward
`DOUBLE_EXT_MAX`). Bench **882458**. Vs 8.10 at 40+0.4 (cloud): released under
the LOS rule at 1,002 games, +93 -73 =836, **+6.9 +/- 7.9**, LOS 95.7%,
LLR 1.35; final: **H1 at 4,292 games, +4.6 +/- 3.7**, LOS 99.3%. `UPCOMING_REP` is in the
code but off (0) pending its own SPRT. New experiments go on top of 8.11.

**Previous: ChessMcEngineFace 8.10** (Dec 19) = 8.9 plus aspiration
fail-high reduction (`ASP_FH_REDUCE` 1 in `src/search.cpp`: each fail high at
the root re-searches a ply shallower, down to depth - 3). Bench **890946**.
Vs 8.9: **+3.6 +/- 5.4 at 40+0.4** (laptop, 2,254 games, LOS 90%) and
**+5.8 +/- 5.9 at 8+0.08** (cloud, 2,680 games, LOS 97.5%); released by the
owner with both SPRTs still running for the final figures. New experiments
go on top of 8.10.

**Previous: ChessMcEngineFace 8.9** (Dec 17) = 8.8 plus a butterfly main
history: `HistoryTable` is `int16_t[threat bucket][colour * 64 + from][to]`
(`bfly_row()`, `src/movepick.h`) instead of `[threat bucket][piece][to]`, all
history parameters unchanged (Phase 2 #3a). Bench **1100147** (8.8: 1009314).
Vs 8.8 at 40+0.4 (laptop, 16 cores), SPRT [0, 5]: stopped by the owner at about
3,000 games, **LOS 93%**. Next in Phase 2 #3: a separate malus scale (3b), then a
bonus-curve change (3c) and `EVAL_HIST_OFFSET` 600 vs 0 (3d), each as its own
SPRT on top of 8.9; then #4 (capture-history SEE thresholds), #5 (3-entry TT
buckets), #6 (null-move verification, Lazy SMP).

**Previous: ChessMcEngineFace 8.8** (Dec 17) = 8.7 plus quiet-check fix in
`MovePicker::skip_quiets()` (direct `generate_quiet_checks()` fast path) and a
second wave of bit-exact speedups: `-mbmi` under `ENGINE_AVX2`,
`__builtin_ctzll` `lsb()`, `RookEmpty`/`BishopEmpty` pre-filters, flat
`StateInfo` stack with saved subkeys and zero-copy null-move accumulators
(`acc_ply`), cached king squares, fast `update_checkers`/`is_attacked`, inline
draw fast paths, bitboard pawn captures & unrolled piece movegen, dedicated
`score_quiets()`, 8-reg AVX2 `add_sub`, 2-stream 4x-unrolled
`output_squared_fine`, fixed Finny cache with diff/no-op fast paths, compact
8-byte `eval_cache` (512 KiB), single-probe `evaluate_lazy()`, direct
`corr_total()`, null-move TT prefetch, and packed `quiets_searched` (+7.0% bench
NPS over 8.7, +17.0% over 8.6). Bench **1009314** (8.7: 1027955). Vs 8.7 at
8+0.08, SPRT [0, 5]: **H1 at 880 games, +140 -88 =652, +20.6 +/- 10.7, LOS
99.99%, LLR 2.96**. Vs 8.7 at 40+0.4 (laptop, 16 cores), SPRT [0, 5]: **H1 at
1,090 games, +122 -81 =887, +13.1 +/- 8.3, LOS 99.90%, LLR 2.96**.

**Previous: ChessMcEngineFace 8.7** (Dec 16) = 8.6 plus Phase 1 bugfixes
and NPS speedups: `plies_from_null` repetition bound, `quiesce()` draw checks
and checkmate-safe 50-move draw, `insufficient_material()` at `negamax()` entry,
`best_score > -(TB_WIN - MAX_PLY)` guard on LMP/SEE/futility, PV re-search
`new_depth` fix and `PARTIAL_ITER` `result.score` fix; lazy `enemy_attacks`
and `pinned`, skipping quiet generation/scoring when `futile`, reusing
`tte->eval` in `quiesce()`, removing dead PSQ/minor/major updates on the NNUE
path, 64-byte aligned unrolled AVX2 `add_sub`/`output_squared_fine`, and Lemire
fast-range TT indexing (+33% TT entries, ~+7% bench NPS). Bench **1027955**
(8.6: 1016816). Vs 8.6 at 8+0.08, SPRT [0, 5]: **H1 at 1,884 games, +287 -223
=1374, +11.8 +/- 7.7, LOS 99.86%, LLR 2.96**. Vs 8.6 at 40+0.4 (laptop, 16
cores): **2,138 games, +250 -240 =1648, +1.6 +/- 6.7, LOS 68.4%, LLR -0.38**,
released by the owner as the clean, faster 8.7 base.

**Previous: ChessMcEngineFace 8.6** (Dec 15) = 8.5 plus a new net,
`nets/engine-8.6.nnue` (v22): bullet, 4 king buckets, warm start from 8.3
on 1.77B positions (8.3's data plus 620M from the cloud generators), 300
superbatches. Bench **1016816**. Vs 8.4.1 at 8+0.08: H1 at 2,520 games,
+8.6 +/- 6.3. Vs 8.5 at 40+0.4, SPRT [0, 5]: **3,042 games, +288 -252
=2502, +4.1 +/- 4.6, LOS 96.0%, LLR 1.46**, released by the owner's
LOS-95%-past-1,000-games rule. Gains look larger at short time controls.

**Previous: ChessMcEngineFace 8.5** (Dec 14) = 8.4.1 plus capture
futility (`CAP_FUT_DEPTH` 5, from `claude/swarm-pruning`) and low-ply
history (`LOW_PLY_HIST` 200, from `claude/swarm-ordering`), tested together
at the owner's request. Bench **1070445** (both 0 = 1030481 = 8.4.1).
Vs 8.4.1 at 40+0.4, SPRT [0, 5]: **1,118 games, +90 -66 =962, +7.5 +/- 6.8,
LOS 98.4%, LLR 2.06**, released by the owner's LOS-95%-past-1,000-games rule
(`~/matches/combo-841.log`). Each idea alone vs 8.4 was paused, not failed:
capture futility +4.1 at 840 games, low-ply history +5.5 at 882.

**Previous: ChessMcEngineFace 8.4.1** (Dec 13) = 8.4 plus fresher
table entries (`TT_FRESH_MARGIN` 3: a result replaces a stored entry for
the same position unless the stored one is more than 3 plies deeper).
Bench **1030481** (8.4: 1096068). Passed vs 8.3.1 as 8.3.2 (+7.2 +/- 5.5,
H1 at 2,182 games); 8.3.2 was withdrawn because 8.4 already existed, and
re-tested on top of 8.4 at 40+0.4, SPRT [0, 5]: **880 games, +81 -62
=737, +7.5 +/- 8.1, LOS 96.6%, LLR 1.49** (`~/matches/ttfresh-84.log`).
Released by the owner on that result plus the earlier H1 vs 8.3.1.

**Previous: ChessMcEngineFace 8.4** (Dec 13) = 8.3.1 plus threat
history (`THREAT_HIST` 1 in `src/search.cpp`: the main history in four
tables by whether the move's start and target squares are attacked).
**+3.2 +/- 3.8 over 8.3.1 at 40+0.4, 4,700 games, LOS 95.1%** (LLR 0.92,
released at LOS 95% by the owner's rule). Same network as 8.3. Bench
**1096068**. Baseline for SPRTs: build it, copy to `~/matches/engine2-8.4`.

Experiments of the Dec 12-13 session (all at 40+0.4, 4 games at a time,
SPRT [0, 5]; each a switch in `src/search.cpp`, bench with it on):

| Idea | Switch | Bench on | Result |
|---|---|---|---|
| Threat history | `THREAT_HIST` 1 | 1096068 | **Accepted: 8.4** (+3.2 +/- 3.8 vs 8.3.1, 4,700 games) |
| Null-move table guard | `NULL_TT_GUARD` 1 | 1304588 | **Rejected**: H0 vs 8.4 after 1,050 games, -7.0 +/- 7.8 (`FAILED_EXPERIMENTS.md`); also +3.9 +/- 5.1 vs 8.3.1 at 2,500 games (LLR 1.03) on `claude/swarm-pruning`, stopped for the new baselines |
| Capture futility | `CAP_FUT_DEPTH` 5 (`claude/swarm-pruning`) | 1062546 | Paused vs 8.4 at 840 games (+4.1 +/- 8.9, LLR 0.40); then **released in 8.5** with low-ply history |
| Aspiration fail-high reduction | `ASP_FH_REDUCE` 1 | 890946 (on 8.9) | **Accepted: 8.10** (on 8.9: +3.6 +/- 5.4 at 40+0.4, +5.8 +/- 5.9 at 8+0.08). On 8.4 it had paused at +1.4 +/- 5.4 after 2,004 games |
| All-node memory reductions (`claude/swarm-lmr`) | `TT_ALL_LMR` 1 | 771450 (on 8.10) | **Rejected**: H0 vs 8.10 at 1,298 games, -3.8 +/- 6.3 (`FAILED_EXPERIMENTS.md`) |
| Hanging late quiet reductions (`claude/swarm-lmr`) | `SEE_LMR` 1 | 883428 (on 8.11) | **Rejected**: H0 vs 8.11 at 906 games, -6.5 +/- 7.7 (`FAILED_EXPERIMENTS.md`) |
| Capped surprise reductions (`claude/swarm-lmr`) | `LMR_SURPRISE_DEPTH` 10 | 867311 (on 8.13) | **Accepted: 8.14** (vs 8.13: H1 at 40+0.4, +10.6 +/- 7.3, 884 games; +8.7 +/- 7.9 at 8+0.08, 1,358 games) |
| Fine-tuned net v24 (`claude/sweet-ptolemy-sp040f`) | `nets/engine-8.15.nnue` | 907235 (on 8.14) | **Accepted: 8.15** (vs 8.14: H1 at 40+0.4, +6.1 +/- 4.8, 2,402 games; level at 8+0.08 vs 8.13) |
| Seventh-rank pawn push extension (`claude/swarm-lmr`) | `PUSH7_EXT_DEPTH` 6 | 889486 (on 8.14) | **Rejected**: H0 vs 8.14 at 8+0.08 after 2,542 games, -2.7 +/- 5.8 (`FAILED_EXPERIMENTS.md`) |
| Combined: pruning SPSA values + optimism (+ v24 net) (`claude/swarm-lmr`) | SPSA values + `OPT_MAX` 40 | 922315 | **Rejected** (killed by owner): flat at 8+0.08, -0.4 vs 8.14 (2,640 games), +1.5 vs 8.15 (2,060 games) (`FAILED_EXPERIMENTS.md`) |
| Optimism (root-score bias in static eval) on 8.15 (`claude/swarm-lmr`) | `OPT_MAX` 40 | 825260 | **Rejected**: H0 vs 8.15 at 40+0.4 after 3,332 games, 0.0 +/- 4.0 (+3.8 vs 8.14 had looked promising) (`FAILED_EXPERIMENTS.md`) |
| IIR from a shallow table entry (`claude/swarm-lmr`) | `IIR_TT_GAP` 4 | 886286 (on 8.16) | **Rejected**: H0 vs 8.16 at 40+0.4 after 2,336 games, -0.9 +/- 4.7 (+8.3 in the 1,000-game 8s screen) (`FAILED_EXPERIMENTS.md`) |
| Singular reductions (`claude/swarm-lmr`) | `SINGULAR_LMR` 1 | 852303 (on 8.16) | **Rejected**: H0 vs 8.16 at 40+0.4 after 1,314 games, -3.4 +/- 6.2 (`FAILED_EXPERIMENTS.md`) |
| Singular reductions reversed (`claude/swarm-lmr`) | `SINGULAR_LMR` -1 | 989092 (on 8.17) | **Rejected**: H0 vs 8.17 at 40+0.4 after 2,910 games, -0.7 +/- 4.5 (`FAILED_EXPERIMENTS.md`) |
| Evasion reductions (`claude/swarm-lmr`) | `EVASION_LMR` 1 | 987435 (on 8.17) | **Stopped**: -6.0 +/- 10.9 vs 8.17 at 40+0.4 after 460 games, LLR -1.37 (`FAILED_EXPERIMENTS.md`) |
| Second-move reductions (`claude/swarm-lmr`) | `LMR_SECOND` 1 | 832066 (on 8.18) | **Rejected**: -6.4 +/- 7.8 vs 8.18 at 40+0.4 after 980 games, LLR -2.77 (`FAILED_EXPERIMENTS.md`) |
| Countermove reductions (`claude/swarm-lmr`) | `COUNTER_LMR` 1 | 964806 (on 8.19) | **Stopped**: +0.8 +/- 6.4 vs 8.19 at 40+0.4 after 1,300 games, LLR -0.79 (`FAILED_EXPERIMENTS.md`) |
| Losing-capture reductions (`claude/swarm-lmr`) | `CAPT_SEE_LMR` 1 | 951145 (on 8.20) | **Stopped**: +0.7 +/- 4.6 vs 8.20 at 40+0.4 after 2,878 games, LOS 62.1%, LLR -1.59 (`FAILED_EXPERIMENTS.md`) |
| Advanced-pawn reductions (`claude/swarm-lmr`) | `PUSH_LMR` 1 | 908632 (on 8.21) | **H0**: -4.5 +/- 6.7 vs 8.21 at 40+0.4 after 1,150 games, LLR -3.02 (`FAILED_EXPERIMENTS.md`) |
| Checking-capture reductions (`claude/swarm-lmr`) | `CHECK_CAPT_LMR` 1 | 801612 (on 8.22) | **H0**: -3.4 +/- 6.1 vs 8.22 at 40+0.4 after 1,434 games, LLR -3.00 (`FAILED_EXPERIMENTS.md`) |
| Wider history reductions (`claude/swarm-lmr`) | `LMR_HIST_WIDE` 1 | 771734 (on 8.22) | **H0**: -8.4 +/- 8.2 vs 8.22 at 40+0.4 after 914 games, LLR -3.08 (`FAILED_EXPERIMENTS.md`) |
| Blind cut-node reductions (`claude/swarm-lmr`) | `CUT_NOTT_LMR` 1 | 713683 (on 9.4) | **H0**: -4.7 +/- 6.8 vs 9.4 at 40+0.4 after 1,036 games, LLR -2.95 (vs 9.3: +1.9 +/- 8.8 at 720 games, stopped) (`FAILED_EXPERIMENTS.md`) |
| Even-trade pruning in quiescence (`claude/swarm-tm-corr`) | `QS_FUT_MARGIN` 120 | 890519 (on 8.15) | **Accepted: 8.16** (vs 8.15 at 40+0.4: +4.7 +/- 4.0, LOS 98.9%, 3,400 games, LLR 2.59; released by the owner before H1) |
| Clock by score change since last move | `TM_MOVE_DROP_PER_CP` 1 | 1096068 | **Killed by owner** vs 8.4 at 602 games: -2.3 +/- 9.7, LLR -0.95 (`FAILED_EXPERIMENTS.md`) |
| Quiescence table move | `QS_TT_MOVE` 1 | 1065430 | Not tested yet (binary built, `~/matches/qsttmove`) |
| Threat correction history (new idea) | `CORR_THREAT_RATE` 25 | 1184782 | Not tested yet (`~/matches/corrthreat`) |
| Trend-shifted aspiration window (`claude/swarm-tm-corr`) | `ASP_TREND_PCT` 50 | 876420 (on 8.13) | **Rejected**: H0 vs 8.13 at 40+0.4, 1,872 games, -2.0 +/- 5.4 (8+0.08 stopped at 2,240 games, -1.9 +/- 6.5); `FAILED_EXPERIMENTS.md` |
| Optimism (`claude/swarm-tm-corr`, own design) | `OPT_MAX` 30 | 871258 (on 8.14) | **Rejected**: H0 vs 8.14 at 40+0.4, 2,388 games, -1.5 +/- 5.0 (`FAILED_EXPERIMENTS.md`) |
| Deep-quiescence recaptures only (`claude/swarm-tm-corr`, own design) | `QS_RECAP_PLY` 5 | 842484 (on 8.16) | **Rejected**: H0 vs 8.16 at 40+0.4, 3,810 games, -0.1 +/- 4.1 (8+0.08 screen: +6.6 +/- 10.3 at 1,000 games); `FAILED_EXPERIMENTS.md` |
| Pawn-ending extension (`claude/swarm-tm-corr`, own design) | `PAWN_END_EXT` 1 | 904744 (on 8.16) | **Rejected**: H0 vs 8.16 at 40+0.4, 1,322 games, -3.4 +/- 6.2; `FAILED_EXPERIMENTS.md` |
| Stale-hash IIR (`claude/swarm-tm-corr`) | `IIR_STALE_GAP` 4 | 953070 (on 8.16) | **Stopped**: duplicates `IIR_TT_GAP` (H0 on `claude/swarm-lmr`) |
| Grandchild killer reset (`claude/swarm-tm-corr`, own design) | `KILLER_RESET` 1 | 897491 (on 8.17) | **Stopped** near H0 vs 8.17 at 40+0.4, 3,360 games, +1.1 +/- 4.1, LOS 70.6%, LLR -1.54; `FAILED_EXPERIMENTS.md` |
| King-placement correction history (`claude/swarm-tm-corr`, own design) | `CORR_KING_RATE` 10, `CORR_KING_LIMIT_CP` 24 | 822381 (on 8.18) | **Stopped** flat vs 8.18 at 40+0.4, 1,020 games, +0.3 +/- 8.0, LOS 53.3%, LLR -0.64; `FAILED_EXPERIMENTS.md` |
| Alpha-raise reductions (`claude/swarm-tm-corr`, own design) | `ALPHA_RAISE_LMR` 1 | 751027 (on 8.19) | **Stopped** flat vs 8.19 at 40+0.4, 1,300 games, +0.3 +/- 6.3, LOS 53.3%, LLR -1.10; `FAILED_EXPERIMENTS.md` |
| Late-capture limit in quiescence (`claude/swarm-tm-corr`, own design) | `QS_LATE_LIMIT` 3 | 908474 (on 8.20) | **Accepted as 8.21**: H1 vs 8.20 at 40+0.4: 2,052 games, +164 -125 =1763, +6.6 +/- 5.1, LOS 99.4%, LLR 3.01, Ptnml [0, 99, 790, 136, 1] |
| Countermove table, third killer slot (`claude/swarm-counter`, own code) | `COUNTER_MOVE` 1 | 873737 (on 8.16) | **Rejected**: 8+0.08 screen vs 8.16, 1,000 games, -7.6 +/- 10.0, LLR -1.93; v2 as an ordering bonus (`COUNTER_BONUS` 8000, bench 964119): -3.8 +/- 10.1 at 8+0.08, 1,000 games, then **accepted as 8.17** at 40+0.4 (+3.7 +/- 4.0, LOS 96.4%, 3,098 games) |
| History-aware quiet futility (`claude/swarm-counter`, owner's idea) | `FUT_HIST_DIV` 128 | 949353 (on 8.16) | **Rejected**: H0 vs 8.16 at 40+0.4, 1,632 games, -2.8 +/- 5.8 (`FAILED_EXPERIMENTS.md`) |
| Five search changes together (`claude/wizardly-bohr-rqa245`) | `PV_PRUNE` 1, `NULL_CUT_ONLY` 1, `ROOT_LMR` 4, `CORR_ERROR_CAP_CP` 150, `EVAL_HIST_OFFSET` 0 | 477960 (on 8.17) | **Rejected**: H0 vs 8.17 at 40+0.4, 2,972 games, -0.5 +/- 4.4 (`FAILED_EXPERIMENTS.md`; details below) |
| Correction error cap alone (`claude/wizardly-bohr-rqa245`) | `CORR_ERROR_CAP_CP` 150 | 871280 (on 8.18) | **Accepted: 8.19** (vs 8.18 at 40+0.4: +4.2 +/- 5.3, LOS 94.2%, 2,800 games, cloud and laptop together, LLR 1.20; released by the owner at 1,186 games, LOS 98.5%) |

To test one of the untested three: build with its switch on, copy the
binary to `~/matches/<name>`, reset the switch, then
`SPRT=1 ELO0=0 ELO1=5 scripts/match.sh ~/matches/<name> ~/matches/engine2-8.4 40000 40+0.4 4`.
If a test is cut off, resume it from its run folder
(`matches/run-<stamp>/`) with `fastchess -config file=config.json`.
Owner's rules (Dec 13): 4 games at a time; release once LOS reaches 95%
(applied only past 1,000 games).

**Five search changes, tested on 8.17: rejected together** (Dec 27-28,
`claude/wizardly-bohr-rqa245`, from the engine review). SPRT [0, 5] vs
8.17 at 40+0.4: **H0 after 2,972 games**, +207 -211 =2554, -0.5 +/- 4.4,
LOS 41.7%, LLR -3.00. All five were switched off; the tested code is commit
`8c31fa2`. Only the cap was then
tested alone at 40+0.4, and is on since 8.19. Each has its own
switch in `src/search.cpp`; with all five at their 8.17 values the search
is exactly 8.17's (bench 964119, and 8658793 at depth 16).

| Switch | Tested | 8.17 | Bench with only this one | What it does |
|---|---|---|---|---|
| `PV_PRUNE` | 1 | 0 | 843853 | The pruning rules near the leaves also apply on the main line, except at the root |
| `NULL_CUT_ONLY` | 1 | 0 | 914776 | Null move only at cut nodes |
| `ROOT_LMR` | 4 | 0 | 793018 | Late move reductions at the root from the 4th move |
| `CORR_ERROR_CAP_CP` | 150 | 0 | 872327 | One result teaches the correction histories an error of at most 150 cp |
| `EVAL_HIST_OFFSET` | 0 | 600 | 579027 | No constant bonus in the eval-change history |

- **Together, short games at equal nodes:** vs 8.17 +36.6 +/- 16.3 at
  20,000 nodes a move (800 games); vs 8.16 +45.0 +/- 15.3 at 20,000 (800
  games) and +20.9 +/- 18.2 at 60,000 (500 games). The gain shrinks as
  the searches get longer, and at 40+0.4 there was none. These games also don't
  show the speed cost: 1.9% fewer nodes per second (+/- 1.3).
- **Parts, vs 8.16 at 20,000 nodes:** the cap +16.1 +/- 16.1 (800 games);
  `PV_PRUNE` + `NULL_CUT_ONLY` +21 +/- 17 (800 games). `ROOT_LMR` and
  `EVAL_HIST_OFFSET` 0 only looked good in a screen of 18 ideas (about +6
  +/- 10 each), so they are the least certain.
- **Checks:** ctest 7/7. Won positions played out to mate without
  adjudication: 147 of 150 won, 8.17 148. Mates are found slightly more
  often and are slightly longer (4.6 moves against 4.4).
- **To test some of them alone:** set its switch to the tested value
  in `src/search.cpp`, or build both sides with `-DENGINE_TUNE=ON` and pass
  the switches in `OPTS_A` / `OPTS_B` (`scripts/match.sh`).

**Before 8.4: ChessMcEngineFace 8.3.1** (Dec 10) = 8.3 plus
quiescence stand-pat softening (`QS_STANDPAT_SOFT` 1 in
`src/search.cpp`: a stand pat at or above beta returns (eval + beta) /
2). **+7.0 +/- 5.4 over 8.3 at 40+0.4, H1 after 1,982 games** (LOS
99.4%); with an earlier cut-short run, about +4 over 4,900 games. Same
network as 8.3. At 8+0.08 it was also ahead: +10.9 +/- 12.0 over 800
games (+112 -87 =601, LOS 96.2%, LLR 1.09), stopped by the owner as
enough evidence (`~/matches/831-vs-83-8s.log`). Bench **1003661**. Baseline for SPRTs: build it, copy to
`~/matches/engine2-8.3.1`.

**Search ideas tried Dec 11-13 (branch `claude/cool-bardeen-9xe4gd`).**
None passed, and each was reverted, so the branch's engine equals 8.16
(except the idea under test).
They were tested at 8+0.08 first, with SPRT [0, 10]. An idea that scored
-3 Elo or better there went on to 40+0.4 with SPRT [0, 5]. The first
seven were tested against 8.3 and the last against 8.3.1. Logs are
`~/<name>-8s.log` / `~/<name>-40s*.log`.
- **HIST_BONUS_MARGIN** (`463052a`): a cutoff that beats beta by 80cp
  gets the history bonus of one ply deeper. At 8s: 928 games, -2.6, +104
  -111 =713, H0 (LLR -3.07). At 40s (two logs, a container restart in
  between): 5,532 games, +0.5 +/- 3.6, +421 -413 =4698, H0 (LLR -3.04).
- **PRIOR_BONUS** (`47c0e25`): when a node fails low, the opponent's
  quiet move that led here gets the history and cont-history bonus. At
  8s: 2,420 games, +1.9, +311 -298 =1811, H0 (LLR -3.04). At 40s (two
  logs): 3,402 games, -1.0, +281 -291 =2830, H0 (LLR -2.95).
- **PRIOR_PCT** (`398e870`): the same at 50%, and only when that move
  was ordered after the parent's first 3. At 8s: 2,478 games, +2.1, +294
  -279 =1905, H0 (LLR -2.98). At 40s: the owner killed it at 540 games,
  -5.8, +38 -47 =455, LLR -1.25.
- **IIR_STALE** (`c6dc666`): internal iterative reduction also when the
  hash entry is 5+ plies shallower than the node. At 8s: 380 games,
  -11.9, H0.
- **THREAT_ORDER** (`27e52c1`): quiet moves of the piece that the null
  move's refutation attacks get +8000 ordering score. At 8s: 798 games,
  -5.2, H0.
- **MATE_THREAT** (`e9fdbf0`): when the null move gets us mated, skip
  futility and LMP and reduce one ply less. At 8s: 644 games, -9.2, H0.
- **FUT_HIST_KEEP** (`02b1961`): futility pruning spares quiet moves
  with history >= 12000. At 8s: 676 games, -5.1, H0.
- **ADAPT_ASP** (`df12bda`, vs 8.3.1): the first aspiration window
  widens by 25% of the score change at the last depth (capped at 200cp).
  Bench 1071462. At 8s: 1,186 games, -1.2 +/- 9.0, +135 -139 =912, H0
  (LLR -2.97). At 40s: the owner killed it at 1,060 games, -1.3 +/- 7.9,
  +84 -88 =888, LLR -1.17.
- **SE_DEPTH_GAP** (`bd032ca`): the singular margin shrinks to 75%
  (`SE_DEEP_PCT`) when the hash entry is deeper than the node. On 8.13
  (bench 897332): at 8s, stopped at 1,478 games, +3.3 +/- 7.5, +172 -158
  =1148, LLR -1.16. At 40s (two logs), stopped at 1,922 games, +3.1 +/-
  5.5, +131 -114 =1677, LLR 0.36, so that it could be retested on 8.14.
  On 8.14 (bench 898347), at 40s: 1,422 games, -3.2 +/- 6.0, +94 -107
  =1221, H0 (LLR -2.95).
- **OPTIMISM** (`ff0c84b` revert): stopped at once, because it is being
  tested elsewhere.
- **PIECE_LMR** (`43824d6`, vs 8.14): a ply less quiet-move reduction
  with 10 or fewer pieces left. At 8s: 256 games, -17.7, +21 -34 =201,
  H0 (LLR -3.02).
- **DRAW_DRIFT** (`35e9be8`, vs 8.14): a ply more quiet reduction off the
  main line when the halfmove clock is 30+ and |eval| <= 25cp. At 8s:
  406 games, -9.4, +41 -52 =313, H0 (LLR -2.98).
- **PV2_TM** (`6c2212d`, vs 8.14): a changed expected reply under the
  same best move adds 40 to the time manager's churn count. At 8s: 398
  games, -10.5, +36 -48 =314, H0 (LLR -2.97).
- **LATE_CUT_BONUS** (`98c9ff4`, vs 8.14): a quiet move that cuts off
  gets 10% (`LATE_CUT_PCT`) more history bonus for each quiet tried
  before it, up to 8. Bench 953911. At 8s: 1,776 games, +1.0 +/- 7.1,
  +206 -201 =1369, H0 (LLR -3.01). At 40s vs 8.14: stopped at 1,720
  games, +3.4 +/- 5.3, +126 -109 =1485, LLR +0.63, to retest on 8.15.
  Vs 8.15 at 40s (bench 953063): stopped at 3,422 games, +1.8 +/- 4.2,
  +270 -252 =2900, LLR -0.72, to retest on 8.16. Vs 8.16 at 40s (bench
  888087): 748 games, -8.4 +/- 8.3, +48 -66 =634, H0 (LLR -2.95).
- **VOLATILE_RFP** (vs 8.16): the reverse-futility margin grows by 25%
  (`VOL_RFP_PCT`) of |static eval - static eval two plies ago|, capped
  at 200cp (`VOL_RFP_CAP`). Bench 880233. At 8s: 758 games, -4.6 +/-
  11.0, +70 -80 =608, H0 (LLR -3.00).
- **RETREAT_LMR** (vs 8.16): a ply more reduction for a quiet move that
  takes a knight, bishop, rook or queen back toward its own side, off the
  main line, when the piece isn't the null-move threat's target and the
  move is no check or killer. Bench 787400. At 8s: 948 games, -1.8 +/-
  9.4, +95 -100 =753, H0 (LLR -2.95). At 40s (two logs, a container
  restart in between): 1,962 games, -1.6 +/- 5.8, +136 -145 =1681, LLR
  -2.32 combined; the second log alone hit H0, so it was stopped there.
- **UNDO_LMR** (vs 8.16): a ply more reduction for a quiet move that
  takes back our own move from two plies ago (same piece straight back),
  off the main line, unless the piece is the null-move threat's target
  or the move checks. Bench 910104. At 8s: 806 games, -4.3 +/- 10.9,
  +92 -102 =612, H0 (LLR -2.95).
- **TT_SHALLOW_CUT** (first vs 8.16, now vs 8.17): off the main line, a
  hash entry one ply shallower than the node also cuts when its bound
  clears beta (or alpha) by 150cp (`TT_SHALLOW_MARGIN`). Bench 790928 on
  8.16, 909382 on 8.17. At 8s vs 8.16: stopped at 2,660 games, +4.0 +/-
  5.7, +301 -270 =2089, LLR -1.10 (clearly flat or better, so it went
  straight to 40s). At 40s vs 8.16: stopped when 8.17 landed, 3,056 games
  over two logs (container restart), +1.1 +/- 4.7, +229 -219 =2608, LLR
  -1.18. At 40s vs 8.17: 1,090 games, -6.4 +/- 7.6,
  +74 -94 =922, H0 (LLR -2.96). Reverted.
- **HOPELESS_LMR** (vs 8.17): off the main line, once four moves have
  been searched and the best is still 200cp or more below alpha
  (`HOPELESS_MARGIN`), later quiet moves get a ply more reduction. Bench
  819043. At 8s: 806 games, -3.0 +/- 10.0, +74 -81 =651, H0 (LLR
  -3.01), just under the -3 cutoff for 40s. Reverted.
- **COUNTER_LMR** (vs 8.17): the countermove (8.17's ordering bonus move)
  gets a ply less reduction, as the killers do. Bench 898222. At 8s:
  stopped at 1,318 games, +3.2 +/- 8.3, +150 -138 =1030, LLR -1.03
  (positive, so on to 40s). At 40s: 908 games, -7.3 +/- 7.9, +55 -74
  =779, H0 (LLR -3.00). Reverted.
- **BLUNDER_RFP** (vs 8.17): when the opponent's last move was a quiet
  move with main history below -4000 (`BLUNDER_RFP_HIST`: moves like it
  usually fail), reverse futility gets 40cp easier (`BLUNDER_RFP`). Bench
  839719. At 8s: stopped at 1,360 games, +2.8 +/- 7.5, +137 -126 =1097,
  LLR -1.45 (positive, so on to 40s). At 40s: 516 games, -16.2 +/-
  10.9, +27 -51 =438, H0 (LLR -2.95). Reverted.
- **CHILD_CUTS** (vs 8.17): count the beta cutoffs in this node's
  children's move loops; once more than 3 have cut off, later quiet
  moves off the main line get a ply more reduction (the idea behind
  Stockfish's cutoffCnt, own code). Bench 934199. At 8s: 434 games,
  -7.2 +/- 12.4, +33 -42 =359, H0 (LLR -3.06). Reverted.
- **PAWN7_EXT** (first vs 8.17, now vs 8.18): a pawn push to its
  seventh rank that SEE says is safe gets a ply more, within twice the
  root depth. Bench 1000863 on 8.17, 921976 on 8.18. At 8s vs 8.17:
  stopped at 120 games (+11.6, LLR 0.31) to move to 8.18 (`41ba687`, main). At 8s vs 8.18: 1,294 games, -0.3 +/-
  8.0, +150 -151 =993, H0 (LLR -3.09; flat, so on to 40s). At 40s vs
  8.18: stopped at 620 games when 8.19 landed, +1.7 +/- 9.3, +44 -41
  =535, LLR -0.18. Bench 885172 on 8.19. At 40s vs 8.19: 420 games, -13.2
  +/- 9.9, +17 -33 =370, H0 (LLR -2.95). Reverted.
- **QS_RECAPT_DEPTH** (vs 8.19): out of check, from 5 plies into
  quiescence on, only recaptures on the last move's square are searched.
  Bench 930103. At 8s: 242 games, +27.3 +/- 17.0, +36 -17 =189, H1
  (LLR 2.95). At 40s: 410 games, -20.4 +/- 11.5, +16 -40 =354, H0 (LLR
  -2.95): faster but blinder, which only pays at the short time control.
  Reverted.
- **ATTACK_ORDER** (vs 8.19): in quiet move ordering, a pawn, knight,
  bishop or rook move that lands attacking an enemy piece worth more than
  itself, on a square SEE calls safe, gains 4000. Bench 934595. At 8s:
  590 games, -9.4 +/- 13.3, +63 -79 =448, H0 (LLR -3.06). Reverted.
- **HIT_ESCAPE** (vs 8.19): in quiet move ordering, moves of our pieces
  that the opponent's last-moved piece now attacks, and that are worth
  more than it, gain 3000 (a narrower ESCAPE_ORDER: only the threat just
  made). Bench 885431. At 8s: stopped at 1,340 games, +1.0 +/- 8.0,
  +158 -154 =1028, LLR -2.36 (flat, so on to 40s). At 40s: paused by
  the owner at 80 games, -13.0 +/- 25.3, +3 -6 =71, LLR -0.45
  (`~/hitescape-40s.log`). Abandoned by the owner; reverted.
- **Half-tuned SPSA values on 8.20** (owner's tune at pair 4,380/7,000,
  rounded): RFP_MARGIN 81, FUT_BASE 10, FUT_MARGIN 84, LMP_SCALE 60,
  IMPROVING_RFP 58, SEE_QUIET_MARGIN 8, SEE_CAPTURE_MARGIN 69, LMR_BASE
  63, LMR_HISTORY 5332, HIST_PRUNE_MARGIN 7398, SINGULAR_MARGIN 13,
  PROBCUT_MARGIN 163 (LMR_DIV 280 and NULL_EVAL_DIV 65 round to the
  current values). Bench 926697 (8.20: 871502). SPRT [0, 5] vs 8.20 at
  40+0.4: stopped by the owner at 2,320 games, +2.7 ± 5.0, LLR 0.15
  (diff in `~/spsa-820.diff`). Worth retrying with the finished tune.

None of these have been entered in `FAILED_EXPERIMENTS.md` yet, because
the owner logs failures there only on request.

Untested ideas, in queue order: none yet.

**Before 8.3.1: ChessMcEngineFace 8.3** (Dec 6) = 8.2's code with run
v17-1536-warm's final net (epoch 10, `nets/engine-8.3.nnue`, x1.021 to
7.3's scale). **+15.0 +/- 9.0 over 8.2 at 8+0.08, H1 after 1,186 games** (LOS 99.94%;
released by the owner at 1,080 games while the SPRT ran). Bench **990463**.
Baseline for SPRTs then: `~/matches/engine2-8.3`.

**Before 8.3: ChessMcEngineFace 8.2** (Dec 5) = 8.1's code with a
1,536-unit network (`nets/engine-8.2.nnue`, `NNUE_HIDDEN` 1536 by
default): run v17-1536-warm's epoch 7, warm-started from v16-1536 on the
old 660M plus about 500M fresh positions from 8.0, on 7.3's scale. **+15.2
+/- 11.6 over 8.1 at 8+0.08, H1 after 960 games** (cloud, SPRT 0 / 10).
Bench **1083398**. Not yet measured at 40+0.4. Next: the run's epoch 10
(owner: release as 8.2.1 if it is a slight improvement). Baseline for
SPRTs: build it, copy to `~/matches/engine2-8.2`. A 1,536-unit build only
loads 1,536-unit nets: older nets need `-DENGINE_NNUE_HIDDEN=1024`.

**Before 8.2: ChessMcEngineFace 8.1** (Dec 4) = 8.0 plus eval-change
history (`EVAL_HIST_MUL` 100 in `src/search.cpp`): the static-evaluation
change a quiet move causes trains its main history entry. **+3.9 +/- 4.7
over 8.0 at 40+0.4** at release (3,300 games, LOS 95.0%, LLR 1.24);
final, continued for confidence: **+4.3 +/- 4.5 over 3,618 games**, +358
-313 =2947, LOS 97.1%, LLR 1.75 (see CHANGELOG 8.1). Bench **1207041**.
Baseline for SPRTs: build it (net `nets/engine-7.3.nnue`), copy to
`~/matches/engine2-8.1`.

**Before 8.1: ChessMcEngineFace 8.0** (Nov 28) = 7.6 renamed, same code,
network and bench (**1213141**): the owner's mark for 8.0 was 3600 on CCRL
Blitz, and 7.6 scored **-16.6 +/- 9.3 against Bread 4.0.0** (taken as
3620) over 1,300 games at 40+0.4, about **3603** (`~/matches/76-bread4-ltc.log`;
7.2 to 7.5 were all -27 to -35 against Bread, see CHANGELOG 8.0). Bread
gains on us with time (7.5 was -14 at 8+0.08 against -34 at 40+0.4), and
its edge is the network (768x8 -> 1536 pairwise -> 16 -> 1, about 3x our
parameters), not the search: next steps against it are v16 (1536-2048
units, 8 king zones, more data), then pairwise and a small second layer.
Baseline for SPRTs: build it (net `nets/engine-7.3.nnue`).

**Before 8.0: ChessMcEngineFace 7.6** (Nov 27) = 7.5 plus late quiet
checks reduced (`CHECK_LMR` 1 in `src/search.cpp`: late quiet moves that
give check get late move reductions, a ply less than other quiets; before,
never reduced): **+8 over 7.5 at 40+0.4** (+8.6 +/- 6.8 at release, 1,500
games, LLR 2.49 of 2.94, `~/sprt-75-checklmr-ltc.log`). Not tested at
8+0.08. Bench **1213141**. Baseline for SPRTs: build it (net
`nets/engine-7.3.nnue`).

**Before 7.6: ChessMcEngineFace 7.5** (Nov 24) = 7.4 plus the
cut-node negative extension (`CUT_NEG_EXT` 1 in `src/search.cpp`: when
the singular test fails at a cut node and the table's score is below
beta, the hash move is searched a ply shallower): **+7.0 +/- 5.4 over 7.4
at 40+0.4**, 2,390 games, LLR 2.96 (0 / 5), passed (released at 1,962
games, +6.6; `~/matches/cutneg-74.log`). Not tested at 8+0.08. Bench
**1381697**. Baseline for SPRTs: build it (net `nets/engine-7.3.nnue`).

**Before 7.5: ChessMcEngineFace 7.4** (Nov 24) = 7.3 plus a ply more
late move reduction for quiet moves when the hash move is a capture or
promotion (`TT_NOISY_LMR` 1 in `src/search.cpp`): **+9.2 +/- 5.9 over 7.3
at 40+0.4**, 1,922 games, LLR 3.75 (0 / 5) combined over three runs split
by container restarts (`~/sprt-73-ttnoisy-ltc*.log`). Bench **1425857**.
Baseline for SPRTs: build it, copy to `~/engines/engine2-7.4`. An 8+0.08
check against 7.3 was started after release (`~/sprt-73-ttnoisy-stc-2.log`).

**Before 7.4: ChessMcEngineFace 7.3** (Nov 23) = 7.2's code with the
owner's run v15 network (v15b recipe plus `--loss-power 2.5`: 4 king
buckets, factorised, `--bucket-decay 1`, `--lr-end 0.01`, `--ema 0.25`,
fine output; command in `CHANGELOG.md`), net-20 re-exported on 7.2's scale
(`--scale 1.061`) as `nets/engine-7.3.nnue`: **+17.2 +/- 9.8 over 7.2 at
40+0.4, H1 (0 / 5) after 1,112 games**, LOS 99.97%, on the owner's laptop
(mostly 12 games at a time), and **+39.4 +/- 20.6 at 8+0.08, H1 (0 / 10)
after 354 games** (10 at a time). Bench **1290299**. Baseline for SPRTs: build
it, copy to `~/matches/engine2-7.3`. The match files (every epoch's net,
checkpoints for epochs 5-20, logs) are in `~/matches/v15` on the laptop.
Next: the owner plans to retune the search margins (the v15 nets come out
5-10% colder than 7.2's; 7.3 is scaled to 7.2 until then), then v16.

**Before 7.3: ChessMcEngineFace 7.2** again (Nov 23): 7.2.1 was
withdrawn by the owner, who was waiting for a better king-bucket net (v15,
now 7.3). Main had 7.2's net and name with the king-bucket code (bench
1224793). Baseline for SPRTs then: `~/engines/engine2-7.2`.

**Withdrawn: ChessMcEngineFace 7.2.1** (Nov 22) = 7.2's code plus king
input buckets (branch `claude/king-buckets` merged) with the owner's v14b
net, epoch 10 (`nets/engine-7.2.1.nnue`: version 3, hidden 1024, screlu 1,
buckets 8, king buckets 4, mirror 1; warm-started from v13 with
`--init-from`). vs 7.2: 8+0.08 **H0**, -13 +/- 15 at 646 games
(`~/sprt-72-kb14b10-stc.log`); 40+0.4 **+3 +/- 8** at 1,760 games, LOS
77.2%, LLR 0.15 (bounds 0 / 5, `~/sprt-72-kb14b10-ltc.log`), released by
the owner, then stopped. Bench **1248929**, 1.37M nodes/s. Engine matches an
independent numpy evaluator within 1 cp (mean 0.5) on 2,000 positions;
`nnue_test` passes. Earlier king-bucket nets trained from scratch (v14,
epochs 6/16/20) all lost to 7.2 (-64, -36, -18 at 8+0.08; -12 at 40+0.4
for epoch 20): under-trained. Baseline for SPRTs: build it, copy to
`~/engines/engine2-7.2.1`. Next: v14b's later epochs (20), then the
roadmap (v15 schedule).

**Before 7.2.1: ChessMcEngineFace 7.2** (Nov 19) = 7.1.1 with
the owner's v13 network (SCReLU + 8 output buckets; `nets/engine-7.2.nnue`):
+27 +/- 17 over 7.1.1 at 8+0.08 (H1), +8 +/- 8 at 40+0.4 (1,500 games,
LOS 96.6%, stopped by the owner and released on both). Bench **1224793**.
Baseline for SPRTs: build it, copy to `~/matches/engine2-7.2`. Next: the
network roadmap above (v14 king buckets), then the SPSA at 20+0.2 on the
owner's laptop.

**The buckets network (Nov 19):** the owner's run v13 (`--hidden 1024 --wdl 0.4
--epochs 20 --screlu --output-buckets 8`, same data as 7.1's), net-20 as
`nets/candidate-v13-buckets.nnue`, now `nets/engine-7.2.nnue` (version 2, screlu 1, buckets 8;
branch `claude/candidate-v13-buckets`). Bench **1224793**. vs 7.1.1 at
8+0.08, bounds 0 / 10 (`~/matches/v13-stc.log`): **H1 after 412 games**,
+76 -44 =292 (53.9%), **+27 +/- 17**, pentanomial [1, 29, 119, 51, 6],
LOS 99.9%, LLR 2.96, no time losses. Then 40+0.4, bounds 0 / 5
(`~/matches/v13-ltc.log`): stopped by the owner at 1,500 games, +201 -168
=1131, **+8 +/- 8**, pentanomial [5, 120, 475, 137, 13], LOS 96.6%, LLR
1.47; released as **7.2**.

**Before 7.2: ChessMcEngineFace 7.1.1** (Nov 19) = 7.1 with
dead experiment code removed, same moves (bench **1382932**, as 7.1).
Baseline for SPRTs: build it, copy to `~/matches/engine2-7.1.1` (7.1
plays identically). The cleanup: removes the code of switched-off failed experiments (all in
`FAILED_EXPERIMENTS.md` with their commits): singular memo
(`SING_MEMO_*`, its 64K table was still read and written on every
singular test), recapture extension, history extension, corrected-eval
reductions (`CORR_LMR_CP`), near/far-miss reductions, network correction
history (`CORR_NET_RATE`, and `nnue::signature`), TT eval refinement
(`TT_EVAL_REFINE`), volatility history (`VOL_*`, its table was still
updated at every node). `LMR_SURPRISES` was never on `main`. Bench
unchanged, **1382932**; 0.31% fewer instructions for the bench. vs 7.1 at
8+0.08 (`~/matches/clean-stc.log`): stopped by the owner at 700 games,
+1 +/- 11; released as **7.1.1** without the 40+0.4 test (same moves). To
try one of those experiments again, take its code from the commit named
in `FAILED_EXPERIMENTS.md`.

**Hindsight + LMR surprises capped at 8, together** (branch
`claude/candidate-hind-dcap`): flat at 8+0.08 (+2 +/- 4, 6,280 games);
at 40+0.4 stopped at 200 games, +14 -23 =163, **-16 +/- 17**, LOS 3.9%.
Not taken. The owner found hindsight alone flat too.

**Before 7.1: ChessMcEngineFace 7.0** (Nov 17; first
released as 6.10 the same day and renamed by the owner after the outside
matches below put it at about 3550 on CCRL Blitz) = 6.9's code with the
owner's new network (`nets/engine-7.0.nnue`, a run's net-20, 1,024 units,
same format as 6.0's). Bench **1277145**. Baseline for SPRTs: build it,
copy to `~/matches/engine2-7.0` (the match logs below call it
`engine2-6.10` or `engine2-6.9-net20`: the same engine). Note `nnue::signature` (only for the rejected
`CORR_NET_RATE`) still uses units picked for the 6.0 network.
Its tests, from when it was the candidate:
Both SPRTs vs 6.9 passed (4 at a time):
- **8+0.08, bounds 0 / 10: H1 after 476 games**, +97 -59 =320 (54.0%),
  **+28 +/- 17**, pentanomial [3, 36, 125, 68, 6], LLR 3.02.
- **40+0.4, bounds 0 / 5: H1 after 984 games**, +142 -89 =753 (52.7%),
  **+19 +/- 10**, pentanomial [5, 61, 306, 116, 4], LLR 2.96 (it read +36
  at 420 games and drifted down). Resumed once after a container restart
  (fastchess `-config file=config.json`).
Not tested at 120+1.
**Vs Berserk 8** (Nov 17; tag `8`, `make avx2-pext`; SPRT -10 / +10,
Hash 64, 1 thread, 4 at a time): **8+0.08, stopped by the owner at 1,160
games**, +227 -231 =702 (49.8%), **-1 +/- 12**, pentanomial [20, 131,
279, 133, 17], LLR -0.65, no time losses (`~/matches/net20-berserk8.log`):
level with Berserk at 8+0.08 (6.6 was -18 +/- 20 at 10+0.1). Then the
same at 40+0.4 (`~/matches/net20-berserk8-ltc.log`): **H1 after 108
games**, +23 -10 =75 (56.0%), **+42 +/- 31**, pentanomial [0, 6, 30, 17,
1], LLR 2.98, no time losses: ahead of Berserk at 40+0.4 (few games, one
opponent). **6.10 vs Renegade 1.1.0 at 40+0.4**, same conditions
(`~/matches/610-renegade-ltc.log`): **H0 after 346 games**, +53 -70 =223
(47.5%), **-17 +/- 20**, pentanomial [4, 45, 93, 26, 5], LLR -3.03, no
time losses. **Both ~3550 engines at 40+0.4 together: 454 games, +76
-80 =298 (49.6%), about -3**: level with them, about 3550, not clearly
above. Owner left 7.0 open pending a third engine: **6.10 vs Thrawn 3.2**
(CCRL Blitz 3591 +/- 15, 1 CPU; tag `v3.2`, its net thrawn-nn-2 from
github.com/feftywacky/thrawn-nnue releases into `nn/`, `make ARCH=native`
in `~/tools/thrawn`), 40+0.4, same conditions
(`~/matches/610-thrawn-ltc.log`): **H0 after 230 games**, +27 -44 =159
(46.3%), **-26 +/- 24**, pentanomial [3, 31, 64, 14, 3], LLR -3.02, no
time losses: about 3565 by this pairing. **All three at 40+0.4: about
3550-3565**; the owner called that 7.0 (Nov 17). Same vs Thrawn at
8+0.08 (`~/matches/610-thrawn-stc.log`): **H1 after 104 games**, +33 -9
=62 (61.5%), **+82 +/- 43**, pentanomial [0, 6, 23, 16, 7], no time
losses: Thrawn scales much better than us from 8+0.08 to 40+0.4 (about
100 Elo of swing), as Berserk did the other way. Short-TC results against
outside engines say little about CCRL Blitz (2+1). **7.2 vs Renegade 1.1.0 at 8+0.08** (Nov 20, SPRT -10/+10, Hash 64,
1 thread, 4 at a time): **H1 after 850 games**, +176 -157 =517 (51.1%),
**+8 +/- 14**, pentanomial [14, 88, 203, 105, 15], but **13 of the 176
wins were Renegade losing on time** (100 ms overruns at its default Move
Overhead 50); scored as draws, about **+2.5** and LLR about 1.0 (no
verdict): level with Renegade at 8+0.08, about 60 above 7.0's -58 below.
Next time give Renegade `option.Move Overhead=100`. 7.2 vs Thrawn 3.2 at
8+0.08 was stopped by the owner at 100 games: +29 -19 =52, +35 +/- 47.
**7.0 vs Renegade 1.1.0 at
8+0.08** (`~/matches/70-renegade-stc.log`): **H0 after 126 games**, +18
-39 =69 (41.7%), **-58 +/- 40**, pentanomial [7, 19, 25, 12, 0], no time
losses (Nov 15's -54 +/- 39 at the same time control agrees). From the
PGNs: we spend about 0.31 s a move on moves 9-20 against Renegade's
0.26, then less from move 20 (0.15 vs 0.16; same shape at 40+0.4), and
Renegade reaches 1.5-3 plies more (17.9 vs 21.2 in endgames). Next idea:
flatter time use (less in the opening, more from move 20), then more
endgame reduction. Note: the current CCRL page shows only
the best version per engine (Berserk 20250606 3759, Renegade 1.3.0
3693), so the 3553 / 3550 figures are from older list pages.

**Time by material** (Nov 17, on 7.0; `TM_MOVES_FULL` / `TM_MOVES_FEW` /
`TM_FEW_MEN`, off = 25 / 25 / 12): the moves planned for (`TM_MOVES`)
slide with the men on the board, from `TM_MOVES_FULL` at 32 to
`TM_MOVES_FEW` at `TM_FEW_MEN` or fewer, so less time in the opening and
more from the middlegame on (from the Renegade PGNs: 7.0 spent 0.31 s a
move on moves 9-20 at 8+0.08 against Renegade's 0.26, less from move 20).
**At 32 / 20 / 12 vs 7.0, 8+0.08, bounds 0 / 5** (both sides the tuning
build, `~/matches/tm-men-stc.log`): **H1 after 2,012 games**, +272 -214
=1526 (51.4%), **+10 +/- 7**, pentanomial [7, 149, 644, 191, 15], LLR
2.97, no time losses. **At 40+0.4: stopped by the owner at 402 games**,
+25 -39 =338 (48.3%), **-12 +/- 13**, pentanomial [1, 33, 146, 21, 0],
LLR -1.70 (`~/matches/tm-men-ltc.log`): helps at 8+0.08, likely hurts at
40+0.4. **Milder 28 / 22 at 8+0.08: stopped at 3,082 games, +405 -405
=2272, 0 +/- 6**, pentanomial [15, 264, 987, 256, 19], LLR -1.49
(`~/matches/tm-men28-stc.log`): flat. Untried: the 32 / 20 shift scaled
by the clock (full at short clocks, none at long ones). All stay off.

**SCReLU network (Nov 18):** the owner's run v12 (`--hidden 1024 --wdl
0.4 --epochs 20 --screlu`, same data as 7.0's net), net-20 as
`nets/candidate-v12-screlu.nnue`, now `nets/engine-7.1.nnue` (network file version 2, screlu 1,
buckets 1). Needs the loader from commit `9294859` (train.py
`--screlu` / `--output-buckets` and the engine reading version 2; from
`claude/affectionate-sagan-wacmlh`), now on this branch: 7.0's own net
still benches 1277145 with it. Candidate bench **1382932**. vs 7.0 at
8+0.08, bounds 0 / 10 (`~/matches/scr-stc.log`; resumed after two
container restarts): **H1 after 1,324 games**, +227 -175 =922 (52.0%),
**+14 +/- 10**, pentanomial [15, 114, 361, 148, 24], LLR 3.02, no time
losses. Then 40+0.4, bounds 0 / 5
(`~/matches/scr-ltc.log`): stopped by the owner at 2,298 games, +281 -243
=1774, **+6 +/- 6**, LOS 96.5%, LLR 1.60; released as **7.1**. Next run planned by the owner: the same with
`--output-buckets 8`.

**Before 7.0: ChessMcEngineFace 6.9** (Nov 16; on `main`) = 6.8 with the re-search depth set by the reduced search's
result (`RESEARCH_DEEPER_CP` 40, `RESEARCH_SHALLOWER_CP` 8): **+12 +/- 9
over 6.8 at 40+0.4** (1,018 games, LOS 99.4%) and +9 +/- 10 at 8+0.08
(978 games, LOS 94.7%), both stopped by the owner before the SPRT
finished (`CHANGELOG.md`). Bench **1471053**. Baseline for SPRTs: build
it, copy to `~/matches/engine2-6.9`.

**Before 6.9: ChessMcEngineFace 6.8** (Nov 16) = 6.7 with twelve
more search values retuned by SPSA on 6.7 (history bonus and gravity,
capture LMR, correction limits, null-move eval divisor, improving RFP;
average of the last 1,000 of 6,000 pairs, log in
`release-matches/spsa-67/` on `claude/affectionate-sagan-wacmlh`):
**+10 +/- 8 over 6.7** at 8+0.08 (H1 after 1,734 games). Bench
**1440683**. Not measured at a long time control vs 6.7. The same tune
stopped at about pair 3,000 ("half-tuned") was +20 +/- 14 vs 6.7 at
8+0.08 (H1, 642 games) but +4 +/- 9 at 40+0.4 (1,040 games, stopped
undecided); the final values vs the half-tuned ones: H0 at 8+0.08 (+0
+/- 8, 1,982 games), level after 240 games at 60+0.5 (stopped).
Baseline for SPRTs: build it, copy to `~/matches/engine2-6.8`.

**Before 6.8: ChessMcEngineFace 6.7** (on `main`, Nov 13) = 6.6
with twelve search values retuned by SPSA (6,000 pairs): **+18 +/- 13
over 6.6, LOS 99.7%** (H1 after 754 games; `CHANGELOG.md`). Bench
**1626117**. Baseline for SPRTs: build it, copy to
`~/matches/engine2-6.7`. Not yet played against outside engines.

**Before 6.7: ChessMcEngineFace 6.6** (on `main`, Nov 12) = 6.5 with
the fail-low rescue (`TM_FAIL_LOW_PCT` 150: the hard limit grows by half
when the previous best move fails low at the root): **+10 +/- 9 over
6.5, LOS 98%** (1,338 games, +210 -172 =956, LLR 2.15, SPRT unfinished,
released on the LOS; `CHANGELOG.md`). Bench **1169368** (same as 6.4 and
6.5). Baseline for SPRTs: build it, copy to `~/matches/engine2-6.6`.
**6.6 vs Berserk 8** (Nov 12; CCRL Blitz 3553; 10+0.1, 8moves_v3, SPRT
-10/+10, Hash 64, 1 thread, 4 at a time, `~/matches/berserk8.log`): **H0
after 364 games**, +59 -78 =227 (47.4%), **-18 +/- 20**, pentanomial [4,
54, 85, 35, 4], no time losses: about **3535** by this pairing (6.0 was
-71 +/- 41, so +53 against Berserk for about +110 of self-play gains).
Berserk built from tag `8` with `make avx2-pext` in `~/tools/berserk/src`
(works; only the `-march=native` build segfaults). **6.6 vs Renegade
1.1.0** (Nov 12; CCRL Blitz 3550 +/- 11; same conditions,
`~/matches/renegade.log`): **H0 after 104 games**, +11 -35 =58 (38.5%),
**-82 +/- 41**, pentanomial [5, 20, 21, 6, 0], no time losses: about
3470 by this pairing, 65 below the Berserk figure (few games, and one
pairing each; Renegade may simply suit 10+0.1 or match up well against
us). Together about **3500-3535**: not at 3550. Renegade built from tag
`v1.1.0` with `make build=x86-64-bmi2` (clang++) in
`~/tools/Renegade/Renegade`. For a firmer rating, a gauntlet against
four or five engines near 3500-3550 with a fixed number of games each.
The owner is considering 7.0 at a confirmed
3550 against outside engines, then a major version every 50 Elo.
**Before 6.6: 6.5** (Nov 12) = 6.4 keeping all history between moves (`HIST_DECAY_SHIFT` 0, was
2): **+8 +/- 8 over 6.4, LOS 96.6%** (1,778 games in two legs, +278 -238
=1262; SPRT unfinished, released on the LOS; `CHANGELOG.md`). Bench
**1169368** (same as 6.4). **Before 6.5: 6.4** (Nov 11) = 6.3 with
three changes on that were each flat alone: `PARTIAL_ITER`
1 (a move from a depth the clock cut short; +2 +/- 9 alone), `QS_TT` 1
(quiescence uses the table; +3 +/- 9 alone) and `ASP_DELTA` 15
(aspiration window, was 35; 0 +/- 12 alone). **Together +11 +/- 7 over
6.3** (2,600 games in two legs, +411 -332 =1857; `CHANGELOG.md`). Bench
**1169368**. To test a switch, use one tuning build
(`-DENGINE_TUNE=ON`, `build-tune/`) for both sides, copied under two
names, with `OPTS_A="option.NAME=value"`. A background match is cut at 2
hours (about 1,300 games at 8+0.08, 4 at a time): plan for legs and add
the pentanomial counts.
**Before 6.4: 6.3** = 6.2.1 planning 1/25 of the clock per
move instead of 1/40 (`TM_MOVES`): +27 +/- 17 over 6.2.1 (H1 after 448
games; 1/20 vs 1/25 was -3 +/- 11 over 1,098).
**Candidates, in the code, off, untested:**
- `HIST_DECAY_SHIFT` 1 (keep half between moves; 0, keep all, is 6.5).
- Not written, one constant: **a hard limit of 5x the plan for every
  move** (now 3x, 4.5x after a root fail-low), the plain version most
  engines use; it tells whether the fail-low condition matters.
**Ideas, not written yet:**
- **A clock curve fitted from our own games** (includes the owner's
  sliding scale by pieces left): `engine-2/matches/*.pgn` from Nov 11 hold
  about 4,700 games with score, depth and time per move; fit the expected
  moves left from material and score, and spend less where the game is
  decided or dead.
- **Volatility history** (written Nov 12, `VOL_SLOPE`, off = 0;
  rejected, see the combined test under the singular memo): a table by pawn structure and
  side to move of how far search results land from the corrected
  evaluation; the reverse futility and futility margins grow or shrink
  by `VOL_SLOPE` percent per 80 cp of average miss above or below the
  usual 80 cp, at most `VOL_RANGE` (30) percent. Bench 1169368 off,
  1179352 at 50, 1064245 at 100.
  **Leg 1 vs 6.6 at 50 (Nov 12; 8+0.08, both sides the 6.6 tuning
  build, `~/matches/vol50.log`): cut at the 2-hour limit after 1,320
  games, undecided**, +201 -181 =938 (50.8%), **+5 +/- 9**, pentanomial
  [10, 110, 398, 134, 8], LLR 0.12, LOS 87%, no time losses (it read +10
  at 740 games). **At 100: stopped by the owner at 580 games**, +84 -84
  =412, **0 +/- 14**, LLR -0.91 (`~/matches/vol100.log`): no better, so
  50 is the setting if it is taken up again (a second leg).
- **Singular memo** (written Nov 12, `SING_MEMO_PLIES`, off = 0;
  rejected): when the alternatives missed the singular
  test by more than `SING_MEMO_MARGIN` (60 cp), a small table remembers
  the position, move and depth, and while the same hash move comes back
  up to `SING_MEMO_PLIES` plies deeper the test search is skipped and
  its extension given again. Bench 1169368 off, 1230663 at 1, 1211321
  at 2.
  **Vs 6.6 at 1 ply (Nov 12, 8+0.08, both stopped by the owner):
  margin 60**, 560 games, +85 -92 =383, **-4 +/- 15**, LLR -1.57
  (`~/matches/memo1.log`); **margin 100**, 900 games, +145 -126 =629
  (51.1%), **+7 +/- 12**, pentanomial [5, 86, 252, 99, 8], LLR 0.66, LOS
  89% (`~/matches/memo1m100.log`). **Margin 100 together with
  `VOL_SLOPE` 50 vs 6.6** (cut at the 2-hour limit): 1,320 games, +211
  -183 =926 (51.06%), **+7 +/- 10**, pentanomial [10, 117, 377, 147, 9],
  LLR 1.00, LOS 94% (`~/matches/memo_vol.log`). **Leg 2: SPRT rejected
  it after 634 games**, +77 -93 =464 (48.7%), **-9 +/- 13**, LLR -2.99
  (`~/matches/memo_vol2.log`). **Both legs: 1,954 games, +288 -276
  =1390 (50.3%), +2 +/- 8, LOS 71%.** Rejected; both stay off (see
  `FAILED_EXPERIMENTS.md`).
- **Correction history keyed by the network's most active hidden units**
  (`CORR_NET_RATE`, off = 0): **rejected** at rate 25 vs 6.6, 246 games,
  -43 +/- 22 (`FAILED_EXPERIMENTS.md`).
- **Clock by game state** (`TM_DECIDED_PCT`, `TM_DRAWISH_PCT`,
  `TM_OPEN_PCT`, all 100 = off): **rejected** at 50 / 60 / 110 vs 6.7,
  1,122 games, -2 +/- 10 (`FAILED_EXPERIMENTS.md`).
- **Corrected-evaluation reductions** (`CORR_LMR_CP`, 0 = off):
  **rejected** at 40 vs 6.7, 848 games, -6 +/- 12
  (`FAILED_EXPERIMENTS.md`).
- **Continuation history four plies back** (`CONT_PLY4` 1, 0 = off; on
  8.0, bench 1213141 -> 1145115): our own previous move's continuation
  row, read in ordering, history pruning and LMR and updated like the
  one- and two-ply rows. SPRT [0, 5] vs 8.0 at 40+0.4, 4 at a time,
  stopped at 3,240 games (LLR -2.37, near H0) to test the bumper below:
  +285 -284 =2671, **+0.1 +/- 4.4**, LOS 51.9%, pentanomial [5, 203,
  1199, 212, 1] (`~/matches/cont4-80.log`, `matches/run-20261202-115342`).
  Flat (`FAILED_EXPERIMENTS.md`).
- **Bumper build of three flat ideas** (owner's call, Dec 3): on 8.0,
  `CONT_PLY4` 1 + `PAWN_HIST` 1 (v3, ordering only; +0.1 over 4,606
  games on 7.2) + `CORR_MINMAJ_RATE` 20 with `CORR_MINMAJ_LIMIT_CP` 45
  (+1.1 over 3,240 games on 7.5), bench 1083516. Left out as slightly
  negative: the pruning half of the 40s SPSA (-1.1) and
  `LMP_IMPROVING_PCT` 150 (-1.3). SPRT [0, 5] vs 8.0 at 40+0.4, 4 at a
  time (`~/matches/bumper-80.log`, binary `~/matches/engine2-8.0-bumper`):
  **H0 accepted** at 1,284 games, +115 -143 =1026, **-7.6 +/- 8.0**, LLR
  -2.99, LOS 3.2%, pentanomial [7, 105, 442, 85, 3]. All three switched
  back off (`FAILED_EXPERIMENTS.md`).
- **Eval-change history** (`EVAL_HIST_MUL` 100, 0 = off; on 8.0, bench
  1213141 -> 1207041, commit `e28da87`): when the opponent's last move was
  quiet, the change in static evaluation it caused (its eval before plus
  ours after, negated, x10, clamped to +/-`EVAL_HIST_MAX` 1800, plus
  `EVAL_HIST_OFFSET` 600) trains that move's main history entry with the
  usual gravity, as Stockfish does. SPRT [0, 5] vs 8.0 at 40+0.4, 4 at a
  time (`~/matches/evalhist-80.log`): **released as 8.1** by the owner at
  3,300 games, +323 -286 =2691, +3.9 +/- 4.7, LOS 95.0%, LLR 1.24;
  continued and stopped at 3,618 games: +358 -313 =2947, +4.3 +/- 4.5,
  LOS 97.1%, LLR 1.75.
- **Prior countermove bonus** (`PRIOR_BONUS_PCT`, 0 = off; on 8.1):
  when every move fails low, the opponent's quiet move that led here gets
  a history bonus. v1 (100, full cutoff bonus, bench 953059): flat, -1.8
  +/- 5.5 over 2,298 games, killed near H0 (`FAILED_EXPERIMENTS.md`). v2
  (50, none when the move was the parent's first, double after
  `PRIOR_LATE_MOVE` 6 others; bench 1191846): SPRT [0, 5] vs 8.1 at
  40+0.4, killed by the owner at 602 games: +57 -60 =485, -1.7 +/- 10.8,
  LLR -0.68 (`~/matches/prior2-81.log`). Both off (`PRIOR_BONUS_PCT` 0,
  bench 1207041 = 8.1).
- **Quiescence stand-pat softening** (`QS_STANDPAT_SOFT` 1, 0 = off; on
  8.3, commit `9f8d210`, bench 990463 -> 1003661): a quiescence stand pat
  at or above beta (not a mate score) returns (eval + beta) / 2, as
  Stockfish. **H1 accepted**: SPRT [0, 5] vs 8.3 at 40+0.4, 4 at a time,
  1,982 games, +175 -135 =1672, **+7.0 +/- 5.4**, LOS 99.4%, LLR 2.96,
  pentanomial [1, 99, 753, 135, 3] (`~/matches/qssoft-83-run2.log`). A
  first run, lost to a container replacement, stood at 3,020 games,
  +238 -214 =2568, +2.8 +/- 4.4, LOS 89.3%; both together 4,900 games,
  +403 -347 =4150, about +4.0 +/- 3.8. On in the branch: candidate for
  8.3.1 (owner's call).
- **Table-cutoff history** (`TT_CUT_BONUS_PCT`, 0 = off; on 8.3): a
  quiet hash move that cuts off from the table gets the cutoff bonus.
  SPRT [0, 5] vs 8.3 at 40+0.4, killed by the owner at 1,340 games: +105
  -107 =1128, -0.5 +/- 6.6, LLR -1.31 (`~/matches/ttcut-83.log`). Off
  (bench 990463 = 8.3).
- **Net-accuracy margin scale** (`NET_MARGIN_PCT`, 100 = off; on 8.3):
  reverse futility and futility margins x0.83, because 8.3's net has
  about 20% less shallow eval error than 7.3's. SPRT [0, 5] vs 8.3 at
  40+0.4, killed by the owner at 2,400 games: +190 -189 =2021, +0.1 +/-
  4.9, LLR -1.84 (`~/matches/netmargin-83.log`). Off (bench 990463 = 8.3).
- **Quiescence capture fail-high softening** (`QS_FH_SOFT`, 0 = off; on
  8.3.1, bench 1003661 -> 915524): a capture at or above beta in
  quiescence returns (score + beta) / 2. SPRT [0, 5] vs 8.3.1 at
  40+0.4, killed by the owner at 4,420 games: +362 -355 =3703, +0.5 +/-
  3.8, LLR -2.61 (`~/matches/qsfh-831.log`). Off (bench 1003661 = 8.3.1).
- **Reverse futility softening** (`RFP_SOFT`, 0 = off; on 8.3.1, bench
  1003661 -> 957214): reverse futility returns (eval + beta) / 2. SPRT
  [0, 5] vs 8.3.1 at 40+0.4, **H0 at 1,314 games**: +95 -112 =1107,
  -4.5 +/- 6.8, LLR -2.95 (`~/matches/rfpsoft-831.log`). Off (bench
  1003661 = 8.3.1).
- **Big-cutoff history bonus** (`HIST_BIG_CUT` 1, 0 = off; on 8.3.1,
  bench 1003661 -> 1015640): when a cutoff beats beta by more than
  `HIST_BIG_CUT_CP` (80), the history bonus is the one for a ply deeper.
  SPRT [0, 5] vs 8.3.1 at 40+0.4, killed by the owner at 400 games: +32
  -45 =323, -11.3 +/- 12.8, LLR -1.52 (`~/matches/bigcut-831.log`). Off
  (bench 1003661 = 8.3.1).
- **Hash move in quiescence** (`QS_TT_MOVE` 1, 0 = off; on 8.3.1, bench
  1003661 -> 1099075): quiescence tries the table's move first when it is
  among its moves, and stores its own best move. SPRT [0, 5] vs 8.3.1 at
  40+0.4, stopped by the owner at 1,482 games: +117 -128 =1237, -2.6 +/-
  6.8, LLR -2.09 (`~/matches/qstt-831.log`). Off (bench 1003661 = 8.3.1).
- **Fresher table entries** (`TT_FRESH_MARGIN` 3, 0 = off; on 8.3.1,
  bench 1003661 -> 968350): a result for a position already in the table
  replaces it when its depth is at least the stored depth minus 3 (was:
  only equal or deeper, or exact). SPRT [0, 5] vs 8.3.1 at 40+0.4,
  **H1 at 2,182 games**: +206 -161 =1815, +7.2 +/- 5.5, LLR 3.01
  (`~/matches/ttfresh-831.log`). Released as 8.3.2, then withdrawn: 8.4 already existed; re-tested vs 8.4 and released as 8.4.1.
- **PV slack for table replacement** (`TT_PV_FRESH` 2, 0 = off; on 8.3.2,
  bench 968350 -> 948263): a PV node's result replaces a same-position
  entry up to 2 plies deeper still (Stockfish's rule). Stopped at 80
  games (+13 +/- 22) when 8.4 was found; off for now, to retest on 8.4
  plus fresher entries if those pass.
- **Clock by score change since our last move** (`TM_MOVE_DROP_PER_CP`
  1, 0 = off; on 8.4, bench unchanged 1096068): the soft limit grows 1%
  per cp the score is below our previous move's final score (at most
  +40%) and shrinks as much when it rose (at most -20%). SPRT [0, 5] vs
  8.4 at 40+0.4, **killed by the owner** at 602 games: +45 -49 =508,
  -2.3 +/- 9.7, LLR -0.95 (`~/matches/movedrop-84.log`); vs 8.3.1 it was
  +1.4 +/- 6.3 at 1,520 games. Off (bench 1096068 = 8.4).
- **20+0.2 SPSA of 13 search values on 7.6 (owner's laptop, Nov 27):**
  `scripts/tune/laptop-spsa-76-20s.ps1`, 6,000 pairs, `--r-end 0.02
  --c-scale 2`, 12 at a time, state in `~\spsa-76-20s\` on the laptop.
  Values: `LMR_BASE`, `LMR_DIV`, `LMR_HISTORY`, `SINGULAR_MARGIN`,
  `DOUBLE_EXT_MARGIN`, `RESEARCH_DEEPER_CP` (never tuned), `RFP_MARGIN`,
  `FUT_MARGIN`, `LMP_SCALE`, `SEE_CAPTURE_MARGIN`, `PROBCUT_MARGIN`,
  `NULL_EVAL_DIV`, `HIST_PRUNE_MARGIN`: all last tuned at 8+0.08 (mostly
  on 6.6), before the 7.1-7.3 networks changed the evaluation's scale.
  `NULL_EVAL_DIV`'s step cut 30 -> 10 (set when it was 200, now 65).
  **Done (Nov 28)**, tune games +1544 -1505 =8951. 7.6 / final / average
  of the last 1,000 pairs (tested): `RFP_MARGIN` 72 / 61 / 61,
  `FUT_MARGIN` 94 / 83 / 80, `LMP_SCALE` 69 / 81 / 79,
  `SEE_CAPTURE_MARGIN` 67 / 83 / 80, `LMR_BASE` 64 / 139 / 126, `LMR_DIV`
  280 / 339 / 339, `LMR_HISTORY` 5319 / 6459 / 6446, `NULL_EVAL_DIV` 65 /
  23 / 22, `HIST_PRUNE_MARGIN` 6431 / 4830 / 4916, `SINGULAR_MARGIN` 12 /
  14 / 12, `DOUBLE_EXT_MARGIN` 20 / 10 / 11, `PROBCUT_MARGIN` 190 / 148 /
  139, `RESEARCH_DEEPER_CP` 40 / 48 / 46. Bench 1213141 -> 876266 (much
  heavier reductions at shallow and middle depths). SPRT [0, 5] vs 7.6
  at 40+0.4 on the laptop: `scripts/tune/laptop-sprt-76-spsa20.ps1`:
  killed by the owner at 896 games, +91 -111 =694, **-7.8 +/- 9.4**, LLR
  -2.25. Same build at 20+0.2 on the cloud (`~/matches/spsa20-76-20s.log`):
  killed by the owner at 3,160 games, +322 -316 =2522, **+0.7 +/- 4.9**,
  LLR -1.46 (+4.4 at 2,520, faded). **Split test** (laptop, 40+0.4, 6
  at a time each, `scripts/tune/laptop-sprt-76-split.ps1`): the 3 LMR
  values alone (bench 1098645): -1.0 +/- 7.2 at 1,700 games, LLR -1.31;
  the other 10 alone (bench 1001913): +1.8 +/- 7.1 at 1,722 games, LLR
  -0.26. Both stopped by the owner. **Dropped:** none of the 20+0.2
  values gain at 40+0.4, together or split; 7.6's defaults stay.
- **40+0.4 SPSA of 14 other values on 7.6 (owner's laptop, Nov 28):**
  `scripts/tune/laptop-spsa-76-40s.ps1`, 6,000 pairs, 14 at a time, state
  in `~\spsa-76-40s\` (paused by the owner at about 2,260 pairs; resume
  with the same command and `-Pairs 6000`). Values: `HIST_BONUS_MUL`,
  `HIST_BONUS_SUB`, `HIST_BONUS_MAX`, `HIST_GRAVITY`,
  `CONT_HIST_GRAVITY`, `CAPT_HIST_GRAVITY`, `CAPT_LMR_BASE`,
  `CAPT_LMR_HISTORY`, `ASP_DELTA`, `SEE_QUIET_MARGIN`, `IMPROVING_RFP`,
  `FUT_BASE`, `LMP_BASE`, `NULL_DEEP_DIV`. **Half-way values** (average
  of pairs 1,980-2,260; 7.6 -> tested): `FUT_BASE` -3 -> 30, `LMP_BASE`
  3 -> 5, `IMPROVING_RFP` 53 -> 70, `SEE_QUIET_MARGIN` 10 -> 11,
  `NULL_DEEP_DIV` 3 -> 3, `HIST_BONUS_MUL` 323 -> 245, `HIST_BONUS_SUB`
  29 -> 21, `HIST_BONUS_MAX` 2461 -> 2390, `HIST_GRAVITY` 12573 -> 7011,
  `CONT_HIST_GRAVITY` 14859 -> 17232, `CAPT_HIST_GRAVITY` 26137 -> 25231,
  `CAPT_LMR_BASE` 128 -> 136, `CAPT_LMR_HISTORY` 3825 -> 4474,
  `ASP_DELTA` 16 -> 22. Bench 1213141 -> 1144160. SPRT [0, 5] vs 7.6 at
  40+0.4 on the cloud, 4 at a time (`~/matches/spsa40h-76-40s.log`):
  **H0 accepted** at 632 games, +37 -56 =539, **-10.5 +/- 9.3**, LLR
  -2.95, LOS 1.4% (`FAILED_EXPERIMENTS.md`). **Full result** (done Nov
  30; average of the last 1,000 pairs, 7.6 -> tested): `FUT_BASE` -3 -> 28,
  `LMP_BASE` 3 -> 5, `IMPROVING_RFP` 53 -> 62, `SEE_QUIET_MARGIN` 10 -> 13,
  `NULL_DEEP_DIV` 3 -> 3, `HIST_BONUS_MUL` 323 -> 292, `HIST_BONUS_SUB` 29
  -> 24, `HIST_BONUS_MAX` 2461 -> 2460, `HIST_GRAVITY` 12573 -> 10121,
  `CONT_HIST_GRAVITY` 14859 -> 13856, `CAPT_HIST_GRAVITY` 26137 -> 26639,
  `CAPT_LMR_BASE` 128 -> 133, `CAPT_LMR_HISTORY` 3825 -> 4058,
  `ASP_DELTA` 16 -> 15. Bench 1213141 -> 1391371 (milder futility and
  late move pruning). SPRT [0, 5] vs 7.6 at 40+0.4 on the cloud
  (`~/matches/spsa40f-76-40s.log`): **killed by the owner** at 1,020
  games, +84 -101 =835, **-5.8 +/- 8.4**, LLR -2.26, LOS 8.8%
  (`FAILED_EXPERIMENTS.md`).
  **Split** (Dec 1, owner's call; cloud, 40+0.4 vs 7.6, SPRT [0, 5]):
  *prune* = `FUT_BASE` 28, `LMP_BASE` 5, `IMPROVING_RFP` 62,
  `SEE_QUIET_MARGIN` 13, `CAPT_LMR_BASE` 133, `CAPT_LMR_HISTORY` 4058,
  `ASP_DELTA` 15 (bench 1267805; `~/matches/engine2-7.6-spsa40-prune`,
  `~/matches/spsa40-prune-76.log`, run dir `matches/run-20261201-104542`);
  *hist* = `HIST_BONUS_MUL` 292, `HIST_BONUS_SUB` 24, `HIST_BONUS_MAX`
  2460, `HIST_GRAVITY` 10121, `CONT_HIST_GRAVITY` 13856,
  `CAPT_HIST_GRAVITY` 26639 (bench 1107304). 2 at a time each. *hist*
  **killed by the owner** at 540 games: +40 -55 =445, **-9.7 +/- 11.7**,
  LLR -1.57 (`FAILED_EXPERIMENTS.md`). *prune* at 540 games: +54 -39
  =447, **+9.7 +/- 11.7**, LLR 1.00, LOS 94.7%; then 4 at a time:
  **H0 accepted** at 2,960 games, +253 -262 =2445, **-1.1 +/- 4.8**, LLR
  -2.97 (+14.8 at 400 games, faded; `FAILED_EXPERIMENTS.md`). **None of
  the 40+0.4 SPSA values are kept**; 7.6's defaults stay. Three tunes of
  7.6 (20+0.2 and 40+0.4, 27 values in all) found no gain at 40+0.4. Laptop SPRT script for these
  values, unused: `scripts/tune/laptop-sprt-76-spsa40-half.ps1`.
- **Minor-piece and major-piece correction histories** (`CORR_MINMAJ_RATE`
  20, 0 = off; on 7.5, bench 1381697 -> 1232090): two more correction
  tables, keyed by both sides' knights, bishops and kings and by both
  sides' rooks, queens and kings, learning at the non-pawn tables' rate.
  At 20 vs 7.5 at 40+0.4, paused by the owner at 3,240 games: +337 -327
  =2576, +1.1 +/- 4.8, LLR -1.18 (resumable from
  `matches/run-20261125-094216`). 400 games at 8+0.08 for a rough read
  (`~/matches/corrmm-75-8s.log`): +51 -43 =306, +7 +/- 16. Rate 10
  (bench 1174821) vs 7.5 at 40+0.4, killed by the owner at 560 games:
  +53 -60 =447, -4.3 +/- 11.3, LLR -1.02. Now an SPSA (owner's call) of
  `CORR_MINMAJ_RATE`, a new `CORR_MINMAJ_LIMIT_CP` (45, the new tables'
  own cap), `CORR_NON_PAWN_RATE`, `CORR_LIMIT_CP` and `CORR_MAX_WEIGHT`:
  3,000 pairs at 8+0.08, `--r-end 0.005 --c-scale 2`, 4 workers, from
  20 / 45 / 20 / 45 / 15; state and log in `~/spsa-corrmm/` (resume with
  `~/spsa-corrmm/run.sh`). **Done** (final 31 / 13 / 23 / 20 / 32); set
  to the average of its last 500 pairs (owner's call): `CORR_LIMIT_CP` 31,
  `CORR_MAX_WEIGHT` 14, `CORR_NON_PAWN_RATE` 22, `CORR_MINMAJ_RATE` 20,
  `CORR_MINMAJ_LIMIT_CP` 32 (bench 1180660). SPRT [0, 5] vs 7.5 at 8+0.08
  (`~/matches/corrmm-spsa-75-8s.log`): **failed** at 6,744 games, +871
  -870 =5003, +0.0 +/- 4.0, LLR -2.98 (+12 early, faded). Now at 40+0.4
  anyway (owner's call, `~/matches/corrmm-spsa-75.log`): killed by the
  owner at 1,860 games once 7.6 was out: +152 -144 =1564, +1.5 +/- 5.8,
  LLR -0.58. Restarted vs 7.6, then stopped by the owner at once: only
  the laptop's 7.6 SPRT (20+0.2 values) runs now. The owner runs a
  20+0.2 SPSA from these values on the laptop
  (`scripts/tune/laptop-corrmm-20s.ps1`): done, last-500-pair average
  29 / 15 / 21 / 11 / 31 (limit, weight, non-pawn rate, minmaj rate,
  minmaj limit). **7.6 merged in (Nov 27):** with the new tables off the
  branch benches 1213141 = 7.6; with the 8+0.08 values 1182555. The laptop
  SPRT (`scripts/tune/laptop-sprt-corrmm-40s.ps1`) now builds 7.6 vs 7.6
  + the 20+0.2 values.
- **Improving-aware late move pruning** (`LMP_IMPROVING_PCT` 150, 100 =
  off; on 7.5, bench 1381697 -> 1183501): improving nodes keep 50% more
  quiet moves before late move pruning; others unchanged (2.10's version
  halved the count when not improving, -12). **Rejected** vs 7.5 at
  40+0.4, killed by the owner at 1,060 games: -1.3 +/- 7.7, LLR -1.24.
  Committed off (`FAILED_EXPERIMENTS.md`).
- **Cut-node negative extension** (`CUT_NEG_EXT` 1, 0 = off; on 7.3,
  bench 1290299 -> 1319906): when the singular test fails at a cut node
  and the table's score is below beta, the hash move is searched a ply
  shallower. vs 7.3 at 40+0.4: stopped at 1940 games, +178 -176
  =1586, +0.4 +/- 6.0, LLR -1.12 (led +16 at 280 games;
  `~/matches/cutneg-73.log`). Retesting on 7.4 (bench 1425857 ->
  1381697) at 40+0.4: **passed**, +7.0 +/- 5.4 over 2,390 games;
  **7.5** (above).
- **Pawn history, ordering only** (`PAWN_HIST` 1, commit `d4f5f9e`):
  **flat** vs 7.2 at 40+0.4, -1 +/- 15 over 362 games. v2
  (`PAWN_HIST_LMR` 1: also in the LMR history; `PAWN_HIST_GRAVITY` 8000)
  **rejected**, -20 +/- 19 over 240 games. Testing gravity only
  (`PAWN_HIST_LMR` 0, gravity 8000) vs 7.2: 40+0.4 paused at 2840
  games, +1.5 +/- 5.1, LLR -0.76 (led +7 at 400-900 games, faded;
  `~/matches/pawnhist3-72.log`, resumable from
  `matches/run-20261120-142850`); 8+0.08 stopped at
  3182 games, +0.4 +/- 5.7, LLR -1.22 (`~/matches/pawnhist3-72-8.log`);
  40+0.4 resumed: **H0 accepted** at 4606 games, +0.1 +/- 4.0
  (+436 -435 =3735); non-regression [-3, 1] stopped at 800 games,
  -5.7 +/- 9.4. **Turned off** by the owner (`PAWN_HIST` 0; code kept).
- **Early table evaluations, eval cache dropped** (`TT_EVAL_EARLY` 1,
  `EVAL_CACHE` 0; committed as 0 / 1, the old behaviour): **rejected** vs
  the 7.1 candidate, -9 +/- 9 over 1,118 games at 8+0.08 and -4 +/- 10
  over 680 at 40+0.4 (`FAILED_EXPERIMENTS.md`). The gentler half (cache
  kept, no overwriting of quiescence entries) is untried.
- **Hindsight depth** (`HINDSIGHT`, 0 = off): **flat** vs the 7.1
  candidate, 0 +/- 9 over 738 games at 40+0.4 (`FAILED_EXPERIMENTS.md`).
- **Fail-high softening** (`FH_SOFTEN`, 0 = off): **flat** vs 7.0,
  -1 +/- 8 over 1,182 games at 40+0.4 and -3 +/- 12 over 922 at
  8+0.08 (`FAILED_EXPERIMENTS.md`).
- **Was-PV reductions** (`TT_PV_LMR`, 0 = off; 1-bit flag in the TT
  entry): **flat** vs 6.9, 0 +/- 9 over 778 games at 40+0.4 and
  0 +/- 9 over 1,340 at 8+0.08; at 2 vs 7.0, -4 +/- 11 over 562 at
  40+0.4 (`FAILED_EXPERIMENTS.md`). The flag is
  in commit `ebcc4b0` (not in 7.2's source), for other was-PV uses.
- **Cutoff-count reductions** (`CUTOFF_LMR`, 0 = off): **flat** at
  1 / 3 vs 6.7, 0 +/- 9 over 982 games at 40+0.4 and -2 +/- 14 over
  618 at 8+0.08 (`FAILED_EXPERIMENTS.md`).
- **Near-miss reductions** (`NEAR_LMR_CP`, `FAR_LMR_CP`, 0 = off):
  **rejected** at 15 / 300 vs 6.7, 962 games, -3 +/- 10
  (`FAILED_EXPERIMENTS.md`).
- **Released as 6.9 (Nov 16): re-search depth from the reduced search's
  result, on 6.8** (owner: a change aimed at longer time controls).
  Stockfish's rule and values (40 + 2 x depth deeper, 8 shallower),
  untuned. vs 6.8 at 40+0.4 (bounds 0 / 5, `~/matches/research-leg1..4.log`):
  stopped by the owner at 1,018 games, +129 -95 =794, **+12 +/- 9, LOS
  99.4%**, LLR 2.13. At 8+0.08 (bounds 0 / 10, `~/matches/research-stc.log`),
  the owner's check that it does not hurt there: stopped at 978 games,
  +144 -120 =714, +9 +/- 10, LOS 94.7%, LLR 1.27. Next for it: an SPSA of
  the two values (and whether to apply only the deeper or only the
  shallower half).
- **Released as 6.8 by the owner's other session; here (Nov 15): second SPSA, 12 more values on 6.7** (the
  ones the first tune left out). 6,000 pairs, 8+0.08, `--r-end 0.02
  --c-scale 2`, 4 workers; tune games +1688 -1740 =8572. Owner will SPRT
  it in another session; no SPRT was run here. Values as
  6.7 start / end of tune / average of last 1,000 pairs (test the average):
  `HIST_BONUS_MUL` 200 / 306 / 323, `HIST_BONUS_SUB` 150 / 54 / 29,
  `HIST_BONUS_MAX` 1800 / 2409 / 2461, `HIST_GRAVITY` 16384 / 12486 /
  12573, `CONT_HIST_GRAVITY` 16384 / 14700 / 14859, `CAPT_HIST_GRAVITY`
  16384 / 25264 / 26137, `CORR_LIMIT_CP` 50 / 46 / 45,
  `CORR_NON_PAWN_RATE` 27 / 19 / 20, `NULL_EVAL_DIV` 200 / 65 / 65,
  `CAPT_LMR_BASE` 100 / 126 / 128, `CAPT_LMR_HISTORY` 4000 / 3487 / 3825,
  `IMPROVING_RFP` 79 / 54 / 53. State and log in
  `release-matches/spsa-67/`.
  **Averaged values vs Renegade 1.1.0** (Nov 15; 8+0.08 by the owner's
  choice for this one match, SPRT -10/+10, Hash 64, 1 thread, 4 at a
  time, `~/matches/renegade68.log`): **H0 after 124 games**, +15 -34 =75
  (42.3%), **-54 +/- 39**, pentanomial [7, 15, 30, 10, 0]. Three of the
  15 wins were Renegade losing on time (100 ms overruns), so the real
  gap is a little wider. Not comparable to a self-play gain: 6.7 itself
  has not played Renegade, and 6.6's -82 +/- 41 was at 10+0.1. Still no
  SPRT against 6.7.
- **Released as 6.7 (Nov 13): SPSA of 12 values on 6.6** (owner: a long tune,
  done within 24 h): `RFP_MARGIN`, `FUT_MARGIN`, `LMP_SCALE`, `LMR_BASE`,
  `LMR_DIV`, `LMR_HISTORY`, `SEE_QUIET_MARGIN`, `SEE_CAPTURE_MARGIN`,
  `SINGULAR_MARGIN`, `PROBCUT_MARGIN`, `HIST_PRUNE_MARGIN`, `ASP_DELTA`
  (step size 2 added to `spsa.py`). 6,000 pairs, 8+0.08, `--r-end 0.02
  --c-scale 2`, 4 workers, about 21 h; state in `~/spsa-66/` (resume
  with `~/spsa-66/run.sh`; a copy of the state is kept in
  `release-matches/spsa-66/`). **Result** (log and state in
  `release-matches/spsa-66/`): the values were still swinging at the end
  (`RFP_MARGIN` 63-85 over the last 1,000 pairs), so the test uses the
  **average of the last 1,000 pairs**, not the end point: `RFP_MARGIN`
  72 (was 90), `FUT_MARGIN` 94 (115), `LMP_SCALE` 69 (80),
  `SEE_QUIET_MARGIN` 10 (25), `SEE_CAPTURE_MARGIN` 67 (97), `LMR_BASE`
  64 (98), `LMR_DIV` 280 (198), `LMR_HISTORY` 5319 (2600),
  `HIST_PRUNE_MARGIN` 6431 (4000), `SINGULAR_MARGIN` 12 (19),
  `PROBCUT_MARGIN` 190 (222), `ASP_DELTA` 16 (15). Bench 1626117. End
  point for reference: 66, 95, 64, 11, 69, 68, 291, 5015, 6899, 14, 190,
  16. **SPRT vs 6.6** (`~/matches/spsa66.log`, values set as
  options on the 6.6 tuning build): **H1 after 754 games**, +132 -93
  =529 (52.6%), **+18 +/- 13**, pentanomial [3, 67, 205, 92, 10], LLR
  2.95, LOS 99.7%. Released as **6.7** (owner's numbering).
Also check 6.4 vs 6.3 and 6.3 vs 6.2.1 at 40+0.4 (both only measured
at 8+0.08). **Network
ideas, need a retrain:** squared clipped activations (SCReLU) and output
buckets by piece count; the net is still plain clipped ReLU with one
output.

**Before 6.3: ChessMcEngineFace 6.2.1**, bench
**1088726** (6.2: 1531486; 6.1: 1887286; 6.3's is the same; 6.4:
1169368),
network `nets/engine-6.0.nnue` (run 9 net-20: 1,024 hidden units,
`--wdl 0.4`). About **3500 on CCRL Blitz** (6.0: +22 +/- 13 vs Tucano
12.00 over 1,000 games; -71 +/- 41 vs Berserk 8). Baseline for SPRTs:
build 6.2.1, copy to `~/matches/engine2-6.2.1`.

**To do, in order** (each an SPRT vs 6.2 at 8+0.08 unless noted; items 1-4
were run against 6.1):
1. ~~**Recapture extension**~~: **rejected** (Nov 10), -10 +/- 13 vs 6.1
   after 612 games (H0); off by default, see `FAILED_EXPERIMENTS.md`.
2. ~~**History extension of the TT move**~~: **rejected** (Nov 10), -15
   +/- 16 vs 6.1 after 374 games (H0); off, see `FAILED_EXPERIMENTS.md`.
3. **Check extension only below depth 7** (Berserk 8; we extend every
   check). Saves nodes deep in the tree.
   **Tried (Nov 10, commit `3925d44`, bench 1521738):** vs 6.1 at
   8+0.08, **H0 after 2,616 games**, +378 -369 =1869 (50.2%), **+1 +/- 7**
   (a first run, cut at 220 games by a container restart, stood at +38
   -25). Flat, so retried at **40+0.4** (cloud, 4 at a time,
   `~/matches/checkext7-40.log`): **stopped by the owner at 1,500
   games**, +163 -133 =1204 (51.0%), **+7 +/- 7**, LOS 96.6%, LLR 1.35
   (46%). It held +7 to +9 from game 320 on. **Held, not released**
   (owner, Nov 10): likely a small real gain, under the 10 Elo the SPRT
   asks for; pair it with another change and confirm the bundle directly
   against 6.1. It stays on in the code (`CHECK_EXT_DEPTH` 7, bench
   1521738), so the next tests run on top of it; binary
   `~/matches/engine2-checkext7`. To drop it: `CHECK_EXT_DEPTH` 128.
4. **Retune the pruning values on 6.1** (SPSA, 4x steps as in
   `claude/cool-bardeen`'s pruning tune): RFP, futility, LMP plus the new
   `IMPROVING_*` and `NULL_DEEP_*` values; they were set by hand.
   **Running (Nov 10):** SPSA of 7 values on 6.1 + the held check
   extension (bench 1521738): `RFP_MARGIN` 94, `FUT_MARGIN` 147,
   `LMP_SCALE` 102 (last tuned on 3.0; the Nov 7 retune on 5.4 to 52 / 96
   / 141 was flat, +1, H0), `IMPROVING_RFP` 45, `IMPROVING_LMR_MOVE` 6,
   `NULL_DEEP_START` 10, `NULL_DEEP_DIV` 4 (the last four set by hand in
   6.1, never tuned; their step sizes added to `spsa.py`). 4,000 pairs,
   8+0.08, `--r-end 0.02 --c-scale 2`, 4 workers, `~/spsa-61/` (resume
   with `~/spsa-61/run.sh`), about 14 h. Then an SPRT of the tuned build
   (with the check extension) vs 6.1.
5. **Long time control check of 6.1 vs 6.0** (40+0.4, laptop): the deeper
   null move should gain more there.
6. **Data run at 10,000-20,000 nodes per position** from 6.1 (laptop),
   then train with `--hidden 1024 --wdl 0.4`.
   **Running (Nov 11, owner's request, this session's cloud machine):
   data run 10** from **6.2.1** (bench 1088726, binary
   `~/engines/engine2-6.2.1-datagen`), **10,000 nodes** a move,
   `8moves_v3` book + 2-5 random plies, keep 4. 4 processes x 25M into
   `~/nnue-data/v10/part-1..4.bin`, seeds 20101-20104. About **0.8M
   positions an hour** in all (~19M a day, ~5 days for 100M). **Resume
   with `~/nnue-data/v10/run.sh`** (detached, appends; takes the next seed
   block itself: 20201-20204, ...; `starts.txt` lists them). A second cloud
   session runs the same settings with seeds **20105-20108** (resumes
   20205-20208, ...) into its own `~/nnue-data/v10/part-5..8.bin`: seeds
   ending 01-04 belong to this machine, 05-08 to the other. Likely the biggest lever:
   Berserk 8 has a 512-unit net yet is ~50 Elo stronger, mostly data.
7. **Strength checks of 6.1:** vs Tucano 12.00 (3489) and Berserk 8
   (3553) again; next opponents Endspiel 2.0.0 (3504), Lambergar 1.5
   (3506), Carp 3.0.1 (3525), Renegade 1.1.0 / Starzix 4.0 (3550).

**Done since (Nov 10): early SPSA values on 6.1** (owner's tune at 2,380
of 4,000 pairs, commit `cb3e924`): RFP_MARGIN 90, FUT_MARGIN 174,
LMP_SCALE 85, IMPROVING_RFP 72, IMPROVING_LMR_MOVE 9, NULL_DEEP_START 7,
NULL_DEEP_DIV 3. Bench **1531486**. vs 6.1 (cloud, 8+0.08): **H1 after 960
games**, +154 -115 =691 (52.0%), **+14 +/- 11**, LOS 99.5% (it read +37
at 180 games and +9 at 340). **Released as ChessMcEngineFace 6.2**
(the new baseline, bench 1531486, network unchanged). Version convention
(owner): 6.x for new features, 6.x.y for retunes; the finished tune
(4,000 pairs) gets an SPRT against 6.2 and becomes **6.2.1** if it wins.
**Owner (Nov 10): "any bit better with confidence"**, so that SPRT uses
bounds 0 / 5 (`ELO1=5`, new in `match.sh`) instead of 0 / 10. The
candidate is 6.2 with the final tuned values **and** the held check
extension (the tune ran with it on), baseline `~/matches/engine2-6.2`.
**Started Nov 11** (commit `81711e2`, bench 1088726; final values
FUT_MARGIN 115, LMP_SCALE 80, IMPROVING_RFP 79, IMPROVING_LMR_MOVE 10,
the rest as 6.2). A first run, cut at 1,380 games by a container restart,
stood at +209 -163 =1008 (51.7%), **+12 +/- 9**, LOS 99.5%, LLR 2.28
(77%) (`~/matches/621-part1.log`); restarted from game 1
(`~/matches/621.log`): **stopped undecided by the owner after 5,658
games**, +832 -789 =4037 (50.4%), **+3 +/- 5**, LOS 86.9%, LLR 0.13 (4%).
**Released as ChessMcEngineFace 6.2.1** on the LOS (owner, Nov 11: "87%
likelihood the values are better and it's just a tuning"). The check
extension is in it, so item 3 is done.

**Settled, don't repeat:** TT buckets (help only when the table is
overloaded: +28 at 2 MB, -4 to -6 at 64 MB); TT score refining the eval
(-47 and -13, off); `--wdl 0.4` alone at 8+0.08 (-2), but it helped at
40+0.4 and is in 6.0's net.

**Practical notes:**
- Opponents are not in the repo; rebuild in `~/tools/` per machine.
  Tucano 12.00: tag `12.00`, `make avx2`, `tucano_nn03.bin` from
  github.com/alcides-schulz/TucanoNets next to the binary. Berserk 8: tag
  `8`, build by hand with AVX2 flags (its `-march=native` build
  segfaults on AVX-512 CPUs). Engine-vs-engine tests: 10+0.1, SPRT
  -10/+10, Hash 64, 1 thread, fastchess with `dir=` for the opponent.
- SPRTs that stop early overstate the gain (improving peaked at +18,
  ended +6); a combined build can measure less than its parts. Confirm
  bundles directly against the baseline.
- Watchers stop after 2 hours: restart until the SPRT decides. Don't
  compile while a match runs.
- After a network change, delete `build/` (the net path is a CMake cache
  setting). On the laptop: `-G "MinGW Makefiles"`; fastchess there too.

## Where things stand

- **From session cool-bardeen (Nov 5-8, on 5.4; merged in after 6.2.1):**
  root move list sorted by score H0 (-5); TT buckets H0 (-6); SPSA of the
  LMR values H0 (+1); `LMR_BASE` 30 vs 98 H0 (-8). **SPSA convergence
  check:** from far-away starts, values moved only ~10-15% of the way in
  2,000 pairs at `--r-end 0.005`, and `LMR_BASE` alone not at all: use
  bigger steps (`--r-end 0.02` moved values far) or rough SPRT scans first.
  **Pruning margins tuned with 4x steps** (`RFP_MARGIN` 94 -> 52,
  `FUT_MARGIN` 147 -> 96, `LMP_SCALE` 102 -> 141, commit `c26be3d`) vs 5.4:
  H0 after 2,996 games, about +1, LOS 66%; **owner: keep the idea**
  (check against 6.2.1's tuned values first). Fractional-reduction
  restructure (`44be401`, bench-neutral on 5.4) not carried into 6.2.1.

- **Engine 2.0 is Engine 1.6 ported to C++**: same search, same
  evaluation (identical scores on 30,000 positions), about 6x the speed.
  It beat Engine 1.6 by **+372 Elo (+/- 59)** over 200 games at 8+0.08.
- **Plan agreed with the owner:** search and speed work first (list below),
  NNUE after. **2.1 is 2.0 plus the speed work** (item 1); later items get
  later version numbers.
- 2.0 is merged to `main`
  ([conorosully27-cloud/Chess_Engine#2](https://github.com/conorosully27-cloud/Chess_Engine/pull/2)).
- **Engine 2.1** (speed, +28% nodes/s over 2.0, same search) passed its
  release SPRT against 2.0 and measured **+37 Elo (+/- 16)** over 1,000
  games at 8+0.08 (commit `3a3f237`).
- **Engine 2.2** (SEE: quiescence pruning, losing captures ordered last,
  SEE pruning in the main search) passed its release SPRT against 2.1 on
  the owner's laptop: **+19 Elo (+/- 14)** over 1,366 games at 8+0.08.
  It is the next baseline; details in `CHANGELOG.md`.
- **Engine 2.3** (2.2 + IIR + mild LMR) passed its release SPRT against
  2.2: H1 after 586 games at 8+0.08, then extended and stopped at 760
  games: **+37 Elo (+/- 18)**. Merged to `main`
  ([conorosully27-cloud/Chess_Engine#5](https://github.com/conorosully27-cloud/Chess_Engine/pull/5)).
  Commit `836fe46`; **the next baseline**, bench 3601124.
- **Engine 2.4** = 2.3 + NNUE evaluation (network built in,
  `nets/engine-2.4.nnue`): **+181 Elo (+/- 42)** over 2.3 (H1 after 234
  games). **The new baseline**, bench 3116434. Details in `CHANGELOG.md`
  and the NNUE section below.
- **Engine 2.5** = 2.4 with the final network (net-20) built in,
  `nets/engine-2.5.nnue`: **+80 Elo (+/- 30)** over 2.4 (H1 after 332
  games). **The new baseline**, bench 3183003.
- **Engine 2.6** = 2.5 with incremental NNUE updates and a vectorized
  output layer (same evaluations, about 1.3x the nodes/s natively, 4.5x in
  WebAssembly): **+102 Elo (+/- 32)** over 2.5 (H1 after 242 games).
  **The new baseline**, bench 3183003 (unchanged from 2.5).
- **Engine 2.7** = 2.6 with staged move generation and lazy gives_check:
  **+20 Elo (+/- 14)** over 2.6 (H1 after 1,186 games). **The new
  baseline**, bench 2870078. (The phone app went 2.5 -> 2.8, skipping 2.6
  and 2.7.)
- **2.7's playing strength: about 2920 (2900-2940) on Stockfish's
  `UCI_Elo` scale (CCRL Blitz).** vs Stockfish 18 at `UCI_Elo` 2900, 10+0.1,
  `8moves_v3` openings: H1 (stronger) after 724 games, +285 -246 =193,
  +19 Elo (+/- 22). Details in `CHANGELOG.md`; rerun for later versions
  with `scripts/strength_match.sh` (at 3000 once they pass 2950 or so).
  The owner prefers this standard book over our random openings for
  ratings.
- **Engine 2.8** = 2.7 with a network trained on 2.7's games (100M new +
  50M old positions, `nets/engine-2.8.nnue`): **+105 Elo (+/- 33)** over
  2.7 (H1 after 242 games). Bench 2933981. The phone app has 2.8.
- **Engine 2.9** = 2.8 with a 256-unit network (`nets/engine-2.9.nnue`,
  same 150M positions): **+25 Elo (+/- 16)** over 2.8 (H1 after 760
  games). Bench 3300701. Released as code only (the owner's call): the
  app is still 2.8 until asked (`build_wasm.sh` would now build 2.10).
- **Engine 2.10** = 2.9 keeping the hash move after a fail low (and storing
  none for a new position), plus a FEN en passant fix: on 2.8, **+32 Elo
  (+/- 19)** over 2.8 (H1 after 462 games, cloud, 8+0.08). On 2.9:
  **+56 Elo (+/- 17)** over 2.9 (H1 after 296 games, final figure at 700
  games, cloud, 8+0.08), bench 1962997. **Playing strength about
  3000 (2980-3020)** on Stockfish's `UCI_Elo` scale: vs Stockfish 18 at
  3000, 10+0.1, `8moves_v3`, dead even after 620 games (+209 -208 =203,
  +1 +/- 22), SPRT undecided, stopped at the cloud's 2-hour task limit.
  The owner kept 3.0 for a version that beats 3000. Bench 1962997.
  Code only, like 2.9. Details in `CHANGELOG.md`.
- **Engine 3.0** = 2.10 with singular extensions (`0cf4005`, plus
  `a92cc44`, which leaves the search unchanged): **+46 Elo (+/- 22)** over
  2.10 (H1 after 368 games, cloud, 8+0.08, 4 at a time). **The new
  baseline**, bench 3044298. **Playing strength about 3010
  (2995-3025)**: vs Stockfish 18 at `UCI_Elo` 3000, 10+0.1, +471 -434 =395
  after 1,300 games, +10 +/- 15, LLR +3.18 from the game pairs (H1, a
  narrow pass). The first version above 3000. Another session was
  retuning the pruning margins (reverse futility etc.) at the same time;
  the two don't touch the same code, but whichever merges second should
  get one SPRT of the combined build.
- **Engine 3.1** = 3.0 with SPSA-tuned pruning and reduction values
  (`6f9d162`) and continuation history (`15f2781`): **+15 Elo (+/- 12)**
  over 3.0 (H1 after 1,226 games, cloud, **20+0.2**, 4 at a time, LOS
  99.5%). Bench 2851725. The tuned values alone were
  +4 +/- 7 over 3,560 games at 8+0.08 (undecided). Tuning: build with
  `-DENGINE_TUNE=ON` (the parameters in `src/tune.h` become UCI options),
  then `scripts/tune/spsa.py` (resumable; 4,000 pairs at 8+0.08 took ~13 h
  on the cloud's 4 cores). Code only: the phone app stays on 3.0. Details
  in `CHANGELOG.md`.
- **Engine 3.2** = 3.1 with a network trained on **346.5M positions**
  (`nets/engine-3.2.nnue`, 256 units): 2.3's 50M + 2.7's 100M + 200M new
  from 3.0 with book openings (data run 3), 15 epochs on the owner's
  laptop GPU (~26 min an epoch after the shuffle-buffer fix in
  `train.py`). **+88 Elo (+/- 31)** over 3.1 (H1 after 278 games, laptop,
  8+0.08, 12 at a time). Bench 2608402. **Playing
  strength about 3080**: vs Stockfish 18 at `UCI_Elo` 3050, 10+0.1,
  `8moves_v3`, H1 (stronger) after 372 games, +132 -102 =138, +28 +/- 27
  (3.0: about 3010); vs 3100: H0 (weaker) after 462 games, +122 -155
  =185, -25 +/- 25. So about 3075-3080: not yet 4.0. Code only:
  the phone app stays on 3.0 (owner's call). The training data is on the
  owner's laptop (`C:\Users\conor\nnue-data`, 12 files, `2.3-*`,
  `2.7-*`, `v3-*`); data run 3 also stays on this session's cloud machine.
- **Engine 3.3** = 3.2 with a **512-unit network** (`nets/engine-3.3.nnue`,
  the owner's laptop run `run5/net-15.nnue`, 15 epochs on the same 346.5M
  positions; 512 is now the default size in `src/accumulator.h` and
  `train.py`) plus the speed changes below. **The new baseline**, bench
  2826031. Code only: the phone app stays on 3.0. Train loss 0.007701 at epoch 6 (the
  256 run: 0.007958 at epoch 13). ~20% fewer nodes/s than 3.2 on the
  laptop, ~10% on the cloud. **vs 3.2** (laptop, 8+0.08, 12 at a time):
  +2332 -2232 =2420 after 6,984 games, **+5 +/- 6**, LOS 94.7%, LLR
  -0.03: stopped by the owner, undecided (a true +5 sits between the SPRT's
  0 and 10, so it never settles); a 20+0.2 run suggested. **vs Stockfish-3100** (cloud, 10+0.1): **H0 after
  558 games**, +161 -192 =205, -19 +/- 22 (3.2: -25 +/- 25): about 3080,
  at most a few points above 3.2. Not 4.0.
  **With the speed changes** (`64a5f7c`: AVX2 network loops, table
  prefetch; same search; +4% / +2% on the cloud): **vs 3.2 H1 after 472
  games**, +181 -119 =172 (56.6%), **+46 +/- 23** (laptop, 8+0.08, 12 at a
  time): far more than the cloud speedup predicts, so the changes must be
  worth much more on the laptop. **Released as 3.3.** vs Stockfish-3100
  at 99% (`ALPHA=0.01 scripts/strength_match.sh`, cloud): about -20 +/- 30
  at 320 games, heading for H0, left running.
- **History in late move reductions: accepted** (commit `b4f1e10`, on
  3.3, bench 3450556): a late quiet move's history (own + both
  continuation histories) takes a ply off its reduction per 200, or adds
  one per 200 below zero, at most 2 (`LMR_HISTORY`, a tunable). **vs 3.3
  H1 after 2,048 games**, +544 -477 =1027 (51.6%), **+11 +/- 9** (cloud,
  8+0.08, 4 at a time). **3.3 + this is the new best build**, not yet
  released (the owner names releases). State in
  `release-matches/lmrhist-3.3/`.
- **Correction history: accepted** (commit `b9a2ef3`, bench 2944258):
  pawn-structure correction of the static evaluation (details in
  `CHANGELOG.md`). **vs the history build H1 after 532 games**, +159 -112
  =261, **+31 +/- 18** (cloud, 8+0.08).
- **Engine 3.4** = 3.3 + history in late move reductions + correction
  history (commit `b9a2ef3`, same network): **vs 3.3 H1 after 812
  games**, +231 -178 =403 (53.3%), **+23 +/- 15** (cloud, 8+0.08, 4 at a
  time; `release-matches/rel34/`). **The new baseline**, bench 2944258.
  Code only: the phone app stays on 3.0. **vs Stockfish-3100 at 99%**
  (`ALPHA=0.01 scripts/strength_match.sh`, cloud, 10+0.1): stopped by the
  owner at 660 games, +187 -197 =276 (49.2%), **-5 +/- 19**, LLR -1.13
  (bounds +/-4.60): about 3095, just under the 4.0 mark. Follow-ups: more correction tables
  (non-pawn pieces per color, continuation), using the correction's size
  in pruning, and its constants in the next SPSA run.
- **Non-pawn correction history (after 3.4):** two more correction
  tables keyed by each side's non-pawn pieces. At full learning rate
  (`4464ca7`) -11 +/- 21 after 380 games, stopped (FAILED_EXPERIMENTS).
  At a quarter of the rate (`0eef8c3`, bench 3026819) vs 3.4: **stopped
  at LOS 97.6%** (owner's rule, to free the cloud for tuning), 940 games,
  +265 -229 =446, +13 +/- 13, LLR 1.81: **not accepted on its own**. Then
  SPSA (`9490f18`, `--params LMR_HISTORY,CORR_LIMIT_CP,CORR_MAX_WEIGHT,
  CORR_NON_PAWN_RATE`, 2,000 pairs at 8+0.08, state in `~/spsa-corr/`,
  copies in `release-matches/spsa-corr/`); the tuned build then gets an
  SPRT vs 3.4, which decides. The first SPSA run (fishtest step size)
  barely moved the values in 476 pairs; restarted bolder (`--r-end 0.005
  --c-scale 2`, `release-matches/spsa-corr2/`): limit 64 -> 50 cp, max
  weight 16 -> 15, non-pawn rate 25 -> 27%, `LMR_HISTORY` 200.
- **Tuned non-pawn correction: accepted** (commit `01ca8c6`, bench
  3027103): **vs 3.4 H1 after 1,308 games**, +388 -328 =592 (52.3%),
  **+16 +/- 12** (cloud, 8+0.08). **The new best build**, not released.
  **vs Stockfish 18 at `UCI_Elo` 3100, 99% SPRT** (`ALPHA=0.01
  scripts/strength_match.sh`, cloud, 10+0.1, 4 at a time): **H1 accepted
  after 498 games**, +173 -130 =195 (54.3%), **+30 +/- 22**, LOS 99.6%:
  about 3130, the first version above 3100 (likely 3110-3120 allowing
  for the early stop).
- **Engine 4.0** = that build (`01ca8c6`, same network as 3.3/3.4):
  **released as 4.0** by the owner's rule. **The new baseline**, bench
  3027103. Code only: the phone app stays on 3.0. Next major version,
  5.0, at 3200.
- **Engine 4.1** = 4.0 with faster code from a profile (cheap check test,
  killers before quiet moves, SEE only when reached; `a4eb9f8`): **vs 4.0
  H1 after 1,810 games**, +502 -437 =871 (51.8%), **+12 +/- 10** (cloud,
  8+0.08). **The new baseline**, bench 3236061. Code only, no APK.
- **Engine 4.2** = 4.1 with no scoring or sorting of quiet moves once
  futility or late move pruning prunes one (`fcda4f4`): **vs 4.1 H1 after
  976 games**, +259 -208 =509 (52.6%), **+18 +/- 13** (cloud, 8+0.08).
  Bench 3005772. Code only, no APK.
- **Engine 4.3** = 4.2 with time use scaled by best-move stability and
  score drops (`0476b93`): **vs 4.2 H1 after 600 games**, +168 -121 =311
  (53.9%), **+27 +/- 17** (cloud, 8+0.08). **The new baseline**, bench
  3005772 (unchanged: the bench has no clock). Code only, no APK. The
  owner's speed/time plan (4.1-4.3) is finished: about +57 Elo over 4.0
  by self-play. Next candidates: tune the TM_* values, measure a PGO
  build, a fresh network when the data allows, and a new Stockfish-3200
  test for 5.0.
  **vs Stockfish 18 at `UCI_Elo` 3150** (`scripts/strength_match.sh`,
  cloud, 10+0.1, 4 at a time): stopped by the owner undecided after 1,480
  games, +427 -415 =638 (50.4%), **+3 +/- 13**, LLR 1.29: **about 3150**.
- **Engine 4.4** = 4.3 with history gravity (bonus min(200 x depth - 150,
  1800), entries pulled toward +/-16384; `LMR_HISTORY` 2600; `537f61e`):
  **vs 4.3 H1 after 718 games**, +202 -154 =362 (53.3%), **+23 +/- 15**
  (cloud, 8+0.08). **The new baseline**, bench 2930588. Code only, no
  APK. Next candidates: capture history, reductions for captures and
  cut nodes, ProbCut, then SPSA of the new history values.
- **Engine 4.5** = 4.4 with capture history (`f3a8b73`): vs 4.4 after
  1,720 games, +437 -389 =894 (51.4%), **+10 +/- 10**, LOS 97.7%, LLR
  1.99 (SPRT undecided): **released by the owner's LOS rule** (Oct 31: if
  the SPRT can't pass, release when LOS reaches 97.5%; if H0 comes first,
  extend to 3,000 games and release only if LOS gets there). **The new
  baseline**, bench 2926457. Code only, no APK. Next candidates:
  reductions for captures and cut nodes, ProbCut, then SPSA of the history
  values.
- **Engine 4.6** = 4.5 with one more ply of LMR at cut nodes (`c41831d`):
  vs 4.5 after 3,760 games, +917 -849 =1994 (50.9%), **+6 +/- 6**, LOS
  97.5%, LLR 1.25 (SPRT undecided): **released by the owner's LOS rule**.
  **The new baseline**, bench 3078714. Code only, no APK. **Owner: retune
  it** (it passed only as a small gain): SPSA of `CUT_NODE_LMR` with the
  LMR values (`LMR_BASE`, `LMR_DIV`, `LMR_HISTORY`), and the history values.
- **Engine 5.0** = 4.6 with a new network (`nets/engine-5.0.nnue`, the
  owner's laptop run `run6/net-15.nnue`, 512 units, from scratch, 15
  epochs on 215.9M positions: data runs 4, 5 and 6 from 3.3, 4.0 and
  4.5). **Owner: +21.5 Elo against Stockfish 18 at `UCI_Elo` 3190.**
  **The new baseline**, bench 2795181. Code only (the app stays on 4.0;
  `build_wasm.sh` now embeds the 5.0 network for the next app build).
  Next: data run 7 from 5.0 on the owner's laptop
  (`C:\Users\conor\nnue-data\v7\v7_part-1..16.bin`, seeds 11001-11016).
  Next: 4.6 vs Stockfish 3200 (owner's request), then ProbCut, reductions
  for captures, singular extension variants.
- **ProbCut on 5.0 (Nov 2): flat**, +4 +/- 9 after 1,978 games vs 5.0
  (LOS 79%), stopped and taken out (`FAILED_EXPERIMENTS.md`, code in
  `cf40104`). **5.0 stays the best build**, bench 2795181.
- **Engine 5.1** = 5.0 with ProbCut (depth 4, margin 222 from an SPSA,
  reduction 4; `8e83f15`): vs 5.0 after 1,340 games, +381 -336 =623
  (51.7%), **+12 +/- 11**, LOS 97.9%, LLR 2.00: **accepted by the owner**.
  **The new baseline**, bench **2607254**. Code only, no APK (the app
  stays on 4.0). Next: more reduction for captures, singular extension
  variants, the 4.6 retune (`CUT_NODE_LMR` with the LMR values).
- **Engine 5.2** = 5.1 with late move reductions for captures and two
  singular extension variants, double and negative (`7a0a684`; details
  in `CHANGELOG.md`): **vs 5.1 H1 after 482 games**, +133 -88 =261
  (54.7%), **+33 +/- 19** (cloud, 8+0.08, 4 at a time). **The new
  baseline**, bench **2626846**. Code only, no APK. The new values
  (`DOUBLE_EXT_MARGIN` 20, `DOUBLE_EXT_MAX` 6, `CAPT_LMR_BASE` 100,
  `CAPT_LMR_HISTORY` 4000) are first guesses: an SPSA of them is a likely
  further gain. Owner's next idea: a test against an engine rated about
  3250 on the CCRL Blitz list (Stash 37.0 is a lead, unverified).
- **Strength vs real engines (Nov 3, 10+0.1, 8moves_v3, SPRT -10/+10,
  4 at a time, 1 thread, Hash 64):** 5.2 vs **Stash 37.0 (CCRL Blitz
  3417)**: **H1 after 176 games**, +71 -38 =67 (59.4%), +66 +/- 40. A
  forum repost had given Stash 37.0 as 3255; the live list (Oct 31, 2026)
  says 3417. Then 5.2 vs **Smallbrain 7.0 (3454, +/- 8)**: **H0 after
  486 games**, +106 -130 =250 (47.5%), -17 +/- 21. So 5.2 is about
  **3420-3440 on CCRL Blitz** at these conditions (far above the ~3210
  that Stockfish's UCI_Elo suggested for 5.0: its limited mode is a rough
  ruler). Engines are built in `~/tools/` (not in the repo).
  CCRL Blitz candidates near 3450: Seer 2.4.0, Marvin 6.3.0, Berserk 6.0,
  Igel 3.1.0.
- **Syzygy tablebases (Nov 3, owner's go; in progress):** Fathom (MIT,
  `src/fathom/`, copied unchanged) behind `src/syzygy.*`, native build
  only (the WebAssembly app has stubs: same size, no tables). UCI option
  `SyzygyPath`. Root: in the tables, play their move (distance-to-zero,
  so wins respect the fifty-move rule), no search. Search: win/draw/loss
  probe off the root right after a capture or pawn move with no castling
  rights; a result that decides the node is stored in the TT and returned.
  Scores: TB win = `TB_WIN` (MATE - 2 x MAX_PLY) - ply, above every eval,
  below every mate. With no tables, bench unchanged (2626846). Tables on
  the cloud machine: `~/syzygy/345` (3-5 men, 290 files, 939 MB, from
  `tablebase.lichess.ovh/tables/standard/3-4-5-{wdl,dtz}/`, sha256 checked;
  not in the repo). Checked: 300 random 3-5 man positions, root result
  and move agree with python-chess's own Syzygy reader (0 mismatches);
  in-search probes hit. With tables vs 5.2 without (cloud, 8+0.08, 4 at
  a time): stopped by the owner after 580 games, +155 -122 =303,
  **+32 +/- 28**, LOS 98.7%, LLR 1.86: it helps, as
  expected. **Kept** (an option; the release default is no tables). After that (owner):
  endgame eval scaling by material and by the fifty-move counter:
  **flat** (each alone and both together, 8,510 games, +2 Elo), switched
  off; see `FAILED_EXPERIMENTS.md`. **5.2 stays the best build** (bench
  2626846).
- **History pruning on 5.2 (Nov 4, `5bb015c`):** off the main line at
  depth <= 3 (`HIST_PRUNE_DEPTH`), a quiet move with history plus both
  continuation histories below -4000 per ply (`HIST_PRUNE_MARGIN`) is
  skipped once a move has been searched. Bench 2970089. vs 5.2 (8+0.08,
  4 at a time): stopped by the owner at 2,120 games, +548 -527 =1045,
  +3 +/- 9, LOS 78%, LLR -0.81 (flattish). **Owner: combine it with the
  two endgame scalings** (each flattish too) and test the three together
  vs 5.2: bench 2480606: **H0 after 886 games, -9 +/- 14**. All three
  switched off (`FAILED_EXPERIMENTS.md`); 5.2 stays the best build.
- **SPSA of 5.2's new values (Nov 4, owner: all 5 together, 2,000
  pairs):** `DOUBLE_EXT_MARGIN`, `DOUBLE_EXT_MAX`, `CAPT_LMR_BASE`,
  `CAPT_LMR_HISTORY`, `SINGULAR_MARGIN`; small steps for the small values
  (owner: no 3-vs-9 swings for `DOUBLE_EXT_MAX`): c_end 0.4 for it (about
  +/-1.7 at the start, +/-0.8 at the end with `--c-scale 2`), `--r-end
  0.005`, 4 workers, state in `~/spsa-52/` (resume with `~/spsa-52/run.sh`).
  **Done (2,000 pairs):** `SINGULAR_MARGIN` 19 -> 17.6, `DOUBLE_EXT_MARGIN`
  20 -> 21.3, `DOUBLE_EXT_MAX` 6 -> 6.1, `CAPT_LMR_BASE` 100 -> 110,
  `CAPT_LMR_HISTORY` 4000 -> 3867. Found then: `CAPT_LMR_BASE` was used
  as `/ 100` in whole plies, so 100-199 all meant one ply (the tuner moved
  a value that did nothing). **Fixed:** captures use their own table in
  hundredths (`LMR100`), rounded down after the offset; at 100 the bench
  is unchanged (2626846), 110 and 150 now differ. Candidate (owner: the
  values that really changed): 18 / 21 / 3867, `CAPT_LMR_BASE` stays 100;
  vs 5.2: -7 +/- 14 after 860 games, scrapped (`FAILED_EXPERIMENTS.md`).
  Then an SPSA of `CAPT_LMR_BASE` alone (`~/spsa-captbase/`, 1,000 pairs
  planned): stopped by the owner at about 440 pairs, still at 99.4 (from
  100). The 5.2 values look close to right; **5.2 stays the best build**.
- **Time by search effort (Nov 4, candidate):** nodes spent under each
  root move are counted; from depth 6 (`TM_NODE_DEPTH`) the soft time is
  also scaled by (150 - share of nodes on the best move) %
  (`TM_NODE_BASE` 150, `TM_NODE_MUL` 100): 90% on the best move (clear)
  -> 0.6x, 40% (contested) -> 1.1x. Motivated by the Smallbrain review (7
  of 17 mistakes fixed with more time). Bench unchanged (2626846). **H0
  after 2,804 games, +1 +/- 7**; switched off (`FAILED_EXPERIMENTS.md`).
- **Surprise clock (Nov 5, invented for the owner, candidate):** after
  each search the wrapper (`Searcher`) remembers the position after the
  PV's first two moves (our move and the expected reply). Next search: if
  the root is that position, the soft time is scaled by `TM_EXPECTED_PCT`
  (85: the last search already studied it and the table is full of it),
  otherwise by `TM_SURPRISE_PCT` (115). Checked with extreme values (30 /
  200): 0.2 s after the expected reply (still depth 14-15), 1.9 s after a
  surprise. Bench unchanged (2626846). **H0 after 824 games, -10 +/- 14**;
  switched off (`FAILED_EXPERIMENTS.md`).
- **Speed (Nov 5):** LTO on by default (`ENGINE_LTO`), about +2% nodes/s,
  same bench; PGO about the same (+2%), not adopted (would complicate the
  Windows build). Baseline for later tests: 5.2 rebuilt with LTO,
  `~/matches/engine2-5.2-lto` (from `84aceee`).
- **Threat-aware reductions (Nov 5, invented, candidate):** when the null
  move fails, the child's PV move (its refutation of the pass) is the
  threat; if it captures one of our pieces, moves of that piece get
  `THREAT_LMR` (1) ply less reduction, quiet or capture. Bench 2451392.
  **H0 after 3,836 games, +2 +/- 7**; switched off (`FAILED_EXPERIMENTS.md`).
- **Continuation correction history retried on 5.2 (Nov 5, owner's
  "come back to it with a new network"):** the cautious version (10% rate,
  16 cp limit, as `3072e9a`) ported onto 5.2 (`CORR_CONT_ON` in
  `search.h`); quiescence now records `ply_move_` for its children. Bench
  2405352. **H0 after 1,748 games, -3 +/- 10**; off again.
- **Engine 5.3 = ChessMcEngineFace 5.3** (owner renamed the engine; `id
  name ChessMcEngineFace 5.3`): 5.2 plus the "bumper build" (`f1161db`):
  endgame scaling (material 120 + fifty-move 200), threat-aware reductions
  (1), time by search effort (150 / 100), each flat alone. **vs 5.2 (LTO)
  H1 after 868 games**, +229 -180 =459 (52.8%), **+20 +/- 14** (cloud,
  8+0.08, 4 at a time). Left out: history pruning (with the scalings
  -9), continuation correction (-3), surprise clock (-10), tuned singular
  values (-7). Also released with it: Syzygy support (`SyzygyPath`, off
  by default) and LTO. **The new baseline**, bench **2656864**. Code only
  (the app stays on 4.0; the next app build will show the new name).
  **5.3 vs Smallbrain 7.0 (3454), 3-5 man tablebases for both** (10+0.1,
  8moves_v3, 4 at a time): stopped by the owner at 122 games, +22 -34 =66,
  **-34 +/- 41** (5.2 without tables had -17 +/- 21): still below 3454.
- **Engine 5.4 = ChessMcEngineFace 5.4:** 5.3 plus the second bumper build
  (`f4a0fea`): history pruning (`HIST_PRUNE_DEPTH` 3), continuation
  correction history (`CORR_CONT_ON`), stronger null move (`NULL_EVAL_DIV`
  200, max 3). Released early by the owner at 1,258 games; **final: vs 5.3
  H1 after 2,658 games, +669 -595 =1394 (51.4%), +10 +/- 8**, LOS 99.3%
  (cloud, 8+0.08, 4 at a time, old 1,000-opening file).
  **The new baseline**, bench **2822382**. Next: the root move list
  (written, in `git stash`: "root move list (not yet built)"), then SPRT
  on 8moves_v3.
- **TT buckets on 5.4 (Nov 5, rejected):** 5-entry,
  64-byte buckets with age-based replacement, commit `0ed486c` (reverted
  in `668ee12`; bench 2666511). At the normal 64 MB, 8+0.08: **H0 after
  754 games, -6 +/- 12** (the table never fills). With the table squeezed,
  both engines at **Hash 2 MB**, 8+0.08: **H1 after 480 games**, +93 -55
  =332 (54.0%), **+28 +/- 17**, LOS 99.9%. So buckets help once the table
  is full (long games, analysis, small Hash) and cost a little when it
  isn't. **Long time control at normal Hash (64 MB, 40+0.4, cloud): H0
  after 676 games**, +58 -66 =552, **-4 +/- 11**. Not adopted: at the
  time controls we test, 64 MB never fills enough. Worth keeping in mind
  only for analysis or very long games. **Both at Hash 16 MB, 8+0.08:**
  stopped by the owner at 1,960 games, +316 -288 =1356, **+5 +/- 8**, LLR
  -0.02. The gain follows how full the table is: +28 at 2 MB, +5 at 16 MB,
  -4 to -6 at 64 MB. Kept as an understanding result, not a candidate.
- **Openings for SPRTs (Nov 5, owner): Stockfish's 8moves_v3** from now
  on (`scripts/8moves_v3.epd`, 34,700 lines, made from
  `scripts/nnue/8moves_v3.uci`), in `match.sh`, `release_match.sh` and
  `spsa.py`. Every earlier test used `engine-1/test/openings.epd` (1,000
  random 6-ply starts, so long tests repeated each opening several times).
  The second bumper test started before the switch and stays on the old
  book.
- **Training run 7 (Nov 5, owner's laptop):** `train.py
  "C:\Users\conor\nnue-data\Training\*.bin" --out
  C:\Users\conor\nnue-nets\run7 --epochs 20`: 52 files, **394,989,080
  training positions** (run 6: 216M), 512 units, from scratch, CUDA, about
  33 min an epoch (~11 h). `net-20` became 5.5 (below).
- **Data run 8 (Nov 5, owner's laptop, during training run 7):** from 5.3
  (`C:\Users\conor\engine-5.3-datagen.exe`), 5,000 nodes, 8moves_v3 book,
  keep 4, into `C:\Users\conor\nnue-data\v8\v8_part-N.bin`, 20M each,
  **seeds from 14001** (resume with a new block).
- **Re-measurement (Nov 6, cloud, 800 games each, 8moves_v3):** 5.4 vs
  5.0 **+23 +/- 13** (the recorded steps add up to +76); step by step
  5.1 +10, 5.2 +4, 5.3 +3, 5.4 +7 (each +/- 13). The early-stopped SPRTs
  (5.2, 5.3) overstated. Removing groups of three of 5.2-5.4's changes
  from 5.4 cost -7, -16 and -7: no harmful change found, all kept
  (`CHANGELOG.md`). **Rule from now on: extend an accepted SPRT to a fixed
  800+ games (`release_match.sh extend`) before recording its Elo.**
- **Engine 5.5 = ChessMcEngineFace 5.5:** 5.4's code with training run 7's
  `net-20` (395M positions, 20 epochs, 512 units) as
  `nets/engine-5.5.nnue`. vs 5.4: H1 after 388 games (+42 +/- 21), extended
  to 800: +181 -105 =514, **+33 +/- 14** (`release-matches/net20/`).
  **The new baseline**, bench **2808189**. `build_wasm.sh` embeds the 5.5
  network (app not rebuilt). Next: data run 8 (from 5.3) for training run
  8; the root move list (in `git stash`).
- **5.5 vs real engines (Nov 6, cloud, 10+0.1, 8moves_v3, SPRT -10/+10,
  4 at a time, 1 thread, Hash 64, adjudication, no tablebases):** vs
  **Smallbrain 7.0** (1 CPU, CCRL Blitz 3454 +/- 8 on the all-versions
  list, `rating_list_all.html`; the main list shows only its 8CPU entry,
  3574): **H1 after 156 games**, +47 -23 =86 (57.7%), **+54 +/- 40**. vs
  **Tucano 12.00** (3489 +/- 10; `make avx2`, network `tucano_nn03.bin`
  from github.com/alcides-schulz/TucanoNets): **H0 after 254 games**, +41
  -58 =155 (46.7%), **-23 +/- 24**. Together: **5.5 is about 3475 (+/- 20)
  on CCRL Blitz** (5.2: about 3420-3440). Engines built in `~/tools/`.
  Next target: Tucano. Other 1-CPU engines near 3500: Carp 3.0.1 (3525,
  Rust), Lambergar 1.5 (3506, Zig), Endspiel 2.0.0 (3504).
- **1,024-unit run, net-9 vs 5.5 (Nov 7, benchmark only):** owner's
  mid-run network, engine built with `-DENGINE_NNUE_HIDDEN=1024
  -DENGINE_NET=<net>` (separate `build-1024/`), bench 2289437. Speed
  (best of 5 bench, twice): 0.79-0.84x 5.5's nodes/s. **H0 after 352
  games**, +52 -78 =222 (46.3%), **-26 +/- 19** (cloud, 8+0.08, 4 at a time).
- **1,024-unit run, net-20 vs 5.5 (Nov 7): H1 after 804 games**, +166
  -119 =519 (52.9%), **+20 +/- 14**, LOS 99.8%, pentanomial [8, 78, 188,
  115, 13] (cloud, 8+0.08, 4 at a time, 64 MB, 8moves_v3). Bench 2435717,
  about 0.8x 5.5's nodes/s. **Candidate for the next version**: network
  in `nets/candidate-1024-net20.nnue`; build with `-DENGINE_NNUE_HIDDEN=1024
  -DENGINE_NET=nets/candidate-1024-net20.nnue` (fresh build folder). Not
  yet the default (accumulator.h, CMakeLists.txt, build_wasm.sh, the
  ENGINE_NAME are unchanged). **Released as 5.6** (below).
- **Engine 5.6 = ChessMcEngineFace 5.6:** 5.5's code with run 8's net-20,
  **1,024 hidden units** (`nets/engine-5.6.nnue`; `NNUE_HIDDEN` now 1024 by
  default). vs 5.5: **H1 after 804 games, +20 +/- 14**. **The new
  baseline**, bench **2435717**. Train with `--hidden 1024` (train.py's
  default is still 512). After pulling, delete `build/`: `ENGINE_NET` is a
  CMake cache setting, so an old build folder keeps the old network (and a
  512 net no longer loads in a 1024 build). Run 9 (the owner's laptop):
  same as run 8 but a different `--wdl`, to compare against run 8's net-20.
- **5.7 candidate (Nov 8, owner):** 5.6 + late move pruning to depth 5
  (`LMP_DEPTH` 3 -> 5: 0 +/- 10 over 1,200 games on 5.5) + futility
  pruning to depth 6 (`FUT_DEPTH` 3 -> 6: +7 +/- 9 at 1,590 games, final
  H0 +1 +/- 7 at 2,490, on 5.5), **with run 9's net-20** (`--wdl 0.4`,
  +15 +/- 21 over run 8's at 40+0.4 after 398 games; -2 +/- 10 at
  8+0.08). The net is on the owner's laptop only
  (`C:\Users\conor\nnue-nets\run9\net-20.nnue`); the repo default is
  still 5.6's. Bench with run 9's net **2285231** (with 5.6's net
  2205221). Owner tests it against 5.6 at 40+0.4 on the laptop.
- **Engine 5.7 = ChessMcEngineFace 5.7:** the candidate above, released.
  vs 5.6 (owner's laptop, 8+0.08, 8moves_v3): **H1 after 1,502 games**,
  +330 -271 =901 (52.0%), **+14 +/- 11**. **The new baseline**, bench
  **2285231**, net `nets/engine-5.7.nnue`. App not rebuilt. Owner may
  confirm at a longer time control. Delete `build/` after pulling (the
  network path is a CMake cache setting).
- **5.7 vs Tucano 12.00 (Nov 8, cloud, 10+0.1, 8moves_v3, SPRT -10/+10,
  4 at a time, 1 thread, Hash 64, adjudication, no tablebases; same
  conditions as 5.5's test):** **H1 after 382 games**, +90 -68 =224
  (52.9%), **+20 +/- 22**, LOS 96%. Tucano 12.00 is 3489 +/- 10 on CCRL
  Blitz (5.5 was -23 +/- 24 against it), so **5.7 is about 3500-3510**.
  Tucano built from its `12.00` tag (`make avx2`, `tucano_nn03.bin` from
  TucanoNets) in `~/tools/tucano-run/`. Extended to 1,000 games (618
  more, fixed length): **+242 -178 =580 (53.2%), +22 +/- 13** in total.
- **Engine 6.0 = ChessMcEngineFace 6.0** (Nov 9, owner): 5.7 renamed,
  since it is clearly above Tucano (+22 +/- 13 over 1,000 games, about
  **3510 on CCRL Blitz**). Same code and network (now
  `nets/engine-6.0.nnue`), bench **2285231**. **The new baseline.**
  Delete `build/` after pulling. **App rebuilt with 6.0** (see Phone
  app below).
- **6.0 vs Berserk 8 (Nov 9, CCRL Blitz 3553 +/- 14; same conditions as
  Tucano):** **H0 after 134 games**, +15 -42 =77 (39.9%), **-71 +/- 41**:
  about 3480 by itself; with Tucano, 6.0 is about **3500** on CCRL Blitz.
  Berserk built from its `8` tag in `~/tools/berserk-run/` with AVX2 flags
  by hand (the default `-march=native` build segfaults on this machine's
  AVX-512 CPU); its default MoveOverhead (300 ms) kept. Next targets near
  3500-3525: Endspiel 2.0.0 (3504), Lambergar 1.5 (3506), Carp 3.0.1
  (3525).
- **Gentle "improving" on 6.0 (Nov 9, `25aa38b`):** improving = static
  eval above the one two plies earlier; reverse futility margin 45 cp
  smaller when improving (`IMPROVING_RFP`), late quiets (6th on) at
  non-PV nodes one ply more reduction when not improving
  (`IMPROVING_LMR`, `IMPROVING_LMR_MOVE`). Bench 1932053 (6.0: 2285231).
  vs 6.0 (cloud, 8+0.08): **stopped by the owner at 3,078 games, +494
  -445 =2139, +6 +/- 7, LOS 95%** (peaked at +18 at 700 games). Counted
  as a small gain and **kept as the base** for the next changes.
- **TT score refines the eval (Nov 9, on top of improving, candidate):**
  where the table's bound says its score is more accurate than the
  static eval (exact; lower bound above it; upper bound below it), that
  score replaces the static eval in reverse futility, null move and
  futility (`TT_EVAL_REFINE`); "improving" and correction history keep
  the static eval. Bench 1994733 (7% fewer nodes than improving at depth
  16). vs improving: **H0 after 202 games, -47 +/- 25**; switched off
  (`TT_EVAL_REFINE` 0, bench 1932053; `FAILED_EXPERIMENTS.md`) Careful retry
  (reverse futility and null move only, raising only from entries within
  2 plies of the node's depth): **H0 after 484 games, -13 +/- 15**; off.
- **Deeper null move for deep nodes (Nov 9, `fc13471`, on 6.0 +
  improving):** one more ply of null-move reduction from depth 10
  (`NULL_DEEP_START`), another every 4 plies after (`NULL_DEEP_DIV`);
  depths 3-9 unchanged. Bench **1887286**; 17% fewer nodes at depth 16.
  vs 6.0 + improving (cloud, 8+0.08): **H1 after 1,032 games**, +174 -131
  =727 (52.1%), **+14 +/- 11**, LOS 99.5%. At 8+0.08 the root reaches a
  median depth of 14, so the rule only touches the top few plies: it
  should matter more at longer time controls.
- **6.1 candidate:** 6.0 + gentle improving (+6 +/- 7) + deeper null move
  (+14 +/- 11), commit `fc13471`, bench 1887286, `~/matches/engine2-6.1cand`.
  ENGINE_NAME unchanged; the owner starts the test against 6.0.
  **Confirmed vs 6.0** (cloud, 8+0.08): **H1 after 1,126 games**, +174
  -132 =820 (51.9%), **+13 +/- 10**, LOS 99.4% (it stood at +1 after 560
  games). Ready to release as 6.1 when the owner says.
- **Engine 6.1 = ChessMcEngineFace 6.1** (Nov 9): the candidate above,
  released. **The new baseline**, bench **1887286**, network unchanged
  (`nets/engine-6.0.nnue`). App not rebuilt. Next from the Berserk list:
  recapture extension, history extension of the TT move, check extension
  only below depth 7; and a data run at 10,000-20,000 nodes per position.
- **Later (owner, Nov 3): submit to CCRL.** No upload: publish a release
  (GitHub release with a Windows `.exe` and source) and ask on the CCRL /
  TalkChess forums for testing. Their Blitz conditions (UCI, Hash 128/256,
  no own book, no learning) already fit. Before releasing: add a licence
  file (none yet, so "all rights reserved"; MIT or GPL-3.0 for "open
  source"), credit the `8moves_v3` book (from Stockfish's books repo,
  used for datagen openings), short release notes. Originality check
  (Nov 3): code written here (ported from Engine 1.6), magics generated
  at startup, the network trained by our trainer on our self-play data
  only, standard public search ideas; no copied engine code found. Be
  open that much of the code was written with Claude if asked.
- **Continuation correction history (after 4.0):** a fourth correction
  table keyed by the last two moves. At the non-pawn settings (`d8657e6`)
  -31 +/- 32 after 180 games, stopped (FAILED_EXPERIMENTS). Cautious
  (`3072e9a`: 10% rate, own 16 cp limit, bench 2841857) vs 4.0: stopped by
  the owner at 180 games, +57 -45 =78, +23 +/- 34, LOS 91%, to tune it:
  SPSA of `CORR_CONT_RATE` and `CORR_CONT_LIMIT_CP` (1,500 pairs, `--r-end
  0.005 --c-scale 2`, `~/spsa-cont/`), then an SPRT of the tuned build vs
  4.0. Tuned (10% / 18 cp, `e899aa8`) vs 4.0: **H0 after 1,646 games**,
  -3 +/- 10 (FAILED_EXPERIMENTS). Not kept: **4.0 stays the best build.**
  The cautious version resumed: exactly even at 800 games (0 +/- 15).
  **Owner: a good candidate to come back to** (longer time control, new
  network, or a coarser key).
- **Keep going (owner's rule, Dec 2026):** when an experiment fails (H0,
  or killed as flat), log it, switch it off, push, and start the next
  idea straight away without asking.
- **Releasing from helper sessions (owner's rule, Dec 2026):** any
  session (including the `chess-swarm` helpers) may push a new version to
  `claude/clever-hamilton-9d52iy` when its SPRT passes, but only against
  the latest version there: fetch before each SPRT and before pushing. A
  pass against an older version must be merged onto the newest version
  and pass an SPRT against it too. Never force-push. Every 2 hours the
  main session checks that all tests are still running and restarts any
  that stopped.
- **Version numbering (owner's rule, Oct 2026):** a new major version
  each time a hundred mark on Stockfish's scale is passed: **4.0** for the
  first version stronger than 3100, 5.0 at 3200, and so on (3.0 was the
  first above 3000). "Stronger" means H1 in `scripts/strength_match.sh
  <engine> <X00>` (Stockfish 18 at `UCI_Elo` X00, SPRT -10/+10, 10+0.1,
  `8moves_v3`). Changes that beat the previous version by SPRT in between
  get minor numbers (3.3, 3.4, ...).
- **Phone app: ChessMcEngineFace 8.15** (Dec 24; WebAssembly rebuilt from
  8.15 plus the `MultiPV` option, Android `versionCode` 13 / `versionName`
  "8.15"). `node scripts/wasm_bench.mjs`: 907235, the native bench. The app
  now only offers the current engine (owner: no old ones; Engine 1.6 is gone
  from the app and the repo) and its analysis shows 1 to 5 lines, 3 by default. After
  each engine release run `scripts/build_wasm.sh`; a test in `engine-1`
  fails until then.
  APK: `npm run sync`, then `./gradlew --max-workers=1 :app:assembleDebug`
  (plain `assembleDebug` also packages Capacitor's own library, more
  downloads for Maven Central to answer 429), 11.1 MB, signed with
  `keys/debug.keystore` (SHA-256 `45c53a1f...a36bb`).
- Before: **Phone app: ChessMcEngineFace 8.3** (Dec 6; WebAssembly rebuilt from
  8.3, Android `versionCode` 11 / `versionName` "8.3"). `node
  scripts/wasm_bench.mjs`: 990463, the native bench. APK built in the cloud
  with `npm run sync` then `./gradlew --max-workers=1 assembleDebug`
  (Android SDK 36 installed into the session), 11.0 MB (the 1,536-unit
  net), signed with `keys/debug.keystore` (SHA-256 `45c53a1f...a36bb`, the
  installed app's key); checked in Chromium at phone size (labels
  "ChessMcEngineFace 8.3", no console errors).
- Before: **Phone app: ChessMcEngineFace 7.2** (Nov 20; WebAssembly rebuilt from
  7.2, Android `versionCode` 10 / `versionName` "7.2"). `node
  scripts/wasm_bench.mjs`: 1224793, the native bench. APK built with
  `npm run apk` (one Maven Central 429 on the first try, then fine with
  `./gradlew --max-workers=1 assembleDebug`), 5.6 MB, signed with
  `keys/debug.keystore` (SHA-256 `45c53a1f...a36bb`); checked in Chromium
  at phone size (labels "ChessMcEngineFace 7.2", engine opened 1. c4, no
  console errors) and sent to the owner.
- Before: **Phone app: ChessMcEngineFace 6.0** (Nov 9; WebAssembly rebuilt from
  6.0, Android `versionCode` 9 / `versionName` "6.0"). `node
  scripts/wasm_bench.mjs`: 2285231, the native bench. APK built with
  `npm run apk` (`--max-workers=1`), 5.6 MB, signed with the repo's
  `keys/debug.keystore` (SHA-256 `45c53a1f...a36bb`). Before: 5.0,
  `versionCode` 8.
- Earlier: **Engine 4.0** in the app (WebAssembly rebuilt from 4.0, skipping 3.1
  to 3.4; Android `versionCode` 7 / `versionName` "4.0"). `node
  scripts/wasm_bench.mjs`: 3027103, the native bench. Checked in Chromium
  at phone size: labels "Engine 4.0", a game (the engine opened 1. e4),
  the analysis board at depth 18 in 5 s (the 512-unit network is slower
  than 3.0's), no console errors; engine-1 tests pass (113). Before:
  3.0, `versionCode` 6. APKs are built
  with `npm run apk` in the cloud session whose machine holds the debug
  signing key of the installed app (an APK signed with another machine's
  key won't install over it).
- For fun, 2.5 vs Engine 1.6 (cloud, 8+0.08, 200 games, adjudication):
  +192 -3 =5 (97.3%), about **+620 Elo (+/- 157)** (2.0 had +372 over 1.6).
- **Tests:** `ctest --test-dir build`, 7 suites (perft, position, SEE,
  move picker, NNUE, search, UCI), a few seconds. **Bench signature: 2808189** (`build/engine2 bench`, with the
  built-in network; 5.4 was 2822382; 5.3 was 2656864; 5.2 was 2626846; 5.1 was 2607254; 5.0 was 2795181; 4.6 was 3078714; 3.2 was 2608402; 3.1 was 2851725; 3.0 was 3044298; 2.10 was 1962997; 2.9 was 3300701; 2.8 was 2933981; 2.7 was 2870078; 2.6 and 2.5 were 3183003; 2.4 was 3116434, 2.3 3601124, 2.2 6533990, 2.1 9557353, 2.0 9559579).
  The tests use the hand-written evaluation (no network loaded), except the NNUE test, which loads the built-in one; the same on Linux/gcc and Windows/MinGW.
- **Owner's laptop:** Windows, gcc (WinLibs), CMake, Ninja, AVX2 CPU; builds
  and passes the tests; about 3.1M nodes/s on bench. Has fastchess
  (prebuilt Windows release, `C:\Users\conor\fastchess-bin\...`) and runs
  SPRTs at 12 games at a time, about 4x the cloud's rate: good for long
  tests. Cute Chess is set up for Engine 1.6 and not yet for Engine 2.
- **Repository:** `engine-1/` (JavaScript, frozen at 1.6, the phone app) and
  `engine-2/` (C++), built and run separately.

## Setting up a new session

```sh
cd engine-2
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build
ctest --test-dir build
./build/engine2 bench            # must print the signature above until a search change

# fastchess, for matches (not in the repo)
git clone https://github.com/Disservin/fastchess ~/tools/fastchess && make -C ~/tools/fastchess -j4
```

The cloud machine has 4 cores. Matches use 3 (`concurrency 3`); keep the
fourth free and **don't compile or run anything heavy during a match**: a
build stole CPU from a game once and caused a time loss.

## Testing a change

- **Behavior-preserving changes** (speed work, refactors): the bench node
  count must not change. Then check speed with `bench` (best of a few runs,
  nothing else running).
- **Everything else:** SPRT against the previous build:
  `SPRT=1 scripts/match.sh build/engine2 ~/matches/engine2-before 20000 8+0.08`
  (copy the old binary first). Bounds 0 / 10 Elo, as Engine 1 used. Accept
  only on "H1 accepted"; record rejections in `FAILED_EXPERIMENTS.md`.
  Since Oct 2026 `match.sh` adjudicates decided games (resign at 6+ pawns
  for 3 moves with both engines agreeing, draw within 0.2 pawns for 8
  moves after move 34), about 20-30% less time per game; `ADJUDICATE=0`
  turns it off. Tests before that played every game out. Release matches
  (`release_match.sh`) still play every game out.
- Keep a copy of each accepted build in `~/matches/` (outside the repo) as
  the next baseline.
- **Release matches:** `scripts/release_match.sh start <name> <new commit>
  <old commit>` (run detached with `setsid nohup ... &`), then `status`,
  `checkpoint` (copies the state to `release-matches/<name>/`; commit and
  push it now and then) and `resume` after any interruption, even on a fresh
  machine.

## How the owner works (follow these)

Carried over from Engine 1:
- The owner is a strong chess player. They like short status updates, chess
  explanations of what the engine does, and honest reads of noisy results
  (early leads fade).
- **The only goal is beating the current best version, by SPRT.**
- **The owner starts the final full test of a release candidate** against
  the previous version: get the candidate ready (tested, committed, pushed),
  then stop and tell them.
- Every rejected change goes in `FAILED_EXPERIMENTS.md`: what changed, the
  commit, the results, a prior rating out of 10 and why it failed.
- Work on the session's assigned branch and push there; the owner asks for
  pull requests.
- The owner follows from a phone; the laptop is for Cute Chess and Windows
  builds. Give PowerShell commands one per line, from the right folder.
- **Keep the session awake during matches:** the session sleeps after the
  turn ends unless a tracked background task runs, and that kills detached
  matches. Start the match detached (`nohup ... &`) and run a watcher beside
  it: a Bash `run_in_background` loop that waits for "Finished match" in the
  log (fastchess writes "H1 was accepted" / "H0 was accepted", not
  "H1 accepted": a watcher matching the latter missed a verdict once). Tracked tasks stop after 2 hours, so plan tests to
  decide within that.

## Plan after 2.0, in order

Each item is one or more SPRT-tested changes.

1. **Speed: done as 2.1** (+37 Elo) (+28% nodes/s; see `CHANGELOG.md` for what was
   done and what didn't help). Where the time goes now (callgrind,
   `valgrind --tool=callgrind ./engine2 bench 8` on a `-g` Release build):
   evaluation ~25%, move picking ~9%, ordering scores ~8%, move generation
   ~8% (mostly in quiescence), make/unmake ~8%. Wall-time comparisons are
   noisy on the shared cloud machine (+/-10%): alternate the builds and
   compare medians.
2. **Static exchange evaluation (SEE): done as 2.2** (+19 Elo). In steps,
   each tested on its own:
   1. `Position::see_ge` (swap algorithm; pins ignored; knight = bishop =
      325), checked by `tests/see_test.cpp` against hand-worked exchanges
      and a slow recursive reference on every move of random playouts.
      **Done**; no search change.
   2. Quiescence skips captures with `!see_ge(move, 0)` instead of the
      pawn-guard rule (`9e12201`, bench 9022406). **Flat**: -1 +/- 17 at
      800 games vs 2.1, stopped (see `FAILED_EXPERIMENTS.md`). Kept as the
      base of the next steps.
   3. Ordering: captures losing by SEE after the quiet moves (`727f270`,
      bench 8856674). vs step 2 on the laptop: +7 +/- 13 at 1,578 games,
      LLR 0.42, still running.
   4. SEE pruning in the main search: non-PV, depth <= 6, skip quiets losing
      more than 25*depth^2 and captures losing more than 100*depth
      (`9feb847`, bench 6533990). vs step 3 (cloud): +177 -149 =214 at
      540 games, Elo +18 +/- 21, LLR 1.18, stopped to free the cores.
   The package vs 2.1 is the 2.2 release match (laptop, H1 at 1,366
   games). Version plan: 2.3 = further SEE enhancements (e.g. item 11);
   LMR, IIR and the rest get later numbers.

Outstanding, in priority order (owner's ranking, Oct 2026). Each its own
SPRT against the best build at the time:

3. **Logarithmic LMR**: 1.6's parked steeper version (Engine 1's
   `FAILED_EXPERIMENTS.md`): 1 + ln(depth) ln(move) / 1.75 from the third
   move, one ply less on the PV and for killers, one more for zero
   history, never at the root.
   - On 2.2 alone (vs 2.2, cloud, 2 games at a time): +888 -818 =1054 at
     2,760 games, Elo +9 +/- 9, LLR 1.66, **stopped** by the owner as
     slow to decide (a small gain, not a rejection).
   - On 2.2 + IIR, vs 2.2 + IIR: 680 games, -4 +/- 19, LLR -0.99,
     stopped as flat (see `FAILED_EXPERIMENTS.md`).
   - **Mild version accepted by the owner** (divisor 2.0, no zero-history
     rule): vs 2.2 + IIR, 2,180 games, +9 +/- 10, LOS 96%, LLR 1.54 (no
     formal H1; see `CHANGELOG.md`). On this branch on top of IIR. **2.2 +
     IIR + mild LMR (bench 3601124) is now the best build** and the
     baseline for the next tests. Not yet released.
4. **Internal iterative reduction: accepted** (+28 +/- 17 vs 2.2 over 776
   games, see `CHANGELOG.md`). Depth >= 4 with no TT move (not at the
   root) searches a ply shallower. On this branch on top of 2.2; **bench
   5320123** is now the signature of the best build, and the next tests'
   baseline. Not yet released. (Superseded: see item 3.)
5. **Stronger null move**, built on 2.2 + IIR (not committed yet):
   - 3 + depth/3 (+1 per 200 cp above beta, at most 3): more nodes (bench
     6119429), -11 +/- 31 at 260 games, stopped (`FAILED_EXPERIMENTS.md`).
   - 3 + depth/4 with the null search at least 1 ply: bench 4090339, -70
     +/- 64 at 40 games, stopped (too shallow a check from depth 4 to 7).
   - v3, 1.6's reduction (2, 3 from depth 7) plus one per 200 cp the
     static eval is above beta, at most 3:
     `(depth >= 7 ? 3 : 2) + std::min((static_eval - beta) / 200, 3)`.
     On 2.2 + IIR, bench 5485422. **Paused** by the owner at 40 games
     (+16 -13 =11, +26 +/- 71), not rejected.
   - v3 on the best build (2.2 + IIR + mild LMR): 980 games, -0 +/- 15,
     stopped and taken out. **No gain in three tries**; retry after the
     transposition-table work (`FAILED_EXPERIMENTS.md`).
6. **Transposition table**, in separate steps:
   1. **Quiescence uses the table** (it didn't): probe it, cut off on any
      matching entry off the main line, try its move first; store results
      at depth 0. Alone, on the best build (bench 3329263): 700 games,
      +222 -216 =262, +3 +/- 18, LOS 63%, stopped as flat: with one entry
      per slot, quiescence entries rarely survive to be found again.
   2. **Buckets**, tested together with step 1: 5 entries per bucket, one
      64-byte cache line (alignas(64)); each entry records the search that
      last wrote or found it (`age`); a new position replaces an empty
      entry, else the one with the lowest depth minus 8 per search of age.
      Quiescence stores only over empty, quiescence or stale entries. Bench
      **3139756** (13% fewer nodes than 3601124), about 5% fewer nodes/s
      (memory), bench 8% faster overall (median of 6 alternating runs).
      (A 4-entry, 48-byte bucket straddled cache lines: 13% fewer
      nodes/s, no faster.) Steps 1 + 2 vs the best build:
      - 8+0.08 (owner's laptop, 12 at a time): 1,204 games, +366 -377
        =461, Elo -3 +/- 15, LOS 34%, LLR -1.37; stopped as flat (the 64 MB
        table hardly fills at this speed, and the probes cost ~5% speed).
      - 40+0.4 (laptop): 1,076 games, +317 -293 =466, Elo +8 +/- 14, LOS
        86%, LLR 0.53; stopped. Probably a small gain at longer time
        controls (the table fills), unproven.
      - In a "2.4 bundle" with continuation history, vs 2.3 at 40+0.4:
        +4 +/- 19 over 638 games. **Parked until after NNUE**
        (`FAILED_EXPERIMENTS.md`); code in `31fddc5`, `d2d1303`.
   3. Store the static evaluation, and reuse it instead of re-evaluating.
7. **"Improving" flag** (static eval better than two plies ago): tried
   twice on 2.10, both lost (in the pruning rules -12 +/- 15, H0; in late
   move reductions -17 +/- 28, stopped). See `FAILED_EXPERIMENTS.md`.
8. **Continuation history**: **in 3.1** (16-bit table, with the tuned
   values, +15 over 3.0 at 20+0.2). Next: **history pruning** of quiet
   moves with very bad history at low depth.
9. **Singular extensions**: **in 3.0**.
10. **Razoring, ProbCut**: small gains, later.
11. **SEE with tuned piece values** (owner's parked idea): phase-blended
    material from the evaluation instead of 100/325/325/500/900; the tuned
    middlegame values rate a queen above two rooks.
12. **Lazy SMP (threads)**: **built and parked** (owner's call, Oct 30:
    "keep this in the back pocket", not a version improvement). Code in
    commit `8abc9f3` on `claude/loving-ramanujan-lewlp6` (taken out again
    right after): a `Threads` UCI option; helper workers search the same
    position on their own copies with their own history, sharing the TT,
    until the main search is done; info lines sum every thread's nodes.
    One thread is unchanged (bench 3027103). Start position, 4 s: 1.9M,
    3.9M, 7.2M nodes/s at 1, 2, 4 threads; a 300-search stress test and a
    UCI test check passed. **2 threads vs 4.0 at 1** (cloud, 8+0.08, 2
    games at a time): stopped by the owner at 120 games, +48 -14 =58,
    **+101 +/- 38 Elo**, LOS 100%, LLR 1.52. Strength ratings against
    Stockfish stay 1 thread each (`strength_match.sh` sets Stockfish's
    Threads=1). For the phone app it would also need a threaded
    WebAssembly build and cross-origin isolation in the WebView.

**NNUE (started Oct 2026).** Plan: self-play data from Engine 2 (cloud,
and the owner's laptop when free), a PyTorch trainer on the owner's laptop
GPU (NVIDIA RTX A2000 8 GB, CUDA; Python 3.12 and PyTorch 2.11+cu128
installed and checked; 16 GB RAM, so the trainer streams data from disk),
then NNUE inference in the engine, checked against the trainer, and an
SPRT against the best build. Network to start with: 768 inputs (piece x
square, per side) -> 128 hidden per side -> 1.
1. **Data:** `engine2 datagen` (`src/datagen.h` for the 32-byte format;
   reader `scripts/nnue/data.py`). First run: 2.3's search plus datagen
   (`~/nnue-data/engine2-2.3-datagen`, bench 3601124), 4 processes, 5,000
   nodes a move, writing `~/nnue-data/part-1..4.bin`, 12.5M positions each
   (50M, 1.6 GB; the owner cut it from 100M), about 6M positions an hour
   in all. Survived a container restart at ~03:10 UTC (26.75M saved, no
   partial records); restarted with new seeds. **Resume with a new seed**
   (a reused seed replays the same games); used: 1001-4, 2001-4, 3001-4.
   **Done 20 Oct ~09:00 UTC: 50,000,150 positions (1.6 GB)** in
   `~/nnue-data/part-1..4.bin` (cloud; gone if the machine is reset, so
   copy it off before relying on it). Checked: White wins 37.0%, draws
   31.0%, Black wins 32.0%, mean score +31, all four parts alike; 93.8%
   of positions distinct (only 41k seen 10+ times). Moving data to the
   laptop: compressed chunks sent to the owner, or generate there.
2. **Trainer: done**, `scripts/nnue/train.py` (PyTorch; memory-mapped
   data, so the 16 GB laptop copes; GPU if present; checkpoint and
   `net-<epoch>.nnue` every epoch, `--resume` to continue). Target: 75%
   sigmoid(score / 400) + 25% game result (`--wdl`). Adam 1e-3, cosine
   to 1e-4, batch 16384. On the cloud CPU ~65k positions/s.
3. **Inference in the engine: done**, `src/nnue.h/.cpp`: integer (first
   layer x255 in 16-bit accumulators, output x64), hidden layer
   recomputed per evaluation for now (incremental updates later: a speed
   gain once a net is worth keeping). Loaded with the UCI option
   `EvalFile` or `engine2 eval <net>`; no network = the hand-written
   evaluation, bench unchanged (3601124). With a net about 8% fewer
   nodes/s. `scripts/nnue/check_net.py` compares engine and trainer:
   mean 2.9 cp apart, max 14 (rounding).
   End-to-end test: a 30-second CPU net (2M positions) played 20 clean
   games vs 2.3 (lost 1.5-18.5, as expected from so little training).
4. **Training run on the laptop GPU** (RTX A2000): ~197k positions/s,
   ~252 s an epoch on the 49.5M training positions, 20 epochs planned.
   Epoch 3: train loss 0.00804, validation 0.00824. `check_net.py`: engine
   within 6.2 cp of the trainer on average (max 29, ~1% of the eval
   spread: rounding; the check's fixed thresholds are too tight for
   stronger nets and should become relative).
5. **First SPRT: 2.3 + net-3 vs 2.3** (cloud, 8+0.08, 4 at a time,
   adjudication): **H1 accepted after 234 games, +147 -35 =52 (73.9%),
   +181 Elo (+/- 42)**, LOS 100%, no time losses. With the network the
   search reaches a given depth on ~2.6x the nodes (pruning margins tuned
   for the old evaluation's scale): retuning them is a likely further gain.
   **Released as 2.4** with net-3 built in (owner's call, without waiting
   for the 20-epoch net).
6. **net-20** (the run's last epoch: train 0.00760, validation 0.00793;
   `check_net.py` 5.8 cp mean): **2.4 + net-20 vs 2.4: H1 after 332
   games, +156 -81 =95 (61.3%), +80 Elo (+/- 30)**, LOS 100%, no time
   losses (cloud, 8+0.08, 4 at a time, adjudication). **Released as
   2.5** (net-20 built in). Train/validation gap widened (0.0002 ->
   0.0003): the next net needs more data more than more epochs. Next: the later epochs of the laptop run vs
   2.4 (`EvalFile` = the candidate net), incremental accumulator updates
   (speed), retuning the pruning margins for the network's scale, then
   bigger nets and more data (generated with 2.4, so better labels).
7. **Incremental accumulator updates + vectorized output layer** (pure
   speed, same evaluations, bench unchanged at 3183003): bench 1.14M ->
   1.46M nodes/s; the profile showed the scalar output layer, not the
   from-scratch accumulators, was most of the NNUE's cost. **vs 2.5: H1
   after 242 games, +106 -37 =99 (64.3%), +102 Elo (+/- 32)** (cloud,
   8+0.08, 4 at a time, adjudication). **Released as 2.6.** The profile
   now puts move ordering on top (`pick_next` + `score_moves` ~22%):
   staged move generation is the next speed job.
8. **Staged move generation + lazy gives_check** (`src/movepick.h`;
   commit `2d5f3b4`, bench 2870078): the hash move before any generation,
   then good captures, quiets, bad captures; gives_check only when a
   pruning rule needs it. ~7% fewer instructions per node; ties between
   equal scores now come out in generation order, so the search differs.
   **vs 2.6: H1 after 1,186 games, +381 -313 =492 (52.9%), +20 Elo
   (+/- 14)** (cloud, 8+0.08, 4 at a time, adjudication). **Released as
   2.7.** Picking the next quiet (selection over long lists) is still ~12%. Next for strength: more
9. **Data run 2 (Oct 20, 22:24 UTC):** 100M positions from **2.7** (commit
   `5ba42d6`: random opening of 6-11 plies instead of 8), 5,000 nodes a
   move, 4 cores, ~4M positions an hour (~25 h). Writing
   `~/nnue-data/v2/part-1..4.bin` (25M each, logs beside them), seeds
   **5001-5004** (resume with new seeds, e.g. 6001-6004). Binary
   `~/engines/engine2-2.7-datagen`. **Training queued on the cloud CPU**
   (the laptop is away; data stays put, nets are small enough for git):
   `~/nnue-nets/run2/queue.sh` (detached, log `queue.log`) waits for the
   datagen, checks all four parts reached 25M, then trains **A-new** (new
   100M only) and **B-mix** (new 100M + old 50M), 20 epochs each, ~65k
   positions/s: ~9 h + ~13 h. Restartable (resumes from checkpoints). Then
   SPRT A vs B, the winner vs 2.7. 256 hidden units later (engine change).
   **Datagen done 21 Oct 23:38 UTC: 100,000,067 positions** (3.2 GB),
   ~3.9M an hour. Sample of 1M per part: White wins 32%, draws 35%, Black
   wins 32%, White to move 50.0%, mean score about 0 (the old set: 37/31/32,
   +31). Training A started 23:38, ~88k positions/s (19 min an epoch). A
   container restart at ~03:40 on 22 Oct stopped it in epoch 14; the queue
   was restarted and resumed from the epoch-13 checkpoint. **A done 05:23:
   validation 0.00909 (epoch 1) -> 0.00837 (epoch 20)**; net-20 loads and
   evaluates sensibly. B-mix started 05:23 (~8 h); another container
   restart (~09:30) resumed it from epoch 10. **B done 13:18: validation
   0.00813** (its validation set includes old-data positions, so not
   comparable with A's). Built with `-DENGINE_NET=<net>`:
   `~/engines/engine2-2.7-{A-new,B-mix}` (bench 2801732 / 2933981).
   **B-mix vs A-new: H1 after 1,734 games, +579 -498 =657 (52.3%), +16 Elo
   (+/- 12)**: keeping the old 2.3 data helps (owner had asked whether to
   drop it). **B-mix vs 2.7: H1 after 242 games, +116 -45 =81 (64.7%),
   +105 Elo (+/- 33)** (cloud, 8+0.08, 4 at a time, adjudication). Release
   candidate, **released as 2.8** (`nets/engine-2.8.nnue`). Data stays in
   `~/nnue-data/` (old 50M) and `~/nnue-data/v2/` (new 100M) on this cloud
   machine only. Next ideas: a 256-unit net on the same 150M (engine
   change: HIDDEN), more data from 2.8, retuning pruning margins for NNUE.
10. **256 hidden units (owner's go, 22 Oct ~19:00 UTC).** Size is now an
   option: `train.py --hidden 256`, engine `-DENGINE_NNUE_HIDDEN=256` (the
   default stays 128 until a 256 net is released; then change the default
   in `src/accumulator.h`, which the WebAssembly build also uses). Training
   on the cloud CPU: `~/nnue-nets/run3/queue.sh` (detached, restartable,
   log `queue.log`), out `~/nnue-nets/run3/C-256`, same 150M positions as
   2.8, 20 epochs. Then SPRT vs 2.8 (build with both -D options). If it
   passes clearly, try 512 (likely with more data), then king buckets.
   Trainer note: the first minutes of a run read the data from disk (looked
   like 27k positions/s); cached it is ~80-90k/s at 256. A sparse first
   layer (embedding_bag) gave identical results but was slower on this CPU
   (59k vs 89k/s), so the trainer stays dense. Two more container restarts
   (resumed from epochs 10 and 19). **Done 23 Oct ~04:05: validation
   0.00803** (2.8's run: 0.00813). Binary `~/engines/engine2-2.8-256`
   (bench 3300701), all tests pass at 256. **vs 2.8: H1 after 760 games,
   +263 -208 =289 (53.6%), +25 Elo (+/- 16)**. **Released as 2.9**
   (default size now 256). Next: 512 units (probably with more data from
   2.9), or king buckets.
   data from 2.6 (datagen at a fixed node count is ~1.3x faster now), a
   256-unit net, retuning the pruning margins, the parked TT and
   continuation-history changes.

11. **Data run 3 (Oct 24, 17:18 UTC, this session's cloud machine):**
   **200M** positions (owner raised it from 100M) from **Engine 3.0** (bench 3044298) with **book
   openings** (owner's choice, for more varied games): `datagen`'s new
   `[book]` argument plays a random line of Stockfish's `8moves_v3`
   (34,700 8-move openings, converted by `scripts/nnue/book_to_uci.mjs`
   into `~/nnue-data/8moves_v3.uci`), then 2-5 random plies. 5,000 nodes a
   move, 4 x 50M into `~/nnue-data/v3/part-1..4.bin` (the first start
   aimed at 25M each; `run.sh` now asks for 50M), binary
   `~/engines/engine2-3.0-datagen`, ~8.5M positions an hour (~24 h).
   **Resume with `~/nnue-data/v3/run.sh`** (detached): it takes the next
   seed block itself (7101-7104, 7201-7204, ...). **Done 26 Oct 06:32
   UTC: 200,000,050 positions** (6.0 GB, 4 x 50M, no partial records;
   three starts, seeds 7101-7104, 7201-7204, 7301-7304; kept running by an
   hourly scheduled check-in, now deleted). A 4M sample (1M from the middle
   of each part): results B/D/W 32.8/35.8/31.4%, White to move 50.0%, mean
   score -7, 97.4% distinct. Earlier, a 200k sample: 99.1%
   distinct (random plies: 99.2%; too small to show duplicates), results
   B/D/W 33/36/32%. The old 150M (2.3 and 2.7 data) is on the other
   session's machine, not here: plan to train on the new data alone here
   (2.7's A-new vs B-mix suggests mixing old data is worth ~+16).

12. **Data run 4 (Oct 28, owner's plan): all old data deleted, fresh data
   from Engine 3.3 only**, for variety: `datagen`'s new `[keep]` argument
   (commit `70a0ba5`) saves each quiet position with probability 1/keep;
   run 4 uses keep 4, so about 4x the games for the same number of
   positions (and 4x the time). Binary: 3.3's search (bench 2826031) from
   commit `33c8729` (which also adds the book as
   `scripts/nnue/8moves_v3.uci`), 5,000 nodes a move, book openings plus
   2-5 random plies, on the owner's laptop into
   `C:\Users\conor\nnue-data\v4\part-1..10.bin` (20M each, seeds
   8401-8410; resume with new seeds). The cloud copy of run 3 was deleted
   too.
   The owner added parts 11-16 (seeds 8411-8416), resumed once with
   seeds 8501-8516, then (Oct 30) **switched the generator to Engine 4.0**
   (bench 3027103; copied to `C:\Users\conor\engine-4.0-datagen.exe`),
   same settings and files, seeds 8601-8616: the later positions of each
   part come from 4.0's games.

13. **Data run 5 (Oct 30, owner's request, this session's cloud machine):
   Engine 4.0** (bench 3027103, binary `~/engines/engine2-4.0-datagen`),
   the same settings as run 4: keep 4, `8moves_v3` book openings + 2-5
   random plies, 5,000 nodes a move. 4 processes x 25M into
   `~/nnue-data/v5/part-1..4.bin`, seeds 9101-9104. About **1.06M
   positions an hour** in all (keep 4 and the 512-unit network make it
   ~8x slower than run 3), so ~95 h for 100M. **Resume with
   `~/nnue-data/v5/run.sh`** (detached; takes the next seed block itself,
   9201-9204, ...). **Stopped by the owner Nov 1, 12:35 UTC at
   45,447,892 positions** (4 x ~11.36M, no partial records; seed blocks
   9101-9504 after container restarts). This machine also holds 2.3's 50M and 2.7's 100M
   (`~/nnue-data/part-*.bin`, `~/nnue-data/v2/`; copies sent to the owner).

**Side project, owner's request (Oct 2026): Engine 2 in the phone app.**
**Done (WebAssembly):** the app (`engine-1/index.html`, `engine-1/app/`)
plays and analyses with Engine 2 by default; Engine 1.6 stays selectable
under "Engine" in the New game sheet. Pieces:
- `src/wasm.cpp`: entry points (init, new game, go, bench); the search runs
  on the calling thread (the app's Web Worker). Built by
  `scripts/build_wasm.sh` (Emscripten in `~/tools/emsdk`) into
  `engine-1/app/engine2/`, committed. **Rebuild from the best accepted
  build only** (now 3.0, bench 3044298; built with `-msimd128` since 2.6): check with
  `node scripts/wasm_bench.mjs`, whose node count must match the native
  bench. About 85% of native speed.
- `engine-1/app/engine2-worker.js` (same messages as Engine 1.6's worker,
  Engine 1.6's opening book in games), `engine-1/app/uci-info.js` (UCI
  info lines to the app's analysis format, tested in
  `engine-1/test/uci-info.test.js`), `EngineClient(script)`.
- Checked in Chromium with Playwright at phone size: Engine 2 replies within
  its time, analysis reaches depth 17-18 in 4 s, Engine 1.6 still works, no
  console errors.

**App update for 2.7 (owner's requests, Oct 2026; WebAssembly rebuilt from
2.7, APK not built yet — the owner asked to wait):**
- **Home page** on launch (`#home` in `engine-1/index.html`): the New game
  options (the sheet is gone), Continue game, and an Analysis board card.
  The game screen's "Home" button returns to it.
- **Engine version in the labels**, from the build: `build_wasm.sh` writes
  `engine-1/app/engine2/version.js` (`ENGINE2_NAME`, read from
  `src/uci.cpp`'s `ENGINE_NAME`).
- **Analysis board** (`mode` 'analysis' in `app/ui.js`): both sides move,
  analysis always on, panel under the board with **Best move** large, the
  score and the line. "Analyse" in a game opens it on the game's position.
  Reset = standard start. Its moves (and starting FEN) are saved apart from
  the game's.
- **Import FEN or PGN** on the analysis board (`Game.fromText` in
  `app/game.js`, tested in `test/game.test.js`): PGN comments, variations
  and NAGs are skipped, a `[FEN]` tag is honoured, a bad move or FEN is
  reported in the sheet. Games can start from a FEN (`new Game(fen)`,
  scoresheet "3. … Nf6", PGN export with SetUp/FEN). Both workers take a
  `fen`; `engine_go` in `src/wasm.cpp` accepts "fen <FEN> moves ...".
- Checked in Chromium at phone and desktop size (Playwright): play, continue,
  analyse, import FEN/PGN (mate in one found by both engines), errors,
  reload; no console errors.
- **Move navigation on the analysis board:** ⏮ ◀ ▶ ⏭ under the board,
  every scoresheet move tappable (later moves dimmed), arrow keys. Stepping
  back keeps the line (`Game.back/forward/goTo`, `future`); playing the
  line's next move keeps the rest, another move starts a new line. The line
  and current move are saved. Take back is game-only now.
- Android: `versionCode` 4 / `versionName` "2.7".

Next for the app, in order (owner's phone is Android):
1. **Installable web app (PWA):** a manifest and a service worker so it
   installs to the home screen and works offline.
2. **Android APK** with Capacitor wrapping the same web app: the project
   is in `engine-1/mobile/` (Capacitor 8.5.3, app id
   `com.chessengine.app`). `npm run web` copies the page, `app/` and
   `src/` into `www/` and swaps Google Fonts for the bundled copies in
   `mobile/fonts/` (Archivo, Martian Mono; SIL OFL), so it works offline;
   `npm run apk` builds a debug APK into
   `android/app/build/outputs/apk/debug/`. Needs Java (21 here), and the
   Android Gradle plugin and SDK, both from `dl.google.com`, which the
   cloud environment's network policy blocked until the owner allowed it
   (Oct 2026). SDK: `~/tools/android-sdk` (command-line tools, platform
   36; set `sdk.dir` in `android/local.properties`, not committed). The
   first build hit Maven Central rate limits (429): `./gradlew
   --max-workers=1 assembleDebug` got through. **First APK built** (debug,
   4.5 MB, with the best build's engine, bench 3601124) and sent to the
   owner to sideload. **Installed and working on the owner's Android
   phone** (Oct 2026): Engine 2 plays offline on the phone. Rebuild the
   wasm and the APK after each accepted engine release.
   **Signing key in the repo** (owner's call, Nov 2026; the repo is
   public): `engine-1/mobile/android/keys/debug.keystore`, the debug key
   that signed every APK so far (alias `androiddebugkey`, passwords
   `android`; certificate SHA-256 `45c53a1f...a36bb`). `app/build.gradle`
   signs debug builds with it, so an APK from any session or machine
   installs over the app on the owner's phone. Steps for a new app build:
   `scripts/build_wasm.sh`, check `node scripts/wasm_bench.mjs` against the
   native bench, bump `versionCode`/`versionName` in
   `engine-1/mobile/android/app/build.gradle`, then `npm run apk` in
   `engine-1/mobile` (APK in `android/app/build/outputs/apk/debug/`).

For each release: set `ENGINE_NAME` in `src/uci.cpp`, update `CHANGELOG.md`
and this file, and let the owner start the release match. NNUE after these
(training data from Engine 2 self-play; the cloud machine has no GPU).
