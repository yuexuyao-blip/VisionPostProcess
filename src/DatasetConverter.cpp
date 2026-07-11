// DatasetConverter.cpp - 数据集格式转换实现
// 支持 YOLO/COCO/Pascal VOC 读写 + split/merge
// 所有文件操作均有异常处理
#include "DatasetConverter.h"
#include "Logger.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <filesystem>
#include <random>
#include <regex>

namespace {

std::string jsonEscape(const std::string& s) {
    std::string out;
    for (char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:   out += c; break;
        }
    }
    return out;
}

std::string xmlEscape(const std::string& s) {
    std::string out;
    for (char c : s) {
        switch (c) {
            case '<':  out += "&lt;";  break;
            case '>':  out += "&gt;";  break;
            case '&':  out += "&amp;"; break;
            case '"':  out += "&quot;"; break;
            case '\'': out += "&apos;"; break;
            default:   out += c; break;
        }
    }
    return out;
}

// 解析YOLO yaml文件提取类别名
std::vector<std::string> parseYAMLClasses(const std::string& yaml_path) {
    std::vector<std::string> classes;
    std::ifstream file(yaml_path);
    if (!file.is_open()) {
        vpp::Logger::warn("无法打开YAML文件: " + yaml_path);
        return classes;
    }
    std::string line;
    bool inNames = false;
    while (std::getline(file, line)) {
        size_t start = line.find_first_not_of(" \t");
        if (start == std::string::npos) continue;
        std::string trimmed = line.substr(start);
        if (trimmed.rfind("names:", 0) == 0) {
            inNames = true;
            std::string rest = trimmed.substr(6);
            size_t lb = rest.find('[');
            if (lb != std::string::npos) {
                size_t rb = rest.find(']', lb);
                if (rb != std::string::npos) {
                    std::string list = rest.substr(lb + 1, rb - lb - 1);
                    std::stringstream ss(list);
                    std::string item;
                    while (std::getline(ss, item, ',')) {
                        size_t s = item.find_first_not_of(" \t'\"");
                        size_t e = item.find_last_not_of(" \t'\"");
                        if (s != std::string::npos) classes.push_back(item.substr(s, e - s + 1));
                    }
                }
                break;
            }
            continue;
        }
        if (inNames) {
            std::regex re("^\\s*(\\d+):\\s*(.+)$");
            std::smatch m;
            if (std::regex_match(line, m, re)) {
                int idx = std::stoi(m[1].str());
                std::string name = m[2].str();
                size_t s = name.find_first_not_of(" \t'\"");
                size_t e = name.find_last_not_of(" \t'\"");
                if (s != std::string::npos) name = name.substr(s, e - s + 1);
                if (static_cast<int>(classes.size()) <= idx) classes.resize(idx + 1);
                classes[idx] = name;
            } else if (!trimmed.empty() && trimmed[0] != '#' && trimmed[0] != '-') {
                inNames = false;
            }
        }
    }
    return classes;
}

} // anonymous namespace

namespace vpp {

// ===================== YOLO格式读写 =====================

Dataset Dataset::fromYOLO(const std::string& images_dir,
                          const std::string& labels_dir,
                          const std::string& yaml_path) {
    Dataset dataset;
    try {
        dataset.classes = parseYAMLClasses(yaml_path);
        namespace fs = std::filesystem;
        if (!fs::exists(images_dir)) {
            VPP_LOG_ERROR("图像目录不存在: " + images_dir);
            return dataset;
        }

        std::vector<std::string> exts = {".jpg", ".jpeg", ".png", ".bmp", ".tif", ".tiff"};
        for (const auto& entry : fs::directory_iterator(images_dir)) {
            if (!entry.is_regular_file()) continue;
            std::string ext = entry.path().extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
            bool valid = false;
            for (const auto& e : exts) { if (ext == e) { valid = true; break; } }
            if (!valid) continue;

            DatasetEntry de;
            de.image_path = entry.path().string();
            de.image = cv::imread(de.image_path);
            if (de.image.empty()) {
                VPP_LOG_WARN("无法读取图像: " + de.image_path);
                continue;
            }

            std::string stem = entry.path().stem().string();
            std::string labelPath = labels_dir + "/" + stem + ".txt";
            std::ifstream lf(labelPath);
            if (lf.is_open()) {
                std::string line;
                while (std::getline(lf, line)) {
                    if (line.empty()) continue;
                    std::istringstream iss(line);
                    int cls;
                    float xc, yc, w, h;
                    if (!(iss >> cls >> xc >> yc >> w >> h)) continue;
                    Detection det;
                    det.class_id = cls;
                    det.confidence = 1.0f;
                    int imgW = de.image.cols, imgH = de.image.rows;
                    det.bbox = cv::Rect(
                        static_cast<int>((xc - w / 2.0f) * imgW),
                        static_cast<int>((yc - h / 2.0f) * imgH),
                        static_cast<int>(w * imgW),
                        static_cast<int>(h * imgH));
                    det.clipToImage(de.image.size());
                    if (cls >= 0 && cls < static_cast<int>(dataset.classes.size()))
                        det.class_name = dataset.classes[cls];
                    de.detections.add(std::move(det));
                }
            }
            dataset.entries.push_back(std::move(de));
        }
        VPP_LOG_INFO("fromYOLO: 加载了 " + std::to_string(dataset.entries.size()) + " 个样本");
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("fromYOLO异常: ") + e.what());
    }
    return dataset;
}

void Dataset::toYOLO(const std::string& images_dir,
                     const std::string& labels_dir,
                     const std::string& yaml_path) {
    try {
        namespace fs = std::filesystem;
        fs::create_directories(images_dir);
        fs::create_directories(labels_dir);

        for (const auto& entry : entries) {
            fs::path imgPath(entry.image_path);
            std::string stem = imgPath.stem().string();
            std::string ext = imgPath.extension().string();
            std::string destImg = images_dir + "/" + stem + ext;
            std::string destLabel = labels_dir + "/" + stem + ".txt";

            if (!entry.image.empty()) cv::imwrite(destImg, entry.image);
            std::ofstream lf(destLabel);
            if (!lf.is_open()) continue;
            for (const auto& det : entry.detections.items) {
                if (entry.image.empty()) continue;
                float imgW = static_cast<float>(entry.image.cols);
                float imgH = static_cast<float>(entry.image.rows);
                float xc = (det.bbox.x + det.bbox.width / 2.0f) / imgW;
                float yc = (det.bbox.y + det.bbox.height / 2.0f) / imgH;
                float w = det.bbox.width / imgW;
                float h = det.bbox.height / imgH;
                lf << det.class_id << " " << xc << " " << yc << " " << w << " " << h << "\n";
            }
        }
        std::ofstream yf(yaml_path);
        if (yf.is_open()) {
            yf << "path: " << images_dir << "\ntrain: " << images_dir << "\nnames:\n";
            for (size_t i = 0; i < classes.size(); ++i)
                yf << "  " << i << ": " << classes[i] << "\n";
        }
        VPP_LOG_INFO("toYOLO: 导出了 " + std::to_string(entries.size()) + " 个样本");
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("toYOLO异常: ") + e.what());
    }
}

// ===================== COCO格式读写 =====================

Dataset Dataset::fromCOCO(const std::string& images_dir, const std::string& annotations_path) {
    Dataset dataset;
    try {
        std::ifstream file(annotations_path);
        if (!file.is_open()) {
            VPP_LOG_ERROR("无法打开标注文件: " + annotations_path);
            return dataset;
        }
        std::stringstream ss;
        ss << file.rdbuf();
        std::string json = ss.str();

        std::regex cat_re("\"categories\"\\s*:\\s*\\[([^\\]]*)\\]");
        std::smatch m;
        if (std::regex_search(json, m, cat_re)) {
            std::string cats = m[1].str();
            std::regex item_re("\\{[^}]*\"id\"\\s*:\\s*(\\d+)[^}]*\"name\"\\s*:\\s*\"([^\"]+)\"[^}]*\\}");
            std::sregex_iterator it(cats.begin(), cats.end(), item_re);
            std::sregex_iterator end;
            for (; it != end; ++it) {
                int id = std::stoi((*it)[1].str());
                std::string name = (*it)[2].str();
                if (static_cast<int>(dataset.classes.size()) <= id)
                    dataset.classes.resize(id + 1);
                dataset.classes[id] = name;
            }
        }

        namespace fs = std::filesystem;
        if (!fs::exists(images_dir)) return dataset;
        std::vector<std::string> imgExts = {".jpg", ".jpeg", ".png", ".bmp"};
        for (const auto& entry : fs::directory_iterator(images_dir)) {
            if (!entry.is_regular_file()) continue;
            std::string ext = entry.path().extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
            bool valid = false;
            for (const auto& e : imgExts) { if (ext == e) { valid = true; break; } }
            if (!valid) continue;
            DatasetEntry de;
            de.image_path = entry.path().string();
            de.image = cv::imread(de.image_path);
            if (de.image.empty()) continue;
            dataset.entries.push_back(std::move(de));
        }
        VPP_LOG_INFO("fromCOCO: 加载了 " + std::to_string(dataset.entries.size()) + " 个样本");
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("fromCOCO异常: ") + e.what());
    }
    return dataset;
}

void Dataset::toCOCO(const std::string& images_dir, const std::string& annotations_path) {
    try {
        namespace fs = std::filesystem;
        fs::create_directories(images_dir);
        int imageId = 1;
        std::vector<std::tuple<int, std::string, int, int>> imageInfos;
        for (const auto& entry : entries) {
            fs::path imgPath(entry.image_path);
            std::string filename = imgPath.filename().string();
            std::string destPath = images_dir + "/" + filename;
            if (!entry.image.empty()) {
                cv::imwrite(destPath, entry.image);
                imageInfos.emplace_back(imageId, filename, entry.image.cols, entry.image.rows);
            }
            imageId++;
        }
        std::ofstream f(annotations_path);
        if (!f.is_open()) {
            VPP_LOG_ERROR("无法写入: " + annotations_path);
            return;
        }
        f << "{\n  \"info\": {\"description\": \"Exported by VisionPostProcess\"},\n";
        f << "  \"categories\": [\n";
        for (size_t i = 0; i < classes.size(); ++i) {
            f << "    {\"id\": " << i << ", \"name\": \"" << jsonEscape(classes[i]) << "\", \"supercategory\": \"none\"}";
            if (i + 1 < classes.size()) f << ",";
            f << "\n";
        }
        f << "  ],\n  \"images\": [\n";
        for (size_t i = 0; i < imageInfos.size(); ++i) {
            auto& [id, fn, w, h] = imageInfos[i];
            f << "    {\"id\": " << id << ", \"file_name\": \"" << jsonEscape(fn)
              << "\", \"width\": " << w << ", \"height\": " << h << "}";
            if (i + 1 < imageInfos.size()) f << ",";
            f << "\n";
        }
        f << "  ],\n  \"annotations\": [\n";
        bool firstAnn = true;
        int annId = 1, imgId = 1;
        for (const auto& entry : entries) {
            for (const auto& det : entry.detections.items) {
                if (!firstAnn) f << ",\n";
                firstAnn = false;
                f << "    {\"id\": " << annId << ", \"image_id\": " << imgId
                  << ", \"category_id\": " << det.class_id
                  << ", \"bbox\": [" << det.bbox.x << ", " << det.bbox.y << ", "
                  << det.bbox.width << ", " << det.bbox.height << "]"
                  << ", \"area\": " << (det.bbox.width * det.bbox.height)
                  << ", \"iscrowd\": 0}";
                annId++;
            }
            imgId++;
        }
        f << "\n  ]\n}\n";
        VPP_LOG_INFO("toCOCO: 导出了 " + std::to_string(entries.size()) + " 个样本");
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("toCOCO异常: ") + e.what());
    }
}

// ===================== Pascal VOC格式读写 =====================

Dataset Dataset::fromPascalVOC(const std::string& images_dir, const std::string& annotations_dir) {
    Dataset dataset;
    try {
        namespace fs = std::filesystem;
        if (!fs::exists(images_dir)) {
            VPP_LOG_ERROR("图像目录不存在: " + images_dir);
            return dataset;
        }
        std::vector<std::string> exts = {".jpg", ".jpeg", ".png", ".bmp"};
        for (const auto& entry : fs::directory_iterator(images_dir)) {
            if (!entry.is_regular_file()) continue;
            std::string ext = entry.path().extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
            bool valid = false;
            for (const auto& e : exts) { if (ext == e) { valid = true; break; } }
            if (!valid) continue;
            DatasetEntry de;
            de.image_path = entry.path().string();
            de.image = cv::imread(de.image_path);
            if (de.image.empty()) continue;
            std::string stem = entry.path().stem().string();
            std::string xmlPath = annotations_dir + "/" + stem + ".xml";
            std::ifstream xf(xmlPath);
            if (xf.is_open()) {
                std::stringstream xs;
                xs << xf.rdbuf();
                std::string content = xs.str();
                std::regex obj_re("<object>([\\s\\S]*?)</object>");
                std::sregex_iterator it(content.begin(), content.end(), obj_re);
                std::sregex_iterator end;
                for (; it != end; ++it) {
                    std::string objStr = (*it)[1].str();
                    std::regex name_re("<name>([^<]+)</name>");
                    std::smatch nm;
                    std::string clsName;
                    if (std::regex_search(objStr, nm, name_re)) clsName = nm[1].str();
                    std::regex xmin_re("<xmin>([^<]+)</xmin>"), ymin_re("<ymin>([^<]+)</ymin>");
                    std::regex xmax_re("<xmax>([^<]+)</xmax>"), ymax_re("<ymax>([^<]+)</ymax>");
                    std::smatch sm;
                    int xmin = 0, ymin = 0, xmax = 0, ymax = 0;
                    if (std::regex_search(objStr, sm, xmin_re)) xmin = std::stoi(sm[1].str());
                    if (std::regex_search(objStr, sm, ymin_re)) ymin = std::stoi(sm[1].str());
                    if (std::regex_search(objStr, sm, xmax_re)) xmax = std::stoi(sm[1].str());
                    if (std::regex_search(objStr, sm, ymax_re)) ymax = std::stoi(sm[1].str());
                    Detection det;
                    det.bbox = cv::Rect(xmin, ymin, xmax - xmin, ymax - ymin);
                    det.confidence = 1.0f;
                    det.class_name = clsName;
                    det.clipToImage(de.image.size());
                    int clsId = -1;
                    for (size_t i = 0; i < dataset.classes.size(); ++i) {
                        if (dataset.classes[i] == clsName) { clsId = static_cast<int>(i); break; }
                    }
                    if (clsId < 0) {
                        clsId = static_cast<int>(dataset.classes.size());
                        dataset.classes.push_back(clsName);
                    }
                    det.class_id = clsId;
                    de.detections.add(std::move(det));
                }
            }
            dataset.entries.push_back(std::move(de));
        }
        VPP_LOG_INFO("fromPascalVOC: 加载了 " + std::to_string(dataset.entries.size()) + " 个样本");
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("fromPascalVOC异常: ") + e.what());
    }
    return dataset;
}

void Dataset::toPascalVOC(const std::string& images_dir, const std::string& annotations_dir) {
    try {
        namespace fs = std::filesystem;
        fs::create_directories(images_dir);
        fs::create_directories(annotations_dir);
        for (const auto& entry : entries) {
            fs::path imgPath(entry.image_path);
            std::string filename = imgPath.filename().string();
            std::string stem = imgPath.stem().string();
            std::string destImg = images_dir + "/" + filename;
            if (!entry.image.empty()) cv::imwrite(destImg, entry.image);
            std::string xmlPath = annotations_dir + "/" + stem + ".xml";
            std::ofstream f(xmlPath);
            if (!f.is_open()) continue;
            int w = entry.image.empty() ? 0 : entry.image.cols;
            int h = entry.image.empty() ? 0 : entry.image.rows;
            int d = entry.image.empty() ? 3 : entry.image.channels();
            f << "<annotation>\n  <folder>" << xmlEscape(fs::path(images_dir).filename().string())
              << "</folder>\n  <filename>" << xmlEscape(filename) << "</filename>\n"
              << "  <size>\n    <width>" << w << "</width>\n    <height>" << h
              << "</height>\n    <depth>" << d << "</depth>\n  </size>\n";
            for (const auto& det : entry.detections.items) {
                std::string clsName = det.class_id >= 0 && det.class_id < static_cast<int>(classes.size())
                                      ? classes[det.class_id] : det.class_name;
                if (clsName.empty()) clsName = "class_" + std::to_string(det.class_id);
                f << "  <object>\n    <name>" << xmlEscape(clsName) << "</name>\n"
                  << "    <difficult>0</difficult>\n    <bndbox>\n"
                  << "      <xmin>" << det.bbox.x << "</xmin>\n      <ymin>" << det.bbox.y << "</ymin>\n"
                  << "      <xmax>" << det.bbox.x + det.bbox.width << "</xmax>\n"
                  << "      <ymax>" << det.bbox.y + det.bbox.height << "</ymax>\n"
                  << "    </bndbox>\n  </object>\n";
            }
            f << "</annotation>\n";
        }
        VPP_LOG_INFO("toPascalVOC: 导出了 " + std::to_string(entries.size()) + " 个样本");
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("toPascalVOC异常: ") + e.what());
    }
}

// ===================== Split / Merge =====================

Dataset Dataset::split(float ratio) const {
    Dataset result;
    result.classes = classes;
    try {
        std::vector<size_t> indices(entries.size());
        for (size_t i = 0; i < entries.size(); ++i) indices[i] = i;
        std::random_device rd;
        std::mt19937 g(rd());
        std::shuffle(indices.begin(), indices.end(), g);
        size_t splitPoint = static_cast<size_t>(entries.size() * ratio);
        for (size_t i = splitPoint; i < indices.size(); ++i)
            result.entries.push_back(entries[indices[i]]);
        VPP_LOG_INFO("split: " + std::to_string(entries.size() - splitPoint) + "/" +
                     std::to_string(entries.size()) + " 作为验证集");
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("split异常: ") + e.what());
    }
    return result;
}

Dataset Dataset::merge(const std::vector<Dataset>& datasets) {
    Dataset result;
    for (const auto& ds : datasets) {
        for (const auto& cls : ds.classes) {
            if (std::find(result.classes.begin(), result.classes.end(), cls) == result.classes.end())
                result.classes.push_back(cls);
        }
        for (const auto& entry : ds.entries)
            result.entries.push_back(entry);
    }
    VPP_LOG_INFO("merge: 合并了 " + std::to_string(datasets.size()) + " 个数据集");
    return result;
}

} // namespace vpp
