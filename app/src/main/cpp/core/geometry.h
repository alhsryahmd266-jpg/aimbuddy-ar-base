#ifndef AIMBUDDY_CORE_GEOMETRY_H
#define AIMBUDDY_CORE_GEOMETRY_H

#include <algorithm>
#include <cmath>

#include "letterbox.h"

namespace aimbuddy {

/// The capture is the screen shrunk with its shape kept and both sides rounded to even pixels: two grids whose
/// shapes differ by more than this share come from two different screen sizes.
constexpr float kShapeTolerance = 0.02f;

/**
 * Sizes of the two pixel grids the pipeline converts between.
 *
 * The screen grid is the overlay's landscape grid; the capture grid is the ImageReader's.
 * Both have the same aspect ratio, so one scale factor maps either axis.
 */
struct CaptureGeometry {
    int screenWidth = 0;
    int screenHeight = 0;
    int captureWidth = 0;
    int captureHeight = 0;

    bool isValid() const {
        return screenWidth > 0 && screenHeight > 0 && captureWidth > 0 && captureHeight > 0;
    }
    /// True when the capture image has the screen's shape. While the display changes size, frames of the new size
    /// arrive before the new screen size is known, and mapped with the old one their boxes would land in the wrong places.
    bool hasScreenShape() const {
        const float screenShape = static_cast<float>(screenWidth) * static_cast<float>(captureHeight);
        const float captureShape = static_cast<float>(captureWidth) * static_cast<float>(screenHeight);
        return std::fabs(captureShape - screenShape) <= kShapeTolerance * screenShape;
    }
    /// Screen pixels per capture pixel.
    float screenPerCapture() const {
        return static_cast<float>(screenWidth) / static_cast<float>(captureWidth);
    }
};

/// Square region of the capture image the detector looks at, in capture pixels.
struct RoiRect {
    int x = 0;
    int y = 0;
    int side = 0;
};

/// The ROI is never larger than this many times the model input.
constexpr float kMaxRoiToModelRatio = 1.75f;

/**
 * The smallest region, as a share of the model input. A region smaller than the input is upscaled, which blurs it a
 * little, and that is what a player asks for when they shrink the vision area to a small square: the alternative is a
 * region pinned at the model input's size, which on a 1080 wide screen is more than half the width and made the size
 * slider look like it did nothing.
 */
constexpr float kMinRoiToModelRatio = 0.125f;

/**
 * Chooses the detector's square region from the detection-zone radius (in screen pixels).
 *
 * The side is the zone's diameter converted to capture pixels, kept between an eighth of the model input
 * (a small square the player chose, upscaled) and 1.75 times it (a mild shrink that still keeps distant
 * targets visible). The region is centred on the screen
 * centre and clamped to stay inside the capture image. A capture whose shape is not the screen's (one frame of a
 * display that is changing size) gives no region, so that frame is left out.
 */
inline RoiRect computeRoi(const CaptureGeometry& geometry, float zoneRadiusScreenPx, int modelSize) {
    RoiRect roi;
    if (!geometry.isValid() || !geometry.hasScreenShape() || modelSize <= 0) {
        return roi;
    }
    const float captureSideF = 2.0f * zoneRadiusScreenPx / geometry.screenPerCapture();
    const int shortEdge = std::min(geometry.captureWidth, geometry.captureHeight);
    const int maxSide = std::min(static_cast<int>(static_cast<float>(modelSize) * kMaxRoiToModelRatio), shortEdge);
    const int minSide = std::min(std::max(static_cast<int>(static_cast<float>(modelSize) * kMinRoiToModelRatio), 64),
                                 maxSide);
    int side = static_cast<int>(captureSideF + 0.5f);
    side = std::max(minSide, std::min(side, maxSide));
    side &= ~1;  // even, so the centre lands on a pixel boundary
    roi.side = side;
    roi.x = std::max(0, (geometry.captureWidth - side) / 2);
    roi.y = std::max(0, (geometry.captureHeight - side) / 2);
    return roi;
}

/**
 * The same, inside the game's picture rather than the whole captured frame: a letterboxed game leaves black bars at
 * the sides, and the region is placed inside the picture and centred on it, so none of the bars reach the detector.
 * The region is never bigger than the picture, and a frame with no bars gives exactly what computeRoi gives.
 */
inline RoiRect computeRoiInPicture(const CaptureGeometry& geometry, float zoneRadiusScreenPx, int modelSize,
                                   const PictureRect& picture) {
    RoiRect roi = computeRoi(geometry, zoneRadiusScreenPx, modelSize);
    if (roi.side <= 0 || !picture.valid()) {
        return roi;
    }
    const int pictureSide = std::min(picture.width(), picture.height());
    const int side = std::min(roi.side, pictureSide);
    roi.side = side;
    roi.x = picture.left + (picture.width() - side) / 2;
    roi.y = picture.top + (picture.height() - side) / 2;
    return roi;
}

}  // namespace aimbuddy

#endif  // AIMBUDDY_CORE_GEOMETRY_H
