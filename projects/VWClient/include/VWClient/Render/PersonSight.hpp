#pragma once

#include <VWClient/Render/ShaderTypes.h>
#include <VWClient/Render/ViewBounds.hpp>
#include <VWClientCore/Body/BodyMath.hpp>
#include <VWClientCore/Body/Crowd.hpp>
#include <VWShared/Avatar/Skeleton.hpp>

#include <algorithm>
#include <limits>

#include <simd/simd.h>

namespace vw::client {

/// How near somebody is, and whether they can be seen at all.
struct PersonSight {
    /// From the eye to the nearest part of somebody, for a life-size person.
    [[nodiscard]] static float metres_to(const VWAvatar& avatar, simd_float3 eye) {
        const auto up = std::clamp(eye.y - avatar.position.y, 0.0F, avatar::Skeleton::kEyeHeightMetres * avatar.scale);
        return simd_distance(avatar.position + simd_float3{0, up, 0}, eye) / avatar.scale;
    }

    /// From the eye to the nearest of their face and hands, in the same way. Others decide where
    /// these are, so nothing keeps them from coming to the player's own face.
    [[nodiscard]] static float metres_to_reach(const Crowd::Person& person, simd_float3 eye) {
        auto nearest = std::numeric_limits<float>::max();
        const auto look_at = [&](const avatar::Vector3& part) {
            nearest = std::min(nearest, body::length(part - person.place.to_body({eye.x, eye.y, eye.z})));
        };
        look_at(person.tracked->eyes);
        for (const auto& hand : {person.tracked->left, person.tracked->right}) {
            if (hand) {
                look_at(hand->wrist);
            }
        }
        return nearest;
    }

    [[nodiscard]] static bool may_see(const ViewBounds& bounds, const Crowd::Person& person) {
        const auto& feet = person.place.feet;
        const auto size = person.place.scale;
        const simd_float3 centre{feet.x, feet.y, feet.z};
        return bounds.may_see(centre - simd_float3{0.9F, 0.3F, 0.9F} * size,
                              centre + simd_float3{0.9F, 2.1F, 0.9F} * size);
    }
};

}  // namespace vw::client
