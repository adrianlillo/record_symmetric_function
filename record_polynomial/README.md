# record_polynomial: checking that the record polynomial is a complete invariant of rooted forests

Conjecture 6.13 of the paper says that a rooted forest $F$ is determined, up to isomorphism, by
its record polynomial $\mathrm{rec}_F(t)=\sum_L t^{\mathrm{rec}(L)}$. It holds for all
70,082,143,979 rooted trees with at most 28 vertices and all forests with at most 27 vertices: no
two non-isomorphic ones of the same order have the same record polynomial. Record polynomials of
trees are reducible, so the conjecture does not reduce to trees, and forests are checked too. The
output of the two runs is in [RESULTS.md](RESULTS.md).

`record_polynomial_checker` generates every rooted tree and forest exactly once, and computes its fingerprint
$\mathrm{rec}_F(t_0)/n!$ modulo $2^{61}-1$. Different fingerprints prove different polynomials,
and every pair with equal fingerprints is rechecked with exact polynomials and canonical forms.
[METHOD.md](METHOD.md) explains how, and Section 8(a) of the paper summarizes it.

## Build and run

Requirements: Linux (or WSL2 on Windows), g++ 10 or newer (or clang) with OpenMP, and enough
memory for the fingerprint tables (`--memory-gb`; the runs below used 24 GB).

Run these commands from this directory. From the repository root, `make record_polynomial` or
`make -C record_polynomial` builds the same binary.

```sh
make            # Build build/record_polynomial_checker.
make test       # Quick self-checks (METHOD.md section 5), in a few seconds.
make clean      # Remove build/.
```

The two runs used for the verification:

    ./build/record_polynomial_checker --max-order 26 --memory-gb 24 --self-test 14
    ./build/record_polynomial_checker --max-tree-order 28 --max-forest-order 27 --min-order 27 --memory-gb 24 --sample-shift 24

## Options

`./build/record_polynomial_checker --help` lists all options. The main ones:

* `--max-order N`, or `--max-tree-order N` (<= 28) and `--max-forest-order N` (<= 27): orders
  checked. `--min-order N` stores and reports only the orders >= N; all smaller orders are still
  generated and counted.
* `--memory-gb G` (default: half the RAM) and `--passes R`: the fingerprint tables of each pass
  fit in G gigabytes, and R is by default the fewest passes that fit (METHOD.md section 3).
* `--self-test N` and `--sample-shift B` (default 22): every tree and forest of order <= N, and
  about one in $2^B$ of the larger ones, are checked against their exact polynomials (section 5).
* `--cache-order K`, `--threads N`, `--point T` (the evaluation point t0) and `--no-progress`.

## Output

On stdout: a header line with the settings, the number of passes and the size of the tables of
one pass (`table_GB`), then one line per stored order and kind,
`n=... trees=...` or `n=... forests=...`, followed by
`equal_fingerprint_pairs=... spurious=... counterexamples=...`. Here `equal_fingerprint_pairs`
counts the pairs with the same fingerprint, `spurious` those whose exact polynomials differ, and
`counterexamples` those with the same polynomial, each followed by a `COUNTEREXAMPLE` line with
both forests and their polynomial. A `self_test:` line gives the number of exact checks and of
failures, and `total_seconds=` ends the output.

On stderr: the time to build the cache, of each pass and, if any fingerprint was flagged, of the
exact recheck. A progress bar is drawn on the terminal (`/dev/tty`), never on stdout.

Exit status: 0 if there is no counterexample and every self-check passes, 2 if there is a
counterexample, and 1 if a self-check fails or an internal check stops the program (for
instance, a count that differs from A000081).

## Resources

The fingerprint tables take 4 bytes per slot, at load at most 0.7. With `--memory-gb 24`, the
first run uses 6 passes with 23.9 GB of tables, and the second 22 passes with 23.4 GB (the
`passes` and `table_GB` of their header lines). Each pass generates every tree and forest again.
No scratch disk is used. The computation took about 5.5 hours on a laptop with an Intel Core
i7-1360P and 32 GB of memory (Section 8(a) of the paper).

## Files

The sources are in `src/`.

* `common.hpp`: basic types, `MAX_ORDER`, `Kind`, `require`.
* `field.hpp`: arithmetic modulo $2^{61}-1$ and the polynomials $f_F$ (METHOD.md section 1).
* `trees.hpp`: tree encoding as parenthesis words, canonical forms, A000081 counts.
* `enumerate.hpp`: `Enumerator`, which produces every tree and forest exactly once (section 2).
* `store.hpp`: hash tables of fingerprint tags for one pass; flags repeats (section 3).
* `progress.hpp`: the progress bar.
* `exact.hpp`: exact polynomials, their validation, brute force (sections 4 and 5).
* `records.cpp`: the program: `Checker`, passes, exact recheck, self-checks, report.

## Results

The commands and the output of the two runs are in [RESULTS.md](RESULTS.md).
