#ifndef CACHE_H
#define CACHE_H

#include <cstdint>
#include <atomic>
#include <vector>

namespace market_data {

struct MarketState {
    double best_bid;
    double best_ask;
    uint32_t bid_quantity;
    uint32_t ask_quantity;
    double last_traded_price;
    uint32_t last_traded_quantity;
    uint64_t last_update_time;
    uint64_t update_count;
};

class LockFreeSymbolCache {
public:
    LockFreeSymbolCache(size_t num_symbols = 500);
    ~LockFreeSymbolCache();

    void updateBid(uint16_t symbol_id, double price, uint32_t qty, uint64_t timestamp);
    void updateAsk(uint16_t symbol_id, double price, uint32_t qty, uint64_t timestamp);
    void updateTrade(uint16_t symbol_id, double price, uint32_t qty, uint64_t timestamp);
    
    MarketState getSnapshot(uint16_t symbol_id) const;

private:
    struct Entry {
        std::atomic<uint64_t> sequence;
        MarketState state; 
    };

    std::vector<Entry> symbols_;
};

}

#endif