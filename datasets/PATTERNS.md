# Exact-match patterns used in the initial benchmark

The patterns below are searched literally. No normalization or diacritic removal is applied.

## Arabic — Tanzil Quran text

1. `بِسْمِ اللَّهِ الرَّحْمَٰنِ الرَّحِيمِ`
2. `الْحَمْدُ لِلَّهِ رَبِّ الْعَالَمِينَ`
3. `الرَّحْمَٰنِ الرَّحِيمِ`
4. `مَالِكِ يَوْمِ الدِّينِ`

## English — collected Wikipedia text

1. `A radiation oncologist`
2. `Humanitarian Law Project`
3. `Bradford City`
4. `Mariah Carey singles discography`
5. `Day of Reconciliation`

## Limitations

These are fixed, hand-selected patterns from the current convenience corpora. The current experiment does not claim that they represent typical user queries or all Arabic/English text. The program checks the occurrence totals of every algorithm against a brute-force reference before benchmarking.
