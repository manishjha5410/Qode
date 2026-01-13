#include <iostream>
#include <vector>
#include <chrono>
#include <cstring>
#include "parser.h"
#include "cache.h"
#include "protocol.h"

using namespace market_data;

void benchmark_parser() {
    std::cout << "Running Parser Benchmark..." << std::endl;
    
    constexpr size_t MSG_COUNT = 1000000;
    std::vector<uint8_t> buffer;
    buffer.reserve(MSG_COUNT * 40);
    
    for(size_t i=0; i<MSG_COUNT; ++i) {
        MessageHeader hdr;
        hdr.msg_type = MSG_TYPE_QUOTE;
        hdr.seq_num = i;
        hdr.timestamp = 123456789;
        hdr.symbol_id = i % 100;
        
        QuotePayload payload;
        payload.bid_price = 100.0; payload.bid_quantity = 10;
        payload.ask_price = 101.0; payload.ask_quantity = 10;
        
        size_t old_size = buffer.size();
        buffer.resize(old_size + sizeof(MessageHeader) + sizeof(QuotePayload));
        std::memcpy(buffer.data() + old_size, &hdr, sizeof(MessageHeader));
        std::memcpy(buffer.data() + old_size + sizeof(MessageHeader), &payload, sizeof(QuotePayload));
    }
    
    MessageHeader out_hdr;
    QuotePayload out_payload;
    
    auto start = std::chrono::high_resolution_clock::now();
    
    size_t offset = 0;
    for(size_t i=0; i<MSG_COUNT; ++i) {
        size_t consumed = Parser::parse_message(buffer.data() + offset, buffer.size() - offset, out_hdr, &out_payload);
        offset += consumed;
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    
    std::cout << "Parsed " << MSG_COUNT << " messages in " << duration << "ms" << std::endl;
    std::cout << "Throughput: " << (MSG_COUNT * 1000.0 / duration) / 1000000.0 << " M msg/s" << std::endl;
}

void benchmark_cache() {
    std::cout << "Running Cache Benchmark..." << std::endl;
    
    LockFreeSymbolCache cache(100);
    constexpr size_t OPS = 1000000;
    
    auto start = std::chrono::high_resolution_clock::now();
    
    for(size_t i=0; i<OPS; ++i) {
        cache.updateBid(i % 100, 100.0 + i, 100, 0);
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    
    std::cout << "Performed " << OPS << " updates in " << duration << "ms" << std::endl;
    std::cout << "Latency per update: " << (duration * 1000000.0 / OPS) << " ns" << std::endl;
}

int main() {
    benchmark_parser();
    std::cout << "----------------" << std::endl;
    benchmark_cache();
    return 0;
}
