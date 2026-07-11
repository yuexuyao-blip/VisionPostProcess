// Annotator.h - 标注器接口与实现
// 对标 roboflow Supervision Annotators
// 架构: IAnnotator接口 + 具体实现（插件式扩展）
//
// 新增标注器只需继承IAnnotator，无需修改现有代码:
//   class MyAnnotator : public IAnnotator {
//       cv::Mat annotate(const cv::Mat&, const Detections&,
//                        const std::vector<std::string>&) const override;
//       std::string name() const override { return "MyAnnotator"; }
//   };
//
// 用法示例:
//   BoxAnnotator annotator;
//   cv::Mat result = annotator.annotate(scene, detections, {"person", "car"});
#pragma once
#include "Detection.h"
#include <opencv2/opencv.hpp>
#include <map>

namespace vpp {

// ===================== Color类（对标 sv.Color）=====================
class Color {
public:
    int r, g, b;

    Color(int r, int g, int b) : r(r), g(g), b(b) {}

    // 转OpenCV的BGR Scalar
    cv::Scalar toScalar() const {
        return cv::Scalar(b, g, r);
    }

    // 从十六进制颜色字符串创建（如 "#EF4444" 或 "EF4444"）
    static Color fromHex(const std::string& hex) {
        std::string h = hex;
        if (!h.empty() && h[0] == '#') h = h.substr(1);
        if (h.length() != 6) return Color(100, 100, 255);  // 默认色，与ColorPalette::getDefault()一致
        auto toByte = [](const std::string& s) -> int {
            return static_cast<int>(std::strtol(s.c_str(), nullptr, 16));
        };
        return Color(toByte(h.substr(0, 2)), toByte(h.substr(2, 2)), toByte(h.substr(4, 2)));
    }

    // 预定义颜色
    static Color WHITE() { return Color(255, 255, 255); }
    static Color BLACK() { return Color(0, 0, 0); }
    static Color RED()   { return Color(239, 68, 68); }
    static Color GREEN() { return Color(16, 185, 129); }
    static Color BLUE()  { return Color(37, 99, 235); }
};

// ===================== ColorPalette（对标 sv.ColorPalette）=====================
class ColorPalette {
public:
    // 获取默认颜色（BGR cv::Scalar，向后兼容）
    static cv::Scalar getDefault() { return {255, 100, 100}; }

    // 按索引获取颜色（BGR cv::Scalar，向后兼容）
    static cv::Scalar get(int index);

    // 从十六进制字符串创建颜色（BGR cv::Scalar，向后兼容）
    static cv::Scalar fromHex(const std::string& hex);

    // 预定义颜色（BGR cv::Scalar，向后兼容）
    static cv::Scalar RED()    { return {68, 68, 239}; }     // #EF4444
    static cv::Scalar GREEN()  { return {129, 185, 16}; }    // #10B981
    static cv::Scalar BLUE()   { return {235, 99, 37}; }     // #2563EB
    static cv::Scalar YELLOW() { return {11, 158, 245}; }    // #F59E0B
    static cv::Scalar WHITE()  { return {255, 255, 255}; }
    static cv::Scalar BLACK()  { return {0, 0, 0}; }
    static cv::Scalar GRAY()   { return {128, 114, 107}; }   // #6B7280

    // 新增：Color对象接口（对标 sv.ColorPalette）
    static Color at(int index);
    static Color colorFromHex(const std::string& hex);

    // 预定义调色板（对标Supervision的默认调色板）
    static std::vector<Color> defaultPalette();
};

// ===================== 标注器接口（插件式扩展点）=====================
class IAnnotator {
public:
    virtual ~IAnnotator() = default;
    // 标注方法（const => 线程安全，可多线程调用）
    virtual cv::Mat annotate(const cv::Mat& scene, const Detections& detections,
                              const std::vector<std::string>& labels = {}) const = 0;
    virtual std::string name() const = 0;
};

// ===================== 标注器配置 =====================
struct AnnotatorConfig {
    float thickness = 2.0f;            // 线宽
    cv::Scalar color = {235, 99, 37};  // 默认颜色 (#2563EB)
    cv::Scalar text_color = {255, 255, 255};
    float text_scale = 0.5f;           // 文字大小
    int text_thickness = 1;
    int text_padding = 5;
    bool rounded = false;              // 圆角框
    float corner_radius = 8.0f;        // 圆角半径
    bool show_label = true;            // 显示标签
    bool show_confidence = true;       // 显示置信度
    Position label_position = Position::BOTTOM_LEFT;  // 标签位置
};

// ===================== 框标注器 =====================
class BoxAnnotator : public IAnnotator {
public:
    BoxAnnotator(const AnnotatorConfig& config = {});
    cv::Mat annotate(const cv::Mat& scene, const Detections& detections,
                     const std::vector<std::string>& labels = {}) const override;
    std::string name() const override { return "BoxAnnotator"; }
private:
    AnnotatorConfig config_;
};

// ===================== 标签标注器 =====================
class LabelAnnotator : public IAnnotator {
public:
    LabelAnnotator(const AnnotatorConfig& config = {});
    LabelAnnotator(Position position);
    cv::Mat annotate(const cv::Mat& scene, const Detections& detections,
                     const std::vector<std::string>& labels = {}) const override;
    std::string name() const override { return "LabelAnnotator"; }
private:
    AnnotatorConfig config_;
    // 根据Position枚举计算标签锚点
    cv::Point calcLabelOrigin(const cv::Rect& bbox, const cv::Size& textSize,
                               int padding, int img_w, int img_h) const;
};

// ===================== 遮罩标注器 =====================
class MaskAnnotator : public IAnnotator {
public:
    MaskAnnotator(float opacity = 0.5f);
    cv::Mat annotate(const cv::Mat& scene, const Detections& detections,
                     const std::vector<std::string>& labels = {}) const override;
    std::string name() const override { return "MaskAnnotator"; }
private:
    float opacity_;
};

// ===================== 圆角框标注器 =====================
class RoundBoxAnnotator : public IAnnotator {
public:
    RoundBoxAnnotator(const AnnotatorConfig& config = {});
    cv::Mat annotate(const cv::Mat& scene, const Detections& detections,
                     const std::vector<std::string>& labels = {}) const override;
    std::string name() const override { return "RoundBoxAnnotator"; }
private:
    AnnotatorConfig config_;
    void drawRoundedRect(cv::Mat& img, const cv::Rect& rect, float radius,
                          const cv::Scalar& color, int thickness) const;
};

// ===================== 模糊标注器（模糊检测框外区域）=====================
class BlurAnnotator : public IAnnotator {
public:
    BlurAnnotator(int kernel_size = 25);
    cv::Mat annotate(const cv::Mat& scene, const Detections& detections,
                     const std::vector<std::string>& labels = {}) const override;
    std::string name() const override { return "BlurAnnotator"; }
private:
    int kernel_size_;
};

// ===================== 轨迹标注器 =====================
// 注意: TraceAnnotator不继承IAnnotator（输入类型不同）
class TraceAnnotator {
public:
    TraceAnnotator(int max_points = 30, float thickness = 2.0f);
    cv::Mat annotate(const cv::Mat& scene,
                     const std::map<int, std::vector<cv::Point>>& traces) const;
    std::string name() const { return "TraceAnnotator"; }
private:
    int max_points_;
    float thickness_;
};

// ===================== 像素化标注器 =====================
class PixelateAnnotator : public IAnnotator {
public:
    PixelateAnnotator(int pixel_size = 20);
    cv::Mat annotate(const cv::Mat& scene, const Detections& detections,
                     const std::vector<std::string>& labels = {}) const override;
    std::string name() const override { return "PixelateAnnotator"; }
private:
    int pixel_size_;
};

// ===================== 热力图标注器 =====================
class HeatMapAnnotator : public IAnnotator {
public:
    enum Type { CONFIDENCE, DENSITY };
    HeatMapAnnotator(Type type = CONFIDENCE);
    cv::Mat annotate(const cv::Mat& scene, const Detections& detections,
                     const std::vector<std::string>& labels = {}) const override;
    std::string name() const override { return "HeatMapAnnotator"; }
private:
    Type type_;
};

// ===================== 椭圆标注器 =====================
class EllipseAnnotator : public IAnnotator {
public:
    EllipseAnnotator(const AnnotatorConfig& config = {});
    cv::Mat annotate(const cv::Mat& scene, const Detections& detections,
                     const std::vector<std::string>& labels = {}) const override;
    std::string name() const override { return "EllipseAnnotator"; }
private:
    AnnotatorConfig config_;
};

// ===================== 角标标注器 =====================
class CornerAnnotator : public IAnnotator {
public:
    CornerAnnotator(float corner_length_ratio = 0.2f, float thickness = 2.0f);
    cv::Mat annotate(const cv::Mat& scene, const Detections& detections,
                     const std::vector<std::string>& labels = {}) const override;
    std::string name() const override { return "CornerAnnotator"; }
private:
    float corner_length_ratio_;
    float thickness_;
};

// ===================== 三角形标注器 =====================
class TriangleAnnotator : public IAnnotator {
public:
    TriangleAnnotator(const AnnotatorConfig& config = {});
    cv::Mat annotate(const cv::Mat& scene, const Detections& detections,
                     const std::vector<std::string>& labels = {}) const override;
    std::string name() const override { return "TriangleAnnotator"; }
private:
    AnnotatorConfig config_;
};

// ===================== 颜色填充标注器 =====================
class ColorAnnotator : public IAnnotator {
public:
    ColorAnnotator(float opacity = 0.4f);
    cv::Mat annotate(const cv::Mat& scene, const Detections& detections,
                     const std::vector<std::string>& labels = {}) const override;
    std::string name() const override { return "ColorAnnotator"; }
private:
    float opacity_;
};

// ===================== 图标标注器 =====================
class IconAnnotator : public IAnnotator {
public:
    enum IconType { CIRCLE, SQUARE, TRIANGLE, CROSS };
    IconAnnotator(IconType type = CIRCLE, float size_ratio = 0.3f);
    cv::Mat annotate(const cv::Mat& scene, const Detections& detections,
                     const std::vector<std::string>& labels = {}) const override;
    std::string name() const override { return "IconAnnotator"; }
private:
    IconType type_;
    float size_ratio_;
};

// ===================== 富文本标签标注器 =====================
class RichLabelAnnotator : public IAnnotator {
public:
    RichLabelAnnotator(float text_scale = 0.4f);
    cv::Mat annotate(const cv::Mat& scene, const Detections& detections,
                     const std::vector<std::string>& labels = {}) const override;
    std::string name() const override { return "RichLabelAnnotator"; }
private:
    float text_scale_;
};

} // namespace vpp
