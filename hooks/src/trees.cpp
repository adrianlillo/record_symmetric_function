// Codes of rooted trees and their enumeration (METHOD.md section 2).
#include "checker.hpp"
#include <algorithm>
#include <bit>

namespace hooks {

// The number of rooted trees of order n, from https://oeis.org/A000081.
const std::array<uint64_t, MAX_ORDER + 1> TREE_COUNTS = {
    0, 1, 1, 2, 4, 9, 20, 48, 115, 286, 719, 1842, 4766,
    12486, 32973, 87811, 235381, 634847, 1721159, 4688676,
    12826228, 35221832, 97055181, 268282855, 743724984, 2067174645,
    5759636510ULL
};

// A tree is a balanced parenthesis word read from the low bits, '(' = 1 and ')' = 0: (()()) is
// 0b1011 = 11. Children are ordered by (order, code), so each tree has a single code.

std::vector<Tree> children(Tree tree) {
    std::vector<Tree> result;
    int end = 2 * std::popcount(tree) - 1; // position of the root's closing parenthesis
    for (int start = 1; start < end;) { 
        int position = start;
        int balance = 0;
        do {
            balance += ((tree >> position) & 1) ? 1 : -1; 
            ++position;
        } while (balance != 0);
        

        const int width = position - start;
        const Tree mask = (Tree(1) << width) - 1;
        const Tree child = (tree >> start) & mask;
        result.push_back(child);

        start = position;
    }
    return result;
}

std::string parentheses(Tree tree) {
    std::string word;
    for (int i = 0; i < 2 * std::popcount(tree); ++i)
        word += ((tree >> i) & 1) ? '(' : ')';
    return word;
}

// Calls emit once for each rooted tree of order n: the children of the root form a multiset of
// smaller trees, chosen in nondecreasing (order, index) order. Needs the sorted smaller pools.
void Checker::enumerate(int n, const std::function<void(Tree)>& emit) const {
    std::function<void(int, int, size_t, Tree, int)> finish_tree =
        [&](int vertices_left, int min_child_size, size_t min_child_index,
            Tree partial_tree, int child_offset) {
            if (vertices_left == 0) {
                emit(partial_tree);
                return;
            }

            for (int child_size = min_child_size; child_size <= vertices_left; ++child_size) {
                const size_t first_index = child_size == min_child_size ? min_child_index : 0;
                const auto& child_pool = trees[child_size];

                for (size_t child_index = first_index; child_index < child_pool.size(); ++child_index) {
                    const Tree child = child_pool[child_index];
                    const Tree tree_with_child = partial_tree | (child << child_offset);
                    const int next_offset = child_offset + 2 * child_size;
                    const int vertices_after_child = vertices_left - child_size;

                    finish_tree(vertices_after_child, child_size, child_index,
                                tree_with_child, next_offset);
                }
            }
        };

    finish_tree(n - 1, /*min_child_size=*/1, /*min_child_index=*/0,
                /*partial_tree=*/Tree(1), /*child_offset=*/1);
}

// Checks the count against A000081 and against Euler's recursion
// (n-1)t_n = sum_j (sum_{d|j} d*t_d) t_{n-j}, with t_d the sizes of the smaller pools.
void Checker::check_count(int n, uint64_t count) const {
    require(count == TREE_COUNTS[n], "rooted tree count mismatch");
    uint64_t sum = 0;
    for (int j = 1; j < n; ++j)
        for (int d = 1; d <= j; ++d)
            if (j % d == 0) sum += uint64_t(d) * trees[d].size() * trees[n-j].size();
    require(n == 1 || sum == uint64_t(n - 1) * count, "Tree count mismatch");
}

void Checker::sort_pool(int n) {
    auto& pool = trees[n];
    std::sort(pool.begin(), pool.end());
    require(std::adjacent_find(pool.begin(), pool.end()) == pool.end(),
            "duplicate tree code");
}

void Checker::generate(int n) {
    trees[n].reserve(TREE_COUNTS[n]);
    enumerate(n, [&](Tree tree) { trees[n].push_back(tree); });
    check_count(n, trees[n].size());
    sort_pool(n);
}

} // namespace hooks
