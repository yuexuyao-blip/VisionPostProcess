// DrawUtils.cpp - 底层绘图工具实现
// 所有函数均有try-catch保护，空输入不会崩溃
#include "DrawUtils.h"
#include "Logger.h"

namespace vpp {

// 画填充矩形（对标 sv.draw_filled_rectangle）
void drawFilledRectangle(cv::Mat& scene, const cv::Rect& rect, const cv::Scalar& color) {
    try {
        if (scene.empty()) return;
        cv::Rect safeRect = rect & cv::Rect(0, 0, scene.cols, scene.rows);
        if (safeRect.width <= 0 || safeRect.height <= 0) return;
        cv::rectangle(scene, safeRect, color, cv::FILLED);
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("drawFilledRectangle异常: ") + e.what());
    }
}

// 画多边形（对标 sv.draw_polygon）
// thickness < 0 时填充，否则画轮廓
void drawPolygon(cv::Mat& scene, const std::vector<cv::Point>& polygon,
                 const cv::Scalar& color, int thickness) {
    try {
        if (scene.empty() || polygon.size() < 2) return;
        std::vector<std::vector<cv::Point>> polys = {polygon};
        if (thickness < 0) {
            cv::fillPoly(scene, polys, color);
        } else {
            cv::polylines(scene, polys, true, color, thickness, cv::LINE_AA);
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("drawPolygon异常: ") + e.what());
    }
}

// 画文字（对标 sv.draw_text）
// 带背景框的文字绘制，支持自定义颜色、大小、边距
void drawText(cv::Mat& scene, const std::string& text, const cv::Point& origin,
              const cv::Scalar& text_color, const cv::Scalar& bg_color,
              float text_scale, int text_thickness, int padding) {
    try {
        if (scene.empty() || text.empty()) return;

        int baseline = 0;
        cv::Size textSize = cv::getTextSize(text, cv::FONT_HERSHEY_SIMPLEX,
                                            text_scale, text_thickness, &baseline);

        // 计算背景框位置
        cv::Point bgTL(origin.x, origin.y - textSize.height - padding);
        cv::Point bgBR(origin.x + textSize.width + padding * 2,
                       origin.y + padding);

        // 边界检查
        bgTL.x = std::max(0, bgTL.x);
        bgTL.y = std::max(0, bgTL.y);
        bgBR.x = std::min(scene.cols, bgBR.x);
        bgBR.y = std::min(scene.rows, bgBR.y);

        cv::Rect bgRect(bgTL, bgBR);
        if (bgRect.width > 0 && bgRect.height > 0) {
            cv::rectangle(scene, bgRect, bg_color, cv::FILLED);
        }

        // 绘制文字
        cv::Point textOrg(origin.x + padding, origin.y - padding);
        cv::putText(scene, text, textOrg, cv::FONT_HERSHEY_SIMPLEX,
                    text_scale, text_color, text_thickness, cv::LINE_AA);
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("drawText异常: ") + e.what());
    }
}

} // namespace vpp
