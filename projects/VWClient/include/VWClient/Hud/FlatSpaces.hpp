#pragma once

#include <VWClient/Hud/FlatSpace.h>
#include <VWClient/Render/EyePicture.hpp>

namespace vw::client {

/// Makes the spaces of a frame.
struct FlatSpaces {
    /// Metres from the middle between the eyes: x to the right, y up and -z ahead. Only the
    /// eyes decide, so nothing in it can tremble or fall behind when the head moves.
    [[nodiscard]] static VWFlatSpace view(const EyePicture& picture);

    /// Metres in the player's room.
    [[nodiscard]] static VWFlatSpace room(const EyePicture& picture,
                                          const simd_float4x4& room_from_head);

    /// For all flat things that follow.
    static void bind(id<MTLRenderCommandEncoder> encoder, const VWFlatSpace& space);
};

}  // namespace vw::client
