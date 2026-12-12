#pragma once

#include <VWNexusNet/Identity/PublicKey.hpp>

#include <LemonadeNexusSDK/Identity.hpp>

#include <chrono>
#include <string>

struct x509_st;

namespace vw::nexus {

/// The owner of the world is the only authority: it signs a certificate for the key
/// of the desk, and the app knows the owner. So the desk can get another key and the
/// app stays as it is. The certificate names its purpose and is good for nothing else.
class DeskCertificate {
public:
    using TimePoint = std::chrono::system_clock::time_point;

    /// How long it lasts. The desk asks for another every day.
    static constexpr std::chrono::days kTime{30};
    /// It begins this long before it is made, for headsets whose clock is late.
    static constexpr std::chrono::hours kLateClock{24};

    /// Lets whoever has `key` be the desk of `owner`. As DER, and empty when OpenSSL
    /// refuses.
    [[nodiscard]] static std::string make(const lnsdk::Identity& owner, const PublicKey& key,
                                          TimePoint now);

    /// Whether `owner` made it for a desk, and it lasts at `now`.
    [[nodiscard]] static bool is_good(x509_st* certificate, const PublicKey& owner, TimePoint now);
    /// The same of DER.
    [[nodiscard]] static bool is_good(const std::string& der, const PublicKey& owner,
                                      TimePoint now);
};

}  // namespace vw::nexus
