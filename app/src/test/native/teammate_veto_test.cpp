#include "core/teammate_veto.h"

#include "test_harness.h"

using aimbuddy::Detection;
using aimbuddy::ModelProfile;
using aimbuddy::vetoTeammates;

namespace {

Detection box(float x, float y, float w, float h, int classId) {
    Detection d;
    d.x = x;
    d.y = y;
    d.width = w;
    d.height = h;
    d.score = 0.9f;
    d.classId = classId;
    return d;
}

ModelProfile twoClass() {
    return ModelProfile::parseRoles("body,teammate", 2);
}

}  // namespace

TEST(a_teammate_box_takes_away_the_enemy_box_it_covers) {
    Detection enemies[1] = {box(100, 100, 60, 180, 0)};
    Detection veto[1] = {box(105, 98, 62, 184, 1)};   // the same person, called a teammate
    const int kept = vetoTeammates(enemies, 1, veto, 1, twoClass(), twoClass());
    CHECK(kept == 0);
}

TEST(a_teammate_box_leaves_another_enemy_alone) {
    Detection enemies[2] = {box(100, 100, 60, 180, 0), box(600, 100, 60, 180, 0)};
    Detection veto[1] = {box(102, 99, 60, 181, 1)};
    const int kept = vetoTeammates(enemies, 2, veto, 1, twoClass(), twoClass());
    CHECK(kept == 1);
    CHECK(enemies[0].x == 600.0f);   // the far one survives and was moved down
}

TEST(a_veto_box_that_merely_touches_keeps_the_enemy) {
    Detection enemies[1] = {box(100, 100, 60, 180, 0)};
    Detection veto[1] = {box(150, 100, 60, 180, 1)};   // a sixth of the union at most
    CHECK(vetoTeammates(enemies, 1, veto, 1, twoClass(), twoClass()) == 1);
}

TEST(a_veto_box_that_is_not_a_teammate_takes_nothing_away) {
    Detection enemies[1] = {box(100, 100, 60, 180, 0)};
    Detection veto[1] = {box(100, 100, 60, 180, 0)};   // the veto model also calls it an enemy
    CHECK(vetoTeammates(enemies, 1, veto, 1, twoClass(), twoClass()) == 1);
}

TEST(without_a_veto_model_nothing_is_taken_away) {
    Detection enemies[1] = {box(100, 100, 60, 180, 0)};
    CHECK(vetoTeammates(enemies, 1, nullptr, 0, twoClass(), twoClass()) == 1);
}
