#include "core/recoil_control.h"
#include "test_harness.h"

using namespace aimbuddy;

namespace {

/// One second of frames at 60 per second, all climbing at `pxPerSecond`, all while firing.
void climb(RecoilControl& recoil, float pxPerSecond, int64_t startNs) {
    const int64_t frameNs = 16'666'667;
    for (int i = 0; i < 60; ++i) {
        const int64_t from = startNs + i * frameNs;
        const int64_t to = from + frameNs;
        recoil.addSlide(from, to, pxPerSecond * 0.016666667f, 1.0f);
    }
}

}  // namespace

TEST(recoil_measures_a_climb_and_pushes_the_aim_down) {
    RecoilControl recoil;
    recoil.setEnabled(true);
    recoil.setFiringKnown(true, true, 1'000'000'000);
    climb(recoil, 300.0f, 1'000'000'000);
    // A third of a second of step: 300 px/s for 0.3 s is 90 px, and at full strength all of it is taken off.
    const float moved = recoil.step(1'300'000'000);
    CHECK(recoil.stats().measuring);
    CHECK(recoil.stats().climbPxPerSecond > 200.0f);
    // One step is capped at 50 ms, so a 300 px/s climb is about 15 px, and the figure has settled near 300 px/s.
    CHECK(moved > 10.0f);
    CHECK(moved <= 15.0f);
    CHECK(recoil.stats().climbPxPerSecond > 260.0f);
}

TEST(recoil_does_nothing_while_the_player_is_not_firing) {
    RecoilControl recoil;
    recoil.setEnabled(true);
    recoil.setFiringKnown(true, false, 1'000'000'000);
    climb(recoil, 400.0f, 1'000'000'000);
    CHECK(!recoil.stats().measuring);
    CHECK_NEAR(recoil.step(1'300'000'000), 0.0, 1e-4);
}

TEST(recoil_stays_off_until_it_is_switched_on) {
    RecoilControl recoil;
    recoil.setFiringKnown(true, true, 1'000'000'000);
    climb(recoil, 400.0f, 1'000'000'000);
    CHECK_NEAR(recoil.step(1'300'000'000), 0.0, 1e-4);
}

TEST(recoil_ignores_a_slide_that_is_too_small_to_be_a_weapon) {
    RecoilControl recoil;
    recoil.setEnabled(true);
    recoil.setFiringKnown(true, true, 1'000'000'000);
    climb(recoil, 10.0f, 1'000'000'000);   // 10 px a second is the picture breathing, not recoil
    CHECK_NEAR(recoil.step(1'300'000'000), 0.0, 1e-4);
}

TEST(recoil_on_the_fallback_corrects_less_than_half_way) {
    RecoilControl measuring;
    measuring.setEnabled(true);
    measuring.setFiringKnown(true, true, 1'000'000'000);
    climb(measuring, 400.0f, 1'000'000'000);
    const float sure = measuring.step(1'050'000'000);

    RecoilControl guessing;
    guessing.setEnabled(true);
    guessing.setFiringKnown(false, false, 1'000'000'000);   // nobody knows whether he is firing
    climb(guessing, 400.0f, 1'000'000'000);
    const float guessed = guessing.step(1'050'000'000);

    CHECK(guessing.stats().onFallback);
    CHECK(guessed > 0.0f);
    CHECK(guessed < sure);   // under-correcting is a little climb; over-correcting is the aim fighting him
}

TEST(recoil_fades_after_the_burst) {
    RecoilControl recoil;
    recoil.setEnabled(true);
    recoil.setFiringKnown(true, true, 1'000'000'000);
    climb(recoil, 500.0f, 1'000'000'000);
    recoil.setFiringKnown(true, false, 1'100'000'000);
    int64_t now = 1'100'000'000;
    for (int i = 0; i < 200; ++i) {   // two seconds of steps with nothing climbing
        now += 8'000'000;
        recoil.step(now);
    }
    CHECK(recoil.stats().climbPxPerSecond < 1.0f);
    CHECK_NEAR(recoil.step(now + 8'000'000), 0.0, 1e-4);
}

TEST(recoil_forgets_everything_when_switched_off) {
    RecoilControl recoil;
    recoil.setEnabled(true);
    recoil.setFiringKnown(true, true, 1'000'000'000);
    climb(recoil, 500.0f, 1'000'000'000);
    CHECK(recoil.stats().measuring);
    recoil.setEnabled(false);
    CHECK(!recoil.stats().measuring);
    CHECK_NEAR(recoil.stats().climbPxPerSecond, 0.0, 1e-4);
    recoil.setEnabled(true);
    CHECK_NEAR(recoil.step(1'100'000'000), 0.0, 1e-4);
}
