// DetectionsSmoother.h - 时间维度检测平滑
#pragma once
#include "Detection.h"
#include <map>

namespace vpp {

class DetectionsSmoother {
public:
    explicit DetectionsSmoother(int min_hits = 3, float alpha = 0.6f);
    Detections smooth(const Detections& detections);
    void reset();
private:
    int min_hits_;
    float alpha_;
    struct SmoothEntry { cv::Rect bbox; float conf; int hits; int misses; };
    std::map<int, SmoothEntry> history_;
};

} // namespace vpp
