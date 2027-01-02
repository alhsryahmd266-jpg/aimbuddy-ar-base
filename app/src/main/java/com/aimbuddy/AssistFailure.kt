package com.aimbuddy

/**
 * Why the last start failed, in words the screen can show.
 *
 * The native side names the step when a model will not load (see `NativeBridge.lastModelError`). This holds the other
 * kind of failure: an exception that ended the start before the model was touched - a library that would not load, a
 * model list that could not be read, a file that could not be opened. Without it the screen says only "it could not be
 * loaded", which cannot be acted on.
 */
object AssistFailure {
    @Volatile
    private var reason: String = ""

    fun record(text: String) {
        reason = text
    }

    fun clear() {
        reason = ""
    }

    fun text(): String = reason
}
