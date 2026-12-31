#include "movegen.h"

namespace chess {

namespace {

void add_promotions(MoveList& list, Square from, Square to, bool capture, bool queen_only) {
  const int base = Move::PROMO | (capture ? Move::CAPTURE : 0);
  if (queen_only) {
    list.add(Move(from, to, base + 3));
  } else {
    list.add(Move(from, to, base + 3));
    list.add(Move(from, to, base + 2));
    list.add(Move(from, to, base + 1));
    list.add(Move(from, to, base + 0));
  }
}

template <Color Us, GenType Type>
void generate_pawn_moves(const Position& pos, MoveList& list) {
  constexpr Color Them = ~Us;
  constexpr int Up = Us == WHITE ? 8 : -8;
  constexpr int UpLeft = Us == WHITE ? 7 : -9;
  constexpr int UpRight = Us == WHITE ? 9 : -7;
  constexpr Bitboard PromoRank = Us == WHITE ? RANK_8 : RANK_1;
  constexpr Bitboard DoubleFrom = Us == WHITE ? RANK_3 : RANK_6;  // rank reached by a single push
  constexpr bool queen_only = Type == TACTICAL;

  const Bitboard pawns = pos.pieces(Us, PAWN);
  const Bitboard empty = ~pos.pieces();
  const Bitboard enemy = pos.pieces(Them);

  if constexpr (Type != CAPTURES) {
    const Bitboard single = shift<Up>(pawns) & empty;
    Bitboard promos = single & PromoRank;
    while (promos) {
      const Square to = pop_lsb(promos);
      add_promotions(list, to - Up, to, false, queen_only);
    }
    if constexpr (Type != TACTICAL) {
      Bitboard quiet_push = single & ~PromoRank;
      Bitboard dbl = shift<Up>(single & DoubleFrom) & empty;
      while (quiet_push) {
        const Square to = pop_lsb(quiet_push);
        list.add(Move(to - Up, to, Move::QUIET));
      }
      while (dbl) {
        const Square to = pop_lsb(dbl);
        list.add(Move(to - 2 * Up, to, Move::DOUBLE_PUSH));
      }
    }
  }

  if constexpr (Type != QUIETS) {
    // Bitboard pawn captures: shift all pawns at once instead of iterating every pawn.
    const Bitboard cap_l = shift<UpLeft>(pawns) & enemy;
    const Bitboard cap_r = shift<UpRight>(pawns) & enemy;
    Bitboard cap_l_promo = cap_l & PromoRank;
    Bitboard cap_l_norm = cap_l & ~PromoRank;
    Bitboard cap_r_promo = cap_r & PromoRank;
    Bitboard cap_r_norm = cap_r & ~PromoRank;
    while (cap_l_norm) {
      const Square to = pop_lsb(cap_l_norm);
      list.add(Move(to - UpLeft, to, Move::CAPTURE));
    }
    while (cap_r_norm) {
      const Square to = pop_lsb(cap_r_norm);
      list.add(Move(to - UpRight, to, Move::CAPTURE));
    }
    while (cap_l_promo) {
      const Square to = pop_lsb(cap_l_promo);
      add_promotions(list, to - UpLeft, to, true, queen_only);
    }
    while (cap_r_promo) {
      const Square to = pop_lsb(cap_r_promo);
      add_promotions(list, to - UpRight, to, true, queen_only);
    }
    const Square ep = pos.ep_square();
    if (ep != NO_SQUARE) {
      Bitboard ep_pawns = PawnAttacks[Them][ep] & pawns;
      while (ep_pawns) list.add(Move(pop_lsb(ep_pawns), ep, Move::EP));
    }
  }
}

template <GenType Type, PieceType Pt>
inline void generate_piece_type(const Position& pos, MoveList& list, Color us, Bitboard occ, Bitboard enemy,
                                Bitboard targets_mask) {
  Bitboard from_bb = pos.pieces(us, Pt);
  while (from_bb) {
    const Square from = pop_lsb(from_bb);
    Bitboard targets;
    if constexpr (Pt == KNIGHT) targets = KnightAttacks[from] & targets_mask;
    else if constexpr (Pt == BISHOP) targets = bishop_attacks(from, occ) & targets_mask;
    else if constexpr (Pt == ROOK) targets = rook_attacks(from, occ) & targets_mask;
    else targets = (bishop_attacks(from, occ) | rook_attacks(from, occ)) & targets_mask;
    while (targets) {
      const Square to = pop_lsb(targets);
      if constexpr (Type == QUIETS) list.add(Move(from, to, Move::QUIET));
      else if constexpr (Type == CAPTURES || Type == TACTICAL) list.add(Move(from, to, Move::CAPTURE));
      else list.add(Move(from, to, (enemy & square_bb(to)) ? Move::CAPTURE : Move::QUIET));
    }
  }
}

template <GenType Type>
void generate_piece_moves(const Position& pos, MoveList& list, Color us) {
  const Bitboard occ = pos.pieces();
  const Bitboard enemy = pos.pieces(~us);
  const Bitboard targets_mask = Type == ALL ? ~pos.pieces(us) : Type == QUIETS ? ~occ : enemy;
  generate_piece_type<Type, KNIGHT>(pos, list, us, occ, enemy, targets_mask);
  generate_piece_type<Type, BISHOP>(pos, list, us, occ, enemy, targets_mask);
  generate_piece_type<Type, ROOK>(pos, list, us, occ, enemy, targets_mask);
  generate_piece_type<Type, QUEEN>(pos, list, us, occ, enemy, targets_mask);
  const Square kfrom = pos.king_square(us);
  Bitboard ktargets = KingAttacks[kfrom] & targets_mask;
  while (ktargets) {
    const Square to = pop_lsb(ktargets);
    if constexpr (Type == QUIETS) list.add(Move(kfrom, to, Move::QUIET));
    else if constexpr (Type == CAPTURES || Type == TACTICAL) list.add(Move(kfrom, to, Move::CAPTURE));
    else list.add(Move(kfrom, to, (enemy & square_bb(to)) ? Move::CAPTURE : Move::QUIET));
  }
}

void generate_castling(const Position& pos, MoveList& list, Color us) {
  if (pos.in_check()) return;
  const int rights = pos.castling_rights();
  const bool kingside = rights & (us == WHITE ? WHITE_OO : BLACK_OO);
  const bool queenside = rights & (us == WHITE ? WHITE_OOO : BLACK_OOO);
  if (!kingside && !queenside) return;
  const Square king = relative_square(us, 4);
  const Bitboard occ = pos.pieces();
  const Color them = ~us;

  if (kingside && !(occ & (square_bb(king + 1) | square_bb(king + 2))) &&
      !pos.is_attacked(king + 1, them) && !pos.is_attacked(king + 2, them))
    list.add(Move(king, king + 2, Move::KING_CASTLE));
  if (queenside && !(occ & (square_bb(king - 1) | square_bb(king - 2) | square_bb(king - 3))) &&
      !pos.is_attacked(king - 1, them) && !pos.is_attacked(king - 2, them))
    list.add(Move(king, king - 2, Move::QUEEN_CASTLE));
}

template <Color Us>
void generate_quiet_checks_color(const Position& pos, MoveList& list, bool include_push_promos) {
  constexpr Color Them = ~Us;
  constexpr int Up = Us == WHITE ? 8 : -8;
  constexpr Bitboard PromoRank = Us == WHITE ? RANK_8 : RANK_1;
  constexpr Bitboard DoubleFrom = Us == WHITE ? RANK_3 : RANK_6;

  const Bitboard occ = pos.pieces();
  const Bitboard empty = ~occ;
  const Square eks = pos.king_square(Them);
  const Bitboard disc = pos.discoverers();

  // 1. Pawns: push promotions (if requested), direct pawn checks, and discovered pawn checks.
  const Bitboard pawns = pos.pieces(Us, PAWN);
  const Bitboard single = shift<Up>(pawns) & empty;
  if (include_push_promos) {
    Bitboard promos = single & PromoRank;
    while (promos) {
      const Square to = pop_lsb(promos);
      add_promotions(list, to - Up, to, false, false);
    }
  }
  const Bitboard single_quiet = single & ~PromoRank;
  const Bitboard dbl = shift<Up>(single & DoubleFrom) & empty;
  const Bitboard pawn_cs = pos.check_squares(PAWN);
  Bitboard s_checks = single_quiet & pawn_cs;
  Bitboard d_checks = dbl & pawn_cs;
  const Bitboard disc_pawns = pawns & disc & ~file_bb(eks);
  if (disc_pawns) {
    const Bitboard ds = shift<Up>(disc_pawns) & empty;
    s_checks |= ds & ~PromoRank;
    d_checks |= shift<Up>(ds & DoubleFrom) & empty;
  }
  while (s_checks) {
    const Square to = pop_lsb(s_checks);
    list.add(Move(to - Up, to, Move::QUIET));
  }
  while (d_checks) {
    const Square to = pop_lsb(d_checks);
    list.add(Move(to - 2 * Up, to, Move::DOUBLE_PUSH));
  }

  // 2. Non-pawn pieces: direct checks for non-discoverers, all off-line quiets for discoverers.
  auto gen_piece = [&]<PieceType Pt>() {
    const Bitboard cs = pos.check_squares(Pt) & empty;
    if (cs) {
      Bitboard b = pos.pieces(Us, Pt) & ~disc;
      while (b) {
        const Square from = pop_lsb(b);
        Bitboard targets;
        if constexpr (Pt == KNIGHT) targets = KnightAttacks[from] & cs;
        else if constexpr (Pt == BISHOP) targets = bishop_attacks(from, occ) & cs;
        else if constexpr (Pt == ROOK) targets = rook_attacks(from, occ) & cs;
        else targets = (bishop_attacks(from, occ) | rook_attacks(from, occ)) & cs;
        while (targets) list.add(Move(from, pop_lsb(targets), Move::QUIET));
      }
    }
    Bitboard db = pos.pieces(Us, Pt) & disc;
    while (db) {
      const Square from = pop_lsb(db);
      const Bitboard mask = empty & ~LineBB[from][eks];
      Bitboard targets;
      if constexpr (Pt == KNIGHT) targets = KnightAttacks[from] & mask;
      else if constexpr (Pt == BISHOP) targets = bishop_attacks(from, occ) & mask;
      else if constexpr (Pt == ROOK) targets = rook_attacks(from, occ) & mask;
      else targets = (bishop_attacks(from, occ) | rook_attacks(from, occ)) & mask;
      while (targets) list.add(Move(from, pop_lsb(targets), Move::QUIET));
    }
  };
  gen_piece.template operator()<KNIGHT>();
  gen_piece.template operator()<BISHOP>();
  gen_piece.template operator()<ROOK>();
  gen_piece.template operator()<QUEEN>();

  // 3. King discovered checks.
  const Square kfrom = pos.king_square(Us);
  if (disc & square_bb(kfrom)) {
    Bitboard targets = KingAttacks[kfrom] & empty & ~LineBB[kfrom][eks];
    while (targets) list.add(Move(kfrom, pop_lsb(targets), Move::QUIET));
  }

  // 4. Castling checks (rare: only test if castling rights remain).
  if (pos.castling_rights() && !pos.in_check()) {
    MoveList castles;
    generate_castling(pos, castles, Us);
    for (Move m : castles)
      if (pos.gives_check_full(m)) list.add(m);
  }
}

}  // namespace

template <GenType Type>
void generate(const Position& pos, MoveList& list) {
  const Color us = pos.side_to_move();
  if (us == WHITE) generate_pawn_moves<WHITE, Type>(pos, list);
  else generate_pawn_moves<BLACK, Type>(pos, list);
  generate_piece_moves<Type>(pos, list, us);
  if constexpr (Type == ALL || Type == QUIETS) generate_castling(pos, list, us);
}

void generate_quiet_checks(const Position& pos, MoveList& list, bool include_push_promos) {
  if (pos.side_to_move() == WHITE) generate_quiet_checks_color<WHITE>(pos, list, include_push_promos);
  else generate_quiet_checks_color<BLACK>(pos, list, include_push_promos);
}

template void generate<ALL>(const Position&, MoveList&);
template void generate<CAPTURES>(const Position&, MoveList&);
template void generate<QUIETS>(const Position&, MoveList&);
template void generate<TACTICAL>(const Position&, MoveList&);

void generate_pseudo_legal(const Position& pos, MoveList& list, bool tactical) {
  if (tactical) generate<TACTICAL>(pos, list);
  else generate<ALL>(pos, list);
}

bool pseudo_legal(const Position& pos, Move m) {
  const Square from = m.from(), to = m.to();
  const Piece pc = pos.piece_on(from);
  if (!m || pc == NO_PIECE || color_of(pc) != pos.side_to_move()) return false;
  if (type_of(pc) == PAWN || m.is_castle()) {
    // Fiddly special cases (pushes, en passant, promotions, castling): ask
    // the generator, for that kind of move only.
    MoveList list;
    if (m.is_castle()) generate_castling(pos, list, pos.side_to_move());
    else if (pos.side_to_move() == WHITE) generate_pawn_moves<WHITE, ALL>(pos, list);
    else generate_pawn_moves<BLACK, ALL>(pos, list);
    for (Move x : list)
      if (x == m) return true;
    return false;
  }
  const int flags = pos.piece_on(to) == NO_PIECE ? Move::QUIET : Move::CAPTURE;
  return m.flags() == flags && (attacks_bb(type_of(pc), from, pos.pieces()) & ~pos.pieces(pos.side_to_move()) & square_bb(to));
}

void generate_legal(const Position& pos, MoveList& list) {
  MoveList pseudo;
  generate_pseudo_legal(pos, pseudo);
  for (Move m : pseudo)
    if (pos.legal(m)) list.add(m);
}

Move parse_uci_move(const Position& pos, const std::string& text) {
  MoveList list;
  generate_legal(pos, list);
  for (Move m : list)
    if (m.uci() == text) return m;
  return Move();
}

std::uint64_t perft(Position& pos, int depth) {
  if (depth == 0) return 1;
  MoveList list;
  generate_legal(pos, list);
  if (depth == 1) return list.size();
  std::uint64_t nodes = 0;
  for (Move m : list) {
    pos.make_move(m);
    nodes += perft(pos, depth - 1);
    pos.unmake_move();
  }
  return nodes;
}

}  // namespace chess
