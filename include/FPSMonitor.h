// FPSMonitor.h - 滑动窗口帧率监控
#pragma once
#include <chrono>
#include <vector>

namespace vpp {

class FPSMonitor {
public:
    explicit FPSMonitor(int window_size = 30);
    void tick();                    // 记录当前帧时间戳
    double getFPS() const;          // 滑动窗口平均FPS
    double getAverageLatency() const; // 平均帧间隔(ms)
    void reset();
private:
    int window_size_;
    std::vector<std::chrono::steady_clock::time_point> timestamps_;
};

} // namespace vpp
