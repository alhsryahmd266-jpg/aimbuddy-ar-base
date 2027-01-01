#ifndef AIMBUDDY_CORE_BACKEND_LINE_H
#define AIMBUDDY_CORE_BACKEND_LINE_H

#include <cstdio>
#include <string>

namespace aimbuddy {

/// What the choice of processor for the model came to, and every reason it could have been refused.
struct BackendFacts {
    const char* backendName = "CPU";  ///< The one that runs the model now.
    float cpuMs = -1.0f;              ///< Median time of one run on the CPU, or negative when it could not be timed.
    int threads = 0;                  ///< CPU workers it was timed with.
    float gpuMs = -1.0f;              ///< Median time of one run on the GPU, or negative when it never ran.
    bool gpuAllowed = false;          ///< Whether the GPU was allowed to be tried at all this run.
    int gpuCount = 0;                 ///< How many GPUs ncnn found.
    bool gpuIsSoftware = false;       ///< True when the only device ncnn found is a software one.
    bool gpuLoadTried = false;        ///< Whether the model was loaded for the GPU.
    bool gpuLoadOk = false;           ///< Whether that load worked.
    bool gpuFaster = false;           ///< Whether the GPU beat the CPU by the margin.
    bool gpuAnswerChecked = false;    ///< Whether the GPU's answer was compared with the CPU's.
    bool gpuAgreed = false;           ///< Whether the two answers matched.
};

/**
 * The choice in one line, so it can be logged again long after startup: the line a player's log starts with has
 * rotated out of the log by the time the log is sent, which is how a phone stuck on the CPU stayed unexplained.
 */
inline std::string backendLine(const BackendFacts& facts) {
    char line[320];
    std::snprintf(line, sizeof(line),
                  "Backend: %s (CPU %.1f ms with %d threads, GPU %.1f ms; GPU allowed %s, ncnn sees %d, software %s, "
                  "load %s, faster %s, answer %s)",
                  facts.backendName, facts.cpuMs, facts.threads, facts.gpuMs, facts.gpuAllowed ? "yes" : "no",
                  facts.gpuCount, facts.gpuIsSoftware ? "yes" : "no",
                  facts.gpuLoadTried ? (facts.gpuLoadOk ? "ok" : "failed") : "not tried",
                  facts.gpuFaster ? "yes" : "no",
                  facts.gpuAnswerChecked ? (facts.gpuAgreed ? "matches the CPU" : "differs from the CPU")
                                         : "not checked");
    return std::string(line);
}

}  // namespace aimbuddy

#endif  // AIMBUDDY_CORE_BACKEND_LINE_H
