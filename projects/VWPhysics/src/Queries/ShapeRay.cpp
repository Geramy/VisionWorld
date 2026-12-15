#include <VWPhysics/Queries/ShapeRay.hpp>

#include <VWPhysics/Contacts/MeshKernelMath.hpp>

#include <cmath>

namespace vw::physics {
namespace {

constexpr float kNothing = 1.0e-12F;

/// Cuts the part of a ray that lies behind every plane so far, after Cyrus and Beck,
/// Generalized Two- and Three-Dimensional Clipping (1978).
class Cutter {
public:
    explicit Cutter(const Ray& ray) : ray_(ray) {}

    /// Inside is where `normal`.dot(point) <= `reach`. False when nothing is left.
    [[nodiscard]] bool cut(const Real3& normal, float reach) {
        const auto outside = normal.dot(ray_.from) - reach;
        const auto leaving = normal.dot(ray_.way);
        if (leaving == 0.0F) {
            return outside <= 0.0F;
        }
        const auto part = -outside / leaving;
        if (leaving < 0.0F) {
            if (part > first_) {
                first_ = part;
                normal_ = normal;
                has_entered_ = true;
            }
        } else if (part < last_) {
            last_ = part;
        }
        return first_ <= last_;
    }
    [[nodiscard]] std::optional<RayHit> hit() const {
        return has_entered_ ? std::optional{RayHit{first_, normal_}} : std::nullopt;
    }

private:
    const Ray& ray_;
    float first_ = 0.0F;
    float last_ = 1.0F;
    Real3 normal_;
    bool has_entered_ = false;
};

[[nodiscard]] std::optional<RayHit> box(const Real3& half, const Ray& ray) {
    Cutter cutter{ray};
    const bool is_hit = cutter.cut({1.0F, 0.0F, 0.0F}, half.x) &&
                        cutter.cut({-1.0F, 0.0F, 0.0F}, half.x) &&
                        cutter.cut({0.0F, 1.0F, 0.0F}, half.y) &&
                        cutter.cut({0.0F, -1.0F, 0.0F}, half.y) &&
                        cutter.cut({0.0F, 0.0F, 1.0F}, half.z) &&
                        cutter.cut({0.0F, 0.0F, -1.0F}, half.z);
    return is_hit ? cutter.hit() : std::nullopt;
}

[[nodiscard]] std::optional<RayHit> hull(const Hull& made, float size, const Ray& ray) {
    Cutter cutter{ray};
    for (std::uint32_t i = 0; i < made.side_count; ++i) {
        const auto& side = made.sides[i];
        const auto reach = side.normal.dot(made.corners[side.corners[0]]) * size;
        if (!cutter.cut(side.normal, reach)) {
            return std::nullopt;
        }
    }
    return cutter.hit();
}

[[nodiscard]] std::optional<RayHit> ball(const Real3& middle, float radius, const Ray& ray) {
    const auto from = ray.from - middle;
    const auto a = ray.way.dot(ray.way);
    const auto b = from.dot(ray.way);
    const auto c = from.dot(from) - radius * radius;
    // Inside already, or on the way out.
    if (c <= 0.0F || b >= 0.0F || a < kNothing) {
        return std::nullopt;
    }
    // Measured across from the nearest point, so that far rays stay exact.
    const auto nearest = from - ray.way * (b / a);
    const auto left = radius * radius - nearest.dot(nearest);
    if (left < 0.0F) {
        return std::nullopt;
    }
    const auto part = -b / a - std::sqrt(left / a);
    if (part > 1.0F) {
        return std::nullopt;
    }
    return RayHit{part, (from + ray.way * part) * (1.0F / radius)};
}

/// Standing along y: the tube first, then whichever end is hit.
[[nodiscard]] std::optional<RayHit> capsule(float half, float radius, const Ray& ray) {
    const auto& from = ray.from;
    const auto& way = ray.way;
    const auto along = from.y < -half ? -half : (from.y > half ? half : from.y);
    const Real3 beside{from.x, from.y - along, from.z};
    if (beside.dot(beside) <= radius * radius) {
        return std::nullopt;
    }
    const Ray flat{{from.x, 0.0F, from.z}, {way.x, 0.0F, way.z}};
    if (const auto tube = ball({}, radius, flat)) {
        const auto height = from.y + way.y * tube->part;
        if (std::fabs(height) <= half) {
            return tube;
        }
    }
    const auto low = ball({0.0F, -half, 0.0F}, radius, ray);
    const auto high = ball({0.0F, half, 0.0F}, radius, ray);
    if (low && high) {
        return low->part < high->part ? low : high;
    }
    return low ? low : high;
}

}  // namespace

std::optional<RayHit> ShapeRay::cast(const Shape& shape, Hulls hulls, const Turn& turn,
                                     const Ray& ray, Meshes meshes) {
    const auto back = turn.back();
    const Ray own{back.apply(ray.from), back.apply(ray.way)};
    auto hit = [&]() -> std::optional<RayHit> {
        switch (shape.sort) {
            case ShapeSort::Ball: return ball({}, shape.radius, own);
            case ShapeSort::Box: return box(shape.half, own);
            case ShapeSort::Capsule: return capsule(shape.half.y, shape.radius, own);
            case ShapeSort::Hull: return hull(hulls[shape.hull], shape.radius, own);
            case ShapeSort::Mesh: {
                if (shape.hull >= meshes.headers.size()) {
                    return std::nullopt;
                }
                const auto& header = meshes.headers[shape.hull];
                float part = 0.0F;
                Real3 normal{};
                if (!mesh_ray_bvh(header, meshes.nodes.data(), meshes.triangles.data(),
                                  mesh_scale(shape, header), own.from, own.way, part, normal)) {
                    return std::nullopt;
                }
                return RayHit{part, normal};
            }
        }
        return std::nullopt;
    }();
    if (hit) {
        hit->normal = turn.apply(hit->normal);
    }
    return hit;
}

}  // namespace vw::physics
