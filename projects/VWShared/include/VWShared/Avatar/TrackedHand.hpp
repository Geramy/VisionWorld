#pragma once

#include <VWShared/Avatar/Rotation.hpp>
#include <VWShared/Avatar/Vector3.hpp>

#include <array>
#include <cstddef>

namespace vw::avatar {

/// One hand as cameras see it, in the axes and from the origin of TrackedBody.
struct TrackedHand {
    /// Four angles for each of index, middle, ring and little finger: how far the first
    /// joint bends, how far it spreads towards the thumb, and how far the second and third
    /// bend. Then both for each of the three joints of the thumb. All in radians, 0 in the
    /// rest pose, and the same for both hands.
    static constexpr std::size_t kFingerAngles = 22;
    static constexpr std::size_t kThumb = 16;

    Vector3 wrist{};
    /// Compared with the rest pose, in which the arms point to the sides, palms down.
    Rotation turn{};
    /// From the wrist. Nothing when nobody knows where the elbow is.
    Vector3 to_elbow{};
    std::array<float, kFingerAngles> fingers{};

    friend bool operator==(const TrackedHand&, const TrackedHand&) = default;
};

}  // namespace vw::avatar
