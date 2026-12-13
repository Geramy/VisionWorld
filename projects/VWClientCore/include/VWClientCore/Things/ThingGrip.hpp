#pragma once

#include <VWShared/Avatar/Vector3.hpp>
#include <VWShared/Things/Thing.hpp>

#include <cstdint>

namespace vw::client {

/// What a hand changes about a thing that it holds.
enum class GripWay : std::uint8_t {
    Move,
    Turn,
    Size,
};

/// A thing in a hand that pinches. All directions are those of the thing's city, in metres.
class ThingGrip {
public:
    /// Half a metre of the hand, to the side, turns a thing once around.
    static constexpr float kMetresForATurn = 0.5F;
    /// So far up, the hand makes a thing twice as large, and as far down half as large.
    static constexpr float kMetresForDouble = 0.15F;
    /// What is further away than this moves further than the hand.
    static constexpr float kArmMetres = 0.6F;
    static constexpr float kMostGain = 20.0F;

    /// `to_thing` goes there from the player's eyes.
    ThingGrip(GripWay way, const things::Thing& thing, const avatar::Vector3& to_thing);

    /// The thing after the hand went so far since it pinched.
    [[nodiscard]] things::Thing moved(const avatar::Vector3& hand) const;

private:
    [[nodiscard]] things::Thing placed(const avatar::Vector3& hand) const;
    [[nodiscard]] things::Thing turned(const avatar::Vector3& hand) const;
    [[nodiscard]] things::Thing sized(const avatar::Vector3& hand) const;

    GripWay way_;
    things::Thing thing_;
    float gain_ = 1.0F;
    /// Level, as the player sees it.
    avatar::Vector3 right_;
};

}  // namespace vw::client
