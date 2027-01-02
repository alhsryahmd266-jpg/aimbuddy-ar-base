#include "core/person_class.h"
#include "test_harness.h"

using namespace aimbuddy;

namespace {

Detection box(int classId, float score = 0.8f) {
    Detection detection;
    detection.x = 100.0f;
    detection.y = 200.0f;
    detection.width = 40.0f;
    detection.height = 90.0f;
    detection.score = score;
    detection.classId = classId;
    return detection;
}

}  // namespace

TEST(person_class_keeps_only_the_person_class) {
    Detection detections[5] = {box(0), box(2), box(0), box(79), box(1)};
    const int kept = keepPersonClass(detections, 5);
    CHECK(kept == 2);
    CHECK(detections[0].classId == 0);
    CHECK(detections[1].classId == 0);
}

TEST(person_class_drops_every_other_class_of_the_eighty) {
    // Every class of a COCO model but the person's is dropped, whichever one it is: a whitelist, not a blacklist.
    for (int classId = 1; classId < 80; ++classId) {
        Detection detections[1] = {box(classId)};
        CHECK(keepPersonClass(detections, 1) == 0);
    }
}

TEST(person_class_keeps_the_order_and_the_boxes_it_keeps) {
    Detection detections[4] = {box(0, 0.9f), box(5, 0.7f), box(0, 0.6f), box(3, 0.5f)};
    const int kept = keepPersonClass(detections, 4);
    CHECK(kept == 2);
    CHECK_NEAR(detections[0].score, 0.9, 1e-6);
    CHECK_NEAR(detections[1].score, 0.6, 1e-6);
    CHECK_NEAR(detections[1].x, 100.0, 1e-6);
    CHECK_NEAR(detections[1].height, 90.0, 1e-6);
}

TEST(person_class_leaves_an_empty_batch_alone) {
    Detection detections[1] = {box(0)};
    CHECK(keepPersonClass(detections, 0) == 0);
}
