package com.aimbuddy

import android.content.Context
import android.util.Log
import java.io.File

/**
 * The detection model that ships inside the app.
 *
 * The upstream app ships with no model and expects one to be downloaded or imported, which leaves a
 * fresh install with nothing to detect and a model whose classes mean whatever its description says
 * (and, with no description, the second class of a two class model is guessed to be a head). This
 * build is made for one model, the two class player detector: class 0 is an enemy, class 1 is a
 * teammate that must never be marked or aimed at. Shipping it with its description keeps that true
 * on a fresh install and after the settings are reset.
 */
object BundledModel {
    private const val TAG = "BundledModel"

    /** Id of the model that ships in the app; the same id is never added twice. */
    private const val ID = "bundled-codm"

    /** Files under assets/bundled that make up the model: the network and its description. */
    private const val ASSET_MODEL = "bundled/codm.tflite"
    private const val ASSET_PROFILE = "bundled/codm.json"

    /** The name the description is read from: `<name>.json` next to `<name>.tflite`. */
    private const val MODEL_FILE = "codm.tflite"
    private const val PROFILE_FILE = "codm.json"

    /**
     * Installs the bundled model if it is not on the phone yet, and makes it the one in use when no
     * other model is. Safe to call on every start: an installed model is left exactly as it is, so
     * an update of the app never overwrites a model the player chose or imported.
     */
    fun installIfMissing(context: Context) {
        try {
            val catalog = ModelCatalog(context)
            if (catalog.getInstalledModels().any { it.id == ID }) {
                return
            }
            val assets = context.assets
            val folder = File(File(context.filesDir, "models"), ID)
            if (!folder.exists() && !folder.mkdirs()) {
                Log.w(TAG, "The bundled model could not be unpacked: the folder could not be made")
                return
            }
            val model = File(folder, MODEL_FILE)
            val profile = File(folder, PROFILE_FILE)
            assets.open(ASSET_MODEL).use { input -> model.outputStream().use { output -> input.copyTo(output) } }
            assets.open(ASSET_PROFILE).use { input -> profile.outputStream().use { output -> input.copyTo(output) } }

            val hadModel = catalog.getActiveModel() != null
            catalog.addOrUpdateModel(
                InstalledModel(
                    id = ID,
                    title = "كول اوف ديوتي",
                    description = "موديل اللاعبين: العدو والزميل",
                    source = ModelSource.LOCAL,
                    files = ModelFiles.Tflite(model.absolutePath),
                    totalSizeBytes = model.length() + profile.length(),
                ),
                makeActive = !hadModel,
            )
            Log.i(TAG, "The bundled model was installed (${model.length()} bytes)")
        } catch (e: Exception) {
            Log.w(TAG, "The bundled model could not be installed", e)
        }
    }
}
