# Benchmark protocol

The benchmark driver is integrated into `main.cpp`.

- One warm-up and five measured repetitions per experiment.
- Full benchmark saves each individual timing and a median/IQR summary.
- Full benchmark repetitions are measured in blocks; method order rotates between blocks.
- Preprocessing is included in timed calls.
- Throughput uses original UTF-8 corpus bytes, including for Unicode code-point mode.
- New outputs are written to `results/extended/`.
- The original `results/benchmark.csv` is preserved and never opened for writing by the updated program.

See the root `README.md` and `results/extended/EXPERIMENT_NOTES.txt` for the split, scaling, ablation, and statistical-analysis caveats.
