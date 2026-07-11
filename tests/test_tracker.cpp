// test_tracker.cpp - 跟踪器单元测试 (含边界条件)
#include "Tracker.h"
#include <cassert>
#include <iostream>
#include <cmath>

using namespace vpp;

static void testSingleTracking() {
    IoUTracker tracker(0.5f, 30);
    Detections frame1;
    Detection d1;
    d1.bbox = cv::Rect(100, 100, 50, 50);
    d1.confidence = 0.9f;
    d1.class_id = 0;
    frame1.add(d1);
    tracker.update(frame1);
    assert(frame1.items[0].tracker_id == 0);
    assert(tracker.getActiveCount() == 1);

    Detections frame2;
    Detection d2;
    d2.bbox = cv::Rect(105, 105, 50, 50);
    d2.confidence = 0.85f;
    d2.class_id = 0;
    frame2.add(d2);
    tracker.update(frame2);
    assert(frame2.items[0].tracker_id == 0);
    std::cout << "[PASS] testSingleTracking" << std::endl;
}

static void testMultipleTracking() {
    IoUTracker tracker(0.3f, 30);  // lower threshold for 50x50 boxes
    Detections frame1;
    Detection d1, d2;
    d1.bbox = cv::Rect(100, 100, 50, 50);
    d1.confidence = 0.9f;
    d1.class_id = 0;
    d2.bbox = cv::Rect(300, 300, 50, 50);
    d2.confidence = 0.8f;
    d2.class_id = 1;
    frame1.add(d1);
    frame1.add(d2);
    tracker.update(frame1);
    assert(frame1.items[0].tracker_id == 0);
    assert(frame1.items[1].tracker_id == 1);

    Detections frame2;
    Detection d3, d4;
    d3.bbox = cv::Rect(105, 105, 50, 50);  // smaller shift for higher IoU
    d3.confidence = 0.85f;
    d3.class_id = 0;
    d4.bbox = cv::Rect(305, 305, 50, 50);
    d4.confidence = 0.75f;
    d4.class_id = 1;
    frame2.add(d3);
    frame2.add(d4);
    tracker.update(frame2);
    assert(frame2.items[0].tracker_id == 0);
    assert(frame2.items[1].tracker_id == 1);
    std::cout << "[PASS] testMultipleTracking" << std::endl;
}

static void testNewTrackCreation() {
    IoUTracker tracker(0.5f, 30);
    Detections frame1;
    Detection d1;
    d1.bbox = cv::Rect(100, 100, 50, 50);
    d1.confidence = 0.9f;
    d1.class_id = 0;
    frame1.add(d1);
    tracker.update(frame1);
    assert(frame1.items[0].tracker_id == 0);

    Detections frame2;
    Detection d2;
    d2.bbox = cv::Rect(500, 500, 50, 50);
    d2.confidence = 0.8f;
    d2.class_id = 1;
    frame2.add(d2);
    tracker.update(frame2);
    assert(frame2.items[0].tracker_id == 1);
    std::cout << "[PASS] testNewTrackCreation" << std::endl;
}

static void testLostTrackCleanup() {
    IoUTracker tracker(0.5f, 3);
    Detections frame1;
    Detection d1;
    d1.bbox = cv::Rect(100, 100, 50, 50);
    d1.confidence = 0.9f;
    d1.class_id = 0;
    frame1.add(d1);
    tracker.update(frame1);
    assert(tracker.getActiveCount() == 1);

    for (int i = 0; i < 4; ++i) {
        Detections empty;
        tracker.update(empty);
    }
    assert(tracker.getActiveCount() == 0);
    std::cout << "[PASS] testLostTrackCleanup" << std::endl;
}

static void testIoUCalculation() {
    // Test via observable behavior (calculateIoU is private)
    IoUTracker tracker(0.5f, 30);

    // Identical boxes should match (IoU=1.0)
    Detections f1;
    Detection d1;
    d1.bbox = cv::Rect(100, 100, 50, 50);
    d1.confidence = 0.9f;
    d1.class_id = 0;
    f1.add(d1);
    tracker.update(f1);

    // Same box -> same ID (matched)
    Detections f2;
    Detection d2;
    d2.bbox = cv::Rect(100, 100, 50, 50); // identical
    d2.confidence = 0.9f;
    d2.class_id = 0;
    f2.add(d2);
    tracker.update(f2);
    assert(f2.items[0].tracker_id == 0); // matched, same ID

    // No overlap -> new ID
    Detections f3;
    Detection d3;
    d3.bbox = cv::Rect(500, 500, 50, 50); // far away, no overlap
    d3.confidence = 0.9f;
    d3.class_id = 0;
    f3.add(d3);
    tracker.update(f3);
    assert(f3.items[0].tracker_id == 1); // new ID

    std::cout << "[PASS] testIoUCalculation" << std::endl;
}

static void testEmptyDetections() {
    IoUTracker tracker(0.5f, 30);
    Detections empty;
    tracker.update(empty);
    assert(tracker.getActiveCount() == 0);
    std::cout << "[PASS] testEmptyDetections" << std::endl;
}

static void testITrackerInterface() {
    // 多态: 通过基类指针调用
    std::unique_ptr<ITracker> tracker = std::make_unique<IoUTracker>(0.3f, 30);
    Detections dets;
    Detection d;
    d.bbox = cv::Rect(100, 100, 50, 50);
    d.confidence = 0.9f;
    dets.add(d);
    tracker->update(dets);
    assert(tracker->getActiveCount() == 1);
    assert(dets.items[0].tracker_id == 0);
    std::cout << "[PASS] testITrackerInterface" << std::endl;
}

// ===================== ByteTrack 测试 =====================

static void testByteTrackSingleObject() {
    // 单目标连续3帧，tracker_id保持一致
    ByteTrack tracker(0.6f, 0.2f, 0.3f, 30);

    // Frame 1
    Detections f1;
    Detection d1;
    d1.bbox = cv::Rect(100, 100, 50, 50);
    d1.confidence = 0.9f;
    d1.class_id = 0;
    f1.add(d1);
    tracker.update(f1);
    assert(f1.items[0].tracker_id == 0);
    assert(tracker.getActiveCount() == 1);

    // Frame 2 (slight shift)
    Detections f2;
    Detection d2;
    d2.bbox = cv::Rect(102, 102, 50, 50);
    d2.confidence = 0.85f;
    d2.class_id = 0;
    f2.add(d2);
    tracker.update(f2);
    assert(f2.items[0].tracker_id == 0);
    assert(tracker.getActiveCount() == 1);

    // Frame 3 (slight shift)
    Detections f3;
    Detection d3;
    d3.bbox = cv::Rect(104, 104, 50, 50);
    d3.confidence = 0.8f;
    d3.class_id = 0;
    f3.add(d3);
    tracker.update(f3);
    assert(f3.items[0].tracker_id == 0);
    assert(tracker.getActiveCount() == 1);

    std::cout << "[PASS] testByteTrackSingleObject" << std::endl;
}

static void testByteTrackMultiObject() {
    // 两个目标不重叠，各自有独立ID
    ByteTrack tracker(0.6f, 0.2f, 0.3f, 30);

    Detections f1;
    Detection d1, d2;
    d1.bbox = cv::Rect(100, 100, 50, 50);
    d1.confidence = 0.9f;
    d1.class_id = 0;
    d2.bbox = cv::Rect(300, 300, 50, 50);
    d2.confidence = 0.85f;
    d2.class_id = 1;
    f1.add(d1);
    f1.add(d2);
    tracker.update(f1);
    assert(f1.items[0].tracker_id == 0);
    assert(f1.items[1].tracker_id == 1);
    assert(tracker.getActiveCount() == 2);

    // Frame 2: both objects move slightly
    Detections f2;
    Detection d3, d4;
    d3.bbox = cv::Rect(102, 102, 50, 50);
    d3.confidence = 0.88f;
    d3.class_id = 0;
    d4.bbox = cv::Rect(302, 302, 50, 50);
    d4.confidence = 0.82f;
    d4.class_id = 1;
    f2.add(d3);
    f2.add(d4);
    tracker.update(f2);
    assert(f2.items[0].tracker_id == 0);
    assert(f2.items[1].tracker_id == 1);
    assert(tracker.getActiveCount() == 2);

    std::cout << "[PASS] testByteTrackMultiObject" << std::endl;
}

static void testByteTrackObjectDisappear() {
    // 目标消失后lost_count递增，超过max_lost清理
    ByteTrack tracker(0.6f, 0.2f, 0.3f, 3);

    Detections f1;
    Detection d1;
    d1.bbox = cv::Rect(100, 100, 50, 50);
    d1.confidence = 0.9f;
    d1.class_id = 0;
    f1.add(d1);
    tracker.update(f1);
    assert(tracker.getActiveCount() == 1);

    // Frame 2: object disappears -> lost_count becomes 1, not active
    Detections empty;
    tracker.update(empty);
    assert(tracker.getActiveCount() == 0);

    // Frame 3: lost_count = 2
    tracker.update(empty);
    assert(tracker.getActiveCount() == 0);

    // Frame 4: lost_count = 3 (still <= max_lost=3, not deleted yet)
    tracker.update(empty);
    assert(tracker.getActiveCount() == 0);

    // Frame 5: lost_count = 4 > max_lost=3 -> track deleted
    tracker.update(empty);
    assert(tracker.getActiveCount() == 0);

    std::cout << "[PASS] testByteTrackObjectDisappear" << std::endl;
}

static void testByteTrackLowConfidenceMatch() {
    // 低置信度检测参与二阶段匹配
    // high_thresh=0.6, low_thresh=0.2
    ByteTrack tracker(0.6f, 0.2f, 0.3f, 30);

    // Frame 1: create a track with high-confidence detection
    Detections f1;
    Detection d1;
    d1.bbox = cv::Rect(100, 100, 50, 50);
    d1.confidence = 0.9f;
    d1.class_id = 0;
    f1.add(d1);
    tracker.update(f1);
    assert(f1.items[0].tracker_id == 0);
    assert(tracker.getActiveCount() == 1);

    // Frame 2: same location but low confidence (0.4, below high_thresh 0.6)
    // This should match in the second stage (low-score matching)
    Detections f2;
    Detection d2;
    d2.bbox = cv::Rect(100, 100, 50, 50);
    d2.confidence = 0.4f;  // low confidence
    d2.class_id = 0;
    f2.add(d2);
    tracker.update(f2);
    // Should be matched to existing track 0 (not create new track)
    assert(f2.items[0].tracker_id == 0);
    assert(tracker.getActiveCount() == 1);

    std::cout << "[PASS] testByteTrackLowConfidenceMatch" << std::endl;
}

static void testByteTrackEmptyDetections() {
    // 空Detections不崩溃，所有track lost_count++
    ByteTrack tracker(0.6f, 0.2f, 0.3f, 30);

    // First create a track
    Detections f1;
    Detection d1;
    d1.bbox = cv::Rect(100, 100, 50, 50);
    d1.confidence = 0.9f;
    d1.class_id = 0;
    f1.add(d1);
    tracker.update(f1);
    assert(tracker.getActiveCount() == 1);

    // Empty detections - should not crash
    Detections empty;
    tracker.update(empty);
    assert(tracker.getActiveCount() == 0);  // track is lost

    // Empty from the start (no tracks yet)
    ByteTrack tracker2(0.6f, 0.2f, 0.3f, 30);
    Detections empty2;
    tracker2.update(empty2);
    assert(tracker2.getActiveCount() == 0);

    std::cout << "[PASS] testByteTrackEmptyDetections" << std::endl;
}

static void testByteTrackNewObject() {
    // 新目标出现分配新ID
    ByteTrack tracker(0.6f, 0.2f, 0.3f, 30);

    Detections f1;
    Detection d1;
    d1.bbox = cv::Rect(100, 100, 50, 50);
    d1.confidence = 0.9f;
    d1.class_id = 0;
    f1.add(d1);
    tracker.update(f1);
    assert(f1.items[0].tracker_id == 0);

    // New object appears far away
    Detections f2;
    Detection d2;
    d2.bbox = cv::Rect(500, 500, 50, 50);
    d2.confidence = 0.85f;
    d2.class_id = 1;
    f2.add(d2);
    tracker.update(f2);
    assert(f2.items[0].tracker_id == 1);  // new ID

    // Another new object
    Detections f3;
    Detection d3;
    d3.bbox = cv::Rect(700, 700, 50, 50);
    d3.confidence = 0.8f;
    d3.class_id = 2;
    f3.add(d3);
    tracker.update(f3);
    assert(f3.items[0].tracker_id == 2);  // another new ID

    std::cout << "[PASS] testByteTrackNewObject" << std::endl;
}

static void testByteTrackGetActiveCount() {
    // 活跃数正确
    ByteTrack tracker(0.6f, 0.2f, 0.3f, 30);

    // Initially no tracks
    assert(tracker.getActiveCount() == 0);

    // Add 2 objects
    Detections f1;
    Detection d1, d2;
    d1.bbox = cv::Rect(100, 100, 50, 50);
    d1.confidence = 0.9f;
    d1.class_id = 0;
    d2.bbox = cv::Rect(300, 300, 50, 50);
    d2.confidence = 0.85f;
    d2.class_id = 1;
    f1.add(d1);
    f1.add(d2);
    tracker.update(f1);
    assert(tracker.getActiveCount() == 2);

    // Both objects continue -> still 2 active
    Detections f2;
    Detection d3, d4;
    d3.bbox = cv::Rect(102, 102, 50, 50);
    d3.confidence = 0.88f;
    d3.class_id = 0;
    d4.bbox = cv::Rect(302, 302, 50, 50);
    d4.confidence = 0.82f;
    d4.class_id = 1;
    f2.add(d3);
    f2.add(d4);
    tracker.update(f2);
    assert(tracker.getActiveCount() == 2);

    // One object disappears -> only 1 active
    Detections f3;
    Detection d5;
    d5.bbox = cv::Rect(104, 104, 50, 50);
    d5.confidence = 0.85f;
    d5.class_id = 0;
    f3.add(d5);
    tracker.update(f3);
    assert(tracker.getActiveCount() == 1);

    std::cout << "[PASS] testByteTrackGetActiveCount" << std::endl;
}

int main() {
    testSingleTracking();
    testMultipleTracking();
    testNewTrackCreation();
    testLostTrackCleanup();
    testIoUCalculation();
    testEmptyDetections();
    testITrackerInterface();

    // ByteTrack tests
    testByteTrackSingleObject();
    testByteTrackMultiObject();
    testByteTrackObjectDisappear();
    testByteTrackLowConfidenceMatch();
    testByteTrackEmptyDetections();
    testByteTrackNewObject();
    testByteTrackGetActiveCount();

    std::cout << "\nAll Tracker tests passed!" << std::endl;
    return 0;
}
