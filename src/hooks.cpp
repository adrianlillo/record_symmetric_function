#include "checker.hpp"
#include <algorithm>
#include <bit>

namespace hooks {
// Main constructor of the Checker class 
Checker::Checker(int max_order, int cache_order)
    : max_order(max_order), cache_order(cache_order) {
    require(1 <= max_order && max_order <= MAX_ORDER, "require 1 <= max-order <= 26");
    require(0 <= cache_order && cache_order <= max_order, "invalid cache order");
    // Clear the denominators |union I(v)| in Corollary cor:co using SCALE.
    for (int denominator = 1; denominator <= MAX_ORDER; ++denominator)
        weights[denominator] = SCALE / denominator;
}

/* For 2 <= k <= n, the coefficient of kappa_(k,1^(n-k)) in the commutative
* record symmetric function of T equals
* sum_(|S|=k) |intersection_{v in S} I(v)| / |union_{v in S} I(v)|,
* where I(v) is the path from v to the root,
* including both endpoints. The coefficient counts, on average, the k-subset
* contained in a single bonsai tree under a uniformly random labeling.*/


// Compute the cumulant hook coefficients using the formula in Corollary 4.15,
// reusing cached values when available.
Evaluation Checker::evaluate(Tree tree, int ancestors_above_root, int max_subset_size) const {
    Evaluation result;
    result.size = std::popcount(tree);

    // Use cached values if available. 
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

    // Count subsets of the forest of child subtrees by both |union_{v in S} I(v)| and |S|.
    Evaluation forest_counts;
    forest_counts.a[0][0] = 1;
    for (Tree child_subtree : children(tree)) {
        auto child_evaluation = evaluate(child_subtree, ancestors_above_root + 1, max_subset_size);

        // A vertex of intersection I(v) below the root lies in one child subtree,
        // and contributes only when all selected vertices lie in that subtree.
        for (int subset_size = 2; subset_size <= max_subset_size; ++subset_size) {
            result.hooks[subset_size] += child_evaluation.hooks[subset_size];
        }

        // Retain subsets selecting nothing from this child subtree, then combine
        // with its nonempty subsets. Subset sizes and path-union sizes add;
        // the numbers of choices multiply.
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

    // Join the child subtrees at the root: every nonempty union I(v) gains it.
    for (int path_union_size = 0; path_union_size <= forest_counts.size; ++path_union_size) {
        for (int subset_size = 0; subset_size <= std::min(path_union_size, max_subset_size); ++subset_size) {
            // Leave the root unselected, excluding the empty subset.
            if (subset_size > 0) {
                result.a[path_union_size + 1][subset_size] += forest_counts.a[path_union_size][subset_size];
            }
            // Select the root, increasing the subset size by one.
            if (subset_size < max_subset_size) {
                result.a[path_union_size + 1][subset_size + 1] += forest_counts.a[path_union_size][subset_size];
            }
        }
    }

    // The root belongs to intersection I(v) for every nonempty S. For a
    // path union of size m, its contribution is 1/(d+m), scaled by SCALE.
    for (int path_union_size = 1; path_union_size <= result.size; ++path_union_size) {
        for (int subset_size = 2; subset_size <= std::min(path_union_size, max_subset_size); ++subset_size) {
            result.hooks[subset_size] +=
                result.a[path_union_size][subset_size] * weights[ancestors_above_root + path_union_size];
        }
    }
    return result;
}

// For each tree of order n, cache the numbers of nonempty subsets of at
// most PREFIX vertices whose paths I(v) cover a given number of vertices.
// Also cache their contributions to the cumulant coefficients for each
// possible number of ancestors above the root.
void Checker::cache_trees(int n) {
    std::vector<CachedTree> cache_entries(trees[n].size());
    // Workers read cached data for smaller trees and fill separate cache entries.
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
