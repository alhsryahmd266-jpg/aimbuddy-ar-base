package com.aimbuddy

import android.content.Context
import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.Path
import android.graphics.RectF
import android.graphics.Typeface
import android.view.View

/**
 * The floating control: a small strip over the game, split into three parts the way the player drew it.
 *
 * From the left: a dot grid to drag it by, the gear with «الإعدادات» which opens the settings in one tap, a divider,
 * and «تشغيل / إيقاف» with the red round power button, which starts and stops the assist. Nothing here ever opens the
 * app: a tap on the right half starts or stops, a tap on the gear opens the settings, a tap on the dots does nothing.
 *
 * There is no long press, and the strip is kept small on purpose: it sits over the game, so it stays out of the way.
 */
class ControlBarView(context: Context) : View(context) {

    /** True while the aim assist is on; the power button is lit while it is. */
    var running: Boolean = false
        set(value) {
            if (field != value) {
                field = value
                invalidate()
            }
        }

    private val density = resources.displayMetrics.density
    private fun dp(value: Float): Float = value * density

    private val body = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = 0xE6121212.toInt() }

    private val edge = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        strokeWidth = dp(1f)
        color = 0x40FFFFFF
    }

    private val divider = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        strokeWidth = dp(1f)
        color = 0x33FFFFFF
    }

    private val dots = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = 0x99FFFFFF.toInt() }

    private val icon = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        strokeWidth = dp(1.6f)
        color = 0xFFEDEDED.toInt()
    }

    private val label = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = 0xFFF2F2F2.toInt()
        textSize = dp(11f)
        typeface = Typeface.create(Typeface.DEFAULT, Typeface.BOLD)
    }

    private val power = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = 0xFFE03B3B.toInt() }

    private val powerDim = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = 0xFF7A2020.toInt() }

    private val powerGlyph = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        strokeWidth = dp(2f)
        color = 0xFFFFFFFF.toInt()
        strokeCap = Paint.Cap.ROUND
    }

    private val corners = RectF()

    /** What a tap at [x] inside the bar does. */
    fun actionAt(x: Float): BarTap = barTapFor(x, width, settingsWidthPx(), handleWidthPx())

    /** True when a tap at [x] inside the bar lands on the settings side. */
    fun isSettingsTap(x: Float): Boolean = actionAt(x) == BarTap.Settings

    override fun onDraw(canvas: Canvas) {
        val radius = height * 0.28f
        corners.set(1f, 1f, width - 1f, height - 1f)
        canvas.drawRoundRect(corners, radius, radius, body)
        canvas.drawRoundRect(corners, radius, radius, edge)

        val handle = handleWidthPx().toFloat()
        val split = handle + settingsWidthPx().toFloat()
        val cy = height / 2f

        drawHandle(canvas, handle, cy)
        drawGear(canvas, handle + dp(11f), cy, minOf(height * 0.16f, dp(8f)))
        label.textAlign = Paint.Align.LEFT
        canvas.drawText(settingsLabel(), handle + dp(22f), cy + label.textSize * 0.36f, label)

        canvas.drawLine(split, height * 0.22f, split, height * 0.78f, divider)

        val powerCx = width - dp(19f)
        label.textAlign = Paint.Align.RIGHT
        canvas.drawText(toggleLabel(), powerCx - dp(16f), cy + label.textSize * 0.36f, label)
        drawPower(canvas, powerCx, cy, minOf(dp(11f), height * 0.34f))
    }

    /** The dot grid the player drags the strip by: two columns of three. */
    private fun drawHandle(canvas: Canvas, handleWidth: Float, cy: Float) {
        val cx = handleWidth / 2f
        val gap = dp(3.4f)
        val dot = dp(1.1f)
        for (column in 0 until 2) {
            for (row in 0 until 3) {
                val x = cx + (column - 0.5f) * gap
                val y = cy + (row - 1) * gap
                canvas.drawCircle(x, y, dot, dots)
            }
        }
    }

    /** A gear: a ring with eight teeth, the usual sign for settings. */
    private fun drawGear(canvas: Canvas, cx: Float, cy: Float, radius: Float) {
        canvas.drawCircle(cx, cy, radius * 0.62f, icon)
        for (tooth in 0 until 8) {
            val angle = tooth * Math.PI / 4.0
            val cos = Math.cos(angle).toFloat()
            val sin = Math.sin(angle).toFloat()
            canvas.drawLine(
                cx + cos * radius * 0.62f,
                cy + sin * radius * 0.62f,
                cx + cos * radius,
                cy + sin * radius,
                icon,
            )
        }
    }

    /** The round power button: red while the assist is off and lit while it runs. */
    private fun drawPower(canvas: Canvas, cx: Float, cy: Float, radius: Float) {
        canvas.drawCircle(cx, cy, radius, if (running) power else powerDim)
        if (running) {
            canvas.drawCircle(cx, cy, radius + dp(2.5f), Paint(Paint.ANTI_ALIAS_FLAG).apply {
                style = Paint.Style.STROKE
                strokeWidth = dp(1.5f)
                color = 0x55E03B3B
            })
        }
        // The power sign: a ring with a gap at the top and a line through it.
        val arc = RectF(cx - radius * 0.42f, cy - radius * 0.42f, cx + radius * 0.42f, cy + radius * 0.42f)
        val path = Path().apply {
            addArc(arc, -70f, 320f)
        }
        canvas.drawPath(path, powerGlyph)
        canvas.drawLine(cx, cy - radius * 0.62f, cx, cy - radius * 0.06f, powerGlyph)
    }

    private fun settingsLabel(): String = context.getString(R.string.bar_settings)

    private fun toggleLabel(): String =
        context.getString(if (running) R.string.bar_stop else R.string.bar_start)

    /** The dot grid at the far left, a fixed width. */
    private fun handleWidthPx(): Int = minOf(dp(HANDLE_WIDTH_DP).toInt(), width / 4)

    /** The gear and its label, a fixed width, so the toggle keeps everything to their right. */
    private fun settingsWidthPx(): Int = minOf(dp(SETTINGS_WIDTH_DP).toInt(), width / 2)

    private companion object {
        /** The dot grid: wide enough to find with a thumb, narrow enough to leave the rest to the two buttons. */
        const val HANDLE_WIDTH_DP = 20f

        /**
         * The gear and «الإعدادات»: a fixed width, not a share of the bar. A share made the settings end most of the
         * bar on a wide one, so a tap meant for start and stop opened the settings instead.
         */
        const val SETTINGS_WIDTH_DP = 74f
    }
}
