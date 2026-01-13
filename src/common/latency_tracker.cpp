#include "../../include/latency_tracker.h"
#include <algorithm>
#include <limits>

namespace market_data {

LatencyTracker::LatencyTracker() 
    : buckets_(NUM_BUCKETS), 
      min_latency_(std::numeric_limits<uint64_t>::max()), 
      max_latency_(0), 
      total_latency_(0), 
      sample_count_(0) {
    for (auto& b : buckets_) b.store(0);
}

void LatencyTracker::record(uint64_t latency_ns) {
    sample_count_.fetch_add(1, std::memory_order_relaxed);
    total_latency_.fetch_add(latency_ns, std::memory_order_relaxed);
    
    uint64_t current_min = min_latency_.load(std::memory_order_relaxed);
    while (latency_ns < current_min && !min_latency_.compare_exchange_weak(current_min, latency_ns));
    
    uint64_t current_max = max_latency_.load(std::memory_order_relaxed);
    while (latency_ns > current_max && !max_latency_.compare_exchange_weak(current_max, latency_ns));

    size_t bucket_idx = latency_ns / 1000;
    if (bucket_idx >= NUM_BUCKETS) bucket_idx = NUM_BUCKETS - 1;
    buckets_[bucket_idx].fetch_add(1, std::memory_order_relaxed);
}

LatencyStats LatencyTracker::get_stats() const {
    LatencyStats stats = {};
    stats.sample_count = sample_count_.load(std::memory_order_relaxed);
    if (stats.sample_count == 0) return stats;

    stats.min = min_latency_.load(std::memory_order_relaxed);
    stats.max = max_latency_.load(std::memory_order_relaxed);
    stats.mean = total_latency_.load(std::memory_order_relaxed) / stats.sample_count;

    uint64_t p50_count = stats.sample_count * 0.50;
    uint64_t p95_count = stats.sample_count * 0.95;
    uint64_t p99_count = stats.sample_count * 0.99;
    uint64_t p999_count = stats.sample_count * 0.999;

    uint64_t current_count = 0;
    for (size_t i = 0; i < NUM_BUCKETS; ++i) {
        current_count += buckets_[i].load(std::memory_order_relaxed);
        uint64_t latency = i * 1000;
        if (current_count >= p50_count && stats.p50 == 0) stats.p50 = latency;
        if (current_count >= p95_count && stats.p95 == 0) stats.p95 = latency;
        if (current_count >= p99_count && stats.p99 == 0) stats.p99 = latency;
        if (current_count >= p999_count && stats.p999 == 0) stats.p999 = latency;
    }
    
    return stats;
}

}