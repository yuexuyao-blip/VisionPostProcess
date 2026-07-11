// Geometry.h - 几何工具函数
// 对标 roboflow Supervision 的几何转换工具
// 提供 mask↔polygon↔bbox 转换、面积过滤、IoU计算、NMS等
#pragma once
#include <opencv2/opencv.hpp>
#include <vector>

namespace vpp {

// 遮罩转多边形（对标 sv.mask_to_polygons）
// 返回所有连通域的外轮廓
std::vector<std::vector<cv::Point>> maskToPolygons(const cv::Mat& mask);

// 多边形转遮罩（对标 sv.polygon_to_mask）
// 在指定尺寸的画布上用多边形填充生成二值遮罩
cv::Mat polygonToMask(const std::vector<cv::Point>& polygon, int width, int height);

// 遮罩转bbox列表（对标 sv.mask_to_xyxy）
// 对每个连通域计算外接矩形
std::vector<cv::Rect> maskToXYXY(const cv::Mat& mask);

// 多边形转bbox（对标 sv.polygon_to_xyxy）
// 计算多边形的外接矩形
cv::Rect polygonToXYXY(const std::vector<cv::Point>& polygon);

// 按面积过滤多边形（对标 sv.filter_polygons_by_area）
// 保留面积在 [min_area, max_area] 范围内的多边形
std::vector<std::vector<cv::Point>> filterPolygonsByArea(
    const std::vector<std::vector<cv::Point>>& polygons,
    float min_area, float max_area);

// 获取多边形中心（对标 sv.get_polygon_center）
// 返回多边形重心
cv::Point getPolygonCenter(const std::vector<cv::Point>& polygon);

// 批量IoU计算（对标 sv.box_iou_batch）
// 返回 |A| x |B| 的IoU矩阵
std::vector<std::vector<float>> boxIoUBatch(
    const std::vector<cv::Rect>& boxesA,
    const std::vector<cv::Rect>& boxesB);

// 非极大值抑制（对标 sv.non_max_suppression）
// 返回保留的检测框索引
std::vector<int> nonMaxSuppression(
    const std::vector<cv::Rect>& boxes,
    const std::vector<float>& scores,
    float iou_threshold = 0.5f);

} // namespace vpp
