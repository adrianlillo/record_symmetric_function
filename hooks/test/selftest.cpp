// The self-checks of METHOD.md section 5, run by `make test`. The tests compare evaluate with
// Corollary 7.7 and with the definition, and check that a tree added twice is reported.

#include "../src/checker.hpp"

#include <algorithm>
#include <bit>
#include <charconv>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

namespace {

using namespace hooks;
using u128 = unsigned __int128;

// The parent of each vertex, in preorder (so parent[v] < v), and -1 for the root.
void walk(Tree tree, int parent, std::vector<int>& out) {
    const int me = int(out.size());
    out.push_back(parent);
    for (Tree child : children(tree)) walk(child, me, out);
}

std::vector<int> parents(Tree tree) {
    std::vector<int> parent;
    walk(tree, -1, parent);
    return parent;
}

uint64_t binomial(int n, int k) {
    uint64_t result = 1;
    for (int i = 1; i <= k; ++i) result = result * uint64_t(n - k + i) / uint64_t(i);
    return result;
}

// SCALE * H_k from Corollary 7.7, over all sets S of vertices, as bitmasks.
Vector formula_hooks(Tree tree) {
    const std::vector<int> parent = parents(tree);
    const int n = int(parent.size());
    std::vector<uint32_t> A(n);
    for (int v = 0; v < n; ++v)
        A[v] = (uint32_t(1) << v) | (parent[v] < 0 ? uint32_t(0) : A[parent[v]]);
    const uint32_t subsets = uint32_t(1) << n;
    std::vector<uint32_t> common(subsets), covered(subsets); // intersection and union of the A(v)
    Vector hooks{};
    for (uint32_t S = 1; S < subsets; ++S) {
        const int v = std::countr_zero(S);
        const uint32_t rest = S & (S - 1); // S without v
        common[S] = rest ? (common[rest] & A[v]) : A[v];
        covered[S] = rest ? (covered[rest] | A[v]) : A[v];
        const int k = std::popcount(S);
        if (k >= 2)
            hooks[k] += SCALE / uint64_t(std::popcount(covered[S])) * uint64_t(std::popcount(common[S]));
    }
    return hooks;
}

// SCALE * H_k from the definitions: the commutative record symmetric function of T is
// (1/n!) sum_L p_lambda(L), where lambda(L) lists the orders of the bonsai trees, and by the
// moment-cumulant formula the coefficient of kappa_(k,1^(n-k)) in p_lambda is
// sum_i binomial(lambda_i, k), the number of k-subsets inside a block.
Vector definition_hooks(Tree tree) {
    const std::vector<int> parent = parents(tree);
    const int n = int(parent.size());
    std::vector<int> label(n), above(n), head(n), order(n);
    std::iota(label.begin(), label.end(), 1);
    std::vector<u128> total(n + 1, 0); // sum over the labelings of sum_i binomial(lambda_i, k)
    do {
        // v is a record when its label exceeds above[v], the largest label of its ancestors, and
        // its bonsai tree is headed by its nearest record among itself and its ancestors.
        std::fill(order.begin(), order.end(), 0);
        for (int v = 0; v < n; ++v) {
            const int p = parent[v];
            above[v] = p < 0 ? 0 : std::max(above[p], label[p]);
            head[v] = label[v] > above[v] ? v : head[p];
            ++order[head[v]];
        }
        for (int v = 0; v < n; ++v)
            for (int k = 2; k <= order[v]; ++k) total[k] += binomial(order[v], k);
    } while (std::next_permutation(label.begin(), label.end()));

    u128 factorial = 1;
    for (int i = 2; i <= n; ++i) factorial *= u128(i);
    Vector hooks{};
    for (int k = 2; k <= n; ++k) {
        const u128 scaled = u128(SCALE) * total[k];
        require(scaled % factorial == 0, "SCALE * H_k is not an integer");
        hooks[k] = uint64_t(scaled / factorial);
    }
    return hooks;
}

struct Failures {
    uint64_t count = 0;
    void report(const char* check, Tree tree, int k, uint64_t expected, uint64_t computed) {
        if (++count <= 10)
            std::cout << "FAILURE " << check << " tree=" << parentheses(tree) << " k=" << k
                      << " expected=" << expected << " computed=" << computed << '\n';
    }
};

void compare_vectors(const char* check, Tree tree, const Vector& expected, const Vector& computed,
                     int first, int last, Failures& failures) {
    for (int k = first; k <= last; ++k)
        if (expected[k] != computed[k]) failures.report(check, tree, k, expected[k], computed[k]);
}

// The trees of order n have pairwise different vectors, so with one of them repeated, the
// comparison must report exactly that pair.
bool repeat_is_reported(const Checker& checker, int n) {
    const auto& pool = checker.trees[n];
    std::vector<PrefixedEntry> entries;
    for (Tree tree : pool) entries.push_back({{}, tree});
    const Tree repeated = pool[pool.size() / 2];
    entries.push_back({{}, repeated});
    checker.fill_prefixes(entries);
    Result result;
    checker.compare(entries, result);
    return result.collisions.size() == 1 && result.collisions[0] == std::pair{repeated, repeated};
}

int parse_order(const std::string& value) {
    int number = 0;
    auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), number);
    require(error == std::errc{} && end == value.data() + value.size(), "invalid integer option");
    return number;
}

} // namespace

int main(int argc, char** argv) {
    using namespace hooks;
    try {
        int formula_order = 13, definition_order = 8;
        for (int i = 1; i < argc; ++i) {
            const std::string option = argv[i];
            if (option == "--help") {
                std::cout << "Usage: selftest [--formula-order 2..18] [--definition-order 1..10]\n"
                          << "Defaults: 13 and 8. See METHOD.md section 5.\n";
                return 0;
            }
            require(++i < argc, "missing option value");
            if (option == "--formula-order") formula_order = parse_order(argv[i]);
            else if (option == "--definition-order") definition_order = parse_order(argv[i]);
            else throw std::runtime_error("unknown option: " + option);
        }
        require(2 <= formula_order && formula_order <= 18, "require 2 <= formula-order <= 18");
        require(1 <= definition_order && definition_order <= 10, "require 1 <= definition-order <= 10");

        // Built order by order as in main.cpp: without a cache, with orders <= 6, and with all.
        const int top = std::max(formula_order, definition_order);
        Checker without_cache(top, 0), small_cache(top, std::min(6, top)), full_cache(top, top);
        Checker* checkers[] = {&without_cache, &small_cache, &full_cache};

        Failures failures;
        uint64_t formula_trees = 0, definition_trees = 0;
        for (int n = 1; n <= top; ++n) {
            for (Checker* checker : checkers) {
                checker->generate(n);
                if (n <= checker->cache_order) checker->cache_trees(n);
            }
            for (Tree tree : without_cache.trees[n]) {
                const Vector computed = without_cache.evaluate(tree).hooks;
                if (n <= formula_order) {
                    const Vector expected = formula_hooks(tree);
                    compare_vectors("subset-formula", tree, expected, computed, 2, n, failures);
                    for (const Checker* checker : checkers)
                        compare_vectors("subset-formula-prefix", tree, expected,
                                        checker->evaluate(tree, 0, PREFIX).hooks, 2, PREFIX, failures);
                    ++formula_trees;
                }
                if (n <= definition_order) {
                    compare_vectors("definition", tree, definition_hooks(tree), computed, 2, n, failures);
                    ++definition_trees;
                }
            }
        }
        std::cout << "subset formula: " << formula_trees << " trees of order <= " << formula_order
                  << ", full vectors and prefixes with cache orders 0, " << small_cache.cache_order
                  << " and " << full_cache.cache_order << '\n';
        std::cout << "definition: " << definition_trees << " trees of order <= " << definition_order
                  << ", over all labelings\n";

        const bool repeats = repeat_is_reported(without_cache, formula_order);
        std::cout << "repeats: a repeated tree of order " << formula_order
                  << (repeats ? " is reported" : " is NOT reported correctly") << '\n';

        const bool passed = failures.count == 0 && repeats;
        std::cout << "selftest: failures=" << failures.count + (repeats ? 0 : 1)
                  << (passed ? ", all checks passed" : "") << std::endl;
        return passed ? 0 : 1;
    } catch (const std::exception& error) {
        std::cerr << "ERROR: " << error.what() << '\n';
        return 1;
    }
}
