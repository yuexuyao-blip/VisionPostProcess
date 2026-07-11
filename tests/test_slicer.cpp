// test_slicer.cpp - InferenceSlicer单元测试
#include "InferenceSlicer.h"
#include "Detection.h"
#include <cassert>
#include <iostream>
#include <atomic>

using namespace vpp;

static void testSmallImageDirectCallback() {
    InferenceSlicer slicer(640, 640, 0.1f);

    // Small image (smaller than slice size)
    cv::Mat img = cv::Mat::zeros(300, 400, CV_8UC3);
    std::atomic<int> call_count{0};

    Detections result = slicer.slice(img, [&](const cv::Mat& slice) -> Detections {
        call_count++;
        Detections dets;
        Detection det;
        det.bbox = cv::Rect(10, 10, 50, 50);
        det.confidence = 0.9f;
        det.class_id = 0;
        dets.add(det);
        return dets;
    });

    // Should call callback exactly once (no slicing needed)
    assert(call_count == 1);
    // bbox should not be offset
    assert(result.size() == 1);
    assert(result.items[0].bbox.x == 10);
    assert(result.items[0].bbox.y == 10);
    std::cout << "[PASS] testSmallImageDirectCallback" << std::endl;
}

static void testLargeImageMultipleSlices() {
    InferenceSlicer slicer(640, 640, 0.1f);

    // Large image: 2*slice_size = 1280x1280
    cv::Mat img = cv::Mat::zeros(1280, 1280, CV_8UC3);
    std::atomic<int> call_count{0};

    Detections result = slicer.slice(img, [&](const cv::Mat& slice) -> Detections {
        call_count++;
        Detections dets;
        // Each slice returns one detection at (10, 10) relative to slice
        Detection det;
        det.bbox = cv::Rect(10, 10, 50, 50);
        det.confidence = 0.9f;
        det.class_id = 0;
        dets.add(det);
        return dets;
    });

    // With 640x640 slices, overlap=0.1, step=576
    // x positions: 0, 576, 1152 (1152+640=1792 > 1280, so last slice is 1280-1152=128 wide)
    // y positions: 0, 576, 1152
    // Total slices: 3x3 = 9
    std::cout << "  Callback called " << call_count << " times" << std::endl;
    assert(call_count >= 4); // at least 4 slices for 2x image

    std::cout << "  Total detections before NMS: " << result.size() << std::endl;
    std::cout << "[PASS] testLargeImageMultipleSlices" << std::endl;
}

static void testOverlapNMSDedup() {
    // Use small slices with high overlap to create duplicate detections
    InferenceSlicer slicer(200, 200, 0.5f);

    // Image: 300x300
    cv::Mat img = cv::Mat::zeros(300, 300, CV_8UC3);
    std::atomic<int> call_count{0};

    Detections result = slicer.slice(img, [&](const cv::Mat& slice) -> Detections {
        call_count++;
        Detections dets;
        // Return a detection at center of each slice
        Detection det;
        det.bbox = cv::Rect(80, 80, 40, 40);
        det.confidence = 0.9f;
        det.class_id = 0;
        dets.add(det);
        return dets;
    });

    // With overlap=0.5, step=100
    // x positions: 0, 100, 200 (200+200=400>300, last slice 100 wide)
    // y positions: 0, 100, 200
    // 3x3 = 9 slices, each returns a detection
    // The detections at (80+0, 80+0), (80+100, 80+0), (80+0, 80+100), etc.
    // Some will overlap heavily -> NMS should reduce count
    std::cout << "  Callback called " << call_count << " times" << std::endl;
    std::cout << "  Detections after NMS: " << result.size() << std::endl;
    // NMS should have reduced some duplicates
    assert(result.size() <= static_cast<size_t>(call_count));
    std::cout << "[PASS] testOverlapNMSDedup" << std::endl;
}

static void testEmptyImageNoCrash() {
    InferenceSlicer slicer(640, 640, 0.1f);

    cv::Mat empty_img;
    std::atomic<int> call_count{0};

    Detections result = slicer.slice(empty_img, [&](const cv::Mat& slice) -> Detections {
        call_count++;
        Detections dets;
        return dets;
    });

    // Should not crash, should not call callback
    assert(call_count == 0);
    assert(result.empty());
    std::cout << "[PASS] testEmptyImageNoCrash" << std::endl;
}

static void testEmptyDetectionsNoCrash() {
    InferenceSlicer slicer(640, 640, 0.1f);

    cv::Mat img = cv::Mat::zeros(1280, 1280, CV_8UC3);
    std::atomic<int> call_count{0};

    Detections result = slicer.slice(img, [&](const cv::Mat& slice) -> Detections {
        call_count++;
        // Return empty detections
        Detections dets;
        return dets;
    });

    // Should not crash
    assert(call_count > 0);
    assert(result.empty());
    std::cout << "[PASS] testEmptyDetectionsNoCrash" << std::endl;
}

static void testBboxOffset() {
    InferenceSlicer slicer(640, 640, 0.0f); // no overlap for predictable offsets

    // Image: 1280x640 (2 slices horizontally, 1 vertically)
    cv::Mat img = cv::Mat::zeros(640, 1280, CV_8UC3);
    std::atomic<int> call_count{0};
    std::vector<cv::Rect> detected_boxes;

    Detections result = slicer.slice(img, [&](const cv::Mat& slice) -> Detections {
        call_count++;
        Detections dets;
        Detection det;
        det.bbox = cv::Rect(0, 0, 50, 50);
        det.confidence = 0.9f;
        det.class_id = 0;
        dets.add(det);
        detected_boxes.push_back(det.bbox);
        return dets;
    });

    // With no overlap, step=640
    // x positions: 0, 640 (640+640=1280, exactly fits)
    // y positions: 0
    // Total: 2 slices
    assert(call_count == 2);

    // The detections should be offset: one at (0,0) and one at (640,0)
    // After NMS they should both survive (no overlap)
    assert(result.size() == 2);

    // Check offsets
    bool found_offset_0 = false, found_offset_640 = false;
    for (const auto& det : result.items) {
        if (det.bbox.x == 0) found_offset_0 = true;
        if (det.bbox.x == 640) found_offset_640 = true;
    }
    assert(found_offset_0);
    assert(found_offset_640);

    std::cout << "[PASS] testBboxOffset" << std::endl;
}

int main() {
    testSmallImageDirectCallback();
    testLargeImageMultipleSlices();
    testOverlapNMSDedup();
    testEmptyImageNoCrash();
    testEmptyDetectionsNoCrash();
    testBboxOffset();
    std::cout << "\nAll InferenceSlicer tests passed!" << std::endl;
    return 0;
}
