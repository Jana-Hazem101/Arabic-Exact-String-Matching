# Dataset Documentation

## 1. Arabic corpus

- **File:** `quran-simple-plain.txt`
- **Source:** Tanzil Project — https://tanzil.net/download/
- **Downloaded text type:** Simple (Plain), as selected during collection.
- **Downloaded format:** Text with verse identifiers; the file uses records of the form `surah|ayah|verse text` and includes trailing comment lines.
- **Encoding:** UTF-8 (verified by successfully decoding the supplied file).
- **Original file size:** 1,344,496 bytes.
- **Use in the program:** The original file is not modified. At runtime, the program skips comment lines and extracts the third pipe-delimited field (verse text) into an in-memory corpus. Verse text is separated with newline characters.
- **Attribution and terms:** Tanzil Project, https://tanzil.net/. Tanzil permits verbatim copying and distribution, prohibits changing the Quran text, and requires clear source attribution and a link to Tanzil. The runtime extraction is a separate in-memory view for the experiment; the downloaded source file remains verbatim.

## 2. English corpus

- **Files:** `english-wikipedia-01.txt` through `english-wikipedia-20.txt`.
- **Source:** English Wikipedia article text copied manually from article pages.
- **Encoding:** UTF-8 (all 20 files were successfully decoded during project inspection).
- **Combined source-file size:** 176,154 bytes, excluding newline separators added when the program concatenates the files.
- **Use in the program:** Files are loaded in numeric filename order and joined with one newline after each file. Individual files remain unchanged.
- **Attribution/licensing:** Wikipedia article text is generally available under the Creative Commons Attribution-ShareAlike license indicated on the relevant page. Article-level title and URL metadata were not preserved in the current files; this is a documentation limitation that should be corrected if time permits. Do not invent missing article URLs or authors.
- **Corpus limitation:** The collection is small and heterogeneous. Some files are very short, and topics are not balanced. It should be described as a convenience sample, not as a representative sample of English Wikipedia.

## 3. Inventory recorded from the supplied project archive

| File group | Count | Total bytes |
|---|---:|---:|
| English Wikipedia text files | 20 | 176,154 |
| Tanzil Quran source file | 1 | 1,344,496 |
| README.md | 1 | 133 |
| **Total files in datasets folder** | **22** | **1,520,783** |

The folder Properties dialog reported 1,520,783 bytes across 22 files. The values above match the supplied project archive. `README.md` is documentation, not corpus data.

## 4. Searchable corpus views

The program constructs these in-memory views without editing source files:

1. **Arabic:** verse-text field only; surah and ayah identifiers and trailing comment lines are excluded.
2. **English:** all 20 article files concatenated in filename order, with newline separators.
3. **UTF-8 byte representation:** raw UTF-8 bytes of each searchable corpus.
4. **Unicode code-point representation:** strict UTF-8 decoding to Unicode scalar values.

No normalization, case folding, diacritic removal, punctuation removal, or transliteration is performed. Therefore, Arabic patterns must match the same diacritics and characters as the source corpus.

## 5. Patterns

The fixed exact-match patterns used by the current benchmark are listed in [`PATTERNS.md`](PATTERNS.md). They were selected as literal substrings of the collected corpora. This small pattern set is suitable for a first correctness and runtime check but is not enough to support broad generalization claims.
