# VisionPostProcess

C++ industrial-grade vision post-processing library. The C++ alternative to roboflow's Supervision.

![C++17](https://img.shields.io/badge/C%2B%2B-17-blue)
![OpenCV](https://img.shields.io/badge/OpenCV-4.x-green)
![License](https://img.shields.io/badge/license-MIT-brightgreen)
![Tests](https://img.shields.io/badge/tests-231%20assertions%20%2B%2018%20UI%20tests-success)

## Why VisionPostProcess?

Model inference is only half the job — you still need to draw boxes, count objects, track IDs, convert dataset formats, and process video streams. VisionPostProcess handles all of that in clean C++17, so you don't hand-write OpenCV boilerplate. It's designed for industrial deployment: header-only-friendly API, zero dynamic allocation in hot paths, and **5–20× faster** than Python equivalents.

## Quick Start

### CMake (FetchContent)

```cmake
include(FetchContent)
FetchContent_Declare(
    vpp
    GIT_REPOSITORY https://github.com/yuexuyao-blip/VisionPostProcess.git
    GIT_TAG        main
)
FetchContent_MakeAvailable(vpp)

target_link_libraries(your_app PRIVATE VisionPostProcess)
```

### 3 Lines of Code

```cpp
#include "Annotator.h"

auto annotated = vpp::BoxAnnotator().annotate(scene, detections);
cv::imwrite("output.jpg", annotated);
```

### Complete Example

```cpp
#include "Annotator.h"
#include "Detection.h"
#include <opencv2/opencv.hpp>

int main() {
    cv::Mat scene = cv::imread("input.jpg");
    if (scene.empty()) return 1;

    // Build detections (from your model output)
    vpp::Detections dets;
    vpp::Detection det;
    det.bbox = cv::Rect(100, 50, 200, 300);
    det.confidence = 0.95f;
    det.class_name = "defect";
    dets.add(det);

    // Annotate
    vpp::BoxAnnotator annotator;
    cv::Mat result = annotator.annotate(scene, dets);

    cv::imwrite("output.jpg", result);
    return 0;
}
```

## Features

### 📐 Annotators (12 types)

| Annotator | Description |
|-----------|-------------|
| `BoxAnnotator` | Rectangle boxes with labels and confidence |
| `RoundBoxAnnotator` | Rounded-corner boxes |
| `EllipseAnnotator` | Ellipse annotations |
| `CornerAnnotator` | L-shaped corner marks |
| `TriangleAnnotator` | Triangle markers |
| `ColorAnnotator` | Semi-transparent color fill |
| `IconAnnotator` | Icon overlays (circle/square/triangle/cross) |
| `PixelateAnnotator` | Pixelate regions for privacy |
| `BlurAnnotator` | Gaussian blur outside detection regions |
| `MaskAnnotator` | Instance segmentation mask overlay |
| `HeatMapAnnotator` | Confidence/density heatmaps |
| `RichLabelAnnotator` | Rich text labels with background |

All annotators implement the `IAnnotator` interface — add your own in one class:

```cpp
class MyAnnotator : public vpp::IAnnotator {
    cv::Mat annotate(const cv::Mat& scene, const vpp::Detections& dets,
                     const std::vector<std::string>& labels = {}) const override;
    std::string name() const override { return "MyAnnotator"; }
};
```

### 🔢 Counters

- **`LineZone`** — Line-crossing counter (in/out direction detection)
- **`PolygonZone`** — Polygon area counter (point-in-polygon)
- **`ZoneManager`** — Multi-zone management with named regions

### 🎯 Trackers

- **`IoUTracker`** — Lightweight IoU-based multi-object tracking
- **`ByteTrack`** — Two-stage matching (high/low confidence separation)

### 🎬 Video Processing

- **`VideoFrameGenerator`** — Frame-by-frame iterator (like `sv.get_video_frames_generator`)
- **`VideoSink`** — Video writer with configurable codec
- **`processVideo()`** — Batch processing with callback per frame

### 🔄 Dataset Conversion

YOLO ↔ COCO ↔ Pascal VOC, with dataset splitting and merging:

```cpp
vpp::Dataset ds = vpp::Dataset::fromYOLO("images/", "labels/", "data.yaml");
ds.toCOCO("output/images/", "output/annotations.json");
vpp::Dataset val = ds.split(0.2);  // 20% validation set
```

### 🛠 Utility Classes

| Module | Description |
|--------|-------------|
| `Geometry` | Mask↔polygon↔bbox conversion, IoU batch calc, NMS |
| `CompactMask` | RLE mask compression/decompression |
| `InferenceSlicer` | Large image tiling + merge for high-res inference |
| `FPSMonitor` | Sliding-window FPS monitoring |
| `DetectionsSmoother` | Temporal smoothing of detections (EMA + hit/miss tracking) |
| `DrawUtils` | Low-level drawing primitives |
| `Logger` | Thread-safe industrial logger with timestamps |

## Performance

Benchmarked on Apple M-series, 1080p frames, 100 detections per frame:

| Operation | C++ (ms) | C++ FPS | Est. Python (ms) | Speedup |
|-----------|----------|---------|-------------------|---------|
| Box Annotate (100 dets) | **0.85** | 1,170 | ~6.0 | ~7× |
| Box+Label (10 dets) | **0.49** | 2,058 | ~3.4 | ~7× |
| Zone Counting (100 dets) | **0.01** | 102,201 | ~0.08 | ~8× |
| IoU Tracking (100 targets) | **3.51** | 285 | ~35.1 | ~10× |
| RoundBox Annotate (50 dets) | **1.10** | 909 | — | — |
| Pixelate Annotate (50 dets) | **0.35** | 2,857 | — | — |
| HeatMap Annotate (50 dets) | **0.82** | 1,219 | — | — |

> Python estimates are approximate, based on typical Supervision + OpenCV overhead ratios. Run `benchmark` in the test suite for reproducible numbers.

## Comparison with Supervision

| Feature | Supervision (Python) | VisionPostProcess (C++) |
|---------|---------------------|------------------------|
| BoxAnnotator | ✅ | ✅ |
| RoundBoxAnnotator | ❌ | ✅ |
| EllipseAnnotator | ✅ | ✅ |
| CornerAnnotator | ✅ | ✅ |
| TriangleAnnotator | ❌ | ✅ |
| ColorAnnotator | ❌ | ✅ |
| IconAnnotator | ❌ | ✅ |
| PixelateAnnotator | ✅ | ✅ |
| BlurAnnotator | ✅ | ✅ |
| MaskAnnotator | ✅ | ✅ |
| HeatMapAnnotator | ❌ | ✅ |
| RichLabelAnnotator | ❌ | ✅ |
| LabelAnnotator | ✅ | ✅ |
| TraceAnnotator | ✅ | ✅ |
| LineZone (line counter) | ✅ | ✅ |
| PolygonZone (zone counter) | ✅ | ✅ |
| ZoneManager (multi-zone) | ❌ | ✅ |
| IoU Tracker | ✅ | ✅ |
| ByteTrack | ❌ (separate lib) | ✅ (built-in) |
| Video Processing | ✅ | ✅ |
| Dataset Conversion (YOLO/COCO/VOC) | ✅ | ✅ |
| Dataset Split/Merge | ❌ | ✅ |
| Geometry Tools | ✅ | ✅ |
| CompactMask (RLE) | ❌ | ✅ |
| InferenceSlicer | ✅ | ✅ |
| FPSMonitor | ❌ | ✅ |
| DetectionsSmoother | ❌ | ✅ |
| Plugin Architecture (IAnnotator) | ❌ | ✅ |
| Thread-safe Logger | ❌ | ✅ |
| Deployment | pip install | CMake FetchContent |

## Architecture

```
VisionPostProcess
├── Core
│   ├── Detection.h      # Detection & Detections (chainable filtering, NMS, merge)
│   ├── Geometry.h       # mask↔polygon↔bbox, IoU, NMS
│   └── DrawUtils.h      # Low-level drawing primitives
├── Annotators (IAnnotator interface)
│   ├── Box / RoundBox / Ellipse / Corner
│   ├── Triangle / Color / Icon
│   ├── Pixelate / Blur / Mask / HeatMap
│   └── RichLabel / Label / Trace
├── Counters (ICounter interface)
│   ├── LineZone          # Line-crossing counter
│   ├── PolygonZone       # Zone area counter
│   └── ZoneManager       # Multi-zone management
├── Trackers (ITracker interface)
│   ├── IoUTracker        # IoU-based tracking
│   └── ByteTrack         # Two-stage matching
├── Video
│   ├── VideoFrameGenerator / VideoSink
│   └── processVideo()
├── Dataset (YOLO/COCO/Pascal VOC)
├── Utilities
│   ├── CompactMask / InferenceSlicer
│   ├── FPSMonitor / DetectionsSmoother
│   └── Logger
└── Examples
    └── VisionInspector   # Qt6 industrial UI demo
```

### Plugin Architecture

All annotators, counters, and trackers follow interface-based plugin patterns:

```mermaid
classDiagram
    class IAnnotator {
        <<interface>>
        +annotate(scene, detections, labels) cv::Mat
        +name() string
    }
    class ICounter {
        <<interface>>
        +getCount() int
        +annotate(scene) cv::Mat
    }
    class ITracker {
        <<interface>>
        +update(detections) void
        +getActiveCount() int
    }
    IAnnotator <|.. BoxAnnotator
    IAnnotator <|.. RoundBoxAnnotator
    IAnnotator <|.. MaskAnnotator
    IAnnotator <|.. BlurAnnotator
    ICounter <|.. LineZone
    ICounter <|.. PolygonZone
    ITracker <|.. IoUTracker
    ITracker <|.. ByteTrack
```

## Industrial Integration

Typical pipeline: Camera SDK → ONNX Runtime inference → VisionPostProcess annotate → Qt display

```cpp
#include "Annotator.h"
#include "Tracker.h"
#include "FPSMonitor.h"
#include <QLabel>
#include <opencv2/opencv.hpp>

// Your production loop
void onNewFrame(const cv::Mat& frame) {
    static vpp::IoUTracker tracker(0.5f, 30);
    static vpp::FPSMonitor fps(30);

    fps.tick();

    // 1. Run inference (ONNX Runtime, TensorRT, etc.)
    vpp::Detections dets = runInference(frame);

    // 2. Track objects (assigns tracker_id to each detection)
    tracker.update(dets);

    // 3. Annotate
    vpp::BoxAnnotator box_annot;
    cv::Mat display = box_annot.annotate(frame, dets);

    // 4. Show in Qt
    QImage img(display.data, display.cols, display.rows,
               display.step, QImage::Format_BGR888);
    ui->videoLabel->setPixmap(QPixmap::fromImage(img).scaled(
        ui->videoLabel->size(), Qt::KeepAspectRatio));
}
```

See `examples/VisionInspector.cpp` for a complete Qt6 industrial UI with:
- 12 annotator modes (switchable at runtime)
- IoU / ByteTrack tracker selection
- Real-time FPS display
- OK/NG judgment with color-coded results
- Emergency stop (E-STOP)
- Multi-language support (i18n via JSON)

## Testing

| Category | Count | Status |
|----------|-------|--------|
| Unit test assertions (`assert`) | 231 | ✅ All pass |
| CTest suites | 11 | ✅ 100% pass |
| UI automation tests (Qt) | 18 | ✅ All pass |

```bash
# Build and run tests
mkdir build && cd build
cmake .. -DOpenCV_DIR=/path/to/opencv/lib/cmake/opencv4
make -j8
ctest --output-on-failure

# Run benchmark
./tests/benchmark
```

## Requirements

- **C++17** or above
- **OpenCV 4.x**
- **CMake 3.20+**
- **Qt6** (optional, only for VisionInspector example)

## License

MIT
