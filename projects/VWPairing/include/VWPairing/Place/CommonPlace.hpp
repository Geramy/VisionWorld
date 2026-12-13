#pragma once

#include <VWPairing/Place/SharedSight.hpp>

#include <optional>
#include <span>

namespace vw::pairing {

/// How the phone's room lies in the glasses' room. Both devices know where up is, so the rooms
/// differ only in a turn around the upright axis and in where they begin.
class CommonPlace {
public:
    static constexpr std::size_t kFewestSights = 5;

    /// Nothing when the sights are too few or do not agree.
    [[nodiscard]] static std::optional<CommonPlace> find(std::span<const SharedSight> sights);

    /// Takes a pose in the phone's room to the glasses' room.
    [[nodiscard]] Pose to_glasses(const Pose& in_phone_room) const { return phone_room_ * in_phone_room; }

    /// How far the sights were from each other, in metres and radians: the usual distance from
    /// their middle. An error that all of them share does not show here.
    [[nodiscard]] float spread_metres() const { return spread_metres_; }
    [[nodiscard]] float spread_radians() const { return spread_radians_; }

private:
    Pose phone_room_;
    float spread_metres_ = 0.0F;
    float spread_radians_ = 0.0F;
};

}  // namespace vw::pairing
