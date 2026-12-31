package com.aimbuddy

import android.content.Context
import android.util.Log
import java.io.File

/**
 * The detection models that ship inside the app.
 *
 * The upstream app ships with no model and expects one to be downloaded or imported, which leaves a
 * fresh install with nothing to detect and a model whose classes mean whatever its description says
 * (and, with no description, the second class of a two class model is guessed to be a head). This
 * build is made for one detector: class 0 is an enemy, class 1 is a teammate that must never be
 * marked or aimed at.
 *
 * Two copies of it ship, and he picks between them in the Models screen:
 *  - the float one, which is what he had before, and
 *  - the int8 one, which is the same network with quantised weights: measured on his own 509 frames
 *    it was 1.64x faster (61.4 ms to 37.4 ms) but found 7.6 points fewer of his enemies and missed
 *    more than twice as many distant ones, so it is there to try, not to be the default.
 */
object BundledModel {
    private const val TAG = "BundledModel"

    /** One shipped model: its id, the words for it, and the files under assets/bundled. */
    private class Shipped(
        val id: String,
        val title: String,
        val description: String,
        val param: String,
        val weights: String,
        val profile: String,
        val makeDefault: Boolean,
    )

    private val shipped = listOf(
        Shipped(
            id = "bundled-codm-int8",
            title = "كول اوف ديوتي — سريع",
            description = "موديل اللاعبين: العدو والزميل (R-neg، 640، int8)",
            param = "bundled/rneg-int8.param",
            weights = "bundled/rneg-int8.bin",
            profile = "bundled/rneg.json",
            makeDefault = false,
        ),
        Shipped(
            id = "bundled-codm",
            title = "كول اوف ديوتي — دقيق",
            description = "موديل اللاعبين: العدو والزميل (R-neg، 640، float)",
            param = "bundled/rneg.param",
            weights = "bundled/rneg.bin",
            profile = "bundled/rneg.json",
            makeDefault = true,
        ),
    )

    /**
     * Installs any shipped model that is not on the phone yet. Safe to call on every start: a model
     * that is already there is left alone, so an update of the app never overwrites a model he chose
     * or imported, and one he deleted stays deleted until the app is reinstalled.
     */
    fun installIfMissing(context: Context) {
        try {
            val catalog = ModelCatalog(context)
            val installed = catalog.getInstalledModels().map { it.id }.toSet()
            var madeActive = catalog.getActiveModel() != null
            for (model in shipped) {
                if (model.id in installed) {
                    continue
                }
                val folder = File(File(context.filesDir, "models"), model.id)
                if (!folder.exists() && !folder.mkdirs()) {
                    Log.w(TAG, "The shipped model could not be unpacked: the folder could not be made")
                    continue
                }
                val param = File(folder, File(model.param).name)
                val weights = File(folder, File(model.weights).name)
                val profile = File(folder, File(model.profile).name)
                val assets = context.assets
                // A shipped model whose files are not in this build is skipped rather than half installed.
                if (!copy(assets, model.param, param) || !copy(assets, model.weights, weights) ||
                    !copy(assets, model.profile, profile)
                ) {
                    folder.deleteRecursively()
                    continue
                }
                catalog.addOrUpdateModel(
                    InstalledModel(
                        id = model.id,
                        title = model.title,
                        description = model.description,
                        source = ModelSource.LOCAL,
                        files = ModelFiles.Ncnn(param.absolutePath, weights.absolutePath),
                        totalSizeBytes = param.length() + weights.length() + profile.length(),
                    ),
                    makeActive = !madeActive && model.makeDefault,
                )
                if (!madeActive && model.makeDefault) {
                    madeActive = true
                }
                Log.i(TAG, "Shipped model ${model.id} installed (${param.length() + weights.length()} bytes)")
            }
        } catch (e: Exception) {
            Log.w(TAG, "The shipped models could not be installed", e)
        }
    }

    private fun copy(assets: android.content.res.AssetManager, from: String, to: File): Boolean {
        return try {
            assets.open(from).use { input -> to.outputStream().use { output -> input.copyTo(output) } }
            true
        } catch (e: Exception) {
            Log.w(TAG, "Missing asset $from")
            false
        }
    }
}
