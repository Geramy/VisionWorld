#pragma once

#include <VWShared/Avatar/Rotation.hpp>
#include <VWShared/Avatar/Vector3.hpp>

namespace vw::client {

/// How something stands in the scene: turned first, then moved there.
struct SceneStand {
    [[nodiscard]] constexpr avatar::Vector3 place_of(const avatar::Vector3& inside) const {
        return turn.turn(inside) + place;
    }
    /// The way back.
    [[nodiscard]] constexpr avatar::Vector3 inside_of(const avatar::Vector3& in_scene) const {
        return turn.inverse().turn(in_scene - place);
    }

    avatar::Vector3 place;
    avatar::Rotation turn;
};

}  // namespace vw::client
