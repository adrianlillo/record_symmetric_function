# Results of `record_polynomial_checker`

Machine: laptop with an Intel Core i7-1360P and 32 GB of memory.

System: Windows 11

Compiler: g++ 16.2.0 from MSYS2

Run time: about 5.5 hours

Each run prints one line per stored order and kind. `counterexamples=0` on every line means
that no two non-isomorphic trees, and no two non-isomorphic forests with at least two
components, of that order share a record polynomial. Trees and forests never share one
(METHOD.md section 3). Together, the two runs check Conjecture 6.13 of the paper for trees of
order <= 28 and forests of order <= 27.

Across both runs, the `trees=` values add up to 70,082,143,979, the number of rooted trees with
at most 28 vertices quoted in the paper. The `forests=` values add up to 45,007,066,268. Together
with the 25,075,077,710 trees of order <= 27, these are the 70,082,143,978 nonempty forests with
at most 27 vertices quoted in Section 8(a).

## Trees of order $\leq 28$ and forests of order $\leq 27$

Every tree and forest of order <= 14 is also checked against its exact polynomial.

    ./build/record_polynomial_checker --max-order 26 --memory-gb 24 --self-test 14 --sample-shift 24

```text
max_tree_order=28 max_forest_order=27 min_order=1 cache_order=18 threads=16 passes=28 table_GB=23.5 prime=2^61-1 point=379978648522644766 self_test=14 sample_shift=24
n=1 trees=1 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=2 trees=1 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=3 trees=2 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=4 trees=4 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=5 trees=9 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=6 trees=20 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=7 trees=48 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=8 trees=115 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=9 trees=286 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=10 trees=719 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=11 trees=1842 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=12 trees=4766 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=13 trees=12486 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=14 trees=32973 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=15 trees=87811 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=16 trees=235381 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=17 trees=634847 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=18 trees=1721159 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=19 trees=4688676 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=20 trees=12826228 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=21 trees=35221832 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=22 trees=97055181 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=23 trees=268282855 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=24 trees=743724984 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=25 trees=2067174645 equal_fingerprint_pairs=1 spurious=1 counterexamples=0
n=26 trees=5759636510 equal_fingerprint_pairs=3 spurious=3 counterexamples=0
n=27 trees=16083734329 equal_fingerprint_pairs=58 spurious=58 counterexamples=0
n=28 trees=45007066269 equal_fingerprint_pairs=402 spurious=402 counterexamples=0
n=2 forests=1 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=3 forests=2 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=4 forests=5 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=5 forests=11 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=6 forests=28 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=7 forests=67 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=8 forests=171 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=9 forests=433 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=10 forests=1123 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=11 forests=2924 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=12 forests=7720 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=13 forests=20487 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=14 forests=54838 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=15 forests=147570 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=16 forests=399466 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=17 forests=1086312 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=18 forests=2967517 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=19 forests=8137552 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=20 forests=22395604 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=21 forests=61833349 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=22 forests=171227674 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=23 forests=475442129 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=24 forests=1323449661 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=25 forests=3692461865 equal_fingerprint_pairs=0 spurious=0 counterexamples=0
n=26 forests=10324097819 equal_fingerprint_pairs=19 spurious=19 counterexamples=0
n=27 forests=28923331940 equal_fingerprint_pairs=175 spurious=175 counterexamples=0
self_test: 141082 trees and forests of order <= 14 and a sample of 6968 larger ones checked against exact polynomials, failures=0
total_seconds=2.67e+04
```
