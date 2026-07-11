// VideoProcessor.cpp - 视频处理工具实现
// 所有OpenCV操作均有try-catch保护，空视频/格式错误不会崩溃
#include "VideoProcessor.h"
#include "Logger.h"
#include <stdexcept>

namespace vpp {

// ===================== VideoInfo =====================

VideoInfo VideoInfo::fromPath(const std::string& videoPath) {
    VideoInfo info;
    try {
        cv::VideoCapture cap(videoPath);
        if (!cap.isOpened()) {
            VPP_LOG_ERROR("VideoInfo::fromPath: 无法打开视频: " + videoPath);
            return info;
        }
        info.width  = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_WIDTH));
        info.height = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_HEIGHT));
        info.fps    = static_cast<int>(cap.get(cv::CAP_PROP_FPS));
        info.total_frames = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_COUNT));
        cap.release();
        VPP_LOG_DEBUG("VideoInfo: " + videoPath + " " +
                      std::to_string(info.width) + "x" + std::to_string(info.height) +
                      " @" + std::to_string(info.fps) + "fps " +
                      std::to_string(info.total_frames) + "frames");
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("VideoInfo::fromPath异常: ") + e.what());
    }
    return info;
}

// ===================== VideoFrameGenerator =====================

VideoFrameGenerator::VideoFrameGenerator(const std::string& videoPath, int start_frame)
    : video_path_(videoPath), start_frame_(start_frame) {
    try {
        cap_.open(videoPath);
        if (!cap_.isOpened()) {
            VPP_LOG_ERROR("VideoFrameGenerator: 无法打开视频: " + videoPath);
            return;
        }
        total_frames_ = static_cast<int>(cap_.get(cv::CAP_PROP_FRAME_COUNT));
        if (start_frame > 0 && start_frame < total_frames_) {
            cap_.set(cv::CAP_PROP_POS_FRAMES, start_frame);
            current_frame_ = start_frame;
        }
        VPP_LOG_DEBUG("VideoFrameGenerator: 打开 " + videoPath +
                      " 从帧 " + std::to_string(start_frame));
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("VideoFrameGenerator构造异常: ") + e.what());
    }
}

VideoFrameGenerator::~VideoFrameGenerator() {
    if (cap_.isOpened()) cap_.release();
}

bool VideoFrameGenerator::hasNext() const {
    try {
        if (!cap_.isOpened()) return false;
        if (total_frames_ > 0 && current_frame_ >= total_frames_) return false;
        return true;
    } catch (...) {
        return false;
    }
}

std::pair<int, cv::Mat> VideoFrameGenerator::next() {
    try {
        cv::Mat frame;
        if (!cap_.isOpened() || !cap_.read(frame) || frame.empty()) {
            VPP_LOG_WARN("VideoFrameGenerator::next: 读取失败，帧 " +
                         std::to_string(current_frame_));
            return {current_frame_, cv::Mat()};
        }
        int frame_idx = current_frame_;
        current_frame_++;
        return {frame_idx, frame};
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("VideoFrameGenerator::next异常: ") + e.what());
        return {current_frame_, cv::Mat()};
    }
}

void VideoFrameGenerator::reset() {
    try {
        if (cap_.isOpened()) {
            cap_.set(cv::CAP_PROP_POS_FRAMES, start_frame_);
            current_frame_ = start_frame_;
            VPP_LOG_DEBUG("VideoFrameGenerator: 重置到帧 " + std::to_string(start_frame_));
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("VideoFrameGenerator::reset异常: ") + e.what());
    }
}

// ===================== VideoSink =====================

VideoSink::VideoSink(const std::string& outputPath, int width, int height, int fps,
                     const std::string& codec)
    : width_(width), height_(height) {
    try {
        // 将4字符编码转为OpenCV的fourcc
        int fourcc = cv::VideoWriter::fourcc(codec[0], codec[1],
                                             codec.length() > 2 ? codec[2] : ' ',
                                             codec.length() > 3 ? codec[3] : ' ');
        writer_.open(outputPath, fourcc, fps, cv::Size(width, height));
        if (!writer_.isOpened()) {
            VPP_LOG_ERROR("VideoSink: 无法创建视频写入器: " + outputPath);
        } else {
            VPP_LOG_DEBUG("VideoSink: 创建 " + outputPath + " " +
                          std::to_string(width) + "x" + std::to_string(height) +
                          " @" + std::to_string(fps) + "fps codec=" + codec);
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("VideoSink构造异常: ") + e.what());
    }
}

VideoSink::~VideoSink() {
    release();
}

void VideoSink::writeFrame(const cv::Mat& frame) {
    try {
        if (!writer_.isOpened() || frame.empty()) return;
        // 尺寸不匹配时自动resize
        cv::Size targetSize(width_, height_);
        if (targetSize.area() > 0 && frame.size() != targetSize) {
            cv::Mat resized;
            cv::resize(frame, resized, targetSize);
            writer_.write(resized);
        } else {
            writer_.write(frame);
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("VideoSink::writeFrame异常: ") + e.what());
    }
}

void VideoSink::release() {
    try {
        if (writer_.isOpened()) {
            writer_.release();
            VPP_LOG_DEBUG("VideoSink: 释放");
        }
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("VideoSink::release异常: ") + e.what());
    }
}

// ===================== processVideo =====================

void processVideo(const std::string& inputPath, const std::string& outputPath,
                  std::function<cv::Mat(const cv::Mat&, int)> callback) {
    try {
        cv::VideoCapture cap(inputPath);
        if (!cap.isOpened()) {
            VPP_LOG_ERROR("processVideo: 无法打开输入视频: " + inputPath);
            return;
        }

        int width  = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_WIDTH));
        int height = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_HEIGHT));
        int fps    = static_cast<int>(cap.get(cv::CAP_PROP_FPS));
        int total  = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_COUNT));
        if (fps <= 0) fps = 30;  // 默认帧率

        // 输出写入器（仅在指定输出路径时创建）
        std::unique_ptr<VideoSink> sink;
        if (!outputPath.empty()) {
            sink = std::make_unique<VideoSink>(outputPath, width, height, fps);
        }

        int frame_idx = 0;
        cv::Mat frame;
        while (cap.read(frame) && !frame.empty()) {
            cv::Mat processed = callback(frame, frame_idx);
            if (!processed.empty() && sink) {
                sink->writeFrame(processed);
            }
            frame_idx++;
            if (frame_idx % 100 == 0) {
                VPP_LOG_DEBUG("processVideo: 处理帧 " + std::to_string(frame_idx) +
                              "/" + std::to_string(total));
            }
        }

        if (sink) sink->release();
        cap.release();
        VPP_LOG_INFO("processVideo: 完成，共处理 " + std::to_string(frame_idx) + " 帧");
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("processVideo异常: ") + e.what());
    }
}

} // namespace vpp
