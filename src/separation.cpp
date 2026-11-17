#include "checker.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>

/*
*  This code tests whether the vector of cumulant-hook coefficients (H_2,...,H_n) 
*  of the commutative record symmetric function distinguishes rooted trees of order n.
*  To improve performance, the prefixes (H_2,H_3,H_4) are stored and compared first, only 
*  resorting to comparing the full vector when prefixes coincide. 
*  Comparisons are performed in memory or using temporary files.
*/ 

namespace hooks {

namespace {

uint64_t number_of_unordered_pairs(uint64_t count) {
    if (count < 2) return 0;
    return count % 2 == 0
        ? (count / 2) * (count - 1)
        : count * ((count - 1) / 2);
}

// Write a block of prefixed entries to a bucket file.
void write_entries(std::ofstream& file, const std::vector<PrefixedEntry>& entries) {
    if (entries.empty()) return;
    file.write(reinterpret_cast<const char*>(entries.data()),
               std::streamsize(entries.size() * sizeof(PrefixedEntry)));
    require(bool(file), "scratch write failed");
}

// Read the prefixed entries stored in a bucket file.
std::vector<PrefixedEntry> read_entries(const std::filesystem::path& path) {
    const auto bytes = std::filesystem::file_size(path);
    require(bytes % sizeof(PrefixedEntry) == 0, "truncated scratch file");
    std::vector<PrefixedEntry> entries(bytes / sizeof(PrefixedEntry));
    std::ifstream file(path, std::ios::binary);
    require(bool(file), "cannot read scratch file");
    if (bytes != 0) file.read(reinterpret_cast<char*>(entries.data()), std::streamsize(bytes));
    require(bool(file), "scratch read failed");
    return entries;
}

} // namespace


// Compute and store each tree's scaled (H_2,H_3,H_4) prefix in parallel.
void Checker::fill_prefixes(std::vector<PrefixedEntry>& entries) const {
    #pragma omp parallel for schedule(dynamic,256)
    for (size_t i = 0; i < entries.size(); ++i) {
        auto value = evaluate(entries[i].tree, 0, PREFIX);
        entries[i].prefix = {value.hooks[2], value.hooks[3], value.hooks[4]};
    }
}

// Group trees by (H_2,H_3,H_4) and report repeated cumulant-hook vectors. 
// Called by Checker::check_memory and Checker::check_disk
void Checker::compare(std::vector<PrefixedEntry>& entries, Result& result) const {
    std::sort(entries.begin(), entries.end());

    // Group trees by prefix 
    for (size_t group_begin = 0; group_begin < entries.size();) {
        size_t group_end = group_begin + 1;
        while (group_end < entries.size() &&
               entries[group_end].prefix == entries[group_begin].prefix) {
            ++group_end;
        }

        const auto group_size = static_cast<uint64_t>(group_end - group_begin);
        // Only when more than two trees share prefix, compare them fully. 
        if (group_size > 1) {
            result.candidate_pairs += number_of_unordered_pairs(group_size);
            // Remember the first tree for each full vector and report collisions.
            std::map<Vector, Tree> tree_for_vector;
            for (size_t i = group_begin; i < group_end; ++i) {
                const Tree tree = entries[i].tree;
                const auto hook_vector = evaluate(tree).hooks;

                auto [position, inserted] = tree_for_vector.emplace(hook_vector, tree);
                if (!inserted) {
                    result.collisions.emplace_back(position->second, tree);
                }
            }
        }
        group_begin = group_end;
    }
}

// Check the generated trees of order n for repeated hook vectors, in memory. 
Result Checker::check_memory(int n) const {
    Result result;
    std::vector<PrefixedEntry> entries;
    entries.reserve(trees[n].size());
    for (Tree tree : trees[n]) entries.push_back({{}, tree});
    fill_prefixes(entries);
    result.trees = entries.size();
    compare(entries, result);
    return result;
}

// Generate trees of order n and check for repeated hook vectors,
// using temporary disk buckets to limit memory use.
Result Checker::check_disk(int n, const std::filesystem::path& scratch) {
    constexpr size_t BUCKETS = 257;
    constexpr size_t BATCH_SIZE = 1000000;
    namespace fs = std::filesystem;
    fs::create_directories(scratch);
    auto order_directory = scratch / ("order_" + std::to_string(n));
    require(fs::create_directory(order_directory), "Scratch order directory already exists. Use --force to replace it.");
    Result result;
    bool retain = n < max_order; // smaller pools are needed to enumerate the next order

    // Generate trees and write the prefixed entries to bucket files.
    {
        std::array<std::ofstream, BUCKETS> bucket_files;
        for (size_t b = 0; b < BUCKETS; ++b) {
            bucket_files[b].open(order_directory / std::to_string(b), std::ios::binary);
            require(bool(bucket_files[b]), "cannot open scratch file");
        }
        if (retain) trees[n].reserve(TREE_COUNTS[n]);
        std::vector<PrefixedEntry> batch;
        batch.reserve(BATCH_SIZE);
        std::array<std::vector<PrefixedEntry>, BUCKETS> bucket_buffers;
        auto write_batch = [&]() {
            if (batch.empty()) return;
            fill_prefixes(batch);
            for (const auto& entry : batch)
                bucket_buffers[entry.prefix[0] % BUCKETS].push_back(entry);
            for (size_t b = 0; b < BUCKETS; ++b) {
                write_entries(bucket_files[b], bucket_buffers[b]);
                bucket_buffers[b].clear();
            }
            result.trees += batch.size();
            batch.clear();
            if (result.trees % 20000000 == 0)
                std::cerr << "n=" << n << " evaluated=" << result.trees << '\n';
        };
        enumerate(n, [&](Tree tree) {
            if (retain) trees[n].push_back(tree);
            batch.push_back({{}, tree});
            if (batch.size() == BATCH_SIZE) write_batch();
        });
        write_batch();
        for (auto& file : bucket_files) {
            file.close();
            require(bool(file), "scratch close failed");
        }
    }
    check_count(n, result.trees);
    if (retain) sort_pool(n);

    // Read and compare one bucket at a time.
    uint64_t read_count = 0;
    for (size_t b = 0; b < BUCKETS; ++b) {
        const auto path = order_directory / std::to_string(b);
        auto entries = read_entries(path);
        compare(entries, result);
        read_count += entries.size();
        fs::remove(path);
    }
    require(read_count == result.trees, "scratch entry count mismatch");
    fs::remove(order_directory);
    return result;
}

} // namespace hooks
