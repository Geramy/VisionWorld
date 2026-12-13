#pragma once

#include <VWNexusNet/Identity/OwnerCertificate.hpp>
#include <VWNexusNet/Identity/PublicKey.hpp>
#include <VWShared/Core/DeviceKey.hpp>
#include <VWShared/Core/Protocol.hpp>
#include <VWShared/Core/WorldProof.hpp>

#include <LemonadeNexusSDK/Identity.hpp>

#include <cstdint>
#include <optional>
#include <string>

namespace vw::nexus {

/// Shows an app that a server runs the world. It is good for one question of one
/// device: a server knows from the tunnel who asks. So nobody can use it again, and
/// somebody in the middle who passes the question on gets an answer for themselves.
class WorldSignature {
public:
    /// `certificate` is for the key of `server`.
    [[nodiscard]] static WorldProof make(const lnsdk::Identity& server, std::string certificate,
                                         const WorldQuestion& question, const DeviceKey& asking,
                                         std::uint32_t protocol = kProtocolVersion);

    /// The server that `proof` is from. Nothing when it is no answer to this question
    /// of this device, or `owner` has not let it run the world at `now`.
    [[nodiscard]] static std::optional<PublicKey> server_of(const WorldProof& proof,
                                                            const PublicKey& owner,
                                                            const WorldQuestion& question,
                                                            const DeviceKey& asking,
                                                            OwnerCertificate::TimePoint now);
};

}  // namespace vw::nexus
