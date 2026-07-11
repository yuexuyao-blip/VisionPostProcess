// test_video.cpp - 视频处理工具测试
// 测试 VideoInfo / VideoFrameGenerator / VideoSink / processVideo
#include "VideoProcessor.h"
#include <iostream>
#include <cstdlib>

using namespace vpp;
using namespace std;

static int tests_passed = 0;
static int tests_total = 0;

#define ASSERT(cond) do { \
    tests_total++; \
    if (cond) { tests_passed++; cout << "  [PASS] " << #cond << endl; } \
    else { cout << "  [FAIL] " << #cond << endl; } \
} while(0)

int main() {
    cout << "=== VideoProcessor 测试 ===" << endl;

    // 测试1: VideoInfo::fromPath 对不存在文件
    {
        cout << "测试1: VideoInfo::fromPath 无效路径" << endl;
        VideoInfo info = VideoInfo::fromPath("/tmp/nonexistent_video.mp4");
        ASSERT(info.width == 0);
        ASSERT(info.height == 0);
        ASSERT(info.total_frames == 0);
    }

    // 测试2: VideoFrameGenerator 无效文件
    {
        cout << "测试2: VideoFrameGenerator 无效文件" << endl;
        VideoFrameGenerator gen("/tmp/nonexistent_video.mp4");
        ASSERT(!gen.hasNext());
        auto [idx, frame] = gen.next();
        ASSERT(frame.empty());
    }

    // 测试3: VideoSink 创建和写入
    {
        cout << "测试3: VideoSink 创建和写入" << endl;
        std::string outPath = "/tmp/vpp_test_output.avi";
        VideoSink sink(outPath, 640, 480, 30, "MJPG");
        ASSERT(sink.isOpened());

        // 写入10帧
        for (int i = 0; i < 10; ++i) {
            cv::Mat frame = cv::Mat::zeros(480, 640, CV_8UC3);
            cv::rectangle(frame, cv::Rect(50 + i * 10, 50, 100, 100), cv::Scalar(0, 255, 0), cv::FILLED);
            cv::putText(frame, "Frame " + to_string(i), cv::Point(100, 240),
                        cv::FONT_HERSHEY_SIMPLEX, 1.0, cv::Scalar(255, 255, 255), 2);
            sink.writeFrame(frame);
        }
        sink.release();

        // 验证文件已创建
        FILE* f = fopen(outPath.c_str(), "rb");
        ASSERT(f != nullptr);
        if (f) fclose(f);
    }

    // 测试4: 用VideoFrameGenerator读取刚创建的视频
    {
        cout << "测试4: VideoFrameGenerator 读取视频" << endl;
        std::string videoPath = "/tmp/vpp_test_output.avi";
        VideoFrameGenerator gen(videoPath);
        ASSERT(gen.hasNext());

        int frame_count = 0;
        while (gen.hasNext()) {
            auto [idx, frame] = gen.next();
            if (!frame.empty()) {
                frame_count++;
            }
        }
        cout << "  读取到 " << frame_count << " 帧" << endl;
        ASSERT(frame_count > 0);
    }

    // 测试5: processVideo 批量处理
    {
        cout << "测试5: processVideo 批量处理" << endl;
        std::string inputPath = "/tmp/vpp_test_output.avi";
        std::string outputPath = "/tmp/vpp_test_processed.mp4";

        int callback_count = 0;
        processVideo(inputPath, outputPath, [&](const cv::Mat& frame, int idx) -> cv::Mat {
            callback_count++;
            cv::Mat gray;
            cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
            cv::cvtColor(gray, gray, cv::COLOR_GRAY2BGR);
            return gray;
        });

        cout << "  回调调用 " << callback_count << " 次" << endl;
        ASSERT(callback_count > 0);

        // 验证输出文件
        FILE* f = fopen(outputPath.c_str(), "rb");
        ASSERT(f != nullptr);
        if (f) fclose(f);
    }

    // 测试6: VideoFrameGenerator reset
    {
        cout << "测试6: VideoFrameGenerator reset" << endl;
        std::string videoPath = "/tmp/vpp_test_output.avi";
        VideoFrameGenerator gen(videoPath);

        // 读取2帧
        gen.next();
        gen.next();
        int before = gen.getCurrentFrame();

        // reset
        gen.reset();
        int after = gen.getCurrentFrame();
        ASSERT(after <= before);
    }

    cout << "\n=== 测试结果: " << tests_passed << "/" << tests_total << " passed ===" << endl;
    return (tests_passed == tests_total) ? 0 : 1;
}
