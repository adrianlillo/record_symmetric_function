// The main program: it checks Conjecture 6.13 order by order, as described in METHOD.md.
// The fingerprints (section 1) are in field.hpp, the enumeration (section 2) in enumerate.hpp,
// the comparison in passes (section 3) in store.hpp, and the exact polynomials (section 4) in
// exact.hpp. This file runs the passes, the exact recheck and the self-checks (section 5).

#include "enumerate.hpp"
#include "exact.hpp"
#include "field.hpp"
#include "progress.hpp"
#include "store.hpp"
#include "trees.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <charconv>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <map>
#include <omp.h>
#include <optional>
#include <string>
#include <tuple>
#include <unistd.h>
#include <vector>

namespace records {

const char* kind_name(Kind kind) { return kind == TREE ? "trees" : "forests"; }

struct Settings {
    int max_tree = 18, max_forest = 18, min_order = 1, cache = -1, threads = 0;
    int passes = 0, self_test = 0, sample_shift = 22;
    bool progress = true;
    double memory_gb = 0;
    u64 point = 0x2545F4914F6CDD1DULL;
};

// A tree or forest whose fingerprint was flagged, found by the collection pass.
struct Found {
    Kind kind;
    int order;
    u64 fp, code;
};

// The counts, collected trees and forests, and self-check tallies of one OpenMP thread.
struct alignas(64) ThreadData {
    std::array<std::array<u64, MAX_ORDER + 2>, 2> counts{};
    std::vector<Found> found;
    u64 self_tested = 0, sampled = 0;
};

// The Sink of the Enumerator (enumerate.hpp), which receives every tree and forest. It counts
// them for the A000081 check of METHOD.md section 2, runs the self-checks of section 5 on some
// of them in the first pass, and stores the fingerprints that belong to the current pass. In
// the final collection pass, it instead keeps the trees and forests with flagged fingerprints.
struct Checker {
    Settings s;
    int K; // cache order
    std::array<u64, MAX_ORDER + 3> counts_A{}; // A000081, filled from tree_counts()
    std::optional<Enumerator<Checker>> enumerator; // built by build_pools(); owns the Field
    std::vector<ThreadData> threads;
    std::optional<PassStore> store; // tables of the current pass, see store.hpp
    int pass = 0, passes = 1;       // pass r stores the fingerprints with pass_of(fp, passes) == r
    bool collecting = false; // final pass: collect the codes of flagged fingerprints
    std::array<std::array<std::vector<u64>, MAX_ORDER + 2>, 2> wanted{}; // flagged, sorted
    std::atomic<u64> self_test_failures{0};

    Checker(const Settings& settings, int cache_order) : s(settings), K(cache_order) {
        counts_A = tree_counts();
        threads.resize(std::max(1, omp_get_max_threads()));
    }

    // Returns the expected count of order n: a(n) trees, or a(n+1) - a(n) forests with at
    // least two components (METHOD.md section 2).
    u64 expected(Kind kind, int n) const {
        return kind == TREE ? counts_A[n] : counts_A[n + 1] - counts_A[n];
    }
    // Whether this kind and order are checked and reported, between --min-order and the maxima.
    bool stored(Kind kind, int n) const {
        return n >= s.min_order && (kind == TREE ? n <= s.max_tree : (n >= 2 && n <= s.max_forest));
    }
    // The number of trees and forests that one pass generates, for the progress bar.
    u64 items_per_pass() const {
        u64 total = 0;
        for (int n = 1; n <= s.max_tree; ++n) total += expected(TREE, n);
        for (int n = 2; n <= s.max_forest; ++n) total += expected(FOREST, n);
        return total;
    }
    // Returns the number generated so far in the current pass, for the progress bar. It may be
    // called while the pass runs.
    u64 done() const {
        u64 total = 0;
        for (auto& td : threads)
            for (int kind = 0; kind < 2; ++kind)
                for (int n = 0; n <= MAX_ORDER + 1; ++n)
                    total += std::atomic_ref<const u64>(td.counts[kind][n]).load(std::memory_order_relaxed);
        return total;
    }

    // Called by the Enumerator from every OpenMP thread, for each tree and forest it generates.
    void emit(Kind kind, int order, u64 fp, u64 code) {
        const int thread = omp_get_thread_num();
        ThreadData& td = threads[thread];
        std::atomic_ref<u64> count(td.counts[kind][order]);
        count.store(count.load(std::memory_order_relaxed) + 1, std::memory_order_relaxed);
        if (!stored(kind, order)) return;
        if (collecting) {
            const auto& w = wanted[kind][order];
            if (!w.empty() && std::binary_search(w.begin(), w.end(), fp))
                td.found.push_back({kind, order, fp, code});
            return;
        }
        if (pass == 0) self_check_some(kind, order, fp, code, td);
        if (pass_of(fp, passes) != pass) return;
        store->add(thread, kind, order, fp);
    }
    // Called once on each OpenMP thread at the end of a pass.
    void flush_thread() {
        if (store) store->flush(omp_get_thread_num());
    }

    // Self-checks everything of order <= self_test, and a deterministic sample of about one in
    // 2^sample_shift of the larger trees and forests, chosen by a hash of the code.
    void self_check_some(Kind kind, int order, u64 fp, u64 code, ThreadData& td) {
        if (order <= s.self_test) {
            self_check(kind, order, fp, code, td);
        } else if (s.sample_shift > 0) {
            u64 h = (code ^ (u64(kind) << 62)) * 0xBF58476D1CE4E5B9ULL;
            h ^= h >> 29;
            h *= 0x94D049BB133111EBULL;
            if ((h >> (64 - s.sample_shift)) == 0) {
                self_check(kind, order, fp, code, td);
                ++td.sampled;
            }
        }
    }

    // Checks the exact polynomial (validate, and brute_force up to order 8) and compares its
    // value at t0 with the fingerprint (METHOD.md section 5).
    void self_check(Kind kind, int order, u64 fp, u64 code, ThreadData& td) {
        const ForestShape shape = shape_of(forest_code(kind, code));
        const Poly exact = exact_polynomial(forest_code(kind, code));
        std::string problem = validate(shape, exact);
        if (problem.empty() && order <= 8 && brute_force(shape) != exact)
            problem = "exact polynomial differs from brute force over all labelings";
        if (problem.empty()) {
            u64 value = 0; // exact(t0) mod p
            for (int k = int(exact.size()) - 1; k >= 0; --k)
                value = reduce(u128(value) * enumerator->get_field().t0 + reduce(exact[k]));
            u64 factorial = 1;
            for (int i = 2; i <= order; ++i) factorial = mul_mod(factorial, i);
            if (value != mul_mod(fp, factorial)) problem = "fingerprint differs from exact value";
            if (shape.order != order || (kind == FOREST) != (shape.components >= 2))
                problem = "wrong order or number of components";
        }
        ++td.self_tested;
        if (!problem.empty()) {
            ++self_test_failures;
            #pragma omp critical(report)
            std::cerr << "SELF-TEST FAILURE " << kind_name(kind) << " order=" << order
                      << " code=" << canonical(code) << ": " << problem << '\n';
        }
    }

    void build_pools() {
        enumerator.emplace(Bounds{s.max_tree, s.max_forest, K}, Field(s.point));
    }
    void run_pass() {
        for (auto& td : threads)
            for (auto& row : td.counts) row.fill(0);
        enumerator->run(*this);
    }

    // The number of slots of one table in one pass: room for its expected number of
    // fingerprints at load 0.7, plus a margin for the uneven split between passes.
    u64 capacity_for(Kind kind, int n) const {
        if (!stored(kind, n)) return 0;
        const double per_pass = double(expected(kind, n)) / double(passes);
        return u64(per_pass / 0.7 + 8 * std::sqrt(per_pass) + 64);
    }
    std::array<std::array<u64, MAX_ORDER + 2>, 2> capacities() const {
        std::array<std::array<u64, MAX_ORDER + 2>, 2> capacity{};
        for (int kind = 0; kind < 2; ++kind)
            for (int n = 1; n <= MAX_ORDER; ++n) capacity[kind][n] = capacity_for(Kind(kind), n);
        return capacity;
    }
    u64 table_bytes() const {
        u64 slots = 0;
        for (const auto& row : capacities())
            for (u64 c : row) slots += c;
        return slots * sizeof(uint32_t);
    }
};

// The results for one kind and order: the count, and the outcome of the exact comparison of
// the trees or forests with flagged fingerprints.
struct OrderResult {
    u64 count = 0, candidate_pairs = 0, spurious = 0;
    std::vector<std::pair<u64, u64>> counterexamples;
};

struct Results {
    std::array<std::array<OrderResult, MAX_ORDER + 2>, 2> by_order{};
    std::map<u64, Poly> exact[2]; // exact polynomials of the collected codes
};

using Clock = std::chrono::steady_clock;
double seconds_since(Clock::time_point t) { return std::chrono::duration<double>(Clock::now() - t).count(); }

std::string poly_string(const Poly& poly) {
    std::string out;
    for (size_t k = 0; k < poly.size(); ++k) {
        if (poly[k] == 0) continue;
        if (!out.empty()) out += '+';
        out += to_string(poly[k]) + "t^" + std::to_string(k);
    }
    return out;
}

// Returns --cache-order if given, and otherwise max(ceil(M/2), min(M, 18)), which satisfies
// 2K >= M, as the Enumerator requires.
int default_cache_order(const Settings& s) {
    const int M = std::max(s.max_forest, s.max_tree - 1);
    return s.cache >= 0 ? s.cache : std::max((M + 1) / 2, std::min(M, 18));
}

// Chooses the number of passes (the smallest whose tables fit the memory budget, unless
// --passes is given) and prints the header line.
void plan_passes(Checker& gen) {
    const Settings& s = gen.s;
    double budget = s.memory_gb * 1e9;
    if (budget <= 0) budget = 0.5 * double(sysconf(_SC_PHYS_PAGES)) * double(sysconf(_SC_PAGE_SIZE));
    gen.passes = s.passes > 0 ? s.passes : 1;
    if (s.passes == 0)
        while (double(gen.table_bytes()) > budget) ++gen.passes;
    std::cout << "max_tree_order=" << s.max_tree << " max_forest_order=" << s.max_forest
              << " min_order=" << s.min_order << " cache_order=" << gen.K
              << " threads=" << omp_get_max_threads() << " passes=" << gen.passes
              << " table_GB=" << std::setprecision(3) << gen.table_bytes() / 1e9
              << " prime=2^61-1 point=" << s.point % P << " self_test=" << s.self_test
              << " sample_shift=" << s.sample_shift << std::endl;
}

// Records the counts of the pass, and stops unless they are those of METHOD.md section 2.
void record_counts(const Checker& gen, Results& results) {
    for (int kind = 0; kind < 2; ++kind) {
        const int top = kind == TREE ? gen.s.max_tree : gen.s.max_forest;
        for (int n = (kind == TREE ? 1 : 2); n <= top; ++n) {
            u64 count = 0;
            for (auto& td : gen.threads) count += td.counts[kind][n];
            require(count == gen.expected(Kind(kind), n), "generated count differs from A000081");
            results.by_order[kind][n].count = count;
        }
    }
}

// Runs the fingerprint passes and returns the flagged fingerprints.
std::vector<Flag> run_passes(Checker& gen, Progress& progress, Results& results) {
    std::vector<Flag> dups;
    for (gen.pass = 0; gen.pass < gen.passes; ++gen.pass) {
        const auto pass_start = Clock::now();
        gen.store.emplace(gen.capacities());
        progress.start("pass " + std::to_string(gen.pass + 1) + "/" + std::to_string(gen.passes),
                       gen.passes - gen.pass - 1);
        gen.run_pass();
        progress.finish();
        record_counts(gen, results);
        const std::vector<Flag> repeated = gen.store->flagged();
        dups.insert(dups.end(), repeated.begin(), repeated.end());
        gen.store.reset();
        std::cerr << "pass " << gen.pass + 1 << "/" << gen.passes << " done in "
                  << seconds_since(pass_start) << " s, flagged fingerprints: " << repeated.size()
                  << std::endl;
    }
    return dups;
}

// Compares the exact polynomials within every group of collected trees or forests that share
// a fingerprint, and counts the spurious pairs and the counterexamples.
void compare_found(const std::vector<Found>& found, Results& results) {
    std::map<std::tuple<int, int, u64>, std::vector<u64>> groups; // (kind, order, fp) -> codes
    for (const Found& f : found) groups[{f.kind, f.order, f.fp}].push_back(f.code);
    for (auto& [key, codes] : groups) {
        const int kind = std::get<0>(key), order = std::get<1>(key);
        std::sort(codes.begin(), codes.end());
        OrderResult& r = results.by_order[kind][order];
        auto& exact = results.exact[kind];
        for (u64 code : codes)
            if (!exact.count(code)) exact.emplace(code, exact_polynomial(forest_code(Kind(kind), code)));
        for (size_t i = 0; i < codes.size(); ++i)
            for (size_t j = i + 1; j < codes.size(); ++j) {
                ++r.candidate_pairs;
                const u64 a = codes[i], b = codes[j];
                if (exact[a] != exact[b]) {
                    ++r.spurious;
                } else {
                    require(canonical(a) != canonical(b), "the same forest was generated twice");
                    r.counterexamples.push_back({a, b});
                }
            }
    }
}

// Recovers the trees and forests with flagged fingerprints in one more pass, the collection
// pass, and compares them exactly (METHOD.md section 4).
void recheck_flagged(Checker& gen, Progress& progress, const std::vector<Flag>& dups, Results& results) {
    if (dups.empty()) return;
    const auto collect_start = Clock::now();
    for (const Flag& d : dups) gen.wanted[d.kind][d.order].push_back(d.fp);
    for (auto& row : gen.wanted)
        for (auto& w : row) {
            std::sort(w.begin(), w.end());
            w.erase(std::unique(w.begin(), w.end()), w.end());
        }
    gen.collecting = true;
    progress.start("collecting", 0);
    gen.run_pass();
    progress.finish();
    record_counts(gen, results);
    std::vector<Found> found;
    for (auto& td : gen.threads) found.insert(found.end(), td.found.begin(), td.found.end());
    compare_found(found, results);
    std::cerr << "collected " << found.size() << " forests with repeated fingerprints in "
              << seconds_since(collect_start) << " s\n";
}

// Prints the result lines and the self-test summary; returns the exit status.
int report(const Checker& gen, const Results& results, Clock::time_point start) {
    const Settings& s = gen.s;
    int status = 0;
    for (int kind = 0; kind < 2; ++kind) {
        const int top = kind == TREE ? s.max_tree : s.max_forest;
        for (int n = std::max(s.min_order, kind == TREE ? 1 : 2); n <= top; ++n) {
            const OrderResult& r = results.by_order[kind][n];
            std::cout << "n=" << n << ' ' << kind_name(Kind(kind)) << '=' << r.count
                      << " equal_fingerprint_pairs=" << r.candidate_pairs
                      << " spurious=" << r.spurious
                      << " counterexamples=" << r.counterexamples.size() << '\n';
            for (auto [a, b] : r.counterexamples) {
                status = 2;
                std::cout << "COUNTEREXAMPLE " << kind_name(Kind(kind)) << " first=" << canonical(a)
                          << " second=" << canonical(b)
                          << " poly=" << poly_string(results.exact[kind].at(a)) << '\n';
            }
        }
    }
    u64 tested = 0, sampled = 0;
    for (auto& td : gen.threads) {
        tested += td.self_tested;
        sampled += td.sampled;
    }
    std::cout << "self_test: " << tested - sampled << " trees and forests of order <= "
              << s.self_test << " and a sample of " << sampled
              << " larger ones checked against exact polynomials, failures="
              << gen.self_test_failures << '\n';
    if (gen.self_test_failures != 0) status = 1;
    std::cout << "total_seconds=" << seconds_since(start) << std::endl;
    return status;
}

int run(const Settings& settings) {
    const auto start = Clock::now();
    Checker gen(settings, default_cache_order(settings));
    plan_passes(gen);
    gen.build_pools();
    std::cerr << "cache built: orders 1.." << gen.K << ", " << gen.enumerator->small_count()
              << " small forests, " << seconds_since(start) << " s\n";
    Results results;
    Progress progress(gen.items_per_pass(), [&gen] { return gen.done(); }, settings.progress);
    const std::vector<Flag> dups = run_passes(gen, progress, results);
    recheck_flagged(gen, progress, dups, results);
    return report(gen, results, start);
}

} // namespace records

static_assert(records::MAX_ORDER == 28, "update the orders in the help text");
const char* const HELP =
    "Usage: record_polynomial_checker [options]. Checks that sum_L t^rec(L) separates the unlabeled rooted\n"
    "trees and rooted forests up to the given orders (see METHOD.md).\n"
    "  --max-order N          sets both orders below\n"
    "  --max-tree-order N     trees of order <= N (N <= 28)\n"
    "  --max-forest-order N   forests of order <= N (N <= 27)\n"
    "  --min-order N          store and report only the orders >= N\n"
    "  --cache-order K        keep the trees of order <= K in memory; needs 2K >= M, where\n"
    "                         M = max(max-forest-order, max-tree-order - 1);\n"
    "                         default max(ceil(M/2), min(M, 18))\n"
    "  --memory-gb G          memory for the fingerprint tables (default half the RAM)\n"
    "  --passes R             number of passes (default the fewest that fit the memory)\n"
    "  --threads N            number of OpenMP threads\n"
    "  --self-test N          check every tree and forest of order <= N exactly\n"
    "  --sample-shift B       in the first pass, also check about one in 2^B larger ones\n"
    "                         (default 22, 0: none)\n"
    "  --point T              evaluation point, reduced mod 2^61 - 1\n"
    "                         (default t0 = 379978648522644766)\n"
    "  --no-progress          no progress bar (drawn on /dev/tty, never on stdout)\n";

int main(int argc, char** argv) {
    using namespace records;
    try {
        Settings s;
        const std::map<std::string, int*> int_options = {
            {"--max-tree-order", &s.max_tree}, {"--max-forest-order", &s.max_forest},
            {"--min-order", &s.min_order},     {"--cache-order", &s.cache},
            {"--threads", &s.threads},         {"--passes", &s.passes},
            {"--self-test", &s.self_test},     {"--sample-shift", &s.sample_shift}};
        for (int i = 1; i < argc; ++i) {
            const std::string option = argv[i];
            if (option == "--help") {
                std::cout << HELP;
                return 0;
            }
            if (option == "--no-progress") {
                s.progress = false;
                continue;
            }
            require(++i < argc, "missing option value");
            const std::string value = argv[i];
            if (option == "--memory-gb") {
                s.memory_gb = std::stod(value);
                continue;
            }
            u64 number = 0;
            auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), number);
            require(error == std::errc{} && end == value.data() + value.size(), "invalid integer option");
            if (option == "--max-order") s.max_tree = s.max_forest = int(number);
            else if (option == "--point") s.point = number;
            else if (int_options.count(option)) *int_options.at(option) = int(number);
            else throw std::runtime_error("unknown option: " + option);
        }
        require(1 <= s.max_tree && s.max_tree <= MAX_ORDER, "max-tree-order out of range");
        require(1 <= s.max_forest && s.max_forest <= MAX_ORDER - 1, "max-forest-order out of range");
        require(s.point % P > 1, "the evaluation point must not be 0 or 1 modulo p");
        require(0 <= s.sample_shift && s.sample_shift < 64, "sample-shift out of range");
        if (s.threads > 0) omp_set_num_threads(s.threads);
        return run(s);
    } catch (const std::exception& error) {
        std::cerr << "ERROR: " << error.what() << '\n';
        return 1;
    }
}
