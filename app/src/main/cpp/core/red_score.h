#ifndef AIMBUDDY_CORE_RED_SCORE_H
#define AIMBUDDY_CORE_RED_SCORE_H

#include <algorithm>
#include <cstdint>

namespace aimbuddy {

/**
 * How much of a box is a saturated red - the glow an enemy carries on a shoulder or over the eyes.
 *
 * The detector's region is already in memory for every frame, so the answer costs a few hundred reads: the box is
 * sampled on a small grid and each sample is asked whether it is a strong red. Blue-ish or dull reds (a red container,
 * a shirt, blood on a wall) do not count: the marker is a light, so it is bright and its red is far above the green and
 * blue in the same pixel.
 *
 * Pure: a plain picture in memory, so it is tested on any machine.
 */

/// A pixel counts as the marker's red when red is at least this bright and this far above both other channels.
constexpr int kRedMinimum = 120;
constexpr int kRedOverOthers = 70;

/// True when one RGBA pixel is the saturated red of the marker.
inline bool isMarkerRed(uint8_t r, uint8_t g, uint8_t b) {
    return r >= kRedMinimum && (static_cast<int>(r) - static_cast<int>(g)) >= kRedOverOthers &&
           (static_cast<int>(r) - static_cast<int>(b)) >= kRedOverOthers;
}

/**
 * The share (0 to 1) of `box` that is the marker's red.
 *
 * `rgba` is the picture, `width` by `height` pixels, `rowBytes` apart, with four bytes a pixel. `box` is left, top,
 * right, bottom in the picture's own pixels. The box is sampled on a grid of at most `gridSide` by `gridSide` points,
 * so the cost does not grow with the size of the box. A box that lies outside the picture scores 0.
 */
inline float redShareOf(const uint8_t* rgba, int width, int height, int rowBytes, const float box[4], int gridSide = 12) {
    if (rgba == nullptr || width <= 0 || height <= 0 || gridSide <= 0) {
        return 0.0f;
    }
    const int left = std::max(0, static_cast<int>(box[0]));
    const int top = std::max(0, static_cast<int>(box[1]));
    const int right = std::min(width, static_cast<int>(box[2]));
    const int bottom = std::min(height, static_cast<int>(box[3]));
    if (right <= left || bottom <= top) {
        return 0.0f;
    }
    int red = 0;
    int looked = 0;
    for (int i = 0; i < gridSide; ++i) {
        const int y = top + (bottom - top) * (2 * i + 1) / (2 * gridSide);
        const uint8_t* row = rgba + static_cast<size_t>(y) * static_cast<size_t>(rowBytes);
        for (int j = 0; j < gridSide; ++j) {
            const int x = left + (right - left) * (2 * j + 1) / (2 * gridSide);
            const uint8_t* pixel = row + static_cast<size_t>(x) * 4;
            ++looked;
            if (isMarkerRed(pixel[0], pixel[1], pixel[2])) {
                ++red;
            }
        }
    }
    return looked > 0 ? static_cast<float>(red) / static_cast<float>(looked) : 0.0f;
}

/**
 * True when enough of the box is the marker's red to call this person marked. A single stray sample is not enough: the
 * glow covers a good part of the shoulder or the goggles, so a few percent of the box is what a marked enemy shows.
 */
constexpr float kMarkedRedShare = 0.02f;

inline bool boxIsMarkedRed(float redShare) { return redShare >= kMarkedRedShare; }

}  // namespace aimbuddy

#endif  // AIMBUDDY_CORE_RED_SCORE_H
