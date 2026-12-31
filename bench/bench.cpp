// Measures a detection model on a folder of labelled frames: how long one inference takes, how many
// enemies it finds, how many boxes it invents, and how many enemies at range it misses.
//
// It is the same decoding the app uses (core/detection_decoder.cpp, compiled straight from the app),
// with the app's preprocessing: the picture is resized to the network's input and scaled to 0..1.
// Two models are meant to be run over the same frames - the float one and its int8 copy - so the two
// reports can be put side by side.
//
// Usage: bench <model.param> <model.bin> <images dir> <labels dir> [inputSize] [scoreThreshold]

#include <algorithm>
#include <numeric>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include <dirent.h>

#include <ncnn/net.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "core/detection_decoder.h"

namespace {

struct Label {
    float cx, cy, w, h;   // fractions of the picture
};

struct Box {
    float left, top, right, bottom;
    float score;
};

std::vector<std::string> filesIn(const std::string& dir, const std::string& suffix) {
    std::vector<std::string> out;
    DIR* handle = opendir(dir.c_str());
    if (handle == nullptr) {
        return out;
    }
    while (dirent* entry = readdir(handle)) {
        const std::string name = entry->d_name;
        if (name.size() > suffix.size() && name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0) {
            out.push_back(name);
        }
    }
    closedir(handle);
    std::sort(out.begin(), out.end());
    return out;
}

std::vector<Label> readLabels(const std::string& path) {
    std::vector<Label> labels;
    FILE* file = fopen(path.c_str(), "r");
    if (file == nullptr) {
        return labels;
    }
    int classId = 0;
    Label label{};
    while (fscanf(file, "%d %f %f %f %f", &classId, &label.cx, &label.cy, &label.w, &label.h) == 5) {
        if (classId == 0) {   // 0 is the enemy class; the model's other class is the teammate
            labels.push_back(label);
        }
    }
    fclose(file);
    return labels;
}

float iou(const Box& a, const Label& b, float side) {
    const float bl = (b.cx - b.w * 0.5f) * side;
    const float bt = (b.cy - b.h * 0.5f) * side;
    const float br = (b.cx + b.w * 0.5f) * side;
    const float bb = (b.cy + b.h * 0.5f) * side;
    const float x1 = std::max(a.left, bl);
    const float y1 = std::max(a.top, bt);
    const float x2 = std::min(a.right, br);
    const float y2 = std::min(a.bottom, bb);
    const float inter = std::max(0.0f, x2 - x1) * std::max(0.0f, y2 - y1);
    const float areaA = std::max(0.0f, a.right - a.left) * std::max(0.0f, a.bottom - a.top);
    const float areaB = (br - bl) * (bb - bt);
    const float uni = areaA + areaB - inter;
    return uni > 0.0f ? inter / uni : 0.0f;
}

double percentile(std::vector<double> values, double fraction) {
    if (values.empty()) {
        return 0.0;
    }
    std::sort(values.begin(), values.end());
    const size_t index = static_cast<size_t>(fraction * static_cast<double>(values.size() - 1));
    return values[index];
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 5) {
        fprintf(stderr, "usage: bench <model.param> <model.bin> <images dir> <labels dir> [inputSize] [score]\n");
        return 2;
    }
    const std::string paramPath = argv[1];
    const std::string binPath = argv[2];
    const std::string imagesDir = argv[3];
    const std::string labelsDir = argv[4];
    const int inputSize = argc > 5 ? atoi(argv[5]) : 640;
    const float scoreThreshold = argc > 6 ? static_cast<float>(atof(argv[6])) : 0.5f;

    ncnn::Net net;
    net.opt.use_vulkan_compute = false;
    net.opt.num_threads = 4;
    net.opt.use_fp16_packed = true;
    net.opt.use_fp16_storage = true;
    net.opt.use_fp16_arithmetic = true;
    net.opt.use_int8_inference = true;   // used only when the model itself carries int8 weights
    if (net.load_param(paramPath.c_str()) != 0 || net.load_model(binPath.c_str()) != 0) {
        fprintf(stderr, "could not load %s / %s\n", paramPath.c_str(), binPath.c_str());
        return 1;
    }

    // The model's own description: class 0 is an enemy body, class 1 is a teammate that must never be marked.
    aimbuddy::ModelProfile profile;
    profile.roles[0] = aimbuddy::ClassRole::kBody;
    profile.roles[1] = aimbuddy::ClassRole::kIgnore;
    profile.declaredClassCount = 2;

    aimbuddy::DecodeParams params;
    params.minScore = scoreThreshold;
    params.nmsIou = 0.50f;
    params.modelSize = inputSize;

    const std::vector<std::string> images = filesIn(imagesDir, ".jpg");
    if (images.empty()) {
        fprintf(stderr, "no images in %s\n", imagesDir.c_str());
        return 1;
    }

    int truePositives = 0, falsePositives = 0, missed = 0, missedFar = 0, farLabels = 0;
    std::vector<double> times, preprocessTimes, decodeTimes;
    bool specKnown = false;
    aimbuddy::DecodeSpec spec;

    for (const std::string& name : images) {
        std::string stem = name;
        stem = stem.substr(0, stem.size() - 4);

        int width = 0, height = 0, channels = 0;
        unsigned char* pixels = stbi_load((imagesDir + "/" + name).c_str(), &width, &height, &channels, 4);
        if (pixels == nullptr) {
            fprintf(stderr, "could not read %s\n", name.c_str());
            continue;
        }

        const auto preprocessStarted = std::chrono::steady_clock::now();
        ncnn::Mat input = ncnn::Mat::from_pixels_resize(pixels, ncnn::Mat::PIXEL_RGBA2RGB, width, height, inputSize,
                                                        inputSize);
        static const float kMean[3] = {0.0f, 0.0f, 0.0f};
        static const float kScale[3] = {1.0f / 255.0f, 1.0f / 255.0f, 1.0f / 255.0f};
        input.substract_mean_normalize(kMean, kScale);
        stbi_image_free(pixels);
        const auto preprocessFinished = std::chrono::steady_clock::now();
        preprocessTimes.push_back(std::chrono::duration<double, std::milli>(preprocessFinished - preprocessStarted).count());

        const auto started = std::chrono::steady_clock::now();
        ncnn::Extractor extractor = net.create_extractor();
        extractor.input("in0", input);
        ncnn::Mat output;
        if (extractor.extract("out0", output) != 0) {
            fprintf(stderr, "no output from %s\n", name.c_str());
            return 1;
        }
        const auto finished = std::chrono::steady_clock::now();
        times.push_back(std::chrono::duration<double, std::milli>(finished - started).count());

        const int rows = output.h;
        const int cols = output.w;
        if (!specKnown) {
            if (!aimbuddy::inferDecodeSpec(output.channel(0), rows, cols, false, &spec)) {
                fprintf(stderr, "could not read the output shape (%d x %d)\n", rows, cols);
                return 1;
            }
            specKnown = true;
        }

        const auto decodeStarted = std::chrono::steady_clock::now();
        aimbuddy::ModelBox boxes[64];
        const int count = aimbuddy::decodeDetections(output.channel(0), rows, cols, spec, params, profile, boxes, 64);
        const auto decodeFinished = std::chrono::steady_clock::now();
        decodeTimes.push_back(std::chrono::duration<double, std::milli>(decodeFinished - decodeStarted).count());

        std::vector<Box> found;
        for (int i = 0; i < count; ++i) {
            found.push_back({boxes[i].left, boxes[i].top, boxes[i].right, boxes[i].bottom, boxes[i].score});
        }

        const std::vector<Label> labels = readLabels(labelsDir + "/" + stem + ".txt");
        std::vector<bool> used(found.size(), false);
        for (const Label& label : labels) {
            // A box smaller than a fiftieth of the frame is a distant target: those are the ones that matter at range.
            const bool far = label.w * label.h < (1.0f / 50.0f);
            if (far) {
                ++farLabels;
            }
            int best = -1;
            float bestIou = 0.5f;
            for (size_t i = 0; i < found.size(); ++i) {
                if (used[i]) {
                    continue;
                }
                const float overlap = iou(found[i], label, static_cast<float>(inputSize));
                if (overlap >= bestIou) {
                    bestIou = overlap;
                    best = static_cast<int>(i);
                }
            }
            if (best >= 0) {
                used[static_cast<size_t>(best)] = true;
                ++truePositives;
            } else {
                ++missed;
                if (far) {
                    ++missedFar;
                }
            }
        }
        for (size_t i = 0; i < found.size(); ++i) {
            if (!used[i]) {
                ++falsePositives;
            }
        }
    }

    const double mean = times.empty() ? 0.0
                                      : std::accumulate(times.begin(), times.end(), 0.0) / static_cast<double>(times.size());
    printf("model        %s\n", paramPath.c_str());
    printf("frames       %zu\n", times.size());
    printf("inference ms mean %.2f  p50 %.2f  p95 %.2f\n", mean, percentile(times, 0.50), percentile(times, 0.95));
    const double preMean = preprocessTimes.empty() ? 0.0 : std::accumulate(preprocessTimes.begin(), preprocessTimes.end(), 0.0) / static_cast<double>(preprocessTimes.size());
    const double decMean = decodeTimes.empty() ? 0.0 : std::accumulate(decodeTimes.begin(), decodeTimes.end(), 0.0) / static_cast<double>(decodeTimes.size());
    printf("preprocess ms mean %.3f   decode ms mean %.3f   whole step mean %.2f\n", preMean, decMean, mean + preMean + decMean);
    printf("enemies      found %d  missed %d  false %d\n", truePositives, missed, falsePositives);
    printf("precision    %.3f\n", truePositives + falsePositives > 0
                                      ? static_cast<double>(truePositives) / (truePositives + falsePositives)
                                      : 0.0);
    printf("recall       %.3f\n", truePositives + missed > 0
                                      ? static_cast<double>(truePositives) / (truePositives + missed)
                                      : 0.0);
    printf("far targets  %d of %d missed\n", missedFar, farLabels);
    return 0;
}
