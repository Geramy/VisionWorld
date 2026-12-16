#include <VWDesktop/Render/DesktopRenderer.hpp>

#include <VWDesktop/Render/LoomSoftwareRenderer.hpp>
#include <VWLoomRender/Backend/LoomWorldRenderer.hpp>
#include <VWPhysics/Backends/Loom/AmdChip.hpp>
#include <VWPhysics/Backends/Loom/MetalChip.hpp>
#include <VWScanCore/Model/GlbReader.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <vector>

namespace vw::desktop {
namespace {

using namespace loom_render;
namespace fs = std::filesystem;

constexpr int kTerrainSide = 64;
constexpr float kTerrainCell = 3.0F;
constexpr float kTerrainOrigin = -0.5F * static_cast<float>(kTerrainSide - 1) * kTerrainCell;

std::array<float, 4> quat_euler(float yaw, float pitch, float roll) {
    const float cy = std::cos(yaw * 0.5F), sy = std::sin(yaw * 0.5F);
    const float cp = std::cos(pitch * 0.5F), sp = std::sin(pitch * 0.5F);
    const float cr = std::cos(roll * 0.5F), sr = std::sin(roll * 0.5F);
    return {cy * sp * cr + sy * cp * sr, sy * cp * cr - cy * sp * sr,
            cy * cp * sr - sy * sp * cr, cy * cp * cr + sy * sp * sr};
}

std::vector<float> build_island_heights() {
    std::vector<float> h(static_cast<std::size_t>(kTerrainSide * kTerrainSide), -2.0F);
    for (int gz = 0; gz < kTerrainSide; ++gz) {
        for (int gx = 0; gx < kTerrainSide; ++gx) {
            const float x = kTerrainOrigin + static_cast<float>(gx) * kTerrainCell;
            const float z = kTerrainOrigin + static_cast<float>(gz) * kTerrainCell;
            const float r = std::sqrt(x * x + z * z);
            float y = 3.0F + 9.0F * std::sin(x * 0.045F + 0.8F) * std::cos(z * 0.042F - 0.5F) +
                      4.5F * std::sin((x - z) * 0.07F) + std::max(0.0F, (z + 24.0F) * 0.22F);
            const float pw = std::clamp((r - 12.0F) / 14.0F, 0.0F, 1.0F);
            y = 3.0F * (1.0F - pw) + y * pw;
            const float drop = std::max(std::clamp((x - 14.0F) * 0.055F + (-z - 14.0F) * 0.045F, 0.0F, 1.0F),
                                        std::clamp((r - 66.0F) / 24.0F, 0.0F, 1.0F));
            h[static_cast<std::size_t>(gz * kTerrainSide + gx)] = y * (1.0F - drop) - 2.5F * drop;
        }
    }
    return h;
}

template <typename R>
void populate_scene(R& r, const scan::Model* model) {
    const auto box = r.add_primitive(things::Shape::Box);
    const auto ball = r.add_primitive(things::Shape::Ball);
    r.set_terrain_grid(build_island_heights(), kTerrainSide);
    std::vector<InstanceSpec> s;
    if (model != nullptr && !model->levels.empty()) {
        const auto m = r.add_model(*model, true);
        s.push_back({m, {0.0F, 3.25F, 0.0F}, quat_euler(0.55F, 0.0F, 0.0F), {1.0F, 1.0F, 1.0F}, {}, false});
        s.push_back({m, {16.5F, 11.5F, 14.0F}, quat_euler(-2.35F, 0.14F, 0.22F), {1.0F, 1.0F, 1.0F}, {}, false});
    } else {
        s.push_back({box, {0.0F, 4.4F, 0.0F}, quat_euler(0.55F, 0.0F, 0.0F), {3.2F, 1.8F, 6.2F}, {0.38F, 0.44F, 0.52F, 0.45F}, true});
        s.push_back({box, {0.0F, 5.6F, 0.0F}, quat_euler(0.55F, 0.0F, 0.0F), {9.5F, 0.18F, 0.65F}, {0.22F, 0.24F, 0.27F, 0.35F}, true});
    }
    s.push_back({box, {0.0F, 3.05F, 0.0F}, {0, 0, 0, 1}, {16.0F, 0.4F, 16.0F}, {0.30F, 0.32F, 0.35F, 0.20F}, true});
    s.push_back({box, {-15.0F, 7.0F, 11.0F}, quat_euler(0.2F, 0, 0), {5.5F, 8.0F, 5.5F}, {0.72F, 0.70F, 0.66F, 0.22F}, true});
    s.push_back({box, {-15.0F, 12.2F, 11.0F}, quat_euler(0.2F, 0, 0), {6.6F, 2.4F, 6.6F}, {0.05F, 0.11F, 0.18F, 0.92F}, true});
    s.push_back({box, {-15.0F, 13.7F, 11.0F}, quat_euler(0.2F, 0, 0), {7.2F, 0.5F, 7.2F}, {0.82F, 0.20F, 0.14F, 0.35F}, true});
    s.push_back({ball, {-15.0F, 15.0F, 11.0F}, {0, 0, 0, 1}, {1.3F, 1.3F, 1.3F}, {0.95F, 0.65F, 0.12F, 0.85F}, true, LoomPrimitives::kFlagSmoothBall});
    s.push_back({ball, {-22.0F, 5.5F, 4.0F}, {0, 0, 0, 1}, {4.2F, 4.2F, 4.2F}, {0.88F, 0.90F, 0.92F, 0.40F}, true, LoomPrimitives::kFlagSmoothBall});
    s.push_back({box, {10.0F, 4.2F, -4.5F}, quat_euler(-0.3F, 0, 0), {2.4F, 2.0F, 3.6F}, {0.78F, 0.42F, 0.12F, 0.28F}, true});
    s.push_back({box, {12.8F, 3.8F, -2.0F}, quat_euler(0.4F, 0, 0), {1.8F, 1.4F, 1.8F}, {0.20F, 0.45F, 0.68F, 0.32F}, true});
    r.set_instances(s);
}

std::string find_kernel_dir(const std::string& explicit_dir, std::string_view exe_dir, const char* probe_file) {
    std::vector<fs::path> dirs;
    if (!explicit_dir.empty()) { dirs.emplace_back(explicit_dir); }
    if (!exe_dir.empty()) {
        const fs::path base{exe_dir};
        dirs.push_back(base / "kernels" / "render");
        dirs.push_back(base / ".." / "share" / "visionworld" / "kernels" / "render");
    }
    dirs.emplace_back("/usr/share/visionworld/kernels/render");
    dirs.emplace_back("build/kernels/render");
    dirs.emplace_back("projects/VWLoomRender/kernels/prebuilt");
    for (const auto& d : dirs) {
        std::error_code ec;
        if (fs::exists(d / probe_file, ec)) { return d.string(); }
    }
    return {};
}

RenderCamera build_camera(int w, int h, const std::array<float, 3>& eye, float yaw, float pitch, float time_sec, bool hw_rt) {
    const float cp = std::cos(pitch), sp = std::sin(pitch);
    const float sy = std::sin(yaw), cy = std::cos(yaw);
    const std::array<float, 3> fwd{sy * cp, sp, cy * cp};
    const float rl = std::sqrt(cy * cy + sy * sy);
    const std::array<float, 3> right{cy / rl, 0.0F, -sy / rl};
    const std::array<float, 3> up{fwd[1] * right[2] - fwd[2] * right[1],
                                  fwd[2] * right[0] - fwd[0] * right[2],
                                  fwd[0] * right[1] - fwd[1] * right[0]};
    const float sl = std::sqrt(0.58F * 0.58F + 0.62F * 0.62F + 0.52F * 0.52F);
    RenderCamera c{};
    c.width = w; c.height = h; c.terrain_side = kTerrainSide;
    c.pos = {eye[0], eye[1], eye[2], std::tan(54.0F * 0.5F * 3.14159265F / 180.0F)};
    c.right = {right[0], right[1], right[2], static_cast<float>(w) / static_cast<float>(std::max(1, h))};
    c.up = {up[0], up[1], up[2], 0.0F};
    c.fwd = {fwd[0], fwd[1], fwd[2], 1.0F};
    c.sun = {0.58F / sl, 0.62F / sl, 0.52F / sl, time_sec};
    c.terrain_origin = {kTerrainOrigin, kTerrainOrigin, kTerrainCell, 1.0F / kTerrainCell};
    c.sky_horizon = {0.72F, 0.86F, 1.00F, 280.0F};
    c.sky_zenith = {0.14F, 0.42F, 0.88F, 0.0F};
    c.terrain_bounds = {0.0F, 0.0F, 0.56F, 0.0F};
    c.render_flags = kRenderFlagTileBinning | kRenderFlagShadowMap | (hw_rt ? kRenderFlagHardwareRt : 0);
    return c;
}

}  // namespace

struct DesktopRenderer::Impl {
#ifdef __linux__
    std::unique_ptr<physics::AmdChip<physics::BackEndId::LoomGfx1201>> amd1201;
    std::unique_ptr<LoomWorldRenderer<physics::AmdChip<physics::BackEndId::LoomGfx1201>>> ren1201;
    std::unique_ptr<physics::AmdChip<physics::BackEndId::LoomGfx1151>> amd1151;
    std::unique_ptr<LoomWorldRenderer<physics::AmdChip<physics::BackEndId::LoomGfx1151>>> ren1151;
#elif defined(__APPLE__)
    std::unique_ptr<physics::MetalChip> metal;
    std::unique_ptr<LoomWorldRenderer<physics::MetalChip>> ren_metal;
#endif
    LoomSoftwareRenderer cpu;
    std::string name = "Loom Software (CPU)";
    bool want_hw_rt = true;
    bool gpu_active = false;
    bool hw_rt_active = false;
};

DesktopRenderer::DesktopRenderer() : impl_(std::make_unique<Impl>()) {}
DesktopRenderer::~DesktopRenderer() = default;

bool DesktopRenderer::init(const DesktopConfig& config, std::string_view exe_dir) {
    impl_->want_hw_rt = config.hardware_rt;
    scan::Model loaded_model{};
    const scan::Model* model_ptr = nullptr;
    if (!config.model_path.empty()) {
        std::ifstream f(config.model_path, std::ios::binary | std::ios::ate);
        if (f) {
            std::vector<std::byte> bytes(static_cast<std::size_t>(f.tellg()));
            f.seekg(0);
            f.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
            auto res = scan::GlbReader::read(bytes, scan::ModelLimits{});
            if (!res.model.levels.empty()) { loaded_model = std::move(res.model); model_ptr = &loaded_model; }
        }
    }
#ifdef __linux__
    auto try_amd = [&](auto& chip_out, auto& ren_out, const char* probe, const char* label) -> bool {
        const auto kd = find_kernel_dir(config.kernel_dir, exe_dir, probe);
        if (kd.empty()) { return false; }
        using ChipT = typename std::decay_t<decltype(chip_out)>::element_type;
        auto chip = std::make_unique<ChipT>(kd);
        if (!chip->is_ready()) { return false; }
        auto ren = std::make_unique<LoomWorldRenderer<ChipT>>(*chip);
        if (!ren->load_kernel("LoomWorldTrace")) { return false; }
        populate_scene(*ren, model_ptr);
        impl_->hw_rt_active = config.hardware_rt && ren->has_hardware_rt();
        impl_->gpu_active = true;
        impl_->name = std::string(impl_->hw_rt_active ? "Loom Hardware RT (" : "Loom Compute (") + label + ")";
        chip_out = std::move(chip); ren_out = std::move(ren);
        return true;
    };
    if (try_amd(impl_->amd1201, impl_->ren1201, "LoomWorldTrace.gfx1201.hsaco", "AMD gfx1201") ||
        try_amd(impl_->amd1151, impl_->ren1151, "LoomWorldTrace.gfx1151.hsaco", "AMD gfx1151")) {
        return true;
    }
#elif defined(__APPLE__)
    if (const auto kd = find_kernel_dir(config.kernel_dir, exe_dir, "LoomWorldTrace.apple10.metallib"); !kd.empty()) {
        auto chip = std::make_unique<physics::MetalChip>(kd);
        if (chip->is_ready()) {
            auto ren = std::make_unique<LoomWorldRenderer<physics::MetalChip>>(*chip);
            if (ren->load_kernel("LoomWorldTrace")) {
                populate_scene(*ren, model_ptr);
                impl_->hw_rt_active = config.hardware_rt && ren->has_hardware_rt();
                impl_->gpu_active = true;
                impl_->name = impl_->hw_rt_active ? "Loom Hardware RT (Apple Silicon)" : "Loom Compute (Apple Silicon)";
                impl_->metal = std::move(chip); impl_->ren_metal = std::move(ren);
                return true;
            }
        }
    }
#else
    (void)exe_dir;
#endif
    populate_scene(impl_->cpu, model_ptr);
    impl_->gpu_active = false; impl_->hw_rt_active = false;
    impl_->name = "Loom Software Fallback (CPU)";
    return true;
}

bool DesktopRenderer::render(int width, int height, const std::array<float, 3>& eye,
                             float yaw, float pitch, float time_sec, double& out_ms) {
    const auto cam = build_camera(width, height, eye, yaw, pitch, time_sec, impl_->hw_rt_active);
#ifdef __linux__
    if (impl_->ren1201) { return impl_->ren1201->render(cam, out_ms); }
    if (impl_->ren1151) { return impl_->ren1151->render(cam, out_ms); }
#elif defined(__APPLE__)
    if (impl_->ren_metal) { return impl_->ren_metal->render(cam, out_ms); }
#endif
    const auto t0 = std::chrono::steady_clock::now();
    const bool ok = impl_->cpu.render(cam);
    out_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    return ok;
}

const std::uint32_t* DesktopRenderer::pixels() const {
#ifdef __linux__
    if (impl_->ren1201) { return impl_->ren1201->pixels(); }
    if (impl_->ren1151) { return impl_->ren1151->pixels(); }
#elif defined(__APPLE__)
    if (impl_->ren_metal) { return impl_->ren_metal->pixels(); }
#endif
    return impl_->cpu.pixels();
}

std::string DesktopRenderer::backend_name() const { return impl_->name; }
bool DesktopRenderer::using_gpu_loom() const { return impl_->gpu_active; }
bool DesktopRenderer::using_hardware_rt() const { return impl_->hw_rt_active; }

bool DesktopRenderer::write_ppm(const std::string& path, const std::uint32_t* rgba, int w, int h) {
    if (rgba == nullptr || w <= 0 || h <= 0) { return false; }
    std::ofstream out(path, std::ios::binary);
    if (!out) { return false; }
    out << "P6\n" << w << " " << h << "\n255\n";
    std::vector<std::uint8_t> rgb(static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 3U);
    for (int i = 0; i < w * h; ++i) {
        const std::uint32_t p = rgba[i];
        rgb[static_cast<std::size_t>(i) * 3U + 0U] = static_cast<std::uint8_t>(p & 0xFFU);
        rgb[static_cast<std::size_t>(i) * 3U + 1U] = static_cast<std::uint8_t>((p >> 8U) & 0xFFU);
        rgb[static_cast<std::size_t>(i) * 3U + 2U] = static_cast<std::uint8_t>((p >> 16U) & 0xFFU);
    }
    out.write(reinterpret_cast<const char*>(rgb.data()), static_cast<std::streamsize>(rgb.size()));
    return out.good();
}
}  // namespace vw::desktop
