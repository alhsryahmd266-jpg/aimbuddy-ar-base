#include "screen_filters.h"

#include <algorithm>

namespace aimbuddy {

namespace {

/// Bright and colourless: the white of the six squares of an ally mark.
bool nearWhite(const uint8_t* px) {
    const int r = px[0], g = px[1], b = px[2];
    const int hi = std::max(r, std::max(g, b));
    const int lo = std::min(r, std::min(g, b));
    return hi >= 205 && hi - lo <= 30;
}

/// One of the four ally tile colours: purple, orange, cyan, green.
bool isAllyTileColour(const uint8_t* px) {
    const int r = px[0], g = px[1], b = px[2];
    const bool purple = b >= 110 && r >= 80 && g + 40 <= b && g + 25 <= r;
    const bool orange = r >= 150 && g >= 60 && g <= 180 && b <= 90 && r - b >= 90;
    const bool cyan = g >= 150 && b >= 150 && r <= 130 && g - r >= 50;
    const bool green = g >= 120 && r <= 140 && b <= 130 && g - r >= 40 && g - b >= 40;
    return purple || orange || cyan || green;
}

/// A dark pixel, like the digit inside a tile.
bool isDark(const uint8_t* px) {
    return px[0] < 90 && px[1] < 90 && px[2] < 90;
}

/// Six separate white squares stacked above the box: each a short bright run, with a dark gap between them.
bool hasSixWhiteSquares(const uint8_t* pixels, int side, int left, int right, int top, int bottom) {
    const int span = right - left + 1;
    if (span < 3) {
        return false;
    }
    int squares = 0;
    bool inSquare = false;
    int squareRows = 0;
    for (int y = top; y <= bottom; ++y) {
        int white = 0;
        int first = -1, last = -1;
        for (int x = left; x <= right; ++x) {
            if (nearWhite(&pixels[(y * side + x) * 4])) {
                ++white;
                if (first < 0) first = x;
                last = x;
            }
        }
        // A square is a compact bright run: at least 2 px wide, not the whole strip.
        const bool row = white >= 2 && (last - first + 1) <= span && white * 100 >= (last - first + 1) * 70;
        if (row) {
            if (!inSquare) {
                ++squares;
                squareRows = 0;
            }
            ++squareRows;
            inSquare = true;
        } else if (inSquare && white == 0) {
            inSquare = false;
        }
    }
    return squares >= 6;
}

/// A compact saturated block of one of the four tile colours with a dark digit inside: the squad tile.
bool hasNumberedTile(const uint8_t* pixels, int side, int left, int right, int top, int bottom) {
    const int span = right - left + 1;
    if (span < 4) {
        return false;
    }
    int bestRun = 0;
    int run = 0;
    for (int y = top; y <= bottom; ++y) {
        int coloured = 0;
        int dark = 0;
        int first = -1, last = -1;
        for (int x = left; x <= right; ++x) {
            const uint8_t* px = &pixels[(y * side + x) * 4];
            if (isAllyTileColour(px)) {
                ++coloured;
                if (first < 0) first = x;
                last = x;
            } else if (isDark(px)) {
                ++dark;
            }
        }
        // A tile row: the coloured span is a compact block, most of it coloured, with a dark digit in the middle.
        const bool row = coloured >= 3 && (last - first + 1) >= 3 && coloured * 100 >= (last - first + 1) * 60 &&
                         dark >= 1 && (last - first + 1) <= span;
        if (row) {
            ++run;
            if (run > bestRun) {
                bestRun = run;
            }
        } else {
            run = 0;
        }
    }
    return bestRun >= 4;
}

/// True when rows of bright text fill the inside of the box: interface panels, not a figure.
bool looksLikeInterfaceText(const Detection& d, const uint8_t* pixels, int side, int roiX, int roiY, float perCapture) {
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
        if (white * 100 >= span * 25) {
            ++textRows;
        }
    }
    return textRows >= 4;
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
        // The HUD lives only in the top and bottom bands of the screen.
        const float centreY = d.y + d.height * 0.5f;
        const bool inBand = screenHeight > 0 && (centreY < screenHeight * 0.10f || centreY > screenHeight * 0.88f);
        if (inBand) {
            if (pixels != nullptr && looksLikeInterfaceText(d, pixels, side, roiX, roiY, screenPerCapture)) {
                continue;
            }
            continue;   // anything boxed in the HUD bands is interface, not a figure
        }
        if (pixels != nullptr && screenPerCapture > 0.0f) {
            const int left = std::max(0, static_cast<int>(d.x / screenPerCapture) - roiX);
            const int right = std::min(side - 1, static_cast<int>((d.x + d.width) / screenPerCapture) - roiX);
            const int bottom = std::min(side - 1, static_cast<int>(d.y / screenPerCapture) - roiY);
            const int strip = std::max(4, static_cast<int>((d.height * 0.35f) / screenPerCapture));
            const int top = std::max(0, bottom - strip);
            if (right - left >= 3 && bottom - top >= 3 &&
                (hasSixWhiteSquares(pixels, side, left, right, top, bottom) ||
                 hasNumberedTile(pixels, side, left, right, top, bottom))) {
                continue;
            }
        }
        if (kept != i) {
            detections[kept] = detections[i];
        }
        ++kept;
    }
    return kept;
}

}  // namespace aimbuddy
