#include <vector>

#include "core/scrfd_decode.h"
#include "test_harness.h"

using namespace aimbuddy;

TEST(scrfd_reads_a_box_from_the_distances_the_network_writes) {
    // One stride, one cell, two anchors: the first anchor has no face, the second one does.
    constexpr int kStride = 8;
    constexpr int kInput = 32;           // four cells across
    constexpr int kRows = 4 * 4 * 2;     // cells times anchors
    std::vector<float> scores(kRows, 0.0f);
    std::vector<float> boxes(kRows * 4, 0.0f);
    const int row = (2 * 4 + 2) * 2 + 1;  // cell (x=2, y=2) of a four-cell grid, second anchor
    scores[row] = 0.9f;
    // Distances in stride units: 1 cell left, 1 up, 2 right, 2 down from the cell centre.
    boxes[row * 4 + 0] = 1.0f;
    boxes[row * 4 + 1] = 1.0f;
    boxes[row * 4 + 2] = 2.0f;
    boxes[row * 4 + 3] = 2.0f;

    ModelBox out[8];
    const int count = decodeScrfdStride(scores.data(), boxes.data(), kRows, kStride, kInput, 0.5f, out, 8);
    CHECK(count == 1);
    const float centreX = (2.0f + 0.5f) * kStride;
    const float centreY = (2.0f + 0.5f) * kStride;
    CHECK(out[0].left == centreX - 8.0f);
    CHECK(out[0].top == centreY - 8.0f);
    CHECK(out[0].right == centreX + 16.0f);
    CHECK(out[0].bottom == centreY + 16.0f);
    CHECK(out[0].classId == 0);        // a face: the description gives class 0 the head role
    CHECK(out[0].score == 0.9f);
}

TEST(scrfd_drops_a_box_below_the_score) {
    std::vector<float> scores(8, 0.1f);
    std::vector<float> boxes(32, 1.0f);
    ModelBox out[4];
    CHECK(decodeScrfdStride(scores.data(), boxes.data(), 8, 8, 32, 0.5f, out, 4) == 0);
}

TEST(scrfd_keeps_the_strongest_of_two_overlapping_boxes) {
    ModelBox boxes[2];
    boxes[0] = {10.0f, 10.0f, 50.0f, 50.0f, 0.9f, 0, kClipNone};
    boxes[1] = {11.0f, 11.0f, 51.0f, 51.0f, 0.6f, 0, kClipNone};
    CHECK(scrfdSuppress(boxes, 2, 0.4f) == 1);
    CHECK(boxes[0].score == 0.9f);
}

TEST(scrfd_rows_follow_the_input_and_the_stride) {
    CHECK(scrfdRowsFor(320, 8) == (320 / 8) * (320 / 8) * 2);
    CHECK(scrfdRowsFor(640, 32) == (640 / 32) * (640 / 32) * 2);
}
