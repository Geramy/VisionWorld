#pragma once

#include <VWLoomRender/Scene/LoomBvhBuilder.hpp>
#include <VWLoomRender/Scene/LoomSceneTypes.hpp>
#include <VWPhysics/Backends/Loom/IChip.hpp>
#include <VWScanCore/Model/Model.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <span>
#include <string_view>
#include <vector>

namespace vw::loom_render {

/// CRTP 100% Loom GPU Compute 3D World Renderer over `vw::physics::IChip<Chip>`.
/// Runs identical `.loom` compute machine code on:
///   - Apple M5 Max / Vision Pro M5 (`MetalChip`, `apple10.metallib`)
///   - AMD Strix Halo RDNA 3.5      (`AmdChip<LoomGfx1151>`, `gfx1151.hsaco` — zero Vulkan!)
///   - AMD RDNA 4                   (`AmdChip<LoomGfx1201>`, `gfx1201.hsaco` — zero Vulkan!)
template <typename Chip>
class LoomWorldRenderer {
public:
    explicit LoomWorldRenderer(Chip& chip) : chip_(chip) {}
    ~LoomWorldRenderer() { release_all(); }

    LoomWorldRenderer(const LoomWorldRenderer&) = delete;
    LoomWorldRenderer& operator=(const LoomWorldRenderer&) = delete;

    [[nodiscard]] bool load_kernel(std::string_view name = "LoomWorldTrace") {
        kernel_ = chip_.load(name);
        return kernel_ != physics::KernelId::None;
    }

    /// Registers a `scan::Model` (e.g. `vision_helicopter.glb`) into the GPU BLAS pool.
    [[nodiscard]] BlasHandle add_model(const scan::Model& model, bool keep_origin = true) {
        if (model.levels.empty()) { return {}; }
        const auto& lvl = model.levels[0];
        std::vector<physics::Real3> pts;
        pts.reserve(lvl.points.size());
        for (const auto& p : lvl.points) { pts.push_back({p.x, p.y, p.z}); }
        const std::size_t tri_count = lvl.corners.size() / 3U;
        std::vector<std::uint32_t> tri_tag(tri_count, 0U);
        for (const auto& part : lvl.parts) {
            const std::size_t t0 = part.first_corner / 3U;
            const std::size_t t1 = std::min(tri_count, (part.first_corner + part.corner_count) / 3U);
            for (std::size_t t = t0; t < t1; ++t) {
                const std::uint32_t v0 = lvl.corners[t * 3U];
                const std::uint32_t vp = v0 < lvl.vertex_parts.size() ? lvl.vertex_parts[v0] : 0U;
                tri_tag[t] = (vp << 16U) | static_cast<std::uint32_t>(part.material & 0xFFFFU);
            }
        }
        return ingest_blas(pts, lvl.corners, tri_tag, keep_origin, [&](std::uint32_t tag) {
            const auto vp = static_cast<std::size_t>(tag >> 16U);
            const auto mi = static_cast<std::size_t>(tag & 0xFFFFU);
            const std::string_view pname =
                (vp > 0U && vp <= model.parts.size()) ? std::string_view{model.parts[vp - 1U].name} : "";
            TriColor c = default_part_color(pname);
            if (pname.empty() && mi < model.materials.size()) {
                const auto& m = model.materials[mi];
                if (!(m.color[0] > 0.95F && m.color[1] > 0.95F && m.color[2] > 0.95F)) {
                    c = {m.color[0], m.color[1], m.color[2], std::clamp(1.0F - m.roughness, 0.10F, 0.95F)};
                }
            }
            return c;
        });
    }

    /// Registers raw triangle geometry + optional per-triangle 1-based part IDs (e.g. `ModelMeshEntry`).
    [[nodiscard]] BlasHandle add_mesh(std::span<const physics::Real3> points,
                                      std::span<const std::uint32_t> indices,
                                      std::span<const std::uint32_t> tri_parts,
                                      std::span<const std::string_view> part_names,
                                      bool keep_origin = false) {
        return ingest_blas(points, indices, tri_parts, keep_origin, [&](std::uint32_t vp) {
            const std::string_view pname = (vp > 0U && vp <= part_names.size()) ? part_names[vp - 1U] : "";
            return default_part_color(pname);
        });
    }

    /// Registers a unit primitive shape BLAS (Box, Ball, etc.) into the GPU BLAS pool.
    [[nodiscard]] BlasHandle add_primitive(things::Shape shape, TriColor color = {0.65F, 0.68F, 0.72F, 0.25F}) {
        const auto global_tri_offset = static_cast<std::int32_t>(tris_.size());
        auto blas = LoomBvhBuilder::build_primitive_blas(shape, global_tri_offset);
        if (blas.nodes.empty()) { return {}; }
        BlasHandle h{};
        h.node_offset = static_cast<std::int32_t>(blas_nodes_.size());
        h.node_count = static_cast<std::int32_t>(blas.nodes.size());
        h.tri_offset = global_tri_offset;
        h.tri_count = static_cast<std::int32_t>(blas.tris.size());
        h.lo = blas.lo;
        h.hi = blas.hi;
        blas_nodes_.insert(blas_nodes_.end(), blas.nodes.begin(), blas.nodes.end());
        tris_.insert(tris_.end(), blas.tris.begin(), blas.tris.end());
        colors_.insert(colors_.end(), blas.tris.size(), color);
        blas_dirty_ = true;
        return h;
    }

    /// Updates dynamic scene instances (rebuilds front-to-back TLAS around `focus`).
    void set_instances(std::span<const InstanceSpec> specs,
                       const std::array<float, 3>& focus = {0.0F, 0.0F, 0.0F}) {
        instances_.clear();
        std::vector<std::array<float, 3>> wlo, whi;
        instances_.reserve(specs.size()); wlo.reserve(specs.size()); whi.reserve(specs.size());
        for (const auto& s : specs) {
            if (!s.blas.valid()) { continue; }
            LoomInstance inst{};
            std::array<float, 3> lo{}, hi{};
            LoomBvhBuilder::pack_instance(s, inst, lo, hi);
            instances_.push_back(inst);
            wlo.push_back(lo);
            whi.push_back(hi);
        }
        LoomBvhBuilder::build_tlas(instances_, wlo, whi, tlas_nodes_, focus);
        tlas_dirty_ = true;
    }

    void set_terrain_grid(std::span<const float> heights, std::int32_t side) {
        terrain_side_ = side;
        terrain_.assign(heights.begin(), heights.end());
        const auto [lo, hi] = std::ranges::minmax_element(terrain_);
        terrain_min_y_ = lo != terrain_.end() ? *lo : -10.0F;
        terrain_max_y_ = hi != terrain_.end() ? *hi : 10.0F;
        terrain_dirty_ = true;
    }

    /// Dispatches the Loom 2-level BVH + Terrain + Shadows + Sky compute kernel.
    [[nodiscard]] bool render(const RenderCamera& cam, double& gpu_ms) {
        if (kernel_ == physics::KernelId::None || cam.width <= 0 || cam.height <= 0) { return false; }
        if (!sync_gpu_buffers(cam.width, cam.height)) { return false; }

        RenderCamera stamped = cam;
        stamped.tlas_count = static_cast<std::int32_t>(tlas_nodes_.size());
        stamped.terrain_side = terrain_side_;
        stamped.terrain_bounds[0] = terrain_min_y_;
        stamped.terrain_bounds[1] = terrain_max_y_;
        std::memcpy(cam_mem_.data, &stamped, sizeof(RenderCamera));

        const std::array<physics::ChipMemory, 8> args{
            cam_mem_, tlas_mem_, inst_mem_, blas_mem_, tris_mem_, colors_mem_, terrain_mem_, pixels_mem_};
        const auto tx = static_cast<std::uint32_t>((cam.width + 7) / 8), ty = static_cast<std::uint32_t>((cam.height + 7) / 8);
        chip_.launch_groups(kernel_, args, {tx * ty, physics::kGroupLanes}, physics::Order::AfterAll);
        chip_.send();
        if (!chip_.finish()) { return false; }
        gpu_ms = chip_.milliseconds();
        return true;
    }

    [[nodiscard]] const std::uint32_t* pixels() const {
        return static_cast<const std::uint32_t*>(pixels_mem_.data);
    }
    [[nodiscard]] std::size_t blas_node_count() const { return blas_nodes_.size(); }
    [[nodiscard]] std::size_t tlas_node_count() const { return tlas_nodes_.size(); }
    [[nodiscard]] std::size_t triangle_count() const { return tris_.size(); }

private:
    [[nodiscard]] static TriColor default_part_color(std::string_view pname) {
        if (pname == "Windows") { return {0.03F, 0.06F, 0.11F, 0.95F}; }
        if (pname == "MainRotor" || pname == "TailRotor") { return {0.08F, 0.09F, 0.10F, 0.35F}; }
        if (pname == "CabinDoor") { return {0.32F, 0.38F, 0.46F, 0.48F}; }
        if (pname == "CyclicStick" || pname == "CollectiveLever") { return {0.75F, 0.18F, 0.10F, 0.50F}; }
        return {0.22F, 0.27F, 0.34F, 0.42F};
    }

    template <typename ColorFn>
    [[nodiscard]] BlasHandle ingest_blas(std::span<const physics::Real3> pts,
                                         std::span<const std::uint32_t> idx,
                                         std::span<const std::uint32_t> tags,
                                         bool keep_origin, ColorFn&& color_of) {
        const auto global_tri_offset = static_cast<std::int32_t>(tris_.size());
        auto blas = LoomBvhBuilder::build_blas(pts, idx, tags, keep_origin, global_tri_offset);
        if (blas.nodes.empty()) { return {}; }
        BlasHandle h{static_cast<std::int32_t>(blas_nodes_.size()), static_cast<std::int32_t>(blas.nodes.size()),
                     global_tri_offset, static_cast<std::int32_t>(blas.tris.size()), blas.lo, blas.hi};
        for (const auto& t : blas.tris) { colors_.push_back(color_of(t.part_id)); }
        blas_nodes_.insert(blas_nodes_.end(), blas.nodes.begin(), blas.nodes.end());
        tris_.insert(tris_.end(), blas.tris.begin(), blas.tris.end());
        blas_dirty_ = true;
        return h;
    }

    template <typename T>
    [[nodiscard]] bool ensure_upload(physics::ChipMemory& mem, std::span<const T> items,
                                     physics::MemoryUse use = physics::MemoryUse::FromProcessor) {
        const std::size_t bytes = std::max<std::size_t>(64U, items.size_bytes());
        if (mem.bytes < bytes) {
            if (mem.data) { chip_.give_back(mem); mem = {}; }
            mem = chip_.take(bytes, use);
            if (!mem.data) { return false; }
        }
        if (!items.empty()) { std::memcpy(mem.data, items.data(), items.size_bytes()); }
        return true;
    }

    [[nodiscard]] bool sync_gpu_buffers(std::int32_t w, std::int32_t h) {
        if (!cam_mem_.data) {
            cam_mem_ = chip_.take(sizeof(RenderCamera), physics::MemoryUse::FromProcessor);
            if (!cam_mem_.data) { return false; }
        }
        if (blas_dirty_ || !blas_mem_.data) {
            if (!ensure_upload(blas_mem_, std::span<const ThreadedNode>{blas_nodes_}) ||
                !ensure_upload(tris_mem_, std::span<const physics::MeshTriangle>{tris_}) ||
                !ensure_upload(colors_mem_, std::span<const TriColor>{colors_})) { return false; }
            blas_dirty_ = false;
        }
        if (tlas_dirty_ || !tlas_mem_.data) {
            if (!ensure_upload(tlas_mem_, std::span<const ThreadedNode>{tlas_nodes_}) ||
                !ensure_upload(inst_mem_, std::span<const LoomInstance>{instances_})) { return false; }
            tlas_dirty_ = false;
        }
        if (terrain_dirty_ || !terrain_mem_.data) {
            if (!ensure_upload(terrain_mem_, std::span<const float>{terrain_})) { return false; }
            terrain_dirty_ = false;
        }
        const std::size_t px_bytes = static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 4U;
        if (pixels_mem_.bytes < px_bytes) {
            if (pixels_mem_.data) { chip_.give_back(pixels_mem_); pixels_mem_ = {}; }
            pixels_mem_ = chip_.take(px_bytes, physics::MemoryUse::ToProcessor);
            if (!pixels_mem_.data) { return false; }
        }
        return true;
    }

    void release_all() {
        for (auto* m : {&cam_mem_, &tlas_mem_, &inst_mem_, &blas_mem_, &tris_mem_, &colors_mem_,
                        &terrain_mem_, &pixels_mem_}) {
            if (m->data) { chip_.give_back(*m); *m = {}; }
        }
    }

    Chip& chip_;
    physics::KernelId kernel_ = physics::KernelId::None;
    std::vector<ThreadedNode> blas_nodes_;
    std::vector<physics::MeshTriangle> tris_;
    std::vector<TriColor> colors_;
    std::vector<ThreadedNode> tlas_nodes_;
    std::vector<LoomInstance> instances_;
    std::vector<float> terrain_;
    std::int32_t terrain_side_ = 0;
    float terrain_min_y_ = -10.0F, terrain_max_y_ = 10.0F;
    bool blas_dirty_ = true, tlas_dirty_ = true, terrain_dirty_ = true;
    physics::ChipMemory cam_mem_{}, tlas_mem_{}, inst_mem_{}, blas_mem_{};
    physics::ChipMemory tris_mem_{}, colors_mem_{}, terrain_mem_{}, pixels_mem_{};
};

}  // namespace vw::loom_render
