// CompactMask.h - 遮罩RLE压缩/解压
#pragma once
#include <opencv2/opencv.hpp>
#include <vector>

namespace vpp {

struct RLEEntry { int start; int length; bool value; };

class CompactMask {
public:
    static std::vector<RLEEntry> encode(const cv::Mat& mask);
    static cv::Mat decode(const std::vector<RLEEntry>& rle, int width, int height);
    static double compressionRatio(const cv::Mat& mask, const std::vector<RLEEntry>& rle);
};

} // namespace vpp
