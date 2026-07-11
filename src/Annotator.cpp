// Annotator.cpp - 标注器实现
// 所有OpenCV操作均有try-catch保护，空图像/空检测不会崩溃
// 所有annotate方法为const => 线程安全，可多线程调用
#include "Annotator.h"
#include "DrawUtils.h"
#include "Logger.h"
#include <cmath>
#include <algorithm>
#include <sstream>
#include <iomanip>

namespace vpp {

// ===================== ColorPalette =====================

// 默认调色板 (对标 supervision DEFAULT_COLOR_PALETTE)
static const std::vector<cv::Scalar> kPalette = {
    {255, 56, 56},    {255, 157, 151},  {255, 112, 31},   {255, 178, 29},
    {207, 210, 49},  {72, 249, 10},     {146, 204, 23},   {61, 219, 134},
    {26, 147, 171},  {0, 212, 187},     {44, 153, 168},   {0, 194, 255},
    {52, 69, 147},   {100, 115, 255},   {0, 246, 255},     {183, 128, 255},
    {22, 149, 255},  {255, 56, 203},    {255, 157, 151},   {255, 112, 87}
};

// Color对象版本的默认调色板（RGB值，对标Supervision）
static const std::vector<Color> kColorPalette = {
    Color(56, 56, 255),    Color(151, 157, 255),  Color(31, 112, 255),  Color(29, 178, 255),
    Color(49, 210, 207),   Color(10, 249, 72),     Color(23, 204, 146),  Color(134, 219, 61),
    Color(171, 147, 26),   Color(187, 212, 0),     Color(168, 153, 44),  Color(255, 194, 0),
    Color(147, 69, 52),    Color(255, 115, 100),   Color(255, 246, 0),   Color(255, 128, 183),
    Color(255, 149, 22),   Color(203, 56, 255),    Color(151, 157, 255), Color(87, 112, 255)
};

cv::Scalar ColorPalette::get(int index) {
    if (kPalette.empty()) return getDefault();
    int n = static_cast<int>(kPalette.size());
    int idx = ((index % n) + n) % n;  // 处理负数索引
    return kPalette[idx];
}

cv::Scalar ColorPalette::fromHex(const std::string& hex) {
    return Color::fromHex(hex).toScalar();
}

Color ColorPalette::at(int index) {
    if (kColorPalette.empty()) return Color(255, 100, 100);
    int n = static_cast<int>(kColorPalette.size());
    int idx = ((index % n) + n) % n;
    return kColorPalette[idx];
}

Color ColorPalette::colorFromHex(const std::string& hex) {
    return Color::fromHex(hex);
}

std::vector<Color> ColorPalette::defaultPalette() {
    return kColorPalette;
}

// ===================== BoxAnnotator =====================

BoxAnnotator::BoxAnnotator(const AnnotatorConfig& config) : config_(config) {}

cv::Mat BoxAnnotator::annotate(const cv::Mat& scene, const Detections& detections,
                                const std::vector<std::string>& labels) const {
    if (scene.empty()) {
        VPP_LOG_WARN("BoxAnnotator: 输入图像为空");
        return cv::Mat();
    }
    cv::Mat output;
    try {
        output = scene.clone();
        if (detections.empty()) return output;

        for (size_t i = 0; i < detections.size(); ++i) {
            const auto& det = detections.items[i];
            cv::Scalar color = ColorPalette::get(det.class_id);

            // 边界检查: 确保bbox在图像范围内
            cv::Rect safeBox = det.bbox & cv::Rect(0, 0, scene.cols, scene.rows);
            if (safeBox.width <= 0 || safeBox.height <= 0) continue;

            cv::rectangle(output, safeBox, color, static_cast<int>(config_.thickness));

            if (config_.show_label) {
                std::string label_text;
                if (i < labels.size() && !labels[i].empty()) {
                    label_text = labels[i];
                } else if (!det.class_name.empty()) {
                    label_text = det.class_name;
                } else {
                    label_text = std::to_string(det.class_id);
                }
                if (config_.show_confidence) {
                    std::ostringstream ss;
                    ss << std::fixed << std::setprecision(2) << det.confidence;
                    label_text += " " + ss.str();
                }

                int baseline = 0;
                cv::Size textSize = cv::getTextSize(label_text, cv::FONT_HERSHEY_SIMPLEX,
                                                    config_.text_scale, config_.text_thickness, &baseline);
                int padding = config_.text_padding;
                cv::Point labelOrg(safeBox.x, safeBox.y - textSize.height - padding * 2);
                if (labelOrg.y < 0)
                    labelOrg.y = safeBox.y + textSize.height + padding * 2;

                cv::Rect labelBg(labelOrg.x, labelOrg.y - textSize.height - padding,
                                 textSize.width + padding * 2, textSize.height + padding * 2);
                cv::rectangle(output, labelBg, color, cv::FILLED);
                cv::putText(output, label_text,
                            cv::Point(labelOrg.x + padding, labelOrg.y - padding),
                            cv::FONT_HERSHEY_SIMPLEX, config_.text_scale,
                            config_.text_color, config_.text_thickness, cv::LINE_AA);
            }
        }
    } catch (const cv::Exception& e) {
        VPP_LOG_ERROR(std::string("BoxAnnotator OpenCV异常: ") + e.what());
        return scene.clone();
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("BoxAnnotator异常: ") + e.what());
        return scene.clone();
    }
    return output;
}

// ===================== LabelAnnotator =====================

LabelAnnotator::LabelAnnotator(const AnnotatorConfig& config) : config_(config) {}

LabelAnnotator::LabelAnnotator(Position position) {
    config_.label_position = position;
}

// 根据Position枚举计算标签锚点
cv::Point LabelAnnotator::calcLabelOrigin(const cv::Rect& bbox, const cv::Size& textSize,
                                            int padding, int img_w, int img_h) const {
    int tw = textSize.width + padding * 2;
    int th = textSize.height + padding * 2;
    cv::Point origin;

    switch (config_.label_position) {
        case Position::TOP_LEFT:
            origin = cv::Point(bbox.x, bbox.y - th);
            break;
        case Position::TOP_RIGHT:
            origin = cv::Point(bbox.x + bbox.width - tw, bbox.y - th);
            break;
        case Position::BOTTOM_LEFT:
            origin = cv::Point(bbox.x, bbox.y + bbox.height);
            break;
        case Position::BOTTOM_RIGHT:
            origin = cv::Point(bbox.x + bbox.width - tw, bbox.y + bbox.height);
            break;
        case Position::CENTER:
            origin = cv::Point(bbox.x + bbox.width / 2 - tw / 2,
                               bbox.y + bbox.height / 2 + textSize.height / 2);
            break;
        case Position::CENTER_LEFT:
            origin = cv::Point(bbox.x - tw, bbox.y + bbox.height / 2 + textSize.height / 2);
            break;
        case Position::CENTER_RIGHT:
            origin = cv::Point(bbox.x + bbox.width, bbox.y + bbox.height / 2 + textSize.height / 2);
            break;
        default:
            origin = cv::Point(bbox.x, bbox.y + bbox.height);
            break;
    }

    // 边界检查
    origin.x = std::max(0, std::min(origin.x, img_w - tw));
    origin.y = std::max(th, std::min(origin.y, img_h - 1));
    return origin;
}

cv::Mat LabelAnnotator::annotate(const cv::Mat& scene, const Detections& detections,
                                  const std::vector<std::string>& labels) const {
    if (scene.empty()) return cv::Mat();
    cv::Mat output;
    try {
        output = scene.clone();
        for (size_t i = 0; i < detections.size(); ++i) {
            const auto& det = detections.items[i];
            std::string label_text;
            if (i < labels.size() && !labels[i].empty()) {
                label_text = labels[i];
            } else if (!det.class_name.empty()) {
                label_text = det.class_name;
            } else {
                label_text = "class_" + std::to_string(det.class_id);
            }

            cv::Scalar color = ColorPalette::get(det.class_id);
            int baseline = 0;
            cv::Size textSize = cv::getTextSize(label_text, cv::FONT_HERSHEY_SIMPLEX,
                                                config_.text_scale, config_.text_thickness, &baseline);
            int padding = config_.text_padding;

            cv::Point labelOrg = calcLabelOrigin(det.bbox, textSize, padding,
                                                  scene.cols, scene.rows);

            cv::Rect labelBg(labelOrg.x, labelOrg.y - textSize.height - padding,
                             textSize.width + padding * 2, textSize.height + padding * 2);
            cv::rectangle(output, labelBg, color, cv::FILLED);
            cv::putText(output, label_text,
                        cv::Point(labelOrg.x + padding, labelOrg.y - padding),
                        cv::FONT_HERSHEY_SIMPLEX, config_.text_scale,
                        config_.text_color, config_.text_thickness, cv::LINE_AA);
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("LabelAnnotator异常: ") + e.what());
        return scene.clone();
    }
    return output;
}

// ===================== MaskAnnotator =====================

MaskAnnotator::MaskAnnotator(float opacity) : opacity_(std::clamp(opacity, 0.0f, 1.0f)) {}

cv::Mat MaskAnnotator::annotate(const cv::Mat& scene, const Detections& detections,
                                 const std::vector<std::string>&) const {
    if (scene.empty()) return cv::Mat();
    cv::Mat output;
    try {
        output = scene.clone();
        for (const auto& det : detections.items) {
            if (det.mask.empty()) continue;
            cv::Scalar color = ColorPalette::get(det.class_id);
            cv::Mat coloredMask = cv::Mat::zeros(scene.size(), scene.type());
            coloredMask.setTo(color, det.mask);
            cv::addWeighted(coloredMask, opacity_, output, 1.0 - opacity_, 0.0, output);
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("MaskAnnotator异常: ") + e.what());
        return scene.clone();
    }
    return output;
}

// ===================== RoundBoxAnnotator =====================

RoundBoxAnnotator::RoundBoxAnnotator(const AnnotatorConfig& config) : config_(config) {}

void RoundBoxAnnotator::drawRoundedRect(cv::Mat& img, const cv::Rect& rect, float radius,
                                         const cv::Scalar& color, int thickness) const {
    float r = std::min({radius, rect.width / 2.0f, rect.height / 2.0f});
    if (r < 1.0f) {
        cv::rectangle(img, rect, color, thickness);
        return;
    }
    cv::Point tl = rect.tl();
    cv::Point br = rect.br();
    int ir = static_cast<int>(r);
    cv::line(img, {tl.x + ir, tl.y}, {br.x - ir, tl.y}, color, thickness, cv::LINE_AA);
    cv::line(img, {br.x, tl.y + ir}, {br.x, br.y - ir}, color, thickness, cv::LINE_AA);
    cv::line(img, {br.x - ir, br.y}, {tl.x + ir, br.y}, color, thickness, cv::LINE_AA);
    cv::line(img, {tl.x, br.y - ir}, {tl.x, tl.y + ir}, color, thickness, cv::LINE_AA);
    cv::ellipse(img, {tl.x + ir, tl.y + ir}, {ir, ir}, 180, 0, 90, color, thickness, cv::LINE_AA);
    cv::ellipse(img, {br.x - ir, tl.y + ir}, {ir, ir}, 270, 0, 90, color, thickness, cv::LINE_AA);
    cv::ellipse(img, {br.x - ir, br.y - ir}, {ir, ir}, 0, 0, 90, color, thickness, cv::LINE_AA);
    cv::ellipse(img, {tl.x + ir, br.y - ir}, {ir, ir}, 90, 0, 90, color, thickness, cv::LINE_AA);
}

cv::Mat RoundBoxAnnotator::annotate(const cv::Mat& scene, const Detections& detections,
                                     const std::vector<std::string>&) const {
    if (scene.empty()) return cv::Mat();
    cv::Mat output;
    try {
        output = scene.clone();
        for (const auto& det : detections.items) {
            cv::Rect safeBox = det.bbox & cv::Rect(0, 0, scene.cols, scene.rows);
            if (safeBox.width <= 0 || safeBox.height <= 0) continue;
            cv::Scalar color = ColorPalette::get(det.class_id);
            drawRoundedRect(output, safeBox, config_.corner_radius, color,
                            static_cast<int>(config_.thickness));
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("RoundBoxAnnotator异常: ") + e.what());
        return scene.clone();
    }
    return output;
}

// ===================== BlurAnnotator =====================

BlurAnnotator::BlurAnnotator(int kernel_size) : kernel_size_(kernel_size | 1) {}

cv::Mat BlurAnnotator::annotate(const cv::Mat& scene, const Detections& detections,
                                 const std::vector<std::string>&) const {
    if (scene.empty()) return cv::Mat();
    cv::Mat output;
    try {
        int k = kernel_size_ | 1;  // 确保奇数
        cv::Mat blurred;
        cv::GaussianBlur(scene, blurred, cv::Size(k, k), 0);
        output = blurred.clone();

        // 恢复检测框内的原始像素
        for (const auto& det : detections.items) {
            cv::Rect roi = det.bbox & cv::Rect(0, 0, scene.cols, scene.rows);
            if (roi.width > 0 && roi.height > 0) {
                scene(roi).copyTo(output(roi));
            }
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("BlurAnnotator异常: ") + e.what());
        return scene.clone();
    }
    return output;
}

// ===================== TraceAnnotator =====================

TraceAnnotator::TraceAnnotator(int max_points, float thickness)
    : max_points_(max_points), thickness_(thickness) {}

cv::Mat TraceAnnotator::annotate(const cv::Mat& scene,
                                  const std::map<int, std::vector<cv::Point>>& traces) const {
    if (scene.empty()) return cv::Mat();
    cv::Mat output;
    try {
        output = scene.clone();
        for (const auto& [id, points] : traces) {
            if (points.size() < 2) continue;
            int start = static_cast<int>(points.size()) > max_points_
                        ? static_cast<int>(points.size()) - max_points_ : 0;
            cv::Scalar color = ColorPalette::get(id);

            int count = static_cast<int>(points.size()) - start;
            for (int i = start; i < static_cast<int>(points.size()) - 1; ++i) {
                float alpha = static_cast<float>(i - start + 1) / count;
                int thick = std::max(1, static_cast<int>(thickness_ * alpha));
                cv::line(output, points[i], points[i + 1], color, thick, cv::LINE_AA);
            }
            cv::circle(output, points.back(), static_cast<int>(thickness_ * 1.5),
                       color, cv::FILLED, cv::LINE_AA);
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("TraceAnnotator异常: ") + e.what());
        return scene.clone();
    }
    return output;
}

// ===================== PixelateAnnotator =====================

PixelateAnnotator::PixelateAnnotator(int pixel_size) : pixel_size_(std::max(1, pixel_size)) {}

cv::Mat PixelateAnnotator::annotate(const cv::Mat& scene, const Detections& detections,
                                     const std::vector<std::string>&) const {
    if (scene.empty()) return cv::Mat();
    cv::Mat output;
    try {
        output = scene.clone();
        for (const auto& det : detections.items) {
            cv::Rect roi = det.bbox & cv::Rect(0, 0, scene.cols, scene.rows);
            if (roi.width <= 0 || roi.height <= 0) continue;

            cv::Mat region = output(roi);
            cv::Size smallSize(std::max(1, roi.width / pixel_size_),
                               std::max(1, roi.height / pixel_size_));
            cv::Mat temp;
            cv::resize(region, temp, smallSize, 0, 0, cv::INTER_LINEAR);
            cv::resize(temp, region, roi.size(), 0, 0, cv::INTER_NEAREST);
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("PixelateAnnotator异常: ") + e.what());
        return scene.clone();
    }
    return output;
}

// ===================== HeatMapAnnotator =====================

HeatMapAnnotator::HeatMapAnnotator(Type type) : type_(type) {}

cv::Mat HeatMapAnnotator::annotate(const cv::Mat& scene, const Detections& detections,
                                    const std::vector<std::string>&) const {
    if (scene.empty()) return cv::Mat();
    cv::Mat output;
    try {
        output = scene.clone();
        if (detections.empty()) return output;

        if (type_ == CONFIDENCE) {
            // 按置信度着色 (低=蓝, 高=红)
            for (const auto& det : detections.items) {
                float conf = std::clamp(det.confidence, 0.0f, 1.0f);
                cv::Scalar heatColor(255 * (1 - conf), 0, 255 * conf);
                cv::Rect safeBox = det.bbox & cv::Rect(0, 0, scene.cols, scene.rows);
                if (safeBox.width > 0 && safeBox.height > 0) {
                    cv::rectangle(output, safeBox, heatColor, cv::FILLED);
                }
            }
            cv::addWeighted(output, 0.4, scene, 0.6, 0.0, output);
        } else {
            // 密度热力图
            cv::Mat heat = cv::Mat::zeros(scene.size(), CV_32FC1);
            for (const auto& det : detections.items) {
                cv::Rect safeBox = det.bbox & cv::Rect(0, 0, scene.cols, scene.rows);
                if (safeBox.width > 0 && safeBox.height > 0) {
                    cv::rectangle(heat, safeBox, 1.0, cv::FILLED);
                }
            }
            cv::GaussianBlur(heat, heat, cv::Size(31, 31), 0);
            double minVal, maxVal;
            cv::minMaxLoc(heat, &minVal, &maxVal);
            if (maxVal > 0) heat /= maxVal;
            cv::Mat heat8u;
            heat.convertTo(heat8u, CV_8UC1, 255.0);
            cv::Mat colored;
            cv::applyColorMap(heat8u, colored, cv::COLORMAP_JET);
            cv::addWeighted(scene, 0.6, colored, 0.4, 0.0, output);
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("HeatMapAnnotator异常: ") + e.what());
        return scene.clone();
    }
    return output;
}

// ===================== EllipseAnnotator =====================

EllipseAnnotator::EllipseAnnotator(const AnnotatorConfig& config) : config_(config) {}

cv::Mat EllipseAnnotator::annotate(const cv::Mat& scene, const Detections& detections,
                                    const std::vector<std::string>&) const {
    if (scene.empty()) return cv::Mat();
    cv::Mat output;
    try {
        output = scene.clone();
        if (detections.empty()) return output;

        for (const auto& det : detections.items) {
            cv::Rect safeBox = det.bbox & cv::Rect(0, 0, scene.cols, scene.rows);
            if (safeBox.width <= 0 || safeBox.height <= 0) continue;

            cv::Scalar color = ColorPalette::get(det.class_id);
            cv::Point center(safeBox.x + safeBox.width / 2, safeBox.y + safeBox.height / 2);
            cv::Size axes(safeBox.width / 2, safeBox.height / 2);
            cv::ellipse(output, center, axes, 0, 0, 360, color,
                        static_cast<int>(config_.thickness), cv::LINE_AA);
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("EllipseAnnotator异常: ") + e.what());
        return scene.clone();
    }
    return output;
}

// ===================== CornerAnnotator =====================

CornerAnnotator::CornerAnnotator(float corner_length_ratio, float thickness)
    : corner_length_ratio_(corner_length_ratio), thickness_(thickness) {}

cv::Mat CornerAnnotator::annotate(const cv::Mat& scene, const Detections& detections,
                                   const std::vector<std::string>&) const {
    if (scene.empty()) return cv::Mat();
    cv::Mat output;
    try {
        output = scene.clone();
        if (detections.empty()) return output;

        int thick = static_cast<int>(thickness_);
        for (const auto& det : detections.items) {
            cv::Rect safeBox = det.bbox & cv::Rect(0, 0, scene.cols, scene.rows);
            if (safeBox.width <= 0 || safeBox.height <= 0) continue;

            cv::Scalar color = ColorPalette::get(det.class_id);
            int cornerLen = static_cast<int>(
                std::max(safeBox.width, safeBox.height) * corner_length_ratio_);
            if (cornerLen < 1) cornerLen = 1;

            int x1 = safeBox.x;
            int y1 = safeBox.y;
            int x2 = safeBox.x + safeBox.width;
            int y2 = safeBox.y + safeBox.height;

            // 左上角
            cv::line(output, cv::Point(x1, y1), cv::Point(x1 + cornerLen, y1),
                     color, thick, cv::LINE_AA);
            cv::line(output, cv::Point(x1, y1), cv::Point(x1, y1 + cornerLen),
                     color, thick, cv::LINE_AA);

            // 右上角
            cv::line(output, cv::Point(x2, y1), cv::Point(x2 - cornerLen, y1),
                     color, thick, cv::LINE_AA);
            cv::line(output, cv::Point(x2, y1), cv::Point(x2, y1 + cornerLen),
                     color, thick, cv::LINE_AA);

            // 左下角
            cv::line(output, cv::Point(x1, y2), cv::Point(x1 + cornerLen, y2),
                     color, thick, cv::LINE_AA);
            cv::line(output, cv::Point(x1, y2), cv::Point(x1, y2 - cornerLen),
                     color, thick, cv::LINE_AA);

            // 右下角
            cv::line(output, cv::Point(x2, y2), cv::Point(x2 - cornerLen, y2),
                     color, thick, cv::LINE_AA);
            cv::line(output, cv::Point(x2, y2), cv::Point(x2, y2 - cornerLen),
                     color, thick, cv::LINE_AA);
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("CornerAnnotator异常: ") + e.what());
        return scene.clone();
    }
    return output;
}

// ===================== TriangleAnnotator =====================

TriangleAnnotator::TriangleAnnotator(const AnnotatorConfig& config) : config_(config) {}

cv::Mat TriangleAnnotator::annotate(const cv::Mat& scene, const Detections& detections,
                                     const std::vector<std::string>&) const {
    if (scene.empty()) return cv::Mat();
    cv::Mat output;
    try {
        output = scene.clone();
        if (detections.empty()) return output;

        for (const auto& det : detections.items) {
            cv::Rect safeBox = det.bbox & cv::Rect(0, 0, scene.cols, scene.rows);
            if (safeBox.width <= 0 || safeBox.height <= 0) continue;

            cv::Scalar color = ColorPalette::get(det.class_id);

            // 三角形底边 = bbox宽度 * 0.3
            float baseWidth = safeBox.width * 0.3f;
            // 三角形高度 = 底边 * 0.5
            float triHeight = baseWidth * 0.5f;

            // 三角形顶点指向bbox顶部中心
            int topCenterX = safeBox.x + safeBox.width / 2;
            int topY = safeBox.y;

            // 三角形三个顶点
            cv::Point top(topCenterX, topY);                                          // 顶点（指向bbox顶部中心）
            cv::Point bottomLeft(topCenterX - static_cast<int>(baseWidth / 2),
                                 topY - static_cast<int>(triHeight));
            cv::Point bottomRight(topCenterX + static_cast<int>(baseWidth / 2),
                                  topY - static_cast<int>(triHeight));

            std::vector<cv::Point> pts = {top, bottomLeft, bottomRight};
            cv::fillPoly(output, std::vector<std::vector<cv::Point>>{pts}, color, cv::LINE_AA);
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("TriangleAnnotator异常: ") + e.what());
        return scene.clone();
    }
    return output;
}

// ===================== ColorAnnotator =====================

ColorAnnotator::ColorAnnotator(float opacity) : opacity_(std::clamp(opacity, 0.0f, 1.0f)) {}

cv::Mat ColorAnnotator::annotate(const cv::Mat& scene, const Detections& detections,
                                  const std::vector<std::string>&) const {
    if (scene.empty()) return cv::Mat();
    cv::Mat output;
    try {
        output = scene.clone();
        if (detections.empty()) return output;

        for (const auto& det : detections.items) {
            cv::Rect safeBox = det.bbox & cv::Rect(0, 0, scene.cols, scene.rows);
            if (safeBox.width <= 0 || safeBox.height <= 0) continue;

            cv::Scalar color = ColorPalette::get(det.class_id);
            // 创建颜色填充层
            cv::Mat overlay = cv::Mat::zeros(scene.size(), scene.type());
            cv::rectangle(overlay, safeBox, color, cv::FILLED);
            // 半透明叠加
            cv::addWeighted(overlay, opacity_, output, 1.0, 0.0, output);
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("ColorAnnotator异常: ") + e.what());
        return scene.clone();
    }
    return output;
}

// ===================== IconAnnotator =====================

IconAnnotator::IconAnnotator(IconType type, float size_ratio)
    : type_(type), size_ratio_(size_ratio) {}

cv::Mat IconAnnotator::annotate(const cv::Mat& scene, const Detections& detections,
                                 const std::vector<std::string>&) const {
    if (scene.empty()) return cv::Mat();
    cv::Mat output;
    try {
        output = scene.clone();
        if (detections.empty()) return output;

        for (const auto& det : detections.items) {
            cv::Rect safeBox = det.bbox & cv::Rect(0, 0, scene.cols, scene.rows);
            if (safeBox.width <= 0 || safeBox.height <= 0) continue;

            cv::Scalar color = ColorPalette::get(det.class_id);
            cv::Point center(safeBox.x + safeBox.width / 2, safeBox.y + safeBox.height / 2);
            int iconSize = static_cast<int>(std::min(safeBox.width, safeBox.height) * size_ratio_);
            if (iconSize < 1) iconSize = 1;

            switch (type_) {
                case CIRCLE:
                    cv::circle(output, center, iconSize, color, cv::FILLED, cv::LINE_AA);
                    break;
                case SQUARE: {
                    cv::Rect rect(center.x - iconSize, center.y - iconSize,
                                  iconSize * 2, iconSize * 2);
                    cv::rectangle(output, rect, color, cv::FILLED, cv::LINE_AA);
                    break;
                }
                case TRIANGLE: {
                    std::vector<cv::Point> pts = {
                        cv::Point(center.x, center.y - iconSize),
                        cv::Point(center.x - iconSize, center.y + iconSize),
                        cv::Point(center.x + iconSize, center.y + iconSize)
                    };
                    cv::fillPoly(output, std::vector<std::vector<cv::Point>>{pts},
                                 color, cv::LINE_AA);
                    break;
                }
                case CROSS: {
                    int t = std::max(1, iconSize / 3);
                    cv::line(output, cv::Point(center.x - iconSize, center.y),
                             cv::Point(center.x + iconSize, center.y),
                             color, t, cv::LINE_AA);
                    cv::line(output, cv::Point(center.x, center.y - iconSize),
                             cv::Point(center.x, center.y + iconSize),
                             color, t, cv::LINE_AA);
                    break;
                }
            }
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("IconAnnotator异常: ") + e.what());
        return scene.clone();
    }
    return output;
}

// ===================== RichLabelAnnotator =====================

RichLabelAnnotator::RichLabelAnnotator(float text_scale) : text_scale_(text_scale) {}

cv::Mat RichLabelAnnotator::annotate(const cv::Mat& scene, const Detections& detections,
                                      const std::vector<std::string>& labels) const {
    if (scene.empty()) return cv::Mat();
    cv::Mat output;
    try {
        output = scene.clone();
        if (detections.empty()) return output;

        int textThickness = 1;
        int padding = 4;

        for (size_t i = 0; i < detections.size(); ++i) {
            const auto& det = detections.items[i];
            cv::Rect safeBox = det.bbox & cv::Rect(0, 0, scene.cols, scene.rows);
            if (safeBox.width <= 0 || safeBox.height <= 0) continue;

            // 背景色分级: confidence>=0.5用绿色, <0.5用红色
            cv::Scalar bgColor = (det.confidence >= 0.5f)
                                 ? cv::Scalar(0, 200, 0)    // 绿色 BGR
                                 : cv::Scalar(0, 0, 200);   // 红色 BGR
            cv::Scalar textColor = cv::Scalar(255, 255, 255); // 白色文字

            // 构建多行文本
            std::vector<std::string> lines;
            // 第一行: class_name
            std::string className;
            if (i < labels.size() && !labels[i].empty()) {
                className = labels[i];
            } else if (!det.class_name.empty()) {
                className = det.class_name;
            } else {
                className = "class_" + std::to_string(det.class_id);
            }
            lines.push_back(className);

            // 第二行: confidence
            {
                std::ostringstream ss;
                ss << std::fixed << std::setprecision(2) << det.confidence;
                lines.push_back("conf: " + ss.str());
            }

            // 第三行: tracker_id
            if (det.tracker_id >= 0) {
                lines.push_back("id: " + std::to_string(det.tracker_id));
            }

            // 计算标签位置（bbox上方）
            int lineHeight = 0;
            int maxTextWidth = 0;
            int baseline = 0;
            for (const auto& line : lines) {
                cv::Size sz = cv::getTextSize(line, cv::FONT_HERSHEY_SIMPLEX,
                                               text_scale_, textThickness, &baseline);
                lineHeight = std::max(lineHeight, sz.height);
                maxTextWidth = std::max(maxTextWidth, sz.width);
            }
            lineHeight += padding * 2;

            int labelX = safeBox.x;
            int labelY = safeBox.y - lineHeight * static_cast<int>(lines.size()) - padding;
            if (labelY < 0) labelY = safeBox.y + safeBox.height + padding;

            // 逐行绘制
            for (size_t li = 0; li < lines.size(); ++li) {
                int y = labelY + static_cast<int>(li) * lineHeight + lineHeight;
                cv::Size sz = cv::getTextSize(lines[li], cv::FONT_HERSHEY_SIMPLEX,
                                               text_scale_, textThickness, &baseline);
                cv::Rect bgRect(labelX, y - sz.height - padding,
                                sz.width + padding * 2, sz.height + padding * 2);
                // 裁剪到图像边界
                bgRect = bgRect & cv::Rect(0, 0, scene.cols, scene.rows);
                if (bgRect.width > 0 && bgRect.height > 0) {
                    cv::rectangle(output, bgRect, bgColor, cv::FILLED);
                }
                cv::putText(output, lines[li],
                            cv::Point(labelX + padding, y - padding),
                            cv::FONT_HERSHEY_SIMPLEX, text_scale_,
                            textColor, textThickness, cv::LINE_AA);
            }
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("RichLabelAnnotator异常: ") + e.what());
        return scene.clone();
    }
    return output;
}

} // namespace vpp
