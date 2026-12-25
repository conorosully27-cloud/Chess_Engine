// Search tests: time allocation, the evaluation against Engine 1.6's, and
// that the search finds mates and simple tactics.
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "evaluate.h"
#include "search.h"
#include "test_util.h"

using namespace chess;

namespace {

void test_time_allocation() {
  SearchLimits l;
  TimeBudget b = allocate_time(l, WHITE, 50);
  CHECK(b.soft_ms == -1 && b.hard_ms == -1);  // no limits: think until told to stop

  l.movetime = 1000;
  b = allocate_time(l, WHITE, 50);
  CHECK_EQ(b.hard_ms, 950);
  CHECK_EQ(b.soft_ms, 475);  // no new depth past half the time

  l = SearchLimits();
  l.infinite = true;
  l.wtime = 1000;
  b = allocate_time(l, WHITE, 50);
  CHECK(b.hard_ms == -1);

  // Clock games: a fraction of the remaining time, never most of it.
  l = SearchLimits();
  l.wtime = 60000;
  l.btime = 1000;
  l.winc = 1000;
  b = allocate_time(l, WHITE, 50);
  CHECK(b.soft_ms > 1000 && b.soft_ms < 5000);
  CHECK(b.hard_ms >= b.soft_ms && b.hard_ms <= 60000 * 3 / 4);
  b = allocate_time(l, BLACK, 50);  // black's clock: 1 s, no increment
  CHECK(b.soft_ms >= 1 && b.hard_ms <= 1000);

  // Last move before the time control may use more, but keeps a reserve.
  l = SearchLimits();
  l.wtime = 10000;
  l.movestogo = 1;
  b = allocate_time(l, WHITE, 50);
  CHECK(b.soft_ms >= 4000 && b.hard_ms <= 7500);

  // Almost out of time: still a positive budget below the clock.
  l = SearchLimits();
  l.wtime = 30;
  b = allocate_time(l, WHITE, 50);
  CHECK(b.soft_ms >= 1 && b.hard_ms >= 1 && b.hard_ms <= 30);
}

// Plays out the clock of a long game at fastchess's 8+0.08: even if every
// move takes the full hard limit plus 30 ms of lag, the clock must never run
// out, and with typical use (1.5x the plan) it should settle well clear of zero.
void test_clock_never_runs_out() {
  for (bool worst_case : {true, false}) {
    std::int64_t clock = 8000, lowest = clock;
    for (int move = 0; move < 300; move++) {
      SearchLimits l;
      l.wtime = int(clock);
      l.winc = 80;
      TimeBudget b = allocate_time(l, WHITE, 50);
      std::int64_t used = worst_case ? b.hard_ms + 30 : std::min(b.hard_ms, b.soft_ms * 3 / 2);
      clock = clock - used + 80;
      lowest = std::min(lowest, clock);
    }
    std::printf("8+0.08 clock simulation (%s): lowest %lld ms\n", worst_case ? "worst case" : "typical",
                (long long)lowest);
    CHECK(lowest > 50);
    if (!worst_case) CHECK(lowest > 200);
  }
}

// Scores recorded from Engine 1.6's evaluate() on positions from random
// games: the port must match them exactly.
void test_eval_matches_engine1(const char* path) {
  std::ifstream in(path);
  CHECK(in.good());
  std::string line;
  int n = 0, wrong = 0;
  while (std::getline(in, line)) {
    const auto tab = line.find('\t');
    if (tab == std::string::npos) continue;
    Position pos;
    CHECK(pos.set(line.substr(0, tab)));
    const int expected = std::stoi(line.substr(tab + 1));
    n++;
    if (evaluate(pos) != expected) {
      if (wrong++ < 5) std::printf("eval %d, expected %d: %s\n", evaluate(pos), expected, line.c_str());
    }
  }
  CHECK(n >= 400);
  CHECK_EQ(wrong, 0);
  std::printf("evaluation matches Engine 1.6 on %d positions\n", n);
}

void test_eval_symmetry() {
  // Mirroring the board and swapping colors must give the same score.
  const char* pairs[][2] = {
      {"r1bqkb1r/pppp1ppp/2n2n2/4p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 4 4",
       "rnbqk2r/pppp1ppp/5n2/2b1p3/4P3/2N2N2/PPPP1PPP/R1BQKB1R b KQkq - 4 4"},
      {"8/5pk1/6p1/7p/7P/6P1/5PK1/8 w - - 0 1", "8/5pk1/6p1/7p/7P/6P1/5PK1/8 b - - 0 1"},
  };
  for (auto& p : pairs) {
    Position a(p[0]), b(p[1]);
    CHECK_EQ(evaluate(a), evaluate(b));
  }
}

Move best_at_depth(const char* fen, int depth, int* score = nullptr) {
  TranspositionTable tt(16);
  SearchWorker worker(tt);
  Position pos(fen);
  SearchLimits limits;
  limits.depth = depth;
  SearchResult r = worker.search(pos, limits, TimeBudget());
  CHECK(pos.fen() == Position(fen).fen());  // the search leaves the position as it was
  if (score) *score = r.score;
  return r.best;
}

void test_search_finds_mates_and_tactics() {
  int score = 0;
  // Back-rank mate in one.
  CHECK(best_at_depth("6k1/5ppp/8/8/8/8/5PPP/3R2K1 w - - 0 1", 4, &score).uci() == "d1d8");
  CHECK_EQ(score, MATE - 1);
  // Mate in two with king and rook (Kb6 or similar, then Rh8#): 3 plies.
  best_at_depth("k7/8/2K5/8/8/8/8/7R w - - 0 1", 6, &score);
  CHECK_EQ(score, MATE - 3);
  // Checkmated: no move, mate score.
  CHECK(!best_at_depth("3R2k1/5ppp/8/8/8/8/5PPP/6K1 b - - 0 1", 3, &score));
  CHECK_EQ(score, -MATE);
  // Stalemated: no move, draw score.
  CHECK(!best_at_depth("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1", 3, &score));
  CHECK_EQ(score, 0);
  // Win a hanging queen.
  CHECK(best_at_depth("4k3/8/8/3q4/8/8/3R4/4K3 w - - 0 1", 5).uci() == "d2d5");
  // Knight fork of king and queen.
  CHECK(best_at_depth("q3k3/8/8/3N4/8/8/8/4K3 w - - 0 1", 5).uci() == "d5c7");
  // Checkmate on the 100th half-move beats the fifty-move draw rule.
  CHECK(best_at_depth("6k1/5ppp/8/8/8/8/5PPP/3R2K1 w - - 99 60", 4, &score).uci() == "d1d8");
  CHECK_EQ(score, MATE - 1);
}

// MultiPV: the asked number of different moves, best first, the top one the
// move a normal search finds.
void test_multipv() {
  const auto run = [](const char* fen, int multipv, int depth, std::vector<std::string>& last) {
    // Each search starts from scratch. This test runs without a network, and
    // the hand-written evaluation's lazy shortcut uses a full evaluation only
    // when one is already in the thread's eval cache, so an earlier search
    // could otherwise change this one's node count.
    clear_eval_cache();
    TranspositionTable tt(16);
    SearchWorker worker(tt);
    worker.new_game();  // also clears the global eval cache, so each run starts alike
    Position pos(fen);
    SearchLimits limits;
    limits.depth = depth;
    limits.multipv = multipv;
    std::vector<std::string> infos;
    const SearchResult r = worker.search(pos, limits, TimeBudget(), nullptr,
                                         [&](const std::string& line) { infos.push_back(line); });
    CHECK(pos.fen() == Position(fen).fen());
    last.assign(infos.end() - std::min<std::ptrdiff_t>(multipv, std::ssize(infos)), infos.end());
    return r;
  };
  const auto after = [](const std::string& line, const std::string& key) {
    const std::size_t at = line.find(" " + key + " ");
    CHECK(at != std::string::npos);
    const std::size_t from = at + key.size() + 2;
    return line.substr(from, line.find(' ', from) - from);
  };
  const char* const fens[] = {START_FEN, "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
                              "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1"};
  for (const char* fen : fens) {
    std::vector<std::string> lines;
    const SearchResult r = run(fen, 5, 9, lines);
    CHECK_EQ(int(lines.size()), 5);
    std::vector<std::string> moves;
    int previous = INF;
    for (std::size_t i = 0; i < lines.size(); i++) {
      CHECK(after(lines[i], "depth") == "9");
      CHECK(after(lines[i], "multipv") == std::to_string(i + 1));
      const std::string move = after(lines[i], "pv");
      CHECK(std::find(moves.begin(), moves.end(), move) == moves.end());
      moves.push_back(move);
      const int score = std::stoi(after(lines[i], "cp"));
      CHECK(score <= previous);
      previous = score;
    }
    CHECK(moves[0] == r.best.uci());
  }
  // The mate comes first, and the other lines are still found.
  std::vector<std::string> lines;
  CHECK(run("6k1/5ppp/8/8/8/8/5PPP/3R2K1 w - - 0 1", 3, 6, lines).best.uci() == "d1d8");
  CHECK(after(lines[0], "mate") == "1");
  CHECK(after(lines[1], "multipv") == "2");
  // Fewer legal moves than lines: one line for each (Ka7 or Kb8's only moves).
  const SearchResult few = run("k7/8/2K5/8/8/8/8/7R b - - 0 1", 5, 6, lines);
  CHECK(bool(few.best));
  // A single line is the normal search, node for node.
  std::vector<std::string> one;
  CHECK_EQ(run(START_FEN, 1, 9, one).nodes, run(START_FEN, 0, 9, one).nodes);
}

}  // namespace

int main(int argc, char** argv) {
  init_all();
  test_time_allocation();
  test_clock_never_runs_out();
  test_eval_matches_engine1(argc > 1 ? argv[1] : "eval_reference.tsv");
  test_eval_symmetry();
  test_search_finds_mates_and_tactics();
  test_multipv();
  std::printf(g_failures ? "%d FAILED\n" : "all search tests pass\n", g_failures);
  return g_failures ? 1 : 0;
}
