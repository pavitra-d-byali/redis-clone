#pragma once
#include <string>
#include <mutex>
#include <thread>
#include <atomic>

namespace redis_clone {

class RdbSnapshotter {
public:
    static RdbSnapshotter& getInstance() {
        static RdbSnapshotter instance;
        return instance;
    }

    bool save(const std::string& filepath = "dump.rdb");
    bool bgsave(const std::string& filepath = "dump.rdb");

private:
    RdbSnapshotter();
    ~RdbSnapshotter();
    
    std::mutex mutex_;
    std::atomic<bool> is_saving_;
    std::thread save_thread_;
};

} // namespace redis_clone
