// Transposition table: remembers positions already searched, keyed by the
// Zobrist hash. One entry per slot, as in Engine 1.6.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "types.h"

namespace chess {

enum Bound : std::uint8_t { BOUND_NONE, BOUND_EXACT, BOUND_LOWER, BOUND_UPPER };

// No static evaluation stored (the position was in check).
constexpr std::int16_t EVAL_NONE = INT16_MIN;

struct TTEntry {
  std::uint32_t key;      // low half of the hash, disjoint from the high bits used by fast-range indexing
  std::uint16_t move;
  std::int16_t score;
  std::int8_t depth;
  std::uint8_t genbound;  // bits 0-1: Bound; bits 2-7: generation (search number) of last write or hit
  std::int16_t eval;      // the position's static evaluation, or EVAL_NONE

  Bound bound() const { return Bound(genbound & 3); }
  std::uint8_t gen() const { return std::uint8_t(genbound & 0xFC); }
  void set_bound(Bound b, std::uint8_t g) { genbound = std::uint8_t(g | b); }
  void refresh(std::uint8_t g) { genbound = std::uint8_t(g | (genbound & 3)); }
};
static_assert(sizeof(TTEntry) == 12, "the evaluation fills what was padding");

class TranspositionTable {
 public:
  explicit TranspositionTable(std::size_t mb = 16) { resize(mb); }

  // Sizes the table to fill mb megabytes using Lemire fast-range indexing.
  void resize(std::size_t mb);
  void clear();
  // Called once per search: entries from older searches can be freely replaced.
  void new_search() { gen_ = std::uint8_t(gen_ + 4); }
  std::uint8_t gen() const { return gen_; }

  TTEntry& entry(Key key) { return table_[index(key)]; }
  // Starts loading a position's entry into the cache: called right after a
  // move, so the memory read overlaps with the work before the probe.
  void prefetch(Key key) const { __builtin_prefetch(&table_[index(key)]); }
  static std::uint32_t check(Key key) { return static_cast<std::uint32_t>(key); }
  std::size_t size() const { return count_; }

 private:
  std::size_t index(Key key) const {
#if defined(__SIZEOF_INT128__)
    return static_cast<std::size_t>((static_cast<unsigned __int128>(key) * count_) >> 64);
#else
    const std::uint64_t a_lo = static_cast<std::uint32_t>(key), a_hi = key >> 32;
    const std::uint64_t b_lo = static_cast<std::uint32_t>(count_), b_hi = static_cast<std::uint64_t>(count_) >> 32;
    const std::uint64_t p0 = a_lo * b_lo;
    const std::uint64_t p1 = a_lo * b_hi;
    const std::uint64_t p2 = a_hi * b_lo;
    const std::uint64_t p3 = a_hi * b_hi;
    const std::uint64_t carry = ((p0 >> 32) + static_cast<std::uint32_t>(p1) + static_cast<std::uint32_t>(p2)) >> 32;
    return static_cast<std::size_t>(p3 + (p1 >> 32) + (p2 >> 32) + carry);
#endif
  }

  std::vector<TTEntry> table_;
  std::size_t count_ = 0;
  std::uint8_t gen_ = 0;
};

}  // namespace chess
