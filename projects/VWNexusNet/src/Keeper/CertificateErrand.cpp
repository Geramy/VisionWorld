#include <VWNexusNet/Keeper/CertificateErrand.hpp>

#include <cstdio>

namespace vw::nexus {
namespace {

using Purpose = OwnerCertificate::Purpose;

/// Days are left then to look at the keeper.
constexpr std::chrono::days old_for(Purpose purpose) {
    return std::chrono::days{purpose == Purpose::Desk ? 7 : 2};
}

KeeperRequest request_for(Purpose purpose, const PublicKey& key) {
    return {purpose == Purpose::Desk ? KeeperRequest::Wish::DeskCertificate
                                     : KeeperRequest::Wish::WorldCertificate,
            key.bytes()};
}

}  // namespace

CertificateErrand::CertificateErrand(const KeeperClient& keeper, Purpose purpose,
                                     const PublicKey& key)
    : keeper_(keeper), request_(request_for(purpose, key)), age_(old_for(purpose)) {}

std::optional<std::string> CertificateErrand::run(CertificateAge::Clock::time_point now) {
    if (!age_.is_due(now)) {
        return std::nullopt;
    }
    auto certificate = keeper_.ask(request_);
    if (certificate) {
        age_.renewed(now);
        has_one_ = true;
        return certificate;
    }
    age_.failed(now);
    if (age_.should_warn(now)) {
        std::puts(has_one_ ? "WARNING: the keeper has signed no new certificate for days. Apps "
                             "are locked out when the old one ends."
                           : "Waiting for the signature of the keeper");
        std::fflush(stdout);
    }
    return std::nullopt;
}

}  // namespace vw::nexus
