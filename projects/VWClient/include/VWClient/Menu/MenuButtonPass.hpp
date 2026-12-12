#pragma once

#include <VWClient/Hud/RoundButtonPass.hpp>
#include <VWClientCore/View/RoundTarget.hpp>

#include <simd/simd.h>

#include <optional>

namespace vw::client {

/// Draws the button that opens the menu: a round one with three lines, at a fixed place
/// in the player's view. MenuButtonLook has its size and place.
class MenuButtonPass {
public:
    explicit MenuButtonPass(const PipelineFactory& factory) : drawing_(factory) {}

    /// `pressed` is from 0 to 1.
    void encode(id<MTLRenderCommandEncoder> encoder, const simd_float4x4& room_from_head,
                const simd_float4x4& world_from_room, float pressed);

    /// The button in the player's room, as last drawn.
    [[nodiscard]] const std::optional<RoundTarget>& target() const { return target_; }

private:
    RoundButtonPass drawing_;
    std::optional<RoundTarget> target_;
};

}  // namespace vw::client
