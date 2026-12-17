#include <algorithm>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <vector>

namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;
using Positions = std::vector<size_t>;
using AllMatches = std::vector<Positions>;

#ifndef PROJECT_SOURCE_DIR
#define PROJECT_SOURCE_DIR "."
#endif

struct Dataset {
    std::string name;
    std::string bytes;
    std::vector<std::string> patterns;
};

static std::u32string decodeUtf8(const std::string& s) {
    std::u32string out;
    for (size_t i = 0; i < s.size();) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        char32_t cp = 0; size_t n = 0;
        if (c <= 0x7F) { cp = c; n = 1; }
        else if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; n = 2; }
        else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; n = 3; }
        else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; n = 4; }
        else throw std::runtime_error("Invalid UTF-8 leading byte at offset " + std::to_string(i));
        if (i + n > s.size()) throw std::runtime_error("Truncated UTF-8 sequence at end of input");
        for (size_t k = 1; k < n; ++k) {
            unsigned char t = static_cast<unsigned char>(s[i + k]);
            if ((t & 0xC0) != 0x80) throw std::runtime_error("Invalid UTF-8 continuation byte");
            cp = (cp << 6) | (t & 0x3F);
        }
        if ((n == 2 && cp < 0x80) || (n == 3 && cp < 0x800) ||
            (n == 4 && cp < 0x10000) || cp > 0x10FFFF ||
            (cp >= 0xD800 && cp <= 0xDFFF))
            throw std::runtime_error("Invalid UTF-8 code point at offset " + std::to_string(i));
        out.push_back(cp);
        i += n;
    }
    return out;
}

static std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) throw std::runtime_error("Cannot open dataset file: " + p.string());
    std::ostringstream ss; ss << in.rdbuf();
    std::string s = ss.str();
    if (s.size() >= 3 && static_cast<unsigned char>(s[0]) == 0xEF &&
        static_cast<unsigned char>(s[1]) == 0xBB && static_cast<unsigned char>(s[2]) == 0xBF)
        s.erase(0, 3);
    return s;
}

static std::string loadEnglish(const fs::path& dir) {
    std::string corpus;
    for (int i = 1; i <= 20; ++i) {
        std::ostringstream name;
        name << "english-wikipedia-" << std::setw(2) << std::setfill('0') << i << ".txt";
        corpus += readFile(dir / name.str());
        corpus.push_back('\n');
    }
    return corpus;
}

static std::string loadQuranTextOnly(const fs::path& dir) {
    std::string raw = readFile(dir / "quran-simple-plain.txt");
    std::istringstream lines(raw);
    std::string line, corpus;
    while (std::getline(lines, line)) {
        if (line.empty() || line[0] == '#') continue;
        size_t first = line.find('|');
        size_t second = first == std::string::npos ? std::string::npos : line.find('|', first + 1);
        if (second == std::string::npos)
            throw std::runtime_error("Unexpected Quran line format; expected surah|ayah|text");
        corpus += line.substr(second + 1);
        corpus.push_back('\n');
    }
    return corpus;
}

template<class Seq>
static Positions bruteForcePositions(const Seq& text, const Seq& pat) {
    Positions out;
    if (pat.empty() || pat.size() > text.size()) return out;
    for (size_t i = 0; i + pat.size() <= text.size(); ++i)
        if (std::equal(pat.begin(), pat.end(),
                       text.begin() + static_cast<typename Seq::difference_type>(i)))
            out.push_back(i);
    return out;
}

template<class Seq>
static Positions kmpPositions(const Seq& text, const Seq& pat) {
    Positions out;
    if (pat.empty() || pat.size() > text.size()) return out;
    std::vector<size_t> lps(pat.size(), 0);
    for (size_t i = 1, len = 0; i < pat.size();) {
        if (pat[i] == pat[len]) lps[i++] = ++len;
        else if (len) len = lps[len - 1];
        else lps[i++] = 0;
    }
    for (size_t i = 0, j = 0; i < text.size();) {
        if (text[i] == pat[j]) {
            ++i; ++j;
            if (j == pat.size()) {
                out.push_back(i - j);
                j = lps[j - 1];
            }
        } else if (j) j = lps[j - 1];
        else ++i;
    }
    return out;
}

template<class Seq>
static Positions bmhPositions(const Seq& text, const Seq& pat) {
    Positions out;
    const size_t m = pat.size(), n = text.size();
    if (m == 0 || m > n) return out;
    std::unordered_map<typename Seq::value_type, size_t> shift;
    for (size_t i = 0; i + 1 < m; ++i) shift[pat[i]] = m - 1 - i;
    size_t pos = 0;
    while (pos <= n - m) {
        size_t j = m;
        while (j > 0 && pat[j - 1] == text[pos + j - 1]) --j;
        if (j == 0) out.push_back(pos);
        auto it = shift.find(text[pos + m - 1]);
        pos += (it == shift.end() ? m : it->second);
    }
    return out;
}

template<class Symbol>
class AhoCorasick {
    struct Node {
        std::unordered_map<Symbol, int> next;
        int fail = 0;
        std::vector<size_t> output;
    };
    std::vector<Node> nodes{1};
    std::vector<size_t> lengths;
public:
    explicit AhoCorasick(const std::vector<std::basic_string<Symbol>>& patterns) {
        lengths.reserve(patterns.size());
        for (size_t id = 0; id < patterns.size(); ++id) {
            const auto& p = patterns[id];
            lengths.push_back(p.size());
            if (p.empty()) continue;
            int state = 0;
            for (Symbol c : p) {
                auto it = nodes[state].next.find(c);
                if (it == nodes[state].next.end()) {
                    int nextState = static_cast<int>(nodes.size());
                    nodes[state].next[c] = nextState;
                    nodes.emplace_back();
                    state = nextState;
                } else state = it->second;
            }
            nodes[state].output.push_back(id);
        }
        std::vector<int> q;
        for (const auto& edge : nodes[0].next) {
            nodes[edge.second].fail = 0;
            q.push_back(edge.second);
        }
        for (size_t h = 0; h < q.size(); ++h) {
            int v = q[h];
            for (const auto& edge : nodes[v].next) {
                Symbol c = edge.first;
                int u = edge.second;
                int f = nodes[v].fail;
                while (f && !nodes[f].next.count(c)) f = nodes[f].fail;
                auto it = nodes[f].next.find(c);
                nodes[u].fail = (it != nodes[f].next.end() && it->second != u) ? it->second : 0;
                const auto& inherited = nodes[nodes[u].fail].output;
                nodes[u].output.insert(nodes[u].output.end(), inherited.begin(), inherited.end());
                q.push_back(u);
            }
        }
    }

    AllMatches search(const std::basic_string<Symbol>& text) const {
        AllMatches found(lengths.size());
        int state = 0;
        for (size_t i = 0; i < text.size(); ++i) {
            Symbol c = text[i];
            while (state && !nodes[state].next.count(c)) state = nodes[state].fail;
            auto it = nodes[state].next.find(c);
            if (it != nodes[state].next.end()) state = it->second;
            for (size_t id : nodes[state].output)
                if (lengths[id] > 0 && i + 1 >= lengths[id])
                    found[id].push_back(i + 1 - lengths[id]);
        }
        return found;
    }
};

template<class Seq>
static Positions libraryPositions(const Seq& text, const Seq& pat) {
    Positions out;
    if (pat.empty()) return out;
    auto it = text.begin();
    while (it != text.end()) {
        it = std::search(it, text.end(), pat.begin(), pat.end());
        if (it == text.end()) break;
        out.push_back(static_cast<size_t>(std::distance(text.begin(), it)));
        ++it; // permit overlapping matches
    }
    return out;
}

template<class Seq>
static AllMatches bruteAll(const Seq& text, const std::vector<Seq>& patterns) {
    AllMatches all;
    for (const auto& p : patterns) all.push_back(bruteForcePositions(text, p));
    return all;
}

template<class Seq>
static std::vector<std::pair<std::string, std::function<AllMatches()>>>
makeMethods(const Seq& text, const std::vector<Seq>& patterns) {
    std::vector<std::pair<std::string, std::function<AllMatches()>>> methods;
    methods.push_back({"BruteForce_reference", [&] { return bruteAll(text, patterns); }});
    methods.push_back({"KMP", [&] {
        AllMatches all; for (const auto& p : patterns) all.push_back(kmpPositions(text, p)); return all;
    }});
    methods.push_back({"BMH", [&] {
        AllMatches all; for (const auto& p : patterns) all.push_back(bmhPositions(text, p)); return all;
    }});
    methods.push_back({"Aho_Corasick", [&] {
        AhoCorasick<typename Seq::value_type> ac(patterns); return ac.search(text);
    }});
    methods.push_back({"C++_standard_library", [&] {
        AllMatches all; for (const auto& p : patterns) all.push_back(libraryPositions(text, p)); return all;
    }});
    return methods;
}

static double median(std::vector<double> values) {
    if (values.empty()) return 0.0;
    std::sort(values.begin(), values.end());
    size_t n = values.size();
    return n % 2 ? values[n / 2] : (values[n / 2 - 1] + values[n / 2]) / 2.0;
}

static double iqr(const std::vector<double>& values) {
    if (values.size() < 4) return 0.0;
    std::vector<double> s = values;
    std::sort(s.begin(), s.end());
    std::vector<double> lower(s.begin(), s.begin() + s.size() / 2);
    std::vector<double> upper(s.begin() + (s.size() + 1) / 2, s.end());
    return median(upper) - median(lower);
}

template<class Seq>
static void runTimedExperiment(const std::string& dataset, const std::string& representation,
                               const std::string& split, const std::string& experiment,
                               const Seq& text, const std::vector<Seq>& patterns,
                               size_t corpusBytes, std::ofstream& detail, std::ofstream& summary) {
    const AllMatches reference = bruteAll(text, patterns);
    auto methods = makeMethods(text, patterns);
    std::vector<std::vector<double>> times(methods.size());
    size_t totalMatches = 0;
    for (const auto& positions : reference) totalMatches += positions.size();

    // Validate and warm up every method before collecting measurements.
    for (auto& method : methods) {
        if (method.second() != reference)
            throw std::runtime_error("Position-level correctness mismatch: " + dataset + "/" +
                                     representation + "/" + method.first + "/" + experiment);
        (void)method.second();
    }

    // Each repetition is a measurement block. Rotate method order to reduce fixed-order bias,
    // allowing observations with the same repetition number to be treated as paired cautiously.
    for (int r = 1; r <= 5; ++r) {
        for (size_t offset = 0; offset < methods.size(); ++offset) {
            size_t idx = (static_cast<size_t>(r - 1) + offset) % methods.size();
            auto start = Clock::now();
            AllMatches result = methods[idx].second();
            auto stop = Clock::now();
            if (result != reference)
                throw std::runtime_error("Correctness changed during timing for " + methods[idx].first);
            double ms = std::chrono::duration<double, std::milli>(stop - start).count();
            times[idx].push_back(ms);
            detail << dataset << ',' << representation << ',' << split << ',' << experiment << ','
                   << methods[idx].first << ',' << patterns.size() << ',' << text.size() << ','
                   << corpusBytes << ',' << totalMatches << ',' << r << ','
                   << std::fixed << std::setprecision(6) << ms << '\n';
        }
    }

    for (size_t idx = 0; idx < methods.size(); ++idx) {
        double med = median(times[idx]), spread = iqr(times[idx]);
        double mib = med > 0.0 ? (static_cast<double>(corpusBytes) / (1024.0 * 1024.0)) / (med / 1000.0) : 0.0;
        summary << dataset << ',' << representation << ',' << split << ',' << experiment << ','
                << methods[idx].first << ',' << patterns.size() << ',' << text.size() << ','
                << corpusBytes << ',' << totalMatches << ",5," << std::fixed
                << std::setprecision(6) << med << ',' << spread << ',' << mib << '\n';
    }
}

template<class Seq>
static std::vector<Seq> convertPatterns(const std::vector<std::string>& patterns) {
    std::vector<Seq> out;
    for (const auto& p : patterns) {
        if constexpr (std::is_same<Seq, std::string>::value) out.push_back(p);
        else out.push_back(decodeUtf8(p));
    }
    return out;
}

static fs::path findProjectDir() {
    fs::path p = fs::path(PROJECT_SOURCE_DIR);
    if (fs::exists(p / "datasets")) return p;
    p = fs::current_path();
    for (int i = 0; i < 8; ++i) {
        if (fs::exists(p / "datasets")) return p;
        if (!p.has_parent_path()) break;
        p = p.parent_path();
    }
    throw std::runtime_error("Could not locate datasets folder.");
}


int main() {
    try {
        fs::path root = findProjectDir();
        fs::path dataDir = root / "datasets";
        fs::path outDir = root / "results" / "extended";
        fs::create_directories(outDir);

        Dataset ar;
        ar.name = "Arabic_Tanzil";
        ar.bytes = loadQuranTextOnly(dataDir);
        ar.patterns = {
            u8"بِسْمِ اللَّهِ الرَّحْمَٰنِ الرَّحِيمِ",
            u8"الْحَمْدُ لِلَّهِ رَبِّ الْعَالَمِينَ",
            u8"الرَّحْمَٰنِ الرَّحِيمِ",
            u8"مَالِكِ يَوْمِ الدِّينِ"
        };
        Dataset en;
        en.name = "English_Wikipedia_20_articles";
        en.bytes = loadEnglish(dataDir);
        en.patterns = {
            "A radiation oncologist", "Humanitarian Law Project", "Bradford City",
            "Mariah Carey singles discography", "Day of Reconciliation"
        };

        std::ofstream detail(outDir / "benchmark_individual_timings.csv");
        std::ofstream summary(outDir / "benchmark_summary.csv");
        std::ofstream scaling(outDir / "scaling_individual_timings.csv");
        std::ofstream ablation(outDir / "ablation_individual_timings.csv");
        if (!detail || !summary || !scaling || !ablation)
            throw std::runtime_error("Could not create one or more extended result CSV files.");

        detail << "dataset,representation,split,experiment,algorithm,pattern_count,text_units,corpus_bytes,matches,repetition,runtime_ms\n";
        summary << "dataset,representation,split,experiment,algorithm,pattern_count,text_units,corpus_bytes,matches,repetitions,median_ms,iqr_ms,throughput_mib_per_s\n";
        scaling << "dataset,representation,text_percent,algorithm,pattern_count,text_units,corpus_bytes,matches,repetition,runtime_ms\n";
        ablation << "dataset,representation,pattern_count,algorithm,text_units,corpus_bytes,matches,repetition,runtime_ms\n";

        std::cout << "Extended Arabic/English exact string matching experiments\n";
        std::cout << "Position-level correctness; one warm-up; five measured repetitions.\n";
        std::cout << "Original results/benchmark.csv will NOT be modified.\n\n";

        for (const Dataset& d : {ar, en}) {
            std::u32string cpText = decodeUtf8(d.bytes);
            std::vector<std::string> bytePatterns = d.patterns;
            std::vector<std::u32string> cpPatterns = convertPatterns<std::u32string>(d.patterns);

            runTimedExperiment(d.name, "UTF8_bytes", "all_patterns", "full_benchmark",
                               d.bytes, bytePatterns, d.bytes.size(), detail, summary);
            runTimedExperiment(d.name, "Unicode_codepoints", "all_patterns", "full_benchmark",
                               cpText, cpPatterns, d.bytes.size(), detail, summary);

            size_t devCount = std::max<size_t>(1, (d.patterns.size() * 3) / 4);
            if (devCount >= d.patterns.size() && d.patterns.size() > 1) devCount = d.patterns.size() - 1;
            std::vector<std::string> devB(d.patterns.begin(), d.patterns.begin() + devCount);
            std::vector<std::string> heldB(d.patterns.begin() + devCount, d.patterns.end());
            std::vector<std::u32string> devC(cpPatterns.begin(), cpPatterns.begin() + devCount);
            std::vector<std::u32string> heldC(cpPatterns.begin() + devCount, cpPatterns.end());
            runTimedExperiment(d.name, "UTF8_bytes", "development_queries", "query_split",
                               d.bytes, devB, d.bytes.size(), detail, summary);
            runTimedExperiment(d.name, "UTF8_bytes", "held_out_queries", "query_split",
                               d.bytes, heldB, d.bytes.size(), detail, summary);
            runTimedExperiment(d.name, "Unicode_codepoints", "development_queries", "query_split",
                               cpText, devC, d.bytes.size(), detail, summary);
            runTimedExperiment(d.name, "Unicode_codepoints", "held_out_queries", "query_split",
                               cpText, heldC, d.bytes.size(), detail, summary);

            // Scaling and pattern-count ablation, with a fixed query prefix for reproducibility.
            const int percentages[] = {25, 50, 75, 100};
            for (int pct : percentages) {
                size_t end = d.bytes.size() * static_cast<size_t>(pct) / 100;
                while (end > 0 && end < d.bytes.size() &&
                       (static_cast<unsigned char>(d.bytes[end]) & 0xC0) == 0x80) --end;
                std::string prefix = d.bytes.substr(0, end);
                std::u32string prefixCp = decodeUtf8(prefix);
                auto runScale = [&](const auto& text, const auto& pats, const std::string& rep, size_t byteCount) {
                    auto methods = makeMethods(text, pats);
                    AllMatches reference = bruteAll(text, pats);
                    for (auto& method : methods) {
                        if (method.second() != reference)
                            throw std::runtime_error("Scaling correctness mismatch: " + method.first);
                        (void)method.second();
                        for (int r = 1; r <= 5; ++r) {
                            auto start = Clock::now(); AllMatches result = method.second(); auto stop = Clock::now();
                            if (result != reference) throw std::runtime_error("Scaling timed correctness mismatch.");
                            size_t count = 0; for (const auto& x : result) count += x.size();
                            scaling << d.name << ',' << rep << ',' << pct << ',' << method.first << ','
                                    << pats.size() << ',' << text.size() << ',' << byteCount << ','
                                    << count << ',' << r << ',' << std::fixed << std::setprecision(6)
                                    << std::chrono::duration<double, std::milli>(stop - start).count() << '\n';
                        }
                    }
                };
                runScale(prefix, bytePatterns, "UTF8_bytes", prefix.size());
                runScale(prefixCp, cpPatterns, "Unicode_codepoints", prefix.size());
            }

            for (size_t k = 1; k <= d.patterns.size(); ++k) {
                std::vector<std::string> pB(d.patterns.begin(), d.patterns.begin() + k);
                std::vector<std::u32string> pC(cpPatterns.begin(), cpPatterns.begin() + k);
                auto runAblation = [&](const auto& text, const auto& pats, const std::string& rep) {
                    auto methods = makeMethods(text, pats);
                    AllMatches reference = bruteAll(text, pats);
                    for (auto& method : methods) {
                        if (method.second() != reference)
                            throw std::runtime_error("Ablation correctness mismatch: " + method.first);
                        (void)method.second();
                        for (int r = 1; r <= 5; ++r) {
                            auto start = Clock::now(); AllMatches result = method.second(); auto stop = Clock::now();
                            if (result != reference) throw std::runtime_error("Ablation timed correctness mismatch.");
                            size_t count = 0; for (const auto& x : result) count += x.size();
                            ablation << d.name << ',' << rep << ',' << k << ',' << method.first << ','
                                     << text.size() << ',' << d.bytes.size() << ',' << count << ','
                                     << r << ',' << std::fixed << std::setprecision(6)
                                     << std::chrono::duration<double, std::milli>(stop - start).count() << '\n';
                        }
                    }
                };
                runAblation(d.bytes, pB, "UTF8_bytes");
                runAblation(cpText, pC, "Unicode_codepoints");
            }
            std::cout << d.name << ": all position-level checks passed.\n";
        }

        std::ofstream notes(outDir / "EXPERIMENT_NOTES.txt");
        notes << "Extended experiment protocol\n"
              << "- Original results/benchmark.csv is preserved and was not opened for writing.\n"
              << "- Full benchmark, development/held-out query split, scaling (25/50/75/100%), and pattern-count ablation are saved separately.\n"
              << "- Every detailed CSV row stores one measured repetition; each experiment uses one warm-up and five measurements.\n"
              << "- Correctness compares the complete ordered list of match positions for each pattern against brute force.\n"
              << "- Development/held-out is a deterministic query-set split (first floor(3n/4) patterns vs remaining patterns). Exact string matching has no model training; do not describe this as ML training.\n"
              << "- Scaling uses prefixes of the same corpus and fixed patterns; it is a within-corpus scaling experiment, not independent datasets.\n"
              << "- Ablation varies the number of searched patterns (1..all) while holding corpus and representation fixed.\n"
              << "- Timing includes per-call preprocessing (KMP/BMH tables and Aho-Corasick automaton construction) as well as search.\n"
              << "- Throughput in benchmark_summary.csv uses original UTF-8 corpus bytes per second, including code-point mode.\n"
              << "- Five repetitions are a small sample. Use paired tests only if repetition pairing/order is justified and inspect raw observations first.\n"
              << "- The byte-prefix boundaries are adjusted to avoid cutting UTF-8 continuation bytes.\n";
        notes.close();

        std::cout << "\nEXTENDED EXPERIMENTS: PASS\n";
        std::cout << "New files: results/extended/\n";
        std::cout << "Legacy results/benchmark.csv preserved.\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "ERROR: " << e.what() << '\n';
        return 1;
    }
}
