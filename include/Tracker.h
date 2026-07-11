// Tracker.h - 跟踪器接口与实现
// 对标 roboflow Supervision 简化版跟踪
// 架构: ITracker接口 + IoUTracker实现（可扩展Sort/ByteTrack等）
//
// 新增跟踪器只需继承ITracker:
//   class ByteTrack : public ITracker { ... };
//
// 用法示例:
//   IoUTracker tracker(0.5f, 30);
//   tracker.update(detections);  // 为每个Detection分配tracker_id
#pragma once
#include "Detection.h"

namespace vpp {

// ===================== 跟踪器接口 =====================
class ITracker {
public:
    virtual ~ITracker() = default;
    virtual void update(Detections& detections) = 0;
    virtual int getActiveCount() const = 0;
};

// ===================== IOU跟踪器 =====================
class IoUTracker : public ITracker {
public:
    IoUTracker(float iou_threshold = 0.5f, int max_lost = 30);

    // 更新跟踪（为每个Detection分配tracker_id）
    void update(Detections& detections) override;

    int getActiveCount() const override;

private:
    float iou_threshold_;
    int max_lost_;
    int next_id_ = 0;

    struct TrackInfo {
        int id;
        cv::Rect last_bbox;
        int lost_count = 0;
        bool active = true;
    };

    std::vector<TrackInfo> tracks_;

    // 计算两个矩形的IoU
    float calculateIoU(const cv::Rect& a, const cv::Rect& b) const;
};

// ===================== ByteTrack跟踪器 =====================
// 两阶段匹配：高分检测优先匹配，低分检测二阶段匹配未匹配tracks
class ByteTrack : public ITracker {
public:
    ByteTrack(float high_thresh = 0.6f, float low_thresh = 0.2f,
              float iou_threshold = 0.3f, int max_lost = 30);

    void update(Detections& detections) override;
    int getActiveCount() const override;

private:
    float high_thresh_;
    float low_thresh_;
    float iou_threshold_;
    int max_lost_;
    int next_id_ = 0;

    struct Track {
        int id;
        cv::Rect bbox;
        float score;
        int lost_count = 0;
    };

    std::vector<Track> tracks_;

    float calculateIoU(const cv::Rect& a, const cv::Rect& b) const;

    // 贪心匹配：返回匹配对 (track_idx, det_idx)
    std::vector<std::pair<int,int>> greedyMatch(
        const std::vector<Track>& tracks,
        const std::vector<int>& det_indices,
        const Detections& detections);
};

} // namespace vpp
