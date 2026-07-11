// DatasetConverter.h - 数据集格式转换
// 支持 YOLO / COCO / Pascal VOC 格式互转
//
// 用法示例:
//   Dataset ds = Dataset::fromYOLO("images/", "labels/", "data.yaml");
//   ds.toCOCO("output/images/", "output/annotations.json");
//   Dataset val = ds.split(0.2);  // 20%验证集
#pragma once
#include "Detection.h"
#include <string>
#include <vector>
#include <map>

namespace vpp {

// 数据集项
struct DatasetEntry {
    std::string image_path;
    cv::Mat image;
    Detections detections;
};

// 数据集（支持YOLO/COCO/Pascal VOC格式）
class Dataset {
public:
    std::vector<DatasetEntry> entries;
    std::vector<std::string> classes;

    // 加载
    static Dataset fromYOLO(const std::string& images_dir,
                            const std::string& labels_dir,
                            const std::string& yaml_path);
    static Dataset fromCOCO(const std::string& images_dir,
                            const std::string& annotations_path);
    static Dataset fromPascalVOC(const std::string& images_dir,
                                 const std::string& annotations_dir);

    // 保存
    void toYOLO(const std::string& images_dir,
                const std::string& labels_dir,
                const std::string& yaml_path);
    void toCOCO(const std::string& images_dir,
                const std::string& annotations_path);
    void toPascalVOC(const std::string& images_dir,
                     const std::string& annotations_dir);

    // 操作
    Dataset split(float ratio) const;  // 划分数据集
    static Dataset merge(const std::vector<Dataset>& datasets);  // 合并数据集
    size_t size() const { return entries.size(); }
};

} // namespace vpp
