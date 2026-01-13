#include "exchange_simulator.h"
#include "protocol.h"
#include <netinet/tcp.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <iostream>
#include <cstring>
#include <thread>
#include <vector>
#include <fcntl.h>

namespace market_data {

ExchangeSimulator::ExchangeSimulator(uint16_t port, size_t num_symbols) 
    : port_(port), tick_rate_(10000), fault_injection_(false) {
    
    for (size_t i = 0; i < num_symbols; ++i) {
        double vol = 0.01 + ((double)i / num_symbols) * 0.05;
        symbol_generators_.push_back(std::make_unique<TickGenerator>(i, 100.0 + i * 5, vol));
    }
}

void ExchangeSimulator::start() {
    server_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd_ < 0) { perror("socket"); exit(1); }
    
    int opt = 1;
    setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    int flags = fcntl(server_fd_, F_GETFL, 0);
    fcntl(server_fd_, F_SETFL, flags | O_NONBLOCK);
    
    struct sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port_);
    
    if (bind(server_fd_, (struct sockaddr *)&address, sizeof(address)) < 0) { perror("bind"); exit(1); }
    if (listen(server_fd_, 128) < 0) { perror("listen"); exit(1); }
    
    epoll_fd_ = epoll_create1(0);
    struct epoll_event ev;
    ev.events = EPOLLIN | EPOLLET;
    ev.data.fd = server_fd_;
    epoll_ctl(epoll_fd_, EPOLL_CTL_ADD, server_fd_, &ev);
    
    std::cout << "Exchange Simulator started on port " << port_ << std::endl;
}

void ExchangeSimulator::run() {
    struct epoll_event events[64];
    uint64_t global_seq_num = 0;
    
    while (true) {
        int nfds = epoll_wait(epoll_fd_, events, 64, 0);
        
        for (int i = 0; i < nfds; ++i) {
            if (events[i].data.fd == server_fd_) {
                handle_new_connection();
            } else {
                if (events[i].events & (EPOLLHUP | EPOLLERR)) {
                    client_manager_.remove_client(events[i].data.fd);
                }
            }
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(10)); 
        
        for (auto& gen : symbol_generators_) {
             Tick t = gen->next_tick(0.01);
             
             std::vector<uint8_t> buffer;
             size_t total_size = sizeof(MessageHeader);
             if (t.is_trade) total_size += sizeof(TradePayload);
             else total_size += sizeof(QuotePayload);
             
             buffer.resize(total_size);
             
             MessageHeader* hdr = reinterpret_cast<MessageHeader*>(buffer.data());
             hdr->msg_type = t.is_trade ? MSG_TYPE_TRADE : MSG_TYPE_QUOTE;
             hdr->seq_num = ++global_seq_num;
             hdr->timestamp = t.timestamp;
             hdr->symbol_id = t.symbol_id;
             
             if (t.is_trade) {
                 TradePayload* p = reinterpret_cast<TradePayload*>(buffer.data() + sizeof(MessageHeader));
                 p->price = t.trade_price;
                 p->quantity = t.trade_quantity;
             } else {
                 QuotePayload* p = reinterpret_cast<QuotePayload*>(buffer.data() + sizeof(MessageHeader));
                 p->bid_price = t.bid_price;
                 p->bid_quantity = t.bid_quantity;
                 p->ask_price = t.ask_price;
                 p->ask_quantity = t.ask_quantity;
             }
             
             client_manager_.broadcast(buffer.data(), buffer.size());
        }
    }
}

void ExchangeSimulator::handle_new_connection() {
    struct sockaddr_in address;
    socklen_t addrlen = sizeof(address);
    int new_socket = accept(server_fd_, (struct sockaddr *)&address, &addrlen);
    if (new_socket < 0) {
        if (errno != EAGAIN && errno != EWOULDBLOCK) perror("accept");
        return;
    }
    
    int flags = fcntl(new_socket, F_GETFL, 0);
    fcntl(new_socket, F_SETFL, flags | O_NONBLOCK);
    
    int opt = 1;
    setsockopt(new_socket, IPPROTO_TCP, TCP_NODELAY, &opt, sizeof(opt));

    client_manager_.add_client(new_socket);
    
    struct epoll_event ev;
    ev.events = EPOLLIN | EPOLLET | EPOLLRDHUP;
    ev.data.fd = new_socket;
    epoll_ctl(epoll_fd_, EPOLL_CTL_ADD, new_socket, &ev);
    
    std::cout << "New client connected: " << new_socket << std::endl;
}

void ExchangeSimulator::set_tick_rate(uint32_t ticks_per_second) {
    tick_rate_ = ticks_per_second;
}

void ExchangeSimulator::enable_fault_injection(bool enable) {
    fault_injection_ = enable;
}

}
int main() {
    market_data::ExchangeSimulator sim(9876, 20); 
    sim.start();
    sim.run();
    return 0;
}
