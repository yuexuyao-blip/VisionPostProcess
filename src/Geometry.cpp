// Geometry.cpp - 几何工具函数实现
// 所有函数均有try-catch保护，空输入不会崩溃
#include "Geometry.h"
#include "Logger.h"
#include <algorithm>
#include <cmath>

namespace vpp {

// 遮罩转多边形（对标 sv.mask_to_polygons）
// 使用连通域分析提取所有外轮廓
std::vector<std::vector<cv::Point>> maskToPolygons(const cv::Mat& mask) {
    std::vector<std::vector<cv::Point>> polygons;
    try {
        if (mask.empty()) return polygons;

        // 确保是单通道图像
        cv::Mat binary;
        if (mask.channels() > 1) {
            cv::cvtColor(mask, binary, cv::COLOR_BGR2GRAY);
        } else {
            binary = mask.clone();
        }

        // 二值化（非零像素视为前景）
        cv::Mat thresh;
        cv::threshold(binary, thresh, 0, 255, cv::THRESH_BINARY);

        // 查找轮廓
        std::vector<std::vector<cv::Point>> contours;
        std::vector<cv::Vec4i> hierarchy;
        cv::findContours(thresh, contours, hierarchy,
                         cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
        polygons = std::move(contours);
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("maskToPolygons异常: ") + e.what());
    }
    return polygons;
}

// 多边形转遮罩（对标 sv.polygon_to_mask）
cv::Mat polygonToMask(const std::vector<cv::Point>& polygon, int width, int height) {
    cv::Mat mask = cv::Mat::zeros(height, width, CV_8UC1);
    try {
        if (polygon.size() < 3 || width <= 0 || height <= 0) return mask;
        std::vector<std::vector<cv::Point>> polys = {polygon};
        cv::fillPoly(mask, polys, cv::Scalar(255));
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("polygonToMask异常: ") + e.what());
    }
    return mask;
}

// 遮罩转bbox列表（对标 sv.mask_to_xyxy）
// 对每个连通域计算外接矩形
std::vector<cv::Rect> maskToXYXY(const cv::Mat& mask) {
    std::vector<cv::Rect> boxes;
    try {
        auto polygons = maskToPolygons(mask);
        boxes.reserve(polygons.size());
        for (const auto& poly : polygons) {
            if (poly.size() < 3) continue;
            boxes.push_back(cv::boundingRect(poly));
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("maskToXYXY异常: ") + e.what());
    }
    return boxes;
}

// 多边形转bbox（对标 sv.polygon_to_xyxy）
cv::Rect polygonToXYXY(const std::vector<cv::Point>& polygon) {
    try {
        if (polygon.empty()) return cv::Rect();
        return cv::boundingRect(polygon);
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("polygonToXYXY异常: ") + e.what());
        return cv::Rect();
    }
}

// 按面积过滤多边形（对标 sv.filter_polygons_by_area）
std::vector<std::vector<cv::Point>> filterPolygonsByArea(
    const std::vector<std::vector<cv::Point>>& polygons,
    float min_area, float max_area) {
    std::vector<std::vector<cv::Point>> result;
    try {
        result.reserve(polygons.size());
        for (const auto& poly : polygons) {
            double area = cv::contourArea(poly);
            if (area >= min_area && area <= max_area) {
                result.push_back(poly);
            }
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("filterPolygonsByArea异常: ") + e.what());
    }
    return result;
}

// 获取多边形中心（对标 sv.get_polygon_center）
// 使用重心公式：Cx = Σ(xi) / n, Cy = Σ(yi) / n
cv::Point getPolygonCenter(const std::vector<cv::Point>& polygon) {
    try {
        if (polygon.empty()) return cv::Point();
        // 使用重心公式（与Supervision一致）
        double cx = 0, cy = 0;
        double area = 0;
        int n = static_cast<int>(polygon.size());
        for (int i = 0; i < n; ++i) {
            int j = (i + 1) % n;
            double cross = static_cast<double>(polygon[i].x) * polygon[j].y -
                           static_cast<double>(polygon[j].x) * polygon[i].y;
            area += cross;
            cx += (polygon[i].x + polygon[j].x) * cross;
            cy += (polygon[i].y + polygon[j].y) * cross;
        }
        area *= 0.5;
        if (std::abs(area) < 1e-6) {
            // 退化为求平均
            cx = 0; cy = 0;
            for (const auto& p : polygon) { cx += p.x; cy += p.y; }
            return cv::Point(static_cast<int>(cx / n), static_cast<int>(cy / n));
        }
        cx /= (6.0 * area);
        cy /= (6.0 * area);
        return cv::Point(static_cast<int>(cx), static_cast<int>(cy));
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("getPolygonCenter异常: ") + e.what());
        return cv::Point();
    }
}

// 批量IoU计算（对标 sv.box_iou_batch）
// 返回 |A| x |B| 的IoU矩阵
std::vector<std::vector<float>> boxIoUBatch(
    const std::vector<cv::Rect>& boxesA,
    const std::vector<cv::Rect>& boxesB) {
    std::vector<std::vector<float>> iouMatrix;
    try {
        size_t na = boxesA.size();
        size_t nb = boxesB.size();
        iouMatrix.resize(na, std::vector<float>(nb, 0.0f));

        for (size_t i = 0; i < na; ++i) {
            for (size_t j = 0; j < nb; ++j) {
                int x1 = std::max(boxesA[i].x, boxesB[j].x);
                int y1 = std::max(boxesA[i].y, boxesB[j].y);
                int x2 = std::min(boxesA[i].x + boxesA[i].width, boxesB[j].x + boxesB[j].width);
                int y2 = std::min(boxesA[i].y + boxesA[i].height, boxesB[j].y + boxesB[j].height);
                int interW = x2 - x1;
                int interH = y2 - y1;
                if (interW <= 0 || interH <= 0) {
                    iouMatrix[i][j] = 0.0f;
                    continue;
                }
                float interArea = static_cast<float>(interW * interH);
                float unionArea = static_cast<float>(boxesA[i].area() + boxesB[j].area()) - interArea;
                iouMatrix[i][j] = (unionArea > 0) ? (interArea / unionArea) : 0.0f;
            }
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("boxIoUBatch异常: ") + e.what());
    }
    return iouMatrix;
}

// 非极大值抑制（对标 sv.non_max_suppression）
// 按置信度降序排列，依次选取得分最高的框，删除与其IoU超过阈值的框
std::vector<int> nonMaxSuppression(
    const std::vector<cv::Rect>& boxes,
    const std::vector<float>& scores,
    float iou_threshold) {
    std::vector<int> keepIndices;
    try {
        if (boxes.empty()) return keepIndices;

        // 生成索引并按分数降序排列
        std::vector<int> order(boxes.size());
        for (size_t i = 0; i < boxes.size(); ++i) order[i] = static_cast<int>(i);

        if (!scores.empty() && scores.size() == boxes.size()) {
            std::sort(order.begin(), order.end(),
                      [&scores](int a, int b) { return scores[a] > scores[b]; });
        }

        std::vector<bool> suppressed(boxes.size(), false);
        for (size_t i = 0; i < order.size(); ++i) {
            int idx = order[i];
            if (suppressed[idx]) continue;
            keepIndices.push_back(idx);

            // 抑制后续所有IoU超阈值的框
            for (size_t j = i + 1; j < order.size(); ++j) {
                int jdx = order[j];
                if (suppressed[jdx]) continue;

                // 计算IoU
                int x1 = std::max(boxes[idx].x, boxes[jdx].x);
                int y1 = std::max(boxes[idx].y, boxes[jdx].y);
                int x2 = std::min(boxes[idx].x + boxes[idx].width,
                                  boxes[jdx].x + boxes[jdx].width);
                int y2 = std::min(boxes[idx].y + boxes[idx].height,
                                  boxes[jdx].y + boxes[jdx].height);
                int interW = x2 - x1;
                int interH = y2 - y1;
                if (interW <= 0 || interH <= 0) continue;
                float interArea = static_cast<float>(interW * interH);
                float unionArea = static_cast<float>(boxes[idx].area() + boxes[jdx].area()) - interArea;
                float iou = (unionArea > 0) ? (interArea / unionArea) : 0.0f;
                if (iou > iou_threshold) {
                    suppressed[jdx] = true;
                }
            }
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("nonMaxSuppression异常: ") + e.what());
    }
    return keepIndices;
}

} // namespace vpp
