#ifndef AIMBUDDY_CORE_SCREEN_FILTERS_H
#define AIMBUDDY_CORE_SCREEN_FILTERS_H

#include <cstdint>

#include "tracker.h"

namespace aimbuddy {

/**
 * Drops the boxes that are not enemies, judged from the box and the pixels around it:
 *
 *  - not a person: a box that is wider than it is tall, or far too thin, is an object or a sliver, not a standing
 *    figure, and is never a target.
 *  - an ally's name plate: six short white bars stacked above the box. A figure with that plate over its head is a
 *    squadmate and is left out, never boxed and never aimed at.
 *  - the HUD: a box in the top or bottom strip of the screen, or one whose inside is rows of bright text (the
 *    scoreboard, the player list, the health and ammo panels), is interface, not a figure.
 *
 * Returns the number of boxes kept; the kept ones are moved to the front of [detections].
 */
int filterScreenDecor(Detection* detections, int count, const uint8_t* pixels, int side, int roiX, int roiY,
                      float screenPerCapture, int screenHeight);

}  // namespace aimbuddy

#endif  // AIMBUDDY_CORE_SCREEN_FILTERS_H
