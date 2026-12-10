// The enumeration of METHOD.md section 2: compute every rooted tree, and every rooted forest with at
// least two components, together with its fingerprint.
//
// We write K for the cache order, M for the largest order of a forest that is generated, and
// L = max(max_tree, max_forest) for the largest order checked (see Bounds). A Node is a forest
// F of order m, with its polynomial f = f_F. When a component T is added to a forest P, c is
// the order of T, h = f_T, ccode is the code of T, and w holds the moments of f_P.
#pragma once
#include "common.hpp"
#include "field.hpp"
#include "trees.hpp"

#include <algorithm>
#include <omp.h>
#include <vector>

namespace records {

struct Bounds {
    int max_tree, max_forest, cache;
    int M() const { return std::max(max_forest, max_tree - 1); }
    int L() const { return std::max(max_tree, max_forest); }
};

// The trees of one order, with their codes and polynomials.
struct Pool {
    int order = 0;
    std::vector<u64> codes;
    std::vector<u64> polys; // f_T(x, t0), order+1 coefficients per tree
    const u64* poly(u64 i) const { return polys.data() + i * u64(order + 1); }
    u64 size() const { return codes.size(); }
};

struct Node {
    int m = 0, ncomp = 0, offset = 1; // order, number of components, next free bit of code
    u64 code = 1; // code of the tree B+(F)
    u64 f[ARR];   // f_F(x, t0), degree m
    u64 w[ARR];   // moments of f_F, as many as the forests that extend F need
};

// Emits every tree and every forest with at least two components once (METHOD.md section 2).
// A Sink needs `void emit(Kind, int order, u64 fp, u64 code)`, called from several OpenMP
// threads, and `void flush_thread()`, called once on each thread at the end of run.
template <class Sink>
class Enumerator {
public:
    Enumerator(const Bounds& bounds, const Field& f)
        : b(bounds), K(bounds.cache), M(bounds.M()), L(bounds.L()), field(f) {
        require(2 * K >= M, "require 2 * cache-order >= max(max-forest-order, max-tree-order - 1)");
        require(1 <= K && K <= M, "require 1 <= cache-order <= max order generated");
        counts_A = tree_counts();
        build_pools();
    }

    u64 small_count() const { return small.size(); }
    const Field& get_field() const { return field; }

    void run(Sink& sink) {
        #pragma omp parallel
        {
            // Trees of order <= K are read from the cache.
            for (int k = 1; k <= std::min(K, b.max_tree); ++k) {
                #pragma omp for schedule(static)
                for (u64 i = 0; i < pools[k].size(); ++i)
                    sink.emit(TREE, k, pools[k].poly(i)[0], pools[k].codes[i]);
            }
            #pragma omp single
            {
                Node root;
                root.f[0] = 1;
                field.moments(root.f, 0, std::min(K, M) + 2, root.w);
                dfs(sink, root, 1, 0);
            }
            sink.flush_thread();
        }
    }

private:
    Bounds b;
    int K, M, L;
    Field field;
    std::array<u64, MAX_ORDER + 3> counts_A{};
    std::vector<Pool> pools;  // pools[k], k = 1..K
    std::vector<Node> small;  // forests of order <= M-K-1, by order

    // Builds the pools level by level (the trees of order k are the B+(F) with |F| = k - 1),
    // and the list `small` of the forests of order <= M - K - 1, with their moments, for
    // attach_big and attach_last.
    void build_pools() {
        Node root;
        root.f[0] = 1;
        pools.assign(K + 1, Pool{});
        for (int k = 1; k <= K; ++k) {
            Pool& pool = pools[k];
            pool.order = k;
            pool.codes.reserve(counts_A[k]);
            pool.polys.reserve(counts_A[k] * (k + 1));
            each_pool_forest(root, 1, 0, k - 1, [&](const Node& forest) {
                if (forest.m < k - 1) return;
                u64 fT[ARR];
                field.graft(forest.f, forest.m, field.tree_fingerprint(forest.f, forest.m), fT);
                pool.codes.push_back(forest.code);
                pool.polys.insert(pool.polys.end(), fT, fT + k + 1);
            });
            require(pool.size() == counts_A[k], "tree count mismatch while building the cache");
        }
        each_pool_forest(root, 1, 0, M - K - 1, [&](const Node& forest) { small.push_back(forest); });
        std::stable_sort(small.begin(), small.end(),
                         [](const Node& a, const Node& b) { return a.m < b.m; });
        for (Node& node : small) field.moments(node.f, node.m, M - node.m + 2, node.w);
    }

    // Calls visit(forest) for `from` and for every forest obtained from it by adding pool trees in
    // nondecreasing (size, index) order, up to order max_order: each forest once, parents first.
    template <class Visit>
    void each_pool_forest(const Node& from, int last_size, u64 last_index, int max_order, Visit&& visit) {
        if (from.m > max_order) return;
        visit(from);
        for (int c = last_size; c <= max_order - from.m; ++c) {
            const Pool& pool = pools[c];
            for (u64 i = (c == last_size ? last_index : 0); i < pool.size(); ++i) {
                Node child;
                extend(from, c, pool.codes[i], pool.poly(i), child);
                each_pool_forest(child, c, i, max_order, visit);
            }
        }
    }

    // Makes child the forest node + T, for a component T of order c, code ccode and polynomial h.
    static void extend(const Node& node, int c, u64 ccode, const u64* h, Node& child) {
        child.m = node.m + c;
        child.ncomp = node.ncomp + 1;
        child.code = node.code | (ccode << node.offset);
        child.offset = node.offset + 2 * c;
        if (node.m == 0) std::copy(h, h + c + 1, child.f); // f of the empty forest is 1
        else Field::multiply(node.f, node.m, h, c, child.f);
    }

    // Passes to add_component every pool tree that extends `node` in nondecreasing
    // (size, index) order, from (last_size, last_index) on (METHOD.md section 2), as OpenMP
    // tasks when the loop is large enough.
    void dfs(Sink& sink, const Node& node, int last_size, u64 last_index) {
        const int cmax = std::min(K, M - node.m);
        for (int c = last_size; c <= cmax; ++c) {
            const Pool& pool = pools[c];
            const u64 start = c == last_size ? last_index : 0;
            const u64 end = pool.size();
            if (start >= end) continue;
            const bool more = node.m + 2 * c <= M; // a further component of order >= c fits
            const u64 grain = more ? 1 : 2048;
            if (end - start >= 2 * grain && node.m + 6 <= M) {
                #pragma omp taskloop grainsize(grain) default(shared)
                for (u64 i = start; i < end; ++i)
                    add_component(sink, node, pool.poly(i), c, pool.codes[i], more, i);
            } else {
                for (u64 i = start; i < end; ++i)
                    add_component(sink, node, pool.poly(i), c, pool.codes[i], more, i);
            }
        }
    }

    // Adds the component T (order c, polynomial h, code ccode) to parent, giving the forest G.
    // Emits G if it has at least two components, and the tree B+(G) if |G| >= K, as such trees
    // are not in the pools. Then attach_big forms the forests whose largest component is
    // B+(G), or attach_last if |B+(G)| = L - 1 and not `more`. Finally, if `more`, dfs extends
    // G by pool trees from (c, index) on.
    void add_component(Sink& sink, const Node& parent, const u64* h, int c, u64 ccode, bool more, u64 index) {
        const int m = parent.m + c;
        const bool big = m >= K;              // B+(G) is not in the pools
        const bool graft = big && m + 2 <= L; // B+(G) is needed as a component
        const bool want_forest = parent.ncomp + 1 >= 2 && m <= b.max_forest;
        const bool want_tree = big && m + 1 <= b.max_tree;
        const u64 code = parent.code | (ccode << parent.offset);
        // f_G itself is needed to extend G, and when B+(G), of order < L - 1, becomes a
        // component of larger forests (attach_big). Otherwise the fingerprint of G is
        // f_P(0) h(0), and those of B+(G) and of the forests of attach_last come from the
        // moments of P (METHOD.md section 1).
        const bool need_f = more || (graft && m + 2 < L);
        if (!need_f) {
            if (want_forest) sink.emit(FOREST, m, mul_mod(parent.f[0], h[0]), code);
            if (!want_tree && !graft) return;
            const u64 tree = field.tree_fingerprint_from_moments(parent.w, h, c);
            if (want_tree) sink.emit(TREE, m + 1, tree, code);
            if (graft) attach_last(sink, tree, field.last_graft_integral(parent.w, h, c), m + 1, code);
            return;
        }
        Node child;
        extend(parent, c, ccode, h, child);
        if (want_forest) sink.emit(FOREST, m, child.f[0], code);
        if (big) {
            const u64 tree = field.tree_fingerprint(child.f, m);
            if (want_tree) sink.emit(TREE, m + 1, tree, code);
            if (graft) {
                u64 fT[ARR];
                field.graft(child.f, m, tree, fT);
                attach_big(sink, fT, m + 1, code);
            }
        }
        if (more) {
            field.moments(child.f, m, std::min(K, M - m) + 2, child.w);
            dfs(sink, child, c, index);
        }
    }

    // Adds the large tree T (order c > K, polynomial fT, code tcode) to every forest P in
    // `small` of order at most M - c, whose components are then all smaller than T
    // (METHOD.md section 2).
    void attach_big(Sink& sink, const u64* fT, int c, u64 tcode) {
        for (const Node& p : small) {
            if (p.m + c > M) break;
            add_component(sink, p, fT, c, tcode, false, 0);
        }
    }

    // Emits the forests P + C for the tree C of order L - 1, knowing only f_C(0) and
    // int_0^1 f_C (METHOD.md section 1). Since M <= L, P has order at most 1, and the tree
    // B+(P + C), of order |P| + L, is within the bounds only for P empty.
    void attach_last(Sink& sink, u64 f0, u64 integral, int c, u64 ccode) {
        for (const Node& p : small) {
            const int m = p.m + c;
            if (m > M) break;
            const u64 code = p.code | (ccode << p.offset);
            if (p.ncomp + 1 >= 2 && m <= b.max_forest) sink.emit(FOREST, m, mul_mod(p.f[0], f0), code);
            if (m + 1 <= b.max_tree) {
                require(p.m == 0, "internal error in attach_last");
                sink.emit(TREE, m + 1, mul_mod(field.t0, integral), code);
            }
        }
    }
};

} // namespace records
