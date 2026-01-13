#ifndef CLIENT_MANAGER_H
#define CLIENT_MANAGER_H

#include <vector>
#include <map>
#include <mutex>
#include <cstdint>

namespace market_data {

class ClientManager {
public:
    ClientManager();
    ~ClientManager();

    void add_client(int fd);
    void remove_client(int fd);
    void broadcast(const void* data, size_t len);

private:
    std::vector<int> client_fds_;
    std::mutex mutex_;
};

} 

#endif 