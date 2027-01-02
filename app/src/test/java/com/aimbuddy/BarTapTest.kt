package com.aimbuddy

import org.junit.Assert.assertEquals
import org.junit.Test

/**
 * Where a tap on the floating bar goes. This is the routing that decides whether the player starts the assist, opens
 * the settings or grabs the handle; a tap meant for start and stop must never land in the settings.
 */
class BarTapTest {

    // The strip as it is drawn: 196 dp wide at 3x, with the 20 dp dot grid and the 74 dp settings end.
    private val barWidth = 588
    private val handleWidth = 60
    private val settingsWidth = 222

    @Test
    fun theDotGridIsTheHandle() {
        assertEquals(BarTap.Handle, barTapFor(0f, barWidth, settingsWidth, handleWidth))
        assertEquals(BarTap.Handle, barTapFor(30f, barWidth, settingsWidth, handleWidth))
        assertEquals(BarTap.Handle, barTapFor(59f, barWidth, settingsWidth, handleWidth))
    }

    @Test
    fun theGearAndItsLabelOpenTheSettings() {
        assertEquals(BarTap.Settings, barTapFor(60f, barWidth, settingsWidth, handleWidth))
        assertEquals(BarTap.Settings, barTapFor(150f, barWidth, settingsWidth, handleWidth))
        assertEquals(BarTap.Settings, barTapFor(281f, barWidth, settingsWidth, handleWidth))
    }

    @Test
    fun theRightHalfStartsAndStops() {
        assertEquals(BarTap.Toggle, barTapFor(282f, barWidth, settingsWidth, handleWidth))
        assertEquals(BarTap.Toggle, barTapFor(430f, barWidth, settingsWidth, handleWidth))
        assertEquals(BarTap.Toggle, barTapFor(587f, barWidth, settingsWidth, handleWidth))   // the power button
    }

    @Test
    fun theSettingsEndNeverTakesMoreThanItsOwnWidthHoweverWideTheBarIs() {
        val wide = 1200
        assertEquals(BarTap.Toggle, barTapFor(400f, wide, settingsWidth, handleWidth))
        assertEquals(BarTap.Settings, barTapFor(120f, wide, settingsWidth, handleWidth))
        assertEquals(BarTap.Handle, barTapFor(20f, wide, settingsWidth, handleWidth))
    }

    @Test
    fun aTapOutsideTheBarIsNotAnEnd() {
        assertEquals(BarTap.Toggle, barTapFor(-5f, barWidth, settingsWidth, handleWidth))
        assertEquals(BarTap.Toggle, barTapFor(600f, barWidth, settingsWidth, handleWidth))
        assertEquals(BarTap.Toggle, barTapFor(10f, 0, settingsWidth, handleWidth))   // before layout there is no bar
    }

    @Test
    fun withoutAHandleTheBarStartsAtTheSettings() {
        // Before the strip is laid out there is no handle width: nothing may be routed to a part that is not there.
        assertEquals(BarTap.Settings, barTapFor(30f, barWidth, settingsWidth))
        assertEquals(BarTap.Toggle, barTapFor(300f, barWidth, settingsWidth))
    }
}
