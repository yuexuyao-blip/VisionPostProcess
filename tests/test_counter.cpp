// test_counter.cpp - 计数器单元测试 (含边界条件)
#include "Counter.h"
#include <cassert>
#include <iostream>

using namespace vpp;

static void testLineZoneCrossing() {
    LineZone line(cv::Point(100, 200), cv::Point(300, 200));
    Detections frame1;
    Detection d1;
    d1.bbox = cv::Rect(190, 180, 20, 20);
    d1.tracker_id = 0;
    d1.class_id = 0;
    d1.confidence = 0.9f;
    frame1.add(d1);
    line.trigger(frame1);

    Detections frame2;
    Detection d2;
    d2.bbox = cv::Rect(190, 220, 20, 20);
    d2.tracker_id = 0;
    d2.class_id = 0;
    d2.confidence = 0.9f;
    frame2.add(d2);
    auto result = line.trigger(frame2);
    assert(result.in_count + result.out_count >= 1);
    std::cout << "[PASS] testLineZoneCrossing" << std::endl;
}

static void testLineZoneNoCrossing() {
    LineZone line(cv::Point(100, 200), cv::Point(300, 200));
    Detections frame1;
    Detection d1;
    d1.bbox = cv::Rect(190, 100, 20, 20);
    d1.tracker_id = 0;
    frame1.add(d1);
    line.trigger(frame1);

    Detections frame2;
    Detection d2;
    d2.bbox = cv::Rect(190, 120, 20, 20);
    d2.tracker_id = 0;
    frame2.add(d2);
    auto result = line.trigger(frame2);
    assert(result.in_count == 0 && result.out_count == 0);
    std::cout << "[PASS] testLineZoneNoCrossing" << std::endl;
}

static void testLineZoneAnnotate() {
    LineZone line(cv::Point(100, 200), cv::Point(300, 200));
    cv::Mat scene(400, 400, CV_8UC3, cv::Scalar(0));
    cv::Mat result = line.annotate(scene);
    assert(result.rows == 400 && result.cols == 400);
    // 空图像不崩溃
    cv::Mat empty = line.annotate(cv::Mat());
    assert(empty.empty());
    std::cout << "[PASS] testLineZoneAnnotate" << std::endl;
}

static void testPolygonZoneInside() {
    std::vector<cv::Point> polygon = {{200, 50}, {100, 300}, {300, 300}};
    PolygonZone zone(polygon);
    Detections dets;
    Detection d1;
    d1.bbox = cv::Rect(195, 195, 10, 10);
    d1.tracker_id = 0;
    dets.add(d1);
    Detection d2;
    d2.bbox = cv::Rect(50, 50, 10, 10);
    d2.tracker_id = 1;
    dets.add(d2);
    auto result = zone.trigger(dets);
    assert(result.count == 1);
    assert(result.inside_ids[0] == 0);
    std::cout << "[PASS] testPolygonZoneInside" << std::endl;
}

static void testPolygonZoneEmpty() {
    std::vector<cv::Point> polygon = {{100, 100}, {200, 100}, {200, 200}, {100, 200}};
    PolygonZone zone(polygon);
    auto result = zone.trigger(Detections());
    assert(result.count == 0);
    std::cout << "[PASS] testPolygonZoneEmpty" << std::endl;
}

static void testZoneManager() {
    ZoneManager manager;
    manager.addZone("Zone1", {{100, 100}, {200, 100}, {200, 200}, {100, 200}});
    manager.addZone("Zone2", {{250, 250}, {350, 250}, {350, 350}, {250, 350}});
    Detections dets;
    Detection d1;
    d1.bbox = cv::Rect(145, 145, 10, 10);
    d1.tracker_id = 0;
    dets.add(d1);
    Detection d2;
    d2.bbox = cv::Rect(295, 295, 10, 10);
    d2.tracker_id = 1;
    dets.add(d2);
    Detection d3;
    d3.bbox = cv::Rect(50, 50, 10, 10);
    d3.tracker_id = 2;
    dets.add(d3);
    auto statuses = manager.trigger(dets);
    assert(statuses.size() == 2);
    assert(statuses[0].name == "Zone1" && statuses[0].count == 1);
    assert(statuses[1].name == "Zone2" && statuses[1].count == 1);
    manager.removeAll();
    assert(manager.trigger(dets).empty());
    std::cout << "[PASS] testZoneManager" << std::endl;
}

static void testICounterInterface() {
    // 多态: 通过基类指针调用
    std::unique_ptr<ICounter> counter = std::make_unique<LineZone>(cv::Point(0, 100), cv::Point(200, 100));
    assert(counter->getCount() == 0);
    cv::Mat scene(200, 200, CV_8UC3, cv::Scalar(0));
    cv::Mat result = counter->annotate(scene);
    assert(result.rows == 200);

    counter = std::make_unique<PolygonZone>(std::vector<cv::Point>{{50, 50}, {150, 50}, {150, 150}, {50, 150}});
    assert(counter->getCount() == 0);
    result = counter->annotate(scene);
    assert(result.rows == 200);

    std::cout << "[PASS] testICounterInterface" << std::endl;
}

int main() {
    testLineZoneCrossing();
    testLineZoneNoCrossing();
    testLineZoneAnnotate();
    testPolygonZoneInside();
    testPolygonZoneEmpty();
    testZoneManager();
    testICounterInterface();
    std::cout << "\nAll Counter tests passed!" << std::endl;
    return 0;
}
