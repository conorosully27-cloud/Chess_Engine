#include "position.h"

#include <algorithm>
#include <sstream>

namespace chess {

namespace {

namespace Zobrist {
Key psq[PIECE_NB][64];
Key side;
Key castling[16];
Key ep_file[8];
// Starting value of the pawn hash, so "no pawns" isn't 0 (an empty cache slot).
constexpr Key NO_PAWNS = 0x5D588B656C078965ULL;
}  // namespace Zobrist

int CastlingMask[64];

// Every reversible move (a knight, bishop, rook, queen or king going from one
// square to another it reaches on an empty board), keyed by the change it
// makes to the position hash: the two piece-square keys and the side key.
// Open addressing with linear probing; about 3,700 entries in 8,192 slots.
struct ReversibleMove {
  Key key = 0;
  Piece pc = NO_PIECE;
  Square a = 0, b = 0;
};
constexpr int REVERSIBLE_SLOTS = 8192;
ReversibleMove Reversible[REVERSIBLE_SLOTS];

inline int reversible_slot(Key k) { return int(k & (REVERSIBLE_SLOTS - 1)); }

const char PIECE_CHARS[] = "PNBRQKpnbrqk";

}  // namespace

void init_all() {
  init_bitboards();

  std::uint64_t s = 0x9E3779B97F4A7C15ULL;
  auto next = [&s]() {
    s ^= s >> 12;
    s ^= s << 25;
    s ^= s >> 27;
    return s * 2685821657736338717ULL;
  };
  for (int p = 0; p < PIECE_NB; p++)
    for (int sq = 0; sq < 64; sq++) Zobrist::psq[p][sq] = next();
  Zobrist::side = next();
  for (int i = 0; i < 16; i++) Zobrist::castling[i] = next();
  for (int i = 0; i < 8; i++) Zobrist::ep_file[i] = next();

  for (auto& r : Reversible) r = ReversibleMove();
  for (int p = 0; p < PIECE_NB; p++) {
    const PieceType pt = type_of(Piece(p));
    if (pt == PAWN) continue;
    for (Square a = 0; a < 64; a++)
      for (Square b = a + 1; b < 64; b++) {
        if (!(attacks_bb(pt, a, 0) & square_bb(b))) continue;
        const Key k = Zobrist::psq[p][a] ^ Zobrist::psq[p][b] ^ Zobrist::side;
        int slot = reversible_slot(k);
        while (Reversible[slot].key) slot = (slot + 1) & (REVERSIBLE_SLOTS - 1);
        Reversible[slot] = {k, Piece(p), a, b};
      }
  }

  std::fill(std::begin(CastlingMask), std::end(CastlingMask), 15);
  CastlingMask[0] &= ~WHITE_OOO;
  CastlingMask[4] &= ~(WHITE_OO | WHITE_OOO);
  CastlingMask[7] &= ~WHITE_OO;
  CastlingMask[56] &= ~BLACK_OOO;
  CastlingMask[60] &= ~(BLACK_OO | BLACK_OOO);
  CastlingMask[63] &= ~BLACK_OO;
}

void Position::put_piece_board(Piece pc, Square s) {
  const Bitboard b = square_bb(s);
  board_[s] = pc;
  by_type_[type_of(pc)] |= b;
  by_color_[color_of(pc)] |= b;
  occ_ |= b;
  if (type_of(pc) == KING) king_sq_[color_of(pc)] = s;
}

void Position::remove_piece_board(Square s) {
  const Piece pc = board_[s];
  const Bitboard b = square_bb(s);
  board_[s] = NO_PIECE;
  by_type_[type_of(pc)] &= ~b;
  by_color_[color_of(pc)] &= ~b;
  occ_ &= ~b;
}

void Position::move_piece_board(Square from, Square to) {
  const Piece pc = board_[from];
  const Bitboard b = square_bb(from) | square_bb(to);
  board_[from] = NO_PIECE;
  board_[to] = pc;
  by_type_[type_of(pc)] ^= b;
  by_color_[color_of(pc)] ^= b;
  occ_ ^= b;
  if (type_of(pc) == KING) king_sq_[color_of(pc)] = to;
}

int Position::psq_mg() const {
  int sum = 0;
  for (Bitboard b = occ_; b;) {
    const Square s = pop_lsb(b);
    sum += psqt::PSQ.mg[board_[s]][s];
  }
  return sum;
}

int Position::psq_eg() const {
  int sum = 0;
  for (Bitboard b = occ_; b;) {
    const Square s = pop_lsb(b);
    sum += psqt::PSQ.eg[board_[s]][s];
  }
  return sum;
}

int Position::phase() const {
  int sum = 0;
  for (Bitboard b = occ_; b;) {
    const Square s = pop_lsb(b);
    sum += psqt::PHASE_WEIGHT[type_of(board_[s])];
  }
  return sum;
}

bool Position::set(const std::string& fen) {
  std::fill(std::begin(board_), std::end(board_), NO_PIECE);
  std::fill(std::begin(by_type_), std::end(by_type_), 0);
  std::fill(std::begin(by_color_), std::end(by_color_), 0);
  occ_ = 0;
  king_sq_[WHITE] = king_sq_[BLACK] = 0;
  side_ = WHITE;
  ply_ = 0;
  if (states_.empty()) states_.resize(1);

  std::istringstream in(fen);
  std::string placement, side, castling, ep;
  int halfmove = 0, fullmove = 1;
  in >> placement >> side >> castling >> ep;
  if (in) {
    in >> halfmove >> fullmove;
    if (!in) { halfmove = 0; fullmove = 1; }
  }

  bool ok = !placement.empty() && !side.empty();
  int rank = 7, file = 0;
  for (char c : placement) {
    if (!ok) break;
    if (c == '/') {
      ok = file == 8 && rank > 0;
      rank--;
      file = 0;
    } else if (c >= '1' && c <= '8') {
      file += c - '0';
    } else {
      const char* p = std::find(std::begin(PIECE_CHARS), std::end(PIECE_CHARS) - 1, c);
      if (p == std::end(PIECE_CHARS) - 1 || file > 7) { ok = false; break; }
      put_piece_board(Piece(p - PIECE_CHARS), rank * 8 + file);
      file++;
    }
  }
  ok = ok && rank == 0 && file == 8;
  ok = ok && popcount(pieces(WHITE, KING)) == 1 && popcount(pieces(BLACK, KING)) == 1;
  ok = ok && (side == "w" || side == "b");

  StateInfo& s = states_[0];
  s = StateInfo{};
  s.halfmove = halfmove;
  s.fullmove = std::max(fullmove, 1);
  if (ok) {
    side_ = side == "w" ? WHITE : BLACK;
    for (char c : castling) {
      if (c == 'K') s.castling |= WHITE_OO;
      else if (c == 'Q') s.castling |= WHITE_OOO;
      else if (c == 'k') s.castling |= BLACK_OO;
      else if (c == 'q') s.castling |= BLACK_OOO;
    }
    // Drop rights whose king or rook is not on its home square.
    if (board_[4] != W_KING) s.castling &= ~(WHITE_OO | WHITE_OOO);
    if (board_[7] != W_ROOK) s.castling &= ~WHITE_OO;
    if (board_[0] != W_ROOK) s.castling &= ~WHITE_OOO;
    if (board_[60] != B_KING) s.castling &= ~(BLACK_OO | BLACK_OOO);
    if (board_[63] != B_ROOK) s.castling &= ~BLACK_OO;
    if (board_[56] != B_ROOK) s.castling &= ~BLACK_OOO;
    // Keep the en passant square only if a pawn can just have pushed two
    // squares past it: on the side to move's sixth rank, with an enemy pawn
    // in front and the square and the pawn's start square empty. Anything
    // else would make en passant "capture" a pawn that isn't there.
    if (ep.size() == 2 && ep[0] >= 'a' && ep[0] <= 'h' && ep[1] == (side_ == WHITE ? '6' : '3')) {
      const Square sq = (ep[1] - '1') * 8 + (ep[0] - 'a');
      const int up = side_ == WHITE ? 8 : -8;  // toward the pushed pawn's start square
      if (board_[sq - up] == make_piece(~side_, PAWN) && board_[sq] == NO_PIECE && board_[sq + up] == NO_PIECE)
        s.ep = sq;
    }
  }
  // Not a position that can arise: the side not to move in check (its
  // king could be taken), or a pawn on the first or last rank.
  if (ok && (is_attacked(king_square(~side_), side_) || (pieces(PAWN) & 0xFF000000000000FFULL))) ok = false;
  if (accumulators_.empty()) accumulators_.resize(1);
  accumulators_[0].net[WHITE] = accumulators_[0].net[BLACK] = 0;
  accumulators_[0].dirty = {};
  if (!ok) {
    // Leave a valid position behind rather than a half-parsed one.
    if (fen != START_FEN) set(START_FEN);
    return false;
  }
  s.key = compute_key();
  s.pawn_key = compute_pawn_key();
  s.non_pawn_key[WHITE] = compute_non_pawn_key(WHITE);
  s.non_pawn_key[BLACK] = compute_non_pawn_key(BLACK);
  s.acc_ply = 0;
  update_checkers(s);
  return true;
}

std::string Position::fen() const {
  std::string out;
  for (int r = 7; r >= 0; r--) {
    int empty = 0;
    for (int f = 0; f < 8; f++) {
      Piece pc = board_[r * 8 + f];
      if (pc == NO_PIECE) {
        empty++;
        continue;
      }
      if (empty) out += char('0' + empty);
      empty = 0;
      out += PIECE_CHARS[pc];
    }
    if (empty) out += char('0' + empty);
    if (r) out += '/';
  }
  out += side_ == WHITE ? " w " : " b ";
  int c = castling_rights();
  if (!c) out += '-';
  if (c & WHITE_OO) out += 'K';
  if (c & WHITE_OOO) out += 'Q';
  if (c & BLACK_OO) out += 'k';
  if (c & BLACK_OOO) out += 'q';
  out += ' ';
  if (ep_square() == NO_SQUARE) {
    out += '-';
  } else {
    out += char('a' + file_of(ep_square()));
    out += char('1' + rank_of(ep_square()));
  }
  out += ' ' + std::to_string(halfmove_clock()) + ' ' + std::to_string(fullmove_number());
  return out;
}

// The en passant square only counts toward the hash when a pawn can actually
// take there, so that transpositions reached by different move orders match.
bool Position::ep_capturable(Square ep, Color stm) const {
  return ep != NO_SQUARE && (PawnAttacks[~stm][ep] & pieces(stm, PAWN));
}

Key Position::compute_key() const {
  Key k = 0;
  for (Square s = 0; s < 64; s++)
    if (board_[s] != NO_PIECE) k ^= Zobrist::psq[board_[s]][s];
  if (side_ == BLACK) k ^= Zobrist::side;
  k ^= Zobrist::castling[st().castling];
  if (ep_capturable(st().ep, side_)) k ^= Zobrist::ep_file[file_of(st().ep)];
  return k;
}

Key Position::compute_pawn_key() const {
  Key k = Zobrist::NO_PAWNS;
  Bitboard pawns = pieces(PAWN);
  while (pawns) {
    Square s = pop_lsb(pawns);
    k ^= Zobrist::psq[board_[s]][s];
  }
  return k;
}

Key Position::compute_non_pawn_key(Color c) const {
  Key k = 0;
  Bitboard pieces_c = pieces(c) & ~pieces(PAWN);
  while (pieces_c) {
    Square s = pop_lsb(pieces_c);
    k ^= Zobrist::psq[board_[s]][s];
  }
  return k;
}

Key Position::compute_minor_key() const {
  Key k = 0;
  Bitboard b = pieces(KNIGHT) | pieces(BISHOP) | pieces(KING);
  while (b) {
    Square s = pop_lsb(b);
    k ^= Zobrist::psq[board_[s]][s];
  }
  return k;
}

Key Position::compute_major_key() const {
  Key k = 0;
  Bitboard b = pieces(ROOK) | pieces(QUEEN) | pieces(KING);
  while (b) {
    Square s = pop_lsb(b);
    k ^= Zobrist::psq[board_[s]][s];
  }
  return k;
}

Bitboard Position::attackers_to(Square s, Bitboard occ) const {
  Bitboard att = (PawnAttacks[BLACK][s] & pieces(WHITE, PAWN)) | (PawnAttacks[WHITE][s] & pieces(BLACK, PAWN)) |
                 (KnightAttacks[s] & pieces(KNIGHT)) | (KingAttacks[s] & pieces(KING));
  const Bitboard rq = pieces(ROOK) | pieces(QUEEN);
  if (RookEmpty[s] & rq) att |= rook_attacks(s, occ) & rq;
  const Bitboard bq = pieces(BISHOP) | pieces(QUEEN);
  if (BishopEmpty[s] & bq) att |= bishop_attacks(s, occ) & bq;
  return att;
}

bool Position::is_attacked(Square s, Color by) const {
  if ((PawnAttacks[~by][s] & pieces(by, PAWN)) | (KnightAttacks[s] & pieces(by, KNIGHT)) |
      (KingAttacks[s] & square_bb(king_sq_[by])))
    return true;
  const Bitboard rq = pieces(by, ROOK, QUEEN);
  if ((RookEmpty[s] & rq) && (rook_attacks(s, occ_) & rq)) return true;
  const Bitboard bq = pieces(by, BISHOP, QUEEN);
  if ((BishopEmpty[s] & bq) && (bishop_attacks(s, occ_) & bq)) return true;
  return false;
}

Bitboard Position::attacks_by(Color c) const {
  const Bitboard pawns = pieces(c, PAWN);
  Bitboard att = c == WHITE ? shift<9>(pawns) | shift<7>(pawns) : shift<-7>(pawns) | shift<-9>(pawns);
  for (Bitboard b = pieces(c, KNIGHT); b;) att |= KnightAttacks[pop_lsb(b)];
  for (Bitboard b = pieces(c, BISHOP, QUEEN); b;) att |= bishop_attacks(pop_lsb(b), occ_);
  for (Bitboard b = pieces(c, ROOK, QUEEN); b;) att |= rook_attacks(pop_lsb(b), occ_);
  att |= KingAttacks[king_sq_[c]];
  return att;
}

// The usual swap algorithm, deciding as soon as the threshold settles it.
// `swap` is what the side about to recapture must win back for the result to
// flip; `res` is 1 while the moving side is reaching the threshold.
bool Position::see_ge(Move m, int threshold) const {
  if (m.is_castle()) return 0 >= threshold;

  const Square from = m.from(), to = m.to();
  PieceType on_to = type_of(board_[from]);  // the piece left standing on `to`
  int swap = (m.is_ep() ? SEE_VALUE[PAWN] : m.is_capture() ? SEE_VALUE[type_of(board_[to])] : 0) - threshold;
  if (m.is_promotion()) {
    on_to = m.promotion_type();
    swap += SEE_VALUE[on_to] - SEE_VALUE[PAWN];
  }
  if (swap < 0) return false;  // even keeping everything doesn't reach the threshold
  swap = SEE_VALUE[on_to] - swap;
  if (swap <= 0) return true;  // even losing the piece on `to` still reaches it

  Bitboard occ = (occ_ ^ square_bb(from)) | square_bb(to);
  if (m.is_ep()) occ ^= square_bb(side_ == WHITE ? to - 8 : to + 8);
  Bitboard attackers = attackers_to(to, occ) & occ;
  const Bitboard diagonal = pieces(BISHOP) | pieces(QUEEN), straight = pieces(ROOK) | pieces(QUEEN);
  Color stm = side_;
  int res = 1;
  while (true) {
    stm = ~stm;
    attackers &= occ;
    const Bitboard ours = attackers & pieces(stm);
    if (!ours) break;
    res ^= 1;

    PieceType pt = PAWN;
    while (!(ours & pieces(pt))) pt = PieceType(pt + 1);
    if (pt == KING) {
      // The king may take only if nothing can take it back, x-rays included.
      occ ^= square_bb(lsb(ours & pieces(KING)));
      if (BishopEmpty[to] & diagonal) attackers |= bishop_attacks(to, occ) & diagonal;
      if (RookEmpty[to] & straight) attackers |= rook_attacks(to, occ) & straight;
      return (attackers & occ & pieces(~stm)) ? res ^ 1 : res;
    }
    swap = SEE_VALUE[pt] - swap;
    if (swap < res) break;
    occ ^= square_bb(lsb(ours & pieces(pt)));
    // Removing the capturer may uncover a slider behind it.
    if ((pt == PAWN || pt == BISHOP || pt == QUEEN) && (BishopEmpty[to] & diagonal))
      attackers |= bishop_attacks(to, occ) & diagonal;
    if ((pt == ROOK || pt == QUEEN) && (RookEmpty[to] & straight))
      attackers |= rook_attacks(to, occ) & straight;
  }
  return res;
}

void Position::update_checkers(StateInfo& s) const {
  const Color us = side_, them = ~us;
  const Square ksq = king_sq_[us];
  Bitboard checkers = (PawnAttacks[us][ksq] & pieces(them, PAWN)) | (KnightAttacks[ksq] & pieces(them, KNIGHT));
  const Bitboard rq = pieces(them, ROOK, QUEEN);
  if (RookEmpty[ksq] & rq) checkers |= rook_attacks(ksq, occ_) & rq;
  const Bitboard bq = pieces(them, BISHOP, QUEEN);
  if (BishopEmpty[ksq] & bq) checkers |= bishop_attacks(ksq, occ_) & bq;
  s.checkers = checkers;
  s.pinned_ready = false;
}

void Position::compute_pinned(const StateInfo& s) const {
  const Color us = side_, them = ~us;
  const Square ksq = king_sq_[us];
  s.pinned = 0;
  Bitboard snipers = (RookEmpty[ksq] & pieces(them, ROOK, QUEEN)) | (BishopEmpty[ksq] & pieces(them, BISHOP, QUEEN));
  while (snipers) {
    Bitboard between = BetweenBB[ksq][pop_lsb(snipers)] & occ_;
    if (between && !more_than_one(between) && (between & pieces(us))) s.pinned |= between;
  }
  s.pinned_ready = true;
}

nnue::DirtyPieces& Position::next_dirty_pieces(int acc_index) {
  if (std::size_t(acc_index) >= accumulators_.size()) accumulators_.resize(std::size_t(acc_index) + 64);
  nnue::Accumulator& a = accumulators_[acc_index];
  a.net[WHITE] = a.net[BLACK] = 0;
  a.dirty.added = a.dirty.removed = 0;
  return a.dirty;
}

void Position::make_move(Move m) {
  if (std::size_t(ply_ + 1) >= states_.size()) states_.resize(std::size_t(ply_) + 64);
  const StateInfo& prev = states_[ply_];
  StateInfo& s = states_[++ply_];

  const int next_acc = prev.acc_ply + 1;
  nnue::DirtyPieces& dirty = next_dirty_pieces(next_acc);
  const Color us = side_;
  const Square from = m.from(), to = m.to();
  const int flags = m.flags();
  const Piece pc = board_[from];

  Key k = prev.key;
  Key pk = prev.pawn_key;
  Key npk_w = prev.non_pawn_key[WHITE];
  Key npk_b = prev.non_pawn_key[BLACK];
  const auto toggle_subkey = [&](Piece p, Key z) {
    if (type_of(p) == PAWN) pk ^= z;
    else (color_of(p) == WHITE ? npk_w : npk_b) ^= z;
  };

  if (ep_capturable(prev.ep, us)) k ^= Zobrist::ep_file[file_of(prev.ep)];
  s.move = m;
  s.captured = NO_PIECE;
  s.ep = NO_SQUARE;
  s.halfmove = prev.halfmove + 1;
  s.plies_from_null = prev.plies_from_null + 1;
  s.fullmove = prev.fullmove + (us == BLACK);
  s.acc_ply = next_acc;
  s.check_info_ready = false;

  if (m.is_capture()) {
    Square capsq = to;
    if (m.is_ep()) capsq = us == WHITE ? to - 8 : to + 8;
    const Piece cap = board_[capsq];
    s.captured = cap;
    dirty.remove(cap, capsq);
    const Key z = Zobrist::psq[cap][capsq];
    k ^= z;
    toggle_subkey(cap, z);
    remove_piece_board(capsq);
    s.halfmove = 0;
  }

  if (flags == Move::KING_CASTLE || flags == Move::QUEEN_CASTLE) {
    const Square rook_from = flags == Move::KING_CASTLE ? from + 3 : from - 4;
    const Square rook_to = flags == Move::KING_CASTLE ? from + 1 : from - 1;
    const Piece rook = board_[rook_from];
    const Key z = Zobrist::psq[rook][rook_from] ^ Zobrist::psq[rook][rook_to];
    k ^= z;
    (us == WHITE ? npk_w : npk_b) ^= z;
    dirty.remove(rook, rook_from);
    dirty.add(rook, rook_to);
    move_piece_board(rook_from, rook_to);
  }

  if (m.is_promotion()) {
    const Piece promo = make_piece(us, m.promotion_type());
    const Key z_from = Zobrist::psq[pc][from];
    const Key z_to = Zobrist::psq[promo][to];
    dirty.remove(pc, from);
    dirty.add(promo, to);
    remove_piece_board(from);
    put_piece_board(promo, to);
    k ^= z_from ^ z_to;
    pk ^= z_from;
    (us == WHITE ? npk_w : npk_b) ^= z_to;
  } else {
    const Key z = Zobrist::psq[pc][from] ^ Zobrist::psq[pc][to];
    dirty.remove(pc, from);
    dirty.add(pc, to);
    move_piece_board(from, to);
    k ^= z;
    toggle_subkey(pc, z);
  }

  if (type_of(pc) == PAWN) {
    s.halfmove = 0;
    if (flags == Move::DOUBLE_PUSH) s.ep = (from + to) / 2;
  }

  const int rights = prev.castling & CastlingMask[from] & CastlingMask[to];
  k ^= Zobrist::castling[prev.castling] ^ Zobrist::castling[rights];
  s.castling = rights;

  side_ = ~us;
  k ^= Zobrist::side;
  if (ep_capturable(s.ep, side_)) k ^= Zobrist::ep_file[file_of(s.ep)];
  s.key = k;
  s.pawn_key = pk;
  s.non_pawn_key[WHITE] = npk_w;
  s.non_pawn_key[BLACK] = npk_b;

  update_checkers(s);
}

void Position::unmake_move() {
  const StateInfo& s = states_[ply_--];
  const Move m = s.move;
  const Piece captured = s.captured;
  side_ = ~side_;
  const Color us = side_;
  const Square from = m.from(), to = m.to();
  const int flags = m.flags();

  if (m.is_promotion()) {
    remove_piece_board(to);
    put_piece_board(make_piece(us, PAWN), from);
  } else {
    move_piece_board(to, from);
  }
  if (m.is_capture()) {
    Square capsq = to;
    if (m.is_ep()) capsq = us == WHITE ? to - 8 : to + 8;
    put_piece_board(captured, capsq);
  }
  if (flags == Move::KING_CASTLE) move_piece_board(from + 1, from + 3);
  else if (flags == Move::QUEEN_CASTLE) move_piece_board(from - 1, from - 4);
}

void Position::make_null_move() {
  if (std::size_t(ply_ + 1) >= states_.size()) states_.resize(std::size_t(ply_) + 64);
  const StateInfo& prev = states_[ply_];
  StateInfo& s = states_[++ply_];

  Key k = prev.key;
  if (ep_capturable(prev.ep, side_)) k ^= Zobrist::ep_file[file_of(prev.ep)];
  s.key = k ^ Zobrist::side;
  s.pawn_key = prev.pawn_key;
  s.non_pawn_key[WHITE] = prev.non_pawn_key[WHITE];
  s.non_pawn_key[BLACK] = prev.non_pawn_key[BLACK];
  s.move = Move();
  s.captured = NO_PIECE;
  s.castling = prev.castling;
  s.ep = NO_SQUARE;
  s.halfmove = prev.halfmove + 1;
  s.plies_from_null = 0;
  s.fullmove = prev.fullmove + (side_ == BLACK);
  // Reuse the parent's NNUE accumulator directly: no pieces moved.
  s.acc_ply = prev.acc_ply;
  s.checkers = 0;  // the opponent's king cannot be in check before a null move
  s.pinned_ready = false;
  s.check_info_ready = false;
  side_ = ~side_;
}

void Position::unmake_null_move() {
  ply_--;
  side_ = ~side_;
}

bool Position::legal(Move m) const {
  const Color us = side_, them = ~us;
  const Square from = m.from(), to = m.to();
  const Square ksq = king_sq_[us];

  if (m.is_castle()) return true;  // the path was checked when the move was generated

  if (m.is_ep()) {
    // Take the captured pawn off the board and see whether the king is exposed.
    const Square capsq = us == WHITE ? to - 8 : to + 8;
    const Bitboard occ = (occ_ ^ square_bb(from) ^ square_bb(capsq)) | square_bb(to);
    return !(attackers_to(ksq, occ) & pieces(them) & ~square_bb(capsq));
  }

  if (from == ksq) {
    const Bitboard occ = occ_ ^ square_bb(from);
    if ((PawnAttacks[us][to] & pieces(them, PAWN)) | (KnightAttacks[to] & pieces(them, KNIGHT)) |
        (KingAttacks[to] & square_bb(king_sq_[them])))
      return false;
    const Bitboard rq = pieces(them, ROOK, QUEEN);
    if ((RookEmpty[to] & rq) && (rook_attacks(to, occ) & rq)) return false;
    const Bitboard bq = pieces(them, BISHOP, QUEEN);
    if ((BishopEmpty[to] & bq) && (bishop_attacks(to, occ) & bq)) return false;
    return true;
  }

  const Bitboard checkers = st().checkers;
  if (checkers) {
    if (more_than_one(checkers)) return false;
    const Square checker = lsb(checkers);
    if (!((BetweenBB[ksq][checker] | square_bb(checker)) & square_bb(to))) return false;
  }
  if (pinned() & square_bb(from)) return aligned(from, to, ksq);
  return true;
}

void Position::compute_check_squares(const StateInfo& s) const {
  const Color us = side_, them = ~us;
  const Square ksq = king_sq_[them];
  s.check_squares[PAWN] = PawnAttacks[them][ksq];
  s.check_squares[KNIGHT] = KnightAttacks[ksq];
  s.check_squares[BISHOP] = bishop_attacks(ksq, occ_);
  s.check_squares[ROOK] = rook_attacks(ksq, occ_);
  s.check_squares[QUEEN] = s.check_squares[BISHOP] | s.check_squares[ROOK];
  s.check_squares[KING] = 0;
  // Our pieces that are the only thing between one of our sliders and the
  // enemy king.
  s.discoverers = 0;
  Bitboard snipers = (RookEmpty[ksq] & pieces(us, ROOK, QUEEN)) | (BishopEmpty[ksq] & pieces(us, BISHOP, QUEEN));
  while (snipers) {
    const Bitboard between = BetweenBB[ksq][pop_lsb(snipers)] & occ_;
    if (between && !more_than_one(between) && (between & pieces(us))) s.discoverers |= between;
  }
  s.check_info_ready = true;
}

// Direct check: the piece lands on one of its check squares (worked out with
// the board before the move: a slider moving along a line through the king
// that it doesn't already check stays blocked). Discovered check: a
// discoverer leaves the line to the king. Castling, en passant (which
// removes a second piece) and promotions go the long way.
bool Position::gives_check(Move m) const {
  if (m.is_castle() || m.is_ep() || m.is_promotion()) return gives_check_full(m);
  const StateInfo& s = st();
  if (!s.check_info_ready) compute_check_squares(s);
  const Square from = m.from(), to = m.to();
  if (s.check_squares[type_of(board_[from])] & square_bb(to)) return true;
  return (s.discoverers & square_bb(from)) && !aligned(from, to, king_sq_[~side_]);
}

bool Position::gives_check_full(Move m) const {
  const Color us = side_, them = ~us;
  const Square from = m.from(), to = m.to();
  const Square ksq = king_sq_[them];
  const PieceType moved = type_of(board_[from]);
  const PieceType lands = m.is_promotion() ? m.promotion_type() : moved;

  // Our pieces and the occupancy as they will be after the move.
  Bitboard occ = (occ_ ^ square_bb(from)) | square_bb(to);
  Bitboard pawns = pieces(us, PAWN), knights = pieces(us, KNIGHT);
  Bitboard diag = pieces(us, BISHOP, QUEEN), orth = pieces(us, ROOK, QUEEN);
  auto remove = [&](Bitboard& set, Square s) { set &= ~square_bb(s); };
  remove(pawns, from);
  remove(knights, from);
  remove(diag, from);
  remove(orth, from);
  if (lands == PAWN) pawns |= square_bb(to);
  else if (lands == KNIGHT) knights |= square_bb(to);
  if (lands == BISHOP || lands == QUEEN) diag |= square_bb(to);
  if (lands == ROOK || lands == QUEEN) orth |= square_bb(to);
  if (m.is_ep()) occ ^= square_bb(us == WHITE ? to - 8 : to + 8);
  if (m.is_castle()) {
    const Square rook_from = m.flags() == Move::KING_CASTLE ? from + 3 : from - 4;
    const Square rook_to = m.flags() == Move::KING_CASTLE ? from + 1 : from - 1;
    occ = (occ ^ square_bb(rook_from)) | square_bb(rook_to);
    orth = (orth ^ square_bb(rook_from)) | square_bb(rook_to);
  }

  return (PawnAttacks[them][ksq] & pawns) || (KnightAttacks[ksq] & knights) ||
         ((BishopEmpty[ksq] & diag) && (bishop_attacks(ksq, occ) & diag)) ||
         ((RookEmpty[ksq] & orth) && (rook_attacks(ksq, occ) & orth));
}

int Position::repetitions() const {
  const StateInfo& cur = st();
  const int limit = std::min({cur.halfmove, cur.plies_from_null, ply_});
  int count = 0;
  for (int i = 4; i <= limit; i += 2)
    if (states_[ply_ - i].key == cur.key) count++;
  return count;
}

bool Position::has_upcoming_repetition() const {
  const StateInfo& cur = st();
  const int limit = std::min({cur.halfmove, cur.plies_from_null, ply_});
  for (int i = 3; i <= limit; i += 2) {
    const Key diff = cur.key ^ states_[ply_ - i].key;
    for (int slot = reversible_slot(diff); Reversible[slot].key; slot = (slot + 1) & (REVERSIBLE_SLOTS - 1)) {
      if (Reversible[slot].key != diff) continue;
      const Square a = Reversible[slot].a, b = Reversible[slot].b;
      if (BetweenBB[a][b] & occ_) break;
      // The table's piece, ours, stands on one square and the other is
      // empty: the move exists and leads back to the position i plies ago.
      const Piece pc = Reversible[slot].pc;
      if (color_of(pc) == side_ && ((board_[a] == pc && board_[b] == NO_PIECE) || (board_[b] == pc && board_[a] == NO_PIECE)))
        return true;
      break;
    }
  }
  return false;
}

bool Position::insufficient_material_slow() const {
  const int knights = popcount(pieces(KNIGHT));
  const Bitboard bishops = pieces(BISHOP);
  const int nb = popcount(bishops);
  if (knights + nb <= 1) return true;
  if (knights == 0) {
    // Bishops all on one square color cannot mate.
    constexpr Bitboard LIGHT = 0x55AA55AA55AA55AAULL;
    return !(bishops & LIGHT) || !(bishops & ~LIGHT);
  }
  return false;
}

bool Position::is_consistent() const {
  Bitboard occ = 0;
  for (Square s = 0; s < 64; s++) {
    Piece pc = board_[s];
    if (pc == NO_PIECE) continue;
    Bitboard b = square_bb(s);
    occ |= b;
    if (!(by_type_[type_of(pc)] & b) || !(by_color_[color_of(pc)] & b)) return false;
  }
  if (occ != occ_) return false;
  if (pawn_key() != compute_pawn_key()) return false;
  if (non_pawn_key(WHITE) != compute_non_pawn_key(WHITE) || non_pawn_key(BLACK) != compute_non_pawn_key(BLACK))
    return false;
  if (by_color_[WHITE] & by_color_[BLACK]) return false;
  if ((by_color_[WHITE] | by_color_[BLACK]) != occ_) return false;
  Bitboard types = 0;
  for (int t = 0; t < PIECE_TYPE_NB; t++) {
    if (types & by_type_[t]) return false;
    types |= by_type_[t];
  }
  if (types != occ_ || popcount(pieces(WHITE, KING)) != 1 || popcount(pieces(BLACK, KING)) != 1) return false;
  return king_sq_[WHITE] == lsb(pieces(WHITE, KING)) && king_sq_[BLACK] == lsb(pieces(BLACK, KING));
}

}  // namespace chess
