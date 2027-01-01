package com.aimbuddy

import org.junit.Assert.assertEquals
import org.junit.Test

/**
 * Where a tap on the floating bar goes. This is the routing that decides whether the player starts the assist or opens
 * the settings; it must never send a tap meant for the toggle into the settings.
 */
class BarTapTest {

    // A 108 dp bar at 3x, with the 34 dp gear at its left end.
    private val barWidth = 324
    private val gearWidth = 102

    @Test
    fun theGearEndOpensTheSettings() {
        assertEquals(BarTap.Settings, barTapFor(0f, barWidth, gearWidth))
        assertEquals(BarTap.Settings, barTapFor(50f, barWidth, gearWidth))
        assertEquals(BarTap.Settings, barTapFor(101f, barWidth, gearWidth))
    }

    @Test
    fun theRestOfTheBarTogglesTheAssist() {
        assertEquals(BarTap.Toggle, barTapFor(102f, barWidth, gearWidth))
        assertEquals(BarTap.Toggle, barTapFor(162f, barWidth, gearWidth))   // the middle, where a thumb lands
        assertEquals(BarTap.Toggle, barTapFor(323f, barWidth, gearWidth))
    }

    @Test
    fun theGearNeverTakesMoreThanAThumbWidthHoweverWideTheBarIs() {
        // A wide bar (a long press-and-drag could not make one, but a tablet's density can) must not turn into a
        // settings zone: the gear stays a fixed width, so the toggle keeps the rest.
        val wide = 1200
        assertEquals(BarTap.Toggle, barTapFor(400f, wide, gearWidth))
        assertEquals(BarTap.Settings, barTapFor(60f, wide, gearWidth))
    }

    @Test
    fun aTapOutsideTheBarIsNotTheSettings() {
        assertEquals(BarTap.Toggle, barTapFor(-5f, barWidth, gearWidth))
        assertEquals(BarTap.Toggle, barTapFor(400f, barWidth, gearWidth))
        assertEquals(BarTap.Toggle, barTapFor(10f, 0, gearWidth))   // before layout there is no bar
    }
}
