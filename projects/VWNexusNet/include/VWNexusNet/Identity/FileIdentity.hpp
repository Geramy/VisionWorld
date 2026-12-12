#pragma once

#include <LemonadeNexusSDK/Identity.hpp>

#include <filesystem>

namespace vw::nexus {

/// The identity of a server, in a file that only its user can read.
class FileIdentity {
public:
    /// Throws std::runtime_error when the file is damaged, cannot be written
    /// or is open to others than its user.
    [[nodiscard]] static lnsdk::Identity load_or_create(const std::filesystem::path& file);
};

}  // namespace vw::nexus
