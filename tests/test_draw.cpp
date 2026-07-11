// test_draw.cpp - 绘图工具函数测试
// 测试 drawFilledRectangle / drawPolygon / drawText
#include "DrawUtils.h"
#include <iostream>

using namespace vpp;
using namespace std;

static int tests_passed = 0;
static int tests_total = 0;

#define ASSERT(cond) do { \
    tests_total++; \
    if (cond) { tests_passed++; cout << "  [PASS] " << #cond << endl; } \
    else { cout << "  [FAIL] " << #cond << endl; } \
} while(0)

int main() {
    cout << "=== DrawUtils 测试 ===" << endl;

    // 测试1: drawFilledRectangle
    {
        cout << "测试1: drawFilledRectangle" << endl;
        cv::Mat scene = cv::Mat::zeros(200, 200, CV_8UC3);
        drawFilledRectangle(scene, cv::Rect(50, 50, 100, 100), cv::Scalar(0, 255, 0));

        // 中心点应该是绿色
        cv::Vec3b pixel = scene.at<cv::Vec3b>(100, 100);
        ASSERT(pixel[1] == 255);  // G通道
        ASSERT(pixel[0] == 0);    // B通道
        ASSERT(pixel[2] == 0);    // R通道

        // 左上角应该还是黑色
        cv::Vec3b corner = scene.at<cv::Vec3b>(0, 0);
        ASSERT(corner[0] == 0 && corner[1] == 0 && corner[2] == 0);
    }

    // 测试2: drawPolygon 轮廓模式
    {
        cout << "测试2: drawPolygon 轮廓模式" << endl;
        cv::Mat scene = cv::Mat::zeros(200, 200, CV_8UC3);
        std::vector<cv::Point> polygon = {{50, 50}, {150, 50}, {150, 150}, {50, 150}};
        drawPolygon(scene, polygon, cv::Scalar(0, 0, 255), 2);

        // 检查轮廓上的点
        cv::Vec3b edge = scene.at<cv::Vec3b>(50, 50);
        ASSERT(edge[2] == 255);  // R通道（红色）

        // 检查中心（应该未填充）
        cv::Vec3b center = scene.at<cv::Vec3b>(100, 100);
        ASSERT(center[0] == 0 && center[1] == 0 && center[2] == 0);
    }

    // 测试3: drawPolygon 填充模式
    {
        cout << "测试3: drawPolygon 填充模式" << endl;
        cv::Mat scene = cv::Mat::zeros(200, 200, CV_8UC3);
        std::vector<cv::Point> polygon = {{50, 50}, {150, 50}, {150, 150}, {50, 150}};
        drawPolygon(scene, polygon, cv::Scalar(255, 0, 0), -1);  // thickness=-1 填充

        // 中心应该是蓝色
        cv::Vec3b center = scene.at<cv::Vec3b>(100, 100);
        ASSERT(center[0] == 255);  // B通道
    }

    // 测试4: drawText
    {
        cout << "测试4: drawText" << endl;
        cv::Mat scene = cv::Mat::zeros(100, 300, CV_8UC3);
        drawText(scene, "Hello World", cv::Point(10, 50),
                 cv::Scalar(255, 255, 255), cv::Scalar(0, 0, 255),
                 0.6f, 1, 5);

        // 在文字附近应该有非零像素（背景或文字）
        bool foundContent = false;
        for (int y = 30; y < 60; ++y) {
            for (int x = 5; x < 200; ++x) {
                cv::Vec3b px = scene.at<cv::Vec3b>(y, x);
                if (px[0] > 0 || px[1] > 0 || px[2] > 0) {
                    foundContent = true;
                    break;
                }
            }
            if (foundContent) break;
        }
        ASSERT(foundContent);
    }

    // 测试5: 空输入不崩溃
    {
        cout << "测试5: 空输入不崩溃" << endl;
        cv::Mat scene = cv::Mat::zeros(100, 100, CV_8UC3);

        // 空多边形
        drawPolygon(scene, {}, cv::Scalar(255, 255, 255), 2);

        // 空文字
        drawText(scene, "", cv::Point(10, 50),
                 cv::Scalar(255, 255, 255), cv::Scalar(0, 0, 255));

        // 越界矩形
        drawFilledRectangle(scene, cv::Rect(-10, -10, 5, 5), cv::Scalar(255, 255, 255));

        ASSERT(true);  // 没有崩溃就是pass
    }

    // 测试6: drawText 边界处理
    {
        cout << "测试6: drawText 边界处理" << endl;
        cv::Mat scene = cv::Mat::zeros(50, 100, CV_8UC3);
        // 文字在边缘附近，不应崩溃
        drawText(scene, "Edge Text", cv::Point(0, 10),
                 cv::Scalar(255, 255, 255), cv::Scalar(0, 0, 255),
                 0.5f, 1, 3);
        drawText(scene, "Overflow", cv::Point(80, 40),
                 cv::Scalar(255, 255, 255), cv::Scalar(0, 0, 255),
                 0.5f, 1, 3);
        ASSERT(true);
    }

    cout << "\n=== 测试结果: " << tests_passed << "/" << tests_total << " passed ===" << endl;
    return (tests_passed == tests_total) ? 0 : 1;
}
