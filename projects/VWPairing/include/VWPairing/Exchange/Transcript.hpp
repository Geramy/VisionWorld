#pragma once

#include <VWPairing/Crypto/Join.hpp>

#include <cstdint>

namespace vw::pairing {

/// Which device someone pairs. Others may be added, never changed.
enum class DeviceKind : std::uint8_t { Phone = 1, Tablet = 2, Computer = 3, Glasses = 16 };

/// Everything that both sides said until the person compares the numbers.
struct Transcript {
    static constexpr std::uint8_t kVersion = 1;

    DeviceKind phone_kind = DeviceKind::Phone;
    Bytes32 phone_open{};
    Bytes32 glasses_open{};
    Bytes32 commitment{};
    Bytes32 phone_nonce{};
    Bytes32 glasses_nonce{};

    /// What the glasses promise before they know the phone's nonce, so that nobody can look
    /// for one that gives a wanted number.
    template <typename Crypto>
    [[nodiscard]] Bytes32 make_commitment(const ICrypto<Crypto>& crypto) const {
        return crypto.hmac(glasses_nonce, commitment_text());
    }
    template <typename Crypto>
    [[nodiscard]] bool keeps_commitment(const ICrypto<Crypto>& crypto) const {
        return crypto.is_hmac(glasses_nonce, commitment_text(), commitment);
    }

    template <typename Crypto>
    [[nodiscard]] Bytes32 digest(const ICrypto<Crypto>& crypto) const {
        const std::array<std::uint8_t, 3> who{kVersion, static_cast<std::uint8_t>(phone_kind),
                                              static_cast<std::uint8_t>(DeviceKind::Glasses)};
        return crypto.sha256(join(view_of("Vision World pairing, phone and glasses"), who, phone_open,
                                  glasses_open, commitment, phone_nonce, glasses_nonce));
    }

private:
    [[nodiscard]] Bytes commitment_text() const {
        return join(view_of("Vision World commitment"), glasses_open, phone_open);
    }
};

}  // namespace vw::pairing
