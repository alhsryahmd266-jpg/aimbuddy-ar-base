#ifndef AIMBUDDY_CORE_RED_SCORE_H
#define AIMBUDDY_CORE_RED_SCORE_H

#include <algorithm>
#include <cstdint>

namespace aimbuddy {

/**
 * How much of the upper half of a box is the marker: two small, bright, glowing red points on the enemy's upper arms
 * or shoulders.
 *
 * What it is not: a red container, a red HUD bar, dull red clothing, blood on a wall. The marker is a light, so it is
 * much brighter than any red paint and its red is far above the green and blue in the same pixel, and it is small - a
 * patch that fills a good part of the person is a red object behind him, not the marker. So the box is read only over
 * the upper half of the person, and a box only counts when the bright red in it is small.
 *
 * Pure: a plain picture in memory, so it is tested on any machine.
 */

/// A pixel counts as the marker's red only when it is a bright light: this bright, and this far above both other
/// channels. Dull red paint and red cloth sit well below this.
constexpr int kRedMinimum = 170;
constexpr int kRedOverOthers = 90;

/// The marker sits on the upper arms and shoulders, so only the top of the person is read: this share of the box.
constexpr int kMarkerBandPercent = 55;

/// A box that is barely taller than it is wide is a head, not a whole person. A head detector boxes the head alone, and
/// the marker's glow sits on the shoulders just below that box, so a band under the box is read for these too.
constexpr float kHeadBoxMaxAspect = 1.35f;

/// How far under a head box the shoulders are read: this share of the head's own height, below the box.
constexpr int kShoulderBandPercent = 70;

/// True when one RGBA pixel is the saturated red of the marker.
inline bool isMarkerRed(uint8_t r, uint8_t g, uint8_t b) {
    return r >= kRedMinimum && (static_cast<int>(r) - static_cast<int>(g)) >= kRedOverOthers &&
           (static_cast<int>(r) - static_cast<int>(b)) >= kRedOverOthers;
}

/**
 * The share (0 to 1) of the band of `box` that runs from `fromPercent` to `toPercent` of the box's own height, where
 * 100 is the bottom of the box.
 *
 * `rgba` is the picture, `width` by `height` pixels, `rowBytes` apart, with four bytes a pixel. `box` is left, top,
 * right, bottom in the picture's own pixels. The band is read on a grid of at most `gridSide` by `gridSide` points, so
 * the cost does not grow with the size of the box. A band that runs past the bottom of the box reads the picture just
 * below it, which is how a head box reaches the shoulders its marker sits on. The band's width is the box's width. A
 * band that lies outside the picture scores 0.
 */
inline float redShareOfBand(const uint8_t* rgba, int width, int height, int rowBytes, const float box[4],
                            int fromPercent, int toPercent, int gridSide = 24) {
    if (rgba == nullptr || width <= 0 || height <= 0 || gridSide <= 0) {
        return 0.0f;
    }
    const int left = std::max(0, static_cast<int>(box[0]));
    const int right = std::min(width, static_cast<int>(box[2]));
    const float boxTop = box[1];
    const float boxHeight = std::max(1.0f, box[3] - box[1]);
    const int bandTop = static_cast<int>(boxTop + boxHeight * static_cast<float>(fromPercent) / 100.0f);
    const int bandBottomWanted = static_cast<int>(boxTop + boxHeight * static_cast<float>(toPercent) / 100.0f);
    int top = std::max(0, bandTop);
    int bottom = std::min(height, bandBottomWanted);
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

/// The share (0 to 1) of the top of `box` that is the marker's red: the band a whole person's box is read over.
inline float redShareOf(const uint8_t* rgba, int width, int height, int rowBytes, const float box[4], int gridSide = 24) {
    return redShareOfBand(rgba, width, height, rowBytes, box, 0, kMarkerBandPercent, gridSide);
}

/**
 * The window a marked person's bright red falls in. Below the floor a couple of stray samples are noise; above the
 * ceiling the red is not two small points on the arms but a red thing filling the person - a barrel, a HUD bar, a red
 * wall - and that must never make an unmarked enemy look marked.
 */
constexpr float kMarkedRedShare = 0.012f;
constexpr float kMarkedRedShareMax = 0.35f;

inline bool boxIsMarkedRed(float redShare) { return redShare >= kMarkedRedShare && redShare <= kMarkedRedShareMax; }

}  // namespace aimbuddy

#endif  // AIMBUDDY_CORE_RED_SCORE_H
