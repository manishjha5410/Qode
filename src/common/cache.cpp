#include "../../include/cache.h"

namespace market_data {

LockFreeSymbolCache::LockFreeSymbolCache(size_t num_symbols) : symbols_(num_symbols) {
    for (auto& entry : symbols_) {
        entry.sequence.store(0);
        entry.state = {0.0, 0.0, 0, 0, 0.0, 0, 0, 0};
    }
}

LockFreeSymbolCache::~LockFreeSymbolCache() {}

void LockFreeSymbolCache::updateBid(uint16_t symbol_id, double price, uint32_t qty, uint64_t timestamp) {
    if (symbol_id >= symbols_.size()) return;
    auto& entry = symbols_[symbol_id];
    
    uint64_t seq = entry.sequence.load(std::memory_order_relaxed);
    entry.sequence.store(seq + 1, std::memory_order_release);
    
    entry.state.best_bid = price;
    entry.state.bid_quantity = qty;
    entry.state.last_update_time = timestamp;
    entry.state.update_count++;

    entry.sequence.store(seq + 2, std::memory_order_release);
}

void LockFreeSymbolCache::updateAsk(uint16_t symbol_id, double price, uint32_t qty, uint64_t timestamp) {
    if (symbol_id >= symbols_.size()) return;
    auto& entry = symbols_[symbol_id];
    
    uint64_t seq = entry.sequence.load(std::memory_order_relaxed);
    entry.sequence.store(seq + 1, std::memory_order_release);
    
    entry.state.best_ask = price;
    entry.state.ask_quantity = qty;
    entry.state.last_update_time = timestamp;
    entry.state.update_count++;

    entry.sequence.store(seq + 2, std::memory_order_release);
}

void LockFreeSymbolCache::updateTrade(uint16_t symbol_id, double price, uint32_t qty, uint64_t timestamp) {
    if (symbol_id >= symbols_.size()) return;
    auto& entry = symbols_[symbol_id];
    
    uint64_t seq = entry.sequence.load(std::memory_order_relaxed);
    entry.sequence.store(seq + 1, std::memory_order_release);
    
    entry.state.last_traded_price = price;
    entry.state.last_traded_quantity = qty;
    entry.state.last_update_time = timestamp;
    entry.state.update_count++;

    entry.sequence.store(seq + 2, std::memory_order_release);
}

MarketState LockFreeSymbolCache::getSnapshot(uint16_t symbol_id) const {
    if (symbol_id >= symbols_.size()) return {};
    const auto& entry = symbols_[symbol_id];
    
    MarketState snapshot;
    uint64_t seq_start;
    
    do {
        seq_start = entry.sequence.load(std::memory_order_acquire);
        if (seq_start % 2 != 0) {
            continue; 
        }
        snapshot = entry.state;
        std::atomic_thread_fence(std::memory_order_acquire); 
    } while (entry.sequence.load(std::memory_order_relaxed) != seq_start);
    
    return snapshot;
}

}