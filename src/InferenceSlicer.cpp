// InferenceSlicer.cpp - 大图分块推理后合并实现
#include "InferenceSlicer.h"
#include "Logger.h"
#include <algorithm>

namespace vpp {

InferenceSlicer::InferenceSlicer(int slice_w, int slice_h, float overlap)
    : slice_w_(slice_w), slice_h_(slice_h), overlap_(overlap) {
    if (slice_w_ < 1) slice_w_ = 1;
    if (slice_h_ < 1) slice_h_ = 1;
    if (overlap_ < 0.0f) overlap_ = 0.0f;
    if (overlap_ >= 1.0f) overlap_ = 0.9f;
}

Detections InferenceSlicer::slice(const cv::Mat& image, InferCallback callback) {
    Detections result;

    if (image.empty()) {
        VPP_LOG_WARN("InferenceSlicer::slice: 输入图像为空");
        return result;
    }

    int img_w = image.cols;
    int img_h = image.rows;

    // 如果图片小于等于切片大小，直接调用callback
    if (img_w <= slice_w_ && img_h <= slice_h_) {
        Detections dets = callback(image);
        return dets;
    }

    // 计算步长
    int step_x = static_cast<int>(slice_w_ * (1.0f - overlap_));
    int step_y = static_cast<int>(slice_h_ * (1.0f - overlap_));
    if (step_x < 1) step_x = 1;
    if (step_y < 1) step_y = 1;

    // 遍历所有切片位置
    for (int y = 0; y < img_h; y += step_y) {
        for (int x = 0; x < img_w; x += step_x) {
            int slice_w = std::min(slice_w_, img_w - x);
            int slice_h = std::min(slice_h_, img_h - y);
            if (slice_w <= 0 || slice_h <= 0) break;

            cv::Rect slice_rect(x, y, slice_w, slice_h);
            cv::Mat slice_img = image(slice_rect);

            Detections dets = callback(slice_img);

            // 将每个Detection的bbox坐标加上切片偏移
            for (auto& det : dets.items) {
                det.bbox.x += x;
                det.bbox.y += y;
                result.add(det);
            }
        }
    }

    // 对全部结果做NMS去重
    if (!result.empty()) {
        result = result.applyNMS(0.5f);
    }

    return result;
}

} // namespace vpp
