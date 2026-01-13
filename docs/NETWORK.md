# Network Implementation Details

## 1. Server-Side Design
### a. Multi-client epoll handling
The server uses `epoll` in **Edge-Triggered (EPOLLET)** mode. This choice minimizes the number of system calls (`epoll_wait` wakeups). We maintain a single `epoll` instance that monitors:
*   The listening socket (for `EPOLLIN` to accept new connections).
*   All connected client sockets (currently for disconnection detection implies `EPOLLRDHUP` or `read()=0`).

### b. Broadcast strategy
Broadcasting is performed on the main thread (or tick generation thread).
*   **Approach**: We iterate over a `std::vector` of client file descriptors.
*   **Non-Blocking**: `send()` is called with `MSG_NOSIGNAL`. If `send()` returns `EAGAIN`, we must buffer the remaining data in a per-client user-space ring buffer (not fully implemented in the skeleton for simplicity, but key for production).
*   **Slow Consumers**: If a client's write buffer remains full for too long (or the user-space buffer exceeds a limit), the client is disconnected to prevent affecting the global tick rate.

### c. Connection State Management
We do not maintain complex state per client in this simple simulator, other than the file descriptor and a mutex-protected list. In a real system, we would track:
*   Authentication state.
*   Subscription state (which symbols does this client want?).
*   buffer usage stats.

## 2. Client-Side Design
### a. Socket Programming Decisions
*   **Non-Blocking I/O**: Essential to ensure the `FeedHandler` never blocks on a network call, allowing it to process other events or update stats.
*   **TCP_NODELAY**: Enabled to disable Nagle's algorithm. Market data messages are small and latency-critical; we cannot wait for the kernel to coalesce packets.

### b. Why epoll over select/poll?
*   **Scalability**: `select` is $O(N)$ (where N is max FD), `poll` is $O(N)$ (where N is number of FDs). `epoll` is $O(1)$ relative to total connections, scaling only with *active* events.
*   Although the client typically only has one connection, using `epoll` allows us to easily extend to multiple feeds or handle user input (stdin) uniformly.

### c. Edge-Triggered vs Level-Triggered
We use **Edge-Triggered** (ET) handling.
*   **Pro**: Fewer syscalls. Notified only when new data arrives.
*   **Con**: Must drain buffers completely until `EAGAIN` is returned.
*   **Tradeoff**: For high-frequency data, ET is preferred to avoid "thundering herd" or repeated wakeups if we read data in small batches.

## 3. TCP Stream Handling
### a. Message Boundary Detection
TCP is a stream protocol, not message-based.
*   Unique Header: `[MsgType:2][Seq:4][Time:8][SymID:2]`.
*   We peek the first 16 bytes to validate the header.
*   From `MsgType`, we determine the total length (Header + Payload).

### b. Partial Read Buffering Strategy
*   We use a persistent `std::vector<uint8_t>` buffer (`1MB`).
*   **Append**: New data from `recv()` is appended to `write_pos`.
*   **Loop**: We discard full messages by advancing `read_pos`.
*   **Compact**: When data is processed, we `memmove` any remaining partial bytes to the beginning of the buffer. This ensures we always have a contiguous block for the next `recv()`.

## 4. Connection Management
### a. Retry Logic
*   **Exponential Backoff**: If `connect()` fails, we wait 1s, then 2s, then 4s, up to a max cap (e.g., 30s).
*   This prevents swarming the server if it restarts.

### b. Error Handling
*   **EPIPE/ECONNRESET**: Treated as a disconnect. We close the socket and trigger the reconnection flow.
*   **EAGAIN/EWOULDBLOCK**: In `recv()`, this means "no more data yet", just go back to `epoll_wait`. In `send()`, this means "kernel buffer full", handle flow control.
