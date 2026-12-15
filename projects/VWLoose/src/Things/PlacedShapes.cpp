#include <VWLoose/Things/PlacedShapes.hpp>

#include <VWPhysics/Core/Moving.hpp>
#include <VWPhysics/Shapes/Shape.hpp>

#include <algorithm>
#include <array>

namespace vw::loose {
namespace {

constexpr physics::MaterialId kMaterial{1001};
constexpr physics::ShapeId kUnitBox{1001};
constexpr physics::ShapeId kUnitBall{1002};
constexpr std::uint16_t kFirstHull = 2000;
constexpr std::size_t kMostHulls = 60'000;

/// Round things are a dozen flat sides, partly a little inside and partly outside. Written
/// down instead of worked out, so that they are the same on every machine.
constexpr float kOut = 1.0173324F;
constexpr float kHalfOut = 0.5F * kOut;
constexpr float kMostOut = 0.8660254F * kOut;
constexpr std::array<std::array<float, 2>, 12> kRing{{{kOut, 0.0F},
                                                      {kMostOut, kHalfOut},
                                                      {kHalfOut, kMostOut},
                                                      {0.0F, kOut},
                                                      {-kHalfOut, kMostOut},
                                                      {-kMostOut, kHalfOut},
                                                      {-kOut, 0.0F},
                                                      {-kMostOut, -kHalfOut},
                                                      {-kHalfOut, -kMostOut},
                                                      {0.0F, -kOut},
                                                      {kHalfOut, -kMostOut},
                                                      {kMostOut, -kHalfOut}}};

void add_ring(std::vector<physics::Real3>& corners, const physics::Real3& half, float y) {
    for (const auto& [x, z] : kRing) {
        corners.push_back({half.x * x, y, half.z * z});
    }
}

}  // namespace

void PlacedShapes::add_to(physics::Catalogue& catalogue) {
    static_cast<void>(catalogue.add(kMaterial, physics::Material{}));
    static_cast<void>(catalogue.add(kUnitBox, physics::Shape::box({0.5F, 0.5F, 0.5F})));
    static_cast<void>(catalogue.add(kUnitBall, physics::Shape::ball(0.5F)));
}

physics::Thing PlacedShapes::Solid::at(const physics::BodyCard& card, const globe::Place& place,
                                       const physics::Turn& turned) const {
    return {.card = card,
            .made = kind,
            .place = physics::moved_on(place, turned.apply(middle)),
            .turn = (turned * turn).normalized(),
            .speed = {},
            .spin = {}};
}

std::optional<PlacedShapes::Solid> PlacedShapes::solid(physics::WorldState& world,
                                                       const things::ThingForm& form,
                                                       things::CollisionShape collision,
                                                       std::uint64_t disabled_parts_mask) {
    // Thinner sheets would let somebody through.
    constexpr float kThinnest = 2.0F * physics::Shape::kSmallest;
    const auto metres = form.size.metres();
    const physics::Real3 size{std::max(metres.x, kThinnest), std::max(metres.y, kThinnest),
                              std::max(metres.z, kThinnest)};
    physics::BodyKind kind{.shape = kUnitBox, .material = kMaterial, .motion = physics::Motion::Fixed};
    if (form.model && collision != things::CollisionShape::Box && meshes_) {
        if (const auto entry = meshes_->find(form.model->file)) {
            const std::uint64_t effective_mask = entry->tri_parts.empty() ? 0U : disabled_parts_mask;
            const MeshKey key{form.model->file, effective_mask};
            auto made = mesh_ids_.find(key);
            if (made == mesh_ids_.end()) {
                if (hulls() >= kMostHulls) {
                    return std::nullopt;
                }
                const physics::ShapeId number{static_cast<std::uint16_t>(kFirstHull + hulls())};
                std::vector<std::uint32_t> filtered;
                std::span<const std::uint32_t> use_indices = entry->indices;
                if (effective_mask != 0U) {
                    filtered.reserve(entry->indices.size());
                    const std::size_t tris = entry->tri_parts.size();
                    for (std::size_t t = 0; t < tris; ++t) {
                        const auto pid = entry->tri_parts[t];
                        if (pid > 0U && pid < 64U && ((effective_mask >> pid) & 1ULL) != 0U) {
                            continue;
                        }
                        filtered.push_back(entry->indices[t * 3U]);
                        filtered.push_back(entry->indices[t * 3U + 1U]);
                        filtered.push_back(entry->indices[t * 3U + 2U]);
                    }
                    use_indices = filtered;
                }
                if (!use_indices.empty() &&
                    world.add_mesh(number, entry->points, use_indices) == physics::Refusal::None) {
                    made = mesh_ids_.emplace(key, number).first;
                }
            }
            if (made != mesh_ids_.end()) {
                kind.shape = made->second;
                kind.scale = size;
                const auto* header = world.find_mesh(made->second);
                const physics::Real3 mid =
                    header != nullptr ? physics::Real3{header->middle.x * size.x,
                                                       header->middle.y * size.y,
                                                       header->middle.z * size.z}
                                      : physics::Real3{};
                return Solid{.kind = kind, .middle = mid};
            }
        }
    }
    if (form.shape == things::Shape::Box || form.shape == things::Shape::Ball) {
        kind.shape = form.shape == things::Shape::Box ? kUnitBox : kUnitBall;
        kind.scale = size;
        return Solid{.kind = kind};
    }
    const Size key{form.shape, {form.size.x, form.size.y, form.size.z}};
    auto made = hulls_.find(key);
    if (made == hulls_.end()) {
        if (hulls() >= kMostHulls) {
            return std::nullopt;
        }
        const physics::ShapeId number{static_cast<std::uint16_t>(kFirstHull + hulls())};
        if (world.add(number, corners(form, size * 0.5F)) != physics::Refusal::None) {
            return std::nullopt;
        }
        made = hulls_.emplace(key, number).first;
    }
    kind.shape = made->second;
    const auto* hull = world.find_hull(made->second);
    return Solid{.kind = kind, .middle = hull->middle, .turn = hull->turn};
}

std::optional<PlacedShapes::Solid> PlacedShapes::dynamic(physics::WorldState& world,
                                                         const things::ThingForm& form,
                                                         things::CollisionShape collision,
                                                         std::uint64_t disabled_parts_mask) {
    auto made = solid(world, form, collision, disabled_parts_mask);
    if (!made) {
        return std::nullopt;
    }
    const auto metres = form.size.metres();
    const float volume = std::max(0.001F, metres.x * metres.y * metres.z);
    // Approximate bulk density (kg/m^3) per material, scaled for playable virtual-world handling.
    float density = 60.0F;
    switch (form.material) {
        case things::Material::Stone: density = 140.0F; break;
        case things::Material::Wood: density = 50.0F; break;
        case things::Material::Metal: density = 200.0F; break;
        case things::Material::Glass: density = 90.0F; break;
        case things::Material::Rubber: density = 40.0F; break;
        case things::Material::Ice: density = 60.0F; break;
        case things::Material::Cloth: density = 15.0F; break;
    }
    made->kind.motion = physics::Motion::Free;
    made->kind.kilograms = std::clamp(volume * density, 0.25F, 2000.0F);
    return made;
}

std::vector<physics::Real3> PlacedShapes::corners(const things::ThingForm& form,
                                                  const physics::Real3& half) {
    std::vector<physics::Real3> all;
    switch (form.shape) {
        case things::Shape::Cylinder:
            add_ring(all, half, -half.y);
            add_ring(all, half, half.y);
            break;
        case things::Shape::Cone:
            add_ring(all, half, -half.y);
            all.push_back({0.0F, half.y, 0.0F});
            break;
        default:
            // From the lowest edge at -z to the highest at +z.
            for (const auto x : {-half.x, half.x}) {
                all.push_back({x, -half.y, -half.z});
                all.push_back({x, -half.y, half.z});
                all.push_back({x, half.y, half.z});
            }
    }
    return all;
}

}  // namespace vw::loose
