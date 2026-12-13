#pragma once

#include <cstdint>

namespace vw::chat {

/// Goes with a message and later proves to the server that it sent this message to this
/// reader. The server need not keep what people write for that.
struct Seal {
    [[nodiscard]] bool operator==(const Seal&) const = default;

    std::uint64_t high = 0;
    std::uint64_t low = 0;
};

}  // namespace vw::chat
