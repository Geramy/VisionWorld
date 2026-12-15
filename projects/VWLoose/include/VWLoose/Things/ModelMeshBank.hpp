#pragma once

#include <VWPhysics/Core/Real3.hpp>
#include <VWPhysics/Shapes/MeshBvh.hpp>
#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Core/Sha256.hpp>
#include <VWShared/Things/Shape.hpp>

#include <atomic>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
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

/// Decoded unit-cube triangle mesh and pre-built BVH for one imported `.vwmodel` SHA-256.
/// Shared read-only across walking collision, raycasting, and dynamic physics on client & server.
struct ModelMeshEntry {
    std::vector<physics::Real3> points;
    std::vector<std::uint32_t> indices;
    physics::MeshHeader header{};
    std::vector<physics::MeshNode> nodes;
    std::vector<physics::MeshTriangle> triangles;
    ModelMeshStats stats{};

    [[nodiscard]] physics::Meshes view() const { return {{&header, 1}, nodes, triangles}; }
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
