#pragma once

#include <VWShared/Avatar/Vector3.hpp>
#include <VWShared/Core/WorldPosition.hpp>

namespace vw::client {

/// What a scene that begins somewhere else does to the numbers in it. Every place stays where
/// it is in the world, so nobody sees anything of it.
class SceneMove {
public:
    /// The scene began at `before` and now begins at `now`.
    [[nodiscard]] static SceneMove between(const wire::WorldPosition& before, const wire::WorldPosition& now) {
        return {now, offset_between(now, before)};
    }

    /// Where the scene begins now.
    [[nodiscard]] const wire::WorldPosition& origin() const { return origin_; }

    /// A place of the old scene in the new one.
    [[nodiscard]] wire::Vec3 operator()(const wire::Vec3& place) const {
        return {place.x() + by_.x(), place.y() + by_.y(), place.z() + by_.z()};
    }
    [[nodiscard]] avatar::Vector3 operator()(const avatar::Vector3& place) const {
        return place + avatar::Vector3{by_.x(), by_.y(), by_.z()};
    }

    /// For those who keep places of the scene.
    void tell(auto&... keepers) const { (keepers.carry(*this), ...); }

private:
    SceneMove(const wire::WorldPosition& origin, const wire::Vec3& by) : origin_(origin), by_(by) {}

    wire::WorldPosition origin_;
    wire::Vec3 by_;
};

}  // namespace vw::client
