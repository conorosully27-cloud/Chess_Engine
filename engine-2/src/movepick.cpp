#include "movepick.h"

#include <algorithm>
#include <utility>

#include "tune.h"

namespace chess {

// Lesser-attacker ordering (swarm-ordering, on 8.10): a quiet knight, bishop,
// rook or queen move gains ESCAPE_ORDER (scaled by the piece: 2/2, 3/2, 4/2
// for minor, rook, queen) when it leaves a square attacked by a cheaper enemy
// piece for one that isn't, and loses the same when it steps onto such a
// square from one that isn't. Pawns attack minors; pawns and minors attack
// rooks; pawns, minors and rooks attack the queen. 0 = off (8.10). Lost: H0 at
// 2,212 games, -1.3 +/- 4.9 vs 8.10 (FAILED_EXPERIMENTS.md).
TUNE_PARAM(ESCAPE_ORDER, 0, 0, 16000);

// Quiet-check ordering (swarm-ordering, on 8.14): a quiet move that gives
// check and does not lose material by SEE gains CHECK_ORDER on its history
// score, so safe checks are searched before quiets of similar history. Only
// the quiet history-scored moves; killers, the hash move and the late
// checks-only stage are unchanged. 0 = off (8.14). 8000 lost: H0 at 40+0.4
// (FAILED_EXPERIMENTS.md).
TUNE_PARAM(CHECK_ORDER, 0, 0, 32000);

// Reply-history weight (swarm-ordering, on 8.15): in quiet move ordering the
// continuation history keyed by the opponent's last move (cont1) counts at
// CONT1_ORDER_PCT percent instead of 100: it is the most specific of the
// histories, a quiet's record as a reply to exactly this move. Ordering only;
// history pruning and reductions keep their own sums. 100 = off (8.15).
// 200 lost (-10.6) and 50 lost (-3.6), both at 8+0.08 (FAILED_EXPERIMENTS.md).
TUNE_PARAM(CONT1_ORDER_PCT, 100, 0, 400);
// Main-history weight (swarm-ordering, on 8.15): in quiet move ordering the
// threat-bucketed butterfly history counts at MAIN_ORDER_PCT percent. It has
// the most updates per entry, so it is the steadiest of the summed tables;
// raising it leans ordering on the long record over the sparse continuation
// tables. Ordering only; pruning and reductions keep their own sums.
// 100 = off. 200 lost (-15.3 at 8+0.08 vs 8.15) and 50 was even (-0.7 at
// 8+0.08 vs 8.16), FAILED_EXPERIMENTS.md.
TUNE_PARAM(MAIN_ORDER_PCT, 100, 0, 400);

// Recapture ordering (swarm-ordering, on 8.16): a capture on the square the
// opponent's last move went to gains RECAPT_ORDER among the captures, so
// taking back the piece that just arrived is tried before other captures of
// a similar victim. On the MVV-LVA scale a pawn victim is 1000, so 500 moves
// it within its victim class. Ordering only. 0 = off (8.17). 8.18: +4.2 at
// 40+0.4 vs 8.17 (3,360 games, LOS 98.4%).
TUNE_PARAM(RECAPT_ORDER, 500, 0, 4000);

// History-relaxed good-capture test (swarm-ordering, on 8.18): in the main
// search's capture stage, a capture stays among the good captures (ahead of
// the quiets) if its SEE is at least -capture_history / GOOD_CAPT_HIST_DIV,
// so a capture that keeps working despite a small material loss is not
// pushed behind every quiet move. Only relaxes (the threshold is never above
// 0); pruning is untouched. 0 = off (8.18). Not tested: too close to the
// failed capture-history SEE threshold on 8.12 (FAILED_EXPERIMENTS.md).
TUNE_PARAM(GOOD_CAPT_HIST_DIV, 0, 0, 1024);

// Capture-history weight in capture ordering (swarm-ordering, on 8.20):
// the capture history added to MVV-LVA is scaled by CAPT_ORDER_PCT percent
// (history / CAPT_HIST_DIV at 100). At 200 a well-proven capture can pass
// one of a larger victim. Ordering only (pruning and reductions read the
// raw history). 100 = off. 200: +3.1 vs 8.20 but 0.0 vs 8.21 at 40+0.4, FAILED_EXPERIMENTS.md.
TUNE_PARAM(CAPT_ORDER_PCT, 100, 0, 800);

// Defended-victim capture history (swarm-ordering, on 9.0 = 8.22): capture
// history learns captures onto a square the opponent attacks apart from
// those onto an unattacked one, so taking a defended piece and taking a
// hanging one are rated separately. 0 = off (9.0: one table). 9.1 (8.23): +6.8
// vs 9.0 at 40+0.4 (1,936 games, H1, LOS 99.4%).
TUNE_PARAM(CAPT_DEF_HIST, 1, 0, 1);

bool capt_def_hist_on() { return CAPT_DEF_HIST != 0; }

int capt_bucket(Bitboard threats, Move m) { return CAPT_DEF_HIST ? int((threats >> m.to()) & 1) : 0; }

namespace {
// The square the opponent's last move went to, or -1 after a null move or at the start.
int recapture_square(const Position& pos) {
  const Move prev = pos.last_move();
  return RECAPT_ORDER && prev ? int(prev.to()) : -1;
}
}  // namespace

namespace {

// Squares the side not to move attacks with pieces cheaper than a minor,
// a rook and a queen.
struct LesserAttacks {
  Bitboard by_pawn = 0, by_minor = 0, by_rook = 0;
  explicit LesserAttacks(const Position& pos) {
    if (!ESCAPE_ORDER) return;
    const Color them = ~pos.side_to_move();
    const Bitboard occ = pos.pieces();
    Bitboard b = pos.pieces(them, PAWN);
    while (b) by_pawn |= PawnAttacks[them][pop_lsb(b)];
    by_minor = by_pawn;
    b = pos.pieces(them, KNIGHT);
    while (b) by_minor |= KnightAttacks[pop_lsb(b)];
    b = pos.pieces(them, BISHOP);
    while (b) by_minor |= bishop_attacks(pop_lsb(b), occ);
    by_rook = by_minor;
    b = pos.pieces(them, ROOK);
    while (b) by_rook |= rook_attacks(pop_lsb(b), occ);
  }
  int adjust(PieceType pt, Move m) const {
    Bitboard danger;
    int weight;
    switch (pt) {
      case KNIGHT:
      case BISHOP: danger = by_pawn; weight = 2; break;
      case ROOK: danger = by_minor; weight = 3; break;
      case QUEEN: danger = by_rook; weight = 4; break;
      default: return 0;
    }
    const bool from = (danger >> m.from()) & 1, to = (danger >> m.to()) & 1;
    if (from == to) return 0;
    return (from ? ESCAPE_ORDER : -ESCAPE_ORDER) * weight / 2;
  }
};

}  // namespace

void score_moves(const Position& pos, const MoveList& list, int* scores, Move tt_move, Move killer1, Move killer2,
                 const HistoryTable& history, ContHistoryRow cont1, ContHistoryRow cont2, ContHistoryRow pawn,
                 ContHistoryRow cont4, Bitboard threats, ContHistoryRow low_ply, int low_ply_pct) {
  const LesserAttacks lesser(pos);
  const int recapt_sq = recapture_square(pos);
  for (int i = 0; i < list.count; i++) {
    const Move m = list.moves[i];
    const int promo = m.is_promotion() ? ORDER_VALUE[m.promotion_type()] : 0;
    int score;
    if (m == tt_move) score = TT_MOVE_SCORE;
    else if (m.is_capture())
      score = (pos.see_ge(m, 0) ? CAPTURE_SCORE : BAD_CAPTURE_SCORE) + ORDER_VALUE[captured_type(pos, m)] * 10 -
              ORDER_VALUE[type_of(pos.piece_on(m.from()))] + promo + (int(m.to()) == recapt_sq ? int(RECAPT_ORDER) : 0);
    else if (m.is_promotion()) score = PROMOTION_SCORE + promo;
    else if (m == killer1) score = KILLER1_SCORE;
    else if (m == killer2) score = KILLER2_SCORE;
    else {
      const int index = pos.piece_on(m.from()) * 64 + m.to();
      score = history[hist_bucket(threats, m)][bfly_row(pos.side_to_move(), m)][m.to()];
      if (MAIN_ORDER_PCT != 100) score = score * MAIN_ORDER_PCT / 100;
      if (cont1) score += CONT1_ORDER_PCT == 100 ? cont1[index] : cont1[index] * CONT1_ORDER_PCT / 100;
      if (cont2) score += cont2[index];
      if (cont4) score += cont4[index];
      if (pawn) score += pawn[index];
      if (low_ply) score += low_ply[index] * low_ply_pct / 100;
      if (ESCAPE_ORDER) score += lesser.adjust(type_of(pos.piece_on(m.from())), m);
      if (CHECK_ORDER && pos.gives_check(m) && pos.see_ge(m, 0)) score += CHECK_ORDER;
    }
    scores[i] = score;
  }
}

void score_tactical(const Position& pos, const MoveList& list, int* scores, const CaptureHistory* capt, Bitboard threats) {
  const int recapt_sq = recapture_square(pos);
  for (int i = 0; i < list.count; i++) {
    const Move m = list.moves[i];
    int mvv_lva = 0;
    if (m.is_capture()) {
      const Piece piece = pos.piece_on(m.from());
      const PieceType victim = captured_type(pos, m);
      mvv_lva = ORDER_VALUE[victim] * 10 - ORDER_VALUE[type_of(piece)];
      if (capt)
      {
        const int h = (*capt)[capt_bucket(threats, m)][piece][m.to()][victim];
        mvv_lva += CAPT_ORDER_PCT == 100 ? h / CAPT_HIST_DIV : h * int(CAPT_ORDER_PCT) / (100 * CAPT_HIST_DIV);
      }
      if (int(m.to()) == recapt_sq) mvv_lva += RECAPT_ORDER;
    }
    if (!m.is_promotion()) scores[i] = CAPTURE_SCORE + mvv_lva;
    else if (m.is_capture())  // as score_moves
      scores[i] = (pos.see_ge(m, 0) ? CAPTURE_SCORE : BAD_CAPTURE_SCORE) + mvv_lva + ORDER_VALUE[m.promotion_type()];
    else scores[i] = PROMOTION_SCORE + ORDER_VALUE[m.promotion_type()];
  }
}

namespace {

// Whether a pawn of the side to move can promote by a push.
bool push_promotion(const Position& pos) {
  const Color us = pos.side_to_move();
  const Bitboard pawns = pos.pieces(us, PAWN), empty = ~pos.pieces();
  return us == WHITE ? (shift<8>(pawns & (RANK_8 >> 8)) & empty) : (shift<-8>(pawns & (RANK_1 << 8)) & empty);
}

// Fast quiet-only move scoring for MovePicker::GEN_QUIETS. Compacts out
// already-emitted moves (tt_move and any emitted killers) in place so
// pick_next scans fewer entries, and skips capture/promotion branches in the
// common case (no push promotions).
void score_quiets(const Position& pos, MoveList& list, int* scores, Move tt_move, bool k1_done, bool k2_done,
                  Move killer1, Move killer2, bool cm_done, Move counter, int counter_bonus, const HistoryTable& history, ContHistoryRow cont1, ContHistoryRow cont2,
                  ContHistoryRow pawn, ContHistoryRow cont4, Bitboard threats, ContHistoryRow low_ply, int low_ply_pct,
                  bool has_push_promos) {
  const LesserAttacks lesser(pos);
  int out = 0;
  for (int i = 0; i < list.count; i++) {
    const Move m = list.moves[i];
    if (m == tt_move || (k1_done && m == killer1) || (k2_done && m == killer2) || (cm_done && m == counter)) continue;
    int score;
    if (has_push_promos && m.is_promotion()) {
      score = PROMOTION_SCORE + ORDER_VALUE[m.promotion_type()];
    } else if (!k1_done && m == killer1) {
      score = KILLER1_SCORE;
    } else if (!k2_done && m == killer2) {
      score = KILLER2_SCORE;
    } else if (!cm_done && counter && m == counter && !counter_bonus) {
      score = KILLER2_SCORE - 1;
    } else {
      const Piece pc = pos.piece_on(m.from());
      const Square to = m.to();
      const int index = pc * 64 + to;
      score = history[hist_bucket(threats, m)][bfly_row(pos.side_to_move(), m)][to];
      if (MAIN_ORDER_PCT != 100) score = score * MAIN_ORDER_PCT / 100;
      if (cont1) score += CONT1_ORDER_PCT == 100 ? cont1[index] : cont1[index] * CONT1_ORDER_PCT / 100;
      if (cont2) score += cont2[index];
      if (cont4) score += cont4[index];
      if (pawn) score += pawn[index];
      if (low_ply) score += low_ply[index] * low_ply_pct / 100;
      if (ESCAPE_ORDER) score += lesser.adjust(type_of(pc), m);
      if (CHECK_ORDER && pos.gives_check(m) && pos.see_ge(m, 0)) score += CHECK_ORDER;
      if (counter_bonus && m == counter) score += counter_bonus;
    }
    list.moves[out] = m;
    scores[out] = score;
    out++;
  }
  list.count = out;
}

}  // namespace

// Two passes, the first of which the compiler vectorizes: it is cheaper
// than one branchy pass.
Move pick_next(MoveList& list, int* scores, int i) {
  if (i + 1 >= list.count) return list.moves[i];
  int top = scores[i];
  for (int j = i + 1; j < list.count; j++) top = std::max(top, scores[j]);
  int best = i;
  while (scores[best] != top) best++;
  if (best != i) {
    std::swap(list.moves[i], list.moves[best]);
    std::swap(scores[i], scores[best]);
  }
  return list.moves[i];
}

Move MovePicker::next() {
  last_good_capture_ = false;
  last_is_check_ = false;
  switch (stage_) {
    case HASH_MOVE:
      stage_ = GEN_CAPTURES;
      if (tt_move_ && pseudo_legal(pos_, tt_move_)) return tt_move_;
      [[fallthrough]];
    case GEN_CAPTURES:
      generate<CAPTURES>(pos_, captures_);
      if (captures_.count > 1 || (captures_.count == 1 && captures_.moves[0].is_promotion()))
        score_tactical(pos_, captures_, capture_scores_, capt_, CAPT_DEF_HIST ? threats() : 0);
      else if (captures_.count == 1)
        capture_scores_[0] = CAPTURE_SCORE;
      stage_ = GOOD_CAPTURES;
      [[fallthrough]];
    case GOOD_CAPTURES:
      while (next_capture_ < captures_.count) {
        const Move m = pick_next(captures_, capture_scores_, next_capture_);
        if (capture_scores_[next_capture_] < 0) break;  // the rest are losing promotions: after the quiet moves
        next_capture_++;
        if (m == tt_move_) continue;
        int see_min = 0;
        if (GOOD_CAPT_HIST_DIV && capt_ && !m.is_promotion())
          see_min = std::min(0, -int((*capt_)[capt_bucket(CAPT_DEF_HIST ? threats() : 0, m)][pos_.piece_on(m.from())][m.to()]
                                                [captured_type(pos_, m)]) /
                                    std::max(1, int(GOOD_CAPT_HIST_DIV)));
        if (!m.is_promotion()) {
          if (!pos_.see_ge(m, see_min)) {
            bad_captures_.add(m);  // loses material: after the quiet moves
            continue;
          }
          if (see_min >= 0) last_good_capture_ = true;
        }
        return m;
      }
      stage_ = KILLERS;
      killers_first_ = !push_promotion(pos_);
      [[fallthrough]];
    case KILLERS:
      if (!skip_quiets_ && killers_first_) {
        while (next_killer_ < 3) {
          const int slot = next_killer_++;
          const Move k = slot == 0 ? killer1_ : slot == 1 ? killer2_ : counter_bonus_ ? Move() : counter_;
          if (k && k != tt_move_ && !k.is_capture() && !k.is_promotion() && (slot == 0 || k != killer1_) &&
              pseudo_legal(pos_, k)) {
            if (slot == 0) killer1_emitted_ = true;
            else if (slot == 1) killer2_emitted_ = true;
            else counter_emitted_ = true;
            return k;
          }
        }
      }
      stage_ = GEN_QUIETS;
      [[fallthrough]];
    case GEN_QUIETS:
      if (skip_quiets_) {
        // Futility/LMP already active: generate only quiet checks (and push promotions if any),
        // skipping full quiet generation, enemy_attacks, and history scoring.
        generate_quiet_checks(pos_, quiets_, !killers_first_);
        checks_only_ = true;
      } else {
        generate<QUIETS>(pos_, quiets_);
        score_quiets(pos_, quiets_, quiet_scores_, tt_move_, killer1_emitted_, killer2_emitted_, killer1_, killer2_,
                     counter_emitted_, counter_, counter_bonus_, history_, cont1_, cont2_, pawn_, cont4_, threats(), low_ply_, low_ply_pct_, !killers_first_);
      }
      stage_ = QUIET_MOVES;
      [[fallthrough]];
    case QUIET_MOVES:
      if (checks_only_) {
        while (next_quiet_ < quiets_.count) {
          const Move m = quiets_.moves[next_quiet_++];
          if (m != tt_move_ && !(killer1_emitted_ && m == killer1_) && !(killer2_emitted_ && m == killer2_) &&
              !(counter_emitted_ && m == counter_)) {
            last_is_check_ = !m.is_promotion();
            return m;
          }
        }
      } else {
        // score_quiets already stripped tt_move and any emitted killers / countermove.
        while (next_quiet_ < quiets_.count) {
          if (skip_quiets_) {
            const Move m = quiets_.moves[next_quiet_++];
            if (m.is_promotion()) return m;
            if (pos_.gives_check(m)) {
              last_is_check_ = true;
              return m;
            }
            continue;
          }
          return pick_next(quiets_, quiet_scores_, next_quiet_++);
        }
      }
      stage_ = BAD_CAPTURES;
      [[fallthrough]];
    case BAD_CAPTURES:
      if (next_bad_ < bad_captures_.count) return bad_captures_.moves[next_bad_++];
      while (next_capture_ < captures_.count) {
        const Move m = pick_next(captures_, capture_scores_, next_capture_++);
        if (m != tt_move_) return m;
      }
      stage_ = DONE;
      [[fallthrough]];
    case DONE:
      break;
  }
  return Move();
}

}  // namespace chess
