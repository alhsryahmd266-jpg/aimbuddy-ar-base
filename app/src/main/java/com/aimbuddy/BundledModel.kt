package com.aimbuddy

import android.content.Context
import android.util.Log
import java.io.File
import java.util.zip.ZipFile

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

    /** A shipped model as the models screen lists it, whether or not its files are on the phone yet. */
    data class ShippedInfo(val id: String, val title: String, val description: String, val sizeBytes: Long)

    /** What installing one shipped model ended with. */
    sealed class InstallResult {
        /** The model is on the phone and ready to use. */
        data object Installed : InstallResult()

        /** Not enough room: the model needs [requiredBytes] and the phone has [availableBytes] free. */
        data class NotEnoughRoom(val requiredBytes: Long, val availableBytes: Long) : InstallResult()

        /** A file could not be read or written; [reason] is for the log, not for the screen. */
        data class Failed(val reason: String) : InstallResult()
    }

    /**
     * Every model that ships inside the app, with the room it needs, and nothing unpacked to find that out: the sizes
     * come from the APK's own index. The files are copied only when the player picks a model, in [install].
     */
    fun shippedInfo(context: Context): List<ShippedInfo> = shipped.map { model ->
        ShippedInfo(model.id, model.title, model.description, sizeOf(context, model))
    }

    /** The room one shipped model takes once unpacked: its files, as the APK itself lists them. */
    private fun sizeOf(context: Context, model: Shipped): Long {
        val names = listOf(model.profile, model.param, model.weights)
        return try {
            ZipFile(context.applicationInfo.sourceDir).use { zip ->
                names.sumOf { name -> zip.getEntry("assets/$name")?.size ?: 0L }
            }
        } catch (e: Exception) {
            Log.w(TAG, "Could not read the size of ${model.id}: ${e.message}")
            0L
        }
    }

    /**
     * Copies one shipped model onto the phone, and only that one, a buffer at a time, telling [onProgress] how much of
     * [total] has been written. A model that is already there is left alone, so a model he chose is never overwritten
     * and one he deleted stays deleted.
     */
    fun install(context: Context, id: String, onProgress: (done: Long, total: Long) -> Unit): InstallResult {
        val model = shipped.firstOrNull { it.id == id } ?: return InstallResult.Failed("no shipped model called $id")
        val catalog = ModelCatalog(context)
        if (catalog.getInstalledModels().any { it.id == id }) {
            return InstallResult.Installed
        }
        val total = sizeOf(context, model)
        val free = context.filesDir.usableSpace
        // Room is checked before anything is written, so a model that cannot fit is never left half on the phone.
        if (total > 0 && free < total) {
            return InstallResult.NotEnoughRoom(total, free)
        }
        val folder = File(File(context.filesDir, "models"), id)
        if (!folder.exists() && !folder.mkdirs()) {
            return InstallResult.Failed("the folder for $id could not be made")
        }
        var written = 0L
        val assets = context.assets
        fun copyFile(from: String, to: File): Boolean = try {
            assets.open(from).use { input ->
                to.outputStream().use { output ->
                    val buffer = ByteArray(COPY_BUFFER_BYTES)
                    while (true) {
                        val read = input.read(buffer)
                        if (read <= 0) {
                            break
                        }
                        output.write(buffer, 0, read)
                        written += read
                        onProgress(written, total)
                    }
                }
            }
            true
        } catch (e: Exception) {
            Log.w(TAG, "Could not unpack $from: ${e.message}")
            false
        }
        val param = File(folder, File(model.param).name)
        val weights = File(folder, File(model.weights).name)
        val profile = File(folder, File(model.profile).name)
        // A model whose files are not in this build is not half installed.
        if (!copyFile(model.param, param) || !copyFile(model.weights, weights) || !copyFile(model.profile, profile)) {
            folder.deleteRecursively()
            return InstallResult.Failed("the files of $id are not in this build")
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
            // Picking a model is picking the one to use.
            makeActive = true,
        )
        Log.i(TAG, "Shipped model ${model.id} installed ($written bytes)")
        return InstallResult.Installed
    }

    /**
     * Puts back the model in use when its files are gone, and nothing else: a start after a cleanup still has
     * something to load, and the other fourteen are not copied for him to choose from.
     */
    fun installActiveIfMissing(context: Context) {
        try {
            val active = ModelCatalog(context).getActiveModel() ?: return
            if (File(active.files.modelPath).isFile) {
                return
            }
            install(context, active.id) { _, _ -> }
        } catch (e: Exception) {
            Log.w(TAG, "The model in use could not be put back", e)
        }
    }

    /** The buffer a model is unpacked through: large enough not to matter, small enough for a phone. */
    private const val COPY_BUFFER_BYTES = 256 * 1024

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
