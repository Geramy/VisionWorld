#pragma once

#include <VWNexusNet/Net/NetworkMemory.hpp>

#include <LemonadeNexusSDK/Identity.hpp>

#include <string>

namespace vw::nexus {

/// Shows that this device wrote down itself where it stopped checking the servers of the
/// network. The next start goes on from there, so nobody else may say where that is.
class NetworkSeal {
public:
    /// For the genesis key, the epoch, the chain and the anchor of `memory`.
    [[nodiscard]] static std::string make(const lnsdk::Identity& device,
                                          const NetworkMemory& memory);
    [[nodiscard]] static bool is_good(const lnsdk::Identity& device, const NetworkMemory& memory);
};

}  // namespace vw::nexus
