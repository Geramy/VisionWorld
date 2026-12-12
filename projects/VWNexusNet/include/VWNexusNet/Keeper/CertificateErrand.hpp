#pragma once

#include <VWNexusNet/Identity/OwnerCertificate.hpp>
#include <VWNexusNet/Identity/PublicKey.hpp>
#include <VWNexusNet/Keeper/CertificateAge.hpp>
#include <VWNexusNet/Keeper/KeeperClient.hpp>
#include <VWNexusNet/Keeper/KeeperRequest.hpp>

#include <optional>
#include <string>

namespace vw::nexus {

/// Gets a certificate for a key of this program from the keeper, and the next one long
/// before it ends. Says in the log when there is none.
class CertificateErrand {
public:
    CertificateErrand(const KeeperClient& keeper, OwnerCertificate::Purpose purpose,
                      const PublicKey& key);

    /// A new certificate, when it is time for one and the keeper gives it. To be called
    /// again and again.
    [[nodiscard]] std::optional<std::string> run(CertificateAge::Clock::time_point now);

private:
    const KeeperClient& keeper_;
    KeeperRequest request_;
    CertificateAge age_;
    bool has_one_ = false;
};

}  // namespace vw::nexus
