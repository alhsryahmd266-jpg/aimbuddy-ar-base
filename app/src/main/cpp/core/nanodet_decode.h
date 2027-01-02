#ifndef AIMBUDDY_CORE_NANODET_DECODE_H
#define AIMBUDDY_CORE_NANODET_DECODE_H

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "detection_decoder.h"

namespace aimbuddy {

/**
 * NanoDet-Plus's head, read the way the network writes it.
 *
 * NanoDet-Plus is not a YOLO either: for each of four strides it writes a classification tensor (one row per cell, one
 * value per class, already through a sigmoid) and a box tensor of four sides times eight bins a side. A side is not a
 * number but a distribution over eight bins - Generalised Focal Loss - so the distance is the distribution's own
 * expectation, counted in cells of that stride.
 *
 * Pure: plain arrays, no ncnn, so it is tested on any machine.
 */

/// The strides NanoDet-Plus detects at, and the bins it spreads each side of a box over.
constexpr int kNanodetStrides[4] = {8, 16, 32, 64};
constexpr int kNanodetBins = 8;
constexpr int kNanodetBoxValues = 4 * kNanodetBins;   // left, top, right and bottom, eight bins each

/// Rows a stride's tensors hold for an input of `inputSize` pixels: one cell each.
inline int nanodetRowsFor(int inputSize, int stride) {
    const int grid = inputSize / stride;
    return grid * grid;
}

/// The distance one side of a box stands for: the expectation of its eight bins, in cells of the stride.
inline float nanodetSide(const float* bins) {
    float best = bins[0];
    for (int i = 1; i < kNanodetBins; ++i) {
        best = std::max(best, bins[i]);
    }
    float total = 0.0f;
    float weighted = 0.0f;
    for (int i = 0; i < kNanodetBins; ++i) {
        const float weight = std::exp(bins[i] - best);   // softmax, shifted so the largest is 1
        total += weight;
        weighted += weight * static_cast<float>(i);
    }
    return total > 0.0f ? weighted / total : 0.0f;
}

/**
 * Decodes one stride into boxes in input pixels.
 *
 * `scores` holds `rows` by `classCount` values, `boxes` holds `rows` by `kNanodetBoxValues`, both in the network's own
 * order: row by row across the grid. Every box written is class 0, the only class the app uses. Returns how many.
 */
inline int decodeNanodetStride(const float* scores, const float* boxes, int rows, int classCount, int stride,
                               int inputSize, float minScore, ModelBox* out, int capacity) {
    if (scores == nullptr || boxes == nullptr || out == nullptr || capacity <= 0 || classCount <= 0 || stride <= 0 ||
        inputSize <= 0) {
        return 0;
    }
    const int grid = inputSize / stride;
    if (grid <= 0) {
        return 0;
    }
    int written = 0;
    for (int i = 0; i < rows && written < capacity; ++i) {
        const float score = scores[static_cast<size_t>(i) * static_cast<size_t>(classCount)];
        if (!(score >= minScore)) {
            continue;
        }
        const int cx = i % grid;
        const int cy = i / grid;
        if (cy >= grid) {
            break;
        }
        const float* row = boxes + static_cast<size_t>(i) * static_cast<size_t>(kNanodetBoxValues);
        const float left = nanodetSide(row) * static_cast<float>(stride);
        const float top = nanodetSide(row + kNanodetBins) * static_cast<float>(stride);
        const float right = nanodetSide(row + 2 * kNanodetBins) * static_cast<float>(stride);
        const float bottom = nanodetSide(row + 3 * kNanodetBins) * static_cast<float>(stride);
        if (!(std::isfinite(left) && std::isfinite(top) && std::isfinite(right) && std::isfinite(bottom))) {
            continue;
        }
        const float centreX = (static_cast<float>(cx) + 0.5f) * static_cast<float>(stride);
        const float centreY = (static_cast<float>(cy) + 0.5f) * static_cast<float>(stride);
        ModelBox candidate;
        candidate.left = centreX - left;
        candidate.top = centreY - top;
        candidate.right = centreX + right;
        candidate.bottom = centreY + bottom;
        if (candidate.right - candidate.left < 1.0f || candidate.bottom - candidate.top < 1.0f) {
            continue;
        }
        candidate.score = score;
        candidate.classId = 0;
        candidate.clipFlags = kClipNone;
        out[written++] = candidate;
    }
    return written;
}

}  // namespace aimbuddy

#endif  // AIMBUDDY_CORE_NANODET_DECODE_H
