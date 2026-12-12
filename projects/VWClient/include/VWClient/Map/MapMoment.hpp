#pragma once

#include <VWClient/Render/WorldMoment.hpp>
#include <VWClientCore/Map/MapLens.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <simd/simd.h>

#include <optional>

namespace vw::client {

/// What the map needs to know in one frame.
struct MapMoment {
    const WorldMoment& world;
    simd_float4x4 world_from_room;
    simd_float4x4 room_from_head;
    /// As in VWSceneUniforms.
    simd_float2 ground_offset;

    /// The place that the player marked, from the origin.
    [[nodiscard]] std::optional<MapLens::Place> marked() const {
        if (!world.large_map.mark) {
            return std::nullopt;
        }
        const auto offset = offset_between(world.origin, *world.large_map.mark);
        return MapLens::Place{offset.x(), offset.z()};
    }
};

}  // namespace vw::client
