#pragma once

#include <VWNexusNet/Identity/OwnerCertificate.hpp>
#include <VWNexusNet/Identity/PublicKey.hpp>

#include <chrono>
#include <filesystem>
#include <string>
#include <utility>

namespace vw::nexus {

/// The certificate that a spare keeper has from the first one, in a file. Apps know the
/// first one only, so what the spare signs is worth nothing without it.
class KeeperLicence {
public:
    static constexpr const char* kFileName = "keeper.certificate";
    /// So much time has to be left, or it is time for a new one.
    static constexpr std::chrono::days kSoon{60};

    KeeperLicence(std::filesystem::path file, const PublicKey& founder, const PublicKey& own)
        : file_(std::move(file)), founder_(founder), own_(own) {}

    /// In DER. Throws std::runtime_error when there is none that is good at `now`.
    [[nodiscard]] std::string read(OwnerCertificate::TimePoint now) const;

private:
    std::filesystem::path file_;
    PublicKey founder_;
    PublicKey own_;
};

}  // namespace vw::nexus
