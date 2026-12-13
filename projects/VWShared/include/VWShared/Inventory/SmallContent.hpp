#pragma once

#include <VWShared/Inventory/ContentHash.hpp>

#include <cstddef>
#include <utility>

namespace vw::inventory {

/// What is in an item that needs no file, such as a note.
struct SmallContent {
    static constexpr std::size_t kMaxBytes = 4096;

    [[nodiscard]] static SmallContent of(ByteBuffer bytes) {
        const auto hash = ContentHash::of(bytes);
        return {.hash = hash, .bytes = std::move(bytes)};
    }

    ContentHash hash;
    ByteBuffer bytes;
};

}  // namespace vw::inventory
