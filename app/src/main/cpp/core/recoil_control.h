#ifndef AIMBUDDY_CORE_RECOIL_CONTROL_H
#define AIMBUDDY_CORE_RECOIL_CONTROL_H

#include <cstdint>

namespace aimbuddy {

/**
 * Takes the weapon's climb off the aim.
 *
 * The camera measures how far the whole scene slid between two captured frames, and it already takes off the part
 * the assist's own finger explains. What is left, while the player is firing, is the weapon climbing: the scene
 * slides up and the crosshair, standing still on the screen, ends up lower on the target. This class measures that
 * climb as a rate in pixels per second and hands out a downward move to add to the aim each step, so the crosshair
 * stays where the player put it.
 *
 * It measures whatever the weapon does - nothing here assumes a pattern - and at full strength it cancels the whole
 * measured climb. Two rules keep it from fighting the player's own hand:
 *   - a slide that the app's own finger moves explain is not recoil;
 *   - when the two cannot be told apart, it corrects less, not more.
 *
 * It is told when the player is firing by the fire finger when that is on. Without it, it falls back to the size of
 * the unexplained upward slide alone, which is a guess and says so in its stats.
 *
 * Call the methods from one thread (the aim loop). It allocates nothing.
 */
class RecoilControl {
public:
    /// What the last step saw and did, for the menu and the tests.
    struct Stats {
        float climbPxPerSecond = 0.0f;   ///< How fast the weapon is climbing right now, in screen pixels per second.
        float appliedPx = 0.0f;          ///< The downward move handed out on the latest step, in screen pixels.
        bool firing = false;             ///< True while the fire finger says the player is firing.
        bool onFallback = false;         ///< True when firing is unknown and the slide alone is being trusted.
        bool measuring = false;          ///< True once there is a climb figure to work with.
    };

    /// 0 to 5: 0 off, 5 takes the whole measured climb off. Changing it forgets the climb.
    void setLevel(int level);

    bool enabled() const { return level_ > 0; }

    /**
     * The fire finger's word on whether the player is firing. While this is being called with true or false, the
     * class trusts it; `known` false means nobody is telling it and it falls back to the slide alone.
     */
    void setFiringKnown(bool known, bool firing, int64_t nowNs);

    /**
     * One measurement of the scene sliding between two captured frames.
     *
     * @param fromNs        When the earlier frame was on screen.
     * @param toNs          When the later one was.
     * @param residualDyPx  How far the scene slid vertically that the app's own finger does not explain. Positive is
     *                      the scene moving down the screen, which is the camera climbing.
     * @param quality       0 to 1: how far the measurement can be trusted. A poor one is ignored.
     */
    void addSlide(int64_t fromNs, int64_t toNs, float residualDyPx, float quality);

    /**
     * The downward move to add to the aim this step, in screen pixels, for the time since the last call.
     * Zero when the control is off, when nothing is being measured, or when the scene is not climbing.
     */
    float step(int64_t nowNs);

    Stats stats() const { return stats_; }

    /// Forgets the climb and the firing state, keeping the on/off switch as it is.
    void reset();

private:
    static constexpr float kMinClimbPxPerSecond = 15.0f;   ///< Below this the slide is noise, not a weapon.
    static constexpr float kFullStrength = 1.0f;           ///< Cancels the whole measured climb.
    static constexpr int kClimbingLooksToTrust = 3;        ///< Climbs seen in a row before the slide alone is believed.
    static constexpr float kForgetPerSecond = 0.6f;        ///< How fast the climb fades once firing stops.
    static constexpr float kMaxStepSeconds = 0.05f;        ///< A long gap between steps is not one big jump.

    int level_ = 0;
    /// True when the last measurement came from the fire finger saying he is firing, so the whole climb may be taken.
    bool trusted_ = false;
    bool firingKnown_ = false;
    bool firing_ = false;
    int64_t lastStepNs_ = 0;
    float climbPxPerSecond_ = 0.0f;
    int climbingLooks_ = 0;   ///< Looks in a row that saw a climb: an idle camera move is not sustained like a weapon.
    Stats stats_{};
};

}  // namespace aimbuddy

#endif  // AIMBUDDY_CORE_RECOIL_CONTROL_H
