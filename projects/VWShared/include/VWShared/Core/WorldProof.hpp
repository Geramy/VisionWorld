#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace vw {

/// What an app asks a server that says it runs the world: random bytes, so that no
/// earlier answer will do.
using WorldQuestion = std::array<std::uint8_t, 32>;

/// The answer. Worth nothing until it is checked against the question, the app's own
/// device and the owner of the world.
struct WorldProof {
    static constexpr std::size_t kMaxCertificateBytes = 1024;

    bool operator==(const WorldProof&) const = default;

    std::array<std::uint8_t, 64> signature{};
    std::string certificate;
    /// What the server speaks. Servers of two versions can run side by side.
    std::uint32_t protocol = 0;
};

}  // namespace vw
