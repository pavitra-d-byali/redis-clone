# Redis Clone in Modern C++

A production-grade, distributed key-value store inspired by Redis, built from scratch using Modern C++ (C++20).

## Features

- **TCP Server**: Custom asynchronous, multi-threaded TCP server using raw sockets.
- **Protocol**: Custom RESP (REdis Serialization Protocol) parser.
- **Multithreading**: Thread-pool based request handling with safe shared-memory access via reader-writer locks (`std::shared_mutex`).
- **Core Commands**: `SET`, `GET`, `DEL`, `EXISTS`, `KEYS`, `FLUSHALL`.
- **Expiry System**: TTL based expiration with background eviction thread (`SETEX`, `EXPIRE`, `TTL`).
- **LRU Cache Eviction**: Configurable max memory limit using O(1) doubly-linked list + hash map.
- **Persistence**: 
  - **AOF (Append Only File)**: Logs write commands for crash recovery.
  - **RDB Snapshots**: Point-in-time binary snapshots with `SAVE` and `BGSAVE` background threading.
- **Monitoring**: Real-time stats engine (`INFO`).

## Build Instructions

Requirements:
- C++20 Compatible Compiler (MSVC, GCC, Clang)
- CMake 3.15+

```bash
mkdir build
cd build
cmake ..
cmake --build . --config Release
```

## Scaling to Millions of Requests

To scale this architecture to handle millions of requests per second (RPS), the following architectural evolutions are required:

### 1. I/O Multiplexing & Event Loops
The current architecture assigns a thread per request or uses a thread-pool blocking on `recv`. For millions of RPS, we must switch to non-blocking I/O multiplexing (e.g., `epoll` on Linux, `kqueue` on BSD, or `I/O Completion Ports (IOCP)` on Windows). This avoids context switching overhead and handles tens of thousands of concurrent connections efficiently.

### 2. Lock-Free Data Structures
Using `std::shared_mutex` creates high contention under heavy parallel write loads. To scale:
- Implement **Sharding**: Divide the hash map into `N` shards, each with its own mutex. A hash of the key determines the shard.
- Use **Lock-Free Hash Maps**: Utilize concurrent data structures (like leapfrog probing or relativistic hash tables) to completely eliminate locking overhead.

### 3. Distributed Architecture (Clustering)
A single node is bounded by its RAM and CPU.
- Implement **Consistent Hashing**: Distribute keys across multiple nodes evenly.
- **Gossip Protocol**: Nodes communicate cluster state via decentralized heartbeats, similar to Redis Cluster.

### 4. Zero-Copy Networking
Bypass the kernel network stack by using technologies like **eBPF**, **DPDK**, or `io_uring` to reduce the overhead of copying packets between kernel and user space.
