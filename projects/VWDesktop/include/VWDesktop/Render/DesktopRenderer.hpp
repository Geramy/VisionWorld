#pragma once

#include <VWLoomRender/Scene/LoomSceneTypes.hpp>

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>

namespace vw::desktop {

/// Configuration for the cross-platform Loom desktop renderer.
struct DesktopConfig {
    int width = 1280;
    int height = 720;
    std::string kernel_dir;
    std::string model_path;
    bool hardware_rt = true;
};

/// Cross-platform primary Loom 3D world renderer (AMD RDNA 3.5/4 HW-RT on Linux,
/// Apple Silicon HW-RT on macOS, multi-threaded Loom software fallback on Windows/CI).
class DesktopRenderer {
public:
    DesktopRenderer();
    ~DesktopRenderer();
    DesktopRenderer(const DesktopRenderer&) = delete;
    DesktopRenderer& operator=(const DesktopRenderer&) = delete;

    [[nodiscard]] bool init(const DesktopConfig& config, std::string_view exe_dir);
    [[nodiscard]] bool render(int width, int height, const std::array<float, 3>& eye,
                              float yaw, float pitch, float time_sec, double& out_ms);
    [[nodiscard]] const std::uint32_t* pixels() const;
    [[nodiscard]] std::string backend_name() const;
    [[nodiscard]] bool using_gpu_loom() const;
    [[nodiscard]] bool using_hardware_rt() const;

    static bool write_ppm(const std::string& path, const std::uint32_t* rgba, int w, int h);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace vw::desktop
