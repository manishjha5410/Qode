#include "../../include/client_manager.h"
#include <unistd.h>
#include <sys/socket.h>
#include <algorithm>
#include <iostream>

namespace market_data {

ClientManager::ClientManager() {}

ClientManager::~ClientManager() {
    std::lock_guard<std::mutex> lock(mutex_);
    for (int fd : client_fds_) {
        close(fd);
    }
}

void ClientManager::add_client(int fd) {
    std::lock_guard<std::mutex> lock(mutex_);
    client_fds_.push_back(fd);
}

void ClientManager::remove_client(int fd) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = std::find(client_fds_.begin(), client_fds_.end(), fd);
    if (it != client_fds_.end()) {
        client_fds_.erase(it);
        close(fd);
    }
}

void ClientManager::broadcast(const void* data, size_t len) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto it = client_fds_.begin(); it != client_fds_.end(); ) {
        int fd = *it;
        ssize_t sent = send(fd, data, len, MSG_NOSIGNAL);
        if (sent < 0) {
            close(fd);
            it = client_fds_.erase(it);
        } else {
            ++it;
        }
    }
}

}