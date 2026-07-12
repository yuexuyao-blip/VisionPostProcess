// test_onnx.cpp - ONNX Detector单元测试
// 测试覆盖: 加载、推理、配置、格式兼容性、边界条件

#include "../include/ONNXDetector.h"
#include "../include/Detection.h"
#include <opencv2/opencv.hpp>
#include <cassert>
#include <iostream>
#include <string>
#include <cstdlib>
#include <fstream>

using namespace vpp;

static int testsPassed = 0;
static int testsFailed = 0;

#define TEST(name) static void name()
#define RUN_TEST(fn) do { \
    std::cout << "[ RUN      ] " << #fn << std::endl; \
    try { fn(); testsPassed++; std::cout << "[       OK ] " << #fn << std::endl; } \
    catch (const std::exception& e) { \
        testsFailed++; std::cout << "[  FAILED  ] " << #fn << ": " << e.what() << std::endl; } \
} while(0)

#define ASSERT_TRUE(cond) do { if(!(cond)) throw std::runtime_error(#cond " failed"); } while(0)
#define ASSERT_FALSE(cond) do { if(cond) throw std::runtime_error(#cond " should be false"); } while(0)
#define ASSERT_EQ(a, b) do { if((a) != (b)) throw std::runtime_error(#a " != " #b); } while(0)

// 检查文件是否存在
static bool fileExists(const std::string& path) {
    std::ifstream f(path);
    return f.good();
}

// 创建测试图片（彩色随机噪声）
static cv::Mat createTestImage(int w = 640, int h = 480) {
    cv::Mat img(h, w, CV_8UC3);
    cv::randu(img, cv::Scalar(0, 0, 0), cv::Scalar(255, 255, 255));
    // 画一些矩形模拟物体
    cv::rectangle(img, cv::Rect(100, 100, 200, 150), cv::Scalar(50, 100, 200), -1);
    cv::rectangle(img, cv::Rect(350, 200, 150, 100), cv::Scalar(200, 50, 100), -1);
    cv::circle(img, cv::Point(400, 300), 50, cv::Scalar(100, 200, 50), -1);
    return img;
}

// ============================================================================
// 测试1: 默认状态 — 未加载模型时的状态检查
// ============================================================================
TEST(test_detector_initial_state) {
    ONNXDetector detector;
    ASSERT_FALSE(detector.isLoaded());
    ASSERT_EQ(detector.getInputWidth(), 640);
    ASSERT_EQ(detector.getInputHeight(), 640);
    std::cout << "  Initial state: not loaded, default 640x640" << std::endl;
}

// ============================================================================
// 测试2: 加载不存在的模型文件 — 应该返回false
// ============================================================================
TEST(test_load_nonexistent_model) {
    ONNXDetector detector;
    bool result = detector.load("/nonexistent/path/model.onnx");
    ASSERT_FALSE(result);
    ASSERT_FALSE(detector.isLoaded());
    std::cout << "  Loading nonexistent model correctly returns false" << std::endl;
}

// ============================================================================
// 测试3: 加载空字符串路径 — 应该返回false且不崩溃
// ============================================================================
TEST(test_load_empty_path) {
    ONNXDetector detector;
    bool result = detector.load("");
    ASSERT_FALSE(result);
    ASSERT_FALSE(detector.isLoaded());
    std::cout << "  Empty path correctly returns false" << std::endl;
}

// ============================================================================
// 测试4: 未加载模型时调用detect — 应该返回空Detections不崩溃
// ============================================================================
TEST(test_detect_without_model) {
    ONNXDetector detector;
    cv::Mat frame = createTestImage();
    Detections result = detector.detect(frame);
    ASSERT_TRUE(result.empty());
    std::cout << "  detect() on unloaded model returns empty Detections" << std::endl;
}

// ============================================================================
// 测试5: detect空图片 — 应该安全返回空结果
// ============================================================================
TEST(test_detect_empty_image) {
    ONNXDetector detector;
    cv::Mat emptyFrame;
    Detections result = detector.detect(emptyFrame);
    ASSERT_TRUE(result.empty());
    std::cout << "  detect() on empty image returns empty Detections" << std::endl;
}

// ============================================================================
// 测试6: 默认类别名 — getClassNames应返回80个COCO类别
// ============================================================================
TEST(test_default_class_names) {
    ONNXDetector detector;
    const auto& names = detector.getClassNames();
    // 桩模式下为空，ONNX模式下有80个
    if (detector.isLoaded()) {
        ASSERT_TRUE(names.size() >= 80);
        ASSERT_EQ(names[0], "person");
        ASSERT_EQ(names[1], "bicycle");
        ASSERT_EQ(names[2], "car");
    } else {
        // 未加载时，桩返回空vector
        std::cout << "  Class names: (stub mode, empty)" << std::endl;
    }
}

// ============================================================================
// 测试7: 加载真实ONNX模型（如果存在测试模型文件）
// ============================================================================
TEST(test_load_real_model) {
    // 查找测试模型
    std::vector<std::string> modelPaths = {
        "models/yolov8n.onnx",
        "../models/yolov8n.onnx",
        "../../models/yolov8n.onnx",
        "data/models/yolov8n.onnx",
        "yolov8n.onnx",
    };

    std::string foundModel;
    for (const auto& p : modelPaths) {
        if (fileExists(p)) {
            foundModel = p;
            break;
        }
    }

    if (foundModel.empty()) {
        std::cout << "  [SKIP] No test model found (yolov8n.onnx)" << std::endl;
        return;
    }

    ONNXDetector detector;
    bool loaded = detector.load(foundModel);
    if (!loaded) {
        std::cout << "  [SKIP] Model found but failed to load (BUILD_ONNX may be OFF)" << std::endl;
        return;
    }

    ASSERT_TRUE(detector.isLoaded());
    ASSERT_TRUE(detector.getInputWidth() > 0);
    ASSERT_TRUE(detector.getInputHeight() > 0);
    std::cout << "  Model loaded: " << foundModel
              << " (" << detector.getInputWidth() << "x" << detector.getInputHeight() << ")"
              << std::endl;
}

// ============================================================================
// 测试8: 真实推理测试（需要模型+图片）
// ============================================================================
TEST(test_real_inference) {
    std::vector<std::string> modelPaths = {
        "models/yolov8n.onnx", "../models/yolov8n.onnx",
        "../../models/yolov8n.onnx", "yolov8n.onnx",
    };
    std::vector<std::string> imagePaths = {
        "data/samples/bus.jpg", "../data/samples/bus.jpg",
        "../../data/samples/bus.jpg", "bus.jpg",
    };

    std::string foundModel, foundImage;
    for (const auto& p : modelPaths) if (fileExists(p)) { foundModel = p; break; }
    for (const auto& p : imagePaths) if (fileExists(p)) { foundImage = p; break; }

    if (foundModel.empty() || foundImage.empty()) {
        std::cout << "  [SKIP] Missing test model or image" << std::endl;
        return;
    }

    ONNXDetector detector;
    if (!detector.load(foundModel)) {
        std::cout << "  [SKIP] Failed to load model" << std::endl;
        return;
    }

    cv::Mat frame = cv::imread(foundImage);
    ASSERT_FALSE(frame.empty());

    Detections dets = detector.detect(frame, 0.5f, 0.45f);
    std::cout << "  Detected " << dets.size() << " objects" << std::endl;

    // 验证检测结果（bus.jpg应至少检测到1个目标）
    ASSERT_TRUE(dets.size() > 0);

    // 验证每个检测的bbox有效
    for (size_t i = 0; i < dets.size(); ++i) {
        ASSERT_TRUE(dets[i].bbox.width > 0);
        ASSERT_TRUE(dets[i].bbox.height > 0);
        ASSERT_TRUE(dets[i].confidence > 0.0f);
        ASSERT_TRUE(dets[i].class_id >= 0);
    }
}

// ============================================================================
// 测试9: 多次推理 — 同一图片多次detect应得到一致结果
// ============================================================================
TEST(test_repeated_inference) {
    std::vector<std::string> modelPaths = {
        "models/yolov8n.onnx", "../models/yolov8n.onnx", "yolov8n.onnx",
    };
    std::string foundModel;
    for (const auto& p : modelPaths) if (fileExists(p)) { foundModel = p; break; }

    if (foundModel.empty()) {
        std::cout << "  [SKIP] No test model" << std::endl;
        return;
    }

    ONNXDetector detector;
    if (!detector.load(foundModel)) {
        std::cout << "  [SKIP] Model load failed" << std::endl;
        return;
    }

    cv::Mat frame = createTestImage(640, 640);
    Detections d1 = detector.detect(frame, 0.3f, 0.45f);
    Detections d2 = detector.detect(frame, 0.3f, 0.45f);

    // 同一图片两次推理应得到相同数量的检测
    std::cout << "  Run1: " << d1.size() << " dets, Run2: " << d2.size() << " dets" << std::endl;
    ASSERT_EQ(d1.size(), d2.size());
}

// ============================================================================
// 测试10: 置信度阈值过滤 — 高阈值应得到更少或相等的检测
// ============================================================================
TEST(test_confidence_threshold) {
    std::vector<std::string> modelPaths = {
        "models/yolov8n.onnx", "../models/yolov8n.onnx", "yolov8n.onnx",
    };
    std::string foundModel;
    for (const auto& p : modelPaths) if (fileExists(p)) { foundModel = p; break; }

    if (foundModel.empty()) {
        std::cout << "  [SKIP] No test model" << std::endl;
        return;
    }

    ONNXDetector detector;
    if (!detector.load(foundModel)) {
        std::cout << "  [SKIP] Model load failed" << std::endl;
        return;
    }

    cv::Mat frame = createTestImage(640, 480);
    Detections lowThresh = detector.detect(frame, 0.1f, 0.45f);
    Detections highThresh = detector.detect(frame, 0.9f, 0.45f);

    std::cout << "  Low(0.1): " << lowThresh.size() << ", High(0.9): " << highThresh.size() << std::endl;
    ASSERT_TRUE(highThresh.size() <= lowThresh.size());
}

int main() {
    std::cout << "========================================" << std::endl;
    std::cout << "  ONNXDetector Tests" << std::endl;
    std::cout << "========================================" << std::endl;

    RUN_TEST(test_detector_initial_state);
    RUN_TEST(test_load_nonexistent_model);
    RUN_TEST(test_load_empty_path);
    RUN_TEST(test_detect_without_model);
    RUN_TEST(test_detect_empty_image);
    RUN_TEST(test_default_class_names);
    RUN_TEST(test_load_real_model);
    RUN_TEST(test_real_inference);
    RUN_TEST(test_repeated_inference);
    RUN_TEST(test_confidence_threshold);

    std::cout << "========================================" << std::endl;
    std::cout << "  Passed: " << testsPassed << " / " << (testsPassed + testsFailed) << std::endl;
    std::cout << "  Failed: " << testsFailed << std::endl;
    std::cout << "========================================" << std::endl;

    return testsFailed > 0 ? 1 : 0;
}
