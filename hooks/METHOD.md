# How `hooks_checker` works

For each order $n$, the program checks Conjecture 6.9 for the rooted trees of order $n$: no two of
them have the same vector $(H_2,\dots,H_n)$ of hook coefficients, where $H_k$ is the coefficient
of $\kappa_{(k,1^{n-k})}$ in the commutative record symmetric function. By the paragraph after
Remark 7.8, these coefficients and the expected numbers of bonsai trees of each order determine
each other. The sources are in `src/`.

## 1. The hook coefficients

We write $A(v)$ for the set formed by a vertex $v$ and its ancestors, $\operatorname{sub}(u)$ for
the subtree rooted at $u$, and $d(u)$ for the depth of $u$. By Corollary 7.7,

$$
H_k=\sum_{|S|=k}\frac{\left|\bigcap_{v\in S}A(v)\right|}{\left|\bigcup_{v\in S}A(v)\right|}.
$$

The vertices of $\bigcap_{v\in S}A(v)$ are those $u$ whose subtree contains $S$, and for such a
vertex, $\bigcup_{v\in S}A(v)$ consists of the $d(u)-1$ ancestors of $u$ and the vertices on the
paths from $S$ to $u$. Hence

$$
H_k=\sum_u\sum_m\frac{a_u(m,k)}{d(u)-1+m},
$$

where $a_u(m,k)$ is the number of sets of $k$ vertices of $\operatorname{sub}(u)$ whose paths to
$u$ cover $m$ vertices. If $u$ has children $c_1,\dots,c_r$, a subset of $\operatorname{sub}(u)$
amounts to deciding whether it contains $u$, and choosing a subset of each
$\operatorname{sub}(c_i)$. So the generating functions $g_u(x,y)=\sum_{m,k}a_u(m,k)x^my^k$
satisfy

$$
g_u=x\Big((1+y)\prod_{i=1}^r\big(1+g_{c_i}\big)-1\Big).
$$

The function `evaluate` follows this recursion. It multiplies the factors $1+g_{c_i}$ in its loop
over the children, joins them at $u$, and adds the contribution of $u$ with the weights
$\mathrm{SCALE}/j$. Its argument `ancestors_above_root` is $d(u)-1$, and `max_subset_size` bounds
$k$. For the prefixes $(H_2,H_3,H_4)$, the program caches, for every tree $T$ of order at most the
cache order ($18$ by default), the numbers $a_T(m,k)$ with $k\le 4$, and the contribution of the
vertices of $T$ for every possible depth of its root (`cache_trees`).

## 2. Enumeration

A rooted tree is stored as a balanced parenthesis word in a $64$-bit integer, with the children
of each vertex sorted by order and code, so that each tree has a single code. The trees of order
$n$ are obtained by choosing a multiset of smaller trees as the children of a root
(`trees.cpp`), and their number is compared with the number of rooted trees of order $n$ (OEIS
A000081). A tree generated twice would give the same vector twice. So, when no vector is repeated,
every rooted tree of order $n$ is generated exactly once, and no two of them have the same hook
coefficients.

## 3. Comparison

The program sorts the trees of each order by $(H_2,H_3,H_4)$, and computes and compares the full
vectors only between trees that agree on these (`separation.cpp`). From order $22$ on (by default),
the prefixes are written to $257$ files according to $\mathrm{SCALE}\cdot H_2$ modulo $257$, so that
equal vectors land in the same file, and the files are compared one at a time.

## 4. Exact arithmetic

Every denominator in Corollary 7.7 is at most $26$, so the program works with the integers
$\mathrm{SCALE}\cdot H_k$, where $\mathrm{SCALE}=\operatorname{lcm}(1,\dots,26)$. Since each term
is at most $1$, these integers are at most $\mathrm{SCALE}\cdot\binom{26}{13}<2^{64}$, and so are
all intermediate values (`checker.hpp`).

## 5. Self-checks

The program `test/selftest.cpp`, run by `make test`, compares `evaluate` with Corollary 7.7,
summed over all sets of vertices, for every tree of order at most $13$, with and without the
cache. It also compares it with the definition of the commutative record symmetric function,
computed over all $n!$ labelings, for every tree of order at most $8$, which confirms Corollary
7.7 for these trees. Finally, it checks that a tree added twice is reported.

## 6. The run

The command and its output are in [RESULTS.md](RESULTS.md). The progress bar only reads a counter
of the work done, `progress_done`, and does not change what is computed.
