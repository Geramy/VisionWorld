#pragma once

#include <VWPairing/Crypto/KeyMaker.hpp>
#include <VWPairing/Exchange/PairKeys.hpp>
#include <VWPairing/Exchange/Transcript.hpp>

#include <cstdint>
#include <string_view>

namespace vw::pairing {

/// What both sides work out from what they said.
template <typename Crypto>
class Agreement {
public:
    static constexpr std::uint32_t kNumbers = 1'000'000;

    /// `secret` is that of X25519.
    Agreement(const ICrypto<Crypto>& crypto, const Transcript& said, const Bytes32& secret)
        : crypto_(crypto), digest_(said.digest(crypto)) {
        const KeyMaker<Crypto> keys{crypto};
        const auto shared = keys.extract(join(said.phone_nonce, said.glasses_nonce), secret);
        const auto make = [&](std::string_view use) {
            return keys.template expand<1>(shared, join(view_of(use), digest_))[0];
        };
        confirm_ = make("confirm");
        pair_ = {.session = make("session"), .hint = make("hint"), .name = make("name")};
    }

    /// The 6 digits that the person compares.
    [[nodiscard]] std::uint32_t number() const {
        const auto hash = crypto_.sha256(join(view_of("number"), digest_));
        std::uint64_t value = 0;
        for (std::size_t i = 0; i < sizeof(value); ++i) {
            value = value << 8 | hash[i];
        }
        return static_cast<std::uint32_t>(value % kNumbers);
    }

    [[nodiscard]] Bytes32 phone_proof() const { return crypto_.hmac(confirm_, text("phone")); }
    [[nodiscard]] Bytes32 glasses_proof() const { return crypto_.hmac(confirm_, text("glasses")); }
    [[nodiscard]] bool is_phone_proof(const Bytes32& proof) const {
        return crypto_.is_hmac(confirm_, text("phone"), proof);
    }
    [[nodiscard]] bool is_glasses_proof(const Bytes32& proof) const {
        return crypto_.is_hmac(confirm_, text("glasses"), proof);
    }

    [[nodiscard]] const PairKeys& pair() const { return pair_; }

private:
    [[nodiscard]] Bytes text(std::string_view who) const { return join(view_of(who), digest_); }

    const ICrypto<Crypto>& crypto_;
    Bytes32 digest_;
    Bytes32 confirm_{};
    PairKeys pair_{};
};

}  // namespace vw::pairing
