// Move ordering: scores for the moves of a node, and MovePicker, which hands
// the main search its moves best first, generating and scoring them a stage
// at a time so that a cutoff by an early move saves the work on the rest.
#pragma once

#include <cstdint>

#include "movegen.h"

namespace chess {

// Piece values for move ordering and quiescence pruning only.
constexpr int ORDER_VALUE[6] = {100, 320, 330, 500, 900, 2000};

constexpr int TT_MOVE_SCORE = 3000000;
constexpr int CAPTURE_SCORE = 2000000;
constexpr int PROMOTION_SCORE = 1900000;
constexpr int KILLER1_SCORE = 1800000;
constexpr int KILLER2_SCORE = 1700000;
constexpr int HISTORY_LIMIT = 500000;
// Captures that lose material by SEE: after every quiet move (history stays
// within +/-HISTORY_LIMIT).
constexpr int BAD_CAPTURE_SCORE = -2000000;

// Main history, by threat bucket (src/search.cpp: hist_bucket): whether the
// move's start and target squares are attacked by the opponent, then the
// mover's colour and start square (bfly_row), then the target square: a
// "butterfly" table, so the start square is learned too (the continuation,
// pawn and low-ply histories are all by piece and target). A move that
// escapes an attack and one that walks into one are learned apart. Bucket 0
// only when threat history is off. Gravity keeps entries within
// +/-HIST_GRAVITY, so 16 bits are enough.
using HistoryTable = std::int16_t[4][COLOR_NB * 64][64];

// The butterfly row of a move by side `us`: colour * 64 + start square.
inline int bfly_row(Color us, Move m) { return int(us) * 64 + int(m.from()); }

// The threat bucket of a move: 2 if its start square is attacked by the
// opponent, plus 1 if its target square is.
inline int hist_bucket(Bitboard threats, Move m) {
  return int((threats >> m.from()) & 1) * 2 + int((threats >> m.to()) & 1);
}

// Continuation history: how well a quiet move (piece * 64 + to) did right
// after a given earlier move, one row per earlier move. Kept to 16 bits to
// halve the table (1.2 MB) and its cache misses.
constexpr int CONT_INDEX = PIECE_NB * 64;
constexpr int CONT_HISTORY_LIMIT = 30000;
using ContHistoryRow = const std::int16_t*;

// Capture history: how well a capture did, by whether the opponent attacks
// the target square (capt_bucket: a defended victim; bucket 0 for all when
// CAPT_DEF_HIST is off), moving piece, destination and captured piece type.
// Orders captures together with the victim's value: a capture scores
// CAPTURE_SCORE + 10 x the victim's value, less the attacker's, plus its
// history / CAPT_HIST_DIV.
using CaptureHistory = std::int16_t[2][PIECE_NB][64][6];
// Whether capture history is split by a defended target (CAPT_DEF_HIST).
bool capt_def_hist_on();
// The capture-history bucket of a capture, given the squares the opponent
// attacks (0 when CAPT_DEF_HIST is off).
int capt_bucket(Bitboard threats, Move m);
constexpr int CAPT_HIST_DIV = 8;

inline PieceType captured_type(const Position& pos, Move m) {
  return m.is_ep() ? PAWN : type_of(pos.piece_on(m.to()));
}

// Orders moves: the remembered best move, then captures by most valuable
// victim / least valuable attacker, promotions, killer moves (quiet moves
// that refuted another line at this ply), then by history, and last the
// captures that lose material by SEE. Quiet moves also get the
// continuation history after the moves one and two plies earlier, from
// cont1 and cont2 where given, and four plies earlier (our own previous
// move) from cont4.
void score_moves(const Position& pos, const MoveList& list, int* scores, Move tt_move, Move killer1, Move killer2,
                 const HistoryTable& history, ContHistoryRow cont1 = nullptr, ContHistoryRow cont2 = nullptr,
                 ContHistoryRow pawn = nullptr, ContHistoryRow cont4 = nullptr, Bitboard threats = 0,
                 ContHistoryRow low_ply = nullptr, int low_ply_pct = 0);

// Scores captures and promotions as score_moves does, but without SEE for
// captures that aren't promotions, which is left until one is reached:
// those all get CAPTURE_SCORE, plus most valuable victim / least valuable
// attacker. Most of them are never reached (a cutoff comes first), and SEE
// was most of score_moves' cost.
void score_tactical(const Position& pos, const MoveList& list, int* scores, const CaptureHistory* capt = nullptr,
                    Bitboard threats = 0);

// Moves the highest-scored remaining move to index i and returns it (the
// first one, if several share the highest score).
Move pick_next(MoveList& list, int* scores, int i);

// The moves of a main-search node in score_moves' order (ties aside), each
// pseudo-legal move once: the hash move before anything is generated, the
// captures that don't lose material (SEE tested as each is reached), the
// killer moves and the countermove (before the quiet moves are generated, so a killer's cutoff
// saves generating and scoring them; unless a pawn can promote by a push,
// as promotions come before killers), the other quiet moves, then the
// captures that lose material. next() returns an empty move when there
// are no more.
class MovePicker {
 public:
  MovePicker(const Position& pos, Move tt_move, Move killer1, Move killer2, const HistoryTable& history,
             ContHistoryRow cont1 = nullptr, ContHistoryRow cont2 = nullptr, const CaptureHistory* capt = nullptr,
             ContHistoryRow pawn = nullptr, ContHistoryRow cont4 = nullptr, Bitboard threats = 0,
             ContHistoryRow low_ply = nullptr, int low_ply_pct = 0, bool lazy_threats = false, Move counter = Move(),
             int counter_bonus = 0)
      : pos_(pos), tt_move_(tt_move), killer1_(killer1), killer2_(killer2),
        counter_(counter == killer1 || counter == killer2 ? Move() : counter), counter_bonus_(counter_bonus),
        history_(history), cont1_(cont1),
        cont2_(cont2), cont4_(cont4), pawn_(pawn), low_ply_(low_ply), low_ply_pct_(low_ply_pct), capt_(capt),
        threats_(threats), threats_ready_(!lazy_threats) {}

  Move next();
  // Returns the squares attacked by the opponent, computing them lazily on first use.
  Bitboard threats() {
    if (!threats_ready_) {
      threats_ = pos_.attacks_by(~pos_.side_to_move());
      threats_ready_ = true;
    }
    return threats_;
  }
  // True if the last returned move was already proved to have SEE >= 0 in GOOD_CAPTURES.
  bool last_good_capture() const { return last_good_capture_; }
  // True if the last returned move was already proved to give check in skip_quiets mode.
  bool last_is_check() const { return last_is_check_; }
  // The search will prune every remaining non-promotion quiet move: skip
  // generating/scoring quiets when possible (still preserving push promotions).
  void skip_quiets() { skip_quiets_ = true; }

 private:
  enum Stage { HASH_MOVE, GEN_CAPTURES, GOOD_CAPTURES, KILLERS, GEN_QUIETS, QUIET_MOVES, BAD_CAPTURES, DONE };

  const Position& pos_;
  const Move tt_move_, killer1_, killer2_;
  // The countermove: the quiet move that last refuted the opponent's last
  // move (piece and target), tried right after the killers; empty when off
  // or when it is one of the killers.
  const Move counter_;
  // When > 0, the countermove is not tried early but gets this bonus on its
  // history score among the quiet moves.
  const int counter_bonus_;
  const HistoryTable& history_;
  const ContHistoryRow cont1_, cont2_, cont4_;
  const ContHistoryRow pawn_;  // pawn history row for this pawn structure, or nullptr
  const ContHistoryRow low_ply_;  // low-ply history row for this ply, or nullptr
  const int low_ply_pct_;          // its weight in percent
  const CaptureHistory* const capt_;
  Bitboard threats_;  // squares the opponent attacks (bucket 0 for all when 0)
  bool threats_ready_;
  Stage stage_ = HASH_MOVE;
  MoveList captures_, quiets_, bad_captures_;  // bad_captures_: those SEE failed, in the order reached
  int capture_scores_[MoveList::MAX_MOVES];
  int quiet_scores_[MoveList::MAX_MOVES];
  int next_capture_ = 0, next_quiet_ = 0, next_bad_ = 0;
  int next_killer_ = 0;
  bool killers_first_ = false;   // the killers are tried before the quiet moves (no push promotions)
  bool killer1_emitted_ = false; // killer1_ was already returned in KILLERS stage
  bool killer2_emitted_ = false; // killer2_ was already returned in KILLERS stage
  bool counter_emitted_ = false; // counter_ was already returned in KILLERS stage
  bool skip_quiets_ = false;
  bool checks_only_ = false;     // GEN_QUIETS generated quiet checks only (plus push promos if any)
  bool last_good_capture_ = false;
  bool last_is_check_ = false;
};

}  // namespace chess
