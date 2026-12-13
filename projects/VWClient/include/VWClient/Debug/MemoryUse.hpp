#pragma once

#include <cstdint>
#include <string>

namespace vw::client {

/// What this program takes of the memory of its device, in bytes.
struct MemoryUse {
    /// What the system counts when it decides which program has to end. Holds what the graphics chip uses, too.
    std::uint64_t program = 0;
    /// The most since the program began.
    std::uint64_t most = 0;
    /// Pictures, shapes and buffers for the graphics chip.
    std::uint64_t graphics = 0;
    /// How much more the system would allow, or 0 where there is no limit.
    std::uint64_t left = 0;

    [[nodiscard]] static MemoryUse now();
    [[nodiscard]] std::string in_words() const;
};

}  // namespace vw::client
