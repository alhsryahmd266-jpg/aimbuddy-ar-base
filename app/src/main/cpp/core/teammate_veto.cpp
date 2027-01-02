#include "teammate_veto.h"

#include <algorithm>

namespace aimbuddy {

namespace {

/// The share of the two boxes' union that both cover: 0 when they do not touch, 1 when they are the same box.
float overlapShare(const Detection& a, const Detection& b) {
    const float left = std::max(a.x, b.x);
    const float top = std::max(a.y, b.y);
    const float right = std::min(a.x + a.width, b.x + b.width);
    const float bottom = std::min(a.y + a.height, b.y + b.height);
    if (right <= left || bottom <= top) {
        return 0.0f;
    }
    const float both = (right - left) * (bottom - top);
    const float unionArea = a.width * a.height + b.width * b.height - both;
    return unionArea > 0.0f ? both / unionArea : 0.0f;
}

}  // namespace

int vetoTeammates(Detection* detections, int count, const Detection* vetoDetections, int vetoCount,
                  const ModelProfile& mainProfile, const ModelProfile& teammateProfile) {
    if (detections == nullptr || count <= 0 || vetoDetections == nullptr || vetoCount <= 0) {
        return count;
    }
    int kept = 0;
    for (int i = 0; i < count; ++i) {
        const Detection& candidate = detections[i];
        bool taken = false;
        if (mainProfile.roleOf(candidate.classId) == ClassRole::kBody) {
            for (int j = 0; j < vetoCount; ++j) {
                if (teammateProfile.roleOf(vetoDetections[j].classId) != ClassRole::kTeammate) {
                    continue;
                }
                if (overlapShare(candidate, vetoDetections[j]) >= kTeammateVetoOverlap) {
                    taken = true;
                    break;
                }
            }
        }
        if (!taken) {
            detections[kept++] = candidate;
        }
    }
    return kept;
}

}  // namespace aimbuddy
