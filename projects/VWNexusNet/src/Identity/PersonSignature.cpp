#include <VWNexusNet/Identity/PersonSignature.hpp>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <span>
#include <string_view>
#include <vector>

namespace vw::nexus {
namespace {

/// All parts have a fixed length, so no two statements look alike.
std::vector<std::uint8_t> statement(const net::UdpTicket& ticket, const DeviceKey& device) {
    constexpr std::string_view kPurpose = "vision-world/person-on-device/v1";
    const auto wire = ticket.to_wire();
    const auto ticket_bytes = std::as_bytes(std::span{&wire, 1});
    std::vector<std::uint8_t> bytes{kPurpose.begin(), kPurpose.end()};
    std::ranges::transform(ticket_bytes, std::back_inserter(bytes),
                           [](auto byte) { return std::to_integer<std::uint8_t>(byte); });
    bytes.insert(bytes.end(), device.begin(), device.end());
    return bytes;
}

}  // namespace

PersonProof PersonSignature::make(const lnsdk::Identity& person, const net::UdpTicket& ticket,
                                  const DeviceKey& device) {
    PersonProof proof;
    proof.person.bytes = person.public_key();
    std::ranges::copy(person.sign(statement(ticket, device)), proof.signature.begin());
    return proof;
}

bool PersonSignature::is_good(const PersonProof& proof, const net::UdpTicket& ticket,
                              const DeviceKey& device) {
    return lnsdk::Identity::verify(proof.person.bytes, statement(ticket, device), proof.signature);
}

}  // namespace vw::nexus
