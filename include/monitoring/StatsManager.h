#pragma once

#include <atomic>
#include <chrono>
#include <string>

namespace redis_clone {

class StatsManager {
public:
    static StatsManager& getInstance() {
        static StatsManager instance;
        return instance;
    }

    void incrementRequests();
    void incrementCacheHits();
    void incrementCacheMisses();
    void addClient();
    void removeClient();
    
    std::string generateInfo();

private:
    StatsManager();
    ~StatsManager() = default;

    std::atomic<long long> total_requests_{0};
    std::atomic<long long> cache_hits_{0};
    std::atomic<long long> cache_misses_{0};
    std::atomic<int> active_clients_{0};
    std::chrono::steady_clock::time_point start_time_;
};

} // namespace redis_clone
