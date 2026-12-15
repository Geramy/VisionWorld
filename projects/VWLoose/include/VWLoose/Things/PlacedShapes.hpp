#pragma once

#include <VWLoose/Things/ModelMeshBank.hpp>
#include <VWPhysics/World/Thing.hpp>
#include <VWPhysics/World/WorldState.hpp>
#include <VWShared/Things/Thing.hpp>
#include <VWShared/Things/ThingForm.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace vw::loose {

/// What people built, as the physics has it: things that never move.
class PlacedShapes {
public:
    static constexpr physics::KindId kBuilt{1001};

    struct Solid {
        /// The thing when its own middle stands at `place`.
        [[nodiscard]] physics::Thing at(const physics::BodyCard& card, const globe::Place& place,
                                        const physics::Turn& turn) const;

        physics::BodyKind kind;
        /// Where the middle of its mass is, and how that is turned.
        physics::Real3 middle{};
        physics::Turn turn{};
    };

    /// The material and the two shapes that only need a size.
    static void add_to(physics::Catalogue& catalogue);

    /// Supplies decoded `.vwmodel` triangle meshes for `ShapeSort::Mesh` BVH collisions.
    void set_meshes(std::shared_ptr<ModelMeshBank> bank) { meshes_ = std::move(bank); }
    [[nodiscard]] const std::shared_ptr<ModelMeshBank>& meshes() const { return meshes_; }

    /// What `form` is in `world`. Imported models use triangle-mesh BVH unless `collision == Box`
    /// or the model file is not yet available. Bits set in `disabled_parts_mask` exclude those
    /// 1-based named parts from collision (e.g., an open cockpit door).
    [[nodiscard]] std::optional<Solid> solid(
        physics::WorldState& world, const things::ThingForm& form,
        things::CollisionShape collision = things::CollisionShape::Auto,
        std::uint64_t disabled_parts_mask = 0);
    /// Same shape as a free-moving dynamic body with mass and surface from `form`.
    [[nodiscard]] std::optional<Solid> dynamic(
        physics::WorldState& world, const things::ThingForm& form,
        things::CollisionShape collision = things::CollisionShape::Auto,
        std::uint64_t disabled_parts_mask = 0);

    /// How many hulls + meshes were made. The world keeps each.
    [[nodiscard]] std::size_t hulls() const { return hulls_.size() + mesh_ids_.size(); }

private:
    /// Width, height and depth, in millimetres.
    using Size = std::pair<things::Shape, std::array<std::int32_t, 3>>;

    /// The corners of a shape that has a hull.
    [[nodiscard]] static std::vector<physics::Real3> corners(const things::ThingForm& form,
                                                             const physics::Real3& half);

    using MeshKey = std::pair<Sha256::Digest, std::uint64_t>;

    std::map<Size, physics::ShapeId> hulls_;
    std::map<MeshKey, physics::ShapeId> mesh_ids_;
    std::shared_ptr<ModelMeshBank> meshes_;
};

}  // namespace vw::loose
