// The search, ported from Engine 1.6 (engine-1/src/engine/search.js):
// iterative deepening negamax alpha-beta with aspiration windows, principal
// variation search, quiescence, a transposition table, null-move pruning,
// reverse futility, futility and late move pruning, late move reductions,
// and killer/history move ordering (movepick.h).
//
// It runs on its own thread so the UCI loop keeps answering while it thinks.
#pragma once

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "movegen.h"
#include "movepick.h"
#include "position.h"
#include "tt.h"

namespace chess {

constexpr int MATE = 30000;  // mate now; mate in n plies scores MATE - n
constexpr int INF = 32000;
constexpr int MAX_PLY = 100;
inline bool is_mate_score(int s) { return std::abs(s) >= MATE - MAX_PLY; }
// A tablebase win n plies from the root scores TB_WIN - n: above every
// evaluation, below every mate.
constexpr int TB_WIN = MATE - 2 * MAX_PLY;
// Continuation correction history (search.cpp): a fourth correction table.
constexpr bool CORR_CONT_ON = true;  // alone flat on 4.0 and 5.2; in the second bumper build

// What "go" asked for. -1 means "not given".
struct SearchLimits {
  int wtime = -1, btime = -1;
  int winc = 0, binc = 0;
  int movestogo = 0;
  int movetime = -1;
  int depth = 0;
  std::uint64_t nodes = 0;
  std::uint64_t soft_nodes = 0;  // stop after finishing an iteration at or past this node count
  bool infinite = false;
  int multipv = 1;  // how many best moves to report, each with its line (analysis)
};

// How long to think, in milliseconds. soft: don't start another iteration
// after this; hard: abort the search. -1 means no limit.
struct TimeBudget {
  std::int64_t soft_ms = -1;
  std::int64_t hard_ms = -1;
  std::int64_t hard_cap_ms = -1;  // the most hard_ms may be stretched to (search.cpp, TM_FAIL_LOW_PCT)
  bool adaptive = false;  // a share of a clock: the search may stop before or after soft_ms
  // Measured from when "go" arrived, not when the search thread got going.
  std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
};

// men: pawns and pieces on the board, for the time-by-material scale (0 = unknown).
TimeBudget allocate_time(const SearchLimits& limits, Color us, int move_overhead_ms, int men = 0);

// Rebuilds the tables made from tunable parameters (src/tune.h); call
// after changing one.
void search_params_changed();

struct SearchResult {
  Move best;
  int score = 0;
  int depth = 0;
  std::uint64_t nodes = 0;
  std::vector<Move> pv;
};

// One search: the tree walk and its tables. Usable directly (tests, bench)
// or through Searcher (UCI, threaded).
class SearchWorker {
 public:
  explicit SearchWorker(TranspositionTable& tt) : tt_(tt) {}

  // Searches pos (left unchanged) within the limits. stop is polled and may
  // be set from another thread. on_info gets a UCI "info" line per depth.
  SearchResult search(Position& pos, const SearchLimits& limits, const TimeBudget& budget,
                      const std::atomic<bool>* stop = nullptr,
                      const std::function<void(const std::string&)>& on_info = nullptr);

  void new_game();  // clears history; the caller clears the TT

  // Nodes searched so far in the current search; safe to read from another
  // thread while it runs.
  std::uint64_t nodes() const { return nodes_.load(std::memory_order_relaxed); }
  // With helper threads (Searcher): the nodes of every thread, for the
  // "info" lines. Unset: this worker's own.
  std::function<std::uint64_t()> total_nodes;

 private:
  // `excluded`: a move to leave out (the singular extension's test search).
  // cut_node: a null-window node expected to fail high (its parent expects
  // every move here to be refuted quickly), as opposed to a PV or all node.
  int negamax(int depth, int alpha, int beta, int ply, bool cut_node, bool after_null, Move excluded = Move());
  // qply: how many quiescence plies deep this node is (0 at the first).
  int quiesce(int alpha, int beta, int ply, int qply = 0);
  // One depth at the root: from depth 5, in an aspiration window around the
  // last score, widened until the score fits (or the search is stopped).
  int search_root(int depth, int previous, int before_previous);
  // search() for limits.multipv > 1: `count` best moves, best first.
  SearchResult search_multipv(const SearchLimits& limits, const TimeBudget& budget, int count,
                              const std::function<void(const std::string&)>& on_info);
  void update_pv(int ply, Move m);
  void check_limits();
  std::int64_t elapsed_ms() const;
  // A UCI "info" line for a depth; elapsed < 0 reads the clock.
  // multipv > 0 numbers the line (UCI "multipv").
  std::string info_line(int depth, int score, bool lowerbound, const std::vector<Move>& pv,
                        std::int64_t elapsed = -1, int multipv = 0) const;

  TranspositionTable& tt_;
  Position* pos_ = nullptr;
  Move killers_[MAX_PLY][2] = {};
  // Countermoves (COUNTER_MOVE): by the opponent's last move (piece * 64 +
  // to), the quiet move that last caused a beta cutoff in reply to it.
  Move counter_moves_[CONT_INDEX] = {};
  HistoryTable history_ = {};  // src/movepick.h: [threat bucket][colour * 64 + from][to]
  CaptureHistory capt_history_ = {};  // src/movepick.h
  // Continuation history (src/movepick.h), indexed [earlier move][this move]
  // by piece * 64 + to; used for the move one ply earlier (the opponent's)
  // and two plies earlier (our own).
  // With CONT_CAPT_SPLIT (search.cpp) there are two such tables: one for
  // rows after a quiet earlier move and one for rows after a capture.
  std::vector<std::int16_t> cont_history_ =
      std::vector<std::int16_t>((cont_capt_split_alloc() ? 2 : 1) * CONT_INDEX * CONT_INDEX);
  // Pawn history: quiet-move history by pawn structure, [pawn key slot][piece * 64 + to].
  static constexpr int PAWN_HIST_SIZE = 1024;
  std::vector<std::int16_t> pawn_history_ =
      std::vector<std::int16_t>(pawn_hist_alloc() ? PAWN_HIST_SIZE * CONT_INDEX : 0);
  // Low-ply history: quiet-move history for the first LOW_PLY_N plies from
  // the root, [ply][piece * 64 + to], cleared at the start of each search.
  static constexpr int LOW_PLY_N = 5;
  std::int16_t low_ply_history_[LOW_PLY_N][CONT_INDEX] = {};
  std::uint64_t tbhits_ = 0;
  std::array<std::uint64_t, 64 * 64> root_move_nodes_{};  // nodes spent under each root move (from * 64 + to)
  int null_min_ply_ = 0;  // null moves banned below this ply (null-move verification)
  int eval_stack_[MAX_PLY + 2] = {};  // each ply's static evaluation (EVAL_NONE in check), for "improving"
  int double_exts_[MAX_PLY + 2] = {};  // double extensions on the line from the root to each ply
  int move_number_[MAX_PLY + 1] = {};  // how many legal moves had been tried at each ply, this one included
  int ply_move_[MAX_PLY + 1] = {};
  int ply_capt_[MAX_PLY + 1] = {};  // 1 if the move made at each ply captured, with CONT_CAPT_SPLIT on; else 0
  int ply_bfly_[MAX_PLY + 1] = {};  // bfly_row * 64 + to of the quiet move made at each ply (main history)
  int ply_bucket_[MAX_PLY + 1] = {};  // threat bucket of the move made at each ply (main history)
  static bool cont_capt_split_alloc();
  static bool pawn_hist_alloc();
  // The continuation history row after the move made `back` plies before
  // ply, or nullptr if there was none (before the root, a null move).
  std::int16_t* cont_row(int ply, int back) {
    if (ply < back || ply_move_[ply - back] < 0) return nullptr;
    const int idx = ply_move_[ply - back];
    return &cont_history_[(cont_capt_split_alloc() ? ply_capt_[ply - back] * CONT_INDEX + idx : idx) * CONT_INDEX];
  }
  // Correction history: how far the static evaluation tends to be from the
  // search's result, learned per side to move in 1/CORR_GRAIN centipawns
  // (search.cpp) in tables whose entries add up: one keyed by the pawn
  // structure, one by each side's other pieces, and one by the last two
  // moves (piece * 64 + to of each; not near the root or after a null move,
  // when entry[3] is null).
  static constexpr int CORR_SIZE = 16384;
  std::int16_t corr_history_[COLOR_NB][CORR_SIZE] = {};
  std::int16_t corr_non_pawn_[COLOR_NB][COLOR_NB][CORR_SIZE] = {};  // [side to move][pieces' color]
  std::vector<std::int16_t> corr_cont_ = std::vector<std::int16_t>(CONT_INDEX * CONT_INDEX);  // [move 2 back][last move]
  // Keyed by both sides' minor pieces and kings, and by both sides' major
  // pieces and kings (entries 4 and 5; null when CORR_MINMAJ_ON is off).
  std::int16_t corr_minor_[COLOR_NB][CORR_SIZE] = {};
  std::int16_t corr_major_[COLOR_NB][CORR_SIZE] = {};
  // Keyed by which of the side to move's pieces are attacked (entry 6; null
  // when off): threat_key_[ply], set by set_threat_key before each use.
  std::int16_t corr_threat_[COLOR_NB][CORR_SIZE] = {};
  std::uint32_t threat_key_[MAX_PLY + 1] = {};
  void set_threat_key(const Position& pos, int ply);
  // Keyed by where the two kings stand (entry 7; null when off):
  // [side to move][own king square * 64 + other king square].
  std::int16_t corr_king_[COLOR_NB][64 * 64] = {};
  static int king_pair(const Position& pos) {
    const Color us = pos.side_to_move();
    return int(pos.king_square(us)) * 64 + int(pos.king_square(~us));
  }
  static constexpr int CORR_TABLES = 8;
  static bool corr_minmaj_on();  // search.cpp: CORR_MINMAJ_RATE > 0
  static bool corr_threat_on();  // search.cpp: CORR_THREAT_RATE > 0
  static bool corr_king_on();    // search.cpp: CORR_KING_RATE > 0
  struct CorrEntries {
    std::int16_t* entry[CORR_TABLES];
    int total() const {
      int t = 0;
      for (const std::int16_t* e : entry)
        if (e) t += *e;
      return t;
    }
  };
  // Fast sum of active correction history entries without building CorrEntries.
  int corr_total(const Position& pos, int ply) const {
    const Color us = pos.side_to_move();
    int t = corr_history_[us][pos.pawn_key() & (CORR_SIZE - 1)] +
            corr_non_pawn_[us][WHITE][pos.non_pawn_key(WHITE) & (CORR_SIZE - 1)] +
            corr_non_pawn_[us][BLACK][pos.non_pawn_key(BLACK) & (CORR_SIZE - 1)];
    if (CORR_CONT_ON && ply >= 2 && ply_move_[ply - 1] >= 0 && ply_move_[ply - 2] >= 0)
      t += corr_cont_[ply_move_[ply - 2] * CONT_INDEX + ply_move_[ply - 1]];
    if (corr_minmaj_on()) {
      t += corr_minor_[us][pos.minor_key() & (CORR_SIZE - 1)] +
           corr_major_[us][pos.major_key() & (CORR_SIZE - 1)];
    }
    if (corr_threat_on()) t += corr_threat_[us][threat_key_[ply]];
    if (corr_king_on()) t += corr_king_[us][king_pair(pos)];
    return t;
  }
  CorrEntries corr_entries(const Position& pos, int ply) {
    const Color us = pos.side_to_move();
    std::int16_t* cont = nullptr;
    if (CORR_CONT_ON && ply >= 2 && ply_move_[ply - 1] >= 0 && ply_move_[ply - 2] >= 0)
      cont = &corr_cont_[ply_move_[ply - 2] * CONT_INDEX + ply_move_[ply - 1]];
    return {{&corr_history_[us][pos.pawn_key() & (CORR_SIZE - 1)],
             &corr_non_pawn_[us][WHITE][pos.non_pawn_key(WHITE) & (CORR_SIZE - 1)],
             &corr_non_pawn_[us][BLACK][pos.non_pawn_key(BLACK) & (CORR_SIZE - 1)], cont,
             corr_minmaj_on() ? &corr_minor_[us][pos.minor_key() & (CORR_SIZE - 1)] : nullptr,
             corr_minmaj_on() ? &corr_major_[us][pos.major_key() & (CORR_SIZE - 1)] : nullptr,
             corr_threat_on() ? &corr_threat_[us][threat_key_[ply]] : nullptr,
             corr_king_on() ? &corr_king_[us][king_pair(pos)] : nullptr}};
  }
  Move pv_table_[MAX_PLY][MAX_PLY] = {};
  int pv_length_[MAX_PLY] = {};

  // Local node counter kept in a register; published to atomic nodes_ every
  // 2048 nodes (and at depth/search boundaries) so other threads can sum it.
  std::uint64_t nodes_local_ = 0;
  std::atomic<std::uint64_t> nodes_{0};
  std::uint64_t count_node() { return ++nodes_local_; }
  std::uint64_t max_nodes_ = 0;
  std::int64_t hard_ms_ = -1;
  int optimism_[COLOR_NB] = {};  // eval shift per side to move, from the last depth's score (OPT_*)
  int optimism(const Position& pos) const;
  int last_search_ply_ = -1;   // game ply of the last timed search (-1: none)
  int last_search_score_ = 0;  // its final score, for the next move's clock
  std::int64_t hard_fail_low_ms_ = -1;  // hard_ms_ once the best move has failed low at the root
  int root_depth_ = 0;  // the iteration in progress
  Move root_prev_best_;  // the best move of the last finished depth
  bool root_prev_searched_ = false;  // ... and whether this depth has searched it yet
  // MultiPV: the root moves already reported at this depth, left out of the
  // search for the next line, and the move to try first there. Empty in play.
  std::vector<Move> root_skip_;
  Move root_hint_;
  int root_pv_score_ = 0;  // the score of the root PV's first move in the depth in progress
  bool root_pv_lower_ = false;  // ... and whether it failed high (a lower bound)
  bool stopped_ = false;
  bool can_stop_ = false;  // depth 1 always finishes, so there is always a move
  const std::atomic<bool>* stop_flag_ = nullptr;
  std::chrono::steady_clock::time_point start_;
};

// Runs the search on its own thread, with Threads - 1 helper threads
// (Lazy SMP): each helper searches the same position on its own copy of the
// board with its own move-ordering tables, sharing only the transposition
// table, so what one thread finds the others pick up from the table. The
// main thread alone keeps the clock, prints "info" lines and picks the move;
// the helpers stop when it does.
class Searcher {
 public:
  Searcher() : worker_(tt_) {}
  ~Searcher();

  // Starts thinking on a copy of pos. Prints "info" lines and "bestmove";
  // with "go infinite" it waits for stop() before printing bestmove.
  void start(const Position& pos, const SearchLimits& limits, int move_overhead_ms);
  void stop() { stop_ = true; }
  void wait();

  // Only while not searching.
  void set_hash_mb(std::size_t mb) { tt_.resize(mb); }
  void set_threads(int n);
  void new_game();

 private:
  void run();

  TranspositionTable tt_;
  SearchWorker worker_;
  std::thread thread_;
  // Helper threads (Threads - 1): their searchers, boards and threads.
  std::vector<std::unique_ptr<SearchWorker>> helpers_;
  std::vector<Position> helper_pos_;
  std::vector<std::thread> helper_threads_;
  std::atomic<bool> helpers_stop_{false};
  std::atomic<bool> stop_{false};
  Position root_;
  SearchLimits limits_;
  TimeBudget budget_;
  // The position expected after our move and the reply the last search
  // predicted (its PV's first two moves), for the surprise clock.
  std::uint64_t predicted_key_ = 0;
  bool has_prediction_ = false;
};

}  // namespace chess
