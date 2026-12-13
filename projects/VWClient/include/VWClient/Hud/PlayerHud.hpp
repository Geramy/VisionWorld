#pragma once

#include <VWClient/Hud/ViewPlace.hpp>
#include <VWClientCore/Hud/HudBoard.hpp>
#include <VWClientCore/Hud/HudFollow.hpp>
#include <VWClientCore/Hud/HudWake.hpp>
#include <VWClientCore/Options/BoardFit.hpp>
#include <VWClientCore/View/HeadPose.hpp>
#include <VWClientCore/View/RoundTarget.hpp>

#include <simd/simd.h>

#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace vw::client {

/// What is fixed in the player's own view, at the points that HudSpots names. Launch with
/// "-ShowHud NO" to hide all but warnings, with "-ButtonsAtSides YES" to have the buttons and
/// the map at the sides and not in a row below the middle, and with "-HudSide 30" to have
/// them nearer to the middle; HudFrame::side says how near. "-HideButtons NO" keeps the row
/// from resting while nobody uses it.
class PlayerHud {
public:
    PlayerHud();

    /// `shown_at` is when the player sees the frame, in seconds. The head only matters for
    /// what they aim at.
    void begin_frame(const simd_float4x4& room_from_head, double shown_at);

    /// Keeps everything where all eyes see it whole.
    void fit(std::span<const EyeWindow> eyes);

    /// For a device with another view than a headset.
    void lay_out(const HudLayout& layout, const HudFrame& frame) {
        frame_ = frame;
        board_.lay_out(layout, frame);
    }
    [[nodiscard]] const HudFrame& frame() const { return frame_; }

    void put(const HudItem& item) { board_.put(item); }
    void take_off(std::string_view name, HudOwner owner = {}) { board_.take_off(name, owner); }

    /// In the view. Empty while it is not shown.
    [[nodiscard]] std::optional<ViewPlace> place_of(std::string_view name,
                                                    HudOwner owner = {}) const;

    /// The same for something round, but in the player's room, like their pinches.
    [[nodiscard]] std::optional<RoundTarget> target_of(std::string_view name, float radius,
                                                       HudOwner owner = {}) const;

    /// False while the player hides all that may be hidden.
    [[nodiscard]] bool is_shown() const { return board_.is_shown(); }

    [[nodiscard]] const HudLayout& layout() const { return board_.layout(); }

    /// How much there is of the things in the row, from 0 while it rests to 1.
    [[nodiscard]] float awake() const { return awake_; }
    /// Call in each frame in which the player uses something in the row.
    void wake() { is_used_ = true; }

    /// The way from the eyes along which something in the room is seen now.
    [[nodiscard]] simd_float3 in_view(const wire::Vec3& direction) const;

    /// For options that hang beside things in the world.
    [[nodiscard]] BoardFit board_fit() const;

    /// Where the head is in the player's room.
    [[nodiscard]] const HeadPose& head() const { return head_; }

    /// Since the last frame, but never long, so that nothing jumps.
    [[nodiscard]] float seconds() const { return seconds_; }

private:
    HudBoard board_;
    HudFrame frame_;
    /// What the frame was made for.
    std::vector<EyeWindow> eyes_;
    float wished_side_ = 0.0F;
    bool is_at_sides_ = false;
    HudFollow follow_;
    HudWake wake_;
    float awake_ = 1.0F;
    bool is_used_ = false;
    /// Turns what follows the view into the view.
    simd_float3x3 view_from_follow_ = matrix_identity_float3x3;
    HeadPose head_;
    simd_float4x4 room_from_head_ = matrix_identity_float4x4;
    double shown_at_ = 0.0;
    float seconds_ = 0.0F;
};

}  // namespace vw::client
