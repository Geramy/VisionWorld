#ifdef __APPLE__
#include "MetalNativeRtBench.hpp"
#endif

#include <VWLoomRender/Backend/LoomPassProfiler.hpp>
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
        return std::array<float, 3>{a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
    };
    const auto fwd = norm3({look[0] - eye[0], look[1] - eye[1], look[2] - eye[2]});
    const auto right = norm3(cross3(fwd, {0.0F, 1.0F, 0.0F}));
    const auto up = cross3(right, fwd);
    const auto sun = norm3({0.58F, 0.62F, 0.52F});
    RenderCamera c{};
    c.width = w; c.height = h; c.terrain_side = terrain_side;
    c.pos = {eye[0], eye[1], eye[2], std::tan(fov_deg * 0.5F * 3.14159265F / 180.0F)};
    c.right = {right[0], right[1], right[2], static_cast<float>(w) / static_cast<float>(h)};
    c.up = {up[0], up[1], up[2], 0.0F};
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

std::vector<float> build_island_heights(int side, float cell, float origin) {
    std::vector<float> heights(static_cast<std::size_t>(side * side), -2.0F);
    for (int gz = 0; gz < side; ++gz) {
        for (int gx = 0; gx < side; ++gx) {
            const float x = origin + static_cast<float>(gx) * cell;
            const float z = origin + static_cast<float>(gz) * cell;
            const float r = std::sqrt(x * x + z * z);
            float h = 3.0F + 9.0F * std::sin(x * 0.045F + 0.8F) * std::cos(z * 0.042F - 0.5F)
                      + 4.5F * std::sin((x - z) * 0.07F) + std::max(0.0F, (z + 24.0F) * 0.22F);
            const float pad_w = std::clamp((r - 12.0F) / 14.0F, 0.0F, 1.0F);
            h = 3.0F * (1.0F - pad_w) + h * pad_w;
            const float drop = std::max(std::clamp((x - 14.0F) * 0.055F + (-z - 14.0F) * 0.045F, 0.0F, 1.0F),
                                        std::clamp((r - 66.0F) / 24.0F, 0.0F, 1.0F));
            heights[static_cast<std::size_t>(gz * side + gx)] = h * (1.0F - drop) - 2.5F * drop;
        }
    }
    return heights;
}

template <typename Chip>
int run_bench(const char* chip_label, Chip& chip, const vw::scan::Model& heli_model,
              const std::string& out_ppm) {
    if (!chip.is_ready()) { std::printf("[%s] chip not ready on this host\n", chip_label); return 1; }
    LoomWorldRenderer<Chip> renderer(chip);
    if (!renderer.load_kernel("LoomWorldTrace")) {
        std::printf("[%s] failed to load LoomWorldTrace kernel\n", chip_label);
        return 2;
    }
    const BlasHandle heli = renderer.add_model(heli_model, true);
    const BlasHandle box = renderer.add_primitive(vw::things::Shape::Box);
    const BlasHandle ball = renderer.add_primitive(vw::things::Shape::Ball);

    constexpr int kSide = 64;
    constexpr float kCell = 3.0F;
    constexpr float kOrigin = -0.5F * static_cast<float>(kSide - 1) * kCell;
    renderer.set_terrain_grid(build_island_heights(kSide, kCell, kOrigin), kSide);

    std::vector<InstanceSpec> scene{
        {heli, {0.0F, 3.25F, 0.0F}, quat_euler(0.55F + 169.0F * 3.14159265F / 180.0F, 0.0F, 0.0F), {1.0F, 1.0F, 1.0F}, {}, false},
        {heli, {16.5F, 11.5F, 14.0F}, quat_euler(-2.35F, 0.14F, 0.22F), {1.0F, 1.0F, 1.0F}, {}, false},
        {box, {0.0F, 3.05F, 0.0F}, {0, 0, 0, 1}, {16.0F, 0.4F, 16.0F}, {0.30F, 0.32F, 0.35F, 0.20F}, true, LoomPrimitives::kFlagAnalyticBox},
        {box, {-15.0F, 7.0F, 11.0F}, quat_euler(0.2F, 0, 0), {5.5F, 8.0F, 5.5F}, {0.72F, 0.70F, 0.66F, 0.22F}, true, LoomPrimitives::kFlagAnalyticBox},
        {box, {-15.0F, 12.2F, 11.0F}, quat_euler(0.2F, 0, 0), {6.6F, 2.4F, 6.6F}, {0.05F, 0.11F, 0.18F, 0.92F}, true, LoomPrimitives::kFlagAnalyticBox},
        {box, {-15.0F, 13.7F, 11.0F}, quat_euler(0.2F, 0, 0), {7.2F, 0.5F, 7.2F}, {0.82F, 0.20F, 0.14F, 0.35F}, true, LoomPrimitives::kFlagAnalyticBox},
        {ball, {-15.0F, 15.0F, 11.0F}, {0, 0, 0, 1}, {1.3F, 1.3F, 1.3F}, {0.95F, 0.65F, 0.12F, 0.85F}, true, LoomPrimitives::kFlagSmoothBall},
        {ball, {-22.0F, 5.5F, 4.0F}, {0, 0, 0, 1}, {4.2F, 4.2F, 4.2F}, {0.88F, 0.90F, 0.92F, 0.40F}, true, LoomPrimitives::kFlagSmoothBall},
        {box, {10.0F, 4.2F, -4.5F}, quat_euler(-0.3F, 0, 0), {2.4F, 2.0F, 3.6F}, {0.78F, 0.42F, 0.12F, 0.28F}, true, LoomPrimitives::kFlagAnalyticBox},
        {box, {12.8F, 3.8F, -2.0F}, quat_euler(0.4F, 0, 0), {1.8F, 1.4F, 1.8F}, {0.20F, 0.45F, 0.68F, 0.32F}, true, LoomPrimitives::kFlagAnalyticBox},
    };
    renderer.set_instances(scene);
    std::printf("[%s] Scene ready: %zu instances, %zu TLAS nodes, %zu BLAS nodes, %zu tris\n",
                chip_label, scene.size(), renderer.tlas_node_count(), renderer.blas_node_count(),
                renderer.triangle_count());

    if (out_ppm.ends_with("_hero4k.ppm")) {
        auto cam = make_camera(3840, 2160, {-10.6F, 6.8F, -12.2F}, {0.2F, 4.9F, 0.3F},
                               50.0F, kSide, kOrigin, kOrigin, kCell);
        if (renderer.has_hardware_rt()) { cam.render_flags |= kRenderFlagHardwareRt; }
        double warm_ms = 0.0, total_ms = 0.0, best_ms = 1e9;
        if (!renderer.render(cam, warm_ms)) { return 3; }
        constexpr int kRuns = 10;
        for (int r = 0; r < kRuns; ++r) {
            double ms = 0.0;
            if (!renderer.render(cam, ms)) { return 4; }
            total_ms += ms;
            best_ms = std::min(best_ms, ms);
        }
        const double avg = total_ms / static_cast<double>(kRuns);
        std::printf("[%s HW-RT 4K] 3840x2160: avg=%.3f ms (best=%.3f ms) -> %.1f FPS\n",
                    chip_label, avg, best_ms, avg > 0.0 ? 1000.0 / avg : 0.0);
        write_ppm(out_ppm, renderer.pixels(), 3840, 2160);
        return 0;
    }

    const std::array<std::pair<int, int>, 2> modes{{{1280, 720}, {1920, 1080}}};
    const int pass_count = renderer.has_hardware_rt() ? 2 : 1;
    for (int rt_pass = 0; rt_pass < pass_count; ++rt_pass) {
        const bool hw_rt = (rt_pass == 1);
        const char* mode_tag = hw_rt ? "HW-RT" : "SW-BVH";
        for (auto [w, h] : modes) {
            auto cam = make_camera(w, h, {-21.0F, 11.5F, -24.0F}, {4.0F, 6.2F, 3.0F},
                                   54.0F, kSide, kOrigin, kOrigin, kCell);
            if (hw_rt) { cam.render_flags |= kRenderFlagHardwareRt; }
            double warm_ms = 0.0;
            if (!renderer.render(cam, warm_ms)) { return 3; }
            constexpr int kRuns = 15;
            double sum = 0.0, best = 1e9;
            for (int i = 0; i < kRuns; ++i) {
                double ms = 0.0;
                if (!renderer.render(cam, ms)) { return 3; }
                sum += ms;
                best = std::min(best, ms);
            }
            const double avg = sum / static_cast<double>(kRuns);
            std::printf("[%s %s] %dx%d: avg=%.3f ms (best=%.3f ms) -> %.1f FPS (%.1f Mrays/s)\n",
                        chip_label, mode_tag, w, h, avg, best, 1000.0 / avg,
                        (static_cast<double>(w) * h * 2.0) / (avg * 1e3));
            if (w == 1920) {
                PassTimings pt{};
                if (LoomPassProfiler::profile(renderer, cam, 10, pt)) {
                    std::printf("  [Profile %s %s 1080p] shadow=%.3f prez=%.3f find=%.3f edge=%.3f edge2=%.3f world=%.3f | total=%.3f ms (edge=%u fast2=%u / %u cells)\n",
                                chip_label, mode_tag, pt.shadow_ms, pt.prez_ms, pt.find_edges_ms,
                                pt.edge_resolve_ms, pt.edge2_ms, pt.world_trace_ms, pt.total_ms,
                                pt.edge_cells, pt.fast2_cells, pt.total_cells);
                }
                if (!out_ppm.empty()) {
                    const std::string path = hw_rt ? (out_ppm.substr(0, out_ppm.size() - 4) + "_hwrt.ppm") : out_ppm;
                    write_ppm(path, renderer.pixels(), w, h);
                    std::printf("[%s %s] Saved %s\n", chip_label, mode_tag, path.c_str());
                }
#ifdef __APPLE__
                if (hw_rt) {
                    const auto& pl = LoomPassProfiler::pool_of(renderer);
                    const auto nm = benchmark_native_metal_rt(
                        pl.tris, pl.blas_slices, pl.rt_instances, pl.instances, pl.colors, pl.terrain, cam, 15);
                    if (nm.ok) {
                        std::printf("  [Native Metal RT 1080p] primary+terr+shade=%.3f ms (%.1f FPS) | +rt_shadow=%.3f ms (%.1f FPS)\n",
                                    nm.primary_shade_ms, 1000.0 / nm.primary_shade_ms,
                                    nm.primary_plus_rt_shadow_ms, 1000.0 / nm.primary_plus_rt_shadow_ms);
                    }
                }
#endif
            }
        }
    }

    // Heavy Town stress scene: 12 helicopters + 100 buildings + 32 spheres + 8 props (152 instances)
    std::vector<InstanceSpec> town = scene;
    for (int i = 0; i < 10; ++i) {
        town.push_back({heli, {-36.0F + static_cast<float>(i % 5) * 18.0F, 8.0F + static_cast<float>(i % 3) * 3.5F,
                               -8.0F + static_cast<float>(i / 5) * 22.0F},
                        quat_euler(0.4F * static_cast<float>(i), 0.08F, -0.1F), {1.0F, 1.0F, 1.0F}, {}, false});
    }
    for (int i = 0; i < 100; ++i) {
        const float bh = 3.0F + static_cast<float>((i * 7) % 14);
        town.push_back({box, {-48.0F + static_cast<float>(i % 10) * 10.5F, 2.5F + bh * 0.5F,
                              -18.0F + static_cast<float>(i / 10) * 9.5F},
                        quat_euler(0.15F * static_cast<float>(i % 4), 0, 0), {3.6F, bh, 3.6F},
                        {0.55F + 0.03F * static_cast<float>(i % 9), 0.58F, 0.62F, 0.25F}, true});
    }
    for (int i = 0; i < 32; ++i) {
        town.push_back({ball, {-44.0F + static_cast<float>(i % 8) * 12.5F, 4.5F + static_cast<float>(i % 4) * 2.0F,
                               -14.0F + static_cast<float>(i / 8) * 16.0F}, {0, 0, 0, 1}, {2.2F, 2.2F, 2.2F},
                        {0.82F, 0.45F + 0.08F * static_cast<float>(i % 5), 0.22F, 0.55F}, true, LoomPrimitives::kFlagSmoothBall});
    }
    renderer.set_instances(town);
    std::printf("[%s] Heavy Town ready: %zu instances, %zu TLAS nodes\n",
                chip_label, town.size(), renderer.tlas_node_count());
    for (int rt_pass = 0; rt_pass < pass_count; ++rt_pass) {
        const bool hw_rt = (rt_pass == 1);
        const char* mode_tag = hw_rt ? "HW-RT" : "SW-BVH";
        auto cam = make_camera(1920, 1080, {-28.0F, 16.0F, -36.0F}, {4.0F, 7.0F, 14.0F},
                               58.0F, kSide, kOrigin, kOrigin, kCell);
        if (hw_rt) { cam.render_flags |= kRenderFlagHardwareRt; }
        PassTimings pt{};
        if (LoomPassProfiler::profile(renderer, cam, 12, pt)) {
            std::printf("  [Town %s %s 1080p] shadow=%.3f prez=%.3f find=%.3f edge=%.3f edge2=%.3f world=%.3f | total=%.3f ms (%.1f FPS) (edge=%u fast2=%u / %u)\n",
                        chip_label, mode_tag, pt.shadow_ms, pt.prez_ms, pt.find_edges_ms,
                        pt.edge_resolve_ms, pt.edge2_ms, pt.world_trace_ms, pt.total_ms,
                        pt.total_ms > 0.0 ? 1000.0 / pt.total_ms : 0.0,
                        pt.edge_cells, pt.fast2_cells, pt.total_cells);
        }
#ifdef __APPLE__
        if (hw_rt) {
            const auto& pl = LoomPassProfiler::pool_of(renderer);
            const auto nm = benchmark_native_metal_rt(
                pl.tris, pl.blas_slices, pl.rt_instances, pl.instances, pl.colors, pl.terrain, cam, 15);
            if (nm.ok) {
                std::printf("  [Town Native Metal RT 1080p] primary+terr+shade=%.3f ms (%.1f FPS) | +rt_shadow=%.3f ms (%.1f FPS)\n",
                            nm.primary_shade_ms, 1000.0 / nm.primary_shade_ms,
                            nm.primary_plus_rt_shadow_ms, 1000.0 / nm.primary_plus_rt_shadow_ms);
            }
        }
#endif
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
    if (!f) { std::printf("Cannot open GLB: %s\n", glb_path.c_str()); return 1; }
    std::vector<std::byte> bytes(static_cast<std::size_t>(f.tellg()));
    f.seekg(0);
    f.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    auto reading = vw::scan::GlbReader::read(bytes, vw::scan::ModelLimits{});
    if (reading.model.levels.empty()) { std::printf("Failed to parse GLB: %s\n", glb_path.c_str()); return 1; }
    int rc = 0;
#ifdef __APPLE__
    if (target == "all" || target == "apple10") {
        vw::physics::MetalChip chip(kernel_dir);
        rc |= run_bench("Apple M5 (apple10)", chip, reading.model, out_prefix + "_apple10.ppm");
    } else if (target == "hero4k") {
        vw::physics::MetalChip chip(kernel_dir);
        rc |= run_bench("Apple M5 (apple10)", chip, reading.model, out_prefix + "_hero4k.ppm");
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
