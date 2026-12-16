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

  std::fill(std::begin(CastlingMask), std::end(CastlingMask), 15);
  CastlingMask[0] &= ~WHITE_OOO;
  CastlingMask[4] &= ~(WHITE_OO | WHITE_OOO);
  CastlingMask[7] &= ~WHITE_OO;
  CastlingMask[56] &= ~BLACK_OOO;
  CastlingMask[60] &= ~(BLACK_OO | BLACK_OOO);
  CastlingMask[63] &= ~BLACK_OO;
}

void Position::put_piece(Piece pc, Square s) {
  Bitboard b = square_bb(s);
  board_[s] = pc;
  toggle_keys(pc, Zobrist::psq[pc][s]);
  by_type_[type_of(pc)] |= b;
  by_color_[color_of(pc)] |= b;
  occ_ |= b;
}

void Position::remove_piece(Square s) {
  Piece pc = board_[s];
  Bitboard b = square_bb(s);
  board_[s] = NO_PIECE;
  toggle_keys(pc, Zobrist::psq[pc][s]);
  by_type_[type_of(pc)] &= ~b;
  by_color_[color_of(pc)] &= ~b;
  occ_ &= ~b;
}

void Position::move_piece(Square from, Square to) {
  Piece pc = board_[from];
  Bitboard b = square_bb(from) | square_bb(to);
  board_[from] = NO_PIECE;
  board_[to] = pc;
  toggle_keys(pc, Zobrist::psq[pc][from] ^ Zobrist::psq[pc][to]);
  by_type_[type_of(pc)] ^= b;
  by_color_[color_of(pc)] ^= b;
  occ_ ^= b;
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
  pawn_key_ = Zobrist::NO_PAWNS;
  non_pawn_key_[WHITE] = non_pawn_key_[BLACK] = 0;
  side_ = WHITE;
  states_.clear();
  states_.reserve(1024);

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
      put_piece(Piece(p - PIECE_CHARS), rank * 8 + file);
      file++;
    }
  }
  ok = ok && rank == 0 && file == 8;
  ok = ok && popcount(pieces(WHITE, KING)) == 1 && popcount(pieces(BLACK, KING)) == 1;
  ok = ok && (side == "w" || side == "b");

  StateInfo s;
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
  states_.push_back(s);
  accumulators_.resize(std::max<std::size_t>(accumulators_.size(), 1));
  accumulators_[0].net[WHITE] = accumulators_[0].net[BLACK] = 0;
  accumulators_[0].dirty = {};
  if (!ok) {
    // Leave a valid position behind rather than a half-parsed one.
    if (fen != START_FEN) set(START_FEN);
    return false;
  }
  states_.back().key = compute_key();
  update_checkers(states_.back());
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
  return (PawnAttacks[BLACK][s] & pieces(WHITE, PAWN)) | (PawnAttacks[WHITE][s] & pieces(BLACK, PAWN)) |
         (KnightAttacks[s] & pieces(KNIGHT)) | (KingAttacks[s] & pieces(KING)) |
         (rook_attacks(s, occ) & (pieces(ROOK) | pieces(QUEEN))) |
         (bishop_attacks(s, occ) & (pieces(BISHOP) | pieces(QUEEN)));
}

Bitboard Position::attacks_by(Color c) const {
  const Bitboard pawns = pieces(c, PAWN);
  Bitboard att = c == WHITE ? shift<9>(pawns) | shift<7>(pawns) : shift<-7>(pawns) | shift<-9>(pawns);
  for (Bitboard b = pieces(c, KNIGHT); b;) att |= KnightAttacks[pop_lsb(b)];
  for (Bitboard b = pieces(c, BISHOP, QUEEN); b;) att |= bishop_attacks(pop_lsb(b), occ_);
  for (Bitboard b = pieces(c, ROOK, QUEEN); b;) att |= rook_attacks(pop_lsb(b), occ_);
  att |= KingAttacks[king_square(c)];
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
      attackers |= (bishop_attacks(to, occ) & diagonal) | (rook_attacks(to, occ) & straight);
      return (attackers & occ & pieces(~stm)) ? res ^ 1 : res;
    }
    swap = SEE_VALUE[pt] - swap;
    if (swap < res) break;
    occ ^= square_bb(lsb(ours & pieces(pt)));
    // Removing the capturer may uncover a slider behind it.
    if (pt == PAWN || pt == BISHOP || pt == QUEEN) attackers |= bishop_attacks(to, occ) & diagonal;
    if (pt == ROOK || pt == QUEEN) attackers |= rook_attacks(to, occ) & straight;
  }
  return res;
}

void Position::update_checkers(StateInfo& s) const {
  const Color us = side_, them = ~us;
  const Square ksq = king_square(us);
  s.checkers = attackers_to(ksq, occ_) & pieces(them);
  s.pinned_ready = false;
}

void Position::compute_pinned(const StateInfo& s) const {
  const Color us = side_, them = ~us;
  const Square ksq = king_square(us);
  s.pinned = 0;
  Bitboard snipers = (rook_attacks(ksq, 0) & pieces(them, ROOK, QUEEN)) |
                     (bishop_attacks(ksq, 0) & pieces(them, BISHOP, QUEEN));
  while (snipers) {
    Bitboard between = BetweenBB[ksq][pop_lsb(snipers)] & occ_;
    if (between && !more_than_one(between) && (between & pieces(us))) s.pinned |= between;
  }
  s.pinned_ready = true;
}

nnue::DirtyPieces& Position::next_dirty_pieces() {
  const std::size_t next = states_.size();
  if (accumulators_.size() <= next) accumulators_.resize(next + 1);
  nnue::Accumulator& a = accumulators_[next];
  a.net[WHITE] = a.net[BLACK] = 0;
  a.dirty.added = a.dirty.removed = 0;
  return a.dirty;
}

void Position::make_move(Move m) {
  StateInfo s = states_.back();
  s.check_info_ready = false;
  nnue::DirtyPieces& dirty = next_dirty_pieces();
  const Color us = side_;
  const Square from = m.from(), to = m.to();
  const int flags = m.flags();
  const Piece pc = board_[from];

  Key k = s.key;
  if (ep_capturable(s.ep, us)) k ^= Zobrist::ep_file[file_of(s.ep)];
  s.move = m;
  s.captured = NO_PIECE;
  s.ep = NO_SQUARE;
  s.halfmove++;
  s.plies_from_null++;
  if (us == BLACK) s.fullmove++;

  if (m.is_capture()) {
    Square capsq = to;
    if (m.is_ep()) capsq = us == WHITE ? to - 8 : to + 8;
    s.captured = board_[capsq];
    dirty.remove(s.captured, capsq);
    k ^= Zobrist::psq[s.captured][capsq];
    remove_piece(capsq);
    s.halfmove = 0;
  }

  if (flags == Move::KING_CASTLE || flags == Move::QUEEN_CASTLE) {
    Square rook_from = flags == Move::KING_CASTLE ? from + 3 : from - 4;
    Square rook_to = flags == Move::KING_CASTLE ? from + 1 : from - 1;
    Piece rook = board_[rook_from];
    k ^= Zobrist::psq[rook][rook_from] ^ Zobrist::psq[rook][rook_to];
    dirty.remove(rook, rook_from);
    dirty.add(rook, rook_to);
    move_piece(rook_from, rook_to);
  }

  if (m.is_promotion()) {
    Piece promo = make_piece(us, m.promotion_type());
    dirty.remove(pc, from);
    dirty.add(promo, to);
    remove_piece(from);
    put_piece(promo, to);
    k ^= Zobrist::psq[pc][from] ^ Zobrist::psq[promo][to];
  } else {
    dirty.remove(pc, from);
    dirty.add(pc, to);
    move_piece(from, to);
    k ^= Zobrist::psq[pc][from] ^ Zobrist::psq[pc][to];
  }

  if (type_of(pc) == PAWN) {
    s.halfmove = 0;
    if (flags == Move::DOUBLE_PUSH) s.ep = (from + to) / 2;
  }

  int rights = s.castling & CastlingMask[from] & CastlingMask[to];
  k ^= Zobrist::castling[s.castling] ^ Zobrist::castling[rights];
  s.castling = rights;

  side_ = ~us;
  k ^= Zobrist::side;
  if (ep_capturable(s.ep, side_)) k ^= Zobrist::ep_file[file_of(s.ep)];
  s.key = k;

  update_checkers(s);
  states_.push_back(s);
}

void Position::unmake_move() {
  const Move m = states_.back().move;
  const Piece captured = states_.back().captured;
  states_.pop_back();
  side_ = ~side_;
  const Color us = side_;
  const Square from = m.from(), to = m.to();
  const int flags = m.flags();

  if (m.is_promotion()) {
    remove_piece(to);
    put_piece(make_piece(us, PAWN), from);
  } else {
    move_piece(to, from);
  }
  if (m.is_capture()) {
    Square capsq = to;
    if (m.is_ep()) capsq = us == WHITE ? to - 8 : to + 8;
    put_piece(captured, capsq);
  }
  if (flags == Move::KING_CASTLE) move_piece(from + 1, from + 3);
  else if (flags == Move::QUEEN_CASTLE) move_piece(from - 1, from - 4);
}

void Position::make_null_move() {
  StateInfo s = states_.back();
  s.check_info_ready = false;
  s.pinned_ready = false;
  s.checkers = 0;  // the opponent's king cannot be in check before a null move
  next_dirty_pieces();
  Key k = s.key;
  if (ep_capturable(s.ep, side_)) k ^= Zobrist::ep_file[file_of(s.ep)];
  s.move = Move();
  s.captured = NO_PIECE;
  s.ep = NO_SQUARE;
  s.halfmove++;
  s.plies_from_null = 0;
  if (side_ == BLACK) s.fullmove++;
  side_ = ~side_;
  s.key = k ^ Zobrist::side;
  states_.push_back(s);
}

void Position::unmake_null_move() {
  states_.pop_back();
  side_ = ~side_;
}

bool Position::legal(Move m) const {
  const Color us = side_, them = ~us;
  const Square from = m.from(), to = m.to();
  const Square ksq = king_square(us);

  if (m.is_castle()) return true;  // the path was checked when the move was generated

  if (m.is_ep()) {
    // Take the captured pawn off the board and see whether the king is exposed.
    Square capsq = us == WHITE ? to - 8 : to + 8;
    Bitboard occ = (occ_ ^ square_bb(from) ^ square_bb(capsq)) | square_bb(to);
    return !(attackers_to(ksq, occ) & pieces(them) & ~square_bb(capsq));
  }

  if (from == ksq) return !(attackers_to(to, occ_ ^ square_bb(from)) & pieces(them));

  Bitboard checkers = st().checkers;
  if (checkers) {
    if (more_than_one(checkers)) return false;
    Square checker = lsb(checkers);
    if (!((BetweenBB[ksq][checker] | square_bb(checker)) & square_bb(to))) return false;
  }
  if (pinned() & square_bb(from)) return aligned(from, to, ksq);
  return true;
}

void Position::compute_check_squares(const StateInfo& s) const {
  const Color us = side_, them = ~us;
  const Square ksq = king_square(them);
  s.check_squares[PAWN] = PawnAttacks[them][ksq];
  s.check_squares[KNIGHT] = KnightAttacks[ksq];
  s.check_squares[BISHOP] = bishop_attacks(ksq, occ_);
  s.check_squares[ROOK] = rook_attacks(ksq, occ_);
  s.check_squares[QUEEN] = s.check_squares[BISHOP] | s.check_squares[ROOK];
  s.check_squares[KING] = 0;
  // Our pieces that are the only thing between one of our sliders and the
  // enemy king.
  s.discoverers = 0;
  Bitboard snipers = (rook_attacks(ksq, 0) & pieces(us, ROOK, QUEEN)) | (bishop_attacks(ksq, 0) & pieces(us, BISHOP, QUEEN));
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
  return (s.discoverers & square_bb(from)) && !aligned(from, to, king_square(~side_));
}

bool Position::gives_check_full(Move m) const {
  const Color us = side_, them = ~us;
  const Square from = m.from(), to = m.to();
  const Square ksq = king_square(them);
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

  return (PawnAttacks[them][ksq] & pawns) || (KnightAttacks[ksq] & knights) || (bishop_attacks(ksq, occ) & diag) ||
         (rook_attacks(ksq, occ) & orth);
}

int Position::repetitions() const {
  const int n = int(states_.size());
  const int limit = std::min({st().halfmove, st().plies_from_null, n - 1});
  int count = 0;
  for (int i = 4; i <= limit; i += 2)
    if (states_[n - 1 - i].key == st().key) count++;
  return count;
}

bool Position::insufficient_material() const {
  if (pieces(PAWN) | pieces(ROOK) | pieces(QUEEN)) return false;
  int knights = popcount(pieces(KNIGHT));
  Bitboard bishops = pieces(BISHOP);
  int nb = popcount(bishops);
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
  if (pawn_key_ != compute_pawn_key()) return false;
  if (non_pawn_key_[WHITE] != compute_non_pawn_key(WHITE) || non_pawn_key_[BLACK] != compute_non_pawn_key(BLACK))
    return false;
  if (by_color_[WHITE] & by_color_[BLACK]) return false;
  if ((by_color_[WHITE] | by_color_[BLACK]) != occ_) return false;
  Bitboard types = 0;
  for (int t = 0; t < PIECE_TYPE_NB; t++) {
    if (types & by_type_[t]) return false;
    types |= by_type_[t];
  }
  return types == occ_ && popcount(pieces(WHITE, KING)) == 1 && popcount(pieces(BLACK, KING)) == 1;
}

}  // namespace chess
