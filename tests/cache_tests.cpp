#include "test_framework.h"
#include "cache.h"
#include <thread>

using namespace market_data;

void test_cache_updates() {
    std::cout << "[Running] test_cache_updates..." << std::endl;
    
    LockFreeSymbolCache cache(10);
    uint16_t sym_id = 1;
    
    MarketState snapshot = cache.getSnapshot(sym_id);

    cache.updateTrade(sym_id, 105.5, 100, 1000);
    snapshot = cache.getSnapshot(sym_id);
    ASSERT_EQ(105.5, snapshot.last_traded_price);
    ASSERT_EQ(100, snapshot.last_traded_quantity);
    ASSERT_EQ(1, snapshot.update_count);
    
    cache.updateBid(sym_id, 105.0, 50, 1001);
    snapshot = cache.getSnapshot(sym_id);
    ASSERT_EQ(105.0, snapshot.best_bid);
    ASSERT_EQ(50, snapshot.bid_quantity);
    ASSERT_EQ(2, snapshot.update_count);
    
    cache.updateAsk(sym_id, 106.0, 20, 1002);
    snapshot = cache.getSnapshot(sym_id);
    ASSERT_EQ(106.0, snapshot.best_ask);
    ASSERT_EQ(20, snapshot.ask_quantity);
    ASSERT_EQ(3, snapshot.update_count);
}

void test_cache_concurrency() {
    std::cout << "[Running] test_cache_concurrency..." << std::endl;
    
    LockFreeSymbolCache cache(10);
    uint16_t sym_id = 5;
    std::atomic<bool> running{true};
    
    std::thread writer([&]() {
        for(int i=0; i<1000; ++i) {
            cache.updateTrade(sym_id, (double)i, i, i*100);
        }
        running = false;
    });
    
    std::thread reader([&]() {
        while(running) {
             MarketState local_state = cache.getSnapshot(sym_id);
             ASSERT_TRUE(local_state.last_traded_price >= 0);
        }
    });
    
    writer.join();
    reader.join();
    
    MarketState final_state = cache.getSnapshot(sym_id);
    ASSERT_EQ(999.0, final_state.last_traded_price);
}
