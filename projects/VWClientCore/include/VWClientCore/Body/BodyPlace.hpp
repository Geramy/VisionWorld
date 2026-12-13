#pragma once

#include <VWClientCore/Body/BodyMath.hpp>

namespace vw::client {

/// Where a body stands in the world, and how large it is.
struct BodyPlace {
    /// On the ground below the hips, or in the air during a jump.
    avatar::Vector3 feet{};
    /// The world's: 0 looks along -z.
    float yaw = 0.0F;
    /// Metres in the world for each metre of the body.
    float scale = 1.0F;

    /// The skeleton looks along z and the world's people along -z.
    [[nodiscard]] float turn() const { return yaw + body::kPi; }

    [[nodiscard]] avatar::Vector3 to_world(const avatar::Vector3& in_body) const {
        return feet + body::about_y(turn()).turn(in_body) * scale;
    }
    [[nodiscard]] avatar::Vector3 to_body(const avatar::Vector3& in_world) const {
        return body::about_y(-turn()).turn(in_world - feet) * (1.0F / scale);
    }
};

}  // namespace vw::client
