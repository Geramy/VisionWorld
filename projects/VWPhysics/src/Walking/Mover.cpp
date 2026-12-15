#include <VWPhysics/Contacts/ShapeTouch.hpp>
#include <VWPhysics/Core/Moving.hpp>
#include <VWPhysics/Walking/Mover.hpp>

#include <algorithm>
#include <cmath>

namespace vw::physics {
namespace {

/// So far somebody stays away from a wall.
constexpr float kSkin = 0.01F;

[[nodiscard]] Real3 size_of(const Real3& v) {
    return {std::fabs(v.x), std::fabs(v.y), std::fabs(v.z)};
}

}  // namespace

Mover::Mover(const WorldState& world, const PersonSize& size, const globe::Vector& up)
    : world_(world), size_(size), up_(Real3::from(up)), upright_(Turn::upright(up_)) {
    const auto straight = std::max(size.height - size.step_up - 2.0F * size.radius, 0.0F);
    body_ = Shape::capsule(0.5F * straight, size.radius);
    middle_height_ = size.height - size.radius - 0.5F * straight;
}

Real3 Mover::allowed(const globe::Place& feet, const Real3& step) {
    // Short enough that what was found at its start is still true at its end.
    const auto longest = 0.5F * size_.radius;
    constexpr int kMostPieces = 16;
    const auto wanted = std::ceil(step.length() / longest);
    const auto pieces = std::clamp(static_cast<int>(wanted), 1, kMostPieces);
    const auto piece = step * (1.0F / static_cast<float>(pieces));
    Real3 gone;
    for (int i = 0; i < pieces; ++i) {
        look_around(moved_on(feet, gone), piece.length());
        gone += Slide::along(piece, barriers_);
    }
    return gone;
}

void Mover::look_around(const globe::Place& feet, float step_metres) {
    barriers_.clear();
    const auto middle = moved_on(feet, up_ * middle_height_);
    const auto margin = step_metres + 2.0F * kSkin;
    const auto around = body_.radius + margin;
    const auto reach = size_of(up_) * body_.half.y + Real3{around, around, around};
    world_.each_near(Bounds::around(middle, reach, reach), [&](const Body& body,
                                                              const Stand& stand) {
        if (!holds_people(body)) {
            return;
        }
        Manifold touch;
        touch.offset = Real3::from(stand.place - middle);
        if (!ShapeTouch::find(body_, upright_, body.shape, stand.turn, world_.hulls(), margin,
                              touch, world_.meshes())) {
            return;
        }
        // A wall that leans still stops people where they are, instead of lifting them.
        const auto away = -touch.normal;
        const auto level = away - up_ * away.dot(up_);
        const auto part = level.length();
        constexpr float kOverhead = 0.1F;
        if (away.dot(up_) > kFlatEnough || part < kOverhead) {
            return;
        }
        auto gap = touch.points[0].gap;
        for (std::uint32_t i = 1; i < touch.count; ++i) {
            gap = std::min(gap, touch.points[i].gap);
        }
        barriers_.push_back({level * (1.0F / part), std::max((gap - kSkin) / part, 0.0F)});
    });
}

std::optional<float> Mover::floor_at(const globe::Place& feet, float down) const {
    const auto metres = size_.step_up + down;
    const auto hit = meet(moved_on(feet, up_ * size_.step_up), up_ * -metres);
    if (!hit || hit->normal.dot(up_) < kFlatEnough) {
        return std::nullopt;
    }
    return size_.step_up - hit->part * metres;
}

float Mover::room_above(const globe::Place& feet, float metres) const {
    // From within the head, as a ray that begins in a ceiling does not see it.
    const auto inside = size_.radius;
    const auto hit = meet(moved_on(feet, up_ * (size_.height - inside)), up_ * (inside + metres));
    return hit ? std::max(hit->part * (inside + metres) - inside, 0.0F) : metres;
}

std::optional<RayHit> Mover::meet(const globe::Place& from, const Real3& way) const {
    std::optional<RayHit> best;
    const Real3 below{std::max(-way.x, 0.0F), std::max(-way.y, 0.0F), std::max(-way.z, 0.0F)};
    const Real3 above{std::max(way.x, 0.0F), std::max(way.y, 0.0F), std::max(way.z, 0.0F)};
    world_.each_near(Bounds::around(from, below, above), [&](const Body& body,
                                                            const Stand& stand) {
        if (!holds_people(body)) {
            return;
        }
        const Ray ray{Real3::from(from - stand.place), way};
        const auto hit = ShapeRay::cast(body.shape, world_.hulls(), stand.turn, ray,
                                        world_.meshes());
        if (hit && (!best || hit->part < best->part)) {
            best = hit;
        }
    });
    return best;
}

}  // namespace vw::physics
