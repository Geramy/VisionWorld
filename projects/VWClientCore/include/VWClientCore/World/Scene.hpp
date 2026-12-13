#pragma once

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Globe/LocalFrame.hpp>

namespace vw::client {

/// What the app draws lies in metres around some place on the planet: x to the right, y up and
/// -z ahead, along straight axes that touch the level of the sea there. This is the only one
/// who knows how to get from there to the world and back.
class Scene {
public:
    /// Somewhere on the sea, until a better place is known.
    Scene() : Scene(position_of(globe::Place::above({0.0, 0.0, 1.0}, 0.0))) {}
    /// Begins at height 0 above or below `place`, and looks north.
    explicit Scene(const wire::WorldPosition& place)
        : frame_(globe::LocalFrame::facing_north(at_sea(place))), begins_(Flat::at(place)) {}

    /// Metres to the east and to the south on land that is rolled out flat, for patterns that
    /// go on everywhere, such as grass and clouds. Nobody can roll out a ball, so these are no
    /// places: they only fit together along the way that the scene moves.
    struct Flat {
        double east = 0.0;
        double south = 0.0;

        /// Two who start near each other get nearly the same pattern.
        [[nodiscard]] static Flat at(const wire::WorldPosition& place) {
            const auto up = place_of(place).up();
            return {globe::Ball::kRadiusMetres * std::atan2(up.x, up.z) * std::hypot(up.x, up.z),
                    -globe::Ball::kRadiusMetres * std::atan2(up.y, std::hypot(up.x, up.z))};
        }
    };

    [[nodiscard]] const globe::LocalFrame& frame() const { return frame_; }
    [[nodiscard]] wire::WorldPosition origin() const { return position_of(frame_.origin()); }
    /// The same in a scene that begins above or below another place, without a jump for anyone
    /// who looks on. See SceneMove.
    [[nodiscard]] Scene moved_to(const wire::WorldPosition& place) const {
        Scene moved{frame_.carried_to(at_sea(place)), begins_};
        const auto left_behind = moved.frame_.from(frame_.origin());
        moved.begins_.east -= left_behind.x;
        moved.begins_.south -= left_behind.z;
        return moved;
    }
    /// Where it begins in such patterns.
    [[nodiscard]] const Flat& begins() const { return begins_; }
    [[nodiscard]] bool operator==(const Scene& other) const {
        return frame_.origin() == other.frame_.origin() && frame_.right() == other.frame_.right();
    }

    /// Where a place in the world is in the scene. What is far away lies lower.
    [[nodiscard]] wire::Vec3 from(const wire::WorldPosition& place) const {
        return small(frame_.from(place_of(place)));
    }
    /// Which place in the world that is.
    [[nodiscard]] wire::WorldPosition at(const wire::Vec3& in_scene) const {
        return position_of(frame_.at(wide(in_scene)));
    }

    /// In the world, directions at a place count from its own north, and speeds go to its own
    /// east, up and south. In the scene they count from its axes.
    [[nodiscard]] float yaw_from(const wire::WorldPosition& place, float yaw) const {
        return yaw_of(frame_.turn_from(north_at(place).turn_to(ahead(yaw))));
    }
    [[nodiscard]] float yaw_at(const wire::WorldPosition& place, float in_scene) const {
        return yaw_in(north_at(place), in_scene);
    }
    /// The same direction in other axes whose place is near.
    [[nodiscard]] float yaw_in(const globe::LocalFrame& axes, float in_scene) const {
        return yaw_of(axes.turn_from(frame_.turn_to(ahead(in_scene))));
    }
    [[nodiscard]] wire::Vec3 speed_from(const wire::WorldPosition& place, const wire::Vec3& speed) const {
        return small(frame_.turn_from(north_at(place).turn_to(wide(speed))));
    }

private:
    Scene(const globe::LocalFrame& frame, const Flat& begins) : frame_(frame), begins_(begins) {}

    [[nodiscard]] static globe::Place at_sea(const wire::WorldPosition& place) {
        return globe::Place::above(place_of(place).up(), 0.0);
    }
    [[nodiscard]] static globe::LocalFrame north_at(const wire::WorldPosition& place) {
        return globe::LocalFrame::facing_north(place_of(place));
    }
    [[nodiscard]] static globe::Vector ahead(float yaw) { return {-std::sin(yaw), 0.0, -std::cos(yaw)}; }
    [[nodiscard]] static float yaw_of(const globe::Vector& ahead) {
        return static_cast<float>(std::atan2(-ahead.x, -ahead.z));
    }
    [[nodiscard]] static globe::Vector wide(const wire::Vec3& v) { return {v.x(), v.y(), v.z()}; }
    [[nodiscard]] static wire::Vec3 small(const globe::Vector& v) {
        return {static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z)};
    }

    globe::LocalFrame frame_;
    Flat begins_;
};

}  // namespace vw::client
