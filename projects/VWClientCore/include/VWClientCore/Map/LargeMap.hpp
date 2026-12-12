#pragma once

#include <VWClientCore/Map/MapGrip.hpp>
#include <VWClientCore/Map/MapView.hpp>
#include <VWClientCore/Movement/PinchClaims.hpp>
#include <VWClientCore/View/HeadPose.hpp>
#include <VWClientCore/View/RoundTarget.hpp>

#include <array>
#include <cstdint>
#include <optional>

namespace vw::client {

/// The large map. It stays in the room where it opened, in front of the player, until
/// they pinch its closing mark, or briefly pinch beside it.
class LargeMap {
public:
    static constexpr float kMetresAway = 1.5F;
    static constexpr float kBelowEyesMetres = 0.08F;
    static constexpr float kRadiusMetres = 0.55F;
    /// Where the closing mark is, and how large, in radii of the map.
    static constexpr MapPoint kClosingMark{0.0F, -1.14F};
    static constexpr float kClosingSize = 0.1F;

    /// `head` is in the player's room, and `here` where the player stands in the world.
    void open(const HeadPose& head, const wire::WorldPosition& here);

    /// Call once a frame, before anyone else reads the pinches.
    void update(PinchClaims& pinches, float seconds);

    [[nodiscard]] bool is_open() const { return view_.has_value(); }
    /// What it shows. Empty while it is closed.
    [[nodiscard]] const std::optional<MapView>& view() const { return view_; }
    /// Where it hangs in the player's room.
    [[nodiscard]] const RoundTarget& target() const { return target_; }

    /// The place in the world that the player pinched for long, once.
    [[nodiscard]] std::optional<wire::WorldPosition> take_asked_place();

    /// The hand that may become a long pinch.
    [[nodiscard]] MapGrip::Hold hold() const { return view_ ? grip_.hold() : MapGrip::Hold{}; }

    void close() { view_.reset(); }

private:
    /// A pinch beside the map. When it ends soon, the hand still where it was, it closes
    /// the map; otherwise the player walks with it.
    struct Beside {
        Pinch start;
        float seconds = 0.0F;
        bool has_moved = false;
    };

    void begin(const Pinch& pinch, PinchClaims& pinches);
    void watch_beside(const HeldPinches& held, float seconds);

    std::optional<MapView> view_;
    RoundTarget target_;
    MapGrip grip_;
    std::optional<Beside> beside_;
    std::optional<wire::WorldPosition> asked_;
    /// The highest pinch number seen, as they count up.
    std::uint32_t newest_ = 0;
};

}  // namespace vw::client
