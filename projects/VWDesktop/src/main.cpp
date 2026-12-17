#include <VWDesktop/Render/DesktopRenderer.hpp>
#include <VWDesktop/Window/DesktopWindow.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>

int main(int argc, char** argv) {
    using namespace vw::desktop;
    DesktopConfig cfg{};
    bool headless = false;
    bool show_version = false;
    int max_frames = 5;
    std::string out_ppm;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto next_str = [&]() -> std::string { return (i + 1 < argc) ? argv[++i] : ""; };
        if (arg == "--version" || arg == "-v") { show_version = true; }
        else if (arg == "--headless") { headless = true; }
        else if (arg == "--sw") { cfg.hardware_rt = false; }
        else if (arg == "--width") { cfg.width = std::max(64, std::atoi(next_str().c_str())); }
        else if (arg == "--height") { cfg.height = std::max(64, std::atoi(next_str().c_str())); }
        else if (arg == "--frames") { max_frames = std::max(1, std::atoi(next_str().c_str())); }
        else if (arg == "--kernels") { cfg.kernel_dir = next_str(); }
        else if (arg == "--model") { cfg.model_path = next_str(); }
        else if (arg == "--out") { out_ppm = next_str(); }
        else if (arg == "--help" || arg == "-h") {
            std::printf("VisionWorld Desktop (Loom Engine)\n"
                        "Usage: vision_world [--width W] [--height H] [--kernels DIR] [--model GLB]\n"
                        "                    [--sw] [--headless --frames N --out FILE.ppm] [--version]\n");
            return 0;
        }
    }

    const std::string exe_dir = argc > 0 ? std::filesystem::path(argv[0]).parent_path().string() : "";
    DesktopRenderer renderer;
    if (!renderer.init(cfg, exe_dir)) {
        std::fprintf(stderr, "Failed to initialize VisionWorld Loom renderer.\n");
        return 1;
    }
    if (show_version) {
        std::printf("VisionWorld Desktop 0.1.0 | Primary Engine: %s\n", renderer.backend_name().c_str());
        return 0;
    }

    std::array<float, 3> eye{-21.0F, 11.5F, -24.0F};
    float yaw = 0.75F;
    float pitch = -0.16F;

    if (headless) {
        double sum_ms = 0.0;
        for (int f = 0; f < max_frames; ++f) {
            double ms = 0.0;
            if (!renderer.render(cfg.width, cfg.height, eye, yaw, pitch, static_cast<float>(f) * 0.016F, ms)) {
                std::fprintf(stderr, "Render failed on frame %d\n", f);
                return 2;
            }
            sum_ms += ms;
        }
        const double avg = sum_ms / static_cast<double>(max_frames);
        std::printf("VisionWorld [%s] %dx%d: %d frames avg=%.3f ms (%.1f FPS)\n",
                    renderer.backend_name().c_str(), cfg.width, cfg.height, max_frames, avg,
                    avg > 0.0 ? 1000.0 / avg : 0.0);
        if (!out_ppm.empty() && !DesktopRenderer::write_ppm(out_ppm, renderer.pixels(), cfg.width, cfg.height)) {
            std::fprintf(stderr, "Failed to write %s\n", out_ppm.c_str());
            return 3;
        }
        return 0;
    }

    DesktopWindow window;
    if (!window.open(cfg.width, cfg.height, "VisionWorld — " + renderer.backend_name())) {
        std::fprintf(stderr, "No display available; run with --headless to render offscreen.\n");
        return 1;
    }

    const auto start = std::chrono::steady_clock::now();
    auto last = start;
    int title_frames = 0;
    double title_ms = 0.0;
    while (window.is_open()) {
        const auto now = std::chrono::steady_clock::now();
        const float dt = std::clamp(std::chrono::duration<float>(now - last).count(), 0.001F, 0.1F);
        last = now;
        const auto in = window.poll_input();
        if (in.quit) { break; }
        yaw += in.yaw_delta;
        pitch = std::clamp(pitch + in.pitch_delta, -1.35F, 1.35F);
        const float speed = 14.0F * dt;
        const float sy = std::sin(yaw), cy = std::cos(yaw);
        if (in.forward) { eye[0] += sy * speed; eye[2] += cy * speed; }
        if (in.back) { eye[0] -= sy * speed; eye[2] -= cy * speed; }
        if (in.right) { eye[0] += cy * speed; eye[2] -= sy * speed; }
        if (in.left) { eye[0] -= cy * speed; eye[2] += sy * speed; }
        if (in.up) { eye[1] += speed; }
        if (in.down) { eye[1] -= speed; }

        double ms = 0.0;
        const float t = std::chrono::duration<float>(now - start).count();
        if (!renderer.render(cfg.width, cfg.height, eye, yaw, pitch, t, ms)) { break; }
        window.present_rgba(renderer.pixels(), cfg.width, cfg.height);
        title_ms += ms;
        if (++title_frames >= 20) {
            const double avg = title_ms / static_cast<double>(title_frames);
            char buf[256];
            std::snprintf(buf, sizeof(buf), "VisionWorld — %s | %.1f FPS (%.2f ms)",
                          renderer.backend_name().c_str(), avg > 0.0 ? 1000.0 / avg : 0.0, avg);
            window.set_title(buf);
            title_frames = 0; title_ms = 0.0;
        }
    }
    return 0;
}
