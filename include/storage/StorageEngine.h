#pragma once

#include <unordered_map>
#include <string>
#include <shared_mutex>
#include <optional>
#include <vector>

namespace redis_clone {

class StorageEngine {
public:
    static StorageEngine& getInstance() {
        static StorageEngine instance;
        return instance;
    }

    bool set(const std::string& key, const std::string& value);
    std::optional<std::string> get(const std::string& key);
    bool del(const std::string& key);
    bool exists(const std::string& key);
    std::vector<std::string> keys();
    void flushall();

private:
    StorageEngine() = default;
    ~StorageEngine() = default;
    StorageEngine(const StorageEngine&) = delete;
    StorageEngine& operator=(const StorageEngine&) = delete;

    std::unordered_map<std::string, std::string> data_;
    mutable std::shared_mutex mutex_;
};

} // namespace redis_clone
