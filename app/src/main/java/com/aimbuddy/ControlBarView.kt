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
        canvas.restore()
        canvas.drawRoundRect(corners, radius, radius, edge)

        // The symbol: a triangle that starts the assist, a square that stops it.
        symbol.reset()
        val cx = width / 2f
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
        const val GRAINS = 44
    }
}
