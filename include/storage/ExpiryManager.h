#pragma once

#include <unordered_map>
#include <string>
#include <mutex>
#include <thread>
#include <chrono>
#include <atomic>
#include <condition_variable>

namespace redis_clone {

class ExpiryManager {
public:
    static ExpiryManager& getInstance() {
        static ExpiryManager instance;
        return instance;
    }

    void setExpire(const std::string& key, int seconds);
    long long ttl(const std::string& key);
    void removeExpire(const std::string& key);
    
    void start();
    void stop();

private:
    ExpiryManager();
    ~ExpiryManager();
    ExpiryManager(const ExpiryManager&) = delete;
    ExpiryManager& operator=(const ExpiryManager&) = delete;

    void backgroundWorker();

    std::unordered_map<std::string, std::chrono::steady_clock::time_point> expiry_data_;
    mutable std::mutex mutex_;
    
    std::thread worker_thread_;
    std::atomic<bool> running_;
    std::condition_variable cv_;
};

} // namespace redis_clone
