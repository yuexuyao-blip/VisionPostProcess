// ONNXDetector.h - ONNX Runtime目标检测器
// 支持YOLOv8/YOLOv5导出的ONNX模型
// 使用Pimpl模式隐藏ONNX Runtime内部类型
//
// 用法示例:
//   ONNXDetector detector;
//   if (detector.load("yolov8n.onnx")) {
//       Detections dets = detector.detect(frame, 0.5f, 0.45f);
//       // 使用检测结果...
//   }
#pragma once
#include "Detection.h"
#include <opencv2/opencv.hpp>
#include <memory>
#include <string>
#include <vector>

namespace vpp {

/// ONNX Runtime目标检测器（支持YOLOv8/YOLOv5导出的ONNX）
class ONNXDetector {
public:
    ONNXDetector();
    ~ONNXDetector();

    /// 加载ONNX模型
    /// @param modelPath ONNX文件路径
    /// @param useGPU 是否使用GPU（CUDA/CoreML）
    bool load(const std::string& modelPath, bool useGPU = false);

    /// 推理
    /// @param frame 输入图片
    /// @param confThreshold 置信度阈值（默认0.5）
    /// @param nmsThreshold NMS阈值（默认0.45）
    Detections detect(const cv::Mat& frame, float confThreshold = 0.5f, float nmsThreshold = 0.45f);

    /// 获取模型输入尺寸
    int getInputWidth() const;
    int getInputHeight() const;

    /// 是否已加载模型
    bool isLoaded() const;

    /// 获取类别名称
    const std::vector<std::string>& getClassNames() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace vpp
