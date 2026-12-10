// Storage of the fingerprints of one pass (METHOD.md section 3): hash tables of 32-bit tags,
// one per (kind, order), and the per-thread batches that feed them.
#pragma once
#include "common.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <omp.h>
#include <sys/mman.h>
#include <vector>

namespace records {

// Returns the pass of fp, floor(fp * passes / 2^61) (METHOD.md section 3), which is in
// [0, passes) since fp < 2^61.
inline int pass_of(u64 fp, int passes) { return int((u128(fp) * u64(passes)) >> 61); }

// A fingerprint that was inserted twice (or, with probability about 2^-32 per probed slot, a
// different one with the same tag).
struct Flag {
    Kind kind;
    int order;
    u64 fp;
};

// Open addressing with linear probing. A fingerprint has a home slot and a 32-bit tag, from
// two different hash functions, and the table stores only tags (0 marks an empty slot). A slot
// is claimed by a compare-and-swap and never changes afterwards, so the argument of METHOD.md
// section 3 holds with several threads, as a repeated fingerprint is always flagged. 
struct Table {
    u64 capacity = 0;
    uint32_t* tags = nullptr;

    u64 home(u64 fp) const {
        u64 h = (fp + 1) * 0x9E3779B97F4A7C15ULL;
        h ^= h >> 31;
        return u64((u128(h) * capacity) >> 64);
    }
    static uint32_t tag(u64 fp) {
        u64 h = (fp ^ 0x5851F42D4C957F2DULL) * 0xD6E8FEB86659FD93ULL;
        h ^= h >> 32;
        const uint32_t t = uint32_t(h);
        return t == 0 ? 1 : t;
    }
    // Inserts the tag `key`, probing from slot idx; returns false if it meets `key` on the way.
    bool insert(uint32_t key, u64 idx) {
        for (u64 probes = 0;; ++probes) {
            require(probes < capacity, "fingerprint table full");
            std::atomic_ref<uint32_t> slot(tags[idx]);
            uint32_t current = slot.load(std::memory_order_relaxed);
            if (current == 0 &&
                slot.compare_exchange_strong(current, key, std::memory_order_relaxed))
                return true;
            if (current == key) return false;
            if (++idx == capacity) idx = 0;
        }
    }
};

// The tables of one pass, in one anonymous mapping (zero-filled lazily by the kernel, with
// transparent huge pages if possible), and one insertion batch per OpenMP thread. Inserts are
// buffered so that their slots can be prefetched.
class PassStore {
public:
    static constexpr int BATCH = 32;

    // capacity[kind][order] is the number of slots of that table, 0 if it is not used.
    explicit PassStore(const std::array<std::array<u64, MAX_ORDER + 2>, 2>& capacity)
        : batches_(std::max(1, omp_get_max_threads())) {
        u64 slots = 0;
        for (const auto& row : capacity)
            for (u64 c : row) slots += c;
        bytes_ = std::max<u64>(slots, 1) * sizeof(uint32_t);
        void* p = mmap(nullptr, bytes_, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        require(p != MAP_FAILED, "cannot allocate the fingerprint tables");
        madvise(p, bytes_, MADV_HUGEPAGE);
        mapping_ = static_cast<uint32_t*>(p);
        uint32_t* next = mapping_;
        for (int kind = 0; kind < 2; ++kind)
            for (int n = 0; n < MAX_ORDER + 2; ++n) {
                tables_[kind][n] = {capacity[kind][n], next};
                next += capacity[kind][n];
            }
    }
    ~PassStore() { munmap(mapping_, bytes_); }
    PassStore(const PassStore&) = delete; // owns the mapping; batches point into tables_
    PassStore& operator=(const PassStore&) = delete;

    // Queues fp for insertion by `thread` and prefetches its home slot. fp must belong to this
    // pass (the caller checks pass_of), and each thread passes only its own index.
    void add(int thread, Kind kind, int order, u64 fp) {
        Batch& b = batches_[thread];
        Table& table = tables_[kind][order];
        const u64 idx = table.home(fp);
        __builtin_prefetch(table.tags + idx, 1, 0);
        b.pending[b.n++] = {&table, idx, Table::tag(fp), {kind, order, fp}};
        if (b.n == BATCH) flush(thread);
    }

    // Inserts the fingerprints queued by `thread`, flagging those whose tag it meets on the way.
    void flush(int thread) {
        Batch& b = batches_[thread];
        for (int i = 0; i < b.n; ++i) {
            const Pending& e = b.pending[i];
            if (!e.table->insert(e.tag, e.idx)) b.flags.push_back(e.flag);
        }
        b.n = 0;
    }

    // Returns every flagged fingerprint of the pass, once per flag. All threads must have flushed.
    std::vector<Flag> flagged() const {
        std::vector<Flag> all;
        for (const Batch& b : batches_) require(b.n == 0, "flagged() called before every thread flushed");
        for (const Batch& b : batches_) all.insert(all.end(), b.flags.begin(), b.flags.end());
        return all;
    }

private:
    struct Pending {
        Table* table;
        u64 idx;
        uint32_t tag;
        Flag flag;
    };
    struct alignas(64) Batch {
        std::array<Pending, BATCH> pending;
        int n = 0;
        std::vector<Flag> flags;
    };

    uint32_t* mapping_ = nullptr;
    size_t bytes_ = 0;
    std::array<std::array<Table, MAX_ORDER + 2>, 2> tables_{};
    std::vector<Batch> batches_;
};

} // namespace records
