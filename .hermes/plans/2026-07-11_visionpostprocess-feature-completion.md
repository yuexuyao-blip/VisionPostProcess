# VisionPostProcess 功能补全与测试方案

> **For Hermes:** 本方案分4个Phase执行，每个Task独立可验证。

**Goal:** 补全 VisionPostProcess 对标 Supervision 的缺失功能，添加严格单元测试和 UI 自动化测试（含截图证据+日志验证），增强 UI 美观度和扩展性。

**Architecture:** 插件式接口架构（IAnnotator/ITracker/ICounter）已建立，新增功能通过继承接口实现，不修改已有代码。UI 测试通过 QTest 驱动真实 GUI + 截图 + 日志验证。

**Tech Stack:** C++17, Qt6 Widgets, OpenCV, CMake, QTest, GoogleTest(可选)

---

## 当前状态分析

### 已有模块（9个）
| 模块 | 文件 | 标注器数 | 跟踪器数 | 测试 |
|------|------|---------|---------|------|
| Detection | Detection.h/cpp | - | - | ✅ |
| Annotator | Annotator.h/cpp | 8 | - | ✅ |
| Counter | Counter.h/cpp | - | - | ✅ |
| Tracker | Tracker.h/cpp | - | 1(IoU) | ✅ |
| Geometry | Geometry.h/cpp | - | - | ✅ |
| DrawUtils | DrawUtils.h/cpp | - | - | ✅ |
| VideoProcessor | VideoProcessor.h/cpp | - | - | ✅ |
| DatasetConverter | DatasetConverter.h/cpp | - | - | ✅ |
| Logger | Logger.h | - | - | - |

### 缺失功能清单（对标 Supervision）

**标注器（缺 6 个）：**
1. EllipseAnnotator - 椭圆框标注
2. CornerAnnotator - 角标标注（四角L型）
3. TriangleAnnotator - 三角形标注
4. ColorAnnotator - 纯色填充标注
5. IconAnnotator - 图标标注（用 OpenCV shape 代替图标文件）
6. RichLabelAnnotator - 富文本标签（多行、带背景色分级）

**跟踪器（缺 1 个）：**
7. ByteTrack - 简化版 ByteTrack 跟踪器（多目标跟踪，比 IoU 更鲁棒）

**工具类（缺 4 个）：**
8. FPSMonitor - 帧率监控（滑动窗口平均）
9. DetectionsSmoother - 检测平滑（时间维度去抖）
10. InferenceSlicer - 推理切片器（大图分块推理后合并）
11. CompactMask - 遮罩压缩（RLE 编码）

---

## Phase 1: 核心库功能补全（11个新模块）

### Task 1: EllipseAnnotator

**Objective:** 在检测框上绘制椭圆标注

**Files:**
- Modify: `include/Annotator.h`（新增类声明）
- Modify: `src/Annotator.cpp`（新增实现）
- Test: `tests/test_annotator.cpp`（新增测试函数）

**Step 1: 写失败测试**

```cpp
static void testEllipseAnnotator() {
    cv::Mat scene(400, 400, CV_8UC3, cv::Scalar(0));
    Detections dets;
    Detection det;
    det.bbox = cv::Rect(50, 50, 100, 100);
    det.confidence = 0.9f;
    det.class_id = 0;
    dets.add(det);
    EllipseAnnotator annotator;
    cv::Mat result = annotator.annotate(scene, dets);
    assert(result.rows == 400 && result.cols == 400);
    // 椭圆中心区域应有非零像素（绘制了椭圆）
    assert(result.at<cv::Vec3b>(100, 100) != cv::Vec3b(0, 0, 0));
    assert(annotator.name() == "EllipseAnnotator");
    // 空检测不崩溃
    cv::Mat empty_result = annotator.annotate(scene, Detections());
    assert(empty_result.rows == 400);
    // 空图像不崩溃
    cv::Mat empty_mat;
    cv::Mat r = annotator.annotate(empty_mat, dets);
    assert(r.empty());
    std::cout << "[PASS] testEllipseAnnotator" << std::endl;
}
```

**Step 2: 验证失败** — `g++ ... -c test_annotator.cpp` 报错 EllipseAnnotator 未定义

**Step 3: 实现**

```cpp
// Annotator.h 新增
class EllipseAnnotator : public IAnnotator {
public:
    EllipseAnnotator(const AnnotatorConfig& config = {});
    cv::Mat annotate(const cv::Mat& scene, const Detections& detections,
                     const std::vector<std::string>& labels = {}) const override;
    std::string name() const override { return "EllipseAnnotator"; }
private:
    AnnotatorConfig config_;
};

// Annotator.cpp 新增
EllipseAnnotator::EllipseAnnotator(const AnnotatorConfig& config) : config_(config) {}

cv::Mat EllipseAnnotator::annotate(const cv::Mat& scene, const Detections& detections,
                                    const std::vector<std::string>& labels) const {
    if (scene.empty()) return cv::Mat();
    cv::Mat result = scene.clone();
    for (size_t i = 0; i < detections.size(); ++i) {
        const auto& det = detections.items[i];
        cv::Scalar color = ColorPalette::get(det.class_id);
        cv::Point center(det.bbox.x + det.bbox.width / 2, det.bbox.y + det.bbox.height / 2);
        cv::Size axes(det.bbox.width / 2, det.bbox.height / 2);
        cv::ellipse(result, center, axes, 0, 0, 360, color, static_cast<int>(config_.thickness));
    }
    return result;
}
```

**Step 4: 验证通过** — `./build2/tests/test_annotator` 全部 PASS

---

### Task 2: CornerAnnotator

**Objective:** 绘制四角L型角标（工业检测常用风格）

**Files:** 同 Task 1

**实现要点：**
- 在 bbox 四角绘制 L 型线条
- 角标长度 = `max(bbox.width, bbox.height) * corner_length_ratio`（默认 0.2）
- 继承 IAnnotator

```cpp
class CornerAnnotator : public IAnnotator {
public:
    CornerAnnotator(float corner_length_ratio = 0.2f, float thickness = 2.0f);
    cv::Mat annotate(const cv::Mat&, const Detections&,
                     const std::vector<std::string>& = {}) const override;
    std::string name() const override { return "CornerAnnotator"; }
private:
    float corner_ratio_;
    float thickness_;
};
```

**测试用例：**
- 正常绘制（验证角标区域有非零像素）
- 空检测不崩溃
- 空图像不崩溃
- 超出图像边界的 bbox 不崩溃
- corner_ratio 边界值（0.0, 1.0）

---

### Task 3: TriangleAnnotator

**Objective:** 在 bbox 上方绘制三角形指示器

**实现要点：**
- 等腰三角形指向 bbox 顶部中心
- 三角形大小与 bbox 宽度成比例
- 继承 IAnnotator

---

### Task 4: ColorAnnotator

**Objective:** 用类别颜色填充 bbox 内部（半透明叠加）

**实现要点：**
- `cv::addWeighted` 叠加颜色
- 支持 opacity 参数
- 继承 IAnnotator

---

### Task 5: IconAnnotator

**Objective:** 在 bbox 中心绘制几何图标（圆形/方形/三角形/十字）

**实现要点：**
- 用 enum 选择图标类型，不依赖外部文件
- 图标大小与 bbox 成比例
- 继承 IAnnotator

---

### Task 6: RichLabelAnnotator

**Objective:** 多行富文本标签（类别+置信度+tracker_id），带背景色分级（OK绿/NG红）

**实现要点：**
- 根据 confidence 决定背景色（>=0.5 绿, <0.5 红）
- 支持多行文本（class_name / confidence / tracker_id）
- 继承 IAnnotator

---

### Task 7: ByteTrack 跟踪器

**Objective:** 简化版 ByteTrack 多目标跟踪

**Files:**
- Modify: `include/Tracker.h`（新增 ByteTrack 类声明）
- Modify: `src/Tracker.cpp`（新增实现）
- Test: `tests/test_tracker.cpp`（新增测试函数）

**实现要点：**
- 两阶段匹配：高分检测先匹配，低分检测再匹配剩余 track
- 卡尔曼简化为匀速模型（bbox 中心 + 速度）
- 继承 ITracker

```cpp
class ByteTrack : public ITracker {
public:
    ByteTrack(float high_thresh = 0.6f, float low_thresh = 0.2f,
              float iou_threshold = 0.3f, int max_lost = 30);
    void update(Detections& detections) override;
    int getActiveCount() const override;
private:
    float high_thresh_, low_thresh_, iou_threshold_;
    int max_lost_, next_id_ = 0;
    struct Track { int id; cv::Rect bbox; float score; int lost; };
    std::vector<Track> tracks_;
    float calculateIoU(const cv::Rect& a, const cv::Rect& b) const;
};
```

**测试用例：**
- 单目标连续帧追踪（tracker_id 保持一致）
- 多目标交叉（ID 不混淆）
- 目标消失后重新出现（分配新 ID）
- 低置信度检测参与二阶段匹配
- 空 Detections 不崩溃
- max_lost 后清理

---

### Task 8: FPSMonitor

**Objective:** 滑动窗口帧率监控

**Files:**
- Create: `include/FPSMonitor.h`
- Create: `src/FPSMonitor.cpp`
- Test: `tests/test_fps_monitor.cpp`

```cpp
namespace vpp {
class FPSMonitor {
public:
    explicit FPSMonitor(int window_size = 30);
    void tick();  // 记录当前帧时间戳
    double getFPS() const;  // 返回滑动窗口平均FPS
    double getAverageLatency() const;  // 返回平均帧间隔(ms)
    void reset();
private:
    int window_size_;
    std::vector<std::chrono::steady_clock::time_point> timestamps_;
};
}
```

**测试用例：**
- 0 tick -> FPS = 0
- 1 tick -> FPS = 0（至少需要2帧）
- 30 ticks at ~33ms interval -> FPS ≈ 30
- 滑动窗口溢出后旧数据被淘汰
- reset 后归零

---

### Task 9: DetectionsSmoother

**Objective:** 时间维度检测平滑（去抖）

**Files:**
- Create: `include/DetectionsSmoother.h`
- Create: `src/DetectionsSmoother.cpp`
- Test: `tests/test_smoother.cpp`

**实现要点：**
- 维护历史 N 帧检测
- 基于 tracker_id 匹配历史，对 bbox 做 EMA 平滑
- 置信度做移动平均
- 单帧噪声检测被过滤

```cpp
class DetectionsSmoother {
public:
    explicit DetectionsSmoother(int window = 5, float alpha = 0.6f);
    Detections smooth(const Detections& detections);
    void reset();
private:
    int window_;
    float alpha_;
    struct SmoothEntry { cv::Rect bbox; float conf; int hits; int misses; };
    std::map<int, SmoothEntry> history_;
};
```

---

### Task 10: InferenceSlicer

**Objective:** 大图分块推理后合并结果

**Files:**
- Create: `include/InferenceSlicer.h`
- Create: `src/InferenceSlicer.cpp`
- Test: `tests/test_slicer.cpp`

**实现要点：**
- 将大图切分为 N×M 小块（可配置 overlap）
- 对每块调用用户提供的 callback 推理
- 将各块检测结果坐标偏移回原图
- 对重叠区域做 NMS 去重

```cpp
class InferenceSlicer {
public:
    InferenceSlicer(int slice_w = 640, int slice_h = 640, float overlap = 0.1f);
    using InferCallback = std::function<Detections(const cv::Mat& slice)>;
    Detections slice(const cv::Mat& image, InferCallback callback);
private:
    int slice_w_, slice_h_;
    float overlap_;
};
```

---

### Task 11: CompactMask (RLE)

**Objective:** 遮罩 RLE 压缩/解压

**Files:**
- Create: `include/CompactMask.h`
- Create: `src/CompactMask.cpp`
- Test: `tests/test_compact_mask.cpp`

**实现要点：**
- RLE 编码：[(start, length), ...]
- 压缩率验证：大面积遮罩 >10x
- 解压后与原图完全一致

---

## Phase 2: 单元测试补全

### Task 12: 现有测试边界条件补全

**Objective:** 为已有模块补充边界测试

**Files:**
- Modify: `tests/test_detection.cpp` — 新增 fromRaw空输入、applyNMS空、merge不同class等
- Modify: `tests/test_geometry.cpp` — 新增空mask、单点多边形、退化矩形等
- Modify: `tests/test_counter.cpp` — 新增零面积区域、退化线段等

### Task 13: 新模块测试集成到 CMake

**Objective:** 将 Phase 1 新测试目标注册到 CMake

**Files:**
- Modify: `tests/CMakeLists.txt` — 新增 test_fps_monitor / test_smoother / test_slicer / test_compact_mask

---

## Phase 3: VisionInspector UI 增强

### Task 14: 新标注器注册到 UI

**Objective:** 将 6 个新标注器加入 VisionInspector 下拉框

**Files:**
- Modify: `examples/VisionInspector.cpp` — annotators_ 列表新增、annotatorCombo_ 新增项
- Modify: `examples/VisionInspector.h` — 如需新增成员变量
- Modify: `examples/i18n/en-US.json` 和 `zh-CN.json` — 新增翻译键

### Task 15: ByteTrack 选项

**Objective:** 跟踪器切换下拉框（IoU / ByteTrack）

**Files:**
- Modify: `examples/VisionInspector.cpp` — 左面板新增 Tracker 选择器
- Modify: `examples/VisionInspector.h` — 新增 trackerCombo_ 成员

### Task 16: FPSMonitor 集成

**Objective:** Status 栏显示实时 FPS（滑动窗口平均，比单帧 FPS 更稳定）

**Files:**
- Modify: `examples/VisionInspector.cpp` — onNextFrame 中调用 fpsMonitor_.tick()，statusFpsLabel_ 显示 getFPS()

### Task 17: DetectionsSmoother 集成

**Objective:** 检测结果平滑（可选开关）

**Files:**
- Modify: `examples/VisionInspector.cpp` — 左面板新增 Smoother 复选框

### Task 18: UI 美化

**Objective:** 提升工业 UI 视觉品质

**改进项：**
1. Toolbar 按钮添加图标（用 Unicode emoji 或 QPainter 自绘 SVG）
2. Results 表格交替行颜色（斑马纹）
3. OK/NG 统计区添加圆环进度条（ QPainter 自绘）
4. LED 指示灯添加发光效果（QSS box-shadow 或 QPainter 径向渐变）
5. E-STOP 按钮添加脉动动画（QPropertyAnimation）
6. 状态栏分区更清晰（添加分隔线）
7. 全局字体优化（标题 16px bold / 数据 Menlo 12px / 正文 14px）

---

## Phase 4: UI 自动化测试（截图+日志验证）

### Task 19: UI 测试框架搭建

**Objective:** 创建基于 QTest 的 UI 自动化测试框架

**Files:**
- Create: `tests/ui_test/main.cpp` — 测试入口
- Create: `tests/ui_test/UI TestContext.h` — 共享上下文
- Create: `tests/ui_test/TestCase.h` — 基础测试类（截图+断言+日志）
- Create: `tests/ui_test/TestReport.h` — HTML 报告生成器
- Create: `tests/ui_test/ReportGenerator.cpp` — 报告写入+图片压缩
- Create: `tests/ui_test/CMakeLists.txt` — 构建配置

**框架设计（参照 qt-ui-automation skill）：**
- `window->grab()` 截图
- spdlog::set_level(off) 防止 GB 级日志
- qInstallMessageHandler 捕获 Qt 日志
- JPEG quality 60 压缩截图
- base64 内嵌图片到 HTML 报告

### Task 20: UI 功能测试用例

**Objective:** 编写覆盖所有 UI 功能的测试用例

**测试矩阵：**

| # | 测试用例 | 验证方式 | 截图 |
|---|---------|---------|------|
| 1 | 启动-初始界面 | LED黄色+所有按钮存在+标题正确 | ✅ |
| 2 | 打开图片 | 图片显示+检测结果出现+LED闪绿+日志 | ✅ |
| 3 | 切换标注器（全部12种） | 每种标注器截图+日志验证 | ✅×12 |
| 4 | 开始/停止检测 | LED绿/黄切换+进度条+FPS显示 | ✅ |
| 5 | 打开视频 | 首帧显示+视频信息 | ✅ |
| 6 | E-STOP | LED红+弹窗+检测停止+日志 | ✅ |
| 7 | 绘制区域(Zone) | 区域显示+计数更新+日志 | ✅ |
| 8 | 清除区域 | 区域消失+确认弹窗+日志 | ✅ |
| 9 | 导出CSV | 文件存在+内容正确+日志 | ✅ |
| 10 | 语言切换 | 中英文切换+所有文字更新+日志 | ✅ |
| 11 | 缩放(滚轮) | 图像放大/缩小+不崩溃 | ✅ |
| 12 | 拖拽平移 | 图像移动+不崩溃 | ✅ |
| 13 | 切换跟踪器(IoU/ByteTrack) | tracker_id 分配+日志 | ✅ |
| 14 | Smoother 开关 | 平滑效果对比截图+日志 | ✅ |
| 15 | FPS监控 | 数值合理(>0)+日志 | ✅ |
| 16 | OK/NG统计 | 数值正确+百分比更新 | ✅ |
| 17 | CPK计算 | 数值合理+格式正确 | ✅ |
| 18 | 空图片处理 | 不崩溃+错误提示+日志 | ✅ |

### Task 21: 生成 HTML 测试报告

**Objective:** 自包含 HTML 报告（base64 内嵌截图+日志+通过/失败状态）

**报告格式：**
- 标题：VisionInspector UI Test Report + 时间戳
- 汇总：X passed / Y failed / Z total
- 每个用例：名称 + 状态(✅/❌) + 截图 + 日志输出 + 耗时
- 浅色主题，图文结合，无外部依赖

### Task 22: 夜间无人值守测试模式

**Objective:** `--visual-test` CLI 参数触发全量 UI 测试 + 报告生成

**Files:**
- Modify: `examples/VisionInspector.cpp` — main() 添加 `--visual-test` 分支

**执行流程：**
1. `./VisionInspector --visual-test`
2. 自动执行所有 UI 测试用例
3. 截图保存到 `test_output/screenshots/`
4. 日志保存到 `test_output/logs/`
5. HTML 报告保存到 `test_output/report.html`
6. 退出码：0=全通过, 1=有失败

---

## 风险与约束

1. **产品源码安全**：所有新增代码 additive + default-off，不修改已有功能逻辑。每次改动后 `git diff --stat src/` 验证。
2. **构建依赖**：需 Qt6 + OpenCV 已安装（build2 已验证可用）。
3. **macOS 截图**：`window->grab()` 在 macOS 上正常工作（已验证）。
4. **日志量控制**：测试模式 spdlog::set_level(off) + CTEST_OUTPUT_LIMIT。
5. **测试图片**：需生成多样化测试图片（edge/blob/circle/text/barcode 等），复用 qt-ui-automation skill 的 gen_test_images.py。

## 执行顺序

```
Phase 1 (Task 1-11) → Phase 2 (Task 12-13) → Phase 3 (Task 14-18) → Phase 4 (Task 19-22)
```

每个 Task 完成后：
1. 编译通过
2. 单元测试通过
3. `git diff --stat src/` 验证产品源码安全
4. git commit

## 文件变更总览

| 操作 | 文件 | 数量 |
|------|------|------|
| 新建 | include/{FPSMonitor,DetectionsSmoother,InferenceSlicer,CompactMask}.h | 4 |
| 新建 | src/{FPSMonitor,DetectionsSmoother,InferenceSlicer,CompactMask}.cpp | 4 |
| 修改 | include/{Annotator,Tracker}.h | 2 |
| 修改 | src/{Annotator,Tracker}.cpp | 2 |
| 修改 | tests/test_{annotator,tracker,detection,geometry,counter}.cpp | 5 |
| 新建 | tests/test_{fps_monitor,smoother,slicer,compact_mask}.cpp | 4 |
| 修改 | tests/CMakeLists.txt | 1 |
| 新建 | tests/ui_test/ 目录（6个文件） | 6 |
| 修改 | examples/VisionInspector.{cpp,h} | 2 |
| 修改 | examples/i18n/{en-US,zh-CN}.json | 2 |
| **总计** | | **~33个文件** |
