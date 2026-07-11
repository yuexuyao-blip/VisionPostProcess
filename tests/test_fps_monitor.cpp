// test_fps_monitor.cpp - FPSMonitor单元测试
#include "FPSMonitor.h"
#include <cassert>
#include <iostream>
#include <thread>
#include <chrono>
#include <cmath>

using namespace vpp;

static void testZeroTicks() {
    FPSMonitor monitor(30);
    assert(monitor.getFPS() == 0.0);
    assert(monitor.getAverageLatency() == 0.0);
    std::cout << "[PASS] testZeroTicks" << std::endl;
}

static void testOneTick() {
    FPSMonitor monitor(30);
    monitor.tick();
    // 至少需要2帧才能计算FPS
    assert(monitor.getFPS() == 0.0);
    assert(monitor.getAverageLatency() == 0.0);
    std::cout << "[PASS] testOneTick" << std::endl;
}

static void testApprox30FPS() {
    FPSMonitor monitor(30);
    // Record actual start/end time to verify FPS calculation independently
    auto t_start = std::chrono::steady_clock::now();
    for (int i = 0; i < 30; ++i) {
        monitor.tick();
        std::this_thread::sleep_for(std::chrono::milliseconds(33));
    }
    auto t_end = std::chrono::steady_clock::now();
    double actual_seconds = std::chrono::duration<double>(t_end - t_start).count();
    double expected_fps = 29.0 / actual_seconds; // 29 intervals in actual_seconds

    double fps = monitor.getFPS();
    std::cout << "  Measured FPS: " << fps << ", Expected FPS: " << expected_fps << std::endl;
    // FPS should match the actual elapsed time (within 15% tolerance for timing jitter)
    double tolerance = expected_fps * 0.15;
    assert(std::abs(fps - expected_fps) < tolerance);

    double latency = monitor.getAverageLatency();
    std::cout << "  Measured latency: " << latency << " ms" << std::endl;
    double expected_latency = (actual_seconds * 1000.0) / 29.0;
    assert(std::abs(latency - expected_latency) < expected_latency * 0.15);

    std::cout << "[PASS] testApprox30FPS" << std::endl;
}

static void testSlidingWindowOverflow() {
    FPSMonitor monitor(30);
    // tick 100次后timestamps_.size() <= window_size_
    for (int i = 0; i < 100; ++i) {
        monitor.tick();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    // 内部无法直接访问timestamps_，但通过getFPS不崩溃和latency合理来间接验证
    double fps = monitor.getFPS();
    double latency = monitor.getAverageLatency();
    std::cout << "  After 100 ticks - FPS: " << fps << ", latency: " << latency << " ms" << std::endl;
    // FPS should be positive and reasonable
    assert(fps > 0.0);
    assert(latency > 0.0);
    std::cout << "[PASS] testSlidingWindowOverflow" << std::endl;
}

static void testReset() {
    FPSMonitor monitor(30);
    for (int i = 0; i < 5; ++i) {
        monitor.tick();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    assert(monitor.getFPS() > 0.0);

    monitor.reset();
    assert(monitor.getFPS() == 0.0);
    assert(monitor.getAverageLatency() == 0.0);

    std::cout << "[PASS] testReset" << std::endl;
}

static void testSmallWindow() {
    // window_size = 5
    FPSMonitor monitor(5);
    for (int i = 0; i < 10; ++i) {
        monitor.tick();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    double fps = monitor.getFPS();
    assert(fps > 0.0);
    std::cout << "  Small window (5) FPS: " << fps << std::endl;
    std::cout << "[PASS] testSmallWindow" << std::endl;
}

int main() {
    testZeroTicks();
    testOneTick();
    testApprox30FPS();
    testSlidingWindowOverflow();
    testReset();
    testSmallWindow();
    std::cout << "\nAll FPSMonitor tests passed!" << std::endl;
    return 0;
}
