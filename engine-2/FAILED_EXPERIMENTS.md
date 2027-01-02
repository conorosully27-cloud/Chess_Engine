# Engine 2 failed experiments

Every change that was tried and not kept: what it was, the commit (so the
code can be recovered), the results, how promising it looked beforehand
(out of 10), and why it failed. Newest at the top. Engine 1's are in
`../engine-1/FAILED_EXPERIMENTS.md`.

**Code of the newest five (Nov 2026) is not in 7.2's source** (merged as
7.2 on `claude/clever-hamilton-9d52iy`): early table evaluations
(`529b53f`), hindsight depth (`44e47e3`), fail-high softening
(`122591c`), was-PV reductions (`ebcc4b0`) and cutoff-count reductions
(`21faed9`) each have their switched-off code at that commit.

## Blind cut-node reductions (`CUT_NOTT_LMR` 1), on 9.4 (Jan 2027)

- **Change:** at a cut node with no table move, late quiet moves get one more ply of LMR (the refutation is expected but unknown, so no single late quiet is likely to be it). Commit 598c8d9 (on 9.3), re-based on 9.4 as 82355ee; bench 713683 on 9.4 (off = 655859).
- **Result:** vs 9.3 stopped at 720 games, +1.9 +/- 8.8, 54/50/616, LOS 66.7%, LLR -0.14 (owner's order, moved to 9.4). **H0** vs 9.4 at 40+0.4: -4.7 +/- 6.8 after 1,036 games, 67/81/888, LOS 8.9%, LLR -2.95.
- **Promise:** 3/10.
- **Why it failed:** level on 9.3, negative once 9.4 (IMPROVING_LMR_MOVE 3) already reduced non-improving quiet moves harder. Stacking another blind +1 on cut nodes over-reduces; the search raised the node count ~9% through re-searches without gaining strength.

## Wider history reductions (`LMR_HIST_WIDE` 1), on 8.22 (Dec 2026)

**Change:** `LMR_HIST_WIDE` 1 (commit `f6d6a37`, now off). A late quiet
move's history (main + continuation 1, 2, 4) may change its reduction by up
to 3 plies either way instead of 2. Bench 771734 on; 798629 (= 8.22) off.

**Result:** 40+0.4 vs 8.22, SPRT [0,5]: **H0 after 914 games**, +58 -80
=776, -8.4 +/- 8.2, LOS 2.3%, LLR -3.08.

**Promise:** 4/10.

**Why it failed:** `LMR_HISTORY` was tuned with the +/-2 limit; the third
ply mostly adds reduction to moves with very poor history, which still
hide refutations often enough to cost more than the 3% node saving.
Retry only with `LMR_HISTORY` retuned alongside.

## Checking-capture reductions (`CHECK_CAPT_LMR` 1), on 8.21 and 8.22 (Dec 2026)

**Change:** `CHECK_CAPT_LMR` 1 (commit `83af95c`, now off). Late captures
that give check, which were never reduced, go through the capture late move
reduction with a ply less (as quiet checks). Bench 801612 on 8.22; 798629
(= 8.22) off.

**Result:** 40+0.4, SPRT [0,5]: vs 8.21, +4.0 +/- 14.1 after 260 games
(stopped when 8.22 landed); vs 8.22, **H0 after 1,434 games**, +96 -110
=1228, -3.4 +/- 6.1, LOS 13.7%, LLR -3.00.

**Promise:** 4/10.

**Why it failed:** a capture with check is forcing and often decisive; even
a late one is worth its full depth, and reducing it misses tactics that the
node savings do not pay for.

## Advanced-pawn reductions (`PUSH_LMR` 1), on 8.21 (Dec 2026)

**Change:** `PUSH_LMR` 1 (commit `84a186c`, now off). A late quiet pawn
move to its sixth or seventh rank gets one ply less late move reduction.
Bench 908632 on; 908474 (= 8.21) off.

**Result:** 40+0.4 vs 8.21, SPRT [0,5]: **H0 after 1,150 games**, +67 -82
=1001, -4.5 +/- 6.7, LOS 9.1%, LLR -3.02.

**Promise:** 4/10.

**Why it failed:** advanced pushes are rare and already searched early by
history when they matter; searching the rest deeper costs time, and the
net already sees passer strength, so the extra ply rarely changes the move.

## Losing-capture reductions (`CAPT_SEE_LMR` 1), on 8.20 (Dec 2026)

**Change:** `CAPT_SEE_LMR` 1 (commit `6181cf5`, now off). Late captures that
fail SEE (`!see_ge(move, 0)`) at depth >= 3, past the second legal move and
off the root, get one extra ply of reduction in the capture LMR branch.

**Result:** 40+0.4 vs 8.20, SPRT [0,5]: +0.7 +/- 4.6 after 2,878 games
(+229 -223 =2426), LOS 62.1%, LLR -1.59. Stopped when 8.21 landed; not
promising enough to restart.

**Promise:** 5/10.

**Why it failed:** losing captures are already ordered last and reduced by
capture history; the extra ply changes little, and the few tactical
sacrifices it delays cost about what it saves.

## Countermove reductions (`COUNTER_LMR` 1), on 8.19 (Dec 2026)

**Change:** `COUNTER_LMR` 1 (commit `2e722bb`, now off). The countermove
(8.17) gets one ply less late move reduction, as the killers do. Bench
964806 (871280 off).

**Result:** vs 8.19 at 40+0.4, SPRT [0, 5]: **stopped at 1,300 games
when 8.20 came out, +0.8 +/- 6.4**, +87 -84 =1129, pentanomial
[1, 68, 510, 69, 2], LOS 59.7%, LLR -0.79
(`~/matches/counterlmr-819-ltc.log`). Flat after an early +4.

**Promise:** 5/10.

**Why it failed:** 8.17's ordering bonus already moves the countermove
near the front, where the LMR table reduces little anyway; its history
is usually high too, so the history term already cuts its reduction.
The extra ply adds 11% nodes for moves that rarely change the result.

## Second-move reductions (`LMR_SECOND` 1), on 8.18 (Dec 2026)

**Change:** `LMR_SECOND` 1 (commit `1b79389`, now off). Off the main line,
quiet late move reductions start from the second legal move instead of
the third. Bench 832066 (912657 off).

**Result:** vs 8.18 at 40+0.4, SPRT [0, 5]: **stopped at 980 games
(LLR -2.77 of -2.94) when 8.19 came out, -6.4 +/- 7.8**, +66 -84 =830,
pentanomial [2, 65, 373, 49, 1], LOS 5.4%
(`~/matches/lmrsecond-818-ltc.log`).

**Promise:** 5/10.

**Why it failed:** the second move at a non-PV node is usually the best
quiet left after a failed hash move (a killer, countermove or recapture,
all ordered high), so it is the move most likely to refute. Reducing it
saves nodes (bench -9%) at the cost of missing exactly those refutations.

## Evasion reductions (`EVASION_LMR` 1), on 8.17 (Dec 2026)

**Change:** `EVASION_LMR` 1 (commit `482e694`, now off). Late quiet moves
made while the side to move is in check get the normal late move
reduction too (without the not-improving term, which has no static eval
in check). Before, nothing was reduced in check. Bench 987435 (964119 off).

**Result:** vs 8.17 at 40+0.4, SPRT [0, 5]: **stopped at 460 games,
-6.0 +/- 10.9**, +26 -34 =400, pentanomial [0, 31, 176, 23, 0], LOS
13.8%, LLR -1.37 (`~/matches/evasionlmr-817-ltc.log`). Stopped on the
owner's call when 8.18 came out: negative, not worth carrying over.

**Promise:** 4/10.

**Why it failed:** positions in check are exactly where the tactics are,
and the evasion list is short, so a "late" evasion is often only the
third or fourth of five and still a real candidate. Reducing them saves
few nodes and misses defences.

## Singular reductions reversed (`SINGULAR_LMR` -1), on 8.16 and 8.17 (Dec 2026)

**Change:** `SINGULAR_LMR` -1 (commits `bc10b12`, `c8cd307`, now off).
Once the table move gets a singular extension at a node, every later
quiet move there gets one ply *less* late move reduction. Bench 989092 on
8.17 (964119 off).

**Result:** vs 8.16 at 40+0.4, SPRT [0, 5]: stopped at 2,960 games to move
to 8.17, +1.5 +/- 4.2, +211 -198 =2551, LOS 76.5%, LLR -1.08. vs 8.17 at
40+0.4: **H0 after 2,910 games, -0.7 +/- 4.5**, +220 -226 =2464,
pentanomial [5, 170, 1112, 162, 6], LLR -2.98
(`~/matches/singlmrneg-817-ltc.log`).

**Promise:** 5/10.

**Why it failed:** both directions are flat, so the singular flag carries
little information about the other quiet moves. Singular nodes are rare,
and at them the table move almost always holds, so the reduction of the
rest barely matters; when it does, the extra nodes cost as much as they
find.

## Singular reductions (`SINGULAR_LMR` 1), on 8.16 (Dec 2026)

**Change:** `SINGULAR_LMR` 1 (commit `8d1c85d`, now off). Once the table
move gets a singular extension at a node, every later quiet move there
gets one more ply of late move reduction. Bench 852303 (890519 off).

**Result:** vs 8.16 at 40+0.4, SPRT [0, 5], 4 at a time: **H0 after
1,314 games, -3.4 +/- 6.2**, +80 -93 =1141, pentanomial
[1, 73, 522, 60, 1], LLR -2.97 (`~/matches/singlmr-816-ltc.log`).

**Promise:** 4/10.

**Why it failed:** a move being singular says the table move is much
better than the alternatives at a reduced depth. It does not say the
alternatives are irrelevant: when the singular move later fails, one of
them has to be found, and reducing them more makes that slower. The
opposite direction (`SINGULAR_LMR` -1, reduce them less) is tested next.

## IIR from a shallow table entry (`IIR_TT_GAP`), on 8.15 and 8.16 (Dec 2026)

**Change:** `IIR_TT_GAP` 4 (commit `ed281e7`, now off). The existing
internal iterative reduction (one ply less with no table move, depth >= 4)
also applies when there is a table move but its entry was searched at
least 4 plies shallower than this node. Only at non-PV nodes with
depth >= 6, and not in singular-test searches. Bench 886286 on 8.16
(890519 off).

**Result:**
- vs 8.15 at 8+0.08: stopped at 180 games when 8.16 came out (-3.9 +/- 19.3).
- vs 8.16 at 8+0.08, 1,000-game screen: +8.3 +/- 9.5, +126 -102 =772,
  LOS 95.8%, LLR 1.26, pentanomial [1, 76, 327, 90, 6].
- vs 8.16 at 40+0.4, SPRT [0, 5], 4 at a time: **H0 after 2,336 games,
  -0.9 +/- 4.7**, +160 -166 =2010, pentanomial [1, 125, 924, 115, 3],
  LLR -2.96 (`~/matches/iirgap-816-ltc.log`).

**Promise:** 5/10.

**Why it failed:** the 8s gain did not carry over to 40s. At short time
controls the saved nodes are worth more, and the reduced nodes are rarely
the ones that decide a game. At 40+0.4 the shallow table move is probably
still a good enough guide that searching a ply less loses as much as it saves.

## Optimism (root-score bias in static eval), on 8.14 and 8.15 (Dec 2026)

**Change:** `OPT_MAX` 40, `OPT_DIV` 150 (commit `bc013d1`, now off).
From depth 5, each iteration sets an optimism value from the previous
iteration's score, `40 * s / (|s| + 150)`. It is added to the static eval
in `negamax` and to the stand-pat in quiescence. The sign is flipped for
the side not to move at the root, and it is scaled down with material
(full at 24 minor-piece units, zero with no pieces). Bench 940399 on 8.14,
825260 on 8.15.

**Result:**
- On 8.14, vs 8.14 at 8+0.08: stopped by the owner at 3,180 games,
  +4.2 +/- 5.3, LOS 93.9%, LLR 1.15.
- On 8.14, vs 8.14 at 40+0.4: stopped at 2,842 games when 8.15 came out,
  +207 -176 =2459, +3.8 +/- 4.2, LOS 96.2%, LLR 1.42,
  pentanomial [1, 131, 1128, 158, 3].
- On 8.15, vs 8.15 at 40+0.4, SPRT [0, 5], 4 at a time: **H0 after
  3,332 games, 0.0 +/- 4.0**, +228 -228 =2876, pentanomial
  [4, 178, 1302, 178, 4], LLR -2.95 (`~/matches/opt-815-ltc.log`).

**Promise:** 6/10.

**Why it failed:** on 8.14's net it looked like a small gain at both
time controls. On 8.15 (the v24 net) it was dead level for the whole
run, finishing at exactly 50% with a symmetric pentanomial. The newer
net probably already gives the side that is better enough confidence,
so the bias adds nothing. It also made the combined candidate no better
(entry below).
## Six-idea bundle ("combo 6"), on 9.4 (Jan 2027)

All six swarm ideas in test on 9.3, applied together on 9.4 (commit `9b33aeb`
on `claude/clever-hamilton-9d52iy`, bench 670994; all six off = 655859):
CAPT_FROM_HIST 1, CUT_NOTT_LMR 1, PV_DOUBLE_EXT_MARGIN 60, CORR_EXACT_PCT 50,
LMP_TT_NOISY_PCT 75, REFUTER_SAFE 1. Vs 9.4 at 40+0.4, SPRT [0, 5] (owner's
laptop, 16 cores): **failed at about 6,000 games, about -1.5 Elo**. Promise
beforehand: 5/10. Why: tested alone on 9.4, three of the six failed
(CORR_EXACT_PCT, CUT_NOTT_LMR, PV_DOUBLE_EXT: H0) and two were flat
(CAPT_FROM_HIST +0.9, LMP_TT_NOISY_PCT +1.8); their losses outweighed
REFUTER_SAFE's gain (+5.5, released alone as 9.5). As with the 8.16 bundle:
bundling ideas that haven't passed alone doesn't work.

## Non-improving futility tightening (`FUT_NOT_IMP_CP` 60), on 9.3 (Jan 2027)

**Change** (branch `fut-not-imp-93`, commit `aecbf15`): when static eval is not
improving over two plies ago, subtract 60 cp from the quiet futility value
`fut_value` (same `!improving` pattern as 9.3's `LMP_NOT_IMP_PCT` 70). Bench
693608 (9.3: 661776; `bench 14`: 2720190 vs 2924035). (An earlier A+B+C bundle
with `THREAT_ESC_LMR` 1 and `PAWN_7TH_LMR` 1 on `abc-93` was stopped early at
~650 games around flat/+1 after bench-14 ablation showed `THREAT_ESC_LMR` bloated
nodes +14.2%.)

**Result:** vs 9.3 at 40+0.4, 1t, 64 MB, SPRT [0, 5] (owner's laptop, 16 cores):
stopped by the owner at **524 games**, +35 -44 =445, **-5.97 +/- 11.39 Elo**,
LOS 15.20%, LLR -0.39 (-13.2%), Ptnml [0, 41, 191, 28, 2].

**Prior:** 5/10.

**Commentary:** unlike `LMP_NOT_IMP_PCT` (which only drops the worst-ordered
late quiets), tightening node-wide `fut_value` prunes *every* quiet move at the
node — including killers and top-history quiets — too aggressively.

## Perf & quiesce TT-aging bundle (`perf-823-audit`), on 9.2 (Dec 2026)

**Change** (branch `perf-823-audit`, commit `51841cb`): lazy `enemy_attacks()`
guards in `quiesce()`/`ProbCut`/`MovePicker::GEN_CAPTURES`, skip duplicate
`see_ge()` on good captures in `negamax()`, move capture futility ahead of SEE,
early `break` at `QS_LATE_LIMIT`, reuse check hint in `skip_quiets_`, scale
`eval_cache` from 512 KiB to 2 MiB with prefetch, and add `tte->gen() != tt_.gen()`
to `quiesce()` TT stores. Bench 723468 (unchanged from 9.2).

**Result:** vs 9.2 at 40+0.4, 1t, 64 MB, SPRT [0, 5] (owner's laptop, 16 cores):
stopped by the owner at **3,210 games**, +273 -270 =2667, **+0.32 +/- 4.50 Elo**,
LOS 55.63%, LLR -0.22 (-7.4%), Ptnml [5, 204, 1183, 209, 4].

**Prior:** 6/10.

**Commentary:** dead flat at 40+0.4. NNUE (`apply` + `output_squared_fine`)
already dominates CPU time (~39%) and L3 bandwidth, so the 2 MiB `eval_cache`
and search micro-opts did not produce a measurable net Elo gain at blitz TC.

## Late-capture reductions (LATE_CAPT_LMR 3), on 9.1 / 8.23 (Dec 2026)

**Change** (`LATE_CAPT_LMR` 3, commit `314b832` on `claude/swarm-tm-corr`): in
the main search's capture LMR, a capture searched after 3 other captures have
already been tried at the node gets 1 ply more reduction (the main-search
counterpart to 8.21's `QS_LATE_LIMIT` 3). Bench 725162 (off: 747093).

**Result:** vs 9.1 (8.23) at 40+0.4, 1t, 64 MB, SPRT [0, 5] (owner's laptop,
16 cores): stopped by the owner at **7,936 games**, +670 -634 =6632,
**+1.58 +/- 2.82 Elo**, LOS 86.29%, LLR -2.22 (-75.3%), Ptnml
[9, 486, 2944, 518, 11].

**Prior:** 6/10.

**Commentary:** likely slightly positive (~+1 to +1.5 Elo), but well below the
[0, 5] threshold and trending to H0 after nearly 8,000 LTC games. Capture LMR
(`CAPT_LMR_BASE` / `CAPT_LMR_HISTORY`) and `CAPT_DEF_HIST` already reduce late
captures heavily enough that an extra flat ply after 3 captures adds too little.

## Capture history weighted 200% in capture ordering, on 8.20 / 8.21 (Dec 2026)

**Change** (`CAPT_ORDER_PCT` 200, commit `4547746`, swarm-ordering): the capture history added to MVV-LVA in capture ordering counts double (history * 2 / `CAPT_HIST_DIV` instead of history / `CAPT_HIST_DIV`), so learned capture success can override more of the victim/attacker order. Bench 872685 on 8.20, 828959 on 8.21.

**Result:** vs 8.20 at 40+0.4, SPRT [0, 5], stopped for 8.21 at 2,880 games: +228 -202 =2450, +3.1 +/- 4.4, LOS 91.9%, LLR 0.64, Ptnml [0, 156, 1106, 174, 4] (it was -6 at 280 games and climbed). Retested vs 8.21: stopped for 8.22 (now 9.0) at 1,380 games, +101 -101 =1178, **0.0 +/- 6.4**, LOS 50.0%, LLR -1.16, Ptnml [1, 79, 531, 77, 2].

**Prior:** 5/10.

**Commentary:** the late gain vs 8.20 did not carry to 8.21. The victim value already dominates capture order, and the capture history mostly reorders captures of equal victims, where doubling it changes little. The main-history 200%/50% and reply-history 200%/50% weightings failed the same way.

## Quiescence capture history, on 8.18 / 8.19 (Dec 2026)

**Change** (`QS_CAPT_BONUS` 100, commit `dd20d45`, swarm-ordering): a capture that causes a beta cutoff in quiescence (not in check) gets +100 on its capture history (main search's gravity; the main search's depth-1 bonus is 294), so quiescence results also teach the capture ordering. Bench 892068 on 8.18, 876804 on 8.19.

**Result:** vs 8.18 at 40+0.4, SPRT [0, 5], stopped for 8.19 at 980 games: +71 -53 =856, +6.4 +/- 7.1, LOS 96.0%, LLR 1.47. Restarted vs 8.19 at 40+0.4: stopped for 8.20 at 1,320 games, +97 -101 =1122, **-1.1 +/- 6.6**, LOS 37.7%, LLR -1.55, Ptnml [1, 79, 505, 73, 2].

**Prior:** 5/10.

**Commentary:** the early lead vs 8.18 did not hold on 8.19 (correction-history cap). Quiescence cutoffs are shallow and plentiful, so their bonus may swamp the deeper main-search signal in the shared table.

## Cut-node LMP, on 8.20 (Dec 2026)

LMP_CUT_PCT 75 (swarm-pruning `b91c0e4`, switched off; bench 1019864, off
871502): at expected cut nodes, late move pruning keeps only 75% of its
usual quiet-move count, on the view that a cut node whose early quiets have
all failed is really an all node.

- vs 8.20 at 40+0.4, SPRT [0,5], 4 cores: 1,598 games, W/L/D 122/131/1345,
  -2.0 +/- 5.9 Elo, LOS 25.7%, LLR -2.43, pentanomial [0,98,614,85,2].
  Stopped when 8.21 landed.

Promise beforehand: 4/10. Why it failed: cut nodes already get extra LMR
(CUT_NODE_LMR), so the late quiets there are searched shallowly anyway;
pruning them outright saves little and loses the odd refutation.

## Correction-size RFP margin, on 8.20 (Dec 2026)

CORR_RFP_PCT 50 (swarm-pruning `d312351`, switched off; bench 817151,
off 871502): the reverse futility margin grows by 50% of the absolute
correction-history total (in cp), so positions whose static evaluation the
correction histories move a long way are pruned less readily.

- vs 8.20 at 40+0.4, SPRT [0,5], 4 cores: H0 after 1,328 games, W/L/D
  86/97/1145, -2.9 +/- 5.9 Elo, LOS 16.8%, LLR -2.98, pentanomial
  [1,68,536,59,0].

Promise beforehand: 5/10. Why it failed: the corrected evaluation is already
good enough for reverse futility; a bigger margin where the correction is
large mostly costs nodes (bench -6%) without finding anything the cheaper
search missed.

## Single-reply extension, on 8.19 (Dec 2026)

SINGLE_REPLY_EXT 1 (swarm-pruning `e69ec5c`, switched off; bench 887402,
off 871280): in check with exactly one legal reply, search one ply deeper
at any depth, on top of the check extension (not at the root, not past
ply MAX_PLY/2, not in singular-verification searches).

- vs 8.19 at 40+0.4, SPRT [0,5], 4 cores: 1,300 games, W/L/D 96/89/1115,
  +1.9 +/- 6.4 Elo, LOS 71.8%, LLR -0.30. Stopped when 8.20 landed; LOS
  below the ~80% bar to carry it over.

Promise beforehand: 4/10. Why it failed: the check extension already covers
most forced lines, and single-reply positions are rare, so the effect is
too small to measure in a reasonable number of games.

## Passed-pawn reductions, on 8.17 and 8.18 (Dec 2026)

**Change** (commit `78eb7d1` on `claude/swarm-pruning`, switch `PASSED_LMR`,
now 0 = off): a quiet push of a passed pawn to the fifth rank or beyond (from
the mover's side) gets one ply less late move reduction. Bench on 8.18 903346
(off: 912657).

**Results** (SPRT [0,5], 40+0.4): vs 8.17, 740 games, +0.9 +/- 9.9, LLR -0.31,
stopped when testing moved to 8.18. Vs 8.18, 1,000 games, -4.2 +/- 7.7 Elo,
LOS 14.4%, LLR -2.13, W/L/D 69/81/850, pentanomial [3, 59, 387, 49, 2];
stopped as clearly negative when testing moved to 8.19.

**Prior:** 4/10.

**Why it failed:** the history and the network already keep good passed-pawn
pushes from being reduced much; a fixed extra ply for every advanced passer
mostly spends time on pushes that don't matter.

## Score-based negative extension, on 8.17 (Dec 2026)

**Change** (commit `08b4e45` on `claude/swarm-pruning`, switch
`SING_SCORE_NEG_EXT`, now 0 = off): in the singular block, at nodes that are
not cut nodes and where tt_score < beta, when the singular test's score reaches
tt_score (the alternatives are as good as the hash move), the hash move gets
extension -1. Bench 863546 (off: 964119).

**Results** (SPRT [0,5] vs 8.17, 40+0.4): **H0** at 1,048 games, -4.6 +/- 6.7
Elo, LOS 8.9%, LLR -2.97, W/L/D 64/78/906, pentanomial [0, 61, 416, 47, 0].

**Prior:** 4/10.

**Why it failed:** at PV and all-nodes the hash move is still usually the best
move even when the alternatives match its score at half depth; searching it
shallower loses accuracy where it matters most. This and the stronger negative
extension (also H0 on 8.17) suggest the existing negative extensions are
already at the right strength; leave this block alone.

## Stronger negative extension off the main line, on 8.17 (Dec 2026)

**Change** (commit `751a8ec` on `claude/swarm-pruning`, merged onto 8.17 at
`03b6705`; switch `TT_NEG_EXT_EXTRA`, now 0 = off): in the singular block, when
the singular test fails (the alternatives reach singular_beta) and tt_score >=
beta, non-PV nodes search the hash move 2 plies shallower instead of 1. PV
nodes keep -1. Bench 890525 on 8.17 (off: 964119); 835799 on 8.16 (off:
890519).

**Results** (SPRT [0,5], 40+0.4):
- vs 8.16: 958 games, +1.8 +/- 7.7, LLR -0.22 (lost to a container restart);
  a fresh run stopped at 1,200 games when testing moved to 8.17, +2.3 +/- 6.4,
  LLR -0.09.
- vs 8.17: **H0** at 1,558 games, -3.4 +/- 6.0 Elo, LOS 13.9%, LLR -3.03,
  W/L/D 121/136/1301, pentanomial [1, 98, 597, 81, 2].

**Prior:** 4/10.

**Why it failed:** about zero on 8.16 and slightly negative on 8.17. A hash
move that beats beta while the alternatives also hold is often still the best
move; cutting its depth by two saves little and sometimes misses the refutation.
The -1 already in place seems to be the right amount.

## Null-move verification, on 8.16 (Dec 2026)

**Change** (commit `250c2a3` on `claude/swarm-pruning`, switch
`NULL_VERIFY_DEPTH`, now 0 = off): from depth 10, a null move that fails high
is checked by a normal search at the reduced depth with null moves banned for
the next 3/4 of that depth in plies (`null_min_ply_`); the cut is taken only if
the check also fails high. Guards against zugzwang. Bench 891050 on 8.16 (off:
890519).

**Results** (SPRT [0,5]):
- vs 8.15: 8+0.08, 102 games, +23.9 +/- 30.1 (stopped); 40+0.4 stopped at
  482 games when testing moved to 8.16, +1.4 +/- 11.8, LLR -0.15.
- vs 8.16 at 40+0.4: a first run lost 70 games to a container restart (60
  logged, -11.6 +/- 42.5); the fresh run reached **H0** at 4,644 games,
  +0.6 +/- 3.5 Elo, LOS 63.3%, LLR -3.06, W/L/D 348/340/3956, pentanomial
  [4, 258, 1789, 268, 3].

**Prior:** 4/10.

**Why it failed:** about zero Elo. At depth >= 10 a verified null-move cut
seldom differs from the plain one, and NNUE plus the existing non-pawn-material
guard already keep the null move out of most zugzwang positions; the extra
verify searches cost about as much as the rare save gains.

## ProbCut margin cut when improving, on 8.15 (Dec 2026)

**Change** (commit `d5187de` on `claude/swarm-pruning`, switch
`PROBCUT_IMPROVING`, now 0 = off): when the static eval is improving, ProbCut
uses beta + PROBCUT_MARGIN - 60 instead of beta + PROBCUT_MARGIN (190), so
ProbCut is tried and passes more readily. Bench 784187 (off: 907235).

**Results** (SPRT [0,5] vs 8.15):
- 8+0.08: stopped by the owner at 1,340 games, -3.1 +/- 8.7, LLR -1.43,
  pentanomial [8, 122, 420, 114, 6].
- 40+0.4: **H0** at 1,488 games, -3.5 +/- 6.2 Elo, LOS 13.5%, LLR -2.95,
  pentanomial [5, 82, 583, 71, 3].

**Prior:** 4/10.

**Why it failed:** a lower margin only makes ProbCut cut more often on weaker
evidence; with the null move, RFP and the improving terms already acting on
these nodes, the extra cuts were slightly wrong more often than they saved
time. A higher margin when not improving (the other direction) is untried.

## Deeper reverse futility with a quadratic margin, on 8.15 (Dec 2026)

**Change** (commit `3e10f13` on `claude/swarm-pruning`, switch
`RFP_DEEP_DEPTH`, now 0 = off): reverse futility also cuts at depths 5-7
(RFP_DEPTH 4 < depth <= RFP_DEEP_DEPTH 7), with RFP_DEEP_QUAD 30 cp times
(depth - 4)^2 added to the usual linear margin, so deeper cuts need a clearly
bigger lead. This was the RFP half alone of an earlier bundled test (deeper RFP
at depth 7, linear margin, plus an LMR change: H0). Bench 826540 (off: 907235).

**Results** (SPRT [0,5] vs 8.15):
- 8+0.08: stopped by the owner at 1,120 games, +3.1 +/- 9.0, LLR 0.14.
- 40+0.4: **H0** at 854 games, -8.1 +/- 8.2 Elo, LOS 2.6%, LLR -2.95,
  pentanomial [1, 59, 327, 39, 1].

**Prior:** 4/10.

**Why it failed:** even with an extra 30/120/270 cp on top of the margin at
depths 5/6/7, static eval is not reliable enough to skip a 5-7 ply search at
long time control; it lost more clearly at 40s than at 8s. Two tries at deeper
RFP (linear and quadratic margins) have now failed, so drop it.

## SPSA of 14 pruning/extension values, applied on 8.14 (Dec 2026)

**Change** (commit `6c73bf3` on `claude/swarm-pruning`, tune script
`scripts/tune/cloud-spsa-812-30s.sh`): a 6,000-pair SPSA at 30+0.3 on 8.12, with
these rounded values set as defaults on 8.14: RFP_MARGIN 72->83, IMPROVING_RFP
53->59, FUT_BASE -3->14, FUT_MARGIN 94 (unchanged), LMP_SCALE 69->55,
SEE_QUIET_MARGIN 10->9, SEE_CAPTURE_MARGIN 67->84, CAP_FUT_BASE 150->157,
CAP_FUT_MARGIN 110->99, NULL_EVAL_DIV 65->66, SINGULAR_MARGIN 12->11,
DOUBLE_EXT_MARGIN 20->15, TRIPLE_EXT_MARGIN 100->96, PROBCUT_MARGIN 190->186.
Bench 867311 -> 909492.

**Result:**
- 8+0.08 vs 8.14 (SPRT [0, 5]): stopped by the owner at 780 games, +86 -103
  =591, **-7.6 +/- 10.9**, LLR -1.63 (`~/matches/spsa814-stc.log`).
- 40+0.4 vs 8.14 (SPRT [0, 5]): stopped by the owner at 2,618 games, +206 -204
  =2208, **+0.3 +/- 4.7**, LOS 54%, LLR -1.92, pentanomial [2, 153, 999, 151, 4]
  (`~/matches/spsa814-ltc.log`). It peaked near LOS 93% at 1,260 games, then
  settled back to zero.

**Prior:** 5/10.

**Commentary:** flat. The values had already been tuned a few times and sit
near a local optimum. The SPSA moved them, mostly trading margins against
each other (safer RFP, futility and SEE-capture; more aggressive LMP and
capture futility), with no net gain. The tune also ran on 8.12, and 8.13/8.14
changed LMR, which shifts what these values should be. Reverted; bench back
to 8.14's 867311 (now merged with 8.15).

## Table ProbCut, on 8.12 (Dec 2026)

**Change** (`TT_PROBCUT_MARGIN` 400, `TT_PROBCUT_SLACK` 4, commit `108de63` on
`claude/swarm-pruning`): at non-PV nodes, a stored lower bound from a search up
to 4 plies shallower that beats beta by 400 cp returns a cutoff (score - 400)
without searching, before reverse futility. Bench 882458 -> 981775 (+11%).

**Result:** SPRT [0, 5] against 8.12 at 40+0.4, 4 at a time, stopped by the
owner at 400 games just short of H0: +15 -33 =352, **Elo -15.7 +/- 10.6**, LOS
0.2%, LLR -2.83, pentanomial [0, 29, 160, 11, 0] (`~/matches/ttprobcut-812.log`).

**Prior:** 4/10.

**Commentary:** clearly negative. Shallow lower bounds are not reliable enough
to cut on even with a 400 cp margin: the cut skips the real search (and its
table store and history updates) in positions where the shallow result was
wrong, and the bench grew 11%, so the lost information cost more search
elsewhere. Off (`TT_PROBCUT_MARGIN` 0, bench 882458 = 8.12).
## Alpha-raise reductions, on 8.19 (Dec 2026) (stopped, flat)

**Change** (`ALPHA_RAISE_LMR` 1, own design): once a move at a node has
raised alpha without cutting off (so a PV node already holds a good move),
later quiet moves get one more ply of late-move reduction. Bench 751027
with it on; 871280 (= 8.19) off.

**Result:** SPRT [0, 5] against 8.19 at 40+0.4, 4 at a time, **stopped**
at 1,300 games when the owner moved all tests to 8.20: +93 -92 =1115,
**Elo +0.3 +/- 6.3**, LOS 53.3%, LLR -1.10. Pentanomial
[3, 62, 516, 69, 0] (`~/matches/alpharaise-ltc.log`). It led +13 at 260
games and faded to even.

**Promise beforehand:** 5/10. **Why it failed:** it only acts at PV
nodes, which are a small share of the tree, and there the existing PV
reduction discount and the history terms already set the depth; one more
ply on the late quiets saved little and missed about as much. Switched off
(`ALPHA_RAISE_LMR` 0).

## King-placement correction history, on 8.18 (Dec 2026) (stopped, flat)

**Change** (`CORR_KING_RATE` 10, `CORR_KING_LIMIT_CP` 24, commit on
`claude/swarm-tm-corr` after `7af9d75`, own design): an eighth correction
table keyed only by the two king squares, per side to move (2 x 4,096
entries), learning at 10% speed and held within +/-24 cp. Bench 822381
with it on; 912657 (= 8.18) off.

**Result:** SPRT [0, 5] against 8.18 at 40+0.4, 4 at a time, **stopped**
at 1,020 games when the owner moved all tests to 8.19: +89 -88 =843,
**Elo +0.3 +/- 8.0**, LOS 53.3%, LLR -0.64. Pentanomial
[2, 63, 380, 62, 3] (`~/matches/kingcorr-ltc.log`). It was -9.9 at 280
games and climbed back to even.

**Promise beforehand:** 4/10. **Why it failed:** nothing to learn. The
king squares are already in every network input (king buckets) and in
the pawn and non-pawn correction keys' positions, so a table on them
alone finds no consistent error. Not retried on 8.19, whose own change is
to correction history. Switched off (`CORR_KING_RATE` 0).

## Grandchild killer reset, on 8.17 (Dec 2026) (stopped near H0)

**Change** (`KILLER_RESET` 1, commit `9b36d99`, own design): on entering a
node, the two killer slots two plies down are cleared, so each grandchild
subtree starts its killers fresh instead of inheriting ones from an
unrelated sibling subtree. Bench 897491 with it on; 964119 (= 8.17) off.

**Result:** SPRT [0, 5] against 8.17 at 40+0.4, 4 at a time, **stopped**
at 3,360 games when the owner moved all tests to 8.18: +262 -251 =2847,
**Elo +1.1 +/- 4.1**, LOS 70.6%, LLR -1.54 (it had drifted down from
+3 early on). Pentanomial [3, 188, 1287, 199, 3]
(`~/matches/killreset817-ltc.log`). An earlier start against 8.16 was
stopped at 520 games (+42 -31 =447) to retest on 8.17.

**Promise beforehand:** 5/10. **Why it failed:** too small to measure.
Stale killers from a sibling subtree are mostly still plausible quiet
moves, and the history tables already rank them, so clearing them barely
changes the move order. Switched off (`KILLER_RESET` 0).

## Pawn-ending extension, on 8.16 (Dec 2026)

**Change** (`PAWN_END_EXT` 1, commit `8f36079`, own design): a capture
that takes the last piece other than kings and pawns (so the position
becomes a pure pawn ending) is searched one ply deeper, unless it is
already extended. Bench 904744 with it on; 890519 (= 8.16) with it off.

**Result:** SPRT [0, 5] against 8.16 at 40+0.4 (no 8+0.08 screen, per the
owner's rule), 4 at a time, **H0** at 1,322 games: +92 -105 =1125,
**Elo -3.4 +/- 6.2**, LOS 13.8%, LLR -2.98. Pentanomial
[1, 75, 521, 64, 0] (`~/matches/pawnend-ltc.log`). Resumed once from its
save after a container restart.

**Promise beforehand:** 5/10. **Why it failed:** too rare to gain and
slightly costly. Trades into pawn endings happen in few games, and where
they do the search at 40+0.4 already reaches deep enough; the extra ply
mostly spends time on lines that do not change the move. Switched off
(`PAWN_END_EXT` 0), bench back to 890519, ctest 7/7.

## Stale-hash IIR, on 8.16 (Dec 2026) (stopped as a duplicate)

**Change** (`IIR_STALE_GAP` 4, commit `68d0fac`): internal iterative
reduction also at non-PV cut nodes whose hash move came from a search more
than 4 plies shallower. Stopped after 2 games: it duplicates `IIR_TT_GAP`
on `claude/swarm-lmr`, which already ended H0 vs 8.16 at 40+0.4 (2,336
games, -0.9 +/- 4.7). Off since `8f36079`.

## Deep-quiescence recaptures only, on 8.16 (Dec 2026)

**Change** (`QS_RECAP_PLY` 5, commit `771f188`, own design): out of check,
from 5 quiescence plies deep on, only captures on the last move's square
(recaptures) and promotions are searched; other captures that deep are
skipped. Bench 842484 with it on (about 5% fewer nodes); 890519 (= 8.16)
with it off.

**Result:** 8+0.08 screen vs 8.16 stopped at the 1,000-game cap:
+139 -120 =741, +6.6 +/- 10.3, LOS 89.6%, LLR 0.74. Then SPRT [0, 5]
against 8.16 at 40+0.4, 4 at a time, **H0** at 3,810 games: +303 -304
=3203, **Elo -0.1 +/- 4.1**, LOS 48.3%, LLR -2.99. Pentanomial
[3, 244, 1415, 237, 6] (`~/matches/qsrecap-ltc.log`). It led early (+8.0
at 520 games) and drifted to zero. Resumed twice from its save (watcher
stop, container restart).

**Promise beforehand:** 5/10. **Why it failed:** neutral. Deep
quiescence chains are already short after 8.16's even-trade pruning, so
the extra cut saves few nodes at long time controls and the positions it
misjudges cancel what it saves. Switched off (`QS_RECAP_PLY` 0), bench
back to 890519, ctest 7/7.
## Five search changes together, on 8.17 (Dec 2026)

**Change** (commit `8c31fa2`, `claude/wizardly-bohr-rqa245`, from the
engine review), each with its own switch in `src/search.cpp`:
`PV_PRUNE` 1 (near-leaf pruning also on the main line, except at the
root), `NULL_CUT_ONLY` 1 (null move only at cut nodes), `ROOT_LMR` 4 (late
move reductions at the root from the 4th move), `CORR_ERROR_CAP_CP` 150
(one result teaches the correction histories at most 150 cp) and
`EVAL_HIST_OFFSET` 600 -> 0 (no constant bonus in the eval-change
history). Bench 964119 -> 477960.

**Result:** SPRT [0, 5] against 8.17 at 40+0.4, 4 at a time: **H0
accepted** at 2,972 games, +207 -211 =2554, **Elo -0.5 +/- 4.4**, LOS
41.7%, LLR -3.00. Pentanomial [4, 167, 1147, 165, 3]
(`~/matches/five-817.log`).

**Commentary:** level, despite +36.6 +/- 16.3 over 8.17 at 20,000 nodes a
move (800 games). The gain was already smaller at 60,000 nodes (+20.9 +/-
18.2 over 8.16), so it seems to belong to short searches: **games at a
small fixed node count did not predict the result at 40+0.4** here, and
aren't enough alone to pick search changes. The match can't say whether all
five do nothing or good and bad ones cancel out; none was tested alone at
40+0.4. All off (bench 964119 = 8.17).

## Capture-split continuation history, on 8.16 (Dec 2026)

**Change** (`CONT_CAPT_SPLIT` 1, commit `d766cca`): each continuation
history row was kept twice, one copy for when the earlier move was quiet and
one for when it captured, so replies to a capture (recaptures, in-between
moves) and replies to a quiet move to the same square learn apart. Same
reads and updates otherwise. Bench 911736 with it on; 890519 (= 8.16) at 0.

**Result:** SPRT [0, 5] against 8.16, 4 at a time. 8+0.08 screen, stopped
at the 1,000-game cap: +115 -113 =772, Elo +0.7 +/- 9.0, LOS 56.0%, LLR
-0.43 (`~/matches/contcapt-816-stc.log`). 40+0.4 **H0** at 772 games: +47
-66 =659, **Elo -8.6 +/- 8.4**, LOS 2.3%, LLR -2.96, pentanomial
[0, 55, 295, 36, 0] (`~/matches/contcapt-816-ltc.log`).

**Promise beforehand:** 5/10. **Why it failed:** splitting halves the
updates each row gets, and continuation rows are already the sparsest of
the histories. At the longer time control the shared row's extra data was
worth more than keeping the two cases apart; most good replies to a move
on a square are good whether or not it captured.

## Main history weighted 50% in quiet ordering, on 8.16 (Dec 2026)

**Change** (`MAIN_ORDER_PCT` 50, commit `ce9c5cd`, merged onto 8.16 at
`9fa507b`): in quiet move ordering, the threat-bucketed butterfly history
counts at half weight against the continuation, low-ply and pawn tables.
Ordering only. Bench 975125 with it on; 890519 (= 8.16) at 100.

**Result:** SPRT [0, 5], 4 at a time. Against 8.15 at 8+0.08 it was
stopped at 778 games when testing moved to 8.16: +87 -92 =599, Elo -2.2
+/- 10.8, LLR -0.78 (`~/matches/mainhalf-815-stc.log`). Against 8.16 at
8+0.08, stopped at the 1,000-game screen cap: +102 -104 =794, **Elo -0.7
+/- 9.2**, LOS 44.1%, LLR -0.72, pentanomial [4, 75, 345, 71, 5]
(`~/matches/mainhalf-816-stc.log`). At or below 0, so no 40+0.4 run.

**Promise beforehand:** 4/10. **Why it failed:** with 200% clearly losing
(-15.3) and 50% even, the plain equal-weight sum of main and continuation
histories looks close to the best mix; the main table's weight is not
where ordering strength is being lost.

## Main history weighted 200% in quiet ordering, on 8.15 (Dec 2026)

**Change** (`MAIN_ORDER_PCT` 200, commit `501df60`): in quiet move
ordering, the threat-bucketed butterfly history counts at 200% against
the continuation, low-ply and pawn tables. Ordering only; history pruning
and reductions unchanged. Bench 891000 with it on; 907235 (= 8.15) at 100.

**Result:** SPRT [0, 5] against 8.15 at 8+0.08, 4 at a time, **H0** at
796 games: +75 -110 =611, **Elo -15.3 +/- 10.7**, LOS 0.25%, LLR -2.97.
Pentanomial [6, 78, 260, 53, 1] (`~/matches/mainx2-815-stc.log`). No
40+0.4 run after the clear short time control fail.

**Promise beforehand:** 5/10. **Why it failed:** the main table knows a
move's record anywhere in the tree, and the continuation tables know its
record in this exact sequence. Doubling the general record drowns out the
context, which is what tells good replies apart. With reply history at
200% also losing (-10.6), the plain sum looks close to balanced; 50% is
being tried next.

## PV-node quiet history, on 8.15 (Dec 2026)

**Change** (`EXACT_HIST_PCT` 100, commit `3153252`): the quiet histories
learned only at beta cutoffs. At a PV node that ends with an exact bound
and a quiet best move, that move now also gets the usual cutoff bonus
(main, continuation and low-ply histories) and the other quiets searched
there the usual malus. Killers unchanged. Bench 788949 with it on; 907235
(= 8.15) at 0.

**Result:** SPRT [0, 5] against 8.15, 4 at a time. 8+0.08 stopped flat at
1,460 games on the owner's call to go to 40+0.4: +182 -187 =1091, **Elo
-1.2 +/- 8.4**, LLR -1.01 (`~/matches/exacthist-815-stc.log`). 40+0.4
**H0** at 2,328 games: +168 -177 =1983, **Elo -1.3 +/- 5.0**, LOS 29.9%,
LLR -2.95, pentanomial [2, 142, 885, 133, 2]
(`~/matches/exacthist-815-ltc.log`). It led early (+8.7, LOS 96% at 520
games; +6.6, LOS 96.8% at 1,100) and then faded to even.

**Promise beforehand:** 5/10. **Why it failed:** PV nodes are a tiny share
of all nodes, so the extra updates are few, and at an exact-bound node the
best move only narrowly beat the others, so punishing those as if they had
been refuted teaches the tables noise. The early lead was a reminder that
LOS past 95% at 1,000 games can still be luck.

## Reply history weighted 200% and 50% in quiet ordering, on 8.15 (Dec 2026)

**Change** (`CONT1_ORDER_PCT` 200, commit `929dca3`): in quiet move
ordering, the continuation history keyed by the opponent's last move
(cont1) counts at 200% instead of 100%. Ordering only; history pruning
and reductions unchanged. Bench 873970 with it on; 907235 (= 8.15) at 100.

**Result:** SPRT [0, 5] against 8.15 at 8+0.08, 4 at a time, **H0** at
1,014 games: +95 -126 =793, **Elo -10.6 +/- 9.2**, LOS 1.2%, LLR -2.95.
Pentanomial [5, 93, 339, 68, 2] (`~/matches/cont1x2-815-stc.log`). No
40+0.4 run: cut after the clear short time control fail, as the owner
did for threat correction history.

**Promise beforehand:** 5/10. **Why it failed:** cont1 is the noisiest
history (one entry per piece-square pair per previous move, so few
updates each), and doubling it lets a handful of recent cutoffs outrank
the main history's long record. The clear loss says the weight matters,
so the opposite direction (50%) was tested next. Code kept with
`CONT1_ORDER_PCT`; 100 = off.

**Follow-up at 50%** (commit `7eb9a41`, bench 911094): SPRT [0, 5]
against 8.15 at 8+0.08, **H0** at 2,302 games: +253 -277 =1772, **Elo
-3.6 +/- 6.3**, LOS 13.0%, LLR -2.96. Pentanomial [13, 193, 757, 181, 7]
(`~/matches/cont1half-815-stc.log`). Both directions lose, so 100% (the
plain sum) is about right. Switched off (`CONT1_ORDER_PCT` 100), bench
907235.

## Quiet-check ordering, on 8.14 (Dec 2026)

**Change** (`CHECK_ORDER` 8000, commit `917642c`): in quiet move ordering,
a quiet move that gives check and does not lose material by SEE gains
8000 on its history score (about a third of a full main-history entry), so
safe checks are tried before quiets of similar history. Hash move, killers
and the late checks-only stage unchanged. Bench 844858 with it on; 867311
(= 8.14) with it off.

**Result:** SPRT [0, 5] against 8.14, 4 at a time.
- 8+0.08: stopped on the owner's word at 3,422 games: +422 -410 =2590,
  Elo +1.2 +/- 5.3, LOS 67.3%, LLR -0.87. Pentanomial
  [16, 288, 1091, 300, 16] (`~/matches/checkorder-814-stc.log`).
- 40+0.4: **H0** at 1,942 games: +151 -163 =1628, **Elo -2.2 +/- 5.5**,
  LOS 22.2%, LLR -2.95. Pentanomial [2, 123, 731, 115, 0]
  (`~/matches/checkorder-814-ltc.log`).

**Promise beforehand:** 5/10. **Why it failed:** about neutral. Checks
that are good already earn high history and continuation history, so the
fixed bonus mostly lifts the useless ones (spite checks that are simply
answered), and `gives_check` plus SEE on every quiet costs some speed.
Switched off (`CHECK_ORDER` 0), bench back to 867311 before the 8.15
merge.

## Hash replacement slack for PV nodes alone, on 8.14 (Dec 2026)

**Change** (`TT_PV_FRESH` 2, commit `67dd3c7`): a PV node's result may
replace a stored entry of the same position up to `TT_FRESH_MARGIN` + 2
plies deeper (instead of + 0). Already coded; an earlier run on 8.3.2 was
stopped at 80 games. Bench 896598 with it on; 867311 (= 8.14) with it off.

**Result:** SPRT [0, 5] against 8.14, 4 at a time.
- 8+0.08: stopped at 2,640 games under the "+1 or less after 2,500" rule:
  +306 -316 =2018, **Elo -1.3 +/- 6.0**, LOS 33.4%, LLR -2.02. Pentanomial
  [4, 251, 829, 223, 13] (`~/matches/ttpvfresh-814-stc.log`).
- 40+0.4: stopped on the owner's word (start a new idea) at 260 games:
  +17 -22 =221, Elo -6.7 +/- 14.6, LOS 18.4%, LLR -0.82. Pentanomial
  [0, 18, 99, 13, 0] (`~/matches/ttpvfresh-814-ltc.log`).

**Promise beforehand:** 4/10. **Why it failed:** neutral. 8.4.1's
`TT_FRESH_MARGIN` 3 already lets nearly-as-deep results replace older
ones everywhere; two more plies for PV nodes only trades a few deeper
entries for fresher ones and makes no measurable difference. Switched off
(`TT_PV_FRESH` 0), bench back to 867311.

## Threat correction history, on 8.14 (Dec 2026)

**Change** (`CORR_THREAT_RATE` 20, commit `e698e66`): turns on the
seventh correction-history table, already in the code but never tested.
It is keyed by a hash of which of the side to move's pieces (not pawns or
king) the opponent attacks, learns at 20% of the pawn table's speed (the
non-pawn tables' rate) and is held within +/-32 cp. Bench 870260 with it
on; 867311 (= 8.14) with it off.

**Result:** SPRT [0, 5] against 8.14, 4 at a time.
- 8+0.08: **H0** at 966 games: +98 -134 =734, **Elo -13.0 +/- 9.8**, LOS
  0.5%, LLR -2.98. Pentanomial [4, 101, 308, 67, 3]
  (`~/matches/corrthreat-814-stc.log`).
- 40+0.4: stopped on the owner's word at 344 games after the short time
  control's H0: +24 -25 =295, Elo -1.0 +/- 13.0, LOS 43.9%, LLR -0.40.
  Pentanomial [0, 22, 129, 21, 0] (`~/matches/corrthreat-814-ltc.log`).

**Promise beforehand:** 4/10. **Why it failed:** most positions have no
piece attacked, so they all share one entry, which then acts as a global
bias on every quiet position's evaluation and drifts with whatever was
searched last; the attacked-piece patterns are also already seen by the
network and the quiescence search. A key that leaves out the empty set,
or a lower rate, might do better but was not tried. Switched off
(`CORR_THREAT_RATE` 0), bench back to 867311.

## Separate quadratic quiet-history bonus and malus, on 8.13 (Dec 2026)

**Change** (`HIST_CURVE` 1, commit `300d61b`): the quiet history updates
(main, continuation, pawn, low-ply) at a beta cutoff stop using the shared
linear bonus and get their own curves, quadratic in depth: bonus
`16 d^2 + 240 d - 40` capped at 2461, and for the quiets searched before
the cutoff move a separate, slightly larger malus `18 d^2 + 264 d - 40`
capped at 2700. Smaller than the linear bonus at depth 1-4 and steeper
after. Capture history kept the linear bonus. Bench 934684 with it on;
916278 (= 8.13) with it off. Written from scratch (not the SPSA-tuned
curve on `phase2-hist-bonus-curve`).

**Result:** SPRT [0, 5] against 8.13, 4 at a time.
- 8+0.08: stopped unresolved at 2,260 games on the owner's word to move
  to 40+0.4: +273 -258 =1729, Elo +2.3 +/- 6.4, LOS 76.0%, LLR -0.09.
  Pentanomial [9, 183, 730, 200, 8] (`~/matches/histcurve-813-stc.log`).
- 40+0.4: **H0** at 1,354 games: +93 -110 =1151, **Elo -4.4 +/- 6.7**,
  LOS 9.9%, LLR -3.01. Pentanomial [4, 84, 514, 75, 0]
  (`~/matches/histcurve-813-ltc.log`).

**Promise beforehand:** 5/10. **Why it failed:** flat at the short time
control and slightly worse at the long one. The deeper cutoffs dominate
at 40+0.4, and there the steeper curve with a heavier malus pushes
history values to the cap faster, so ordering reacts to the most recent
deep cutoffs and forgets more. Together with 8.9's lighter malus (75%,
lost) this suggests the shared linear bonus/malus is close to right as
it is. Switched off (`HIST_CURVE` 0); after merging 8.14, bench 867311
(= 8.14).
## History-aware quiet futility, on 8.16 (Dec 2026)

**Change** (`FUT_HIST_DIV` 128, `FUT_HIST_CLAMP` 200 in `src/search.cpp`,
commit `9e7d8ee`; owner's idea): quiet futility decided per move instead
of once per node: the margin is raised by the move's quiet history (main
+ continuation 1, 2 and 4, as history pruning uses) / 128, clamped to
+/-200 cp, so quiets with a good record are spared and ones with a bad
one pruned sooner. The remaining quiets are skipped wholesale only when
even +200 can't reach alpha. Bench 890519 -> 949353 (+6.6%).

**Result:** SPRT [0, 5] against 8.16 at 40+0.4, 4 at a time (no 8+0.08
screen, by the owner's new rule): **H0 accepted** at 1,632 games, +114
-127 =1391, **Elo -2.8 +/- 5.8**, LOS 17.6%, LLR -2.95. Pentanomial
[2, 96, 633, 83, 2] (`~/matches/futhist-ltc.log`).

**Prior:** 5/10.

**Commentary:** flat to slightly worse. Sparing good-history quiets at
nodes already 200+ cp short of alpha costs 6.6% more nodes for little,
and the moves pruned sooner were mostly already late in the order (LMP
and history pruning catch them). `FUT_MARGIN` was tuned for a uniform
margin; a smaller divisor or one-sided clamp (spare only, never prune
sooner) are untried. Off (`FUT_HIST_DIV` 0, bench 890519 = 8.16).

## Countermove heuristic (two versions), on 8.16 (Dec 2026)

**Change** (`COUNTER_MOVE` 1 in `src/search.cpp`, commit `30586c5`, own
code): a table by the opponent's last move (piece * 64 + to, as the
continuation history's index) holding the quiet move that last caused a
beta cutoff in reply to it; `MovePicker` tries it right after the two
killers (as a third killer slot; ranked just below the killers when a
push promotion delays them). Ordering only, not in LMR. Bench 890519 ->
873737 (-1.9%).

**Result:** 8+0.08 screen, SPRT [0, 5], 4 at a time, stopped at the
1,000-game cap: +106 -128 =766, **Elo -7.6 +/- 10.0**, LOS 6.8%, LLR
-1.93. Pentanomial [7, 96, 312, 82, 3] (`~/matches/counter-stc.log`).
Not run at 40+0.4 (failed the screen).

**Prior:** 4/10.

**Commentary:** worse. The continuation history after the opponent's
move (cont1) already holds this information, graded instead of a single
last-cutoff move, so a fixed slot ahead of all history-ordered quiets
mostly displaces better-scored moves. Off (`COUNTER_MOVE` 0, bench
890519 = 8.16).

**v2** (`COUNTER_BONUS` 8000, commit `b01877e`): no early slot; the
countermove instead gets +8000 on its quiet-ordering score (the history
sum, each table within about +/-15000), so it competes with the
history-ordered quiets. Bench 964119 (+8%). 8+0.08 screen, SPRT [0, 5],
stopped at the 1,000-game cap: +110 -121 =769, **Elo -3.8 +/- 10.1**,
LOS 22.9%, LLR -1.19. Pentanomial [8, 85, 323, 78, 6]
(`~/matches/counter2-stc.log`). Also flat to worse: the table adds
nothing the continuation history doesn't already know. Both off
(`COUNTER_MOVE` 0, `COUNTER_BONUS` 0, bench 890519).

**Update (Dec 27): v2 accepted as 8.17.** Re-tested straight at 40+0.4
(the owner dropped 8+0.08 screens): +3.7 +/- 4.0 vs 8.16, LOS 96.4% at
3,098 games (see CHANGELOG.md). Only v1 (`COUNTER_MOVE`) stays rejected.

## Optimism, on 8.14 (Dec 2026)

**Change** (`OPT_MAX` 30, commit `b63f753`, own design): the static
evaluation is shifted toward the side the engine plays by
30 * s / (|s| + 150) centipawns, s = the last finished depth's score
(mirror shift for the opponent), faded by the material left (factor
(40 + m) / 118). Since a uniform shift changes nothing, the effect is to
keep pieces on and avoid draws when ahead, and welcome trades and draws
when behind. Bench 871258 with it on; 867311 (= 8.14) with it off.

**Result:** SPRT [0, 5] against 8.14 at 40+0.4, 4 at a time, **H0** at
2,388 games: +187 -197 =2004, **Elo -1.5 +/- 5.0**, LOS 28.6%, LLR -2.98.
Pentanomial [2, 154, 891, 146, 1] (`~/matches/optimism-ltc.log`). It led
early (+7.9 at 220 games, +4.4 at 940) and drifted to zero.

**Promise beforehand:** 5/10. **Why it failed:** neutral. In self-play
both sides are equally strong, so playing on in won positions and
steering toward trades in lost ones gains little; the material fade also
leans against simplifying when ahead, which usually helps convert. A
version scaled by game phase in the other direction, or tested against a
weaker opponent, might behave differently. Switched off (`OPT_MAX` 0),
bench back to 867311, ctest 7/7.

## Trend-shifted aspiration window, on 8.13 (Dec 2026)

**Change** (`ASP_TREND_PCT` 50, commit `bb18611`): the first aspiration
window at each depth is centred not on the last depth's score but half the
last change further along (at most the window's half-width), on the idea
that a rising score keeps rising. Bench 876420 with it on; 916278 (= 8.13)
with it off.

**Result:** SPRT [0, 5] against 8.13, 4 at a time. At 8+0.08 it was
stopped by the owner at 2,240 games: +247 -259 =1734, Elo -1.9 +/- 6.5,
LLR -2.00. At 40+0.4, **H0** at 1,872 games: +131 -142 =1599, **Elo -2.0
+/- 5.4**, LOS 23.0%, LLR -2.95. Pentanomial [1, 111, 724, 98, 2]
(`~/matches/asptrend-stc.log`, `~/matches/asptrend-ltc.log`).

**Promise beforehand:** 4/10. **Why it failed:** neutral to slightly
negative. The 16-centipawn window is already narrow, and the score's
change between depths is mostly odd-even noise rather than a trend, so
shifting the centre caused about as many extra re-searches as it saved.
Switched off (`ASP_TREND_PCT` 0) in `b63f753`.

## Pairwise net v23 (pairwise -> 16 -> 32 -> 1), on 8.13 (Dec 2026)

**Change:** network only. bullet `train --arch pairwise`: 1536 units
clipped (not squared), unit i x unit i + 768 on each side, then 16 and
32 clipped units to the output, one set per output bucket (the engine's
version-4 extra-layer path). First layer warm-started from 8.6's
(`e2nn_to_bullet.py --ft-only`), extra layers from scratch; 150
superbatches on the 1.77B positions, LR 1e-3 cosine to 1e-5, result
weight 0.4. Final running loss 0.00610. Scale about 8.6's (slope 0.945,
correlation 0.979 on 500 positions).

**Result:** SPRT [0, 5] against 8.13 at 8+0.08, 4 at a time: **H0
after 646 games, -20.5 +/- 12.0**, +58 -96 =492, pentanomial
[5, 70, 207, 40, 1] (`matches/sprt-v23-8s.log`). At 40+0.4 (4 cores), stopped by hand after 182 games:
-19.1 +/- 21.6 (+16 -26 =140, pentanomial [1, 18, 63, 8, 1], LLR -0.79,
`matches/sprt-v23-40s.log`); the same deficit as at 8s, so more time does not help.

**Speed:** about 10-15% fewer nodes/s than 8.6's net (bench, noisy VM;
callgrind +10% instructions a node). The trained first layer is far
denser than 8.6's: 33% of units above 0 (8.6: 8%) and 6% of pairwise
products non-zero (1%), so the first extra layer, which skips zero
inputs, has about 6x the work. A test net with 8.6's first layer and
random extra layers had looked as fast as 8.6.

**Commentary:** the speed costs perhaps 5-8 Elo at 8+0.08, so most of
the -20 is the evaluation itself. As with the 256-unit `--layers` test,
lower loss did not become better play. Untried: a longer run (300+
superbatches) or a second warm start from v23; pairwise straight to the
output without the extra layers; a sparsity penalty on the first layer.
## Combined candidate: pruning SPSA values + optimism (+ v24 net), on 8.14 and 8.15 (Dec 2026)

**Change** (owner's idea; commit `202d6de` on `claude/swarm-lmr`):
the pruning swarm's 30+0.3 SPSA values (20 search margins, from `6c73bf3`
on `claude/swarm-pruning`) together with optimism (`OPT_MAX` 40) and, first,
the v24 net. Bench 922315.

**Result:** SPRT [0, 5] at 8+0.08, 4 at a time:
- against 8.14 (with v24 built in): stopped at 2,640 games, +297 -300 =2043,
  **Elo -0.4 +/- 5.8**, LLR -1.63, Ptnml [14, 210, 867, 223, 6]
  (`~/matches/combo-814-stc.log`). Stopped when v24 was released as 8.15.
- against 8.15 (SPSA values + optimism only): killed by the owner at 2,060
  games, +214 -205 =1641, **Elo +1.5 +/- 6.3**, LOS 68%, LLR -0.47,
  Ptnml [7, 151, 704, 162, 6] (`~/matches/combo-815-stc.log`).

**Promise beforehand:** 6/10. **Why it failed:** the parts did not add up.
Optimism alone was +4.2 at 8+0.08 and v24 alone +6.1 at 40+0.4, but the
combination was flat. The SPSA values were tuned on 8.12 with the old net
and no optimism; optimism shifts static evals by up to 40 cp, which moves
exactly the pruning margins (RFP, futility, SEE) the tune had set, so the
tuned margins likely no longer fit. SPSA values reverted on the branch;
optimism alone goes back to its own 40+0.4 test.

## Seventh-rank pawn push extension, on 8.14 (Dec 2026)

**Change** (`PUSH7_EXT_DEPTH` 6, commit `300bda7`): a non-promoting pawn
move to its seventh rank that does not lose material (SEE >= 0) gets one
ply more while the remaining depth is below 6, when no other extension
applied. Bench 889486 with it on; 867311 (= 8.14) with it off.

**Result:** SPRT [0, 5] against 8.14 at 8+0.08, 4 at a time, **H0** at
2,542 games: +248 -268 =2026, **Elo -2.7 +/- 5.8**, LOS 17.8%, LLR -2.95.
Pentanomial [4, 221, 848, 187, 11] (`~/matches/push7-814-stc.log`). Not
run at 40+0.4.

**Promise beforehand:** 4/10. **Why it failed:** neutral to slightly
negative. The check extension, singular extensions and the net's own
passed-pawn knowledge already see most of these pushes; the extra ply was
spent on many pushes that were never dangerous (blocked or easily stopped
pawns), costing more nodes (+2.6% bench) than the few promotions it found
earlier were worth. Switched off (`PUSH7_EXT_DEPTH` 0), bench back to 867311.

## Capture-history pruning in quiescence, on 8.12 (Dec 2026)

**Change** (`QS_CHIST_PRUNE` 6000, commit `d80792c`): out of check in
quiescence, once one capture has been searched, later captures whose
capture history is below -6000 are skipped (after the SEE filter). Bench
877149 with it on; 882458 (= 8.12) with it off.

**Result:** SPRT [0, 5] against 8.12 at 40+0.4, 4 at a time, **H0** at
2,684 games: +202 -209 =2273, **Elo -0.9 +/- 4.7**, LOS 35.3%, LLR -2.95.
Pentanomial [2, 168, 1008, 163, 1] (`~/matches/qschist-812.log`).

**Promise beforehand:** 5/10. **Why it failed:** neutral. The SEE filter
already drops most bad captures in quiescence, so skipping the remaining
low-history ones saved little search (bench only -0.6%) and the odd
skipped tactic cost about as much as it saved. Switched off
(`QS_CHIST_PRUNE` 0), bench back to 882458.

## 2-entry and 3-entry TT buckets with generation aging, on 8.12 (Dec 2026)

**Change:**
- **2-entry 24-byte buckets** (`phase2-tt2-buckets`, commit `d5f30f1`): packed two 12-byte `TTEntry` slots (full 32-bit key tag, 6-bit generation + 2-bit `Bound` in `genbound`) into each 24-byte `TTBucket`, replacing empty slots or the lower `depth - 8 * age`. Bench 882458 -> 916708.
- **3-entry 32-byte buckets** (`claude/zealous-hopper-pz6olf`, commit `75c0501`): packed three 10-byte `TTEntry` slots (16-bit key tag, 2-byte padding) into each 32-byte `TTBucket`. Bench 882458 -> 917275.

**Result:**
- **2-entry** vs 8.12 at 40+0.4 (64 MB, laptop 8 cores, SPRT [0, 5]): **H0 accepted** at 1,174 games, +106 -134 =934, **-8.3 +/- 8.3 Elo**, LOS 2.6%, LLR -2.96, pentanomial [5, 101, 400, 79, 2].
- **3-entry** vs 8.12 at 40+0.4 (Claude session): also failed.

**Prior:** 7/10.

**Commentary:** single-slot Lemire fast-range indexing already achieves high slot utilization at 64 MB, and 2-slot/3-slot buckets add probing/replacement overhead (plus 24-byte cache-line straddling or 16-bit tag collisions) while enlarging the tree (+3.9% bench nodes) without a net Elo gain.

## Capture-history-modulated SEE threshold in `GOOD_CAPTURES`, on 8.12 (Dec 2026)

**Change** (`phase2-capt-hist-see`, commit `57798c5`; `CAPT_SEE_DIV` 128, `CAPT_SEE_OFFSET` 20): in `MovePicker::GOOD_CAPTURES`, replaced the fixed `0` SEE threshold with `see_thresh = -CAPT_SEE_OFFSET - capt_history / CAPT_SEE_DIV` so strongly negative capture history demotes equal trades (`SEE == 0`) to `BAD_CAPTURES` and strongly positive capture history promotes sacrifices ahead of quiet moves. Bench 882458 -> 923599.

**Result:** SPRT [0, 5] vs 8.12 at 40+0.4 (64 MB, laptop 8 cores): **stopped by the owner** at 336 games, +27 -46 =263, **-19.7 +/- 16.6 Elo**, LOS 1.0%, LLR -1.47, pentanomial [3, 34, 111, 19, 1].

**Prior:** 6/10.

**Commentary:** `MovePicker::score_tactical` already orders captures using capture history (`capt_history / CAPT_HIST_DIV`), so promoting `SEE < 0` sacrifices ahead of killers and good quiets (or demoting `SEE == 0` trades behind all quiets) hurts move ordering and bloats the tree (+4.7% bench nodes).

## Clock by score change since our last move, on 8.4 (Dec 2026)

**Change** (`TM_MOVE_DROP_PER_CP` 1, commit `d4f2e03`, merged onto 8.4 at
`6b9dec8`): the soft time limit grows 1% per centipawn that this depth's
score is below our previous search's final score (two plies earlier, same
side), at most +40% (`TM_MOVE_DROP_MAX`), and shrinks by as much when the
score has risen, at most -20% (`TM_MOVE_RISE_MAX`), as Stockfish's
falling-eval factor does across moves. Timed searches only, not on mate
scores. Bench unchanged (1096068 on 8.4); clock only.

**Result:** SPRT [0, 5] against 8.4 at 40+0.4, 4 at a time, **killed by
the owner** at 602 games: +45 -49 =508, **Elo -2.3 +/- 9.7**, LOS 32.1%,
LLR -0.95. Pentanomial [0, 37, 233, 29, 2]
(`~/matches/movedrop-84.log`). Earlier legs on older baselines: vs
8.3.1, 1,520 games, +121 -115 =1284, +1.4 +/- 6.3, LLR -0.54
(`~/matches/movedrop-831.log`); vs 8.3.2 (withdrawn), 100 games,
+38 +/- 26.

**Prior:** 4/10.

**Commentary:** flat over about 2,100 games in all. The engine already
adds time for a score drop within the current search (`TM_DROP_PER_CP`)
and for an unstable best move, so a drop measured across moves is mostly
the same signal counted twice; the saving on rising scores may also cut
time in positions where the opponent has just blundered and precision
still matters. Off (`TM_MOVE_DROP_PER_CP` 0, bench 1096068 = 8.4).

**Phase 2 status (8.9, Dec 17):** butterfly main history (#3a) was accepted as
8.9 (`CHANGELOG.md`), so nothing new to log here. The two Phase 2 rejections
below were measured against 8.7/8.8, and their code predates the butterfly table.

## Lesser-attacker quiet ordering, on 8.10 (Dec 2026)

**Change** (branch `claude/swarm-ordering`, commit `adf1d6a`): in quiet move
ordering (`src/movepick.cpp`, `score_quiets` and `score_moves`), a knight,
bishop, rook or queen move gets +`ESCAPE_ORDER` (4000; times 1, 1.5, 2 for
minor, rook, queen) when it leaves a square attacked by a cheaper enemy piece
for one that isn't, and the same as a penalty when it steps onto such a square.
Pawns count as cheaper than minors, pawns and minors than rooks, and pawns,
minors and rooks than the queen. Bench 890946 -> 894336.

**Result:** SPRT [0, 5] against 8.10 at 40+0.4: **H0 accepted** at 2,212
games, +155 -163 =1894, **-1.3 +/- 4.9 Elo**, LOS 30.8%, LLR -2.96,
pentanomial [2, 122, 867, 112, 3] (`~/matches/escape-810.log`; resumed once
from `config.json` after a container restart at 698 games).

**Prior:** 4/10.

**Commentary:** flat. 8.4's threat history already buckets the main history
by whether the from and to squares are attacked, so it learns most of this per
position; the static bonus on top mostly re-orders moves the history already
placed. A value-aware threat bucket (attacked by a cheaper piece, rather than
by anything) inside the history tables would be the version to try if this is
revisited, not a fixed bonus.

## Quiet check-escape pruning in quiescence, on 8.11 (Dec 2026)

**Change** (commit `cd7aed3`; code kept but off as `QS_EVASION_PRUNE` 0): in
check in quiescence, once one evasion has been searched and the score is
not a mate, quiet evasions that lose material by SEE are skipped. Own
implementation. Bench 882458 -> 881970.

**Result:** SPRT [0, 5] against 8.11 at 40+0.4 (cloud, 4 cores): stopped by
the owner at 1,738 games, +104 -111 =1523, **-1.4 +/- 5.3 Elo**, LOS 30.2%,
LLR -2.63 (near H0).

**Promise beforehand:** 5/10. **Why it failed:** it only touches the rare
in-check quiescence nodes, so the node savings (0.06% in bench) are too
small to matter, and skipping a losing block can miss the only defence.

## Upcoming repetition (cycle detection), on 8.10 (Dec 2026)

**Change** (branch `claude/clever-hamilton-9d52iy`, commit `dc3ef82`; code kept
but off as `UPCOMING_REP` 0 in 8.11): a hash table of every reversible
non-pawn move keyed by its Zobrist change lets `Position::has_upcoming_repetition`
spot nodes where the side to move can step straight back into a position
from 3+ plies ago (path between the squares empty); there alpha is raised to
the draw score. Own implementation. Bench 890946 -> 876982.

**Result:** SPRT [0, 5] against 8.10 at 40+0.4 (cloud, 4 cores): **H0
accepted** at 1,340 games, +93 -107 =1140, **-3.6 +/- 6.3 Elo**, LOS 12.8%,
LLR -2.99.

**Promise beforehand:** 6/10. **Why it failed:** the engine already scores
repetitions exactly once they happen, and at 40+0.4 the earlier draw bound
seems to cut lines where the side to move should play on; no node savings
large enough to pay for it.

## Hanging late quiet reductions, on 8.11 (Dec 2026)

**Change** (`SEE_LMR` 1, commit `ef8c576` on `claude/swarm-lmr`): a late
quiet move whose static exchange is below zero (checked before the move
is made: the moved piece can be won) gets one more ply of reduction.
Bench on 8.11: 882458 -> 883428 (most such moves are already removed by
SEE pruning near the leaves, so it fires rarely).

**Result:** SPRT [0, 5] against 8.11 at 40+0.4, 4 at a time: **H0
accepted** at 906 games, +60 -77 =769, **Elo -6.5 +/- 7.7**, LOS 4.8%,
LLR -2.97. Pentanomial [3, 52, 357, 41, 0] (`~/matches/seelmr-811.log`).

**Prior:** 4/10.

**Commentary:** a loss. The quiets that hang a piece yet survive SEE
pruning are mostly deep-node sacrifices and moves into defended squares
that work tactically (discovered attacks, deflections, pins the exchange
test can't see); those are exactly the late moves that sometimes refute
the line, and reducing them further hides them. History already demotes
the ones that keep failing.

## All-node memory reductions, on 8.10 (Dec 2026)

**Change** (`TT_ALL_LMR` 1, `TT_ALL_LMR_DEPTH` 3, commit `45a5ee9` on
`claude/swarm-lmr`, merged onto 8.10 in `bbfb002`): at a non-PV node whose
table entry is an upper bound at or below alpha, from a search at most 3
plies shallower (too shallow to cut off), every move failed low last
time, so late quiet moves get one more ply of reduction. Bench on 8.10:
890946 -> 771450 (-13% nodes).

**Result:** SPRT [0, 5] against 8.10 at 40+0.4, 4 at a time: **H0
accepted** at 1,298 games, +83 -97 =1118, **Elo -3.8 +/- 6.3**, LOS
12.3%, LLR -2.94. Pentanomial [1, 76, 509, 62, 1]
(`~/matches/ttall-810.log`; resumed once from `config.json` after a
container restart at game 660).

**Prior:** 5/10.

**Commentary:** a small loss. The entry's bound says the node failed low
at a shallower depth, which the existing cut-node reduction and the
history term already capture for most of these moves; a whole extra ply
on top over-reduces the few late quiets that do refute the deeper
search. A fractional (half-ply) version or one limited to cut nodes
might break even, but the 13% node saving did not turn into strength.

## Deeper RFP (depth 7) + centi-ply LMR100 with fractional history, on 8.8 (Dec 2026)

**Change** (branch `phase2-rfp-lmr100`, commit `915b3cb`): raised `RFP_DEPTH`
from 4 to 7 (keeping `RFP_MARGIN` 72 and `IMPROVING_RFP` 53) and switched quiet
and capture LMR to centi-ply `LMR100` accumulation with smooth fractional
history scaling (`history * 100 / LMR_HISTORY`, clamped `[-200, 200]`),
removing the redundant truncated integer `LMR` table. Bench 1009314 -> 948944
(-6.0% nodes).

**Result:** SPRT [0, 5] against 8.8 (`SpeedupsV2`) at 8+0.08: **H0 accepted**
at 1,274 games, +148 -186 =940, **-10.4 +/- 9.0 Elo**, LOS 1.2%, LLR -2.96,
pentanomial [6, 137, 390, 97, 7].

**Prior:** 6/10.

**Commentary:** clear loss when combined. Either deeper RFP at linear 72 cp/ply
over-prunes at depths 5-7, or centi-ply fractional history shifts effective
reductions off the SPSA-tuned integer `LMR_BASE`/`LMR_DIV`/`LMR_HISTORY`
optimum (or both). Worth testing each half separately if revisited.

## lmr_depth for quiet futility and history pruning, on 8.7 (Dec 2026)

**Change** (branch `phase2-lmr-depth-pruning`, commit `125ed9c`): computed
expected reduced depth `lmr_depth` (after base + cut-node + tt-noisy +
non-improving LMR) before quiet futility and history pruning, using `lmr_depth`
in place of `depth` for both depth limits and margins. Bench 1027955 ->
1041374.

**Result:**
- **8+0.08** vs 8.7 (cloud, SPRT [0, 5]): stopped at 1,460 games, +196 -188
  =1076, **+1.9 +/- 8.9 Elo**, LOS 66.3%, LLR -0.15.
- **40+0.4** vs 8.7 (laptop 16 cores, SPRT [0, 5]): stopped by the owner at
  4,962 games, +453 -435 =4074, **+1.3 +/- 3.8 Elo**, LOS 74.3%, LLR -1.66,
  pentanomial [12, 325, 1788, 345, 11].

**Prior:** 7/10.

**Commentary:** flat (~+1 Elo at best over 5,000 LTC games). With `FUT_DEPTH` 6
and `HIST_PRUNE_DEPTH` 3 already tuned on plain `depth`, pruning deeper reduced
quiets did not add meaningful strength without retuning the margins.

## Bullet net from scratch, 8 king buckets, 1536 units (Dec 2026)

The first net trained on bullet (scripts/bullet, 8.x's recipe): 8 king
buckets (train.py's KING_MAPS[8]), 1536 hidden units, 250 superbatches of
100M positions (about 21 passes over the 1.16B positions), cosine LR 1e-3 to
1e-5, no EMA (bullet has none), from scratch. 13.5 h on the laptop's A2000
(about 500k positions/s, 3.4x train.py).

On 8.3's scale without rescaling (mean |eval| 147 cp for both; correlation
0.965 with 8.3's evaluations), same speed in play.

SPRT against 8.3, 8+0.08, bounds 0/5, stopped at 420 games:
+52 -75 =293, **-19.1 +/- 17.0 Elo**, LLR -1.36. Worse.

Not settled by this: whether bullet, 8 buckets on this much data, the
missing EMA, or starting from scratch (8.3 is the end of a chain of warm
starts) costs the Elo. Next: the same run with 4 buckets, and warm starts
from 8.3 (`train --init-from`, scripts/nnue/e2nn_to_bullet.py).

**4 buckets, same run otherwise** (v19-k4): on 8.3's scale (mean |eval| 145
vs 147 cp), stopped at 740 games: +95 -114 =531, **-8.9 +/- 12.0 Elo**,
LLR about -1.5. Bullet from scratch comes within a few Elo of train.py's
chain (likely the missing EMA), so most of the 8-bucket net's -19 was the
extra buckets on 1.16B positions. Bullet is fit for the bigger runs.

## Null-move table guard, on 8.3.1 / 8.3.2 (Dec 2026)

**Change** (`NULL_TT_GUARD` 1, commit `b88b3b9` on
`claude/swarm-pruning`): no null move when the table entry for the
position is an upper bound below beta. The same idea was tested
separately against 8.4 (entry "Null-move table guard" further down,
commit `aecf972`). Bench 1003661 -> 1145880 on 8.3.1, 968350 -> 1011959
on 8.3.2.

**Result:** SPRT [0, 5] against 8.3.1 at 40+0.4, 4 at a time, stopped
at 2,500 games when 8.3.2 was released: +229 -201 =2070, **Elo +3.9 +/-
5.1**, LOS 93.3%, LLR 1.03, pentanomial [3, 147, 924, 171, 5]
(`~/matches/nmpguard-831.log`). It peaked at +12.6 (LLR 2.75) after 880
games and drifted down from there. Restarted against 8.3.2, stopped
after 80 games (+8 -4 =68, LLR 0.40; `~/matches/nmpguard-832.log`) when
8.4 turned out to be the current best. Against 8.4 (other session): H0
after 1,050 games, -7.0 +/- 7.8, LLR -2.95.

**Prior:** 5/10.

**Commentary:** mildly positive on 8.3.1 but never reached H1 in 2,500
games, and clearly negative on 8.4, whose threat history changes move
ordering and so which positions fail low. The guard blocks null moves
using upper bounds of any depth; with more nodes in the bench (+14% on
8.3.1, +19% on 8.4) it gives back about what it gains. A depth-limited
version (only bounds at least as deep as the null search) would be a
different twist, but the evidence across two baselines is weak. Off
(`NULL_TT_GUARD` 0).

## Re-search continuation history, on 8.4 (Dec 2026)

**Change** (`POST_LMR_PCT` 100, commit `58b7bdd`, merged onto 8.4 in
`79112db`; as Stockfish): a reduced late quiet move that is searched
again at full depth trains its continuation history entries (one, two
and, when on, four plies back) on that second search: the usual cutoff
bonus for its depth when it beats alpha again, the same against it when
it doesn't. Bench on 8.4: 1096068 -> 1106787.

**Result:** SPRT [0, 5] against 8.4 at 40+0.4, 4 at a time, killed by
the owner at 460 games: +29 -44 =387, **Elo -11.3 +/- 11.3**, LOS 2.5%,
LLR -2.03. Pentanomial [0, 37, 171, 22, 0]
(`~/matches/postlmr-84.log`). Earlier legs, each stopped when a new
baseline was released: 518 games against 8.3.1, +46 -47 =425, -0.7 +/-
11.8 (`~/matches/postlmr-831.log`); 98 games against 8.3.2 (withdrawn),
+11 -5 =82 (`~/matches/postlmr-832.log`).

**Prior:** 5/10.

**Commentary:** a loss on 8.4. Most re-searched moves fail low again,
so the change is mostly an extra malus on late quiets that already got
one at the next cutoff, which counts their failures twice. With 8.4's
threat history now steering the same moves' ordering and reductions,
the extra noise in the continuation tables seems to hurt more than on
8.3.1, where it was flat. Off (`POST_LMR_PCT` 0, bench 1096068 = 8.4).

## Fractional quiet late move reductions, on 8.3.1 (Dec 2026)

**Change** (`LMR_FRAC` 1, commit `146d1c2`): a late quiet move's
reduction adds the table's value in hundredths of a ply and a continuous
history term (history x 100 / `LMR_HISTORY`, still at most two plies
either way) before rounding down once, instead of rounding the table
value and the history term to whole plies separately. Bench 1003661 ->
1036836 (3% more nodes).

**Result:** SPRT [0, 5] against 8.3.1 at 40+0.4, 4 at a time, stopped
at 2,540 games under the +1-after-2,500 rule: +215 -209 =2116, **Elo
+0.8 +/- 5.1**, LOS 62.3%, LLR -1.23. Pentanomial [9, 148, 945, 164, 4]
(`~/matches/lmrfrac-831.log`). It sat between -0.7 and +1.5 from 560
games on.

**Prior:** 5/10.

**Commentary:** flat. Moves with good history get slightly less
reduction and bad ones slightly more, but the old rounding toward zero
was already absorbed by the tuned `LMR_BASE`, `LMR_DIV` and
`LMR_HISTORY`; a finer step without retuning those mostly moves the
same moves by fractions that rarely cross a whole ply. A fair retry
would be inside an SPSA of the three values. Off (`LMR_FRAC` 0, bench
1003661 = 8.3.1).
## Hash move in quiescence, on 8.3.1 (Dec 2026)

**Change** (`QS_TT_MOVE` 1, commit `4dbd393`): quiescence put the
table's move first when it was among its moves (captures and promotions,
or every move in check), and stored its own best move in the table
instead of none. Bench 1003661 -> 1099075.

**Result:** SPRT [0, 5] against 8.3.1 at 40+0.4, 4 at a time, stopped by
the owner at 1,482 games: +117 -128 =1237, **Elo -2.6 +/- 6.8**, LOS
23.0%, LLR -2.09. Pentanomial [5, 99, 541, 94, 2]
(`~/matches/qstt-831.log`).

**Prior:** 5/10.

**Commentary:** flat to slightly negative, with 9% more nodes in the
bench. Most-valuable-victim ordering already finds the best capture
first nearly every time in quiescence, so the table move rarely changed
the order; storing quiescence moves may instead have overwritten nothing
useful while costing table probes and a sort pass. Off (`QS_TT_MOVE` 0,
bench 1003661 = 8.3.1).

## Big-cutoff history bonus, on 8.3.1 (Dec 2026)

**Change** (`HIST_BIG_CUT` 1, commit `bc00fb8`; as Stockfish): when the
move that cuts off beats beta by more than `HIST_BIG_CUT_CP` (80 cp),
every history update at that cutoff (main, continuation, capture, and
the maluses for the moves tried before it) uses the bonus for one ply
deeper. Bench 1003661 -> 1015640.

**Result:** SPRT [0, 5] against 8.3.1 at 40+0.4, 4 at a time, killed by
the owner at 400 games: +32 -45 =323, **Elo -11.3 +/- 12.8**, LOS 4.1%,
LLR -1.52. Pentanomial [1, 31, 149, 18, 1]
(`~/matches/bigcut-831.log`).

**Prior:** 4/10.

**Commentary:** a loss. The bigger bonus also made the maluses bigger,
so quiet moves tried before a big cutoff were punished harder, though
they had nothing to do with its size. The bonus size was SPSA-tuned on
the current scale; a step of one ply is a 13% jump at depth 8 and more
at low depth, where most cutoffs are. Off (`HIST_BIG_CUT` 0, bench
1003661 = 8.3.1).

## Reverse futility softening, on 8.3.1 (Dec 2026)

**Change** (`RFP_SOFT` 1, commit `d297c77`; Stockfish does a version):
reverse futility returns (eval + beta) / 2 instead of eval (no mate
scores). The idea was that it is 8.3.1's stand pat in the main search:
both cut on the net's guess alone. Bench 1003661 -> 957214 (5% fewer
nodes).

**Result:** SPRT [0, 5] against 8.3.1 at 40+0.4, 4 at a time, **H0
accepted at 1,314 games**: +95 -112 =1107, **Elo -4.5 +/- 6.8**, LOS
9.7%, LLR -2.95. Pentanomial [4, 82, 498, 73, 0]
(`~/matches/rfpsoft-831.log`). It sat near 0 to 840 games, then slid.

**Prior:** 5/10.

**Commentary:** a mild loss. Reverse futility's margin already demands
the eval clear beta by 72 cp a ply, so the overshoot it returns is
mostly real; halving it makes the parent see a narrower refutation and
spend more effort near beta. In quiescence the stand pat has no margin,
which is why softening helped there and not here. Third softening idea
after 8.3.1 to fail (with quiescence captures, and fail-high softening
on 7.0); the stand pat looks like the only place it pays. Off
(`RFP_SOFT` 0, bench 1003661 = 8.3.1).

## Quiescence capture fail-high softening, on 8.3.1 (Dec 2026)

**Change** (`QS_FH_SOFT` 1, commit `7ea6594`; as Stockfish): the
sister of 8.3.1's stand-pat softening. When a capture in quiescence
ends at or above beta (no mate scores), the node returns (score + beta)
/ 2, and that is also what the table stores. Bench 1003661 -> 915524
(9% fewer nodes).

**Result:** SPRT [0, 5] against 8.3.1 at 40+0.4, 4 at a time, killed by
the owner at 4,420 games with LLR -2.61 (89% of the way to H0): +362
-355 =3703, **Elo +0.5 +/- 3.8**, LOS 61.2%. Pentanomial [4, 279, 1639,
282, 6] (`~/matches/qsfh-831.log`). It led by +4 at 258 games, was -3 at
540 and then sat between 0 and +2 for 3,000+ games.

**Prior:** 4/10.

**Commentary:** flat. A capture's score is real search evidence, not
the net's stand-pat guess, so halving its overshoot throws away
information. Whatever overshoot problem existed in quiescence, the
stand pat was where it lived. Like main-search fail-high softening on
7.0, the node saving did not turn into strength. Off (`QS_FH_SOFT` 0,
bench 1003661 = 8.3.1).

## Table-cutoff history, on 8.3 (Dec 2026)

**Change** (`TT_CUT_BONUS_PCT` 100, commit `54742b6`; from Stockfish):
when the table's lower bound cuts off a non-PV node and its move is
quiet, that move gets the usual cutoff bonus in its main history and both
continuation entries, as if searched. Bench 990463 -> 1078479.

**Result:** SPRT [0, 5] against 8.3 at 40+0.4, 4 at a time, killed by
the owner at 1,340 games: +105 -107 =1128, **Elo -0.5 +/- 6.6**, LOS
43.9%, LLR -1.31. Pentanomial [1, 82, 506, 80, 1]
(`~/matches/ttcut-83.log`).

**Prior:** 5/10.

**Commentary:** flat. A table cutoff mostly repeats a cutoff the move
was already rewarded for when it was searched, so the extra bonus
double-counts. Off (`TT_CUT_BONUS_PCT` 0, bench 990463 = 8.3).

## Net-accuracy margin scale, on 8.3 (Dec 2026)

**Change** (`NET_MARGIN_PCT` 83, commit `cda2fc0`): reverse futility and
futility margins x0.83 (72 -> 59 and 94 -> 78 per ply). Measured over
bench, 8.3's 1,536-unit net misses the search result by about 20% less
than 7.3's 1,024-unit net (80 against 100 cp after correction at depth
1-3; 52 against 63 at depth 4-7), so margins tuned on the older net
looked too wide. Bench 990463 -> 1049848.

**Result:** SPRT [0, 5] against 8.3 at 40+0.4, 4 at a time, killed by
the owner at 2,400 games: +190 -189 =2021, **Elo +0.1 +/- 4.9**, LOS
52.3%, LLR -1.84. Pentanomial [2, 142, 912, 141, 3]
(`~/matches/netmargin-83.log`). It started at -20 over the first 278
games, which was noise.

**Prior:** 5/10.

**Commentary:** exactly flat. The average error is smaller, but the
margins guard the tail of the error distribution, not its mean, and the
correction history already narrows it per position. Off
(`NET_MARGIN_PCT` 100, bench 990463 = 8.3).

## Prior countermove bonus, on 8.1 (Dec 2026)

**Change:** when every move at a node fails low, the opponent's quiet
move that led there gets the usual cutoff bonus for the depth in its main
history and both continuation entries from the parent's view
(`PRIOR_BONUS_PCT` 100, commit `6652a52`). Bench 1207041 -> 953059
(-21%).

**Result:** SPRT [0, 5] against 8.1 at 40+0.4, 4 at a time, killed by
the owner at 2,298 games (LLR -2.75, near H0): +204 -216 =1878, Elo -1.8
+/- 5.5, LOS 25.8%. Pentanomial [2, 165, 830, 147, 5].

**Prior:** 5/10.

**Commentary:** flat. Most fail-low nodes follow the parent's first move
(the hash move, which already orders first), so the full bonus mostly
inflated scores that needed no help and made history pruning and
reductions bite harder (-21% nodes).

**v2** (`PRIOR_BONUS_PCT` 50, `PRIOR_LATE_MOVE` 6, commit `a9f04d8`): no
bonus when the move was the parent's first, double after 6 others; bench
1191846 (-1.3%). SPRT [0, 5] against 8.1 at 40+0.4, killed by the owner
at 602 games: +57 -60 =485, Elo -1.7 +/- 10.8, LLR -0.68, LOS 37.7%.
Both versions now off (`PRIOR_BONUS_PCT` 0, bench 1207041 = 8.1). With
eval-change history in 8.1 already rewarding the opponent's good quiet
moves, a second signal about the same moves seems to add nothing.

## Bumper build of three flat ideas, on 8.0 (Dec 2026)

**Change:** `CONT_PLY4` 1 + `PAWN_HIST` 1 (ordering only) +
`CORR_MINMAJ_RATE` 20 with `CORR_MINMAJ_LIMIT_CP` 45, together (owner's
idea: several flat changes might add up). Bench 1213141 -> 1083516
(-11%). Commit `6dc64d5`; switched off again in `e28da87`.

**Result:** SPRT [0, 5] against 8.0 at 40+0.4, 4 at a time: **H0
accepted** at 1,284 games, +115 -143 =1026, Elo -7.6 +/- 8.0, LLR -2.99,
LOS 3.2%. Pentanomial [7, 105, 442, 85, 3]. Fewer draws than 8.0 vs its
variants usually gives (69% against 74%).

**Prior:** 4/10.

**Commentary:** worse than any of its parts alone (each about 0). Two of
the three change move ordering, and together they cut 11% of nodes: the
extra pruning and reductions that sharper-looking history buys seem to
cost more than the ordering gains. Flat ideas don't stack here.

## Continuation history four plies back, on 8.0 (Dec 2026)

**Change:** a fourth continuation-history row, keyed by our own previous
move (four plies back), read in move ordering, history pruning and late
move reductions next to the one- and two-ply rows and updated the same
way (`CONT_PLY4`, commit `96cfbe6`). Bench 1213141 -> 1145115. In the
bumper build (HANDOFF) for now; off (0) = 8.0.

**Result:** SPRT [0, 5] against 8.0 at 40+0.4, 4 at a time, stopped at
3,240 games (LLR -2.37, 80% of the way to H0) to free the cores for the
bumper: +285 -284 =2671, Elo +0.1 +/- 4.4, LOS 51.9%. Pentanomial [5,
203, 1199, 212, 1]. Led +5.4 at 260 games and +2.0 at 1,420.

**Prior:** 5/10.

**Commentary:** flat. It sharpens ordering (6% fewer nodes) but the one-
and two-ply rows already carry most of what it knows; at this net's
strength the gain, if any, is under 2 Elo.

## Minor-piece and major-piece correction histories, on 7.5 (Nov 2026)

**Change:** two more correction tables, keyed by both sides' knights,
bishops and kings and by both sides' rooks, queens and kings
(`CORR_MINMAJ_RATE`, `CORR_MINMAJ_LIMIT_CP`; `Position::minor_key()` /
`major_key()`). Now committed off (`CORR_MINMAJ_RATE` 0) with the
other correction values back at 8.0's (45 / 15 / 20); bench 1213141 =
8.0.

**Result:** at rate 20 vs 7.5 at 40+0.4: +1.1 +/- 4.8 over 3,240 games
(paused). Rate 10: -4.3 +/- 11.3 over 560. After an 8+0.08 SPSA of five
correction values: 0.0 +/- 4.0 over 6,744 games at 8+0.08 (H0), +1.5 +/-
5.8 over 1,860 at 40+0.4 (killed). Details in HANDOFF.

**Prior:** 5/10.

**Commentary:** flat in every version: the pawn and non-pawn tables
already cover most of what these two learn.

## Pruning half of the 40+0.4 SPSA values, on 7.6 (Dec 2026)

**Change:** only the pruning values of the full 40+0.4 SPSA result:
`FUT_BASE` -3 -> 28, `LMP_BASE` 3 -> 5, `IMPROVING_RFP` 53 -> 62,
`SEE_QUIET_MARGIN` 10 -> 13, `CAPT_LMR_BASE` 128 -> 133,
`CAPT_LMR_HISTORY` 3825 -> 4058, `ASP_DELTA` 16 -> 15 (milder futility,
late move and SEE pruning of quiet moves). Bench 1213141 -> 1267805. Not
committed.

**Result:** SPRT [0, 5] against 7.6 at 40+0.4 (2 at a time to 540
games, then 4): **H0 accepted** at 2,960 games, +253 -262 =2445, Elo
-1.1 +/- 4.8, LLR -2.97, LOS 33.3%. Pentanomial [9, 191, 1084, 192, 4].
Led +14.8 +/- 14.0 at 400 games (LOS 98%) and +9.7 at 540.

**Prior:** 5/10.

**Commentary:** flat. Its values were the steadiest in the tune, so
they were probably real optima of the SPSA's noisy objective, but worth
less than 1 Elo. The early lead was 20-60 decisive games' luck (75%
draws). With the 20+0.2 set and both halves of it, three tunes of 7.6
found nothing at 40+0.4: its search values are near their best for this
net.

## History half of the 40+0.4 SPSA values, on 7.6 (Dec 2026)

**Change:** only the six history values of the full 40+0.4 SPSA result
(entry below): `HIST_BONUS_MUL` 323 -> 292, `HIST_BONUS_SUB` 29 -> 24,
`HIST_BONUS_MAX` 2461 -> 2460, `HIST_GRAVITY` 12573 -> 10121,
`CONT_HIST_GRAVITY` 14859 -> 13856, `CAPT_HIST_GRAVITY` 26137 -> 26639.
Bench 1213141 -> 1107304. Not committed.

**Result:** SPRT [0, 5] against 7.6 at 40+0.4, 2 at a time, killed by
the owner at 540 games: +40 -55 =445, Elo -9.7 +/- 11.7, LLR -1.57, LOS
5.3%. Pentanomial [0, 48, 192, 27, 3]. The other half (pruning values)
stood at +9.7 +/- 11.7 over the same games and continues.

**Prior:** 4/10.

**Commentary:** these values wandered throughout the tune
(`HIST_GRAVITY` 12573 -> 7011 at half-way -> 10121), the mark of SPSA
following noise. They also change the scale of every history score,
which history pruning, history LMR and move ordering read through
thresholds that were not retuned with them. Likely the half that sank
the full package.

## Full 40+0.4 SPSA values (14), on 7.6 (Nov 2026)

**Change:** 7.6 with the average of the last 1,000 of 6,000 pairs of the
40+0.4 SPSA: `FUT_BASE` -3 -> 28, `LMP_BASE` 3 -> 5, `IMPROVING_RFP` 53
-> 62, `SEE_QUIET_MARGIN` 10 -> 13, `HIST_BONUS_MUL` 323 -> 292,
`HIST_BONUS_SUB` 29 -> 24, `HIST_BONUS_MAX` 2461 -> 2460, `HIST_GRAVITY`
12573 -> 10121, `CONT_HIST_GRAVITY` 14859 -> 13856, `CAPT_HIST_GRAVITY`
26137 -> 26639, `CAPT_LMR_BASE` 128 -> 133, `CAPT_LMR_HISTORY` 3825 ->
4058, `ASP_DELTA` 16 -> 15 (`NULL_DEEP_DIV` unchanged at 3). Bench
1213141 -> 1391371. Not committed (values in HANDOFF).

**Result:** SPRT [0, 5] against 7.6 at 40+0.4, 4 at a time, killed by
the owner at 1,020 games: +84 -101 =835, Elo -5.8 +/- 8.4, LLR -2.26,
LOS 8.8%. Pentanomial [4, 75, 366, 64, 1].

**Prior:** 5/10.

**Commentary:** better than the half-way values (-10.5) but still
negative. Many values ended back near 7.6; the ones that held (milder
futility and late move pruning, lower history gravity) are what the
engine plays with. A split test (pruning values vs history values) would
show whether one group carries the loss.

## Half-tuned 40+0.4 SPSA values (14), on 7.6 (Nov 2026)

**Change:** 7.6 with 14 values from the 40+0.4 SPSA at about 2,260 of
6,000 pairs (average of pairs 1,980-2,260): `FUT_BASE` -3 -> 30,
`LMP_BASE` 3 -> 5, `IMPROVING_RFP` 53 -> 70, `SEE_QUIET_MARGIN` 10 -> 11,
`HIST_BONUS_MUL` 323 -> 245, `HIST_BONUS_SUB` 29 -> 21, `HIST_BONUS_MAX`
2461 -> 2390, `HIST_GRAVITY` 12573 -> 7011, `CONT_HIST_GRAVITY` 14859 ->
17232, `CAPT_HIST_GRAVITY` 26137 -> 25231, `CAPT_LMR_BASE` 128 -> 136,
`CAPT_LMR_HISTORY` 3825 -> 4474, `ASP_DELTA` 16 -> 22 (`NULL_DEEP_DIV`
unchanged at 3). Bench 1213141 -> 1144160. Not committed: the values
live only in `scripts/tune/laptop-sprt-76-spsa40-half.ps1` and the
HANDOFF entry.

**Result:** SPRT [0, 5] against 7.6 at 40+0.4, 4 at a time: **H0
accepted** at 632 games, +37 -56 =539, Elo -10.5 +/- 9.3, LLR -2.95, LOS
1.4%.

**Prior:** 4/10.

**Commentary:** a clear loss, not flat. Half-way SPSA values are still
moving (`HIST_BONUS_SUB` swung between 0 and 40 in the averaged window),
and the largest moves (`HIST_GRAVITY` -44%, `HIST_BONUS_MUL` -24%,
`FUT_BASE` +33 cp) may be noise that the shrinking steps would undo. The
full 6,000-pair result is still to be tested before dropping these
values. Together with the 20+0.2 tune's failure (below in HANDOFF), SPSA
on 7.6 has not yet found a gain at 40+0.4.

## Improving-aware late move pruning, on 7.5 (Nov 2026)

**Change:** at improving nodes (see `IMPROVING_RFP`), late move pruning
keeps `LMP_IMPROVING_PCT` percent of its quiet-move count before pruning;
other nodes unchanged. Tested at 150. Bench 1381697 -> 1183501 (14% fewer
nodes). Now committed at 100 (off).

**Result:** SPRT [0, 5] against 7.5 at 40+0.4, 4 at a time, killed by the
owner at 1,060 games: +91 -95 =874, Elo -1.3 +/- 7.7, LLR -1.24, LOS
36.9%. Pentanomial [4, 61, 401, 63, 1].

**Prior:** 5/10.

**Commentary:** the opposite of 2.10's version (fewer quiets when not
improving, -12), and also flat: the late move pruning count looks about
right as it is, in both directions. Improving nodes already get a milder
futility margin and fewer reductions, so searching more of their late
quiets adds little.

## Pawn history v3 (ordering only, own gravity), on 7.2 (Nov 2026)

**Change** (`PAWN_HIST` 1, `PAWN_HIST_LMR` 0, `PAWN_HIST_GRAVITY` 8000
in `search.cpp`; committed with `PAWN_HIST` 0, so the code is in the
tree): pawn history in quiet move ordering only, as v1, but its updates
held to their own gravity (8000) instead of the continuation tables'
14859. Bench 1325409.

**Result:** vs 7.2 (cloud, 4 at a time):
- **40+0.4, SPRT [0, 5]: 4606 games**, +436 -435 =3735, **+0.1 +/- 4.0**,
  pentanomial [10, 319, 1645, 318, 11], **H0 accepted**. It led +7 at
  400-900 games and +4.6 at 1700, then faded to zero
  (`~/matches/pawnhist3-72.log`).
- **8+0.08, SPRT [0, 5]: 3182 games**, +409 -405 =2368, **+0.4 +/- 5.7**,
  LLR -1.22, stopped (`~/matches/pawnhist3-72-8.log`).
- **40+0.4, non-regression SPRT [-3, 1]: 800 games**, +64 -77 =659,
  -5.7 +/- 9.4, LLR -0.81; stopped by the owner, who turned it off
  (`~/matches/pawnhist3-72-nonreg.log`).

**Prior:** 6/10.

**Why it failed (likely):** neutral, not harmful. Three forms of pawn
history (v1-v3) all came out between -1 and +2 except v2's LMR use
(-20). With two continuation histories and killers, this engine's quiet
ordering seems to have little left for a pawn-structure table to add. A
lesson in reading early leads: +7 over 900 games was noise.

## Pawn history v2 (also in LMR, own gravity), on 7.2 (Nov 2026)

**Change** (`PAWN_HIST_LMR` 1 and `PAWN_HIST_GRAVITY` 8000 in
`search.cpp`, on top of `PAWN_HIST` 1; commit `ff9f111`): the pawn
history entry is also added to the history sum that scales late move
reductions (not history pruning), and its updates use their own gravity
(8000 instead of the continuation tables' 14859). Bench 1254250.

**Result:** vs 7.2 at 40+0.4 (cloud, 4 at a time, SPRT 0 / 5): **240
games**, +22 -36 =182, **-20 +/- 19**, LLR -1.10; stopped by the owner
(`~/matches/pawnhist2-72.log`). The gravity-only version
(`PAWN_HIST_LMR` 0) is tested next (`~/matches/pawnhist3-72.log`).

**Prior:** 6/10.

**Why it failed (likely):** a fourth table in the LMR sum moves
reductions too far (the divisor `LMR_HISTORY` was tuned for three); if
retried, scale it down (e.g. half weight) or retune `LMR_HISTORY`.

## Pawn history (ordering only), on 7.2 (Nov 2026)

**Change** (`PAWN_HIST` 1 in `search.cpp`; commit `d4f5f9e`, committed
off): a quiet-move history indexed by the pawn structure (1024 slots of
the pawn key x piece * 64 + to), updated with the same bonus / malus and
gravity as continuation history, added to quiet move ordering only (not
LMR or pruning). Bench 1224793 -> 1410490.

**Result:** vs 7.2 at 40+0.4 (cloud, 4 at a time, SPRT 0 / 5): **362
games**, +36 -37 =289, **-1 +/- 15**, LLR -0.28. Stopped flat to test a
fuller version (below/above: pawn history v2, also in LMR with its own
gravity) (`~/matches/pawnhist-72.log`).

**Prior:** 6/10 (standard in strong engines).

**Why it failed (likely):** ordering alone adds little once killers and
two continuation histories order the quiets; the payoff in other engines
comes mostly from its use in reductions and pruning.

## Early table evaluations without the eval cache, on the 7.1 candidate (Nov 2026)

**Change** (`TT_EVAL_EARLY` 1 in `search.cpp`, `EVAL_CACHE` 0 in
`evaluate.cpp`; the old behaviour is 0 / 1; commit `529b53f`; idea from
another session): the static evaluation was kept twice (the table and a
64K-entry per-thread eval cache) and reached the table only with the
node's result, so nodes that returned early (reverse futility, null
move, stand pat) never stored it. Now it is written to the table as soon
as it is computed, in the main search and quiescence: over the same
position, an empty slot or a quiescence entry (depth 0 or less), never
over a deeper entry; and read back whenever the key matches, whatever
the bound (quiescence now reads it too). The eval cache is switched off.
On the 7.1 candidate (SCReLU net): bench 1382932 -> 1502285; speed the
same within noise.

**Result:** vs the 7.1 candidate (cloud, 4 at a time, SPRT 0 / 5),
stopped by the owner at both time controls:
- **8+0.08: 1118 games**, +121 -149 =848 (48.75%), **-9 +/- 9**,
  pentanomial [4, 118, 342, 92, 3], LLR -2.42, close to H0
  (`~/matches/tteval-71-8.log`).
- **40+0.4: 680 games**, +55 -62 =563 (49.5%), **-4 +/- 10**,
  pentanomial [1, 48, 249, 41, 1], LLR -1.19; it led by +10 at 200-280
  games and faded (`~/matches/tteval-71-40.log`).

**Prior:** 5/10 (a tidy-up; expected neutral, possibly faster).

**Why it failed (likely):** the evaluation-only entries take the slots
of quiescence results the table could have cut off with (9% more nodes
in bench), and without the eval cache an evaluation lost from the table
must be computed again. **Untried:** the gentler half, early evaluations
written only over the same position or an empty slot, with the eval
cache kept.

## Hindsight depth, on the 7.1 candidate (Nov 2026)

**Change** (`HINDSIGHT` 1, `HINDSIGHT_EXT_RED` 3, `HINDSIGHT_CP` 175;
in the code, 0 = off; commit `44e47e3`): each ply records the LMR
reduction it gave the move being searched. At a non-PV node not in
check, a move reduced by 3+ plies where the side to move is no worse
off than the parent thought (static eval <= minus the parent's) gets a
ply more; one reduced by 2+ where the two static evals sum above
175 cp gets a ply less (as Stockfish). On the 7.1 candidate
(`claude/loving-lamport-ovy1fs` 7ffab6a, SCReLU net): bench 1382932 ->
1236749 (11% fewer nodes); with it off, bench unchanged.

**Result:** vs the 7.1 candidate (cloud, 4 at a time, SPRT 0 / 5),
stopped as flat by the owner at **40+0.4 after 738 games**, +65 -64
=609 (50.1%), **0 +/- 9**, pentanomial [2, 46, 270, 51, 0], LLR -0.44;
it sat between +6 and 0 throughout (`~/matches/hind-71.log`). Not run at
8+0.08.

**Prior:** 5/10 (Stockfish's; untried here).

**Why it failed (likely):** the two adjustments pull in opposite
directions and most of the nodes it touches are already steered by the
improving flag, cut-node and history terms in the same reductions; the
11% node saving bought no strength, as with cutoff-count reductions.

## Fail-high softening, on 7.0 (Nov 2026)

**Change** (`FH_SOFTEN` 1; in the code, 0 = off): at the end of the main
search (not quiescence), a non-mate score at or above beta at depth d
comes back as `(score * d + beta) / (d + 1)`, before the table store and
the correction-history update (as Stockfish). Bench 1277145 -> 1225070
(4% fewer nodes); with it off, bench is identical to 7.0.

**Result:** vs 7.0 (cloud, 4 at a time, SPRT 0 / 5), stopped as flat by
the owner at both time controls:
- **40+0.4: 1182 games**, +113 -116 =953 (49.9%), **-1 +/- 8**,
  pentanomial [1, 93, 407, 88, 2], LLR -1.01; it led by +6 at 340
  games and faded (`~/matches/fhsoft-70.log`).
- **8+0.08: 922 games**, +132 -139 =651 (49.6%), **-3 +/- 12**,
  pentanomial [10, 92, 261, 91, 7], LLR -0.72
  (`~/matches/fhsoft-70-8.log`).

**Prior:** 5/10 (Stockfish's; untried here).

**Why it failed (likely):** the cutoffs it softens are already lower
bounds that parents only compare against their own windows, so a
smaller margin seldom changes a decision; where it does (RFP, null move,
table cutoffs on the stored score), engine-2's margins were tuned on the
unsoftened scores.

## Was-PV reductions, on 6.9 (Nov 2026)

**Change** (`TT_PV_LMR` 1; in the code, 0 = off): each TT entry keeps a
1-bit was-PV flag (taken from the bound field, so entries stay 12
bytes), set when the position was searched on a PV or already flagged.
At non-PV nodes whose entry has the flag, late quiets and captures get
one ply less reduction (as Stockfish's ttPv). Bench 1471053 ->
1451553; with it off, bench is identical to 6.9.

**Result:** vs 6.9 (cloud, 4 at a time, SPRT 0 / 5), stopped as flat by
the owner at both time controls:
- **40+0.4: 778 games**, +67 -67 =644 (50.0%), **0 +/- 9**,
  pentanomial [2, 50, 285, 50, 2], LLR -0.54; it dipped to -12 at 380
  games and came back (`~/matches/ttpv-69.log`).
- **8+0.08: 1340 games**, +174 -175 =991 (49.96%), **0 +/- 9**,
  pentanomial [9, 122, 407, 125, 7], LLR -0.66
  (`~/matches/ttpv-69-8.log`).

**Retried at 2 plies on 7.0** (`TT_PV_LMR` 2, bench 1277145 -> 1307770):
stopped by the owner at **40+0.4 after 562 games**, +50 -57 =455
(49.4%), **-4 +/- 11**, pentanomial [1, 43, 200, 36, 1], LLR -1.02
(`~/matches/ttpv2-70.log`). No better than 1 ply.

**Prior:** 6/10 (standard in strong engines; untried here).

**Why it failed (likely):** engine-2 already reduces PV nodes by a ply
less and its history and correction terms seem to protect the same
moves; the bit may also need other was-PV uses (pruning margins, TT
cutoff rules) before it pays, as in Stockfish where ttPv feeds many
terms at once.

## Cutoff-count reductions, on 6.7 (Nov 2026)

**Change** (`CUTOFF_LMR` 1, `CUTOFF_LMR_MIN` 3; in the code, 0 = off;
commit `21faed9`): each node counts its children that ended in a beta
cutoff; once more than 3 have, its later late moves (quiets and
captures) get a ply more reduction. Bench 1626117 -> 1182891 (27% fewer
nodes).

**Result:** vs 6.7 (cloud, 4 at a time, SPRT 0 / 5), stopped as flat by
the owner at both time controls:
- **40+0.4: 982 games**, +104 -105 =773 (49.95%), **0 +/- 9**,
  pentanomial [4, 69, 343, 74, 1], LLR -0.70; it swung between -12 and
  +7 and kept coming back to zero (`~/matches/cutcnt-67-40.log`).
- **8+0.08: 618 games**, +91 -95 =432 (49.7%), **-2 +/- 14**,
  pentanomial [4, 65, 175, 61, 4] (`~/matches/cutcnt-67-8.log`).

**Prior:** 5/10 (Stockfish's cutoffCnt; untried here).

**Why it failed (likely):** the node count fell by a quarter but the
strength did not move, so the plies saved went to moves that did not
need them. History, cut-node and improving terms probably already
reduce the same late moves at such nodes.

**7.1.1 removed the switched-off code** of the singular memo, recapture
extension, history extension, corrected-eval reductions (`CORR_LMR_CP`),
near/far-miss reductions, network correction history (`CORR_NET_RATE`),
TT eval refinement (`TT_EVAL_REFINE`) and volatility history (`VOL_*`).
Each entry's commit still has it; 7.1 (`776b476`) has all of them, off.

## Extra hidden layers (`--layers 16,32`) on a 256-unit CPU net, Nov 22 2026

**Change:** after the hidden units, 16 clipped units, then 32, then the
output, one set per output bucket (network file version 4, engine code
in `src/nnue.cpp`, kept). 256 units, 10.4M positions, v15b recipe, 4
epochs, epoch 3's net, rescaled to the opponent's scale.

**Result:** **-38 +/- 22 over 420 games** against the same recipe with
one output layer (+84 -130 =206, LOS 0.03%; 8+0.08, 4 at a time, cloud;
stopped early).

**Prior:** 6/10 (validation 3.3-4.0% better, the biggest gain seen on CPU).

**Commentary:** about 0.75x the node rate; and better validation did not
turn into better play. Details in `NETWORK.md` section 3. Worth one
retry only at full size with `--pairwise` and a 7.2-like (sparse) net.

## 7.2 without its endgame scaling (`MAT_SCALE_BASE` 0), Nov 22 2026

**Change:** none in the code: 7.2 (the tuning build, bench 1224793) with
`setoption name MAT_SCALE_BASE value 0` against the same build with the
default 120. That switches off the material scaling of the network's
score below 40 units of material (the fifty-move scaling stays).

**Why:** the scaling was tuned on 5.3's single-output net. 7.2's 8 output
buckets are chosen by piece count, and `diagnose.py` shows each bucket's
predicted results within about 1% of the real ones, so the buckets might
already know that thin endgames are drawish, and the scaling would then
count it twice.

**Result:** **H0 after 1,272 games, -12.0 +/- 9.7**, +161 -205 =906,
LOS 0.8%, pentanomial [18, 128, 376, 108, 6], LLR -2.97 [0, 5]
(cloud, 8+0.08, 4 at a time, `scripts/match.sh`).

**Prior:** 4/10.

**Commentary:** the scaling still earns its keep with output buckets,
about as much as it did when it went in (5.3). The net predicts the
results of thin endgames well on average, yet shrinking its scores there
helps the search: a calibrated average is not the same as the search
preferring the right endgames. Keep it for v15; retune it (SPSA) with a
new net only as part of a normal tune.

## Training run v14: 4 king input buckets, mirrored, vs 7.2 (Nov 2026)

**Change:** v13 (7.2's run) plus `train.py --king-buckets 4`. Each side's
768 inputs come in 4 sets, chosen by its own king's zone, with the board
mirrored left-right when that king is on files e-h. Same 660M positions
and 20 epochs. The engine code (network file version 3, per-side
accumulators, refresh cache) is from branch `claude/king-buckets`
(`cf09573`, `bb883d2`), now merged into `claude/sweet-ptolemy-sp040f`.
Epochs 6-20 ran on the faster trainer (same losses as the old one).

**Result:** lost to 7.2 (owner, Nov 21). The SPRT numbers and the
per-epoch validation losses next to v13's are not recorded here yet.

**Prior:** 7/10 (other engines report +20 to +50).

**Commentary** (full post-mortem in `NETWORK.md` section 4):
- **No bugs found** in the trainer, the engine, or the pause and resume.
- **Too little data per bucket.** In 660M positions the median
  first-layer row sees 1.9M examples instead of 8.3M, and the buckets are
  tied to game phase.
- **On CPU tests the same design was 4.2% worse** in validation loss than
  no buckets at 2.5M positions, and 2.5% worse at 10.4M.
- About 5% fewer nodes/s.
- **The fix, now in `train.py`:** `--factorize` (shared weights every
  bucket adds to) with `--bucket-decay 1`. It was 0.97% *better* than no
  buckets at 10.4M positions; that is the v15b recipe.

## Singular memo retried at 40+0.4, on 7.2 (Nov 2026)

**Change** (commit b2aaed9, reverted in f5fd0e1): the singular memo from
6.6 (below, "Volatility history and singular memo"), ported onto 7.2 at
its best setting there, `SING_MEMO_PLIES` 1 and `SING_MEMO_MARGIN` 100.
Picked as the failed experiment most likely to gain at a long time
control: singular tests start at depth 8, so deeper searches repeat
more of them. Bench 1224793 -> 1210422.

**Result:** vs 7.2 (cloud, 40+0.4, 4 at a time, SPRT 0/5): **stopped by
the owner at 400 games**, +23 -32 =345 (48.9%), **-7.8 +/- 10.6**, LOS
7.4%, LLR -1.72 (`~/sprt-72-memo-ltc.log`).

**Prior:** 4/10 (+7 +/- 12 at 8+0.08 on 6.6, never confirmed).

**Commentary:** the 6.6 gain doesn't carry over to 7.2 or to the longer
time control. Repeating the extension without a fresh test seems to cost
more than the saved test searches: a deeper search often sees that the
move is no longer singular.

## History helper and single LMR table, on 7.2 (Nov 2026)

**Change** (commit 7086161, reverted in 6a08bb1): a clean-up that plays
the same moves (bench 1224793 unchanged). The main + continuation
history sum, written out three times, became one helper
(`quiet_history()`), and quiet late move reductions read `LMR100 / 100`
instead of their own table (identical values over the whole tuning
range).

**Result** (vs 7.2, cloud, 4 at a time): 8+0.08 (SPRT 0/10) stopped at
560 games, +72 -84 =404, -7.5 +/- 14.3, LLR -2.26
(`~/sprt-72-overlap-stc.log`); 40+0.4 (SPRT 0/5) stopped at 580 games,
+54 -70 =456, -9.6 +/- 11.7, LLR -1.69 (`~/sprt-72-overlap-ltc.log`).

**Prior:** not scored beforehand (from the codebase review).

**Commentary:** with the same moves, only speed can differ, and the
change should be about neutral there. Both runs leaning negative is most
likely noise, but it was not kept without a pass.

## Hash table buckets, on 7.1 (Nov 2026)

**Change** (commit 299804c, reverted in ecdfe8e): the hash table went
from one always-replace slot per index to buckets of five 12-byte
entries per 64-byte cache line. Each entry gets a 6-bit search
generation, and the slot replaced is the one with the lowest depth
minus 8 x age, using empty slots first. The bucket index is a
multiply-shift, so any table size is used in full (the power-of-two
size had wasted up to 25%). Bench: 1382932 -> 1373504.

**Result** (cloud, 4 at a time; 8+0.08 SPRT 0/10, 40+0.4 SPRT 0/5):

| TC | Result |
|---|---|
| 8+0.08 | **H0 accepted**, 572 games, -7.9 +/- 12.8 |
| 40+0.4 | stopped at 1760 games, -1.2 +/- 5.9, LLR -2.04 |

Logs: `~/sprt-71-tt-stc.log`, `~/sprt-71-tt-ltc.log`.

**Prior:** 6/10 (the biggest item in the codebase review).

**Commentary:** a better hash table mostly pays off when the table is
full. At these time controls and hash size the old table was probably
not under much pressure, so keeping deep entries mattered little, and
scanning 5 entries costs a little on every probe. Worth retrying: at
longer time controls or a smaller hash, or with fewer entries per
bucket (2 to 3).

## Reductions that learn within a node, on 6.9 and 7.0 (Nov 2026)

**Change** (`LMR_SURPRISES`, commit 9b60145; `LMR_SURPRISE_MAX_DEPTH`,
commit 2702a60; in the code, 0 = off): when a late move was reduced,
beat alpha, and the full-depth re-search confirmed it, the move ordering
at that node is taken to be unreliable, so every later move at the node
is reduced a ply less. `LMR_SURPRISES` is how many such surprises it
takes (1 or 2); `LMR_SURPRISE_MAX_DEPTH` limits it to depth <= that
value. Bench on 7.0: 1277145 -> 1199743 (=1), 1259794 (=2), 1198961
(=1, depth <= 8).

**Result** (cloud, 4 at a time; 8+0.08 SPRT 0/10, 40+0.4 SPRT 0/5):

| Version | 8+0.08 | 40+0.4 |
|---|---|---|
| =1 on 6.9 | **H1 accepted**, 1810 games, +9.8 +/- 7.8 | no result: 3 runs stopped by restarts, 1756 games together about +4.6 |
| =1 on 7.0 | stopped at 1138 games, +7.9 +/- 10.1, LOS 95.6% | stopped at 960 games, **-7.6 +/- 8.7**, LLR -2.54 |
| =2 on 7.0 | **H0 accepted**, 904 games, -3.5 +/- 10.4 | not run |
| =1, depth <= 8, on 7.0 | 2 runs stopped by restarts, 1542 games together about -0.5 | stopped by a restart at 2160 games, +2.4 +/- 5.8, LLR -0.05 |

Logs: `~/sprt-surprise-*.log`, `~/sprt-610-surprise-*.log`,
`~/sprt-610-s2-stc.log`, `~/sprt-610-d8-*.log`.

**Prior:** not scored beforehand (the owner's idea).

**Commentary:** the plain version gains at 8+0.08 but loses at 40+0.4
on 7.0: longer games search deeper, so it triggers at many more nodes
and the widened search costs depth. Needing 2 surprises lost the short
time control gain. Capping it at depth 8 fixed the long time control
loss but also removed the short one, leaving both about level. Not
tried: a cap between 8 and none (10 or 12), applying it to quiet moves
only, or triggering on the share of reduced moves that were surprises
instead of a count. Its code is not in 7.2; the commits above have it.

## Near-miss reductions, on 6.7 (Nov 2026)

**Change** (`NEAR_LMR_CP` 15, `FAR_LMR_CP` 300; in the code, 0 = off):
late quiet moves are reduced a ply less when the best move searched so
far at the node failed low by 15 cp or less, and a ply more when it
failed low by 300 cp or more. Bench 1626117 -> 1849539.

**Result:** vs 6.7 (cloud, 8+0.08, 4 at a time, both sides the tuning
build): **SPRT rejected it after 962 games**, +115 -124 =723 (49.5%),
**-3 +/- 10**, pentanomial [5, 88, 305, 77, 6], LLR -2.97
(`~/matches/nearmiss.log`).

**Prior:** 3/10 (untried).

**Commentary:** flat for 14% more nodes. The scores it reads come from
reduced null-window searches, so they are loose upper bounds: "failed
low by 15" often is not a near miss. Not tried: each half alone, or the
far half only (it shrinks the tree: bench 1592536 at 300).

## Corrected-evaluation reductions, on 6.7 (Nov 2026)

**Change** (`CORR_LMR_CP` 40; in the code, 0 = off): late quiet moves
are reduced a ply less at nodes where correction history moves the
evaluation by 40 cp or more (Stockfish adjusts reductions by its
correction value too). Bench 1626117 -> 1806939.

**Result:** vs 6.7 (cloud, 8+0.08, 4 at a time, both sides the tuning
build): **SPRT rejected it after 848 games**, +118 -133 =597 (49.1%),
**-6 +/- 12**, pentanomial [5, 88, 260, 59, 12], LLR -2.95
(`~/matches/corrlmr40.log`).

**Prior:** 4/10.

**Commentary:** 11% more nodes for nothing. The reduction values had
just been tuned (6.7), so a blanket ply less at these nodes mostly
undoes that; a finer step (a fraction of a ply, scaled by the size of
the correction) inside a retune would be the fair retry.

## Clock by game state, on 6.7 (Nov 2026)

**Change** (`TM_DECIDED_PCT` 50, `TM_DRAWISH_PCT` 60, `TM_OPEN_PCT` 110;
in the code, all 100 = off): the planned time per move is halved when
the score is 4.00 or more either way, cut to 60% when it is within 0.20
of level after ply 60, and raised 10% elsewhere. Fitted from 8,171 saved
8+0.08 games: about 15 moves are left in the first case and 11 in the
second, and 1.74 s of the 8 is unused at the end. Bench unchanged
(clock only).

**Result:** vs 6.7 (cloud, 8+0.08, 4 at a time, both sides the tuning
build): **SPRT rejected it after 1,122 games**, +161 -168 =793 (49.7%),
**-2 +/- 10**, pentanomial [8, 103, 339, 110, 1], LLR -3.03
(`~/matches/clockstate.log`).

**Prior:** 4/10.

**Commentary:** flat. The stability, score-drop and node-share scaling
already stop early in settled positions, so little time was left to
save there, and 10% more elsewhere is worth about 2 Elo at best. The
"moves left" figures also owe much to the harness adjudicating early.

## Network correction history, on 6.6 (Nov 2026)

**Change** (`CORR_NET_RATE` 25; code at `924033b`, off by default): a
fifth correction table keyed by a 14-bit signature of the network's
hidden layer (`nnue::signature()`): for seven hidden units picked from
the bench positions (the most telling of those on about half the time),
whether each is over its threshold, from either side. Learns at 25
percent of the pawn table's speed, held within +/-50 cp. Bench 1169368
-> 1129371; about 4% fewer nodes per second (the signature brings the
hidden layer up to date where a stored evaluation would have been
reused).

**Result:** vs 6.6 (cloud, 8+0.08, 4 at a time, both sides the tuning
build): **SPRT rejected it after 246 games**, +22 -52 =172 (43.9%),
**-43 +/- 22**, pentanomial [2, 42, 64, 14, 1], LLR -2.96
(`~/matches/corrnet25.log`).

**Prior:** 3/10 (untried).

**Commentary:** far more than the speed cost (4% is about 3 Elo). 14
on/off bits are too coarse a key: thousands of unrelated positions share
an entry, so it adds noise of up to 50 cp, not a correction. A much
lower rate and limit might reach flat; a gain looks unlikely.

## Volatility history and singular memo, on 6.6 (Nov 2026)

**Change** (code at `d95ec94`, both off by default): two original ideas.
*Volatility history* (`VOL_SLOPE` 50): a table by pawn structure and
side to move of how far search results land from the corrected
evaluation; the reverse futility and futility margins grow or shrink
with it, at most 30 percent. *Singular memo* (`SING_MEMO_PLIES` 1,
`SING_MEMO_MARGIN` 100): when the alternatives missed the singular test
by more than the margin, remember position, move and depth, and skip the
test search (giving the extension again) while the same hash move comes
back one ply deeper.

**Result** (vs 6.6, cloud, 8+0.08, 4 at a time, both sides the tuning
build, SPRT 0/10):

| Test | Games | Score | Elo | LLR | LOS |
|---|---|---|---|---|---|
| Volatility 50 (cut at 2 h) | 1,320 | +201 -181 =938 | +5 +/- 9 | 0.12 | 87% |
| Volatility 100 (stopped) | 580 | +84 -84 =412 | 0 +/- 14 | -0.91 | |
| Memo, margin 60 (stopped) | 560 | +85 -92 =383 | -4 +/- 15 | -1.57 | |
| Memo, margin 100 (stopped) | 900 | +145 -126 =629 | +7 +/- 12 | 0.66 | 89% |
| Both, leg 1 (cut at 2 h) | 1,320 | +211 -183 =926 | +7 +/- 10 | 1.00 | 94% |
| Both, leg 2 (**rejected**) | 634 | +77 -93 =464 | -9 +/- 13 | -2.99 | |
| **Both, legs together** | 1,954 | +288 -276 =1390 | **+2 +/- 8** | | 71% |

**Prior:** 3/10 each (untried ideas).

**Commentary:** every run sat between flat and +7 with errors wider
than the effect, and the best setting of each was picked from two, which
flatters it. Together they are worth 0 to +5 at most, short of the
owner's bar (LOS 96%+). Logs: `~/matches/vol50.log`, `vol100.log`,
`memo1.log`, `memo1m100.log`, `memo_vol.log`, `memo_vol2.log`.

## Aspiration window of 15 instead of 35, on 6.3 (Nov 2026)

**Change** (`ASP_DELTA` 15; in the code, default 35): the first
aspiration window is +/-15 cp around the last depth's score instead of
+/-35 (it still doubles on each miss). Bench 1088726 -> 1129130.

**Result:** vs 6.3 (cloud, 8+0.08, 4 at a time, both sides the tuning
build): **stopped by the owner at 700 games**, +103 -103 =494 (50.0%),
**0 +/- 12**, LLR -1.23.

**Prior:** 4/10 (engines at this level mostly use 10-20).

**Commentary:** flat. A narrower window saves nodes when the score holds
and costs re-searches when it doesn't; here the two cancel. **On since
6.4 all the same:** with `PARTIAL_ITER` and `QS_TT` it measured +11 +/- 7
over 2,600 games (`CHANGELOG.md`).

## Quiescence uses the table, retried on 6.3 (Nov 2026)

**Change** (`QS_TT` 1; in the code, off): quiescence probes the table
(a cutoff at null-window nodes on any entry whose bound allows it) and
stores its result at depth 0, only over an empty slot or another
quiescence entry, so main-search entries are never displaced. Bench
1088726 -> 1110600. The first retry since NNUE (flat three times on the
hand-written evaluation, see below).

**Result:** vs 6.3 (cloud, 8+0.08, 4 at a time, both sides the tuning
build): **stopped undecided at the 2-hour task limit after 1,380
games**, +209 -197 =974 (50.4%), **+3 +/- 9**, LLR -0.90.

**Prior:** 4/10.

**Commentary:** flat a fourth time. The evaluation cache already saves
the network's cost on repeat visits, which is most of what a quiescence
probe would save. **On since 6.4 all the same:** with `PARTIAL_ITER`
and `ASP_DELTA` 15 it measured +11 +/- 7 over 2,600 games
(`CHANGELOG.md`).

## Best move from a depth the clock cut short, on 6.2.1 (Nov 2026)

**Change** (commit `8db170b`, `PARTIAL_ITER` 1): when the hard time limit
stops a depth part-way, play a root move that beat the previous depth's
best move in it, provided that move had already been re-searched at the
new depth (6.2.1 discards the unfinished depth). Bench unchanged
(1088726; only clock-based searches differ).

**Result:** vs 6.2.1 (cloud, 8+0.08, 4 at a time, both sides the tuning
build): **stopped undecided at the 2-hour task limit after 1,480
games**, +232 -225 =1023 (50.2%), **+2 +/- 9**, LLR -1.54.

**Prior:** 5/10 (most engines do it).

**Commentary:** flat. The hard limit is three times the plan and the
search stops after any depth that ends past the (scaled) plan, so few
searches are cut mid-depth, and of those only the ones where a new move
had already overtaken the old one change anything. Left in the code,
off. With 6.3's larger plan (1/25) the hard stop is hit no more often.
**On since 6.4 all the same:** with `QS_TT` and `ASP_DELTA` 15 it
measured +11 +/- 7 over 2,600 games (`CHANGELOG.md`); there it changed
the move played about once in 12 games.

## History extension of the hash move, on 6.1 (Nov 2026)

**Change** (commit `8d2099a`, from Berserk 8): from depth 7, a quiet hash
move whose history (main + both continuation rows) is at least 20000 gets
a ply more, when the singular test gave no extension; below twice the
root depth. Bench 1887286 -> 1872546.

**Result:** vs 6.1 (cloud, 8+0.08, 4 at a time): **H0 after 374 games**,
+37 -53 =284 (47.9%), **-15 +/- 16**. Not retried at 40+0.4 (clearly
worse, not flat).

**Prior:** 4/10 (Berserk has it; few others do).

**Commentary:** the moves it extends are the ones the search already
trusts most: high history means they are rarely reduced and often cut
off, so the extra ply buys little and costs depth everywhere else on
those lines. Singular extension already covers the hash move from depth
8 with a real test instead of a history guess. Switched off
(`HIST_EXT` 0; bench back to 1887286).

## Recapture extension, on 6.1 (Nov 2026)

**Change** (commit `af59bc2`, from Berserk 8): at PV nodes, a capture on
the square where the previous move captured gets a ply more, when the
singular test gave no extension and below twice the root depth. Bench
1887286 -> 2353388 (25% more nodes at fixed depth).

**Result:** vs 6.1 (cloud, 8+0.08, 4 at a time): **H0 after 612 games**,
+75 -92 =445 (48.6%), **-10 +/- 13**. Level for the first ~350 games
(+3), then fell away. Not retried at 40+0.4: the owner's rule was to
retry only if it failed while roughly flat, and -10 is clearly worse.

**Prior:** 5/10 (Berserk has it; Stockfish dropped its version years ago).

**Commentary:** the main line already sees exchanges through: quiescence
resolves captures, and recaptures are rarely reduced (captures get mild
LMR, the first move none). The extra ply mostly made the PV more
expensive: 25% more nodes for the same depth, so less depth per second.
Switched off (`RECAPTURE_EXT` 0; bench back to 1887286). If retried:
only for an equal-value recapture (SEE == 0), or at non-PV nodes too with
a depth limit, as Stockfish once did.

## TT score refines the static eval in pruning, on 6.0 + improving (Nov 2026)

**Change** (commit `d5a9cd5`, from Berserk 8): where the table's bound
says its score is more accurate than the static evaluation (exact; lower
bound above it; upper bound below it), that score replaces the static
eval in reverse futility, null move and futility. Any table depth
(Berserk requires the entry's depth >= the node's). Bench 1994733
(improving: 1932053; 7% fewer nodes at depth 16).

**Result:** vs 6.0 + improving (cloud, 8+0.08, 4 at a time): **H0 after
202 games**, +22 -49 =131 (43.3%), **-47 +/- 25**, LOS 0.01%.

**Prior:** 6/10 (standard in Stockfish and Berserk).

**Commentary:** clearly harmful as written: it prunes too much. Likely
culprits: shallow entries (any depth) and upper bounds feeding futility,
which then skips quiet moves on stale information; our margins were
tuned for the static eval alone. Switched off (`TT_EVAL_REFINE` 0; bench
back to 1932053). If retried: only entries at least as deep as the node,
and only in reverse futility and null move.

**Retry, careful version (commit `6451fe2`):** only reverse futility and
null move; an upper bound below the static eval lowers it (any depth), a
lower bound above it raises it only from an entry within 2 plies of the
node's depth; futility keeps the static eval. Bench 1763936; depth-16
nodes about equal to improving's (+0.6%). vs 6.0 + improving: **H0 after
484 games**, +57 -75 =352, **-13 +/- 15**. Much less harmful, still no
gain: our margins and correction history already account for what the
table adds. Off again (`TT_EVAL_REFINE` 0, bench 1932053).

## Training run 9: game-result weight 0.4, vs 5.6 (Nov 2026)

**Change:** run 8 repeated with one difference, `train.py --wdl 0.4`
(the game result's share of the target; run 8 used the default 0.25).
Same data, 1,024 units, 20 epochs; net-20 tested in 5.6's code. Bench
2434762 (5.6: 2435717). Network not kept in the repo.

**Result:** vs 5.6 (cloud, 8+0.08, 4 at a time, 8moves_v3): **H0 after
1,670 games**, +316 -326 =1028, **-2 +/- 10**, LOS 34%, pentanomial
[23, 198, 396, 202, 16].

**Prior:** 4/10.

**Commentary:** no difference either way: between 0.25 and 0.4 the
result weight barely matters at this data size. 0.25 stays the default.

## Razoring, on 5.5 (Nov 2026)

**Change** (not committed; from Tucano 12's search): in the non-PV block
after reverse futility, at depth <= 3 (`RAZOR_DEPTH`) with no hash move,
if the static evaluation is more than 250 cp per ply (`RAZOR_MARGIN`)
below alpha, `quiesce(alpha - 1, alpha, ply)`; if that is below alpha,
return it. Bench 2108710.

**Result:** vs 5.5 (cloud, 8+0.08, 8moves_v3, 4 at a time): **H0 after
202 games**, +13 -88 =101, **-135 +/- 29**. No crashes or time losses.

**Prior:** 4/10 (Tucano uses it; Stockfish's version has much wider
margins).

**Commentary:** far too aggressive here: quiescence sees only captures,
so quiet defences 250-750 cp down were thrown away, and futility and
reverse futility already cover these nodes. The size of the loss is
unusual; a retry should be depth 1 only with a margin of 400+ cp (or
Stockfish-style, growing with depth squared), and check the code once more.

**Retry, Stockfish-style margins** (not committed): no hash-move
condition; razor when the static evaluation is more than `RAZOR_BASE` 500
+ `RAZOR_SCALE` 300 x depth^2 below alpha (800, 1,700, 3,200 cp at depths
1-3). Bench 2585522. vs 5.5: **H0 after 404 games**, +56 -79 =269, **-20
+/- 18**. Losing even at margins this wide suggests our quiescence search
(captures only, no hash table, SEE and delta pruning) is too weak a
stand-in, or that futility, reverse futility and history pruning already
cut these nodes more cheaply. Dropped; not worth a third try without a
stronger quiescence search.

## Futility pruning to depth 6, on 5.5 (Nov 2026)

**Change** (not committed): `FUT_DEPTH` 3 -> 6 (same margin, -3 + 147 cp
per ply). Bench 2437324.

**Result:** vs 5.5 (as above): paused by the owner at about 1,590 games
(+7 +/- 9), then resumed: **H0 after 2,490 games**, +374 -367 =1749
(50.1%), **+1 +/- 7**, LOS 61%.

**Prior:** 5/10 (Tucano prunes this way to depth 8).

**Commentary:** flat: the early +7 faded. Deeper futility at the same
margin changes little; if tried again, then only as part of one SPSA over
`FUT_*`, `LMP_*`, `RFP_*` and `HIST_PRUNE_*`.

## Late move pruning to depth 5, on 5.5 (Nov 2026)

**Change** (not committed): `LMP_DEPTH` 3 -> 5 (same formula, 3 +
depth^2: 19 and 28 quiet moves at depths 4 and 5). Bench 2400388.

**Result:** vs 5.5 (as above): **stopped by the owner at 1,200 games**,
+179 -179 =842, **0 +/- 10**, LLR -1.85 (heading for H0).

**Prior:** 5/10 (Tucano prunes by move count to depth 8).

**Commentary:** flat. The formula was tuned for depths 1-3; a tune of
depth, base and scale together might find something, best done with the
other pruning values.

## TT buckets, on 5.4 (Nov 2026)

**Change** (commit `0ed486c`): 5-entry, 64-byte buckets (bound and a 6-bit
search age share a byte, so entries stay 12 bytes with the eval); a probe
checks the whole bucket, a store reuses the matching entry, else an empty
one, else the lowest depth minus 8 per search of age. Same rules for a
matching entry, no quiescence probes. 64 MB: 5.2M entries (5.4: 4.2M).
Bench 2666511 (5.4: 2822382), same speed.

**Result:** vs 5.4 (cloud, 8+0.08, 4 at a time, 8moves_v3): **H0 after
754 games**, +94 -108 =552, **-6 +/- 12**, LOS 15%, pentanomial
[4, 81, 219, 71, 2].

**Prior:** 4/10 (flat three times on 2.x).

**Commentary:** a fourth flat-or-worse result. At 8+0.08 the 64 MB table
rarely fills, so better replacement has little to keep; the extra entries
don't pay. Reverted. **Follow-up:** with both engines at Hash 2 MB (table
squeezed, as in long games) it passed: H1 after 480 games, +93 -55 =332,
+28 +/- 17. But at normal Hash and a long time control (64 MB, 40+0.4,
cloud, 4 at a time): **H0 after 676 games**, +58 -66 =552, **-4 +/- 11**,
pentanomial [3, 50, 238, 46, 1]. Even at 40+0.4 the 64 MB table doesn't
fill enough for the better replacement to pay; buckets only win when the
table is badly overloaded (2 MB). Then both at Hash 16 MB, 8+0.08:
stopped by the owner at 1,960 games, +316 -288 =1356, **+5 +/- 8**, LOS
88%, LLR -0.02 (it peaked at +7, LLR 1.01, at 1,460 games).

| Hash, TC | Result | Elo |
|---|---|---|
| 2 MB, 8+0.08 | H1, 480 games | +28 +/- 17 |
| 16 MB, 8+0.08 | stopped, 1,960 games | +5 +/- 8 |
| 64 MB, 8+0.08 | H0, 754 games | -6 +/- 12 |
| 64 MB, 40+0.4 | H0, 676 games | -4 +/- 11 |

Buckets pay in proportion to how full the table is; at our 64 MB default
they cost a little, probably because keeping more stored moves means IIR
fires less and the trees grow. Rejected at these settings; only a version
that costs nothing on an empty table would be worth another try.

## Threat-aware reductions, on 5.2 (Nov 2026)

**Change** (commit `c9906eb`, invented for the owner): when the null move
fails, the child's PV move (its refutation of the pass) is the threat; if
it captures one of our pieces, moves of that piece get one ply less
reduction (`THREAT_LMR`), quiet or capture. Bench 2451392.

**Result:** vs 5.2 built with LTO (cloud, 8+0.08, 4 at a time): **H0
after 3,836 games**, +967 -949 =1920, **+2 +/- 7**, LOS 69%. It held about
+5 to +6 from 1,300 to 3,100 games, then faded.

**Prior:** 5/10 (old engines used null-move threats; modern ones mostly
don't).

**Commentary:** flat, maybe a point or two. History and the other LMR
terms seem to cover these moves already. Switched off (`THREAT_LMR` 0).
A variant could use the threat for ordering, or extend only when the
threatened piece is worth more than the attacker.

## Surprise clock, on 5.2 (Nov 2026)

**Change** (commit `96344f2`, invented for the owner): after each search
the wrapper remembers the position after the PV's first two moves (our
move and the expected reply). Next move: if the opponent played that
reply, the soft time is scaled by 85% (the last search already studied
the position, the table is full of it), otherwise by 115%. Bench
unchanged (time only); checked with extreme values that it triggers.

**Result:** vs 5.2 (cloud, 8+0.08, 4 at a time): **H0 after 824 games**,
+186 -210 =428, **-10 +/- 14**, LOS 8%, no time losses.

**Prior:** 4/10 (untested idea; time shifts are usually small).

**Commentary:** it hurts. Likely the expected reply is often also the
critical one (the main line is where the fight is), so saving time there
was a false economy, while surprises were mostly weaker replies that
needed no extra time. Switched off (`TM_EXPECTED_PCT`, `TM_SURPRISE_PCT`
100). The reverse (more time on the expected line) might be worth a look.

## Time by search effort, on 5.2 (Nov 2026)

**Change** (commit `6f50d8e`): nodes spent under each root move are
counted; from depth 6 the soft time is also scaled by (150 - share of the
search's nodes on the best move) %, so a best move with 90% of the effort
(clear position) gets 0.6x and one with 40% (contested) 1.1x. Bench
unchanged (time only). Motivated by the Smallbrain review (7 of 17
mistakes fixed with more time).

**Result:** vs 5.2 (cloud, 8+0.08, 4 at a time): **H0 after 2,804
games**, +671 -665 =1468, **+1 +/- 7**, LOS 58%. It led +20 at 160 games
and +13 at 418, then faded.

**Prior:** 6/10 (Stockfish uses a version of it).

**Commentary:** flat. 5.2's time use already reacts to best-move changes
and score drops, which seem to carry the same signal. Switched off
(`TM_NODE_BASE` 100, `TM_NODE_MUL` 0); the node counts stay (cheap) for
other uses, such as root move ordering.

## SPSA of 5.2's singular and capture-reduction values (Nov 2026)

**Change:** an SPSA of `SINGULAR_MARGIN`, `DOUBLE_EXT_MARGIN`,
`DOUBLE_EXT_MAX`, `CAPT_LMR_BASE`, `CAPT_LMR_HISTORY` (2,000 pairs,
8+0.08, `~/spsa-52/`). Moved: 19 -> 17.6, 20 -> 21.3, 6 -> 6.1, 100 ->
110 (no effect then: a whole-ply division, since fixed), 4000 -> 3867.
Candidate with the three that changed: 18 / 21 / 3867 (commit `97ca359`,
bench 2674412).

**Result:** vs 5.2 (cloud, 8+0.08, 4 at a time), stopped by the owner
at 860 games: +207 -224 =429, **-7 +/- 14**, LOS 17%, LLR -2.32.

**Prior:** 5/10 (the guesses had hardly moved, so little to gain).

**Commentary:** the guesses were already about right; the drift was
noise. Values back to 5.2's. Next (owner): tune `CAPT_LMR_BASE` alone,
now that it works in hundredths.

## History pruning, alone and with the endgame scalings, on 5.2 (Nov 2026)

**Change:** history pruning (commit `5bb015c`): off the main line at
depth <= 3 (`HIST_PRUNE_DEPTH`), a quiet move whose history plus both
continuation histories is below -4000 per ply (`HIST_PRUNE_MARGIN`) is
skipped once a move has been searched. Bench 2970089. Then (owner's idea)
together with both endgame scalings (`20e12d9`, bench 2480606).

**Result** (vs 5.2, cloud, 8+0.08, 4 at a time):
- Alone: stopped by the owner at 2,120 games, +548 -527 =1045, **+3 +/-
  9**, LOS 78%, LLR -0.81.
- All three together: **H0 after 886 games**, +206 -230 =450, **-9 +/-
  14**, LOS 9%.

**Prior:** 6/10 (standard in strong engines; on the plan since 3.1).

**Commentary:** each alone looked +2 to +3, which was noise: together they
lost. All three switched off (`HIST_PRUNE_DEPTH`, `MAT_SCALE_BASE`,
`FIFTY_SCALE_DIV` 0); the code stays. Could come back in a tune, or with
history pruning on continuation history alone, as Stash does.

## Endgame scaling of the network's score, on 5.2 (Nov 2026)

**Change** (`src/evaluate.cpp`, commit `48fe632`, both off by default
there): two candidates, each alone vs 5.2 (cloud, 8+0.08, SPRT 0/10, 2
games at a time each), stopped by the owner at 660 games:
- **Material:** below 40 units of material (pawn 1, minor 3, rook 5,
  queen 9; 78 at the start) the score is multiplied by (120 + material) /
  160, so 75% with kings and pawns only (`MAT_SCALE_BASE` 120). Bench
  2507298. **+156 -154 =350, +1 +/- 15**, LOS 55%, LLR -0.64.
- **Fifty-move counter:** the score is multiplied by (200 - counter) /
  200 (`FIFTY_SCALE_DIV` 200). Bench 2467733. **+167 -177 =316, -5 +/-
  16**, LOS 26%, LLR -1.53.

**Prior:** 6/10 (standard in strong engines; the Smallbrain game review
found endgame misjudgements).

**Both together** (commit `07f1d6b`, bench 2452451; vs 5.2, 4 at a
time): the SPRT gave **H0 after 5,890 games**, +1431 -1381 =3078, +3 +/-
5, LOS 87%. The owner had it continue (no SPRT) toward 99% LOS; stopped
at **8,510 games** in all: +2048 -2000 =4462 (50.3%), **+2 Elo**, LOS
about 78%. Owner: a dead end.

**Commentary:** flat. The network's endgame errors are about which
endgames are good, not how big the score is, and shrinking the score
doesn't fix that. Switched off again (`MAT_SCALE_BASE` and
`FIFTY_SCALE_DIV` 0 = off; the code stays for a retune or a new network).

## ProbCut from depth 4 instead of 5 (Nov 2026)

**Change:** `PROBCUT_DEPTH` 4 (commit `c901da5`, bench 2487259). With the
reduction at 4, depth-4 nodes get only the quiescence check. An SPSA
(780 of 1,000 pairs, `--r-end 0.005 --c-scale 2`, 4 workers) had the
values at depth 4.9, margin 222, reduction 3.9.

**Result:** vs ProbCut from depth 5 (cloud, 8+0.08, 4 at a time),
stopped at 2,220 games: +556 -531 =1133 (50.6%), Elo +4 +/- 9, LOS 81%,
LLR -0.57. Flat.

**Prior:** 5/10.

**Commentary:** no measurable difference. Next (owner): depth 4 with the
tuned margin 222 against 5.0 itself.

## ProbCut, on 5.0 (Nov 2026)

**Change:** non-PV nodes from depth 5, not in check: captures whose SEE
gains at least beta + 200 less the static eval get a quiescence check
against beta + 200, then a search 4 plies shallower; a pass stores a
lower bound and returns. Skipped when the table holds a search at least
depth - 3 deep scoring below beta + 200. Tunable `PROBCUT_DEPTH`,
`PROBCUT_MARGIN`, `PROBCUT_REDUCTION`. Commit `cf40104`. Bench 2795181 ->
2399325 (14% fewer nodes).

**Result:** vs 5.0 (cloud, 8+0.08, 3 at a time, SPRT 0/10), stopped at
1,978 games (owner: 1,000 more after the first ~1,000): +501 -480 =997
(50.5%), Elo +4 +/- 9, LOS 79%, LLR -0.61. It led +60 at 140 games, +13
at 700, +11 at 1,000, then faded.

**Prior:** 6/10 (a standard technique, small gains elsewhere).

**Commentary:** flat. Captures already get a lot of pruning here (SEE
pruning, capture history, the null move cuts most of what ProbCut would),
so the saved nodes buy little. Could come back with tuned values (SPSA of
the margin and reduction), or a margin that shrinks when the static eval
is improving, as Stockfish does.

## Trust the evaluation less where the correction is large, on 4.0 (Oct 2026)

**Change:** with `corr_size` = |corrected - raw static evaluation|
(median 7 cp at search nodes, 90% under 40): half of it widens the
reverse futility and futility margins (`CORR_PRUNE_PCT` 50), and late
move reductions are a ply less per 40 cp of it (`CORR_LMR_DIV`). Commit
`0b860fe`. Bench 3027103 -> 3704838 (22% more nodes).

**Result:** vs 4.0 (cloud, 8+0.08, 4 at a time), stopped by the owner at
658 games: +154 -173 =331 (48.6%), Elo -10 +/- 16, LOS 12%, LLR -2.15.
State in `release-matches/corrsize/`.

**Prior:** 6/10 (Stockfish uses the correction's size in several places).

**Commentary:** the wider margins cost most of the extra nodes, and at
this time control the search can't afford them. Retried with the
reductions half only (`CORR_PRUNE_PCT` 0).

**Reductions only** (`30cdaf4`, bench 3111031): vs 4.0, stopped by the
owner at about 320 games, -14 +/- 24, LLR -1.30 (`release-matches/corrlmr/`).
Owner: may come back to it.

## Continuation correction history, retried on 5.2 (Nov 2026)

**Change** (commit `395c5f9`): the cautious version (10% learning rate,
own 16 cp limit, as `3072e9a` on 4.0) ported onto 5.2, which has the 5.0
network (owner's note: come back to it with a new network). Bench 2405352.

**Result:** vs 5.2 built with LTO (cloud, 8+0.08, 4 at a time): **H0
after 1,748 games**, +440 -453 =855, **-3 +/- 10**, LOS 30%.

**Prior:** 5/10.

**Commentary:** flat again, as on 4.0. Off (`CORR_CONT_ON` false in
`search.h`; the code stays).

## Continuation correction history, cautious and tuned, on 4.0 (Oct 2026) — owner: a good candidate to come back to

**Change:** the table below at 10% learning rate with its own limit:
16 cp first (`3072e9a`), then 18 cp after two SPSA runs of the rate and
limit (`e899aa8`; 882 and 824 pairs, both stopped by the owner, both
ending near 10% / 16-18 cp). Bench 2841857.

**Result:** cautious version vs 4.0: +23 +/- 34 after 180 games (stopped
to tune). Tuned version vs 4.0 (cloud, 8+0.08, 4 at a time): **H0
accepted after 1,646 games**, +414 -427 =805 (49.6%), Elo -3 +/- 10.
State in `release-matches/contcorr-tuned/`.
The cautious version itself, resumed at the owner's request from its 180
games: stopped by the owner at 800 games, exactly even: +199 -199 =402,
0 +/- 15, LLR -0.83 (`release-matches/contcorr2/`).

**Owner's note: a good candidate to come back to.** Neither version lost
(0 +/- 15 and -3 +/- 10), so it costs nothing; it just hasn't shown a
gain yet. Retry when the table can fill: at a longer time control
(20+0.2 or more), with a new network, or with a coarser key (the last move
alone). The code is in `3072e9a` (cautious) and `e899aa8` (tuned).

**Prior:** 6/10.

**Commentary:** worth nothing measurable: the early +23 was luck, and
the tuner never moved far from the cautious values because there was no
gain to find. A two-move key is too sparse at our node counts (each entry
sees a handful of updates a game). If retried: a coarser key (the last
move alone, 768 entries), or with far more nodes per game.

## Continuation correction history at the non-pawn settings, on 4.0 (Oct 2026)

**Change:** a fourth correction table keyed by the last two moves (piece *
64 + to of each, 768 x 768 int16), summed with the pawn and non-pawn
tables and updated with them at the non-pawn rate (27%) and the shared
50 cp limit; quiescence records its moves for the key. Commit `d8657e6`.
Bench 3027103 -> 3008416 (exactly 4.0's with the table off).

**Result:** vs 4.0 (cloud, 8+0.08, 4 at a time), stopped by the owner at
180 games: +38 -54 =88 (45.6%), Elo -31 +/- 32, LOS 2.7%, LLR -1.37.
State in `release-matches/contcorr/`.

**Prior:** 6/10.

**Commentary:** the table has ~590,000 entries against 16K per pawn or
non-pawn table, so each is updated a few times a game and stays noisy,
and through the shared error its noise also disturbs the other tables'
learning. Retried cautiously: 10% learning rate and its own 16 cp limit.

## Non-pawn correction history at full learning rate, on 3.4 (Oct 2026)

**Change:** two more correction tables beside 3.4's pawn table, keyed by
each side's non-pawn pieces (king included; a new incremental key in
`Position`), the three summed; each update moved all three by
weight/256 of the error they left together. Commit `4464ca7`. Bench
2944258 -> 2710415 (8% fewer nodes; with the new tables off, exactly
3.4's 2944258).

**Result:** vs 3.4 (cloud, 8+0.08, 4 at a time), stopped by the owner at
380 games: +91 -103 =186 (48.4%), Elo -11 +/- 21, LLR -1.40. State in
`release-matches/npcorr/`.

**Prior:** 7/10 (a standard gain in strong engines).

**Commentary:** most likely the learning rate: three tables each moving
the full step toward the same error make the total correction react about
three times as fast as 3.4's single table, so it is noisier. Retried with
the new tables learning 4x more slowly.

## Endgame knowledge: scaling known draws + fifty-move scaling, on 3.1 (Oct 2026)

**Change:** `src/endgame.cpp` scaled the network's score (out of 64) for
the side it favours: no pawns and at most a minor piece up (0 below a
rook's worth, else 4 or 14, Stockfish's rule); two knights v bare king 0;
opposite-coloured bishops with only pawns 16 (one pawn up) or 32; rook
pawns with no bishop or the wrong one, bare defending king next to the
queening square, 0. The score also shrank with the fifty-move counter
(half at 100 plies). Commit `0973551` on `claude/loving-ramanujan-lewlp6`
(with `tests/endgame_test.cpp`). Bench 2851725 -> 3022709.

**Effect on test positions (3 s each):** wrong bishop + h-pawn +6.33 ->
0.00; two knights v king +6.75 -> 0.00; rook v bishop +2.10 -> +0.11;
opposite bishops a pawn up +0.73 -> +0.16; wins (Lucena, breakthrough,
queen v rook) unchanged. The Philidor draw stayed -1.94.

**Result:** three SPRTs against 3.1 (8+0.08, 0/10, cloud):
- Normal openings: **H0 after 3,852 games**, +1049 -1038 =1765, Elo +1.0
  +/- 7.2, LLR -2.97.
- Level endgames (`scripts/endgame_book.py`, at most 3 pieces besides
  kings and pawns, |score| <= 200): H0 after 206 games, +12 -13 =181:
  97% draws, too drawn to tell the two apart.
- Endgames with a 1-4 pawn edge (`--min-score 100 --max-score 400`): H0
  after 426 games, +90 -92 =244, about -2 Elo.

**Prior:** 5/10 for Elo (fixes visible misjudgements, but in rare
endgames).

**Commentary:** neutral, not harmful: the rules fire in material
balances that rarely arise, and when they do the search mostly plays
them out correctly anyway (it held the draws; only the displayed score
was wrong). Worth it only for honest evaluations in the app's analysis
board, which the owner may choose to keep despite no Elo. The fix for
impossible FENs (side not to move in check, a pawn on the back rank),
found while testing, was kept: it doesn't change play.

## "Improving" flag in late move reductions, on 2.10 (Oct 2026)

**Change:** the same flag as the entry below, used only in late move
reductions: one ply more when not improving. Commit `f13b6a1` on
`claude/loving-ramanujan-lewlp6`. Bench 1962997 -> 1717843 (12% fewer
nodes).

**Result:** SPRT against 2.10 (8+0.08, 0/10, 4 at a time, cloud), stopped
by the owner at 240 games: +53 -65 =122, Elo -17 +/- 28, LLR -1.11.

**Prior:** 6/10.

**Commentary:** the second "improving" failure, and like the first it
searches less. Both suggest the pruning and reduction margins, set for
the hand-written evaluation, are already too tight with NNUE; next is
tuning them all (SPSA) rather than adding more pruning.

## "Improving" flag in the pruning rules, on 2.10 (Oct 2026)

**Change:** improving = the static evaluation is better than two plies
ago (false if that node was in check). Reverse futility margin
`90 * (depth - improving)`; futility margin 50 smaller when not
improving; late move pruning keeps half as many quiet moves (2/3/6
instead of 4/7/12) when not improving. Commit `d3dc1f5` on
`claude/loving-ramanujan-lewlp6`. Bench 1962997 -> 1276855 (35% fewer
nodes).

**Result:** SPRT against 2.10 (8+0.08, 0/10, 4 games at a time, cloud):
H0 accepted after 1,038 games, +271 -306 =461, Elo -11.7 +/- 14.6,
LLR -2.99.

**Prior:** 7/10 (a standard gain in most engines).

**Commentary:** too aggressive rather than a bug: a 35% drop in nodes
throws good moves away with the bad. The likeliest culprits are the zero
reverse-futility margin at depth 1 when improving (any eval at or above
beta returns) and halving the late move pruning counts in about half of
all nodes. Next: the flag in late move reductions instead (one ply more
when not improving), then a gentler pruning version.
## Stricter repetition draws, on 2.10 (Oct 2026)

**Change:** Stockfish's repetition rule in the search: a position is a
draw if it occurred once before strictly inside the search, or twice
before in all (2.10: once before anywhere, including the game before the
root); and the look-back stops at the last null move
(`StateInfo::plies_from_null`). Commit `c942d0a`, with tests; bench
1963115 (2.10: 1962997).

**Result:** vs 2.10 at 8+0.08 (cloud, 4 games at a time, no
adjudication): stopped at 1,120 games, +296 -307 =517, Elo -3 +/- 13,
LLR -1.99. Taken out by the owner as neutral. State in
`release-matches/rep-2.10/`.

**Prior:** 5/10.

**Commentary:** about a third of the games (376 of 1,133) ended by
threefold repetition, so the rule was in play constantly, and it made no
difference: the old rule's misjudgments rarely decided a real game. The
null-move part is a correctness fix with no measurable effect.

## TT buckets alone, on 2.10 (Oct 2026) — parked for a long time control

**Change:** 5-entry, 64-byte buckets with age-based replacement (the
bundle below without its quiescence half); the table now fills the Hash
setting (64 MB: 5.2M entries, 2.10's: 4M in 48 MB). Commit `0588eff`;
bench 2006389 (2.10: 1962997), same speed.

**Result:** vs 2.10 at 20+0.2 (cloud, 4 games at a time, no
adjudication): stopped by the owner at 440 games, +110 -111 =219, Elo -1
+/- 20, LLR -0.54. It started at -17 +/- 32 (200 games), noise. State in
`release-matches/buckets-2.10/`.

**Prior:** 6/10 ("a free gain").

**Commentary:** neutral, not harmful. Replaying a 120-ply game at depth
14 with the table kept between moves: at 64 MB buckets and 2.10 had the
same hits, cutoffs, IIR reductions and nodes within 0.3%, since at
these speeds even the one-entry table rarely runs out of room. Under
pressure (8 MB) buckets kept 11% more hits but needed 7% more nodes, and
2.10 itself needs fewer nodes with 8 MB than with 64 MB: with this search
a table that remembers more is not automatically cheaper. Worth a long
overnight test on the laptop (40+0.4 or longer), where the table fills.

## TT buckets + quiescence probes, retried on 2.10 (Oct 2026)

**Change:** the parked transposition-table change (below) ported onto
2.10: 5-entry, 64-byte buckets with age-based replacement, and
quiescence probing the table and storing at depth 0. Commit `6d64ef6`;
bench 1843187 (2.10: 1962997). At bench 13: 4% more nodes than 2.10 and
about 8% fewer nodes/s, all from the quiescence half (buckets alone: 3%
fewer nodes at 2.10's speed).

**Result:** vs 2.10 at 20+0.2 (cloud, 4 games at a time, no
adjudication): stopped by the owner at 440 games, +107 -109 =224, Elo -2
+/- 19, LLR -0.72. It stood at +9 at 280 games before evening out. State
in `release-matches/ttb-2.10/`.

**Prior:** 5/10 (flat at 8+0.08 and +8 at 40+0.4 on 2.3).

**Commentary:** flat a third time. The quiescence half's probes cost
about as much speed as the table gains; next, buckets alone.

## 2.4 bundle: TT (quiescence + buckets) + continuation history (Oct 2026) — parked until after NNUE

**Change:** on top of 2.3, the transposition-table change (quiescence
probes and stores; 5-entry, 64-byte buckets with age-based replacement)
and continuation history (see the entries below). Commit `0218a0a` (taken
out again); bench 3974756 (2.3: 3601124).

**Result:** vs 2.3 at 40+0.4 on the owner's laptop (10 games at a time,
adjudication on): 638 games (the laptop shut down overnight), +189 -182
=267, Elo +4 +/- 19, LOS 65%, LLR -0.13. Separately: the TT change was -3
+/- 15 at 8+0.08 (1,204 games) and +8 +/- 14 at 40+0.4 (1,076 games);
continuation history -7 +/- 17 at 8+0.08 (880 games).

**Prior:** 6/10.

**Commentary:** at best a few Elo, even at the longer time control.
Parked by the owner until after NNUE: refinements to the search often
change in value when the evaluation changes, so retry both on the NNUE
build.

## Continuation history, at 8+0.08 (Oct 2026) — parked for a longer TC

**Change:** a 768 x 768 table (2.4 MB) of how well a quiet move did after
the move one and two plies earlier, added to the history score in move
ordering; updated like history (+depth^2 on a quiet cutoff, -depth^2 for
the quiets tried before it, quartered before each search). Commit
`924f494` (taken out again). On the best build: bench 3107651 (14% fewer
nodes than 3601124), ~10% fewer nodes/s, bench 4% faster.

**Result:** vs 2.2 + IIR + mild LMR (cloud, 4 games at a time,
adjudication on): stopped by the owner at 880 games, +254 -272 =354, Elo
-7 +/- 17, LOS 21%, LLR -1.56.

**Prior:** 7/10.

**Commentary:** not rejected outright: its gain should grow with depth
(better ordering matters more in a deeper tree) while its speed cost
(cache misses on a 2.4 MB table) stays the same, and the same pattern
showed in the TT change (-3 at 8+0.08, +10 so far at 40+0.4). Retest at
20+0.2 or 40+0.4. A smaller table (int16_t, 1.2 MB) would also cut the
speed cost.

## Stronger null move v3: 1.6's reduction + an eval term (Oct 2026)

**Change:** null-move reduction `(depth >= 7 ? 3 : 2) + min((static_eval -
beta) / 200, 3)`: 1.6's reduction plus one ply per 200 cp above beta, at
most 3. Commit `d39d85a`, taken out again after the test.

**Result:**
- On 2.2 + IIR: paused by the owner at 40 games, +16 -13 =11, +26 +/- 71
  (bench 5485422, 3% more nodes).
- On 2.2 + IIR + mild LMR, vs that build (cloud, 4 games at a time,
  adjudication on): stopped at 980 games, +284 -285 =411, Elo -0 +/- 15,
  LOS 48%, LLR -0.88 (bench 3251253, 10% fewer nodes). No time losses.

**Prior:** 6/10.

**Commentary:** no gain in three tries at a stronger null move (this one,
3 + depth/3, 3 + depth/4 with a 1-ply floor). 1.6's plain 2-3 ply
reduction seems to suit this engine; the usual larger reductions assume a
search that makes up for an optimistic cut elsewhere (verification, better
TT, more accurate eval). Worth a retry after the transposition-table work,
not before.

## Stronger null move: 3 + depth/4, null search at least 1 ply (Oct 2026)

**Change:** null-move reduction 3 + depth/4 plus one per 200 cp above beta
(at most 3), with the null search never shallower than 1 ply
(`negamax(std::max(depth - 1 - reduction, 1), ...)`). On 2.2 + IIR, not
committed. Bench 4090339 (23% fewer nodes than 2.2 + IIR).

**Result:** vs 2.2 + IIR (cloud, 1 game at a time, adjudication on),
stopped at 40 games: +6 -14 =20, Elo -70 +/- 64, LOS 1%, 2 pairs won and
8 lost.

**Prior:** 6/10.

**Commentary:** the floor bites in the wrong place: from depth 4 to 7 the
reduction is 4 or more, so the check is clamped to a 1-ply search where
the old engine looked 1 to 4 plies deep. Too shallow to see the
opponent's threats, so it cuts far too often (hence the big node drop)
and misses tactics. The first version erred the other way (into
quiescence, too few cutoffs). Next: keep 1.6's reduction and add only the
"far ahead" term.

## Stronger null move: 3 + depth/3 (Oct 2026)

**Change:** null-move reduction 3 + depth/3 plus one per 200 cp the static
eval is above beta (at most 3), instead of 2 (3 from depth 7). Built on
2.2 + IIR, not committed (one line in `negamax`; see HANDOFF item 5).
Bench 6119429 vs 5320123: *more* nodes.

**Result:** vs 2.2 + IIR (cloud, 1 game at a time, adjudication on),
stopped by the owner at 260 games: +71 -79 =110, Elo -11 +/- 31, LOS 25%,
LLR -0.65.

**Prior:** 7/10.

**Commentary:** the bigger reduction sent most null-move checks straight
into quiescence (depth - 1 - R <= 0 from depth 3 up to about 6), where
the side that passed meets the opponent's captures at once and the check
fails far more often, so fewer cutoffs and more nodes. Next: 3 + depth/4
with the null search at least 1 ply deep; that version has 23% *fewer*
nodes than 2.2 + IIR (bench 4090339).

## Logarithmic LMR, steep (1.6's parked version), on top of IIR (Oct 2026)

**Change:** late quiet moves reduced by 1 + ln(depth) ln(move) / 1.75 from
the third move, one ply less on the PV and for killers, one more for moves
with zero history, never at the root, at most depth - 2. Engine 1.6's
parked version. Commit `220bfc8` (on 2.2 + IIR); bench 2728215 vs
5320123.

**Result:**
- On 2.2 alone, vs 2.2 (cloud, 2 games at a time): 2,760 games, +888
  -818 =1054, Elo +9 +/- 9, LLR 1.66, stopped as slow to decide.
- On 2.2 + IIR, vs 2.2 + IIR (cloud, 3 at a time): 680 games, +194 -202
  =284, Elo -4 +/- 19, LLR -0.99, stopped by the owner as flat.

**Prior:** 6/10.

**Commentary:** a small gain on its own, gone on top of IIR: both make the
search shallower in the same places (moves ordered late when the position
is new or poorly ordered). The "one more ply for zero history" rule bites
far more than intended: history is cleared each game and divided by 4
before every search, so most quiet moves have zero history most of the
time. Next: a milder version (no zero-history rule, divisor 2.0).

## SEE step 2: SEE pruning in quiescence (Oct 2026)

**Change:** quiescence skips captures with `!see_ge(move, 0)` instead of
1.6's rule (skip a capture by a more valuable piece when an enemy pawn
guards the square). Commit `9e12201` on `claude/loving-ramanujan-lewlp6`.
Bench 9557353 -> 9022406 (5.6% fewer nodes), speed per node unchanged.

**Result:** SPRT against 2.1 (8+0.08, 0/10), stopped by the owner at 800
games as clearly flat: +242 -244 =314, Elo -1 +/- 17, LLR -0.79. Kept as
the base of steps 3 and 4 since it costs nothing.

**Prior:** 7/10.

**Commentary:** the pawn-guard rule already skipped the most common losing
capture in quiescence (a piece taking something cheaper that a pawn
defends); SEE adds the rarer cases (guarded by a minor or a rook, x-rays),
too few to show at this time control.

## Null-move table guard (Dec 2026)

**Change:** skip the null move when the table entry is an upper bound
below beta (`NULL_TT_GUARD` 1), the guard Stockfish and others use.
Commit `aecf972` on `claude/zealous-hopper-pz6olf`, switch left off.
Bench 1096068 -> 1304588 (19% more nodes).

**Result:** SPRT against 8.4 (40+0.4, 4 at a time): H0 after 1,050 games,
+74 -95 =881, Elo -7.0 +/- 7.8, LOS 4.0%, LLR -2.95,
Ptnml [2, 76, 389, 57, 1].

**Prior:** 5/10.

**Commentary:** the guard costs 19% more nodes for the null moves it
blocks, and those null moves mostly failed low cheaply anyway. Our null
move already needs eval >= beta, and the table's upper bounds are often
from shallower searches, so the guard throws away more good cutoffs than
bad ones.
