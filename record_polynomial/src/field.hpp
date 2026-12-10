// Arithmetic modulo p = 2^61 - 1, and the polynomials f_F(x, t0) of METHOD.md section 1 as
// arrays of residues (index i holds the coefficient of x^i).
#pragma once
#include "common.hpp"

#include <algorithm>
#include <array>

namespace records {

constexpr u64 P = (u64(1) << 61) - 1;
constexpr int ARR = MAX_ORDER + 2; // room for a polynomial of degree MAX_ORDER + 1

// Folds a 128-bit value using 2^61 = 1 mod p: x = a + b 2^61 + c 2^122 is
// congruent to a + b + c. The result is fully reduced, in [0, p).
inline u64 reduce(u128 x) {
    const u64 a = u64(x) & P;
    const u64 b = u64(x >> 61) & P;
    const u64 c = u64(x >> 122);
    u64 s = a + b + c;
    s = (s & P) + (s >> 61);
    return s >= P ? s - P : s;
}
inline u64 mul_mod(u64 a, u64 b) { return reduce(u128(a) * b); }
inline u64 sub_mod(u64 a, u64 b) { return a >= b ? a - b : a + P - b; }
inline u64 pow_mod(u64 a, u64 e) {
    u64 r = 1;
    for (; e; e >>= 1, a = mul_mod(a, a))
        if (e & 1) r = mul_mod(r, a);
    return r;
}

// The operations on the polynomials f_F(x, t0) modulo p, for a fixed t0. A product of two
// residues is below 2^122, and every sum in these functions has at most 30 terms, so each
// coefficient is reduced only once, from a value below 2^127.
struct Field {
    u64 t0 = 0;
    std::array<u64, 2 * ARR + 2> inv{}; // inv[k] = 1/k
    std::array<u64, ARR> g{};           // g[i] = 1 - t0/(i+1)
    u64 one_plus_t0 = 0;

    explicit Field(u64 point) : t0(point % P) {
        for (int k = 1; k < int(inv.size()); ++k) inv[k] = pow_mod(k, P - 2);
        for (int i = 0; i < ARR; ++i) g[i] = sub_mod(1, mul_mod(t0, inv[i + 1]));
        one_plus_t0 = (1 + t0) % P;
    }

    // Computes out = a b, where deg a = da and deg b = db, so out has da + db + 1 entries.
    // This gives f_{F_1 F_2} = f_{F_1} f_{F_2} (METHOD.md section 1).
    static void multiply(const u64* a, int da, const u64* b, int db, u64* out) {
        for (int k = 0; k <= da + db; ++k) {
            const int lo = std::max(0, k - db), hi = std::min(k, da);
            u128 acc = 0;
            for (int i = lo; i <= hi; ++i) acc += u128(a[i]) * b[k - i];
            out[k] = reduce(acc);
        }
    }

    // Returns int_0^1 f = sum_i f_i / (i+1), where deg f = d.
    u64 integral(const u64* f, int d) const {
        u128 acc = 0;
        for (int i = 0; i <= d; ++i) acc += u128(f[i]) * inv[i + 1];
        return reduce(acc);
    }

    // Computes the moments w[j] = int_0^1 f(u) u^j du = sum_i f_i / (i+j+1) for j < count.
    // Then int_0^1 f h = dot(w, h, deg h), at cost O(deg h) instead of O(deg f deg h) for
    // forming the product f h.
    void moments(const u64* f, int d, int count, u64* w) const {
        for (int j = 0; j < count; ++j) {
            u128 acc = 0;
            for (int i = 0; i <= d; ++i) acc += u128(f[i]) * inv[i + j + 1];
            w[j] = reduce(acc);
        }
    }

    // Returns sum_{j<=d} w[j] h_j, which is int_0^1 f h when w holds the moments of f.
    static u64 dot(const u64* w, const u64* h, int d) {
        u128 acc = 0;
        for (int j = 0; j <= d; ++j) acc += u128(w[j]) * h[j];
        return reduce(acc);
    }

    // Returns the fingerprint of the tree B+(F), f_{B+(F)}(0) = t0 int_0^1 f_F, from f = f_F.
    u64 tree_fingerprint(const u64* f, int d) const { return mul_mod(t0, integral(f, d)); }

    // Returns the fingerprint t0 int_0^1 f_P h of the tree B+(P + T), for a component T with
    // polynomial h, from the moments w of f_P, without forming the product f_P h.
    u64 tree_fingerprint_from_moments(const u64* w, const u64* h, int d) const {
        return mul_mod(t0, dot(w, h, d));
    }

    // Computes out = f_{B+(G)}(x) = x f_G(x) + t0 int_x^1 f_G from f = f_G of degree d
    // (METHOD.md section 1). In coefficients, out[0] is tree_fp = t0 int_0^1 f_G, which the
    // caller has from tree_fingerprint, and out[i+1] = f_i (1 - t0/(i+1)) = f_i g[i], so out
    // has d + 2 entries.
    void graft(const u64* f, int d, u64 tree_fp, u64* out) const {
        out[0] = tree_fp;
        for (int i = 0; i <= d; ++i) out[i + 1] = mul_mod(f[i], g[i]);
    }

    // Returns int_0^1 f_C for the tree C = B+(G), where G = P + T for a component T with
    // polynomial h of degree d, from the moments of f_P (METHOD.md section 1):
    // int_0^1 f_C = (1 + t0) int_0^1 u f_G(u) du = (1 + t0) dot(parent_moments + 1, h, d).
    u64 last_graft_integral(const u64* parent_moments, const u64* h, int d) const {
        return mul_mod(one_plus_t0, dot(parent_moments + 1, h, d));
    }
};

} // namespace records
