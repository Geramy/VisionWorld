#pragma once

#include <VWClientCore/Loose/ShownThing.hpp>
#include <VWClientCore/Things/ThingAnimBook.hpp>
#include <VWClientCore/Things/ThingsMoment.hpp>
#include <VWClientCore/World/FrameTurn.hpp>
#include <VWClientCore/World/Scene.hpp>
#include <VWLoose/Things/ThingBodyId.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <cmath>
#include <numbers>
#include <optional>
#include <span>

namespace vw::client {

/// World/scene pose for a player currently sitting in a script-defined seat.
struct SeatedPose {
    ThingId thing{};
    std::string seat_id{};
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;
    float yaw = 0.0F;
};

/// Computes the live scene-space pose of `player`'s occupied seat (works for both Fixed and Loose things).
[[nodiscard]] inline std::optional<SeatedPose> find_seated_pose(
    PlayerId player, const ThingAnimBook& anims, const ThingsMoment& things, const Scene& scene,
    std::span<const ShownThing> loose = {}) {
    const auto ref = anims.find_seat_of(player);
    if (!ref) {
        return std::nullopt;
    }
    std::optional<SeatedPose> found;
    things.for_each([&](const land::CityPlace& city, const things::Thing& thing) {
        if (found || thing.id != ref->thing) {
            return;
        }
        const things::CityFrame frame{city};
        wire::Vec3 center = scene.from(frame.world(thing.pose.place));
        const auto q = thing.pose.turn.rotation();
        physics::Turn world_turn = (FrameTurn::of(frame.axes()) * physics::Turn{q.x, q.y, q.z, q.w}).normalized();
        if (thing.hold == things::Hold::Loose && !loose.empty()) {
            if (const auto body = loose::body_id_of(thing.id)) {
                for (const auto& shown : loose) {
                    if (shown.thing == *body) {
                        center = scene.from(position_of(shown.place));
                        world_turn = shown.turn.normalized();
                        break;
                    }
                }
            }
        }
        // Transform the seat's local offset (ox, oy, oz) by the object's live orientation into scene space.
        const auto local_world =
            FrameTurn::of(frame.axes()).back() * world_turn;
        const auto off = local_world.apply({ref->seat.ox, ref->seat.oy, ref->seat.oz});
        const wire::WorldPosition seat_world =
            frame.world(things::ThingPlace::at({0.0F, 0.0F, 0.0F}));
        const wire::Vec3 seat_origin = scene.from(seat_world);
        const wire::Vec3 dx = scene.from(frame.world(things::ThingPlace::at({1.0F, 0.0F, 0.0F})));
        const wire::Vec3 dy = scene.from(frame.world(things::ThingPlace::at({0.0F, 1.0F, 0.0F})));
        const wire::Vec3 dz = scene.from(frame.world(things::ThingPlace::at({0.0F, 0.0F, 1.0F})));
        const float px = center.x() + (dx.x() - seat_origin.x()) * off.x +
                         (dy.x() - seat_origin.x()) * off.y + (dz.x() - seat_origin.x()) * off.z;
        const float py = center.y() + (dx.y() - seat_origin.y()) * off.x +
                         (dy.y() - seat_origin.y()) * off.y + (dz.y() - seat_origin.y()) * off.z;
        const float pz = center.z() + (dx.z() - seat_origin.z()) * off.x +
                         (dy.z() - seat_origin.z()) * off.y + (dz.z() - seat_origin.z()) * off.z;
        // Compute seat forward yaw in scene coordinates.
        constexpr float kRad = std::numbers::pi_v<float> / 180.0F;
        const float sy = std::sin(ref->seat.yaw_deg * kRad);
        const float cy = std::cos(ref->seat.yaw_deg * kRad);
        const auto fwd_local = local_world.apply({-sy, 0.0F, -cy});
        const float fx = (dx.x() - seat_origin.x()) * fwd_local.x + (dz.x() - seat_origin.x()) * fwd_local.z;
        const float fz = (dx.z() - seat_origin.z()) * fwd_local.x + (dz.z() - seat_origin.z()) * fwd_local.z;
        const float yaw = std::atan2(-fx, -fz);
        found = SeatedPose{ref->thing, ref->seat.id, px, py, pz, yaw};
    });
    return found;
}

}  // namespace vw::client
