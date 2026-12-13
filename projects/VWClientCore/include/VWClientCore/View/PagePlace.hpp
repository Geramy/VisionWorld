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

    /// Whether the player sees it without turning.
    [[nodiscard]] bool is_in_front() const;

    [[nodiscard]] std::string in_words() const;
};

}  // namespace vw::client
