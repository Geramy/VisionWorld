#pragma once

#include <VWSchemas/common/Space_generated.h>
#include <VWShared/Things/ThingForm.hpp>

#include <optional>

namespace vw::client {

/// Something that a page of the menu wants to stand in the world.
struct BuildWish {
    struct Spot {
        /// Where the middle of its underside is.
        wire::WorldPosition place{};
        /// In the scene.
        float yaw = 0.0F;
    };

    things::ThingForm form{};
    /// In front of the player when there is none.
    std::optional<Spot> spot{};
};

}  // namespace vw::client
