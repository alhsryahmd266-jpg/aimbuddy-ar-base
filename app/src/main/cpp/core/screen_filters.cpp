#include "screen_filters.h"

#include <algorithm>

namespace aimbuddy {

namespace {

/// The ally squad tile colours: purple, orange, cyan and green (the numbered 1 to 4 tiles).
bool isAllyTileColour(const uint8_t* px) {
    const int r = px[0], g = px[1], b = px[2];
    const bool purple = b >= 110 && r >= 80 && g + 40 <= b && g + 25 <= r;
    const bool orange = r >= 150 && g >= 60 && g <= 180 && b <= 90 && r - b >= 90;
    const bool cyan = g >= 150 && b >= 150 && r <= 130 && g - r >= 50;
    const bool green = g >= 120 && r <= 140 && b <= 130 && g - r >= 40 && g - b >= 40;
    return purple || orange || cyan || green;
}

/// Bright and colourless: the white of a name plate and of interface text.
bool nearWhite(const uint8_t* px) {
    const int r = px[0], g = px[1], b = px[2];
    const int hi = std::max(r, std::max(g, b));
    const int lo = std::min(r, std::min(g, b));
    return hi >= 190 && hi - lo <= 45;
}

/// True when six white bars are stacked in the strip just above the box: the squadmate's name plate.
bool hasAllyPlate(const Detection& d, const uint8_t* pixels, int side, int roiX, int roiY, float perCapture) {
    if (perCapture <= 0.0f) {
        return false;
    }
    const int left = std::max(0, static_cast<int>((d.x) / perCapture) - roiX);
    const int right = std::min(side - 1, static_cast<int>((d.x + d.width) / perCapture) - roiX);
    const int bottom = std::min(side - 1, static_cast<int>(d.y / perCapture) - roiY);
    const int strip = std::max(4, static_cast<int>((d.height * 0.35f) / perCapture));
    const int top = std::max(0, bottom - strip);
    if (right - left < 4 || bottom - top < 3) {
        return false;
    }
    int bars = 0;
    bool inBar = false;
    int coloured = 0;
    int total = 0;
    for (int y = top; y <= bottom; ++y) {
        int white = 0;
        for (int x = left; x <= right; ++x) {
            const uint8_t* px = &pixels[(y * side + x) * 4];
            if (nearWhite(px)) {
                ++white;
            }
            if (isAllyTileColour(px)) {
                ++coloured;
            }
            ++total;
        }
        const int span = right - left + 1;
        const bool bar = white * 100 >= span * 25;
        if (bar && !inBar) {
            ++bars;
        }
        inBar = bar;
    }
    // The ally mark: six white squares (or the numbered coloured badge) over the head.
    return bars >= 6 || (total > 0 && coloured * 100 >= total * 8);
}

/// True when the inside of the box is rows of bright text: interface panels, not a figure.
bool looksLikeInterfaceText(const Detection& d, const uint8_t* pixels, int side, int roiX, int roiY, float perCapture) {
    if (perCapture <= 0.0f) {
        return false;
    }
    const int left = std::max(0, static_cast<int>(d.x / perCapture) - roiX);
    const int right = std::min(side - 1, static_cast<int>((d.x + d.width) / perCapture) - roiX);
    const int top = std::max(0, static_cast<int>(d.y / perCapture) - roiY);
    const int bottom = std::min(side - 1, static_cast<int>((d.y + d.height) / perCapture) - roiY);
    if (right - left < 6 || bottom - top < 4) {
        return false;
    }
    int textRows = 0;
    for (int y = top; y <= bottom; ++y) {
        int white = 0;
        for (int x = left; x <= right; ++x) {
            if (nearWhite(&pixels[(y * side + x) * 4])) {
                ++white;
            }
        }
        const int span = right - left + 1;
        if (white * 100 >= span * 18) {
            ++textRows;
        }
    }
    return textRows >= 3;
}

}  // namespace

int filterScreenDecor(Detection* detections, int count, const uint8_t* pixels, int side, int roiX, int roiY,
                      float screenPerCapture, int screenHeight) {
    if (detections == nullptr || count <= 0 || side <= 0) {
        return count;
    }
    int kept = 0;
    for (int i = 0; i < count; ++i) {
        const Detection& d = detections[i];
        // The HUD lives in the top and bottom strips of the screen.
        if (screenHeight > 0) {
            const float centreY = d.y + d.height * 0.5f;
            if (centreY < screenHeight * 0.10f || centreY > screenHeight * 0.90f) {
                continue;
            }
        }
        if (pixels != nullptr && (hasAllyPlate(d, pixels, side, roiX, roiY, screenPerCapture) ||
                                  looksLikeInterfaceText(d, pixels, side, roiX, roiY, screenPerCapture))) {
            continue;
        }
        if (kept != i) {
            detections[kept] = detections[i];
        }
        ++kept;
    }
    return kept;
}

}  // namespace aimbuddy
