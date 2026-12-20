#include "tt.h"

#include <algorithm>

namespace chess {

void TranspositionTable::resize(std::size_t mb) {
  const std::size_t bytes = std::max<std::size_t>(mb, 1) * 1024 * 1024;
  const std::size_t buckets = std::max<std::size_t>(1, bytes / sizeof(TTBucket));
  table_.assign(buckets, TTBucket{});
  count_ = buckets;
  gen_ = 0;
}

void TranspositionTable::clear() {
  std::fill(table_.begin(), table_.end(), TTBucket{});
  gen_ = 0;
}

}  // namespace chess
