#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

namespace vw::nexus {

/// What a device learned about the network, so that it finds the same one again
/// and nobody can show it an older list of servers. Nothing in it is secret.
struct NetworkMemory {
    /// What cannot be read is forgotten.
    [[nodiscard]] static NetworkMemory read(const std::filesystem::path& file);
    /// Throws std::runtime_error when it cannot.
    void write(const std::filesystem::path& file) const;

    bool operator==(const NetworkMemory&) const = default;

    /// The first server that the SDK found.
    std::string server;
    std::string genesis_key;
    /// The list of servers that was verified last, and which chain it is in.
    std::uint64_t epoch = 0;
    std::string chain;
    /// Whether the network knows this device.
    bool has_joined = false;
    /// The world server that a player was with last. May be empty.
    std::string world;
    /// Names the last entry of that list, to go on from at the next start, and shows that this
    /// device wrote it, see NetworkSeal. Both may be empty.
    std::string anchor{};
    std::string seal{};
};

}  // namespace vw::nexus
