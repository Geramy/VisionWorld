#pragma once

#include <VWShared/Core/DeviceKey.hpp>
#include <VWShared/Core/PersonProof.hpp>
#include <VWShared/Net/UdpTicket.hpp>

#include <LemonadeNexusSDK/Identity.hpp>

namespace vw::nexus {

/// Shows a server who wears a headset. It is good for one connection of one device:
/// the server makes the ticket anew each time, and knows the device from the tunnel.
/// So nobody can use it again, and a false server cannot pass it on.
class PersonSignature {
public:
    [[nodiscard]] static PersonProof make(const lnsdk::Identity& person,
                                          const net::UdpTicket& ticket, const DeviceKey& device);

    [[nodiscard]] static bool is_good(const PersonProof& proof, const net::UdpTicket& ticket,
                                      const DeviceKey& device);
};

}  // namespace vw::nexus
