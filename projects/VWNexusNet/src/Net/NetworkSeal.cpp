#include <VWNexusNet/Net/NetworkSeal.hpp>

#include <cstdint>
#include <vector>

namespace vw::nexus {
namespace {

/// No part holds a line break, so no two statements look alike. The SDK signs the 32 bytes
/// of a login for any server of the network, and this is longer.
std::vector<std::uint8_t> statement(const NetworkMemory& memory) {
    const auto text = "vision-world/network-seal/v1\n" + memory.genesis_key + '\n' +
                      std::to_string(memory.epoch) + '\n' + memory.chain + '\n' + memory.anchor;
    return {text.begin(), text.end()};
}

}  // namespace

std::string NetworkSeal::make(const lnsdk::Identity& device, const NetworkMemory& memory) {
    return lnsdk::Identity::to_base64(device.sign(statement(memory)));
}

bool NetworkSeal::is_good(const lnsdk::Identity& device, const NetworkMemory& memory) {
    return !memory.anchor.empty() &&
           lnsdk::Identity::verify(device.public_key(), statement(memory),
                                   lnsdk::Identity::from_base64(memory.seal));
}

}  // namespace vw::nexus
