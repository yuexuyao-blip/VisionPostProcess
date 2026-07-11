// VideoProcessor.h - 视频处理工具
// 对标 roboflow Supervision VideoSink / VideoInfo / get_video_frames_generator / process_video
// 提供视频信息读取、逐帧生成器、视频写入器和批量处理功能
#pragma once
#include <opencv2/opencv.hpp>
#include <string>
#include <functional>
#include <utility>

namespace vpp {

// ===================== 视频信息（对标 sv.VideoInfo）=====================
struct VideoInfo {
    int width = 0;
    int height = 0;
    int fps = 0;
    int total_frames = 0;

    // 从视频文件路径读取信息
    static VideoInfo fromPath(const std::string& videoPath);
};

// ===================== 视频帧生成器（对标 sv.get_video_frames_generator）=====================
// 迭代器模式，逐帧读取视频
class VideoFrameGenerator {
public:
    // 构造时打开视频文件，可指定起始帧
    VideoFrameGenerator(const std::string& videoPath, int start_frame = 0);
    ~VideoFrameGenerator();

    // 是否还有下一帧
    bool hasNext() const;
    // 读取下一帧，返回 {帧号, 图像}
    std::pair<int, cv::Mat> next();
    // 重置到起始帧
    void reset();
    // 当前帧号
    int getCurrentFrame() const { return current_frame_; }
    // 总帧数
    int getTotalFrames() const { return total_frames_; }

private:
    cv::VideoCapture cap_;
    std::string video_path_;
    int start_frame_ = 0;
    int current_frame_ = 0;
    int total_frames_ = 0;
};

// ===================== 视频写入器（对标 sv.VideoSink）=====================
class VideoSink {
public:
    // 构造时打开写入器，指定输出路径、分辨率、帧率和编码格式
    VideoSink(const std::string& outputPath, int width, int height, int fps,
              const std::string& codec = "mp4v");
    ~VideoSink();

    // 写入一帧
    void writeFrame(const cv::Mat& frame);
    // 释放资源
    void release();
    // 是否已打开
    bool isOpened() const { return writer_.isOpened(); }

private:
    cv::VideoWriter writer_;
    int width_ = 0;   // 输出视频宽度
    int height_ = 0;  // 输出视频高度
};

// ===================== 视频批量处理（对标 sv.process_video）=====================
// 对每一帧调用用户提供的回调函数，回调返回处理后的帧写入输出视频
// 如果 outputPath 为空，则不写入输出文件
void processVideo(const std::string& inputPath, const std::string& outputPath,
                  std::function<cv::Mat(const cv::Mat&, int)> callback);

} // namespace vpp
