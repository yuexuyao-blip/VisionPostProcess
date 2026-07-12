# VisionInspector 使用说明

## 启动
```bash
cd /Users/yuekuoming/code/VisionPostProcess/build2
./VisionInspector.app/Contents/MacOS/VisionInspector
```
或 Finder 双击 `VisionInspector.app`。

测试图片：`examples/data/samples/`（dog.jpeg / bus.jpg / zidane.jpg / people.jpg）

## 工具栏功能

| 按钮 | 功能 |
|------|------|
| Open Image | 打开图片（jpg/png/bmp/tif） |
| Open Video | 打开视频（mp4/avi） |
| Start | 开始检测（OpenCV边缘检测+标注） |
| Stop | 停止检测 |
| Export | 导出结果为CSV |
| 中文/EN | 中英文切换 |
| E-STOP | 急停按钮（LED变红，停止所有检测） |

## 左侧面板

### 检测模式
- **Simulate** — 模拟检测（OpenCV边缘检测+轮廓分析）
- **Zone Count** — 区域计数（鼠标画多边形→自动计数）
- **Line Count** — 越线计数

### 标注器（12种）
| 标注器 | 效果 |
|--------|------|
| Box | 矩形框+标签+置信度 |
| Round Box | 圆角框 |
| Ellipse | 椭圆 |
| Corner | 角标 |
| Triangle | 三角形 |
| Color | 颜色填充 |
| Icon | 图标 |
| Pixelate | 像素化 |
| Blur | 模糊 |
| Mask | 遮罩 |
| HeatMap | 热力图 |
| Rich Label | 富文本 |

### Tracker（跟踪器）
- IoU Tracker — 基于IoU跟踪
- ByteTrack — 多目标跟踪

### Smoother（平滑器）
勾选开启时间维度检测平滑（减少抖动）

### Clear Zones
清除所有检测区域

## 右侧面板

| 区域 | 说明 |
|------|------|
| OK/NG Stats | 合格/不合格计数 + 合格率 |
| CPK Stats | 过程能力指数 |
| Zone Count | 区域内目标计数 |
| Results | 检测详情表格（Type/Conf/X/Y/W/H/Status） |
| Defects | 缺陷列表 |

## 状态栏
- LED灯（绿=运行 黄=就绪 红=急停）
- 文件名 + 分辨率
- 检测数 / 耗时 / FPS
- 进度条

## 测试
```bash
# UI自动化测试（18项 + 截图报告）
QT_QPA_PLATFORM=offscreen ./VisionInspector.app/Contents/MacOS/VisionInspector --visual-test

# 单元测试（294项）
cd build2 && ctest --output-on-failure
```
