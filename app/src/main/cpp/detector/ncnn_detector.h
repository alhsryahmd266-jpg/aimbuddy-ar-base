#ifndef AIMBUDDY_DETECTOR_NCNN_DETECTOR_H
#define AIMBUDDY_DETECTOR_NCNN_DETECTOR_H

#include <ncnn/allocator.h>
#include <ncnn/net.h>

#include <chrono>
#include <functional>
#include <string>
#include <vector>

#include "detector.h"

namespace aimbuddy {

/**
 * Runs an NCNN export of a YOLO-style detector (a .param and a .bin file).
 *
 * Phones differ a lot, so the detector loads the model for both the CPU and (if present) the GPU and,
 * on the inference thread, times both and keeps the faster. The GPU is shared with the game, so it
 * must be clearly faster to be chosen, and it must give the CPU's answer to a test picture: a driver
 * that is fast and wrong is not used.
 */
/**
 * Why the detector runs on the backend it runs on: which one was tried and what happened to it. Written by the
 * detector, read by the screen when a start fails, so a GPU that cannot load says so instead of looking like a model
 * that will not load.
 */
inline std::string& detectorBackendNote() {
    static std::string note = "cpu";
    return note;
}

class NcnnDetector final : public Detector {
public:
    NcnnDetector() = default;
    ~NcnnDetector() override { unload(); }

    bool load(const ModelFiles& files, const ModelProfile& profile) override;
    void chooseBackend(const std::function<bool()>& shouldStop, bool mayUseGpu) override;
    bool detect(const RoiFrame& frame, DetectionBatch& batch) override;
    const char* backendName() const override { return usesGpu() ? "GPU (Vulkan)" : "CPU"; }
    bool usesGpu() const override { return backend_ == Backend::kVulkan; }

private:
    enum class Backend { kCpu, kVulkan };

    /// Releases the model and every buffer it holds.
    void unload();
    /// Switches to an already loaded backend. Returns false if that backend is not available.
    bool useBackend(Backend backend);
    bool loadNet(ncnn::Net& net, const char* paramPath, const char* binPath) const;
    bool runOnce(ncnn::Net& net, const ncnn::Mat& input, ncnn::Mat& output) const;
    bool probeOutput(ncnn::Net& net, const ModelProfile& declared);
    /**
     * Runs a model whose head is not YOLO's: every output tensor is taken, and the one the model's kind names reads
     * them. Returns false when the model's kind is not one this build decodes.
     */
    bool detectByKind(const ncnn::Mat& input, const RoiFrame& frame, std::chrono::steady_clock::time_point start,
                      DetectionBatch& batch);
    /// NanoDet-Plus's head: four strides of class scores and GFL box distributions.
    bool decodeNanodet(const std::vector<ncnn::Mat>& outputs, const RoiFrame& frame,
                       std::chrono::steady_clock::time_point start, DetectionBatch& batch) const;
    /// SCRFD's head: three strides of scores and boxes, read into boxes and put on the screen.
    bool decodeScrfd(const std::vector<ncnn::Mat>& outputs, const RoiFrame& frame,
                     std::chrono::steady_clock::time_point start, DetectionBatch& batch) const;
    float medianLatencyMs(ncnn::Net& net, const std::function<bool()>& shouldStop);
    /// Runs one picture through both networks and says whether the GPU gave the CPU's answer (see outputsAgree).
    bool gpuAnswersLikeCpu();

    ncnn::Net cpuNet_;
    ncnn::Net gpuNet_;
    ncnn::Net* active_ = nullptr;
    ncnn::UnlockedPoolAllocator inputPool_;  ///< Recycles the per-frame input image instead of reallocating it.

    bool gpuLoaded_ = false;
    Backend backend_ = Backend::kCpu;
    int inputIndex_ = 0;
    int outputIndex_ = 0;
    ModelKind kind_ = ModelKind::kYolo;   ///< Which head the loaded model writes.
    std::vector<int> outputIndexes_;      ///< Every output of a model that is not YOLO's.
    std::string paramPath_;
    std::string binPath_;
};

}  // namespace aimbuddy

#endif  // AIMBUDDY_DETECTOR_NCNN_DETECTOR_H
