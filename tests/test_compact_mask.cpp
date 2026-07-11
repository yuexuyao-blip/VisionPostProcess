// test_compact_mask.cpp - CompactMask单元测试
#include "CompactMask.h"
#include <cassert>
#include <iostream>
#include <cmath>

using namespace vpp;

static void testAllBlackMask() {
    cv::Mat mask = cv::Mat::zeros(100, 100, CV_8UC1);
    auto rle = CompactMask::encode(mask);
    // 全黑mask：1个RLE条目
    assert(rle.size() == 1);
    assert(rle[0].start == 0);
    assert(rle[0].length == 100 * 100);
    assert(rle[0].value == false);

    // 解压验证
    cv::Mat decoded = CompactMask::decode(rle, 100, 100);
    cv::Mat diff;
    cv::compare(mask, decoded, diff, cv::CMP_NE);
    assert(cv::countNonZero(diff) == 0);

    std::cout << "[PASS] testAllBlackMask" << std::endl;
}

static void testAllWhiteMask() {
    cv::Mat mask = cv::Mat(100, 100, CV_8UC1, cv::Scalar(255));
    auto rle = CompactMask::encode(mask);
    // 全白mask：1个RLE条目
    assert(rle.size() == 1);
    assert(rle[0].start == 0);
    assert(rle[0].length == 100 * 100);
    assert(rle[0].value == true);

    // 解压验证
    cv::Mat decoded = CompactMask::decode(rle, 100, 100);
    cv::Mat diff;
    cv::compare(mask, decoded, diff, cv::CMP_NE);
    assert(cv::countNonZero(diff) == 0);

    std::cout << "[PASS] testAllWhiteMask" << std::endl;
}

static void testCheckerboardMask() {
    // 8x8棋盘格
    cv::Mat mask = cv::Mat::zeros(8, 8, CV_8UC1);
    for (int y = 0; y < 8; ++y) {
        for (int x = 0; x < 8; ++x) {
            if ((x + y) % 2 == 0) {
                mask.at<uchar>(y, x) = 255;
            }
        }
    }

    auto rle = CompactMask::encode(mask);
    // 棋盘格应该有多个条目
    assert(rle.size() > 1);
    std::cout << "  Checkerboard RLE entries: " << rle.size() << std::endl;

    // 解压验证
    cv::Mat decoded = CompactMask::decode(rle, 8, 8);
    cv::Mat diff;
    cv::compare(mask, decoded, diff, cv::CMP_NE);
    assert(cv::countNonZero(diff) == 0);

    std::cout << "[PASS] testCheckerboardMask" << std::endl;
}

static void testDecodeExactMatch() {
    // Create a mask with various patterns
    cv::Mat mask = cv::Mat::zeros(50, 50, CV_8UC1);
    // Fill some regions
    cv::rectangle(mask, cv::Rect(0, 0, 25, 25), cv::Scalar(255), cv::FILLED);
    cv::rectangle(mask, cv::Rect(25, 25, 25, 25), cv::Scalar(255), cv::FILLED);
    cv::circle(mask, cv::Point(25, 25), 10, cv::Scalar(255), cv::FILLED);

    auto rle = CompactMask::encode(mask);
    cv::Mat decoded = CompactMask::decode(rle, 50, 50);

    cv::Mat diff;
    cv::compare(mask, decoded, diff, cv::CMP_NE);
    assert(cv::countNonZero(diff) == 0);

    std::cout << "[PASS] testDecodeExactMatch" << std::endl;
}

static void testCompressionRatio() {
    // Large uniform mask should have high compression ratio
    cv::Mat mask = cv::Mat::zeros(1000, 1000, CV_8UC1);
    cv::rectangle(mask, cv::Rect(0, 0, 10, 10), cv::Scalar(255), cv::FILLED);

    auto rle = CompactMask::encode(mask);
    double ratio = CompactMask::compressionRatio(mask, rle);

    std::cout << "  Compression ratio: " << ratio << "x" << std::endl;
    std::cout << "  RLE entries: " << rle.size() << " for " << mask.total() << " pixels" << std::endl;
    // 大面积同色mask > 10x
    assert(ratio > 10.0);

    std::cout << "[PASS] testCompressionRatio" << std::endl;
}

static void testSinglePixelMasks() {
    // 1x1 black
    {
        cv::Mat mask = cv::Mat::zeros(1, 1, CV_8UC1);
        auto rle = CompactMask::encode(mask);
        assert(rle.size() == 1);
        assert(rle[0].value == false);
        cv::Mat decoded = CompactMask::decode(rle, 1, 1);
        cv::Mat diff;
        cv::compare(mask, decoded, diff, cv::CMP_NE);
        assert(cv::countNonZero(diff) == 0);
    }

    // 1x1 white
    {
        cv::Mat mask = cv::Mat(1, 1, CV_8UC1, cv::Scalar(255));
        auto rle = CompactMask::encode(mask);
        assert(rle.size() == 1);
        assert(rle[0].value == true);
        cv::Mat decoded = CompactMask::decode(rle, 1, 1);
        cv::Mat diff;
        cv::compare(mask, decoded, diff, cv::CMP_NE);
        assert(cv::countNonZero(diff) == 0);
    }

    std::cout << "[PASS] testSinglePixelMasks" << std::endl;
}

static void testAlternatingPattern() {
    // Single row alternating: 0 255 0 255 ...
    cv::Mat mask = cv::Mat::zeros(1, 10, CV_8UC1);
    for (int x = 0; x < 10; x += 2) {
        mask.at<uchar>(0, x) = 255;
    }

    auto rle = CompactMask::encode(mask);
    // 10 alternating pixels = 10 RLE entries
    assert(rle.size() == 10);

    cv::Mat decoded = CompactMask::decode(rle, 10, 1);
    cv::Mat diff;
    cv::compare(mask, decoded, diff, cv::CMP_NE);
    assert(cv::countNonZero(diff) == 0);

    std::cout << "[PASS] testAlternatingPattern" << std::endl;
}

static void testCompressionRatioCalculation() {
    cv::Mat mask = cv::Mat::zeros(100, 100, CV_8UC1);
    auto rle = CompactMask::encode(mask);
    double ratio = CompactMask::compressionRatio(mask, rle);
    // 10000 pixels / 1 entry = 10000x
    assert(std::abs(ratio - 10000.0) < 1.0);
    std::cout << "[PASS] testCompressionRatioCalculation" << std::endl;
}

int main() {
    testAllBlackMask();
    testAllWhiteMask();
    testCheckerboardMask();
    testDecodeExactMatch();
    testCompressionRatio();
    testSinglePixelMasks();
    testAlternatingPattern();
    testCompressionRatioCalculation();
    std::cout << "\nAll CompactMask tests passed!" << std::endl;
    return 0;
}
