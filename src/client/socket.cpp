#include "../../include/market_data_socket.h"
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <netinet/tcp.h>
#include <iostream>
#include <cstring>

namespace market_data {

MarketDataSocket::MarketDataSocket() : sock_fd_(-1), connected_(false) {}

MarketDataSocket::~MarketDataSocket() {
    disconnect();
}

bool MarketDataSocket::connect(const std::string& host, uint16_t port, uint32_t timeout_ms) {
    sock_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd_ < 0) return false;

    struct sockaddr_in serv_addr;
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(port);
    
    if (inet_pton(AF_INET, host.c_str(), &serv_addr.sin_addr) <= 0) {
        return false;
    }
    
    if (::connect(sock_fd_, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        return false;
    }
    
    connected_ = true;
    
    int flags = fcntl(sock_fd_, F_GETFL, 0);
    fcntl(sock_fd_, F_SETFL, flags | O_NONBLOCK);
    
    return true;
}

ssize_t MarketDataSocket::receive(void* buffer, size_t max_len) {
    if (!connected_) return -1;
    return recv(sock_fd_, buffer, max_len, 0);
}

bool MarketDataSocket::send_subscription(const std::vector<uint16_t>& symbol_ids) {
    if (!connected_) return false;
    return true;
}

bool MarketDataSocket::is_connected() const {
    return connected_;
}

void MarketDataSocket::disconnect() {
    if (sock_fd_ >= 0) {
        close(sock_fd_);
        sock_fd_ = -1;
    }
    connected_ = false;
}

bool MarketDataSocket::set_tcp_nodelay(bool enable) {
    int flag = enable ? 1 : 0;
    return setsockopt(sock_fd_, IPPROTO_TCP, TCP_NODELAY, &flag, sizeof(flag)) == 0;
}

bool MarketDataSocket::set_recv_buffer_size(size_t bytes) {
    int size = static_cast<int>(bytes);
    return setsockopt(sock_fd_, SOL_SOCKET, SO_RCVBUF, &size, sizeof(size)) == 0;
}

bool MarketDataSocket::set_socket_priority(int priority) {
    return setsockopt(sock_fd_, SOL_SOCKET, SO_PRIORITY, &priority, sizeof(priority)) == 0;
}

}
