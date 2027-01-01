#include "core/letterbox.h"
#include "core/geometry.h"
#include "test_harness.h"

#include <cstring>
#include <vector>

using namespace aimbuddy;

namespace {

/// A frame of one colour, with an optional picture of another in the middle.
struct Frame {
    int width;
    int height;
    std::vector<uint8_t> pixels;

    Frame(int w, int h, int barR, int barG, int barB, int picR, int picG, int picB, int left, int right, int top,
          int bottom)
        : width(w), height(h), pixels(static_cast<size_t>(w) * static_cast<size_t>(h) * 4) {
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                const bool inPicture = x >= left && x < right && y >= top && y < bottom;
                uint8_t* p = &pixels[(static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x)) * 4];
                p[0] = static_cast<uint8_t>(inPicture ? picR : barR);
                p[1] = static_cast<uint8_t>(inPicture ? picG : barG);
                p[2] = static_cast<uint8_t>(inPicture ? picB : barB);
                p[3] = 255;
            }
        }
    }

    PictureRect find() const { return findPicture(pixels.data(), width, height, width * 4); }
};

}  // namespace

TEST(letterbox_finds_no_bars_on_a_full_frame) {
    const Frame frame(2400, 1080, 40, 60, 50, 40, 60, 50, 0, 2400, 0, 1080);   // a picture all the way out
    const PictureRect picture = frame.find();
    CHECK(picture.isWholeFrame(2400, 1080));
}

TEST(letterbox_finds_bars_on_both_sides) {
    // His screen: 2400 wide, 420 px of black on each side, the game's picture 1560 wide in the middle.
    const Frame frame(2400, 1080, 0, 0, 0, 40, 60, 50, 420, 1980, 0, 1080);
    const PictureRect picture = frame.find();
    CHECK(picture.left == 420);
    CHECK(picture.right == 1980);
    CHECK(picture.top == 0);
    CHECK(picture.bottom == 1080);
    CHECK(picture.width() == 1560);
}

TEST(letterbox_finds_a_bar_on_one_side) {
    const Frame frame(2400, 1080, 0, 0, 0, 40, 60, 50, 0, 1900, 0, 1080);   // a bar down the right only
    const PictureRect picture = frame.find();
    CHECK(picture.left == 0);
    CHECK(picture.right == 1900);
    CHECK(picture.width() == 1900);
}

TEST(letterbox_finds_bars_along_the_top_and_bottom) {
    const Frame frame(1080, 2400, 0, 0, 0, 40, 60, 50, 0, 1080, 500, 1900);
    const PictureRect picture = frame.find();
    CHECK(picture.top == 500);
    CHECK(picture.bottom == 1900);
    CHECK(picture.height() == 1400);
}

TEST(letterbox_does_not_mistake_a_dark_scene_for_a_bar) {
    // A very dark picture, but not black: there is something in it, so none of it is a bar.
    const Frame frame(2400, 1080, 40, 60, 50, 14, 18, 16, 0, 2400, 0, 1080);
    CHECK(frame.find().isWholeFrame(2400, 1080));
}

TEST(letterbox_refuses_to_shrink_a_frame_that_is_all_black) {
    const Frame frame(2400, 1080, 0, 0, 0, 0, 0, 0, 0, 2400, 0, 1080);
    CHECK(frame.find().isWholeFrame(2400, 1080));
}

TEST(letterbox_leaves_a_frame_with_nothing_in_it_alone) {
    CHECK(findPicture(nullptr, 2400, 1080, 2400 * 4).isWholeFrame(2400, 1080));
    const std::vector<uint8_t> tiny(16, 0);
    CHECK(findPicture(tiny.data(), 0, 0, 0).isWholeFrame(0, 0));
}

TEST(the_read_area_sits_inside_the_picture_not_on_the_bars) {
    // His screen: 2400 x 1080 with 420 px of black each side, and a vision radius of 300 px (600 across).
    CaptureGeometry geometry;
    geometry.screenWidth = 2400;
    geometry.screenHeight = 1080;
    geometry.captureWidth = 2400;
    geometry.captureHeight = 1080;

    PictureRect picture;
    picture.left = 420;
    picture.top = 0;
    picture.right = 1980;
    picture.bottom = 1080;

    const RoiRect withBars = computeRoiInPicture(geometry, 300.0f, 640, picture);
    CHECK(withBars.side == 600);
    CHECK(withBars.x >= picture.left);
    CHECK(withBars.x + withBars.side <= picture.right);
    CHECK(withBars.x + withBars.side / 2 == (picture.left + picture.right) / 2);   // centred on the picture

    // A frame with no bars gives exactly what it always did.
    PictureRect whole;
    whole.right = 2400;
    whole.bottom = 1080;
    const RoiRect plain = computeRoi(geometry, 300.0f, 640);
    const RoiRect throughPicture = computeRoiInPicture(geometry, 300.0f, 640, whole);
    CHECK(throughPicture.x == plain.x);
    CHECK(throughPicture.y == plain.y);
    CHECK(throughPicture.side == plain.side);

    // A region larger than the picture is cut down to the picture.
    const RoiRect huge = computeRoiInPicture(geometry, 650.0f, 640, picture);
    CHECK(huge.side == 1080);
    CHECK(huge.x >= picture.left);
}
