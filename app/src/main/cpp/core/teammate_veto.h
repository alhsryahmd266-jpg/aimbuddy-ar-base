#ifndef AIMBUDDY_CORE_TEAMMATE_VETO_H
#define AIMBUDDY_CORE_TEAMMATE_VETO_H

#include "model_profile.h"
#include "tracker.h"

namespace aimbuddy {

/// How much two boxes must overlap, as the share of their union, for a teammate box to take an enemy box away.
constexpr float kTeammateVetoOverlap = 0.30f;

/**
 * Takes away the boxes that are really teammates.
 *
 * The 640 model collapses his own squad into the enemy class: measured on 534 of his frames it called 227 of 557
 * teammate boxes soldiers. A second, 320 model gets teammates right, so where one of its teammate boxes overlaps an
 * enemy box, the enemy box goes. `detections` is compacted in place and the new count returned.
 *
 * `mainProfile` says what each class of the main model means, `teammateProfile` the same for the veto model: only a
 * box the main model calls an enemy and the veto model calls a teammate is taken away, so a box the veto model
 * disagrees about but does not call a teammate is left alone.
 */
int vetoTeammates(Detection* detections, int count, const Detection* vetoDetections, int vetoCount,
                  const ModelProfile& mainProfile, const ModelProfile& teammateProfile);

}  // namespace aimbuddy

#endif  // AIMBUDDY_CORE_TEAMMATE_VETO_H
