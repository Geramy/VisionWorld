#pragma once

#include <VWClient/Render/ViewPlace.hpp>
#include <VWClientCore/Hud/HudBoard.hpp>
#include <VWClientCore/View/HeadPose.hpp>
#include <VWClientCore/View/RoundTarget.hpp>

#include <simd/simd.h>

#include <optional>
#include <string_view>

namespace vw::client {

/// What is fixed in the player's own view, at the points that HudSpots names. Launch with
/// "-ShowHud NO" to hide all but warnings.
class PlayerHud {
public:
    PlayerHud();

    /// Call before anyone asks for a place in the frame, with the head as it is in that
    /// very frame, so that nothing trembles. `shown_at` is when the player
    /// sees it, in seconds.
    void begin_frame(const simd_float4x4& room_from_head, const simd_float4x4& world_from_room,
                     double shown_at);

    void put(const HudItem& item) { board_.put(item); }
    void take_off(std::string_view name, HudOwner owner = {}) { board_.take_off(name, owner); }

    /// Empty while it is not shown.
    [[nodiscard]] std::optional<ViewPlace> place_of(std::string_view name,
                                                    HudOwner owner = {}) const;

    /// The same for something round, but in the player's room, like their pinches.
    [[nodiscard]] std::optional<RoundTarget> target_of(std::string_view name, float radius,
                                                       HudOwner owner = {}) const;

    /// Where the head is in the player's room.
    [[nodiscard]] const HeadPose& head() const { return head_; }

    /// Since the last frame, but never long, so that nothing jumps.
    [[nodiscard]] float seconds() const { return seconds_; }

private:
    HudBoard board_;
    HeadPose head_;
    simd_float4x4 room_from_head_ = matrix_identity_float4x4;
    simd_float4x4 world_from_head_ = matrix_identity_float4x4;
    double shown_at_ = 0.0;
    float seconds_ = 0.0F;
};

}  // namespace vw::client
