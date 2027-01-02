#ifndef AIMBUDDY_CORE_SCRFD_DECODE_H
#define AIMBUDDY_CORE_SCRFD_DECODE_H

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "detection_decoder.h"

namespace aimbuddy {

/**
 * SCRFD's head, read the way the network writes it.
 *
 * SCRFD is a face detector (InsightFace), not a YOLO: it does not produce one tensor of [4 + classes] rows. It produces
 * a score tensor and a box tensor for each of three strides, and two anchors at every cell of every stride. The score
 * has already been through a sigmoid inside the exported network, and a box is not a centre and a size but four
 * distances - to the left, the top, the right and the bottom - measured in cells of that stride.
 *
 * Pure: plain arrays in memory, no ncnn, so it is tested on any machine.
 */

/// The strides SCRFD detects at, and the anchors it places at every cell of each.
constexpr int kScrfdStrides[3] = {8, 16, 32};
constexpr int kScrfdAnchorsPerCell = 2;

/// Rows a stride's tensors hold for an input of `inputSize` pixels: every cell, times the anchors.
inline int scrfdRowsFor(int inputSize, int stride) {
    const int grid = inputSize / stride;
    return grid * grid * kScrfdAnchorsPerCell;
}

/**
 * Decodes one stride into boxes in input pixels.
 *
 * `scores` holds `rows` confidences, `boxes` holds `rows` by 4 distances (left, top, right, bottom) in stride units,
 * both in the order the network writes them: row by row, two anchors a cell. Every box is class 0 - a face, which the
 * app's description gives the head role. Returns how many boxes were written.
 */
inline int decodeScrfdStride(const float* scores, const float* boxes, int rows, int stride, int inputSize,
                             float minScore, ModelBox* out, int capacity) {
    if (scores == nullptr || boxes == nullptr || out == nullptr || capacity <= 0 || stride <= 0 || inputSize <= 0) {
        return 0;
    }
    const int grid = inputSize / stride;
    if (grid <= 0) {
        return 0;
    }
    int written = 0;
    for (int i = 0; i < rows && written < capacity; ++i) {
        const float score = scores[i];
        if (!(score >= minScore)) {
            continue;
        }
        // Two anchors share a cell: the cell is the row divided by the anchors, then row by row across the grid.
        const int cell = i / kScrfdAnchorsPerCell;
        const int cx = cell % grid;
        const int cy = cell / grid;
        if (cy >= grid) {
            break;
        }
        const float centreX = (static_cast<float>(cx) + 0.5f) * static_cast<float>(stride);
        const float centreY = (static_cast<float>(cy) + 0.5f) * static_cast<float>(stride);
        const float* box = boxes + static_cast<size_t>(i) * 4;
        const float left = box[0] * static_cast<float>(stride);
        const float top = box[1] * static_cast<float>(stride);
        const float right = box[2] * static_cast<float>(stride);
        const float bottom = box[3] * static_cast<float>(stride);
        if (!(std::isfinite(left) && std::isfinite(top) && std::isfinite(right) && std::isfinite(bottom))) {
            continue;
        }
        ModelBox candidate;
        candidate.left = centreX - left;
        candidate.top = centreY - top;
        candidate.right = centreX + right;
        candidate.bottom = centreY + bottom;
        if (candidate.right - candidate.left < 1.0f || candidate.bottom - candidate.top < 1.0f) {
            continue;
        }
        candidate.score = score;
        candidate.classId = 0;   // a face; the description gives class 0 the head role
        candidate.clipFlags = kClipNone;
        out[written++] = candidate;
    }
    return written;
}

/// One box's overlap with another, as intersection over union.
inline float scrfdIou(const ModelBox& a, const ModelBox& b) {
    const float left = std::max(a.left, b.left);
    const float top = std::max(a.top, b.top);
    const float right = std::min(a.right, b.right);
    const float bottom = std::min(a.bottom, b.bottom);
    const float overlap = std::max(0.0f, right - left) * std::max(0.0f, bottom - top);
    const float areaA = std::max(0.0f, a.right - a.left) * std::max(0.0f, a.bottom - a.top);
    const float areaB = std::max(0.0f, b.right - b.left) * std::max(0.0f, b.bottom - b.top);
    const float total = areaA + areaB - overlap;
    return total > 0.0f ? overlap / total : 0.0f;
}

/// Keeps the strongest of a set of overlapping boxes, in place. Returns how many are left.
inline int scrfdSuppress(ModelBox* boxes, int count, float iou) {
    if (boxes == nullptr || count <= 1) {
        return count;
    }
    std::sort(boxes, boxes + count, [](const ModelBox& a, const ModelBox& b) { return a.score > b.score; });
    int kept = 0;
    for (int i = 0; i < count; ++i) {
        bool duplicate = false;
        for (int k = 0; k < kept && !duplicate; ++k) {
            duplicate = scrfdIou(boxes[k], boxes[i]) > iou;
        }
        if (!duplicate) {
            boxes[kept++] = boxes[i];
        }
    }
    return kept;
}

}  // namespace aimbuddy

#endif  // AIMBUDDY_CORE_SCRFD_DECODE_H
