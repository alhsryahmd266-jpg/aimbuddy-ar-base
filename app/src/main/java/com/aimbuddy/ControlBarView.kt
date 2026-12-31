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

    /** True when a tap at [x] inside the bar lands on the settings side. */
    fun isSettingsTap(x: Float): Boolean = x < width * SETTINGS_FRACTION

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
        canvas.drawRect(0f, 0f, width * SETTINGS_FRACTION, height.toFloat(), shade)
        canvas.restore()
        canvas.drawRoundRect(corners, radius, radius, edge)

        // Two halves: settings on the left, start and stop on the right, so the way into the
        // settings is visible rather than something to discover by holding the bar down.
        val split = width * SETTINGS_FRACTION
        canvas.drawLine(split, height * 0.16f, split, height * 0.84f, divider)
        drawGear(canvas, split * 0.5f, height / 2f, minOf(width, height) * 0.24f)

        // The symbol: a triangle that starts the assist, a square that stops it.
        symbol.reset()
        val cx = split + (width - split) * 0.5f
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

        /** The share of the bar's width that opens the settings instead of starting the assist. */
        const val SETTINGS_FRACTION = 0.40f
    }
}
