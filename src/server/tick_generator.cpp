#include "../../include/tick_generator.h"
#include <chrono>
#include <cmath>
#include <algorithm>

namespace market_data {

TickGenerator::TickGenerator(uint16_t symbol_id, double initial_price, double volatility)
    : symbol_id_(symbol_id), current_price_(initial_price), volatility_(volatility),
      gen_(std::random_device{}()), normal_dist_(0.0, 1.0) {}

Tick TickGenerator::next_tick(double dt) {
    double mu = 0.0;
    double sigma = volatility_;
    double z = normal_dist_(gen_);
    
    double exponent = (mu - 0.5 * sigma * sigma) * dt + sigma * std::sqrt(dt) * z;
    current_price_ *= std::exp(exponent);
    if (current_price_ < 0.01) current_price_ = 0.01;

    Tick tick;
    tick.symbol_id = symbol_id_;
    tick.timestamp = std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::system_clock::now().time_since_epoch()
    ).count();

    std::uniform_real_distribution<> type_dist(0.0, 1.0);
    std::uniform_int_distribution<> qty_dist(1, 100);

    if (type_dist(gen_) < 0.3) {
        tick.is_trade = true;
        tick.trade_price = current_price_;
        tick.trade_quantity = qty_dist(gen_) * 10;
        
        tick.bid_price = 0; tick.bid_quantity = 0;
        tick.ask_price = 0; tick.ask_quantity = 0;
    } else {
        tick.is_trade = false;
        double spread_pct = 0.0002 + (type_dist(gen_) * 0.0005);
        double spread = current_price_ * spread_pct;
        
        tick.bid_price = current_price_ - (spread / 2.0);
        tick.ask_price = current_price_ + (spread / 2.0);
        tick.bid_quantity = qty_dist(gen_) * 100;
        tick.ask_quantity = qty_dist(gen_) * 100;
        
        tick.trade_price = 0; tick.trade_quantity = 0;
    }
    
    return tick;
}

}