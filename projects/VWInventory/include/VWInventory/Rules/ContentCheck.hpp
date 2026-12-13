#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Inventory/EntryKind.hpp>

namespace vw::inventory {

/// Knows what may be in an item that needs no file.
struct ContentCheck {
    /// `content` comes from a headset. False for every kind that cannot be made this way.
    [[nodiscard]] static bool is_good(EntryKind kind, ByteView content);
};

}  // namespace vw::inventory
