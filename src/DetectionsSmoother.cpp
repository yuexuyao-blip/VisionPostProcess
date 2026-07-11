// DetectionsSmoother.cpp - 时间维度检测平滑实现
#include "DetectionsSmoother.h"
#include "Logger.h"
#include <algorithm>
#include <cmath>

namespace vpp {

DetectionsSmoother::DetectionsSmoother(int min_hits, float alpha)
    : min_hits_(min_hits), alpha_(alpha) {
    if (min_hits_ < 1) min_hits_ = 1;
    if (alpha_ < 0.0f) alpha_ = 0.0f;
    if (alpha_ > 1.0f) alpha_ = 1.0f;
}

Detections DetectionsSmoother::smooth(const Detections& detections) {
    Detections result;

    // 标记本次帧中哪些 tracker_id 被检测到
    std::map<int, bool> seen;

    for (const auto& det : detections.items) {
        // 无 tracker_id 的检测直接透传
        if (det.tracker_id == -1) {
            result.add(det);
            continue;
        }

        int tid = det.tracker_id;
        seen[tid] = true;

        auto it = history_.find(tid);
        if (it == history_.end()) {
            // 首次出现：hits=1，不输出
            SmoothEntry entry;
            entry.bbox = det.bbox;
            entry.conf = det.confidence;
            entry.hits = 1;
            entry.misses = 0;
            history_[tid] = entry;
        } else {
            // 已存在：EMA平滑
            SmoothEntry& entry = it->second;
            float a = alpha_;
            int new_x = static_cast<int>(a * det.bbox.x + (1.0f - a) * entry.bbox.x);
            int new_y = static_cast<int>(a * det.bbox.y + (1.0f - a) * entry.bbox.y);
            int new_w = static_cast<int>(a * det.bbox.width + (1.0f - a) * entry.bbox.width);
            int new_h = static_cast<int>(a * det.bbox.height + (1.0f - a) * entry.bbox.height);

            entry.bbox = cv::Rect(new_x, new_y, new_w, new_h);
            entry.conf = det.confidence;
            entry.hits++;
            entry.misses = 0;

            // hits >= min_hits 时才输出
            if (entry.hits >= min_hits_) {
                Detection smoothed = det;
                smoothed.bbox = entry.bbox;
                result.add(smoothed);
            }
        }
    }

    // 处理未在本次帧中出现的 tracker_id（misses 递增）
    for (auto it = history_.begin(); it != history_.end(); ) {
        int tid = it->first;
        if (seen.find(tid) == seen.end()) {
            // 本次未检测到
            it->second.misses++;
            if (it->second.misses > 3) {
                it = history_.erase(it);
                continue;
            }
        }
        ++it;
    }

    return result;
}

void DetectionsSmoother::reset() {
    history_.clear();
}

} // namespace vpp
