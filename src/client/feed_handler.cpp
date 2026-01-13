#include "../../include/feed_handler.h"
#include "../../include/parser.h"
#include <vector>
#include <iostream>
#include <thread>
#include <cstring>
#include <signal.h>
#include <atomic>

namespace market_data {

static FeedHandler* g_feed_handler = nullptr;

void signal_handler(int signum) {
    if (g_feed_handler) {
        std::cout << "\n\nStopping client..." << std::endl;
        auto stats = g_feed_handler->get_latency_tracker().get_stats();
        std::cout << "=== Latency Statistics (ns) ===" << std::endl;
        std::cout << "Count: " << stats.sample_count << std::endl;
        std::cout << "Min:   " << stats.min << std::endl;
        std::cout << "Mean:  " << stats.mean << std::endl;
        std::cout << "Max:   " << stats.max << std::endl;
        std::cout << "p50:   " << stats.p50 << std::endl;
        std::cout << "p99:   " << stats.p99 << std::endl;
        std::cout << "p999:  " << stats.p999 << std::endl;
        exit(0);
    }
}

FeedHandler::FeedHandler() : visualizer_(cache_) {}

void FeedHandler::run(const std::string& host, uint16_t port) {
    std::cout << "Connecting to " << host << ":" << port << "..." << std::endl;
    while (!socket_.connect(host, port)) {
        std::cerr << "Failed to connect. Retrying in 1s..." << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    std::cout << "Connected!" << std::endl;
    socket_.set_tcp_nodelay(true);
    
    std::vector<uint16_t> subs;
    for(int i=0; i<100; ++i) subs.push_back(i);
    socket_.send_subscription(subs);
    
    constexpr size_t BUF_SIZE = 1024 * 1024;
    std::vector<uint8_t> buffer(BUF_SIZE);
    size_t write_pos = 0;
    
    while (true) {
        ssize_t bytes_read = socket_.receive(buffer.data() + write_pos, BUF_SIZE - write_pos);
        
        if (bytes_read > 0) {
            write_pos += bytes_read;
            
            size_t read_pos = 0;
            while (read_pos < write_pos) {
                MessageHeader header;
                void* payload_ptr = nullptr;

                if (write_pos - read_pos < sizeof(MessageHeader)) {
                    break;
                }
                
                std::memcpy(&header, buffer.data() + read_pos, sizeof(MessageHeader));
                size_t msg_size = sizeof(MessageHeader);
                if (header.msg_type == MSG_TYPE_TRADE) msg_size += sizeof(TradePayload);
                else if (header.msg_type == MSG_TYPE_QUOTE) msg_size += sizeof(QuotePayload);
                else if (header.msg_type == MSG_TYPE_HEARTBEAT) msg_size += 0;
                
                if (write_pos - read_pos < msg_size) {
                    break;
                }
                
                if (header.msg_type == MSG_TYPE_TRADE) {
                    TradePayload payload;
                    Parser::parse_message(buffer.data() + read_pos, write_pos - read_pos, header, &payload);
                    cache_.updateTrade(header.symbol_id, payload.price, payload.quantity, header.timestamp);
                    
                    auto now = std::chrono::duration_cast<std::chrono::nanoseconds>(
                        std::chrono::system_clock::now().time_since_epoch()
                    ).count();
                    if (now > header.timestamp) {
                        latency_tracker_.record(now - header.timestamp);
                    }
                } else if (header.msg_type == MSG_TYPE_QUOTE) {
                    QuotePayload payload;
                    Parser::parse_message(buffer.data() + read_pos, write_pos - read_pos, header, &payload);
                    cache_.updateBid(header.symbol_id, payload.bid_price, payload.bid_quantity, header.timestamp);
                    cache_.updateAsk(header.symbol_id, payload.ask_price, payload.ask_quantity, header.timestamp);

                    auto now = std::chrono::duration_cast<std::chrono::nanoseconds>(
                        std::chrono::system_clock::now().time_since_epoch()
                    ).count();
                    if (now > header.timestamp) {
                        latency_tracker_.record(now - header.timestamp);
                    }
                }
                
                read_pos += msg_size;
            }
            
            if (read_pos > 0) {
                size_t remaining = write_pos - read_pos;
                std::memmove(buffer.data(), buffer.data() + read_pos, remaining);
                write_pos = remaining;
            }
            
            if (write_pos == BUF_SIZE) {
                std::cerr << "Buffer overflow! Dropping data." << std::endl;
                write_pos = 0;
            }
        }
        
    }
}

}

int main(int argc, char* argv[]) {
    market_data::FeedHandler handler;
    market_data::g_feed_handler = &handler;
    signal(SIGINT, market_data::signal_handler);
    
    bool headless = false;
    if (argc > 1 && std::string(argv[1]) == "--no-ui") {
        headless = true;
        std::cout << "Running in HEADLESS mode (no visualizer)" << std::endl;
    }
    
    if (!headless) {
        std::thread viz_thread([&handler]() {
            while(true) {
                handler.visualizer_.update_display();
                std::this_thread::sleep_for(std::chrono::milliseconds(200));
            }
        });
        viz_thread.detach();
    }
    
    handler.run("127.0.0.1", 9876);
    return 0;
}
