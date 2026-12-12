#include <VWNexusNet/Identity/WorldSignature.hpp>

#include <algorithm>
#include <string_view>
#include <utility>
#include <vector>

namespace vw::nexus {
namespace {

/// All parts have a fixed length, so no two statements look alike. The SDK signs the
/// 32 bytes of a login for any server of the network, and this is longer.
std::vector<std::uint8_t> statement(const WorldQuestion& question, const DeviceKey& asking) {
    constexpr std::string_view kPurpose = "vision-world/world-server/v1";
    std::vector<std::uint8_t> bytes{kPurpose.begin(), kPurpose.end()};
    bytes.insert(bytes.end(), question.begin(), question.end());
    bytes.insert(bytes.end(), asking.begin(), asking.end());
    return bytes;
}

}  // namespace

WorldProof WorldSignature::make(const lnsdk::Identity& server, std::string certificate,
                                const WorldQuestion& question, const DeviceKey& asking) {
    WorldProof proof;
    std::ranges::copy(server.sign(statement(question, asking)), proof.signature.begin());
    proof.certificate = std::move(certificate);
    return proof;
}

std::optional<PublicKey> WorldSignature::server_of(const WorldProof& proof, const PublicKey& owner,
                                                   const WorldQuestion& question,
                                                   const DeviceKey& asking,
                                                   OwnerCertificate::TimePoint now) {
    const auto server = OwnerCertificate::holder_of(proof.certificate, owner,
                                                    OwnerCertificate::Purpose::World, now);
    return server && lnsdk::Identity::verify(server->bytes(), statement(question, asking),
                                             proof.signature)
               ? server
               : std::nullopt;
}

}  // namespace vw::nexus
