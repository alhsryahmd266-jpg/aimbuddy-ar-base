#include "recoil_control.h"

#include <algorithm>
#include <cmath>

namespace aimbuddy {

namespace {

/// How much of a new measurement is taken: the climb is a steady rate, and one frame's slide is a noisy look at it.
constexpr float kMeasurementWeight = 0.6f;

/// How long after the fire finger goes quiet a slide still counts as the weapon's climb, in seconds.
constexpr float kAfterFireWindowS = 0.25f;

float secondsBetween(int64_t fromNs, int64_t toNs) {
    if (toNs <= fromNs) {
        return 0.0f;
    }
    return static_cast<float>(toNs - fromNs) / 1.0e9f;
}

}  // namespace

void RecoilControl::setLevel(int level) {
    const int clamped = std::clamp(level, 0, 5);
    if (level_ == clamped) {
        return;
    }
    level_ = clamped;
    reset();
}

void RecoilControl::reset() {
    firingKnown_ = false;
    firing_ = false;
    lastStepNs_ = 0;
    climbPxPerSecond_ = 0.0f;
    climbingLooks_ = 0;
    stats_ = Stats{};
}

void RecoilControl::setFiringKnown(bool known, bool firing, int64_t nowNs) {
    firingKnown_ = known;
    firing_ = firing;
    if (nowNs > 0 && lastStepNs_ == 0) {
        lastStepNs_ = nowNs;
    }
    stats_.firing = firing;
    stats_.onFallback = level_ > 0 && !(known && firing);
}

void RecoilControl::addSlide(int64_t fromNs, int64_t toNs, float residualDyPx, float quality) {
    if (level_ <= 0 || quality <= 0.05f) {
        return;
    }
    const float seconds = secondsBetween(fromNs, toNs);
    if (seconds <= 0.0f || seconds > 0.5f) {
        return;
    }
    // Only a climb is of interest: the scene sliding down the screen, which is the camera going up.
    const float climbPxPerSecond = residualDyPx / seconds;
    if (climbPxPerSecond < kMinClimbPxPerSecond) {
        climbingLooks_ = 0;   // the picture is still: whatever was climbing has stopped
        climbPxPerSecond_ = 0.0f;
        stats_.climbPxPerSecond = 0.0f;
        stats_.measuring = false;
        return;
    }
    ++climbingLooks_;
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
    stats_.onFallback = level_ > 0 && !trusted_;
    if (level_ <= 0 || nowNs <= 0) {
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
    // Not firing: an isolated upward slide is his own thumb turning the camera, not recoil. Only a climb seen on
    // several looks in a row, or the fire finger saying he is firing, moves the aim.
    if (!trusted_ && climbingLooks_ < kClimbingLooksToTrust) {
        stats_.appliedPx = 0.0f;
        stats_.measuring = false;
        return 0.0f;
    }
    // The slider: 0 off, 5 takes the whole measured climb off.
    const float strength = static_cast<float>(level_) / 5.0f;
    const float applied = climbPxPerSecond_ * seconds * strength;
    stats_.appliedPx = applied;
    stats_.climbPxPerSecond = climbPxPerSecond_;
    stats_.measuring = true;
    return applied;
}

}  // namespace aimbuddy
