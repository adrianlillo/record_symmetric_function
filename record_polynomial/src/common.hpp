#pragma once
#include <cstdint>
#include <stdexcept>

namespace records {

using u64 = uint64_t;
using u128 = unsigned __int128;
constexpr int MAX_ORDER = 28; // trees of order 28 use 56 bits

enum Kind { TREE = 0, FOREST = 1 }; // FOREST means at least two components

inline void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

} // namespace records
