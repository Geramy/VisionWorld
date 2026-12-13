#pragma once

#include <cstdint>
#include <filesystem>

namespace vw::client {

/// Where this device keeps what it can fetch from the world again. The system may empty it when
/// the device gets full, and no backup has it.
struct WorldCache {
    [[nodiscard]] static std::filesystem::path folder(const char* name);
    /// What the system does not give to such things, in bytes.
    [[nodiscard]] static std::uint64_t free_for_others();
};

}  // namespace vw::client
