// The program: options, the loop over the orders, and the report (METHOD.md sections 2 and 6).
#include "checker.hpp"
#include "progress.hpp"
#include <algorithm>
#include <charconv>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <omp.h>
#include <sstream>

namespace {

std::filesystem::path create_run_directory(const std::filesystem::path& parent) {
    const auto now = std::chrono::system_clock::now();
    const auto seconds = std::chrono::floor<std::chrono::seconds>(now);
    const auto time = std::chrono::system_clock::to_time_t(seconds);
    const auto micros = std::chrono::duration_cast<std::chrono::microseconds>(now - seconds).count();
    std::ostringstream name;
    name << "run_" << std::put_time(std::gmtime(&time), "%Y%m%d_%H%M%S")
         << '_' << std::setfill('0') << std::setw(6) << micros;
    std::filesystem::create_directories(parent);
    for (uint64_t suffix = 0; ; ++suffix) {
        auto directory = parent / (name.str() + (suffix == 0 ? "" : "_" + std::to_string(suffix)));
        // Concurrent runs retry with a different suffix.
        if (std::filesystem::create_directory(directory)) return directory;
    }
}

void print_result(const hooks::Checker& checker, int n, const hooks::Result& result,
                  double elapsed_seconds) {
    std::cout << "n=" << n << " trees=" << result.trees
              << " candidate_pairs=" << result.candidate_pairs
              << " counterexamples=" << result.collisions.size()
              << " seconds=" << elapsed_seconds << '\n';
    for (auto [first_tree, second_tree] : result.collisions) {
        auto hook_coefficients = checker.evaluate(first_tree).hooks;
        std::cout << "witness tree_1=" << hooks::parentheses(first_tree)
                  << " tree_2=" << hooks::parentheses(second_tree)
                  << " scaled_hooks=";
        for (int k = 2; k <= n; ++k)
            std::cout << (k == 2 ? "" : ",") << hook_coefficients[k];
        std::cout << '\n';
    }
    std::cout.flush();
    hooks::require(bool(std::cout), "cannot write results");
}

} // namespace

int main(int argc, char** argv) {
    using namespace hooks;
    try {
        int min_order = 1, max_order = 18, cache_order = 18, threads = omp_get_max_threads();
        int stream_from = 22;
        bool progress = true;
        std::filesystem::path scratch_parent = "hook_scratch";
        for (int i = 1; i < argc; ++i) {
            std::string option = argv[i];
            if (option == "--help") {
                std::cout << "Usage: hooks_checker [--min-order N] [--max-order 1..26] [--cache-order 0..18]\n"
                          << "                     [--threads N] [--stream-from N] [--scratch PATH] [--no-progress]\n"
                          << "Defaults: orders 1..18, cache 18, all threads, disk from 22.\n"
                          << "Scratch: a unique timestamped run folder under PATH (default hook_scratch).\n"
                          << "Results go to stdout. Progress: a bar on the terminal (/dev/tty), never on\n"
                          << "stdout; with --no-progress, or without a terminal, lines on stderr.\n";
                return 0;
            }
            if (option == "--no-progress") {
                progress = false;
                continue;
            }
            require(++i < argc, "missing option value");
            std::string value = argv[i];
            if (option == "--scratch") { scratch_parent = value; continue; }
            int number = 0;
            auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), number);
            require(error == std::errc{} && end == value.data() + value.size(), "invalid integer option");
            if (option == "--max-order") max_order = number;
            else if (option == "--min-order") min_order = number;
            else if (option == "--cache-order") cache_order = number;
            else if (option == "--threads") threads = number;
            else if (option == "--stream-from") stream_from = number;
            else throw std::runtime_error("unknown option: " + option);
        }
        require(0 <= cache_order && cache_order <= 18, "require 0 <= cache-order <= 18");
        require(threads >= 1 && stream_from >= 1, "threads and stream-from must be positive");
        require(1 <= min_order && min_order <= max_order, "require 1 <= min-order <= max-order");
        
        cache_order = std::min(cache_order, max_order);
        const auto run_start = std::chrono::steady_clock::now();
        Checker checker(max_order, cache_order);
        const auto run_directory = create_run_directory(scratch_parent);
        std::cerr << "scratch=" << run_directory.string() << '\n';
        omp_set_num_threads(threads);
        std::cout << "max_order=" << max_order << " min_order=" << min_order << " scale=" << SCALE
                  << " cache_order=" << cache_order << " threads=" << threads
                  << " stream_from=" << stream_from << " prefix=" << PREFIX << std::endl;
        // The work of an order, for the progress bar: its trees, counted twice with disk buckets.
        auto uses_disk = [&](int n) { return n >= stream_from && n > cache_order; };
        auto work = [&](int n) { return TREE_COUNTS[n] * (uses_disk(n) ? 2 : 1); };
        Progress bar([&checker] { return checker.progress_done.load(std::memory_order_relaxed); }, progress);
        checker.progress_bar = bar.active();

        int exit_status = 0;
        for (int n = 1; n <= max_order; ++n) {
            if (n < min_order) {
                std::cerr << "preparing n=" << n << '\n';
                checker.generate(n);
                if (n <= cache_order) checker.cache_trees(n);
                continue;
            }
            auto start = std::chrono::steady_clock::now();
            Result result;

            double work_after = 0;
            for (int m = n + 1; m <= max_order; ++m) work_after += double(work(m)) / double(work(n));
            checker.progress_done = 0;
            bar.start("n=" + std::to_string(n), work(n), work_after);

            if (uses_disk(n)) {
                result = checker.check_disk(n, run_directory);
            } else {
                checker.generate(n);
                if (n <= cache_order) checker.cache_trees(n);
                result = checker.check_memory(n);
            }
            bar.finish();

            double elapsed_seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
            print_result(checker, n, result, elapsed_seconds);
            if (!result.collisions.empty()) {
                exit_status = 2;
                break;
            }
        }
        std::cout << "total_seconds=" << std::chrono::duration<double>(std::chrono::steady_clock::now() - run_start).count() << std::endl;
        // The run folder is empty: its scratch files were deleted as they were read.
        std::filesystem::remove(run_directory);
        return exit_status;
    } catch (const std::exception& error) {
        std::cerr << "ERROR: " << error.what() << '\n';
        return 1;
    }
}
