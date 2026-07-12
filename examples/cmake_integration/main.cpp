// Minimal example: load image -> create detections -> annotate -> save
// Build: see CMakeLists.txt in this directory
#include "Annotator.h"
#include "Detection.h"
#include <opencv2/opencv.hpp>
#include <iostream>

int main() {
    // Load an image
    cv::Mat scene = cv::imread("input.jpg");
    if (scene.empty()) {
        // Create a placeholder if no image file
        scene = cv::Mat(480, 640, CV_8UC3, cv::Scalar(50, 50, 50));
    }

    // Build detections (in production, these come from your model)
    vpp::Detections dets;
    vpp::Detection det;
    det.bbox = cv::Rect(100, 50, 200, 300);
    det.confidence = 0.95f;
    det.class_name = "object";
    dets.add(det);

    // One-line annotate
    vpp::BoxAnnotator annotator;
    cv::Mat result = annotator.annotate(scene, dets);

    cv::imwrite("output.jpg", result);
    std::cout << "Annotated image saved to output.jpg" << std::endl;
    return 0;
}
