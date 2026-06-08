#include "storage/ExpiryManager.h"
#include "storage/StorageEngine.h"
#include "utils/Logger.h"

namespace redis_clone {

ExpiryManager::ExpiryManager() : running_(false) {}

ExpiryManager::~ExpiryManager() {
    stop();
}

void ExpiryManager::setExpire(const std::string& key, int seconds) {
    std::lock_guard<std::mutex> lock(mutex_);
    expiry_data_[key] = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
}

long long ExpiryManager::ttl(const std::string& key) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = expiry_data_.find(key);
    if (it != expiry_data_.end()) {
        auto now = std::chrono::steady_clock::now();
        if (now >= it->second) {
            return -2; // Expired
        }
        return std::chrono::duration_cast<std::chrono::seconds>(it->second - now).count();
    }
    return -1; // No expiry set
}

void ExpiryManager::removeExpire(const std::string& key) {
    std::lock_guard<std::mutex> lock(mutex_);
    expiry_data_.erase(key);
}

void ExpiryManager::start() {
    if (!running_) {
        running_ = true;
        worker_thread_ = std::thread(&ExpiryManager::backgroundWorker, this);
    }
}

void ExpiryManager::stop() {
    if (running_) {
        running_ = false;
        cv_.notify_all();
        if (worker_thread_.joinable()) {
            worker_thread_.join();
        }
    }
}

void ExpiryManager::backgroundWorker() {
    while (running_) {
        {
            std::unique_lock<std::mutex> lock(mutex_);
            cv_.wait_for(lock, std::chrono::milliseconds(100), [this] { return !running_; });
            
            if (!running_) break;

            auto now = std::chrono::steady_clock::now();
            for (auto it = expiry_data_.begin(); it != expiry_data_.end(); ) {
                if (now >= it->second) {
                    StorageEngine::getInstance().del(it->first);
                    it = expiry_data_.erase(it);
                } else {
                    ++it;
                }
            }
        }
    }
}

} // namespace redis_clone
