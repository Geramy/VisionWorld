#pragma once

#include <cstdint>
#include <vector>

namespace vw::pairing {

/// Where other devices at home can reach this one.
struct HomeAddress {
    /// Of the system's network interface.
    std::uint32_t interface;
    /// As it goes over the network.
    std::uint32_t ipv4;

    [[nodiscard]] bool operator==(const HomeAddress&) const = default;

    /// Those of Wi-Fi and cable, without tunnels.
    [[nodiscard]] static std::vector<HomeAddress> all();
};

}  // namespace vw::pairing
