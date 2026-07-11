// test_smoother.cpp - DetectionsSmoother单元测试
#include "DetectionsSmoother.h"
#include "Detection.h"
#include <cassert>
#include <iostream>
#include <cmath>

using namespace vpp;

static Detection makeDet(int x, int y, int w, int h, float conf, int tracker_id) {
    Detection det;
    det.bbox = cv::Rect(x, y, w, h);
    det.confidence = conf;
    det.class_id = 0;
    det.tracker_id = tracker_id;
    det.class_name = "test";
    return det;
}

static void testFirstFrameNoOutput() {
    DetectionsSmoother smoother(3, 0.6f);
    Detections dets;
    dets.add(makeDet(100, 100, 50, 50, 0.9f, 1));
    Detections result = smoother.smooth(dets);
    // 首帧 hits=1 < min_hits=3，不输出
    assert(result.empty());
    std::cout << "[PASS] testFirstFrameNoOutput" << std::endl;
}

static void testAfterThreeFramesOutput() {
    DetectionsSmoother smoother(3, 0.6f);
    // Frame 1: first appearance, hits=1, no output
    {
        Detections dets;
        dets.add(makeDet(100, 100, 50, 50, 0.9f, 1));
        Detections result = smoother.smooth(dets);
        assert(result.empty());
    }
    // Frame 2: hits=2, still < 3, no output
    {
        Detections dets;
        dets.add(makeDet(100, 100, 50, 50, 0.9f, 1));
        Detections result = smoother.smooth(dets);
        assert(result.empty());
    }
    // Frame 3: hits=3 >= min_hits, should output
    {
        Detections dets;
        dets.add(makeDet(100, 100, 50, 50, 0.9f, 1));
        Detections result = smoother.smooth(dets);
        assert(result.size() == 1);
    }
    std::cout << "[PASS] testAfterThreeFramesOutput" << std::endl;
}

static void testEMASmoothing() {
    // alpha=0.6: new_bbox = 0.6 * det_bbox + 0.4 * history_bbox
    // min_hits=1: first appearance doesn't output (rule), but second frame (hits=2 >= 1) outputs
    DetectionsSmoother smoother(1, 0.6f);

    // Frame 1: first appearance, hits=1, NO output (first-appearance rule)
    {
        Detections dets;
        dets.add(makeDet(0, 0, 50, 50, 0.9f, 1));
        Detections result = smoother.smooth(dets);
        assert(result.empty());
    }

    // Frame 2: hits=2 >= min_hits=1, output with EMA
    // history bbox = (0,0,50,50), det bbox = (100,100,50,50)
    // EMA: new_x = 0.6*100 + 0.4*0 = 60, new_y = 0.6*100 + 0.4*0 = 60
    {
        Detections dets;
        dets.add(makeDet(100, 100, 50, 50, 0.9f, 1));
        Detections result = smoother.smooth(dets);
        assert(result.size() == 1);
        assert(result.items[0].bbox.x == 60);
        assert(result.items[0].bbox.y == 60);
    }

    // Frame 3: hits=3, output with EMA
    // history bbox = (60,60,50,50), det bbox = (100,100,50,50)
    // EMA: new_x = 0.6*100 + 0.4*60 = 84, new_y = 0.6*100 + 0.4*60 = 84
    {
        Detections dets;
        dets.add(makeDet(100, 100, 50, 50, 0.9f, 1));
        Detections result = smoother.smooth(dets);
        assert(result.size() == 1);
        assert(result.items[0].bbox.x == 84);
        assert(result.items[0].bbox.y == 84);
    }

    // After multiple frames, bbox should converge toward (100, 100)
    for (int i = 0; i < 20; ++i) {
        Detections dets;
        dets.add(makeDet(100, 100, 50, 50, 0.9f, 1));
        smoother.smooth(dets);
    }
    Detections dets;
    dets.add(makeDet(100, 100, 50, 50, 0.9f, 1));
    Detections result = smoother.smooth(dets);
    assert(result.size() == 1);
    // Should be very close to 100 after many frames
    assert(std::abs(result.items[0].bbox.x - 100) < 2);
    assert(std::abs(result.items[0].bbox.y - 100) < 2);

    std::cout << "[PASS] testEMASmoothing" << std::endl;
}

static void testNoTrackerIdPassthrough() {
    DetectionsSmoother smoother(3, 0.6f);
    Detections dets;
    dets.add(makeDet(100, 100, 50, 50, 0.9f, -1)); // tracker_id = -1
    Detections result = smoother.smooth(dets);
    // 无tracker_id的检测直接透传
    assert(result.size() == 1);
    assert(result.items[0].bbox.x == 100);
    assert(result.items[0].bbox.y == 100);
    std::cout << "[PASS] testNoTrackerIdPassthrough" << std::endl;
}

static void testReset() {
    DetectionsSmoother smoother(3, 0.6f);
    // Feed some frames to build history
    for (int i = 0; i < 5; ++i) {
        Detections dets;
        dets.add(makeDet(100, 100, 50, 50, 0.9f, 1));
        smoother.smooth(dets);
    }

    smoother.reset();

    // After reset, first frame should not output (history cleared)
    Detections dets;
    dets.add(makeDet(100, 100, 50, 50, 0.9f, 1));
    Detections result = smoother.smooth(dets);
    assert(result.empty());
    std::cout << "[PASS] testReset" << std::endl;
}

static void testMissesCleanup() {
    DetectionsSmoother smoother(1, 0.6f);
    // Build up history for tracker_id=1
    // Frame 1: first appearance, hits=1, no output
    Detections dets1;
    dets1.add(makeDet(100, 100, 50, 50, 0.9f, 1));
    smoother.smooth(dets1);

    // Frame 2: hits=2, output
    Detections dets1b;
    dets1b.add(makeDet(100, 100, 50, 50, 0.9f, 1));
    smoother.smooth(dets1b);

    // Now send frames without tracker_id=1 -> misses accumulate
    // misses > 3 (i.e., 4 misses) should remove from history
    for (int i = 0; i < 4; ++i) {
        Detections empty_dets;
        smoother.smooth(empty_dets);
    }

    // Now if we send tracker_id=1 again, it should be treated as new (first appearance, no output)
    Detections dets2;
    dets2.add(makeDet(100, 100, 50, 50, 0.9f, 1));
    Detections result = smoother.smooth(dets2);
    // First appearance: no output
    assert(result.empty());

    // Second frame after cleanup: hits=2 >= 1, output
    Detections dets3;
    dets3.add(makeDet(100, 100, 50, 50, 0.9f, 1));
    Detections result2 = smoother.smooth(dets3);
    assert(result2.size() == 1);
    assert(result2.items[0].bbox.x == 100);

    std::cout << "[PASS] testMissesCleanup" << std::endl;
}

static void testMultipleTrackers() {
    DetectionsSmoother smoother(2, 0.6f);

    // Frame 1: two trackers, first appearance, no output
    {
        Detections dets;
        dets.add(makeDet(100, 100, 50, 50, 0.9f, 1));
        dets.add(makeDet(200, 200, 50, 50, 0.8f, 2));
        Detections result = smoother.smooth(dets);
        // hits=1 < 2, no output
        assert(result.empty());
    }

    // Frame 2: both trackers seen again, hits=2 >= 2, output
    {
        Detections dets;
        dets.add(makeDet(100, 100, 50, 50, 0.9f, 1));
        dets.add(makeDet(200, 200, 50, 50, 0.8f, 2));
        Detections result = smoother.smooth(dets);
        assert(result.size() == 2);
    }
    std::cout << "[PASS] testMultipleTrackers" << std::endl;
}

int main() {
    testFirstFrameNoOutput();
    testAfterThreeFramesOutput();
    testEMASmoothing();
    testNoTrackerIdPassthrough();
    testReset();
    testMissesCleanup();
    testMultipleTrackers();
    std::cout << "\nAll DetectionsSmoother tests passed!" << std::endl;
    return 0;
}
