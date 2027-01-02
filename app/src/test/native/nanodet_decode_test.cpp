#include <vector>

#include "core/nanodet_decode.h"
#include "test_harness.h"

using namespace aimbuddy;

namespace {

/// A row of eight bins whose expectation is `side` cells: all the weight on the nearest bin, so the answer is exact.
void putSide(float* row, int sideIndex, int side) {
    for (int i = 0; i < kNanodetBins; ++i) {
        row[sideIndex * kNanodetBins + i] = (i == side) ? 20.0f : 0.0f;   // a strong peak: softmax gives that bin 1
    }
}

}  // namespace

TEST(nanodet_takes_a_side_from_its_bins) {
    float bins[kNanodetBins] = {0.0f, 0.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    CHECK(std::fabs(nanodetSide(bins) - 2.0f) < 0.001f);
}

TEST(nanodet_reads_a_box_from_the_four_sides) {
    constexpr int kStride = 8;
    constexpr int kInput = 32;          // four cells across
    constexpr int kRows = 4 * 4;
    constexpr int kClasses = 1;
    std::vector<float> scores(kRows * kClasses, 0.0f);
    std::vector<float> boxes(kRows * kNanodetBoxValues, 0.0f);
    const int row = 2 * 4 + 1;          // cell (x=1, y=2)
    scores[row] = 0.8f;
    float* box = boxes.data() + static_cast<size_t>(row) * kNanodetBoxValues;
    putSide(box, 0, 1);                 // left:  one cell
    putSide(box, 1, 1);                 // top:   one cell
    putSide(box, 2, 2);                 // right: two cells
    putSide(box, 3, 2);                 // bottom: two cells

    ModelBox out[4];
    const int count = decodeNanodetStride(scores.data(), boxes.data(), kRows, kClasses, kStride, kInput, 0.5f, out, 4);
    CHECK(count == 1);
    const float centreX = (1.0f + 0.5f) * kStride;
    const float centreY = (2.0f + 0.5f) * kStride;
    CHECK(std::fabs(out[0].left - (centreX - 8.0f)) < 0.01f);
    CHECK(std::fabs(out[0].top - (centreY - 8.0f)) < 0.01f);
    CHECK(std::fabs(out[0].right - (centreX + 16.0f)) < 0.01f);
    CHECK(std::fabs(out[0].bottom - (centreY + 16.0f)) < 0.01f);
    CHECK(out[0].classId == 0);
}

TEST(nanodet_drops_a_cell_below_the_score) {
    std::vector<float> scores(16, 0.05f);
    std::vector<float> boxes(16 * kNanodetBoxValues, 0.0f);
    ModelBox out[4];
    CHECK(decodeNanodetStride(scores.data(), boxes.data(), 16, 1, 8, 32, 0.5f, out, 4) == 0);
}

TEST(nanodet_rows_follow_the_input_and_the_stride) {
    CHECK(nanodetRowsFor(320, 8) == (320 / 8) * (320 / 8));
    CHECK(nanodetRowsFor(416, 64) == (416 / 64) * (416 / 64));
}
