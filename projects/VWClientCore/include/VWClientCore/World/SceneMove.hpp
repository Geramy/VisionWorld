#pragma once

#include <VWClientCore/World/Scene.hpp>
#include <VWShared/Avatar/Vector3.hpp>

namespace vw::client {

/// What a scene that begins somewhere else does to the numbers in it. Every place stays where
/// it is in the world, so nobody sees anything of it.
class SceneMove {
public:
    /// The scene was `before` and is `now`.
    [[nodiscard]] static SceneMove between(const Scene& before, const Scene& now) {
        return {now, now.from(before.origin())};
    }

    [[nodiscard]] const Scene& now() const { return now_; }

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
    SceneMove(const Scene& now, const wire::Vec3& by) : now_(now), by_(by) {}

    Scene now_;
    wire::Vec3 by_;
};

}  // namespace vw::client
