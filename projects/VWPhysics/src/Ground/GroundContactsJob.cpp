#include <VWPhysics/Contacts/Surface.hpp>
#include <VWPhysics/Ground/GroundContactsJob.hpp>
#include <VWPhysics/Ground/GroundTouch.hpp>

#include <array>

namespace vw::physics {
namespace {

using Manifolds = std::array<Manifold, GroundTouch::kMostManifolds>;

/// Takes over what held the thing on the most similar slope.
void remember(Manifold& now, std::span<const Manifold> before) {
    constexpr float kSameSlope = 0.9F;
    const Manifold* best = nullptr;
    auto most = kSameSlope;
    for (const auto& old : before) {
        const auto alike = old.normal.dot(now.normal);
        if (alike > most) {
            most = alike;
            best = &old;
        }
    }
    if (best != nullptr) {
        now.remember(*best);
    }
}

}  // namespace

void GroundContactsJob::work(const Share& share) const {
    for (auto i = share.first; i < share.last; ++i) {
        const auto slot = slots[i];
        auto& body = bodies[slot];
        const auto& seat = shelf.seat(slot);
        const auto kept = manifolds.subspan(
            std::size_t{body.ground_row} * GroundTouch::kMostManifolds, GroundTouch::kMostManifolds);
        const auto travel = (flights[slot].speed + gains[slot].speed * seconds) * seconds;
        GroundTouch touch{body.shape, hulls, stands[slot].turn, stands[slot].place, travel};
        if (!body.is_waiting) {
            for (std::uint32_t k = 0; k < seat.count; ++k) {
                const auto& patch = shelf.patch(seat.patches[k]);
                touch.look_at(patch, GroundShelf::number_of(patch.window));
            }
        }
        Manifolds found;
        const auto count = touch.write(found);
        const auto before = kept.first(body.ground_count);
        const auto surface =
            Surface::between(materials[static_cast<std::size_t>(body.material)], ground);
        for (std::uint32_t k = 0; k < count; ++k) {
            surface.write_to(found[k], body.shape.is_round() ? body.shape.radius : 0.0F);
            remember(found[k], before);
        }
        for (std::uint32_t k = 0; k < count; ++k) {
            kept[k] = found[k];
        }
        body.ground_count = count;
    }
}

}  // namespace vw::physics
