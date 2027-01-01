#ifndef AIMBUDDY_CORE_LETTERBOX_H
#define AIMBUDDY_CORE_LETTERBOX_H

#include <cstdint>

namespace aimbuddy {

/// The part of a captured frame that is really the game's picture, in capture pixels.
struct PictureRect {
    int left = 0;
    int top = 0;
    int right = 0;    ///< Exclusive.
    int bottom = 0;   ///< Exclusive.

    int width() const { return right - left; }
    int height() const { return bottom - top; }
    bool valid() const { return right > left && bottom > top; }
    bool isWholeFrame(int frameWidth, int frameHeight) const {
        return left == 0 && top == 0 && right == frameWidth && bottom == frameHeight;
    }
};

/**
 * Finds the game's picture inside a captured frame that may be letterboxed.
 *
 * A game that keeps a wider aspect than the screen leaves black bars down the sides (or along the top and bottom), and
 * those bars are not part of the picture: fed to the detector they waste input and shrink every target by the share
 * the bars take. This measures where the bars end, by walking in from each edge while the pixels are black.
 *
 * The walk stops at the first column or row that is not black, so a dark scene is never mistaken for a bar: a bar is
 * uniformly black, and a dark picture still has some variation in it. Only the outer `maxShare` of each side of the frame is looked
 * at, so a mostly black scene cannot shrink the picture to nothing.
 *
 * @param rgba   Tightly packed RGBA pixels, `width` * 4 bytes per row.
 * @param stride Row length in bytes (at least width * 4).
 * @return The picture. The whole frame when there are no bars.
 */
PictureRect findPicture(const uint8_t* rgba, int width, int height, int stride, float maxShare = 0.45f);

}  // namespace aimbuddy

#endif  // AIMBUDDY_CORE_LETTERBOX_H
