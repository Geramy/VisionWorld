#pragma once

#include <VWShared/Core/DeviceKey.hpp>
#include <VWShared/Core/Ids.hpp>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace vw::net {

/// Another player whose device this one may talk to directly, as the server says.
struct Neighbour {
    /// More than this are never linked at the same time, as everyone's voice is sent to
    /// each of them.
    static constexpr std::size_t kMost = 8;

    bool operator==(const Neighbour&) const = default;

    PlayerId player{};
    DeviceKey device{};
    /// Inside the tunnel, IPv4 in host byte order.
    std::uint32_t tunnel_address = 0;
    /// On the internet, "a.b.c.d:port". Empty when one of the two hides theirs; then
    /// everything goes through a relay.
    std::string endpoint;
    /// The same in their own network, for two in one home.
    std::vector<std::string> local_endpoints;
};

}  // namespace vw::net
