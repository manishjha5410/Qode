#ifndef EXCHANGE_SIMULATOR_H
#define EXCHANGE_SIMULATOR_H

#include <cstdint>
#include <vector>
#include <memory>
#include "tick_generator.h"
#include "client_manager.h"

namespace market_data {

class ExchangeSimulator {
public:
    ExchangeSimulator(uint16_t port, size_t num_symbols = 100);
    
    void start();
    void run();
    
    void set_tick_rate(uint32_t ticks_per_second);
    void enable_fault_injection(bool enable);

private:
    void handle_new_connection();
    void generate_tick(uint16_t symbol_id);
    void broadcast_message(const void* data, size_t len);
    void handle_client_disconnect(int client_fd);

    uint16_t port_;
    int server_fd_;
    int epoll_fd_;
    
    std::vector<std::unique_ptr<TickGenerator>> symbol_generators_;
    ClientManager client_manager_;
    
    uint32_t tick_rate_;
    bool fault_injection_;
};

}
#endif
