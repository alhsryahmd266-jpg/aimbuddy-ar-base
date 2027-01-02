#ifndef AIMBUDDY_CORE_ACCESSIBILITY_TOUCH_H
#define AIMBUDDY_CORE_ACCESSIBILITY_TOUCH_H

#include <atomic>
#include <cstdint>

namespace aimbuddy {

/**
 * The aim's finger when there is no touch helper: what the app's own accessibility service is asked to do.
 *
 * The helper (Shizuku) gives the app a real finger it can hold and move at the aim loop's own rate. The accessibility
 * service cannot: Android lets it send whole gestures only, so each correction is its own short swipe and the finger
 * comes off between them. That makes this a fallback for when the helper is not there, never the first choice.
 *
 * The aim loop runs on a thread of its own and the service lives on the app's main thread, so what crosses between them
 * is this small mailbox: the loop writes the latest finger position, and the service takes it when it is ready to send
 * another gesture. Nothing waits for anything: a position the service is too slow to take is simply replaced by the
 * next one, which is what a finger would do anyway.
 */
class AccessibilityTouch {
public:
    enum class Action : int { kNone = 0, kDown = 1, kMove = 2, kUp = 3 };

    /// Called by the aim loop: the finger's place now, and what to do with it. Thread safe.
    void post(Action action, float x, float y) {
        x_.store(x, std::memory_order_relaxed);
        y_.store(y, std::memory_order_relaxed);
        action_.store(static_cast<int>(action), std::memory_order_relaxed);
        sequence_.fetch_add(1, std::memory_order_release);
    }

    /// Called by the app: has anything happened since `sinceSequence`? Fills in what to do when it has.
    bool take(uint64_t sinceSequence, Action* action, float* x, float* y, uint64_t* sequence) const {
        const uint64_t now = sequence_.load(std::memory_order_acquire);
        if (now == sinceSequence) {
            return false;
        }
        if (action != nullptr) {
            *action = static_cast<Action>(action_.load(std::memory_order_relaxed));
        }
        if (x != nullptr) {
            *x = x_.load(std::memory_order_relaxed);
        }
        if (y != nullptr) {
            *y = y_.load(std::memory_order_relaxed);
        }
        if (sequence != nullptr) {
            *sequence = now;
        }
        return true;
    }

    uint64_t sequence() const { return sequence_.load(std::memory_order_acquire); }

    /// Forgets everything, for a run that ends: the next one starts from nothing rather than from a stale position.
    void reset() {
        action_.store(static_cast<int>(Action::kNone), std::memory_order_relaxed);
        sequence_.fetch_add(1, std::memory_order_release);
    }

private:
    std::atomic<float> x_{0.0f};
    std::atomic<float> y_{0.0f};
    std::atomic<int> action_{static_cast<int>(Action::kNone)};
    std::atomic<uint64_t> sequence_{0};
};

}  // namespace aimbuddy

#endif  // AIMBUDDY_CORE_ACCESSIBILITY_TOUCH_H
