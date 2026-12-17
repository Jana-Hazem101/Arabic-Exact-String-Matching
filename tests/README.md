# Correctness tests

Correctness checks are integrated into `main.cpp`.

For each pattern, every algorithm returns its complete ordered list of match positions. The program compares those lists against the brute-force reference, not merely the total number of matches. It checks UTF-8 byte and Unicode code-point representations and stops on any mismatch.

The same position-level verification is performed before timing full benchmarks, development/held-out query partitions, scaling experiments, and pattern-count ablations. Each experiment then performs one warm-up and five measured repetitions.
