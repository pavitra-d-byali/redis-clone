#pragma once

#include <string>
#include <unordered_map>
#include <list>
#include <mutex>

namespace redis_clone {

class LruCache {
public:
    static LruCache& getInstance() {
        static LruCache instance;
        return instance;
    }

    void setMaxMemory(size_t max_bytes);
    
    void access(const std::string& key);
    void insert(const std::string& key, size_t size);
    void remove(const std::string& key);
    
    std::string evict();
    void clear();
    size_t getMemoryUsage();

private:
    LruCache() : max_memory_(100 * 1024 * 1024), current_memory_(0) {}
    ~LruCache() = default;

    size_t max_memory_;
    size_t current_memory_;

    std::list<std::string> order_;
    std::unordered_map<std::string, std::pair<std::list<std::string>::iterator, size_t>> map_;
    std::mutex mutex_;
};

} // namespace redis_clone
