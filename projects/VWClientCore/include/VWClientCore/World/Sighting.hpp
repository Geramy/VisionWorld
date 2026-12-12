#pragma once

#include <VWSchemas/movement/Avatars_generated.h>

#include <cstdint>

namespace vw::client {

/// Where the server truly had a player at one moment of its time.
struct Sighting {
    wire::AvatarState avatar{};
    std::uint32_t tick = 0;
};

}  // namespace vw::client
