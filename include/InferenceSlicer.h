// InferenceSlicer.h - 大图分块推理后合并
#pragma once
#include "Detection.h"
#include <opencv2/opencv.hpp>
#include <functional>

namespace vpp {

class InferenceSlicer {
public:
    InferenceSlicer(int slice_w = 640, int slice_h = 640, float overlap = 0.1f);
    using InferCallback = std::function<Detections(const cv::Mat& slice)>;
    Detections slice(const cv::Mat& image, InferCallback callback);
private:
    int slice_w_;
    int slice_h_;
    float overlap_;
};

} // namespace vpp
