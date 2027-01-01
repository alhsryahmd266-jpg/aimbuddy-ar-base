#include "core/backend_line.h"

#include "test_harness.h"

using aimbuddy::BackendFacts;
using aimbuddy::backendLine;

TEST(a_backend_line_says_why_a_phone_stayed_on_the_cpu) {
    BackendFacts facts;
    facts.backendName = "CPU";
    facts.cpuMs = 622.8f;
    facts.threads = 3;
    facts.gpuMs = -1.0f;
    facts.gpuAllowed = false;   // a crash mark from an earlier run
    CHECK(backendLine(facts) ==
          "Backend: CPU (CPU 622.8 ms with 3 threads, GPU -1.0 ms; GPU allowed no, ncnn sees 0, software no, "
          "load not tried, faster no, answer not checked)");
}

TEST(a_backend_line_says_when_the_gpu_lost_on_time) {
    BackendFacts facts;
    facts.backendName = "CPU";
    facts.cpuMs = 40.0f;
    facts.threads = 3;
    facts.gpuMs = 39.0f;        // loaded and ran, but not by the margin
    facts.gpuAllowed = true;
    facts.gpuCount = 1;
    facts.gpuLoadTried = true;
    facts.gpuLoadOk = true;
    CHECK(backendLine(facts) ==
          "Backend: CPU (CPU 40.0 ms with 3 threads, GPU 39.0 ms; GPU allowed yes, ncnn sees 1, software no, "
          "load ok, faster no, answer not checked)");
}

TEST(a_backend_line_says_when_the_gpu_was_fast_and_wrong) {
    BackendFacts facts;
    facts.backendName = "CPU";
    facts.cpuMs = 40.0f;
    facts.threads = 3;
    facts.gpuMs = 8.0f;
    facts.gpuAllowed = true;
    facts.gpuCount = 1;
    facts.gpuLoadTried = true;
    facts.gpuLoadOk = true;
    facts.gpuFaster = true;
    facts.gpuAnswerChecked = true;
    facts.gpuAgreed = false;
    CHECK(backendLine(facts) ==
          "Backend: CPU (CPU 40.0 ms with 3 threads, GPU 8.0 ms; GPU allowed yes, ncnn sees 1, software no, "
          "load ok, faster yes, answer differs from the CPU)");
}

TEST(a_backend_line_names_the_gpu_when_it_won) {
    BackendFacts facts;
    facts.backendName = "GPU (Vulkan)";
    facts.cpuMs = 40.0f;
    facts.threads = 3;
    facts.gpuMs = 8.0f;
    facts.gpuAllowed = true;
    facts.gpuCount = 1;
    facts.gpuLoadTried = true;
    facts.gpuLoadOk = true;
    facts.gpuFaster = true;
    facts.gpuAnswerChecked = true;
    facts.gpuAgreed = true;
    CHECK(backendLine(facts) ==
          "Backend: GPU (Vulkan) (CPU 40.0 ms with 3 threads, GPU 8.0 ms; GPU allowed yes, ncnn sees 1, software no, "
          "load ok, faster yes, answer matches the CPU)");
}
