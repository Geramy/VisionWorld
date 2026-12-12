#pragma once

#include <VWClient/Hud/FlatSpace.h>

#import <CompositorServices/CompositorServices.h>

namespace vw::client {

/// Makes the spaces of a frame.
struct FlatSpaces {
    /// Metres from the middle between the eyes: x to the right, y up and -z ahead. Only the
    /// eyes decide, so nothing in it can tremble or fall behind when the head moves.
    [[nodiscard]] static VWFlatSpace view(cp_drawable_t drawable);

    /// Metres in the player's room.
    [[nodiscard]] static VWFlatSpace room(cp_drawable_t drawable,
                                          const simd_float4x4& room_from_head);
};

}  // namespace vw::client
