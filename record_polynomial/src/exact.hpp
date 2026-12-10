// The (exact) record polynomial rec_F(t) = sum_L t^rec(L) of a forest F, used by the exact
// recheck of METHOD.md section 4. It is computed in 128-bit integers with the two recursions
// given there, and checked as in section 5.
#pragma once
#include "common.hpp"
#include "trees.hpp"

#include <algorithm>
#include <bit>
#include <cstdint>
#include <string>
#include <vector>

namespace records {

inline std::string to_string(u128 x) {
    if (x == 0) return "0";
    std::string s;
    while (x) {
        s += char('0' + int(x % 10));
        x /= 10;
    }
    std::reverse(s.begin(), s.end());
    return s;
}

using Poly = std::vector<u128>;   // coefficients of t^0, t^1, ...
struct QVec {
    int n = 0;
    std::vector<Poly> q; // q[j] = Q_F(j), for j = 0, ..., n
};

inline u128 binomial(int n, int k) {
    if (k < 0 || k > n) return 0;
    u128 r = 1;
    for (int i = 1; i <= k; ++i) r = r * u128(n - k + i) / u128(i);
    return r;
}

inline QVec q_empty() { return {0, {Poly{1}}}; }

// Returns Q_{F_1 F_2} from a = Q_{F_1} and b = Q_{F_2} (METHOD.md section 4).
inline QVec q_union(const QVec& a, const QVec& b) {
    QVec out;
    out.n = a.n + b.n;
    out.q.assign(out.n + 1, Poly(out.n + 1, 0));
    for (int j = 0; j <= out.n; ++j)
        for (int j1 = std::max(0, j - b.n); j1 <= std::min(j, a.n); ++j1) {
            const u128 c = binomial(j, j1) * binomial(out.n - j, a.n - j1);
            if (c == 0) continue;
            const Poly& x = a.q[j1];
            const Poly& y = b.q[j - j1];
            for (size_t d1 = 0; d1 < x.size(); ++d1) {
                if (x[d1] == 0) continue;
                const u128 cx = c * x[d1];
                for (size_t d2 = 0; d2 < y.size(); ++d2) out.q[j][d1 + d2] += cx * y[d2];
            }
        }
    return out;
}

// Returns Q_{B+(F)} from a = Q_F (METHOD.md section 4).
inline QVec q_graft(const QVec& a) {
    QVec out;
    out.n = a.n + 1;
    const int N = out.n;
    out.q.assign(N + 1, Poly(N + 1, 0));
    Poly prefix(N + 1, 0); // sum_{i<j} Q_F(i)
    for (int j = 0; j <= N; ++j) {
        if (j <= a.n)
            for (size_t d = 0; d < a.q[j].size(); ++d) out.q[j][d] += u128(N - j) * a.q[j][d];
        for (int d = 0; d < N; ++d) out.q[j][d + 1] += prefix[d];
        if (j <= a.n)
            for (size_t d = 0; d < a.q[j].size(); ++d) prefix[d] += a.q[j][d];
    }
    return out;
}

// Returns Q_F, where F is the forest of the children of `code`, each child being B+ of the
// forest of its own children.
inline QVec q_forest_of(u64 code) {
    QVec acc = q_empty();
    for (u64 child : children(code)) acc = q_union(acc, q_graft(q_forest_of(child)));
    return acc;
}

inline Poly trimmed(Poly p) {
    while (p.size() > 1 && p.back() == 0) p.pop_back();
    return p;
}
// Returns rec_F = Q_F(n), where `forest` is the code of B+(F) (forest_code(TREE, T) for a tree T).
inline Poly exact_polynomial(u64 forest) {
    QVec q = q_forest_of(forest);
    return trimmed(q.q[q.n]);
}

// What validate and brute_force need to know about a forest, computed without the vectors Q_F.
struct ForestShape {
    int order = 0, components = 0;
    std::vector<int> depth;    // d(v) = number of ancestors + 1
    std::vector<int> subtree;  // |sub(v)|
    std::vector<int> parent;   // -1 for roots
    std::vector<int> component_sizes;
};

inline int shape_walk(u64 tree, int depth, ForestShape& s, int parent = -1) {
    const size_t me = s.depth.size();
    s.depth.push_back(depth);
    s.subtree.push_back(1);
    s.parent.push_back(parent);
    int size = 1;
    for (u64 child : children(tree)) size += shape_walk(child, depth + 1, s, int(me));
    s.subtree[me] = size;
    return size;
}
inline ForestShape shape_of(u64 forest) {
    ForestShape s;
    for (u64 child : children(forest)) s.component_sizes.push_back(shape_walk(child, 1, s));
    s.components = int(s.component_sizes.size());
    s.order = int(s.depth.size());
    return s;
}

// Returns rec_F = sum_L t^rec(L) by running over all n! labelings, so only for small orders.
inline Poly brute_force(const ForestShape& s) {
    const int n = s.order;
    std::vector<int> label(n);
    for (int i = 0; i < n; ++i) label[i] = i;
    Poly poly(n + 1, 0);
    do {
        int records = 0;
        for (int v = 0; v < n; ++v) {
            bool record = true;
            for (int u = s.parent[v]; u != -1 && record; u = s.parent[u]) record = label[u] < label[v];
            records += record;
        }
        ++poly[records];
    } while (std::next_permutation(label.begin(), label.end()));
    return trimmed(poly);
}

// Returns an empty string if poly passes the checks of METHOD.md section 5, and otherwise the
// first failure. The lowest coefficient, that of t^c for a forest of c components, counts the
// labelings in which each root has the largest label of its component, and the top one counts
// the increasing labelings.
inline std::string validate(const ForestShape& s, const Poly& poly) {
    const int n = s.order;
    u128 factorial = 1;
    for (int i = 2; i <= n; ++i) factorial *= u128(i);
    u128 sum = 0, first_moment = 0;
    for (size_t k = 0; k < poly.size(); ++k) {
        sum += poly[k];
        first_moment += u128(k) * poly[k];
    }
    if (sum != factorial) return "coefficients do not add up to n!";
    if (int(poly.size()) - 1 != n) return "degree differs from the order";
    for (int k = 0; k < s.components; ++k)
        if (poly[k] != 0) return "nonzero coefficient below the number of components";
    // Both products are at most n!, since n!/product counts labelings.
    u128 components = 1, hooks = 1;
    for (int size : s.component_sizes) components *= u128(size);
    for (int size : s.subtree) hooks *= u128(size);
    if (poly[s.components] * components != factorial) return "wrong lowest coefficient";
    if (poly[n] * hooks != factorial) return "wrong top coefficient (hook length formula)";
    u128 mean = 0;
    for (int d : s.depth) mean += factorial / u128(d);
    if (first_moment != mean) return "wrong mean number of records";
    return "";
}

} // namespace records
