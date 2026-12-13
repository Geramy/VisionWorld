#pragma once

#include <VWShared/Avatar/AvatarLook.hpp>

namespace vw::avatar {

/// Someone wants to look like this from now on.
struct WearLook {
    [[nodiscard]] bool operator==(const WearLook&) const = default;

    AvatarLook look;
};

}  // namespace vw::avatar
