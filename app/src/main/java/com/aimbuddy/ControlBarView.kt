package com.aimbuddy

import android.content.Context
import android.graphics.Bitmap
import android.graphics.BitmapShader
import android.graphics.Canvas
import android.graphics.Matrix
import android.graphics.Paint
import android.graphics.Path
import android.graphics.RectF
import android.graphics.Shader
import android.view.View
import java.util.Random

/**
 * The floating control: a small rectangle of the same TV static as the app's icon, with one button
 * in it that starts and stops the aim assist.
 *
 * One tap toggles the assist and nothing else happens - the app is never brought to the front, so
 * the game keeps the screen. The symbol says what the next tap will do: a triangle while the assist
 * is off, a filled square while it is on. A long press opens the menu, which is where the rest of
 * the settings live.
 */
class ControlBarView(context: Context) : View(context) {

    /** True while the aim assist is on; the button draws the matching symbol. */
    var running: Boolean = false
        set(value) {
            if (field != value) {
                field = value
                invalidate()
            }
        }

    private val noise = makeNoise()

    private val grain = Paint(Paint.ANTI_ALIAS_FLAG).apply { isFilterBitmap = false }

    private val shape = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = 0xFFFFFFFF.toInt() }

    private val edge = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        strokeWidth = 2f
        color = 0x66FFFFFF
    }

    private val corners = RectF()

    private val divider = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        strokeWidth = 2f
        color = 0x55FFFFFF
    }

    private val shade = Paint().apply { color = 0x40000000 }

    private val gear = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        strokeWidth = 3f
        color = 0xFFFFFFFF.toInt()
    }

    /** What a tap at [x] inside the bar does. */
    fun actionAt(x: Float): BarTap = barTapFor(x, width, settingsWidthPx(), homeWidthPx())

    /** True when a tap at [x] inside the bar lands on the settings side. */
    fun isSettingsTap(x: Float): Boolean = actionAt(x) == BarTap.Settings

    /** True when a tap at [x] inside the bar lands on the house at the right end. */
    fun isHomeTap(x: Float): Boolean = actionAt(x) == BarTap.Home

    private val symbol = Path()

    override fun onSizeChanged(width: Int, height: Int, oldWidth: Int, oldHeight: Int) {
        val shader = BitmapShader(noise, Shader.TileMode.CLAMP, Shader.TileMode.CLAMP)
        shader.setLocalMatrix(Matrix().apply { setScale(width / GRAINS.toFloat(), height / GRAINS.toFloat()) })
        grain.shader = shader
    }

    override fun onDraw(canvas: Canvas) {
        val radius = height * 0.28f
        corners.set(1f, 1f, width - 1f, height - 1f)

        // The static, cut to a rounded rectangle, then a faint edge so it reads as a button on a
        // bright game picture without becoming a frame.
        canvas.save()
        val clip = Path().apply { addRoundRect(corners, radius, radius, Path.Direction.CW) }
        canvas.clipPath(clip)
        canvas.drawRect(corners, grain)
        // The settings end is its own button: a shade darker than the rest of the bar, so it reads as one.
        canvas.drawRect(0f, 0f, settingsWidthPx().toFloat(), height.toFloat(), shade)
        // So is the house end at the other side.
        canvas.drawRect(width - homeWidthPx().toFloat(), 0f, width.toFloat(), height.toFloat(), shade)
        canvas.restore()
        canvas.drawRoundRect(corners, radius, radius, edge)

        // Three parts: settings on the left, start and stop in the middle, the way down to the phone on the right, so
        // each one is visible rather than something to discover by holding the bar down.
        val split = settingsWidthPx().toFloat()
        val homeSplit = width - homeWidthPx().toFloat()
        canvas.drawLine(split, height * 0.16f, split, height * 0.84f, divider)
        canvas.drawLine(homeSplit, height * 0.16f, homeSplit, height * 0.84f, divider)
        drawGear(canvas, split * 0.5f, height / 2f, minOf(width, height) * 0.24f)
        drawHouse(canvas, homeSplit + (width - homeSplit) * 0.5f, height / 2f, minOf(width, height) * 0.26f)

        // The symbol: a triangle that starts the assist, a square that stops it.
        symbol.reset()
        val cx = split + (homeSplit - split) * 0.5f
        val cy = height / 2f
        val size = minOf(width, height) * 0.34f
        if (running) {
            symbol.addRect(cx - size * 0.5f, cy - size * 0.5f, cx + size * 0.5f, cy + size * 0.5f, Path.Direction.CW)
        } else {
            symbol.moveTo(cx - size * 0.42f, cy - size * 0.62f)
            symbol.lineTo(cx + size * 0.66f, cy)
            symbol.lineTo(cx - size * 0.42f, cy + size * 0.62f)
            symbol.close()
        }
        canvas.drawPath(symbol, shape)
    }

    /** A gear: a ring with eight teeth, the usual sign for settings. */
    private fun drawGear(canvas: Canvas, cx: Float, cy: Float, radius: Float) {
        canvas.drawCircle(cx, cy, radius * 0.62f, gear)
        for (tooth in 0 until 8) {
            val angle = tooth * Math.PI / 4.0
            val cos = Math.cos(angle).toFloat()
            val sin = Math.sin(angle).toFloat()
            canvas.drawLine(
                cx + cos * radius * 0.62f,
                cy + sin * radius * 0.62f,
                cx + cos * radius,
                cy + sin * radius,
                gear,
            )
        }
    }

    /** A small picture of static, one pixel to a grain, the same kind as the app's icon. */
    /** A house: a roof over a body, the usual sign for going to the phone's home screen. */
    private fun drawHouse(canvas: Canvas, cx: Float, cy: Float, radius: Float) {
        val roof = Path()
        roof.moveTo(cx - radius, cy - radius * 0.1f)
        roof.lineTo(cx, cy - radius * 0.85f)
        roof.lineTo(cx + radius, cy - radius * 0.1f)
        canvas.drawPath(roof, gear)
        canvas.drawRect(cx - radius * 0.62f, cy - radius * 0.1f, cx + radius * 0.62f, cy + radius * 0.8f, gear)
    }

    /** The width of the settings end: a thumb's worth of bar at the left, and no more. */
    private fun settingsWidthPx(): Int = minOf((SETTINGS_WIDTH_DP * resources.displayMetrics.density).toInt(), width / 2)

    /** The width of the house end: the same idea at the right, kept narrow so the toggle keeps the middle. */
    private fun homeWidthPx(): Int = minOf((HOME_WIDTH_DP * resources.displayMetrics.density).toInt(), width / 3)

    private fun makeNoise(): Bitmap {
        val levels = staticLevels(Random(System.nanoTime()), GRAINS * GRAINS)
        val pixels = IntArray(levels.size) { index ->
            val grey = levels[index]
            (0xFF shl 24) or (grey shl 16) or (grey shl 8) or grey
        }
        return Bitmap.createBitmap(pixels, GRAINS, GRAINS, Bitmap.Config.ARGB_8888)
    }

    private companion object {
        /** Grains across the bar: its width (88 dp) over the size of a grain (2 dp). */
        const val GRAINS = 52

        /**
         * How much of the bar's left end opens the settings. A fixed width, not a share of the bar: a share made the
         * settings end most of the bar on a wide one, so a tap meant for start/stop opened the menu instead.
         */
        const val SETTINGS_WIDTH_DP = 34f

        /** How much of the bar's right end goes down to the phone. Narrower than the gear, so start and stop keep the
         * middle of a 108 dp bar (44 dp between the two ends). */
        const val HOME_WIDTH_DP = 30f
    }
}
