// Counter.cpp - 计数器实现
// 所有OpenCV操作均有try-catch保护
// LineZone: 越线计数（射线法判断穿越+方向）
// PolygonZone: 区域计数（pointPolygonTest）
#include "Counter.h"
#include "Annotator.h"  // ColorPalette
#include "Logger.h"
#include <cmath>
#include <algorithm>

namespace vpp {

// ===================== LineZone =====================

LineZone::LineZone(const cv::Point& start, const cv::Point& end)
    : start_(start), end_(end) {
    VPP_LOG_INFO("LineZone创建: (" + std::to_string(start.x) + "," + std::to_string(start.y) +
                 ") -> (" + std::to_string(end.x) + "," + std::to_string(end.y) + ")");
}

// 判断线段prev->curr是否穿越线段start_->end_
bool LineZone::isCrossing(const cv::Point& prev, const cv::Point& curr) const {
    auto cross = [](const cv::Point& O, const cv::Point& A, const cv::Point& B) -> float {
        return static_cast<float>((A.x - O.x) * (B.y - O.y) - (A.y - O.y) * (B.x - O.x));
    };
    float d1 = cross(start_, end_, prev);
    float d2 = cross(start_, end_, curr);
    float d3 = cross(prev, curr, start_);
    float d4 = cross(prev, curr, end_);
    return ((d1 > 0 && d2 < 0) || (d1 < 0 && d2 > 0)) &&
           ((d3 > 0 && d4 < 0) || (d3 < 0 && d4 > 0));
}

// 判断穿越方向 (true=进入, false=离开)
bool LineZone::isInDirection(const cv::Point& prev, const cv::Point& curr) const {
    cv::Point2f lineDir(end_.x - start_.x, end_.y - start_.y);
    cv::Point2f normal(-lineDir.y, lineDir.x);
    float normLen = std::sqrt(normal.x * normal.x + normal.y * normal.y);
    if (normLen < 1e-6f) return true;
    normal.x /= normLen;
    normal.y /= normLen;
    cv::Point2f move(curr.x - prev.x, curr.y - prev.y);
    float dot = move.x * normal.x + move.y * normal.y;
    return dot > 0;
}

LineZone::CountResult LineZone::trigger(const Detections& detections) {
    CountResult result;
    try {
        for (const auto& det : detections.items) {
            int tid = det.tracker_id;
            if (tid < 0) continue;

            cv::Point center = det.center();
            auto it = last_positions_.find(tid);
            if (it != last_positions_.end()) {
                cv::Point prev = it->second;
                if (isCrossing(prev, center)) {
                    if (counted_ids_.find(tid) == counted_ids_.end()) {
                        if (isInDirection(prev, center)) {
                            in_count_++;
                            result.in_ids.push_back(tid);
                        } else {
                            out_count_++;
                            result.out_ids.push_back(tid);
                        }
                        counted_ids_.insert(tid);
                        VPP_LOG_DEBUG("LineZone计数: ID=" + std::to_string(tid) +
                                     " dir=" + (isInDirection(prev, center) ? "IN" : "OUT"));
                    }
                }
            }
            last_positions_[tid] = center;
        }
        result.in_count = in_count_;
        result.out_count = out_count_;
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("LineZone::trigger异常: ") + e.what());
    }
    return result;
}

cv::Mat LineZone::annotate(const cv::Mat& scene) const {
    if (scene.empty()) return cv::Mat();
    cv::Mat output;
    try {
        output = scene.clone();
        cv::line(output, start_, end_, ColorPalette::BLUE(), 2, cv::LINE_AA);
        cv::circle(output, start_, 4, ColorPalette::BLUE(), cv::FILLED, cv::LINE_AA);
        cv::circle(output, end_, 4, ColorPalette::BLUE(), cv::FILLED, cv::LINE_AA);

        std::string inLabel = "IN: " + std::to_string(in_count_);
        std::string outLabel = "OUT: " + std::to_string(out_count_);
        int baseline = 0;
        cv::Size inSize = cv::getTextSize(inLabel, cv::FONT_HERSHEY_SIMPLEX, 0.6, 2, &baseline);
        cv::Size outSize = cv::getTextSize(outLabel, cv::FONT_HERSHEY_SIMPLEX, 0.6, 2, &baseline);

        cv::Point inPos(start_.x - inSize.width / 2, start_.y - inSize.height - 10);
        cv::Point outPos(end_.x - outSize.width / 2, end_.y - outSize.height - 10);
        if (inPos.y < 0) inPos.y = start_.y + inSize.height + 20;
        if (outPos.y < 0) outPos.y = end_.y + outSize.height + 20;

        cv::rectangle(output, cv::Rect(inPos.x - 3, inPos.y - inSize.height - 3,
                                       inSize.width + 6, inSize.height + 6),
                      ColorPalette::GREEN(), cv::FILLED);
        cv::putText(output, inLabel, inPos, cv::FONT_HERSHEY_SIMPLEX, 0.6,
                    ColorPalette::WHITE(), 2, cv::LINE_AA);

        cv::rectangle(output, cv::Rect(outPos.x - 3, outPos.y - outSize.height - 3,
                                       outSize.width + 6, outSize.height + 6),
                      ColorPalette::RED(), cv::FILLED);
        cv::putText(output, outLabel, outPos, cv::FONT_HERSHEY_SIMPLEX, 0.6,
                    ColorPalette::WHITE(), 2, cv::LINE_AA);
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("LineZone::annotate异常: ") + e.what());
        return scene.clone();
    }
    return output;
}

// ===================== PolygonZone =====================

PolygonZone::PolygonZone(const std::vector<cv::Point>& polygon) : polygon_(polygon) {
    VPP_LOG_INFO("PolygonZone创建: " + std::to_string(polygon.size()) + " 个顶点");
}

bool PolygonZone::isInside(const cv::Point& point) const {
    if (polygon_.size() < 3) return false;
    return cv::pointPolygonTest(polygon_, point, false) >= 0;
}

bool PolygonZone::isInside(const cv::Rect& bbox) const {
    return isInside(bbox.tl() + cv::Point(bbox.width / 2, bbox.height / 2));
}

PolygonZone::ZoneResult PolygonZone::trigger(const Detections& detections) {
    ZoneResult result;
    try {
        for (const auto& det : detections.items) {
            if (isInside(det.bbox)) {
                result.count++;
                result.inside_ids.push_back(det.tracker_id);
                result.inside_boxes.push_back(det.bbox);
            }
        }
        last_count_ = result.count;
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("PolygonZone::trigger异常: ") + e.what());
    }
    return result;
}

cv::Mat PolygonZone::annotate(const cv::Mat& scene) const {
    return annotate(scene, ZoneResult{last_count_, {}, {}});
}

cv::Mat PolygonZone::annotate(const cv::Mat& scene, const ZoneResult& result) const {
    if (scene.empty()) return cv::Mat();
    cv::Mat output;
    try {
        output = scene.clone();
        if (polygon_.size() < 2) return output;

        // 绘制多边形轮廓
        cv::polylines(output, polygon_, true, ColorPalette::BLUE(), 2, cv::LINE_AA);

        // 半透明填充
        cv::Mat overlay = output.clone();
        cv::fillPoly(overlay, polygon_, ColorPalette::BLUE());
        cv::addWeighted(overlay, 0.2, output, 0.8, 0.0, output);

        // 在重心位置显示计数
        cv::Moments m = cv::moments(polygon_);
        if (m.m00 != 0) {
            cv::Point centroid(static_cast<int>(m.m10 / m.m00),
                               static_cast<int>(m.m01 / m.m00));
            std::string countText = std::to_string(result.count);
            int baseline = 0;
            cv::Size textSize = cv::getTextSize(countText, cv::FONT_HERSHEY_SIMPLEX, 1.0, 2, &baseline);
            cv::Point textOrg(centroid.x - textSize.width / 2, centroid.y + textSize.height / 2);
            cv::rectangle(output, cv::Rect(textOrg.x - 5, textOrg.y - textSize.height - 5,
                                           textSize.width + 10, textSize.height + 10),
                          ColorPalette::BLUE(), cv::FILLED);
            cv::putText(output, countText, textOrg, cv::FONT_HERSHEY_SIMPLEX, 1.0,
                        ColorPalette::WHITE(), 2, cv::LINE_AA);
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("PolygonZone::annotate异常: ") + e.what());
        return scene.clone();
    }
    return output;
}

// ===================== ZoneManager =====================

void ZoneManager::addZone(const std::string& name, const std::vector<cv::Point>& polygon) {
    zones_.emplace_back(name, PolygonZone(polygon));
    VPP_LOG_INFO("添加区域: " + name);
}

void ZoneManager::removeAll() {
    zones_.clear();
    VPP_LOG_INFO("清除所有区域");
}

std::vector<ZoneManager::ZoneStatus> ZoneManager::trigger(const Detections& detections) {
    std::vector<ZoneStatus> statuses;
    try {
        for (auto& [name, zone] : zones_) {
            ZoneStatus status;
            status.name = name;
            auto result = zone.trigger(detections);
            status.count = result.count;
            status.result = std::move(result);
            statuses.push_back(std::move(status));
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("ZoneManager::trigger异常: ") + e.what());
    }
    return statuses;
}

cv::Mat ZoneManager::annotate(const cv::Mat& scene,
                               const std::vector<ZoneStatus>& statuses) const {
    cv::Mat output = scene.clone();
    try {
        for (size_t i = 0; i < zones_.size() && i < statuses.size(); ++i) {
            output = zones_[i].second.annotate(output, statuses[i].result);
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("ZoneManager::annotate异常: ") + e.what());
    }
    return output;
}

} // namespace vpp
