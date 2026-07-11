// FPSMonitor.cpp - 滑动窗口帧率监控实现
#include "FPSMonitor.h"
#include "Logger.h"
#include <algorithm>

namespace vpp {

FPSMonitor::FPSMonitor(int window_size) : window_size_(window_size) {
    if (window_size_ < 2) window_size_ = 2;
    timestamps_.reserve(window_size_ + 1);
}

void FPSMonitor::tick() {
    timestamps_.push_back(std::chrono::steady_clock::now());
    // 滑动窗口：保持最多 window_size_ 个时间戳
    if (static_cast<int>(timestamps_.size()) > window_size_) {
        timestamps_.erase(timestamps_.begin());
    }
}

double FPSMonitor::getFPS() const {
    if (timestamps_.size() < 2) return 0.0;
    auto duration = timestamps_.back() - timestamps_.front();
    double seconds = std::chrono::duration<double>(duration).count();
    if (seconds <= 0.0) return 0.0;
    // FPS = (number_of_intervals) / (total_time)
    // intervals = timestamps_.size() - 1
    return static_cast<double>(timestamps_.size() - 1) / seconds;
}

double FPSMonitor::getAverageLatency() const {
    if (timestamps_.size() < 2) return 0.0;
    auto duration = timestamps_.back() - timestamps_.front();
    double ms = std::chrono::duration<double, std::milli>(duration).count();
    return ms / static_cast<double>(timestamps_.size() - 1);
}

void FPSMonitor::reset() {
    timestamps_.clear();
}

} // namespace vpp
