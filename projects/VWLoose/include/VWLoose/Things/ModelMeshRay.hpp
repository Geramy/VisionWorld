#pragma once

#include <VWLoose/Things/ModelMeshBank.hpp>
#include <VWPhysics/Contacts/MeshKernelMath.hpp>
#include <VWShared/Things/Thing.hpp>

#include <cmath>
#include <optional>

namespace vw::loose {

struct ModelRayHit {
    float part = 0.0F;
    avatar::Vector3 normal{};
    /// 1-based named part ID of the hit triangle (0 if unnamed).
    std::uint32_t part_id = 0;
};

/// Casts a segment `from -> from + way` in city-local metres against `thing`'s actual triangle
/// mesh BVH. Triangles whose `part_id` bit is set in `skip_parts_mask` are ignored.
[[nodiscard]] inline std::optional<ModelRayHit> ray_hits_model_mesh(
    const ModelMeshEntry& entry, const things::Thing& thing, const avatar::Vector3& from,
    const avatar::Vector3& way, std::uint64_t skip_parts_mask = 0) {
    const auto middle = thing.pose.place.metres();
    const auto size = thing.form.size.metres();
    const auto rot = thing.pose.turn.rotation();
    const auto back = rot.inverse();
    const auto f_rot = back.turn(from - middle);
    const auto w_rot = back.turn(way);
    const physics::Real3 scale{std::max(size.x, 0.01F), std::max(size.y, 0.01F),
                               std::max(size.z, 0.01F)};
    // MeshBvhMaker centered vertices by subtracting `entry.header.middle` in unit-cube space.
    const physics::Real3 shift{entry.header.middle.x * scale.x, entry.header.middle.y * scale.y,
                               entry.header.middle.z * scale.z};
    const physics::Real3 f_local{f_rot.x - shift.x, f_rot.y - shift.y, f_rot.z - shift.z};
    const physics::Real3 w_local{w_rot.x, w_rot.y, w_rot.z};
    float best_t = 0.0F;
    physics::Real3 best_n{};
    std::uint32_t part_id = 0;
    if (!physics::mesh_ray_bvh(entry.header, entry.nodes.data(), entry.triangles.data(), scale,
                               f_local, w_local, best_t, best_n, &part_id, skip_parts_mask)) {
        return std::nullopt;
    }
    const auto world_n = rot.turn({best_n.x, best_n.y, best_n.z});
    return ModelRayHit{.part = best_t, .normal = world_n, .part_id = part_id};
}

}  // namespace vw::loose
