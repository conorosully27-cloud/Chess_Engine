#include "search.h"

#include <algorithm>
#include <limits>
#include <array>
#include <cmath>
#include <utility>

#include "evaluate.h"
#include "movepick.h"
#include "nnue.h"
#include "syzygy.h"
#include "tune.h"
#include "uci.h"

namespace chess {

namespace {

// Pruning and reduction parameters (src/tune.h: constants, or UCI options
// in a tuning build). Centipawns unless noted. Values from an SPSA run on
// 3.0 (Oct 2026, 8,000 games at 8+0.08).

// Reverse futility: at depth <= RFP_DEPTH, return when the static
// evaluation beats beta by RFP_MARGIN per ply.
TUNE_PARAM(RFP_DEPTH, 4, 1, 12);
TUNE_PARAM(RFP_MARGIN, 72, 20, 250);
// Correction-size RFP margin: when the correction histories move this
// position's evaluation a long way, the static evaluation is less trusted,
// so reverse futility needs CORR_RFP_PCT percent of that correction (in cp)
// added to its margin. 0 = off (8.20). Failed H0 at 50.
TUNE_PARAM(CORR_RFP_PCT, 0, 0, 200);
// Reverse futility softening: return (eval + beta) / 2 instead of eval, as
// 8.3.1 does for the quiescence stand pat (both cut on the net's guess
// alone). 0 = off.
TUNE_PARAM(RFP_SOFT, 0, 0, 1);  // H0 on 8.3.1
// Deeper reverse futility: also cut at RFP_DEPTH < depth <= RFP_DEEP_DEPTH,
// with RFP_DEEP_QUAD cp per extra ply squared on top of the linear margin,
// so the deeper cuts need a clearly bigger lead. 0 = off. (Tried once at
// depth 7 with the linear margin only, bundled with an LMR change: H0.)
TUNE_PARAM(RFP_DEEP_DEPTH, 0, 0, 12);
TUNE_PARAM(RFP_DEEP_QUAD, 30, 0, 200);

// Futility: at depth <= FUT_DEPTH, skip quiet moves when the static
// evaluation plus FUT_BASE + FUT_MARGIN per ply can't reach alpha.
TUNE_PARAM(FUT_DEPTH, 7, 1, 8);
TUNE_PARAM(FUT_BASE, -3, -100, 300);
TUNE_PARAM(FUT_MARGIN, 94, 40, 300);
// History-aware quiet futility: when > 0, futility is decided per quiet
// move, the margin raised by the move's quiet history (main + continuation,
// as in history pruning) / FUT_HIST_DIV, clamped to +/-FUT_HIST_CLAMP cp, so
// moves with a good record are spared and ones with a bad one pruned
// sooner. Remaining quiets are skipped only once even +FUT_HIST_CLAMP can't
// reach alpha. 0 = off (the margin is the same for every move).
TUNE_PARAM(FUT_HIST_DIV, 0, 0, 1024);  // 128: H0 at 40+0.4 on 8.16, -2.8, off
TUNE_PARAM(FUT_HIST_CLAMP, 200, 0, 600);

// Net-accuracy margin scale (percent) on RFP_MARGIN and FUT_MARGIN, which
// were tuned on the 1,024-unit 7.3 net. Over bench the 8.3 net's static
// eval misses the depth 1-3 search result by 80 cp after correction
// against 100 for 7.3's (52 against 63 at depth 4-7): about 20% less
// error, so these margins can be about 17% tighter. 100 = off. 83 was
// flat on 8.3 (+0.1 over 2,400 games at 40+0.4), off.
TUNE_PARAM(NET_MARGIN_PCT, 100, 50, 150);

// Late move pruning: at depth <= LMP_DEPTH, after LMP_BASE + depth^2 *
// LMP_SCALE / 100 quiet moves have been tried, the remaining ones are
// skipped (4, 7, 12 at depths 1-3).
TUNE_PARAM(LMP_DEPTH, 7, 1, 10);
TUNE_PARAM(LMP_BASE, 3, 0, 12);
TUNE_PARAM(LMP_SCALE, 69, 25, 300);
// Improving nodes (see IMPROVING_RFP) keep LMP_IMPROVING_PCT percent of
// the late move pruning count before pruning: the position is getting
// better, so late quiet moves are likelier to matter. 100 = off. (2.10's
// version halved the count when not improving and lost; this one only
// searches more.)
TUNE_PARAM(LMP_IMPROVING_PCT, 100, 100, 300);  // 150 tested on 7.5: -1, off
// Non-improving LMP: when static eval is not improving over two plies ago,
// keep only LMP_NOT_IMP_PCT percent of the quiet-move count before pruning
// (min 1). 100 = off (9.2).
TUNE_PARAM(LMP_NOT_IMP_PCT, 70, 25, 100);
// Cut-node LMP: at an expected cut node, a quiet move that refutes usually
// comes early (TT move, killers, good history); once several have failed,
// the node is probably an all node in disguise, so late move pruning keeps
// only LMP_CUT_PCT percent of its usual quiet-move count there. 0 = off (8.20).
TUNE_PARAM(LMP_CUT_PCT, 0, 0, 100);

// SEE pruning: at depth <= SEE_PRUNE_DEPTH, moves that lose more than this
// much material on their square (static exchange) are skipped. Quiet moves
// get a margin growing with depth squared, captures one growing with depth.
// "Improving" (gentle version): the static evaluation is above the one two
// plies earlier (no information counts as improving). Improving nodes get a
// smaller reverse-futility margin (IMPROVING_RFP cp); late quiet moves
// (from the IMPROVING_LMR_MOVE-th) at non-PV nodes that are not improving
// get IMPROVING_LMR plies more reduction. Earlier versions (2.10) halved
// late move pruning and cut nodes by 35%: too much.
TUNE_PARAM(IMPROVING_RFP, 53, 0, 150);
TUNE_PARAM(IMPROVING_LMR, 1, 0, 2);
TUNE_PARAM(IMPROVING_LMR_MOVE, 10, 3, 20);

TUNE_PARAM(SEE_PRUNE_DEPTH, 6, 1, 12);
TUNE_PARAM(SEE_QUIET_MARGIN, 10, 5, 120);
TUNE_PARAM(SEE_CAPTURE_MARGIN, 67, 20, 300);
// Check SEE pruning: checking moves are spared by every pruning rule, but a
// check that loses more than CHECK_SEE_MARGIN cp per ply of depth (SEE) near
// the leaves is almost always a spite check; prune it too. 0 = off (8.21).
TUNE_PARAM(CHECK_SEE_MARGIN, 120, 0, 500);
// History-modulated quiet SEE pruning: shifts the quiet SEE threshold by
// quiet_history / SEE_QUIET_HIST_DIV (clamped to <= 0 so SEE == 0 moves are
// never pruned). 0 = off (8.12 behavior).
TUNE_PARAM(SEE_QUIET_HIST_DIV, 128, 0, 512);
// Capture futility: at depth <= CAP_FUT_DEPTH off the main line, a
// capture is skipped when the static evaluation plus the captured piece,
// CAP_FUT_BASE + CAP_FUT_MARGIN per ply and its capture history / 64
// still can't reach alpha (as Stockfish). 0 = off (8.4).
TUNE_PARAM(CAP_FUT_DEPTH, 5, 0, 10);
TUNE_PARAM(CAP_FUT_BASE, 150, 0, 500);
TUNE_PARAM(CAP_FUT_MARGIN, 110, 30, 300);

// Late move reductions by depth and move number, in hundredths of a ply:
// LMR_BASE + ln(depth) ln(move) * 100 / LMR_DIV (before tuning: 1 + ... / 2).
TUNE_PARAM(LMR_BASE, 64, -50, 250);
TUNE_PARAM(LMR_DIV, 280, 100, 500);
// A quiet move's history (its own plus both continuation histories) takes
// a ply off the reduction per LMR_HISTORY of score, or adds one per
// LMR_HISTORY below zero, at most two either way.
TUNE_PARAM(LMR_HISTORY, 5319, 500, 12000);
// Fractional quiet reductions: the table value (in hundredths) and the
// history term (a continuous LMR_HISTORY per ply, still at most two) are
// added before rounding down once, instead of each rounded on its own.
// 0 = off (whole plies each).
TUNE_PARAM(LMR_FRAC, 0, 0, 1);  // flat on 8.3.1
// Extra late move reduction at cut nodes (null-window nodes expected to
// fail high).
TUNE_PARAM(CUT_NODE_LMR, 1, 0, 3);
// Extra late move reduction for quiet moves when the hash move is a capture
// or promotion: the position is tactical and its best move is a noisy one,
// so the late quiets are less likely to matter.
TUNE_PARAM(TT_NOISY_LMR, 1, 0, 2);
// All-node memory: at a non-PV node whose table entry is an upper bound
// at or below alpha from a search at most TT_ALL_LMR_DEPTH plies shallower
// (too shallow to cut off), every move failed low last time, so late quiet
// moves get TT_ALL_LMR plies more reduction. 0 = off.
TUNE_PARAM(TT_ALL_LMR, 0, 0, 2);  // lost on 8.10
TUNE_PARAM(TT_ALL_LMR_DEPTH, 3, 1, 6);
// Hanging late quiets: a late quiet move that loses the moved piece in
// an exchange (static exchange below zero, checked before the move is
// made) gets SEE_LMR plies more reduction. 0 = off.
TUNE_PARAM(SEE_LMR, 0, 0, 2);  // lost on 8.11
// Surprise reductions: once a reduced late move at this node has beaten
// alpha and its full-depth re-search agreed, the move ordering here is
// not to be trusted, so later reduced moves at the node get a ply less.
// Only at depth <= LMR_SURPRISE_DEPTH (deeper nodes trigger far more
// often and the wider search costs depth). 0 = off.
TUNE_PARAM(LMR_SURPRISE_DEPTH, 10, 0, 20);
// Late quiet moves that give check are reduced too (1 on, 0 off: never
// reduced), a ply less than other quiets.
TUNE_PARAM(CHECK_LMR, 1, 0, 1);
// Late move reductions at the root: from the ROOT_LMR-th root move on, late
// moves are reduced there too, as at any other main-line node, and searched
// again in full if they beat alpha. 0 = off (8.17: never at the root).
TUNE_PARAM(ROOT_LMR, 0, 0, 40);
// Null move: a ply more reduction per NULL_EVAL_DIV centipawns the static
// evaluation is above beta, at most NULL_EVAL_MAX (0 = off; flat alone on
// 2.2 + IIR as "stronger null move v3").
// Deeper null-move reduction only for deep nodes: one more ply from depth
// NULL_DEEP_START, one more every NULL_DEEP_DIV plies after that. Shallow
// nodes keep 2-3 plies (bigger reductions there failed three times: the
// null search fell into quiescence or was clamped to 1 ply).
TUNE_PARAM(NULL_DEEP_START, 7, 6, 30);
TUNE_PARAM(NULL_DEEP_DIV, 3, 1, 12);
TUNE_PARAM(NULL_EVAL_DIV, 65, 0, 1000);
TUNE_PARAM(NULL_EVAL_MAX, 3, 0, 6);
// Null-move table guard: no null move when the table holds an upper bound
// below beta for this position (a search already found nothing reaching
// beta here, so passing is unlikely to). 0 = off (8.3.1).
TUNE_PARAM(NULL_TT_GUARD, 0, 0, 1);  // H0 vs 8.4; +3.9 at 2,500 vs 8.3.1
// Null-move verification: from depth NULL_VERIFY_DEPTH, a null move that
// fails high is checked by a normal search at the reduced depth with null
// moves banned for the next 3/4 of that depth in plies, so a zugzwang the
// pass hides can't cut. 0 = off (8.15).
TUNE_PARAM(NULL_VERIFY_DEPTH, 0, 0, 40);
// Null move only at cut nodes (null-window nodes expected to fail high).
// 0 = off (8.17: at every null-window node).
TUNE_PARAM(NULL_CUT_ONLY, 0, 0, 1);
// Threat-aware reductions: when the null move fails, the reply that refuted
// it is the opponent's threat. If it captures one of our pieces, moves of
// that piece (getting it out of the way) are reduced THREAT_LMR plies less.
// 0 = off (flat on 5.2).
TUNE_PARAM(THREAT_LMR, 1, 0, 3);
// Passed-pawn reductions: a quiet push of a passed pawn to the fifth rank or
// beyond (from the mover's side) gets PASSED_LMR plies less reduction. Such
// pushes are often the plan, and their effect shows only deeper. 0 = off (8.19).
TUNE_PARAM(PASSED_LMR, 0, 0, 2);
// History pruning: at depth <= HIST_PRUNE_DEPTH off the main line, a quiet
// move whose history (its own plus both continuation histories) is below
// -HIST_PRUNE_MARGIN per ply is skipped. 0 = off (flat on 5.2).
TUNE_PARAM(HIST_PRUNE_DEPTH, 3, 0, 8);
TUNE_PARAM(HIST_PRUNE_MARGIN, 6431, 500, 16000);
// Pruning on the main line: the rules that skip moves near the leaves
// (futility, late moves, history, SEE, capture futility) also apply at PV
// nodes, with the same margins, except at the root. 0 = off (8.17: only off
// the main line).
TUNE_PARAM(PV_PRUNE, 0, 0, 1);
// Quiet history updates: a bonus of HIST_BONUS_MUL * depth - HIST_BONUS_SUB
// (at most HIST_BONUS_MAX) for the move that cut off, the same against the
// quiet moves tried before it, applied with gravity toward +/-HIST_GRAVITY
// (main table) and +/-CONT_HIST_GRAVITY (continuation tables).
TUNE_PARAM(HIST_BONUS_MUL, 323, 50, 600);
TUNE_PARAM(HIST_BONUS_SUB, 29, 0, 600);
TUNE_PARAM(HIST_BONUS_MAX, 2461, 300, 4000);
// Quiet history curves (swarm-ordering, on 8.13): with HIST_CURVE 1 the quiet
// history updates (main, continuation, pawn, low-ply) use their own curves,
// quadratic in depth and separate for the cutoff move's bonus and the earlier
// quiets' malus: (QUAD * d * d + LIN * d - OFF), capped at MAX. Smaller than
// the linear bonus at depth 1-4 and steeper after; the malus runs about 10%
// above the bonus (8.9's 75% malus lost). Captures keep the linear bonus.
// 0 = off (8.13).
TUNE_PARAM(HIST_CURVE, 0, 0, 1);
TUNE_PARAM(HIST_BONUS_QUAD, 16, 0, 100);
TUNE_PARAM(HIST_BONUS_LIN, 240, 0, 600);
TUNE_PARAM(HIST_BONUS_OFF, 40, -300, 600);
TUNE_PARAM(HIST_MALUS_QUAD, 18, 0, 100);
TUNE_PARAM(HIST_MALUS_LIN, 264, 0, 600);
TUNE_PARAM(HIST_MALUS_OFF, 40, -300, 600);
TUNE_PARAM(HIST_MALUS_MAX, 2700, 300, 4000);
// PV-node history (swarm-ordering, on 8.15): the quiet histories learn only
// at beta cutoffs, so a PV node whose best move raised alpha without cutting
// off teaches them nothing. With EXACT_HIST_PCT > 0, at such a node (exact
// bound) whose best move is quiet, that move gets EXACT_HIST_PCT percent of
// the cutoff bonus in the main, continuation and low-ply histories, and the
// other quiets searched there the same malus. Killers unchanged. 0 = off (8.15).
TUNE_PARAM(EXACT_HIST_PCT, 0, 0, 200);  // 100 on 8.15: H0 at 40+0.4 (FAILED_EXPERIMENTS.md)
// Big-cutoff bonus: when the cutoff beats beta by more than
// HIST_BIG_CUT_CP, the history bonus is the one for a ply deeper (as
// Stockfish). 0 = off.
TUNE_PARAM(HIST_BIG_CUT, 0, 0, 1);  // lost on 8.3.1
TUNE_PARAM(HIST_BIG_CUT_CP, 80, 20, 300);

// Table-cutoff history: when the table's lower bound cuts off a non-PV
// node and its move is quiet, that move gets TT_CUT_BONUS_PCT percent of
// the usual cutoff bonus in its main and continuation histories, as if
// it had been searched and cut off (Stockfish does the same). 0 = off.
// 100 was flat on 8.3 (-0.5 over 1,340 games at 40+0.4), off.
TUNE_PARAM(TT_CUT_BONUS_PCT, 0, 0, 300);
// Threat history: the main history is kept in four tables by whether the
// move's start and target squares are attacked by the opponent
// (src/movepick.h: hist_bucket), as Ethereal and Berserk do. 0 = off (one
// table, 8.3.1).
TUNE_PARAM(THREAT_HIST, 1, 0, 1);
TUNE_PARAM(HIST_GRAVITY, 12573, 4000, 30000);
TUNE_PARAM(CONT_HIST_GRAVITY, 14859, 4000, 30000);
// Continuation history four plies back (our own previous move): read in
// ordering, history pruning and reductions next to the one- and two-ply
// rows, updated the same way. 0 = off (8.0).
TUNE_PARAM(CONT_PLY4, 0, 0, 1);
// Capture-split continuation history (swarm-ordering, on 8.16): each
// continuation row is kept twice, once for an earlier move that was quiet and
// once for one that captured. What answers a capture (often a recapture or
// an in-between move) differs from what answers a quiet move to the same
// square, and sharing a row lets one teach the other noise. Same reads and
// updates otherwise; the moves read through it are still only quiets.
// 0 = off (8.16). 1 lost at 40+0.4 (-8.6, H0; FAILED_EXPERIMENTS.md).
TUNE_PARAM(CONT_CAPT_SPLIT, 0, 0, 1);
// Eval-change history: when the opponent's last move was quiet, the
// change in static evaluation it caused (its eval before, ours after)
// trains the main history of that move: a quiet move that made the
// position better for its side is tried earlier elsewhere. The bonus is
// -EVAL_HIST_MUL / 10 times the sum of the two evaluations, clamped to
// +/-EVAL_HIST_MAX, plus EVAL_HIST_OFFSET. EVAL_HIST_MUL 0 = off (8.0). On in 8.1.
TUNE_PARAM(EVAL_HIST_MUL, 100, 0, 300);
TUNE_PARAM(EVAL_HIST_MAX, 1800, 200, 4000);
TUNE_PARAM(EVAL_HIST_OFFSET, 600, -1000, 1500);
// Prior countermove bonus: when every move here fails low, the opponent's
// quiet move that led here was strong; its main history entry and its
// continuation entries (from the parent's view) get PRIOR_BONUS_PCT percent
// of the usual cutoff bonus for this depth. 0 = off (8.1). 100 alone: flat
// (-1.8 over 2,298 games, 21% fewer nodes). v2 rewards only surprises: none
// when the move was the parent's first (already ordered first), double when
// it came after PRIOR_LATE_MOVE others (ordering had it wrong).
TUNE_PARAM(PRIOR_BONUS_PCT, 0, 0, 300);  // v2 at 50: -1.7 over 602 games, off
TUNE_PARAM(PRIOR_LATE_MOVE, 6, 1, 30);
// Countermove heuristic: a table by the opponent's last move (piece and
// target square) holding the quiet move that last cut off in reply to it;
// that move is tried right after the killers. 0 = off.
TUNE_PARAM(COUNTER_MOVE, 0, 0, 1);  // -7.6 at 8+0.08 on 8.16, off
// v2: 1 or more = the countermove is not tried early but gets this bonus
// on its quiet-ordering score (history sum). 0 = off.
TUNE_PARAM(COUNTER_BONUS, 8000, 0, 40000);  // 8.17: +3.7 at 40+0.4 vs 8.16 (-3.8 at 8+0.08)
// Pawn history: a third continuation-style table for quiet moves, indexed
// by the pawn structure (as Stockfish's pawnHistory), so a plan that works
// with these pawns is tried early in other positions with them. Used in
// move ordering only. 0 = off.
TUNE_PARAM(PAWN_HIST, 0, 0, 1);
// Pawn history v2: also counted in the history that scales late move
// reductions (1 = on), and held to its own lower gravity, as its entries
// are updated far more often than a continuation entry.
TUNE_PARAM(PAWN_HIST_LMR, 0, 0, 1);
TUNE_PARAM(PAWN_HIST_GRAVITY, 8000, 2000, 30000);
// Low-ply history (as Stockfish's lowPlyHistory): a quiet-move table per
// ply for the first plies from the root, cleared at each new search and
// trained by the same bonus and malus; added to quiet ordering at
// LOW_PLY_HIST / (ply + 1) percent. 0 = off (8.3.1).
TUNE_PARAM(LOW_PLY_HIST, 200, 0, 800);
// Capture history (src/movepick.h): the same bonus, gravity toward
// +/-CAPT_HIST_GRAVITY.
TUNE_PARAM(CAPT_HIST_GRAVITY, 26137, 4000, 30000);
// Quiescence capture history (swarm-ordering, on 8.18): a capture that
// causes a beta cutoff in quiescence (not in check) gets QS_CAPT_BONUS on its
// capture history, with the same gravity as the main search's update, so the
// many quiescence results also teach the capture ordering. The main search's
// depth-1 bonus is 294. 0 = off (8.18).
// Continuation history for quiescence evasions (swarm-ordering, on 8.20):
// in check in quiescence, the evasions are ordered by the main history plus
// the one- and two-ply continuation histories, as in the main search,
// instead of the main history alone. Ordering only. 0 = off (8.20). Not
// tested: bench moved only 871502 -> 871512, too rare to measure.
TUNE_PARAM(QS_EVASION_CONT, 0, 0, 1);
TUNE_PARAM(QS_CAPT_BONUS, 0, 0, 1000);  // 100: -1.1 vs 8.19 at 40+0.4, FAILED_EXPERIMENTS.md

// Singular extensions: from SINGULAR_DEPTH, a hash move that the table
// rates well above every alternative is searched a ply deeper. The test
// searches the other moves to half depth against the table's score less
// SINGULAR_MARGIN / 10 per ply (before tuning: 2 x depth).
TUNE_PARAM(SINGULAR_DEPTH, 8, 4, 14);
TUNE_PARAM(SINGULAR_MARGIN, 12, 5, 80);
// Double extension: off the main line, a hash move whose alternatives fall
// short by more than DOUBLE_EXT_MARGIN gets two plies, at most
// DOUBLE_EXT_MAX times on one line. Negative extension: when the
// alternatives do reach the test's score and the table's score beats beta,
// the hash move is searched a ply shallower.
TUNE_PARAM(DOUBLE_EXT_MARGIN, 20, 0, 100);
TUNE_PARAM(DOUBLE_EXT_MAX, 6, 0, 20);
// Triple extension: a double-extended hash move that is quiet, and whose
// alternatives fall short by more than TRIPLE_EXT_MARGIN, gets three
// plies; it counts toward DOUBLE_EXT_MAX. 0 = off (8.10).
TUNE_PARAM(TRIPLE_EXT_MARGIN, 100, 0, 400);
// Cut-node negative extension: when the singular test fails at a cut
// node and the table's score is below beta (the case the negative
// extension above leaves alone), the hash move is searched CUT_NEG_EXT
// plies shallower: other moves are as good, and a refutation is expected
// here anyway. 0 = off.
TUNE_PARAM(CUT_NEG_EXT, 1, 0, 2);
// Stronger negative extension: off the main line, when the alternatives
// reach the test's score and the table's score beats beta, the hash move is
// searched TT_NEG_EXT_EXTRA more plies shallower (two in all at 1). 0 = off
// (8.17).
TUNE_PARAM(TT_NEG_EXT_EXTRA, 0, 0, 2);
// Score-based negative extension: at other nodes (not cut nodes, and the
// table's score below beta), when the singular test's score reaches the
// table's score, the alternatives are as good as the hash move, so it is
// searched SING_SCORE_NEG_EXT ply shallower. 0 = off (8.17).
TUNE_PARAM(SING_SCORE_NEG_EXT, 0, 0, 1);
// Check extension: a ply more in check, while the remaining depth is below
// CHECK_EXT_DEPTH (6.1: always, i.e. MAX_PLY).
TUNE_PARAM(CHECK_EXT_DEPTH, 7, 1, 128);
// Single-reply extension: in check with only one legal reply, the line is
// forced, so it costs little to search it SINGLE_REPLY_EXT plies deeper (at
// any depth, on top of the check extension; not at the root, nor past half
// of MAX_PLY). 0 = off (8.19).
TUNE_PARAM(SINGLE_REPLY_EXT, 0, 0, 2);
// Late move reductions for captures: the table's value less
// CAPT_LMR_BASE hundredths of a ply (rounded down after), a ply less per CAPT_LMR_HISTORY of capture
// history (or more below zero), at most two either way.
TUNE_PARAM(CAPT_LMR_BASE, 128, 0, 300);
TUNE_PARAM(CAPT_LMR_HISTORY, 3825, 500, 16000);

// ProbCut: from PROBCUT_DEPTH at a non-PV node, a capture that wins enough
// material (SEE) and still beats beta + PROBCUT_MARGIN in a search
// PROBCUT_REDUCTION plies shallower is taken as proof of a cutoff.
TUNE_PARAM(PROBCUT_DEPTH, 4, 3, 10);
TUNE_PARAM(PROBCUT_MARGIN, 190, 50, 500);
TUNE_PARAM(PROBCUT_REDUCTION, 4, 2, 6);
// ProbCut margin when the static eval is improving: PROBCUT_MARGIN minus
// PROBCUT_IMPROVING cp, so an improving node tries ProbCut more readily.
// 0 = off (8.15).
TUNE_PARAM(PROBCUT_IMPROVING, 0, 0, 200);
// Table ProbCut: a stored lower bound from a search up to TT_PROBCUT_SLACK
// plies shallower than this one that beats beta by TT_PROBCUT_MARGIN is
// taken as a cutoff here, without a search (the table already ran the
// shallower search ProbCut would). 0 = off (8.12).
TUNE_PARAM(TT_PROBCUT_MARGIN, 0, 0, 1000);  // stopped near H0 vs 8.12 (-15.7 at 400 games)
TUNE_PARAM(TT_PROBCUT_SLACK, 4, 1, 8);

// Time use, in percent of the planned time: after a depth, the search stops
// once past the plan scaled by how settled it is. A best move just changed
// gets TM_STABLE_BASE; each further depth it survives takes TM_STABLE_STEP
// off, for up to TM_STABLE_DEPTHS depths. A score that fell since the last
// depth adds TM_DROP_PER_CP per centipawn, at most TM_DROP_MAX.
TUNE_PARAM(TM_STABLE_BASE, 130, 60, 250);
TUNE_PARAM(TM_STABLE_STEP, 10, 0, 40);
TUNE_PARAM(TM_STABLE_DEPTHS, 6, 1, 12);
TUNE_PARAM(TM_DROP_PER_CP, 1, 0, 5);
TUNE_PARAM(TM_DROP_MAX, 40, 0, 150);
// Search effort: from depth TM_NODE_DEPTH the plan is also scaled by
// TM_NODE_BASE - TM_NODE_MUL / 100 x the percentage of the search's nodes
// spent on the best move. A best move that took nearly all the effort (its
// rivals fell quickly) means a clear position: stop sooner. One that took
// little (its rivals needed real work) means a contested one: think on.
// Off (base 100, mul 0): flat on 5.2.
TUNE_PARAM(TM_NODE_DEPTH, 6, 1, 20);
TUNE_PARAM(TM_NODE_BASE, 150, 50, 300);
TUNE_PARAM(TM_NODE_MUL, 100, 0, 250);
// Surprise clock: when the opponent plays the reply the last search
// expected, that search already looked at this position (the table is full
// of it), so the plan is scaled by TM_EXPECTED_PCT percent; after any other
// reply, by TM_SURPRISE_PCT. Off (100 / 100): -10 on 5.2.
TUNE_PARAM(TM_EXPECTED_PCT, 100, 30, 150);
TUNE_PARAM(TM_SURPRISE_PCT, 100, 50, 200);
// Score drop since our last move: the plan grows TM_MOVE_DROP_PER_CP percent
// per centipawn this depth's score is below our previous search's final
// score (two plies ago, same side), at most TM_MOVE_DROP_MAX; a rise saves
// as much, at most TM_MOVE_RISE_MAX (as Stockfish's falling eval). 0 = off.
TUNE_PARAM(TM_MOVE_DROP_PER_CP, 0, 0, 5);
TUNE_PARAM(TM_MOVE_DROP_MAX, 40, 0, 150);
TUNE_PARAM(TM_MOVE_RISE_MAX, 20, 0, 80);
// Best-move churn: a running count of best-move changes across depths, in
// which each depth keeps TM_CHURN_DECAY percent of the count and a change
// adds 100. The plan grows TM_CHURN_PCT percent of the count (so a best
// move that keeps flipping earns up to TM_CHURN_PCT x 100 / (100 -
// TM_CHURN_DECAY) percent more), which TM_STABLE_* can't see once the
// latest move has held for a few depths. 0 = off.
TUNE_PARAM(TM_CHURN_PCT, 15, 0, 60);
TUNE_PARAM(TM_CHURN_DECAY, 50, 0, 90);

// Correction history entries are in 1/CORR_GRAIN centipawns, each within
// +/-CORR_LIMIT_CP; each update moves every table's entry by depth + 1
// parts in CORR_WEIGHT_SCALE (at most CORR_MAX_WEIGHT) of what the tables
// together still get wrong. With one table, a running average of the error.
// The non-pawn tables learn at CORR_NON_PAWN_RATE percent of that speed: at
// full speed all three chased the same error and the sum overshot.
// Values from an SPSA run (Oct 2026, 2,000 pairs at 8+0.08, from 64, 16, 25).
constexpr int CORR_GRAIN = 256;
constexpr int CORR_WEIGHT_SCALE = 256;
TUNE_PARAM(CORR_LIMIT_CP, 45, 16, 127);
TUNE_PARAM(CORR_MAX_WEIGHT, 15, 4, 64);
// The most, in centipawns, one search result may differ from the corrected
// evaluation as far as the correction histories learn from it: a combination
// that swings the score by hundreds says little about the evaluation of
// similar positions. 0 = no cap (8.18). On in 8.19.
TUNE_PARAM(CORR_ERROR_CAP_CP, 150, 0, 2000);
TUNE_PARAM(CORR_NON_PAWN_RATE, 20, 5, 100);
// The last-two-moves table, far sparser, learns at CORR_CONT_RATE percent
// and is held within +/-CORR_CONT_LIMIT_CP (the cautious version from 4.0,
// even with it then; retried on a newer network as the owner suggested).
TUNE_PARAM(CORR_CONT_RATE, 10, 2, 100);
TUNE_PARAM(CORR_CONT_LIMIT_CP, 16, 4, 127);
// The minor-piece and major-piece tables (each keyed by both sides' pieces
// of that kind plus the kings) learn at CORR_MINMAJ_RATE percent, held
// within +/-CORR_MINMAJ_LIMIT_CP. 0 = off.
TUNE_PARAM(CORR_MINMAJ_RATE, 0, 0, 100);
TUNE_PARAM(CORR_MINMAJ_LIMIT_CP, 32, 8, 127);
// Threat correction history (new): a seventh table keyed by which of the
// side to move's pieces (not pawns) the opponent attacks, by square. The
// network's estimate is least reliable with pieces en prise, and which
// ones are hanging is a pattern it can learn to correct. Learns at
// CORR_THREAT_RATE percent, held within +/-CORR_THREAT_LIMIT_CP. 0 = off.
// 20 on 8.14 lost (-13 Elo at 8+0.08; FAILED_EXPERIMENTS.md).
TUNE_PARAM(CORR_THREAT_RATE, 0, 0, 100);
TUNE_PARAM(CORR_THREAT_LIMIT_CP, 32, 8, 127);
// King-placement correction history (new, own design): an eighth table
// keyed only by where the two kings stand, per side to move (2 x 4,096
// entries, so it fills fast and every position uses it). Learns what the
// network gets wrong systematically for a given king placement: castled
// versus uncastled, kings facing each other, kings on the same wing.
// Learns at CORR_KING_RATE percent, held within +/-CORR_KING_LIMIT_CP.
// 0 = off.
TUNE_PARAM(CORR_KING_RATE, 0, 0, 100);
TUNE_PARAM(CORR_KING_LIMIT_CP, 24, 4, 127);
// Alpha-raise reductions (new, own design): once a move at this node has
// raised alpha without cutting off (so a PV node already holds a good
// move), later quiet moves get ALPHA_RAISE_LMR more plies of reduction:
// beating that move is less likely, and if one does the re-search
// catches it. 0 = off.
TUNE_PARAM(ALPHA_RAISE_LMR, 0, 0, 3);
// Re-search depth from the reduced search's own result. A late move that
// beat alpha in its reduced search is searched again at full depth; how
// far it beat the best score so far says how much that second search
// deserves. By more than RESEARCH_DEEPER_CP + 2 x depth centipawns: a ply
// deeper than full depth (the move looks really better, so make sure). By
// less than RESEARCH_SHALLOWER_CP: a ply shallower (it only just got
// there). Known from Stockfish. Reductions, and so re-searches, grow with
// depth: meant for longer time controls. 0 = off (each). On since 6.9:
// +12 +/- 9 at 40+0.4, +9 +/- 10 at 8+0.08, vs 6.8.
TUNE_PARAM(RESEARCH_DEEPER_CP, 40, 0, 200);
TUNE_PARAM(RESEARCH_SHALLOWER_CP, 8, 0, 50);
// Re-search history: a reduced late quiet move that is searched again at
// full depth trains its continuation history entries on that second
// search: the usual bonus for its depth when it beats alpha again, the
// same against it when it doesn't (as Stockfish), times POST_LMR_PCT / 100.
// 0 = off.
TUNE_PARAM(POST_LMR_PCT, 0, 0, 200);  // lost on 8.4
// ALPHA_RAISE_CUT: once a move in a node raises alpha without reaching
// beta (so a PV node, with a good move already in hand), the moves after
// it are searched this many plies shallower. Only between depths
// ALPHA_RAISE_MIN and ALPHA_RAISE_MAX, and not on mate scores. 0 = off.
TUNE_PARAM(ALPHA_RAISE_CUT, 0, 0, 2);  // stopped flat vs 8.17 (+0.2, 1,460 games), off
TUNE_PARAM(ALPHA_RAISE_MIN, 3, 2, 10);
TUNE_PARAM(ALPHA_RAISE_MAX, 11, 4, 64);
// ROOT_NODE_ORDER: from the second iteration on, root moves after the hash
// move are searched in order of the nodes their subtrees have used so far
// in this search (most first); moves with equal counts keep the move
// picker's order. A move that needed a big tree is one the search found
// hard to refute, so it is the likeliest to take over. 0 = off.
TUNE_PARAM(ROOT_NODE_ORDER, 0, 0, 1);  // stopped flat vs 8.18 (-0.7, 978 games), off
// COUNTER_LMR: the countermove (the quiet that last refuted the opponent's
// previous move, kept since 8.17) is reduced this many plies less in late
// move reductions, as killers already are; it is skipped when it equals a
// killer, which has had its ply. 0 = off.
TUNE_PARAM(COUNTER_LMR, 0, 0, 2);  // duplicate of the LMR swarm's test; off here
// NULL_THREAT_MARGIN: when the null move fails and its (fail-soft, so an
// upper bound) score is more than this many cp below beta, passing loses
// badly: the opponent has a big threat (mates included). At that node the
// move loop prunes nothing (late move, futility, history and SEE pruning),
// so every defence is searched. Reductions are unchanged. 0 = off.
TUNE_PARAM(NULL_THREAT_MARGIN, 0, 0, 3000);  // 300 lost vs 8.19 (-2.5 over 2,378 games), off
// QS_CHECKS (quiet checks at the first quiescence ply): H0 vs 8.20, code
// removed at the 8.21 merge; see commit 274f83c.

// TM_MOVES: the share of the clock planned per move is 1 / TM_MOVES
// (6.3: 25, +27 +/- 17 over 6.2.1's 40; 20 was no better than 25).
TUNE_PARAM(TM_MOVES, 25, 10, 80);
// Time by material: the moves planned for (TM_MOVES above) slide with the
// men on the board (pawns and pieces, kings included): TM_MOVES_FULL at 32,
// TM_MOVES_FEW at TM_FEW_MEN or fewer, linear in between. More moves
// planned with a full board spends less in the opening and keeps it for
// the middlegame, where most games are decided. 7.0 spends about 0.31 s a
// move on moves 9-20 at 8+0.08 against Renegade's 0.26, then less than it
// from move 20. Off = both equal to TM_MOVES (25 / 25).
TUNE_PARAM(TM_MOVES_FULL, 25, 10, 80);
TUNE_PARAM(TM_MOVES_FEW, 25, 10, 80);
TUNE_PARAM(TM_FEW_MEN, 12, 2, 30);
// PARTIAL_ITER: when the clock stops a depth part-way, a root move that
// already beat the previous depth's best move in it is played. On since
// 6.4 (flat alone on 6.2.1; +11 +/- 7 together with QS_TT and ASP_DELTA).
TUNE_PARAM(PARTIAL_ITER, 1, 0, 1);
// HIST_DECAY_SHIFT: every search starts by shifting all history tables
// right by this (2 = keep a quarter, as Engine 1.6 did before history
// gravity; 0 = keep everything, 6.5: +8 +/- 8 over 6.4's 2).
TUNE_PARAM(HIST_DECAY_SHIFT, 0, 0, 4);
// TM_FAIL_LOW_PCT: when the previous depth's best move fails low at the
// root, the hard time limit grows to this percentage of itself (still
// within half the clock), so the re-search can find a replacement
// (played even from an unfinished depth with PARTIAL_ITER). 100 = off;
// 6.6: 150, +10 +/- 9 over 6.5.
TUNE_PARAM(TM_FAIL_LOW_PCT, 150, 100, 300);
// Clock by game state (all 100 = off), fitted from 8,171 saved games at
// 8+0.08: a side that is TM_DECIDED_CP or more ahead or behind has a median
// of 15 moves left to play, and one within TM_DRAWISH_CP of level after ply
// TM_DRAWISH_PLY has 11, and in both the result rarely changes; the fight
// is everywhere else. So the plan is scaled by TM_DECIDED_PCT in the
// first, TM_DRAWISH_PCT in the second, and TM_OPEN_PCT in the rest.
TUNE_PARAM(TM_DECIDED_PCT, 100, 20, 100);
TUNE_PARAM(TM_DECIDED_CP, 400, 150, 1000);
TUNE_PARAM(TM_DRAWISH_PCT, 100, 20, 100);
TUNE_PARAM(TM_DRAWISH_CP, 20, 5, 60);
TUNE_PARAM(TM_DRAWISH_PLY, 60, 0, 200);
TUNE_PARAM(TM_OPEN_PCT, 100, 100, 150);
// QS_TT: quiescence probes the table and stores its results at depth 0.
// On since 6.4 (+3 +/- 9 alone on 6.3).
TUNE_PARAM(QS_TT, 1, 0, 1);
// QS_TT_MOVE: quiescence stores the capture that raised alpha in the table
// (it stored none) and tries the table's move first when it is a capture
// or promotion (or any move in check). 0 = off (8.3.1).
TUNE_PARAM(QS_TT_MOVE, 0, 0, 1);  // flat-negative on 8.3.1 (both sessions)

// Quiescence stand-pat softening: when the corrected static evaluation
// alone beats beta (outside a mate score), return the average of it and
// beta instead, as Stockfish does: a stand pat far above beta is an
// estimate, not a proven margin. The main search's version (fail-high
// softening, 7.0) was flat; this one passed on 8.3: H1, +7.0 +/- 5.4
// over 1,982 games at 40+0.4 (with an earlier, cut-short run, about +4
// over 4,900). 0 = off.
TUNE_PARAM(QS_STANDPAT_SOFT, 1, 0, 1);
// Quiescence capture fail-high softening: a capture that beats beta returns
// (score + beta) / 2, as the stand-pat already does (8.3.1). 0 = off.
TUNE_PARAM(QS_FH_SOFT, 0, 0, 1);  // flat on 8.3.1
// QS_EVASION_PRUNE: in check in quiescence, once an evasion has been
// searched and the side is not being mated, quiet evasions that SEE says
// lose material are skipped. 0 = off (8.11).
TUNE_PARAM(QS_EVASION_PRUNE, 0, 0, 1);
// QS_CHIST_PRUNE: out of check in quiescence, once a capture has been
// searched, later captures whose capture history is below -QS_CHIST_PRUNE
// are skipped (they keep failing in similar positions). 0 = off (8.12).
TUNE_PARAM(QS_CHIST_PRUNE, 0, 0, 20000);
// QS_FUT_MARGIN (new): out of check in quiescence, when the stand pat is
// at least this far below alpha, captures that don't win material (SEE
// below 1) are skipped: an even trade leaves the side still short of alpha.
// 0 = off.
TUNE_PARAM(QS_FUT_MARGIN, 120, 0, 600);
// QS_RECAP_PLY (new): out of check, from this many quiescence plies deep
// on, only recaptures on the last move's square are searched; longer
// chains of unrelated captures that deep are mostly noise. 0 = off.
TUNE_PARAM(QS_RECAP_PLY, 0, 0, 20);
// Late-capture limit in quiescence (new, own design): out of check, once
// QS_LATE_LIMIT captures have been searched at a node, the rest (ordered
// last by victim value and capture history) are skipped; promotions are
// still searched. 0 = off.
TUNE_PARAM(QS_LATE_LIMIT, 3, 0, 20);
// IIR_STALE_GAP (new): internal iterative reduction also at cut nodes whose
// remembered best move comes from a search more than this many plies
// shallower; such a move is little better than none. 0 = off.
TUNE_PARAM(IIR_STALE_GAP, 0, 0, 20);  // stopped: duplicates IIR_TT_GAP (H0 on claude/swarm-lmr)
// PAWN_END_EXT (new): a capture that takes the last piece other than kings
// and pawns gets this many plies more. Pawn endings turn on exact counting
// (opposition, races) that the evaluation gets wrong. 0 = off.
TUNE_PARAM(PAWN_END_EXT, 0, 0, 2);  // H0 vs 8.16 at 40+0.4
// KILLER_RESET (new): on entering a node, clear the killers two plies down,
// so this node's grandchildren start from killers found under this node
// and not from an unrelated branch searched earlier. 0 = off.
TUNE_PARAM(KILLER_RESET, 0, 0, 1);  // stopped near-H0 vs 8.17
// TT_FRESH_MARGIN: a result for a position already in the table replaces
// it when its depth is at least the stored depth minus this (Stockfish
// uses 4), so newer, nearly as deep results win. 0 = the old rule (only
// an equal or deeper search, or an exact score, replaces).
// UPCOMING_REP: at a node where the side to move can return in one
// reversible move to a position from 3 or more plies ago (since the last
// capture, pawn move or null move), raise alpha to the draw score: the
// repetition is ours to take. 0 = off (8.10).
TUNE_PARAM(UPCOMING_REP, 0, 0, 1);
// DRAW_JITTER: a repetition or fifty-move draw inside the search scores
// +1 or -1 (from the node count) instead of 0, so lines into a draw are
// not all tied and the search keeps looking past them. 0 = off (8.20).
TUNE_PARAM(DRAW_JITTER, 0, 0, 1);  // flat vs 8.20 (+0.4 over 1,940 games), off
// CAPT_HIST_PRUNE: near the leaves (depth <= CAPT_HIST_PRUNE_DEPTH), once a
// move has been searched, skip a capture whose capture history is below
// -CAPT_HIST_PRUNE x depth: captures like it have kept failing here. 0 = off (8.21).
TUNE_PARAM(CAPT_HIST_PRUNE, 0, 0, 20000);  // 3000: +3.4 vs 8.21, +1.7 vs 8.22 (laptop, 3,784 games); with SPSA values failed; dropped
TUNE_PARAM(CAPT_HIST_PRUNE_DEPTH, 4, 1, 8);
// FUT_IMPROVING: the quiet futility margin is FUT_IMPROVING cp wider when
// the static evaluation is improving (better than two plies ago): a rising
// position prunes fewer quiet moves. 0 = off (8.22).
TUNE_PARAM(FUT_IMPROVING, 0, 0, 200);  // dropped untested (12 games vs 8.22); FUT_NOT_IMP_CP failed on 9.3
// REFUTER_SAFE: the killers and the countermove (moves that refuted a
// sibling here, or this very reply) are exempt from history pruning: their
// global history can be poor while they are right in this spot. 0 = off (9.3).
TUNE_PARAM(REFUTER_SAFE, 0, 0, 1);
TUNE_PARAM(TT_FRESH_MARGIN, 3, 0, 8);  // 8.4.1
// TT_COLLISION_MARGIN: protects deep current-generation TT entries from being
// clobbered by much shallower writes from colliding keys (127 = always replace).
TUNE_PARAM(TT_COLLISION_MARGIN, 4, 0, 127);
// TT_PV_FRESH: extra slack for a PV node's result to replace a deeper
// entry of the same position (Stockfish adds 2), since PV results matter
// most. 0 = off.
TUNE_PARAM(TT_PV_FRESH, 0, 0, 4);  // 2 alone on 8.14: flat (FAILED_EXPERIMENTS.md)
// ASP_DELTA: the first aspiration window's half-width (6.4: 15; 35 before,
// 15 alone was 0 +/- 12 on 6.3).
TUNE_PARAM(ASP_DELTA, 16, 5, 100);
// ASP_FH_REDUCE: each fail high of an aspiration window re-searches a ply
// shallower (down to depth - 3), as Stockfish does: a fail high usually
// means a better move was found, which a shallower search confirms faster.
// A fail low resets it and also pulls beta to the middle of the old window.
// 1 from 8.10; 0 = off (8.9 and before).
TUNE_PARAM(ASP_FH_REDUCE, 1, 0, 1);
// ASP_TREND_PCT (new): the aspiration window is centred not on the last
// depth's score but ahead of it along the trend of the last two depths, by
// this percentage of the change between them, at most the window's
// half-width: a score that keeps rising usually rises again. 0 = off;
// 50 (half the last change) under SPRT vs 8.13.
TUNE_PARAM(ASP_TREND_PCT, 0, 0, 100);
// Optimism (OPT_*): the side the engine plays rates its own positions a
// little higher when the last finished depth said it was ahead, and a little
// lower when behind (the opponent's positions get the mirror shift). The
// shift is OPT_MAX * s / (|s| + OPT_SCALE) for the last depth's score s, and
// fades with the material left (factor (OPT_MAT_BASE + m) / (OPT_MAT_BASE +
// 78), m = 1/3/3/5/9 per piece): a uniform shift would change nothing, so the
// effect is to keep pieces on (and avoid draws) when ahead, and to welcome
// trades and draws when behind. 0 = off.
TUNE_PARAM(OPT_MAX, 0, 0, 100);
TUNE_PARAM(OPT_SCALE, 150, 20, 600);
TUNE_PARAM(OPT_MAT_BASE, 40, 0, 400);

using LmrTable = std::array<std::array<std::int8_t, 64>, 64>;
LmrTable make_lmr() {
  LmrTable t{};
  for (int d = 1; d < 64; d++)
    for (int m = 1; m < 64; m++)
      t[d][m] = std::int8_t(LMR_BASE / 100.0 + std::log(d) * std::log(m) / (LMR_DIV / 100.0));
  return t;
}
LmrTable LMR = make_lmr();

// The same reductions in hundredths of a ply (for captures, whose offset
// CAPT_LMR_BASE is in hundredths too, so values between whole plies count).
using Lmr100Table = std::array<std::array<std::int16_t, 64>, 64>;
Lmr100Table make_lmr100() {
  Lmr100Table t{};
  for (int d = 1; d < 64; d++)
    for (int m = 1; m < 64; m++)
      t[d][m] = std::int16_t(LMR_BASE + std::log(d) * std::log(m) * 10000.0 / LMR_DIV);
  return t;
}
Lmr100Table LMR100 = make_lmr100();

// Mate scores are stored relative to the position, not the root, so they
// stay correct when the position is reached at a different depth.
// Tablebase scores too.
int to_tt(int score, int ply) {
  if (score >= TB_WIN - MAX_PLY) return score + ply;
  if (score <= -(TB_WIN - MAX_PLY)) return score - ply;
  return score;
}

int from_tt(int score, int ply) {
  if (score >= TB_WIN - MAX_PLY) return score - ply;
  if (score <= -(TB_WIN - MAX_PLY)) return score + ply;
  return score;
}

// The tables apply with no castling rights, few enough pieces, and (for
// the win/draw/loss tables in the search) right after a capture or pawn move.
bool tb_applies(const Position& pos) {
  return tb::largest() > 0 && pos.castling_rights() == 0 && popcount(pos.pieces()) <= tb::largest();
}

// Every square the side not to move attacks (for threat history), or 0
// when threat history is off.
Bitboard attacks_by_them(const Position& pos) { return pos.attacks_by(~pos.side_to_move()); }
Bitboard enemy_attacks(const Position& pos) { return THREAT_HIST ? attacks_by_them(pos) : 0; }

// Fifty-move draw check that does not override checkmate on the 100th half-move.
bool is_fifty_move_draw(const Position& pos) {
  if (!pos.is_fifty_move()) return false;
  if (!pos.in_check()) return true;
  MoveList ev;
  generate_legal(pos, ev);
  return ev.size() > 0;
}

// Whether the pawn of colour `us` now on `to` has no enemy pawn ahead of it
// on its own or a neighbouring file.
bool is_passed_pawn(const Position& pos, Square to, Color us) {
  const Bitboard file = file_bb(to);
  const Bitboard files = file | ((file << 1) & ~FILE_A) | ((file >> 1) & ~FILE_H);
  const int rank = rank_of(to);
  const Bitboard ahead = us == WHITE ? (rank >= 7 ? 0 : ~Bitboard(0) << (8 * (rank + 1)))
                                     : (rank <= 0 ? 0 : ~Bitboard(0) >> (8 * (8 - rank)));
  return !(pos.pieces(Color(us ^ 1), PAWN) & files & ahead);
}

// Does the side to move have anything besides pawns and its king?
bool has_pieces(const Position& pos) {
  const Color us = pos.side_to_move();
  return pos.pieces(us) & ~pos.pieces(us, PAWN) & ~pos.pieces(us, KING);
}

std::string score_to_uci(int score) {
  if (!is_mate_score(score)) return "cp " + std::to_string(score);
  const int plies = MATE - std::abs(score);
  const int moves = (plies + 1) / 2;
  return "mate " + std::to_string(score > 0 ? moves : -moves);
}

}  // namespace

bool SearchWorker::corr_minmaj_on() { return CORR_MINMAJ_RATE > 0; }
bool SearchWorker::corr_threat_on() { return CORR_THREAT_RATE > 0; }
bool SearchWorker::corr_king_on() { return CORR_KING_RATE > 0; }
#ifdef ENGINE_TUNE
bool SearchWorker::cont_capt_split_alloc() { return true; }
bool SearchWorker::pawn_hist_alloc() { return true; }
#else
bool SearchWorker::cont_capt_split_alloc() { return CONT_CAPT_SPLIT != 0; }
bool SearchWorker::pawn_hist_alloc() { return PAWN_HIST != 0; }
#endif

void SearchWorker::set_threat_key(const Position& pos, int ply) {
  if (!corr_threat_on()) return;
  const Color us = pos.side_to_move();
  const Bitboard hanging = attacks_by_them(pos) & pos.pieces(us) & ~pos.pieces(us, PAWN) & ~pos.pieces(us, KING);
  threat_key_[ply] = (hanging * 0x9E3779B97F4A7C15ULL) >> 50;  // 14 bits: CORR_SIZE
}

void search_params_changed() {
  LMR = make_lmr();
  LMR100 = make_lmr100();
}

TimeBudget allocate_time(const SearchLimits& limits, Color us, int move_overhead_ms, int men) {
  TimeBudget b;
  if (limits.infinite) return b;
  if (limits.movetime >= 0) {
    // Fixed time per move: the next depth usually takes longer than all the
    // previous ones together, so don't start one past half the time.
    b.hard_ms = std::max<std::int64_t>(1, limits.movetime - move_overhead_ms);
    b.soft_ms = std::max<std::int64_t>(1, b.hard_ms / 2);
    return b;
  }
  const int time = us == WHITE ? limits.wtime : limits.btime;
  if (time < 0) return b;  // no clock given: depth or node limited, or unlimited
  const int inc = us == WHITE ? limits.winc : limits.binc;
  const std::int64_t remaining = std::max<std::int64_t>(1, time - move_overhead_ms);
  int planned = TM_MOVES;
  if (men > 0 && (TM_MOVES_FULL != TM_MOVES || TM_MOVES_FEW != TM_MOVES)) {
    const int span = std::max(1, 32 - int(TM_FEW_MEN));
    const int above = std::clamp(men - int(TM_FEW_MEN), 0, span);
    planned = TM_MOVES_FEW + (TM_MOVES_FULL - TM_MOVES_FEW) * above / span;
  }
  const int moves_to_go = limits.movestogo > 0 ? std::min(limits.movestogo, planned) : planned;
  // Plan a share of the clock plus most of the increment, but never more
  // than a fifth of what is left (half before the last move of a time
  // control), and abort at three times the plan or half the clock. Searches
  // often run past the plan, and with a short clock the increment alone
  // would otherwise be overspent move after move until the clock ran out;
  // these caps make it settle instead.
  const std::int64_t soft_cap = moves_to_go == 1 ? remaining / 2 : remaining / 5;
  const std::int64_t hard_cap = moves_to_go == 1 ? remaining * 3 / 4 : remaining / 2;
  b.soft_ms = std::max<std::int64_t>(1, std::min(soft_cap, remaining / moves_to_go + inc * 3 / 4));
  b.hard_ms = std::max<std::int64_t>(b.soft_ms, std::min(hard_cap, b.soft_ms * 3));
  b.hard_cap_ms = std::max(b.hard_ms, hard_cap);
  b.adaptive = true;
  return b;
}

// ------------------------------------------------------------- the search

void SearchWorker::new_game() {
  std::fill(&history_[0][0][0], &history_[0][0][0] + 4 * COLOR_NB * 64 * 64, std::int16_t(0));
  std::fill(&capt_history_[0][0][0][0], &capt_history_[0][0][0][0] + 2 * PIECE_NB * 64 * 6, std::int16_t(0));
  std::fill(cont_history_.begin(), cont_history_.end(), std::int16_t(0));
  std::fill(pawn_history_.begin(), pawn_history_.end(), std::int16_t(0));
  std::fill(std::begin(counter_moves_), std::end(counter_moves_), Move());
  std::fill(&corr_history_[0][0], &corr_history_[0][0] + COLOR_NB * CORR_SIZE, std::int16_t(0));
  std::fill(&corr_non_pawn_[0][0][0], &corr_non_pawn_[0][0][0] + COLOR_NB * COLOR_NB * CORR_SIZE, std::int16_t(0));
  std::fill(corr_cont_.begin(), corr_cont_.end(), std::int16_t(0));
  std::fill(&corr_minor_[0][0], &corr_minor_[0][0] + COLOR_NB * CORR_SIZE, std::int16_t(0));
  std::fill(&corr_major_[0][0], &corr_major_[0][0] + COLOR_NB * CORR_SIZE, std::int16_t(0));
  std::fill(&corr_threat_[0][0], &corr_threat_[0][0] + COLOR_NB * CORR_SIZE, std::int16_t(0));
  std::fill(&corr_king_[0][0], &corr_king_[0][0] + COLOR_NB * 64 * 64, std::int16_t(0));
  clear_eval_cache();
  last_search_ply_ = -1;
}

int SearchWorker::optimism(const Position& pos) const {
  const int o = optimism_[pos.side_to_move()];
  if (!o) return 0;
  const int m = popcount(pos.pieces(PAWN)) + 3 * popcount(pos.pieces(KNIGHT) | pos.pieces(BISHOP)) +
                5 * popcount(pos.pieces(ROOK)) + 9 * popcount(pos.pieces(QUEEN));
  return o * (int(OPT_MAT_BASE) + m) / (int(OPT_MAT_BASE) + 78);
}

std::int64_t SearchWorker::elapsed_ms() const {
  return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start_).count();
}

void SearchWorker::check_limits() {
  nodes_.store(nodes_local_, std::memory_order_relaxed);
  if (!can_stop_) return;
  if ((stop_flag_ && stop_flag_->load(std::memory_order_relaxed)) ||
      (hard_ms_ >= 0 && elapsed_ms() >= hard_ms_) || (max_nodes_ && nodes_local_ >= max_nodes_))
    stopped_ = true;
}

std::string SearchWorker::info_line(int depth, int score, bool lowerbound, const std::vector<Move>& pv,
                                    std::int64_t elapsed, int multipv) const {
  if (elapsed < 0) elapsed = elapsed_ms();
  const std::uint64_t nodes = total_nodes ? total_nodes() : nodes_local_;
  std::string line = "info depth " + std::to_string(depth) +
                     (multipv ? " multipv " + std::to_string(multipv) : "") + " score " + score_to_uci(score) +
                     (lowerbound ? " lowerbound" : "") + " nodes " + std::to_string(nodes) + " nps " +
                     std::to_string(nodes * 1000 / std::max<std::int64_t>(elapsed, 1)) + " time " +
                     std::to_string(elapsed) + (tbhits_ ? " tbhits " + std::to_string(tbhits_) : "") + " pv";
  for (Move m : pv) line += " " + m.uci();
  return line;
}

int SearchWorker::search_root(int depth, int previous, int before_previous) {
  root_depth_ = depth;
  if (depth < 5 || is_mate_score(previous)) return negamax(depth, -INF, INF, 0, false, false);
  // Aspiration window: expect a score near the last one, widen if wrong.
  int score;
  int delta = ASP_DELTA;
  const int centre = previous + std::clamp((previous - before_previous) * int(ASP_TREND_PCT) / 100, -delta, delta);
  int alpha = centre - delta, beta = centre + delta;
  int fail_highs = 0;
  for (;;) {
    root_depth_ = std::max(1, depth - fail_highs);
    score = negamax(root_depth_, alpha, beta, 0, false, false);
    if (stopped_) break;
    if (score <= alpha) {
      beta = ASP_FH_REDUCE ? (alpha + beta) / 2 : beta;
      alpha = std::max(-INF, alpha - delta);
      fail_highs = 0;
      root_prev_searched_ = false;  // the re-search must reach the old best move again
    } else if (score >= beta) {
      beta = std::min(INF, beta + delta);
      if (ASP_FH_REDUCE) fail_highs = std::min(fail_highs + 1, 3);
    } else break;
    delta *= 2;
  }
  root_depth_ = depth;
  return score;
}

SearchResult SearchWorker::search(Position& pos, const SearchLimits& limits, const TimeBudget& budget,
                                  const std::atomic<bool>* stop,
                                  const std::function<void(const std::string&)>& on_info) {
  pos_ = &pos;
  nodes_local_ = 0;
  nodes_.store(0, std::memory_order_relaxed);
  tbhits_ = 0;
  null_min_ply_ = 0;
  root_move_nodes_.fill(0);
  stopped_ = false;
  can_stop_ = false;
  stop_flag_ = stop;
  hard_ms_ = budget.hard_ms;
  hard_fail_low_ms_ = budget.adaptive ? std::min(budget.hard_cap_ms, budget.hard_ms * TM_FAIL_LOW_PCT / 100) : budget.hard_ms;
  max_nodes_ = limits.nodes;
  start_ = budget.start;
  for (auto& k : killers_) k[0] = k[1] = Move();
  std::fill(&low_ply_history_[0][0], &low_ply_history_[0][0] + LOW_PLY_N * CONT_INDEX, std::int16_t(0));
  if (HIST_DECAY_SHIFT > 0) {
    for (auto& table : history_)
      for (auto& row : table)
        for (std::int16_t& h : row) h = std::int16_t(h >> HIST_DECAY_SHIFT);  // as Engine 1.6: an arithmetic shift, rounding down
    for (std::int16_t& h : cont_history_) h = std::int16_t(h >> HIST_DECAY_SHIFT);
    for (std::int16_t& h : pawn_history_) h = std::int16_t(h >> HIST_DECAY_SHIFT);
    for (auto& by_bucket : capt_history_)
      for (auto& by_piece : by_bucket)
        for (auto& by_to : by_piece)
          for (std::int16_t& h : by_to) h = std::int16_t(h >> HIST_DECAY_SHIFT);
  }

  SearchResult result;
  MoveList legal;
  generate_legal(pos, legal);
  if (legal.size() == 0) {
    result.score = pos.in_check() ? -MATE : 0;
    return result;
  }
  result.best = legal[0];
  result.pv = {legal[0]};

  // Several lines asked for (analysis): ranked by searching, also in the
  // tables, which only name one move.
  const int lines = std::min(limits.multipv, int(legal.size()));
  if (lines > 1) return search_multipv(limits, budget, lines, on_info);

  // In the tables: play their move (it keeps the result and, by distance
  // to zero, wins within the fifty-move rule), no search needed.
  Move tb_move;
  tb::Wdl tb_wdl;
  if (tb_applies(pos) && tb::probe_root(pos, legal, tb_move, tb_wdl)) {
    result.best = tb_move;
    result.pv = {tb_move};
    result.score = tb_wdl == tb::WIN ? TB_WIN - 1 : tb_wdl == tb::LOSS ? -(TB_WIN - 1) : 0;
    result.depth = 1;
    if (on_info)
      on_info("info depth 1 score " + score_to_uci(result.score) + " nodes 0 tbhits 1 time " +
              std::to_string(elapsed_ms()) + " pv " + tb_move.uci());
    return result;
  }

  const int max_depth = limits.depth > 0 ? std::min(limits.depth, MAX_PLY - 1) : MAX_PLY - 1;
  optimism_[WHITE] = optimism_[BLACK] = 0;
  int previous = 0;
  int before_previous = 0;
  int stable_depths = 0;  // depths the best move has stayed the same
  int churn = 0;          // decaying count of best-move changes, x100
  for (int depth = 1; depth <= max_depth; depth++) {
    root_prev_best_ = result.best;
    root_prev_searched_ = false;
    const int score = search_root(depth, previous, before_previous);
    nodes_.store(nodes_local_, std::memory_order_relaxed);
    if (stopped_) {
      // An unfinished depth can't be trusted, except for a move that beat
      // the previous depth's best move after that one was searched.
      if (PARTIAL_ITER && depth > 1 && root_prev_searched_ && pv_length_[0] > 0 && pv_table_[0][0] != result.best) {
        result.pv.assign(pv_table_[0], pv_table_[0] + pv_length_[0]);
        result.best = result.pv[0];
        result.score = root_pv_score_;
        // Tell the GUI, so the last PV it saw starts with the move played.
        // The depth is unfinished, so the score is the new move's so far.
        if (on_info) on_info(info_line(depth, root_pv_score_, root_pv_lower_, result.pv));
      }
      break;
    }
    can_stop_ = true;

    const int drop = depth > 1 ? previous - score : 0;
    before_previous = depth > 1 ? previous : score;
    previous = score;
    if (OPT_MAX && !is_mate_score(score)) {
      const int o = int(OPT_MAX) * score / (std::abs(score) + int(OPT_SCALE));
      optimism_[pos.side_to_move()] = o;
      optimism_[~pos.side_to_move()] = -o;
    }
    const Move last_best = result.best;
    if (pv_length_[0] > 0) {
      result.pv.assign(pv_table_[0], pv_table_[0] + pv_length_[0]);
      result.best = result.pv[0];
    }
    stable_depths = result.best == last_best ? stable_depths + 1 : 0;
    if (depth > 1) churn = churn * int(TM_CHURN_DECAY) / 100 + (result.best == last_best ? 0 : 100);
    result.score = score;
    result.depth = depth;

    const std::int64_t elapsed = elapsed_ms();
    if (on_info) on_info(info_line(depth, score, false, result.pv, elapsed));

    if (legal.size() == 1 && depth >= 4) break;  // only one move: no need to think
    if (is_mate_score(score) && MATE - std::abs(score) <= depth) break;  // forced mate found
    if (budget.soft_ms >= 0) {
      std::int64_t soft = budget.soft_ms;
      if (budget.adaptive) {
        // Settled searches stop early, unsettled ones think on (the hard
        // limit still applies).
        const int stability = TM_STABLE_BASE - TM_STABLE_STEP * std::min(stable_depths, int(TM_STABLE_DEPTHS));
        const int falling = std::clamp(drop * TM_DROP_PER_CP, 0, int(TM_DROP_MAX));
        soft = soft * stability / 100 * (100 + falling) / 100;
        if (TM_CHURN_PCT) soft = soft * (100 + churn * int(TM_CHURN_PCT) / 100) / 100;
        if (TM_MOVE_DROP_PER_CP && last_search_ply_ >= 0 && pos.game_ply() == last_search_ply_ + 2 &&
            !is_mate_score(score)) {
          const int move_drop = std::clamp((last_search_score_ - score) * int(TM_MOVE_DROP_PER_CP),
                                           -int(TM_MOVE_RISE_MAX), int(TM_MOVE_DROP_MAX));
          soft = soft * (100 + move_drop) / 100;
        }
        const int state_pct = std::abs(score) >= TM_DECIDED_CP ? int(TM_DECIDED_PCT)
                              : std::abs(score) <= TM_DRAWISH_CP && pos.game_ply() >= TM_DRAWISH_PLY ? int(TM_DRAWISH_PCT)
                              : int(TM_OPEN_PCT);
        soft = soft * state_pct / 100;
        if (depth >= TM_NODE_DEPTH && nodes_local_ > 0) {
          const int best_share = int(root_move_nodes_[result.best.from() * 64 + result.best.to()] * 100 / nodes_local_);
          soft = soft * std::max(TM_NODE_BASE - best_share * TM_NODE_MUL / 100, 10) / 100;
        }
      }
      if (elapsed >= soft) break;
    }
    if (limits.soft_nodes && nodes_local_ >= limits.soft_nodes) break;
    if (stop && stop->load(std::memory_order_relaxed)) break;
  }
  nodes_.store(nodes_local_, std::memory_order_relaxed);
  result.nodes = nodes_local_;
  // For the next move's clock: our final score here, if it was a timed search.
  last_search_ply_ = budget.adaptive && result.depth > 0 && !is_mate_score(result.score) ? pos.game_ply() : -1;
  last_search_score_ = result.score;
  return result;
}

// Each depth searches the root `count` times, every time without the moves
// already found at that depth. A depth is reported once all its lines are
// done, so the lines shown always belong together.
SearchResult SearchWorker::search_multipv(const SearchLimits& limits, const TimeBudget& budget, int count,
                                          const std::function<void(const std::string&)>& on_info) {
  struct Line {
    int score = 0;
    std::vector<Move> pv;
  };
  std::vector<Line> lines, earlier;  // of the last finished depth, and the one before
  const int max_depth = limits.depth > 0 ? std::min(limits.depth, MAX_PLY - 1) : MAX_PLY - 1;
  SearchResult result;
  root_prev_best_ = Move();
  for (int depth = 1; depth <= max_depth; depth++) {
    std::vector<Line> found;
    for (int i = 0; i < count; i++) {
      root_hint_ = depth > 1 ? lines[i].pv[0] : Move();
      const int previous = depth > 1 ? lines[i].score : 0;
      Line line;
      line.score = search_root(depth, previous, depth > 2 ? earlier[i].score : previous);
      if (stopped_) break;
      line.pv.assign(pv_table_[0], pv_table_[0] + pv_length_[0]);
      root_skip_.push_back(line.pv[0]);
      found.push_back(std::move(line));
    }
    nodes_.store(nodes_local_, std::memory_order_relaxed);
    root_skip_.clear();
    root_hint_ = Move();
    if (stopped_) break;  // an unfinished depth: keep the last one
    can_stop_ = true;
    // A later line can come out above an earlier one: best first.
    std::stable_sort(found.begin(), found.end(), [](const Line& a, const Line& b) { return a.score > b.score; });
    earlier = std::exchange(lines, std::move(found));
    result.best = lines[0].pv[0];
    result.pv = lines[0].pv;
    result.score = lines[0].score;
    result.depth = depth;
    const std::int64_t elapsed = elapsed_ms();
    if (on_info)
      for (int i = 0; i < count; i++)
        on_info(info_line(depth, lines[i].score, false, lines[i].pv, elapsed, i + 1));
    // Every line a forced mate: nothing left to find.
    if (std::all_of(lines.begin(), lines.end(),
                    [&](const Line& l) { return is_mate_score(l.score) && MATE - std::abs(l.score) <= depth; }))
      break;
    if (budget.soft_ms >= 0 && elapsed >= budget.soft_ms) break;
    if (stop_flag_ && stop_flag_->load(std::memory_order_relaxed)) break;
  }
  nodes_.store(nodes_local_, std::memory_order_relaxed);
  result.nodes = nodes_local_;
  last_search_ply_ = -1;  // not a game move: no score for the next move's clock
  return result;
}

int SearchWorker::negamax(int depth, int alpha, int beta, int ply, bool cut_node, bool after_null, Move excluded) {
  Position& pos = *pos_;
  pv_length_[ply] = ply;
  if ((count_node() & 2047) == 0) check_limits();
  if (stopped_) return 0;
  const bool pv_node = beta - alpha > 1;

  if (ply > 0) {
    // A repeated position, insufficient material, or the fifty-move rule (not checkmate) is a draw.
    if (pos.insufficient_material()) return 0;
    if (pos.is_repetition() || is_fifty_move_draw(pos)) return DRAW_JITTER ? 1 - int(nodes_local_ & 2) : 0;
    if (ply >= MAX_PLY - 1) return evaluate(pos);
    // Mate distance pruning: no line from here beats a mate already found nearer the root.
    alpha = std::max(alpha, -MATE + ply);
    beta = std::min(beta, MATE - ply - 1);
    if (alpha >= beta) return alpha;
    // Upcoming repetition: if we can move straight back into a position seen
    // a few plies ago, a draw is already in hand, so the score is at least 0.
    if (UPCOMING_REP && alpha < 0 && pos.has_upcoming_repetition()) {
      alpha = 0;
      if (alpha >= beta) return alpha;
    }
  }

  double_exts_[ply + 1] = double_exts_[ply];  // for children reached outside the move loop (null move, ProbCut)
  const bool in_check = pos.in_check();
  if (in_check && depth < CHECK_EXT_DEPTH) depth++;  // look further when in check, near the leaves (Berserk 8)
  if (SINGLE_REPLY_EXT && in_check && ply > 0 && ply < MAX_PLY / 2 && !excluded) {
    MoveList replies;
    generate_legal(pos, replies);
    if (replies.size() == 1) depth += SINGLE_REPLY_EXT;  // a forced reply: follow it further
  }
  if (depth <= 0) return quiesce(alpha, beta, ply);

  // Transposition table: reuse an earlier result for this position if it
  // was searched deeply enough, or at least try its best move first.
  TTEntry& tte = tt_.entry(pos.key());
  const std::uint32_t check = TranspositionTable::check(pos.key());
  // A test search with a move left out doesn't take the table's result,
  // which counts every move.
  // Nor does the root when it leaves out the MultiPV lines already found.
  const bool skipping = ply == 0 && !root_skip_.empty();
  const bool excluding = bool(excluded) || skipping;
  Move tt_move;
  int tt_eval = EVAL_NONE, tt_score = 0, tt_depth = 0;
  Bound tt_bound = BOUND_NONE;
  if (tte.bound() != BOUND_NONE && tte.key == check) {
    tte.refresh(tt_.gen());
    tt_move = Move::from_raw(tte.move);
    tt_eval = tte.eval;
    tt_score = from_tt(tte.score, ply);
    tt_depth = tte.depth;
    tt_bound = tte.bound();
    if (!pv_node && !excluding && tte.depth >= depth) {
      const int score = tt_score;
      if (tt_bound == BOUND_EXACT || (tt_bound == BOUND_LOWER && score >= beta) ||
          (tt_bound == BOUND_UPPER && score <= alpha)) {
        if (TT_CUT_BONUS_PCT && score >= beta && tt_move && !tt_move.is_capture() && !tt_move.is_promotion()) {
          const Piece pc = pos.piece_on(tt_move.from());
          if (pc != NO_PIECE && color_of(pc) == pos.side_to_move()) {
            const int amount = std::min(HIST_BONUS_MUL * depth - HIST_BONUS_SUB, int(HIST_BONUS_MAX)) * TT_CUT_BONUS_PCT / 100;
            if (amount > 0) {
              const int index = pc * 64 + tt_move.to();
              std::int16_t& h =
                  history_[hist_bucket(enemy_attacks(pos), tt_move)][bfly_row(pos.side_to_move(), tt_move)][tt_move.to()];
              h = std::int16_t(h + amount - h * amount / HIST_GRAVITY);
              for (int back = 1; back <= 2; back++)
                if (std::int16_t* row = cont_row(ply, back))
                  row[index] = std::int16_t(row[index] + amount - row[index] * amount / CONT_HIST_GRAVITY);
            }
          }
        }
        return score;
      }
    }
  }
  // Tablebases: an exact result for this position. Off the root, only right
  // after a capture or pawn move (the tables don't know the fifty-move count).
  if (ply > 0 && !excluding && pos.halfmove_clock() == 0 && tb_applies(pos)) {
    const tb::Wdl wdl = tb::probe_wdl(pos);
    if (wdl != tb::FAILED) {
      tbhits_++;
      const int score = wdl == tb::WIN ? TB_WIN - ply : wdl == tb::LOSS ? -TB_WIN + ply : 0;
      const Bound bound = wdl == tb::WIN ? BOUND_LOWER : wdl == tb::LOSS ? BOUND_UPPER : BOUND_EXACT;
      if (bound == BOUND_EXACT || (bound == BOUND_LOWER && score >= beta) || (bound == BOUND_UPPER && score <= alpha)) {
        tte.key = check;
        tte.move = 0;
        tte.score = std::int16_t(to_tt(score, ply));
        tte.depth = std::int8_t(std::min(depth + 6, MAX_PLY - 1));
        tte.set_bound(bound, tt_.gen());
        tte.eval = EVAL_NONE;
        return score;
      }
    }
  }

  // Internal iterative reduction: with no remembered best move the ordering
  // here is poor, so a full-depth search is mostly wasted; go a ply shallower.
  if (ply > 0 && depth >= 4 &&
      (!tt_move || (IIR_STALE_GAP && cut_node && !pv_node && !excluding && tt_depth + int(IIR_STALE_GAP) < depth)))
    depth--;

  if (KILLER_RESET && ply + 2 < MAX_PLY) killers_[ply + 2][0] = killers_[ply + 2][1] = Move();

  int raw_eval = 0, static_eval = 0, corr_cp = 0;
  Square threat_sq = NO_SQUARE;  // our piece the null move's refutation captures
  bool null_threat = false;  // passing loses badly (NULL_THREAT_MARGIN)
  if (!in_check) {
    // The table keeps the static evaluation: reuse it rather than evaluate again.
    raw_eval = tt_eval != EVAL_NONE ? tt_eval : evaluate(pos);
    set_threat_key(pos, ply);
    // Corrected by what searches of this pawn structure have found.
    corr_cp = corr_total(pos, ply) / CORR_GRAIN;
    static_eval = raw_eval + corr_cp + optimism(pos);
  }
  eval_stack_[ply] = in_check ? EVAL_NONE : static_eval;
  if (EVAL_HIST_MUL && !in_check && !excluding && ply >= 1 && eval_stack_[ply - 1] != EVAL_NONE && ply_move_[ply - 1] >= 0) {
    const Move prev = pos.last_move();
    if (prev && !prev.is_capture() && !prev.is_promotion()) {
      const int sum = eval_stack_[ply - 1] + static_eval;
      const int amount = std::clamp(-EVAL_HIST_MUL * sum / 10, -int(EVAL_HIST_MAX), int(EVAL_HIST_MAX)) + EVAL_HIST_OFFSET;
      std::int16_t& h = history_[ply_bucket_[ply - 1]][ply_bfly_[ply - 1] / 64][ply_bfly_[ply - 1] % 64];
      h = std::int16_t(h + amount - h * std::abs(amount) / HIST_GRAVITY);
    }
  }
  const bool improving = !in_check && (ply < 2 || eval_stack_[ply - 2] == EVAL_NONE || static_eval > eval_stack_[ply - 2]);
  const int eval = static_eval;
  if (!in_check) {
    if (!pv_node && !excluding && !is_mate_score(beta)) {
      // Table ProbCut: a shallower stored search already beat beta by a wide margin.
      if (TT_PROBCUT_MARGIN && tt_bound == BOUND_LOWER && tt_depth >= depth - TT_PROBCUT_SLACK &&
          !is_mate_score(tt_score) && tt_score >= beta + TT_PROBCUT_MARGIN)
        return tt_score - TT_PROBCUT_MARGIN;
      // Reverse futility: so far ahead that a shallow search won't change it
      // (a little sooner when the position is getting better).
      const int rfp_extra = (depth > RFP_DEPTH ? int(RFP_DEEP_QUAD) * (depth - RFP_DEPTH) * (depth - RFP_DEPTH) : 0) +
                            std::abs(corr_cp) * int(CORR_RFP_PCT) / 100;
      if ((depth <= RFP_DEPTH || depth <= RFP_DEEP_DEPTH) &&
          eval - RFP_MARGIN * NET_MARGIN_PCT / 100 * depth - rfp_extra + (improving ? int(IMPROVING_RFP) : 0) >= beta)
        return RFP_SOFT && !is_mate_score(eval) ? (eval + beta) / 2 : eval;
      // Null move: if passing still leaves us at or above beta, a real move
      // would too. Not without pieces, where passing could be best (zugzwang).
      if (!after_null && depth >= 3 && eval >= beta && (!NULL_CUT_ONLY || cut_node) && has_pieces(pos) &&
          ply >= null_min_ply_ &&
          !(NULL_TT_GUARD && tt_bound == BOUND_UPPER && tt_score < beta)) {
        const int reduction = (depth >= 7 ? 3 : 2) + (depth >= NULL_DEEP_START ? 1 + (depth - NULL_DEEP_START) / NULL_DEEP_DIV : 0) +
                              (NULL_EVAL_DIV > 0 ? std::min((eval - beta) / std::max(int(NULL_EVAL_DIV), 1), int(NULL_EVAL_MAX)) : 0);
        ply_move_[ply] = -1;
        pos.make_null_move();
        tt_.prefetch(pos.key());
        const int score = -negamax(depth - 1 - reduction, -beta, -beta + 1, ply + 1, !cut_node, true);
        pos.unmake_null_move();
        if (stopped_) return 0;
        if (NULL_THREAT_MARGIN && score < beta - NULL_THREAT_MARGIN) null_threat = true;
        if (score >= beta) {
          if (!NULL_VERIFY_DEPTH || depth < NULL_VERIFY_DEPTH || null_min_ply_ > 0)
            return is_mate_score(score) ? beta : score;
          // Verify: search this node at the reduced depth without null moves.
          const int verify_depth = std::max(depth - 1 - reduction, 1);
          null_min_ply_ = ply + 3 * verify_depth / 4;
          const int verified = negamax(verify_depth, beta - 1, beta, ply, false, false);
          null_min_ply_ = 0;
          pv_length_[ply] = ply;  // the verification search wrote this node's PV
          if (stopped_) return 0;
          if (verified >= beta) return is_mate_score(score) ? beta : score;
        } else
        // The child's PV starts with its refutation of the pass: the threat.
        if (pv_length_[ply + 1] > ply + 1) {
          const Move threat = pv_table_[ply + 1][ply + 1];
          if (threat.is_capture() && pos.piece_on(threat.to()) != NO_PIECE &&
              color_of(pos.piece_on(threat.to())) == pos.side_to_move())
            threat_sq = threat.to();
        }
      }
      // ProbCut: a good capture that beats beta by a wide margin in a
      // shallower search almost surely beats beta here. Skipped when the
      // table already says a search this deep stays below that margin.
      const int probcut_beta = beta + PROBCUT_MARGIN - (improving ? int(PROBCUT_IMPROVING) : 0);
      if (depth >= PROBCUT_DEPTH && !is_mate_score(probcut_beta) &&
          !(tt_bound != BOUND_NONE && tt_depth >= depth - (PROBCUT_REDUCTION - 1) && tt_score < probcut_beta)) {
        MoveList captures;
        generate_pseudo_legal(pos, captures, true);
        int scores[MoveList::MAX_MOVES];
        const Bitboard pc_threats = capt_def_hist_on() ? enemy_attacks(pos) : 0;
        score_tactical(pos, captures, scores, &capt_history_, pc_threats);
        const int probcut_depth = depth - PROBCUT_REDUCTION;
        for (int i = 0; i < captures.count; i++) {
          const Move move = pick_next(captures, scores, i);
          if (!pos.see_ge(move, probcut_beta - static_eval) || !pos.legal(move)) continue;
          ply_move_[ply] = pos.piece_on(move.from()) * 64 + move.to();
          ply_capt_[ply] = CONT_CAPT_SPLIT && move.is_capture();
          pos.make_move(move);
          // A quiescence search first, which is cheap; the real test only if it passes.
          int score = -quiesce(-probcut_beta, -probcut_beta + 1, ply + 1);
          if (score >= probcut_beta && probcut_depth > 0)
            score = -negamax(probcut_depth, -probcut_beta, -probcut_beta + 1, ply + 1, !cut_node, false);
          pos.unmake_move();
          if (stopped_) return 0;
          if (score >= probcut_beta) {
            const int store_depth = probcut_depth + 1;
            const bool can_replace =
                tte.bound() == BOUND_NONE || tte.gen() != tt_.gen() ||
                (tte.key == check ? store_depth >= tte.depth : store_depth + int(TT_COLLISION_MARGIN) >= tte.depth);
            if (can_replace) {
              tte.key = check;
              tte.move = move.raw();
              tte.score = std::int16_t(to_tt(score, ply));
              tte.depth = std::int8_t(store_depth);
              tte.set_bound(BOUND_LOWER, tt_.gen());
              tte.eval = std::int16_t(raw_eval);
            }
            return score;
          }
        }
      }
    }
  }

  // Where moves may be skipped near the leaves (each rule has its own depth).
  const bool prune_node = (!pv_node || (PV_PRUNE && ply > 0)) && !in_check;
  // Futility: near the leaves, quiet moves can't lift a hopeless position.
  const bool fut_node = prune_node && depth <= FUT_DEPTH;
  const int fut_value = static_eval + (FUT_BASE + FUT_MARGIN * NET_MARGIN_PCT / 100 * depth) + (improving ? int(FUT_IMPROVING) : 0);
  // With FUT_HIST_DIV, `futile` means even the best history can't save a
  // quiet move here; fut_per_move means each quiet move is tested on its own.
  const bool futile = fut_node && fut_value + (FUT_HIST_DIV ? FUT_HIST_CLAMP : 0) <= alpha;
  const bool fut_per_move = FUT_HIST_DIV && fut_node && !futile && fut_value - FUT_HIST_CLAMP <= alpha;
  const bool prune_late = prune_node && depth <= LMP_DEPTH;
  const int lmp_quiets_base = LMP_BASE + depth * depth * LMP_SCALE / 100;
  const int lmp_quiets_imp = improving ? lmp_quiets_base * LMP_IMPROVING_PCT / 100
                                       : std::max(1, lmp_quiets_base * int(LMP_NOT_IMP_PCT) / 100);
  const int lmp_quiets = LMP_CUT_PCT && cut_node ? std::max(1, lmp_quiets_imp * int(LMP_CUT_PCT) / 100) : lmp_quiets_imp;
  const bool see_prune = prune_node && depth <= SEE_PRUNE_DEPTH;
  int quiets_tried = 0;
  std::uint16_t quiets_searched[MoveList::MAX_MOVES];  // (bucket << 13) | (bfly_row * 64 + to)
  std::uint16_t quiets_index[MoveList::MAX_MOVES];     // piece * 64 + to (continuation/pawn/low-ply)
  std::int16_t* captures_searched[MoveList::MAX_MOVES];  // capture history entries of captures tried
  int captures_count = 0;
  int quiets_count = 0;
  int best_quiet_slot = -1;  // EXACT_HIST_PCT: the best move's slot in quiets_searched, if quiet

  const Move killer1 = killers_[ply][0], killer2 = killers_[ply][1];
  const int counter_index = (COUNTER_MOVE || COUNTER_BONUS) && ply >= 1 ? ply_move_[ply - 1] : -1;
  const Move counter_move = counter_index >= 0 ? counter_moves_[counter_index] : Move();
  std::int16_t* const cont1 = cont_row(ply, 1);
  std::int16_t* const cont2 = cont_row(ply, 2);
  std::int16_t* const cont4 = CONT_PLY4 ? cont_row(ply, 4) : nullptr;
  std::int16_t* const pawn_row =
      PAWN_HIST ? &pawn_history_[(pos.pawn_key() & (PAWN_HIST_SIZE - 1)) * CONT_INDEX] : nullptr;
  std::int16_t* const low_ply_row = LOW_PLY_HIST && ply < LOW_PLY_N ? low_ply_history_[ply] : nullptr;
  MovePicker picker(pos, skipping ? root_hint_ : excluding ? Move() : tt_move, killer1, killer2, history_, cont1, cont2, &capt_history_,
                    pawn_row, cont4, 0, low_ply_row, LOW_PLY_HIST / (ply + 1), bool(THREAT_HIST), counter_move,
                    COUNTER_MOVE ? 0 : COUNTER_BONUS);
  const int alpha_at_start = alpha;
  int best_score = -INF;
  Move best_move;
  int legal = 0;
  bool lmr_surprised = false;  // a reduced move here beat alpha at full depth
  int raise_cut = 0;  // plies taken off later moves once alpha was raised (ALPHA_RAISE_CUT)
  int alpha_raises = 0;        // moves here that raised alpha without cutting off

  // Root effort ordering (ROOT_NODE_ORDER): the picker's moves, reordered.
  MoveList root_order;
  int root_at = 0;
  const bool root_list = ROOT_NODE_ORDER && ply == 0 && root_depth_ >= 2 && !excluding;
  if (root_list) {
    while (const Move m = picker.next()) root_order.moves[root_order.count++] = m;
    const Move first = skipping ? root_hint_ : tt_move;
    const auto effort = [&](Move m) {
      return m == first ? ~std::uint64_t(0) : root_move_nodes_[m.from() * 64 + m.to()];
    };
    std::stable_sort(root_order.moves, root_order.moves + root_order.count,
                     [&](Move a, Move b) { return effort(a) > effort(b); });
  }
  const auto next_move = [&] {
    if (!root_list) return picker.next();
    return root_at < root_order.count ? root_order.moves[root_at++] : Move();
  };

  while (const Move move = next_move()) {
    if (move == excluded || !pos.legal(move)) continue;
    if (skipping && std::find(root_skip_.begin(), root_skip_.end(), move) != root_skip_.end()) continue;
    const bool quiet = !move.is_capture() && !move.is_promotion();
    const Piece piece = pos.piece_on(move.from());
    const int bucket = quiet ? hist_bucket(picker.threats(), move) : 0;
    const int bfly = bfly_row(pos.side_to_move(), move);
    std::int16_t* const capt_entry =
        move.is_capture()
            ? &capt_history_[capt_def_hist_on() ? capt_bucket(picker.threats(), move) : 0][piece][move.to()][captured_type(pos, move)]
            : nullptr;
    legal++;

    // Pruned moves are decided before making them, which is cheaper. None
    // that give check, which is worked out only when a rule gets that far.
    if (legal > 1 && best_score > -(TB_WIN - MAX_PLY) && !null_threat) {
      int checks = -1;  // whether the move gives check; -1: not known yet
      const auto gives_check = [&] {
        if (checks < 0) checks = pos.gives_check(move);
        return checks == 1;
      };
      // Once one quiet move is pruned by these two rules, every later one is
      // too: the picker skips generating/scoring remaining quiets.
      if (futile && quiet && !gives_check()) {
        picker.skip_quiets();
        continue;
      }
      // Late move pruning: moves ordered this late almost never matter here.
      if (prune_late && quiet && !gives_check() && ++quiets_tried > lmp_quiets) {
        picker.skip_quiets();
        continue;
      }
      int quiet_history = 0;
      const bool need_quiet_hist =
          prune_node && quiet &&
          (depth <= HIST_PRUNE_DEPTH || (see_prune && SEE_QUIET_HIST_DIV > 0) || fut_per_move);
      if (need_quiet_hist) {
        const int index = piece * 64 + move.to();
        quiet_history = history_[bucket][bfly][move.to()] + (cont1 ? cont1[index] : 0) + (cont2 ? cont2[index] : 0) +
                        (cont4 ? cont4[index] : 0);
      }
      // History-aware quiet futility (FUT_HIST_DIV): this move alone.
      if (fut_per_move && quiet &&
          fut_value + std::clamp(quiet_history / int(FUT_HIST_DIV ? FUT_HIST_DIV : 1), -int(FUT_HIST_CLAMP), int(FUT_HIST_CLAMP)) <= alpha &&
          !gives_check())
        continue;
      // History pruning: quiet moves that have kept failing in similar
      // positions, near the leaves, once something has been searched.
      if (prune_node && quiet && depth <= HIST_PRUNE_DEPTH &&
          quiet_history < -HIST_PRUNE_MARGIN * depth && !gives_check() &&
          !(REFUTER_SAFE && (move == killer1 || move == killer2 || move == counter_move)))
        continue;
      // SEE pruning: the move loses too much material to be worth a look this close to the leaves.
      if (see_prune) {
        const int see_margin =
            quiet ? std::min(0, -SEE_QUIET_MARGIN * depth * depth - (SEE_QUIET_HIST_DIV > 0 ? quiet_history / SEE_QUIET_HIST_DIV : 0))
                  : -SEE_CAPTURE_MARGIN * depth;
        if (!pos.see_ge(move, see_margin) &&
            (!gives_check() || (CHECK_SEE_MARGIN && !pos.see_ge(move, -int(CHECK_SEE_MARGIN) * depth))))
          continue;
      }
      // Capture-history pruning (CAPT_HIST_PRUNE): captures that keep failing here.
      if (CAPT_HIST_PRUNE && prune_node && depth <= CAPT_HIST_PRUNE_DEPTH && capt_entry && !move.is_promotion() &&
          *capt_entry < -int(CAPT_HIST_PRUNE) * depth && !gives_check())
        continue;
      // Capture futility: even winning this piece with room to spare can't reach alpha.
      if (prune_node && depth <= CAP_FUT_DEPTH && move.is_capture() && !move.is_promotion() &&
          static_eval + CAP_FUT_BASE + CAP_FUT_MARGIN * depth + SEE_VALUE[captured_type(pos, move)] + *capt_entry / 64 <= alpha &&
          !gives_check())
        continue;
    }

    // Singular extension: is the hash move the only good one here? Search
    // the others, shallower, against the table's score less a margin. If
    // none reaches it, the hash move gets a ply more. If they do and the
    // margin is still at or above beta, several moves beat beta: cut off.
    int extension = 0;
    if (move == tt_move && !excluding && ply > 0 && ply < 2 * root_depth_ && depth >= SINGULAR_DEPTH &&
        tt_depth >= depth - 3 && (tt_bound == BOUND_LOWER || tt_bound == BOUND_EXACT) && !is_mate_score(tt_score)) {
      const int singular_beta = tt_score - SINGULAR_MARGIN * depth / 10;
      const int score = negamax((depth - 1) / 2, singular_beta - 1, singular_beta, ply, cut_node, false, move);
      pv_length_[ply] = ply;  // the test search wrote this node's PV
      if (stopped_) return 0;
      if (score < singular_beta) {
        extension = 1;
        if (!pv_node && score < singular_beta - DOUBLE_EXT_MARGIN && double_exts_[ply] < DOUBLE_EXT_MAX) extension = 2;
        if (extension == 2 && TRIPLE_EXT_MARGIN && !move.is_capture() && !move.is_promotion() &&
            score < singular_beta - TRIPLE_EXT_MARGIN)
          extension = 3;  // nothing else comes anywhere near: look much deeper
      } else if (singular_beta >= beta) {
        return singular_beta;
      } else if (tt_score >= beta) {
        extension = -1 - (pv_node ? 0 : int(TT_NEG_EXT_EXTRA));  // other moves come close and this one is expected to cut: less effort here
      } else if (cut_node) {
        extension = -CUT_NEG_EXT;  // not singular, and a refutation is expected here anyway
      } else if (score >= tt_score) {
        extension = -int(SING_SCORE_NEG_EXT);  // the alternatives match the hash move's score
      }
    }
    // Into a pure pawn ending: the captured piece is the last one besides
    // kings and pawns (so the capturer is a king or pawn).
    if (PAWN_END_EXT && extension <= 0 && ply < 2 * root_depth_ && move.is_capture() && !move.is_promotion() &&
        (pos.pieces() & ~(pos.pieces(PAWN) | pos.pieces(KING))) == square_bb(move.to()))
      extension = int(PAWN_END_EXT);
    const int new_depth = depth - 1 + extension - raise_cut;
    double_exts_[ply + 1] = double_exts_[ply] + (extension >= 2);

    ply_move_[ply] = piece * 64 + move.to();
    ply_capt_[ply] = CONT_CAPT_SPLIT && move.is_capture();
    ply_bucket_[ply] = bucket;
    ply_bfly_[ply] = bfly * 64 + move.to();
    move_number_[ply] = legal;
    const bool see_loses = SEE_LMR && quiet && depth >= 3 && legal > 2 && ply > 0 && !pos.see_ge(move, 0);
    const std::uint64_t nodes_before = nodes_local_;
    pos.make_move(move);
    if (new_depth > 0 || QS_TT) tt_.prefetch(pos.key());  // the child probes the table (quiescence only with QS_TT)

    int score;
    if (legal == 1) {
      score = -negamax(new_depth, -beta, -alpha, ply + 1, !pv_node && !cut_node, false);
    } else {
      // Late move reductions: moves ordered late are rarely best, so search
      // them shallower first and only re-search if they surprise us.
      // At the root only from the ROOT_LMR-th move (off in 8.17: reducing
      // there can miss a quicker mate).
      const bool reducible = depth >= 3 && legal > 2 && !in_check && (ply > 0 || (ROOT_LMR && legal >= ROOT_LMR));
      int reduction = 0;
      if (reducible && quiet && (CHECK_LMR || !pos.in_check())) {  // pos: after the move
        reduction = LMR[std::min(depth, 63)][std::min(legal, 63)];
        if (pos.in_check()) reduction--;  // a checking move: a ply less
        if (pv_node) reduction--;  // less on the main line
        if (cut_node) reduction += CUT_NODE_LMR;  // a refutation is expected: the late moves matter less
        if (tt_move.is_capture() || tt_move.is_promotion()) reduction += TT_NOISY_LMR;  // the best move here is likely tactical
        if (move == killer1 || move == killer2) reduction--;  // less for moves that refuted others
        else if (COUNTER_LMR && move == counter_move) reduction -= COUNTER_LMR;
        if (move.from() == threat_sq) reduction -= THREAT_LMR;  // the piece the opponent threatens
        if (PASSED_LMR && type_of(piece) == PAWN) {
          const Color us = color_of(piece);
          const int rel_rank = us == WHITE ? rank_of(move.to()) : 7 - rank_of(move.to());
          if (rel_rank >= 4 && is_passed_pawn(pos, move.to(), us)) reduction -= PASSED_LMR;  // a passed pawn on the march
        }
        if (!improving && !pv_node && legal >= IMPROVING_LMR_MOVE) reduction += IMPROVING_LMR;  // getting worse: late quiets matter less
        if (TT_ALL_LMR && !pv_node && tt_bound == BOUND_UPPER && tt_score <= alpha_at_start && tt_depth >= depth - TT_ALL_LMR_DEPTH)
          reduction += TT_ALL_LMR;  // everything failed low here before
        if (see_loses) reduction += SEE_LMR;  // the moved piece can be won
        if (ALPHA_RAISE_LMR && alpha_raises) reduction += ALPHA_RAISE_LMR;  // a good move is already in hand
        const int index = piece * 64 + move.to();
        const int history = history_[bucket][bfly][move.to()] + (cont1 ? cont1[index] : 0) + (cont2 ? cont2[index] : 0) +
                            (cont4 ? cont4[index] : 0) + (PAWN_HIST_LMR && pawn_row ? pawn_row[index] : 0);
        if (LMR_FRAC) {
          // reduction so far: the table's whole plies plus adjustments; swap
          // in the table's hundredths and a continuous history term.
          const int r100 = LMR100[std::min(depth, 63)][std::min(legal, 63)] +
                           100 * (reduction - LMR[std::min(depth, 63)][std::min(legal, 63)]) -
                           std::clamp(history * 100 / LMR_HISTORY, -200, 200);
          reduction = (r100 + 10000) / 100 - 100;  // rounded down
        } else {
          reduction -= std::clamp(history / LMR_HISTORY, -2, 2);  // less for moves that did well elsewhere
        }
        reduction = std::clamp(reduction, 0, depth - 2);
      } else if (reducible && capt_entry && !pos.in_check()) {
        // Captures ordered late (losing ones, or ones that did badly before)
        // get a milder reduction, steered by capture history.
        // Rounded down after the offset (adding 10000 keeps the division a floor).
        reduction = (LMR100[std::min(depth, 63)][std::min(legal, 63)] - CAPT_LMR_BASE + 10000) / 100 - 100;
        if (pv_node) reduction--;
        if (cut_node) reduction += CUT_NODE_LMR;
        reduction -= std::clamp(*capt_entry / CAPT_LMR_HISTORY, -2, 2);
        if (move.from() == threat_sq) reduction -= THREAT_LMR;
        reduction = std::clamp(reduction, 0, depth - 2);
      }
      if (lmr_surprised && reduction > 0) reduction--;  // the ordering here already missed one
      // Principal variation search: prove the move is no better with a null
      // window, and only search it fully if it is.
      score = -negamax(new_depth - reduction, -alpha - 1, -alpha, ply + 1, true, false);
      int full_depth = new_depth;
      if (reduction > 0 && score > alpha) {
        if (!is_mate_score(best_score) && !is_mate_score(score)) {
          if (RESEARCH_DEEPER_CP && score > best_score + RESEARCH_DEEPER_CP + 2 * new_depth && ply < 2 * root_depth_)
            full_depth++;
          else if (RESEARCH_SHALLOWER_CP && score < best_score + RESEARCH_SHALLOWER_CP)
            full_depth--;
        }
        if (full_depth > new_depth - reduction) {
          score = -negamax(full_depth, -alpha - 1, -alpha, ply + 1, !cut_node, false);
          if (score > alpha && depth <= LMR_SURPRISE_DEPTH) lmr_surprised = true;
          if (POST_LMR_PCT && quiet && !stopped_) {
            const int amount = std::min(HIST_BONUS_MUL * full_depth - HIST_BONUS_SUB, int(HIST_BONUS_MAX)) * POST_LMR_PCT / 100 *
                               (score > alpha ? 1 : -1);
            const int index = piece * 64 + move.to();
            for (std::int16_t* row : {cont1, cont2, cont4})
              if (row) row[index] = std::int16_t(row[index] + amount - row[index] * std::abs(amount) / CONT_HIST_GRAVITY);
          }
        }
      }
      if (score > alpha && score < beta) score = -negamax(new_depth, -beta, -alpha, ply + 1, false, false);
    }
    pos.unmake_move();
    if (ply == 0) root_move_nodes_[move.from() * 64 + move.to()] += nodes_local_ - nodes_before;
    if (stopped_) return 0;
    if (ply == 0 && move == root_prev_best_) {
      root_prev_searched_ = true;
      // It fell below the window: allow more time to find something better.
      if (score <= alpha_at_start && hard_ms_ >= 0) hard_ms_ = std::max(hard_ms_, hard_fail_low_ms_);
    }

    if (score > best_score) {
      best_score = score;
      best_move = move;
      best_quiet_slot = quiet ? quiets_count : -1;
      if (score > alpha) {
        alpha = score;
        if (score < beta) alpha_raises++;
        update_pv(ply, move);
        if (ALPHA_RAISE_CUT && ply > 0 && score < beta && depth >= ALPHA_RAISE_MIN && depth <= ALPHA_RAISE_MAX &&
            !is_mate_score(score))
          raise_cut = ALPHA_RAISE_CUT;
        if (ply == 0) {
          root_pv_score_ = score;
          root_pv_lower_ = score >= beta;
        }
        if (score >= beta) {
          // History gravity: each update moves an entry toward +/-the
          // limit by a share of the bonus that shrinks as it nears it, so
          // entries saturate smoothly and recent results still count.
          const int bonus_depth = depth + (HIST_BIG_CUT && score > beta + HIST_BIG_CUT_CP ? 1 : 0);
          const int bonus = std::min(HIST_BONUS_MUL * bonus_depth - HIST_BONUS_SUB, HIST_BONUS_MAX);
          const auto gravity = [](int value, int amount, int limit) {
            return value + amount - value * std::abs(amount) / limit;
          };
          // Capture history: for the capture that cut off, and against the
          // captures tried before the move that did.
          if (capt_entry) *capt_entry = std::int16_t(gravity(*capt_entry, bonus, CAPT_HIST_GRAVITY));
          for (int c = 0; c < captures_count; c++)
            *captures_searched[c] = std::int16_t(gravity(*captures_searched[c], -bonus, CAPT_HIST_GRAVITY));
          if (quiet) {
            // Quiet bonus and malus: the linear bonus, or (HIST_CURVE) their own curves.
            const int qbonus = HIST_CURVE ? std::clamp(HIST_BONUS_QUAD * bonus_depth * bonus_depth +
                                                           HIST_BONUS_LIN * bonus_depth - HIST_BONUS_OFF,
                                                       0, int(HIST_BONUS_MAX))
                                          : bonus;
            const int qmalus = HIST_CURVE ? std::clamp(HIST_MALUS_QUAD * bonus_depth * bonus_depth +
                                                           HIST_MALUS_LIN * bonus_depth - HIST_MALUS_OFF,
                                                       0, int(HIST_MALUS_MAX))
                                          : bonus;
            if (move != killer1) {
              killers_[ply][1] = killer1;
              killers_[ply][0] = move;
            }
            if (counter_index >= 0) counter_moves_[counter_index] = move;
            const auto cont_add = [&](std::int16_t* row, int index, int amount) {
              if (row) row[index] = std::int16_t(gravity(row[index], amount, CONT_HIST_GRAVITY));
            };
            std::int16_t& h = history_[bucket][bfly][move.to()];
            h = std::int16_t(gravity(h, qbonus, HIST_GRAVITY));
            cont_add(cont1, piece * 64 + move.to(), qbonus);
            cont_add(cont2, piece * 64 + move.to(), qbonus);
            cont_add(cont4, piece * 64 + move.to(), qbonus);
            if (pawn_row) pawn_row[piece * 64 + move.to()] = std::int16_t(gravity(pawn_row[piece * 64 + move.to()], qbonus, PAWN_HIST_GRAVITY));
            cont_add(low_ply_row, piece * 64 + move.to(), qbonus);
            // The quiet moves tried before it failed here: count against them.
            for (int q = 0; q < quiets_count; q++) {
              const int packed = quiets_searched[q];
              const int qb = packed >> 13;
              const int qbf = packed & 8191;
              std::int16_t& hq = history_[qb][qbf >> 6][qbf & 63];
              hq = std::int16_t(gravity(hq, -qmalus, HIST_GRAVITY));
              const int qidx = quiets_index[q];
              cont_add(cont1, qidx, -qmalus);
              cont_add(cont2, qidx, -qmalus);
              cont_add(cont4, qidx, -qmalus);
              if (pawn_row) pawn_row[qidx] = std::int16_t(gravity(pawn_row[qidx], -qmalus, PAWN_HIST_GRAVITY));
              cont_add(low_ply_row, qidx, -qmalus);
            }
          }
          break;
        }
      }
    }
    if (futile && best_score > -(TB_WIN - MAX_PLY) && !null_threat) picker.skip_quiets();
    if (quiet) {
      quiets_index[quiets_count] = std::uint16_t(piece * 64 + move.to());
      quiets_searched[quiets_count++] = std::uint16_t((bucket << 13) | (bfly * 64 + move.to()));
    }
    else if (capt_entry) captures_searched[captures_count++] = capt_entry;
  }

  // Checkmate or stalemate; with a move left out, the only move was that one.
  if (legal == 0) return excluding ? alpha : in_check ? -MATE + ply : 0;

  const Bound bound = best_score >= beta ? BOUND_LOWER : best_score > alpha_at_start ? BOUND_EXACT : BOUND_UPPER;
  if (EXACT_HIST_PCT && bound == BOUND_EXACT && !excluding && best_quiet_slot >= 0 && best_quiet_slot < quiets_count) {
    const int amount = std::min(HIST_BONUS_MUL * depth - HIST_BONUS_SUB, int(HIST_BONUS_MAX)) * EXACT_HIST_PCT / 100;
    if (amount > 0) {
      const auto add = [](std::int16_t& v, int a, int limit) { v = std::int16_t(v + a - v * std::abs(a) / limit); };
      for (int q = 0; q < quiets_count; q++) {
        const int a = q == best_quiet_slot ? amount : -amount;
        const int packed = quiets_searched[q];
        const int qbf = packed & 8191;
        add(history_[packed >> 13][qbf >> 6][qbf & 63], a, HIST_GRAVITY);
        const int qidx = quiets_index[q];
        for (std::int16_t* row : {cont1, cont2, cont4, low_ply_row})
          if (row) add(row[qidx], a, CONT_HIST_GRAVITY);
        if (pawn_row) add(pawn_row[qidx], a, PAWN_HIST_GRAVITY);
      }
    }
  }
  if (PRIOR_BONUS_PCT && bound == BOUND_UPPER && !excluding && ply >= 1 && ply_move_[ply - 1] >= 0) {
    const Move prev = pos.last_move();
    if (prev && !prev.is_capture() && !prev.is_promotion()) {
      const int surprise = move_number_[ply - 1] <= 1 ? 0 : move_number_[ply - 1] > PRIOR_LATE_MOVE ? 2 : 1;
      const int amount = std::min(HIST_BONUS_MUL * depth - HIST_BONUS_SUB, int(HIST_BONUS_MAX)) * PRIOR_BONUS_PCT * surprise / 100;
      if (amount > 0) {
        const int index = ply_move_[ply - 1];
        std::int16_t& h = history_[ply_bucket_[ply - 1]][ply_bfly_[ply - 1] / 64][ply_bfly_[ply - 1] % 64];
        h = std::int16_t(h + amount - h * amount / HIST_GRAVITY);
        for (int back = 1; back <= 2; back++)
          if (std::int16_t* row = cont_row(ply - 1, back))
            row[index] = std::int16_t(row[index] + amount - row[index] * amount / CONT_HIST_GRAVITY);
      }
    }
  }
  // Correction history learns from quiet results that say something about
  // the evaluation: not a lower bound below it or an upper bound above it.
  if (!in_check && !excluding && !best_move.is_capture() && !best_move.is_promotion() && !is_mate_score(best_score) &&
      !(bound == BOUND_LOWER && best_score <= static_eval) && !(bound == BOUND_UPPER && best_score >= static_eval)) {
    const CorrEntries corr = corr_entries(pos, ply);
    const int weight = std::min(depth + 1, CORR_MAX_WEIGHT);
    int error = (best_score - raw_eval) * CORR_GRAIN - corr.total();
    if (CORR_ERROR_CAP_CP) error = std::clamp(error, -int(CORR_ERROR_CAP_CP) * CORR_GRAIN, int(CORR_ERROR_CAP_CP) * CORR_GRAIN);
    for (int i = 0; i < CORR_TABLES; i++) {
      if (!corr.entry[i]) continue;
      std::int16_t& c = *corr.entry[i];
      const std::int64_t rate = i == 0 ? 100 : i < 3 ? CORR_NON_PAWN_RATE : i == 3 ? CORR_CONT_RATE : i < 6 ? CORR_MINMAJ_RATE : i == 6 ? CORR_THREAT_RATE : CORR_KING_RATE;  // percent
      const std::int64_t scale = std::int64_t(CORR_WEIGHT_SCALE) * 100;
      const int limit = (i < 3 ? CORR_LIMIT_CP : i == 3 ? CORR_CONT_LIMIT_CP : i < 6 ? CORR_MINMAJ_LIMIT_CP : i == 6 ? CORR_THREAT_LIMIT_CP : CORR_KING_LIMIT_CP) * CORR_GRAIN;
      c = std::int16_t(std::clamp<std::int64_t>((c * scale + std::int64_t(error) * weight * rate) / scale, -limit, limit));
    }
  }
  const bool tt_can_replace =
      tte.bound() == BOUND_NONE || tte.gen() != tt_.gen() || bound == BOUND_EXACT ||
      (tte.key == check ? depth + TT_FRESH_MARGIN + (pv_node ? TT_PV_FRESH : 0) >= tte.depth
                        : depth + int(TT_COLLISION_MARGIN) >= tte.depth);
  if (!excluding && tt_can_replace) {
    // After a fail low every move scored below alpha and the "best" of them
    // is noise: keep the move already stored for this position, or store
    // none (so a revisit gets IIR, as a node with no known best move should).
    if (bound != BOUND_UPPER) tte.move = best_move.raw();
    else if (tte.key != check) tte.move = 0;
    tte.key = check;
    tte.score = std::int16_t(to_tt(best_score, ply));
    tte.depth = std::int8_t(depth);
    tte.set_bound(bound, tt_.gen());
    tte.eval = std::int16_t(in_check ? EVAL_NONE : raw_eval);
  }
  return best_score;
}

// Searches only captures (or every move when in check) until the position
// is quiet, then trusts the static evaluation. "Stand pat": the side to move
// can usually decline to capture, so the evaluation is a lower bound.
int SearchWorker::quiesce(int alpha, int beta, int ply, int qply) {
  Position& pos = *pos_;
  pv_length_[ply] = ply;
  if ((count_node() & 2047) == 0) check_limits();
  if (stopped_) return 0;
  if (ply > 0 && (pos.is_repetition() || pos.insufficient_material() || is_fifty_move_draw(pos))) return 0;
  if (ply >= MAX_PLY - 1) return evaluate(pos);

  const bool in_check = pos.in_check();
  // The table: any entry for this position is at least as deep as a
  // quiescence search, so its score cuts off where its bound allows.
  TTEntry* tte = nullptr;
  std::uint32_t check = 0;
  const int alpha_at_start = alpha;
  Move tt_move;
  int tt_eval = EVAL_NONE;
  if (QS_TT) {
    tte = &tt_.entry(pos.key());
    check = TranspositionTable::check(pos.key());
    if (tte->bound() != BOUND_NONE && tte->key == check) {
      tt_eval = tte->eval;
      if (QS_TT_MOVE) tt_move = Move::from_raw(tte->move);
      if (beta - alpha == 1) {
        const int score = from_tt(tte->score, ply);
        const Bound b = tte->bound();
        if (b == BOUND_EXACT || (b == BOUND_LOWER && score >= beta) || (b == BOUND_UPPER && score <= alpha))
          return score;
      }
    }
  }
  int best_score;
  int raw_eval = EVAL_NONE;
  if (in_check) {
    best_score = -MATE + ply;
  } else {
    raw_eval = tt_eval != EVAL_NONE ? tt_eval : evaluate_lazy(pos, alpha, beta);
    set_threat_key(pos, ply);
    best_score = raw_eval + corr_total(pos, ply) / CORR_GRAIN + optimism(pos);
    if (best_score >= beta) return QS_STANDPAT_SOFT && !is_mate_score(beta) && !is_mate_score(best_score) ? (best_score + beta) / 2 : best_score;
    if (best_score > alpha) alpha = best_score;
  }

  MoveList moves;
  generate_pseudo_legal(pos, moves, !in_check);
  int scores[MoveList::MAX_MOVES];
  // Captures: SEE only for those reached (below); evasions: the full ordering.
  if (in_check)
    score_moves(pos, moves, scores, Move(), killers_[ply][0], killers_[ply][1], history_,
                QS_EVASION_CONT ? cont_row(ply, 1) : nullptr, QS_EVASION_CONT ? cont_row(ply, 2) : nullptr, nullptr,
                nullptr, enemy_attacks(pos));
  const Bitboard q_threats = !in_check && capt_def_hist_on() ? enemy_attacks(pos) : 0;
  if (!in_check) score_tactical(pos, moves, scores, &capt_history_, q_threats);
  if (tt_move)
    for (int i = 0; i < moves.count; i++)
      if (moves.moves[i] == tt_move) scores[i] = TT_MOVE_SCORE;
  Move best_move;

  const Square recapture_sq = QS_RECAP_PLY && qply >= QS_RECAP_PLY && pos.last_move() ? pos.last_move().to() : NO_SQUARE;
  int legal = 0;
  for (int i = 0; i < moves.count; i++) {
    const Move move = pick_next(moves, scores, i);
    if (!in_check && !move.is_promotion()) {
      // Deep in quiescence: only recaptures on the last move's square.
      if (recapture_sq != NO_SQUARE && move.to() != recapture_sq) continue;
      // Enough captures tried here already: the later ones rarely matter.
      if (QS_LATE_LIMIT && legal >= int(QS_LATE_LIMIT)) continue;
      // Delta pruning: even winning this piece outright wouldn't reach alpha.
      const PieceType victim = captured_type(pos, move);
      if (best_score + ORDER_VALUE[victim] + 200 < alpha) continue;
      // Bad captures (SEE < 0) and even trades when well short of alpha (SEE < 1) in one SEE pass.
      const int see_min = QS_FUT_MARGIN && best_score + int(QS_FUT_MARGIN) <= alpha ? 1 : 0;
      if (!pos.see_ge(move, see_min)) continue;
      // Captures that keep failing here: once one capture has been tried,
      // skip those the capture history rates very poorly.
      if (QS_CHIST_PRUNE && legal > 0 &&
          capt_history_[capt_bucket(q_threats, move)][pos.piece_on(move.from())][move.to()][victim] < -int(QS_CHIST_PRUNE))
        continue;
    }
    if (QS_EVASION_PRUNE && in_check && legal > 0 && !is_mate_score(best_score) && !move.is_capture() &&
        !move.is_promotion() && !pos.see_ge(move, 0))
      continue;  // a safe escape already exists: don't chase losing ones
    if (!pos.legal(move)) continue;
    ply_move_[ply] = pos.piece_on(move.from()) * 64 + move.to();  // for the child's correction history
    ply_capt_[ply] = CONT_CAPT_SPLIT && move.is_capture();
    pos.make_move(move);
    if (QS_TT) tt_.prefetch(pos.key());
    legal++;
    const int score = -quiesce(-beta, -alpha, ply + 1, qply + 1);
    pos.unmake_move();
    if (stopped_) return 0;
    if (score > best_score) {
      best_score = score;
      if (score > alpha) {
        alpha = score;
        best_move = move;
        update_pv(ply, move);
        if (score >= beta) {
          if (QS_CAPT_BONUS && !in_check && move.is_capture()) {
            std::int16_t& e = capt_history_[capt_bucket(q_threats, move)][pos.piece_on(move.from())][move.to()][captured_type(pos, move)];
            e = std::int16_t(e + QS_CAPT_BONUS - e * int(QS_CAPT_BONUS) / int(CAPT_HIST_GRAVITY));
          }
          break;
        }
      }
    }
  }
  if (in_check && legal == 0) return -MATE + ply;
  if (QS_FH_SOFT && best_score >= beta && !is_mate_score(best_score) && !is_mate_score(beta))
    best_score = (best_score + beta) / 2;
  // Stored only over an empty slot or another quiescence result: a main
  // search entry is worth more than this one.
  if (tte && (tte->bound() == BOUND_NONE || tte->depth <= 0)) {
    if (QS_TT_MOVE && best_move) tte->move = best_move.raw();
    else if (tte->key != check) tte->move = 0;
    tte->key = check;
    tte->score = std::int16_t(to_tt(best_score, ply));
    tte->depth = 0;
    tte->set_bound(best_score >= beta ? BOUND_LOWER : best_score > alpha_at_start ? BOUND_EXACT : BOUND_UPPER, tt_.gen());
    tte->eval = std::int16_t(raw_eval);
  }
  return best_score;
}

void SearchWorker::update_pv(int ply, Move m) {
  pv_table_[ply][ply] = m;
  const int child_length = pv_length_[ply + 1];
  for (int i = ply + 1; i < child_length; i++) pv_table_[ply][i] = pv_table_[ply + 1][i];
  pv_length_[ply] = std::max(child_length, ply + 1);
}

// ------------------------------------------------------- threaded wrapper

Searcher::~Searcher() {
  stop();
  wait();
}

void Searcher::new_game() {
  has_prediction_ = false;
  tt_.clear();
  worker_.new_game();
  for (auto& h : helpers_) h->new_game();
}

void Searcher::set_threads(int n) {
  const std::size_t want = std::size_t(std::max(n, 1) - 1);
  while (helpers_.size() > want) helpers_.pop_back();
  while (helpers_.size() < want) {
    helpers_.push_back(std::make_unique<SearchWorker>(tt_));
    helpers_.back()->new_game();
  }
  helper_pos_.resize(want);
  worker_.total_nodes = nullptr;
  if (want > 0)
    worker_.total_nodes = [this] {
      std::uint64_t total = worker_.nodes();
      for (const auto& h : helpers_) total += h->nodes();
      return total;
    };
}

void Searcher::start(const Position& pos, const SearchLimits& limits, int move_overhead_ms) {
  stop();
  wait();
  tt_.new_search();  // ages the table's entries by one search
  budget_ = allocate_time(limits, pos.side_to_move(), move_overhead_ms, popcount(pos.pieces()));  // starts the clock
  if (budget_.adaptive && has_prediction_) {
    const int pct = pos.key() == predicted_key_ ? TM_EXPECTED_PCT : TM_SURPRISE_PCT;
    budget_.soft_ms = std::clamp<std::int64_t>(budget_.soft_ms * pct / 100, 1, budget_.hard_ms);
  }
  has_prediction_ = false;
  root_ = pos;
  limits_ = limits;
  stop_ = false;
  thread_ = std::thread(&Searcher::run, this);
}

void Searcher::wait() {
  if (thread_.joinable()) thread_.join();
}

void Searcher::run() {
  // Helpers: no clock and no output; they search until the main thread is
  // done (a depth limit applies to them too).
  helpers_stop_ = false;
  SearchLimits helper_limits;
  helper_limits.depth = limits_.depth;
  for (std::size_t i = 0; i < helpers_.size(); i++) {
    helper_pos_[i] = root_;
    helper_threads_.emplace_back([this, i, helper_limits] {
      helpers_[i]->search(helper_pos_[i], helper_limits, TimeBudget{}, &helpers_stop_);
    });
  }
  SearchResult r = worker_.search(root_, limits_, budget_, &stop_, uci_send);
  helpers_stop_ = true;
  for (std::thread& t : helper_threads_) t.join();
  helper_threads_.clear();
  if (r.pv.size() >= 2) {
    Position after = root_;
    after.make_move(r.pv[0]);
    after.make_move(r.pv[1]);
    predicted_key_ = after.key();
    has_prediction_ = true;
  }
  // In infinite mode "bestmove" must wait for "stop".
  while (limits_.infinite && !stop_) std::this_thread::sleep_for(std::chrono::milliseconds(1));
  std::string line = "bestmove " + r.best.uci();
  if (r.pv.size() >= 2) line += " ponder " + r.pv[1].uci();
  uci_send(line);
}

}  // namespace chess
