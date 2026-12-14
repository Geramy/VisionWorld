#pragma once

#include <VWClientCore/Map/MapGrip.hpp>
#include <VWClientCore/Map/MapView.hpp>
#include <VWClientCore/Movement/PinchClaims.hpp>
#include <VWClientCore/View/FrontKeeper.hpp>
#include <VWClientCore/View/HeadPose.hpp>
#include <VWClientCore/View/RoundTarget.hpp>

#include <array>
#include <cstdint>
#include <optional>

namespace vw::client {

/// The large map. It opens in front of the player and stays there in the room, until they pinch
/// its closing mark, or briefly pinch beside it. In a headset it comes after a head that turns
/// away from it; see FrontKeeper.
class LargeMap {
public:
    static constexpr float kMetresAway = 1.5F;
    static constexpr float kBelowEyesMetres = 0.08F;
    static constexpr float kRadiusMetres = 0.55F;
    /// Where the closing and zoom marks are, and how large, in radii of the map.
    static constexpr MapPoint kZoomOutMark{-0.28F, -1.14F};
    static constexpr MapPoint kClosingMark{0.0F, -1.14F};
    static constexpr MapPoint kZoomInMark{0.28F, -1.14F};
    static constexpr float kClosingSize = 0.1F;
    static constexpr float kButtonZoomFactor = 2.0F;

    /// `head` is in the player's room, and `here` where the player stands in the world.
    void open(const HeadPose& head, const wire::WorldPosition& here);

    /// Call once a frame, before anyone else reads the pinches. `follows` is the head that the
    /// map comes after, if any.
    void update(PinchClaims& pinches, float seconds, const std::optional<HeadPose>& follows = {});

    [[nodiscard]] bool is_open() const { return view_.has_value(); }
    /// What it shows. Empty while it is closed.
    [[nodiscard]] const std::optional<MapView>& view() const { return view_; }
    /// Where it hangs in the player's room.
    [[nodiscard]] const RoundTarget& target() const { return target_; }

    /// Where on it the player held a pinch still, once.
    [[nodiscard]] std::optional<MapPoint> take_held_spot();

    /// The hand that may become a long pinch.
    [[nodiscard]] MapGrip::Hold hold() const { return view_ ? grip_.hold() : MapGrip::Hold{}; }

    /// Zooms the open map (> 1 zooms in, < 1 zooms out).
    void zoom(float factor) {
        if (view_) {
            view_->zoom(factor);
        }
    }

    void close() { view_.reset(); }

private:
    /// A pinch beside the map. When it ends soon, the hand still where it was, it closes
    /// the map; otherwise the player walks with it.
    struct Beside {
        Pinch start;
        float seconds = 0.0F;
        bool has_moved = false;
    };

    /// The way to a new place in front of the player. It leads round them, not through them.
    struct Glide {
        HeadPose to;
        float seconds = 0.0F;
    };

    void hang_before(const HeadPose& head);
    void follow(const HeadPose& head, bool is_in_use, float seconds);
    void begin(const Pinch& pinch, PinchClaims& pinches);
    void watch_beside(const HeldPinches& held, float seconds);

    std::optional<MapView> view_;
    RoundTarget target_;
    /// The head that it hangs in front of.
    HeadPose before_{};
    FrontKeeper keeper_;
    std::optional<Glide> glide_;
    MapGrip grip_;
    std::optional<Beside> beside_;
    std::optional<MapPoint> held_spot_;
    /// The highest pinch number seen, as they count up.
    std::uint32_t newest_ = 0;
};

}  // namespace vw::client
