# Critical Thinking Questions & Answers

## 1. Exchange Simulator

### 1. How do you efficiently broadcast to multiple clients without blocking?
**Answer**: We use **non-blocking I/O** with `epoll` (Edge-Triggered). When broadcasting, we iterate through the list of client file descriptors. For each client, we attempt to `send()`.
*   If `send()` returns `EAGAIN`/`EWOULDBLOCK`, it means the client's kernel receive buffer or our kernel send buffer is full. We must **not block** the simulator thread.
*   Instead of blocking, we should append the remaining data to a **per-client ring buffer** (application-layer output buffer) and register for `EPOLLOUT` events. When the socket becomes writable, `epoll` will notify us, and we drain the buffer.
*   If a client is too slow (buffer builds up beyond a threshold), we disconnect them to prevent affecting other clients (Slow Consumer problem).

### 2. What happens when a client's TCP send buffer fills up?
**Answer**: The `send()` system call will return -1 with `errno = EAGAIN` or `EWOULDBLOCK`.
*   As mentioned above, we must buffer the data in user-space.
*   If the user-space buffer also fills up (e.g., reached 10MB limit), we drop the connection. This protects the server from memory exhaustion due to slow clients.

### 3. How do you ensure fair distribution when some clients are slower?
**Answer**:
*   **Non-blocking sends**: Fast clients get data immediately. Slow clients get data buffered.
*   **Disconnect policy**: Extremely slow clients are cut off.
*   **Shuffle**: Optionally, we can shuffle the order of iteration through the client list periodically to avoid the "last client always lags" effect, though with non-blocking I/O, this is less critical than with blocking I/O.

### 4. How would you handle 1000+ concurrent client connections?
**Answer**: `epoll` is O(1) regarding the number of monitoring file descriptors, so it scales well.
*   The main bottleneck would be the **serialization and syscall overhead**.
*   **Optimization**: Use `writev` (scatter/gather I/O) or `sendmsg` to send a shared buffer to multiple clients if using UDP (multicast). For TCP, we still need one syscall per client.
*   Ideally, use **kernel-bypass networking** (userspace networking like DPDK) or **multicast (UDP)** for true high-scale market data distribution. For TCP specifically, we might offload broadcasting to a pool of worker threads, each handling a subset of clients (e.g., 200 clients per thread).

---

## 2. TCP Client

### 1. Why use epoll edge-triggered instead of level-triggered for feed handler?
**Answer**:
*   **Edge-Triggered (EPOLLET)** notifies us only when the state *changes* (e.g., data arrived). It reduces the number of system calls (`epoll_wait` wakeups) compared to Level-Triggered, especially if we process data in small chunks.
*   It forces us to design a more robust non-blocking loop (reading until `EAGAIN`), which usually leads to higher throughput designs.

### 2. How do you handle the case where recv() returns EAGAIN/EWOULDBLOCK?
**Answer**: It means there is no more data currently available in the kernel buffer.
*   We stop reading and return to the `epoll_wait` loop.
*   Crucially, we must ensure we have **consumed and buffered** any partial messages so that when the next chunk arrives, we can reconstruct the full message.

### 3. What happens if the kernel receive buffer fills up?
**Answer**: The TCP window closes (Zero Window Advertisement). The sender (Exchange) will stop sending data and will see its send buffer fill up. Eventually, the Exchange will disconnect us (Slow Consumer).
*   **Mitigation**: We must process data faster than the arrival rate. Use a dedicated thread for network I/O that does nothing but `recv` and push to a lock-free queue, with another thread handling parsing/logic.

### 4. How do you detect a silent connection drop (no FIN/RST)?
**Answer**: This happens if the cable is cut or the server crashes/freezes without closing the socket.
*   **Heartbeats**: The protocol includes `MSG_TYPE_HEARTBEAT` (0x03). If we don't receive any message (trade, quote, or heartbeat) for X seconds (e.g., 5 seconds), we declare the connection dead and initiate reconnection.
*   **TCP Keepalive**: Enable `SO_KEEPALIVE`, though default timeouts are usually too long (hours). Application-level heartbeats are preferred.

### 5. Should reconnection logic be in the same thread or separate?
**Answer**: Usually in the same thread (event loop). If `connect()` fails or connection drops, we set a timer (using `timerfd` or checking timestamp in loop) to retry after a backoff period. Blocking the main loop for reconnection is bad practice.

---

## 3. Binary Parser

### 1. How do you buffer incomplete messages across multiple recv() calls efficiently?
**Answer**:
*   Use a **ring buffer** or a simple linear buffer with `read_ptr` and `write_ptr`.
*   Data is read into the buffer at `write_ptr`.
*   Parser checks if `(write_ptr - read_ptr) >= header_size`.
*   If yes, check payload length. If full message is present, parse and advance `read_ptr`.
*   If `read_ptr` advances significantly, use `memmove` to shift remaining data to start of buffer (compacting) to free up space at the end, or use a circular buffer logic to avoid moving memory.

### 2. What happens when you detect a sequence gap - drop it or request retransmission?
**Answer**:
*   **Market Data Context**: Speed is king. Retransmission (Replay) takes too long.
*   **Standard Practice**: Report the gap (statistical monitoring) and reset the expected sequence number to the new one.
*   **Snapshot Recovery**: If the gap is huge or we missed critical state, the application might request a "Snapshot" (if protocol supports it) to resync state, but for this assignment, we just log and continue.

### 3. How would you handle messages arriving out of order?
**Answer**: TCP guarantees order within a single stream.
*   If we use UDP, out-of-order is possible.
*   In TCP, it theoretically shouldn't happen unless we have multiple connections for the same feed (A/B arbitration). If it happens, we discard messages with Sequence < Expected. If Sequence > Expected, it's a gap (see above).

### 4. How do you prevent buffer overflow with malicious large message lengths?
**Answer**:
*   **Sanity Check**: Validate `msg_len` against a logical maximum (e.g., max UDP MTU or protocol max defined size, say 1KB).
*   If `msg_len` > MAX_ALLOWED, the stream is corrupted/malicious. Close connection immediately.

---

## 4. Lock-Free Symbol Cache

### 1. How do you prevent readers from seeing inconsistent state during updates?
**Answer**: **Seqlock (Sequence Lock)** pattern.
*   Writer: `seq++` (odd, "writing"), update data, `seq++` (even, "done").
*   Reader:
    1.  Read `seq1`.
    2.  If `seq1` is odd, spin/retry.
    3.  Read data.
    4.  `std::atomic_thread_fence(acquire)`.
    5.  Read `seq2`.
    6.  If `seq1 != seq2`, retry.

### 2. What memory ordering do you need for atomic operations?
**Answer**:
*   Writer: `memory_order_release` when updating the sequence count (both start and end) to ensure data writes don't reorder outside the critical section.
*   Reader: `memory_order_acquire` when reading sequence to ensure we see the latest data.

### 3. How do you handle cache line bouncing with single writer, visualization reader?
**Answer**:
*   Align `MarketState` structs to cache lines (64 bytes) using `alignas(64)`.
*   This prevents "False Sharing" where updating Symbol A invalidates the cache line for Symbol B if they sit next to each other.

### 4. Do you need read-copy-update (RCU) pattern here?
**Answer**: RCU is great for linked data structures (lists/trees). Since our cache is a flat array of fixed-size structs, **Seqlock** is faster and simpler than RCU. RCU implies pointer swapping and deallocation management which isn't needed here.

---

## 5. Terminal Visualization

### 1. How do you update display without interfering with network/parsing threads?
**Answer**:
*   **Separate Thread**: The Visualizer runs in its own thread.
*   **Shared State**: It reads from the `LockFreeSymbolCache`. Since the cache is lock-free, the visualizer (Reader) strictly never blocks the Parser (Writer).
*   **Rate Limiting**: Visualizer thread sleeps (500ms) between updates.

### 2. Should you use ncurses or raw ANSI codes? Why?
**Answer**:
*   **ANSI Codes**: Lighter weight, easier to incorporate into a simple C++ app without external dependencies. Good enough for scrolling text or simple tables.
*   **ncurses**: Better for complex UI windows, but adds dependency and complexity.
*   **Decision**: ANSI codes for this assignment as requested.

### 3. How do you calculate percentage change when prices update continuously?
**Answer**:
*   We need a reference price, typically `Previous Close` or `Open`.
*   Since the simulation generates data from scratch, we can store `Initial Price` in the cache or use the price of the *first tick derived* as the reference.
*   `Change% = ((Current - Reference) / Reference) * 100`.

---

## 7. Performance Measurement

### 1. Sorting is O(n log n) - how can you calculate percentiles faster?
**Answer**: **Histogram / Bucketing**.
*   We know latency is usually 0-1000 microseconds.
*   Create an array of 100,000 buckets (each bucket = 10ns or 100ns).
*   `bucket[latency_val]++`.
*   This is O(1) to record.
*   To read percentiles: Iterate through buckets summing counts. When `sum >= 99% of total`, that bucket index is the p99 latency.

### 2. How do you minimize the overhead of timestamping?
**Answer**:
*   Use `rdtsc` (CPU cycle counter) which is single-instruction, but requires converting to nanoseconds and handling CPU frequency scaling/migration.
*   Use `clock_gettime(CLOCK_MONOTONIC)` (vdso optimized on Linux) - reasonably fast (~20ns).
*   **Best for this**: `std::chrono::steady_clock` is usually a wrapper around `clock_gettime`. For extreme low latency, raw `rdtsc` with thread pinning is used.

### 3. What granularity of histogram buckets balances accuracy vs memory?
**Answer**:
*   Range: 0 to 1 second (1,000,000 us).
*   Accuracy needed: 1 microsecond.
*   Buckets: 1,000,000 `uint32_t`. Memory = 4MB. This is negligible on modern servers.
*   We can use higher resolution (100ns) for the first 1ms (hot path) and lower resolution for outliers.
