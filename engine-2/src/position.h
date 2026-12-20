// The chess position: pieces, side to move, castling, en passant, plus the
// history needed to unmake moves and detect repetitions.
#pragma once

#include <string>
#include <vector>

#include "accumulator.h"
#include "bitboard.h"
#include "psqt.h"
#include "types.h"

namespace chess {

constexpr const char* START_FEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

// Piece values for static exchange evaluation. Knight and bishop are equal
// so that trading one for the other counts as even. The king's value is
// never used: it can only take last, when nothing can take it back.
constexpr int SEE_VALUE[PIECE_TYPE_NB] = {100, 325, 325, 500, 900, 0};

// Everything that changes with a move and cannot be recomputed cheaply on unmake.
struct StateInfo {
  Key key = 0;
  Key pawn_key = 0;
  Key non_pawn_key[COLOR_NB] = {0, 0};
  Move move;                  // the move that led here (empty for the root or a null move)
  Piece captured = NO_PIECE;
  int castling = 0;           // CastlingRight bits
  Square ep = NO_SQUARE;      // square a pawn could capture onto en passant
  int halfmove = 0;           // plies since the last capture or pawn move
  int plies_from_null = 0;    // plies since the last null move (bounds repetition scans)
  int fullmove = 1;
  int acc_ply = 0;            // index into Position::accumulators_ (unchanged across null moves)
  Bitboard checkers = 0;      // enemy pieces giving check to the side to move
  // Pieces of the side to move pinned to their king, computed lazily on first use.
  mutable bool pinned_ready = false;
  mutable Bitboard pinned = 0;
  // For gives_check and quiet-check generation, worked out on first call at this position:
  // the squares from which each of our piece types would check the enemy king,
  // and our pieces that would uncover a check by one of our sliders.
  mutable bool check_info_ready = false;
  mutable Bitboard check_squares[PIECE_TYPE_NB] = {};
  mutable Bitboard discoverers = 0;
};

class Position {
 public:
  Position() { set(START_FEN); }
  explicit Position(const std::string& fen) { set(fen); }

  // Returns false (leaving a valid start position) if the FEN cannot be read.
  bool set(const std::string& fen);
  std::string fen() const;

  void make_move(Move m);  // m must be legal
  void unmake_move();
  void make_null_move();   // side to move passes; not allowed while in check
  void unmake_null_move();

  Color side_to_move() const { return side_; }
  Piece piece_on(Square s) const { return board_[s]; }
  Bitboard pieces() const { return occ_; }
  Bitboard pieces(Color c) const { return by_color_[c]; }
  Bitboard pieces(PieceType pt) const { return by_type_[pt]; }
  Bitboard pieces(Color c, PieceType pt) const { return by_color_[c] & by_type_[pt]; }
  Bitboard pieces(Color c, PieceType a, PieceType b) const { return by_color_[c] & (by_type_[a] | by_type_[b]); }
  Square king_square(Color c) const { return king_sq_[c]; }

  int castling_rights() const { return st().castling; }
  Square ep_square() const { return st().ep; }
  int halfmove_clock() const { return st().halfmove; }
  int fullmove_number() const { return st().fullmove; }
  Key key() const { return st().key; }
  Bitboard checkers() const { return st().checkers; }
  Bitboard pinned() const {
    const StateInfo& s = st();
    if (!s.pinned_ready) compute_pinned(s);
    return s.pinned;
  }
  bool in_check() const { return st().checkers != 0; }
  // Lazily computed direct-check target squares and discovered-check blockers for the side to move.
  Bitboard check_squares(PieceType pt) const {
    const StateInfo& s = st();
    if (!s.check_info_ready) compute_check_squares(s);
    return s.check_squares[pt];
  }
  Bitboard discoverers() const {
    const StateInfo& s = st();
    if (!s.check_info_ready) compute_check_squares(s);
    return s.discoverers;
  }

  // Sums of psqt::PSQ over every piece (White minus Black) and of the
  // pieces' phase weights, computed on demand (used only by the non-NNUE fallback).
  int psq_mg() const;
  int psq_eg() const;
  int phase() const;
  // Zobrist hash of the pawns alone, for the evaluation's pawn cache and correction history.
  Key pawn_key() const { return st().pawn_key; }
  // Zobrist hash of one side's pieces other than pawns (king included), for
  // the search's correction history.
  Key non_pawn_key(Color c) const { return st().non_pawn_key[c]; }
  // Zobrist hashes of both sides' knights, bishops and kings, and of both
  // sides' rooks, queens and kings, computed on demand (only used if CORR_MINMAJ_RATE > 0).
  Key minor_key() const { return compute_minor_key(); }
  Key major_key() const { return compute_major_key(); }
  Move last_move() const { return st().move; }
  int game_ply() const { return ply_; }
  int acc_ply() const { return st().acc_ply; }

  // NNUE accumulators, indexed by acc_ply(). A cache that nnue::evaluate fills
  // in lazily, hence writable through a const Position.
  nnue::Accumulator* accumulators() const { return accumulators_.data(); }

  // All pieces of both colors that attack s, given an occupancy.
  Bitboard attackers_to(Square s, Bitboard occ) const;
  bool is_attacked(Square s, Color by) const;
  // Every square attacked by pieces of color c.
  Bitboard attacks_by(Color c) const;

  // Full legality test for a pseudo-legal move (see movegen.h).
  bool legal(Move m) const;
  // Whether a legal move checks the enemy king, without making it.
  bool gives_check(Move m) const;
  // The same from scratch, without the per-position check squares: used for
  // castling, en passant and promotions, and by the tests.
  bool gives_check_full(Move m) const;
  // Static exchange evaluation: whether m, followed by the best sequence of
  // recaptures on its square (each side taking with its cheapest piece, and
  // free to stop), wins at least threshold centipawns. Pins are ignored and
  // only m itself can promote; castling counts as 0.
  bool see_ge(Move m, int threshold) const;

  // Rules of draw.
  int repetitions() const;  // earlier occurrences of the current position
  bool is_repetition() const {
    const StateInfo& s = st();
    return s.halfmove >= 4 && s.plies_from_null >= 4 && repetitions() >= 1;
  }
  // Whether the side to move has a reversible move that returns to a position
  // seen at least 3 plies ago (since the last capture, pawn move or null move).
  bool has_upcoming_repetition() const;
  bool is_threefold() const { return repetitions() >= 2; }
  bool is_fifty_move() const { return st().halfmove >= 100; }
  bool insufficient_material() const {
    return !(pieces(PAWN) | pieces(ROOK) | pieces(QUEEN)) && insufficient_material_slow();
  }

  // Recompute the hashes from scratch; used by tests to check the incremental ones.
  Key compute_key() const;
  Key compute_pawn_key() const;
  Key compute_non_pawn_key(Color c) const;
  Key compute_minor_key() const;
  Key compute_major_key() const;
  // Checks that the bitboards, mailbox and king counts agree; used by tests.
  bool is_consistent() const;

 private:
  const StateInfo& st() const { return states_[ply_]; }
  StateInfo& st() { return states_[ply_]; }
  void put_piece_board(Piece pc, Square s);
  void remove_piece_board(Square s);
  void move_piece_board(Square from, Square to);
  void update_checkers(StateInfo& s) const;
  void compute_pinned(const StateInfo& s) const;
  void compute_check_squares(const StateInfo& s) const;
  bool ep_capturable(Square ep, Color stm) const;
  bool insufficient_material_slow() const;
  // Marks the accumulator at acc_index as not computed and returns its record of changes.
  nnue::DirtyPieces& next_dirty_pieces(int acc_index);

  Piece board_[64];
  Bitboard by_type_[PIECE_TYPE_NB];
  Bitboard by_color_[COLOR_NB];
  Bitboard occ_;
  Square king_sq_[COLOR_NB] = {0, 0};
  Color side_;
  int ply_ = 0;
  std::vector<StateInfo> states_;
  // Never shrinks: entries past acc_ply() are stale and overwritten by
  // the next make_move.
  mutable std::vector<nnue::Accumulator> accumulators_;
};

// Initializes attack tables and hash keys. Call once at startup.
void init_all();

}  // namespace chess
