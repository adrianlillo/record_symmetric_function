# How `record_polynomial_checker` works

For each order up to the given bounds, the program checks Conjecture 6.13: no two non-isomorphic
rooted forests of the same order have the same record polynomial, which we write
$\mathrm{rec}_F(t)=\sum_L t^{\mathrm{rec}(L)}$. By Proposition 6.11, it is $n!$ times the
commutative record symmetric function of $F$ at $p_i=t$. The sources are in `src/`.

## 1. Fingerprints

Give the vertices of a forest $F$ of order $n$ independent labels, uniform in $[0,1]$, and let
$f_F(x,t)$ be the expected value of $t$ to the number of records whose label exceeds $x$, so that
$f_F(0,t)=\mathrm{rec}_F(t)/n!$. Components have independent labels, and conditioning on the label
of the new root of $B_+(G)$ gives

$$
f_{F_1F_2}=f_{F_1}f_{F_2},\qquad f_{B_+(G)}(x)=x\thinspace f_G(x)+t\int_x^1 f_G(u)\thinspace du,
$$

so $f_F$ is a polynomial in $x$ of degree at most $n$ (`Field::multiply` and `Field::graft` in
`field.hpp`). The program fixes $t=t_0$ and works modulo the prime $p=2^{61}-1$. The fingerprint
of $F$ is $f_F(0,t_0)$ modulo $p$. Within one order, $n!$ is invertible modulo $p$, so different
fingerprints prove different polynomials, while equal fingerprints are rechecked exactly
(Section 4).

Two shortcuts avoid computing products. An integral $\int_0^1 f_Pf_C$ is obtained from the moments
of $f_P$ (`Field::moments`, `Field::dot`). For the last graft, a tree $C=B_+(F)$ of order $L-1$,
where $L$ is the largest order checked, is used only through $f_C(0)$ and
$\int_0^1 f_C=(1+t_0)\int_0^1 uf_F(u)du$, which also come from moments (`attach_last`,
`Field::last_graft_integral`).

## 2. Enumeration

A forest $F$ is stored as the code of the tree $B_+(F)$, a balanced parenthesis word in a $64$-bit
integer (`enumerate.hpp`). Let $K$ be the cache order, and $M\le 2K$ the largest order of a forest
that must be generated. The trees of order at most $K$ are built level by level, and kept in pools
together with their polynomials. Forests whose components all have order at most $K$ are visited
once each, as multisets of pool trees in nondecreasing order of size and index (`dfs`). Large trees,
of order greater than $K$, are never stored. Since $M\le 2K$, a forest of order at most $M$ has at
most one such component $T$, and as soon as $f_T$ is known, `attach_big` combines $T$ with every
forest of order at most $M-|T|$, whose components are all smaller. So each forest arises exactly
once, from its largest component.

Every pass counts the trees and the forests with at least two components that it emits, and stops
unless there are $a(n)$ and $a(n+1)-a(n)$ of them in each order $n$, where $a(n)$ is the number of
rooted trees of order $n$ (OEIS A000081). A forest emitted twice would have its fingerprint
flagged, and the exact recheck would then stop the program. Hence every rooted forest is emitted
exactly once, and any two forests with the same record polynomial are flagged and reported.

## 3. Comparison in passes

The lowest term of $\mathrm{rec}_F$ is $t^c$, where $c$ is the number of components of $F$, so
trees and forests with at least two components are compared separately. With $R$ passes, a
fingerprint $f$ belongs to the pass $\lfloor fR/2^{61}\rfloor$, so equal fingerprints meet in the
same pass, and $R$ is the smallest number for which the tables of one pass fit in `--memory-gb`
(`plan_passes`). Each table stores $32$-bit tags, with linear probing and no deletions
(`store.hpp`). A fingerprint inserted twice is always flagged. Indeed, when it was first stored,
every slot between its home slot and its own was occupied, and these slots remain occupied, so the
second insertion stops at its tag, or earlier at an equal tag. Different fingerprints with equal
tags are flagged about once in $2^{32}$ probes, which only costs time.

## 4. Exact recheck

One more pass collects the forests whose fingerprints were flagged, and computes their
polynomials exactly, in $128$-bit integers (`exact.hpp`). For a forest $F$ of order $n$, let
$Q_F(j)$ be the sum, over the labelings, of $t$ to the number of records among the $j$ largest
labels, so that $\mathrm{rec}_F=Q_F(n)$. Grafting $F$ onto a new root, which gives a tree of order
$N=n+1$, and taking the disjoint union of forests $F_1$ and $F_2$ of orders $n_1$ and $n-n_1$, give

$$
Q_{B_+(F)}(j)=(N-j)\thinspace Q_F(j)+t\sum_{i<j}Q_F(i),\qquad
Q_{F_1F_2}(j)=\sum_{j_1}\binom{j}{j_1}\binom{n-j}{n_1-j_1}Q_{F_1}(j_1)\thinspace Q_{F_2}(j-j_1).
$$

The coefficients count labelings, so they are below $28!<2^{99}$. Pairs with different
polynomials are counted as spurious, and non-isomorphic forests with the same polynomial are
reported as counterexamples.

## 5. Self-checks

In the first pass, `--self-test N` compares the fingerprint of every forest of order at most $N$
with its exact polynomial at $t_0$, and `--sample-shift B` does the same for about one in $2^B$ of
the larger forests. The exact polynomials are checked in turn: their coefficients add up to $n!$,
the lowest one is $n!/\prod_i|T_i|$, where the $T_i$ are the components, the top one is
$n!/\prod_v|\operatorname{sub}(v)|$ by the hook length formula, the mean number of records is
$\sum_v 1/d(v)$ (Proposition 6.12), and up to order $8$ they agree with the definition as a sum 
over all labelings.
`make test` runs a short example.
