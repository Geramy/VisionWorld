#pragma once

#include <VWShared/Avatar/AvatarLook.hpp>

#include <memory>

namespace vw::client {

/// The player's look as this headset remembers it. Any thread may use it.
struct SavedLook {
    /// Null for someone who has not chosen.
    static std::shared_ptr<const avatar::AvatarLook> read();
    static void write(const avatar::AvatarLook& look);
};

}  // namespace vw::client
