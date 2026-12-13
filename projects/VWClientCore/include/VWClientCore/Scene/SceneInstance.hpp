#pragma once

#include <VWShared/Avatar/Rotation.hpp>
#include <VWShared/Avatar/Vector3.hpp>

#include <cstdint>

namespace vw::client {

/// A thing as the shader reads it. In Metal: packed_float3, uint, float4, packed_float3, uint.
struct SceneInstance {
    [[nodiscard]] bool operator==(const SceneInstance&) const = default;

    /// Metres from the origin of the scene.
    avatar::Vector3 place;
    std::uint32_t record;
    avatar::Rotation turn;
    /// Before it is turned.
    avatar::Vector3 size;
    std::uint32_t color;
};
static_assert(sizeof(SceneInstance) == 48);

}  // namespace vw::client
