#pragma once

#include <VWClientCore/Scene/SceneInstance.hpp>

#include <cstddef>
#include <cstdint>

namespace vw::client {

/// Something near the viewer, whether it is in view or not.
struct NearThing {
    std::uint32_t model;
    /// Where the list keeps it, below SceneList::room(). Whoever works something out for a
    /// thing may keep it under this number, for as long as `filled` stays the same.
    std::size_t slot;
    std::uint32_t filled;
    SceneInstance instance;
};

}  // namespace vw::client
