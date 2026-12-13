#pragma once

#include <cstdint>

namespace vw::frame_times {

/// What the processor has carried out so far. It follows the time that work takes, also while
/// the Mac is busy.
struct Instructions {
    /// On all threads.
    [[nodiscard]] static std::uint64_t of_program();
};

}  // namespace vw::frame_times
