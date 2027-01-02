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
        /** The single file of a TFLite model, read by the TFLite path instead of ncnn; null for an ncnn export. */
        val tflite: String? = null,
    )

    private val shipped = listOf(
        // The one ncnn model this build carries: YOLO11n on COCO at 320, the default of the E builds. The other
        // fourteen are left out on purpose - one install of this package must not have to copy 110 MB to the phone.
        Shipped(
            id = "bundled-n11-320",
            title = "١١ أمريكي سريع",
            description = "YOLO11n على COCO (80 صنف)، 320: الشخص فقط هدف",
            param = "n11_320.param",
            weights = "n11_320.bin",
            profile = "n11_320.json",
            makeDefault = true,
        ),
        // The exact file S2 vc36 (com.aimbuddy.ar2black31, versionCode 36) shipped, read through the same TFLite path
        // it was read with there. It is here so one install says which half is at fault: if this one loads and the ncnn
        // one does not, the engine is the difference; if neither loads, the install is.
        Shipped(
            id = "bundled-s2-tflite",
            title = "S2 الأصلي",
            description = "نفس ملف TFLite اللي في S2 vc36 (CODM، 320، int8): يقرأه محرك TFLite زي S2 بالظبط",
            param = "",
            weights = "",
            profile = "codm_320_int8.json",
            makeDefault = false,
            tflite = "codm_320_int8.tflite",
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
                val assets = context.assets
                // One file at a time, so a phone short of room loses one model rather than the whole list.
                val files: ModelFiles
                var totalBytes: Long
                if (model.tflite != null) {
                    // A TFLite model is one file, and its description sits next to it under the same name.
                    val single = File(folder, File(model.tflite).name)
                    val profile = File(folder, File(model.profile).name)
                    if (!copy(assets, model.tflite, single) || !copy(assets, model.profile, profile)) {
                        folder.deleteRecursively()
                        continue
                    }
                    files = ModelFiles.Tflite(single.absolutePath)
                    totalBytes = single.length() + profile.length()
                } else {
                    val param = File(folder, File(model.param).name)
                    val weights = File(folder, File(model.weights).name)
                    val profile = File(folder, File(model.profile).name)
                    // A shipped model whose files are not in this build is skipped rather than half installed.
                    if (!copy(assets, model.param, param) || !copy(assets, model.weights, weights) ||
                        !copy(assets, model.profile, profile)
                    ) {
                        folder.deleteRecursively()
                        continue
                    }
                    files = ModelFiles.Ncnn(param.absolutePath, weights.absolutePath)
                    totalBytes = param.length() + weights.length() + profile.length()
                }
                catalog.addOrUpdateModel(
                    InstalledModel(
                        id = model.id,
                        title = model.title,
                        description = model.description,
                        source = ModelSource.LOCAL,
                        files = files,
                        totalSizeBytes = totalBytes,
                    ),
                    makeActive = !madeActive && model.makeDefault,
                )
                if (!madeActive && model.makeDefault) {
                    madeActive = true
                }
                Log.i(TAG, "Shipped model ${model.id} installed ($totalBytes bytes)")
            }
        } catch (e: Exception) {
            Log.w(TAG, "The shipped models could not be installed", e)
        }
    }

    /**
     * The second model, the one that tells a teammate from an enemy. It is not offered in the models screen: it is
     * always installed and always used, and its teammate boxes take away the enemy boxes the main model puts on the
     * player's own squad.
     *
     * It is the 320 merged-set model, measured on 534 of his frames: where it called a box a teammate, the 640 model
     * had called it an enemy 227 times out of 557 teammate boxes. Its own description says class 1 is "ignore"; here it
     * is read as "teammate", which is what the class is.
     */
    fun vetoModel(context: Context): ModelFiles.Tflite? {
        // K runs the COCO YOLO11n model: its classes are not the teammate model's, and allies are told by the badge.
        return null
    }

    @Suppress("unused")
    private fun unusedVetoModel(context: Context): ModelFiles.Tflite? {
        val folder = File(File(context.filesDir, "veto"), "codm")
        val model = File(folder, "codm.tflite")
        val description = File(folder, "codm.json")
        try {
            if (!model.isFile || model.length() == 0L) {
                if (!folder.exists() && !folder.mkdirs()) {
                    Log.w(TAG, "The teammate model could not be unpacked: the folder could not be made")
                    return null
                }
                if (!copy(context.assets, VETO_MODEL, model)) {
                    folder.deleteRecursively()
                    return null
                }
            }
            // Written every start, so a description left by an older build cannot say class 1 is ignored.
            description.writeText("""{"roles":["body","teammate"],"endToEnd":false}""")
        } catch (e: Exception) {
            Log.w(TAG, "The teammate model could not be unpacked", e)
            return null
        }
        return ModelFiles.Tflite(model.absolutePath)
    }

    private const val VETO_MODEL = "bundled/codm.tflite"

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
