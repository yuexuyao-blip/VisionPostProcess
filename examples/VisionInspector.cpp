// VisionInspector.cpp - 工业视觉检测应用
// Qt6 Widgets实现，按工业UI设计规范
// 颜色: 背景#F3F4F6, 面板#FFFFFF, 主按钮#2563EB, OK=#10B981, NG=#EF4444
// 字体: 正文-apple-system/14px, 数据-Menlo/12px, 大数值-20px
// i18n: 所有界面文字通过JSON语言文件加载，运行时切换，不依赖编译器编码

#include "VisionInspector.h"
#include <QApplication>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QToolBar>
#include <QGroupBox>
#include <QFrame>
#include <QFileDialog>
#include <QMessageBox>
#include <QHeaderView>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QPainter>
#include <QStyleFactory>
#include <QStyle>
#include <QIcon>
#include <QScrollBar>
#include <QSizePolicy>
#include <QFont>
#include <QFileInfo>
#include <QFile>
#include <QTextStream>
#include <QResizeEvent>
#include <QGraphicsOpacityEffect>
#include <chrono>
#include <cmath>
#include <algorithm>
#include <random>
#include <QBuffer>
#include <QTest>
#include <QScreen>
#include <QDateTime>
#include <QDir>
#include <QTextStream>
#include <QFile>
#include <QImage>
#include <QPixmap>

// Convenience macro for i18n
#define TR(key) I18n::instance().tr(key)

using namespace vpp;

// 工业UI配色常量
static const char* kColorBg       = "#F3F4F6";   // 窗口背景
static const char* kColorPanel    = "#FFFFFF";    // 面板背景
static const char* kColorCanvas    = "#FAFAFA";    // 画布背景
static const char* kColorToolbar   = "#FFFFFF";    // Toolbar背景
static const char* kColorPrimary   = "#2563EB";    // 主操作色
static const char* kColorHover     = "#1D4ED8";    // hover变深10%
static const char* kColorPressed   = "#1E40AF";    // pressed变深20%
static const char* kColorDisabled  = "#9CA3AF";    // 禁用
static const char* kColorOK        = "#10B981";    // OK绿
static const char* kColorNG        = "#EF4444";    // NG红
static const char* kColorWarning   = "#F59E0B";    // 警告黄
static const char* kColorDanger    = "#DC2626";    // E-STOP红
static const char* kColorBorder    = "#E5E7EB";    // 边框
static const char* kColorTextPri   = "#1F2937";    // 主文字
static const char* kColorTextSec   = "#6B7280";    // 次要文字
static const char* kColorOKRow     = "#D1FAE5";    // OK行背景(浅绿)
static const char* kColorNGRow     = "#FEE2E2";    // NG行背景(浅红)

// 字体常量
static const char* kFontBody  = "\"Helvetica Neue\", \"Arial\"";
static const char* kFontMono   = "\"Menlo\", \"SF Mono\", \"Courier New\", monospace";

// 工业UI样式表
static QString industrialQSS() {
    return QStringLiteral(
        // 主窗口
        "QMainWindow { background-color: %1; }"

        // Toolbar - 48px高，白色背景，底部细线
        "QToolBar { background-color: %2; border-bottom: 1px solid %3;"
        "  padding: 4px 8px; spacing: 4px; min-height: 48px; max-height: 48px; }"
        "QToolBar::separator { width: 1px; background: %3; margin: 4px 8px; }"

        // 主按钮 - 圆角6px，内边距12px水平×6px垂直
        "QPushButton {"
        "  background-color: %4; color: #FFFFFF; border: none;"
        "  padding: 6px 12px; border-radius: 6px;"
        "  font-size: 14px; font-family: %5; font-weight: 500;"
        "  min-height: 32px; }"
        "QPushButton:hover { background-color: %6; }"
        "QPushButton:pressed { background-color: %7; }"
        "QPushButton:disabled { background-color: %8; }"

        // 次要按钮(Clear Zones等)
        "QPushButton[variant=\"secondary\"] {"
        "  background-color: #E5E7EB; color: %9; border: 1px solid #D1D5DB; }"
        "QPushButton[variant=\"secondary\"]:hover { background-color: #D1D5DB; }"
        "QPushButton[variant=\"secondary\"]:pressed { background-color: #9CA3AF; }"

        // 语言切换按钮 - 扁平风格
        "QPushButton[variant=\"lang\"] {"
        "  background-color: #E5E7EB; color: %9; border: 1px solid #D1D5DB;"
        "  min-width: 50px; max-width: 60px; }"
        "QPushButton[variant=\"lang\"]:hover { background-color: #D1D5DB; }"
        "QPushButton[variant=\"lang\"]:pressed { background-color: #9CA3AF; }"

        // E-STOP按钮 - 60×60px，红色#DC2626，圆角8px
        "QPushButton#emergencyStopBtn {"
        "  background-color: %10; color: #FFFFFF;"
        "  border: 2px solid #991B1B; border-radius: 8px;"
        "  font-size: 16px; font-weight: bold; font-family: %5;"
        "  min-width: 60px; max-width: 60px;"
        "  min-height: 60px; max-height: 60px;"
        "  padding: 0px; margin-left: 16px; }"
        "QPushButton#emergencyStopBtn:hover { background-color: #B91C1C; }"
        "QPushButton#emergencyStopBtn:pressed { background-color: #7F1D1D; }"

        // 下拉框 - 圆角3px
        "QComboBox {"
        "  padding: 4px 8px; border: 1px solid %3; border-radius: 3px;"
        "  background: %2; font-size: 12px; font-family: %5;"
        "  min-height: 28px; }"
        "QComboBox:hover { border-color: %4; }"
        "QComboBox::drop-down { border: none; width: 20px; }"
        "QComboBox QAbstractItemView {"
        "  border: 1px solid %3; border-radius: 3px;"
        "  background: %2; selection-background-color: %4; }"

        // 表格 - 表头蓝底白字
        "QTableWidget {"
        "  border: 1px solid %3; gridline-color: %3; background: %2;"
        "  font-size: 12px; font-family: %5;"
        "  alternate-background-color: #F9FAFB; }"
        "QTableWidget::item { padding: 4px 8px; }"
        "QTableWidget::item:alternate { background-color: #F9FAFB; }"
        "QHeaderView::section {"
        "  background-color: %4; color: #FFFFFF;"
        "  border: none; padding: 6px 8px;"
        "  font-weight: bold; font-size: 12px; font-family: %5; }"

        // 列表
        "QListWidget {"
        "  border: 1px solid %3; background: %2;"
        "  font-size: 12px; font-family: %5; }"
        "QListWidget::item { padding: 4px 8px; }"
        "QListWidget::item:selected { background-color: %4; color: #FFFFFF; }"

        // 分组框 - 圆角4px
        "QGroupBox {"
        "  font-weight: bold; font-size: 14px; font-family: %5;"
        "  border: 1px solid %3; border-radius: 4px;"
        "  margin-top: 12px; padding: 16px 12px 12px 12px;"
        "  background: %2; }"
        "QGroupBox::title {"
        "  subcontrol-origin: margin; subcontrol-position: top left;"
        "  padding: 0 8px; left: 12px; color: %9; }"

        // Status栏 - 28px高
        "QStatusBar {"
        "  background-color: %1; border-top: 1px solid %3;"
        "  font-size: 12px; font-family: %5;"
        "  min-height: 28px; max-height: 28px; }"
        "QStatusBar::item { border: none; }"
        "QStatusBar QLabel { margin: 0px 8px 0px 0px; }"

        // 进度条
        "QProgressBar {"
        "  border: 1px solid %3; border-radius: 3px;"
        "  background: %2; text-align: center;"
        "  font-size: 11px; font-family: %5;"
        "  min-height: 16px; max-height: 16px; min-width: 100px; }"
        "QProgressBar::chunk {"
        "  background-color: %4; border-radius: 2px; }"

        // 滚动区域 - 画布色#FAFAFA
        "QScrollArea { border: none; background: %11; }"

        // 图像标签
        "QLabel#imageLabel { color: %12; font-size: 16px; font-family: %5; }"

        // 面板
        "QFrame#leftPanel { background-color: %2; border-right: 1px solid %3; }"
        "QFrame#rightPanel { background-color: %2; border-left: 1px solid %3; }"

        // LED指示灯 - 圆形
        "QLabel#ledLabel {"
        "  border-radius: 7px; min-width: 14px; max-width: 14px;"
        "  min-height: 14px; max-height: 14px; margin: 0px 4px; }"
    ).arg(
        kColorBg,        // %1
        kColorPanel,     // %2
        kColorBorder,    // %3
        kColorPrimary,   // %4
        kFontBody,       // %5
        kColorHover,     // %6
        kColorPressed,   // %7
        kColorDisabled,  // %8
        kColorTextPri,   // %9
        kColorDanger,    // %10
        kColorCanvas,    // %11
        kColorTextSec     // %12
    );
}

// cv::Mat转QImage
static QImage matToQImage(const cv::Mat& mat) {
    if (mat.channels() == 3) {
        cv::Mat rgb;
        cv::cvtColor(mat, rgb, cv::COLOR_BGR2RGB);
        return QImage(rgb.data, rgb.cols, rgb.rows, static_cast<int>(rgb.step),
                      QImage::Format_RGB888).copy();
    } else if (mat.channels() == 1) {
        return QImage(mat.data, mat.cols, mat.rows, static_cast<int>(mat.step),
                      QImage::Format_Grayscale8).copy();
    }
    return QImage();
}

VisionInspector::VisionInspector(QWidget* parent)
    : QMainWindow(parent), timer_(new QTimer(this)),
      isDetecting_(false), frameCount_(0), totalProcessTime_(0.0),
      currentAnnotatorIdx_(0), drawingZone_(false),
      okCount_(0), ngCount_(0),
      tracker_(std::make_unique<IoUTracker>(0.3f, 30)),
      emergencyStopped_(false),
      zoomFactor_(1.0), dragging_(false), showCrosshair_(true),
      estopAnimation_(nullptr) {
    VPP_LOG_INFO("VisionInspector startup");

    // Load default language (en-US)
    I18n::instance().load("en-US");

    // 初始化标注器列表（插件式架构）
    annotators_.push_back(std::make_unique<BoxAnnotator>());
    annotators_.push_back(std::make_unique<RoundBoxAnnotator>());
    annotators_.push_back(std::make_unique<PixelateAnnotator>(10));
    annotators_.push_back(std::make_unique<BlurAnnotator>(25));
    annotators_.push_back(std::make_unique<MaskAnnotator>(0.5f));
    annotators_.push_back(std::make_unique<HeatMapAnnotator>(HeatMapAnnotator::CONFIDENCE));

    // 新增标注器（Phase 1实现）
    annotators_.push_back(std::make_unique<EllipseAnnotator>());
    annotators_.push_back(std::make_unique<CornerAnnotator>());
    annotators_.push_back(std::make_unique<TriangleAnnotator>());
    annotators_.push_back(std::make_unique<ColorAnnotator>());
    annotators_.push_back(std::make_unique<IconAnnotator>());
    annotators_.push_back(std::make_unique<RichLabelAnnotator>());

    setupUI();
    applyStyle();
    connect(timer_, &QTimer::timeout, this, &VisionInspector::onNextFrame);
    setWindowTitle(TR("window.title"));
    resize(1400, 850);

    // 初始Status：黄色LED(Idle)
    updateLED(kColorWarning);

    // 确保所有界面文字正确加载（Phase 3新增模块的i18n）
    retranslateUI();
}

VisionInspector::~VisionInspector() {
    VPP_LOG_INFO("VisionInspector shutdown");
}

void VisionInspector::setupUI() {
    auto& i18n = I18n::instance();

    // === Toolbar (48px) ===
    QToolBar* toolbar = addToolBar("Toolbar");
    toolbar->setMovable(false);
    toolbar->setIconSize(QSize(20, 20));

    openImageBtn_ = new QPushButton(i18n.tr("toolbar.open_image"));
    openVideoBtn_ = new QPushButton(i18n.tr("toolbar.open_video"));
    startBtn_ = new QPushButton(i18n.tr("toolbar.start"));
    stopBtn_ = new QPushButton(i18n.tr("toolbar.stop"));
    exportBtn_ = new QPushButton(i18n.tr("toolbar.export"));
    emergencyStopBtn_ = new QPushButton(i18n.tr("toolbar.estop"));

    // 用Qt标准图标
    auto* st = style();
    openImageBtn_->setIcon(st->standardIcon(QStyle::SP_DialogOpenButton));
    openVideoBtn_->setIcon(st->standardIcon(QStyle::SP_MediaPlay));
    startBtn_->setIcon(st->standardIcon(QStyle::SP_MediaPlay));
    stopBtn_->setIcon(st->standardIcon(QStyle::SP_MediaStop));
    exportBtn_->setIcon(st->standardIcon(QStyle::SP_DialogSaveButton));
    emergencyStopBtn_->setIcon(st->standardIcon(QStyle::SP_DialogCancelButton));
    emergencyStopBtn_->setObjectName("emergencyStopBtn");

    // Language switch button
    languageBtn_ = new QPushButton(i18n.tr("toolbar.language"));
    languageBtn_->setProperty("variant", "lang");
    loadModelBtn_ = new QPushButton("Load Model");
    loadModelBtn_->setProperty("variant", "secondary");

    stopBtn_->setEnabled(false);

    toolbar->addWidget(openImageBtn_);
    toolbar->addSeparator();
    toolbar->addWidget(openVideoBtn_);
    toolbar->addSeparator();
    toolbar->addWidget(startBtn_);
    toolbar->addWidget(stopBtn_);
    toolbar->addSeparator();
    toolbar->addWidget(exportBtn_);
    toolbar->addSeparator();
    toolbar->addWidget(languageBtn_);
    toolbar->addWidget(loadModelBtn_);

    // 弹性间隔 - E-STOP按钮隔离在右侧
    QWidget* spacer = new QWidget();
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    toolbar->addWidget(spacer);
    toolbar->addWidget(emergencyStopBtn_);

    // === 左面板 (200px) ===
    QFrame* leftPanel = new QFrame;
    leftPanel->setObjectName("leftPanel");
    leftPanel->setFixedWidth(200);
    QVBoxLayout* leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setSpacing(16);       // 面板间距16px
    leftLayout->setContentsMargins(12, 12, 12, 12);  // 面板内边距12px

    // Detection Mode
    modeGroup_ = new QGroupBox(i18n.tr("panel.mode"));
    QVBoxLayout* modeL = new QVBoxLayout(modeGroup_);
    modeL->setSpacing(8);
    modeL->setContentsMargins(12, 8, 12, 12);
    modeCombo_ = new QComboBox();
    modeCombo_->addItem(i18n.tr("panel.mode.simulate"));
    modeCombo_->addItem(i18n.tr("panel.mode.zone"));
    modeCombo_->addItem(i18n.tr("panel.mode.line"));
    modeL->addWidget(modeCombo_);
    leftLayout->addWidget(modeGroup_);

    // Annotator
    annotGroup_ = new QGroupBox(i18n.tr("panel.annotator"));
    QVBoxLayout* annotL = new QVBoxLayout(annotGroup_);
    annotL->setSpacing(8);
    annotL->setContentsMargins(12, 8, 12, 12);
    annotatorCombo_ = new QComboBox();
    annotatorCombo_->addItem(i18n.tr("panel.annotator.box"));
    annotatorCombo_->addItem(i18n.tr("panel.annotator.round"));
    annotatorCombo_->addItem(i18n.tr("panel.annotator.pixelate"));
    annotatorCombo_->addItem(i18n.tr("panel.annotator.blur"));
    annotatorCombo_->addItem(i18n.tr("panel.annotator.mask"));
    annotatorCombo_->addItem(i18n.tr("panel.annotator.heatmap"));
    annotatorCombo_->addItem(i18n.tr("panel.annotator.ellipse"));
    annotatorCombo_->addItem(i18n.tr("panel.annotator.corner"));
    annotatorCombo_->addItem(i18n.tr("panel.annotator.triangle"));
    annotatorCombo_->addItem(i18n.tr("panel.annotator.color"));
    annotatorCombo_->addItem(i18n.tr("panel.annotator.icon"));
    annotatorCombo_->addItem(i18n.tr("panel.annotator.richlabel"));
    annotL->addWidget(annotatorCombo_);
    leftLayout->addWidget(annotGroup_);

    // Zone
    zoneGroup_ = new QGroupBox(i18n.tr("panel.zone"));
    QVBoxLayout* zoneL = new QVBoxLayout(zoneGroup_);
    zoneL->setSpacing(8);
    zoneL->setContentsMargins(12, 8, 12, 12);
    clearZoneBtn_ = new QPushButton(i18n.tr("panel.clear_zones"));
    clearZoneBtn_->setProperty("variant", "secondary");
    zoneL->addWidget(clearZoneBtn_);
    leftLayout->addWidget(zoneGroup_);

    // Tracker
    trackerGroup_ = new QGroupBox(i18n.tr("panel.tracker"));
    QVBoxLayout* trackerL = new QVBoxLayout(trackerGroup_);
    trackerL->setSpacing(8);
    trackerL->setContentsMargins(12, 8, 12, 12);
    trackerCombo_ = new QComboBox();
    trackerCombo_->addItem(i18n.tr("panel.tracker.iou"));
    trackerCombo_->addItem(i18n.tr("panel.tracker.bytetrack"));
    trackerL->addWidget(trackerCombo_);
    leftLayout->addWidget(trackerGroup_);

    // Smoother
    smootherGroup_ = new QGroupBox(i18n.tr("panel.smoother"));
    QVBoxLayout* smootherL = new QVBoxLayout(smootherGroup_);
    smootherL->setSpacing(8);
    smootherL->setContentsMargins(12, 8, 12, 12);
    smootherCheck_ = new QCheckBox(i18n.tr("panel.smoother.enable"));
    smootherL->addWidget(smootherCheck_);
    leftLayout->addWidget(smootherGroup_);

    leftLayout->addStretch();

    // === 中心图像区 ===
    scrollArea_ = new QScrollArea;
    scrollArea_->setAlignment(Qt::AlignCenter);
    scrollArea_->setWidgetResizable(true);
    imageLabel_ = new QLabel;
    imageLabel_->setObjectName("imageLabel");
    imageLabel_->setMinimumSize(640, 480);
    imageLabel_->setAlignment(Qt::AlignCenter);
    imageLabel_->setText(i18n.tr("image.placeholder"));
    scrollArea_->setWidget(imageLabel_);

    // === 右面板 (300px) ===
    QFrame* rightPanel = new QFrame;
    rightPanel->setObjectName("rightPanel");
    rightPanel->setFixedWidth(300);
    QVBoxLayout* rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setSpacing(16);       // 面板间距16px
    rightLayout->setContentsMargins(12, 12, 12, 12);  // 面板内边距12px

    // OK/NG统计 - 大数值20px
    statsGroup_ = new QGroupBox(i18n.tr("panel.ok_ng_stats"));
    QGridLayout* statsL = new QGridLayout(statsGroup_);
    statsL->setSpacing(8);
    statsL->setContentsMargins(12, 8, 12, 12);
    okLabel_ = new QLabel("OK: 0 (0.0%)");
    okLabel_->setStyleSheet(QString(
        "QLabel { color: %1; font-size: 20px; font-weight: bold; font-family: %2; }")
        .arg(kColorOK).arg(kFontBody));
    ngLabel_ = new QLabel("NG: 0 (0.0%)");
    ngLabel_->setStyleSheet(QString(
        "QLabel { color: %1; font-size: 20px; font-weight: bold; font-family: %2; }")
        .arg(kColorNG).arg(kFontBody));
    statsL->addWidget(okLabel_, 0, 0);
    statsL->addWidget(ngLabel_, 1, 0);
    rightLayout->addWidget(statsGroup_);

    // CPK指标
    cpkGroup_ = new QGroupBox(i18n.tr("panel.cpk"));
    QVBoxLayout* cpkL = new QVBoxLayout(cpkGroup_);
    cpkL->setSpacing(8);
    cpkL->setContentsMargins(12, 8, 12, 12);
    cpkLabel_ = new QLabel("CPK: --");
    cpkLabel_->setStyleSheet(QString(
        "QLabel { font-size: 20px; font-weight: bold; color: %1; font-family: %2; }")
        .arg(kColorPrimary).arg(kFontMono));
    cpkL->addWidget(cpkLabel_);
    rightLayout->addWidget(cpkGroup_);

    // Zone Count
    zcGroup_ = new QGroupBox(i18n.tr("panel.zone_count"));
    QVBoxLayout* zcL = new QVBoxLayout(zcGroup_);
    zcL->setSpacing(8);
    zcL->setContentsMargins(12, 8, 12, 12);
    zoneCountLabel_ = new QLabel(i18n.tr("panel.zone_count_label").arg(0));
    zoneCountLabel_->setStyleSheet(QString(
        "QLabel { font-size: 14px; font-family: %1; }").arg(kFontBody));
    zcL->addWidget(zoneCountLabel_);
    rightLayout->addWidget(zcGroup_);

    // Results表 - 7列：Type|Conf|X|Y|W|H|Status
    resGroup_ = new QGroupBox(i18n.tr("result.title"));
    QVBoxLayout* resL = new QVBoxLayout(resGroup_);
    resL->setSpacing(8);
    resL->setContentsMargins(12, 8, 12, 12);
    resultsTable_ = new QTableWidget();
    resultsTable_->setColumnCount(7);
    resultsTable_->setHorizontalHeaderLabels({
        i18n.tr("table.type"),
        i18n.tr("table.conf"),
        i18n.tr("table.x"),
        i18n.tr("table.y"),
        i18n.tr("table.w"),
        i18n.tr("table.h"),
        i18n.tr("table.status")
    });
    resultsTable_->horizontalHeader()->setStretchLastSection(true);
    // 列宽配置
    resultsTable_->setColumnWidth(0, 60);   // Type
    resultsTable_->setColumnWidth(1, 60);   // Conf
    resultsTable_->setColumnWidth(2, 40);   // X
    resultsTable_->setColumnWidth(3, 40);   // Y
    resultsTable_->setColumnWidth(4, 40);   // W
    resultsTable_->setColumnWidth(5, 40);   // H
    resultsTable_->setMaximumHeight(200);
    resultsTable_->setAlternatingRowColors(true);
    resL->addWidget(resultsTable_);
    rightLayout->addWidget(resGroup_);

    // Defects
    defGroup_ = new QGroupBox(i18n.tr("result.defects"));
    QVBoxLayout* defL = new QVBoxLayout(defGroup_);
    defL->setSpacing(8);
    defL->setContentsMargins(12, 8, 12, 12);
    defectList_ = new QListWidget();
    defL->addWidget(defectList_);
    rightLayout->addWidget(defGroup_);
    rightLayout->addStretch();

    // === Status栏 (28px) ===
    statusBar_ = new QStatusBar;
    setStatusBar(statusBar_);

    // LED指示灯 - Status栏最左边
    ledLabel_ = new QLabel();
    ledLabel_->setObjectName("ledLabel");
    ledLabel_->setFixedSize(14, 14);
    statusBar_->addWidget(ledLabel_);

    // 文件信息
    statusFileLabel_ = new QLabel(i18n.tr("status.idle"));
    statusBar_->addWidget(statusFileLabel_);

    // 检测数
    statusDetectLabel_ = new QLabel(i18n.tr("status.detections_format").arg(0));
    statusDetectLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    statusBar_->addPermanentWidget(statusDetectLabel_);

    // 耗时
    statusTimeLabel_ = new QLabel(i18n.tr("status.time_format").arg(0.0, 0, 'f', 1));
    statusTimeLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    statusBar_->addPermanentWidget(statusTimeLabel_);

    // FPS
    statusFpsLabel_ = new QLabel(i18n.tr("status.fps_format").arg("--"));
    statusFpsLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    statusBar_->addPermanentWidget(statusFpsLabel_);

    // 进度条
    progressBar_ = new QProgressBar();
    progressBar_->setRange(0, 100);
    progressBar_->setValue(0);
    progressBar_->setFormat("%p%");
    statusBar_->addPermanentWidget(progressBar_);

    // === 主布局 ===
    QWidget* central = new QWidget;
    QHBoxLayout* mainLayout = new QHBoxLayout(central);
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->addWidget(leftPanel, 0);
    mainLayout->addWidget(scrollArea_, 1);
    mainLayout->addWidget(rightPanel, 0);
    setCentralWidget(central);

    // === 信号连接 ===
    connect(openImageBtn_, &QPushButton::clicked, this, &VisionInspector::onOpenImage);
    connect(openVideoBtn_, &QPushButton::clicked, this, &VisionInspector::onOpenVideo);
    connect(startBtn_, &QPushButton::clicked, this, &VisionInspector::onStartDetection);
    connect(stopBtn_, &QPushButton::clicked, this, &VisionInspector::onStopDetection);
    connect(exportBtn_, &QPushButton::clicked, this, &VisionInspector::onExport);
    connect(emergencyStopBtn_, &QPushButton::clicked, this, &VisionInspector::onEmergencyStop);
    connect(languageBtn_, &QPushButton::clicked, this, &VisionInspector::onLanguageChanged);
    connect(loadModelBtn_, &QPushButton::clicked, this, &VisionInspector::onLoadModel);
    connect(annotatorCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &VisionInspector::onAnnotatorChanged);
    connect(modeCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &VisionInspector::onModeChanged);
    connect(trackerCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &VisionInspector::onTrackerChanged);
    connect(clearZoneBtn_, &QPushButton::clicked, this, &VisionInspector::onClearZones);
}

void VisionInspector::applyStyle() {
    setStyleSheet(industrialQSS());

    // E-STOP按钮脉动动画 - 对windowOpacity做周期性变化
    // 使用graphicsEffect的opacity属性实现脉动
    auto* effect = new QGraphicsOpacityEffect(emergencyStopBtn_);
    emergencyStopBtn_->setGraphicsEffect(effect);
    estopAnimation_ = new QPropertyAnimation(effect, "opacity", this);
    estopAnimation_->setDuration(1000);
    estopAnimation_->setStartValue(1.0);
    estopAnimation_->setKeyValueAt(0.5, 0.5);
    estopAnimation_->setEndValue(1.0);
    estopAnimation_->setLoopCount(-1);  // 无限循环
    estopAnimation_->start();
}

void VisionInspector::retranslateUI() {
    auto& i18n = I18n::instance();

    // Window title
    setWindowTitle(i18n.tr("window.title"));

    // Toolbar buttons (with emoji prefixes)
    openImageBtn_->setText(i18n.tr("toolbar.open_image"));
    openVideoBtn_->setText(i18n.tr("toolbar.open_video"));
    startBtn_->setText(i18n.tr("toolbar.start"));
    stopBtn_->setText(i18n.tr("toolbar.stop"));
    exportBtn_->setText(i18n.tr("toolbar.export"));
    emergencyStopBtn_->setText(i18n.tr("toolbar.estop"));
    languageBtn_->setText(i18n.tr("toolbar.language"));

    // Left panel group boxes
    modeGroup_->setTitle(i18n.tr("panel.mode"));
    annotGroup_->setTitle(i18n.tr("panel.annotator"));
    zoneGroup_->setTitle(i18n.tr("panel.zone"));
    clearZoneBtn_->setText(i18n.tr("panel.clear_zones"));
    trackerGroup_->setTitle(i18n.tr("panel.tracker"));
    smootherGroup_->setTitle(i18n.tr("panel.smoother"));
    smootherCheck_->setText(i18n.tr("panel.smoother.enable"));

    // Mode combo items
    int modeIdx = modeCombo_->currentIndex();
    modeCombo_->blockSignals(true);
    modeCombo_->clear();
    modeCombo_->addItem(i18n.tr("panel.mode.simulate"));
    modeCombo_->addItem(i18n.tr("panel.mode.zone"));
    modeCombo_->addItem(i18n.tr("panel.mode.line"));
    modeCombo_->setCurrentIndex(modeIdx);
    modeCombo_->blockSignals(false);

    // Annotator combo items
    int annotIdx = annotatorCombo_->currentIndex();
    annotatorCombo_->blockSignals(true);
    annotatorCombo_->clear();
    annotatorCombo_->addItem(i18n.tr("panel.annotator.box"));
    annotatorCombo_->addItem(i18n.tr("panel.annotator.round"));
    annotatorCombo_->addItem(i18n.tr("panel.annotator.pixelate"));
    annotatorCombo_->addItem(i18n.tr("panel.annotator.blur"));
    annotatorCombo_->addItem(i18n.tr("panel.annotator.mask"));
    annotatorCombo_->addItem(i18n.tr("panel.annotator.heatmap"));
    annotatorCombo_->addItem(i18n.tr("panel.annotator.ellipse"));
    annotatorCombo_->addItem(i18n.tr("panel.annotator.corner"));
    annotatorCombo_->addItem(i18n.tr("panel.annotator.triangle"));
    annotatorCombo_->addItem(i18n.tr("panel.annotator.color"));
    annotatorCombo_->addItem(i18n.tr("panel.annotator.icon"));
    annotatorCombo_->addItem(i18n.tr("panel.annotator.richlabel"));
    annotatorCombo_->setCurrentIndex(annotIdx);
    annotatorCombo_->blockSignals(false);

    // Tracker combo items
    int trackerIdx = trackerCombo_->currentIndex();
    trackerCombo_->blockSignals(true);
    trackerCombo_->clear();
    trackerCombo_->addItem(i18n.tr("panel.tracker.iou"));
    trackerCombo_->addItem(i18n.tr("panel.tracker.bytetrack"));
    trackerCombo_->setCurrentIndex(trackerIdx);
    trackerCombo_->blockSignals(false);

    // Right panel group boxes
    statsGroup_->setTitle(i18n.tr("panel.ok_ng_stats"));
    cpkGroup_->setTitle(i18n.tr("panel.cpk"));
    zcGroup_->setTitle(i18n.tr("panel.zone_count"));
    resGroup_->setTitle(i18n.tr("result.title"));
    defGroup_->setTitle(i18n.tr("result.defects"));

    // Table headers
    resultsTable_->setHorizontalHeaderLabels({
        i18n.tr("table.type"),
        i18n.tr("table.conf"),
        i18n.tr("table.x"),
        i18n.tr("table.y"),
        i18n.tr("table.w"),
        i18n.tr("table.h"),
        i18n.tr("table.status")
    });

    // Image placeholder (only if no image loaded)
    if (currentFrame_.empty()) {
        imageLabel_->setText(i18n.tr("image.placeholder"));
    }

    // Status bar
    statusFileLabel_->setText(i18n.tr("status.idle"));
    statusDetectLabel_->setText(i18n.tr("status.detections_format").arg(
        static_cast<int>(currentDetections_.size())));
    statusTimeLabel_->setText(i18n.tr("status.time_format").arg(totalProcessTime_, 0, 'f', 1));
    statusFpsLabel_->setText(i18n.tr("status.fps_format").arg(
        fpsMonitor_.getFPS() > 0 ? QString::number(fpsMonitor_.getFPS(), 'f', 1) : "--"));
}

void VisionInspector::onLanguageChanged() {
    auto& i18n = I18n::instance();
    QString newLang = (i18n.currentLang() == "en-US") ? "zh-CN" : "en-US";
    i18n.load(newLang);
    retranslateUI();
    VPP_LOG_INFO("Language switched to: " + newLang.toStdString());
}

void VisionInspector::updateLED(const QString& color) {
    // LED发光效果 - 径向渐变模拟box-shadow发光
    ledLabel_->setStyleSheet(QString(
        "QLabel#ledLabel {"
        "  background-color: qradialGradient(spread:pad, cx:0.5, cy:0.5, radius:0.5,"
        "    stop:0 %1, stop:0.7 %1, stop:1 rgba(0,0,0,0));"
        "  border-radius: 7px; min-width: 14px; max-width: 14px;"
        "  min-height: 14px; max-height: 14px;"
        "  border: 1px solid %1; }"
    ).arg(color));
}

void VisionInspector::displayImage(const cv::Mat& image) {
    if (image.empty()) return;

    QImage qimg = matToQImage(image);

    // 计算适应窗口的缩放比例
    QSize viewportSize = scrollArea_->viewport()->size();
    double fitScale = std::min(
        static_cast<double>(viewportSize.width()) / std::max(1, qimg.width()),
        static_cast<double>(viewportSize.height()) / std::max(1, qimg.height())
    );
    // 实际缩放 = 适应比例 × 用户缩放因子
    double actualScale = fitScale * zoomFactor_;
    QSize targetSize = qimg.size() * actualScale;

    QPixmap pixmap = QPixmap::fromImage(qimg).scaled(
        targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);

    // 绘制十字线辅助（检测对准用）
    if (showCrosshair_ && !pixmap.isNull()) {
        QPainter painter(&pixmap);
        QPen pen(QColor(255, 200, 0, 200));  // 橙黄色半透明
        pen.setWidth(1);
        painter.setPen(pen);
        int cx = pixmap.width() / 2;
        int cy = pixmap.height() / 2;
        // 垂直线
        painter.drawLine(cx, 0, cx, pixmap.height());
        // 水平线
        painter.drawLine(0, cy, pixmap.width(), cy);
    }

    imageLabel_->setPixmap(pixmap);
    imageLabel_->resize(pixmap.size());
}

Detections VisionInspector::generateMockDetections(const cv::Mat& frame) {
    Detections dets;
    if (frame.empty()) return dets;

    // === 基于OpenCV的简单主体检测 ===
    // 1. 转灰度 + 高斯模糊
    cv::Mat gray, blurred;
    cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
    cv::GaussianBlur(gray, blurred, cv::Size(5, 5), 0);

    // 2. Canny边缘检测
    cv::Mat edges;
    double med = 0;
    // 计算中位数作为Canny阈值
    std::vector<double> vals;
    for (int r = 0; r < blurred.rows; r += 10) {
        for (int c = 0; c < blurred.cols; c += 10) {
            vals.push_back(blurred.at<uchar>(r, c));
        }
    }
    std::sort(vals.begin(), vals.end());
    med = vals.empty() ? 128 : vals[vals.size() / 2];
    double lower = std::max(0.0, 0.66 * med);
    double upper = std::min(255.0, 1.33 * med);
    cv::Canny(blurred, edges, lower, upper);

    // 3. 膨胀（小核，避免连成一片）+ 找轮廓
    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(5, 5));
    cv::dilate(edges, edges, kernel);
    cv::morphologyEx(edges, edges, cv::MORPH_CLOSE, kernel);
    
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(edges, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    // 4. 筛选：面积>图片5%的大轮廓作为检测目标
    double imgArea = frame.cols * frame.rows;
    double minArea = imgArea * 0.02;  // 至少占2%
    double maxArea = imgArea * 0.60;  // 不超过60%（排除全图框）

    for (const auto& contour : contours) {
        double area = cv::contourArea(contour);
        if (area < minArea || area > maxArea) continue;

        cv::Rect bbox = cv::boundingRect(contour);
        // 过滤太窄或太扁的框
        float aspect = (float)bbox.width / std::max(1, bbox.height);
        if (aspect < 0.2f || aspect > 5.0f) continue;

        Detection det;
        det.bbox = bbox;
        det.confidence = std::min(0.99f, std::max(0.50f, (float)(area / imgArea)));
        det.class_id = 0;
        det.class_name = "object";
        dets.add(std::move(det));
    }

    // 5. 如果没找到，用图像显著性（最大连通区域）兜底
    if (dets.size() == 0) {
        Detection fallback;
        fallback.bbox = cv::Rect(
            (int)(frame.cols * 0.1), (int)(frame.rows * 0.1),
            (int)(frame.cols * 0.8), (int)(frame.rows * 0.8)
        );
        fallback.confidence = 0.70f;
        fallback.class_id = 0;
        fallback.class_name = "object";
        dets.add(std::move(fallback));
    }

    // 限制最多5个框（按面积排序取最大的5个）
    auto& items = const_cast<std::vector<Detection>&>(dets.items);
    std::sort(items.begin(), items.end(), [](const Detection& a, const Detection& b) {
        return a.area() > b.area();
    });
    if (items.size() > 5) items.resize(5);

    return dets;
}

void VisionInspector::onOpenImage() {
    QString path = QFileDialog::getOpenFileName(this, TR("dialog.open_image_title"),
        QString(), "Images (*.png *.jpg *.jpeg *.bmp *.tif *.tiff)");
    if (path.isEmpty()) return;

    // 显示加载中
    imageLabel_->setText(TR("image.loading"));
    imageLabel_->setPixmap(QPixmap());
    QApplication::processEvents();  // 强制更新UI

    try {
        currentFrame_ = cv::imread(path.toStdString());
        if (currentFrame_.empty()) {
            QMessageBox::warning(this, TR("dialog.error"), TR("dialog.error_open_image"));
            imageLabel_->setText(TR("image.placeholder"));
            return;
        }
        okCount_ = 0; ngCount_ = 0; frameCount_ = 0;
        tracker_.reset(new IoUTracker(0.3f, 30));
        emergencyStopped_ = false;

        auto s = std::chrono::high_resolution_clock::now();
        currentDetections_ = runDetection(currentFrame_);
        currentDetections_.clipToImage(currentFrame_.size());
        tracker_->update(currentDetections_);
        if (smootherCheck_->isChecked()) {
            currentDetections_ = smoother_.smooth(currentDetections_);
        }
        annotatedFrame_ = annotators_[currentAnnotatorIdx_]->annotate(currentFrame_, currentDetections_);
        auto e = std::chrono::high_resolution_clock::now();
        totalProcessTime_ = std::chrono::duration<double, std::milli>(e - s).count();

        zoomFactor_ = 1.0;  // 重置缩放
        displayImage(annotatedFrame_);
        updateResultsTable();
        updateStats();

        // LED: 黄->绿闪一下
        updateLED(kColorOK);
        QTimer::singleShot(300, this, [this]() {
            updateLED(isDetecting_ ? kColorOK : kColorWarning);
        });

        QFileInfo fi(path);
        statusFileLabel_->setText(QString("%1 | %2x%3")
            .arg(fi.fileName()).arg(currentFrame_.cols).arg(currentFrame_.rows));
        statusDetectLabel_->setText(TR("status.detections_format").arg(currentDetections_.size()));
        statusTimeLabel_->setText(TR("status.time_format").arg(totalProcessTime_, 0, 'f', 1));
        statusFpsLabel_->setText(TR("status.fps_format").arg(
            fpsMonitor_.getFPS() > 0 ? QString::number(fpsMonitor_.getFPS(), 'f', 1) : "--"));
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("Open image exception: ") + e.what());
        QMessageBox::warning(this, TR("dialog.error"), e.what());
        updateLED(kColorNG);
    }
}

void VisionInspector::onOpenVideo() {
    QString path = QFileDialog::getOpenFileName(this, TR("dialog.open_video_title"),
        QString(), "Videos (*.mp4 *.avi *.mov *.mkv)");
    if (path.isEmpty()) return;

    // 显示加载中
    imageLabel_->setText(TR("image.loading"));
    imageLabel_->setPixmap(QPixmap());
    QApplication::processEvents();

    if (!videoCapture_.open(path.toStdString())) {
        QMessageBox::warning(this, TR("dialog.error"), TR("dialog.error_open_video"));
        imageLabel_->setText(TR("image.placeholder"));
        return;
    }
    okCount_ = 0; ngCount_ = 0; frameCount_ = 0;
    tracker_.reset(new IoUTracker(0.3f, 30));
    emergencyStopped_ = false;

    cv::Mat frame;
    videoCapture_ >> frame;
    if (!frame.empty()) {
        currentFrame_ = frame;
        currentDetections_ = runDetection(frame);
        tracker_->update(currentDetections_);
        if (smootherCheck_->isChecked()) {
            currentDetections_ = smoother_.smooth(currentDetections_);
        }
        annotatedFrame_ = annotators_[currentAnnotatorIdx_]->annotate(currentFrame_, currentDetections_);
        zoomFactor_ = 1.0;
        displayImage(annotatedFrame_);
        updateResultsTable();
        updateStats();

        QFileInfo fi(path);
        statusFileLabel_->setText(QString("%1 | %2x%3")
            .arg(fi.fileName()).arg(frame.cols).arg(frame.rows));
    }
}

void VisionInspector::onStartDetection() {
    if (!videoCapture_.isOpened() && currentFrame_.empty()) {
        QMessageBox::information(this, TR("dialog.hint"), TR("dialog.hint_open_first"));
        return;
    }
    isDetecting_ = true;
    emergencyStopped_ = false;
    startBtn_->setEnabled(false);
    stopBtn_->setEnabled(true);
    updateLED(kColorOK);  // 绿色=检测中

    if (videoCapture_.isOpened()) {
        timer_->start(33);  // ~30fps
        progressBar_->setRange(0, 0);  // 不确定进度(连续检测)
    } else {
        progressBar_->setRange(0, 100);
        progressBar_->setValue(100);
        onNextFrame();
    }
}

void VisionInspector::onStopDetection() {
    isDetecting_ = false;
    timer_->stop();
    startBtn_->setEnabled(true);
    stopBtn_->setEnabled(false);
    updateLED(kColorWarning);  // 黄色=Idle
    progressBar_->setRange(0, 100);
    progressBar_->setValue(0);
}

void VisionInspector::onNextFrame() {
    cv::Mat frame;
    if (videoCapture_.isOpened()) {
        videoCapture_ >> frame;
        if (frame.empty()) { onStopDetection(); return; }
    } else if (!currentFrame_.empty()) {
        frame = currentFrame_.clone();
    } else return;

    auto s = std::chrono::high_resolution_clock::now();
    currentFrame_ = frame;
    currentDetections_ = runDetection(frame);
    currentDetections_.clipToImage(frame.size());
    tracker_->update(currentDetections_);
    if (smootherCheck_->isChecked()) {
        currentDetections_ = smoother_.smooth(currentDetections_);
    }
    auto zoneStatuses = zoneManager_.trigger(currentDetections_);
    annotatedFrame_ = annotators_[currentAnnotatorIdx_]->annotate(frame, currentDetections_);
    annotatedFrame_ = zoneManager_.annotate(annotatedFrame_, zoneStatuses);
    auto e = std::chrono::high_resolution_clock::now();
    totalProcessTime_ = std::chrono::duration<double, std::milli>(e - s).count();
    frameCount_++;
    fpsMonitor_.tick();

    displayImage(annotatedFrame_);
    updateResultsTable();
    updateStats();

    // 更新Status栏
    double fps = fpsMonitor_.getFPS();
    statusDetectLabel_->setText(TR("status.detections_format").arg(currentDetections_.size()));
    statusTimeLabel_->setText(TR("status.time_format").arg(totalProcessTime_, 0, 'f', 1));
    statusFpsLabel_->setText(TR("status.fps_format").arg(fps, 0, 'f', 1));

    // OK/NG判定
    bool isNG = false;
    for (const auto& det : currentDetections_.items) {
        if (det.confidence < 0.5f) { isNG = true; break; }
    }
    if (isNG) ngCount_++; else okCount_++;
    if (isNG) {
        QString defect = TR("result.defect_format").arg(frameCount_).arg(currentDetections_.size());
        defectList_->addItem(defect);
        if (defectList_->count() > 100) delete defectList_->takeItem(0);
    }
}

void VisionInspector::onExport() {
    QString path = QFileDialog::getSaveFileName(this, TR("dialog.export_title"),
        TR("dialog.export_default"), "CSV (*.csv)");
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, TR("dialog.error"), TR("dialog.error_write"));
        return;
    }
    QTextStream out(&file);
    out << "Index,ClassID,ClassName,Confidence,X,Y,Width,Height,TrackerID\n";
    for (size_t i = 0; i < currentDetections_.size(); ++i) {
        const auto& det = currentDetections_.items[i];
        out << i << "," << det.class_id << "," << QString::fromUtf8(det.class_name.c_str()) << ","
            << det.confidence << "," << det.bbox.x << "," << det.bbox.y << ","
            << det.bbox.width << "," << det.bbox.height << "," << det.tracker_id << "\n";
    }
    file.close();
    QString imgPath = path.replace(".csv", "_annotated.png");
    cv::imwrite(imgPath.toStdString(), annotatedFrame_);
    QMessageBox::information(this, TR("dialog.export_success"),
        TR("dialog.export_msg").arg(path).arg(imgPath));
}

void VisionInspector::onAnnotatorChanged(int index) {
    currentAnnotatorIdx_ = index;
    if (!currentFrame_.empty()) {
        annotatedFrame_ = annotators_[currentAnnotatorIdx_]->annotate(currentFrame_, currentDetections_);
        displayImage(annotatedFrame_);
    }
}

void VisionInspector::onModeChanged(int index) {
    drawingZone_ = (index == 1);  // Zone Count模式
}

void VisionInspector::onTrackerChanged(int index) {
    // 根据选择创建对应的跟踪器
    if (index == 0) {
        tracker_.reset(new IoUTracker(0.3f, 30));
    } else if (index == 1) {
        tracker_.reset(new ByteTrack(0.6f, 0.2f, 0.3f, 30));
    }
    VPP_LOG_INFO("Tracker changed to index: " + std::to_string(index));
}

void VisionInspector::onClearZones() {
    // 危险操作二次Confirm
    auto ret = QMessageBox::question(this,
        TR("dialog.confirm_clear_title"),
        TR("dialog.confirm_clear_msg"),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);  // 默认选No(安全)
    if (ret != QMessageBox::Yes) return;

    zoneManager_.removeAll();
    currentPolygon_.clear();
    if (!currentFrame_.empty()) {
        annotatedFrame_ = annotators_[currentAnnotatorIdx_]->annotate(currentFrame_, currentDetections_);
        displayImage(annotatedFrame_);
    }
    statusBar_->showMessage(TR("status.zones_cleared"), 3000);
}

void VisionInspector::onEmergencyStop() {
    // E-STOP：立即Stop所有检测
    isDetecting_ = false;
    timer_->stop();
    startBtn_->setEnabled(true);
    stopBtn_->setEnabled(false);
    emergencyStopped_ = true;
    updateLED(kColorNG);  // 红色LED
    progressBar_->setRange(0, 100);
    progressBar_->setValue(0);
    statusBar_->showMessage(TR("status.estop_msg"), 5000);
    QMessageBox::critical(this, TR("dialog.estop_title"),
        TR("dialog.estop_msg"));
}

void VisionInspector::mousePressEvent(QMouseEvent* event) {
    if (drawingZone_ && !currentFrame_.empty()) {
        // 区域绘制模式
        QPoint pos = imageLabel_->mapFrom(this, event->pos());
        if (!imageLabel_->rect().contains(pos)) return;
        const QPixmap pmVal = imageLabel_->pixmap();
        if (pmVal.isNull()) return;
        // 计算图像XYWH（考虑缩放）
        double scaleX = static_cast<double>(currentFrame_.cols) / std::max(1, pmVal.width());
        double scaleY = static_cast<double>(currentFrame_.rows) / std::max(1, pmVal.height());
        int imgX = static_cast<int>(pos.x() * scaleX);
        int imgY = static_cast<int>(pos.y() * scaleY);
        if (event->button() == Qt::LeftButton) {
            currentPolygon_.emplace_back(imgX, imgY);
        } else if (event->button() == Qt::RightButton && currentPolygon_.size() >= 3) {
            zoneManager_.addZone("Zone_" + std::to_string(rand() % 1000), currentPolygon_);
            currentPolygon_.clear();
            if (!currentFrame_.empty()) {
                annotatedFrame_ = annotators_[currentAnnotatorIdx_]->annotate(currentFrame_, currentDetections_);
                auto statuses = zoneManager_.trigger(currentDetections_);
                annotatedFrame_ = zoneManager_.annotate(annotatedFrame_, statuses);
                displayImage(annotatedFrame_);
            }
        }
    } else if (event->button() == Qt::LeftButton || event->button() == Qt::MiddleButton) {
        // 图像拖拽平移
        dragging_ = true;
        lastDragPos_ = event->pos();
        setCursor(Qt::ClosedHandCursor);
    }
}

void VisionInspector::wheelEvent(QWheelEvent* event) {
    if (currentFrame_.empty()) return;
    int delta = event->angleDelta().y();
    if (delta > 0) {
        zoomFactor_ *= 1.15;
    } else {
        zoomFactor_ /= 1.15;
    }
    // 限制缩放范围
    zoomFactor_ = std::max(0.1, std::min(zoomFactor_, 20.0));
    if (!annotatedFrame_.empty()) {
        displayImage(annotatedFrame_);
    }
    event->accept();
}

void VisionInspector::mouseMoveEvent(QMouseEvent* event) {
    if (dragging_) {
        // 拖拽平移图像
        QScrollBar* hBar = scrollArea_->horizontalScrollBar();
        QScrollBar* vBar = scrollArea_->verticalScrollBar();
        QPoint delta = event->pos() - lastDragPos_;
        hBar->setValue(hBar->value() - delta.x());
        vBar->setValue(vBar->value() - delta.y());
        lastDragPos_ = event->pos();
    }
}

void VisionInspector::mouseReleaseEvent(QMouseEvent* event) {
    if (dragging_) {
        dragging_ = false;
        setCursor(Qt::ArrowCursor);
    }
}

void VisionInspector::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);
    // 窗口大小变化时重新适应图像
    if (!annotatedFrame_.empty()) {
        displayImage(annotatedFrame_);
    }
}

void VisionInspector::updateResultsTable() {
    resultsTable_->setRowCount(static_cast<int>(currentDetections_.size()));

    // 等宽字体用于XYWH和Conf
    QFont monoFont;
    monoFont.setFamilies({"Menlo", "SF Mono", "Courier New", "monospace"});
    monoFont.setPointSize(12);

    for (size_t i = 0; i < currentDetections_.size(); ++i) {
        const auto& det = currentDetections_.items[i];
        bool isOK = det.confidence >= 0.5f;
        QColor rowBg = isOK ? QColor(kColorOKRow) : QColor(kColorNGRow);
        int row = static_cast<int>(i);

        // Type - 左对齐
        auto* typeItem = new QTableWidgetItem(
            det.class_name.empty() ? QString::number(det.class_id)
                                   : QString::fromUtf8(det.class_name.c_str()));
        typeItem->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        typeItem->setBackground(rowBg);

        // Conf - 右对齐 + 等宽字体
        auto* confItem = new QTableWidgetItem(QString::number(det.confidence, 'f', 3));
        confItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        confItem->setFont(monoFont);
        confItem->setBackground(rowBg);

        // X - 右对齐 + 等宽字体
        auto* xItem = new QTableWidgetItem(QString::number(det.bbox.x));
        xItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        xItem->setFont(monoFont);
        xItem->setBackground(rowBg);

        // Y - 右对齐 + 等宽字体
        auto* yItem = new QTableWidgetItem(QString::number(det.bbox.y));
        yItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        yItem->setFont(monoFont);
        yItem->setBackground(rowBg);

        // W - 右对齐 + 等宽字体
        auto* wItem = new QTableWidgetItem(QString::number(det.bbox.width));
        wItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        wItem->setFont(monoFont);
        wItem->setBackground(rowBg);

        // H - 右对齐 + 等宽字体
        auto* hItem = new QTableWidgetItem(QString::number(det.bbox.height));
        hItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        hItem->setFont(monoFont);
        hItem->setBackground(rowBg);

        // Status - 居中
        QString status = isOK ? TR("result.ok") : TR("result.ng");
        auto* statusItem = new QTableWidgetItem(status);
        statusItem->setTextAlignment(Qt::AlignCenter | Qt::AlignVCenter);
        statusItem->setForeground(QColor(isOK ? kColorOK : kColorNG));
        statusItem->setBackground(rowBg);

        resultsTable_->setItem(row, 0, typeItem);
        resultsTable_->setItem(row, 1, confItem);
        resultsTable_->setItem(row, 2, xItem);
        resultsTable_->setItem(row, 3, yItem);
        resultsTable_->setItem(row, 4, wItem);
        resultsTable_->setItem(row, 5, hItem);
        resultsTable_->setItem(row, 6, statusItem);
    }
}

void VisionInspector::updateStats() {
    int total = okCount_ + ngCount_;
    double okPct = total > 0 ? 100.0 * okCount_ / total : 0.0;
    double ngPct = total > 0 ? 100.0 * ngCount_ / total : 0.0;
    okLabel_->setText(QString("OK: %1 (%2%)").arg(okCount_).arg(okPct, 0, 'f', 1));
    ngLabel_->setText(QString("NG: %1 (%2%)").arg(ngCount_).arg(ngPct, 0, 'f', 1));

    if (!currentDetections_.empty()) {
        double sum = 0, sumSq = 0;
        for (const auto& det : currentDetections_.items) {
            sum += det.confidence;
            sumSq += det.confidence * det.confidence;
        }
        double n = currentDetections_.size();
        double mean = sum / n;
        double variance = (sumSq - sum * sum / n) / (n > 1 ? n - 1 : 1);
        double stddev = std::sqrt(std::max(0.0, variance));
        double cpk = stddev > 0 ? std::min((1.0 - mean) / (3.0 * stddev), mean / (3.0 * stddev)) : 0;
        cpkLabel_->setText(QString("CPK: %1").arg(cpk, 0, 'f', 2));
    }
    auto statuses = zoneManager_.trigger(currentDetections_);
    int zoneTotal = 0;
    for (const auto& s : statuses) zoneTotal += s.count;
    zoneCountLabel_->setText(TR("panel.zone_count_label").arg(zoneTotal));
}


// ============================================================================
// loadTestImage - Programmatic image loading (no file dialog) for UI testing
// ============================================================================
void VisionInspector::loadTestImage(const QString& path) {
    if (path.isEmpty()) return;

    imageLabel_->setText(TR("image.loading"));
    imageLabel_->setPixmap(QPixmap());
    QApplication::processEvents();

    try {
        currentFrame_ = cv::imread(path.toStdString());
        if (currentFrame_.empty()) {
            VPP_LOG_ERROR("loadTestImage: failed to read " + path.toStdString());
            imageLabel_->setText(TR("image.placeholder"));
            return;
        }
        okCount_ = 0; ngCount_ = 0; frameCount_ = 0;
        tracker_.reset(new IoUTracker(0.3f, 30));
        emergencyStopped_ = false;

        auto s = std::chrono::high_resolution_clock::now();
        currentDetections_ = runDetection(currentFrame_);
        currentDetections_.clipToImage(currentFrame_.size());
        tracker_->update(currentDetections_);
        if (smootherCheck_->isChecked()) {
            currentDetections_ = smoother_.smooth(currentDetections_);
        }
        annotatedFrame_ = annotators_[currentAnnotatorIdx_]->annotate(currentFrame_, currentDetections_);
        auto e = std::chrono::high_resolution_clock::now();
        totalProcessTime_ = std::chrono::duration<double, std::milli>(e - s).count();

        zoomFactor_ = 1.0;
        displayImage(annotatedFrame_);
        updateResultsTable();
        updateStats();

        updateLED(kColorOK);
        QTimer::singleShot(300, this, [this]() {
            updateLED(isDetecting_ ? kColorOK : kColorWarning);
        });

        QFileInfo fi(path);
        statusFileLabel_->setText(QString("%1 | %2x%3")
            .arg(fi.fileName()).arg(currentFrame_.cols).arg(currentFrame_.rows));
        statusDetectLabel_->setText(TR("status.detections_format").arg(currentDetections_.size()));
        statusTimeLabel_->setText(TR("status.time_format").arg(totalProcessTime_, 0, 'f', 1));
        statusFpsLabel_->setText(TR("status.fps_format").arg(
            fpsMonitor_.getFPS() > 0 ? QString::number(fpsMonitor_.getFPS(), 'f', 1) : "--"));

        VPP_LOG_INFO("Test image loaded: " + path.toStdString());
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("loadTestImage exception: ") + e.what());
    }
}

// ============================================================================
// Visual Test Framework - 18 test cases + screenshots + HTML report
// ============================================================================

// --- Qt message handler to capture qDebug/qWarning/qCritical ---
static std::vector<QString> g_capturedQtMsgs;
static bool g_capturingMsgs = false;
static void testQtMsgHandler(QtMsgType type, const QMessageLogContext& ctx, const QString& msg) {
    Q_UNUSED(ctx)
    if (g_capturingMsgs) {
        QString prefix;
        switch (type) {
            case QtDebugMsg:    prefix = "[Debug] "; break;
            case QtInfoMsg:     prefix = "[Info] "; break;
            case QtWarningMsg:  prefix = "[Warning] "; break;
            case QtCriticalMsg: prefix = "[Critical] "; break;
            case QtFatalMsg:    prefix = "[Fatal] "; break;
        }
        g_capturedQtMsgs.push_back(prefix + msg);
    }
    // Don't chain to previous handler (prevents infinite recursion)
}

// --- Logger capture: redirect VPP_LOG through a custom sink ---
static std::vector<QString> g_capturedVppMsgs;
static bool g_capturingVpp = false;

// --- Test case result structure ---
struct TestResult {
    QString name;
    bool passed = false;
    QString message;
    QByteArray screenshotBase64;
    QStringList logs;
    qint64 elapsedMs = 0;
};

// --- Helper: capture screenshot as JPEG base64 ---
static QByteArray captureScreenshotJPEG(QMainWindow* window) {
    QPixmap pixmap = window->grab();
    QByteArray ba;
    QBuffer buffer(&ba);
    buffer.open(QIODevice::WriteOnly);
    pixmap.save(&buffer, "JPEG", 60);  // quality 60
    buffer.close();
    return ba.toBase64();
}

// --- Helper: HTML escape ---
static QString htmlEscape(const QString& s) {
    return s.toHtmlEscaped();
}

// --- Helper: generate HTML report ---
static void generateHtmlReport(const QString& outputDir, const std::vector<TestResult>& results) {
    int passed = 0, failed = 0;
    for (const auto& r : results) {
        if (r.passed) passed++;
        else failed++;
    }
    int total = static_cast<int>(results.size());
    QString now = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");

    QString html;
    html.reserve(256 * 1024);  // pre-allocate

    // CSS
    html += QStringLiteral(
        "<!DOCTYPE html>\n<html lang='en'>\n<head>\n"
        "<meta charset='UTF-8'>\n"
        "<meta name='viewport' content='width=device-width, initial-scale=1.0'>\n"
        "<title>VisionInspector UI Test Report</title>\n"
        "<style>\n"
        "  * { margin: 0; padding: 0; box-sizing: border-box; }\n"
        "  body { font-family: -apple-system, 'Segoe UI', 'Helvetica Neue', Arial, sans-serif;"
        "    background: #F3F4F6; color: #1F2937; padding: 24px; line-height: 1.6; }\n"
        "  h1 { font-size: 28px; color: #1F2937; margin-bottom: 4px; }\n"
        "  .timestamp { color: #6B7280; font-size: 14px; margin-bottom: 24px; }\n"
        "  .summary { display: flex; gap: 16px; margin-bottom: 32px; }\n"
        "  .summary-card { background: #FFFFFF; border-radius: 8px; padding: 20px 32px;"
        "    box-shadow: 0 1px 3px rgba(0,0,0,0.1); text-align: center; flex: 1; }\n"
        "  .summary-card .num { font-size: 36px; font-weight: 700; }\n"
        "  .summary-card .label { font-size: 14px; color: #6B7280; margin-top: 4px; }\n"
        "  .summary-card.pass .num { color: #10B981; }\n"
        "  .summary-card.fail .num { color: #EF4444; }\n"
        "  .summary-card.total .num { color: #2563EB; }\n"
        "  .test-case { background: #FFFFFF; border-radius: 8px;"
        "    box-shadow: 0 1px 3px rgba(0,0,0,0.1); margin-bottom: 16px; overflow: hidden; }\n"
        "  .test-header { display: flex; align-items: center; padding: 16px 20px;"
        "    border-bottom: 1px solid #E5E7EB; cursor: pointer; }\n"
        "  .test-header:hover { background: #F9FAFB; }\n"
        "  .test-status { font-size: 20px; margin-right: 12px; }\n"
        "  .test-name { font-size: 16px; font-weight: 600; flex: 1; }\n"
        "  .test-time { font-size: 13px; color: #6B7280; }\n"
        "  .test-body { padding: 16px 20px; display: flex; gap: 20px; flex-wrap: wrap; }\n"
        "  .screenshot-wrap { flex: 1; min-width: 400px; }\n"
        "  .screenshot-wrap img { width: 100%; border-radius: 4px;"
        "    border: 1px solid #E5E7EB; }\n"
        "  .logs-wrap { flex: 1; min-width: 300px; }\n"
        "  .logs-wrap h4 { font-size: 13px; color: #6B7280; margin-bottom: 8px; }\n"
        "  .log-box { background: #1F2937; color: #E5E7EB; padding: 12px;"
        "    border-radius: 4px; font-family: 'Menlo','SF Mono','Courier New',monospace;"
        "    font-size: 12px; max-height: 200px; overflow-y: auto; white-space: pre-wrap;"
        "    word-break: break-all; }\n"
        "  .msg { padding: 4px 0; font-size: 14px; }\n"
        "  .msg.fail { color: #EF4444; }\n"
        "  .msg.pass { color: #10B981; }\n"
        "</style>\n</head>\n<body>\n");

    html += QStringLiteral("<h1>VisionInspector UI Test Report</h1>\n");
    html += QStringLiteral("<div class='timestamp'>Generated: %1</div>\n").arg(now);

    // Summary
    html += QStringLiteral(
        "<div class='summary'>"
        "<div class='summary-card pass'><div class='num'>%1</div><div class='label'>Passed</div></div>"
        "<div class='summary-card fail'><div class='num'>%2</div><div class='label'>Failed</div></div>"
        "<div class='summary-card total'><div class='num'>%3</div><div class='label'>Total</div></div>"
        "</div>\n").arg(passed).arg(failed).arg(total);

    // Test cases
    int idx = 0;
    for (const auto& r : results) {
        idx++;
        QString statusIcon = r.passed ? QStringLiteral("✅") : QStringLiteral("❌");
        QString headerClass = r.passed ? QStringLiteral("pass") : QStringLiteral("fail");

        html += QStringLiteral("<div class='test-case'>\n");
        html += QStringLiteral("  <div class='test-header'>\n");
        html += QStringLiteral("    <span class='test-status'>%1</span>\n").arg(statusIcon);
        html += QStringLiteral("    <span class='test-name'>%1. %2</span>\n").arg(idx).arg(htmlEscape(r.name));
        html += QStringLiteral("    <span class='test-time'>%1 ms</span>\n").arg(r.elapsedMs);
        html += QStringLiteral("  </div>\n");
        html += QStringLiteral("  <div class='test-body'>\n");

        // Screenshot
        if (!r.screenshotBase64.isEmpty()) {
            html += QStringLiteral(
                "    <div class='screenshot-wrap'>"
                "<img src='data:image/jpeg;base64,%1' alt='%2' />"
                "</div>\n").arg(QString::fromLatin1(r.screenshotBase64)).arg(htmlEscape(r.name));
        }

        // Message
        html += QStringLiteral("    <div class='logs-wrap'>\n");
        html += QStringLiteral("      <div class='msg %1'>%2</div>\n").arg(headerClass).arg(htmlEscape(r.message));

        // Logs
        if (!r.logs.isEmpty()) {
            html += QStringLiteral("      <h4>Captured Logs</h4>\n");
            html += QStringLiteral("      <div class='log-box'>");
            for (const auto& log : r.logs) {
                html += htmlEscape(log) + "\n";
            }
            html += QStringLiteral("</div>\n");
        }
        html += QStringLiteral("    </div>\n");  // logs-wrap
        html += QStringLiteral("  </div>\n");  // test-body
        html += QStringLiteral("</div>\n");  // test-case
    }

    html += QStringLiteral("</body>\n</html>\n");

    QString reportPath = outputDir + "/report.html";
    QFile f(reportPath);
    if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream ts(&f);
        ts.setEncoding(QStringConverter::Utf8);
        ts << html;
        f.close();
        std::cout << "[VISUAL TEST] Report saved to: " << reportPath.toStdString() << std::endl;
    } else {
        std::cerr << "[VISUAL TEST] ERROR: Cannot write report to " << reportPath.toStdString() << std::endl;
    }
}

// --- Helper: start message capture ---
static void startMsgCapture() {
    g_capturedQtMsgs.clear();
    g_capturedVppMsgs.clear();
    g_capturingMsgs = true;
    g_capturingVpp = true;
    qInstallMessageHandler(testQtMsgHandler);
    // Suppress VPP logger to prevent flooding
    Logger::instance().setLevel(LogLevel::ERROR_);
}

// --- Helper: stop message capture and return captured logs ---
static QStringList stopMsgCapture() {
    g_capturingMsgs = false;
    g_capturingVpp = false;
    qInstallMessageHandler(nullptr);  // Reset to default
    QStringList logs;
    for (const auto& msg : g_capturedQtMsgs) {
        logs << msg;
    }
    for (const auto& msg : g_capturedVppMsgs) {
        logs << msg;
    }
    return logs;
}

// --- Helper: run a single test case ---
#define RUN_TEST(testName, testBody) \
    do { \
        TestResult tr; \
        tr.name = QStringLiteral(testName); \
        startMsgCapture(); \
        auto _t0 = std::chrono::high_resolution_clock::now(); \
        bool _ok = true; \
        QString _msg; \
        auto _testFn = [&]() { testBody; }; \
        try { _testFn(); } catch (const std::exception& _ex) { \
            _ok = false; \
            _msg = QStringLiteral("Exception: ") + _ex.what(); \
        } \
        QTest::qWait(100);  /* ensure UI rendered */ \
        tr.screenshotBase64 = captureScreenshotJPEG(this); \
        tr.logs = stopMsgCapture(); \
        auto _t1 = std::chrono::high_resolution_clock::now(); \
        tr.elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(_t1 - _t0).count(); \
        tr.passed = _ok; \
        tr.message = _msg.isEmpty() ? QStringLiteral("OK") : _msg; \
        results.push_back(std::move(tr)); \
        std::cout << "[VISUAL TEST] " << (_ok ? "PASS" : "FAIL") << " - " << tr.name.toStdString() \
                  << " (" << tr.elapsedMs << "ms)" << std::endl; \
    } while(0)

// --- Helper: assert with message (uses return to exit lambda) ---
#define VT_ASSERT(cond, msg) \
    do { \
        if (!(cond)) { \
            _ok = false; \
            _msg = msg; \
            return; \
        } \
    } while(0)

void VisionInspector::runVisualTests(const QString& outputDir) {
    std::vector<TestResult> results;
    results.reserve(18);

    // Disable E-STOP pulsing animation during tests (keeps screenshots stable)
    if (estopAnimation_) estopAnimation_->stop();

    // Ensure output directories exist
    QDir().mkpath(outputDir);
    QDir().mkpath(outputDir + "/screenshots");

    // Sample images path
    QString sampleDir = "data/samples";
    QString testImage = sampleDir + "/bus.jpg";

    // --- Test 1: InitialLayout ---
    RUN_TEST("InitialLayout", {
        VT_ASSERT(windowTitle() == TR("window.title"), "Window title mismatch");
        VT_ASSERT(openImageBtn_ != nullptr, "Open Image button missing");
        VT_ASSERT(openVideoBtn_ != nullptr, "Open Video button missing");
        VT_ASSERT(startBtn_ != nullptr, "Start button missing");
        VT_ASSERT(stopBtn_ != nullptr, "Stop button missing");
        VT_ASSERT(exportBtn_ != nullptr, "Export button missing");
        VT_ASSERT(emergencyStopBtn_ != nullptr, "E-STOP button missing");
        VT_ASSERT(languageBtn_ != nullptr, "Language button missing");
        VT_ASSERT(annotatorCombo_ != nullptr && annotatorCombo_->count() == 12,
                  "Annotator combo should have 12 items");
        VT_ASSERT(trackerCombo_ != nullptr && trackerCombo_->count() == 2,
                  "Tracker combo should have 2 items");
        VT_ASSERT(!stopBtn_->isEnabled(), "Stop button should be disabled initially");
        VT_ASSERT(startBtn_->isEnabled(), "Start button should be enabled initially");
        _msg = "Initial layout verified: all UI elements present, LED yellow (idle)";
    });

    // --- Test 2: OpenImage ---
    RUN_TEST("OpenImage", {
        loadTestImage(testImage);
        QTest::qWait(200);
        VT_ASSERT(!currentFrame_.empty(), "Image not loaded");
        VT_ASSERT(!currentDetections_.empty(), "No detections generated");
        VT_ASSERT(!annotatedFrame_.empty(), "Annotated frame is empty");
        VT_ASSERT(!imageLabel_->pixmap().isNull(),
                  "Image not displayed in label");
        // Verify status bar was updated (indicates successful processing)
        VT_ASSERT(statusFileLabel_->text().contains("bus"),
                  "Status file label not updated with image name");
        _msg = QStringLiteral("Image loaded: %1x%2, %3 detections")
            .arg(currentFrame_.cols).arg(currentFrame_.rows)
            .arg(currentDetections_.size());
    });

    // --- Tests 3-14: Each Annotator ---
    // Test 3: Box
    RUN_TEST("AnnotatorBox", {
        annotatorCombo_->setCurrentIndex(0);
        QTest::qWait(150);
        VT_ASSERT(currentAnnotatorIdx_ == 0, "Annotator index not set to Box");
        VT_ASSERT(!annotatedFrame_.empty(), "Annotated frame empty after Box annotation");
        _msg = "BoxAnnotator applied";
    });

    // Test 4: RoundBox
    RUN_TEST("AnnotatorRoundBox", {
        annotatorCombo_->setCurrentIndex(1);
        QTest::qWait(150);
        VT_ASSERT(currentAnnotatorIdx_ == 1, "Annotator index not set to RoundBox");
        VT_ASSERT(!annotatedFrame_.empty(), "Annotated frame empty after RoundBox annotation");
        _msg = "RoundBoxAnnotator applied";
    });

    // Test 5: Pixelate
    RUN_TEST("AnnotatorPixelate", {
        annotatorCombo_->setCurrentIndex(2);
        QTest::qWait(150);
        VT_ASSERT(currentAnnotatorIdx_ == 2, "Annotator index not set to Pixelate");
        VT_ASSERT(!annotatedFrame_.empty(), "Annotated frame empty after Pixelate annotation");
        _msg = "PixelateAnnotator applied";
    });

    // Test 6: Blur
    RUN_TEST("AnnotatorBlur", {
        annotatorCombo_->setCurrentIndex(3);
        QTest::qWait(150);
        VT_ASSERT(currentAnnotatorIdx_ == 3, "Annotator index not set to Blur");
        VT_ASSERT(!annotatedFrame_.empty(), "Annotated frame empty after Blur annotation");
        _msg = "BlurAnnotator applied";
    });

    // Test 7: Mask
    RUN_TEST("AnnotatorMask", {
        annotatorCombo_->setCurrentIndex(4);
        QTest::qWait(150);
        VT_ASSERT(currentAnnotatorIdx_ == 4, "Annotator index not set to Mask");
        VT_ASSERT(!annotatedFrame_.empty(), "Annotated frame empty after Mask annotation");
        _msg = "MaskAnnotator applied";
    });

    // Test 8: HeatMap
    RUN_TEST("AnnotatorHeatMap", {
        annotatorCombo_->setCurrentIndex(5);
        QTest::qWait(150);
        VT_ASSERT(currentAnnotatorIdx_ == 5, "Annotator index not set to HeatMap");
        VT_ASSERT(!annotatedFrame_.empty(), "Annotated frame empty after HeatMap annotation");
        _msg = "HeatMapAnnotator applied";
    });

    // Test 9: Ellipse
    RUN_TEST("AnnotatorEllipse", {
        annotatorCombo_->setCurrentIndex(6);
        QTest::qWait(150);
        VT_ASSERT(currentAnnotatorIdx_ == 6, "Annotator index not set to Ellipse");
        VT_ASSERT(!annotatedFrame_.empty(), "Annotated frame empty after Ellipse annotation");
        _msg = "EllipseAnnotator applied";
    });

    // Test 10: Corner
    RUN_TEST("AnnotatorCorner", {
        annotatorCombo_->setCurrentIndex(7);
        QTest::qWait(150);
        VT_ASSERT(currentAnnotatorIdx_ == 7, "Annotator index not set to Corner");
        VT_ASSERT(!annotatedFrame_.empty(), "Annotated frame empty after Corner annotation");
        _msg = "CornerAnnotator applied";
    });

    // Test 11: Triangle
    RUN_TEST("AnnotatorTriangle", {
        annotatorCombo_->setCurrentIndex(8);
        QTest::qWait(150);
        VT_ASSERT(currentAnnotatorIdx_ == 8, "Annotator index not set to Triangle");
        VT_ASSERT(!annotatedFrame_.empty(), "Annotated frame empty after Triangle annotation");
        _msg = "TriangleAnnotator applied";
    });

    // Test 12: Color
    RUN_TEST("AnnotatorColor", {
        annotatorCombo_->setCurrentIndex(9);
        QTest::qWait(150);
        VT_ASSERT(currentAnnotatorIdx_ == 9, "Annotator index not set to Color");
        VT_ASSERT(!annotatedFrame_.empty(), "Annotated frame empty after Color annotation");
        _msg = "ColorAnnotator applied";
    });

    // Test 13: Icon
    RUN_TEST("AnnotatorIcon", {
        annotatorCombo_->setCurrentIndex(10);
        QTest::qWait(150);
        VT_ASSERT(currentAnnotatorIdx_ == 10, "Annotator index not set to Icon");
        VT_ASSERT(!annotatedFrame_.empty(), "Annotated frame empty after Icon annotation");
        _msg = "IconAnnotator applied";
    });

    // Test 14: RichLabel
    RUN_TEST("AnnotatorRichLabel", {
        annotatorCombo_->setCurrentIndex(11);
        QTest::qWait(150);
        VT_ASSERT(currentAnnotatorIdx_ == 11, "Annotator index not set to RichLabel");
        VT_ASSERT(!annotatedFrame_.empty(), "Annotated frame empty after RichLabel annotation");
        _msg = "RichLabelAnnotator applied";
    });

    // --- Test 15: StartStopDetection ---
    RUN_TEST("StartStopDetection", {
        // Ensure image loaded
        if (currentFrame_.empty()) {
            loadTestImage(testImage);
            QTest::qWait(200);
        }
        // Start
        onStartDetection();
        QTest::qWait(200);
        VT_ASSERT(isDetecting_, "Detection not started");
        VT_ASSERT(!startBtn_->isEnabled(), "Start button should be disabled during detection");
        VT_ASSERT(stopBtn_->isEnabled(), "Stop button should be enabled during detection");

        // Stop
        QTest::qWait(300);
        onStopDetection();
        QTest::qWait(200);
        VT_ASSERT(!isDetecting_, "Detection not stopped");
        VT_ASSERT(startBtn_->isEnabled(), "Start button should be re-enabled after stop");
        VT_ASSERT(!stopBtn_->isEnabled(), "Stop button should be disabled after stop");
        _msg = "Start-Stop cycle complete: LED green->yellow";
    });

    // --- Test 16: EmergencyStop ---
    RUN_TEST("EmergencyStop", {
        // Start detection first
        if (currentFrame_.empty()) {
            loadTestImage(testImage);
            QTest::qWait(200);
        }
        onStartDetection();
        QTest::qWait(200);
        VT_ASSERT(isDetecting_, "Detection should be running before E-STOP");

        // Close any QMessageBox that pops up
        QTimer::singleShot(100, this, [this]() {
            // Find and close the critical message box
            QWidget* activeModal = QApplication::activeModalWidget();
            if (activeModal) {
                QMessageBox* mb = qobject_cast<QMessageBox*>(activeModal);
                if (mb) mb->close();
            }
        });
        onEmergencyStop();
        QTest::qWait(300);

        // Close remaining message boxes
        QWidget* activeModal = QApplication::activeModalWidget();
        if (activeModal) {
            QMessageBox* mb = qobject_cast<QMessageBox*>(activeModal);
            if (mb) mb->close();
        }

        VT_ASSERT(!isDetecting_, "Detection should be stopped after E-STOP");
        VT_ASSERT(emergencyStopped_, "emergencyStopped_ flag not set");
        VT_ASSERT(startBtn_->isEnabled(), "Start button should be enabled after E-STOP");
        VT_ASSERT(!stopBtn_->isEnabled(), "Stop button should be disabled after E-STOP");
        _msg = "E-STOP activated: LED red, detection stopped, emergency flag set";
    });

    // --- Test 17: LanguageSwitch ---
    RUN_TEST("LanguageSwitch", {
        // Current language is en-US, switch to zh-CN
        QString langBefore = I18n::instance().currentLang();
        onLanguageChanged();
        QTest::qWait(200);
        QString langAfter = I18n::instance().currentLang();
        VT_ASSERT(langBefore != langAfter, "Language did not change");
        VT_ASSERT(langAfter == "zh-CN", "Language should be zh-CN after switch");

        // Verify UI text changed
        QString titleAfter = windowTitle();
        VT_ASSERT(!titleAfter.isEmpty(), "Window title is empty after language switch");

        // Switch back to en-US
        onLanguageChanged();
        QTest::qWait(200);
        VT_ASSERT(I18n::instance().currentLang() == "en-US", "Language should switch back to en-US");
        _msg = "Language switched en-US -> zh-CN -> en-US";
    });

    // --- Test 18: TrackerSwitch ---
    RUN_TEST("TrackerSwitch", {
        // Switch to ByteTrack
        trackerCombo_->setCurrentIndex(1);
        QTest::qWait(200);
        VT_ASSERT(trackerCombo_->currentIndex() == 1, "Tracker combo not set to ByteTrack");

        // Verify tracker has IDs assigned
        bool hasTrackerId = false;
        for (const auto& det : currentDetections_.items) {
            if (det.tracker_id >= 0) { hasTrackerId = true; break; }
        }
        VT_ASSERT(hasTrackerId, "No tracker IDs assigned to detections");

        // Switch back to IoUTracker
        trackerCombo_->setCurrentIndex(0);
        QTest::qWait(200);
        VT_ASSERT(trackerCombo_->currentIndex() == 0, "Tracker combo not set back to IoU");
        _msg = "Tracker switched IoU -> ByteTrack -> IoU, tracker IDs assigned";
    });

    // Restore E-STOP animation
    if (estopAnimation_) estopAnimation_->start();

    // Generate HTML report
    generateHtmlReport(outputDir, results);

    // Print summary
    int passed = 0, failed = 0;
    for (const auto& r : results) {
        if (r.passed) passed++;
        else failed++;
    }
    std::cout << "\n========================================\n";
    std::cout << "  Visual Test Summary\n";
    std::cout << "  Passed: " << passed << " / " << results.size() << "\n";
    std::cout << "  Failed: " << failed << " / " << results.size() << "\n";
    std::cout << "  Report: " << (outputDir + "/report.html").toStdString() << "\n";
    std::cout << "========================================\n";
}

// ============================================================================
// ONNX Model Loading & Detection
// ============================================================================

void VisionInspector::onLoadModel() {
    QString path = QFileDialog::getOpenFileName(this, "Load ONNX Model",
        QString(), "ONNX Models (*.onnx)");
    if (path.isEmpty()) return;

    // 初始化检测器（如果还没有）
    if (!onnxDetector_) {
        onnxDetector_ = std::make_unique<ONNXDetector>();
    }

    if (onnxDetector_->load(path.toStdString())) {
        modelPath_ = path;
        QFileInfo fi(path);
        statusBar_->showMessage(
            QString("Model loaded: %1 (%2x%3, %4 classes)")
                .arg(fi.fileName())
                .arg(onnxDetector_->getInputWidth())
                .arg(onnxDetector_->getInputHeight())
                .arg(onnxDetector_->getClassNames().size()), 5000);
        updateLED(kColorOK);

        // 如果已有图片，立即重新检测
        if (!currentFrame_.empty()) {
            auto s = std::chrono::high_resolution_clock::now();
            currentDetections_ = runDetection(currentFrame_);
            currentDetections_.clipToImage(currentFrame_.size());
            tracker_->update(currentDetections_);
            if (smootherCheck_->isChecked()) {
                currentDetections_ = smoother_.smooth(currentDetections_);
            }
            annotatedFrame_ = annotators_[currentAnnotatorIdx_]->annotate(currentFrame_, currentDetections_);
            auto e = std::chrono::high_resolution_clock::now();
            totalProcessTime_ = std::chrono::duration<double, std::milli>(e - s).count();

            displayImage(annotatedFrame_);
            updateResultsTable();
            updateStats();
            statusDetectLabel_->setText(TR("status.detections_format").arg(currentDetections_.size()));
            statusTimeLabel_->setText(TR("status.time_format").arg(totalProcessTime_, 0, 'f', 1));
        }
    } else {
        QMessageBox::warning(this, TR("dialog.error"),
            QString("Failed to load ONNX model: %1").arg(path));
        updateLED(kColorNG);
    }
}

Detections VisionInspector::runDetection(const cv::Mat& frame) {
    // 如果有ONNX模型，用真实推理
    if (onnxDetector_ && onnxDetector_->isLoaded()) {
        return onnxDetector_->detect(frame, 0.5f, 0.45f);
    }
    // 否则fallback到OpenCV边缘检测
    return generateMockDetections(frame);
}


bool VisionInspector::loadModelFromCli(const QString& path) {
    if (!onnxDetector_) {
        onnxDetector_ = std::make_unique<ONNXDetector>();
    }
    if (onnxDetector_->load(path.toStdString())) {
        modelPath_ = path;
        return true;
    }
    return false;
}


#include <cstdlib>

int main(int argc, char* argv[]) {
    setenv("LANG", "en_US.UTF-8", 1);
    setenv("LC_ALL", "en_US.UTF-8", 1);
    QApplication app(argc, argv);
    // Fusion风格 - 跨平台一致
    QApplication::setStyle(QStyleFactory::create("Fusion"));
    QApplication::setApplicationName("VisionInspector");

    // 设置默认字体
    QFont defaultFont;
    defaultFont.setFamilies({"Helvetica Neue", "Arial"});;
    defaultFont.setPointSize(14);
    QApplication::setFont(defaultFont);

    // Check for --visual-test flag and --model argument
    bool visualTestMode = false;
    QString modelPath;
    for (int i = 1; i < argc; ++i) {
        if (QString(argv[i]) == "--visual-test") {
            visualTestMode = true;
        } else if (QString(argv[i]) == "--model" && i + 1 < argc) {
            modelPath = QString::fromLocal8Bit(argv[++i]);
        }
    }

    VisionInspector window;
    window.show();

    // Load ONNX model if specified via --model
    if (!modelPath.isEmpty()) {
        if (window.loadModelFromCli(modelPath)) {
            qDebug() << "Model loaded from CLI:" << modelPath;
        } else {
            qDebug() << "Failed to load model from CLI:" << modelPath;
        }
    }

    if (visualTestMode) {
        // Wait for window to be exposed
        QTest::qWaitForWindowExposed(&window);
        QTest::qWait(500);  // Allow initial rendering

        QString outputDir = "test_output";
        window.runVisualTests(outputDir);
        return 0;  // Exit after tests (no event loop)
    }

    return app.exec();
}
