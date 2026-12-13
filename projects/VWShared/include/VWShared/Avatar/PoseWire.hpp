#pragma once

#include <VWSchemas/movement/Pose_generated.h>
#include <VWShared/Avatar/TrackedBody.hpp>

#include <cstdint>
#include <optional>

namespace vw::avatar {

/// A tracked body as it is sent.
struct PoseWire {
    /// Others ignore people whose eyes or hands are further away than this, as they come from
    /// strangers.
    static constexpr float kMaxLeanMetres = 1.2F;
    static constexpr float kMinEyeMetres = 0.2F;
    static constexpr float kMaxEyeMetres = 2.6F;
    static constexpr float kMaxReachMetres = 1.4F;

    /// Brings what is out of these limits back into them, so that somebody who lies down is
    /// still seen. Whoever has no turn at all is refused.
    static wire::Pose write(std::uint32_t time_ms, const TrackedBody& body);
    /// Empty unless a person could hold themselves like that.
    static std::optional<TrackedBody> read(const wire::Pose& pose);
};

}  // namespace vw::avatar
