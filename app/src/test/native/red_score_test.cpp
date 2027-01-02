#include <vector>

#include "core/red_score.h"
#include "test_harness.h"

using namespace aimbuddy;

namespace {

/// A picture of one flat colour.
std::vector<uint8_t> flat(int width, int height, uint8_t r, uint8_t g, uint8_t b) {
    std::vector<uint8_t> pixels(static_cast<size_t>(width) * static_cast<size_t>(height) * 4);
    for (size_t i = 0; i < pixels.size(); i += 4) {
        pixels[i] = r;
        pixels[i + 1] = g;
        pixels[i + 2] = b;
        pixels[i + 3] = 255;
    }
    return pixels;
}

/// Paints a square of `r, g, b` into the picture.
void paint(std::vector<uint8_t>& pixels, int width, int left, int top, int size, uint8_t r, uint8_t g, uint8_t b) {
    for (int y = top; y < top + size; ++y) {
        for (int x = left; x < left + size; ++x) {
            const size_t at = (static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x)) * 4;
            pixels[at] = r;
            pixels[at + 1] = g;
            pixels[at + 2] = b;
        }
    }
}

}  // namespace

TEST(a_saturated_red_is_the_marker_and_a_dull_red_is_not) {
    CHECK(isMarkerRed(230, 40, 40));     // the glow
    CHECK(isMarkerRed(200, 60, 50));
    CHECK(!isMarkerRed(120, 90, 90));    // a dull, brownish red
    CHECK(!isMarkerRed(90, 30, 30));     // dark red
    CHECK(!isMarkerRed(150, 120, 60));   // orange-ish
    CHECK(!isMarkerRed(60, 60, 200));    // blue
}

TEST(a_box_holding_the_red_marker_scores_higher_than_one_without_it) {
    const int width = 120;
    const int height = 120;
    std::vector<uint8_t> pixels = flat(width, height, 60, 70, 65);   // a grey scene
    paint(pixels, width, 20, 20, 12, 235, 30, 30);                   // the marker on the left figure

    const float withMarker[4] = {10.0f, 10.0f, 50.0f, 90.0f};
    const float withoutMarker[4] = {60.0f, 10.0f, 100.0f, 90.0f};
    const float marked = redShareOf(pixels.data(), width, height, width * 4, withMarker);
    const float plain = redShareOf(pixels.data(), width, height, width * 4, withoutMarker);
    CHECK(marked > plain);
    CHECK(boxIsMarkedRed(marked));
    CHECK(!boxIsMarkedRed(plain));
}

TEST(a_red_container_behind_a_person_does_not_make_it_marked) {
    // A big dull red surface fills most of the box, but it is not the glow: it is too dark and too dull.
    const int width = 100;
    const int height = 100;
    std::vector<uint8_t> pixels = flat(width, height, 110, 85, 80);
    const float box[4] = {10.0f, 10.0f, 90.0f, 90.0f};
    const float share = redShareOf(pixels.data(), width, height, width * 4, box);
    CHECK(share == 0.0f);
}

TEST(a_box_outside_the_picture_scores_nothing) {
    const int width = 40;
    const int height = 40;
    std::vector<uint8_t> pixels = flat(width, height, 240, 30, 30);
    const float outside[4] = {100.0f, 100.0f, 200.0f, 200.0f};
    CHECK(redShareOf(pixels.data(), width, height, width * 4, outside) == 0.0f);
    CHECK(redShareOf(nullptr, width, height, width * 4, outside) == 0.0f);
}

TEST(the_marker_is_read_on_the_upper_half_only) {
    // The same bright red point, once on the shoulders and once down at the legs: only the shoulders are the marker.
    const int width = 120;
    const int height = 200;
    std::vector<uint8_t> pixels = flat(width, height, 60, 70, 65);
    paint(pixels, width, 50, 40, 10, 240, 30, 30);
    const float shoulders[4] = {20.0f, 20.0f, 100.0f, 180.0f};
    const float marked = redShareOf(pixels.data(), width, height, width * 4, shoulders);
    CHECK(boxIsMarkedRed(marked));

    std::vector<uint8_t> legs = flat(width, height, 60, 70, 65);
    paint(legs, width, 50, 150, 10, 240, 30, 30);
    const float low = redShareOf(legs.data(), width, height, width * 4, shoulders);
    CHECK(!boxIsMarkedRed(low));
}

TEST(a_big_bright_red_surface_behind_a_person_is_not_the_marker) {
    // A red HUD bar or a red barrel filling the top of the box is red, but it is not two small points on the arms.
    const int width = 200;
    const int height = 200;
    std::vector<uint8_t> pixels = flat(width, height, 60, 70, 65);
    paint(pixels, width, 0, 0, 200, 240, 30, 30);
    const float box[4] = {10.0f, 10.0f, 190.0f, 190.0f};
    CHECK(!boxIsMarkedRed(redShareOf(pixels.data(), width, height, width * 4, box)));
}

TEST(a_head_box_reads_the_marker_on_the_shoulders_under_it) {
    const int width = 120;
    const int height = 120;
    std::vector<uint8_t> pixels = flat(width, height, 60, 70, 65);   // a grey scene
    // A head box, and the marker's glow on the shoulders just under it, where a head detector's box cannot reach.
    const float headBox[4] = {30.0f, 20.0f, 60.0f, 50.0f};
    paint(pixels, width, 34, 52, 6, 235, 30, 30);
    const float inBox = redShareOf(pixels.data(), width, height, width * 4, headBox);
    const float shoulders = redShareOfBand(pixels.data(), width, height, width * 4, headBox, 100, 100 + kShoulderBandPercent);
    CHECK(!boxIsMarkedRed(inBox));       // the box alone misses it
    CHECK(boxIsMarkedRed(shoulders));    // the band under the box finds it
    CHECK((headBox[3] - headBox[1]) <= kHeadBoxMaxAspect * (headBox[2] - headBox[0]));   // head shaped, so it is read that way
}
