package com.aimbuddy

import java.io.File
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

/**
 * Reads the overlay's own source and checks the rule the player reported broken: a tap on the bar's toggle end starts
 * or stops the assist and never opens the app, and the settings end opens the settings menu, not the app's home screen.
 *
 * There is no device in CI to watch a tap arrive, so the guard is on the code path itself: if someone later adds an
 * Intent or a startActivity to the toggle, this fails.
 */
class BarTapSourceTest {

    private fun source(name: String): String {
        val candidates = listOf(
            File("src/main/java/com/aimbuddy/$name"),
            File("app/src/main/java/com/aimbuddy/$name"),
        )
        return candidates.firstOrNull { it.exists() }?.readText()
            ?: error("cannot find $name from ${File(".").absolutePath}")
    }

    /** The body of a function, from its signature to the next top-level function or the end of the class. */
    private fun bodyOf(text: String, signature: String): String {
        val start = text.indexOf(signature)
        assertTrue("no $signature in the file", start >= 0)
        val next = text.indexOf("\n    private fun ", start + signature.length)
        val nextInternal = text.indexOf("\n    fun ", start + signature.length)
        val ends = listOfNotNull(
            next.takeIf { it > 0 },
            nextInternal.takeIf { it > 0 },
        )
        val end = ends.minOrNull() ?: text.length
        return text.substring(start, end)
    }

    @Test
    fun togglingTheAssistNeverOpensTheApp() {
        val controller = source("OverlayController.kt")
        val toggle = bodyOf(controller, "private fun toggleAssist()")
        assertFalse("the toggle must not start an activity", toggle.contains("startActivity"))
        assertFalse("the toggle must not build an Intent", toggle.contains("Intent("))
        assertFalse("the toggle must not open the menu", toggle.contains("toggleMenu("))
        assertTrue("the toggle switches the assist", toggle.contains("setAssistEnabled"))
    }

    @Test
    fun aTapOnTheBarRoutesToTheToggleTheSettingsOrTheHomeScreenAndNothingElse() {
        val controller = source("OverlayController.kt")
        val touch = bodyOf(controller, "private fun onIconTouch(")
        assertTrue("the tap must ask the bar which zone it landed in", touch.contains("isSettingsTap") || touch.contains("actionAt"))
        assertTrue("the settings zone opens the in-game menu", touch.contains("toggleMenu()"))
        assertTrue("the middle of the bar toggles the assist", touch.contains("performClick()"))
        assertTrue("the house zone goes down to the phone", touch.contains("BarTap.Home") && touch.contains("homeDrop()"))
        assertFalse("a tap on the bar must never start an activity", touch.contains("startActivity"))
        assertFalse("a tap on the bar must never build an Intent", touch.contains("Intent("))
    }

    @Test
    fun theHouseEndGoesToTheLauncherAndNeverToOurApp() {
        val drop = source("HomeDrop.kt")
        assertTrue("the drop must be the launcher's own home action", drop.contains("CATEGORY_HOME"))
        assertFalse("the drop must not name our own screen", drop.contains("MainActivity"))
        assertFalse("the drop must not name a component", drop.contains("setComponent") || drop.contains("setClassName"))
        assertFalse("the drop must not name our package", drop.contains("com.aimbuddy"))
        assertFalse("the drop must not stop the assist", drop.contains("setAssistEnabled") || drop.contains("stopService"))
    }

    @Test
    fun theSettingsEndOpensTheMenuAndNotTheHomeScreen() {
        val controller = source("OverlayController.kt")
        val menu = bodyOf(controller, "fun toggleMenu()")
        assertTrue(menu.contains("openMenu()") || menu.contains("closeMenu()"))
        assertFalse("the gear must not open the app's own screen", menu.contains("startActivity"))
        assertFalse(menu.contains("Intent("))
    }
}
