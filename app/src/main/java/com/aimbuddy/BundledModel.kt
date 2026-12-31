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

    /**
     * Files under assets/bundled that make up the model: an NCNN export, the network in `.param`
     * and its weights in `.bin`, with the description beside them.
     */
    private const val ASSET_PARAM = "bundled/rneg.param"
    private const val ASSET_WEIGHTS = "bundled/rneg.bin"
    private const val ASSET_PROFILE = "bundled/rneg.json"

    /** The description is read from `<name>.json` next to the `.param`. */
    private const val PARAM_FILE = "rneg.param"
    private const val WEIGHTS_FILE = "rneg.bin"
    private const val PROFILE_FILE = "rneg.json"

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
            val param = File(folder, PARAM_FILE)
            val weights = File(folder, WEIGHTS_FILE)
            val profile = File(folder, PROFILE_FILE)
            assets.open(ASSET_PARAM).use { input -> param.outputStream().use { output -> input.copyTo(output) } }
            assets.open(ASSET_WEIGHTS).use { input -> weights.outputStream().use { output -> input.copyTo(output) } }
            assets.open(ASSET_PROFILE).use { input -> profile.outputStream().use { output -> input.copyTo(output) } }

            val hadModel = catalog.getActiveModel() != null
            catalog.addOrUpdateModel(
                InstalledModel(
                    id = ID,
                    title = "كول اوف ديوتي",
                    description = "موديل اللاعبين: العدو والزميل (R-neg، 640)",
                    source = ModelSource.LOCAL,
                    files = ModelFiles.Ncnn(param.absolutePath, weights.absolutePath),
                    totalSizeBytes = param.length() + weights.length() + profile.length(),
                ),
                makeActive = !hadModel,
            )
            Log.i(TAG, "The bundled model was installed (${param.length() + weights.length()} bytes)")
        } catch (e: Exception) {
            Log.w(TAG, "The bundled model could not be installed", e)
        }
    }
}
