// test_geometry.cpp - 几何工具函数测试
// 测试 mask↔polygon↔bbox / NMS / IoU / 面积过滤
#include "Geometry.h"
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
    cout << "=== Geometry 测试 ===" << endl;

    // 测试1: polygonToMask + maskToPolygons 往返
    {
        cout << "测试1: polygon ↔ mask 往返" << endl;
        std::vector<cv::Point> polygon = {
            {10, 10}, {100, 10}, {100, 80}, {10, 80}
        };
        cv::Mat mask = polygonToMask(polygon, 200, 200);
        ASSERT(mask.rows == 200);
        ASSERT(mask.cols == 200);

        // 验证mask内部有非零像素
        int nonzero = cv::countNonZero(mask);
        ASSERT(nonzero > 0);

        // 从mask提取多边形
        auto polys = maskToPolygons(mask);
        ASSERT(!polys.empty());

        // 提取的多边形面积应接近原始面积
        double extractedArea = cv::contourArea(polys[0]);
        ASSERT(extractedArea > 1000);
    }

    // 测试2: polygonToXYXY
    {
        cout << "测试2: polygonToXYXY" << endl;
        std::vector<cv::Point> polygon = {{15, 25}, {80, 25}, {80, 90}, {15, 90}};
        cv::Rect bbox = polygonToXYXY(polygon);
        ASSERT(bbox.x == 15);
        ASSERT(bbox.y == 25);
        ASSERT(bbox.width >= 65 && bbox.width <= 66);   // 80-15=65 或 66 (boundingRect含端点)
        ASSERT(bbox.height >= 65 && bbox.height <= 66);  // 90-25=65 或 66
    }

    // 测试3: maskToXYXY
    {
        cout << "测试3: maskToXYXY" << endl;
        cv::Mat mask = cv::Mat::zeros(200, 200, CV_8UC1);
        cv::rectangle(mask, cv::Rect(20, 30, 60, 70), cv::Scalar(255), cv::FILLED);

        auto boxes = maskToXYXY(mask);
        ASSERT(!boxes.empty());
        // 第一个框应该包含 (20,30) 到 (80,100) 的区域
        bool found = false;
        for (const auto& box : boxes) {
            if (box.x <= 20 && box.y <= 30 && box.x + box.width >= 79 && box.y + box.height >= 99) {
                found = true;
                break;
            }
        }
        ASSERT(found);
    }

    // 测试4: filterPolygonsByArea
    {
        cout << "测试4: filterPolygonsByArea" << endl;
        std::vector<std::vector<cv::Point>> polys = {
            {{0, 0}, {10, 0}, {10, 10}, {0, 10}},      // 面积=100
            {{0, 0}, {50, 0}, {50, 50}, {0, 50}},      // 面积=2500
            {{0, 0}, {5, 0}, {5, 5}, {0, 5}},           // 面积=25
        };

        auto filtered = filterPolygonsByArea(polys, 50, 5000);
        ASSERT(filtered.size() == 2);  // 100和2500在范围内
    }

    // 测试5: getPolygonCenter
    {
        cout << "测试5: getPolygonCenter" << endl;
        std::vector<cv::Point> polygon = {{0, 0}, {100, 0}, {100, 100}, {0, 100}};
        cv::Point center = getPolygonCenter(polygon);
        // 重心应在 (50, 50) 附近
        ASSERT(abs(center.x - 50) <= 5);
        ASSERT(abs(center.y - 50) <= 5);
    }

    // 测试6: boxIoUBatch
    {
        cout << "测试6: boxIoUBatch" << endl;
        std::vector<cv::Rect> boxesA = {cv::Rect(0, 0, 100, 100)};
        std::vector<cv::Rect> boxesB = {
            cv::Rect(0, 0, 100, 100),    // 完全重合 IoU=1
            cv::Rect(50, 50, 100, 100),  // 部分重合
            cv::Rect(200, 200, 50, 50)   // 不重合 IoU=0
        };

        auto iou = boxIoUBatch(boxesA, boxesB);
        ASSERT(iou.size() == 1);
        ASSERT(iou[0].size() == 3);
        ASSERT(abs(iou[0][0] - 1.0f) < 0.01f);  // 完全重合
        ASSERT(iou[0][1] > 0 && iou[0][1] < 1);  // 部分重合
        ASSERT(abs(iou[0][2] - 0.0f) < 0.01f);  // 不重合
    }

    // 测试7: nonMaxSuppression
    {
        cout << "测试7: nonMaxSuppression" << endl;
        std::vector<cv::Rect> boxes = {
            cv::Rect(10, 10, 50, 50),   // 高分
            cv::Rect(12, 12, 50, 50),   // 与第一个IoU很高
            cv::Rect(200, 200, 50, 50), // 不重合
        };
        std::vector<float> scores = {0.9f, 0.8f, 0.7f};

        auto keep = nonMaxSuppression(boxes, scores, 0.3f);
        ASSERT(keep.size() == 2);  // 保留第一个和第三个
        ASSERT(keep[0] == 0);      // 最高分
        ASSERT(keep[1] == 2);      // 不重合的
    }

    // 测试8: 空输入不崩溃
    {
        cout << "测试8: 空输入不崩溃" << endl;
        auto polys = maskToPolygons(cv::Mat());
        ASSERT(polys.empty());

        cv::Rect bbox = polygonToXYXY({});
        ASSERT(bbox.area() == 0);

        auto keep = nonMaxSuppression({}, {}, 0.5f);
        ASSERT(keep.empty());

        auto iou = boxIoUBatch({}, {});
        ASSERT(iou.empty());
    }

    cout << "\n=== 测试结果: " << tests_passed << "/" << tests_total << " passed ===" << endl;
    return (tests_passed == tests_total) ? 0 : 1;
}
