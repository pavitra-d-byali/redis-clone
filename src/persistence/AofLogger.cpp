#include "persistence/AofLogger.h"
#include "protocol/RespParser.h"
#include "storage/StorageEngine.h"
#include "utils/Logger.h"
#include <iostream>

namespace redis_clone {

AofLogger::AofLogger() {
    aof_file_.open("appendonly.aof", std::ios::app | std::ios::binary);
    if (!aof_file_.is_open()) {
        LOG_ERROR("Failed to open AOF file.");
    }
}

AofLogger::~AofLogger() {
    if (aof_file_.is_open()) {
        aof_file_.close();
    }
}

void AofLogger::logCommand(const std::string& raw_resp) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (aof_file_.is_open()) {
        aof_file_.write(raw_resp.c_str(), raw_resp.size());
        aof_file_.flush();
    }
}

void AofLogger::replay(const std::string& filepath) {
    LOG_INFO("Replaying AOF log is not fully implemented in this version.");
}

} // namespace redis_clone
