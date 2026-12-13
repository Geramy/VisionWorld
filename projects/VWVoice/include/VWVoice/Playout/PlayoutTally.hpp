#pragma once

#include <cstdint>

namespace vw::voice {

/// How the packets of one speaker fared, in steps of 20 ms.
struct PlayoutTally {
    std::uint64_t played = 0;
    /// Came too late or twice.
    std::uint64_t useless = 0;
    std::uint64_t recovered = 0;
    /// Steps filled without knowing what was said, also right after somebody's last word.
    std::uint64_t concealed = 0;
    std::uint64_t merged = 0;
};

}  // namespace vw::voice
