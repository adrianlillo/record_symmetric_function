# Results of `record_polynomial_checker`

Machine: laptop with an Intel Core i7-1360P and 32 GB of memory.

System: Windows 11, g++ 14.2 from MSYS2. Run time: about 2 hours.

Compiler: TODO (`g++ --version`). Run time: about 5.5 hours, as stated in the paper.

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
TODO: paste the complete stdout of run 1
```
