#include <VWLoomRender/Backend/LoomWorldRenderer.hpp>
#include <VWPhysics/Backends/Loom/AmdChip.hpp>
#include <VWPhysics/Backends/Loom/MetalChip.hpp>
#include <VWScanCore/Model/GlbReader.hpp>

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

namespace {

using namespace vw::loom_render;

std::array<float, 4> quat_euler(float yaw, float pitch, float roll) {
    const float cy = std::cos(yaw * 0.5F), sy = std::sin(yaw * 0.5F);
    const float cp = std::cos(pitch * 0.5F), sp = std::sin(pitch * 0.5F);
    const float cr = std::cos(roll * 0.5F), sr = std::sin(roll * 0.5F);
    return {cy * sp * cr + sy * cp * sr, sy * cp * cr - cy * sp * sr,
            cy * cp * sr - sy * sp * cr, cy * cp * cr + sy * sp * sr};
}

RenderCamera make_camera(int w, int h, std::array<float, 3> eye, std::array<float, 3> look,
                         float fov_deg, int terrain_side, float tox, float toz, float cell) {
    auto norm3 = [](std::array<float, 3> v) {
        const float l = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        return std::array<float, 3>{v[0] / l, v[1] / l, v[2] / l};
    };
    auto cross3 = [](std::array<float, 3> a, std::array<float, 3> b) {
        return std::array<float, 3>{a[1] * b[2] - a[2] * b[1],
                                    a[2] * b[0] - a[0] * b[2],
                                    a[0] * b[1] - a[1] * b[0]};
    };
    const auto fwd = norm3({look[0] - eye[0], look[1] - eye[1], look[2] - eye[2]});
    const auto right = norm3(cross3(fwd, {0.0F, 1.0F, 0.0F}));
    const auto up = cross3(right, fwd);
    const auto sun = norm3({0.58F, 0.62F, 0.52F});

    RenderCamera c{};
    c.width = w;
    c.height = h;
    c.terrain_side = terrain_side;
    c.pos = {eye[0], eye[1], eye[2], std::tan(fov_deg * 0.5F * 3.14159265F / 180.0F)};
    c.right = {right[0], right[1], right[2], static_cast<float>(w) / static_cast<float>(h)};
    c.up = {up[0], up[1], up[2], 0.0F};  // sea_level = 0.0
    c.fwd = {fwd[0], fwd[1], fwd[2], 1.0F};
    c.sun = {sun[0], sun[1], sun[2], 0.0F};
    c.terrain_origin = {tox, toz, cell, 1.0F / cell};
    c.sky_horizon = {0.72F, 0.86F, 1.00F, 280.0F};
    c.sky_zenith = {0.14F, 0.42F, 0.88F, 0.0F};
    c.terrain_bounds = {0.0F, 0.0F, 0.56F, 0.0F};
    return c;
}

void write_ppm(const std::string& path, const std::uint32_t* rgba, int w, int h) {
    std::ofstream out(path, std::ios::binary);
    out << "P6\n" << w << " " << h << "\n255\n";
    std::vector<std::uint8_t> rgb(static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 3U);
    for (int i = 0; i < w * h; ++i) {
        const std::uint32_t p = rgba[i];
        rgb[static_cast<std::size_t>(i) * 3U + 0U] = static_cast<std::uint8_t>(p & 0xFFU);
        rgb[static_cast<std::size_t>(i) * 3U + 1U] = static_cast<std::uint8_t>((p >> 8U) & 0xFFU);
        rgb[static_cast<std::size_t>(i) * 3U + 2U] = static_cast<std::uint8_t>((p >> 16U) & 0xFFU);
    }
    out.write(reinterpret_cast<const char*>(rgb.data()), static_cast<std::streamsize>(rgb.size()));
}

template <typename Chip>
int run_bench(const char* chip_label, Chip& chip, const vw::scan::Model& heli_model,
              const std::string& out_ppm) {
    if (!chip.is_ready()) {
        std::printf("[%s] chip not ready on this host\n", chip_label);
        return 1;
    }
    LoomWorldRenderer<Chip> renderer(chip);
    if (!renderer.load_kernel("LoomWorldTrace")) {
        std::printf("[%s] failed to load LoomWorldTrace kernel\n", chip_label);
        return 2;
    }

    const BlasHandle heli = renderer.add_model(heli_model, true);
    const BlasHandle box = renderer.add_primitive(vw::things::Shape::Box);
    const BlasHandle ball = renderer.add_primitive(vw::things::Shape::Ball);

    // Build 64x64 coastal island heightfield around origin (cell = 3.0m -> 192m x 192m)
    constexpr int kSide = 64;
    constexpr float kCell = 3.0F;
    constexpr float kOrigin = -0.5F * static_cast<float>(kSide - 1) * kCell;
    std::vector<float> heights(static_cast<std::size_t>(kSide * kSide), -2.0F);
    for (int gz = 0; gz < kSide; ++gz) {
        for (int gx = 0; gx < kSide; ++gx) {
            const float x = kOrigin + static_cast<float>(gx) * kCell;
            const float z = kOrigin + static_cast<float>(gz) * kCell;
            const float r = std::sqrt(x * x + z * z);
            // Flat coastal helipad plateau at y = 3.0 near origin, rolling mountains behind
            float h = 3.0F + 9.0F * std::sin(x * 0.045F + 0.8F) * std::cos(z * 0.042F - 0.5F)
                      + 4.5F * std::sin((x - z) * 0.07F);
            const float ridge = std::max(0.0F, (z + 24.0F) * 0.22F);
            h += ridge;
            // Flatten helipad zone around (0, 0)
            const float pad_w = std::clamp((r - 12.0F) / 14.0F, 0.0F, 1.0F);
            h = 3.0F * (1.0F - pad_w) + h * pad_w;
            // Drop into ocean toward positive X/negative Z (scenic coastal cove!) and outer edges
            const float bay = std::clamp((x - 14.0F) * 0.055F + (-z - 14.0F) * 0.045F, 0.0F, 1.0F);
            const float edge = std::clamp((r - 66.0F) / 24.0F, 0.0F, 1.0F);
            h = h * (1.0F - std::max(bay, edge)) - 2.5F * std::max(bay, edge);
            heights[static_cast<std::size_t>(gz * kSide + gx)] = h;
        }
    }
    renderer.set_terrain_grid(heights, kSide);

    // Multi-instance scene: 2 helicopters + helipad deck + control tower + beacon + crates
    std::vector<InstanceSpec> scene;
    // Parked helicopter on helipad plateau
    scene.push_back({heli, {0.0F, 3.25F, 0.0F}, quat_euler(0.55F, 0.0F, 0.0F), {1.0F, 1.0F, 1.0F}, {}, false});
    // Second helicopter flying in banking climb over the bay/ridge!
    scene.push_back({heli, {16.5F, 11.5F, 14.0F}, quat_euler(-2.35F, 0.14F, 0.22F), {1.0F, 1.0F, 1.0F}, {}, false});
    // Concrete helipad slab
    scene.push_back({box, {0.0F, 3.05F, 0.0F}, {0, 0, 0, 1}, {16.0F, 0.4F, 16.0F}, {0.30F, 0.32F, 0.35F, 0.20F}, true});
    // Control tower base + glass cab + beacon
    scene.push_back({box, {-15.0F, 7.0F, 11.0F}, quat_euler(0.2F, 0, 0), {5.5F, 8.0F, 5.5F}, {0.72F, 0.70F, 0.66F, 0.22F}, true});
    scene.push_back({box, {-15.0F, 12.2F, 11.0F}, quat_euler(0.2F, 0, 0), {6.6F, 2.4F, 6.6F}, {0.05F, 0.11F, 0.18F, 0.92F}, true});
    scene.push_back({box, {-15.0F, 13.7F, 11.0F}, quat_euler(0.2F, 0, 0), {7.2F, 0.5F, 7.2F}, {0.82F, 0.20F, 0.14F, 0.35F}, true});
    scene.push_back({ball, {-15.0F, 15.0F, 11.0F}, {0, 0, 0, 1}, {1.3F, 1.3F, 1.3F}, {0.95F, 0.65F, 0.12F, 0.85F}, true, LoomPrimitives::kFlagSmoothBall});
    // Airfield radar dome + cargo crates
    scene.push_back({ball, {-22.0F, 5.5F, 4.0F}, {0, 0, 0, 1}, {4.2F, 4.2F, 4.2F}, {0.88F, 0.90F, 0.92F, 0.40F}, true, LoomPrimitives::kFlagSmoothBall});
    scene.push_back({box, {10.0F, 4.2F, -4.5F}, quat_euler(-0.3F, 0, 0), {2.4F, 2.0F, 3.6F}, {0.78F, 0.42F, 0.12F, 0.28F}, true});
    scene.push_back({box, {12.8F, 3.8F, -2.0F}, quat_euler(0.4F, 0, 0), {1.8F, 1.4F, 1.8F}, {0.20F, 0.45F, 0.68F, 0.32F}, true});
    renderer.set_instances(scene);

    std::printf("[%s] Scene ready: %zu instances, %zu TLAS nodes, %zu BLAS nodes, %zu tris\n",
                chip_label, scene.size(), renderer.tlas_node_count(), renderer.blas_node_count(),
                renderer.triangle_count());

    const std::array<std::pair<int, int>, 2> modes{{{1280, 720}, {1920, 1080}}};
    for (auto [w, h] : modes) {
        const auto cam = make_camera(w, h, {-21.0F, 11.5F, -24.0F}, {4.0F, 6.2F, 3.0F},
                                     54.0F, kSide, kOrigin, kOrigin, kCell);
        double warm_ms = 0.0;
        if (!renderer.render(cam, warm_ms)) {
            std::printf("[%s] render failed at %dx%d\n", chip_label, w, h);
            return 3;
        }
        constexpr int kRuns = 15;
        double sum = 0.0, best = 1e9;
        for (int i = 0; i < kRuns; ++i) {
            double ms = 0.0;
            if (!renderer.render(cam, ms)) { return 3; }
            sum += ms;
            if (ms < best) { best = ms; }
        }
        const double avg = sum / static_cast<double>(kRuns);
        const double fps = 1000.0 / avg;
        const double mrays = (static_cast<double>(w) * h * 2.0) / (avg * 1e3);
        std::printf("[%s] %dx%d: avg=%.3f ms (best=%.3f ms) -> %.1f FPS (%.1f Mrays/s)\n",
                    chip_label, w, h, avg, best, fps, mrays);
        if (w == 1920 && !out_ppm.empty()) {
            write_ppm(out_ppm, renderer.pixels(), w, h);
            std::printf("[%s] Saved %s\n", chip_label, out_ppm.c_str());
        }
    }
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    const std::string glb_path = argc > 1 ? argv[1] : "build/helicopter/vision_helicopter.glb";
    const std::string kernel_dir = argc > 2 ? argv[2] : "build/kernels/render";
    const std::string out_prefix = argc > 3 ? argv[3] : "build/kernels/render/loom_world";
    const std::string target = argc > 4 ? argv[4] : "all";

    std::ifstream f(glb_path, std::ios::binary | std::ios::ate);
    if (!f) {
        std::printf("Cannot open GLB: %s\n", glb_path.c_str());
        return 1;
    }
    const auto sz = f.tellg();
    f.seekg(0);
    std::vector<std::byte> bytes(static_cast<std::size_t>(sz));
    f.read(reinterpret_cast<char*>(bytes.data()), sz);
    auto reading = vw::scan::GlbReader::read(bytes, vw::scan::ModelLimits{});
    if (reading.model.levels.empty()) {
        std::printf("Failed to parse GLB: %s\n", glb_path.c_str());
        return 1;
    }

    int rc = 0;
#ifdef __APPLE__
    if (target == "all" || target == "apple10") {
        vw::physics::MetalChip chip(kernel_dir);
        rc |= run_bench("Apple M5 (apple10)", chip, reading.model, out_prefix + "_apple10.ppm");
    }
#endif
#ifdef __linux__
    if (target == "all" || target == "gfx1151") {
        vw::physics::AmdChip<vw::physics::BackEndId::LoomGfx1151> chip(kernel_dir);
        rc |= run_bench("AMD Strix Halo (gfx1151)", chip, reading.model, out_prefix + "_gfx1151.ppm");
    }
    if (target == "all" || target == "gfx1201") {
        vw::physics::AmdChip<vw::physics::BackEndId::LoomGfx1201> chip(kernel_dir);
        rc |= run_bench("AMD RDNA 4 (gfx1201)", chip, reading.model, out_prefix + "_gfx1201.ppm");
    }
#endif
    return rc;
}
