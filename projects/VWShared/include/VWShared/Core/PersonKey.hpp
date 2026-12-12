#pragma once

#include <array>
#include <compare>
#include <cstdint>

namespace vw {

/// The public Ed25519 key of someone, which stays theirs when they delete the app or
/// take another headset. Not a DeviceKey, so that the two cannot be mixed up.
struct PersonKey {
    auto operator<=>(const PersonKey&) const = default;

    std::array<std::uint8_t, 32> bytes{};
};

}  // namespace vw
