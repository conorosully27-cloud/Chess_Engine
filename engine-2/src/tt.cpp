#include "tt.h"

#include <algorithm>

namespace chess {

void TranspositionTable::resize(std::size_t mb) {
  const std::size_t bytes = std::max<std::size_t>(mb, 1) * 1024 * 1024;
  const std::size_t entries = std::max<std::size_t>(1, bytes / sizeof(TTEntry));
  table_.assign(entries, TTEntry{});
  count_ = entries;
  gen_ = 0;
}

void TranspositionTable::clear() {
  std::fill(table_.begin(), table_.end(), TTEntry{});
  gen_ = 0;
}

}  // namespace chess
