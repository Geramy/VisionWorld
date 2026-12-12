#pragma once

#include <VWShared/Net/SocketAddress.hpp>

#include <string>

namespace vw::nexus {

/// Whose limits an address counts towards: an IPv4 address by itself, and all of an
/// IPv6 /64, which one household has to itself.
class Neighbourhood {
public:
    [[nodiscard]] static std::string of(const net::SocketAddress& address);
};

}  // namespace vw::nexus
