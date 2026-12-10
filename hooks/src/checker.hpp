// Declarations of the hook checker. 
// See METHOD.md for the method and its notation: H_k, A(v), sub(u) and d(u).
#pragma once
#include <array>
#include <atomic>
#include <compare>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace hooks {

constexpr int MAX_ORDER = 26;
constexpr int PREFIX = 4; // trees are first compared by the prefix (H_2, H_3, H_4)
constexpr uint64_t SCALE = 26771144400; // lcm(1,...,26)
using Tree = uint64_t;
using Vector = std::array<uint64_t, MAX_ORDER + 1>;

// What evaluate() returns for a subtree sub(u), for the subsets of at most max_subset_size
// vertices (METHOD.md section 1):
//   a[m][k]   the number of k-subsets of sub(u) whose paths to u cover m vertices;
//   hooks[k]  SCALE times the part of H_k that comes from the vertices of sub(u), which is
//             SCALE * H_k for a whole tree. These are exact integers below 2^64 (section 4).
struct Evaluation {
    int size = 0; // order of sub(u)
    std::array<Vector, MAX_ORDER + 1> a{};
    Vector hooks{};
};

// A cached tree, for subsets of at most PREFIX vertices: a as in Evaluation, and
// hooks_at_depth[d], its hooks when its root has d ancestors.
struct CachedTree {
    std::vector<std::array<uint64_t, PREFIX + 1>> a;
    std::vector<std::array<uint64_t, PREFIX + 1>> hooks_at_depth;
};

struct PrefixedEntry {
    std::array<uint64_t, 3> prefix; // exact SCALE * (H_2,H_3,H_4)
    Tree tree;
    auto operator<=>(const PrefixedEntry&) const = default;
};

struct Result {
    uint64_t trees = 0;
    uint64_t candidate_pairs = 0; // pairs of trees with the same (H_2, H_3, H_4)
    std::vector<std::pair<Tree, Tree>> collisions; // pairs with the same (H_2, ..., H_n)
};

inline void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

extern const std::array<uint64_t, MAX_ORDER + 1> TREE_COUNTS;
std::vector<Tree> children(Tree tree);
std::string parentheses(Tree tree);

struct Checker {
    int max_order;
    int cache_order;
    Vector weights{}; // weights[j] = SCALE/j
    std::array<std::vector<Tree>, MAX_ORDER + 1> trees;
    std::unordered_map<Tree, CachedTree> cache;

    // Work done in the current order, read by the progress bar: trees evaluated and, with disk
    // buckets, entries compared.
    mutable std::atomic<uint64_t> progress_done{0};
    bool progress_bar = false; // the bar is drawn, so check_disk prints no progress lines

    Checker(int max_order, int cache_order);

    void enumerate(int n, const std::function<void(Tree)>& emit) const;
    void generate(int n);
    void check_count(int n, uint64_t count) const;
    void sort_pool(int n);

    Evaluation evaluate(Tree tree, int ancestors_above_root = 0, int max_subset_size = MAX_ORDER) const;
    void cache_trees(int n);

    void fill_prefixes(std::vector<PrefixedEntry>& entries) const;
    void compare(std::vector<PrefixedEntry>& entries, Result& result) const;
    Result check_memory(int n) const;
    Result check_disk(int n, const std::filesystem::path& scratch);
};

} // namespace hooks
