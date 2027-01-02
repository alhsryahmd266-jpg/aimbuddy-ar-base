#ifndef AIMBUDDY_CORE_PERSON_CLASS_H
#define AIMBUDDY_CORE_PERSON_CLASS_H

#include "tracker.h"

namespace aimbuddy {

/**
 * The one class of a model the app uses: the person.
 *
 * Every model in the list is a COCO 80-class detector (the person-only model has this class alone), and class 0 is
 * person in all of them. Everything the app draws, tracks and aims at comes from this class and no other: the boxes,
 * the tracker and the aim never see a detection of any other class, because they are dropped here first.
 *
 * It is a whitelist, not a blacklist: a detection is kept only when its class is this one, so a model with classes
 * this file has never heard of, or one added later, can only ever contribute people.
 */
constexpr int kPersonClassId = 0;

/// Keeps the person detections in `detections` and drops the rest, moving the kept ones to the front. Returns how many
/// were kept. The boxes keep their order, so nothing else about them changes.
inline int keepPersonClass(Detection* detections, int count) {
    int kept = 0;
    for (int i = 0; i < count; ++i) {
        if (detections[i].classId != kPersonClassId) {
            continue;
        }
        if (kept != i) {
            detections[kept] = detections[i];
        }
        ++kept;
    }
    return kept;
}

}  // namespace aimbuddy

#endif  // AIMBUDDY_CORE_PERSON_CLASS_H
