# Final Submission Checklist — 17 December 2026

## Completed and supported by available evidence
- [x] C++17 implementations: KMP, Boyer–Moore–Horspool, Aho–Corasick, brute-force reference, and `std::search` baseline.
- [x] Arabic Tanzil corpus and one concatenated English corpus made from 20 Wikipedia text files.
- [x] Original `results/benchmark.csv` retained as a separate baseline.
- [x] Extended experiment output files received and inspected: individual benchmark timings, summary, scaling timings, ablation timings, and experiment notes.
- [x] Extended experiment run reported `EXTENDED EXPERIMENTS: PASS` on the user's Windows machine; both Arabic and English position-level correctness checks passed.
- [x] Extended run uses one warm-up and five measured repetitions; timing includes per-call preprocessing.
- [x] Hardware/software details recorded: Intel Core i7-6820HQ @ 2.70 GHz; 15.88 GB RAM; Windows 11 Pro build 22631; Visual Studio Build Tools 2026; MSVC toolset 14.50.35717.
- [x] Updated Word and PDF drafts generated.
- [x] Updated LIPIcs LaTeX source generated with extended results and machine details.

## Must verify before submission
- [ ] Confirm active Visual Studio/CMake configuration is x64-Release and compiler optimization is `/O2` (do not infer solely from installed toolset).
- [ ] Confirm the updated Word and PDF contain the same final results and no pending-draft statements; verify page count remains within course requirement.
- [ ] Compile the updated `.tex` using the official `lipics-v2021.cls` template. The class was unavailable in the current editing environment, so no compiled PDF from the updated `.tex` is claimed.
- [ ] Check the final ZIP contains source, datasets/documentation, original and extended results, analysis, paper files, presentation, README, and AI usage statement.
- [ ] Ensure `.vs/`, `out/`, executables, `.pdb`, `.ilk`, and private files are excluded.
- [ ] If GitHub is required: create/use a public repository, upload the final package contents, and verify it opens without login.
- [ ] Update this checklist after the remaining checks; do not mark unverified items complete.

## Academic honesty notes
- The development/held-out split is a deterministic query-set split, not ML training.
- The 20 English Wikipedia files form one concatenated corpus, not 20 independent datasets.
- Results are descriptive; do not claim statistical significance from five repetitions or median/IQR alone.
- Throughput uses original UTF-8 bytes, including code-point mode; do not call it codepoints/sec.
- Timing includes per-call preprocessing (KMP/BMH tables and Aho–Corasick automaton construction).
- The original `results/benchmark.csv` must remain unchanged.
