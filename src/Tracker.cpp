// Tracker.cpp - IOU跟踪器实现
// 贪心匹配 + 丢失帧计数 + 自动清理
#include "Tracker.h"
#include "Logger.h"
#include <algorithm>
#include <cmath>

namespace vpp {

IoUTracker::IoUTracker(float iou_threshold, int max_lost)
    : iou_threshold_(iou_threshold), max_lost_(max_lost) {
    VPP_LOG_INFO("IoUTracker初始化: threshold=" + std::to_string(iou_threshold) +
                 " max_lost=" + std::to_string(max_lost));
}

// 计算两个矩形的IoU (Intersection over Union)
float IoUTracker::calculateIoU(const cv::Rect& a, const cv::Rect& b) const {
    int x1 = std::max(a.x, b.x);
    int y1 = std::max(a.y, b.y);
    int x2 = std::min(a.x + a.width, b.x + b.width);
    int y2 = std::min(a.y + a.height, b.y + b.height);
    int interW = x2 - x1;
    int interH = y2 - y1;
    if (interW <= 0 || interH <= 0) return 0.0f;
    float interArea = static_cast<float>(interW * interH);
    float unionArea = static_cast<float>(a.area() + b.area()) - interArea;
    if (unionArea <= 0) return 0.0f;
    return interArea / unionArea;
}

// 更新跟踪: 为每个Detection分配tracker_id
void IoUTracker::update(Detections& detections) {
    try {
        const size_t n_det = detections.size();
        const size_t n_trk = tracks_.size();

        // Step 1: 构建IoU矩阵 [n_trk x n_det]
        std::vector<std::vector<float>> iouMatrix(n_trk, std::vector<float>(n_det, 0.0f));
        for (size_t t = 0; t < n_trk; ++t) {
            for (size_t d = 0; d < n_det; ++d) {
                iouMatrix[t][d] = calculateIoU(tracks_[t].last_bbox, detections.items[d].bbox);
            }
        }

        // Step 2: 贪心匹配 (每次选IoU最大的配对)
        std::vector<bool> det_matched(n_det, false);
        std::vector<bool> trk_matched(n_trk, false);
        std::vector<std::pair<size_t, size_t>> matches;

        if (n_trk > 0 && n_det > 0) {
            while (true) {
                float best_iou = 0.0f;
                int best_t = -1, best_d = -1;
                for (size_t t = 0; t < n_trk; ++t) {
                    if (trk_matched[t]) continue;
                    for (size_t d = 0; d < n_det; ++d) {
                        if (det_matched[d]) continue;
                        if (iouMatrix[t][d] > best_iou) {
                            best_iou = iouMatrix[t][d];
                            best_t = static_cast<int>(t);
                            best_d = static_cast<int>(d);
                        }
                    }
                }
                if (best_t < 0 || best_iou < iou_threshold_) break;
                matches.emplace_back(static_cast<size_t>(best_t), static_cast<size_t>(best_d));
                trk_matched[best_t] = true;
                det_matched[best_d] = true;
            }
        }

        // Step 3: 匹配的检测分配已有tracker_id
        for (const auto& [t_idx, d_idx] : matches) {
            tracks_[t_idx].last_bbox = detections.items[d_idx].bbox;
            tracks_[t_idx].lost_count = 0;
            tracks_[t_idx].active = true;
            detections.items[d_idx].tracker_id = tracks_[t_idx].id;
        }

        // Step 4: 未匹配的检测创建新跟踪
        for (size_t d = 0; d < n_det; ++d) {
            if (det_matched[d]) continue;
            TrackInfo info;
            info.id = next_id_++;
            info.last_bbox = detections.items[d].bbox;
            info.lost_count = 0;
            info.active = true;
            tracks_.push_back(std::move(info));
            detections.items[d].tracker_id = info.id;
            VPP_LOG_DEBUG("新建跟踪: ID=" + std::to_string(info.id));
        }

        // Step 5: 未匹配的跟踪增加丢失计数，清理过期跟踪
        for (size_t t = 0; t < n_trk; ++t) {
            if (trk_matched[t]) continue;
            tracks_[t].lost_count++;
            tracks_[t].active = (tracks_[t].lost_count < max_lost_);
        }

        tracks_.erase(
            std::remove_if(tracks_.begin(), tracks_.end(),
                           [this](const TrackInfo& info) {
                               return info.lost_count >= max_lost_;
                           }),
            tracks_.end());
    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("IoUTracker::update异常: ") + e.what());
    }
}

int IoUTracker::getActiveCount() const {
    int count = 0;
    for (const auto& t : tracks_) {
        if (t.active) count++;
    }
    return count;
}

// ===================== ByteTrack =====================

ByteTrack::ByteTrack(float high_thresh, float low_thresh,
                     float iou_threshold, int max_lost)
    : high_thresh_(high_thresh), low_thresh_(low_thresh),
      iou_threshold_(iou_threshold), max_lost_(max_lost) {
    VPP_LOG_INFO("ByteTrack初始化: high=" + std::to_string(high_thresh) +
                 " low=" + std::to_string(low_thresh) +
                 " iou=" + std::to_string(iou_threshold) +
                 " max_lost=" + std::to_string(max_lost));
}

float ByteTrack::calculateIoU(const cv::Rect& a, const cv::Rect& b) const {
    int x1 = std::max(a.x, b.x);
    int y1 = std::max(a.y, b.y);
    int x2 = std::min(a.x + a.width, b.x + b.width);
    int y2 = std::min(a.y + a.height, b.y + b.height);
    int interW = x2 - x1;
    int interH = y2 - y1;
    if (interW <= 0 || interH <= 0) return 0.0f;
    float interArea = static_cast<float>(interW * interH);
    float unionArea = static_cast<float>(a.area() + b.area()) - interArea;
    if (unionArea <= 0) return 0.0f;
    return interArea / unionArea;
}

std::vector<std::pair<int,int>> ByteTrack::greedyMatch(
    const std::vector<Track>& tracks,
    const std::vector<int>& det_indices,
    const Detections& detections) {

    std::vector<std::pair<int,int>> matches;
    size_t n_trk = tracks.size();
    size_t n_det = det_indices.size();
    if (n_trk == 0 || n_det == 0) return matches;

    // 构建 (iou, track_idx, det_indices_idx) 三元组并按IoU降序排列
    struct IoUEntry {
        float iou;
        int trk_idx;
        int det_pos;  // det_indices中的位置
    };
    std::vector<IoUEntry> entries;
    entries.reserve(n_trk * n_det);
    for (size_t t = 0; t < n_trk; ++t) {
        for (size_t d = 0; d < n_det; ++d) {
            float iou = calculateIoU(tracks[t].bbox,
                                     detections.items[det_indices[d]].bbox);
            if (iou >= iou_threshold_) {
                entries.push_back({iou, static_cast<int>(t),
                                   static_cast<int>(d)});
            }
        }
    }
    std::sort(entries.begin(), entries.end(),
              [](const IoUEntry& a, const IoUEntry& b) {
                  return a.iou > b.iou;
              });

    std::vector<bool> trk_used(n_trk, false);
    std::vector<bool> det_used(n_det, false);

    for (const auto& e : entries) {
        if (trk_used[e.trk_idx] || det_used[e.det_pos]) continue;
        matches.emplace_back(e.trk_idx, e.det_pos);
        trk_used[e.trk_idx] = true;
        det_used[e.det_pos] = true;
    }

    return matches;
}

void ByteTrack::update(Detections& detections) {
    try {
        const size_t n_det = detections.items.size();

        // Step 1: 按置信度分为高分检测和低分检测
        std::vector<int> high_det_indices;  // 高分检测在detections中的索引
        std::vector<int> low_det_indices;   // 低分检测在detections中的索引
        for (size_t i = 0; i < n_det; ++i) {
            float conf = detections.items[i].confidence;
            if (conf >= high_thresh_) {
                high_det_indices.push_back(static_cast<int>(i));
            } else if (conf >= low_thresh_) {
                low_det_indices.push_back(static_cast<int>(i));
            }
            // confidence < low_thresh_ 的检测被忽略（tracker_id保持-1）
        }

        // 记录每个检测是否已被匹配
        std::vector<bool> det_matched(n_det, false);
        // 记录每个track是否已被匹配（基于当前tracks_数量）
        const size_t n_trk = tracks_.size();
        std::vector<bool> trk_matched(n_trk, false);

        // Step 2: 第一阶段 - 高分检测与所有tracks做IoU匹配
        auto high_matches = greedyMatch(tracks_, high_det_indices, detections);
        for (const auto& [t_idx, d_pos] : high_matches) {
            int det_idx = high_det_indices[d_pos];
            trk_matched[t_idx] = true;
            det_matched[det_idx] = true;
            // 更新track
            tracks_[t_idx].bbox = detections.items[det_idx].bbox;
            tracks_[t_idx].score = detections.items[det_idx].confidence;
            tracks_[t_idx].lost_count = 0;
            // 设置Detection的tracker_id
            detections.items[det_idx].tracker_id = tracks_[t_idx].id;
        }

        // Step 3: 第二阶段 - 收集未匹配的tracks，与低分检测做IoU匹配
        std::vector<Track> unmatched_tracks;
        std::vector<int> unmatched_trk_orig_idx;  // 原tracks_中的索引
        for (size_t t = 0; t < tracks_.size(); ++t) {
            if (!trk_matched[t]) {
                unmatched_tracks.push_back(tracks_[t]);
                unmatched_trk_orig_idx.push_back(static_cast<int>(t));
            }
        }

        auto low_matches = greedyMatch(unmatched_tracks, low_det_indices, detections);
        for (const auto& [t_idx, d_pos] : low_matches) {
            int orig_t_idx = unmatched_trk_orig_idx[t_idx];
            int det_idx = low_det_indices[d_pos];
            trk_matched[orig_t_idx] = true;
            det_matched[det_idx] = true;
            // 更新track
            tracks_[orig_t_idx].bbox = detections.items[det_idx].bbox;
            tracks_[orig_t_idx].score = detections.items[det_idx].confidence;
            tracks_[orig_t_idx].lost_count = 0;
            // 设置Detection的tracker_id
            detections.items[det_idx].tracker_id = tracks_[orig_t_idx].id;
        }

        // Step 4: 未匹配的高分检测创建新Track
        for (int det_idx : high_det_indices) {
            if (det_matched[det_idx]) continue;
            Track new_track;
            new_track.id = next_id_++;
            new_track.bbox = detections.items[det_idx].bbox;
            new_track.score = detections.items[det_idx].confidence;
            new_track.lost_count = 0;
            tracks_.push_back(new_track);
            detections.items[det_idx].tracker_id = new_track.id;
            VPP_LOG_DEBUG("ByteTrack新建跟踪: ID=" + std::to_string(new_track.id));
        }

        // 低分未匹配检测的tracker_id保持-1（不创建新track）

        // Step 5: 未匹配的tracks增加lost_count，超过max_lost则删除
        // 只处理在update开始时已存在的tracks（索引 0..n_trk-1）
        for (size_t t = 0; t < n_trk; ++t) {
            if (trk_matched[t]) continue;
            tracks_[t].lost_count++;
        }

        tracks_.erase(
            std::remove_if(tracks_.begin(), tracks_.end(),
                           [this](const Track& trk) {
                               return trk.lost_count > max_lost_;
                           }),
            tracks_.end());

    } catch (const std::exception& e) {
        VPP_LOG_ERROR(std::string("ByteTrack::update异常: ") + e.what());
    }
}

int ByteTrack::getActiveCount() const {
    int count = 0;
    for (const auto& t : tracks_) {
        if (t.lost_count == 0) count++;
    }
    return count;
}

} // namespace vpp
