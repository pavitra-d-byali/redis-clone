#pragma once

#include <string>
#include <fstream>
#include <mutex>

namespace redis_clone {

class AofLogger {
public:
    static AofLogger& getInstance() {
        static AofLogger instance;
        return instance;
    }

    void logCommand(const std::string& raw_resp);
    void replay(const std::string& filepath);

private:
    AofLogger();
    ~AofLogger();
    AofLogger(const AofLogger&) = delete;
    AofLogger& operator=(const AofLogger&) = delete;

    std::ofstream aof_file_;
    std::mutex mutex_;
};

} // namespace redis_clone
