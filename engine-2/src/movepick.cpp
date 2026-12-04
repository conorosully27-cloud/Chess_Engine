#include "movepick.h"

#include <algorithm>
#include <utility>

#include "tune.h"

namespace chess {

// Threat-aware quiet ordering (THREAT_ORDER per tier, 0 = off): a knight or
// bishop attacked by an enemy pawn, a rook attacked by a pawn or minor, or a
// queen attacked by any of those or a rook, gains this much (times 1, 2 or 3
// by piece) for moving away to a square no such piece attacks. Escape only:
// no penalty for moving onto an attacked square.
TUNE_PARAM(THREAT_ORDER, 16000, 0, 30000);

namespace {
struct Threats {
  Bitboard by_pawn = 0, by_minor = 0, by_rook = 0;
  bool any = false;  // some piece of ours stands on a square of its tier
};
// Cheap first: pawn attacks by shift, minor attacks only if we have a rook or
// queen, rook attacks only if we have a queen. `any` false (most nodes) means
// no move can earn the bonus, so the moves are not checked at all.
Threats enemy_threats(const Position& pos) {
  const Color us = pos.side_to_move(), them = ~us;
  const Bitboard occ = pos.pieces(), pawns = pos.pieces(them, PAWN);
  const Bitboard rooks = pos.pieces(us, ROOK), queens = pos.pieces(us, QUEEN);
  Threats t;
  t.by_pawn = them == WHITE ? shift<9>(pawns) | shift<7>(pawns) : shift<-7>(pawns) | shift<-9>(pawns);
  t.any = t.by_pawn & (pos.pieces(us, KNIGHT) | pos.pieces(us, BISHOP));
  if (rooks | queens) {
    t.by_minor = t.by_pawn;
    for (Bitboard b = pos.pieces(them, KNIGHT); b;) t.by_minor |= KnightAttacks[pop_lsb(b)];
    for (Bitboard b = pos.pieces(them, BISHOP); b;) t.by_minor |= bishop_attacks(pop_lsb(b), occ);
    t.any |= bool(t.by_minor & rooks);
    if (queens) {
      t.by_rook = t.by_minor;
      for (Bitboard b = pos.pieces(them, ROOK); b;) t.by_rook |= rook_attacks(pop_lsb(b), occ);
      t.any |= bool(t.by_rook & queens);
    }
  }
  return t;
}
}  // namespace

void score_moves(const Position& pos, const MoveList& list, int* scores, Move tt_move, Move killer1, Move killer2,
                 const HistoryTable& history, ContHistoryRow cont1, ContHistoryRow cont2, ContHistoryRow pawn) {
  Threats threats;
  bool have_threats = false;
  for (int i = 0; i < list.count; i++) {
    const Move m = list.moves[i];
    const int promo = m.is_promotion() ? ORDER_VALUE[m.promotion_type()] : 0;
    int score;
    if (m == tt_move) score = TT_MOVE_SCORE;
    else if (m.is_capture())
      score = (pos.see_ge(m, 0) ? CAPTURE_SCORE : BAD_CAPTURE_SCORE) + ORDER_VALUE[captured_type(pos, m)] * 10 -
              ORDER_VALUE[type_of(pos.piece_on(m.from()))] + promo;
    else if (m.is_promotion()) score = PROMOTION_SCORE + promo;
    else if (m == killer1) score = KILLER1_SCORE;
    else if (m == killer2) score = KILLER2_SCORE;
    else {
      const int index = pos.piece_on(m.from()) * 64 + m.to();
      score = history[index / 64][index % 64];
      if (cont1) score += cont1[index];
      if (cont2) score += cont2[index];
      if (pawn) score += pawn[index];
      const PieceType pt = type_of(pos.piece_on(m.from()));
      if (THREAT_ORDER && pt >= KNIGHT && pt <= QUEEN) {
        if (!have_threats) threats = enemy_threats(pos), have_threats = true;
        const Bitboard danger = pt == QUEEN ? threats.by_rook : pt == ROOK ? threats.by_minor : threats.by_pawn;
        const int value = THREAT_ORDER * (pt == QUEEN ? 3 : pt == ROOK ? 2 : 1);
        if (threats.any && (danger & square_bb(m.from())) && !(danger & square_bb(m.to())))
          score += value;  // escape to safety
      }
    }
    scores[i] = score;
  }
}

void score_tactical(const Position& pos, const MoveList& list, int* scores, const CaptureHistory* capt) {
  for (int i = 0; i < list.count; i++) {
    const Move m = list.moves[i];
    int mvv_lva = 0;
    if (m.is_capture()) {
      const Piece piece = pos.piece_on(m.from());
      const PieceType victim = captured_type(pos, m);
      mvv_lva = ORDER_VALUE[victim] * 10 - ORDER_VALUE[type_of(piece)];
      if (capt) mvv_lva += (*capt)[piece][m.to()][victim] / CAPT_HIST_DIV;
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

}  // namespace

// Two passes, the first of which the compiler vectorizes: it is cheaper
// than one branchy pass.
Move pick_next(MoveList& list, int* scores, int i) {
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
      while (killers_first_ && next_killer_ < 2) {
        const Move k = next_killer_++ == 0 ? killer1_ : killer2_;
        if (k && k != tt_move_ && !k.is_capture() && !k.is_promotion() && (next_killer_ == 1 || k != killer1_) &&
            pseudo_legal(pos_, k))
          return k;
      }
      stage_ = GEN_QUIETS;
      [[fallthrough]];
    case GEN_QUIETS:
      generate<QUIETS>(pos_, quiets_);
      if (!skip_quiets_) score_moves(pos_, quiets_, quiet_scores_, Move(), killer1_, killer2_, history_, cont1_, cont2_, pawn_);
      stage_ = QUIET_MOVES;
      [[fallthrough]];
    case QUIET_MOVES:
      // The killers keep their scores, so the other moves come out in the
      // same order as when the killers came from this list.
      while (next_quiet_ < quiets_.count) {
        const Move m = skip_quiets_ ? quiets_.moves[next_quiet_++] : pick_next(quiets_, quiet_scores_, next_quiet_++);
        if (m != tt_move_ && !(killers_first_ && (m == killer1_ || m == killer2_))) return m;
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
