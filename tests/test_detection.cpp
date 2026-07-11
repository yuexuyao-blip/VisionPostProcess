// test_detection.cpp - 检测数据结构单元测试 (含边界条件)
#include "Detection.h"
#include <cassert>
#include <iostream>
#include <cmath>

using namespace vpp;

static void testFromYOLO() {
    std::vector<float> boxes = {100, 100, 50, 50,  200, 200, 80, 60};
    std::vector<float> confs = {0.9f, 0.5f};
    std::vector<int> classes = {0, 1};
    Detections dets = Detections::fromYOLO(boxes, confs, classes);
    assert(dets.size() == 2);
    assert(dets.items[0].bbox.x == 75 && dets.items[0].bbox.y == 75);
    assert(dets.items[0].bbox.width == 50 && dets.items[0].bbox.height == 50);
    assert(std::abs(dets.items[0].confidence - 0.9f) < 1e-6);
    assert(dets.items[0].tracker_id == -1);
    assert(dets.items[1].bbox.x == 160 && dets.items[1].bbox.y == 170);
    std::cout << "[PASS] testFromYOLO" << std::endl;
}

static void testFromCOCO() {
    std::vector<cv::Rect> boxes = {cv::Rect(10, 20, 30, 40), cv::Rect(50, 60, 70, 80)};
    std::vector<int> cats = {2, 5};
    Detections dets = Detections::fromCOCO(boxes, cats);
    assert(dets.size() == 2);
    assert(dets.items[0].bbox == boxes[0]);
    assert(dets.items[0].class_id == 2);
    std::cout << "[PASS] testFromCOCO" << std::endl;
}

static void testChaining() {
    std::vector<float> boxes = {100, 100, 50, 50, 200, 200, 80, 60, 300, 300, 40, 40};
    std::vector<float> confs = {0.9f, 0.3f, 0.7f};
    std::vector<int> classes = {0, 1, 0};
    Detections dets = Detections::fromYOLO(boxes, confs, classes);
    // 链式调用: 先过滤置信度>=0.5 (得到det0,det2), 再过滤class=0 (还是2个)
    Detections filtered = dets.filterByConfidence(0.5f).filterByClass(0);
    assert(filtered.size() == 2);
    assert(filtered.items[0].class_id == 0);
    assert(filtered.items[0].confidence >= 0.5f);
    std::cout << "[PASS] testChaining" << std::endl;
}

static void testFilterByConfidence() {
    std::vector<float> boxes = {100, 100, 50, 50, 200, 200, 80, 60, 300, 300, 40, 40};
    std::vector<float> confs = {0.9f, 0.3f, 0.7f};
    std::vector<int> classes = {0, 1, 2};
    Detections dets = Detections::fromYOLO(boxes, confs, classes);
    Detections filtered = dets.filterByConfidence(0.5f);
    assert(filtered.size() == 2);
    std::cout << "[PASS] testFilterByConfidence" << std::endl;
}

static void testFilterByClass() {
    std::vector<float> boxes = {100, 100, 50, 50, 200, 200, 80, 60, 300, 300, 40, 40};
    std::vector<float> confs = {0.9f, 0.8f, 0.7f};
    std::vector<int> classes = {0, 1, 0};
    Detections dets = Detections::fromYOLO(boxes, confs, classes);
    Detections filtered = dets.filterByClass(0);
    assert(filtered.size() == 2);
    std::cout << "[PASS] testFilterByClass" << std::endl;
}

static void testSortByConfidence() {
    std::vector<float> boxes = {100, 100, 50, 50, 200, 200, 80, 60, 300, 300, 40, 40};
    std::vector<float> confs = {0.5f, 0.9f, 0.3f};
    std::vector<int> classes = {0, 1, 2};
    Detections dets = Detections::fromYOLO(boxes, confs, classes);
    dets.sortByConfidence(true);
    assert(dets.items[0].confidence >= dets.items[1].confidence);
    assert(dets.items[1].confidence >= dets.items[2].confidence);
    dets.sortByConfidence(false);
    assert(dets.items[0].confidence <= dets.items[1].confidence);
    std::cout << "[PASS] testSortByConfidence" << std::endl;
}

static void testGetters() {
    std::vector<float> boxes = {100, 100, 50, 50, 200, 200, 80, 60};
    std::vector<float> confs = {0.9f, 0.5f};
    std::vector<int> classes = {0, 1};
    Detections dets = Detections::fromYOLO(boxes, confs, classes);
    assert(dets.getBoxes().size() == 2);
    assert(dets.getConfidences().size() == 2);
    assert(dets.getClassIds().size() == 2);
    std::cout << "[PASS] testGetters" << std::endl;
}

static void testEmpty() {
    Detections dets;
    assert(dets.empty());
    dets.add(Detection{});
    assert(dets.size() == 1);
    dets.clear();
    assert(dets.empty());
    std::cout << "[PASS] testEmpty" << std::endl;
}

static void testClipToImage() {
    Detection det;
    det.bbox = cv::Rect(-10, -10, 100, 100);
    det.clipToImage(cv::Size(50, 50));
    assert(det.bbox.x == 0);
    assert(det.bbox.y == 0);
    assert(det.bbox.width == 50);
    assert(det.bbox.height == 50);

    // 完全在图像外的bbox
    det.bbox = cv::Rect(100, 100, 50, 50);
    det.clipToImage(cv::Size(50, 50));
    assert(det.bbox.width == 0 || det.bbox.height == 0);

    std::cout << "[PASS] testClipToImage" << std::endl;
}

static void testIndexOperator() {
    Detections dets;
    Detection d1, d2;
    d1.class_id = 10;
    d2.class_id = 20;
    dets.add(std::move(d1));
    dets.add(std::move(d2));
    assert(dets[0].class_id == 10);
    assert(dets[1].class_id == 20);
    std::cout << "[PASS] testIndexOperator" << std::endl;
}

static void testEmptyInput() {
    // 空输入不应崩溃
    std::vector<float> empty_boxes;
    std::vector<float> empty_confs;
    std::vector<int> empty_classes;
    Detections dets = Detections::fromYOLO(empty_boxes, empty_confs, empty_classes);
    assert(dets.empty());

    // 大小不是4的倍数
    std::vector<float> bad_boxes = {1, 2, 3};
    dets = Detections::fromYOLO(bad_boxes, empty_confs, empty_classes);
    assert(dets.empty());
    std::cout << "[PASS] testEmptyInput" << std::endl;
}

int main() {
    testFromYOLO();
    testFromCOCO();
    testChaining();
    testFilterByConfidence();
    testFilterByClass();
    testSortByConfidence();
    testGetters();
    testEmpty();
    testClipToImage();
    testIndexOperator();
    testEmptyInput();
    std::cout << "\nAll Detection tests passed!" << std::endl;
    return 0;
}
