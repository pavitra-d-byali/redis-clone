#pragma once
#include <iostream>
#include <string>
#include <mutex>
#include <chrono>
#include <iomanip>

namespace redis_clone {

enum class LogLevel {
    DEBUG,
    INFO,
    WARNING,
    ERR
};

class Logger {
public:
    static Logger& getInstance() {
        static Logger instance;
        return instance;
    }

    void log(LogLevel level, const std::string& message);

private:
    Logger() = default;
    ~Logger() = default;
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    std::mutex mtx_;
    std::string levelToString(LogLevel level);
    std::string getCurrentTime();
};

#define LOG_DEBUG(msg) redis_clone::Logger::getInstance().log(redis_clone::LogLevel::DEBUG, msg)
#define LOG_INFO(msg) redis_clone::Logger::getInstance().log(redis_clone::LogLevel::INFO, msg)
#define LOG_WARN(msg) redis_clone::Logger::getInstance().log(redis_clone::LogLevel::WARNING, msg)
#define LOG_ERROR(msg) redis_clone::Logger::getInstance().log(redis_clone::LogLevel::ERR, msg)

} // namespace redis_clone
