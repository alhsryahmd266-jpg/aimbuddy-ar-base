#include "ncnn_detector.h"

#include <ncnn/gpu.h>

#include <chrono>
#include <cstdio>
#include <iterator>
#include <vector>

#include "../core/output_agreement.h"
#include "../core/nanodet_decode.h"
#include "../core/scrfd_decode.h"
#include "../settings.h"
#include "../utils/logger.h"
#include "backend_timing.h"

namespace aimbuddy {

namespace {

/// Network input sizes tried, in order, when the model description does not state one.
constexpr int kProbeInputSizes[] = {256, 320, 384, 416, 512, 640};

/// What ncnn's GpuInfo::type() says of a Vulkan device that is the CPU in disguise (SwiftShader on an
/// emulator). It cannot beat the CPU path, and loading the network onto it takes about a minute.
constexpr int kGpuTypeCpu = 3;

/// Grey level of the synthetic image used to probe and time the network.
constexpr float kProbeGrey = 0.45f;

/// Options that suit both backends: low memory, half precision where the hardware allows it.
std::string& detectorBackendNote() {
    static std::string note = "cpu";
    return note;
}

void applyCommonOptions(ncnn::Option& opt) {
    opt.lightmode = true;
    opt.use_packing_layout = true;
    opt.use_fp16_packed = true;
    opt.use_fp16_storage = true;
    opt.use_fp16_arithmetic = true;
    opt.use_sgemm_convolution = true;
    opt.use_winograd_convolution = true;
    opt.openmp_blocktime = kSpinWaitMs;
    opt.flush_denormals = 3;  // tiny float values are flushed to zero, which is faster on ARM
}

/// A flat grey image of the given size, used to probe and time the network.
ncnn::Mat makeProbeImage(int size) {
    ncnn::Mat image(size, size, 3);
    image.fill(kProbeGrey);
    return image;
}

/// Pointer to the first value of a detection tensor, whether ncnn stored it as 2D or as one channel.
const float* tensorData(const ncnn::Mat& tensor) {
    return tensor.dims == 3 ? static_cast<const float*>(tensor.channel(0).data)
                            : static_cast<const float*>(tensor.data);
}

/**
 * Loads the weights from `binPath` and says whether they are the network's: ncnn reads as many bytes as the network
 * needs and stops, so the weights of another network that are at least as large load without complaint and give
 * garbage. The weights written for a network fill their file exactly.
 */
bool loadWeightsWhole(ncnn::Net& net, const char* binPath) {
    FILE* file = std::fopen(binPath, "rb");
    if (file == nullptr) {
        return false;
    }
    const bool loaded = net.load_model(file) == 0;
    const long used = std::ftell(file);
    const bool atEnd = std::fseek(file, 0, SEEK_END) == 0 && std::ftell(file) == used;
    std::fclose(file);
    if (loaded && !atEnd) {
        LOGE("The weights file %s is not the network's: %ld bytes of it were used", binPath, used);
    }
    return loaded && atEnd;
}

}  // namespace

bool NcnnDetector::loadNet(ncnn::Net& net, const char* paramPath, const char* binPath) const {
    if (paramPath == nullptr || binPath == nullptr || paramPath[0] == '\0' || binPath[0] == '\0') {
        LOGE("There are no model files to read");
        return false;
    }
    if (net.load_param(paramPath) != 0 || !loadWeightsWhole(net, binPath)) {
        LOGE("Could not read the model files %s and %s", paramPath, binPath);
        net.clear();
        return false;
    }
    return true;
}

bool NcnnDetector::runOnce(ncnn::Net& net, const ncnn::Mat& input, ncnn::Mat& output) const {
    ncnn::Extractor extractor = net.create_extractor();
    return extractor.input(inputIndex_, input) == 0 && extractor.extract(outputIndex_, output) == 0;
}

bool NcnnDetector::probeOutput(ncnn::Net& net, const ModelProfile& declared) {
    std::vector<int> sizes;
    if (declared.inputSize > 0) {
        sizes.push_back(declared.inputSize);
    } else {
        sizes.assign(std::begin(kProbeInputSizes), std::end(kProbeInputSizes));
    }

    // A model exported with a fixed shape only accepts its own input size, so the first size that
    // runs is the right one. A fully convolutional model accepts any size and gets the first.
    for (const int size : sizes) {
        ncnn::Mat output;
        if (!runOnce(net, makeProbeImage(size), output) || output.empty() || output.c != 1 ||
            output.elempack != 1 || output.elemsize != sizeof(float)) {
            continue;
        }
        if (learnOutput(tensorData(output), output.h, output.w, size, declared)) {
            return true;
        }
    }
    LOGE("The model did not produce a readable detection tensor");
    return false;
}

bool NcnnDetector::load(const ModelFiles& files, const ModelProfile& profile) {
    unload();
    paramPath_ = files.modelPath;
    binPath_ = files.weightsPath;

    applyCommonOptions(cpuNet_.opt);
    cpuNet_.opt.use_vulkan_compute = false;
    cpuNet_.opt.num_threads = fastCoreThreadCount();
    if (!loadNet(cpuNet_, paramPath_.c_str(), binPath_.c_str()) || cpuNet_.input_indexes().empty() ||
        cpuNet_.output_indexes().empty()) {
        unload();
        return false;
    }
    inputIndex_ = cpuNet_.input_indexes()[0];
    outputIndex_ = cpuNet_.output_indexes()[0];

    kind_ = profile.kind;
    if (kind_ != ModelKind::kYolo) {
        // A head that is not YOLO's writes a score tensor and a box tensor for each stride, so there is no single
        // tensor to probe. The description states the input size, and every output is kept for its decoder.
        outputIndexes_ = cpuNet_.output_indexes();
        inputSize_ = profile.inputSize > 0 ? profile.inputSize : 320;
        LOGI("Loaded a %s model with %zu outputs at %d px", kindName(kind_), outputIndexes_.size(), inputSize_);
        return true;
    }
    outputIndexes_.clear();

    if (!probeOutput(cpuNet_, profile)) {
        unload();
        return false;
    }

    active_ = &cpuNet_;
    backend_ = Backend::kCpu;
    loaded_ = true;
    return true;
}

void NcnnDetector::unload() {
    cpuNet_.clear();
    gpuNet_.clear();
    inputPool_.clear();
    active_ = nullptr;
    loaded_ = false;
    gpuLoaded_ = false;
    backend_ = Backend::kCpu;
}

float NcnnDetector::medianLatencyMs(ncnn::Net& net, const std::function<bool()>& shouldStop) {
    const ncnn::Mat probe = makeProbeImage(inputSize_);
    ncnn::Mat output;
    return medianRunMs([&] { return runOnce(net, probe, output); }, shouldStop);
}

bool NcnnDetector::useBackend(Backend backend) {
    if (!loaded_) {
        return false;
    }
    if (backend == Backend::kVulkan) {
        if (!gpuLoaded_) {
            return false;
        }
        active_ = &gpuNet_;
    } else {
        active_ = &cpuNet_;
    }
    backend_ = backend;
    return true;
}

void NcnnDetector::chooseBackend(const std::function<bool()>& shouldStop, bool mayUseGpu) {
    if (!loaded_) {
        return;
    }
    // Bind this thread and ncnn's CPU workers to the fast cores; the little cores stay free for the game and system.
    pinToFastCores();

    // A stop leaves the CPU net that load() set up as the backend, and nothing will run on it anyway.
    const float cpuMs = medianLatencyMs(cpuNet_, shouldStop);
    if (shouldStop()) {
        return;
    }
    float gpuMs = -1.0f;
    if (mayUseGpu && ncnn::get_gpu_count() > 0 && ncnn::get_gpu_info().type() != kGpuTypeCpu && !gpuLoaded_) {
        applyCommonOptions(gpuNet_.opt);
        gpuNet_.opt.use_vulkan_compute = true;
        gpuNet_.set_vulkan_device(ncnn::get_default_gpu_index());
        gpuLoaded_ = loadNet(gpuNet_, paramPath_.c_str(), binPath_.c_str());
        if (!gpuLoaded_) {
            gpuNet_.clear();
            // The model runs on the cpu: the GPU was tried and could not take it, and that is what the screen says.
            aimbuddy::detectorBackendNote() = "vulkan could not load the model, running on the cpu";
        } else {
            aimbuddy::detectorBackendNote() = "vulkan";
        }
    }
    if (shouldStop()) {
        return;
    }
    if (gpuLoaded_) {
        gpuMs = medianLatencyMs(gpuNet_, shouldStop);
        // A stop cuts the timing short, which is no failure: the GPU net, slow to load on some phones, stays loaded.
        if (gpuMs < 0.0f && !shouldStop()) {
            gpuNet_.clear();
            gpuLoaded_ = false;
        }
    }
    if (shouldStop()) {
        return;
    }

    bool useGpu = gpuLoaded_ && gpuIsFastEnough(cpuMs, gpuMs);
    if (useGpu && !gpuAnswersLikeCpu()) {
        // Fast and wrong is no use: the detector would see nobody, with nothing to say why.
        useGpu = false;
        gpuNet_.clear();
        gpuLoaded_ = false;
        aimbuddy::detectorBackendNote() = "vulkan read the model differently, running on the cpu";
    }
    if (!useGpu && gpuLoaded_) {
        aimbuddy::detectorBackendNote() = "vulkan was slower than the cpu";
    }
    useBackend(useGpu ? Backend::kVulkan : Backend::kCpu);
    LOGI("Backend: %s (CPU %.1f ms with %d threads, GPU %.1f ms)", backendName(), cpuMs,
         cpuNet_.opt.num_threads, gpuMs);
}

bool NcnnDetector::gpuAnswersLikeCpu() {
    ncnn::Mat input(inputSize_, inputSize_, 3);
    for (int channel = 0; channel < 3; ++channel) {
        float* plane = input.channel(channel);
        for (int y = 0; y < inputSize_; ++y) {
            for (int x = 0; x < inputSize_; ++x) {
                plane[y * inputSize_ + x] = agreementPictureValue(x, y, channel);
            }
        }
    }
    ncnn::Mat cpuOutput;
    ncnn::Mat gpuOutput;
    if (!runOnce(cpuNet_, input, cpuOutput) || !runOnce(gpuNet_, input, gpuOutput)) {
        LOGW("The picture that checks the GPU against the CPU could not be run on both: the CPU is used");
        return false;
    }
    // The CPU's answer was held to this shape when the model was loaded (probeOutput); the GPU's has to match it.
    if (cpuOutput.empty() || gpuOutput.empty() || gpuOutput.c != 1 || gpuOutput.elempack != 1 ||
        gpuOutput.elemsize != sizeof(float) || gpuOutput.w != cpuOutput.w || gpuOutput.h != cpuOutput.h) {
        LOGW("The GPU's answer has another shape than the CPU's: the CPU is used");
        return false;
    }
    float error = 0.0f;
    const bool agree = outputsAgree(tensorData(cpuOutput), tensorData(gpuOutput), cpuOutput.w * cpuOutput.h, &error);
    LOGI("The GPU's answer %s the CPU's (largest difference %.1f%% of the range)", agree ? "matches" : "does not match",
         100.0f * error);
    return agree;
}

bool NcnnDetector::detect(const RoiFrame& frame, DetectionBatch& batch) {
    if (!loaded_ || active_ == nullptr) {
        return false;
    }
    const int side = frame.roi.side;
    if (side <= 0 || frame.rgba.size() < static_cast<size_t>(side) * static_cast<size_t>(side) * 4) {
        return false;
    }
    const auto start = std::chrono::steady_clock::now();

    // One pass converts RGBA to RGB and resizes the region to the network input size.
    ncnn::Mat input = ncnn::Mat::from_pixels_resize(frame.rgba.data(), ncnn::Mat::PIXEL_RGBA2RGB, side, side,
                                                    side * 4, inputSize_, inputSize_, &inputPool_);
    static const float kMean[3] = {0.0f, 0.0f, 0.0f};
    static const float kScale[3] = {1.0f / 255.0f, 1.0f / 255.0f, 1.0f / 255.0f};
    input.substract_mean_normalize(kMean, kScale);

    if (kind_ != ModelKind::kYolo) {
        return detectByKind(input, frame, start, batch);
    }

    ncnn::Mat output;
    if (!runOnce(*active_, input, output) || output.empty() || output.elempack != 1 ||
        output.elemsize != sizeof(float)) {
        return false;
    }

    decodeOutput(tensorData(output), output.h, output.w, frame, start, batch);
    return true;
}

bool NcnnDetector::detectByKind(const ncnn::Mat& input, const RoiFrame& frame,
                                std::chrono::steady_clock::time_point start, DetectionBatch& batch) {
    ncnn::Extractor extractor = active_->create_extractor();
    if (extractor.input(inputIndex_, input) != 0) {
        return false;
    }
    std::vector<ncnn::Mat> outputs;
    outputs.reserve(outputIndexes_.size());
    for (const int index : outputIndexes_) {
        ncnn::Mat tensor;
        if (extractor.extract(index, tensor) != 0 || tensor.empty() || tensor.elempack != 1 ||
            tensor.elemsize != sizeof(float)) {
            return false;
        }
        outputs.push_back(tensor);
    }
    switch (kind_) {
        case ModelKind::kScrfd:
            return decodeScrfd(outputs, frame, start, batch);
        case ModelKind::kNanodet:
        case ModelKind::kPicodet:   // PP-PicoDet writes the same four strides of class scores and GFL box bins
            return decodeNanodet(outputs, frame, start, batch);
        case ModelKind::kYolo:
        case ModelKind::kBlazeface:
        default:
            // The other kinds are named in the profile but not decoded by this build yet: a model of one of them is
            // refused at load time rather than run and silently find nothing.
            return false;
    }
}

bool NcnnDetector::decodeNanodet(const std::vector<ncnn::Mat>& outputs, const RoiFrame& frame,
                                 std::chrono::steady_clock::time_point start, DetectionBatch& batch) const {
    // The classification tensor has one value per class a row; the box tensor has four sides of eight bins. The strides
    // arrive in whatever order the network wrote them, so both lists are sorted by row count: the largest is the finest.
    struct Part {
        const float* data;
        int rows;
        int cols;
    };
    std::vector<Part> scores;
    std::vector<Part> boxes;
    for (const ncnn::Mat& tensor : outputs) {
        const int cols = tensor.w;
        const int rows = tensor.h;
        if (rows <= 0 || cols <= 0) {
            continue;
        }
        if (cols == kNanodetBoxValues) {
            boxes.push_back({tensorData(tensor), rows, cols});
        } else {
            scores.push_back({tensorData(tensor), rows, cols});
        }
    }
    if (scores.size() != 4 || boxes.size() != 4) {
        LOGE("The NanoDet model did not give four strides of scores and boxes");
        return false;
    }
    const auto byRows = [](const Part& a, const Part& b) { return a.rows > b.rows; };
    std::sort(scores.begin(), scores.end(), byRows);
    std::sort(boxes.begin(), boxes.end(), byRows);

    const float minScore = this->minScore();
    ModelBox found[kMaxDetections];
    int count = 0;
    for (size_t strideIndex = 0; strideIndex < 4; ++strideIndex) {
        if (scores[strideIndex].rows != boxes[strideIndex].rows) {
            LOGE("The NanoDet model's scores and boxes disagree at stride %d", kNanodetStrides[strideIndex]);
            return false;
        }
        count += decodeNanodetStride(scores[strideIndex].data, boxes[strideIndex].data, scores[strideIndex].rows,
                                     scores[strideIndex].cols, kNanodetStrides[strideIndex], inputSize_, minScore,
                                     found + count, kMaxDetections - count);
    }
    count = scrfdSuppress(found, count, 0.45f);

    batch.count = count;
    for (int i = 0; i < count; ++i) {
        batch.detections[i] = mapToScreen(found[i], frame.roi, frame.geometry, inputSize_);
    }
    const float screenPerCapture = frame.geometry.screenPerCapture();
    batch.scanned.left = static_cast<float>(frame.roi.x) * screenPerCapture;
    batch.scanned.top = static_cast<float>(frame.roi.y) * screenPerCapture;
    batch.scanned.right = static_cast<float>(frame.roi.x + frame.roi.side) * screenPerCapture;
    batch.scanned.bottom = static_cast<float>(frame.roi.y + frame.roi.side) * screenPerCapture;
    batch.captureNs = frame.captureTimeNs;
    batch.inferenceMs = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - start).count();
    return true;
}

bool NcnnDetector::decodeScrfd(const std::vector<ncnn::Mat>& outputs, const RoiFrame& frame,
                               std::chrono::steady_clock::time_point start, DetectionBatch& batch) const {
    // The tensors arrive in whatever order the network wrote them, so they are sorted by what they hold: a box tensor
    // has four values a row, a score tensor one, and within each the largest row count is the finest stride.
    struct Part {
        const float* data;
        int rows;
    };
    std::vector<Part> scores;
    std::vector<Part> boxes;
    for (const ncnn::Mat& tensor : outputs) {
        const int cols = tensor.w;
        const int rows = tensor.h;
        if (rows <= 0 || cols <= 0) {
            continue;
        }
        if (cols == 4) {
            boxes.push_back({tensorData(tensor), rows});
        } else if (cols == 1) {
            scores.push_back({tensorData(tensor), rows});
        }
    }
    if (scores.size() != 3 || boxes.size() != 3) {
        LOGE("The SCRFD model did not give three strides of scores and boxes");
        return false;
    }
    const auto byRows = [](const Part& a, const Part& b) { return a.rows > b.rows; };
    std::sort(scores.begin(), scores.end(), byRows);
    std::sort(boxes.begin(), boxes.end(), byRows);

    const float minScore = this->minScore();
    ModelBox found[kMaxDetections];
    int count = 0;
    for (size_t strideIndex = 0; strideIndex < 3; ++strideIndex) {
        const int stride = kScrfdStrides[strideIndex];
        if (boxes[strideIndex].rows != scores[strideIndex].rows) {
            LOGE("The SCRFD model's scores and boxes disagree at stride %d", stride);
            return false;
        }
        count += decodeScrfdStride(scores[strideIndex].data, boxes[strideIndex].data, scores[strideIndex].rows, stride,
                                   inputSize_, minScore, found + count, kMaxDetections - count);
    }
    count = scrfdSuppress(found, count, 0.45f);

    batch.count = count;
    for (int i = 0; i < count; ++i) {
        batch.detections[i] = mapToScreen(found[i], frame.roi, frame.geometry, inputSize_);
    }
    const float screenPerCapture = frame.geometry.screenPerCapture();
    batch.scanned.left = static_cast<float>(frame.roi.x) * screenPerCapture;
    batch.scanned.top = static_cast<float>(frame.roi.y) * screenPerCapture;
    batch.scanned.right = static_cast<float>(frame.roi.x + frame.roi.side) * screenPerCapture;
    batch.scanned.bottom = static_cast<float>(frame.roi.y + frame.roi.side) * screenPerCapture;
    batch.captureNs = frame.captureTimeNs;
    batch.inferenceMs = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - start).count();
    return true;
}

}  // namespace aimbuddy
