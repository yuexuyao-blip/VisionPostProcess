// CompactMask.cpp - 遮罩RLE压缩/解压实现
#include "CompactMask.h"
#include "Logger.h"
#include <stdexcept>

namespace vpp {

std::vector<RLEEntry> CompactMask::encode(const cv::Mat& mask) {
    std::vector<RLEEntry> rle;
    if (mask.empty()) {
        VPP_LOG_WARN("CompactMask::encode: 输入mask为空");
        return rle;
    }

    CV_Assert(mask.type() == CV_8UC1);

    int total = static_cast<int>(mask.total());
    const uchar* data = mask.ptr<uchar>(0);

    int idx = 0;
    while (idx < total) {
        bool current_value = (data[idx] != 0);
        int start = idx;
        int length = 0;
        while (idx < total && (data[idx] != 0) == current_value) {
            length++;
            idx++;
        }
        rle.push_back({start, length, current_value});
    }

    return rle;
}

cv::Mat CompactMask::decode(const std::vector<RLEEntry>& rle, int width, int height) {
    if (width <= 0 || height <= 0) {
        VPP_LOG_WARN("CompactMask::decode: 无效尺寸 " + std::to_string(width) + "x" + std::to_string(height));
        return cv::Mat();
    }

    cv::Mat mask = cv::Mat::zeros(height, width, CV_8UC1);
    uchar* data = mask.ptr<uchar>(0);
    int total = width * height;

    for (const auto& entry : rle) {
        int end = entry.start + entry.length;
        if (end > total) end = total;
        uchar val = entry.value ? 255 : 0;
        for (int i = entry.start; i < end; ++i) {
            data[i] = val;
        }
    }

    return mask;
}

double CompactMask::compressionRatio(const cv::Mat& mask, const std::vector<RLEEntry>& rle) {
    if (rle.empty()) return 0.0;
    return static_cast<double>(mask.total()) / static_cast<double>(rle.size());
}

} // namespace vpp
