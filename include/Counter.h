// Counter.h - 计数器接口与实现
// 对标 roboflow Supervision LineZone / PolygonZone
// 架构: ICounter接口 + 具体实现（插件式扩展）
//
// 新增计数器只需继承ICounter:
//   class MyCounter : public ICounter {
//       int getCount() const override;
//       cv::Mat annotate(const cv::Mat&) const override;
//   };
//
// 用法示例:
//   LineZone line({100, 200}, {300, 200});
//   auto result = line.trigger(detections);
//   cv::Mat annotated = line.annotate(scene);
#pragma once
#include "Detection.h"
#include <opencv2/opencv.hpp>
#include <set>
#include <map>
#include <string>
#include <vector>

namespace vpp {

// ===================== 计数器接口 =====================
class ICounter {
public:
    virtual ~ICounter() = default;
    virtual int getCount() const = 0;
    virtual cv::Mat annotate(const cv::Mat& scene) const = 0;
};

// ===================== 越线计数器 =====================
class LineZone : public ICounter {
public:
    LineZone(const cv::Point& start, const cv::Point& end);

    struct CountResult {
        int in_count = 0;      // 进入计数
        int out_count = 0;     // 离开计数
        std::vector<int> in_ids;
        std::vector<int> out_ids;
    };

    // 触发计数（传入当前帧检测结果）
    CountResult trigger(const Detections& detections);

    // 绘制计数线和计数显示
    cv::Mat annotate(const cv::Mat& scene) const override;

    int getCount() const override { return in_count_ + out_count_; }
    int getInCount() const { return in_count_; }
    int getOutCount() const { return out_count_; }

private:
    cv::Point start_, end_;
    int in_count_ = 0;
    int out_count_ = 0;
    std::map<int, cv::Point> last_positions_;  // tracker_id -> 上次位置
    std::set<int> counted_ids_;                 // 已计数的ID

    // 判断线段穿越
    bool isCrossing(const cv::Point& prev, const cv::Point& curr) const;
    // 判断方向 (true=进入, false=离开)
    bool isInDirection(const cv::Point& prev, const cv::Point& curr) const;
};

// ===================== 区域计数器 =====================
class PolygonZone : public ICounter {
public:
    PolygonZone(const std::vector<cv::Point>& polygon);

    struct ZoneResult {
        int count = 0;
        std::vector<int> inside_ids;
        std::vector<cv::Rect> inside_boxes;
    };

    ZoneResult trigger(const Detections& detections);

    // 绘制区域和计数
    cv::Mat annotate(const cv::Mat& scene) const override;
    // 带结果的绘制
    cv::Mat annotate(const cv::Mat& scene, const ZoneResult& result) const;

    int getCount() const override { return last_count_; }

private:
    std::vector<cv::Point> polygon_;
    int last_count_ = 0;

    bool isInside(const cv::Point& point) const;
    bool isInside(const cv::Rect& bbox) const;
};

// ===================== 多区域管理器 =====================
class ZoneManager {
public:
    void addZone(const std::string& name, const std::vector<cv::Point>& polygon);
    void removeAll();

    struct ZoneStatus {
        std::string name;
        int count;
        PolygonZone::ZoneResult result;
    };

    std::vector<ZoneStatus> trigger(const Detections& detections);
    cv::Mat annotate(const cv::Mat& scene, const std::vector<ZoneStatus>& statuses) const;

private:
    std::vector<std::pair<std::string, PolygonZone>> zones_;
};

} // namespace vpp
