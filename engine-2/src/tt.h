// Transposition table: remembers positions already searched, keyed by the
// Zobrist hash. Three entries per 32-byte bucket, replaced by depth and age.
#pragma once

#include <cstddef>
#include <cstdint>
#include <climits>
#include <vector>

#include "types.h"

namespace chess {

enum Bound : std::uint8_t { BOUND_NONE, BOUND_EXACT, BOUND_LOWER, BOUND_UPPER };

// No static evaluation stored (the position was in check).
constexpr std::int16_t EVAL_NONE = INT16_MIN;

// Entries are 10 bytes, three to a 32-byte bucket (half a cache line).
// A position's bucket comes from the high bits of its hash, its 16-bit tag
// from the low bits, so tag and bucket together check 37+ bits at 64 MB.
struct TTEntry {
  std::uint16_t key;  // low 16 bits of the hash, disjoint from the high bits used by fast-range indexing
  std::uint16_t move;
  std::int16_t score;
  std::int16_t eval;  // the position's static evaluation, or EVAL_NONE
  std::int8_t depth;
  std::uint8_t genbound;  // bits 0-1: Bound; bits 2-7: generation (search number) of the last write or hit

  Bound bound() const { return Bound(genbound & 3); }
  void set_bound(Bound b, std::uint8_t gen) { genbound = std::uint8_t(gen | b); }
};
static_assert(sizeof(TTEntry) == 10, "three entries share a 32-byte bucket");

struct alignas(32) TTBucket {
  static constexpr int SLOTS = 3;
  TTEntry entries[SLOTS];
  char padding[2];
};
static_assert(sizeof(TTBucket) == 32, "a bucket is half a cache line");

class TranspositionTable {
 public:
  explicit TranspositionTable(std::size_t mb = 16) { resize(mb); }

  // Sizes the table to fill mb megabytes using Lemire fast-range indexing.
  void resize(std::size_t mb);
  void clear();
  // Called once per search: entries not touched since are first to go.
  void new_search() { gen_ = std::uint8_t(gen_ + 4); }
  std::uint8_t gen() const { return gen_; }

  // The entry for this position if its bucket holds it (its age refreshed),
  // else the bucket's slot to overwrite: an empty one, else the one with the
  // lowest depth minus 8 per search since it was last used. Callers tell the
  // two apart by comparing the key with check(key).
  TTEntry& entry(Key key) {
    TTBucket& bucket = table_[index(key)];
    const std::uint16_t tag = check(key);
    TTEntry* victim = &bucket.entries[0];
    int worst = INT32_MAX;
    for (TTEntry& e : bucket.entries) {
      if (e.bound() == BOUND_NONE) {
        if (worst > INT32_MIN) { victim = &e; worst = INT32_MIN; }
        continue;
      }
      if (e.key == tag) {
        e.genbound = std::uint8_t(gen_ | (e.genbound & 3));
        return e;
      }
      const int age = std::uint8_t(gen_ - (e.genbound & 0xFC)) >> 2;
      const int value = e.depth - 8 * age;
      if (value < worst) { victim = &e; worst = value; }
    }
    return *victim;
  }
  // Starts loading a position's bucket into the cache: called right after a
  // move, so the memory read overlaps with the work before the probe.
  void prefetch(Key key) const { __builtin_prefetch(&table_[index(key)]); }
  static std::uint16_t check(Key key) { return static_cast<std::uint16_t>(key); }
  std::size_t size() const { return count_ * TTBucket::SLOTS; }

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

  std::vector<TTBucket> table_;
  std::size_t count_ = 0;  // buckets
  std::uint8_t gen_ = 0;
};

}  // namespace chess
