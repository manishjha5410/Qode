#ifndef TICK_GENERATOR_H
#define TICK_GENERATOR_H

#include <cstdint>
#include <vector>
#include <random>

namespace market_data {

struct Tick {
    uint16_t symbol_id;
    bool is_trade;
    uint64_t timestamp;
    
    double trade_price;
    uint32_t trade_quantity;
    
    double bid_price;
    uint32_t bid_quantity;
    double ask_price;
    uint32_t ask_quantity;
};

class TickGenerator {
public:
    TickGenerator(uint16_t symbol_id, double initial_price, double volatility);
    
    Tick next_tick(double dt);

private:
    uint16_t symbol_id_;
    double current_price_;
    double volatility_;
    std::mt19937 gen_;
    std::normal_distribution<> normal_dist_;
};

}
#endif
