package com.aimbuddy

import android.content.Context
import android.content.Intent

/**
 * Takes the player from the floating bar down to the phone's own home screen.
 *
 * The intent is the launcher's own home action: ACTION_MAIN with CATEGORY_HOME, no component and no package, so it can
 * only ever land on whatever the phone uses as its home screen. Nothing is stopped and nothing of ours is opened: the
 * assist keeps running, the overlay and the bar stay where they are, and the game is still under them when he comes
 * back to it.
 */
object HomeDrop {

    /** Sends the home action. Returns false when the phone has nothing that answers it. */
    fun go(context: Context): Boolean {
        val home = Intent(Intent.ACTION_MAIN)
            .addCategory(Intent.CATEGORY_HOME)
            .setFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        return runCatching {
            context.startActivity(home)
            true
        }.getOrDefault(false)
    }
}
