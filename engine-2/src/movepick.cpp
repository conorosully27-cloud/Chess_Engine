#include "movepick.h"

#include <algorithm>
#include <utility>

#include "tune.h"

namespace chess {

// Recapture ordering (swarm-ordering, on 8.16): a capture on the square the
// opponent's last move went to gains RECAPT_ORDER among the captures, so
// taking back the piece that just arrived is tried before other captures of
// a similar victim. On the MVV-LVA scale a pawn victim is 1000, so 500 moves
// it within its victim class. Ordering only. 0 = off (8.16).
TUNE_PARAM(RECAPT_ORDER, 0, 0, 4000);  // 500: part of the H0 bundle vs 8.16

namespace {
// The square the opponent's last move went to, or -1 after a null move or at the start.
int recapture_square(const Position& pos) {
  const Move prev = pos.last_move();
  return RECAPT_ORDER && prev ? int(prev.to()) : -1;
}
}  // namespace

void score_moves(const Position& pos, const MoveList& list, int* scores, Move tt_move, Move killer1, Move killer2,
                 const HistoryTable& history, ContHistoryRow cont1, ContHistoryRow cont2, ContHistoryRow pawn,
                 ContHistoryRow cont4, Bitboard threats, ContHistoryRow low_ply, int low_ply_pct) {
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
      if (cont1) score += cont1[index];
      if (cont2) score += cont2[index];
      if (cont4) score += cont4[index];
      if (pawn) score += pawn[index];
      if (low_ply) score += low_ply[index] * low_ply_pct / 100;
    }
    scores[i] = score;
  }
}

void score_tactical(const Position& pos, const MoveList& list, int* scores, const CaptureHistory* capt) {
  const int recapt_sq = recapture_square(pos);
  for (int i = 0; i < list.count; i++) {
    const Move m = list.moves[i];
    int mvv_lva = 0;
    if (m.is_capture()) {
      const Piece piece = pos.piece_on(m.from());
      const PieceType victim = captured_type(pos, m);
      mvv_lva = ORDER_VALUE[victim] * 10 - ORDER_VALUE[type_of(piece)];
      if (capt) mvv_lva += (*capt)[piece][m.to()][victim] / CAPT_HIST_DIV;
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
      if (cont1) score += cont1[index];
      if (cont2) score += cont2[index];
      if (cont4) score += cont4[index];
      if (pawn) score += pawn[index];
      if (low_ply) score += low_ply[index] * low_ply_pct / 100;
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
  switch (stage_) {
    case HASH_MOVE:
      stage_ = GEN_CAPTURES;
      if (tt_move_ && pseudo_legal(pos_, tt_move_)) return tt_move_;
      [[fallthrough]];
    case GEN_CAPTURES:
      generate<CAPTURES>(pos_, captures_);
      score_tactical(pos_, captures_, capture_scores_, capt_);
      stage_ = GOOD_CAPTURES;
      [[fallthrough]];
    case GOOD_CAPTURES:
      while (next_capture_ < captures_.count) {
        const Move m = pick_next(captures_, capture_scores_, next_capture_);
        if (capture_scores_[next_capture_] < 0) break;  // the rest are losing promotions: after the quiet moves
        next_capture_++;
        if (m == tt_move_) continue;
        if (!m.is_promotion() && !pos_.see_ge(m, 0)) {
          bad_captures_.add(m);  // loses material: after the quiet moves
          continue;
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
              !(counter_emitted_ && m == counter_))
            return m;
        }
      } else {
        // score_quiets already stripped tt_move and any emitted killers / countermove.
        while (next_quiet_ < quiets_.count) {
          if (skip_quiets_) {
            const Move m = quiets_.moves[next_quiet_++];
            if (m.is_promotion() || pos_.gives_check(m)) return m;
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
