package com.aimbuddy

/** What a tap on the floating bar does. */
enum class BarTap {
    /** Start or stop the aim assist. The bar's own body, and most of its width. */
    Toggle,

    /** Open the settings, from the gear at the left end. */
    Settings,
}

/**
 * Which of the bar's two zones a tap at [x] lands in, for a bar [widthPx] wide.
 *
 * The settings end is a fixed width at the left, never a share of the bar: as a share it grew with the bar and took
 * taps meant for start and stop, so the settings opened when the player meant to toggle the assist.
 */
fun barTapFor(x: Float, widthPx: Int, settingsWidthPx: Int = 0): BarTap {
    if (widthPx <= 0 || x < 0.0f || x >= widthPx) {
        return BarTap.Toggle   // outside the bar is not the settings, and the body is the safe answer
    }
    val settingsWidth = if (settingsWidthPx > 0) settingsWidthPx else (widthPx / 3)
    return if (x < settingsWidth) BarTap.Settings else BarTap.Toggle
}
