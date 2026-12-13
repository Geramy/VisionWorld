#pragma once

#include <VWClientCore/World/Scene.hpp>
#include <VWShared/Avatar/Vector3.hpp>

namespace vw::client {

/// What a scene that begins somewhere else does to the numbers in it. Every place stays where
/// it is in the world, so nobody sees anything of it. The two lie so near to each other that
/// their axes lean by less than a thousandth of a degree; directions may stay as they are.
class SceneMove {
public:
    /// The scene was `before` and is `now`.
    [[nodiscard]] static SceneMove between(const Scene& before, const Scene& now) { return {before, now}; }

    [[nodiscard]] const Scene& now() const { return now_; }

    /// A place of the old scene in the new one.
    [[nodiscard]] avatar::Vector3 operator()(const avatar::Vector3& place) const {
        const auto& frame = now_.frame();
        const auto moved = by_ + frame.turn_from(before_.frame().turn_to({place.x, place.y, place.z}));
        return {static_cast<float>(moved.x), static_cast<float>(moved.y), static_cast<float>(moved.z)};
    }
    [[nodiscard]] wire::Vec3 operator()(const wire::Vec3& place) const {
        const auto moved = (*this)(avatar::Vector3{place.x(), place.y(), place.z()});
        return {moved.x, moved.y, moved.z};
    }

    /// For those who keep places of the scene.
    void tell(auto&... keepers) const { (keepers.carry(*this), ...); }

private:
    SceneMove(const Scene& before, const Scene& now)
        : before_(before), now_(now), by_(now.frame().from(before.frame().origin())) {}

    Scene before_;
    Scene now_;
    globe::Vector by_;
};

}  // namespace vw::client
