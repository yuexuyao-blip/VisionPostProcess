// Detection.h - 检测数据结构
// 对标 roboflow Supervision Detections
// 用法示例:
//   Detections dets = Detections::fromYOLO(boxes, confs, classes);
//   dets.clipToImage(image.size());           // 裁剪bbox到图像边界
//   Detections filtered = dets.filterByConfidence(0.5).filterByClass(0);  // 链式过滤
//   dets.sortByConfidence(true);
//   Detections merged = dets.merge(other);    // 合并
//   Detections nms = dets.applyNMS(0.5f);     // NMS去重
#pragma once
#include <opencv2/opencv.hpp>
#include <string>
#include <vector>
#include <optional>
#include <utility>
#include <array>

namespace vpp {

// ===================== Position枚举（对标 sv.Position）=====================
// 用于LabelAnnotator等标注器的标签定位
enum class Position {
    TOP_LEFT,
    TOP_RIGHT,
    BOTTOM_LEFT,
    BOTTOM_RIGHT,
    CENTER,
    CENTER_LEFT,
    CENTER_RIGHT
};

// 单个检测结果
struct Detection {
    cv::Rect bbox;           // 边界框 (xyxy格式)
    float confidence = 0.0f; // 置信度
    int class_id = -1;       // 类别ID
    int tracker_id = -1;     // 跟踪ID（-1=未跟踪）
    std::string class_name;  // 类别名称
    cv::Mat mask;            // 分割遮罩（可选）

    // 移动构造/赋值
    Detection() = default;
    Detection(Detection&&) = default;
    Detection& operator=(Detection&&) = default;
    Detection(const Detection&) = default;
    Detection& operator=(const Detection&) = default;

    // 将bbox裁剪到指定图像范围内
    void clipToImage(const cv::Size& imageSize) {
        int x2 = std::min(bbox.x + bbox.width, imageSize.width);
        int y2 = std::min(bbox.y + bbox.height, imageSize.height);
        bbox.x = std::max(0, bbox.x);
        bbox.y = std::max(0, bbox.y);
        bbox.width = std::max(0, x2 - bbox.x);
        bbox.height = std::max(0, y2 - bbox.y);
    }

    // 获取bbox中心点
    cv::Point center() const {
        return cv::Point(bbox.x + bbox.width / 2, bbox.y + bbox.height / 2);
    }

    // 获取bbox面积
    int area() const { return bbox.area(); }
};

// 检测结果集合（支持链式调用）
class Detections {
public:
    std::vector<Detection> items;

    // 从不同格式创建
    // boxes: [xc, yc, w, h] * N (像素坐标)
    static Detections fromYOLO(const std::vector<float>& boxes,
                               const std::vector<float>& confs,
                               const std::vector<int>& classes);
    // boxes: 已是xyxy格式的矩形
    static Detections fromCOCO(const std::vector<cv::Rect>& boxes,
                               const std::vector<int>& categories);

    // 从numpy风格的数组创建（对标 sv.Detections的灵活构造）
    // xyxy: 每个元素为 [x1, y1, x2, y2]
    static Detections fromRaw(
        const std::vector<std::array<float, 4>>& xyxy,
        const std::vector<float>& confidences = {},
        const std::vector<int>& class_ids = {});

    // 链式过滤（返回新对象，不修改原对象）
    // 用法: dets.filterByConfidence(0.5).filterByClass(0)
    Detections filterByConfidence(float threshold) const;
    Detections filterByClass(int classId) const;

    // 按面积过滤（对标 sv.filter_by_area）
    // min_area/max_area 单位为像素面积，img_w/img_h 用于计算归一化面积
    Detections filterByArea(float min_area, float max_area, int img_w, int img_h) const;

    // NMS去重（对标 sv.non_max_suppression，调用Geometry的nonMaxSuppression）
    Detections applyNMS(float iou_threshold = 0.5f) const;

    // 合并（对标 Detections的+运算符）
    Detections merge(const Detections& other) const;

    // 按置信度排序（原地修改）
    void sortByConfidence(bool descending = true);

    // 将所有bbox裁剪到图像边界
    void clipToImage(const cv::Size& imageSize);

    // 获取器
    std::vector<cv::Rect> getBoxes() const;
    std::vector<float> getConfidences() const;
    std::vector<int> getClassIds() const;

    // 遮罩操作（对标 sv.Detections.data["mask"]）
    const std::vector<cv::Mat>& getMasks() const;
    void setMasks(const std::vector<cv::Mat>& masks);

    // 容器操作
    size_t size() const { return items.size(); }
    bool empty() const { return items.empty(); }
    void clear() { items.clear(); masks_.clear(); }
    void add(const Detection& det) { items.push_back(det); }
    void add(Detection&& det) { items.push_back(std::move(det)); }

    // 索引访问
    Detection& operator[](size_t i) { return items[i]; }
    const Detection& operator[](size_t i) const { return items[i]; }

private:
    std::vector<cv::Mat> masks_;  // 可选的遮罩数据
};

} // namespace vpp
