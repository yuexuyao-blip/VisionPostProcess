// VisionInspector.h - 工业视觉检测 MainWindow
// 按工业UI设计规范实现：LEDStatus灯、E-STOP按钮、进度条、十字线、缩放
#pragma once

#include <QMainWindow>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QTableWidget>
#include <QStatusBar>
#include <QTimer>
#include <QListWidget>
#include "ONNXDetector.h"
#include <QScrollArea>
#include <QProgressBar>
#include <QGroupBox>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStringList>
#include <QCoreApplication>
#include <opencv2/opencv.hpp>
#include "Detection.h"
#include "Annotator.h"
#include "Counter.h"
#include "Tracker.h"
#include "Logger.h"
#include "FPSMonitor.h"
#include "DetectionsSmoother.h"
#include <QCheckBox>
#include <QPropertyAnimation>
#include <memory>

using namespace vpp;  // 使用vpp命名空间

// ============================================================================
// I18n - JSON-based internationalization (runtime language switching)
// Reads UTF-8 JSON files from i18n/ directory. No compiler encoding dependency.
// ============================================================================
class I18n {
public:
    static I18n& instance() {
        static I18n inst;
        return inst;
    }

    void load(const QString& langCode) {
        // 按优先级尝试多个路径（相对于可执行文件 → 相对于cwd → Qt资源）
        QStringList candidates = {
            QCoreApplication::applicationDirPath() + "/i18n/" + langCode + ".json",
            QString("i18n/%1.json").arg(langCode),
            QString(":/i18n/%1.json").arg(langCode),
        };
        QFile f;
        bool loaded = false;
        for (const auto& path : candidates) {
            f.setFileName(path);
            if (f.open(QIODevice::ReadOnly)) { loaded = true; break; }
        }
        if (!loaded) {
            VPP_LOG_WARN("Cannot load i18n file: " + langCode.toStdString());
            return;
        }
        auto doc = QJsonDocument::fromJson(f.readAll());
        strings_ = doc.object();
        currentLang_ = langCode;
        VPP_LOG_INFO("Loaded i18n: " + langCode.toStdString());
    }

    QString tr(const char* key) const {
        return strings_[QString::fromLatin1(key)].toString();
    }

    QString tr(const QString& key) const {
        return strings_[key].toString();
    }

    QString currentLang() const { return currentLang_; }

private:
    QJsonObject strings_;
    QString currentLang_ = "en-US";
};

class VisionInspector : public QMainWindow {
    Q_OBJECT

public:
    explicit VisionInspector(QWidget* parent = nullptr);
    ~VisionInspector() override;

    // For UI testing - exposes internals without changing behavior
    void runVisualTests(const QString& outputDir);
    void loadTestImage(const QString& path);  // Programmatic load, no dialog
    bool loadModelFromCli(const QString& path);  // CLI model loading

private slots:
    void onOpenImage();
    void onOpenVideo();
    void onStartDetection();
    void onStopDetection();
    void onExport();
    void onNextFrame();
    void onAnnotatorChanged(int index);
    void onClearZones();
    void onModeChanged(int index);
    void onEmergencyStop();
    void onLanguageChanged();
    void onTrackerChanged(int index);
    void onLoadModel();

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    // UI元素 - Toolbar
    QPushButton* openImageBtn_;
    QPushButton* openVideoBtn_;
    QPushButton* startBtn_;
    QPushButton* stopBtn_;
    QPushButton* exportBtn_;
    QPushButton* emergencyStopBtn_;  // E-STOP按钮
    QPushButton* languageBtn_;       // 语言切换按钮

    // UI元素 - 左面板
    QComboBox* modeCombo_;
    QComboBox* annotatorCombo_;
    QPushButton* clearZoneBtn_;
    QGroupBox* trackerGroup_;
    QComboBox* trackerCombo_;
    QGroupBox* smootherGroup_;
    QCheckBox* smootherCheck_;

    // UI元素 - 中心区
    QLabel* imageLabel_;
    QScrollArea* scrollArea_;

    // UI元素 - 右面板
    QTableWidget* resultsTable_;
    QListWidget* defectList_;
    QLabel* okLabel_;
    QLabel* ngLabel_;
    QLabel* cpkLabel_;
    QLabel* zoneCountLabel_;

    // UI元素 - 右面板分组
    QGroupBox* statsGroup_;
    QGroupBox* cpkGroup_;
    QGroupBox* zcGroup_;
    QGroupBox* resGroup_;
    QGroupBox* defGroup_;
    QGroupBox* modeGroup_;
    QGroupBox* annotGroup_;
    QGroupBox* zoneGroup_;

    // UI元素 - Status栏
    QStatusBar* statusBar_;
    QLabel* ledLabel_;            // LEDStatus指示灯
    QProgressBar* progressBar_;   // Progress条
    QLabel* statusFileLabel_;     // 图像信息
    QLabel* statusDetectLabel_;   // 检测数
    QLabel* statusTimeLabel_;     // 耗时
    QLabel* statusFpsLabel_;      // FPS

    // Status
    cv::Mat currentFrame_;
    cv::Mat annotatedFrame_;
    cv::VideoCapture videoCapture_;
    QTimer* timer_;
    bool isDetecting_;
    int frameCount_;
    double totalProcessTime_;
    bool emergencyStopped_;

    // 标注器 (插件式架构)
    std::vector<std::unique_ptr<IAnnotator>> annotators_;
    int currentAnnotatorIdx_;

    // 检测数据
    Detections currentDetections_;
    std::unique_ptr<ITracker> tracker_;
    ZoneManager zoneManager_;
    FPSMonitor fpsMonitor_;
    DetectionsSmoother smoother_;

    // 区域绘制
    std::vector<cv::Point> currentPolygon_;
    bool drawingZone_;

    // OK/NG统计
    int okCount_;
    int ngCount_;

    // 图像显示
    double zoomFactor_;       // 缩放因子(1.0=适应窗口)
    bool dragging_;           // 是否正在拖拽
    QPoint lastDragPos_;      // 上次拖拽位置
    bool showCrosshair_;     // 是否显示十字线

    // E-STOP脉动动画
    QPropertyAnimation* estopAnimation_;

    // 方法
    void setupUI();
    void applyStyle();
    void displayImage(const cv::Mat& image);
    void updateResultsTable();
    void updateStats();
    void updateLED(const QString& color);
    void retranslateUI();  // 运行时切换语言后重新设置所有界面文字
    Detections generateMockDetections(const cv::Mat& frame);
    
    // ONNX检测
    std::unique_ptr<ONNXDetector> onnxDetector_;
    QString modelPath_;
    QPushButton* loadModelBtn_;     // 加载ONNX模型按钮
    Detections runDetection(const cv::Mat& frame);
};
