#pragma once

#include <VWSchemas/movement/Poses_generated.h>
#include <VWShared/Avatar/TrackedBody.hpp>
#include <VWShared/Core/Ids.hpp>

#include <cstdint>
#include <optional>

namespace vw::avatar {

/// A tracked body in half as many bytes, for people who see many others. Wrists are right to
/// about a centimetre, and all joints of a finger bend by the same angle.
struct CoarsePoseWire {
    static constexpr std::uint32_t kMostAge = 63;

    /// `age` is in ticks before the packet; see wire::CoarsePose.
    static wire::CoarsePose write(PlayerId player, std::uint32_t age, const TrackedBody& body);
    [[nodiscard]] static std::uint32_t age_of(const wire::CoarsePose& pose) { return pose.hands() >> 2U; }
    /// Empty for what is no pose. Other limits than those of the numbers are for whoever
    /// hears it from a stranger; see PoseWire.
    static std::optional<TrackedBody> read(const wire::CoarsePose& pose);
};

}  // namespace vw::avatar
