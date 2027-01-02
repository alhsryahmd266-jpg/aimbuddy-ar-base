package com.aimbuddy

import android.content.Context
import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.Path
import android.graphics.RectF
import android.graphics.Typeface
import android.view.View

/**
 * The floating control: the rectangular bar the player drew.
 *
 * From the left: the dot-grid grip, the gear with «الإعدادات» which opens the settings in one tap, a thin divider,
 * then the white dot, «تشغيل / إيقاف» with «مساعد اللعب بالذكاء الاصطناعي» under it, and the big red round power
 * button at the right, which starts and stops the assist. There is no long press, and nothing here ever opens the app.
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

    private val body = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = 0xE61B202B.toInt() }

    private val glow = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        strokeWidth = dp(3f)
        color = 0x336EA8FF
    }

    private val edge = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        strokeWidth = dp(1.2f)
        color = 0x66FFFFFF.toInt()
    }

    private val divider = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        strokeWidth = dp(1f)
        color = 0x44FFFFFF
    }

    private val dots = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = 0x99FFFFFF.toInt() }

    private val icon = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        strokeWidth = dp(1.7f)
        color = 0xFFEDEDED.toInt()
    }

    private val label = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = 0xFFF4F6FA.toInt()
        textSize = dp(13f)
        typeface = Typeface.create(Typeface.DEFAULT, Typeface.BOLD)
    }

    private val subtitle = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = 0xCCD6DCE8.toInt()
        textSize = dp(7.5f)
        typeface = Typeface.create(Typeface.DEFAULT, Typeface.NORMAL)
    }

    private val whiteDot = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = 0xFFFFFFFF.toInt() }

    private val power = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = 0xFFE5352F.toInt() }

    private val powerDim = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = 0xFF8A2420.toInt() }

    private val powerGlow = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = 0x55E5352F }

    private val powerGlyph = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        strokeWidth = dp(2.4f)
        color = 0xFFFFFFFF.toInt()
        strokeCap = Paint.Cap.ROUND
    }

    private val corners = RectF()

    /** True when a tap at [x] lands on the gear and «الإعدادات» side. */
    fun isSettingsTap(x: Float): Boolean = x < splitX()

    /** True when a tap at [x] lands on the start/stop side. */
    fun isToggleTap(x: Float): Boolean = x >= splitX()

    private fun splitX(): Float = width * SPLIT_SHARE

    override fun onDraw(canvas: Canvas) {
        val radius = height * 0.30f
        corners.set(dp(2f), dp(2f), width - dp(2f), height - dp(2f))
        canvas.drawRoundRect(corners, radius, radius, body)
        canvas.drawRoundRect(RectF(dp(0.5f), dp(0.5f), width - dp(0.5f), height - dp(0.5f)), radius, radius, glow)
        canvas.drawRoundRect(corners, radius, radius, edge)

        val cy = height / 2f
        val handleCx = dp(15f)
        drawHandle(canvas, handleCx, cy)
        val gearCx = dp(39f)
        drawGear(canvas, gearCx, cy, dp(8f))
        label.textAlign = Paint.Align.LEFT
        canvas.drawText(settingsLabel(), dp(52f), cy + label.textSize * 0.36f, label)

        val split = splitX()
        canvas.drawLine(split, height * 0.22f, split, height * 0.78f, divider)

        val powerCx = width - dp(24f)
        val powerR = minOf(height * 0.30f, dp(13f))
        val dotX = split + dp(14f)
        canvas.drawCircle(dotX, cy, dp(2.4f), whiteDot)

        label.textAlign = Paint.Align.RIGHT
        canvas.drawText(toggleLabel(), powerCx - powerR - dp(12f), cy - dp(1.5f), label)
        subtitle.textAlign = Paint.Align.RIGHT
        canvas.drawText(subtitleLabel(), powerCx - powerR - dp(12f), cy + dp(9.5f), subtitle)

        drawPower(canvas, powerCx, cy, powerR)
    }

    /** The dot grid the player drags the strip by: two columns of three. */
    private fun drawHandle(canvas: Canvas, cx: Float, cy: Float) {
        val gap = dp(3.6f)
        val dot = dp(1.15f)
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
        canvas.drawCircle(cx, cy, radius * 0.60f, icon)
        for (tooth in 0 until 8) {
            val angle = tooth * Math.PI / 4.0
            val cos = Math.cos(angle).toFloat()
            val sin = Math.sin(angle).toFloat()
            canvas.drawLine(
                cx + cos * radius * 0.60f,
                cy + sin * radius * 0.60f,
                cx + cos * radius,
                cy + sin * radius,
                icon,
            )
        }
    }

    /** The big red round power button, with its glow, lit while the assist runs. */
    private fun drawPower(canvas: Canvas, cx: Float, cy: Float, radius: Float) {
        canvas.drawCircle(cx, cy, radius + dp(3.5f), powerGlow)
        canvas.drawCircle(cx, cy, radius, if (running) power else powerDim)
        canvas.drawCircle(cx, cy, radius - dp(1f), Paint(Paint.ANTI_ALIAS_FLAG).apply {
            style = Paint.Style.STROKE
            strokeWidth = dp(1.2f)
            color = 0x33FFFFFF
        })
        val arc = RectF(cx - radius * 0.40f, cy - radius * 0.40f, cx + radius * 0.40f, cy + radius * 0.40f)
        val path = Path().apply { addArc(arc, -70f, 320f) }
        canvas.drawPath(path, powerGlyph)
        canvas.drawLine(cx, cy - radius * 0.58f, cx, cy - radius * 0.05f, powerGlyph)
    }

    private fun settingsLabel(): String = context.getString(R.string.bar_settings)

    private fun toggleLabel(): String = context.getString(R.string.bar_toggle)

    private fun subtitleLabel(): String = context.getString(R.string.bar_subtitle)

    private companion object {
        /** Where the settings side ends and the start/stop side begins, as a share of the bar's width. */
        const val SPLIT_SHARE = 0.40f
    }
}
