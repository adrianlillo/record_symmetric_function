# Computations for "Record partitions determine rooted forests"

Code for the two computations of Section 8(a) of

> Adrián Lillo and Mercedes Rosas, *Record partitions determine rooted forests: a Hopf-algebraic
> approach*, [arXiv:TODO](https://arxiv.org/abs/TODO).

Theorem numbers refer to the arXiv version. The version of this repository that goes with the
paper is tagged `paper-v1`.

[`hooks/`](hooks/): Conjecture 6.9 holds for all 8,991,343,381 rooted trees with at most 26
vertices. No two of them have the same hook coefficients, or equivalently the same expected
numbers of bonsai trees of each order, which also confirms Conjecture 6.8 for these trees. The
conjecture fails for forests (Remark 6.10), so only trees are checked. Output:
[hooks/RESULTS.md](hooks/RESULTS.md).

[`record_polynomial/`](record_polynomial/): Conjecture 6.13 holds for all 70,082,143,979 rooted
trees with at most 28 vertices and all forests with at most 27 vertices. No two non-isomorphic
ones of the same order have the same record polynomial $\sum_L t^{\mathrm{rec}(L)}$. Record
polynomials of trees are reducible, so the conjecture does not reduce to trees, and forests are
checked too. Output: [record_polynomial/RESULTS.md](record_polynomial/RESULTS.md).



Both checks use exact arithmetic and are exhaustive within their range. Every tree and forest is generated exactly once, and the counts are
checked against A000081. 
The two programs share no code. The reasoning behind each is in its folder's METHOD.md.

## Build

Requirements: GNU Make and g++ 10 or newer (or clang) with C++20 and OpenMP. `record_polynomial`
also needs Linux (or WSL2 on Windows).

```sh
make           # builds hooks/build/hooks_checker and record_polynomial/build/record_polynomial_checker
make hooks     # or only one of them
make record_polynomial
make test      # quick self-checks of both programs
make clean
```

## Running

The full runs took about 2 hours (`hooks`) and 5.5 hours (`record_polynomial`) on a laptop with an
Intel Core i7-1360P and 32 GB of memory. `hooks` at n = 26 also needs about 184 GB of scratch disk.
The exact commands are in each RESULTS.md. 

## License

MIT, see [LICENSE](LICENSE).
