#pragma once

#include <VWPhysics/Core/Real3.hpp>
#include <VWPhysics/Core/Turn.hpp>
#include <VWPhysics/Shapes/MeshBvh.hpp>
#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Core/Sha256.hpp>
#include <VWShared/Things/Shape.hpp>

#include <array>
#include <atomic>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace vw::loose {

/// Summary metrics for an object's mesh, displayed in Edit Mode and used for complexity budgets.
struct ModelMeshStats {
    std::uint32_t vertices = 0;
    std::uint32_t triangles = 0;
    std::uint32_t physics_triangles = 0;
    std::uint32_t materials = 0;
    std::uint32_t complexity = 0;
};

/// Named sub-part / vertex group metadata decoded from a `.vwmodel`.
struct ModelPartInfo {
    std::string name;
    /// Pivot in unit-cube space [-0.5, 0.5]^3.
    physics::Real3 pivot{};
};

/// Keyframe track for one named part inside a `ModelAnimClip`.
struct ModelAnimTrackInfo {
    std::uint8_t part = 0;
    std::vector<float> times;
    /// Translation deltas normalized by model box.size.
    std::vector<physics::Real3> translations;
    /// Rotation deltas (unit quaternions).
    std::vector<physics::Turn> rotations;
};

/// Embedded animation clip decoded from a `.vwmodel`.
struct ModelAnimClip {
    std::string name;
    float duration = 0.0F;
    std::vector<ModelAnimTrackInfo> tracks;
};

/// Decoded unit-cube triangle mesh and pre-built BVH for one imported `.vwmodel` SHA-256.
/// Shared read-only across walking collision, raycasting, and dynamic physics on client & server.
struct ModelMeshEntry {
    std::vector<physics::Real3> points;
    std::vector<std::uint32_t> indices;
    /// 1-based part ID per triangle in `indices` (0 = root/unassigned).
    std::vector<std::uint32_t> tri_parts;
    /// Per-triangle linear RGB albedo + packed `(mirrors_u8 << 8) | roughness_u8` from `.vwmodel` materials.
    std::vector<std::array<float, 4>> tri_colors;
    /// Per-vertex texture UVs `(u, v)` matching `points`.
    std::vector<std::array<float, 2>> uvs;
    /// Named parts (1-based `part_id` indexes `parts[part_id - 1]`).
    std::vector<ModelPartInfo> parts;
    /// Attached keyframe animation clips.
    std::vector<ModelAnimClip> animations;
    physics::MeshHeader header{};
    std::vector<physics::MeshNode> nodes;
    std::vector<physics::MeshTriangle> triangles;
    ModelMeshStats stats{};

    [[nodiscard]] physics::Meshes view() const { return {{&header, 1}, nodes, triangles}; }

    [[nodiscard]] std::string_view part_name(std::uint32_t part_id) const {
        return (part_id > 0U && part_id <= parts.size()) ? std::string_view{parts[part_id - 1U].name}
                                                         : std::string_view{};
    }

    [[nodiscard]] std::uint32_t find_part(std::string_view name) const {
        for (std::size_t i = 0; i < parts.size(); ++i) {
            if (parts[i].name == name) {
                return static_cast<std::uint32_t>(i + 1U);
            }
        }
        return 0U;
    }

    [[nodiscard]] const ModelAnimClip* find_animation(std::string_view name) const {
        for (const auto& clip : animations) {
            if (clip.name == name) {
                return &clip;
            }
        }
        return nullptr;
    }
};

/// Thread-safe cache mapping `.vwmodel` SHA-256 hashes to decoded physics triangle meshes + BVHs.
class ModelMeshBank {
public:
    using Loader = std::function<std::optional<ByteBuffer>(const Sha256::Digest&)>;

    /// Selects the finest model LOD at or below this triangle budget for real-time physics BVH.
    static constexpr std::size_t kMaxPhysicsTriangles = 16'384;

    explicit ModelMeshBank(Loader loader = {}) : loader_(std::move(loader)) {}

    /// Decodes a verified `vw::wire::ModelFile` blob and caches its triangle mesh + BVH.
    [[nodiscard]] std::shared_ptr<const ModelMeshEntry> put(const Sha256::Digest& file,
                                                            ByteView model_file_bytes);

    /// Inserts a pre-built entry directly into the cache (useful for procedural meshes and tests).
    void put_entry(const Sha256::Digest& file, std::shared_ptr<const ModelMeshEntry> entry) {
        std::scoped_lock lock(mutex_);
        entries_[file] = std::move(entry);
        misses_.erase(file);
        revision_.fetch_add(1U, std::memory_order_release);
    }

    /// Returns the cached mesh (or loads it lazily via `loader_` if configured).
    [[nodiscard]] std::shared_ptr<const ModelMeshEntry> find(const Sha256::Digest& file);

    /// Non-blocking lookup that never touches disk.
    [[nodiscard]] std::shared_ptr<const ModelMeshEntry> peek(const Sha256::Digest& file) const;

    /// Monotonically increases each time a new mesh enters the bank.
    [[nodiscard]] std::uint64_t revision() const {
        return revision_.load(std::memory_order_acquire);
    }

    /// Computes vertex/triangle/complexity stats for built-in primitive shapes.
    [[nodiscard]] static ModelMeshStats stats_for_primitive(things::Shape shape);

    /// Decodes raw `vw::wire::ModelFile` bytes without caching.
    [[nodiscard]] static std::shared_ptr<const ModelMeshEntry> decode(ByteView model_file_bytes);

private:
    Loader loader_;
    mutable std::mutex mutex_;
    std::map<Sha256::Digest, std::shared_ptr<const ModelMeshEntry>> entries_;
    std::map<Sha256::Digest, bool> misses_;
    std::atomic<std::uint64_t> revision_{0};
};

}  // namespace vw::loose
