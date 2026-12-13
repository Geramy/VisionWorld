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
/// purpose and is good for nothing else. The owner may let a spare keeper sign in their
/// place: what it signs is good together with the certificate that it has from the owner.
class OwnerCertificate {
public:
    using TimePoint = std::chrono::system_clock::time_point;

    enum class Purpose : std::uint8_t {
        /// To hand out codes to new players.
        Desk,
        /// To run the world. It ends sooner, as a stolen key of a server lets the thief
        /// stand in for it for as long.
        World,
        /// To sign for a desk and for world servers, but not for another keeper. It lasts
        /// long, as it is needed when the owner is gone.
        Keeper
    };

    /// How long it lasts. Another is asked for every day.
    [[nodiscard]] static constexpr std::chrono::days time_for(Purpose purpose) {
        switch (purpose) {
            case Purpose::Desk: return std::chrono::days{30};
            case Purpose::World: return std::chrono::days{7};
            case Purpose::Keeper: return std::chrono::days{180};
        }
        return std::chrono::days{0};
    }
    /// It begins this long before it is made, for headsets whose clock is late.
    static constexpr std::chrono::hours kLateClock{24};
    /// No certificate of ours is nearly as large, also not with that of a keeper.
    static constexpr std::size_t kMaxBytes = 1024;

    /// Lets whoever has `key` do this for `owner`. As DER, and
    /// empty when OpenSSL refuses.
    [[nodiscard]] static std::string make(const lnsdk::Identity& owner, const PublicKey& key,
                                          Purpose purpose, TimePoint now);

    /// Whether `owner` made it for this purpose, and it lasts at `now`.
    [[nodiscard]] static bool is_good(x509_st* certificate, const PublicKey& owner,
                                      Purpose purpose, TimePoint now);

    /// Whose certificate this is, in DER. Nothing unless it is good as above, or is
    /// followed by a good one of the keeper who made it.
    [[nodiscard]] static std::optional<PublicKey> holder_of(const std::string& der,
                                                            const PublicKey& owner,
                                                            Purpose purpose, TimePoint now);
};

}  // namespace vw::nexus
