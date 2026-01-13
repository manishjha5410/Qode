#ifndef LATENCY_TRACKER_H
#define LATENCY_TRACKER_H

#include <cstdint>
#include <vector>
#include <atomic>

namespace market_data {

struct LatencyStats {
    uint64_t min, max, mean;
    uint64_t p50, p95, p99, p999;
    uint64_t sample_count;
};

class LatencyTracker {
public:
    LatencyTracker();
    
    void record(uint64_t latency_ns);
    LatencyStats get_stats() const;

private:
    static constexpr size_t NUM_BUCKETS = 10000;
    std::vector<std::atomic<uint64_t>> buckets_;
    std::atomic<uint64_t> min_latency_;
    std::atomic<uint64_t> max_latency_;
    std::atomic<uint64_t> total_latency_;
    std::atomic<uint64_t> sample_count_;
};

} 
#endif
