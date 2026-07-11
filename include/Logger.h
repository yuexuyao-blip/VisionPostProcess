// Logger.h - 简易日志工具
// Provides thread-safe logging with timestamps for industrial use
#pragma once
#include <iostream>
#include <sstream>
#include <chrono>
#include <iomanip>
#include <mutex>
#include <ctime>

namespace vpp {

// 日志级别
enum class LogLevel { DEBUG = 0, INFO = 1, WARN = 2, ERROR_ = 3 };

// 线程安全日志器（单例模式）
class Logger {
public:
    static Logger& instance() {
        static Logger inst;
        return inst;
    }

    void setLevel(LogLevel level) { level_ = level; }

    void log(LogLevel level, const std::string& msg) {
        if (static_cast<int>(level) < static_cast<int>(level_)) return;
        std::lock_guard<std::mutex> lock(mutex_);
        auto now = std::chrono::system_clock::now();
        auto t = std::chrono::system_clock::to_time_t(now);
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                      now.time_since_epoch()) % 1000;
        std::cerr << "[" << formatTime(t) << "."
                  << std::setfill('0') << std::setw(3) << ms.count() << "] "
                  << levelStr(level) << " " << msg << std::endl;
    }

    static void info(const std::string& msg)  { instance().log(LogLevel::INFO, msg); }
    static void warn(const std::string& msg)  { instance().log(LogLevel::WARN, msg); }
    static void error(const std::string& msg) { instance().log(LogLevel::ERROR_, msg); }
    static void debug(const std::string& msg) { instance().log(LogLevel::DEBUG, msg); }

private:
    LogLevel level_ = LogLevel::INFO;
    std::mutex mutex_;

    static std::string formatTime(std::time_t t) {
        char buf[16];
        std::strftime(buf, sizeof(buf), "%H:%M:%S", std::localtime(&t));
        return buf;
    }

    static const char* levelStr(LogLevel l) {
        switch (l) {
            case LogLevel::DEBUG:  return "DEBUG";
            case LogLevel::INFO:   return "INFO ";
            case LogLevel::WARN:   return "WARN ";
            case LogLevel::ERROR_: return "ERROR";
        }
        return "?    ";
    }
};

#define VPP_LOG_INFO(msg)  Logger::info(msg)
#define VPP_LOG_WARN(msg)  Logger::warn(msg)
#define VPP_LOG_ERROR(msg) Logger::error(msg)
#define VPP_LOG_DEBUG(msg) Logger::debug(msg)

} // namespace vpp
