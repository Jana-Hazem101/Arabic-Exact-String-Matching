# Arabic Exact String Matching — Algorithms Course Project

**Course:** Algorithms  
**Topic:** Exact String Matching on Arabic  
**Language:** C++17

## Current implementation

The project implements:
- Knuth–Morris–Pratt (KMP)
- Boyer–Moore–Horspool (BMH)
- Aho–Corasick
- Brute-force reference
- C++ standard-library baseline (`std::search`)

Both UTF-8 byte sequences and Unicode code-point sequences are evaluated. The source corpora are not modified; the program creates searchable in-memory views.

## Important preservation rule

The original `results/benchmark.csv` is the record of the initial experiment. **The updated program does not overwrite it.** All new experiment outputs are written under `results/extended/`.

Do not delete or replace the original CSV. Keep the initial and extended results separate in the paper.

## Build and run in Visual Studio

1. Open the folder containing `CMakeLists.txt` in Visual Studio.
2. Select `x64-Release` (the supplied CMake configuration is `RelWithDebInfo` and enables `/O2`).
3. Choose **Build → Rebuild All**.
4. Run `algorithms_project` with **Ctrl+F5**.
5. Wait until the console reports `EXTENDED EXPERIMENTS: PASS`.

The program locates `datasets/` using the compile-time project directory. It creates `results/extended/` automatically.

## New experiment outputs

| File | Contents |
|---|---|
| `benchmark_individual_timings.csv` | One row per algorithm and measured repetition for full and query-split benchmarks |
| `benchmark_summary.csv` | Median, IQR, match count, and original-byte throughput |
| `scaling_individual_timings.csv` | Individual timings at 25%, 50%, 75%, and 100% corpus prefixes |
| `ablation_individual_timings.csv` | Individual timings while increasing the number of searched patterns |
| `EXPERIMENT_NOTES.txt` | Protocol, definitions, and interpretation cautions |

Each experiment performs one warm-up and five measured repetitions. Full and query-split benchmark repetitions are organized in blocks; algorithm order rotates across blocks to reduce fixed-order bias. The repetition number can therefore be used as a cautious pairing key for paired analysis. Five pairs are still a very small sample.

## Correctness verification

Correctness now compares the complete ordered list of match positions for every pattern against brute force. This is stronger than comparing only total match counts. It checks:
- Every algorithm
- Both datasets
- UTF-8 byte and Unicode code-point representations
- Full, development-query, held-out-query, scaling, and ablation runs

A mismatch stops the program with an error before that experiment is accepted.

## Experimental design notes

### Development / held-out query split

The fixed patterns are divided deterministically: the first floor(3n/4) patterns form the development query set, and the remaining patterns form the held-out query set. These are query partitions, not machine-learning training data. Exact string-matching algorithms do not learn model parameters. Describe this accurately in the paper; do not claim ML training.

### Scaling

The same fixed pattern set is searched in prefixes representing 25%, 50%, 75%, and 100% of each corpus. UTF-8 prefix boundaries are adjusted so that a multibyte code point is not cut in half. This is a within-corpus scaling experiment, not a collection of independent datasets.

### Ablation

The number of searched patterns is varied from one pattern to the full pattern set while holding the corpus and representation fixed. This is a pattern-count ablation that helps show the effect of query-set size, especially for the multi-pattern Aho–Corasick method.

### Timing scope and throughput

The timed call includes per-call preprocessing (KMP/BMH tables and Aho–Corasick automaton construction) as well as searching. Throughput is calculated from the original UTF-8 corpus byte size, including in code-point mode. Do not label it code-points/second.

### Statistical analysis

The individual full-benchmark observations are saved. The same repetition number identifies a measurement block, and method order rotates between blocks. A paired test may be explored, but with only five pairs its power is limited; report the sample size and test assumptions. Do not infer statistical significance from medians and IQR alone.

## Dataset documentation and limitations

See `datasets/DATASET_DOCUMENTATION.md` and `datasets/PATTERNS.md`. The Arabic corpus is the Tanzil verse-text view. The English corpus concatenates 20 collected Wikipedia text files and is a small convenience sample, not a representative Wikipedia benchmark. Pattern sets are fixed and hand-selected. No normalization, case folding, diacritic removal, punctuation removal, or transliteration is applied.

## Reproducibility record

Before writing the paper, record the actual submission machine's:
- CPU model and RAM
- Windows version
- Visual Studio and MSVC compiler versions
- Selected CMake configuration and optimization flags
- Date/time of the final run

Use the CSV files generated on the submission machine. Do not report the independent compiler sanity-check as a result from the submission computer.
