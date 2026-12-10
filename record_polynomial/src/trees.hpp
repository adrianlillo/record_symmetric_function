#pragma once
#include "common.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <string>
#include <vector>

namespace records {

// A tree is a balanced parenthesis word read from the low bits, '(' = 1 and
// ')' = 0, as in hooks/src/trees.cpp. A forest F is stored as the code of B+(F).
inline std::vector<u64> children(u64 tree) {
    std::vector<u64> result;
    const int end = 2 * std::popcount(tree) - 1;
    for (int start = 1; start < end;) {
        int position = start, balance = 0;
        do {
            balance += ((tree >> position) & 1) ? 1 : -1;
            ++position;
        } while (balance != 0);
        const int width = position - start;
        result.push_back((tree >> start) & ((u64(1) << width) - 1));
        start = position;
    }
    return result;
}

// The code of B+(F) for the forest F of a generated item: a tree T is the forest {T}, whose
// B+ is '(' T ')', and a forest is already stored as the code of its B+.
inline u64 forest_code(Kind kind, u64 code) { return kind == TREE ? 1 | (code << 1) : code; }

// Canonical form, independent of the order of the children.
inline std::string canonical(u64 tree) {
    std::vector<std::string> parts;
    for (u64 child : children(tree)) parts.push_back(canonical(child));
    std::sort(parts.begin(), parts.end());
    std::string out = "(";
    for (auto& part : parts) out += part;
    return out + ")";
}

// Number of rooted trees with n vertices (A000081), indexed by order; index 0 is 0.
// Euler's recursion: (n-1) a_n = sum_{j<n} (sum_{d|j} d a_d) a_{n-j}, a_1 = 1.
inline std::array<u64, MAX_ORDER + 3> tree_counts() {
    std::array<u64, MAX_ORDER + 3> a{};
    a[1] = 1;
    for (int n = 2; n < int(a.size()); ++n) {
        u64 sum = 0;
        for (int j = 1; j < n; ++j) {
            u64 sigma = 0;
            for (int d = 1; d <= j; ++d)
                if (j % d == 0) sigma += u64(d) * a[d];
            sum += sigma * a[n - j];
        }
        a[n] = sum / (n - 1);
    }
    return a;
}

} // namespace records
