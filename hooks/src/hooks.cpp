// The hook coefficients of a tree, and the cache of small trees (METHOD.md section 1).
#include "checker.hpp"
#include <algorithm>
#include <bit>

namespace hooks {
Checker::Checker(int max_order, int cache_order)
    : max_order(max_order), cache_order(cache_order) {
    require(1 <= max_order && max_order <= MAX_ORDER, "require 1 <= max-order <= 26");
    require(0 <= cache_order && cache_order <= max_order, "invalid cache order");
    for (int denominator = 1; denominator <= MAX_ORDER; ++denominator)
        weights[denominator] = SCALE / denominator;
}

// Evaluates sub(u), where u is the root of `tree`, by the recursion of METHOD.md section 1.
// Here ancestors_above_root is d(u) - 1, path_union_size is m and subset_size is k.
Evaluation Checker::evaluate(Tree tree, int ancestors_above_root, int max_subset_size) const {
    Evaluation result;
    result.size = std::popcount(tree);

    if (result.size <= cache_order && max_subset_size <= PREFIX) {
        auto cache_position = cache.find(tree);
        if (cache_position != cache.end()) {
            const auto& cached_subtree = cache_position->second;
            for (int path_union_size = 1; path_union_size <= result.size; ++path_union_size) {
                for (int subset_size = 1; subset_size <= std::min(path_union_size, max_subset_size); ++subset_size) {
                    result.a[path_union_size][subset_size] = cached_subtree.a[path_union_size][subset_size];
                }
            }
            for (int subset_size = 2; subset_size <= max_subset_size; ++subset_size) {
                result.hooks[subset_size] = cached_subtree.hooks_at_depth[ancestors_above_root][subset_size];
            }
            return result;
        }
    }

    // forest_counts is the product of the 1 + g_c over the children c done so far: the subsets
    // of their subtrees, counted by m and k.
    Evaluation forest_counts;
    forest_counts.a[0][0] = 1;
    for (Tree child_subtree : children(tree)) {
        auto child_evaluation = evaluate(child_subtree, ancestors_above_root + 1, max_subset_size);

        // The vertices below u contribute through the hooks of the children.
        for (int subset_size = 2; subset_size <= max_subset_size; ++subset_size) {
            result.hooks[subset_size] += child_evaluation.hooks[subset_size];
        }

        auto updated_forest_counts = forest_counts;
        for (int path_union_size = 0; path_union_size <= forest_counts.size; ++path_union_size) {
            for (int subset_size = 0; subset_size <= std::min(path_union_size, max_subset_size); ++subset_size) {
                if (forest_counts.a[path_union_size][subset_size] == 0) continue;
                for (int child_path_union_size = 1; child_path_union_size <= child_evaluation.size; ++child_path_union_size) {
                    for (int child_subset_size = 1;
                         child_subset_size <= std::min(child_path_union_size, max_subset_size - subset_size);
                         ++child_subset_size) {
                        if (child_evaluation.a[child_path_union_size][child_subset_size] != 0) {
                            updated_forest_counts.a[path_union_size + child_path_union_size]
                                                   [subset_size + child_subset_size] +=
                                forest_counts.a[path_union_size][subset_size] *
                                child_evaluation.a[child_path_union_size][child_subset_size];
                        }
                    }
                }
            }
        }
        updated_forest_counts.size += child_evaluation.size;
        forest_counts = updated_forest_counts;
    }

    // Every path to u contains u, so joining the children at u adds one to m.
    for (int path_union_size = 0; path_union_size <= forest_counts.size; ++path_union_size) {
        for (int subset_size = 0; subset_size <= std::min(path_union_size, max_subset_size); ++subset_size) {
            // The factor 1 + y decides whether the subset contains u, and the - 1 removes
            // the empty subset.
            if (subset_size > 0) {
                result.a[path_union_size + 1][subset_size] += forest_counts.a[path_union_size][subset_size];
            }
            if (subset_size < max_subset_size) {
                result.a[path_union_size + 1][subset_size + 1] += forest_counts.a[path_union_size][subset_size];
            }
        }
    }

    // Each subset of k >= 2 vertices whose paths cover m vertices adds SCALE / (d(u) - 1 + m).
    for (int path_union_size = 1; path_union_size <= result.size; ++path_union_size) {
        for (int subset_size = 2; subset_size <= std::min(path_union_size, max_subset_size); ++subset_size) {
            result.hooks[subset_size] +=
                result.a[path_union_size][subset_size] * weights[ancestors_above_root + path_union_size];
        }
    }
    return result;
}
// Stores what evaluate returns for every subtree of order n, restricted to subsets of at most
// PREFIX vertices, so that later calls copy it instead of recursing: its array a, which does
// not depend on where the subtree sits, and its contribution to the scaled hook coefficients,
// which depends on the number d of ancestors of its root and is therefore stored for every
// possible d.
void Checker::cache_trees(int n) {
    std::vector<CachedTree> cache_entries(trees[n].size());
    // The threads only read the cache, which holds smaller trees, and each fills its own
    // entry, so they need no lock.
    #pragma omp parallel for schedule(dynamic,64)
    for (size_t tree_index = 0; tree_index < trees[n].size(); ++tree_index) {
        auto subtree_evaluation = evaluate(trees[n][tree_index], 0, PREFIX);
        auto& cached_subtree = cache_entries[tree_index];
        cached_subtree.a.resize(n + 1);
        cached_subtree.hooks_at_depth.resize(MAX_ORDER - n + 1);
        for (int path_union_size = 1; path_union_size <= n; ++path_union_size)
            for (int subset_size = 1; subset_size <= PREFIX; ++subset_size)
                cached_subtree.a[path_union_size][subset_size] = subtree_evaluation.a[path_union_size][subset_size];
        auto child_subtrees = children(trees[n][tree_index]);
        for (int ancestors_above_root = 0;
             ancestors_above_root <= MAX_ORDER - n;
             ++ancestors_above_root) {
            for (int path_union_size = 1; path_union_size <= n; ++path_union_size)
                for (int subset_size = 2; subset_size <= PREFIX; ++subset_size)
                    cached_subtree.hooks_at_depth[ancestors_above_root][subset_size] +=
                        cached_subtree.a[path_union_size][subset_size] * weights[ancestors_above_root + path_union_size];
            for (Tree child_subtree : child_subtrees)
                for (int subset_size = 2; subset_size <= PREFIX; ++subset_size)
                    cached_subtree.hooks_at_depth[ancestors_above_root][subset_size] +=
                        cache.at(child_subtree).hooks_at_depth[ancestors_above_root+1][subset_size];
        }
    }
    cache.reserve(cache.size() + cache_entries.size());
    for (size_t tree_index = 0; tree_index < cache_entries.size(); ++tree_index)
        cache.emplace(trees[n][tree_index], std::move(cache_entries[tree_index]));
}

} // namespace hooks
