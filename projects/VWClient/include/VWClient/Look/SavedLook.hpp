#pragma once

#include <VWShared/Avatar/AvatarLook.hpp>

namespace vw::client {

/// The player's look as this headset remembers it. Any thread may use it.
struct SavedLook {
    /// The default for someone who has not chosen.
    static avatar::AvatarLook read();
    static void write(const avatar::AvatarLook& look);
};

}  // namespace vw::client
