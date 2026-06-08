#include "cache/LruCache.h"

namespace redis_clone {

void LruCache::setMaxMemory(size_t max_bytes) {
    std::lock_guard<std::mutex> lock(mutex_);
    max_memory_ = max_bytes;
}

void LruCache::access(const std::string& key) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = map_.find(key);
    if (it != map_.end()) {
        order_.erase(it->second.first);
        order_.push_front(key);
        it->second.first = order_.begin();
    }
}

void LruCache::insert(const std::string& key, size_t size) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = map_.find(key);
    if (it != map_.end()) {
        current_memory_ -= it->second.second;
        order_.erase(it->second.first);
    }
    
    order_.push_front(key);
    map_[key] = {order_.begin(), size};
    current_memory_ += size;
}

void LruCache::remove(const std::string& key) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = map_.find(key);
    if (it != map_.end()) {
        current_memory_ -= it->second.second;
        order_.erase(it->second.first);
        map_.erase(it);
    }
}

std::string LruCache::evict() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (current_memory_ <= max_memory_ || order_.empty()) {
        return "";
    }
    
    std::string lru_key = order_.back();
    auto it = map_.find(lru_key);
    if (it != map_.end()) {
        current_memory_ -= it->second.second;
        map_.erase(it);
    }
    order_.pop_back();
    return lru_key;
}

void LruCache::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    order_.clear();
    map_.clear();
    current_memory_ = 0;
}

size_t LruCache::getMemoryUsage() {
    std::lock_guard<std::mutex> lock(mutex_);
    return current_memory_;
}

} // namespace redis_clone
