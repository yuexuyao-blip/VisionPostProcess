// Detection.cpp - 检测数据结构实现
// 所有方法均有异常处理和边界检查
#include "Detection.h"
#include "Geometry.h"
#include "Logger.h"
#include <algorithm>
#include <stdexcept>

namespace vpp {

// 从YOLO格式创建 [xc, yc, w, h] (像素坐标)
Detections Detections::fromYOLO(const std::vector<float>& boxes,
                                 const std::vector<float>& confs,
                                 const std::vector<int>& classes) {
    Detections dets;
    try {
        if (boxes.empty()) {
            VPP_LOG_DEBUG("fromYOLO: 输入为空");
            return dets;
        }
        if (boxes.size() % 4 != 0) {
            VPP_LOG_ERROR("fromYOLO: boxes大小不是4的倍数: " + std::to_string(boxes.size()));
            return dets;
        }

        const size_t n = boxes.size() / 4;
        dets.items.reserve(n);

        for (size_t i = 0; i < n; ++i) {
            Detection det;
            float xc = boxes[i * 4];
            float yc = boxes[i * 4 + 1];
            float w  = boxes[i * 4 + 2];
            float h  = boxes[i * 4 + 3];

            // 中心+尺寸 -> 左上+尺寸
            int x = static_cast<int>(xc - w / 2.0f);
            int y = static_cast<int>(yc - h / 2.0f);
            det.bbox = cv::Rect(x, y, static_cast<int>(w), static_cast<int>(h));
            det.confidence = (i < confs.size()) ? confs[i] : 1.0f;
            det.class_id   = (i < classes.size()) ? classes[i] : -1;
            det.tracker_id = -1;
            dets.items.push_back(std::move(det));
        }
        VPP_LOG_DEBUG("fromYOLO: 解析了 " + std::to_string(n) + " 个检测");
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("fromYOLO异常: ") + e.what());
    }
    return dets;
}

// 从COCO格式创建 (已xyxy格式)
Detections Detections::fromCOCO(const std::vector<cv::Rect>& boxes,
                                 const std::vector<int>& categories) {
    Detections dets;
    try {
        const size_t n = boxes.size();
        dets.items.reserve(n);
        for (size_t i = 0; i < n; ++i) {
            Detection det;
            det.bbox = boxes[i];
            det.confidence = 1.0f;
            det.class_id = (i < categories.size()) ? categories[i] : -1;
            det.tracker_id = -1;
            dets.items.push_back(std::move(det));
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("fromCOCO异常: ") + e.what());
    }
    return dets;
}

// 从numpy风格的数组创建（对标 sv.Detections的灵活构造）
Detections Detections::fromRaw(
    const std::vector<std::array<float, 4>>& xyxy,
    const std::vector<float>& confidences,
    const std::vector<int>& class_ids) {
    Detections dets;
    try {
        const size_t n = xyxy.size();
        dets.items.reserve(n);
        for (size_t i = 0; i < n; ++i) {
            Detection det;
            const auto& box = xyxy[i];
            int x1 = static_cast<int>(box[0]);
            int y1 = static_cast<int>(box[1]);
            int x2 = static_cast<int>(box[2]);
            int y2 = static_cast<int>(box[3]);
            det.bbox = cv::Rect(x1, y1, x2 - x1, y2 - y1);
            det.confidence = (i < confidences.size()) ? confidences[i] : 1.0f;
            det.class_id = (i < class_ids.size()) ? class_ids[i] : -1;
            det.tracker_id = -1;
            dets.items.push_back(std::move(det));
        }
        VPP_LOG_DEBUG("fromRaw: 解析了 " + std::to_string(n) + " 个检测");
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("fromRaw异常: ") + e.what());
    }
    return dets;
}

// 链式过滤: 按置信度 (>= threshold)
Detections Detections::filterByConfidence(float threshold) const {
    Detections result;
    try {
        result.items.reserve(items.size());
        for (const auto& det : items) {
            if (det.confidence >= threshold) {
                result.items.push_back(det);
            }
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("filterByConfidence异常: ") + e.what());
    }
    return result;
}

// 链式过滤: 按类别ID
Detections Detections::filterByClass(int classId) const {
    Detections result;
    try {
        result.items.reserve(items.size());
        for (const auto& det : items) {
            if (det.class_id == classId) {
                result.items.push_back(det);
            }
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("filterByClass异常: ") + e.what());
    }
    return result;
}

// 按面积过滤（对标 sv.filter_by_area）
// min_area/max_area 为归一化值(0~1)，乘以图像面积得到实际像素面积阈值
Detections Detections::filterByArea(float min_area, float max_area, int img_w, int img_h) const {
    Detections result;
    try {
        if (img_w <= 0 || img_h <= 0) return result;
        float img_area = static_cast<float>(img_w * img_h);
        float min_px = min_area * img_area;
        float max_px = max_area * img_area;
        result.items.reserve(items.size());
        for (const auto& det : items) {
            float area = static_cast<float>(det.bbox.area());
            if (area >= min_px && area <= max_px) {
                result.items.push_back(det);
            }
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("filterByArea异常: ") + e.what());
    }
    return result;
}

// NMS去重（调用Geometry的nonMaxSuppression）
Detections Detections::applyNMS(float iou_threshold) const {
    Detections result;
    try {
        if (items.empty()) return result;

        auto boxes = getBoxes();
        auto scores = getConfidences();

        auto keepIndices = nonMaxSuppression(boxes, scores, iou_threshold);
        result.items.reserve(keepIndices.size());
        for (int idx : keepIndices) {
            result.items.push_back(items[idx]);
        }
        VPP_LOG_DEBUG("applyNMS: " + std::to_string(items.size()) + " -> " +
                      std::to_string(result.items.size()));
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("applyNMS异常: ") + e.what());
    }
    return result;
}

// 合并（对标 Detections的+运算符）
Detections Detections::merge(const Detections& other) const {
    Detections result;
    try {
        result.items.reserve(items.size() + other.items.size());
        result.items = items;
        for (const auto& det : other.items) {
            result.items.push_back(det);
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("merge异常: ") + e.what());
    }
    return result;
}

// 按置信度排序（原地修改）
void Detections::sortByConfidence(bool descending) {
    if (descending) {
        std::sort(items.begin(), items.end(),
                  [](const Detection& a, const Detection& b) {
                      return a.confidence > b.confidence;
                  });
    } else {
        std::sort(items.begin(), items.end(),
                  [](const Detection& a, const Detection& b) {
                      return a.confidence < b.confidence;
                  });
    }
}

// 将所有bbox裁剪到图像边界
void Detections::clipToImage(const cv::Size& imageSize) {
    for (auto& det : items) {
        det.clipToImage(imageSize);
    }
}

// 获取所有bbox
std::vector<cv::Rect> Detections::getBoxes() const {
    std::vector<cv::Rect> boxes;
    boxes.reserve(items.size());
    for (const auto& det : items) {
        boxes.push_back(det.bbox);
    }
    return boxes;
}

// 获取所有置信度
std::vector<float> Detections::getConfidences() const {
    std::vector<float> confs;
    confs.reserve(items.size());
    for (const auto& det : items) {
        confs.push_back(det.confidence);
    }
    return confs;
}

// 获取所有类别ID
std::vector<int> Detections::getClassIds() const {
    std::vector<int> ids;
    ids.reserve(items.size());
    for (const auto& det : items) {
        ids.push_back(det.class_id);
    }
    return ids;
}

// 遮罩操作
const std::vector<cv::Mat>& Detections::getMasks() const {
    return masks_;
}

void Detections::setMasks(const std::vector<cv::Mat>& masks) {
    masks_ = masks;
}

} // namespace vpp
