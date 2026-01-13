#include "../../include/visualizer.h"
#include <iostream>
#include <iomanip>
#include <sstream>

namespace market_data {

Visualizer::Visualizer(LockFreeSymbolCache& cache) : cache_(cache) {}

void Visualizer::update_display() {
    std::stringstream ss;
    ss << "\033[2J\033[1;1H"; 
    
    ss << "=== NSE Market Data Feed Handler ===\n";
    ss << "Connected to: 127.0.0.1:9876\n";
    ss << "\n";
    ss << std::left << std::setw(10) << "Symbol" 
       << std::right << std::setw(12) << "Bid Px" << std::setw(10) << "Bid Qty"
       << std::setw(12) << "Ask Px" << std::setw(10) << "Ask Qty"
       << std::setw(12) << "LTP" << std::setw(10) << "LTQ"
       << std::setw(10) << "Updates" << "\n";
    ss << std::string(86, '-') << "\n";
    
    for (uint16_t i = 0; i < 20; ++i) {
        MarketState state = cache_.getSnapshot(i);
        
        ss << std::left << std::setw(10) << ("SYM_" + std::to_string(i))
           << std::fixed << std::setprecision(2)
           << std::right 
           << std::setw(12) << state.best_bid << std::setw(10) << state.bid_quantity
           << std::setw(12) << state.best_ask << std::setw(10) << state.ask_quantity
           << std::setw(12) << state.last_traded_price << std::setw(10) << state.last_traded_quantity
           << std::setw(10) << state.update_count << "\n";
    }
    
    std::cout << ss.str() << std::flush;
}

void Visualizer::process_user_input() {
}

}