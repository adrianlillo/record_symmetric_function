// Exact cumulant hooks of unlabeled rooted trees, restricted to n <= 26.
#pragma once
#include <array>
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
constexpr int PREFIX = 4;
constexpr uint64_t SCALE = 26771144400; // lcm(1,...,26), fixed for every run
using Tree = uint64_t;
using Vector = std::array<uint64_t, MAX_ORDER + 1>;

// All coefficients are integers: hooks[k] means SCALE * H_k.
// SCALE * binomial(26,13) = 278435964446640000 < 2^64.
// Subset counts are at most 2^26. Nonnegative intermediate sums obey the
// same bounds, including the shifted hooks used in the cache.
struct Evaluation {
    int size = 0;
    // a[m][k] counts k-subsets whose ancestor union has size m.
    std::array<Vector, MAX_ORDER + 1> a{};
    Vector hooks{};
};

struct CachedTree {
    // Ordinary two-dimensional tables, retaining columns 0,...,4.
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
    uint64_t candidate_pairs = 0;
    std::vector<std::pair<Tree, Tree>> collisions;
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

    Checker(int max_order, int cache_order);

    // Enumerate multisets of children, using the completed smaller pools.
    void enumerate(int n, const std::function<void(Tree)>& emit) const;
    void generate(int n);
    void check_count(int n, uint64_t count) const;
    void sort_pool(int n);

    // Returns A_T and SCALE * B_T(depth), through degree k_limit.
    Evaluation evaluate(Tree tree, int depth = 0, int k_limit = MAX_ORDER) const;
    void cache_trees(int n);

    void fill_prefixes(std::vector<PrefixedEntry>& entries) const;
    void compare(std::vector<PrefixedEntry>& entries, Result& result) const;
    Result check_memory(int n) const;
    Result check_disk(int n, const std::filesystem::path& scratch);
};

} // namespace hooks
