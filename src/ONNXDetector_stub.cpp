// ONNXDetector_stub.cpp - 当BUILD_ONNX=OFF时的桩实现
// 提供空实现，使项目在没有ONNX Runtime的情况下也能编译

#ifndef BUILD_ONNX_ENABLE

#include "ONNXDetector.h"
#include "Logger.h"

namespace vpp {

// 桩Impl结构（仅需存在使unique_ptr能析构）
struct ONNXDetector::Impl {
    std::vector<std::string> classNames;
};

ONNXDetector::ONNXDetector() : impl_(std::make_unique<Impl>()) {}
ONNXDetector::~ONNXDetector() = default;

bool ONNXDetector::load(const std::string& modelPath, bool useGPU) {
    (void)modelPath; (void)useGPU;
    VPP_LOG_WARN("ONNXDetector: BUILD_ONNX=OFF, ONNX Runtime support not compiled in");
    return false;
}

Detections ONNXDetector::detect(const cv::Mat& frame, float confThreshold, float nmsThreshold) {
    (void)frame; (void)confThreshold; (void)nmsThreshold;
    return Detections{};
}

int ONNXDetector::getInputWidth() const { return 640; }
int ONNXDetector::getInputHeight() const { return 640; }
bool ONNXDetector::isLoaded() const { return false; }
const std::vector<std::string>& ONNXDetector::getClassNames() const {
    return impl_->classNames;
}

} // namespace vpp

#endif // !BUILD_ONNX_ENABLE
