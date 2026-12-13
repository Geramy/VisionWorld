#pragma once

#include <VWClientCore/View/HeadPose.hpp>
#include <VWSchemas/common/Space_generated.h>

#include <string>

namespace vw::client {

/// Where the window with a page of the menu hangs, as the player sees it. The system chooses
/// that, and it has put one behind the player before.
struct PagePlace {
    float metres_ahead = 0.0F;
    float metres_right = 0.0F;
    float metres_up = 0.0F;

    /// `middle` is in the player's room, like the head. Ahead is where the head faces, but level.
    [[nodiscard]] static PagePlace of(const wire::Vec3& middle, const HeadPose& head);

    /// The system says where a window hangs before it has hung it up. It lies at the player's feet
    /// then, where the room begins.
    [[nodiscard]] static bool is_hung_up(const wire::Vec3& middle);

    /// Whether it is ahead within reach of the eyes, at most `aside` radians to a side.
    [[nodiscard]] bool is_before(float aside) const;
    /// Whether the player sees it without turning.
    [[nodiscard]] bool is_in_front() const;

    [[nodiscard]] std::string in_words() const;
};

}  // namespace vw::client
