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
        // The person-only model first: one class, and that class is a person, so it can never call a teammate or an
        // object an enemy. Trained on CrowdHuman, which is full of overlapping, partly hidden people.
        Shipped(
            id = "bundled-ch-320",
            title = "صيني سريع",
            description = "YOLOv8n على CrowdHuman، 320: صنف واحد فقط، شخص (بلا أصناف أخرى)",
            param = "ch320_ch.param",
            weights = "ch320_ch.bin",
            profile = "ch320_ch.json",
            makeDefault = false,
        ),
        Shipped(
            id = "bundled-ch-640",
            title = "صيني تقيل",
            description = "YOLOv8n على CrowdHuman، 640: صنف واحد فقط، شخص (بلا أصناف أخرى)",
            param = "ch640_ch.param",
            weights = "ch640_ch.bin",
            profile = "ch640_ch.json",
            makeDefault = false,
        ),
        Shipped(
            id = "bundled-n8-320",
            title = "٨ أمريكي سريع",
            description = "YOLOv8n على COCO (80 صنف)، 320: الشخص فقط هدف",
            param = "n8_320.param",
            weights = "n8_320.bin",
            profile = "n8_320.json",
            makeDefault = false,
        ),
        Shipped(
            id = "bundled-n8-640",
            title = "٨ أمريكي تقيل",
            description = "YOLOv8n على COCO (80 صنف)، 640: الشخص فقط هدف",
            param = "n8_640.param",
            weights = "n8_640.bin",
            profile = "n8_640.json",
            makeDefault = false,
        ),
        Shipped(
            id = "bundled-n11-320",
            title = "١١ أمريكي سريع",
            description = "YOLO11n على COCO (80 صنف)، 320: الشخص فقط هدف",
            param = "n11_320.param",
            weights = "n11_320.bin",
            profile = "n11_320.json",
            makeDefault = true,
        ),
        Shipped(
            id = "bundled-n11-640",
            title = "١١ أمريكي تقيل",
            description = "YOLO11n على COCO (80 صنف)، 640: الشخص فقط هدف",
            param = "n11_640.param",
            weights = "n11_640.bin",
            profile = "n11_640.json",
            makeDefault = false,
        ),
        Shipped(
            id = "bundled-n26-320",
            title = "٢٦ أمريكي سريع",
            description = "YOLO26n على COCO (80 صنف)، 320: الشخص فقط هدف",
            param = "n26_320.param",
            weights = "n26_320.bin",
            profile = "n26_320.json",
            makeDefault = false,
        ),
        Shipped(
            id = "bundled-n26-640",
            title = "٢٦ أمريكي تقيل",
            description = "YOLO26n على COCO (80 صنف)، 640: الشخص فقط هدف",
            param = "n26_640.param",
            weights = "n26_640.bin",
            profile = "n26_640.json",
            makeDefault = false,
        ),
        // NanoDet-Plus: its own head (per-level GFL distributions), read by core/nanodet_decode.h. Chinese.
        Shipped(
            id = "bundled-nanodet-320",
            title = "نانو صيني سريع",
            description = "NanoDet-Plus على COCO، 320: الشخص فقط هدف",
            param = "nanodet_320.param",
            weights = "nanodet_320.bin",
            profile = "nanodet_320.json",
            makeDefault = false,
        ),
        Shipped(
            id = "bundled-nanodet-416",
            title = "نانو صيني تقيل",
            description = "NanoDet-Plus على COCO، 416: الشخص فقط هدف",
            param = "nanodet_416.param",
            weights = "nanodet_416.bin",
            profile = "nanodet_416.json",
            makeDefault = false,
        ),
        // deepghs YOLO11n head detector, 320. Chosen by measuring on his own frames: it found the enemy in every
        // frame that had one and stayed silent on his menus, where the previous head model boxed background at 0.745.
        // Same speed as the others at this size, 19.3 ms on one thread.
        Shipped(
            id = "bundled-head-320",
            title = "رأس ١",
            description = "كاشف رؤوس YOLO11n، 320: الصنف الوحيد هو الرأس كامل",
            param = "head_320.param",
            weights = "head_320.bin",
            profile = "head_320.json",
            makeDefault = false,
        ),
        // YOLO26n at 320, a whole-body detector rather than a head one: it found 27 of 30 soldiers on his frames at
        // 14.9 ms, against 28 at 18.3 for the head model above. Ahmed's call, and its licence is AGPL-3.0.
        Shipped(
            id = "bundled-yolo26-320",
            title = "رأس دقيق وسريع",
            description = "YOLO26n على COCO، 320: الشخص كامل هدف، أسرع من رأس ١",
            param = "head26_320.param",
            weights = "head26_320.bin",
            profile = "head26_320.json",
            makeDefault = false,
        ),
        // The same head detector exported again at 192, so the list carries a faster sibling rather than a replacement:
        // 6.8 ms a frame against 18.3 at 320 on one thread here. Finds most of the same heads, misses the small ones.
        Shipped(
            id = "bundled-head-192",
            title = "رأس ٢",
            description = "نفس كاشف الرؤوس YOLO11n، 192: أسرع، يفوّت الرؤوس الصغيرة",
            param = "head_192.param",
            weights = "head_192.bin",
            profile = "head_192.json",
            makeDefault = false,
        ),
        // wesjos YOLO26n on CrowdHuman, head and full body, at 320: the most accurate of the head detectors measured
        // on his thirty frames, 29 of 30 with one box on a parachute canopy, at 19.5 ms. Its classes are head at 0 and
        // person at 1, so class 0, the one this app aims at, is the head. Licence AGPL-3.0, which he accepted.
        Shipped(
            id = "bundled-headex-320",
            title = "رأس مهم جدا",
            description = "YOLO26n على CrowdHuman (رأس وجسم كامل)، 320: الأدق على إطارات اللعب، الصنف ٠ هو الرأس",
            param = "headex_320.param",
            weights = "headex_320.bin",
            profile = "headex_320.json",
            makeDefault = false,
        ),
        // YOLO26n-pose at 320, a test model: it finds the whole body and seventeen keypoints. Its output carries the
        // keypoints after the class score, which this app does not read yet, so it is here to be tried and measured,
        // not to aim with. Named «اختباري» because that is what it is.
        Shipped(
            id = "bundled-test-pose-320",
            title = "اختباري",
            description = "YOLO26n-pose على 320: الجسم كامل و١٧ نقطة، للاختبار",
            param = "pose_320.param",
            weights = "pose_320.bin",
            profile = "pose_320.json",
            makeDefault = false,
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
