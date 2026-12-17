# Analysis update — 17 December 2026

`Benchmark_Analysis_Report.docx` and its charts analyze only the original `results/benchmark.csv`. They remain valid as a record of the initial experiment, but their section titled “Next experimental priorities” predates the updated driver.

The updated `main.cpp` now implements:
- full ordered match-position comparison against brute force;
- individual timing rows for each measured repetition;
- deterministic development/held-out query partitions (not machine-learning training);
- corpus-prefix scaling at 25%, 50%, 75%, and 100%;
- pattern-count ablation.

The updated source passed an independent C++17 `-O2` compile and run, including the position-level checks and extended experiment paths. This is a code sanity check in a separate environment, not a benchmark result from the student's Windows/MSVC machine.

To obtain submission-machine results, build and run the updated project in Visual Studio Release. The generated files should appear under `results/extended/`. Inspect them before reporting any extended numerical results. The original `results/benchmark.csv` is preserved and must not be overwritten.
