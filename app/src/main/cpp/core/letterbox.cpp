#include "letterbox.h"

#include <algorithm>
#include <cstdlib>

namespace aimbuddy {

namespace {

/// A pixel counts as part of a bar when it is this dark or darker on every channel. Game bars are pure black; a dark
/// scene is not, and a scene that dark has already lost the target.
constexpr int kBarLevel = 12;

/// How much of a column or row is sampled: every `kRowStep` rows, every `kColumnStep` columns. Enough to tell a bar
/// from a picture without reading the whole frame on every capture.
constexpr int kRowStep = 7;
constexpr int kColumnStep = 5;

/// The share of the sampled pixels that may be brighter than a bar before the column is taken for the picture. A bar
/// has none; a dark picture has a few, from a highlight or a lit edge.
constexpr float kBrightShare = 0.002f;

/// True when a column of the frame is a black bar.
bool columnIsBar(const uint8_t* rgba, int height, int stride, int x) {
    int sampled = 0;
    int bright = 0;
    for (int y = 0; y < height; y += kRowStep) {
        const uint8_t* pixel = rgba + static_cast<size_t>(y) * static_cast<size_t>(stride) + static_cast<size_t>(x) * 4;
        ++sampled;
        if (pixel[0] > kBarLevel || pixel[1] > kBarLevel || pixel[2] > kBarLevel) {
            ++bright;
        }
    }
    return sampled > 0 && static_cast<float>(bright) <= kBrightShare * static_cast<float>(sampled);
}

/// True when a row of the frame is a black bar.
bool rowIsBar(const uint8_t* rgba, int width, int stride, int y) {
    const uint8_t* row = rgba + static_cast<size_t>(y) * static_cast<size_t>(stride);
    int sampled = 0;
    int bright = 0;
    for (int x = 0; x < width; x += kColumnStep) {
        const uint8_t* pixel = row + static_cast<size_t>(x) * 4;
        ++sampled;
        if (pixel[0] > kBarLevel || pixel[1] > kBarLevel || pixel[2] > kBarLevel) {
            ++bright;
        }
    }
    return sampled > 0 && static_cast<float>(bright) <= kBrightShare * static_cast<float>(sampled);
}

}  // namespace

PictureRect findPicture(const uint8_t* rgba, int width, int height, int stride, float maxShare) {
    PictureRect picture;
    picture.left = 0;
    picture.top = 0;
    picture.right = width;
    picture.bottom = height;
    if (rgba == nullptr || width <= 1 || height <= 1 || stride < width * 4) {
        return picture;
    }
    // Bars can take a good share of one side each (his screen: 420 of 2400), so each axis is capped on its own.
    const int maxColumns = static_cast<int>(static_cast<float>(width) * maxShare);
    const int maxRows = static_cast<int>(static_cast<float>(height) * maxShare);

    int left = 0;
    while (left < maxColumns && columnIsBar(rgba, height, stride, left)) {
        ++left;
    }
    int right = width - 1;
    while (right > width - 1 - maxColumns && right > left && columnIsBar(rgba, height, stride, right)) {
        --right;
    }
    int top = 0;
    while (top < maxRows && rowIsBar(rgba, width, stride, top)) {
        ++top;
    }
    int bottom = height - 1;
    while (bottom > height - 1 - maxRows && bottom > top && rowIsBar(rgba, width, stride, bottom)) {
        --bottom;
    }

    // Nothing left once the bars are taken off: the frame is black or unreadable, so the whole of it is the answer and
    // the detector gets what it always did.
    if (right - left < width / 4 || bottom - top < height / 4) {
        return picture;
    }
    picture.left = left;
    picture.top = top;
    picture.right = right + 1;
    picture.bottom = bottom + 1;
    return picture;
}

}  // namespace aimbuddy
