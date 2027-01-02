package com.aimbuddy

/** What a tap on the floating bar does. */
enum class BarTap {
    /** Start or stop the aim assist. The right half, with the red power button. */
    Toggle,

    /** Open the settings, from the gear and its label. */
    Settings,

    /** The dot grid at the far left: it is there to be dragged, and a tap on it does nothing. */
    Handle,
}

/**
 * Which of the bar's three parts a tap at [x] lands in, for a bar [widthPx] wide.
 *
 * The handle and the settings end are fixed widths, never a share of the bar: as a share they grew with the bar and
 * took taps meant for start and stop. Everything to the right of the settings end starts and stops the assist.
 */
fun barTapFor(x: Float, widthPx: Int, settingsWidthPx: Int = 0, handleWidthPx: Int = 0): BarTap {
    if (widthPx <= 0 || x < 0.0f || x >= widthPx) {
        return BarTap.Toggle   // outside the bar is not the settings, and the body is the safe answer
    }
    val handleWidth = if (handleWidthPx > 0) handleWidthPx else 0
    val settingsWidth = if (settingsWidthPx > 0) settingsWidthPx else (widthPx / 3)
    return when {
        handleWidth > 0 && x < handleWidth -> BarTap.Handle
        x < handleWidth + settingsWidth -> BarTap.Settings
        else -> BarTap.Toggle
    }
}
