// test_annotator.cpp - 标注器单元测试 (含边界条件)
#include "Annotator.h"
#include <cassert>
#include <iostream>

using namespace vpp;

static void testColorPalette() {
    cv::Scalar c0 = ColorPalette::get(0);
    cv::Scalar c1 = ColorPalette::get(1);
    assert(c0 != c1);
    cv::Scalar c20 = ColorPalette::get(20);
    assert(c20 == c0);
    cv::Scalar red = ColorPalette::fromHex("#EF4444");
    assert(red[0] == 68 && red[2] == 239);
    // 无效hex
    cv::Scalar def = ColorPalette::fromHex("invalid");
    assert(def == ColorPalette::getDefault());
    std::cout << "[PASS] testColorPalette" << std::endl;
}

static void testBoxAnnotator() {
    cv::Mat scene(400, 400, CV_8UC3, cv::Scalar(0, 0, 0));
    Detections dets;
    Detection det;
    det.bbox = cv::Rect(50, 50, 100, 100);
    det.confidence = 0.95f;
    det.class_id = 0;
    det.class_name = "person";
    dets.add(det);
    BoxAnnotator annotator;
    cv::Mat result = annotator.annotate(scene, dets);
    assert(result.rows == 400 && result.cols == 400);
    std::cout << "[PASS] testBoxAnnotator" << std::endl;
}

static void testEmptyScene() {
    cv::Mat empty;
    BoxAnnotator annotator;
    cv::Mat result = annotator.annotate(empty, Detections());
    assert(result.empty());
    std::cout << "[PASS] testEmptyScene" << std::endl;
}

static void testEmptyDetections() {
    cv::Mat scene(200, 200, CV_8UC3, cv::Scalar(0));
    Detections empty;
    BoxAnnotator ba;
    cv::Mat r1 = ba.annotate(scene, empty);
    assert(r1.rows == 200 && r1.cols == 200);
    MaskAnnotator ma;
    cv::Mat r2 = ma.annotate(scene, empty);
    assert(r2.rows == 200 && r2.cols == 200);
    std::cout << "[PASS] testEmptyDetections" << std::endl;
}

static void testBoxOutOfImage() {
    cv::Mat scene(100, 100, CV_8UC3, cv::Scalar(0));
    Detections dets;
    Detection det;
    det.bbox = cv::Rect(200, 200, 50, 50); // 完全在图像外
    det.class_id = 0;
    dets.add(det);
    BoxAnnotator ba;
    cv::Mat result = ba.annotate(scene, dets);
    assert(result.rows == 100 && result.cols == 100); // 不崩溃
    std::cout << "[PASS] testBoxOutOfImage" << std::endl;
}

static void testLabelAnnotator() {
    cv::Mat scene(400, 400, CV_8UC3, cv::Scalar(0));
    Detections dets;
    Detection det;
    det.bbox = cv::Rect(50, 50, 100, 100);
    det.confidence = 0.85f;
    det.class_id = 1;
    det.class_name = "car";
    dets.add(det);
    LabelAnnotator annotator;
    cv::Mat result = annotator.annotate(scene, dets, {"car 0.85"});
    assert(result.rows == 400 && result.cols == 400);
    std::cout << "[PASS] testLabelAnnotator" << std::endl;
}

static void testMaskAnnotator() {
    cv::Mat scene(200, 200, CV_8UC3, cv::Scalar(0));
    Detections dets;
    Detection det;
    det.bbox = cv::Rect(50, 50, 100, 100);
    det.class_id = 0;
    det.mask = cv::Mat::zeros(200, 200, CV_8UC1);
    cv::circle(det.mask, cv::Point(100, 100), 50, 255, cv::FILLED);
    dets.add(det);
    MaskAnnotator annotator(0.5f);
    cv::Mat result = annotator.annotate(scene, dets);
    assert(result.rows == 200 && result.cols == 200);
    std::cout << "[PASS] testMaskAnnotator" << std::endl;
}

static void testRoundBoxAnnotator() {
    cv::Mat scene(400, 400, CV_8UC3, cv::Scalar(0));
    Detections dets;
    Detection det;
    det.bbox = cv::Rect(50, 50, 100, 100);
    det.confidence = 0.9f;
    det.class_id = 0;
    dets.add(det);
    RoundBoxAnnotator annotator;
    cv::Mat result = annotator.annotate(scene, dets);
    assert(result.rows == 400 && result.cols == 400);
    std::cout << "[PASS] testRoundBoxAnnotator" << std::endl;
}

static void testBlurAnnotator() {
    cv::Mat scene(300, 300, CV_8UC3, cv::Scalar(128));
    Detections dets;
    Detection det;
    det.bbox = cv::Rect(50, 50, 100, 100);
    dets.add(det);
    BlurAnnotator annotator(25);
    cv::Mat result = annotator.annotate(scene, dets);
    assert(result.rows == 300 && result.cols == 300);
    // 框内应保持原始值
    assert(result.at<cv::Vec3b>(100, 100)[0] == 128);
    std::cout << "[PASS] testBlurAnnotator" << std::endl;
}

static void testTraceAnnotator() {
    cv::Mat scene(400, 400, CV_8UC3, cv::Scalar(0));
    std::map<int, std::vector<cv::Point>> traces;
    traces[0] = {{50, 50}, {60, 60}, {70, 70}, {80, 80}};
    TraceAnnotator annotator(30, 2.0f);
    cv::Mat result = annotator.annotate(scene, traces);
    assert(result.rows == 400 && result.cols == 400);
    std::cout << "[PASS] testTraceAnnotator" << std::endl;
}

static void testPixelateAnnotator() {
    cv::Mat scene(300, 300, CV_8UC3, cv::Scalar(100, 150, 200));
    cv::rectangle(scene, cv::Rect(50, 50, 100, 100), cv::Scalar(255, 0, 0), cv::FILLED);
    Detections dets;
    Detection det;
    det.bbox = cv::Rect(50, 50, 100, 100);
    dets.add(det);
    PixelateAnnotator annotator(10);
    cv::Mat result = annotator.annotate(scene, dets);
    assert(result.rows == 300 && result.cols == 300);
    std::cout << "[PASS] testPixelateAnnotator" << std::endl;
}

static void testHeatMapAnnotator() {
    cv::Mat scene(400, 400, CV_8UC3, cv::Scalar(0));
    Detections dets;
    for (int i = 0; i < 5; ++i) {
        Detection det;
        det.bbox = cv::Rect(50 + i * 60, 50, 50, 50);
        det.confidence = 0.2f + i * 0.15f;
        det.class_id = i;
        dets.add(det);
    }
    HeatMapAnnotator confAnnot(HeatMapAnnotator::CONFIDENCE);
    cv::Mat r1 = confAnnot.annotate(scene, dets);
    assert(r1.rows == 400 && r1.cols == 400);
    HeatMapAnnotator densityAnnot(HeatMapAnnotator::DENSITY);
    cv::Mat r2 = densityAnnot.annotate(scene, dets);
    assert(r2.rows == 400 && r2.cols == 400);
    std::cout << "[PASS] testHeatMapAnnotator" << std::endl;
}

static void testIAnnotatorInterface() {
    // 测试多态: 通过基类指针调用
    std::unique_ptr<IAnnotator> annotator = std::make_unique<BoxAnnotator>();
    cv::Mat scene(200, 200, CV_8UC3, cv::Scalar(0));
    Detections dets;
    Detection det;
    det.bbox = cv::Rect(50, 50, 50, 50);
    det.class_id = 0;
    dets.add(det);
    cv::Mat result = annotator->annotate(scene, dets);
    assert(result.rows == 200 && result.cols == 200);
    assert(annotator->name() == "BoxAnnotator");

    // 切换为圆角框标注器
    annotator = std::make_unique<RoundBoxAnnotator>();
    result = annotator->annotate(scene, dets);
    assert(result.rows == 200 && result.cols == 200);
    assert(annotator->name() == "RoundBoxAnnotator");

    std::cout << "[PASS] testIAnnotatorInterface" << std::endl;
}

// ===================== 新增标注器测试 =====================

// 前置声明: 超出边界bbox不崩溃测试辅助函数
static void Dets2OutOfImage(IAnnotator& annotator, const cv::Mat& scene);

// 辅助函数: 检查图像中指定ROI是否有非零像素
static bool hasNonZeroPixels(const cv::Mat& img, const cv::Rect& roi) {
    cv::Rect safe = roi & cv::Rect(0, 0, img.cols, img.rows);
    if (safe.width <= 0 || safe.height <= 0) return false;
    cv::Mat region = img(safe);
    return cv::countNonZero(cv::Mat(region.rows, region.cols, 1, region.data, region.step)) > 0;
}

// 辅助函数: 检查图像中指定ROI是否有非零像素（3通道）
static bool hasNonZeroPixels3(const cv::Mat& img, const cv::Rect& roi) {
    cv::Rect safe = roi & cv::Rect(0, 0, img.cols, img.rows);
    if (safe.width <= 0 || safe.height <= 0) return false;
    cv::Mat region = img(safe);
    cv::Mat gray;
    cv::cvtColor(region, gray, cv::COLOR_BGR2GRAY);
    return cv::countNonZero(gray) > 0;
}

// ===================== EllipseAnnotator 测试 =====================
static void testEllipseAnnotator() {
    // 正常绘制
    cv::Mat scene(400, 400, CV_8UC3, cv::Scalar(0));
    Detections dets;
    Detection det;
    det.bbox = cv::Rect(100, 100, 200, 200);
    det.confidence = 0.9f;
    det.class_id = 0;
    det.class_name = "person";
    dets.add(det);

    EllipseAnnotator annotator;
    cv::Mat result = annotator.annotate(scene, dets);
    assert(result.rows == 400 && result.cols == 400);
    // 椭圆区域应有非零像素
    assert(hasNonZeroPixels3(result, cv::Rect(100, 100, 200, 200)));

    // name()
    assert(annotator.name() == "EllipseAnnotator");

    // 空检测不崩溃
    cv::Mat r2 = annotator.annotate(scene, Detections());
    assert(r2.rows == 400 && r2.cols == 400);

    // 空图像不崩溃
    cv::Mat empty;
    cv::Mat r3 = annotator.annotate(empty, dets);
    assert(r3.empty());

    // 超出图像边界的bbox不崩溃
    Dets2OutOfImage(annotator, scene);

    // 多态测试
    std::unique_ptr<IAnnotator> poly = std::make_unique<EllipseAnnotator>();
    cv::Mat r4 = poly->annotate(scene, dets);
    assert(r4.rows == 400 && r4.cols == 400);
    assert(poly->name() == "EllipseAnnotator");

    std::cout << "[PASS] testEllipseAnnotator" << std::endl;
}

// ===================== CornerAnnotator 测试 =====================
static void testCornerAnnotator() {
    cv::Mat scene(400, 400, CV_8UC3, cv::Scalar(0));
    Detections dets;
    Detection det;
    det.bbox = cv::Rect(100, 100, 200, 200);
    det.confidence = 0.9f;
    det.class_id = 0;
    dets.add(det);

    CornerAnnotator annotator(0.2f, 2.0f);
    cv::Mat result = annotator.annotate(scene, dets);
    assert(result.rows == 400 && result.cols == 400);
    // 角标区域应有非零像素（左上角附近）
    assert(hasNonZeroPixels3(result, cv::Rect(95, 95, 50, 50)));

    assert(annotator.name() == "CornerAnnotator");

    // 空检测
    cv::Mat r2 = annotator.annotate(scene, Detections());
    assert(r2.rows == 400 && r2.cols == 400);

    // 空图像
    cv::Mat empty;
    cv::Mat r3 = annotator.annotate(empty, dets);
    assert(r3.empty());

    // 超出边界
    Dets2OutOfImage(annotator, scene);

    // 多态
    std::unique_ptr<IAnnotator> poly = std::make_unique<CornerAnnotator>();
    cv::Mat r4 = poly->annotate(scene, dets);
    assert(r4.rows == 400 && r4.cols == 400);
    assert(poly->name() == "CornerAnnotator");

    std::cout << "[PASS] testCornerAnnotator" << std::endl;
}

// ===================== TriangleAnnotator 测试 =====================
static void testTriangleAnnotator() {
    cv::Mat scene(400, 400, CV_8UC3, cv::Scalar(0));
    Detections dets;
    Detection det;
    det.bbox = cv::Rect(100, 100, 200, 200);
    det.confidence = 0.9f;
    det.class_id = 0;
    dets.add(det);

    TriangleAnnotator annotator;
    cv::Mat result = annotator.annotate(scene, dets);
    assert(result.rows == 400 && result.cols == 400);
    // 三角形在bbox上方，应该在y < 100的区域有非零像素
    assert(hasNonZeroPixels3(result, cv::Rect(150, 50, 100, 60)));

    assert(annotator.name() == "TriangleAnnotator");

    // 空检测
    cv::Mat r2 = annotator.annotate(scene, Detections());
    assert(r2.rows == 400 && r2.cols == 400);

    // 空图像
    cv::Mat empty;
    cv::Mat r3 = annotator.annotate(empty, dets);
    assert(r3.empty());

    // 超出边界
    Dets2OutOfImage(annotator, scene);

    // 多态
    std::unique_ptr<IAnnotator> poly = std::make_unique<TriangleAnnotator>();
    cv::Mat r4 = poly->annotate(scene, dets);
    assert(r4.rows == 400 && r4.cols == 400);
    assert(poly->name() == "TriangleAnnotator");

    std::cout << "[PASS] testTriangleAnnotator" << std::endl;
}

// ===================== ColorAnnotator 测试 =====================
static void testColorAnnotator() {
    cv::Mat scene(400, 400, CV_8UC3, cv::Scalar(0));
    Detections dets;
    Detection det;
    det.bbox = cv::Rect(100, 100, 200, 200);
    det.confidence = 0.9f;
    det.class_id = 0;
    dets.add(det);

    ColorAnnotator annotator(0.4f);
    cv::Mat result = annotator.annotate(scene, dets);
    assert(result.rows == 400 && result.cols == 400);
    // bbox内部应有非零像素（半透明填充）
    assert(hasNonZeroPixels3(result, cv::Rect(120, 120, 160, 160)));

    assert(annotator.name() == "ColorAnnotator");

    // 空检测
    cv::Mat r2 = annotator.annotate(scene, Detections());
    assert(r2.rows == 400 && r2.cols == 400);

    // 空图像
    cv::Mat empty;
    cv::Mat r3 = annotator.annotate(empty, dets);
    assert(r3.empty());

    // 超出边界
    Dets2OutOfImage(annotator, scene);

    // 多态
    std::unique_ptr<IAnnotator> poly = std::make_unique<ColorAnnotator>();
    cv::Mat r4 = poly->annotate(scene, dets);
    assert(r4.rows == 400 && r4.cols == 400);
    assert(poly->name() == "ColorAnnotator");

    std::cout << "[PASS] testColorAnnotator" << std::endl;
}

// ===================== IconAnnotator 测试 =====================
static void testIconAnnotator() {
    cv::Mat scene(400, 400, CV_8UC3, cv::Scalar(0));
    Detections dets;
    Detection det;
    det.bbox = cv::Rect(100, 100, 200, 200);
    det.confidence = 0.9f;
    det.class_id = 0;
    dets.add(det);

    // 测试所有图标类型
    for (int t = 0; t < 4; ++t) {
        IconAnnotator::IconType itype = static_cast<IconAnnotator::IconType>(t);
        IconAnnotator annotator(itype, 0.3f);
        cv::Mat result = annotator.annotate(scene, dets);
        assert(result.rows == 400 && result.cols == 400);
        // 中心区域应有非零像素
        assert(hasNonZeroPixels3(result, cv::Rect(170, 170, 60, 60)));
    }

    IconAnnotator annotator;
    assert(annotator.name() == "IconAnnotator");

    // 空检测
    cv::Mat r2 = annotator.annotate(scene, Detections());
    assert(r2.rows == 400 && r2.cols == 400);

    // 空图像
    cv::Mat empty;
    cv::Mat r3 = annotator.annotate(empty, dets);
    assert(r3.empty());

    // 超出边界
    Dets2OutOfImage(annotator, scene);

    // 多态
    std::unique_ptr<IAnnotator> poly = std::make_unique<IconAnnotator>();
    cv::Mat r4 = poly->annotate(scene, dets);
    assert(r4.rows == 400 && r4.cols == 400);
    assert(poly->name() == "IconAnnotator");

    std::cout << "[PASS] testIconAnnotator" << std::endl;
}

// ===================== RichLabelAnnotator 测试 =====================
static void testRichLabelAnnotator() {
    cv::Mat scene(400, 400, CV_8UC3, cv::Scalar(0));
    Detections dets;
    Detection det;
    det.bbox = cv::Rect(100, 100, 200, 200);
    det.confidence = 0.85f;
    det.class_id = 0;
    det.tracker_id = 5;
    det.class_name = "person";
    dets.add(det);

    RichLabelAnnotator annotator(0.4f);
    cv::Mat result = annotator.annotate(scene, dets);
    assert(result.rows == 400 && result.cols == 400);
    // 标签区域应有非零像素（上方或bbox附近）
    assert(hasNonZeroPixels3(result, cv::Rect(90, 10, 220, 100)));

    assert(annotator.name() == "RichLabelAnnotator");

    // 空检测
    cv::Mat r2 = annotator.annotate(scene, Detections());
    assert(r2.rows == 400 && r2.cols == 400);

    // 空图像
    cv::Mat empty;
    cv::Mat r3 = annotator.annotate(empty, dets);
    assert(r3.empty());

    // 超出边界
    Dets2OutOfImage(annotator, scene);

    // 多态
    std::unique_ptr<IAnnotator> poly = std::make_unique<RichLabelAnnotator>();
    cv::Mat r4 = poly->annotate(scene, dets);
    assert(r4.rows == 400 && r4.cols == 400);
    assert(poly->name() == "RichLabelAnnotator");

    std::cout << "[PASS] testRichLabelAnnotator" << std::endl;
}

// 辅助: 超出边界bbox不崩溃测试（放在所有新测试之后定义不行，需要前置声明）
// 这里在main之前补充定义
static void Dets2OutOfImage(IAnnotator& annotator, const cv::Mat& scene) {
    Detections dets;
    Detection det;
    det.bbox = cv::Rect(500, 500, 50, 50); // 完全在图像外
    det.class_id = 0;
    dets.add(det);
    cv::Mat result = annotator.annotate(scene, dets);
    assert(result.rows == scene.rows && result.cols == scene.cols);
}

int main() {
    testColorPalette();
    testBoxAnnotator();
    testEmptyScene();
    testEmptyDetections();
    testBoxOutOfImage();
    testLabelAnnotator();
    testMaskAnnotator();
    testRoundBoxAnnotator();
    testBlurAnnotator();
    testTraceAnnotator();
    testPixelateAnnotator();
    testHeatMapAnnotator();
    testIAnnotatorInterface();
    testEllipseAnnotator();
    testCornerAnnotator();
    testTriangleAnnotator();
    testColorAnnotator();
    testIconAnnotator();
    testRichLabelAnnotator();
    std::cout << "\nAll Annotator tests passed!" << std::endl;
    return 0;
}
