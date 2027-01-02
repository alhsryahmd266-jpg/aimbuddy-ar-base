package com.aimbuddy

import android.accessibilityservice.AccessibilityService
import android.accessibilityservice.GestureDescription
import android.graphics.Path
import android.os.Handler
import android.os.Looper
import android.provider.Settings
import android.util.Log
import android.view.accessibility.AccessibilityEvent

/**
 * The fallback finger: the aim's movement sent through this app's own accessibility service.
 *
 * The touch helper (Shizuku) is the way the app moves the aim: it gives a real finger that can be held and moved many
 * times a second. This service is only for when the helper is not there. Android lets an accessibility service send
 * whole gestures and nothing else, so each correction is its own short swipe and the finger comes off between them:
 * the aim moves in a handful of steps a second instead of the loop's hundred and twenty-five, and it looks rougher.
 *
 * The native aim loop leaves each new finger position in a small mailbox; this service takes the latest one and turns it
 * into a swipe from where the finger was to where it should be. A position it is too slow to take is simply replaced by
 * the next one, exactly as a finger would be.
 */
class AimAccessibilityService : AccessibilityService() {

    private val handler = Handler(Looper.getMainLooper())
    private var lastSequence = 0L
    private var fingerX = 0f
    private var fingerY = 0f
    private var fingerDown = false

    /** Sends the aim's movement while the service is on. */
    private val pump = object : Runnable {
        override fun run() {
            sendLatestMove()
            handler.postDelayed(this, STEP_MS)
        }
    }

    override fun onServiceConnected() {
        super.onServiceConnected()
        instance = this
        NativeBridge.setAccessibilityAvailable(true)
        lastSequence = NativeBridge.aimFallbackSequence()
        handler.post(pump)
        Log.i(TAG, "Accessibility fallback connected")
    }

    override fun onUnbind(intent: android.content.Intent?): Boolean {
        stop()
        return super.onUnbind(intent)
    }

    override fun onDestroy() {
        stop()
        super.onDestroy()
    }

    override fun onAccessibilityEvent(event: AccessibilityEvent?) {
        // Nothing is read from the screen: the service exists only to send the aim's movement.
    }

    override fun onInterrupt() {
        stop()
    }

    private fun stop() {
        handler.removeCallbacks(pump)
        if (instance === this) {
            instance = null
        }
        NativeBridge.setAccessibilityAvailable(false)
        fingerDown = false
    }

    /** Turns the latest place the aim loop asked for into one gesture. */
    private fun sendLatestMove() {
        val sequence = NativeBridge.aimFallbackSequence()
        if (sequence == lastSequence) {
            return
        }
        lastSequence = sequence
        val action = NativeBridge.aimFallbackAction()
        val x = NativeBridge.aimFallbackX()
        val y = NativeBridge.aimFallbackY()
        when (action) {
            ACTION_DOWN -> {
                fingerX = x
                fingerY = y
                fingerDown = true
            }
            ACTION_MOVE -> {
                if (!fingerDown) {
                    fingerX = x
                    fingerY = y
                    fingerDown = true
                    return
                }
                if (Math.hypot((x - fingerX).toDouble(), (y - fingerY).toDouble()) < MIN_MOVE_PX) {
                    return   // too small to see: not worth a gesture
                }
                swipe(fingerX, fingerY, x, y)
                fingerX = x
                fingerY = y
            }
            ACTION_UP -> fingerDown = false
        }
    }

    /** One short swipe from where the finger is to where it should be. */
    private fun swipe(fromX: Float, fromY: Float, toX: Float, toY: Float) {
        val path = Path().apply {
            moveTo(fromX, fromY)
            lineTo(toX, toY)
        }
        val gesture = GestureDescription.Builder()
            .addStroke(GestureDescription.StrokeDescription(path, 0L, SWIPE_MS))
            .build()
        if (!dispatchGesture(gesture, null, null)) {
            Log.w(TAG, "The system would not take the aim's gesture")
        }
    }

    companion object {
        private const val TAG = "AimAccessibility"

        /** How often the mailbox is looked at, and so the most gestures a second this path can send. */
        private const val STEP_MS = 50L

        /** How long one correction takes on screen. */
        private const val SWIPE_MS = 40L

        /** A move smaller than this is not worth a whole gesture. */
        private const val MIN_MOVE_PX = 2.0f

        private const val ACTION_DOWN = 1
        private const val ACTION_MOVE = 2
        private const val ACTION_UP = 3

        @Volatile
        private var instance: AimAccessibilityService? = null

        /** True while the service is running, so the app knows the aim can move without the touch helper. */
        fun isConnected(): Boolean = instance != null

        /**
         * True when the player has switched the service on in the system's accessibility settings. It cannot be
         * switched on from inside the app: Android sends the player to that screen.
         */
        fun isEnabledInSettings(context: android.content.Context): Boolean {
            val enabled = Settings.Secure.getString(
                context.contentResolver,
                Settings.Secure.ENABLED_ACCESSIBILITY_SERVICES,
            ) ?: return false
            return enabled.split(':').any { it.equals("${context.packageName}/${AimAccessibilityService::class.java.name}", true) }
        }
    }
}
