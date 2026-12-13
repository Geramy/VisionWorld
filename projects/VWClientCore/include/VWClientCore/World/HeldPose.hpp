#pragma once

#include <VWShared/Avatar/TrackedBody.hpp>
#include <VWShared/Core/Ids.hpp>

#include <cstdint>

namespace vw::client {

/// How somebody held their head and hands at one moment of the server's time.
struct HeldPose {
    PlayerId player{};
    std::uint32_t tick = 0;
    /// Of the packet, which may come much later.
    std::uint32_t told_tick = 0;
    avatar::TrackedBody body{};
};

}  // namespace vw::client
