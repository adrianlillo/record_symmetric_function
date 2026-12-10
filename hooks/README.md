# hooks: checking the hook-coefficient conjecture

Conjecture 6.9 of the paper says that a rooted tree is determined, up to isomorphism, by the
expected numbers of bonsai trees of each order in a uniformly random labeling, or equivalently
(the paragraph after Remark 7.8) by its hook coefficients $H_2,\dots,H_n$, the coefficients of
$\kappa_{(k,1^{n-k})}$ in the commutative record symmetric function. The program checks that it holds for all
8,991,343,381 rooted trees with at most 26 vertices. This also confirms Conjecture 6.8 for these trees. The output of the run is in
[RESULTS.md](RESULTS.md).

`hooks_checker` generates every rooted tree of each order exactly once, computes its hook coefficients by Corollary 7.7, and compares them, first by $(H_2,H_3,H_4)$.
[METHOD.md](METHOD.md) explains the reasoning behind the code.

## Build and run

Requirements: GNU Make and a C++20 compiler with OpenMP support (e.g. `g++` 10 or newer).

Run these commands from this directory. From the repository root, `make hooks` or
`make -C hooks` builds the same binary.

```sh
make                            # Build build/hooks_checker.
make test                       # Quick self-checks (METHOD.md section 5), in a few seconds.
make clean                      # Remove build/ and generated scratch data under hook_scratch/.
```

For a custom scratch directory: `make clean SCRATCH_DIR=path/to/scratch`.

The run used for the verification:

    ./build/hooks_checker --max-order 26    # TODO: confirm the exact command

## Options

`./build/hooks_checker --help` lists all options:

* `--max-order N` (1..26, default 18) and `--min-order N` (default 1): orders checked. Orders
  below `--min-order` are generated, but not checked.
* `--cache-order K` (0..18, default 18): trees of order <= K are cached (METHOD.md section 1).
* `--stream-from N` (default 22): orders >= N that are also above the cache order go through
  disk buckets (section 3).
* `--threads N` (default: all) and `--scratch PATH` (default `hook_scratch`): each run creates
  its own timestamped folder under PATH, relative to the current directory.
* `--no-progress`: no progress bar.

## Output

On stdout: a header line with the settings, then one line per order,
`n=... trees=... candidate_pairs=... counterexamples=... seconds=...`. Here `candidate_pairs`
counts the pairs with the same $(H_2,H_3,H_4)$, whose full vectors are then compared, and
`counterexamples` the trees whose full vector equals that of an earlier tree, each followed by
a `witness` line with both trees. `total_seconds=` ends the output.

On stderr: the scratch folder, and one line for each order below `--min-order` while it is prepared.
A progress bar, one line per order, is drawn on the terminal (`/dev/tty`), never on stdout, as in
`record_polynomial`. Its estimates are rough: with disk buckets, the second half of an order
(comparing) usually goes faster than the first (evaluating). With `--no-progress`, or without a
terminal, the progress of the largest orders goes to stderr as lines instead.

Exit status: 0 if no two trees have the same vector, 2 if two do (the run stops at that order),
and 1 if an internal check stops the program (for instance, a count that differs from A000081).

## Resources

The run took about 2 hours on a laptop with an Intel Core i7-1360P and 32 GB of memory
(Section 8(a) of the paper). At n = 26 it needs about 184 GB of scratch disk, 32 bytes per tree
of the order being checked (66 GB at n = 25), and the files are deleted as they are read. It also
needs about 30 GB of memory: 25.9 GB for the trees of the orders below 26, which are kept at 8
bytes each, about 3.3 GB for the cache of the orders up to 18, and one bucket file at a time.

## Files

The sources are in `src/`, and the self-checks in `test/`.

* `checker.hpp`: constants (`MAX_ORDER`, `PREFIX`, `SCALE`), the notation, `Evaluation`,
  `CachedTree` and `Checker` (METHOD.md sections 1 and 4).
* `trees.cpp`: tree codes, children, enumeration, A000081 counts (section 2).
* `hooks.cpp`: `evaluate`, the hook coefficients of a tree, and the cache (section 1).
* `separation.cpp`: comparison of the hook vectors, in memory or through disk buckets
  (section 3).
* `progress.hpp`: the progress bar, adapted from `record_polynomial`.
* `main.cpp`: the program: options, the loop over the orders, report.
* `test/selftest.cpp`: the self-checks, built and run by `make test` (section 5).

## Results

The command and the output of the run are in [RESULTS.md](RESULTS.md).
