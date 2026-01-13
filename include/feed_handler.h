#ifndef FEED_HANDLER_H
#define FEED_HANDLER_H

#include <string>
#include "market_data_socket.h"
#include "cache.h"
#include "visualizer.h"
#include "latency_tracker.h"

namespace market_data {

class FeedHandler {
public:
    FeedHandler();
    void run(const std::string& host, uint16_t port);
    
    Visualizer visualizer_; 
    
    const LatencyTracker& get_latency_tracker() const { return latency_tracker_; }

private:
    MarketDataSocket socket_;
    LockFreeSymbolCache cache_;
    LatencyTracker latency_tracker_;
};

}

#endif