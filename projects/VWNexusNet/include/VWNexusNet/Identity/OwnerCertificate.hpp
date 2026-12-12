#pragma once

#include <VWNexusNet/Identity/PublicKey.hpp>

#include <LemonadeNexusSDK/Identity.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

struct x509_st;

namespace vw::nexus {

/// The owner of the world is the only authority: it signs a certificate for the key
/// of the desk and one for that of each world server, and the app knows the owner. So
/// these can get other keys and the app stays as it is. A certificate names its
/// purpose and is good for nothing else.
class OwnerCertificate {
public:
    using TimePoint = std::chrono::system_clock::time_point;

    enum class Purpose : std::uint8_t {
        /// To hand out codes to new players.
        Desk,
        /// To run the world. It ends sooner, as a stolen key of a server lets the thief
        /// stand in for it for as long.
        World
    };

    /// How long it lasts. Another is asked for every day.
    [[nodiscard]] static constexpr std::chrono::days time_for(Purpose purpose) {
        return std::chrono::days{purpose == Purpose::Desk ? 30 : 7};
    }
    /// It begins this long before it is made, for headsets whose clock is late.
    static constexpr std::chrono::hours kLateClock{24};
    /// No certificate of ours is nearly as large.
    static constexpr std::size_t kMaxBytes = 1024;

    /// Lets whoever has `key` be the desk or a world server of `owner`. As DER, and
    /// empty when OpenSSL refuses.
    [[nodiscard]] static std::string make(const lnsdk::Identity& owner, const PublicKey& key,
                                          Purpose purpose, TimePoint now);

    /// Whether `owner` made it for this purpose, and it lasts at `now`.
    [[nodiscard]] static bool is_good(x509_st* certificate, const PublicKey& owner,
                                      Purpose purpose, TimePoint now);

    /// Whose certificate this is, in DER. Nothing unless it is good as above.
    [[nodiscard]] static std::optional<PublicKey> holder_of(const std::string& der,
                                                            const PublicKey& owner,
                                                            Purpose purpose, TimePoint now);
};

}  // namespace vw::nexus
