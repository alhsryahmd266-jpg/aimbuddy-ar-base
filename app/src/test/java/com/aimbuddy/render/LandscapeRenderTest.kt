package com.aimbuddy.render

import android.graphics.Bitmap
import android.graphics.Canvas
import androidx.activity.ComponentActivity
import androidx.compose.ui.test.junit4.createAndroidComposeRule
import com.aimbuddy.AssistState
import com.aimbuddy.ControlBarView
import com.aimbuddy.ui.TouchAccess
import com.aimbuddy.ui.home.HomeScreen
import com.aimbuddy.ui.theme.Accent
import com.aimbuddy.ui.theme.AimBuddyTheme
import com.aimbuddy.ui.theme.ThemeMode
import com.aimbuddy.update.UpdateStatus
import org.junit.Rule
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.RobolectricTestRunner
import org.robolectric.annotation.Config
import org.robolectric.annotation.GraphicsMode
import java.io.File

/**
 * Draws the screens on the computer, in landscape, so their layout can be looked at without a phone.
 *
 * The pictures land in build/render/ and the CI job publishes them. Nothing here is part of the app.
 */
@RunWith(RobolectricTestRunner::class)
@GraphicsMode(GraphicsMode.Mode.NATIVE)
@Config(sdk = [34], qualifiers = "w800dp-h360dp-land-xxhdpi")   // 2400x1080 px at density 3
class LandscapeRenderTest {

    @get:Rule
    val compose = createAndroidComposeRule<ComponentActivity>()

    private fun save(bitmap: Bitmap, name: String) {
        val dir = File("build/render").apply { mkdirs() }
        File(dir, name).outputStream().use { bitmap.compress(Bitmap.CompressFormat.PNG, 100, it) }
    }

    /** Draws the whole window as it stands, at the size of the display. */
    private fun drawWindow(): Bitmap {
        val activity = compose.activity
        val decor = activity.window.decorView
        val metrics = activity.resources.displayMetrics
        val width = metrics.widthPixels
        val height = metrics.heightPixels
        decor.measure(
            android.view.View.MeasureSpec.makeMeasureSpec(width, android.view.View.MeasureSpec.EXACTLY),
            android.view.View.MeasureSpec.makeMeasureSpec(height, android.view.View.MeasureSpec.EXACTLY),
        )
        decor.layout(0, 0, width, height)
        val bitmap = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888)
        decor.draw(Canvas(bitmap))
        return bitmap
    }

    /** The home screen, idle, as the player sees it on a 2400x1080 landscape screen. */
    @Test
    fun homeScreenLandscape() {
        compose.setContent {
            AimBuddyTheme(ThemeMode.DARK, Accent.BLUE) {
                HomeScreen(
                    snapshot = AssistState.Snapshot(phase = AssistState.Phase.IDLE),
                    modelName = "rneg",
                    detectsByColour = false,
                    touchAccess = TouchAccess(),
                    updateStatus = UpdateStatus.UpToDate,
                    onStart = {},
                    onStop = {},
                    onOpenModels = {},
                    onOpenSettings = {},
                    onTouchAccess = {},
                    onOpenProject = {},
                    onUpdate = {},
                    onShutdown = {},
                )
            }
        }
        compose.waitForIdle()
        save(drawWindow(), "home-landscape-idle.png")
    }

    /** The same screen while the assist runs: the button turns green and says stop. */
    @Test
    fun homeScreenLandscapeRunning() {
        compose.setContent {
            AimBuddyTheme(ThemeMode.DARK, Accent.BLUE) {
                HomeScreen(
                    snapshot = AssistState.Snapshot(phase = AssistState.Phase.RUNNING),
                    modelName = "rneg",
                    detectsByColour = false,
                    touchAccess = TouchAccess(),
                    updateStatus = UpdateStatus.UpToDate,
                    onStart = {},
                    onStop = {},
                    onOpenModels = {},
                    onOpenSettings = {},
                    onTouchAccess = {},
                    onOpenProject = {},
                    onUpdate = {},
                    onShutdown = {},
                )
            }
        }
        compose.waitForIdle()
        save(drawWindow(), "home-landscape-running.png")
    }

    /** The floating bar on its own, at the size it has on the screen, both states. */
    @Test
    fun floatingBar() {
        val context = androidx.test.core.app.ApplicationProvider.getApplicationContext<android.content.Context>()
        val density = context.resources.displayMetrics.density
        val width = (108 * density).toInt()
        val height = (40 * density).toInt()
        for (running in listOf(false, true)) {
            val view = ControlBarView(context).apply { this.running = running }
            view.measure(
                android.view.View.MeasureSpec.makeMeasureSpec(width, android.view.View.MeasureSpec.EXACTLY),
                android.view.View.MeasureSpec.makeMeasureSpec(height, android.view.View.MeasureSpec.EXACTLY),
            )
            view.layout(0, 0, width, height)
            val bitmap = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888)
            view.draw(Canvas(bitmap))
            save(bitmap, if (running) "bar-running.png" else "bar-idle.png")
        }
    }
}
