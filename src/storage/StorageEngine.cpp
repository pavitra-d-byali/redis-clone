#include "storage/StorageEngine.h"
#include "cache/LruCache.h"

namespace redis_clone {

bool StorageEngine::set(const std::string& key, const std::string& value) {
    std::unique_lock<std::shared_mutex> lock(mutex_);
    data_[key] = value;
    LruCache::getInstance().insert(key, key.size() + value.size());
    
    while (true) {
        std::string evict_key = LruCache::getInstance().evict();
        if (evict_key.empty()) break;
        data_.erase(evict_key);
    }
    return true;
}

std::optional<std::string> StorageEngine::get(const std::string& key) {
    std::shared_lock<std::shared_mutex> lock(mutex_);
    auto it = data_.find(key);
    if (it != data_.end()) {
        LruCache::getInstance().access(key);
        return it->second;
    }
    return std::nullopt;
}

bool StorageEngine::del(const std::string& key) {
    std::unique_lock<std::shared_mutex> lock(mutex_);
    bool erased = data_.erase(key) > 0;
    if (erased) {
        LruCache::getInstance().remove(key);
    }
    return erased;
}

bool StorageEngine::exists(const std::string& key) {
    std::shared_lock<std::shared_mutex> lock(mutex_);
    return data_.find(key) != data_.end();
}

std::vector<std::string> StorageEngine::keys() {
    std::shared_lock<std::shared_mutex> lock(mutex_);
    std::vector<std::string> result;
    result.reserve(data_.size());
    for (const auto& pair : data_) {
        result.push_back(pair.first);
    }
    return result;
}

void StorageEngine::flushall() {
    std::unique_lock<std::shared_mutex> lock(mutex_);
    data_.clear();
    LruCache::getInstance().clear();
}

} // namespace redis_clone
