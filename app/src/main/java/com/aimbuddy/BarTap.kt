package com.aimbuddy

/** What a tap on the floating bar does. */
enum class BarTap {
    /** Start or stop the aim assist. The bar's own body, the middle where a thumb lands. */
    Toggle,

    /** Open the settings, from the gear at the left end. */
    Settings,

    /** Go down to the phone's own home screen, from the house at the right end. */
    Home,
}

/**
 * Which of the bar's three zones a tap at [x] lands in, for a bar [widthPx] wide.
 *
 * Both ends are a fixed width at their side of the bar, never a share of it: as a share they grew with the bar and took
 * taps meant for start and stop, so the settings opened when the player meant to toggle the assist. The middle, where a
 * thumb naturally lands, is the toggle.
 */
fun barTapFor(x: Float, widthPx: Int, settingsWidthPx: Int = 0, homeWidthPx: Int = 0): BarTap {
    if (widthPx <= 0 || x < 0.0f || x >= widthPx) {
        return BarTap.Toggle   // outside the bar is not the settings, and the body is the safe answer
    }
    val settingsWidth = if (settingsWidthPx > 0) settingsWidthPx else (widthPx / 3)
    val homeWidth = if (homeWidthPx > 0) homeWidthPx else 0
    return when {
        x < settingsWidth -> BarTap.Settings
        homeWidth > 0 && x >= widthPx - homeWidth -> BarTap.Home
        else -> BarTap.Toggle
    }
}
