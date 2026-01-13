# System Design Document

## 1. System Architecture

The system consists of two main processes: the **Exchange Simulator** (Server) and the **Feed Handler** (Client), communicating over TCP/IP using a custom binary protocol.

### 1.1 Diagram
```mermaid
sequenceDiagram
    participant S as Exchange Simulator
    participant C as Feed Handler
    
    Note over S: Initialize TickGenerators (GBM)
    Note over S: Start TCP Server (Epoll)
    
    C->>S: Connect (TCP)
    S->>S: Accept & Add to ClientManager
    
    C->>S: Subscribe Request (0xFF)
    
    loop Every 0.1ms
        S->>S: Timer Trigger
        S->>S: Generate Ticks (GBM)
        S->>C: Broadcast Binary Messages
    end
    
    loop Client Event Loop
        C->>C: Recv (Epoll ET)
        C->>C: Parse (Zero-Copy)
        C->>C: Update Cache (Lock-Free)
    end
    
    loop Visualizer Thread
        C->>C: Read Cache Snapshot
        C->>User: Print ANSI Table
    end
```

### 1.2 Thread Model
**Server**:
*   **Main Thread**: Handles `epoll_wait`. Accepts connections. Runs the "Tick Loop". In a more advanced design, tick generation would be a separate thread, but for simplicity/determinism in this assignment, we drive ticks in the main loop or a dedicated timer thread. We will use a **Simulated Time Step** approach in the main loop to avoid drift.

**Client**:
*   **Network Thread**: `epoll_wait`, `recv`, `parse`, `update_cache`. This is the **Hot Path**. It must never block.
*   **Visualizer Thread**: Sleeps for 500ms, reads cache, prints to stdout. Detached from hot path.

## 2. Geometric Brownian Motion (GBM)
The price path follows the Stochastic Differential Equation:
$$ dS_t = \mu S_t dt + \sigma S_t dW_t $$

### Implementation
*   **Drift ($\mu$)**: 0.0 (Neutral market).
*   **Volatility ($\sigma$)**: Randomized per symbol (0.01 to 0.06).
*   **Time Step ($dt$)**: 1 ms (0.001s).
*   **Generator**: `std::normal_distribution` (Box-Muller) for the Wiener process $dW$.
*   **Update**: $S_{next} = S_{curr} \cdot e^{(\mu - \frac{\sigma^2}{2})dt + \sigma\sqrt{dt}Z}$
    *   $Z$ is pure normal random variable.

## 3. Network Protocol
### Packet Structure
```
[MsgType:2][Seq:4][Time:8][SymID:2] + [Payload:N]
```
*   **Trade (0x01)**: `[Price:8][Qty:4]` (Total 28 bytes)
*   **Quote (0x02)**: `[BidP:8][BidQ:4][AskP:8][AskQ:4]` (Total 40 bytes)

### Client Connect/Disconnect
*   Server detects disconnects via `recv() == 0` or `EPIPE` on send.
*   Client functionality includes auto-reconnect with exponential backoff (1s, 2s, 4s...).

## 4. Lock-Free Cache (Seqlock)
We use a **Seqlock** to allow the single writer (Network Thread) to update the `MarketState` struct without locking a mutex, ensuring the Reader (Visualizer) can read consistent snapshots.
*   Members are `std::atomic<uint64_t> sequence`.
*   Data is `MarketState` struct.
*   Alignment: `alignas(64)` to prevent false sharing between array elements.

## 5. Performance Considerations
*   **Zero-Copy Parsing**: The parser casts `void* buffer` directly to `Header*`.
*   **Memory Pool**: Not largely needed for *messages* since we consume them in-place, but useful if we were queueing them.
*   **Epoll Edge-Triggered**: Reduces syscalls.
*   **Nagle's Algorithm**: Disabled (`TCP_NODELAY`) on both sides.
