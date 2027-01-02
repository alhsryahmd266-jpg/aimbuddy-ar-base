#include "recoil_control.h"

#include <algorithm>
#include <cmath>

namespace aimbuddy {

namespace {

/// How much of a new measurement is taken: the climb is a steady rate, and one frame's slide is a noisy look at it.
constexpr float kMeasurementWeight = 0.35f;

/// How long after the fire finger goes quiet a slide still counts as the weapon's climb, in seconds.
constexpr float kAfterFireWindowS = 0.25f;

float secondsBetween(int64_t fromNs, int64_t toNs) {
    if (toNs <= fromNs) {
        return 0.0f;
    }
    return static_cast<float>(toNs - fromNs) / 1.0e9f;
}

}  // namespace

void RecoilControl::setEnabled(bool enabled) {
    if (enabled_ == enabled) {
        return;
    }
    enabled_ = enabled;
    reset();
}

void RecoilControl::reset() {
    firingKnown_ = false;
    firing_ = false;
    lastStepNs_ = 0;
    climbPxPerSecond_ = 0.0f;
    stats_ = Stats{};
}

void RecoilControl::setFiringKnown(bool known, bool firing, int64_t nowNs) {
    firingKnown_ = known;
    firing_ = firing;
    if (nowNs > 0 && lastStepNs_ == 0) {
        lastStepNs_ = nowNs;
    }
    stats_.firing = firing;
    stats_.onFallback = enabled_ && !(known && firing);
}

void RecoilControl::addSlide(int64_t fromNs, int64_t toNs, float residualDyPx, float quality) {
    if (!enabled_ || quality <= 0.05f) {
        return;
    }
    const float seconds = secondsBetween(fromNs, toNs);
    if (seconds <= 0.0f || seconds > 0.5f) {
        return;
    }
    // Only a climb is of interest: the scene sliding down the screen, which is the camera going up.
    const float climbPxPerSecond = residualDyPx / seconds;
    if (climbPxPerSecond < kMinClimbPxPerSecond) {
        return;
    }
    // The fire finger's word is trusted only while it says he is firing. When the app's fire button is on and its
    // finger is not down he is firing with the game's own button, and that used to measure nothing at all: the slide
    // has to say it, exactly as when nobody is telling us.
    trusted_ = true;   // recoil is switched on: the slide is the weapon climbing, taken at full strength
    if (trusted_) {
        climbPxPerSecond_ = climbPxPerSecond_ * (1.0f - kMeasurementWeight) + climbPxPerSecond * kMeasurementWeight;
    } else {
        // Nobody says whether the player is firing, so the slide alone has to say it. That can be his own hand
        // pulling up, so the figure is taken at half weight and the correction is halved again in step().
        climbPxPerSecond_ = climbPxPerSecond_ * (1.0f - kMeasurementWeight * 0.5f) +
                            climbPxPerSecond * kMeasurementWeight * 0.5f;
    }
    stats_.measuring = climbPxPerSecond_ >= kMinClimbPxPerSecond;
    stats_.climbPxPerSecond = climbPxPerSecond_;
}

float RecoilControl::step(int64_t nowNs) {
    stats_.appliedPx = 0.0f;
    stats_.onFallback = enabled_ && !trusted_;
    if (!enabled_ || nowNs <= 0) {
        lastStepNs_ = nowNs;
        return 0.0f;
    }
    if (lastStepNs_ == 0) {
        lastStepNs_ = nowNs;
        return 0.0f;
    }
    const float seconds = std::min(secondsBetween(lastStepNs_, nowNs), kMaxStepSeconds);
    lastStepNs_ = nowNs;

    // The climb fades once the weapon stops, so a burst of fire does not leave the aim pushed down for good.
    const float forget = std::exp(-kForgetPerSecond * seconds);
    climbPxPerSecond_ *= forget;

    if (climbPxPerSecond_ < kMinClimbPxPerSecond) {
        climbPxPerSecond_ = 0.0f;
        stats_.climbPxPerSecond = 0.0f;
        stats_.measuring = false;
        return 0.0f;
    }
    // Full strength cancels the whole climb. On the fallback the slide might be his own hand, so half of it is left
    // in: under-correcting is a little climb, over-correcting is the aim fighting him.
    const float strength = trusted_ ? kFullStrength : kAmbiguousStrength;
    const float applied = climbPxPerSecond_ * seconds * strength;
    stats_.appliedPx = applied;
    stats_.climbPxPerSecond = climbPxPerSecond_;
    stats_.measuring = true;
    return applied;
}

}  // namespace aimbuddy
