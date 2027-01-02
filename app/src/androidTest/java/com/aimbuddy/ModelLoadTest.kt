package com.aimbuddy

import android.util.Log
import androidx.test.platform.app.InstrumentationRegistry
import org.junit.Test
import java.io.File

/**
 * Loads every model that ships inside the app, the way the assist loads one when it starts, and writes what happened.
 *
 * This exists because a phone reported "the detection model could not be loaded" for every model and the screen could
 * not say why. It runs on an emulator, where the log is reachable, so the failing step names itself.
 */
class ModelLoadTest {

    private val models = listOf(
        "ch320_ch", "n8_320", "n11_320", "n26_320", "nanodet_320",
        "head_320", "head26_320", "head_192", "headex_320",
    )

    @Test
    fun everyBundledModelLoads() {
        val context = InstrumentationRegistry.getInstrumentation().targetContext
        val report = File(context.filesDir, "load-report.txt")
        report.printWriter().use { out ->
            out.println("filesDir=${context.filesDir} free=${context.filesDir.usableSpace}")
            for (name in models) {
                val param = File(context.filesDir, "$name.param")
                val bin = File(context.filesDir, "$name.bin")
                val json = File(context.filesDir, "$name.json")
                val copied = copyAsset(context, "$name.param", param) &&
                    copyAsset(context, "$name.bin", bin) &&
                    copyAsset(context, "$name.json", json)
                if (!copied) {
                    out.println("$name COPY-FAILED param=${param.length()} bin=${bin.length()}")
                    continue
                }
                val spec = ModelProfileSpec.readFor(param.path)
                val ok = try {
                    NativeBridge.loadModel(ModelFiles.Ncnn(param.path, bin.path), spec)
                } catch (e: Throwable) {
                    out.println("$name THREW ${e.javaClass.name}: ${e.message}")
                    continue
                }
                val line = "$name ok=$ok param=${param.length()} bin=${bin.length()} " +
                    "inputSize=${spec.inputSize} roles=${spec.roles} err=${NativeBridge.lastModelError()}"
                out.println(line)
                Log.i("ModelLoadTest", line)
            }
        }
        Log.i("ModelLoadTest", "report written to ${report.path}")
    }

    private fun copyAsset(
        context: android.content.Context,
        from: String,
        to: File,
    ): Boolean = try {
        context.assets.open(from).use { input -> to.outputStream().use { output -> input.copyTo(output) } }
        true
    } catch (e: Exception) {
        Log.w("ModelLoadTest", "could not copy $from: ${e.message}")
        false
    }
}
