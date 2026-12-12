#pragma once

#include <VWClientCore/Map/MapLens.hpp>
#include <VWClientCore/Options/HoldStill.hpp>
#include <VWClientCore/Movement/HeldPinches.hpp>
#include <VWClientCore/View/RoundTarget.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace vw::client {

/// Reads the hands that hold the large map. One hand pulls the land along, two hands
/// spread or squeeze it, and a hand that holds still asks what can be done there.
class MapGrip {
public:
    /// A hand moves this far before it pulls. Less is a hand that holds still.
    static constexpr float kStillMetres = 0.015F;
    static constexpr float kLongSeconds = HoldStill::kHoldSeconds;
    /// The land moves further than the hand, so that nobody has to reach far.
    static constexpr float kPullGain = 2.0F;

    struct Change {
        MapPoint pull{};
        float zoom = 1.0F;
        /// Where a long pinch points, once.
        std::optional<MapPoint> long_pinch{};
    };

    /// Takes a pinch that began on `map`, at `spot`.
    void grab(const Pinch& pinch, const RoundTarget::Spot& spot);

    /// Call once a frame. Pinches that nobody gave to grab() do not count.
    [[nodiscard]] Change update(const HeldPinches& held, const RoundTarget& map, float seconds);

    /// The hand that holds still and is not done yet.
    struct Hold {
        float seconds = 0.0F;
        std::optional<Ray> ray;
    };
    [[nodiscard]] Hold hold() const;

private:
    struct Hand {
        Pinch start;
        Pinch now;
        MapPoint spot;
        float seconds = 0.0F;
        bool is_pulling = false;
        bool is_spent = false;
    };

    void let_go(const HeldPinches& held);
    [[nodiscard]] Change pull_with_one(Hand& hand, const Pinch& now, const RoundTarget& map,
                                       float seconds);
    [[nodiscard]] Change pull_with_two(const std::array<Pinch, 2>& now, const RoundTarget& map);

    /// The second is there only while the first is.
    std::array<std::optional<Hand>, 2> hands_;
};

}  // namespace vw::client
