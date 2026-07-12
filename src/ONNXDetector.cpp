// ONNXDetector.cpp - ONNX Runtime目标检测器实现
// 支持YOLOv8和YOLOv5两种输出格式
// 预处理: letterbox缩放 → 归一化 → HWC→CHW
// 后处理: 解析输出 → 过滤低置信度 → NMS → 坐标还原

#ifdef BUILD_ONNX_ENABLE

#include "ONNXDetector.h"
#include "Logger.h"
#include <onnxruntime_cxx_api.h>
#ifdef __APPLE__
#include <coreml_provider_factory.h>
#endif
#include <algorithm>
#include <numeric>
#include <cmath>

namespace vpp {

// COCO 80类类别名称
static const std::vector<std::string> kCocoClasses = {
    "person", "bicycle", "car", "motorcycle", "airplane", "bus", "train", "truck",
    "boat", "traffic light", "fire hydrant", "stop sign", "parking meter", "bench",
    "bird", "cat", "dog", "horse", "sheep", "cow", "elephant", "bear", "zebra",
    "giraffe", "backpack", "umbrella", "handbag", "tie", "suitcase", "frisbee",
    "skis", "snowboard", "sports ball", "kite", "baseball bat", "baseball glove",
    "skateboard", "surfboard", "tennis racket", "bottle", "wine glass", "cup",
    "fork", "knife", "spoon", "bowl", "banana", "apple", "sandwich", "orange",
    "broccoli", "carrot", "hot dog", "pizza", "donut", "cake", "chair", "couch",
    "potted plant", "bed", "dining table", "toilet", "tv", "laptop", "mouse",
    "remote", "keyboard", "cell phone", "microwave", "oven", "toaster", "sink",
    "refrigerator", "book", "clock", "vase", "scissors", "teddy bear", "hair drier",
    "toothbrush"
};

// Letterbox缩放参数（记录缩放比例和填充量，用于坐标还原）
struct LetterboxInfo {
    float scale;
    int padW;
    int padH;
    int newW;
    int newH;
};

// 执行letterbox缩放（保持长宽比，填充灰色边框）
static cv::Mat letterbox(const cv::Mat& src, int targetW, int targetH, LetterboxInfo& info) {
    float r = std::min(static_cast<float>(targetW) / src.cols,
                       static_cast<float>(targetH) / src.rows);
    int newW = static_cast<int>(src.cols * r);
    int newH = static_cast<int>(src.rows * r);
    cv::Mat resized;
    cv::resize(src, resized, cv::Size(newW, newH), 0, 0, cv::INTER_LINEAR);

    // 居中放置
    int padW = (targetW - newW) / 2;
    int padH = (targetH - newH) / 2;

    cv::Mat result(targetH, targetW, src.type(), cv::Scalar(114, 114, 114));
    resized.copyTo(result(cv::Rect(padW, padH, newW, newH)));

    info = {r, padW, padH, newW, newH};
    return result;
}

// ONNXDetector::Impl — 隐藏ONNX Runtime类型
struct ONNXDetector::Impl {
    Ort::Env env{ORT_LOGGING_LEVEL_WARNING, "ONNXDetector"};
    Ort::SessionOptions sessionOptions;
    std::unique_ptr<Ort::Session> session;
    std::vector<std::string> classNames = kCocoClasses;

    // 模型信息
    int inputW = 640;
    int inputH = 640;
    bool loaded = false;
    bool isYOLOv8 = true;  // 默认YOLOv8格式

    // 输入/输出节点名
    std::vector<std::string> inputNames;
    std::vector<std::string> outputNames;

    // 解析YOLOv8输出: [1, 84, 8400] → 80个类别
    // 每列: [cx, cy, w, h, class_scores...]
    Detections parseYOLOv8(const float* data, int numClasses, int numAnchors,
                           float confThreshold, float nmsThreshold,
                           const LetterboxInfo& lb, int origW, int origH) {
        std::vector<cv::Rect> boxes;
        std::vector<float> confidences;
        std::vector<int> classIds;

        int stride = numClasses + 4;  // 每个anchor的数据长度

        for (int i = 0; i < numAnchors; ++i) {
            // YOLOv8输出布局: [84, 8400]，按列优先
            // data[row * numAnchors + i]
            float cx = data[0 * numAnchors + i];
            float cy = data[1 * numAnchors + i];
            float w  = data[2 * numAnchors + i];
            float h  = data[3 * numAnchors + i];

            // 找到最大类别分数
            float maxScore = 0.0f;
            int maxClassId = -1;
            for (int c = 0; c < numClasses; ++c) {
                float score = data[(4 + c) * numAnchors + i];
                if (score > maxScore) {
                    maxScore = score;
                    maxClassId = c;
                }
            }

            if (maxScore < confThreshold) continue;

            // letterbox坐标 → 原图坐标
            cx = (cx - lb.padW) / lb.scale;
            cy = (cy - lb.padH) / lb.scale;
            w = w / lb.scale;
            h = h / lb.scale;

            int x = static_cast<int>(cx - w / 2);
            int y = static_cast<int>(cy - h / 2);
            int bw = static_cast<int>(w);
            int bh = static_cast<int>(h);

            // 裁剪到图像边界
            x = std::max(0, std::min(x, origW - 1));
            y = std::max(0, std::min(y, origH - 1));
            bw = std::min(bw, origW - x);
            bh = std::min(bh, origH - y);

            boxes.emplace_back(x, y, bw, bh);
            confidences.push_back(maxScore);
            classIds.push_back(maxClassId);
        }

        // NMS
        std::vector<int> indices;
        cv::dnn::NMSBoxes(boxes, confidences, confThreshold, nmsThreshold, indices);

        Detections dets;
        for (int idx : indices) {
            Detection det;
            det.bbox = boxes[idx];
            det.confidence = confidences[idx];
            det.class_id = classIds[idx];
            det.class_name = (classIds[idx] < static_cast<int>(classNames.size()))
                             ? classNames[classIds[idx]] : "unknown";
            dets.add(std::move(det));
        }
        return dets;
    }

    // 解析YOLOv5输出: [1, 25200, 85] → 80个类别
    // 每行: [cx, cy, w, h, obj_conf, class_scores...]
    Detections parseYOLOv5(const float* data, int numRows, int numClasses,
                           float confThreshold, float nmsThreshold,
                           const LetterboxInfo& lb, int origW, int origH) {
        std::vector<cv::Rect> boxes;
        std::vector<float> confidences;
        std::vector<int> classIds;

        int stride = numClasses + 5;  // 4(bbox) + 1(obj) + numClasses

        for (int i = 0; i < numRows; ++i) {
            const float* row = data + i * stride;

            float objConf = row[4];
            if (objConf < confThreshold) continue;

            // 找到最大类别分数
            float maxScore = 0.0f;
            int maxClassId = -1;
            for (int c = 0; c < numClasses; ++c) {
                float score = row[5 + c] * objConf;  // final = obj * cls
                if (score > maxScore) {
                    maxScore = score;
                    maxClassId = c;
                }
            }

            if (maxScore < confThreshold) continue;

            float cx = row[0];
            float cy = row[1];
            float w  = row[2];
            float h  = row[3];

            // letterbox坐标 → 原图坐标
            cx = (cx - lb.padW) / lb.scale;
            cy = (cy - lb.padH) / lb.scale;
            w = w / lb.scale;
            h = h / lb.scale;

            int x = static_cast<int>(cx - w / 2);
            int y = static_cast<int>(cy - h / 2);
            int bw = static_cast<int>(w);
            int bh = static_cast<int>(h);

            x = std::max(0, std::min(x, origW - 1));
            y = std::max(0, std::min(y, origH - 1));
            bw = std::min(bw, origW - x);
            bh = std::min(bh, origH - y);

            boxes.emplace_back(x, y, bw, bh);
            confidences.push_back(maxScore);
            classIds.push_back(maxClassId);
        }

        // NMS
        std::vector<int> indices;
        cv::dnn::NMSBoxes(boxes, confidences, confThreshold, nmsThreshold, indices);

        Detections dets;
        for (int idx : indices) {
            Detection det;
            det.bbox = boxes[idx];
            det.confidence = confidences[idx];
            det.class_id = classIds[idx];
            det.class_name = (classIds[idx] < static_cast<int>(classNames.size()))
                             ? classNames[classIds[idx]] : "unknown";
            dets.add(std::move(det));
        }
        return dets;
    }
};

// === 公开接口实现 ===

ONNXDetector::ONNXDetector() : impl_(std::make_unique<Impl>()) {}

ONNXDetector::~ONNXDetector() = default;

bool ONNXDetector::load(const std::string& modelPath, bool useGPU) {
    try {
        impl_->sessionOptions.SetIntraOpNumThreads(1);
        impl_->sessionOptions.SetGraphOptimizationLevel(
            GraphOptimizationLevel::ORT_ENABLE_EXTENDED);

        // GPU加速（CoreML on macOS, CUDA on other platforms）
        if (useGPU) {
#ifdef __APPLE__
            uint32_t coreml_flags = 0;
            OrtSessionOptionsAppendExecutionProvider_CoreML(impl_->sessionOptions, coreml_flags);
#elif defined(_WIN32) || defined(__linux__)
            OrtCUDAExecutionProviderOptions options;
            impl_->sessionOptions.AppendExecutionProvider_CUDA(options);
#endif
        }

        impl_->session = std::make_unique<Ort::Session>(
            impl_->env, modelPath.c_str(), impl_->sessionOptions);

        // 获取输入节点信息
        Ort::AllocatorWithDefaultOptions allocator;

        // 输入节点
        size_t numInputs = impl_->session->GetInputCount();
        impl_->inputNames.clear();
        for (size_t i = 0; i < numInputs; ++i) {
            auto name = impl_->session->GetInputNameAllocated(i, allocator);
            impl_->inputNames.push_back(name.get());
        }

        // 获取输入shape以确定模型输入尺寸
        auto inputTypeInfo = impl_->session->GetInputTypeInfo(0);
        auto inputTensorInfo = inputTypeInfo.GetTensorTypeAndShapeInfo();
        auto inputShape = inputTensorInfo.GetShape();
        // NCHW: [1, 3, H, W]
        if (inputShape.size() >= 4) {
            impl_->inputH = static_cast<int>(inputShape[2]);
            impl_->inputW = static_cast<int>(inputShape[3]);
        }

        // 输出节点
        size_t numOutputs = impl_->session->GetOutputCount();
        impl_->outputNames.clear();
        for (size_t i = 0; i < numOutputs; ++i) {
            auto name = impl_->session->GetOutputNameAllocated(i, allocator);
            impl_->outputNames.push_back(name.get());
        }

        // 判断YOLOv8 vs YOLOv5
        // YOLOv8输出shape: [1, 84, 8400]
        // YOLOv5输出shape: [1, 25200, 85] 或 [1, 84, 8400]
        auto outputTypeInfo = impl_->session->GetOutputTypeInfo(0);
        auto outputTensorInfo = outputTypeInfo.GetTensorTypeAndShapeInfo();
        auto outputShape = outputTensorInfo.GetShape();

        // 启发式判断: YOLOv8的第一维通常是84(4+80)，第二维是8400
        // YOLOv5的第一维通常是25200或类似的大数
        if (outputShape.size() == 3) {
            if (outputShape[1] <= 100 && outputShape[2] >= 1000) {
                // [1, 84, 8400] → YOLOv8
                impl_->isYOLOv8 = true;
            } else {
                // [1, 25200, 85] → YOLOv5
                impl_->isYOLOv8 = false;
            }
        }

        // 尝试从模型metadata读取类别名称
        Ort::ModelMetadata metadata = impl_->session->GetModelMetadata();
        {
            auto namesStr = metadata.LookupCustomMetadataMapAllocated("names", allocator);
            if (namesStr) {
                // 解析JSON格式的类别名称 {"0": "person", ...}
                std::string raw(namesStr.get());
                // 简单解析: 按逗号分割，提取引号内文字
                std::vector<std::string> parsed;
                size_t pos = 0;
                while ((pos = raw.find('"', pos)) != std::string::npos) {
                    size_t start = pos + 1;
                    size_t end = raw.find('"', start);
                    if (end == std::string::npos) break;
                    parsed.push_back(raw.substr(start, end - start));
                    pos = end + 1;
                }
                // 过滤数字key，只保留类别名（偶数对的奇数项）
                if (parsed.size() >= 2) {
                    std::vector<std::string> classNames;
                    for (size_t i = 1; i < parsed.size(); i += 2) {
                        classNames.push_back(parsed[i]);
                    }
                    if (!classNames.empty()) {
                        impl_->classNames = std::move(classNames);
                    }
                }
            }
        }

        impl_->loaded = true;
        VPP_LOG_INFO("ONNX model loaded: " + modelPath +
                     " (input: " + std::to_string(impl_->inputW) + "x" +
                     std::to_string(impl_->inputH) +
                     ", format: " + (impl_->isYOLOv8 ? "YOLOv8" : "YOLOv5") +
                     ", classes: " + std::to_string(impl_->classNames.size()) + ")");
        return true;
    } catch (const Ort::Exception& e) {
        VPP_LOG_ERROR(std::string("ONNX load error: ") + e.what());
        impl_->loaded = false;
        return false;
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("ONNX load error: ") + e.what());
        impl_->loaded = false;
        return false;
    }
}

Detections ONNXDetector::detect(const cv::Mat& frame, float confThreshold, float nmsThreshold) {
    Detections empty;
    if (!impl_->loaded || frame.empty()) return empty;

    try {
        // === 预处理: letterbox → BGR2RGB → 归一化 → CHW ===
        LetterboxInfo lbInfo;
        cv::Mat input = letterbox(frame, impl_->inputW, impl_->inputH, lbInfo);

        // BGR → RGB
        cv::Mat rgb;
        cv::cvtColor(input, rgb, cv::COLOR_BGR2RGB);

        // 归一化到 [0, 1]
        rgb.convertTo(rgb, CV_32FC3, 1.0 / 255.0);

        // HWC → CHW
        int channels = 3;
        int h = impl_->inputH;
        int w = impl_->inputW;
        std::vector<float> inputData(channels * h * w);

        // 拆分通道并按CHW排列
        std::vector<cv::Mat> chw(channels);
        cv::split(rgb, chw);
        for (int c = 0; c < channels; ++c) {
            const float* src = reinterpret_cast<const float*>(chw[c].data);
            std::copy(src, src + h * w, inputData.data() + c * h * w);
        }

        // === 推理 ===
        Ort::MemoryInfo memInfo = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
        std::array<int64_t, 4> inputShape = {1, channels, h, w};

        Ort::Value inputTensor = Ort::Value::CreateTensor<float>(
            memInfo, inputData.data(), inputData.size(),
            inputShape.data(), inputShape.size());

        // 准备C风格名称数组
        std::vector<const char*> inputNameCStr;
        std::vector<const char*> outputNameCStr;
        for (const auto& n : impl_->inputNames) inputNameCStr.push_back(n.c_str());
        for (const auto& n : impl_->outputNames) outputNameCStr.push_back(n.c_str());

        auto outputTensors = impl_->session->Run(
            Ort::RunOptions{nullptr},
            inputNameCStr.data(), &inputTensor, 1,
            outputNameCStr.data(), outputNameCStr.size());

        // === 后处理 ===
        Ort::Value& output = outputTensors[0];
        auto outputTensorInfo = output.GetTensorTypeAndShapeInfo();
        auto outShape = outputTensorInfo.GetShape();
        float* outputData = output.GetTensorMutableData<float>();

        int numClasses = static_cast<int>(impl_->classNames.size());

        if (impl_->isYOLOv8) {
            // YOLOv8: [1, 84, 8400]
            // outShape = [1, 4+numClasses, numAnchors]
            int numAnchors = static_cast<int>(outShape[2]);
            int detectedClasses = static_cast<int>(outShape[1]) - 4;
            // 使用实际检测到的类别数和内置类别数的较小值
            int effectiveClasses = std::min(detectedClasses, numClasses);
            return impl_->parseYOLOv8(outputData, effectiveClasses, numAnchors,
                                      confThreshold, nmsThreshold,
                                      lbInfo, frame.cols, frame.rows);
        } else {
            // YOLOv5: [1, 25200, 85]
            int numRows = static_cast<int>(outShape[1]);
            int detectedClasses = static_cast<int>(outShape[2]) - 5;
            int effectiveClasses = std::min(detectedClasses, numClasses);
            return impl_->parseYOLOv5(outputData, numRows, effectiveClasses,
                                      confThreshold, nmsThreshold,
                                      lbInfo, frame.cols, frame.rows);
        }
    } catch (const Ort::Exception& e) {
        VPP_LOG_ERROR(std::string("ONNX inference error: ") + e.what());
        return empty;
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("ONNX inference error: ") + e.what());
        return empty;
    }
}

int ONNXDetector::getInputWidth() const { return impl_->inputW; }
int ONNXDetector::getInputHeight() const { return impl_->inputH; }
bool ONNXDetector::isLoaded() const { return impl_->loaded; }
const std::vector<std::string>& ONNXDetector::getClassNames() const { return impl_->classNames; }

} // namespace vpp

#endif // BUILD_ONNX_ENABLE
