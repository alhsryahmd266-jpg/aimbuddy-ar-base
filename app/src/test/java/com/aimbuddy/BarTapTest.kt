package com.aimbuddy

import org.junit.Assert.assertEquals
import org.junit.Test

/**
 * Where a tap on the floating bar goes. This is the routing that decides whether the player starts the assist, opens
 * the settings or drops to the phone; it must never send a tap meant for the toggle into either end.
 */
class BarTapTest {

    // A 108 dp bar at 3x, with the 34 dp gear at its left end and the 30 dp house at its right.
    private val barWidth = 324
    private val gearWidth = 102
    private val houseWidth = 90

    @Test
    fun theGearEndOpensTheSettings() {
        assertEquals(BarTap.Settings, barTapFor(0f, barWidth, gearWidth, houseWidth))
        assertEquals(BarTap.Settings, barTapFor(50f, barWidth, gearWidth, houseWidth))
        assertEquals(BarTap.Settings, barTapFor(101f, barWidth, gearWidth, houseWidth))
    }

    @Test
    fun theMiddleOfTheBarTogglesTheAssist() {
        assertEquals(BarTap.Toggle, barTapFor(102f, barWidth, gearWidth, houseWidth))
        assertEquals(BarTap.Toggle, barTapFor(162f, barWidth, gearWidth, houseWidth))   // the middle, where a thumb lands
        assertEquals(BarTap.Toggle, barTapFor(233f, barWidth, gearWidth, houseWidth))   // the last pixel before the house
    }

    @Test
    fun theHouseEndGoesDownToThePhone() {
        assertEquals(BarTap.Home, barTapFor(234f, barWidth, gearWidth, houseWidth))
        assertEquals(BarTap.Home, barTapFor(300f, barWidth, gearWidth, houseWidth))
        assertEquals(BarTap.Home, barTapFor(323f, barWidth, gearWidth, houseWidth))
    }

    @Test
    fun theGearNeverTakesMoreThanAThumbWidthHoweverWideTheBarIs() {
        // A wide bar (a long press-and-drag could not make one, but a tablet's density can) must not turn into a
        // settings zone: the gear stays a fixed width, so the toggle keeps the rest.
        val wide = 1200
        assertEquals(BarTap.Toggle, barTapFor(400f, wide, gearWidth, houseWidth))
        assertEquals(BarTap.Settings, barTapFor(60f, wide, gearWidth, houseWidth))
    }

    @Test
    fun aTapOutsideTheBarIsNotAnEnd() {
        assertEquals(BarTap.Toggle, barTapFor(-5f, barWidth, gearWidth, houseWidth))
        assertEquals(BarTap.Toggle, barTapFor(400f, barWidth, gearWidth, houseWidth))
        assertEquals(BarTap.Toggle, barTapFor(10f, 0, gearWidth, houseWidth))   // before layout there is no bar
    }

    @Test
    fun withoutAHomeEndTheRightOfTheBarIsStillTheToggle() {
        // The bar is drawn before it is laid out: with no width for the house, nothing may be routed away from the
        // toggle, so an early tap can never fall into a zone that is not on the screen.
        assertEquals(BarTap.Toggle, barTapFor(323f, barWidth, gearWidth))
        assertEquals(BarTap.Toggle, barTapFor(323f, barWidth, gearWidth, 0))
    }
}
