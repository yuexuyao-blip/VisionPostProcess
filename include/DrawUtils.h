// DrawUtils.h - 底层绘图工具函数
// 对标 roboflow Supervision 的底层绘图函数
// 提供填充矩形、多边形绘制、带背景文字绘制
#pragma once
#include <opencv2/opencv.hpp>
#include <string>
#include <vector>

namespace vpp {

// 画填充矩形（对标 sv.draw_filled_rectangle）
void drawFilledRectangle(cv::Mat& scene, const cv::Rect& rect, const cv::Scalar& color);

// 画多边形（对标 sv.draw_polygon）
// thickness < 0 时填充，否则画轮廓
void drawPolygon(cv::Mat& scene, const std::vector<cv::Point>& polygon,
                 const cv::Scalar& color, int thickness = 2);

// 画文字（对标 sv.draw_text）
// 带背景框的文字绘制，支持自定义颜色、大小、边距
void drawText(cv::Mat& scene, const std::string& text, const cv::Point& origin,
              const cv::Scalar& text_color, const cv::Scalar& bg_color,
              float text_scale = 0.5f, int text_thickness = 1, int padding = 5);

} // namespace vpp
