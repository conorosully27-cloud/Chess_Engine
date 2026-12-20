// Staged move generation tests: the capture and quiet generators split the
// full one exactly, pseudo_legal agrees with the generator on every possible
// move, and MovePicker hands out every move once, in score_moves' order.
#include <algorithm>
#include <cstdio>
#include <random>
#include <vector>

#include "movepick.h"
#include "test_util.h"

using namespace chess;

namespace {

const char* FENS[] = {
    START_FEN,
    "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
    "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
    "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
    "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
    "4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 2",
    "n1n5/PPPk4/8/8/8/8/4Kppp/5N1N b - - 0 1",
};

// Positions from random games from each FEN.
std::vector<Position> sample_positions() {
  std::mt19937_64 rng(77);
  std::vector<Position> out;
  for (const char* fen : FENS) {
    for (int game = 0; game < 20; game++) {
      Position pos(fen);
      for (int ply = 0; ply < 60; ply++) {
        MoveList list;
        generate_legal(pos, list);
        if (list.size() == 0) break;
        pos.make_move(list[rng() % list.size()]);
        if (ply % 3 == 0) out.emplace_back(pos.fen());
      }
    }
  }
  return out;
}

std::vector<Move> to_vector(const MoveList& list) { return {list.begin(), list.end()}; }

void test_generators(const std::vector<Position>& positions) {
  long moves = 0;
  for (const Position& pos : positions) {
    MoveList all, captures, quiets;
    generate<ALL>(pos, all);
    generate<CAPTURES>(pos, captures);
    generate<QUIETS>(pos, quiets);
    std::vector<Move> want_captures, want_quiets;
    for (Move m : all) (m.is_capture() ? want_captures : want_quiets).push_back(m);
    if (to_vector(captures) != want_captures || to_vector(quiets) != want_quiets) {
      std::printf("capture/quiet split differs from the full list: %s\n", pos.fen().c_str());
      CHECK(false);
      return;
    }
    moves += all.size();
    // Every 16-bit move, against membership of the full list (in a quarter
    // of the positions, to keep the test quick).
    if ((&pos - positions.data()) % 4) continue;
    for (int raw = 0; raw < 65536; raw++) {
      const Move m = Move::from_raw(std::uint16_t(raw));
      const bool in_list = std::find(all.begin(), all.end(), m) != all.end();
      if (pseudo_legal(pos, m) != in_list) {
        std::printf("pseudo_legal(%s) = %d, generated: %d: %s\n", m.uci().c_str(), !in_list, in_list,
                    pos.fen().c_str());
        CHECK(false);
        return;
      }
    }
  }
  std::printf("generators: %zu positions, %ld moves\n", positions.size(), moves);
}

void test_picker(const std::vector<Position>& positions) {
  std::mt19937_64 rng(99);
  static HistoryTable history;
  long picked = 0;
  for (const Position& pos : positions) {
    MoveList all;
    generate<ALL>(pos, all);
    for (int trial = 0; trial < 4; trial++) {
      for (auto& table : history)
        for (auto& row : table)
          for (std::int16_t& h : row) h = std::int16_t(int(rng() % 2001) - 1000);
      const Bitboard threats = trial < 2 ? 0 : rng() & rng();  // threat buckets, random
      // Hash move and killers: real moves, or junk that may not be legal here.
      const auto any_move = [&] {
        return rng() % 4 == 0 || all.size() == 0 ? Move::from_raw(std::uint16_t(rng())) : all[rng() % all.size()];
      };
      const Move tt_move = trial == 0 ? Move() : any_move();
      const Move killer1 = any_move(), killer2 = any_move();

      int scores[MoveList::MAX_MOVES];
      score_moves(pos, all, scores, tt_move, killer1, killer2, history, nullptr, nullptr, nullptr, nullptr, threats);
      std::vector<Move> got;
      MovePicker picker(pos, tt_move, killer1, killer2, history, nullptr, nullptr, nullptr, nullptr, nullptr, threats);
      while (const Move m = picker.next()) got.push_back(m);

      // The same moves, once each...
      std::vector<Move> a = to_vector(all), b = got;
      const auto by_raw = [](Move x, Move y) { return x.raw() < y.raw(); };
      std::sort(a.begin(), a.end(), by_raw);
      std::sort(b.begin(), b.end(), by_raw);
      if (a != b) {
        std::printf("picker gave %zu moves, generator %d: %s\n", got.size(), all.size(), pos.fen().c_str());
        CHECK(false);
        return;
      }
      // ...best first by score_moves' scores.
      for (std::size_t i = 1; i < got.size(); i++) {
        const auto score_of = [&](Move m) { return scores[std::find(all.begin(), all.end(), m) - all.begin()]; };
        if (score_of(got[i]) > score_of(got[i - 1])) {
          std::printf("picker order: %s (%d) after %s (%d): %s\n", got[i].uci().c_str(), score_of(got[i]),
                      got[i - 1].uci().c_str(), score_of(got[i - 1]), pos.fen().c_str());
          CHECK(false);
          return;
        }
      }
      picked += long(got.size());
    }
  }
  std::printf("picker: %ld moves checked\n", picked);
}

void test_quiet_checks_and_skip_quiets(const std::vector<Position>& positions) {
  // Include extra positions with castling checks, discovered checks, and push promotions.
  std::vector<Position> all_pos = positions;
  all_pos.emplace_back("4k2r/8/8/8/8/8/8/R3K2R w KQ - 0 1");          // O-O-O check / O-O check
  all_pos.emplace_back("4k3/3P4/8/8/8/8/8/4K3 w - - 0 1");            // push promo + check
  all_pos.emplace_back("4k3/8/8/8/2B5/8/4R3/4K3 w - - 0 1");          // slider check
  all_pos.emplace_back("4k3/8/8/4N3/8/8/4R3/4K3 w - - 0 1");          // knight discovered check
  all_pos.emplace_back("4k3/8/8/4P3/8/8/4R3/4K3 w - - 0 1");          // pawn on same file as enemy king (not disc)
  all_pos.emplace_back("7k/8/8/4P3/3B4/8/8/4K3 w - - 0 1");           // pawn push discovers bishop check
  all_pos.emplace_back("r3k2r/8/8/8/8/8/8/3RK3 b kq - 0 1");          // black castling check

  static HistoryTable history;
  long checked = 0;
  for (const Position& pos : all_pos) {
    for (bool include_promos : {false, true}) {
      MoveList quiets, got;
      generate<QUIETS>(pos, quiets);
      generate_quiet_checks(pos, got, include_promos);

      std::vector<Move> want;
      for (Move m : quiets) {
        if (m.is_promotion()) {
          if (include_promos) want.push_back(m);
        } else if (pos.gives_check(m)) {
          want.push_back(m);
        }
      }
      std::vector<Move> a = want, b = to_vector(got);
      const auto by_raw = [](Move x, Move y) { return x.raw() < y.raw(); };
      std::sort(a.begin(), a.end(), by_raw);
      std::sort(b.begin(), b.end(), by_raw);
      // Verify no duplicates and exact set equality.
      if (a != b) {
        std::printf("generate_quiet_checks(promos=%d) mismatch (want %zu, got %zu): %s\n", int(include_promos),
                    a.size(), b.size(), pos.fen().c_str());
        CHECK(false);
        return;
      }
      checked += long(a.size());
    }

    // Also verify MovePicker with skip_quiets() called after 1st move still emits
    // every legal capture, promotion, and quiet check (never drops quiet checks).
    MoveList all;
    generate<ALL>(pos, all);
    std::vector<Move> must_see;
    for (Move m : all) {
      if (m.is_capture() || m.is_promotion() || pos.gives_check(m)) must_see.push_back(m);
    }
    MovePicker picker(pos, Move(), Move(), Move(), history);
    std::vector<Move> seen;
    int step = 0;
    while (const Move m = picker.next()) {
      seen.push_back(m);
      if (++step == 1) picker.skip_quiets();
    }
    for (Move m : must_see) {
      if (std::find(seen.begin(), seen.end(), m) == seen.end()) {
        std::printf("MovePicker::skip_quiets() dropped forcing/checking move %s: %s\n", m.uci().c_str(),
                    pos.fen().c_str());
        CHECK(false);
        return;
      }
    }
  }
  std::printf("quiet checks & skip_quiets: %zu positions, %ld checks verified\n", all_pos.size(), checked);
}

void test_capture_history_see_threshold() {
  static HistoryTable history{};
  static CaptureHistory capt{};
  // White Bf4xBe5 (defended by d6 pawn) has SEE == 0; Ra1xBa6 (defended by b7 pawn) has SEE == -175.
  Position pos("4k3/1p6/b2p4/4b3/5B2/8/8/R3K3 w - - 0 1");
  Move rxa6, bxe5;
  MoveList all;
  generate<ALL>(pos, all);
  for (Move m : all) {
    if (m.uci() == "a1a6") rxa6 = m;
    if (m.uci() == "f4e5") bxe5 = m;
  }
  CHECK(rxa6 && bxe5);
  CHECK(pos.see_ge(bxe5, 0) && !pos.see_ge(bxe5, 1));       // SEE == 0
  CHECK(pos.see_ge(rxa6, -175) && !pos.see_ge(rxa6, -174)); // SEE == -175

  const auto pos_in_picker = [&](Move target) {
    MovePicker picker(pos, Move(), Move(), Move(), history, nullptr, nullptr, &capt, nullptr, nullptr, 0, nullptr, 0,
                      false, 128, 20);
    int idx = 0;
    while (const Move m = picker.next()) {
      if (m == target) return idx;
      idx++;
    }
    return -1;
  };
  const int quiet_count = [&] {
    MoveList q;
    generate<QUIETS>(pos, q);
    return q.size();
  }();

  // Neutral history (ch = 0): Bxe5 (SEE 0) is GOOD (before quiets), Rxa6 (SEE -175) is BAD (after quiets).
  CHECK(pos_in_picker(bxe5) == 0);
  CHECK(pos_in_picker(rxa6) >= quiet_count + 1);

  // Strongly negative history on Bxe5 (ch = -3000 -> see_thresh = -20 - (-23) = +3): demotes Bxe5 after quiets.
  capt[W_BISHOP][bxe5.to()][BISHOP] = -3000;
  CHECK(pos_in_picker(bxe5) >= quiet_count);

  // Strongly positive history on Rxa6 (ch = +20000 -> see_thresh = -20 - 156 = -176): promotes Rxa6 before quiets.
  capt[W_ROOK][rxa6.to()][BISHOP] = 20000;
  CHECK(pos_in_picker(rxa6) == 0);

  std::printf("capture-history SEE threshold: ok\n");
}

}  // namespace

int main() {
  init_all();
  const std::vector<Position> positions = sample_positions();
  test_generators(positions);
  test_picker(positions);
  test_quiet_checks_and_skip_quiets(positions);
  test_capture_history_see_threshold();
  std::printf(g_failures ? "%d FAILED\n" : "all move picker tests pass\n", g_failures);
  return g_failures ? 1 : 0;
}
