# record_symmetric_function

Requires GNU Make and a C++20 compiler with OpenMP support (e.g. `g++`).

```sh
make        # Build build/checker.
make clean  # Remove build/ and generated scratch data under hook_scratch/.
```

For a custom scratch directory: `make clean SCRATCH_DIR=path/to/scratch`.
