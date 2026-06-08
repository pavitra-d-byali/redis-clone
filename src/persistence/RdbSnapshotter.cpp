#include "persistence/RdbSnapshotter.h"
#include "storage/StorageEngine.h"
#include "utils/Logger.h"
#include <fstream>
#include <iostream>

namespace redis_clone {

RdbSnapshotter::RdbSnapshotter() : is_saving_(false) {}

RdbSnapshotter::~RdbSnapshotter() {
    if (save_thread_.joinable()) {
        save_thread_.join();
    }
}

bool RdbSnapshotter::save(const std::string& filepath) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (is_saving_) {
        LOG_WARN("RDB Save already in progress.");
        return false;
    }

    LOG_INFO("Starting RDB snapshot to " + filepath);
    
    std::ofstream out(filepath, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        LOG_ERROR("Failed to open RDB file for writing.");
        return false;
    }

    auto keys = StorageEngine::getInstance().keys();
    for (const auto& key : keys) {
        auto val_opt = StorageEngine::getInstance().get(key);
        if (val_opt) {
            size_t klen = key.size();
            size_t vlen = val_opt->size();
            out.write(reinterpret_cast<const char*>(&klen), sizeof(klen));
            out.write(key.c_str(), klen);
            out.write(reinterpret_cast<const char*>(&vlen), sizeof(vlen));
            out.write(val_opt->c_str(), vlen);
        }
    }
    
    out.close();
    LOG_INFO("RDB snapshot saved.");
    return true;
}

bool RdbSnapshotter::bgsave(const std::string& filepath) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (is_saving_) {
        LOG_WARN("BGSAVE already in progress.");
        return false;
    }
    
    is_saving_ = true;
    if (save_thread_.joinable()) {
        save_thread_.join();
    }

    save_thread_ = std::thread([this, filepath]() {
        save(filepath);
        is_saving_ = false;
        LOG_INFO("BGSAVE completed.");
    });
    
    return true;
}

} // namespace redis_clone
